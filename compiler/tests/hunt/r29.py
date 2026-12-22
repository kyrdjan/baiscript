import random
from hunt import check
from cgen import c_out
r = random.Random(29)
def cond():
    a = r.choice('abc'); n = r.randint(0, 6)
    base = r.choice([(f'{a} < {n}', f'{a} < {n}'), (f'{a} != {n}', f'{a} != {n}'), (a, a), (f'DILI {a}', f'!{a}'), (f'{a}++ < {n}', f'{a}++ < {n}')])
    tail = r.choice([('', ''), (' OR 0', ' || 0'), (' UG 1', ' && 1'), (' OR 1', ' || 1'), (' UG 0', ' && 0'), (' UG (1 OR 0)', ' && (1 || 0)'), (' OR DILI 1', ' || !1')])
    return base[0] + tail[0], base[1] + tail[1]
uid = [0]
def stmt(d):
    k = r.random(); a = r.choice('abc'); n = r.randint(1, 3)
    if d > 2 or k < 0.4:
        return r.choice([(f'{a}++!', f'{a}++;'), (f'{a} += {n}!', f'{a} += {n};'), (f'PRENT {a}, " "!', f'printf("%lld ", {a});'), (f'{a} = {a} * 2 % 7!', f'{a} = {a} * 2 % 7;'), ('!', ';')])
    if k < 0.7:
        cb, cc = cond(); sb, sc = stmt(d + 1)
        if r.random() < .5: return f'KUNG ({cb}) {sb}', f'if ({cc}) {sc}'
        eb, ec = stmt(d + 1); return f'KUNG ({cb}) {sb} KUNDILI {eb}', f'if ({cc}) {sc} else {ec}'
    if k < 0.85:
        ss = [stmt(d + 1) for _ in range(r.randint(0, 3))]
        return '{ ' + ' '.join(s[0] for s in ss) + ' }', '{ ' + ' '.join(s[1] for s in ss) + ' }'
    uid[0] += 1; g = f'g{uid[0]}'; cb, cc = cond(); sb, sc = stmt(d + 1)
    return (f'{{ ENTEGER {g} = 0! SAMTANG (({cb}) UG {g}++ < 6) {sb} }}', f'{{ long long {g} = 0; while (({cc}) && {g}++ < 6) {sc} }}')
C = []
for k in range(150):
    ps = [stmt(0) for _ in range(r.randint(2, 6))]
    bai = 'ENTEGER a = 0, b = 3, c = 5!\n' + '\n'.join(p[0] for p in ps) + '\nPRENT a, " ", b, " ", c!'
    cs = 'long long a = 0, b = 3, c = 5;\n' + '\n'.join(p[1] for p in ps) + '\nprintf("%lld %lld %lld", a, b, c);'
    C.append((f'cc{k}', bai, c_out(cs)))
check(C)
