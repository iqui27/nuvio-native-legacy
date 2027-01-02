#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-regressao.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
# Exercita o desenho compartilhado pelos dois caminhos do OSD sem GL.
sed -n '/^static void desenharLegendaExterna(void) {/,/^}/p' src/player.c > "$tmp/desenho.inc"
cat > "$tmp/teste.c" <<'C'
#include <assert.h>
static int painel, estilo, legSobreVeu, desenhos;
static float gfx_osd_mult = 0.5f;
static int pausao_visivel(void) { return painel; }
static int faixas_estilo_topo(void) { return estilo; }
static int telefoneui_ativo(void) { return 0; }
static void desenharLegendaExternaCorpo(void) {
  assert(gfx_osd_mult == 1.0f);
  desenhos++;
}
#include "desenho.inc"
int main(void) {
  desenharLegendaExterna();
  assert(desenhos == 1);
  painel = 1;
  desenharLegendaExterna();
  assert(desenhos == 1 && gfx_osd_mult == 0.5f);
  painel = 0;
  desenharLegendaExterna();
  assert(desenhos == 2);
  estilo = 1;
  desenharLegendaExterna();
  assert(desenhos == 2);
  legSobreVeu = 1;
  desenharLegendaExterna();
  assert(desenhos == 3 && gfx_osd_mult == 0.5f);
}
C
cc -std=c11 "$tmp/teste.c" -o "$tmp/teste"
"$tmp/teste"
