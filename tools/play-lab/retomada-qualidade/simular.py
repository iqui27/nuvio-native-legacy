"""Dois endereços HTTP locais aptos e dois casos de URL vencida. Sem mídia."""
import http.server
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import threading

COPIAS = {"/copia1080.mp4", "/copia2160.mp4", "/outra2160.mp4", "/copia2160.mp4?token=bom",
          "/copia2160.mp4?token=bom2", "/copia2160.mp4?token=bom3"}
VENCIDAS = {"/expirada2160.mp4", "/copia2160.mp4?token=velho"}


class Sonda(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_HEAD(self):
        if self.path in VENCIDAS:
            self.send_response(404)
            self.send_header("Content-Length", "0")
        elif self.path in COPIAS:
            self.send_response(200)
            self.send_header("Content-Type", "video/mp4")
            self.send_header("Content-Length", "65536")
        else:
            self.send_error(400)
            return
        self.end_headers()
        if self.command == "GET" and self.path in COPIAS:
            try:
                self.wfile.write(bytes(65536))
            except (ConnectionResetError, BrokenPipeError):
                pass

    do_GET = do_HEAD


def executar(binario, porta, modo, raiz):
    def teste(caso, pasta):
        pasta = raiz / pasta
        pasta.mkdir(exist_ok=True)
        env = dict(os.environ, NUVIO_DADOS=str(pasta), HOME=str(pasta))
        p = subprocess.run(
            [binario, caso, str(modo), str(porta)],
            env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            timeout=30,
        )
        if p.returncode:
            raise RuntimeError(f"{modo}/{caso} ({p.returncode})\n{p.stdout[-2500:]}")
        if caso not in ("salvar", "escolher"):
            linha, = [s for s in p.stdout.splitlines() if s.startswith("VOLTA ")]
            print(linha[6:], flush=True)

    def registro(pasta):
        # Só se ignora o instante de emissão do link, primeiro campo.
        cab, linha = (raiz / pasta / "fontevolta.txt").read_bytes().splitlines()
        instante, dados = linha.split(b"\t", 1)
        if not instante.isdigit() or not dados:
            raise ValueError("registro de retomada inválido")
        return cab, dados

    teste("salvar", "auto")
    teste("escolher", "escolha")
    if registro("auto") != registro("escolha"):
        raise ValueError("o registro passou a distinguir a origem do link")
    teste("normal", "normal")
    teste("continuar", "continuar")
    teste("guardada", "auto")
    teste("manual", "escolha")
    (raiz / "escolha" / "fontevolta.txt").unlink()
    teste("manual_sem_link", "escolha")
    for caso in ("falha", "sonda", "token"):
        teste(caso, caso)
    teste("apos_token", "token")
    for caso in ("travada", "travada_so", "travada_fora", "travada_lista", "travada_politica",
                 "travada_copia", "travada_desligada", "travada_escolhida",
                 "travada_sem_saida", "travada_pacote", "travada_servico",
                 "travada_rotulo", "travada_rotulo_duas", "travada_espelhos", "travada_parcial", "travada_folha",
                 "travada_queda", "travada_queda_lista", "travada_queda_fonte", "travada_queda_fonte_lista",
                 "travada_queda_recusa_lista", "travada_queda_recarrega", "travada_queda_duas", "travada_queda_duas_lista",
                 "travada_queda_pausa", "travada_erro", "travada_erro_desligada", "travada_recarregar_erro",
                 "travada_recarregar_escolhida", "travada_recarregar", "travada_recarregar_lista"):
        teste(caso, caso)


def main():
    if {nome for _, nome in socket.if_nameindex()} != {"lo"}:
        raise RuntimeError("Execute o teste dentro do isolamento de rede")
    print("prioridade,caso,preferencia_manual,aptas_apos,ranking_apos,worker,entregas,url_final_p")
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Sonda) as servidor:
        threading.Thread(target=servidor.serve_forever, daemon=True).start()
        try:
            for modo in (0, 1):
                with tempfile.TemporaryDirectory() as pasta:
                    executar(sys.argv[1], servidor.server_port, modo, Path(pasta))
        finally:
            servidor.shutdown()


if __name__ == "__main__":
    main()
