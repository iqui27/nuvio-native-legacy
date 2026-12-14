/* Headless regression of the real guide UI, preview requests and player handoff. */
static int wave_a_nomes_limpos_, wave_a_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }
#include "../src/guia.c"
#include "tela21.h"
#include "badges.h"
static float test_badge(float x,float y,const char *s,BadgeEstilo style,float a){(void)x;(void)y;(void)s;(void)style;(void)a;return 80;}
#define badge_desenhar test_badge
TxtLinha test_source_text(TxtEstilo, const char *, int, int, int, int, float);
#define txt_linha_corta_bruta test_source_text
#define txt_linha_bruta(e,s,r,g,b,a) test_source_text(e,s,r,g,b,a,1920)
#define gfx_cor(...) ((void)0)
#define gfx_rect(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define txt_desenhar(l,x,y) ((void)0)
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define plrui_botao_repouso(...) ((void)0)
static void test_pilula_foco(GfxRect r, float a) { (void)r; (void)a; }
#define plrui_pilula_foco test_pilula_foco
#define plrui_linha_foco(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define ajustes_ui_interruptor(...) ((void)0)
#ifndef GUIAV5_UNDER_TEST
#define GUIAV5_UNDER_TEST "../src/guiav5ui.c"
#endif
static char *category_fixture(const char *,const char *,const char *,const char *,int,int *);
#define xtream_consultar category_fixture
#include GUIAV5_UNDER_TEST
#undef xtream_consultar
#include <assert.h>
#ifdef __APPLE__
#include <OpenGL/OpenGL.h>
#endif

static int failures;
static int preview_volume = -1;
static void record_volume(int pct) { preview_volume = pct; }
static void guide_audio_tick(void) {
#define video_volume record_volume
#include "guide_audio.inc"
#undef video_volume
}
static int saw_channel_a, saw_channel_b, saw_fonte_d, saw_short_program;
static int category_failure, category_calls;
static atomic_int vod_reg_mode, vod_reg_version, vod_reg_fail_cat, vod_reg_fail_items, vod_reg_fulllist_calls, vod_reg_total_calls;
static char *category_fixture(const char *server,const char *user,const char *password,const char *request,int timeout,int *status){
  (void)server;(void)password;(void)timeout;*status=200;
  if(atomic_load(&vod_reg_mode)){
    atomic_fetch_add(&vod_reg_total_calls,1);
    int acct_b=user&&strstr(user,"acct-b")!=NULL;
    int v=atomic_load(&vod_reg_version);
    if(strstr(request,"categories")){
      category_calls++;
      if(!acct_b&&(atomic_load(&vod_reg_fail_cat)==1||(atomic_load(&vod_reg_fail_cat)==2&&!strcmp(request,"get_series_categories")))){*status=503;return NULL;}
      if(acct_b){
        if(!strcmp(request,"get_series_categories"))return strdup("[{\"category_id\":\"80\",\"category_name\":\"SeriesB\"}]");
        if(!strcmp(request,"get_live_categories"))return strdup("[{\"category_id\":\"90\",\"category_name\":\"LiveB\"}]");
        return strdup("[{\"category_id\":\"70\",\"category_name\":\"CinemaB\"}]");
      }
      if(!strcmp(request,"get_series_categories"))
        return strdup(v==2?"[{\"category_id\":\"8\",\"category_name\":\"SeriesA-v2\"}]":"[{\"category_id\":\"8\",\"category_name\":\"SeriesA-v1\"}]");
      if(!strcmp(request,"get_live_categories"))
        return strdup(v==2?"[{\"category_id\":\"9\",\"category_name\":\"LiveA-v2\"}]":"[{\"category_id\":\"9\",\"category_name\":\"LiveA-v1\"}]");
      return strdup(v==2
        ?"[{\"category_id\":\"7\",\"category_name\":\"DramaA-v2\"},{\"category_id\":\"17\",\"category_name\":\"ActionA-v2\"}]"
        :"[{\"category_id\":\"7\",\"category_name\":\"DramaA-v1\"},{\"category_id\":\"17\",\"category_name\":\"ActionA-v1\"}]");
    }
    if(strstr(request,"category_id=")){
      int fi=atomic_load(&vod_reg_fail_items);
      if(!acct_b&&(fi==1||(fi==2&&!strncmp(request,"get_series",10)))){*status=503;return NULL;}
      if(acct_b){
        if(!strncmp(request,"get_series",10))return strdup("[{\"series_id\":801,\"name\":\"ShowB\",\"category_id\":\"80\"}]");
        return strdup("[{\"stream_id\":701,\"name\":\"MovieB\",\"category_id\":\"70\"}]");
      }
      if(!strncmp(request,"get_series",10))
        return strdup(v==2?"[{\"series_id\":201,\"name\":\"ShowA-v2\",\"category_id\":\"8\"}]":"[{\"series_id\":201,\"name\":\"ShowA-v1\",\"category_id\":\"8\"}]");
      if(strstr(request,"category_id=17"))
        return strdup(v==2?"[{\"stream_id\":102,\"name\":\"ActionMovieA-v2\",\"category_id\":\"17\"}]":"[{\"stream_id\":102,\"name\":\"ActionMovieA-v1\",\"category_id\":\"17\"}]");
      return strdup(v==2?"[{\"stream_id\":101,\"name\":\"MovieA-v2\",\"category_id\":\"7\"}]":"[{\"stream_id\":101,\"name\":\"MovieA-v1\",\"category_id\":\"7\"}]");
    }
    if(!strncmp(request,"get_vod_streams",15)||!strncmp(request,"get_series",10))
      atomic_fetch_add(&vod_reg_fulllist_calls,1);
    if(acct_b){
      if(!strncmp(request,"get_series",10))return strdup("[{\"series_id\":801,\"name\":\"ShowB\",\"category_id\":\"80\"}]");
      if(!strncmp(request,"get_live_streams",16))return strdup("[{\"stream_id\":901,\"name\":\"ChannelB\",\"category_id\":\"90\"}]");
      return strdup("[{\"stream_id\":701,\"name\":\"MovieB\",\"category_id\":\"70\"}]");
    }
    if(!strncmp(request,"get_series",10))
      return strdup(v==2?"[{\"series_id\":201,\"name\":\"ShowA-v2\",\"category_id\":\"8\"}]":"[{\"series_id\":201,\"name\":\"ShowA-v1\",\"category_id\":\"8\"}]");
    if(!strncmp(request,"get_live_streams",16))
      return strdup(v==2?"[{\"stream_id\":301,\"name\":\"ChannelA-v2\",\"category_id\":\"9\"}]":"[{\"stream_id\":301,\"name\":\"ChannelA-v1\",\"category_id\":\"9\"}]");
    return strdup(v==2?"[{\"stream_id\":101,\"name\":\"MovieA-v2\",\"category_id\":\"7\"}]":"[{\"stream_id\":101,\"name\":\"MovieA-v1\",\"category_id\":\"7\"}]");
  }
  if(strstr(request,"categories")){
    category_calls++;
    if(category_failure==4)return strdup("[{\"category_id\":\"7\",\"category_name\":\"Drama\"}]");
    if(category_failure==1){*status=503;return NULL;}
    if(category_failure==2)return strdup("{}");
    if(category_failure==3)return strdup("[");
    return strdup("[{\"category_id\":\"7\",\"category_name\":\"Drama\"}]");
  }
  if(category_failure==4&&strstr(request,"category_id=")){*status=503;return NULL;}
  return strdup("[{\"stream_id\":11,\"series_id\":12,\"name\":\"Fixture\",\"category_id\":\"7\"}]");
}
static void vod_reg_wait_ready(void){
  Uint32 began=SDL_GetTicks();
  while(!atomic_load_explicit(&ready,memory_order_acquire)&&SDL_GetTicks()-began<3000)SDL_Delay(1);
  assert(atomic_load_explicit(&ready,memory_order_acquire));
}
static int vod_reg_has_row(const char *name){
  for(int r=0;r<vod_data.nrows;r++)if(!strcmp(vod_data.rows[r].name,name))return 1;
  return 0;
}
static int vod_reg_has_item(const char *name){
  for(int i=0;i<vod_data.count;i++){G5Item *it=vod_item(i);if(it&&!strcmp(it->name,name))return 1;}
  return 0;
}
static int vod_reg_has_group(const char *name){
  for(int g=0;g<group_count;g++)if(!strcmp(groups[g],name))return 1;
  return 0;
}
static int vod_reg_has_inv(const char *name){
  for(int i=0;i<count;i++)if(!strcmp(inventory[i].name,name))return 1;
  return 0;
}
static int vod_reg_visible(const char *name){
  vod_filter();
  for(int i=0;i<vod_size;i++){G5Item *it=vod_item(vod_order[i]);if(it&&!strcmp(it->name,name))return 1;}
  return 0;
}
static void vod_reg_guides(int a,int b){
  stagingZerar();
  for(int i=0;i<2;i++){
    int f=sFonte(LTV_M3U,i?"list-b":"list-a",i?"List B":"List A","");
    if(i?b:a)mixedVodAdd(f,G5_MOVIE,"same-id",i?"List B":"List A","http://fixture.invalid/movie.mp4","","Drama");
  }
  adotarStaging();estado=G_PRONTO;
}
static void *failed_catalog(void *unused){(void)unused;return NULL;}
static void finish_catalog(void){
  Uint32 began=SDL_GetTicks();
  int quiet=0;
  while(SDL_GetTicks()-began<3000){
    g5ui_update();
    if(atomic_load(&busy))quiet=0;
    else if(++quiet>=4)break;
    SDL_Delay(1);
  }
  assert(!atomic_load(&busy));
}
static void clear_vod_cache(void){
  for(int kind=0;kind<2;kind++)for(int categories=0;categories<2;categories++){
    char file[160];snprintf(file,sizeof file,"guiav5-vod-%s-%d-%d.json",vod_cache_key,kind,categories);dados_apagar(file);
  }
}
static int category_fixture_inventory(const char *group){
  int movies=0,series=0,live=0;
  for(int i=0;i<count;i++){
    const G5Item *item=&inventory[i];
    if(strcmp(item->group,group))continue;
    movies+=item->kind==G5_MOVIE&&!strcmp(item->id,"11");
    series+=item->kind==G5_SERIES&&!strcmp(item->id,"12");
    live+=item->kind==G5_LIVE&&!strcmp(item->id,"11");
  }
  return count==3&&total==3&&movies==1&&series==1&&live==1;
}
static void format_epg_time(time_t t, char *out, size_t cap) {
  struct tm tm;
  gmtime_r(&t, &tm);
  strftime(out, cap, "%Y%m%d%H%M%S +0000", &tm);
}
#define CHECK(ok, name) do { if (!(ok)) { fprintf(stderr, "FAIL: %s\n", name); failures++; } else puts("PASS: " name); } while (0)

/* The selected minute is shared by both channels, but their programmes start
 * 40 minutes apart. Use the next full hour so Left can revisit the first slot
 * regardless of the host clock's current minute. */
static void test_offset_grid_focus(GfxRect dock, time_t start) {
  time_t next = start + 45*60;
  gv_tmin = gv_tdesl = 60;
  gv_tfoc = start + 42*60;
  gv_lin = 0;
  gv_ch[0].p[0] = (EpgProg){.ini=start+40*60, .fim=start+118*60, .titulo="Match", .desc=""};
  gv_ch[1].p[0] = (EpgProg){.ini=start, .fim=next, .titulo="News", .desc=""};
  gv_ch[1].p[1] = (EpgProg){.ini=next, .fim=next+3600, .titulo="Economy", .desc=""};
  gv_gfoco.ok = 0;
  gd_grade(dock);
  float left = gd_cel_rect(dock, &gv_ch[1].p[0], 0, GV_ROW_H).x;
  float right = gd_px(dock, next) - 10;
  CHECK(gv_gfoco.x > left && gv_gfoco.x + gv_gfoco.w > right, "upper slot starts and ends later");
  gv_event(SDLK_DOWN, 0);
  CHECK(gv_lin == 1 && gv_tfoc == start + 42*60 && gv_prog(gv_focus()) == &gv_ch[1].p[0],
        "Down selects the 00-45 slot at minute 42");
  int contained = 1;
  for (int frame = 1; frame <= 45; frame++) {
    gv_dt = 1.f/60;
    gd_grade(dock);
    int inside = gv_gfoco.w > 8 && fabsf(gv_gfoco.x - left) < .01f &&
                 gv_gfoco.x + gv_gfoco.w <= right + .01f;
    contained &= inside;
    if (frame == 9) CHECK(inside, "offset channel focus clears both titles at 150 ms");
  }
  CHECK(contained && fabsf(gv_gfoco.x + gv_gfoco.w - right) < .01f,
        "offset channel focus stays inside the slot until rest");
  gv_event(SDLK_RIGHT, 0);
  gd_grade(dock);
  float target = gd_px(dock, next);
  CHECK(gv_lin == 1 && gv_tfoc == next && (anim_politica_reduzida ? gv_gfoco.x == target :
        gv_gfoco.x > left && gv_gfoco.x < target), "Right follows the horizontal motion policy");
  for (int frame = 1; frame < 45; frame++) gd_grade(dock);
  float before = gv_gfoco.x;
  gv_event(SDLK_LEFT, 0);
  gd_grade(dock);
  target = gd_cel_rect(dock, &gv_ch[1].p[0], 0, GV_ROW_H).x;
  CHECK(gv_lin == 1 && gv_tfoc == start && (anim_politica_reduzida ? gv_gfoco.x == target :
        gv_gfoco.x > target && gv_gfoco.x < before), "Left follows the horizontal motion policy");
  gv_tmin = gv_tdesl = 0;
  gv_tmin_v = 0;
  gv_lin = 0;
}

/* Buscar -> Opções -> Buscar com retorno dado no meio do voo. No guia vazio
 * a dock entra no registro espacial; a medida é a chegada do anel à pilula
 * original dentro da janela de 60 ms (3 quadros a 60 Hz). */
static void controle_frame_teste(GfxRect dock) {
  control_count = 0; num_focus = 0; foco_visto = 0;
  gv_reg = 1;   /* estado que gd_pagina produz no guia vazio */
  gd_controles(dock);
}

static void test_inversao_buscar_opcoes(GfxRect dock, int reduzido) {
  int z0 = gv_zone, f0 = focus, reg0 = gv_reg;
  int cc0 = control_count, fv0 = foco_visto, folha_visto0 = gv_gfolha_visto, red0 = anim_politica_reduzida;
  int total0 = gv_total_n, match0 = gv_match, pins0 = gv_npins, pilha0 = gv_npilha;
  float op_alfa0 = gd_doca_opcoes.alfa, op_tempo0 = gd_doca_opcoes.tempo;
  int op_ocultar0 = gd_doca_opcoes.ocultar, op_reduzido0 = gd_doca_opcoes.reduzido, op_linha0 = gd_doca_opcoes.linha_alta;
  float dt0 = gv_dt, ex0 = gv_edge_x, ey0 = gv_edge_y;
  char screen0[sizeof screen]; snprintf(screen0, sizeof screen0, "%s", screen);
  GfxRect busca = {0}, opcoes = {0};
  snprintf(screen, sizeof screen, "grade");
  gv_total_n = gv_match = gv_npins = gv_npilha = 0;
  gd_doca_opcoes.alfa = gd_doca_opcoes.tempo = 1;
  gd_doca_opcoes.ocultar = gd_doca_opcoes.reduzido = gd_doca_opcoes.linha_alta = 0;
  gv_zone = 5; focus = 1104; gv_dt = 1.f/60; gv_edge_x = gv_edge_y = 0;
  anim_politica_reduzida = reduzido;
  gv_gfolha.ok = 0; num_focus = 0;
  controle_frame_teste(dock);
  int nb = 0, no = 0;
  for (int i = 0; i < num_focus; i++) {
    if (next_focus[i] == 1104) { busca = focus_rect[i]; nb = 1; }
    if (next_focus[i] == 1105) { opcoes = focus_rect[i]; no = 1; }
  }
  if (!nb || !no) {
    CHECK(0, "Search and Options register their dock pills");
    goto fim;
  }
  CHECK(fabsf(busca.x - opcoes.x) > 20 && fabsf(busca.y - opcoes.y) < 1,
        "Search and Options are neighbouring horizontal pills");
  for (int frame = 0; frame < 30; frame++) controle_frame_teste(dock);
  focus = 1105;
  controle_frame_teste(dock);
  controle_frame_teste(dock);
  focus = 1104;
  int chegada = 99;
  float dist_antes = fabsf(gv_gfolha.x - busca.x), dist_ant = dist_antes, dist_q1 = -1;
  int monotono = 1, sem_overshoot = 1;
  for (int frame = 1; frame <= 30; frame++) {
    controle_frame_teste(dock);
    float dist = fabsf(gv_gfolha.x - busca.x);
    if (frame == 1) dist_q1 = dist;
    if (dist > dist_ant + 0.001f) monotono = 0;
    if (gv_gfolha.x < busca.x - 0.01f) sem_overshoot = 0;
    dist_ant = dist;
    if (fabsf(gv_gfolha.x - busca.x) < 1.0f && fabsf(gv_gfolha.w - busca.w) < 1.0f) {
      chegada = frame;
      break;
    }
  }
  printf("[guia-foco] inversao Buscar/Opcoes%s: %d quadros (%.0f ms) x=%.2f/%.2f w=%.2f/%.2f\n",
         reduzido ? " (movimento reduzido)" : "", chegada, chegada * 1000.f/60.f, gv_gfolha.x,busca.x,gv_gfolha.w,busca.w);
  if (reduzido) CHECK(chegada == 1, "reduced motion closes the Search/Options reversal in one frame");
  else {
    CHECK(dist_antes > 20.0f && dist_q1 <= dist_antes * 0.70f,
          "Search/Options reversal answers on the first frame (>=30% of the distance, K=25)");
    CHECK(monotono && sem_overshoot, "Search/Options reversal approaches Search monotonically without overshoot");
    CHECK(chegada <= 13, "Search/Options reversal settles inside 13 frames (217 ms) on the unified focus spring");
  }
fim:
  anim_politica_reduzida = red0;
  gv_zone = z0; focus = f0; gv_reg = reg0; gv_dt = dt0; gv_edge_x = ex0; gv_edge_y = ey0;
  gv_total_n = total0; gv_match = match0; gv_npins = pins0; gv_npilha = pilha0;
  gd_doca_opcoes.alfa = op_alfa0; gd_doca_opcoes.tempo = op_tempo0;
  gd_doca_opcoes.ocultar = op_ocultar0; gd_doca_opcoes.reduzido = op_reduzido0; gd_doca_opcoes.linha_alta = op_linha0;
  snprintf(screen, sizeof screen, "%s", screen0);
  gv_gfolha.ok = 0; num_focus = 0; control_count = cc0; foco_visto = fv0; gv_gfolha_visto = folha_visto0;
}

/* Descer de canal enquanto gv_tmin ainda está rolando horizontalmente: o
 * deslocamento da grade já é animado uma vez; o anel não pode correr atrás do
 * mesmo alvo uma segunda vez e cobrir o texto vizinho. */
static void test_descida_durante_rolagem_horizontal(GfxRect dock, time_t start, int tecla, int reduzido) {
  float dt0 = gv_dt;
  int red0 = anim_politica_reduzida;
  anim_politica_reduzida = reduzido;
  int lin0 = gv_lin, td0 = gv_tdesl;
  float tm0 = gv_tmin, tv0 = gv_tmin_v;
  time_t tf0 = gv_tfoc;
  gv_ch[0].np = gv_ch[1].np = 1;
  gv_ch[0].p[0] = (EpgProg){.ini=start+60*60, .fim=start+150*60, .titulo="Match", .desc=""};
  gv_ch[1].p[0] = (EpgProg){.ini=start+60*60, .fim=start+150*60, .titulo="News", .desc=""};
  gv_tfoc = start + 72*60;
  gv_lin = tecla == SDLK_UP; gv_tdesl = 60; gv_tmin = 0; gv_tmin_v = 0; gv_gfoco.ok = 0;
  gv_dt = 1.f/60;
  gd_grade(dock);
  gv_event(tecla, 0);
  CHECK(gv_lin == (tecla == SDLK_DOWN), "vertical key moves to the neighbouring channel");
  float pior = 0;
  int quadro_pior = 0;
  for (int frame = 1; frame <= 30; frame++) {
    gd_grade(dock);
    EpgProg *pf = gv_prog(gv_focus());
    if (!pf) continue;
    GfxRect alvo = gd_cel_rect(dock, pf, 0, GV_ROW_H);
    float erro = fabsf(gv_gfoco.x - alvo.x);
    if (erro > pior) { pior = erro; quadro_pior = frame; }
  }
  printf("[guia-foco] %s com rolagem horizontal%s: erro_x_max=%.1f px no quadro %d\n",
         tecla == SDLK_UP ? "subida" : "descida", reduzido ? " (movimento reduzido)" : "", pior, quadro_pior);
  CHECK(pior < 1.0f, "Up/Down during horizontal grid scroll keeps the focus aligned");
  anim_politica_reduzida = red0;
  gv_dt = dt0; gv_lin = lin0; gv_tdesl = td0; gv_tmin = tm0; gv_tmin_v = tv0; gv_tfoc = tf0;
}

/* gv_foco_folha e gv_glide: UMA família de foco viajante para todas as
 * direções, a mesma da Biblioteca 2.0.8 (mola de 1ª ordem, K = NV_MOTION_FOCUS_K).
 * A referência independente vem direto de anim_mola com o token; nada de
 * segunda taxa para vizinhos laterais. */
#define FOCO_K_REF ((float)NV_MOTION_FOCUS_K)
typedef struct { int fechou_yh, fechou_xw, ref_yh, ref_xw; float desvio, q1_frac_x, q1_frac_y; } PercursoFolha;

static PercursoFolha percurso_folha(GfxRect de, GfxRect para) {
  PercursoFolha pf = {0, 0, 0, 0, 0, 0, 0};
  float rx = de.x, ry = de.y, rw = de.w, rh = de.h;
  gv_gfolha.ok = 0;
  gv_foco_folha(de);
  for (int quadro = 1; quadro <= 90; quadro++) {
    GfxRect got = gv_foco_folha(para);
    rx = anim_mola(rx, para.x, gv_dt, FOCO_K_REF); ry = anim_mola(ry, para.y, gv_dt, FOCO_K_REF);
    rw = anim_mola(rw, para.w, gv_dt, FOCO_K_REF); rh = anim_mola(rh, para.h, gv_dt, FOCO_K_REF);
    float dev = fmaxf(fmaxf(fabsf(got.x - rx), fabsf(got.w - rw)), fmaxf(fabsf(got.y - ry), fabsf(got.h - rh)));
    if (dev > pf.desvio) pf.desvio = dev;
    if (quadro == 1) {
      if (fabsf(para.x - de.x) > 1) pf.q1_frac_x = (got.x - de.x) / (para.x - de.x);
      if (fabsf(para.y - de.y) > 1) pf.q1_frac_y = (got.y - de.y) / (para.y - de.y);
    }
    if (!pf.ref_yh && fabsf(ry - para.y) < 1.0f && fabsf(rh - para.h) < 1.0f) pf.ref_yh = quadro;
    if (!pf.ref_xw && fabsf(rx - para.x) < 1.0f && fabsf(rw - para.w) < 1.0f) pf.ref_xw = quadro;
    if (!pf.fechou_yh && fabsf(got.y - para.y) < 1.0f && fabsf(got.h - para.h) < 1.0f) pf.fechou_yh = quadro;
    if (!pf.fechou_xw && fabsf(got.x - para.x) < 1.0f && fabsf(got.w - para.w) < 1.0f) pf.fechou_xw = quadro;
  }
  return pf;
}

static void test_foco_folha_mola(void) {
  int reg0 = gv_reg, vis0 = gv_gfolha_visto, red0 = anim_politica_reduzida;
  float dt0 = gv_dt, ex0 = gv_edge_x, ey0 = gv_edge_y;
  GVGlide folha0 = gv_gfolha;
  gv_reg = 1; gv_dt = 1.f/60; gv_edge_x = gv_edge_y = 0;
  anim_politica_reduzida = 0;
  GfxRect linha = {1100, 300, 700, 56}, linha_abaixo = {1100, 380, 700, 56};
  GfxRect abas = {120, 39, 480, 51}, buscar = {1559, 550, 129, 56};
  GfxRect pilula = {1665, 550, 129, 56}, pilula_vizinha = {1559, 550, 129, 56};
  PercursoFolha salto = percurso_folha(linha, linha_abaixo);
  printf("[guia-foco] folha salto vertical +80 px: %d quadros (referencia %d) q1=%.3f desvio_max=%.3f px\n",
         salto.fechou_yh, salto.ref_yh, salto.q1_frac_y, salto.desvio);
  CHECK(salto.ref_yh >= 8 && salto.ref_yh <= 13, "reference vertical jump settles in 8..13 frames on K=25");
  CHECK(salto.fechou_yh == salto.ref_yh, "vertical +80 px jump follows the unified first-order focus spring");
  CHECK(salto.desvio < 0.01f, "vertical jump never deviates from the first-order reference");
  CHECK(fabsf(salto.q1_frac_y - (1.0f - expf(-FOCO_K_REF/60.0f))) < 0.002f, "vertical jump covers ~34% on the first frame");
  PercursoFolha troca = percurso_folha(abas, buscar);
  printf("[guia-foco] folha troca de zona Abas->Buscar: %d quadros (referencia %d) desvio_max=%.3f px\n",
         troca.fechou_yh, troca.ref_yh, troca.desvio);
  CHECK(troca.fechou_yh == troca.ref_yh && troca.ref_yh >= 8, "zone/height change follows the unified first-order focus spring");
  CHECK(troca.desvio < 0.01f, "zone/height change never deviates from the first-order reference");
  PercursoFolha lado = percurso_folha(pilula, pilula_vizinha);
  printf("[guia-foco] folha vizinho horizontal: %d quadros (referencia %d) q1=%.3f desvio_max=%.3f px\n",
         lado.fechou_xw, lado.ref_xw, lado.q1_frac_x, lado.desvio);
  CHECK(lado.fechou_xw == lado.ref_xw && lado.fechou_xw >= 8, "horizontal neighbour uses the same spring as vertical moves (no stiff side spring)");
  CHECK(lado.desvio < 0.01f, "horizontal neighbour never deviates from the first-order reference");
  CHECK(fabsf(lado.q1_frac_x - salto.q1_frac_y) < 0.0005f, "horizontal and vertical first-frame progress are identical");
  CHECK(fabsf((float)lado.fechou_xw - (float)salto.fechou_yh) <= 1.0f, "horizontal and vertical settle within one frame of each other");
  anim_politica_reduzida = 1;
  PercursoFolha red_v = percurso_folha(linha, linha_abaixo);
  PercursoFolha red_h = percurso_folha(pilula, pilula_vizinha);
  CHECK(red_v.fechou_yh == 1 && red_h.fechou_xw == 1, "reduced motion closes both folha flows in one frame");
  gv_reg = reg0; gv_gfolha_visto = vis0; anim_politica_reduzida = red0;
  gv_dt = dt0; gv_edge_x = ex0; gv_edge_y = ey0; gv_gfolha = folha0;
}

/* gv_glide direto: partida imediata, invariância de fps, nenhuma dependência de
 * dt==0 para teletransportar, política de movimento reduzido. */
static float glide_t95_ms(float dt) {
  GVGlide g = {0};
  GfxRect de = {0, 0, 100, 50}, para = {200, 100, 300, 150};
  float dt0 = gv_dt;
  gv_dt = dt;
  gv_glide(&g, de);
  int n = 0;
  for (; n < 20000; n++) {
    GfxRect r = gv_glide(&g, para);
    if ((r.x - de.x) / (para.x - de.x) >= 0.95f && (r.y - de.y) / (para.y - de.y) >= 0.95f &&
        (r.w - de.w) / (para.w - de.w) >= 0.95f && (r.h - de.h) / (para.h - de.h) >= 0.95f) { n++; break; }
  }
  gv_dt = dt0;
  return n * dt * 1000.0f;
}

static void test_glide_primeira_ordem(void) {
  int red0 = anim_politica_reduzida;
  float dt0 = gv_dt;
  anim_politica_reduzida = 0;
  GfxRect de = {0, 0, 100, 50}, para = {100, 200, 300, 150};
  GVGlide g = {0};
  gv_dt = 1.f/60;
  gv_glide(&g, de);
  GfxRect q1 = gv_glide(&g, para);
  float esperado = 1.0f - expf(-(float)NV_MOTION_FOCUS_K/60.0f);
  printf("[guia-glide] 1o quadro a 60 fps: x=%.4f y=%.4f w=%.4f h=%.4f (esperado %.4f)\n",
         q1.x/100.0f, q1.y/200.0f, (q1.w-100)/200.0f, (q1.h-50)/100.0f, esperado);
  CHECK(fabsf(q1.x/100.0f - esperado) < 0.002f && fabsf(q1.y/200.0f - esperado) < 0.002f &&
        fabsf((q1.w-100)/200.0f - esperado) < 0.002f && fabsf((q1.h-50)/100.0f - esperado) < 0.002f,
        "gv_glide covers ~34% of x/y/w/h on the first 60 fps frame");
  float t60 = glide_t95_ms(1.f/60), t120 = glide_t95_ms(1.f/120), t1000 = glide_t95_ms(1.f/1000);
  printf("[guia-glide] t95: 60fps=%.1f ms 120fps=%.1f ms 1000fps=%.1f ms\n", t60, t120, t1000);
  CHECK(t60 >= 115 && t60 <= 135, "gv_glide t95 at 60 fps is 115..135 ms");
  CHECK(t120 >= 115 && t120 <= 135, "gv_glide t95 at 120 fps is 115..135 ms");
  CHECK(t1000 >= 115 && t1000 <= 135, "gv_glide t95 at 1000 fps is 115..135 ms");
  /* Tecla segurada: o alvo anda 1000 px/s; atraso de regime = v/K = 40 px (40 ms). */
  GVGlide seg = {0};
  gv_dt = 1.f/60;
  gv_glide(&seg, (GfxRect){0, 0, 10, 10});
  float alvo = 0;
  GfxRect r = {0};
  for (int frame = 0; frame < 240; frame++) { alvo += 1000.0f/60.0f; r = gv_glide(&seg, (GfxRect){alvo, 0, 10, 10}); }
  printf("[guia-glide] atraso em regime (1000 px/s): %.2f px = %.1f ms\n", alvo - r.x, (alvo - r.x));
  CHECK(alvo - r.x > 25 && alvo - r.x < 44, "held key keeps the ring under 44 ms (K=25) behind the target, not ~90 ms");
  /* dt == 0 com estado vivo: devolve o estado atual, nunca salta para o alvo. */
  GVGlide vivo = {0};
  gv_dt = 1.f/60;
  gv_glide(&vivo, de);
  gv_glide(&vivo, para);
  GVGlide antes = vivo;
  gv_dt = 0.0f;
  GfxRect z = gv_glide(&vivo, (GfxRect){900, 900, 900, 900});
  CHECK(z.x == antes.x && z.y == antes.y && z.w == antes.w && z.h == antes.h &&
        vivo.x == antes.x && vivo.y == antes.y && vivo.w == antes.w && vivo.h == antes.h && vivo.ok,
        "gv_glide with dt == 0 and a live state returns the current rect (no snap)");
  GVGlide novo = {0};
  GfxRect inicial = gv_glide(&novo, (GfxRect){7, 8, 9, 10});
  CHECK(inicial.x == 7 && inicial.y == 8 && inicial.w == 9 && inicial.h == 10 && novo.ok,
        "gv_glide initialises on the target when there is no state yet");
  /* Movimento reduzido: salto imediato. */
  anim_politica_reduzida = 1;
  gv_dt = 1.f/60;
  GVGlide red = {0};
  gv_glide(&red, de);
  GfxRect rr = gv_glide(&red, para);
  CHECK(rr.x == para.x && rr.y == para.y && rr.w == para.w && rr.h == para.h, "reduced motion snaps gv_glide to the target");
  anim_politica_reduzida = red0;
  gv_dt = dt0;
}

static void test_grid_focus(void) {
  const int minutes[] = {10, 18, 30, 60};
  const time_t start = gd_t_base();
  const GfxRect dock = gd_doca();
  GVCh saved[] = {gv_ch[0], gv_ch[1]};
  int reduced = anim_politica_reduzida;
  float dt = gv_dt;
  gv_zone = gv_top = gv_tdesl = 0;
  gv_tmin = 0;
  gv_tfoc = start + 1;
  gv_ch[0].np = 1;
  gv_ch[0].p[0] = (EpgProg){.ini=start, .fim=start+118*60, .titulo="Match", .desc=""};
  gv_ch[1].np = 2;
  for (int mode = 0; mode <= 1; mode++) {
    anim_politica_reduzida = mode;
    for (unsigned i = 0; i < sizeof minutes / sizeof *minutes; i++) {
      time_t end = start + minutes[i]*60;
      gv_ch[1].p[0] = (EpgProg){.ini=start-22*60, .fim=end, .titulo="News", .desc=""};
      gv_ch[1].p[1] = (EpgProg){.ini=end, .fim=end+3600, .titulo="Economy", .desc=""};
      float boundary = gd_px(dock, end);
      gv_lin = 0;
      gv_gfoco.ok = 0;
      gd_grade(dock);
      CHECK(gv_gfoco.x + gv_gfoco.w > boundary, "source focus spans a longer programme");
      gv_event(SDLK_DOWN, 0);
      CHECK(gv_lin == 1 && gv_prog(gv_focus()) == &gv_ch[1].p[0], "Down keeps the selected time");
      /* Down on frame 22 at 60 Hz puts frame 33 at 200 ms. */
      int contained = 1;
      for (int frame = 22; frame <= 66; frame++) {
        gv_dt = ((frame*1000+30)/60 - ((frame-1)*1000+30)/60) / 1000.f;
        gd_grade(dock);
        int inside = gv_gfoco.ok && gv_gfoco.w > 8 && gv_gfoco.x + gv_gfoco.w <= boundary - 9.99f;
        contained &= inside;
        if (frame == 33) CHECK(inside, "short focus stays inside the slot at frame 33");
      }
      CHECK(contained, "focus stays within the slot throughout the transition");
      CHECK(gv_gfoco.ok && fabsf(gv_gfoco.x + gv_gfoco.w - boundary + 10) < .01f,
            "grid focus settles at the programme edge with the original gap");
      CHECK(gd_px(dock, end) == boundary && gv_tdesl == 0 && gv_tmin == 0, "Down preserves the timeline");
      gv_event(SDLK_UP, 0);
      CHECK(gv_lin == 0 && gv_zone == 0, "Up returns to the previous channel");
    }
  }
  for (int mode = 0; mode <= 1; mode++) {
    anim_politica_reduzida = mode;
    test_offset_grid_focus(dock, start + 3600);
  }
  anim_politica_reduzida = 0;
  test_foco_folha_mola();
  test_glide_primeira_ordem();
  for (int mode = 0; mode <= 1; mode++) {
    test_inversao_buscar_opcoes(dock, mode);
    test_descida_durante_rolagem_horizontal(dock, start + 3600, SDLK_DOWN, mode);
    test_descida_durante_rolagem_horizontal(dock, start + 3600, SDLK_UP, mode);
  }
  gv_ch[0] = saved[0];
  gv_ch[1] = saved[1];
  gv_tfoc = 0;
  gv_dt = dt;
  gv_gfoco.ok = 0;
  anim_politica_reduzida = reduced;
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
#ifdef __APPLE__
  /* The real grid scissor and hero material issue GL calls even headless. */
  CGLPixelFormatAttribute attributes[] = {kCGLPFAAllowOfflineRenderers, 0};
  CGLPixelFormatObj format;
  CGLContextObj contextGL;
  GLint format_count;
  assert(CGLChoosePixelFormat(attributes, &format, &format_count) == kCGLNoError && format_count > 0);
  assert(CGLCreateContext(format, NULL, &contextGL) == kCGLNoError);
  CGLDestroyPixelFormat(format);
  assert(CGLSetCurrentContext(contextGL) == kCGLNoError);
#endif
  dados_iniciar(getenv("NUVIO_DADOS"));
  context();
  stagingZerar(); sTeto = 30000;
  for (int i = 0; i < 2; i++) {
    int f = sFonte(i ? LTV_ADDON : LTV_M3U, i ? "addon" : "m3u", i ? "Live addon" : "IPTV playlist", "");
    GCru c = {0};
    c.id = i ? "channel-b" : "channel-a"; c.nome = i ? "Channel B" : "Channel A";
    c.grupo = "News"; c.desc = c.epgId = c.tvgNome = c.url = c.ua = c.ref = "";
    c.logo=i?"":"https://logos.invalid/channel-a.png";
    sGrupoInfo(f, c.grupo, 1); sCanalAdd(f, &c); sLtvF[f].total++;
  }
  favLido = 1; adotarStaging(); estado = G_PRONTO; aberta = 1;
  snprintf(screen, sizeof screen, "cartoes");
  snprintf(gv_pagina, sizeof gv_pagina, "cartoes");
  gv_lin = 1; gv_top = 1; gv_card = 1; gv_zone = 6; focus = 42;
  /* Observe the actual labels emitted by Manage sources. */
  g5ui_open("fontes-gerenciar");
  /* The text boundary records labels even without a font or GL context. */
  sources_screen();
  extern int saw_iptv, saw_addon, saw_empty;
  CHECK(saw_iptv && saw_addon && !saw_empty, "manage lists both live sources without a v5 draft");
  gv_voltar();
  gv_assistir("channel-b");
  CatItem it = {0};
  int preview = guia_pediu_preview(&it);
  CHECK(preview && !strcmp(it.imdb, "channel-b") && !pediuCanal, "first OK requests preview only");
  float x,y,w,h;
  guia_preview_rect(&x,&y,&w,&h);
  /* Fluxo 05 Lote 1: o video fica sempre em cena, em tela cheia, sob a dock. */
  CHECK(x == 0 && y == 0 && w == NV_TELA_W && h == NV_TELA_H,
        "Cards native window matches the drawn full-screen preview");
  /* Simulate the app accepting that request using the real player state. */
  player_mini_no_guia(x, y, w, h);
  player_manter_mini();
  CatItem tv = {.tipo="channel", .imdb="channel-b", .titulo="Channel B"};
  cat_definir(&tv, 1); player_abrir(0, NULL); player_marcar_canal(&tv);
  static const VideoSimulacao sim = {.aceita=1, .pronto=1, .tocando=1};
  CHECK(!guia_preview_no_ar(), "idle preview remains dark until a video frame is ready");
  video_simular(&sim); player_definir_fonte("https://example.invalid/live.m3u8");
  CHECK(guia_preview_no_ar(), "accepted preview source reveals video while guide stays open");
  /* Record the real app dispatch, including a previously muted player. */
  snprintf(screen,sizeof screen,"grade");
  preview_volume=0;guide_audio_tick();
  CHECK(preview_volume==100,"Grade preview defaults to audible and clears prior mute");
  ajustes_definir_guia_previa_sem_som(1);guide_audio_tick();
  CHECK(preview_volume==0,"explicit guide mute sends volume zero");
  ajustes_definir_guia_previa_sem_som(0);guide_audio_tick();
  CHECK(preview_volume==100,"guide audio toggle restores player volume");
  ajustes_definir_guia_previa_sem_som(1);guide_audio_tick();
  snprintf(screen,sizeof screen,"cartoes");guide_audio_tick();
  CHECK(preview_volume==0,"saved guide mute also applies to Cards");
  player_restaurar();guide_audio_tick();
  CHECK(preview_volume==100,"full-screen handoff restores sound after muted preview");
  player_minimizar_para_guia(x,y,w,h);guide_audio_tick();
  CHECK(preview_volume==0,"returning to guide respects saved mute");
  ajustes_definir_guia_previa_sem_som(0);guide_audio_tick();
  /* The now-watching card must describe the stream, even with another row selected. */
  snprintf(screen,sizeof screen,"grade");snprintf(gv_pagina,sizeof gv_pagina,"grade");
  gv_lin=0;gv_snap_force=1;gv_snapshot();
  CHECK(!strcmp(gv_ch[0].logo,"https://logos.invalid/channel-a.png")&&!gv_ch[1].logo[0],
        "playlist logo URL reaches v5 snapshot and missing logo keeps fallback");
  test_grid_focus();
  /* Fluxo 05 (atlas JVCsq, camada «Focused broadcast», G-03): the hero over the
   * video describes the focused cell, not the stream behind the dock. */
  saw_channel_a=saw_channel_b=0;gd_heroi(1);
  CHECK(saw_channel_a&&!saw_channel_b,"hero describes the focused row while another channel plays");
  float px,py,pw,ph;guia_preview_rect(&px,&py,&pw,&ph);
  CHECK(px==0&&py==0&&pw==NV_TELA_W&&ph==NV_TELA_H,
        "Grade preview fills the screen under the dock");
  VideoSimulacao sized=sim;sized.largura=720;sized.altura=576;video_simular(&sized);
  guia_preview_rect(&px,&py,&pw,&ph);
  CHECK(pw==NV_TELA_W&&ph==NV_TELA_H,
        "Grade frame stays fixed across source aspect changes");
  video_simular(&sim);
  gv_zone=2;gv_activate();
  CHECK(guia_pediu_restaurar(),"OK on the playing card restores its channel rather than selected row");
  /* Pointer selection must update the zone before the next remote key. */
  /* The source footer moved to Options (G-04): pointer on a grid row then Up. */
  gv_zone=0;gv_lin=1;point_focus(GD_ID_LINHA+1,0);gv_event(SDLK_UP,0);
  CHECK(gv_zone==0&&gv_lin==0,"pointer focus on a row, then Up walks the grid");
  /* Devin Review #983: row pointer IDs never land on a control ID. */
  CHECK(GD_ID_LINHA>5199&&GD_ID_CARTAO>GD_ID_LINHA+G5_CAP,"grid and Cards pointer IDs stay clear of control IDs");
  /* Stale strip focus (zone 7) with no strip on screen: OK does nothing. */
  {CatItem none;while(guia_pediu_preview(&none));guia_pediu_restaurar();}
  gv_zone=7;gv_lin=0;focus=1710;gv_activate();
  {CatItem none;CHECK(!strcmp(screen,"grade")&&!guia_pediu_preview(&none)&&!guia_pediu_restaurar(),"error-strip action ignored without the strip on screen");}
  gv_zone=0;
  /* Devin Review #983: an Options filter reads the choice before closing. */
  gv_grupo[0]=0;gv_go("opcoes");focus=5101;gv_activate();
  CHECK(!strcmp(screen,"grade")&&!strcmp(gv_grupo,GV_FAV),"Options Favorites filter applies the chosen filter");
  gv_grupo[0]=0;gv_go("opcoes");focus=5100;gv_activate();
  CHECK(!gv_grupo[0],"Options Live filter clears the filter");
  gv_snap_force=1;gv_snapshot();
  /* Codex #983: Back mid-opening reverses from the island's current shape. */
  gv_go("opcoes");gv_folha_t=.3f;gd_ilha_passo(gv_folha_t,1);{float k0=gd_ilha_k;
   gv_voltar();gd_ilha_passo(gv_sai_t,0);
   CHECK(fabsf(gd_ilha_k-k0)<.01f&&gv_sai_t<1,"Back mid-opening keeps the island shape");}
  gv_sai_t=0;gv_sai[0]=0;
  /* Codex #983: Cards columns fit the dock width in portrait and on TV. */
  CHECK(gd_cart_cols((GfxRect){48,574,1824,458})==3,"TV dock keeps three category columns");
  CHECK(gd_cart_cols((GfxRect){48,574,984,458})<3,"narrow dock drops category columns");
  /* Codex #983: the preview lock clears when the guide reopens. */
  snprintf(gv_prev_trava,sizeof gv_prev_trava,"%s","channel-a");gv_abrir("grade");
  CHECK(!gv_prev_trava[0],"reopening the guide clears the preview lock");
  gv_zone=0;gv_top=0;gv_lin=0;gv_npins=1;
  const int up[]={1,5,5},down[]={5,1,0};
  for(unsigned i=0;i<3;i++){gv_event(SDLK_UP,0);CHECK(gv_zone==up[i],"Up follows grid, pins, actions, tabs");}
  for(unsigned i=0;i<3;i++){gv_event(SDLK_DOWN,0);CHECK(gv_zone==down[i],"Down retraces tabs, actions, pins, grid");}
  /* App capture 8b7520437: leaving Search with Down kept focus=1104, so OK on
   * the grid row opened the Search sheet instead of tuning the channel. */
  CHECK(focus!=1104,"leaving the actions row drops the Search focus");
  gv_activate();
  {CatItem none;CHECK(strcmp(screen,"busca-tv")&&guia_pediu_preview(&none),"OK on the grid after the actions row tunes the row");
   while(guia_pediu_preview(&none));}
  if(strcmp(screen,"grade"))gv_go("grade");gv_zone=0;gv_top=0;gv_lin=0;
  /* App capture 36d8e68b3: the guide opened on row 0 with the previous
   * screen's focus (1105), and the remote's OK opened Options. */
  focus=1105;gv_abrir("grade");
  CHECK(focus==-1&&gv_zone==0,"opening the guide drops the previous screen's focus");
  focus=1105;gv_zone=0;gv_ok_desde=1;gv_ok_longo=0;gv_tecla_solta(SDLK_RETURN);
  {CatItem none;CHECK(!strcmp(screen,"grade")&&guia_pediu_preview(&none),"remote OK on a row ignores a stale top-bar focus");
   while(guia_pediu_preview(&none));}
  if(strcmp(screen,"grade"))gv_go("grade");gv_zone=0;gv_top=0;gv_lin=0;
  /* The favourites row stays reachable without pins: «All N» opens the library. */
  gv_npins=0;gv_zone=0;gv_event(SDLK_UP,0);
  CHECK(gv_zone==1&&gv_pin==0,"Up reaches the favourites row even without pins");
  gv_event(SDLK_UP,0);
  CHECK(gv_zone==5&&focus==1104,"Up from favourites reaches Search");
  gv_zone=0;gv_npins=1;
  for(int i=0;i<3;i++)gv_event(SDLK_UP,0);
  for(int i=0;i<3;i++){gv_event(SDLK_ESCAPE,0);CHECK(gv_zone==down[i],"Back retraces the vertical focus chain");}
  gv_side_open=0;gv_exit_armed=0;
  snprintf(screen,sizeof screen,"cartoes");snprintf(gv_pagina,sizeof gv_pagina,"cartoes");
  gv_lin=1;gv_top=1;gv_card=1;gv_zone=6;focus=42;
  pediuCanal = 0;
  gv_assistir("channel-b");
  CHECK(guia_pediu_restaurar() && !guia_pediu_preview(&it) && !pediuCanal && g5ui_active(), "second OK restores same stream");
  player_restaurar();
  player_minimizar_para_guia(100, 100, 800, 450);
  guia_adotar_canal("channel-b");
  CHECK(g5ui_active() && !strcmp(screen, "cartoes") && gv_lin == 1 && gv_top == 1 && gv_card == 1 && gv_zone == 6 && focus == 42,
        "Back keeps v5 page, scroll and channel focus");
  player_encerrar();
  snprintf(screen,sizeof screen,"grade");snprintf(gv_pagina,sizeof gv_pagina,"grade");
  /* The dock height (t, T4) moves only the glass dock: the video stays full screen. */
  gd_doca_alta=1;gd_doca_p=1;guia_preview_rect(&x,&y,&w,&h);
  CHECK(x==0&&y==0&&w==NV_TELA_W&&h==NV_TELA_H,"high dock keeps the full-screen preview");
  gd_doca_alta=0;gd_doca_p=0;guia_preview_rect(&x,&y,&w,&h);
  CHECK(x==0&&y==0&&w==NV_TELA_W&&h==NV_TELA_H,"low dock keeps the full-screen preview");
  /* Sports must remain usable without ESPN events or any EPG. */
  stagingZerar();
  int sports_source=sFonte(LTV_M3U,"sports-fixture","Fixture","");
  const char *sports_groups[]={"SPORTS","Esportes","DAZN","ESPN","News"};
  for(int i=0;i<5;i++){
    char id[32];snprintf(id,sizeof id,"fixture-%d",i);
    char name[48];snprintf(name,sizeof name,"Live fixture %d",i);
    GCru c={0};c.id=id;c.nome=i==4?"CNN":name;c.grupo=sports_groups[i];
    c.logo=c.desc=c.epgId=c.tvgNome=c.url=c.ua=c.ref="";
    sGrupoInfo(sports_source,c.grupo,1);sCanalAdd(sports_source,&c);sLtvF[sports_source].total++;
  }
  adotarStaging();estado=G_PRONTO;query[0]=0;
  CHECK(gs_live(-1,NULL,NULL,NULL)==4,"Sports uses live SPORTS, Esportes, DAZN and ESPN groups without EPG");
  snprintf(query,sizeof query,"unmatched fixture");
  CHECK(gs_live(-1,NULL,NULL,NULL)==0,"Sports search has an explicit empty result");
  query[0]=0;gs_page=0;focus=2700;
  gs_activate();
  CHECK(guia_pediu_canal(&it),"Sports live card uses guide playback pipeline");
  source_loaded=0;draft.type=1;persist();
  CHECK(!source_loaded,"saving source settings does not mark an unfetched catalog loaded");
  snprintf(screen,sizeof screen,"vod-filmes");source_loaded=1;
  operation=2;worker_ok=worker_cancel=0;worker_profile=profile;worker_generation=catalog_generation;
  snprintf(worker_account,sizeof worker_account,"%s",account);
  assert(!pthread_create(&worker,NULL,failed_catalog,NULL));pthread_detach(worker);
  atomic_store(&busy,1);atomic_store(&ready,1);
  g5ui_update();
  CHECK(!source_loaded&&!atomic_load(&busy),"failed VOD publication clears loaded flag for next open");
  /* Browser entry must retain full-list fallback for broken category endpoints. */
  assert(xtream_conta_definir("http://fixture.invalid","fixture","fixture"));
  const char *failure_names[]={"","category HTTP 503","category JSON object",
                               "truncated category JSON","scoped items HTTP 503"};
  for(category_failure=1;category_failure<=4;category_failure++){
    printf("CASE: %s\n",failure_names[category_failure]);
    clear_catalog();memset(&draft,0,sizeof draft);draft.movies=draft.series=draft.live=1;
    use_saved=0;category_calls=0;action[0]=0;
    g5ui_open("vod-filmes");
    assert(atomic_load(&busy));
    finish_catalog();
    CHECK(worker_ok&&count==3&&total==3&&source_loaded&&category_calls>=3,
          "category failure still publishes movie, series and live lists");
    CHECK(category_fixture_inventory(category_failure==4?"Drama":"Uncategorized"),
          "fallback preserves movie 11, series 12 and live 11 with the expected category");
    int saved_failure=category_failure;category_failure=0;
    int calls_before=category_calls;
    g5ui_open("vod-filmes");
    CHECK(saved_failure==4||atomic_load(&busy),"browser retries missing category metadata");
    finish_catalog();
    CHECK(source_loaded&&!categories_missing&&category_calls>=calls_before&&category_fixture_inventory("Drama"),
          "category retry restores provider names without losing lists");
    calls_before=category_calls;
    g5ui_open("vod-series");finish_catalog();
    CHECK(source_loaded&&!vod_lazy&&category_calls==calls_before&&category_fixture_inventory("Drama"),
          "reopen keeps the recovered full catalog without retrying categories");
    category_failure=saved_failure;
    clear_vod_cache();
  }
  puts("CASE: category failure during direct full-list import");
  assert(xtream_conta_definir("http://direct.fixture.invalid","fixture","fixture"));
  clear_catalog();memset(&draft,0,sizeof draft);draft.movies=draft.series=draft.live=1;
  category_failure=1;use_saved=1;action[0]=0;
  g5ui_open("setup-importar");activate(4);
  assert(!strcmp(screen,"setup-categorias")&&atomic_load(&busy)&&operation==2);
  finish_catalog();
  CHECK(!vod_cache_checked&&source_loaded&&categories_missing&&category_fixture_inventory("Uncategorized"),
        "direct import publishes all lists even when categories fail");
  category_failure=0;
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(source_loaded&&!categories_missing&&!vod_lazy&&category_fixture_inventory("Drama"),
        "browser repairs imported categories without switching away from the full list");
  int calls_after_import=category_calls;
  g5ui_open("vod-series");finish_catalog();
  CHECK(source_loaded&&!vod_lazy&&category_calls==calls_after_import&&category_fixture_inventory("Drama"),
        "after direct import repair, reopen keeps all lists and provider names");
  clear_vod_cache();
  category_failure=0;clear_catalog();stagingZerar();
  for(int i=0;i<2;i++){
    int f=sFonte(LTV_M3U,i?"list-b":"list-a",i?"List B":"List A","");
    mixedVodAdd(f,G5_MOVIE,"same-id",i?"List B title":"List A title","http://fixture.invalid/movie.mp4","","Drama");
  }
  adotarStaging();estado=G_PRONTO;
  g5ui_open("vod-filmes");finish_catalog();
  int found[2]={0};
  for(int i=0;i<vod_data.count;i++){
    G5Item *item=vod_item(i);
    found[0]+=!strcmp(item->name,"List A title");found[1]+=!strcmp(item->name,"List B title");
  }
  CHECK(found[0]==1&&found[1]==1,"lazy publication keeps both lists with identical item IDs");
  /* App capture aacbf0a35: the empty guide opened with focus on Options,
   * because its body was not registered on the first frame. */
  stagingZerar();adotarStaging();estado=G_PRONTO;
  snprintf(screen,sizeof screen,"grade");gv_abrir("grade");gv_snap_force=1;gv_snapshot();
  /* First frames: the list is still loading, so only the skeleton is drawn. */
  estado=G_BAIXANDO;gv_zone=0;focus=-1;gv_screen();
  CHECK(focus==-1,"loading empty guide parks focus on no control (was Options)");
  estado=G_PRONTO;fioVivo=0;recarregarPend=0;gv_screen();
  CHECK(focus==1700,"empty guide focuses M3U list once the body appears");
  /* App capture 6dbf5beff: «102» with 381 channels tuned the channel but the
   * Grid stayed on row 0, because only the copied window was searched. */
  stagingZerar();{int f=sFonte(LTV_M3U,"many","Many","");
   for(int i=0;i<40;i++){char id[32],nm[32];snprintf(id,sizeof id,"many-%d",i);snprintf(nm,sizeof nm,"Many %d",i);
    GCru c={0};c.id=id;c.nome=nm;c.grupo="News";c.logo=c.desc=c.epgId=c.tvgNome=c.url=c.ua=c.ref="";
    sGrupoInfo(f,c.grupo,1);sCanalAdd(f,&c);sLtvF[f].total++;}}
  adotarStaging();estado=G_PRONTO;gv_grupo[0]=0;gv_fonte[0]=0;
  snprintf(screen,sizeof screen,"grade");snprintf(gv_pagina,sizeof gv_pagina,"grade");
  gv_off=0;gv_lin=0;gv_zone=0;gv_snap_force=1;gv_snapshot();
  snprintf(gv_numero,sizeof gv_numero,"35");gv_numero_confirmar();
  {GVCh *f=gv_focus();CHECK(gv_lin==34&&f&&!strcmp(f->id,"many-34"),"go to channel beyond the copied window moves the Grid focus");}
  /* Review #983: a removed source must not keep the filtered grid empty. */
  snprintf(gv_fonte,sizeof gv_fonte,"removed-source");gv_snap_force=1;gv_snapshot();
  CHECK(gv_match==40&&!gv_fonte[0],"removed source filter falls back to all channels");
  /* Review #983: Cards shows four rows, but Down/PageDown must reveal the
   * following channels instead of stopping on the fourth visible row. */
  gv_fonte[0]=0;snprintf(gv_pagina,sizeof gv_pagina,"cartoes");snprintf(screen,sizeof screen,"cartoes");
  gv_off=gv_lin=gd_cart_lin=0;gd_cart_lado=1;gv_zone=6;gv_snap_force=1;gv_snapshot();
  for(int i=0;i<4;i++)gv_event(SDLK_DOWN,0);
  CHECK(gd_cart_lin==4&&gv_off==1,"Cards Down reveals the fifth channel");
  gv_event(SDLK_PAGEDOWN,0);
  CHECK(gd_cart_lin==8&&gv_off==5,"Cards PageDown advances through the channel list");
  gv_event(SDLK_PAGEUP,0);
  CHECK(gd_cart_lin==4&&gv_off==4,"Cards PageUp returns through the channel list");
  {GfxRect d=gd_doca();int nc=gd_cart_cols(d);
   float lx=d.x+GD_PAD,lw=d.w-2*GD_PAD-24-(nc*277.0f-12);
   gd_cart_wheel=0;
   PonteiroRolagem roll={PONT_ROL_INICIO,1,0,0,lx+10,d.y+160};
   int aceita=gd_cart_rolar(&roll);
   roll.fase=PONT_ROL_MOVER;roll.delta=-69.0f;gd_cart_rolar(&roll);
   CHECK(aceita&&gd_cart_lin==5&&gv_off==4,"Cards wheel scrolls the channel list");}
  snprintf(gv_numero,sizeof gv_numero,"35");gv_numero_confirmar();
  {GVCh *f=gv_focus();CHECK(gd_cart_lin==34&&gv_off>0&&gd_cart_lin>=gv_off&&gd_cart_lin<gv_off+4&&f&&!strcmp(f->id,"many-34"),
    "numeric shortcut reveals its channel inside Cards");}
  /* Compact G-14 preview: the four remaining actions form one uninterrupted
   * D-pad path and Back returns to the originating channel row. */
  gv_off=gv_lin=gd_cart_lin=2;gd_cart_lado=1;gv_zone=6;gv_snap_force=1;gv_snapshot();
  gv_ok_segurado();
  CHECK(!strcmp(screen,"canal-opcoes")&&focus==1923,"compact channel menu opens on EPG action");
  num_focus=0;gv_folha_t=1;gv_screen();
  gv_event(SDLK_UP,0);
  CHECK(focus==1920,"compact channel menu reaches favorite action");
  gv_event(SDLK_DOWN,0);
  CHECK(focus==1923,"compact channel menu returns to EPG action");
  gv_event(SDLK_DOWN,0);
  CHECK(focus==1926,"compact channel menu reaches reminder action");
  gv_event(SDLK_DOWN,0);
  CHECK(focus==1916,"compact channel menu reaches recording action");
  gv_event(SDLK_DOWN,0);
  CHECK(focus==1916,"compact channel menu stops after the fourth action");
  gv_event(SDLK_ESCAPE,0);
  {GVCh *f=gv_canal_focado();
   CHECK(!strcmp(screen,"cartoes")&&gv_zone==6&&gd_cart_lado==1&&gd_cart_lin==2&&f&&!strcmp(f->id,"many-2"),
    "Back from compact channel menu returns to the originating channel");}
  query[0]=0;
  /* Review #983: a folha Opcoes nao pode parar na terceira fonte. */
  stagingZerar();sTeto=30000;char chave_d[LTV_CHAVE]="";
  for(int s=0;s<4;s++){
    char ref[32],nome[32],id[32];snprintf(ref,sizeof ref,"filter-%c",'a'+s);snprintf(nome,sizeof nome,"Fonte %c",'A'+s);snprintf(id,sizeof id,"filter-%c-1",'a'+s);
    int f=sFonte(LTV_M3U,ref,nome,"");
    if(s==3)snprintf(chave_d,sizeof chave_d,"%s",sLtvF[f].chave);
    GCru c={0};c.id=id;c.nome=nome;c.grupo="News";c.logo=c.desc=c.epgId=c.tvgNome=c.url=c.ua=c.ref="";
    sGrupoInfo(f,c.grupo,1);sCanalAdd(f,&c);sLtvF[f].total++;
  }
  adotarStaging();estado=G_PRONTO;gv_grupo[0]=0;gv_fonte[0]=0;
  saw_fonte_d=0;gv_go("opcoes");gd_opcoes_folha();
  CHECK(saw_fonte_d,"Options draws the fourth source filter");
  focus=GD_OP_FONTE_ID+3;gv_activate();
  CHECK(!strcmp(gv_fonte,chave_d),"Options activates the fourth source filter");
  {LtvPref *pd=ltv_pref(chave_d,1);assert(pd);pd->desligada=1;
   gv_snap_force=1;gv_snapshot();
   CHECK(!gv_fonte[0],"disabled source filter falls back to all channels");
   saw_fonte_d=0;gv_go("opcoes");gd_opcoes_folha();
   CHECK(!saw_fonte_d,"Options hides a disabled source filter");}
  /* Review #983: «Digitar no celular» abre o pareamento, nao o formulario da TV. */
  stagingZerar();adotarStaging();estado=G_PRONTO;snprintf(screen,sizeof screen,"vazio");focus=1703;gv_activate();
  CHECK(!strcmp(screen,"setup-celular-tv"),"empty-guide phone action opens phone pairing");
  celular_fechar();
  {CatItem none;while(guia_pediu_preview(&none));guia_pediu_restaurar();}
  /* Grade: EPG indisponivel ou atrasado nao pode prender a navegacao. O canal
   * sem grade sintoniza direto; se a grade so chegou mais adiante (sem programa
   * no ar, mas com um programa futuro), OK no agora tambem sintoniza o canal.
   * O retorno do player preserva a linha de origem. */
  stagingZerar();sTeto=30000;
  {int f=sFonte(LTV_M3U,"gap-grid","Gap grid","");
   const char *ids[]={"gap-none","gap-late","gap-after","gap-far","gap-mixed"};
   for(int i=0;i<5;i++){
     GCru c={0};c.id=ids[i];c.nome=ids[i];c.grupo="News";c.epgId=i==1?"xml-late":i==2?"xml-full":i==3?"xml-far":i==4?"xml-mixed":"";
     c.logo=c.desc=c.tvgNome=c.url=c.ua=c.ref="";
     sGrupoInfo(f,c.grupo,1);sCanalAdd(f,&c);sLtvF[f].total++;
   }}
  adotarStaging();estado=G_PRONTO;aberta=1;
  {time_t agora=time(NULL);char ini[32],fim[32],curi[32],curf[32],nxi[32],nxf[32],fari[32],farf[32],p1i[32],p1f[32],p2i[32],p2f[32],mxi[32],mxf[32],xml[3600];
   format_epg_time(agora+3600,ini,sizeof ini);format_epg_time(agora+7200,fim,sizeof fim);
   format_epg_time(agora-600,curi,sizeof curi);format_epg_time(agora+1800,curf,sizeof curf);
   format_epg_time(agora+1800,nxi,sizeof nxi);format_epg_time(agora+3600,nxf,sizeof nxf);
   format_epg_time(agora+4*3600,fari,sizeof fari);format_epg_time(agora+5*3600,farf,sizeof farf);
   format_epg_time(agora-5400,p1i,sizeof p1i);format_epg_time(agora-3600,p1f,sizeof p1f);
   format_epg_time(agora-3000,p2i,sizeof p2i);format_epg_time(agora-1800,p2f,sizeof p2f);
   format_epg_time(agora+1800,mxi,sizeof mxi);format_epg_time(agora+3600,mxf,sizeof mxf);
   snprintf(xml,sizeof xml,
     "<tv><channel id=\"xml-late\"><display-name>Gap Late</display-name></channel>"
     "<channel id=\"xml-full\"><display-name>Gap Full</display-name></channel>"
     "<channel id=\"xml-far\"><display-name>Gap Far</display-name></channel>"
     "<channel id=\"xml-mixed\"><display-name>Gap Mixed</display-name></channel>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-late\"><title>Late future</title></programme>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-full\"><title>Full current</title></programme>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-full\"><title>Full future</title></programme>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-far\"><title>Far future</title></programme>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-mixed\"><title>Mixed past one</title></programme>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-mixed\"><title>Mixed past two</title></programme>"
     "<programme start=\"%s\" stop=\"%s\" channel=\"xml-mixed\"><title>Mixed future</title></programme></tv>",
     ini,fim,curi,curf,nxi,nxf,fari,farf,p1i,p1f,p2i,p2f,mxi,mxf);
   assert(epg_xml_processar(xml)==7);
   guia_epg_manual_definir("gap-late","","xml-late");
   guia_epg_manual_definir("gap-after","","xml-full");
   guia_epg_manual_definir("gap-far","","xml-far");
   guia_epg_manual_definir("gap-mixed","","xml-mixed");}
  snprintf(screen,sizeof screen,"grade");snprintf(gv_pagina,sizeof gv_pagina,"grade");
  gv_grupo[0]=0;gv_fonte[0]=0;gv_off=gv_lin=gv_top=0;gv_zone=0;focus=-1;gv_tfoc=0;gv_snap_force=1;gv_snapshot();
  CHECK(gv_match==5&&gv_n>=5,"gap fixture publishes five fictional grid channels");
  CHECK(gv_ch[0].np==0&&gv_ch[1].np==1&&gv_ch[1].p[0].ini>time(NULL),"gap fixture has unavailable and delayed guide rows");
  gv_lin=0;gv_zone=0;focus=-1;gv_tfoc=0;
  gv_ok_desde=1;gv_ok_longo=0;gv_tecla_solta(SDLK_RETURN);
  {CatItem pick={0};CHECK(guia_pediu_preview(&pick)&&!strcmp(pick.imdb,"gap-none"),
    "Grid OK selects a channel whose schedule is unavailable");}
  player_mini_no_guia(0,0,NV_TELA_W,NV_TELA_H);player_manter_mini();
  {CatItem tv0={.tipo="channel",.imdb="gap-none",.titulo="gap-none"};
   cat_definir(&tv0,1);player_abrir(0,NULL);player_marcar_canal(&tv0);}
  player_restaurar();player_minimizar_para_guia(0,0,NV_TELA_W,NV_TELA_H);guia_adotar_canal("gap-none");
  {GVCh *f=gv_focus();CHECK(!strcmp(screen,"grade")&&gv_zone==0&&gv_lin==0&&f&&!strcmp(f->id,"gap-none"),
    "returning from the player keeps the unavailable-schedule grid row");}
  player_encerrar();
  {CatItem none;while(guia_pediu_preview(&none));guia_pediu_restaurar();}
  gv_lin=1;gv_zone=0;focus=-1;gv_tfoc=0;gv_snap_force=1;gv_snapshot();
  gv_ok_desde=1;gv_ok_longo=0;gv_tecla_solta(SDLK_RETURN);
  {CatItem pick={0};CHECK(guia_pediu_preview(&pick)&&!strcmp(pick.imdb,"gap-late"),
    "Grid OK selects a channel whose only programme starts later");}
  {CatItem tv1={.tipo="channel",.imdb="gap-late",.titulo="gap-late"};
   cat_definir(&tv1,1);player_abrir(0,NULL);player_marcar_canal(&tv1);}
  player_restaurar();player_minimizar_para_guia(0,0,NV_TELA_W,NV_TELA_H);guia_adotar_canal("gap-late");
  {GVCh *f=gv_focus();CHECK(!strcmp(screen,"grade")&&gv_zone==0&&gv_lin==1&&f&&!strcmp(f->id,"gap-late"),
    "returning from the player keeps the delayed-schedule grid row");}
  player_encerrar();
  {CatItem none;while(guia_pediu_preview(&none));guia_pediu_restaurar();}
  /* Controle na grade atrasada: DIREITA primeiro foca o primeiro programa
   * futuro; ESQUERDA devolve o agora antes de abrir a lateral. */
  gv_lin=1;gv_zone=0;focus=-1;gv_tfoc=0;gv_tdesl=0;gv_snap_force=1;gv_snapshot();
  gv_gfoco.ok=0;gd_grade(gd_doca());
  float foco_agora_w=gv_gfoco.w;
  CHECK(gv_gfoco.ok&&foco_agora_w>1000,"delayed grid row starts with full-row now focus");
  {time_t futuro=gv_ch[1].p[0].ini;
   gv_event(SDLK_RIGHT,0);
   CHECK(gv_tfoc==futuro,"remote Right first focuses the delayed channel's first future programme");
   gv_tmin=(float)gv_tdesl;gv_gfoco.ok=0;gd_grade(gd_doca());
   CHECK(gv_gfoco.ok&&gv_gfoco.w<foco_agora_w*.75f,"remote Right narrows focus from the row to the first future cell");
   gv_event(SDLK_LEFT,0);
   CHECK(gv_tfoc==0&&gv_zone==0&&!gv_side_open,"remote Left returns from future focus to now before opening the sidebar");
   gv_event(SDLK_LEFT,0);
   CHECK(gv_side_open&&gv_zone==3,"remote Left at now opens the sidebar");
   gv_side_leave();}
  /* Lacuna com passado e futuro: ao voltar do futuro, ESQUERDA atravessa a
   * lacuna para o agora; nao pode parar num programa que ja terminou. */
  gv_lin=4;gv_zone=0;focus=-1;gv_tfoc=0;gv_tdesl=0;gv_snap_force=1;gv_snapshot();
  CHECK(gv_ch[4].np==3&&gv_ch[4].p[1].fim<time(NULL)&&gv_ch[4].p[2].ini>time(NULL),
    "mixed gap fixture has two ended programmes and a future programme");
  gv_event(SDLK_RIGHT,0);
  CHECK(gv_tfoc==gv_ch[4].p[2].ini,"remote Right focuses the programme after a schedule gap");
  gv_event(SDLK_LEFT,0);
  CHECK(gv_tfoc==0&&gv_zone==0&&!gv_side_open,"remote Left across a schedule gap returns to now");
  /* Rever: no programa mais antigo carregado, ESQUERDA abre a biblioteca em
   * vez de voltar ao programa mais recente e prender a navegacao em ciclo. */
  snprintf(screen,sizeof screen,"catchup");
  gv_lin=4;gv_zone=0;focus=-1;gv_tfoc=0;gv_tdesl=0;gv_side_open=0;gv_snap_force=1;gv_snapshot();
  gv_event(SDLK_LEFT,0);
  CHECK(gv_tfoc==gv_ch[4].p[0].ini&&!gv_side_open,"Catch-up Left reaches the oldest loaded programme");
  gv_event(SDLK_LEFT,0);
  CHECK(gv_side_open&&gv_zone==3,"Catch-up Left at the oldest loaded programme opens the library");
  gv_side_leave();snprintf(screen,sizeof screen,"grade");
  /* Quando a programacao so comeca fora da janela visivel, a linha ainda
   * precisa manter um foco visivel; o foco nao pode sumir com a celula. */
  gv_lin=3;gv_zone=0;focus=-1;gv_tfoc=0;gv_tdesl=0;gv_tmin=0;gv_gfoco.ok=0;gv_snap_force=1;gv_snapshot();
  gd_grade(gd_doca());
  CHECK(gv_gfoco.ok&&gv_gfoco.w>100,"Grid keeps visible row focus when the only programme starts beyond the visible window");
  gv_event(SDLK_RIGHT,0);
  CHECK(gv_tfoc==gv_ch[3].p[0].ini&&gv_tdesl>0,"remote Right scrolls a far future programme into the grid window");
  gv_tmin=(float)gv_tdesl;gv_gfoco.ok=0;gd_grade(gd_doca());
  CHECK(gv_gfoco.ok&&gv_gfoco.w>100,"explicit far future focus remains visible after horizontal scrolling");
  /* Com grade normal, navegar explicitamente para um programa futuro mantem o
   * comportamento de lembrete; a correcao vale apenas para o OK no agora. */
  gv_lin=2;gv_zone=0;focus=-1;gv_tfoc=0;gv_tdesl=0;gv_tmin=0;gv_snap_force=1;gv_snapshot();
  CHECK(gv_ch[2].np>=2,"gap fixture has current and future programmes for reminder control");
  {time_t futuro=gv_ch[2].p[1].ini;
   gv_event(SDLK_RIGHT,0);
   CHECK(gv_tfoc==futuro,"remote Right reaches the future programme cell");
   gv_ok_desde=1;gv_ok_longo=0;gv_tecla_solta(SDLK_RETURN);
   CatItem pick={0};
   CHECK(!guia_pediu_preview(&pick)&&guia_lembrete_achar("gap-after",futuro,"Full future")>=0,
     "OK on an explicitly focused future programme still sets the reminder");}
  player_encerrar();
  {CatItem none;while(guia_pediu_preview(&none));guia_pediu_restaurar();}
  /* Review #983: a dock fixa a prévia em tela cheia; o seletor Cartão/Grande
   * legado não pode continuar navegável como se ainda tivesse efeito. */
  { int sem_tamanho=1;for(size_t ai=0;ai<sizeof gv_aj_ids/sizeof *gv_aj_ids;ai++)if(gv_aj_ids[ai]==1942)sem_tamanho=0;
    CHECK(sem_tamanho,"guide options remove the ineffective preview-size row");
    gv_aj_sub=0;focus=1940;gv_ajustes_move(SDLK_DOWN);
    CHECK(focus==1944,"guide options navigation skips the removed preview-size row"); }
  /* Review #983: em retrato, um programa de 15 min pode ficar abaixo de 60 px,
   * mas o slot nao pode sumir: o titulo entra em forma compacta cortada. */
  { EpgProg curto={0};curto.ini=gd_t_base()+3600;curto.fim=curto.ini+900;curto.titulo="Portrait short";curto.desc="";
    GVCh estreito={0};snprintf(estreito.id,sizeof estreito.id,"portrait-short");snprintf(estreito.nome,sizeof estreito.nome,"Portrait");
    estreito.np=1;estreito.p[0]=curto;saw_short_program=0;
    gd_celulas((GfxRect){0,0,900,458},0,GV_ROW_H,&estreito,0,NULL,0);
    CHECK(saw_short_program,"portrait short programme keeps a compact visible title"); }
  /* Cartoes e uma leitura do agora: ao voltar da navegacao temporal para essa
   * pagina, OK na linha sintoniza o canal em vez de virar lembrete. */
  gv_go("cartoes");
  gd_cart_lado=1;gd_cart_lin=gv_lin=2;gv_zone=6;focus=-1;
  CHECK(gv_tfoc==0,"entering Cards clears explicit future time focus");
  gv_ok_desde=1;gv_ok_longo=0;gv_tecla_solta(SDLK_RETURN);
  {CatItem pick={0};
   CHECK(guia_pediu_preview(&pick)&&!strcmp(pick.imdb,"gap-after")&&guia_lembrete_achar("gap-after",gv_ch[2].p[1].ini,"Full future")>=0,
     "Cards OK tunes the channel instead of toggling a stale future reminder");}
  player_encerrar();
  {CatItem none;while(guia_pediu_preview(&none));guia_pediu_restaurar();}
  /* Regression coverage for PR #1031 R1 findings (S1-S4, P2). */
  stagingZerar();free(mixedVod);mixedVod=NULL;nMixedVod=0;
  atomic_store(&vod_reg_mode,1);

  /* S1: cross-catalog refresh in lazy mode reloads v2 categories and items. */
  assert(xtream_conta_definir("http://s1.invalid","acct-a-s1","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,0);
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_lazy==1&&source_loaded==1&&vod_reg_has_row("DramaA-v1")&&vod_reg_has_item("MovieA-v1")&&
        atomic_load(&vod_reg_fulllist_calls)==0,
        "S1 initial lazy load publishes v1 categories and movies");
  atomic_store(&vod_reg_version,2);
  guia_recarregar(0);
  g5ui_update();
  CHECK(atomic_load(&busy),"S1 guia_recarregar(0) starts refresh on open VOD screen");
  finish_catalog();
  int calls_s1=atomic_load(&vod_reg_total_calls);
  for(int i=0;i<10;i++)g5ui_update();
  CHECK(vod_lazy==1&&source_loaded==1&&
        vod_refresh_revision==guia_catalog_refresh_revision()&&
        vod_refresh_stamp==catsnap_refresh_stamp(profile)&&
        vod_reg_has_row("DramaA-v2")&&!vod_reg_has_row("DramaA-v1")&&
        vod_reg_has_item("MovieA-v2")&&!vod_reg_has_item("MovieA-v1")&&
        atomic_load(&vod_reg_fulllist_calls)==0&&!atomic_load(&busy)&&
        atomic_load(&vod_reg_total_calls)==calls_s1,
        "S1 cross-catalog lazy refresh reloads v2 categories and items without full-list or spin");

  /* S2: switching vod-filmes <-> vod-series with fresh snapshot + 503 preserves vod_lazy. */
  assert(xtream_conta_definir("http://s2.invalid","acct-a-s2","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,0);
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_snapshot_served==1&&vod_lazy==1&&source_loaded==1&&vod_done_count[0]==2,
        "S2 fresh disk snapshot re-open keeps lazy state and marks movie rows done");
  atomic_store(&vod_reg_fail_items,2);
  int calls_before_s2=atomic_load(&vod_reg_total_calls);
  g5ui_open("vod-series");
  g5ui_update();
  assert(atomic_load(&busy));
  finish_catalog();
  int calls_after_s2_series=atomic_load(&vod_reg_total_calls);
  CHECK(calls_after_s2_series>calls_before_s2&&vod_snapshot_served==1&&vod_lazy==1&&
        atomic_load(&vod_reg_fulllist_calls)==0&&vod_done_count[0]==2,
        "S2 vod-series with fresh snapshot and 503 series stays lazy without full-list");
  atomic_store(&vod_reg_fail_items,0);
  g5ui_open("vod-filmes");
  for(int i=0;i<5;i++)g5ui_update();
  finish_catalog();
  CHECK(atomic_load(&vod_reg_total_calls)==calls_after_s2_series&&vod_lazy==1&&
        atomic_load(&vod_reg_fulllist_calls)==0&&vod_reg_has_item("MovieA-v1"),
        "S2 returning to vod-filmes makes zero extra requests and keeps movie items");

  /* S3: cross-catalog refresh in fallback mode reloads v2 without 60 FPS spin. */
  assert(xtream_conta_definir("http://s3.invalid","acct-a-s3","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,0);
  atomic_store(&vod_reg_fail_items,1);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_cache_checked==1&&!vod_lazy&&source_loaded==1&&!categories_missing&&
        count==3&&vod_reg_has_inv("MovieA-v1"),
        "S3 scoped item 503 transitions account cleanly to full-list fallback");
  atomic_store(&vod_reg_version,2);
  guia_recarregar(0);
  assert(guia_catalog_refresh_revision()!=vod_refresh_revision);
  g5ui_update();
  CHECK(atomic_load(&busy),"S3 cross-catalog refresh in fallback starts full-list reload");
  finish_catalog();
  int calls_s3=atomic_load(&vod_reg_total_calls);
  for(int i=0;i<12;i++)g5ui_update();
  CHECK(!vod_lazy&&source_loaded==1&&!categories_missing&&
        vod_refresh_revision==guia_catalog_refresh_revision()&&
        vod_refresh_stamp==catsnap_refresh_stamp(profile)&&
        vod_reg_has_inv("MovieA-v2")&&!vod_reg_has_inv("MovieA-v1")&&
        !strcmp(inventory[0].group,"DramaA-v2")&&!atomic_load(&busy)&&
        atomic_load(&vod_reg_total_calls)==calls_s3,
        "S3 fallback refresh publishes v2 and clears stale revision without spin");

  /* S4A: Xtream credential swap in healthy account clears Account A and loads Account B. */
  assert(xtream_conta_definir("http://s4a-a.invalid","acct-a-s4a","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,0);
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_lazy==1&&source_loaded==1&&vod_reg_has_row("DramaA-v1")&&vod_reg_has_item("MovieA-v1"),
        "S4A healthy Account A loaded before credential swap");
  assert(xtream_conta_definir("http://s4a-b.invalid","acct-b-s4a","pass-b"));
  guia_recarregar(1);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_lazy==1&&source_loaded==1&&atomic_load(&vod_reg_fulllist_calls)==0&&
        vod_reg_has_row("CinemaB")&&vod_reg_has_item("MovieB")&&vod_reg_has_group("CinemaB")&&
        !vod_reg_has_row("DramaA-v1")&&!vod_reg_has_item("MovieA-v1")&&
        !vod_reg_has_group("DramaA-v1")&&!vod_reg_has_inv("MovieA-v1")&&
        vod_refresh_revision==guia_catalog_refresh_revision(),
        "S4A healthy credential swap switches cleanly to Account B without Account A leakage");

  /* S4B: Xtream credential swap in fallback account resets fallback and loads Account B. */
  assert(xtream_conta_definir("http://s4b-a.invalid","acct-a-s4b","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,0);
  atomic_store(&vod_reg_fail_items,1);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_cache_checked==1&&!vod_lazy&&source_loaded==1&&!categories_missing&&
        count==3&&vod_reg_has_inv("MovieA-v1"),
        "S4B fallback Account A loaded before credential swap");
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  assert(xtream_conta_definir("http://s4b-b.invalid","acct-b-s4b","pass-b"));
  guia_recarregar(1);
  g5ui_open("vod-filmes");finish_catalog();
  int calls_s4b=atomic_load(&vod_reg_total_calls);
  for(int i=0;i<10;i++)g5ui_update();
  CHECK(vod_lazy==1&&source_loaded==1&&atomic_load(&vod_reg_fulllist_calls)==0&&
        count==0&&vod_reg_has_row("CinemaB")&&vod_reg_has_item("MovieB")&&
        vod_reg_has_group("CinemaB")&&!vod_reg_has_row("DramaA-v1")&&
        !vod_reg_has_item("MovieA-v1")&&!vod_reg_has_group("DramaA-v1")&&
        !vod_reg_has_inv("MovieA-v1")&&!atomic_load(&busy)&&
        atomic_load(&vod_reg_total_calls)==calls_s4b,
        "S4B fallback credential swap resets fallback and switches to Account B without leakage or spin");

  /* P2 Case 1: transient start(2) failure on op=6 fallback transition allows retry on reopen. */
  assert(xtream_conta_definir("http://p2-1.invalid","acct-a-p2","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,1);
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");
  vod_reg_wait_ready();g5ui_update();
  assert(atomic_load(&busy));
  vod_reg_wait_ready();
  LtvPref *xtp=ltv_pref("xt",1);assert(xtp);xtp->desligada=1;
  g5ui_update();
  int calls_p2a=atomic_load(&vod_reg_total_calls);
  for(int i=0;i<10;i++)g5ui_update();
  CHECK(!vod_lazy&&!source_loaded&&!atomic_load(&busy)&&
        atomic_load(&vod_reg_fulllist_calls)==0&&
        atomic_load(&vod_reg_total_calls)==calls_p2a,
        "P2 op=6 fallback transition with start(2)==0 leaves source_loaded=0 without spin");
  xtp->desligada=0;atomic_store(&vod_reg_fail_cat,0);
  g5ui_open("vod-filmes");
  CHECK(atomic_load(&busy),"P2 op=6 subsequent reopen retries full-list start(2)");
  finish_catalog();
  CHECK(!vod_lazy&&source_loaded==1&&count==3&&vod_reg_has_inv("MovieA-v1")&&
        !strcmp(inventory[0].group,"DramaA-v1")&&atomic_load(&vod_reg_fulllist_calls)>=2,
        "P2 op=6 subsequent reopen recovers full catalog");

  /* P2 Case 2: transient start(2) failure on op=7 fallback transition (after op=6 set source_loaded=1). */
  assert(xtream_conta_definir("http://p2-2.invalid","acct-a-p2b","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,0);
  atomic_store(&vod_reg_fail_items,1);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");
  vod_reg_wait_ready();g5ui_update();
  assert(atomic_load(&busy));
  vod_reg_wait_ready();g5ui_update();
  assert(atomic_load(&busy));
  vod_reg_wait_ready();
  xtp=ltv_pref("xt",1);assert(xtp);xtp->desligada=1;
  g5ui_update();
  int calls_p2b=atomic_load(&vod_reg_total_calls);
  for(int i=0;i<10;i++)g5ui_update();
  CHECK(!vod_lazy&&!source_loaded&&!atomic_load(&busy)&&
        atomic_load(&vod_reg_fulllist_calls)==0&&
        atomic_load(&vod_reg_total_calls)==calls_p2b,
        "P2 op=7 fallback transition with start(2)==0 clears prior source_loaded=1 without spin");
  xtp->desligada=0;atomic_store(&vod_reg_fail_items,0);
  g5ui_open("vod-filmes");
  CHECK(atomic_load(&busy),"P2 op=7 subsequent reopen retries full-list start(2)");
  finish_catalog();
  CHECK(!vod_lazy&&source_loaded==1&&count==3&&vod_reg_has_inv("MovieA-v1"),
        "P2 op=7 subsequent reopen recovers full catalog");

  /* Differential 1: a partial category cache must keep the published kinds and
   * retry the pending one on reopen (series categories returned 503). */
  assert(xtream_conta_definir("http://d1.invalid","acct-a-d1","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;memset(&draft,0,sizeof draft);draft.movies=draft.series=draft.live=1;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,2);
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(categories_missing&&vod_reg_has_inv("ShowA-v1"),
        "D1 series-only category 503 publishes the full list");
  char d1_key[65];snprintf(d1_key,sizeof d1_key,"%s",vod_cache_key);
  clear_catalog();group_count=0;catalog_group[0]=0;
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_snapshot_served&&vod_failed&&!vod_reg_has_row("SeriesA-v1"),
        "D1 partial category cache serves movies and reports the series error");
  int d1_calls=category_calls;
  atomic_store(&vod_reg_fail_cat,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(category_calls>d1_calls&&vod_reg_has_row("SeriesA-v1"),
        "D1 reopen retries only the pending series categories");
  g5ui_open("vod-series");finish_catalog();
  CHECK(vod_reg_has_item("ShowA-v1")&&vod_reg_visible("ShowA-v1"),
        "D1 series becomes visible after the server is normalized");
  g5ui_open("vod-filmes");finish_catalog();
  g5ui_open("vod-series");finish_catalog();
  CHECK(vod_reg_visible("ShowA-v1"),"D1 second reopen keeps the series visible");
  for(int k=0;k<2;k++)for(int c=0;c<2;c++){
    char file[160];snprintf(file,sizeof file,"guiav5-vod-%s-%d-%d.json",d1_key,k,c);dados_apagar(file);
  }

  /* Differential 2: a source reactivated after the catalog finished loading
   * must reconcile the index with the new mixed item, without a new transfer. */
  assert(xtream_conta_definir("http://d2.invalid","acct-a-d2","pass-a"));
  clear_catalog();group_count=0;catalog_group[0]=0;memset(&draft,0,sizeof draft);draft.movies=draft.series=draft.live=1;
  atomic_store(&vod_reg_version,1);atomic_store(&vod_reg_fail_cat,1);
  atomic_store(&vod_reg_fail_items,0);atomic_store(&vod_reg_fulllist_calls,0);
  vod_reg_guides(1,1);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_reg_visible("List A")&&vod_reg_visible("List B")&&vod_reg_visible("MovieA-v1"),
        "D2 both mixed lists and the Xtream movie publish during the 503 fallback");
  assert(guia_fonte_alternar(0));
  atomic_store(&vod_reg_fail_cat,0);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(!vod_reg_visible("List A")&&vod_reg_visible("List B")&&vod_reg_visible("MovieA-v1"),
        "D2 turning source A off hides only its movie");
  vod_reg_guides(0,1);assert(guia_fonte_alternar(0));
  g5ui_open("vod-filmes");finish_catalog();
  int d2_calls=atomic_load(&vod_reg_fulllist_calls);
  vod_reg_guides(1,1);
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_reg_has_inv("List A")&&vod_reg_has_item("List A"),
        "D2 reactivated source movie enters the inventory and the index");
  CHECK(vod_reg_visible("List A"),"D2 reactivated source movie is visible on the first reopen");
  CHECK(atomic_load(&vod_reg_fulllist_calls)==d2_calls,
        "D2 index reconciliation needs no extra catalog transfer");
  g5ui_open("vod-series");finish_catalog();
  g5ui_open("vod-filmes");finish_catalog();
  CHECK(vod_reg_visible("List A"),"D2 reactivated source movie stays visible on the second reopen");

  atomic_store(&vod_reg_mode,0);xtp->desligada=0;
#ifdef __APPLE__
  CGLSetCurrentContext(NULL);
  CGLDestroyContext(contextGL);
#endif
  SDL_Quit();
  return failures ? 1 : 0;
}

/* Capture rendered text; everything else uses production code. */
#undef txt_linha_corta_bruta
int saw_iptv, saw_addon, saw_empty;
TxtLinha test_source_text(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)r; (void)g; (void)b; (void)a; (void)w;
  if (strstr(s,"Channel A")) saw_channel_a=1;
  if (strstr(s,"Channel B")) saw_channel_b=1;
  if (!strcmp(s, "IPTV playlist")) saw_iptv = 1;
  if (!strcmp(s, "Live addon")) saw_addon = 1;
  if (!strcmp(s, "Fonte D")) saw_fonte_d = 1;
  if (!strcmp(s, "Nenhuma fonte")) saw_empty = 1;
  if (strstr(s, "Portrait short")) saw_short_program = 1;
  return (TxtLinha){0};
}
