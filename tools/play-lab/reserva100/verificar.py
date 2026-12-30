"""Cruza as três rotas de cada tentativa e calcula os prazos isoladamente."""
import csv
import hashlib
import math
from collections import Counter, defaultdict
from pathlib import Path
from statistics import median
import sys

import comparar as c

CAMPOS = ("prioridade n intervalo_us caso d4_ms dh_ms modo janela_ms".split() + c.CAMPOS +
          "get_hd get_4k head_raiz envio_hd envio_4k interrompidos cab_pedido_hd cab_resposta_hd "
          "cab_pedido_4k cab_resposta_4k".split())


def series_nome(nome):
    if nome == "controles":
        return [(100, 16667, [(k, 0, 70) for k in c.INVALIDOS] +
                 [(k, 180, 180) for k in c.ABANDONOS + c.MUDANCAS] + [(k, 0, 0) for k in c.RESTRITOS])]
    if nome == "pares":
        return [(100, j, c.PARES) for j in (16667, 1000)]
    if nome == "sensivel":
        return [(t, 16667, [c.PARES[j] for j in (2, 4, 5, 6)]) for t in (80, 120)]
    raise ValueError(nome)


def ler(nome, caminho, n):
    with Path(caminho).open(encoding="ascii", newline="") as arq:
        dados = csv.DictReader(arq)
        assert dados.fieldnames == CAMPOS
        linhas = list(dados)
    inicio = 0
    for prioridade in ("equilibrio", "maxima"):
        for teto, passo, casos in series_nome(nome):
            for i in range(1, n + 1):
                for caso, d4, dh in casos:
                    grupo = linhas[inicio:inicio+3]
                    inicio += 3
                    assert {r["modo"] for r in grupo} == set(c.MODOS)
                    for r in grupo:
                        assert set(r) == set(CAMPOS)
                        for atributo in CAMPOS:
                            if atributo not in ("prioridade", "modo", "caso"):
                                r[atributo] = int(r[atributo])
                        m = r["modo"]
                        assert [r[k] for k in CAMPOS[:8]] == [
                            prioridade, i, passo, caso, d4, dh, m, teto if m != "direto" else 0]
                    direto, = [r for r in grupo if r["modo"] == "direto"]
                    assert direto["altura"] == 1080
                    for r in grupo:
                        validar(r, teto, direto)
                        yield nome, teto, r
    assert inicio == len(linhas)


def validar(r, teto, direto):
    modo = r["modo"]
    caso = r["caso"]
    testa = modo != "direto" and caso not in c.RESTRITOS
    perdeu = testa and caso in c.ABANDONOS
    paralelo = testa and modo == "concorrente"
    prazo = teto * 1000
    video = r["altura"]
    assert bool(r["usou"]) == testa and r["entregas"] == int(not perdeu)
    assert (video == 0) == perdeu and (r["entrega_us"] < 0) == perdeu
    assert r["retorno_us"] >= r["entrega_us"]
    assert (r["fim_4k_us"] >= 0) == testa
    assert r["get_hd"] == int(video == 1080 or paralelo)
    assert 0 <= r["get_4k"] <= int(testa)
    assert 0 <= r["envio_hd"] <= 64 * r["get_hd"]
    assert 0 <= r["envio_4k"] <= 128 * r["get_4k"]
    assert 0 <= r["corpo_4k"] <= 128 * r["get_4k"]
    assert r["compartilhada"] == int(paralelo and video == 1080)
    if video == 2160:
        assert testa and r["ok_4k"] and r["status_4k"] == 206 and not r["erro_4k"]
        assert r["get_4k"] == 1 and r["corpo_4k"] == 128
        assert r["fim_4k_us"] < prazo and r["fim_4k_us"] <= r["decisao_us"]
        assert not paralelo or r["fim_4k_us"] < r["fim_hd_us"]
        assert r["sonda_hd"] == 0 and r["recuo_us"] == -1
    if testa and not perdeu:
        assert r["decisao_us"] <= r["entrega_us"]
    if caso in c.INVALIDOS + c.MUDANCAS + c.RESTRITOS:
        assert video == 1080 and r["sonda_hd"] == 2
    if caso in c.INVALIDOS:
        assert not r["ok_4k"]
    if caso in c.ABANDONOS:
        assert (not testa and r["entrega_us"] < r["alteracao_us"]) or (perdeu and r["sonda_hd"] == 0)
    elif video == 1080:
        ruim = caso in ("dupla", "dupla_tardia", "expira_hd", "hd_antes_404")
        assert r["sonda_hd"] == (3 if ruim else 2)
        assert r["r150"] == r["r30000"] == int(ruim)
        assert r["r30001"] == r["e150"] == 1
        assert (r["recuo_us"] >= 0) == ruim
        if ruim:
            assert r["recuo_us"] >= max(r["fim_hd_us"], r["entrega_us"])
    if caso in ("dupla", "dupla_tardia"):
        assert video == 1080 and r["get_hd"] == 1
    r["delta_us"] = r["entrega_us"] - direto["entrega_us"] if video else ""
    r["delta_recuo_us"] = r["recuo_us"] - direto["recuo_us"] if r["recuo_us"] >= 0 else ""
    r["get_total"] = r["get_hd"] + r["get_4k"]
    r["solicitados"] = r["get_hd"] * 64 + r["get_4k"] * 128
    r["envio"] = r["envio_hd"] + r["envio_4k"]
    r["cabecalhos"] = sum(r[k] for k in CAMPOS if k.startswith("cab_"))
    r["apos_hd_us"] = (r["entrega_us"] - r["fim_hd_us"]
                        if paralelo and video and 0 <= r["fim_hd_us"] <= r["entrega_us"] else "")
    r["apos_prazo_us"] = max(0, r["entrega_us"] - prazo) if testa and video else ""
    r["drenar_hd_us"] = r["fim_hd_us"] - r["alteracao_us"] if perdeu and paralelo else ""
    if testa:
        liberou = min(prazo, r["fim_4k_us"], r["fim_hd_us"] if paralelo else prazo)
        if r["alteracao_us"] >= 0:
            liberou = min(liberou, r["alteracao_us"])
        r["apos_liberar_us"] = r["decisao_us"] - liberou
    else:
        r["apos_liberar_us"] = ""


def quantil(m, q):
    if not m:
        return ""
    return median(m) if q == 50 else sorted(m)[math.ceil(q * len(m) / 100) - 1]


def resumir(dados):
    grupos = defaultdict(list)
    for nome, teto, r in dados:
        grupos[nome, teto, r["intervalo_us"], r["caso"], r["d4_ms"], r["dh_ms"], r["modo"]].append(r)
    for chave, amostras in grupos.items():
        def coluna(campo):
            return [r[campo] for r in amostras if r[campo] != "" and
                    (r[campo] >= 0 or campo.startswith("delta"))]
        linha = dict(zip("serie teto_ms intervalo_us caso d4_ms dh_ms modo".split(), chave))
        linha.update(n=len(amostras),
                     k=sum(r["altura"] == 2160 for r in amostras),
                     hd=sum(r["altura"] == 1080 for r in amostras),
                     sem=sum(r["altura"] == 0 for r in amostras),
                     final_apos_teto=sum(v > 0 for v in coluna("apos_prazo_us")),
                     hd_falhou=sum(r["sonda_hd"] == 3 for r in amostras))
        for campo in ("get_total", "get_hd", "get_4k", "head_raiz", "solicitados", "envio",
                      "cabecalhos", "corpo_4k", "interrompidos", "compartilhada"):
            linha[campo] = sum(coluna(campo))
        for campo in ("entrega_us", "delta_us", "recuo_us", "delta_recuo_us", "fim_4k_us", "fim_hd_us",
                      "apos_hd_us", "apos_liberar_us", "apos_prazo_us", "liberacao_us", "drenar_hd_us"):
            for q in (50, 90, 100):
                linha[f"{campo}_{q}"] = quantil(coluna(campo), q)
        yield linha


def salvar(destino, dados):
    with Path(destino).open("w", encoding="ascii", newline="") as arq:
        out = csv.DictWriter(arq, list(dados[0]), lineterminator="\n")
        out.writeheader()
        out.writerows(dados)
    texto = Path(destino).read_bytes()
    print("GRAVADO", destino, len(dados), hashlib.sha256(texto).hexdigest())


def main():
    if not __debug__:
        raise SystemExit("Use Python sem -O")
    if len(sys.argv) != 4:
        raise SystemExit("Use verificar.py controles.csv pares.csv sensivel.csv")
    dados = []
    for (nome, n), arquivo in zip((("controles",1),("pares",6),("sensivel",3)), sys.argv[1:]):
        dados += list(ler(nome, arquivo, n))
    assert len(dados) == 1182
    salvar("resumo.csv", list(resumir(dados)))
    salvar("amostras.csv", [dict(serie=s, teto_ms=t, **r) for s,t,r in dados])
    for chave in c.MODOS:
        linhas = [r for s,t,r in dados if r["modo"] == chave]
        print("TOTAL", chave, "linhas", len(linhas), "4k", sum(r["altura"] == 2160 for r in linhas),
              "HD", sum(r["altura"] == 1080 for r in linhas), "GET", sum(r["get_total"] for r in linhas),
              "HEAD", sum(r["head_raiz"] for r in linhas))
    print("OK")


if __name__ == "__main__":
    main()
