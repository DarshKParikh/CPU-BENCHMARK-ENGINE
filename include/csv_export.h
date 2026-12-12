#pragma once

#include "benchmarks.h"

#include <string>
#include <vector>

// Writes results to `path` (creating parent directories if needed).
// Returns false and prints an error if the file cannot be written.
bool write_csv(const std::string& path, const std::vector<BenchmarkResult>& results);
