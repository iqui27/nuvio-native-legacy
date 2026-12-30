#!/usr/bin/env python3
"""Compara os registros de K e A/B sem SDK, JVM, acesso ao Git ou à rede."""
import argparse
from hashlib import sha256
import importlib.util
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("controle_init", HERE.parent / "conferir.py")
k = importlib.util.module_from_spec(spec)
spec.loader.exec_module(k)
exigir, ler = k.exigir, k.ler
PK = "android/app/src/main/java/space/nuvio/nativelegacy/"
TESTE = "tools/play-lab/promocao-android/PromocaoTest.kt"


def sha(p):
    return sha256(p.read_bytes()).hexdigest()


def conferir_origem(pasta, variante):
    origem = json.loads((pasta / "origem.json").read_text())
    exigir(origem["revisao"] == k.K and origem["variante"] == variante, "Revisão", variante)
    exigir(len(origem["bancada"]) == 35 and origem["bancada"]["Limites.kt"] == sha(HERE / "Limites.kt"),
           "Lote", variante)
    nomes = ["teste.patch"] + (["fim.patch"] if variante == "B" else [])
    exigir(origem["deltas"] == {n:sha(HERE / n) for n in nomes}, "Deltas", variante)
    exigir(origem["bancada"]["padrao/PromocaoTest.kt"] == origem["ensaiado"][TESTE], "Teste", variante)
    for prefixo in ("", "padrao/"):
        exigir(origem["bancada"][prefixo + "common/HttpPreparo.kt"] ==
               origem["ensaiado"][PK + "HttpPreparo.kt"], "HTTP", variante)
    linha = dict(variante=variante, junit="4.13.2", testes="112", falhas="0", caso="-", codigo="0")
    if variante == "A":
        linha.update(falhas="1", caso="promocaoAposUltimoByteDoInitConservaLeitorAteEof", codigo="416")
    exigir(ler(pasta, "junit") == [linha], "JUnit", variante)
    return origem


def limites(pasta, corrigido):
    casos = ("video audio binario faixa parcial parcial_zero sem_tamanho total_invalido sem_total "
             "duplicado sem_alcance vary codificado html redirecionado rede cache progressivo "
             "audio_progressivo m4s truncado penultimo cancelado").split()
    linhas = ler(pasta, "limites")
    exigir([v["controle"] for v in linhas] == casos, "Ordem dos 23 controles HTTP")
    for i, v in enumerate(linhas):
        nome = v["controle"]
        pos = int(nome in ("faixa", "parcial", "total_invalido", "sem_total"))
        marca = {"parcial":414, "parcial_zero":414, "truncado":414, "penultimo":827,
                 "audio_progressivo":0}.get(nome, 828)
        aberto = {"parcial":413, "parcial_zero":414, "sem_tamanho":-1}.get(nome, 828 - pos)
        carga = k.CORPO[pos:]
        exigir((pos, marca, aberto, len(carga)) ==
               tuple(int(v[n]) for n in ("inicio", "marca", "aberto", "lidos")) and
               v["sha256"] == sha256(carga).hexdigest(), "Carga", nome)
        primeiro = "206@1" if pos else "206@0" if nome == "parcial_zero" else "200@0"
        if nome == "redirecionado":
            primeiro = "302|" + primeiro
        repetido = nome in ("parcial", "parcial_zero", "truncado", "penultimo", "audio_progressivo")
        if repetido:
            log, fim = primeiro + "|206@" + str(marca), "eof"
        elif nome == "cancelado":
            log, fim = primeiro, "InterruptedIOException"
        elif nome == "m4s" or i < 4 and corrigido:
            log, fim = primeiro, "eof"
        else:
            log, fim = primeiro + "|416@828", "http416"
        exigir((v["http"], v["fim"]) == (log, fim), "Sequência HTTP", nome, log, fim)
        total = 2 if repetido else 1
        exigir((total, total, len(carga), 0) ==
               tuple(int(v[n]) for n in ("iniciadas", "encerradas", "trafego", "reservas")),
               "Transferências", nome)


def conferir(pasta):
    original = HERE.parent / "resultados"
    k.validar(original)
    k.validar_extrator(original)
    a, b = pasta / "A", pasta / "B"
    am, bm = conferir_origem(a, "A"), conferir_origem(b, "B")
    for nome in ("revisao", "entradas", "leitor", "promovido"):
        exigir(am[nome] == bm[nome], "Origem comum", nome)
    for arquivo in ("NvPlayer.kt", "HttpPreparo.kt"):
        exigir(am["entradas"][PK + arquivo] == am["ensaiado"][PK + arquivo] != bm["ensaiado"][PK + arquivo],
               "Fonte", arquivo)
    exigir(am["ensaiado"][TESTE] == bm["ensaiado"][TESTE], "Testes iguais")
    alterados = {n for n, h in am["bancada"].items() if bm["bancada"].get(n) != h}
    exigir(alterados == {"conferir.py", "common/OrigemPlayer.kt", "common/HttpPreparo.kt",
                          "padrao/common/OrigemPlayer.kt", "padrao/common/HttpPreparo.kt"}, "Diferenças A/B")
    for nome in ("init.json", "dependencias.json", "sobreposicao.csv"):
        exigir(sha(original / nome) == sha(a / nome) == sha(b / nome), "Referência", nome)
    for nome in ("eventos", "http", "extrator", "http_extrator"):
        exigir(ler(original, nome) == ler(a, nome), "A não reproduziu K", nome)
    for nome, ids, coluna in [("eventos", {"7", "9", "18"}, "http"),
                               ("extrator", {"4", "24"}, "http_extrator")]:
        antes, depois = ler(a, nome), ler(b, nome)
        for v in antes:
            if v["id"] not in ids:
                continue
            exigir(v["recurso"] == "mp4" and v["etapa"] == "completo" and v["gets"] == "2",
                   "Gatilho", nome, v["id"])
            if nome == "eventos":
                exigir(v["codigo"] == "416" and v["fim"] == "http", "416 ausente", v["id"])
                v.update(fim="eof", causa="-", codigo="0", gets="1", iniciando="1")
            else:
                exigir(v["fim"] == v["reentrada"] == "http416" and v["proximo_pedido"] == "8",
                       "Consulta do extrator", v["id"])
                v.update(fim="eof", gets="1", reentrada="-", acumulado="0", reinicio="-", total_gets="1",
                         reler="0", sha_reler=sha256(b"").hexdigest(), iniciando="1",
                         iniciadas="1", encerradas="1", trafego=v["lidos"])
        exigir(antes == depois, "Mudança inesperada", nome)
        desejado = [p for p in ler(a, coluna) if p["id"] not in ids or p["ordem"] == "1"]
        exigir(desejado == ler(b, coluna), "GET adicional ou ausente", coluna)
    limites(a, False)
    limites(b, True)
    print("A e B conferidos. 84 transportes, 3 pares, 40 extrações e 23 limites HTTP por lado.")
    print("GET do transporte 99 → 96. GET inicial nas extrações 50 → 48. EOF normal 38 → 40.")
    print("JUnit na mesma suíte 111/112 → 112/112. As duas respostas 206 parciais continuaram no byte 414.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pasta", type=Path, nargs="?", default=HERE / "resultados")
    conferir(parser.parse_args().pasta)
