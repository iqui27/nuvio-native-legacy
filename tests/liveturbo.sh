#!/bin/bash
set -e
cd "$(dirname "$0")/.."
cc -std=gnu11 -Wall -Isrc tests/liveturbo.c src/liveturbo.c -o "${TMPDIR:-/tmp}/liveturbo"
"${TMPDIR:-/tmp}/liveturbo"
