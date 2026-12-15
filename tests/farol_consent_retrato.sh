#!/bin/bash
# Consentimento do Sense no Explorar em retrato (Devin r4905933749): Pergunta e
# Folha cabem no canvas do celular e cada escolha responde ao toque; na TV o
# desenho e o de sempre, chamada a chamada. Sem janela nem GL.
#   bash tests/farol_consent_retrato.sh
#   SANITIZE=1 bash tests/farol_consent_retrato.sh
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -DNV_TOUCH_UI -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-consent-retrato.XXXXXX")
trap 'rm -rf "$work"' EXIT
"${CC:-cc}" "${flags[@]}" $(pkg-config --cflags sdl2 2>/dev/null || echo -I/usr/include/SDL2) \
  tests/farol_consent_retrato.c src/farolconsentui.c -lm -o "$work/teste"
"$work/teste"
echo "farol_consent_retrato: tudo ok (SANITIZE=${SANITIZE:-0})"
