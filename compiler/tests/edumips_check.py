#!/usr/bin/env python3
"""Compile each .bai with baic, run the .s in the real EduMIPS64 core (headless),
and check that (1) program output and (2) every machine-code word match."""
import json, subprocess, sys, os
BAIC = os.path.join(os.path.dirname(__file__), '..', 'baic')
EMU_CP = os.environ.get('EDUMIPS_CP', os.path.join(os.path.dirname(__file__), '..', '..', 'tools', 'edumips-check', 'out'))
env = dict(os.environ, JAVA_TOOL_OPTIONS='', _JAVA_OPTIONS='')
fails = 0
for path in sys.argv[1:]:
    for opt in ('-O1', '-O0'):
        r = subprocess.run([BAIC, '--json', opt, path], capture_output=True, text=True)
        j = json.loads(r.stdout)
        name = f'{os.path.basename(path)} {opt}'
        if not j['ok']:
            print(f'SKIP {name}: compile errors'); continue
        s = path[:-4] + opt + '.s'
        open(s, 'w').write(j['asm'])
        for mode in ('', 'delay'):
            e = subprocess.run(['java', '-cp', EMU_CP, 'RunBai', s] + ([mode] if mode else []),
                               capture_output=True, env=env, timeout=300)
            edu_out = e.stdout.decode('latin-1')  # bytes: keep \r exactly
            ours = j['run']['output']
            ok_out = edu_out == ours
            hexes = [l.split()[1] for l in open(s + '.edumips.hex')] if os.path.exists(s + '.edumips.hex') else []
            mine = [m['hex'] for m in j['machine']]
            ok_hex = hexes == mine
            status = 'OK  ' if ok_out and ok_hex else 'FAIL'
            if not (ok_out and ok_hex): fails += 1
            print(f'{status} {name}{" (delay slot)" if mode else ""}: output {"same" if ok_out else "DIFFERENT"}, '
                  f'machine code {"same" if ok_hex else "DIFFERENT"} ({len(mine)} words)')
            if not ok_out:
                print('   ours    :', repr(ours[:300])); print('   edumips :', repr(edu_out[:300]))
            if not ok_hex:
                for i, (a, b) in enumerate(zip(mine, hexes)):
                    if a != b: print(f'   first diff at word {i}: ours {a} edumips {b}  ({j["machine"][i]["asm"]})'); break
                if len(mine) != len(hexes): print('   lengths', len(mine), len(hexes))
sys.exit(1 if fails else 0)
