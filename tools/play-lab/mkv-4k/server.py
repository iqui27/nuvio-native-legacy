"""Loopback-only test server for the synthetic index-at-EOF fixture."""
import argparse
import json
import re
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit

from fixture import CUES_AT, TOTAL, Fixture

DEFAULT_PORT = 48572


def interval(value, total=TOTAL):
    if value is None:
        return 0, total-1, total-1
    match = re.fullmatch(r"bytes=(\d{0,19})-(\d{0,19})", value.strip(), re.I)
    if not match:
        raise ValueError
    a, b = match.groups()
    if not a:
        if not b or int(b) == 0:
            raise ValueError
        return max(0, total-int(b)), total-1, total-1
    start = int(a)
    requested = int(b) if b else total-1
    if start >= total or requested < start:
        raise ValueError
    return start, min(requested, total-1), requested


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    timeout = 10

    def log_message(self, *args):
        pass  # Never log query strings or arbitrary header values.

    def do_HEAD(self):
        self.respond(False)

    def do_GET(self):
        self.respond(True)

    def empty(self, status, extra=None):
        self.send_response(status)
        for name, value in (extra or {}).items():
            self.send_header(name, value)
        self.send_header("Content-Length", "0")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Connection", "close")
        self.end_headers()

    def respond(self, body):
        path = urlsplit(self.path).path
        match = re.fullmatch(r"/(echo|clip)/(start|media|direct)\.mkv", path)
        if not match:
            self.empty(404)
            return
        mode, route = match.groups()
        total = self.server.fixture.total
        if not self.server.fixture.echo:
            mode = "clip"
        t0 = time.monotonic()
        event = dict(at_ms=time.time_ns()//1_000_000, mode=mode, route=route,
                     method=self.command, sent=0)
        try:
            if route == "start":
                event["status"] = 302
                self.empty(302, {"Location": f"http://localhost:{self.server.server_port}/{mode}/media.mkv"})
                return
            value = self.headers.get("Range")
            try:
                if len(self.headers.get_all("Range", [])) > 1:
                    raise ValueError
                start, last, requested = interval(value, total)
            except ValueError:
                event["status"] = 416
                self.empty(416, {"Content-Range": f"bytes */{total}"})
                return
            status = 206 if value is not None else 200
            advertised = requested if mode == "echo" else last
            event.update(status=status, start=start, request_end=requested,
                         response_end=advertised, length=last-start+1)
            self.send_response(status)
            self.send_header("Content-Type", "video/x-matroska")
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Content-Length", str(last-start+1))
            self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "close")
            if status == 206:
                self.send_header("Content-Range", f"bytes {start}-{advertised}/{total}")
            self.end_headers()
            if body:
                for block in self.server.fixture.blocks(start, last+1):
                    self.wfile.write(block)
                    event["sent"] += len(block)
        except (BrokenPipeError, ConnectionResetError, TimeoutError, ConnectionAbortedError):
            event["aborted"] = True
        finally:
            event["elapsed_ms"] = round((time.monotonic()-t0)*1000, 2)
            self.server.record(event)


def make_server(port, fixture, record):
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    server.fixture = fixture
    server.record = record
    return server


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=DEFAULT_PORT)
    args = parser.parse_args()
    fixture = Fixture()
    def log(event):
        print(json.dumps(event, separators=(",", ":")), flush=True)
    with make_server(args.port, fixture, log) as server:
        log(dict(ready=True, port=server.server_port, total=TOTAL, cues=CUES_AT))
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
