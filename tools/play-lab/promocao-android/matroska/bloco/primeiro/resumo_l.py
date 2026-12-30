"""Validar as duas mídias sem impor uma ordem de desempenho."""
import argparse
from pathlib import Path

from serie_l import CPU, M, conferir, decompor
from resumo import (CENARIO, CHAVE, INVARIANTES, agrupar, chave, detalhar as anterior,
                    escrever, referencia, verificar)


def detalhar(g):
    s = anterior(g)
    s.update({k: g[0][k] for k in CPU})
    s["cpu_total_ns"] = s["cpu_leitor_ns"] + s["cpu_pool_ns"]
    s["alocados_total"] = s["alocados_leitor"] + s["alocados_pool"]
    s["leitura_ate_1500_ns"] = s["t_1500"] - g[0]["primeira_ns"]
    return s


def comparar(gs):
    for antes, depois in zip(gs[::2], gs[1::2]):
        n, l = sorted((antes, depois), key=lambda g: g[0]["lado"], reverse=True)
        a, b = detalhar(n), detalhar(l)
        assert (a["lado"], b["lado"]) == ("N", "L")
        assert chave(a, (*CHAVE, "par")) == chave(b, (*CHAVE, "par"))
        assert a["bytes_eventos"] == b["bytes_eventos"] and a["mediu_alocados"] == b["mediu_alocados"]
        exigidas = []
        for g in (n, l):
            r = g[0]
            fim = r["bytes_eventos"] - r["total"] + r["cues"]
            faixas = sorted((i, f) for i, f, *_ in decompor(r["faixas"]) if i < fim or i == r["cues"])
            assert len(faixas) == 3 + len(decompor(r["esperas"]))
            exigidas.append(faixas)
        assert exigidas[0] == exigidas[1]
        p = {k: a[k] for k in (*CHAVE, "par")}
        p["primeiro"] = antes[0]["lado"]
        p["gets_necessarios"] = len(exigidas[0])
        for x, y in zip(n, l):
            assert chave(x, INVARIANTES) == chave(y, INVARIANTES)
            alvo = x["alvo_us"] // 1000
            p[f"ganho_{alvo}_ns"] = x["instante_ns"] - y["instante_ns"]
            p[f"delta_gets_{alvo}"] = y["gets"] - x["gets"]
            p[f"delta_escritos_{alvo}"] = y["escritos"] - x["escritos"]
            if alvo in (1500, 2500, 5000):
                p[f"ganho_sustentado_{alvo}_ns"] = a[f"sustentado_{alvo}"] - b[f"sustentado_{alvo}"]
                p[f"delta_deficit_{alvo}_ns"] = b[f"deficit_{alvo}"] - a[f"deficit_{alvo}"]
        for k in ("ideal_ns", "primeira_espera_ns", "primeiro_bloco_ns", "maior_espera_sessao_ns",
                  "espera_sessao_ns"):
            p["ganho_" + k] = a[k] - b[k]
        for k in ("gets_fim", "escritos_fim", "pico_gets_1s", "close_ns", "drenagem_ns",
                  "cpu_leitor_ns", "cpu_pool_ns", "cpu_total_ns", "alocados_leitor",
                  "alocados_pool", "alocados_total", "bytes_vetores", "teto_vetores",
                  "fila_pico", "leituras"):
            p["delta_" + k] = b[k] - a[k]
        for c in ("cpu_total_ns", "cpu_leitor_ns", "cpu_pool_ns", "alocados_total"):
            if a[c] > 0:
                p["delta_ppm_" + c] = round((b[c]/a[c]-1)*10**6)
        yield p


def analisar(pasta, saida, comparar_com):
    if not __debug__:
        raise RuntimeError("Não usar -O")
    perfis = verificar(pasta/"perfis.csv")
    conferir(pasta/"defesas.csv")
    controles = conferir(pasta/"controles.csv")
    grupos = conferir(pasta/"regular.csv") + conferir(pasta/"alta.csv")
    for perfil in perfis:
        nome = perfil["midia"]
        validos = [g for g in grupos if g[0]["midia"] == nome]
        assert all(g[0]["total"] == int(perfil["total"]) and g[0]["cues"] == int(perfil["cues"])
                   for g in validos)
        if nome == "regular":
            for g in controles:
                assert all(chave(a, INVARIANTES) == chave(b, INVARIANTES) for a, b in zip(g, validos[0]))
    if comparar_com:
        referencia(comparar_com, perfis, grupos)
    sessoes = list(map(detalhar, grupos))
    pares = list(comparar(grupos))
    assert len(sessoes) == 64 and len(pares) == 32
    resumo = list(agrupar(sessoes, (*CENARIO, "lado"), {"rodada", "ordem", "posicao", "par"}))
    efeitos = list(agrupar(pares, CENARIO, {"rodada", "ordem", "par", "primeiro"}))
    for r in efeitos:
        print(*chave(r, CENARIO), "ganhos em ms 2,5/5/16/início sustentável",
              *(round(r[k]/10**6) for k in ("ganho_2500_ns", "ganho_5000_ns",
                "ganho_16000_ns", "ganho_sustentado_2500_ns")),
              "delta GET/MiB/CPU%", r["delta_gets_fim"], round(r["delta_escritos_fim"]/M, 2),
              round(r["delta_ppm_cpu_total_ns"]/10_000, 2))
    if saida:
        saida.mkdir(mode=0o700)
        for nome, tabela in (("sessoes", sessoes), ("pares", pares), ("resumo", resumo), ("efeitos", efeitos)):
            escrever(saida / (nome + ".csv"), tabela)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--capturas", type=Path, default=Path(__file__).resolve().parent)
    p.add_argument("--saida", type=Path)
    p.add_argument("--referencia", type=Path)
    args = p.parse_args()
    analisar(args.capturas, args.saida, args.referencia)
