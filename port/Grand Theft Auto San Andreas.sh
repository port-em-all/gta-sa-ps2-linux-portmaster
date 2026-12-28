#!/bin/bash
# reSA: GTA San Andreas with RenderWare replaced by librw, OpenGL ES 2 build for PortMaster
# https://github.com/Polarrrris/reSA (GPL-3.0). This package: GL ES 2 renderer, for handhelds without Vulkan.
# No game data is included: the player's own American PS2 disc image (SLUS-20946, v3.00), an .iso or .chd.

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source $controlfolder/control.txt
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

# PocketOS's default pad layout (a:b1,b:b0,x:b2,y:b3) is label-matched for its own menus and leaves a
# PlayStation-style game with A/B and X/Y swapped (physical A acted as Circle, B as Cross, X as Triangle,
# Y as Square). Use the positional layout there (the same mapping PocketOS ships as
# gamecontrollerdb.pocketos-xbox.txt): physical A (south) = Cross, B (east) = Circle, X (west) = Square,
# Y (north) = Triangle, which is what pads_sdl2.cpp expects for SDL's A/B/X/Y.
if [[ "$sdl_controllerconfig" == *"a:b1,b:b0,x:b2,y:b3"* ]]; then
  sdl_controllerconfig="${sdl_controllerconfig//a:b1,b:b0,x:b2,y:b3/a:b0,b:b1,x:b3,y:b2}"
  if [ -f /tmp/gamecontrollerdb.txt ]; then
    sed -i '1s/a:b1,b:b0,x:b2,y:b3/a:b0,b:b1,x:b3,y:b2/' /tmp/gamecontrollerdb.txt 2>/dev/null
  fi
fi

GAMEDIR="/$directory/ports/gtasa"
cd "$GAMEDIR"

# PocketOS quits a port (MENU+START, holding MENU 2 s, or the battery at 2 %) by sending SIGTERM to the port's
# process group, then SIGKILL 3 s later. The game catches SIGTERM, saves and exits 0; this script must not die on
# the same signal before it does, so TERM only sets a flag (also used to tell a quit from a failed first import).
PORT_TERM=0
trap 'PORT_TERM=1' TERM INT

# the log goes straight to the file: no tee in the port's process group, whose death on SIGTERM would break the
# game's or this script's next write with SIGPIPE before they have saved and exited
: > "$GAMEDIR/log.txt" && exec >> "$GAMEDIR/log.txt" 2>&1

# The PlayStation 2 version's files in ps2data, made from the player's disc, an .iso or .chd in this folder; or the PC version's here
if [ -f ps2data/data/script/main.scm ] && [ -f ps2data/models/gta3.img ]; then
  DATA="$GAMEDIR/ps2data"
elif [ -n "$(find -L . -maxdepth 2 -ipath './models/gta3.img')" ]; then
  DATA="$GAMEDIR"
else
  source "$GAMEDIR/disc.sh"
  DISC_ID=SLUS_209.46 DISC_MB=5430 DISC_TO="$GAMEDIR/ps2data" DISC_LAST=data
  disc_make() { "$GAMEDIR/ps2import" "$1" "$2"; }
  disc_import || { pm_finish; [ "$PORT_TERM" = 1 ] && exit 0; exit 1; }
  DATA="$GAMEDIR/ps2data"
fi

# Settings, saves and the pipeline cache are kept in userfiles, the PlayStation 2 version's in userfiles-ps2: its
# scripts can't go on with the PC version's saves
export GTASA_USER_DIR="$GAMEDIR/userfiles"
[ "$DATA" = "$GAMEDIR" ] || export GTASA_USER_DIR="$GAMEDIR/userfiles-ps2"
mkdir -p "$GTASA_USER_DIR"
if [ ! -f "$GTASA_USER_DIR/sa.ini" ]; then
  cp sa.ini.default "$GTASA_USER_DIR/sa.ini"
  # With the PlayStation 2 disc's files, its colour tone too (Options > Graphics > PS2 Graphics): the console's
  # time cycle colours, the orange sky included. The full PS2 Graphics scene passes need the Vulkan renderer;
  # the colour tone, the glow and the console's light work on OpenGL ES 2.
  [ "$DATA" = "$GAMEDIR" ] ||
    sed -i 's/^\[Display\].*/&\nPS2ColourTone=1/' "$GTASA_USER_DIR/sa.ini"
fi

chmod +x gta_sa
$ESUDO chmod 666 /dev/uinput
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
export LD_LIBRARY_PATH="$GAMEDIR/libs:$LD_LIBRARY_PATH"
export GTASA_RENDERER=gles2 GTASA_PORT_SELECT=skip GTASA_PORT_NO_MESSAGE_BOX=1
export GTASA_PORT_HANG_SECONDS=60
export GLIBC_TUNABLES=glibc.malloc.arena_max=2 # less memory

# Volume, brightness, power, the side switch and rumble while a port runs are PocketOS's (pocket-inputd, and the
# FF_RUMBLE pad SDL_GameControllerRumble drives). This port touches none of the hardware controls, never writes
# PocketOS's settings and draws no volume/brightness bar.
$GPTOKEYB "gta_sa" &
pm_platform_helper "$GAMEDIR/gta_sa"
START=$SECONDS
./gta_sa --data "$DATA"
RESULT=$?
echo "exit $RESULT"
if [ $RESULT -ne 0 ] && [ $((SECONDS - START)) -lt 10 ]; then
  pm_message "The game could not start. It needs OpenGL ES 2.0 (the system's SDL2 and EGL/GLES drivers) and glibc 2.34. See ports/gtasa/log.txt."
  sleep 5
fi

pm_finish
# 0 is a normal exit (the game turns PocketOS's SIGTERM into one); 130/137/143 are the quit signals' own codes if
# the handler could not run. Anything else is a failure, which PocketOS shows the player as an error.
case "$RESULT" in
  0|130|137|143) exit 0 ;;
  *) exit "$RESULT" ;;
esac
