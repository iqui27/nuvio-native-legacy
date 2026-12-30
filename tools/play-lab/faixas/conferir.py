#!/usr/bin/env python3
"""Confere os CSVs publicados sem recompilar o app ou gerar mídia."""
import csv
import hashlib
import re
from collections import Counter
from pathlib import Path

from comparar import CASOS
from gerar import ORDEM, SOM, TEXTO
from verificar import exigir

RAIZ = Path(__file__).resolve().parent
VERSOES = ("9d62925c3", "109b50a74", "6783237cc", "ed92eb1ae", "122195f46", "248038363")
HASHES = {
    "amostras.csv": "e9edff8749f878e4304458a1099a7d1c22c33b281a6d0dacc9ea345c7c4eae33",
    "escolhas.csv": "d90b9bf73541de90f25a64de239a03bb82685bd96a55061427020402bc01640a",
    "escolhas_android.csv": "cd5dee520c86867da972101b8db978dbdc09c87c403db5f6c7ef7dd7f11987b4",
}


def ler(nome):
    arquivo = RAIZ / nome
    exigir(hashlib.sha256(arquivo.read_bytes()).hexdigest() == HASHES[nome], f"Série alterada em {nome}")
    with arquivo.open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def sinais(valor, arquivo, memoria):
    m = re.fullmatch(r"(\w+)@(\d) (\w+)@(\d)(?: \[(\d+)/(\d+)\])?", valor)
    exigir(m and bool(m[5]) == memoria, f"Registro inválido em {arquivo}")
    audio, texto, _ = ORDEM[arquivo]
    exigir(int(m[2]) < len(audio) and int(m[4]) < len(texto), f"Índice inválido em {arquivo}")
    exigir(SOM[int(audio[int(m[2])])][0] == m[1] and TEXTO[int(texto[int(m[4])])][0] == m[3],
           f"Posição não corresponde ao sinal em {arquivo}")
    return m[1], m[3]


def conferir(nome, esperado):
    linhas = ler(nome)
    exigir(len(linhas) == len(CASOS) == 34, "Matriz incompleta")
    exigir(tuple(linhas[0])[3:] == VERSOES, "Revisões fora da ordem")
    exigir(Counter(r["classe"] for r in linhas) == {"distinta": 29, "ordem": 2, "sem_pista": 2, "parcial": 1},
           "Mistura de classes")
    for rev, total in zip(VERSOES, esperado, strict=True):
        faltas, distintas = [], []
        for r, c in zip(linhas, CASOS, strict=True):
            exigir((r["caso"], r["classe"]) == (c.nome, c.classe), "Cenário fora da ordem")
            inicio = sinais(r["abertura"], c.primeiro, False)
            exigir(inicio == (c.alvo_audio, c.alvo_texto), "Referência diferente da escolhida")
            final = sinais(r[rev], c.fim, nome == "escolhas_android.csv" and c.audio >= 0)
            if inicio != final:
                faltas.append(c.nome)
                if c.classe == "distinta":
                    distintas.append(c.nome)
        exigir(len(distintas) == total, f"{rev} divergiu da contagem publicada")
        print(nome, rev, f"{34-len(faltas)}/34", f"{29-len(distintas)}/29 em casos distinguíveis")
    exigir(distintas == ["auto_comentario"] and len(faltas) == 6, "As diferenças da última revisão mudaram")


if __name__ == "__main__":
    amostras = ler("amostras.csv")
    exigir(len(amostras) == 9 and len({a["sha256_pacotes_e_tempos"] for a in amostras}) == 9,
           "Falta a identidade de uma das nove trilhas")
    exigir(len({a["sha256_pcm_s16le"] for a in amostras if a["sha256_pcm_s16le"]}) == 4,
           "Os quatro sinais de áudio precisam ser distintos")
    conferir("escolhas.csv", [14, 14, 11, 9, 9, 1])
    conferir("escolhas_android.csv", [14, 14, 12, 10, 9, 1])
