#!/usr/bin/env python3
"""Compare identical MP4 video samples against loopback-only origins."""
import argparse
import hashlib
import http.server
import json
import os
from pathlib import Path
import re
import statistics
import subprocess
import tempfile
import threading
import time


def ffmpeg(*args):
    env = {k: v for k, v in os.environ.items() if not k.lower().endswith("_proxy")}
    env.pop("FFREPORT", None)
    return subprocess.run(
        ["ffmpeg", "-nostdin", "-v", "error", *args],
        env=env, capture_output=True, timeout=15,
    )


def media(folder):
    original = folder / "original.mp4"
    fast = folder / "faststart.mp4"
    ffmpeg("-f", "lavfi", "-i", "testsrc2=size=320x180:rate=24:duration=24",
           "-c:v", "mpeg4", "-threads", "1", "-q:v", "5", "-g", "24",
           original).check_returncode()
    ffmpeg("-i", original, "-c", "copy", "-movflags", "+faststart", fast).check_returncode()
    clips = {p.stem: p.read_bytes() for p in (original, fast)}
    for name, clip in clips.items():
        if (clip.index(b"moov") < clip.index(b"mdat")) != (name == "faststart"):
            raise RuntimeError("unexpected MP4 layout")
    return clips


class LocalServer(http.server.ThreadingHTTPServer):
    # FFmpeg sometimes opens the next range before releasing its current one.
    daemon_threads = False


class Origin(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        if self.path != "/clip.mp4":
            return self.send_error(404)
        self.connection.settimeout(2)
        origin = self.server
        data = origin.clip
        match = re.fullmatch(r"bytes=(\d+)-(\d*)", self.headers.get("Range", ""))
        start, end, status = 0, len(data) - 1, 200
        if origin.ranges and match:
            status = 206
            start = int(match[1])
            end = min(int(match[2] or end), end)
            if start > end:
                self.send_response(416)
                self.send_header("Content-Range", f"bytes */{len(data)}")
                self.end_headers()
                return
        request = {"status": status, "start": start, "end": end, "sent": 0}
        origin.requests.append(request)
        time.sleep(origin.delay_ms / 1000)
        try:
            self.send_response(status)
            if origin.ranges:
                self.send_header("Accept-Ranges", "bytes")
            if status == 206:
                self.send_header("Content-Range", f"bytes {start}-{end}/{len(data)}")
            self.send_header("Content-Type", "video/mp4")
            self.send_header("Content-Length", str(end - start + 1))
            self.end_headers()
            for pos in range(start, end + 1, 32768):
                block = data[pos:min(end + 1, pos + 32768)]
                self.wfile.write(block)
                request["sent"] += len(block)
                time.sleep(len(block) / (4 * 1024 * 1024))
        except (BrokenPipeError, ConnectionResetError, TimeoutError):
            pass  # FFmpeg canceled this transfer after reading enough bytes.


def decode(url, position):
    return ffmpeg("-protocol_whitelist", "file,http,tcp", "-ss", str(position),
                  "-threads", "1", "-i", url, "-frames:v", "1", "-threads", "1",
                  "-pix_fmt", "yuv420p", "-f", "rawvideo", "pipe:1")


def probe(data, position, ranges, delay, expected):
    with LocalServer(("127.0.0.1", 0), Origin) as server:
        server.clip, server.ranges, server.delay_ms = data, ranges, delay
        server.requests = []
        thread = threading.Thread(target=server.serve_forever, args=(0.01,), daemon=True)
        thread.start()
        try:
            start = time.perf_counter()
            result = decode(f"http://127.0.0.1:{server.server_port}/clip.mp4", position)
            elapsed = time.perf_counter() - start
        finally:
            server.shutdown()
            thread.join()
    if not server.requests:
        raise RuntimeError("no request to local server")
    if result.returncode or not result.stdout:
        state = "decode_failed"
    elif result.stdout != expected:
        state = "different_frame"
    else:
        state = "ok"
    return {"result": state, "process_ms": round(elapsed * 1000, 2),
            "payload_sent": sum(r["sent"] for r in server.requests), "requests": server.requests}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runs", type=int, choices=range(1, 11), default=3)
    parser.add_argument("--delay-ms", type=int, choices=range(501), default=20,
                        metavar="0-500")
    args = parser.parse_args()
    report = {"runs": args.runs, "delay_ms": args.delay_ms, "cases": []}
    with tempfile.TemporaryDirectory(prefix="nuvio-startup-") as temp:
        clips = media(Path(temp))
        report["file_sizes"] = {key: len(v) for key, v in clips.items()}
        for position in [0, 12]:
            local = decode(Path(temp) / "original.mp4", position)
            local.check_returncode()
            if len(local.stdout) != 320 * 180 * 3 // 2:
                raise RuntimeError("expected one decoded video frame")
            trials = {(name, ranges): [] for name in clips for ranges in [True, False]}
            for i in range(args.runs):
                for name, ranges in (reversed(trials) if i % 2 else trials):
                    trials[name, ranges].append(probe(clips[name], position, ranges,
                                                      args.delay_ms, local.stdout))
            for (name, ranges), samples in trials.items():
                valid = [s for s in samples if s["result"] == "ok"]
                report["cases"].append({
                    "layout": name, "range": ranges, "position_s": position,
                    "expected_frame_sha256": hashlib.sha256(local.stdout).hexdigest(),
                    "success": len(valid), "samples": samples,
                    "median_ms": statistics.median(s["process_ms"] for s in valid) if valid else None,
                })
    print(json.dumps(report, indent=2))
    # With Range enabled both layouts must work. A server ignoring Range may
    # legitimately be unseekable, but a successful wrong frame is never OK.
    if any(case["range"] and case["success"] != args.runs for case in report["cases"]):
        raise SystemExit("failed to decode a Range-enabled source")
    if any(s["result"] == "different_frame" for c in report["cases"] for s in c["samples"]):
        raise SystemExit("a decoded frame differed from the local reference")


if __name__ == "__main__":
    main()
