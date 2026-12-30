#!/usr/bin/env python3
"""Confere o CSV, os pares e o resumo sem iniciar servidores nem acessar a rede."""
import argparse
import csv
import itertools
import json
import math
from pathlib import Path
import re
import statistics


PROTOCOLOS = ("1.1", "2", "3")
TAMANHOS = (65536, 1048576)
FASES = ("frio", "reuso", "seguinte")
BLOCOS = 60
COLUNAS = (
    "bloco", "ordem", "protocolo", "negociado", "fase", "inicio", "fim",
    "arquivo_bytes", "http", "recebidos", "conteudo_ok", "num_connects",
    "mesma_conexao", "ttfb_ms", "total_ms",
)


def agenda():
    ordens = tuple(itertools.permutations(PROTOCOLOS))
    for i in range(BLOCOS):
        tamanhos = TAMANHOS if (i // len(ordens)) % 2 == 0 else TAMANHOS[::-1]
        for j, tamanho in enumerate(tamanhos):
            for k, versao in enumerate(ordens[i % len(ordens)]):
                yield i + 1, 3 * j + k + 1, versao, tamanho


def intervalo(tamanho, fase):
    inicio = tamanho * (2 if fase == "seguinte" else 1)
    return inicio, inicio + tamanho - 1, tamanho * 3


def micros(valor):
    if not isinstance(valor, str) or not re.fullmatch(r"(?:0|[1-9][0-9]{0,3})\.[0-9]{3}", valor):
        raise ValueError("tempo em ms inválido")
    return int(valor.replace(".", ""))


def p50(valores):
    return statistics.median(valores) / 1000


def p95(valores):
    return sorted(valores)[(95 * len(valores) + 99) // 100 - 1] / 1000


def resumir(linhas):
    """Os campos de tempo entram em ms com três casas. Os cálculos usam µs."""
    linhas = iter(linhas)
    dados = {(t, v, f): [] for t in TAMANHOS for v in PROTOCOLOS for f in FASES}
    for bloco, ordem, versao, tamanho in agenda():
        for fase in FASES:
            linha = next(linhas, None)
            inicial = int(fase == "frio")
            esperado = (bloco, ordem, versao, versao, fase, *intervalo(tamanho, fase),
                        206, tamanho, 1, inicial, 1 - inicial)
            if (not linha or tuple(linha) != COLUNAS or
                    any(linha[c] != str(v) for c, v in zip(COLUNAS, esperado))):
                raise ValueError(f"registro inválido no bloco {bloco}, ordem {ordem}, fase {fase}")
            ttfb, total = micros(linha["ttfb_ms"]), micros(linha["total_ms"])
            if not 0 < ttfb <= total <= 8_000_000:
                raise ValueError("ordem dos tempos ou limite da operação inválido")
            dados[tamanho, versao, fase].append((ttfb, total))
    if next(linhas, None) is not None:
        raise ValueError("sobraram registros")

    def serie(t, v, f, i):
        return [tempos[i] for tempos in dados[t, v, f]]

    def delta(a, b):
        return [x - y for x, y in zip(a, b, strict=True)]

    por_fase = []
    for tamanho, versao, fase in dados:
        linha = dict(bytes=tamanho, protocolo=versao, fase=fase, n=BLOCOS)
        for i, nome in enumerate(("ttfb", "total")):
            valores = serie(tamanho, versao, fase, i)
            linha[nome + "_p50_ms"] = p50(valores)
            linha[nome + "_p95_ms"] = p95(valores)
            if fase == "reuso":
                ganhos = delta(serie(tamanho, versao, "frio", i), valores)
                linha[nome + "_economia_pareada_p50_ms"] = p50(ganhos)
                linha[nome + "_pares_com_economia"] = sum(g > 0 for g in ganhos)
        por_fase.append(linha)

    protocolos = []
    for tamanho, fase in itertools.product(TAMANHOS, FASES[:2]):
        for a, b in itertools.combinations(PROTOCOLOS, 2):
            linha = dict(bytes=tamanho, fase=fase, de=a, para=b, n=BLOCOS)
            for i, nome in enumerate(("ttfb", "total")):
                ganhos = delta(serie(tamanho, a, fase, i), serie(tamanho, b, fase, i))
                linha[nome + "_economia_pareada_p50_ms"] = p50(ganhos)
                linha[nome + "_pares_com_economia"] = sum(g > 0 for g in ganhos)
            protocolos.append(linha)
    return {"blocos": BLOCOS, "get_206": sum(map(len, dados.values())),
            "por_fase": por_fase, "troca_de_protocolo": protocolos}


def ler_json(arquivo):
    def unicos(pares):
        registro = dict(pares)
        if len(registro) != len(pares):
            raise ValueError("campo JSON duplicado")
        return registro

    return json.loads(arquivo.read_text(encoding="utf-8"), object_pairs_hook=unicos)


def conferir(pasta):
    with (pasta / "amostras.csv").open(encoding="utf-8", newline="") as f:
        leitor = csv.DictReader(f, strict=True)
        if leitor.fieldnames != list(COLUNAS):
            raise ValueError("cabeçalho do CSV inválido")
        resumo = resumir(leitor)
    gravado = ler_json(pasta / "resumo.json")
    if json.dumps(resumo, sort_keys=True) != json.dumps(gravado, sort_keys=True):
        raise ValueError("resumo divergente das amostras")
    return resumo


def positivo(valor):
    return type(valor) in (int, float) and math.isfinite(valor) and valor > 0


def conferir_controle(pasta):
    """O roteiro de referência só guarda tempos por protocolo."""
    controle = ler_json(pasta / "controle-original.json")
    if (set(controle) != {"unsupported_by_curl", "protocols"} or
            controle["unsupported_by_curl"] != [] or
            set(controle["protocols"]) != set(PROTOCOLOS)):
        raise ValueError("controle de protocolos incompleto")
    for dados in controle["protocols"].values():
        if set(dados) != {"median_ttfb_ms", "samples"} or len(dados["samples"]) != 6:
            raise ValueError("faltam medições do controle")
        tempos = []
        for amostra in dados["samples"]:
            if (set(amostra) != {"ttfb_ms", "total_ms"} or
                    not all(positivo(v) for v in amostra.values()) or
                    not amostra["ttfb_ms"] <= amostra["total_ms"] <= 3000):
                raise ValueError("tempos inválidos no controle")
            tempos.append(amostra["ttfb_ms"])
        if round(statistics.median(tempos), 3) != dados["median_ttfb_ms"]:
            raise ValueError("mediana incorreta no controle")


def conferir_carga(pasta):
    dados = ler_json(pasta / "carga.json")
    campos = {"vcpus_vm", "vcpus_afinidade", "ocupacao_vm_pct", "ocupacao_selecao_pct",
              "duracao_ms", "cpu_usuario_ms", "cpu_sistema_ms"}
    if (set(dados) != campos or not all(positivo(v) for v in dados.values()) or
            dados["vcpus_afinidade"] > dados["vcpus_vm"] or
            max(dados["ocupacao_vm_pct"], dados["ocupacao_selecao_pct"]) > 100):
        raise ValueError("dados de carga inválidos")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pasta", nargs="?", type=Path, help="somente uma nova coleta")
    pasta = parser.parse_args().pasta
    if pasta:
        res = conferir(pasta)
        print(f"OK, {res['get_206']} respostas 206, {res['blocos']} blocos e resumo conferidos")
    else:
        raiz = Path(__file__).resolve().parent
        conferir_controle(raiz)
        total = 0
        for pasta in (raiz, raiz / "replica"):
            conferir_carga(pasta)
            total += conferir(pasta)["get_206"]
        print(f"OK, {total} respostas 206 nas duas rodadas e 18 tempos de controle")
