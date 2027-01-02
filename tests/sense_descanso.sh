#!/bin/bash
# O sorteio da tela de descanso do Sense. Ver tests/sense_descanso.c.
#   bash tests/sense_descanso.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sensedesc.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/sense_descanso.c src/sensedesc.c -Isrc -o "$work/test" -O1 -g -Wall
"$work/test"
