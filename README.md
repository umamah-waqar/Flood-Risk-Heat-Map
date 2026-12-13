# Flood-Risk Heat Map — OpenMP

A complete serial and OpenMP C++ implementation of a two-dimensional flood simulation for CSC-334.

## Requirements

- GCC 12+ with OpenMP
- Windows PowerShell or Linux shell
- Python 3 with `pandas` and `matplotlib` for optional charts

## Build

```powershell
mkdir results
mingw32-make
```

If `make` is installed on Linux or Windows:

```bash
make
```

This produces `flood_sim.exe` on Windows or `flood_sim` on Linux.

## Run

```powershell
.\flood_sim.exe
```

The menu supports serial execution, parallel execution, combined comparison, scheduling experiments, benchmarks, and correctness tests. Use option 7 to configure the grid, seed, rainfall, threads, scheduling, chunk, and tolerance.

Command-line equivalent for the primary benchmark workflow: run menu options 5 and 6, then generate charts:

```powershell
python plot_results.py
```

## Experiments

1. Run menu option 3 for a serial/parallel comparison.
2. Run option 4 for static, dynamic, and guided scheduling with chunks 1 and 16.
3. Run option 5 for three grids, 1/2/4/8 threads, 5 repetitions per configuration, and median results.
4. Run option 6 for correctness over awkward and regular grids.
5. Inspect `results/benchmark.csv` and `results/scheduling.csv`.
6. Run `python plot_results.py` to create PNG charts.

## Water Rules

1. Rain is added to every cell.
2. Drain cells remove their configured rate; water cannot become negative.
3. A cell sends water to lower 4-neighbor cells based on `surface = elevation + water`.
4. Each cell may send at most 15% of the sum of positive surface differences, capped by available water.
5. Outflow is distributed among lower neighbors proportionally to their individual height differences.
6. Iterations stop when the maximum water change is at or below the tolerance.

All serial and parallel implementations use this same pair-of-buffers model.
