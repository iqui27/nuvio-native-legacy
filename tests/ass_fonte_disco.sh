#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ass-fonte-disco.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work/assrender_nvtest.c" <<'PY'
import pathlib, sys
src = pathlib.Path('src/assrender.c').read_text().replace('fclose(', 'nvtest_fclose(')
out = sys.argv[1]
pos = src.index('#include <dirent.h>')
src = src[:pos] + 'int nvtest_fclose(FILE *f);\n' + src[pos:]
pathlib.Path(out).write_text(src)
PY
linker=(-Wl,--gc-sections)
if [ "$(uname -s)" = Darwin ]; then linker=(-Wl,-dead_strip); fi
cc -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter \
  -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all \
  -ffunction-sections -fdata-sections -Isrc \
  tests/ass_fonte_disco.c "$work/assrender_nvtest.c" \
  "${linker[@]}" -o "$work/ass-fonte-disco" -pthread -lm
"$work/ass-fonte-disco" "$work"
python3 - <<'PY'
from pathlib import Path
src = Path('src/assrender.c').read_text()
bloco = src[src.index('static void ass_garantir_naskh'):src.index('int assrender_fonte_local_transacao')]
assert bloco.count('assrender_gravar_arquivo_atomico(caminho, buf, (size_t)n)') == 2
print('ok  download TPK regular+bold usa o commit atomico com fclose conferido')
PY
