"""Dados inventados. Não exige adb, conta ou conexão com uma TV."""
import csv
import io
import unittest

from android_tv import CAMPOS, analisar, filtrar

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


CONFIG = ("1798000002.152 1234 1234 I NvPlayer: [audio] sessao=23 AudioTrack "
          "encoding=2 hz=48000 canaisMask=12 offload=false tunneling=false")
AVANCO = ("1798000002.172 1234 1234 I NvPlayer: [audio] sessao=23 AudioTrack "
          "avancando inicioMs=1798000002160")


def com_audio(*eventos, dados=DADOS):
    return dados.replace("1798000002.180", "\n".join(eventos) + "\n1798000002.180")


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
        self.assertEqual((x["pronto_ms"], x["buffer_adotado_ms"], x["estado_audio"]),
                         (54, "", "sem_sinal"))

    def test_configuracao_e_avanco_usam_a_sessao_da_imagem(self):
        anterior = [l.replace("sessao=23", "sessao=22").replace("encoding=2", "encoding=5")
                    for l in (CONFIG, AVANCO)]
        dados = com_audio(*anterior, CONFIG, AVANCO).replace("tipo=ficha", "tipo=ficha buffer_ms=0")
        r = registro(dados)
        self.assertEqual((r["estado"], r["estado_audio"], r["saida_audio"]), ("ok", "ok", "pcm"))
        self.assertEqual((r["pronto_ms"], r["audio_estimado_ms"], r["audio_callback_ms"],
                          r["buffer_adotado_ms"]), (54, 160, 172, 0))
        self.assertEqual(r["audio"], "audio/ac3")  # MIME de entrada, não percurso de saída
        r = registro(com_audio(*anterior))
        self.assertEqual((r["estado"], r["estado_audio"], r["saida_audio"]), ("ok", "outra_sessao", ""))
        self.assertEqual((r["audio_estimado_ms"], r["audio_callback_ms"]), ("", ""))
        r = registro(com_audio(anterior[0], AVANCO))
        self.assertEqual((r["estado_audio"], r["saida_audio"], r["audio_estimado_ms"]), ("ok", "", 160))

    def test_saida_e_preparo_parcial(self):
        for campo, troca, via in (("encoding=2", "encoding=21", "pcm"),
                                  ("encoding=2", "encoding=6", "codificado"),
                                  ("offload=false", "offload=true", "offload"),
                                  ("tunneling=false", "tunneling=true", "tunneling"),
                                  ("encoding=2", "encoding=99", "")):
            with self.subTest(troca=troca):
                r = registro(com_audio(CONFIG.replace(campo, troca)))
                self.assertEqual((r["estado_audio"], r["saida_audio"]), ("sem_avanco", via))
                self.assertEqual((r["audio_callback_ms"], r["audio_estimado_ms"]), ("", ""))
        r = registro(com_audio(AVANCO).replace("tipo=ficha", "tipo=ficha motivo=parcial buffer_ms=2250"))
        self.assertEqual((r["estado_audio"], r["saida_audio"], r["buffer_adotado_ms"]), ("ok", "", 2250))

    def test_legado_e_primeiro_pronto(self):
        antigo = [l.replace(" sessao=23", "") for l in filtrar(DADOS.splitlines())]
        self.assertIn("1798000002.054 state st=3 video(video/avc)", antigo)
        self.assertIn("1798000002.050 prebuffer adotado", antigo)
        antigo.insert(-1, "1798000002.950 state st=3 video(video/avc)")
        r = analisar(antigo)[0]
        self.assertEqual((r["estado"], r["pronto_ms"], r["estado_audio"]), ("ok", 54, "sem_sinal"))
        legado = [l.replace("state st=3", "state").replace("prebuffer adotado", "prebuffer adotado buffer_ms=0")
                  for l in antigo]
        r = analisar(legado)[0]
        self.assertEqual((r["estado"], r["pronto_ms"], r["buffer_adotado_ms"]), ("ok", "", 0))
        self.assertEqual(registro(DADOS.replace("state=3", "state=2"))["pronto_ms"], "")
        self.assertEqual(registro(DADOS.replace("1798000002.054", "1798000001.999"))["pronto_ms"], "")

    def test_coleta_com_load_e_sessao_antes_do_hdr(self):
        linhas = [l.replace("quadro hdr=none sessao=23", "quadro loadMs=99 sessao=23 hdr=none soltando=false")
                  .replace("state st=3", "state state=3 audio(audio/ac3)") for l in filtrar(DADOS.splitlines())]
        self.assertTrue(any("loadMs=99" in l for l in linhas))
        r = analisar(linhas)[0]
        self.assertEqual((r["estado"], r["pronto_ms"], r["hdr"]), ("ok", 54, "none"))
        for ruido in ("hdr=none hdr=HDR10", "hdr=privado"):
            r = analisar([l.replace("hdr=none", ruido) for l in linhas])[0]
            self.assertEqual((r["estado"], r["hdr"]), ("dados_incompletos", ""))

    def test_buffer_sem_prova_e_tempos_fracionarios(self):
        original = DADOS.replace("tipo=ficha", "tipo=ficha buffer_ms=2571")
        duplicado = "1798000002.051 1 1 I NvPlayer: [preparo] adotado buffer_ms=22\n"
        for dados in (original.replace("1798000002.054", duplicado + "1798000002.054"),
                      original.replace("1798000002.050", "1798000001.990"),
                      original.replace("buffer_ms=2571", "buffer_ms=-1")):
            r = registro(dados)
            self.assertEqual((r["estado"], r["preparo"], r["buffer_adotado_ms"]), ("ok", "adotado", ""))
        r = registro(com_audio(AVANCO).replace("1798000002.000 ", "1798000002.000400 "))
        self.assertEqual((r["pronto_ms"], r["audio_estimado_ms"], r["audio_callback_ms"]),
                         (53.6, 159.6, 171.6))

    def test_audio_invalido_nao_apaga_video(self):
        for eventos, esperado in (
            ([AVANCO, AVANCO], "avanco_ambiguo"),
            ([CONFIG, CONFIG.replace("encoding=2", "encoding=5"), AVANCO], "configuracao_ambigua"),
            ([AVANCO.replace("sessao=23 ", "")], "sem_sessao"),
            ([AVANCO.replace("sessao=23", "sessao=23 sessao=24")], "sem_sessao"),
            ([AVANCO.replace("1798000002160", "-1")], "relogio_invalido"),
            ([AVANCO.replace("1798000002160", "1798000001999")], "relogio_invalido"),
            ([AVANCO.replace("1798000002160", "1798000002173")], "relogio_invalido"),
            ([AVANCO.replace("1798000002.172", "1798000003.702")], "relogio_invalido"),
            ([CONFIG.replace(".152", ".173"), AVANCO], "relogio_invalido"),
        ):
            with self.subTest(eventos=eventos):
                r = registro(com_audio(*eventos))
                self.assertEqual((r["estado"], r["apresentacao_ms"], r["estado_audio"]), ("ok", 182, esperado))
                self.assertEqual((r["audio_estimado_ms"], r["audio_callback_ms"], r["saida_audio"]), ("", "", ""))
        self.assertEqual(registro(com_audio(AVANCO, dados=DADOS.replace(" sessao=23", "")))["estado_audio"],
                         "sem_sessao")

    def test_privacidade_das_marcas(self):
        dados = com_audio(CONFIG, AVANCO + " nome=privado URL=https://teste.invalid/segredo")
        dados = dados.replace("sessao=23", "sessao=987654321").replace("tipo=ficha", "buffer_ms=1798000002000")
        eventos = list(filtrar(dados.splitlines()))
        self.assertFalse(any("privado" in l or "segredo" in l for l in eventos))
        self.assertIn("1798000002.172 atrack sessao=987654321 inicio_ms=1798000002160", eventos)
        r = analisar(eventos)[0]
        self.assertEqual((r["estado_audio"], r["buffer_adotado_ms"]), ("ok", ""))
        self.assertEqual(CAMPOS[CAMPOS.index("intervalo_ms")+1:],
                         ("pronto_ms", "audio_estimado_ms", "audio_callback_ms", "saida_audio",
                          "buffer_adotado_ms", "estado_audio"))
        saida = io.StringIO()
        escritor = csv.DictWriter(saida, fieldnames=CAMPOS)
        escritor.writeheader()
        escritor.writerow(r)
        for texto in ("sessao", "987654321", "179800000", "100000000000", "privado", "segredo", "https://"):
            self.assertNotIn(texto, saida.getvalue())
        r = analisar(l.replace("saida=pcm", "saida=segredo") for l in eventos)[0]
        self.assertEqual((r["estado"], r["estado_audio"], r["saida_audio"]),
                         ("ok", "configuracao_invalida", ""))
        r = registro(DADOS.replace("idioma=und", "idioma=segredo"))
        self.assertEqual((r["idioma"], r["estado"]), ("", "dados_incompletos"))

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
