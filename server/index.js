
const express = require("express");
const cors = require("cors");
const { execFile } = require("child_process");
const path = require("path");

const app = express();
const PORT = process.env.PORT || 5000;

// Middleware
app.use(cors());
app.use(express.json());

// Configurable C++ engine path
// Local Windows: ../build/PulseStream.exe
// Render Linux: /app/PulseStream
const enginePath =
    process.env.PULSESTREAM_ENGINE ||
    path.resolve(__dirname, "../build/PulseStream.exe");

// Health check
app.get("/", (req, res) => {
    res.json({
        status: "PulseStream API is running",
        engine: "C++17",
        platform: process.platform
    });
});

// Run actual C++ telemetry engine
app.get("/api/run", (req, res) => {
    execFile(
        enginePath,
        ["--json"],
        {
            timeout: 30000,
            maxBuffer: 1024 * 1024
        },
        (error, stdout, stderr) => {
            if (error) {
                console.error("Engine execution failed:", error);
                console.error("Engine stderr:", stderr);

                return res.status(500).json({
                    error: "Failed to execute PulseStream engine",
                    details: error.message
                });
            }

            try {
                const results = JSON.parse(stdout);
                return res.json(results);
            } catch (parseError) {
                console.error("JSON parsing error:", parseError);

                return res.status(500).json({
                    error: "Invalid JSON returned by C++ engine"
                });
            }
        }
    );
});

// Handle unknown routes
app.use((req, res) => {
    res.status(404).json({
        error: "Route not found"
    });
});

// Start server
app.listen(PORT, "0.0.0.0", () => {
    console.log(`PulseStream API running on port ${PORT}`);
});
