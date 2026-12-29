#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes de UI, foco, ponteiro, paginacao, recorte e i18n (DE/AR) do Bloco 10 Onda 3.
#   bash tests/sense_onda3_ui.sh
#   SANITIZE=1 bash tests/sense_onda3_ui.sh
set -euo pipefail
cd "$(dirname "$0")/.."

for f in src/senseui.c src/senseui.h src/senseacao.c src/senseacao.h \
         src/sensemix.c src/sensemix.h src/farolachaui.c src/farolachaui.h; do
  if grep -n '_Thread_local' "$f"; then
    echo "sense_onda3_ui: FALHA (_Thread_local encontrado em $f)" >&2
    exit 1
  fi
  if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' "$f" \
       | grep -vE '^[0-9]+:[[:space:]]*//'; then
    echo "sense_onda3_ui: FALHA (log encontrado em $f)" >&2
    exit 1
  fi
done

sdl=()
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
elif [ -d /opt/homebrew/include/SDL2 ]; then
  sdl=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
elif [ -d /usr/include/SDL2 ]; then
  sdl=(-I/usr/include/SDL2)
fi

san="${SANITIZE:-0}"
strict_flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -DNV_SHOT_HOOKS -Isrc "${sdl[@]}"
              -Wall -Wextra -Werror -Wno-deprecated-declarations)
base_flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -DNV_SHOT_HOOKS -Isrc "${sdl[@]}"
            -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations)
# GCC+fortify eleva truncamentos intencionais em buffers fixos a erro nesta
# suíte legada; manter o aviso sem impedir a execução no host Linux.
if cc -dM -E - </dev/null 2>/dev/null | grep -q '^#define __GNUC__' &&
   ! cc -dM -E - </dev/null 2>/dev/null | grep -q '^#define __clang__'; then
  strict_flags+=(-Wno-error=format-truncation)
fi
if [ "$san" = "1" ]; then
  strict_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
  base_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-onda3-ui.XXXXXX")"
trap 'rm -rf "$work"' EXIT

cc "${strict_flags[@]}" -c src/senseui.c -o "$work/senseui.o"
cc "${strict_flags[@]}" -c src/farolachaui.c -o "$work/farolachaui.o"
cc "${strict_flags[@]}" -c src/senseacao.c -o "$work/senseacao.o"
cc "${strict_flags[@]}" -c src/sensemix.c -o "$work/sensemix.o"
cc "${strict_flags[@]}" -c src/farolescolha.c -o "$work/farolescolha.o"
cc "${strict_flags[@]}" -c src/sensepolitica.c -o "$work/sensepolitica.o"
cc "${strict_flags[@]}" -c src/senseregras.c -o "$work/senseregras.o"
cc "${strict_flags[@]}" -c src/sensetv.c -o "$work/sensetv.o"
cc "${strict_flags[@]}" -c src/sensesofa.c -o "$work/sensesofa.o"
cc "${strict_flags[@]}" -c tests/sense_onda3_ui.c -o "$work/test.o"

ccbin=cc
source tests/fluxo09_c5_regressao_modal.sh
compilar_modal_isolado "$work/modal21.o" modal21_botao_largura -- "${strict_flags[@]}"

cc "${base_flags[@]}" \
  "$work/test.o" "$work/senseui.o" "$work/farolachaui.o" "$work/senseacao.o" \
  "$work/sensemix.o" "$work/farolescolha.o" "$work/sensepolitica.o" "$work/senseregras.o" \
  "$work/sensetv.o" "$work/sensesofa.o" \
  src/farolacha.c src/faroltexto.c src/idioma.c src/js.c src/farolilha.c \
  -DC5_SENSE tests/fluxo09_c5_regressao_stubs.c "$work/modal21.o" \
  -pthread -lm -o "$work/sense_onda3_ui"

"$work/sense_onda3_ui"
echo "sense_onda3_ui: tudo ok (SANITIZE=$san)"
