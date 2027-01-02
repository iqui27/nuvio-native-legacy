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
HEX_EXCLUDED_PATHSPECS = (":!src/nv_tokens.h", ":!src/idioma_*.h")
CSS_UNIT_RE = re.compile(r"\b\d+(?:\.\d+)?(?:px|pt|em|rem|vh|vw)\b", re.IGNORECASE)
WORD_RE = re.compile(r"[^\W\d_]{2,}", re.UNICODE)
PROSE_PREFIX_WORD_RE = re.compile(r"[^\W\d_]{2,}\s+$", re.UNICODE)
PLAN_BARRIER_CHECKS = frozenset({"tokens-check", "galeria-check"})
PORTABLE_C_TESTS = [
    ("test-fluxo11-parity-matrix", "tests/f11_parity_matrix.sh"),
    ("test-comecar", "tests/comecar.sh"),
    ("test-acentos", "tests/acentos.sh"),
    ("test-ajustes-acento", "tests/ajustes_acento.sh"),
    ("test-ajustes-contraste", "tests/ajustes_contraste.sh"),
    ("test-idiomas-printf", "tests/idiomas_printf.sh"),
    ("test-plataforma-ifdefs", "tests/plataforma_ifdefs.sh"),
    ("test-persistencia-abort", "tests/persistencia_abort.sh"),
    ("test-dvr-corrompido", "tests/dvr_corrompido.sh"),
    ("test-ass-fonte-disco", "tests/ass_fonte_disco.sh"),
    ("test-parsers-adversarial", "tests/parsers_adversarial.sh"),
    ("test-fuzzhostil218", "tests/fuzzhostil218.sh"),
    ("test-rede-ios-bin", "tests/rede_ios_bin.sh"),
    ("test-hist-semlogin", "tests/hist_semlogin.sh"),
    ("test-js-int-sat", "tests/js_int_sat.sh"),
    ("test-diariosimkl", "tests/diariosimkl.sh"),
    ("test-perfilvaga", "tests/perfilvaga.sh"),
    ("test-pendrive-videos", "tests/pendrive_videos.sh"),
    ("test-pendrive-android", "tests/pendrive_android.sh"),
    ("test-notasfilmes", "tests/notasfilmes.sh"),
    ("test-f07-jornada", "tests/f07_jornada.sh"),
    ("test-epg-extra-oom", "tests/epg_extra_oom.sh"),
    ("test-tex-ticks-wrap", "tests/tex_ticks_wrap.sh"),
    ("test-lunaapp-vida", "tests/lunaapp_vida.sh"),
    ("test-colordem-bench", "tests/colordem_bench.sh"),
    ("test-varredura-includes", "tests/varredura_includes.sh"),
    ("test-ilha-avisos-regra", "tests/ilha_avisos_regra.sh"),
    ("test-cabecalho-aut-regra", "tests/cabecalho_aut_regra.sh"),
    ("test-compila-app", "tests/compila_app.sh"),
    # Regressoes eternizadas nas rodadas #1262-#1273 (custo total medido no
    # host: ~7 s) — transporte/retry do login, XMLTV hostil, overflow de
    # distribuicao de episodios, traversal de dados e esquemas de URL.
    ("test-login418", "tests/login418.sh"),
    ("test-xmltv-entidade", "tests/xmltv_entidade.sh"),
    ("test-epdist-overflow", "tests/epdist_overflow.sh"),
    ("test-dados-traversal", "tests/dados_traversal.sh"),
    ("test-rede-esquemas", "tests/rede_esquemas.sh"),
    ("test-musica-hostil", "tests/musica_hostil.sh"),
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


def add_result(results, name, status, duration_s, detail="", barrier=False):
    results.append({
        "name": name,
        "status": status,
        "duration_s": duration_s,
        "detail": detail,
        "barrier": bool(barrier),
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
    paths = set()
    diff = subprocess.run(
        ["git", "-C", str(repo), "diff", "--name-only", "-z", base_rev, "--", *SOURCE_DIFF_GLOBS],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if diff.returncode != 0:
        return None, f"git diff --name-only returned rc={diff.returncode}: {os.fsdecode(diff.stderr).strip()}"
    for rel_bytes in diff.stdout.split(b"\0"):
        if rel_bytes:
            paths.add(os.fsdecode(rel_bytes))

    untracked = subprocess.run(
        ["git", "-C", str(repo), "ls-files", "-z", "--others", "--exclude-standard", "--", "src"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if untracked.returncode != 0:
        err = untracked.stderr.decode("utf-8", errors="replace").strip()
        return None, f"git ls-files returned rc={untracked.returncode}: {err}"
    for rel_bytes in untracked.stdout.split(b"\0"):
        if not rel_bytes:
            continue
        rel = os.fsdecode(rel_bytes)
        if rel.endswith(SOURCE_EXTS):
            paths.add(rel)
    return paths, None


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


def _extract_varredura_counts(data, files_filter=None, sections=(1, 2)):
    hits = {}
    for sec_num in sections:
        sec_map = data.get(f"sec{sec_num}", {})
        for text, locs in sec_map.items():
            for loc in locs:
                rel = loc.rsplit(":", 1)[0]
                if files_filter is not None and rel not in files_filter:
                    continue
                hits.setdefault((sec_num, rel, text), []).append(loc)
    return hits


def _varredura_baseline_counts(repo, varredura, base_rev, candidate_files, env):
    t0 = time.monotonic()
    ls_tree = subprocess.run(
        [
            "git", "-C", str(repo), "ls-tree", "-r", "-z", "--name-only",
            base_rev, "--", "src/idioma_tab.h", *sorted(set(candidate_files)),
        ],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    if ls_tree.returncode != 0:
        err = ls_tree.stderr.decode("utf-8", errors="replace").strip()
        return None, round(time.monotonic() - t0, 2), f"git ls-tree {base_rev[:9]} returned rc={ls_tree.returncode}: {err}"

    existing = {os.fsdecode(p) for p in ls_tree.stdout.split(b"\0") if p}
    existing_candidates = sorted(set(candidate_files) & existing)
    if not existing_candidates:
        return {}, round(time.monotonic() - t0, 2), None
    if "src/idioma_tab.h" not in existing:
        return None, round(time.monotonic() - t0, 2), f"base revision {base_rev[:9]} missing src/idioma_tab.h"

    with tempfile.TemporaryDirectory(prefix="nuvio-varredura-base-") as tmpdir:
        tmp_root = Path(tmpdir).resolve()
        tmp_tools = tmp_root / "tools"
        tmp_tools.mkdir(parents=True, exist_ok=True)
        base_varredura = tmp_tools / "varredura-i18n.py"
        shutil.copy2(varredura, base_varredura)

        for rel in ["src/idioma_tab.h", *existing_candidates]:
            dest = (tmp_root / rel).resolve()
            if tmp_root not in dest.parents:
                return None, round(time.monotonic() - t0, 2), f"unsafe baseline path {rel!r}"
            show = subprocess.run(
                ["git", "-C", str(repo), "show", f"{base_rev}:{rel}"],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                env=env,
            )
            if show.returncode != 0:
                err = show.stderr.decode("utf-8", errors="replace").strip()
                return None, round(time.monotonic() - t0, 2), f"git show {base_rev[:9]}:{rel} returned rc={show.returncode}: {err}"
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(show.stdout)

        rc_b, _dt_b, out_b = run_cmd(["python3", "-I", str(base_varredura), "--json"], tmp_root, env)
        total_dt = round(time.monotonic() - t0, 2)
        try:
            base_data = json.loads(out_b)
        except json.JSONDecodeError:
            return None, total_dt, f"unexpected baseline varredura --json output (rc={rc_b}):\n{tail_text(out_b)}"

        if not isinstance(base_data, dict) or not {"sec1", "sec2", "sec3"}.issubset(base_data.keys()):
            return None, total_dt, f"missing expected sections in baseline varredura --json output (rc={rc_b})"

        return _extract_varredura_counts(base_data, files_filter=set(existing_candidates), sections=(1, 2)), total_dt, None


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

    head_hits = _extract_varredura_counts(data, files_filter=touched, sections=(1, 2)) if touched else {}
    if "src/idioma_tab.h" in touched:
        for key, locs in _extract_varredura_counts(data, files_filter=None, sections=(1,)).items():
            head_hits.setdefault(key, locs)

    regressions = []
    carried_over = 0
    total_dt = dt
    if head_hits:
        candidate_files = sorted({rel for (_sec, rel, _text) in head_hits})
        base_hits, dt_b, base_scan_err = _varredura_baseline_counts(repo, varredura, base_rev, candidate_files, env)
        total_dt = round(dt + dt_b, 2)
        if base_scan_err:
            return "FAIL", total_dt, base_scan_err
        for key in sorted(head_hits):
            sec_num, _rel, text = key
            locs = head_hits[key]
            head_n = len(locs)
            base_n = len(base_hits.get(key, ()))
            if head_n > base_n:
                suffix = f" [+{head_n - base_n} over base {base_n}]" if base_n > 0 else ""
                regressions.append(f"[sec {sec_num}] {repr(text)[:72]} ({', '.join(locs[:6])}){suffix}")
            else:
                carried_over += head_n

    if s3 != 0 or regressions:
        reasons = []
        if s3 != 0:
            reasons.append(f"section (3) non-zero: {s3}")
        if regressions:
            reasons.append(f"{len(regressions)} new finding(s) in diff: " + "; ".join(regressions[:8]))
        return "FAIL", total_dt, "\n".join(reasons)

    if carried_over > 0:
        return "PASS", total_dt, f"0 new findings in touched files ({carried_over} pre-existing carried over from {base_rev[:9]}; upstream baseline: s1={s1}, s2={s2}, s3=0)"
    return "PASS", total_dt, f"0 findings in touched files (upstream baseline: s1={s1}, s2={s2}, s3=0)"


def _is_hex_exempt_path(rel):
    return rel == "src/nv_tokens.h" or (
        rel.startswith("src/idioma_") and rel.endswith(".h") and "/" not in rel[4:]
    )


def _enclosing_string_literal(cleaned, start, end):
    i = 0
    n = len(cleaned)
    while i < n:
        ch = cleaned[i]
        if ch == "'":
            i += 1
            while i < n:
                if cleaned[i] == "\\":
                    i += 2
                    continue
                if cleaned[i] == "'":
                    i += 1
                    break
                i += 1
            continue
        if ch == '"':
            lit_start = i + 1
            i = lit_start
            closed = False
            while i < n:
                if cleaned[i] == "\\":
                    i += 2
                    continue
                if cleaned[i] == '"':
                    closed = True
                    break
                i += 1
            lit_end = i
            if closed and lit_start <= start and end <= lit_end:
                return cleaned[lit_start:lit_end], start - lit_start, end - lit_start
            i += 1 if closed else 0
            continue
        i += 1
    return None


def _is_prose_hex_mention(cleaned, start, end, tok):
    if not tok.startswith("#"):
        return False
    found = _enclosing_string_literal(cleaned, start, end)
    if found is None:
        return False
    lit, rel_start, rel_end = found
    if any(ch in lit for ch in "<>{};=:"):
        return False
    if CSS_UNIT_RE.search(lit):
        return False
    prefix = lit[:rel_start]
    suffix = lit[rel_end:]
    if not PROSE_PREFIX_WORD_RE.search(prefix):
        return False
    if suffix and suffix[0] not in " \t),.!?]":
        return False
    return len(WORD_RE.findall(prefix + " " + suffix)) >= 4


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
        if _is_prose_hex_mention(cleaned, m.start(), m.end(), tok):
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
        ["git", "-c", "diff.suppressblankempty=false", "-C", str(repo), "diff", "--src-prefix=a/", "--dst-prefix=b/", "--no-color", "--no-ext-diff", base_rev, "--", *SOURCE_DIFF_GLOBS, *HEX_EXCLUDED_PATHSPECS],
        text=True,
        errors="replace",
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    dt = round(time.monotonic() - t0, 2)
    if diff.returncode != 0:
        return "FAIL", dt, f"git diff returned rc={diff.returncode}: {diff.stderr.strip()}"

    findings = []
    for rel, added_lines in _parse_added_lines(diff.stdout).items():
        if added_lines and not _is_hex_exempt_path(rel):
            _scan_source_file_hex(repo, rel, added_lines, findings)

    untracked = subprocess.run(
        ["git", "-C", str(repo), "ls-files", "-z", "--others", "--exclude-standard", "--", *SOURCE_DIFF_GLOBS, *HEX_EXCLUDED_PATHSPECS],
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
        if _is_hex_exempt_path(rel):
            continue
        _scan_source_file_hex(repo, rel, None, findings)

    dt = round(time.monotonic() - t0, 2)
    if not findings:
        return "PASS", dt, f"clean ({base_rev[:9]}..working-tree)"
    status = "FAIL" if strict_hex else "WARN"
    sample = "\n".join(findings[:10])
    extra = f"\n... (+{len(findings) - 10} more)" if len(findings) > 10 else ""
    return status, dt, f"{len(findings)} raw hex literal(s) in diff:\n{sample}{extra}"


def run_script_check(repo, name, rel, env, results, cmd=None, barrier=False):
    is_barrier = bool(barrier or name in PLAN_BARRIER_CHECKS)
    path = repo / rel
    if not path.exists():
        if is_barrier:
            add_result(results, name, "FAIL", 0.0, f"missing barrier script {rel}", barrier=True)
        else:
            add_result(results, name, "SKIP", 0.0, f"missing {rel}", barrier=False)
        return
    if cmd is None:
        cmd = ["python3", "-I", str(rel)] if str(rel).endswith(".py") else ["bash", str(rel)]
    rc, dt, out = run_cmd(cmd, repo, env)
    add_result(results, name, "PASS" if rc == 0 else "FAIL", dt, tail_text(out), barrier=is_barrier)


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
    run_script_check(
        repo,
        "tokens-check",
        "tools/tokens/gen-nv-tokens.py",
        env,
        results,
        cmd=["python3", "-I", str(repo / "tools/tokens/gen-nv-tokens.py"), "--check"],
        barrier=True,
    )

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
    for item in PORTABLE_C_TESTS:
        name, rel = item[0], item[1]
        is_barrier = bool(item[2]) if len(item) > 2 else (name in PLAN_BARRIER_CHECKS)
        seen.add(rel)
        run_script_check(repo, name, rel, env, results, cmd=["bash", rel], barrier=is_barrier)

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
    for item in MACOS_REGRESSION_TESTS:
        name, rel = item[0], item[1]
        is_barrier = bool(item[2]) if len(item) > 2 else (name in PLAN_BARRIER_CHECKS)
        seen.add(rel)
        run_script_check(repo, name, rel, env, results, cmd=["bash", rel], barrier=is_barrier)

    run_lote_tests(repo, args.lote_tests, seen, env, results)


def summarize_results(results):
    fails = sum(1 for r in results if r["status"] == "FAIL")
    warns = sum(1 for r in results if r["status"] == "WARN")
    passes = sum(1 for r in results if r["status"] == "PASS")
    skips = sum(1 for r in results if r["status"] == "SKIP")
    skipped_names = [r["name"] for r in results if r["status"] == "SKIP"]
    barrier_failures = [
        r["name"]
        for r in results
        if (r.get("barrier") or r["name"] in PLAN_BARRIER_CHECKS) and r["status"] != "PASS"
    ]
    summary_line = f"SUMMARY: PASS={passes} WARN={warns} SKIP={skips} FAIL={fails}"
    if skipped_names:
        summary_line += f" (skipped: {', '.join(skipped_names)})"
    return {
        "pass": passes,
        "warn": warns,
        "skip": skips,
        "fail": fails,
        "skipped": skipped_names,
        "barrier_failures": barrier_failures,
        "summary_line": summary_line,
        "returncode": 0 if (fails == 0 and not barrier_failures) else 1,
    }


def main():
    p = argparse.ArgumentParser(description="Run portable and macOS PR integration gates.")
    p.add_argument("--repo", default=".", help="Target repo/worktree path")
    p.add_argument("--layer", required=True, choices=["portable", "macos", "all"])
    p.add_argument("--base", default="origin/integracao/2.1", help="Base ref for diff audit")
    p.add_argument("--lote-tests", nargs="*", default=[], help="Extra test scripts for the lot")
    p.add_argument("--strict-hex", action="store_true")
    p.add_argument("--require-tokens", action="store_true", help="Kept for compatibility; tokens-check is always a required plan barrier")
    p.add_argument(
        "--galeria-script",
        default=None,
        help="Optional gallery barrier script path (missing script fails instead of skipping)",
    )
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
            if args.galeria_script:
                run_script_check(repo, "galeria-check", args.galeria_script, env, results, barrier=True)
    finally:
        if shm_tmp:
            shutil.rmtree(shm_tmp, ignore_errors=True)

    summary = summarize_results(results)

    print(f"=== run-gates.py ({args.layer}) :: {repo} ===")
    for r in results:
        extra = ""
        if r["status"] == "PASS" and r["name"] in ("disk-space", "varredura-i18n", "diff-hex-audit"):
            extra = f"  [{r['detail']}]"
        elif r["status"] == "SKIP" and r["detail"]:
            extra = f"  [{r['detail']}]"
        print(f"[{r['status']:4s}] {r['name']:<26s} ({r['duration_s']:>5.2f}s){extra}")
        if r["status"] in ("FAIL", "WARN") and r["detail"]:
            for line in r["detail"].splitlines():
                print(f"       {line}")
    print(summary["summary_line"])

    if args.json_out:
        out_path = Path(args.json_out)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps({
            "repo": str(repo),
            "layer": args.layer,
            "host": platform.node(),
            "system": platform.system(),
            "tmpdir_used": env["TMPDIR"],
            "summary": {
                "pass": summary["pass"],
                "warn": summary["warn"],
                "skip": summary["skip"],
                "fail": summary["fail"],
                "skipped": summary["skipped"],
                "barrier_failures": summary["barrier_failures"],
            },
            "results": results,
        }, indent=2) + "\n")

    return summary["returncode"]


if __name__ == "__main__":
    sys.exit(main())
