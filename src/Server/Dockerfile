FROM ubuntu:22.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    git \
    ca-certificates \
    curl \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt .
COPY src/ ./src/

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_CLIENT=OFF && \
    cmake --build build --target Server -j$(nproc)

CMD ["./build/Server"]