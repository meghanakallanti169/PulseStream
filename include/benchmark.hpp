
#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <vector>

class Benchmark {

private:

    using Clock = std::chrono::steady_clock;

    Clock::time_point start_time;
    Clock::time_point end_time;

    std::vector<double> latencies;

public:

    void start() {
        start_time = Clock::now();
    }

    void stop() {
        end_time = Clock::now();
    }

    void record_latency(std::uint64_t nanoseconds) {
        latencies.push_back(
            static_cast<double>(nanoseconds) / 1000.0
        );
    }

    double get_elapsed_seconds() const {

        return std::chrono::duration<double>(
            end_time - start_time
        ).count();
    }

    double get_throughput(std::uint64_t packets) const {

        const double elapsed = get_elapsed_seconds();

        return elapsed > 0.0
            ? packets / elapsed
            : 0.0;
    }

    double get_percentile(double percentile) const {

        if (latencies.empty()) {
            return 0.0;
        }

        std::vector<double> sorted = latencies;

        std::sort(sorted.begin(), sorted.end());

        const std::size_t index =
            static_cast<std::size_t>(
                (percentile / 100.0) * (sorted.size() - 1)
            );

        return sorted[index];
    }

    double get_p50() const {
        return get_percentile(50);
    }

    double get_p95() const {
        return get_percentile(95);
    }

    double get_p99() const {
        return get_percentile(99);
    }
};

#endif
