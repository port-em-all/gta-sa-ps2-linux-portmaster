#!/bin/bash
# play.sh: starts the game. The first time it makes the game's files, in the folder game, from the image (.iso or .chd) of
# your PlayStation 2 disc in this folder; the files of the PC version can be copied into game instead.
# The log of the last start: log.txt
cd "$(dirname "$(readlink -f "$0")")" || exit 1
GAMEDIR=$PWD
unset LD_LIBRARY_PATH # Steam puts its own libraries there

@GAME@

window= # what can show a message: zenity, kdialog, or only the terminal
if [ -n "$DISPLAY$WAYLAND_DISPLAY" ]; then window=$(command -v zenity || command -v kdialog); window=${window##*/}; fi
message() { # TEXT [SECONDS]: shows it until it's closed, or so long
	echo "$1" >&3
	case $window in
	zenity) zenity --info --no-markup --width=420 --title="$TITLE" --text="$1" ${2:+--timeout=$2} 2> /dev/null ;;
	kdialog) if [ -n "$2" ]; then kdialog --title "$TITLE" --passivepopup "$1" "$2"; else kdialog --title "$TITLE" --msgbox "$1"; fi 2> /dev/null ;;
	esac
}
progress= # the progress window, zenity only
end_progress() { [ -z "$progress" ] || { echo 100 >&4; exec 4>&-; wait "$progress"; progress=; }; }
disc_say() { # MESSAGE [SECONDS] [PERCENT], called by disc.sh
	if [ -z "$3" ]; then
		end_progress
		case $1 in
		*ready*) message "$1" 6 ;;
		Missing*) message "$1

Or copy the files of the PC version into $GAMEDIR/game." ;;
		*) message "$1" ;;
		esac
	elif [ "$window" = zenity ]; then
		if [ -z "$progress" ]; then
			exec 4> >(exec zenity --progress --no-cancel --auto-close --width=420 --title="$TITLE" --text="$1" 2> /dev/null)
			progress=$!
		fi
		echo "$3" >&4
		echo "$1" >&3
	elif [ "$3" = 0 ]; then
		message "$1" 10
	else
		echo "$1" >&3
	fi
}
named() { # FOLDER PATH: the name that PATH has in FOLDER, whatever its capitals; as it is when there is none
	local at=$1 part found
	while IFS= read -r part; do
		found=$(find -L "$at" -mindepth 1 -maxdepth 1 -iname "$part" 2> /dev/null | sort | head -n 1)
		at=${found:-$at/$part}
	done < <(tr / '\n' <<< "$2")
	echo "$at"
}
complete() { local f; for f in "${NEEDS[@]}"; do [ -f "$(named game "$f")" ] || return 1; done; }
add_files() { # the additions of this project to the PC version, in the place of the game's own files, once for each version
	local f to list
	list=$(cd gamefiles && find . -type f -printf '%P %s\n' | sort | sha256sum | cut -c 1-16)
	[ "$(cat game/additions.txt 2> /dev/null)" != "$list" ] || return 0
	while IFS= read -r f; do
		to=$(named game "$f")
		mkdir -p "$(dirname "$to")" && cp -f "gamefiles/$f" "$to" || return 1
	done < <(cd gamefiles && find . -type f -printf '%P\n')
	echo "$list" > game/additions.txt
}

exec 3>&1
[ -f log.txt ] && mv -f log.txt log-before.txt
exec > log.txt 2>&1
trap '' PIPE # the progress window was closed: go on without it
mkdir -p game cache
if ! complete; then
	source ./disc.sh
	DISC_TO=$GAMEDIR/game DISC_WHERE="the folder $GAMEDIR"
	disc_import || exit 1
fi
ulimit -c 0
prepare || { message "The game's files could not be prepared. Is there room, and can the folder $GAMEDIR be written to? See $GAMEDIR/log.txt."; exit 1; }
start=$SECONDS
play; code=$?
echo "exit $code"
[ $code = 0 ] || [ $((SECONDS - start)) -gt 15 ] || message "The game could not start. If this is about Vulkan, your graphics card may need another driver. The end of $GAMEDIR/log.txt:

$(tail -n 4 log.txt | cut -c 1-300)"
exit $code
