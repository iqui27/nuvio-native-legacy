"""Somente o loopback da JVM de laboratório, nas condições de tamanhos/."""
import csv
from pathlib import Path
import re
import sys

raiz = Path(__file__).resolve().parent
if not (raiz / "serie.py").exists():
    sys.path.insert(0, str(raiz.parent / "tamanhos"))
from serie import ALVOS, CAMPOS as ORIGINAIS, CASOS, iniciar

CAMPOS = ORIGINAIS[:3] + ["lado"] + ORIGINAIS[4:] + [
    "prefixo_sessao", "leituras_sessao", "espera_sessao_ns", "maior_espera_sessao_ns"]
DEFESAS = ("inteiro", "sem_etag", "fraca", "curta", "retry_antes", "retry_mudou", "mudou",
           "perdeu", "duplicou", "sonda_trocada", "url", "pedido", "redirecionou", "inteira200",
           "invalida416", "offset", "fim", "excesso", "total", "comprimento", "codificada",
           "multipart", "truncada", "interromper_antes", "interromper_depois", "fechar_depois",
           "fraca_depois", "com_icy", "duplicou_faixa", "mudou_seguinte")


def plano(midia):
    ordens = ("NC", "CN") if midia == "controles" else ("NCCN", "CNNC")
    for rodada, ordem in enumerate(ordens, 1):
        cenarios = CASOS[midia]
        for taxa, atraso, perfil in cenarios if rodada == 1 else reversed(cenarios):
            for pos, lado in enumerate(ordem, 1):
                yield rodada, ordem, pos, lado, taxa, atraso, perfil, midia


def executar(p, taxa, atraso, perfil, lado):
    p.stdin.write(f"{taxa} {atraso} {perfil} {lado}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-z_,;]+", linha):
        raise RuntimeError(f"Resposta inesperada em {taxa}/{atraso}/{perfil}/{lado}")
    registros = [r.split(",") for r in linha.split(";")]
    assert all(len(r) == len(CAMPOS) - 8 for r in registros)
    return registros


def medir(destino):
    midia = Path(destino).stem
    p = iniciar(destino in ("alta.csv", "--verificar-alta"))
    try:
        for lado in ("N", "C"):
            dados = executar(p, 32, 0, "normal", lado)
            assert len(dados) == len(ALVOS)
            print("Aquecimento", lado, "prefixo em bytes", dados[-1][-4], flush=True)
        if destino.startswith("--verificar"):
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for tentativa in plano(midia):
                rodada, ordem, pos, lado, taxa, atraso, perfil, _ = tentativa
                for r in executar(p, taxa, atraso, perfil, lado):
                    gravar.writerow([*tentativa, *r])
                arq.flush()
                if pos == len(ordem):
                    print(midia, rodada, ordem, taxa, atraso, perfil, flush=True)
    finally:
        p.stdin.close()
        if p.wait(timeout=10):
            raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    medir(sys.argv[1])
