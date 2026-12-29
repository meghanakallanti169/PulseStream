# PulseStream

### High-Performance Multithreaded Telemetry Ingestion and Anomaly Detection Engine

PulseStream is a high-performance C++17 telemetry processing system designed to demonstrate efficient producer-consumer communication, lock-free data structures, multithreading, and real-time anomaly detection.

The project implements a Single-Producer Single-Consumer (SPSC) lock-free ring buffer to efficiently transfer telemetry packets between concurrent threads. It also includes rolling-window statistical anomaly detection, sequence-gap tracking, and performance benchmarking.

---

## Key Features

- **Lock-Free SPSC Ring Buffer:** Fixed-size circular buffer using atomic operations and acquire-release memory ordering.
- **Multithreaded Architecture:** Independent producer and consumer threads for concurrent telemetry processing.
- **Telemetry Simulation:** Generates Gaussian-distributed sensor readings with injected anomalies.
- **Anomaly Detection:** Rolling-window Z-score detection to identify unusual sensor readings.
- **Sequence-Gap Detection:** Identifies missing telemetry sequence numbers between received packets.
- **Performance Benchmarking:** Measures throughput, latency, and failed push attempts.
- **Statistical Analysis:** Calculates average, median, minimum, maximum, and standard deviation.
- **Automated Testing:** Includes functional ring buffer tests and multithreaded stress testing.
- **CSV Export:** Stores raw benchmark measurements for further analysis.
- **Benchmark Visualization:** Generates throughput comparison graphs using Python and Matplotlib.

---

## System Architecture

```text
             TELEMETRY PRODUCER
                     |
                     |
          Generate Sensor Packets
                     |
                     v
          +----------------------+
          |    SPSC RING BUFFER  |
          |                      |
          |  Fixed-size Storage  |
          |  Atomic Head / Tail  |
          |  Lock-Free Transfer  |
          +----------------------+
                     |
                     |
                     v
             TELEMETRY CONSUMER
                     |
          +----------+-----------+
          |                      |
          v                      v
     Anomaly Detection     Sequence-Gap
      (Z-Score)             Detection
          |                      |
          +----------+-----------+
                     |
                     v
              METRICS ENGINE
                     |
          +----------+-----------+
          |                      |
          v                      v
      Performance             Detection
       Metrics                Metrics
          |
          v
       CSV / CLI
```

---

## Project Structure

```text
PulseStream/
│
├── include/
│   ├── telemetry_packet.hpp
│   ├── ring_buffer.hpp
│   ├── producer.hpp
│   ├── consumer.hpp
│   └── benchmark.hpp
│
├── src/
│   └── main.cpp
│
├── tests/
│   ├── ring_buffer_test.cpp
│   └── ring_buffer_stress_test.cpp
│
├── benchmarks/
│   ├── ring_buffer_results.csv
│   └── ring_buffer_throughput.png
│
├── scripts/
│   └── plot_benchmark.py
│
├── CMakeLists.txt
└── README.md
```

---

## Technologies Used

| Technology | Purpose |
|---|---|
| C++17 | Core implementation |
| STL | Data structures and utilities |
| std::atomic | Thread-safe synchronization |
| std::thread | Concurrent producer-consumer execution |
| CMake | Build configuration |
| MinGW GCC | C++ compiler |
| Python | Benchmark visualization |
| Matplotlib | Graph generation |
| CSV | Benchmark data storage |

---

## Core Implementation

### 1. Telemetry Packet

Each telemetry packet is designed to occupy exactly 32 bytes.

It contains:

- Timestamp
- Sensor ID
- Sequence number
- Sensor reading
- Anomaly ground-truth flag

### 2. Lock-Free Ring Buffer

The SPSC ring buffer uses:

- Fixed-size circular storage
- Power-of-two capacity
- Bitwise masking for index wrapping
- Atomic head and tail indices
- Cache-line alignment
- Acquire-release memory ordering

One slot is reserved to distinguish full and empty states.

### 3. Anomaly Detection

PulseStream uses a rolling-window Z-score approach.

The Z-score is calculated as:

\[
Z = \frac{|x-\mu|}{\sigma}
\]

Where:

- \(x\) = Current sensor reading
- \(\mu\) = Rolling-window mean
- \(\sigma\) = Rolling-window standard deviation

A reading is flagged when its Z-score exceeds the configured threshold of 3.0.

### 4. Detection Evaluation

The anomaly detection system tracks:

- True Positives
- False Positives
- False Negatives
- True Negatives

It calculates:

**Precision**

\[
Precision = \frac{TP}{TP+FP}
\]

**Recall**

\[
Recall = \frac{TP}{TP+FN}
\]

**F1 Score**

\[
F1 = 2 \times \frac{Precision \times Recall}{Precision+Recall}
\]

---

## Performance Benchmarking

The ring buffer stress benchmark evaluates four capacities using concurrent producer and consumer threads.

### Benchmark Configuration

| Parameter | Value |
|---|---:|
| Packets per measured run | 1,000,000 |
| Warm-up runs per capacity | 2 |
| Measured runs per capacity | 8 |
| Capacities tested | 1,024, 4,096, 16,384, 65,536 |
| Total measured runs | 32 |

The execution order is rotated between measurement rounds to reduce systematic ordering bias.

### Benchmark Results

| Ring Buffer Capacity | Average Throughput | Median Throughput | Standard Deviation |
|---:|---:|---:|---:|
| 1,024 | 27.39 M/s | 26.63 M/s | 4.80 M/s |
| 4,096 | 28.72 M/s | 29.34 M/s | 7.30 M/s |
| 16,384 | 27.12 M/s | 29.99 M/s | 7.15 M/s |
| 65,536 | 27.73 M/s | 23.78 M/s | 11.08 M/s |

### Throughput Visualization

![PulseStream Ring Buffer Throughput](benchmarks/ring_buffer_throughput.png)

### Benchmark Observations

- Capacity 4,096 achieved the highest average throughput in this experiment.
- Capacity 1,024 showed the lowest throughput standard deviation.
- Capacity 65,536 recorded zero failed push attempts across all eight measured runs.
- Throughput varies across runs due to operating-system scheduling and other system-level factors.

These results represent a ring-buffer transfer microbenchmark, not the complete telemetry processing pipeline.

---

## Build and