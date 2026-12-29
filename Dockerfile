
FROM node:22-bookworm-slim

# Install C++ compiler and build tools
RUN apt-get update && apt-get install -y \
    g++ \
    cmake \
    make \
    && rm -rf /var/lib/apt/lists/*

# Set project directory
WORKDIR /app

# Copy project files
COPY . .

# Compile the C++17 engine
RUN g++ -std=c++17 -O3 -Wall -Wextra -pthread \
    -Iinclude \
    src/main.cpp \
    -o /app/PulseStream

# Install backend dependencies
WORKDIR /app/server
RUN npm install --omit=dev

# Configure engine path
ENV PULSESTREAM_ENGINE=/app/PulseStream

# Start the API
EXPOSE 5000
CMD ["node", "index.js"]
