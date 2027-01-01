#include "audioext.h"
#include "fontevolta.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int canal, comVideo = 1, erroFonte, pronto = 1, falhou;
static int marca, tocando, carregando, chamadas, offset;
static int retomarDialogo, esperandoFonte, identidade, atualizacoes;
static int pfSegurando;
static int identidadeValida(void) { return identidade; }
static void atualizarIdentidade(void) { atualizacoes++; }
static FontevoltaAudio salvo;
static int ehCanal(void) { return canal; }
int video_pronto(void) { return pronto; }
int video_falhou(void) { return falhou; }
const char *video_url_atual(void) { return "https://video.invalid/a.mkv"; }
static void alvoStream(char *d, size_t n) { snprintf(d, n, "tt1"); }
const char *sessao_usuario(void) { return "c"; }
int perfis_ativo(void) { return 1; }
int audioext_tem_marca(void) { return marca; }
int audioext_tocando(void) { return tocando; }
int audioext_carregando(void) { return carregando; }
int audioext_pedido(const char *u) { return marca && u && *u; }
const char *audioext_url(void) { return "https://dub.invalid/b.mkv"; }
const char *audioext_cabecalhos(void) { return ""; }
const char *audioext_nome(void) { return "dub"; }
const char *audioext_idioma(void) { return "en"; }
int audioext_faixa(void) { return 1; }
int audioext_offset_ms(void) { return offset; }
int audioext_velocidade(void) { return 0; }
int fontevolta_guardar_audio(const char *a, const char *c, int p, const char *u, const FontevoltaAudio *x) {
  assert(!strcmp(a, "tt1") && !strcmp(c, "c") && p == 1 && u[0]);
  chamadas++; salvo = *x; return 1;
}
#include "f.inc"
int main(void) {
  marca = tocando = 1; offset = 40;
  retomarDialogo = 1; identidade = 1;
  checkpoint(); assert(!chamadas && !atualizacoes);
  retomarDialogo = 0; identidade = 0;
  checkpoint(); assert(!chamadas && atualizacoes == 1);
  identidade = 1; esperandoFonte = 1;
  checkpoint(); assert(!chamadas && atualizacoes == 2);
  esperandoFonte = 0;
  checkpoint(); assert(chamadas == 1 && salvo.tem && salvo.offsetMs == 40);
  // Turned off in the menu: the live session may still be closing.
  marca = 0; lembrarAudioAgora(); assert(chamadas == 2 && !salvo.tem);
  // A donor still opening, a video not ready, a failed one or a channel: untouched.
  marca = 1; tocando = 0; carregando = 1; lembrarAudioAgora();
  carregando = 0; lembrarAudioAgora();
  tocando = 1; pronto = 0; lembrarAudioAgora(); pronto = 1;
  falhou = 1; lembrarAudioAgora(); falhou = 0;
  erroFonte = 1; lembrarAudioAgora(); erroFonte = 0;
  canal = 1; lembrarAudioAgora(); canal = 0;
  comVideo = 0; lembrarAudioAgora(); comVideo = 1;
  assert(chamadas == 2);
  puts("player_audio_lembrar: ok");
  return 0;
}
