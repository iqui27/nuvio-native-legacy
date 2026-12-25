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
source tests/f10_shot_env.sh

objdir="$work/obj"
mkdir -p "$objdir"
export ccbin objdir
jobs="${NUVIO_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
xargs -P "$jobs" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
  o="$objdir/$(echo "{}" | tr / _).o"
  "$ccbin" "${f[@]}" -c "{}" -o "$o"' "$work/flags" < "$work/fontes"

"$ccbin" "${flags[@]}" tests/f10_lote1_shot.c "$objdir"/*.o -o "$work/f10-shot" "${libs[@]}"
"${runner[@]+"${runner[@]}"}" "$work/f10-shot" "$outdir" "$assetdir" "$fundosdir"
(cd "$outdir" && ls -1 after-*.png | sort | xargs "${sha[@]}" > SHA256SUMS.txt && "${sha[@]}" -c SHA256SUMS.txt)
echo "f10_lote1_shot: ALL 35 CAPTURES + SHA256SUMS VERIFIED"
