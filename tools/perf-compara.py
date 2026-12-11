#!/usr/bin/env python3
"""Compare per-screen TV windows; capture accepts only the numeric perf schema.

Usage: python3 tools/perf-compara.py a.csv b.csv
       python3 tools/perf-compara.py --capture perf.log output-dir
       python3 tools/perf-compara.py --budget perf.log|perf.csv
CSV retains each window. Summary percentiles are frame-weighted window estimates;
exact full-run percentiles cannot be reconstructed from window percentiles.
"""
import argparse
import csv
import math
from pathlib import Path
import re
import sys

FIELDS = ("screen", "frames", "p50_ms", "p95_ms", "max_ms", "over33",
          "uploads_pf", "text_pf", "blur_pf", "glass_pf")
SCREEN_TAG = r"[a-z0-9-]+"
PATTERN = re.compile(rf"\[perf-tv\] screen=({SCREEN_TAG}) frames=(\d+) "
                     r"p50_ms=(\d+\.\d+) p95_ms=(\d+\.\d+) max_ms=(\d+\.\d+) "
                     r"over33=(\d+) uploads_pf=(\d+\.\d+) text_pf=(\d+\.\d+) "
                     r"blur_pf=(\d+\.\d+) glass_pf=(\d+\.\d+)")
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
QD_PATTERN = re.compile(rf"\[qd\] ({NUMBER})ms (?:.*? )?fill=({NUMBER})(?= |$)")
QUADRO_DES_PATTERN = re.compile(
    rf"\[quadro-des\] (?:.*? )?fill=({NUMBER})x (?:.*? )?tela=({SCREEN_TAG})(?= |$)"
)
QUADRO_DES_SCREEN_ALIASES = {"ajustes": "settings", "detalhe": "detail"}


def validate_row(row):
    if not re.fullmatch(SCREEN_TAG, row["screen"] or ""):
        raise ValueError("invalid screen tag")
    for field in FIELDS[1:]:
        value = float(row[field] or "nan")
        if not math.isfinite(value) or value < 0:
            raise ValueError("invalid numeric metric")
    if float(row["frames"]) <= 0 or float(row["over33"]) > float(row["frames"]):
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
    with Path(source).open(encoding="utf-8", errors="replace") as src:
        for line in src:
            match = PATTERN.fullmatch(line.strip())
            if match:
                rows.append(dict(zip(FIELDS, match.groups())))
    with (dest / "perf.csv").open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=FIELDS)
        writer.writeheader()
        writer.writerows(rows)
    rows = read_csv(dest / "perf.csv")
    report = summary(aggregate(rows))
    (dest / "summary.txt").write_text(report, encoding="utf-8")
    print(report, end="")
    return 0 if rows else 1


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


def read_budget_log(path):
    rows, qd_ms, fill_max, trace_complete = [], {}, {}, {}
    pending_qd = []
    pending_fill = 0.0
    with path.open(encoding="utf-8", errors="replace") as src:
        for raw in src:
            line = raw.strip()
            window = PATTERN.fullmatch(line)
            if window:
                row = dict(zip(FIELDS, window.groups()))
                try:
                    validate_row(row)
                except ValueError:
                    continue
                rows.append(row)
                screen = row["screen"]
                row_max = float(row["max_ms"])
                row_over33 = float(row["over33"])
                window_complete = (
                    (row_over33 == 0 or sum(dt > 33.0 for dt in pending_qd) >= row_over33)
                    and (row_max <= 25.05 or max(pending_qd, default=0.0) >= row_max - 0.15)
                )
                trace_complete[screen] = trace_complete.get(screen, True) and window_complete
                if pending_qd:
                    qd_ms.setdefault(screen, []).extend(pending_qd)
                    fill_max[screen] = max(fill_max.get(screen, 0.0), pending_fill)
                    pending_qd.clear()
                    pending_fill = 0.0
                continue
            qd = QD_PATTERN.match(line)
            if qd:
                dt, fill = map(float, qd.groups())
                if math.isfinite(dt) and math.isfinite(fill):
                    pending_qd.append(dt)
                    pending_fill = max(pending_fill, fill)
                continue
            draw = QUADRO_DES_PATTERN.match(line)
            if draw:
                fill, screen = draw.groups()
                value = float(fill)
                if math.isfinite(value):
                    alias = QUADRO_DES_SCREEN_ALIASES.get(screen, screen)
                    for tag in {screen, alias}:
                        fill_max[tag] = max(fill_max.get(tag, 0.0), value)
    return rows, qd_ms, fill_max, trace_complete


def budget_p99(group, qd_ms, p99_max, trace_complete):
    # Descending index for the nearest-rank percentile: N - ceil(0.99 * N).
    rank = int(group["frames"]) // 100
    slow_frames = sorted(qd_ms, reverse=True)
    if trace_complete:
        if rank < len(slow_frames):
            p99 = slow_frames[rank]
            return f"{p99:.2f}", "p99" if p99 > p99_max else None
        # A complete trace logs every frame over 25 ms.
        upper_bound = min(25.0, group["max_ms"])
        return f"<={upper_bound}", "p99" if upper_bound > p99_max else None
    if group["max_ms"] <= p99_max:
        return f"<={group['max_ms']}", None
    if p99_max >= 33.0 and group["over33"] <= rank:
        return "<=33.0", None
    if rank < len(slow_frames) and slow_frames[rank] > p99_max:
        return f">={slow_frames[rank]:.2f}", f"p99>{p99_max:.1f}"
    return f">{min(33.0, p99_max):.1f}?", f"p99>{p99_max:.1f}?"


def budget(source, required, p95_max, p99_max, over50_max):
    path = Path(source)
    if path.suffix.lower() == ".csv":
        rows, qd_ms, fill_max, trace_complete = read_csv(path), {}, {}, {}
    else:
        rows, qd_ms, fill_max, trace_complete = read_budget_log(path)
    if not rows or any(not float(row[field]).is_integer()
                       for row in rows for field in ("frames", "over33")):
        raise ValueError("missing or invalid perf windows")
    groups = aggregate(rows)
    if not all(math.isfinite(value) for group in groups.values() for value in group.values()):
        raise ValueError("invalid perf aggregates")
    print("screen                       frames p95~ms   p99_ms  max_ms   >50 fill_max veredito")
    passed = True
    for screen, group in sorted(groups.items()):
        slow_frames = qd_ms.get(screen, [])
        complete = trace_complete.get(screen, False)
        p99, p99_failure = budget_p99(group, slow_frames, p99_max, complete)
        p95 = group["p95_ms"]
        max_ms = group["max_ms"]
        over50_lower = max(sum(dt > 50.0 for dt in slow_frames), int(max_ms > 50.0))
        reasons = []
        if p95 > p95_max and not math.isclose(p95, p95_max, rel_tol=1e-12):
            reasons.append("p95")
        if p99_failure:
            reasons.append(p99_failure)
        if over50_lower > over50_max:
            reasons.append(">50")
        elif not complete and max_ms > 50.0 and group["over33"] > over50_max:
            reasons.append(">50?")
        verdict = f"FALHA ({', '.join(reasons)})" if reasons else "PASSA"
        fill = f"{fill_max[screen]:.2f}" if screen in fill_max else "-"
        over50_display = f">={over50_lower}" if over50_lower and not complete else str(over50_lower)
        print(f"{screen:28} {group['frames']:6.0f} {p95:7.2f} {p99:>8} "
              f"{max_ms:7.2f} {over50_display:>5} {fill:>8} {verdict}")
        passed = passed and not reasons
    missing = sorted(required - groups.keys())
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
    parser.add_argument("--p95-max", type=float, default=16.7, help="p95 limit in ms (default: 16.7)")
    parser.add_argument("--p99-max", type=float, default=33.3, help="p99 limit in ms (default: 33.3)")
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
            if (not all(math.isfinite(limit) and limit >= 0 for limit in (args.p95_max, args.p99_max))
                    or args.over50_max < 0):
                parser.error("budget limits must be finite and nonnegative")
            return budget(args.budget, required, args.p95_max, args.p99_max, args.over50_max)
        if args.a is None or args.b is None:
            parser.error("capture and comparison require two arguments")
        return capture(args.a, args.b) if args.capture else compare(args.a, args.b)
    except (OSError, ValueError, KeyError, csv.Error):
        print("perf: invalid or unreadable input", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
