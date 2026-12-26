# WebDAV minimo, com senha por Digest (como um NAS sem https). Uso: dvr_dav.py <raiz>
import hashlib, http.server, os, re, sys, urllib.parse
RAIZ = sys.argv[1]
H = lambda s: hashlib.md5(s.encode()).hexdigest()
class S(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def arq(self): return os.path.join(RAIZ, urllib.parse.unquote(self.path).strip('/'))
    def fim(self, c, b=b'', h=()):
        self.send_response(c)
        for k, v in h: self.send_header(k, v)
        self.send_header('Content-Length', str(len(b))); self.end_headers()
        if self.command == 'GET': self.wfile.write(b)
    def corpo(self):
        n = int(self.headers.get('Content-Length') or 0); r = b''
        while n > 0:
            q = self.rfile.read(min(n, 1 << 20))
            if not q: break
            r += q; n -= len(q)
        return r
    def pode(self):
        a = self.headers.get('Authorization') or ''
        d = dict(re.findall(r'(\w+)="?([^",]+)"?', a))
        if a.startswith('Digest') and d.get('response') == H(':'.join([H('marina:nas:certa'), 'n1', d.get('nc', ''), d.get('cnonce', ''), 'auth', H(self.command + ':' + d.get('uri', ''))])): return True
        self.corpo(); self.fim(401, h=[('WWW-Authenticate', 'Digest realm="nas", nonce="n1", qop="auth"'), ('WWW-Authenticate', 'Basic realm="nas"')]); return False
    def do_MKCOL(self):
        if not self.pode(): return
        if os.path.isdir(self.arq()): return self.fim(405)
        os.makedirs(self.arq()); self.fim(201)
    def do_PUT(self):
        if not self.pode(): return
        b = self.corpo()
        if not os.path.isdir(os.path.dirname(self.arq())): return self.fim(409)
        open(self.arq(), 'wb').write(b); self.fim(201)
    def do_PROPFIND(self):
        if not self.pode(): return
        d = self.arq(); r = ''
        for n in [''] + sorted(os.listdir(d)):
            f = os.path.join(d, n); e = os.path.isdir(f)
            r += '<D:response><D:href>/' + urllib.parse.quote(n) + ('/' if e and n else '') + '</D:href><D:propstat><D:prop><D:resourcetype>' + ('<D:collection/>' if e else '') + '</D:resourcetype></D:prop></D:propstat></D:response>'
        b = ('<?xml version="1.0"?><D:multistatus xmlns:D="DAV:">' + r + '</D:multistatus>').encode()
        self.send_response(207); self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b)
    def do_GET(self):
        if self.pode(): self.fim(200, open(self.arq(), 'rb').read()) if os.path.isfile(self.arq()) else self.fim(404)
    def do_DELETE(self):
        if not self.pode(): return
        if not os.path.isfile(self.arq()): return self.fim(404)
        os.unlink(self.arq()); self.fim(204)
s = http.server.ThreadingHTTPServer(('127.0.0.1', 0), S)
print(s.server_port, flush=True); s.serve_forever()
