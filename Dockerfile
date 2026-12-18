# Multi-arch cross-platform dev image for DiyOS (works natively on amd64 and arm64)
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV TZ=Asia/Shanghai

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        make \
        nasm \
        gcc-i686-linux-gnu \
        binutils-i686-linux-gnu \
        python3 \
        qemu-system-x86 \
        gdb \
        git \
        tzdata \
    && ln -snf /usr/share/zoneinfo/$TZ /etc/localtime \
    && echo $TZ > /etc/timezone \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
CMD ["/bin/bash"]
