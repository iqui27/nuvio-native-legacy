#!/bin/bash
# Fluxo 01 · Lote 1: as 22 capturas 1920x1080 do CAPTURE-MAP, com o desenho de
# producao (home.c + homem6.c) e fixture sem rede. Nao entra na suite
# (testa-tudo.sh pula *_shot.sh): precisa de janela GL e de olho humano.
#
#   NV_F01_ARTE=<componentes2.lib-assets-2> bash tests/fluxo01_lote1_shot.sh <saida> [specId ...]
#
# NV_F01_ARTE e a pasta de artes do pacote do lote (f01/, cw/); ela nao entra
# no repositorio. Sem ela, as artes de deploy/app/art.
# Cada cena roda num processo com NUVIO_DADOS proprio: o limite de fileiras do
# aviso de fim (p4v0gL/A5XOip) oculta fileiras e nao pode vazar para as outras.
set -euo pipefail
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nv-f01-lote1}"
shift || true
mkdir -p "$saida"
bin="${NV_F01_BIN:-}"
build=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f01-shot-build.XXXXXX")
trap 'rm -rf "$build"' EXIT
if [ -z "$bin" ]; then
  sources=()
  for source in src/*.c src/dts/*.c; do
    [ "$source" = src/main.c ] && continue
    sources+=("$source")
  done
  case "$(uname -s)" in
    Darwin) libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
            incs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
            defs=() ;;
    # Linux: o mesmo GLES2/EGL do tools/linux.sh (o dialeto da TV).
    *)      libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl)
            incs=($(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
            defs=(-DNV_LINUX_DESKTOP) ;;
  esac
  # Um objeto por fonte, em paralelo; depois o link.
  sources+=(tests/fluxo01_lote1_shot.c)
  jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)
  if ! printf '%s\n' "${sources[@]}" | xargs -P "$jobs" -I{} sh -c \
      'o="$1/$(echo "$2" | tr / _).o"; shift 2; cc -c "$0" -o "$o" "$@"' {} "$build" {} \
      -Isrc "${incs[@]}" ${defs[@]+"${defs[@]}"} -O1 -g ${NV_CFLAGS:-} -Wno-deprecated-declarations \
      -Wno-macro-redefined \
      >"$build/build.log" 2>&1 ||
     ! cc "$build"/*.o -o "$build/shot" "${libs[@]}" >>"$build/build.log" 2>&1; then
    cat "$build/build.log" >&2
    exit 1
  fi
  bin="$build/shot"
fi
specs=("$@")
if [ ${#specs[@]} -eq 0 ]; then
  specs=(Tetvd MM6l2 B9tD42 oT09L H2DHpT A3hG4P p4v0gL wClgk bjoPF aBQAm apncr m1XN3K J04Sv3 A5XOip
         wsNPX GgRmS BdW3F S5TLuy hSVrI j5dc5 gsxtH saEGY)
fi
rc=0
for s in "${specs[@]}"; do
  dados=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f01-shot.XXXXXX")
  if ! NUVIO_DADOS="$dados" "$bin" "$saida" "$s" 2>"$dados/err.log" | tee "$dados/out.log" | grep "^\[f01\] $s"; then
    echo "[f01] $s FALHOU" >&2; tail -n 20 "$dados/out.log" "$dados/err.log" >&2; rc=1
  fi
  rm -rf "$dados"
done
exit $rc
