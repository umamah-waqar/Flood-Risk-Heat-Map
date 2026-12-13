#include "correctness.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static bool compare(const Result& serial, const Result& parallel,
                    const char* name, double tolerance) {
    int mismatches = 0;
    int shown = 0;
    for (int i = 0; i < (int)serial.water.size(); ++i) {
        if (std::abs(serial.water[i] - parallel.water[i]) > tolerance) {
            ++mismatches;
            if (shown++ < 10)
                std::printf("  mismatch cell[%d]: serial=%.9f parallel=%.9f\n",
                            i, serial.water[i], parallel.water[i]);
        }
    }
    bool match = mismatches == 0 &&
                 std::abs(serial.maxWater - parallel.maxWater) <= tolerance &&
                 std::abs(serial.checksum - parallel.checksum) <= tolerance &&
                 serial.iterations == parallel.iterations;
    std::printf("%s: %s (cell mismatches=%d, max diff=%.9f, checksum diff=%.9f, iterations=%d/%d)\n",
                name, match ? "PASS" : "FAIL", mismatches,
                std::abs(serial.maxWater - parallel.maxWater),
                std::abs(serial.checksum - parallel.checksum),
                serial.iterations, parallel.iterations);
    return match;
}

void runCorrectnessTests(Config config) {
    struct Size { int rows; int cols; }; 
    Size sizes[] = {{127, 93}, {500, 500}, {503, 497}};
    int threadCounts[] = {1, 2, 4, 8};
    ScheduleType schedules[] = {ScheduleType::Static, ScheduleType::Dynamic, ScheduleType::Guided};
    int chunks[] = {1, 16};

    int passed = 0;
    int total = 0;
    for (Size size : sizes) {
        Config trial = config;
        trial.rows = size.rows;
        trial.cols = size.cols;
        GridData input = generateGrid(trial);
        Result serial = runSerial(input, trial);

        for (int threads : threadCounts) {
            for (ScheduleType schedule : schedules) {
                for (int chunk : chunks) {
                    trial.threads = threads;
                    trial.schedule = schedule;
                    trial.chunk = chunk;
                    char name[128];
                    std::snprintf(name, sizeof(name), "grid %dx%d threads=%d %s chunk=%d normal",
                                  size.rows, size.cols, threads, scheduleName(schedule).c_str(), chunk);
                    Result parallel = runParallel(input, trial, ParallelMode::Normal);
                    if (compare(serial, parallel, name, config.tolerance)) ++passed;
                    ++total;

                    std::snprintf(name, sizeof(name), "grid %dx%d threads=%d %s chunk=%d active",
                                  size.rows, size.cols, threads, scheduleName(schedule).c_str(), chunk);
                    Result active = runParallel(input, trial, ParallelMode::ActiveRegion);
                    if (compare(serial, active, name, config.tolerance)) ++passed;
                    ++total;
                }
            }
        }
    }
    std::printf("Correctness summary: %d/%d tests PASS\n", passed, total);
}
