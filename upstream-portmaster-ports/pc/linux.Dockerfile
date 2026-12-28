# What the Linux packages of GTA III, Vice City and San Andreas are built in: Debian 13, so that the programs run on
# systems with glibc 2.38 or newer. The -dev packages of the third part are for SDL and OpenAL: they find the system's
# window, sound and input libraries when they start and need none of them
FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates curl git patch xz-utils bzip2 cmake ninja-build python3 pkgconf \
	g++ clang lld llvm libvulkan-dev glslang-dev spirv-tools \
	libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev \
	libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev \
	libwayland-dev wayland-protocols libdecor-0-dev libdrm-dev libgbm-dev libegl-dev libudev-dev libdbus-1-dev \
	libasound2-dev libpulse-dev libpipewire-0.3-dev && rm -rf /var/lib/apt/lists/*
