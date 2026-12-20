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


def checked(cmd, code=0, stderr=None, stdout=None):
    name = " ".join(cmd)
    try:
        result = execute(cmd)
    except subprocess.TimeoutExpired as exc:
        sys.exit(f"FAIL [TIMEOUT] {' '.join(exc.cmd)} exceeded {exc.timeout}s")
    except OSError as exc:
        sys.exit(f"FAIL [LAUNCH_ERROR] {name}: {exc}")

    err = result.stderr
    detail = f"{name}: exit {result.returncode}\n{err.strip()}"
    # The simulator's alarm fires just before the Python timeout. Neither
    # may pass as a negative test that happens to expect exit status 1.
    if "Command time limit reached" in err.splitlines():
        sys.exit(f"FAIL [TIMEOUT] {detail}")
    # A race report can also exit 66. Only classify known initialization errors.
    startup = ("FATAL: ThreadSanitizer: unexpected memory mapping",
               "FATAL: ThreadSanitizer: cannot mmap",
               "FATAL: ThreadSanitizer: incompatible memory layout")
    if err.startswith(startup) and "WARNING: ThreadSanitizer:" not in err:
        sys.exit(f"FAIL [TSAN_STARTUP] {detail}")
    if (result.returncode != code or (code == 0 and err)
            or (stderr is not None and err != stderr)
            or (stdout is not None and result.stdout != stdout)
            or (code == 1 and (result.stdout or len(err.splitlines()) != 1))
            or "ThreadSanitizer:" in err):
        sys.exit(f"FAIL [TEST_FAILURE] {detail}\nExpected exit {code}, "
                 f"stderr={stderr!r}, stdout={repr(stdout)[:500]}\n"
                 f"Actual stdout={result.stdout[-500:]!r}")
    return result.stdout


def run(args, code=0, stderr=None):
    return checked([os.getenv("MINIOS", "./minios"), *args.split()], code, stderr)


def reference(mode, case):
    from pathlib import Path
    name = Path("tests/deadlock") / case
    expected = name.with_suffix(".expected").read_text()
    checked([os.getenv("MINIOS", "./minios"), "deadlock", mode, f"{name}.txt"],
            stdout=expected)
    print("PASS:", case)
