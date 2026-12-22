from hunt import run, ASAN
tests = {
 'vars_2000': 'ENTEGER ' + ', '.join(f'v{i} = {i}' for i in range(2000)) + '!\nPRENT v1999 + v0!',
 'vars_10000': 'ENTEGER ' + ', '.join(f'v{i}' for i in range(10000)) + '!\nPRENT v9999!',
 'strings_big': ''.join(f'PRENT "{"x"*900}{i}"!\n' for i in range(60)),
 'strings_huge': ''.join(f'PRENT "{"y"*1000}{i}"!\n' for i in range(400)),
 'same_string_many': 'PRENT "hello"!\n' * 3000,
}
for k, s in tests.items():
    c, o, e = run(ASAN, s)
    print(k, c, len(o), ' | '.join(l.split(': ',1)[-1] for l in e.splitlines() if 'p.bai' in l and 'never used' not in l)[:300])
