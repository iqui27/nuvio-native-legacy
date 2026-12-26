#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-manifest-gate.XXXXXX")
trap 'rm -rf "$work"' EXIT
gc=(-Wl,-dead_strip)
case "$(uname -s)" in Linux*) gc=(-Wl,--gc-sections);; esac
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
cc -std=gnu11 -O1 -g -pthread -Isrc -ffunction-sections -fdata-sections \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 "${gc[@]}" ${flags[@]+"${flags[@]}"} \
  tests/addons_manifest_gate.c src/js.c src/addonevent.c src/jsw.c src/watchstate.c \
  src/addonstats.c src/addonmodo.c src/fontefalha.c src/idcanal.c src/linguas.c src/legextras.c -o "$work/test"
"$work/test"
