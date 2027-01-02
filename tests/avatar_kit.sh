#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

if [ -d /dev/shm ] && [ -w /dev/shm ]; then
  BASE_TMP="${TMPDIR:-/dev/shm}"
else
  BASE_TMP="${TMPDIR:-/tmp}"
fi
BASE_TMP="${BASE_TMP%/}"
WORK=$(mktemp -d "$BASE_TMP/nuvio-avatar-kit.XXXXXX")
trap 'rm -rf "$WORK"' EXIT

if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2 SDL2_image zlib; then
  read -r -a DEP_CFLAGS <<< "$(pkg-config --cflags sdl2 SDL2_image zlib)"
  read -r -a DEP_LIBS <<< "$(pkg-config --libs sdl2 SDL2_image zlib)"
else
  DEP_CFLAGS=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  DEP_LIBS=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lz)
fi

CC="${CC:-cc}"

FLAGS=(-std=c99 -O1 -g -Wall -Wextra -Werror -Isrc "${DEP_CFLAGS[@]}")
if [ "${SANITIZE:-0}" = 1 ]; then
  FLAGS+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  # O ASan no macOS restringe a busca da SDL3 carregada pelo sdl2-compat.
  if [[ "$OSTYPE" == darwin* && -f /opt/homebrew/lib/libSDL3.dylib ]]; then
    export DYLD_FALLBACK_LIBRARY_PATH="${DYLD_FALLBACK_LIBRARY_PATH:-/usr/local/lib:/usr/lib}:/opt/homebrew/lib"
  fi
fi

"$CC" "${FLAGS[@]}" src/avatar_kit.c tests/avatar_kit.c "${DEP_LIBS[@]}" -lm -o "$WORK/avatar_kit_test"

REF_DIR="${NUVIO_AVATAR_REF_DIR:-/home/ubuntu/nuvio-provas-oracle/perfis8-avatares/ref/avatar-kit/examples}"
if [ ! -d "$REF_DIR" ]; then
  REF_DIR=""
fi

"$WORK/avatar_kit_test" "$PWD/deploy/app/art" "$WORK" "$REF_DIR"

# Verificacao adicional independente com Pillow (quando disponivel e ref presente).
if [ -n "$REF_DIR" ] && python3 -c "import PIL" >/dev/null 2>&1; then
  python3 - "$WORK" "$REF_DIR" <<'PY'
import sys
from pathlib import Path
from PIL import Image, ImageChops, ImageStat

work = Path(sys.argv[1])
ref_dir = Path(sys.argv[2])
for i in range(8):
    im = Image.open(work / f"exemplo-{i}.png").convert("RGBA")
    ref = Image.open(ref_dir / f"{i}.png").convert("RGBA")
    assert im.size == (512, 512), im.size
    errs = {}
    for bg in ("white", "black"):
        base = Image.new("RGBA", im.size, bg)
        diff = ImageChops.difference(
            Image.alpha_composite(base, ref),
            Image.alpha_composite(base, im),
        )
        err = max(ImageStat.Stat(diff).mean)
        errs[bg] = err
        assert err < 1.0, f"exemplo {i} {bg}: {err}"
    print(f"ok  pillow exemplo {i}: branco={errs['white']:.4f}/255 preto={errs['black']:.4f}/255")
PY
fi
