#!/bin/bash
# A dispensa da sonda depois de tocar (streams.c), do lado de app.c e player.c.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-prova.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir/recorte.inc" <<'PY'
from pathlib import Path
import sys
def funcao(arquivo, assinatura):
    s = Path(arquivo).read_text()
    i = s.index(assinatura + ' {\n')
    return s[i:s.index('\n}\n', i) + 3]
player = Path('src/player.c').read_text()
for f in ('void player_voltar_a_esperar(void)', 'static void fecharSessao(int manter, int trocaFonte)'):
    assert 'player_fonte_largada();' in funcao('src/player.c', f), f
assert 'video_android_destino_esquecer();' in funcao('src/video_android.c', 'int video_recarregar(void)')
Path(sys.argv[1]).write_text('\n'.join([
    funcao('src/player.c', 'void player_fonte_largada(void)'),
    funcao('src/player.c', 'void player_encerrar_fonte(void)'),
    funcao('src/app.c', 'static void registrarFonteVODTocando(void)'),
    funcao('src/app.c', 'static void registrarFalhaVOD(int motivo)')]))
PY
flags=(-std=gnu11 -O1 -g -Wall -Wextra -I"$dir")
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
"${CC:-cc}" "${flags[@]}" -DNV_ANDROID tests/prova_recente.c -o "$dir/t"
"$dir/t"
# Fora do Android a dispensa nao e compilada.
if awk '/^#if NV_PROVA_RECENTE/{d=1} /^#(else|endif)/{d=0} /tocouAgora/&&!d' src/streams.c | grep .; then
  echo "tocouAgora fora de NV_PROVA_RECENTE"; exit 1
fi
