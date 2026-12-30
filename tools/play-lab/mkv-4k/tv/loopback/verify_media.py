"""Extract exactly one known uncompressed local asset. Never execute the input APK."""
from pathlib import Path
from zipfile import ZIP_STORED, ZipFile
import hashlib
import json
import shutil
import subprocess
import sys

apk = Path(sys.argv[1])
dest = Path("apk/app/src/main/assets/avc.mkv")
dest.parent.mkdir(parents=True, exist_ok=True)
expected = "886b2a794a470c8a9393b6ebb86857d7a7f6765c8d3d0006df6e85271c67352a"
sequences = ["2f48f033a767111f4bc51662c9a80e567aadaaa4ebd70cc70a7f43d966079af0",
             "8632304e92e88f70075c39a843ad6021fbcb14cbd4b0f497b237c6060a330f44"]
if sys.argv[1] == "--recreate":
    # FFmpeg randomizes SegmentUID, TrackUIDs and their TagTrackUID references.
    # Restore only these known header fields from our synthetic offline sample.
    ids = (
        (258, "73a490", "6bc18631987dad02b43331ba8a3a3a53"),
        (306, "73c588", "473a8dd3b85e4854"),
        (462, "73c588", "c2b0fa0d6882c09a"),
        (588, "63c588", "473a8dd3b85e4854"),
        (677, "63c588", "c2b0fa0d6882c09a"),
    )
    with Path("source.mkv").open("rb") as source, dest.open("xb") as output:
        header = bytearray(source.read(2048))
        for offset, tag, value in ids:
            if header[offset - 3:offset] != bytes.fromhex(tag):
                raise SystemExit("Different Matroska header")
            uid = bytes.fromhex(value)
            header[offset:offset + len(uid)] = uid
        output.write(header)
        shutil.copyfileobj(source, output)
else:
    with ZipFile(apk) as archive:
        entry = archive.getinfo("assets/avc.mkv")
        if entry.compress_type != ZIP_STORED or entry.file_size != 68_302_716:
            raise SystemExit("Expected uncompressed AVC test movie")
        with archive.open(entry) as source, dest.open("xb") as output:
            shutil.copyfileobj(source, output)
h = hashlib.sha256()
with dest.open("rb") as source:
    for chunk in iter(lambda: source.read(1024 * 1024), b""):
        h.update(chunk)
if h.hexdigest() != expected:
    raise SystemExit("Different movie from the offline control")
report = json.loads(subprocess.check_output([
    "ffprobe", "-v", "error", "-show_packets", "-show_data_hash", "sha256", "-show_entries",
    "stream=codec_name,width,height,r_frame_rate,color_space:packet=stream_index,data_hash", "-of", "json",
    str(dest)
]))
packets = report.pop("packets")
for index, stream in enumerate(report["streams"]):
    seq = [bytes.fromhex(p["data_hash"].split(":")[1]) for p in packets if p["stream_index"] == index]
    stream["sha256_sequence"] = hashlib.sha256(b"".join(seq)).hexdigest()
    stream["packets"] = len(seq)
    if stream["sha256_sequence"] != sequences[index] or len(seq) != (1152, 2251)[index]:
        raise SystemExit("Different media sequence")
if len(report["streams"]) != 2:
    raise SystemExit("Wrong stream count")
report.update(sha256_file=expected, size=dest.stat().st_size)
print(json.dumps({dest.name: report}, indent=2, sort_keys=True))
