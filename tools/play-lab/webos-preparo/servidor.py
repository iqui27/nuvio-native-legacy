"""Loopback-only origin. No traffic outside the private network namespace."""
import http.server
import re
import select
import socket
import subprocess
import sys
import threading

assert [name for _, name in socket.if_nameindex()] == ["lo"]
payload = bytes(i % 251 for i in range(65536))
playlist = b" " * 88 + b"#EXTM3U\n" + payload[96:]


class Origin(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass

    def do_GET(self):
        case = self.server.case
        first = not self.server.requests
        requested = self.headers.get("Range", "")
        self.server.requests.append((requested, self.headers.get("X-Lab")))
        if first and case == "redirect":
            self.send_response(307)
            self.send_header("Location", "/final.mp4")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        m = re.fullmatch("bytes=0-([0-9]+)", requested)
        assert m
        end = min(65535, int(m[1]))
        start, total = 0, "65536"
        if first:
            if case == "short":
                end = 63
            if case == "unknown":
                total = "*"
            if case == "wrong":
                start, end = 1, 256
        data = playlist if case == "playlist" else payload
        whole = first and case == "whole"
        self.send_response(200 if whole else 206)
        if not whole:
            self.send_header("Content-Range", f"bytes {start}-{end}/{total}")
        self.send_header("Content-Length", str(end - start + 1))
        self.send_header("Content-Type", "video/mp4")
        self.send_header("Connection", "close")
        self.end_headers()
        delay = {"normal": .090, "slow": .620}.get(case, 0) if end <= 255 else 0
        if delay and select.select([self.connection], [], [], delay)[0]:
            return
        self.wfile.write(data[start:end + 1])


def run(origin, case, variant, rep):
    origin.case, origin.requests = case, []
    url = f"http://localhost:{origin.server_port}/fixture.mp4"
    process = subprocess.run([sys.argv[1], url, variant, case], check=True,
                             capture_output=True, text=True, timeout=10)
    rows = process.stdout.splitlines()
    result, = [line for line in rows if line.startswith("RESULT ")]
    hit, active, verified, prep, startup, read = map(int, result.split()[1:])
    reused = variant == "B" and case in ("fast", "normal", "slow", "playlist")
    timeout = case == "slow" and variant == "A"
    outcome = "playlist" if case == "playlist" else "timeout" if timeout else "ready"
    assert any(f"startup result={outcome} " in line for line in rows), (case, variant)
    assert hit == int(reused) and active == int(outcome == "ready")
    assert verified == int(case != "playlist")
    prep_gets = 0 if variant == "N" else 2 if case == "redirect" else 1
    prep_range = "bytes=0-63" if variant == "A" else "bytes=0-255"
    expected = [(prep_range, "same")] * prep_gets
    header = "changed" if case == "headers" else "same"
    if not reused:
        expected.append(("bytes=0-255", header))
    assert origin.requests[:len(expected)] == expected, (case, variant, len(origin.requests))
    media = origin.requests[len(expected):]
    assert len(media) == verified
    for rng, value in media:
        assert int(re.fullmatch("bytes=0-([0-9]+)", rng)[1]) >= 65535 and value == header
    if timeout:
        assert 480000 <= startup < 2000000
    print(rep, case, variant, hit, prep_gets, 1 - hit, verified, outcome, prep, startup,
          read if verified else "", sep=",", flush=True)


with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Origin) as server:
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print("rep,scenario,variant,reuse,prep_gets,probe_gets,media_verified,cache,"
          "prep_us,startup_us,read_64k_us", flush=True)
    for rep in range(1, int(sys.argv[2]) + 1):
        for case in ("fast", "normal", "slow", "playlist"):
            for variant in ("AB" if rep % 2 else "BA"):
                run(server, case, variant, rep)
    run(server, "disabled", "N", 1)
    for case in ("headers", "session", "unproven", "short", "unknown", "wrong", "whole", "redirect"):
        run(server, case, "B", 1)
    server.shutdown()
