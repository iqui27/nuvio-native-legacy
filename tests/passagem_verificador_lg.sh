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
def f(nome):
    return re.search(r"^(?:static )?\w+ "+nome+r"\([^;\n]*\) \{\n.*?^\}",src,re.M|re.S)[0]
qoe = re.search(r"^    if \(inicioPlay\.ativo && !inicioPlay\.quadro && !inicioPlay\.falha &&.*?^    \}", src, re.M|re.S)[0]
assert "playinicio_imagem(" in qoe and "playhistorico_quadro(" in qoe
path=r'''
#include "playinicio.h"
static PlayInicio inicioPlay;
static int durFonteForaCache, durFonteManter, pedProximaFonte, durDivDialogo, retomarDialogo;
static int scrubbing, esperandoFonte, erroFonte, retomadaAplicada=1, duracaoReal=1, historico;
static int fontePrincipal(void) { return 1; }
static void playhistorico_quadro(unsigned t) { (void)t; historico++; }
''' + f("sinalImagemPlay") + '\n' + f("player_inicio_conferencia") + '\n' + f("buscaEmVoo") + '''
static void verificarQuadro(void) {
''' + qoe + r'''
}
static void recusar(void) {
  for (int i=0;i<=NV_SEEK_MAX;i++) {
    eventoPayload("{\"errorCode\":700,\"errorText\":\"seek Failure\"}",sessao);
    if(i==NV_SEEK_MAX) break;
    assert(seekRetryEm);
    relogioTeste=seekRetryEm;
    seekRetryEm=0;
    seekAgora(seekAlvo);
  }
  assert(video_seek_desistiu() && !seekEnvEm && !seekRetryEm);
  eventoPayload("{\"currentTime\":125000}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":125200}",sessao);
  reconProgresso();
  assert(video_webos_avancou() && video_fonte_tocou() && reconIniciou);
}
static void iniciarAvaliacao(void) {
  historico=0;
  playinicio_abrir(&inicioPlay,SDL_GetTicks(),1,1);
  playinicio_carga(&inicioPlay,SDL_GetTicks());
  player_inicio_conferencia(1);
}
static void reterQuadro(void) {
  abrirRetomada(0);
  iniciarAvaliacao();
  eventoPayload("{\"loadCompleted\":{},\"playing\":{},\"duration\":1200000}",sessao);
  eventoPayload("{\"currentTime\":120000}",sessao);
  eventoPayload("{\"currentTime\":120200}",sessao);
  verificarQuadro();
  assert(video_webos_avancou() && inicioPlay.sinal && !inicioPlay.quadro && !historico);
}
static void validarRecusa(void) {
  relogioTeste=19001;
  int n=0;
  procurarLonge();
  iniciarAvaliacao();
  recusar();
  verificarQuadro();
  player_inicio_conferencia(0);
  verificarQuadro();
  if(inicioPlay.sinal || inicioPlay.quadro || historico) {
     fprintf(stderr,"VERIF erro: recusa 700 sem sinal anterior premiou quadro e historico\n");
     n++;
  }
  reterQuadro();
  video_buscar(500);
  enviarSeekPendente(seekEm);
  recusar();
  player_inicio_conferencia(0);
  verificarQuadro();
  if(inicioPlay.sinal || inicioPlay.quadro || historico) {
     fprintf(stderr,"VERIF erro: sinal retido antes da recusa 700 liberou quadro e historico\n");
     n++;
  }
  pthread_mutex_lock(&travaAmostra);
  cronNovoPonto(800);
  pthread_mutex_unlock(&travaAmostra);
  eventoPayload("{\"currentTime\":125400}",sessao);
  eventoPayload("{\"currentTime\":125600}",sessao);
  if(video_webos_avancou()) {
     fprintf(stderr,"VERIF erro: cronNovoPonto reutilizou a recusa previa\n");
     n++;
  }
  reterQuadro();
  video_buscar(500.0);
  player_inicio_conferencia(0);
  verificarQuadro();
  if(inicioPlay.sinal || inicioPlay.quadro || historico) {
     fprintf(stderr,"VERIF erro: aprovacao no meio de uma busca publicou sinal anterior\n");
     n++;
  }
  reterQuadro();
  assert(!video_seek_desistiu());
  unsigned t=inicioPlay.sinalEm;
  player_inicio_conferencia(0);
  verificarQuadro();
  assert(inicioPlay.quadro && historico==1 && inicioPlay.sinalEm==t);
  verificarQuadro();
  assert(historico==1);
  printf("VERIF n=5 erros=%d\n",n);
  fflush(stdout);
  assert(!n);
}
'''
prog=prog.replace('#include "../src/video.c"','#include "video.c"')
prog=prog.replace('int main(void) {',path+'\nint main(void) {')
prog=prog.replace("  testarRetomada();","  validarRecusa();\n  return 0;")
(tmp/'ponte.c').write_text(prog)
PY
read -r -a sdl_flags <<< "$(pkg-config --cflags --libs sdl2)"
cc -std=c11 -D_GNU_SOURCE -O1 -g -ffunction-sections -fdata-sections -Isrc -Itests \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie \
    "$temp/ponte.c" src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c src/audioescolha.c src/webosver.c src/cacheboost.c src/farolanel.c src/farolerro.c src/fontesonda.c \
    -Wl,--gc-sections -o "$temp/test" "${sdl_flags[@]}" -ldl -pthread -lm
"$temp/test"
