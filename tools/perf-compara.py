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
SCREEN_TAG = r"[a-z0-9-]+"
PATTERN = re.compile(rf"\[perf-tv\] screen=({SCREEN_TAG}) frames=(\d+) "
                     r"p50_ms=(\d+\.\d+) p95_ms=(\d+\.\d+) max_ms=(\d+\.\d+) "
                     r"over33=(\d+) uploads_pf=(\d+\.\d+) text_pf=(\d+\.\d+) "
                     r"blur_pf=(\d+\.\d+) glass_pf=(\d+\.\d+)", re.ASCII)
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
SERIES_PATTERN = re.compile(rf"\[perf-tv-ms\] screen=({SCREEN_TAG}) ms=({NUMBER}(?:,{NUMBER})*)")
FRAME_FIELDS = ("screen", "ms")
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


def read_csv(path):
    with Path(path).open(newline="", encoding="utf-8") as src:
        reader = csv.DictReader(src)
        if tuple(reader.fieldnames or ()) != FIELDS:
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
    for group in groups.values():
        for field in FIELDS[2:]:
            if field not in ("max_ms", "over33"):
                group[field] /= group["frames"]
    return groups


def summary(groups):
    lines = ["screen                       frames p50~ms p95~ms max_ms >33 uploads/f text/f blur/f glass/f"]
    for screen, g in sorted(groups.items()):
        lines.append(f"{screen:28} {g['frames']:6.0f} {g['p50_ms']:7.2f} {g['p95_ms']:7.2f} "
                     f"{g['max_ms']:7.2f} {g['over33']:4.0f} {g['uploads_pf']:9.3f} "
                     f"{g['text_pf']:6.3f} {g['blur_pf']:6.3f} {g['glass_pf']:7.3f}")
    lines.append("~ frame-weighted window percentile estimate; max and counts exact.")
    missing = sorted(set(EXPECTED) - groups.keys())
    if missing:
        lines.append("MISSING: " + ", ".join(missing))
    return "\n".join(lines) + "\n"


def capture(source, directory):
    dest = Path(directory)
    dest.mkdir(parents=True, exist_ok=True)
    rows = []
    frames = []
    with Path(source).open(encoding="utf-8", errors="replace") as src:
        for line in src:
            match = PATTERN.fullmatch(line.strip())
            if match:
                rows.append(dict(zip(FIELDS, match.groups())))
            series = SERIES_PATTERN.fullmatch(line.strip())
            if series:
                screen, samples = series.groups()
                frames.extend((screen, sample) for sample in samples.split(","))
    if frames:
        with (dest / "frames.csv").open("w", newline="", encoding="utf-8") as out:
            writer = csv.writer(out)
            writer.writerow(FRAME_FIELDS)
            writer.writerows(frames)
    with (dest / "perf.csv").open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=FIELDS)
        writer.writeheader()
        writer.writerows(rows)
    rows = read_csv(dest / "perf.csv")
    report = summary(aggregate(rows))
    (dest / "summary.txt").write_text(report, encoding="utf-8")
    print(report, end="")
    return 0 if rows or frames else 1


def compare(a, b):
    left, right = aggregate(read_csv(a)), aggregate(read_csv(b))
    print("Delta B - A; p50~/p95~ are frame-weighted window estimates.")
    print("screen                       frames p50~ms p95~ms max_ms >33 uploads/f text/f blur/f glass/f")
    for screen in sorted(left.keys() | right.keys()):
        if screen not in left or screen not in right:
            print(f"{screen:28} MISSING in {'A' if screen not in left else 'B'}")
            continue
        delta = {field: right[screen][field] - left[screen][field] for field in FIELDS[1:]}
        print(f"{screen:28} {delta['frames']:+6.0f} {delta['p50_ms']:+7.2f} {delta['p95_ms']:+7.2f} "
              f"{delta['max_ms']:+7.2f} {delta['over33']:+4.0f} {delta['uploads_pf']:+9.3f} "
              f"{delta['text_pf']:+6.3f} {delta['blur_pf']:+6.3f} {delta['glass_pf']:+7.3f}")
    return 0 if left and right else 1


def read_budget_csv(path):
    series_ms = {}
    with path.open(newline="", encoding="utf-8") as src:
        reader = csv.reader(src)
        if tuple(next(reader, ())) != FRAME_FIELDS:
            return read_csv(path), {}
        for screen, sample in reader:
            if not re.fullmatch(SCREEN_TAG, screen) or not re.fullmatch(NUMBER, sample):
                raise ValueError("invalid frame")
            series_ms.setdefault(screen, []).append(metric(sample))
    return [], series_ms


def read_budget_log(path):
    rows, series_ms, qd_ms, fill_max, trace_complete = [], {}, {}, {}, {}
    pending_qd = []
    pending_fill = Decimal(0)
    with path.open(encoding="utf-8", errors="replace") as src:
        for raw in src:
            line = raw.strip()
            series = SERIES_PATTERN.fullmatch(line)
            if series:
                screen, samples = series.groups()
                series_ms.setdefault(screen, []).extend(map(metric, samples.split(",")))
                continue
            window = PATTERN.fullmatch(line)
            if window:
                row = dict(zip(FIELDS, window.groups()))
                try:
                    validate_row(row)
                except ValueError:
                    continue
                rows.append(row)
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
    return rows, series_ms, qd_ms, fill_max, trace_complete, pending_qd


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
        rows, series_ms = read_budget_csv(path)
        qd_ms, fill_max, trace_complete, trailing_qd = {}, {}, {}, []
    else:
        rows, series_ms, qd_ms, fill_max, trace_complete, trailing_qd = read_budget_log(path)
    groups = {}
    for row in rows:
        for field in ("frames", "over33"):
            if not re.fullmatch("[0-9]+", row[field]):
                raise ValueError("invalid count")
        groups.setdefault(row["screen"], []).append(row)
    screens = groups.keys() | series_ms.keys()
    if not screens:
        raise ValueError("missing perf windows and samples")
    print("screen                       frames   p95_ms   p99_ms   max_ms   >50 fill_max veredito")
    passed = True
    for screen in sorted(screens):
        windows = groups.get(screen, [])
        samples = series_ms.get(screen, [])
        frames = sum(int(row["frames"]) for row in windows) or len(samples)
        series_complete = len(samples) == frames
        slow_frames = qd_ms.get(screen, [])
        over33 = sum(int(row["over33"]) for row in windows)
        max_window = max((Decimal(row["max_ms"]) for row in windows), default=Decimal(0))
        max_ms = max(max_window, max(samples, default=0), max(slow_frames, default=0))
        over50_lower = max(sum(dt > 50 for dt in samples), sum(dt > 50 for dt in slow_frames),
                           int(max_ms > 50))
        complete = series_complete or trace_complete.get(screen, False)
        if series_complete:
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
