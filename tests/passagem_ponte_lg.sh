#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
python3 - "$temp" <<'PY'
import re,sys
from pathlib import Path
src=Path("src/player.c").read_text()
tmp=Path(sys.argv[1])
prog=Path("tests/video_acb_lg.c").read_text()
def func(name):
    return re.search(r"^static void "+name+r"\([^;\n]*\) \{.*?^\}",src,re.M|re.S)[0]
part=src.split('#elif defined(NV_WEBOS) || defined(NV_DESKTOP_MPV)\n')[-1]
assert 'playTime.start' in part[:155]
part=part[:part.index('\n#else\n      retomadaAplicada=1;')]
path='''
static void ialegtrad_invalidar(void) { }
#define playinicio_salto(p) ((void)0)
'''+func('buscarConfirmado')+'\n'+func('buscarPontoSalvo')+'''
static void doPlayer(double retomarSeg, int retomadaNaPreparacao) {
  double retomarFonteSeg = -1.0, retomarPct = 0.0, d = 1800.0;
  int retomadaAplicada = 0;
'''+part+'''
  assert(retomadaAplicada);
}
static void ponte(void) {
  double cap[]={1.01, 2.0, 5.0, 10.0, 10.01, 122.25};
  char payload[80];
  int erros=0;
  for (int i=0; i<6; ++i) {
    abrirRetomada(cap[i]);
    snprintf(payload,sizeof payload,"{\\\"currentTime\\\":%.0f}",(cap[i]+0.20)*1000);
    eventoPayload(payload,sessao);
    eventoPayload("{\\\"loadCompleted\\\":{},\\\"playing\\\":{},\\\"duration\\\":1800000}",sessao);
    doPlayer(cap[i],1);
    enviarSeekPendente(seekEm);
    if (native_seek_calls) {
      fprintf(stderr,"PONTE cap=%.2f seek=%d\\n",cap[i],native_seek_calls);
      ++erros;
    }
  }
  abrirRetomada(5.0);
  eventoPayload("{\\\"loadCompleted\\\":{},\\\"playing\\\":{}}",sessao);
  posSeg=5.0;
  doPlayer(5.0,1);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==5000);
  abrirRetomada(5.0);
  eventoPayload("{\\\"loadCompleted\\\":{},\\\"playing\\\":{}}",sessao);
  doPlayer(5.0,1);
  eventoPayload("{\\\"currentTime\\\":5000}",sessao-1);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==5000);
  abrirRetomada(5.0);
  eventoPayload("{\\\"loadCompleted\\\":{},\\\"playing\\\":{}}",sessao);
  doPlayer(5.0,1);
  assert(seekEm);
  video_buscar(6.0);
  eventoPayload("{\\\"currentTime\\\":5200}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==6000);
  abrirRetomada(5.0);
  eventoPayload("{\\\"loadCompleted\\\":{},\\\"playing\\\":{}}",sessao);
  doPlayer(5.0,1);
  assert(seekEm);
  eventoPayload("{\\\"currentTime\\\":4800}",sessao);
  enviarSeekPendente(seekEm);
  if(native_seek_calls) {
    fprintf(stderr,"PONTE cap=5.00 tardia seek=%d\\n",native_seek_calls);
    ++erros;
  }
  printf("PONTE n=10 erros=%d\\n",erros);
  fflush(stdout);
  assert(!erros);
}
'''
prog=prog.replace('#include "../src/video.c"','#include "video.c"')
prog=prog.replace('int main(void) {',path+'\nint main(void) {')
prog=prog.replace("  testarRetomada();","  ponte();\n  return 0;")
(tmp/'ponte.c').write_text(prog)
PY
read -r -a sdl_flags <<< "$(pkg-config --cflags --libs sdl2)"
cc -std=c11 -D_GNU_SOURCE -O1 -g -ffunction-sections -fdata-sections -Isrc -Itests \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie \
    "$temp/ponte.c" src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c src/audioescolha.c src/webosver.c src/cacheboost.c src/farolanel.c src/farolerro.c src/fontesonda.c \
    -Wl,--gc-sections -o "$temp/test" "${sdl_flags[@]}" -ldl -pthread -lm
"$temp/test"
