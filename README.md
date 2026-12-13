# MiniOS-Sim

MiniOS-Sim is a C11 command-line operating systems simulator for CEN 302.
Milestone 1 implements CPU scheduling with a simulated clock, independent I/O
waits, and five scheduling policies.

## Build and test

On Ubuntu 24.04, run the following from the repository root. The simulator
builds with GCC and GNU Make. The test runner uses Python 3's standard library.

```bash
make
make test
```

The suite compares the simulator's output against the reference files in
`tests/`. It prints PASS or FAIL for each case and exits with an error if a case fails.

## Run a workload

Each non-comment row contains a PID, arrival time, priority, and an alternating
list of CPU and I/O durations. The first and last durations are CPU bursts.
Lines beginning with `#` are comments. Smaller priority values rank higher.

```bash
./minios sched -a fcfs tests/sched-io.txt
./minios sched -a sjf tests/sched-sjf.txt
./minios sched -a srtf tests/sched-srtf.txt
./minios sched -a prio --aging 2 tests/sched-aging.txt
./minios sched -a rr -q 2 tests/sched-rr-worked.txt
```

The default output includes the Gantt chart, a per-process timing table, and
summary statistics. Round Robin defaults to a four-tick quantum.

## Inspect and compare

```bash
./minios sched -a fcfs --trace tests/sched-io.txt
./minios sched -a fcfs --csv tests/sched-io.txt
./minios sched -a fcfs -c 1 tests/sched-switch.txt
./minios sched --compare -q 2 tests/sched-rr-worked.txt
```

Trace output records process state transitions. CSV output contains a header
and PID-sorted rows. A switch cost of one adds one idle tick on a direct
change between processes. Comparison mode runs all five policies on the same
workload and prints their aggregate metrics side by side.

## B1 — Shared counter

    ./minios sync race -t 4 -n 100000
    ./minios sync race -t 4 -n 100000 --unsafe

The main thread is one of the workers. With a mutex each read, increment and
store forms a critical section. Without it two workers can read the same
value and overwrite each other's increments. This intentionally races and
has undefined behavior in C. A matching total does not prove safety.
Run `python3 tests/b1.py --record` for five measurements per mode. The
Ubuntu runs are in `docs/race.csv`. Only safe modes run under `make tsan`.

## B2 — Producer and consumer

    ./minios sync pc -p 2 -c 2 -b 1 -n 31 --seed 7

Two counting semaphores track empty slots and available items. A mutex
protects ring indices, counts and the operation log. The program checks
each ID with a bitmap as well as checking the total count and checksum.

## B3 — Dining philosophers

    ./minios sync philo -n 5 -m 3 --strategy naive --seed 7
    ./minios sync philo -n 5 -m 3 --strategy ordered --seed 7
    ./minios sync philo -n 5 -m 3 --strategy waiter --seed 7

The naive demonstration synchronizes the first left-fork pickups to
reproduce circular wait. The watchdog reports held and awaited forks and
returns 2 after two seconds without progress. Ordered acquisition prevents
a cycle. The waiter leaves one seat free. Neither guarantees FIFO fairness.
Compare the individual longest waits, which can vary between runs.

## B4 — Variant and smokers

Assigned picks: v=26, mlfq, smokers, next, lfu. Only smokers is due in M2.
The commands below use the **course example** for the generator.

    ./minios variant 220201047
    ./minios variant 220201047 --workload
    ./minios variant 220201047 --refs
    ./minios sync smokers -n 12 --seed 7

The agent selects two distinct ingredients and signals the one worker
holding the missing ingredient. It waits for acknowledgement before
starting the next round. Workers never compete for partial pairs.
The other synchronization variants return status 1 (not implemented).

## C1 — Banker

    ./minios deadlock bank tests/deadlock/bank.txt

Use a line with process and resource counts, then Total, the Max rows,
and the Allocation rows in process order. Optional REQ T0 ... rows follow.
Blank lines and # comments are ignored. T0 is the first process. The safety
pass restarts from T0 after each choice. A grant is committed only if the
tentative state admits a complete sequence. The check case includes the
three course requests, a request above need, and a grant after denial.

## C2 — Detection and recovery

    ./minios deadlock detect tests/deadlock/recover.txt
    ./minios deadlock detect tests/deadlock/clear.txt

Start with process and resource counts, then Available, Allocation and
Request in process order. Detection uses a temporary work vector. Only a
victim's release changes the actual available resources. The victim owns
the fewest units, with ties broken by highest process ID.

Run `make test` for scheduler, synchronization, variant and resource tests.
Run `make tsan` separately for the safe threaded examples on Ubuntu 24.04.

## Command time limit

On Ubuntu, a process-wide alarm stops long runs after 29 seconds, leaving
one second of margin. It adds no worker thread. To check this separately
from the short test suite, run the following from the project root.

    ./minios sync smokers -n 400000 --seed 7 > /dev/null
    echo $?

Expect a single error line, `Command time limit reached`, and exit status 1.
The naive philosophers example still uses its own two-second watchdog.

## ThreadSanitizer on Ubuntu

The test runner uses `setarch -R` when supported to give only the
instrumented test process a fixed address layout. System settings and the
normal executable are unchanged. Each case runs once. A crash, sanitizer
report or unexpected exit code fails the check.
