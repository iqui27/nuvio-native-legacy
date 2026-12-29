#!/bin/sh
set -eu
exec python3 -I "$(dirname "$0")/package.py" "${1:-/tmp/nuvio-roku-m1.zip}"
