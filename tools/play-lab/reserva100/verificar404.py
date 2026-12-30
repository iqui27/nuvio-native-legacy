"""Confere a série de quatro braços, com identidade, cronologia e custo de cada GET."""
import csv
from collections import defaultdict
from pathlib import Path
import sys
import comparar404 as c
from verificar import quantil, salvar

CAMPOS = ("prioridade n intervalo_us caso d4_ms dh_ms modo janela_ms".split() + c.CAMPOS +
          " get_hd get_4k head_raiz envio_hd envio_4k interrompidos"
          " cab_pedido_hd cab_resposta_hd cab_pedido_4k cab_resposta_4k".split())


def conferir(r, imediato):
    modo, caso, h = r["modo"], r["caso"], r["altura"]
    testa = modo != "direto" and caso not in c.RESTRITOS
    disputa = testa and modo in ("confirmada", "concorrente")
    guarda = disputa and modo == "confirmada"
    abandono = testa and caso in c.ABANDONOS
    fim = r["decisao_us"]
    h404 = r["http_hd"] == 404
    hd_confirmada = h404 and 0 <= r["fim_hd_us"] < fim
    sem = r["sem_url"] == 1
    dupla = r["dupla404"] == 1
    folha = r["voltas"] == 120
    assert r["janela_ms"] == (0 if modo == "direto" else 100)
    assert h in (0, 1080, 2160) and (h == 0) == (sem or abandono)
    assert r["entregas"] == int(h != 0) and bool(r["usou"]) == testa
    assert (r["entrega_us"] < 0) == (h == 0)
    assert r["retorno_us"] >= r["entrega_us"]
    assert (r["fim_4k_us"] >= 0) == (fim >= 0) == testa
    assert 0 <= r["get_4k"] <= int(testa)
    assert r["get_hd"] == int(h == 1080 or disputa)
    assert r["extras"] == 0 and r["compartilhada"] == int(disputa and h == 1080)
    assert 0 <= r["corpo_4k"] <= 128 * r["get_4k"]
    assert 0 <= r["envio_4k"] <= 128 * r["get_4k"]
    assert 0 <= r["envio_hd"] <= 64 * r["get_hd"]
    assert (r["http_hd"] != 0) == bool(r["get_hd"])
    if testa and h:
        assert fim <= r["entrega_us"]
    if caso in c.RESTRITOS + c.INVALIDOS + c.MUDANCAS:
        assert h == 1080 and r["sonda_hd"] == 2
    if caso in c.INVALIDOS:
        assert not r["ok_4k"]
    if caso in c.ABANDONOS:
        assert (not testa and r["entrega_us"] < r["alteracao_us"]) or (abandono and not r["sonda_hd"])
    if h == 2160:
        assert r["get_4k"] == r["ok_4k"] == 1 and not r["erro_4k"]
        assert r["status_4k"] == 206 and r["corpo_4k"] == 128 and r["fim_4k_us"] < 100000
        assert not disputa or (guarda and h404) or r["fim_4k_us"] < r["fim_hd_us"]
        assert not r["sonda_hd"] and r["recuo_us"] == -1
    if h == 1080 and caso not in c.ABANDONOS:
        falha = r["http_hd"] in (404, 500)
        assert r["sonda_hd"] == (3 if falha else 2)
        assert r["r150"] == r["r30000"] == int(falha) and r["r30001"] == r["e150"] == 1
        assert (r["recuo_us"] >= 0) == falha
        if guarda and h404:
            assert not hd_confirmada and folha and r["fim_hd_us"] >= fim
    if guarda and hd_confirmada:
        assert h != 1080
    if guarda and h404 and r["ok_4k"] and r["fim_4k_us"] < 100000:
        assert h == 2160
    if sem:
        assert guarda and h404 and folha and not h
    if folha:
        assert guarda and h404 and r["saida_us"] >= r["recuo_us"] >= 0
        assert r["descartes"] == 1 + int(dupla)
        if dupla:
            assert r["status_4k"] == 404 and r["erro_4k"] == 0
    else:
        assert r["voltas"] == r["descartes"] == r["dupla404"] == 0
    if guarda and caso in ("dupla", "dupla_tardia"):
        assert folha and r["http_hd"] == 404
        if r["status_4k"] == 404 and not r["erro_4k"]:
            assert dupla
        else:
            assert r["descartes"] == 1
    if guarda and caso == "hd_500":
        assert not folha and r["http_hd"] == 500
    r["delta_us"] = r["entrega_us"] - imediato["entrega_us"] if h else ""
    r["get_total"] = r["get_hd"] + r["get_4k"]
    r["solicitados"] = r["get_hd"] * 64 + r["get_4k"] * 128
    r["envio"] = r["envio_hd"] + r["envio_4k"]
    r["cabecalhos"] = sum(r[k] for k in CAMPOS if k.startswith("cab_"))
    r["espera_hd_util_us"] = (r["entrega_us"] - r["fim_hd_us"]
        if disputa and r["http_hd"] == 206 and h == 1080 else "")
    r["apos_teto_us"] = max(0, r["entrega_us"] - 100000) if testa and h else ""
    r["fechou_sem_url"] = int(sem)
    r["hd404_depois"] = int(folha and h == 1080)
    r["arbitragem"] = int(guarda and h404 and h == 2160 and r["fim_hd_us"] <= r["fim_4k_us"])


def ler(serie, caminho):
    with Path(caminho).open(encoding="ascii", newline="") as f:
        leitor = csv.DictReader(f)
        assert leitor.fieldnames == CAMPOS
        dados = list(leitor)
    inicio = 0
    for prior in ("equilibrio", "maxima"):
        for passo in ([16667,1000] if serie == "pares" else [16667]):
            for i in range(1, 5 if serie == "pares" else 2):
                for caso, d4, dh in (c.PARES if serie == "pares" else c.CONTROLES):
                    grupo = dados[inicio:inicio+4]
                    inicio += 4
                    assert {r["modo"] for r in grupo} == set(c.MODOS)
                    for r in grupo:
                        assert set(r) == set(CAMPOS)
                        for k in CAMPOS:
                            if k not in ("caso","modo","prioridade"):
                                r[k] = int(r[k])
                        assert [r[k] for k in CAMPOS[:6]] == [prior, i, passo, caso, d4, dh]
                    base, = [r for r in grupo if r["modo"] == "direto"]
                    assert base["altura"] == 1080
                    for r in grupo:
                        conferir(r, base)
                        yield dict(serie=serie, **r)
    assert len(dados) == inicio


def resumir(dados):
    grupos = defaultdict(list)
    chaves = "serie intervalo_us caso d4_ms dh_ms modo".split()
    for r in dados:
        grupos[tuple(r[k] for k in chaves)].append(r)
    for chave, amostras in grupos.items():
        linha = dict(zip(chaves, chave))
        linha.update(n=len(amostras),
                     uhd=sum(r["altura"] == 2160 for r in amostras),
                     hd=sum(r["altura"] == 1080 for r in amostras),
                     canceladas=sum(not r["altura"] and not r["sem_url"] for r in amostras),
                     posterior=sum((r["apos_teto_us"] or 0) > 0 for r in amostras))
        for k in ("get_total", "get_hd", "get_4k", "head_raiz", "solicitados", "envio", "cabecalhos",
                  "corpo_4k", "dupla404", "descartes", "voltas", "extras", "fechou_sem_url",
                  "hd404_depois", "arbitragem", "compartilhada"):
            linha[k] = sum(r[k] for r in amostras)
        for k in ("entrega_us", "delta_us", "decisao_us", "recuo_us", "saida_us", "fim_hd_us",
                  "fim_4k_us", "apos_teto_us", "liberacao_us"):
            ms = [r[k] for r in amostras if r[k] != "" and (r[k] >= 0 or k == "delta_us")]
            for q in (50,90,100):
                linha[k+"_"+str(q)] = quantil(ms, q)
        yield linha


def main():
    assert __debug__ and len(sys.argv) == 3
    lista = list(ler("controles", sys.argv[1])) + list(ler("pares", sys.argv[2]))
    assert len(lista) == 1320 and all(r["get_total"] <= 2 for r in lista)
    salvar("amostras404.csv", lista)
    salvar("resumo404.csv", list(resumir(lista)))
    for modo in c.MODOS:
        parte = [r for r in lista if r["modo"] == modo]
        print("TOTAL", modo, len(parte), "4k", sum(r["altura"] == 2160 for r in parte),
              "HD", sum(r["altura"] == 1080 for r in parte), "folha", sum(r["voltas"] > 0 for r in parte),
              "GET", sum(r["get_total"] for r in parte), "HEAD", sum(r["head_raiz"] for r in parte))
    print("OK")


if __name__ == "__main__":
    main()
