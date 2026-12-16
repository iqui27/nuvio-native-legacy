#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes da Onda 3 Lote D: senseregras, sensepolitica (5 presets + frase livre),
# integracao em senseacao, farolacha, farolbusca e sanitizacao estatica.
#   bash tests/sense_regras.sh
#   SANITIZE=1 bash tests/sense_regras.sh
set -euo pipefail
cd "$(dirname "$0")/.."

if grep -n '_Thread_local' \
     src/senseregras.c src/senseregras.h \
     src/sensepolitica.c src/sensepolitica.h \
     src/farolgostoui.c src/farolgostoui.h; then
  echo "sense_regras: FALHA (_Thread_local encontrado)" >&2
  exit 1
fi
if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' \
     src/senseregras.c src/senseregras.h \
     src/sensepolitica.c src/sensepolitica.h \
     src/farolgostoui.c src/farolgostoui.h; then
  echo "sense_regras: FALHA (log encontrado)" >&2
  exit 1
fi

flags=(-std=gnu11 -O1 -g -Isrc -DNV_MAPA_PURO -pthread -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

bin="$(mktemp "$TMPDIR/nuvio-sense-regras.XXXXXX")"
mapa_obj="$(mktemp "$TMPDIR/nuvio-sense-regras-mapa.XXXXXX.o")"
dir="$(mktemp -d "$TMPDIR/nuvio-sense-regras-dir.XXXXXX")"
trap 'rm -rf "$bin" "$mapa_obj" "$dir"' EXIT

# Compila src/mapa.c com -Wno-format-truncation (legado), mantendo -Werror
# estrito nos modulos da Onda 3 e no proprio teste.
mapa_flags=()
if [[ $(cc --version) != *clang* ]]; then mapa_flags+=(-Wno-format-truncation); fi
cc "${flags[@]}" "${mapa_flags[@]}" -c src/mapa.c -o "$mapa_obj"
cc "${flags[@]}" tests/sense_regras.c \
  src/senseregras.c src/sensepolitica.c src/sensesofa.c src/senseacao.c \
  src/farolacha.c src/farolbusca.c src/farolbuscaparse.c \
  src/farolgosto.c src/farolficha.c \
  src/perfis.c src/admin.c src/perfilinfantil.c \
  src/js.c src/jsw.c src/redeurl.c "$mapa_obj" -lm -o "$bin"

NUVIO_TESTE_DIR="$dir" "$bin"
echo "sense_regras: tudo ok (SANITIZE=${SANITIZE:-0})"
