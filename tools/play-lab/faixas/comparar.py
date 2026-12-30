#!/usr/bin/env python3
"""Compara escolhas de código compilado com identidades independentes por pacote e PCM."""
import argparse
import csv
from pathlib import Path
import re
import subprocess
from typing import NamedTuple

from gerar import ORDEM, PASTA, SOM, TEXTO
from verificar import exigir, verificar


class Caso(NamedTuple):
    nome: str
    fim: str
    alvo_audio: str
    alvo_texto: str
    primeiro: str = "base"
    pref: str = "en"
    audio: int = -1      # -1 = nenhuma escolha manual anterior
    texto: int = -1
    grupo: str = "A"
    noite: int = 0       # 0 desligado, 1 estéreo, 2 processamento
    ep: int = 0
    classe: str = "distinta"


# Oráculos definidos por identidade de sinal, nunca pelo número após a troca.
CASOS = [
    Caso("auto_igual", "base", "en51", "inteira"),
    Caso("auto_en", "idioma", "en51", "inteira"),
    Caso("auto_pt", "idioma", "pt51", "forcada", pref="pt"),
    Caso("auto_canais", "canais", "pt51", "forcada", pref="pt", classe="ordem"),
    Caso("auto_comentario", "comentario", "pt20", "forcada", "canais", "pt"),
    Caso("mem_canais", "canais", "pt51", "forcada", audio=0),
    Caso("mem_principal", "inversao", "pt20", "forcada", audio=2),
    Caso("mem_comentario", "inversao", "coment", "forcada", audio=3),
    Caso("ep_principal", "inversao", "pt20", "forcada", audio=2, ep=1),
    Caso("ep_outro_grupo", "inversao", "pt20", "forcada", audio=2, ep=1, grupo="B"),
    Caso("outro_grupo", "inversao", "pt20", "forcada", audio=2, grupo="B"),
    Caso("outro_comentario", "inversao", "coment", "forcada", audio=3, grupo="B"),
    Caso("homonimas_iguais", "iguais", "coment", "forcada", "iguais", audio=3),
    Caso("homonimas_invertidas", "iguais_inv", "pt20", "forcada", "iguais", audio=2,
         classe="sem_pista"),
    Caso("noite_estereo", "canais", "pt20", "forcada", pref="pt", noite=1),
    Caso("noite_processa", "canais", "pt51", "forcada", pref="pt", noite=2, classe="ordem"),
    Caso("noite_memoria", "canais", "pt51", "forcada", audio=0, noite=1),
    Caso("auto_inteira", "forcada", "en51", "inteira"),
    Caso("auto_forcada", "forcada", "pt51", "forcada", pref="pt"),
    Caso("auto_sdh", "sdh", "en51", "inteira"),
    Caso("mem_inteira", "forcada", "en51", "inteira", texto=0),
    Caso("mem_forcada", "forcada", "pt51", "forcada", pref="pt", texto=1),
    Caso("mem_inteira_sdh", "sdh", "en51", "inteira", texto=0),
    Caso("mem_sdh", "sdh", "en51", "sdh", texto=2),
    Caso("mem_inteira_pt", "forcada", "pt51", "inteira", pref="pt", texto=0),
    Caso("mem_inteira_grupo", "forcada", "en51", "inteira", texto=0, grupo="B"),
    Caso("nomes_auto", "nomes_inv", "en51", "inteira", "nomes"),
    Caso("nomes_memoria", "nomes_inv", "en51", "inteira", "nomes", texto=0),
    Caso("flags_auto", "flags_inv", "en51", "inteira", "flags"),
    Caso("flags_memoria", "flags_inv", "en51", "inteira", "flags", texto=0, classe="parcial"),
    Caso("flags_forcada", "flags_inv", "pt51", "forcada", "flags", "pt", texto=1),
    Caso("sem_classificacao", "cegas_inv", "en51", "inteira", "cegas", classe="sem_pista"),
    # Controles adicionais. Mantido o alvo pt20 de auto_comentario acima.
    Caso("auto_base_comentario", "comentario", "pt51", "forcada", pref="pt"),
    Caso("auto_dupla", "dupla_inv", "pt20", "forcada", "dupla", "pt"),
]


def conferir_metadados(nome, vetores, android):
    som, texto, modo = ORDEM[nome]
    tipos = {"flags": [0, 1, 3, 0], "cegas": [0, 0, 0, 0]}.get(modo, [4, 1, 3, 4])
    exigir(len(vetores) == 4, "lista incompleta")
    for i, linha in enumerate(vetores):
        _, ordem, idioma, canais, rotulo, lingua, tipo, nome_leg = linha
        s = int(texto[i])
        exigir(int(ordem) == i, "ordinal divergente")
        if i < len(som):
            a = int(som[i])
            exigir((idioma, int(canais)) == (SOM[a][1], SOM[a][3]), "áudio divergente")
            titulo = "Principal" if modo == "iguais" and a in (2, 3) else SOM[a][2]
            if android:
                base = "Português" if idioma == "por" else "Inglês"
                canais_esperados = "5.1" if SOM[a][3] == 6 else "2.0"
                alvo = f"{base}  ·  AC-3 {canais_esperados} · {titulo}"
                exigir(rotulo == alvo, "rótulo inesperado no adaptador Android")
            else:
                exigir(titulo in rotulo and len(rotulo.encode()) <= 46, "nome ausente ou truncado")
        else:
            exigir(not idioma and not rotulo and not int(canais), "faixa extra")
        exigir(lingua == TEXTO[s][1] and int(tipo) == tipos[s], "classificação de legenda divergente")
        if android:
            classe = {1: "Forçada", 3: "SDH", 4: "Legenda completa"}.get(tipos[s])
            if classe:
                exigir(classe in nome_leg, "classe ausente no rótulo Android")
        elif modo in ("tudo", "nomes"):
            exigir(TEXTO[s][2] in nome_leg, "título de legenda ausente")


def executar(versao, caso, identificadores, android):
    nomes = [caso.primeiro, caso.fim]
    binario = "rotulo_android" if android else "politica"
    comando = ["nice", "-n", "19", str(versao / binario), *(str(PASTA / (n + ".mkv")) for n in nomes),
               caso.pref, str(caso.audio), str(caso.texto), "grupo-" + caso.grupo,
               str(caso.noite), str(caso.ep)]
    log = subprocess.check_output(comando, text=True, timeout=15)
    vetores, escolhas, memoria = [], [], []
    tamanho = 0
    for registro in log.splitlines():
        campos = registro.split("\t")
        if campos[0] == "FX":
            vetores.append(campos)
        elif campos[0] == "BYTES":
            memoria.append(int(campos[1]))
        elif campos[0] == "ESCOLHA":
            nome = nomes[len(escolhas)]
            conferir_metadados(nome, vetores, android)
            if not escolhas and caso.audio >= 0:
                tamanho = len(vetores[caso.audio][4].encode())
            vetores.clear()
            audio, texto, origem, ma, ml = map(int, campos[1:6])
            exigir(0 <= audio < len(identificadores[nome]["a"]) and -1 <= texto < 4, "índice de faixa inválido")
            exigir((ma, ml) == (caso.audio >= 0, caso.texto >= 0), "perfil não preservado")
            if escolhas and ma:
                exigir(origem == 1, "memória de áudio não usada")
            sinais = identificadores[nome]
            escolhas.append((audio, sinais["a"][audio], texto, sinais["s"][texto] if texto >= 0 else "off"))
    exigir(len(escolhas) == 2 and not vetores, "execução incompleta")
    inicial, final = escolhas
    exigir((inicial[1], inicial[3]) == (caso.alvo_audio, caso.alvo_texto),
           f"{versao}/{caso.nome} já divergiu ao abrir, {inicial}")
    sufixo = ""
    if android and caso.audio >= 0:
        exigir(len(memoria) == 2 and memoria[0] == memoria[1] and 0 < memoria[1] <= tamanho,
               f"{caso.nome} perdeu parte do rótulo na releitura, {memoria}")
        sufixo = f" [{memoria[1]}/{tamanho}]"
    else:
        exigir(not memoria, "registro de áudio inesperado")
    return inicial, final, sufixo


def rotulo(escolha):
    a, sinal, s, legenda = escolha
    return f"{sinal}@{a} {legenda}@{s}"


def comparar(versoes, exigir_destino, android):
    ids = verificar()
    revs = [(p / "revisao").read_text().strip()[:9] for p in versoes]
    linhas = [["caso", "classe", "abertura", *revs]]
    falhas = {rev: [] for rev in revs}
    for caso in CASOS:
        estados = [executar(v, caso, ids, android) for v in versoes]
        primeira = estados[0][0]
        exigir(all(inicial == primeira for inicial, _, _ in estados), "abertura divergente")
        linhas.append([caso.nome, caso.classe, rotulo(primeira), *(rotulo(fim) + obs for _, fim, obs in estados)])
        for rev, (_, fim, _) in zip(revs, estados):
            if caso.classe == "distinta" and (fim[1], fim[3]) != (caso.alvo_audio, caso.alvo_texto):
                falhas[rev].append(caso.nome)
    destino = "escolhas_android.csv" if android else "escolhas.csv"
    with (PASTA / destino).open("w", newline="") as saida:
        csv.writer(saida, lineterminator="\n").writerows(linhas)
    for rev, erros in falhas.items():
        print(rev, "divergências identificáveis", len(erros), *erros)
    if exigir_destino and falhas[revs[-1]]:
        raise SystemExit("A última revisão divergiu em casos distinguíveis.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("versoes", type=Path, nargs="+")
    parser.add_argument("--exigir", action="store_true", help="falha se há divergências identificáveis na última versão")
    parser.add_argument("--android", action="store_true", help="repete com os rótulos do adaptador C de Android")
    args = parser.parse_args()
    for versao in args.versoes:
        exigir(re.fullmatch(r"base|nova|r[0-9a-f]{9}", str(versao)), "diretório desconhecido")
    comparar(args.versoes, args.exigir, args.android)
