#!/usr/bin/env python3
"""Exporta apenas os fontes e testes necessários em um tar sem histórico."""
import io
import posixpath
import re
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
REVISOES = {
    "base": "9d62925c33b8b8335dfb533dbd4762cd8f972c5f",
    "nova": "109b50a74123491bd91ed7ccf4dde1e9703acdff",
}
FONTES = ("tests/legmemoria.c", "src/mkv.c", "src/faixasmkv.c", "src/audioinfo.c",
          "src/video_faixa_rotulo.h", "src/audioescolha.c", "src/audioescolha.h",
          "src/audiomemoria.c", "src/audiomemoria.h", "src/modonoite.c")


def incluir(tar, nome, dados):
    info = tarfile.TarInfo(nome)
    info.size = len(dados)
    info.mode = 0o600
    tar.addfile(info, io.BytesIO(dados))


def exportar(tar, destino, revisao):
    arquivos = {}
    indice = subprocess.check_output(["git", "ls-tree", "-r", revisao, "--", "src",
                                      "tests/legmemoria.c"], cwd=ROOT, text=True)
    for item in indice.splitlines():
        modo, tipo, oid, nome = item.split(None, 3)
        if (modo in ("100644", "100755") and tipo == "blob"
                and re.fullmatch(r"(src/[\w./-]+\.(?:h|c|inc)|tests/legmemoria\.c)", nome)):
            arquivos[nome] = oid
    with subprocess.Popen(["git", "cat-file", "--batch"], cwd=ROOT,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE) as git:
        fila, vistos = list(FONTES), set()
        while fila:
            nome = fila.pop()
            if nome in vistos:
                continue
            vistos.add(nome)
            oid = arquivos[nome].encode()
            git.stdin.write(oid + b"\n")
            git.stdin.flush()
            codigo, tipo, tamanho = git.stdout.readline().split()
            if codigo != oid or tipo != b"blob":
                raise ValueError("fonte inesperado")
            dados = git.stdout.read(int(tamanho))
            if git.stdout.readline() != b"\n":
                raise ValueError("fonte incompleto")
            incluir(tar, f"{destino}/{nome}", dados)
            for ref in re.findall(rb'^\s*#\s*include\s*"([^"]+)"', dados, re.M):
                for pasta in (posixpath.dirname(nome), "src"):
                    dep = posixpath.normpath(posixpath.join(pasta, ref.decode()))
                    if dep in arquivos:
                        fila.append(dep)
                        break
        git.stdin.close()
        if git.wait():
            raise RuntimeError("git cat-file falhou")
    # O adaptador JNI em C é idêntico ao commit, sem construir o app Android.
    android = subprocess.check_output(["git", "show", revisao + ":src/video_android.c"], cwd=ROOT)
    assinatura = b"JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFaixa("
    if android.count(assinatura) != 1:
        raise ValueError("A assinatura de nativeFaixa mudou.")
    inicio = android.index(assinatura)
    fim = android.index(b"\n}\n", inicio) + 3
    incluir(tar, f"{destino}/nativeFaixa.inc", android[inicio:fim])
    print(destino, revisao, len(vistos), "fontes + nativeFaixa", file=sys.stderr)


if __name__ == "__main__":
    if sys.stdout.isatty():
        raise SystemExit("Redirecione o tar para uma pasta privada de ensaio.")
    versoes = dict(REVISOES)
    for codigo in sys.argv[1:]:
        if not re.fullmatch("[0-9a-f]{40}", codigo):
            raise SystemExit("Forneça o hash completo do commit adicional.")
        versoes["r" + codigo[:9]] = codigo
    with tarfile.open(fileobj=sys.stdout.buffer, mode="w|") as saida:
        for pasta, commit in versoes.items():
            exportar(saida, pasta, commit)
            incluir(saida, f"{pasta}/revisao", (commit + "\n").encode())
