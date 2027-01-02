#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-persist-abort.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/dados"

flags=(-std=gnu11 -O0 -g -Isrc -Wall -Wextra -Wno-unused-parameter)
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
cc "${flags[@]}" tests/persistencia_abort.c src/edremoto.c src/dvr.c src/js.c src/parear.c src/dados.c \
  -o "$work/seed" -pthread -lm
if [[ $(uname -s) == Darwin ]]; then
  # ld64 nao tem --wrap. As copias compiladas so no teste trocam as duas
  # chamadas observadas por nvtest_*; o codigo de persistencia em src/ fica intacto.
  python3 - "$work" <<'PYCOPY'
import pathlib, re, sys
work = pathlib.Path(sys.argv[1])
pre = ('#include <stdio.h>\n'
       'size_t nvtest_fwrite(const void *, size_t, size_t, FILE *);\n'
       'int nvtest_fprintf(FILE *, const char *, ...);\n')
for nome in ('edremoto', 'dvr', 'dados'):
    src = pathlib.Path('src', nome + '.c').read_text()
    src = re.sub(r'\bfwrite\s*\(', 'nvtest_fwrite(', src)
    src = re.sub(r'\bfprintf\s*\(', 'nvtest_fprintf(', src)
    (work / (nome + '.c')).write_text(pre + src)
PYCOPY
  cc "${flags[@]}" -DNV_TESTE_WRAP_ABORT \
    tests/persistencia_abort.c "$work/edremoto.c" "$work/dvr.c" src/js.c src/parear.c "$work/dados.c" \
    -o "$work/crash" -pthread -lm
else
  cc "${flags[@]}" -DNV_TESTE_WRAP_ABORT -Wl,--wrap=fwrite -Wl,--wrap=fprintf \
    tests/persistencia_abort.c src/edremoto.c src/dvr.c src/js.c src/parear.c src/dados.c \
    -o "$work/crash" -pthread -lm
fi

export NUVIO_DADOS="$work/dados"
"$work/seed" seed "$work/codigo" >/dev/null
grep -q $'ed-seed\tCanal Original' "$work/dados/edremoto-canais.txt"
grep -q $'canal-seed\tCanal Seed\tPrograma Original' "$work/dados/dvr-agenda.txt"
grep -q $'grav-seed\tcanal-seed\tCanal Seed\tPrograma Gravado' "$work/dados/dvr-gravacoes.txt"

set +e
"$work/crash" crash-ed "$work/codigo" >/dev/null 2>&1
rc=$?
set -e
[[ $rc == 42 ]]
[[ -s "$work/dados/edremoto-canais.txt" ]]
grep -q $'ed-seed\tCanal Original' "$work/dados/edremoto-canais.txt"

set +e
"$work/crash" crash-dvr >/dev/null 2>&1
rc=$?
set -e
[[ $rc == 42 ]]
[[ -s "$work/dados/dvr-agenda.txt" ]]
grep -q $'canal-seed\tCanal Seed\tPrograma Original' "$work/dados/dvr-agenda.txt"

set +e
"$work/crash" crash-dvr-grav >/dev/null 2>&1
rc=$?
set -e
[[ $rc == 42 ]]
[[ -s "$work/dados/dvr-gravacoes.txt" ]]
grep -q $'grav-seed\tcanal-seed\tCanal Seed\tPrograma Gravado' "$work/dados/dvr-gravacoes.txt"

echo "persistencia_abort: PASS"
