#!/usr/bin/env python3
"""Testes locais de integridade sem iniciar a origem HTTP ou carregar o FFmpeg."""

from collections import Counter
from copy import deepcopy
from itertools import product
import json
from pathlib import Path
import unittest
from unittest.mock import patch

import conferir as c
from conferir_av import verificar_av
from medir import intervalo

RAIZ = Path(__file__).resolve().parent


class Regressao(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.midia = json.loads((RAIZ / "midia.json").read_text())
        cls.basicas = c.validar(RAIZ, cls.midia, False)
        cls.iniciais = c.validar(RAIZ, cls.midia, True)
        cls.av = [json.loads(l) for l in (RAIZ / "av.jsonl").read_text().splitlines()]

    def test_ordem_e_posicao(self):
        for ms, t, nome in product((40, 300), c.TEMPOS, c.ARQUIVOS):
            ordens = Counter(r["ordem"] for r in self.basicas if r["atraso_ms"] == str(ms)
                             and r["posicao_s"] == t and r["formato"] == nome)
            self.assertEqual(ordens, Counter({str(i): 2 for i in range(1, 6)}))

    def test_confere_formato_antes_da_velocidade(self):
        d = deepcopy(self.midia)
        d["formatos"]["6"][".mpd"]["audio"]["pacotes"] -= 1
        with self.assertRaisesRegex(ValueError, "Divergência"):
            c.verificar_filme(d)
        d = deepcopy(self.midia)
        d["quadros"]["0"] = d["quadros"]["12.5"]
        with self.assertRaisesRegex(ValueError, "duplicados"):
            c.verificar_filme(d)

    def test_nao_aceita_a_miniatura_ou_outro_instante(self):
        for campo, novo in (("bytes_quadro", "4096"), ("status", "-9"), ("limite", "1"),
                            ("sha256", self.midia["quadros"]["10.5"])):
            with self.subTest(campo=campo):
                linhas = [dict(r) for r in self.basicas]
                linhas[0][campo] = novo
                with patch.object(c, "ler", side_effect=[linhas, c.ler(RAIZ / "pedidos.csv")]):
                    with self.assertRaisesRegex(ValueError, "Identidade"):
                        c.validar(RAIZ, self.midia, False)

    def test_custo_antes_do_comando(self):
        r = next(r for r in self.iniciais if r["modo"] == "preparo" and r["formato"] == "hls2")
        pedidos = [g for g in c.ler(RAIZ / "http.csv") if g["id"] == r["id"]]
        with self.assertRaisesRegex(ValueError, "Custo"):
            c.verificar_gets(dict(r, origem_bytes=r["antes_bytes"]), pedidos, True, self.midia)
        with self.assertRaisesRegex(ValueError, "Relógio"):
            c.verificar_gets(dict(r, antes_us="0"), pedidos, True, self.midia)
        next(g for g in pedidos if "chunk-" in g["recurso"])["memoria"] = "1"
        with self.assertRaisesRegex(ValueError, "memória"):
            c.verificar_gets(r, pedidos, True, self.midia)

    def test_todas_as_falhas_contam(self):
        dados = [dict(r) for r in self.basicas if r["atraso_ms"] == "300" and r["posicao_s"] == "0"]
        for r in dados:
            if r["formato"] == "hls6":
                r["mesmo_quadro"] = "0"
        par = c.pares(dados, "formato", "hls6", "hls2", 10)
        self.assertEqual((par["tentativas"], par["pares"], par["base_2s"], par["diferenca_ms"]),
                         (10, 0, 0, ""))

    def test_fragmentos_do_destino(self):
        pedidos = c.defaultdict(list)
        for g in c.ler(RAIZ / "pedidos.csv"):
            if "chunk-stream0-" in g["recurso"]:
                pedidos[g["id"]].append(int(g["recurso"].split("-")[-1].split(".")[0]))
        for r in self.basicas:
            via = r["formato"]
            if via == "mp4":
                continue
            esperado = int(float(r["posicao_s"]) // int(via[-1])) + 1
            caminho = pedidos[r["id"]]
            self.assertEqual(caminho[-2:] if via.startswith("hls") else caminho[-1:],
                             [esperado, esperado + 1] if via.startswith("hls") else [esperado])

    def test_pacotes_de_audio_do_fim(self):
        fim = c.ler(RAIZ / "fim.csv")
        self.assertEqual(c.verificar_fim(fim, self.midia),
                         [(36, "dash2", "conjunta"), (36, "dash6", "conjunta")])
        next(r for r in fim if r["ausentes_final"] == "1")["ausentes_final"] = "0"
        with self.assertRaisesRegex(ValueError, "Sequência"):
            c.verificar_fim(fim, self.midia)

    def test_video_igual_nao_prova_continuidade_do_som(self):
        tabela = verificar_av(self.av, self.midia)
        self.assertEqual(len(tabela), 24)
        for r in tabela:
            with self.subTest(via=r["via"], posicao=r["posicao"], variante=r["variante"]):
                self.assertEqual((r["primeiro_video_igual"], r["blocos_video"]), (1, 720))
                self.assertEqual(r["amostras"] + r["sem_amostra"], 1440000)
                self.assertEqual(r["sobreposicao"], 0)
                if r["variante"] == "sem_lista":
                    self.assertEqual((r["lacunas"], r["primeiro_pcm_igual"], r["intervalos_video"]), (0, 0, 1))
                    continue
                self.assertEqual((r["video_igual"], r["intervalos_video"]), (1, 0))
                extra = int(r["posicao"] in ("10.5", "12.5"))
                via = r["via"]
                faltas = {"dash2": 14 + extra, "dash6": 4 + extra}.get(via, 0)
                self.assertEqual((r["lacunas"], r["sem_amostra"]), (faltas, 1024 * faltas))

    def test_recusa_comparacao_av_incompleta(self):
        for registros in (self.av[:-1], [self.av[1], *self.av[1:]], self.av[::-1]):
            with self.assertRaisesRegex(ValueError, "Série A/V"):
                verificar_av(registros, self.midia)
        dados = deepcopy(self.av)
        dados[0]["video"]["primeiro"] = dados[2]["video"]["primeiro"]
        with self.assertRaisesRegex(ValueError, "Referência de vídeo"):
            verificar_av(dados, self.midia)
        dados = deepcopy(self.av)
        dados[-1]["entrada"]["audio"]["sha256"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "Identidade dos pacotes"):
            verificar_av(dados, self.midia)

    def test_recusa_cobertura_falsa(self):
        for erro in ("tempo", "tamanho", "amostras", "duplicado"):
            with self.subTest(erro=erro):
                dados = deepcopy(self.av)
                a = next(r["audio"] for r in dados if r["via"] == "dash2")
                if erro == "tempo":
                    a["lacunas"][0][1] -= 1
                elif erro == "tamanho":
                    a["lacunas"][0][2] += 1
                elif erro == "amostras":
                    a["unidades"] = 1440000
                else:
                    a["lacunas"].append(a["lacunas"][0])
                with self.assertRaisesRegex(ValueError, "Intervalo|Cobertura|Índice"):
                    verificar_av(dados, self.midia)

    def test_intervalos(self):
        self.assertEqual(intervalo(None, 80), (0, 80))
        self.assertEqual(intervalo("bytes=0-0", 80), (0, 1))
        self.assertEqual(intervalo("bytes=79-", 80), (79, 80))
        self.assertEqual(intervalo("bytes=10-95", 80), (10, 80))
        for campo in ("bytes=80-", "bytes=67-52", "bytes=0-3,17-40", "bytes=-"):
            self.assertIsNone(intervalo(campo, 80))


if __name__ == "__main__":
    unittest.main()
