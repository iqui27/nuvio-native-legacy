#!/usr/bin/env python3
"""Recalcula grade, lacunas, cobertura e comparação com o MP4, sem abrir mídia."""

import argparse
import csv
import json
from pathlib import Path
import re

from conferir import conferir, ler, verificar_filme
from medir import ARQUIVOS
from qualidade import JANELA, POSICOES


def verificar_tempo(d, duracao):
    n = d["blocos"]
    testar = lambda h: re.fullmatch("[0-9a-f]{64}", h)
    conferir(testar(d["sha256"]) and testar(d["primeiro"]) and 0 < n <= 3000, "Hash ou número de blocos")
    duracoes = dict(d["duracoes_atipicas"])
    lacunas = {i: (t, dt) for i, t, dt in d["lacunas"]}
    conferir(len(duracoes) == len(d["duracoes_atipicas"]) and all(0 <= i < n for i in duracoes),
             "Índice de duração inválido")
    conferir(len(lacunas) == len(d["lacunas"]) and all(0 < i < n for i in lacunas),
             "Índice de lacuna inválido")
    instante = unidades = inteiros = 0
    for i in range(n):
        if i in lacunas:
            t, dt = lacunas[i]
            conferir(t == instante and dt != 0, "Intervalo fora da sequência")
            instante += dt
        dur = duracoes.get(i, duracao)
        conferir(0 <= instante < JANELA and 0 < dur, "Bloco fora da janela")
        unidades += min(JANELA - instante, dur)
        instante += dur
        inteiros += instante <= JANELA
    conferir(instante >= JANELA and d["unidades"] == unidades and d["completos"] == inteiros,
             "Cobertura incorreta")


def verificar_av(dados, midia):
    plano = [(v, nome, t) for v, tempos in [("padrao", POSICOES), ("sem_lista", ("direto",))]
             for nome in ARQUIVOS if not (v == "sem_lista" and nome == "mp4") for t in tempos]
    conferir(len(dados) == len(plano) == 24 and
             [(r["variante"], r["via"], r["posicao"]) for r in dados] == plano, "Série A/V incompleta")
    entradas = {}
    ref = {r["posicao"]: r for r in dados if r["via"] == "mp4"}
    resultado = []
    for r in dados:
        modo, via, pos = r["variante"], r["via"], r["posicao"]
        e, a, v = r["entrada"], r["audio"], r["video"]
        conferir(entradas.setdefault((modo, via), e) == e, "Entrada mudou entre os pontos")
        for tipo in ("audio", "video"):
            trilha = e[tipo]
            modelo = midia["mp4"][tipo]
            conferir(trilha["pacotes"] == modelo["pacotes"] and trilha["sha256"] == modelo["sha256"],
                     f"Identidade dos pacotes de {tipo}")
            descartes = trilha["descartes"]
            conferir(len({i for i, _, _ in descartes}) == len(descartes) and
                     all(0 <= i < trilha["pacotes"] and n >= 0 and fim >= 0 for i, n, fim in descartes),
                     "Descarte inválido")
            conferir(all(0 <= i < trilha["pacotes"] - 1 and dur > 0
                         for i, dur in trilha["intervalos_atipicos"]), "Intervalo de pacote inválido")
            if modo == "padrao":
                conferir(not trilha["intervalos_atipicos"] and
                         abs(trilha["inicio"] - modelo["inicio_us"] * 48000 / 1e6) < 1,
                         f"Relógio de entrada de {tipo}")
        verificar_tempo(a, 1024)
        verificar_tempo(v, 2000)
        base = ref[pos]
        if via == "mp4":
            confirmar = midia["quadros"]["0" if pos == "direto" else pos]
            conferir(v["primeiro"] == confirmar and v["blocos"] == v["completos"] == 720,
                     "Referência de vídeo divergente")
        resultado.append(dict(
            variante=modo, via=via, posicao=pos, descartes=len(e["audio"]["descartes"]),
            pts_pcm=a["inicio"], pts_video=v["inicio"], diferenca_inicial=a["inicio"] - v["inicio"],
            blocos_video=v["blocos"], primeiro_video_igual=int(v["primeiro"] == base["video"]["primeiro"]),
            video_igual=int(v["sha256"] == base["video"]["sha256"]), saltos_video=len(v["lacunas"]),
            intervalos_video=len(v["duracoes_atipicas"]), blocos_audio=a["blocos"],
            primeiro_pcm_igual=int(a["primeiro"] == base["audio"]["primeiro"]),
            pcm_inteiros_iguais=int(a["sha256"] == base["audio"]["sha256"]),
            lacunas=sum(dt > 0 for _, _, dt in a["lacunas"]),
            sem_amostra=sum(max(0, dt) for _, _, dt in a["lacunas"]),
            sobreposicao=sum(max(0, -dt) for _, _, dt in a["lacunas"]), amostras=a["unidades"]))
    return resultado


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("pasta", nargs="?", type=Path, default=Path(__file__).parent)
    p.add_argument("--gerar", action="store_true")
    a = p.parse_args()
    midia = json.loads((a.pasta / "midia.json").read_text())
    verificar_filme(midia)
    linhas = [json.loads(l) for l in (a.pasta / "av.jsonl").read_text().splitlines()]
    tabela = verificar_av(linhas, midia)
    saida = a.pasta / "av.csv"
    if a.gerar:
        with saida.open("x", newline="") as f:
            w = csv.DictWriter(f, list(tabela[0]), lineterminator="\n")
            w.writeheader()
            w.writerows(tabela)
    conferir(ler(saida) == [{k: str(v) for k, v in r.items()} for r in tabela], "Quadro A/V divergente")
    print("Testes de 30 s de mídia", len(tabela))
    print("Vídeo igual por hash", sum(r["video_igual"] for r in tabela))
    print("Saídas com lacunas de PCM", sum(r["lacunas"] > 0 for r in tabela))


if __name__ == "__main__":
    main()
