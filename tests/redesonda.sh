#!/usr/bin/env bash
# Queda da internet durante a travada, com o detector real. Sem rede; ver o .c.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp" <<'PY'
import re,sys
from pathlib import Path
app = Path("src/app.c").read_text()
def pegar(p):
    t = re.findall(p, app, re.M | re.S); assert len(t) == 1, p; return t[0]
Path(sys.argv[1], "travada.inc").write_text('\n'.join(
    [pegar(r'^#define VOD_FONTE_BUFFER_MS [^\n]+')] +
    [pegar(r'^static void perguntarInternet\(Uint32 agora\) \{.*?^\}')] +
    [pegar(r'^static Uint32 cartaoSemResposta;[^\n]*'), pegar(r'^static void vigiarCartaoSemResposta\(void\) \{.*?^\}')] +
    [pegar(r'^static (?:int|void) %s\(void\) \{.*?^\}' % n) for n in ('travadaTemProxima', 'travadaPedeTroca', 'sondarEsperaFonte')]))
PY
flags=()
if [[ ${SANITIZE:-0} = 1 ]]; then flags=(-fsanitize=address,undefined -fno-sanitize-recover=all); fi
for alvo in -UNV_IOS -DNV_IOS; do
  "${CC:-cc}" -std=gnu11 -Wall -Wextra -O1 -g ${flags[@]+"${flags[@]}"} "$alvo" -Isrc -I"$tmp" \
    tests/redesonda.c src/farolanel.c -lpthread -o "$tmp/test"
  "$tmp/test"
done
