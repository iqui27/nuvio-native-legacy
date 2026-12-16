#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do motor conversacional e executor reversivel do Nuvio Sense (Onda 2).
#   bash tests/sense_acao.sh
#   SANITIZE=1 bash tests/sense_acao.sh
set -euo pipefail
cd "$(dirname "$0")/.."

if grep -n '_Thread_local' src/senseacao.c src/senseacao.h; then
  echo "sense_acao: FALHA (_Thread_local encontrado)" >&2
  exit 1
fi
if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' \
     src/senseacao.c src/senseacao.h; then
  echo "sense_acao: FALHA (log encontrado em src/senseacao.c/.h)" >&2
  exit 1
fi

flags=(-O1 -g -Isrc -pthread -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-acao.XXXXXX")"
trap 'rm -rf "$work"' EXIT
link=()
sistema="$(uname -s)"
if [ "$sistema" = Darwin ] && [ -f /opt/homebrew/include/SDL2/SDL.h ]; then
  flags+=(-I/opt/homebrew/include)
fi
cc "${flags[@]}" -c src/senseacao.c -o "$work/senseacao.o"
if [ "$sistema" = Darwin ]; then
  # Mach-O exige liberar os hooks fracos ausentes no executavel isolado.
  # Referencias fortes continuam obrigatorias.
  weak="$(nm -um "$work/senseacao.o" | awk '$2 == "weak" && $3 == "external" {print $4}')"
  while IFS= read -r sim; do
    if [ -n "$sim" ]; then link+=("-Wl,-U,$sim"); fi
  done <<< "$weak"
fi

cc "${flags[@]}" tests/sense_acao.c "$work/senseacao.o" src/js.c src/idioma.c "${link[@]}" -lm -o "$work/teste"
"$work/teste"

# r4905933702: Salvos reais (src/salvos.c + src/salvosorg.c gravando em disco),
# com cat_copiar_por_id e no fallback sem ele.
for f in salvos salvosorg; do
  cc "${flags[@]}" -Wno-error -c "src/$f.c" -o "$work/$f.o"
done
for variante in comid semid; do
  extra=()
  [ "$variante" = semid ] && extra+=(-DSENSE_ACAO_SEM_COPIAR_POR_ID)
  mkdir -p "$work/salvos-$variante"
  cc "${flags[@]}" -Wno-unused-function -Wno-unused-variable "${extra[@]}" \
    tests/sense_acao_salvos.c "$work/senseacao.o" "$work/salvos.o" "$work/salvosorg.o" \
    src/js.c src/idioma.c "${link[@]}" -lm -o "$work/teste-salvos-$variante"
  SENSE_SALVOS_DIR="$work/salvos-$variante" "$work/teste-salvos-$variante"
done
echo "sense_acao: tudo ok (SANITIZE=${SANITIZE:-0})"
