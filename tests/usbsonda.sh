#!/bin/bash
# #205: read-only USB probe (filesystem type + ro flag) against a fixture mounts file.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${NV_TEST_OUT:-${TMPDIR:-/tmp}}/nuvio-usbsonda.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc -O1 -g -Wall -Wextra -Isrc src/usbsonda.c tests/usbsonda.c -o "$work/test"
"$work/test"
