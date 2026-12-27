#!/usr/bin/env bash
# Pedidos recentes e recusas do Sense (sensememo.c), sem SDL.
set -euo pipefail
cd "$(dirname "$0")/.."
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
cc -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc tests/sensememo.c src/sensememo.c -o "$t/t" && "$t/t"
