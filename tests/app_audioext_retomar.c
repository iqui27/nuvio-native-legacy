// Retomar do Continuar assistindo com o audio de outra fonte (#871 S7): a
// tocarFonteGuardada real de src/app.c (extraida pelo .sh para guardada.c)
// marca de novo o audio guardado na entrada (fontevolta_audio) para o alvo da
// fonte, com a mesma sincronia, ANTES de a fonte abrir; sem audio guardado, ou
// quando a fonte guardada nao toca, o audioext nao e tocado.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL_stdinc.h>
#include "streams.h"
#include "fontevolta.h"
#include "audioext.h"

static int aguardandoFonte, preparoEspera, voltaAtiva, guardadaTocando;
static Stream voltaFonte;
static Uint32 voltaDesde;

static int temAudio, pegou = 1, chamadasAlvo, chamadasRetomar, fonteAberta, ordemErrada;
static char alvoMarcado[64], urlFonte[256];
static FontevoltaAudio guardado, recebido;

Uint32 SDL_GetTicks(void) { return 4242; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_link_reusar(void) { return 0; }
const char *player_id_canal(void) { return ""; }
int player_aberto(void) { return 0; }
int fontevolta_toca_guardada(int manual, int canal, int aberto) { return !manual && !canal && !aberto; }
static void alvoPlayer(char *alvo, size_t tam) { snprintf(alvo, tam, "tt0871007:2:5"); }
const char *sessao_usuario(void) { return "conta"; }
int perfis_ativo(void) { return 3; }
int fontevolta_pegar(const char *alvo, const char *conta, int perfil, Uint32 agora, Stream *s) {
  assert(!strcmp(alvo, "tt0871007:2:5") && !strcmp(conta, "conta") && perfil == 3 && agora == 4242);
  if (!pegou) return 0;
  memset(s, 0, sizeof *s);
  snprintf(s->url, sizeof s->url, "https://video.invalid/guardada.mkv");
  return 1;
}
int stream_filtro_permite(const Stream *s) { (void)s; return 1; }
long fontesmortas_idade(const Stream *s) { (void)s; return -1; }
void fontevolta_esquecer_alvo(const char *a, const char *c, int p, const char *r) { (void)a; (void)c; (void)p; (void)r; assert(0); }
int servidores_tem(const char *id, const char *tipo) { (void)id; (void)tipo; return 0; }
void marco(const char *n) { (void)n; }
int fontevolta_audio(const char *alvo, const char *conta, int perfil, FontevoltaAudio *out) {
  assert(!strcmp(alvo, "tt0871007:2:5") && !strcmp(conta, "conta") && perfil == 3);
  if (!temAudio) return 0;
  *out = guardado;
  return 1;
}
void audioext_alvo(const char *alvo) {
  chamadasAlvo++;
  if (fonteAberta || chamadasRetomar) ordemErrada = 1;
  snprintf(alvoMarcado, sizeof alvoMarcado, "%s", alvo);
}
void audioext_retomar(const char *url, const char *cab, const char *nome, const char *idioma,
                      int faixa, int offsetMs, int velocidadePpm) {
  chamadasRetomar++;
  if (fonteAberta || !chamadasAlvo) ordemErrada = 1;
  memset(&recebido, 0, sizeof recebido);
  recebido.tem = 1;
  snprintf(recebido.url, sizeof recebido.url, "%s", url);
  snprintf(recebido.cabecalhos, sizeof recebido.cabecalhos, "%s", cab);
  snprintf(recebido.nome, sizeof recebido.nome, "%s", nome);
  snprintf(recebido.idioma, sizeof recebido.idioma, "%s", idioma);
  recebido.faixa = faixa; recebido.offsetMs = offsetMs; recebido.velocidadePpm = velocidadePpm;
}
void stream_definir_atual(int i) { assert(i == -1); }
#ifdef NV_TPK
void tbburn_fonte_guardada(const char *url, const char *hash, const char *arquivo, uint64_t bytes) {
  (void)url; (void)hash; (void)arquivo; (void)bytes;
}
#endif
void video_definir_dv(int dv) { (void)dv; }
void video_definir_cabecalhos(const char *c) { (void)c; }
void video_definir_mp4(int m) { (void)m; }
int stream_e_mp4(const Stream *s) { (void)s; return 0; }
static void definirFonteVOD(const char *url) { fonteAberta++; snprintf(urlFonte, sizeof urlFonte, "%s", url); }
void fontevolta_conferir_fonte(const Stream *s) { (void)s; }

#include "guardada.c"

static void zerar(void) {
  chamadasAlvo = chamadasRetomar = fonteAberta = ordemErrada = 0;
  alvoMarcado[0] = urlFonte[0] = 0;
  memset(&recebido, 0, sizeof recebido);
}

int main(void) {
  guardado.tem = 1;
  snprintf(guardado.url, sizeof guardado.url, "https://dub.invalid/outra.mkv");
  snprintf(guardado.cabecalhos, sizeof guardado.cabecalhos, "Referer: https://addon.invalid/");
  snprintf(guardado.nome, sizeof guardado.nome, "TB Store PL");
  snprintf(guardado.idioma, sizeof guardado.idioma, "pl");
  guardado.faixa = 2; guardado.offsetMs = -1500; guardado.velocidadePpm = 42708;

  // 1. Saved source WITH another source's audio: re-marked with the same sync, before the source opens.
  temAudio = 1; zerar(); aguardandoFonte = 1;
  assert(tocarFonteGuardada(1) == 1);
  assert(fonteAberta == 1 && !strcmp(urlFonte, "https://video.invalid/guardada.mkv"));
  assert(chamadasAlvo == 1 && !strcmp(alvoMarcado, "tt0871007:2:5"));
  assert(chamadasRetomar == 1 && !ordemErrada);
  assert(!strcmp(recebido.url, guardado.url) && !strcmp(recebido.cabecalhos, guardado.cabecalhos));
  assert(!strcmp(recebido.nome, guardado.nome) && !strcmp(recebido.idioma, guardado.idioma));
  assert(recebido.faixa == 2 && recebido.offsetMs == -1500 && recebido.velocidadePpm == 42708);
  assert(voltaAtiva == 1 && voltaDesde == 4242 && !aguardandoFonte && !preparoEspera);

  // 2. Saved source with its own audio: audioext untouched.
  temAudio = 0; zerar();
  assert(tocarFonteGuardada(0) == 1 && fonteAberta == 1);
  assert(chamadasAlvo == 0 && chamadasRetomar == 0);

  // 3. No saved source: nothing opens and the audio is not re-marked.
  temAudio = 1; pegou = 0; zerar();
  assert(tocarFonteGuardada(1) == 0);
  assert(fonteAberta == 0 && chamadasAlvo == 0 && chamadasRetomar == 0);

  puts("app_audioext_retomar: Retomar re-marks the other source's audio (same sync) before opening; none when absent");
  return 0;
}
