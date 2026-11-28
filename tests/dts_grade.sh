#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-dts-grade"
cc tests/dts_grade.c -o "$out" -O1 -g -Wall -lm && "$out"
