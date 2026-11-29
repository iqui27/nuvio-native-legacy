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
DEFINE_RE = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)\b")
NON_COLOR_DEFINE_ALLOWLIST = {
    ("src/epg.c", "EPGX_MAGIA"),
    ("src/catalogo.c", "CACHE_MAGIA"),
    ("src/catalogo.c", "CACHE_MAGIA_RLE"),
    ("src/guia.c", "GC_MAGIA"),
}
PURE_BITMASK_HEX = {
    "000000FF", "0000FF00", "00FF0000", "FF000000",
    "00FFFFFF", "FFFFFF00", "FFFFFFFF", "7FFFFFFF",
    "80000000", "0000FFFF", "FFFF0000",
}
SOURCE_EXTS = (".c", ".h", ".inc")
SOURCE_DIFF_GLOBS = ("src/*.c", "src/*.h", "src/*.inc")
PORTABLE_C_TESTS = [
    ("test-comecar", "tests/comecar.sh"),
    ("test-acentos", "tests/acentos.sh"),
    ("test-varredura-i18n-escopo", "tests/varredura_i18n_escopo.sh"),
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
        return mb.stdout.strip(), None
    diag = mb.stderr.strip() or mb.stdout.strip() or f"exited rc={mb.returncode}"
    return None, f"git merge-base {base_ref} HEAD failed: {diag}"


def touched_src_paths(repo, base_rev, env):
    names = set()
    diff = subprocess.run(
        ["git", "-C", str(repo), "diff", "--name-only", "-z", base_rev, "--", *SOURCE_DIFF_GLOBS],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if diff.returncode != 0:
        return None, f"git diff --name-only returned rc={diff.returncode}: {os.fsdecode(diff.stderr).strip()}"
    for raw in diff.stdout.split(b"\0"):
        if raw:
            names.add(os.fsdecode(raw))

    st = subprocess.run(
        ["git", "-C", str(repo), "status", "--porcelain", "-z", "--", "src"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if st.returncode != 0:
        return None, f"git status --porcelain returned rc={st.returncode}: {os.fsdecode(st.stderr).strip()}"
    entries = st.stdout.split(b"\0")
    i = 0
    while i < len(entries):
        entry = entries[i]
        i += 1
        if len(entry) < 4:
            continue
        status = entry[:2]
        rel = os.fsdecode(entry[3:])
        if rel.endswith(SOURCE_EXTS):
            names.add(rel)
        if status[0:1] in (b"R", b"C") or status[1:2] in (b"R", b"C"):
            i += 1  # No formato -z, o path antigo vem em uma entrada extra apos o destino.
    return names, None


def strip_c_comments(line, in_block_comment=False):
    """Strip C // and /* */ comments while preserving string/char literals."""
    out = []
    i = 0
    n = len(line)
    quote = None
    while i < n:
        ch = line[i]
        if in_block_comment:
            if line[i:i + 2] == "*/":
                in_block_comment = False
                out.append(" ")
                i += 2
            else:
                i += 1
            continue
        if quote:
            out.append(ch)
            if ch == "\\" and i + 1 < n:
                out.append(line[i + 1])
                i += 2
                continue
            if ch == quote:
                quote = None
            i += 1
            continue
        if line[i:i + 2] == "//":
            break
        if line[i:i + 2] == "/*":
            in_block_comment = True
            out.append(" ")
            i += 2
            continue
        if ch in ('"', "'"):
            quote = ch
        out.append(ch)
        i += 1
    return "".join(out), in_block_comment


def _is_bitwise_mask_use(line, start, end, tok, norm):
    if not tok.lower().startswith("0x") or norm not in PURE_BITMASK_HEX:
        return False
    before = line[:start].rstrip()
    after = line[end:].lstrip()
    prev_and = before.endswith("&") and not before.endswith("&&")
    next_and = after.startswith("&") and not after.startswith("&&")
    return prev_and or next_and


def audit_varredura(repo, base_rev, base_err, env):
    varredura = repo / "tools/varredura-i18n.py"
    if not varredura.exists():
        return "FAIL", 0.0, "missing tools/varredura-i18n.py"
    if not base_rev:
        return "FAIL", 0.0, base_err or "missing merge-base revision"

    touched, touched_err = touched_src_paths(repo, base_rev, env)
    if touched_err:
        return "FAIL", 0.0, touched_err

    rc, dt, out = run_cmd(["python3", "-I", str(varredura), "--json"], repo, env)
    try:
        data = json.loads(out)
    except json.JSONDecodeError:
        return "FAIL", dt, f"unexpected varredura --json output (rc={rc}):\n{tail_text(out)}"

    if not isinstance(data, dict) or not {"sec1", "sec2", "sec3"}.issubset(data.keys()):
        return "FAIL", dt, f"missing expected sections in varredura --json output (rc={rc})"

    sec1 = data["sec1"]
    sec2 = data["sec2"]
    sec3 = data["sec3"]
    s1, s2, s3 = len(sec1), len(sec2), len(sec3)
    if rc == 0 and s1 == 0 and s2 == 0 and s3 == 0:
        return "PASS", dt, "0 findings across all sections"

    touched_hits = []
    if touched:
        for sec_num, sec_map in ((1, sec1), (2, sec2)):
            for text, locs in sorted(sec_map.items()):
                matched = [loc for loc in locs if loc.rsplit(":", 1)[0] in touched]
                if matched:
                    touched_hits.append(f"[sec {sec_num}] {repr(text)[:72]} ({', '.join(matched[:6])})")

    if s3 != 0 or touched_hits:
        reasons = []
        if s3 != 0:
            reasons.append(f"section (3) non-zero: {s3}")
        if touched_hits:
            reasons.append(f"{len(touched_hits)} finding(s) in touched files: " + "; ".join(touched_hits[:8]))
        return "FAIL", dt, "\n".join(reasons)

    return "PASS", dt, f"0 findings in touched files (upstream baseline: s1={s1}, s2={s2}, s3=0)"


def _scan_hex_line(body, cur_file, in_block_comment, findings, report=True):
    cleaned, in_block_comment = strip_c_comments(body, in_block_comment)
    stripped = cleaned.lstrip()
    define = DEFINE_RE.match(stripped)
    exempt_define = define and (cur_file, define.group(1)) in NON_COLOR_DEFINE_ALLOWLIST
    if not report or not stripped or stripped.startswith("#include") or exempt_define:
        return in_block_comment
    for m in HEX_RE.finditer(cleaned):
        tok = m.group(0)
        norm = tok.upper().lstrip("#")
        if norm.startswith("0X"):
            norm = norm[2:]
        if norm.endswith("U"):
            norm = norm[:-1]
        if norm in LOGO_GRADIENT_EXCEPTIONS:
            continue
        if _is_bitwise_mask_use(cleaned, m.start(), m.end(), tok, norm):
            continue
        findings.append(f"{cur_file}: {tok} -> {stripped[:90]}")
    return in_block_comment


def _decode_git_path(raw):
    if len(raw) < 2 or raw[0] != '"' or raw[-1] != '"':
        return raw
    out = bytearray()
    escapes = {"a": 7, "b": 8, "f": 12, "n": 10, "r": 13, "t": 9, "v": 11, "\\": 92, '"': 34}
    i = 1
    end = len(raw) - 1
    while i < end:
        if raw[i] != "\\":
            out.extend(raw[i].encode("utf-8"))
            i += 1
            continue
        i += 1
        if i >= end:
            break
        if raw[i] in "01234567":
            digits = raw[i]
            i += 1
            while i < end and len(digits) < 3 and raw[i] in "01234567":
                digits += raw[i]
                i += 1
            out.append(int(digits, 8))
            continue
        esc = raw[i]
        out.append(escapes.get(esc, ord(esc)))
        i += 1
    return os.fsdecode(bytes(out))


def _diff_postimage_path(line):
    path = _decode_git_path(line[4:].rstrip("\t"))
    return path[2:] if path.startswith("b/") else path


def _parse_added_lines(diff_text):
    added = {}
    cur_file = None
    new_line = None
    for line in diff_text.splitlines():
        if line.startswith("diff --git "):
            cur_file = None
            new_line = None
            continue
        if new_line is None and line.startswith("+++ "):
            cur_file = None if line == "+++ /dev/null" else _diff_postimage_path(line)
            if cur_file:
                added.setdefault(cur_file, set())
            new_line = None
            continue
        if cur_file is None:
            continue
        if line.startswith("@@ "):
            m = re.search(r"\+(\d+)(?:,\d+)?", line)
            new_line = int(m.group(1)) if m else None
            continue
        if new_line is None:
            continue
        if line.startswith("+"):
            added[cur_file].add(new_line)
            new_line += 1
        elif line.startswith(" "):
            new_line += 1
    return added


def _scan_source_file_hex(repo, rel, added_lines, findings):
    p = repo / rel
    if not p.is_file():
        return
    in_block_comment = False
    for lineno, body in enumerate(p.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        report = added_lines is None or lineno in added_lines
        in_block_comment = _scan_hex_line(body, rel, in_block_comment, findings, report=report)


def audit_diff_hex(repo, base_rev, base_err, strict_hex, env):
    t0 = time.monotonic()
    if not base_rev:
        return "FAIL", round(time.monotonic() - t0, 2), base_err or "missing merge-base revision"
    diff = subprocess.run(
        ["git", "-c", "diff.suppressblankempty=false", "-C", str(repo), "diff", "--src-prefix=a/", "--dst-prefix=b/", "--no-color", "--no-ext-diff", base_rev, "--", *SOURCE_DIFF_GLOBS, ":!src/nv_tokens.h"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    dt = round(time.monotonic() - t0, 2)
    if diff.returncode != 0:
        return "FAIL", dt, f"git diff returned rc={diff.returncode}: {diff.stderr.strip()}"

    findings = []
    for rel, added_lines in _parse_added_lines(diff.stdout).items():
        if added_lines:
            _scan_source_file_hex(repo, rel, added_lines, findings)

    untracked = subprocess.run(
        ["git", "-C", str(repo), "ls-files", "-z", "--others", "--exclude-standard", "--", *SOURCE_DIFF_GLOBS, ":!src/nv_tokens.h"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if untracked.returncode != 0:
        err = untracked.stderr.decode("utf-8", errors="replace").strip()
        return "FAIL", round(time.monotonic() - t0, 2), f"git ls-files returned rc={untracked.returncode}: {err}"
    for rel_bytes in untracked.stdout.split(b"\0"):
        if not rel_bytes:
            continue
        rel = os.fsdecode(rel_bytes)
        if rel == "src/nv_tokens.h":
            continue
        _scan_source_file_hex(repo, rel, None, findings)

    dt = round(time.monotonic() - t0, 2)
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

    base_rev, base_err = resolve_merge_base(repo, args.base, env)

    st_v, dt_v, detail_v = audit_varredura(repo, base_rev, base_err, env)
    add_result(results, "varredura-i18n", st_v, dt_v, detail_v)

    st, dt, detail = audit_diff_hex(repo, base_rev, base_err, args.strict_hex, env)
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
