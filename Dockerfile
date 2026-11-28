FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    ca-certificates \
    curl \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt .
COPY src/ ./src/

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --target Server -j$(nproc)

EXPOSE 9000/udp
EXPOSE 9100/tcp

CMD ["./build/Server"]