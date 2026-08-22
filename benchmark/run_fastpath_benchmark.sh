#!/bin/bash
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$PROJECT_ROOT"

RESULT_DIR="benchmark/results"
mkdir -p "$RESULT_DIR"

TOTAL_DATA=268435456
CHUNK_SIZE=4096
PIPE_CAPACITY=65536
CPU=2
RUNS=20

RESULT_FILE="$RESULT_DIR/reproducible_fastpath_benchmark.txt"

echo "FastPath IPC Reproducible Benchmark"
echo "==================================="
echo
echo "Kernel : $(uname -r)"
echo "CPU    : $CPU"
echo "Data   : 256 MiB"
echo "Chunk  : 4096 bytes"
echo "Pipe   : 65536 bytes"
echo "Runs   : $RUNS"
echo

rm -f /tmp/fastpath_repro_values.txt

for i in $(seq 1 "$RUNS"); do
    echo "--- Run $i/$RUNS ---"

    taskset -c "$CPU" \
        ./benchmark/pipe_benchmark_capacity \
        "$CHUNK_SIZE" "$TOTAL_DATA" "$PIPE_CAPACITY" \
        2>&1 | tee /tmp/fastpath_repro_run.txt

    awk '/Throughput/ {
        gsub(":", "", $2)
        print $3
    }' /tmp/fastpath_repro_run.txt \
        >> /tmp/fastpath_repro_values.txt
done

awk '
{
    x=$1
    sum+=x
    sumsq+=x*x

    if (NR==1 || x<min) min=x
    if (NR==1 || x>max) max=x
}
END {
    mean=sum/NR
    variance=(sumsq/NR)-(mean*mean)

    printf "\n===== SUMMARY =====\n"
    printf "Runs   : %d\n", NR
    printf "Mean   : %.2f MiB/s\n", mean
    printf "Min    : %.2f MiB/s\n", min
    printf "Max    : %.2f MiB/s\n", max
    printf "Stddev : %.2f MiB/s\n", sqrt(variance)
}' /tmp/fastpath_repro_values.txt | tee "$RESULT_FILE"

echo
echo "Result saved to:"
echo "$RESULT_FILE"
