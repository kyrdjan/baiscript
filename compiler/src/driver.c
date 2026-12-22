/* driver.c - runs every compiler phase and reports the results as JSON
 *
 * The IDE calls bai_compile_json(); the command-line tool (main.c) uses
 * the same function, so both always show identical results.
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>

extern int g_suppress_lexical;

static const char *sev_name(Severity s) { return s == SEV_ERROR ? "error" : s == SEV_WARNING ? "warning" : "note"; }
static const char *phase_name(Phase p) {
  switch (p) {
    case PH_LEXICAL: return "lexical";
    case PH_SYNTAX: return "syntax";
    case PH_SEMANTIC: return "semantic";
    case PH_RUNTIME: return "runtime";
  }
  return "?";
}

/* When the parser fails there is no complete syntax tree, but undeclared
 * variables can still be found from the tokens (as gcc reports both kinds
 * of error at once). Declarations are ENTEGER name [= expr] {, name [= expr]} !
 * and { } opens a block scope. */
static int tok_is(TokenRec *t, const char *type, const char *lex) {
  return !strcmp(t->type, type) && (!lex || !strcmp(t->lexeme, lex));
}
/* the source line of the first instruction past EduMIPS64's code memory */
static int last_stmt_line_for_limit(Program *p) {
  int n = 0;
  for (int i = 0; i < p->ncode; i++) {
    MOp op = p->code[i].op;
    if (op == M_LABEL || op == M_COMMENT) continue;
    if (++n > BAI_MAX_INSTR) return p->code[i].line > 0 ? p->code[i].line : 1;
  }
  return 1;
}

static void undeclared_from_tokens(void) {
  char **names = NULL, **reported = NULL;
  int n = 0, nrep = 0, depth = 0, marks[256];
  names = xmalloc((g_ntokens + 1) * sizeof(char *));
  reported = xmalloc((g_ntokens + 1) * sizeof(char *));
  #define CHECK_USE(u) do {                                                     \
    int found_ = 0;                                                             \
    for (int k_ = 0; k_ < n && !found_; k_++) found_ = !strcmp(names[k_], (u)->lexeme); \
    for (int k_ = 0; k_ < nrep && !found_; k_++) found_ = !strcmp(reported[k_], (u)->lexeme); \
    if (!found_) {                                                              \
      reported[nrep++] = (u)->lexeme;                                           \
      char msg_[700];                                                           \
      undeclared_message((u)->lexeme, (const char **)names, n, msg_, sizeof msg_); \
      diag(SEV_ERROR, PH_SEMANTIC, (u)->line, (u)->col, "%s", msg_);            \
    }                                                                           \
  } while (0)
  int i = 0;
  while (i < g_ntokens) {
    TokenRec *t = &g_tokens[i];
    /* a line with a lexical error (e.g. an unterminated string) is unreliable */
    int bad_line = 0;
    for (int k = 0; k < g_ndiags && !bad_line; k++)
      if (g_diags[k].phase == PH_LEXICAL && g_diags[k].line == t->line) bad_line = 1;
    if (bad_line && tok_is(t, "IDENTIFIER", NULL)) { i++; continue; }
    if (tok_is(t, "PUNCTUATOR", "{")) { if (depth < 256) marks[depth] = n; depth++; i++; continue; }
    if (tok_is(t, "PUNCTUATOR", "}")) { if (depth > 0) { depth--; if (depth < 256) n = marks[depth]; } i++; continue; }
    if (tok_is(t, "KEYWORD", "ENTEGER")) {
      int expect_name = 1, paren = 0;
      i++;
      while (i < g_ntokens) {
        TokenRec *u = &g_tokens[i];
        if (tok_is(u, "PUNCTUATOR", "!")) { i++; break; }
        if (tok_is(u, "PUNCTUATOR", "{") || tok_is(u, "PUNCTUATOR", "}")) break;
        if (tok_is(u, "KEYWORD", NULL) && strcmp(u->lexeme, "DILI") && strcmp(u->lexeme, "UG") && strcmp(u->lexeme, "OR")) break;
        if (expect_name) {
          if (tok_is(u, "IDENTIFIER", NULL)) names[n++] = u->lexeme;
          expect_name = 0;
        } else if (tok_is(u, "PUNCTUATOR", "(")) paren++;
        else if (tok_is(u, "PUNCTUATOR", ")")) paren--;
        else if (tok_is(u, "PUNCTUATOR", ",") && paren <= 0) expect_name = 1;
        else if (tok_is(u, "IDENTIFIER", NULL)) CHECK_USE(u);
        i++;
      }
      continue;
    }
    if (tok_is(t, "IDENTIFIER", NULL)) CHECK_USE(t);
    i++;
  }
  #undef CHECK_USE
  free(names);
  free(reported);
}

/* deepest nesting of the AST (iterative-ish: stops early past the limit) */
static int ast_depth(Node *n, int d, int *line) {
  if (!n) return d;
  if (d > 1600) { if (!*line) *line = n->line; return d; }
  int best = d + 1;
  Node *k3[3] = {n->a, n->b, n->c};
  for (int i = 0; i < 3; i++) if (k3[i]) { int v = ast_depth(k3[i], d + 1, line); if (v > best) best = v; }
  for (int i = 0; i < n->nkids; i++) { int v = ast_depth(n->kids[i], d + 1, line); if (v > best) best = v; }
  return best;
}

static void split_lines(const char *src) {
  int n = 1;
  for (const char *p = src; *p; p++) if (*p == '\n') n++;
  g_src_lines = xmalloc(n * sizeof(char *));
  g_nsrc_lines = 0;
  const char *start = src;
  for (const char *p = src;; p++) {
    if (*p == '\n' || *p == 0) {
      int len = (int)(p - start);
      if (len > 0 && start[len - 1] == '\r') len--;
      g_src_lines[g_nsrc_lines++] = xstrndup(start, len);
      if (!*p) break;
      start = p + 1;
    }
  }
}

/* ------------------------------------------------------------ AST -> JSON */
static void ast_json(Node *n, Buf *b);
static void kids_json(Buf *b, Node **k, int n) {
  int first = 1;
  for (int i = 0; i < n; i++) {
    if (!k[i]) continue;
    if (!first) buf_putc(b, ',');
    first = 0;
    ast_json(k[i], b);
  }
}
static void ast_json(Node *n, Buf *b) {
  if (!n) { buf_puts(b, "null"); return; }
  Buf label; buf_init(&label);
  switch (n->kind) {
    case N_PROGRAM: buf_puts(&label, "Program"); break;
    case N_BLOCK: buf_puts(&label, "{ }"); break;
    case N_DECL: buf_puts(&label, "ENTEGER"); break;
    case N_DECLARATOR: buf_puts(&label, n->name); if (n->a) buf_puts(&label, " ="); break;
    case N_PRINT: buf_puts(&label, "PRENT"); break;
    case N_IF: buf_puts(&label, n->c ? "KUNG / KUNDILI" : "KUNG"); break;
    case N_WHILE: buf_puts(&label, "SAMTANG"); break;
    case N_EXPR_STMT: buf_puts(&label, "expression statement"); break;
    case N_EMPTY: buf_puts(&label, "empty statement"); break;
    case N_INT: buf_printf(&label, "%lld", n->ival); break;
    case N_VAR: buf_puts(&label, n->name); break;
    case N_STR: buf_puts(&label, n->raw); break;
    case N_BINOP: buf_puts(&label, op_text(n->op)); break;
    case N_UNOP: buf_puts(&label, n->op == OP_NEG ? "- (negate)" : n->op == OP_PLUS ? "+ (unary)" : "DILI"); break;
    case N_ASSIGN: buf_printf(&label, "%s %s=", n->name, n->op ? op_text(n->op) : ""); break;
    case N_INCDEC:
      if (n->op == OP_POSTINC) buf_printf(&label, "%s++", n->name);
      else if (n->op == OP_POSTDEC) buf_printf(&label, "%s--", n->name);
      else if (n->op == OP_PREINC) buf_printf(&label, "++%s", n->name);
      else buf_printf(&label, "--%s", n->name);
      break;
    case N_AND: buf_puts(&label, "UG"); break;
    case N_OR: buf_puts(&label, "OR"); break;
    case N_COMMA: buf_puts(&label, ", (comma)"); break;
  }
  buf_printf(b, "{\"k\":\"%s\",\"t\":", node_kind_name(n->kind));
  buf_json_str(b, label.s, label.len);
  buf_free(&label);
  buf_printf(b, ",\"line\":%d,\"c\":[", n->line);
  switch (n->kind) {
    case N_PROGRAM: case N_BLOCK: case N_DECL: case N_PRINT: kids_json(b, n->kids, n->nkids); break;
    default: {
      Node *k[3] = {n->a, n->b, n->c};
      kids_json(b, k, 3);
    }
  }
  buf_puts(b, "]}");
}

/* ------------------------------------------------------------ helpers */
static void bits(Buf *b, uint32_t w, int from, int len) {
  for (int i = from + len - 1; i >= from; i--) buf_putc(b, (w >> i) & 1 ? '1' : '0');
}
static const char *instr_format(MOp op) {
  switch (op) {
    case M_DADDU: case M_DSUBU: case M_DMULT: case M_DDIV: case M_MFLO: case M_MFHI: case M_SLT:
    case M_SLTU: case M_XOR: case M_OR: case M_AND: case M_DSLL: case M_SYSCALL: case M_NOP: return "R";
    case M_J: return "J";
    default: return "I";
  }
}

static void reset_all(void) {
  extern void lexer_end(void);
  g_ndiags = 0; g_diags = NULL;
  g_ntokens = 0; g_tokens = NULL;
  g_nsyms = 0; g_syms = NULL;
  g_nscopes = 0; g_scopes = NULL;
  g_nopts = 0; g_opts = NULL;
  g_ast = NULL;
  g_suppress_lexical = 0;
}
void bai_reset(void) { reset_all(); }

char *g_last_asm, *g_last_output, *g_last_run_error, *g_last_tac;

char *bai_compile_json(const char *src, int optimize, int run) {
  g_last_asm = g_last_output = g_last_run_error = g_last_tac = NULL;
  reset_all();
  split_lines(src);
  Buf j; buf_init(&j);
  const char *stage = "done";

  /* 1. lexical analysis (token listing) */
  bai_lex_only(src);
  g_suppress_lexical = 1;
  int lex_errors = diag_count_phase(PH_LEXICAL, SEV_ERROR);

  /* 2. syntax analysis */
  bai_parse(src);
  int syn_errors = diag_count_phase(PH_SYNTAX, SEV_ERROR);
  if (lex_errors) stage = "lexical";
  else if (syn_errors || !g_ast) stage = "syntax";
  if (lex_errors || syn_errors || !g_ast) undeclared_from_tokens();
  if (g_ast && !syn_errors) {
    int line = 0, depth = ast_depth(g_ast, 0, &line);
    if (depth > 1500) {
      diag(SEV_ERROR, PH_SYNTAX, line, 1, "the program is nested too deeply (more than 1500 levels)");
      syn_errors++;
      stage = "syntax";
    }
  }

  Buf ast; buf_init(&ast);
  if (g_ast && !syn_errors) ast_json(g_ast, &ast); else buf_puts(&ast, "null");

  /* 3. symbol table + semantic analysis */
  TacList tac0, tac1;
  memset(&tac0, 0, sizeof tac0);
  memset(&tac1, 0, sizeof tac1);
  Program prog;
  memset(&prog, 0, sizeof prog);
  SimResult sim;
  memset(&sim, 0, sizeof sim);
  int have_code = 0, ran = 0;
  Buf tacj0, tacj1, asmtext;
  buf_init(&tacj0); buf_init(&tacj1); buf_init(&asmtext);
  buf_puts(&tacj0, "[]"); buf_puts(&tacj1, "null");

  if (g_ast && !lex_errors && !syn_errors) {
    semantic_analyze(g_ast);
    /* "PRENT !a!" in C style: the '!' ends an empty PRENT and 'a!' becomes its own statement */
    for (int i = 0; i + 2 < g_ntokens; i++) {
      TokenRec *p = &g_tokens[i], *b = &g_tokens[i + 1], *x = &g_tokens[i + 2];
      if (tok_is(p, "KEYWORD", "PRENT") && tok_is(b, "PUNCTUATOR", "!") && x->line == b->line && x->col == b->col + 1 &&
          (tok_is(x, "IDENTIFIER", NULL) || tok_is(x, "INTEGER", NULL) || tok_is(x, "PUNCTUATOR", "(")))
      {
        /* this explains the "statement has no effect" warning for the value right after the '!' */
        for (int k = 0; k < g_ndiags; k++)
          if (g_diags[k].line == x->line && g_diags[k].col == x->col && strstr(g_diags[k].msg, "has no effect")) {
            free(g_diags[k].msg);
            g_diags[k] = g_diags[--g_ndiags];
            break;
          }
        diag(SEV_WARNING, PH_SEMANTIC, b->line, b->col,
             "'PRENT !' prints nothing: '!' ends the statement in BaiScript; for logical NOT write DILI (PRENT DILI %s!)", x->lexeme);
      }
    }
    if (diag_count(SEV_ERROR)) stage = "semantic";
  }

  if (!strcmp(stage, "done")) {
    /* 4. intermediate code */
    tac_generate(g_ast, &tac0);
    tacj0.len = 0; tacj0.s[0] = 0;
    tac_to_text(&tac0, &tacj0, 1);
    TacList *final = &tac0;
    if (optimize) {
      extern int g_rotate_loops;
      optimize_ast(g_ast);
      g_rotate_loops = 1;
      tac_generate(g_ast, &tac1);
      g_rotate_loops = 0;
      tac_peephole(&tac1);
      tacj1.len = 0; tacj1.s[0] = 0;
      tac_to_text(&tac1, &tacj1, 1);
      final = &tac1;
    }
    /* 5. target code + 6. machine code */
    codegen_mips(final, &prog);
    if (optimize) mips_peephole(&prog);
    assemble(&prog);
    for (int i = 0; i < g_nsyms; i++) {
      int idx = (int)g_syms[i]->address;
      g_syms[i]->address = prog.data[idx].addr;
    }
    if (prog.data_size > 32760) {
      /* say what fills the data memory: variables, or the text of the strings */
      int str_bytes = 0, nvars = 0;
      for (int i = 0; i < prog.ndata; i++) {
        if (prog.data[i].kind == D_ASCIIZ || prog.data[i].kind == D_BYTES) str_bytes += prog.data[i].size;
        else if (prog.data[i].label[0] == 'v' && prog.data[i].label[1] >= '0' && prog.data[i].label[1] <= '9') nvars++;
      }
      diag(SEV_ERROR, PH_SEMANTIC, 1, 1,
           "the program needs %d bytes of data but EduMIPS64 programs can address only 32760 bytes "
           "(%d variables use %d bytes, the text of the strings uses %d bytes)%s",
           prog.data_size, nvars, nvars * 8, str_bytes,
           str_bytes > prog.data_size / 2 ? "; print shorter or fewer different strings" : "; use fewer variables");
      stage = "codegen";
    } else if (prog.code_size / 4 > BAI_MAX_INSTR) {
      /* EduMIPS64 stores code at byte addresses 0..32000, so it holds at most 8001 instructions */
      diag(SEV_ERROR, PH_SEMANTIC, last_stmt_line_for_limit(&prog), 1,
           "the program is too long for EduMIPS64: it compiles to %d instructions, but EduMIPS64 can load at most %d",
           prog.code_size / 4, BAI_MAX_INSTR);
      stage = "codegen";
    } else {
      have_code = 1;
      program_asm_text(&prog, &asmtext);
      /* 7. run */
      if (run) {
        simulate(&prog, run == 1 ? 500000000 : run, &sim);
        ran = 1;
        if (sim.error) {
          /* map a runtime error to its source line when we know it */
          diag(SEV_ERROR, PH_RUNTIME, 0, 0, "%s", sim.error);
        }
      }
    }
  }

  /* a mistyped keyword (kung, if, int, printf...) explains the rest of its line:
   * drop the syntax error and the undeclared names that follow it on that line */
  {
    int w = 0;
    for (int i = 0; i < g_ndiags; i++) {
      Diag *e = &g_diags[i];
      int drop = 0;
      if (e->sev == SEV_ERROR && (e->phase == PH_SYNTAX || (e->phase == PH_SEMANTIC && strstr(e->msg, "is not declared")))) {
        for (int k = 0; k < g_ndiags && !drop; k++) {
          Diag *t = &g_diags[k];
          if (k == i || t->phase != PH_SEMANTIC || t->line != e->line || t->col > e->col) continue;
          if (strstr(t->msg, "is not a BaiScript keyword") || strstr(t->msg, "keywords are written in capital") ||
              strstr(t->msg, "is not part of BaiScript"))
            drop = 1;
        }
      }
      if (!drop) g_diags[w++] = *e;
    }
    g_ndiags = w;
  }

  /* sort diagnostics by position (stable), runtime messages last */
  for (int a = 1; a < g_ndiags; a++) {
    Diag key = g_diags[a];
    int kl = key.phase == PH_RUNTIME ? 1 << 30 : key.line, b = a - 1;
    while (b >= 0) {
      int bl = g_diags[b].phase == PH_RUNTIME ? 1 << 30 : g_diags[b].line;
      if (bl > kl || (bl == kl && g_diags[b].col > key.col)) { g_diags[b + 1] = g_diags[b]; b--; }
      else break;
    }
    g_diags[b + 1] = key;
  }

  /* ------------------------------------------------------------ JSON */
  int nerr = diag_count(SEV_ERROR) - diag_count_phase(PH_RUNTIME, SEV_ERROR);
  buf_printf(&j, "{\"ok\":%s,\"stage\":\"%s\",\"optimized\":%s,", nerr ? "false" : "true", stage, optimize ? "true" : "false");

  buf_puts(&j, "\"diagnostics\":[");
  for (int i = 0; i < g_ndiags; i++) {
    Diag *d = &g_diags[i];
    if (i) buf_putc(&j, ',');
    buf_printf(&j, "{\"severity\":\"%s\",\"phase\":\"%s\",\"line\":%d,\"col\":%d,\"message\":", sev_name(d->sev), phase_name(d->phase), d->line, d->col);
    buf_json_str(&j, d->msg, -1);
    buf_putc(&j, '}');
  }
  buf_puts(&j, "],");

  buf_puts(&j, "\"tokens\":[");
  for (int i = 0; i < g_ntokens; i++) {
    TokenRec *t = &g_tokens[i];
    if (i) buf_putc(&j, ',');
    buf_printf(&j, "{\"type\":\"%s\",\"line\":%d,\"col\":%d,\"lexeme\":", t->type, t->line, t->col);
    buf_json_str(&j, t->lexeme, -1);
    buf_putc(&j, '}');
  }
  buf_puts(&j, "],");

  buf_puts(&j, "\"ast\":");
  buf_puts(&j, ast.s);
  buf_putc(&j, ',');

  buf_puts(&j, "\"scopes\":[");
  for (int i = 0; i < g_nscopes; i++) {
    Scope *s = &g_scopes[i];
    if (i) buf_putc(&j, ',');
    buf_printf(&j, "{\"id\":%d,\"parent\":%d,\"depth\":%d,\"line\":%d,\"kind\":\"%s\"}", s->id, s->parent, s->depth, s->line, s->kind);
  }
  buf_puts(&j, "],\"symbols\":[");
  for (int i = 0; i < g_nsyms; i++) {
    Symbol *s = g_syms[i];
    if (i) buf_putc(&j, ',');
    buf_printf(&j, "{\"id\":%d,\"name\":", s->id);
    buf_json_str(&j, s->name, -1);
    buf_printf(&j, ",\"type\":\"%s\",\"scope\":%d,\"depth\":%d,\"line\":%d,\"col\":%d,\"uses\":%d,\"assigns\":%d,\"init\":%s,\"label\":",
               s->type, s->scope_id, s->depth, s->decl_line, s->decl_col, s->uses, s->assigns, s->has_init ? "true" : "false");
    buf_json_str(&j, s->label, -1);
    if (have_code) buf_printf(&j, ",\"address\":%lld}", s->address); else buf_puts(&j, ",\"address\":null}");
  }
  buf_puts(&j, "],");

  buf_puts(&j, "\"tac\":"); buf_puts(&j, tacj0.s); buf_putc(&j, ',');
  buf_puts(&j, "\"tac_opt\":"); buf_puts(&j, tacj1.s); buf_putc(&j, ',');
  buf_puts(&j, "\"optimizations\":[");
  for (int i = 0; i < g_nopts; i++) {
    if (i) buf_putc(&j, ',');
    buf_printf(&j, "{\"line\":%d,\"what\":", g_opts[i].line);
    buf_json_str(&j, g_opts[i].what, -1);
    buf_putc(&j, '}');
  }
  buf_puts(&j, "],");

  buf_puts(&j, "\"asm\":");
  buf_json_str(&j, asmtext.s, asmtext.len);
  buf_putc(&j, ',');

  /* source line of every line of the assembly text (0 = none) */
  buf_puts(&j, "\"asm_map\":[");
  if (have_code) {
    int first = 1;
    #define MAPN(v) do { if (!first) buf_putc(&j, ','); first = 0; buf_printf(&j, "%d", (v)); } while (0)
    for (int k = 0; k < 5; k++) MAPN(0);              /* header comments + .data */
    for (int k = 0; k < prog.ndata; k++) MAPN(0);
    MAPN(0); MAPN(0);                                  /* blank line + .code */
    for (int k = 0; k < prog.ncode; k++) MAPN(prog.code[k].op == M_LABEL ? 0 : prog.code[k].line);
    #undef MAPN
  }
  buf_puts(&j, "],");

  buf_puts(&j, "\"machine\":[");
  if (have_code) {
    int first = 1;
    const char *pending_label = NULL;
    for (int i = 0; i < prog.ncode; i++) {
      MInstr *m = &prog.code[i];
      if (m->op == M_COMMENT) continue;
      if (m->op == M_LABEL) { pending_label = prog.label_names[m->code_label]; continue; }
      if (!first) buf_putc(&j, ',');
      first = 0;
      Buf t; buf_init(&t);
      instr_text(&prog, m, &t);
      const char *fmtk = instr_format(m->op);
      Buf bin; buf_init(&bin);
      uint32_t w = m->word;
      if (fmtk[0] == 'R') {
        bits(&bin, w, 26, 6); buf_putc(&bin, ' '); bits(&bin, w, 21, 5); buf_putc(&bin, ' ');
        bits(&bin, w, 16, 5); buf_putc(&bin, ' '); bits(&bin, w, 11, 5); buf_putc(&bin, ' ');
        bits(&bin, w, 6, 5); buf_putc(&bin, ' '); bits(&bin, w, 0, 6);
      } else if (fmtk[0] == 'I') {
        bits(&bin, w, 26, 6); buf_putc(&bin, ' '); bits(&bin, w, 21, 5); buf_putc(&bin, ' ');
        bits(&bin, w, 16, 5); buf_putc(&bin, ' '); bits(&bin, w, 0, 16);
      } else {
        bits(&bin, w, 26, 6); buf_putc(&bin, ' '); bits(&bin, w, 0, 26);
      }
      buf_printf(&j, "{\"addr\":%d,\"hex\":\"%08X\",\"fmt\":\"%s\",\"bin\":\"%s\",\"line\":%d,\"asm\":", m->addr, w, fmtk, bin.s, m->line);
      buf_json_str(&j, t.s, t.len);
      if (pending_label) { buf_puts(&j, ",\"label\":"); buf_json_str(&j, pending_label, -1); pending_label = NULL; }
      buf_putc(&j, '}');
      buf_free(&t); buf_free(&bin);
    }
  }
  buf_puts(&j, "],\"data\":[");
  if (have_code) {
    for (int i = 0; i < prog.ndata; i++) {
      DataItem *d = &prog.data[i];
      if (i) buf_putc(&j, ',');
      Buf dir; buf_init(&dir);
      data_directive_text(d, &dir);
      buf_printf(&j, "{\"addr\":%d,\"size\":%d,\"label\":", d->addr, d->size);
      buf_json_str(&j, d->label, -1);
      buf_puts(&j, ",\"directive\":");
      buf_json_str(&j, dir.s, dir.len);
      buf_puts(&j, ",\"comment\":");
      if (d->comment) buf_json_str(&j, d->comment, -1); else buf_puts(&j, "null");
      /* initial memory contents, one 64-bit cell per entry (little-endian bytes) */
      buf_puts(&j, ",\"cells\":[");
      unsigned char cell[8];
      for (int off = 0; off < d->size; off += 8) {
        memset(cell, 0, 8);
        if (d->kind == D_WORD) { u64 v = (u64)d->value; for (int k = 0; k < 8; k++) { cell[k] = v & 0xFF; v >>= 8; } }
        else if (d->kind == D_ASCIIZ || d->kind == D_BYTES)
          for (int k = 0; k < 8; k++) if (off + k < d->nbytes) cell[k] = (unsigned char)d->bytes[off + k];
        if (off) buf_putc(&j, ',');
        buf_putc(&j, '"');
        for (int k = 7; k >= 0; k--) buf_printf(&j, "%02X", cell[k]);
        buf_putc(&j, '"');
      }
      buf_puts(&j, "]}");
      buf_free(&dir);
    }
  }
  buf_puts(&j, "],");

  buf_puts(&j, "\"run\":");
  if (ran) {
    /* the program reached its division-by-zero handler (it prints the message and halts) */
    int rt_line = sim.div_line;
    buf_printf(&j, "{\"ok\":%s,\"steps\":%lld,", sim.ok ? "true" : "false", sim.steps);
    if (rt_line) buf_printf(&j, "\"runtime_error\":\"division by zero\",\"runtime_line\":%d,", rt_line);
    buf_puts(&j, "\"output\":");
    buf_json_str(&j, sim.output, -1);
    buf_puts(&j, ",\"error\":");
    if (sim.error) buf_json_str(&j, sim.error, -1); else buf_puts(&j, "null");
    buf_putc(&j, '}');
  } else buf_puts(&j, "null");

  int ninstr = have_code ? prog.code_size / 4 : 0;
  int ntac = 0;
  TacList *ft = optimize && tac1.n ? &tac1 : &tac0;
  for (int i = 0; i < ft->n; i++) if (!ft->v[i].dead && ft->v[i].op != T_STMT && ft->v[i].op != T_LABEL && ft->v[i].op != T_PRINT_BEGIN) ntac++;
  buf_printf(&j, ",\"stats\":{\"lines\":%d,\"tokens\":%d,\"symbols\":%d,\"tac\":%d,\"temps\":%d,\"instructions\":%d,\"code_bytes\":%d,\"data_bytes\":%d,\"errors\":%d,\"warnings\":%d}",
             g_nsrc_lines, g_ntokens, g_nsyms, ntac, ft->ntemps, ninstr, ninstr * 4, have_code ? prog.data_size : 0,
             diag_count(SEV_ERROR), diag_count(SEV_WARNING));
  buf_putc(&j, '}');

  if (have_code) g_last_asm = xstrdup(asmtext.s);
  if (ran) { g_last_output = sim.output; g_last_run_error = sim.error; }
  if (tac0.n) {
    Buf tt; buf_init(&tt);
    tac_to_text(optimize && tac1.n ? &tac1 : &tac0, &tt, 0);
    g_last_tac = tt.s;
  }
  buf_free(&ast); buf_free(&tacj0); buf_free(&tacj1); buf_free(&asmtext);
  return j.s;
}
