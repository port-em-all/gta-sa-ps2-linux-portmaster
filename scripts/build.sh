#!/bin/bash
# Builds port/gtasa/{gta_sa,ps2disc,ps2import,libs} from the checkouts in this folder, inside the arm64
# environment of build/Dockerfile (or any aarch64 Debian 12+ with the same packages).
#   ./scripts/build.sh            (run from the repository root; usually via docker run -v "$PWD:/work")
# The game is built from upstream-resa/ with patches/resa-gles2.patch applied (already applied in this tree).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

if [[ ! -f upstream-resa/thirdparty/gtasamf/CMakeLists.txt ]]; then
  git -C upstream-resa submodule update --init --depth=1 thirdparty/gtasamf
fi

# 1. The game: GL ES 2 renderer only (no Vulkan, no librw), OpenAL audio, SDL2 window. No FFmpeg in this build.
#    -DCMAKE_SKIP_RPATH: the game bundles libvorbis in libs/ and finds SDL2/OpenAL from the system.
CC=clang CXX=clang++ cmake -S upstream-resa/port/linux -B build-a64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SKIP_RPATH=ON \
  -DGTASA_PORT_ARCH=aarch64 -DGTASA_PORT_VULKAN=off -DGTASA_PORT_RENDERER=gles2 \
  -DGTASA_PORT_MOVIES=null -DGTASA_PORT_USERTRACKS=null \
  -DGTASA_PORT_AUDIO=openal -DGTASA_PORT_WINDOW=sdl2
cmake --build build-a64 --target gta_sa

# 2. The port payload
strip -o port/gtasa/gta_sa build-a64/gta_sa
chmod 755 port/gtasa/gta_sa

# ps2disc + ps2import: statically linked, with libchdr (they read the player's .chd directly) and the ps2import.cpp
# changes that expand the console's paletted textures to 32-bit for the GL ES 2 renderer.
CXX=clang++ upstream-portmaster-ports/disc/add.sh "$ROOT/port/gtasa" "$ROOT/upstream-resa/port/linux/tools/ps2import.cpp"

mkdir -p port/gtasa/libs
for lib in libogg.so.0 libvorbis.so.0 libvorbisfile.so.3; do
  cp -L "/usr/lib/aarch64-linux-gnu/$lib" "port/gtasa/libs/$lib"
done
chmod 644 port/gtasa/libs/*

echo "Built: $(file -b port/gtasa/gta_sa | cut -d, -f1-2)"
