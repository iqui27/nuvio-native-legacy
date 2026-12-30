#!/bin/bash
# Cola de sessao do AutoSync (legsync.c) com referencia embutida real.
#   bash tests/legsync.sh    SANITIZE=1 (ASan/UBSan) ou SANITIZE=thread
set -euo pipefail
cd "$(dirname "$0")/.."
T=${TMPDIR:-/tmp}; FX="$T/nv-legref-fx"
bash tests/legref_fixtures.sh "$FX"
# Referência sem flag forced, mas só três eventos (como a faixa 7 da TCL).
python3 - "$FX" <<'PYFX'
from pathlib import Path
import sys
p = Path(sys.argv[1])
# So PGS: preserva EBML/Tracks reais, troca apenas o CodecID (nao decodifica imagem).
(p / 'pgs.mkv').write_bytes((p / 'ff.mkv').read_bytes().replace(b'S_TEXT/UTF8', b'S_HDMV/PGS\0'))
(p / 'sparse.srt').write_text('\n\n'.join((p / 'emb.srt').read_text().split('\n\n')[:3]) + '\n')
PYFX
mkvmerge -q -o "$FX/sparse.mkv" "$FX/video.mkv" --language 0:eng "$FX/sparse.srt"
D=$(mktemp -d "$T/nv-legsync.XXXXXX"); trap 'rm -rf "$D"' EXIT
flags=(-O1 -g)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
elif [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
# LS_RITMO=0: sem o teto de 8 Ranges/s (o teste le do disco).
if [ "${TPK_SILENCIOSO:-0}" = 1 ]; then
  flags+=(-DNV_TPK -DNV_ASSPERF_TESTE src/legauto.c src/linguas.c)
fi
cc "${flags[@]}" -DLS_RITMO=0 -Isrc -Itests -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wall -Wextra src/legsync.c src/legsyncui.c src/legenda2.c src/legref.c src/autosync.c src/legenda.c src/asssinais.c \
  src/assrender.c tests/legsync.c src/assperf.c src/asspeso.c src/assfios.c -pthread -lm -o "$D/t"
if [ "${TPK_SILENCIOSO:-0}" = 1 ]; then
  "$D/t" "$FX"
  exit
fi
if [ "${LEGREF_SESSION:-0}" = 1 ]; then
  LEGREF_SESSION=1 "$D/t" "$FX"
  exit
fi
"$D/t" "$FX"
LEGREF_SESSION=1 "$D/t" "$FX"

if [ -z "${TCL_CASO:-}" ] && [ -z "${AUTOSYNC_PGS:-}" ]; then
  for caso in 1 2 3; do TCL_CASO=$caso "$D/t" "$FX"; done
fi
