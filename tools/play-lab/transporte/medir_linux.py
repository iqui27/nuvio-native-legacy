#!/usr/bin/env python3
"""Acrescenta as métricas de carga de uma rodada em namespace Linux isolado."""
import argparse
import json
import os
from pathlib import Path
import resource
import socket
import subprocess
import sys
import time


def contadores():
    dados = {}
    for linha in Path("/proc/stat").read_text(encoding="ascii").splitlines():
        campos = linha.split()
        if campos and campos[0].startswith("cpu") and campos[0][3:].isdigit():
            dados[int(campos[0][3:])] = tuple(map(int, campos[1:9]))
    return dados


def ocupacao(antes, depois, indices):
    # user, nice, system, idle, iowait, irq, softirq, steal. Não somar guest novamente.
    delta = [sum(depois[i][j] - antes[i][j] for i in indices) for j in range(8)]
    if sum(delta) <= 0:
        raise ValueError("intervalo sem amostra de CPU")
    return round(100 * (1 - (delta[3] + delta[4]) / sum(delta)), 2)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("saida", type=Path, help="diretório novo para dados e carga")
    saida = parser.parse_args().saida
    if {nome for _, nome in socket.if_nameindex()} != {"lo"}:
        parser.error("execute o ensaio em namespace de rede só com loopback")
    afinidade = os.sched_getaffinity(0)
    antes = contadores()
    inicio = time.perf_counter()
    subprocess.run([sys.executable, "-B", Path(__file__).with_name("medir.py"), saida], check=True)
    duracao = time.perf_counter() - inicio
    depois = contadores()
    uso = resource.getrusage(resource.RUSAGE_CHILDREN)
    carga = {
        "vcpus_vm": len(antes),
        "vcpus_afinidade": len(afinidade),
        "ocupacao_vm_pct": ocupacao(antes, depois, antes),
        "ocupacao_selecao_pct": ocupacao(antes, depois, afinidade),
        "duracao_ms": round(duracao * 1000),
        "cpu_usuario_ms": round(uso.ru_utime * 1000),
        "cpu_sistema_ms": round(uso.ru_stime * 1000),
    }
    with (saida / "carga.json").open("x", encoding="utf-8") as arquivo:
        arquivo.write(json.dumps(carga, indent=2) + "\n")


if __name__ == "__main__":
    main()
