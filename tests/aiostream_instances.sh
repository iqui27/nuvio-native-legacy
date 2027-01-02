#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-instances.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -pthread -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -ffunction-sections -fdata-sections)
if [[ $(uname -s) == Darwin ]]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/aiostream_instances_ui.c src/fontesmortas.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/addonevent.c src/badges.c src/streamfit.c src/naovideo.c src/fontefalha.c src/fontenota.c -lm -o "$work/ui"
"$work/ui"
cc "${flags[@]}" tests/aiostream_instances.c src/aiostreams.c src/aiojson.c src/js.c src/addonevent.c src/jsw.c src/watchstate.c src/addonstats.c src/fontefalha.c src/stream_parse.c src/cachemarca.c src/dobra.c src/linguas.c src/badges.c src/fontefiltro.c src/idcanal.c src/descoberta.c src/addonmodo.c -lm -o "$work/transport"
"$work/transport"
