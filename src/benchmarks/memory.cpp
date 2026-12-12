#include "benchmarks.h"

#include <cstddef>
#include <numeric>
#include <vector>

void memory_worker(const std::atomic<bool>& stop, std::uint64_t& ops, std::uint64_t& checksum, std::uint64_t seed) {
    std::vector<std::uint64_t> data(memory_element_count, seed + 1);
    std::size_t index = 0;
    const std::uint64_t increment = seed | 1ULL;
    while (!stop.load(std::memory_order_relaxed)) {
        data[index] += increment;
        index = (index + 1) % memory_element_count;
        ++ops;
    }
    checksum = std::accumulate(data.begin(), data.end(), std::uint64_t{0});
}
