"""Validate the fixture through a self-closing IPv4 loopback server."""
import hashlib
import http.client
import json
import os
import socket
import subprocess
import threading
from fixture import (Fixture, SOURCE, TOTAL, TAIL, CUES_AT, CUES_ID, TARGET_ID,
                     POSITION, VOID, SEGMENT, SEEK_HEAD, element, children, require)
from server import make_server

OVER = CUES_AT + 1_048_576 - 1
AT = "17.25"


def run(*args):
    env = {k: v for k, v in os.environ.items() if not k.lower().endswith("_proxy")}
    env["no_proxy"] = "localhost,127.0.0.1"
    return subprocess.check_output(args, timeout=45, env=env, text=True).strip()


def probe(path):
    desc = json.loads(run("ffprobe", "-v", "error", "-show_entries",
        "stream=codec_name,profile,level,width,height,pix_fmt,color_range,color_space,"
        "color_transfer,color_primaries,r_frame_rate,channels,sample_rate,channel_layout:"
        "format=size,duration", "-of", "json", str(path)))
    video, audio = desc["streams"]
    for k, v in dict(codec_name="h264", profile="High", level=51, width=3840,
                     height=2160, r_frame_rate="24/1", pix_fmt="yuv420p",
                     color_range="tv", color_space="bt709").items():
        require(video[k] == v, f"unexpected {k}")
    for k, v in dict(codec_name="aac", profile="LC", channels=2, sample_rate="48000",
                     channel_layout="stereo").items():
        require(audio[k] == v, f"unexpected {k}")
    require(float(desc["format"]["duration"]) >= 48, "video too short")
    return desc


def frames(path, at=None):
    flags = ["-ss", at] if at else []
    n = 1 if at else 2
    lines = run("ffmpeg", "-v", "error", "-nostdin", "-threads", "2", *flags,
                "-i", str(path), "-map", "0:v:0", "-frames:v", str(n),
                "-c:v", "rawvideo", "-threads:v", "1", "-pix_fmt", "yuv420p",
                "-f", "framehash", "-hash", "sha256", "-")
    values = [row.split(",")[-1].strip() for row in lines.splitlines() if not row.startswith("#")]
    require(len(values) == n and len(set(values)) == n, "motion/frame check failed")
    return values


def layout(f):
    prefix = f.prefix
    _, _, seg = element(prefix, 0)
    tag, base, end = element(prefix, seg)
    require((tag, base, end) == (SEGMENT, f.base, TOTAL), "wrong virtual Segment")
    tag, head, end = element(prefix, base)
    require(tag == SEEK_HEAD, "wrong SeekHead")
    seeks = {}
    for _, _, begin, stop in children(prefix, head, end):
        fields = {tag: prefix[a:b] for tag, _, a, b in children(prefix, begin, stop)}
        seeks[fields[TARGET_ID]] = base + int.from_bytes(fields[POSITION], "big")
    require(seeks[CUES_ID] == CUES_AT, "wrong virtual seek target")
    require(element(prefix, end)[2] == f.preserved, "wrong header padding")
    for start, header, stop in f.voids:
        require(element(header, 0) == (VOID, 6, stop-start), "wrong sparse interval")
    tag, start, end = element(f.tail, 0)
    require((tag, end) == (CUES_ID, TAIL), "wrong virtual Cues")
    require(element(f.tail, start+f.points_bytes)[2] == TAIL, "wrong Cues padding")
    with SOURCE.open("rb") as src:
        src.seek(f.original_cues)
        orig = src.read()
    _, payload, end = element(orig, 0)
    require(f.tail[start:start+f.points_bytes] == orig[payload:end], "CuePoints changed")
    require(len(f.clusters) == f.point_count == 48, "expected 48 clusters and index points")
    pointed = []
    for tag, _, p, stop in children(f.tail, start, len(f.tail)):
        if tag != VOID:
            for tag2, _, a, b in children(f.tail, p, stop):
                if tag2 == b"\xb7":
                    for kind, _, c, d in children(f.tail, a, b):
                        if kind == b"\xf1":
                            pointed.append(base + int.from_bytes(f.tail[c:d], "big"))
    require(pointed == f.clusters, "CuePoints no longer point at their clusters")


def check(port, f, events, report):
    def request(path, byte_range, status=206, method="GET"):
        con = http.client.HTTPConnection("127.0.0.1", port, timeout=12)
        try:
            headers = {"Range": "bytes="+byte_range} if byte_range else {}
            con.request(method, path, headers=headers)
            r = con.getresponse()
            require(r.status == status, f"bad response {r.status} for {path}")
            require(method == "HEAD" or int(r.getheader("Content-Length")) < 90*1024**2,
                    "refusing oversized read")
            return r.headers, r.read()
        finally:
            con.close()

    example = {}
    for mode in ("clip", "echo"):
        headers, _ = request(f"/{mode}/start.mkv", None, 302)
        require(headers["Location"] == f"http://localhost:{port}/{mode}/media.mkv", "bad 302")
        path = f"/{mode}/media.mkv"
        headers, _ = request(path, None, 200, "HEAD")
        require(int(headers["Content-Length"]) == TOTAL, "wrong virtual size")
        for spec in (f"{CUES_AT}-{OVER}", f"{CUES_AT}-{TOTAL-1}", f"{CUES_AT}-", f"-{TAIL}"):
            h, body = request(path, spec)
            want = OVER if mode == "echo" and spec.endswith(str(OVER)) else TOTAL-1
            require(h["Content-Range"] == f"bytes {CUES_AT}-{want}/{TOTAL}", "bad Content-Range")
            require(int(h["Content-Length"]) == len(body) == TAIL and body == f.tail,
                    "truncated or altered tail")
            if spec.endswith(str(OVER)):
                example[mode] = h["Content-Range"]
        _, body = request(f"/{mode}/direct.mkv", f"{CUES_AT}-{TOTAL-1}")
        require(body == f.tail, "direct route altered Cues")
        for invalid in (f"{TOTAL}-", "9-1", "0-1,4-5"):
            h, _ = request(path, invalid, 416)
            require(h["Content-Range"] == f"bytes */{TOTAL}", "bad 416")
        for edge in [f.preserved] + [a for a, _, _ in f.voids] + [CUES_AT]:
            _, body = request(path, f"{edge-16}-{edge+15}")
            require(body == b"".join(f.blocks(edge-16, edge+16)), "wrong cross-boundary bytes")
    report["overshoot"] = example
    report["tail_sha256"] = hashlib.sha256(f.tail).hexdigest()
    _, body = request("/echo/direct.mkv", f"{f.preserved}-{f.original_cues-1}")
    network = hashlib.sha256(body).hexdigest()
    del body
    with SOURCE.open("rb") as src:
        src.seek(f.preserved)
        expected = hashlib.sha256(src.read(f.original_cues-f.preserved)).hexdigest()
    require(network == expected, "media payload changed")
    report["media_sha256"] = network
    target = f"http://127.0.0.1:{port}/echo/start.mkv"
    info = probe(target)
    require(info["streams"] == report["source"]["streams"] and
            int(info["format"]["size"]) == TOTAL, "stream metadata changed")
    report["served"] = info["format"]
    first = frames(SOURCE)
    require(frames(target) == first, "HTTP initial frames differ")
    report["initial_frames_sha256"] = first
    frame = frames(SOURCE, AT)
    before = len(events)
    require(frames(target, AT) == frame, "HTTP seek frame differs")
    after = events[before:]
    require(any(e.get("start") == CUES_AT and e["sent"] == TAIL for e in after),
            "FFmpeg did not request the real Cues index")
    require(any(e.get("start") == f.clusters[17] for e in after), "wrong seek cluster")
    report["seek_seconds"] = AT
    report["seek_frame_sha256"] = frame[0]
    report["seek_requests"] = [{"status": e["status"], "start": e.get("start"),
                                "route": e["route"]} for e in after]


def main():
    f = Fixture()
    layout(f)
    report = dict(source=probe(SOURCE), points=f.point_count, virtual_bytes=TOTAL,
                  preserved_start=f.preserved, preserved_end=f.original_cues-1,
                  cues_offset=CUES_AT, cues_bytes=TAIL)
    events = []
    with make_server(0, f, events.append) as server:
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        port = server.server_port
        try:
            check(port, f, events, report)
        except Exception:
            print("last events", events[-10:])
            raise
        finally:
            server.shutdown()
            thread.join()
    with socket.socket() as sock:
        sock.settimeout(1)
        require(sock.connect_ex(("127.0.0.1", port)) != 0, "listener still open")
    report.update(ok=True, server_closed=True)
    print(json.dumps(report, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
