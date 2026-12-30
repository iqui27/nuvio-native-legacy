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

ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g -Isrc -DNV_MAPA_PURO -pthread -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [[ $(uname -s) == Darwin && -f /opt/homebrew/include/SDL2/SDL_stdinc.h ]]; then
  flags+=(-I/opt/homebrew/include)
fi
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-sofa.XXXXXX")"
# O Bash 3.2 pode chamar EXIT com status zero após uma expansão inválida.
concluiu=0
trap 'rm -rf "$work"; [[ $concluiu == 1 ]] || exit 1' EXIT
mkdir "$work/dados"

# Compila src/mapa.c com -Wno-format-truncation (aviso pre-existente no legado),
# mantendo -Wall -Wextra -Werror estritos nos modulos da Onda 3 e no teste.
mapa_flags=("${flags[@]}")
macros=$("$ccbin" -dM -E -x c /dev/null)
if [[ $macros == *'#define __GNUC__ '* && $macros != *'#define __clang__ '* ]]; then
  mapa_flags+=(-Wno-format-truncation)
fi
"$ccbin" "${mapa_flags[@]}" -c src/mapa.c -o "$work/mapa.o"
objs=()
for modulo in senseacao perfis sensepolitica; do
  "$ccbin" "${flags[@]}" -c "src/$modulo.c" -o "$work/$modulo.o"
  objs+=("$work/$modulo.o")
done
link=(-lm)
if [[ $(uname -s) == Darwin ]]; then
  # Como em sense_acao.sh, permita apenas os hooks fracos do Mach-O.
  weak=$(nm -um "${objs[@]}" | awk '$2 == "weak" && $3 == "external" {print $4}' | sort -u)
  while IFS= read -r sim; do
    if [[ -n $sim ]]; then link+=("-Wl,-U,$sim"); fi
  done <<< "$weak"
fi
"$ccbin" "${flags[@]}" tests/sense_sofa.c src/admin.c src/perfilinfantil.c \
  src/js.c src/jsw.c src/sensesofa.c "${objs[@]}" \
  src/farolacha.c src/farolgosto.c src/farolficha.c "$work/mapa.o" "${link[@]}" -o "$work/teste"

NUVIO_TESTE_DIR="$work/dados" "$work/teste"
NUVIO_TESTE_DIR="$work/dados" "$work/teste" cache
echo "sense_sofa: tudo ok (SANITIZE=${SANITIZE:-0})"
concluiu=1
