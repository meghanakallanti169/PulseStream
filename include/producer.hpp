#ifndef PRODUCER_HPP
#define PRODUCER_HPP

#include <random>
#include <cstdint>
#include "telemetry_packet.hpp"

class TelemetryProducer {
private:
    std::mt19937 generator;
    std::normal_distribution<double> normal_distribution{50.0, 5.0};
    std::bernoulli_distribution anomaly_chance{0.02};

    std::uint64_t timestamp = 0;
    std::uint32_t sequence_number = 0;
    std::uint32_t sensor_id = 1;

public:
    TelemetryProducer()
        : generator(std::random_device{}()) {}

    TelemetryPacket generate() {
        TelemetryPacket packet{};

        packet.timestamp = ++timestamp;
        packet.sensor_id = sensor_id;
        packet.sequence_number = ++sequence_number;

        packet.value = normal_distribution(generator);
        packet.is_anomaly = anomaly_chance(generator);

        if (packet.is_anomaly) {
            packet.value += 40.0;
        }

        return packet;
    }
};

#endif