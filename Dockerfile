# FlyThings cross toolchain is an x86-64 Linux ELF.
# Build in an amd64 container (emulated on Apple Silicon).
# Sources, toolchain and packages are bind-mounted at run time.
FROM --platform=linux/amd64 debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        make \
        findutils \
        libboost-dev \
        file \
        binutils \
    && rm -rf /var/lib/apt/lists/*

# base-utility needs header-only Boost. Isolate boost/ so host libc
# headers do not leak into the ARM cross compile.
RUN mkdir -p /opt/boost && cp -r /usr/include/boost /opt/boost/

WORKDIR /work
