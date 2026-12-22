from hunt import run
import json, subprocess, tempfile, os
cases = {
 'div_in_loop_line3': 'ENTEGER i = 3, s = 0!\nSAMTANG (i >= 0) {\n    s += 10 / i!\n    i--!\n}\nPRENT s!',
 'div_in_cond': 'ENTEGER z = 0!\nKUNG (5 / z > 1)\n    PRENT "x"!',
 'div_in_print_mid': 'ENTEGER z = 0!\nPRENT "a", 1,\n   2 / z,\n   "b"!',
 'mod_assign': 'ENTEGER a = 5, z = 0!\n\na %= z!',
 'div_after_output': 'ENTEGER z = 0!\nPRENT "before\\n"!\nPRENT 1 / z!',
 'div_in_while_cond': 'ENTEGER i = 2!\nSAMTANG (10 / i) i--!',
 'div_in_decl_init': 'ENTEGER z = 0!\nENTEGER q = 7 / z!',
 'div_rhs_of_and': 'ENTEGER z = 0!\nKUNG (1 UG\n    3 / z) PRENT 1!',
 'div_multiline_expr': 'ENTEGER z = 0, r!\nr = 1 +\n    2 +\n    3 / z!',
 'div_in_nested_if_else': 'ENTEGER z = 0!\nKUNG (z) PRENT 1!\nKUNDILI {\n  KUNG (1)\n     PRENT 9 % z!\n}',
}
BAIC=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baic')
for k, s in cases.items():
    with tempfile.NamedTemporaryFile('w', suffix='.bai', delete=False) as f: f.write(s)
    for o in ('-O1','-O0'):
        j = json.loads(subprocess.run([BAIC,'--json',o,f.name],capture_output=True).stdout)
        r = j['run']
        print(f'{k:24s} {o} line={r.get("runtime_line")} out={r["output"]!r}')
