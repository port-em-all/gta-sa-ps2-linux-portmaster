#!/bin/bash
# GTA: San Andreas (PS2 disc import, OpenGL ES 2 build) - Linux x86_64 desktop launcher.
# Put your own American PS2 disc dump into the disc/ folder: an .iso or .chd file (SLUS-20946 v3.00), or the
# disc's extracted files (SYSTEM.CNF, SLUS_209.46, ...). Run ./gtasa.sh; the first start converts it to ps2data/
# (about 5.4 GB), then starts the game. No game data is included.
# GTASA_PORT_WINDOWED=1 ./gtasa.sh opens a window instead of full screen; GTASA_RENDERER overrides the renderer.
set -u
HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
cd "$HERE" || exit 1
GAMEDIR="$HERE"

LOG="$GAMEDIR/log.txt"
: > "$LOG"
exec 3>&1
exec >> "$LOG" 2>&1
say() { printf '%s\n' "$*" >&3; printf '%s\n' "$*"; }

echo "=== $(date '+%F %T') GTA: San Andreas (Linux x86_64, OpenGL ES 2) ==="

# The PlayStation 2 version's files in ps2data, made from the player's disc (.iso/.chd in this folder); or the PC
# version 1.0's files here (anim, audio, data, models, text and stream.ini).
if [ -f ps2data/data/script/main.scm ] && [ -f ps2data/models/gta3.img ]; then
  DATA="$GAMEDIR/ps2data"
elif [ -n "$(find -L . -maxdepth 2 -ipath './models/gta3.img')" ]; then
  DATA="$GAMEDIR"
else
  source "$GAMEDIR/disc.sh"
  DISC_ID=SLUS_209.46 DISC_MB=5430 DISC_TO="$GAMEDIR/ps2data" DISC_LAST=data DISC_WHERE="$GAMEDIR"
  disc_say() { say "$1"; }
  disc_make() { "$GAMEDIR/ps2import" "$1" "$2"; }
  disc_import || {
    say "Couldn't make the game's files from the disc: see $LOG (or import.txt)."
    exit 1
  }
  DATA="$GAMEDIR/ps2data"
fi

# Settings, saves and the shader cache live next to the game, as in the handheld port
export GTASA_USER_DIR="$GAMEDIR/userfiles"
[ "$DATA" = "$GAMEDIR" ] || export GTASA_USER_DIR="$GAMEDIR/userfiles-ps2"
mkdir -p "$GTASA_USER_DIR"
if [ ! -f "$GTASA_USER_DIR/sa.ini" ]; then
  cp sa.ini.default "$GTASA_USER_DIR/sa.ini"
  # With the PS2 disc's files, its colour tone too: the console's time-cycle colours, the orange sky included.
  [ "$DATA" = "$GAMEDIR" ] ||
    sed -i 's/^\[Display\].*/&\nPS2ColourTone=1/' "$GTASA_USER_DIR/sa.ini"
fi

export LD_LIBRARY_PATH="$GAMEDIR/libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export GTASA_RENDERER="${GTASA_RENDERER:-gles2}" GTASA_PORT_SELECT=skip GTASA_PORT_NO_MESSAGE_BOX=1
export GTASA_PORT_HANG_SECONDS=60
export GLIBC_TUNABLES=glibc.malloc.arena_max=2

say "Starting GTA: San Andreas..."
START=$SECONDS
./gta_sa --data "$DATA"
RESULT=$?
echo "exit $RESULT"
if [ "$RESULT" -eq 0 ]; then
  say "The game exited normally."
else
  say "The game failed (exit $RESULT, $((SECONDS - START)) s). See $LOG."
fi
case "$RESULT" in
  0|130|137|143) exit 0 ;;
  *) exit "$RESULT" ;;
esac
