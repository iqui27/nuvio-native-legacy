#!/bin/bash
# Regressao dos achados do PR #883: includes aninhados entram na varredura por
# caminho repo-relativo, enquanto dados de protocolo/JavaScript embutido nao
# viram falsa exigencia de traducao.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 - <<'PY'
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

RAIZ = Path.cwd()
spec = importlib.util.spec_from_file_location("gates", RAIZ / "tools/run-gates.py")
gates = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gates)
spec_v = importlib.util.spec_from_file_location("varredura", RAIZ / "tools/varredura-i18n.py")
varredura = importlib.util.module_from_spec(spec_v)
spec_v.loader.exec_module(varredura)

for formato in ("% .1f", "%.f", "%.*s"):
    assert varredura.RE_FORMATO_PRINTF.search(formato), formato
for literal in ("Texto de 85% a 130%", "100% de desconto", "Tamanho de até 300%."):
    assert not varredura.RE_FORMATO_PRINTF.search(literal), literal


def git(repo, *args):
    subprocess.run(["git", "-C", str(repo), *args], check=True,
                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def fixture(arquivos):
    repo = Path(tempfile.mkdtemp(prefix="nuvio-varredura-escopo-"))
    (repo / "tools").mkdir(parents=True)
    (repo / "src").mkdir()
    shutil.copy2(RAIZ / "tools/varredura-i18n.py", repo / "tools/varredura-i18n.py")
    (repo / "src/idioma_tab.h").write_text("", encoding="utf-8")
    for nome, conteudo in arquivos.items():
        alvo = repo / nome
        alvo.parent.mkdir(parents=True, exist_ok=True)
        alvo.write_text(conteudo, encoding="utf-8")
    git(repo, "init", "-q")
    git(repo, "config", "user.email", "devin@example.invalid")
    git(repo, "config", "user.name", "Devin")
    git(repo, "add", ".")
    git(repo, "commit", "-qm", "base")
    base = subprocess.check_output(["git", "-C", str(repo), "rev-parse", "HEAD"], text=True).strip()
    return repo, base


def audit(repo, base):
    return gates.audit_varredura(repo, base, None, os.environ.copy())


def esperar(cond, msg):
    if not cond:
        raise AssertionError(msg)


# Include aninhado: um texto visivel novo precisa aparecer com o caminho
# repo-relativo, sem colisao de basename com includes de mesmo nome.
repo, base = fixture({
    "src/novidades/210.inc": "static const int VAZIO = 0;\n",
})
try:
    (repo / "src/novidades/210.inc").write_text(
        "static const NovItem ITENS_210[] = {\n"
        "  { .frase = \"Nova opção sem tradução para esta página\" },\n"
        "};\n",
        encoding="utf-8",
    )
    status, _, detail = audit(repo, base)
    esperar(status == "FAIL", "include aninhado nao falhou o gate: %s" % detail)
    esperar("src/novidades/210.inc:2" in detail,
            "finding sem caminho repo-relativo da linha 2: %s" % detail)
finally:
    shutil.rmtree(repo)

# Nome acentuado: diff/status em formato -z preservam o mesmo path Unicode
# reportado pela varredura, entao o finding casa com o arquivo tocado.
repo, base = fixture({
    "src/novidades/é.inc": "static const int VAZIO = 0;\n",
})
try:
    (repo / "src/novidades/é.inc").write_text(
        "static const NovItem ITENS[] = {\n"
        "  { .frase = \"Nova opção sem tradução\" },\n"
        "};\n",
        encoding="utf-8",
    )
    status, _, detail = audit(repo, base)
    esperar(status == "FAIL", "include acentuado nao falhou o gate: %s" % detail)
    esperar("src/novidades/é.inc:2" in detail,
            "finding nao casou com o path Unicode tocado: %s" % detail)
finally:
    shutil.rmtree(repo)

# Include dentro de um diretorio inteiramente novo: git status agrega a pasta,
# mas ls-files --others enumera o arquivo recursivamente.
repo, base = fixture({})
try:
    novo = repo / "src/novidades/proxima"
    novo.mkdir(parents=True)
    (novo / "211.inc").write_text(
        "static const NovItem ITENS[] = {\n"
        "  { .frase = \"Nova opção sem tradução\" },\n"
        "};\n",
        encoding="utf-8",
    )
    status, _, detail = audit(repo, base)
    esperar(status == "FAIL", "include em diretorio novo passou pelo gate: %s" % detail)
    esperar("src/novidades/proxima/211.inc:2" in detail,
            "include novo sem caminho repo-relativo: %s" % detail)
finally:
    shutil.rmtree(repo)

# Percentual literal nao e formato printf: quando a chave existe, editar a
# release note nao pode cair na secao de snprintf sem i18n.
rotulo_percentual = "Texto de 85%\u00a0a 130%, sem deslocar cartazes e controles."
repo, base = fixture({
    "src/idioma_tab.h": "  { \"%s\", \"\" },\n" % rotulo_percentual,
    "src/novidades/207.inc": "static const int VAZIO = 0;\n",
})
try:
    (repo / "src/novidades/207.inc").write_text(
        "static const NovItem ITENS[] = {\n"
        "  { .frase = \"%s\" },\n" % rotulo_percentual +
        "};\n",
        encoding="utf-8",
    )
    status, _, detail = audit(repo, base)
    esperar(status == "PASS", "percentual literal traduzido caiu como formato printf: %s" % detail)
finally:
    shutil.rmtree(repo)

# Precisao dinamica continua sendo formato printf: mesmo com a chave na
# tabela, snprintf sem i18n no formato precisa falhar na secao 2.
rotulo_dinamico = "Corrigir %.*s agora"
repo, base = fixture({
    "src/idioma_tab.h": '  { "' + rotulo_dinamico + '", "" },\n',
    "src/formato.c": "static void vazio(void) {}\n",
})
try:
    (repo / "src/formato.c").write_text(
        "void f(char *buf, unsigned n, int len, const char *txt) {\n"
        "  snprintf(buf, n, \"" + rotulo_dinamico + "\", len, txt);\n"
        "}\n",
        encoding="utf-8",
    )
    status, _, detail = audit(repo, base)
    esperar(status == "FAIL", "printf com precisao dinamica passou sem i18n: %s" % detail)
    esperar("[sec 2]" in detail, "precisao dinamica nao caiu na secao 2: %s" % detail)
finally:
    shutil.rmtree(repo)

# Dados de protocolo do negcache: editar a politica nao pode falhar pelo hostname.
politica_base = (
    "static const struct { const char *host; int c404, c400; } POLITICA[] = {\n"
    "  { \"api.tiffara.com\", 1, 1 },\n"
    "};\n"
)
repo, base = fixture({"src/negcache.inc": politica_base})
try:
    (repo / "src/negcache.inc").write_text(politica_base.replace("1, 1 },", "1, 0 },"), encoding="utf-8")
    status, _, detail = audit(repo, base)
    esperar(status == "PASS", "hostname de protocolo virou exigencia de traducao: %s" % detail)

    with (repo / "src/negcache.inc").open("a", encoding="utf-8") as f:
        f.write("static const char *ROTULO = \"Texto visível sem tradução\";\n")
    status, _, detail = audit(repo, base)
    esperar(status == "FAIL", "rotulo visivel fora da mascara passou: %s" % detail)
    esperar("src/negcache.inc:4" in detail, "rotulo fora da mascara sem linha exata: %s" % detail)
finally:
    shutil.rmtree(repo)

# JavaScript da pagina do celular: os rotulos entram pelo objeto L em pecatv.c;
# o template JS em si nao e copiavel para a tabela de idiomas.
pagina_base = (
    "static const char PAGINA_B[] =\n"
    "  \";var ocup=0;$('b').textContent=L.b;\"\n"
    "  \"function ver(s){if(s.e=='pronto')return;post('/p',v).then(ler)}\";\n"
)
repo, base = fixture({"src/pecapagina.inc": pagina_base})
try:
    (repo / "src/pecapagina.inc").write_text(pagina_base.replace("ocup=0", "ocup=1"), encoding="utf-8")
    status, _, detail = audit(repo, base)
    esperar(status == "PASS", "JavaScript embutido virou exigencia de traducao: %s" % detail)
finally:
    shutil.rmtree(repo)

print("varredura-i18n escopo: includes aninhados, paths relativos e mascaras de dados ok")
PY
