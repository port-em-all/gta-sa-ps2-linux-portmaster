# disc.sh: makes the game's files from an image (.iso or .chd) of the player's own PlayStation 2 disc, once.
# The same file in all GTA ports, from https://github.com/Polarrrris/PortMaster-Ports/tree/main/disc
#
# The launcher sources it when game files are missing, with
#   DISC_ID     the disc that works, for example SLUS_214.23
#   DISC_MB     how much room the finished files take
#   DISC_TO     the folder they go to
#   DISC_LAST   what is put there last: while it's missing, the game isn't complete
#   disc_make IMAGE FOLDER   a function that makes the files in a new folder
# and, where there is no PortMaster,
#   DISC_WHERE  how the messages call this folder
#   disc_say MESSAGE [SECONDS] [PERCENT]   a function that shows a message. SECONDS: only so long, the import is over
# and calls disc_import. It returns 0 when the files are there. Otherwise it has shown why not.

declare -F disc_say > /dev/null || disc_say() {
  pm_message "$1"
  [ -z "$2" ] || sleep "$2"
}

disc_import() {
  local port="${DISC_WHERE:-ports/$(basename "$GAMEDIR")}" new="$GAMEDIR/unfinished" iso="" id="" other="" file free pid made percent shown=0
  chmod +x "$GAMEDIR/ps2disc" "$GAMEDIR/ps2import" 2>/dev/null

  # Any name will do: the disc says itself which one it is. An .iso/.chd file, or a folder with the disc's own
  # extracted files (SYSTEM.CNF among them).
  while IFS= read -r file; do
    [ -n "$file" ] || continue
    if id=$("$GAMEDIR/ps2disc" id "$file" 2>&1); then
      [ "$id" = "$DISC_ID" ] && iso="$file" && break
      other="$(basename "$file") is another disc ($id). This game needs the American one, $DISC_ID."
    else
      other="$(basename "$file") can't be used: ${id#Error: }."
    fi
    echo "$other"
  done < <(
    {
      find -L "$GAMEDIR" -maxdepth 2 -type f \( -iname '*.iso' -o -iname '*.chd' \) ! -name '._*' 2>/dev/null
      find -L "$GAMEDIR" -maxdepth 2 -type f -iname 'system.cnf' ! -name '._*' 2>/dev/null |
        while IFS= read -r cnf; do dirname "$cnf"; done
    } | sort -u
  )

  if [ -z "$iso" ]; then
    if [ -n "$other" ]; then
      disc_say "$other" 15
    elif [ -n "$(find -L "$GAMEDIR" -maxdepth 2 -type f \( -iname '*.cso' -o -iname '*.bin' -o -iname '*.7z' -o -iname '*.zip' \) 2>/dev/null)" ]; then
      disc_say "The disc has to be an .iso or .chd file, or a folder with the disc's extracted files. Unpack or convert it on a computer, then copy it to the disc folder in $port." 15
    else
      disc_say "Missing game files. Copy the .iso or .chd of your PS2 disc ($DISC_ID), or the disc's extracted files, into the disc folder in $port and start the game again." 15
    fi
    return 1
  fi

  rm -rf "$new" # of a try that was interrupted
  free=$(df -Pm "$GAMEDIR" | awk 'NR == 2 { print $4 }')
  if [ "${free:-0}" -lt $((DISC_MB + 50)) ]; then
    disc_say "Not enough room: the game's files take $DISC_MB MB, $free MB are free. Make room and start the game again." 15
    return 1
  fi

  echo "$iso: $id"
  disc_say "Preparing the game from your disc. This is done once and takes some minutes. Please don't switch off." "" 0
  disc_make "$iso" "$new" > "$GAMEDIR/import.txt" 2>&1 &
  pid=$!
  while kill -0 $pid 2>/dev/null; do
    sleep 2
    made=$(du -sm "$new" 2>/dev/null | cut -f1)
    percent=$((${made:-0} * 100 / DISC_MB))
    if [ $percent -ge $((shown + 5)) ] && [ $percent -lt 100 ]; then
      shown=$percent
      disc_say "Preparing the game from your disc: $percent %. Please don't switch off." "" $percent
    fi
  done
  if wait $pid && "$GAMEDIR/ps2disc" put "$new" "$DISC_TO" "$DISC_LAST" >> "$GAMEDIR/import.txt" 2>&1; then
    disc_say "The game is ready. The disc files aren't needed any more, you can delete them." 6
    return 0
  fi
  cat "$GAMEDIR/import.txt"
  rm -rf "$new"
  disc_say "The game's files couldn't be made. $(grep -v '^ *$' "$GAMEDIR/import.txt" | tail -n 1)" 15
  return 1
}
