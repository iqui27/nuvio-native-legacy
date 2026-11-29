#!/bin/bash
# Regressão do gate diferencial de i18n em includes:
# 1. dados de protocolo/HTML/JS em includes não são texto de UI;
# 2. includes aninhados (src/novidades/*.inc) são varridos com path completo.
set -euo pipefail
cd "$(dirname "$0")/.."

python3 - <<'PY'
import importlib.util
import os
import pathlib
import shutil
import subprocess
import tempfile

RAIZ = pathlib.Path.cwd()


def carregar(caminho, nome):
    spec = importlib.util.spec_from_file_location(nome, caminho)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


gates = carregar(RAIZ / "tools/run-gates.py", "run_gates_mod")


def git(repo, *args):
    subprocess.run(["git", "-C", str(repo), *args], check=True,
                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def commit_fixture(repo):
    git(repo, "init", "-q")
    files = [str(p.relative_to(repo)) for p in repo.rglob("*")
             if p.is_file() and ".git" not in p.parts]
    git(repo, "add", "--", *files)
    git(repo, "-c", "user.email=test@example.com", "-c", "user.name=test",
        "commit", "-qm", "baseline")
    return subprocess.check_output(["git", "-C", str(repo), "rev-parse", "HEAD"], text=True).strip()


def novo_repo(tmp):
    repo = pathlib.Path(tmp) / "repo"
    (repo / "src").mkdir(parents=True)
    (repo / "tools").mkdir()
    shutil.copy2(RAIZ / "tools/varredura-i18n.py", repo / "tools/varredura-i18n.py")
    (repo / "src/idioma_tab.h").write_text("", encoding="utf-8")
    return repo


def audit(repo, base):
    return gates.audit_varredura(repo, base, None, os.environ.copy())


def teste_negcache(tmp):
    repo = novo_repo(tmp)
    shutil.copy2(RAIZ / "src/negcache.inc", repo / "src/negcache.inc")
    shutil.copy2(RAIZ / "src/pecapagina.inc", repo / "src/pecapagina.inc")
    base = commit_fixture(repo)
    alvo = repo / "src/negcache.inc"
    txt = alvo.read_text(encoding="utf-8")
    original = '{ "api.tiffara.com",       1, 1 }'
    assert original in txt, "fixture negcache.inc mudou; atualize o teste"
    alvo.write_text(txt.replace(original, '{ "api.tiffara.com",       1, 0 }', 1), encoding="utf-8")

    pagina = repo / "src/pecapagina.inc"
    txt = pagina.read_text(encoding="utf-8")
    js_original = '"$(\'q\').placeholder=L.ph;"'
    js_novo = '"$(\'q\').placeholder=L.ph;var diagnostico=\'Nova opção sem tradução para esta página\';"'
    assert js_original in txt, "fixture pecapagina.inc mudou; atualize o teste"
    pagina.write_text(txt.replace(js_original, js_novo, 1), encoding="utf-8")

    touched, touched_err = gates.touched_src_paths(repo, base, os.environ.copy())
    assert touched_err is None, touched_err
    assert {"src/negcache.inc", "src/pecapagina.inc"}.issubset(touched), touched

    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"editar dados de protocolo/JS não pode reprovar por falso positivo de i18n:\n{detail}"
    assert "api.tiffara.com" not in detail, detail
    assert "diagnostico" not in detail, detail
    print("ok  negcache/pecapagina: dados de protocolo e JS sem falso positivo de i18n")


def teste_novidades_aninhado(tmp):
    repo = novo_repo(tmp)
    pasta = repo / "src/novidades"
    pasta.mkdir()
    original = "Abrir uma sala na página do título"
    novo = "Nova opção sem tradução para esta página"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{original}", "" }},\n', encoding="utf-8")
    alvo = pasta / "210.inc"
    alvo.write_text(
        "static const NovItem ITENS_210[] = {\n"
        f'  {{ .frase = "{original}", .linhas = 2 }},\n'
        "};\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, novo, 1), encoding="utf-8")
    touched, touched_err = gates.touched_src_paths(repo, base, os.environ.copy())
    assert touched_err is None, touched_err
    assert "src/novidades/210.inc" in touched, touched

    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"include aninhado editado sem tradução passou no gate:\n{detail}"
    assert "src/novidades/210.inc:" in detail, detail
    assert novo in detail, detail
    print("ok  src/novidades/210.inc: texto sem tradução reprova com path completo")


with tempfile.TemporaryDirectory(prefix="varredura-includes-") as tmp:
    teste_negcache(os.path.join(tmp, "neg"))
    teste_novidades_aninhado(os.path.join(tmp, "nov"))

print("varredura_includes: tudo ok")
PY
