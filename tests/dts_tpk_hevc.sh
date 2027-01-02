#!/usr/bin/env bash
# Exercise the TPK remux and GOP parser without the FFmpeg SDK.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
awk '
  /^\/\* HEVC NAL types/ { copy = 1 }
  copy { print }
  /^static int dts_remux_hevc_annexb\(/ { converter = 1 }
  converter && /^}/ { exit }
' src/dts/dts_remux.c > "$tmp/remux.inc"
check_remux() {
  ${CC:-cc} -std=c11 -Wall -Wextra -Werror -DNV_TPK "$@" -I"$tmp" tests/dts_tpk_hevc.c -o "$tmp/test"
  "$tmp/test"
}
check_remux
check_remux -DNV_TPK40 -DNV_TPK40_DTS_EXPERIMENTAL
