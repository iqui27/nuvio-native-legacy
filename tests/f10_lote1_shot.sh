#!/bin/bash
# Headless 1080p capture runner for Fluxo 10 Lote 1 (35 specs into output dir).
set -eu
cd "$(dirname "$0")/.."
outdir="${1:-${TMPDIR:-/tmp}/nuvio-f10-lote1}"
assetdir="${2:-}"
fundosdir="${3:-}"
mkdir -p "$outdir"

work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-shot.XXXXXX")
trap 'rm -rf "$work"' EXIT
NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"
export NUVIO_DADOS

ccbin="${CC:-cc}"
fl=(-std=gnu11 -O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DNV_SHOT_HOOKS -DNV_LINUX_DESKTOP
    -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-parameter -Wno-format-truncation)
read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
fl+=("${cf[@]}")
libs=("${lf[@]}" -lz -pthread -lm -ldl)

if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
runner=()
if [ -z "${DISPLAY:-}" ]; then
  runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi

objdir="$work/obj"
mkdir -p "$objdir"
ls src/*.c src/dts/*.c | grep -v '/main\.c$\|/juntos\.c$' > "$work/fontes"
export ccbin objdir
printf '%s\0' "${fl[@]}" > "$work/flags"
jobs="${NUVIO_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
xargs -P "$jobs" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
  o="$objdir/$(echo "{}" | tr / _).o"
  "$ccbin" "${f[@]}" -c "{}" -o "$o"' "$work/flags" < "$work/fontes"

"$ccbin" "${fl[@]}" tests/f10_lote1_shot.c "$objdir"/*.o -o "$work/f10-shot" "${libs[@]}"
"${runner[@]+"${runner[@]}"}" "$work/f10-shot" "$outdir" "$assetdir" "$fundosdir"
(cd "$outdir" && ls -1 after-*.png | sort | xargs sha256sum > SHA256SUMS.txt && sha256sum -c SHA256SUMS.txt)
echo "f10_lote1_shot: ALL 35 CAPTURES + SHA256SUMS VERIFIED"
