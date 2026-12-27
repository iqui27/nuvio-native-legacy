#!/usr/bin/env python3
# Fluxo 07 · curadoria (cartoes, cristais e jornadas): grava as frases de
# f07_curadoria_i18n.json em idioma_tab.h (en) e nas 30 irmas. Idempotente.
import json, pathlib, re
R = pathlib.Path(__file__).resolve().parent.parent
D = json.load(open(R / "tools/f07_curadoria_i18n.json", encoding="utf-8"))
P = re.compile(r'^\s*(?:\{\s*|T\(\s*)"((?:[^"\\]|\\.)*)"')
bruto = lambda k: k.replace('\\"', '"').replace("\\n", "\n").replace("\\\\", "\\").encode()
for c in next(iter(D.values())):
    f = R / "src" / ("idioma_tab.h" if c == "en" else f"idioma_{c}.h")
    molde = '  {{ "{}", "{}" }},\n' if c == "en" else '  T("{}", "{}"),\n'
    L = f.read_text(encoding="utf-8").splitlines(keepends=True)
    for k, v in D.items():
        ach = [(i, bruto(m.group(1))) for i, m in ((i, P.match(l)) for i, l in enumerate(L)) if m]
        igual = [i for i, x in ach if x == k.encode()]
        if igual: L[igual[0]] = molde.format(k, v[c])
        else: L.insert(next((i for i, x in ach if x > k.encode()), ach[-1][0] + 1), molde.format(k, v[c]))
    f.write_text("".join(L), encoding="utf-8")
print(len(D), "frases em", len(next(iter(D.values()))), "idiomas")
