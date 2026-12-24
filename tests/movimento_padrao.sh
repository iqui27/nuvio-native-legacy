#!/bin/bash
# O padrao de movimento do app (docs/ui-direto/MOVIMENTO.md). Ver tests/movimento_padrao.c.
set -euo pipefail
cd "$(dirname "$0")/.."
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
sdl=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2")
# shellcheck disable=SC2086
${CC:-cc} $sdl -Wall -Wextra -Isrc tests/movimento_padrao.c -lm -o "$t/t" && "$t/t"
