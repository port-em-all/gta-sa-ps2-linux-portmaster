#!/bin/bash
# build.sh linux|windows GAME [VERSION]: NAME-VERSION-linux-x86_64.tar.gz or NAME-VERSION-windows-x86_64.zip in the folder
# GAME, a checkout of re3-Vulkan, reVC-Vulkan or reSA: ready to play but for the player's own game files. No game files.
# With docker; IN_CONTAINER=1: this is already a system like that of linux.Dockerfile or windows.Dockerfile (GitHub).
# JOBS: parallel jobs, default 4. LIBS: a folder with the finished libraries of libs.sh, DL: one with their sources.
# GAME/package/build.conf says what is special about the game:
#   NAME, PROGRAM   the package's folder and the program in it
#   IMPORT          the source of its ps2import
#   compile         a function that builds: the program (and what else it needs) into the folder $O, with $B to work in
set -e
system=$1 here=$(cd "$(dirname "$0")" && pwd) game=$(realpath "$2") version=$3
case $system in linux|windows) ;; *) echo "linux or windows?"; exit 2 ;; esac
if [ -z "$IN_CONTAINER" ]; then
	docker build -q -t gta-pc-$system -f "$here/$system.Dockerfile" "$here"
	share=(); for f in "$(dirname "$here")" "$game" "$LIBS" "$DL" "$RWVK"; do [ -z "$f" ] || share+=(-v "$(realpath "$f"):$(realpath "$f")"); done
	for v in LIBS DL RWVK; do [ -z "${!v}" ] || share+=(-e "$v=$(realpath "${!v}")"); done
	exec docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e IN_CONTAINER=1 -e JOBS="${JOBS:-4}" "${share[@]}" -w "$game" gta-pc-$system "$here/build.sh" $system "$game" "$version"
fi
cd "$game"; git config --global --add safe.directory '*'
export JOBS=${JOBS:-4} B=$game/build-$system; mkdir -p "$B"
export PREFIX=${LIBS:-$B/libs}; "$here/libs.sh" $system "$PREFIX"
source package/build.conf
W=$(mktemp -d); O=$W/$NAME; mkdir -p "$O/licenses"

if [ $system = linux ]; then
	CMAKE=(-G Ninja -DCMAKE_PREFIX_PATH="$PREFIX" -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON "-DCMAKE_INSTALL_RPATH=\$ORIGIN/libs"
		-DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld -static-libstdc++ -static-libgcc" -DCMAKE_SHARED_LINKER_FLAGS="-fuse-ld=lld -static-libstdc++ -static-libgcc")
	export CC=clang CXX=clang++ PKG_CONFIG_PATH=$PREFIX/lib/pkgconfig
	library() { mkdir -p "$O/libs"; llvm-strip -o "$O/libs/$1" "$(realpath "$PREFIX/lib/$1")"; } # one of libs.sh for the package
	strip=llvm-strip
else
	T=x86_64-w64-mingw32
	# the library to link with vulkan-1.dll, which comes with the graphics driver: made from the names in the headers
	vulkan() { # HEADERS
		{ printf 'LIBRARY vulkan-1.dll\nEXPORTS\n'; sed -nE 's/^VKAPI_ATTR .* VKAPI_CALL (vk[A-Za-z0-9]*)\($/\1/p' "$1/vulkan/vulkan_core.h"; } > "$B/vulkan-1.def"
		$T-dlltool -d "$B/vulkan-1.def" -l "$B/libvulkan-1.a"
	}
	$T-windres "$here/app.rc" "$B/app.o"
	CMAKE=(-G Ninja -DCMAKE_TOOLCHAIN_FILE="$here/windows.cmake" -DCMAKE_PREFIX_PATH="$PREFIX" -DCMAKE_EXE_LINKER_FLAGS="-static $B/app.o")
	export PKG_CONFIG_LIBDIR=$PREFIX/lib/pkgconfig
	library() { $T-strip -o "$O/$1" "$PREFIX/bin/$1"; }
	strip=$T-strip
fi
compile

# the start program, and what makes the game's files
if [ $system = linux ]; then
	CXX=g++ "$here/../disc/add.sh" "$O" "$IMPORT"
	awk -v part=package/game.sh '$0 == "@GAME@" { while ((getline line < part) > 0) print line; next } { print }' "$here/play.sh" > "$O/play.sh"
	chmod 755 "$O/play.sh"; cp package/README.txt "$O/"
else
	CXX=$T-g++-posix EXTRA=$B/app.o "$here/../disc/add.sh" "$O" "$IMPORT"
	$T-g++-posix -std=c++17 -O2 -s -static -municode -mwindows -Ipackage/windows -o "$O/play.exe" "$here/play.cpp" "$B/app.o" -lcomdlg32 -lole32 -lshell32 -luuid
	sed 's/$/\r/' package/windows/README.txt > "$O/README.txt"
fi
cp -n "$PREFIX"/licenses/* "$O/licenses/"

# only libraries that every system with a Vulkan driver has or that are in the package, and no newer glibc than 2.38
find "$O" -type f \( -name '*.exe' -o -name '*.dll' -o -name '*.so*' -o ! -name '*.*' \) | while read -r f; do
	if [ $system = linux ]; then
		readelf -h "$f" > /dev/null 2>&1 || continue
		readelf -d "$f" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | while read -r l; do
			case $l in libc.so.6|libm.so.6|ld-linux-x86-64.so.2|libvulkan.so.1) ;; *) [ -n "$(find "$O" -name "$l")" ] || { echo "$f needs $l"; exit 1; } ;; esac
		done
		newest=$(readelf -V "$f" | grep -oE 'GLIBC_[0-9.]+' | sort -uV | tail -n 1)
		[ "$(printf '%s\n' "$newest" GLIBC_2.38 | sort -V | tail -n 1)" = GLIBC_2.38 ] || { echo "$f needs $newest"; exit 1; }
	else
		$T-objdump -p "$f" 2> /dev/null | sed -n 's/.*DLL Name: //p' | while read -r l; do
			case ${l,,} in kernel32.dll|user32.dll|gdi32.dll|winmm.dll|imm32.dll|ole32.dll|oleaut32.dll|version.dll|advapi32.dll|setupapi.dll|shell32.dll|shlwapi.dll|avrt.dll|comdlg32.dll|ws2_32.dll|msvcrt.dll|vulkan-1.dll) ;;
			*) [ -n "$(find "$O" -iname "$l")" ] || { echo "$f needs $l"; exit 1; } ;; esac
		done
	fi
done

name=$NAME${version:+-$version}-$system-x86_64
if [ $system = linux ]; then
	tar -C "$W" --owner=0 --group=0 -czf "$name.tar.gz" "$NAME"; ls -l "$name.tar.gz"
else
	rm -f "$name.zip"; (cd "$W" && zip -qr9 -X "$game/$name.zip" "$NAME"); ls -l "$name.zip"
fi
rm -r "$W"
