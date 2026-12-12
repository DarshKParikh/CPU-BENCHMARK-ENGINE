#include "benchmarks.h"
#include "csv_export.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;

struct Config {
    double duration_seconds = 2.0;
    unsigned max_threads = std::max(1u, std::thread::hardware_concurrency());
    unsigned trials = 1;
    std::string csv_path = "results/benchmark_results.csv";
};

struct Workload {
    const char* name;
    Worker worker;
    std::size_t working_set_bytes_per_thread{};
    std::size_t bytes_per_operation{};
};

static BenchmarkResult run_benchmark(const Workload& workload,
                                     unsigned thread_count, double duration, unsigned trial) {
    std::atomic<bool> stop{false};
    std::mutex start_mutex;
    std::condition_variable start_changed;
    unsigned ready_workers = 0;
    bool started = false;
    std::exception_ptr failure;
    std::vector<std::thread> threads;
    std::vector<WorkerResult> worker_results(thread_count);
    threads.reserve(thread_count);

    const AwaitStart await_start = [&] {
        std::unique_lock<std::mutex> lock(start_mutex);
        if (++ready_workers == thread_count) start_changed.notify_all();
        start_changed.wait(lock, [&] { return started || failure; });
        return !failure;
    };
    const auto cancel = [&](std::exception_ptr error) {
        {
            std::lock_guard<std::mutex> lock(start_mutex);
            if (!failure) failure = error;
            stop.store(true, std::memory_order_relaxed);
        }
        start_changed.notify_all();
    };

    double elapsed = 0.0;
    try {
        for (unsigned i = 0; i < thread_count; ++i) {
            threads.emplace_back([&, i] {
                try {
                    const std::uint64_t seed = 0xABCDEF123456789ULL + i * 7919ULL;
                    worker_results[i] = workload.worker(await_start, stop, seed);
                } catch (...) {
                    cancel(std::current_exception());
                }
            });
        }

        std::unique_lock<std::mutex> lock(start_mutex);
        start_changed.wait(lock, [&] { return ready_workers == thread_count || failure; });
        if (!failure) {
            const auto interval = std::chrono::ceil<Clock::duration>(std::chrono::duration<double>(duration));
            const auto start = Clock::now();
            started = true;
            start_changed.notify_all();
            start_changed.wait_until(lock, start + interval, [&] { return static_cast<bool>(failure); });
            stop.store(true, std::memory_order_relaxed);
            elapsed = std::chrono::duration<double>(Clock::now() - start).count();
        }
    } catch (...) {
        cancel(std::current_exception());
    }

    for (auto& thread : threads) thread.join();
    if (failure) std::rethrow_exception(failure);

    std::uint64_t total_ops = 0;
    std::uint64_t combined_checksum = 0;
    for (const auto& result : worker_results) {
        total_ops += result.operations;
        combined_checksum += result.checksum;
    }
    const double ops_per_second = elapsed > 0.0 ? static_cast<double>(total_ops) / elapsed : 0.0;
    return {workload.name, thread_count, elapsed, total_ops, ops_per_second, combined_checksum,
            workload.working_set_bytes_per_thread, ops_per_second * workload.bytes_per_operation, trial};
}

static void print_result(const BenchmarkResult& r) {
    std::cout << std::left << std::setw(13) << r.workload
              << " | threads " << std::setw(3) << r.threads
              << " | " << std::fixed << std::setprecision(2) << r.seconds << " s"
              << " | " << std::setprecision(0) << r.ops_per_second << " ops/s"
              << " | checksum " << r.checksum;
    if (r.working_set_bytes_per_thread != 0) {
        std::cout << " | " << r.bytes_per_second << " B/s"
                  << " | " << r.working_set_bytes_per_thread << " B/thread";
    }
    std::cout << '\n';
}

static void print_usage(const char* exe) {
    std::cout << "Usage: " << exe << " [--duration SECONDS] [--max-threads N] [--trials N] [--csv FILE]\n"
              << "Example: " << exe << " --duration 3 --max-threads 8 --csv results/run1.csv\n";
}

int main(int argc, char* argv[]) {
    Config config;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { print_usage(argv[0]); return 0; }
        if (i + 1 >= argc) { print_usage(argv[0]); return 1; }
        const std::string value = argv[++i];
        try {
            if (arg == "--duration") config.duration_seconds = std::stod(value);
            else if (arg == "--max-threads") config.max_threads = static_cast<unsigned>(std::stoul(value));
            else if (arg == "--trials") config.trials = static_cast<unsigned>(std::stoul(value));
            else if (arg == "--csv") config.csv_path = value;
            else { std::cerr << "Unknown option: " << arg << '\n'; print_usage(argv[0]); return 1; }
        } catch (...) {
            std::cerr << "Invalid value for " << arg << ": " << value << '\n';
            return 1;
        }
    }

    if (config.duration_seconds <= 0.0 || config.duration_seconds > 3600.0 ||
        config.max_threads == 0 || config.max_threads > 1024 || config.trials == 0 || config.trials > 100) {
        std::cerr << "Duration must be in (0, 3600] seconds, max threads in [1, 1024], and trials in [1, 100].\n";
        return 1;
    }

    const Workload workloads[] = {
        {"Integer", integer_worker},
        {"Floating", floating_worker},
        {"Memory", memory_worker, memory_working_set_bytes, memory_bytes_per_operation},
        {"Prime", prime_worker}
    };

    std::cout << "Multithreaded CPU Performance Benchmarking Engine\n"
              << "Duration per trial: " << config.duration_seconds << " seconds\n"
              << "Thread counts: 1 to " << config.max_threads << "\n"
              << "Trials per workload and thread count: " << config.trials << "\n"
              << "Note: close heavy background applications for more repeatable results.\n\n";

    std::vector<BenchmarkResult> results;
    try {
        std::vector<double> rates(config.trials);
        for (const auto& workload : workloads) {
            std::cout << "== " << workload.name << " workload ==\n";
            for (unsigned n = 1; n <= config.max_threads; ++n) {
                for (unsigned trial = 1; trial <= config.trials; ++trial) {
                    results.push_back(run_benchmark(workload, n, config.duration_seconds, trial));
                    rates[trial - 1] = results.back().ops_per_second;
                }
                if (config.trials == 1) {
                    print_result(results.back());
                } else {
                    std::sort(rates.begin(), rates.end());
                    const double median = (rates[(config.trials - 1) / 2] + rates[config.trials / 2]) / 2.0;
                    std::cout << std::left << std::setw(13) << workload.name
                              << " | threads " << std::setw(3) << n
                              << " | median " << std::fixed << std::setprecision(0) << median << " ops/s";
                    if (workload.bytes_per_operation != 0) {
                        std::cout << " | " << median * workload.bytes_per_operation << " B/s"
                                  << " | " << workload.working_set_bytes_per_thread << " B/thread";
                    }
                    std::cout << '\n';
                }
            }
            std::cout << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }

    write_csv(config.csv_path, results);
    std::cout << "Benchmark complete. Higher ops/s means more work completed per second\n"
              << "for that workload; compare only like-for-like runs on the same settings.\n";
    return 0;
}


