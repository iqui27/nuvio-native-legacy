#!/usr/bin/env python3
"""Portable & macOS integration gate runner for Nuvio Legacy PRs.

Layers:
  - portable: disk-space check, token generator check, idiomas.py, differential
              varredura-i18n, working-tree diff hex audit, portable C tests
              (comecar.sh, acentos.sh), and optional --lote-tests (when layer=portable).
  - macos:    tools/build-local.sh, existing C regression suite on Darwin, and
              --lote-tests.
  - all:      runs portable + macos (non-Darwin hosts skip macOS checks cleanly).
"""
import argparse
import json
import os
import platform
import re
import resource
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

LOGO_GRADIENT_EXCEPTIONS = {
    "079DFB", "079DFBFF",
    "1F62FE", "1F62FEFF",
    "584DFD", "584DFDFF",
    "793CFF", "793CFFFF",
    "9717FF", "9717FFFF",
    "65BBFE", "65BBFEFF",
    "4D88FCA2",
    "3B66FC00",
}
HEX_RE = re.compile(r"(?<![A-Za-z0-9_])(?:0x[0-9a-fA-F]{6,8}u?|#[0-9a-fA-F]{6,8})(?![A-Za-z0-9_])")
VARREDURA_HDR_RE = re.compile(r"^===\s*\(([123])\)\s+.*:\s*(\d+)\s*===$")
VARREDURA_LOC_RE = re.compile(r"([A-Za-z0-9_.-]+\.[ch]):\d+")
PORTABLE_C_TESTS = [
    ("test-comecar", "tests/comecar.sh"),
    ("test-acentos", "tests/acentos.sh"),
]
MACOS_REGRESSION_TESTS = [
    ("test-acentos", "tests/acentos.sh"),
    ("test-comecar", "tests/comecar.sh"),
    ("test-ajustes-tri", "tests/ajustes_tri.sh"),
    ("test-ajustes-tri-blades", "tests/ajustes_tri_blades.sh"),
    ("test-ajustes-unificar", "tests/ajustes_unificar.sh"),
    ("test-conquistas", "tests/conquistas.sh"),
    ("test-conquistas-arte", "tests/conquistas_arte.sh"),
    ("test-conquistas-conta", "tests/conquistas_conta.sh"),
    ("test-conquistas-progresso", "tests/conquistas_progresso.sh"),
    ("test-conquistas-regressao", "tests/conquistas_regressao.sh"),
    ("test-menu-geometry", "tests/menu_geometry.sh"),
]


def _disable_coredumps():
    try:
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    except Exception:
        pass


def run_cmd(argv, cwd, env):
    t0 = time.monotonic()
    kwargs = {
        "cwd": str(cwd),
        "env": env,
        "text": True,
        "stdout": subprocess.PIPE,
        "stderr": subprocess.STDOUT,
    }
    if os.name == "posix":
        kwargs["preexec_fn"] = _disable_coredumps
    proc = subprocess.run(argv, **kwargs)
    dt = round(time.monotonic() - t0, 2)
    return proc.returncode, dt, proc.stdout or ""


def tail_text(txt, max_lines=20):
    lines = txt.strip().splitlines()
    return "\n".join(lines[-max_lines:]) if lines else ""


def add_result(results, name, status, duration_s, detail=""):
    results.append({
        "name": name,
        "status": status,
        "duration_s": duration_s,
        "detail": detail,
    })


def check_disk_space(repo):
    t0 = time.monotonic()
    free_gib = shutil.disk_usage(repo).free / (1024 ** 3)
    dt = round(time.monotonic() - t0, 2)
    if free_gib < 3.0:
        return "FAIL", dt, f"{free_gib:.1f} GiB free (< 3.0 GiB); free temporary or build files before running gates"
    if free_gib < 10.0:
        return "WARN", dt, f"{free_gib:.1f} GiB free (< 10.0 GiB); low disk headroom"
    return "PASS", dt, f"{free_gib:.1f} GiB free"


def resolve_merge_base(repo, base_ref, env):
    mb = subprocess.run(
        ["git", "-C", str(repo), "merge-base", base_ref, "HEAD"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if mb.returncode == 0 and mb.stdout.strip():
        return mb.stdout.strip()
    return "HEAD"


def touched_src_basenames(repo, base_ref, env):
    base_rev = resolve_merge_base(repo, base_ref, env)
    names = set()
    diff = subprocess.run(
        ["git", "-C", str(repo), "diff", "--name-only", base_rev, "--", "src/*.c", "src/*.h"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if diff.returncode == 0:
        for line in diff.stdout.splitlines():
            p = line.strip()
            if p:
                names.add(Path(p).name)

    st = subprocess.run(
        ["git", "-C", str(repo), "status", "--porcelain", "--", "src"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if st.returncode == 0:
        for line in st.stdout.splitlines():
            if len(line) < 4:
                continue
            rel = line[3:].strip()
            if " -> " in rel:
                rel = rel.split(" -> ", 1)[1].strip()
            if rel.endswith((".c", ".h")):
                names.add(Path(rel).name)
    return names


def audit_varredura(repo, base_ref, env):
    varredura = repo / "tools/varredura-i18n.py"
    if not varredura.exists():
        return "FAIL", 0.0, "missing tools/varredura-i18n.py"

    rc, dt, out = run_cmd(["python3", "-I", str(varredura)], repo, env)
    if rc == 0:
        return "PASS", dt, "0 findings across all sections"

    counts = {}
    cur_section = None
    touched = touched_src_basenames(repo, base_ref, env)
    touched_hits = []

    for line in out.splitlines():
        m = VARREDURA_HDR_RE.match(line.strip())
        if m:
            cur_section = int(m.group(1))
            counts[cur_section] = int(m.group(2))
            continue
        if cur_section in (1, 2) and touched:
            locs = VARREDURA_LOC_RE.findall(line)
            matched = [fn for fn in locs if fn in touched]
            if matched:
                touched_hits.append(f"[sec {cur_section}] {line.strip()}")

    if set(counts.keys()) != {1, 2, 3}:
        return "FAIL", dt, f"unexpected varredura output (rc={rc}):\n{tail_text(out)}"

    s1, s2, s3 = counts[1], counts[2], counts[3]
    if s3 != 0 or touched_hits:
        reasons = []
        if s3 != 0:
            reasons.append(f"section (3) non-zero: {s3}")
        if touched_hits:
            reasons.append(f"{len(touched_hits)} finding(s) in touched files: " + "; ".join(touched_hits[:8]))
        return "FAIL", dt, "\n".join(reasons)

    return "PASS", dt, f"0 findings in touched files (upstream baseline: s1={s1}, s2={s2}, s3=0)"


def audit_diff_hex(repo, base_ref, strict_hex, env):
    t0 = time.monotonic()
    base_rev = resolve_merge_base(repo, base_ref, env)
    diff = subprocess.run(
        ["git", "-C", str(repo), "diff", base_rev, "--", "src/*.c", "src/*.h", ":!src/nv_tokens.h"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    dt = round(time.monotonic() - t0, 2)
    if diff.returncode != 0:
        return "WARN", dt, f"git diff returned rc={diff.returncode}: {diff.stderr.strip()}"

    findings = []
    cur_file = "?"
    for line in diff.stdout.splitlines():
        if line.startswith("+++ b/"):
            cur_file = line[6:]
            continue
        if not line.startswith("+") or line.startswith("+++"):
            continue
        body = line[1:]
        stripped = body.lstrip()
        if stripped.startswith(("//", "/*", "*", "#include")):
            continue
        for m in HEX_RE.finditer(body):
            tok = m.group(0)
            norm = tok.upper().lstrip("#")
            if norm.startswith("0X"):
                norm = norm[2:]
            if norm.endswith("U"):
                norm = norm[:-1]
            if norm in LOGO_GRADIENT_EXCEPTIONS:
                continue
            findings.append(f"{cur_file}: {tok} -> {stripped[:90]}")

    if not findings:
        return "PASS", dt, f"clean ({base_rev[:9]}..working-tree)"
    status = "FAIL" if strict_hex else "WARN"
    sample = "\n".join(findings[:10])
    extra = f"\n... (+{len(findings) - 10} more)" if len(findings) > 10 else ""
    return status, dt, f"{len(findings)} raw hex literal(s) in diff:\n{sample}{extra}"


def run_lote_tests(repo, lote_tests, seen, env, results):
    for rel in lote_tests or []:
        if rel in seen:
            continue
        seen.add(rel)
        path = repo / rel
        name = f"lote-{Path(rel).stem}"
        if not path.exists():
            add_result(results, name, "FAIL", 0.0, f"missing {rel}")
            continue
        cmd = ["python3", "-I", rel] if rel.endswith(".py") else ["bash", rel]
        rc, dt, out = run_cmd(cmd, repo, env)
        add_result(results, name, "PASS" if rc == 0 else "FAIL", dt, tail_text(out))


def run_portable(repo, args, env, results):
    gen_tokens = repo / "tools/tokens/gen-nv-tokens.py"
    if gen_tokens.exists():
        rc, dt, out = run_cmd(["python3", "-I", str(gen_tokens), "--check"], repo, env)
        add_result(results, "tokens-check", "PASS" if rc == 0 else "FAIL", dt, tail_text(out))
    else:
        status = "FAIL" if args.require_tokens else "SKIP"
        detail = "missing tools/tokens/gen-nv-tokens.py" + (" (required)" if args.require_tokens else " (pre-Lote-0)")
        add_result(results, "tokens-check", status, 0.0, detail)

    idiomas = repo / "tools/idiomas.py"
    if idiomas.exists():
        rc, dt, out = run_cmd(["python3", "-I", str(idiomas)], repo, env)
        add_result(results, "idiomas", "PASS" if rc == 0 else "FAIL", dt, tail_text(out))
    else:
        add_result(results, "idiomas", "FAIL", 0.0, "missing tools/idiomas.py")

    st_v, dt_v, detail_v = audit_varredura(repo, args.base, env)
    add_result(results, "varredura-i18n", st_v, dt_v, detail_v)

    st, dt, detail = audit_diff_hex(repo, args.base, args.strict_hex, env)
    add_result(results, "diff-hex-audit", st, dt, detail)

    seen = set()
    for name, rel in PORTABLE_C_TESTS:
        seen.add(rel)
        path = repo / rel
        if path.exists():
            rc, dt, out = run_cmd(["bash", rel], repo, env)
            add_result(results, name, "PASS" if rc == 0 else "FAIL", dt, tail_text(out))
        else:
            add_result(results, name, "SKIP", 0.0, f"missing {rel}")

    if args.layer == "portable":
        run_lote_tests(repo, args.lote_tests, seen, env, results)


def run_macos(repo, args, env, results):
    if platform.system() != "Darwin":
        st = "FAIL" if args.layer == "macos" else "SKIP"
        add_result(results, "macos-layer", st, 0.0, f"requires Darwin host (got {platform.system()})")
        return

    build_local = repo / "tools/build-local.sh"
    if build_local.exists():
        rc, dt, out = run_cmd(["bash", "tools/build-local.sh"], repo, env)
        add_result(results, "build-local", "PASS" if rc == 0 else "FAIL", dt, tail_text(out))
    else:
        add_result(results, "build-local", "FAIL", 0.0, "missing tools/build-local.sh")

    seen = set()
    for name, rel in MACOS_REGRESSION_TESTS:
        seen.add(rel)
        path = repo / rel
        if path.exists():
            rc, dt, out = run_cmd(["bash", rel], repo, env)
            add_result(results, name, "PASS" if rc == 0 else "FAIL", dt, tail_text(out))
        else:
            add_result(results, name, "SKIP", 0.0, f"missing {rel}")

    run_lote_tests(repo, args.lote_tests, seen, env, results)


def main():
    p = argparse.ArgumentParser(description="Run portable and macOS PR integration gates.")
    p.add_argument("--repo", default=".", help="Target repo/worktree path")
    p.add_argument("--layer", required=True, choices=["portable", "macos", "all"])
    p.add_argument("--base", default="origin/integracao/2.1", help="Base ref for diff audit")
    p.add_argument("--lote-tests", nargs="*", default=[], help="Extra test scripts for the lot")
    p.add_argument("--strict-hex", action="store_true")
    p.add_argument("--require-tokens", action="store_true")
    p.add_argument("--json-out", help="Optional JSON report output path")
    args = p.parse_args()

    repo = Path(args.repo).resolve()
    if not (repo / "src").is_dir():
        print(f"Invalid repo path (missing src/): {repo}", file=sys.stderr)
        return 2

    results = []
    st_disk, dt_disk, detail_disk = check_disk_space(repo)
    add_result(results, "disk-space", st_disk, dt_disk, detail_disk)

    shm_tmp = None
    env = os.environ.copy()
    if platform.system() == "Linux" and Path("/dev/shm").is_dir():
        try:
            shm_free_gib = shutil.disk_usage("/dev/shm").free / (1024 ** 3)
            if shm_free_gib >= 10.0:
                shm_tmp = tempfile.mkdtemp(prefix="nuvio-gates-", dir="/dev/shm")
                env["TMPDIR"] = shm_tmp
            else:
                env["TMPDIR"] = tempfile.gettempdir()
        except Exception:
            env["TMPDIR"] = tempfile.gettempdir()
    else:
        env["TMPDIR"] = tempfile.gettempdir()

    try:
        if st_disk != "FAIL":
            if args.layer in ("portable", "all"):
                run_portable(repo, args, env, results)
            if args.layer in ("macos", "all"):
                run_macos(repo, args, env, results)
    finally:
        if shm_tmp:
            shutil.rmtree(shm_tmp, ignore_errors=True)

    fails = sum(1 for r in results if r["status"] == "FAIL")
    warns = sum(1 for r in results if r["status"] == "WARN")
    passes = sum(1 for r in results if r["status"] == "PASS")
    skips = sum(1 for r in results if r["status"] == "SKIP")

    print(f"=== run-gates.py ({args.layer}) :: {repo} ===")
    for r in results:
        extra = ""
        if r["status"] == "PASS" and r["name"] in ("disk-space", "varredura-i18n", "diff-hex-audit"):
            extra = f"  [{r['detail']}]"
        print(f"[{r['status']:4s}] {r['name']:<26s} ({r['duration_s']:>5.2f}s){extra}")
        if r["status"] in ("FAIL", "WARN") and r["detail"]:
            for line in r["detail"].splitlines():
                print(f"       {line}")
    print(f"SUMMARY: PASS={passes} WARN={warns} SKIP={skips} FAIL={fails}")

    if args.json_out:
        out_path = Path(args.json_out)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps({
            "repo": str(repo),
            "layer": args.layer,
            "host": platform.node(),
            "system": platform.system(),
            "tmpdir_used": env["TMPDIR"],
            "summary": {"pass": passes, "warn": warns, "skip": skips, "fail": fails},
            "results": results,
        }, indent=2) + "\n")

    return 0 if fails == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
