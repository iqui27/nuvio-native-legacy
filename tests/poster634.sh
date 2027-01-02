#!/bin/bash
# #634: idioma do provedor de poster = o da interface, nos 32 idiomas.
# Ver tests/poster634.c. Alem do contrato do idioma_iso, garante que
# pstCodigoLingua (ajustes.c) delega a idioma_iso em vez de tabela propria.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-poster634.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc -O1 -g -Wall -Wextra -Isrc tests/poster634.c -o "$dir/poster634"
"$dir/poster634"
# O alimentador do cfg.lang do provedor nao pode voltar a ter tabela propria:
# o "pt" de fallback para os idiomas novos era o bug.
n=$(awk '/pstCodigoLingua\(void\)/,/^\}/' src/ajustes.c | grep -c 'idioma_iso(ajustes_idioma())')
[ "$n" -ge 1 ] || { echo "poster634: pstCodigoLingua nao delega a idioma_iso" >&2; exit 1; }
echo "poster634: fonte ok"
