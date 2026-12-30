"""Medição pareada, uma JVM, uma sessão por vez. Sem tráfego externo."""
import csv
import os
from pathlib import Path
import re
import subprocess
import sys

CAMPOS = ("rodada ordem posicao mib taxa_mib atraso_ms perfil midia "
          "estado alvo_us instante_ns primeira_ns videos audios video_us audio_us pts_video_us "
          "bytes sha256 sequencia total cues cursor inicio_sonda fim_sonda pedaco_bytes "
          "gets escritos gets_fim escritos_fim reservados inicio_link_ns fim_link_ns "
          "inicio_retorno_ns escritos_retorno contatos esperas faixas "
          "inicio_close_ns fechado_ns ultimo_pacote_ns encerrado_ns pico ativos_fim vagas_fim "
          "inicios encerramentos bytes_eventos limite_individual_bps "
          "inicio_ideal_ns gargalo_ns anterior_us ordem_gargalo "
          "primeiro_ns primeiro_bytes ate32_ns ate32_bytes ate128_ns ate128_bytes "
          "extrator_primeiro_ns extrator128_ns").split()
ORDENS = ("421", "124", "214", "412", "142", "241")
CASOS = {
    "regular": [(2, 25, "normal"), (2, 350, "normal"), (8, 25, "normal"),
                (8, 350, "normal"), (8, 25, "limitada"), (8, 350, "limitada")],
    "alta": [(8, 350, "normal"), (8, 350, "limitada")],
    "controles": [(8, 25, "sonda_curta"), (8, 25, "bloco_curto"), (8, 350, "cancelar")],
}
ALVOS = (0, 1_000_000, 1_500_000, 2_500_000, 5_000_000, 8_000_000,
         10_000_000, 12_000_000, 14_000_000, 16_000_000)


def iniciar(alta):
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC",
         "-XX:TieredStopAtLevel=1", "-Xms128m", "-Xmx1024m", "-Dmidia=" + ("alta" if alta else "."),
         "-cp", os.environ["CLASSPATH_LAB"], "space.nuvio.nativelegacy.MedirBlocoKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def executar(p, taxa, atraso, perfil, mib):
    p.stdin.write(f"{taxa} {atraso} {perfil} {mib}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-z_,;]+", linha):
        raise RuntimeError(f"Resposta inesperada em {taxa}/{atraso}/{perfil}/{mib}")
    registros = [r.split(",") for r in linha.split(";")]
    assert all(len(r) == len(CAMPOS) - 8 for r in registros)
    return registros


def plano(midia):
    casos = CASOS[midia]
    ordens = ORDENS[:2] if midia == "controles" else ORDENS
    for rodada, ordem in enumerate(ordens, 1):
        deslocamento = (rodada - 1) % len(casos)
        for taxa, atraso, perfil in casos[deslocamento:] + casos[:deslocamento]:
            for pos, mib in enumerate(ordem, 1):
                yield rodada, ordem, pos, int(mib), taxa, atraso, perfil, midia


def medir(destino):
    alta = destino in ("alta.csv", "--verificar-alta")
    midia = Path(destino).stem
    p = iniciar(alta)
    try:
        for mib in (4, 2, 1):
            dados = executar(p, 32, 0, "normal", mib)
            assert len(dados) == len(ALVOS)
            print("Aquecimento", mib, dados[0][:3], dados[-1][:10], dados[-1][18:22], flush=True)
        if destino.startswith("--verificar"):
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for tentativa in plano(midia):
                rodada, ordem, pos, mib, taxa, atraso, perfil, _ = tentativa
                for r in executar(p, taxa, atraso, perfil, mib):
                    gravar.writerow([*tentativa, *r])
                arq.flush()
                if pos == 3:
                    print(midia, rodada, ordem, taxa, atraso, perfil, "concluído", flush=True)
    finally:
        p.stdin.close()
        if p.wait(timeout=10):
            raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    medir(sys.argv[1])
