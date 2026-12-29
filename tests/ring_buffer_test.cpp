
#include <iostream>
#include <cstdlib>
#include <cstdint>

#include "ring_buffer.hpp"

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

// TEST 1: Basic push and pop
void test_basic_push_pop() {
    RingBuffer<8> queue;

    TelemetryPacket input{};
    TelemetryPacket output{};

    input.sensor_id = 101;
    input.value = 25.5;

    check(queue.push(input), "Basic push failed");
    check(queue.pop(output), "Basic pop failed");

    check(output.sensor_id == 101, "Sensor ID mismatch");
    check(output.value == 25.5, "Packet value mismatch");

    std::cout << "[PASS] Basic push and pop\n";
}

// TEST 2: Empty buffer
void test_empty_buffer() {
    RingBuffer<8> queue;

    TelemetryPacket packet{};

    check(!queue.pop(packet), "Empty buffer should reject pop");

    std::cout << "[PASS] Empty buffer detection\n";
}

// TEST 3: Full buffer
void test_full_buffer() {
    RingBuffer<8> queue;

    TelemetryPacket packet{};

    for (int i = 0; i < 7; i++) {
        packet.sequence_number = i + 1;
        check(queue.push(packet), "Push failed before buffer was full");
    }

    check(!queue.push(packet), "Full buffer should reject push");

    std::cout << "[PASS] Full buffer detection\n";
}

// TEST 4: FIFO ordering
void test_fifo_order() {
    RingBuffer<8> queue;

    TelemetryPacket input{};
    TelemetryPacket output{};

    for (int i = 1; i <= 5; i++) {
        input.sequence_number = i;
        check(queue.push(input), "FIFO test push failed");
    }

    for (int i = 1; i <= 5; i++) {
        check(queue.pop(output), "FIFO test pop failed");

        check(output.sequence_number == static_cast<std::uint32_t>(i),
              "FIFO ordering incorrect");
    }

    std::cout << "[PASS] FIFO ordering\n";
}

// TEST 5: Circular buffer wraparound
void test_wraparound() {
    RingBuffer<8> queue;

    TelemetryPacket input{};
    TelemetryPacket output{};

    for (int i = 1; i <= 7; i++) {
        input.sequence_number = i;
        check(queue.push(input), "Initial wraparound push failed");
    }

    for (int i = 1; i <= 4; i++) {
        check(queue.pop(output), "Initial wraparound pop failed");

        check(output.sequence_number == static_cast<std::uint32_t>(i),
              "Initial wraparound order incorrect");
    }

    for (int i = 8; i <= 11; i++) {
        input.sequence_number = i;
        check(queue.push(input), "Wraparound insertion failed");
    }

    for (int i = 5; i <= 11; i++) {
        check(queue.pop(output), "Wraparound retrieval failed");

        check(output.sequence_number == static_cast<std::uint32_t>(i),
              "Wraparound FIFO order incorrect");
    }

    check(!queue.pop(output), "Buffer should be empty after wraparound test");

    std::cout << "[PASS] Circular buffer wraparound\n";
}

int main() {
    std::cout << "\n========== RING BUFFER UNIT TESTS ==========\n";

    test_basic_push_pop();
    test_empty_buffer();
    test_full_buffer();
    test_fifo_order();
    test_wraparound();

    std::cout << "\nAll ring buffer tests passed!\n";
    std::cout << "============================================\n";

    return 0;
}
