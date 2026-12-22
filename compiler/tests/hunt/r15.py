from hunt import check, run, ASAN
body = 'a = a + 1! ' * 9000   # ~3 instr each -> ~27k+ instructions
body2 = 'a = a * 3 + b! ' * 12000
C = [
 ('if_huge_body', 'ENTEGER a = 0, c = 0!\nKUNG (c) { ' + body + ' }\nPRENT a!', '0'),
 ('if_huge_body2', 'ENTEGER a = 0, b = 1, c = 0!\nKUNG (c) { ' + body2 + ' }\nPRENT a!', '0'),
 ('while_huge_body', 'ENTEGER a = 0, b = 1, i = 0!\nSAMTANG (i < 2) { ' + body2 + ' i++! }\nPRENT i!', '2'),
 ('else_huge', 'ENTEGER a = 0, b = 1, c = 1!\nKUNG (c) PRENT "t"! KUNDILI { ' + body2 + ' }', 't'),
]
check(C)
c, o, e = run(ASAN, 'ENTEGER a = 0, b = 1, c = 0!\nKUNG (c) { ' + body2 + ' }\nPRENT a!', '-S')
print(c, e[-400:])
