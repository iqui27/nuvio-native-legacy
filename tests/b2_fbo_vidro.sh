#!/bin/bash
# B2: teste FBO GLES2 1920x1080 (ordem de FBOs, descarte de anexos e cache de vidro).
#   bash tests/b2_fbo_vidro.sh
#   CC=clang SANITIZE=1 bash tests/b2_fbo_vidro.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-b2-fbo.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/obj"
sources=(tests/b2_fbo_vidro.c)
for source in src/*.c src/dts/*.c; do
  [ "$source" != src/main.c ] && sources+=("$source")
done
cc_bin="${CC:-cc}"
flags=(-O1 -g -Isrc -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi
runner=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  jobs="${JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || echo 4)}"
else
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a cflags <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${cflags[@]}")
  libs+=(-ldl -pthread -lm)
  jobs="${JOBS:-$(nproc 2>/dev/null || echo 4)}"
  if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
  if [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
    if command -v xvfb-run >/dev/null 2>&1; then
      export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
      runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
    else
      export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"
    fi
  fi
fi
printf '%s\0' "${sources[@]}" | xargs -0 -P "$jobs" -I{} bash -c '
  src_file="$1"; shift
  work_dir="$1"; shift
  cc_bin="$1"; shift
  obj="$work_dir/obj/${src_file//\//_}.o"
  exec "$cc_bin" "$@" -c "$src_file" -o "$obj"
' _ {} "$work" "$cc_bin" "${flags[@]}"
objs=()
for src_file in "${sources[@]}"; do
  objs+=("$work/obj/${src_file//\//_}.o")
done
"$cc_bin" "${flags[@]}" "${objs[@]}" -o "$work/test" "${libs[@]}"
"${runner[@]}" "$work/test"
