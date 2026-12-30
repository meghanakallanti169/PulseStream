
import { useState } from "react";
import "./App.css";

const API_URL = import.meta.env.VITE_API_URL || "http://localhost:5000";

function TelemetryChart({ samples = [] }) {
  const width = 900;
  const height = 300;
  const padding = { top: 25, right: 25, bottom: 35, left: 45 };

  if (!samples.length) {
    return (
      <div className="stats-card">
        Telemetry samples are not available for this simulation.
      </div>
    );
  }

  const values = samples.map((sample) => sample.value);
  const minValue = Math.min(...values, 50);
  const maxValue = Math.max(...values, 50);
  const range = Math.max(maxValue - minValue, 1);
  const yMin = minValue - range * 0.15;
  const yMax = maxValue + range * 0.15;

  const chartWidth = width - padding.left - padding.right;
  const chartHeight = height - padding.top - padding.bottom;

  const getX = (index) =>
    padding.left + (index / Math.max(samples.length - 1, 1)) * chartWidth;

  const getY = (value) =>
    padding.top + ((yMax - value) / (yMax - yMin)) * chartHeight;

  const points = samples
    .map((sample, index) => `${getX(index)},${getY(sample.value)}`)
    .join(" ");

  const baselineY = getY(50);
  const anomalySamples = samples.filter(
    (sample) => sample.anomaly_detected
  );

  return (
    <section className="stats-card" style={{ padding: "20px" }}>
      <div
        style={{
          display: "flex",
          justifyContent: "space-between",
          flexWrap: "wrap",
          gap: "12px",
          marginBottom: "18px",
        }}
      >
        <div>
          <p style={{ margin: 0, fontWeight: 600 }}>
            Sensor telemetry waveform
          </p>
          <span style={{ fontSize: "12px", opacity: 0.65 }}>
            Actual readings sampled from the C++ engine
          </span>
        </div>

        <div style={{ fontSize: "12px", opacity: 0.75 }}>
          {samples.length} samples · {anomalySamples.length} flagged
        </div>
      </div>

      <div style={{ width: "100%", overflow: "hidden" }}>
        <svg
          viewBox={`0 0 ${width} ${height}`}
          role="img"
          aria-label="Telemetry waveform showing sensor readings and detected anomalies"
          style={{ width: "100%", height: "auto", display: "block" }}
        >
          {[0, 0.25, 0.5, 0.75, 1].map((fraction) => {
            const y = padding.top + fraction * chartHeight;

            return (
              <g key={fraction}>
                <line
                  x1={padding.left}
                  y1={y}
                  x2={width - padding.right}
                  y2={y}
                  stroke="currentColor"
                  opacity="0.10"
                  strokeDasharray="4 5"
                />
                <text
                  x={padding.left - 10}
                  y={y + 4}
                  textAnchor="end"
                  fontSize="11"
                  fill="currentColor"
                  opacity="0.65"
                >
                  {(yMax - fraction * (yMax - yMin)).toFixed(0)}
                </text>
              </g>
            );
          })}

          <line
            x1={padding.left}
            y1={baselineY}
            x2={width - padding.right}
            y2={baselineY}
            stroke="#8A9696"
            strokeDasharray="6 5"
            opacity="0.8"
          />

          <text
            x={width - padding.right}
            y={baselineY - 8}
            textAnchor="end"
            fontSize="11"
            fill="currentColor"
            opacity="0.7"
          >
            Baseline 50
          </text>

          <polyline
            points={points}
            fill="none"
            stroke="#0D7377"
            strokeWidth="2"
            strokeLinejoin="round"
            strokeLinecap="round"
          />

          {samples.map((sample, index) => (
            <circle
              key={sample.sequence_number}
              cx={getX(index)}
              cy={getY(sample.value)}
              r={sample.anomaly_detected ? 5 : 2}
              fill={sample.anomaly_detected ? "#D9381E" : "#0D7377"}
              stroke={sample.anomaly_detected ? "#D9381E" : "none"}
              strokeWidth="1"
            >
              <title>
                Sequence: {sample.sequence_number}
                {" | "}Reading: {sample.value.toFixed(2)}
                {" | "}Detector:{" "}
                {sample.anomaly_detected ? "Anomaly" : "Normal"}
              </title>
            </circle>
          ))}

          <text
            x={padding.left}
            y={height - 8}
            fontSize="11"
            fill="currentColor"
            opacity="0.65"
          >
            First sample
          </text>

          <text
            x={width - padding.right}
            y={height - 8}
            textAnchor="end"
            fontSize="11"
            fill="currentColor"
            opacity="0.65"
          >
            Last sample
          </text>
        </svg>
      </div>

      <div
        style={{
          display: "flex",
          gap: "22px",
          flexWrap: "wrap",
          marginTop: "14px",
          fontSize: "12px",
        }}
      >
        <span>
          <span style={{ color: "#0D7377" }}>●</span> Normal telemetry
        </span>
        <span>
          <span style={{ color: "#D9381E" }}>●</span> Detected anomaly
        </span>
        <span>
          <span style={{ color: "#8A9696" }}>┄</span> Baseline
        </span>
      </div>
    </section>
  );
}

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
            {loading ? "Running simulation..." : "▶ Run Simulation"}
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

            {/* ACTUAL C++ TELEMETRY SAMPLES */}
            <section className="section-heading">
              <div>
                <p className="eyebrow">LIVE DATA VISUALIZATION</p>
                <h2>Telemetry stream & spike plot</h2>
              </div>
            </section>

            <TelemetryChart samples={results.telemetry_samples} />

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
