#!/usr/bin/env bash
# Regras da Ilha na TV (Fluxo 01): primeiro "+" persistido antes da resposta e
# AZUL/CH+ nos avisos com o relogio desligado. Ver tests/fluxo01_ilha_regras.c.
# O app inteiro com GL (o build de tests/farol_shot.sh); no Linux com docker,
# pela imagem nuvio-build:2.1, como tests/fluxo01_ilha_shot.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ilha-regras.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/saida"
if [[ $(uname -s) == Darwin ]]; then
  FAROL_SHOT_FONTE=tests/fluxo01_ilha_regras.c \
  FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:-}" \
    bash tests/farol_shot.sh "$tmp/saida" 2>&1 | tee "$tmp/log"
elif [[ -n "${NUVIO_SEM_DOCKER:-}" ]] || ! command -v docker >/dev/null 2>&1; then
  FAROL_SHOT_FONTE=tests/fluxo01_ilha_regras.c \
  FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:--std=gnu11} -Wl,--wrap=SDL_GetTicks -Wl,--wrap=time" \
    bash tests/farol_shot.sh "$tmp/saida" 2>&1 | tee "$tmp/log"
else
  shot_cflags="${FAROL_SHOT_CFLAGS:--std=gnu11} -Wl,--wrap=SDL_GetTicks -Wl,--wrap=time"
  docker run --rm -v "$PWD":/work -v "$tmp":/saida -w /work --user "$(id -u):$(id -g)" \
    -e FAROL_SHOT_FONTE=tests/fluxo01_ilha_regras.c -e FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
    -e FAROL_SHOT_CFLAGS="$shot_cflags" \
    -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp \
    nuvio-build:2.1 bash tests/farol_shot.sh /saida/saida 2>&1 | tee "$tmp/log"
fi
if grep -q "farol_shot: AVISO" "$tmp/log"; then
  echo "fluxo01_ilha_regras: AVISO - sem GL; nao rodou" >&2
  exit 0
fi
grep -q "fluxo01_ilha_regras: ok" "$tmp/log"
echo "PASS: fluxo01_ilha_regras"
