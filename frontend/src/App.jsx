import { useState } from "react";
import "./App.css";

const API_URL = import.meta.env.VITE_API_URL || "http://localhost:5000";

function App() {
  const [results, setResults] = useState(null);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState("");

  async function runSimulation() {
    setLoading(true);
    setError("");

    try {
      const response = await fetch(`${API_URL}/api/run`);

      if (!response.ok) {
        throw new Error("Engine execution failed.");
      }

      const data = await response.json();
      setResults(data);
    } catch (err) {
      setError(err.message || "Unable to connect to PulseStream API.");
    } finally {
      setLoading(false);
    }
  }

  const metrics = results
    ? [
        [
          "Packets Processed",
          results.packets_consumed?.toLocaleString(),
          "Telemetry",
        ],
        [
          "Throughput",
          `${(results.throughput / 1_000_000).toFixed(2)} M`,
          "Packets / sec",
        ],
        [
          "Detected Anomalies",
          results.detected_anomalies?.toLocaleString(),
          "Anomaly detection",
        ],
        [
          "Packet Drops",
          results.packets_dropped?.toLocaleString(),
          "Dropped packets",
        ],
      ]
    : [];

  return (
    <div className="app">
      <header className="navbar">
        <div className="brand">
          <div className="brand-icon">P</div>
          <span>PulseStream</span>
        </div>

        <div className="engine-status">
          <span className="status-dot" />
          C++17 ENGINE
        </div>
      </header>

      <main className="dashboard">
        <section className="hero">
          <p className="eyebrow">TELEMETRY PERFORMANCE MONITOR</p>

          <h1>
            Real-time insights.
            <br />
            <span>Engineered for speed.</span>
          </h1>

          <p className="subtitle">
            A high-performance telemetry ingestion and statistical anomaly
            detection engine built with C++17 and multithreading.
          </p>

          <button
            className="run-button"
            onClick={runSimulation}
            disabled={loading}
          >
            {loading ? "Running simulation..." : "▶  Run Simulation"}
          </button>

          <p className="simulation-note">
            Each run executes a fresh batch of 1,000,000 telemetry packets.
          </p>
        </section>

        {error && <div className="error-message">{error}</div>}

        {!results && !loading && (
          <section className="empty-state">
            <div className="empty-icon">⌁</div>
            <h2>Waiting for simulation</h2>
            <p>
              Run the C++ engine to see actual performance and anomaly metrics.
            </p>
          </section>
        )}

        {loading && (
          <section className="empty-state">
            <div className="loader" />
            <h2>Processing telemetry...</h2>
            <p>Executing the C++17 engine and collecting results.</p>
          </section>
        )}

        {results && !loading && (
          <>
            <section className="section-heading">
              <div>
                <p className="eyebrow">ENGINE PERFORMANCE</p>
                <h2>Simulation overview</h2>
              </div>

              <span className="result-tag">LATEST RUN</span>
            </section>

            <section className="metrics-grid">
              {metrics.map(([label, value, description]) => (
                <div className="metric-card" key={label}>
                  <p>{label}</p>
                  <h3>{value ?? "—"}</h3>
                  <span>{description}</span>
                </div>
              ))}
            </section>

            <section className="section-heading">
              <div>
                <p className="eyebrow">DETECTION QUALITY</p>
                <h2>Anomaly analysis</h2>
              </div>
            </section>

            <section className="analysis-grid">
              {[
                ["Precision", results.precision],
                ["Recall", results.recall],
                ["F1 Score", results.f1_score],
              ].map(([label, value]) => (
                <div className="analysis-card" key={label}>
                  <p>{label}</p>

                  <h3>{(value * 100).toFixed(2)}%</h3>

                  <div className="progress-track">
                    <div
                      className="progress-fill"
                      style={{
                        width: `${Math.min(value * 100, 100)}%`,
                      }}
                    />
                  </div>
                </div>
              ))}
            </section>

            <section className="section-heading">
              <div>
                <p className="eyebrow">EXECUTION DETAILS</p>
                <h2>Engine statistics</h2>
              </div>
            </section>

            <section className="stats-card">
              <div className="stat-row">
                <span>Packets produced</span>
                <strong>
                  {results.packets_produced?.toLocaleString()}
                </strong>
              </div>

              <div className="stat-row">
                <span>Packets consumed</span>
                <strong>
                  {results.packets_consumed?.toLocaleString()}
                </strong>
              </div>

              <div className="stat-row">
                <span>Sequence gaps</span>
                <strong>{results.sequence_gaps}</strong>
              </div>

              <div className="stat-row">
                <span>Execution time</span>
                <strong>
                  {results.elapsed_seconds?.toFixed(4)} seconds
                </strong>
              </div>

              <div className="stat-row">
                <span>P50 latency</span>
                <strong>{results.p50_latency_us?.toFixed(2)} µs</strong>
              </div>

              <div className="stat-row">
                <span>P95 latency</span>
                <strong>{results.p95_latency_us?.toFixed(2)} µs</strong>
              </div>

              <div className="stat-row">
                <span>P99 latency</span>
                <strong>{results.p99_latency_us?.toFixed(2)} µs</strong>
              </div>
            </section>

            <p className="performance-note">
              Performance measurements are environment-dependent. Cloud
              results reflect shared-container resource constraints and
              scheduling variability.
            </p>

            <section className="section-heading">
              <div>
                <p className="eyebrow">CLASSIFICATION RESULTS</p>
                <h2>Confusion matrix</h2>
              </div>
            </section>

            <section className="matrix-grid">
              {[
                ["True Positives", results.true_positives],
                ["False Positives", results.false_positives],
                ["False Negatives", results.false_negatives],
                ["True Negatives", results.true_negatives],
              ].map(([label, value]) => (
                <div className="matrix-card" key={label}>
                  <span>{label}</span>
                  <strong>{value?.toLocaleString()}</strong>
                </div>
              ))}
            </section>
          </>
        )}
      </main>

      <footer>
        <span>PulseStream · C++17 Telemetry Engine</span>
        <span>Built for performance and reliability</span>
      </footer>
    </div>
  );
}

export default App;