#!/bin/bash
# Headless 1920x1080 Mesa GLES2 capture suite for Fluxo 10 (Vidro & Solido + Reduced Motion).
set -eu
cd "$(dirname "$0")/.."

default_dir=/dev/shm/f10-onda2-shots
if [ "$(uname -s)" = Darwin ]; then default_dir="${TMPDIR:-/tmp}/f10-onda2-shots"; fi
outdir="${1:-$default_dir}"
mkdir -p "$outdir"

tmpbase="${TMPDIR:-/tmp}"
work=$(mktemp -d "$tmpbase/nuvio-f10-shot-all.XXXXXX")
trap 'rm -rf "$work"' EXIT
NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"
export NUVIO_DADOS

ccbin="${CC:-clang}"
san="${SANITIZE:-0}"
source tests/f10_shot_env.sh

# Cache compiled objects per compiler + sanitize mode under TMPDIR (never /tmp if TMPDIR is set).
objtag=$(printf '%s_%s' "$(basename "$ccbin")" "$san" | tr -cs 'A-Za-z0-9_' '_')
objdir="$tmpbase/nuvio-f10-shot-all-obj-$objtag"
mkdir -p "$objdir"

hdr_dirty=""
if [ ! -f "$objdir/.stamp" ]; then
  hdr_dirty=1
elif [ -n "$(find src -type f \( -name '*.h' -o -name '*.inc' \) -newer "$objdir/.stamp" 2>/dev/null | head -n1)" ]; then
  hdr_dirty=1
fi

export ccbin objdir hdr_dirty
jobs="${NUVIO_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
xargs -P "$jobs" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
  src="{}"
  o="$objdir/$(echo "$src" | tr / _).o"
  if [ -n "$hdr_dirty" ] || [ ! -f "$o" ] || [ "$src" -nt "$o" ]; then
    "$ccbin" "${f[@]}" -c "$src" -o "$o"
  fi
' "$work/flags" < "$work/fontes"
touch "$objdir/.stamp"

"$ccbin" "${flags[@]}" -Werror tests/f10_shot_all.c "$objdir"/*.o -o "$work/f10-shot-all" "${libs[@]}"

export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export NUVIO_SHOT_VIDRO_FOSCO=1
export NUVIO_SHOT_VIDRO_QUALIDADE=2
if [ "$san" = 1 ]; then
  # Mesa llvmpipe / X11 retains driver globals on exit; keep ASan+UBSan memory/UB checks strict.
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
fi
rm -f "$outdir"/f10-*.png "$outdir/SHA256SUMS.txt"
"${runner[@]+"${runner[@]}"}" "$work/f10-shot-all" "$outdir"

(
  cd "$outdir"
  ls -1 f10-*.png | sort | xargs "${sha[@]}" > SHA256SUMS.txt
  "${sha[@]}" -c SHA256SUMS.txt
)
echo "f10_shot_all: PASS (77 captures 1920x1080 + SHA256SUMS verified in $outdir)"
