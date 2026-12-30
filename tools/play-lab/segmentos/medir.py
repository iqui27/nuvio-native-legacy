#!/usr/bin/env python3
"""Compara cinco aberturas com FFmpeg, origens em loopback e mídia de preparar.py."""

import argparse
import csv
import json
from io import BytesIO
import re
import socket
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from preparar import TAMANHO, TEMPOS, decodificar, hash_dados

TAXA = 8 * 1024 * 1024
BLOCO = 64 * 1024
ARQUIVOS = {"mp4": "filme.mp4", "hls2": "2/master.m3u8", "hls6": "6/master.m3u8",
            "dash2": "2/principal.mpd", "dash6": "6/principal.mpd"}
TIPOS = {".mp4": "video/mp4", ".m4s": "video/mp4", ".m3u8": "application/vnd.apple.mpegurl",
         ".mpd": "application/dash+xml"}


def plano(piloto):
    # Cada formato ocupa duas vezes cada uma das cinco posições no lote.
    # Invertemos as cinco ordens para equilibrar qual dos dois formatos vem antes.
    seq = list(ARQUIVOS)
    for repeticao in range(1 if piloto else 2 * len(seq)):
        for atraso in ((0,) if piloto else ((300, 40) if repeticao % 2 else (40, 300))):
            for j in range(len(TEMPOS)):
                t = TEMPOS[(j + repeticao) % len(TEMPOS)]
                i = repeticao // 2
                grupo = [seq[(i + delta) % len(seq)] for delta in (0, 1, -1, 2, -2)]
                if repeticao % 2:
                    grupo.reverse()
                for pos, nome in enumerate(grupo):
                    yield atraso, t, repeticao, pos, nome


def intervalo(campo, total):
    if campo is None:
        return 0, total
    m = re.fullmatch(r"bytes=(\d+)-(\d*)", campo)
    if not m:
        return None
    a = int(m[1])
    b = min(total, int(m[2]) + 1) if m[2] else total
    return (a, b) if 0 <= a < b else None


class Origem(ThreadingHTTPServer):
    # O fim de uma observação aguarda a saída dos handlers daquele processo.
    daemon_threads = False
    allow_reuse_address = False

    def __init__(self, pasta, atraso_ms):
        super().__init__(("127.0.0.1", 0), Resposta)
        self.atraso = atraso_ms / 1000
        self.lock = threading.Lock()
        self.disponivel = 0
        self.gets = []
        self.preparados = {}
        self.arquivos = {"/" + str(p.relative_to(pasta)): p for p in pasta.rglob("*")
                         if p.is_file() and not p.is_symlink() and p.suffix in TIPOS}

    def reservar(self, tamanho):
        # Um limite conjunto mesmo com GETs de áudio e vídeo simultâneos.
        with self.lock:
            agora = time.monotonic()
            self.disponivel = max(self.disponivel, agora) + tamanho / TAXA
            espera = self.disponivel - agora
        time.sleep(espera)


class Resposta(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    timeout = 10

    def log_message(self, *_):
        pass

    def handle(self):
        # O cliente também pode fechar um socket persistente entre dois GETs.
        try:
            super().handle()
        except (ConnectionResetError, BrokenPipeError):
            self.close_connection = True

    def do_GET(self):
        origem = self.server
        rec = {"recurso": self.path, "inicio_us": (time.monotonic_ns() - origem.inicio) // 1000,
               "status": 0, "inicio": 0, "fim_exclusivo": 0, "escritos": 0}
        with origem.lock:
            origem.gets.append(rec)
        arq = origem.arquivos.get(self.path)
        if arq is None:
            rec["status"] = 404
            self.send_error(404)
            return
        memoria = origem.preparados.get(self.path)
        total = len(memoria) if memoria is not None else arq.stat().st_size
        faixa = self.headers.get("Range")
        limites = intervalo(faixa, total)
        if limites is None:
            rec["status"] = 416
            self.send_error(416)
            return
        a, b = limites
        rec.update(status=206 if faixa else 200, inicio=a, fim_exclusivo=b)
        self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        try:
            if memoria is None:
                time.sleep(origem.atraso)
            self.send_response(rec["status"])
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Content-Type", TIPOS[arq.suffix])
            if faixa:
                self.send_header("Content-Range", f"bytes {a}-{b-1}/{total}")
            self.send_header("Content-Length", str(b-a))
            self.end_headers()
            with (arq.open("rb") if memoria is None else BytesIO(memoria)) as f:
                f.seek(a)
                while a < b:
                    bloco = f.read(min(BLOCO, b-a))
                    if not bloco:
                        raise ValueError("Arquivo truncado")
                    if memoria is None:
                        origem.reservar(len(bloco))
                    self.wfile.write(bloco)
                    rec["escritos"] += len(bloco)
                    a += len(bloco)
        except (BrokenPipeError, ConnectionResetError, TimeoutError):
            # O leitor pode mudar de posição ou encerrar após a primeira imagem.
            self.close_connection = True


def medir(pasta, provas, nome, t, atraso_ms, *, sem_busca=False, preparar=None):
    with Origem(pasta, atraso_ms) as http:
        u = f"http://127.0.0.1:{http.server_port}/{ARQUIVOS[nome]}"
        cmd = decodificar(u, t)
        if sem_busca:
            if t != "0":
                raise ValueError("Só a partida do zero permite retirar a busca")
            j = cmd.index("-ss")
            del cmd[j:j+2]
        i = cmd.index("-i")
        cmd[i:i] = ["-protocol_whitelist", "http,tcp", "-rw_timeout", "7000000"]
        fio = threading.Thread(target=http.serve_forever, args=(0.01,))
        fio.start()
        try:
            if preparar:
                http.inicio = time.monotonic_ns()
                http.preparados = preparar(http, nome)
                http.gets = []
            inicio = http.inicio = time.monotonic_ns()
            with subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL) as ff:
                timeout = threading.Event()

                def interromper():
                    timeout.set()
                    ff.kill()

                relogio = threading.Timer(45, interromper)
                relogio.start()
                try:
                    cab = ff.stdout.read(4096)
                    primeiro = time.monotonic_ns()
                    restante = ff.stdout.read(TAMANHO - len(cab))
                    completo = time.monotonic_ns()
                    if ff.stdout.read(1):
                        raise ValueError("Esperado só um quadro")
                    codigo = ff.wait()
                finally:
                    relogio.cancel()
                    relogio.join()
        finally:
            http.shutdown()
            fio.join()
    # Conferir fora do trecho medido, sem esconder saída curta ou leitura errada.
    corpo = cab + restante
    hash_quadro = hash_dados(corpo)
    passou = (not codigo and not timeout.is_set() and len(corpo) == TAMANHO
              and hash_quadro == provas["quadros"][t])
    return dict(status=codigo, limite=int(timeout.is_set()), bytes_quadro=len(corpo),
                sha256=hash_quadro, mesmo_quadro=int(passou),
                primeiros_4k_us=(primeiro - inicio) // 1000 if cab else -1,
                quadro_us=(completo - inicio) // 1000 if len(corpo) == TAMANHO else -1,
                gets=len(http.gets), bytes_servidor=sum(g["escritos"] for g in http.gets)), http.gets


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("pasta", type=Path, help="Pasta preenchida por preparar.py")
    p.add_argument("prova", type=Path, help="JSON emitido por preparar.py")
    p.add_argument("saida", type=Path, help="Pasta nova de resultados")
    p.add_argument("--piloto", action="store_true")
    a = p.parse_args()
    prova = json.loads(a.prova.read_text())
    a.saida.mkdir()
    erros = 0
    with (a.saida / "aberturas.csv").open("x", newline="") as f, (a.saida / "pedidos.csv").open("x", newline="") as g:
        for n, (ms, t, rep, pos, nome) in enumerate(plano(a.piloto), 1):
            dados, gets = medir(a.pasta, prova, nome, t, ms)
            resultado = dict(id=n, atraso_ms=ms, posicao_s=t, rodada=rep+1, ordem=pos+1, formato=nome, **dados)
            if n == 1:
                linhas = csv.DictWriter(f, resultado.keys(), lineterminator="\n")
                pedidos = csv.DictWriter(g, ["id", "recurso", "inicio_us", "status", "inicio",
                                             "fim_exclusivo", "escritos"], lineterminator="\n")
                linhas.writeheader()
                pedidos.writeheader()
            linhas.writerow(resultado)
            pedidos.writerows(dict(id=n, **pedido) for pedido in gets)
            f.flush()
            g.flush()
            print(n, nome, t, dados["mesmo_quadro"], dados["quadro_us"], dados["gets"], flush=True)
            erros += 1 - dados["mesmo_quadro"]
    print("Aberturas sem o quadro esperado", erros)


if __name__ == "__main__":
    main()
