#!/usr/bin/env python3
"""Salva apenas a contagem de JUnit e o nome conhecido da regressão."""
from pathlib import Path
import json
import re

variante = json.loads(Path("origem.json").read_text())["variante"]
log = Path("junit.log").read_text()
assert "JUnit version 4.13.2" in log
caso = "promocaoAposUltimoByteDoInitConservaLeitorAteEof"
if variante == "A":
    assert re.search(r"Tests run: 112,\s+Failures: 1", log)
    assert "1) " + caso + "(space.nuvio.nativelegacy.PromocaoTest)" in log
    assert "InvalidResponseCodeException: Response code: 416" in log
    linha = "A,4.13.2,112,1," + caso + ",416"
else:
    assert variante == "B" and "OK (112 tests)" in log and "FAILURES!!!" not in log
    linha = "B,4.13.2,112,0,-,0"
Path("resultados/junit.csv").write_text("variante,junit,testes,falhas,caso,codigo\n" + linha + "\n")
print(linha)
