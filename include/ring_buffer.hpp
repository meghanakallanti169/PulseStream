#ifndef RING_BUFFER_HPP
#define RING_BUFFER_HPP

#include <array>
#include <atomic>
#include <cstddef>
#include "telemetry_packet.hpp"

template <std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity > 1 && (Capacity & (Capacity - 1)) == 0,
                  "Capacity must be a power of two");

private:
    std::array<TelemetryPacket, Capacity> buffer{};

    alignas(64) std::atomic<std::size_t> head{0};
    alignas(64) std::atomic<std::size_t> tail{0};

public:
    bool push(const TelemetryPacket& packet) {
        const auto current_head = head.load(std::memory_order_relaxed);
        const auto next_head = (current_head + 1) & (Capacity - 1);

        if (next_head == tail.load(std::memory_order_acquire)) {
            return false;
        }

        buffer[current_head] = packet;
        head.store(next_head, std::memory_order_release);

        return true;
    }

    bool pop(TelemetryPacket& packet) {
        const auto current_tail = tail.load(std::memory_order_relaxed);

        if (current_tail == head.load(std::memory_order_acquire)) {
            return false;
        }

        packet = buffer[current_tail];

        tail.store((current_tail + 1) & (Capacity - 1),
                   std::memory_order_release);

        return true;
    }
};

#endif