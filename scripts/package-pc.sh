#!/bin/bash
# Packs pc/ into dist/gtasa-pc-x86_64/ and dist/gtasa-pc-x86_64.tar.gz (+ .sha256).
# No game data, disc image or user files are included.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/dist/gtasa-pc-x86_64"
TAR="$ROOT/dist/gtasa-pc-x86_64.tar.gz"
rm -rf "$OUT" "$TAR" "$TAR.sha256"
mkdir -p "$OUT"
# COPYFILE_DISABLE: no AppleDouble ._ files in the archive
COPYFILE_DISABLE=1 tar cf - -C "$ROOT/pc" \
  --exclude 'ps2data' --exclude 'userfiles' --exclude 'userfiles-ps2' --exclude 'unfinished' \
  --exclude '*.iso' --exclude '*.chd' --exclude 'log.txt' --exclude 'import.txt' --exclude 'sa.ini' \
  --exclude '._*' --exclude '.DS_Store' . | tar xf - -C "$OUT"
chmod 755 "$OUT/gtasa.sh"
COPYFILE_DISABLE=1 tar czf "$TAR" -C "$ROOT/dist" gtasa-pc-x86_64
(cd "$ROOT/dist" && sha256sum gtasa-pc-x86_64.tar.gz > gtasa-pc-x86_64.tar.gz.sha256)
ls -la "$TAR" "$OUT"
