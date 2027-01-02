#!/bin/bash
# One integration binary exercises settings, real Sources geometry and GL output.
set -eu
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
work=$(mktemp -d "$TMPDIR/nv-ui-sizing.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/data"
export UI_SIZING_OUT="${UI_SIZING_OUT:-$work/out}"
mkdir -p "$NUVIO_DADOS" "$UI_SIZING_OUT"
unset NUVIO_TAMANHO_UI

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c|src/streams.c) continue;; esac
  sources+=("$source")
done

if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf gl zlib) -D_GNU_SOURCE"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf gl zlib) -lm -lpthread -ldl"
fi

if [ -n "${NUVIO_TEST_OBJS:-}" ]; then
  objs=()
  for o in "$NUVIO_TEST_OBJS"/*.o; do
    case "$o" in *src_streams_c.o) continue;; esac
    objs+=("$o")
  done
else
  objs=("${sources[@]}")
fi

${CC:-cc} "${objs[@]}" tests/ui_sizing_settings.c tests/ui_sizing.c -Isrc -o "$work/test" \
  -O1 -g ${EXTRA_CFLAGS:-} "${cflags[@]}" "${libs[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined >"$work/build.log" 2>&1 || { tail -40 "$work/build.log"; exit 1; }

run_gl() {
  if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
    SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1920x1080x24 +extension GLX" "$@"
  else
    "$@"
  fi
}

run_gl "$work/test" --baseline
cp "$UI_SIZING_OUT/sources-100.png" "$UI_SIZING_OUT/baseline-100.png"
run_gl "$work/test"
for pair in '0 1' '43 1.15' '55 1' '65 1' '75 1' '85 1'; do
  read -r inches factor <<< "$pair"
  "$work/test" --auto "$inches" "$factor"
done
base100="$UI_SIZING_OUT/baseline-100.png"
png100="$UI_SIZING_OUT/sources-100.png"
png85="$UI_SIZING_OUT/sources-85.png"
for png in "$base100" "$png100" "$png85"; do
  [ -s "$png" ] || { echo "ui_sizing.sh: FAIL missing or empty $png"; exit 1; }
done
cmp -s "$base100" "$png100" || { echo 'ui_sizing.sh: FAIL 100% differs from explicit 100% baseline'; exit 1; }
rc=0
cmp -s "$png100" "$png85" || rc=$?
[ "$rc" -eq 1 ] || { echo "ui_sizing.sh: FAIL 85% not distinct from 100% (cmp rc=$rc)"; exit 1; }
echo '100%: pixel-identical to explicit baseline; 85% visually distinct'
