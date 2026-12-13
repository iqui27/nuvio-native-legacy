#!/bin/bash
# #1083 S7: estreia futura do Continuar assistindo na Home M6 real (cartao e
# destaque) e no card classico, com relogio fixo, nos cenarios normal (pt),
# virada (pt, data com ano) e longo (lituano). Ver tests/home_m6_cw_estreia.c.
#   bash tests/home_m6_cw_estreia.sh [saida_png_dir]     (SANITIZE=1 ASan+UBSan)
# Roda dentro do nuvio-build:2.1 (xvfb, GLES2 por software).
set -euo pipefail
cd "$(dirname "$0")/.."
SAIDA="${1:-}"
if [ -n "$SAIDA" ]; then mkdir -p "$SAIDA"; fi
export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
if [ -z "${DISPLAY:-}" ] && [ "$(uname -s)" != Darwin ] && command -v xvfb-run >/dev/null 2>&1; then
  exec xvfb-run -a -s "-screen 0 1920x1080x24" bash "$0" "$@"
fi
if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
build=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-m6-cw-estreia.XXXXXX")
dados=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-m6-cw-estreia-dados.XXXXXX")
trap 'rm -rf "$build" "$dados"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" = src/main.c ] && continue
  sources+=("$source")
done
sources+=(tests/home_m6_cw_estreia.c)
case "$(uname -s)" in
  Darwin)
    libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
    incs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2); defs=(-DNV_SHOT_HOOKS) ;;
  *)
    libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl)
    incs=($(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)); defs=(-DNV_LINUX_DESKTOP -DNV_SHOT_HOOKS) ;;
esac
san=()
if [ "${SANITIZE:-0}" = 1 ]; then
  san=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
fi
wrap=(-Wl,--wrap=txt_linha_corta -Wl,--wrap=txt_tracking -Wl,--wrap=badge_desenhar -Wl,--wrap=m6_ativo
      -Wl,--wrap=time -Wl,--wrap=gfx_cor -Wl,--wrap=gfx_arte_cover -Wl,--wrap=txt_desenhar_alpha)
jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)
if ! printf '%s\n' "${sources[@]}" | xargs -P "$jobs" -I{} sh -c \
    'c="$1"; b="$2"; s="$3"; shift 3; "$c" -c "$s" -o "$b/$(echo "$s" | tr / _).o" "$@"' \
    _ "${CC:-cc}" "$build" {} -Isrc "${incs[@]}" ${defs[@]+"${defs[@]}"} -O1 -g ${san[@]+"${san[@]}"} \
    -Wno-deprecated-declarations -Wno-macro-redefined > "$build/build.log" 2>&1 ||
   ! "${CC:-cc}" "$build"/*.o -o "$build/t" ${san[@]+"${san[@]}"} "${wrap[@]}" "${libs[@]}" >> "$build/build.log" 2>&1; then
  cat "$build/build.log" >&2
  exit 1
fi
rc=0
for cenario in normal virada longo; do
  rm -rf "$dados"; mkdir -p "$dados"
  NUVIO_DADOS="$dados" "$build/t" "$SAIDA" "$cenario" || rc=1
done
exit $rc
