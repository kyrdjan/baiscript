/* semantic.c - symbol table construction and semantic analysis
 *
 * Rules (C-like):
 *   - every variable must be declared before use (error)
 *   - a name may be declared only once per block (error); an inner block
 *     may redeclare a name from an outer block (it shadows it)
 *   - a variable's scope starts right after its declarator, so
 *     ENTEGER a = a! reads the new, still-unassigned a (as in C)
 * Warnings (modeled on gcc -Wall):
 *   - variable may be used before it is assigned
 *   - variable declared but never used
 *   - assignment used as a condition (did you mean ==?)
 *   - statement with no effect
 *   - division or remainder by constant zero
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>

Symbol **g_syms;
int g_nsyms;
static int g_capsyms;
Scope *g_scopes;
int g_nscopes;
static int g_capscopes;

/* scope stack: each frame holds the symbols declared in it */
typedef struct Frame {
  int scope_id;
  Symbol **syms;
  int n, cap;
  struct Frame *up;
} Frame;
static Frame *top;

/* names reported as undeclared (report each name once) */
static char **undeclared;
static int nundeclared;

static void open_scope(int line, const char *kind) {
  if (g_nscopes == g_capscopes) {
    g_capscopes = g_capscopes ? g_capscopes * 2 : 8;
    g_scopes = realloc(g_scopes, g_capscopes * sizeof(Scope));
  }
  Scope *s = &g_scopes[g_nscopes];
  s->id = g_nscopes;
  s->parent = top ? top->scope_id : -1;
  s->depth = top ? g_scopes[top->scope_id].depth + 1 : 0;
  s->line = line;
  s->kind = kind;
  g_nscopes++;
  Frame *f = xcalloc(1, sizeof(Frame));
  f->scope_id = s->id;
  f->up = top;
  top = f;
}

static void close_scope(void) {
  Frame *f = top;
  for (int i = 0; i < f->n; i++) {
    Symbol *s = f->syms[i];
    if (s->uses > 0 && s->uses == s->self_reads) {
      diag(SEV_WARNING, PH_SEMANTIC, s->decl_line, s->decl_col,
           "variable '%s' is changed but its value is never used", s->name);
    } else if (s->uses == 0) {
      if (s->assigns > (s->has_init ? 1 : 0))
        diag(SEV_WARNING, PH_SEMANTIC, s->decl_line, s->decl_col,
             "variable '%s' is assigned but its value is never used", s->name);
      else
        diag(SEV_WARNING, PH_SEMANTIC, s->decl_line, s->decl_col,
             "variable '%s' is declared but never used", s->name);
    }
  }
  top = f->up;
  free(f->syms);
  free(f);
}

static Symbol *lookup_here(const char *name) {
  for (int i = 0; i < top->n; i++)
    if (strcmp(top->syms[i]->name, name) == 0) return top->syms[i];
  return NULL;
}

static Symbol *lookup(const char *name) {
  for (Frame *f = top; f; f = f->up)
    for (int i = f->n - 1; i >= 0; i--)
      if (strcmp(f->syms[i]->name, name) == 0) return f->syms[i];
  return NULL;
}

static Symbol *declare(Node *d) {
  Symbol *prev = lookup_here(d->name);
  if (prev) {
    diag(SEV_ERROR, PH_SEMANTIC, d->line, d->col,
         "redeclaration of '%s' in the same block (first declared on line %d)", d->name, prev->decl_line);
    return prev;
  }
  Symbol *s = xcalloc(1, sizeof(Symbol));
  s->id = g_nsyms + 1;
  s->name = d->name;
  s->type = "ENTEGER";
  s->scope_id = top->scope_id;
  s->depth = g_scopes[top->scope_id].depth;
  s->decl_line = d->line;
  s->decl_col = d->col;
  snprintf(s->label, sizeof s->label, "v%d_%s", s->id, d->name);
  if (g_nsyms == g_capsyms) {
    g_capsyms = g_capsyms ? g_capsyms * 2 : 16;
    g_syms = realloc(g_syms, g_capsyms * sizeof(Symbol *));
  }
  g_syms[g_nsyms++] = s;
  if (top->n == top->cap) {
    top->cap = top->cap ? top->cap * 2 : 8;
    top->syms = realloc(top->syms, top->cap * sizeof(Symbol *));
  }
  top->syms[top->n++] = s;
  return s;
}

static Symbol *resolve(const char *name, int line, int col) {
  Symbol *s = lookup(name);
  if (!s) {
    for (int i = 0; i < nundeclared; i++)
      if (strcmp(undeclared[i], name) == 0) return NULL;
    undeclared = realloc(undeclared, (nundeclared + 1) * sizeof(char *));
    undeclared[nundeclared++] = (char *)name;
    const char **known = xmalloc((g_nsyms + 1) * sizeof(char *));
    for (int i = 0; i < g_nsyms; i++) known[i] = g_syms[i]->name;
    char msg[700];
    undeclared_message(name, known, g_nsyms, msg, sizeof msg);
    free(known);
    diag(SEV_ERROR, PH_SEMANTIC, line, col, "%s", msg);
  }
  return s;
}

static Symbol *self_target;   /* variable updated by the current statement (a++, a = a + 1) */

/* warn once per symbol when it is read before any assignment */
static void check_read(Symbol *s, int line, int col) {
  if (!s) return;
  s->uses++;
  if (s == self_target) s->self_reads++;
  if (s->assigns == 0 && !s->warned) {
    diag(SEV_WARNING, PH_SEMANTIC, line, col,
         "'%s' may be used before it is assigned a value (it starts as 0)", s->name);
    s->warned = 1;
  }
}
static void mark_assign(Symbol *s) {
  if (!s) return;
  s->assigns++;
}

static void visit_expr(Node *n);

/* value of a constant expression (no variables), for warnings only */
static int const_value(Node *n, i64 *v) {
  if (!n) return 0;
  i64 a, b;
  switch (n->kind) {
    case N_INT: *v = n->ival; return 1;
    case N_UNOP:
      if (!const_value(n->a, &a)) return 0;
      *v = n->op == OP_NEG ? (i64)(0ULL - (u64)a) : n->op == OP_NOT ? (a == 0) : a;
      return 1;
    case N_BINOP:
      if (!const_value(n->a, &a) || !const_value(n->b, &b)) return 0;
      return bai_eval_binop(n->op, a, b, v);
    default: return 0;
  }
}
static int is_const_zero(Node *n) { i64 v; return const_value(n, &v) && v == 0; }

static void visit_cond(Node *c) {
  if (c && c->kind == N_ASSIGN && c->op == 0 && !c->paren)
    diag(SEV_WARNING, PH_SEMANTIC, c->line, c->col,
         "assignment used as a condition; did you mean '=='? (wrap it in extra parentheses to silence this)");
  visit_expr(c);
}

static void visit_expr(Node *n) {
  if (!n) return;
  switch (n->kind) {
    case N_INT:
      if (n->ival == (-9223372036854775807LL - 1) && !n->op)
        diag(SEV_ERROR, PH_SEMANTIC, n->line, n->col,
             "integer literal 9223372036854775808 is too large (the largest ENTEGER is 9223372036854775807; "
             "only -9223372036854775808 can be written)");
      break;
    case N_STR: break;
    case N_VAR:
      n->sym = resolve(n->name, n->line, n->col);
      check_read(n->sym, n->line, n->col);
      break;
    case N_BINOP:
      visit_expr(n->a);
      visit_expr(n->b);
      {
        i64 a, b, r;
        if ((n->op == OP_ADD || n->op == OP_SUB || n->op == OP_MUL) && const_value(n->a, &a) && const_value(n->b, &b)) {
          int ovf = n->op == OP_ADD ? __builtin_add_overflow(a, b, &r) :
                    n->op == OP_SUB ? __builtin_sub_overflow(a, b, &r) : __builtin_mul_overflow(a, b, &r);
          if (ovf)
            diag(SEV_WARNING, PH_SEMANTIC, n->line, n->col,
                 "integer overflow: %lld %c %lld does not fit in an ENTEGER, so it wraps around to %lld",
                 a, n->op == OP_ADD ? '+' : n->op == OP_SUB ? '-' : '*', b, r);
        }
      }
      if ((n->op == OP_DIV || n->op == OP_MOD) && is_const_zero(n->b))
        diag(SEV_WARNING, PH_SEMANTIC, n->line, n->col,
             "%s by zero: the program will stop with a runtime error here", n->op == OP_DIV ? "division" : "remainder");
      break;
    case N_UNOP:
      visit_expr(n->a);
      {
        i64 a;
        if (n->op == OP_NEG && const_value(n->a, &a) && a == (-9223372036854775807LL - 1) &&
            !(n->a->kind == N_INT))
          diag(SEV_WARNING, PH_SEMANTIC, n->line, n->col,
               "integer overflow: -(-9223372036854775808) does not fit in an ENTEGER, so it stays -9223372036854775808");
      }
      break;
    case N_AND: case N_OR:
      visit_expr(n->a);
      visit_expr(n->b);
      break;
    case N_COMMA:
      visit_expr(n->a);
      visit_expr(n->b);
      if (!node_has_side_effects(n->a))
        diag(SEV_WARNING, PH_SEMANTIC, n->a->line, n->a->col, "the left side of ',' has no effect");
      break;
    case N_ASSIGN:
      visit_expr(n->a);
      n->sym = resolve(n->name, n->line, n->col);
      if (n->op) check_read(n->sym, n->line, n->col); /* x += e reads x */
      mark_assign(n->sym);
      if ((n->op == OP_DIV || n->op == OP_MOD) && is_const_zero(n->a))
        diag(SEV_WARNING, PH_SEMANTIC, n->line, n->col,
             "%s by zero: the program will stop with a runtime error here", n->op == OP_DIV ? "division" : "remainder");
      break;
    case N_INCDEC:
      n->sym = resolve(n->name, n->line, n->col);
      check_read(n->sym, n->line, n->col);
      mark_assign(n->sym);
      break;
    default: break;
  }
}

/* As in C, a declaration is not a statement: it cannot be a bare IF/loop body. */
static void check_body(Node *body, const char *what) {
  if (body && body->kind == N_DECL)
    diag(SEV_ERROR, PH_SEMANTIC, body->line, body->col,
         "a declaration cannot be the body of %s; put it inside a block: { ENTEGER ...! }", what);
}

static void visit_stmt(Node *n) {
  if (!n) return;
  switch (n->kind) {
    case N_PROGRAM:
      for (int i = 0; i < n->nkids; i++) visit_stmt(n->kids[i]);
      break;
    case N_BLOCK:
      open_scope(n->line, "block");
      for (int i = 0; i < n->nkids; i++) visit_stmt(n->kids[i]);
      close_scope();
      break;
    case N_DECL:
      for (int i = 0; i < n->nkids; i++) {
        Node *d = n->kids[i];
        Symbol *s = declare(d);
        d->sym = s;
        if (d->a) {
          visit_expr(d->a);
          s->has_init = 1;
          mark_assign(s);
        }
      }
      break;
    case N_PRINT:
      for (int i = 0; i < n->nkids; i++) visit_expr(n->kids[i]);
      break;
    case N_IF:
      visit_cond(n->a);
      check_body(n->b, "KUNG");
      check_body(n->c, "KUNDILI");
      if (n->b && n->b->kind == N_EMPTY && !n->c)
        diag(SEV_WARNING, PH_SEMANTIC, n->b->line, n->b->col,
             "empty KUNG body: the '!' right after ')' ends the KUNG, so the next statement always runs");
      if (n->c && n->c->kind == N_EMPTY)
        diag(SEV_WARNING, PH_SEMANTIC, n->c->line, n->c->col, "empty KUNDILI body: the '!' right after KUNDILI ends it");
      visit_stmt(n->b);
      visit_stmt(n->c);
      break;
    case N_WHILE:
      visit_cond(n->a);
      check_body(n->b, "SAMTANG");
      if (n->b && n->b->kind == N_EMPTY && !node_has_side_effects(n->a))
        diag(SEV_WARNING, PH_SEMANTIC, n->b->line, n->b->col,
             "empty SAMTANG body: the '!' right after ')' ends the loop, and nothing in it changes the condition "
             "(if the condition is true the loop never ends)");
      visit_stmt(n->b);
      break;
    case N_EXPR_STMT:
      /* a++ / a += 1 / a = a + 1 as a statement: those reads only feed a itself */
      self_target = NULL;
      if (n->a && (n->a->kind == N_INCDEC || n->a->kind == N_ASSIGN) && n->a->name) self_target = lookup(n->a->name);
      visit_expr(n->a);
      self_target = NULL;
      if (!node_has_side_effects(n->a)) {
        if (n->a->kind == N_BINOP && n->a->op == OP_EQ)
          diag(SEV_WARNING, PH_SEMANTIC, n->a->line, n->a->col,
               "comparison has no effect; did you mean '=' (assignment)?");
        else
          diag(SEV_WARNING, PH_SEMANTIC, n->line, n->col, "statement has no effect");
      }
      break;
    case N_EMPTY: break;
    default: break;
  }
}

void semantic_analyze(Node *prog) {
  top = NULL;
  nundeclared = 0;
  open_scope(1, "global");
  visit_stmt(prog);
  close_scope();
}
