#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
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
};

inline constexpr std::size_t memory_element_count = 1u << 18;
inline constexpr std::size_t memory_working_set_bytes = memory_element_count * sizeof(std::uint64_t);
inline constexpr std::size_t memory_bytes_per_operation = 2 * sizeof(std::uint64_t);

// A worker runs until `stop` is set, counting operations and producing a checksum.
using Worker = void (*)(const std::atomic<bool>& stop,
                        std::uint64_t& ops,
                        std::uint64_t& checksum,
                        std::uint64_t seed);

void integer_worker(const std::atomic<bool>& stop, std::uint64_t& ops, std::uint64_t& checksum, std::uint64_t seed);
void floating_worker(const std::atomic<bool>& stop, std::uint64_t& ops, std::uint64_t& checksum, std::uint64_t seed);
void memory_worker(const std::atomic<bool>& stop, std::uint64_t& ops, std::uint64_t& checksum, std::uint64_t seed);
void prime_worker(const std::atomic<bool>& stop, std::uint64_t& ops, std::uint64_t& checksum, std::uint64_t seed);
