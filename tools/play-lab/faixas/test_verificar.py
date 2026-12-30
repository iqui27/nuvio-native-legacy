"""Controles negativos na VM. Operam em cópias na memória, sem editar as mídias."""
from copy import deepcopy
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import verificar as v


class Verificacao(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = v.PASTA / "base.mkv"
        cls.dados = v.ler(cls.base)

    def rejeitar(self, alterar, motivo):
        # Só interessa o tratamento dos pacotes. PCM é examinado à parte.
        copia = deepcopy(self.dados)
        alterar(copia)
        ordem = {"base": v.ORDEM["base"], "copia": v.ORDEM["base"]}
        with tempfile.TemporaryDirectory(dir=".") as tmp, patch.object(v, "PASTA", Path(tmp)), \
                patch.object(v, "ORDEM", ordem), patch.object(v, "pcm", return_value="-"), \
                patch.object(v, "ler", side_effect=[self.dados, copia]):
            with self.assertRaisesRegex(ValueError, motivo):
                v.verificar()

    def test_dts(self):
        def alterar(dados):
            dados["packets"][7]["dts"] += 1
        self.rejeitar(alterar, "conteúdo alterado")

    def test_audio(self):
        def alterar(dados):
            p = next(p for p in dados["packets"] if p["stream_index"] == 3 and p["pts"] >= 3000)
            p["data_hash"] = "SHA256:" + "0" * 64
        self.rejeitar(alterar, "conteúdo alterado")

    def test_legenda(self):
        def alterar(dados):
            p = next(p for p in dados["packets"] if p["stream_index"] == 5 and p["pts"] == 2500)
            p["data_hash"] = "SHA256:" + "0" * 64
        self.rejeitar(alterar, "texto ou duração")

    def test_canais(self):
        def alterar(dados):
            dados["streams"][1]["channel_layout"] = "stereo"
        self.rejeitar(alterar, "disposição dos canais")

    def test_canal_direito_aos_tres_segundos(self):
        sinal = v.ffmpeg("-protocol_whitelist", "file", "-i", str(self.base), "-map", "0:a:2",
                         "-c:a", "pcm_s16le", "-threads:a", "1", "-f", "s16le", "pipe:1")
        # Sensor de frequência deve detectar um canal mudo mesmo que o outro
        # continue válido e a janela de 1 s esteja intacta.
        inicio = next(p["pts"] for p in self.dados["packets"] if p["stream_index"] == 3)
        alterado = bytearray(sinal)
        for i in range(v.TAXA * 5 // 2, v.TAXA * 7 // 2):
            alterado[i * 4 + 2:i * 4 + 4] = b"\0\0"
        with patch.object(v, "ffmpeg", return_value=bytes(alterado)):
            with self.assertRaisesRegex(ValueError, "canal 1, t=3000 ms"):
                v.pcm(self.base, 2, 2, 1080, inicio)


if __name__ == "__main__":
    unittest.main()
