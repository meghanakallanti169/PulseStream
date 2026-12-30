
#include <iostream>
#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstddef>
#include <iomanip>
#include <string>

#include "telemetry_packet.hpp"
#include "ring_buffer.hpp"
#include "producer.hpp"
#include "consumer.hpp"
#include "benchmark.hpp"

int main(int argc, char* argv[]) {

    const bool json_mode =
        argc > 1 && std::string(argv[1]) == "--json";

    auto buffer = std::make_unique<RingBuffer<65536>>();

    TelemetryProducer producer;
    TelemetryConsumer consumer;
    Benchmark benchmark;

    constexpr std::uint64_t TOTAL_PACKETS = 1000000;

    std::atomic<bool> producer_done{false};

    std::atomic<std::uint64_t> produced{0};
    std::atomic<std::uint64_t> consumed{0};
    std::atomic<std::uint64_t> dropped{0};

    benchmark.start();

    // Producer thread
    std::thread producer_thread([&]() {

        for (std::uint64_t i = 0; i < TOTAL_PACKETS; ) {

            TelemetryPacket packet = producer.generate();

            packet.timestamp =
                static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now().time_since_epoch()
                    ).count()
                );

            if (buffer->push(packet)) {
                ++i;
                ++produced;
            }
            else {
                ++dropped;
            }
        }

        producer_done.store(true, std::memory_order_release);
    });

    // Consumer thread
    std::thread consumer_thread([&]() {

        TelemetryPacket packet{};

        while (true) {

            if (buffer->pop(packet)) {

                const auto current_timestamp =
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now().time_since_epoch()
                    ).count();

                const std::uint64_t latency =
                    static_cast<std::uint64_t>(current_timestamp)
                    - packet.timestamp;

                benchmark.record_latency(latency);

                consumer.process(packet);

                ++consumed;
            }
            else if (producer_done.load(std::memory_order_acquire)) {
                break;
            }
        }
    });

    producer_thread.join();
    consumer_thread.join();

    benchmark.stop();

    // Collect results
    const double elapsed = benchmark.get_elapsed_seconds();

    const double throughput =
        benchmark.get_throughput(consumed.load());

    // JSON output mode
    if (json_mode) {

        std::cout << std::fixed << std::setprecision(6);

        std::cout << "{\n";

        std::cout << "  \"packets_produced\": "
                  << produced.load() << ",\n";

        std::cout << "  \"packets_consumed\": "
                  << consumed.load() << ",\n";

        std::cout << "  \"packets_dropped\": "
                  << dropped.load() << ",\n";

        std::cout << "  \"sequence_gaps\": "
                  << consumer.get_sequence_gaps() << ",\n";

        std::cout << "  \"detected_anomalies\": "
                  << consumer.get_detected_anomalies() << ",\n";

        std::cout << "  \"true_positives\": "
                  << consumer.get_true_positives() << ",\n";

        std::cout << "  \"false_positives\": "
                  << consumer.get_false_positives() << ",\n";

        std::cout << "  \"false_negatives\": "
                  << consumer.get_false_negatives() << ",\n";

        std::cout << "  \"true_negatives\": "
                  << consumer.get_true_negatives() << ",\n";

        std::cout << "  \"precision\": "
                  << consumer.get_precision() << ",\n";

        std::cout << "  \"recall\": "
                  << consumer.get_recall() << ",\n";

        std::cout << "  \"f1_score\": "
                  << consumer.get_f1_score() << ",\n";

        std::cout << "  \"elapsed_seconds\": "
                  << elapsed << ",\n";

        std::cout << "  \"throughput\": "
                  << throughput << ",\n";

        std::cout << "  \"p50_latency_us\": "
                  << benchmark.get_p50() << ",\n";

        std::cout << "  \"p95_latency_us\": "
                  << benchmark.get_p95() << ",\n";

        std::cout << "  \"p99_latency_us\": "
                  << benchmark.get_p99() << ",\n";

        // Export actual telemetry samples
        std::cout << "  \"telemetry_samples\": [\n";

        const auto& samples = consumer.get_chart_samples();

        for (std::size_t i = 0; i < samples.size(); ++i) {

            const auto& sample = samples[i];

            std::cout << "    {\n";

            std::cout << "      \"sequence_number\": "
                      << sample.sequence_number << ",\n";

            std::cout << "      \"value\": "
                      << sample.value << ",\n";

            std::cout << "      \"anomaly_detected\": "
                      << (sample.anomaly_detected ? "true" : "false")
                      << "\n";

            std::cout << "    }";

            if (i + 1 < samples.size()) {
                std::cout << ",";
            }

            std::cout << "\n";
        }

        std::cout << "  ]\n";

        std::cout << "}\n";
    }

    else {

        // Original terminal output mode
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

        std::cout << "\n--- Performance Benchmark ---\n";

        std::cout << "Total elapsed time: "
                  << elapsed << " seconds\n";

        std::cout << "Throughput: "
                  << throughput << " packets/second\n";

        std::cout << "P50 Latency: "
                  << benchmark.get_p50() << " microseconds\n";

        std::cout << "P95 Latency: "
                  << benchmark.get_p95() << " microseconds\n";

        std::cout << "P99 Latency: "
                  << benchmark.get_p99() << " microseconds\n";
    }

    return 0;
}
