import re
from check import run

for p, c, size, n in [(2, 2, 1, 31), (3, 2, 5, 53), (2, 3, 4, 1)]:
    out = run(f"sync pc -p {p} -c {c} -b {size} -n {n} --seed 7")
    puts, takes = [], []
    for op, item, count, capacity in re.findall(r"(put|took) item (\d+) \(count=(\d+)/(\d+)\)", out):
        (puts if op == "put" else takes).append(int(item))
        assert 0 <= int(count) == len(puts)-len(takes) <= int(capacity) == size
    assert puts == takes == list(range(1, n+1)), out
    assert out.endswith(f"consumed={n} checksum={n*(n+1)//2} count=0 bounds=OK exactly_once=yes\nVERIFIED\n")
    print(f"PASS: B2 FIFO, capacity {size}, {n} items")
run("sync pc -p 2 -c 2 -b 0 -n 7", 1)
