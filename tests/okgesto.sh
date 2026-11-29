#!/bin/bash
# OK segurado como gesto unico (src/okgesto.h). Ver tests/okgesto.c.
set -eu
cd "$(dirname "$0")/.."
if ! pkg-config --exists sdl2 2>/dev/null && [ -z "${NUVIO_SEM_DOCKER:-}" ] && command -v docker >/dev/null; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" -e NUVIO_SEM_DOCKER=1 \
    nuvio-build:2.1 bash tests/okgesto.sh
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-okgesto-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc -O1 -g -Wall -Wextra -Werror -Isrc $(pkg-config --cflags sdl2) tests/okgesto.c src/tpkteclas.c -o "$tmp/okgesto" \
  $(pkg-config --libs sdl2)
"$tmp/okgesto"
