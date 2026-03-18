import csv
from collections import defaultdict

input_file = "benchmark_results.csv"
output_file = "benchmark_averages.csv"

groups = defaultdict(list)

with open(input_file, "r", newline="") as f:
    reader = csv.DictReader(f)
    for row in reader:
        # skip empty time values
        if row["time_seconds"].strip() == "":
            continue

        key = (row["text_size"], int(row["processors"]))
        groups[key].append(float(row["time_seconds"]))

with open(output_file, "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["text_size", "processors", "average_time_seconds"])

    for key in sorted(groups, key=lambda x: (x[0], x[1])):
        avg = sum(groups[key]) / len(groups[key])
        writer.writerow([key[0], key[1], f"{avg:.6f}"])

print(f"Averages written to {output_file}")
