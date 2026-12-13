"""Shared command checks. Run from the repository root."""
import os
import re
import subprocess
import sys
import time


def execute(cmd):
    # Some Linux layouts prevent TSan from initializing before main.
    # Retry only this exact startup failure, within the same 30 s budget.
    deadline = time.monotonic() + 30
    for attempt in range(64):
        result = subprocess.run(cmd, capture_output=True, text=True,
                                timeout=deadline - time.monotonic())
        if (cmd[0] != "./minios-tsan" or result.returncode != 66 or result.stdout
                or not re.fullmatch(r"FATAL: ThreadSanitizer: unexpected memory mapping "
                                    r"0x[0-9a-f]+-0x[0-9a-f]+\n?", result.stderr)):
            break
    if attempt:
        print(f"TSan: {attempt} mapping retries for {' '.join(cmd)}", file=sys.stderr)
    return result


def run(args, code=0):
    cmd = [os.getenv("MINIOS", "./minios"), *args.split()]
    result = execute(cmd)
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
