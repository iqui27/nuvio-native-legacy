#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-seekrolo"
cc tests/seekrolo.c -o "$out" -O1 -g -Wall -lm && "$out"
