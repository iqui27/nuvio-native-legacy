#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-android-nav.XXXXXX")
trap 'rm -rf "$work"' EXIT
link=(-Wl,--gc-sections)
if [[ $(uname -s) == Darwin ]]; then link=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup); fi
for suite in android_mobile_nav android_mobile_busca; do
  cc -O1 -ffunction-sections -fdata-sections -DSDL_MAIN_HANDLED -DNV_ANDROID -D__ANDROID__ -DNV_TOUCH_UI \
    -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    "tests/$suite.c" "${link[@]}" -lm -o "$work/$suite"
  "$work/$suite"
done
