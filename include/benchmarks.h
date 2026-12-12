#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

struct BenchmarkResult {
    std::string workload;
    unsigned threads{};
    double seconds{};
    std::uint64_t operations{};
    double ops_per_second{};
    std::uint64_t checksum{};
    std::size_t working_set_bytes_per_thread{};
    double bytes_per_second{};
    unsigned trial{};
};

inline constexpr std::size_t memory_element_count = 1u << 18;
inline constexpr std::size_t memory_working_set_bytes = memory_element_count * sizeof(std::uint64_t);
inline constexpr std::size_t memory_bytes_per_operation = 2 * sizeof(std::uint64_t);

struct WorkerResult {
    std::uint64_t operations{};
    std::uint64_t checksum{};
};

// Workers call await_start after setup. A false return cancels the run.
using AwaitStart = std::function<bool()>;
using Worker = WorkerResult (*)(const AwaitStart& await_start, const std::atomic<bool>& stop, std::uint64_t seed);

WorkerResult integer_worker(const AwaitStart& await_start, const std::atomic<bool>& stop, std::uint64_t seed);
WorkerResult floating_worker(const AwaitStart& await_start, const std::atomic<bool>& stop, std::uint64_t seed);
WorkerResult memory_worker(const AwaitStart& await_start, const std::atomic<bool>& stop, std::uint64_t seed);
WorkerResult prime_worker(const AwaitStart& await_start, const std::atomic<bool>& stop, std::uint64_t seed);
