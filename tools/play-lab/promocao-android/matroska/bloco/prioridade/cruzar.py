"""Análise offline conjunta de P e do controle U, preservando os pares N/P."""
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

from analise import MIB, conferir, decompor, parear
from serie import ALVOS, REDES


def separar(linhas):
    grupos = defaultdict(lambda: defaultdict(dict))
    for r in linhas:
        k = (r["taxa_mib"], r["atraso_ms"], r["perfil"])
        if k in REDES:
            grupos[(*k, r["lado"])][r["bloco"], r["posicao"]][r["alvo_us"]] = r
    for g in grupos.values():
        assert all(tuple(leituras) == ALVOS for leituras in g.values())
    return grupos


def tempo(linha, campo="instante_ns"):
    return linha[campo] / 10**6


def vazao(r):
    intervalo = r["ate128_ns"] - r["ate32_ns"]
    return (r["ate128_bytes"] - r["ate32_bytes"]) * 10**9 / intervalo / MIB


def cruzar(np, unica):
    assert {r["lado"] for r in np} == {"N", "P"}
    assert {r["lado"] for r in unica} == {"U"}
    linhas = np + unica
    for alvo in ALVOS:
        g = [r for r in linhas if r["alvo_us"] == alvo]
        for k in ("videos", "audios", "video_us", "audio_us", "pts_video_us", "bytes",
                  "sha256", "sequencia", "total", "cues", "cursor"):
            assert len({r[k] for r in g}) == 1, (alvo, k)
    grupos = separar(linhas)
    for rede in REDES:
        for lado in "NPU":
            assert len(grupos[(*rede, lado)]) == (2 if lado == "U" else 4)
    # Igualdade de faixas necessárias. Não exigir igualdade na fila especulativa
    # que só se torna um GET se o servidor a vir antes de um cancelamento.
    for (mib, atraso, perfil, lado), sessoes in grupos.items():
        for g in sessoes.values():
            inicial, final = g[0], g[ALVOS[-1]]
            esperas = decompor(inicial["esperas"])
            if lado != "U":
                assert [e[0] for e in esperas] == [
                    e[0] for e in decompor(grupos[mib, atraso, perfil, "N"][1, 1][0]["esperas"])]
            assert final["contatos"] == len(esperas)
            assert final["inicio_ideal_ns"] >= inicial["instante_ns"]
            assert final["inicio_ideal_ns"] <= final["instante_ns"]
            for campo in ("primeiro_ns", "primeiro_bytes", "ate32_ns", "ate32_bytes",
                          "ate128_ns", "ate128_bytes", "extrator_primeiro_ns", "extrator128_ns",
                          "liberou_ns", "prioridade", "limite_individual_bps"):
                assert all(r[campo] == inicial[campo] for r in g.values())
    return grupos


def resumir(grupos):
    for (mib, atraso, perfil, lado), sessoes in sorted(grupos.items()):
        g = list(sessoes.values())
        finais = [s[ALVOS[-1]] for s in g]
        taxas = [vazao(r) for r in finais]
        esperas = [decompor(r["esperas"]) for r in finais]
        r = dict(taxa_mib=mib, atraso_ms=atraso, perfil=perfil, lado=lado, sessoes=len(g))
        for alvo, nome in zip(ALVOS, ("primeira", "um", "um_e_meio", "dois_e_meio", "cinco", "oito")):
            registros = [s[alvo] for s in g]
            r[nome + "_ms"] = round(median(map(tempo, registros)), 2)
            r[nome + "_gets"] = median(s["gets"] for s in registros)
            r[nome + "_escritos"] = median(s["escritos"] for s in registros)
        r["ideal_ms"] = round(median(tempo(s, "inicio_ideal_ns") for s in finais), 2)
        for alvo, rotulo in ((1_500_000, "um_e_meio"), (2_500_000, "dois_e_meio"), (5_000_000, "cinco")):
            faltas = [max(0, tempo(s[ALVOS[-1]], "inicio_ideal_ns") - tempo(s[alvo])) for s in g]
            r[rotulo + "_faltas"] = sum(f > 0 for f in faltas)
            r[rotulo + "_deficit_ms"] = round(median(faltas), 2)
        r["cobertura_anterior_ms"] = round(median(s["anterior_us"] / 1000 for s in finais), 2)
        for n in (0, 1, 2):
            existentes = [e[n] for e in esperas if len(e) > n]
            r[f"espera_{n+1}_ms"] = round(median(e[2] / 10**6 for e in existentes), 2) if existentes else ""
        r.update(gets_fim=median(s["gets_fim"] for s in finais),
                 escritos_fim=median(s["escritos_fim"] for s in finais),
                 recebimento_128_ms=round(median(tempo(s, "ate128_ns") for s in finais), 2),
                 taxa_32a128_mib_s=round(median(taxas), 3), minima=round(min(taxas), 3), maxima=round(max(taxas), 3))
        yield r


def comparacao(np, unica, arquivo=None):
    grupos = cruzar(np, unica)
    resumo = list(resumir(grupos))
    if arquivo:
        with arquivo.open("x", encoding="ascii", newline="") as a:
            w = csv.DictWriter(a, fieldnames=list(resumo[0]), lineterminator="\n")
            w.writeheader()
            w.writerows(resumo)
    for r in resumo:
        print(*(r[k] for k in ("taxa_mib", "atraso_ms", "perfil", "lado", "um_e_meio_ms",
                               "cinco_ms", "oito_ms", "ideal_ms", "um_e_meio_deficit_ms",
                               "gets_fim", "escritos_fim", "taxa_32a128_mib_s")))
    pares = parear(np)
    for rede in REDES:
        p = [r for r in pares if (r["taxa_mib"], r["atraso_ms"], r["perfil"]) == rede
             and r["alvo_us"] == ALVOS[-1]]
        print(*rede, "mediana N-P do início ideal em ms",
              round(median(r["ganho_ideal_ns"] / 10**6 for r in p), 2))


if __name__ == "__main__":
    if len(sys.argv) not in (3, 4):
        raise SystemExit("Uso: cruzar.py prioridade.csv unica.csv [CSV_NOVO_RESUMO]")
    comparacao(conferir(Path(sys.argv[1])), conferir(Path(sys.argv[2])),
               Path(sys.argv[3]) if len(sys.argv) == 4 else None)
