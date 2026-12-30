#!/usr/bin/env python3
"""Recompõe as comparações a partir dos GETs, dos quadros e da ordem planejada. Não usa rede."""

import argparse
from collections import defaultdict, Counter
import csv
from itertools import product
import json
from pathlib import Path
import re
from statistics import median

from inicializacao import mapa, plano_inicial
from medir import ARQUIVOS, plano
from preparar import DURACAO, TAMANHO, TEMPOS


def conferir(condicao, detalhe):
    if not condicao:
        raise ValueError(detalhe)


def ler(arq):
    with arq.open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def verificar_filme(d):
    ref = d["mp4"]
    v, a = ref["video"], ref["audio"]
    conferir(set(d["quadros"]) == set(TEMPOS) and len(set(d["quadros"].values())) == len(TEMPOS),
             "Quadros ausentes ou duplicados")
    for h in [*d["quadros"].values(), v["sha256"], a["sha256"]]:
        conferir(re.fullmatch(r"[0-9a-f]{64}", h), "Hash inválido")
    conferir(v["formato"] == dict(codec_name="h264", codec_type="video", width=3840, height=2160)
             and v["pacotes"] == 24 * DURACAO and v["inicio_us"] == 0
             and v["saltos_us"] == list(range(0, DURACAO * 1_000_000, 2_000_000)), "Vídeo ou grade de acesso")
    conferir(a["formato"] == dict(codec_name="aac", codec_type="audio", channels=2, sample_rate="48000")
             and a["pacotes"] == DURACAO * 48000 // 1024 + 1 and a["inicio_us"] == -21333, "AAC")
    for seg in (2, 6):
        pacote = d["formatos"][str(seg)]
        conferir(pacote[".m3u8"] == pacote[".mpd"] == ref, f"Divergência de áudio ou vídeo em {seg} s")
        conferir(pacote["video"]["duracoes"] == [seg] * (DURACAO // seg), "Duração dos segmentos")
        for tipo in ("video", "audio"):
            trilha = pacote[tipo]
            conferir(len(trilha["duracoes"]) == trilha["partes"] and trilha["bytes_primeira"] > 0 and
                     abs(sum(trilha["duracoes"]) - DURACAO) < 0.025, "Grade incompleta")


def verificar_fim(dados, midia):
    por_id = {(int(r["duracao_s"]), r["via"], r["leitura"]): r for r in dados}
    conferir(len(dados) == len(por_id) == 30 and
             set(por_id) == set(product((24, 36, 48), ARQUIVOS, ("conjunta", "audio"))),
             "Identificação da série de áudio")
    divergencias = []
    for (dur, nome, leitura), r in por_id.items():
        ref = por_id[dur, "mp4", "audio"]
        esperados = (dur * 48000 + 1023) // 1024 + 1
        n, b = int(r["pacotes"]), int(r["bytes"])
        perdidos = esperados - n
        conferir(int(ref["pacotes"]) == esperados and int(r["inicio_us"]) == -21333 and
                 n == int(r["prefixo_igual"]) and perdidos == int(r["ausentes_final"]) and
                 abs(int(r["ultimo_us"]) - (n - 2)*1024000/48) <= 1 and
                 re.fullmatch(r"[a-f0-9]{64}", r["sha256"]), "Sequência ou tempo do AAC")
        if perdidos:
            conferir(perdidos == 1 and ref["sha256"] != r["sha256"] and
                     int(ref["bytes"]) - b == int(ref["ultimo_bytes"]), "Pacote divergente no fim")
            divergencias.append((dur, nome, leitura))
        else:
            conferir(all(r[k] == ref[k] for k in ("sha256", "ultimo_bytes", "bytes")), "AAC distinto")
        if dur == DURACAO:
            a = midia["mp4"]["audio"]
            conferir(n == a["pacotes"] and b == a["bytes"] and a["sha256"] == r["sha256"],
                     "O filme de 48 s não coincide com a série de desempenho")
    return sorted(divergencias)


def verificar_gets(r, pedidos, inicial, midia):
    id_, nome = r["id"], r["formato"]
    conferir(len(pedidos) == int(r["gets"]) and pedidos and
             pedidos[0]["recurso"] == "/" + ARQUIVOS[nome], f"GET inicial {id_}")
    em_memoria = {}
    totais = rede = nrede = 0
    permitido = set()
    esperados = set()
    if nome != "mp4":
        raiz, listas, init = mapa(nome)
        permitido = {raiz} | listas | init
        if r.get("modo") == "preparo":
            esperados = permitido
    for g in pedidos:
        a, b, n = (int(g[c]) for c in ("inicio", "fim_exclusivo", "escritos"))
        conferir(g["status"] in {"200", "206"} and int(g["inicio_us"]) >= 0 and
                 0 <= a < b and 0 <= n <= b-a, f"Resposta parcial {id_}")
        k = g["recurso"]
        if nome == "mp4":
            conferir(k == "/filme.mp4", f"Controle MP4 incorreto {id_}")
        elif k not in permitido:
            m = re.fullmatch(r"/" + nome[-1] + r"/chunk-stream([01])-(\d{5})\.m4s", k)
            conferir(m and 1 <= int(m[2]) <= midia["formatos"][nome[-1]][("video", "audio")[int(m[1])]]["partes"],
                     f"Segmento incorreto {id_}")
        conferir(g.get("memoria", "0") == str(int(k in esperados)), f"Uso indevido de memória {id_}")
        if k in esperados:
            conferir(0 == a and 0 < b <= 16384 and n == b == em_memoria.setdefault(k, b),
                     f"Metadado incompleto {id_}")
        else:
            nrede += 1
            rede += n
        totais += n
    conferir(totais == int(r["bytes_servidor"]), f"Bytes do servidor {id_}")
    if inicial:
        conferir(set(em_memoria) == esperados and len(esperados) == int(r["antes_gets"]) and
                 sum(em_memoria.values()) == int(r["antes_bytes"]) and
                 rede + sum(em_memoria.values()) == int(r["origem_bytes"]) and
                 nrede + len(esperados) == int(r["origem_gets"]), f"Custo do preparo {id_}")
        conferir(int(r["antes_us"]) >= (900000 if nome.startswith("hls") else 600000)
                 if esperados else int(r["antes_us"]) == 0, f"Relógio do preparo {id_}")


def validar(pasta, midia, inicial):
    arquivo, get = ("inicializacao.csv", "http.csv") if inicial else ("aberturas.csv", "pedidos.csv")
    dados, todos = ler(pasta / arquivo), defaultdict(list)
    for g in ler(pasta / get):
        todos[g["id"]].append(g)
    seq = list(plano_inicial(False) if inicial else plano(False))
    conferir(len(dados) == len(seq) == (132 if inicial else 300), f"Tamanho {arquivo}")
    conferir(set(todos) == {str(i+1) for i in range(len(dados))}, f"Identificadores {get}")
    for n, (r, condicao) in enumerate(zip(dados, seq), 1):
        rep, pos, t, nome = int(r["rodada"]), int(r["ordem"]), r["posicao_s"], r["formato"]
        atual = (nome, t, rep, pos, r["modo"]) if inicial else (int(r["atraso_ms"]), t, rep-1, pos-1, nome)
        conferir(str(n) == r["id"] and atual == condicao, f"Ordem da medição {n}")
        mesmo = (r["status"] == "0" and r["limite"] == "0" and int(r["bytes_quadro"]) == TAMANHO
                 and r["sha256"] == midia["quadros"][t])
        conferir(r["mesmo_quadro"] == str(int(mesmo)), f"Identidade do quadro {n}")
        if mesmo:
            conferir(0 < int(r["primeiros_4k_us"]) <= int(r["quadro_us"]), f"Relógio {n}")
        verificar_gets(r, todos[r["id"]], inicial, midia)
    return dados


def pares(lote, campo, base, alt, n):
    a = {r["rodada"]: r for r in lote if r[campo] == base}
    b = {r["rodada"]: r for r in lote if r[campo] == alt}
    conferir(len(a) == n and set(a) == set(b), f"Faltam pares {base} / {alt}")
    todos = [(a[k], b[k]) for k in a]
    ordem = lambda x, y: int(x["ordem"]) < int(y["ordem"])
    conferir(sum(ordem(x, y) for x, y in todos) == n//2, "Ordem desequilibrada")
    bons = [(x, y) for x, y in todos if x["mesmo_quadro"] == y["mesmo_quadro"] == "1"]
    tempo = lambda r: int(r["quadro_us"])
    delta = lambda x, y: tempo(y) - tempo(x)

    def ms(valores):
        numeros = list(valores)
        return f"{median(numeros)/1000:.3f}" if numeros else ""

    def mediana(registros, chave):
        v = [int(r[chave]) for r in registros]
        return median(v) if v else ""

    resultado = dict(base=base, alternativa=alt, tentativas=n, pares=len(bons),
                     antes=sum(delta(x, y) < 0 for x, y in bons),
                     base_ms=ms(tempo(x) for x, _ in bons), alternativa_ms=ms(tempo(y) for _, y in bons),
                     diferenca_ms=ms(delta(x, y) for x, y in bons),
                     base_primeiro_ms=ms(delta(x, y) for x, y in bons if ordem(x, y)),
                     alternativa_primeiro_ms=ms(delta(x, y) for x, y in bons if not ordem(x, y)))
    if campo == "modo":
        resultado.update(preparo_ms=ms(int(y["antes_us"]) for _, y in bons),
                         soma_ms=ms(tempo(y) + int(y["antes_us"]) for _, y in bons),
                         diferenca_total_ms=ms(delta(x, y) + int(y["antes_us"]) for x, y in bons),
                         preparo_bytes=mediana(b.values(), "antes_bytes"))
    for lado, registros in [("base", a.values()), ("alternativa", b.values())]:
        resultado[lado+"_validas"] = sum(r["mesmo_quadro"] == "1" for r in registros)
        resultado[lado+"_2s"] = sum(r["mesmo_quadro"] == "1" and tempo(r) <= 2_000_000 for r in registros)
        resultado[lado+"_gets"] = mediana(registros, "origem_gets" if campo == "modo" else "gets")
        resultado[lado+"_bytes"] = mediana(registros, "origem_bytes" if campo == "modo" else "bytes_servidor")
    return resultado


def comparar(dados, extra):
    for ms, t, tipo in product((40, 300), TEMPOS, ("hls", "dash")):
        lote = [r for r in dados if r["atraso_ms"] == str(ms) and r["posicao_s"] == t]
        mp4 = [int(r["quadro_us"]) for r in lote if r["formato"] == "mp4" and r["mesmo_quadro"] == "1"]
        yield dict(atraso_ms=ms, ponto=t, via=tipo, mp4_ms=f"{median(mp4)/1000:.3f}" if mp4 else "",
                   mp4_validas=len(mp4), **pares(lote, "formato", tipo+"6", tipo+"2", 10))
    for nome, t in product(ARQUIVOS, ("0", "10.5")):
        lote = [r for r in extra if r["formato"] == nome and r["posicao_s"] == t]
        if t == "0":
            yield dict(atraso_ms=300, ponto=t, via=nome, **pares(lote, "modo", "busca_zero", "direto", 6))
        if nome != "mp4":
            yield dict(atraso_ms=300, ponto=t, via=nome, **pares(lote, "modo", "direto", "preparo", 6))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("pasta", nargs="?", type=Path, default=Path(__file__).parent)
    p.add_argument("--gerar", action="store_true", help="Gravar em uma pasta de ensaio sem resumo prévio")
    args = p.parse_args()
    midia = json.loads((args.pasta / "midia.json").read_text())
    verificar_filme(midia)
    print("Divergências no final do AAC", verificar_fim(ler(args.pasta / "fim.csv"), midia))
    base = validar(args.pasta, midia, False)
    extra = validar(args.pasta, midia, True)
    resumo = list(comparar(base, extra))
    saida = args.pasta / "resumo.csv"
    if args.gerar:
        campos = list(dict.fromkeys(k for linha in resumo for k in linha))
        with saida.open("x", newline="") as f:
            w = csv.DictWriter(f, campos, lineterminator="\n")
            w.writeheader()
            w.writerows(resumo)
    salvo = ler(saida)
    conferir(len(salvo) == len(resumo) == 25, "Tamanho inesperado de resumo")
    for l, r in zip(salvo, resumo):
        conferir({k: v for k, v in l.items() if v != ""} == {k: str(v) for k, v in r.items() if v != ""},
                 f"Resumo divergente em {r['via']} {r['ponto']}")
    print("Quadros exatos", Counter(r["mesmo_quadro"] for r in base + extra))
    print("Comparações conferidas", len(resumo))


if __name__ == "__main__":
    main()
