/* Fluxo 05 · Onda 2 · Harness headless autossuficiente 1920x1080 (48 estados).
 *
 * Cobre os 7 modulos reais de producao sem rede nem conta real (Xvfb + Mesa GLES2):
 *  - Guia & Doca:        G-01, G-02, G-04, G-07, G-08, G-10, G-11, G-14, G-15
 *  - Live / TS / MN / L: D-05, D-06, D-07, E-04
 *  - Multiview/DVR/Comp: M-01..06, D-01, D-01-confirm, D-02, D-03, D-04a, D-04c
 *  - Esportes / MC:      E-01..03, E-05..08, C-01..08
 *  - VOD & Companion:    V-01, V-05, V-06, V-10, V-13, V-17
 *  - Materiais/Reduzido: G-04-solido, F05-REDUZIDO
 *
 * Compilado em dois objetos pelo tests/f05_shot_all.sh:
 *  1) -DF05_SHOT_APP_HELPER: inclui src/app.c para renderizar o mnDesenhar() real (D-07);
 *  2) principal: inclui perfis.c, guia.c, esportes.c e guiav5ui.c + linka o resto.
 *
 * Uso: f05_shot_all <dir-saida> <dir-art-sintetica>
 *   NUVIO_SHOT_SO=<codigo>  (opcional) gera apenas um estado (ex.: G-01, D-07). */

#ifdef F05_SHOT_APP_HELPER

#include <SDL2/SDL.h>
#include <stdio.h>
#include "player.h"

static int f05_mn_force = 0;
static int f05_player_visivel(void) { return f05_mn_force ? 1 : player_visivel(); }
static int f05_player_minha_noite(void) { return f05_mn_force ? 1 : player_minha_noite(); }
static int f05_player_passivo(void) { return f05_mn_force ? 1 : player_passivo(); }

#define player_visivel f05_player_visivel
#define player_minha_noite f05_player_minha_noite
#define player_passivo f05_player_passivo
static float f05_player_duracao_seg(void) { return f05_mn_force ? 3192.0f : player_duracao_seg(); }
static float f05_player_posicao_seg(void) { return f05_mn_force ? 1872.0f : player_posicao_seg(); }
#define player_duracao_seg f05_player_duracao_seg
#define player_posicao_seg f05_player_posicao_seg
#include "../src/app.c"
#undef player_visivel
#undef player_minha_noite
#undef player_passivo
#undef player_duracao_seg
#undef player_posicao_seg

void f05_shot_render_d07(Uint32 agora) {
  f05_mn_force = 1;
  snprintf(mnTitulo, sizeof mnTitulo, "MobLand");
  snprintf(mnSessId, sizeof mnSessId, "tt31510819");
  mnSessT = 2;
  mnSessE = 4;
  mnSessDurS = 3192;
  mnOfertaT = 2;
  mnOfertaE = 4;
  mnFracao = 1872.0 / 3192.0;   /* 31:12, faltam 22 min (YxTRE) */
  mnOferta = 1;
  mnOfertaFoco = 0;
  mnOfertaFechando = 0;
  mnOfertaDesde = agora > 1000u ? agora - 1000u : 0u;
  mnDesenhar(agora);
  f05_mn_force = 0;
}

#else /* !F05_SHOT_APP_HELPER */

#include <time.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <sys/stat.h>

static time_t shot_agora;
static time_t shot_time(time_t *t) { if (t) *t = shot_agora; return shot_agora; }
#define time shot_time

/* G-10: fonte de EPG baixando (visivel apenas para guia.c). */
#include "../src/epg.h"
static int shot_epg_carregando;
static int shot_epg_casar(const char *chave, const char *id, const char *tvg, const char *nome, int *met) {
  if (shot_epg_carregando) { if (met) *met = 0; return -1; }
  return epg_casar(chave, id, tvg, nome, met);
}
static int shot_epg_fonte_estado(const char *chave) {
  return shot_epg_carregando ? EPG_BAIXANDO : epg_fonte_estado(chave);
}
#define epg_casar shot_epg_casar
#define epg_fonte_estado shot_epg_fonte_estado

/* Worker VOD: nunca abre rede, harness responde via op4_responde(). */
static void *load(void *unused);
static int shot_fio_falso;
static int shot_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*fn)(void *), void *arg) {
  if (fn == load) { shot_fio_falso = 1; memset(t, 0, sizeof *t); return 0; }
  return pthread_create(t, a, fn, arg);
}
static int shot_pthread_detach(pthread_t t) {
  if (shot_fio_falso) { shot_fio_falso = 0; return 0; }
  return pthread_detach(t);
}
#define pthread_create shot_pthread_create
#define pthread_detach shot_pthread_detach

static char *shot_xtream_consultar(const char *s, const char *u, const char *p, const char *r, int to, int *st) {
  (void)s; (void)u; (void)p; (void)r; (void)to;
  if (st) *st = 503;
  return NULL;
}
#define xtream_consultar shot_xtream_consultar

/* Fakes deterministas de fronteira de plataforma (DVR, Companion, Celular LAN). */
#include "dvr.h"
#include "companion.h"
#include "celular.h"
#include "edremoto.h"

static int fk_dvr_sup = 1;
static DvrAgendamento fk_ag[8];
static int fk_nag;
static DvrGravacao fk_gr[8];
static int fk_ngr;
static char fk_dvr_dir[512] = "/tmp";

static int fk_dvr_suportado(char *motivo, size_t n) {
  if (motivo && n) snprintf(motivo, n, "%s", fk_dvr_sup ? "" : "Nesta TV, o webOS não permite gravar em disco nem enviar gravações pela rede.");
  return fk_dvr_sup;
}
static int fk_dvr_listar_agendados(DvrAgendamento *out, int max) {
  int n = fk_nag;
  if (out && max > 0) {
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = fk_ag[i];
  }
  return n;
}
static int fk_dvr_listar_gravacoes(DvrGravacao *out, int max) {
  int n = fk_ngr;
  if (out && max > 0) {
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = fk_gr[i];
  }
  return n;
}
static int fk_dvr_cancelar(const char *canalId, time_t ini) {
  (void)canalId; (void)ini;
  return 1;
}
static int fk_dvr_apagar_gravacao(const char *id) {
  (void)id;
  return 1;
}
static const char *fk_dvr_pasta(void) { return fk_dvr_dir; }

static CompDispositivo fk_comp[2];
static int fk_ncomp = 1;
static int fk_companion_dispositivos(CompDispositivo *out, int max) {
  int n = fk_ncomp < max ? fk_ncomp : max;
  for (int i = 0; i < n; i++) out[i] = fk_comp[i];
  return n;
}
static int fk_companion_chamar_celular(const char *celId, const char *motivo) {
  (void)celId; (void)motivo;
  return 1;
}

static int fk_cel_estado = CEL_PARADO;
static int fk_cel_conectado = 0;
static char fk_cel_url[128] = "http://192.168.1.50:47899/f05shot";
static void fk_celular_sessao_opcoes(int validade_s, int imagens) { (void)validade_s; (void)imagens; }
static int fk_celular_abrir_sessao(const char *titulo, const char *html) {
  (void)titulo; (void)html;
  fk_cel_estado = CEL_ESPERANDO;
  fk_cel_conectado = 0;
  return 1;
}
static void fk_celular_status(const char *s) { (void)s; }
static void fk_celular_fechar(void) { fk_cel_estado = CEL_PARADO; fk_cel_conectado = 0; }
static int fk_celular_estado(void) { return fk_cel_estado; }
static int fk_celular_conectado(void) { return fk_cel_conectado; }
static const char *fk_celular_url(void) { return fk_cel_estado != CEL_PARADO ? fk_cel_url : ""; }
static int fk_celular_pegar(char *dst, size_t n) { (void)dst; (void)n; return 0; }

static int shot_nomes_limpos_, shot_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return shot_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { shot_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return shot_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { shot_transparente_ = v ? 1 : 0; }

#define dvr_suportado fk_dvr_suportado
#define dvr_listar_agendados fk_dvr_listar_agendados
#define dvr_listar_gravacoes fk_dvr_listar_gravacoes
#define dvr_cancelar fk_dvr_cancelar
#define dvr_apagar_gravacao fk_dvr_apagar_gravacao
#define dvr_pasta fk_dvr_pasta
#define companion_dispositivos fk_companion_dispositivos
#define companion_chamar_celular fk_companion_chamar_celular
#define celular_sessao_opcoes fk_celular_sessao_opcoes
#define celular_abrir_sessao fk_celular_abrir_sessao
#define celular_status fk_celular_status
#define celular_fechar fk_celular_fechar
#define celular_estado fk_celular_estado
#define celular_conectado fk_celular_conectado
#define celular_url fk_celular_url
#define celular_pegar fk_celular_pegar

#include "../src/guia.c"
#define NV_J1_SHOT 1
#include "../src/perfis.c"
#undef NV_J1_SHOT

#define hash esp_fixture_hash
#define perfil esp_fixture_profile
#define arquivo esp_fixture_file
#define erro esp_fixture_error
#define revisao esp_fixture_revision
#define ocupado esp_fixture_busy
#define pronto esp_fixture_ready
#define fila esp_fixture_queue
#define resultado esp_fixture_result
#define buscar esp_fixture_worker
#define ordem esp_fixture_order
#include "../src/esportes.c"
#undef hash
#undef perfil
#undef arquivo
#undef erro
#undef revisao
#undef ocupado
#undef pronto
#undef fila
#undef resultado
#undef buscar
#undef ordem

#include "player.h"
#include "video.h"
static int shot_c08_play_on = 0;
static char shot_c08_play_id[128] = "";
static int shot_player_aberto_fn(void) { return shot_c08_play_on ? 1 : player_aberto(); }
static int shot_player_mini_fn(void) { return shot_c08_play_on ? 1 : player_mini_no_guia_ativo(); }
static int shot_player_carregando_fn(void) { return shot_c08_play_on ? 0 : player_carregando(); }
static const char *shot_player_id_canal_fn(void) { return shot_c08_play_on ? shot_c08_play_id : player_id_canal(); }
static int shot_video_pronto_fn(void) { return shot_c08_play_on ? 1 : video_pronto(); }
static int shot_video_falhou_fn(void) { return shot_c08_play_on ? 0 : video_falhou(); }

#define player_aberto shot_player_aberto_fn
#define player_mini_no_guia_ativo shot_player_mini_fn
#define player_carregando shot_player_carregando_fn
#define player_id_canal shot_player_id_canal_fn
#define video_pronto shot_video_pronto_fn
#define video_falhou shot_video_falhou_fn
#define F05_SHOT_PREVIEW 1
static unsigned gs_preview_fixture;
static float gs_preview_fixture_asp;
static int shot_extras = 3;
#define video_mv_max() shot_extras
/* D-01 (JyyG9): 5,1 GB livres de 32 GB. */
#include <sys/statvfs.h>
static int shot_statvfs(const char *p, struct statvfs *sv) {
  (void)p;
  memset(sv, 0, sizeof *sv);
  sv->f_bsize = sv->f_frsize = 1024 * 1024;
  sv->f_blocks = 32 * 1024;
  sv->f_bfree = sv->f_bavail = 5222;
  return 0;
}
#define statvfs(p, sv) shot_statvfs(p, sv)
#include "../src/guiav5ui.c"
#undef statvfs
#undef video_mv_max
#undef player_aberto
#undef player_mini_no_guia_ativo
#undef player_carregando
#undef player_id_canal
#undef video_pronto
#undef video_falhou

#undef time
#if !defined(__APPLE__)
extern time_t __real_time(time_t *t);
time_t __wrap_time(time_t *t) {
  if (shot_agora) {
    if (t) *t = shot_agora;
    return shot_agora;
  }
  return __real_time(t);
}
#endif
#undef epg_casar
#undef epg_fonte_estado
#undef pthread_create
#undef pthread_detach
#undef xtream_consultar
#undef dvr_suportado
#undef dvr_listar_agendados
#undef dvr_listar_gravacoes
#undef dvr_cancelar
#undef dvr_apagar_gravacao
#undef dvr_pasta
#undef companion_dispositivos
#undef companion_chamar_celular
#undef celular_sessao_opcoes
#undef celular_abrir_sessao
#undef celular_status
#undef celular_fechar
#undef celular_estado
#undef celular_conectado
#undef celular_url
#undef celular_pegar

#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "aovivo.h"
#include "guialembrete.h"
#include "plrilha.h"
#include "esportesui.h"
#include <SDL2/SDL_image.h>

extern void f05_shot_render_d07(Uint32 agora);

/* --- Arte procedural deterministica (0 rede, 0 dependencia externa) -------- */
static char art_dir[512];
static char art_live_bg[600];
static char art_mv_bg[4][600];
static char art_vod_poster[8][600];
static char art_vod_hero[4][600];
static char art_team[6][600];

static unsigned char clamp_u8(float v) {
  if (v < 0.0f) return 0;
  if (v > 255.0f) return 255;
  return (unsigned char)(v + 0.5f);
}

static void gerar_cena_png(const char *path, int w, int h,
                           float r0, float g0, float b0,
                           float r1, float g1, float b1,
                           float glow_x, float glow_y,
                           float gr, float gg, float gb, int estilo) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  unsigned char *px = (unsigned char *)s->pixels;
  for (int y = 0; y < h; y++) {
    float fy = (float)y / (float)(h > 1 ? h - 1 : 1);
    unsigned char *row = px + y * s->pitch;
    for (int x = 0; x < w; x++) {
      float fx = (float)x / (float)(w > 1 ? w - 1 : 1);
      float mix = fy * 0.72f + fx * 0.28f;
      float r = r0 + (r1 - r0) * mix;
      float g = g0 + (g1 - g0) * mix;
      float b = b0 + (b1 - b0) * mix;
      float dx = (fx - glow_x) * ((float)w / (float)h);
      float dy = (fy - glow_y);
      float d2 = dx * dx + dy * dy;
      float glow = expf(-d2 * 4.2f);
      r += gr * glow;
      g += gg * glow;
      b += gb * glow;
      if (estilo == 1) {
        /* Linhas suaves de estadio/transmissao */
        float band = 0.5f + 0.5f * sinf(fx * 28.0f + fy * 4.0f);
        float horizon = expf(-powf((fy - 0.62f) * 9.0f, 2.0f));
        r += 18.0f * horizon + 6.0f * band * (fy > 0.58f ? 1.0f : 0.0f);
        g += 28.0f * horizon + 10.0f * band * (fy > 0.58f ? 1.0f : 0.0f);
        b += 22.0f * horizon;
      } else if (estilo == 2) {
        /* Faixa diagonal cinematografica para posteres */
        float diag = expf(-powf((fx * 0.85f + fy * 0.55f - 0.72f) * 7.5f, 2.0f));
        float ring = expf(-powf((sqrtf(d2) - 0.26f) * 18.0f, 2.0f));
        r += 48.0f * diag + 36.0f * ring;
        g += 42.0f * diag + 34.0f * ring;
        b += 54.0f * diag + 46.0f * ring;
      }
      /* Vinheta leve */
      float vx = (fx - 0.5f) * 2.0f, vy = (fy - 0.5f) * 2.0f;
      float vig = 1.0f - 0.28f * (vx * vx + vy * vy);
      if (vig < 0.45f) vig = 0.45f;
      row[x * 4 + 0] = clamp_u8(r * vig);
      row[x * 4 + 1] = clamp_u8(g * vig);
      row[x * 4 + 2] = clamp_u8(b * vig);
      row[x * 4 + 3] = 255;
    }
  }
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
}

static void gerar_escudo_png(const char *path,
                             float r0, float g0, float b0,
                             float r1, float g1, float b1, int tipo) {
  int w = 128, h = 128;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  unsigned char *px = (unsigned char *)s->pixels;
  for (int y = 0; y < h; y++) {
    float fy = ((float)y + 0.5f) / (float)h * 2.0f - 1.0f;
    unsigned char *row = px + y * s->pitch;
    for (int x = 0; x < w; x++) {
      float fx = ((float)x + 0.5f) / (float)w * 2.0f - 1.0f;
      float dist = sqrtf(fx * fx + fy * fy);
      if (dist > 0.88f) {
        row[x * 4 + 0] = row[x * 4 + 1] = row[x * 4 + 2] = row[x * 4 + 3] = 0;
        continue;
      }
      float a = dist > 0.84f ? (0.88f - dist) / 0.04f : 1.0f;
      int stripe = (tipo == 0) ? (fx > 0.0f) : (tipo == 1 ? (fabsf(fx) < 0.28f) : ((int)((fx + fy + 2.0f) * 3.0f) & 1));
      float r = stripe ? r1 : r0, g = stripe ? g1 : g0, b = stripe ? b1 : b0;
      if (dist > 0.74f) { r = 235.0f; g = 236.0f; b = 240.0f; }
      row[x * 4 + 0] = clamp_u8(r);
      row[x * 4 + 1] = clamp_u8(g);
      row[x * 4 + 2] = clamp_u8(b);
      row[x * 4 + 3] = clamp_u8(a * 255.0f);
    }
  }
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
}

static void copiar_arquivo(const char *origem, const char *destino) {
  FILE *in = fopen(origem, "rb");
  if (!in) return;
  FILE *out = fopen(destino, "wb");
  if (!out) { fclose(in); return; }
  unsigned char buf[16384];
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out);
  fclose(out);
  fclose(in);
}

static void copiar_artes_vod_referencia(void) {
  static const char *arquivos[] = {
    "generated-9.png", "generated-7.png", "generated-6.png", "generated-17.png",
    "generated-18.png", "generated-8.png", "generated.png", "generated-10.png"
  };
  static const int slots[] = {0, 1, 2, 3, 4, 5, 6, 7};
  char origem[768], destino[768];
  for (size_t i = 0; i < sizeof arquivos / sizeof arquivos[0]; i++) {
    snprintf(origem, sizeof origem, "../componentes2.lib-assets-2/%s", arquivos[i]);
    snprintf(destino, sizeof destino, "%s/vod_p%d.png", art_dir, slots[i]);
    copiar_arquivo(origem, destino);
  }
  snprintf(origem, sizeof origem, "../componentes2.lib-assets-2/generated-20.png");
  snprintf(destino, sizeof destino, "%s/vod_hero0.png", art_dir);
  copiar_arquivo(origem, destino);
}

static void gerar_artes_sinteticas(const char *dir) {
  snprintf(art_dir, sizeof art_dir, "%s", dir);
  mkdir(art_dir, 0755);
  snprintf(art_live_bg, sizeof art_live_bg, "%s/live_bg.png", art_dir);
  gerar_cena_png(art_live_bg, 960, 540, 14, 24, 38, 12, 34, 28, 0.58f, 0.34f, 68, 108, 96, 1);

  static const float MV_PAL[4][9] = {
    { 12, 34, 26,  10, 22, 34,  58, 128, 86 },
    { 16, 22, 46,  24, 16, 36,  72, 108, 178 },
    { 38, 22, 18,  20, 14, 22, 142,  92,  58 },
    { 34, 14, 26,  16, 18, 34, 134,  66, 112 },
  };
  for (int i = 0; i < 4; i++) {
    snprintf(art_mv_bg[i], sizeof art_mv_bg[i], "%s/mv_bg_%d.png", art_dir, i);
    gerar_cena_png(art_mv_bg[i], 640, 360,
                   MV_PAL[i][0], MV_PAL[i][1], MV_PAL[i][2],
                   MV_PAL[i][3], MV_PAL[i][4], MV_PAL[i][5],
                   0.52f + 0.08f * (float)(i % 2), 0.38f,
                   MV_PAL[i][6], MV_PAL[i][7], MV_PAL[i][8], 1);
  }

  static const float POST_PAL[8][9] = {
    { 24, 30, 52,  12, 14, 24,  92, 126, 176 },
    { 46, 22, 28,  18, 12, 18, 152,  82,  92 },
    { 18, 40, 44,  10, 18, 24,  76, 144, 148 },
    { 48, 34, 18,  20, 16, 14, 164, 118,  66 },
    { 32, 22, 52,  14, 12, 26, 128,  92, 176 },
    { 20, 36, 26,  12, 18, 16,  86, 146, 102 },
    { 44, 28, 36,  18, 14, 22, 148,  96, 122 },
    { 22, 32, 46,  12, 18, 28,  88, 132, 168 },
  };
  for (int i = 0; i < 8; i++) {
    snprintf(art_vod_poster[i], sizeof art_vod_poster[i], "%s/vod_p%d.png", art_dir, i);
    gerar_cena_png(art_vod_poster[i], 240, 360,
                   POST_PAL[i][0], POST_PAL[i][1], POST_PAL[i][2],
                   POST_PAL[i][3], POST_PAL[i][4], POST_PAL[i][5],
                   0.48f, 0.34f,
                   POST_PAL[i][6], POST_PAL[i][7], POST_PAL[i][8], 2);
  }

  static const float HERO_PAL[4][9] = {
    { 18, 26, 44,  10, 12, 20,  96, 128, 172 },
    { 28, 22, 42,  12, 14, 22, 132,  96, 164 },
    { 42, 32, 18,  18, 14, 12, 162, 118,  68 },
    { 54, 26, 16,  20, 12, 12, 182,  94,  54 },
  };
  for (int i = 0; i < 4; i++) {
    snprintf(art_vod_hero[i], sizeof art_vod_hero[i], "%s/vod_hero%d.png", art_dir, i);
    gerar_cena_png(art_vod_hero[i], 960, 540,
                   HERO_PAL[i][0], HERO_PAL[i][1], HERO_PAL[i][2],
                   HERO_PAL[i][3], HERO_PAL[i][4], HERO_PAL[i][5],
                   0.68f, 0.32f,
                   HERO_PAL[i][6], HERO_PAL[i][7], HERO_PAL[i][8], 2);
  }

  static const float TEAM_PAL[6][6] = {
    {  28,  84, 184,  230, 236, 246 }, /* Everton */
    { 196,  38,  46,  240, 238, 234 }, /* Sevilla */
    { 186,  24,  38,  232, 182,  52 }, /* Liverpool */
    {  24,  76, 168,   48, 118, 214 }, /* Chelsea */
    { 204,  36,  42,  244, 244, 244 }, /* Arsenal */
    {  34,  48,  92,  212, 174,  72 }, /* FA Cup */
  };
  for (int i = 0; i < 6; i++) {
    snprintf(art_team[i], sizeof art_team[i], "%s/team_%d.png", art_dir, i);
    gerar_escudo_png(art_team[i],
                     TEAM_PAL[i][0], TEAM_PAL[i][1], TEAM_PAL[i][2],
                     TEAM_PAL[i][3], TEAM_PAL[i][4], TEAM_PAL[i][5], i % 3);
  }
}

/* --- Frame & captura ------------------------------------------------------- */
static int shots_gerados = 0;

static void xtv2(char *dst, time_t t) {
  struct tm m;
  gmtime_r(&t, &m);
  strftime(dst, 24, "%Y%m%d%H%M%S +0000", &m);
}

static void quadro_guia(void) {
  SDL_PumpEvents();
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(16);
  gfx_novo_quadro();
  glClearColor(0.031f, 0.035f, 0.043f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  const char *foto = "../componentes2.lib-assets-2/football-demo.mp4.png";
  gs_preview_fixture = gv_sports() ? tex_obter(foto) : 0;
  if (gs_preview_fixture) {
    gs_preview_fixture_asp = tex_aspecto(foto);
    if (gs_preview_fixture_asp <= 0) gs_preview_fixture_asp = 16.0f / 9.0f;
  }
  gd_video_fixture = gv_sports() ? 0 : tex_obter(art_live_bg);
  gd_video_fixture_asp = 16.0f / 9.0f;
  g5ui_draw();
}

static void salvar(const char *dir, const char *nome) {
  char path[1024];
  snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  unsigned char *px = malloc(1920 * 1080 * 4);
  assert(px);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, px + (1079 - y) * 1920 * 4, 1920 * 4);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(px);
  shots_gerados++;
  printf("[f05-shot] %-14s -> %s (ui=%.3f txt=%.3f)\n", nome, path, gfx_escala_ui_base(), gfx_escala_txt());
  fflush(stdout);
}

static void captura_guia(SDL_Window *w, const char *dir, const char *nome, int nframes) {
  for (int f = 0; f < nframes; f++) {
    if (f == nframes - 1) gd_caps.pulso0 = SDL_GetTicks();
    quadro_guia();
    if (f == nframes - 1) salvar(dir, nome);
    SDL_GL_SwapWindow(w);
    SDL_Delay(6);
  }
}

/* Um quadro so, com dt de 50 ms (o teto do guia): quem chama recua o relogio da
 * transicao em 50 ms para cair exatamente na pose da prancha T1/T6/T8. */
static void captura_pose(SDL_Window *w, const char *dir, const char *nome) {
  SDL_Delay(70);
  quadro_guia();
  salvar(dir, nome);
  SDL_GL_SwapWindow(w);
}

static void pintar_fundo_cheio(const char *imgPath) {
  GLuint t = tex_obter(imgPath);
  if (t) gfx_rect((GfxRect){0, 0, 1920, 1080}, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, 1);
}

static int quer(const char *code) {
  const char *s = getenv("NUVIO_SHOT_SO");
  size_t n = strlen(code);
  if (!s || !*s) return 1;
  /* Um codigo ou varios separados por espaco. */
  for (const char *p = strstr(s, code); p; p = strstr(p + 1, code))
    if ((p == s || p[-1] == ' ') && (!p[n] || p[n] == ' ')) return 1;
  return 0;
}

/* A fileira inteira que player.c (avBotoes) monta: a captura prova a tela do
 * player, nao so as quatro acoes da prancha. */
static int botoes_reais(int *ids, int atraso) {
  static const int resto[] = {AV_B_GUIA, AV_B_PROX, AV_B_ANT, AV_B_FAV, AV_B_AUDIO, AV_B_LEGENDA,
                              AV_B_INFO, AV_B_RECARREGAR, AV_B_FONTE, AV_B_ULTIMO, AV_B_ASPECTO};
  int n = 0;
  ids[n++] = AV_B_PAUSA;
  if (atraso) { ids[n++] = AV_B_VOLTAR30; ids[n++] = AV_B_AOVIVO; }
  for (size_t i = 0; i < sizeof resto / sizeof *resto; i++) ids[n++] = resto[i];
  return n;
}

/* --- Fixtures Guia & Canais ----------------------------------------------- */
typedef struct { const char *id, *nome; int cat, fav, num; const char *p[3]; } FxCh;
static FxCh FX_CH[] = {
  {"c101", "HBO HD 4K",     0, 1, 101, {"The Last of Us", "Dune: Prophecy", "The Batman"}},
  {"c102", "Sky Sports HD", 1, 1, 102, {"Everton × Sevilla FC", "Pós-jogo ao vivo", "F1 Paddock live"}},
  {"c103", "BBC One HD",    2, 1, 103, {"Severance", "BBC News at Ten", "The Graham Norton Show"}},
  {"c104", "TNT Sports HD", 1, 1, 104, {"Champions League tonight", "Rugby Premiership", "Boxing night live"}},
  {"c105", "Globo HD",      4, 0, 105, {"Jornal Nacional", "Novela das nove", "Futebol na Globo"}},
  {"c106", "SporTV HD",     1, 0, 106, {"Seleção SporTV", "Redação SporTV", "Troca de Passes"}},
  {"c107", "CNN Brasil HD", 2, 0, 107, {"CNN Prime Time", "Jornal da CNN", "CNN Noite"}},
  {"c108", "Record HD",     4, 0, 108, {"Jornal da Record", "Reality ao vivo", "Câmera Record"}},
};
static const char *CATS[] = {"Esportes", "Notícias", "Filmes", "Infantil", "TV Aberta"};
static const int CAT_N[] = {6, 4, 5, 3, 6};
static char fx_ids[24][16], fx_nomes[24][40];

static void semear_guia(int com_epg, int tres_fontes) {
  time_t h = shot_agora - shot_agora % 3600;
  char *xml = malloc(64000), a[24], b[24];
  size_t n = 0;
  assert(xml);
  n += (size_t)snprintf(xml + n, 64000 - n, "<?xml version=\"1.0\"?><tv>");
  for (unsigned k = 0; k < sizeof FX_CH / sizeof *FX_CH; k++)
    n += (size_t)snprintf(xml + n, 64000 - n, "<channel id=\"%s\"><display-name>%s</display-name></channel>", FX_CH[k].nome, FX_CH[k].nome);
  if (com_epg) {
    const int ini[4] = {0, 65, 120, 180};
    for (unsigned k = 0; k < sizeof FX_CH / sizeof *FX_CH; k++) {
      for (int j = 0; j < 3; j++) {
        xtv2(a, h + (time_t)ini[j] * 60);
        xtv2(b, h + (time_t)ini[j + 1] * 60);
        n += (size_t)snprintf(xml + n, 64000 - n,
                              "<programme channel=\"%s\" start=\"%s\" stop=\"%s\"><title>%s</title></programme>",
                              FX_CH[k].nome, a, b, FX_CH[k].p[j]);
      }
    }
  }
  snprintf(xml + n, 64000 - n, "</tv>");
  epg_xml_processar(xml);
  free(xml);

  nCats = 5;
  if (!cats) cats = calloc(8, sizeof *cats);
  if (!canais) canais = calloc(32, sizeof *canais);
  if (!catIni) catIni = calloc(8, sizeof *catIni);
  if (!catN) catN = calloc(8, sizeof *catN);
  assert(cats && canais && catIni && catN);

  nCanais = 24;
  for (int i = 0; i < 24; i++) {
    GCanal *c = &canais[i];
    *c = (GCanal){0};
    if (i < (int)(sizeof FX_CH / sizeof *FX_CH)) {
      const FxCh *f = &FX_CH[i];
      snprintf(fx_ids[i], sizeof fx_ids[i], "%s", f->id);
      snprintf(fx_nomes[i], sizeof fx_nomes[i], "%s", f->nome);
      c->cat = f->cat; c->fav = f->fav; c->numero = f->num;
    } else {
      int c2 = 0, cnt[5] = {0};
      for (int k = 0; k < i; k++) cnt[canais[k].cat]++;
      while (c2 < 4 && cnt[c2] >= CAT_N[c2]) c2++;
      snprintf(fx_ids[i], sizeof fx_ids[i], "c%d", 101 + i);
      snprintf(fx_nomes[i], sizeof fx_nomes[i], "Canal %d HD", 101 + i);
      c->cat = c2; c->numero = 101 + i;
    }
    if (i == 10) snprintf(fx_nomes[i], sizeof fx_nomes[i], "ESPN");
    c->id = fx_ids[i];
    c->nome = fx_nomes[i];
    c->base = "";
    c->tipo = "channel";
    c->logo = "";
    c->desc = "";
    c->epg = -1;
    c->fonte = 0;
  }
  for (int i = 0; i < nCats; i++) cats[i] = (GCat){CATS[i], 0, i};
  {
    int pos = 0;
    for (int k = 0; k < nCats; k++) {
      catIni[k] = pos;
      int cnt = 0;
      for (int i = 0; i < 24; i++) if (canais[i].cat == k) cnt++;
      catN[k] = cnt;
      pos += cnt;
    }
  }

  (void)tres_fontes;
  /* G-15: 1 provedor real; gd_saude_montar() acrescenta EPG publico (iptv-org) e Manual sem duplicar (F05-P1-03). */
  nLtvF = 1;
  memset(ltvF, 0, sizeof ltvF);
  ltvF[0].tipo = LTV_M3U;
  ltvF[0].base = "fixture";
  ltvF[0].saude = LTV_SAUDE_OK;
  snprintf(ltvF[0].chave, sizeof ltvF[0].chave, "fixture0");
  snprintf(ltvF[0].nome, sizeof ltvF[0].nome, "Nuvio Prime IPTV");
  ltvF[0].nCanais = 1419;
  ltvF[0].epgCom = com_epg ? 1392 : 0;
  ltvF[0].atualizada = (long long)(shot_agora - 4 * 60);
  cobFeita = com_epg ? 1 : 0;
  fontesOk = cacheLido = 1;
  perfilPrefs = perfis_ativo();
  estado = G_PRONTO;
  dados_gravar("guia-fav.txt", "c101\nc102\nc103\nc104\n");
  nFav = 0; favLido = 0; favLer(); favAplicar();
}

static void base_guia(const char *pagina) {
  g5ui_open(pagina);
  gd_ilha_est.ativa = 0; gd_ilha_est.abrindo = 0; gd_caps.ok = 0;
  gv_npilha = 0; gv_sai[0] = 0; gv_sai_t = 0;
  gv_side_open = 0; gv_side = 0; gv_side_t = 0;
  gd_doca_alta = 0; gd_doca_p = 0; gd_doca_fade = 1;
  gv_tdesl = 0; gv_tfoc = 0; gv_tmin = 0;
  gv_lin = gv_top = gv_off = 0; gv_rol = 0;
  gv_grupo[0] = 0; gv_fonte[0] = 0;
  gv_zone = !strcmp(pagina, "cartoes") ? 6 : 0;
  gd_cart_lado = 0; gv_card = 0; focus = -1;
  gv_numero[0] = 0; gv_numero_desde = 0; query[0] = 0;
  gv_snap_force = 1; gv_snapshot(); gv_janela();
}

static void abre_folha(const char *folha, int foco) {
  gv_go(folha);
  focus = foco;
  gv_folha_t = 1;
  gv_veu_raw = 1;
}

/* --- Fixtures DVR & Multiview --------------------------------------------- */
static void semear_dvr(int com_itens) {
  fk_dvr_sup = 1;
  memset(fk_ag, 0, sizeof fk_ag);
  memset(fk_gr, 0, sizeof fk_gr);
  if (!com_itens) { fk_nag = 0; fk_ngr = 0; return; }

  fk_nag = 2;
  snprintf(fk_ag[0].canalId, sizeof fk_ag[0].canalId, "c102");
  snprintf(fk_ag[0].canalNome, sizeof fk_ag[0].canalNome, "Sky Sports");
  snprintf(fk_ag[0].titulo, sizeof fk_ag[0].titulo, "Futebol de sexta");
  fk_ag[0].ini = shot_agora - 33 * 60;
  fk_ag[0].fim = shot_agora + 32 * 60;
  fk_ag[0].estado = DVR_AG_GRAVANDO;

  snprintf(fk_ag[1].canalId, sizeof fk_ag[1].canalId, "c101");
  snprintf(fk_ag[1].canalNome, sizeof fk_ag[1].canalNome, "HBO HD");
  snprintf(fk_ag[1].titulo, sizeof fk_ag[1].titulo, "Dune: Prophecy");
  fk_ag[1].ini = fk_ag[0].fim;
  fk_ag[1].fim = shot_agora + 87 * 60;
  fk_ag[1].estado = DVR_AG_PENDENTE;

  fk_ngr = 3;
  fk_gr[0] = (DvrGravacao){.id="rec-001",.canalId="c103",.canalNome="BBC One HD",.titulo="Severance",
    .smbEstado=DVR_SMB_ENVIADO,.bytes=1843ULL*1024*1024};
  fk_gr[1] = (DvrGravacao){.id="rec-002",.canalId="c105",.canalNome="Globo HD",.titulo="Jornal Nacional",
    .smbEstado=DVR_SMB_PENDENTE,.bytes=920ULL*1024*1024};
  fk_gr[2] = (DvrGravacao){.id="rec-003",.canalId="c104",.canalNome="TNT Sports",.titulo="Champions League hoje",
    .smbEstado=DVR_SMB_NAO_CONFIGURADO,.bytes=2458ULL*1024*1024};
  for(int i=0;i<fk_ngr;i++){
    snprintf(fk_gr[i].arquivoLocal,sizeof fk_gr[i].arquivoLocal,"/tmp/f05_rec_%03d.ts",i+1);
    fk_gr[i].ini=shot_agora-(i==2?72:24+i*2)*3600;
    fk_gr[i].fim=fk_gr[i].ini+3600;
  }
}

static void gv_event_mv_baixo(int n) {
  while (n-- > 0) if (!mv_event_arrow(SDLK_DOWN)) focus = 900 + (npicks > 1);
}
static void semear_multiview(int ntelas) {
  mv_fixture_arte = 1;
  /* Canais e numeros das pranchas M-01..M-06. */
  static const char *const ch_id[4] = {"c101", "c102", "c111", "c106"};
  static const char *const ch_nome[4] = {"HBO HD", "Sky Sports", "ESPN", "SporTV"};
  const char *pg = ntelas == 2 ? "multiview-2" : ntelas == 3 ? "multiview-3" : "multiview-4";
  g5ui_open(pg);
  mode = mv_count = ntelas;
  mv_main = 0;
  memset(mv_items, 0, sizeof mv_items);
  memset(mv_fonte, 0, sizeof mv_fonte);
  memset(mv_born, 0, sizeof mv_born);
  memset(mv_box, 0, sizeof mv_box);
  memset(mv_ok, 0, sizeof mv_ok);
  mv_box_mode = 0;
  for (int i = 0; i < ntelas && i < 4; i++) {
    mv_items[i].kind = G5_LIVE;
    mv_items[i].age = -1;
    snprintf(mv_items[i].id, sizeof mv_items[i].id, "%s", ch_id[i]);
    snprintf(mv_items[i].name, sizeof mv_items[i].name, "%s", ch_nome[i]);
    snprintf(mv_items[i].poster, sizeof mv_items[i].poster, "%s", art_mv_bg[i]);
    snprintf(mv_items[i].source, sizeof mv_items[i].source, "fixture");
    snprintf(mv_fonte[i], sizeof mv_fonte[i], "fixture0");
    mv_disp[i] = G5_MV_TOCANDO;
    mvctl.slot[i].estado = G5_MV_TOCANDO;
  }
  nav = -1;
  focus = 0;
}

/* --- Fixtures Esportes & Match Center ------------------------------------- */
static EspEvento make_match(const char *id, const char *mod, const char *ligaId, const char *liga,
                            const char *t0, const char *t1, const char *p0, const char *p1,
                            const char *logo0, const char *logo1,
                            int st, time_t ini, const char *ch) {
  EspEvento e = {0};
  snprintf(e.id, sizeof e.id, "%s", id);
  snprintf(e.modalidade, sizeof e.modalidade, "%s", mod);
  snprintf(e.ligaId, sizeof e.ligaId, "%s", ligaId);
  snprintf(e.liga, sizeof e.liga, "%s", liga);
  snprintf(e.nome, sizeof e.nome, "%s × %s", t0, t1);
  snprintf(e.local, sizeof e.local, "Goodison Park · Liverpool");
  snprintf(e.detalhe, sizeof e.detalhe, "%s", st == 1 ? "67' · 2º tempo" : st == 2 ? "Encerrado" : "Hoje · 22:30");
  e.estado = st;
  e.inicio = ini;
  e.fim = ini + 7200;
  e.nParticipantes = 2;
  snprintf(e.participantes[0].id, sizeof e.participantes[0].id, "%s-id", t0);
  snprintf(e.participantes[0].nome, sizeof e.participantes[0].nome, "%s", t0);
  snprintf(e.participantes[0].curto, sizeof e.participantes[0].curto, "%s", t0);
  snprintf(e.participantes[0].pontos, sizeof e.participantes[0].pontos, "%s", p0);
  snprintf(e.participantes[0].logo, sizeof e.participantes[0].logo, "%s", logo0);
  snprintf(e.participantes[0].cor, sizeof e.participantes[0].cor, "1c54b8");
  snprintf(e.participantes[1].id, sizeof e.participantes[1].id, "%s-id", t1);
  snprintf(e.participantes[1].nome, sizeof e.participantes[1].nome, "%s", t1);
  snprintf(e.participantes[1].curto, sizeof e.participantes[1].curto, "%s", t1);
  snprintf(e.participantes[1].pontos, sizeof e.participantes[1].pontos, "%s", p1);
  snprintf(e.participantes[1].logo, sizeof e.participantes[1].logo, "%s", logo1);
  snprintf(e.participantes[1].cor, sizeof e.participantes[1].cor, "c4262e");
  e.nEmissoras = 2;
  snprintf(e.emissoras[0], sizeof e.emissoras[0], "%s", ch);
  snprintf(e.emissoras[1], sizeof e.emissoras[1], "Sky Sports HD");
  return e;
}

/* Dados das pranchas E-01..E-07 e C-01..C-08: sexta, 8 de novembro. O relogio
 * das cenas de Esportes e 15:33 e o do Match Center 21:33. */
#define FXA "../componentes2.lib-assets-2/"
#define FXB "../images/f05/logos/"
static int fx_hora_esportes = 15;
static time_t fx_hoje(int h, int m, int dias) {
  struct tm t = {.tm_year = 124, .tm_mon = 10, .tm_mday = 8 + dias, .tm_hour = h, .tm_min = m};
  return timegm(&t);
}
static void fx_liga(int i, int mod, const char *id, const char *nome, const char *logo) {
  catalogo[i].modalidade = mod;
  snprintf(catalogo[i].liga.id, sizeof catalogo[i].liga.id, "%s", id);
  snprintf(catalogo[i].liga.nome, sizeof catalogo[i].liga.nome, "%s", nome);
  snprintf(catalogo[i].liga.logo, sizeof catalogo[i].liga.logo, "%s", logo);
}
static int fx_tenis(void) {
  for (int i = 0; i < esportes_modalidades_n(); i++) if (!strcmp(esportes_modalidade(i)->id, "tennis")) return i;
  return 0;
}
static int fx_pl; /* E-07: rodada da Premier League */
static int fx_so_um_fa; /* E-01: a agenda da prancha traz um jogo por liga */
static void fx_emissoras(EspEvento *e, const char *a, const char *b, const char *c) {
  const char *v[3] = {a, b, c};
  e->nEmissoras = 0;
  for (int i = 0; i < 3; i++)
    if (v[i]) snprintf(e->emissoras[e->nEmissoras++], sizeof e->emissoras[0], "%s", v[i]);
}

static void semear_esportes(void) {
  shot_agora = fx_hoje(fx_hora_esportes, 33, 0);
  semear_guia(0, 0);
  {
    static char bbc[] = FXA "icons8-bbc-cropped.png", sky[] = FXA "sky-sports-mark.png", tnt[] = FXA "tnt-sports-mark.png";
    snprintf(fx_nomes[1], sizeof fx_nomes[1], "Sky Sports");
    snprintf(fx_nomes[3], sizeof fx_nomes[3], "TNT Sports");
    canais[1].logo = sky; canais[2].logo = bbc; canais[3].logo = tnt;
  }
  esportes_abrir_sessao();
  gs_started = 1;
  gs_start();

  free(catalogo);
  catalogo = calloc(12, sizeof *catalogo);
  nCatalogo = 12;
  catalogoIdioma = ajustes_idioma();
  catalogoFeitos = 0xffff;
  fx_liga(0, 0, "eng.fa", "FA Cup", FXA "fa-cup.jpg");
  fx_liga(1, 0, "eng.1", "Premier League", FXB "premier-league-logo.png");
  fx_liga(2, 0, "esp.1", "LALIGA", "");
  fx_liga(3, 0, "uefa.europa", fx_hora_esportes == 15 ? "UEFA Europa League" : "Europa League", FXB "uefa-europa-league-logo-2024-version.png");
  fx_liga(4, 2, "nba", "NBA", "");
  fx_liga(5, 7, "f1", "Formula 1", "");
  fx_liga(6, 2, "wnba", "WNBA", "");
  fx_liga(7, 2, "euroliga", "Euroliga", "");
  fx_liga(8, 7, "wec", "WEC", "");
  fx_liga(9, fx_tenis(), "atp", "ATP", "");
  fx_liga(10, fx_tenis(), "wta", "WTA", "");
  fx_liga(11, fx_tenis(), "slam", "Grand Slams", "");

  time_t now = shot_agora;
  const char *eve = FXA "everton.png", *sev = FXA "sevilla.png", *bri = FXA "bristol-rovers.png", *cam = FXA "cambridge-united.png";
  int cup = fx_hora_esportes == 15 ? 0 : 1; /* no C-06 o jogo e amanha: o relogio ja passou das 16:30 */
  EspEvento ev[24];
  int n = 0;
  ev[n++] = make_match("ev-live", "soccer", "uefa.europa", catalogo[3].liga.nome, "Everton", "Sevilla FC", "1", "0", eve, sev, 1, now - 4200, "TNT Sports");
  ev[n++] = make_match("ev-next", "soccer", "eng.fa", "FA Cup", "Bristol Rovers", "Cambridge United", "", "", bri, cam, 0, fx_hoje(16, 30, cup), "BBC One HD");
  ev[n++] = make_match("ev-done", "soccer", "uefa.europa", catalogo[3].liga.nome, "Everton", "Sevilla FC", "2", "1", eve, sev, 2, now - 9000, "TNT Sports");
  ev[n++] = make_match("ev-pl1", "soccer", "eng.1", "Premier League", "Liverpool", "Chelsea", "", "", FXB "liverpool-fc.png", FXB "chelsea-fc.png", 0, fx_hoje(9, 30, 1), "Sky Sports");
  ev[n++] = make_match("ev-ll", "soccer", "esp.1", "LALIGA", "Betis", "Osasuna", "", "", "", "", 0, fx_hoje(21, 0, cup), "");
  ev[n++] = make_match("ev-nba", "basketball", "nba", "NBA", "Lakers", "Warriors", "", "", "", "", 0, fx_hoje(19, 0, cup), "ESPN");
  ev[n++] = make_match("ev-fa2", "soccer", "eng.fa", "FA Cup", "Oxford City", "Leicester City", "", "", FXA "oxford-city.png", FXA "leicester-city.png", 0, fx_hoje(16, 45, cup), "ITV1 HD");
  ev[n++] = make_match("ev-fa3", "soccer", "eng.fa", "FA Cup", "Coventry City", "Everton", "2", "1", FXA "coventry-city.png", eve, 2, fx_hoje(12, 30, 0), "BBC One HD");
  ev[n++] = make_match("ev-fa4", "soccer", "eng.fa", "FA Cup", "Oxford United", "Leicester Sub-21", "", "", FXB "oxford-united-fc-logo.png", FXB "leicester-city-crest.png", 0, fx_hoje(15, 0, 1), "BBC One HD");
  ev[4].nEmissoras = 0;
  int pl = n;
  if (fx_pl) {
    ev[3] = make_match("ev-pl1", "soccer", "eng.1", "Premier League", "Liverpool", "Chelsea", "1", "0", FXB "liverpool-fc.png", FXB "chelsea-fc.png", 1, now - 4100, "Sky Sports");
    snprintf(ev[3].detalhe, sizeof ev[3].detalhe, "67'");
    ev[n++] = make_match("ev-pl2", "soccer", "eng.1", "Premier League", "Everton", "Leicester City", "", "", eve, FXB "leicester-city-crest.png", 0, fx_hoje(19, 0, 0), "Sky Sports");
    ev[n++] = make_match("ev-pl3", "soccer", "eng.1", "Premier League", "Manchester City", "Nottingham Forest", "", "", FXB "manchester-city-fc-badge.png", FXB "nottingham-forest-f-c-logo.png", 0, fx_hoje(16, 30, 1), "TNT Sports");
    ev[n++] = make_match("ev-pl4", "soccer", "eng.1", "Premier League", "Arsenal", "Tottenham", "", "", FXB "arsenal-fc.png", FXB "tottenham-hotspur.png", 0, fx_hoje(13, 0, 2), "Sky Sports");
  }
  fx_emissoras(&ev[0], "TNT Sports", "BBC One HD", "Sky Sports");
  fx_emissoras(&ev[1], "BBC One HD", "Sky Sports", "TNT Sports");
  snprintf(ev[2].detalhe, sizeof ev[2].detalhe, "90+4'");
  snprintf(ev[1].local, sizeof ev[1].local, "Memorial Stadium");
  snprintf(ev[1].cidade, sizeof ev[1].cidade, "Bristol");
  for (int i = 0; i < 5; i++) { /* forma: V V E D V / D V V E V */
    static const char *const P[5][4] = {{"2","0","0","1"}, {"1","0","2","0"}, {"1","1","3","1"}, {"0","1","1","1"}, {"3","1","1","0"}};
    char id[16];
    snprintf(id, sizeof id, "f-b%d", i);
    ev[n++] = make_match(id, "soccer", "eng.fa", "FA Cup", "Bristol Rovers", "Rival", P[i][0], P[i][1], bri, "", 2, fx_hoje(12, 0, -40 + 7 * i), "");
    snprintf(id, sizeof id, "f-c%d", i);
    ev[n++] = make_match(id, "soccer", "eng.fa", "FA Cup", "Cambridge United", "Rival", P[i][2], P[i][3], cam, "", 2, fx_hoje(12, 0, -39 + 7 * i), "");
  }
  free(eventos);
  eventos = calloc((size_t)n, sizeof *eventos);
  memcpy(eventos, ev, (size_t)n * sizeof *eventos);
  nEventos = n;
  eventosModalidade = 0;
  eventosIdioma = ajustes_idioma();
  snprintf(eventosLiga, sizeof eventosLiga, "eng.fa");

  for (int i = 0; i < 8; i++) {
    free(rowCache[i].eventos);
    rowCache[i] = (EspRowCache){.linha = -1};
  }
  const int LINHAS[5][4] = {{1, 6, 8, 7}, {3, fx_pl ? pl : -1, pl + 1, pl + 2}, {4, -1, -1, -1}, {0, -1, -1, -1}, {5, -1, -1, -1}};
  for (int l = 0; l < 5; l++) {
    rowCache[l] = (EspRowCache){.linha = l, .n = 0, .estado = 1, .dia = 8, .uso = 1, .desde = now, .eventos = calloc(4, sizeof *eventos)};
    for (int j = 0; j < (fx_so_um_fa ? 1 : 4) && LINHAS[l][j] >= 0; j++) rowCache[l].eventos[rowCache[l].n++] = ev[LINHAS[l][j]];
  }

  nClassif = 4;
  classifEstado = 1;
  classifModalidade = 0;
  snprintf(classifLiga, sizeof classifLiga, "uefa.europa");
  classifIdioma = ajustes_idioma();
  classifDesde = now;
  memset(classif, 0, sizeof classif);
  classif[0]=(EspClassif){.id="eve",.nome="Everton",.grupo="Grupo E",.pos=1,.jogos=4,.saldo=5,.pontos=10};
  classif[1]=(EspClassif){.id="sev",.nome="Sevilla FC",.grupo="Grupo E",.pos=2,.jogos=4,.saldo=2,.pontos=7};
  classif[2]=(EspClassif){.id="pao",.nome="PAOK",.grupo="Grupo E",.pos=3,.jogos=4,.saldo=-1,.pontos=4};
  classif[3]=(EspClassif){.id="usg",.nome="Union SG",.grupo="Grupo E",.pos=4,.jogos=4,.saldo=-6,.pontos=1};

  nStats = 5;
  statsModalidade = 0;
  snprintf(statsLiga, sizeof statsLiga, "uefa.europa");
  snprintf(statsEventoId, sizeof statsEventoId, "ev-live");
  statsIdioma = ajustes_idioma();
  statsDesde = now;
  memset(stats, 0, sizeof stats);
  snprintf(stats[0].rotulo, sizeof stats[0].rotulo, "Posse de bola");
  snprintf(stats[0].casa,   sizeof stats[0].casa,   "58%%");
  snprintf(stats[0].fora,   sizeof stats[0].fora,   "42%%");
  snprintf(stats[1].rotulo, sizeof stats[1].rotulo, "Finalizações");
  snprintf(stats[1].casa,   sizeof stats[1].casa,   "9");
  snprintf(stats[1].fora,   sizeof stats[1].fora,   "6");
  snprintf(stats[2].rotulo, sizeof stats[2].rotulo, "No alvo");
  snprintf(stats[2].casa,   sizeof stats[2].casa,   "4");
  snprintf(stats[2].fora,   sizeof stats[2].fora,   "2");
  snprintf(stats[3].rotulo, sizeof stats[3].rotulo, "Escanteios");
  snprintf(stats[3].casa,   sizeof stats[3].casa,   "7");
  snprintf(stats[3].fora,   sizeof stats[3].fora,   "4");
  snprintf(stats[4].rotulo, sizeof stats[4].rotulo, "Faltas");
  snprintf(stats[4].casa,   sizeof stats[4].casa,   "9");
  snprintf(stats[4].fora,   sizeof stats[4].fora,   "12");

  gs_sport = -1;
  gs_league = -1;
  gs_page = 0;
  gs_depth = 0;
  gs_revision = ~0u;
  esp_fixture_revision++;
}

/* --- Fixtures VOD --------------------------------------------------------- */
typedef struct { const char *nome; int pIdx; } FxVod;
static const FxVod SUSPENSE[8] = {
  {"O Poço 720p", 0}, {"Corredor 9", 1}, {"Rua sem Saída 4K", 2}, {"Inverno Longo", 3},
  {"Porto Frio", 4}, {"Órbita", 5}, {"Maré Alta", 6}, {"Cine Drive-in", 7}
};
static const FxVod DRAMA[8] = {
  {"A Herdeira", 4}, {"Linha Direta", 5}, {"Conselho", 6}, {"O Advogado", 7},
  {"Família Prado", 0}, {"Mãe e Filha", 1}, {"Recomeço", 2}, {"Café Central", 3}
};
typedef struct { int ep, min; const char *nome; } FxEp;
static const FxEp FALLOUT_T1[5] = {
  {1, 74, "O Fim"}, {2, 58, "O Alvo"}, {3, 59, "A Cabeça"}, {4, 51, "Os Ghouls"}, {5, 58, "O Passado"}
};
static const int FALLOUT_TEMPS[2] = {1, 2};
static int fallout_idx = -1;

static long long shot_prog_ms = 1765000000000ll;
static long long shot_prog_relogio(void) { return shot_prog_ms += 60000; }

static void vod_item_fill(G5Item *it, int kind, const char *grupo, const char *nome, const char *poster, int i) {
  *it = (G5Item){.kind = kind, .age = -1};
  snprintf(it->id, sizeof it->id, "%d", i + 1);
  snprintf(it->source, sizeof it->source, "xtream");
  snprintf(it->group, sizeof it->group, "%s", grupo);
  snprintf(it->name, sizeof it->name, "%s", nome);
  if (poster && poster[0]) snprintf(it->poster, sizeof it->poster, "%s", poster);
  snprintf(it->ext, sizeof it->ext, "mkv");
  snprintf(it->year, sizeof it->year, "2024");
}

static void semear_vod(void) {
  free(inventory);
  inventory = calloc(120, sizeof *inventory);
  assert(inventory);
  count = 0;
  char nome[64];
  for (int i = 0; i < 24; i++) {
    if (i < 8) vod_item_fill(&inventory[count], G5_MOVIE, "FILMES: Suspense", SUSPENSE[i].nome, art_vod_poster[SUSPENSE[i].pIdx], count);
    else { snprintf(nome, sizeof nome, "Suspense %d", i + 1); vod_item_fill(&inventory[count], G5_MOVIE, "FILMES: Suspense", nome, art_vod_poster[i % 8], count); }
    snprintf(inventory[count].genre, sizeof inventory[count].genre, "Suspense");
    count++;
  }
  for (int i = 0; i < 17; i++) {
    if (i < 8) vod_item_fill(&inventory[count], G5_MOVIE, "FILMES: Drama", DRAMA[i].nome, art_vod_poster[DRAMA[i].pIdx], count);
    else { snprintf(nome, sizeof nome, "Drama %d", i + 1); vod_item_fill(&inventory[count], G5_MOVIE, "FILMES: Drama", nome, art_vod_poster[i % 8], count); }
    snprintf(inventory[count].genre, sizeof inventory[count].genre, "Drama");
    count++;
  }
  /* O estado KxNf8 fixa o catálogo de filmes em 85 títulos nas categorias.
   * As fileiras abaixo da dobra completam a contagem sem alterar a primeira tela. */
  for (int i = 0; i < 43; i++) {
    snprintf(nome, sizeof nome, "Comédia %d", i + 1);
    vod_item_fill(&inventory[count], G5_MOVIE, "FILMES: Comédia", nome, art_vod_poster[i % 8], count);
    snprintf(inventory[count].genre, sizeof inventory[count].genre, "Comédia");
    count++;
  }
  for (int i = 0; i < 8; i++) {
    snprintf(nome, sizeof nome, "Série %d", i + 1);
    vod_item_fill(&inventory[count], G5_SERIES, "SERIES: Drama", nome, art_vod_poster[i % 8], count);
    count++;
  }
  /* Rua sem Saida (heroi V-01) */
  G5Item *rua = &inventory[2];
  snprintf(rua->backdrop, sizeof rua->backdrop, "%s", art_vod_hero[0]);
  snprintf(rua->rating, sizeof rua->rating, "7.6");
  rua->duration = 114; rua->age = 16;
  snprintf(rua->plot, sizeof rua->plot, "Um taxista aceita a última corrida da noite e descobre que o passageiro sabe demais sobre a cidade.");

  /* O Poco */
  G5Item *poco = &inventory[0];
  snprintf(poco->backdrop, sizeof poco->backdrop, "%s", art_vod_hero[1]);
  snprintf(poco->year, sizeof poco->year, "2023");
  snprintf(poco->rating, sizeof poco->rating, "6.9");
  poco->duration = 102; poco->age = 14;
  snprintf(poco->plot, sizeof poco->plot, "Uma engenheira desce ao fundo de um poço abandonado para buscar o irmão e encontra uma cidade inteira lá embaixo.");

  /* Fallout 4K (serie V-06) */
  fallout_idx = count;
  vod_item_fill(&inventory[count], G5_SERIES, "SERIES: Ficção científica", "Fallout 4K", art_vod_hero[2], count);
  G5Item *f = &inventory[count++];
  snprintf(f->backdrop, sizeof f->backdrop, "%s", art_vod_hero[2]);
  snprintf(f->genre, sizeof f->genre, "Ficção científica");
  snprintf(f->rating, sizeof f->rating, "8.4");
  f->age = 16;
  snprintf(f->plot, sizeof f->plot, "Duzentos anos depois do apocalipse, uma moradora de abrigo sai para a superfície e descobre um mundo hostil e estranho.");

  /* Perdido em Marte 4K (CW V-10) */
  vod_item_fill(&inventory[count], G5_MOVIE, "FILMES: Ficção científica", "Perdido em Marte 4K", art_vod_hero[3], count);
  G5Item *m = &inventory[count++];
  snprintf(m->backdrop, sizeof m->backdrop, "%s", art_vod_hero[3]);
  snprintf(m->year, sizeof m->year, "2015");
  snprintf(m->genre, sizeof m->genre, "Ficção científica");
  snprintf(m->rating, sizeof m->rating, "8.0");
  m->duration = 144; m->age = 12;
  snprintf(m->plot, sizeof m->plot, "Um astronauta dado como morto fica sozinho em Marte e precisa sobreviver até o próximo resgate.");

  total = count;
  source_loaded = 1;
  draft.name[0] = 0;
  build_groups();
}

static void progresso_limpar(void) {
  ProgRegistro r[PROG_MAX];
  int n = prog_ler(r, PROG_MAX);
  for (int i = 0; i < n; i++) prog_remover(r[i].chave);
}

static void vod_base(const char *tela, int foco) {
  if (episodes_mode && series_catalog) leave_episodes();
  nav = -1; vod_sidebar = 0; gv_side = 0; gv_side_v = 0; gv_side_t = 0;
  v21_lado_a = 0; v21_x0 = V21_M; catalog_group[0] = 0; query[0] = 0;
  memset(vod_focus_ids, 0, sizeof vod_focus_ids);
  memset(vod_focus, 0, sizeof vod_focus);
  vod_scroll = vod_scroll_v = 0;
  go(tela);
  vod_filter();
  for (int r = 0; r < vod_rows; r++) { vod_layout[r].scroll = 0; vod_layout[r].velocity = 0; }
  focus = foco;
  vod_return_focus = foco;
  vod_hero = foco >= VOD_ITEM ? foco - VOD_ITEM : 0;
  v21_vm7_modo = 1; v21_vm7_dir = 1; v21_vm7_ms = v21_vm7_dur();
  v21_cena_reset();
  v21_capturar_cena = 1;
}

static int vod_pos_nome(const char *nome) {
  int de = vod_rows && v21_cw(&vod_layout[0]) ? vod_layout[0].count : 0;
  for (int p = de; p < vod_size; p++) {
    G5Item *it = vod_item(vod_order[p]);
    if (it && !strcmp(it->name, nome)) return p;
  }
  return 0;
}

static void op4_responde(int ok, const FxEp *eps, int n) {
  assert(atomic_load(&busy) && operation == 4);
  worker_nseasons = 2;
  memcpy(worker_seasons, FALLOUT_TEMPS, sizeof FALLOUT_TEMPS);
  worker_ok = ok;
  staging_count = 0;
  if (ok) {
    staging = calloc(n > 0 ? n : 1, sizeof *staging);
    assert(staging);
    for (int i = 0; i < n; i++) {
      vod_item_fill(&staging[i], G5_EPISODE, "", eps[i].nome, art_vod_hero[2], i);
      staging[i].episode = eps[i].ep;
      staging[i].season = worker_season;
      staging[i].duration = eps[i].min;
    }
    staging_count = n;
  }
  atomic_store_explicit(&ready, 1, memory_order_release);
  g5ui_update();
  assert(!atomic_load(&busy));
}

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : "/tmp/f05-onda2-shots";
  const char *adir = argc > 2 ? argv[2] : "/tmp/f05-onda2-art";
  mkdir(dir, 0755);
  snprintf(fk_dvr_dir, sizeof fk_dvr_dir, "%s", adir);

  {
    time_t r = time(NULL);
    struct tm t;
    setenv("TZ", "UTC", 1);
    tzset();
    gmtime_r(&r, &t);
    t.tm_hour = 21; t.tm_min = 33; t.tm_sec = 0;
    shot_agora = timegm(&t);
  }

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __linux__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *w = SDL_CreateWindow("Fluxo 05 Onda 2 Shots", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(w);
  assert(SDL_GL_CreateContext(w));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);

  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");
  esportesui_recursos("deploy/app/art");

  const char *dadosDir = getenv("NUVIO_DADOS");
  assert(dadosDir && dadosDir[0]);
  dados_iniciar(dadosDir);
  ajustes_acento_entrada(AJ_ACENTO_ENTRADA_PADRAO); /* $accent das pranchas */
  dados_gravar("ajustes.txt",
               "idioma 0\nidiomaAutoLocal 0\nselected_theme 24\n"
               "escalaTextoLocal 2\nescalaTextoVersaoLocal 1\nguiaDiasLocal 1\n");
  ajustes_dir(dadosDir);
  gfx_escala_txt_definir(ajustes_escala_texto());
  ajustes_definir_vidro(!getenv("NUVIO_SHOT_SOLIDO"));
  printf("[f05-shot] material: %s\n", ajustes_vidro() ? "vidro" : "solido");
  ajustes_definir_guia_previa_sem_som(1);
  assert(ajustes_idioma() == 0);

  gerar_artes_sinteticas(adir);
  copiar_artes_vod_referencia();
  copiar_arquivo("../componentes2.lib-assets-2/tcl-ep2.jpg", art_live_bg);
  copiar_arquivo("../componentes2.lib-assets-2/tcl-ep2.jpg", art_mv_bg[0]);
  copiar_arquivo("../componentes2.lib-assets-2/football-loop.mp4.png", art_mv_bg[1]);
  copiar_arquivo("../componentes2.lib-assets-2/basketball-loop.mp4.png", art_mv_bg[2]);
  copiar_arquivo("../componentes2.lib-assets-2/motorsport-loop.mp4.png", art_mv_bg[3]);
  copiar_arquivo("../componentes2.lib-assets-2/everton.png", art_team[0]);
  copiar_arquivo("../componentes2.lib-assets-2/sevilla.png", art_team[1]);
  context();
  {
    const char *nomes[] = {"Marina"};
    setenv("NUVIO_AJ_QUADROS", "1", 1);
    perfis_teste_definir(nomes, NULL, 1, 1);
    unsetenv("NUVIO_AJ_QUADROS");
  }
  snprintf(fk_comp[0].celId, sizeof fk_comp[0].celId, "cel-marina");
  snprintf(fk_comp[0].nome, sizeof fk_comp[0].nome, "Marina");
  fk_comp[0].online = 1;
  fk_comp[0].visivel = 1;
  gd_vivo_fixture = 1;

  /* semear_esportes para o relogio em 15h33 e troca nomes, logos e EPG do Guia:
   * as cenas do Guia, do DVR e do VOD voltam a 21h33 com a programacao delas. */
  time_t fx_agora_guia = shot_agora;
  semear_esportes();
  shot_agora = fx_agora_guia;
  semear_guia(1, 0);
  semear_dvr(1);
  semear_vod();
  prog_definir_relogio(shot_prog_relogio);

  /* =========================================================================
   * 1. GUIA & DOCA (G-01, G-02, G-04, G-07, G-08, G-10, G-11, G-14, G-15)
   * ========================================================================= */
  if (quer("G-01")) { base_guia("grade"); captura_guia(w, dir, "G-01", 40); }
  if (quer("G-02")) {
    /* G-02 (hRnRR): Grade com doca alta (y=147) e foco na celula ao vivo (F05-P0-01). */
    base_guia("grade");
    gd_doca_alta = 1;
    gd_doca_p = 1.0f;
    gd_doca_rampa.p = 1.0;
    gd_doca_rampa.alvo = 1;
    gv_zone = 0;
    gv_lin = 0;
    captura_guia(w, dir, "G-02", 40);
  }
  if (quer("G-04")) {
    base_guia("grade");
    for (int f = 0; f < 4; f++) { quadro_guia(); SDL_GL_SwapWindow(w); }
    abre_folha("opcoes", 5121);
    captura_guia(w, dir, "G-04", 45);
  }
  if (quer("G-07")) {
    base_guia("grade");
    snprintf(gv_numero, sizeof gv_numero, "102");
    gv_go("numero");
    gv_folha_t = 1;
    for (int f = 0; f < 40; f++) {
      gv_numero_desde = SDL_GetTicks() - (Uint32)(GD_IRCANAL_MS * 0.35f);
      quadro_guia();
      if (f == 39) salvar(dir, "G-07");
      SDL_GL_SwapWindow(w);
      SDL_Delay(6);
    }
    gv_numero_desde = 0;
    gv_voltar();
  }
  if (quer("G-08")) {
    base_guia("grade");
    abre_folha("busca-tv", 5150);
    snprintf(query, sizeof query, "sport");
    gd_achou_q[0] = 1;
    captura_guia(w, dir, "G-08", 40);
  }
  if (quer("G-10")) {
    semear_guia(0, 0);
    for (int i = 0; i < nCanais; i++) canais[i].epg = -1;
    shot_epg_carregando = 1;
    base_guia("grade");
    captura_guia(w, dir, "G-10", 40);
    shot_epg_carregando = 0;
    semear_guia(1, 0);
  }
  if (quer("G-11")) {
    ltvF[0].deCache = ltvF[0].semResposta = 1;
    ltvF[0].saude = LTV_SAUDE_FORA;
    ltvF[0].atualizada = (long long)(shot_agora - 83 * 60);
    base_guia("grade");
    gv_zone = 7;
    focus = 1710;
    captura_guia(w, dir, "G-11", 40);
    ltvF[0].deCache = ltvF[0].semResposta = 0;
    ltvF[0].saude = LTV_SAUDE_OK;
    ltvF[0].atualizada = (long long)(shot_agora - 240);
  }
  if (quer("G-14")) { base_guia("grade"); abre_folha("canal-opcoes", 1927); captura_guia(w, dir, "G-14", 45); }
  if (quer("J-22")) { base_guia("grade"); abre_folha("opcoes", 5121); gd_op_sub = 5121; focus = 5126; captura_guia(w, dir, "J-22", 45); gd_op_sub = 0; }
  if (quer("J-25")) { base_guia("grade"); abre_folha("canal-opcoes", 1927); gd_canal_sub = 1; focus = 5170; captura_guia(w, dir, "J-25", 45); gd_canal_sub = 0; }
  if (quer("J-ajustes")) { base_guia("grade"); abre_folha("ajustes", 1947); captura_guia(w, dir, "J-ajustes", 45); }
  if (quer("G-15")) {
    semear_guia(1, 1);
    base_guia("grade");
    abre_folha("epg-saude", 1970);
    captura_guia(w, dir, "G-15", 45);
    semear_guia(1, 0);
  }

  /* =========================================================================
   * 2. LIVE PLAYER / TIMESHIFT / MINHA NOITE / LEMBRETE (D-05, D-06, D-07, E-04)
   * ========================================================================= */
  if (quer("D-05") || quer("D-05-atraso") || quer("D-06") || quer("D-06-mais")) {
    time_t h = shot_agora - shot_agora % 3600;
    AoVivoOsd osd;
    memset(&osd, 0, sizeof osd);
    osd.nome = "HBO HD";
    osd.categoria = "Filmes";
    osd.logo = "../images/f05/logos/hbo-tv-white.png";
    osd.numero = 101;
    osd.total = 24;
    osd.favorito = 0;
    snprintf(osd.res, sizeof osd.res, "HD");
    osd.epg.temAgora = 1;
    osd.epg.temProx = 1;
    snprintf(osd.epg.agoraTit, sizeof osd.epg.agoraTit, "The Last of Us");
    snprintf(osd.epg.proxTit, sizeof osd.epg.proxTit, "Dune: Prophecy");
    osd.epg.agoraIni = h;
    osd.epg.agoraFim = h + 65 * 60;
    osd.epg.proxIni = h + 65 * 60;
    osd.epg.progresso = 33.0f / 65.0f;

    if (quer("D-05")) {
      /* D-05 (GB1bq): sessao pausada com selo Pausado e foco em Retomar (F05-P1-04). */
      osd.pausado = 1;
      osd.atrasoS = 134;
      osd.janelaS = 1800;
      osd.tsUsbEstado = 1;
      osd.nBotoes = botoes_reais(osd.botoes, 1);
      osd.foco = 0;
      for (int f = 0; f < 30; f++) {
        SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
        glClearColor(0.031f, 0.035f, 0.043f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
        pintar_fundo_cheio(art_live_bg);
        aovivo_osd_desenhar(&osd, 1.0f);
        plrilha_desenhar(SDL_GetTicks());
        if (f == 29) salvar(dir, "D-05");
        SDL_GL_SwapWindow(w); SDL_Delay(6);
      }
    }
    if (getenv("NUVIO_SHOT_SO") && !strcmp(getenv("NUVIO_SHOT_SO"), "D-05-atraso")) {
      /* s7FBCc: tocando atrasado, com Pausar no lugar de Retomar. */
      osd.pausado = 0; osd.atrasoS = 134; osd.janelaS = 1800; osd.tsUsbEstado = 1;
      osd.nBotoes = botoes_reais(osd.botoes, 1); osd.foco = 0;
      for (int f = 0; f < 30; f++) {
        SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
        glClearColor(0.031f, 0.035f, 0.043f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
        pintar_fundo_cheio(art_live_bg);
        aovivo_osd_desenhar(&osd, 1.0f);
        plrilha_desenhar(SDL_GetTicks());
        if (f == 29) salvar(dir, "D-05-atraso");
        SDL_GL_SwapWindow(w); SDL_Delay(6);
      }
    }
    if (quer("D-06") || quer("D-06-mais")) {
      /* D-06-mais: o foco na 4a acao revela as outras da fileira. */
      int mais = getenv("NUVIO_SHOT_SO") && !strcmp(getenv("NUVIO_SHOT_SO"), "D-06-mais");
      /* D-06 (K5fgf): sem USB, exibe Pausar, Guia, Canal +, Canal - (P2-03). */
      osd.pausado = 0;
      osd.atrasoS = 0;
      osd.janelaS = 0;
      osd.tsUsbEstado = 2; /* Sem USB: icone aj_usb + aviso padronizado */
      osd.nBotoes = botoes_reais(osd.botoes, 0);
      osd.foco = mais ? 3 : 0;
      for (int f = 0; f < 30; f++) {
        SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
        glClearColor(0.031f, 0.035f, 0.043f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
        pintar_fundo_cheio(art_live_bg);
        aovivo_osd_desenhar(&osd, 1.0f);
        plrilha_desenhar(SDL_GetTicks());
        if (f == 29) salvar(dir, mais ? "D-06-mais" : "D-06");
        SDL_GL_SwapWindow(w); SDL_Delay(6);
      }
    }
  }

  /* LT-15: numero, zapping e erro do canal, sem prancha propria (seguem G-07 e
   * D-05). So saem pedidos pelo nome: o lote continua com os 51 PNGs de sempre. */
  { const char *so = getenv("NUVIO_SHOT_SO");
    static const char *LT[] = {"LT-15-numero", "LT-15-meio", "LT-15-sem-canal", "LT-15-zap", "LT-15-salto", "LT-15-erro", "LT-15-largura"};
    for (int i = 0; so && i < 7; i++) if (!strcmp(so, LT[i])) {
      const char *logo = "../images/f05/logos/hbo-tv-white.png";
      int n = i == 1 ? 3 : 60;
      for (int f = 0; f < n; f++) {
        SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
        glClearColor(0.031f, 0.035f, 0.043f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
        pintar_fundo_cheio(art_live_bg);
        if (i <= 1) { aovivo_numero_contexto(logo, 0.62f); aovivo_numero_desenhar("1 0 1", "HBO HD", "", 1.0f); }
        else if (i == 2) { aovivo_numero_contexto(NULL, 0.62f); aovivo_numero_desenhar("9 9 9", NULL, "", 1.0f); }
        else if (i <= 4 || i == 6) {
          /* LT-15-largura: nome curto por 50 quadros e o comprido nos ultimos: a caixa vai em mola. */
          int longo = i == 4 || (i == 6 && f >= n - 4);
          AoVivoBanner b; memset(&b, 0, sizeof b);
          b.nome = longo ? "National Geographic Wild UHD Leste" : "HBO HD"; b.logo = logo; b.agoraTit = "The Last of Us";
          b.numero = 101; b.salto = longo ? 3 : 1;
          aovivo_banner_desenhar(&b, 1.0f);
        } else {
          aovivo_erro_foco(0);
          aovivo_erro_desenhar("HBO HD", logo, "", "", 1.0f);
        }
        aovivo_troca_fechar(1.0f);
        plrilha_desenhar(SDL_GetTicks());
        if (f == n - 1) salvar(dir, LT[i]);
        SDL_GL_SwapWindow(w); SDL_Delay(12);
      }
    }
  }

  if (quer("D-07")) {
    char art_mn[768];
    snprintf(art_mn, sizeof art_mn, "%s/minha-noite.jpg", art_dir);
    copiar_arquivo(art_vod_hero[0], art_mn);
    copiar_arquivo("../componentes2.lib-assets-2/MOBLD_US_S02_THM_16x9_1920x1080_NoLogo_NB.jpg", art_mn);
    for (int f = 0; f < 25; f++) {
      SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
      glClearColor(0.031f, 0.035f, 0.043f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
      pintar_fundo_cheio(art_mn);
      f05_shot_render_d07(SDL_GetTicks());
      if (f == 24) salvar(dir, "D-07");
      SDL_GL_SwapWindow(w); SDL_Delay(6);
    }
  }

  /* A prancha usa 21h33 no Guia e no Match Center e 15h33 em Esportes. */
  time_t fx_antes_e04 = shot_agora;
  shot_agora = fx_hoje(15, 33, 0);
  if (quer("E-04")) {
    Uint32 t0 = SDL_GetTicks();
    glem_abrir_sessao();
    glem_definir_autosintonia(1);
    glem_teste_autosintonia("Everton × Sevilla FC", "BBC One HD", "c103", t0);
    assert(glem_cartao_aberto() && glem_teste_foco() == 1);
    for (int f = 1; f <= 30; f++) {
      Uint32 cur = t0 + (Uint32)(f == 30 ? 2000 : f * 66);
      glem_passo(0.016f, cur);
      SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
      glClearColor(0.031f, 0.035f, 0.043f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
      pintar_fundo_cheio(art_live_bg);
      glem_desenhar(cur);
      if (f == 30) salvar(dir, "E-04");
      SDL_GL_SwapWindow(w); SDL_Delay(6);
    }
    glem_abrir_sessao();
  }

  /* =========================================================================
   * 3. MULTIVIEW, DVR & COMPANION (M-01..03, M-06, D-01, D-01-confirm, D-02, D-04a, D-04c)
   * ========================================================================= */
  shot_agora = fx_hoje(21, 33, 0);
  if (quer("M-01") || quer("M-02") || quer("M-03") || quer("M-04") || quer("M-05") || quer("M-06") || quer("T8")) {
    FX_CH[1].p[0] = "Futebol de sexta"; FX_CH[1].p[1] = "Análise pós-jogo";
    semear_guia(1, 0);
  }
  if (quer("CT")) {
    base_guia("cartoes"); gv_zone = 6; gd_cart_lado = 1; gd_cart_lin = 0; captura_guia(w, dir, "CT-hbo", 45);
    gk_seta(SDLK_DOWN); captura_guia(w, dir, "CT-mov-a", 5); captura_guia(w, dir, "CT-mov-b", 6); captura_guia(w, dir, "CT-sky", 45);
    gd_cart_lado = 0; gv_card = 4; captura_guia(w, dir, "CT-categoria", 45);
    base_guia("grade"); gd_cart_t = 0; captura_guia(w, dir, "CT-grade", 45);
  }
  if (quer("M-01")) { semear_multiview(2); captura_guia(w, dir, "M-01", 35); }
  if (quer("T8")) {
    semear_multiview(2);
    for (int f = 0; f < 35; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    tex_obter(art_mv_bg[2]);
    for (int f = 0; f < 20; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    captura_pose(w, dir, "T8-000");
    {
      G5Item espn = mv_items[0];
      mv_boxes_step(SDL_GetTicks());   /* como o OK na pilula: congela a pose antes de trocar */
      snprintf(espn.id, sizeof espn.id, "c111");
      snprintf(espn.name, sizeof espn.name, "ESPN");
      snprintf(espn.poster, sizeof espn.poster, "%s", art_mv_bg[2]);
      mv_items[2] = espn;
      snprintf(mv_fonte[2], sizeof mv_fonte[2], "fixture0");
      mv_disp[2] = mvctl.slot[2].estado = G5_MV_TOCANDO;
      mode = mv_count = 3;
      snprintf(screen, sizeof screen, "multiview-3");
      nav = -1;
      focus = 801;
      mv_born[2] = SDL_GetTicks();
      mv_boxes_step(mv_box_ms);        /* t = 0, com origem nas caixas visiveis */
      quadro_guia();
      for (int i = 0; i < 3; i++) mv_box[i].x.t_ms = mv_box[i].y.t_ms = mv_box[i].w.t_ms = mv_box[i].h.t_ms = 0.0;
      SDL_Delay(60);
      mv_box_ms = SDL_GetTicks() - 60;
      mv_born[2] = SDL_GetTicks() - 60;
      quadro_guia();
      salvar(dir, "T8-060");
      captura_guia(w, dir, "T8-320", 40);
    }
  }
  if (quer("M-02")) {
    /* M-02 (AiYeE): foco no quadro B (1) enquanto audio segue no quadro A (0) (P2-04). */
    semear_multiview(3);
    mv_main = 0;
    focus = 1;
    captura_guia(w, dir, "M-02", 35);
  }
  if (quer("M-03")) {
    /* M-03 (yRNV4): foco + audio no quadro C (2) (P2-04). */
    semear_multiview(4);
    mv_main = 2;
    focus = 2;
    captura_guia(w, dir, "M-03", 35);
  }
  if (quer("M-04")) {
    shot_extras = 0;
    semear_multiview(2);
    mv_disp[1] = mvctl.slot[1].estado = G5_MV_SEM_DECODER;
    mv_items[1].poster[0] = 0;
    focus = 1;
    captura_guia(w, dir, "M-04", 35);
    assert(mode == 2 && focus == 1 && mv_disp[1] == G5_MV_SEM_DECODER);
    shot_extras = 3;
  }
  if (quer("M-05")) {
    /* M-05 (H8xG2V): 2x2 com a quarta vaga vazia. */
    semear_multiview(4);
    memset(&mv_items[3], 0, sizeof mv_items[3]);
    mv_count = 3;
    mv_fonte[3][0] = 0;
    mv_disp[3] = mvctl.slot[3].estado = G5_MV_VAZIO;
    focus = 3;
    captura_guia(w, dir, "M-05", 35);
    assert(focus == 3 && !mv_items[3].id[0]);
  }
  if (quer("M-06")) {
    shot_extras = 0;
    semear_multiview(2);
    mv_disp[1] = mvctl.slot[1].estado = G5_MV_SEM_DECODER;
    mv_target = 1;
    memset(mv_alts, 0, sizeof mv_alts); mv_nalt = 1;
    snprintf(mv_alts[0].it.name, sizeof mv_alts[0].it.name, "Sky Sports HD");
    snprintf(mv_alts[0].fonte_nome, sizeof mv_alts[0].fonte_nome, "Xtream");
    go("multiview-slot");
    focus = 852; /* Tornar principal */
    mv_slot_ilha_ativo = 0;
    gd_ilha_forma_a = 0; /* resto do recolhimento de Opcoes: a Ilha do quadro nao pode herdar */
    captura_guia(w, dir, "M-06", 45);
    /* Folhas do Multiview sem prancha propria, na mesma Ilha. */
    shot_extras = 3;
    snprintf(mv_alts[1].fonte_nome, sizeof mv_alts[1].fonte_nome, "Lista M3U"); mv_alts[1].cap = 1; mv_alts[1].disabled = 1; mv_nalt = 2;
    go("multiview-fonte"); focus = 860; captura_guia(w, dir, "MV-fonte", 45);
    go("multiview-slot"); focus = 850; g5ui_open("multiview-escolher"); mv_target = 1;
    for (int k = 0; k < 6; k++) { quadro_guia(); SDL_GL_SwapWindow(w); }
    gv_event_mv_baixo(3); captura_guia(w, dir, "MV-escolher", 45);
    go("multiview-2"); go("multiview-limite"); focus = 810; captura_guia(w, dir, "MV-limite", 45);
    shot_extras = 3; mv_nalt = 0;
    go("multiview-2");
  }

  shot_agora = fx_antes_e04;
  semear_guia(1, 0);
  if (quer("D-01")) {
    semear_dvr(1);
    dvr_conf_reset();
    base_guia("grade");
    abre_folha("dvr-lista", 2900);
    quadro_guia(); SDL_GL_SwapWindow(w);
    assert(focus == 2900);
    gv_event(SDLK_DOWN, 0);
    gv_event(SDLK_DOWN, 0);
    captura_guia(w, dir, "D-01", 45);
    assert(focus == 2910);
    dvr_aberto = 0;
  }
  /* So pelo nome: sete agendamentos encerrados acima do que esta gravando. O
   * foco de chegada precisa aparecer inteiro na folha. */
  if (getenv("NUVIO_SHOT_SO") && !strcmp(getenv("NUVIO_SHOT_SO"), "D-01-encerrados")) {
    semear_dvr(1);
    fk_ag[7] = fk_ag[0];
    for (int i = 0; i < 7; i++) {
      fk_ag[i] = fk_ag[7];
      fk_ag[i].ini -= (7 - i) * 86400; fk_ag[i].fim -= (7 - i) * 86400;
      fk_ag[i].estado = DVR_AG_CONCLUIDO;
    }
    fk_nag = 8;
    dvr_conf_reset();
    base_guia("grade");
    abre_folha("dvr-lista", 2907);
    captura_guia(w, dir, "D-01-encerrados", 90);
    assert(focus == 2907);
    printf("D-01-encerrados linha y %.0f..%.0f folha ate %.0f\n", dvr_item_y[7] - dvr_scroll,
           dvr_item_y[7] + dvr_item_h[7] - dvr_scroll, GD_FUNDO);
    assert(dvr_item_y[7] + dvr_item_h[7] - dvr_scroll <= GD_FUNDO);
    dvr_aberto = 0;
  }
  if (quer("D-01-confirm")) {
    semear_dvr(1);
    base_guia("grade");
    abre_folha("dvr-lista", 2920);
    dvr_conf_abrir(&fk_gr[0], 0);
    assert(dvr_conf_ativo && focus == GV_DVR_ID_CONF_CANCEL);
    captura_guia(w, dir, "D-01-confirm", 45);
    dvr_conf_reset();
    dvr_aberto = 0;
  }
  /* PIN aberto a partir de uma folha do Guia: Voltar tira o PIN da tela. */
  if (quer("PIN-volta")) {
    base_guia("grade"); abre_folha("ajustes", 1930); captura_guia(w, dir, "PIN-antes", 30);
    want_pin(1); captura_guia(w, dir, "PIN-aberto", 40);
    pg_tras(); captura_guia(w, dir, "PIN-volta", 40);
    assert(!strcmp(screen, "ajustes") && !modal_sai[0]);
  }
  if (quer("D-02")) {
    semear_dvr(0);
    dvr_conf_reset();
    base_guia("grade");
    abre_folha("dvr-lista", GV_DVR_ID_VOLTAR);
    captura_guia(w, dir, "D-02", 45);
    dvr_aberto = 0;
    semear_dvr(1);
  }
  if (quer("D-03")) {
    fk_dvr_sup = 0;
    dvr_conf_reset();
    base_guia("grade");
    abre_folha("dvr-lista", GV_DVR_ID_VOLTAR);
    captura_guia(w, dir, "D-03", 45);
    assert(focus == GV_DVR_ID_VOLTAR && !strcmp(screen, "dvr-lista"));
    dvr_aberto = 0;
    fk_dvr_sup = 1;
  }
  if (quer("D-04a")) {
    base_guia("grade");
    gv_edremoto_sessao(1);
    snprintf(gv_ed_nome, sizeof gv_ed_nome, "Marina");
    gv_ed_modo = GV_ED_ENVIADO;
    gv_ed_convite_ativo = 1;
    gv_ed_seq++;
    gv_go("edremoto-tv");
    focus = GV_ED_ID_QR;
    gv_folha_t = 1;
    gv_veu_raw = 1;
    for (int f = 0; f < 45; f++) {
      gv_ed_envio_ms = SDL_GetTicks() - (Uint32)(GV_ED_ENVIO_MS * (1.0f - 380.0f / 584.0f));
      quadro_guia();
      if (f == 44) salvar(dir, "D-04a");
      SDL_GL_SwapWindow(w); SDL_Delay(6);
    }
    gv_ed_cancelar_convite();
    gv_voltar();
  }
  if (quer("D-04c")) {
    base_guia("grade");
    gv_edremoto_sessao(1);
    snprintf(gv_ed_nome, sizeof gv_ed_nome, "Marina");
    gv_ed_modo = GV_ED_QR;
    gv_ed_convite_ativo = 0;
    gv_ed_seq++;
    gv_go("edremoto-tv");
    focus = 2942;
    gv_folha_t = 1;
    gv_veu_raw = 1;
    captura_guia(w, dir, "D-04c", 45);
    gv_voltar();
  }
  if (quer("D-04b") || quer("D-04d")) {
    for (int venceu = 0; venceu < 2; venceu++) {
      const char *cod = venceu ? "D-04d" : "D-04b";
      if (!quer(cod)) continue;
      base_guia("grade");
      gv_edremoto_sessao(1);
      snprintf(gv_ed_nome, sizeof gv_ed_nome, "%s", venceu ? "" : "Marina");
      gv_ed_modo = GV_ED_QR_AVISO;
      gv_ed_convite_ativo = 0;
      gv_ed_seq++;
      gv_go("edremoto-tv");
      focus = 2942;
      gv_folha_t = 1;
      gv_veu_raw = 1;
      if (venceu) edremoto_encerrar();
      captura_guia(w, dir, cod, 45);
      gv_voltar();
    }
  }
  if (quer("D-08")) {
    char cod[40] = "", lote[400];
    time_t exp = 0;
    int usado = 0;
    base_guia("grade");
    gv_edremoto_sessao(1);
    edremoto_codigo_atual(cod, sizeof cod, &exp, &usado);
    snprintf(lote, sizeof lote,
             "{\"codigo\":\"%s\",\"edicoes\":[{\"id\":\"c101\",\"nome\":\"HBO\"},"
             "{\"id\":\"c102\",\"oculto\":true},{\"id\":\"c103\",\"oculto\":true}]}", cod);
    edremoto_aplicar_lote(lote, 0);
    gv_ed_modo = GV_ED_REVISAR;
    gv_ed_convite_ativo = 0;
    gv_ed_seq++;
    gv_go("edremoto-tv");
    focus = 2940;
    gv_folha_t = 1;
    gv_veu_raw = 1;
    captura_guia(w, dir, "D-08", 45);
    edremoto_descartar();
    gv_voltar();
  }

  /* =========================================================================
   * 4. ESPORTES & MATCH CENTER (E-01, E-02, E-03, E-05, C-01, C-03, C-06, C-08)
   * ========================================================================= */
  time_t fx_agora_antes = shot_agora;
  fx_hora_esportes = 15;
  if (quer("M-11")) {
    /* Jogos ao vivo: quatro quadros com placar. */
    semear_esportes(); semear_multiview(4);
    static const char *const nm[4][2] = {{"Everton","Sevilla FC"},{"Liverpool","Arsenal"},{"City","Forest"},{"Chelsea","Leicester"}};
    static const char *const pt[4][3] = {{"1","0","67'"},{"2","2","71'"},{"0","1","55'"},{"1","0","38'"}};
    for (int i = 0; i < 4; i++) {
      EspEvento *e = &mv_jogo[i]; memset(e, 0, sizeof *e); e->nParticipantes = 2; e->estado = 1; snprintf(e->id, sizeof e->id, "g%d", i);
      snprintf(e->detalhe, sizeof e->detalhe, "%s", pt[i][2]);
      for (int k = 0; k < 2; k++) { snprintf(e->participantes[k].nome, 40, "%s", nm[i][k]); snprintf(e->participantes[k].sigla, 4, "%s", nm[i][k]); snprintf(e->participantes[k].pontos, 8, "%s", pt[i][k]); }
      snprintf(mv_jogo_canal[i], sizeof mv_jogo_canal[0], "%s", mv_items[i].id);
    }
    focus = 0; captura_guia(w, dir, "M-11", 60);
    memset(mv_jogo_canal, 0, sizeof mv_jogo_canal); mv_fixture_arte = 0;
  }
  if (quer("D-19") || quer("D-20") || quer("D-21") || quer("E-26")) {
    /* Do arquivo do canal: o que ja passou, dois na mesma hora e o jogo pelo meio. */
    EpgProg p = { 0 };
    semear_esportes(); semear_dvr(1); base_guia("grade");
    p.ini = shot_agora - 4 * 3600; p.fim = p.ini + 45 * 60; p.titulo = "The Bear";
    aq_abrir_passou("c104", "TNT S\xc3\xa9ries", &p); gv_folha_t = 1; aq.dias = 7; aq.nprox = 1; aq.prox.ini = shot_agora + 6 * 86400; focus = AQ_ID + 1;
    captura_guia(w, dir, "D-20", 60);
    aq.modo = AQ_CHOQUE; aq.teto = 1; aq.guardar = 1; aq.podeNovo = 3; aq.podeOutro = 0; aq.outro = fk_ag[1];
    aq.outro.ini = shot_agora + 86400; aq.outro.fim = aq.outro.ini + 7500; snprintf(aq.outro.titulo, sizeof aq.outro.titulo, "Everton \xc3\x97 Chelsea"); snprintf(aq.outro.canalNome, sizeof aq.outro.canalNome, "Sky Sports");
    aq.ini = aq.outro.ini + 1200; aq.fim = aq.ini + 7500; snprintf(aq.titulo, sizeof aq.titulo, "Leicester \xc3\x97 Forest"); snprintf(aq.nome, sizeof aq.nome, "TNT Sports");
    focus = AQ_ID; captura_guia(w, dir, "D-19", 40);
    { const EspEvento *e = NULL;
      for (int i = 0; i < esportes_catalogo_n() && !e; i++) for (int k = 0; k < esportes_catalogo_eventos_n(i) && !e; k++) if (esportes_catalogo_evento(i, k)->nParticipantes == 2 && esportes_catalogo_evento(i, k)->estado == 1) e = esportes_catalogo_evento(i, k);
      if (e) { aq.modo = AQ_JOGO; aq.ev = *e; aq.ini = shot_agora - 4000; snprintf(aq.titulo, sizeof aq.titulo, "%s \xc3\x97 %s", e->participantes[0].nome, e->participantes[1].nome); focus = AQ_ID; captura_guia(w, dir, "E-26", 40); } }
    base_guia("grade");
    fk_nag = 3; fk_ag[2] = fk_ag[1]; fk_ag[1] = fk_ag[0]; memset(&fk_ag[0], 0, sizeof fk_ag[0]);
    snprintf(fk_ag[0].canalId, sizeof fk_ag[0].canalId, "c104"); snprintf(fk_ag[0].canalNome, sizeof fk_ag[0].canalNome, "TNT Sports"); snprintf(fk_ag[0].titulo, sizeof fk_ag[0].titulo, "The Bear");
    snprintf(fk_ag[0].arquivo, sizeof fk_ag[0].arquivo, "/tmp/x.ts"); fk_ag[0].ini = shot_agora - 14400; fk_ag[0].fim = fk_ag[0].ini + 2700; fk_ag[0].estado = DVR_AG_GRAVANDO;
    fk_ag[0].doArquivo = 1; fk_ag[0].bytes = 1700000000ull; fk_ag[0].durS = 2700; fk_ag[0].feitoS = 1530;
    abre_folha("dvr-lista", 2900); captura_guia(w, dir, "D-21", 90);
    dvr_aberto = 0; semear_dvr(0);
  }
  if (quer("D-16") || quer("D-17") || quer("D-18") || quer("D-22")) {
    /* Gravar: o jogo, o time, a serie; e a pagina de quem grava sempre. */
    semear_esportes(); semear_dvr(1);
    base_guia("grade");
    { const EspEvento *e = NULL; for (int i = 0; i < esportes_favoritos_n() && !e; i++) if (esportes_favoritos_evento(i)->nParticipantes == 2) e = esportes_favoritos_evento(i);
      for (int i = 0; i < esportes_catalogo_n() && !e; i++) for (int k = 0; k < esportes_catalogo_eventos_n(i) && !e; k++) if (esportes_catalogo_evento(i, k)->nParticipantes == 2) e = esportes_catalogo_evento(i, k);
      if (e) {
        gr_abrir_jogo(e); gv_folha_t = 1; focus = GR_ID + 1; captura_guia(w, dir, "D-16", 60);
        gr_ativar(); captura_guia(w, dir, "D-17", 40);
        dvrregra_salvar(&gr.r);
        gr.passo = 0; gr_tecla(SDLK_ESCAPE);
      } }
    base_guia("grade");
    { EpgProg p = { 0 }; guia_programa_agora("c103", shot_agora, &p);
      gr_abrir_programa("c103", "BBC One HD", p.titulo ? p.titulo : "Severance", shot_agora - 1800, shot_agora + 1900); gv_folha_t = 1; focus = GR_ID + 1;
      captura_guia(w, dir, "D-18", 60);
      dvrregra_salvar(&gr.r); }
    base_guia("grade"); gr_sempre_abrir(); gv_folha_t = 1; captura_guia(w, dir, "D-22", 60);
    gr_ativar(); captura_guia(w, dir, "D-24", 40);
    base_guia("grade"); abre_folha("dvr-lista", GV_DVR_ID_REGRAS); captura_guia(w, dir, "D-22-lista", 90);
    while (dvrregra_n()) dvrregra_remover(0);
    dvr_aberto = 0; semear_dvr(0);
  }
  if (quer("E-01")) {
    fx_so_um_fa = 1;
    semear_esportes();
    fx_so_um_fa = 0;
    g5ui_open("esportes-ligas");
    focus = 2060;
    captura_guia(w, dir, "E-01", 40);
  }
  if (quer("EL")) {
    /* Paginas de lista de Esportes (LT-08), sem prancha propria. */
    static const struct { const char *tela, *nome; int foco; } EL[] = {
      {"esportes-hoje", "EL-hoje", 2201}, {"esportes-favoritos", "EL-times", 2200}, {"esportes-modalidades", "EL-modalidades", 2400},
      {"esportes-catalogo", "EL-ligas", 2503}, {"esportes-visibilidade", "EL-visiveis", 2500}, {"esportes-noticias", "EL-noticias", 2600},
      {"esportes-canais", "EL-canais", 2700}};
    semear_esportes();
    static const char *const nt[] = {"Everton chega às oitavas com time completo", "Calendário das copas nacionais é publicado", "Sevilla anuncia reforço para a segunda fase"};
    nNoticias = 3; noticiasEstado = 1;
    for (int i = 0; i < 3; i++) {
      memset(&noticias[i], 0, sizeof noticias[i]);
      snprintf(noticias[i].titulo, sizeof noticias[i].titulo, "%s", nt[i]);
      snprintf(noticias[i].resumo, sizeof noticias[i].resumo, "%s", "Texto de exemplo do resumo da notícia, com duas linhas para medir a quebra e a leitura à distância na TV.");
    }
    for (unsigned i = 0; i < sizeof EL / sizeof *EL; i++) {
      g5ui_open("esportes-ligas");
      gs_open(EL[i].tela);
      quadro_guia();
      focus = EL[i].foco;
      captura_guia(w, dir, EL[i].nome, 30);
      if (EL[i].foco == 2600) { gv_event(SDLK_RETURN, 0); captura_guia(w, dir, "EL-artigo", 30); gs_back(); }
      gs_back();
    }
    g5ui_open("esportes-ligas"); gs_open("esportes-hoje"); snprintf(query, sizeof query, "zzz"); gs_revision = ~0u;
    quadro_guia(); captura_guia(w, dir, "EL-vazio", 30); query[0] = 0; gs_revision = ~0u; gs_back();
  }
  if (quer("FP")) {
    /* Fontes, assistente, celular e parental (LT-05/LT-06), sem prancha atual. */
    static const struct { const char *tela, *nome; int foco; } FP[] = {
      {"fontes-gerenciar", "FP-fontes", 100}, {"setup-tipo", "FP-tipo", 0}, {"setup-credenciais", "FP-credenciais", 0},
      {"setup-categorias", "FP-categorias", 0}, {"setup-pronto", "FP-pronto", 0}, {"parental-ajustes", "FP-parental", 0},
      {"parental-lista", "FP-parental-lista", 0}, {"parental-canal-bloqueado", "FP-bloqueado", 0},
      {"parental-desbloqueio", "FP-desbloqueio", 10}, {"parental-perfil-infantil", "FP-infantil", 0}};
    for (unsigned i = 0; i < sizeof FP / sizeof *FP; i++) {
      base_guia("grade");
      /* parental-ajustes pede o PIN no caminho normal: aqui a tela e posta direto. */
      snprintf(screen, sizeof screen, "%s", FP[i].tela);
      quadro_guia();
      focus = FP[i].foco; nav = -1;
      if (!strcmp(FP[i].tela, "parental-lista")) { rules_mode = 1; pr_listar(); focus = PR_LINHA; pr_seta(SDLK_DOWN); }
      if (!strcmp(FP[i].tela, "parental-ajustes")) { rules.max_age = 14; focus = 3; }
      if (!strcmp(FP[i].tela, "parental-desbloqueio")) focus = 12;
      if (i == sizeof FP / sizeof *FP - 1) rules.max_age = 18;   /* as fichas do VOD, adiante, abrem sem PIN */
      captura_guia(w, dir, FP[i].nome, 40);
      if (!strcmp(FP[i].tela, "parental-lista")) { rules_mode = 0; pr_listar(); focus = PR_LINHA; pr_ativar(PR_LINHA); captura_guia(w, dir, "FP-categorias-pin", 40); pr_ativar(PR_LINHA); }
      if (!i) {
        focus = 103; sources_remove = 0; captura_guia(w, dir, "FP-fontes-remover", 40); sources_remove = -1;
        focus = 205; fn_ativar(205); fn_seta(SDLK_DOWN); captura_guia(w, dir, "FP-fontes-categorias", 45); go("fontes-gerenciar");
        snprintf(draft.xmltv, sizeof draft.xmltv, "https://exemplo.net/guia.xml");
        go("fontes-xmltv"); fx.estado = 2; fx.com0 = 1392; focus = 50; captura_guia(w, dir, "FP-xmltv-ok", 40);
        fx.estado = 3; captura_guia(w, dir, "FP-xmltv-falha", 40); fx.estado = 0; draft.xmltv[0] = 0; go("fontes-gerenciar");
      }
      if (!i) { focus = 202; captura_guia(w, dir, "FP-fontes-grade", 30); nav = 2; captura_guia(w, dir, "FP-fontes-abas", 30); nav = -1; }
    }
    base_guia("grade");
    snprintf(screen, sizeof screen, "%s", "setup-tipo"); quadro_guia();
    phone(); captura_guia(w, dir, "FP-celular", 40);
    phone_stage = 0; celular_fechar(); screen[0] = 0; base_guia("grade");
  }
  if (quer("E-08")) {
    plrilha_esconder();
    for (int f = 0; f < 40; f++) {
      SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
      glClear(GL_COLOR_BUFFER_BIT);
      pintar_fundo_cheio(art_live_bg);
      plrilha_relogio_p0(1.0f);
      plrilha_desenhar(SDL_GetTicks());
      if (f == 39) salvar(dir, "E-08");
      SDL_GL_SwapWindow(w); SDL_Delay(8);
    }
  }
  if (quer("E-05") || quer("E-06") || quer("E-02") || quer("T6")) {
    semear_esportes();
    g5ui_open("esportes-ligas");
    focus = 2070;
    gv_event(SDLK_RETURN, 0); /* abre E-02 em Futebol */
    focus = 3240;             /* FA Cup */
    gv_event(SDLK_RETURN, 0); /* entra em E-05 */
    for (int f = 0; f < 45; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(8); }
    if (quer("E-05")) captura_guia(w, dir, "E-05", 20);
    if (quer("E-06")) {
      focus = 3110;
      for (int i = 0; i < 4; i++) gv_event(SDLK_RIGHT, 0);
      assert(focus == 3114 && gs_comp_tab == 4 && gs_comp_is_cup(&gs_comp_league));
      captura_guia(w, dir, "E-06", 20);
    }
    if (quer("T6")) {
      focus = 3114;
      for (int i = 0; i < 4; i++) gv_event(SDLK_LEFT, 0);
      for (int f = 0; f < 30; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
      captura_pose(w, dir, "T6-000");
      focus = 3100;
      gv_event(SDLK_RETURN, 0);
      gs_picker_ilha.t_ms = 0.0;
      gs_picker_ilha.t_ms -= 6.0;
      captura_pose(w, dir, "T6-044");
      captura_guia(w, dir, "T6-320", 40);
      gv_event(SDLK_ESCAPE, 0);
      for (int f = 0; f < 60; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    }
    if (quer("E-02")) {
      focus = 3100;
      gv_event(SDLK_RETURN, 0); /* abre T6 sobre E-05 mantendo previa intacta sem veu */
      captura_guia(w, dir, "E-02", 55);
      gv_event(SDLK_ESCAPE, 0);
    }
  }
  if (quer("E-07")) {
    fx_pl = 1;
    semear_esportes();
    fx_pl = 0;
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    snprintf(classifLiga, sizeof classifLiga, "eng.1");
    nClassif=6;
    memset(classif, 0, sizeof classif);
    classif[0]=(EspClassif){.id="liv",.nome="Liverpool",.logo="../images/f05/logos/liverpool-fc.png",.pos=1,.jogos=10,.vitorias=8,.empates=1,.derrotas=1,.saldo=13,.pontos=25};
    classif[1]=(EspClassif){.id="mci",.nome="Manchester City",.logo="../images/f05/logos/manchester-city-fc-badge.png",.pos=2,.jogos=10,.vitorias=7,.empates=2,.derrotas=1,.saldo=10,.pontos=23};
    classif[2]=(EspClassif){.id="nfo",.nome="Nottingham Forest",.logo="../images/f05/logos/nottingham-forest-f-c-logo.png",.pos=3,.jogos=10,.vitorias=5,.empates=4,.derrotas=1,.saldo=7,.pontos=19};
    classif[3]=(EspClassif){.id="che",.nome="Chelsea",.logo="../images/f05/logos/chelsea-fc.png",.pos=4,.jogos=10,.vitorias=5,.empates=3,.derrotas=2,.saldo=8,.pontos=18};
    classif[4]=(EspClassif){.id="eve",.nome="Everton",.logo="../componentes2.lib-assets-2/everton.png",.pos=5,.jogos=10,.vitorias=5,.empates=2,.derrotas=3,.saldo=3,.pontos=17};
    classif[5]=(EspClassif){.id="lei",.nome="Leicester City",.logo="../componentes2.lib-assets-2/leicester-city.png",.pos=6,.jogos=10,.vitorias=4,.empates=3,.derrotas=3,.saldo=1,.pontos=15};
    focus = 2070; gv_event(SDLK_RETURN, 0); focus = 3241; gv_event(SDLK_RETURN, 0);
    for (int f = 0; f < 65; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(10); }
    focus = 3110;
    for (int i = 0; i < 4; i++) gv_event(SDLK_RIGHT, 0);
    assert(focus == 3114 && gs_comp_tab == 4 && !strcmp(gs_comp_league.id, "eng.1"));
    captura_guia(w, dir, "E-07", 20);
    assert(classifEstado == 1 && nClassif > 0);
  }
  if (quer("E-03")) {
    semear_esportes();
    gs_definir_sem_spoiler(1); /* wzUDl: Ocultar placares = Sim (P2-06) */
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    focus = 2002;
    gv_event(SDLK_RETURN, 0); /* abre E-03 T5 */
    captura_guia(w, dir, "E-03", 55);
    gv_event(SDLK_ESCAPE, 0);
    gs_definir_sem_spoiler(0);
  }
  fx_hora_esportes = 21;
  if (quer("C-01")) {
    semear_esportes();
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    focus = 2061; /* Hero Detalhes -> Match Center ao vivo */
    gv_event(SDLK_RETURN, 0);
    for (int s = 0; s < 6; s++) gs_watch_step();
    for (int f = 0; f < 65; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(10); }
    captura_guia(w, dir, "C-01", 15);
  }
  if (quer("T1")) {
    semear_esportes();
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    gs_event_open_origem(&eventos[0], 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    for (int s = 0; s < 6; s++) gs_watch_step();
    for (int f = 0; f < 65; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    captura_pose(w, dir, "T1-000");
    /* Uma volta completa antes: a pose mede o arranjo, nao a primeira
     * rasterizacao dos textos. */
    focus = 2094;
    gv_event(SDLK_RETURN, 0);
    for (int f = 0; f < 50; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    gv_event(SDLK_ESCAPE, 0);
    for (int f = 0; f < 50; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    focus = 2094;
    gv_event(SDLK_RETURN, 0);
    gs_morph_rampa.p = 0.1;
    captura_pose(w, dir, "T1-100");
    captura_guia(w, dir, "T1-500", 40);
  }
  if (quer("C-02") || quer("C-03") || quer("C-04") || quer("C-05")) {
      semear_esportes();
      g5ui_open("esportes-ligas");
      for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
      gs_event_open_origem(&eventos[0], 1, 0, GS_ORIGEM_HUB_AGENDA, (GfxRect){48, 208, 1196, 496});
      assert(gs_mc_fase == GS_MC_T0B && focus == 2090);
      for (int f = 0; f < 65; f++) {
        quadro_guia();
        assert(focus == 2090);
        SDL_GL_SwapWindow(w); SDL_Delay(10);
      }
      const char *codes[] = {"C-02", "C-03", "C-04", "C-05"};
      espcasar_preferir_canal(&eventos[0], -1, "c104", "TNT Sports");
      shot_c08_play_on = 1;
      snprintf(shot_c08_play_id, sizeof shot_c08_play_id, "c104");
      gs_watch_revision = ~0u;
      for (int tab = 0; tab < 4; tab++) {
        if (tab) gv_event(SDLK_RIGHT, 0);
        assert(focus == 2090 + tab && gs_tab == tab && gs_selected.estado == 1);
        if (!quer(codes[tab])) continue;
        if (tab == 3) {   /* a previa toca o canal principal: «Em exibição» */
          for (int st = 0; st < 6; st++) gs_watch_step();
          assert(gs_watch_n > 0);
          snprintf(shot_c08_play_id, sizeof shot_c08_play_id, "%s", gs_watch[0].id);
        }
        if (tab == 1) gv_event(SDLK_DOWN, 0);
        assert(focus == (tab == 1 ? 2094 : 2090 + tab));
        captura_guia(w, dir, codes[tab], 20);
        if (tab == 1) gv_event(SDLK_UP, 0);
      }
      shot_c08_play_on = 0;
  }
  if (quer("C-07")) {
    semear_esportes();
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    gs_event_open_origem(&eventos[2], 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    captura_guia(w, dir, "C-07", 65);
    assert(gs_selected.estado == 2 && focus == 2094);
  }
  if (quer("C-06")) {
    semear_esportes();
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    gs_event_open_origem(&eventos[1], 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    for (int s = 0; s < 6; s++) gs_watch_step();
    captura_guia(w, dir, "C-06", 45);
  }
  if (quer("C-08")) {
    /* C-08 (ZimJT): aberto sobre Match Center (previa 852,188,1020,416), com canal
     * realmente confirmado no player pelo caminho real de Codex P2 (F05-P1-11). */
    semear_esportes();
    g5ui_open("esportes-ligas");
    for (int f = 0; f < 10; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    gs_event_open_origem(&eventos[1], 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    for (int s = 0; s < 6; s++) gs_watch_step();
    for (int f = 0; f < 20; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    if (gs_watch_n > 0) {
      shot_c08_play_on = 1;
      snprintf(shot_c08_play_id, sizeof shot_c08_play_id, "%s", gs_watch[0].id);
    }
    focus = 2095; /* Trocar canal -> abre C-08 sobre Match Center */
    gv_event(SDLK_RETURN, 0);
    for (int s = 0; s < 6; s++) gs_watch_step();
    assert(!strcmp(screen, "esportes-onde-assistir") && gs_watch_n > 0 &&
           !strcmp(gs_watch_active_id, gs_watch[0].id));
    focus = 2040;
    captura_guia(w, dir, "C-08", 140);
    shot_c08_play_on = 0;
    shot_c08_play_id[0] = 0;
  }
  shot_agora = fx_agora_antes;
  semear_guia(1, 0);

  /* =========================================================================
   * 5. VOD & COMPANION (V-01, V-05, V-06, V-10, V-13, V-17)
   * ========================================================================= */
  progresso_limpar();
  if (quer("V-01")) {
    vod_base("vod-filmes", VOD_ITEM + 2);
    captura_guia(w, dir, "V-01", 45);
  }
  if (quer("V-05")) {
    vod_base("vod-filmes", VOD_ITEM + 2);
    for (int f = 0; f < 25; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    want_pin(0);
    snprintf(pin_value, sizeof pin_value, "12");
    focus = 24; /* tecla "5" no teclado numerico da Ilha T5 640x700 */
    captura_guia(w, dir, "V-05", 50);
    pin_value[0] = 0;
  }
  if (quer("V-06")) {
    progresso_limpar();
    G5Item *f = &inventory[fallout_idx];
    char id[128];
    snprintf(id, sizeof id, "g5-%s:%s", f->source, f->id);
    assert(prog_gravar_local(id, 1, 2, 58 * 60 * 0.97, 58 * 60, 1));
    assert(prog_gravar_local(id, 1, 3, 1696, 59 * 60, 1));
    vod_base("vod-series", VOD_ITEM);
    int p = vod_pos_nome("Fallout 4K");
    focus = VOD_ITEM + p; vod_return_focus = focus; vod_hero = p;
    activate(focus);
    assert(!strcmp(screen, "vod-serie-temporadas"));
    quadro_guia();
    assert(atomic_load(&busy) && selected_season == 1);
    op4_responde(1, FALLOUT_T1, 5);
    quadro_guia();
    v21_vm7_modo = 1; v21_vm7_dir = 1; v21_vm7_ms = v21_vm7_dur();
    captura_guia(w, dir, "V-06", 40);
    if (episodes_mode && series_catalog) leave_episodes();
  }
  if (quer("V-10")) {
    progresso_limpar();
    /* Continuar assistindo: Perdido em Marte (40%), Fallout T1E1 (70%), Rua sem Saida (28%) */
    char id[128];
    G5Item *rua = &inventory[2];
    snprintf(id, sizeof id, "g5-%s:%s", rua->source, rua->id);
    assert(prog_gravar_local(id, 0, 0, 32 * 60, 114 * 60, 1));
    G5Item *fl = &inventory[fallout_idx];
    snprintf(id, sizeof id, "g5-%s:%s", fl->source, fl->id);
    assert(prog_gravar_local(id, 1, 1, 42 * 60, 60 * 60, 1));
    G5Item *mt = &inventory[fallout_idx + 1];
    snprintf(id, sizeof id, "g5-%s:%s", mt->source, mt->id);
    assert(prog_gravar_local(id, 0, 0, 58 * 60, 144 * 60, 1));
    vod_base("vod-filmes", VOD_ITEM);
    assert(vod_rows > 1 && v21_cw(&vod_layout[0]));
    captura_guia(w, dir, "V-10", 45);
    progresso_limpar();
  }
  if (quer("V-13")) {
    int n_salvo = count;
    vod_base("vod-filmes", VOD_ITEM);
    count = 0;
    atomic_store(&busy, 1);
    operation = 2;
    captura_guia(w, dir, "V-13", 35);
    atomic_store(&busy, 0);
    operation = 0;
    count = n_salvo;
    build_groups();
  }
  if (quer("V-17")) {
    vod_base("vod-filmes", VOD_ITEM + 2);
    for (int f = 0; f < 25; f++) { quadro_guia(); SDL_GL_SwapWindow(w); SDL_Delay(6); }
    snprintf(query, sizeof query, "xyzzy");
    go("vod-busca");
    focus = VOD_ITEM + 2;
    captura_guia(w, dir, "V-17", 35);
    assert(vod_size == 0 && focus == V21_ID_LIMPAR);
    query[0] = 0;
  }

  /* =========================================================================
   * 6. MATERIAIS & REDUZIDO (G-04-solido, F05-REDUZIDO)
   * ========================================================================= */
  if (quer("G-04-solido")) {
    ajustes_definir_vidro(0);
    base_guia("grade");
    for (int f = 0; f < 4; f++) { quadro_guia(); SDL_GL_SwapWindow(w); }
    abre_folha("opcoes", 5121);
    captura_guia(w, dir, "G-04-solido", 45);
    ajustes_definir_vidro(1);
  }
  if (quer("F05-REDUZIDO")) {
    ajustes_definir_vidro(1);
    anim_politica_reduzida = 1;
    assert(gv_reduzir_movimento() == 1);
    base_guia("grade");
    for (int f = 0; f < 4; f++) { quadro_guia(); SDL_GL_SwapWindow(w); }
    abre_folha("opcoes", 5121);
    captura_guia(w, dir, "F05-REDUZIDO", 20);
    anim_politica_reduzida = 0;
  }

  printf("[f05-shot] TOTAL=%d PNGs em %s\n", shots_gerados, dir);
  fflush(stdout);
  return 0;
}

#endif /* F05_SHOT_APP_HELPER */
