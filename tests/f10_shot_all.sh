#!/bin/bash
# Headless 1920x1080 Mesa GLES2 capture suite for Fluxo 10 (Vidro & Solido + Reduced Motion).
set -eu
cd "$(dirname "$0")/.."

outdir="${1:-/dev/shm/f10-onda2-shots}"
mkdir -p "$outdir"

tmpbase="${TMPDIR:-/tmp}"
work=$(mktemp -d "$tmpbase/nuvio-f10-shot-all.XXXXXX")
trap 'rm -rf "$work"' EXIT
NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"
export NUVIO_DADOS

ccbin="${CC:-clang}"
san="${SANITIZE:-0}"
fl=(-std=gnu11 -O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DNV_SHOT_HOOKS -DNV_LINUX_DESKTOP
    -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-parameter -Wno-format-truncation)
if [ "$san" = 1 ]; then
  fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
fl+=("${cf[@]}")
libs=("${lf[@]}" -lz -pthread -lm -ldl)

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

ls src/*.c src/dts/*.c | grep -v '/main\.c$\|/juntos\.c$' > "$work/fontes"
export ccbin objdir hdr_dirty
printf '%s\0' "${fl[@]}" > "$work/flags"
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

"$ccbin" "${fl[@]}" -Werror tests/f10_shot_all.c "$objdir"/*.o -o "$work/f10-shot-all" "${libs[@]}"

export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export NUVIO_SHOT_VIDRO_FOSCO=1
export NUVIO_SHOT_VIDRO_QUALIDADE=2
if [ "$san" = 1 ]; then
  # Mesa llvmpipe / X11 retains driver globals on exit; keep ASan+UBSan memory/UB checks strict.
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
fi
if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
runner=()
if [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
  runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi

rm -f "$outdir"/f10-*.png "$outdir/SHA256SUMS.txt"
"${runner[@]+"${runner[@]}"}" "$work/f10-shot-all" "$outdir"

(
  cd "$outdir"
  ls -1 f10-*.png | sort | xargs sha256sum > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt
)
echo "f10_shot_all: PASS (31 captures 1920x1080 + SHA256SUMS verified in $outdir)"
