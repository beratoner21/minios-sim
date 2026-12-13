from pathlib import Path
import sys
from check import run

if "--safe" not in sys.argv:
    example = "variant 220201047"
    assert run(example) == "v = 27 -> hrrn, rw, buddy, lfu\n"
    assert run("variant 26") == "v = 26 -> mlfq, smokers, next, lfu\n"
    assert run(example+" --workload") == Path("tests/variant-workload.expected").read_text()
    assert run(example+" --refs") == "4 6 7 2 2 1 4 4 5 6 4 2 2 5 2 3 6 0 0 3 5 1 0 2 7 6 3 3 1 3\n"
    run("variant 12x", 1)
    print("PASS: variant picks, workload and refs")

lines = run("sync smokers -n 25 --seed 7").splitlines()
assert len(lines) == 52 and lines[-2:] == ["Cigarettes: 25", "VERIFIED"]
for i in range(25):
    prefix = f"Round {i+1}: "
    a, b = lines[2*i].removeprefix(prefix+"agent put ").split(" and ")
    smoker = lines[2*i+1].removeprefix(prefix+"smoker ").removesuffix(" smoked")
    assert {a, b, smoker} == {"tobacco", "paper", "matches"}
print("PASS: B4 correct smoker in every round")
