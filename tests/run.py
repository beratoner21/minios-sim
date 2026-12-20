"""Run the M1 reference cases from the repository root."""
import csv
import os
from pathlib import Path
import subprocess
import sys

from check import run

cases = [
    ("FCFS I/O", "-a fcfs", "io", "io"),
    ("Accept workload ending in CPU after I/O", "-a fcfs --csv", "valid-last-cpu", "valid-last-cpu.csv"),
    ("FCFS CSV", "-a fcfs --csv", "io", "io.csv"),
    ("FCFS transitions", "-a fcfs --trace", "io", "io.trace"),
    ("SJF selection", "-a sjf", "sjf", "sjf"),
    ("SRTF preemption", "-a srtf", "srtf", "srtf"),
    ("Priority preemption", "-a prio", "prio", "prio"),
    ("Priority aging", "-a prio --aging 2", "aging", "aging"),
    ("RR quantum boundary", "-a rr -q 2", "rr", "rr"),
    ("RR worked example", "-a rr -q 2", "rr-worked", "rr-worked"),
    ("Context-switch cost", "-a fcfs -c 1", "switch", "switch"),
    ("Five-policy comparison", "--compare -q 2", "rr-worked", "compare"),
]


def check_case(label, command, code, stdout, stderr):
    try:
        result = subprocess.run(command, capture_output=True, text=True, timeout=30)
        passed = (result.returncode, result.stdout, result.stderr) == (code, stdout, stderr)
        if not passed:
            print(f"Expected: exit={code}, stdout={stdout!r}, stderr={stderr!r}")
            print(f"Actual: exit={result.returncode}, stdout={result.stdout!r}, stderr={result.stderr!r}")
    except (OSError, subprocess.TimeoutExpired) as error:
        print(error)
        passed = False
    print(f"{'PASS' if passed else 'FAIL'}: {label}")
    return passed


results = []
for label, options, workload, reference in cases:
    command = [os.getenv("MINIOS", "./minios"), "sched", *options.split(), f"tests/sched-{workload}.txt"]
    expected = Path(f"tests/sched-{reference}.expected").read_text(encoding="utf-8")
    results.append(check_case(label, command, code=0, stdout=expected, stderr=""))

results.append(check_case(
    "Reject workload ending in I/O",
    [os.getenv("MINIOS", "./minios"), "sched", "-a", "fcfs", "tests/sched-invalid-last-io.txt"],
    code=1, stdout="", stderr="Invalid process row\n",
))

def expect(label, actual, expected):
    passed = actual == expected
    results.append(passed)
    print(f"{'PASS' if passed else 'FAIL'}: {label}")
    if not passed:
        print(f"Expected {expected!r}, got {actual!r}")


# P1 enters I/O first but becomes ready while P2 is finishing its last CPU burst.
workload = "tests/sched-staggered-io.txt"
trace = run(f"sched -a fcfs --trace {workload}").splitlines()
expect("FCFS staggered I/O wakeups",
       [line for line in trace if line.endswith("WAITING -> READY")],
       ["t=5 P2 WAITING -> READY", "t=7 P1 WAITING -> READY"])
expect("FCFS CPU dispatch order before and after I/O",
       [line for line in trace if line.endswith("READY -> RUNNING")],
       ["t=0 P1 READY -> RUNNING", "t=2 P2 READY -> RUNNING",
        "t=5 P2 READY -> RUNNING", "t=8 P1 READY -> RUNNING"])

rows = list(csv.DictReader(run(f"sched -a fcfs --csv {workload}").splitlines()))
for pid, expected in [("P1", "10"), ("P2", "8")]:
    times = [row["completion"] for row in rows if row["pid"] == pid]
    expect(f"FCFS {pid} completion after I/O", times, [expected])

print(f"{sum(results)}/{len(results)} passed")
sys.exit(0 if all(results) else 1)
