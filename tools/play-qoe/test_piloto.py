#!/usr/bin/env python3
"""Conferência independente das caudas, do denominador e dos limites do piloto."""

import json
import math
import unittest
from decimal import Decimal, localcontext
from pathlib import Path

import piloto as p


def grupo(n, diretos, falhas=0, pausas=0, incompletos=0, violacoes=0):
    return dict(total=n, diretos=diretos, falhas=falhas, pausas=pausas,
                incompletos=incompletos, violacoes=violacoes)


def experimento(a, b, k=1):
    return dict(unidade="primeiro_play_por_instalacao", avaliacoes=k, controle=a, variante=b)


class Piloto(unittest.TestCase):
    def test_referencia_nist(self):
        self.assertAlmostEqual(p.inferior(4, 20, .05), .0713538843, places=9)
        self.assertAlmostEqual(p.superior(4, 20, .05), .4010281173, places=9)

    def test_soma_binomial_direta(self):
        # Oráculo pequeno e independente da recorrência em log da implementação.
        def pmf(n, x, q):
            return math.comb(n, x) * (q ** x) * ((1 - q) ** (n - x))
        for n in (*range(1, 25), 99):
            for alfa in (.05, p.cauda(1), p.cauda(12)):
                for x in range(n + 1):
                    u = p.superior(x, n, alfa)
                    l = p.inferior(x, n, alfa)
                    self.assertLessEqual(l, x / n)
                    self.assertGreaterEqual(u, x / n)
                    if x < n:
                        self.assertAlmostEqual(sum(pmf(n, j, u) for j in range(x + 1)), alfa, places=11)
                    if x:
                        self.assertAlmostEqual(sum(pmf(n, j, l) for j in range(x, n + 1)), alfa, places=11)

    def test_cobertura_unilateral(self):
        for n in (5, 30, 100):
            a = p.cauda(1)
            limites = [p.superior(x, n, a) for x in range(n + 1)]
            for i in range(101):
                q = i / 100
                erro = sum(math.comb(n, x) * q**x * (1-q)**(n-x)
                           for x, limite in enumerate(limites) if limite < q)
                self.assertLessEqual(erro, a + 1e-12)

    def test_raros_em_amostra_grande(self):
        n = 100_000_000
        with localcontext() as contexto:
            contexto.prec = 50
            for k in (1, 4, 12):
                alfa = p.cauda(k)
                for x in (1, 2, 100):
                    u = Decimal(str(p.superior(x, n, alfa)))
                    q = 1 - u
                    prob = q ** n + sum(math.comb(n, j) * u**j * q**(n-j) for j in range(1, x + 1))
                    self.assertAlmostEqual(float(prob) / alfa, 1, places=8)
        with self.assertRaises(ValueError):
            p.superior(0, n + 1, .05)

    def test_zero_eventos(self):
        for k in (1, 2, 4, 12):
            for risco, m in p.zero_eventos(k).items():
                self.assertLess(p.superior(0, m, p.cauda(k)), p.METAS[risco])
                self.assertGreaterEqual(p.superior(0, m - 1, p.cauda(k)), p.METAS[risco])
        self.assertEqual(p.zero_eventos(1), {"falhas": 4786, "pausas": 2392})
        self.assertEqual(p.zero_eventos(4), {"falhas": 6171, "pausas": 3084})

    def test_muitos_sucessos_na_mesma_instalacao_nao_sao_amostra(self):
        d = experimento(grupo(30, 0), grupo(30, 30))
        self.assertEqual(p.comparar(d)["parecer"], "metas_nao_demonstradas")
        d["unidade"] = "cliques"
        with self.assertRaises(ValueError):
            p.comparar(d)

    def test_ausencia_de_sinal_conta_contra_a_conclusao(self):
        d = experimento(grupo(10, 5, 1, 1, 2), grupo(20, 16, 0, 1, 2))
        r = p.comparar(d)
        self.assertEqual(r["parecer"], "revisar_qualidade_dos_dados")
        self.assertEqual(r["incompletos"], 4)
        for campo, pontos in (("diretos", 10), ("falhas", 0), ("pausas", 5)):
            self.assertAlmostEqual(r["indicadores"][campo]["diferenca_conservadora_pp"], pontos)

    def test_comparacao_didatica(self):
        d = experimento(grupo(20000, 12000), grupo(20000, 13800), 4)
        exemplo = Path(__file__).with_name("piloto-sintetico.json").read_text(encoding="utf-8")
        self.assertEqual(json.loads(exemplo, object_pairs_hook=p.ler_contagens), d)
        r = p.comparar(d)
        self.assertEqual(r["parecer"], "metas_estatisticas_sustentadas")
        self.assertAlmostEqual(r["indicadores"]["diretos"]["inferior_pp"], 7.063, places=3)
        d["variante"]["violacoes"] = 1
        self.assertEqual(p.comparar(d)["parecer"], "investigar_violacao_na_variante")
        d["variante"] = grupo(20000, 13800, 0, 80)
        r = p.comparar(d)
        self.assertFalse(r["indicadores"]["pausas"]["evidencia_para_meta"])
        self.assertEqual(r["parecer"], "metas_nao_demonstradas")

    def test_recusa_totais_invalidos_e_campos_extras(self):
        for a in (grupo(0, 0), grupo(3, -1), grupo(5, 4, 2), grupo(9, 9, violacoes=1),
                  grupo(1, True), grupo(10.5, 4), {}, None, dict(grupo(5, 0), url="")):
            with self.assertRaises(ValueError):
                p.comparar(experimento(a, grupo(5, 2)))
        for k in (0, -1, 1.5):
            with self.assertRaises(ValueError):
                p.zero_eventos(k)
        with self.assertRaisesRegex(ValueError, "repetido"):
            json.loads('{"total": 10, "total": 20}', object_pairs_hook=p.ler_contagens)


if __name__ == "__main__":
    unittest.main()
