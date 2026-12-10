"""Run the M1 reference cases from the repository root."""
from pathlib import Path
import subprocess
import sys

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
    command = ["./minios", "sched", *options.split(), f"tests/sched-{workload}.txt"]
    expected = Path(f"tests/sched-{reference}.expected").read_text(encoding="utf-8")
    results.append(check_case(label, command, code=0, stdout=expected, stderr=""))

results.append(check_case(
    "Reject workload ending in I/O",
    ["./minios", "sched", "-a", "fcfs", "tests/sched-invalid-last-io.txt"],
    code=1, stdout="", stderr="Invalid process row\n",
))

print(f"{sum(results)}/{len(results)} passed")
sys.exit(0 if all(results) else 1)
