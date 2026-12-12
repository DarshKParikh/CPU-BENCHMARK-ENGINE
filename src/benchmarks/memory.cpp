#include "benchmarks.h"

#include <cstddef>
#include <numeric>
#include <vector>

WorkerResult memory_worker(const AwaitStart& await_start, const std::atomic<bool>& stop, std::uint64_t seed) {
    std::vector<std::uint64_t> data(memory_element_count, seed + 1);
    std::size_t index = 0;
    const std::uint64_t increment = seed | 1ULL;
    std::uint64_t ops = 0;
    if (!await_start()) return {};
    while (!stop.load(std::memory_order_relaxed)) {
        data[index] += increment;
        index = (index + 1) % memory_element_count;
        ++ops;
    }
    return {ops, std::accumulate(data.begin(), data.end(), std::uint64_t{0})};
}
