# FastPath-IPC Baseline

## Environment

Kernel:
6.12.101

Architecture:
x86_64

CPUs:
4

Kernel configuration:
CONFIG_SMP=y
CONFIG_PREEMPT_VOLUNTARY=y
CONFIG_PREEMPT_DYNAMIC=y
CONFIG_HZ=250
CONFIG_PREEMPT_RCU=y

## Source State

Kernel pipe implementation:
linux-6.12.101/fs/pipe.c

pipe.c SHA-256:
a9c48d85993a1a5bc1c293f0dd8ea94e1f7cabe029d17e04a06faa60ade4ccf7

Git commit:
11bd228 Initial FastPath IPC benchmark

Kernel pipe source was unmodified during baseline measurements.

## Benchmark

Program:
benchmark/pipe_benchmark

Compiler:
gcc -O2 -Wall -Wextra

Workload:
1 GiB = 1073741824 bytes

Chunk size:
32768 bytes

CPU affinity:
CPU 0

Correctness:
PASS

## Baseline Throughput

Five pinned runs:

Run 1:
1429.03 MiB/s

Run 2:
1360.82 MiB/s

Run 3:
1434.23 MiB/s

Run 4:
1432.67 MiB/s

Run 5:
1412.43 MiB/s

Approximate mean:
1413.84 MiB/s

## Perf Counters

Five pinned runs:

Context switches:
63539
64196
63693
63997
63919

CPU migrations:
1
1
1
0
1

Page faults:
205
200
201
200
204

Approximate context-switch range:
63.5k - 64.2k

Approximate CPU migration range:
0 - 1

Approximate page-fault range:
200 - 205

## Correctness

All recorded benchmark runs:
PASS

Reader checksum:
136902082560

## Chunk-size Exploration

100 MiB workload:

512 B:
~557-583 MiB/s

1024 B:
~688-793 MiB/s

2048 B:
~897-1051 MiB/s

4096 B:
~1057-1365 MiB/s

8192 B:
~1230-1360 MiB/s

16384 B:
~1223-1448 MiB/s

32768 B:
~1245-1414 MiB/s

The 16 KiB and 32 KiB regions produced the strongest observed throughput.

## Important Profiling Note

perf record -g was also tested.

That run produced:
785.30 MiB/s

Because profiling itself changes execution overhead, this result is NOT treated as a throughput baseline.

## Baseline Conclusion

The current unmodified Linux pipe implementation provides approximately
1414 MiB/s mean throughput for the pinned 1 GiB, 32 KiB workload.

This measurement is the control group for subsequent FastPath kernel changes.
