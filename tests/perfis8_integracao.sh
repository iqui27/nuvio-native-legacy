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
FAROL_SHOT_DEFS="-DNV_TOUCH_UI" \
FAROL_SHOT_FONTE=tests/perfis8_integracao.c \
  bash tests/farol_shot.sh "$tmp/shots" | tee "$tmp/log"

python3 -I - "$tmp/log" "$tmp/shots" "$saida" <<'PY'
import struct
import sys
from pathlib import Path

log_path, src_dir, dst_dir = map(Path, sys.argv[1:])
log = log_path.read_text(encoding="utf-8")
assert "perfis8_integracao: 10/10 capturas e invariantes PASS" in log, "log nao confirmou PASS"

esperados = [
    ("01-p8-cheio-foco0-cinema.png", (1920, 1080)),
    ("02-p8-foco1-pin-sem-cinema.png", (1920, 1080)),
    ("03-p8-gerenciar-foco.png", (1920, 1080)),
    ("04-p8-modal-pin-sem-cinema.png", (1920, 1080)),
    ("05-p8-transicao-home-mid.png", (1920, 1080)),
    ("06-p8-reduzido.png", (1920, 1080)),
    ("07-p8-lista-7-fallback.png", (1920, 1080)),
    ("08-studio-padrao.png", (1920, 1080)),
    ("09-studio-touca-desabilita-cor.png", (1920, 1080)),
    ("10-studio-mobile-portrait.png", (1080, 2400)),
]

total_bytes = 0
for nome, dim_esp in esperados:
    arq = src_dir / nome
    assert arq.is_file(), f"captura ausente: {nome}"
    dados = arq.read_bytes()
    assert dados[:8] == b"\x89PNG\r\n\x1a\n" and dados[12:16] == b"IHDR", f"PNG invalido: {nome}"
    w, h = struct.unpack(">II", dados[16:24])
    assert (w, h) == dim_esp, f"dimensao incorreta em {nome}: {w}x{h} (esperado {dim_esp[0]}x{dim_esp[1]})"
    total_bytes += len(dados)
    (dst_dir / nome).write_bytes(dados)
    print(f"OK  {nome:40s} {w}x{h}  {len(dados):9d} bytes")

assert total_bytes < 14 * 1024 * 1024, f"total acima de 14 MB: {total_bytes}"
print(f"perfis8_integracao.sh: 10/10 PNGs (9x 1920x1080 + 1x 1080x2400) validados em {dst_dir} ({total_bytes / 1048576.0:.2f} MiB)")
PY
