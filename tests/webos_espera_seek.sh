#!/usr/bin/env bash
# Linux, sem TV ou rede. O backend recebe um relogio de 32 bits controlado.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp" <<'PY'
from pathlib import Path
import re,sys
tmp = Path(sys.argv[1])
def pegar(txt,pattern):
    trechos = re.findall(pattern, txt, re.M | re.S)
    assert len(trechos) == 1, (pattern,len(trechos))
    return trechos[0]
acb = Path("tests/video_acb_lg.c").read_text().split("int main(void) {")[0]
assert acb.count('#include "../src/video.c"') == 1
assert acb.count('return relogioTeste ? relogioTeste : SDL_GetTicks();') == 1
acb = acb.replace('#include "../src/video.c"','#include "video.c"')
acb = acb.replace('return relogioTeste ? relogioTeste : SDL_GetTicks();','return relogioTeste;')
(tmp/"suporte.inc").write_text(acb)
app = Path("src/app.c").read_text()
video = Path("src/video.c").read_text()
player = Path("src/player.c").read_text()
vod = pegar(app,r'^static void tentarProximaFonteVOD\(void\) \{.*?^\}')
travada = '\n'.join(pegar(app,r'^static int %s\(void\) \{.*?^\}' % n) for n in ('travadaTemProxima','travadaPedeTroca'))
prazo = pegar(app,r'^#define VOD_FONTE_BUFFER_MS [^\n]+')
pump = pegar(video,r'^  \{ Uint32 pend = bufferandoFimPend;.*?^    \} \}')
qoe = pegar(player,r'^      unsigned agora = SDL_GetTicks\(\), buf = video_bufferando_ms\(\);.*?inicioParada\(agora\);')
parada = pegar(player,r'^static void inicioParada\(Uint32 agora\) \{.*?^\}')
assert 'ms <= VOD_FONTE_BUFFER_MS' in travada and 'motivo = 3;' in vod
assert 'BUFFERANDO_SEEK_FOLGA_MS' in pump and 'medirParada' in qoe
(tmp/"consumidores.inc").write_text(
    prazo+'\n'+travada+'\n'+vod+'\nstatic void bombearFolga(void) {\n'+pump+
    '\n}\n'+parada+'\nstatic void marcarEspera(void) {\n'+qoe+'\n}\n')
PY
read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2)"
flags=()
if [[ ${SANITIZE:-0} = 1 ]]; then
  flags=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie)
fi
cc -std=c11 -D_GNU_SOURCE -DNV_WEBOS_HLS_TEST -O1 -g -ffunction-sections -fdata-sections \
  -I"$tmp" -Isrc -Itests "${flags[@]}" tests/webos_espera_seek.c src/js.c src/linguas.c src/lsregistro.c \
  src/audioinfo.c src/audioescolha.c src/webosver.c src/cacheboost.c src/farolanel.c \
  src/farolerro.c src/fontesonda.c -Wl,--gc-sections -o "$tmp/test" "${sdl[@]}" -ldl -pthread -lm
"$tmp/test"
