"""Controle do servidor local e dos limites do coletor. Sem ADB ou credenciais."""
import argparse
import http.client
from pathlib import Path
import sys
import tempfile
import threading
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from fixture import Original, TOTAL
from server import interval, make_server
from coletar import LOOPBACK, OFFLINE, Session, state


class Teste(unittest.TestCase):
    def test_http_interno_sem_reverse(self):
        s = Session(argparse.Namespace(loopback=True, no_poll_long=True))
        self.assertEqual(LOOPBACK, tuple(reversed(LOOPBACK)))
        for case in LOOPBACK:
            row = state(f'n=1 case={case} ms=5 event=window bytes=100 read_bytes=89 aborted=0 '
                        'range206=7 full200=1')
            self.assertEqual(row['read_bytes'], '89')
            self.assertEqual(row['range206'], '7')
        with patch.object(s, 'job') as job, patch.object(s, 'prepare', return_value={}), \
                patch.object(s, 'collect') as collect, patch('coletar.event') as report:
            s.run()
            job.assert_not_called()
            collect.assert_called_once_with({})
            report.assert_called_once_with(fixture='loopback', poll=False)

    def test_margens(self):
        self.assertEqual(interval(None), (0, TOTAL-1, TOTAL-1))
        self.assertEqual(interval('bytes=-9', 5), (0, 4, 4))
        self.assertEqual(interval('bytes=3-9', 5), (3, 4, 9))
        self.assertEqual(interval('bytes=4-', 5), (4, 4, 4))
        for pedido in ('bytes=-0', 'bytes=5-', 'bytes=2-1', 'bytes=1-2,4-4'):
            with self.assertRaises(ValueError):
                interval(pedido, 5)

    def test_arquivo_fisico(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'source.mkv'
            path.write_bytes(b'abcde')
            arquivo = Original(path)
            with make_server(0, arquivo, lambda x: None) as srv:
                worker = threading.Thread(target=srv.serve_forever, daemon=True)
                worker.start()
                try:
                    for inicio, codigo, faixa, corpo in (
                        (3, 206, 'bytes 3-4/5', b'de'), (5, 416, 'bytes */5', b'')
                    ):
                        conn = http.client.HTTPConnection('127.0.0.1', srv.server_port, timeout=3)
                        try:
                            conn.request('GET', '/echo/direct.mkv',
                                         headers={'Range': f'bytes={inicio}-999'})
                            res = conn.getresponse()
                            self.assertEqual(res.status, codigo)
                            self.assertEqual(res.getheader('Content-Range'), faixa)
                            self.assertEqual(res.read(), corpo)
                        finally:
                            conn.close()
                finally:
                    srv.shutdown()
                    worker.join()

    def test_eventos(self):
        row = 'n=2 case=fixed_clip_start ms=10 event=ok event_uptime=132'
        self.assertEqual(state(row)['event_uptime'], '132')
        self.assertIsNone(state(row + ' url=https://exemplo.invalid'))
        self.assertIsNone(state('texto livre'))

    def test_sem_foco_sem_tecla(self):
        s = Session(argparse.Namespace(no_poll_long=False, offline=False))
        s.pid = '321'
        with patch.object(s, 'shell', return_value='') as shell:
            with self.assertRaisesRegex(RuntimeError, 'foco'):
                s.measure(1, state('n=1 case=before_clip_start event=idle'))
            self.assertIn(s.guard() + ' && input keyevent', shell.call_args[0][0])
            self.assertEqual(shell.call_count, 1)

    def test_ordem_errada_nao_interage(self):
        s = Session(argparse.Namespace(offline=False))
        with patch.object(s, 'shell') as shell:
            with self.assertRaisesRegex(RuntimeError, 'ordem'):
                s.measure(2, state('n=1 case=before_clip_start event=idle'))
            shell.assert_not_called()

    def test_reverse_alheio(self):
        s = Session(argparse.Namespace())
        with patch.object(s, 'job', return_value='usb tcp:48572 tcp:45000'):
            self.assertFalse(s.bound())
        with patch.object(s, 'job', return_value='usb tcp:48572 tcp:48572'):
            self.assertTrue(s.bound())

    def test_local_sem_encaminhamento(self):
        s = Session(argparse.Namespace(offline=True, no_poll_long=True))
        self.assertEqual(OFFLINE[:4], tuple(reversed(OFFLINE[-4:])))
        with patch.object(s, 'job') as job, patch.object(s, 'prepare', return_value={}), \
                patch.object(s, 'collect') as collect, patch('coletar.event'):
            s.run()
            job.assert_not_called()
            collect.assert_called_once_with({})

    def test_janela_local_sem_leitura_de_tela(self):
        s = Session(argparse.Namespace(offline=True, no_poll_long=True))
        s.pid = '123'
        for line in ('n=1 case=avc_mkv ms=1 event=ok event_uptime=912',
                     'n=1 case=avc_mkv ms=66 event=frame video=video/avc fps=-1.0 decoder=mtk',
                     'n=1 case=avc_mkv ms=5002 event=window queued=120 drop_input=0 offset_us=-14',
                     'n=1 case=avc_mkv ms=33066 event=finish why=sample rendered=784',
                     'n=2 case=hevc_mkv event=idle'):
            self.assertIsNotNone(state(line))
            s.queue.put(state(line))
        with patch.object(s, 'shell', return_value='ok') as shell, patch.object(s, 'frames') as frames, \
                patch('coletar.event'):
            ret = s.measure(1, state('n=1 case=avc_mkv event=idle'))
            self.assertEqual(ret['case'], 'hevc_mkv')
            self.assertEqual(shell.call_count, 1)
            frames.assert_not_called()


if __name__ == '__main__':
    unittest.main()
