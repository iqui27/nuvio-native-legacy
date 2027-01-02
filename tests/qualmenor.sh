#!/usr/bin/env bash
# Versao menor do provedor + controlador, contra um servidor local de mentira.
#   bash tests/qualmenor.sh     SANITIZE=1 (ASan/UBSan)
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nv-qualmenor.XXXXXX"); srv=
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -rf "$D"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all); fi
case "$(uname)" in Darwin) corte=-Wl,-dead_strip;; *) corte=-Wl,--gc-sections;; esac
comum=(-std=gnu11 -Wall -Wextra -Wno-missing-field-initializers -O1 -g -Isrc -ffunction-sections -fdata-sections)
# Desligado (o padrao): os modulos nao geram codigo nem pedem nada ao resto.
# ltmpN e um rotulo local do clang da Apple, sem codigo.
for f in qualmenor qualadapt; do
  "${CC:-cc}" "${comum[@]}" -Werror -c "src/$f.c" -o "$D/$f.o"
  if nm "$D/$f.o" | grep -E ' [TtDdBbU] ' | grep -vE ' t ltmp[0-9]+$'; then echo "$f: gerou simbolos com a opcao desligada"; exit 1; fi
done
"${CC:-cc}" "${comum[@]}" ${flags[@]+"${flags[@]}"} -DNV_QUALIDADE_ADAPTAVEL=2 -Dpthread_create=nv_teste_fio tests/qualmenor.c \
  src/qualmenor.c src/qualadapt.c src/qualpolitica.c src/js.c src/linguas.c src/tbburn.c src/dts/tbaudio_tpk.c \
  "$corte" -lpthread -lm -o "$D/t"
python3 tests/qualmenor_servidor.py > "$D/porta" & srv=$!
for _ in $(seq 100); do [ -s "$D/porta" ] && break; sleep 0.1; done
"$D/t" "$(cat "$D/porta")" > "$D/log" 2>&1 || { cat "$D/log"; exit 1; }
# Nada de endereco, token ou chave no registro.
if grep -nE 'https?://|SEGREDO|Bearer|token=' "$D/log"; then echo "o registro vazou um endereco ou segredo"; exit 1; fi
[ "${VER:-0}" = 0 ] || cat "$D/log"
tail -1 "$D/log"
