from hunt import run, ASAN
import time
tests = {
 'elseif_3000': 'ENTEGER s = 2999!\n' + ' KUNDILI '.join(f'KUNG (s == {i}) PRENT {i}!' for i in range(3000)),
 'nest_if_1400': 'ENTEGER a = 1!\n' + 'KUNG (a) '*1400 + 'PRENT "d"!',
 'nest_if_1600': 'ENTEGER a = 1!\n' + 'KUNG (a) '*1600 + 'PRENT "d"!',
 'nest_block_1400': '{'*1400 + 'PRENT 1!' + '}'*1400,
 'nest_block_5000': '{'*5000 + 'PRENT 1!' + '}'*5000,
 'paren_5000': 'PRENT ' + '('*5000 + '1' + ')'*5000 + '!',
 'neg_5000': 'PRENT ' + '- '*5000 + '1!',
 'dili_5000': 'PRENT ' + 'DILI '*5001 + '0!',
 'sum_20000': 'ENTEGER a = 1!\nPRENT ' + ' + '.join(['a']*20000) + '!',
 'right_assoc_assign_3000': 'ENTEGER ' + ', '.join(f'v{i}' for i in range(3000)) + '!\n' + ' = '.join(f'v{i}' for i in range(3000)) + ' = 1!\nPRENT v0!',
 'or_chain_5000': 'ENTEGER a = 0!\nKUNG (' + ' OR '.join(['a']*5000) + ') PRENT "t"! KUNDILI PRENT "f"!',
 'ug_chain_5000': 'ENTEGER a = 1!\nKUNG (' + ' UG '.join(['a']*5000) + ') PRENT "t"!',
 'comma_5000': 'ENTEGER a = 0!\na = (' + ', '.join(['a + 1']*5000) + ')!\nPRENT a!',
 'nested_while_200': 'ENTEGER i = 0!\n' + 'SAMTANG (i < 1) { '*200 + 'i++!' + ' }'*200 + '\nPRENT i!',
}
for k, s in tests.items():
    t = time.time(); c, o, e = run(ASAN, s, timeout=600)
    msg = [l.split(': ',1)[-1] for l in e.splitlines() if ('error' in l or 'Sanitizer' in l or 'SUMMARY' in l) and 'no code' not in l]
    print(f'{k:24s} code={c} {time.time()-t:5.1f}s out={o[:20]!r} {msg[:2]}')
