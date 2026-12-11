#!/usr/bin/env python3
"""Gera src/nv_tokens.h a partir das variaveis do canvas Pencil.

Entrada: tools/tokens/pencil-vars.json (dump de GetVariables() do
componentes2.lib.pen). Regra de nome: variavel kebab-case vira NV_ + MAIUSCULAS
com _ (r-card -> NV_R_CARD). Cores viram NV_C_<NOME> em 0xRRGGBBAA.
Tambem gera a tabela estatica de materiais (Vidro + Solido) derivada
estritamente das variaveis ja existentes no JSON, alem do metadado opcional
libMd5 quando presente.

Uso: python3 tools/tokens/gen-nv-tokens.py [--check] [--src PATH] [--out PATH]
  --check: falha (rc=1) se o header em disco difere do que seria gerado.
"""
import argparse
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
# Chaves de metadados opcionais no JSON (nao geram tokens individuais).
META_KEYS = {"libMd5", "lib_md5", "_meta", "meta"}

# Mapa de materiais de superficie (PLANO-MATERIAIS-UI.md, Passo 1).
# Todas as referencias apontam estritamente para variaveis ja existentes
# em tools/tokens/pencil-vars.json (nenhuma variavel inventada).
MATERIALS = (
    ("NV_MAT_CHROME", "chrome", "glass-island", "blur-capsule", "glass-highlight", "solid-info", "island-solid-stroke"),
    ("NV_MAT_ILHA", "ilha", "glass-island", "blur-capsule", "glass-highlight", "island-solid-fill", "island-solid-stroke"),
    ("NV_MAT_MODAL", "modal", "glass-modal", "blur-surface", "glass-divider", "island-solid-fill-modal", "island-solid-stroke"),
    ("NV_MAT_PAINEL", "painel", "glass-island", "blur-surface", "glass-divider", "glass-solid", "island-solid-stroke"),
    ("NV_MAT_CHIP", "chip", "glass-chip", "blur-capsule", "glass-highlight", "solid-chip", "island-solid-stroke"),
    ("NV_MAT_BOTAO", "botao", "glass-cta-base", "blur-capsule", "glass-highlight", "solid-key", "island-solid-stroke"),
)


def cname(k):
    return "NV_" + re.sub(r"[^A-Z0-9]", "_", k.upper())


def color_macro(k):
    return "NV_C_" + cname(k)[3:]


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


def parse_input(raw):
    if not isinstance(raw, dict):
        raise ValueError("JSON raiz precisa ser um objeto")
    lib_md5 = ""
    for key in ("libMd5", "lib_md5"):
        val = raw.get(key)
        if isinstance(val, str) and val.strip():
            lib_md5 = val.strip()
            break
    if not lib_md5:
        for meta_key in ("_meta", "meta"):
            meta = raw.get(meta_key)
            if isinstance(meta, dict):
                for key in ("libMd5", "lib_md5"):
                    val = meta.get(key)
                    if isinstance(val, str) and val.strip():
                        lib_md5 = val.strip()
                        break
            if lib_md5:
                break
    if isinstance(raw.get("variables"), dict):
        vars_ = raw["variables"]
    else:
        vars_ = {k: v for k, v in raw.items() if k not in META_KEYS}
    for k, entry in vars_.items():
        if not isinstance(entry, dict) or "type" not in entry or "value" not in entry:
            raise ValueError(f"entrada invalida para variavel '{k}'")
    return vars_, lib_md5


def build_materials(vars_):
    for _, surface, vidro_key, blur_key, vborder_key, solido_key, sborder_key in MATERIALS:
        for key, expected in (
            (vidro_key, "color"),
            (blur_key, "number"),
            (vborder_key, "color"),
            (solido_key, "color"),
            (sborder_key, "color"),
        ):
            if key not in vars_:
                raise ValueError(f"material '{surface}' referencia variavel ausente: ${key}")
            actual = vars_[key]["type"]
            if actual != expected:
                raise ValueError(
                    f"material '{surface}' esperava ${key} do tipo {expected}, recebeu {actual}"
                )
    lines = [
        "",
        "// Tabela estatica de materiais (Vidro + Solido) derivada de pencil-vars.json.",
        "typedef enum {",
    ]
    for idx, (enum_id, _, _, _, _, _, _) in enumerate(MATERIALS):
        lines.append(f"  {enum_id} = {idx},")
    lines += [
        f"  NV_MAT_COUNT = {len(MATERIALS)}",
        "} NvMaterialId;",
        "",
        "typedef struct {",
        "  NvMaterialId id;",
        "  const char *nome;",
        "  unsigned vidro_cor;",
        "  float vidro_densidade;",
        "  int vidro_desfoque;",
        "  unsigned vidro_borda;",
        "  unsigned solido_cor;",
        "  unsigned solido_borda;",
        "} NvMaterialSpec;",
        "",
        "static inline const NvMaterialSpec *nv_material_spec(NvMaterialId id) {",
        "  static const NvMaterialSpec tabela[NV_MAT_COUNT] = {",
    ]
    for idx, (enum_id, surface, vidro_key, blur_key, vborder_key, solido_key, sborder_key) in enumerate(MATERIALS):
        vidro_mac = color_macro(vidro_key)
        blur_mac = cname(blur_key)
        vborder_mac = color_macro(vborder_key)
        solido_mac = color_macro(solido_key)
        sborder_mac = color_macro(sborder_key)
        comma = "," if idx + 1 < len(MATERIALS) else ""
        lines += [
            f"    /* {surface}: vidro=${vidro_key} blur=${blur_key} solido=${solido_key} */",
            "    {",
            f"      {enum_id}, {json.dumps(surface)},",
            f"      {vidro_mac}, ((float)({vidro_mac} & 255u) / 255.0f), {blur_mac}, {vborder_mac},",
            f"      {solido_mac}, {sborder_mac}",
            f"    }}{comma}",
        ]
    lines += [
        "  };",
        "  if ((unsigned)id >= (unsigned)NV_MAT_COUNT) return &tabela[NV_MAT_ILHA];",
        "  return &tabela[id];",
        "}",
    ]
    return lines


def build(vars_, lib_md5=""):
    groups = {"txt": [], "r": [], "sp": [], "misc": [], "eo": [], "color": [], "str": []}
    for k in sorted(vars_):
        if SKIP.match(k):
            continue
        t, v = vars_[k]["type"], vars_[k]["value"]
        if t == "color":
            groups["color"].append((color_macro(k), hex_rgba(v), k))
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
    md5_note = lib_md5 if lib_md5 else "(nao informado no JSON)"
    lines = [
        "// GERADO por tools/tokens/gen-nv-tokens.py a partir das variaveis do",
        "// componentes2.lib.pen (tools/tokens/pencil-vars.json). NAO EDITE A MAO:",
        "// mude a variavel no canvas, reexporte o JSON e rode o gerador.",
        "// Mapa papel -> TXT_* em docs/tokens-c.md (repo de design).",
        f"// libMd5: {md5_note}",
        "#ifndef NV_TOKENS_H",
        "#define NV_TOKENS_H",
        "",
        "// Metadados da exportacao da lib",
        f"#define NV_TOKENS_LIB_MD5 {json.dumps(lib_md5)}",
    ]
    for g in ["txt", "r", "sp", "misc", "str", "eo", "color"]:
        if not groups[g]:
            continue
        lines += ["", f"// {titles[g]}"]
        w = max(len(n) for n, _, _ in groups[g])
        for n, v, k in groups[g]:
            lines.append(f"#define {n.ljust(w)} {v}  // ${k}")
    lines += build_materials(vars_)
    lines += ["", "#endif", ""]
    names = ["NV_TOKENS_LIB_MD5"] + [n for g in groups.values() for n, _, _ in g]
    return "\n".join(lines), names


def collisions(names, src_dir):
    existing = set()
    if not src_dir.is_dir():
        return []
    for p in src_dir.rglob("*"):
        if not p.is_file() or p.name == "nv_tokens.h":
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        for m in re.findall(r"#define +(NV_[A-Z0-9_]+)", text):
            existing.add(m)
    return sorted(set(names) & existing)


def main():
    parser = argparse.ArgumentParser(description="Gera ou valida src/nv_tokens.h a partir de pencil-vars.json.")
    parser.add_argument("--check", action="store_true", help="Falha com rc=1 se o header divergir do gerado.")
    parser.add_argument("--src", type=Path, default=SRC, help="Caminho do pencil-vars.json")
    parser.add_argument("--out", type=Path, default=OUT, help="Caminho do header nv_tokens.h")
    args = parser.parse_args()

    raw = json.loads(args.src.read_text(encoding="utf-8"))
    vars_, lib_md5 = parse_input(raw)
    text, names = build(vars_, lib_md5=lib_md5)
    if len(set(names)) != len(names):
        sys.exit("nome duplicado apos conversao")
    src_dir = args.out.parent if args.out.parent.name == "src" else ROOT / "src"
    hits = collisions(names, src_dir)
    if hits:
        sys.exit("colisao com #define existente:\n" + "\n".join(hits))
    if args.check:
        ok = args.out.exists() and args.out.read_text(encoding="utf-8") == text
        print("nv_tokens.h em dia" if ok else "nv_tokens.h DESATUALIZADO: rode o gerador")
        sys.exit(0 if ok else 1)
    args.out.write_text(text, encoding="utf-8")
    try:
        label = str(args.out.resolve().relative_to(ROOT))
    except ValueError:
        label = str(args.out)
    print(f"{label}: {len(names)} tokens, {len(MATERIALS)} materiais")


if __name__ == "__main__":
    main()
