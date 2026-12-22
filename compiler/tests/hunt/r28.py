import time, subprocess, tempfile
BAIC=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baic')
tests = {
 'lines_6000': 'ENTEGER a = 0!\n' + 'a = a + 1!\n' * 6000,
 'vars_3900_used': 'ENTEGER ' + ', '.join(f'v{i} = {i}' for i in range(3900)) + '!\n' + ''.join(f'v{i} += v{i-1}!\n' for i in range(1, 3900)) + 'PRENT v3899!',
 'blocks_3000': ''.join('{ ENTEGER t = %d! PRENT t! }\n' % i for i in range(3000)),
 'ifs_2000': 'ENTEGER a = 1!\n' + 'KUNG (a > 0) a++! KUNDILI a--!\n' * 2000 + 'PRENT a!',
 'loops_1000': 'ENTEGER i!\n' + 'i = 0! SAMTANG (i < 2) i++!\n' * 1000,
 'strings_distinct_900': ''.join(f'PRENT "s{i}"!\n' for i in range(900)),
 'errors_many': 'PRENT q!\n' * 5000,
 'syntax_errors_many': 'PRENT (!\n' * 5000,
 'warnings_many': ''.join(f'ENTEGER w{i}!\n' for i in range(3000)),
}
for k, s in tests.items():
    with tempfile.NamedTemporaryFile('w', suffix='.bai', delete=False) as f: f.write(s)
    for o in ('-O1',):
        t = time.time(); r = subprocess.run([BAIC, '--json', o, f.name], capture_output=True, timeout=600); dt = time.time() - t
        print(f'{k:22s} {dt:6.2f}s  json={len(r.stdout)//1024}KB')
