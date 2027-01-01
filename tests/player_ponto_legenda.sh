#!/bin/bash
# O ponto pela legenda dentro do player (tests/player_ponto_legenda.c).
#   bash tests/player_ponto_legenda.sh     PLAYER=copia.c para conferir as protecoes
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ponto-legenda.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
mkdir -p "$NUVIO_DADOS"
flags=(-O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  poda=(-Wl,-dead_strip)
else
  read -r -a dep_inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a dep_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  flags+=(-std=gnu11 "${dep_inc[@]}" -DNV_LINUX_DESKTOP -w)
  libs=("${dep_libs[@]}" -ldl -pthread -lm)
  poda=(-Wl,--gc-sections "${libs[@]}")
fi
renomes=()
for nome in tocar parar pausar buscar pausa_confirmada tocando pronto ativo falhou conflito_recurso pos duracao url_atual erro_texto; do
  renomes+=("-Dvideo_$nome=nv_base_video_$nome")
done
cc "${flags[@]}" "${renomes[@]}" -c src/video.c -o "$dir/video.o"
extra=()
[ -z "${PLAYER:-}" ] || extra=(-DPLAYER_C="\"$PLAYER\"")
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/player.c|src/video.c) continue;; esac
  sources+=("$source")
done
mkdir "$dir/obj"
printf '%s\n' "${sources[@]}" > "$dir/lista"
xargs -P4 -I{} bash -c 'saida=$1/obj/$(echo "$2" | tr / _).o; shift 2; cc "$@" -o "$saida"' _ "$dir" {} "${flags[@]}" -ffunction-sections -c {} < "$dir/lista"
# O ramo do Android e o da LG do mesmo player.c.
for ramo in ANDROID WEBOS; do
  cc "${flags[@]}" -DTESTE_$ramo ${extra[@]+"${extra[@]}"} -c tests/player_ponto_legenda.c -o "$dir/teste.o"
  cc "${flags[@]}" "$dir"/obj/*.o tests/player_android_coto.c "$dir/teste.o" "$dir/video.o" -o "$dir/test" "${libs[@]}"
  rm -rf "$NUVIO_DADOS"; mkdir -p "$NUVIO_DADOS"
  echo "== $ramo"
  "$dir/test"
done
