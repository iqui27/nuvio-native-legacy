#!/bin/bash
# Prova ponta a ponta do wiring MDBList (#720/#762): gestos e scrobbles do app
# viram os POSTs certos no servidor de mentira, e o pull aplica o snapshot no
# estado local. Ver tests/mdbponte.c.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mdbponte.XXXXXX")
srv=
trap 'if [ -n "$srv" ]; then kill "$srv" 2>/dev/null || true; wait "$srv" 2>/dev/null || true; fi; rm -rf "$tmp"' EXIT
mkdir "$tmp/dados"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined
       -fno-sanitize-recover=all -fno-omit-frame-pointer -ffunction-sections -fdata-sections
       -DNV_MDBLIST_TESTE -Isrc -pthread)
link_flags=()
case $(uname -s) in
  Darwin) link_flags+=(-Wl,-dead_strip) ;;
  Linux) link_flags+=(-Wl,--gc-sections -ldl -no-pie) ;;
esac
dados_flags=()
if "${CC:-cc}" -dM -E - < /dev/null | rg '^#define __clang__ ' >/dev/null; then
  :
else
  dados_flags+=(-Wno-format-truncation)
fi
"${CC:-cc}" "${flags[@]}" "${dados_flags[@]}" -c src/dados.c -o "$tmp/dados.o"
"${CC:-cc}" "${flags[@]}" tests/mdbponte.c src/mdbponte.c src/mdblist_sync.c \
  src/aiojson.c src/jsw.c src/js.c "$tmp/dados.o" src/rede.c src/redeurl.c \
  "${link_flags[@]}" -o "$tmp/teste"

python3 - "$tmp/port" "$tmp/posts.log" >"$tmp/server.log" 2>&1 <<'PY' &
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit, parse_qs
import json
import sys
import socket
import threading

port_file, posts_log = map(Path, sys.argv[1:])
when = '2026-11-01T12:34:56.123+00:00'
key = 'mock-key+&secret'
movie = {'imdb': 'tt0111161', 'tmdb': 278}
show = {'imdb': 'tt0903747', 'tmdb': 1399}

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def reply(self, status, data=None):
        body = json.dumps(data).encode() if data is not None else b''
        self.send_response(status)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        path = urlsplit(self.path)
        q = parse_qs(path.query)
        assert q.get('apikey') == [key], q
        n = int(self.headers.get('Content-Length') or 0)
        body = self.rfile.read(n).decode()
        with posts_log.open('a') as f:
            f.write(json.dumps({'path': path.path, 'body': json.loads(body)}) + '\n')
        # Respostas minimas que a validacao do backend aceita.
        if path.path.startswith('/scrobble/'):
            self.reply(200, {'action': 'start', 'progress': 1})
        elif path.path == '/sync/watched/remove':
            self.reply(200, {'deleted': {'movies': 1, 'shows': 0, 'seasons': 0, 'episodes': 0}})
        elif path.path == '/sync/watched':
            self.reply(200, {'updated': {'movies': 1, 'shows': 1, 'seasons': 0, 'episodes': 1}})
        elif path.path == '/watchlist/items/add':
            self.reply(200, {'added': {'movies': 1, 'shows': 1}})
        elif path.path == '/watchlist/items/remove':
            self.reply(200, {'removed': {'movies': 1}})
        else:
            self.reply(200, {})

    def do_GET(self):
        path = urlsplit(self.path)
        q = parse_qs(path.query)
        assert q.get('apikey') == [key], q
        if path.path == '/sync/watched':
            self.reply(200, {
                'movies': [{'last_watched_at': when, 'movie': {'ids': movie}}],
                'shows': [{'show': {'ids': show}, 'seasons': [
                    {'number': 2, 'episodes': [{'number': 3, 'last_watched_at': when}]}]}],
                'pagination': {'next_cursor': None}})
        else:
            raise AssertionError(path.path)

srv = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
port_file.write_text(str(srv.server_address[1]))
threading.Thread(target=srv.serve_forever, daemon=True).start()
socket.socket(socket.AF_INET, socket.SOCK_STREAM).connect(srv.server_address)
import time
while True:
    time.sleep(3600)
PY

for i in $(seq 1 50); do [ -s "$tmp/port" ] && break; sleep 0.1; done
[ -s "$tmp/port" ] || { echo "servidor nao subiu"; cat "$tmp/server.log"; exit 1; }
srv=$(cat "$tmp/server.log" >/dev/null 2>&1; echo ok)
port=$(cat "$tmp/port")

"$tmp/teste" "http://127.0.0.1:$port" "$tmp/dados" tudo

# ---- confere os POSTs na ordem exata ---------------------------------------
python3 - "$tmp/posts.log" <<'PY'
import json
import sys

linhas = [json.loads(l) for l in open(sys.argv[1])]
rotas = [l['path'] for l in linhas]
esperadas = [
    '/sync/watched',          # filme visto
    '/sync/watched',          # T2E3 visto
    '/sync/watched',          # T2E4 visto
    '/sync/watched/remove',   # filme desmarcado
    '/watchlist/items/add',   # filme salvo
    '/watchlist/items/add',   # serie salva (id de episodio virou o do titulo)
    '/watchlist/items/remove',# filme tirado
    '/scrobble/start',        # T2E3 comecou (5%)
    '/scrobble/start',        # T2E3 checkpoint (44.02%) — repeticao quadro a quadro NAO saiu
    '/scrobble/pause',        # T2E3 pausou (50%)
    '/scrobble/start',        # filme comecou (10%)
    '/scrobble/stop',         # filme parou aos 90%
]
assert rotas == esperadas, f"ordem/rotas divergem: {rotas}"

filme, ep3, ep4, rem, wl1, wl2, wl3, start, ponto, pausa, startf, stop = [l['body'] for l in linhas]

# watchlist: filmes/series com os ids certos; serie com o id do TITULO
assert wl1['movies'][0]['ids']['imdb'] == 'tt0111161', wl1
assert wl2['shows'][0]['ids']['imdb'] == 'tt0903747', wl2
assert wl2['shows'][0]['ids']['tmdb'] == 1399, wl2
assert wl3['movies'][0]['ids']['imdb'] == 'tt0111161', wl3

# 1. filme visto com watched_at ISO
m = filme['movies'][0]
assert m['ids']['imdb'] == 'tt0111161', m
assert m['watched_at'].endswith('+00:00') and 'T' in m['watched_at'], m

# 2/3. episodios numerados com os ids da SERIE, nao do episodio
for corpo, num in ((ep3, 3), (ep4, 4)):
    sh = corpo['shows'][0]
    assert sh['ids']['imdb'] == 'tt0903747', sh
    assert sh['seasons'][0]['number'] == 2, sh
    assert sh['seasons'][0]['episodes'][0]['number'] == num, sh

# 4. remocao sem watched_at
assert rem['shows' if 'shows' in rem else 'movies'][0]['ids']['imdb'] == 'tt0111161'
assert 'watched_at' not in json.dumps(rem)

# 8. start no episodio: show + season/episode + progresso 5%
assert start['show']['ids']['imdb'] == 'tt0903747'
assert start['show']['season'] == 2 and start['show']['episode'] == 3
assert abs(float(start['progress']) - 5.0) < 0.005, start
assert start['app_name'] == 'Nuvio'

# 9. checkpoint na mesma midia sai como start com o progresso novo (44.02%);
#    as repeticoes quadro a quadro do SCR_EV_TOCANDO nao viraram POST algum.
assert ponto['show']['season'] == 2 and ponto['show']['episode'] == 3
assert abs(float(ponto['progress']) - 44.02) < 0.005, ponto

# 10. pausa na mesma midia aos 50%
assert pausa['show']['episode'] == 3
assert abs(float(pausa['progress']) - 50.0) < 0.005, pausa

# 11/12. start do filme aos 10% e stop de conclusao aos 90%
assert startf['movie']['ids']['imdb'] == 'tt0111161'
assert abs(float(startf['progress']) - 10.0) < 0.005, startf
assert stop['movie']['ids']['imdb'] == 'tt0111161'
assert 'season' not in stop['movie']
assert abs(float(stop['progress']) - 90.0) < 0.005, stop

print('posts conferidos: 12/12 no formato e na ordem')
PY

echo "PASS mdbponte"
