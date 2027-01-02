#!/bin/bash
# A volta inteira do Tailscale embutido, sem conta de ninguem: Headscale (o servidor de contas
# livre), um "NAS" na rede e src/tailnet.c no lugar da TV. Precisa de docker e da biblioteca
# deste Linux.   bash tools/tailnet/prova.sh <libnuviotail.so>
set -eu
LIB="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; cd "$(dirname "$0")/../.."; R="$PWD"
D="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tailnet-prova.XXXXXX")"
limpar() { docker rm -f nvt-contas nvt-nas nvt-www >/dev/null 2>&1 || true; docker network rm nvt-rede >/dev/null 2>&1 || true; rm -rf "$D"; }
limpar; mkdir -p "$D/cfg" "$D/www"; trap limpar EXIT
docker network create nvt-rede >/dev/null
cat > "$D/cfg/config.yaml" <<Y
server_url: http://nvt-contas:8080
listen_addr: 0.0.0.0:8080
noise: { private_key_path: /var/lib/headscale/noise.key }
prefixes: { v4: 100.64.0.0/10, allocation: sequential }
derp: { server: { enabled: false }, urls: [ "https://controlplane.tailscale.com/derpmap/default" ], auto_update_enabled: false }
disable_check_updates: true
database: { type: sqlite, sqlite: { path: /var/lib/headscale/db.sqlite } }
log: { level: warn }
dns: { magic_dns: true, base_domain: casa.ts.net, override_local_dns: false }
unix_socket: /var/run/headscale/headscale.sock
Y
chmod -R a+rX "$D"
docker run -d --name nvt-contas --network nvt-rede -v "$D/cfg:/etc/headscale:ro" --tmpfs /var/lib/headscale --tmpfs /var/run/headscale headscale/headscale:latest serve >/dev/null
sleep 5
docker exec nvt-contas headscale users create casa >/dev/null
chave="$(docker exec nvt-contas headscale preauthkeys create -u 1 --reusable -e 1h 2>/dev/null | tail -1)"
head -c 30000000 /dev/urandom > "$D/www/filme.bin"
docker run -d --name nvt-nas --hostname nas --network nvt-rede -e TS_AUTHKEY="$chave" -e TS_EXTRA_ARGS=--login-server=http://nvt-contas:8080 -e TS_USERSPACE=true -e TS_STATE_DIR=/tmp/ts tailscale/tailscale:latest >/dev/null
docker run -d --name nvt-www --network container:nvt-nas -v "$D/www:/www:ro" python:3-alpine python -m http.server 8096 --bind 127.0.0.1 -d /www >/dev/null
sleep 8
cc -DNV_TESTE_TAILNET tests/tailnet.c src/js.c -Isrc -Itests -o "$D/prova" -O1 -g -D_GNU_SOURCE $(pkg-config --cflags sdl2 2>/dev/null || true) -lpthread -lm -ldl
rodar() { docker run --rm --network nvt-rede -v "$D/prova:/prova:ro" -v "$LIB:/lib.so:ro" -e NUVIO_TAILNET_LIB=/lib.so -e NUVIO_TAILNET_CONTROL=http://nvt-contas:8080 -e NUVIO_TAILNET_ALVO=1 "$@" "${IMAGEM:-buildpack-deps:curl}" /prova; }
echo "== entrar pelo link, e desistir"; rodar -e NUVIO_TAILNET_SO_LINK=1
echo "== entrar, baixar e sair"; rodar -e NUVIO_TAILNET_CHAVE="$chave"
echo "== aparelhos que ficaram na conta"; docker exec nvt-contas headscale nodes list -o json 2>/dev/null | grep -o '"given_name": *"[^"]*"\|"expiry": *{[^}]*}' || true
