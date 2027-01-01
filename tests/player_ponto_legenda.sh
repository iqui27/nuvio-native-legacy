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
# Os comandos Play e Pausa do celular, como estao em app.c.
sed -n '/^    case COMP_CMD_PLAY:/,/^      break;/p' "${APP:-src/app.c}" > "$dir/cmd.inc"
grep -q player_pausado "$dir/cmd.inc"
# O que o celular recebe: decide se ele mostra Pausar ou Continuar.
sed -n '/^ *st\.tocando = player_/p' "${APP:-src/app.c}" > "$dir/estado.inc"
[ -s "$dir/estado.inc" ]
# O teste de audio de Ajustes, idem.
sed -n '/^static int eqPlayerTocando(void) { return player/p; /^static int eqPlayerPausado(void) { return [^0]/p; /^static void eqPlayerPausar(int p) { player/p; /^static void eqModalFechar(/,/^}/p; /^static void eqAbrirTesteModal(/,/^}/p' \
  "${EQUIP:-src/ajustes_r2_equip.inc}" > "$dir/equip.inc"
# Os ramos do Android, da LG e da Samsung do mesmo player.c.
for ramo in ${RAMOS:-ANDROID WEBOS TPK}; do
  cc "${flags[@]}" -DTESTE_$ramo -I"$dir" ${extra[@]+"${extra[@]}"} -c tests/player_ponto_legenda.c -o "$dir/teste.o"
  cc "${flags[@]}" "$dir"/obj/*.o tests/player_android_coto.c "$dir/teste.o" "$dir/video.o" -o "$dir/test" "${libs[@]}"
  rm -rf "$NUVIO_DADOS"; mkdir -p "$NUVIO_DADOS"
  echo "== $ramo"
  "$dir/test"
done
