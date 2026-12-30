#!/usr/bin/env python3
"""Piso da transferência de um fluxo contínuo e prazos dos pacotes em um MP4."""
from __future__ import annotations

import argparse
import csv
import json
from fractions import Fraction as F
from math import ceil, floor
from pathlib import Path
from typing import NamedTuple

MIB = 1 << 20
MBIT = 125_000  # Bytes em 1 megabit decimal.
ALVO = 2
CENA = 5
JANELA = 30
FPS = 24
REDES = {
    "23": ((0, 23),), "36": ((0, 36),), "52": ((0, 52),), "80": ((0, 80),),
    "buraco": ((0, 52), (6, 0), (10, 52)),
    "queda": ((0, 80), (5, 23)),
}


CAMPOS = ["modelo", "rede", "quadro_ms", "cena_ms", "piso_pts_ms", "inicio_0_ms",
          "inicio_1MiB_ms", "inicio_4MiB_ms", "espera_extra_4MiB_ms",
          "preparo_extra_4MiB_ms", "saldo_min_0_B", "preparo_min_B", "cabe_4MiB"]


class Rede:
    """Pares de tempo desde o clique e vazão útil em Mb/s, sem RTT."""
    def __init__(self, perfil):
        if (not perfil or perfil[0][0] != 0 or perfil[-1][1] <= 0
                or any(r < 0 for _, r in perfil)
                or any(a >= b for (a, _), (b, _) in zip(perfil, perfil[1:]))):
            raise ValueError("perfil inválido ou sem recuperação final")
        self.partes = []
        total = 0
        for i, (t, mbps) in enumerate(perfil):
            if i:
                anterior, taxa, _ = self.partes[-1]
                total += (t - anterior) * taxa
            self.partes.append((t, mbps * MBIT, total))

    def bytes_ate(self, t):
        for comeco, taxa, anterior in reversed(self.partes):
            if t >= comeco:
                return anterior + (t - comeco) * taxa
        return 0

    def chegada(self, quantidade):
        """Primeiro instante de entrega, inclusive na borda de uma interrupção."""
        if quantidade <= 0:
            return F(0)
        for comeco, taxa, anterior in reversed(self.partes):
            if quantidade > anterior:
                return comeco + F(quantidade - anterior, taxa)
        raise AssertionError("perfil incompleto")


def continuo(rede, taxa, janela, pronto=0):
    """Tempo mínimo de espera para uma demanda perfeitamente uniforme."""
    fim = rede.chegada(taxa * janela - pronto)
    candidatos = [F(0), fim - janela]
    # O saldo é linear entre mudanças de vazão. Basta testar os extremos.
    for t, _, recebido in rede.partes:
        if t < fim:
            candidatos.append(t - F(pronto + recebido, taxa))
    return max(candidatos)


def saldo_continuo(rede, taxa, inicio=ALVO, janela=JANELA):
    pontos = [inicio, inicio + janela]
    pontos += [t for t, _, _ in rede.partes if inicio < t < inicio + janela]
    return min(rede.bytes_ate(t) - taxa * (t - inicio) for t in pontos)


class Pacote(NamedTuple):
    pts: F
    dts: F
    fim: int  # Primeiro byte após o pacote, contando o prefixo do MP4.


def ler(probe):
    """Rejeita corte de GOP, mudança de cadência, buracos e ordem incorreta."""
    if len(probe["streams"]) != 1:
        raise ValueError("esperado um único fluxo de vídeo")
    s = probe["streams"][0]
    if ((s["codec_type"], s["codec_name"], s["width"], s["height"], s["pix_fmt"],
         s["color_space"], F(s["r_frame_rate"])) !=
            ("video", "h264", 3840, 2160, "yuv420p", "bt709", FPS)):
        raise ValueError("formato de vídeo inesperado")
    base = F(s["time_base"])
    eventos = []
    bruto = probe["packets"]
    if len(bruto) != FPS * 32 or not s["has_b_frames"]:
        raise ValueError("duração ou reordenação inesperada")
    fim = int(bruto[0]["pos"])
    for i, item in enumerate(bruto):
        pts, dts = (int(item[c]) * base for c in ("pts", "dts"))
        tamanho = int(item["size"])
        if (int(item["pos"]) != fim or fim <= 0 or tamanho <= 0 or dts > pts
                or int(item["duration"]) * base != F(1, FPS)
                or (i and dts != eventos[-1].dts + F(1, FPS))):
            raise ValueError(f"pacote inválido na posição {i}")
        if i in (0, CENA * FPS, JANELA * FPS) and (
                "K" not in item["flags"] or pts != F(i, FPS)):
            raise ValueError("corte fora de quadro-chave")
        fim += tamanho
        eventos.append(Pacote(pts, dts, fim))
    if fim != int(probe["format"]["size"]):
        raise ValueError("tamanho final incorreto")
    for segundos in (CENA, JANELA, 32):
        n = segundos * FPS
        if sorted(p.pts for p in eventos[:n]) != [F(i, FPS) for i in range(n)]:
            raise ValueError("PTS ausente, duplicado ou fora da janela")
    return eventos


def por_pacote(rede, eventos, pronto=0, *, usar_pts=False):
    # A ordem é sempre de decodificação, inclusive no limite otimista por PTS.
    return max(F(0), max(rede.chegada(p.fim - pronto) - (p.pts if usar_pts else p.dts)
                         for p in eventos))


def saldo_pacotes(rede, eventos, inicio=ALVO):
    return min(rede.bytes_ate(inicio + p.dts) - p.fim for p in eventos)


def minimo_mbps(eventos, pronto=0):
    """Vazão constante mínima em Mb/s para cumprir o alvo em todos os DTS."""
    return max(F(0), max(F(p.fim - pronto, ALVO + p.dts) / MBIT
                         for p in eventos[:JANELA * FPS]))


def linha(nome, perfil, eventos=None, taxa=None):
    rede = Rede(REDES[perfil])
    if eventos is None:
        def espera(segundos, pronto=0):
            return continuo(rede, taxa, segundos, pronto)

        primeiro = None  # O modelo de fluido não contém quadros.
        saldo = saldo_continuo(rede, taxa)
        otimista = espera(JANELA)
    else:
        def espera(segundos, pronto=0):
            return por_pacote(rede, eventos[:segundos * FPS], pronto)

        primeiro = rede.chegada(eventos[0].fim)
        saldo = saldo_pacotes(rede, eventos[:JANELA * FPS])
        otimista = por_pacote(rede, eventos[:JANELA * FPS], usar_pts=True)
    t0, t1, t4 = (espera(JANELA, m * MIB) for m in (0, 1, 4))
    precisa = max(0, ceil(-saldo))
    if any((t <= ALVO) != (precisa <= m * MIB) for t, m in ((t0, 0), (t1, 1), (t4, 4))):
        raise AssertionError("os critérios de saldo e tempo divergiram")
    adicional = max(0, precisa - 4 * MIB)
    valores = (primeiro, espera(CENA), otimista, t0, t1, t4, max(0, t4 - ALVO),
               F(adicional, rede.partes[0][1]))
    # Arredondar os prazos para cima evita classificar 2,0001 s como 2 s.
    return [nome, perfil, *["" if v is None else ceil(v * 1000) for v in valores],
            floor(saldo), precisa, "sim" if t4 <= ALVO else "nao"]


def tabela(pasta):
    yield CAMPOS
    for taxa in (F("49.46"), F("52")):
        for rede in REDES:
            yield linha(f"fluido_{float(taxa):g}", rede, taxa=taxa * MBIT)
    referencia = None
    for nome in ("vbr", "vbv52"):
        dados = json.loads((pasta / f"{nome}.json").read_text())
        eventos = ler(dados)
        tempos = [(p.pts, p.dts) for p in eventos]
        if referencia is not None and tempos != referencia:
            raise ValueError("os vídeos não têm a mesma linha do tempo")
        referencia = tempos
        for rede in REDES:
            yield linha(nome, rede, eventos)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pasta", type=Path)
    parser.add_argument("saida", type=Path)
    args = parser.parse_args()
    linhas = list(tabela(args.pasta))
    with args.saida.open("x", newline="") as out:
        csv.writer(out, lineterminator="\n").writerows(linhas)
