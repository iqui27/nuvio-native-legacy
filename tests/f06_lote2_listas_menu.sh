#!/bin/bash
# Unit & ASan/UBSan tests for F06 Lote 2 (jP8mI/inFMr ctxmenu, Share/Options/Delete modals, Devin regressions).
set -euo pipefail
cd "$(dirname "$0")/.."

work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f06-lote2.XXXXXX")
trap 'rm -rf "$work"' EXIT

cc="${CC:-cc}"
objdir="$work/obj"
mkdir -p "$objdir" "$work/dados"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/app.c|src/biblioteca.c) continue;; esac
  sources+=("$source")
done

flags=(
  -O1 -g -std=gnu11
  -Isrc -pthread
  -DNV_TRAKT_CLIENT_ID='"chave-de-teste"'
  -ffunction-sections -fdata-sections
)

if "$cc" -v 2>&1 | grep -qi 'gcc version'; then
  flags+=(-w)
else
  flags+=(-Wno-deprecated-declarations -Wno-macro-redefined)
fi

if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wl,-dead_strip)
  jobs=$(sysctl -n hw.ncpu 2>/dev/null || echo 4)
else
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a dep_cflags <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a dep_libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${dep_cflags[@]}")
  libs=("${dep_libs[@]}" -ldl -pthread -lm -Wl,--gc-sections)
  jobs=$(nproc 2>/dev/null || echo 4)
fi

if [ "${SANITIZE:-${NV_SANITIZERS:-0}}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

python3 - "$cc" "$objdir" "$jobs" "${flags[@]}" -- "${sources[@]}" tests/f06_lote2_listas_menu.c <<'PY'
import concurrent.futures, subprocess, sys
cc, objdir, jobs = sys.argv[1], sys.argv[2], int(sys.argv[3])
rest = sys.argv[4:]
sep = rest.index("--")
cflags, srcs = rest[:sep], rest[sep + 1:]

def build(src):
    obj = f"{objdir}/{src.replace('/', '__').replace('.', '_')}.o"
    r = subprocess.run([cc, *cflags, "-c", src, "-o", obj])
    return r.returncode, src

with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
    for rc, src in ex.map(build, srcs):
        if rc != 0:
            sys.exit(rc)
PY

objs=("$objdir"/*.o)
"$cc" "${flags[@]}" "${objs[@]}" "${libs[@]}" -o "$work/teste"
NUVIO_DADOS="$work/dados" "$work/teste"
