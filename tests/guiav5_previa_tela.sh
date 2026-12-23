#!/bin/bash
# A previa do Guia em tela cheia: furo aberto com a luz do ambiente pendente e cena
# parada com os mesmos pixels das passadas. Linux (Mesa por software, xvfb).
#   bash tests/guiav5_previa_tela.sh
#   BASE=/arvore/antiga bash tests/guiav5_previa_tela.sh   compara tambem com ela
set -eu
cd "$(dirname "$0")/.."
if [ "$(uname -s)" = Darwin ]; then echo "so no Linux (--wrap do ld)"; exit 0; fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-g5-previa.XXXXXX")
trap 'rm -rf "$work"' EXIT
aqui=$PWD
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
read -r -a cflags <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
montar() {   # montar SAIDA ARVORE [flags]
  local sai=$1 arv=$2; shift 2
  local flags=(-O1 -g -w "-I$arv/src" -Wno-deprecated-declarations -DNV_LINUX_DESKTOP "${cflags[@]}" "$@"
    "-DGUIA_UNDER_TEST=\"$arv/src/guia.c\"" "-DGUIAV5_UNDER_TEST=\"$arv/src/guiav5ui.c\"")
  mkdir -p "$work/$sai.o"
  { for f in "$arv"/src/*.c "$arv"/src/dts/*.c; do
      case "$f" in */src/main.c|*/src/guia.c|*/src/guiav5ui.c) continue;; esac
      printf '%s\0' "$f"
    done; printf '%s\0' "$aqui/tests/guiav5_previa_tela.c"; } |
    xargs -0 -P "${JOBS:-8}" -I{} bash -c 'f=$1; d=$2; shift 2; exec cc "$@" -c "$f" -o "$d/$(echo "${f#/}" | tr / _).o"' _ {} "$work/$sai.o" "${flags[@]}"
  cc "$work/$sai.o"/*.o -o "$work/$sai" -Wl,--wrap=SDL_GetTicks,--wrap=SDL_GetTicks64,--wrap=time,--wrap=SDL_GetPerformanceCounter,--wrap=SDL_GetPerformanceFrequency "${libs[@]}" -ldl -pthread -lm
}
# Sem rede: a grade e a semeada, igual nos dois lados.
export http_proxy=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 all_proxy=http://127.0.0.1:9
export LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
# Cada execucao com os proprios dados: as duas de um par rodam ao mesmo tempo.
rodar() { local d; d=$(mktemp -d "$work/dados.XXXXXX"); NUVIO_DADOS="$d" xvfb-run -a -s "-screen 0 1920x1080x24" "$work/$1"; }
par() {   # par NOME ESCRITOR LEITOR: quadro a quadro, por FIFO
  local fifo="$work/fifo" log="$work/par.log"
  rm -f "$fifo"; mkfifo "$fifo"
  echo "== $1"
  (cd "$aqui"; export PAPEL=escreve QUADROS="$fifo"; [ "$2" = novo ] && export CENA=0; rodar "$2" > "$work/escreve.log" 2>&1) &
  if ! PAPEL=le QUADROS="$fifo" rodar "$3" > "$log" 2>&1; then falhou=1; fi
  wait $! || true
  grep -a "^\[media\|quadro\|vidro fosco\|FALHOU\|cena:\|Assert" "$log" || tail -5 "$log"
  if [ "${CONTAS:-0}" = 1 ]; then echo "-- do outro lado"; grep -a "^\[media" "$work/escreve.log"; fi
}
falhou=0
montar novo "$aqui"
[ -z "${BASE:-}" ] || montar base "$BASE" -DGUIAV_BASE
CASOS=${CASOS:-furo previa sem}   # um pedaco so: CASOS=sem bash tests/guiav5_previa_tela.sh
quem=novo; [ -z "${BASE:-}" ] || quem=base
for caso in $CASOS; do case $caso in
furo)
  echo "== furo com a luz pendente"
  PAPEL=furo VIVO=1 LUZ=1 rodar novo > "$work/furo.log" 2>&1 || falhou=1
  grep -a "alto direito\|FALHOU\|Assert\|grade parada" "$work/furo.log" || tail -5 "$work/furo.log"
  if [ -n "${BASE:-}" ]; then
    echo "== furo na base (esperado: falha)"
    PAPEL=furo VIVO=1 LUZ=1 rodar base > "$work/furo.log" 2>&1 || true
    grep -a "alto direito\|FALHOU\|Assert\|grade parada" "$work/furo.log" || tail -5 "$work/furo.log"
  fi;;
previa) VIVO=1 LUZ=0 par "previa no ar: passadas ($quem) x cena parada" $quem novo;;
sem)    VIVO=0 LUZ=1 par "sem previa: passadas ($quem) x cena parada" $quem novo;;
*) echo "caso desconhecido: $caso"; exit 2;;
esac; done
exit $falhou
