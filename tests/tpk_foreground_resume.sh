#!/bin/bash
# #799: TPK precisa avisar o main() ao voltar do segundo plano (SDL_APP_DIDENTERFOREGROUND).
set -euo pipefail
cd "$(dirname "$0")/.."

grep -q 'nv_tpk_retomou' src/tpk.c
grep -q 'SDL_APP_DIDENTERFOREGROUND' src/tpk.c
grep -q 'SDL_PushEvent' src/tpk.c
grep -q 'nv_tpk_retomou' tizen-tpk/Program.cs

python3 - <<'PY'
from pathlib import Path
src = Path("tizen-tpk/Program.cs").read_text()
resume = src.split("protected override void OnResume()", 1)[1].split("protected override", 1)[0]
assert "nv_tpk_retomou" in resume
assert resume.index("RetomarDoSistema") < resume.index("nv_tpk_retomou")
print("PASS: OnResume avisa o C com DIDENTERFOREGROUND (#799)")
assert "if (!e.Visibility) OcultouJanela();" in src
assert "else if (!pausado) RetomarJanelaVisivel();" in src
assert src.index("cicloOculto = false;", src.index("void RetomarJanelaVisivel()")) < src.index("nv_tpk_retomou();", src.index("void RetomarJanelaVisivel()"))
legacy = Path("tizen-tpk/NuvioTpk40/Program40.cs").read_text()
assert 'resolve("nv_tpk_retomou")' in legacy
for origem in ("resume", "appcontrol fallback"):
    assert 'NvLib.Retomou?.Invoke();\n' in legacy[:legacy.index('video?.Voltou("' + origem + '");')][-80:]
print("PASS: TPK 4/5 sinaliza a volta explícita e a volta por novos quadros")
main = Path("src/main.c").read_text()
relogio = main.index("if (e.type == SDL_APP_DIDENTERFOREGROUND) {",main.index("// appEsperaVez"))
assert relogio < main.index("continue;",relogio) < main.index("player_ciclo_evento(e.type);",relogio)
print("PASS: o aviso na fila do TPK só reinicia o relógio e as atualizações")
PY
