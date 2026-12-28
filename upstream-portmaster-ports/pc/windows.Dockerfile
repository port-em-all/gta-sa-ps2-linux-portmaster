# What the Windows packages are built in: the cross compilers of Debian 13. clang uses the headers and libraries of
# mingw's g++ (San Andreas needs clang)
FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates curl git patch xz-utils bzip2 cmake ninja-build python3 pkgconf zip \
	g++ clang lld llvm g++-mingw-w64-x86-64-posix && rm -rf /var/lib/apt/lists/*
