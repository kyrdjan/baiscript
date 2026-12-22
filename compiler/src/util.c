/* util.c - buffers, diagnostics, token log, AST node helpers */
#include "bai.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <strings.h>

void *xmalloc(size_t n) {
  void *p = malloc(n ? n : 1);
  if (!p) { fprintf(stderr, "out of memory\n"); exit(1); }
  return p;
}
void *xcalloc(size_t n, size_t m) {
  void *p = calloc(n ? n : 1, m ? m : 1);
  if (!p) { fprintf(stderr, "out of memory\n"); exit(1); }
  return p;
}
char *xstrdup(const char *s) { return xstrndup(s, (int)strlen(s)); }
char *xstrndup(const char *s, int n) {
  char *p = xmalloc(n + 1);
  memcpy(p, s, n);
  p[n] = 0;
  return p;
}

/* ------------------------------------------------------------ Buf */
void buf_init(Buf *b) { b->cap = 256; b->len = 0; b->s = xmalloc(b->cap); b->s[0] = 0; }
void buf_free(Buf *b) { free(b->s); b->s = NULL; b->len = b->cap = 0; }
static void buf_grow(Buf *b, int extra) {
  if (b->len + extra + 1 > b->cap) {
    while (b->len + extra + 1 > b->cap) b->cap *= 2;
    b->s = realloc(b->s, b->cap);
    if (!b->s) { fprintf(stderr, "out of memory\n"); exit(1); }
  }
}
void buf_putc(Buf *b, char c) { buf_grow(b, 1); b->s[b->len++] = c; b->s[b->len] = 0; }
void buf_putn(Buf *b, const char *s, int n) { buf_grow(b, n); memcpy(b->s + b->len, s, n); b->len += n; b->s[b->len] = 0; }
void buf_puts(Buf *b, const char *s) { buf_putn(b, s, (int)strlen(s)); }
void buf_printf(Buf *b, const char *fmt, ...) {
  va_list ap;
  char tmp[512];
  va_start(ap, fmt);
  int n = vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);
  if (n < (int)sizeof tmp) { buf_putn(b, tmp, n); return; }
  char *big = xmalloc(n + 1);
  va_start(ap, fmt);
  vsnprintf(big, n + 1, fmt, ap);
  va_end(ap);
  buf_putn(b, big, n);
  free(big);
}
void buf_json_str(Buf *b, const char *s, int n) {
  if (n < 0) n = s ? (int)strlen(s) : 0;
  buf_putc(b, '"');
  for (int i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    switch (c) {
      case '"': buf_puts(b, "\\\""); break;
      case '\\': buf_puts(b, "\\\\"); break;
      case '\n': buf_puts(b, "\\n"); break;
      case '\r': buf_puts(b, "\\r"); break;
      case '\t': buf_puts(b, "\\t"); break;
      default:
        if (c < 0x20) buf_printf(b, "\\u%04x", c);
        else buf_putc(b, (char)c);
    }
  }
  buf_putc(b, '"');
}

/* ------------------------------------------------------------ diagnostics */
Diag *g_diags;
int g_ndiags;
int g_suppress_lexical;
static int g_capdiags;

void diag(Severity sev, Phase ph, int line, int col, const char *fmt, ...) {
  if (ph == PH_LEXICAL && g_suppress_lexical) return; /* already reported by the token pass */
  /* cap warnings (never errors): a flood of warnings must not hide an error */
  static int warn_note_given = 0;
  if (g_ndiags == 0) warn_note_given = 0;
  if (sev == SEV_WARNING && diag_count(SEV_WARNING) >= 100) {
    if (warn_note_given) return;
    warn_note_given = 1;
    sev = SEV_NOTE;
    fmt = "too many warnings: only the first 100 are shown";
  }
  if (sev == SEV_ERROR && diag_count(SEV_ERROR) >= 200) return;
  if (g_ndiags == g_capdiags) {
    g_capdiags = g_capdiags ? g_capdiags * 2 : 16;
    g_diags = realloc(g_diags, g_capdiags * sizeof(Diag));
  }
  char tmp[8192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);
  /* a very long name or number from the program is shortened, so the message stays readable */
  char out[600];
  int k = 0;
  for (int i = 0; tmp[i] && k < (int)sizeof out - 1; ) {
    int j = i;
    while (tmp[j] && (isalnum((unsigned char)tmp[j]) || tmp[j] == '_')) j++;
    if (j - i > 40 && k + 30 < (int)sizeof out) {
      k += snprintf(out + k, sizeof out - k, "%.16s...%.6s", tmp + i, tmp + j - 6);
      i = j;
    } else if (j > i) {
      while (i < j && k < (int)sizeof out - 1) out[k++] = tmp[i++];
    } else {
      out[k++] = tmp[i++];
    }
  }
  out[k] = 0;
  Diag *d = &g_diags[g_ndiags++];
  d->sev = sev; d->phase = ph; d->line = line; d->col = col; d->msg = xstrdup(out);
}
int diag_count(Severity sev) {
  int n = 0;
  for (int i = 0; i < g_ndiags; i++) if (g_diags[i].sev == sev) n++;
  return n;
}
int diag_count_phase(Phase ph, Severity sev) {
  int n = 0;
  for (int i = 0; i < g_ndiags; i++) if (g_diags[i].sev == sev && g_diags[i].phase == ph) n++;
  return n;
}

/* ------------------------------------------------------------ token log */
TokenRec *g_tokens;
int g_ntokens;
static int g_captokens;
void token_record(const char *type, const char *lexeme, int line, int col) {
  if (g_ntokens == g_captokens) {
    g_captokens = g_captokens ? g_captokens * 2 : 64;
    g_tokens = realloc(g_tokens, g_captokens * sizeof(TokenRec));
  }
  TokenRec *t = &g_tokens[g_ntokens++];
  t->type = type; t->lexeme = xstrdup(lexeme); t->line = line; t->col = col;
}

/* ------------------------------------------------------------ AST helpers */
Node *g_ast;

Node *node_new(NodeKind k, int line, int col) {
  Node *n = xcalloc(1, sizeof(Node));
  n->kind = k; n->line = line; n->col = col;
  return n;
}
void node_add(Node *list, Node *kid) {
  if (!kid) return;
  if (list->nkids == list->capk) {
    list->capk = list->capk ? list->capk * 2 : 4;
    list->kids = realloc(list->kids, list->capk * sizeof(Node *));
  }
  list->kids[list->nkids++] = kid;
}
const char *node_kind_name(NodeKind k) {
  switch (k) {
    case N_PROGRAM: return "Program";
    case N_BLOCK: return "Block";
    case N_DECL: return "Declaration";
    case N_DECLARATOR: return "Declarator";
    case N_PRINT: return "Print";
    case N_IF: return "If";
    case N_WHILE: return "While";
    case N_EXPR_STMT: return "ExprStmt";
    case N_EMPTY: return "Empty";
    case N_INT: return "Int";
    case N_VAR: return "Var";
    case N_STR: return "String";
    case N_BINOP: return "BinOp";
    case N_UNOP: return "UnOp";
    case N_ASSIGN: return "Assign";
    case N_INCDEC: return "IncDec";
    case N_AND: return "And";
    case N_OR: return "Or";
    case N_COMMA: return "Comma";
  }
  return "?";
}
const char *op_text(int op) {
  switch (op) {
    case OP_ADD: return "+"; case OP_SUB: return "-"; case OP_MUL: return "*";
    case OP_DIV: return "/"; case OP_MOD: return "%";
    case OP_LT: return "<"; case OP_GT: return ">"; case OP_LE: return "<=";
    case OP_GE: return ">="; case OP_EQ: return "=="; case OP_NE: return "!=";
    case OP_NEG: return "-"; case OP_PLUS: return "+"; case OP_NOT: return "DILI";
    case OP_ASSIGN: return "=";
    case OP_PREINC: return "++ (prefix)"; case OP_PREDEC: return "-- (prefix)";
    case OP_POSTINC: return "++ (postfix)"; case OP_POSTDEC: return "-- (postfix)";
  }
  return "?";
}
int node_has_side_effects(Node *n) {
  if (!n) return 0;
  switch (n->kind) {
    case N_ASSIGN: case N_INCDEC: return 1;
    case N_BINOP:
      /* division may trap at run time: keep it */
      if (n->op == OP_DIV || n->op == OP_MOD) return 1;
      return node_has_side_effects(n->a) || node_has_side_effects(n->b);
    case N_UNOP: return node_has_side_effects(n->a);
    case N_AND: case N_OR: case N_COMMA:
      return node_has_side_effects(n->a) || node_has_side_effects(n->b);
    default: return 0;
  }
}

/* ------------------------------------------------------------ optimizer notes */
OptNote *g_opts;
int g_nopts;
static int g_capopts;
void opt_note(int line, const char *fmt, ...) {
  if (g_nopts == g_capopts) {
    g_capopts = g_capopts ? g_capopts * 2 : 16;
    g_opts = realloc(g_opts, g_capopts * sizeof(OptNote));
  }
  char tmp[400];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);
  g_opts[g_nopts].what = xstrdup(tmp);
  g_opts[g_nopts].line = line;
  g_nopts++;
}

/* ---- "is not declared" with a helpful suggestion -------------------------------- */
static int edit_distance(const char *a, const char *b) {
  int la = (int)strlen(a), lb = (int)strlen(b);
  if (la > 40 || lb > 40) return 99;
  int d[41][41];
  for (int i = 0; i <= la; i++) d[i][0] = i;
  for (int j = 0; j <= lb; j++) d[0][j] = j;
  for (int i = 1; i <= la; i++)
    for (int j = 1; j <= lb; j++) {
      int c = toupper((unsigned char)a[i - 1]) == toupper((unsigned char)b[j - 1]) ? 0 : 1;
      int v = d[i - 1][j] + 1;
      if (d[i][j - 1] + 1 < v) v = d[i][j - 1] + 1;
      if (d[i - 1][j - 1] + c < v) v = d[i - 1][j - 1] + c;
      d[i][j] = v;
    }
  return d[la][lb];
}

/* writes the message for an undeclared name; returns 1 when the name looks like a
 * mistyped keyword or a word from another language (C, Python, ...) */
int undeclared_message(const char *name, const char **known, int nknown, char *out, size_t n) {
  static const char *kw[] = { "ENTEGER", "PRENT", "KUNG", "KUNDILI", "SAMTANG", "UG", "OR", "DILI" };
  static const struct { const char *word, *bai; } foreign[] = {
    {"if", "KUNG"}, {"else", "KUNDILI"}, {"elif", "KUNDILI KUNG"}, {"elseif", "KUNDILI KUNG"},
    {"while", "SAMTANG"}, {"for", "SAMTANG"}, {"loop", "SAMTANG"},
    {"print", "PRENT"}, {"printf", "PRENT"}, {"println", "PRENT"}, {"puts", "PRENT"}, {"cout", "PRENT"},
    {"echo", "PRENT"}, {"write", "PRENT"}, {"display", "PRENT"},
    {"int", "ENTEGER"}, {"long", "ENTEGER"}, {"integer", "ENTEGER"}, {"var", "ENTEGER"}, {"let", "ENTEGER"},
    {"and", "UG"}, {"not", "DILI"}, {"kundi", "KUNDILI"},
  };
  static const char *absent[] = { "return", "break", "continue", "do", "switch", "case", "default", "goto",
                                  "function", "def", "void", "main", "scanf", "input", "true", "false", "null" };
  for (size_t i = 0; i < sizeof kw / sizeof kw[0]; i++)
    if (strcasecmp(name, kw[i]) == 0) {
      snprintf(out, n, "'%s' is not declared; did you mean %s? (BaiScript keywords are written in capital letters)", name, kw[i]);
      return 1;
    }
  for (size_t i = 0; i < sizeof foreign / sizeof foreign[0]; i++)
    if (strcasecmp(name, foreign[i].word) == 0) {
      snprintf(out, n, "'%s' is not a BaiScript keyword; did you mean %s?", name, foreign[i].bai);
      return 1;
    }
  for (size_t i = 0; i < sizeof absent / sizeof absent[0]; i++)
    if (strcasecmp(name, absent[i]) == 0) {
      snprintf(out, n, "'%s' is not part of BaiScript (it has only ENTEGER, PRENT, KUNG, KUNDILI and SAMTANG statements)", name);
      return 1;
    }
  int len = (int)strlen(name);
  if (len >= 3) {
    for (size_t i = 0; i < sizeof kw / sizeof kw[0]; i++)
      if (edit_distance(name, kw[i]) <= (len >= 6 ? 2 : 1)) {
        snprintf(out, n, "'%s' is not declared; did you mean %s? (BaiScript keywords are written in capital letters)", name, kw[i]);
        return 1;
      }
    const char *best = NULL; int bestd = 99;
    for (int i = 0; i < nknown; i++) {
      if (!known[i] || !strcmp(known[i], name)) continue;
      int dd = edit_distance(name, known[i]);
      if (dd < bestd) { bestd = dd; best = known[i]; }
    }
    if (best && bestd <= (len >= 6 ? 2 : 1)) {
      snprintf(out, n, "'%s' is not declared; did you mean '%s'?", name, best);
      return 0;
    }
  }
  snprintf(out, n, "'%s' is not declared (declare it first, e.g. ENTEGER %s!)", name, name);
  return 0;
}
