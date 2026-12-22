#!/usr/bin/env python3
"""Bug-hunt harness. Each case: (name, source, expect) where expect is
  - a string: exact program output expected (optimized and -O0)
  - ('err', substr): compile must fail and diagnostics must contain substr
  - ('warn', substr): compile ok, diagnostics contain substr
  - None: only crash / sanitizer / O0-vs-O1 parity checks
Prints only problems, plus the diagnostics of every case when -v."""
import subprocess, sys, os, tempfile, json
BAIC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baic')
ASAN = os.environ.get('BAIC_ASAN', BAIC)   # a build with -fsanitize=address,undefined finds memory bugs
env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='print_stacktrace=1')
def run(binary, src, *opts, timeout=120):
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, 'p.bai'); open(p, 'w', encoding='utf-8', newline='').write(src)
        r = subprocess.run([binary, *opts, '-o', os.path.join(d, 'p.s'), p], capture_output=True, env=env, timeout=timeout)
        return r.returncode, r.stdout.decode('utf-8', 'replace'), r.stderr.decode('utf-8', 'replace').replace(p, 'p.bai')
def check(cases, verbose=False):
    if os.environ.get('DUMP'):
        os.makedirs(os.environ['DUMP'], exist_ok=True)
        for name, src, _ in cases: open(os.path.join(os.environ['DUMP'], name + '.bai'), 'w', encoding='utf-8', newline='').write(src)
        return
    bad = 0
    for name, src, expect in cases:
        probs = []
        try:
            c1, o1, e1 = run(ASAN, src)
            c0, o0, e0 = run(ASAN, src, '-O0')
        except subprocess.TimeoutExpired:
            print(f'[{name}] TIMEOUT'); bad += 1; continue
        for c, e, tag in ((c1, e1, 'O1'), (c0, e0, 'O0')):
            if 'Sanitizer' in e or 'runtime error:' in e.replace('Runtime error', '') or c < 0 or c > 3:
                probs.append(f'{tag} CRASH code={c}\n' + e[-1500:])
        diag1 = '\n'.join(l for l in e1.splitlines() if not l.startswith('wrote '))
        if not probs:
            if o1 != o0 or c1 != c0: probs.append(f'O1/O0 differ:\nO1({c1}): {o1!r}\nO0({c0}): {o0!r}')
            if isinstance(expect, str) and o1 != expect: probs.append(f'output {o1!r}\n  expected {expect!r}\n  diag: {diag1}')
            if isinstance(expect, tuple):
                kind, sub = expect
                if kind == 'err' and (c1 != 1 or sub not in e1): probs.append(f'expected error containing {sub!r}; got code {c1}\n{diag1}\nout:{o1!r}')
                if kind == 'warn' and (c1 != 0 or sub not in e1): probs.append(f'expected warning {sub!r}; got code {c1}\n{diag1}')
                if kind == 'nowarn' and ('warning' in e1 or c1 != 0): probs.append(f'unexpected diag:\n{diag1}')
        if probs:
            bad += 1; print(f'### [{name}]'); print('\n'.join(probs)); print('--- src:\n' + src[:600])
        elif verbose:
            print(f'[{name}] ok  out={o1[:120]!r}  diag={diag1[:300]!r}')
    print(f'== {len(cases)} cases, {bad} with problems')
