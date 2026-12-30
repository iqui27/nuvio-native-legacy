"""Controle separado, com atraso maior para que o primeiro bloco esteja pendente."""
from pathlib import Path
import csv
import sys

from serie import CAMPOS, ORDENS, executar, iniciar
from analise import leituras


def medir(destino):
    p = iniciar()
    try:
        with destino.open("x", encoding="ascii", newline="") as arquivo:
            tabela = csv.writer(arquivo, lineterminator="\n")
            tabela.writerow(CAMPOS)
            for bloco, ordem in enumerate(ORDENS, 1):
                for pos, lado in enumerate(ordem, 1):
                    [r] = executar(p, 8, 350, "cancelar", lado)
                    tabela.writerow([bloco, ordem, pos, lado, 8, 350, "cancelar", *r])
                    arquivo.flush()
    finally:
        p.stdin.close()
        assert not p.wait(timeout=10)


def analisar(caminho):
    with caminho.open(encoding="ascii", newline="") as arquivo:
        leitor = csv.DictReader(arquivo)
        assert leitor.fieldnames == CAMPOS
        texto = {"estado", "ordem", "lado", "perfil", "esperas", "faixas", "sha256", "sequencia"}
        linhas = [{k: v if k in texto else int(v) for k, v in r.items()} for r in leitor]
    assert [(r["bloco"], r["ordem"], r["posicao"], r["lado"]) for r in linhas] == [
        (b, ordem, pos, lado) for b, ordem in enumerate(ORDENS, 1) for pos, lado in enumerate(ordem, 1)]
    for r in linhas:
        assert (r["perfil"], r["taxa_mib"], r["atraso_ms"]) == ("cancelar", 8, 350)
        assert r["estado"] == "cancelado" and r["alvo_us"] == 0
        pedidos, esperas = leituras(r)
        assert len(esperas) == 1 and esperas[0][3] == 0
        assert r["inicios"] == r["encerramentos"] == 3
        assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and r["pico"] <= 4
        assert r["bytes_eventos"] == r["fim_sonda"] + r["total"] - r["cues"]
        assert r["inicio_close_ns"] <= r["fechado_ns"] <= r["encerrado_ns"]
    print(len(linhas), "interrupções com primeiro resultado pendente, todas com 4 vagas livres")
    for lado in "NB":
        g = [r for r in linhas if r["lado"] == lado]
        print(lado, "pior close em ms", round(max(r["fechado_ns"]-r["inicio_close_ns"] for r in g)/1e6, 3))


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--medir":
        medir(Path(sys.argv[2]))
    elif len(sys.argv) != 2:
        raise SystemExit("Uso: cancelar.py [--medir] ARQUIVO")
    analisar(Path(sys.argv[-1]))
