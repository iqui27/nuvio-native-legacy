#!/bin/bash
# #1083 R1 [P1-1]: the external-audio rows stay hidden on NV_DESKTOP_UI and
# available on TV (tests/desktop_ext_audio_ocultas.c). Linux and macOS.
#   SANITIZE=1 ASan+UBSan.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-desk-extaudio.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations
  -Wno-macro-redefined -ffunction-sections -fdata-sections)
case "${SANITIZE:-0}" in
  1|asan) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
esac
if [ "$(uname -s)" = Darwin ]; then
  link=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup -L/opt/homebrew/lib -lSDL2)
else
  flags+=($(sdl2-config --cflags))
  link=(-no-pie -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all $(sdl2-config --libs) -lm -lpthread)
fi
for mode in desktop tv; do
  plat=()
  [ "$mode" = desktop ] && plat=(-DNV_TOUCH_UI -DNV_DESKTOP_UI)
  "${CC:-cc}" tests/desktop_ext_audio_ocultas.c "${flags[@]}" "${plat[@]}" "${link[@]}" -o "$work/$mode"
  "$work/$mode"
done
