#!/usr/bin/env python3
"""Accept only the lab line and compare every field against the scripted events."""
import sys

FIELDS = "pos_ms pos_age_ms end_ms range_age_ms ahead_ms track_changes cache cache_age_ms sample_span_ms read_pos_bytes contiguous_bytes ready_bytes capacity_bytes".split()
NA = (-1, -1, -1, -1)
OK = (5000000000, 780001, 6291456, 67108864)
GAP = (9876543210, 0, 6291456, 67108864)
MISSING = (-1, -1, -1, -1, "na", 0)
EXPECTED = [
    (2749, 20, 3000, 30, 251, 1, "ok", 40, 3, *OK),
    (3101, 5, 3000, 110, -101, 2, "ok", 20, 0, *GAP),
    (3101, 235, 3000, 340, -101, 2, "ok", 250, 0, *GAP),
    (3101, 236, 3000, 341, -101, 2, "stale", 251, 0, *NA),
    (*MISSING, "pending", -1, -1, *NA),
    (*MISSING, "missing", 0, 0, *NA),
    (*MISSING, "fallback", 0, 0, *NA),
    (*MISSING, "invalid", 0, 0, *NA),
    (2679, 0, 3000, 0, 321, 0, "none", -1, -1, *NA),
    (2679, 5, 3000, 5, 321, 0, "none", -1, -1, *NA),
    (*MISSING, "none", -1, -1, *NA),
    (0, 0, 0, 0, 0, 0, "stale", 260, 260, *NA),
    (*MISSING, "pending", -1, -1, *NA),
    (*MISSING, "ok", 100, 0, *OK),
    (*MISSING, "ok", 8, 8, 6000000001, *OK[1:]),
    (-1, -1, 3125, 20, "na", 0, "none", -1, -1, *NA),
    (105, 25, -1, -1, "na", 0, "none", -1, -1, *NA),
    (100, 0, 3000, 0, 2900, 0, "none", -1, -1, *NA),
    (300, 0, 3000, 200, 2700, 0, "none", -1, -1, *NA),
    (*MISSING, "stale", -1, 0, *NA),
    (*MISSING, "none", -1, -1, *NA),
]


def check(lines):
    index = completed = 0
    for raw in lines:
        line = raw.rstrip("\n")
        if line == "RESERVA_PASS":
            completed += 1
        if not line.startswith("[webos-reserva]"):
            continue
        if completed or index >= len(EXPECTED):
            raise SystemExit("Unexpected or repeated diagnostic event")
        row = EXPECTED[index]
        if len(row) != len(FIELDS):
            raise SystemExit("Invalid expectation")
        expected = "[webos-reserva] " + " ".join(f"{k}={v}" for k, v in zip(FIELDS, row))
        if line != expected:
            # Do not echo untrusted fields, URLs or any other harness output.
            actual = line.split(" ")[1:]
            mismatches = [k for i, (k, v) in enumerate(zip(FIELDS, row))
                          if i >= len(actual) or actual[i] != f"{k}={v}"]
            raise SystemExit(f"Observation {index+1} differs in {mismatches or ['extra fields']}")
        index += 1
    if completed != 1 or index != len(EXPECTED):
        raise SystemExit(f"Incomplete harness, got {index} observations and {completed} completions")
    print(f"PASS webOS reserve: {index} exact records, native owner, late callbacks, stop, DTS, tick wrap")


if __name__ == "__main__":
    check(sys.stdin)
