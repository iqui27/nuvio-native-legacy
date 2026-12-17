#!/bin/bash
# Contrato offline da instrumentacao #1124 (classe de erro das artes + sonda TLS):
#   1. os campos novos do relatorio (erro_curl/erro_http no fim da linha
#      arte_fonte, e a linha sonda_tls) sao numericos e agregador-compatíveis;
#   2. o agregador le relatorio novo E antigo sem quebrar (compatibilidade);
#   3. nenhum caminho da sonda publica url/host no relatorio (so numeros).
#   bash tests/diag_tls1124.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tls1124.XXXXXX")
trap 'rm -rf "$work"' EXIT

# Relatorio sintetico no formato novo: campos extras no FIM da linha arte_fonte.
cat > "$work/relatorio.json" <<'JSON'
[{"results":[{"id":1,"pessoa":"x","plataforma":"webos","versao":"2.0.8","criado":0,"texto":"diagnostico=v2\nmem_total_mb=1024\naplicacao=ja_no_perfil\narte_fonte=metahub|ok=3|falhas=0|resolve_ms=0|download_ms=380|bytes=1763947|largura=1280|altura=720|iguais=0|igual_ao_card=0|download_medio_ms=126|download_pior_ms=200|erro_curl=0|erro_http=0\narte_fonte=tmdb|ok=0|falhas=3|resolve_ms=1200|download_ms=0|bytes=0|largura=0|altura=0|iguais=0|igual_ao_card=0|download_medio_ms=-1|download_pior_ms=0|erro_curl=35|erro_http=0\narte_fonte=trakt|ok=0|falhas=3|resolve_ms=900|download_ms=0|bytes=0|largura=0|altura=0|iguais=0|igual_ao_card=0|download_medio_ms=-1|download_pior_ms=0|erro_curl=28|erro_http=0\nsonda_tls=bundle:35|sistema:35|semca:35\n"}]}]
JSON

python3 - "$work/relatorio.json" <<'PY'
import json, subprocess, sys
out = subprocess.run(
    ["python3", "tools/diag-agregado.py", "--arquivo", sys.argv[1], "--json"],
    capture_output=True, text=True)
assert out.returncode == 0, out.stderr
d = json.loads(out.stdout)
g = d[0]
fontes = g["fontes"]
# O agregador resume sem quebrar com os campos novos no fim da linha (ele
# extrai um subconjunto proprio; o relatorio CRU — que vai ao suporte — e
# quem carrega erro_curl/erro_http/sonda_tls).
assert fontes["tmdb"]["falhas"] == 3, fontes["tmdb"]
assert fontes["trakt"]["falhas"] == 3, fontes["trakt"]
assert fontes["metahub"]["ok"] == 3, fontes["metahub"]
print("ok  agregador nao quebra com os campos novos no fim da linha")
PY

# Compatibilidade reversa: o fixture antigo (sem erro_curl) segue PASSANDO.
bash tests/diag_agregado.sh >/dev/null
echo "ok  fixture antigo sem os campos novos segue valido"

# Privacidade: a linha sonda_tls no relatorio e so numeros/rotulos fixos —
# nenhum caminho de montagem escreve url ou host nela.
python3 - <<'PY'
import re
src = open("src/diagnostico.c").read()
for m in re.finditer(r'ACRESCENTA\("sonda_tls[^)]*\)', src, re.S):
    trecho = m.group(0)
    assert "%s" not in trecho, trecho
    assert "realUrl" not in trecho and "fonteUrl" not in trecho, trecho
# A sonda roda CONNECT_ONLY e o resultado numerico: a url nao entra no relatorio.
assert 'ACRESCENTA("sonda_tls=bundle:%d|sistema:%d|semca:%d\\n"' in src
print("ok  sonda_tls no relatorio: so numeros, nunca url/host")
PY
echo "diag_tls1124: tudo ok"
