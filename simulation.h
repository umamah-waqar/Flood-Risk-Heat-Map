#pragma once

#include <string>
#include <vector>

enum class ScheduleType { Static, Dynamic, Guided };

enum class ParallelMode { Normal, ActiveRegion };

struct Config {
    int rows = 500;
    int cols = 500;
    unsigned int seed = 12345;
    double rainfall = 0.02;
    double flowCoefficient = 0.15;
    double tolerance = 1e-6;
    int maxIterations = 500;
    int threads = 4;
    ScheduleType schedule = ScheduleType::Static;
    int chunk = 16;
};

struct GridData {
    std::vector<double> elevation;
    std::vector<double> water;
    std::vector<double> rainfall;
    std::vector<double> drainRate;
    std::vector<bool> drain;
};

struct Result {
    std::vector<double> water;
    double maxWater = 0.0;
    double checksum = 0.0;
    int iterations = 0;
    double elapsedSeconds = 0.0;
    double convergenceSeconds = 0.0;
};

std::string scheduleName(ScheduleType schedule);
GridData generateGrid(const Config& config);
Result runSerial(const GridData& input, const Config& config);
Result runParallel(const GridData& input, const Config& config,
                    ParallelMode mode = ParallelMode::Normal);
void printResult(const char* label, const Result& result);
