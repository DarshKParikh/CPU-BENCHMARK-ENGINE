#include "csv_export.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

bool write_csv(const std::string& path, const std::vector<BenchmarkResult>& results) {
    namespace fs = std::filesystem;

    const fs::path file(path);
    if (file.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(file.parent_path(), ec);
        if (ec) {
            std::cerr << "Could not create CSV directory for " << path << ": " << ec.message() << '\n';
            return false;
        }
    }

    std::ofstream out(file);
    if (!out) {
        std::cerr << "Could not open CSV file: " << path << '\n';
        return false;
    }
    out << "workload,threads,seconds,operations,operations_per_second,checksum,working_set_bytes_per_thread,bytes_per_second,trial\n";
    for (const auto& r : results) {
        out << r.workload << ',' << r.threads << ',' << std::setprecision(10) << r.seconds
            << ',' << r.operations << ',' << r.ops_per_second << ',' << r.checksum << ',';
        if (r.working_set_bytes_per_thread != 0) {
            out << r.working_set_bytes_per_thread << ',' << r.bytes_per_second;
        } else {
            out << ',';
        }
        out << ',' << r.trial << '\n';
    }
    out.close();
    if (!out) {
        std::cerr << "Could not finish writing CSV file: " << path << '\n';
        return false;
    }
    std::cout << "\nCSV results saved to: " << path << '\n';
    return true;
}
