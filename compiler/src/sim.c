/* sim.c - MIPS64 simulator for the generated machine code
 *
 * Executes the 32-bit instruction words produced by the assembler (not the
 * TAC or the AST), with the same semantics as EduMIPS64 for the
 * instructions the compiler emits, including SYSCALL 5 (printf) and
 * SYSCALL 0 (exit). Branches have no delay slot (EduMIPS64's default);
 * the compiler puts a NOP after every branch anyway.
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define OUT_LIMIT (1 << 20)

typedef struct {
  i64 r[32];
  i64 lo, hi;
  unsigned char *mem;
  int memsize;
  Buf out;
} Cpu;

static int mem_ok(Cpu *c, i64 addr, int n) { return addr >= 0 && addr + n <= c->memsize; }

static i64 rd64(Cpu *c, i64 a) {
  u64 v = 0;
  for (int i = 7; i >= 0; i--) v = (v << 8) | c->mem[a + i];
  return (i64)v;
}
static void wr64(Cpu *c, i64 a, i64 v) {
  u64 u = (u64)v;
  for (int i = 0; i < 8; i++) { c->mem[a + i] = u & 0xFF; u >>= 8; }
}

static int fetch_string(Cpu *c, i64 addr, Buf *s) {
  while (1) {
    if (!mem_ok(c, addr, 1)) return 0;
    unsigned char ch = c->mem[addr++];
    if (!ch) return 1;
    buf_putc(s, (char)ch);
  }
}

static int do_printf(Cpu *c, char *err, int errn) {
  i64 base = c->r[14];
  if (!mem_ok(c, base, 8) || base % 8) { snprintf(err, errn, "printf: invalid parameter address %lld in r14", base); return 0; }
  i64 fmt_addr = rd64(c, base);
  Buf f; buf_init(&f);
  if (!fetch_string(c, fmt_addr, &f)) { buf_free(&f); snprintf(err, errn, "printf: invalid format string address %lld", fmt_addr); return 0; }
  i64 next = base + 8;
  for (int i = 0; i < f.len; i++) {
    if (f.s[i] != '%' || i + 1 >= f.len) { buf_putc(&c->out, f.s[i]); continue; }
    char t = f.s[++i];
    if (t == 'd' || t == 'i') {
      if (!mem_ok(c, next, 8)) { buf_free(&f); snprintf(err, errn, "printf: argument outside data memory"); return 0; }
      buf_printf(&c->out, "%lld", rd64(c, next));
      next += 8;
    } else if (t == 's') {
      if (!mem_ok(c, next, 8)) { buf_free(&f); snprintf(err, errn, "printf: argument outside data memory"); return 0; }
      fetch_string(c, rd64(c, next), &c->out);
      next += 8;
    } else if (t == '%') {
      buf_putc(&c->out, '%');
    }
    if (c->out.len > OUT_LIMIT) break;
  }
  c->r[1] = 0;
  buf_free(&f);
  return 1;
}

void simulate(Program *p, i64 max_steps, SimResult *res) {
  Cpu c;
  memset(&c, 0, sizeof c);
  c.memsize = p->data_size + 64;
  c.mem = xcalloc(c.memsize, 1);
  buf_init(&c.out);
  for (int i = 0; i < p->ndata; i++) {
    DataItem *d = &p->data[i];
    if (d->kind == D_WORD) wr64(&c, d->addr, d->value);
    else if (d->kind == D_ASCIIZ || d->kind == D_BYTES) memcpy(c.mem + d->addr, d->bytes, d->nbytes);
  }
  /* instruction memory: index by address / 4 */
  int ninstr = p->code_size / 4;
  uint32_t *imem = xcalloc(ninstr + 1, sizeof(uint32_t));
  int *srcline = xcalloc(ninstr + 1, sizeof(int));
  for (int i = 0; i < p->ncode; i++) {
    MInstr *m = &p->code[i];
    if (m->op == M_LABEL || m->op == M_COMMENT) continue;
    imem[m->addr / 4] = m->word;
    srcline[m->addr / 4] = m->line;
  }

  char err[300] = "";
  i64 pc = 0, steps = 0;
  res->div_line = 0;
  int ok = 0;
  while (1) {
    if (pc < 0 || pc / 4 >= ninstr || pc % 4) { snprintf(err, sizeof err, "program counter left the code segment (pc = %lld)", pc); break; }
    if (steps >= max_steps) {
      snprintf(err, sizeof err, "stopped after %lld instructions: the program may be in an infinite loop", steps);
      break;
    }
    if (c.out.len > OUT_LIMIT) { snprintf(err, sizeof err, "stopped: output is larger than 1 MB"); break; }
    if (pc == p->div_addr && !res->div_line) res->div_line = (int)c.r[5]; /* r5 = source line */
    uint32_t w = imem[pc / 4];
    i64 npc = pc + 4;
    steps++;
    int op = w >> 26, rs = (w >> 21) & 31, rt = (w >> 16) & 31, rd = (w >> 11) & 31, sa = (w >> 6) & 31, fn = w & 63;
    i64 imm = (int16_t)(w & 0xFFFF);
    i64 *R = c.r;
    if (op == 0) {
      switch (fn) {
        case 0x00: if (w != 0) { R[rd] = (i64)((uint32_t)R[rt] << sa); } break; /* nop / sll */
        case 0x2D: R[rd] = (i64)((u64)R[rs] + (u64)R[rt]); break;
        case 0x2F: R[rd] = (i64)((u64)R[rs] - (u64)R[rt]); break;
        case 0x1C: { __int128 pr = (__int128)R[rs] * (__int128)R[rt]; c.lo = (i64)(u64)pr; c.hi = (i64)(pr >> 64); break; }
        case 0x1E:
          if (R[rt] == 0) { snprintf(err, sizeof err, "division by zero (DDIV) at address %lld", pc); goto done; }
          if (R[rs] == LLONG_MIN && R[rt] == -1) { c.lo = LLONG_MIN; c.hi = 0; }
          else { c.lo = R[rs] / R[rt]; c.hi = R[rs] % R[rt]; }
          break;
        case 0x12: R[rd] = c.lo; break;
        case 0x10: R[rd] = c.hi; break;
        case 0x2A: R[rd] = R[rs] < R[rt]; break;
        case 0x2B: R[rd] = (u64)R[rs] < (u64)R[rt]; break;
        case 0x26: R[rd] = R[rs] ^ R[rt]; break;
        case 0x25: R[rd] = R[rs] | R[rt]; break;
        case 0x24: R[rd] = R[rs] & R[rt]; break;
        case 0x38: R[rd] = (i64)((u64)R[rt] << sa); break;
        case 0x0C: {
          int code = (w >> 6) & 0xFFFFF;
          if (code == 0) { ok = 1; goto done; }
          if (code == 5) { if (!do_printf(&c, err, sizeof err)) goto done; break; }
          snprintf(err, sizeof err, "unsupported SYSCALL %d", code);
          goto done;
        }
        default: snprintf(err, sizeof err, "unknown instruction 0x%08X at address %lld", w, pc); goto done;
      }
    } else {
      switch (op) {
        case 0x19: R[rt] = (i64)((u64)R[rs] + (u64)imm); break;
        case 0x0A: R[rt] = R[rs] < imm; break;
        case 0x0B: R[rt] = (u64)R[rs] < (u64)imm; break;
        case 0x0E: R[rt] = R[rs] ^ (i64)(w & 0xFFFF); break;
        case 0x0D: R[rt] = R[rs] | (i64)(w & 0xFFFF); break;
        case 0x37: case 0x3F: {
          i64 a = R[rs] + imm;
          if (!mem_ok(&c, a, 8) || a % 8) { snprintf(err, sizeof err, "invalid memory address %lld", a); goto done; }
          if (op == 0x37) R[rt] = rd64(&c, a); else wr64(&c, a, R[rt]);
          break;
        }
        case 0x04: if (R[rs] == R[rt]) npc = pc + 4 + imm * 4; break;
        case 0x05: if (R[rs] != R[rt]) npc = pc + 4 + imm * 4; break;
        case 0x02: npc = (pc & ~0x0FFFFFFFLL) | ((i64)(w & 0x3FFFFFF) << 2); break;
        default: snprintf(err, sizeof err, "unknown instruction 0x%08X at address %lld", w, pc); goto done;
      }
    }
    R[0] = 0;
    pc = npc;
  }
done:
  res->ok = ok;
  res->steps = steps;
  res->output = xstrdup(c.out.s);
  res->error = err[0] ? xstrdup(err) : NULL;
  buf_free(&c.out);
  free(c.mem);
  free(imem);
  free(srcline);
}
