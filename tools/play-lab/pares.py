#!/usr/bin/env python3
"""Resuma pares do laboratório FFmpeg, preservando regressões e recusando capturas incompletas."""
import argparse
import json
import re
import sys
from pathlib import Path
from statistics import median


def analisar(linhas):
    pares = []
    atual = {}
    tem_fases = None
    for numero, linha in enumerate(linhas, 1):
        if "quadro_decodificado:" not in linha:
            continue
        dados = {}
        for campo in linha.split("quadro_decodificado:", 1)[1].split():
            chave, _, valor = campo.partition("=")
            if chave in dados or not valor or (chave != "modo" and not re.fullmatch(r"[0-9]+", valor)):
                raise ValueError(f"linha {numero}, campo inválido ou repetido")
            dados[chave] = valor
        modo = dados.pop("modo", "")
        if modo != ("completo" if atual else "antecipado"):
            raise ValueError(f"linha {numero}, sequência incompleta ou repetida")
        obrigatorios = {"decisao_ms", "verificacao_ms", "spawn_ms", "ffmpeg_ate_quadro_ms",
                        "busca_ate_quadro_ms", "bytes_iguais"}
        fases = {"ffmpeg_ate_4kib_ms", "restante_yuv_ms"}
        if set(dados) not in (obrigatorios, obrigatorios | fases):
            raise ValueError(f"linha {numero}, campos incompletos ou desconhecidos")
        if tem_fases is None:
            tem_fases = fases <= dados.keys()
        if tem_fases != (fases <= dados.keys()):
            raise ValueError(f"linha {numero}, mistura de versões da medição")
        tempos = {k: int(v) for k, v in dados.items()}
        decisao, imagem = tempos["decisao_ms"], tempos["busca_ate_quadro_ms"]
        ffmpeg = tempos["ffmpeg_ate_quadro_ms"]
        inicio = tempos.get("ffmpeg_ate_4kib_ms", ffmpeg)
        resto = tempos.get("restante_yuv_ms", 0)
        if (imagem < decisao + tempos["verificacao_ms"] + ffmpeg or inicio + resto != ffmpeg
                or inicio < tempos["spawn_ms"] or tempos["bytes_iguais"] != 3840 * 2160 * 3 // 2):
            raise ValueError(f"linha {numero}, tempos ou quadro 4K inválidos")
        atual[modo] = (decisao, imagem, ffmpeg, inicio, resto)
        if modo == "completo":
            a, b = atual["antecipado"], atual["completo"]
            pares.append({
                "decisao_ms": [a[0], b[0]],
                "quadro_ms": [a[1], b[1]],
                "ffmpeg_ms": [a[2], b[2]],
                "economia_decisao_ms": b[0] - a[0],
                "economia_quadro_ms": b[1] - a[1],
                "diferenca_apos_decisao_ms": (a[1] - a[0]) - (b[1] - b[0]),
            })
            if tem_fases:
                pares[-1]["ffmpeg_ate_4kib_ms"] = [a[3], b[3]]
                pares[-1]["restante_yuv_ms"] = [a[4], b[4]]
            atual = {}
    if atual or not pares:
        raise ValueError("captura incompleta ou sem pares decodificados")
    resumo = {
        "pares": len(pares),
        "antecipado_mais_rapido": sum(p["economia_quadro_ms"] > 0 for p in pares),
        "empates": sum(p["economia_quadro_ms"] == 0 for p in pares),
        "antecipado_mais_lento": sum(p["economia_quadro_ms"] < 0 for p in pares),
        "mediana_antecipado_ms": median(p["quadro_ms"][0] for p in pares),
        "mediana_completo_ms": median(p["quadro_ms"][1] for p in pares),
        "mediana_economia_quadro_ms": median(p["economia_quadro_ms"] for p in pares),
        "mediana_economia_decisao_ms": median(p["economia_decisao_ms"] for p in pares),
        "ordem": ["antecipado", "completo"],
        "rodadas": pares,
    }
    if tem_fases:
        for etapa in ("ffmpeg_ate_4kib_ms", "restante_yuv_ms"):
            resumo["mediana_" + etapa] = [median(p[etapa][i] for p in pares) for i in (0, 1)]
    return resumo


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", nargs="?", type=Path, help="saída de fontes_parcial.sh --quadro ou validar.sh --quadro")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    try:
        if args.log:
            with args.log.open(encoding="utf-8", errors="replace") as arq:
                resumo = analisar(arq)
        else:
            resumo = analisar(sys.stdin)
    except (OSError, ValueError) as e:
        parser.error(str(e))
    if args.json:
        print(json.dumps(resumo, ensure_ascii=False, indent=2))
        return
    print("{pares} pares, {antecipado_mais_rapido} mais rápidos, {empates} empates, "
          "{antecipado_mais_lento} mais lentos no modo antecipado".format(**resumo))
    print("Medianas até o quadro decodificado em ms, antecipado {mediana_antecipado_ms}, "
          "completo {mediana_completo_ms}, economia pareada {mediana_economia_quadro_ms}".format(**resumo))
    if "mediana_ffmpeg_ate_4kib_ms" in resumo:
        print("Medianas do FFmpeg em ms, na ordem antecipado e completo. "
              "Primeiros 4 KiB {mediana_ffmpeg_ate_4kib_ms}, "
              "restante do quadro {mediana_restante_yuv_ms}".format(**resumo))
    for i, par in enumerate(resumo["rodadas"], 1):
        if par["economia_quadro_ms"] < 0:
            print(f"Par {i}, economia na decisão {par['economia_decisao_ms']} ms, "
                  f"tempo adicional após a decisão {par['diferenca_apos_decisao_ms']} ms, "
                  f"saldo {par['economia_quadro_ms']} ms")


if __name__ == "__main__":
    main()
