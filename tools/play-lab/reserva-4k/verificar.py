#!/usr/bin/env python3
"""Confere os prazos publicados por outro cálculo, em ticks inteiros de 1/24000 s."""
import argparse
import csv
import hashlib
import json
import subprocess
from pathlib import Path

from reserva import MIB, REDES, ler, minimo_mbps

TICKS = 24_000
POR_MS = 24
ALVO = 2 * TICKS


def exigir(ok, mensagem):
    if not ok:
        raise ValueError(mensagem)


def entregue(t, perfil):
    """Capacidade acumulada multiplicada por TICKS, sem arredondar bytes."""
    total = anterior = 0
    for inicio, taxa in perfil:
        total += max(0, t - inicio * TICKS) * (taxa - anterior)
        anterior = taxa
    return total * 125_000


def saldo(perfil, inicio_ms, segundos, modelo, pacotes, eixo="dts"):
    inicio = inicio_ms * POR_MS
    if pacotes is None:
        taxa = {"fluido_49.46": 6_182_500, "fluido_52": 6_500_000}[modelo]
        fim = inicio + segundos * TICKS
        pontos = [inicio, fim] + [s * TICKS for s, _ in perfil if inicio < s * TICKS < fim]
        return min(entregue(t, perfil) - (t - inicio) * taxa for t in pontos)
    if inicio + pacotes[0][eixo] < 0:
        return None
    return min(entregue(inicio + p[eixo], perfil) - (int(p["pos"]) + int(p["size"])) * TICKS
               for p in pacotes[:segundos * 24])


def conferir_linha(linha, pacotes):
    modelo, rede = linha["modelo"], linha["rede"]
    perfil = REDES[rede]
    origem = f"{modelo} em {rede}"
    if pacotes:
        primeiro = pacotes[0]
        prefixo = int(primeiro["pos"]) + int(primeiro["size"])
        t = int(linha["quadro_ms"]) * POR_MS
        exigir(entregue(t - POR_MS, perfil) < prefixo * TICKS <= entregue(t, perfil), origem)
    else:
        exigir(not linha["quadro_ms"], origem)
    for campo, segundos, pronto, eixo in (
        ("cena_ms", 5, 0, "dts"), ("piso_pts_ms", 30, 0, "pts"),
        ("inicio_0_ms", 30, 0, "dts"), ("inicio_1MiB_ms", 30, MIB, "dts"),
        ("inicio_4MiB_ms", 30, 4 * MIB, "dts")
    ):
        minimo = int(linha[campo])
        for t in (minimo, minimo - 1):
            resultado = saldo(perfil, t, segundos, modelo, pacotes, eixo)
            ok = t >= 0 and resultado is not None and resultado + pronto * TICKS >= 0
            exigir(ok == (t == minimo), f"{origem}, prazo {campo} em {t} ms")
    margem = saldo(perfil, ALVO // POR_MS, 30, modelo, pacotes) // TICKS
    minimo = max(-margem, 0)
    exigir(int(linha["saldo_min_0_B"]) == margem, origem)
    exigir(int(linha["preparo_min_B"]) == minimo, origem)
    exigir(linha["cabe_4MiB"] == ("sim" if minimo <= 4 * MIB else "nao"), origem)
    exigir(int(linha["espera_extra_4MiB_ms"]) == max(0, int(linha["inicio_4MiB_ms"]) - 2000), origem)
    acrescimo = max(0, minimo - 4 * MIB)
    por_ms = perfil[0][1] * 125
    exigir(int(linha["preparo_extra_4MiB_ms"]) == (acrescimo + por_ms - 1) // por_ms, origem)


def verificar_cbr(arquivo):
    """Confere a sinalização de taxa constante do AVC, sem decodificar o vídeo."""
    comando = ["nice", "-n", "19", "ffmpeg", "-nostdin", "-v", "info", "-threads", "1",
               "-i", str(arquivo), "-map", "0:v:0", "-frames:v", "1", "-c:v", "copy",
               "-bsf:v", "trace_headers", "-f", "null", "-"]
    log = subprocess.run(comando, text=True, capture_output=True, check=True).stderr

    def campo(nome):
        falta = f"campo AVC ausente, {nome}"
        linha = next((s for s in log.splitlines() if nome in s and "trace_headers" in s), None)
        exigir(linha is not None, falta)
        return int(linha.rsplit("=", 1)[1])

    exigir(campo("nal_hrd_parameters_present_flag") == campo("cbr_flag[0]") == 1,
           "sinalização CBR ausente")
    taxa = (campo("bit_rate_value_minus1[0]") + 1) << (6 + campo("bit_rate_scale"))
    exigir(taxa == 52_000_000, "taxa declarada incorreta")
    print("Controle CBR confirmado no cabeçalho AVC, 52.000.000 bits/s.")


def conferir(pasta, tabela):
    somas = {nome: sha for sha, nome in (r.split() for r in (pasta / "somas.txt").read_text().splitlines())}
    dados = {}
    for nome in ("vbr", "vbv52"):
        arquivo = pasta / f"{nome}.mp4"
        probe = json.loads((pasta / f"{nome}.json").read_text())
        eventos = ler(probe)
        exigir(probe["streams"][0]["time_base"] == "1/24000", "base de tempo inesperada")
        exigir(arquivo.stat().st_size == eventos[-1].fim, "arquivo truncado")
        h = hashlib.sha256()
        with arquivo.open("rb") as f:
            cabeca = f.read(int(probe["packets"][0]["pos"]))
            exigir(0 < cabeca.find(b"moov") < cabeca.find(b"mdat"), "MP4 sem faststart")
            h.update(cabeca)
            for bloco in iter(lambda: f.read(1 << 20), b""):
                h.update(bloco)
        exigir(h.hexdigest() == somas[arquivo.name], "controle de bytes falhou")
        if nome == "vbv52":
            verificar_cbr(arquivo)
        dados[nome] = probe["packets"]
        cargas = [sum(int(p["size"]) for p in dados[nome][i:i + 24]) for i in range(0, 720, 24)]
        limites = [float(minimo_mbps(eventos, n * MIB)) for n in (0, 1, 4)]
        print(f"{nome} em 30 s, média {sum(cargas) / 30 / 125000:.6f} Mb/s, "
              f"extremos de 1 s {min(cargas) / 125000:.6f} e {max(cargas) / 125000:.6f}")
        print("Vazões mínimas com 0, 1 e 4 MiB em Mb/s", *limites)
    exigir(all((a["pts"], a["dts"]) == (b["pts"], b["dts"])
               for a, b in zip(dados["vbr"], dados["vbv52"])), "PTS ou DTS divergentes")
    esperados = {(modelo, rede) for modelo in (*dados, "fluido_49.46", "fluido_52") for rede in REDES}
    with tabela.open(newline="") as f:
        for linha in csv.DictReader(f):
            chave = linha["modelo"], linha["rede"]
            exigir(chave in esperados, "caso inesperado ou repetido")
            esperados.remove(chave)
            conferir_linha(linha, dados.get(chave[0]))
    exigir(not esperados, "tabela incompleta")
    print("24 cenários conferidos no prazo e um milissegundo antes.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pasta", type=Path)
    parser.add_argument("tabela", type=Path)
    args = parser.parse_args()
    conferir(args.pasta, args.tabela)
