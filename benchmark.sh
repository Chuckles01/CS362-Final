#!/bin/bash

SMALL=$1
MEDIUM=$2
LARGE=$3

if [ $# -ne 3 ]; then
    echo "Usage: ./benchmark.sh <small.txt> <medium.txt> <large.txt>"
    exit 1
fi

OUTPUT="benchmark_results.csv"
echo "text_size,processors,run,time_seconds" > $OUTPUT

run_test () {
    label=$1
    file=$2

    for p in {1..10}
    do
        for run in {1..5}
        do
            if [ $p -eq 1 ]; then
                t=$(./titlecase_seq $file | grep "Execution time" | awk '{print $3}')
            else
                t=$(mpirun --allow-run-as-root -np $p ./titlecase_mpi $file | grep "Execution time" | awk '{print $3}')
            fi

            echo "$label,$p,$run,$t" >> $OUTPUT
            echo "Finished $label with $p processors (run $run): $t"
        done
    done
}

run_test small $SMALL
run_test medium $MEDIUM
run_test large $LARGE

echo "Benchmark finished."
