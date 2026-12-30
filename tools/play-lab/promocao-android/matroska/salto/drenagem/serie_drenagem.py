"""Duas ordens por caso, sem executar mais de uma medição por vez."""
import csv
from pathlib import Path
import sys

base = Path(__file__).resolve().parent
origem = base if (base / "serie.py").is_file() else base.parent
if not (origem / "serie.py").is_file():
    raise FileNotFoundError("Falta a série N/S do laboratório de salto")
sys.path.insert(0, str(origem))
import serie

CAMPOS = serie.CAMPOS + (
    "esperados disponiveis copiados janela_ns consulta_ns completa_ns "
    "apos_cancelar_ns erro_auxiliar ate_indice_ns decisao_ns").split()
ORDENS = ("NDDN", "DNND")
CASOS = ([("final", n, "normal") for n in (0, 50, 200, 650)]
         + [("frente", 200, "normal")]
         + [("final", n, "pausa4") for n in (50, 200)]
         + [("final", n, "pausa96") for n in (50, 200, 650)]
         + [("final", 200, "pausa512")]
         + [("final", n, "lenta") for n in (200, 650)]
         + [("final", 0, p) for p in ("cancelar", "invalido", "truncado")])


def executar(destino):
    serie.CAMPOS = CAMPOS
    processos = {}
    try:
        for layout in ("final", "frente"):
            p = processos[layout] = serie.iniciar(layout)
            for marca in "ND":
                assert len(serie.executar(p, 0, "normal", marca)) == 6
        if destino == "--verificar":
            for layout, atraso, perfil in CASOS:
                if atraso == 650:
                    continue
                r = serie.executar(processos[layout], atraso, perfil, "D")[0]
                print(layout, atraso, perfil, r[2], r[9], r[20], *r[-10:], flush=True)
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for b, ordem in enumerate(ORDENS, 1):
                casos = CASOS if b == 1 else CASOS[8:] + CASOS[:8]
                for layout, atraso, perfil in casos:
                    for pos, marca in enumerate(ordem, 1):
                        for r in serie.executar(processos[layout], atraso, perfil, marca):
                            gravar.writerow([b, ordem, pos, marca, layout, atraso, perfil, *r])
                        arq.flush()
                print("Bloco", b, "concluído", flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
        for p in processos.values():
            if p.wait(timeout=10):
                raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    executar(sys.argv[1])
