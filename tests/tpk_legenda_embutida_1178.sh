#!/bin/bash
# #1178: no .tpk da Samsung o player nativo omite faixas de legenda de texto
# embutidas (o teto dele, medido nas 27 primeiras de um MKV com 41, ou codec
# fora do demux) e elas sumiam do menu. video_tpk.c reincorpora as faltantes
# pelo cabecalho do MKV (faixasmkv_acrescentar_texto, o mesmo da LG na #510) e
# o overlay do app desenha. Sem rede, sem player: o fixture monta a lista como
# a TV a montaria e confere o resultado.
#   bash tests/tpk_legenda_embutida_1178.sh
set -eu
cd "$(dirname "$0")/.."
grep -q 'faixasmkv_acrescentar_texto(faixaLeg, nLeg, MAX_FAIXAS, mkvFx, mkvN)' src/video_tpk.c
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-1178.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
cat > "$DIR/t.c" <<'EOF'
#include "faixasmkv.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
const char *i18n(const char *s) { return s; }
int main(void) {
  // MKV de anime: 5 legendas de texto, o player da TV listou so as 3
  // primeiras (teto). pt-BR e a 4a do arquivo — exatamente o cenario do
  // relato: some da lista da TV, existe no computador.
  MkvFaixa fx[] = {
    {.tipo=1, .codec="V_MPEG4/ISO/AVC"},
    {.tipo=17, .codec="S_TEXT/ASS", .idioma="eng", .nome="Full"},
    {.tipo=17, .codec="S_TEXT/ASS", .idioma="eng", .nome="Signs & Songs"},
    {.tipo=17, .codec="S_TEXT/UTF8", .idioma="spa"},
    {.tipo=17, .codec="S_TEXT/ASS", .idioma="pt-BR", .nome="Full"},
    {.tipo=17, .codec="S_TEXT/UTF8", .idioma="jpn"}
  };
  VideoFaixa leg[8];
  int n, i;

  // A TV listou 3, e o casamento pelo cabecalho saiu (codec e ordinal certos):
  // nada duplica, pt-BR e japones entram no fim.
  memset(leg, 0, sizeof leg);
  for (i = 0; i < 3; i++) {
    leg[i].numero = i; leg[i].ordinalMkv = i;
    snprintf(leg[i].codec, sizeof leg[i].codec, "%s", fx[i + 1].codec);
    snprintf(leg[i].idioma, sizeof leg[i].idioma, "%s", fx[i + 1].idioma);
  }
  n = faixasmkv_acrescentar_texto(leg, 3, 8, fx, 6);
  assert(n == 5);
  assert(!strcmp(leg[3].idioma, "pt-BR") && leg[3].ordinalMkv == 3);
  assert(!strcmp(leg[4].idioma, "jpn") && leg[4].ordinalMkv == 4);
  for (i = 3; i < n; i++) assert(leg[i].numero < 0);

  // As duas inglesas nao casaram pelo idioma unico (duas no mesmo idioma):
  // linhas do player com codec VAZIO e o ordinal da TV, que sem faixa de
  // imagem no arquivo e o ordinal do arquivo. Nao podem duplicar.
  memset(leg, 0, sizeof leg);
  for (i = 0; i < 3; i++) {
    leg[i].numero = i; leg[i].ordinalMkv = i;
    snprintf(leg[i].idioma, sizeof leg[i].idioma, "%s", fx[i + 1].idioma);
  }
  n = faixasmkv_acrescentar_texto(leg, 3, 8, fx, 6);
  assert(n == 5);
  assert(!strcmp(leg[3].idioma, "pt-BR"));
  assert(!strcmp(leg[4].idioma, "jpn"));

  // Idempotente: rodar de novo sobre a lista cheia nao acrescenta nada.
  assert(faixasmkv_acrescentar_texto(leg, n, 8, fx, 6) == n);

  printf("tpk_legenda_embutida_1178: ok\n");
  return 0;
}
EOF
cc -Isrc -I/opt/homebrew/include "$DIR/t.c" src/faixasmkv.c src/linguas.c src/audioinfo.c \
  -o "$DIR/t" -O1 -Wall -Wno-deprecated-declarations
"$DIR/t"
echo "PASS tpk_legenda_embutida_1178"
