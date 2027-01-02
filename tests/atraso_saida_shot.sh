#!/bin/bash
# Capturas do atraso por saída (O29): a régua do player e Saídas de áudio nos
# Ajustes, do código real. Linux, fora da suíte (precisa de janela GL).
#   xvfb-run -a bash tests/atraso_saida_shot.sh /tmp/o29
set -eu
cd "$(dirname "$0")/.."
saida="${1:-/tmp/o29}"; mkdir -p "$saida"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-o29.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags="-DNV_LINUX_DESKTOP -O1 -Isrc -w $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl)"
libs="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl) -lz -lm -ldl -lpthread"
export flags work
printf '%s\n' src/*.c src/dts/*.c | grep -v -e '^src/main\.c$' -e '^src/faixas\.c$' -e '^src/ajustes\.c$' |
  xargs -P 4 -I{} bash -c 'cc $flags -c "$1" -o "$work/$(echo "$1" | tr / _).o"' _ {}
cc $flags -c src/faixas.c -o "$work/normal_faixas.o"
cc $flags -c src/ajustes.c -o "$work/normal_ajustes.o"
# faixas.c no Android chama a ponte JNI, que aqui não existe: tudo devolve 0.
for f in video_tpk_queimada video_tpk_doador_na_queima video_tpk_tba_linhas video_tpk_tba_rotulo video_tpk_leg_oculta \
  video_tpk_queimar_desejada video_tpk_tba_soltar video_tpk_queimar_voltou video_tpk_queimar_aviso \
  video_tpk_queimar_tirar_main video_tpk_leg_queimavel video_tpk_tba_passo tbq_ativo; do
  echo "long $f(void) { return 0; }"
done > "$work/stubs.c"
cc -c "$work/stubs.c" -o "$work/stubs.o"
cc $flags -DNV_ANDROID -DNV_ANDROID_AUDIO_DELAY_EXPERIMENT=1 tests/atraso_saida_shot_player.c "$work/stubs.o" \
  "$work"/src_*.o "$work/normal_ajustes.o" -o "$work/player" $libs
cc $flags -DNV_SOM_SAIDA_TESTE -DNV_TESTE_TECLADOCEL tests/atraso_saida_shot_ajustes.c \
  "$work"/src_*.o "$work/normal_faixas.o" -o "$work/ajustes" $libs
for t in player ajustes; do
  mkdir -p "$work/dados-$t"
  NUVIO_DADOS="$work/dados-$t" NUVIO_EQUIP_SEM_AUDIO=1 "$work/$t" "$saida"
done
