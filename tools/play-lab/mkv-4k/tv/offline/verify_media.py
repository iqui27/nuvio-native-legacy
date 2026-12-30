"""Validate synthetic assets and the AVC packet identity before packaging."""
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parent
ASSETS = ROOT / "apk/app/src/main/assets"
FILES = ("avc.mkv", "hevc.mkv", "avc.mp4", "avc_nob.mkv")
# First access units captured by the previous JVM Media3 extractor trial.
OLD_AVC = "ee309d2032a5bdad44a891f93cc2ec079bfea87144cf37b09a74f2587867eab1"
OLD_AAC = "05038eb8731c85d4ff5044b8128e8df0ef35d976b4e2dc106e920c3c89c5f4d3"
OLD_FRAMES = ["084a96ebba40bccd3c2c287cc0991ee7a80e243e57647a0e25fe413929b2803b",
              "8520b0e27f7d601590423afc3a178da2f6a9136e014c1c5e9d305155ae9dcc1c"]


def require(ok, why):
    if not ok:
        raise ValueError(why)


def ff(*args):
    return subprocess.check_output(["nice", "-n", "12", *args], timeout=150)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def sha_file(path):
    with path.open("rb") as f:
        h = hashlib.sha256()
        for block in iter(lambda: f.read(65536), b""):
            h.update(block)
        return h.hexdigest()


def first_packet(path, track):
    raw = ff("ffmpeg", "-v", "error", "-nostdin", "-i", str(path), "-map", "0:" + track + ":0",
             "-c", "copy", "-frames:" + track, "1", "-f", "data", "pipe:1")
    if track == "a":
        return sha(raw)
    # MatroskaExtractor replaces each length prefix with an Annex B start code.
    converted = bytearray()
    pos = 0
    while pos < len(raw):
        size = int.from_bytes(raw[pos:pos + 4], "big")
        require(size > 0 and pos + size + 4 <= len(raw), "bad length-prefixed AVC unit")
        converted.extend(bytes.fromhex("00000001"))
        converted.extend(raw[pos + 4:pos + 4 + size])
        pos += 4 + size
    return sha(converted)


def decoded(path):
    output = ff("ffmpeg", "-v", "error", "-nostdin", "-threads", "2", "-i", str(path),
                "-map", "0:v:0", "-frames:v", "2", "-c:v", "rawvideo", "-threads:v", "1",
                "-pix_fmt", "yuv420p", "-f", "framehash", "-hash", "sha256", "-")
    rows = [line.split(",")[-1].strip() for line in output.decode().splitlines()
            if not line.startswith("#")]
    require(len(rows) == len(set(rows)) == 2, "missing frame or static output")
    return rows


def check_faststart(path):
    positions = {}
    with path.open("rb") as f:
        size = path.stat().st_size
        while f.tell() < size:
            start = f.tell()
            length = int.from_bytes(f.read(4), "big")
            atom = f.read(4)
            if length == 1:
                length = int.from_bytes(f.read(8), "big")
            require(8 <= length <= size - start, "invalid MP4 atom")
            positions[atom] = start
            f.seek(start + length)
    require(positions[b"moov"] < positions[b"mdat"], "moov must precede mdat")
    return {"moov": positions[b"moov"], "mdat": positions[b"mdat"]}


def probe(path):
    fields = (
        "stream=index,codec_name,profile,level,width,height,has_b_frames,r_frame_rate,avg_frame_rate,"
        "pix_fmt,color_space,color_range,color_transfer,color_primaries,channels,sample_rate:"
        "packet=stream_index,data_hash,size,pts_time:format=size,duration"
    )
    data = json.loads(ff("ffprobe", "-v", "error", "-show_packets", "-show_data_hash", "sha256",
                         "-show_entries", fields, "-of", "json", str(path)))
    v, a = data["streams"]
    expected = "hevc" if path.name == "hevc.mkv" else "h264"
    require(v["codec_name"] == expected and v["width"] == 3840 and v["height"] == 2160,
            "wrong video format")
    require(v["r_frame_rate"] == "24/1" and v["pix_fmt"] == "yuv420p", "wrong frame rate or depth")
    require(v["color_space"] == "bt709" and v["color_range"] == "tv" and
            v.get("color_transfer", "unknown") in ("unknown", "bt709"), "unexpected color space")
    require((v["has_b_frames"] == 0) == (path.name == "avc_nob.mkv"), "unexpected reordering")
    require(a["codec_name"] == "aac" and a["profile"] == "LC" and
            a["channels"] == 2 and a["sample_rate"] == "48000", "wrong audio")
    # Keep timestamps out of the bitstream identity comparison.
    packets = data.pop("packets")
    ids, pts = [], []
    for index in (0, 1):
        chosen = [p for p in packets if p["stream_index"] == index]
        hashes = [p["data_hash"].split(":")[1] for p in chosen]
        times = [float(p["pts_time"]) for p in chosen]
        ids.append(hashes)
        pts.append(times)
        data["streams"][index].update(
            packets=len(chosen),
            sha256_sequence=sha(b"".join(bytes.fromhex(value) for value in hashes)),
            packet_bytes=sum(int(p["size"]) for p in chosen)
        )
    require(len(ids[0]) == 1152 and len(ids[1]) == 2251, "wrong packet count")
    require(abs(max(pts[0]) - 1151 / 24) < 0.002, "wrong video duration")
    data["decoded_frames"] = decoded(path)
    data["sha256_file"] = sha_file(path)
    if path.suffix == ".mp4":
        data["boxes"] = check_faststart(path)
    return data, ids, pts


def main():
    require(set(f.name for f in ASSETS.iterdir()) == set(FILES), "unexpected asset")
    report = {}
    for name in FILES:
        path = ASSETS / name
        require(path.is_file() and not path.is_symlink(), "invalid asset")
        details, packets, pts = probe(path)
        if name == "avc.mkv":
            reference = packets
            timeline = pts
        require(packets[1] == reference[1], "changed audio packet")
        if name in ("avc.mkv", "avc.mp4"):
            require(packets[0] == reference[0], "changed AVC packet")
            details["first_avc_annex_b"] = first_packet(path, "v")
            details["first_aac"] = first_packet(path, "a")
            details["video_pts_max_delta_ms"] = round(
                1000 * max(abs(p - q) for p, q in zip(timeline[0], pts[0])), 5
            )
            require(details["video_pts_max_delta_ms"] <= 1.0, "changed presentation timestamps")
            if name == "avc.mkv":
                details["matches_previous_trial"] = (
                    details["first_avc_annex_b"] == OLD_AVC and details["first_aac"] == OLD_AAC and
                    details["decoded_frames"] == OLD_FRAMES
                )
            else:
                require(details["decoded_frames"] == report["avc.mkv"]["decoded_frames"],
                        "remux changed decoded frames")
        report[name] = details
    print(json.dumps(report, sort_keys=True, indent=2))


if __name__ == "__main__":
    main()
