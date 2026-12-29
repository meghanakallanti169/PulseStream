
import csv
import statistics
from pathlib import Path

import matplotlib.pyplot as plt

# Project paths
PROJECT_DIR = Path(__file__).resolve().parent.parent
CSV_FILE = PROJECT_DIR / "benchmarks" / "ring_buffer_results.csv"
OUTPUT_FILE = PROJECT_DIR / "benchmarks" / "ring_buffer_throughput.png"

# Read benchmark results
results = {}

with CSV_FILE.open("r", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        capacity = int(row["Capacity"])
        throughput = float(row["Throughput_Packets_Per_Second"])

        results.setdefault(capacity, []).append(throughput)

# Calculate statistics
capacities = sorted(results.keys())
averages = []
medians = []
std_devs = []

for capacity in capacities:
    values = results[capacity]

    averages.append(statistics.mean(values) / 1_000_000)
    medians.append(statistics.median(values) / 1_000_000)
    std_devs.append(statistics.pstdev(values) / 1_000_000)

# Plot average throughput with standard deviation error bars
labels = [f"{capacity:,}" for capacity in capacities]

plt.figure(figsize=(10, 6))

bars = plt.bar(
    labels,
    averages,
    yerr=std_devs,
    capsize=7
)

plt.title("PulseStream - Ring Buffer Throughput Comparison")
plt.xlabel("Ring Buffer Capacity (slots)")
plt.ylabel("Throughput (Million Packets / Second)")
plt.grid(axis="y", linestyle="--", alpha=0.4)

for bar, value in zip(bars, averages):
    plt.text(
        bar.get_x() + bar.get_width() / 2,
        bar.get_height() + 0.3,
        f"{value:.2f} M/s",
        ha="center",
        va="bottom"
    )

plt.tight_layout()
plt.savefig(OUTPUT_FILE, dpi=300)
plt.close()

print("Benchmark graph generated successfully!")
print(f"Saved at: {OUTPUT_FILE}")

print("\nBenchmark summary:")
for capacity, avg, median, std in zip(
    capacities, averages, medians, std_devs
):
    print(
        f"Capacity {capacity:>6,}: "
        f"Average = {avg:.2f} M/s, "
        f"Median = {median:.2f} M/s, "
        f"Std Dev = {std:.2f} M/s"
    )
