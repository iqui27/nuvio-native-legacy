#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-debrid-auth.XXXXXX")
srv=
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -rf "$tmp"' EXIT
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Isrc -pthread)
libs=()
if [ "$(uname -s)" != Darwin ]; then libs+=(-ldl); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" -O0 -DDEBRID_TB_PLANO_SEM_FIO -Dtime=debrid_auth_test_time \
  -Drede_baixar_st=debrid_auth_test_get -Drede_postar_st=debrid_auth_test_post -c src/debrid.c -o "$tmp/debrid.o"
"${CC:-cc}" "${flags[@]}" tests/debrid_auth.c "$tmp/debrid.o" src/debrid_auth.c src/farolanel.c \
  src/rede.c src/redeurl.c src/js.c src/jsw.c "${libs[@]}" -o "$tmp/teste"
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=127.0.0.1 \
  -addext subjectAltName=IP:127.0.0.1 -keyout "$tmp/key.pem" -out "$tmp/cert.pem" > "$tmp/openssl.log" 2>&1
python3 tests/debrid_auth_server.py "$tmp/ports" "$tmp/cert.pem" "$tmp/key.pem" &
srv=$!
for i in $(seq 50); do [ -s "$tmp/ports" ] && break; sleep 0.1; done
test -s "$tmp/ports"
if ! "$tmp/teste" "$(sed -n '1p' "$tmp/ports")" "$(sed -n '2p' "$tmp/ports")" > "$tmp/log" 2>&1; then
  cat "$tmp/log" >&2
  exit 1
fi
if rg -qi 'fixture-secret|fixture-user|fixture-email' "$tmp/log"; then
  echo 'Credencial ou dado pessoal encontrado no log de debrid' >&2
  exit 1
fi
curl -fsS "$(sed -n '1p' "$tmp/ports")/assert" > /dev/null
echo 'debrid-auth: contas, RD/AD/TB, refresh, expiração, backoff, cancelamento, geração, QR, TLS e logs OK'
