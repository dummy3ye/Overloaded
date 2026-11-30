FROM mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install --no-install-recommends -y \
        libasound2-dev \
        clang-format \
        clang-tidy \
        clangd \
        libgl1-mesa-dev \
        libx11-dev \
        libxcursor-dev \
        libxext-dev \
        libxi-dev \
        libxinerama-dev \
        libxrandr-dev \
        pre-commit \
    && rm -rf /var/lib/apt/lists/*
