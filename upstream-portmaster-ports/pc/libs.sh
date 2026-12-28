#!/bin/bash
# libs.sh linux|windows PREFIX: builds the libraries of the games into PREFIX, once. In the container of linux.Dockerfile or
# windows.Dockerfile. DL: a folder with the sources (default PREFIX/dl); what is missing there is fetched. JOBS: default 4.
# SDL2, Ogg, Vorbis and glslang are static. OpenAL Soft and mpg123 (LGPL) stay files of their own, so that a player can
# replace them
set -e
system=$1 here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$2"; export PREFIX; PREFIX=$(realpath "$2")
DL=${DL:-$PREFIX/dl}; mkdir -p "$DL"
wanted=$system-$(sha256sum "$here/libs.sh" "$here/windows.cmake" | sha256sum | cut -c 1-16)
[ "$(cat "$PREFIX/built" 2> /dev/null)" != "$wanted" ] || exit 0
rm -rf "$PREFIX"/{built,lib,bin,include,share,licenses,work}; mkdir -p "$PREFIX"/{lib,licenses,work}

fetch() { # FILE SHA256 URL: unpacks it into work/FILE without its ending
	[ -f "$DL/$1" ] || { curl -fsSL --retry 3 -o "$DL/$1.part" "$3" && mv "$DL/$1.part" "$DL/$1"; }
	echo "$2  $DL/$1" | sha256sum -c --quiet -
	mkdir -p "$PREFIX/work/${1%%.tar*}"; tar xf "$DL/$1" -C "$PREFIX/work/${1%%.tar*}" --strip-components=1
}
build() { # FOLDER OPTIONS.. SUB: where in it the CMakeLists.txt is
	local from=$PREFIX/work/$1; shift
	cmake -G Ninja -S "$from/$SUB" -B "$from-build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_INSTALL_LIBDIR=lib \
		-DCMAKE_PREFIX_PATH="$PREFIX" -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_POLICY_VERSION_MINIMUM=3.5 "${options[@]}" "$@" > "$from.log" 2>&1 &&
		cmake --build "$from-build" -j "${JOBS:-4}" >> "$from.log" 2>&1 && cmake --install "$from-build" >> "$from.log" 2>&1 ||
		{ tail -n 40 "$from.log"; exit 1; }
}
options=()
runtime=(-DCMAKE_SHARED_LINKER_FLAGS="-static-libstdc++ -static-libgcc")
if [ "$system" = windows ]; then
	options=(-DCMAKE_TOOLCHAIN_FILE="$here/windows.cmake")
	runtime=(-DCMAKE_SHARED_LINKER_FLAGS="-static -s")
fi

fetch SDL2.tar.gz 5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165 https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz
fetch openal.tar.gz fb27e5839aa11f0e5b9d33756965291fad5d6909ab928ea1f796f4a1a6877894 https://github.com/kcat/openal-soft/archive/refs/tags/1.25.2.tar.gz
fetch mpg123.tar.bz2 e96ff1978a60511fa2e23c06bcd056d81f57e2a11de7d3dcbbaca71975fcb0ad https://www.mpg123.de/download/mpg123-1.34.1.tar.bz2
fetch ogg.tar.xz 5c8253428e181840cd20d41f3ca16557a9cc04bad4a3d04cce84808677fa1061 https://github.com/xiph/ogg/releases/download/v1.3.6/libogg-1.3.6.tar.xz
fetch vorbis.tar.xz b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b https://github.com/xiph/vorbis/releases/download/v1.3.7/libvorbis-1.3.7.tar.xz

build SDL2 -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL2_DISABLE_SDL2MAIN=OFF -DSDL_CCACHE=OFF -DSDL_LIBSAMPLERATE=OFF
build openal "${runtime[@]}" -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_NO_CONFIG_UTIL=ON \
	-DALSOFT_INSTALL_CONFIG=OFF -DALSOFT_INSTALL_HRTF_DATA=OFF -DALSOFT_INSTALL_AMBDEC_PRESETS=OFF
SUB=ports/cmake build mpg123 "${runtime[@]}" -DBUILD_SHARED_LIBS=ON -DBUILD_PROGRAMS=OFF -DBUILD_LIBOUT123=OFF
build ogg -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF -DINSTALL_DOCS=OFF
build vorbis -DBUILD_SHARED_LIBS=OFF
cd "$PREFIX/work"
cp SDL2/LICENSE.txt ../licenses/SDL2.txt; cp openal/COPYING ../licenses/OpenAL-Soft.txt; cp mpg123/COPYING ../licenses/mpg123.txt
cp ogg/COPYING ../licenses/libogg.txt; cp vorbis/COPYING ../licenses/libvorbis.txt

if [ "$system" = windows ]; then
	fetch glslang.tar.gz b16c78e7604b9be9f546ee35ad8b6db6f39bbbbfb19e8d038b6fe2ea5bba4ff4 https://github.com/KhronosGroup/glslang/archive/refs/tags/15.4.0.tar.gz
	build glslang -DBUILD_EXTERNAL=OFF -DBUILD_SHARED_LIBS=OFF -DENABLE_OPT=OFF -DENABLE_HLSL=OFF -DENABLE_PCH=OFF -DENABLE_GLSLANG_BINARIES=OFF -DGLSLANG_TESTS=OFF
	cp glslang/LICENSE.txt ../licenses/glslang.txt
else
	cp /usr/share/doc/glslang-dev/copyright ../licenses/glslang.txt; cp /usr/share/doc/spirv-tools/copyright ../licenses/spirv-tools.txt
fi
# they are static: who asks for one gets what it needs too
sed -i 's/^Requires.private:/Requires:/' "$PREFIX"/lib/pkgconfig/vorbis*.pc
rm -rf "$PREFIX/work"; echo "$wanted" > "$PREFIX/built"
