#!/bin/bash
# "Tamanho das miniaturas" (AJ_MINIATURA_RES) is a row of TELA[] wherever the
# thumbnails can be made on the device: Android, Samsung .tpk and LG webOS
# (PR #880 r3). Reads the PREPROCESSED src/ajustes.c of each platform: the row
# is in TELA[] and neither foraDestaPlataforma nor ajOpcaoDisponivel drops it;
# a build without on-device thumbnails (desktop) keeps it out.
#   bash tests/ajustes_miniatura_res.sh
set -eu
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-miniatura-res.XXXXXX")"
trap 'rm -rf "$work"' EXIT
cflags=""
if command -v pkg-config >/dev/null 2>&1; then
  cflags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib 2>/dev/null || true)
fi
if [ "$(uname -s)" = Darwin ]; then cflags="$cflags -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"; fi
fail=0
for plat in NV_ANDROID NV_TPK NV_WEBOS DESKTOP; do
  # shellcheck disable=SC2086
  ${CC:-cc} -E -P -D"$plat" -D_GNU_SOURCE -Isrc $cflags src/ajustes.c > "$work/$plat.c"
  tela=$(awk '/ Item TELA\[\] *= *\{/{d=1} d{print} d&&/^\};/{exit}' "$work/$plat.c" | grep -c 'IT_OPC, AJ_MINIATURA_RES,' || true)
  fora=$(awk '/^static int foraDestaPlataforma\(int op\) *\{/{d=1} d{print} d&&/^\}/{exit}' "$work/$plat.c" | grep -c 'AJ_MINIATURA_RES' || true)
  disp=$(awk '/^static int ajOpcaoDisponivel\(int op\) *\{/{d=1} d{print} d&&/^\}/{exit}' "$work/$plat.c" | grep -c 'op == AJ_MINIATURA_RES) return 0' || true)
  if [ "$plat" = DESKTOP ]; then
    if [ "$tela" = 0 ] && [ "$fora" -ge 1 ]; then echo "PASS: $plat: AJ_MINIATURA_RES fora de TELA[] e de foraDestaPlataforma"
    else echo "FAIL: $plat: TELA[]=$tela foraDestaPlataforma=$fora"; fail=1; fi
  elif [ "$tela" = 1 ] && [ "$fora" = 0 ] && [ "$disp" = 0 ]; then
    echo "PASS: $plat: AJ_MINIATURA_RES em TELA[] (1 linha), visivel em foraDestaPlataforma e ajOpcaoDisponivel"
  else
    echo "FAIL: $plat: TELA[]=$tela foraDestaPlataforma=$fora ajOpcaoDisponivel=$disp"; fail=1
  fi
done
exit $fail
