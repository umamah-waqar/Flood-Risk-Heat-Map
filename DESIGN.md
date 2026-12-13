# Design Document

## Grid Representation

`GridData` contains elevation, water, rainfall, and drain arrays for one flat row-major grid. Rows and columns are stored with `rows * cols` entries. A flat representation is cache-friendly and easy to distribute over OpenMP loops.

## Deterministic Input

Terrain, initial water, rainfall factors, drain locations, and drain rates are generated using `std::mt19937`. The same seed and dimensions always generate the same input. Drain selection uses `seed + 17` so its stream is independent of the terrain stream.

## Water Spread

Each step starts with `base = current water + rainfall - drainage`. Cells have no negative water. The surface height is `terrain elevation + base water`. Every 4-neighbor with lower surface receives a share. The outgoing amount is capped by available water and proportional to each neighbor's positive height difference.

Two vectors are used for each step: `base` and `outflow`. The next buffer is only written after calculations finish, preventing threads from observing a partially updated grid. A final pass distributes inflow to each receiving cell.

## Serial Implementation

The serial implementation computes base water and outflow in row-major order, applies inflow, checks the maximum change, swaps buffers, and checks convergence. It does not use OpenMP parallel regions.

## OpenMP Implementation

The main grid passes use `#pragma omp parallel for`. Configurable thread count is set with `omp_set_num_threads()`. Scheduling is static, dynamic, or guided and chunk size is passed to the schedule clause. The maximum-change reduction uses `reduction(max:maximum)`. Grid-wide checksum and maximum-water reporting use reduction clauses.

## Convergence Time

Convergence time is measured separately around the full-grid maximum-change reduction. It includes reduction overhead but excludes the elapsed iteration work. The reported fraction is visible in program output and CSV benchmark data.

## Active-Region Optimisation

A cell is skipped by the outflow pass only when it has base water at or below tolerance and has no rainfall and no active drain. Cells that receive inflow are still processed in the next-buffer pass, which is necessary for correctness. This avoids computing gradient and outflow for dry stable cells; the inflow pass remains complete so newly activated cells can spread on later iterations.

## Correctness

Normal and active parallel outputs are compared with serial per-cell water values, maximum water, checksum, and iteration count. A tolerance of `1e-6` is used by default and is configurable.

## Scheduling and Performance

Static scheduling is predictable and is often best for uniform grid loops. Dynamic scheduling can help if active-region work becomes uneven. Guided scheduling starts with large chunks and reduces chunk sizes as work proceeds. Results are hardware-dependent and must be measured rather than assumed.

## Bottlenecks

The model is memory-bound. It reads terrain, rainfall, drain, and water arrays and writes large buffers. Convergence performs an additional full-grid pass. Double-buffering prevents races but doubles grid traffic. Active-region optimisation reduces computation only in the outflow pass.

## Amdahl Law

For measured speedup `S` and thread count `n`, an estimated serial fraction is derived from
`f = (1/S - 1/n) / (1 - 1/n)`.
This estimate is approximate because modern CPUs, memory limits, OpenMP overhead, and benchmark variation are not fully modeled.
