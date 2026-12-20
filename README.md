# MiniOS-Sim

MiniOS-Sim is a C11 command-line operating systems simulator for CEN 302.
It combines CPU scheduling, thread synchronization, deadlock management
and memory simulation. The integrated kernel (`run`) uses one clock for
admission, Round Robin and resource requests.

**Variant 26** · MLFQ, smokers, Next Fit and LFU. **Capstone** · Option 1,
integrated kernel. **Bonuses** · None. This public repository omits the
student number as directed by the project guide. Use your own number
locally to generate your individual inputs.

## Demo and report

- [Watch the Ubuntu demo (4:30)](https://drive.google.com/file/d/19IbmXgeC8VnxRu7DVDpdaloUW1ROtWmD/view?usp=sharing) — Build from a fresh clone, run the tests and see each module and the integrated kernel in action.
- [Read the project report (PDF, 10 pages)](docs/REPORT.pdf) — Design decisions, scheduling and memory experiments, synchronization results and deadlock recovery.

## Build and test

On Ubuntu 24.04, run the following from the repository root. The simulator
builds with GCC and GNU Make. The test runner uses Python 3's standard library.

```bash
make
make test
make asan
make tsan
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

Assigned picks: v=26, mlfq, smokers, next, lfu.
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

## MLFQ

    ./minios sched -a mlfq tests/mlfq-worked.txt
    ./minios sched -a mlfq --trace tests/mlfq-preempt.txt

The scheduler in `src/sched` shares one event loop across the six policies.
MLFQ uses two and four ticks in the first two queues and FCFS in the last.
A full slice demotes the job. Higher-priority arrivals preempt it without
demotion. On dispatch the job receives a fresh budget. The five-policy
comparison stays separate from the variant.

## D1 — Contiguous memory

    ./minios mem alloc -a next -m 100 tests/mem/fits.txt
    ./minios mem alloc -a first -m 10 tests/mem/merge.txt

An allocation row is `A PID KB`. A free row is `F PID`. Use first, best,
worst or next. Addresses are inclusive in the printed map. A failed
request leaves the map and cursor unchanged. With no free space the
reported external fragmentation ratio is zero.

## D2 — Paging

    ./minios mem page -a opt -f 2 -p 16 --trace tests/mem/addresses.txt
    ./minios mem page -a lfu -f 3 --pages --trace tests/mem/pages.txt

Use FIFO, LRU, OPT or LFU in lowercase. Supply a page size in bytes
or pass page numbers with `--pages`. Frame indices start at zero.
OPT breaks ties by lowest page number. LFU counts the load as one,
forgets evicted counts and breaks ties by earliest load.
With three frames, the course string yields 15, 12, 9 and 13 faults
respectively. On `tests/mem/anomaly.txt`, FIFO goes from 9 to 10 faults
when the frame count grows from three to four.

## Integrated kernel

    ./minios run tests/run/check.txt
    ./minios run tests/run/order.txt

The first three rows declare MEM in KB, RES totals and QUANTUM.
Each job declares PID, arrival, memory size, maximum claims and a sequence
of CPU bursts separated by REQ or REL vectors. The head of NEW must fit.
The kernel completes the current CPU action, retries blocked jobs after
releases, admits jobs, requeues the expired runner and dispatches in that
order. For the course input, completion times are 7, 12 and 13. Blocked
times are 0, 3 and 1. Waiting for admission does not count as blocked time.

## Checks and experiments

`make asan` repeats the tests under AddressSanitizer and UndefinedBehaviorSanitizer.
`make tsan` checks the safe thread modes. The intentional race and naive
deadlock demonstrations are excluded from ThreadSanitizer. CPU-heavy
and I/O-heavy inputs for the report live in `tests/experiments/`.
The unassigned policies and `fs` return status 1 and print `not implemented`.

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
