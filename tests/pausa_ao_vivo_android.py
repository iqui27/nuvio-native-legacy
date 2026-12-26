#!/usr/bin/env python3
"""A pausa da TV ao vivo com pendrive precisa ser alcancavel no Android.

Recorta as funcoes reais de src/ e compila cada uma como a plataforma a ve.
"""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def ler(nome):
    return (ROOT / "src" / nome).read_text(encoding="utf-8")


def funcao(texto, assinatura):
    ini = texto.index(assinatura)
    return texto[ini:texto.index("\n}\n", ini) + 3]


def rodar(corpo, *flags):
    with tempfile.TemporaryDirectory() as pasta:
        fonte, saida = Path(pasta) / "t.c", Path(pasta) / "t"
        fonte.write_text(corpo, encoding="utf-8")
        subprocess.run(["cc", "-std=gnu11", "-Wall", "-Werror", *flags, str(fonte), "-o", str(saida)], check=True)
        subprocess.run([str(saida)], check=True)


# 1. O ajuste aparece no Android e segue fora do navegador e do Windows.
ajustes = ler("ajustes.c")
guardas = re.findall(r"#if [^\n]*\n  if \(op == AJ_TIMESHIFT_LOCAL\) return [01];\n#endif\n", ajustes)
assert len(guardas) == 2, guardas
teste = ("#include <assert.h>\nenum { AJ_TIMESHIFT_LOCAL = 7 };\n"
         "static int disponivel(int op) {\n" + guardas[0] + "  return 1;\n}\n"
         "static int fora(int op) {\n" + guardas[1] + "  return 0;\n}\n"
         "int main(void) { assert(disponivel(7) == TEM); assert(fora(7) == !TEM); return 0; }\n")
rodar(teste, "-DTEM=1", "-DNV_ANDROID")
rodar(teste, "-DTEM=1")
rodar(teste, "-DTEM=0", "-D__EMSCRIPTEN__")
rodar(teste, "-DTEM=0", "-D_WIN32")

print("pausa_ao_vivo_android: passed")
