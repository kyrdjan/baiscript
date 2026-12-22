/* bai.h - shared declarations for the BaiScript compiler.
 *
 * Pipeline:  source -> lexer (Flex) -> parser (Bison) -> AST
 *            -> symbol table + semantic analysis
 *            -> optimizer (constant folding, dead branches)
 *            -> three-address code (TAC) -> TAC peephole
 *            -> MIPS64 code generation (EduMIPS64 syntax)
 *            -> assembler (machine code) -> simulator (program output)
 */
#ifndef BAI_H
#define BAI_H

#include <stdio.h>
#include <stdint.h>

typedef long long i64;
typedef unsigned long long u64;

/* ------------------------------------------------------------ text buffer */
typedef struct {
  char *s;
  int len, cap;
} Buf;
void buf_init(Buf *b);
void buf_free(Buf *b);
void buf_putc(Buf *b, char c);
void buf_puts(Buf *b, const char *s);
void buf_putn(Buf *b, const char *s, int n);
void buf_printf(Buf *b, const char *fmt, ...);
void buf_json_str(Buf *b, const char *s, int n); /* writes "..." escaped; n<0 = strlen */

void *xmalloc(size_t n);
void *xcalloc(size_t n, size_t m);
char *xstrdup(const char *s);
char *xstrndup(const char *s, int n);

/* ------------------------------------------------------------ diagnostics */
typedef enum { SEV_ERROR, SEV_WARNING, SEV_NOTE } Severity;
typedef enum { PH_LEXICAL, PH_SYNTAX, PH_SEMANTIC, PH_RUNTIME } Phase;

typedef struct {
  Severity sev;
  Phase phase;
  int line, col;
  char *msg;
} Diag;

void diag(Severity sev, Phase ph, int line, int col, const char *fmt, ...);
int undeclared_message(const char *name, const char **known, int nknown, char *out, size_t n);
int diag_count(Severity sev);
int diag_count_phase(Phase ph, Severity sev);
extern Diag *g_diags;
extern int g_ndiags;

/* ------------------------------------------------------------ tokens (for the Tokens view) */
typedef struct {
  const char *type; /* e.g. "KEYWORD", "IDENT" */
  char *lexeme;
  int line, col;
} TokenRec;
extern TokenRec *g_tokens;
extern int g_ntokens;
void token_record(const char *type, const char *lexeme, int line, int col);

/* ------------------------------------------------------------ AST */
typedef enum {
  /* statements */
  N_PROGRAM, N_BLOCK, N_DECL, N_DECLARATOR, N_PRINT, N_IF, N_WHILE, N_EXPR_STMT, N_EMPTY,
  /* expressions */
  N_INT, N_VAR, N_STR, N_BINOP, N_UNOP, N_ASSIGN, N_INCDEC, N_AND, N_OR, N_COMMA
} NodeKind;

/* operators */
enum {
  OP_ADD = 1, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
  OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE,
  OP_NEG, OP_PLUS, OP_NOT,
  OP_ASSIGN, /* plain = ; compound uses OP_ADD..OP_MOD in node->op2 */
  OP_PREINC, OP_PREDEC, OP_POSTINC, OP_POSTDEC
};
const char *op_text(int op);

struct Symbol;

typedef struct Node {
  NodeKind kind;
  int line, col;
  int op;         /* operator (BINOP, UNOP, INCDEC); for ASSIGN: 0 = plain, else compound op */
  int paren;      /* expression was written in parentheses */
  i64 ival;       /* N_INT */
  char *name;     /* N_VAR, N_DECLARATOR */
  char *str;      /* N_STR: decoded bytes */
  int slen;       /* N_STR: decoded length */
  char *raw;      /* N_STR: source text including quotes */
  struct Node *a, *b, *c; /* children: IF(cond, then, else) WHILE(cond, body) BINOP(l, r) ... */
  struct Node **kids;     /* lists: PROGRAM, BLOCK, DECL, PRINT */
  int nkids, capk;
  struct Symbol *sym;     /* resolved variable (N_VAR, N_DECLARATOR, N_ASSIGN, N_INCDEC) */
} Node;

Node *node_new(NodeKind k, int line, int col);
void node_add(Node *list, Node *kid);
const char *node_kind_name(NodeKind k);
int node_has_side_effects(Node *n);
extern Node *g_ast;

/* ------------------------------------------------------------ symbol table */
typedef struct Symbol {
  int id;
  char *name;
  const char *type;   /* always "ENTEGER" */
  int scope_id;       /* 0 = global */
  int depth;
  int decl_line, decl_col;
  int uses;           /* number of reads */
  int assigns;        /* number of writes (incl. initializer) */
  int has_init;
  int warned;         /* 'used before assigned' already reported */
  int self_reads;     /* reads that only update the variable itself (a++, a += 1, a = a + 1) */
  char label[80];     /* EduMIPS64 data label */
  i64 address;        /* data address after layout */
} Symbol;

typedef struct {
  int id;
  int parent;
  int depth;
  int line;           /* line where the block opens */
  const char *kind;   /* "global", "block" */
} Scope;

extern Symbol **g_syms;
extern int g_nsyms;
extern Scope *g_scopes;
extern int g_nscopes;

void semantic_analyze(Node *prog);

/* ------------------------------------------------------------ optimizer */
typedef struct {
  char *what;
  int line;
} OptNote;
extern OptNote *g_opts;
extern int g_nopts;
void opt_note(int line, const char *fmt, ...);
void optimize_ast(Node *prog);

/* source lines (for comments in TAC and assembly) */
extern char **g_src_lines;
extern int g_nsrc_lines;
int bai_eval_binop(int op, i64 a, i64 b, i64 *out);

/* ------------------------------------------------------------ TAC */
typedef enum { O_NONE, O_TEMP, O_VAR, O_CONST } OperandKind;
typedef struct {
  OperandKind kind;
  int temp;
  Symbol *sym;
  i64 c;
} Operand;

typedef enum {
  T_COPY,       /* x = y            */
  T_BIN,        /* x = y op z       */
  T_UN,         /* x = op y         */
  T_LABEL,      /* L:               */
  T_GOTO,       /* goto L           */
  T_IFZ,        /* ifFalse y goto L */
  T_IFNZ,       /* if y goto L      */
  T_IFREL,      /* if y relop z goto L */
  T_PRINT_BEGIN,/* begin PRENT      */
  T_PARAM_STR,  /* param "string"   */
  T_PARAM,      /* param y          */
  T_PRINT_END,  /* call PRENT, n    */
  T_STMT,       /* marker: start of a source statement (for comments) */
  T_HALT        /* end of program   */
} TacOp;

typedef struct {
  TacOp op;
  int aop;          /* arithmetic / relational operator */
  Operand x, y, z;
  int label;        /* target / defined label number */
  int line;         /* source line */
  Node *str;        /* T_PARAM_STR */
  int dead;         /* removed by peephole */
} Tac;

typedef struct {
  Tac *v;
  int n, cap;
  int ntemps;
  int nlabels;
} TacList;

void tac_generate(Node *prog, TacList *out);
void tac_peephole(TacList *t);
void tac_to_text(TacList *t, Buf *b, int json_lines);
void operand_text(Operand *o, Buf *b);

/* ------------------------------------------------------------ MIPS64 */
typedef enum {
  M_DADDU, M_DSUBU, M_DMULT, M_DDIV, M_MFLO, M_MFHI, M_SLT, M_SLTU, M_XOR, M_OR, M_AND,
  M_DSLL, M_DADDIU, M_SLTI, M_SLTIU, M_XORI, M_LD, M_SD, M_BEQ, M_BNE, M_J, M_SYSCALL, M_NOP,
  M_LABEL,  /* pseudo: code label */
  M_COMMENT /* pseudo: comment line */
} MOp;

typedef struct {
  MOp op;
  int rd, rs, rt;
  i64 imm;          /* immediate / shift amount / syscall code / data offset */
  int code_label;   /* branch/jump target, or label defined (M_LABEL); -1 = none */
  int data_label;   /* index into data items for ld/sd/daddiu label; -1 = none */
  char *comment;
  int line;         /* source line */
  /* filled by the assembler */
  int addr;
  uint32_t word;
} MInstr;

typedef enum { D_WORD, D_ASCIIZ, D_BYTES, D_SPACE } DataKind;
typedef struct {
  char label[80];
  DataKind kind;
  i64 value;        /* D_WORD initial value; D_SPACE byte count */
  char *bytes;      /* D_ASCIIZ / D_BYTES content (without terminator) */
  int nbytes;
  char *comment;
  int addr;         /* after layout */
  int size;         /* bytes occupied (multiple of 8) */
} DataItem;

typedef struct {
  MInstr *code;
  int ncode, capcode;
  DataItem *data;
  int ndata, capdata;
  int nlabels;
  char **label_names;   /* code label names */
  int data_size;
  int code_size;
  int div_addr;         /* address of the division-by-zero handler, or -1 */
} Program;

/* EduMIPS64 keeps code at byte addresses 0..32000 (Memory.CODELIMIT is compared with the
   byte address), so a program can have at most 32000 / 4 + 1 = 8001 instructions */
#define BAI_MAX_INSTR 8001

void codegen_mips(TacList *t, Program *p);
void mips_peephole(Program *p);
void assemble(Program *p);
void program_asm_text(Program *p, Buf *b);
void instr_text(Program *p, MInstr *m, Buf *b);

/* ------------------------------------------------------------ simulator */
typedef struct {
  int ok;              /* 1 = halted normally */
  char *output;
  char *error;
  i64 steps;
  int div_line;         /* source line of a division by zero, 0 = none */
} SimResult;
void simulate(Program *p, i64 max_steps, SimResult *r);

void tac_line_text(Tac *c, Buf *b);
void data_directive_text(DataItem *d, Buf *b);

/* ------------------------------------------------------------ driver */
char *bai_compile_json(const char *src, int optimize, int run);
void bai_reset(void);

/* parser interface */
int bai_parse(const char *src);
int bai_lex_only(const char *src);

#endif
