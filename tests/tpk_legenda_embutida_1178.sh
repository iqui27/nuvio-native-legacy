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

  // Linha do player sem par e com ordinal DESLOCADO (a TV omitiu uma faixa
  // antes dela): o idioma contradiz, entao nao e a mesma faixa — a omitida
  // nao pode ser descartada como duplicada dela.
  {
    MkvFaixa fx2[] = {
      {.tipo=1, .codec="V_MPEG4/ISO/AVC"},
      {.tipo=17, .codec="S_TEXT/ASS", .idioma="eng"},   // ordinal 0, a TV nao lista
      {.tipo=17, .codec="S_TEXT/ASS", .idioma="spa"},   // ordinal 1, a TV lista como idx 0
      {.tipo=17, .codec="S_TEXT/UTF8", .idioma="fra"}   // ordinal 2, a TV nao lista
    };
    memset(leg, 0, sizeof leg);
    leg[0].numero = 0; leg[0].ordinalMkv = 0;  // idx da TV, deslocado: vale pela spa (ordinal 1)
    snprintf(leg[0].idioma, sizeof leg[0].idioma, "spa");
    n = faixasmkv_acrescentar_texto(leg, 1, 8, fx2, 4);
    // eng entra — e a omitida do cenario, o que importa: sem a guarda de
    // idioma ela era descartada como duplicada da linha deslocada. spa
    // duplica (o ordinal guardado na linha nao tem como apontar para ela;
    // cosmético, as duas entradas tocam a mesma faixa). fra entra.
    assert(n == 4);
    assert(!strcmp(leg[1].idioma, "eng") && leg[1].ordinalMkv == 0);
    assert(!strcmp(leg[2].idioma, "spa") && leg[2].ordinalMkv == 1);
    assert(!strcmp(leg[3].idioma, "fra") && leg[3].ordinalMkv == 2);
  }

  // Cenario principal do relato, sem deslocamento: a TV lista o comeco e o
  // ordinal da linha sem par e exato. Nada duplica.
  {
    MkvFaixa fx3[] = {
      {.tipo=1, .codec="V_MPEG4/ISO/AVC"},
      {.tipo=17, .codec="S_TEXT/ASS", .idioma="eng"},
      {.tipo=17, .codec="S_TEXT/ASS", .idioma="eng", .nome="SDH"},
      {.tipo=17, .codec="S_TEXT/ASS", .idioma="pt-BR"},
      {.tipo=17, .codec="S_TEXT/ASS", .idioma="spa"}
    };
    memset(leg, 0, sizeof leg);
    // TV listou as 3 primeiras; as duas eng ficaram sem par (idioma nao unico).
    for (int q = 0; q < 3; q++) {
      leg[q].numero = q; leg[q].ordinalMkv = q;
      snprintf(leg[q].idioma, sizeof leg[q].idioma, "%s", fx3[q + 1].idioma);
    }
    n = faixasmkv_acrescentar_texto(leg, 3, 8, fx3, 5);
    assert(n == 4);
    assert(!strcmp(leg[3].idioma, "spa") && leg[3].ordinalMkv == 3);
  }

  printf("tpk_legenda_embutida_1178: ok\n");
  return 0;
}
EOF
cc -Isrc -I/opt/homebrew/include "$DIR/t.c" src/faixasmkv.c src/linguas.c src/audioinfo.c \
  -o "$DIR/t" -O1 -Wall -Wno-deprecated-declarations
"$DIR/t"
echo "PASS tpk_legenda_embutida_1178"
