#!/usr/bin/env python3
"""Separa custo do seek para zero, manifestos e inicialização no catálogo sintético."""

import argparse
import csv
from concurrent.futures import ThreadPoolExecutor
from http.client import HTTPConnection
import itertools
import json
from pathlib import Path
import re
import time
import xml.etree.ElementTree as ET

from medir import ARQUIVOS, medir

ATRASO = 300


def mapa(nome):
    # Só a coleção local de preparar.py. Nenhum comando recebido do manifesto
    # seleciona o host, a pasta, um segmento de mídia ou um item de outra obra.
    pasta = "/" + nome[-1] + "/"
    raiz = "/" + ARQUIVOS[nome]
    listas = {pasta + "media_0.m3u8", pasta + "media_1.m3u8"} if nome.startswith("hls") else set()
    init = {pasta + "init-stream0.m4s", pasta + "init-stream1.m4s"}
    return raiz, listas, init


def aquecer(http, nome):
    dados = {}
    raiz, listas, init = mapa(nome)
    pasta = raiz.rsplit("/", 1)[0] + "/"

    def obter(recurso):
        if recurso not in {raiz} | listas | init:
            raise ValueError("Pedido inesperado no preparo")
        c = HTTPConnection(*http.server_address, timeout=5)
        try:
            c.request("GET", recurso)
            res = c.getresponse()
            corpo = res.read(16385)
            if (res.status != 200 or not 0 < len(corpo) <= 16384
                    or corpo != http.arquivos[recurso].read_bytes()):
                raise ValueError("Resposta de preparo inválida")
            return recurso, corpo
        finally:
            c.close()

    dados.update([obter(raiz)])
    texto = dados[raiz].decode("utf-8")
    with ThreadPoolExecutor(max_workers=2) as rede:
        if listas:
            refs = {pasta + x for x in texto.splitlines() if x and not x.startswith("#")}
            refs.update(pasta + x for x in re.findall(r'URI="([^"]+)"', texto))
            if refs != listas:
                raise ValueError("HLS fora da seleção prevista")
            dados.update(rede.map(obter, sorted(refs)))
            refs = {pasta + x for uri in listas
                    for x in re.findall(r'#EXT-X-MAP:URI="([^"]+)"', dados[uri].decode())}
        else:
            refs = set()
            for rep in ET.fromstring(texto).findall(".//{*}Representation"):
                template = rep.find("{*}SegmentTemplate")
                link = template.attrib["initialization"].replace("$RepresentationID$", rep.attrib["id"])
                refs.add(pasta + link)
        if refs != init:
            raise ValueError("Faltou o mapa de uma trilha")
        dados.update(rede.map(obter, sorted(refs)))
    if len(dados) != len(http.gets) or any(g["status"] != 200 for g in http.gets):
        raise ValueError("Quantidade inesperada de consultas ao servidor")
    return dados


def plano_inicial(piloto):
    for rep in range(1 if piloto else 6):
        for j in range(len(ARQUIVOS)):
            nome = list(ARQUIVOS)[(rep+j) % len(ARQUIVOS)]
            for t in (("0",) if nome == "mp4" else ("0", "10.5")):
                modos = ["direto"]
                if t == "0":
                    modos.append("busca_zero")
                if nome != "mp4":
                    modos.append("preparo")
                possibilidades = list(itertools.permutations(modos))
                for pos, modo in enumerate(possibilidades[rep % len(possibilidades)]):
                    yield nome, t, rep + 1, pos + 1, modo


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("pasta", type=Path)
    p.add_argument("prova", type=Path)
    p.add_argument("saida", type=Path)
    p.add_argument("--piloto", action="store_true")
    a = p.parse_args()
    a.saida.mkdir()
    provas = json.loads(a.prova.read_text())
    with (a.saida / "inicializacao.csv").open("x", newline="") as f, (a.saida / "http.csv").open("x", newline="") as g:
        for n, (nome, t, rep, pos, modo) in enumerate(plano_inicial(a.piloto), 1):
            memoria = {}
            preco = {"antes_us": 0, "antes_gets": 0, "antes_bytes": 0}

            def anterior(http, nome):
                memoria.update(aquecer(http, nome))
                preco["antes_us"] = (time.monotonic_ns() - http.inicio) // 1000
                preco["antes_gets"] = len(memoria)
                preco["antes_bytes"] = sum(map(len, memoria.values()))
                return memoria

            dados, pedidos = medir(a.pasta, provas, nome, t, ATRASO,
                                   sem_busca=(modo != "busca_zero" and t == "0"),
                                   preparar=anterior if modo == "preparo" else None)
            rede = [r for r in pedidos if r["recurso"] not in memoria]
            total = dict(id=n, formato=nome, posicao_s=t, rodada=rep, ordem=pos, modo=modo,
                         **preco, **dados, origem_gets=len(rede) + preco["antes_gets"],
                         origem_bytes=sum(r["escritos"] for r in rede) + preco["antes_bytes"])
            if n == 1:
                series = csv.DictWriter(f, list(total), lineterminator="\n")
                acessos = csv.DictWriter(g, ["id", "memoria", "recurso", "inicio_us", "status",
                                           "inicio", "fim_exclusivo", "escritos"], lineterminator="\n")
                series.writeheader()
                acessos.writeheader()
            series.writerow(total)
            acessos.writerows(dict(id=n, memoria=int(r["recurso"] in memoria), **r) for r in pedidos)
            f.flush()
            g.flush()
            print(n, nome, t, modo, dados["mesmo_quadro"], dados["quadro_us"], dados["gets"], flush=True)


if __name__ == "__main__":
    main()
