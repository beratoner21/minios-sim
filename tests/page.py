from pathlib import Path
from check import run

for case, policy, flags in [('addresses','opt','-p 16'), ('lfu','lfu','--pages')]:
    out = run(f'mem page -a {policy} -f 2 {flags} --trace tests/mem/{case}.txt')
    assert out == Path(f'tests/mem/{case}.expected').read_text(), 'FAIL: '+case
    print('PASS: frame trace', case)
for case, policy, frames, faults in [
        ('pages','fifo',3,15), ('pages','lru',3,12), ('pages','opt',3,9),
        ('pages','lfu',3,13), ('anomaly','fifo',3,9), ('anomaly','fifo',4,10)]:
    out = run(f'mem page -a {policy} -f {frames} --pages tests/mem/{case}.txt')
    n = len(Path(f'tests/mem/{case}.txt').read_text().split())
    expected = f'References: {n}\nPage faults: {faults}\nHit ratio: {(n-faults)/n:.6f}\n'
    assert out == expected, f'FAIL: {case} {policy} {out}'
    print('PASS:',case,policy,frames,'frames',faults,'faults')
run('mem page -a clock -f 3 --pages tests/mem/pages.txt', 1, 'not implemented\n')
run('mem page -a fifo -f 0 --pages tests/mem/pages.txt', 1)
run('mem page -a fifo -f 2 --pages -p 8 tests/mem/pages.txt', 1)
