// Quando o app esquece e quando prolonga a prova de que a fonte acabou de tocar.
// Executa as funcoes reais de app.c e player.c, recortadas pelo .sh.
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned Uint32;
typedef int PlayMotivo;
static Uint32 agora = 10000;
static int esqueceu, destino, renovou_, indiceRenovado, tocou, provou = 1, tocando = 1, falhou, saindo, retido, fechou, comVideo = 1;
static unsigned bufferando;
static double dur = 5400;
static int provaLimpa;
static Uint32 SDL_GetTicks(void) { return agora; }
static int player_quer_sair(void) { return saindo; }
static int video_falhou(void) { return falhou; }
static int fonteProvouTocar(void) { return provou; }
static double video_duracao(void) { return dur; }
static int video_tocando(void) { return tocando; }
static unsigned video_bufferando_ms(void) { return bufferando; }
static int stream_atual(void) { return 3; }
static void stream_vod_tocou(int i) { assert(i == 3); tocou++; }
static void stream_prova_renovar(int i) { renovou_++; indiceRenovado = i; }
static void stream_prova_esquecer(void) { esqueceu++; }
static void video_android_destino_esquecer(void) { destino++; }
enum { VTR_TOCOU = 1 };
static int vtregTrocou(void) { return 0; }
static void vtregenvio_resultado(int r, int t) { (void)r; (void)t; }
static int video_erro_decoder_codigo(void) { return 0; }
static int video_fonte_tocou(void) { return 1; }
static void vtregenvio_falha(int m, int t, int d, int tr) { (void)m; (void)t; (void)d; (void)tr; }
static void player_inicio_motivo(PlayMotivo m) { (void)m; }
static void player_inicio_falha(void) {}
static void player_descartar_retido(void) { fechou++; }
static void fecharSessao(int m, int t) { assert(!m && t); fechou++; }
#include "recorte.inc"

int main(void) {
  // Clipe de aviso: nem prova, nem renovacao.
  dur = 30; registrarFonteVODTocando(); agora += 60000; registrarFonteVODTocando();
  assert(!tocou && !renovou_ && !provaLimpa);
  // O titulo: prova uma vez e prolonga a cada 5 s enquanto anda.
  dur = 5400; registrarFonteVODTocando(); assert(tocou == 1 && provaLimpa);
  for (int q = 0; q < 300 * 60; q++) { agora += 16; registrarFonteVODTocando(); }
  assert(tocou == 1 && renovou_ >= 55 && renovou_ <= 60 && indiceRenovado == 3);
  // Pausa, espera, erro e saida nao prolongam.
  int antes = renovou_;
  tocando = 0; agora += 60000; registrarFonteVODTocando(); tocando = 1;
  bufferando = 1; agora += 60000; registrarFonteVODTocando(); bufferando = 0;
  falhou = 1; registrarFonteVODTocando(); falhou = 0;
  saindo = 1; registrarFonteVODTocando(); saindo = 0;
  assert(renovou_ == antes);
  // Todo motivo decidido no C esquece a prova e o destino: erro, prazo, travada, lenta.
  for (int m = 1; m <= 4; m++) { registrarFalhaVOD(m); assert(esqueceu == m && destino == m); }
  // Trocar de fonte tambem, com o player aberto ou retido.
  player_encerrar_fonte(); retido = 1; player_encerrar_fonte();
  assert(esqueceu == 6 && destino == 6 && fechou == 2);
  // Escolher a fonte antes de qualquer video abrir nao larga nada.
  retido = comVideo = 0; player_encerrar_fonte();
  assert(esqueceu == 6 && destino == 6 && fechou == 3);
  puts("prova_recente: PASS");
  return 0;
}
