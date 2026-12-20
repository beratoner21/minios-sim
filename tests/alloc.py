from check import run
from pathlib import Path

for case, fit in [('merge', 'first'), ('next', 'next')]:
    out = run(f'mem alloc -m 10 -a {fit} tests/mem/{case}.txt')
    assert out == Path(f'tests/mem/{case}.expected').read_text(), 'FAIL: '+case
    print('PASS: allocation', case)
for fit, addr in [('first', 0), ('best', 35), ('worst', 60), ('next', 65)]:
    out = run(f'mem alloc -a {fit} -m 100 tests/mem/fits.txt')
    assert f'[{addr}-{addr+11} F]' in out.splitlines()[-6], 'FAIL: '+fit
    print('PASS:', fit, 'fit')
run('mem alloc -a buddy -m 64 tests/mem/fits.txt', 1, 'not implemented\n')
