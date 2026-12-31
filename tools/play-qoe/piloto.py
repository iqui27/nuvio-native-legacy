#!/usr/bin/env python3
"""Conferência offline de um piloto com uma observação por instalação. Consulte PILOTO.md."""

import argparse
import json
import math
from pathlib import Path

CAMPOS = {"total", "diretos", "falhas", "pausas", "incompletos", "violacoes"}
METAS = {"diretos": 0.05, "falhas": 0.001, "pausas": 0.002}


def inteiro(n, minimo=0):
    if type(n) is not int or not minimo <= n <= 100_000_000:
        raise ValueError("Contagem inteira fora da faixa numérica")
    return n


def ler_contagens(pares):
    resultado = dict(pares)
    if len(resultado) != len(pares):
        raise ValueError("Campo repetido")
    return resultado


def validar(grupo):
    if not isinstance(grupo, dict) or set(grupo) != CAMPOS:
        raise ValueError("Informe somente as seis contagens do grupo")
    total = inteiro(grupo["total"], 1)
    usados = sum(inteiro(grupo[k]) for k in ("diretos", "falhas", "pausas", "incompletos"))
    if usados > total or inteiro(grupo["violacoes"]) > total - grupo["diretos"]:
        raise ValueError("Categorias incompatíveis com o total")


def superior(x, n, alfa):
    """Limite binomial superior unilateral. Resolve P(X <= x | p) = alfa."""
    inteiro(n, 1)
    if inteiro(x) > n or not 0 < alfa < 0.5:
        raise ValueError("Parâmetros binomiais inválidos")
    if x == n:
        return 1.0
    if x == 0:
        return -math.expm1(math.log(alfa) / n)
    if x == n - 1:
        return math.exp(math.log1p(-alfa) / n)

    a, b = x / n, 1.0
    log_alfa = math.log(alfa)
    # Perto dos extremos, subtrair logaritmos de fatoriais quase iguais perde precisão.
    if min(x, n - x) <= 128:
        log_combinacao = math.log(math.comb(n, x))
    else:
        log_combinacao = math.lgamma(n + 1) - math.lgamma(x + 1) - math.lgamma(n - x + 1)
    for _ in range(60):
        p = (a + b) / 2
        if p == a or p == b:
            break
        # p >= x/n. Os termos menores que x formam uma cauda decrescente.
        # Escalar pelo termo em x evita calcular n! ou potências muito pequenas.
        termo = soma = 1.0
        razao = (1 - p) / p
        for k in range(x, 0, -1):
            r = k * razao / (n - k + 1)
            termo *= r
            soma += termo
            if termo * r < 1e-15 * soma * (1 - r):
                break
        log_prob = log_combinacao + x * math.log(p) + (n - x) * math.log1p(-p) + math.log(soma)
        if log_prob > log_alfa:
            a = p
        else:
            b = p
    return b


def inferior(x, n, alfa):
    return 1 - superior(n - x, n, alfa)


def cauda(avaliacoes):
    return 0.05 / (2 * len(METAS) * inteiro(avaliacoes, 1))


def zero_eventos(avaliacoes):
    """Melhor caso sem eventos em nenhum grupo. A margem deve ser estrita."""
    alfa = cauda(avaliacoes)
    return {k: math.floor(math.log(alfa) / math.log1p(-METAS[k])) + 1
            for k in ("falhas", "pausas")}


def comparar(dados):
    chaves = {"unidade", "avaliacoes", "controle", "variante"}
    if not isinstance(dados, dict) or set(dados) != chaves or dados["unidade"] != "primeiro_play_por_instalacao":
        raise ValueError("Use contagens do primeiro Play elegível de instalações independentes")
    a, b = dados["controle"], dados["variante"]
    validar(a)
    validar(b)
    alfa = cauda(dados["avaliacoes"])
    n, m = a["total"], b["total"]
    faltas = a["incompletos"] + b["incompletos"]
    resultado = {}
    for chave, alvo in METAS.items():
        x, y = a[chave], b[chave]
        if chave == "diretos":
            x += a["incompletos"]
            limite = inferior(y, m, alfa) - superior(x, n, alfa)
            atende = limite >= alvo
        else:
            y += b["incompletos"]
            limite = superior(y, m, alfa) - inferior(x, n, alfa)
            atende = limite < alvo
        lado = "inferior_pp" if chave == "diretos" else "superior_pp"
        resultado[chave] = {
            "diferenca_conservadora_pp": round(100 * (y / m - x / n), 9),
            lado: round(100 * limite, 9), "meta_pp": 100 * alvo, "evidencia_para_meta": atende,
        }
    if b["violacoes"]:
        parecer = "investigar_violacao_na_variante"
    elif faltas or a["violacoes"]:
        parecer = "revisar_qualidade_dos_dados"
    elif all(r["evidencia_para_meta"] for r in resultado.values()):
        parecer = "metas_estatisticas_sustentadas"
    else:
        parecer = "metas_nao_demonstradas"
    return {"parecer": parecer, "incompletos": faltas, "cauda_por_limite": alfa,
            "avaliacoes": dados["avaliacoes"], "controle": a, "variante": b, "indicadores": resultado}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    grupo = parser.add_mutually_exclusive_group(required=True)
    grupo.add_argument("--contagens", type=Path, help="JSON agregado de uma célula do piloto")
    grupo.add_argument("--zero-eventos", type=int, metavar="AVALIACOES",
                       help="Mínimo na variante com zero eventos nas duas versões")
    args = parser.parse_args()
    try:
        if args.contagens is None:
            saida = zero_eventos(args.zero_eventos)
        else:
            dados = json.loads(args.contagens.read_text(encoding="utf-8"), object_pairs_hook=ler_contagens)
            saida = comparar(dados)
    except (ValueError, OSError) as e:
        parser.error(str(e))
    print(json.dumps(saida, ensure_ascii=False, indent=2, allow_nan=False))


if __name__ == "__main__":
    main()
