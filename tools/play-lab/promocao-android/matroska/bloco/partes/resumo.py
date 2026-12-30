"""Auditar as cinco capturas e gerar tabelas apenas em uma pasta nova."""
import argparse
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median

from medicoes import ALVOS, M, conferir, decompor
from perfis import verificar

BASE = Path(__file__).resolve().parent
CENARIO = ("midia", "taxa_mib", "atraso_ms", "perfil")
CHAVE = (*CENARIO, "rodada", "ordem")
INVARIANTES = ("videos", "audios", "video_us", "audio_us", "pts_video_us",
               "bytes", "sha256", "sequencia", "cursor", "total", "cues")


def chave(linha, campos):
    return tuple(linha[k] for k in campos)


def referencia(pasta, perfis, grupos):
    antigos = verificar(pasta / "perfis.csv")
    for a, b in zip(antigos, perfis):
        # Cada remux pode gerar seu próprio identificador de segmento.
        assert all(a[k] == b[k] for k in a if k != "arquivo_sha256")
        nome = a["midia"]
        with (pasta / f"{nome}.csv").open(encoding="ascii", newline="") as f:
            dados = list(csv.DictReader(f))
        for alvo in ALVOS:
            historico = {chave(l, INVARIANTES) for l in dados if int(l["alvo_us"]) == alvo}
            novo = {tuple(map(str, chave(l, INVARIANTES))) for g in grupos if g[0]["midia"] == nome
                    for l in g if l["alvo_us"] == alvo}
            assert len(novo) == 1 and novo == historico, (nome, alvo)
        print(nome, "pacotes, ordem e dez marcos compatíveis com tamanhos/")


def pico(pedidos):
    tempos = [p[3] for p in pedidos]
    return max(sum(t <= y < t+10**9 for y in tempos) for t in tempos)


def detalhar(g):
    a, z = g[0], g[-1]
    r = {k: a[k] for k in (*CHAVE, "posicao", "lado")}
    r["par"] = (r["posicao"]+1)//2
    esp, ped = decompor(a["esperas"]), decompor(a["faixas"])
    for l in g:
        alvo = l["alvo_us"]//1000
        for nome, k in (("t", "instante_ns"), ("gets", "gets"), ("escritos", "escritos")):
            r[f"{nome}_{alvo}"] = l[k]
        if alvo in (1500, 2500, 5000):
            r[f"deficit_{alvo}"] = max(0, z["inicio_ideal_ns"] - l["instante_ns"])
            r[f"sustentado_{alvo}"] = r[f"deficit_{alvo}"] + l["instante_ns"]
    r["abaixo_1001_ms"] = int(r["t_1500"] - a["primeira_ns"] < 1_001_000_000)
    r["ideal_ns"] = z["inicio_ideal_ns"]
    r["cobertura_antes_gargalo_us"] = z["anterior_us"]
    r["primeira_espera_ns"] = esp[0][2]
    r["primeiro_bloco_ns"] = esp[0][4]
    r["prefixo_primeiro"] = esp[0][7]
    for nome in ("maior_espera_sessao_ns", "espera_sessao_ns", "prefixo_sessao",
                 "leituras_sessao", "gets_fim", "escritos_fim", "bytes_eventos", "pico"):
        r[nome] = z[nome]
    r["prefixo_blocos"] = sum(e[7] > 0 for e in esp)
    r["pico_gets_1s"] = pico(ped)
    r["close_ns"] = z["fechado_ns"] - z["inicio_close_ns"]
    r["drenagem_ns"] = z["encerrado_ns"] - z["fechado_ns"]
    r["alem_do_extrator"] = z["escritos_fim"] - z["bytes_eventos"]
    r["escritos_depois"] = z["escritos_fim"] - z["escritos"]
    return r


def comparar(grupos):
    for g1, g2 in zip(grupos[::2], grupos[1::2]):
        n, c = sorted((g1, g2), key=lambda g: g[0]["lado"], reverse=True)
        a, b = detalhar(n), detalhar(c)
        assert (a["lado"], b["lado"]) == ("N", "C")
        assert chave(a, (*CHAVE, "par")) == chave(b, (*CHAVE, "par"))
        assert a["prefixo_sessao"] == 0 and a["bytes_eventos"] == b["bytes_eventos"]
        # Toda faixa necessária foi pedida, inclusive o bloco em curso aos 16 s.
        # A fila especulativa no instante de fechar pode divergir.
        exigidas = []
        for g in (n, c):
            dados = g[0]
            fim = dados["bytes_eventos"] - dados["total"] + dados["cues"]
            faixas = sorted((i, f) for i, f, *_ in decompor(dados["faixas"]) if i < fim or i == dados["cues"])
            assert len(faixas) == 3 + len(decompor(dados["esperas"]))
            exigidas.append(faixas)
        assert exigidas[0] == exigidas[1]
        p = {k: a[k] for k in (*CHAVE, "par")}
        p["primeiro"] = g1[0]["lado"]
        p["gets_necessarios"] = len(exigidas[0])
        for x, y in zip(n, c):
            assert chave(x, INVARIANTES) == chave(y, INVARIANTES)
            alvo = x["alvo_us"] // 1000
            p[f"ganho_{alvo}_ns"] = x["instante_ns"] - y["instante_ns"]
            p[f"delta_gets_{alvo}"] = y["gets"] - x["gets"]
            p[f"delta_escritos_{alvo}"] = y["escritos"] - x["escritos"]
            if alvo in (1500, 2500, 5000):
                p[f"ganho_sustentado_{alvo}_ns"] = a[f"sustentado_{alvo}"] - b[f"sustentado_{alvo}"]
                p[f"delta_deficit_{alvo}_ns"] = b[f"deficit_{alvo}"] - a[f"deficit_{alvo}"]
        for k in ("ideal_ns", "primeira_espera_ns", "primeiro_bloco_ns",
                  "maior_espera_sessao_ns", "espera_sessao_ns"):
            p["ganho_" + k] = a[k] - b[k]
        for k in ("gets_fim", "escritos_fim", "pico_gets_1s", "close_ns", "drenagem_ns"):
            p["delta_" + k] = b[k] - a[k]
        yield p


def agrupar(linhas, campos, ignorar):
    celulas = defaultdict(list)
    for r in linhas:
        celulas[chave(r, campos)].append(r)
    for c, itens in celulas.items():
        assert len(itens) == 4
        r = dict(zip(campos, c))
        for k in itens[0]:
            if k in campos or k in ignorar:
                continue
            valores = [x[k] for x in itens]
            if k == "abaixo_1001_ms":
                r["sessoes_" + k] = sum(valores)
                continue
            r[k] = median(valores)
            if k.startswith("deficit_"):
                r["faltas_" + k[8:]] = sum(v > 0 for v in valores)
            if k.startswith("ganho_"):
                r["vitorias_" + k[6:]] = sum(v > 0 for v in valores)
        yield r


def escrever(destino, dados):
    with destino.open("x", encoding="ascii", newline="") as f:
        w = csv.DictWriter(f, fieldnames=tuple(dados[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(dados)


def analisar(pasta, saida, comparar_com):
    if not __debug__:
        raise RuntimeError("Não usar -O nas verificações")
    perfis = verificar(pasta / "perfis.csv")
    conferir(pasta / "defesas.csv")
    controles = conferir(pasta / "controles.csv")
    grupos = conferir(pasta / "regular.csv") + conferir(pasta / "alta.csv")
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
        print(*chave(r, CENARIO), "ganho em ms no marco de 2500, no início sustentável e aos 16 s",
              *(round(r[k]/10**6) for k in ("ganho_2500_ns", "ganho_sustentado_2500_ns", "ganho_16000_ns")),
              "delta de GET e MiB ao fechar", r["delta_gets_fim"], round(r["delta_escritos_fim"]/M, 2))
    if saida:
        saida.mkdir(mode=0o700)
        for nome, tabela in (("sessoes", sessoes), ("pares", pares), ("resumo", resumo), ("efeitos", efeitos)):
            escrever(saida / (nome + ".csv"), tabela)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--capturas", type=Path, default=BASE)
    p.add_argument("--saida", type=Path)
    p.add_argument("--referencia", type=Path)
    args = p.parse_args()
    analisar(args.capturas, args.saida, args.referencia)
