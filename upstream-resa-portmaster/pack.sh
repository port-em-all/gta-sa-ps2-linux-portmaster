#!/usr/bin/env bash
# pack.sh RESA RWVK BUILD SYSROOT OUT: writes gtasa.zip (for roms/ports) from an aarch64 build. No game files.
# PORTS (default: beside this repository) is a checkout of https://github.com/Polarrrris/PortMaster-Ports.
# RESA and RWVK are the checkouts of reSA and librw-vulkan, BUILD is reSA's build folder, OUT a folder.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
resa=$(realpath "$1") rwvk=$(realpath "$2") build=$(realpath "$3") sysroot=$(realpath "$4") out=$(realpath "$5")
[[ ! -e $out/gtasa.zip ]] || { echo "$out/gtasa.zip exists" >&2; exit 1; }
stage=$(mktemp -d)
cp "$here/port/Grand Theft Auto San Andreas.sh" "$stage"
cp -r "$here/port/gtasa" "$stage"
port=$stage/gtasa
cp "$here"/port/{port.json,gameinfo.xml,screenshot.jpg} "$port"
cp "$here/port/README.md" "$port/gtasa.md"
mkdir "$port/librw" "$port/libs"
llvm-strip -o "$port/gta_sa" "$build/gta_sa"
llvm-strip -o "$port/librw/libgtasa_librw_ui.so" "$build/librw/libgtasa_librw_ui.so"
chmod 755 "$port/gta_sa" "$stage/Grand Theft Auto San Andreas.sh"
# SDL2, OpenAL and the Vulkan loader are the system's.
for lib in libogg.so.0 libvorbis.so.0 libvorbisfile.so.3; do
  cp -L "$sysroot/usr/lib/${ARCH:-aarch64}-linux-gnu/$lib" "$port/libs/"
done
CXX=${DISC_CXX:-aarch64-linux-gnu-g++} "${PORTS:-$here/../PortMaster-Ports}/disc/add.sh" "$port" "$resa/port/linux/tools/ps2import.cpp"
(cd "$stage" && zip -qr -X "$out/gtasa.zip" "Grand Theft Auto San Andreas.sh" gtasa)
rm -r "$stage"
echo "$out/gtasa.zip"
