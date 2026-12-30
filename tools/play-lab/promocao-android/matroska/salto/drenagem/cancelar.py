"""Lote independente com cancelamento real da mesma thread em posições diferentes da carga."""
import csv
from pathlib import Path
from statistics import median
import sys
from serie_drenagem import CAMPOS, ORDENS, serie
from analise_drenagem import validar_entrada

ATRASOS = (0, 5, 30, 100)


def medir(caminho):
    serie.CAMPOS = CAMPOS
    p = serie.iniciar("final")
    try:
        # Os dois aquecimentos são cancelados e ficam fora da tabela.
        for lado in "ND":
            serie.executar(p, 0, "cancelar", lado)
        with caminho.open("x", encoding="ascii", newline="") as arq:
            saida = csv.writer(arq, lineterminator="\n")
            saida.writerow(CAMPOS)
            for b, ordem in enumerate(ORDENS, 1):
                for atraso in (ATRASOS if b == 1 else reversed(ATRASOS)):
                    for pos, lado in enumerate(ordem, 1):
                        [r] = serie.executar(p, atraso, "cancelar", lado)
                        saida.writerow([b, ordem, pos, lado, "final", atraso, "cancelar", *r])
                        arq.flush()
    finally:
        p.stdin.close()
        if p.wait(timeout=10):
            raise RuntimeError("Falha na JVM")


def analisar(caminho):
    with caminho.open(encoding="ascii", newline="") as entrada:
        tabela = csv.DictReader(entrada)
        assert tabela.fieldnames == CAMPOS
        texto = {"lado", "ordem", "layout", "perfil", "estado", "saltos", "sha256", "sequencia", "faixas"}
        linhas = [{k: v if k in texto else int(v) for k, v in r.items()} for r in tabela]
    assert [(r["bloco"], r["atraso_ms"], r["posicao"]) for r in linhas] == [
        (b, t, i) for b in (1, 2) for t in (ATRASOS if b == 1 else reversed(ATRASOS)) for i in range(1, 5)]
    for r in linhas:
        assert r["ordem"] == ORDENS[r["bloco"] - 1]
        assert r["lado"] == r["ordem"][r["posicao"] - 1]
        assert r["perfil"] == "cancelar" and r["layout"] == "final" and r["estado"] == "cancelado"
        assert r["alvo_us"] == r["amostra"] == 0 and r["amostra_ns"] == -1
        assert r["bytes"] == r["cursor"] > 0 and r["sha256"] == r["sequencia"] == "-"
        assert r["gets"] == r["gets_fim"] == r["inicios"] == r["encerramentos"] == 2
        assert r["faixas"] == f'0-1048575_{r["cues"]}-{r["total"] - 1}'
        assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4
        assert r["pico_visto"] == (2 if r["lado"] == "D" else 1)
        validar_entrada(r, r["lado"], r["layout"], r["perfil"], True)
    print(len(linhas), "cancelamentos limpos")
    for atraso in ATRASOS:
        linhas_d = [r for r in linhas if r["atraso_ms"] == atraso and r["lado"] == "D"]
        copias = [r["copiados"] for r in linhas_d]
        print(atraso, "ms", "cópias", min(copias), median(copias), max(copias),
              "concluídas", sum(r["completa_ns"] > 0 for r in linhas_d),
              "maior tempo residual do auxiliar em ms",
              round(max(r["apos_cancelar_ns"] for r in linhas_d) / 1e6, 3))


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--medir":
        medir(Path(sys.argv[2]))
    elif len(sys.argv) != 2:
        raise SystemExit("Uso: cancelar.py [--medir] ARQUIVO")
    analisar(Path(sys.argv[-1]))
