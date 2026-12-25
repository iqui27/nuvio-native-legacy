#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes da Onda 3 Lote A: saude individual por add-on e por debrid,
# quarentena, Retomar em 1 clique, paridade no Nuvio Sense e snapshot real do addons.c.
#   bash tests/sense_saude.sh
#   SANITIZE=1 bash tests/sense_saude.sh
set -euo pipefail
cd "$(dirname "$0")/.."

for f in src/sensesaude.c src/sensesaude.h src/senseacao.c src/senseacao.h; do
  if grep -n '_Thread_local' "$f"; then
    echo "sense_saude: FALHA (_Thread_local encontrado em $f)" >&2
    exit 1
  fi
  if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' "$f"; then
    echo "sense_saude: FALHA (log encontrado em $f)" >&2
    exit 1
  fi
done

if grep -nE '#include *[<"](SDL2/)?SDL' src/sensesaude.c src/sensesaude.h; then
  echo "sense_saude: FALHA (SDL nao pode entrar em sensesaude)" >&2
  exit 1
fi

flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -Isrc -Itests -pthread -Wall -Wextra -Wno-deprecated-declarations -ffunction-sections -fdata-sections)
link_flags=(-Wl,--gc-sections)
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk_flags[@]}")
fi
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

# Mantem a excecao do debrid apenas no GCC.
debrid_flags=()
cc_macros=$(cc -dM -E -x c /dev/null)
if [[ $cc_macros == *'#define __GNUC__ '* && $cc_macros != *'#define __clang__ '* ]]; then
  debrid_flags+=(-Wno-format-truncation)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-saude.XXXXXX")"
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/dados"

cc "${flags[@]}" -Werror -c src/sensesaude.c -o "$work/sensesaude.w.o"
cc "${flags[@]}" -Werror -c src/senseacao.c -o "$work/senseacao.w.o"
cc "${flags[@]}" -Werror "${debrid_flags[@]}" -DDEBRID_TB_PLANO_SEM_FIO -Dtime=debrid_test_time -c src/debrid.c -o "$work/debrid.w.o"
cc "${flags[@]}" -Werror -c tests/sense_saude.c -o "$work/sense_saude.w.o"
rm -f "$work"/*.w.o

# A fixture injeta latências exatas. A consulta automática do plano poderia
# somar uma quarta amostra depois de trocar a chave do TorBox.
cc "${flags[@]}" "${link_flags[@]}" -DDEBRID_TB_PLANO_SEM_FIO -Dtime=debrid_test_time \
  tests/sense_saude.c \
  src/sensesaude.c src/addonstats.c src/farolacao_addon.c \
  src/debrid.c src/farolanel.c src/stream_parse.c src/fontefiltro.c \
  src/linguas.c src/js.c src/redeurl.c src/senseacao.c \
  -lm -o "$work/sense-saude"
NUVIO_DADOS="$work/dados" "$work/sense-saude"

cc "${flags[@]}" "${link_flags[@]}" \
  tests/sense_saude_addons.c \
  src/sensesaude.c src/addonstats.c src/farolacao_addon.c \
  src/addonmodo.c src/js.c src/jsw.c src/watchstate.c src/fontefalha.c \
  src/idcanal.c src/linguas.c src/legextras.c src/addonevent.c \
  -lm -o "$work/sense-saude-addons"
NUVIO_DADOS="$work/dados" "$work/sense-saude-addons"

echo "sense_saude: tudo ok (SANITIZE=${SANITIZE:-0})"
