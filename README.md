# Multithreaded CPU Performance Benchmarking Engine (C++)

A small, cross-platform C++17 command-line project that measures how a CPU performs
under different thread counts. It runs four workloads and exports the measurements
to CSV for analysis.

## Features

- **Integer workload:** data-dependent 64-bit integer operations.
- **Floating-point workload:** repeated floating-point arithmetic.
- **Memory workload:** per-thread memory read/write activity.
- **Prime workload:** trial-division primality checks.
- **Thread scaling:** runs each workload with 1, 2, ... up to the selected maximum.
- **CSV export:** records elapsed time, operation count, throughput, and checksum.
- **Modular code:** each workload and the CSV exporter live in their own files.
- **Portable build:** CMake, C++17, and the standard threading library.

## Project structure

```text
cpu-benchmark-engine/
├── src/
│   ├── main.cpp                  # CLI parsing, benchmark runner, output
│   ├── benchmarks/
│   │   ├── integer.cpp
│   │   ├── floating_point.cpp
│   │   ├── memory.cpp
│   │   └── prime.cpp
│   └── utils/
│       └── csv_export.cpp
├── include/
│   ├── benchmarks.h              # BenchmarkResult struct and worker declarations
│   └── csv_export.h
├── results/                      # generated CSV output (contents are git-ignored)
├── tests/                        # CLI and CSV smoke test
├── CMakeLists.txt
├── README.md
└── .gitignore
```

## Requirements

- A C++17 compiler (Clang, GCC, or MSVC)
- CMake 3.16+

## Build on macOS

Install Apple's command-line tools if they are not already installed:

```bash
xcode-select --install
```

Then, from the project directory:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Run:

```bash
./build/cpu_benchmark --duration 2 --max-threads 8 --csv results/run1.csv
```

On macOS, you can use `sysctl -n hw.logicalcpu` to check the logical CPU count.
If `--max-threads` is omitted, the program uses the value reported by
`std::thread::hardware_concurrency()`, bounded to 1–1024.

## Build on Linux

```bash
sudo apt install build-essential cmake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/cpu_benchmark --duration 2 --max-threads 8 --csv results/run1.csv
```

## Build on Windows

Use a Visual Studio Developer Command Prompt with CMake available:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\cpu_benchmark.exe --duration 2 --max-threads 8 --csv results\run1.csv
```

## Tests

After building, run CTest from the build directory.

```bash
cd build
ctest -C Release --output-on-failure
```

GitHub Actions builds and runs the smoke test in Release mode on Linux, macOS,
and Windows. The test checks CSV rows, trial summaries, and failure exit codes.

## Command-line options

| Option | Meaning | Default |
|---|---|---|
| `--duration N` | Seconds per trial, greater than 0 and at most 3600 | `2` |
| `--max-threads N` | Test thread counts from 1 through N (1–1024) | Hardware concurrency |
| `--trials N` | Repeat each workload and thread count N times (1–100) | `1` |
| `--csv FILE` | Output CSV path (missing folders are created) | `results/benchmark_results.csv` |
| `--help` | Show usage | — |

Invalid arguments and CSV export failures return a nonzero exit status.

Example shorter smoke test:

```bash
./build/cpu_benchmark --duration 0.5 --max-threads 4
```

## Output

Results are printed to the console and saved to CSV with these columns:

```text
workload,threads,seconds,operations,operations_per_second,checksum,working_set_bytes_per_thread,bytes_per_second,trial
```

## Understanding the results

The console and CSV report **operations per second (ops/s)**. Compare the same
workload across thread counts to see how throughput scales. A result that stops
improving or declines at higher thread counts can indicate saturation, memory
bandwidth limits, scheduling overhead, or thermal/power constraints.

The workloads do different amounts of work per operation, so do **not** compare
the raw ops/s number between different workload types as if they were equivalent.
Use `--trials 5` to print median throughput for each workload and thread count.
The CSV keeps each trial's measurements, indexed from 1 within each group.
Close intensive background tasks and keep the machine's power mode consistent.

## Engineering notes and limitations

- Each trial creates fresh workers and waits for them to finish setup before
  releasing them together. Elapsed time measures the interval from release to
  the stop signal. Workers publish their counts and checksums after the timed loop.
- The memory test increments each element of a private 2 MiB buffer in order.
  Its throughput counts 16 logical bytes per update, an 8-byte load and an
  8-byte store. Actual memory bus traffic depends on caching. The memory columns
  are blank for the other workloads.
- The prime workload uses trial division and reports the number of primes found
  in the checksum column.
- This is an educational benchmarking project, not a replacement for established
  tools such as SPEC CPU or a carefully controlled performance lab.
- Results vary with CPU frequency scaling, thermal state, operating system,
  compiler, build flags, and background load.

## Possible extensions

- Add JSON output and charts for scaling efficiency.
- Add configurable working-set sizes and random memory access.
- Add warm-up runs and percentile reporting.
- Record CPU model, OS, compiler, and build configuration alongside results.
- Add benchmark selection flags and per-core affinity controls.
