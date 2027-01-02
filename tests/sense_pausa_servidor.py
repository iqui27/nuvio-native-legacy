#!/usr/bin/env python3
"""Add-on de mentira para tests/sense_pausa_shot.c: um manifesto, tres fontes em
enderecos locais diferentes (127.0.0.1/2/3) e o corpo do arquivo baixado no
ritmo pedido, segundo a segundo. So escuta no proprio aparelho: um socket por
endereco de loopback, nunca 0.0.0.0. No macOS o 127.0.0.2 e o 127.0.0.3 so
existem depois de `sudo ifconfig lo0 alias 127.0.0.2` (e .3)."""
import http.server, json, socketserver, sys, threading, time

PORTA = int(sys.argv[1]) if len(sys.argv) > 1 else 8799
RITMO = [21, 21, 14, 21, 22, 18, 14, 22]   # Mb/s em cada segundo da medida
BLOCO = b"\x1a\x45\xdf\xa3" + bytes(16380)


class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):
        pass

    def _json(self, o):
        b = json.dumps(o).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_GET(self):
        if self.path.endswith("/manifest.json"):
            return self._json({"id": "teste.fontes", "version": "1.0.0", "name": "AIOStreams", "description": "teste",
                               "resources": ["stream"], "types": ["movie", "series"], "idPrefixes": ["tt"], "catalogs": []})
        if "/stream/" in self.path:
            return self._json({"streams": [
                {"name": "AIOStreams 4K", "title": "Filme.2024.2160p.WEB-DL.mkv", "url": f"http://127.0.0.{i}:{PORTA}/f/{i}.mkv",
                 "behaviorHints": {"videoSize": 38000000000 - i, "filename": f"filme{i}.mkv"}} for i in (1, 2, 3)]})
        time.sleep(0.038)
        ini = int(self.headers.get("Range", "bytes=0-").split("=")[1].split("-")[0] or 0)
        total = 38000000000
        self.send_response(206)
        self.send_header("Content-Type", "video/x-matroska")
        self.send_header("Content-Range", f"bytes {ini}-{total - 1}/{total}")
        self.send_header("Content-Length", str(total - ini))
        self.end_headers()
        t0 = time.monotonic()
        try:
            for mbps in RITMO + [20] * 4:
                falta = mbps * 125000
                fatias = 20
                for k in range(fatias):
                    n = falta // fatias
                    while n > 0:
                        self.wfile.write(BLOCO[:min(n, len(BLOCO))])
                        n -= len(BLOCO)
                    time.sleep(max(0.0, t0 + (k + 1) / fatias - time.monotonic()))
                t0 += 1.0
        except OSError:
            pass
        self.close_connection = True


class S(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True


for fim in (2, 3):
    try:
        extra = S((f"127.0.0.{fim}", PORTA), H)
    except OSError as e:
        print(f"127.0.0.{fim}:{PORTA} fora: {e}", file=sys.stderr, flush=True)
        continue
    threading.Thread(target=extra.serve_forever, daemon=True).start()
S(("127.0.0.1", PORTA), H).serve_forever()
