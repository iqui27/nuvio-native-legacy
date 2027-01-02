#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-session.XXXXXX")
srv=""
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -rf "$work"' EXIT

openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
  -addext subjectAltName=DNS:localhost -keyout "$work/key.pem" -out "$work/cert.pem" > "$work/cert.log" 2>&1

python3 - "$work/port" "$work/cert.pem" "$work/key.pem" <<'PY' &
import http.server, json, ssl, sys
port_file, cert, key = sys.argv[1:4]
sessions = set()
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_POST(self):
        n = int(self.headers.get('Content-Length', 0))
        body = self.rfile.read(n).decode() if n else ''
        assert 'X-Nuvio-Aio-Scope' not in self.headers
        if self.path == '/aio/api/v1/user':
            d = json.loads(body)
            assert 'password' in d and 'config' in d
            resp = json.dumps({'success': True, 'data': {'uuid': 'created-uuid-1'}}).encode()
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(resp)))
            self.end_headers()
            self.wfile.write(resp)
            return
        if self.path == '/aio/api/v1/user/session':
            assert self.headers.get('Authorization', '').startswith('Basic ')
            tok = 'ram-cookie-secret-1'
            sessions.add(tok)
            resp = json.dumps({'success': True, 'data': {'remember': False}}).encode()
            self.send_response(200)
            self.send_header('Set-Cookie', f'aiostreams.config-session={tok}; Path=/aio; HttpOnly; Secure; Max-Age=300')
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(resp)))
            self.end_headers()
            self.wfile.write(resp)
            return
        self.send_error(404)
    def do_GET(self):
        assert 'X-Nuvio-Aio-Scope' not in self.headers
        cookie = self.headers.get('Cookie', '')
        ok = any(f'aiostreams.config-session={t}' in cookie for t in sessions)
        if not ok:
            resp = b'{"success":false,"error":"unauthorized"}'
            self.send_response(401)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(resp)))
            self.end_headers()
            self.wfile.write(resp)
            return
        resp = json.dumps({'success': True, 'data': {'userData': {'excludeUncached': False, 'sawHeaders': list(self.headers.keys())}}}).encode()
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(resp)))
        self.end_headers()
        self.wfile.write(resp)
    def do_DELETE(self):
        cookie = self.headers.get('Cookie', '')
        for t in list(sessions):
            if t in cookie:
                sessions.discard(t)
        resp = b'{"success":true}'
        self.send_response(200)
        self.send_header('Set-Cookie', 'aiostreams.config-session=; Max-Age=0')
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(resp)))
        self.end_headers()
        self.wfile.write(resp)

httpd = http.server.HTTPServer(('127.0.0.1', 0), H)
ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.load_cert_chain(cert, key)
httpd.socket = ctx.wrap_socket(httpd.socket, server_side=True)
with open(port_file, 'w') as f:
    f.write(f'https://localhost:{httpd.server_address[1]}\n')
httpd.serve_forever()
PY
srv=$!
for i in $(seq 50); do [ -s "$work/port" ] && break; sleep 0.1; done
tls_base=$(cat "$work/port")

flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Isrc -pthread)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-Wl,-dead_strip)
else
  flags+=(-ffunction-sections -fdata-sections -Wl,--gc-sections -ldl)
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/aio_session.c src/aiostreams.c src/aiojson.c src/rede.c src/redeurl.c src/js.c src/jsw.c -o "$work/test"
"$work/test" "$tls_base" "$work/cert.pem"
