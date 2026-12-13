import re
import sys
import time
from check import run

cmd = "sync philo -n 5 -m 3 --seed 7 --strategy "
for mode in ("ordered", "waiter"):
    out = run(cmd + mode)
    rows = re.findall(r"P(\d+) meals=3 longest_wait=(\d+\.\d+)", out)
    assert [int(i) for i, _ in rows] == list(range(5)), out
    assert out.endswith(f"Longest wait: {max(float(w) for _, w in rows):.6f} seconds\n")
    print("PASS: B3", mode)
if "--safe" not in sys.argv:
    start = time.monotonic()
    out = run(cmd + "naive", 2)
    assert time.monotonic()-start >= 2 and "DEADLOCK suspected" in out
    for i in range(5):
        assert f"P{i} holds F{i} waits for F{(i+1)%5}" in out, out
    print("PASS: B3 watchdog and fork ownership")
