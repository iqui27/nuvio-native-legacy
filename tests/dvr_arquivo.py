# Arquivo de canal de mentira: a.ts cai no meio duas vezes; fechada.m3u8 tem 90 pedacos;
# deslizante.m3u8 nunca termina; chave.m3u8 e cifrada; some.ts nao existe mais.
import http.server, sys, socketserver
def pedaco(n, k): return b''.join(b'\x47' + bytes([n & 255, (n >> 8) & 255, j & 255]) + bytes([(n * 7 + j) & 255]) * 184 for j in range(k))
A = pedaco(1, 9000); quedas = [0]; passo = [0]; ruim = [0]
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.0'
    def log_message(s, *a): pass
    def manda(s, b, tam=None):
        s.send_response(200); s.send_header('Content-Length', str(tam or len(b))); s.end_headers(); s.wfile.write(b)
    def do_GET(s):
        p = s.path.split('?')[0].strip('/')
        if p == 'a.ts':
            quedas[0] += 1
            return s.manda(A[:len(A) * quedas[0] // 3 + 77], len(A)) if quedas[0] < 3 else s.manda(A)
        if p == 'a.cru': return s.manda(A)
        if p == 'mestre.m3u8': return s.manda(b'#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=10\nnada.m3u8\n#EXT-X-STREAM-INF:BANDWIDTH=90\nfechada.m3u8\n')
        if p == 'fechada.m3u8': return s.manda(b'#EXTM3U\n#EXT-X-TARGETDURATION:4\n#EXT-X-MEDIA-SEQUENCE:0\n' + b''.join(b'#EXTINF:4.0,\r\nseg/%d.ts\n' % i for i in range(90)) + b'#EXT-X-ENDLIST\n')
        if p == 'deslizante.m3u8':
            i = passo[0]; passo[0] += 3
            return s.manda(b'#EXTM3U\n#EXT-X-TARGETDURATION:1\n#EXT-X-MEDIA-SEQUENCE:%d\n' % i + b''.join(b'#EXTINF:1.0,\nseg/%d.ts\n' % k for k in range(i, i + 5)))
        if p == 'chave.m3u8': return s.manda(b'#EXTM3U\n#EXT-X-KEY:METHOD=AES-128,URI="k"\n#EXTINF:4,\nseg/1.ts\n#EXT-X-ENDLIST\n')
        if p.startswith('seg/'):
            n = int(p[4:-3])
            if n == 7 and not ruim[0]: ruim[0] = 1; return s.manda(pedaco(7, 40)[:3000], 40 * 188)
            return s.manda(pedaco(n, 40))
        s.send_response(404); s.end_headers()
class S(socketserver.ThreadingMixIn, http.server.HTTPServer): daemon_threads = True
v = S(('127.0.0.1', 0), H); print(v.server_address[1], flush=True); v.serve_forever()
