"""Contratos sintéticos do laboratório. Não abrem sockets nem iniciam processos."""
import collections
import csv
import json
import tempfile
import unittest
from pathlib import Path

from conferir import BLOCOS, COLUNAS, FASES, PROTOCOLOS, TAMANHOS, agenda, intervalo, resumir
from conferir import conferir, conferir_carga, conferir_controle
from medir import comando, validar_trio


class Respostas(unittest.TestCase):
    def setUp(self):
        pasta = tempfile.TemporaryDirectory()
        self.addCleanup(pasta.cleanup)
        self.raiz = Path(pasta.name)
        self.n = TAMANHOS[0]
        for fase in FASES:
            ini, fim, total = intervalo(self.n, fase)
            cab = (f"HTTP/3 206\r\nContent-Length: {self.n}\r\n"
                   f"Content-Range: bytes {ini}-{fim}/{total}\r\n\r\n")
            (self.raiz / (fase + ".hdr")).write_bytes(cab.encode())
            conteudo = b"C" if fase == "seguinte" else b"B"
            (self.raiz / (fase + ".bin")).write_bytes(conteudo * self.n)
        self.linhas = [
            "3 206 65536 1 7 0 0 0.003213 0.004567",
            "3 206 65536 0 7 0 0 0.000318 0.000510",
            "3 206 65536 0 7 0 0 0.000274 0.000492",
        ]

    def ler(self):
        return validar_trio(self.raiz, "\n".join(self.linhas), 1, 1, "3", self.n)

    def test_trio(self):
        frio, reuso, seguinte = self.ler()
        self.assertEqual((frio["ttfb_ms"], reuso["total_ms"]), ("3.213", "0.510"))
        self.assertEqual(seguinte["inicio"], "131072")
        self.assertEqual(reuso["mesma_conexao"], "1")
        self.assertNotIn("conn_id", frio)

    def test_protocolo_status_tamanho_conexao_tls_redirect_e_tempo(self):
        base = self.linhas[1].split()
        for campo, valor in ((0, "2"), (1, "200"), (2, "65535"), (3, "1"),
                             (4, "8"), (4, "-1"), (5, "1"), (6, "1"), (7, "NaN")):
            with self.subTest(campo=campo, valor=valor):
                partes = base.copy()
                partes[campo] = valor
                self.linhas[1] = " ".join(partes)
                with self.assertRaises(ValueError):
                    self.ler()

    def test_frio_exige_conexao_nova(self):
        self.linhas[0] = self.linhas[0].replace("65536 1", "65536 0")
        with self.assertRaises(ValueError):
            self.ler()

    def test_cabecalhos_incompativeis(self):
        arquivo = self.raiz / "frio.hdr"
        original = arquivo.read_bytes()
        for erro in (original.replace(b"65536-", b"65535-"),
                     original.replace(b"HTTP/3", b"HTTP/2"),
                     original.replace(b"Length: 65536", b"Length: 1"),
                     original + b"Content-Range: bytes 65536-131071/196608\r\n",
                     original + b"Content-Encoding: gzip\r\n"):
            arquivo.write_bytes(erro)
            with self.assertRaises(ValueError):
                self.ler()

    def test_corpo_repetido_por_engano_na_proxima_faixa(self):
        (self.raiz / "seguinte.bin").write_bytes(b"B" * self.n)
        with self.assertRaises(ValueError):
            self.ler()

    def test_sem_fallback_nem_proxy(self):
        args = comando(self.raiz, 1234, "3", self.n)
        self.assertEqual(args[:2], ["curl", "-q"])
        self.assertEqual(args.count("--http3-only"), 3)
        self.assertNotIn("--http3", args)
        self.assertNotIn("--insecure", args)
        self.assertEqual(args.count("--cacert"), 3)
        self.assertEqual(args.count("--noproxy"), 3)
        self.assertEqual(args.count("--next"), 2)
        self.assertEqual(sum(a.startswith("https://127.0.0.1:1234/") for a in args), 3)


class Amostras(unittest.TestCase):
    @staticmethod
    def sintese():
        for b, i, v, n in agenda():
            for fase in FASES:
                frio = int(fase == "frio")
                tempo = b + 100 * frio
                valores = (b, i, v, v, fase, *intervalo(n, fase), 206, n, 1, frio, 1-frio,
                           f"{tempo}.000", f"{tempo+1}.000")
                yield dict(zip(COLUNAS, map(str, valores), strict=True))

    def test_ordem_equilibrada(self):
        contagens = collections.Counter((v, n, i) for _, i, v, n in agenda())
        self.assertEqual(len(contagens), len(PROTOCOLOS) * len(TAMANHOS) * 6)
        self.assertEqual(set(contagens.values()), {BLOCOS // 6})

    def test_mediana_percentil_e_pares(self):
        resumo = resumir(self.sintese())
        self.assertEqual(resumo["get_206"], BLOCOS * 18)
        segundo = resumo["por_fase"][1]
        self.assertEqual(segundo["fase"], "reuso")
        self.assertEqual(segundo["ttfb_p50_ms"], 30.5)
        self.assertEqual(segundo["ttfb_p95_ms"], 57)
        self.assertEqual(segundo["total_economia_pareada_p50_ms"], 100)
        self.assertEqual(segundo["total_pares_com_economia"], BLOCOS)
        self.assertEqual(resumo["troca_de_protocolo"][0]["total_economia_pareada_p50_ms"], 0)

    def test_proibe_amostra_incompleta_duplicada_ou_com_colunas_extras(self):
        linhas = list(self.sintese())
        for erro in (linhas[:-1], linhas + [linhas[0]], [linhas[1]] + linhas[1:],
                     [dict(linhas[0], endereco="extra")] + linhas[1:],
                     [dict(linhas[0], total_ms="0.050")] + linhas[1:],
                     [dict(linhas[0], total_ms=None)] + linhas[1:]):
            with self.assertRaises(ValueError):
                resumir(erro)

    def test_confere_resumo_e_recusa_cabecalho_duplicado(self):
        with tempfile.TemporaryDirectory() as nome:
            pasta = Path(nome)
            csv_path = pasta / "amostras.csv"
            with csv_path.open("w", newline="") as f:
                escritor = csv.DictWriter(f, fieldnames=COLUNAS)
                escritor.writeheader()
                escritor.writerows(self.sintese())
            resumo = resumir(self.sintese())
            arquivo = pasta / "resumo.json"
            arquivo.write_text(json.dumps(resumo))
            self.assertEqual(conferir(pasta), resumo)
            resumo["por_fase"][0]["ttfb_p50_ms"] += 1
            arquivo.write_text(json.dumps(resumo))
            with self.assertRaisesRegex(ValueError, "resumo divergente"):
                conferir(pasta)
            csv_path.write_text(csv_path.read_text().replace("bloco,", "bloco,bloco,", 1))
            with self.assertRaisesRegex(ValueError, "cabeçalho"):
                conferir(pasta)

    def test_controle_integral_e_carga_anonima(self):
        with tempfile.TemporaryDirectory() as nome:
            pasta = Path(nome)
            original = pasta / "controle-original.json"
            amostras = [{"ttfb_ms": 1.25, "total_ms": 2.1}] * 6
            dados = {"median_ttfb_ms": 1.25, "samples": amostras}
            controle = {"unsupported_by_curl": [], "protocols": dict.fromkeys(PROTOCOLOS, dados)}
            original.write_text(json.dumps(controle))
            conferir_controle(pasta)
            dados["median_ttfb_ms"] = 0
            original.write_text(json.dumps(controle))
            with self.assertRaisesRegex(ValueError, "mediana"):
                conferir_controle(pasta)
            del controle["protocols"]["3"]
            original.write_text(json.dumps(controle))
            with self.assertRaisesRegex(ValueError, "incompleto"):
                conferir_controle(pasta)
            arquivo = pasta / "carga.json"
            carga = dict(vcpus_vm=8, vcpus_afinidade=2, ocupacao_vm_pct=30.5,
                         ocupacao_selecao_pct=55.1, duracao_ms=4321,
                         cpu_usuario_ms=1500, cpu_sistema_ms=752)
            arquivo.write_text(json.dumps(carga))
            conferir_carga(pasta)
            for falso in (dict(carga, host="interno"), dict(carga, ocupacao_vm_pct=101)):
                arquivo.write_text(json.dumps(falso))
                with self.assertRaisesRegex(ValueError, "carga"):
                    conferir_carga(pasta)


if __name__ == "__main__":
    unittest.main()
