#!/usr/bin/env python3
"""Converte uma sessão [qtv1] completa em CSV. Leia o log após sair do app."""

import argparse
import csv
import re
import sys
from pathlib import Path

CAMPOS = [
    "quadro",
    "cena",
    "contexto",
    "flags",
    "largura",
    "altura",
    "primeira_tecla",
    "teclas",
    "intervalo_us",
    "ciclo_us",
    "swap_us",
    "espera_us",
    "entrega_ate_swap_us",
    "eventos_us",
    "uploads_us",
    "atualizacao_us",
    "preparacao_us",
    "glclear_us",
    "desenho_us",
    "auxiliar_us",
    "texturas",
    "bytes",
    "linhas_pendentes",
    "antes_dos_uploads_us",
    "antes_da_troca_us",
    "vigia_us",
    "depois_da_troca_mono_ns",
    "janela_do_relogio_us",
]
CORTE, SWAP, PULOU, ESPERA = 1, 2, 4, 8


def conferir(condicao, mensagem):
    if not condicao:
        raise ValueError(mensagem)


def validar(q, anterior):
    flags = q["flags"]
    troca = bool(flags & SWAP)
    conferir(0 <= flags < 16 and troca != bool(flags & PULOU), "Swap incoerente")
    conferir(
        q["teclas"] >= 0 and (q["primeira_tecla"] > 0) == bool(q["teclas"]),
        "Entrada incoerente",
    )
    conferir(
        q["swap_us"] >= 0 if troca else q["swap_us"] == -1, "Tempo de swap incoerente"
    )
    conferir(
        q["espera_us"] >= 0 and (flags & ESPERA or not q["espera_us"]),
        "Pausa incoerente",
    )
    conferir(all(q[k] >= 0 for k in CAMPOS[13:] if k in q), "Contador negativo")
    conferir(q["ciclo_us"] >= 0, "Ciclo negativo")
    conferir(q["glclear_us"] <= q["preparacao_us"] + 1, "Limpeza fora da preparação")
    # As fases não se sobrepõem. O glClear já integra a preparação.
    # Arredondar cada fase e o ciclo separadamente custa até 0,5 us por medida.
    despesas = sum(q[k] for k in CAMPOS[13:20] if k != "glclear_us")
    despesas += q["antes_dos_uploads_us"] + max(0, q["swap_us"]) + q["espera_us"]
    tolerancia = 5
    if "antes_da_troca_us" in q:
        tolerancia = 7
        janela = q["janela_do_relogio_us"]
        mono = q["depois_da_troca_mono_ns"]
        conferir(not janela or mono, "Janela de leitura sem relógio")
        conferir(not mono or troca, "Relógio sem troca")
        if mono and anterior and anterior["depois_da_troca_mono_ns"]:
            conferir(mono >= anterior["depois_da_troca_mono_ns"], "Relógio regressivo")
        despesas += q["antes_da_troca_us"] + q["vigia_us"] + janela
    conferir(
        max(q["swap_us"], q["espera_us"]) <= q["ciclo_us"]
        and despesas <= q["ciclo_us"] + tolerancia,
        "Fases fora do ciclo",
    )
    if q["entrega_ate_swap_us"] != -1:
        conferir(
            troca and not flags & CORTE and q["teclas"], "Entrega sem apresentação"
        )
        conferir(
            0 <= q["entrega_ate_swap_us"] <= q["ciclo_us"], "Entrega fora do ciclo"
        )
    pares = (
        anterior
        and anterior["flags"] & SWAP
        and troca
        and not flags & CORTE
        and all(q[k] == anterior[k] for k in ("contexto", "largura", "altura"))
    )
    conferir(
        q["intervalo_us"] >= 0 if pares else q["intervalo_us"] == -1,
        "Intervalo sem par",
    )


def ler_marcador(linhas):
    # O chamador extrai o log do PID desta partida. O total sozinho pode
    # coincidir em dois ensaios diferentes ou numa saída forçada pelo vigia.
    marcas = [
        linha.split("[qtv1-arquivo]", 1)[1].strip()
        for linha in linhas
        if "[qtv1-arquivo]" in linha
    ]
    conferir(len(marcas) == 1, "Esperava o marcador de uma única partida no PID")
    m = re.fullmatch(r"fim ([1-9][0-9]*) ([0-9]+)", marcas[0])
    conferir(m is not None, "Marcador inválido")
    return tuple(map(int, m.groups()))


def ler(linhas, marcador=None):
    inicio = fim = None
    sessao = proxima = None
    quadros = []
    terminou = False
    for numero, linha in enumerate(linhas, 1):
        if "[qtv1] " not in linha:
            continue
        s = linha.split("[qtv1] ", 1)[1].strip()
        conferir(not terminou, "Mais de uma sessão no log")
        if s.startswith("arquivo "):
            conferir(inicio is None and sessao is None, "Arquivo duplicado")
            sessao = int(s.split(" ", 1)[1])
            conferir(
                sessao > 0 and marcador is not None,
                "O cache Android requer --marcador com o log do PID da partida",
            )
            continue
        if s.startswith("inicio "):
            conferir(inicio is None, "Cabeçalho duplicado")
            inicio, fim, hz, capacidade, *extensao = map(int, s.split()[1:])
            # Os primeiros ensaios de bancada não marcavam a saída monotônica.
            conferir(extensao in ([], [len(CAMPOS)]), "Formato de quadro desconhecido")
            ncampos = len(CAMPOS) if extensao else 24
            conferir(
                hz > 0
                and fim >= 0
                and capacidade >= 2
                and inicio == max(1, fim - capacidade + 1),
                "Cabeçalho inválido",
            )
            conferir(
                marcador is None or marcador == (sessao, fim),
                "O arquivo não pertence à partida observada",
            )
            continue
        conferir(inicio is not None, "Faltou o início da sessão")
        if s == "fim":
            terminou = True
            continue
        partes = s.split(",")
        conferir(
            len(partes) == ncampos
            and all(re.fullmatch(r"-?[0-9]+", p) for p in partes),
            f"Linha {numero} inválida",
        )
        q = dict(zip(CAMPOS, map(int, partes)))
        conferir(
            q["quadro"] == inicio + len(quadros) <= fim,
            "Lacuna ou duplicação na sequência",
        )
        validar(q, quadros[-1] if quadros else None)
        if q["teclas"]:
            conferir(
                proxima is None or q["primeira_tecla"] == proxima,
                "Entradas fora de sequência",
            )
            proxima = q["primeira_tecla"] + q["teclas"]
        quadros.append(q)
    conferir(
        terminou and len(quadros) == fim - inicio + 1, "Sessão ausente ou incompleta"
    )
    cortes = sum(bool(q["flags"] & CORTE) for q in quadros)
    pulos = sum(bool(q["flags"] & PULOU) for q in quadros)
    pares = sum(q["intervalo_us"] >= 0 for q in quadros)
    print(
        f"Contador {hz} Hz, {len(quadros)} de {fim} quadros, {inicio - 1} sobrescritos, "
        f"{cortes} cortes, {pulos} pulos, {pares} intervalos",
        file=sys.stderr,
    )
    return quadros


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log", type=Path)
    p.add_argument(
        "--marcador",
        type=Path,
        help="Logcat do PID da partida, obrigatório ao ler o cache do Android.",
    )
    p.add_argument(
        "--csv", type=Path, help="Saída nova. Sem a opção, escreve na saída padrão."
    )
    a = p.parse_args()
    try:
        marca = None
        if a.marcador:
            with a.marcador.open(encoding="utf-8", errors="replace") as log:
                marca = ler_marcador(log)
        with a.log.open(encoding="utf-8", errors="replace") as arq:
            quadros = ler(arq, marca)
        saida = a.csv.open("x", encoding="utf-8", newline="") if a.csv else sys.stdout
        try:
            campos = list(quadros[0]) if quadros else CAMPOS
            tabela = csv.DictWriter(saida, fieldnames=campos, lineterminator="\n")
            tabela.writeheader()
            tabela.writerows(quadros)
        finally:
            if a.csv:
                saida.close()
    except (OSError, ValueError) as erro:
        p.error(str(erro))


if __name__ == "__main__":
    main()
