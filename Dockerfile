FROM ubuntu:22.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    tclsh \
    swig \
    uuid-dev \
    python3 \
    python3-orderedmultidict \
    python3-dev \
    default-jre \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY external/my_surelint /app/external/my_surelint

# Build and install Surelog
RUN cd /app/external/my_surelint && \
    make -j$(nproc) && \
    make install PREFIX=/usr/local

# Build verihogg
COPY CMakeLists.txt Makefile /app/
COPY linter /app/linter

RUN make release

FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    libstdc++6 \
    default-jre \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /app/build/verihogg /usr/local/bin/verihogg
COPY --from=builder /usr/local/lib/libsurelog.so* /usr/local/lib/
COPY --from=builder /usr/local/lib/libuhdm.so* /usr/local/lib/
COPY --from=builder /usr/local/lib/libantlr4-runtime.so* /usr/local/lib/

RUN ldconfig

ENTRYPOINT ["verihogg"]