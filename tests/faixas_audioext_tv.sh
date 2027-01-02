#!/usr/bin/env bash
# "Audio from another source" in the audio sheet's island, both sheets (TV
# language pages, desktop "From another source"). See tests/faixas_audioext_tv.c.
set -euo pipefail
cd "$(dirname "$0")/.."
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-faixas-audioext-tv.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
SAN=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
fi
if [ "$(uname -s)" = Darwin ]; then GC="-Wl,-dead_strip"; else GC="-Wl,--gc-sections"; fi
for variante in webos tpk desktop touch android; do
  defs=""
  [ "$variante" = webos ] && defs="-DNV_WEBOS"
  [ "$variante" = tpk ] && defs="-DNV_TPK"
  [ "$variante" = touch ] && defs="-DNV_TOUCH_UI"
  [ "$variante" = android ] && defs="-DNV_ANDROID -DNV_ANDROID_AUDIO_DELAY_EXPERIMENT=1"
  # shellcheck disable=SC2086
  ${CC:-cc} $SAN -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-function \
    $defs -ffunction-sections -fdata-sections \
    -Isrc -Itests/audioext_ui_sdk \
    tests/faixas_audioext_tv.c src/audioext.c src/audioextlista.c src/audioextaddons.c src/audioextep.c src/atrasosaida.c \
    $GC -pthread -lm -o "$TMP/test-$variante"
  "$TMP/test-$variante"
done
echo "faixas_audioext_tv: webos, tpk, desktop, touch and android sheets passed"
