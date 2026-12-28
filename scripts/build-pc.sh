#!/bin/bash
# Builds the Linux x86_64 desktop build into pc/: gta_sa, ps2disc, ps2import, libs/ (and copies the fixed files).
# Run inside the x86_64 Debian 12 environment of build/Dockerfile.pc (or any x86_64 Debian 12+ with the same
# packages). On Apple Silicon Docker runs it through amd64 emulation.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

if [[ ! -f upstream-resa/thirdparty/gtasamf/CMakeLists.txt ]]; then
  git -C upstream-resa submodule update --init --depth=1 thirdparty/gtasamf
fi

# 1. The game: GL ES 2 renderer only (no Vulkan, no librw), OpenAL audio, SDL2 window. No FFmpeg in this build.
#    -DCMAKE_SKIP_RPATH: the game bundles libvorbis in libs/ and finds SDL2/OpenAL from the system.
CC=clang CXX=clang++ cmake -S upstream-resa/port/linux -B build-x86_64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SKIP_RPATH=ON \
  -DGTASA_PORT_ARCH=x86_64 -DGTASA_PORT_VULKAN=off -DGTASA_PORT_RENDERER=gles2 \
  -DGTASA_PORT_MOVIES=null -DGTASA_PORT_USERTRACKS=null \
  -DGTASA_PORT_AUDIO=openal -DGTASA_PORT_WINDOW=sdl2
cmake --build build-x86_64 --target gta_sa

# 2. The desktop payload
mkdir -p pc
strip -o pc/gta_sa build-x86_64/gta_sa
chmod 755 pc/gta_sa pc/gtasa.sh

# ps2disc + ps2import: statically linked, with libchdr (they read the player's .chd directly) and the ps2import.cpp
# changes that expand the console's paletted textures to 32-bit for the GL ES 2 renderer.
CXX=clang++ upstream-portmaster-ports/disc/add.sh "$ROOT/pc" "$ROOT/upstream-resa/port/linux/tools/ps2import.cpp"
cp port/gtasa/sa.ini.default pc/sa.ini.default
cp port/gtasa/licenses/* pc/licenses/

mkdir -p pc/libs
for lib in libogg.so.0 libvorbis.so.0 libvorbisfile.so.3; do
  cp -L "/usr/lib/x86_64-linux-gnu/$lib" "pc/libs/$lib"
done
# OpenAL Soft 1.23.1 (the image's build: ALSA/PulseAudio through dlopen, no other audio libraries linked)
cp -L /usr/local/lib/libopenal.so.1 pc/libs/libopenal.so.1
chmod 644 pc/libs/*

echo "Built: $(file -b pc/gta_sa | cut -d, -f1-2)"
