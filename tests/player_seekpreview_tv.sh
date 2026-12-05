#!/bin/bash
# Drive the production seek confirmation without a TV backend.
set -euo pipefail
cd "$(dirname "$0")/.."
w=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-seekpreview-tv.XXXXXX")
trap 'rm -rf "$w"' EXIT
sed -n '/^static void recuarAutomatico(/,/^}/p; /^static void terminarSalto(void) {/,/^}/p' \
  src/player.c > "$w/commit.h"
cat > "$w/test.c" <<'C'
#include "creditosauto.h"
#include "seekpreview.h"
#include <assert.h>

static SeekPreview seekPreviewAudit;
static CreditosAuto creditosAuto;
static unsigned fonteAcaoGeracao = 1;
static float posSeg, posVis, posVisV, duracaoSeg = 1500;
static double scrubInicio, enviado;
static int comVideo = 1, scrubbing, scrubToque, scrubTocava, capFoco;
static int retomandoSalto, tocando, posVisSolto;
#ifdef NV_TPK
static int gesto;
#endif

#define SDL_GetTicks() 1000u
#define juntos_ativo() 0
#define juntos_ao_buscar(t) 0
#define video_pronto() 1
#define ajustes_seekr_habilitado() 1
#define miniatura_provedor() 1
#define miniatura_direto() 1
#define seekr_provedor_e(p) (p)
#define saltoOutraParte(t) 0
#define seekgesto_zerar(p) ((void)(p))
#define video_pausar(p) ((void)(p))
#define anim_clamp(t, lo, hi) fminf(fmaxf(t, lo), hi)
#define intro_auto_recuar(de, para) ((void)0)
#define posplay_recuar() ((void)0)
#define pausao_fechar() ((void)0)
#define seekr_ocioso() ((void)0)
#define legTempBusca(de, para) ((void)0)

static void buscarUsuario(double alvo) {
  creditosauto_destino(&creditosAuto, alvo);
  enviado = alvo;
}

#include "commit.h"

int main(void) {
  // Recuo de 1498 para 1478; a miniatura exibida cai dentro dos créditos.
  scrubInicio = 1498; posSeg = 1478; scrubbing = 1;
  recuarAutomatico(scrubInicio, posSeg);
  seekPreviewAudit = (SeekPreview){.cursor=1478,.pts=1481,.when=999,.generation=1,.shown=1,.direct=1};
  terminarSalto();
  assert(fabs(enviado - 1481.005) < 0.001);
  assert(creditosAuto.buscaPendente && creditosAuto.buscaRecuo);
  assert(creditosAuto.fimBusca == enviado);
  assert(creditosauto_aguardar(&creditosAuto, 1498, 1, 0, 1000));
  assert(!creditosauto_aguardar(&creditosAuto, enviado + 0.5, 1, 0, 1100));

  // Um avanço que encaixa um pouco antes do cursor segue sendo avanço.
  scrubInicio = 1470; posSeg = 1482; scrubbing = 1;
  seekPreviewAudit.cursor = 1482; seekPreviewAudit.pts = 1480;
  terminarSalto();
  assert(fabs(enviado - 1480.005) < 0.001);
  assert(creditosAuto.buscaPendente && !creditosAuto.buscaRecuo);
  return 0;
}
C
for tv in NV_WEBOS NV_TPK; do
  "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -D"$tv" \
    -I"$w" -Isrc "$w/test.c" -lm -o "$w/test"
  "$w/test"
  echo "$tv: confirmação do seek e proteção de créditos passaram"
done
