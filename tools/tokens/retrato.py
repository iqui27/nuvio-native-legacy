#!/usr/bin/env python3
"""Placar read-only do uso de tokens, cores soltas e mestres no codigo C (TV).

Implementa o retrato descrito na secao 0 de docs/plans/build-final/PLANO-MATERIAIS-UI.md:
- Total de tokens em src/nv_tokens.h, usados em src/, mortos (sem apagar!) e NV_C_GLASS* mortos;
- Contagem de arquivos .c que incluem nv_tokens.h vs total;
- Chamadas gfx_cor/gfx_anel/gfx_vidro_ou_solido com NV_* vs 3 numeros soltos;
- Linhas com / 255(.0f) e hexadecimais 6-8 digitos sem NV_ (separando provavel cor vs nao-cor);
- IDs de mestre citados (// [mestre:ID]) vs tools/tokens/mestres.json ou DESIGN.md;
- Verificacao de md5 da lib em tools/tokens/pencil-vars.json;
- Quebra por arquivo de TV (cores via token vs soltas).

Placar informativo: nunca modifica arquivos e sempre retorna 0 em execucao valida.
"""
import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT_DEFAULT = Path(__file__).resolve().parents[2]

TOKEN_DEF_RE = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+(NV_[A-Z0-9_]+)[ \t]+([^\n/]+?)(?:[ \t]*//.*)?$",
    re.MULTILINE,
)
TOKEN_USE_RE = re.compile(r"\b(NV_[A-Z0-9_]+)\b")
INCLUDE_TOKENS_RE = re.compile(r'^\s*#\s*include\s*["<]nv_tokens\.h[">]', re.MULTILINE)
CALL_RE = re.compile(r"\b(gfx_cor|gfx_anel|gfx_vidro_ou_solido)\s*\(")
CALL_RGB_IDX = {
    "gfx_cor": (2, 3, 4),
    "gfx_anel": (3, 4, 5),
    "gfx_vidro_ou_solido": (4, 5, 6),
}
NUM_LITERAL_RE = re.compile(r"^[+-]?(?:\d+(?:\.\d*)?|\.\d+)[fFuUlL]*$")
DIV255_RE = re.compile(r"/\s*255(?:\.0f?)?\b")
HEX_DIV255_RE = re.compile(r"0x[0-9a-fA-F]{1,8}u?\)?\s*/\s*255(?:\.0f?)?\b")
HEX_RE = re.compile(r"(?<![A-Za-z0-9_])(?:0x[0-9a-fA-F]{6,8}u?|#[0-9a-fA-F]{6,8})(?![A-Za-z0-9_])")
MESTRE_MARKER_RE = re.compile(r"//\s*\[mestre:([A-Za-z0-9_-]+)\]")
FUNC_SIG_RE = re.compile(r"^\s*(?:static\s+|inline\s+|extern\s+)*[A-Za-z_][A-Za-z0-9_\s\*]*\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
DESIGN_VAR_RE = re.compile(r"\$([a-z][a-z0-9-]{1,})")
DESIGN_HEX_RE = re.compile(r"#([0-9a-fA-F]{6}(?:[0-9a-fA-F]{2})?)\b")

DEAD_PREFIX_GROUPS = (
    "NV_C_AC",
    "NV_C_V3",
    "NV_C_EO",
    "NV_C_ADDON",
    "NV_C_GLASS",
    "NV_C_CTA",
    "NV_C_FLOW00",
)

PURE_BITMASK_HEX = frozenset({
    "00000000", "00000001", "000000FF", "0000FF00", "00FF0000", "FF000000",
    "00FFFFFF", "FFFFFF00", "FFFFFFFF", "7FFFFFFF", "80000000",
    "0000FFFF", "FFFF0000", "3FFFFFFF", "40000000", "0010FFFF", "10FFFF",
})
NON_COLOR_CTX_RE = re.compile(
    r"\b(?:MAGIA|MAGIC|BIT|FLAG|MASK|fnv|mix64|crc|hash|seed|cp\s*[<>!=]|UTF|unicode|VK_|GL_|SDL_)\b",
    re.IGNORECASE,
)

# Arquivos claramente nao-TV em src/*.c (ex.: layout de celular).
NON_TV_C_FILES = frozenset({"celbotao.c", "celular.c"})

# Lista base de mestres ativos citados no PLANO-MATERIAIS-UI.md (usada quando
# tools/tokens/mestres.json e DESIGN.md ainda nao estao presentes no checkout).
BASELINE_MESTRES = (
    {"id": "UNmlY", "nome": "Action Button"},
    {"id": "eCCIH", "nome": "Accent Pill"},
    {"id": "p6Ua7", "nome": "Glass Button"},
    {"id": "KMFGx", "nome": "Glass Chip"},
    {"id": "zIC2k", "nome": "Glass Panel"},
    {"id": "Q8Fl5S", "nome": "Glass Island"},
    {"id": "bz7Ot", "nome": "Glass Modal"},
    {"id": "EtWis", "nome": "Context Menu (EtWis)"},
    {"id": "g4E0T", "nome": "Context Menu (g4E0T)"},
    {"id": "RNN9V", "nome": "Context Menu (RNN9V)"},
    {"id": "a0u0P", "nome": "Toggle"},
    {"id": "l7Y61", "nome": "Island Capsule (l7Y61)"},
    {"id": "sJWmY", "nome": "Island Capsule (sJWmY)"},
    {"id": "RPskZ", "nome": "Capsula (RPskZ)"},
)
PROHIBITED_MESTRES = frozenset({"n3MxIM"})
MD5_KEYS = ("lib_md5", "md5", "source_md5", "pencil_md5", "libMd5", "_lib_md5")
COMMENT_OR_STR_RE = re.compile(
    r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/',
    re.DOTALL,
)


def _comment_repl(match):
    s = match.group(0)
    if s[0] in ('"', "'"):
        return s
    if s.startswith("/*"):
        return ("\n" * s.count("\n")) + " "
    return ""


def strip_c_comments(text):
    """Remove comentarios C (// e /* */) preservando quebras de linha e strings."""
    return COMMENT_OR_STR_RE.sub(_comment_repl, text)


def split_call_args(text, start_idx):
    """Divide os argumentos de uma chamada C a partir do indice logo apos '('."""
    args = []
    cur = []
    depth_p = 1
    depth_b = 0
    i = start_idx
    n = len(text)
    quote = None
    while i < n and depth_p > 0:
        ch = text[i]
        if quote:
            cur.append(ch)
            if ch == "\\" and i + 1 < n:
                cur.append(text[i + 1])
                i += 2
                continue
            if ch == quote:
                quote = None
            i += 1
            continue
        if ch in ('"', "'"):
            quote = ch
            cur.append(ch)
        elif ch == "(":
            depth_p += 1
            cur.append(ch)
        elif ch == ")":
            depth_p -= 1
            if depth_p == 0:
                args.append("".join(cur).strip())
                break
            cur.append(ch)
        elif ch == "{":
            depth_b += 1
            cur.append(ch)
        elif ch == "}":
            depth_b = max(0, depth_b - 1)
            cur.append(ch)
        elif ch == "," and depth_p == 1 and depth_b == 0:
            args.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
        i += 1
    return args if depth_p == 0 else None


def classify_hex_line(code_line):
    """Classifica uma linha de codigo (sem comentarios) com hex 6-8 digitos sem NV_.

    Retorna 'color', 'non_color' ou None (quando nao ha literal hex relevante).
    """
    if "NV_" in code_line:
        return None
    matches = list(HEX_RE.finditer(code_line))
    if not matches:
        return None
    for m in matches:
        tok = m.group(0)
        if tok.startswith("#"):
            return "color"
        norm = tok[2:].rstrip("uU").upper()
        if norm in PURE_BITMASK_HEX:
            continue
        if NON_COLOR_CTX_RE.search(code_line):
            continue
        before = code_line[:m.start()].rstrip()
        after = code_line[m.end():].lstrip()
        if (
            (before.endswith(("&", "|", "^", "<<", ">>")) and not before.endswith(("&&", "||")))
            or (after.startswith(("&", "|", "^", "<<", ">>")) and not after.startswith(("&&", "||")))
        ):
            continue
        return "color"
    return "non_color"


def parse_nv_tokens(tokens_path):
    """Le tokens #define NV_* e cores hexadecimais de src/nv_tokens.h."""
    if not tokens_path.is_file():
        return [], set()
    text = tokens_path.read_text(encoding="utf-8", errors="replace")
    tokens = []
    hex_values = set()
    for m in TOKEN_DEF_RE.finditer(text):
        name = m.group(1)
        if name == "NV_TOKENS_H":
            continue
        val = m.group(2).strip()
        tokens.append(name)
        hm = re.match(r"^0x([0-9a-fA-F]{6,8})u?$", val)
        if hm:
            h = hm.group(1).upper()
            hex_values.add(h)
            if len(h) == 8 and h.endswith("FF"):
                hex_values.add(h[:6])
    return tokens, hex_values


def inspect_pencil_vars(json_path):
    """Verifica tools/tokens/pencil-vars.json e se registra md5 da lib."""
    info = {
        "existe": json_path.is_file(),
        "caminho": str(json_path),
        "total_variaveis": 0,
        "registra_md5": False,
        "lib_md5": None,
        "variaveis": set(),
    }
    if not json_path.is_file():
        return info
    try:
        data = json.loads(json_path.read_text(encoding="utf-8", errors="replace"))
    except Exception:
        return info
    if not isinstance(data, dict):
        return info

    meta_candidates = [data]
    for meta_key in ("_meta", "meta", "metadata"):
        if isinstance(data.get(meta_key), dict):
            meta_candidates.append(data[meta_key])

    for container in meta_candidates:
        for key in MD5_KEYS:
            val = container.get(key)
            if isinstance(val, str) and val.strip():
                info["registra_md5"] = True
                info["lib_md5"] = val.strip()
                break
        if info["registra_md5"]:
            break

    vars_source = data.get("variables") if isinstance(data.get("variables"), dict) else data
    var_names = {
        k for k, v in vars_source.items()
        if isinstance(v, dict) and "type" in v and "value" in v
    }
    info["total_variaveis"] = len(var_names)
    info["variaveis"] = var_names
    return info


def load_mestres_registry(repo, mestres_arg=None, design_arg=None):
    """Carrega o registro de mestres de mestres.json, DESIGN.md ou lista base do plano."""
    mestres_path = Path(mestres_arg) if mestres_arg else (repo / "tools/tokens/mestres.json")
    if mestres_path.is_file():
        try:
            raw = json.loads(mestres_path.read_text(encoding="utf-8", errors="replace"))
            entries = []
            if isinstance(raw, list):
                entries = [e for e in raw if isinstance(e, dict) and e.get("id")]
            elif isinstance(raw, dict):
                if isinstance(raw.get("mestres"), list):
                    entries = [e for e in raw["mestres"] if isinstance(e, dict) and e.get("id")]
                else:
                    for mid, val in raw.items():
                        if isinstance(val, dict):
                            item = dict(val)
                            item.setdefault("id", mid)
                            entries.append(item)
            if entries:
                return {
                    "fonte": str(mestres_path.relative_to(repo)) if mestres_path.is_relative_to(repo) else str(mestres_path),
                    "mestres": entries,
                }
        except Exception:
            pass

    design_path = Path(design_arg) if design_arg else (repo / "DESIGN.md")
    if design_path.is_file():
        text = design_path.read_text(encoding="utf-8", errors="replace")
        found_ids = []
        seen = set()
        for m in re.finditer(r"`([A-Za-z0-9]{5,6})`", text):
            mid = m.group(1)
            if mid in PROHIBITED_MESTRES or mid in seen:
                continue
            if any(c.isupper() for c in mid) and any(c.islower() or c.isdigit() for c in mid):
                seen.add(mid)
                found_ids.append({"id": mid, "nome": mid})
        if found_ids:
            return {
                "fonte": str(design_path.relative_to(repo)) if design_path.is_relative_to(repo) else str(design_path),
                "mestres": found_ids,
            }

    return {
        "fonte": "baseline-plano (mestres.json e DESIGN.md ausentes)",
        "mestres": [dict(m) for m in BASELINE_MESTRES],
    }


def inspect_design_md(repo, design_arg, pencil_vars, header_hex_values):
    """Confere variaveis $... e cores hex do DESIGN.md contra JSON e nv_tokens.h."""
    design_path = Path(design_arg) if design_arg else (repo / "DESIGN.md")
    if not design_path.is_file():
        return {
            "existe": False,
            "caminho": str(design_path),
            "vars_citadas": 0,
            "vars_no_json": 0,
            "vars_faltando": [],
            "hex_citados": 0,
            "hex_no_header": 0,
            "hex_faltando": [],
        }
    text = design_path.read_text(encoding="utf-8", errors="replace")
    vars_cited = sorted(set(DESIGN_VAR_RE.findall(text)))
    vars_missing = [v for v in vars_cited if v not in pencil_vars]
    hex_cited = sorted({h.upper() for h in DESIGN_HEX_RE.findall(text)})
    hex_missing = []
    for h in hex_cited:
        h8 = h + "FF" if len(h) == 6 else h
        if h not in header_hex_values and h8 not in header_hex_values:
            hex_missing.append("#" + h)
    return {
        "existe": True,
        "caminho": str(design_path),
        "vars_citadas": len(vars_cited),
        "vars_no_json": len(vars_cited) - len(vars_missing),
        "vars_faltando": vars_missing,
        "hex_citados": len(hex_cited),
        "hex_no_header": len(hex_cited) - len(hex_missing),
        "hex_faltando": hex_missing,
    }


def collect_report(repo, mestres_arg=None, design_arg=None):
    repo = Path(repo).resolve()
    src_dir = repo / "src"
    tokens_path = src_dir / "nv_tokens.h"
    pencil_path = repo / "tools/tokens/pencil-vars.json"

    all_tokens, header_hex_values = parse_nv_tokens(tokens_path)
    token_set = set(all_tokens)
    used_tokens = set()

    top_c_files = sorted(src_dir.glob("*.c")) if src_dir.is_dir() else []
    all_src_files = (
        sorted(
            p for p in src_dir.rglob("*")
            if p.is_file() and p.suffix in (".c", ".h", ".inc") and "vendor" not in p.parts
        )
        if src_dir.is_dir()
        else []
    )

    c_include_direct = []
    h_include_direct = []
    src_mentions_header = 0

    mestre_markers = []
    prohibited_hits = []
    stripped_cache = {}

    for path in all_src_files:
        if path == tokens_path:
            continue
        raw = path.read_text(encoding="utf-8", errors="replace")
        rel = path.relative_to(repo).as_posix()
        if "nv_tokens.h" in raw:
            src_mentions_header += 1
        has_inc = bool(INCLUDE_TOKENS_RE.search(raw))
        is_top_c = path.parent == src_dir and path.suffix == ".c"
        if has_inc:
            if is_top_c:
                c_include_direct.append(rel)
            else:
                h_include_direct.append(rel)

        if is_top_c or "NV_" in raw:
            code = strip_c_comments(raw)
            if is_top_c:
                stripped_cache[path] = code
            if "NV_" in code:
                for tok in TOKEN_USE_RE.findall(code):
                    if tok in token_set:
                        used_tokens.add(tok)

        lines = raw.splitlines()
        for idx, line in enumerate(lines, 1):
            for pm in PROHIBITED_MESTRES:
                if pm in line:
                    prohibited_hits.append({"id": pm, "arquivo": rel, "linha": idx})
            mm = MESTRE_MARKER_RE.search(line)
            if mm:
                mid = mm.group(1)
                func_name = None
                for look in lines[idx:idx + 4]:
                    stripped = look.strip()
                    if not stripped or stripped.startswith("//"):
                        continue
                    fm = FUNC_SIG_RE.match(look)
                    if fm:
                        func_name = fm.group(1)
                    break
                mestre_markers.append({
                    "id": mid,
                    "arquivo": rel,
                    "linha": idx,
                    "funcao": func_name,
                })

    dead_tokens = sorted(token_set - used_tokens)
    dead_glass = [t for t in dead_tokens if t.startswith("NV_C_GLASS")]
    dead_by_prefix = collections.OrderedDict((p + "*", 0) for p in DEAD_PREFIX_GROUPS)
    dead_by_prefix["resto"] = 0
    for tok in dead_tokens:
        placed = False
        for pref in DEAD_PREFIX_GROUPS:
            if tok.startswith(pref):
                dead_by_prefix[pref + "*"] += 1
                placed = True
                break
        if not placed:
            dead_by_prefix["resto"] += 1

    # Metricas de chamadas de cor, /255 e hex em src/*.c
    calls_com_nv = 0
    calls_3num = 0
    calls_outras = 0
    div255_total = 0
    div255_hex = 0
    div255_sem_nv = 0
    div255_by_file = collections.Counter()
    hex_color_total = 0
    hex_non_color_total = 0

    markers_by_file = collections.defaultdict(list)
    for mk in mestre_markers:
        markers_by_file[mk["arquivo"]].append(mk["id"])

    tv_files = []
    c_inc_set = set(c_include_direct)

    for path in top_c_files:
        rel = path.relative_to(repo).as_posix()
        code = stripped_cache.get(path)
        if code is None:
            code = strip_c_comments(path.read_text(encoding="utf-8", errors="replace"))

        f_nv = 0
        f_3num = 0
        f_outras = 0
        for m in CALL_RE.finditer(code):
            prefix_ctx = code[max(0, m.start() - 16):m.start()]
            if re.search(r"\bvoid\s+$", prefix_ctx):
                continue
            fn = m.group(1)
            args = split_call_args(code, m.end())
            if not args:
                continue
            joined = ",".join(args)
            if "NV_" in joined:
                f_nv += 1
            elif len(args) > max(CALL_RGB_IDX[fn]) and all(
                NUM_LITERAL_RE.match(args[i]) for i in CALL_RGB_IDX[fn]
            ):
                f_3num += 1
            else:
                f_outras += 1

        calls_com_nv += f_nv
        calls_3num += f_3num
        calls_outras += f_outras

        f_div255 = 0
        f_hex_color = 0
        f_hex_non_color = 0
        for line in code.splitlines():
            if DIV255_RE.search(line):
                f_div255 += 1
                div255_total += 1
                div255_by_file[path.name] += 1
                if HEX_DIV255_RE.search(line):
                    div255_hex += 1
                if "NV_" not in line:
                    div255_sem_nv += 1
            hex_kind = classify_hex_line(line)
            if hex_kind == "color":
                f_hex_color += 1
                hex_color_total += 1
            elif hex_kind == "non_color":
                f_hex_non_color += 1
                hex_non_color_total += 1

        if path.name not in NON_TV_C_FILES:
            has_activity = (
                (f_nv + f_3num + f_outras + f_div255 + f_hex_color) > 0
                or rel in c_inc_set
                or rel in markers_by_file
            )
            if has_activity:
                tv_files.append({
                    "arquivo": rel,
                    "inclui_nv_tokens": rel in c_inc_set,
                    "com_token": f_nv,
                    "soltas_3num": f_3num,
                    "outras_chamadas": f_outras,
                    "div_255": f_div255,
                    "hex_cor": f_hex_color,
                    "soltas_total": f_3num + f_div255 + f_hex_color,
                    "mestres": sorted(set(markers_by_file.get(rel, []))),
                })

    tv_files.sort(key=lambda r: (-r["soltas_total"], -r["soltas_3num"], r["com_token"], r["arquivo"]))

    registry = load_mestres_registry(repo, mestres_arg=mestres_arg, design_arg=design_arg)
    reg_ids = {m["id"] for m in registry["mestres"]}
    found_ids = {mk["id"] for mk in mestre_markers}
    cited_expected = sorted(reg_ids & found_ids)
    missing_expected = [m for m in registry["mestres"] if m["id"] not in found_ids]
    extra_markers = [mk for mk in mestre_markers if mk["id"] not in reg_ids]

    pencil_info = inspect_pencil_vars(pencil_path)
    design_info = inspect_design_md(repo, design_arg, pencil_info["variaveis"], header_hex_values)

    total_tokens = len(all_tokens)
    used_count = len(used_tokens)
    used_pct = round(100.0 * used_count / total_tokens, 1) if total_tokens else 0.0
    c_total = len(top_c_files)
    c_inc_pct = round(100.0 * len(c_include_direct) / c_total, 1) if c_total else 0.0

    return {
        "repo": str(repo),
        "tokens": {
            "total": total_tokens,
            "usados": used_count,
            "usados_pct": used_pct,
            "mortos_total": len(dead_tokens),
            "mortos_glass_total": len(dead_glass),
            "mortos_glass": dead_glass,
            "mortos_por_prefixo": dict(dead_by_prefix),
            "mortos": dead_tokens,
        },
        "includes": {
            "c_total": c_total,
            "c_incluem_nv_tokens": len(c_include_direct),
            "c_incluem_pct": c_inc_pct,
            "h_incluem_nv_tokens": len(h_include_direct),
            "src_mencionam_nv_tokens": src_mentions_header,
            "arquivos_c": c_include_direct,
            "arquivos_h": h_include_direct,
        },
        "cores": {
            "chamadas_com_nv": calls_com_nv,
            "chamadas_3_numeros_soltos": calls_3num,
            "chamadas_outras": calls_outras,
            "chamadas_total": calls_com_nv + calls_3num + calls_outras,
            "linhas_div_255": div255_total,
            "linhas_div_255_hex": div255_hex,
            "linhas_div_255_sem_nv": div255_sem_nv,
            "div_255_piores": [
                {"arquivo": name, "linhas": count}
                for name, count in div255_by_file.most_common(10)
            ],
            "linhas_hex_sem_nv_total": hex_color_total + hex_non_color_total,
            "linhas_hex_sem_nv_cor": hex_color_total,
            "linhas_hex_sem_nv_nao_cor": hex_non_color_total,
        },
        "mestres": {
            "fonte": registry["fonte"],
            "registrados_total": len(registry["mestres"]),
            "citados_em_src": len(cited_expected),
            "citados_ids": cited_expected,
            "sem_marca_total": len(missing_expected),
            "sem_marca": missing_expected,
            "marcacoes_em_src": mestre_markers,
            "extras_nao_registrados": extra_markers,
            "proibidos_em_src": prohibited_hits,
        },
        "design_md": design_info,
        "pencil_vars": {
            "existe": pencil_info["existe"],
            "caminho": pencil_info["caminho"],
            "total_variaveis": pencil_info["total_variaveis"],
            "registra_md5": pencil_info["registra_md5"],
            "lib_md5": pencil_info["lib_md5"],
        },
        "arquivos_tv_total": len(tv_files),
        "arquivos_tv": tv_files,
    }


def format_human(report, top_n=20, show_all_files=False):
    tok = report["tokens"]
    inc = report["includes"]
    cor = report["cores"]
    mes = report["mestres"]
    des = report["design_md"]
    pvars = report["pencil_vars"]

    lines = [
        f"=== Retrato de Tokens & Materiais (TV) :: {report['repo']} ===",
        "",
        "## Resumo",
        f"| {'Pergunta':<62} | Medida |",
        f"|{'-' * 64}|--------|",
        f"| {'Tokens definidos em src/nv_tokens.h':<62} | {tok['total']} |",
        f"| {'Tokens usados fora do header':<62} | {tok['usados']} ({tok['usados_pct']:.1f}%). {tok['mortos_total']} mortos |",
        f"| {'Tokens NV_C_GLASS* mortos':<62} | {tok['mortos_glass_total']} |",
        f"| {'Arquivos .c que incluem nv_tokens.h (direto)':<62} | {inc['c_incluem_nv_tokens']} de {inc['c_total']} ({inc['c_incluem_pct']:.1f}%) (+{inc['h_incluem_nv_tokens']} headers; {inc['src_mencionam_nv_tokens']} mencoes em src/) |",
        f"| {'Chamadas gfx_cor/gfx_anel/gfx_vidro_ou_solido com NV_*':<62} | {cor['chamadas_com_nv']} |",
        f"| {'As mesmas chamadas com 3 numeros soltos':<62} | {cor['chamadas_3_numeros_soltos']} (outras expressoes: {cor['chamadas_outras']}) |",
        f"| {'Linhas com cor montada como / 255(.0f)':<62} | {cor['linhas_div_255']} (0x../255: {cor['linhas_div_255_hex']}; sem NV_: {cor['linhas_div_255_sem_nv']}) |",
        f"| {'Linhas com hex 6-8 digitos sem NV_ (cor vs nao-cor)':<62} | {cor['linhas_hex_sem_nv_total']} ({cor['linhas_hex_sem_nv_cor']} provavel cor, {cor['linhas_hex_sem_nv_nao_cor']} nao-cor) |",
        f"| {'IDs de mestre // [mestre:ID] citados em src/':<62} | {mes['citados_em_src']} de {mes['registrados_total']} ({mes['fonte']}) |",
    ]
    if des["existe"]:
        lines.append(
            f"| {'DESIGN.md x tokens: variaveis $... no JSON':<62} | {des['vars_no_json']} de {des['vars_citadas']} |"
        )
        lines.append(
            f"| {'DESIGN.md x tokens: hex no header':<62} | {des['hex_no_header']} de {des['hex_citados']} |"
        )
    else:
        lines.append(
            f"| {'DESIGN.md x tokens':<62} | indisponivel (DESIGN.md nao encontrado neste checkout) |"
        )
    md5_str = f"sim ({pvars['lib_md5']})" if pvars["registra_md5"] else "nao"
    if not pvars["existe"]:
        md5_str = "arquivo ausente"
    lines.append(
        f"| {'pencil-vars.json registra md5 da lib':<62} | {md5_str} ({pvars['total_variaveis']} vars) |"
    )

    if cor["div_255_piores"]:
        top_div = ", ".join(f"{item['arquivo']} {item['linhas']}" for item in cor["div_255_piores"][:6])
        lines += ["", f"Piores /255: {top_div}"]

    prefix_summary = ", ".join(f"{k} {v}" for k, v in tok["mortos_por_prefixo"].items() if v > 0)
    lines += [
        "",
        f"## Tokens mortos ({tok['mortos_total']} — somente relatorio, NAO apagados)",
        f"Distribuicao: {prefix_summary or 'nenhum'}",
    ]
    if tok["mortos_glass"]:
        lines.append(f"NV_C_GLASS* mortos ({tok['mortos_glass_total']}): " + ", ".join(tok["mortos_glass"]))
    if tok["mortos"]:
        lines.append("Lista completa:")
        for i in range(0, len(tok["mortos"]), 4):
            lines.append("  " + ", ".join(tok["mortos"][i:i + 4]))

    lines += [
        "",
        f"## Mestres sem marca // [mestre:ID] em src/ ({mes['sem_marca_total']} de {mes['registrados_total']})",
    ]
    if mes["sem_marca"]:
        for item in mes["sem_marca"]:
            nome = item.get("nome", item["id"])
            fn = f" -> {item['funcaoC']}" if item.get("funcaoC") else ""
            arq = f" ({item['arquivo']})" if item.get("arquivo") else ""
            lines.append(f"  - {item['id']}: {nome}{fn}{arq}")
    else:
        lines.append("  (todos os mestres registrados possuem marca em src/)")

    if mes["proibidos_em_src"]:
        lines.append("AVISO — IDs proibidos encontrados em src/:")
        for hit in mes["proibidos_em_src"]:
            lines.append(f"  - {hit['id']} em {hit['arquivo']}:{hit['linha']}")

    tv_list = report["arquivos_tv"]
    shown = tv_list if show_all_files else tv_list[:top_n]
    lines += [
        "",
        f"## Por arquivo de TV ({len(shown)} de {len(tv_list)} arquivos com atividade de cor/token)",
        f"{'Arquivo':<28} {'Inc':>3} {'NV_*':>5} {'3num':>5} {'/255':>5} {'HexC':>5} {'Soltas':>6}",
        "-" * 63,
    ]
    for row in shown:
        inc_flag = "sim" if row["inclui_nv_tokens"] else "nao"
        lines.append(
            f"{row['arquivo']:<28} {inc_flag:>3} {row['com_token']:>5} "
            f"{row['soltas_3num']:>5} {row['div_255']:>5} {row['hex_cor']:>5} {row['soltas_total']:>6}"
        )
    if not show_all_files and len(tv_list) > top_n:
        lines.append(f"... (+{len(tv_list) - top_n} arquivos; use --all-files ou --json para ver todos)")

    return "\n".join(lines) + "\n"


def main(argv=None):
    p = argparse.ArgumentParser(description="Placar read-only de tokens, cores e mestres (TV).")
    p.add_argument("--repo", default=str(ROOT_DEFAULT), help="Caminho do repositorio")
    p.add_argument("--json", action="store_true", dest="as_json", help="Imprime relatorio em JSON")
    p.add_argument("--design", default=None, help="Caminho opcional para DESIGN.md")
    p.add_argument("--mestres", default=None, help="Caminho opcional para mestres.json")
    p.add_argument("--top", type=int, default=20, help="Quantidade de arquivos de TV no resumo humano")
    p.add_argument("--all-files", action="store_true", help="Mostra todos os arquivos de TV no resumo humano")
    args = p.parse_args(argv)

    report = collect_report(args.repo, mestres_arg=args.mestres, design_arg=args.design)
    if args.as_json:
        print(json.dumps(report, indent=2, ensure_ascii=False))
    else:
        sys.stdout.write(format_human(report, top_n=max(1, args.top), show_all_files=args.all_files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
