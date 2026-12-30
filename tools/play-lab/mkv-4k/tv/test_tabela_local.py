"""Coerência dos contadores e privacidade da tabela do ensaio local."""
import json
import unittest

from tabela_local import COUNTERS, HTTP, read_file


def registros():
    base = dict(n='1', case='avc_mkv')
    values = dict.fromkeys(COUNTERS, '0')
    values.update(ms='33761', offset_us='-150', offset_n='73', decoder='mtk')
    return [
        dict(ready=dict(base, event='idle')),
        dict(fixture='offline', poll=True),
        dict(log=dict(base, event='ok')),
        dict(log=dict(base, event='frame', video='video/avc', audio='audio/mp4a-latm',
                      channels='2', hz='48000', texto='campo que não deve ir ao relatório')),
        *(dict(log=dict(base, **values, event='window', sec=str(t))) for t in range(5, 31, 5)),
        dict(log=dict(base, **values, event='finish', why='sample')),
        dict(n=1, case='avc_mkv', samples=400, first_count=20, first_ms=[970, 1030]),
        dict(done=dict(n='2', case='hevc_mkv', event='idle')),
    ]


def ler(dados):
    return list(read_file(map(json.dumps, dados)))


class Teste(unittest.TestCase):
    def test_http_interno(self):
        dados = registros()
        dados[1]['fixture'] = 'loopback'
        dados[-2]['case'] = 'default_loop'
        dados[-1]['done']['case'] = 'before_loop'
        for linha in dados[:-1]:
            registro = linha.get('log', linha.get('ready'))
            if registro:
                registro.update(case='default_loop', **dict.fromkeys(HTTP, '1'))
        with self.assertRaisesRegex(ValueError, 'controle'):
            ler(dados)
        tabela = list(read_file(map(json.dumps, dados), loopback=True))
        self.assertEqual(tabela[-1]['requests'], 1)
        self.assertNotIn('proxy_root', tabela[-1])
        dados[-3]['log'].update(proxy_root='2', proxy_file='0', proxy_denied='0')
        tabela = list(read_file(map(json.dumps, dados), loopback=True))
        self.assertEqual(tabela[-1]['proxy_root'], 2)
        del dados[-3]['log']['proxy_denied']
        with self.assertRaisesRegex(ValueError, 'proxy'):
            list(read_file(map(json.dumps, dados), loopback=True))

    def test_sinal_negativo(self):
        linhas = ler(registros())
        self.assertEqual(len(linhas), 7)
        self.assertEqual(linhas[-1]['offset_us'], -150)
        self.assertNotIn('texto', str(linhas))
        self.assertEqual(linhas[-1]['first_present_ms'], 970)

    def test_sem_compositor(self):
        dados = registros()
        dados[1]['poll'] = False
        with self.assertRaises(ValueError):
            ler(dados)
        dados[-2].update(samples=0, first_count=0, first_ms=[])
        self.assertEqual(ler(dados)[0]['first_present_ms'], '')

    def test_janela_cheia(self):
        dados = registros()
        dados[-2]['first_count'] = 120
        self.assertEqual(ler(dados)[0]['first_present_ms'], '')

    def test_amostra_incompleta(self):
        for indice in (0, 1, 2, 3, 5, -3, -2, -1):
            dados = registros()
            del dados[indice]
            with self.subTest(indice=indice), self.assertRaises(ValueError):
                ler(dados)

    def test_sem_mistura(self):
        dados = registros()
        dados[3]['log']['case'] = 'hevc_mkv'
        with self.assertRaisesRegex(ValueError, 'mistura'):
            ler(dados)

    def test_erro_nao_conta_como_sucesso(self):
        dados = registros()
        del dados[3:-3]
        dados[-3]['log']['why'] = 'timeout'
        dados[-2].update(samples=0, first_count=0, first_ms=[])
        self.assertEqual(ler(dados)[0]['outcome'], 'timeout')

    def test_rejeita_texto_livre(self):
        for nome, valor in [('video', '=2+2'), ('channels', 'nome')]:
            dados = registros()
            dados[3]['log'][nome] = valor
            with self.assertRaises(ValueError):
                ler(dados)


if __name__ == '__main__':
    unittest.main()
