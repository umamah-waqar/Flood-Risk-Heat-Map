#include "benchmark.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <string>
#include <utility>
#include <vector>

static double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

static double runOnce(const GridData& input, const Config& config, bool serial,
                      ParallelMode mode) {
    if (serial) return runSerial(input, config).elapsedSeconds;
    return runParallel(input, config, mode).elapsedSeconds;
}

static void ensureResultsFolder() {
    std::system("mkdir results 2>nul");
}

void runSchedulingExperiments(Config config) {
    ensureResultsFolder();
    GridData input = generateGrid(config);
    std::ofstream csv("results/scheduling.csv");
    csv << "schedule,chunk,threads,median_seconds,speedup,efficiency\n";
    Result serial = runSerial(input, config);

    ScheduleType schedules[] = {ScheduleType::Static, ScheduleType::Dynamic, ScheduleType::Guided};
    int chunks[] = {2, 16};
    for (ScheduleType schedule : schedules) {
        for (int chunk : chunks) {
            Config trial = config;
            trial.schedule = schedule;
            trial.chunk = chunk;
            std::vector<double> times;
            for (int repeat = 0; repeat < 5; ++repeat) {
                times.push_back(runOnce(input, trial, false, ParallelMode::Normal));
            }
            double medianTime = median(times);
            double speedup = serial.elapsedSeconds / medianTime;
            double efficiency = speedup / trial.threads;
            csv << scheduleName(schedule) << ',' << chunk << ',' << trial.threads << ','
                << std::fixed << std::setprecision(9) << medianTime << ','
                << speedup << ',' << efficiency << '\n';
            std::printf("%s chunk=%d: median=%.6fs speedup=%.3f efficiency=%.3f\n",
                        scheduleName(schedule).c_str(), chunk, medianTime, speedup, efficiency);
        }
    }
}

void runPerformanceBenchmarks(Config config) {
    ensureResultsFolder();
    std::ofstream csv("results/benchmark.csv");
    csv << "grid,threads,mode,schedule,chunk,serial_median,parallel_median,speedup,efficiency,amdahl_serial_fraction,convergence_median\n";

    std::vector<std::pair<int, int>> gridSizes = {
        {config.rows, config.cols},
        {50, 50},
        {300, 300},
        {500, 500}
    };
    std::sort(gridSizes.begin(), gridSizes.end());
    gridSizes.erase(std::unique(gridSizes.begin(), gridSizes.end()), gridSizes.end());

    int threads[] = {1, 2, 4, 8};
    ScheduleType schedules[] = {ScheduleType::Static, ScheduleType::Dynamic, ScheduleType::Guided};
    int chunks[] = {2, 16};

    for (const auto& size : gridSizes) {
        Config trial = config;
        trial.rows = size.first;
        trial.cols = size.second;
        GridData input = generateGrid(trial);

        std::vector<double> serialTimes;
        for (int repeat = 0; repeat < 5; ++repeat)
            serialTimes.push_back(runSerial(input, trial).elapsedSeconds);
        double serialMedian = median(serialTimes);

        for (int threadCount : threads) {
            trial.threads = threadCount;
            for (ScheduleType schedule : schedules) {
                trial.schedule = schedule;
                for (int chunk : chunks) {
                    trial.chunk = chunk;
                    std::vector<double> parallelTimes;
                    std::vector<double> convergenceTimes;
                    for (int repeat = 0; repeat < 5; ++repeat) {
                        Result result = runParallel(input, trial, ParallelMode::Normal);
                        parallelTimes.push_back(result.elapsedSeconds);
                        convergenceTimes.push_back(result.convergenceSeconds);
                    }
                    double parallelMedian = median(parallelTimes);
                    double speedup = serialMedian / parallelMedian;
                    double efficiency = speedup / threadCount;
                    double serialFraction = (1.0 / speedup - 1.0 / threadCount) / (1.0 - 1.0 / threadCount);
                    if (threadCount == 1) serialFraction = 1.0;
                    if (serialFraction < 0.0) serialFraction = 0.0;

                    csv << size.first << 'x' << size.second << ',' << threadCount << ",normal,"
                        << scheduleName(schedule) << ',' << chunk << ','
                        << std::fixed << std::setprecision(9)
                        << serialMedian << ',' << parallelMedian << ',' << speedup << ','
                        << efficiency << ',' << serialFraction << ',' << median(convergenceTimes) << '\n';

                    for (ParallelMode mode : {ParallelMode::ActiveRegion}) {
                        std::vector<double> activeTimes;
                        for (int repeat = 0; repeat < 5; ++repeat)
                            activeTimes.push_back(runParallel(input, trial, mode).elapsedSeconds);
                        double activeMedian = median(activeTimes);
                        double activeSpeedup = serialMedian / activeMedian;
                        csv << size.first << 'x' << size.second << ',' << threadCount << ",active-region,"
                            << scheduleName(schedule) << ',' << chunk << ','
                            << serialMedian << ',' << activeMedian << ',' << activeSpeedup << ','
                            << activeSpeedup / threadCount << ",,,\n";
                    }
                    std::printf("grid=%dx%d threads=%d %s chunk=%d: median=%.6fs speedup=%.3f\n",
                                size.first, size.second, threadCount, scheduleName(schedule).c_str(), chunk,
                                parallelMedian, speedup);
                    std::fflush(stdout);
                }
            }
        }
    }
}
