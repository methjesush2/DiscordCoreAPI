FROM ubuntu:22.04

# Avoid interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install system dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libssl-dev \
    libopus-dev \
    libsodium-dev \
    libcurl4-openssl-dev \
    curl \
    wget \
    unzip \
    && rm -rf /var/lib/apt/lists/*

# Create application user
RUN useradd --create-home --shell /bin/bash app

# Set working directory
WORKDIR /app

# Copy source code
COPY --chown=app:app . .

# Install vcpkg and dependencies
RUN git clone https://github.com/Microsoft/vcpkg.git /opt/vcpkg && \
    /opt/vcpkg/bootstrap-vcpkg.sh && \
    /opt/vcpkg/vcpkg integrate install && \
    /opt/vcpkg/vcpkg install discordcoreapi:x64-linux openssl:x64-linux opus:x64-linux libsodium:x64-linux curl:x64-linux

# Build the application
RUN mkdir -p build && \
    cd build && \
    cmake .. -DCMAKE_TOOLCHAIN_FILE=/opt/vcpkg/scripts/buildsystems/vcpkg.cmake -DCMAKE_BUILD_TYPE=Release && \
    cmake --build . --config Release

# Create necessary directories
RUN mkdir -p data/audio data/transcriptions logs && \
    chown -R app:app data logs

# Switch to application user
USER app

# Expose web interface port
EXPOSE 12000

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD curl -f http://localhost:12000/api/health || exit 1

# Run the application
CMD ["./build/DiscordVoiceRecorder", "--config", "config/config.json"]