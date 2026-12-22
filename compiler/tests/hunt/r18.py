import subprocess, json, glob, os
BAIC=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baic')
extra = {
 'ctrl_out': 'PRENT "a\x01b\x1fc\x7f"!',
 'quote_bs': r'PRENT "\"\\\"", "\t\r\n"!',
 'u2028': 'PRENT 1! // \u2028 line sep',
 'err_ctrl': 'ENTEGER a\x02 = 1!',
 'err_quote_ident': 'ENTEGER "a" = 1!',
 'long_err': 'ENTEGER ' + 'q'*5000 + ' = 1! PRENT ' + 'q'*4999 + '!',
}
os.makedirs('/tmp/dump2', exist_ok=True)
for k, v in extra.items(): open(f'/tmp/dump2/{k}.bai', 'w', newline='').write(v)
bad = 0
for f in sorted(glob.glob('/tmp/dump/*.bai') + glob.glob('/tmp/dump2/*.bai')):
    for o in ('-O1', '-O0'):
        r = subprocess.run([BAIC, '--json', o, f], capture_output=True)
        try:
            d = json.loads(r.stdout.decode('utf-8'))
        except Exception as e:
            bad += 1; print('BAD JSON', f, o, e, r.stdout[:200]); continue
        for dg in d.get('diagnostics', []):
            if not isinstance(dg.get('line'), int) or dg['line'] < 0: print('BAD LINE', f, dg); bad += 1
            if len(dg.get('message', '')) > 400: print('LONG MSG', os.path.basename(f), len(dg['message']), dg['message'][:120]); bad += 1
print('bad', bad)
