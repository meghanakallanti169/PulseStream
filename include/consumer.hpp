
#ifndef CONSUMER_HPP
#define CONSUMER_HPP

#include <cmath>
#include <cstdint>
#include <deque>
#include <algorithm>

#include "telemetry_packet.hpp"

class TelemetryConsumer {

private:

    static constexpr std::size_t WINDOW_SIZE = 100;
    static constexpr double Z_THRESHOLD = 3.0;

    std::deque<double> window;

    long double sum = 0.0;
    long double sum_squares = 0.0;

    std::uint64_t detected_anomalies = 0;
    std::uint64_t sequence_gaps = 0;

    std::uint64_t true_positives = 0;
    std::uint64_t false_positives = 0;
    std::uint64_t false_negatives = 0;
    std::uint64_t true_negatives = 0;

    std::uint32_t last_sequence = 0;

public:

    void process(const TelemetryPacket& packet) {

        // 1. Detect sequence gaps.

        if (last_sequence != 0 &&
            packet.sequence_number > last_sequence + 1) {

            sequence_gaps +=
                packet.sequence_number - last_sequence - 1;
        }

        last_sequence = packet.sequence_number;


        // 2. Calculate rolling-window Z-score.

        bool anomaly_detected = false;

        if (window.size() >= 2) {

            const long double mean = sum / window.size();

            long double variance =
                (sum_squares / window.size()) - (mean * mean);

            variance = std::max(0.0L, variance);

            const double standard_deviation =
                std::sqrt(static_cast<double>(variance));

            if (standard_deviation > 0.0) {

                const double z_score =
                    std::abs(packet.value -
                    static_cast<double>(mean)) / standard_deviation;

                anomaly_detected = z_score > Z_THRESHOLD;
            }
        }

        if (anomaly_detected) {
            ++detected_anomalies;
        }


        // 3. Compare prediction with ground truth.

        if (anomaly_detected && packet.is_anomaly) {
            ++true_positives;
        }
        else if (anomaly_detected && !packet.is_anomaly) {
            ++false_positives;
        }
        else if (!anomaly_detected && packet.is_anomaly) {
            ++false_negatives;
        }
        else {
            ++true_negatives;
        }


        // 4. Update rolling window.

        window.push_back(packet.value);

        sum += packet.value;
        sum_squares +=
            static_cast<long double>(packet.value) * packet.value;

        if (window.size() > WINDOW_SIZE) {

            const long double oldest = window.front();

            sum -= oldest;
            sum_squares -= oldest * oldest;

            window.pop_front();
        }
    }


    std::uint64_t get_detected_anomalies() const {
        return detected_anomalies;
    }

    std::uint64_t get_sequence_gaps() const {
        return sequence_gaps;
    }

    std::uint64_t get_true_positives() const {
        return true_positives;
    }

    std::uint64_t get_false_positives() const {
        return false_positives;
    }

    std::uint64_t get_false_negatives() const {
        return false_negatives;
    }

    std::uint64_t get_true_negatives() const {
        return true_negatives;
    }

    double get_precision() const {
        const auto denominator =
            true_positives + false_positives;

        return denominator == 0 ? 0.0 :
            static_cast<double>(true_positives) / denominator;
    }

    double get_recall() const {
        const auto denominator =
            true_positives + false_negatives;

        return denominator == 0 ? 0.0 :
            static_cast<double>(true_positives) / denominator;
    }

    double get_f1_score() const {
        const double precision = get_precision();
        const double recall = get_recall();

        return (precision + recall) == 0.0 ? 0.0 :
            2.0 * precision * recall / (precision + recall);
    }
};

#endif
