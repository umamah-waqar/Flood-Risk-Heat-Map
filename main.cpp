#include "benchmark.h"
#include "correctness.h"
#include "simulation.h"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <limits>

static void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static ScheduleType readSchedule() {
    std::printf("Schedule (1=static, 2=dynamic, 3=guided): ");
    int choice = 1;
    std::cin >> choice;
    if (choice == 2) return ScheduleType::Dynamic;
    if (choice == 3) return ScheduleType::Guided;
    return ScheduleType::Static;
}

static Config configure(Config config) {
    std::printf("Rows (current %d): ", config.rows); int rows = config.rows; if (std::cin >> rows) config.rows = rows;
    std::printf("Columns (current %d): ", config.cols); int cols = config.cols; if (std::cin >> cols) config.cols = cols;
    std::printf("Seed (current %u): ", config.seed); unsigned int seed = config.seed; if (std::cin >> seed) config.seed = seed;
    std::printf("Rainfall (current %.4f): ", config.rainfall); double rainfall = config.rainfall; if (std::cin >> rainfall) config.rainfall = rainfall;
    std::printf("Threads (current %d): ", config.threads); int threads = config.threads; if (std::cin >> threads) config.threads = threads;
    std::printf("Chunk (current %d): ", config.chunk); int chunk = config.chunk; if (std::cin >> chunk) config.chunk = chunk;
    std::printf("Tolerance (current %.8f): ", config.tolerance); double tolerance = config.tolerance; if (std::cin >> tolerance) config.tolerance = tolerance;
    std::printf("Maximum iterations (current %d): ", config.maxIterations); int maxIterations = config.maxIterations; if (std::cin >> maxIterations) config.maxIterations = maxIterations;
    config.schedule = readSchedule();
    if (config.rows < 1) config.rows = 1;
    if (config.cols < 1) config.cols = 1;
    if (config.threads < 1) config.threads = 1;
    if (config.chunk < 1) config.chunk = 1;
    if (config.maxIterations < 1) config.maxIterations = 1;
    clearInput();
    return config;
}

int main() {
    Config config;
    for (;;) {
        std::printf("\n===== FLOOD-RISK SIMULATION =====\n");
        std::printf("1. Run Serial Simulation\n");
        std::printf("2. Run Parallel Simulation\n");
        std::printf("3. Run Both and Compare Results\n");
        std::printf("4. Run Scheduling Experiments\n");
        std::printf("5. Run Performance Benchmarks\n");
        std::printf("6. Run Correctness Tests\n");
        std::printf("7. Configure Parameters\n");
        std::printf("8. Exit\nChoice: ");

        int choice = 0;
        if (!(std::cin >> choice)) { clearInput(); continue; }
        clearInput();

        if (choice == 1) {
            GridData input = generateGrid(config);
            Result result = runSerial(input, config);
            printResult("Serial", result);
        } else if (choice == 2) {
            GridData input = generateGrid(config);
            Result result = runParallel(input, config, ParallelMode::Normal);
            printResult("Parallel", result);
        } else if (choice == 3) {
            GridData input = generateGrid(config); // Generate once.
            Result serial = runSerial(input, config);
            Result parallel = runParallel(input, config, ParallelMode::Normal);
            printResult("Serial", serial);
            printResult("Parallel", parallel);

            int mismatches = 0;
            for (int i = 0; i < (int)serial.water.size(); ++i)
                if (std::abs(serial.water[i] - parallel.water[i]) > config.tolerance) ++mismatches;
            double speedup = serial.elapsedSeconds / parallel.elapsedSeconds;
            double efficiency = speedup / config.threads;
            std::printf("Comparison: %s | mismatches=%d | max diff=%.9f | checksum diff=%.9f | iterations=%d/%d\n",
                        mismatches == 0 ? "PASS" : "FAIL", mismatches,
                        std::abs(serial.maxWater - parallel.maxWater),
                        std::abs(serial.checksum - parallel.checksum), serial.iterations, parallel.iterations);
            std::printf("Speedup=%.3f Efficiency=%.3f\n", speedup, efficiency);
        } else if (choice == 4) {
            runSchedulingExperiments(config);
        } else if (choice == 5) {
            runPerformanceBenchmarks(config);
        } else if (choice == 6) {
            runCorrectnessTests(config);
        } else if (choice == 7) {
            config = configure(config);
        } else if (choice == 8) {
            break;
        }
    }
    return 0;
}
