"""Headless CSV and route contract check; all device commands use a fake adb."""
import csv
import importlib.util
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("perf_compare", ROOT / "tools/perf-compara.py")
perf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(perf)


def run(*args, **kwargs):
    return subprocess.run(args, cwd=ROOT, text=True, capture_output=True, **kwargs)


with tempfile.TemporaryDirectory() as directory:
    tmp = Path(directory)
    row = dict(zip(perf.FIELDS, ("home", 2, 10, 20, 30, 0, 1, 2, 3, 4)))
    other = dict(row, frames=6, p50_ms=20, p95_ms=40, max_ms=60, over33=3, uploads_pf=3)
    grouped = perf.aggregate([row, other])["home"]
    assert grouped["frames"] == 8 and grouped["over33"] == 3
    assert grouped["p95_ms"] == 35 and grouped["max_ms"] == 60
    assert grouped["uploads_pf"] == 2.5
    for name, rows in (("a.csv", [row]), ("b.csv", [other])):
        with (tmp / name).open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=perf.FIELDS)
            writer.writeheader()
            writer.writerows(rows)
    result = run("python3", "tools/perf-compara.py", str(tmp / "a.csv"), str(tmp / "b.csv"))
    assert result.returncode == 0, result.stderr
    assert "+20.00" in result.stdout and "+2.000" in result.stdout
    assert result.stdout.splitlines()[-1].endswith(" -")
    # Optional late count: old and new CSVs mix; a partial total is unknown.
    dated = [dict(row, over1p5=1), dict(other, over1p5=3)]
    assert perf.aggregate(dated)["home"]["over1p5"] == 4
    assert perf.aggregate([dated[0], other])["home"]["over1p5"] is None
    for name, entry in (("c.csv", dated[0]), ("d.csv", dated[1])):
        with (tmp / name).open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=perf.FIELDS + (perf.LATE,))
            writer.writeheader()
            writer.writerow(entry)
    result = run("python3", "tools/perf-compara.py", str(tmp / "c.csv"), str(tmp / "d.csv"))
    assert result.returncode == 0 and result.stdout.splitlines()[-1].endswith(" +2"), result.stdout
    result = run("python3", "tools/perf-compara.py", str(tmp / "a.csv"), str(tmp / "d.csv"))
    assert result.returncode == 0 and result.stdout.splitlines()[-1].endswith(" -"), result.stdout
    (tmp / "bad.csv").write_text("secret_url\nPRIVATE\n")
    bad = run("python3", "tools/perf-compara.py", str(tmp / "bad.csv"), str(tmp / "a.csv"))
    assert bad.returncode == 2 and "PRIVATE" not in bad.stdout + bad.stderr

    bindir = tmp / "bin"
    bindir.mkdir()
    fake = bindir / "adb"
    fake.write_text('''#!/bin/bash
set -eu
[[ $1 == -s && $2 == mock-tv ]]
shift 2
printf '%s\\n' "$*" >> "$MOCK_CALLS"
case "$*" in
  'shell getprop debug.nuvio.perf') echo "${MOCK_ORIGINAL:-0}" ;;
  'logcat -v raw -s nuvio:I NVPerfCapture:I') exec cat "$MOCK_EVENTS" ;;
  'shell log -t NVPerfCapture '*)
    { printf '%s\\n' "$5"
      printf '%s\\n' 'PRIVATE_URL_DO_NOT_KEEP' '[perf-tv-ms] screen=home2 win=8 n=2 ms=10.001,20.000' '[perf-tv] screen=home2 frames=2 win=8 p50_ms=10.00 p95_ms=20.00 max_ms=20.00 over33=0 uploads_pf=1.000 text_pf=2.000 blur_pf=3.000 glass_pf=4.000 over1p5=0'
      printf '%s\\n' '[perf-tv-ms] screen=home2 ms=10,PRIVATE' '[perf-tv-ms] screen=home2 ms=1.0,2.0 PRIVATE' '[perf-tv-ms] screen=home2 ms=-1' '[perf-tv-ms] screen=home2 ms=1,'
    } > "$MOCK_EVENTS"
    ;;
  'shell input keyevent KEYCODE_F1') [[ ${MOCK_FAIL:-0} == 0 ]] ;;
  'shell input keyevent '*|'shell setprop debug.nuvio.perf '*|'shell am start -n '*) ;;
  *) exit 99 ;;
esac
''')
    fake.chmod(0o755)
    sleeper = bindir / "sleep"
    sleeper.write_text("#!/bin/bash\nexit 0\n")
    sleeper.chmod(0o755)
    events = tmp / "events"
    os.mkfifo(events)
    env = dict(os.environ, PATH=f"{bindir}:{os.environ['PATH']}",
               MOCK_CALLS=str(tmp / "calls"), MOCK_EVENTS=str(events))
    out = tmp / "capture"
    result = run("bash", "tools/perf-tv.sh", "mock-tv", str(out), env=env, timeout=40)
    assert result.returncode == 0, result.stdout + result.stderr
    assert [row["screen"] for row in perf.read_csv(out / "perf.csv")] == ["home2"]
    assert len((out / "perf.log").read_text().splitlines()) == 2
    with (out / "frames.csv").open() as stream:
        assert [(entry["screen"], entry["ms"], entry["win"], entry["n"])
                for entry in csv.DictReader(stream)] == [
                    ("home2", "10.001", "8", "2"), ("home2", "20.000", "8", "2")]
    assert "MISSING:" in (out / "summary.txt").read_text()
    assert "PRIVATE" not in (out / "perf.log").read_text() + result.stdout + result.stderr
    calls = (tmp / "calls").read_text().splitlines()
    assert calls.count("shell input keyevent KEYCODE_F2") == 9
    assert calls.count("shell input keyevent KEYCODE_DPAD_RIGHT") == 24 * 6 + 8 * 6
    assert calls.count("shell input keyevent KEYCODE_F12") == 1
    assert "shell setprop debug.nuvio.perf 0" in calls
    assert not any("clear" in call or "uninstall" in call or "http" in call for call in calls)
    before = len(calls)
    again = run("bash", "tools/perf-tv.sh", "mock-tv", str(out), env=env)
    assert again.returncode == 2 and len((tmp / "calls").read_text().splitlines()) == before
    failed = run("bash", "tools/perf-tv.sh", "mock-tv", str(tmp / "interrupted"),
                 env=dict(env, MOCK_FAIL="1", MOCK_ORIGINAL="1"), timeout=40)
    assert failed.returncode != 0
    assert (tmp / "calls").read_text().splitlines()[-1] == "shell setprop debug.nuvio.perf 1"
print("perf-tv CSV/comparison/fake-device route: PASS")


def perf_window(screen, frames=100, p95=16.7, peak=33.0, over33=0, p50=10):
    return (f"[perf-tv] screen={screen} frames={frames} p50_ms={p50:.2f} p95_ms={p95:.2f} "
            f"max_ms={peak:.2f} over33={over33} uploads_pf=0.000 text_pf=0.000 "
            "blur_pf=0.000 glass_pf=0.000")


def series(screen, values):
    return "\n".join(f"[perf-tv-ms] screen={screen} ms=" + ",".join(
        f"{value:.3f}" for value in values[start:start + 32]) for start in range(0, len(values), 32))


def check_budget(path, status, *options):
    result = run("python3", "tools/perf-compara.py", "--budget", str(path), *options)
    assert result.returncode == status, result.stdout + result.stderr
    assert "PRIVATE" not in result.stdout + result.stderr
    if status < 2:
        assert not result.stderr, result.stderr
        assert result.stdout.splitlines()[-1] == f"BARREIRA 2: {('PASSA', 'FALHA')[status]}"
    return {line.split()[0]: line.split()[1:] for line in result.stdout.splitlines()}


def check_inconsistent(path):
    report = check_budget(path, 1)
    assert any("série incoerente" in " ".join(fields) for fields in report.values()), report


with tempfile.TemporaryDirectory() as directory:
    tmp = Path(directory)
    log = tmp / "perf.log"
    screens = ("login", "busca", "biblioteca", "guia", "salvos", "agenda", "diario", "sense", "home2")
    log.write_text("\n".join(perf_window(screen) for screen in screens))
    budget = check_budget(log, 0, "--require-screens", ",".join(screens))
    assert {screen for screen in screens if budget[screen][-1] == "PASSA"} == set(screens)

    capture = run("python3", "tools/perf-compara.py", "--capture", str(log), str(tmp))
    assert capture.returncode == 0, capture.stderr
    assert {row["screen"] for row in perf.read_csv(tmp / "perf.csv")} == set(screens)
    assert "over1p5" not in (tmp / "perf.csv").read_text()
    log.write_text(perf_window("home") + " over1p5=7\n" + perf_window("busca"))
    capture = run("python3", "tools/perf-compara.py", "--capture", str(log), str(tmp / "late"))
    assert capture.returncode == 0, capture.stderr
    assert [row["over1p5"] for row in perf.read_csv(tmp / "late/perf.csv")] == ["7", ""]
    for source in (log, tmp / "late/perf.csv"):
        check_budget(source, 0)
    log.write_text("\n".join(perf_window(screen) for screen in screens))
    csv_budget = check_budget(tmp / "perf.csv", 0)
    assert csv_budget["home2"] == ["100", "16.70", "<=33.0", "33.00", "0", "-", "PASSA"]
    missing = check_budget(log, 1, "--require-screens", "login,player,detail")
    assert missing["MISSING:"] == ["detail,", "player"]
    assert set(screens[:-1]) <= set(perf.KNOWN_SCREENS)
    assert set(perf.EXPECTED) <= set(perf.KNOWN_SCREENS)

    log.write_text("\n".join((
        "https://PRIVATE.example/",
        "[qd] 33.3ms ev=0.0 bomb=0.0(0 tex 0.0MB) upd=0.0 clr=0.0 des=0.0 aux=0.0 swap=0.0"
        ' [prep=0.0 glclear=0.0] txt=0.0ms/0 rects=0 fill=3.25 assados=0 gpu~=0.0 "PRIVATE"',
        series("home", [13] * 99 + [33.3]),
        perf_window("home", p50=13, p95=13, peak=33.3, over33=1),
        series("home", [13] * 100),
        perf_window("home", p50=13, p95=13, peak=13),
        "[qd] 30.1ms fill=2.50",
        series("busca", [10] * 47 + [16.7, 16.7, 30.1]),
        perf_window("busca", frames=50, peak=30.1),
        "[quadro-des] rects=40(p5,b13) out=0.0ms/0 fill=4.10x cheias=0 texto=0.0ms/0 tela=home trans=PRIVATE",
        "[quadro-des] fill=9.00x tela=busca/PRIVATE",
    )))
    budget = check_budget(log, 0)
    assert budget["home"] == ["200", "13.000", "13.000", "33.300", "0", "4.10", "PASSA"]
    assert budget["busca"] == ["50", "16.700", "30.100", "30.100", "0", "2.50", "PASSA"]
    log.write_text(log.read_text() + "\n[qd] 90.0ms fill=99.00\n")
    assert check_budget(log, 1)["(trailing-qd)"][-2:] == ["FALHA", "(>50)"]

    fast = perf_window("home", p50=13, p95=13, peak=13)
    slow = perf_window("home", p50=13, p95=20, peak=20)
    first = series("home", [13] * 100)
    tagged = first.replace(" ms=", " win=1 n=100 ms=")
    summary = fast.replace(" p50", " win=1 p50")
    tail = series("home", [20] * 20)
    for text in (f"{first}\n{fast}\n{tail}",
                 f"{tagged}\n{summary}\n" + tail.replace(" ms=", " win=2 n=20 ms=")):
        log.write_text(text)
        result = check_budget(log, 1)["home"]
        assert result[:5] == ["120", "20.000", "20.000", "20.000", "0"]
        assert "série incoerente" in " ".join(result)
    other = series("home", [14] * 100).replace(" ms=", " win=2 n=100 ms=")
    other_summary = summary.replace("win=1", "win=2").replace("13.00", "14.00")
    for text in (f"{tagged}\n{summary}\n{other_summary}",
                 f"{tagged}\n{summary}\n{perf_window('busca')}",
                 f"{tagged}\n{summary}".replace("n=100", "n=99"),
                 f"{tagged.rsplit(',', 1)[0]}\n{summary}",
                 f"{tagged}\n{other_summary}\n{other}\n{summary}",
                 f"{tagged}\n{summary}".replace("max_ms=13", "max_ms=14"),
                 f"{tagged}\n{summary}".replace("over33=0", "over33=1"),
                 f"{tagged}\n{summary}".replace("p50_ms=13", "p50_ms=12"),
                 f"{tagged}\n{summary}".replace("p95_ms=13", "p95_ms=12"),
                 f"{tagged}\n{summary}\n{tagged}\n{summary}"):
        log.write_text(text)
        check_inconsistent(log)
    log.write_text(f"{tagged}\n{summary}\n{other}\n{other_summary}")
    check_budget(log, 0)
    assert run("python3", "tools/perf-compara.py", "--capture", str(log), str(tmp)).returncode == 0
    frames_csv = tmp / "frames.csv"
    check_budget(frames_csv, 0)
    lines = frames_csv.read_text().splitlines()
    for broken in (lines[:-1], lines[:-100], lines[:1], ["screen,ms", "home,13.000"]):
        frames_csv.write_text("\n".join(broken))
        check_inconsistent(frames_csv)
    second = series("home", [13] * 80 + [20] * 20)
    log.write_text("\n".join((first, fast, second, slow)))
    capture = run("python3", "tools/perf-compara.py", "--capture", str(log), str(tmp))
    assert capture.returncode == 0, capture.stderr
    for source in (log, tmp / "frames.csv"):
        assert check_budget(source, 1)["home"] == [
            "200", "20.000", "20.000", "20.000", "0", "-", "FALHA", "(p95)"]
    log.write_text(f"{fast}\n{slow}")
    for source in (log, tmp / "perf.csv"):
        assert check_budget(source, 1)["home"][-2:] == ["FALHA", "(p95>16.7?)"]
    for incomplete in (first, first + "\n" + second + "\n" + first):
        log.write_text(f"{incomplete}\n{fast}\n{slow}")
        check_inconsistent(log)
    log.write_text(f"{slow}\n{slow}")
    assert check_budget(log, 1)["home"][-1] == "(p95)"
    log.write_text(f"{fast}\n{fast}")
    assert check_budget(log, 0)["home"][1].startswith("<=")

    for count, peak, p99, over50, verdict in (
            (5, 20, "20.000", "0", ["PASSA"]),
            (3, 34, "34.000", "0", ["FALHA", "(p99)"]),
            (1, 50.1, "13.000", "1", ["FALHA", "(>50)"])):
        second = series("home", [13] * (100 - count) + [peak] * count)
        window = perf_window("home", p50=13, p95=13, peak=peak, over33=count if peak > 33 else 0)
        log.write_text("\n".join((first, fast, second, window)))
        assert check_budget(log, int(count != 5))["home"] == [
            "200", "13.000", p99, f"{peak:.3f}", over50, "-", *verdict]
        log.write_text(f"{first}\n{second}")
        check_inconsistent(log)

    rounded = perf_window("home", frames=50, p50=13, p95=13, peak=33.34, over33=1)
    for trace in (series("home", [13] * 49 + [33.34]), "[qd] 33.3ms fill=1.00"):
        log.write_text(f"{trace}\n{rounded}")
        result = check_budget(log, 1)["home"]
        assert result[2] == "33.340" and result[-1] == "(p99)"
        check_budget(log, 0, "--p99-max", "33.34")
    for position in (0, 49, 99):
        samples = [13] * 100
        samples[position] = 50.001
        log.write_text(series("home", samples) + "\n" +
                       perf_window("home", p50=13, p95=13, peak=50.001, over33=1))
        assert check_budget(log, 1)["home"][-1] == "(>50)"
    log.write_text(series("home", [16.7] * 100) + "\n" + perf_window("home", p50=16.7, peak=16.7))
    check_budget(log, 0)
    check_budget(log, 1, "--p95-max", "16.6999999999999999999")
    log.write_text(series("home", [13] * 49 + [33.301]))
    assert check_budget(log, 1)["home"][2] == "33.301"

    spike = "[qd] 90.0ms fill=99.00 PRIVATE"
    for lines in ((spike, first, fast), (first, fast, spike, first, fast),
                  (spike, perf_window("home", frames=0), fast), (fast, spike, perf_window("home", frames=0))):
        log.write_text("\n".join(lines))
        assert any(row[-2:] == ["FALHA", "(>50)"] for row in check_budget(log, 1).values())

    log.write_text("[qd] 30.0ms fill=1.00\n" + perf_window("home", peak=30))
    assert check_budget(log, 1, "--p99-max", "28")["home"][2] == ">28.0?"
    for times, peak, over33 in (([33.1, 33.2], 33.2, 1), ([33.1], 33.2, 1), ([33.0], 33.0, 1)):
        log.write_text("\n".join([f"[qd] {value}ms fill=1.00" for value in times] + [
            perf_window("home", peak=peak, over33=over33)]))
        assert (check_budget(log, 0)["home"][2] == "<=25.0") == (times == [33.0])

    log.write_text("\n".join(("[qd] 33.3ms fill=1.50", "[qd] 50.0ms fill=1.00",
                              perf_window("home", peak=50.0, over33=2))))
    budget = check_budget(log, 0)
    assert budget["home"] == ["100", "16.70", "33.300", "50.00", "0", "1.50", "PASSA"]

    cases = (
        (perf_window("home", p95=16.71), "p95"),
        ("[qd] 33.4ms fill=2.00\n" + perf_window("home", frames=50, peak=33.4, over33=1), "p99"),
        (perf_window("home", peak=35.0, over33=2), "p99>33.3?"),
        ("[qd] 50.1ms fill=2.00\n" + perf_window("home", peak=50.1, over33=1), ">50"),
        (perf_window("home", peak=50.1, over33=1), ">50"),
    )
    for text, reason in cases:
        log.write_text(text)
        budget = check_budget(log, 1)
        assert " ".join(budget["home"][6:]) == f"FALHA ({reason})", budget
    budget = check_budget(log, 0, "--over50-max", "1")
    assert budget["home"][2:5] == ["<=33.0", "50.10", ">=1"]

    log.write_text(perf_window("home", p95=18.0, peak=34.0, over33=2))
    budget = check_budget(log, 0, "--p95-max", "18.0", "--p99-max", "34.0")
    assert budget["home"][2] == "<=34.0"
    log.write_text(perf_window("home", peak=33.0))
    check_budget(log, 1, "--p99-max", "32.0")

    log.write_text("\n".join((perf_window("home", frames=200, p95=16, peak=60.0, over33=10),
                              "[qd] 26.0ms fill=2.00", perf_window("home", p95=16, peak=26.0))))
    budget = check_budget(log, 1)
    assert budget["home"][2:5] == [">33.0?", "60.00", ">=1"]
    assert " ".join(budget["home"][6:]) == "FALHA (p99>33.3?, >50)"

    log.write_text("\n".join((perf_window("home", frames=50, peak=33.4, over33=1),
                              "[qd] 33.4ms fill=2.00", "[qd] 33.1ms fill=2.00",
                              perf_window("home", frames=50, peak=33.4, over33=1))))
    budget = check_budget(log, 1)
    assert " ".join(budget["home"][6:]) == "FALHA (p99>33.3?)"

    for sample in (26.0, 40.0):
        log.write_text(f"[qd] {sample:.1f}ms fill=2.00\n" +
                       perf_window("home", peak=40.0, over33=10))
        budget = check_budget(log, 1)
        assert budget["home"][2] == ">33.0?"
        assert " ".join(budget["home"][6:]) == "FALHA (p99>33.3?)"

    log.write_text("\n".join(("[qd] 33.3ms fill=2.00",
                              perf_window("home", peak=33.3, over33=1),
                              perf_window("home", peak=25.05))))
    budget = check_budget(log, 0)
    assert budget["home"][2] == "<=33.3"

    log.write_text(perf_window("home", peak=60.0, over33=5))
    budget = check_budget(log, 1, "--over50-max", "1", "--p99-max", "100")
    assert budget["home"][4] == ">=1"
    assert " ".join(budget["home"][6:]) == "FALHA (>50?)"
    log.write_text(perf_window("home", peak=60.0, over33=1))
    budget = check_budget(log, 0, "--over50-max", "1")
    assert budget["home"][4] == ">=1"

    log.write_text("\n".join((perf_window("settings"), perf_window("detail"),
                              perf_window("ajustes"), perf_window("detalhe"),
                              "[quadro-des] rects=40 fill=2.40x cheias=0 tela=ajustes trans=PRIVATE",
                              "[quadro-des] rects=40 fill=2.40x cheias=0 tela=detalhe trans=PRIVATE")))
    budget = check_budget(log, 0)
    assert all(budget[screen][5] == "2.40" for screen in ("settings", "detail", "ajustes", "detalhe"))

    log.write_text(perf_window("home", peak=19.0))
    budget = check_budget(log, 0, "--p99-max", "20.0")
    assert budget["home"][2] == "<=19.0"

    log.write_text(perf_window("home", peak=28.0))
    budget = check_budget(log, 1, "--p99-max", "20.0")
    assert budget["home"][2] == ">20.0?"
    assert " ".join(budget["home"][6:]) == "FALHA (p99>20.0?)"
    log.write_text("[qd] 26.0ms fill=2.00\n" + perf_window("home", frames=50, peak=28.0))
    budget = check_budget(log, 1, "--p99-max", "20.0")
    assert budget["home"][2] == "28.000"
    assert " ".join(budget["home"][6:]) == "FALHA (p99)"

    check_budget(tmp / "PRIVATE-missing.log", 2)
    for text in ("", "PRIVATE\n", "[qd] 99.0ms fill=5.0", perf_window("home", frames=0),
                 "[perf-tv-ms] screen=home ms=1,PRIVATE", "[perf-tv-ms] screen=home ms=-1",
                 "[perf-tv-ms] screen=home ms=" + "9" * 400, "[perf-tv-ms] screen=PRIVATE ms=1",
                 perf_window("PRIVATE"), perf_window("home PRIVATE"),
                 perf_window("https://PRIVATE.example/"), perf_window("home") + " PRIVATE"):
        log.write_text(text)
        check_budget(log, 2)
    for text in ("", ",".join(perf.FIELDS) + "\n", "PRIVATE\n", "screen,ms\nhome,nan\n",
                 "screen,ms\nhome,-1\n", "screen,ms\nPRIVATE,1\n", "screen,ms\nhome,1,PRIVATE\n",
                 ",".join(perf.FIELDS) + "\nhome,100,PRIVATE\n",
                 ",".join(perf.FIELDS) + "\nhome,100\n"):
        (tmp / "bad.csv").write_text(text)
        check_budget(tmp / "bad.csv", 2)
print("perf-tv Barreira 2 budget: PASS")
