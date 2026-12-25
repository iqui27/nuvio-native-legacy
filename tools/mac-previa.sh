#!/bin/bash
# A UI DE TV NO MAC COM VIDEO, na conta de sempre (~/.nuvio): para o dono ver
# uma mudanca com o filme andando. Precisa do mpv do Homebrew.
#   bash tools/mac-previa.sh
cd "$(dirname "$0")/.." || exit 1
command -v cargo >/dev/null || export NUVIO_RUST_MKVCORE="${NUVIO_RUST_MKVCORE:-0}"
NUVIO_MAC_VIDEO=1 NUVIO_MAC_BIN="${NUVIO_MAC_BIN:-/tmp/nuvio-tv-video}" exec bash tools/mac.sh "$@"
