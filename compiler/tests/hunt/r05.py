from hunt import check
from cgen import c_out
def both(name, decl, stmts, prints):
    bai = f'ENTEGER {decl}!\n' + '\n'.join(s + '!' for s in stmts) + '\nPRENT ' + ', " ", '.join(prints) + '!'
    c = f'long long {decl};\n' + '\n'.join(s.replace(' UG ', ' && ').replace(' OR ', ' || ') + ';' for s in stmts) + \
        '\nprintf("' + ' '.join(['%lld']*len(prints)) + '", ' + ', '.join(prints) + ');'
    return (name, bai, c_out(c))
C = [
 both('compound_all', 'a = 10, b = 3', ['a += b', 'a -= 1', 'a *= b', 'a /= 2', 'a %= 7'], ['a', 'b']),
 both('compound_chain', 'a = 1, b = 2, c = 3', ['a += b += c', 'c *= a -= b'], ['a', 'b', 'c']),
 both('assign_value', 'a = 1, b = 0', ['b = (a = 5) + 1'], ['a', 'b']),
 both('inc_value', 'a = 5, b = 0, c = 0', ['b = a++', 'c = ++a'], ['a', 'b', 'c']),
 both('dec_value', 'a = 5, b = 0, c = 0', ['b = a--', 'c = --a'], ['a', 'b', 'c']),
 both('inc_in_cond', 'a = 0, n = 0', ['while (a++ < 5) n += a'.replace('while', 'SAMTANG')] if False else ['n = a++ + 10'], ['a', 'n']),
 both('comma_seq', 'a = 1, b = 2', ['a = 5, b = a + 1', 'a++, b++'], ['a', 'b']),
 both('comma_value', 'a = 1, b = 2', ['a = (b++, b * 10)'], ['a', 'b']),
 both('div_assign_neg', 'a = -17, b = 5', ['a /= b', 'b %= -3'], ['a', 'b']),
 both('mul_assign_big', 'a = 4611686018427387904', ['a *= 2', 'a *= 2'], ['a']),
 both('self_ops', 'a = 7', ['a -= a', 'a += 3', 'a *= a', 'a /= a'], ['a']),
 both('andor_side', 'a = 0, b = 0', ['(a++ > 0) UG (b++ > 0)', '(a++ > 0) OR (b++ > 0)', '(a++ > 0) OR (b++ > 0)'], ['a', 'b']),
 both('andor_value', 'a = 3, b = 0, r = 0, s = 0', ['r = a UG b', 's = a OR b'], ['r', 's']),
 ('inc_literal', 'PRENT 5++!', ('err', '')),
 ('inc_expr', 'ENTEGER a!\n(a + 1)++!', ('err', '')),
 ('inc_inc', 'ENTEGER a!\na++ ++!', ('err', '')),
 ('preinc_preinc', 'ENTEGER a = 1!\n++ ++a!', None),
 ('assign_to_lit', '5 = 3!', ('err', '')),
 ('assign_to_expr', 'ENTEGER a, b!\na + b = 3!', ('err', '')),
 ('assign_paren_lhs', 'ENTEGER a!\n(a) = 3!\nPRENT a!', None),
 ('compound_lit', 'ENTEGER a!\n3 += a!', ('err', '')),
 ('assign_in_cond', 'ENTEGER a = 0!\nKUNG (a = 5) PRENT a!', None),
 ('eq_vs_assign_warn', 'ENTEGER a = 0!\nKUNG (a = 0) PRENT 1!\nPRENT a!', None),
 ('div_assign_zero', 'ENTEGER a = 5!\na /= 0!\nPRENT a!', None),
 ('mod_assign_zero_var', 'ENTEGER a = 5, z = 0!\na %= z!\nPRENT a!', None),
 ('expr_stmt_noeffect', 'ENTEGER a = 1!\na + 1!\nPRENT a!', ('warn', 'effect')),
 ('expr_stmt_lit', '5!', ('warn', '')),
 ('expr_stmt_cmp', 'ENTEGER a = 1!\na == 2!\nPRENT a!', ('warn', '')),
 ('empty_stmt', '!\n!\nPRENT 1!', None),
 ('incr_unused_result', 'ENTEGER a = 1!\na++!\n++a!\nPRENT a!', '3'),
]
check(C, verbose=True)
