#!/bin/bash
# Testes S0/S1 (ASan+UBSan) para Biblioteca F06 (B1/B2/B3/B9, B4-01/02/05/07, B0-M1/M2.1, B5-03, gesto06).
set -euo pipefail
cd "$(dirname "$0")/.."

work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f06-biblioteca.XXXXXX")
trap 'rm -rf "$work"' EXIT

cc="${CC:-cc}"
objdir="${OBJCACHE:-$work/obj}"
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

python3 - "$cc" "$objdir" "$work" "$jobs" "${flags[@]}" -- "${sources[@]}" -- tests/f06_biblioteca.c <<'PY'
import concurrent.futures, os, subprocess, sys
cc, objdir, work, jobs = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
rest = sys.argv[5:]
sep1 = rest.index("--")
cflags = rest[:sep1]
rest2 = rest[sep1 + 1:]
sep2 = rest2.index("--")
srcs, test_srcs = rest2[:sep2], rest2[sep2 + 1:]

def build(item):
    src, outdir, force = item
    obj = f"{outdir}/{src.replace('/', '__').replace('.', '_')}.o"
    if not force and os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
        return 0, src
    r = subprocess.run([cc, *cflags, "-c", src, "-o", obj])
    return r.returncode, src

items = [(s, objdir, False) for s in srcs] + [(s, work, True) for s in test_srcs]
with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
    for rc, src in ex.map(build, items):
        if rc != 0:
            sys.exit(rc)
PY

objs=("$objdir"/*.o "$work"/*.o)
"$cc" "${flags[@]}" "${objs[@]}" "${libs[@]}" -o "$work/teste"
NUVIO_DADOS="$work/dados" "$work/teste"
