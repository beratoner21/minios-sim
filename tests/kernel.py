from pathlib import Path
from check import run

for name in ('check','head','order'):
    out = run(f'run tests/run/{name}.txt')
    assert out == Path(f'tests/run/{name}.expected').read_text(), f'FAIL: {name}\n{out}'
    print('PASS: kernel', name)
run('run tests/run/invalid.txt', 1, 'Invalid kernel scenario\n')
run('fs', 1, 'not implemented\n')
print('PASS: maximum claim and unselected capstone')
