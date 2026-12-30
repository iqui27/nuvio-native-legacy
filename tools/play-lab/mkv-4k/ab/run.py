"""Execute one JVM test class with a fresh loopback server per revision."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import threading

from fixture import TOTAL, CUES_AT, Fixture
from server import Handler, make_server


class Scenarios(Handler):
    def respond(self, body):
        # The four controls only alter the response at the index. The initial
        # request must supply exactly the same bytes and total as the control.
        if self.path in {f"/clip/{x}.mkv" for x in ("offset", "short", "cut", "total")}:
            if self.headers.get("Range", "").startswith(f"bytes={CUES_AT}-"):
                self.bad_range(self.path[6:-4], body)
            else:
                self.path = "/clip/direct.mkv"
                super().respond(body)
        elif self.path in ("/clip/same.mkv", "/echo/same.mkv"):
            mode = self.path.split("/")[1]
            url = f"http://127.0.0.1:{self.server.server_port}/{mode}/media.mkv"
            self.empty(302, {"Location": url})
            self.server.record(dict(mode=mode, route="same", status=302, sent=0))
        else:
            super().respond(body)

    def bad_range(self, kind, body):
        start = CUES_AT - int(kind == "offset")
        end = TOTAL - 1 - int(kind in ("short", "total"))
        total = TOTAL - int(kind == "total")
        length = end - start + 1
        payload = length - int(kind == "cut")
        self.send_response(206)
        self.send_header("Content-Range", f"bytes {start}-{end}/{total}")
        self.send_header("Content-Length", str(length))
        self.send_header("Connection", "close")
        self.end_headers()
        sent = 0
        try:
            if body:
                for block in self.server.fixture.blocks(start, start + payload):
                    self.wfile.write(block)
                    sent += len(block)
        except (ConnectionResetError, BrokenPipeError):
            pass
        self.server.record(dict(mode="clip", route=kind, status=206, start=start,
                                length=length, sent=sent))


def run(klass, count, which, sample):
    events = []
    prefix = Path("results") / (klass + "-" + which)
    sha = hashlib.sha256(sample.tail).hexdigest()
    cp = f"jvm/framework:jvm/test:{which}/product:" + Path("jvm/basecp").read_text()
    with make_server(0, sample, events.append) as http:
        http.RequestHandlerClass = Scenarios
        thread = threading.Thread(target=http.serve_forever, daemon=True)
        thread.start()
        try:
            cmd = ["java", "-Xmx312m", "-XX:ActiveProcessorCount=2", "-XX:+UseSerialGC",
                   "-XX:TieredStopAtLevel=1", "-Djava.net.preferIPv4Stack=true",
                   "-Dlab.index.sha256=" + sha, "-cp", cp, "playlab." + klass,
                   which, str(http.server_port), str(count)]
            with prefix.with_suffix(".csv").open("w") as out, prefix.with_suffix(".err").open("w") as err:
                result = subprocess.run(cmd, stdout=out, stderr=err, timeout=150)
        finally:
            http.shutdown()
            thread.join(timeout=5)
            prefix.with_suffix(".json").write_text(json.dumps(events, separators=(",", ":")))
    if result.returncode:
        raise SystemExit(prefix.with_suffix(".err").read_text()[:2000])
    rows = prefix.with_suffix(".csv").read_text().splitlines()
    print(klass, which, len(rows) - 1, "rows", len(events), "requests")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("test", choices=("Reader", "Matroska", "Invalid"))
    parser.add_argument("count", type=int)
    args = parser.parse_args()
    os.chdir(Path(__file__).resolve().parent)
    sample = Fixture()
    for name in ("before", "after", "fixed"):
        run(args.test, args.count, name, sample)
