# Test diagnostics for issue #4

Run `python3 tests/diagnostics.py` from the repository root after building.
The same checks run during `make test`. A passing check means the runner
rejected the sample and emitted the expected label and evidence.

| Input to the runner | Expected label | Evidence retained |
| --- | --- | --- |
| Python timeout | TIMEOUT | Command and 30 s limit |
| Simulator alarm, even when exit 1 is expected | TIMEOUT | Command time limit reached |
| TSan cannot map its own memory, exit 66 | TSAN_STARTUP | Fatal mapping message |
| TSan detects a data race, exit 66 | TEST_FAILURE | Race warning |
| Unrelated error, exit 66 | TEST_FAILURE | Application error |
| Actual variant 26 compared with an intentionally wrong expectation | TEST_FAILURE | Actual and expected output |

The first five cases inject controlled subprocess results or exceptions.
The last runs the built simulator. A startup failure leaves race safety
unverified. All three failure categories stop the affected check with a
nonzero exit. The diagnostic checks do not replace a clean sanitizer run.
