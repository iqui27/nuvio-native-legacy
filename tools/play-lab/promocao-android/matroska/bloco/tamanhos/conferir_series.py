"""Checagem independente dos perfis, hashes, resumos e trios pareados desta coleta."""
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

from analise import ALVOS, M, comparar, conferir, decompor, escrever, resumir
import perfis
import janelas


def ler(p):
    with p.open(encoding="ascii", newline="") as f:
        return list(csv.DictReader(f))


def conferir_tabela(p, linhas):
    assert ler(p) == [{k: str(v) for k, v in l.items()} for l in linhas], p.name


def conferir_reservas(grupos):
    for g in grupos:
        r = g[0]
        assert r["escritos_fim"] >= r["bytes_eventos"]
        possiveis = {0}
        for inicio, _, fim, _, _, escritos, _ in decompor(r["faixas"]):
            faltam = fim - inicio + 1 - escritos
            if faltam > 0:
                # Um socket interrompido pode ter reservado o próximo pacote
                # antes de falhar a escrita. Não pode reservar o subsequente.
                assert escritos % 16_384 == 0
                possiveis |= {x + min(faltam, 16_384) for x in possiveis}
        assert r["reservados"] - r["escritos_fim"] in possiveis


def validar_midia(midia, perfil, grupos, referencias):
    campos = ("videos", "audios", "video_us", "audio_us", "pts_video_us", "bytes", "sha256",
              "sequencia", "total", "cues", "cursor")
    vistos = defaultdict(set)
    for linhas in (referencias, [r for g in grupos for r in g]):
        for r in linhas:
            alvo = int(r["alvo_us"])
            for k in ("total", "cues"):
                assert int(r[k]) == int(perfil[k])
            vistos[alvo].add(tuple(str(r[k]) for k in campos))
    assert sorted(vistos) == list(ALVOS)
    assert all(len(valores) == 1 for valores in vistos.values())
    print(midia, "mesmas trilhas, PTS, bytes e hashes", len(vistos), "marcos")


def conferir_pares(comparacoes):
    trios = defaultdict(list)
    for p in comparacoes:
        if p["alvo_us"] != ALVOS[-1]:
            continue
        chave = tuple(p[k] for k in ("midia", "taxa_mib", "atraso_ms", "perfil", "mib"))
        trios[chave].append(p)
    for chave, g in sorted(trios.items()):
        assert len(g) == len({p["ordem"] for p in g}) == 6
        print(*chave, "vitórias no início ideal", sum(p["ganho_ideal_ns"] > 0 for p in g),
              "ganhos medianos em ms (ideal, cobertura de 16 s)",
              round(median(p["ganho_ideal_ns"] for p in g)/1e6),
              round(median(p["ganho_ns"] for p in g)/1e6),
              "custo mediano ao encerrar (GETs, MiB)", median(p["delta_gets_fim"] for p in g),
              round(median(p["delta_escritos_fim"] for p in g)/M, 2))


def intervalos(g):
    """Tempos com 0 a 4 corpos de resposta em curso, da volta de Cues ao marco final."""
    r = g[-1]
    inicio, fim = r["inicio_retorno_ns"], r["instante_ns"]
    pedidos = decompor(g[0]["faixas"])[2:]
    assert pedidos[0][0] == r["cursor"] and pedidos[0][6] == inicio
    eventos = defaultdict(int)
    eventos[fim] = 0
    for _, _, _, _, ultimo, bytes_, primeiro in pedidos:
        if bytes_ > 0 and primeiro < fim:
            assert inicio <= primeiro <= ultimo
            eventos[primeiro] += 1
            eventos[min(fim, ultimo)] -= 1
    duracoes = [0]*5
    antes, corpos = inicio, 0
    for instante, variacao in sorted(eventos.items()):
        duracoes[corpos] += instante - antes
        corpos += variacao
        assert 0 <= corpos <= 4
        antes = instante
    assert corpos == 0 and sum(duracoes) == fim - inicio
    campos = ("midia", "taxa_mib", "atraso_ms", "perfil", "mib", "rodada", "ordem", "escritos_retorno")
    saida = {k: r[k] for k in campos}
    saida["duracao_ns"] = fim - inicio
    alvo = g[ALVOS.index(1_500_000)]
    # A resposta do leitor vem antes do primeiro read. O intervalo aqui
    # é otimista e o relógio de milissegundos tem diferença inferior a 1 ms.
    saida["leitura_ate_1500_ns"] = alvo["instante_ns"] - alvo["primeira_ns"]
    assert saida["leitura_ate_1500_ns"] > 0
    saida["abaixo_1001_ms"] = int(saida["leitura_ate_1500_ns"] < 1_001_000_000)
    saida["deficit_1500_ns"] = max(0, r["inicio_ideal_ns"] - alvo["instante_ns"])
    saida.update({f"corpos_{n}_ns": valor for n, valor in enumerate(duracoes)})
    return saida


def verificar(pasta, prioridade, novo=None):
    perfis.verificar(pasta / "calibracao52.csv")
    perfis.verificar(pasta / "perfis.csv")
    janelas.conferir(pasta / "janelas.csv")
    controles = conferir(pasta / "controles.csv")
    conferir_reservas(controles)
    anteriores = ler(prioridade / "prioridade.csv") + ler(prioridade / "unica.csv")
    assert {int(r["alvo_us"]) for r in anteriores} == set(ALVOS[:6])
    assert {r["lado"] for r in anteriores} == {"N", "P", "U"}
    atividade = []
    for perfil in ler(pasta / "perfis.csv"):
        midia = perfil["midia"]
        grupos = conferir(pasta / f"{midia}.csv")
        conferir_reservas(grupos)
        referencia = anteriores + [r for g in controles for r in g] if midia == "regular" else []
        validar_midia(midia, perfil, grupos, referencia)
        pares = list(comparar(grupos))
        conferir_tabela(pasta / f"resumo_{midia}.csv", resumir(grupos))
        conferir_tabela(pasta / f"comparacoes_{midia}.csv", pares)
        conferir_pares(pares)
        atividade.extend(intervalos(g) for g in grupos)
    if novo:
        escrever(novo, atividade)
    else:
        conferir_tabela(pasta / "intervalos.csv", atividade)


if __name__ == "__main__":
    if len(sys.argv) not in (3, 4):
        raise SystemExit("Uso: conferir_series.py DIRETORIO_TAMANHOS DIRETORIO_PRIORIDADE [CSV_NOVO_INTERVALOS]")
    verificar(Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3] if len(sys.argv) == 4 else None)
