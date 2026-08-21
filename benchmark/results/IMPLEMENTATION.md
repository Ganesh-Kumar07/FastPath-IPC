# FastPath Linux Kernel IPC Optimization

## Target subsystem

Linux kernel pipe IPC (`fs/pipe.c`)

## Baseline behavior

The baseline Linux 6.12.101 pipe write path performs a reader
wake-up when the pipe transitions to a readable state or when
poll-based usage requires notification.

The wake-up operation is performed even when there is no reader
currently waiting.

## FastPath optimization

FastPath checks the reader wait queue before performing the
reader wake-up:

    waitqueue_active(&pipe->rd_wait)

If a reader is waiting, the normal wake-up path is preserved.

If no reader is waiting, the wake-up operation is skipped.

This targets unnecessary IPC wake-up work in workloads where
data is transferred without a sleeping reader.

## Instrumentation

FastPath records:

- reader waiters active
- reader waiters inactive
- writer waiters active
- writer waiters inactive

Statistics are exposed through:

    /sys/kernel/debug/fastpath_pipe_stats

## Correctness preservation

The implementation was validated with:

- 20-run IPC throughput benchmarks
- 10,000-round pipe regression test
- poll() behavior test
- payload correctness verification

All reported correctness tests passed.

## Measured result

Baseline:

557.29 MiB/s

FastPath:

563.94 MiB/s

Improvement:

+6.65 MiB/s
+1.19%

Workload:

- pipe()
- 256 MiB total data
- 4096-byte chunks
- 64 KiB pipe capacity
- CPU core 2
- 20 runs

## Kernel versions

Baseline:

6.12.101-fastpath-baseline

Optimized:

6.12.101-fastpath
