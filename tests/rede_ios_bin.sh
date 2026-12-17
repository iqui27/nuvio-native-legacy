#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ios-bin.XXXXXX")
trap 'rm -rf "$work"' EXIT

python3 - <<'PY'
from pathlib import Path
pedido = Path('src/rede_pedido.inc').read_text()
ini = pedido.index('static int pedidoHost(')
fim = pedido.index('\n#endif', ini)
trecho = pedido[ini:fim]
assert 'nv_host_http_limit_cancel_bin' in trecho
assert 'strnlen((const char *)p->corpo' not in trecho
http = Path('ios/http.inc').read_text()
assert 'dataWithBytes:corpo length:n_corpo' in http
print('contrato iOS: corpo binario vai com comprimento exato ao NSURLSession')
PY

flags=(-std=gnu11 -O1 -DNV_IOS -Isrc -ffunction-sections -fdata-sections -Wno-format-truncation)
cc "${flags[@]}" -c src/rede.c -o "$work/rede.o"
cc "${flags[@]}" -c src/redeurl.c -o "$work/redeurl.o"
libs=(-lpthread -lm)
if [[ $(uname -s) == Darwin ]]; then
  cc "${flags[@]}" tests/rede_ios_bin.c "$work/rede.o" "$work/redeurl.o" -Wl,-dead_strip \
    -o "$work/rede-ios-bin" "${libs[@]}"
else
  cc "${flags[@]}" tests/rede_ios_bin.c "$work/rede.o" "$work/redeurl.o" -Wl,--gc-sections \
    -o "$work/rede-ios-bin" "${libs[@]}" -ldl
fi
"$work/rede-ios-bin"
