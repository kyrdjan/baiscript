#!/usr/bin/env python3
"""Builds ide/index.html: embeds the WebAssembly compiler and the sample programs."""
import base64, json, os
here = os.path.dirname(os.path.abspath(__file__))
names = {
    '01_welcome': 'Welcome: multiplication table', '02_print': 'Scope 1: Print', '03_variables': 'Scope 2: Variables and assignment',
    '04_arithmetic': 'Scope 3: Arithmetic', '05_if': 'Scope 4: KUNG / KUNDILI', '06_loop': 'Scope 5: SAMTANG loop',
    '07_fibonacci': 'Fibonacci numbers', '08_primes': 'Prime numbers', '09_gcd': 'GCD (Euclid)',
    '10_scope': 'Block scope and side effects', '11_errors': 'Errors demo', '12_runtime': 'Runtime error: division by zero'}
samples = []
for f in sorted(os.listdir(os.path.join(here, 'samples'))):
    if f.endswith('.bai'):
        samples.append({'name': names.get(f[:-4], f[:-4]), 'code': open(os.path.join(here, 'samples', f)).read()})
wasm = base64.b64encode(open(os.path.join(here, '..', 'compiler', 'baiscript.wasm'), 'rb').read()).decode()
html = open(os.path.join(here, 'ide.template.html')).read()
html = html.replace('__WASM_B64__', wasm).replace('__SAMPLES_JSON__', json.dumps(samples).replace('</', '<\\/'))
open(os.path.join(here, 'index.html'), 'w').write(html)
print('wrote ide/index.html (%d KB)' % (len(html) // 1024))
