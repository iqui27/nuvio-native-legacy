"""Séries independentes da medição N/S. Usa as mesmas JVMs e o mesmo extrator."""
import csv
from pathlib import Path
import sys

# A versão preparada reúne os scripts no mesmo diretório. No checkout, a
# série N/S fica no diretório pai. Não carregar um pacote de nome semelhante.
base = Path(__file__).resolve().parent
origem = base if (base / "serie.py").is_file() else base.parent
if not (origem / "serie.py").is_file():
    raise FileNotFoundError("Falta a série N/S do laboratório de salto")
sys.path.insert(0, str(origem))
import serie

CAMPOS = serie.CAMPOS + "esperados disponiveis copiados janela_ns consulta_ns".split()
FILTRO = [("final", n, "normal") for n in (0, 200, 650)] + [
    ("final", 200, "pausa96"), ("final", 0, "truncado")]
serie.CAMPOS = CAMPOS


def executar(destino):
    teste = destino == "--verificar"
    lado = "V"
    ordens = ["NVVN"]
    casos = FILTRO
    p = serie.iniciar("final")
    try:
        for marca in ("N", lado):
            linhas = serie.executar(p, 0, "normal", marca)
            assert len(linhas) == 6
        if teste:
            for atraso in (0, 200, 650):
                linhas = serie.executar(p, atraso, "normal", lado)
                print(lado, atraso, linhas[0][9], *linhas[0][-5:], flush=True)
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for b, ordem in enumerate(ordens, 1):
                for layout, atraso, perfil in casos:
                    for pos, marca in enumerate(ordem, 1):
                        for r in serie.executar(p, atraso, perfil, marca):
                            gravar.writerow([b, ordem, pos, marca, layout, atraso, perfil, *r])
                        arq.flush()
                print("Bloco", b, "concluído", flush=True)
    finally:
        p.stdin.close()
        if p.wait(timeout=10):
            raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    executar(sys.argv[1])
