#!/bin/bash
# watch_state v2: push manual (played/unplayed) e pull items Continue Watching.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ws-pull.XXXXXX")
trap 'rm -rf "$work"' EXIT

cc tests/watchstate_pull.c src/watchstate_envio.c src/watchstate.c src/js.c src/jsw.c \
  -Isrc -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Wno-macro-redefined \
  -lpthread -o "$work/t"
"$work/t"

cc tests/watchstate_pull.c src/watchstate_envio.c src/watchstate.c src/js.c src/jsw.c \
  -Isrc -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Wno-macro-redefined \
  -fsanitize=address,undefined -fno-sanitize-recover=all -g -O1 -lpthread -o "$work/t_san"
"$work/t_san"
