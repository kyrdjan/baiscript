#!/usr/bin/env python3
"""Differential fuzzer: random BaiScript programs vs the same program in C (gcc).

Each random program is written twice: in BaiScript and in C (long long,
-fwrapv for wrap-around arithmetic). Division helpers reproduce the
BaiScript/EduMIPS64 rules (x / 0 stops the program with the same message,
LLONG_MIN / -1 wraps). The compiler's output (from its MIPS64 simulator)
must equal the C program's output byte for byte, with and without
optimization.

Side effects are only generated where C defines the order of evaluation
(statement level, comma operator, && / ||), so the C program is a valid oracle.

usage: fuzz.py [count] [seed] [mode]     mode: expr | prog | both
"""
import os, random, subprocess, sys, tempfile

BAIC = os.environ.get('BAIC') or os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'baic')
C_PRELUDE = r'''#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
static long long bdiv(long long a, long long b, int line) {
  if (b == 0) { printf("\nRuntime error [line %d]: division by zero\n", line); exit(0); }
  if (a == LLONG_MIN && b == -1) return LLONG_MIN;
  return a / b; }
static long long bmod(long long a, long long b, int line) {
  if (b == 0) { printf("\nRuntime error [line %d]: division by zero\n", line); exit(0); }
  if (a == LLONG_MIN && b == -1) return 0;
  return a % b; }
int main(void) {
'''

INTERESTING = [0, 1, -1, 2, 3, 7, 10, 255, 32767, 32768, -32768, -32769, 65535, 65536,
               2147483647, 2147483648, -2147483648, 4294967296, 9223372036854775807]


class Gen:
    def __init__(self, rnd):
        self.r = rnd
        self.vars = []          # names in scope (flat list, scopes pushed/popped)
        self.scopes = []
        self.line = 1
        self.counter = 0

    def lit(self):
        r = self.r
        v = r.choice(INTERESTING) if r.random() < 0.3 else r.randint(0, 50)
        return str(v)

    def var(self):
        return self.r.choice(self.vars) if self.vars else None

    # pure expression (no side effects) -> (bai, c)
    def expr(self, depth=0):
        r = self.r
        if depth > 4 or r.random() < 0.25:
            v = self.var()
            if v and r.random() < 0.6:
                return v, v
            l = self.lit()
            return l, l + 'LL'
        k = r.random()
        if k < 0.45:
            op = r.choice(['+', '-', '*', '/', '%', '+', '-', '*'])
            a, ca = self.expr(depth + 1)
            b, cb = self.expr(depth + 1)
            if op in ('/', '%') and r.random() < 0.75:   # mostly non-zero divisors, so programs run longer
                d = str(r.choice([1, 2, 3, 7, -3, 10, 65536]))
                b, cb = d, '(' + d + 'LL)'
            if op == '/':
                return f'({a} / {b})', f'bdiv(({ca}), ({cb}), {self.line})'
            if op == '%':
                return f'({a} % {b})', f'bmod(({ca}), ({cb}), {self.line})'
            return f'({a} {op} {b})', f'(({ca}) {op} ({cb}))'
        if k < 0.65:
            op = r.choice(['<', '>', '<=', '>=', '==', '!='])
            a, ca = self.expr(depth + 1)
            b, cb = self.expr(depth + 1)
            return f'({a} {op} {b})', f'(long long)(({ca}) {op} ({cb}))'
        if k < 0.8:
            op = r.choice(['UG', 'OR'])
            cop = '&&' if op == 'UG' else '||'
            a, ca = self.expr(depth + 1)
            b, cb = self.expr(depth + 1)
            return f'({a} {op} {b})', f'(long long)(({ca}) {cop} ({cb}))'
        op = r.choice(['-', '+', 'DILI'])
        a, ca = self.expr(depth + 1)
        if op == 'DILI':
            return f'DILI {a}', f'(long long)(!({ca}))'
        return f'{op}{a}' if not a.startswith(op) else f'{op}({a})', f'{op}({ca})'

    def stmt(self, depth=0):
        """returns (bai_lines, c_lines)"""
        r = self.r
        k = r.random()
        self.line += 1
        if (k < 0.15 or not self.vars) and depth < 3:
            name = f'v{self.counter}'
            self.counter += 1
            e, ce = self.expr()
            self.vars.append(name)
            return [f'ENTEGER {name} = {e}!'], [f'long long {name} = {ce};']
        if k < 0.40:
            v = self.var()
            op = r.choice(['=', '+=', '-=', '*=', '/=', '%=', '='])
            e, ce = self.expr()
            if op in ('/=', '%='):
                fn = 'bdiv' if op == '/=' else 'bmod'
                return [f'{v} {op} {e}!'], [f'{v} = {fn}({v}, ({ce}), {self.line});']
            return [f'{v} {op} {e}!'], [f'{v} {op} {ce};']
        if k < 0.48:
            v = self.var()
            op = r.choice(['++', '--'])
            pre = r.random() < 0.5
            return [f'{op}{v}!' if pre else f'{v}{op}!'], [f'{op}{v};' if pre else f'{v}{op};']
        if k < 0.53 and len(self.vars) >= 2:
            a, b = r.sample(self.vars, 2)
            e, ce = self.expr()
            return [f'{a} = {b} = {e}!'], [f'{a} = {b} = {ce};']
        if k < 0.58 and len(self.vars) >= 2:
            a, b = r.sample(self.vars, 2)
            e1, c1 = self.expr()
            e2, c2 = self.expr()
            return [f'{a} = {e1}, {b} = {e2}!'], [f'{a} = {c1}, {b} = {c2};']
        if k < 0.75:
            items = [self.expr() for _ in range(r.randint(1, 3))]
            bai = 'PRENT ' + ', " ", '.join(i[0] for i in items) + ', "\\n"!'
            fmt = ' '.join('%lld' for _ in items) + '\\n'
            c = 'printf("' + fmt + '", ' + ', '.join(f'(long long)({i[1]})' for i in items) + ');'
            return [bai], [c]
        if k < 0.88 and depth < 3:
            cond, cc = self.expr(2)
            tb, tc = self.block(depth + 1)
            if r.random() < 0.5:
                eb, ec = self.block(depth + 1)
                return (['KUNG (' + cond + ') {'] + tb + ['} KUNDILI {'] + eb + ['}'],
                        ['if (' + cc + ') {'] + tc + ['} else {'] + ec + ['}'])
            return ['KUNG (' + cond + ') {'] + tb + ['}'], ['if (' + cc + ') {'] + tc + ['}']
        if depth < 3:
            # bounded loop: a fresh counter guarantees termination
            name = f'k{self.counter}'
            self.counter += 1
            n = r.randint(0, 6)
            self.vars.append(name)
            cond, cc = self.expr(3)
            body_b, body_c = self.block(depth + 1, protect=name)
            self.vars.remove(name)
            return ([f'ENTEGER {name} = 0!', f'SAMTANG ({name} < {n} UG ({cond} OR 1)) {{'] + body_b + [f'{name}++!', '}'],
                    [f'long long {name} = 0;', f'while ({name} < {n} && (({cc}) || 1)) {{'] + body_c + [f'{name}++;', '}'])
        e, ce = self.expr()
        return [f'PRENT {e}, "\\n"!'], [f'printf("%lld\\n", (long long)({ce}));']

    def block(self, depth, protect=None):
        saved = list(self.vars)
        if protect:
            self.vars = [v for v in self.vars if v != protect]   # never assign the loop counter
        bb, cc = [], []
        for _ in range(self.r.randint(1, 4)):
            b, c = self.stmt(depth)
            bb += ['    ' + x for x in b]
            cc += ['    ' + x for x in c]
        self.vars = saved
        return bb, cc

    def program(self, n):
        bb, cc = [], []
        for _ in range(n):
            b, c = self.stmt()
            bb += b
            cc += c
        return bb, cc


def run(count, seed, mode):
    rnd = random.Random(seed)
    tmp = tempfile.mkdtemp(prefix='fuzz')
    fails = 0
    for i in range(count):
        g = Gen(rnd)
        if mode == 'expr':
            bb, cc = [], []
            g.vars = []
            for j in range(4):
                name = f'v{j}'
                val = rnd.choice(INTERESTING) * rnd.choice([1, -1])
                bb.append(f'ENTEGER {name} = {val}!'.replace('= -', '= -'))
                cc.append(f'long long {name} = {val}LL;' if val != -9223372036854775807 - 1 else f'long long {name} = LLONG_MIN;')
                g.vars.append(name)
            for _ in range(6):
                g.line = len(bb) + 1
                e, ce = g.expr()
                bb.append(f'PRENT {e}, "\\n"!')
                cc.append(f'printf("%lld\\n", (long long)({ce}));')
        else:
            bb, cc = g.program(rnd.randint(4, 14))
        # line numbers in the C helpers must match the BaiScript line of each statement
        bai_src = '\n'.join(bb) + '\n'
        c_lines = []
        for idx, (cl) in enumerate(cc):
            c_lines.append(cl)
        c_src = C_PRELUDE + '\n'.join(c_lines) + '\nreturn 0; }\n'
        # recompute the line numbers: each C statement maps to one BaiScript line
        fixed = []
        for idx, cl in enumerate(cc):
            import re
            fixed.append(re.sub(r', \d+\)', f', {idx + 1})', cl))
        c_src = C_PRELUDE + '\n'.join(fixed) + '\nreturn 0; }\n'
        bf, cf, xf = os.path.join(tmp, f'p{i}.bai'), os.path.join(tmp, f'p{i}.c'), os.path.join(tmp, f'p{i}')
        open(bf, 'w').write(bai_src)
        open(cf, 'w').write(c_src)
        cc_r = subprocess.run(['gcc', '-O0', '-fwrapv', '-w', '-o', xf, cf], capture_output=True, text=True)
        if cc_r.returncode:
            print('C compile failed (generator bug):', cc_r.stderr[:500]); fails += 1; continue
        exp = subprocess.run([xf], capture_output=True, timeout=10).stdout
        for opt in ('-O1', '-O0'):
            r = subprocess.run([BAIC, opt, bf], capture_output=True, timeout=60)
            if r.stdout != exp:
                fails += 1
                print(f'MISMATCH program {i} {opt}: {bf}')
                print('  expected:', exp[:200])
                print('  got     :', r.stdout[:200], r.stderr[:300])
                break
    print(f'{count} programs, {fails} failures')
    return fails


if __name__ == '__main__':
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 100
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    mode = sys.argv[3] if len(sys.argv) > 3 else 'expr'
    sys.exit(1 if run(count, seed, mode) else 0)
