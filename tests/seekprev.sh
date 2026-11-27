#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-seekprev"
cc tests/seekprev.c -o "$out" -O1 -g -Wall -lm && "$out"
