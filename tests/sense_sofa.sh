#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do modo multi-perfil no sofa, Noite em familia e politica pura (Onda 3 C).
#   bash tests/sense_sofa.sh
#   SANITIZE=1 bash tests/sense_sofa.sh
set -euo pipefail
cd "$(dirname "$0")/.."

if grep -n '_Thread_local' src/sensesofa.c src/sensesofa.h src/sensepolitica.c src/sensepolitica.h; then
  echo "sense_sofa: FALHA (_Thread_local encontrado)" >&2
  exit 1
fi
if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' \
     src/sensesofa.c src/sensesofa.h src/sensepolitica.c src/sensepolitica.h; then
  echo "sense_sofa: FALHA (log encontrado em sensesofa/sensepolitica)" >&2
  exit 1
fi

flags=(-std=gnu11 -O1 -g -Isrc -DNV_MAPA_PURO -pthread -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

bin="$(mktemp "$TMPDIR/nuvio-sense-sofa.XXXXXX")"
mapa_obj="$(mktemp "$TMPDIR/nuvio-sense-sofa-mapa.XXXXXX.o")"
dir="$(mktemp -d "$TMPDIR/nuvio-sense-sofa-dir.XXXXXX")"
trap 'rm -rf "$bin" "$mapa_obj" "$dir"' EXIT

# Compila src/mapa.c com -Wno-format-truncation (aviso pre-existente no legado),
# mantendo -Wall -Wextra -Werror estritos nos modulos da Onda 3 e no teste.
mapa_flags=()
if [[ $(cc --version) != *clang* ]]; then mapa_flags+=(-Wno-format-truncation); fi
cc "${flags[@]}" "${mapa_flags[@]}" -c src/mapa.c -o "$mapa_obj"
cc "${flags[@]}" tests/sense_sofa.c src/perfis.c src/admin.c src/perfilinfantil.c \
  src/js.c src/jsw.c src/sensepolitica.c src/sensesofa.c src/senseacao.c \
  src/farolacha.c src/farolgosto.c src/farolficha.c "$mapa_obj" -lm -o "$bin"

NUVIO_TESTE_DIR="$dir" "$bin"
NUVIO_TESTE_DIR="$dir" "$bin" cache
echo "sense_sofa: tudo ok (SANITIZE=${SANITIZE:-0})"
