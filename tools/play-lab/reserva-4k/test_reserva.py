"""Testes sem FFmpeg, arquivos de mídia ou rede."""
import unittest
from fractions import Fraction as F

from reserva import (CAMPOS, MBIT, MIB, REDES, Pacote, Rede, continuo, ler, linha, minimo_mbps,
                     por_pacote, saldo_continuo)
from verificar import conferir_linha


class TesteReserva(unittest.TestCase):
    def test_limites_uniformes(self):
        for demanda, vazao, bytes_previos in (
            ("52", 23, 103_000_000), ("52", 36, 51_000_000),
            ("49.46", 23, 93_475_000), ("49.46", 36, 41_475_000)
        ):
            rede = Rede(((0, vazao),))
            taxa = F(demanda) * MBIT
            self.assertEqual(saldo_continuo(rede, taxa), -bytes_previos)
            self.assertEqual(continuo(rede, taxa, 30, bytes_previos), 2)
            self.assertGreater(continuo(rede, taxa, 30, bytes_previos - 1), 2)

    def test_buraco_e_recuperacao(self):
        rede = Rede(REDES["buraco"])
        taxa = 52 * MBIT
        self.assertEqual(rede.chegada(6 * taxa), 6)
        self.assertEqual(rede.chegada(6 * taxa + 1), 10 + F(1, taxa))
        self.assertEqual(continuo(rede, taxa, 30), 4)
        self.assertEqual(saldo_continuo(rede, taxa), -13_000_000)

    def test_interrupcao_interna_mesmo_com_folga_no_fim(self):
        rede = Rede(((0, 52), (6, 0), (10, 80)))
        taxa = 52 * MBIT
        self.assertGreater(rede.bytes_ate(32), 30 * taxa)
        self.assertEqual(continuo(rede, taxa, 30), 4)
        self.assertEqual(saldo_continuo(rede, taxa), -13_000_000)

    def test_queda_nao_reinicia_relogio_ao_dar_play(self):
        dados = linha("fluido_52", "queda", taxa=52 * MBIT)
        self.assertEqual(dados[8:10], [21976, 6319])
        self.assertEqual(dados[-2], 67_375_000)

    def test_prazo_negativo_e_ordem_de_decodificacao(self):
        rede = Rede(((0, 1),))
        pacotes = [Pacote(F(0), F(-2, 24), 1000), Pacote(F(2, 24), F(-1, 24), 8000),
                   Pacote(F(1, 24), F(0), 16000)]
        self.assertEqual(por_pacote(rede, pacotes, MIB), F(2, 24))
        self.assertEqual(por_pacote(rede, pacotes, MIB, usar_pts=True), 0)
        self.assertEqual(por_pacote(rede, pacotes, usar_pts=True), F(16000, MBIT) - F(1, 24))
        self.assertEqual(por_pacote(rede, pacotes), F(16000, MBIT))
        self.assertEqual(minimo_mbps(pacotes), F(16000, 2 * MBIT))

    def test_recusa_cadencia_ou_quadro_chave_alterado(self):
        s = dict(codec_type="video", codec_name="h264", width=3840, height=2160,
                 pix_fmt="yuv420p", color_space="bt709", r_frame_rate="24/1",
                 has_b_frames=2, time_base="1/24")
        p = [dict(pts=i, dts=i - 2, duration=1, size=10, pos=100 + 10 * i,
                  flags="K" if i % 24 == 0 else "_") for i in range(768)]
        p[1]["pts"], p[2]["pts"] = 2, 1
        amostra = dict(streams=[s], packets=p, format={"size": 7780})
        self.assertEqual(ler(amostra)[2].pts, F(1, 24))
        for indice, campo, valor in ((0, "pts", 1), (7, "dts", 7), (9, "pos", 5),
                                     (16, "duration", 2), (120, "flags", "_"), (720, "flags", "_")):
            with self.subTest(campo=campo, indice=indice):
                anterior = p[indice][campo]
                p[indice][campo] = valor
                with self.assertRaises(ValueError):
                    ler(amostra)
                p[indice][campo] = anterior

    def test_verificador_rejeita_prazo_um_ms_cedo_ou_tarde(self):
        dados = dict(zip(CAMPOS, linha("fluido_52", "36", taxa=52 * MBIT)))
        conferir_linha(dados, None)
        for erro in (-1, 1):
            with self.assertRaises(ValueError):
                conferir_linha(dict(dados, inicio_0_ms=dados["inicio_0_ms"] + erro), None)

    def test_perfis_invalidos(self):
        for perfil in ((), ((1, 23),), ((0, 52), (0, 80)), ((0, 23), (6, 0))):
            with self.assertRaises(ValueError):
                Rede(perfil)


if __name__ == "__main__":
    unittest.main()
