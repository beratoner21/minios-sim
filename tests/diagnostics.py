"""Check failure reports without waiting 30 seconds or requiring a broken TSan."""
import os
import subprocess
from unittest.mock import patch

from check import checked


def expect(label, category, detail, cmd, **kwargs):
    try:
        checked(cmd, **kwargs)
    except SystemExit as exc:
        message = str(exc)
        if message.startswith(f"FAIL [{category}] ") and detail in message:
            print(f"PASS: {label} -> {category}")
            return
        raise SystemExit(f"FAIL: {label}: unexpected diagnostic {message}")
    raise SystemExit(f"FAIL: {label}: failure passed silently")


cmd = ["./minios-tsan", "sync", "race", "-t", "2", "-n", "100"]
with patch("check.execute", side_effect=subprocess.TimeoutExpired(cmd, 30)):
    expect("runner limit", "TIMEOUT", "30s", cmd)

fixtures = [
    ("internal limit", 1, "Command time limit reached", "TIMEOUT", 1),
    ("runtime mapping", 66, "FATAL: ThreadSanitizer: unexpected memory mapping 0x1000-0x2000",
     "TSAN_STARTUP", 0),
    ("race warning", 66, "WARNING: ThreadSanitizer: data race", "TEST_FAILURE", 0),
    ("non-TSan exit 66", 66, "application error", "TEST_FAILURE", 0),
]
for label, status, err, category, expected in fixtures:
    result = subprocess.CompletedProcess(cmd, status, "", err + "\n")
    with patch("check.execute", return_value=result):
        expect(label, category, err, cmd, code=expected)

# Invoke the real binary with a deliberately incorrect expected value.
binary = os.getenv("MINIOS", "./minios")
expect("output mismatch", "TEST_FAILURE", "v = 26", [binary, "variant", "26"],
       stdout="v = 0\n")
