import os
import pandas as pd
import matplotlib.pyplot as plt

os.makedirs("results/charts", exist_ok=True)

benchmark = pd.read_csv("results/benchmark.csv")
normal = benchmark[benchmark["mode"] == "normal"].copy()

plt.figure(figsize=(8, 5))
for grid in normal["grid"].unique():
    data = normal[normal["grid"] == grid].groupby("threads", as_index=False)["parallel_median"].median()
    plt.plot(data["threads"], data["parallel_median"], marker="o", label=str(grid))
plt.xlabel("Number of threads")
plt.ylabel("Median execution time (seconds)")
plt.title("Execution Time vs Thread Count")
plt.legend(); plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("results/charts/time_vs_threads.png", dpi=150)

plt.figure(figsize=(8, 5))
for grid in normal["grid"].unique():
    data = normal[normal["grid"] == grid].groupby("threads", as_index=False)["speedup"].median()
    plt.plot(data["threads"], data["speedup"], marker="o", label=str(grid))
plt.xlabel("Number of threads")
plt.ylabel("Speedup")
plt.title("Speedup vs Thread Count")
plt.legend(); plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("results/charts/speedup_vs_threads.png", dpi=150)

plt.figure(figsize=(8, 5))
for grid in normal["grid"].unique():
    data = normal[normal["grid"] == grid].groupby("threads", as_index=False)["efficiency"].median()
    plt.plot(data["threads"], data["efficiency"], marker="o", label=str(grid))
plt.xlabel("Number of threads")
plt.ylabel("Efficiency")
plt.title("Efficiency vs Thread Count")
plt.legend(); plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("results/charts/efficiency_vs_threads.png", dpi=150)

plt.figure(figsize=(8, 5))
data = normal.groupby("grid", as_index=False)["parallel_median"].median()
plt.plot(data["grid"].astype(str), data["parallel_median"], marker="o")
plt.xlabel("Grid size")
plt.ylabel("Median execution time (seconds)")
plt.title("Execution Time vs Grid Size")
plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("results/charts/time_vs_grid.png", dpi=150)

plt.figure(figsize=(8, 5))
for schedule in normal["schedule"].unique():
    data = normal[normal["schedule"] == schedule].groupby("chunk", as_index=False)["parallel_median"].median()
    plt.plot(data["chunk"].astype(str), data["parallel_median"], marker="o", label=schedule)
plt.xlabel("Chunk size")
plt.ylabel("Median execution time (seconds)")
plt.title("Scheduling Strategy Comparison")
plt.legend(); plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("results/charts/scheduling_comparison.png", dpi=150)

plt.figure(figsize=(8, 5))
for mode in benchmark["mode"].unique():
    data = benchmark[benchmark["mode"] == mode].groupby("threads", as_index=False)["parallel_median"].median()
    plt.plot(data["threads"], data["parallel_median"], marker="o", label=mode)
plt.xlabel("Number of threads")
plt.ylabel("Median execution time (seconds)")
plt.title("Normal vs Active-Region Parallel Execution")
plt.legend(); plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("results/charts/active_region_comparison.png", dpi=150)
