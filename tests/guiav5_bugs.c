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
#define plrui_pilula_foco(...) ((void)0)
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

static int failures;
static int preview_volume = -1;
static void record_volume(int pct) { preview_volume = pct; }
static void guide_audio_tick(void) {
#define video_volume record_volume
#include "guide_audio.inc"
#undef video_volume
}
static int saw_channel_a, saw_channel_b;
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
      if(!acct_b&&atomic_load(&vod_reg_fail_cat)){*status=503;return NULL;}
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
static void *failed_catalog(void *unused){(void)unused;return NULL;}
static void finish_catalog(void){
  Uint32 began=SDL_GetTicks();
  while(atomic_load(&busy)&&SDL_GetTicks()-began<3000){g5ui_update();SDL_Delay(1);}
  assert(!atomic_load(&busy));
}
#define CHECK(ok, name) do { if (!(ok)) { fprintf(stderr, "FAIL: %s\n", name); failures++; } else puts("PASS: " name); } while (0)

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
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
  CHECK(x == GV_MX+GV_MW-358 && y == GV_BASE+16 && w == 330 && h == 176,
        "Cards native window matches the drawn preview");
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
  saw_channel_a=saw_channel_b=0;gv_hero(GV_BASE);
  CHECK(saw_channel_b&&!saw_channel_a,"card and preview describe the same playing channel despite grid focus");
  float px,py,pw,ph;guia_preview_rect(&px,&py,&pw,&ph);
  CHECK(px==GV_MX+GV_MW*.51f&&py==GV_CHIP_Y&&pw==GV_MW*.49f,
        "Grade preview occupies the owner's marked right frame");
  VideoSimulacao sized=sim;sized.largura=720;sized.altura=576;video_simular(&sized);
  guia_preview_rect(&px,&py,&pw,&ph);
  CHECK(pw==GV_MW*.49f&&ph==GV_BASE+gv_hh+40-GV_CHIP_Y,
        "Grade frame stays fixed across source aspect changes");
  video_simular(&sim);
  gv_zone=2;gv_activate();
  CHECK(guia_pediu_restaurar(),"OK on the playing card restores its channel rather than selected row");
  /* Pointer selection must update the zone before the next remote key. */
  gv_zone=0;gv_lin=1;point_focus(1202,0);gv_event(SDLK_RIGHT,0);gv_event(SDLK_UP,0);
  CHECK(gv_zone==0&&gv_lin==1,"source footer Up restores grid after pointer focus");
  gv_zone=0;gv_top=0;gv_lin=0;gv_npins=1;
  const int up[]={1,5,5},down[]={5,1,0};
  for(unsigned i=0;i<3;i++){gv_event(SDLK_UP,0);CHECK(gv_zone==up[i],"Up follows grid, pins, actions, tabs");}
  for(unsigned i=0;i<3;i++){gv_event(SDLK_DOWN,0);CHECK(gv_zone==down[i],"Down retraces tabs, actions, pins, grid");}
  gv_npins=0;gv_zone=0;gv_event(SDLK_UP,0);
  CHECK(gv_zone==5&&focus==1104,"Up skips absent pinned row");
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
  gv_hh=208;guia_preview_rect(&x,&y,&w,&h);
  CHECK(w==GV_MW*.49f&&h==GV_BASE+208+40-GV_CHIP_Y,
        "preview follows every frame of the hero spring");
  gv_hh=GV_HERO_H;guia_preview_rect(&x,&y,&w,&h);
  CHECK(w==GV_MW*.49f&&h==GV_BASE+GV_HERO_H+40-GV_CHIP_Y,
        "expanded guide exports the enlarged right frame");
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
  for(category_failure=1;category_failure<=4;category_failure++){
    clear_catalog();memset(&draft,0,sizeof draft);draft.movies=draft.series=draft.live=1;
    use_saved=0;category_calls=0;action[0]=0;
    g5ui_open("vod-filmes");
    assert(atomic_load(&busy));
    finish_catalog();
    CHECK(worker_ok&&count==3&&total==3&&source_loaded&&category_calls>=3,
          "category failure still publishes movie, series and live lists");
    CHECK(category_failure==4||(count==3&&!strcmp(inventory[0].group,"Uncategorized")&&
          !strcmp(inventory[1].group,"Uncategorized")&&!strcmp(inventory[2].group,"Uncategorized")),
          "unavailable or malformed categories use Uncategorized");
    int saved_failure=category_failure;category_failure=0;
    int calls_before=category_calls;
    g5ui_open("vod-filmes");
    CHECK(saved_failure==4||atomic_load(&busy),"browser retries missing category metadata");
    finish_catalog();
    CHECK(count==3&&source_loaded&&category_calls>=calls_before&&!strcmp(inventory[0].group,"Drama")&&
          !strcmp(inventory[1].group,"Drama")&&!strcmp(inventory[2].group,"Drama"),
          "category retry restores provider names without losing lists");
    category_failure=saved_failure;
  }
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

  atomic_store(&vod_reg_mode,0);xtp->desligada=0;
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
  if (!strcmp(s, "Nenhuma fonte")) saw_empty = 1;
  return (TxtLinha){0};
}
