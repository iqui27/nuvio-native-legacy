#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/player.c"

#ifdef NV_ANDROID
int video_mudo(void) { return 0; }
int video_quadro_visto(void) { return 0; }
int video_tocar_retomada(const char *u, double s, double pct) { (void)u; (void)s; (void)pct; return 0; }
int video_superficie_estavel(void) { return 1; }
int video_retomada_inicial_estado(void) { return 0; }
void extplayer_atualizar_apps(void) {}
int extplayer_n_apps(void) { return 0; }
int extplayer_tentar(const char *u, const char *t, int a, void (*i)(const char *), void (*s)(void)) {
  (void)u; (void)t; (void)a; (void)i; (void)s; return 0;
}
int extplayer_forcar(const char *u, const char *t, const char *c, void (*i)(const char *), void (*s)(void)) {
  (void)u; (void)t; (void)c; (void)i; (void)s; return 0;
}
#endif

static char wrap_erro[256] = "";
static char wrap_debrid[128] = "";
static int wrap_sem_plano = 0;
static int wrap_proxima = -1;

const char *__wrap_video_erro_texto(void) { return wrap_erro; }
int __wrap_debrid_recusa(char *dst, unsigned n) {
  if (!wrap_debrid[0]) return 0;
  snprintf(dst, n, "%s", wrap_debrid);
  return 1;
}
int __wrap_debrid_sem_plano(void) { return wrap_sem_plano; }
int __wrap_stream_proxima_vod(int atual) { (void)atual; return wrap_proxima; }

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  player_evento(&e);
}

int main(void) {
  char dir[] = "/tmp/nv-erro-unif-XXXXXX";
  assert(mkdtemp(dir) != NULL);
  setenv("NUVIO_DADOS", dir, 1);
  ajustes_dir(dir);
  ajustes_iniciar();

  CatItem c = {0};
  strcpy(c.imdb, "tt77889900");
  strcpy(c.tipo, "movie");
  strcpy(c.titulo, "Unified Error Fixture");
  cat_definir(&c, 1);

  AddonRemoto aio[1] = {{ .nome = "AIOStreams", .url = "https://example.invalid/manifest.json", .ativo = 1 }};
  addons_definir_lista(aio, 1);
  Stream st[3] = {0};
  snprintf(st[0].url, sizeof st[0].url, "https://cdn.invalid/0.mkv"); st[0].altura = 2160;
  snprintf(st[1].url, sizeof st[1].url, "https://cdn.invalid/1.mkv"); st[1].altura = 1080;
  snprintf(st[2].url, sizeof st[2].url, "https://cdn.invalid/2.mkv"); st[2].altura = 720;
  stream_definir_lista(st, 3);
  stream_definir_atual(0);

  // 1. Suppress competing addonguia_falha when player_fonte_falhou() is active
  player_abrir(0, NULL);
  snprintf(wrap_debrid, sizeof wrap_debrid, "TorBox 403");
  wrap_erro[0] = 0;
  wrap_proxima = 1;
  player_erro_fonte();
  assert(player_fonte_falhou() == 1);
  assert((strstr(erroTitulo, "TorBox 403") != NULL || strstr(erroDica, "TorBox 403") != NULL) &&
         "debrid refusal must surface in unified error modal");
  assert(erroTemProxima() == 1);
  assert(!strcmp(erroBotaoChave(0), "Próxima fonte"));
  assert(!strcmp(erroBotaoChave(erroBotoesN() - 2), "Fontes") && erroBotaoIcone(erroBotoesN() - 2) != NULL);
  assert(!strcmp(erroBotaoChave(erroBotoesN() - 1), "Nuvio Sense") && erroBotaoIcone(erroBotoesN() - 1) != NULL);
  assert(erroLargura() == 840.0f);
  assert(addonguia_aberto() == 0);

  // 2. player_erro_fonte_motivo preserves erroFarolAcao
  wrap_debrid[0] = 0;
  snprintf(wrap_erro, sizeof wrap_erro, "40403 server error:40403");
  player_erro_fonte_motivo("Titulo custom", NULL);
  assert(erroFarolAcao != FAROL_A_NENHUMA && "player_erro_fonte_motivo must preserve erroFarolAcao");
  assert(!strcmp(erroTitulo, "Titulo custom"));
  assert(erroDica[0] != 0);

  // No duplicate "Tentar proxima fonte" if erroFarolAcao already is FAROL_A_PROXIMA_FONTE
  if (erroFarolAcao == FAROL_A_PROXIMA_FONTE) {
    assert(erroTemProxima() == 0);
    assert(erroBotoesN() == 3);
  }

  // 3. Real decoder / connection error text translated cleanly without leaking URLs
  wrap_proxima = -1;
  snprintf(wrap_erro, sizeof wrap_erro, "HTTP 502 bad gateway https://secret-debrid.invalid/key=123");
  player_abrir(0, NULL);
  player_erro_fonte();
  assert(strstr(erroTitulo, "502") != NULL || strstr(erroTitulo, "recus") != NULL || strstr(erroTitulo, "refused") != NULL);
  assert(strstr(erroTitulo, "secret-debrid") == NULL && strstr(erroDica, "secret-debrid") == NULL);

  // 4. Canonical P6a trio: Proxima fonte / Fontes / Nuvio Sense + M11a alpha > 50% OK gate + Back exit
  wrap_erro[0] = 0;
  wrap_debrid[0] = 0;
  wrap_proxima = 1;
  player_abrir(0, NULL);
  player_erro_fonte();
  erroFarolAcao = FAROL_A_NENHUMA;
  assert(erroBotoesN() == 3);
  assert(!strcmp(erroBotaoChave(0), "Próxima fonte") && !strcmp(erroBotaoIcone(0), "pl_skip-forward"));
  assert(!strcmp(erroBotaoChave(1), "Fontes") && !strcmp(erroBotaoIcone(1), "pl_layers"));
  assert(!strcmp(erroBotaoChave(2), "Nuvio Sense") && !strcmp(erroBotaoIcone(2), "aj_sparkles"));
  // M11a: OK bloqueado enquanto alpha <= 50%
  erroAnimAtivo = 1;
  erroAnim = 0.25f;
  tecla(SDLK_RIGHT); // foca "Fontes"
  tecla(SDLK_RIGHT); // foca "Nuvio Sense"
  tecla(SDLK_RETURN);
  assert(player_pediu_sense() == 0 && "OK must be blocked while M11a alpha <= 50%");
  // M11a: OK liberado quando alpha > 50%
  erroAnim = 0.85f;
  tecla(SDLK_RETURN);
  assert(player_pediu_sense() == 1 && "Nuvio Sense button must trigger Palco Sense (M6b)");
  tecla(SDLK_ESCAPE);
#ifdef NV_ANDROID
  assert(player_pediu_fontes() == 1);
#else
  assert(player_quer_sair() == 1);
#endif
  player_encerrar();

  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
  if (system(cmd) != 0) {}
  puts("player_erro_unificado_unit: ALL PASS");
  return 0;
}
