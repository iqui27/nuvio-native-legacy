#!/bin/bash
# Começar pelo desenho C de produção (janela GL escondida e FBO):
#  1. tests/fluxo00_lote3_shot.c: as 21 pranchas em PNG 1920x1080, regras do
#     Lote 3 e varredura D-pad;
#  2. tests/comecar_regras.c: regras por evento de tecla pelo app_evento
#     (teclado, gestos fisicos de OK/Back, conclusao e tour, instalacao limpa x
#     upgrade, ajustes reais, Back da AIO, contagens) e controles dentro da
#     tela em 80..130%;
#  3. o mesmo com -DNV_TOUCH_UI so (celular): canvas retrato 1080x1920;
#  4. o mesmo com os defines reais do desktop (NV_TOUCH_UI, NV_DESKTOP_UI e,
#     no Mac, NV_DESKTOP_RELEASE como tools/mac-pacote.sh; no Linux o
#     farol_shot.sh ja poe NV_LINUX_DESKTOP como tools/linux.sh): janela real
#     900x800 e outras.
# NUVIO_J2_MATRIX=1 repete o layout com vidro desligado e ligado.
#   bash tests/comecar_shot.sh /tmp/start
set -eu
cd "$(dirname "$0")/.."
saida="${1:-/tmp/nuvio-comecar}"
mkdir -p "$saida"
saida=$(cd "$saida" && pwd)
rodar() {   # rodar <fonte> <log> [cflags]
  if [[ $(uname -s) == Darwin ]] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2; then
    FAROL_SHOT_FONTE="$1" FAROL_SHOT_CFLAGS="${3:-}" bash tests/farol_shot.sh "$saida" | tee "$2"
  else
    docker run --rm -v "$PWD":/work -v "$saida":/saida -w /work --user "$(id -u):$(id -g)" \
      -e FAROL_SHOT_FONTE="$1" -e FAROL_SHOT_CFLAGS="${3:-}" -e NUVIO_J2_MATRIX="${NUVIO_J2_MATRIX:-}" \
      -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp nuvio-build:2.1 bash tests/farol_shot.sh /saida | tee "$2"
  fi
}
rodar tests/fluxo00_lote3_shot.c "$saida/comecar_shot.log"
grep -q '^fluxo00_lote3_shot: ok$' "$saida/comecar_shot.log"
rodar tests/comecar_regras.c "$saida/comecar_regras.log" "-DCEL_VALIDADE_S=3"   # QR que vence em 3 s (regras_aio_vence)
grep -q '^comecar_regras: ok$' "$saida/comecar_regras.log"
rodar tests/comecar_regras.c "$saida/comecar_regras_toque.log" "-DNV_TOUCH_UI"
grep -q '^comecar_regras: ok$' "$saida/comecar_regras_toque.log"
desktop="-DNV_TOUCH_UI -DNV_DESKTOP_UI"
if [[ $(uname -s) == Darwin ]]; then desktop="$desktop -DNV_DESKTOP_RELEASE"; fi
rodar tests/comecar_regras.c "$saida/comecar_regras_desktop.log" "$desktop"
grep -q '^comecar_regras: ok$' "$saida/comecar_regras_desktop.log"
