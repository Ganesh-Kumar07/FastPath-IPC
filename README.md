# FastPath: Linux Kernel IPC Optimization

FastPath is a Linux kernel optimization project targeting the
pipe-based Inter-Process Communication (IPC) path in
`fs/pipe.c`.

The project investigates whether unnecessary reader wake-up work
can be avoided when no reader is currently waiting, while
preserving the normal wake-up behavior when a waiter exists.

---

## Architecture

The FastPath architecture consists of the user-space pipe workload,
the Linux kernel pipe write path, reader wait-queue detection,
instrumentation counters, DebugFS visibility, and the benchmark and
validation framework.

![FastPath IPC Architecture](docs/fastpath-architecture.png)

The optimization is implemented in:

    linux-6.12.101/fs/pipe.c

The key decision is:

    waitqueue_active(&pipe->rd_wait)

When a reader is waiting, the normal wake-up path is preserved.
When no reader is waiting, unnecessary reader wake-up work is skipped.

## 1. Problem

Linux pipes are a fundamental IPC mechanism.

In the baseline pipe write path, the kernel performs a reader
wake-up when the pipe becomes readable or when poll-based usage
requires notification.

For workloads where no reader is currently waiting, this wake-up
operation may represent unnecessary work.

FastPath introduces a wait-queue check before performing the
reader wake-up.

---

## 2. FastPath Design

The optimized path checks:

    waitqueue_active(&pipe->rd_wait)

The behavior is:

    pipe write
        |
        v
    reader wait queue
        |
        +----------------------+
        |                      |
    waiter exists          no waiter
        |                      |
        v                      v
    wake reader           skip wake-up

When a reader is waiting, the normal wake-up operation is
preserved.

When no reader is waiting, the reader wake-up operation is
avoided.

This targets unnecessary wake-up overhead in pipe IPC workloads.

---

## 3. Kernel Subsystem

Target file:

    fs/pipe.c

Kernel version:

    Linux 6.12.101

Baseline kernel:

    6.12.101-fastpath-baseline

Optimized kernel:

    6.12.101-fastpath

---

## 4. Implementation

The FastPath implementation:

- checks the reader wait queue before reader wake-up
- preserves the wake-up path when a waiter exists
- records wait-queue activity using atomic counters
- exposes instrumentation through debugfs

Instrumentation endpoint:

    /sys/kernel/debug/fastpath_pipe_stats

Tracked counters:

    rd_wait_active
    rd_wait_inactive
    wr_wait_active
    wr_wait_inactive

The complete kernel change is preserved in:

    benchmark/results/fastpath_kernel.patch

Implementation details are documented in:

    benchmark/results/IMPLEMENTATION.md

---

## 5. Benchmark Workload

The primary benchmark uses Linux `pipe()` IPC.

Configuration:

    Total data       : 256 MiB
    Chunk size       : 4096 bytes
    Pipe capacity   : 65536 bytes
    CPU affinity    : CPU 2
    Runs             : 20

Every benchmark run verifies payload correctness.

---

## 6. Controlled Baseline Comparison

The canonical controlled comparison recorded for the project is:

| Metric | Baseline | FastPath |
|---|---:|---:|
| Mean throughput | 557.29 MiB/s | 563.94 MiB/s |
| Minimum | 511.58 MiB/s | 535.00 MiB/s |
| Maximum | 585.06 MiB/s | 589.35 MiB/s |
| Stddev | 17.98 MiB/s | 17.33 MiB/s |

Result:

    Absolute improvement : +6.65 MiB/s
    Relative improvement : +1.19%

Both configurations reported:

    Correctness : PASS

The controlled result is intentionally reported separately from
later reproducibility runs.

---

## 7. Reproducibility Run

A later 20-run FastPath-only reproducibility run was performed
using the same workload configuration.

Result:

    Mean       : 583.94 MiB/s
    Minimum    : 571.47 MiB/s
    Maximum    : 611.50 MiB/s
    Stddev     : 8.64 MiB/s
    Correctness: 20/20 PASS

Because the baseline was not rerun in the same session, this
measurement is treated as a reproducibility result rather than a
new baseline-vs-FastPath comparison.

Raw results are stored in:

    benchmark/results/reproducible_fastpath_benchmark.txt

The benchmark can be reproduced with:

    ./benchmark/run_fastpath_benchmark.sh

---

## 8. Correctness Validation

FastPath was additionally tested using:

### Pipe regression

    Rounds     : 10000
    Chunk size : 4096 bytes
    Result     : PASS

### Poll validation

    Result     : PASS

The validation suite can be executed with:

    ./benchmark/run_validation.sh

Validation results are stored in:

    benchmark/results/pipe_regression_result.txt
    benchmark/results/pipe_poll_result.txt

---

## 9. Instrumentation

The optimized kernel exposes wait-queue activity through:

    /sys/kernel/debug/fastpath_pipe_stats

Example counters recorded during testing include reader wait
activity and inactive-reader cases.

This instrumentation provides visibility into how often the
FastPath decision encounters an active or inactive reader
wait queue.

---

## 10. Repository Structure

    FastPath-IPC/
    |
    +-- linux-6.12.101/
    |   +-- fs/pipe.c
    |
    +-- benchmark/
    |   +-- pipe_baseline.c
    |   +-- pipe_benchmark.c
    |   +-- pipe_benchmark_capacity.c
    |   +-- pipe_regression.c
    |   +-- pipe_poll_test.c
    |   +-- run_fastpath_benchmark.sh
    |   +-- run_validation.sh
    |   |
    |   +-- results/
    |       +-- final_results.txt
    |       +-- IMPLEMENTATION.md
    |       +-- RESULTS_SUMMARY.txt
    |       +-- fastpath_kernel.patch
    |       +-- reproducible_fastpath_benchmark.txt
    |       +-- pipe_regression_result.txt
    |       +-- pipe_poll_result.txt
    |
    +-- BASELINE.md
    +-- baseline_before_fastpath.patch
    +-- README.md

---

## 11. Reproducibility

The benchmark and validation procedures are stored as executable
scripts rather than relying only on manually entered commands.

Benchmark:

    ./benchmark/run_fastpath_benchmark.sh

Validation:

    ./benchmark/run_validation.sh

The project also preserves the kernel patch and benchmark data
used to produce the reported results.

---

## 12. Validation Status

Current validation status:

    Kernel build/run       : PASS
    Pipe correctness       : PASS
    Poll behavior          : PASS
    Payload verification   : PASS
    Benchmark execution    : PASS
    Reproducibility run    : PASS

---

## 13. Conclusion

FastPath demonstrates a kernel-level optimization of the Linux
pipe IPC reader wake-up path.

The implementation avoids the reader wake-up operation when the
reader wait queue is inactive while preserving the normal wake-up
path when a waiter exists.

The controlled project benchmark recorded a:

    +1.19% throughput improvement

The project also includes:

- kernel instrumentation
- reproducible benchmark scripts
- pipe regression testing
- poll validation
- canonical kernel patch
- recorded benchmark results
- implementation documentation

The measured improvement is modest, so the project does not claim
a universal performance benefit. The optimization is intended to
reduce unnecessary wake-up work in workloads where the reader
wait queue is frequently inactive.
