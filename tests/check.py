"""Shared command checks. Run from the repository root."""
import os
import subprocess
import sys

def run(args, code=0):
    cmd = [os.getenv("MINIOS", "./minios"), *args.split()]
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
    if result.returncode != code or (code == 0 and result.stderr):
        sys.exit(f"FAIL: {args}: exit {result.returncode}\n{result.stderr}\n{result.stdout[-500:]}")
    if code == 1:
        assert not result.stdout and len(result.stderr.splitlines()) == 1, result
    return result.stdout

def reference(mode, case):
    from pathlib import Path
    name = Path("tests/deadlock") / case
    expected = name.with_suffix(".expected").read_text()
    actual = run(f"deadlock {mode} {name}.txt")
    assert actual == expected, f"FAIL: {case}\n{actual}"
    print("PASS:", case)
