/* optimize.c - machine-independent optimizations on the AST
 *
 *   - constant folding:      2 * 3 + 1        ->  7
 *   - algebraic identities:  x + 0, x * 1     ->  x
 *   - short-circuit folding: 0 UG x           ->  0
 *   - dead-branch removal:   KUNG (0) ...     ->  (removed)
 *   - dead loops:            SAMTANG (0) ...  ->  (removed)
 *   - useless statements:    a + b!           ->  (removed)
 *
 * Integer arithmetic wraps around at 64 bits, exactly like the
 * MIPS64 DADDU/DSUBU/DMULT instructions the program will run on.
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static int is_int(Node *n) { return n && n->kind == N_INT; }

static Node *mk_int(i64 v, Node *at) {
  Node *n = node_new(N_INT, at->line, at->col);
  n->ival = v;
  return n;
}

/* wrap-around arithmetic, same results as EduMIPS64 (Java long) */
int bai_eval_binop(int op, i64 a, i64 b, i64 *out) {
  u64 ua = (u64)a, ub = (u64)b;
  switch (op) {
    case OP_ADD: *out = (i64)(ua + ub); return 1;
    case OP_SUB: *out = (i64)(ua - ub); return 1;
    case OP_MUL: *out = (i64)(ua * ub); return 1;
    case OP_DIV:
      if (b == 0) return 0;
      if (a == LLONG_MIN && b == -1) { *out = LLONG_MIN; return 1; }
      *out = a / b; return 1;
    case OP_MOD:
      if (b == 0) return 0;
      if (a == LLONG_MIN && b == -1) { *out = 0; return 1; }
      *out = a % b; return 1;
    case OP_LT: *out = a < b; return 1;
    case OP_GT: *out = a > b; return 1;
    case OP_LE: *out = a <= b; return 1;
    case OP_GE: *out = a >= b; return 1;
    case OP_EQ: *out = a == b; return 1;
    case OP_NE: *out = a != b; return 1;
  }
  return 0;
}

static Node *fold(Node *n);

static Node *fold_bin(Node *n) {
  n->a = fold(n->a);
  n->b = fold(n->b);
  i64 v;
  if (is_int(n->a) && is_int(n->b) && bai_eval_binop(n->op, n->a->ival, n->b->ival, &v)) {
    opt_note(n->line, "constant folding: %lld %s %lld  ->  %lld", n->a->ival, op_text(n->op), n->b->ival, v);
    Node *r = mk_int(v, n);
    r->paren = n->paren;
    return r;
  }
  /* algebraic identities (only when the dropped operand is a plain constant) */
  if (is_int(n->b)) {
    i64 c = n->b->ival;
    if ((n->op == OP_ADD || n->op == OP_SUB) && c == 0) {
      opt_note(n->line, "algebraic simplification: x %s 0  ->  x", op_text(n->op));
      return n->a;
    }
    if ((n->op == OP_MUL || n->op == OP_DIV) && c == 1) {
      opt_note(n->line, "algebraic simplification: x %s 1  ->  x", op_text(n->op));
      return n->a;
    }
  }
  if (is_int(n->a) && n->op == OP_ADD && n->a->ival == 0) {
    opt_note(n->line, "algebraic simplification: 0 + x  ->  x");
    return n->b;
  }
  if (is_int(n->a) && n->op == OP_MUL && n->a->ival == 1) {
    opt_note(n->line, "algebraic simplification: 1 * x  ->  x");
    return n->b;
  }
  return n;
}

/* (e != 0) as a node: the value of a logical operator is always 0 or 1 */
static Node *truth_of(Node *e, Node *at) {
  if (is_int(e)) return mk_int(e->ival != 0, at);
  Node *n = node_new(N_BINOP, at->line, at->col);
  n->op = OP_NE; n->a = e; n->b = mk_int(0, at);
  return n;
}

static Node *fold(Node *n) {
  if (!n) return n;
  switch (n->kind) {
    case N_BINOP: return fold_bin(n);
    case N_UNOP:
      n->a = fold(n->a);
      if (is_int(n->a)) {
        i64 a = n->a->ival, v = 0;
        if (n->op == OP_NEG) v = (i64)(0ULL - (u64)a);
        else if (n->op == OP_PLUS) v = a;
        else v = (a == 0);
        opt_note(n->line, "constant folding: %s%s%lld  ->  %lld", op_text(n->op), n->op == OP_NOT ? " " : "", a, v);
        return mk_int(v, n);
      }
      if (n->op == OP_PLUS) return n->a;
      return n;
    case N_AND:
      n->a = fold(n->a);
      n->b = fold(n->b);
      if (is_int(n->a)) {
        if (n->a->ival == 0) {
          opt_note(n->line, "short-circuit folding: 0 UG x  ->  0 (x is never evaluated)");
          return mk_int(0, n);
        }
        opt_note(n->line, "short-circuit folding: (nonzero) UG x  ->  (x != 0)");
        return truth_of(n->b, n);
      }
      return n;
    case N_OR:
      n->a = fold(n->a);
      n->b = fold(n->b);
      if (is_int(n->a)) {
        if (n->a->ival != 0) {
          opt_note(n->line, "short-circuit folding: (nonzero) OR x  ->  1 (x is never evaluated)");
          return mk_int(1, n);
        }
        opt_note(n->line, "short-circuit folding: 0 OR x  ->  (x != 0)");
        return truth_of(n->b, n);
      }
      return n;
    case N_COMMA:
      n->a = fold(n->a);
      n->b = fold(n->b);
      if (!node_has_side_effects(n->a)) {
        opt_note(n->line, "removed the left side of a comma expression: it has no effect");
        return n->b;
      }
      return n;
    case N_ASSIGN:
      n->a = fold(n->a);
      return n;
    default:
      return n;
  }
}

static Node *empty_at(Node *at) { return node_new(N_EMPTY, at->line, at->col); }

static Node *fold_stmt(Node *n) {
  if (!n) return n;
  switch (n->kind) {
    case N_PROGRAM: case N_BLOCK:
      for (int i = 0; i < n->nkids; i++) n->kids[i] = fold_stmt(n->kids[i]);
      return n;
    case N_DECL:
      for (int i = 0; i < n->nkids; i++) n->kids[i]->a = fold(n->kids[i]->a);
      return n;
    case N_PRINT:
      for (int i = 0; i < n->nkids; i++) n->kids[i] = fold(n->kids[i]);
      return n;
    case N_EXPR_STMT:
      n->a = fold(n->a);
      if (!node_has_side_effects(n->a)) {
        opt_note(n->line, "removed a statement with no effect");
        return empty_at(n);
      }
      return n;
    case N_IF:
      n->a = fold(n->a);
      n->b = fold_stmt(n->b);
      n->c = fold_stmt(n->c);
      if (is_int(n->a)) {
        if (n->a->ival) {
          opt_note(n->line, "dead-branch removal: KUNG condition is always true%s", n->c ? "; KUNDILI branch removed" : "");
          return n->b;
        }
        opt_note(n->line, "dead-branch removal: KUNG condition is always false%s", n->c ? "; only KUNDILI branch kept" : "; statement removed");
        return n->c ? n->c : empty_at(n);
      }
      return n;
    case N_WHILE:
      n->a = fold(n->a);
      n->b = fold_stmt(n->b);
      if (is_int(n->a) && n->a->ival == 0) {
        opt_note(n->line, "dead-loop removal: SAMTANG condition is always false");
        return empty_at(n);
      }
      return n;
    default:
      return n;
  }
}

void optimize_ast(Node *prog) {
  fold_stmt(prog);
}
