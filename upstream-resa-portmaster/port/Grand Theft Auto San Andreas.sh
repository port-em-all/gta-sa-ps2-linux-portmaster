#!/bin/bash
# reSA: GTA San Andreas (PC) with librw's Vulkan renderer, https://github.com/Polarrrris/reSA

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

GAMEDIR="/$directory/ports/gtasa"
cd "$GAMEDIR"

> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

# The PlayStation 2 version's files in ps2data, made from the player's disc, an .iso or .chd in this folder; or the PC version's here
if [ -f ps2data/data/script/main.scm ] && [ -f ps2data/models/gta3.img ]; then
  DATA="$GAMEDIR/ps2data"
elif [ -n "$(find -L . -maxdepth 2 -ipath './models/gta3.img')" ]; then
  DATA="$GAMEDIR"
else
  source "$GAMEDIR/disc.sh"
  DISC_ID=SLUS_209.46 DISC_MB=5430 DISC_TO="$GAMEDIR/ps2data" DISC_LAST=data
  disc_make() { "$GAMEDIR/ps2import" "$1" "$2"; }
  disc_import || { pm_finish; exit 1; }
  DATA="$GAMEDIR/ps2data"
fi

# Settings, saves and the pipeline cache are kept in userfiles, the PlayStation 2 version's in userfiles-ps2: its
# scripts can't go on with the PC version's saves
export GTASA_USER_DIR="$GAMEDIR/userfiles"
[ "$DATA" = "$GAMEDIR" ] || export GTASA_USER_DIR="$GAMEDIR/userfiles-ps2"
mkdir -p "$GTASA_USER_DIR"
if [ ! -f "$GTASA_USER_DIR/sa.ini" ]; then
  cp sa.ini.default "$GTASA_USER_DIR/sa.ini"
  # With the PlayStation 2 version its picture too (Options > Graphics > PS2 Graphics)
  [ "$DATA" = "$GAMEDIR" ] ||
    sed -i 's/^\[Display\].*/&\nPS2Graphics=1\nPS2ColourTone=1\nPS2Colours16Bit=1/' "$GTASA_USER_DIR/sa.ini"
fi

chmod +x gta_sa
$ESUDO chmod 666 /dev/uinput
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
export LD_LIBRARY_PATH="$GAMEDIR/libs:$LD_LIBRARY_PATH"
export GTASA_RENDERER=vulkan GTASA_PORT_SELECT=skip GTASA_PORT_NO_MESSAGE_BOX=1
export GTASA_PORT_HANG_SECONDS=60
export GLIBC_TUNABLES=glibc.malloc.arena_max=2 # less memory

$GPTOKEYB "gta_sa" &
pm_platform_helper "$GAMEDIR/gta_sa"
START=$SECONDS
./gta_sa --data "$DATA"
RESULT=$?
echo "exit $RESULT"
if [ $RESULT -ne 0 ] && [ $((SECONDS - START)) -lt 10 ]; then
  pm_message "The game could not start. It needs a Vulkan 1.3 driver and glibc 2.38. See ports/gtasa/log.txt."
  sleep 5
fi

pm_finish
