"""Confere os registros fechados do experimento. Sem rede, compilação ou escrita."""
import csv
from pathlib import Path

if not __debug__:
    raise SystemExit("Execute sem -O para conferir as asserções")

PASTA = Path(__file__).resolve().parent
PRAZO = PASTA / "espera150"
MODOS = {"equilibrio", "maxima"}


def ler(caminho, chaves, total):
    dados = {}
    with caminho.open(encoding="utf-8", newline="") as arq:
        for item in csv.DictReader(arq):
            linha = {k: v if k in ("caso", "prioridade") else int(v) for k, v in item.items()}
            chave = tuple(linha[k] for k in chaves.split())
            assert chave not in dados and linha["prioridade"] in MODOS, (caminho, chave)
            dados[chave] = linha
    assert len(dados) == total, (caminho, len(dados))
    return dados


def conferir_origem():
    base = ler(PASTA.parent / "resultados.csv", "prioridade caso", 18)
    preparo = ler(PASTA / "resultados.csv", "prioridade caso", 44)
    casos = ("padrao mesmo_quadro pronta sem_4k marcada indisponivel legado_hd manual "
             "edicao idioma canais hdr incerta lista_trocada vencido erro_video apos_erro "
             "legado_4k so_sonda perfil_trocado lista_reposta manual_depois").split()
    for modo in MODOS:
        for caso in ("normal", "continuar", "guardada", "manual", "manual_sem_link",
                     "falha", "sonda", "token", "apos_token"):
            x = base[modo, caso]
            assert x["ranking_apos"] == (1080 if caso == "token" else 2160)
            assert x["url_final_p"] == (2160 if caso in ("normal", "continuar", "falha", "sonda") else 1080)
            assert x["worker"] == (caso not in ("guardada", "manual", "apos_token"))
        for caso in casos:
            r = preparo[modo, caso]
            assert r["origem"] == (0 if caso in ("legado_hd", "legado_4k", "so_sonda",
                "perfil_trocado", "lista_reposta", "manual_depois") else 2)
            assert r["ciclo_extra"] == (caso not in ("padrao", "mesmo_quadro"))
            assert r["primeira_p"] == (2160 if caso in ("pronta", "erro_video") else 1080)
            assert r["final_p"] == (2160 if caso == "pronta" else 1080)
            assert r["entregas"] == (2 if caso == "erro_video" else 1)
            assert r["retomada_s"] == (120 if caso == "erro_video" else 0)
            assert r["marca_4k"] == (caso in ("marcada", "erro_video", "apos_erro"))
        assert preparo[modo, "padrao"]["preparo_antes"] == 0
        assert preparo[modo, "mesmo_quadro"]["preparo_em_curso"] == 1
        assert preparo[modo, "pronta"]["preparo_antes"] == 2160


def conferir_prazo():
    amostras = ler(PRAZO / "resultados.csv",
                   "prioridade intervalo_us caso atraso_ms n orcamento_ms", 380)
    controles = {"manual", "antigo", "edicao", "sem_4k", "marcada"}
    cenarios = {("resposta", d) for d in (0, 80, 140, 180, 400)}
    cenarios.update({("erro", 80), ("aviso", 0), ("voltar", 400), ("atualizada", 400)})
    for (modo, intervalo, caso, atraso, n, teto), r in amostras.items():
        assert teto in (0, 150) and intervalo in (1000, 16667)
        if caso in controles:
            assert n == 1 and intervalo == 16667 and atraso == 0
        else:
            assert 1 <= n <= 5 and (caso, atraso) in cenarios
        ativa = teto == 150 and caso not in controles
        assert r["get_4k"] == int(ativa) and r["get_hd"] == int(not ativa)
        assert r["head_raiz"] >= 0 and r["retorno_us"] >= r["entrega_us"]
        if ativa and caso == "voltar":
            assert r["entregas"] == 0 and r["altura"] == 0 and r["entrega_us"] == -1
            assert r["voltar_us"] >= 40000 and r["liberacao_us"] >= 0
            continue
        assert r["entregas"] == 1 and r["entrega_us"] >= 0
        if ativa and caso == "resposta" and atraso < 150:
            assert r["altura"] in (1080, 2160)
            if atraso < 140:
                assert r["altura"] == 2160
        else:
            assert r["altura"] == 1080
        if r["altura"] == 2160:
            assert 0 < r["io_us"] < 150000 and r["status"] == 206 and r["erro"] == 0
    risco = ler(PRAZO / "reserva.csv", "prioridade orcamento_ms", 4)
    for modo in MODOS:
        for teto in (0, 150):
            r = risco[modo, teto]
            assert r["sonda_hd"] == (3 if teto == 0 else 0)
            assert r["recua_150"] == r["recua_30000"] == int(teto == 0)
            assert r["recua_30001"] == r["recua_com_erro_150"] == 1
            assert r["get_4k"] == int(teto == 150) and r["get_hd"] == int(teto == 0)


if __name__ == "__main__":
    conferir_origem()
    conferir_prazo()
    print("Registros íntegros. Base 18, preparo 44, tempo 380 e reserva 4. Espera reprovada.")
