"""Metadados e pixels sintéticos. Sem FFmpeg, adb ou gravação real."""
import contextlib
import io
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import winscope as w

DESVIO = 1_798_000_000_000_000_000
TEMPOS = (100_000_000_000, 100_050_000_000, 100_100_000_000)
OK = "1798000100.040 key DPAD_CENTER eventTime=97123456789"
ANTES = "SF clock 1798000099000 99000"
DEPOIS = "SF clock 1798000105000 105000"
LOG = [ANTES, DEPOIS, "1798000100.030 key BACK eventTime=1", OK]


def trilhas(ns=TEMPOS, us=None, versao=2, desvio=DESVIO):
    if us is None:
        us = [t // 1000 for t in ns]
    return (w.LEGADO + struct.pack(f"<I{len(us)}Q", len(us), *us)
            + w.ATUAL + struct.pack(f"<IqI{len(ns)}Q", versao, desvio, len(ns), *ns))


class RelogioVisual(unittest.TestCase):
    def test_quadro_zero_e_tempos_relativos_com_precisao_inteira(self):
        for delta, esperado in [(499_999, [-40, 10, 60]), (500_001, [-39, 11, 61])]:
            self.assertEqual(w.sincronizar(trilhas(desvio=DESVIO + delta), LOG), esperado)

    def test_tolerancia_estrita_para_ambos_os_relogios(self):
        self.assertEqual(w.sincronizar(trilhas(desvio=DESVIO + 2_999_999), LOG), [-37, 13, 63])
        for delta in (-3_000_000, 3_000_000):
            with self.assertRaisesRegex(w.Falha, "SF clock"):
                w.sincronizar(trilhas(desvio=DESVIO + delta), LOG)
            with self.assertRaisesRegex(w.Falha, "legado"):
                w.sincronizar(trilhas(us=[(t + delta) // 1000 for t in TEMPOS]), LOG)

    def test_metadados_corrompidos(self):
        dados = trilhas()
        for alterado in (
            dados[1:], dados[:-1], dados[:20], dados + w.ATUAL, dados + w.LEGADO,
            trilhas(versao=1), trilhas(us=[1]), trilhas(ns=()),
            trilhas(ns=TEMPOS[::-1]), trilhas(ns=TEMPOS[:1] * 2),
            dados.replace(struct.pack("<I", 3), struct.pack("<I", 0xffffffff)),
        ):
            with self.assertRaises(w.Falha):
                w.sincronizar(alterado, LOG)

    def test_recusa_tecla_ausente_ambigua_ou_fora_da_captura(self):
        for caso, log in enumerate((
            LOG[:-1], LOG + [OK], LOG + [OK.replace("DPAD_CENTER", "ENTER")],
            LOG + ["1 key DPAD_CENTER"], LOG[1:], LOG[::-1],
            [ANTES, DEPOIS, OK.replace(".040", ".140")],
            [ANTES, DEPOIS, OK.replace("100.040", "099.950")],
            [ANTES, DEPOIS.replace(" 105000", " 105005"), OK],
        )):
            with self.subTest(caso=caso), self.assertRaises(w.Falha):
                w.sincronizar(trilhas(), log)

    def test_recorte_ignora_bordas_e_preserva_limites_de_cor(self):
        def quadro(rgb):
            return b"\xff" * (9 * 96 * 3) + bytes(rgb) * (37 * 96) + b"\xff" * (8 * 96 * 3)

        video = b"".join(map(quadro, [(0, 0, 0), (79, 121, 151), (80, 121, 151), (190, 190, 190)]))
        self.assertEqual(list(w.medidas([-1, 0, 10, 20], video)), [
            (0, -1, 0, 0, 0, 0), (1, 0, 117, 0, 100, 117),
            (2, 10, 117, 0, 0, 0), (3, 20, 190, 100, 0, 72),
        ])
        for tamanho in (0, w.TAMANHO - 1, w.TAMANHO + 1, w.TAMANHO * 2):
            with self.assertRaisesRegex(w.Falha, "decodificados"):
                list(w.medidas([0], bytes(tamanho)))

    def test_cli_csv_sem_identificadores_ou_dados_brutos_mesmo_em_erros(self):
        with tempfile.TemporaryDirectory() as pasta, patch("winscope.subprocess.run") as ffmpeg:
            video = Path(pasta) / "privado.mp4"
            registro = video.with_suffix(".ab")
            video.write_bytes(trilhas())
            registro.write_text("\n".join(LOG + ["privado"]), encoding="utf-8")

            def executar(codigo):
                saida, erros = io.StringIO(), io.StringIO()
                with contextlib.redirect_stdout(saida), contextlib.redirect_stderr(erros):
                    self.assertEqual(w.main([str(video), str(registro)]), codigo)
                self.assertNotIn("privado", erros.getvalue() + saida.getvalue())
                if codigo:
                    self.assertEqual(saida.getvalue(), "")
                    self.assertTrue(erros.getvalue())
                return saida.getvalue()

            ffmpeg.return_value.stdout = bytes(3 * w.TAMANHO)
            self.assertEqual(executar(0), "quadro,ms,luz,branco,ciano,diferenca\n"
                             "0,-40,0,0,0,0\n1,10,0,0,0,0\n2,60,0,0,0,0\n")
            self.assertEqual(ffmpeg.call_args.kwargs["stderr"], subprocess.DEVNULL)
            self.assertNotIn("FFREPORT", ffmpeg.call_args.kwargs["env"])
            ffmpeg.return_value.stdout = b"privado"
            executar(1)
            ffmpeg.side_effect = subprocess.CalledProcessError(1, "privado")
            executar(1)
            video.unlink()
            executar(1)


if __name__ == "__main__":
    unittest.main()
