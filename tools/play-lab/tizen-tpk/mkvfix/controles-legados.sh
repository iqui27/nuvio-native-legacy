#!/bin/bash
# Somente para a bancada, a partir da raiz da revisão.
# As duas fixtures originais, incluindo suas asserções, permanecem intactas.
set -eo pipefail
umask 077
rc=0
work=$(mktemp -d /tmp/legado.XXXXXXXX)
trap 'rm -r -- "$work"' EXIT
for t in tpk-mp4-mkvfix-legendas tpk_seek_segurado; do
  if [[ "$t" == tpk_seek_segurado ]]; then
    cat tests/tpk_ling_stub.h > "$work/complemento.c"
    grep '^void mkvfix_adiantar' tests/tpk-mp4-mkvfix-legendas.c >> "$work/complemento.c"
  else
    grep -Ev '^(int ling_regiao_pref|int ling_regioes_rotulo)' tests/tpk_ling_stub.h > "$work/complemento.c"
  fi
  echo "START $t"
  if "${CC:-cc}" -O1 -g -Wall -DNV_TPK -DNV_DOADOR_TEST -Isrc $(sdl2-config --cflags) \
    "tests/$t.c" "$work/complemento.c" tests/mkvfix_mp4_stub.c src/video_tpk.c src/tpk45.c \
    src/dts/doador_tpk.c tests/doador_tpk_stub.c src/audioext.c src/video_modo.c src/vazao.c \
    src/velocidade.c src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c \
    tests/dts_tpk_stub.c src/farolerro.c src/farolanel.c src/fontesonda.c \
    -lpthread $(sdl2-config --libs) -lm -o "$work/$t" >"$work/log" 2>&1 && "$work/$t" >>"$work/log" 2>&1; then
    echo "PASS $t"
    grep -E 'ok  H |^tpk-.*: ok$|^ok  [ABC] .*held' "$work/log" || true
  else
    echo "FAIL $t"
    grep -E 'undefined reference|error:|^FAIL|^tpk-.*FAIL' "$work/log" | head -24 || true
    rc=1
  fi
done
exit $rc
