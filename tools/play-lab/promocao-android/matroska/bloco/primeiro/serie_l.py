"""N e L no extrator físico, sem ajustes depois de medir."""
from collections import Counter
import csv
from itertools import groupby
from pathlib import Path
import re
import sys

RAIZ = Path(__file__).resolve().parent
if not (RAIZ / "execucao.py").exists():
    sys.path.insert(0, str(RAIZ.parent / "partes"))
from execucao import ALVOS, CAMPOS as ORIGINAIS, CASOS, DEFESAS as ANTIGAS, iniciar
from medicoes import TEXTO, M, decompor, validar

CPU = ("cpu_leitor_ns cpu_pool_ns alocados_leitor alocados_pool mediu_alocados bytes_vetores "
       "trabalhadores leituras avisos dormidas entregas repeticoes comparados vetores_primeiro "
       "fila_pico teto_vetores").split()
CAMPOS = ORIGINAIS + CPU
DEFESAS = ANTIGAS + ("metade", "recupera", "recupera_3", "avanca_3", "tardio", "sempre_curto",
                     "divergiu", "retorno_200", "retorno_302", "retorno_offset", "cancelar_replay",
                     "cancelar_subpasso", "retorno_503")
PASSO = M//4


def plano(midia):
    ordens = ("NL", "LN") if midia == "controles" else ("NLLN", "LNNL")
    for rodada, ordem in enumerate(ordens, 1):
        perfis = CASOS[midia]
        for taxa, atraso, perfil in perfis if rodada == 1 else reversed(perfis):
            for pos, lado in enumerate(ordem, 1):
                yield rodada, ordem, pos, lado, taxa, atraso, perfil, midia


def executar(p, taxa, atraso, perfil, lado):
    p.stdin.write(f"{taxa} {atraso} {perfil} {lado}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-z_,;]+", linha):
        raise RuntimeError(f"Resposta inesperada em {taxa}/{atraso}/{perfil}/{lado}")
    linhas = [r.split(",") for r in linha.split(";")]
    assert all(len(r) == len(CAMPOS)-8 for r in linhas)
    return linhas


def medir(destino):
    midia = Path(destino).stem
    p = iniciar(destino in ("alta.csv", "--verificar-alta"))
    try:
        for lado in ("N", "L"):
            linhas = executar(p, 32, 0, "normal", lado)
            assert len(linhas) == len(ALVOS)
            print("Aquecimento", lado, "CPU e blocos", linhas[0][-len(CPU):], flush=True)
        if destino.startswith("--verificar"):
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            w = csv.writer(arq, lineterminator="\n")
            w.writerow(CAMPOS)
            for teste in plano(midia):
                rodada, ordem, pos, lado, taxa, atraso, perfil, _ = teste
                for linha in executar(p, taxa, atraso, perfil, lado):
                    w.writerow([*teste, *linha])
                arq.flush()
                if pos == len(ordem):
                    print(midia, rodada, ordem, taxa, atraso, perfil, flush=True)
    finally:
        p.stdin.close()
        if p.wait(timeout=10):
            raise RuntimeError("Falha na JVM")


def verificar_defesas(itens):
    assert [(r["rodada"], r["caso"]) for r in itens] == [
        (i, c) for i, lista in enumerate((DEFESAS, reversed(DEFESAS)), 1) for c in lista]
    sucessos = {"metade": (2, 0), "recupera": (2, 1), "recupera_3": (3, 2),
                "avanca_3": (3, 3), "tardio": (2, 15), "retorno_503": (3, 1)}
    recusas = {"truncada", "sempre_curto", "divergiu", "retorno_200", "retorno_302", "retorno_offset"}
    cancelamentos = {"interromper_antes", "interromper_depois", "fechar_depois",
                     "cancelar_replay", "cancelar_subpasso"}
    for r in itens:
        c = r["caso"]
        sonda = PASSO if c == "curta" else M
        assert r["sonda"] == sonda
        assert r["executores"] > 0 and r["ativos"] == r["outra"] == 0 and r["vagas"] == 4
        assert r["iniciadas"] == r["encerradas"] and r["iniciadas"] > 0
        assert 0 <= r["prefixo"] <= min(15*PASSO, r["bytes"])
        assert 0 <= r["entregas"] <= r["avisos"] <= 15
        assert r["vetores_primeiro"] in (0, 1) and 0 <= r["repeticoes"] <= 2
        assert r["comparados"] <= 15*PASSO*r["repeticoes"]
        if c in sucessos:
            pedidos, verificar = sucessos[c]
            assert r["estado"] == "ok" and r["erro"] == "nenhum" and r["vetores_primeiro"] == 1
            assert r["bytes"] == sonda+4*M+32_768 and r["avisos"] == 15
            assert r["primeiro"] == pedidos and r["comparados"] == verificar*PASSO
            assert r["repeticoes"] == {"metade": 0, "retorno_503": 1}.get(c, pedidos-1)
        elif c in ("inteiro", "sem_etag", "fraca", "curta", "retry_antes"):
            assert r["estado"] == "ok" and r["erro"] == "nenhum"
            assert r["bytes"] > 60*M if c == "inteiro" else r["bytes"] == sonda+PASSO+12_345
            if c in ("sem_etag", "fraca"):
                assert r["vetores_primeiro"] == r["prefixo"] == r["avisos"] == 0
            else:
                assert r["prefixo"] >= PASSO
            assert r["primeiro"] == (2 if c == "retry_antes" else 1)
            if c == "inteiro":
                assert r["avisos"] == 15 and r["vetores_primeiro"] == 1
        elif c in cancelamentos:
            assert r["estado"] == "cancelado" and r["erro"] == "Cancelamento"
            assert r["primeiro"] == (2 if c == "cancelar_replay" else 1)
            assert r["prefixo"] == (0 if c in ("interromper_antes", "cancelar_subpasso") else PASSO)
            assert r["bytes"] == sonda + r["prefixo"]
            assert 0 < r["cancelamento_ns"] <= r["espera_fechamento_ns"]
            if c == "cancelar_replay":
                assert 0 < r["comparados"] <= PASSO//2
        else:
            assert r["estado"] == "rejeitado" and r["erro"] != "nenhum"
            if c in recusas:
                assert r["prefixo"] == PASSO and r["bytes"] == sonda+PASSO
                assert r["primeiro"] == (3 if c == "sempre_curto" else 2)
                assert r["vetores_primeiro"] == 1
                if c == "sempre_curto":
                    assert r["comparados"] == 2*PASSO
                if c == "divergiu":
                    assert 0 < r["comparados"] < PASSO
            elif c == "mudou_seguinte":
                assert sonda+PASSO <= r["bytes"] <= sonda+4*M and r["prefixo"] >= PASSO
                assert r["primeiro"] == 1
            else:
                assert r["prefixo"] == 0 and r["bytes"] <= sonda
            if c in ("url", "pedido", "sonda_trocada"):
                assert r["bytes"] == 4 and r["gets"] == (2 if c == "sonda_trocada" else 1)
            if c == "retry_mudou":
                assert r["primeiro"] == 2
    print(len(itens), "controles de abertura, revalidação e interrupção", Counter(r["estado"] for r in itens))


def conferir(caminho):
    if not __debug__:
        raise RuntimeError("Não usar -O nas verificações")
    with caminho.open(encoding="ascii", newline="") as f:
        arq = csv.DictReader(f)
        linhas = [{k: v if k in TEXTO else int(v) for k, v in r.items()} for r in arq]
    if "caso" in linhas[0]:
        verificar_defesas(linhas)
        return []
    assert arq.fieldnames == CAMPOS
    midia = linhas[0]["midia"]
    grupos = [(k, list(g)) for k, g in groupby(linhas, lambda r: tuple(r[k] for k in CAMPOS[:8]))]
    assert [k for k, _ in grupos] == list(plano(midia))
    for _, g in grupos:
        validar(g)
        r = g[0]
        assert all(all(x[k] == r[k] and r[k] >= 0 for k in CPU) for x in g)
        assert r["cpu_leitor_ns"] > 0 and 0 < r["trabalhadores"] <= 4
        if r["mediu_alocados"]:
            assert r["alocados_leitor"] > 0 and r["alocados_pool"] >= r["bytes_vetores"]
        assert r["repeticoes"] == r["comparados"] == 0
        assert r["leituras"] >= r["leituras_sessao"]
        assert 0 <= r["entregas"] <= r["avisos"] <= 15
        assert r["vetores_primeiro"] <= 1
        assert 0 < r["fila_pico"] <= 8
        assert r["fila_pico"] * 4*M <= r["teto_vetores"] <= (r["fila_pico"]+1) * 4*M
        assert r["prefixo_sessao"] <= PASSO*r["avisos"]
        esp = decompor(r["esperas"])
        assert all(p[6] == p[7] == 0 for p in esp[1:])
        if r["lado"] == "N":
            assert r["avisos"] == r["vetores_primeiro"] == r["prefixo_sessao"] == r["dormidas"] == 0
        elif r["estado"] == "ok":
            assert r["avisos"] == 15 and r["vetores_primeiro"] == 1
            assert r["prefixo_sessao"] % PASSO == 0
    for alvo in ALVOS:
        g = [r for r in linhas if r["alvo_us"] == alvo]
        for k in ("videos", "audios", "video_us", "audio_us", "pts_video_us",
                  "bytes", "sha256", "sequencia", "cursor", "cues", "total"):
            assert len({r[k] for r in g}) == 1, (alvo, k)
    print(midia, len(grupos), "sessões", len(linhas), "marcos", Counter(g[0]["estado"] for _, g in grupos))
    return [g for _, g in grupos]


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--medir":
        medir(sys.argv[2])
    else:
        conferir(Path(sys.argv[1]))
