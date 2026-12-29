
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <vector>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <filesystem>

#include "ring_buffer.hpp"

constexpr std::uint64_t TOTAL_PACKETS = 1000000;
constexpr int WARMUP_RUNS = 2;
constexpr int MEASURED_RUNS = 8;

struct BenchmarkResult {
    int capacity;
    int round;
    double throughput;
    std::uint64_t failed_attempts;
};

// One benchmark execution
template <std::size_t Capacity>
BenchmarkResult run_once(int round) {

    auto buffer = std::make_unique<RingBuffer<Capacity>>();

    std::atomic<bool> producer_done{false};
    std::atomic<std::uint64_t> consumed{0};

    // Written only by the producer thread.
    std::uint64_t failed_push_attempts = 0;

    const auto start_time = std::chrono::steady_clock::now();

    // PRODUCER THREAD
    std::thread producer([&]() {

        for (std::uint64_t i = 0; i < TOTAL_PACKETS;) {

            TelemetryPacket packet{};

            packet.sequence_number =
                static_cast<std::uint32_t>(i + 1);

            packet.value = 50.0;

            if (buffer->push(packet)) {
                ++i;
            }
            else {
                ++failed_push_attempts;
            }
        }

        producer_done.store(true, std::memory_order_release);
    });

    // CONSUMER THREAD
    std::thread consumer([&]() {

        TelemetryPacket packet{};
        std::uint64_t local_consumed = 0;

        while (true) {

            if (buffer->pop(packet)) {
                ++local_consumed;
            }
            else if (producer_done.load(std::memory_order_acquire)) {
                break;
            }
        }

        consumed.store(local_consumed, std::memory_order_relaxed);
    });

    producer.join();
    consumer.join();

    const auto end_time = std::chrono::steady_clock::now();

    const double elapsed =
        std::chrono::duration<double>(
            end_time - start_time
        ).count();

    const double throughput =
        elapsed > 0.0
        ? consumed.load() / elapsed
        : 0.0;

    return {
        static_cast<int>(Capacity),
        round,
        throughput,
        failed_push_attempts
    };
}

// Dispatch the requested capacity
BenchmarkResult execute_capacity(int capacity, int round) {

    switch (capacity) {

        case 1024:
            return run_once<1024>(round);

        case 4096:
            return run_once<4096>(round);

        case 16384:
            return run_once<16384>(round);

        case 65536:
            return run_once<65536>(round);

        default:
            return {};
    }
}

// Store all benchmark measurements
void save_csv(const std::vector<BenchmarkResult>& results) {

    std::filesystem::create_directories("benchmarks");

    std::ofstream file("benchmarks/ring_buffer_results.csv");

    if (!file.is_open()) {
        std::cerr << "Error: Could not create CSV file.\n";
        return;
    }

    file << "Capacity,Round,Throughput_Packets_Per_Second,"
         << "Failed_Push_Attempts\n";

    for (const auto& result : results) {

        file << result.capacity << ','
             << result.round << ','
             << std::fixed << std::setprecision(2)
             << result.throughput << ','
             << result.failed_attempts << '\n';
    }

    file.close();

    std::cout << "\nCSV saved to: "
              << "benchmarks/ring_buffer_results.csv\n";
}

// Calculate and display statistics
void display_summary(
    const std::vector<BenchmarkResult>& results,
    int capacity
) {

    std::vector<double> throughputs;
    std::vector<double> failed_attempts;

    for (const auto& result : results) {

        if (result.capacity == capacity) {

            throughputs.push_back(result.throughput);

            failed_attempts.push_back(
                static_cast<double>(result.failed_attempts)
            );
        }
    }

    if (throughputs.empty()) {
        return;
    }

    const double average =
        std::accumulate(
            throughputs.begin(),
            throughputs.end(),
            0.0
        ) / throughputs.size();

    std::sort(throughputs.begin(), throughputs.end());

    const double median =
        throughputs[throughputs.size() / 2];

    const double minimum = throughputs.front();
    const double maximum = throughputs.back();

    double squared_difference_sum = 0.0;

    for (double value : throughputs) {

        const double difference = value - average;

        squared_difference_sum += difference * difference;
    }

    const double standard_deviation =
        std::sqrt(
            squared_difference_sum / throughputs.size()
        );

    const double average_failed =
        std::accumulate(
            failed_attempts.begin(),
            failed_attempts.end(),
            0.0
        ) / failed_attempts.size();

    std::cout << "\nCapacity: " << capacity << '\n';

    std::cout << "Average Throughput: "
              << average / 1000000.0 << " M/s\n";

    std::cout << "Median Throughput: "
              << median / 1000000.0 << " M/s\n";

    std::cout << "Minimum Throughput: "
              << minimum / 1000000.0 << " M/s\n";

    std::cout << "Maximum Throughput: "
              << maximum / 1000000.0 << " M/s\n";

    std::cout << "Standard Deviation: "
              << standard_deviation / 1000000.0 << " M/s\n";

    std::cout << "Average Failed Push Attempts: "
              << average_failed << '\n';
}

int main() {

    const std::vector<int> capacities = {
        1024, 4096, 16384, 65536
    };

    std::vector<BenchmarkResult> results;

    std::cout << "\n========== PULSESTREAM INTERLEAVED BENCHMARK ==========\n";

    std::cout << "Packets per run: " << TOTAL_PACKETS << '\n';
    std::cout << "Warm-up runs per capacity: " << WARMUP_RUNS << '\n';
    std::cout << "Measured runs per capacity: " << MEASURED_RUNS << '\n';

    // ---------------- WARM-UP PHASE ----------------

    std::cout << "\n========== WARM-UP PHASE ==========\n";

    for (int round = 0; round < WARMUP_RUNS; round++) {

        std::cout << "\nWarm-up round " << round + 1 << '\n';

        for (int i = 0; i < static_cast<int>(capacities.size()); i++) {

            int index =
                (i + round) % capacities.size();

            int capacity = capacities[index];

            execute_capacity(capacity, 0);

            std::cout << "Capacity "
                      << capacity
                      << " warm-up completed\n";
        }
    }

    // ---------------- MEASUREMENT PHASE ----------------

    std::cout << "\n========== MEASUREMENT PHASE ==========\n";

    for (int round = 0; round < MEASURED_RUNS; round++) {

        std::cout << "\n--- Measurement Round "
                  << round + 1 << " ---\n";

        // Rotate capacity order in every round.
        for (int i = 0; i < static_cast<int>(capacities.size()); i++) {

            int index =
                (i + round) % capacities.size();

            int capacity = capacities[index];

            BenchmarkResult result =
                execute_capacity(capacity, round + 1);

            results.push_back(result);

            std::cout << "Capacity: " << capacity
                      << " | Throughput: "
                      << std::fixed << std::setprecision(2)
                      << result.throughput / 1000000.0
                      << " M/s"
                      << " | Failed attempts: "
                      << result.failed_attempts
                      << '\n';
        }
    }

    // ---------------- FINAL SUMMARY ----------------

    std::cout << "\n========== FINAL BENCHMARK SUMMARY ==========\n";

    for (int capacity : capacities) {
        display_summary(results, capacity);
    }

    // ---------------- CSV EXPORT ----------------

    save_csv(results);

    std::cout << "\n========== BENCHMARK COMPLETE ==========\n";

    return 0;
}
