#!/usr/bin/env python3
"""Compara GETs Range em HTTPS local com um único cliente curl e um Caddy."""
import argparse
import csv
import json
import os
from pathlib import Path
import re
import socket
import subprocess
import tempfile
import time

from conferir import COLUNAS, FASES, PROTOCOLOS, TAMANHOS, agenda, intervalo, resumir


OPCAO = {"1.1": "--http1.1", "2": "--http2-prior-knowledge", "3": "--http3-only"}
CAMPOS = ("http_version", "response_code", "size_download", "num_connects",
          "conn_id", "ssl_verify_result", "num_redirects", "time_starttransfer", "time_total")
FORMATO = " ".join("%{" + campo + "}" for campo in CAMPOS) + r"\n"


def milissegundos(texto):
    if not re.fullmatch(r"[0-8]\.[0-9]{6}", texto):
        raise ValueError("tempo do curl inválido")
    us = int(texto.replace(".", ""))
    return f"{us // 1000}.{us % 1000:03d}"


def validar_cabecalho(bruto, versao, faixa, tamanho):
    linhas = bruto.splitlines()
    if not linhas or linhas[0].split()[:2] != [b"HTTP/" + versao.encode(), b"206"]:
        raise ValueError("resposta ou protocolo incorreto")
    campos = {}
    for linha in linhas[1:]:
        if not linha:
            continue
        nome, sep, valor = linha.partition(b":")
        if not sep:
            raise ValueError("respostas múltiplas ou cabeçalho incompleto")
        campos.setdefault(nome.lower(), []).append(valor.strip())
    inicio, fim, total = faixa
    if campos.get(b"content-range") != [f"bytes {inicio}-{fim}/{total}".encode()]:
        raise ValueError("Content-Range ausente, ambíguo ou incorreto")
    if campos.get(b"content-length") != [str(tamanho).encode()]:
        raise ValueError("Content-Length ausente, ambíguo ou incorreto")
    if campos.get(b"content-encoding", [b"identity"]) != [b"identity"]:
        raise ValueError("a origem aplicou codificação de conteúdo")


def validar_trio(pasta, saida, bloco, ordem, versao, tamanho):
    """O identificador de conexão vale apenas dentro deste processo do curl."""
    linhas = saida.splitlines()
    if len(linhas) != len(FASES):
        raise ValueError("trio incompleto ou com respostas extras")
    registros = []
    for fase, linha in zip(FASES, linhas, strict=True):
        campos = dict(zip(CAMPOS, linha.split(), strict=True))
        inicial = int(fase == "frio")
        if (campos["http_version"] != versao or campos["response_code"] != "206" or
                campos["ssl_verify_result"] != "0" or campos["num_redirects"] != "0" or
                campos["size_download"] != str(tamanho)):
            raise ValueError("falha de protocolo, validação TLS, status ou tamanho")
        cid = campos["conn_id"]
        if not re.fullmatch(r"[0-9]+", cid) or campos["num_connects"] != str(inicial):
            raise ValueError("contagem de conexões inválida")
        if inicial:
            original = cid
        elif cid != original:
            raise ValueError("a conexão mudou durante o reuso")
        faixa = intervalo(tamanho, fase)
        validar_cabecalho((pasta / (fase + ".hdr")).read_bytes(), versao, faixa, tamanho)
        esperado = (b"C" if fase == "seguinte" else b"B") * tamanho
        if (pasta / (fase + ".bin")).read_bytes() != esperado:
            raise ValueError("conteúdo da faixa incorreto")
        valores = (bloco, ordem, versao, campos["http_version"], fase, *faixa, 206, tamanho,
                   1, inicial, 1 - inicial, milissegundos(campos["time_starttransfer"]),
                   milissegundos(campos["time_total"]))
        registros.append(dict(zip(COLUNAS, map(str, valores), strict=True)))
    return registros


def comando(pasta, porta, versao, tamanho):
    raiz = pasta / "data/caddy/pki/authorities/local/root.crt"
    argumentos = ["curl", "-q", "--fail-early"]
    for fase in FASES:
        if fase != "frio":
            argumentos.append("--next")
        inicio, fim, _ = intervalo(tamanho, fase)
        argumentos += [
            "--silent", "--noproxy", "*", "--proto", "=https", "--max-time", "8",
            "--connect-timeout", "3", "--tlsv1.3", "--tls-max", "1.3", "--no-sessionid",
            "--cacert", str(raiz), OPCAO[versao], "--header", "Accept-Encoding: identity",
            "--range", f"{inicio}-{fim}", "--dump-header", str(pasta / (fase + ".hdr")),
            "--output", str(pasta / (fase + ".bin")), "--write-out", FORMATO,
            f"https://127.0.0.1:{porta}/corpo-{tamanho}.bin",
        ]
    return argumentos


def trio(pasta, env, porta, bloco, ordem, versao, tamanho):
    for fase in FASES:
        for sufixo in (".bin", ".hdr"):
            (pasta / (fase + sufixo)).unlink(missing_ok=True)
    resposta = subprocess.run(comando(pasta, porta, versao, tamanho), env=env,
                              stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                              text=True, timeout=27)
    if resposta.returncode:
        raise RuntimeError(f"HTTP/{versao}, bloco {bloco}, curl retornou {resposta.returncode}")
    return validar_trio(pasta, resposta.stdout, bloco, ordem, versao, tamanho)


def porta_local():
    for _ in range(20):
        with socket.socket() as tcp, socket.socket(type=socket.SOCK_DGRAM) as udp:
            tcp.bind(("127.0.0.1", 0))
            porta = tcp.getsockname()[1]
            try:
                udp.bind(("127.0.0.1", porta))
            except OSError:
                continue
            return porta
    raise RuntimeError("porta de loopback indisponível para TCP e UDP")


def medir(pasta):
    env = {"PATH": os.environ["PATH"], "HOME": str(pasta), "TMPDIR": str(pasta),
           "XDG_DATA_HOME": str(pasta / "data"), "XDG_CONFIG_HOME": str(pasta / "config")}
    if "LD_LIBRARY_PATH" in os.environ:
        env["LD_LIBRARY_PATH"] = os.environ["LD_LIBRARY_PATH"]
    versao = subprocess.check_output(["curl", "-q", "--version"], text=True, env=env)
    if not {"HTTP2", "HTTP3"}.issubset(versao.split()):
        raise RuntimeError("o mesmo curl precisa ter HTTP2 e HTTP3")
    porta = porta_local()
    site = pasta / "site"
    site.mkdir()
    for tamanho in TAMANHOS:
        (site / f"corpo-{tamanho}.bin").write_bytes(b"A"*tamanho + b"B"*tamanho + b"C"*tamanho)
    config = pasta / "Caddyfile"
    config.write_text(f"""{{
    admin off
    skip_install_trust
    auto_https disable_redirects
    servers {{
        protocols h1 h2 h3
    }}
}}
https://127.0.0.1:{porta} {{
    bind 127.0.0.1
    tls internal
    file_server
}}
""", encoding="ascii")
    with subprocess.Popen(["caddy", "run", "--config", str(config), "--adapter", "caddyfile"],
                          env=env, cwd=site, stdout=subprocess.DEVNULL,
                          stderr=subprocess.DEVNULL) as servidor:
        try:
            limite = time.monotonic() + 8
            while True:
                if servidor.poll() is not None or time.monotonic() >= limite:
                    raise RuntimeError("Caddy não abriu o loopback")
                try:
                    with socket.create_connection(("127.0.0.1", porta), timeout=0.25):
                        break
                except OSError:
                    time.sleep(0.05)
            # Uma rodada de preparação fora da amostra. Cada trio tem seu próprio processo.
            for protocolo in PROTOCOLOS:
                for tamanho in TAMANHOS:
                    trio(pasta, env, porta, 0, 0, protocolo, tamanho)
            linhas = []
            for caso in agenda():
                linhas.extend(trio(pasta, env, porta, *caso))
            return linhas
        finally:
            servidor.terminate()
            try:
                servidor.wait(timeout=4)
            except subprocess.TimeoutExpired:
                servidor.kill()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("saida", type=Path, help="diretório novo para CSV e resumo")
    saida = parser.parse_args().saida
    if saida.exists():
        parser.error("a pasta de saída já existe")
    with tempfile.TemporaryDirectory(prefix="play-transport-") as tmp:
        linhas = medir(Path(tmp))
    resumo = resumir(linhas)
    saida.mkdir(mode=0o700)
    with (saida / "amostras.csv").open("x", encoding="utf-8", newline="") as f:
        escritor = csv.DictWriter(f, fieldnames=COLUNAS, lineterminator="\n")
        escritor.writeheader()
        escritor.writerows(linhas)
    (saida / "resumo.json").write_text(json.dumps(resumo, indent=2) + "\n", encoding="utf-8")
    print(f"OK, {len(linhas)} GETs validados")


if __name__ == "__main__":
    main()
