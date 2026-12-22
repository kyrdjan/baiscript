/* lexer.l - BaiScript lexical analyzer (Flex)
 *
 * Implements Section 2 of the BaiScript CFG V.3.0:
 *   - reserved words ENTEGER PRENT KUNG KUNDILI SAMTANG UG OR DILI
 *   - IDENT, INT, STRING token classes
 *   - C operators and punctuators, longest match (maximal munch)
 *   - // and block comments, whitespace skipped
 */
%{
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "bai.h"
#include "parser.tab.h"
#define YY_DECL int real_yylex(void)

int g_lex_record = 0;          /* 1 = record tokens for the Tokens view */
int g_brace_lines[256];        /* line of each open '{' */
int g_brace_depth = 0;
int g_close_matched = 0;    /* the last '}' closed an open '{' */
static int col = 1;            /* column of the next character */
static int comment_line, comment_col;

#define YY_USER_ACTION                                   \
  yylloc.first_line = yylineno; yylloc.first_column = col; \
  for (int i_ = 0; i_ < yyleng; i_++) {                    \
    if (yytext[i_] == '\n') { col = 1; }                    \
    else if ((yytext[i_] & 0xC0) != 0x80) col++; /* count UTF-8 characters, not bytes */ \
  }                                                       \
  yylloc.last_line = yylineno; yylloc.last_column = col - 1;

#define REC(type) do { if (g_lex_record) token_record(type, yytext, yylloc.first_line, yylloc.first_column); } while (0)

static Node *make_string(const char *text, int len, int line, int c);
%}

%option noyywrap yylineno nounput noinput
%x COMMENT

DIGIT    [0-9]
LETTER   [A-Za-z]
IDSTART  [A-Za-z_]
IDCHAR   [A-Za-z0-9_]

%%

[ \t\r\n]+                 { /* whitespace */ }
"//"[^\n]*                 { /* line comment */ }
"/*"                       { comment_line = yylloc.first_line; comment_col = yylloc.first_column; BEGIN(COMMENT); }
<COMMENT>"*/"              { BEGIN(INITIAL); }
<COMMENT>[^*\n]+           { }
<COMMENT>"*"               { }
<COMMENT>\n                { }
<COMMENT><<EOF>>           { diag(SEV_ERROR, PH_LEXICAL, comment_line, comment_col, "unterminated comment: '/*' is never closed with '*/'"); BEGIN(INITIAL); return 0; }

"ENTEGER"                  { REC("KEYWORD"); return ENTEGER; }
"PRENT"                    { REC("KEYWORD"); return PRENT; }
"KUNG"                     { REC("KEYWORD"); return KUNG; }
"KUNDILI"                  { REC("KEYWORD"); return KUNDILI; }
"SAMTANG"                  { REC("KEYWORD"); return SAMTANG; }
"UG"                       { REC("KEYWORD"); return UG; }
"OR"                       { REC("KEYWORD"); return OR; }
"DILI"                     { REC("KEYWORD"); return DILI; }

{IDSTART}{IDCHAR}*         { REC("IDENTIFIER"); yylval.sval = xstrdup(yytext); return IDENT; }

{DIGIT}+{IDSTART}{IDCHAR}* {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "invalid number '%s': an identifier cannot start with a digit", yytext);
                             REC("ERROR");
                             yylval.ival = 0; return INT;
                           }

{DIGIT}+"."{DIGIT}*        {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "'%s' is not an integer: BaiScript has no floating-point numbers", yytext);
                             REC("ERROR");
                             yylval.ival = 0; return INT;
                           }

{DIGIT}+                   {
                             REC("INTEGER");
                             errno = 0;
                             unsigned long long v = strtoull(yytext, NULL, 10);
                             if (errno != ERANGE && v == 9223372036854775808ULL) {
                               /* only valid as -9223372036854775808 (the smallest ENTEGER):
                                * kept as LLONG_MIN and checked in semantic.c */
                               yylval.ival = (long long)(-9223372036854775807LL - 1);
                               return INT;
                             }
                             if (errno == ERANGE || v > 9223372036854775807ULL) {
                               if (yyleng > 30)
                                 diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                      "integer literal %.12s...%s (%d digits) is too large (the largest ENTEGER is 9223372036854775807)",
                                      yytext, yytext + yyleng - 6, (int)yyleng);
                               else
                                 diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                      "integer literal %s is too large (the largest ENTEGER is 9223372036854775807)", yytext);
                               v = 0;
                             }
                             yylval.ival = (long long)v;
                             return INT;
                           }

\"([^"\\\n]|\\.)*\"        {
                             REC("STRING");
                             yylval.node = make_string(yytext, yyleng, yylloc.first_line, yylloc.first_column);
                             return STRING;
                           }
\"([^"\\\n]|\\.)*          {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "unterminated string: missing closing '\"' on this line");
                             REC("ERROR");
                             yylval.node = make_string("\"\"", 2, yylloc.first_line, yylloc.first_column);
                             return STRING;
                           }

"&&"                       {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "'&&' is C, not BaiScript: write UG for logical AND");
                             REC("ERROR"); return UG;
                           }
"||"                       {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "'||' is C, not BaiScript: write OR for logical OR");
                             REC("ERROR"); return OR;
                           }
"*/"                       {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "'*/' without a matching '/*' (a block comment starts with '/*')");
                             REC("ERROR");
                           }
'[^'\n]*'                  {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "single quotes are not used in BaiScript: write text in double quotes, like \"%.*s\"",
                                  yyleng - 2 > 40 ? 40 : (int)yyleng - 2, yytext + 1);
                             REC("ERROR");
                             yylval.node = make_string("\"\"", 2, yylloc.first_line, yylloc.first_column);
                             return STRING;
                           }
"++"                       { REC("OPERATOR"); return INC; }
"--"                       { REC("OPERATOR"); return DEC; }
"+="                       { REC("OPERATOR"); return ADD_ASSIGN; }
"-="                       { REC("OPERATOR"); return SUB_ASSIGN; }
"*="                       { REC("OPERATOR"); return MUL_ASSIGN; }
"/="                       { REC("OPERATOR"); return DIV_ASSIGN; }
"%="                       { REC("OPERATOR"); return MOD_ASSIGN; }
"=="                       { REC("OPERATOR"); return EQ; }
"!="                       { REC("OPERATOR"); return NE; }
"<="                       { REC("OPERATOR"); return LE; }
">="                       { REC("OPERATOR"); return GE; }
[-+*/%<>=]                 { REC("OPERATOR"); return yytext[0]; }
"{"                        { REC("PUNCTUATOR"); if (g_brace_depth < 256) g_brace_lines[g_brace_depth] = yylloc.first_line; g_brace_depth++; return '{'; }
"}"                        { REC("PUNCTUATOR"); g_close_matched = g_brace_depth > 0; if (g_brace_depth > 0) g_brace_depth--; return '}'; }
[(),!]                     { REC("PUNCTUATOR"); return yytext[0]; }

"\xEF\xBF\xBD"             {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "invalid character (a NUL byte or an unreadable character): the file is not plain text");
                             REC("ERROR");
                           }
[\xC2-\xF4][\x80-\xBF]+     {
                             diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                  "invalid character '%s': names may use only ASCII letters, digits and _", yytext);
                             REC("ERROR");
                           }
.                          {
                             unsigned char ch = (unsigned char)yytext[0];
                             if (ch >= 0x20 && ch < 0x7f)
                               diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                    "invalid character '%c'%s", ch,
                                    ch == '&' ? " (use UG for logical AND)" :
                                    ch == '|' ? " (use OR for logical OR)" :
                                    ch == ';' ? " (BaiScript statements end with '!')" :
                                    ch == '.' ? " (BaiScript has no floating-point numbers)" : "");
                             else
                               diag(SEV_ERROR, PH_LEXICAL, yylloc.first_line, yylloc.first_column,
                                    "invalid character (byte 0x%02X)", ch);
                             REC("ERROR");
                           }

%%

/* Decode a string literal (with its quotes) into bytes. */
static Node *make_string(const char *text, int len, int line, int c) {
  Node *n = node_new(N_STR, line, c);
  n->raw = xstrndup(text, len);
  char *out = xmalloc(len + 1);
  int k = 0, nonascii = 0;
  for (int i = 1; i < len - 1; i++) {
    char ch = text[i];
    if (ch == '\\' && i + 1 < len - 1) {
      char e = text[++i];
      switch (e) {
        case 'n': out[k++] = '\n'; break;
        case 't': out[k++] = '\t'; break;
        case 'r': out[k++] = '\r'; break;
        case '\\': out[k++] = '\\'; break;
        case '"': out[k++] = '"'; break;
        default:
          diag(SEV_ERROR, PH_LEXICAL, line, c + i - 1,
               "unknown escape sequence '\\%c' (allowed: \\n \\t \\r \\\\ \\\")", e);
      }
    } else {
      if ((unsigned char)ch >= 0x80 && !nonascii) {
        nonascii = 1;
        diag(SEV_ERROR, PH_LEXICAL, line, c,
             "this string has a non-ASCII character (such as an accented letter); EduMIPS64 can only print ASCII text");
      }
      out[k++] = ch;
    }
  }
  out[k] = 0;
  n->str = out;
  n->slen = k;
  return n;
}

static YY_BUFFER_STATE cur_buf;
void lexer_begin(const char *src) {
  if (cur_buf) { yy_delete_buffer(cur_buf); cur_buf = NULL; }
  yylineno = 1;
  col = 1;
  g_brace_depth = 0;
  BEGIN(INITIAL);
  /* a UTF-8 byte order mark (Windows Notepad adds one) is not part of the program */
  if ((unsigned char)src[0] == 0xEF && (unsigned char)src[1] == 0xBB && (unsigned char)src[2] == 0xBF) src += 3;
  cur_buf = yy_scan_string(src);
}
void lexer_end(void) {
  if (cur_buf) { yy_delete_buffer(cur_buf); cur_buf = NULL; }
}

/* Lex the whole input once just to fill the Tokens view. */
int bai_lex_only(const char *src) {
  int saved = g_ndiags;
  g_lex_record = 1;
  lexer_begin(src);
  while (real_yylex() != 0) {}
  lexer_end();
  g_lex_record = 0;
  return g_ndiags - saved;
}
