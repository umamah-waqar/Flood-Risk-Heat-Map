# Assignment Requirements Checklist

| Requirement | Status | Implementation |
|---|---|---|
| C++17 + GCC/OpenMP | Implemented | `Makefile`, `main.cpp`, `simulation.cpp` |
| Configurable grid | Implemented | `Config`, menu option 7 |
| Deterministic terrain/rain/drains | Implemented | `generateGrid()` |
| Double buffers | Implemented | `advanceCore()` |
| Serial implementation | Implemented | `runSerial()` |
| OpenMP parallel implementation | Implemented | `runParallel()` |
| Convergence tolerance | Implemented | `calculateMaxChange()` |
| Convergence reduction | Implemented | OpenMP `reduction(max:maximum)` |
| Convergence timing | Implemented | `convergenceSeconds` |
| Active-region optimisation | Implemented | `ParallelMode::ActiveRegion` |
| Static/dynamic/guided scheduling | Implemented | benchmark and menu |
| Chunk sizes | Implemented | configurable plus 1 and 16 |
| 50/300/500 grids (plus configured custom grid, if distinct) | Implemented | benchmark runner |
| 1/2/4/8 threads | Implemented | benchmark runner |
| Five repetitions + median | Implemented | benchmark runner |
| Speedup/efficiency/Amdahl | Implemented | benchmark CSV |
| Correctness per-cell/max/checksum/iterations | Implemented | `correctness.cpp` |
| Awkward grids | Implemented | 127x93, 503x497 |
| Menu options 1-8 | Implemented | `main.cpp` |
| Combined compare/generate once | Implemented | menu option 3 |
| Benchmark CSV | Implemented | `results/benchmark.csv`, `results/scheduling.csv` |
| Charts | Implemented | `plot_results.py` |
| README/DESIGN/report | Implemented | project docs |
