"""Confere amostras, posições e custos do protótipo e das revisões integradas."""
from collections import Counter
import csv
from pathlib import Path
from statistics import median
import sys

from serie import CASOS, COLUNAS, TIPOS


def analisar(caminho, modo="prototipo"):
    assert modo in ("prototipo", "--somente-abertura", "--integrado", "--ficha")
    com_cabecalho = modo != "prototipo"
    ficha = modo == "--ficha"
    with caminho.open(encoding="ascii", newline="") as f:
        tabela = csv.DictReader(f)
        assert tabela.fieldnames == COLUNAS
        texto = {"tipo", "perfil", "ordem", "lado", "sha256", "inicios_get", "estado"}
        linhas = [{k: v if k in texto else int(v) for k, v in r.items()} for r in tabela]
    casos = CASOS + [(0, tipo, "eco") for tipo in TIPOS]
    if (modo == "--integrado" or ficha) and (50, "abertura", "semCorpoInicial") not in casos:
        casos.append((50, "abertura", "semCorpoInicial"))
    if ficha and (650, "lido", "normal") not in casos:
        casos.append((650, "lido", "normal"))
    chave = lambda r: (r["atraso_ms"], r["tipo"], r["perfil"])
    assert Counter(map(chave, linhas)) == Counter({c: 6 if c[2] == "eco" else 8 for c in casos})
    assert len({(chave(r), r["bloco"], r["posicao"]) for r in linhas}) == len(linhas)
    validas = [r for r in linhas if r["estado"] == "ok"]
    for k in ("cursor", "pos17", "indice_pos", "retorno_pos", "cab_bytes", "indice_bytes",
              "retorno_bytes", "pts_us", "tamanho", "sha256"):
        assert len({r[k] for r in validas}) == 1, k
    for r in linhas:
        eco = r["perfil"] == "eco"
        ordem = ("ABM", "MBA") if eco else ("BMMB", "MBBM")
        assert 1 <= r["bloco"] <= len(ordem) and 1 <= r["posicao"] <= len(ordem[r["bloco"]-1])
        assert r["ordem"] == ordem[r["bloco"]-1] and r["lado"] == r["ordem"][r["posicao"]-1]
        assert r["eventos_abertos"] == 0
        # A série original não pedia ICY. No controle com o pedido do
        # ProgressiveMediaPeriod, A/B não publicam o tamanho do 206. O
        # primeiro ajuste de M resolveu apenas a abertura na posição zero.
        sem_total = ("A" if not com_cabecalho else
                     "ABM" if modo == "--somente-abertura" else "AB")
        falha_esperada = eco and r["lado"] in sem_total and r["tipo"] == "indice"
        assert r["estado"] == ("IOException" if falha_esperada else "ok")
        if r["estado"] != "ok":
            assert eco and r["excedentes"] > 0 and r["sha256"] == "semamostra"
            continue
        assert r["indice_pos"] == 5_490_452_775 and r["indice_bytes"] == 2497
        assert r["cab_pedido"] == 4 and r["cursor"] == r["retorno_pos"] == r["cab_bytes"]
        assert r["retorno_fim_ns"] > 0
        offsets = list(map(int, r["inicios_get"].split("_")))
        assert len(offsets) == r["retorno_gets"] <= r["gets_fechamento"]
        entregues = r["cab_bytes"] + r["indice_bytes"] + r["retorno_bytes"]
        sobra = 0
        if com_cabecalho and r["tipo"] == "abertura" and (ficha or r["lado"] in "AB"):
            assert r["serial_bytes"] == r["serial_leituras"] == 0
            assert offsets == [0, 0, r["indice_pos"], r["retorno_pos"]]
        elif ((r["tipo"] == "abertura" and r["lado"] in "BM") or
              (ficha and r["tipo"] == "lido" and r["lado"] == "M")):
            n = r["serial_bytes"]
            assert r["serial_leituras"] == 1 and 0 < n <= (4096 if r["lado"] == "M" else 4)
            if r["perfil"].startswith("pausa"):
                assert n <= int(r["perfil"][5:])
                assert 0 < r["retorno_fim_ns"] - r["cab_primeira_ns"] < 700_000_000
            antes = [0] if n >= r["cab_bytes"] else [0, n]
            assert offsets == antes + [r["indice_pos"], r["retorno_pos"]]
            sobra = max(0, n - r["cab_bytes"])
        if ficha and r["lado"] == "M" and r["tipo"] in ("indice", "retorno"):
            # O índice e o retorno podem acontecer só depois de a ficha já
            # ter recebido o bloco inicial. Descontar os bytes de Cues.
            inicio = r["serial_bytes"] - (r["indice_bytes"] if r["tipo"] == "retorno" else 0)
            assert r["cab_bytes"] <= inicio <= max(r["cab_bytes"], 4096)
            sobra = inicio - r["cab_bytes"]
        if com_cabecalho and r["tipo"] == "indice":
            assert offsets == [0, r["indice_pos"], r["indice_pos"], r["retorno_pos"]]
            assert r["serial_bytes"] == r["cab_bytes"] + sobra
            if (modo == "--integrado" or ficha) and r["lado"] == "M":
                assert r["excedentes"] == 0
        if com_cabecalho:
            if r["tipo"] == "frio":
                assert offsets == [0, r["indice_pos"], r["retorno_pos"]]
            if r["tipo"] == "retorno":
                assert offsets == [0, r["indice_pos"], r["retorno_pos"], r["retorno_pos"]]
            if r["tipo"] == "lido" and not (ficha and r["lado"] == "M"):
                assert offsets == [0, r["cab_resposta"], r["indice_pos"], r["retorno_pos"]]
        assert r["evento_bytes"] == entregues + sobra
    print("Total", len(linhas), "com amostra", len(validas), validas[0]["sha256"])
    if ficha:
        for lado in "BM":
            janelas = [(r["cab_fim_ns"]-r["cab_primeira_ns"])/1e6 for r in validas
                       if r["lado"] == lado and r["perfil"] == "normal" and r["tipo"] in ("indice", "retorno")]
            assert len(janelas) == 16 and min(janelas) >= 0
            print("Janela sem barreira (ms)", lado, len(janelas), round(median(janelas),3))
    for caso in casos:
        for lado in ("ABM" if caso[2] == "eco" else "BM"):
            g = [r for r in linhas if chave(r) == caso and r["lado"] == lado]
            amostras = [r for r in g if r["estado"] == "ok"]
            if not amostras:
                print(*caso, lado, Counter(r["estado"] for r in g))
                continue
            print(*caso, lado, len(amostras), *(round(median(r[k] for r in amostras)/1e6, 2)
                for k in ("cab_primeira_ns", "cab_fim_ns", "retorno_fim_ns")),
                *(median(r[k] for r in amostras) for k in
                  ("retorno_gets", "retorno_escritos", "serial_bytes", "evento_bytes", "excedentes")))


if __name__ == "__main__":
    analisar(Path(sys.argv[1]), *sys.argv[2:])
