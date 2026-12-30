"""A/B under the real moviebuffer startup deadline, using only loopback."""
import http.server
import re
import select
import subprocess
import sys
import threading
import time


# Case, Content-Range, body delay (ms), expected result in A and B, bytes.
# "early" means the original timed out and B must reject at end of headers.
cases = [
    ("shift", "1-256/4096", 1000, "early", 0),
    ("long", "0-256/4096", 1000, "early", 0),
    ("fast_shift", "1-256/4096", 0, "unavailable", 0),
    ("late_eoh", "1-255/4096", 1000, "early", 0),
    ("valid325", "0-255/4096", 325, "ready", 256),
    ("valid430", "0-255/4096", 430, "ready", 256),
    ("short_eof", "0-126/127", 10, "ready", 127),
    ("unknown", "0-255/*", 80, "unavailable", 0),
    ("malformed", "0-255/12", 80, "unavailable", 0),
    ("bounded200", None, 80, "unavailable", 0),
    ("open200", "0-255/256", 0, "ready", 256),
    ("hints", "0-255/4096", 10, "ready", 256),
    ("redirect", "0-255/4096", 10, "ready", 256),
    ("redirect_shift", "1-256/4096", 1000, "early", 0),
    ("seq_shift", "1-256/4096", 1000, "timeout", 0),
    ("valid_stall", "0-255/4096", 1000, "timeout", 0),
]


class Origin(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass

    def do_GET(self):
        case, interval, delay, _, _ = self.server.case
        requested = self.headers.get("Range")
        self.server.hops.append((self.path, requested, bool(self.headers.get("Authorization"))))
        if case.startswith("redirect") and self.path == "/start":
            self.send_response(307)
            self.send_header("Location", f"http://127.0.0.1:{self.server.server_port}/final")
            self.send_header("Content-Range", "bytes 1-256/4096")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        if case == "hints":
            self.send_response_only(103)
            self.send_header("Content-Range", "bytes 1-256/4096")
            self.end_headers()
        if case == "open200" and requested == "bytes=0-":
            interval = None
        self.send_response(206 if interval else 200)
        length = 256
        if interval:
            self.send_header("Content-Range", "bytes " + interval)
            lo, hi = map(int, interval.split("/")[0].split("-"))
            length = hi - lo + 1
        self.send_header("Content-Length", str(length))
        self.send_header("Connection", "close")
        if case == "late_eoh":
            self.flush_headers()
            time.sleep(.100)
        self.end_headers()
        if delay:
            sent = time.monotonic_ns()
            # No pipelining. Observe a peer close before the scheduled body.
            if select.select([self.connection], [], [], delay / 1000)[0]:
                try:
                    assert not self.connection.recv(1)
                except ConnectionResetError:
                    pass
                self.server.close_us = (time.monotonic_ns() - sent) // 1000
                self.server.closed.set()
                return
        self.wfile.write(b"x" * length)


pattern = re.compile(r"\[movie-buffer\] startup result=([a-z_]+) probe_bytes=(\d+) "
                     r"wait_us=(\d+) cancel_us=(\d+) join_us=(\d+) discard_us=(\d+) total_us=(\d+)")


def measure(server, record, variant, binary, rep):
    case, _, delay, expected, count = record
    workers = 1 if case in ("open200", "seq_shift") else 3
    early = expected == "early" and variant == "B"
    if expected == "early":
        expected = "unavailable" if early else "timeout"
    server.case, server.hops = record, []
    server.closed, server.close_us = threading.Event(), -1
    url = f"http://localhost:{server.server_port}/start"
    rows = subprocess.run([binary, url, "64", "", "0", str(workers)], input="q\n",
                          stdout=subprocess.PIPE, text=True, check=True, timeout=5).stdout.splitlines()
    line, = [r for r in rows if r.startswith("[movie-buffer] startup")]
    m = pattern.fullmatch(line)
    assert m, case
    result = m[1]
    got, wait, cancel, join, discard, total = map(int, m.groups()[1:])
    if delay == 1000:
        assert server.closed.wait(.25), (case, variant, "no early socket close")
    print(rep, variant, case, workers, result, got, wait, cancel, join, discard, total,
          server.close_us, len(server.hops), sep=",", flush=True)
    hops = [("/start", "bytes=0-255", True)]
    if case.startswith("redirect"):
        hops.append(("/final", "bytes=0-255", False))
    if case == "open200":
        hops.append(("/start", "bytes=0-", True))
    assert server.hops == hops, (case, variant, len(server.hops))
    assert result == expected and got == count, (case, variant, expected, result, got)
    assert any(f"connections={workers} " in r for r in rows)
    assert ("URL OFF" in rows) == (result != "ready") and "STOPPED" in rows
    if result == "ready":
        assert cancel == discard == 0 and wait + join <= total
    else:
        assert cancel + join <= discard and wait + discard <= total
    if early:
        assert 0 <= server.close_us < 250_000 and total < 400_000
        if case == "late_eoh":
            assert wait >= 95_000
    elif result == "timeout":
        assert 480_000 <= wait <= total < 2_000_000
    else:
        assert total >= delay * 1000


with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Origin) as server:
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print("rep,variant,case,workers,result,probe_bytes,wait_us,cancel_us,join_us,"
          "discard_us,total_us,close_after_header_us,requests", flush=True)
    variants = [("A", sys.argv[1]), ("B", sys.argv[2])]
    for rep in range(1, int(sys.argv[3]) + 1):
        for record in cases:
            for variant, binary in variants:
                measure(server, record, variant, binary, rep)
        variants.reverse()
    server.shutdown()
