#!/bin/sh
# usage: original.sh OUT SECONDS   with RC2_KEYS and RC2_DUMPS set. RC2_ROMS: MAME's ROM set specpls3.
: "${RC2_ROMS:?set RC2_ROMS to the folder with the ROM set specpls3}"
D=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$1/mame"; OUT=$(cd "$1" && pwd)
export RC2_OUT="$OUT" SDL_VIDEODRIVER=dummy
exec timeout -k 5 "${RC2_LIMIT:-60}" "${PINESY:-/Applications/Pinesy.app/Contents/MacOS/Pinesy}" -- specpls3 -bios en \
    -rompath "$RC2_ROMS" -flop1 "$D/original/Robocop 2.dsk" -video none -sound none -nothrottle -skip_gameinfo \
    -noplugins -seconds_to_run "$2" -cfg_directory "$OUT/mame" -nvram_directory "$OUT/mame" \
    -snapshot_directory "$OUT/mame" -autoboot_delay 0 -autoboot_script "$D/test/original.lua"
