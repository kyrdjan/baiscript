/* tac.c - intermediate code generation (three-address code)
 *
 * Each TAC instruction has at most one operator:
 *     t1 = a + b        x = t1        ifFalse t2 goto L3
 * Conditions are compiled to jumping code (short-circuit UG / OR),
 * so KUNG and SAMTANG never materialize a 0/1 value unless needed.
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>

char **g_src_lines;
int g_nsrc_lines;

static TacList *T;
static int cur_line;
int g_rotate_loops = 0;   /* set by the driver when optimizing */

static Tac *emit(TacOp op) {
  if (T->n == T->cap) {
    T->cap = T->cap ? T->cap * 2 : 64;
    T->v = realloc(T->v, T->cap * sizeof(Tac));
  }
  Tac *t = &T->v[T->n++];
  memset(t, 0, sizeof *t);
  t->op = op;
  t->line = cur_line;
  t->label = -1;
  return t;
}
static Operand onone(void) { Operand o = {O_NONE, 0, NULL, 0}; return o; }
static Operand oconst(i64 c) { Operand o = {O_CONST, 0, NULL, c}; return o; }
static Operand ovar(Symbol *s) { Operand o = {O_VAR, 0, s, 0}; return o; }
static Operand otemp(void) { Operand o = {O_TEMP, ++T->ntemps, NULL, 0}; return o; }
static int newlabel(void) { return ++T->nlabels; }

static void emit_label(int L) { Tac *t = emit(T_LABEL); t->label = L; }
static void emit_goto(int L) { Tac *t = emit(T_GOTO); t->label = L; }
static void emit_copy(Operand x, Operand y) { Tac *t = emit(T_COPY); t->x = x; t->y = y; }
static void emit_bin(Operand x, int op, Operand y, Operand z) { Tac *t = emit(T_BIN); t->x = x; t->aop = op; t->y = y; t->z = z; }

static int is_rel(int op) { return op >= OP_LT && op <= OP_NE; }
static int negate_rel(int op) {
  switch (op) {
    case OP_LT: return OP_GE; case OP_GE: return OP_LT;
    case OP_GT: return OP_LE; case OP_LE: return OP_GT;
    case OP_EQ: return OP_NE; case OP_NE: return OP_EQ;
  }
  return op;
}

static Operand gen(Node *n, int want);
static int tac_line(Tac *c, Buf *b);
static void gen_false(Node *e, int Lf);
static void gen_true(Node *e, int Lt);

/* Evaluate the left operand; if the right operand has side effects that
 * could change it (e.g. a + a++), snapshot it first: left-to-right order. */
static Operand gen_left(Node *l, Node *r) {
  Operand y = gen(l, 1);
  if (y.kind == O_VAR && node_has_side_effects(r)) {
    Operand t = otemp();
    emit_copy(t, y);
    return t;
  }
  return y;
}

static Operand gen(Node *n, int want) {
  if (!n) return onone();
  switch (n->kind) {
    case N_INT: return oconst(n->ival);
    case N_VAR: return n->sym ? ovar(n->sym) : oconst(0);
    case N_BINOP: {
      if (!want && n->op != OP_DIV && n->op != OP_MOD) {
        gen(n->a, 0);
        gen(n->b, 0);
        return onone();
      }
      Operand y = gen_left(n->a, n->b);
      Operand z = gen(n->b, 1);
      Operand t = otemp();
      int save = cur_line; cur_line = n->line;
      emit_bin(t, n->op, y, z);
      cur_line = save;
      return t;
    }
    case N_UNOP: {
      if (n->op == OP_PLUS) return gen(n->a, want);
      Operand y = gen(n->a, 1);
      if (!want) return onone();
      Operand t = otemp();
      Tac *i = emit(T_UN);
      i->x = t; i->aop = n->op; i->y = y;
      return t;
    }
    case N_AND: case N_OR: {
      if (!want) {
        int L = newlabel();
        gen_false(n, L);
        emit_label(L);
        return onone();
      }
      Operand t = otemp();
      int Lf = newlabel(), Lend = newlabel();
      gen_false(n, Lf);
      emit_copy(t, oconst(1));
      emit_goto(Lend);
      emit_label(Lf);
      emit_copy(t, oconst(0));
      emit_label(Lend);
      return t;
    }
    case N_COMMA:
      gen(n->a, 0);
      return gen(n->b, want);
    case N_ASSIGN: {
      Operand v = gen(n->a, 1);
      if (!n->sym) return v;
      int save = cur_line; cur_line = n->line;
      if (n->op == 0) emit_copy(ovar(n->sym), v);
      else emit_bin(ovar(n->sym), n->op, ovar(n->sym), v);
      cur_line = save;
      return ovar(n->sym);
    }
    case N_INCDEC: {
      if (!n->sym) return oconst(0);
      int op = (n->op == OP_PREINC || n->op == OP_POSTINC) ? OP_ADD : OP_SUB;
      if ((n->op == OP_POSTINC || n->op == OP_POSTDEC) && want) {
        Operand t = otemp();
        emit_copy(t, ovar(n->sym));
        emit_bin(ovar(n->sym), op, ovar(n->sym), oconst(1));
        return t;
      }
      emit_bin(ovar(n->sym), op, ovar(n->sym), oconst(1));
      return ovar(n->sym);
    }
    default:
      return onone();
  }
}

static void emit_ifrel(int op, Operand y, Operand z, int L) {
  Tac *t = emit(T_IFREL);
  t->aop = op; t->y = y; t->z = z; t->label = L;
}

/* jump to Lf when e is false; fall through when true */
static void gen_false(Node *e, int Lf) {
  switch (e->kind) {
    case N_INT:
      if (e->ival == 0) emit_goto(Lf);
      return;
    case N_BINOP:
      if (is_rel(e->op)) {
        Operand y = gen_left(e->a, e->b);
        Operand z = gen(e->b, 1);
        emit_ifrel(negate_rel(e->op), y, z, Lf);
        return;
      }
      break;
    case N_UNOP:
      if (e->op == OP_NOT) { gen_true(e->a, Lf); return; }
      if (e->op == OP_PLUS) { gen_false(e->a, Lf); return; }
      break;
    case N_AND:
      gen_false(e->a, Lf);
      gen_false(e->b, Lf);
      return;
    case N_OR: {
      int Lt = newlabel();
      gen_true(e->a, Lt);
      gen_false(e->b, Lf);
      emit_label(Lt);
      return;
    }
    case N_COMMA:
      gen(e->a, 0);
      gen_false(e->b, Lf);
      return;
    default: break;
  }
  Operand v = gen(e, 1);
  Tac *t = emit(T_IFZ);
  t->y = v; t->label = Lf;
}

/* jump to Lt when e is true; fall through when false */
static void gen_true(Node *e, int Lt) {
  switch (e->kind) {
    case N_INT:
      if (e->ival != 0) emit_goto(Lt);
      return;
    case N_BINOP:
      if (is_rel(e->op)) {
        Operand y = gen_left(e->a, e->b);
        Operand z = gen(e->b, 1);
        emit_ifrel(e->op, y, z, Lt);
        return;
      }
      break;
    case N_UNOP:
      if (e->op == OP_NOT) { gen_false(e->a, Lt); return; }
      if (e->op == OP_PLUS) { gen_true(e->a, Lt); return; }
      break;
    case N_OR:
      gen_true(e->a, Lt);
      gen_true(e->b, Lt);
      return;
    case N_AND: {
      int Lf = newlabel();
      gen_false(e->a, Lf);
      gen_true(e->b, Lt);
      emit_label(Lf);
      return;
    }
    case N_COMMA:
      gen(e->a, 0);
      gen_true(e->b, Lt);
      return;
    default: break;
  }
  Operand v = gen(e, 1);
  Tac *t = emit(T_IFNZ);
  t->y = v; t->label = Lt;
}

static void stmt_marker(Node *n) {
  cur_line = n->line;
  emit(T_STMT);
}

static int loop_depth;   /* > 0 while generating the body of a SAMTANG */

static void gen_stmt(Node *n) {
  if (!n) return;
  switch (n->kind) {
    case N_PROGRAM: case N_BLOCK:
      for (int i = 0; i < n->nkids; i++) gen_stmt(n->kids[i]);
      break;
    case N_DECL:
      stmt_marker(n);
      for (int i = 0; i < n->nkids; i++) {
        Node *d = n->kids[i];
        if (d->a && d->sym) {
          Operand v = gen(d->a, 1);
          cur_line = d->line;
          emit_copy(ovar(d->sym), v);
        } else if (d->sym && loop_depth > 0) {
          /* every ENTEGER starts as 0: inside a loop the declaration runs again on each
           * pass, so it must reset the variable (the .data cell is 0 only the first time) */
          cur_line = d->line;
          emit_copy(ovar(d->sym), oconst(0));
        }
      }
      break;
    case N_PRINT: {
      stmt_marker(n);
      emit(T_PRINT_BEGIN);
      for (int i = 0; i < n->nkids; i++) {
        Node *it = n->kids[i];
        if (it->kind == N_STR) {
          Tac *t = emit(T_PARAM_STR);
          t->str = it;
        } else {
          Operand v = gen(it, 1);
          Tac *t = emit(T_PARAM);
          t->y = v;
        }
      }
      Tac *t = emit(T_PRINT_END);
      t->aop = n->nkids;
      break;
    }
    case N_IF: {
      stmt_marker(n);
      int Lelse = newlabel();
      gen_false(n->a, Lelse);
      gen_stmt(n->b);
      if (n->c) {
        int Lend = newlabel();
        emit_goto(Lend);
        emit_label(Lelse);
        gen_stmt(n->c);
        emit_label(Lend);
      } else {
        emit_label(Lelse);
      }
      break;
    }
    case N_WHILE: {
      stmt_marker(n);
      if (g_rotate_loops) {
        /* loop rotation: test the condition at the bottom, so each
         * iteration costs one conditional branch instead of two jumps */
        int Lbody = newlabel(), Lcond = newlabel();
        opt_note(n->line, "loop rotation: SAMTANG tests its condition at the bottom of the loop (one jump per iteration saved)");
        emit_goto(Lcond);
        emit_label(Lbody);
        loop_depth++;
        gen_stmt(n->b);
        loop_depth--;
        emit_label(Lcond);
        cur_line = n->line;
        gen_true(n->a, Lbody);
        break;
      }
      int Ltop = newlabel(), Lend = newlabel();
      emit_label(Ltop);
      gen_false(n->a, Lend);
      loop_depth++;
      gen_stmt(n->b);
      loop_depth--;
      emit_goto(Ltop);
      emit_label(Lend);
      break;
    }
    case N_EXPR_STMT:
      stmt_marker(n);
      gen(n->a, 0);
      break;
    default:
      break;
  }
}

void tac_generate(Node *prog, TacList *out) {
  memset(out, 0, sizeof *out);
  T = out;
  cur_line = 1;
  loop_depth = 0;
  gen_stmt(prog);
  cur_line = g_nsrc_lines > 0 ? g_nsrc_lines : 1;
  emit(T_HALT);
}

/* ------------------------------------------------------------ peephole */
static int uses_of_temp(TacList *t, int temp) {
  int n = 0;
  for (int i = 0; i < t->n; i++) {
    Tac *c = &t->v[i];
    if (c->dead) continue;
    if (c->y.kind == O_TEMP && c->y.temp == temp) n++;
    if (c->z.kind == O_TEMP && c->z.temp == temp) n++;
  }
  return n;
}
static int defs_of_temp(TacList *t, int temp) {
  int n = 0;
  for (int i = 0; i < t->n; i++) {
    Tac *c = &t->v[i];
    if (!c->dead && (c->op == T_COPY || c->op == T_BIN || c->op == T_UN) && c->x.kind == O_TEMP && c->x.temp == temp) n++;
  }
  return n;
}
static int next_live(TacList *t, int i) {
  for (i = i + 1; i < t->n; i++)
    if (!t->v[i].dead && t->v[i].op != T_STMT) return i;
  return -1;
}

void tac_peephole(TacList *t) {
  int changed = 1, rounds = 0;
  while (changed && rounds++ < 10) {
    changed = 0;
    for (int i = 0; i < t->n; i++) {
      Tac *c = &t->v[i];
      if (c->dead) continue;
      /* 1. copy coalescing:  t = a op b ; x = t   ->   x = a op b */
      if ((c->op == T_BIN || c->op == T_UN || c->op == T_COPY) && c->x.kind == O_TEMP) {
        int j = next_live(t, i);
        if (j >= 0) {
          Tac *d = &t->v[j];
          if (d->op == T_COPY && d->y.kind == O_TEMP && d->y.temp == c->x.temp &&
              uses_of_temp(t, c->x.temp) == 1 && defs_of_temp(t, c->x.temp) == 1) {
            opt_note(c->line, "copy coalescing: t%d = ... ; %s = t%d  ->  %s = ...",
                     c->x.temp, d->x.kind == O_VAR ? d->x.sym->name : "t", c->x.temp,
                     d->x.kind == O_VAR ? d->x.sym->name : "t");
            c->x = d->x;
            d->dead = 1;
            changed = 1;
          }
        }
      }
      /* 2. jump threading: goto L1 where L1: goto L2   ->   goto L2 */
      if ((c->op == T_GOTO || c->op == T_IFZ || c->op == T_IFNZ || c->op == T_IFREL) && c->label >= 0) {
        for (int k = 0; k < t->n; k++) {
          if (!t->v[k].dead && t->v[k].op == T_LABEL && t->v[k].label == c->label) {
            int j = next_live(t, k);
            while (j >= 0 && t->v[j].op == T_LABEL) j = next_live(t, j);
            if (j >= 0 && t->v[j].op == T_GOTO && t->v[j].label != c->label) {
              opt_note(c->line, "jump threading: jump to L%d goes straight to L%d", c->label, t->v[j].label);
              c->label = t->v[j].label;
              changed = 1;
            }
            break;
          }
        }
      }
      /* 3. goto to the very next label */
      if (c->op == T_GOTO) {
        int j = next_live(t, i);
        while (j >= 0 && t->v[j].op == T_LABEL) {
          if (t->v[j].label == c->label) {
            opt_note(c->line, "removed 'goto L%d' that jumps to the next instruction", c->label);
            c->dead = 1;
            changed = 1;
            break;
          }
          j = next_live(t, j);
        }
      }
    }
    /* 4. unreachable code: plain instructions right after an unconditional jump */
    for (int i = 0; i < t->n; i++) {
      Tac *c = &t->v[i];
      if (c->dead || c->op != T_GOTO) continue;
      for (int j = i + 1; j < t->n; j++) {
        Tac *d = &t->v[j];
        if (d->dead || d->op == T_STMT) continue;
        if (d->op == T_COPY || d->op == T_BIN || d->op == T_UN || d->op == T_GOTO ||
            d->op == T_IFZ || d->op == T_IFNZ || d->op == T_IFREL) {
          Buf b; buf_init(&b); tac_line(d, &b);
          opt_note(d->line, "removed unreachable code: %s", b.s);
          buf_free(&b);
          d->dead = 1;
          changed = 1;
          continue;
        }
        break; /* a label (or a PRENT) may be reached from elsewhere */
      }
    }
    /* 5. drop labels nobody jumps to */
    for (int i = 0; i < t->n; i++) {
      Tac *c = &t->v[i];
      if (c->dead || c->op != T_LABEL) continue;
      int used = 0;
      for (int k = 0; k < t->n && !used; k++) {
        Tac *d = &t->v[k];
        if (!d->dead && d->op != T_LABEL && d->label == c->label) used = 1;
      }
      if (!used) { c->dead = 1; changed = 1; }
    }
  }
}

/* ------------------------------------------------------------ text */
static int name_is_shadowed(Symbol *s) {
  for (int i = 0; i < g_nsyms; i++)
    if (g_syms[i] != s && strcmp(g_syms[i]->name, s->name) == 0) return 1;
  return 0;
}

void operand_text(Operand *o, Buf *b) {
  switch (o->kind) {
    case O_TEMP: buf_printf(b, "t%d", o->temp); break;
    case O_VAR:
      if (name_is_shadowed(o->sym)) buf_printf(b, "%s.%d", o->sym->name, o->sym->id);
      else buf_puts(b, o->sym->name);
      break;
    case O_CONST: buf_printf(b, "%lld", o->c); break;
    default: buf_puts(b, "_"); break;
  }
}

static const char *tac_op_text(int op) {
  if (op == OP_NOT) return "not ";
  if (op == OP_NEG) return "-";
  return op_text(op);
}

/* one line of TAC; returns 0 if the instruction prints nothing */
static int tac_line(Tac *c, Buf *b) {
  switch (c->op) {
    case T_COPY: operand_text(&c->x, b); buf_puts(b, " = "); operand_text(&c->y, b); return 1;
    case T_BIN:
      operand_text(&c->x, b); buf_puts(b, " = "); operand_text(&c->y, b);
      buf_printf(b, " %s ", op_text(c->aop)); operand_text(&c->z, b); return 1;
    case T_UN:
      operand_text(&c->x, b); buf_printf(b, " = %s", tac_op_text(c->aop)); operand_text(&c->y, b); return 1;
    case T_LABEL: buf_printf(b, "L%d:", c->label); return 1;
    case T_GOTO: buf_printf(b, "goto L%d", c->label); return 1;
    case T_IFZ: buf_puts(b, "ifFalse "); operand_text(&c->y, b); buf_printf(b, " goto L%d", c->label); return 1;
    case T_IFNZ: buf_puts(b, "if "); operand_text(&c->y, b); buf_printf(b, " goto L%d", c->label); return 1;
    case T_IFREL:
      buf_puts(b, "if "); operand_text(&c->y, b); buf_printf(b, " %s ", op_text(c->aop));
      operand_text(&c->z, b); buf_printf(b, " goto L%d", c->label); return 1;
    case T_PRINT_BEGIN: return 0;
    case T_PARAM_STR: buf_puts(b, "param "); buf_puts(b, c->str->raw); return 1;
    case T_PARAM: buf_puts(b, "param "); operand_text(&c->y, b); return 1;
    case T_PRINT_END: buf_printf(b, "call PRENT, %d", c->aop); return 1;
    case T_STMT:
      if (c->line >= 1 && c->line <= g_nsrc_lines) {
        const char *s = g_src_lines[c->line - 1];
        while (*s == ' ' || *s == '\t') s++;
        buf_printf(b, "# line %d: %s", c->line, s);
      }
      return 1;
    case T_HALT: buf_puts(b, "halt"); return 1;
  }
  return 0;
}

void tac_line_text(Tac *c, Buf *b) { tac_line(c, b); }

/* JSON array of {n, line, text, kind} */
void tac_to_text(TacList *t, Buf *b, int json) {
  int idx = 0, last_stmt_line = -1;
  if (json) buf_putc(b, '[');
  int first = 1;
  for (int i = 0; i < t->n; i++) {
    Tac *c = &t->v[i];
    if (c->dead) continue;
    if (c->op == T_STMT) {                 /* one comment per source line */
      if (c->line == last_stmt_line) continue;
      last_stmt_line = c->line;
    }
    Buf l; buf_init(&l);
    if (!tac_line(c, &l)) { buf_free(&l); continue; }
    const char *kind = c->op == T_LABEL ? "label" : c->op == T_STMT ? "comment" : "instr";
    if (json) {
      if (!first) buf_putc(b, ',');
      first = 0;
      buf_printf(b, "{\"n\":%d,\"line\":%d,\"kind\":\"%s\",\"text\":", c->op == T_STMT || c->op == T_LABEL ? 0 : ++idx, c->line, kind);
      buf_json_str(b, l.s, l.len);
      buf_putc(b, '}');
    } else {
      if (c->op == T_LABEL) buf_printf(b, "%s\n", l.s);
      else if (c->op == T_STMT) buf_printf(b, "    %s\n", l.s);
      else buf_printf(b, "%4d    %s\n", ++idx, l.s);
    }
    buf_free(&l);
  }
  if (json) buf_putc(b, ']');
}
