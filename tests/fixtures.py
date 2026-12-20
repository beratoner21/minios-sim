from pathlib import Path
from check import run

for case in ('race', 'smokers'):
    path = Path('tests/sync') / case
    out = run(path.with_suffix('.txt').read_text().strip())
    if case == 'race':
        out = out.split('Elapsed:')[0]
    assert out == path.with_suffix('.expected').read_text(), 'FAIL: '+case
    print('PASS: sync fixture', case)
