import csv
import matplotlib.pyplot as plt

data = {
    "small": {"x": [], "y": []},
    "medium": {"x": [], "y": []},
    "large": {"x": [], "y": []}
}

with open("benchmark_averages.csv", "r", newline="") as f:
    reader = csv.DictReader(f)
    for row in reader:
        size = row["text_size"]
        p = int(row["processors"])
        t = float(row["average_time_seconds"])
        data[size]["x"].append(p)
        data[size]["y"].append(t)

for size in ["small", "medium", "large"]:
    plt.plot(data[size]["x"], data[size]["y"], marker='o', label=size)

plt.xlabel("Number of Processors")
plt.ylabel("Average Execution Time (seconds)")
plt.title("MPI Title-Cased Word Frequency Benchmark")
plt.legend()
plt.grid(True)
plt.savefig("benchmark_plot.png")
plt.show()
