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
varredura = carregar(RAIZ / "tools/varredura-i18n.py", "varredura_i18n_mod")

for formato in ("% .1f", "%.f", "%.*s", "% ld", "% lld", "% zu", "% hi", "versão 1% .1f"):
    assert varredura.contem_formato_printf(formato), formato
# A sintaxe de "100% logo" também é um printf válido ("% lo"); quem decide se
# ela é formato é a chamada printf no contexto, exercitada nos testes de gate.
assert varredura.contem_formato_printf("100% logo")
assert varredura.contem_formato_printf("Áudio 100% hi-fi")
assert not varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  { .frase = ')
assert not varredura.contem_formato_printf_ui("Tamanho em % da tela", '  { .frase = ')
assert not varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  snprintf(b, n, "%s", ')
assert varredura.contem_formato_printf_ui("versão 1% .1f", '  snprintf(b, n, ')
assert varredura.contem_formato_printf_ui(
    "Erro %d", '  int a = snprintf(t, m, "%s", rotulo), b = snprintf(b, n, ')
assert not varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  snprintf(b, n, "%s", (')
assert not varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  snprintf(b, n, "Erro: %s", (')
assert not varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  snprintf(b, n, ("%s"), (')
assert not varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  snprintf(b, n, "%" "s", (')
assert varredura.contem_formato_printf_ui("Áudio 100% hi-fi", '  snprintf(b, n, "%s", foo(')
assert not varredura.contem_formato_printf_ui(
    "Áudio 100% hi-fi", '  int a = snprintf(t, m, "%s", rotulo), x = ')
assert not varredura.dado_em_formato_composto('  snprintf(b, n, "%s", ')
assert varredura.dado_em_formato_composto('  snprintf(b, n, "%s (%d)", ')
assert varredura.dado_em_formato_composto('  snprintf(b, n, (("%s (%d)") ), ')
assert varredura.dado_em_formato_composto('  snprintf(b, n, "%s%s%s", ')
assert not varredura.dado_em_formato_composto('  snprintf(id, n, "seguro:%d:%s", ')
assert not varredura.dado_em_formato_composto('  snprintf(path, n, "%s/%s", ')
assert not varredura.dado_em_formato_composto('  snprintf(key, n, "%s|%s", ')
assert varredura.embrulhado_em_i18n('  snprintf(b, n, "%s de %s", i18n(')
assert not varredura.embrulhado_em_i18n('  snprintf(b, n, "%s de %s", i18n("x"), ')
assert varredura.contem_formato_printf_ui(
    "Erro %d", '  snprintf(buffers[slot++, 0], n, ')
assert varredura.contem_formato_printf_ui(
    "Erro %d", '  snprintf((Tipo){0, 1}.buf, n, ')
ctx_comentario = varredura.contexto(
    '/* txt_linha(TXT_X, s) */\n// txt_bloco(TXT_X, s)\n#define NOME ',
    len('/* txt_linha(TXT_X, s) */\n// txt_bloco(TXT_X, s)\n#define NOME '))
assert not varredura.RE_DESENHO.search(ctx_comentario), repr(ctx_comentario)
def achados_rotulo(txt):
    return varredura.achar_rotulo_sem_i18n(
        txt, lambda _pos: 1,
        lambda texto, pos: varredura.contexto(texto, pos, varredura.cortes_instrucao(texto)),
        varredura.RE_DESENHO, varredura.RE_NAO_E_TELA, "x.c")
assert achados_rotulo('snprintf(b, n, "remover %s", ling_nome(c));')
assert not achados_rotulo('printf("return x %s", ling_nome(c));')
assert not achados_rotulo('snprintf(b, n, "%s %s", "[fonte-cdn]", ling_nome(c));')
assert not achados_rotulo('snprintf(b, n, "%s %s", "[voltafonte-x]", ling_nome(c));')
assert not achados_rotulo('snprintf(b, n, "%s %s", u8"[abrir-diag]", ling_nome(c));')
assert achados_rotulo('snprintf(b, n, "%s %s", "[outro]", ling_nome(c));')
assert not achados_rotulo('if (uxContem(busca, ling_nome(c))) return;')
assert varredura.dentro_chamada_nao_e_tela('remove (cam, ')
assert not varredura.dentro_chamada_nao_e_tela('remover')
assert not varredura.dentro_chamada_nao_e_tela('if (remove (cam)) snprintf(b, n, ')
fonte_rotulos = 'static void rotulosDeIdioma(void) {\n  int x = 0;\n  x = ling_nome(c);\n}\n'
scan_rotulos = varredura.sem_literais(varredura.sem_comentarios('\n\n\n' + fonte_rotulos))
pos_rotulos = scan_rotulos.index('ling_nome')
assert varredura.chamada_ignorada_funcao(scan_rotulos, pos_rotulos, 'ajustes.c')
assert not varredura.chamada_ignorada_funcao(scan_rotulos, pos_rotulos, 'x.c')
fonte_rotulos_esp = fonte_rotulos.replace('ling_nome(c)', 'ling_nome /* idioma */ ( c )')
scan_rotulos_esp = varredura.sem_literais(varredura.sem_comentarios(fonte_rotulos_esp))
assert varredura.chamada_ignorada_funcao(scan_rotulos_esp, scan_rotulos_esp.index('ling_nome'), 'ajustes.c')
fluxo_i18n = 'static void uxValorTexto(void) { texto = cond ? "x" : ling_nome(cod); texto = i18n(texto); }'
assert not achados_rotulo(fluxo_i18n)
assert achados_rotulo(fluxo_i18n.replace('texto = i18n(texto);', ''))
assert not achados_rotulo('static void f(void) { texto = ling_nome(cod); texto = i18n(texto); }')
assert not achados_rotulo('static void f(void) { texto = cod == alvo ? "x" : ling_nome(cod); texto = i18n(texto); }')
assert achados_rotulo('static void f(void) { texto = outro = ling_nome(cod); outro = i18n(outro); }')
assert achados_rotulo('static void f(void) { texto = cond ? fallback : (snprintf(buf, n, "%s · %s", ling_nome(cod), codec), buf); texto = i18n(texto); }')
assert "return" in varredura.contexto("// don't\nif (x) {\nreturn \"abc\"", len("// don't\nif (x) {\nreturn \"abc\""))
print("ok  sintaxe printf dinâmica/espaçada/vazia, inclusive depois de dígito")
print("ok  vírgulas em subscrito/inicializador e comentários não mudam o contexto")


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


def teste_novidades_percentual_traduzido(tmp):
    repo = novo_repo(tmp)
    pasta = repo / "src/novidades"
    pasta.mkdir()
    texto = "Texto de 85% a 130%, sem deslocar cartazes e controles."
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = pasta / "207.inc"
    alvo.write_text(
        "static const NovItem ITENS_207[] = {\n"
        f'  {{ .frase = "{texto}", .linhas = 2 }},\n'
        "};\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(".linhas = 2", ".linhas = 3", 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"texto traduzido com %% em novidades não pode reprovar o gate:\n{detail}"
    print("ok  novidades com % traduzido: edição não relacionada passa")


def teste_percentual_traduzido_fora_novidades(tmp):
    repo = novo_repo(tmp)
    textos = ("Áudio 100% hi-fi", "Tamanho em % da tela")
    (repo / "src/idioma_tab.h").write_text(
        "".join(f'  {{ "{texto}", "" }},\n' for texto in textos),
        encoding="utf-8")
    alvo = repo / "src/legenda.inc"
    alvo.write_text(
        "static const Item ITENS[] = {\n"
        + "".join(f'  {{ .frase = "{texto}", .linhas = 2 }},\n' for texto in textos)
        + "};\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(".linhas = 2", ".linhas = 3", 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"percentual traduzido fora de novidades não pode virar formato printf:\n{detail}"
    print("ok  percentual traduzido fora de novidades: edição não relacionada passa")


def teste_printf_depois_de_digito_exige_i18n(tmp):
    repo = novo_repo(tmp)
    original = "Versão estável"
    texto = "Versão 1% .1f"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/medidor.inc"
    alvo.write_text(
        "static void medidor(char *b, unsigned long n) {\n"
        f'  snprintf(b, n, "{original}", 1.0);\n'
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, texto, 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"printf depois de dígito sem i18n passou no gate:\n{detail}"
    assert texto in detail, detail
    print("ok  printf depois de dígito: formato sem i18n reprova")


def teste_chave_em_literal_anterior_nao_esconde_printf(tmp):
    repo = novo_repo(tmp)
    original = "Versão estável"
    texto = "Versão 1% .1f"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/chaves.inc"
    alvo.write_text(
        "static void medir(char *b, unsigned long n, char *t, unsigned long m) {\n"
        f'  int a = snprintf(t, m, "{{"), x = snprintf(b, n, "{original}", 1.0);\n'
        "  (void)a; (void)x;\n"
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, texto, 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"chave dentro de literal anterior escondeu printf aberto:\n{detail}"
    assert texto in detail, detail
    print("ok  chave em literal anterior: não esconde o printf aberto")


def teste_copia_printf_preserva_percentual(tmp):
    repo = novo_repo(tmp)
    original = "Áudio estável"
    texto = "Áudio 100% hi-fi"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/copia.inc"
    alvo.write_text(
        "static void copiar(char *b, unsigned long n) {\n"
        f'  snprintf(b, n, "%s", "{original}");\n'
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, texto, 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"percentual copiado sem montagem não pode reprovar o gate:\n{detail}"
    print("ok  cópia printf %s: percentual traduzido chega inteiro ao renderer")


def teste_rotulo_em_formato_composto_exige_i18n(tmp):
    repo = novo_repo(tmp)
    texto = "Áudio 100% hi-fi"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/composto.inc"
    limpo = (
        "static void montar(char *b, unsigned long n, int total) {\n"
        "  (void)b; (void)n; (void)total;\n"
        "}\n")
    alvo.write_text(limpo, encoding="utf-8")
    base = commit_fixture(repo)
    base_txt = (
        "static void montar(char *b, unsigned long n, int total) {\n"
        f'  snprintf(b, n, "%s (%d)", "{texto}", total);\n'
        "}\n")
    alvo.write_text(base_txt, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"rótulo traduzido inserido em (%d) composto passou sem i18n:\n{detail}"
    assert texto in detail, detail

    alvo.write_text(base_txt.replace('"%s (%d)"', '"%s de %d"'), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"rótulo traduzido inserido em formato composto passou sem i18n:\n{detail}"
    assert texto in detail, detail

    alvo.write_text(base_txt.replace(f'"{texto}"', f'i18n("{texto}")'), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"rótulo com i18n em formato composto não pode reprovar:\n{detail}"
    print("ok  formato composto: rótulo inserido como dado exige i18n próprio")


def teste_concatenacao_compacta_exige_i18n(tmp):
    repo = novo_repo(tmp)
    texto = "Automática"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/compacta.inc"
    limpo = (
        "static void montar(char *b, unsigned long n, const char *resto) {\n"
        "  (void)b; (void)n; (void)resto;\n"
        "}\n")
    alvo.write_text(limpo, encoding="utf-8")
    base = commit_fixture(repo)
    bruto = (
        "static void montar(char *b, unsigned long n, const char *resto) {\n"
        f'  snprintf(b, n, "%s%s%s", "{texto}", " · ", resto);\n'
        "}\n")
    alvo.write_text(bruto, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"concatenação compacta sem i18n passou no gate:\n{detail}"
    assert texto in detail, detail

    corrigido = bruto.replace(f'"{texto}"', f'i18n("{texto}")')
    alvo.write_text(corrigido, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"concatenação compacta com i18n não pode reprovar:\n{detail}"
    print("ok  concatenação compacta %s%s%s: rótulo exige i18n próprio")


def teste_formato_composto_contexto_lexico(tmp):
    repo = novo_repo(tmp)
    textos = ("Áudio 100% hi-fi", "perfil")
    (repo / "src/idioma_tab.h").write_text(
        "".join(f'  {{ "{texto}", "" }},\n' for texto in textos),
        encoding="utf-8")
    alvo = repo / "src/lexico_composto.inc"
    limpo = (
        "static void montar(char *b, unsigned long n, char *id, int total, int sessao) {\n"
        "  (void)b; (void)n; (void)id; (void)total; (void)sessao;\n"
        "}\n")
    alvo.write_text(limpo, encoding="utf-8")
    base = commit_fixture(repo)
    bruto = (
        "static void montar(char *b, unsigned long n, char *id, int total, int sessao) {\n"
        '  snprintf((Tipo){0, 1}.buf, n, (("%s de %d") ), "Áudio 100% hi-fi", total);\n'
        '  snprintf(id, n, "seguro:%d:%s", sessao, "perfil");\n  snprintf(id, n, "%s|%s", sessao, "perfil");\n'
        "  // txt_linha(TXT_X, ling_nome(c));\n"
        '  static const char *exemplo = "ling_nome(c)";\n'
        '  snprintf(id, n, "%s %s", "[abrir-diag]", ling_nome(c));\n'
        '  snprintf(id, n, "%s %s", u8"[tocar-diag]", ling_nome(c));\n'
        '  snprintf(id, n, "%s %s", "[fonte-cdn]", ling_nome(c));\n'
        '  snprintf(id, n, "%s %s", "[voltafonte-x]", ling_nome(c));\n'
        "}\n")
    alvo.write_text(bruto, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"formato composto atrás de inicializador/espaços passou:\n{detail}"
    assert "Áudio 100% hi-fi" in detail, detail
    assert "perfil" not in detail, detail
    assert "section (3)" not in detail, detail

    corrigido = bruto.replace('"Áudio 100% hi-fi"', 'i18n("Áudio 100% hi-fi")')
    alvo.write_text(corrigido, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"id compacto/comentário não podem reprovar o gate:\n{detail}"
    print("ok  formato composto: inicializador, parênteses espaçados, id e comentário")


def teste_isencao_literal_diagnostico(tmp):
    repo = novo_repo(tmp)
    alvo = repo / "src/tags_diagnostico.inc"
    base_txt = "static void registrar(void (*anotar)(const char *, const char *)) {\n}\n"
    alvo.write_text(base_txt, encoding="utf-8")
    base = commit_fixture(repo)
    isento = base_txt.replace(
        "{\n}",
        "{\n"
        '  anotar("[fonte-cdn]", "Texto em português");\n'
        '  anotar("[voltafonte-x]", "Outro texto em português");\n'
        '  anotar(u8"[abrir-diag]", "Terceiro texto em português");\n'
        '  anotar("[tocar-diag]", "Quarto texto em português");\n'
        "}")
    alvo.write_text(isento, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"tags literais de diagnóstico reprovaram a passagem de literais:\n{detail}"
    assert "Texto em português" not in detail, detail

    alvo.write_text(isento.replace('"[fonte-cdn]"', '"[outro]"', 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"tag fora da lista de isenções passou na passagem de literais:\n{detail}"
    assert "Texto em português" in detail, detail
    print("ok  isenções literais: mesma lista vale na passagem de literais")


def teste_i18n_de_irmao_nao_cobre_argumento_cru(tmp):
    repo = novo_repo(tmp)
    textos = ("Áudio 100% hi-fi", "Erro de rede")
    (repo / "src/idioma_tab.h").write_text(
        "".join(f'  {{ "{texto}", "" }},\n' for texto in textos),
        encoding="utf-8")
    alvo = repo / "src/irmaos.inc"
    limpo = (
        "static void montar(char *b, unsigned long n) {\n"
        "  (void)b; (void)n;\n"
        "}\n")
    alvo.write_text(limpo, encoding="utf-8")
    base = commit_fixture(repo)
    bruto = (
        "static void montar(char *b, unsigned long n) {\n"
        '  snprintf(b, n, "%s de %s", i18n("Áudio 100% hi-fi"), "Erro de rede");\n'
        "}\n")
    alvo.write_text(bruto, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"i18n de um argumento escondeu o irmão cru:\n{detail}"
    assert "Erro de rede" in detail, detail

    corrigido = bruto.replace('"Erro de rede")', 'i18n("Erro de rede"))')
    alvo.write_text(corrigido, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"argumentos irmãos com i18n próprio não podem reprovar:\n{detail}"
    print("ok  formato composto: i18n de um argumento não cobre o irmão")


def teste_copia_printf_agrupada_preserva_percentual(tmp):
    repo = novo_repo(tmp)
    original = "Áudio estável"
    texto = "Áudio 100% hi-fi"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{texto}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/copia_agrupada.inc"
    alvo.write_text(
        "static void copiar(char *b, unsigned long n) {\n"
        f'  snprintf(b, n, "%s", ("{original}"));\n'
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, texto, 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"percentual copiado entre parênteses não pode reprovar o gate:\n{detail}"
    print("ok  cópia printf %s agrupada: percentual traduzido chega inteiro ao renderer")


def teste_copia_anterior_nao_isenta_formato_seguinte(tmp):
    repo = novo_repo(tmp)
    original = "Erro estável"
    texto = "Erro %d"
    alvo = repo / "src/copias.inc"
    alvo.write_text(
        "static void copiar(char *b, unsigned long n, char *t, unsigned long m,\n"
        "                   const char *rotulo, int codigo) {\n"
        f'  int a = snprintf(t, m, "%s", rotulo), x = snprintf(b, n, "{original}", codigo);\n'
        "  (void)a; (void)x;\n"
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, texto, 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"cópia anterior isentou o formato do snprintf seguinte:\n{detail}"
    assert texto in detail, detail
    print("ok  cópia printf anterior: não isenta formato do snprintf seguinte")


def teste_path_unicode_modificado(tmp):
    repo = novo_repo(tmp)
    rel = "src/ação com espaço.inc"
    alvo = repo / rel
    alvo.write_text('static const char *X = "x";\n', encoding="utf-8")
    base = commit_fixture(repo)
    with alvo.open("a", encoding="utf-8") as f:
        f.write('static const char *Y = "y";\n')
    touched, touched_err = gates.touched_src_paths(repo, base, os.environ.copy())
    assert touched_err is None, touched_err
    assert rel in touched, touched
    print("ok  path unicode com espaço: diff rastreado preserva o caminho")


def teste_dts_diagnostico(tmp):
    repo = novo_repo(tmp)
    (repo / "src/dts").mkdir()
    shutil.copy2(RAIZ / "src/dts/dts_mp4_dual.inc", repo / "src/dts/dts_mp4_dual.inc")
    base = commit_fixture(repo)
    alvo = repo / "src/dts/dts_mp4_dual.inc"
    txt = alvo.read_text(encoding="utf-8")
    assert "align_drops>128" in txt, "fixture dts_mp4_dual.inc mudou; atualize o teste"
    alvo.write_text(txt.replace("align_drops>128", "align_drops>129", 1), encoding="utf-8")
    touched, touched_err = gates.touched_src_paths(repo, base, os.environ.copy())
    assert touched_err is None, touched_err
    assert "src/dts/dts_mp4_dual.inc" in touched, touched
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"diagnóstico interno DTS não pode reprovar o gate:\n{detail}"
    assert "timestamps do not match" not in detail, detail
    print("ok  dts_mp4_dual.inc: diagnóstico interno sem falso positivo")


def teste_include_novo_em_diretorio_nao_rastreado(tmp):
    repo = novo_repo(tmp)
    base = commit_fixture(repo)
    pasta = repo / "src/novidades"
    pasta.mkdir()
    texto = "Nova opção sem tradução para esta página"
    (pasta / "211.inc").write_text(
        "static const NovItem ITENS_211[] = {\n"
        f'  {{ .frase = "{texto}", .linhas = 2 }},\n'
        "};\n",
        encoding="utf-8")
    touched, touched_err = gates.touched_src_paths(repo, base, os.environ.copy())
    assert touched_err is None, touched_err
    assert "src/novidades/211.inc" in touched, touched
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"include novo em diretório não rastreado passou no gate:\n{detail}"
    assert "src/novidades/211.inc:" in detail, detail
    print("ok  include novo em diretório não rastreado reprova")


def teste_include_com_nome_acentuado(tmp):
    repo = novo_repo(tmp)
    pasta = repo / "src/novidades"
    pasta.mkdir()
    original = "Abrir uma sala na página do título"
    novo = "Nova opção sem tradução para esta página"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{original}", "" }},\n', encoding="utf-8")
    alvo = pasta / "é.inc"
    alvo.write_text(
        "static const NovItem ITENS_ACENTO[] = {\n"
        f'  {{ .frase = "{original}", .linhas = 2 }},\n'
        "};\n",
        encoding="utf-8")
    base = commit_fixture(repo)
    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, novo, 1), encoding="utf-8")
    touched, touched_err = gates.touched_src_paths(repo, base, os.environ.copy())
    assert touched_err is None, touched_err
    assert "src/novidades/é.inc" in touched, touched
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"include com nome acentuado sem tradução passou no gate:\n{detail}"
    assert "src/novidades/é.inc:" in detail, detail
    print("ok  include com nome acentuado reprova com path Unicode")


def teste_diferencial_preexistente_passa_e_regressao_reprova(tmp):
    repo = novo_repo(tmp)
    pre = "Texto antigo do guia"
    traduzido = "Original traduzido"
    novo = "Frase nova sem chave"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{traduzido}", "" }},\n', encoding="utf-8")
    alvo = repo / "src/guia_mock.inc"
    alvo.write_text(
        "static void guia_mock(void) {\n"
        f'  txt_linha(0, "{pre}");\n'
        f'  txt_linha(0, "{traduzido}");\n'
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)

    alvo.write_text(
        "/* comentário extra deslocando a linha */\n"
        "static void guia_mock(void) {\n"
        f'  txt_linha(0, "{pre}");\n'
        f'  txt_linha(0, "{traduzido}");\n'
        "}\n",
        encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"achado pré-existente inalterado não pode reprovar o diff:\n{detail}"
    assert "pre-existing carried over" in detail, detail

    alvo.write_text(
        "static void guia_mock(void) {\n"
        f'  txt_linha(0, "{pre}");\n'
        f'  txt_linha(0, "{pre}");\n'
        f'  txt_linha(0, "{traduzido}");\n'
        "}\n",
        encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"duplicar achado pré-existente deveria reprovar:\n{detail}"
    assert "+1 over base 1" in detail, detail

    alvo.write_text(
        "static void guia_mock(void) {\n"
        f'  txt_linha(0, "{pre}");\n'
        f'  txt_linha(0, "{novo}");\n'
        "}\n",
        encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"frase nova sem tradução deveria reprovar:\n{detail}"
    assert novo in detail, detail
    assert pre not in detail, detail
    print("ok  diferencial sec1: pré-existente passa, duplicação ou frase nova reprova")


def teste_diferencial_sec2_preexistente_e_novo(tmp):
    repo = novo_repo(tmp)
    pre = "Faltam %d episódios"
    novo = "Novo erro %d de leitura"
    alvo = repo / "src/sec2_mock.c"
    alvo.write_text(
        "static void montar(char *b, unsigned long n, int k) {\n"
        f'  snprintf(b, n, "{pre}", k);\n'
        "  /* estável */\n"
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)

    alvo.write_text(
        "static void montar(char *b, unsigned long n, int k) {\n"
        f'  snprintf(b, n, "{pre}", k);\n'
        "  /* ajustado */\n"
        "}\n",
        encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"sec2 pré-existente não pode reprovar edição alheia no arquivo:\n{detail}"
    assert "pre-existing carried over" in detail, detail

    alvo.write_text(
        "static void montar(char *b, unsigned long n, int k) {\n"
        f'  snprintf(b, n, "{pre}", k);\n'
        f'  snprintf(b, n, "{novo}", k);\n'
        "}\n",
        encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"novo snprintf sem i18n deveria reprovar:\n{detail}"
    assert novo in detail, detail
    assert pre not in detail, detail
    print("ok  diferencial sec2: pré-existente passa e novo snprintf sem i18n reprova")


def teste_diferencial_remocao_chave_idioma_tab_reprova_arquivo_intocado(tmp):
    repo = novo_repo(tmp)
    chave = "Texto já traduzido no catálogo"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{chave}", "" }},\n', encoding="utf-8")
    (repo / "src/intocado.c").write_text(
        "static void desenhar(void) {\n"
        f'  txt_linha(0, "{chave}");\n'
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)

    (repo / "src/idioma_tab.h").write_text("", encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"remover chave usada por arquivo intocado deveria reprovar:\n{detail}"
    assert "src/intocado.c:" in detail, detail
    assert chave in detail, detail
    print("ok  diferencial idioma_tab.h: remoção de chave usada em arquivo intocado reprova")


def teste_diferencial_preexistente_em_path_unicode(tmp):
    repo = novo_repo(tmp)
    pasta = repo / "src/novidades"
    pasta.mkdir()
    pre = "Frase antiga sem tradução"
    original = "Abrir uma sala na página do título"
    novo = "Nova opção sem tradução para esta página"
    (repo / "src/idioma_tab.h").write_text(f'  {{ "{original}", "" }},\n', encoding="utf-8")
    alvo = pasta / "é.inc"
    alvo.write_text(
        "static const NovItem ITENS_ACENTO[] = {\n"
        f'  {{ .frase = "{pre}", .linhas = 2 }},\n'
        f'  {{ .frase = "{original}", .linhas = 2 }},\n'
        "};\n",
        encoding="utf-8")
    base = commit_fixture(repo)

    alvo.write_text("/* cabeçalho atualizado */\n" + alvo.read_text(encoding="utf-8"), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"pré-existente em path Unicode deveria passar:\n{detail}"

    alvo.write_text(alvo.read_text(encoding="utf-8").replace(original, novo, 1), encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL", f"nova frase em path Unicode deveria reprovar:\n{detail}"
    assert "src/novidades/é.inc:" in detail and novo in detail, detail
    print("ok  diferencial em path Unicode: pré-existente passa e regressão reprova")


def teste_diff_hex_prosa_e_tabelas_idioma(tmp):
    repo = novo_repo(tmp)
    (repo / "src/ajustes_ux_guia_dados.inc").write_text("static const char *G0 = \"ok\";\n", encoding="utf-8")
    (repo / "src/idioma_fr.h").write_text('  T("ok", "ok"),\n', encoding="utf-8")
    (repo / "src/idioma.h").write_text("int idioma_init(void);\n", encoding="utf-8")
    (repo / "src/teste_hex.c").write_text("static int v = 0;\n", encoding="utf-8")
    base = commit_fixture(repo)

    env = os.environ.copy()
    (repo / "src/ajustes_ux_guia_dados.inc").write_text(
        "static const char *G0 = \"ok\";\n"
        "static const char *G1 =\n"
        '  "Todo painel usa o mesmo material automático (vidro translúcido ou sólido #121316), '
        'com arte, arte borrada ou Luz ambiente atrás.";\n',
        encoding="utf-8")
    (repo / "src/idioma_fr.h").write_text(
        '  T("Vidro ou sólido #121316", "Verre ou uni #121316"),\n',
        encoding="utf-8")
    (repo / "src/idioma_tab.h").write_text(
        '  { "Vidro ou sólido #121316", "" },\n',
        encoding="utf-8")
    (repo / "src/idioma_xx.h").write_text(
        '  T("Vidro ou sólido #121316", "Sólido #121316"),\n',
        encoding="utf-8")

    st, _dt, detail = gates.audit_diff_hex(repo, base, None, True, env)
    assert st == "PASS", f"prosa explicativa e tabelas idioma_*.h deveriam passar em diff-hex:\n{detail}"

    casos_reprovados = [
        ("src/teste_hex.c", "unsigned c = 0x121316;\n"),
        ("src/teste_hex.c", 'const char *c = "#121316";\n'),
        ("src/teste_hex.c", 'snprintf(b, n, "#000000%02X", a);\n'),
        ("src/teste_hex.c", 'const char *css = "color: #121316;";\n'),
        ("src/teste_hex.c", 'const char *css2 = "border: 1px solid #121316";\n'),
        ("src/teste_hex.c", 'const char *html = "<div style=\'background:#121316\'>texto explicativo bem longo aqui</div>";\n'),
        ("src/teste_hex.c", 'const char *grad = "linear-gradient(to right, #121316, #000000)";\n'),
        ("src/teste_hex.c", 'const char *quoted = "texto explicativo bem longo usando \'#121316\' no meio da frase";\n'),
        ("src/idioma.h", "static const unsigned COR = 0x121316;\n"),
    ]
    for rel, snippet in casos_reprovados:
        alvo = repo / rel
        prev = alvo.read_text(encoding="utf-8")
        try:
            alvo.write_text(prev + snippet, encoding="utf-8")
            st, _dt, detail = gates.audit_diff_hex(repo, base, None, True, env)
            assert st == "FAIL", f"caso proibido passou em diff-hex ({rel}: {snippet.strip()}):\n{detail}"
        finally:
            alvo.write_text(prev, encoding="utf-8")
    print("ok  diff-hex: prosa explicativa e idioma_*.h passam; hex real e idioma.h reprovam")


def teste_ux_busca_indice_nao_e_tela(tmp):
    repo = novo_repo(tmp)
    alvo = repo / "src/ajustes_ux_dados.inc"
    alvo.write_text(
        "static void uxIndexar(char *indice, const char *busca) {\n"
        "  (void)indice; (void)busca;\n"
        "}\n",
        encoding="utf-8")
    base = commit_fixture(repo)

    com_busca = (
        "static void uxIndexar(char *indice, const char *busca) {\n"
        '  uxIndiceAcrescentar(indice, 128, "testar teste chave do da de of test key");\n'
        '  if (uxContem(busca, "remover")) return;\n'
        "}\n")
    alvo.write_text(com_busca, encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "PASS", f"helpers de busca em ajustes_ux_dados.inc não podem reprovar i18n:\n{detail}"

    alvo.write_text(com_busca + 'static void f(void) { txt_linha(0, "Frase nova sem chave"); }\n', encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL" and "Frase nova sem chave" in detail, detail

    alvo.write_text(com_busca + 'static void f(const char *busca) { if (uxContem(busca, "remover")) txt_linha(0, "Frase guardada sem chave"); }\n', encoding="utf-8")
    st, _dt, detail = audit(repo, base)
    assert st == "FAIL" and "Frase guardada sem chave" in detail, detail
    print("ok  uxIndiceAcrescentar/uxContem: índice de busca não gera falso positivo")


with tempfile.TemporaryDirectory(prefix="varredura-includes-") as tmp:
    teste_negcache(os.path.join(tmp, "neg"))
    teste_novidades_aninhado(os.path.join(tmp, "nov"))
    teste_novidades_percentual_traduzido(os.path.join(tmp, "pct"))
    teste_percentual_traduzido_fora_novidades(os.path.join(tmp, "pct-out"))
    teste_printf_depois_de_digito_exige_i18n(os.path.join(tmp, "printf"))
    teste_chave_em_literal_anterior_nao_esconde_printf(os.path.join(tmp, "chave"))
    teste_copia_printf_preserva_percentual(os.path.join(tmp, "copia"))
    teste_copia_printf_agrupada_preserva_percentual(os.path.join(tmp, "copia-grupo"))
    teste_rotulo_em_formato_composto_exige_i18n(os.path.join(tmp, "composto"))
    teste_concatenacao_compacta_exige_i18n(os.path.join(tmp, "compacta"))
    teste_formato_composto_contexto_lexico(os.path.join(tmp, "composto-lexico"))
    teste_isencao_literal_diagnostico(os.path.join(tmp, "tag-literal"))
    teste_i18n_de_irmao_nao_cobre_argumento_cru(os.path.join(tmp, "composto-irmaos"))
    teste_copia_anterior_nao_isenta_formato_seguinte(os.path.join(tmp, "copia-seguinte"))
    teste_path_unicode_modificado(os.path.join(tmp, "unicode"))
    teste_dts_diagnostico(os.path.join(tmp, "dts"))
    teste_include_novo_em_diretorio_nao_rastreado(os.path.join(tmp, "new"))
    teste_include_com_nome_acentuado(os.path.join(tmp, "acento"))
    teste_diferencial_preexistente_passa_e_regressao_reprova(os.path.join(tmp, "diff-sec1"))
    teste_diferencial_sec2_preexistente_e_novo(os.path.join(tmp, "diff-sec2"))
    teste_diferencial_remocao_chave_idioma_tab_reprova_arquivo_intocado(os.path.join(tmp, "diff-tab"))
    teste_diferencial_preexistente_em_path_unicode(os.path.join(tmp, "diff-unicode"))
    teste_diff_hex_prosa_e_tabelas_idioma(os.path.join(tmp, "diff-hex"))
    teste_ux_busca_indice_nao_e_tela(os.path.join(tmp, "ux-busca"))

print("varredura_includes: tudo ok")
PY
