"""Medição pareada, uma JVM, uma sessão por vez. Sem tráfego externo."""
import csv
import os
from pathlib import Path
import re
import subprocess
import sys

CAMPOS = ("bloco ordem posicao lado taxa_mib atraso_ms perfil "
          "estado alvo_us instante_ns primeira_ns videos audios video_us audio_us pts_video_us "
          "bytes sha256 sequencia total cues cursor inicio_sonda fim_sonda dividiu "
          "gets escritos gets_fim escritos_fim reservados inicio_link_ns fim_link_ns "
          "inicio_retorno_ns escritos_retorno contatos esperas faixas "
          "inicio_close_ns fechado_ns ultimo_pacote_ns encerrado_ns pico ativos_fim vagas_fim "
          "inicios encerramentos bytes_eventos").split()
ORDENS = ("NBBN", "BNNB")
CASOS = ([(mib, atraso, "normal") for mib in (2, 8) for atraso in (25, 350)]
         + [(8, 25, perfil) for perfil in ("sonda_curta", "bloco_curto", "cancelar")])
ALVOS = (0, 1_000_000, 1_500_000, 2_500_000, 5_000_000)


def iniciar():
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC",
         "-XX:TieredStopAtLevel=1", "-Xms96m", "-Xmx384m", "-cp", os.environ["CLASSPATH_LAB"],
         "space.nuvio.nativelegacy.MedirBlocoKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def executar(p, mib, atraso, perfil, lado):
    p.stdin.write(f"{mib} {atraso} {perfil} {lado}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-z_,;]+", linha):
        raise RuntimeError(f"Resposta inesperada em {mib}/{atraso}/{perfil}/{lado}")
    registros = [r.split(",") for r in linha.split(";")]
    assert all(len(r) == len(CAMPOS) - 7 for r in registros)
    return registros


def medir(destino):
    p = iniciar()
    try:
        for lado in "NB":
            dados = executar(p, 16, 0, "normal", lado)
            assert len(dados) == len(ALVOS)
        if destino == "--verificar":
            for mib, atraso, perfil in (CASOS[2], *CASOS[4:]):
                for lado in "NB":
                    dados = executar(p, mib, atraso, perfil, lado)
                    for r in dados:
                        print(perfil, lado, *r[:3], *r[4:10], r[17], *r[18:22], *r[27:29], flush=True)
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for b, ordem in enumerate(ORDENS, 1):
                casos = CASOS if b == 1 else CASOS[3:] + CASOS[:3]
                for mib, atraso, perfil in casos:
                    for pos, lado in enumerate(ordem, 1):
                        for r in executar(p, mib, atraso, perfil, lado):
                            gravar.writerow([b, ordem, pos, lado, mib, atraso, perfil, *r])
                        arq.flush()
                    print("Bloco", b, mib, atraso, perfil, "concluído", flush=True)
    finally:
        p.stdin.close()
        if p.wait(timeout=10):
            raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    medir(sys.argv[1])
