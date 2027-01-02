#!/usr/bin/env python3
"""Compare per-screen TV windows; capture accepts only the numeric perf schema.

Usage: python3 tools/perf-compara.py a.csv b.csv
       python3 tools/perf-compara.py --capture perf.log output-dir
       python3 tools/perf-compara.py --budget perf.log|frames.csv|perf.csv
CSV retains each window. Summary percentiles are frame-weighted window estimates;
budget uses raw samples or conservative bounds on window statistics.
"""
import argparse
import csv
from decimal import Decimal, InvalidOperation
from pathlib import Path
import re
import sys

FIELDS = ("screen", "frames", "p50_ms", "p95_ms", "max_ms", "over33",
          "uploads_pf", "text_pf", "blur_pf", "glass_pf")
# Frames over 1.5 periods of the real panel rate; absent in older captures.
LATE = "over1p5"
SCREEN_TAG = r"[a-z0-9-]+"
PATTERN = re.compile(rf"\[perf-tv\] screen=({SCREEN_TAG}) frames=(\d+) (?:win=(\d+) )?"
                     r"p50_ms=(\d+\.\d+) p95_ms=(\d+\.\d+) max_ms=(\d+\.\d+) "
                     r"over33=(\d+) uploads_pf=(\d+\.\d+) text_pf=(\d+\.\d+) "
                     r"blur_pf=(\d+\.\d+) glass_pf=(\d+\.\d+)(?: over1p5=(\d+))?", re.ASCII)
EXPECTED = ("home", "home-stage", "home-round", "collection-grid",
            "collection-timeline", "collection-cover-flow", "collection-ranking",
            "collection-saga", "collection-decades", "collection-wall",
            "collection-showcase", "detail", "context-menu", "settings",
            "player-overlay", "stats-panel")

# app_tela_nome(), perfTvScreen(), home_perf_tag(), vertudo_perf_tag()
KNOWN_SCREENS = frozenset(EXPECTED) | {
    "login", "escolha-perfil", "explorar", "guia", "busca", "biblioteca",
    "perfil", "ajustes", "diagnostico", "player", "social", "addons", "agenda",
    "livetv-diag", "plugins", "caca", "esportes", "diario", "sense", "fontes",
    "episodios", "faixas", "salvos", "menu", "detalhe", "collection-auto",
    "collection-unknown",
}
NUMBER = r"[0-9]+(?:\.[0-9]+)?"
SERIES_PATTERN = re.compile(rf"\[perf-tv-ms\] screen=({SCREEN_TAG}) (?:win=([0-9]+) n=([0-9]+) )?"
                            rf"ms=({NUMBER}(?:,{NUMBER})*)")
STATS = ("p50_ms", "p95_ms", "max_ms", "over33")
FRAME_FIELDS = ("screen", "ms", "win", "n", "total", *STATS)
MAX_METRIC = Decimal.from_float(sys.float_info.max)
QD_PATTERN = re.compile(rf"\[qd\] ({NUMBER})ms (?:.*? )?fill=({NUMBER})(?= |$)")
QUADRO_DES_PATTERN = re.compile(
    rf"\[quadro-des\] (?:.*? )?fill=({NUMBER})x (?:.*? )?tela=({SCREEN_TAG})(?= |$)"
)
QUADRO_DES_SCREEN_ALIASES = {"ajustes": "settings", "detalhe": "detail"}


def metric(text):
    value = Decimal(text or "NaN")
    if not value.is_finite() or not 0 <= value <= MAX_METRIC:
        raise ValueError("invalid numeric metric")
    return value


def validate_row(row):
    if not re.fullmatch(SCREEN_TAG, row["screen"] or ""):
        raise ValueError("invalid screen tag")
    for field in FIELDS[1:]:
        metric(row[field])
    if Decimal(row["frames"]) <= 0 or Decimal(row["over33"]) > Decimal(row["frames"]):
        raise ValueError("invalid frame counts")
    if row.get(LATE) and metric(row[LATE]) > Decimal(row["frames"]):
        raise ValueError("invalid frame counts")


def read_csv(path):
    with Path(path).open(newline="", encoding="utf-8") as src:
        reader = csv.DictReader(src)
        if tuple(reader.fieldnames or ()) not in (FIELDS, FIELDS + (LATE,)):
            raise ValueError("invalid perf CSV schema")
        rows = list(reader)
    for row in rows:
        validate_row(row)
    return rows


def aggregate(rows):
    groups = {}
    for row in rows:
        n = float(row["frames"])
        group = groups.setdefault(row["screen"], dict.fromkeys(FIELDS[1:], 0.0))
        for field in FIELDS[1:]:
            value = float(row[field])
            if field == "max_ms":
                group[field] = max(group[field], value)
            else:
                group[field] += value if field in ("frames", "over33") else value * n
        # One window without the count leaves the screen total unknown.
        late, seen = row.get(LATE), group.get(LATE, 0)
        group[LATE] = None if seen is None or late in (None, "") else seen + int(late)
    for group in groups.values():
        for field in FIELDS[2:]:
            if field not in ("max_ms", "over33"):
                group[field] /= group["frames"]
    return groups


def late_text(value, sign=""):
    return f"{'-' if value is None else format(value, sign + 'd'):>6}"


def summary(groups):
    lines = ["screen                       frames p50~ms p95~ms max_ms >33 uploads/f text/f blur/f glass/f >1.5T"]
    for screen, g in sorted(groups.items()):
        lines.append(f"{screen:28} {g['frames']:6.0f} {g['p50_ms']:7.2f} {g['p95_ms']:7.2f} "
                     f"{g['max_ms']:7.2f} {g['over33']:4.0f} {g['uploads_pf']:9.3f} "
                     f"{g['text_pf']:6.3f} {g['blur_pf']:6.3f} {g['glass_pf']:7.3f} {late_text(g[LATE])}")
    lines.append("~ frame-weighted window percentile estimate; max and counts exact.")
    missing = sorted(set(EXPECTED) - groups.keys())
    if missing:
        lines.append("MISSING: " + ", ".join(missing))
    return "\n".join(lines) + "\n"


class Series:
    """Each summary closes the preceding chunks, including pre-ID captures."""

    def __init__(self):
        self.samples = {}
        self.pending = []
        self.windows = []
        self.errors = set()
        self.previous = None
        self.tagged = None

    def add(self, screen, win, count, values):
        samples = list(map(metric, values))
        self.samples.setdefault(screen, []).extend(samples)
        self.pending.append((screen, win, count, samples))

    def close(self, row, win):
        screen = row["screen"]
        count = row["frames"]
        if self.tagged is not None and self.tagged != (win is not None):
            self.errors.add(screen)
        self.tagged = win is not None
        if win is not None:
            if int(win) < 1 or (self.previous is not None and int(win) != self.previous + 1):
                self.errors.add(screen)
            self.previous = int(win)
        values = []
        for tag, key, size, chunk in self.pending:
            if tag != screen or key != win or (size is not None and size != count):
                self.errors.update((tag, screen))
            values.extend(chunk)
        self.pending.clear()
        self.windows.append((win or str(len(self.windows) + 1), row, values))
        ordered = sorted(values)
        if len(values) != int(count) or not values:
            self.errors.add(screen)
            return
        stats = (ordered[(len(values) - 1) // 2], ordered[-1 - len(values) // 20], ordered[-1])
        if (any(abs(value - metric(row[field])) > Decimal("0.005")
                for field, value in zip(STATS, stats))
                or sum(value > 33 for value in values) != int(row["over33"])):
            self.errors.add(screen)

    def finish(self):
        if not self.samples and self.previous is None:
            self.errors.clear()
        self.errors.update(chunk[0] for chunk in self.pending)

    def write(self, out):
        writer = csv.writer(out)
        writer.writerow(FRAME_FIELDS)
        total = sum(map(len, self.samples.values()))
        if self.errors:
            for screen, values in self.samples.items():
                writer.writerows((screen, value, "", "", total, "", "", "", "") for value in values)
            return
        for win, row, values in self.windows:
            stats = [row[field] for field in STATS]
            writer.writerows((row["screen"], value, win, row["frames"], total, *stats)
                             for value in values)


def capture(source, directory):
    dest = Path(directory)
    dest.mkdir(parents=True, exist_ok=True)
    rows, series, *_ = read_budget_log(Path(source))
    if series.samples or series.errors:
        with (dest / "frames.csv").open("w", newline="", encoding="utf-8") as out:
            series.write(out)
    with (dest / "perf.csv").open("w", newline="", encoding="utf-8") as out:
        fields = FIELDS + (LATE,) if any(row.get(LATE) for row in rows) else FIELDS
        writer = csv.DictWriter(out, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    rows = read_csv(dest / "perf.csv")
    report = summary(aggregate(rows))
    (dest / "summary.txt").write_text(report, encoding="utf-8")
    print(report, end="")
    return 0 if rows or series.samples else 1


def compare(a, b):
    left, right = aggregate(read_csv(a)), aggregate(read_csv(b))
    print("Delta B - A; p50~/p95~ are frame-weighted window estimates.")
    print("screen                       frames p50~ms p95~ms max_ms >33 uploads/f text/f blur/f glass/f >1.5T")
    for screen in sorted(left.keys() | right.keys()):
        if screen not in left or screen not in right:
            print(f"{screen:28} MISSING in {'A' if screen not in left else 'B'}")
            continue
        delta = {field: right[screen][field] - left[screen][field] for field in FIELDS[1:]}
        late = (left[screen][LATE], right[screen][LATE])
        late = None if None in late else late[1] - late[0]
        print(f"{screen:28} {delta['frames']:+6.0f} {delta['p50_ms']:+7.2f} {delta['p95_ms']:+7.2f} "
              f"{delta['max_ms']:+7.2f} {delta['over33']:+4.0f} {delta['uploads_pf']:+9.3f} "
              f"{delta['text_pf']:+6.3f} {delta['blur_pf']:+6.3f} {delta['glass_pf']:+7.3f} {late_text(late, '+')}")
    return 0 if left and right else 1


def read_budget_csv(path):
    series = Series()
    with path.open(newline="", encoding="utf-8") as src:
        reader = csv.reader(src)
        header = tuple(next(reader, ()))
        if header in (FIELDS, FIELDS + (LATE,)):
            return read_csv(path), series
        if header[:2] != FRAME_FIELDS[:2]:
            if path.name == "frames.csv":
                series.errors.add("(csv)")
                return [], series
            raise ValueError("invalid CSV schema")
        previous = None
        total = None
        for fields in reader:
            if len(fields) < 2 or (header == FRAME_FIELDS and not fields[1]):
                series.errors.add("(csv)")
                continue
            screen, sample, *metadata = fields
            if not re.fullmatch(SCREEN_TAG, screen) or not re.fullmatch(NUMBER, sample):
                if header == FRAME_FIELDS:
                    series.errors.add("(csv)")
                    continue
                raise ValueError("invalid frame")
            if header == FRAME_FIELDS[:2] and metadata:
                raise ValueError("invalid frame")
            if (header != FRAME_FIELDS or len(fields) != len(FRAME_FIELDS)
                    or not all(re.fullmatch("[0-9]+", item) for item in metadata[:3] + metadata[-1:])
                    or not all(re.fullmatch(NUMBER, item) for item in metadata[3:6])):
                series.errors.add(screen)
                series.samples.setdefault(screen, []).append(metric(sample))
                continue
            win, count, expected, *stats = metadata
            if total is None:
                total = int(expected)
            if total != int(expected):
                series.errors.add(screen)
            if previous != (screen, metadata):
                if previous is not None:
                    series.close(row, previous[1][0])
                row = dict(zip(STATS, stats), screen=screen, frames=count)
                previous = (screen, metadata)
            series.add(screen, win, count, [sample])
        if previous is not None:
            series.close(row, previous[1][0])
        if not series.samples or total != sum(map(len, series.samples.values())):
            series.errors.update(series.samples or ["(csv)"])
    return [], series


def read_budget_log(path):
    rows, series, qd_ms, fill_max, trace_complete = [], Series(), {}, {}, {}
    pending_qd = []
    pending_fill = Decimal(0)
    malformed = False
    with path.open(encoding="utf-8", errors="replace") as src:
        for raw in src:
            line = raw.strip()
            chunk = SERIES_PATTERN.fullmatch(line)
            if chunk:
                screen, win, count, samples = chunk.groups()
                series.add(screen, win, count, samples.split(","))
                continue
            window = PATTERN.fullmatch(line)
            if window:
                screen, frames, win, *stats = window.groups()
                row = dict(zip(FIELDS, (screen, frames, *stats)))
                if stats[-1] is not None:
                    row[LATE] = stats[-1]
                try:
                    validate_row(row)
                except ValueError:
                    malformed |= win is not None or bool(series.samples)
                    continue
                rows.append(row)
                series.close(row, win)
                screen = row["screen"]
                row_max = Decimal(row["max_ms"])
                row_over33 = int(row["over33"])
                window_complete = (
                    max(pending_qd, default=0) >= row_max
                    and sum(dt > 33 for dt in pending_qd) <= row_over33 <= sum(dt >= 33 for dt in pending_qd)
                    and len(pending_qd) <= int(row["frames"])
                )
                trace_complete[screen] = trace_complete.get(screen, True) and window_complete
                if pending_qd:
                    qd_ms.setdefault(screen, []).extend(pending_qd)
                    fill_max[screen] = max(fill_max.get(screen, 0), pending_fill)
                    pending_qd.clear()
                    pending_fill = Decimal(0)
                continue
            if line.startswith(("[perf-tv-ms]", "[perf-tv]")):
                malformed = True
            qd = QD_PATTERN.match(line)
            if qd:
                dt, fill = map(metric, qd.groups())
                pending_qd.append(dt)
                pending_fill = max(pending_fill, fill)
                continue
            draw = QUADRO_DES_PATTERN.match(line)
            if draw:
                fill, screen = draw.groups()
                alias = QUADRO_DES_SCREEN_ALIASES.get(screen, screen)
                for tag in {screen, alias}:
                    fill_max[tag] = max(fill_max.get(tag, 0), metric(fill))
    series.finish()
    if malformed and (rows or series.samples):
        series.errors.update(series.samples or [row["screen"] for row in rows])
    return rows, series, qd_ms, fill_max, trace_complete, pending_qd


def budget_p95(windows, frames, limit):
    if len(windows) == 1:
        value = Decimal(windows[0]["p95_ms"])
        return f"{value:.2f}", "p95" if value > limit else None
    min_over = max_over = 0
    for row in windows:
        count = int(row["frames"])
        lower, upper = 0, count
        for field, rank in (("p50_ms", (count + 1) // 2), ("p95_ms", count - count // 20),
                            ("max_ms", count)):
            if Decimal(row[field]) > limit:
                lower = max(lower, count - rank + 1)
            else:
                upper = min(upper, count - rank)
        if limit <= 33:
            lower = max(lower, int(row["over33"]))
        if limit >= 33:
            upper = min(upper, int(row["over33"]))
        min_over += lower
        max_over += upper
    allowed = frames // 20
    if min_over > allowed:
        return f">{limit}", "p95"
    if max_over > allowed:
        return f">{limit}?", f"p95>{limit}?"
    return f"<={limit}", None


def bound(value):
    text = format(value, "f")
    if "." in text:
        text = text.rstrip("0").rstrip(".")
    return text if "." in text else text + ".0"


def budget_p99(frames, max_ms, over33, qd_ms, p99_max, trace_complete):
    # Descending index for the nearest-rank percentile: N - ceil(0.99 * N).
    rank = frames // 100
    if rank == 0:
        return f"{max_ms:.3f}", "p99" if max_ms > p99_max else None
    slow_frames = sorted(qd_ms, reverse=True)
    if trace_complete and p99_max >= 33:
        if rank < len(slow_frames):
            p99 = slow_frames[rank]
            return f"{p99:.3f}", "p99" if p99 > p99_max else None
        return f"<={bound(min(25, max_ms))}", None
    if max_ms <= p99_max:
        return f"<={bound(max_ms)}", None
    if rank < len(slow_frames) and slow_frames[rank] > p99_max:
        return f">={slow_frames[rank]:.3f}", f"p99>{bound(p99_max)}"
    if p99_max >= 33 and over33 <= rank:
        return "<=33.0", None
    return f">{bound(min(33, p99_max))}?", f"p99>{bound(p99_max)}?"


def budget(source, required, p95_max, p99_max, over50_max):
    path = Path(source)
    if path.suffix.lower() == ".csv":
        rows, series = read_budget_csv(path)
        qd_ms, fill_max, trace_complete, trailing_qd = {}, {}, {}, []
    else:
        rows, series, qd_ms, fill_max, trace_complete, trailing_qd = read_budget_log(path)
    groups = {}
    for row in rows:
        for field in ("frames", "over33"):
            if not re.fullmatch("[0-9]+", row[field]):
                raise ValueError("invalid count")
        groups.setdefault(row["screen"], []).append(row)
    screens = groups.keys() | series.samples.keys() | series.errors
    if not screens:
        raise ValueError("missing perf windows and samples")
    print("screen                       frames   p95_ms   p99_ms   max_ms   >50 fill_max veredito")
    passed = True
    for screen in sorted(screens):
        windows = groups.get(screen, [])
        samples = series.samples.get(screen, [])
        frames = len(samples) or sum(int(row["frames"]) for row in windows)
        if not frames:
            print(f"{screen:28}      0        -        -        -     -        - FALHA (série incoerente)")
            passed = False
            continue
        slow_frames = qd_ms.get(screen, [])
        over33 = sum(int(row["over33"]) for row in windows)
        max_window = max((Decimal(row["max_ms"]) for row in windows), default=Decimal(0))
        max_ms = max(max(samples, default=max_window), max(slow_frames, default=0))
        over50_lower = max(sum(dt > 50 for dt in samples), sum(dt > 50 for dt in slow_frames),
                           int(max_ms > 50))
        complete = bool(samples) or trace_complete.get(screen, False)
        if samples:
            ordered = sorted(samples)
            p95_ms = ordered[frames - frames // 20 - 1]
            p99_ms = ordered[frames - frames // 100 - 1]
            p95, p99 = f"{p95_ms:.3f}", f"{p99_ms:.3f}"
            p95_failure = "p95" if p95_ms > p95_max else None
            p99_failure = "p99" if p99_ms > p99_max else None
        else:
            p95, p95_failure = budget_p95(windows, frames, p95_max)
            p99, p99_failure = budget_p99(frames, max_ms, over33, slow_frames, p99_max, complete)
        reasons = [reason for reason in (p95_failure, p99_failure) if reason]
        if screen in series.errors:
            reasons.append("série incoerente")
        if over50_lower > over50_max:
            reasons.append(">50")
        elif not complete and max_ms > 50 and over33 > over50_max:
            reasons.append(">50?")
        verdict = f"FALHA ({', '.join(reasons)})" if reasons else "PASSA"
        fill = f"{fill_max[screen]:.2f}" if screen in fill_max else "-"
        over50_display = f">={over50_lower}" if over50_lower and not complete else str(over50_lower)
        precision = 3 if samples or max_ms != max_window else 2
        print(f"{screen:28} {frames:6} {p95:>8} {p99:>8} "
              f"{max_ms:8.{precision}f} {over50_display:>5} {fill:>8} {verdict}")
        passed = passed and not reasons
    trailing_over50 = sum(dt > 50 for dt in trailing_qd)
    if trailing_over50 > over50_max:
        print(f"{'(trailing-qd)':28} {len(trailing_qd):6} {'-':>8} {'-':>8} "
              f"{max(trailing_qd):8.3f} {trailing_over50:5} {'-':>8} FALHA (>50)")
        passed = False
    missing = sorted(required - screens)
    if missing:
        print("MISSING: " + ", ".join(missing))
        passed = False
    print(f"BARREIRA 2: {'PASSA' if passed else 'FALHA'}")
    return 0 if passed else 1


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, epilog="Known screens: " + ", ".join(sorted(KNOWN_SCREENS))
    )
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--capture", action="store_true")
    mode.add_argument("--budget", metavar="SOURCE", help="check Barreira 2 for this log or CSV")
    parser.add_argument("--require-screens", metavar="SCREEN[,SCREEN...]",
                        help="require these screens in the budget report")
    parser.add_argument("--p95-max", default="16.7", help="p95 limit in ms (default: 16.7)")
    parser.add_argument("--p99-max", default="33.3", help="p99 limit in ms (default: 33.3)")
    parser.add_argument("--over50-max", type=int, default=0, help="frames over 50 ms allowed (default: 0)")
    parser.add_argument("a", nargs="?")
    parser.add_argument("b", nargs="?")
    args = parser.parse_args()
    try:
        if args.budget is not None:
            if args.a is not None or args.b is not None:
                parser.error("--budget takes one input file")
            required = set(args.require_screens.split(",")) if args.require_screens is not None else set()
            if any(not re.fullmatch(SCREEN_TAG, screen) for screen in required):
                parser.error("invalid required screen tag")
            p95_max, p99_max = Decimal(args.p95_max), Decimal(args.p99_max)
            if (not all(limit.is_finite() and limit >= 0 for limit in (p95_max, p99_max))
                    or args.over50_max < 0):
                parser.error("budget limits must be finite and nonnegative")
            return budget(args.budget, required, p95_max, p99_max, args.over50_max)
        if args.a is None or args.b is None:
            parser.error("capture and comparison require two arguments")
        return capture(args.a, args.b) if args.capture else compare(args.a, args.b)
    except (OSError, ValueError, InvalidOperation, KeyError, csv.Error):
        print("perf: invalid or unreadable input", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
