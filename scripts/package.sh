#!/bin/bash
# Packs port/ into dist/gtasa.zip (the PortMaster archive: "Grand Theft Auto San Andreas.sh" + gtasa/).
# No game data and no disc image is included: port/gtasa/sa.chd, ps2data/, userfiles*/ are left out.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$ROOT/dist"
rm -f "$ROOT/dist/gtasa.zip" "$ROOT/dist/gtasa.zip.sha256"
# COPYFILE_DISABLE: no AppleDouble ._ files in the zip
(
  cd "$ROOT/port"
  COPYFILE_DISABLE=1 zip -qr -X "$ROOT/dist/gtasa.zip" "Grand Theft Auto San Andreas.sh" gtasa \
    -x 'gtasa/sa.chd' 'gtasa/ps2data/*' 'gtasa/userfiles/*' 'gtasa/userfiles-ps2/*' 'gtasa/unfinished/*' \
       'gtasa/log.txt' 'gtasa/import.txt' 'gtasa/._*' '*/.DS_Store' '*/.DS_Store' '*/._*'
)
(cd "$ROOT/dist" && sha256sum gtasa.zip > gtasa.zip.sha256)
ls -la "$ROOT/dist/gtasa.zip"
