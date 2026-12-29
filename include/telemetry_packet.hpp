
#ifndef TELEMETRY_PACKET_HPP
#define TELEMETRY_PACKET_HPP

#include <cstdint>

struct TelemetryPacket {
    std::uint64_t timestamp;        // 8 bytes
    std::uint32_t sensor_id;        // 4 bytes
    std::uint32_t sequence_number;  // 4 bytes
    double value;                   // 8 bytes
    bool is_anomaly;                // 1 byte
    std::uint8_t padding[7];        // 7 bytes
};

static_assert(sizeof(TelemetryPacket) == 32,
              "TelemetryPacket must be exactly 32 bytes");

#endif
