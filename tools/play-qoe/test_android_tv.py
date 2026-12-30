"""Dados inventados. Não exige adb, conta ou conexão com uma TV."""
import unittest

from android_tv import analisar, filtrar

DADOS = """SF render 100.150
SF start PAQ01
SF ui 32
SF layer 42
SF f 100150000000 100182000000 100150000000
SF f 0 100190000000 0
SF f 100890000000 100920000000 100890000000
SF f 100923000000 100953000000 100923000000
SF f 100956000000 100986000000 100956000000
SF f 100989000000 101019000000 100989000000
SF frames 6 101019000000
1798000000.000 1234 1234 I WindowManager: handleKeyBeforeQueueing action=ACTION_DOWN keyCode=KEYCODE_BACK, eventTime=98000000000
1798000001.800 1234 1234 I NuvioAB : PAQ01_arm
1798000002.000 1234 1234 I WindowManager: handleKeyBeforeQueueing action=ACTION_DOWN keyCode=KEYCODE_DPAD_CENTER, eventTime=100000000000
1798000002.030 1234 1234 I nuvio: [play-qoe] id=2 tentativa=1 evento=carga ms=16 carga_ms=0
1798000002.050 1234 1234 I NvPlayer: [preparo] adotado tipo=ficha
1798000002.054 1234 1234 I NvPlayer: [player] onPlaybackStateChanged state=3 renderer=audio(audio/ac3),video(video/avc) loadMs=9
1798000002.059 1234 1234 I NvPlayer: [audio] selecionada grupoIndice=0 idioma=und mime=audio/ac3 canais=6 hz=48000
1798000002.060 1234 1234 I nuvio: [video] faixas: 2 audio, 0 legenda
1798000002.063 1234 1234 I nuvio: [video] android evento 1 (634533, 0)
1798000002.069 1234 1234 I nuvio: [video] android evento 6 (0, 0)
1798000002.147 1234 1234 I nuvio: [video] android evento 6 (1920, 1080)
1798000002.150 1234 1234 I NvPlayer: [player] onRenderedFirstFrame renderer=video hdr=none sessao=23
1798000002.151 1234 1234 I NvPlayer: [quadro] video=30.0fps tela=7
1798000002.180 1234 1234 I nuvio: [player] tocando em 170 ms desde a abertura (retomada 0%)
1798000003.701 1234 1234 I NuvioAB : PAQ01_back
"""


def registro(texto=DADOS):
    return analisar(filtrar(texto.splitlines()))[0]


class TesteAndroidTV(unittest.TestCase):
    def test_separa_avisos_de_imagem_e_movimento(self):
        x = registro()
        self.assertEqual(x["estado"], "ok")
        self.assertEqual((x["espera_ms"], x["player_ms"]), (2000, 150))
        self.assertEqual((x["apresentacao_ms"], x["sequencia_ms"]), (182, 920))
        self.assertEqual((x["segunda_ms"], x["intervalo_ms"]), (920, 738))
        self.assertEqual((x["tamanho"], x["audio"], x["canais"]), ("1920x1080", "audio/ac3", "6"))
        self.assertEqual((x["preparo"], x["cargas"]), ("adotado", 1))
        self.assertEqual(x["dialogos"], "desconhecido")

    def test_gravacao_mantem_ensaio_e_ignora_apresentacao_duplicada(self):
        primeira = "SF f 100150000000 100182000000 100150000000"
        dados = DADOS.replace("PAQ01", "PGV03").replace("SF frames 6", "SF frames 7")
        r = registro(dados.replace(primeira, primeira + "\n" + primeira))
        self.assertEqual((r["ensaio"], r["estado"]), ("PGV03", "ok"))
        self.assertEqual((r["segunda_ms"], r["intervalo_ms"]), (920, 738))

    def test_um_unico_quadro_nao_define_intervalo(self):
        r = registro("\n".join(l for l in DADOS.splitlines()
                               if not l.startswith(("SF f 1008", "SF f 1009", "SF f 1010"))))
        self.assertEqual((r["estado"], r["apresentacao_ms"]), ("sem_sequencia", 182))
        self.assertEqual((r["segunda_ms"], r["intervalo_ms"]), ("", ""))

    def test_dialogos_antes_da_imagem(self):
        linha = "1798000002.020 1 1 I nuvio: [play-qoe] id=2 tentativa=0 evento={} ms=0 carga_ms=0\n"
        def com(*eventos):
            return registro(DADOS.replace("1798000002.030",
                                          "".join(linha.format(x) for x in eventos) + "1798000002.030"))
        direto = com("dialogos_ativos")
        self.assertEqual((direto["estado"], direto["dialogos"], direto["cargas"]), ("ok", "sem_sinal", 1))
        for nome in ("pergunta", "dialogo_duracao"):
            r = com("dialogos_ativos", nome)
            self.assertEqual((r["estado"], r["dialogos"]), ("intervencao_detectada", nome))
            self.assertEqual(r["apresentacao_ms"], "")
        self.assertEqual(com("pergunta", "dialogo_duracao")["dialogos"], "pergunta+dialogo_duracao")
        self.assertEqual(com("pergunta_extra")["dialogos"], "desconhecido")

    def test_descarta_texto_livre(self):
        eventos = """
1798000001.000 1 1 I nuvio: [player] https://teste.invalid/filme?chave=testar
1798000001.010 1 1 I nuvio: [fonte] usuario=privado titulo=segredo
1798000001.020 1 1 I nuvio: [play-qoe] id=3 tentativa=1 evento=carga ms=17 origem=particular
"""
        self.assertEqual(list(filtrar(eventos.splitlines())), ["1798000001.020 qoe evento=carga"])

    def test_nao_mistura_telas_e_relogios(self):
        for original, substituto, esperado in (
            ("SF ui 32", "SF ui 42", "camada_ambigua"),
            ("SF layer 42", "SF layer 42\nSF layer 44", "camada_ambigua"),
            ("SF frames 6", "SF frames 120", "janela_invalida"),
            ("SF frames 6", "SF frames 126", "janela_invalida"),
            ("SF frames 6", "SF frames 127", "janela_invalida"),
            ("100182000000", "99000000000", "relogio_invalido"),
            ("100.150", "100.650", "relogios_divergentes"),
            ("onRenderedFirstFrame", "preparado", "quadro_ambiguo"),
            ("[player] tocando em", "[trailer] tocando em", "reproducao_nao_confirmada"),
            ("30.0fps", "-1.0fps", "sem_sequencia"),
            ("[video] faixas:", "faixas:", "dados_incompletos"),
            ("PAQ01_back", "PAQ01_timeout", "sem_quadro_20s"),
            ("PAQ01_back", "PAQ01_callback", "corte"),
        ):
            with self.subTest(esperado=esperado):
                self.assertEqual(registro(DADOS.replace(original, substituto))["estado"], esperado)

    def test_nao_credita_play_liberado_por_outro_gesto(self):
        extra = ("1798000002.170 1 1 I WindowManager: handleKeyBeforeQueueing "
                 "action=ACTION_DOWN keyCode=KEYCODE_BACK, eventTime=100170000000\n")
        x = registro(DADOS.replace("1798000002.180", extra + "1798000002.180"))
        self.assertEqual(x["estado"], "intervencao_antes_da_confirmacao")
        y = registro("SF abort intervencao\n" + DADOS.replace("PAQ01_back", "PAQ01_intervencao"))
        self.assertEqual(y["estado"], "sem_confirmacao_antes_de_voltar")

    def test_corte_entre_lotes_e_duplicacao(self):
        with self.assertRaises(ValueError):
            analisar(filtrar((DADOS + DADOS).splitlines()))
        with self.assertRaises(ValueError):
            analisar(filtrar(DADOS.partition("1798000000")[0].splitlines()))

    def test_parada_antes_do_proximo_clique_preserva_amostras_completas(self):
        for motivo in ("titulo", "semui", "foco", "layers", "saiu"):
            saida = "SF abort " + motivo + "\n"
            self.assertEqual(registro(saida + DADOS), registro())
            with self.assertRaises(ValueError):
                analisar(filtrar(saida.splitlines()))
        with self.assertRaises(ValueError):
            analisar(filtrar(("SF abort trocou\n" + DADOS).splitlines()))

    def test_nao_assume_qualidade_quando_muda_a_faixa(self):
        extra = "1798000002.250 1 1 I NvPlayer: [audio] selecionada grupoIndice=1 idioma=en mime=audio/aac canais=2 hz=48000\n"
        r = registro(DADOS.replace("1798000003.701", extra + "1798000003.701"))
        self.assertEqual(r["estado"], "mudanca_de_formato")


if __name__ == "__main__":
    unittest.main()
