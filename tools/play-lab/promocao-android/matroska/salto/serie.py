"""Um processo por layout, executados em série. N reabre, S guarda a fonte inicial."""
import csv
import os
from pathlib import Path
import re
import subprocess
import sys

CAMPOS = ("bloco ordem posicao lado layout atraso_ms perfil alvo_us amostra estado total cues "
          "destino mapa_us cursor guardou reutilizou saltos ativos_get_indice ativos_abertura_indice "
          "primeira_ns amostra_ns bytes pts_us tamanho sha256 sequencia gets escritos faixas "
          "gets_fim escritos_fim pico_visto ativos_fim vagas_fim inicios encerramentos").split()
CASOS = ([(layout, atraso, "normal") for atraso in (0, 200, 650) for layout in ("final", "frente")]
         + [("final", atraso, perfil) for atraso in (50, 200, 650) for perfil in ("pausa4", "pausa96")]
         + [("final", 0, perfil) for perfil in ("cancelar", "invalido", "truncado")])


def iniciar(layout):
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-Dlab.arquivo=" + layout,
         "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC", "-XX:TieredStopAtLevel=1",
         "-Xms64m", "-Xmx320m", "-cp", os.environ["CLASSPATH_LAB"],
         "space.nuvio.nativelegacy.MedirSaltoKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def executar(p, atraso, perfil, lado):
    p.stdin.write(f"{atraso} {perfil} {lado}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-z_,;]+", linha):
        raise RuntimeError(f"Resposta inesperada em {atraso}/{perfil}/{lado}")
    registros = [r.split(",") for r in linha.split(";")]
    assert all(len(r) == len(CAMPOS) - 7 for r in registros)
    return registros


def medir(destino):
    processos = {}
    try:
        for layout in ("final", "frente"):
            p = processos[layout] = iniciar(layout)
            for lado in "NS":
                assert len(executar(p, 0, "normal", lado)) == 6
        if destino == "--verificar":
            for layout, atraso, perfil in CASOS:
                if atraso not in (0, 50):
                    continue
                for lado in "NS":
                    for linha in executar(processos[layout], atraso, perfil, lado):
                        print(layout, perfil, lado, *linha[:3], *linha[7:13],
                              *linha[14:16], *linha[20:22], *linha[26:], flush=True)
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for b, ordem in enumerate(("NSSN", "SNNS"), 1):
                casos = CASOS if b == 1 else CASOS[7:] + CASOS[:7]
                for layout, atraso, perfil in casos:
                    for pos, lado in enumerate(ordem, 1):
                        for r in executar(processos[layout], atraso, perfil, lado):
                            gravar.writerow([b, ordem, pos, lado, layout, atraso, perfil, *r])
                        arq.flush()
                print("Bloco", b, "concluído", flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
        for p in processos.values():
            if p.wait(timeout=10):
                raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    medir(sys.argv[1])
