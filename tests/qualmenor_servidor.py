#!/usr/bin/env python3
"""TorBox e Real-Debrid de mentira, so em 127.0.0.1, para tests/qualmenor.sh.

As formas das respostas seguem a documentacao publica (api-docs.torbox.app,
api.real-debrid.com). Os trechos sao pacotes TS com PTS: a playlist anuncia
5,000 s e os trechos tem 6,006 e 4,004 s, como o repositorio ja mediu no TorBox.
"""
import json, re, struct, sys, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

N, DUR = 120, 600.0
PEDIDOS = []

def pts_real(k):
    return 1.4 + (k // 2) * 10.010 + (6.006 if k % 2 else 0)

def ts(k, bytes_, canais=True):
    p = int(pts_real(k) * 90000)
    pts = bytes([0x21 | (p >> 29) & 0xE, (p >> 22) & 0xFF, 1 | (p >> 14) & 0xFE, (p >> 7) & 0xFF, 1 | (p << 1) & 0xFE])
    pes = b"\0\0\1\xe0\0\0\x80\x80\x05" + pts + b"\0\0\0\1\x65"
    pkt = b"\x47\x41\x00\x10" + pes
    nulo = b"\x47\x1f\xff\x10" + b"\xff" * 184
    um = pkt + b"\xff" * (188 - len(pkt))
    aac = b"\0\0\1\xc0\0\0\x80\x80\x05" + pts + bytes([0xFF, 0xF1, 0x4C, 2 << 6, 0, 0, 0])   # ADTS estereo
    if canais: um += b"\x47\x41\x01\x10" + aac + b"\xff" * (184 - len(aac))
    return (um + nulo * (bytes_ // 188))[:max(188, bytes_ // 188 * 188)]

def lista(cen, banda):
    linhas = ["#EXTM3U", "#EXT-X-VERSION:3", "#EXT-X-TARGETDURATION:5"]
    n = N if "curta" not in cen else N // 2
    for k in range(n):
        linhas += ["#EXTINF:5.000,", f"/seg/{cen}/{k}.ts?token=SEGREDO"]
    if "semfim" not in cen:
        linhas.append("#EXT-X-ENDLIST")
    return "\n".join(linhas) + "\n"

class H(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.0"
    def log_message(self, *a): pass
    def responder(self, st, corpo, tipo="application/json", extra=()):
        if isinstance(corpo, (dict, list)): corpo = json.dumps(corpo)
        if isinstance(corpo, str): corpo = corpo.encode()
        self.send_response(st); self.send_header("Content-Type", tipo)
        self.send_header("Content-Length", str(len(corpo)))
        for a, b in extra: self.send_header(a, b)
        self.end_headers()
        try: self.wfile.write(corpo)
        except (BrokenPipeError, ConnectionResetError): pass

    def faixa(self, tudo):
        m = re.match(r"bytes=(\d+)-(\d+)", self.headers.get("Range", ""))
        if not m: return self.responder(200, tudo, "video/mp2t")
        a, b = int(m[1]), min(int(m[2]), len(tudo) - 1)
        self.responder(206, tudo[a:b + 1], "video/mp2t", [("Content-Range", f"bytes {a}-{b}/{len(tudo)}")])

    def do_GET(self):
        u = urlparse(self.path); q = {k: v[0] for k, v in parse_qs(u.query).items()}
        base = f"http://127.0.0.1:{self.server.server_port}"
        auth = self.headers.get("Authorization")
        if u.path != "/pedidos": PEDIDOS.append(self.path)
        if u.path == "/pedidos": return self.responder(200, "\n".join(PEDIDOS), "text/plain")
        if u.path.startswith(("/tb/", "/rd/")) and auth != "Bearer teste": return self.responder(401, {"error": "bad_token"})
        if u.path == "/tb/stream/createstream":
            item = int(q["id"])
            assert q["scrobbling_enabled"] == "false" and q["type"] in ("torrent", "usenet")
            if item == 2: return self.responder(403, {"success": False, "error": "PLAN_RESTRICTED_FEATURE", "detail": "User is not allowed to use web streaming. Please upgrade your plan to use this feature.", "data": None})
            if item == 3: return self.responder(404, {"success": False, "error": "ITEM_NOT_FOUND", "detail": "Item not found.", "data": None})
            if item == 4: return self.responder(429, "300 per 1 minute", "text/plain")
            cen = {5: "semfim", 6: "curta", 7: "sembanda", 13: "nopts", 14: "semcanais"}.get(item, "ok")
            res = int(q["chosen_resolution_index"])
            auds = [{"index": 1, "codec": "eac3", "default": True, "channels": 6, "language": "eng"},
                    {"index": 2, "codec": "aac", "default": False, "channels": 2, "language": "por"}]
            d = {"hls_url": f"{base}/hls/{cen}/{res}/master.m3u8?token=SEGREDO", "presigned_token": "SEGREDO", "user_token": "SEGREDO",
                 "subtitle_index": None, "audio_index": 0 if item == 8 else int(q["chosen_audio_index"]),
                 "resolution_index": None if item == 9 else res, "is_transcoding": True, "needs_transcoding": True,
                 "metadata": {"video": {"codec": "hevc" if item == 10 else "h264", "width": 1920, "height": 1080,
                                        "pixel_format": "yuv420p10le" if item == 10 else "yuv420p", "bitrate": 20000000, "duration": DUR},
                              "audios": auds[:1] if item == 11 else auds, "subtitles": []}}
            if item == 12: d["metadata"]["video"].pop("pixel_format")
            return self.responder(200, {"success": True, "error": None, "detail": "ok", "data": d})
        if u.path == "/rd/downloads":
            assert int(q["limit"]) <= 5000
            return self.responder(200, [{"id": f"{c}ID", "filename": f"{c}.mkv", "filesize": 1500000000, "link": "https://real-debrid.com/d/x",
                                         "host": "real-debrid.com", "chunks": 32, "download": f"https://x1.download.example/d/{c}ID/{c}.mkv", "generated": "2026-12-31T00:00:00.000Z"}
                                        for c in ("OUTRO", "UM", "DOIS", "HDR", "NADA", "QUEBRA", "IGNORA", "FIXA")])
        m = re.match(r"/rd/streaming/(mediaInfos|transcode)/(\w+)ID$", u.path)
        if m and m[1] == "mediaInfos":
            if m[2] == "QUEBRA": return self.responder(503, {"error": "service_unavailable"})
            a = {"und1": {"stream": "0:1", "lang": "Undefined", "lang_iso": "und", "codec": "aac", "sampling": 48000, "channels": 2.0}}
            # Fora de ordem de proposito: quem manda e o "stream".
            if m[2] in ("DOIS", "FIXA"): a = {"por1": dict(a["und1"], stream="0:2", lang_iso="por"), "eng1": dict(a["und1"], stream="0:1", lang_iso="eng")}
            return self.responder(200, {"filename": f"{m[2]}.mkv", "duration": DUR, "bitrate": 20000000, "size": 1500000000,
                "details": {"video": {"und1": {"stream": "0:0", "lang": "Undefined", "lang_iso": "und", "codec": "h264",
                                              "colorspace": "yuv420p10le" if m[2] == "HDR" else "yuv420p", "width": 1920, "height": 1080}},
                            "audio": a, "subtitles": []}})
        if m:
            if m[2] == "NADA": return self.responder(200, {"apple": [], "dash": [], "liveMP4": [], "h264WebM": []})
            return self.responder(200, {"apple": {q: f"{base}/t/{m[2]}ID/{'zzz9' if m[2] == 'FIXA' else 'eng1' if m[2] == 'DOIS' else 'und1'}/none/aac/{q}.m3u8"
                          for q in ("full", "480p_1mbps", "1080p_8mbps", "720p_4mbps", "1080p_4mbps", "480p_2mbps", "720p_2mbps")},
                "dash": {"full": f"{base}/nao.mpd"}, "liveMP4": {"full": f"{base}/nao.mp4"}, "h264WebM": {"full": f"{base}/nao.webm"}})
        # Daqui em diante e entrega: a chave da conta nunca pode vir.
        if auth: return self.responder(400, "a chave vazou para a entrega", "text/plain")
        m = re.match(r"/t/(\w+)ID/(\w+)/none/aac/\w+\.m3u8$", u.path)
        if m:   # ?t=: a playlist cobre so o resto
            resto = DUR - (0 if m[1] == "IGNORA" else int(q["t"])); ls = ["#EXTM3U", "#EXT-X-TARGETDURATION:5"]
            while resto > 0: ls += [f"#EXTINF:{min(5, resto):.3f},", f"/nunca/{len(ls)}.ts"]; resto -= 5
            return self.responder(200, "\n".join(ls + ["#EXT-X-ENDLIST"]) + "\n", "application/vnd.apple.mpegurl")
        m = re.match(r"/hls/(\w+)/(\d)/\w+\.m3u8$", u.path)
        if m:
            banda = {9: 19000000, 5: 8000000, 4: 4500000, 3: 2200000}[int(m[2])]
            if m[1] == "sembanda": return self.responder(200, lista(m[1], 0), "application/vnd.apple.mpegurl")
            return self.responder(200, f"#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH={banda},RESOLUTION=1280x720\n/media/{m[1]}/{m[2]}.m3u8\n", "application/vnd.apple.mpegurl")
        m = re.match(r"/media/(\w+)/(\d)\.m3u8$", u.path)
        if m: return self.responder(200, lista(m[1], 0), "application/vnd.apple.mpegurl")
        m = re.match(r"/seg/(\w+)/(\d+)\.ts$", u.path)
        if m: return self.faixa(b"\0" * 5000 if m[1] == "nopts" else ts(int(m[2]), 2800000, m[1] != "semcanais"))
        if u.path == "/original.mkv":
            if self.headers.get("X-Fonte") != "sim": return self.responder(403, "")
            if q.get("lenta"): time.sleep(0.4)
            a = int(re.match(r"bytes=(\d+)-", self.headers["Range"])[1])
            return self.responder(206, b"\0" * (6 << 20), "video/x-matroska", [("Content-Range", f"bytes {a}-{a + (6 << 20) - 1}/1500000000")])
        self.responder(404, "")

if __name__ == "__main__":
    s = ThreadingHTTPServer(("127.0.0.1", 0), H)
    print(s.server_port, flush=True)
    s.serve_forever()
