#!/usr/bin/env bash
# build.sh SOURCES OUT: builds reSA on aarch64 Debian 13 (the packages of packages.txt) and packs OUT/gtasa.zip.
# SOURCES holds the checkouts of reSA, librw-vulkan and PortMaster-Ports. Used by .github/workflows/build.yml.
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd)
sources=$(realpath "$1") out=$(realpath "$2")
build=$PWD/build  # always the same path: it is in the binary, and equal files make no release

if [[ ! -e $sources/reSA/thirdparty/gtasamf/CMakeLists.txt ]]; then
  git -C "$sources/reSA" submodule update --init --depth=1 thirdparty/gtasamf
fi

# What the system finds by itself (auto) is asked for here, so that a missing package fails instead of leaving it out.
CC=clang CXX=clang++ cmake -S "$sources/reSA/port/linux" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld \
  -DGTASA_PORT_ARCH="$(uname -m)" -DGTASA_PORT_VULKAN=on -DGTASA_PORT_MOVIES=ffmpeg -DGTASA_PORT_USERTRACKS=ffmpeg \
  -DGTASA_PORT_AUDIO=openal -DGTASA_PORT_WINDOW=sdl2 -DGTASA_RWVK_DIR="$sources/librw-vulkan" \
  -DCMAKE_BUILD_RPATH_USE_ORIGIN=ON  # librw is found beside the program, not in this build folder
cmake --build "$build"
ctest --test-dir "$build" --output-on-failure

# The handhelds' glibc (min_glibc in PortMaster-Ports' ports.json), and only libraries they have or the zip brings
for file in "$build/gta_sa" "$build/librw/libgtasa_librw_ui.so"; do
  newest=$(readelf -V "$file" | grep -oE 'GLIBC_[0-9.]+' | sort -uV | tail -1)
  if [[ $(printf '%s\n' "$newest" GLIBC_2.38 | sort -V | tail -1) != GLIBC_2.38 ]]; then
    echo "$file needs $newest, more than 2.38" >&2; exit 1
  fi
  readelf -d "$file" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | while read -r lib; do
    case $lib in
      libc.so.6|libm.so.6|libstdc++.so.6|libgcc_s.so.1|ld-linux-*|libSDL2-2.0.so.0|libopenal.so.1|libvulkan.so.1) ;;
      libogg.so.0|libvorbis.so.0|libvorbisfile.so.3|libgtasa_librw_ui.so) ;;
      *) echo "$file needs $lib, which isn't in the package" >&2; exit 1 ;;
    esac
  done
done
PORTS="$sources/PortMaster-Ports" DISC_CXX=clang++ "$here/pack.sh" "$sources/reSA" "$sources/librw-vulkan" "$build" / "$out"

# The zip's program must find everything where a handheld unpacks it, without this build folder
check=$(mktemp -d)
python3 -m zipfile -e "$out/gtasa.zip" "$check"
mv "$build" "$build.away"
chmod +x "$check/gtasa/gta_sa"
libraries=$(LD_LIBRARY_PATH="$check/gtasa/libs" ldd "$check/gtasa/gta_sa" 2>&1)
mv "$build.away" "$build"
if grep 'not found' <<< "$libraries"; then
  echo "The packed gta_sa doesn't find its libraries" >&2; exit 1
fi
grep -F "$check/gtasa/librw/libgtasa_librw_ui.so" <<< "$libraries"
rm -r "$check"
