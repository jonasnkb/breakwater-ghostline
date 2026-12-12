#!/bin/sh
RA_DIR=/mnt/SDCARD/RetroArch
CORE=/mnt/SDCARD/Ports/Ghostline/ghostline_libretro.so
cd "$RA_DIR" || exit 1
[ -r "$CORE" ] && [ -x ./ra64.trimui ] || exit 1
export GHOSTLINE_SAVE_DIR=/mnt/SDCARD/Ports/Ghostline
export HOME="$RA_DIR"

# Only this launch should return straight to Ports when the game requests exit.
cfg=$(mktemp /tmp/ghostline-ra.XXXXXX) || exec ./ra64.trimui -L "$CORE"
trap 'rm -f "$cfg"' EXIT
printf '%s\n' 'load_dummy_on_core_shutdown = "false"' 'quit_on_close_content = "1"' 'config_save_on_exit = "false"' >"$cfg" || exit 1
./ra64.trimui --appendconfig="$cfg" -L "$CORE"
exit $?
