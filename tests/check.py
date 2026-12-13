"""Shared command checks. Run from the repository root."""
import os
import shutil
import subprocess
import sys


def execute(cmd):
    # Older Linux TSan runtimes can collide with randomized mappings.
    # Use a fixed layout for the instrumented test process only.
    if cmd[0] == "./minios-tsan" and shutil.which("setarch"):
        probe = subprocess.run(["setarch", "-R", "/bin/true"],
                               capture_output=True, timeout=5)
        if probe.returncode == 0:
            cmd = ["setarch", "-R", *cmd]
    return subprocess.run(cmd, capture_output=True, text=True, timeout=30)


def run(args, code=0, stderr=None):
    cmd = [os.getenv("MINIOS", "./minios"), *args.split()]
    result = execute(cmd)
    if result.returncode != code or (code == 0 and result.stderr):
        sys.exit(f"FAIL: {args}: exit {result.returncode}\n{result.stderr}\n{result.stdout[-500:]}")
    if stderr is not None and result.stderr != stderr:
        sys.exit(f"FAIL: {args}: unexpected stderr {result.stderr!r}")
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
