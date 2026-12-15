#!/usr/bin/env bash
# Suite de integracao headless GLES2 1920x1080: Perfis 8/8 + Avatares v1 + Studio.
# Uso:
#   bash tests/perfis8_integracao.sh [dir-saida]
#   SANITIZE=1 bash tests/perfis8_integracao.sh [dir-saida]
set -euo pipefail
cd "$(dirname "$0")/.."

saida="${1:-${P8_SHOT_DIR:-/tmp/p8-onda2-shots}}"
mkdir -p "$saida"
saida=$(cd "$saida" && pwd)

tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-p8-integ.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/shots"

LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}" \
FAROL_SHOT_FONTE=tests/perfis8_integracao.c \
  bash tests/farol_shot.sh "$tmp/shots" | tee "$tmp/log"

python3 -I - "$tmp/log" "$tmp/shots" "$saida" <<'PY'
import struct
import sys
from pathlib import Path

log_path, src_dir, dst_dir = map(Path, sys.argv[1:])
log = log_path.read_text(encoding="utf-8")
assert "perfis8_integracao: 9/9 capturas e invariantes PASS" in log, "log nao confirmou PASS"

esperados = [
    "01-p8-cheio-foco0-cinema.png",
    "02-p8-foco1-pin-sem-cinema.png",
    "03-p8-gerenciar-foco.png",
    "04-p8-modal-pin-sem-cinema.png",
    "05-p8-transicao-home-mid.png",
    "06-p8-reduzido.png",
    "07-p8-lista-7-fallback.png",
    "08-studio-padrao.png",
    "09-studio-touca-desabilita-cor.png",
]

total_bytes = 0
for nome in esperados:
    arq = src_dir / nome
    assert arq.is_file(), f"captura ausente: {nome}"
    dados = arq.read_bytes()
    assert dados[:8] == b"\x89PNG\r\n\x1a\n" and dados[12:16] == b"IHDR", f"PNG invalido: {nome}"
    w, h = struct.unpack(">II", dados[16:24])
    assert (w, h) == (1920, 1080), f"dimensao incorreta em {nome}: {w}x{h}"
    total_bytes += len(dados)
    (dst_dir / nome).write_bytes(dados)
    print(f"OK  {nome:40s} {w}x{h}  {len(dados):9d} bytes")

assert total_bytes < 10 * 1024 * 1024, f"total acima de 10 MB: {total_bytes}"
print(f"perfis8_integracao.sh: 9/9 PNGs 1920x1080 validados em {dst_dir} ({total_bytes / 1048576.0:.2f} MiB)")
PY
