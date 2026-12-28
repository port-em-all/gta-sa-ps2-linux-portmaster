# Build environment for the aarch64 OpenGL ES 2 build of reSA (arm64 host or Docker on Apple Silicon).
# Debian 12: glibc 2.36 (the handhelds have 2.38+), clang 14, SDL2 2.26, libvorbis 1.3.7.
FROM --platform=linux/arm64 debian:12
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      clang lld cmake ninja-build pkgconf git python3 ca-certificates curl zip file binutils patchelf \
      libsdl2-dev libegl1-mesa-dev libgles2-mesa-dev libopenal-dev libvorbis-dev libogg-dev \
      libgl1-mesa-dri libegl-mesa0 libgles2 xvfb x11-utils && \
    rm -rf /var/lib/apt/lists/*
# OpenAL Soft 1.23.1: Debian 12 ships 1.19, the build wants >= 1.21 (AL_SOFT_callback_buffer). The handheld's
# libopenal.so.1 is 1.22, ABI-compatible; the binary only records SONAME libopenal.so.1.
RUN curl -fsSL https://github.com/kcat/openal-soft/archive/refs/tags/1.23.1.tar.gz -o /tmp/oal.tar.gz && \
    mkdir /tmp/oal && tar xzf /tmp/oal.tar.gz -C /tmp/oal --strip-components=1 && cd /tmp/oal && \
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
      -DALSOFT_BACKEND_PULSE=OFF -DALSOFT_BACKEND_PIPEWIRE=OFF -DALSOFT_BACKEND_WAVE=OFF \
      -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_INSTALL_CONFIG=OFF \
      -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ && \
    cmake --build build -j && cmake --install build && rm -rf /tmp/oal /tmp/oal.tar.gz
ENV PKG_CONFIG_PATH=/usr/local/lib/pkgconfig
WORKDIR /work
