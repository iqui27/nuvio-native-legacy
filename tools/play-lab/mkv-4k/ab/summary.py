"""Confere os controles e produz uma tabela de dados sem horários ou identificadores."""
import csv
import hashlib
import json
import re
from pathlib import Path
from fixture import CUES_AT, TOTAL, TAIL, Fixture

results = Path("results")
sample = Fixture()
summary = []
head = b"".join(sample.blocks(0, 9 * 1024**2))
head_sha = hashlib.sha256(head).hexdigest()
tail_sha = hashlib.sha256(sample.tail).hexdigest()
av_hashes = set()


def check(ok, detail):
    if not ok:
        raise SystemExit(f"Resultado inválido em {detail}")


def read(test, variant):
    base = results / f"{test}-{variant}"
    with base.with_suffix(".csv").open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    logs = base.with_suffix(".err").read_text()
    check("active=0 " in logs and "free=4" in logs, (base, "HTTP ocupado"))
    if test in ("Reader", "Invalid"):
        check(f"bytes={len(head)} sha256={head_sha} tail={TAIL} sha256={tail_sha}" in logs,
              (base, "OkHttp divergiu da amostra local"))
    if test in ("Reader", "Matroska"):
        events = json.loads(base.with_suffix(".json").read_text())
        tail = [e for e in events if e.get("start") == CUES_AT]
        check(len(tail) >= 30, (base, "requisições de índice ausentes"))
        if variant == "fixed":
            check(all(e["request_end"] == e["response_end"] == TOTAL - 1 and
                      e["status"] == 206 and e["length"] == TAIL for e in tail),
                  (base, "índice fora da faixa"))
        else:
            check(any(e["request_end"] == CUES_AT + 1048575 for e in tail),
                  (base, "controle não reproduziu o erro"))
    return rows


for variant in ("before", "after", "fixed"):
    for test in ("Reader", "Matroska"):
        rows = read(test, variant)
        check(len(rows) == 30, (test, variant, "quantidade"))
        for mode in ("clip", "echo"):
            for route in ("start", "direct", "same"):
                group = [r for r in rows if r["mode"] == mode and r["route"] == route]
                check(len(group) == len({r["iteration"] for r in group}) == 5, (test, variant, mode, route))
                ok = sum(r["result"] == "ok" for r in group)
                expected = mode == "clip" or variant == "fixed" or (variant == "after" and route == "start")
                for r in group:
                    check(r["result"] == ("ok" if expected else "rejected_range"), r)
                    if test != "Matroska":
                        continue
                    check(int(r["first_seek"]) == CUES_AT, r)
                    if not expected:
                        check(not r["first_video_sha"] and not r["first_audio_sha"], r)
                        continue
                    check(0 < int(r["second_seek"]) < sample.original_cues, r)
                    check(int(r["seek_17s"]) == sample.clusters[17], r)
                    hashes = (r["first_video_sha"], r["first_audio_sha"])
                    check(all(re.fullmatch("[0-9a-f]{64}", h) for h in hashes), r)
                    av_hashes.add(hashes)
                summary.append([variant, test, mode, route, ok, len(group)])
    rows = read("Invalid", variant)
    check(len(rows) == 8, (variant, "controles"))
    for reason in ("offset", "short", "cut", "total"):
        group = [r for r in rows if r["route"] == reason]
        check(len(group) == len({r["iteration"] for r in group}) == 2, (variant, reason))
        rejected = sum(r["result"] == "rejected" for r in group)
        expected = variant == "fixed" or reason != "total"
        check(rejected == (2 if expected else 0), (variant, reason))
        summary.append([variant, "Invalid", "reject", reason, rejected, len(group)])

check(len(av_hashes) == 1, "divergência entre os bytes comprimidos")
with (results / "summary.csv").open("w", encoding="utf-8", newline="") as out:
    writer = csv.writer(out, lineterminator="\n")
    writer.writerow(["versao", "ensaio", "modo", "rota", "sucesso", "total"])
    writer.writerows(summary)
print("SHA-256 inicial", head_sha)
print("SHA-256 Cues", tail_sha)
print("SHA-256 AVC e AAC", *next(iter(av_hashes)))
for name in ("before", "after", "fixed"):
    for test in ("Reader", "Matroska", "Invalid"):
        group = [r for r in summary if r[0] == name and r[1] == test]
        print(name, test, f"{sum(r[4] for r in group)}/{sum(r[5] for r in group)}")
