import random
from hunt import check
from cgen import c_out
r = random.Random(26)
C = []
def ex(vs, d):
    if d == 0 or r.random() < 0.15:
        return r.choice(vs) if r.random() < .8 else str(r.randint(0, 99))
    op = r.choice(['+', '-', '*', '+', '-', '<', '==', '!='])
    return f'({ex(vs, d-1)} {op} {ex(vs, d-1)})'
for k in range(25):
    n = r.randint(20, 40); vs = [f'x{i}' for i in range(n)]
    decl = ', '.join(f'{v} = {r.randint(-50, 50)}' for v in vs)
    es = [ex(vs, r.randint(4, 7)) for _ in range(r.randint(1, 70))]
    bai = f'ENTEGER {decl}!\nPRENT ' + ', " ", '.join(es) + '!'
    c = f'long long {decl};\n' + ''.join(f'printf("%lld{" " if i < len(es)-1 else ""}", (long long)({e}));\n' for i, e in enumerate(es))
    C.append((f'regp{k}', bai, c_out(c)))
check(C)
