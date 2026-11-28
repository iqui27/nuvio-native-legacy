#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-seekencaixe"
cc tests/seekencaixe.c -o "$out" -O1 -g -Wall -lm && "$out"
