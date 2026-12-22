/* mips.c - target code generation (MIPS64, EduMIPS64 syntax) and assembler
 *
 * Register conventions used by the generated code:
 *   r0        always zero
 *   r2, r3    operand scratch registers
 *   r4        result scratch register
 *   r5        source line number passed to the division-by-zero handler
 *   r8..r25   TAC temporaries (linear-scan allocation, spill to memory)
 *   r14       SYSCALL parameter pointer (set just before SYSCALL 5)
 *
 * Variables live in the .data section as 64-bit .word cells.
 * PRENT becomes one printf (SYSCALL 5): the format string is built at
 * compile time ("%d" for each integer item), the integer values are
 * stored in the parameter cells prm1, prm2, ... and prm0 holds the
 * address of the format string.
 *
 * Every branch and jump is followed by a NOP, so the program behaves the
 * same whether or not EduMIPS64's branch delay slot option is enabled.
 * Only instructions available in every EduMIPS64 version are used.
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>

#define R_A 2
#define R_B 3
#define R_D 4
#define R_LINE 5
#define R_PARAM 14
#define FIRST_TEMP_REG 8
#define LAST_TEMP_REG 25

static Program *P;
static TacList *TL;

/* temp allocation */
static int *temp_reg;     /* register or 0 */
static int *temp_spill;   /* data item index or -1 */
static int *temp_last;    /* last TAC index that touches the temp */
static int reg_busy[32];

static int *tac_label_map; /* TAC label number -> code label index */
static int div_label = -1;
static int need_div = 0;
static int max_slot = 0;   /* highest prmN used */
static int prm_items[64];  /* data index of prm0..prm63 */
static int nfmt = 0, nspill = 0;
static const char *pending_comment;
static int cur_line;

/* ------------------------------------------------------------ program building */
static MInstr *add_instr(MOp op) {
  if (P->ncode == P->capcode) {
    P->capcode = P->capcode ? P->capcode * 2 : 128;
    P->code = realloc(P->code, P->capcode * sizeof(MInstr));
  }
  MInstr *m = &P->code[P->ncode++];
  memset(m, 0, sizeof *m);
  m->op = op;
  m->code_label = -1;
  m->data_label = -1;
  m->line = cur_line;
  if (pending_comment && op != M_LABEL && op != M_COMMENT) {
    m->comment = xstrdup(pending_comment);
    pending_comment = NULL;
  }
  return m;
}

static int add_data(const char *label, DataKind k) {
  if (P->ndata == P->capdata) {
    P->capdata = P->capdata ? P->capdata * 2 : 32;
    P->data = realloc(P->data, P->capdata * sizeof(DataItem));
  }
  DataItem *d = &P->data[P->ndata];
  memset(d, 0, sizeof *d);
  snprintf(d->label, sizeof d->label, "%s", label);
  d->kind = k;
  return P->ndata++;
}

static int new_code_label(const char *name) {
  P->label_names = realloc(P->label_names, (P->nlabels + 1) * sizeof(char *));
  P->label_names[P->nlabels] = xstrdup(name);
  return P->nlabels++;
}

static void rrr(MOp op, int rd, int rs, int rt) { MInstr *m = add_instr(op); m->rd = rd; m->rs = rs; m->rt = rt; }
static void rri(MOp op, int rt, int rs, i64 imm) { MInstr *m = add_instr(op); m->rt = rt; m->rs = rs; m->imm = imm; }
static void mem_op(MOp op, int rt, int data_item, i64 offset) {
  MInstr *m = add_instr(op);
  m->rt = rt; m->rs = 0; m->data_label = data_item; m->imm = offset;
}
static void la(int rt, int data_item) { /* daddiu rt, r0, label */
  MInstr *m = add_instr(M_DADDIU);
  m->rt = rt; m->rs = 0; m->data_label = data_item;
}
static void branch(MOp op, int rs, int rt, int label) {
  MInstr *m = add_instr(op);
  m->rs = rs; m->rt = rt; m->code_label = label;
  add_instr(M_NOP);
}
static void jump(int label) {
  MInstr *m = add_instr(M_J);
  m->code_label = label;
  add_instr(M_NOP);
}
static void comment_line(const char *text) {
  MInstr *m = add_instr(M_COMMENT);
  m->comment = xstrdup(text);
}
static int fits16(i64 v) { return v >= -32768 && v <= 32767; }

/* load a 64-bit constant using only DADDIU and DSLL (works in every EduMIPS64 version) */
static void li(int r, i64 c) {
  if (fits16(c)) { rri(M_DADDIU, r, 0, c); return; }
  int s[4];
  __int128 v = c;
  for (int k = 0; k < 4; k++) {
    int lo = (int)(v & 0xFFFF);
    if (lo >= 32768) lo -= 65536;
    s[k] = lo;
    v = (v - lo) >> 16;
  }
  int top = 3;
  while (top > 0 && s[top] == 0) top--;
  rri(M_DADDIU, r, 0, s[top]);
  for (int k = top - 1; k >= 0; k--) {
    MInstr *m = add_instr(M_DSLL);
    m->rd = r; m->rt = r; m->imm = 16;
    if (s[k]) rri(M_DADDIU, r, r, s[k]);
  }
}

static int spill_slot(void) {
  char name[32];
  snprintf(name, sizeof name, "spill%d", ++nspill);
  int d = add_data(name, D_WORD);
  P->data[d].comment = xstrdup("spilled temporary");
  return d;
}

static int prm(int slot) {
  if (slot > 63) slot = 63;
  if (slot > max_slot) max_slot = slot;
  return prm_items[slot];
}

/* ------------------------------------------------------------ operands */
static int var_item(Symbol *s) { return (int)s->address; } /* address field temporarily holds the data index */

static int temp_location(int t) {
  if (temp_reg[t] || temp_spill[t] >= 0) return 1;
  for (int r = FIRST_TEMP_REG; r <= LAST_TEMP_REG; r++) {
    if (!reg_busy[r]) {
      reg_busy[r] = t;
      temp_reg[t] = r;
      return 1;
    }
  }
  temp_spill[t] = spill_slot();
  return 1;
}

/* returns the register holding o (loading into 'scratch' if needed) */
static int load(Operand *o, int scratch) {
  switch (o->kind) {
    case O_CONST:
      if (o->c == 0) return 0;
      li(scratch, o->c);
      return scratch;
    case O_VAR:
      mem_op(M_LD, scratch, var_item(o->sym), 0);
      return scratch;
    case O_TEMP:
      temp_location(o->temp);
      if (temp_reg[o->temp]) return temp_reg[o->temp];
      mem_op(M_LD, scratch, temp_spill[o->temp], 0);
      return scratch;
    default:
      return 0;
  }
}

/* register that will receive the value of x */
static int dest(Operand *x) {
  if (x->kind == O_TEMP) {
    temp_location(x->temp);
    if (temp_reg[x->temp]) return temp_reg[x->temp];
  }
  return R_D;
}
/* write back if x lives in memory */
static void store(Operand *x, int reg) {
  if (x->kind == O_VAR) mem_op(M_SD, reg, var_item(x->sym), 0);
  else if (x->kind == O_TEMP && !temp_reg[x->temp]) mem_op(M_SD, reg, temp_spill[x->temp], 0);
}

static void release_dead_temps(int i) {
  for (int r = FIRST_TEMP_REG; r <= LAST_TEMP_REG; r++) {
    int t = reg_busy[r];
    if (t && temp_last[t] <= i) reg_busy[r] = 0;
  }
}

/* ------------------------------------------------------------ format strings */
static Buf fmt;
static int in_print = 0, slot = 0;

static int string_is_safe_for_asciiz(const char *s, int n) {
  /* EduMIPS64 collapses ", " / " ," / double spaces and cuts at ';' even
   * inside .asciiz strings, and '#include' triggers its preprocessor. */
  for (int i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c == ';' || c == '#' || c == '\r') return 0;
    if (c != '\n' && c != '\t' && (c < 0x20 || c > 0x7e)) return 0;
    if (i + 1 < n) {
      if (c == ',' && s[i + 1] == ' ') return 0;
      if (c == ' ' && (s[i + 1] == ',' || s[i + 1] == ' ')) return 0;
    }
    if (c == '\t') return 0; /* tabs are turned into spaces by the parser */
  }
  return 1;
}

static int add_string_item(const char *label, const char *bytes, int n, const char *comment) {
  int d = add_data(label, string_is_safe_for_asciiz(bytes, n) ? D_ASCIIZ : D_BYTES);
  P->data[d].bytes = xstrndup(bytes, n);
  P->data[d].nbytes = n;
  P->data[d].comment = comment ? xstrdup(comment) : NULL;
  return d;
}

/* ------------------------------------------------------------ TAC -> MIPS */
static void gen_bin(Tac *c) {
  int rd = dest(&c->x);
  Operand *y = &c->y, *z = &c->z;
  int zc = z->kind == O_CONST, yc = y->kind == O_CONST;
  switch (c->aop) {
    case OP_ADD:
      if (zc && fits16(z->c)) { int ry = load(y, R_A); rri(M_DADDIU, rd, ry, z->c); break; }
      if (yc && fits16(y->c)) { int rz = load(z, R_B); rri(M_DADDIU, rd, rz, y->c); break; }
      { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_DADDU, rd, ry, rz); }
      break;
    case OP_SUB:
      if (zc && fits16(-z->c) && z->c != (i64)0x8000000000000000ULL) { int ry = load(y, R_A); rri(M_DADDIU, rd, ry, -z->c); break; }
      { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_DSUBU, rd, ry, rz); }
      break;
    case OP_MUL: {
      int ry = load(y, R_A), rz = load(z, R_B);
      MInstr *m = add_instr(M_DMULT); m->rs = ry; m->rt = rz;
      rrr(M_MFLO, rd, 0, 0);
      break;
    }
    case OP_DIV: case OP_MOD: {
      int ry = load(y, R_A), rz = load(z, R_B);
      if (!(zc && z->c != 0)) {
        need_div = 1;
        rri(M_DADDIU, R_LINE, 0, c->line);
        branch(M_BEQ, rz, 0, div_label);
      }
      MInstr *m = add_instr(M_DDIV); m->rs = ry; m->rt = rz;
      rrr(c->aop == OP_DIV ? M_MFLO : M_MFHI, rd, 0, 0);
      break;
    }
    case OP_LT:
      if (zc && fits16(z->c)) { int ry = load(y, R_A); rri(M_SLTI, rd, ry, z->c); break; }
      { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, rd, ry, rz); }
      break;
    case OP_GT: { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, rd, rz, ry); break; }
    case OP_LE: { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, rd, rz, ry); rri(M_XORI, rd, rd, 1); break; }
    case OP_GE:
      if (zc && fits16(z->c)) { int ry = load(y, R_A); rri(M_SLTI, rd, ry, z->c); rri(M_XORI, rd, rd, 1); break; }
      { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, rd, ry, rz); rri(M_XORI, rd, rd, 1); }
      break;
    case OP_EQ: { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_XOR, rd, ry, rz); rri(M_SLTIU, rd, rd, 1); break; }
    case OP_NE: { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_XOR, rd, ry, rz); rrr(M_SLTU, rd, 0, rd); break; }
  }
  store(&c->x, rd);
}

static void gen_ifrel(Tac *c, int L) {
  Operand *y = &c->y, *z = &c->z;
  if (y->kind == O_CONST && z->kind == O_CONST) {
    i64 r = 0;
    extern int bai_eval_binop(int, i64, i64, i64 *);
    bai_eval_binop(c->aop, y->c, z->c, &r);
    if (r) jump(L);
    return;
  }
  int zc = z->kind == O_CONST && fits16(z->c);
  switch (c->aop) {
    case OP_EQ: { int ry = load(y, R_A), rz = load(z, R_B); branch(M_BEQ, ry, rz, L); break; }
    case OP_NE: { int ry = load(y, R_A), rz = load(z, R_B); branch(M_BNE, ry, rz, L); break; }
    case OP_LT:
      if (zc) { int ry = load(y, R_A); rri(M_SLTI, R_D, ry, z->c); }
      else { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, R_D, ry, rz); }
      branch(M_BNE, R_D, 0, L);
      break;
    case OP_GE:
      if (zc) { int ry = load(y, R_A); rri(M_SLTI, R_D, ry, z->c); }
      else { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, R_D, ry, rz); }
      branch(M_BEQ, R_D, 0, L);
      break;
    case OP_GT: { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, R_D, rz, ry); branch(M_BNE, R_D, 0, L); break; }
    case OP_LE: { int ry = load(y, R_A), rz = load(z, R_B); rrr(M_SLT, R_D, rz, ry); branch(M_BEQ, R_D, 0, L); break; }
  }
}

static int fmt_count = 0;
static int last_stmt_line = -1;

/* emit one printf (SYSCALL 5) for the format built so far */
static void flush_print(void) {
  if (fmt.len == 0) return;
  char label[32];
  snprintf(label, sizeof label, "fmt%d", ++fmt_count);
  int d = add_string_item(label, fmt.s, fmt.len, NULL);
  la(R_A, d);
  mem_op(M_SD, R_A, prm(0), 0);
  la(R_PARAM, prm(0));
  rri(M_SYSCALL, 0, 0, 5);
  buf_free(&fmt); buf_init(&fmt);
  slot = 0;
}

static void gen_tac(Tac *c, int i) {
  cur_line = c->line;
  int L = c->label >= 0 && c->op != T_STMT ? tac_label_map[c->label] : -1;
  switch (c->op) {
    case T_STMT: {
      if (c->line == last_stmt_line) break;  /* one comment per source line */
      last_stmt_line = c->line;
      if (c->line >= 1 && c->line <= g_nsrc_lines) {
        const char *s = g_src_lines[c->line - 1];
        while (*s == ' ' || *s == '\t') s++;
        Buf b; buf_init(&b);
        buf_printf(&b, "line %d: ", c->line);
        for (const char *p = s; *p; p++) {
          if (*p == '#') buf_puts(&b, "# "); else buf_putc(&b, *p);
        }
        comment_line(b.s);
        buf_free(&b);
      }
      break;
    }
    case T_COPY: {
      int rd = dest(&c->x);
      if (c->x.kind == O_VAR && c->y.kind == O_CONST && c->y.c == 0) {
        mem_op(M_SD, 0, var_item(c->x.sym), 0);
        break;
      }
      if (rd == R_D) { /* destination in memory */
        int ry = load(&c->y, R_A);
        store(&c->x, ry);
      } else {
        if (c->y.kind == O_CONST) li(rd, c->y.c);
        else if (c->y.kind == O_VAR) mem_op(M_LD, rd, var_item(c->y.sym), 0);
        else { int ry = load(&c->y, R_A); rrr(M_DADDU, rd, ry, 0); }
      }
      break;
    }
    case T_BIN: gen_bin(c); break;
    case T_UN: {
      int rd = dest(&c->x);
      int ry = load(&c->y, R_A);
      if (c->aop == OP_NEG) rrr(M_DSUBU, rd, 0, ry);
      else rri(M_SLTIU, rd, ry, 1);
      store(&c->x, rd);
      break;
    }
    case T_LABEL: {
      MInstr *m = add_instr(M_LABEL);
      m->code_label = L;
      break;
    }
    case T_GOTO: jump(L); break;
    case T_IFZ: case T_IFNZ:
      if (c->y.kind == O_CONST) {
        if ((c->op == T_IFZ) == (c->y.c == 0)) jump(L);
      } else {
        int ry = load(&c->y, R_A);
        branch(c->op == T_IFZ ? M_BEQ : M_BNE, ry, 0, L);
      }
      break;
    case T_IFREL: gen_ifrel(c, L); break;
    case T_PRINT_BEGIN:
      buf_free(&fmt); buf_init(&fmt);
      in_print = 1; slot = 0;
      break;
    case T_PARAM_STR:
      for (int k = 0; k < c->str->slen; k++) {
        if (c->str->str[k] == '%') buf_putc(&fmt, '%');
        buf_putc(&fmt, c->str->str[k]);
      }
      break;
    case T_PARAM: {
      if (slot == 63) flush_print(); /* printf block is full: print what we have and continue */
      int ry = load(&c->y, R_A);
      slot++;
      mem_op(M_SD, ry, prm(slot), 0);
      buf_puts(&fmt, "%d");
      break;
    }
    case T_PRINT_END: {
      in_print = 0;
      if (fmt.len == 0) { comment_line("(nothing to print)"); break; }
      flush_print();
      break;
    }
    case T_HALT:
      comment_line("end of program");
      rri(M_SYSCALL, 0, 0, 0);
      break;
  }
  release_dead_temps(i);
}

static void note_temp(Operand *o, int i) {
  if (o->kind == O_TEMP && i > temp_last[o->temp]) temp_last[o->temp] = i;
}

void codegen_mips(TacList *t, Program *p) {
  memset(p, 0, sizeof *p);
  P = p; TL = t;
  memset(reg_busy, 0, sizeof reg_busy);
  need_div = 0; max_slot = 0; nfmt = 0; nspill = 0; fmt_count = 0; last_stmt_line = -1;
  pending_comment = NULL;
  buf_init(&fmt);

  temp_reg = xcalloc(t->ntemps + 2, sizeof(int));
  temp_spill = xmalloc((t->ntemps + 2) * sizeof(int));
  temp_last = xcalloc(t->ntemps + 2, sizeof(int));
  for (int k = 0; k <= t->ntemps + 1; k++) temp_spill[k] = -1;
  for (int i = 0; i < t->n; i++) {
    if (t->v[i].dead) continue;
    note_temp(&t->v[i].x, i); note_temp(&t->v[i].y, i); note_temp(&t->v[i].z, i);
  }

  /* data: one 64-bit cell per variable */
  for (int s = 0; s < g_nsyms; s++) {
    Symbol *sym = g_syms[s];
    int d = add_data(sym->label, D_WORD);
    char cm[200];
    snprintf(cm, sizeof cm, "ENTEGER %s (declared on line %d)", sym->name, sym->decl_line);
    P->data[d].comment = xstrdup(cm);
    sym->address = d;
  }
  /* parameter block for printf: prm0 = format address, prm1.. = values */
  for (int k = 0; k < 64; k++) prm_items[k] = -1;
  int maxparams = 1;
  { int cur = 0;
    for (int i = 0; i < t->n; i++) {
      if (t->v[i].dead) continue;
      if (t->v[i].op == T_PRINT_BEGIN) cur = 0;
      if (t->v[i].op == T_PARAM) { cur++; if (cur > maxparams) maxparams = cur; }
    } }
  if (maxparams > 63) maxparams = 63;
  for (int k = 0; k <= maxparams; k++) {
    char name[16];
    snprintf(name, sizeof name, "prm%d", k);
    prm_items[k] = add_data(name, D_WORD);
    P->data[prm_items[k]].comment = xstrdup(k == 0 ? "printf: address of the format string" : "printf: integer argument");
  }

  /* code labels */
  tac_label_map = xmalloc((t->nlabels + 2) * sizeof(int));
  for (int k = 0; k <= t->nlabels; k++) {
    char name[32];
    snprintf(name, sizeof name, "L%d", k);
    tac_label_map[k] = new_code_label(name);
  }
  div_label = new_code_label("div_by_zero");

  for (int i = 0; i < t->n; i++) {
    Tac *c = &t->v[i];
    if (c->dead) continue;
    if (c->op != T_STMT && c->op != T_LABEL && c->op != T_PRINT_BEGIN) {
      static Buf cb;
      buf_free(&cb); buf_init(&cb);
      extern void tac_line_text(Tac *, Buf *);
      tac_line_text(c, &cb);
      pending_comment = cb.len ? cb.s : NULL;
      if (c->op == T_PARAM_STR) pending_comment = NULL;
    }
    gen_tac(c, i);
  }
  pending_comment = NULL;

  if (need_div) {
    comment_line("runtime error handler: division or remainder by zero (r5 = source line)");
    MInstr *m = add_instr(M_LABEL);
    m->code_label = div_label;
    const char *text = "\nRuntime error [line %d]: division by zero\n";
    int msg = add_string_item("msg_div0", text, (int)strlen(text), NULL);
    mem_op(M_SD, R_LINE, prm(1), 0);
    la(R_A, msg);
    mem_op(M_SD, R_A, prm(0), 0);
    la(R_PARAM, prm(0));
    rri(M_SYSCALL, 0, 0, 5);
    rri(M_SYSCALL, 0, 0, 0);
  }
  buf_free(&fmt);
  free(temp_reg); free(temp_spill); free(temp_last); free(tac_label_map);
}

/* ------------------------------------------------------------ assembler */
static int item_size(DataItem *d) {
  switch (d->kind) {
    case D_WORD: return 8;
    case D_ASCIIZ: case D_BYTES: return ((d->nbytes + 1) + 7) / 8 * 8;
    case D_SPACE: return (int)((d->value + 7) / 8 * 8);
  }
  return 8;
}

static uint32_t R(int rs, int rt, int rd, int sa, int funct) {
  return ((uint32_t)rs << 21) | ((uint32_t)rt << 16) | ((uint32_t)rd << 11) | ((uint32_t)sa << 6) | (uint32_t)funct;
}
static uint32_t I(int op, int rs, int rt, i64 imm) {
  return ((uint32_t)op << 26) | ((uint32_t)rs << 21) | ((uint32_t)rt << 16) | ((uint32_t)imm & 0xFFFF);
}

void assemble(Program *p) {
  int addr = 0;
  for (int i = 0; i < p->ndata; i++) {
    p->data[i].addr = addr;
    p->data[i].size = item_size(&p->data[i]);
    addr += p->data[i].size;
  }
  p->data_size = addr;

  int *label_addr = xmalloc((p->nlabels + 1) * sizeof(int));
  for (int i = 0; i < p->nlabels; i++) label_addr[i] = -1;
  int pc = 0;
  for (int i = 0; i < p->ncode; i++) {
    MInstr *m = &p->code[i];
    if (m->op == M_COMMENT) { m->addr = pc; continue; }
    if (m->op == M_LABEL) { m->addr = pc; label_addr[m->code_label] = pc; continue; }
    m->addr = pc;
    pc += 4;
  }
  p->code_size = pc;
  p->div_addr = (div_label >= 0 && label_addr[div_label] >= 0 && need_div) ? label_addr[div_label] : -1;

  for (int i = 0; i < p->ncode; i++) {
    MInstr *m = &p->code[i];
    i64 imm = m->imm;
    if (m->data_label >= 0) imm = p->data[m->data_label].addr + m->imm;
    int target = m->code_label >= 0 ? label_addr[m->code_label] : 0;
    switch (m->op) {
      case M_DADDU:  m->word = R(m->rs, m->rt, m->rd, 0, 0x2D); break;
      case M_DSUBU:  m->word = R(m->rs, m->rt, m->rd, 0, 0x2F); break;
      case M_DMULT:  m->word = R(m->rs, m->rt, 0, 0, 0x1C); break;
      case M_DDIV:   m->word = R(m->rs, m->rt, 0, 0, 0x1E); break;
      case M_MFLO:   m->word = R(0, 0, m->rd, 0, 0x12); break;
      case M_MFHI:   m->word = R(0, 0, m->rd, 0, 0x10); break;
      case M_SLT:    m->word = R(m->rs, m->rt, m->rd, 0, 0x2A); break;
      case M_SLTU:   m->word = R(m->rs, m->rt, m->rd, 0, 0x2B); break;
      case M_XOR:    m->word = R(m->rs, m->rt, m->rd, 0, 0x26); break;
      case M_OR:     m->word = R(m->rs, m->rt, m->rd, 0, 0x25); break;
      case M_AND:    m->word = R(m->rs, m->rt, m->rd, 0, 0x24); break;
      case M_DSLL:   m->word = R(0, m->rt, m->rd, (int)m->imm, 0x38); break;
      case M_DADDIU: m->word = I(0x19, m->rs, m->rt, imm); m->imm = imm; break;
      case M_SLTI:   m->word = I(0x0A, m->rs, m->rt, imm); break;
      case M_SLTIU:  m->word = I(0x0B, m->rs, m->rt, imm); break;
      case M_XORI:   m->word = I(0x0E, m->rs, m->rt, imm); break;
      case M_LD:     m->word = I(0x37, m->rs, m->rt, imm); break;
      case M_SD:     m->word = I(0x3F, m->rs, m->rt, imm); break;
      case M_BEQ:    m->word = I(0x04, m->rs, m->rt, (target - (m->addr + 4)) / 4); break;
      case M_BNE:    m->word = I(0x05, m->rs, m->rt, (target - (m->addr + 4)) / 4); break;
      case M_J:      m->word = (0x02u << 26) | (((uint32_t)target >> 2) & 0x3FFFFFF); break;
      case M_SYSCALL: m->word = ((uint32_t)(m->imm & 0xFFFFF) << 6) | 0x0C; break;
      case M_NOP:    m->word = 0; break;
      default: break;
    }
  }
  free(label_addr);
}

/* ------------------------------------------------------------ text */
static const char *mnemonic(MOp op) {
  switch (op) {
    case M_DADDU: return "daddu"; case M_DSUBU: return "dsubu"; case M_DMULT: return "dmult";
    case M_DDIV: return "ddiv"; case M_MFLO: return "mflo"; case M_MFHI: return "mfhi";
    case M_SLT: return "slt"; case M_SLTU: return "sltu"; case M_XOR: return "xor";
    case M_OR: return "or"; case M_AND: return "and"; case M_DSLL: return "dsll";
    case M_DADDIU: return "daddiu"; case M_SLTI: return "slti"; case M_SLTIU: return "sltiu";
    case M_XORI: return "xori"; case M_LD: return "ld"; case M_SD: return "sd";
    case M_BEQ: return "beq"; case M_BNE: return "bne"; case M_J: return "j";
    case M_SYSCALL: return "syscall"; case M_NOP: return "nop";
    default: return "";
  }
}

void instr_text(Program *p, MInstr *m, Buf *b) {
  const char *mn = mnemonic(m->op);
  switch (m->op) {
    case M_DADDU: case M_DSUBU: case M_SLT: case M_SLTU: case M_XOR: case M_OR: case M_AND:
      buf_printf(b, "%s r%d, r%d, r%d", mn, m->rd, m->rs, m->rt); break;
    case M_DMULT: case M_DDIV: buf_printf(b, "%s r%d, r%d", mn, m->rs, m->rt); break;
    case M_MFLO: case M_MFHI: buf_printf(b, "%s r%d", mn, m->rd); break;
    case M_DSLL: buf_printf(b, "%s r%d, r%d, %lld", mn, m->rd, m->rt, m->imm); break;
    case M_DADDIU: case M_SLTI: case M_SLTIU: case M_XORI:
      if (m->data_label >= 0) buf_printf(b, "%s r%d, r%d, %s", mn, m->rt, m->rs, p->data[m->data_label].label);
      else buf_printf(b, "%s r%d, r%d, %lld", mn, m->rt, m->rs, m->imm);
      break;
    case M_LD: case M_SD:
      if (m->data_label >= 0) buf_printf(b, "%s r%d, %s(r%d)", mn, m->rt, p->data[m->data_label].label, m->rs);
      else buf_printf(b, "%s r%d, %lld(r%d)", mn, m->rt, m->imm, m->rs);
      break;
    case M_BEQ: case M_BNE:
      buf_printf(b, "%s r%d, r%d, %s", mn, m->rs, m->rt, p->label_names[m->code_label]); break;
    case M_J: buf_printf(b, "%s %s", mn, p->label_names[m->code_label]); break;
    case M_SYSCALL: buf_printf(b, "%s %lld", mn, m->imm); break;
    case M_NOP: buf_puts(b, mn); break;
    default: break;
  }
}

static void asciiz_text(Buf *b, const char *s, int n) {
  buf_putc(b, '"');
  for (int i = 0; i < n; i++) {
    char c = s[i];
    if (c == '\n') buf_puts(b, "\\n");
    else if (c == '\t') buf_puts(b, "\\t");
    else if (c == '"') buf_puts(b, "\\\"");
    else if (c == '\\') buf_puts(b, "\\\\");
    else buf_putc(b, c);
  }
  buf_putc(b, '"');
}

/* readable rendering of a byte string for comments (no ';' issues inside comments) */
static void comment_string(Buf *b, const char *s, int n) {
  buf_putc(b, '"');
  for (int i = 0; i < n; i++) {
    char c = s[i];
    if (c == '\n') buf_puts(b, "\\n");
    else if (c == '\t') buf_puts(b, "\\t");
    else if (c == '\r') buf_puts(b, "\\r");
    else if (c == '#') buf_puts(b, "# ");
    else buf_putc(b, c);
  }
  buf_putc(b, '"');
}

void data_directive_text(DataItem *d, Buf *b) {
  switch (d->kind) {
    case D_WORD: buf_printf(b, ".word %lld", d->value); break;
    case D_SPACE: buf_printf(b, ".space %lld", d->value); break;
    case D_ASCIIZ: buf_puts(b, ".asciiz "); asciiz_text(b, d->bytes, d->nbytes); break;
    case D_BYTES:
      buf_puts(b, ".byte ");
      for (int i = 0; i < d->nbytes; i++) buf_printf(b, "%d, ", (unsigned char)d->bytes[i]);
      buf_puts(b, "0");
      break;
  }
}

static void pad_to(Buf *b, int start, int col) {
  int n = b->len - start;
  do { buf_putc(b, ' '); n++; } while (n < col);
}

void program_asm_text(Program *p, Buf *b) {
  buf_puts(b, "; ------------------------------------------------------------\n");
  buf_puts(b, "; Generated by the BaiScript compiler (MIPS64, EduMIPS64 syntax)\n");
  buf_puts(b, "; Load this file in EduMIPS64 (File > Open) and run it.\n");
  buf_puts(b, "; ------------------------------------------------------------\n");
  buf_puts(b, "        .data\n");
  for (int i = 0; i < p->ndata; i++) {
    DataItem *d = &p->data[i];
    int start = b->len;
    buf_printf(b, "%s:", d->label);
    pad_to(b, start, 16);
    data_directive_text(d, b);
    if (d->kind == D_BYTES) {
      buf_puts(b, "   ; ");
      comment_string(b, d->bytes, d->nbytes);
    } else if (d->comment) {
      pad_to(b, start, 48);
      buf_printf(b, "; %s", d->comment);
    }
    buf_putc(b, '\n');
  }
  buf_puts(b, "\n        .code\n");
  for (int i = 0; i < p->ncode; i++) {
    MInstr *m = &p->code[i];
    if (m->op == M_COMMENT) { buf_printf(b, "; %s\n", m->comment); continue; }
    if (m->op == M_LABEL) { buf_printf(b, "%s:\n", p->label_names[m->code_label]); continue; }
    int start = b->len;
    buf_puts(b, "        ");
    instr_text(p, m, b);
    if (m->comment) {
      pad_to(b, start, 40);
      buf_puts(b, "; ");
      for (const char *c = m->comment; *c; c++) {
        if (*c == '\n') buf_puts(b, "\\n");
        else if (*c == '#') buf_puts(b, "# ");
        else buf_putc(b, *c);
      }
    }
    buf_putc(b, '\n');
  }
}

/* ------------------------------------------------------------ MIPS peephole (only when optimizing)
 * Removes instructions that cannot change what the program does:
 *   sd rX, v ; ld rX, v        the value is still in rX: drop the load
 *   sd rX, v ; ld rY, v        becomes daddu rY, rX, r0 (no memory access)
 *   beq/bne/j L ; nop ; L:     a branch to the very next instruction
 *   beq/bne L ; nop ; j L      the conditional branch goes where the jump goes anyway
 *   j L ; nop ; <code>         code after a jump that no label leads to can never run
 * and labels that no branch uses any more. Comments of removed instructions move to the next one. */
static int is_branch(MOp op) { return op == M_BEQ || op == M_BNE || op == M_J; }
static int next_real(Program *p, const char *dead, int i) {   /* next instruction that is not a comment */
  for (int k = i; k < p->ncode; k++) if (!dead[k] && p->code[k].op != M_COMMENT) return k;
  return p->ncode;
}
void mips_peephole(Program *p) {
  char *dead = xmalloc(p->ncode + 1);
  memset(dead, 0, p->ncode + 1);
  int *refs = xmalloc((p->nlabels + 1) * sizeof(int));
  for (int changed = 1; changed; ) {
    changed = 0;
    memset(refs, 0, (p->nlabels + 1) * sizeof(int));
    for (int i = 0; i < p->ncode; i++)
      if (!dead[i] && is_branch(p->code[i].op) && p->code[i].code_label >= 0) refs[p->code[i].code_label]++;
    for (int i = 0; i < p->ncode; i++) {
      if (dead[i]) continue;
      MInstr *m = &p->code[i];
      if (m->op == M_LABEL && m->code_label >= 0 && refs[m->code_label] == 0) { dead[i] = 1; changed = 1; continue; }
      if (m->op == M_SD && m->rs == 0 && m->data_label >= 0) {
        int j = next_real(p, dead, i + 1);
        if (j < p->ncode && p->code[j].op == M_LD && p->code[j].rs == 0 &&
            p->code[j].data_label == m->data_label && p->code[j].imm == m->imm) {
          if (p->code[j].rt == m->rt) dead[j] = 1;
          else { MInstr *l = &p->code[j]; int rt = l->rt; l->op = M_DADDU; l->rd = rt; l->rs = m->rt; l->rt = 0; l->data_label = -1; l->imm = 0; }
          changed = 1;
        }
        continue;
      }
      if (!is_branch(m->op)) continue;
      int nop = next_real(p, dead, i + 1);
      if (nop >= p->ncode || p->code[nop].op != M_NOP) continue;
      /* labels right after the delay-slot nop */
      int k = nop + 1, lands_next = 0;
      for (; k < p->ncode; k++) {
        if (dead[k] || p->code[k].op == M_COMMENT) continue;
        if (p->code[k].op != M_LABEL) break;
        if (p->code[k].code_label == m->code_label) lands_next = 1;
      }
      if (lands_next) { dead[i] = dead[nop] = 1; changed = 1; continue; }
      int after = next_real(p, dead, nop + 1);
      if ((m->op == M_BEQ || m->op == M_BNE) && after < p->ncode && p->code[after].op == M_J &&
          p->code[after].code_label == m->code_label) { dead[i] = dead[nop] = 1; changed = 1; continue; }
      if (m->op == M_J) {
        for (int q = nop + 1; q < p->ncode && p->code[q].op != M_LABEL; q++)
          if (!dead[q] && p->code[q].op != M_COMMENT) { dead[q] = 1; changed = 1; }
      }
    }
  }
  /* compact, keeping the comment (and source line) of a removed instruction on the next one */
  int w = 0;
  char *carry = NULL;
  for (int i = 0; i < p->ncode; i++) {
    MInstr m = p->code[i];
    if (dead[i]) {
      if (m.comment && m.op != M_LABEL && !carry) carry = m.comment;
      continue;
    }
    if (carry && m.op != M_LABEL && m.op != M_COMMENT) {
      if (!m.comment) m.comment = carry;
      carry = NULL;
    }
    p->code[w++] = m;
  }
  p->ncode = w;
  free(dead); free(refs);
}
