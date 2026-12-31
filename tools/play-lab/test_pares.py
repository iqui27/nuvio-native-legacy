import unittest
from pares import analisar


def quadro(modo, decisao, fim, iguais=12441600):
    return (f"quadro_decodificado: modo={modo} decisao_ms={decisao} verificacao_ms=2 "
            f"spawn_ms=1 ffmpeg_ate_quadro_ms={fim-decisao-2} "
            f"busca_ate_quadro_ms={fim} bytes_iguais={iguais}")


class Pares(unittest.TestCase):
    def test_conta_regressao_mesmo_com_decisao_mais_rapida(self):
        log = ["ignorar outros logs"]
        for a, b in [(1572, 3089), (1594, 3080), (4228, 4129)]:
            log.extend([quadro("antecipado", 1522, a), quadro("completo", 3033, b)])
        dados = analisar(log)
        self.assertEqual(dados["antecipado_mais_lento"], 1)
        self.assertEqual(dados["mediana_economia_quadro_ms"], 1486)
        self.assertEqual(dados["rodadas"][2]["diferenca_apos_decisao_ms"], 1610)
        self.assertEqual(dados["rodadas"][2]["economia_quadro_ms"], -99)

    def test_separa_primeiros_bytes_e_transferencia(self):
        a = quadro("antecipado", 1400, 1500)
        b = quadro("completo", 3000, 3100)
        fases = " ffmpeg_ate_4kib_ms=85 restante_yuv_ms=13"
        dados = analisar([a + fases, b + fases])
        self.assertEqual(dados["mediana_ffmpeg_ate_4kib_ms"], [85, 85])
        self.assertEqual(dados["mediana_restante_yuv_ms"], [13, 13])
        for linhas in ([a + fases, b], [a, b + fases], [a + fases[:-1], b + fases],
                       [a, b + " spawn_ms=1"], [a, b + ".5"], [a, b + " x=8"],
                       [a, b.replace("spawn_ms=1", "spawn_ms=99")]):
            with self.assertRaises(ValueError):
                analisar(linhas)

    def test_nao_cruza_pares_ou_aceita_midia_diferente(self):
        a = quadro("antecipado", 1400, 1500)
        b = quadro("completo", 3000, 3100)
        for linhas in ([], [a], [b, a], [a, a, b], [a, b, a],
                       [a, quadro("completo", 3000, 3100, 17)], [a, b[:50]],
                       [a, quadro("completo", 3100, 3000)]):
            with self.assertRaises(ValueError):
                analisar(linhas)


if __name__ == "__main__":
    unittest.main()
