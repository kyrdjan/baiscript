from hunt import check
from cgen import c_out
import random
vals = [0,1,-1,2,-2,3,7,-7,10,32767,32768,-32768,-32769,65535,65536,2147483647,2147483648,-2147483648,4294967295,4294967296,
        9223372036854775807,-9223372036854775807, 123456789012, -98765432109]
ops = ['+','-','*','/','%']
C=[]
r = random.Random(4)
for k in range(60):
    a, b = r.choice(vals), r.choice(vals)
    op = r.choice(ops)
    if op in '/%' and b == 0: b = 3
    bai = f'ENTEGER a = {a}, b = {b}!\nPRENT a {op} b, " ", {a} {op} {b if b>=0 else "("+str(b)+")"}, "\\n"!' if a >= 0 else \
          f'ENTEGER a = {a}, b = {b}!\nPRENT a {op} b, " ", ({a}) {op} ({b}), "\\n"!'
    fop = {'/':'D(a,b)','%':'M(a,b)'}.get(op, f'a {op} b')
    c = f'long long a={a}LL, b={b}LL; printf("%lld %lld\\n", {fop}, {fop});'
    C.append((f'arith{k}_{a}{op}{b}', bai, c_out(c)))
C += [
 ('min_div_neg1', 'ENTEGER a = -9223372036854775807 - 1, b = -1!\nPRENT a / b, " ", a % b!', '-9223372036854775808 0'),
 ('min_lit_div_fold', 'PRENT (-9223372036854775807 - 1) / -1, " ", (-9223372036854775807 - 1) % -1!', '-9223372036854775808 0'),
 ('div0_var', 'ENTEGER a = 5, b = 0!\nPRENT a / b!', None),
 ('div0_lit', 'PRENT 5 / 0!', ('err', '')),
 ('mod0_lit', 'PRENT 5 % 0!', ('err', '')),
 ('div0_in_dead', 'KUNG (0) PRENT 5 / 0!\nPRENT 1!', None),
 ('div0_shortcircuit', 'ENTEGER d = 0!\nKUNG (d != 0 UG 10 / d > 1) PRENT "x"!\nPRENT "ok"!', 'ok'),
 ('neg_mod', 'PRENT -7 % 3, " ", 7 % -3, " ", -7 / 2!', '-1 1 -3'),
 ('unary_chain', 'ENTEGER a = 5!\nPRENT - - - a, " ", + - + a, " ", -(-a)!', '-5 -5 5'),
 ('mul_overflow_fold', 'PRENT 9223372036854775807 * 2!', '-2'),
 ('add_overflow_fold', 'PRENT 9223372036854775807 + 1!', '-9223372036854775808'),
 ('neg_min_fold', 'PRENT -(-9223372036854775807 - 1)!', '-9223372036854775808'),
 ('big_const_mul', 'ENTEGER a = 3!\nPRENT a * 1000000007 * 1000000007!', None),
 ('x_times_0', 'ENTEGER a = 3!\nPRENT a * 0, " ", 0 * a, " ", a * 1, " ", a + 0, " ", a - a!', '0 0 3 3 0'),
 ('x_div_1', 'ENTEGER a = -9!\nPRENT a / 1, " ", a % 1, " ", a / -1!', '-9 0 9'),
 ('x_div_self', 'ENTEGER a = 0!\nPRENT a / a!', None),
 ('x_mod_self_zero', 'ENTEGER a = 0!\nPRENT a % a!', None),
 ('pow2_mul', 'ENTEGER a = -3!\nPRENT a * 8, " ", a * 65536, " ", a * 4294967296!', '-24 -196608 -12884901888'),
 ('pow2_div', 'ENTEGER a = -7!\nPRENT a / 2, " ", a / 4, " ", a % 2, " ", a % 4!', '-3 -1 -1 -3'),
 ('paren_deep', 'PRENT ' + '('*200 + '1' + ')'*200 + '!', '1'),
]
check(C)
