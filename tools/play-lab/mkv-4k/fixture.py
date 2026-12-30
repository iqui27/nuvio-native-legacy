"""Virtual Matroska layout built from a small, synthetic FFmpeg source."""
from mmap import ACCESS_READ, mmap
from pathlib import Path

SOURCE = Path(__file__).resolve().with_name("source.mkv")
TOTAL = 5_490_455_272
TAIL = 2_497
CUES_AT = TOTAL - TAIL
CUES_ID = bytes.fromhex("1c53bb6b")
SEGMENT = bytes.fromhex("18538067")
SEEK_HEAD = bytes.fromhex("114d9b74")
SEEK = bytes.fromhex("4dbb")
TARGET_ID = bytes.fromhex("53ab")
POSITION = bytes.fromhex("53ac")
VOID = bytes.fromhex("ec")
CLUSTER = bytes.fromhex("1f43b675")
BUFFER = bytes(64 * 1024)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def size(value, width=None):
    """An EBML size reserves its all-ones value for unknown length."""
    if width is None:
        width = next(i for i in range(1, 9) if value < (1 << (7 * i)) - 1)
    marker = 1 << (7 * width)
    require(0 <= value < marker - 1, "invalid EBML size")
    return (marker | value).to_bytes(width, "big")


def element(data, pos):
    n = 9 - data[pos].bit_length()
    require(1 <= n <= 4, "invalid EBML ID")
    tag = data[pos:pos+n]
    pos += n
    n = 9 - data[pos].bit_length()
    require(1 <= n <= 8, "invalid EBML length")
    length = int.from_bytes(data[pos:pos+n], "big") ^ (1 << (7 * n))
    start = pos + n
    return tag, start, start + length


def children(data, start, end):
    while start < end:
        tag, payload, stop = element(data, start)
        require(stop <= end, "element extends past parent")
        yield tag, start, payload, stop
        start = stop


def encode(tag, payload):
    return tag + size(len(payload)) + payload


def padding(length):
    for n in range(1, 9):
        count = length - 1 - n
        if 0 <= count < (1 << (7 * n)) - 1:
            return VOID + size(count, n) + bytes(count)
    raise ValueError("invalid padding")


class Original:
    """Controle com os mesmos pacotes de vídeo e áudio, sem os blocos Void."""
    echo = False

    def __init__(self, path=SOURCE):
        self.path = Path(path)
        self.total = self.path.stat().st_size
        require(0 < self.total < 90 * 1024**2, "invalid input size")

    def blocks(self, start, stop):
        require(0 <= start <= stop <= self.total, "invalid range")
        with self.path.open('rb') as f:
            f.seek(start)
            while start < stop:
                data = f.read(min(len(BUFFER), stop-start))
                if not data:
                    raise EOFError("short source")
                yield data
                start += len(data)


class Fixture:
    total = TOTAL
    echo = True

    def __init__(self, path=SOURCE):
        self.path = Path(path)
        require(self.path.stat().st_size < 90 * 1024**2, "unexpectedly large input")
        with self.path.open("rb") as f, mmap(f.fileno(), 0, access=ACCESS_READ) as data:
            self.build(data)

    def build(self, data):
        ebml, _, seg = element(data, 0)
        tag, base, limit = element(data, seg)
        require(ebml == bytes.fromhex("1a45dfa3") and tag == SEGMENT and
                limit == len(data), "expected finite, single-segment Matroska")
        top = list(children(data, base, limit))
        seek, gap, *_, cues = top
        require(seek[0] == SEEK_HEAD and gap[0] == VOID and cues[0] == CUES_ID,
                "expected FFmpeg SeekHead, Void and trailing Cues")
        self.clusters = [start for tag, start, _, _ in top if tag == CLUSTER]
        require(self.clusters, "missing clusters")
        self.base = base
        self.original_cues = cues[1]
        self.preserved = gap[3]
        # Grow the Cues SeekPosition into the existing SeekHead padding.
        entries = []
        count = 0
        for tag, start, p, end in children(data, seek[2], seek[3]):
            require(tag == SEEK, "generate with -write_crc32 0")
            entry_id, pos = list(children(data, p, end))
            require(entry_id[0] == TARGET_ID and pos[0] == POSITION, "unexpected Seek entry")
            target = data[entry_id[2]:entry_id[3]]
            old = int.from_bytes(data[pos[2]:pos[3]], "big") + base
            require(data[old:old+len(target)] == target, "bad original seek target")
            if target == CUES_ID:
                count += 1
                position = encode(POSITION, (CUES_AT - base).to_bytes(5, "big"))
                entries.append(encode(SEEK, encode(TARGET_ID, target) + position))
            else:
                entries.append(data[start:end])
        require(count == 1, "missing or duplicated Cues Seek entry")
        new_seek = encode(SEEK_HEAD, b"".join(entries))
        length_at = seg + len(SEGMENT)
        self.prefix = (data[:length_at] + size(TOTAL - base, base - length_at) +
                       new_seek + padding(gap[3] - base - len(new_seek)))
        require(len(self.prefix) == self.preserved, "unexpected header size")
        # Keep every original CuePoint intact, filling only the Cues parent.
        points = data[cues[2]:cues[3]]
        tags = [t for t, *_ in children(points, 0, len(points))]
        require(tags and all(t == b"\xbb" for t in tags), "expected CuePoint elements")
        self.point_count = len(tags)
        self.points_bytes = len(points)
        self.tail = encode(CUES_ID, points + padding(TAIL - 6 - len(points)))
        require(len(self.tail) == TAIL, "bad Cues length")
        # Each Void is smaller than 1 GiB, safe for readers with 32-bit skips.
        self.voids = []
        offset = self.original_cues
        for remaining in range(6, 0, -1):
            length = (CUES_AT - offset) // remaining
            require(6 < length < 1024**3, "Void out of bounds")
            self.voids.append((offset, VOID + size(length - 6, 5), offset + length))
            offset += length
        require(offset == CUES_AT, "bad virtual layout")

    def blocks(self, start, stop):
        """Yield the half-open interval [start, stop) in at most 64 KiB chunks."""
        require(0 <= start <= stop <= TOTAL, "bad interval")
        if start < self.preserved:
            yield self.prefix[start:min(stop, self.preserved)]
        lo, hi = max(start, self.preserved), min(stop, self.original_cues)
        if lo < hi:
            with self.path.open("rb") as f:
                f.seek(lo)
                while lo < hi:
                    block = f.read(min(len(BUFFER), hi-lo))
                    if not block:
                        raise EOFError("short source")
                    yield block
                    lo += len(block)
        for offset, header, end in self.voids:
            lo, hi = max(start, offset), min(stop, end)
            if lo >= hi:
                continue
            before = min(hi, offset + len(header))
            if lo < before:
                yield header[lo-offset:before-offset]
                lo = before
            while lo < hi:
                count = min(hi-lo, len(BUFFER))
                yield BUFFER[:count]
                lo += count
        if stop > CUES_AT:
            yield self.tail[max(0, start-CUES_AT):stop-CUES_AT]
