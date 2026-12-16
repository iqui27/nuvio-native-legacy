#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
kt=android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt
c=src/video_android.c
grep -q 'EV_SEEK_DESISTIU = 13' "$kt"
grep -q 'EV_SEEK_DESISTIU = 13' "$c"
grep -A14 'source ignores Range, not seekable' "$kt" | grep -q 'ev(EV_SEEK_DESISTIU'
grep -A5 'case EV_SEEK_DESISTIU' "$c" | grep -q 'seekDesistiu = 1'
grep -q 'video_seek_desistiu(void) { return seekDesistiu; }' "$c"
grep -B5 'Não foi possível pular para esse ponto' src/player.c | grep -q 'recomecoArmar'
echo "android_seek_desistiu_gate: PASS"
