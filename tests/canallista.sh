#!/bin/bash
set -e
cd "$(dirname "$0")/.."
cc -std=gnu11 -Wall -Isrc $(sdl2-config --cflags) tests/canallista.c -o "${TMPDIR:-/tmp}/canallista"
"${TMPDIR:-/tmp}/canallista"
