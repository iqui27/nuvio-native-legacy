#!/usr/bin/env python3
# tools/notas-filmes.json (textos aprovados pelo dono, cada um com a fonte) ->
# src/notasfilmes_dados.inc, em ordem de IMDb para a busca binaria.
# Editar o JSON e rodar de novo; o .inc nunca se edita a mao.
import json, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parent.parent
d = json.load(open(R / "tools/notas-filmes.json", encoding="utf-8"))
C = ("intro", "look", "listen", "note", "why")
def c(s):
    s = re.sub(r"\s+", " ", s).strip()
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
filmes = sorted((v["imdb"], v) for v in d.values() if "imdb" in v)
assert len({i for i, _ in filmes}) == len(filmes), "imdb repetido"
dec = sorted((int(k[7:11]), v["note"]) for k, v in d.items() if k.startswith("decada-") and "note" in v)
L = ["// GERADO por tools/notas-filmes.py. Nao edite.\n", "static const NotaFilme NOTAS[] = {\n"]
for i, v in filmes:
    L.append('  { "%s", {\n' % i)
    for k in C:
        L.append("    { %s, %s },\n" % ((c(v[k]["pt"]), c(v[k]["en"])) if k in v else ("0", "0")))
    f = v.get("ficha", {})
    L.append("  }, { %s, %s, %s, %s, %d } },\n" % (
        c(" · ".join(f.get("direcao", []))), c((f.get("musica") or [""])[0]), c((f.get("musica") or ["", ""])[1] if len(f.get("musica", [])) > 1 else ""),
        c((f.get("fotografia") or [""])[0]), f.get("min", 0)))
L.append("};\nstatic const NotaDecada DECADAS[] = {\n")
L += ["  { %d, { %s, %s } },\n" % (a, c(n["pt"]), c(n["en"])) for a, n in dec]
L.append("};\n")
s = "".join(L); alvo = R / "src/notasfilmes_dados.inc"
if "--conferir" in sys.argv: sys.exit(0 if alvo.read_text(encoding="utf-8") == s else "notasfilmes_dados.inc desatualizado: rode tools/notas-filmes.py")
alvo.write_text(s, encoding="utf-8"); print(len(filmes), "titulos,", len(dec), "decadas")
