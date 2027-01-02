#!/usr/bin/env python3
"""Audita cores soltas APENAS nas linhas adicionadas (+) do diff de um PR.

Escopo:
  - Analisa exclusivamente linhas novas (+) em arquivos .c/.h/.inc sob src/
    no diff contra --base (por padrao origin/integracao/2.1).
  - Nunca falha por linhas pre-existentes nao tocadas pelo diff (permite
    convivencia com lotes antigos ainda nao migrados).
  - Uma linha removida compensa uma adicao de mesmo conteudo no mesmo arquivo,
    normalizando whitespace com " ".join(linha.split()). Isso tolera movimentos
    e reindentacao; cada remocao compensa apenas uma adicao.
  - Exclui: src/vendor/, src/nv_tokens.h e src/idioma_*.h (gerados), e
    qualquer arquivo fora de src/ (como tests/).

Regras acusadas em linhas adicionadas (+):
  1) raw-hex: #RRGGBB[AA] ou 0x... (6 a 8 digitos) em chamada/nome de cor
     ou corpo de funcao // [mestre:ID]. Respeita constantes nao-cor,
     mascaras bitwise, excecoes do gradiente do logo e mencoes em prosa.
  2) hex-div-255: canal montado como 0x../255 ou 0x../255.0f fora de strings.
  3) loose-rgb-floats: chamada gfx_cor/gfx_anel/gfx_vidro_ou_solido passando
     tres numeros soltos em (r, g, b) em vez de tokens NV_* (excecao neutra
     documentada: preto puro (0, 0, 0) e branco puro (1, 1, 1) para veus/aros).

Uso:
  python3 -I tools/tokens/check-diff-cores.py --base origin/integracao/2.1
"""
import argparse
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

SOURCE_EXTS = (".c", ".h", ".inc")

HEX_RE = re.compile(
    r"(?<![A-Za-z0-9_])(?:0[xX][0-9a-fA-F]{6,8}[uU]?|#[0-9a-fA-F]{6}(?:[0-9a-fA-F]{2})?)(?![A-Za-z0-9_])"
)
HEX_DIV_255_RE = re.compile(
    r"(?<![A-Za-z0-9_])0[xX][0-9a-fA-F]{1,8}[uU]?\s*/\s*255(?:\.0*[fF]?)?(?![A-Za-z0-9_])"
)
DEFINE_RE = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)\b")
CSS_UNIT_RE = re.compile(r"\b\d+(?:\.\d+)?(?:px|pt|em|rem|vh|vw)\b", re.IGNORECASE)
WORD_RE = re.compile(r"[^\W\d_]{2,}", re.UNICODE)
PROSE_PREFIX_WORD_RE = re.compile(r"[^\W\d_]{2,}\s+$", re.UNICODE)

SIMPLE_NUM_RE = re.compile(r"^(?:\d+(?:\.\d*)?|\.\d+)[fF]?$")
DIV_255_NUM_RE = re.compile(
    r"^(?:0[xX][0-9a-fA-F]+[uU]?|\d+(?:\.\d*)?|\.\d+)[fF]?\s*/\s*255(?:\.0*[fF]?)?$"
)

GFX_COLOR_FUNCS = {
    "gfx_cor": (6, 2),
    "gfx_anel": (7, 3),
    "gfx_vidro_ou_solido": (8, 4),
}
GFX_CALL_RE = re.compile(r"\b(gfx_cor|gfx_anel|gfx_vidro_ou_solido)\s*\(")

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

NON_COLOR_DEFINE_ALLOWLIST = {
    ("src/epg.c", "EPGX_MAGIA"),
    ("src/catalogo.c", "CACHE_MAGIA"),
    ("src/catalogo.c", "CACHE_MAGIA_RLE"),
    ("src/guia.c", "GC_MAGIA"),
}

NON_COLOR_HEX = {
    "000000FF", "0000FF00", "00FF0000", "FF000000",
    "00FFFFFF", "FFFFFFFF", "7FFFFFFF", "80000000", "0000FFFF", "FFFF0000",
    "10FFFF", "00004000",
}
COLOR_WORDS = {
    "cor", "cores", "color", "colour", "bg", "fg", "tint", "tinta", "stroke",
    "borda", "fill", "fundo", "accent", "acento", "glass", "vidro", "solid",
    "solido", "rgba", "rgb", "argb", "paleta", "grad", "shadow", "sombra",
    "glow", "brilho", "rim", "aro",
}
IDENTIFIER_RE = re.compile(r"\b[A-Za-z_]\w*\b")
IDENTIFIER_PART_RE = re.compile(
    r"_+|(?<=[a-z0-9])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])|(?<=[A-Za-z])(?=\d)"
)
COLOR_CALL_TOKEN_RE = re.compile(
    r"\b(?:gfx_\w+|GFX_TOK_\w+|(?i:nv_?cor\w*|cor_\w+|rgba?|argb))\s*\(|[()]"
)
C_QUOTED_RE = re.compile(r""""(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""", re.DOTALL)
MESTRE_ANNOTATION_RE = re.compile(r"^\s*//\s*\[mestre:[^\s\]]+\]")
FUNCTION_SIGNATURE_RE = re.compile(r"\s*(?:[A-Za-z_]\w*[\s*]+)+[A-Za-z_]\w*\s*\(")
FUNCTION_BODY_RE = re.compile(r"\s*\{")
BRACE_RE = re.compile(r"[{}]")
BITWISE_LEFT_RE = re.compile(r"(?:&=|\|=|\^=|<<=?|>>=?|[~^]|(?<!&)&|(?<!\|)\|)$")
BITWISE_RIGHT_RE = re.compile(r"(?:<<|>>|\^|&(?!&)|\|(?!\|))")
CALL_BEFORE_PAREN_RE = re.compile(r"(?:\b(?!return\b)[A-Za-z_]\w*|[)\]])\s*\($")
C_CAST_RE = re.compile(r"\(\s*(?:(?:un)?signed\s+)?(?:unsigned|signed|long|short|char|int|u?int\d+_t)\s*\)$")


def is_checked_path(rel):
    if not rel.startswith("src/") or not rel.endswith(SOURCE_EXTS):
        return False
    if rel.startswith("src/vendor/"):
        return False
    if rel == "src/nv_tokens.h":
        return False
    if rel.startswith("src/idioma_") and rel.endswith(".h") and "/" not in rel[4:]:
        return False
    return True


def decode_git_path(raw):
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


def parse_added_lines(diff_text):
    additions = defaultdict(list)
    removals = defaultdict(Counter)
    cur_file = None
    new_line = None
    for line in diff_text.splitlines():
        if line.startswith("diff --git "):
            cur_file = None
            new_line = None
            continue
        if new_line is None and line.startswith("+++ "):
            if line == "+++ /dev/null":
                cur_file = None
            else:
                path = decode_git_path(line[4:].rstrip("\t"))
                cur_file = path[2:] if path.startswith("b/") else path
            new_line = None
            continue
        if cur_file is None:
            continue
        if line.startswith("@@ "):
            m = re.search(r"\+(\d+)(?:,(\d+))?", line)
            new_line = int(m.group(1)) if m else None
            continue
        if new_line is None:
            continue
        if line.startswith("+"):
            additions[cur_file].append((new_line, " ".join(line[1:].split())))
            new_line += 1
        elif line.startswith("-"):
            removals[cur_file][" ".join(line[1:].split())] += 1
        elif line.startswith(" "):
            new_line += 1

    added = {}
    for rel, lines in additions.items():
        remaining = removals[rel]
        added[rel] = set()
        for lineno, normalized in lines:
            if remaining[normalized] > 0:
                remaining[normalized] -= 1
            else:
                added[rel].add(lineno)
    return added


def strip_c_comments(line, in_block_comment):
    out = []
    i = 0
    n = len(line)
    in_str = None
    while i < n:
        ch = line[i]
        nxt = line[i + 1] if i + 1 < n else ""
        if in_block_comment:
            if ch == "*" and nxt == "/":
                out.append("  ")
                in_block_comment = False
                i += 2
            else:
                out.append(" ")
                i += 1
            continue
        if in_str:
            out.append(ch)
            if ch == "\\" and i + 1 < n:
                out.append(nxt)
                i += 2
                continue
            if ch == in_str:
                in_str = None
            i += 1
            continue
        if ch in ('"', "'"):
            in_str = ch
            out.append(ch)
            i += 1
            continue
        if ch == "/" and nxt == "/":
            out.append(" " * (n - i))
            break
        if ch == "/" and nxt == "*":
            out.append("  ")
            in_block_comment = True
            i += 2
            continue
        out.append(ch)
        i += 1
    return "".join(out), in_block_comment


def enclosing_string_literal(cleaned, start, end):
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


def is_bitwise_mask_use(code, start, end):
    before = code[:start].rstrip()
    after = code[end:].lstrip()
    while True:
        cast_start = before.rfind("(")
        if cast_start >= 0 and C_CAST_RE.fullmatch(before, cast_start):
            before = before[:cast_start].rstrip()
        elif before.endswith("(") and after.startswith(")") and not CALL_BEFORE_PAREN_RE.search(before):
            before = before[:-1].rstrip()
            after = after[1:].lstrip()
        else:
            break
    return BITWISE_LEFT_RE.search(before, max(0, len(before) - 3)) is not None or BITWISE_RIGHT_RE.match(after) is not None


def has_color_identifier(code):
    return any(
        word.lower() in COLOR_WORDS
        for identifier in IDENTIFIER_RE.findall(code)
        for word in IDENTIFIER_PART_RE.split(identifier)
    )


def color_call_spans(code):
    depth = 0
    color_depth = None
    for token in COLOR_CALL_TOKEN_RE.finditer(code):
        if token[0] == ")":
            depth -= 1
            if depth == color_depth:
                yield start, token.start()
                color_depth = None
        else:
            if token[0] != "(" and color_depth is None:
                start = token.end()
                color_depth = depth
            depth += 1


def mestre_body_spans(code, signature_starts):
    for signature_start in signature_starts:
        signature = FUNCTION_SIGNATURE_RE.match(code, signature_start)
        if signature is None:
            continue
        _, end_params = split_call_args(code, signature.end() - 1)
        if end_params < 0:
            continue
        body = FUNCTION_BODY_RE.match(code, end_params + 1)
        if body is None:
            continue
        depth = 1
        for brace in BRACE_RE.finditer(code, body.end()):
            depth += 1 if brace[0] == "{" else -1
            if depth == 0:
                yield body.end(), brace.start()
                break


def is_prose_hex_mention(cleaned, start, end, tok):
    if not tok.startswith("#"):
        return False
    found = enclosing_string_literal(cleaned, start, end)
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


def parse_loose_color_float(expr):
    s = expr.strip()
    while s.startswith("(") and s.endswith(")"):
        depth = 0
        balanced = True
        for idx, ch in enumerate(s):
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0 and idx + 1 < len(s):
                    balanced = False
                    break
        if not balanced or depth != 0:
            break
        s = s[1:-1].strip()
    if SIMPLE_NUM_RE.match(s):
        return float(s.rstrip("fF"))
    if DIV_255_NUM_RE.match(s):
        num_part = s.split("/", 1)[0].strip().rstrip("uUfF")
        val = int(num_part, 16) if num_part.lower().startswith("0x") else float(num_part)
        return val / 255.0
    return None


def split_call_args(text, open_paren_pos):
    """Extrai argumentos de chamada balanceada a partir do '(' em open_paren_pos."""
    n = len(text)
    i = open_paren_pos + 1
    depth_p = 1
    depth_b = 0
    depth_k = 0
    in_str = None
    args = []
    arg_start = i
    while i < n:
        ch = text[i]
        if in_str:
            if ch == "\\" and i + 1 < n:
                i += 2
                continue
            if ch == in_str:
                in_str = None
            i += 1
            continue
        if ch in ('"', "'"):
            in_str = ch
            i += 1
            continue
        if ch == "(":
            depth_p += 1
        elif ch == ")":
            depth_p -= 1
            if depth_p == 0:
                args.append((arg_start, i, text[arg_start:i]))
                return args, i
        elif ch == "{":
            depth_b += 1
        elif ch == "}":
            if depth_b > 0:
                depth_b -= 1
        elif ch == "[":
            depth_k += 1
        elif ch == "]":
            if depth_k > 0:
                depth_k -= 1
        elif ch == "," and depth_p == 1 and depth_b == 0 and depth_k == 0:
            args.append((arg_start, i, text[arg_start:i]))
            arg_start = i + 1
        i += 1
    return None, -1


def offset_to_lineno(line_starts, offset):
    lo, hi = 0, len(line_starts) - 1
    while lo <= hi:
        mid = (lo + hi) // 2
        if line_starts[mid] <= offset:
            lo = mid + 1
        else:
            hi = mid - 1
    return hi + 1


def scan_source_text(rel, text, added_lines):
    findings = []
    raw_lines = text.splitlines()
    cleaned_lines = []
    line_starts = []
    signature_starts = []
    in_block = False
    pos = 0
    for body in raw_lines:
        if not in_block and MESTRE_ANNOTATION_RE.match(body):
            signature_starts.append(pos + len(body) + 1)
        cleaned, in_block = strip_c_comments(body, in_block)
        cleaned_lines.append(cleaned)
        line_starts.append(pos)
        pos += len(body) + 1

    joined = "\n".join(cleaned_lines)

    # Mantem offsets das linhas e descarta codigo aparente dentro de strings/chars.
    code = C_QUOTED_RE.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), joined)
    code_lines = code.split("\n")
    color_spans = None
    for lineno, (cleaned, code_line, offset) in enumerate(zip(cleaned_lines, code_lines, line_starts), 1):
        if added_lines is not None and lineno not in added_lines:
            continue
        stripped = cleaned.lstrip()
        if not stripped or stripped.startswith("#include"):
            continue
        define = DEFINE_RE.match(stripped)
        if define and (rel, define.group(1)) in NON_COLOR_DEFINE_ALLOWLIST:
            continue
        for m in HEX_RE.finditer(cleaned):
            tok = m[0]
            if tok.startswith("#"):
                if tok[1:].upper() in LOGO_GRADIENT_EXCEPTIONS:
                    continue
                if is_prose_hex_mention(cleaned, m.start(), m.end(), tok):
                    continue
            else:
                norm = tok[2:].upper().removesuffix("U")
                if norm in NON_COLOR_HEX or norm in LOGO_GRADIENT_EXCEPTIONS:
                    continue
                if code_line[m.start():m.end()] != tok:
                    continue
                start_offset = offset + m.start()
                if color_spans is None:
                    color_spans = list(color_call_spans(code)) + list(mestre_body_spans(code, signature_starts))
                if not has_color_identifier(code_line) and not any(
                    start <= start_offset < end for start, end in color_spans
                ):
                    continue
                if is_bitwise_mask_use(code, start_offset, offset + m.end()):
                    continue
            findings.append(f"{rel}:{lineno} [raw-hex] {tok} -> {stripped[:100]}")
        for m in HEX_DIV_255_RE.finditer(code_line):
            findings.append(f"{rel}:{lineno} [hex-div-255] {m[0]} -> {stripped[:100]}")

    for m in GFX_CALL_RE.finditer(joined):
        func = m.group(1)
        open_pos = m.end() - 1
        call_lineno = offset_to_lineno(line_starts, m.start())
        # Ignora chamadas dentro de string literal.
        line_start_off = line_starts[call_lineno - 1]
        rel_s = m.start() - line_start_off
        rel_e = rel_s + len(func)
        if enclosing_string_literal(cleaned_lines[call_lineno - 1], rel_s, rel_e) is not None:
            continue
        args, _ = split_call_args(joined, open_pos)
        if args is None:
            continue
        expected_n, rgb_idx = GFX_COLOR_FUNCS[func]
        if len(args) != expected_n:
            continue
        rgb_args = args[rgb_idx:rgb_idx + 3]
        rgb_lines = set()
        for a_start, a_end, expr in rgb_args:
            first = a_start + len(expr) - len(expr.lstrip())
            last = a_end - (len(expr) - len(expr.rstrip())) - 1
            l0 = offset_to_lineno(line_starts, first)
            l1 = offset_to_lineno(line_starts, max(first, last))
            rgb_lines.update(range(l0, l1 + 1))
        if added_lines is not None and not (rgb_lines & added_lines):
            continue
        parsed = [parse_loose_color_float(expr) for _, _, expr in rgb_args]
        if any(v is None for v in parsed):
            continue
        vr, vg, vb = parsed
        if (vr == 0.0 and vg == 0.0 and vb == 0.0) or (vr == 1.0 and vg == 1.0 and vb == 1.0):
            continue
        report_line = min(rgb_lines & added_lines) if added_lines is not None else min(rgb_lines)
        rgb_preview = ", ".join(expr.strip() for _, _, expr in rgb_args)
        findings.append(
            f"{rel}:{report_line} [loose-rgb-floats] {func}(..., {rgb_preview}, ...) -> use NV_* de src/nv_tokens.h"
        )

    return findings


def resolve_base(repo, base_ref, head_ref=None):
    mb = subprocess.run(
        ["git", "-C", str(repo), "merge-base", base_ref, head_ref or "HEAD"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if mb.returncode == 0 and mb.stdout.strip():
        return mb.stdout.strip(), None
    rev = subprocess.run(
        ["git", "-C", str(repo), "rev-parse", "--verify", f"{base_ref}^{{commit}}"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if rev.returncode == 0 and rev.stdout.strip():
        return rev.stdout.strip(), None
    err = mb.stderr.strip() or rev.stderr.strip() or f"base ref invalida: {base_ref}"
    return None, err


def read_postimage(repo, rel, head_ref):
    if head_ref:
        proc = subprocess.run(
            ["git", "-C", str(repo), "show", f"{head_ref}:{rel}"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        if proc.returncode != 0:
            return None
        return proc.stdout.decode("utf-8", errors="replace")
    p = repo / rel
    if not p.is_file():
        return None
    return p.read_text(encoding="utf-8", errors="replace")


def main():
    parser = argparse.ArgumentParser(
        description="Valida que linhas adicionadas (+) no diff de src/ nao introduzem cores soltas."
    )
    parser.add_argument("--repo", default=".", help="Caminho do repositorio git")
    parser.add_argument("--base", default="origin/integracao/2.1", help="Ref base para o diff")
    parser.add_argument("--head", default=None, help="Ref alvo opcional (padrao: working tree)")
    args = parser.parse_args()

    repo = Path(args.repo).resolve()
    base_rev, err = resolve_base(repo, args.base, args.head)
    if not base_rev:
        print(f"check-diff-cores: ERRO ao resolver base '{args.base}': {err}", file=sys.stderr)
        return 2

    diff_cmd = [
        "git", "-c", "diff.suppressblankempty=false", "-C", str(repo),
        "diff", "--unified=0", "--src-prefix=a/", "--dst-prefix=b/",
        "--no-color", "--no-ext-diff", base_rev,
    ]
    if args.head:
        diff_cmd.append(args.head)
    diff_cmd += ["--", "src/"]

    diff = subprocess.run(diff_cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if diff.returncode != 0:
        print(f"check-diff-cores: ERRO git diff rc={diff.returncode}: {diff.stderr.strip()}", file=sys.stderr)
        return 2

    findings = []
    for rel, added_lines in sorted(parse_added_lines(diff.stdout).items()):
        if not added_lines or not is_checked_path(rel):
            continue
        text = read_postimage(repo, rel, args.head)
        if text is None:
            continue
        findings.extend(scan_source_text(rel, text, added_lines))

    if not args.head:
        untracked = subprocess.run(
            ["git", "-C", str(repo), "ls-files", "-z", "--others", "--exclude-standard", "--", "src/"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        if untracked.returncode != 0:
            msg = untracked.stderr.decode("utf-8", errors="replace").strip()
            print(f"check-diff-cores: ERRO git ls-files rc={untracked.returncode}: {msg}", file=sys.stderr)
            return 2
        for raw_rel in untracked.stdout.split(b"\0"):
            if not raw_rel:
                continue
            rel = os.fsdecode(raw_rel)
            if not is_checked_path(rel):
                continue
            text = read_postimage(repo, rel, None)
            if text is None:
                continue
            findings.extend(scan_source_text(rel, text, None))

    if findings:
        for item in findings:
            print(item)
        print(
            f"check-diff-cores: FAIL ({len(findings)} violacao(oes) em linhas adicionadas; "
            f"use tokens NV_* de src/nv_tokens.h; base={base_rev[:9]})"
        )
        return 1

    print(f"check-diff-cores: PASS (0 violacoes em linhas adicionadas; base={base_rev[:9]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
