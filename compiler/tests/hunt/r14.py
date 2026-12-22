from hunt import run, ASAN
cases = [
 ('assigned_in_both_branches', 'ENTEGER a, c = 1!\nKUNG (c) a = 1! KUNDILI a = 2!\nPRENT a!'),
 ('assigned_in_one_branch', 'ENTEGER a, c = 1!\nKUNG (c) a = 1!\nPRENT a!'),
 ('assigned_in_loop', 'ENTEGER a, i = 0!\nSAMTANG (i < 1) { a = 5! i++! }\nPRENT a!'),
 ('assigned_by_inc', 'ENTEGER a!\na++!\nPRENT a!'),
 ('assigned_compound', 'ENTEGER a!\na += 1!\nPRENT a!'),
 ('assign_self_ref', 'ENTEGER a!\na = a + 1!\nPRENT a!'),
 ('read_in_loop_before_assign', 'ENTEGER s, i = 0!\nSAMTANG (i < 3) { s = s + i! i++! }\nPRENT s!'),
 ('assigned_in_cond', 'ENTEGER a!\nKUNG ((a = 3)) PRENT a!'),
 ('assigned_in_andor_right', 'ENTEGER a, c = 0!\nKUNG (c UG (a = 3)) PRENT 1!\nPRENT a!'),
 ('set_but_never_read', 'ENTEGER a!\na = 5!'),
 ('only_incremented', 'ENTEGER a = 0!\na++!'),
 ('read_only_in_own_assign', 'ENTEGER a = 0!\na = a + 1!'),
 ('used_in_cond_only', 'ENTEGER a = 0!\nKUNG (a) PRENT 1!'),
 ('shadowed_unused_outer', 'ENTEGER a = 1!\n{ ENTEGER a = 2! PRENT a! }'),
 ('cmp_no_effect', 'ENTEGER a = 1!\na < 2!'),
 ('cmp_in_comma_left', 'ENTEGER a = 1, b!\nb = (a == 1, 5)!\nPRENT b!'),
 ('notnot_stmt', 'ENTEGER a = 1!\nDILI a!'),
 ('neg_stmt', 'ENTEGER a = 1!\n-a!'),
 ('andor_stmt_side', 'ENTEGER a = 1, b = 0!\na UG b++!\nPRENT b!'),
 ('andor_stmt_noside', 'ENTEGER a = 1, b = 0!\na UG b!'),
 ('x_eq_x', 'ENTEGER a = 1!\nKUNG (a == a) PRENT 1!'),
 ('always_true_cond', 'ENTEGER a = 1!\nKUNG (1) PRENT a!'),
 ('while_always_false', 'SAMTANG (0) PRENT 1!'),
 ('unreachable_after_inf', 'SAMTANG (1) { }\nPRENT "never"!'),
 ('div_zero_const_dead', 'KUNG (0) PRENT 1 / 0!'),
 ('overflow_fold', 'PRENT 9223372036854775807 + 1!'),
 ('min_neg', 'PRENT -(-9223372036854775807 - 1)!'),
 ('self_assign', 'ENTEGER a = 1!\na = a!\nPRENT a!'),
]
for name, s in cases:
    c, o, e = run(ASAN, s, '-S')
    print(f'[{name}]', ' | '.join(l.split(': ',1)[1] for l in e.splitlines() if 'p.bai' in l) or '(no diagnostics)')
