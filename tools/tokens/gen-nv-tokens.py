#!/usr/bin/env python3
"""Gera src/nv_tokens.h a partir das variaveis do canvas Pencil.

Entrada: tools/tokens/pencil-vars.json (dump de GetVariables() do
componentes2.lib.pen). Regra de nome: variavel kebab-case vira NV_ + MAIUSCULAS
com _ (r-card -> NV_R_CARD). Cores viram NV_C_<NOME> em 0xRRGGBBAA.

Uso: python3 tools/tokens/gen-nv-tokens.py [--check]
  --check: falha (rc=1) se o header em disco difere do que seria gerado.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "tools/tokens/pencil-vars.json"
OUT = ROOT / "src/nv_tokens.h"

# Rejeitado pelo dono (DESIGN.md): nunca chega ao C.
SKIP = re.compile(r"^peach")
# Strings de CSS sem uso no C.
SKIP_STRINGS = {"eo-ease", "eo-font"}


def cname(k):
    return "NV_" + re.sub(r"[^A-Z0-9]", "_", k.upper())


def hex_rgba(v):
    h = v.lstrip("#")
    if len(h) == 6:
        h += "FF"
    if len(h) != 8:
        raise ValueError(f"cor invalida: {v}")
    return "0x" + h.upper() + "u"


def num(v):
    if float(v).is_integer():
        return str(int(v))
    return f"{float(v)}f"


def build(vars_):
    groups = {"txt": [], "r": [], "sp": [], "misc": [], "eo": [], "color": [], "str": []}
    for k in sorted(vars_):
        if SKIP.match(k):
            continue
        t, v = vars_[k]["type"], vars_[k]["value"]
        if t == "color":
            groups["color"].append(("NV_C_" + cname(k)[3:], hex_rgba(v), k))
        elif t == "number":
            g = "txt" if k.startswith("txt-") else "r" if k.startswith("r-") else "sp" if k.startswith("sp-") else "eo" if k.startswith("eo-") else "misc"
            groups[g].append((cname(k), num(v), k))
        elif t == "string":
            if k in SKIP_STRINGS:
                continue
            if k.startswith("txt-") and k.endswith("-weight"):
                groups["txt"].append((cname(k), str(int(v)), k))
            else:
                groups["str"].append((cname(k), json.dumps(v), k))
    titles = {
        "txt": "Tipografia: tamanho (px a 1080p) e peso (100..900) por papel",
        "r": "Raios (px a 1080p; NV_R_PILL = metade da altura)",
        "sp": "Espacamento (px a 1080p)",
        "misc": "Material, foco e tempo",
        "eo": "Modulo Episodes Orbit",
        "str": "Fonte",
        "color": "Cores 0xRRGGBBAA. NV_C_ACCENT e so o padrao: o destaque real vem dos Ajustes (uAcento).",
    }
    lines = [
        "// GERADO por tools/tokens/gen-nv-tokens.py a partir das variaveis do",
        "// componentes2.lib.pen (tools/tokens/pencil-vars.json). NAO EDITE A MAO:",
        "// mude a variavel no canvas, reexporte o JSON e rode o gerador.",
        "// Mapa papel -> TXT_* em docs/tokens-c.md (repo de design).",
        "#ifndef NV_TOKENS_H",
        "#define NV_TOKENS_H",
    ]
    for g in ["txt", "r", "sp", "misc", "str", "eo", "color"]:
        if not groups[g]:
            continue
        lines += ["", f"// {titles[g]}"]
        w = max(len(n) for n, _, _ in groups[g])
        for n, v, k in groups[g]:
            lines.append(f"#define {n.ljust(w)} {v}  // ${k}")
    lines += ["", "#endif", ""]
    names = [n for g in groups.values() for n, _, _ in g]
    return "\n".join(lines), names


def collisions(names):
    existing = set()
    for p in (ROOT / "src").rglob("*"):
        if not p.is_file() or p.name == "nv_tokens.h":
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        for m in re.findall(r"#define +(NV_[A-Z0-9_]+)", text):
            existing.add(m)
    return sorted(set(names) & existing)


def main():
    vars_ = json.loads(SRC.read_text())
    text, names = build(vars_)
    if len(set(names)) != len(names):
        sys.exit("nome duplicado apos conversao")
    hits = collisions(names)
    if hits:
        sys.exit("colisao com #define existente:\n" + "\n".join(hits))
    if "--check" in sys.argv:
        ok = OUT.exists() and OUT.read_text() == text
        print("nv_tokens.h em dia" if ok else "nv_tokens.h DESATUALIZADO: rode o gerador")
        sys.exit(0 if ok else 1)
    OUT.write_text(text)
    print(f"{OUT.relative_to(ROOT)}: {len(names)} tokens")


if __name__ == "__main__":
    main()
