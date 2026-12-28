#!/bin/bash
# Login [spec] (Fluxo 00, Lote 1): transicoes, foco e erros. Ver o cabecalho de
# tests/fluxo00_lote1.c. Sem janela, sem rede, sem conta. Sem SDL no host,
# reexecuta no Docker nuvio-build:2.1 (NUVIO_SEM_DOCKER=1 desliga).
#   bash tests/fluxo00_lote1.sh
set -eu
cd "$(dirname "$0")/.."
if ! pkg-config --exists sdl2 2>/dev/null && ! command -v sdl2-config >/dev/null && [ -z "${NUVIO_SEM_DOCKER:-}" ] && command -v docker >/dev/null; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" -e NUVIO_SEM_DOCKER=1 \
    nuvio-build:2.1 bash tests/fluxo00_lote1.sh
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fluxo00-lote1-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
flags=(-O1 -g -Isrc -Wall -Wextra -Werror)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# ld64 nao tem --gc-sections; -dead_strip e o equivalente.
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
if pkg-config --exists sdl2 SDL2_image 2>/dev/null; then
  flags+=($(pkg-config --cflags sdl2 SDL2_image))
elif command -v sdl2-config >/dev/null; then
  flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
fi
cc "${flags[@]}" -ffunction-sections -fdata-sections \
  tests/fluxo00_lote1.c src/qr.c "$gc" -o "$tmp/fluxo00-lote1" -lm
"$tmp/fluxo00-lote1"
# #737: as duas chamadas de blocoEstado da vista de estado do QR — a de medida
# (desenhar=0) e a de desenho — levam as linhas de detalhe. Cair so uma e o
# cartao nasce com a altura errada ou sem a evidencia.
n=$(awk '/^static void desenharEstadoQr/,/^}/' src/login.c | grep -c 'blocoEstado([^;]*extra1, extra2')
[ "$n" -eq 2 ] || { echo "fluxo00_lote1: blocoEstado sem extra1/extra2 na vista de erro ($n/2)" >&2; exit 1; }
echo "fluxo00_lote1: detalhe do erro ligado na medida e no desenho"
