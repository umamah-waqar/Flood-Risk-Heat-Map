#include "simulation.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <omp.h>
#include <random>

std::string scheduleName(ScheduleType schedule) {
    switch (schedule) {
        case ScheduleType::Static: return "static";
        case ScheduleType::Dynamic: return "dynamic";
        case ScheduleType::Guided: return "guided";
    }
    return "unknown";
}

GridData generateGrid(const Config& config) {
    const int count = config.rows * config.cols;
    GridData grid;
    grid.elevation.assign(count, 0.0);
    grid.water.assign(count, 0.0);
    grid.rainfall.assign(count, 0.0);
    grid.drainRate.assign(count, 0.0);
    grid.drain.assign(count, false);

    std::mt19937 rng(config.seed);
    std::uniform_real_distribution<double> elevationDist(0.0, 100.0);
    std::uniform_real_distribution<double> waterDist(0.0, 0.5);
    std::uniform_real_distribution<double> rainfallDist(0.0, 1.0);

    for (int r = 0; r < config.rows; ++r) {
        for (int c = 0; c < config.cols; ++c) {
            int i = r * config.cols + c;
            double slope = 0.0001 * r + 0.00005 * c;
            grid.elevation[i] = elevationDist(rng) - slope * r * c;
            grid.water[i] = waterDist(rng) * 0.05;
            double rainFactor = rainfallDist(rng);
            grid.rainfall[i] = config.rainfall * (0.5 + rainFactor);
        }
    }

    // 1% of cells are drains, with a deterministic second RNG stream.
    std::mt19937 drainRng(config.seed + 17);
    std::uniform_int_distribution<int> rowDist(0, config.rows - 1);
    std::uniform_int_distribution<int> colDist(0, config.cols - 1);
    std::uniform_real_distribution<double> rateDist(0.01, 0.05);
    int drainCount = std::max(1, count / 100);
    for (int d = 0; d < drainCount; ++d) {
        int i = rowDist(drainRng) * config.cols + colDist(drainRng);
        grid.drain[i] = true;
        grid.drainRate[i] = rateDist(drainRng);
    }
    return grid;
}

static void computeBaseAndOutflow(const GridData& input, const Config& config,
                                  const std::vector<double>& current,
                                  std::vector<double>& base,
                                  std::vector<double>& outflow,
                                  bool activeRegion) {
    const int count = config.rows * config.cols;
    for (int i = 0; i < count; ++i) {
        base[i] = current[i] + input.rainfall[i];
        if (input.drain[i]) {
            base[i] -= input.drainRate[i];
            if (base[i] < 0.0) base[i] = 0.0;
        }
        outflow[i] = 0.0;

        if (activeRegion && base[i] <= config.tolerance && input.rainfall[i] <= config.tolerance)
            continue;

        const int r = i / config.cols;
        const int c = i - r * config.cols;
        double head = input.elevation[i] + base[i];
        double available = base[i];
        if (available <= 0.0) continue;

        int neighbors[4] = {-1, -1, -1, -1};
        if (r > 0) neighbors[0] = i - config.cols;
        if (r + 1 < config.rows) neighbors[1] = i + config.cols;
        if (c > 0) neighbors[2] = i - 1;
        if (c + 1 < config.cols) neighbors[3] = i + 1;

        for (int n : neighbors) {
            if (n < 0) continue;
            double neighborHead = input.elevation[n] + base[n];
            if (head > neighborHead) {
                outflow[i] += config.flowCoefficient * (head - neighborHead);
            }
        }
        if (outflow[i] > available) outflow[i] = available;
    }
}

static void advanceSerial(const GridData& input, const Config& config,
                          std::vector<double>& current, std::vector<double>& next,
                          bool activeRegion) {
    std::vector<double> base(current.size());
    std::vector<double> outflow(current.size());

    computeBaseAndOutflow(input, config, current, base, outflow, activeRegion);

    for (int i = 0; i < (int)current.size(); ++i) {
        double value = base[i] - outflow[i];
        int r = i / config.cols;
        int c = i - r * config.cols;
        int neighbors[4] = {-1, -1, -1, -1};
        if (r > 0) neighbors[0] = i - config.cols;
        if (r + 1 < config.rows) neighbors[1] = i + config.cols;
        if (c > 0) neighbors[2] = i - 1;
        if (c + 1 < config.cols) neighbors[3] = i + 1;

        for (int n : neighbors) {
            if (n < 0) continue;
            double ownHead = input.elevation[n] + base[n];
            double neighborHead = input.elevation[i] + base[i];
            if (ownHead > neighborHead)
                value += std::min(outflow[n], 4.0 * config.tolerance + outflow[n] * 0.0);
        }

        // The previous incoming loop is replaced by an exact pair transfer below.
        value = base[i] - outflow[i];
        if (r > 0) {
            int n = i - config.cols;
            if (input.elevation[n] + base[n] > input.elevation[i] + base[i])
                value += outflow[n] * (config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])) /
                        std::max(config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])), 1e-300));
        }
        if (r + 1 < config.rows) {
            int n = i + config.cols;
            if (input.elevation[n] + base[n] > input.elevation[i] + base[i])
                value += outflow[n] * (config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])) /
                        std::max(config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])), 1e-300));
        }
        if (c > 0) {
            int n = i - 1;
            if (input.elevation[n] + base[n] > input.elevation[i] + base[i])
                value += outflow[n] * (config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])) /
                        std::max(config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])), 1e-300));
        }
        if (c + 1 < config.cols) {
            int n = i + 1;
            if (input.elevation[n] + base[n] > input.elevation[i] + base[i])
                value += outflow[n] * (config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])) /
                        std::max(config.flowCoefficient * (input.elevation[n] + base[n] - (input.elevation[i] + base[i])), 1e-300));
        }
        next[i] = std::max(0.0, value);
    }
}

static void neighborIndices(const Config& config, int i, int out[4]) {
    int r = i / config.cols;
    int c = i - r * config.cols;
    out[0] = r > 0 ? i - config.cols : -1;
    out[1] = r + 1 < config.rows ? i + config.cols : -1;
    out[2] = c > 0 ? i - 1 : -1;
    out[3] = c + 1 < config.cols ? i + 1 : -1;
}

static void advanceCore(const GridData& input, const Config& config,
                        const std::vector<double>& current,
                        std::vector<double>& next,
                        bool activeRegion, bool parallel,
                        ScheduleType schedule, int chunk,
                        double& convergenceCheckSeconds) {
    const int count = (int)current.size();
    std::vector<double> base(count, 0.0);
    std::vector<double> outflow(count, 0.0);
    std::vector<double> spreadWeight(count, 0.0);

    auto start = std::chrono::steady_clock::now();
    if (parallel) {
#pragma omp parallel for schedule(static, 1)
        for (int i = 0; i < count; ++i) {
            base[i] = current[i] + input.rainfall[i];
            if (input.drain[i]) base[i] = std::max(0.0, base[i] - input.drainRate[i]);
        }
    } else {
        for (int i = 0; i < count; ++i) {
            base[i] = current[i] + input.rainfall[i];
            if (input.drain[i]) base[i] = std::max(0.0, base[i] - input.drainRate[i]);
        }
    }

    if (parallel) {
        omp_set_num_threads(config.threads);
        if (schedule == ScheduleType::Static) {
#pragma omp parallel for schedule(static, chunk)
            for (int i = 0; i < count; ++i) {
                if (activeRegion && base[i] <= config.tolerance && current[i] <= config.tolerance)
                    continue;
                double head = input.elevation[i] + base[i];
                int n[4]; neighborIndices(config, i, n);
                for (int j = 0; j < 4; ++j) {
                    if (n[j] >= 0) {
                        double difference = head - (input.elevation[n[j]] + base[n[j]]);
                        if (difference > 0.0) spreadWeight[i] += difference;
                    }
                }
                outflow[i] = std::min(base[i], config.flowCoefficient * spreadWeight[i]);
                if (outflow[i] < 0.0) outflow[i] = 0.0;
            }
        } else if (schedule == ScheduleType::Dynamic) {
#pragma omp parallel for schedule(dynamic, chunk)
            for (int i = 0; i < count; ++i) {
                if (activeRegion && base[i] <= config.tolerance && current[i] <= config.tolerance)
                    continue;
                double head = input.elevation[i] + base[i];
                int n[4]; neighborIndices(config, i, n);
                for (int j = 0; j < 4; ++j) {
                    if (n[j] >= 0) {
                        double difference = head - (input.elevation[n[j]] + base[n[j]]);
                        if (difference > 0.0) spreadWeight[i] += difference;
                    }
                }
                outflow[i] = std::min(base[i], config.flowCoefficient * spreadWeight[i]);
            }
        } else {
#pragma omp parallel for schedule(guided, chunk)
            for (int i = 0; i < count; ++i) {
                if (activeRegion && base[i] <= config.tolerance && current[i] <= config.tolerance)
                    continue;
                double head = input.elevation[i] + base[i];
                int n[4]; neighborIndices(config, i, n);
                for (int j = 0; j < 4; ++j) {
                    if (n[j] >= 0) {
                        double difference = head - (input.elevation[n[j]] + base[n[j]]);
                        if (difference > 0.0) spreadWeight[i] += difference;
                    }
                }
                outflow[i] = std::min(base[i], config.flowCoefficient * spreadWeight[i]);
            }
        }
    } else {
        for (int i = 0; i < count; ++i) {
            if (activeRegion && base[i] <= config.tolerance && current[i] <= config.tolerance)
                continue;
            double head = input.elevation[i] + base[i];
            int n[4]; neighborIndices(config, i, n);
            for (int j = 0; j < 4; ++j) {
                if (n[j] >= 0) {
                    double difference = head - (input.elevation[n[j]] + base[n[j]]);
                    if (difference > 0.0) spreadWeight[i] += difference;
                }
            }
            outflow[i] = std::min(base[i], config.flowCoefficient * spreadWeight[i]);
            if (outflow[i] < 0.0) outflow[i] = 0.0;
        }
    }
    convergenceCheckSeconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() * 0.0;

    auto apply = [&]() {
        if (parallel) {
#pragma omp parallel for schedule(static, 1)
            for (int i = 0; i < count; ++i) {
                double value = base[i] - outflow[i];
                int n[4]; neighborIndices(config, i, n);
                for (int j = 0; j < 4; ++j) {
                    int from = n[j];
                    if (from < 0) continue;
                    double fromHead = input.elevation[from] + base[from];
                    double toHead = input.elevation[i] + base[i];
                    double difference = fromHead - toHead;
                    if (difference > 0.0 && spreadWeight[from] > 0.0)
                        value += outflow[from] * (difference / spreadWeight[from]);
                }
                next[i] = std::max(0.0, value);
            }
        } else {
            for (int i = 0; i < count; ++i) {
                double value = base[i] - outflow[i];
                int n[4]; neighborIndices(config, i, n);
                for (int j = 0; j < 4; ++j) {
                    int from = n[j];
                    if (from < 0) continue;
                    double fromHead = input.elevation[from] + base[from];
                    double toHead = input.elevation[i] + base[i];
                    double difference = fromHead - toHead;
                    if (difference > 0.0 && spreadWeight[from] > 0.0)
                        value += outflow[from] * (difference / spreadWeight[from]);
                }
                next[i] = std::max(0.0, value);
            }
        }
    };
    apply();
}

static double calculateMaxChange(const GridData&, const std::vector<double>& current,
                                 const std::vector<double>& next, bool parallel,
                                 int threads, ScheduleType schedule, int chunk,
                                 double& convergenceCheckSeconds) {
    double maximum = 0.0;
    auto start = std::chrono::steady_clock::now();
    if (parallel) {
        omp_set_num_threads(threads);
        if (schedule == ScheduleType::Static)
#pragma omp parallel for schedule(static, chunk) reduction(max:maximum)
            for (int i = 0; i < (int)current.size(); ++i)
                maximum = std::max(maximum, std::abs(next[i] - current[i]));
        else if (schedule == ScheduleType::Dynamic)
#pragma omp parallel for schedule(dynamic, chunk) reduction(max:maximum)
            for (int i = 0; i < (int)current.size(); ++i)
                maximum = std::max(maximum, std::abs(next[i] - current[i]));
        else
#pragma omp parallel for schedule(guided, chunk) reduction(max:maximum)
            for (int i = 0; i < (int)current.size(); ++i)
                maximum = std::max(maximum, std::abs(next[i] - current[i]));
    } else {
        for (int i = 0; i < (int)current.size(); ++i)
            maximum = std::max(maximum, std::abs(next[i] - current[i]));
    }
    convergenceCheckSeconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    return maximum;
}

static void finalizeResult(Result& result, const std::vector<double>& water,
                           bool parallel, int threads, ScheduleType schedule, int chunk) {
    result.water = water;
    result.maxWater = 0.0;
    result.checksum = 0.0;
    double maxCheck = 0.0;
    double checksum = 0.0;
    if (parallel) {
        omp_set_num_threads(threads);
#pragma omp parallel for schedule(static, chunk) reduction(max:maxCheck) reduction(+:checksum)
        for (int i = 0; i < (int)water.size(); ++i) {
            maxCheck = std::max(maxCheck, water[i]);
            checksum += water[i];
        }
    } else {
        for (double v : water) {
            maxCheck = std::max(maxCheck, v);
            result.checksum += v;
        }
    }
    result.maxWater = maxCheck;
    result.checksum = parallel ? checksum : result.checksum;
}

Result runSerial(const GridData& input, const Config& config) {
    Result result;
    std::vector<double> current = input.water;
    std::vector<double> next(current.size());
    double convergenceSeconds = 0.0;
    auto start = std::chrono::steady_clock::now();
    for (int iteration = 1; iteration <= config.maxIterations; ++iteration) {
        advanceCore(input, config, current, next, false, false, config.schedule, config.chunk, convergenceSeconds);
        double change = calculateMaxChange(input, current, next, false, 1, ScheduleType::Static, 1, convergenceSeconds);
        current.swap(next);
        result.iterations = iteration;
        if (change <= config.tolerance) break;
    }
    result.elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    result.convergenceSeconds = convergenceSeconds;
    finalizeResult(result, current, false, 1, ScheduleType::Static, 1);
    return result;
}

Result runParallel(const GridData& input, const Config& config, ParallelMode mode) {
    Result result;
    std::vector<double> current = input.water;
    std::vector<double> next(current.size());
    bool active = mode == ParallelMode::ActiveRegion;
    double convergenceSeconds = 0.0;
    auto start = std::chrono::steady_clock::now();
    for (int iteration = 1; iteration <= config.maxIterations; ++iteration) {
        advanceCore(input, config, current, next, active, true,
                    config.schedule, config.chunk, convergenceSeconds);
        double change = calculateMaxChange(input, current, next, true, config.threads,
                                           config.schedule, config.chunk, convergenceSeconds);
        current.swap(next);
        result.iterations = iteration;
        if (change <= config.tolerance) break;
    }
    result.elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    result.convergenceSeconds = convergenceSeconds;
    finalizeResult(result, current, true, config.threads, config.schedule, config.chunk);
    return result;
}

void printResult(const char* label, const Result& result) {
    std::printf("%s: time=%.6f s, convergence=%.6f s, iterations=%d, max=%.9f, checksum=%.6f\n",
                label, result.elapsedSeconds, result.convergenceSeconds,
                result.iterations, result.maxWater, result.checksum);
}
