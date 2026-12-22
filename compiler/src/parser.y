/* parser.y - BaiScript syntax analyzer (Bison, LALR(1))
 *
 * Implements Section 3 of the BaiScript CFG V.3.0 and builds the AST.
 * The grammar has no %left/%right/%prec declarations: precedence,
 * associativity and the dangling else are all encoded in the rules,
 * and Bison reports 0 conflicts.
 */
%{
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "bai.h"

int real_yylex(void);
int yylex(void);
void yyerror(const char *s);
extern int yylineno;
void lexer_begin(const char *src);
void lexer_end(void);

static int syntax_errors = 0;
static Node *mk_bin(int op, Node *l, Node *r, int line, int col) {
  Node *n = node_new(N_BINOP, line, col);
  n->op = op; n->a = l; n->b = r;
  return n;
}
static Node *mk_var(char *name, int line, int col) {
  Node *n = node_new(N_VAR, line, col);
  n->name = name;
  return n;
}
%}

%locations
%define parse.error custom

%union {
  long long ival;
  char *sval;
  struct Node *node;
  int op;
}

%token ENTEGER "ENTEGER" PRENT "PRENT" KUNG "KUNG" KUNDILI "KUNDILI" SAMTANG "SAMTANG"
%token UG "UG" OR "OR" DILI "DILI"
%token <sval> IDENT "identifier"
%token <ival> INT "integer literal"
%token <node> STRING "string literal"
%token INC "'++'" DEC "'--'"
%token ADD_ASSIGN "'+='" SUB_ASSIGN "'-='" MUL_ASSIGN "'*='" DIV_ASSIGN "'/='" MOD_ASSIGN "'%='"
%token EQ "'=='" NE "'!='" LE "'<='" GE "'>='"

%type <node> program statement_list statement matched unmatched simple_statement block
%type <node> declaration declarator_list declarator printing print_list print_item
%type <node> expression assign_expr or_expr and_expr eq_expr rel_expr add_expr mul_expr unary_expr primary
%type <op> assign_op

%start program

%%

program
  : statement_list                      { $1->kind = N_PROGRAM; $1->line = 1; g_ast = $1; $$ = $1; }
  ;

statement_list
  : statement_list statement            { node_add($1, $2); $$ = $1; }
  | %empty                              { $$ = node_new(N_BLOCK, yylineno, 0); }
  ;

statement
  : matched                             { $$ = $1; }
  | unmatched                           { $$ = $1; }
  ;

matched
  : KUNG '(' expression ')' matched KUNDILI matched
                                        { $$ = node_new(N_IF, @1.first_line, @1.first_column); $$->a = $3; $$->b = $5; $$->c = $7; }
  | SAMTANG '(' expression ')' matched  { $$ = node_new(N_WHILE, @1.first_line, @1.first_column); $$->a = $3; $$->b = $5; }
  | simple_statement                    { $$ = $1; }
  ;

unmatched
  : KUNG '(' expression ')' statement   { $$ = node_new(N_IF, @1.first_line, @1.first_column); $$->a = $3; $$->b = $5; }
  | KUNG '(' expression ')' matched KUNDILI unmatched
                                        { $$ = node_new(N_IF, @1.first_line, @1.first_column); $$->a = $3; $$->b = $5; $$->c = $7; }
  | SAMTANG '(' expression ')' unmatched
                                        { $$ = node_new(N_WHILE, @1.first_line, @1.first_column); $$->a = $3; $$->b = $5; }
  ;

simple_statement
  : declaration '!'                     { $$ = $1; }
  | expression '!'                      { $$ = node_new(N_EXPR_STMT, @1.first_line, @1.first_column); $$->a = $1; }
  | printing '!'                        { $$ = $1; }
  | block                               { $$ = $1; }
  | '!'                                 { $$ = node_new(N_EMPTY, @1.first_line, @1.first_column); }
  | error '!'                           { $$ = node_new(N_EMPTY, @2.first_line, @2.first_column); yyerrok; }
  ;

block
  : '{' statement_list '}'              { $$ = $2; $$->kind = N_BLOCK; $$->line = @1.first_line; $$->col = @1.first_column; }
  ;

declaration
  : ENTEGER declarator_list             { $$ = $2; $$->line = @1.first_line; $$->col = @1.first_column; }
  ;

declarator_list
  : declarator_list ',' declarator      { node_add($1, $3); $$ = $1; }
  | declarator                          { $$ = node_new(N_DECL, @1.first_line, @1.first_column); node_add($$, $1); }
  ;

declarator
  : IDENT                               { $$ = node_new(N_DECLARATOR, @1.first_line, @1.first_column); $$->name = $1; }
  | IDENT '=' assign_expr               { $$ = node_new(N_DECLARATOR, @1.first_line, @1.first_column); $$->name = $1; $$->a = $3; }
  ;

printing
  : PRENT print_list                    { $$ = $2; $$->line = @1.first_line; $$->col = @1.first_column; }
  | PRENT                               { $$ = node_new(N_PRINT, @1.first_line, @1.first_column); }
  ;

print_list
  : print_list ',' print_item           { node_add($1, $3); $$ = $1; }
  | print_item                          { $$ = node_new(N_PRINT, @1.first_line, @1.first_column); node_add($$, $1); }
  ;

print_item
  : STRING                              { $$ = $1; }
  | assign_expr                         { $$ = $1; }
  ;

expression
  : expression ',' assign_expr          { $$ = node_new(N_COMMA, @2.first_line, @2.first_column); $$->a = $1; $$->b = $3; }
  | assign_expr                         { $$ = $1; }
  ;

assign_expr
  : or_expr                             { $$ = $1; }
  | IDENT assign_op assign_expr         { $$ = node_new(N_ASSIGN, @1.first_line, @1.first_column); $$->name = $1; $$->op = $2; $$->a = $3; }
  ;

assign_op
  : '='                                 { $$ = 0; }
  | ADD_ASSIGN                          { $$ = OP_ADD; }
  | SUB_ASSIGN                          { $$ = OP_SUB; }
  | MUL_ASSIGN                          { $$ = OP_MUL; }
  | DIV_ASSIGN                          { $$ = OP_DIV; }
  | MOD_ASSIGN                          { $$ = OP_MOD; }
  ;

or_expr
  : or_expr OR and_expr                 { $$ = node_new(N_OR, @2.first_line, @2.first_column); $$->a = $1; $$->b = $3; }
  | and_expr                            { $$ = $1; }
  ;

and_expr
  : and_expr UG eq_expr                 { $$ = node_new(N_AND, @2.first_line, @2.first_column); $$->a = $1; $$->b = $3; }
  | eq_expr                             { $$ = $1; }
  ;

eq_expr
  : eq_expr EQ rel_expr                 { $$ = mk_bin(OP_EQ, $1, $3, @2.first_line, @2.first_column); }
  | eq_expr NE rel_expr                 { $$ = mk_bin(OP_NE, $1, $3, @2.first_line, @2.first_column); }
  | rel_expr                            { $$ = $1; }
  ;

rel_expr
  : rel_expr '<' add_expr               { $$ = mk_bin(OP_LT, $1, $3, @2.first_line, @2.first_column); }
  | rel_expr '>' add_expr               { $$ = mk_bin(OP_GT, $1, $3, @2.first_line, @2.first_column); }
  | rel_expr LE add_expr                { $$ = mk_bin(OP_LE, $1, $3, @2.first_line, @2.first_column); }
  | rel_expr GE add_expr                { $$ = mk_bin(OP_GE, $1, $3, @2.first_line, @2.first_column); }
  | add_expr                            { $$ = $1; }
  ;

add_expr
  : add_expr '+' mul_expr               { $$ = mk_bin(OP_ADD, $1, $3, @2.first_line, @2.first_column); }
  | add_expr '-' mul_expr               { $$ = mk_bin(OP_SUB, $1, $3, @2.first_line, @2.first_column); }
  | mul_expr                            { $$ = $1; }
  ;

mul_expr
  : mul_expr '*' unary_expr             { $$ = mk_bin(OP_MUL, $1, $3, @2.first_line, @2.first_column); }
  | mul_expr '/' unary_expr             { $$ = mk_bin(OP_DIV, $1, $3, @2.first_line, @2.first_column); }
  | mul_expr '%' unary_expr             { $$ = mk_bin(OP_MOD, $1, $3, @2.first_line, @2.first_column); }
  | unary_expr                          { $$ = $1; }
  ;

unary_expr
  : primary                             { $$ = $1; }
  | IDENT INC                           { $$ = node_new(N_INCDEC, @1.first_line, @1.first_column); $$->name = $1; $$->op = OP_POSTINC; }
  | IDENT DEC                           { $$ = node_new(N_INCDEC, @1.first_line, @1.first_column); $$->name = $1; $$->op = OP_POSTDEC; }
  | INC IDENT                           { $$ = node_new(N_INCDEC, @1.first_line, @1.first_column); $$->name = $2; $$->op = OP_PREINC; }
  | DEC IDENT                           { $$ = node_new(N_INCDEC, @1.first_line, @1.first_column); $$->name = $2; $$->op = OP_PREDEC; }
  | '-' unary_expr                      { $$ = node_new(N_UNOP, @1.first_line, @1.first_column); $$->op = OP_NEG; $$->a = $2;
                                          if ($2->kind == N_INT) $2->op = 1; /* literal written right after '-' */ }
  | '+' unary_expr                      { $$ = node_new(N_UNOP, @1.first_line, @1.first_column); $$->op = OP_PLUS; $$->a = $2; }
  | DILI unary_expr                     { $$ = node_new(N_UNOP, @1.first_line, @1.first_column); $$->op = OP_NOT; $$->a = $2; }
  ;

primary
  : IDENT                               { $$ = mk_var($1, @1.first_line, @1.first_column); }
  | INT                                 { $$ = node_new(N_INT, @1.first_line, @1.first_column); $$->ival = $1; }
  | '(' expression ')'                  { $$ = $2; $$->paren = 1; }
  ;

%%

/* Track the previous token's end so "missing '!'" can point just after it. */
static int prev_end_line = 1, prev_end_col = 1, cur_end_line = 1, cur_end_col = 1;
static char prev_text[48], cur_text[48];  /* source text of the previous and current token */
extern char *yytext;
static int stmt_kw;
static int last_syntax_line;   /* line of the last syntax error reported */   /* PRENT or ENTEGER while inside such a statement, else 0 */
extern int g_close_matched;
int yylex(void) {
  int t = real_yylex();
  if (t == PRENT || t == ENTEGER) stmt_kw = t;
  else if (t == '!' || t == '{' || t == '}' || t == KUNG || t == SAMTANG || t == KUNDILI) stmt_kw = 0;
  memcpy(prev_text, cur_text, sizeof prev_text);
  snprintf(cur_text, sizeof cur_text, "%s", t ? yytext : "");
  prev_end_line = cur_end_line; prev_end_col = cur_end_col;
  cur_end_line = yylloc.last_line; cur_end_col = yylloc.last_column + 1;
  return t;
}

static const char *pretty(yysymbol_kind_t s) {
  switch (s) {
    case YYSYMBOL_YYEOF: return "end of program";
    case YYSYMBOL_YYerror: return "error";
    default: break;
  }
  return yysymbol_name(s);
}

extern int g_brace_lines[256];
extern int g_brace_depth;
static int line_has_lex_error(int line) {
  for (int i = 0; i < g_ndiags; i++)
    if (g_diags[i].phase == PH_LEXICAL && g_diags[i].line == line) return 1;
  return 0;
}

/* show a token in a message: punctuation in quotes, words and literals as they are */
static const char *show(const char *t) {
  static char bufs[2][64];
  static int which = 0;
  which ^= 1;
  if (!t[0]) return "the end of the program";
  if (t[0] == '"' || t[0] == '_' || (t[0] >= 'A' && t[0] <= 'Z') || (t[0] >= 'a' && t[0] <= 'z') || (t[0] >= '0' && t[0] <= '9'))
    return t;
  snprintf(bufs[which], sizeof bufs[which], "'%s'", t);
  return bufs[which];
}

static char char_after(int line, int col) {
  if (line < 1 || line > g_nsrc_lines) return 0;
  const char *s = g_src_lines[line - 1];
  int c = 1;
  for (const char *q = s; *q; q++) {
    if (((unsigned char)*q & 0xC0) == 0x80) continue;
    if (c == col) return q[1];
    c++;
  }
  return 0;
}

static int has_expected(yysymbol_kind_t *e, int n, const char *name) {
  for (int i = 0; i < n; i++) if (!strcmp(yysymbol_name(e[i]), name)) return 1;
  return 0;
}

static int report_syntax_error(const yypcontext_t *ctx) {
  if (++syntax_errors > 25) return 0;
  enum { MAXEXP = 12 };
  yysymbol_kind_t expected[MAXEXP];
  int n = yypcontext_expected_tokens(ctx, expected, MAXEXP);
  yysymbol_kind_t got = yypcontext_token(ctx);
  const YYLTYPE *loc = yypcontext_location(ctx);
  int expects_bang = 0;
  for (int i = 0; i < n; i++) {
    if (strcmp(yysymbol_name(expected[i]), "'!'") == 0) expects_bang = 1;
  }
  const char *gotname = yysymbol_name(got);
  /* a bad character or literal already explains this line: do not pile on */
  if (line_has_lex_error(loc->first_line) || line_has_lex_error(prev_end_line)) return 0;

  Buf b; buf_init(&b);
  #define HAS(name) has_expected(expected, n, name)
  int is_value = got == YYSYMBOL_STRING || got == YYSYMBOL_INT || got == YYSYMBOL_IDENT;
  int is_stmt_kw = got == YYSYMBOL_ENTEGER || got == YYSYMBOL_PRENT || got == YYSYMBOL_KUNG || got == YYSYMBOL_SAMTANG;
  int is_kw = is_stmt_kw || got == YYSYMBOL_KUNDILI || got == YYSYMBOL_UG || got == YYSYMBOL_OR || got == YYSYMBOL_DILI;
  if (got == YYSYMBOL_KUNDILI) {
    if (!strcmp(prev_text, ")"))
      buf_puts(&b, "KUNG needs a statement before KUNDILI (write { } or ! for an empty body)");
    else
      buf_puts(&b, "KUNDILI without a matching KUNG");
  } else if (!strcmp(gotname, "'}'") && syntax_errors > 1) {
    buf_free(&b); /* almost always a consequence of the previous error */
    return 0;
  } else if (!strcmp(gotname, "'}'") && !HAS("'}'") && expects_bang && g_close_matched) {
    /* the '}' closes a real block: the statement before it lacks its '!' */
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col, "expected '!' at the end of the statement (before '}')");
    buf_free(&b);
    return 0;
  } else if (!strcmp(gotname, "'}'") && !HAS("'}'")) {
    buf_puts(&b, "unmatched '}': there is no '{' for it to close");
  } else if (got == YYSYMBOL_YYEOF && syntax_errors > 1 && g_brace_depth == 0) {
    buf_free(&b);
    return 0;
  } else if (got == YYSYMBOL_YYEOF && g_brace_depth > 0) {
    int open_line = g_brace_lines[g_brace_depth - 1 < 256 ? g_brace_depth - 1 : 255];
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col,
         "missing '}': the block opened with '{' on line %d is never closed", open_line);
    buf_free(&b);
    return 0;
  } else if (got == YYSYMBOL_YYEOF && expects_bang) {
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col, "expected '!' at the end of the statement");
    buf_free(&b);
    return 0;
  } else if (HAS("')'") && !HAS("identifier")) {
    buf_printf(&b, "missing ')' before %s", show(cur_text));
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(gotname, "'!'") &&
             (isalnum((unsigned char)char_after(loc->first_line, loc->first_column)) || char_after(loc->first_line, loc->first_column) == '(' ||
              char_after(loc->first_line, loc->first_column) == '_')) {
    buf_puts(&b, "'!' ends a statement in BaiScript, so it cannot mean NOT: write DILI for logical NOT (for example DILI a)");
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(prev_text, "=") && (!strcmp(gotname, "'>'") || !strcmp(gotname, "'<'"))) {
    buf_printf(&b, "'=%c' is not an operator; did you mean '%c='?", gotname[1], gotname[1]);
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(prev_text, "<") && !strcmp(gotname, "'>'")) {
    buf_puts(&b, "'<>' is not an operator; did you mean '!=' (not equal)?");
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(prev_text, "==") && !strcmp(gotname, "'='")) {
    buf_puts(&b, "'===' is not an operator; did you mean '=='?");
  } else if (HAS("identifier") && HAS("integer literal") && got == YYSYMBOL_STRING && !HAS("string literal")) {
    buf_printf(&b, "a string cannot be used as a value: strings can only be printed, e.g. PRENT %s!", show(cur_text));
  } else if (HAS("identifier") && HAS("integer literal")) {
    if (is_kw)
      buf_printf(&b, "%s is a reserved word, not a value: expected %s", cur_text, HAS("string literal") ? "a value or a string" : "an expression");
    else if (!strcmp(gotname, "','"))
      buf_printf(&b, "missing %s before ','", HAS("string literal") ? "a print item" : "an expression");
    else
      buf_printf(&b, "expected %s before %s", HAS("string literal") ? "a value or a string" : "an expression",
                 show(cur_text));
  } else if (!strcmp(gotname, "')'") && !HAS("')'") && syntax_errors > 1 && loc->first_line == last_syntax_line) {
    buf_free(&b);  /* the earlier error on this line already broke the parentheses */
    return 0;
  } else if (!strcmp(gotname, "')'") && !HAS("')'")) {
    buf_puts(&b, "unmatched ')': there is no '(' for it to close");
  } else if (HAS("identifier") && is_kw) {
    buf_printf(&b, "%s is a reserved word and cannot be used as a variable name", show(cur_text));
  } else if (HAS("identifier")) {
    buf_printf(&b, "expected a variable name before %s", show(cur_text));
  } else if (expects_bang && (!strcmp(gotname, "'='") || !strcmp(gotname, "'+='") || !strcmp(gotname, "'-='") ||
             !strcmp(gotname, "'*='") || !strcmp(gotname, "'/='") || !strcmp(gotname, "'%='"))) {
    buf_printf(&b, "only a variable can be assigned: the left side of %s must be a variable name", gotname);
  } else if ((!strcmp(gotname, "'++'") || !strcmp(gotname, "'--'")) && expects_bang) {
    buf_printf(&b, "%s can only be applied to a variable", gotname);
  } else if (expects_bang && got != YYSYMBOL_YYEOF && loc->first_line > prev_end_line) {
    /* the statement on the previous line was not terminated */
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col,
         "expected '!' at the end of the statement (before %s on line %d)", cur_text, loc->first_line);
    buf_free(&b);
    return 0;
  } else if (expects_bang && is_stmt_kw) {
    buf_printf(&b, "expected '!' before %s", show(cur_text));
  } else if (expects_bang && !strcmp(gotname, "','") && (!strcmp(prev_text, "PRENT"))) {
    buf_puts(&b, "missing a print item before ','");
  } else if (expects_bang && got == YYSYMBOL_STRING && stmt_kw != PRENT) {
    buf_printf(&b, "a string cannot be used as a value: strings can only be printed, e.g. PRENT %s!", show(cur_text));
  } else if (expects_bang && is_value && (stmt_kw == PRENT || stmt_kw == ENTEGER)) {
    buf_printf(&b, "missing ',' between %s and %s (or a missing '!' to end the statement)", show(prev_text), show(cur_text));
  } else if (expects_bang && is_value) {
    buf_printf(&b, "missing an operator (such as + or =) or a '!' between %s and %s", show(prev_text), show(cur_text));
  } else if (got == YYSYMBOL_STRING) {
    buf_printf(&b, "unexpected string %s: did you forget PRENT? (strings can only be printed, e.g. PRENT %s!)", show(cur_text), show(cur_text));
  } else {
    buf_printf(&b, "unexpected %s", pretty(got));
    if (n > 0 && n < MAXEXP) {
      buf_puts(&b, "; expected ");
      for (int i = 0; i < n; i++) {
        if (i) buf_puts(&b, i == n - 1 ? " or " : ", ");
        buf_puts(&b, pretty(expected[i]));
      }
    }
  }
  #undef HAS
  last_syntax_line = loc->first_line;
  diag(SEV_ERROR, PH_SYNTAX, loc->first_line, loc->first_column, "%s", b.s);
  buf_free(&b);
  return 0;
}

static int yyreport_syntax_error(const yypcontext_t *ctx) { return report_syntax_error(ctx); }

void yyerror(const char *s) {
  if (strstr(s, "memory exhausted")) s = "the program is nested too deeply for the parser";
  diag(SEV_ERROR, PH_SYNTAX, yylloc.first_line, yylloc.first_column, "%s", s);
}

int bai_parse(const char *src) {
  syntax_errors = 0;
  stmt_kw = 0;
  last_syntax_line = 0;
  prev_end_line = prev_end_col = cur_end_line = cur_end_col = 1;
  prev_text[0] = cur_text[0] = 0;
  g_ast = NULL;
  lexer_begin(src);
  int r = yyparse();
  lexer_end();
  return r;
}
