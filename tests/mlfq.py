from check import run
from pathlib import Path

for case in ['worked', 'preempt', 'io']:
    name = 'tests/mlfq-' + case
    result = run(f'sched -a mlfq {name}.txt').splitlines()[0]
    assert result == Path(name+'.expected').read_text().strip(), f'FAIL: {case} {result}'
    print('PASS: MLFQ', case)
for policy in ('hrrn', 'lottery'):
    run(f'sched -a {policy} tests/mlfq-worked.txt', 1, 'not implemented\n')
print('PASS: unassigned policies')
