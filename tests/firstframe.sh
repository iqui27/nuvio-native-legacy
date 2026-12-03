#!/bin/bash
# Does the first-frame gate open on a resume before any frame is decoded?
#
# The Tizen 4/5 demuxer is not ready when the host says Start. The old test was an
# absolute position (pos >= 0.25 s), which a fresh open satisfies honestly and a
# resumed open satisfies FALSELY: the player reports the resume target at once.
#
#   bash tests/firstframe.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-firstframe.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
${CC:-cc} -Isrc -O1 -g -Wall -Wextra -o "$DIR/test" tests/firstframe.c
"$DIR/test"
