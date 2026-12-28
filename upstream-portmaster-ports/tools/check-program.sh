#!/bin/bash
# check-program.sh PROGRAM [LIBRARY...]: fails when PROGRAM needs a newer glibc than the handhelds have (2.38, min_glibc
# in ports.json) or a library that neither they nor the zip (LIBRARY...) bring. Used by the ports' ci/build.sh.
set -euo pipefail
program=$1; shift
newest=$(readelf -V "$program" | grep -oE 'GLIBC_[0-9.]+' | sort -uV | tail -n 1)
if [[ $(printf '%s\n' "$newest" GLIBC_2.38 | sort -V | tail -n 1) != GLIBC_2.38 ]]; then
  echo "$program needs $newest, more than 2.38" >&2; exit 1
fi
readelf -d "$program" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | while read -r lib; do
  case " libc.so.6 libm.so.6 libstdc++.so.6 libgcc_s.so.1 ld-linux-aarch64.so.1 libz.so.1 libSDL2-2.0.so.0 libopenal.so.1 libmpg123.so.0 libvulkan.so.1 $* " in
    *" $lib "*) ;;
    *) echo "$program needs $lib, which isn't in the package" >&2; exit 1 ;;
  esac
done
echo "$program: $newest, libraries as expected"
