#!/usr/bin/env python3
"""Valida as capturas e publica o diretório inteiro com rename sem sobrescrita."""
import csv
import ctypes
import hashlib
import os
from pathlib import Path
import re
import shutil
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageChops

QUADRO = (1920, 1080)
SN01 = {"SN01": ("gwWWR", "ukgsK")}
DIAGNOSTICO = {
    "SN02": ("HtxQP", "W1ovH5"),
    "SN03": ("ym76c", "cHmvu"),
    "SN04": ("pKHob", "VaSjt"),
    "T6-000": ("t23Eo", "ofKhg"),
    "T6-080": ("IAmaK", "hWwyK"),
    "T6-160": ("u9Vdac", "nmxqL"),
    "T6-RM": ("LXy8c", "bHDLs"),
}


def abrir_png(caminho):
    with Image.open(caminho) as origem:
        if origem.format != "PNG" or origem.size != QUADRO:
            raise ValueError(f"Esperado PNG 1920×1080: {caminho}")
        imagem = origem.convert("RGB")
        if all(lo == hi for lo, hi in imagem.getextrema()):
            raise ValueError(f"PNG sem conteúdo visual: {caminho}")
        return imagem


def conferir_referencia(insumos, nome):
    # md5sum (hex  arquivo) e md5 do macOS (MD5 (arquivo) = hex).
    hashes = set()
    for linha in (insumos / "md5.txt").read_text().splitlines():
        gnu = re.fullmatch(r"([a-fA-F0-9]{32})\s+\*?(.+)", linha.strip())
        bsd = re.fullmatch(r"MD5\s*\((.+)\)\s*=\s*([a-fA-F0-9]{32})", linha.strip())
        if gnu and Path(gnu[2]).name == nome:
            hashes.add(gnu[1].lower())
        if bsd and Path(bsd[1]).name == nome:
            hashes.add(bsd[2].lower())
    recebido = hashlib.md5((insumos / nome).read_bytes()).hexdigest()
    if hashes != {recebido}:
        raise ValueError(f"MD5 oficial ausente, ambíguo ou divergente: {nome} ({recebido})")
    return recebido


def comparar(insumos, preparo, estado, material, ref):
    esperado = conferir_referencia(insumos, ref)
    esquerda = abrir_png(insumos / ref)
    direita = abrir_png(preparo / f"app-{estado}-{material}.png")
    painel = Image.new("RGB", (3840, 1080))
    painel.paste(esquerda, (0, 0))
    painel.paste(direita, (1920, 0))
    arquivo = preparo / f"comparativo-{estado}-{material}.png"
    painel.save(arquivo)
    with Image.open(arquivo) as gravado:
        if gravado.size != (3840, 1080):
            raise ValueError(f"Dimensão inesperada: {arquivo}")
        for x, fonte in ((0, esquerda), (1920, direita)):
            metade = gravado.crop((x, 0, x + 1920, 1080))
            if ImageChops.difference(metade, fonte).getbbox():
                raise ValueError(f"Pixels alterados na composição: {arquivo}")
    return f"MD5 oficial {ref} {esperado}\n"


def conferir_t6(preparo, estados):
    for material in ("vidro", "solido"):
        quadros = []
        for nome, esperado in (("000", 0), ("080", 80), ("160", 160), ("RM", 0)):
            amostra = f"app-T6-{nome}-{material}"
            linha = estados[amostra]
            if int(linha["t_evento_ms"]) != esperado or linha["fase"] != "veredito":
                raise ValueError(f"Tempo ou fase inesperados em {amostra}: {linha}")
            if linha["sonda"] != "0":
                raise ValueError(f"Sonda ativa em {amostra}")
            quadros.append(abrir_png(preparo / f"{amostra}.png"))
        for anterior, atual in zip(quadros[:2], quadros[1:3]):
            if not ImageChops.difference(anterior, atual).getbbox():
                raise ValueError(f"Transição T6 sem variação entre quadros em {material}")


def publicar(preparo, destino):
    # RENAME_NOREPLACE impede até a troca de um diretório vazio concorrente.
    rename = ctypes.CDLL(None, use_errno=True).renameat2
    rename.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_uint]
    rename.restype = ctypes.c_int
    if rename(-100, os.fsencode(preparo), -100, os.fsencode(destino), 1):
        erro = ctypes.get_errno()
        raise OSError(erro, os.strerror(erro), destino)


def main():
    alvo = sys.argv[1]
    insumos, preparo, destino = map(Path, sys.argv[2:])
    if alvo == "antes":
        for caso in ("B1", "B6", "B10", "B12"):
            for material in ("vidro", "solido"):
                for estado in ("sem-ok", "com-ok"):
                    abrir_png(preparo / f"{caso}-{material}-{estado}.png")
                if caso != "B12":
                    abrir_png(preparo / f"{caso}-{material}-veredito.png")
                if caso == "B1":
                    abrir_png(preparo / f"B1-{material}-guia.png")
                if caso == "B6":
                    abrir_png(preparo / f"B6-{material}-origem-ajuda.png")
    else:
        capturas = SN01 if alvo == "checkpoint-sn01" else DIAGNOSTICO
        if alvo == "r2":
            capturas = SN01 | DIAGNOSTICO
        abrir_png(insumos / "BPG9N-limpo.png")
        fundo = hashlib.sha256((insumos / "BPG9N-limpo.png").read_bytes()).digest()
        with (preparo / "estados.tsv").open() as log:
            dados = (linha for linha in log if not linha.startswith("#"))
            estados = {linha["amostra"]: linha for linha in csv.DictReader(dados, delimiter="\t")}
        with (preparo / "revisao.txt").open("a") as revisao:
            for estado, ids in capturas.items():
                for material, ref in zip(("vidro", "solido"), ids):
                    nome = f"{ref}.png"
                    if hashlib.sha256((insumos / nome).read_bytes()).digest() == fundo:
                        raise ValueError(f"A prancha {nome} não pode servir de fundo")
                    estado_app = estados[f"app-{estado}-{material}"]
                    if estado_app["escala"] != "1.00" or estado_app["mov_reduzido"] != str(int(estado == "T6-RM")):
                        raise ValueError(f"Ajustes inesperados: {estado_app}")
                    revisao.write(comparar(insumos, preparo, estado, material, nome))
                vidro = abrir_png(preparo / f"app-{estado}-vidro.png")
                solido = abrir_png(preparo / f"app-{estado}-solido.png")
                if not ImageChops.difference(vidro, solido).getbbox():
                    raise ValueError(f"Vidro e Sólido renderizaram imagens idênticas em {estado}")
        if "T6-000" in capturas:
            conferir_t6(preparo, estados)
            for material in ("vidro", "solido"):
                for tecla, aberto, fase in (("sem-ok", "1", "veredito"), ("com-ok", "0", "veredito")):
                    amostra = f"B12-depois-{material}-{tecla}"
                    linha = estados[amostra]
                    if linha["aberto"] != aberto or linha["fase"] != fase:
                        raise ValueError(f"B12: estado inesperado em {amostra}: {linha}")
                    abrir_png(preparo / f"{amostra}.png")
                for passo, fase in (("aberto", "envio"), ("volta", "sintoma")):
                    amostra = f"SN01-enviados-{material}-{passo}"
                    linha = estados[amostra]
                    if linha["aberto"] != "1" or linha["fase"] != fase:
                        raise ValueError(f"Enviados: estado inesperado em {amostra}: {linha}")
                    abrir_png(preparo / f"{amostra}.png")
    arquivos = sorted(p for p in preparo.iterdir() if p.is_file())
    (preparo / "SHA256SUMS").write_text(
        "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in arquivos)
    )
    # As capturas são feitas em RAM. A cópia final usa o filesystem do destino
    # para que o rename seja atômico.
    with TemporaryDirectory(prefix=f".{destino.name}-sintoma.", dir=destino.parent) as pasta:
        entrega = Path(pasta) / "entrega"
        shutil.copytree(preparo, entrega)
        publicar(entrega, destino)
    print(f"Publicado: {destino}")


if __name__ == "__main__":
    main()
