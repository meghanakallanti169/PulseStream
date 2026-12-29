
#include <iostream>
#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstdint>

#include "telemetry_packet.hpp"
#include "ring_buffer.hpp"
#include "producer.hpp"
#include "consumer.hpp"
#include "benchmark.hpp"

int main() {

    // ---------------- INITIALIZATION ----------------

    auto buffer = std::make_unique<RingBuffer<65536>>();

    TelemetryProducer producer;
    TelemetryConsumer consumer;
    Benchmark benchmark;

    constexpr std::uint64_t TOTAL_PACKETS = 1000000;

    std::atomic<bool> producer_done{false};

    std::atomic<std::uint64_t> produced{0};
    std::atomic<std::uint64_t> consumed{0};
    std::atomic<std::uint64_t> dropped{0};


    // ---------------- START BENCHMARK ----------------

    benchmark.start();


    // ---------------- PRODUCER THREAD ----------------

    std::thread producer_thread([&]() {

        for (std::uint64_t i = 0; i < TOTAL_PACKETS; ) {

            TelemetryPacket packet = producer.generate();

            // Record packet enqueue-attempt timestamp.
            packet.timestamp =
                static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now()
                            .time_since_epoch()
                    ).count()
                );

            // Try inserting packet into ring buffer.
            if (buffer->push(packet)) {

                ++i;
                ++produced;

            }
            else {

                // Buffer is full: packet is dropped.
                ++dropped;

            }
        }

        producer_done.store(true, std::memory_order_release);
    });


    // ---------------- CONSUMER THREAD ----------------

    std::thread consumer_thread([&]() {

        TelemetryPacket packet{};

        while (true) {

            if (buffer->pop(packet)) {

                // Current time at packet dequeue.
                const auto current_time =
                    std::chrono::steady_clock::now();

                const auto current_timestamp =
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        current_time.time_since_epoch()
                    ).count();

                // Calculate end-to-end queue latency.
                const std::uint64_t latency =
                    static_cast<std::uint64_t>(current_timestamp)
                    - packet.timestamp;

                // Store latency measurement.
                benchmark.record_latency(latency);

                // Process packet.
                consumer.process(packet);

                ++consumed;

            }
            else if (producer_done.load(std::memory_order_acquire)) {

                break;

            }
        }
    });


    // ---------------- WAIT FOR THREADS ----------------

    producer_thread.join();
    consumer_thread.join();


    // ---------------- STOP BENCHMARK ----------------

    benchmark.stop();


    // ---------------- DISPLAY RESULTS ----------------

    std::cout << "\n========== PULSESTREAM ==========\n";

    std::cout << "\n--- Packet Statistics ---\n";

    std::cout << "Packets produced: "
              << produced.load() << '\n';

    std::cout << "Packets consumed: "
              << consumed.load() << '\n';

    std::cout << "Packets dropped: "
              << dropped.load() << '\n';

    std::cout << "Sequence gaps: "
              << consumer.get_sequence_gaps() << '\n';


    // ---------------- ANOMALY DETECTION ----------------

    std::cout << "\n--- Anomaly Detection ---\n";

    std::cout << "Detected anomalies: "
              << consumer.get_detected_anomalies() << '\n';

    std::cout << "True Positives: "
              << consumer.get_true_positives() << '\n';

    std::cout << "False Positives: "
              << consumer.get_false_positives() << '\n';

    std::cout << "False Negatives: "
              << consumer.get_false_negatives() << '\n';

    std::cout << "True Negatives: "
              << consumer.get_true_negatives() << '\n';

    std::cout << "Precision: "
              << consumer.get_precision() << '\n';

    std::cout << "Recall: "
              << consumer.get_recall() << '\n';

    std::cout << "F1 Score: "
              << consumer.get_f1_score() << '\n';


    // ---------------- PERFORMANCE BENCHMARK ----------------

    std::cout << "\n--- Performance Benchmark ---\n";

    std::cout << "Total elapsed time: "
              << benchmark.get_elapsed_seconds()
              << " seconds\n";

    std::cout << "Throughput: "
              << benchmark.get_throughput(consumed.load())
              << " packets/second\n";

    std::cout << "P50 Latency: "
              << benchmark.get_p50()
              << " microseconds\n";

    std::cout << "P95 Latency: "
              << benchmark.get_p95()
              << " microseconds\n";

    std::cout << "P99 Latency: "
              << benchmark.get_p99()
              << " microseconds\n";


    std::cout << "\n================================\n";

    return 0;
}
