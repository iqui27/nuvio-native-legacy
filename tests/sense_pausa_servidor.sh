#!/bin/bash
# O servidor de mentira do Sense da pausa atende no loopback e em mais nenhum
# endereco desta maquina.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 -I - <<'PY'
import socket, subprocess, sys, time, urllib.request
with socket.socket() as s:
    s.bind(("127.0.0.1", 0)); porta = s.getsockname()[1]
p = subprocess.Popen([sys.executable, "-I", "tests/sense_pausa_servidor.py", str(porta)])
def abre(ip):
    try:
        socket.create_connection((ip, porta), 1).close(); return True
    except OSError:
        return False
try:
    for _ in range(50):
        if abre("127.0.0.1"): break
        time.sleep(0.1)
    with urllib.request.urlopen(f"http://127.0.0.1:{porta}/manifest.json", timeout=5) as r:
        assert b"teste.fontes" in r.read()
    if sys.platform.startswith("linux"):   # no macOS dependem de alias no lo0
        assert abre("127.0.0.2") and abre("127.0.0.3")
    # 127.0.0.4 so responde a quem escuta em todas as interfaces (Linux).
    fora = ["127.0.0.4"]
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as u:   # nao envia nada: so le o endereco local
        try:
            u.connect(("192.0.2.1", 9)); fora.append(u.getsockname()[0])
        except OSError: pass
    for ip in fora: assert not abre(ip), f"o servidor de teste atende em {ip}"
finally:
    p.terminate(); p.wait()
print("sense_pausa_servidor: PASS")
PY
