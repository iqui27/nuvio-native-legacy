#!/usr/bin/env bash
# A hora e o rosto parados na direita da ilha da TV. Saida das capturas: $1. Ver tests/ilha_hora_direita.c.
# O app inteiro com GL (o build de tests/farol_shot.sh); no Linux com docker,
# pela imagem nuvio-build:2.1, como tests/fluxo01_ilha_shot.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ilha-hora-direita.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/saida"
if [[ $(uname -s) == Darwin ]]; then
  FAROL_SHOT_FONTE=tests/ilha_hora_direita.c \
  FAROL_SHOT_DEFS="-DNV_SHOT_HOOKS -DDESEMPENHO_TESTE" \
  FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:-}" \
    bash tests/farol_shot.sh "$tmp/saida" 2>&1 | tee "$tmp/log"
elif [[ -n "${NUVIO_SEM_DOCKER:-}" ]] || ! command -v docker >/dev/null 2>&1; then
  FAROL_SHOT_FONTE=tests/ilha_hora_direita.c \
  FAROL_SHOT_DEFS="-DNV_SHOT_HOOKS -DDESEMPENHO_TESTE" \
  FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:--std=gnu11} -Wl,--wrap=SDL_GetTicks -Wl,--wrap=time" \
    bash tests/farol_shot.sh "$tmp/saida" 2>&1 | tee "$tmp/log"
else
  shot_cflags="${FAROL_SHOT_CFLAGS:--std=gnu11} -Wl,--wrap=SDL_GetTicks -Wl,--wrap=time"
  docker run --rm -v "$PWD":/work -v "$tmp":/saida -w /work --user "$(id -u):$(id -g)" \
    -e FAROL_SHOT_FONTE=tests/ilha_hora_direita.c -e FAROL_SHOT_DEFS="-DNV_SHOT_HOOKS -DDESEMPENHO_TESTE" \
    -e FAROL_SHOT_CFLAGS="$shot_cflags" \
    -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp \
    nuvio-build:2.1 bash tests/farol_shot.sh /saida/saida 2>&1 | tee "$tmp/log"
fi
if grep -q "farol_shot: AVISO" "$tmp/log"; then
  echo "ilha_hora_direita: AVISO - sem GL; nao rodou" >&2
  exit 0
fi
grep -q "ilha_hora_direita: ok" "$tmp/log"
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; cp "$tmp"/saida/*.png "$1"/; fi
echo "PASS: ilha_hora_direita"
