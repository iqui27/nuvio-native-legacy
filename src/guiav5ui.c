/* Approved Guide v5, native renderer. No network work in drawing. */
#include "ilha.h"
#include "padrao_nuvio.h"
#include "guiav5ui.h"
#include "canallista.h"
#include "memtemp.h"
#include "xtream.h"
#include "m3u.h"
#include "stalker.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "sessao.h"
#include "dados.h"
#include "catsnapdisk.h"
#include "rede.h"
#include "js.h"
#include "jsw.h"
#include "admin.h"
#include "idioma.h"
#include "ajustes.h"
#include "progresso.h"
#include "teclado.h"
#include "corviva.h"
#include "celular.h"
#include "celbotao.h"
#include "guia.h"
#include "focovivo.h"
#include "player.h"
#include "video.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "plrui.h"
#include "badges.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "buscanorm.h"
#include "spotlight.h"
#include "tela21.h"
#include "focoprof.h"
#include "lembrete.h"
#include "guialembrete.h"
#include "segurar.h"
#include "ltv.h"
#include "horafmt.h"
#include "livetv_regras.h"
#include "esportesui.h"
#include "esportesnoticias.h"
#include "streams.h"
#include "fontescanais.h"
#include "epg.h"
#include "dvr.h"
#include "edremoto.h"
#include "companion.h"
#include "menu.h"
#include "relogiocap.h"
#include "idiomacod.h"
#include "idbase.h"
#include "f05_mov.h"
#define NV_TXT_TELA
#include "escala.h"
/* Folha que fecha (gv_fantasma): desenha, mas nao registra alvo de ponteiro.
 * Definido antes de qualquer funcao deste arquivo e dos .inc que ele inclui
 * (Esportes, evento, doca), para valer em gv_button, gv_opt e nas folhas
 * antigas tambem. */
static int gd_sem_ponteiro;
#define ponteiro_alvo(...) (gd_sem_ponteiro?(void)0:ponteiro_alvo(__VA_ARGS__))
#include <math.h>
#include <unistd.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>

static int gv_reduzir_movimento(void){return ajustes_animacoes_reduzidas()||anim_politica_reduzida;}
static float gv_bezier_eval(float t,float x1,float y1,float x2,float y2){
  if(t<=0.0f)return 0.0f;if(t>=1.0f)return 1.0f;
  float u=t;
  for(int i=0;i<6;i++){
    float mu=1.0f-u;
    float xu=3*mu*mu*u*x1+3*mu*u*u*x2+u*u*u;
    float dx=3*mu*mu*x1+6*mu*u*(x2-x1)+3*u*u*(1.0f-x2);
    if(fabsf(dx)<1e-6f)break;
    u-=(xu-t)/dx;if(u<0.0f)u=0.0f;else if(u>1.0f)u=1.0f;
  }
  float mu=1.0f-u;
  return 3*mu*mu*u*y1+3*mu*u*u*y2+u*u*u;
}
static float gv_ramp_ms(float cur,float dt,int ativo,float dur_ms){
  float target=ativo?1.0f:0.0f;
  if(gv_reduzir_movimento()||dur_ms<=0.0f)return target;
  float step=dt*1000.0f/dur_ms;
  if(ativo){cur+=step;return cur>1.0f?1.0f:cur;}
  cur-=step;return cur<0.0f?0.0f:cur;
}
#include <string.h>
#include <ctype.h>

/* Text scale (Ajustes > Escala de texto): the approved layout stays fixed and
 * every line of these screens is measured and drawn inside TXT_INI, like
 * t21_texto_linha. At 100% this is the plain path, bit for bit. Pages that
 * already run inside TXT_INI get k = 1: the text is not shrunk twice. */
static float g5_k(void){return gfx_escala_txt()/gfx_escala();}
static TxtLinha g5_esc(TxtLinha l,float k){l.w*=k;l.h*=k;return l;}
static TxtLinha g5_linha(TxtEstilo e,const char *s,int r,int g,int b,int a){float k=g5_k();TXT_INI();TxtLinha l=txt_linha(e,s,r,g,b,a);TXT_FIM();return g5_esc(l,k);}
static TxtLinha g5_linha_bruta(TxtEstilo e,const char *s,int r,int g,int b,int a){float k=g5_k();TXT_INI();TxtLinha l=txt_linha_bruta(e,s,r,g,b,a);TXT_FIM();return g5_esc(l,k);}
static TxtLinha g5_linha_corta(TxtEstilo e,const char *s,int r,int g,int b,int a,float m){float k=g5_k();TXT_INI();TxtLinha l=txt_linha_corta(e,s,r,g,b,a,m/k);TXT_FIM();return g5_esc(l,k);}
static TxtLinha g5_linha_corta_bruta(TxtEstilo e,const char *s,int r,int g,int b,int a,float m){float k=g5_k();TXT_INI();TxtLinha l=txt_linha_corta_bruta(e,s,r,g,b,a,m/k);TXT_FIM();return g5_esc(l,k);}
static void g5_desenhar(TxtLinha l,float x,float y){float k=g5_k();l.w/=k;l.h/=k;TXT_INI();txt_desenhar(l,x/k,y/k);TXT_FIM();}
static float g5_bloco(TxtEstilo e,const char *s,int r,int g,int b,float x,float y,float w,float ld,float a,int n){float k=g5_k();TXT_INI();float v=txt_bloco(e,s,r,g,b,x/k,y/k,w/k,ld,a,n);TXT_FIM();return v*k;}
static float g5_bloco_bruto(TxtEstilo e,const char *s,int r,int g,int b,float x,float y,float w,float ld,float a,int n){float k=g5_k();TXT_INI();float v=txt_bloco_bruto(e,s,r,g,b,x/k,y/k,w/k,ld,a,n);TXT_FIM();return v*k;}
#define txt_linha g5_linha
#define txt_linha_bruta g5_linha_bruta
#define txt_linha_corta g5_linha_corta
#define txt_linha_corta_bruta g5_linha_corta_bruta
#define txt_desenhar g5_desenhar
#define txt_bloco g5_bloco
#define txt_bloco_bruto g5_bloco_bruto

#define G5_CAP 4096
#define VOD_ITEM 10000
/* Every retained item may belong to a different provider category. */
#define G5_GROUPS G5_CAP
static struct {
  char server[256], user[96], password[96], playlist[2048], xmltv[1100], file[3100], name[96];
  int type, live, movies, series, epg;
} draft, work_draft, sources_saved_draft;
static G5Item *inventory, *staging;
static int count, staging_count, staging_total, total, profile=-1, dirty;
static char account[96], screen[48], previous[48], query[140], message[160], catalog_group[64];
static int focus, nav=-1, selected, edit=-1, playing, selected_season=1, credential_field, credential_caixa;
static unsigned g5_quadro_seq;
static int gv_ok_pressionado, gv_ok_solta_consumir;
static Uint32 gv_ok_desde;static int gv_ok_longo;
static char gv_numero[8]; static Uint32 gv_numero_desde;
static char gv_sai[48];static float gv_sai_t,gv_veu_t;   /* closing sheet, veil */
static int gv_n, gv_off, gv_match, gv_top, gv_total_n, gv_favs, gv_recent_n, gv_cats, gv_cats_total;
static SDL_Keycode gv_consumir_keyup;
static int gv_overlay(void);
static char gv_ed_canal_id[80];
static int gd_doca_opcoes_ret_ativo;
typedef struct{
  int ativo;
  char pagina[48], canal_id[80], grupo[64], fonte[LTV_CHAVE], categoria[64];
  int zona, lin, pin, card, cart_lado, cart_lin, focus_id, tdesl;
  time_t tfoc;
} G5FocoId;
static G5FocoId gv_side_origem, gv_ov_origem;
static void gv_salvar_foco_id(G5FocoId *dst);
static void gv_restaurar_foco_id(const G5FocoId *src);
static void gd_cabecalho(void);
static void gd_papel_foco(GfxRect r,float raioPx,float a);
static int gd_cab_fundo;
static void gd_pin_folha(void);
static F05Ilha gd_ilha_est;
static void gd_ilha_sync_est(void);
static void gd_ilha_abrir(const char *nome);
static void gd_folha_troca_iniciar(const char *ant);
static void gd_folha_troca_reset(void);
static void gd_folha_troca_avancar(float dt);
static void gd_busca_invalidar(void);
static void gd_doca_alternar_altura(void);
static void gd_doca_ajustar_recorte_baixo(void);
static void gd_saude_montar(void);
static size_t gv_json_esc(char *dst,size_t cap,const char *src);
static int gv_ilha_nome(const char *s);
static int mode=2, mv_count, mv_main, mv_target;
static GfxRect mv_rect(int slot);
/* UI slot indices include the main player; extra decoders are dense 0..2. */
static int mv_decoder(int slot){return slot-(slot>mv_main);}
static void mv_tick(void);
static void mv_picker_build(void);
static void mv_alts_build(void);
static int mv_conta(const char *key,XtreamConta *c);
static void multiview_screen(void);
static void mv_modal_draw(const char *s);
static int mv_activate(int id);
static void mv_canal_player_id(const G5Item *it, char *dst, size_t cap);
static int mv_event_keyup(SDL_Keycode k);
static int mv_event_keydown(SDL_Keycode k,int repeat);
static int mv_event_arrow(SDL_Keycode k);
/* Per-slot source key, playback controller and display state (see guiav5.h). */
static char mv_fonte[4][24];
static G5MvCtl mvctl;
static int mv_disp[4], mv_extra_on[4], mv_main_req, mv_aberto, mv_ok_held;
static Uint32 mv_born[4];
static int mv_ok[4];               /* quadro do Multiview ja nasceu */
static float gv_side,gv_side_v,gv_side_t,gv_veu_raw;
static int gv_return_zone,gv_return_focus,gv_side_open;
static int vod_return_focus,vod_sidebar,vod_selected_slot=-1;
/* Keep compact references for the full provider catalog; decode only visible cards. */
typedef struct {const char *json,*end;int item,row;}VodRef;
typedef struct {char id[64],name[64];int kind,start,count;float scroll,velocity;}VodRow;
#define V21_CW_MAX 20             /* cartoes do Continuar assistindo no VOD */
#define V21_CW_ID "\x01" "cw"     /* id da fileira (nenhuma categoria do provedor comeca em 0x01) */
typedef struct {char *json[2],*categories[2];VodRef *refs;VodRow *rows;int count,nrows;}VodCatalog;
static VodCatalog vod_data,vod_pending;
static int *vod_order,vod_size,vod_rows,vod_hero;
static VodRow *vod_layout;
static float vod_scroll,vod_scroll_v,vod_focus[64];
static int vod_focus_ids[64],vod_focus_next;
static void vod_free(VodCatalog *v){for(int i=0;i<2;i++){free(v->json[i]);free(v->categories[i]);}free(v->refs);free(v->rows);memset(v,0,sizeof *v);}
static void vod_rebuild(void);
static void vod_reindex(void);
static unsigned vod_revision;
static int vod_lazy, vod_failed, vod_cache_checked, vod_begin_pending;
static char vod_cache_key[65], vod_work_key[65], vod_request_id[64];
static int vod_request_kind;
static long long vod_refresh_stamp, vod_work_stamp;
static unsigned vod_refresh_revision;
static int vod_snapshot_served, worker_snapshot_served;
static char (*vod_done[2])[64];
static int vod_done_count[2];
static void vod_begin(void);
static void vod_tick(void);
static void vod_load_worker(void);
static void vod_index(VodCatalog *v,int mixed);
static G5Item vod_info,vod_info_pending;
static struct {
  pthread_t thread;
  atomic_int busy,ready;
  char server[256],user[96],password[96],action[160],account[96];
  int profile,ref,ok;
  unsigned revision;
} metadata;
static int vod_info_ref=-1,vod_info_request=-1;
static Uint32 vod_info_since;
static unsigned vod_info_revision;
static float gv_edge_x,gv_edge_y;   /* fim da lista: a peca em foco inteira cede e volta */
static AnimBorda gv_borda_x,gv_borda_y;
static int gv_exit_armed;
static int gv_arrow(SDL_Keycode k){return k==SDLK_LEFT||k==SDLK_RIGHT||k==SDLK_UP||k==SDLK_DOWN;}
static void gd_lado(void);
static void gv_snapshot(void);
static int gv_snap_force;
static char gv_pin_canal[80];        /* o canal que vai deixar de pedir PIN */
static Uint32 gd_op_atualiza;         /* quando «Atualizar agora» foi pedido */
static int gd_op_sub,gd_canal_sub;   /* a escolha aberta dentro de Opcoes (J-22) e do canal (J-25) */
static int pr_tem(int canal,const char *k);
static void pr_alternar(int canal,const char *k);
/* 0 fora do desenho (sempre calcula), 1 a calcular, 2.. resposta do quadro. */
static int gd_faixa_quadro;
static void gv_side_enter(void) __attribute__((unused));
static void gv_side_leave(void);
static G5Item mv_items[4], locked_item;
/* Picker rows: a header per configured Live TV source, then its channels
 * (favourites first), disabled when the source is at its connection limit. */
typedef struct{G5Item it;char fonte_nome[96],fonte_key[24];int cap,uso,fav,header,disabled;}MvPick;
#define MV_PICKS 192
static MvPick *picks;   /* alocado em mv_picker_build; npicks e 0 ate la */
static int npicks;
static MvPick mv_alts[32];
static int mv_nalt;
static G5Rules rules={.hide_adult=1,.max_age=18};
static G5Lease lease;
static int lease_seconds=7200, pin_settings, pin_result, rules_mode;
static int episodes_mode;
/* Pagina de serie (Fluxo 05 V-06..V-09): as temporadas reais do
 * get_series_info, o estado da lista (0 pronta, 1 carregando, 2 falha) e a
 * geracao do pedido — sair da pagina invalida a resposta que ainda vem. */
#define V21_TEMPORADAS 32
/* Ids do VOD do palco aberto: capsula do horizonte, pilulas de temporada e
 * «Tentar novamente» da lista de episodios. */
#define V21_ID_FILMES 811
#define V21_ID_SERIES 812
#define V21_ID_BUSCAR 813
#define V21_ID_CATEGORIAS 814
#define V21_ID_FONTES 803
#define V21_ID_DE_NOVO 869
#define V21_ID_LIMPAR 815      /* «Limpar» da busca sem resultado (V-17, nota 1) */
#define V21_ID_ADD_FONTE 816   /* «Adicionar fonte» da fonte sem VOD (V-18, nota 1) */
#define V21_ID_TEMPORADA 870
#define V21_ID_EP 20000         /* episodios da serie: longe dos 800s e do VOD_ITEM (10000..14095) */
static int v21k_series;       /* Biblioteca Kids (V-21): 0 Filmes, 1 Series */
static int v21k_ativo;         /* 0 fora da Biblioteca: a proxima entrada refaz o VM15 */
static int worker_seasons[V21_TEMPORADAS], worker_nseasons, worker_season;
static int v21_seasons[V21_TEMPORADAS], v21_nseasons, v21_serie_estado;
static unsigned v21_serie_ger, v21_serie_pedido;
static char groups[G5_GROUPS][64];
static unsigned char group_on[G5_GROUPS];
static int group_count, group_totals[G5_GROUPS];
/* Phone-guided setup: 1 = test/fetch posted, waiting worker; 2 = counts on the
 * phone, waiting for the final choices. Status never carries credentials. */
static int phone_stage, work_phone;
// Published after each completed catalog request; drawing never reads staging.
static atomic_int phone_counts[3], phone_parts;
static atomic_int busy, ready;
static int operation, worker_profile, worker_ok, worker_categories_missing;
static int categories_missing;
/* Lazy catalog is missing at least one requested category list. Keep the part
 * already published and retry only the pending kinds on the next open. */
static int vod_categories_pending;
static unsigned worker_generation, catalog_generation;
static atomic_int worker_cancel;
static char worker_account[96], action[160];
static XtreamConta tested;
static pthread_t worker;
static int source_loaded, test_ok, use_saved, committed;
static int save_failed;
static int sources_offset,sources_category_offset,sources_remove=-1;
static char sources_key[LTV_CHAVE],sources_edit[LTV_CHAVE];
static int sources_adding,sources_saved_use,sources_saved_count,sources_saved_total,sources_saved_loaded,sources_saved_groups;
static G5Item *sources_saved_inventory;
static char sources_saved_names[G5_GROUPS][64];
static unsigned char sources_saved_on[G5_GROUPS];
static void erase(void *p,size_t n);
static void sources_cancel(void){
  if(!sources_adding)return;
  worker_cancel=1;catalog_generation++;
  free(inventory);inventory=sources_saved_inventory;sources_saved_inventory=NULL;
  count=sources_saved_count;total=sources_saved_total;source_loaded=sources_saved_loaded;
  group_count=sources_saved_groups;memcpy(groups,sources_saved_names,sizeof groups);memcpy(group_on,sources_saved_on,sizeof group_on);
  draft=sources_saved_draft;use_saved=sources_saved_use;sources_adding=0;
  erase(&sources_saved_draft,sizeof sources_saved_draft);
}
static int sources_options;
static int catalog_fetch_pending;
static G5Item *series_catalog;
static int series_count, parent_series;
static char pin_value[96];
static int next_focus[1024], num_focus;
static const char *steps[]={"Tipo de fonte","Dados do provedor","Teste de conexão","Importar","Categorias","Guia de programação","Pronto"};
static const char *titles[]={"Adicione sua fonte ao Nuvio","Dados do provedor","Teste de conexão","Escolha o que importar","Categorias","Guia de programação","Pronto"};
static const char *alphabet="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/?&=%._-+@!#$,;~()[]{}* '";

static void erase(void *p,size_t n){volatile unsigned char *s=p;while(n--)*s++=0;}
static void filename(char *out,size_t n,const char *what){snprintf(out,n,"guiav5-%s-p%d.json",what,perfis_ativo());}
static void save_rules(void);
static void clear_catalog(void){
  worker_cancel=1;catalog_generation++;vod_begin_pending=0;
  /* Detached worker retains staging until ready; UI never waits for transport. */
  for(int k=0;k<2;k++){free(vod_done[k]);vod_done[k]=NULL;}
  free(inventory);free(series_catalog);inventory=series_catalog=NULL;count=total=series_count=0;source_loaded=categories_missing=vod_categories_pending=0;vod_lazy=vod_failed=vod_cache_checked=vod_snapshot_served=0;vod_cache_key[0]=0;memset(vod_done_count,0,sizeof vod_done_count);vod_selected_slot=-1;vod_revision++;vod_free(&vod_data);free(vod_order);free(vod_layout);vod_order=NULL;vod_layout=NULL;vod_size=vod_rows=0;}
static void gs_reset(void);
static void input_fechar(void);
static void context(void){
  int p=perfis_ativo();const char *owner=sessao_usuario();if(!owner)owner="";
  if(profile==p&&!strcmp(account,owner))return;
  input_fechar();
  sources_cancel();sources_edit[0]=0;
  gs_reset();catalog_group[0]=0;
  if(atomic_load(&busy))worker_cancel=1;
  if(screen[0]){if(!strcmp(screen,"edremoto-tv"))edremoto_encerrar();celular_fechar();}phone_stage=0;screen[0]=0;
  gv_numero[0]=0;gv_numero_desde=0;gd_doca_opcoes_ret_ativo=0;
  gv_ok_pressionado=gv_ok_solta_consumir=0;gv_consumir_keyup=0;
  memset(&gd_ilha_est,0,sizeof gd_ilha_est);gd_folha_troca_reset();
  profile=p;snprintf(account,sizeof account,"%s",owner);
  worker_cancel=1;clear_catalog();erase(&draft,sizeof draft);erase(&lease,sizeof lease);committed=0;catalog_fetch_pending=0;
  memset(&rules,0,sizeof rules);rules.hide_adult=1;rules.max_age=18;group_count=0;
  char file[64];filename(file,sizeof file,"rules");char *b=dados_ler(file);
  if(b){js_texto(b,NULL,"group",rules.blocked_group,sizeof rules.blocked_group);js_texto(b,NULL,"channel",rules.blocked_channel,sizeof rules.blocked_channel);
    const char *r=js_array(b,NULL,"groups");while(r&&rules.group_count<G5_RULES_MAX){js_cadeia(r,rules.blocked_groups[rules.group_count++],64);r=js_prox(js_fim(r));}
    r=js_array(b,NULL,"channels");while(r&&rules.channel_count<G5_RULES_MAX){js_cadeia(r,rules.blocked_channels[rules.channel_count++],80);r=js_prox(js_fim(r));}
    rules.hide_adult=js_num(b,NULL,"adult",1)!=0;rules.max_age=js_int(b,NULL,"age",18);
    rules.ask_unrated=js_num(b,NULL,"unrated",0)!=0;rules.hide_locked=js_num(b,NULL,"hide",0)!=0;rules.kids=js_num(b,NULL,"kids",0)!=0;free(b);}
  filename(file,sizeof file,"source");b=dados_ler(file);
  if(b){committed=1;js_texto_linhas(b,NULL,"file",draft.file,sizeof draft.file);js_texto(b,NULL,"playlist",draft.playlist,sizeof draft.playlist);js_texto(b,NULL,"xmltv",draft.xmltv,sizeof draft.xmltv);
    js_texto(b,NULL,"name",draft.name,sizeof draft.name);
    draft.type=js_num(b,NULL,"type",0);draft.live=js_num(b,NULL,"live",1);draft.movies=js_num(b,NULL,"movies",1);draft.series=js_num(b,NULL,"series",1);draft.epg=js_num(b,NULL,"epg",1);free(b);}
  if(perfil_infantil_ativo()){rules.kids=rules.hide_adult=rules.hide_locked=rules.ask_unrated=1;rules.max_age=10;}
  mv_count=0;playing=0;dirty=1;episodes_mode=0;
  if(!atomic_load(&busy))use_saved=xtream_configurado();
  if(committed&&draft.type!=0)catalog_fetch_pending=1;
}
static int adult_group_dobrado(const char *group){
  char n[128];busca_normalizar(group,n,sizeof n);
  return strstr(n,"adult")||strstr(n,"xxx")||strstr(n,"18+")||strstr(n,"porn");
}
/* O bloqueio de adultos vem ligado, e a lista confere nome e grupo de cada canal. Em
 * ASCII a normalizacao so troca a caixa: procura direto, com o mesmo corte em 127
 * letras. Qualquer outro caractere volta para a normalizacao inteira. */
static int adult_group(const char *group){
  static const struct{const char *t;int n;} alvo[]={{"adult",5},{"xxx",3},{"18+",3},{"porn",4}};
  if(!group)return 0;
  for(int i=0;group[i];i++){
    unsigned char c=(unsigned char)group[i];
    if(c>=0x80)return adult_group_dobrado(group);
    int a=(c|32)=='a'?0:(c|32)=='x'?1:c=='1'?2:(c|32)=='p'?3:-1;
    if(a<0||i+alvo[a].n>127)continue;
    int k=1;while(k<alvo[a].n){unsigned char d=(unsigned char)group[i+k];if(d>='A'&&d<='Z')d|=32;if(d!=(unsigned char)alvo[a].t[k])break;k++;}
    if(k==alvo[a].n)return 1;
  }
  return 0;
}
static int restricted(const G5Item *it){
  if(rules.kids&&it->kind==G5_LIVE){char n[128];busca_normalizar(it->group,n,sizeof n);if(!strstr(n,"infantil")&&!strstr(n,"kids")&&!strstr(n,"family")&&!strstr(n,"familia"))return 1;}
  return g5_restricted(&rules,&lease,it,profile,time(NULL));
}
static int group_allowed(const char *group){
  static int ult;int u=ult;   /* a lista vem agrupada: o grupo costuma ser o do canal anterior */
  if(u<group_count&&!strcmp(groups[u],group))return group_on[u];
  for(int i=0;i<group_count;i++)if(!strcmp(groups[i],group)){ult=i;return group_on[i];}
  return 1;
}
static const char *group_label(const char *g){return (!g||!g[0]||!strcmp(g,"Uncategorized"))?i18n("Outros"):g;}
static void build_groups(void){
  group_count=0;
  for(int i=0;i<count;i++){
    if(adult_group(inventory[i].group))inventory[i].adult=1;
    if(!inventory[i].group[0])snprintf(inventory[i].group,sizeof inventory[i].group,"%s","Uncategorized");
    int g;for(g=0;g<group_count;g++)if(!strcmp(groups[g],inventory[i].group))break;
    if(g==group_count&&g<G5_GROUPS){snprintf(groups[g],sizeof groups[g],"%s",inventory[i].group);group_on[g]=!inventory[i].adult;group_totals[g]=0;group_count++;}
    if(g<G5_GROUPS)group_totals[g]++;
  }
  if(committed){char file[64];filename(file,sizeof file,"source");char *b=dados_ler(file);
    if(b){const char *p=js_array(b,NULL,"groups");while(p){const char *e=js_fim(p);if(!e)break;char name[64]="";js_texto(p,e,"name",name,sizeof name);
      for(int i=0;i<group_count;i++)if(!strcmp(groups[i],name))group_on[i]=js_num(p,e,"on",0)!=0;p=js_prox(e);}free(b);}
  }
}
typedef struct {G5Playlist parser;CatsnapStream snapshot;int snapshot_ok;} PlaylistTransfer;
static int feed(const void *bytes,size_t n,void *user){
  PlaylistTransfer *t=user;
  if(t->snapshot_ok)t->snapshot_ok=catsnap_stream_write(&t->snapshot,bytes,n);
  return g5_playlist_feed(&t->parser,bytes,n);
}
static int cancelled(void *unused){(void)unused;return worker_cancel;}
static int load_playlist(G5Item *out,int cap){
  G5Playlist parser;g5_playlist_init(&parser,out,cap);
  if(work_draft.type==2){
    if(!g5_playlist_feed(&parser,work_draft.file,strlen(work_draft.file)))return -1;
    int n=g5_playlist_finish(&parser);staging_total=parser.total;return n;
  }
  if(!g5_http_url(work_draft.playlist))return -1;
  char identity[2500],key[65],file[160];
  snprintf(identity,sizeof identity,"%d\n%s\n%s",worker_profile,worker_account,work_draft.playlist);
  admin_sha256_hex((const unsigned char*)identity,strlen(identity),key);erase(identity,sizeof identity);
  snprintf(file,sizeof file,"guiav5-playlist-%s.txt",key);
  int fresh=0;char *body=catsnap_read(file,vod_work_stamp,&fresh);
  if(body&&fresh){
    int ok=g5_playlist_feed(&parser,body,strlen(body));free(body);
    int n=ok?g5_playlist_finish(&parser):-1;staging_total=parser.total;
    if(n>=0)return n;
    g5_playlist_init(&parser,out,cap);
  }else free(body);
  PlaylistTransfer transfer={0};g5_playlist_init(&transfer.parser,out,cap);
  transfer.snapshot_ok=catsnap_stream_begin(&transfer.snapshot,file,vod_work_stamp);
  RedePedido req={.url=work_draft.playlist,.prazo_ms=30000,.max_bytes=16*1024*1024,.seguir=1,.mesmo_host=1,
    .receber_corpo=feed,.corpo_usuario=&transfer,.parar=cancelled};
  RedeResposta res={0};int ok=rede_pedir(&req,&res)==REDE_OK&&res.status>=200&&res.status<300;
  rede_resposta_limpar(&res);staging_total=transfer.parser.total;
  int n=ok?g5_playlist_finish(&transfer.parser):-1;
  catsnap_stream_finish(&transfer.snapshot,n>=0&&!worker_cancel&&transfer.snapshot_ok);
  return n;
}
static void *load(void *unused){
  (void)unused;rede_parar_quando(cancelled,NULL);
  worker_ok=worker_categories_missing=0;staging_count=staging_total=0;
  if(operation!=6&&operation!=7&&operation!=8)vod_free(&vod_pending);
  if(operation==6||operation==7||operation==8){vod_load_worker();}
  else if(operation==3){pin_result=perfis_verificar_pin(worker_profile,pin_value);erase(pin_value,sizeof pin_value);worker_ok=pin_result==1;}
  else if(operation==1){
    if(work_draft.type==0){int status=0;char *b=xtream_consultar(work_draft.server,work_draft.user,work_draft.password,"",15,&status);
      memset(&tested,0,sizeof tested);worker_ok=b&&status>=200&&status<300&&xtream_conta_parse(b,&tested)&&tested.auth==1&&xtream_conta_aviso(&tested,time(NULL))!=XA_EXPIRADA&&xtream_conta_aviso(&tested,time(NULL))!=XA_DESATIVADA;
      if(b){erase(b,strlen(b));free(b);}}
    else{staging=calloc(G5_CAP,sizeof *staging);if(staging){staging_count=load_playlist(staging,G5_CAP);worker_ok=staging_count>=0;}}
  }else{
    staging=calloc(G5_CAP,sizeof *staging);
    if(staging){
      if(work_draft.type!=0){staging_count=load_playlist(staging,G5_CAP);worker_ok=staging_count>=0;}
      else{
        int kinds[3]={G5_MOVIE,G5_SERIES,G5_LIVE};worker_ok=1;
        for(int k=0;k<3&&!worker_cancel;k++){
          if((k==0&&!work_draft.movies)||(k==1&&!work_draft.series)||(k==2&&!work_draft.live))continue;
          int status=0,n=0,t=0;char *b=xtream_consultar(work_draft.server,work_draft.user,work_draft.password,action[0]?action:k==0?"get_vod_streams":k==1?"get_series":"get_live_streams",30,&status);
          if(b&&status>=200&&status<300){if(operation==4){
              int ns=g5_parse_seasons(b,worker_seasons,V21_TEMPORADAS),tem=0;worker_nseasons=ns>0?ns:0;
              for(int s=0;s<worker_nseasons;s++)tem|=worker_seasons[s]==worker_season;
              if(worker_nseasons&&!tem)worker_season=worker_seasons[0];   /* the asked season does not exist */
              n=g5_parse_episodes(b,worker_season,staging,G5_CAP);t=n;}
            else n=g5_parse_xtream(b,kinds[k],staging+staging_count,G5_CAP/3,&t);}else n=-1;
          if(operation==2&&k<2&&n>=0){vod_pending.json[k]=b;b=NULL;}
          free(b);if(n<0){worker_ok=0;break;}
          int category_status=0;char *categories=operation==4?NULL:xtream_consultar(work_draft.server,work_draft.user,work_draft.password,k==0?"get_vod_categories":k==1?"get_series_categories":"get_live_categories",15,&category_status);
          const char *root=categories?categories+strspn(categories," \t\r\n"):NULL;
          const char *end=root?js_fim(root):NULL;
          int categories_ok=category_status==200&&root&&*root=='['&&end&&end[-1]==']';
          if(operation!=4&&!categories_ok){
            worker_categories_missing=1;
            for(int i=staging_count;i<staging_count+n;i++)snprintf(staging[i].group,sizeof staging[i].group,"Uncategorized");
          }
          const char *cat=categories_ok?js_raiz_array(categories):NULL;
          while(cat){const char *end=js_fim(cat);if(!end)break;char id[64]="",name[64]="";js_texto(cat,end,"category_id",id,sizeof id);js_texto(cat,end,"category_name",name,sizeof name);
            if(name[0])for(int i=staging_count;i<staging_count+n;i++)if(!strcmp(staging[i].group,id)){snprintf(staging[i].group,sizeof staging[i].group,"%s",name);if(adult_group(name))staging[i].adult=1;}cat=js_prox(end);
          }
          if(operation==2&&k<2){vod_pending.categories[k]=categories;categories=NULL;}
          free(categories);
          staging_count+=n;staging_total+=t;
          if(work_phone){char st[160];int l=0,m=0,s=0;for(int i=0;i<staging_count;i++){if(staging[i].kind==G5_LIVE)l++;else if(staging[i].kind==G5_MOVIE)m++;else if(staging[i].kind==G5_SERIES)s++;}
            atomic_store(&phone_counts[G5_LIVE],l);atomic_store(&phone_counts[G5_MOVIE],m);atomic_store(&phone_counts[G5_SERIES],s);atomic_fetch_add(&phone_parts,1);
            snprintf(st,sizeof st,"{\"s\":\"fetch\",\"live\":%d,\"movies\":%d,\"series\":%d}",l,m,s);celular_status(st);}
          if(action[0]||staging_count>=G5_CAP)break;
        }
      }
    }
  }
  if(work_phone&&operation==2&&work_draft.type!=0&&worker_ok){
    int sizes[3]={0};for(int i=0;i<staging_count;i++)if(staging[i].kind<=G5_SERIES)sizes[staging[i].kind]++;
    for(int i=0;i<3;i++)atomic_store(&phone_counts[i],sizes[i]);atomic_store(&phone_parts,1);
  }
  rede_parar_quando(NULL,NULL);
  atomic_store_explicit(&ready,1,memory_order_release);return NULL;
}
static void *load_metadata(void *unused){
  (void)unused;int status=0;
  char *body=xtream_consultar_metadata(metadata.server,metadata.user,metadata.password,metadata.action,15,&status);
  erase(metadata.password,sizeof metadata.password);
  memset(&vod_info_pending,0,sizeof vod_info_pending);metadata.ok=body&&status==200;
  if(metadata.ok){const char *end=body+strlen(body);while(end>body&&isspace((unsigned char)end[-1]))end--;g5_parse_xtream_item(body,end,G5_MOVIE,&vod_info_pending);}free(body);
  atomic_store_explicit(&metadata.ready,1,memory_order_release);return NULL;
}
static int start(int op){
  if(op==5){
    if(atomic_load(&metadata.busy)||atomic_load(&busy)||!ltv_fonte_ligada("xt"))return 0;
    snprintf(metadata.server,sizeof metadata.server,"%s",draft.server);
    snprintf(metadata.user,sizeof metadata.user,"%s",draft.user);
    snprintf(metadata.password,sizeof metadata.password,"%s",draft.password);
    if(use_saved)xtream_dados_copiar(metadata.server,sizeof metadata.server,metadata.user,sizeof metadata.user,metadata.password,sizeof metadata.password);
    snprintf(metadata.action,sizeof metadata.action,"%s",action);
    snprintf(metadata.account,sizeof metadata.account,"%s",account);
    metadata.profile=profile;metadata.ref=vod_info_request;metadata.revision=vod_info_revision;
    atomic_store(&metadata.busy,1);
    if(pthread_create(&metadata.thread,NULL,load_metadata,NULL)){atomic_store(&metadata.busy,0);erase(metadata.password,sizeof metadata.password);return 0;}
    pthread_detach(metadata.thread);
    return 1;
  }
  if(atomic_load(&busy)||(!ltv_fonte_ligada(draft.type?"g5m3u":"xt")&&op!=3))return 0;
  work_draft=draft;work_phone=phone_stage==1||phone_stage==4;
  vod_work_stamp=catsnap_refresh_stamp(profile);
  if(op==2){vod_refresh_revision=guia_catalog_refresh_revision();vod_refresh_stamp=vod_work_stamp;}
  if(use_saved&&work_draft.type==0)xtream_dados_copiar(work_draft.server,sizeof work_draft.server,work_draft.user,sizeof work_draft.user,work_draft.password,sizeof work_draft.password);
  if(op==6||op==7||op==8){
    vod_work_stamp=vod_refresh_stamp;
    vod_free(&vod_pending);
    snprintf(vod_work_key,sizeof vod_work_key,"%s",vod_cache_key);
    for(int k=0;k<2;k++){
      vod_pending.json[k]=vod_data.json[k]?strdup(vod_data.json[k]):NULL;
      vod_pending.categories[k]=vod_data.categories[k]?strdup(vod_data.categories[k]):NULL;
      if((vod_data.json[k]&&!vod_pending.json[k])||(vod_data.categories[k]&&!vod_pending.categories[k])){vod_free(&vod_pending);vod_failed=1;return 0;}
    }
  }
  worker_generation=catalog_generation;
  if(op==4){worker_season=selected_season;worker_nseasons=0;v21_serie_pedido=v21_serie_ger;}
  operation=op;worker_profile=profile;snprintf(worker_account,sizeof worker_account,"%s",account);worker_cancel=0;
  atomic_store(&ready,0);atomic_store(&busy,1);
  if(pthread_create(&worker,NULL,load,NULL)){atomic_store(&busy,0);snprintf(message,sizeof message,"%s",i18n("Não foi possível conectar"));return 0;}
  pthread_detach(worker);
  return 1;
}
static void load_saved_credentials(void){
  if(draft.type==0)xtream_dados_copiar(draft.server,sizeof draft.server,draft.user,sizeof draft.user,draft.password,sizeof draft.password);
}
static void want_pin(int settings);
static int fn_pagina(void);
static void fe_limpar(void);   /* o que se digitou nos dados de uma fonte */
static int modal_tela(const char *s);
static int sem_foco;      /* page under a modal or a closing modal: no focus, no D-pad */
static int gv_zone;       /* guide focus zone (defined with the guide below) */
static int gv_is(const char *s);
/* One Back history for every v5 page and modal outside the guide: each open
 * remembers the screen under it and its focus; going to a screen already in
 * the history returns there instead of stacking it again. A modal closed
 * forward leaves no level behind. */
typedef struct{char nome[48];int foco;}PgNivel;
static PgNivel pg_pilha[16];static int pg_n;
static int pg_nivel(const char *s){return s[0]&&!gv_is(s);}
/* multiview-2/3/4 are one page: the layout is state, not a level */
static int pg_igual(const char *a,const char *b){
  return !strcmp(a,b)||(!strncmp(a,"multiview-",10)&&!strncmp(b,"multiview-",10)&&!modal_tela(a)&&!modal_tela(b));
}
static void v21_serie_entrar(const char *de);
static void v21_serie_sair(const char *para);
static void v21_filme_trocou(const char *de,const char *para);
static void v21_cw_serie_tocar(void);
static int v21_vm7_par(const char *de,const char *para);
static int v21_serie_tecla(SDL_Keycode k);
static int v21_serie_voltar_meio(void);
static int v21_vm7_segura_input(void);
static int v21_e_catalogo(const char *s);
/* Os episodios da pagina de serie moram no lugar do catalogo: sair dela
 * (capsula, lateral ou aba) devolve o catalogo antes de trocar de tela. */
static void v21_restaurar_catalogo(void){
  if(episodes_mode&&series_catalog){free(inventory);inventory=series_catalog;series_catalog=NULL;count=series_count;selected=parent_series;}
  episodes_mode=0;
}
static int en_digitando(void);
static void en_entrar(void);
static void go(const char *name){
  input_fechar();
  if(!strcmp(screen,"edremoto-tv")&&strcmp(name,"edremoto-tv")){
    edremoto_encerrar();
    celular_fechar();
  }
  /* Leaving the series page: the answer still on the way is stale, and the
   * catalog comes back from under the episode list. */
  if(strcmp(screen,"vod-serie-temporadas")&&!strcmp(name,"vod-serie-temporadas"))v21_serie_entrar(screen);
  if(!strcmp(screen,"vod-serie-temporadas")&&strcmp(name,"vod-serie-temporadas")){
    v21_serie_sair(name);v21_serie_ger++;v21_serie_estado=0;
    v21_restaurar_catalogo();
  }
  v21_filme_trocou(screen,name);
  if(sources_adding&&strncmp(name,"setup-",6)&&strncmp(name,"parental-",9))sources_cancel();
  if(!strcmp(screen,"fontes-editar")&&strcmp(name,"fontes-editar"))fe_limpar();
  int volta=0,vfoco=0;
  if(!pg_nivel(screen)||!pg_nivel(name))pg_n=0;
  else if(!pg_igual(screen,name)){
    int fecha=modal_tela(screen)&&!modal_tela(name);
    if(fecha)while(pg_n&&modal_tela(pg_pilha[pg_n-1].nome))pg_n--;
    int i=pg_n;while(i>0&&!pg_igual(pg_pilha[i-1].nome,name))i--;
    if(i){pg_n=i-1;volta=1;vfoco=pg_pilha[pg_n].foco;}
    else if(!fecha&&pg_n<16){snprintf(pg_pilha[pg_n].nome,sizeof pg_pilha[0].nome,"%s",screen);pg_pilha[pg_n++].foco=focus;}
  }
  int fechou_modal=modal_tela(screen)&&!modal_tela(name);
  if(strcmp(screen,"parental-pin")&&!strcmp(name,"parental-pin")){
    gv_side_open=0;
    gd_ilha_abrir(name);
  }else if(!strcmp(screen,"parental-pin")&&strcmp(name,"parental-pin")){
    f05_ilha_iniciar_fechar(&gd_ilha_est,gv_reduzir_movimento());
    gd_ilha_sync_est();
  }
  if(fechou_modal)num_focus=0;
  /* O campo das teclas ao lado era da outra fonte: a senha do Xtream recebia a URL. */
  if(!strcmp(name,"setup-credenciais"))credential_field=credential_caixa=0;
  snprintf(screen,sizeof screen,"%s",name);focus=volta?vfoco:!strcmp(name,"multiview-escolher")?899:!strcmp(name,"multiview-limite")?810:modal_tela(name)?-1:!strncmp(name,"vod-",4)&&strcmp(name,"vod-titulo")&&strcmp(name,"vod-serie-temporadas")?VOD_ITEM:!strcmp(name,"vod-serie-temporadas")?V21_ID_TEMPORADA:0;nav=-1;message[0]=0;
  if(!volta&&en_digitando())en_entrar();
  if(!volta&&fn_pagina()==1){GuiaFonteSaude f;if(guia_fonte_saude(0,&f)){sources_offset=0;focus=100;}}
}
static void gv_voltar(void);
static void pg_voltar(void){if(pg_n)go(pg_pilha[pg_n-1].nome);else gv_voltar();}
/* Remote Back and every on-screen Back button: one level up, focus on the
 * opener; without history, the page's fixed parent. */
static void pg_tras(void){
  if(pg_n&&pg_nivel(screen))pg_voltar();
  else if(!strcmp(screen,"multiview-fonte"))go("multiview-slot");
  else if(!strncmp(screen,"multiview-",10)&&modal_tela(screen))go(mode==4?"multiview-4":mode==3?"multiview-3":"multiview-2");
  else if(!strcmp(screen,"parental-desbloqueio")||!strcmp(screen,"parental-lista"))go("parental-ajustes");
  /* O Guia sem canais ja e a escolha do tipo (G-09): sem historico, volta a ele. */
  else if(layout_tv_ativo()&&!gv_total_n&&(!strcmp(screen,"setup-credenciais")||!strcmp(screen,"setup-celular-tv")||!strcmp(screen,"setup-arquivo")))gv_voltar();
  else if(fn_pagina()>1)go("fontes-gerenciar");
  else if(!strncmp(screen,"setup-",6)&&strcmp(screen,"setup-tipo"))go("setup-tipo");
  else gv_voltar();
}
/* The guide page under every v5 screen: leaving a sub-screen returns there
 * instead of exposing the legacy guide drawn when screen[] is empty. */
static char gv_pagina[48]="grade";
static int gv_pag_fantasma(const char *s);static void g5_sai_guia(void);static void mv_fantasma(void);
static char gv_pag_ult[48];   /* pagina do ultimo desenho; vazia = Guia recem-aberto */
static void gv_tecla_solta(SDL_Keycode k);
static int gv_is(const char *s);
static int gv_overlay_nome(const char *s);
static void gv_abrir(const char *name);
static void gv_go(const char *name);
static void gv_busca_abrir(void);
static void gv_filtrar(const char *grupo,const char *pagina);
static void gv_assistir(const char *id);
static void gv_deixa(void);
static void gv_vizinhos_limpar(void);
static char gv_saida[48];   /* guide screen left for a v5 page; Back returns to it */
/* Returns 1 when a mixed-source item was appended, so the caller can reconcile
 * the published index with the new inventory without refetching the catalog. */
static int merge_mixed_vod(void){
  G5Item item;if(!guia_vod_item(0,&item))return 0;
  if(!inventory)inventory=calloc(G5_CAP,sizeof *inventory);
  int added=0;
  for(int i=0;inventory&&count<G5_CAP&&guia_vod_item(i,&item);i++){
    if(!ltv_fonte_ligada(item.source))continue;
    int exists=0;for(int j=0;j<count;j++)if(!strcmp(inventory[j].source,item.source)&&!strcmp(inventory[j].id,item.id))exists=1;
    if(!exists){inventory[count++]=item;total++;added=1;}
  }
  build_groups();
  return added;
}
void g5ui_open(const char *name){context();
  /* Perfil Kids: o VOD abre na Biblioteca Kids (V-21, VM15). */
  if(!strcmp(name,"vod-filmes")&&rules.kids)name="vod-kids";
  if(gv_is(screen)&&!gv_is(name))gv_deixa();go(name);
  if(!strcmp(name,"busca")){go(gv_pagina);gv_busca_abrir();return;}
  if(gv_is(name))gv_abrir(name);
  else{gv_side_open=0;vod_sidebar=0;}
  if(!strncmp(name,"setup-",6)&&strcmp(name,"setup-tipo")&&use_saved)load_saved_credentials();
  if(!strcmp(name,"parental-ajustes")){want_pin(1);return;}
  if(!strncmp(name,"multiview-",10)&&!modal_tela(name)){
    /* Fresh entry (not a layout switch, that is go()): one slot preloaded
     * with the channel on the air (the guide preview) or, failing that, the
     * first allowed channel. Never reopens a stream already playing — the
     * app-side request is id-guarded. */
    if(!mv_aberto){
      if(mv_aberto==0&&player_mini_no_guia_ativo())video_pausar(0);
      mv_main=0;mv_count=0;memset(mv_items,0,sizeof mv_items);memset(mv_fonte,0,sizeof mv_fonte);
      memset(&mvctl,0,sizeof mvctl);memset(mv_disp,0,sizeof mv_disp);memset(mv_extra_on,0,sizeof mv_extra_on);
      memset(mv_born,0,sizeof mv_born);mv_main_req=0;for(int i=0;i<4;i++)mv_ok[i]=0;
      video_mv_parar_todos();
      const char *noAr=player_id_canal();
      int picked=-1;
      for(int pass=0;pass<2&&picked<0;pass++)
        for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
          const char *id,*title,*logo,*group,*base;
          if(!guia_canal_campos(i,&id,&title,&logo,&group,&base))continue;
          if(!g5ui_channel_allowed(id,title,group,base))continue;
          if(!pass&&(!noAr[0]||strcmp(id,noAr)))continue;   /* pass 0: the channel on the air */
          picked=i;break;
        }
      if(picked>=0){
        const char *id,*title,*logo,*group,*base;
        guia_canal_campos(picked,&id,&title,&logo,&group,&base);
        G5Item *it=&mv_items[0];memset(it,0,sizeof *it);it->kind=G5_LIVE;it->age=-1;
        snprintf(it->id,sizeof it->id,"%s",id);snprintf(it->name,sizeof it->name,"%s",title);snprintf(it->poster,sizeof it->poster,"%s",logo);snprintf(it->group,sizeof it->group,"%s",group);snprintf(it->source,sizeof it->source,"%s",base);
        const char *k=guia_canal_fonte(picked);snprintf(mv_fonte[0],sizeof mv_fonte[0],"%s",k?k:"");
        mv_count=1;   /* sem nascer: ja entra com a pagina */
      }
    }
    mode=!strcmp(name,"multiview-4")?4:!strcmp(name,"multiview-3")?3:2;
  }
  if(!strcmp(name,"multiview-escolher")){query[0]=0;mv_picker_build();}
  if(!strncmp(name,"setup-",6)&&!draft.live&&!draft.movies&&!draft.series){draft.live=draft.movies=draft.series=draft.epg=1;}
  if((!strcmp(name,"setup-credenciais")||!strcmp(name,"fontes-gerenciar"))&&use_saved)load_saved_credentials();
  if(!strcmp(name,"fontes-gerenciar")){sources_key[0]=0;sources_remove=-1;if(!committed)draft.epg=draft.live=draft.movies=draft.series=1;}
  if(!strncmp(name,"vod-",4)&&!episodes_mode&&!atomic_load(&busy)&&merge_mixed_vod())vod_reindex();
  if(!strncmp(name,"vod-",4)&&draft.type==0&&xtream_configurado()&&!phone_stage){vod_begin();return;}
  if(!strncmp(name,"vod-",4)&&(!source_loaded||categories_missing)&&!atomic_load(&busy)){
    if(draft.type==0 && xtream_configurado()){
      use_saved=1;action[0]=0;if(!committed)draft.movies=draft.series=1;start(2);
    }else if(draft.playlist[0]){action[0]=0;start(2);}
  }
}
void g5ui_remove_source(void){
  char file[64];filename(file,sizeof file,"source");dados_apagar(file);clear_catalog();erase(&draft,sizeof draft);committed=0;catalog_fetch_pending=0;
}
static unsigned gv_edremoto_reset_seq;
static int dvr_play_pending;   /* 1 = gravacao desta TV, 2 = do arquivo do canal */
static time_t dvr_play_ini,dvr_play_fim;static char dvr_play_cabs[900];
static char dvr_play_id[96], dvr_play_title[160], dvr_play_path[512];
void g5ui_forget(void){
  g5ui_close();dvr_play_pending=0;clear_catalog();erase(&lease,sizeof lease);erase(&draft,sizeof draft);committed=0;
  for(int p=1;p<=32;p++){char file[80];const char *parts[]={"source","rules"};for(int k=0;k<2;k++){snprintf(file,sizeof file,"guiav5-%s-p%d.json",parts[k],p);dados_apagar(file);}}
  profile=-1;
}
static void g5p_tab_soltar(void);
void g5ui_close(void){
  gv_vizinhos_limpar();
  input_fechar();g5p_tab_soltar();fe_limpar();
  if(mv_aberto){
    video_mv_parar_todos();memset(&mvctl,0,sizeof mvctl);memset(mv_extra_on,0,sizeof mv_extra_on);
    mv_main_req=0;mv_aberto=0;for(int i=0;i<4;i++){mv_ok[i]=0;mv_born[i]=0;}
  }
  if(!strcmp(screen,"edremoto-tv"))edremoto_encerrar();
  gv_numero[0]=0;gv_numero_desde=0;gv_ok_pressionado=gv_ok_solta_consumir=0;gv_consumir_keyup=0;
  memset(&gd_ilha_est,0,sizeof gd_ilha_est);gd_folha_troca_reset();
  sources_cancel();gs_reset();celular_fechar();phone_stage=0;screen[0]=0;worker_cancel=1;erase(draft.password,sizeof draft.password);nav=-1;
}
int g5ui_active(void){return screen[0]!=0;}
static void persist(void){
  extern void g5ui_save_source(const char *,const char *,int,int,int,int,int);
  g5ui_save_source(draft.playlist,draft.xmltv,draft.type,draft.live,draft.movies,draft.series,draft.epg);
  if(save_failed)return;
  if(draft.type==0){xtream_definir_servidor(draft.server);xtream_definir_usuario(draft.user);if(draft.password[0])xtream_definir_senha(draft.password);}
  if(sources_adding){free(sources_saved_inventory);sources_saved_inventory=NULL;sources_adding=0;erase(&sources_saved_draft,sizeof sources_saved_draft);}
  erase(draft.password,sizeof draft.password);use_saved=1;dirty=1;committed=1;
}
#include "jsw.h"
#include "paginajs.h"
static void save_rules(void){
  perfil_infantil_definir(profile,rules.kids);
  char file[64];Jsw w;jsw_iniciar(&w);jsw_obj_ini(&w);
  jsw_ci(&w,"adult",rules.hide_adult);jsw_ci(&w,"age",rules.max_age);jsw_ci(&w,"unrated",rules.ask_unrated);jsw_ci(&w,"hide",rules.hide_locked);jsw_ci(&w,"kids",rules.kids);
  jsw_cs(&w,"group",rules.blocked_group);jsw_cs(&w,"channel",rules.blocked_channel);
  jsw_chave(&w,"groups");jsw_arr_ini(&w);for(int i=0;i<rules.group_count;i++)jsw_str(&w,rules.blocked_groups[i]);jsw_arr_fim(&w);
  jsw_chave(&w,"channels");jsw_arr_ini(&w);for(int i=0;i<rules.channel_count;i++)jsw_str(&w,rules.blocked_channels[i]);jsw_arr_fim(&w);jsw_obj_fim(&w);
  filename(file,sizeof file,"rules");if(jsw_texto_final(&w))dados_gravar(file,jsw_texto_final(&w));jsw_livre(&w);dirty=1;
}
void g5ui_save_source(const char *playlist,const char *xml,int type,int live,int movies,int series,int epg){
  char file[64];Jsw w;jsw_iniciar(&w);jsw_obj_ini(&w);
  jsw_cs(&w,"playlist",playlist);jsw_cs(&w,"xmltv",xml);jsw_cs(&w,"file",draft.file);jsw_cs(&w,"name",draft.name);
  jsw_chave(&w,"type");jsw_int(&w,type);jsw_chave(&w,"live");jsw_int(&w,live);jsw_chave(&w,"movies");jsw_int(&w,movies);jsw_chave(&w,"series");jsw_int(&w,series);jsw_chave(&w,"epg");jsw_int(&w,epg);
  jsw_chave(&w,"groups");jsw_arr_ini(&w);for(int i=0;i<group_count;i++){jsw_obj_ini(&w);jsw_cs(&w,"name",groups[i]);jsw_ci(&w,"on",group_on[i]);jsw_obj_fim(&w);}jsw_arr_fim(&w);
  jsw_obj_fim(&w);filename(file,sizeof file,"source");save_failed=!jsw_texto_final(&w)||!dados_gravar(file,jsw_texto_final(&w));jsw_livre(&w);
}
/* input(): o teclado do app (teclado.h) por cima da pagina, em toda plataforma:
 * grade na TV, campo do sistema no celular, folha no desktop. Ele pertence a
 * tela que o abriu: sair dela fecha o teclado e descarta o que foi digitado. */
static char edit_tela[48];
static Uint32 edit_saida;   /* fechado com resultado: o cartao ainda apaga sobre a pagina */
static SDL_Keycode edit_tecla;   /* a tecla que o fechou; a repeticao dela morre aqui */
#define INPUT_SAIDA_MS 400
/* Quanto cabe onde o texto de cada campo e guardado. O teclado para ali, em vez
 * de aceitar mais e o fim sumir calado ao gravar. */
static int input_max(int field){
  size_t cabe=field==0?sizeof draft.server:field==1?sizeof draft.user:field==2?sizeof draft.password:
    field==3?sizeof draft.playlist:field==4?sizeof draft.xmltv:field==5?sizeof query:field==6?sizeof draft.name:
    field==7?sizeof pin_value:field==8?sizeof ((LtvPref *)0)->nome:
    field==11?sizeof ((LtvPref *)0)->nome:field>=12&&field<=14?1100:   /* os dados da fonte: guiav5_fontes.inc */
    field==9?sizeof ((EdremotoCanalEdicao *)0)->nome:field==10?sizeof ((EdremotoCanalEdicao *)0)->logo:TECLADO_LONGO+1;
  return cabe>TECLADO_LONGO?TECLADO_LONGO:(int)cabe-1;
}
static void input(int field,const char *title,const char *initial,int senha){
  edit=field;edit_saida=0;snprintf(edit_tela,sizeof edit_tela,"%s",screen);
  gv_ok_desde=0;gv_ok_longo=0;   /* o soltar deste OK vai para o teclado */
  teclado_contexto("Guia TV");teclado_abrir_com(title,"",input_max(field),alphabet,initial);
  /* Nome, busca, usuario e senha levam acento, e o endereco guardado (celular)
   * pode levar: sem isto o Concluir sem mexer em nada ja tirava letras. */
  teclado_aceitar_utf8(1);
  if(senha){teclado_tipo(TECLADO_TIPO_SENHA);teclado_mascarar(1);}
}
/* Teclas ao lado dos campos de "Dados do provedor": as mesmas 7 colunas, com o
 * que um endereco real leva. Servidor, URL, usuario e senha comecam em
 * minusculas e o nome da fonte em maiusculas; a seta troca, como no teclado. */
static const char cred_teclas[]="abcdefghijklmnopqrstuvwxyz1234567890.:/-@_?=&%~";
enum{CRED_CAIXA=sizeof cred_teclas-1,CRED_APAGA,CRED_TECLAS};
static int cred_maiuscula(void){return (credential_field==6)!=credential_caixa;}
static char cred_tecla(int i){
  char c=cred_teclas[i];
  return cred_maiuscula()&&c>='a'&&c<='z'?(char)(c-32):c;
}
static void input_fechar(void){
  if(edit<0&&!edit_saida)return;
  if(edit>=0||!teclado_aberto())teclado_fechar_imediato();
  if(edit==8)sources_edit[0]=0;
  if(edit==9||edit==10)gv_ed_canal_id[0]=0;
  edit=-1;edit_saida=0;
}
static void input_passo(void){
  static Uint32 ultimo;Uint32 ms=SDL_GetTicks(),d=ms-ultimo;ultimo=ms;
  if(edit>=0&&strcmp(edit_tela,screen))input_fechar();
  if(edit<0&&!edit_saida)return;
  if(edit_saida&&(teclado_aberto()||ms-edit_saida>INPUT_SAIDA_MS)){
    if(!teclado_aberto())teclado_esquecer();
    edit_saida=0;return;
  }
  teclado_atualizar(d?fminf((float)d,50)/1000:1.0f/60,ms);
}
/* Phone setup: a short pairing SESSION (test -> choices -> done), same token,
 * Host/Origin and expiry as the single-use pairing. The page only builds JSON
 * form values and polls a credential-free status; the native worker validates
 * everything and talks to the provider. */
static void phone_status_counts(const char *state);
static void phone(void){
  phone_stage=0;message[0]=0;
  atomic_store(&phone_parts,0);for(int i=0;i<3;i++)atomic_store(&phone_counts[i],0);
  static char html[24000];
  snprintf(html,sizeof html,"<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>%s</title>"
    "<style>*{box-sizing:border-box}body{margin:0;background:#0d0d0d;color:#f3f2ef;font:16px system-ui}main{max-width:480px;margin:auto;padding:20px 22px 16px}h1{font-size:27px;line-height:1.1;margin:14px 0 8px}p{color:#b2b4b8;line-height:1.45;margin:0 0 14px;font-size:14px}[hidden]{display:none!important}"
    ".k{font-size:12px;letter-spacing:.12em;color:#b2b4b8}.rail{display:flex;gap:6px;margin:14px 0 4px}.rail i{flex:1;height:4px;border-radius:2px;background:#343941}.rail i.on{background:#bbcfc3}"
    ".row{display:flex;justify-content:space-between;align-items:center;margin:10px 0 6px}.chip{background:#24262c;border-radius:10px;padding:6px 12px;font-size:13px}"
    "label{display:block;font-size:13px;color:#c9cbce;margin-top:8px}input,select{font:inherit;border:1px solid #42464e;border-radius:14px;padding:11px 12px;background:#22252b;color:#f3f2ef;width:100%%;margin-top:4px}"
    "button{font:inherit;border:0;border-radius:32px;background:#e5e9e6;color:#15171b;font-weight:600;width:100%%;padding:15px;margin-top:16px;display:flex;justify-content:center;align-items:center}button.sec{background:#24262c;color:#f3f2ef}"
    ".note{display:flex;gap:10px;align-items:center;background:#1a1c21;border-radius:14px;padding:12px 14px;font-size:13px;color:#c9cbce;margin-top:14px}"
    ".ft{text-align:center;color:#8b8e94;font-size:12px;margin-top:14px}input[type=checkbox]{width:22px;height:22px;margin:0 12px 0 0;vertical-align:middle;accent-color:#e5e9e6}"
    "#s2 label.tipo{display:flex;justify-content:space-between;align-items:center;border-bottom:1px solid #26292f;padding:10px 0;font-size:16px;color:#f3f2ef}#s2 label.tipo span:last-child{color:#8b8e94;font-size:14px}"
    "#cats{background:#17191e;border-radius:16px;padding:6px 14px;margin-top:14px}#cats h2{font-size:16px;margin:8px 0 2px}#cats .sel{float:right;font-size:13px;color:#b2b4b8;margin-top:10px}"
    "#cats label{display:flex;justify-content:space-between;align-items:center;border-bottom:1px solid #26292f;padding:9px 0;font-size:15px}#cats label span:last-child{color:#8b8e94;font-size:13px}"
    ".okc{width:64px;height:64px;border-radius:50%%;background:#bbcfc3;color:#15171b;font-size:30px;display:flex;align-items:center;justify-content:center;margin:26px 0 6px}"
    ".resumo{background:#17191e;border-radius:16px;padding:6px 16px;margin-top:16px}.resumo div{display:flex;justify-content:space-between;border-bottom:1px solid #26292f;padding:12px 0;font-size:15px}.resumo div span:last-child{color:#8b8e94;font-size:13px}</style>"
    "<main><div class='row' style='margin-top:0'><div class=k>NUVIO LEGACY</div><div class=chip>%s</div></div><div class=rail><i class=on id=r1></i><i id=r2></i><i id=r3></i></div>"
    "<form method=post action='' id=f><section id=s1><h1>%s</h1><p>%s</p>"
    "<div class=row><select id=kind style='width:auto'><option value=0>Xtream Codes</option><option value=1>M3U URL</option></select><span class=chip>1 / 3</span></div>"
    "<label>%s<input id=name autocomplete=off maxlength=95 placeholder='%s'></label><div id=xtream><label>%s<input id=server type=url autocomplete=off placeholder='https://provider.example'></label><label>%s<input id=user autocomplete=off placeholder='%s'></label><label>%s<input id=password type=password autocomplete=off placeholder='%s'></label></div>"
    "<div id=m3u hidden><label>%s<input id=playlist type=url autocomplete=off></label><label>%s<input id=file type=file accept='.m3u,.m3u8,text/plain'></label></div>"
    "<div class=note><svg width='18' height='18' viewBox='0 0 24 24' fill='none' stroke='#b2b4b8' stroke-width='2'><rect x='3' y='11' width='18' height='11' rx='2'/><path d='M7 11V7a5 5 0 0 1 10 0v4'/></svg> %s</div><button type=button id=next><span>%s</span><svg width='20' height='20' viewBox='0 0 24 24' fill='none' stroke='#15171b' stroke-width='2.4' style='margin-left:8px'><path d='M9 18l6-6-6-6'/></svg></button><div class=ft>%s</div></section>"
    "<section id=s2 hidden><div class=row><span class=chip id=prov></span><span class=chip>2 / 3</span></div><h1>%s</h1><p id=sub2></p>"
    "<label class=tipo><span><input type=checkbox id=live checked>%s</span><span id=nlive></span></label>"
    "<label class=tipo><span><input type=checkbox id=movies checked>%s</span><span id=nmovies></span></label>"
    "<label class=tipo><span><input type=checkbox id=series checked>%s</span><span id=nseries></span></label>"
    "<label class=tipo><span><input type=checkbox id=epg checked>%s</span><span></span></label>"
    "<div id=cats hidden><span class=sel id=selall>%s</span><h2>%s</h2><div id=catlist></div></div>"
    "<p style='margin-top:12px'>%s</p><label id=lx hidden>%s<input id=xmltv type=url></label>"
    "<button type=button id=send>%s</button><button type=button class=sec id=back>%s</button></section>"
    "<section id=s3 hidden><div class=rail style='display:none'></div><div class=okc>&#10003;</div><h1>%s</h1><p>%s</p>"
    "<div class=resumo><div><span>%s</span><span id=rlive></span></div><div><span>%s</span><span id=rvod></span></div><div><span>%s</span><span>%s</span></div></div>"
    "<button type=button id=finish>%s</button><div class=ft>%s</div></section>"
    "<input type=hidden name=t id=t></form></main>"
    "<script>const $=id=>document.getElementById(id);let fileText='',last=null;"
    "const post=o=>fetch(location.pathname,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({t:JSON.stringify(o)})});"
    "const sleep=ms=>new Promise(r=>setTimeout(r,ms));"
    "async function poll(want){for(let n=0;n<300;n++){try{const r=await fetch(location.pathname+'/s',{signal:AbortSignal.timeout(5000)});if(!r.ok)break;const s=JSON.parse(await r.text());last=s;if(s.s==='err'){fail();return null;}if(s.s===want)return s;}catch(e){break;}await sleep(1000);}fail();return null;}"
    "function creds(step){return {step,name:$('name').value,type:Number($('kind').value),server:$('server').value,user:$('user').value,password:$('password').value,playlist:$('playlist').value,file:fileText};}"
    "function fail(){$('next').disabled=false;$('next').textContent='%s';}"
    "function step2(s){$('s1').hidden=true;$('s2').hidden=false;$('r1').className='on';$('r2').className='on';$('prov').textContent=$('name').value||($('kind').value==='0'?'Xtream Codes':'M3U');$('sub2').textContent='%s';"
    "$('nlive').textContent=s.live||0;$('nmovies').textContent=s.movies||0;$('nseries').textContent=s.series||0;"
    "$('catlist').replaceChildren();window._g=s.groups||[];$('cats').hidden=!window._g.length;window._g.forEach((g,i)=>{const l=document.createElement('label'),a=document.createElement('span'),b=document.createElement('span'),c=document.createElement('input');c.type='checkbox';c.className='cat';c.id='cat'+i;c.checked=g.on!==0;a.append(c,document.createTextNode(g.n));b.textContent=g.c;l.append(a,b);$('catlist').append(l);});}"
    "function step3(s){$('s2').hidden=true;$('s3').hidden=false;$('r3').className='on';$('rlive').textContent=(s.live||0)+' %s';$('rvod').textContent=((s.movies||0)+(s.series||0))+' %s';}"
    "$('file').onchange=async()=>{const f=$('file').files[0];if(f&&f.size<=3000)fileText=await f.text();else alert('%s');};"
    "$('kind').onchange=()=>{$('xtream').hidden=$('kind').value!=='0';$('m3u').hidden=$('kind').value==='0';};"
    "$('selall').onclick=()=>{document.querySelectorAll('.cat').forEach(c=>c.checked=true);};"
    "$('epg').onchange=()=>{$('lx').hidden=!$('epg').checked;};"
    "$('next').onclick=async()=>{if($('kind').value==='0'&&(!$('server').value||!$('user').value||!$('password').value)){$('server').focus();return;}if($('kind').value!=='0'&&!$('playlist').value&&!fileText){$('playlist').focus();return;}"
    "$('next').disabled=true;$('next').textContent='%s';try{const r=await post(creds(1));if(!r.ok)throw Error();const s=await poll('ok');if(s)step2(s);}catch(e){fail();}};"
    "$('back').onclick=()=>{$('s1').hidden=false;$('s2').hidden=true;$('next').disabled=false;};"
    "$('send').onclick=async()=>{let o={step:2,live:+$('live').checked,movies:+$('movies').checked,series:+$('series').checked,epg:+$('epg').checked,xmltv:$('xmltv').value};"
    "o.off=(window._g||[]).map((g,i)=>i).filter(i=>!$('cat'+i).checked);$('send').disabled=true;try{const r=await post(o);if(!r.ok)throw Error();const s=await poll('done');if(s)step3(s);else fail();}catch(e){fail();}$('send').disabled=false;};"
    "$('finish').onclick=async()=>{try{const r=await post({step:3});if(r.ok){$('finish').disabled=true;$('finish').textContent=$('s3 h1').textContent;}}catch(e){fail();}};$('f').onsubmit=()=>false;</script></html>",
    i18n("Guia TV"),i18n("Guia TV"),
    i18n("Sua fonte. Pronta para a sua TV."),i18n("Use os dados enviados pelo seu provedor."),
    i18n("Nome da fonte"),PAGINA_ATR(i18n("Ex.: IPTV da sala")),i18n("Servidor"),i18n("Usuário"),PAGINA_ATR(i18n("Usuário do provedor")),i18n("Senha"),PAGINA_ATR(i18n("Senha do provedor")),i18n("URL da lista M3U"),i18n("Arquivo"),
    i18n("Os dados ficam só na sua TV."),i18n("Testar conexão"),i18n("Conectado à TV"),
    i18n("Escolha o que importar"),i18n("Canais ao vivo"),i18n("Filmes"),i18n("Séries"),i18n("Guia de programação"),
    i18n("Selecionar tudo"),i18n("Categorias"),i18n("Conteúdo adulto oculto por padrão."),i18n("URL XMLTV"),i18n("Revisar e adicionar à TV"),i18n("Voltar"),
    i18n("Tudo certo. Olhe para a TV."),i18n("Suas escolhas já estão na tela grande."),i18n("Canais ao vivo"),i18n("Filmes e séries"),i18n("Conteúdo adulto"),i18n("Oculto"),
    i18n("Concluir"),i18n("Guia TV"),
    PAGINA_JS(i18n("Não foi possível conectar")),PAGINA_JS(i18n("Conectado. Escolha o conteúdo e os grupos antes de importar.")),
    PAGINA_JS(i18n("canais")),PAGINA_JS(i18n("títulos")),PAGINA_JS(i18n("Arquivo muito grande. Use uma URL.")),PAGINA_JS(i18n("Testando conexão…")));
  if(celular_abrir_sessao("Guia TV",html))go("setup-celular-tv");else snprintf(message,sizeof message,"%s",i18n("Não foi possível conectar"));
}
/* Short public session status for the phone page: state and counts only. */
static void phone_status_counts(const char *state){
  int nl=0,nm=0,ns=0;for(int i=0;i<count;i++){if(!group_allowed(inventory[i].group))continue;if(inventory[i].kind==G5_LIVE)nl++;else if(inventory[i].kind==G5_MOVIE)nm++;else if(inventory[i].kind==G5_SERIES)ns++;}
  Jsw w;jsw_iniciar(&w);jsw_obj_ini(&w);jsw_cs(&w,"s",state);
  jsw_chave(&w,"live");jsw_int(&w,nl);jsw_chave(&w,"movies");jsw_int(&w,nm);jsw_chave(&w,"series");jsw_int(&w,ns);
  jsw_chave(&w,"groups");jsw_arr_ini(&w);for(int i=0;i<group_count;i++){jsw_obj_ini(&w);jsw_cs(&w,"n",groups[i]);jsw_ci(&w,"c",group_totals[i]);jsw_ci(&w,"on",group_on[i]);jsw_obj_fim(&w);}jsw_arr_fim(&w);jsw_obj_fim(&w);
  const char *j=jsw_texto_final(&w);celular_status(j?j:"{\"s\":\"err\"}");jsw_livre(&w);
}
static void drop_kind(int kind){
  int w=0;for(int i=0;i<count;i++)if(inventory[i].kind!=kind)inventory[w++]=inventory[i];count=w;
  if(kind==G5_MOVIE||kind==G5_SERIES){int k=kind==G5_SERIES;free(vod_data.json[k]);free(vod_data.categories[k]);vod_data.json[k]=vod_data.categories[k]=NULL;}
  vod_selected_slot=-1;vod_rebuild();
}
static int match_query(const char *name){char hay[256],needle[256];busca_normalizar(name,hay,sizeof hay);busca_normalizar(query,needle,sizeof needle);return !needle[0]||strstr(hay,needle);}
static int item_source_on(const G5Item *it){
  return ltv_fonte_ligada(!strcmp(it->source,"xtream")?"xt":!strcmp(it->source,"m3u")?"g5m3u":it->source);
}
static int visible_item(int i,int kind){
  G5Item *it=&inventory[i];return item_source_on(it)&&(kind<0||it->kind==kind||(kind==G5_MOVIE&&it->kind==G5_EPISODE&&!episodes_mode))&&(!catalog_group[0]||!strcmp(catalog_group,it->group))&&group_allowed(it->group)&&match_query(it->name)&&(!(rules.hide_locked||rules.kids)||!restricted(it));
}
static int indices[G5_CAP+1], nindices;
static int vod_item_focus(int id){return id>=VOD_ITEM&&id<VOD_ITEM+vod_size?id:VOD_ITEM;}
static void filter(int kind){nindices=0;for(int i=0;i<count;i++)if(visible_item(i,kind))indices[nindices++]=i;}
static void select_item(int i){if(i<0||i>=count)return;selected=i;locked_item=inventory[i];
  if(restricted(&inventory[i])){snprintf(previous,sizeof previous,"%s",screen);go("parental-canal-bloqueado");return;}
  int serie=inventory[i].kind==G5_SERIES;
  go(serie?"vod-serie-temporadas":"vod-titulo");
  /* Abrir um titulo nao e voltar: a ficha anterior ainda no historico (ficha,
   * Buscar, outro titulo) nao empresta o foco dela. */
  focus=serie?V21_ID_TEMPORADA:0;
}
static void want_pin(int settings){if(gv_is(screen))gv_deixa();gv_side_open=0;pin_settings=settings;erase(pin_value,sizeof pin_value);if(strcmp(screen,"parental-canal-bloqueado")&&strcmp(screen,"parental-pin"))snprintf(previous,sizeof previous,"%s",screen);go("parental-pin");focus=20;}
/* Back from the episode list: the series page, focus on Load episodes. */
static void leave_episodes(void){free(inventory);inventory=series_catalog;series_catalog=NULL;count=series_count;selected=parent_series;episodes_mode=0;go("vod-serie-temporadas");}
static int control_count;
static void activate(int id);
static void gv_point_focus(int id);
static int gd_doca_opcoes_sem_input(void);
static int gd_doca_opcoes_oculta(void);
#define GD_OP_FONTE_ID 5200
#define GD_OP_FONTE_MAX 64
static int gv_bloqueia_ponteiro(int id){
  if(!gv_is(screen))return 0;
  if(!strcmp(screen,"opcoes")&&gd_doca_opcoes_oculta())return (id<5100||id>5135)&&(id<GD_OP_FONTE_ID||id>=GD_OP_FONTE_ID+GD_OP_FONTE_MAX);
  return !gv_overlay_nome(screen)&&gd_doca_opcoes_sem_input();
}
static void point_focus(int id,int unused){(void)unused;if(gv_bloqueia_ponteiro(id))return;if(!strcmp(screen,"fontes-gerenciar")&&id!=focus)sources_key[0]=0;focus=id;nav=-1;if(gv_is(screen))gv_point_focus(id);}
static void point_activate(int id,int unused){
  (void)unused;
  if(gv_bloqueia_ponteiro(id))return;
  focus=id;
  /* Toque e clique podem chegar sem o evento de movimento do ponteiro. */
  if(gv_is(screen))gv_point_focus(id);
  activate(id);
}
/* Fontes, configuracao, parental e Kids usam na TV as pecas do Guia: material,
 * foco e Inter das pranchas (as funcoes moram depois dos .inc). O VOD e os
 * outros aparelhos seguem com as pecas antigas. */
static int g5p_ativo(void){return layout_tv_ativo()&&strncmp(screen,"vod-",4);}
static void g5p_label(TxtEstilo style,const char *text,float x,float y,float width,int dim);
static void g5p_painel(GfxRect r,int folha,float a);
#define G5_FUNDO_RGB .045f,.047f,.051f   /* o fundo chapado das paginas fora do Guia */
static void g5p_botao(int id,const char *text,const char *icon,GfxRect r,int row,float f,int lit);
static void g5p_cartao(GfxRect r,float raio,float f);
static void label(TxtEstilo style,const char *text,float x,float y,float width,int dim){
  if(g5p_ativo()){g5p_label(style,text,x,y,width,dim);return;}
  if(style==TXT_TITULO2)style=TXT_V2_A3TIT;
  if(style==TXT_HEADLINE)style=TXT_V2_GRUPO;
  TxtLinha l=txt_linha_corta_bruta(style,text,dim?170:243,dim?173:242,dim?181:239,255,width);txt_desenhar(l,x,y);
}
static void panel(float x,float y,float w,float h){if(g5p_ativo()){g5p_painel((GfxRect){x,y,w,h},0,1);return;}t21_ilha((GfxRect){x,y,w,h},28,1);}
/* Modal over a screen (PIN, unlock, multiview picker/limits): veil, sheet
 * material and the .96 -> 1 entrance of the guide sheets. Only the modal's
 * controls stay in the D-pad, never the page behind it. */
static float modal_t=1,page_t=1,modal_sai_t;
/* Guia <-> tela propria (Multiview, fontes): a que sai some em 80 ms embaixo
 * da que entra em 160, em vez de abrir um buraco preto. */
static char g5_sai[48],g5_volta[48];static float g5_sai_ms=1e3f,g5_volta_ms=1e3f;
/* No movimento reduzido a pagina nao anda, mas continua entrando em fusao. */
static float g5_passo(float t,float dt){return fminf(1,t+dt*1000/T21_ENTER_MS);}
static float g5_sobe(float t){return gv_reduzir_movimento()?0:18*(1-anim_suave(t));}
/* Com outra pagina saindo por baixo a entrada espera 40 ms: os dois textos nunca
 * se leem um sobre o outro a meio tom, e nenhum quadro fica vazio. */
static float g5_entra(float t,int troca){
  float ms=t*T21_ENTER_MS;
  return troca?anim_suave((ms-40)/120):anim_clamp(ms/160,0,1);
}
static void g5_sai_desenhar(float dt,void (*f)(void));
static char modal_sai[48];   /* closing modal, drawn shrinking and fading out */
static void modal(float x,float y,float w,float h){
  float t=anim_suave(sem_foco?modal_sai_t:modal_t);
  gfx_cor((GfxRect){0,0,1920,1080},0,0,0,0,T21_VEIL*t);
  gfx_opacidade_grupo=t;
  if(t<1)gfx_transformar(960,540,anim_mistura(T21_SHEET_SCALE,1,t),0,0);
  if(g5p_ativo())g5p_painel((GfxRect){x,y,w,h},1,1);
  else t21_ilha_folha((GfxRect){x,y,w,h},T21_R_SHEET,1);
}
static int modal_tela(const char *s){
  return !strcmp(s,"parental-pin")||!strcmp(s,"parental-desbloqueio")||!strcmp(s,"multiview-escolher")||!strcmp(s,"multiview-limite")||!strcmp(s,"multiview-slot")||!strcmp(s,"multiview-fonte");
}
/* D-pad order: each control registers its rectangle while drawing; arrows go
 * to the nearest control in that direction (left/right stay on the row).
 * Real px: the header and the page may be drawn in different scales. */
static GfxRect focus_rect[1024];
static void reg_focus(int id,float x,float y,float w,float h){
  float e=gfx_escala();
  if(num_focus<1024){focus_rect[num_focus]=(GfxRect){x*e,y*e,w*e,h*e};next_focus[num_focus++]=id;}
}
static int nav_spatial(SDL_Keycode k){
  int at=-1;for(int i=0;i<num_focus;i++)if(next_focus[i]==focus){at=i;break;}
  if(at<0){if(!num_focus)return 0;focus=next_focus[0];return 1;}
  GfxRect a=focus_rect[at];float ax=a.x+a.w/2,ay=a.y+a.h/2,best=1e9f;int pick=-1;
  for(int i=0;i<num_focus;i++){
    if(i==at)continue;
    GfxRect b=focus_rect[i];float bx=b.x+b.w/2,by=b.y+b.h/2,main,side;
    float ov_y=fminf(a.y+a.h,b.y+b.h)-fmaxf(a.y,b.y),ov_x=fminf(a.x+a.w,b.x+b.w)-fmaxf(a.x,b.x);
    if(k==SDLK_RIGHT||k==SDLK_LEFT){
      main=k==SDLK_RIGHT?bx-ax:ax-bx;if(main<=1)continue;
      side=ov_y>0?0:fabsf(by-ay);
    }else{
      main=k==SDLK_DOWN?by-ay:ay-by;if(main<=1)continue;
      side=ov_x>0?0:fabsf(bx-ax);
    }
    float d=main+3*side;if(d<best){best=d;pick=i;}
  }
  if(pick<0)return 0;
  focus=next_focus[pick];return 1;
}
/* Foco no lugar (docs/ui-direto/MOVIMENTO.md, regra 1): cada controle acende e
 * apaga onde esta. gv_ff devolve 0..1 do controle `id`; placa, tinta e largura
 * saem dele. Pagina e folha tem listas separadas porque reusam ids. */
static float gv_dt;
static const char *gv_ff_camada;   /* folha sendo desenhada; NULL = a pagina */
static int gv_ff_parado;           /* folha que fecha guarda a pose do foco */
static int foco_visto;             /* a focused control was drawn this frame */
static int gv_is(const char *s);
static int gv_btn_foc(int id);
static unsigned gv_ff_hash(const char *t){
  unsigned h=2166136261u;for(;*t;t++)h=(h^(unsigned char)*t)*16777619u;return h;
}
static const void *gv_ff_dono(int id){
  static char donos[64];
  if(id>=1100&&id<1108)return donos;   /* abas e pilulas da dock: as mesmas em toda pagina */
  return donos+1+gv_ff_hash(gv_ff_camada?gv_ff_camada:gv_is(screen)?gv_pagina:screen)%63u;
}
static float gv_ff_de(const void *dono,int id,int foc){
  if(gv_ff_parado){int novo;FocoVivo *e=foco_vivo_acha(dono,id,&novo);if(novo)e->v=0;return e->v;}
  return foco_vivo(dono,id,foc);
}
static float gv_ff(int id){return gv_ff_de(gv_ff_dono(id),id,gv_btn_foc(id));}
static GfxRect gv_ff_ceder(GfxRect r,float f){r.x+=gv_edge_x*f;r.y+=gv_edge_y*f;return r;}
/* A tinta vira quando a placa passa do meio tom, quase de uma vez: texto e
 * placa no mesmo cinza somem um no outro. */
static float gv_ff_tinta(float f){return anim_clamp((f-.42f)*8,0,1);}
static unsigned gd_mistura(unsigned a,unsigned b,float t){
  unsigned v=0;
  for(int i=0;i<32;i+=8){float x=(float)(a>>i&255u),y=(float)(b>>i&255u);v|=(unsigned)(x+(y-x)*t+.5f)<<i;}
  return v;
}
/* Rolagem das listas do Guia (guiav5_doca.inc). */
static int gd_margem,gs_page;
static void gd_segurar(int eixo,int dir);
static int gd_segura(int eixo);
static int gd_topo(int topo,int lin,int vis,int n,int margem);
static float gd_rolar(float *v,float x,float alvo);
static void gd_grade_guardar(void);
static unsigned gv_foco_pose(void);
/* Foco comum das telas proprias (PIN, fontes, limites): papel claro, ou o acento
 * com "Foco na cor de destaque" ligado. A tinta vai de 0 a 255. */
static void gv_pilula_foco(GfxRect r,float f);
static float gv_pilula_tinta(void);
static int button_lit;   /* next button is the selected one of a segment */
static void button(int id,const char *text,const char *icon,float x,float y,float w,float h,int row){
  GfxRect r={x,y,w,h};int focused=nav<0&&focus==id&&!sem_foco,lit=button_lit&&!row;button_lit=0;
  float ar=1,ag=1,ab=1;if(lit)ajustes_acento(&ar,&ag,&ab);
  float f=gv_ff_de(gv_ff_dono(id),id,focused),v=gv_ff_tinta(f),ax=x,ay=y;
  if(focused)foco_visto=1;
  r=gv_ff_ceder(r,f);x=r.x;y=r.y;
  if(g5p_ativo()){g5p_botao(id,text,icon,r,row,f,lit);goto alvo;}
  if(row)plrui_linha_foco(r,20,f);
  else{
    if(lit)gfx_cor(r,.5f,ar,ag,ab,.22f);
    else if(h<=54)gfx_cor(r,.5f,.141f,.149f,.173f,1);
    else plrui_botao_repouso(r,1);
    gv_pilula_foco(r,f);
  }
  float tint=gv_pilula_tinta(),rep=240/255.0f;
  if(row)v=0;
  float ir=anim_mistura(lit?ar:rep,tint,v),ig=anim_mistura(lit?ag:rep,tint,v),ib=anim_mistura(lit?ab:rep,tint,v);
  if(icon&&*icon)gfx_icone((GfxRect){x+24,y+(h-28)/2,28,28},icon,ir,ig,ib,1);
  TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_CORPO,text,255,255,255,255,w-(icon?84:48));
  txt_desenhar_tom(l,icon||row?x+(icon?68:24):x+(w-l.w)/2,y+(h-l.h)/2,ir,ig,ib,1);
alvo:
  x=ax;y=ay;
  if(id>=control_count)control_count=id+1;
  if(sem_foco)return;
  ponteiro_alvo(x,y,w,h,point_focus,point_activate,id,0);
  reg_focus(id,x,y,w,h);
}
static void toggle(int id,const char *name,int on,float x,float y,float w){button(id,name,on?"aj_check":"aj_plus",x,y,w,64,1);}
static void chip(float x,float y,float w,const char *text,int dim){
  GfxRect r={x,y,w,36};gfx_cor(r,18.0f/36,.14f,.15f,.17f,.9f);
  label(TXT_ILHA_CORPO,text,x+16,y+8,w-28,dim);
}
static void gv_topbar(void);
static void v21_topo(void);
static void v21_lado_passo(float dt);
static void v21_fontes_fundo(void);
static void v21_chave_conteudo(const G5Item *it,char *dst,size_t cap);
static void v21_serie_foco_inicial(void);
static void v21_serie_pagina(void);
static int v21_activate(int id);
static int v21_event(SDL_Keycode k,int repeat);
static void v21k_topo(void);
/* VM5 (guiav5_vod21.inc): troca de aba Grade/Cartoes <-> VOD. */
static float v21_vm5_cena_a;
static void v21_vm5_trocou(const char *de,const char *para);
static void v21_vm5_passo(void);
static int v21_vm5_ida(void);
static int v21_vm5_volta(void);
static int v21_vm5_segura_input(void);
static float v21_vm5_entra(void);
static float v21_vm5_sai(void);
static float v21_vm5_cena(void);
static void v21_vm5_fantasma(void (*f)(void),float a);
static void v21_vm5_guia_conteudo(void);
static void v21_vm5_guia_video(void);
static void v21k_tela(void);
static int v21k_tecla(SDL_Keycode k,int repeat);
static void v21k_ativar(int id);
static void v21_serie_carregar(int season);
/* The guide's own top bar on every v5 page; nav>=0 is its focus (tab index).
 * VOD pages (Fluxo 05 Lote 6) use the Guide header over the title scene. */
static int en_ativo(void);   /* adicionar fonte na TV: guiav5_entrada.inc */
static void en_tela(void);
static void en_tecla(int id);
static void en_fundo(void);
static void en_inserir(const char *t);
static int en_digitando(void);
static int en_apagar(void);
static void mn_tocar(int id);
static void mn_afunda(int id);
static void mn_ok_rodar(void);
static void mn_ok_passo(void);
static int mn_dirx,mn_diry;
static int en_simbolos;
static int en_nav(SDL_Keycode k);
static int en_pode_testar(void);
#define EN_TECLA_INI 110   /* a primeira letra */
static int pr_pagina(void),pr_sem_abas(void),pr_ativar(int id),pr_seta(SDL_Keycode k);
static void pr_tela(void),pr_tempo(void);
static int fn_pagina(void),fn_ativar(int id),fn_seta(SDL_Keycode k);
static void fn_tela(void),fn_xmltv_verificar(void),fe_digitado(int campo,const char *t);
static void gd_hora(time_t t,char *d,size_t n);
static void top(void){
  if(en_ativo()||pr_sem_abas()||fn_pagina())return;   /* a folha traz o relogio; sem abas no meio da configuracao */
  if(!strcmp(screen,"vod-kids"))v21k_topo();
  else{v21k_ativo=0;if(!strncmp(screen,"vod-",4))v21_topo();
  else if(!strcmp(screen,"parental-pin")||(!strcmp(screen,"parental-canal-bloqueado")&&locked_item.kind!=G5_LIVE))gd_cabecalho();
  else if(g5p_ativo())gd_cabecalho();
  else gv_topbar();}
  if(message[0])label(TXT_ILHA_SUB,message,500,982,1300,0);
}
static int cat_vis(int *vis){int n=0;for(int i=0;i<group_count;i++)if(match_query(groups[i]))vis[n++]=i;return n;}
static int setup_index(void){for(int i=0;i<7;i++){const char *keys[]={"setup-tipo","setup-credenciais","setup-teste","setup-importar","setup-categorias","setup-epg","setup-pronto"};if(!strcmp(screen,keys[i]))return i;}return 1;}
#define G5P_ICONE(x,y) GFX_TOK_RGB(g5p_tinta(x,y,0)),1
static unsigned g5p_tinta(float x,float y,int dim);
static void g5p_campo(GfxRect r);
static void g5p_numero(const char *n,GfxRect r,int atual);
static void g5p_nicho(GfxRect r);
static void g5p_meio(const char *text,float cx,float y,float w);
static void g5p_bloco(const char *text,float x,float y,float w,float ld,int max);
static void wizard(void){
  int step=setup_index();panel(48,128,350,848);panel(430,128,1442,848);
  label(TXT_ILHA_NOME,i18n("Adicionar fonte IPTV"),84,166,290,0);
  for(int i=0;i<7;i++){
    float y=222+i*76;if(step==i)gfx_cor((GfxRect){70,y,306,72},.28,GFX_TOK_RGBA(NV_C_GLASS_SEG_ON));
    char n[8];snprintf(n,sizeof n,"%d",i+1);gfx_cor((GfxRect){84,y+18,36,36},.5,1,1,1,step==i?.9:.08);
    if(i<step)gfx_icone((GfxRect){91,y+25,22,22},"aj_check",.72,.79,.76,1);
    else if(g5p_ativo())g5p_numero(n,(GfxRect){84,y+18,36,36},step==i);
    else{TxtLinha number=txt_linha_bruta(TXT_ILHA_CORPO,n,step==i?18:170,step==i?19:173,step==i?22:181,255);txt_desenhar(number,94,y+21);}
    label(TXT_ILHA_CORPO,i18n(steps[i]),136,y+21,236,step!=i);
  }
  label(TXT_ILHA_SUB,i18n("Sua fonte. Suas escolhas."),84,888,270,1);
  label(TXT_ILHA_SUB,i18n("Uma etapa de cada vez."),84,920,270,1);
  char step_label[96];snprintf(step_label,sizeof step_label,"%s · %d / 7",i18n("CONFIGURAR FONTE"),step+1);
  label(TXT_ILHA_SUB,step_label,474,170,800,1);
  label(TXT_TITULO2,i18n(!strcmp(screen,"setup-arquivo")?"Arquivo ou QR":titles[step]),474,210,1310,0);
  label(TXT_ILHA_CORPO,i18n("Use os dados enviados pelo seu provedor."),474,284,1300,1);
  if(step==0){
    const char *names[]={"Xtream Codes","M3U por URL","Arquivo ou QR","Configurar pelo celular"};
    const char *subs[]={"Servidor, usuário e senha.","Cole o link da lista do provedor.","Envie uma lista pelo celular.","Leia o QR e continue no celular."};
    const char *icons[]={"aj_tv-minimal-play","aj_link","aj_file-text","aj_smartphone"};
    for(int i=0;i<4;i++){float x=474+(i%2)*687,y=340+(i/2)*265;GfxRect r={x,y,667,i<2?245:195};
      g5p_cartao(r,28,gv_ff_de(gv_ff_dono(i),i,focus==i&&nav<0&&!sem_foco));gfx_icone((GfxRect){x+28,y+30,38,38},icons[i],G5P_ICONE(x+28,y+30));
      label(TXT_HEADLINE,i18n(names[i]),x+28,y+80,610,0);label(TXT_ILHA_CORPO,i18n(subs[i]),x+28,y+132,610,1);
      if(i<2){label(TXT_ILHA_CORPO,i18n(i==0?"Canais ao vivo":"Seu provedor define o conteúdo disponível."),x+28,y+184,610,0);}
      ponteiro_alvo(x,y,667,r.h,point_focus,point_activate,i,0);control_count=4;reg_focus(i,x,y,667,r.h);
    }
    button(4,i18n("Voltar ao Guia"),"pl_chevron-left",474,880,280,60,0);
  }else if(!strcmp(screen,"setup-arquivo")){
    button(0,i18n("Enviar arquivo pelo celular"),"aj_smartphone",474,360,900,100,1);
    label(TXT_ILHA_CORPO,i18n("Arquivo muito grande. Use uma URL."),474,500,1240,1);
    button(1,i18n("M3U por URL"),"aj_link",474,590,900,80,1);
  }else if(step==1){
    label(TXT_ILHA_CORPO,draft.type==0?"Xtream Codes":"M3U",474,344,680,0);
    const char *fields[]={"Nome","Servidor","Usuário","Senha"};
    for(int i=0;i<(draft.type==0?4:2);i++){
      float y=394+i*108;int id=i==0?6:i-1;
      const char *value=i==0?draft.name:i==1?draft.server:i==2?draft.user:draft.password;
      if(draft.type!=0&&i==1)value=draft.playlist;
      label(g5p_ativo()?TXT_ILHA_SUB:TXT_ILHA_CORPO,i18n(draft.type!=0&&i==1?"URL da lista M3U":fields[i]),474,g5p_ativo()?y-6:y,700,1);
      g5p_campo((GfxRect){474,y+26,702,60});
      button(id,i==3?(draft.password[0]?"••••••••":i18n("Senha")):value[0]?value:i18n(i==0?"Sua fonte":i==2?"Usuário":draft.type?"Endereço HTTP ou HTTPS":"Servidor"),NULL,474,y+26,702,60,1);
    }
    if(g5p_ativo())g5p_nicho((GfxRect){1218,340,610,112});else panel(1218,340,610,112);
    gfx_icone((GfxRect){1246,365,28,28},"aj_smartphone",.9,.9,.9,1);
    g5p_bloco(i18n("Leia o QR e continue no celular."),1288,362,510,32,2);
    button(4,i18n("Configurar pelo celular"),"aj_smartphone",1218,471,610,60,0);
#ifndef NV_DESKTOP_UI /* desktop types in the field itself */
    for(int i=0;i<CRED_TECLAS;i++){
      char key[2]={i==CRED_APAGA?'<':i==CRED_CAIXA?0:cred_tecla(i),0};
      button_lit=i==CRED_CAIXA&&cred_maiuscula();
      button(100+i,i==CRED_CAIXA?"\xE2\x87\xA7":key,NULL,1218+(i%7)*88,549+(i/7)*56,80,48,0);
    }
#endif
    button(5,i18n("Voltar"),"pl_chevron-left",474,880,150,60,0);
    button(3,i18n("Testar conexão"),"aj_chevron-right",646,880,330,60,0);
  }else if(step==2){
    label(TXT_HEADLINE,i18n(atomic_load(&busy)?"Testando conexão…":test_ok?"Conexão estabelecida":"Falha na conexão"),474,360,1200,0);
    if(test_ok&&draft.type==0){char v[160];
      snprintf(v,sizeof v,i18n("Conexões: %d de %d"),tested.conexoes,tested.maxConexoes);label(TXT_ILHA_CORPO,v,474,438,1200,1);
      if(tested.expira){time_t expires=(time_t)tested.expira;struct tm tm;localtime_r(&expires,&tm);strftime(v,sizeof v,"%d/%m/%Y",&tm);label(TXT_ILHA_CORPO,v,474,500,1200,1);}
      label(TXT_ILHA_CORPO,tested.temM3u8?"HLS · MPEG-TS":"MPEG-TS",474,558,1200,1);
    }
    button(0,i18n(test_ok?"Continuar":"Tentar novamente"),"aj_chevron-right",474,880,330,60,0);button(1,i18n("Editar"),"aj_pencil",830,880,220,60,0);
  }else if(step==3){
    toggle(0,i18n("Canais ao vivo"),draft.live,474,350,1280);toggle(1,i18n("Filmes"),draft.movies,474,434,1280);toggle(2,i18n("Séries"),draft.series,474,518,1280);toggle(3,i18n("Guia de programação"),draft.epg,474,602,1280);
    button(4,i18n("Continuar"),"aj_chevron-right",474,880,300,60,0);
  }else if(step==4){
    button(0,i18n("Buscar categorias"),"aj_search",474,340,740,60,0);button(1,i18n("Selecionar tudo"),"aj_check",1260,340,490,60,0);
    /* Pages of ten over the filtered list; the page follows the focus. */
    int vis[G5_GROUPS],nv=cat_vis(vis);static int start;
    for(int j=0;j<nv;j++)if(focus==2+vis[j])start=j/10*10;
    if(start>=nv)start=0;
    for(int j=start;j<nv&&j<start+10;j++){int i=vis[j];toggle(2+i,group_label(groups[i]),group_on[i],474+((j-start)%2)*660,430+((j-start)/2)*76,630);}
    if(!group_count)label(TXT_ILHA_CORPO,i18n(atomic_load(&busy)?"Carregando…":"Nenhuma categoria"),474,450,1200,1);
    toggle(2+group_count,i18n("Ocultar conteúdo adulto"),rules.hide_adult,474,818,1250);
    button(3+group_count,i18n("Continuar"),"aj_chevron-right",474,900,300,60,0);
  }else if(step==5){
    toggle(0,i18n("Usar guia do provedor"),draft.epg,474,370,1280);
    button(1,i18n("URL XMLTV"),"aj_link",474,480,1280,80,1);
    label(TXT_ILHA_CORPO,draft.xmltv[0]?i18n("Configurado"):i18n("Opcional"),500,576,1200,1);
    button(2,i18n("Importar"),"aj_check",474,880,300,60,0);
  }else{
    label(TXT_HEADLINE,i18n("Fonte adicionada ao perfil"),474,370,1200,0);
    label(TXT_ILHA_CORPO,i18n("Conteúdo adulto oculto por padrão."),474,450,1200,1);
    button(0,i18n("Abrir o Guia de TV"),"aj_tv-minimal-play",474,600,580,80,1);
    button(1,i18n("Filmes e séries"),"aj_film",474,704,580,80,1);
    button(2,i18n("Gerenciar fontes"),"aj_settings-2",474,880,360,60,0);
  }
}
// The guide can still hold the previous source while this setup is saved.
static float phone_epg_days(void){
  if(!committed||!draft.epg)return 0;
  time_t end=epg_fim_url(draft.xmltv),now=time(NULL);
  char provider[1100];
  if(draft.type==0&&xtream_url_xmltv(provider,sizeof provider)){
    time_t b=epg_fim_url(provider);if(b>end)end=b;
  }
  return end>now?(float)(end-now)/86400:0;
}
static int phone_step(void){
  return phone_stage==3?4:phone_stage==2?3:phone_stage==4?2:phone_stage==1?1:celular_conectado()?1:0;
}
static void phone_screen(void){
  int step=phone_step(),done=step==4,fetch=phone_stage==4;
  int expired=celular_estado()==CEL_EXPIROU||celular_estado()==CEL_FALHOU||celular_estado()==CEL_PARADO;
  float ar,ag,ab;ajustes_acento(&ar,&ag,&ab);
  panel(48,128,1824,848);
  label(TXT_V2_KICK,i18n("Configurar pelo celular"),102,166,1000,1);
  label(TXT_ILHA_TITULO,i18n(done?"Pronto":expired?"Pareamento expirado":fetch?"Importando…":phone_stage==1?"Testando conexão…":step?"Conectado à TV":"Mais fácil pelo celular."),102,207,1540,0);
  label(TXT_ILHA_CORPO,i18n(done?"Fonte adicionada ao perfil":step>=3?"Conectado. Escolha o conteúdo e os grupos antes de importar.":step?"Use os dados enviados pelo seu provedor.":"Leia o QR e continue no celular."),102,272,1620,1);
  // Native vector scene: scan on the phone, transfer, then a populated TV.
  gfx_cor((GfxRect){110,324,82,120},.14f,.32f,.34f,.38f,1);
  gfx_cor((GfxRect){114,328,74,112},.12f,.09f,.10f,.12f,1);
  gfx_cor((GfxRect){137,331,28,5},.5f,.32f,.34f,.38f,1);
  for(int i=0;i<3;i++){
    float x=126+(i==1?30:0),y=346+(i==2?30:0);
    gfx_cor((GfxRect){x,y,15,15},0,.86f,.87f,.89f,1);
    gfx_cor((GfxRect){x+3,y+3,9,9},0,.09f,.10f,.12f,1);
    gfx_cor((GfxRect){x+6,y+6,3,3},0,.86f,.87f,.89f,1);
  }
  for(int i=0;i<7;i++)gfx_cor((GfxRect){147+(i%3)*6,365+(i/3)*7,4,4},0,.86f,.87f,.89f,1);
  if(!done&&!expired){
    float scan=ajustes_animacoes_reduzidas()?20:20+18*sinf(SDL_GetTicks()/350.0f);
    gfx_cor((GfxRect){124,347+scan,54,2},.5f,ar,ag,ab,.8f);
  }
  for(int i=0;i<2;i++){
    gfx_cor((GfxRect){124,399+i*12,8,7},.3f,ar,ag,ab,step?.7f:.2f);
    gfx_cor((GfxRect){138,400+i*12,38-i*10,4},.5f,.7f,.72f,.76f,.5f);
  }
  gfx_cor((GfxRect){137,432,28,3},.5f,.6f,.62f,.66f,.7f);
  gfx_cor((GfxRect){200,382,184,2},.5f,1,1,1,.12f);
  for(int i=0;i<3;i++){
    float a=.25f,p=(float)i/3;
    if(step&&!done&&!expired){
      a=ajustes_animacoes_reduzidas()?.65f:.35f+.5f*(.5f+.5f*sinf(SDL_GetTicks()/350.0f-i));
      if(!ajustes_animacoes_reduzidas())p=fmodf(SDL_GetTicks()/1400.0f+p,1);
    }
    float x=204+p*156;
    gfx_cor((GfxRect){x,373,22,18},.25f,ar,ag,ab,a);
    gfx_cor((GfxRect){x+5,379,12,2},.5f,.95f,.95f,.95f,a);
    gfx_cor((GfxRect){x+5,384,8,2},.5f,.95f,.95f,.95f,a);
  }
  gfx_cor((GfxRect){392,332,252,102},.1f,.32f,.34f,.38f,1);
  gfx_cor((GfxRect){396,336,244,94},.08f,.09f,.10f,.12f,1);
  gfx_cor((GfxRect){507,434,22,10},0,.32f,.34f,.38f,1);
  gfx_cor((GfxRect){476,444,84,4},.5f,.32f,.34f,.38f,1);
  if(done){
    gfx_cor((GfxRect){498,354,40,40},.5f,ar,ag,ab,.22f);
    gfx_icone((GfxRect){507,363,22,22},"aj_check",ar,ag,ab,1);
    gfx_cor((GfxRect){471,406,94,3},.5f,.72f,.74f,.77f,.7f);
  }else{
    gfx_cor((GfxRect){407,348,71,10},.4f,.72f,.74f,.77f,.5f);
    for(int i=0;i<3;i++){
      gfx_cor((GfxRect){407+i*74,366,64,38},.12f,.18f,.20f,.24f,1);
      gfx_icone((GfxRect){428+i*74,374,22,22},i==0?"aj_tv":i==1?"aj_film":"aj_clapperboard",.7f,.72f,.76f,step?.9f:.4f);
      gfx_cor((GfxRect){407+i*74,411,42,3},.5f,.72f,.74f,.77f,.4f);
    }
  }
  label(TXT_ILHA_SUB,i18n("Os dados ficam só na sua TV."),102,459,600,1);
  if(!done&&!expired&&celular_url()[0]){
    celb_qr_desenhar_lado(celular_url(),102,500,224,1);
    const char *token=strrchr(celular_url(),'/');char code[32];
    snprintf(code,sizeof code,"%.4s  %.4s",token?token+1:"",token?token+5:"");
    label(TXT_ILHA_SUB,i18n("Conexão"),382,486,270,1);
    label(TXT_ILHA_TITULO,code,382,530,350,0);
    label(TXT_ILHA_APOIO,i18n("Não compartilhe este código."),382,602,330,1);
    label(TXT_ILHA_SUB,celular_url(),102,744,630,0);
    label(TXT_ILHA_APOIO,i18n("Celular e TV na mesma rede Wi-Fi."),102,790,610,1);
  }else{
    gfx_icone((GfxRect){162,490,128,128},done?"aj_check":"aj_wifi-off",done?ar:.7f,done?ag:.7f,done?ab:.7f,1);
    label(TXT_ILHA_NOME,i18n(done?"Pronto para assistir":"Novo QR"),102,660,570,0);
    label(TXT_ILHA_CORPO,i18n(done?"Suas escolhas já estão na tela grande.":"Leia o QR e continue no celular."),102,710,570,1);
  }
  const char *names[]={"Conectado à TV","Dados do provedor","Importar","Categorias"};
  for(int i=0;i<4;i++){
    float y=342+i*68;int complete=done||i<step,active=!expired&&!done&&i==step;
    gfx_cor((GfxRect){788,y,38,38},.5f,complete||active?ar:1,complete||active?ag:1,complete||active?ab:1,complete?.22f:.07f);
    if(complete)gfx_icone((GfxRect){797,y+9,20,20},"aj_check",ar,ag,ab,1);
    else if(active)gfx_arco((GfxRect){797,y+9,20,20},2,ajustes_animacoes_reduzidas()?0:(SDL_GetTicks()%1600)/1600.0f,.7f,ar,ag,ab,1);
    label(TXT_ILHA_NOME,i18n(names[i]),848,y+1,620,!complete&&!active);
    label(TXT_ILHA_APOIO,i18n(complete?"Pronto":active?"Em andamento":"A seguir"),1530,y+8,270,1);
  }
  char progress[64];snprintf(progress,sizeof progress,i18n("%d de %d"),done?4:step+1,4);
  label(TXT_ILHA_SUB,progress,788,640,1000,1);
  if(fetch){
    int parts=atomic_load(&phone_parts),parts_total=draft.type==0?3:1;
    gfx_cor((GfxRect){788,622,1000,5},.5f,1,1,1,.08f);
    if(parts)gfx_cor((GfxRect){788,622,1000*fminf((float)parts/parts_total,1),5},.5f,ar,ag,ab,1);
  }
  int sizes[3]={0},ng=0;
  if(step>=3){
    unsigned char retained[G5_GROUPS]={0};
    for(int i=0;i<count;i++)if(inventory[i].kind<=G5_SERIES&&(!done||group_allowed(inventory[i].group))){
      sizes[inventory[i].kind]++;
      for(int g=0;g<group_count;g++)if(!strcmp(groups[g],inventory[i].group)){retained[g]=1;break;}
    }
    for(int i=0;i<group_count;i++)ng+=retained[i];
  }
  else if(fetch)for(int i=0;i<3;i++)sizes[i]=atomic_load(&phone_counts[i]);
  const char *stats[]={"Canais ao vivo","Filmes","Séries","Categorias"};
  for(int i=0;i<4;i++){
    float x=788+i*251;char n[24];snprintf(n,sizeof n,"%d",i<3?sizes[i]:ng);
    label(TXT_ILHA_TITULO,step>=3||fetch?n:"—",x,689,230,0);
    label(TXT_ILHA_SUB,i18n(stats[i]),x,744,230,1);
  }
  label(TXT_ILHA_SUB,i18n("Guia de programação"),788,800,340,1);
  float days=phone_epg_days();char coverage[96];
  if(days>0)snprintf(coverage,sizeof coverage,i18n("%.1f dias de programação"),days);
  else snprintf(coverage,sizeof coverage,"%s · %s",i18n("Sem programação"),i18n(done&&draft.epg?"Abrir o Guia de TV":"Não configurado"));
  label(TXT_ILHA_SUB,coverage,1150,800,630,1);
  if(done){button(0,i18n("Abrir o Guia de TV"),"aj_tv",102,880,420,60,0);button(1,i18n("Filmes e séries"),"aj_film",550,880,330,60,0);button(2,i18n("Gerenciar fontes"),"aj_settings-2",908,880,360,60,0);}
  else{button(4,i18n("Continuar na TV"),"pl_chevron-left",102,880,400,60,0);button(5,i18n("Novo QR"),"aj_rotate-cw",550,880,260,60,0);}
}
#include "guiasetup.inc"
/* Provider labels remain intact for rules; only presentation strips type prefixes. */
static const char *vod_category(const char *name){
  while(isspace((unsigned char)*name))name++;
  const char *colon=strchr(name,':');
  if(colon){char prefix[64];size_t n=(size_t)(colon-name);if(n<sizeof prefix){memcpy(prefix,name,n);prefix[n]=0;char normalized[64];busca_normalizar(prefix,normalized,sizeof normalized);
    if(strstr(normalized,"filme")||strstr(normalized,"serie")||strstr(normalized,"movie")){name=colon+1;while(isspace((unsigned char)*name))name++;}}}
  return group_label(name);
}
static int vod_add_row(VodCatalog *v,int kind,const char *id,const char *name){
  for(int r=0;r<v->nrows;r++)if(v->rows[r].kind==kind&&!strcmp(v->rows[r].id,id))return r;
  VodRow *rows=realloc(v->rows,(v->nrows+1)*sizeof *rows);if(!rows)return -1;v->rows=rows;
  VodRow *row=&rows[v->nrows];memset(row,0,sizeof *row);row->kind=kind;
  snprintf(row->id,sizeof row->id,"%s",id);snprintf(row->name,sizeof row->name,"%s",name);
  return v->nrows++;
}
/* UI thread only: inventory references are merged after the worker is joined. */
static void vod_index_inventory(VodCatalog *v){
  VodRef *refs=realloc(v->refs,(v->count+count+1)*sizeof *refs);
  if(!refs)return;v->refs=refs;
  for(int i=0;i<count;i++){
    G5Item *it=&inventory[i];if(it->kind==G5_LIVE)continue;
    if(!strcmp(it->source,"xtream")&&((it->kind==G5_MOVIE&&v->json[0])||(it->kind==G5_SERIES&&v->json[1])))continue;
    int row=vod_add_row(v,it->kind,it->group,group_label(it->group));
    if(row>=0){v->refs[v->count++]=(VodRef){NULL,NULL,i,row};v->rows[row].count++;}
  }
}
static void vod_index(VodCatalog *v,int mixed){
  free(v->refs);free(v->rows);v->refs=NULL;v->rows=NULL;v->count=v->nrows=0;
  int capacity=0;for(int k=0;k<2;k++)if(v->json[k])for(const char *p=js_raiz_array(v->json[k]);p;){const char *end=js_fim(p);if(!end)break;capacity++;p=js_prox(end);}
  v->refs=calloc(capacity?capacity:1,sizeof *v->refs);if(!v->refs)return;
  for(int k=0;k<2;k++){
    for(const char *p=v->categories[k]?js_raiz_array(v->categories[k]):NULL;p;){const char *end=js_fim(p);if(!end)break;
      char id[64]="",name[64]="";js_texto(p,end,"category_id",id,sizeof id);if(!id[0])snprintf(id,sizeof id,"%.0f",js_num(p,end,"category_id",0));js_texto(p,end,"category_name",name,sizeof name);
      if(id[0]&&name[0])vod_add_row(v,k?G5_SERIES:G5_MOVIE,id,name);p=js_prox(end);
    }
    for(const char *p=v->json[k]?js_raiz_array(v->json[k]):NULL;p;){const char *end=js_fim(p);if(!end)break;
      char id[80]="",name[140]="",group[64]="";js_texto(p,end,"name",name,sizeof name);
      js_texto(p,end,k?"series_id":"stream_id",id,sizeof id);if(!id[0]&&js_num(p,end,k?"series_id":"stream_id",-1)>=0)snprintf(id,sizeof id,"%.0f",js_num(p,end,k?"series_id":"stream_id",-1));
      js_texto(p,end,"category_id",group,sizeof group);if(!group[0])snprintf(group,sizeof group,"%.0f",js_num(p,end,"category_id",0));
      int row=vod_add_row(v,k?G5_SERIES:G5_MOVIE,group,i18n("Outros"));
      if(row>=0&&id[0]&&name[0])v->refs[v->count++]=(VodRef){p,end,-1,row};p=js_prox(end);
    }
  }
  for(int i=0;i<v->count;i++)v->rows[v->refs[i].row].count++;
  if(mixed)vod_index_inventory(v);
}
static void vod_rebuild(void){
  vod_revision++;
  VodCatalog *v=&vod_data;if(!vod_lazy||!v->refs)vod_index(v,1);
  free(vod_order);free(vod_layout);vod_order=calloc(v->count+v->nrows+1+V21_CW_MAX,sizeof *vod_order);vod_layout=calloc(v->nrows+1,sizeof *vod_layout);
  vod_size=vod_rows=0;vod_hero=0;vod_scroll=vod_scroll_v=0;
}
/* Inventory changed after the catalog was published (a mixed source came back):
 * rebuild the references from the current snapshot, no new transfer needed. */
static void vod_reindex(void){
  if(vod_lazy&&vod_data.refs)vod_index(&vod_data,1);
  vod_rebuild();
}
static G5Item *vod_item(int ref){
  static G5Item decoded[24];static int keys[24],cursor;static unsigned generation;
  if(ref==-1){static G5Item placeholder;memset(&placeholder,0,sizeof placeholder);placeholder.kind=G5_MOVIE;placeholder.age=-1;snprintf(placeholder.name,sizeof placeholder.name,"%s",i18n("Carregando…"));return &placeholder;}
  if(ref<0||ref>=vod_data.count)return NULL;
  VodRef *r=&vod_data.refs[ref];if(r->item>=0)return r->item<count?&inventory[r->item]:NULL;
  /* Parse a few visible records, never expand the full catalog into G5Items. */
  if(generation!=vod_revision){for(int i=0;i<24;i++)keys[i]=-1;generation=vod_revision;}
  for(int i=0;i<24;i++)if(keys[i]==ref)return &decoded[i];
  int slot=cursor++%24;keys[slot]=ref;
  VodRow *row=&vod_data.rows[r->row];g5_parse_xtream_item(r->json,r->end,row->kind,&decoded[slot]);
  snprintf(decoded[slot].group,sizeof decoded[slot].group,"%s",row->name);decoded[slot].adult|=adult_group(row->name);
  return &decoded[slot];
}
/* Continuar assistindo (Fluxo 05 V-10): 1a fileira do catalogo, montada do
 * progresso local do perfil (guiav5_vod21.inc). */
static unsigned long long v21_cw_assinatura(void);
static int v21_cw_montar(int *out,int cap);
static void vod_filter(void){
  static char last_query[140],last_group[64],last_screen[48];static int last_count=-1;
  static unsigned revision;static G5Rules last_rules;static G5Lease last_lease;static unsigned long long policy;
  if(!vod_data.refs||(!vod_data.json[0]&&!vod_data.json[1]&&last_count!=count)){vod_rebuild();last_count=count;}
  if(!vod_order||!vod_layout){vod_size=vod_rows=0;return;}
  unsigned long long current=0;for(int i=0;i<group_count;i++)current=current*33+group_on[i];
  current=current*33+ltv_fonte_ligada("xt");current=current*33+ltv_fonte_ligada("g5m3u");
  for(int i=0;i<count;i++)current=current*33+item_source_on(&inventory[i]);
  current=current*33+v21_cw_assinatura();
  current=current*33+(unsigned)v21k_series;
  if(revision==vod_revision&&current==policy&&!strcmp(last_query,query)&&!strcmp(last_group,catalog_group)&&!strcmp(last_screen,screen)&&!memcmp(&last_rules,&rules,sizeof rules)&&!memcmp(&last_lease,&lease,sizeof lease))return;
  revision=vod_revision;policy=current;last_rules=rules;last_lease=lease;
  snprintf(last_query,sizeof last_query,"%s",query);snprintf(last_group,sizeof last_group,"%s",catalog_group);snprintf(last_screen,sizeof last_screen,"%s",screen);
  vod_size=vod_rows=0;
  if(!query[0]&&!catalog_group[0]&&(!strcmp(screen,"vod-filmes")||!strcmp(screen,"vod-series"))){
    int n=v21_cw_montar(vod_order,V21_CW_MAX);
    if(n>0){VodRow *out=&vod_layout[vod_rows++];float scroll=out->scroll,velocity=out->velocity;memset(out,0,sizeof *out);
      snprintf(out->id,sizeof out->id,"%s",V21_CW_ID);snprintf(out->name,sizeof out->name,"%s","Continuar assistindo");
      out->kind=!strcmp(screen,"vod-series")?G5_SERIES:G5_MOVIE;out->start=0;out->count=n;out->scroll=scroll;out->velocity=velocity;vod_size=n;}
  }
  for(int kind=G5_MOVIE;kind<=G5_EPISODE;kind++)for(int r=0;r<vod_data.nrows;r++){
    VodRow *row=&vod_data.rows[r];if(row->kind!=kind||!group_allowed(row->name)||(rules.hide_adult&&adult_group(row->name))||(catalog_group[0]&&strcmp(catalog_group,row->name)))continue;
    if(!strcmp(screen,"vod-series")&&kind!=G5_SERIES)continue;
    if(!strcmp(screen,"vod-kids")&&kind!=(v21k_series?G5_SERIES:G5_MOVIE))continue;
    int start=vod_size;
    for(int i=0;i<vod_data.count;i++)if(vod_data.refs[i].row==r){
      if(vod_data.refs[i].json?!ltv_fonte_ligada("xt"):!item_source_on(&inventory[vod_data.refs[i].item]))continue;
      if(query[0]||rules.hide_locked||rules.kids){G5Item *it=vod_item(i);if(!it||!match_query(it->name)||((rules.hide_locked||rules.kids)&&restricted(it)))continue;}
      vod_order[vod_size++]=i;
    }
    int loaded=0,k=row->kind==G5_SERIES;
    for(int i=0;i<vod_done_count[k];i++)loaded|=!strcmp(vod_done[k][i],row->id);
    if(vod_lazy&&!loaded&&vod_size==start&&!query[0]&&ltv_fonte_ligada("xt"))vod_order[vod_size++]=-1;
    if(vod_size>start){VodRow *out=&vod_layout[vod_rows++];float scroll=out->scroll,velocity=out->velocity;*out=*row;out->start=start;out->count=vod_size-start;out->scroll=scroll;out->velocity=velocity;}
  }
}
static int vod_position(void){int id=focus>=VOD_ITEM?focus:vod_return_focus;int p=id-VOD_ITEM;return p>=0&&p<vod_size?p:0;}
static int vod_row_at(int position){for(int r=0;r<vod_rows;r++)if(position>=vod_layout[r].start&&position<vod_layout[r].start+vod_layout[r].count)return r;return 0;}
#include "guiav5_vodload.inc"
/* Indice no inventario do cartao (o Xtream preguicoso ganha uma vaga). */
static int vod_slot(int position){
  if(position<0||position>=vod_size||vod_order[position]<0)return -1;G5Item *it=vod_item(vod_order[position]);if(!it)return -1;
  if(vod_data.refs[vod_order[position]].item>=0)return vod_data.refs[vod_order[position]].item;
  G5Item copy=*it;
  if(vod_selected_slot<0||vod_selected_slot>=count){G5Item *items=realloc(inventory,(count<G5_CAP?G5_CAP:count+1)*sizeof *items);if(!items)return -1;inventory=items;vod_selected_slot=count++;}
  inventory[vod_selected_slot]=copy;return vod_selected_slot;
}
static int v21_cw_ok(int position);
static void vod_select(int position){
  if(v21_cw_ok(position))return;
  int i=vod_slot(position);if(i>=0)select_item(i);
}
/* vod_navigate movido para src/guiav5_vod21.inc. */
static float vod_chip(float x,float y,const char *icon,const char *text,int connected){
  TxtLinha line=txt_linha_corta_bruta(TXT_ILHA_SUB,text,216,218,222,255,620);float width=line.w+(icon?66:connected?56:32);
  gfx_cor((GfxRect){x,y,width,40},.5f,.141f,.149f,.173f,1);
  if(icon)gfx_icone((GfxRect){x+16,y+9,22,22},icon,.84,.85,.87,1);
  if(connected)gfx_cor((GfxRect){x+17,y+16,8,8},.5f,.36,.80,.52,1);
  txt_desenhar(line,x+(icon?48:connected?36:16),y+(40-line.h)/2);return width;
}
static const char *gv_quali(const char *nome);
/* Existing bottom margin only; metadata is confirmed, never inferred codecs. */
static float stream_footer_at(const char *name,const char *source,const char *format,int draw,float right){
  VideoInfo info={0};if(strncmp(screen,"vod-",4)&&guia_preview_no_ar())video_informacoes(&info);
  char text[280];snprintf(text,sizeof text,"%s%s%s%s%s%s%s",source&&*source?source:"",gv_quali(name)[0]?" · ":"",gv_quali(name),info.codec[0]?" · ":"",info.codec,format&&*format?" · ":"",format?format:"");
  TxtLinha line=txt_linha_corta_bruta(TXT_ILHA_APOIO,text,154,156,158,255,600);
  if(draw)txt_desenhar(line,right-line.w,1049);
  return line.w+24;
}
static float stream_footer(const char *name,const char *source,const char *format,int draw){return stream_footer_at(name,source,format,draw,1872);}
static int v21_catalogo(int search,int empty,int loading);
static void catalog(void){
  int search=!strcmp(screen,"vod-busca");
  vod_filter();nindices=vod_size;
  if(focus>=VOD_ITEM+vod_size)focus=VOD_ITEM;
  int position=vod_position(),active=vod_row_at(position);
  if(focus>=VOD_ITEM&&focus<VOD_ITEM+vod_size){vod_hero=position;vod_return_focus=focus;}
  if(vod_hero>=vod_size)vod_hero=0;
  {int loading0=(atomic_load(&busy)&&operation!=5)||!strcmp(screen,"vod-carregando"),empty0=!vod_size||!strcmp(screen,"vod-sem-catalogo")||!strcmp(screen,"vod-vazio");
   TXT_INI();int pronto=v21_catalogo(search,empty0,loading0);TXT_FIM();
   if(pronto)return;}
  int nm=0,ns=0;for(int r=0;r<vod_data.nrows;r++){
    VodRow *row=&vod_data.rows[r];if(!group_allowed(row->name)||(rules.hide_adult&&adult_group(row->name)))continue;
    if(row->kind==G5_SERIES)ns+=row->count;else nm+=row->count;
  }
  char pill[192];snprintf(pill,sizeof pill,"%s  ·  %s",draft.name[0]?draft.name:i18n("Do seu IPTV"),i18n(atomic_load(&busy)?"Carregando…":source_loaded?"Conectado":"Não configurado"));
  if(vod_size){G5Item *item=vod_item(vod_order[vod_hero]);stream_footer(item->name,draft.name[0]?draft.name:i18n("Do seu IPTV"),item->ext,1);}
  else stream_footer("",pill,"",1);
  button(803,i18n("Gerenciar fontes"),"aj_settings-2",1566,106,306,52,0);
  float sidebar_alpha=gfx_opacidade_grupo;int saved_sem=sem_foco;
  if(!vod_sidebar)sem_foco=1;gfx_opacidade_grupo*=gv_side;
  gfx_transformar(0,0,1,-360*(1-gv_side),0);
  panel(48,190,320,800);label(TXT_ILHA_NOME,i18n("Catálogo do provedor"),80,217,270,0);
  button(800,i18n("Filmes"),"aj_film",68,258,280,54,1);
  button(801,i18n("Séries"),"aj_tv-minimal-play",68,312,280,54,1);
  button(802,i18n("Buscar"),"aj_search",68,366,280,54,1);
  gfx_cor((GfxRect){68,439,280,1},0,1,1,1,.10);label(TXT_ILHA_NOME,i18n("Categorias"),80,462,270,0);
  button(805,i18n("Todas as categorias"),"aj_folders",68,502,280,54,1);
  for(int g=0;g<group_count&&g<4;g++)button(820+g,vod_category(groups[g]),"aj_folders",68,563+g*62,280,54,1);
  label(TXT_ILHA_SUB,i18n("Conteúdo adulto oculto por padrão."),80,884,270,1);
  button(806,i18n("Adicionar fonte"),"aj_plus",68,915,280,54,1);
  gfx_sem_transformar();gfx_opacidade_grupo=sidebar_alpha;sem_foco=saved_sem;
  float left=64+352*gv_side,area=1856-left,cw=186,gap=34,stride=cw+gap;
  int loading=(atomic_load(&busy)&&operation!=5)||!strcmp(screen,"vod-carregando"),empty=!vod_size||!strcmp(screen,"vod-sem-catalogo")||!strcmp(screen,"vod-vazio");
  if(empty){
    if(loading){
      float pulse=.075f+.035f*(1+sinf(SDL_GetTicks()*.004f));
      panel(left-16,190,area+16,300);
      gfx_cor((GfxRect){left+20,232,area*.48f,34},.2f,1,1,1,pulse);
      gfx_cor((GfxRect){left+20,300,area*.70f,22},.2f,1,1,1,pulse);
      label(TXT_ILHA_SUB,i18n("Carregando catálogo…"),left+20,365,area-40,1);
      for(int c=0;c<(int)(area/stride);c++){
        gfx_cor((GfxRect){left+10+c*stride,560,cw,270},.07f,1,1,1,pulse);
        gfx_cor((GfxRect){left+10+c*stride,848,cw*.8f,20},.2f,1,1,1,pulse);
      }
      return;
    }
    const char *s=vod_failed?"Falha na conexão":loading?"Carregando catálogo…":query[0]||!strcmp(screen,"vod-vazio")?"Nenhum resultado":gv_total_n>0?"Só TV ao vivo":"Esta fonte não tem catálogo VOD";
    label(TXT_HEADLINE,i18n(s),left,420,area,0);label(TXT_ILHA_CORPO,i18n("Seu provedor define o conteúdo disponível."),left,490,area,1);
    button(vod_failed?810:0,i18n(vod_failed?"Tentar novamente":query[0]?"Limpar busca":"Adicionar fonte"),vod_failed?"aj_refresh-cw":"aj_plus",left,620,500,64,0);return;
  }
  if(vod_failed)button(810,i18n("Tentar novamente"),"aj_refresh-cw",left,158,280,40,0);
  if(search)button(804,query[0]?query:i18n("Buscar canais, filmes e séries"),"aj_search",left,190,area,64,1);
  else{
    G5Item hero_copy=*vod_item(vod_order[vod_hero]);
    if(vod_info_revision==vod_revision&&vod_info_ref==vod_order[vod_hero]){
      if(vod_info.backdrop[0])snprintf(hero_copy.backdrop,sizeof hero_copy.backdrop,"%s",vod_info.backdrop);
      if(vod_info.year[0])snprintf(hero_copy.year,sizeof hero_copy.year,"%s",vod_info.year);
      if(vod_info.rating[0])snprintf(hero_copy.rating,sizeof hero_copy.rating,"%s",vod_info.rating);
      if(vod_info.genre[0])snprintf(hero_copy.genre,sizeof hero_copy.genre,"%s",vod_info.genre);
      if(vod_info.plot[0])snprintf(hero_copy.plot,sizeof hero_copy.plot,"%s",vod_info.plot);
    }
    G5Item *hero=&hero_copy;int locked=restricted(hero);GfxRect r={left-16,178,area+16,310};
    panel(r.x,r.y,r.w,r.h);
    GLuint art=!locked&&hero->backdrop[0]?tex_obter_larg(hero->backdrop,1280):0;const char *art_path=hero->backdrop;
    if(!art&&!locked&&hero->poster[0]){art=tex_obter_larg(hero->poster,320);art_path=hero->poster;if(art){GLuint blur=gfx_desfocado(art,hero->poster);if(blur)art=blur;}}
    if(art){gfx_tex_aspect_atual=tex_aspecto(art_path);gfx_card_forcar_cover_atual=1;
      gfx_card_heroi_veu_atual[0]=.045f;gfx_card_heroi_veu_atual[1]=.047f;gfx_card_heroi_veu_atual[2]=.051f;gfx_card_heroi_veu_atual[3]=.92f;
      gfx_rect(r,art,GFX_CARD,0,0,0,.08,1,1,1,1);gfx_card_heroi_veu_atual[3]=0;gfx_card_forcar_cover_atual=0;gfx_tex_aspect_atual=0;}
    gfx_veu_css_base(r,0,1.6f,.85f,.88f,.10f);
    char category[160];snprintf(category,sizeof category,"%s  /  %s",i18n(hero->kind==G5_SERIES?"Séries":"Filmes"),locked?i18n("Conteúdo bloqueado"):vod_category(hero->group));
    label(TXT_ILHA_SUB,category,left+16,201,area-48,1);
    label(TXT_V2_TIT,locked?i18n("Conteúdo bloqueado"):hero->name,left+16,241,area-64,0);
    float mx=left+16;
    if(!locked){
      if(hero->year[0])mx+=vod_chip(mx,310,NULL,hero->year,0)+10;
      if(hero->rating[0]&&strcmp(hero->rating,"0")&&strcmp(hero->rating,"0.0"))mx+=vod_chip(mx,310,"aj_star",hero->rating,0)+10;
      if(hero->genre[0])mx+=vod_chip(mx,310,NULL,hero->genre,0)+10;
      if(hero->age>=0){snprintf(pill,sizeof pill,i18n("%d+"),hero->age);vod_chip(mx,310,NULL,pill,0);}
      if(hero->plot[0])label(TXT_ILHA_CORPO,hero->plot,left+16,363,area*.73f,1);
    }
  }
  float top=search?280:514,row_h=396;
  vod_scroll=anim_mola2(&vod_scroll_v,vod_scroll,active*row_h,gv_dt,T21_SCROLL);
  GfxRecorteAnt clip=gfx_recorte_dentro(left-16,top-8,area+32,1000-top);
  for(int r=0;r<vod_rows;r++){
    VodRow *row=&vod_layout[r];float y=top+r*row_h-vod_scroll;
    if(y+row_h<top-8||y>1000)continue;
    int row_focus=r==active&&nav<0&&focus>=VOD_ITEM&&!vod_sidebar;
    /* Category headings stay quiet; focused posters carry the 2.1 surface. */
    char heading[160];
    if(!strcmp(row->id,V21_CW_ID))snprintf(heading,sizeof heading,"%s",i18n("Continuar assistindo"));
    else snprintf(heading,sizeof heading,"%s  /  %s",i18n(row->kind==G5_SERIES?"Séries":"Filmes"),vod_category(row->name));
    TxtLinha title=txt_linha_corta_bruta(TXT_HEADLINE,heading,row_focus?243:170,row_focus?242:173,row_focus?239:181,255,area-220);txt_desenhar(title,left,y);
    snprintf(pill,sizeof pill,i18n("%d títulos"),row->count);TxtLinha size=txt_linha_bruta(TXT_ILHA_SUB,pill,170,173,181,255);txt_desenhar(size,left+area-size.w,y+5);
    gfx_cor((GfxRect){left,y+43,area,1},0,1,1,1,.08f);
    int col=r==active?position-row->start:0,visible=(int)((area-20)/stride);
    float target=r==active?fmaxf(0,(col-visible+1)*stride):row->scroll;
    if(r==active)row->scroll=anim_mola2(&row->velocity,row->scroll,target,gv_dt,T21_SCROLL);
    int first=(int)(row->scroll/stride);if(first<0)first=0;
    for(int c=first;c<row->count;c++){
      float x=left+10+c*stride-row->scroll;if(x>left+area)break;
      int p=row->start+c,id=VOD_ITEM+p;
      if(vod_order[p]<0){
        float pulse=.075f+.035f*(1+sinf(SDL_GetTicks()*.004f));
        gfx_cor((GfxRect){x,y+66,cw,270},.07f,1,1,1,pulse);
        if(!vod_sidebar)reg_focus(id,x,y+58,cw,312);
        continue;
      }
      G5Item *it=vod_item(vod_order[p]);if(!it)continue;int locked=restricted(it),focused=focus==id&&nav<0&&!vod_sidebar&&!sem_foco;
      int slot=0;while(slot<64&&vod_focus_ids[slot]!=id)slot++;
      if(slot==64){slot=vod_focus_next++%64;vod_focus_ids[slot]=id;vod_focus[slot]=0;}
      float f=vod_focus[slot]=anim_mola(vod_focus[slot],focused?1:0,gv_dt,T21_FOCO);
      GfxRect base={x,y+66,cw,270},poster=base;
      float growth=(T21_POSTER_SCALE-1)*f;poster=(GfxRect){base.x-base.w*growth/2,base.y-base.h*growth/2,base.w*(1+growth),base.h*(1+growth)};
      poster.y-=T21_POSTER_LIFT*f;
      if(f>.001f)gfx_rect((GfxRect){poster.x-22,poster.y-10,poster.w+44,poster.h+42},0,GFX_SOMBRA,f,0,0,.12f,0,0,0,.55f);
      GLuint tex=!locked&&it->poster[0]?tex_obter_larg(it->poster,cw):0;
      if(tex){gfx_tex_aspect_atual=tex_aspecto(it->poster);gfx_rect(poster,tex,GFX_CARD,0,0,0,.07f,1,1,1,1);gfx_tex_aspect_atual=0;}
      else{gfx_cor(poster,.07f,.12f,.13f,.15f,1);gfx_icone((GfxRect){poster.x+poster.w/2-24,poster.y+poster.h/2-24,48,48},locked?"aj_lock":it->kind==G5_SERIES?"aj_tv-minimal-play":"aj_film",.6f,.62f,.66f,1);}
      if(focused){plrui_linha_foco((GfxRect){x-8,y+338,cw+16,34},14,1);foco_visto=1;}
      label(TXT_W20_24B,locked?i18n("Conteúdo bloqueado"):it->name,x,y+343,cw,!focused);
      ponteiro_alvo(x,y+58,cw,312,point_focus,point_activate,id,0);
      if(!vod_sidebar)reg_focus(id,x,y+58,cw,312);
    }
  }
  gfx_recorte_voltar(clip);
  /* Animated scrolling may leave the destination offscreen for a few frames;
   * retain its focus while the row catches up. */
  if(!vod_sidebar&&focus>=VOD_ITEM&&focus<VOD_ITEM+vod_size){int seen=0;for(int i=0;i<num_focus;i++)seen|=next_focus[i]==focus;if(!seen)reg_focus(focus,left,top, cw,270);}
  control_count=vod_size;
}
static void v21_filme_pagina(void);
static void title_screen(void){
  if(!(episodes_mode&&series_catalog)&&(selected<0||selected>=count)){go("vod-vazio");return;}
  G5Item *it=episodes_mode&&series_catalog?&series_catalog[parent_series]:&inventory[selected];if(restricted(it)){locked_item=*it;go("parental-canal-bloqueado");return;}
  /* Pagina de serie do palco aberto (Fluxo 05 V-06..V-09, guiav5_vod21.inc). */
  if(it->kind==G5_SERIES){TXT_INI();v21_serie_pagina();TXT_FIM();return;}
  /* Ficha do filme: a mesma pagina da serie, com o filme na linha de episodio. */
  TXT_INI();v21_filme_pagina();TXT_FIM();
}
static void parental_screen(void){
  if(!strcmp(screen,"parental-lista")){
    panel(100,128,1720,848);label(TXT_TITULO2,i18n(rules_mode?"Canais ao vivo":"Categorias"),142,170,1450,0);
    static int begin;if(focus>=0&&focus<900)begin=focus/8*8;
    if(!rules_mode&&begin>=group_count)begin=0;
    if(rules_mode){for(int i=begin;i<begin+8;i++){const char *id,*name,*logo,*group,*base;if(!guia_canal_regra_campos(i,&id,&name,&logo,&group,&base))continue;
      int on=!strcmp(rules.blocked_channel,id);for(int j=0;j<rules.channel_count;j++)on|=!strcmp(rules.blocked_channels[j],id);
      toggle(i,name,on,142,270+(i-begin)*70,1620);
    }}else for(int i=begin;i<group_count&&i<begin+8;i++){int on=!strcmp(rules.blocked_group,groups[i]);for(int j=0;j<rules.group_count;j++)on|=!strcmp(rules.blocked_groups[j],groups[i]);toggle(i,group_label(groups[i]),on,142,270+(i-begin)*70,1620);}
    button(900,i18n("Voltar"),"pl_chevron-left",142,884,280,60,0);return;
  }
  if(!strcmp(screen,"parental-canal-bloqueado")){
    panel(48,128,1824,848);
    if(g5p_ativo())g5p_nicho((GfxRect){100,270,720,440});else panel(100,270,720,440);
    gfx_icone((GfxRect){g5p_ativo()?415:410,390,90,90},"aj_lock",.7,.7,.7,1);
    if(g5p_ativo())g5p_meio(i18n("Prévia bloqueada"),460,535,660);else label(TXT_HEADLINE,i18n("Prévia bloqueada"),250,535,600,0);
    txt_bloco(TXT_V2_A3TIT,i18n("Este conteúdo precisa do PIN do perfil."),243,242,239,900,292,880,60,1,2);
    label(TXT_ILHA_CORPO,i18n("Imagem, áudio e detalhes ficam ocultos."),900,440,850,1);
    button(0,i18n("Digitar PIN do perfil"),"aj_lock",900,550,780,72,0);button(1,i18n("Escolher outro canal"),"pl_chevron-left",900,650,780,72,0);
    button(2,i18n("Controle parental"),"aj_shield-check",900,750,780,72,0);return;
  }
  label(TXT_ILHA_CORPO,i18n("GUIA TV / REGRAS DO PERFIL"),100,150,1700,1);label(TXT_TITULO2,i18n("Assista com tranquilidade."),100,194,1700,0);
  panel(100,276,390,740);panel(522,276,1298,740);
  label(TXT_HEADLINE,i18n("Proteger este perfil"),132,310,330,0);
  button(90,i18n("Controle parental"),"aj_shield-check",132,358,326,62,1);
  button(91,i18n("Canais ao vivo"),"aj_tv-minimal-play",132,428,326,62,1);
  button(92,i18n("Categorias"),"aj_film",132,498,326,62,1);
  button(93,i18n("Perfil infantil"),"aj_shield-check",132,568,326,62,1);
  gfx_cor((GfxRect){132,652,326,1},0,1,1,1,.13);
  g5p_bloco(i18n("Use o mesmo PIN do perfil."),132,678,326,34,3);
  const char *rows[]={"Ocultar conteúdo adulto","Bloquear canal em foco","Bloquear categoria em foco","Classificação indicativa","Pedir PIN sem classificação","Ocultar completamente","Perfil infantil","Desbloqueio temporário"};
  for(int i=0;i<8;i++){
    int on=i==0?rules.hide_adult:i==1?(rules.blocked_channel[0]!=0||rules.channel_count):i==2?(rules.blocked_group[0]!=0||rules.group_count):i==4?rules.ask_unrated:i==5?rules.hide_locked:i==6?rules.kids:0;
    float y=308+i*82;button(i,i18n(rows[i]),i==0?"aj_eye-off":i==1?"aj_tv-minimal-play":i==2?"aj_folders":i==7?"aj_clock":"aj_shield-check",554,y,1234,78,1);
    const char *state=i==1||i==2?"Editar":i==3?NULL:i==7?NULL:on?"Ativado":"Desativado";char value[80];
    if(i==3){snprintf(value,sizeof value,"%d+",rules.max_age);state=value;}
    if(i==7){snprintf(value,sizeof value,i18n("%d horas"),lease_seconds/3600);state=value;}
    label(TXT_ILHA_CORPO,i18n(state),1530,y+26,225,1);gfx_cor((GfxRect){554,y+81,1234,1},0,1,1,1,.12);
  }
}
static void kids_screen(void){
  panel(48,128,1824,310);label(TXT_ILHA_SUB,i18n("Perfil infantil"),98,174,1600,1);label(TXT_TITULO2,i18n("Um mundo de favoritos."),98,232,1600,0);
  label(TXT_ILHA_CORPO,i18n("Somente canais e títulos permitidos."),98,324,1600,1);filter(-1);
  int n=0;for(int i=0;i<nindices&&n<6;i++){G5Item *it=&inventory[indices[i]];if(restricted(it))continue;button(n,it->name,"aj_tv-minimal-play",48+(n%3)*614,500+(n/3)*150,580,120,1);indices[n++]=indices[i];}
  button(800,i18n("Controle parental"),"aj_lock",48,880,500,64,0);
}
static GfxRect gv_preview_rect(void);
/* Multiview extraido para src/guiav5_multiview.inc. */
/* Modals over their page (PIN, temporary unlock, multiview picker/limits). */
static void modal_draw(const char *s){
  if(!strcmp(s,"parental-pin")){
    float veu_a=(float)f05_ilha_veu_alfa_atual(&gd_ilha_est);
    gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_65),GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_65)*veu_a);
    {TXT_INI();gd_pin_folha();TXT_FIM();}
    return;
  }
  if(!strcmp(s,"parental-desbloqueio")&&g5p_ativo()){TXT_INI();pr_tempo();TXT_FIM();return;}
  if(!strcmp(s,"parental-desbloqueio")){
    modal(530,260,860,580);
    label(TXT_HEADLINE,i18n("Desbloqueio temporário"),586,320,750,0);label(TXT_ILHA_CORPO,i18n("Regras voltam ao trocar de perfil."),586,400,750,1);
    char time[64];snprintf(time,sizeof time,i18n("%d horas"),lease_seconds/3600);button(10,time,"aj_clock",586,500,740,64,0);button(11,i18n("Continuar com PIN"),"aj_lock",586,650,740,64,0);
  }
  {TXT_INI();mv_modal_draw(s);TXT_FIM();}
}
/* The page a modal sits on, drawn still under the veil. PIN never shows a
 * protected page behind it. */
static const char *modal_pagina(void){
  if(!strncmp(screen,"multiview-",10))return mode==4?"multiview-4":mode==3?"multiview-3":"multiview-2";
  if(!strcmp(screen,"parental-desbloqueio"))return "parental-ajustes";
  if(!strcmp(screen,"parental-pin")&&(!strcmp(previous,"parental-canal-bloqueado")||!strcmp(previous,"setup-categorias")||!strcmp(previous,"fontes-gerenciar")))return previous;
  return NULL;
}
/* Guia TV v5: tela principal (definicoes adiante neste arquivo). */
static int gv_is(const char *s);
static void gv_screen(void);
static int gv_event(SDL_Keycode k,int repeat);
static int gv_activate(void);
static void gv_tick(void);
static void gs_tick(void);
static void page_draw(void){
  if(en_ativo()){TXT_INI();en_tela();TXT_FIM();}
  else if(pr_pagina()){TXT_INI();pr_tela();TXT_FIM();}
  else if(fn_pagina()){TXT_INI();fn_tela();TXT_FIM();}
  else if(!strcmp(screen,"setup-celular-tv")||(!strcmp(screen,"setup-pronto")&&phone_stage==3))phone_screen();
  else if(!strncmp(screen,"setup-",6))wizard();
  else if(!strcmp(screen,"fontes-gerenciar"))sources_screen();
  else if(!strcmp(screen,"vod-titulo")||!strcmp(screen,"vod-serie-temporadas"))title_screen();
  else if(!strcmp(screen,"vod-kids")){TXT_INI();v21k_tela();TXT_FIM();}
  else if(!strncmp(screen,"vod-",4))catalog();
  else if(!strcmp(screen,"parental-perfil-infantil"))kids_screen();
  else if(!strncmp(screen,"parental-",9))parental_screen();
  else if(!strncmp(screen,"multiview-",10)){TXT_INI();multiview_screen();TXT_FIM();}
}
static void g5_fundo(void){
  if(gv_is(screen)&&guia_overlay_transparente())
    gfx_cor((GfxRect){0,0,1920,1080},0,.027f,.035f,.051f,.66f);
  else if(en_ativo())en_fundo();
  else
    gfx_cor((GfxRect){0,0,1920,1080},0,G5_FUNDO_RGB,1);
}
/* Fontes, configuracao e controle dos pais: paginas simples fora do Guia. */
static int g5_comum(const char *s){return s[0]&&!gv_is(s)&&!modal_tela(s)&&strncmp(s,"vod-",4)&&strncmp(s,"multiview-",10);}
static void g5_volta_topo(void){g5_fundo();top();}
static void gv_como(const char *nome,void (*f)(void));
static void gv_saindo(const char *nome,void (*f)(void),float ms);
/* De volta ao Guia a pagina velha sai por cima dele: o conteudo some em 80 ms e
 * o fundo e o cabecalho descobrem o Guia logo atras. */
static void g5_volta_desenhar(float dt){
  if(g5_volta_ms>=160)return;
  g5_volta_ms+=dt*1000;
  float og=gfx_opacidade_grupo,b=1-anim_suave((g5_volta_ms-40)/120);
  if(b<=0)return;
  int sf=sem_foco,sp=gd_sem_ponteiro;
  sem_foco=1;gd_sem_ponteiro=1;gfx_opacidade_grupo=og*b;gv_como(g5_volta,g5_volta_topo);
  gfx_opacidade_grupo=og;sem_foco=sf;gd_sem_ponteiro=sp;
  gv_saindo(g5_volta,page_draw,g5_volta_ms);
}
int g5ui_draw(void){
  if(!screen[0])return 0;
  g5_quadro_seq++;
  /* No Guia, gd_video cobre a tela inteira sem mistura: pintar antes era uma
   * camada cheia perdida (LT-18). */
  if(!gv_is(screen))g5_fundo();
  control_count=0;num_focus=0;foco_visto=0;
  /* New screen rises in; a modal grows over its page and, closed, shrinks and
   * fades out over the page it returns to. Same T21 ramps as the guide. */
  static char ult[48];static Uint32 ult_ms;Uint32 ms=SDL_GetTicks();
  float dt=ult_ms&&ms>ult_ms?fminf((float)(ms-ult_ms)/1000.0f,.05f):0;
  int seguida=ult_ms&&ms-ult_ms<250;ult_ms=ms;   /* reaberta depois de fechada nao tem de onde sair */
  if(strcmp(ult,screen)){
    v21_vm5_trocou(ult,screen);
    if(modal_tela(screen))modal_t=0;else if(!modal_tela(ult)&&!v21_vm7_par(ult,screen)&&strcmp(screen,"vod-kids")&&!v21_vm5_ida()&&(strncmp(ult,"multiview-",10)||strncmp(screen,"multiview-",10))){
      page_t=0;g5_sai_ms=1e3f;
      if(!strncmp(ult,"setup-",6)&&en_ativo())page_t=1;   /* T35: entre os passos so o conteudo troca */
      if(!seguida);
      else if(g5_comum(ult)&&gv_is(screen)){g5_volta_ms=0;snprintf(g5_volta,sizeof g5_volta,"%s",ult);}
      else if(gv_is(ult)?(gv_overlay_nome(ult)||!strcmp(ult,gv_pag_ult))&&gv_pag_fantasma(gv_pag_ult)&&!gv_is(screen):g5_comum(ult)?g5_comum(screen)&&page_t<1:!strncmp(ult,"multiview-",10)&&gv_is(screen)){
        g5_sai_ms=0;snprintf(g5_sai,sizeof g5_sai,"%s",ult);
      }
    }   /* V-21: a entrada e a do VM15; a da aba, a do VM5; entre 2, 1 + 2 e 2 x 2 so as caixas andam (T8) */
    if(modal_tela(ult)&&!modal_tela(screen)){snprintf(modal_sai,sizeof modal_sai,"%s",ult);modal_sai_t=1;}
    snprintf(ult,sizeof ult,"%s",screen);
  }
  anim_borda_passo(&gv_borda_x,dt,0);gv_edge_x=gv_borda_x.x;
  anim_borda_passo(&gv_borda_y,dt,0);gv_edge_y=gv_borda_y.x;
  modal_t=t21_entrada(modal_t,dt,1);page_t=g5_passo(page_t,dt);modal_sai_t=t21_entrada(modal_sai_t,dt,0);
  v21_vm5_passo();
  {int guia_ilha_ativa=gv_is(screen)&&(gv_overlay()||(gv_sai_t>0&&gv_sai[0]&&gv_ilha_nome(gv_sai)));
   /* O PIN fechou sobre uma folha do Guia, que reabre a mesma ilha: ela nao
    * termina de recolher, e o PIN ficava pintado por cima para sempre. */
   if(guia_ilha_ativa&&strcmp(screen,"parental-pin")&&!strcmp(modal_sai,"parental-pin")){modal_sai[0]=0;modal_sai_t=0;}
   /* Da folha para uma pagina comum ninguem recolhe a ilha: sem isto o relogio nao volta. */
   if(!gv_is(screen)&&!modal_tela(screen)&&strcmp(modal_sai,"parental-pin")&&gd_ilha_est.ativa){gd_ilha_est.ativa=0;gd_ilha_est.abrindo=0;gd_ilha_sync_est();}
   if(!strcmp(screen,"parental-pin")||(!strcmp(modal_sai,"parental-pin")&&gd_ilha_est.ativa&&!guia_ilha_ativa)){
     if(!strcmp(screen,"parental-pin")&&!gd_ilha_est.ativa)f05_ilha_iniciar_abrir(&gd_ilha_est,gv_reduzir_movimento());
     f05_ilha_avancar(&gd_ilha_est,(double)dt*1000.0);
     gd_ilha_sync_est();
     if(!strcmp(modal_sai,"parental-pin")&&!gd_ilha_est.ativa){modal_sai[0]=0;modal_sai_t=0;}
   }}
  if(gv_is(screen)){gd_faixa_quadro=1;gv_screen();gd_faixa_quadro=0;g5_volta_desenhar(dt);}
  else{
    gv_dt=dt;
    if(!strncmp(screen,"vod-",4))v21_lado_passo(dt);
    else gv_side=anim_mola2(&gv_side_v,gv_side,(vod_sidebar||gv_side_open)?1:0,dt,T21_SCROLL);
    int vm5=v21_vm5_ida();
    float og=gfx_opacidade_grupo,pa=vm5?v21_vm5_entra():g5_entra(page_t,g5_sai_ms<1e3f);
    char cur[48];snprintf(cur,sizeof cur,"%s",screen);
    int md=modal_tela(cur);
    /* VM5 ida: o fundo do Guia fica sob a cena que entra; o heroi e a dock
     * da Grade saem por cima dela, sob o conteudo do VOD. */
    if(vm5){v21_vm5_cena_a=v21_vm5_cena();if(v21_vm5_cena_a<1)v21_vm5_fantasma(v21_vm5_guia_video,1);}
    g5_sai_desenhar(dt,gv_is(g5_sai)?g5_sai_guia:page_draw);
    if(!strncmp(cur,"multiview-",10));   /* fundo e barra proprios (M-01..M-06) */
    else if(md){
      int sem0=sem_foco,ptr0=gd_sem_ponteiro,cf0=gd_cab_fundo;
      sem_foco=1;gd_sem_ponteiro=1;if(!strcmp(cur,"parental-pin"))gd_cab_fundo=1;
      top();
      gd_cab_fundo=cf0;gd_sem_ponteiro=ptr0;sem_foco=sem0;
    }else top();
    v21_vm5_cena_a=1;
    if(vm5)v21_vm5_fantasma(v21_vm5_guia_conteudo,v21_vm5_sai());
    gfx_opacidade_grupo=og*pa;
    if(page_t<1&&!vm5)gfx_transformar(960,540,1,0,g5_sobe(page_t));
    const char *pg=md?modal_pagina():cur;
    if(pg){
      if(md){snprintf(screen,sizeof screen,"%s",pg);sem_foco=1;gd_sem_ponteiro=1;}
      page_draw();
      if(md){snprintf(screen,sizeof screen,"%s",cur);sem_foco=0;gd_sem_ponteiro=0;}
    }
    gfx_sem_transformar();gfx_opacidade_grupo=og;
    if(!strncmp(screen,"fontes-",7)&&gv_side>.001f){gv_snapshot();gd_lado();}
    if(md){ponteiro_camada();modal_draw(cur);gfx_sem_transformar();gfx_opacidade_grupo=og;}
    /* One visible focus: a focus id not drawn on this screen goes to the first control. */
    if(nav<0&&num_focus){int ok=0;for(int i=0;i<num_focus;i++)ok|=next_focus[i]==focus;if(!ok)focus=next_focus[0];}
  }
  if(!strncmp(screen,"vod-",4)){TXT_INI();v21_fontes_fundo();TXT_FIM();}
  int pin_saindo=!strcmp(modal_sai,"parental-pin")&&gd_ilha_est.ativa&&strcmp(screen,"parental-pin");
  if((pin_saindo||(modal_sai_t>0&&modal_sai[0]&&strcmp(modal_sai,"parental-pin")))&&!modal_tela(screen)){
    float og=gfx_opacidade_grupo;sem_foco=1;gd_sem_ponteiro=1;gv_ff_camada=modal_sai;gv_ff_parado=1;
    modal_draw(modal_sai);gv_ff_camada=NULL;gv_ff_parado=0;gd_sem_ponteiro=0;sem_foco=0;
    gfx_sem_transformar();gfx_opacidade_grupo=og;
  }
  if(edit>=0||edit_saida)teclado_desenhar(SDL_GetTicks());   /* input() */
  return 1;
}
/* Minha noite (minhanoite.h): the personal channel chip; guia.c relays it. */
static int minha_noite_pedida;
int g5ui_pediu_minha_noite(void){int p=minha_noite_pedida;minha_noite_pedida=0;return p;}
/* «Contas, esportes e mais opcoes»: a pagina da TV ao vivo nos Ajustes. */
static int ajustes_tv_pedido;
int g5ui_pediu_ajustes_tv(void){int p=ajustes_tv_pedido;ajustes_tv_pedido=0;return p;}
static int livetv_diag_pedida;static char livetv_diag_canal[128];
int g5ui_livetv_diag_requested(char *canal,size_t n){
  int p=livetv_diag_pedida;livetv_diag_pedida=0;
  if(p&&canal&&n){snprintf(canal,n,"%s",livetv_diag_canal);livetv_diag_canal[0]=0;}
  return p;
}
static void activate(int id){
  if(id==1107){minha_noite_pedida=1;return;}
  if(id==1106){g5ui_open("multiview-2");return;}
  if(id>=1100&&id<=1105){   /* guide top bar: Grade, Cartoes, Esportes, Filmes e series, Buscar, Opcoes */
    int n=id-1100;nav=-1;
    /* VM5: o foco fica na aba «Filmes e séries»; ↓ entra no 1o cartao. */
    if(gv_is(screen)){if(n==3){g5ui_open("vod-filmes");if(strcmp(screen,"vod-kids")){nav=3;vod_return_focus=VOD_ITEM;}}else if(n==5){sources_options=0;gv_go("opcoes");focus=5120;}else if(n==4){query[0]=0;gv_go("busca-tv");focus=5150;}else{gv_zone=5;focus=id;gv_go(n==0?"grade":n==1?"cartoes":"esportes-ligas");}return;}
    v21_restaurar_catalogo();
    if(n==3){g5ui_open("vod-filmes");return;}
    if(n==5){sources_options=0;if(!strcmp(screen,"fontes-gerenciar"))gv_go("ajustes");else{gv_saida[0]=0;gv_voltar();gv_go("ajustes");}return;}
    gv_saida[0]=0;if(n<3)snprintf(gv_pagina,sizeof gv_pagina,"%s",n==0?"grade":n==1?"cartoes":"esportes-ligas");
    gv_voltar();if(n>=4)gv_go(n==4?"busca":"ajustes");else{gv_zone=5;focus=id;}return;}
  if(gv_is(screen)){focus=id;gv_activate();return;}
  if(!strcmp(screen,"vod-kids")){v21k_ativar(id);return;}
  if(fn_ativar(id))return;
  if(!strcmp(screen,"fontes-gerenciar")&&sources_activate(id))return;
  if(atomic_load(&busy)){snprintf(message,sizeof message,"%s",i18n("Aguarde…"));return;}
  if(!strcmp(screen,"setup-tipo")){
    if(id==4){pg_tras();return;}if(id==2){go("setup-arquivo");return;}if(id==3){phone();return;}
    use_saved=0;draft.type=id;draft.live=draft.movies=draft.series=draft.epg=1;go("setup-credenciais");return;
  }
  if(!strcmp(screen,"setup-arquivo")){if(id==0)phone();else{draft.type=1;go("setup-credenciais");}return;}
  if(!strcmp(screen,"setup-celular-tv")){if(id==4){celular_fechar();go("setup-credenciais");}else if(id==5)phone();return;}
  if(!strcmp(screen,"setup-credenciais")){
    if(en_ativo()&&id>=100&&id<147){en_tecla(id);return;}
    if(id>=100&&id<100+CRED_TECLAS){
      if(id==100+CRED_CAIXA){credential_caixa=!credential_caixa;return;}
      char *value=credential_field==6?draft.name:credential_field==1?draft.user:credential_field==2?draft.password:draft.type?draft.playlist:draft.server;
      size_t cap=credential_field==6?sizeof draft.name:credential_field==1?sizeof draft.user:credential_field==2?sizeof draft.password:draft.type?sizeof draft.playlist:sizeof draft.server;
      size_t n=strlen(value);
      if(id==100+CRED_APAGA){int fim=-1;busca_apagar_antes(value,n,&fim);}else if(n+1<cap){value[n]=cred_tecla(id-100);value[n+1]=0;}use_saved=0;return;
    }
    if(id==5){pg_tras();return;}
    /* Na TV as teclas ja estao na folha: OK no campo leva o foco a elas, e nunca
     * abre um segundo teclado por cima do primeiro. */
    if(en_ativo()&&(id==6||(id>=0&&id<3))){credential_field=id;credential_caixa=en_simbolos=0;focus=EN_TECLA_INI;return;}
    if(en_ativo()&&id==3&&!en_pode_testar())return;
    if(id==6){credential_field=6;credential_caixa=0;input(6,"Nome",draft.name,0);return;}
    if(id==4){phone();return;}if(id==3){
      if(draft.type==0&&!g5_http_url(draft.server)){snprintf(message,sizeof message,"%s",i18n("Endereço inválido"));return;}
      if(draft.type==0&&(!draft.user[0]||!draft.password[0])){snprintf(message,sizeof message,"%s",i18n("Preencha usuário e senha"));return;}
      go("setup-teste");test_ok=0;start(1);return;}
    credential_field=id;credential_caixa=0;
    if(draft.type==0)input(id,id==0?"Servidor":id==1?"Usuário":"Senha",id==0?draft.server:id==1?draft.user:draft.password,id==2);
    else input(3,"URL da lista M3U",draft.playlist,0);return;
  }
  if(!strcmp(screen,"setup-teste")){if(id==1)go("setup-credenciais");else if(test_ok)go("setup-importar");else start(1);return;}
  if(!strcmp(screen,"setup-importar")){
    if(id==0)draft.live=!draft.live;else if(id==1)draft.movies=!draft.movies;else if(id==2)draft.series=!draft.series;else if(id==3)draft.epg=!draft.epg;
    else{if(!draft.live&&!draft.movies&&!draft.series){snprintf(message,sizeof message,"%s",i18n("Selecione pelo menos uma opção"));return;}
      go("setup-categorias");if(draft.type==0){action[0]=0;start(2);}else build_groups();}return;
  }
  if(!strcmp(screen,"setup-categorias")){
    if(id==0)input(5,"Buscar categorias",query,0);
    else if(id==1)for(int i=0;i<group_count;i++)group_on[i]=!adult_group(groups[i]);
    else if(id==2+group_count){want_pin(2);}
    else if(id==3+group_count)go("setup-epg");
    else if(id>=2&&id<2+group_count){if(adult_group(groups[id-2]))want_pin(2);else group_on[id-2]=!group_on[id-2];}
    return;
  }
  if(!strcmp(screen,"setup-epg")){if(id==0)draft.epg=!draft.epg;else if(id==1)input(4,"URL XMLTV",draft.xmltv,0);else{persist();if(save_failed)snprintf(message,sizeof message,"%s",i18n("Não foi possível salvar a lista"));else go("setup-pronto");}return;}
  if(!strcmp(screen,"setup-pronto")){if(id==0)gv_voltar();else if(id==1)go("vod-filmes");else{pg_n=0;go("fontes-gerenciar");}return;}
  if(!strcmp(screen,"parental-pin")){
    size_t n=strlen(pin_value);
    if(id>=20&&id<=31){if(id==29)erase(pin_value,sizeof pin_value);else if(id==31){if(n)pin_value[n-1]=0;}else if(n<4){pin_value[n]=(char)('0'+(id==30?0:id-19));pin_value[n+1]=0;}return;}
    if(id==0){if(n==4)start(3);return;}
    if(id==1){erase(pin_value,sizeof pin_value);   /* up one level: the screen that asked */
      if(pg_n)pg_voltar();else if(previous[0]&&!gv_is(previous))go(previous);else gv_voltar();return;}
    if(id==3)lease_seconds=lease_seconds==3600?7200:lease_seconds==7200?14400:3600;return;
  }
  if(pr_ativar(id))return;
  if(!strcmp(screen,"parental-canal-bloqueado")){
    if(id==0)want_pin(0);else if(id==1)pg_tras();else if(id==3)lease_seconds=lease_seconds==3600?7200:lease_seconds==7200?14400:3600;else want_pin(1);return;
  }
  if(!strcmp(screen,"parental-desbloqueio")){
    if(id==10)lease_seconds=lease_seconds==3600?7200:lease_seconds==7200?14400:3600;else if(id==11)want_pin(0);return;
  }
  if(!strcmp(screen,"parental-lista")){
    if(id==900){pg_tras();return;}
    if(rules_mode){const char *channel_id,*name,*logo,*group,*base;
      if(!guia_canal_regra_campos(id,&channel_id,&name,&logo,&group,&base))return;
      int i;for(i=0;i<rules.channel_count;i++)if(!strcmp(rules.blocked_channels[i],channel_id))break;
      if(i<rules.channel_count){memmove(rules.blocked_channels[i],rules.blocked_channels[i+1],(rules.channel_count-i-1)*sizeof rules.blocked_channels[0]);rules.channel_count--;}
      else if(i<G5_RULES_MAX)snprintf(rules.blocked_channels[rules.channel_count++],80,"%s",channel_id);
      if(!strcmp(rules.blocked_channel,channel_id))rules.blocked_channel[0]=0;
    }else if(id>=0&&id<group_count){int i;for(i=0;i<rules.group_count;i++)if(!strcmp(rules.blocked_groups[i],groups[id]))break;
      if(i<rules.group_count){memmove(rules.blocked_groups[i],rules.blocked_groups[i+1],(rules.group_count-i-1)*sizeof rules.blocked_groups[0]);rules.group_count--;}
      else if(i<G5_RULES_MAX)snprintf(rules.blocked_groups[rules.group_count++],64,"%s",groups[id]);
      if(!strcmp(rules.blocked_group,groups[id]))rules.blocked_group[0]=0;
    }save_rules();return;
  }
  if(!strcmp(screen,"parental-ajustes")){
    if(id==90)return;
    if(id==91||id==92){rules_mode=id==91;go("parental-lista");return;}
    if(id==93)id=6;
    if(id==0)rules.hide_adult=!rules.hide_adult;
    else if(id==1||id==2){rules_mode=id==1;go("parental-lista");return;}
    else if(id==3)rules.max_age=rules.max_age>=18?10:rules.max_age+2;
    else if(id==4)rules.ask_unrated=!rules.ask_unrated;else if(id==5)rules.hide_locked=!rules.hide_locked;
    else if(id==6){rules.kids=!rules.kids;if(rules.kids){rules.hide_adult=rules.hide_locked=rules.ask_unrated=1;rules.max_age=10;erase(&lease,sizeof lease);go("parental-perfil-infantil");}}
    else if(id==7)go("parental-desbloqueio");save_rules();return;
  }
  if(!strcmp(screen,"parental-perfil-infantil")){if(id==800)want_pin(1);else if(id>=0&&id<nindices)select_item(indices[id]);return;}
  if(v21_activate(id))return;
  if(mv_activate(id))return;
}
static int g5ui_event_inner(const SDL_Event *e){
  if(!screen[0])return 0;
  if(e->type==SDL_KEYUP){
    if(mv_event_keyup(e->key.keysym.sym))return 1;
    if(gv_is(screen)||(gv_side_open&&!modal_tela(screen))){gv_tecla_solta(e->key.keysym.sym);return 1;}
    return 1;
  }
  if(e->type!=SDL_KEYDOWN)return 1;
  SDL_Keycode k=e->key.keysym.sym;
  int rep=e->key.repeat;
  if(gv_arrow(k))gd_segurar(k==SDLK_UP||k==SDLK_DOWN,!rep?0:k==SDLK_UP||k==SDLK_LEFT?-1:1);
  /* Camada 1 (frente): confirmacao / PIN tem prioridade estrita sobre lateral e conteudo. */
  if(!strcmp(screen,"parental-pin")||!strcmp(screen,"parental-desbloqueio")){
    if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){
      if(rep)return 1;
      gv_consumir_keyup=k;if(gv_ok_pressionado)gv_ok_solta_consumir=1;
      if(!strcmp(screen,"parental-pin"))activate(1);else pg_tras();
      return 1;
    }
    if(!strcmp(screen,"parental-pin")&&k>=SDLK_0&&k<=SDLK_9){
      if(rep)return 1;
      activate(k==SDLK_0?30:19+(int)(k-SDLK_0));return 1;
    }
    if(gv_arrow(k)){
      if(!strcmp(screen,"parental-pin")&&focus>=20&&focus<=31){
        int col=(focus-20)%3;
        if(k==SDLK_LEFT){if(col>0)focus--;}
        else if(k==SDLK_RIGHT){if(col<2)focus++;}
        else if(k==SDLK_UP){focus=focus>=23?focus-3:3;}
        else if(k==SDLK_DOWN){focus=focus<=28?focus+3:0;}
        return 1;
      }
      nav_spatial(k);return 1;
    }
    if((k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!rep&&focus>=0){
      if(!strcmp(screen,"parental-pin")&&(focus==0||focus==1)){
        gv_consumir_keyup=k;if(gv_ok_pressionado)gv_ok_solta_consumir=1;
      }
      activate(focus);
    }
    return 1;
  }
  if(mv_event_keydown(k,rep))return 1;
  if(gv_is(screen)||(gv_side_open&&!modal_tela(screen)))return gv_event(k,rep);
  if(gv_arrow(k)&&fn_seta(k))return 1;
  if(!strcmp(screen,"fontes-gerenciar")&&gv_arrow(k)&&nav<0){
    if(focus>=100&&focus<116&&(k==SDLK_UP||k==SDLK_DOWN)){
      int row=(focus-100)/4,col=(focus-100)%4,d=k==SDLK_DOWN?1:-1;GuiaFonteSaude source;
      if(row+d<0&&sources_offset){sources_offset-=4;sources_key[0]=0;focus=112+col;return 1;}
      if(row+d==4&&guia_fonte_saude(sources_offset+4,&source)){sources_offset+=4;sources_key[0]=0;focus=100+col;return 1;}
    }
    sources_key[0]=0;if(!nav_spatial(k)&&k==SDLK_UP)nav=0;return 1;
  }
  if(!strncmp(screen,"vod-",4)&&v21_event(k,rep))return 1;
  if(k==SDLK_BACKSPACE&&en_digitando()&&en_apagar())return 1;
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){
    if(rep)return 1;
    gv_consumir_keyup=k;if(gv_ok_pressionado)gv_ok_solta_consumir=1;
    if(!strcmp(screen,"setup-celular-tv"))celular_fechar();
    /* modals and detail pages close to the page under them, like their buttons */
    pg_tras();return 1;
  }
  int md=modal_tela(screen);   /* a modal keeps the D-pad inside it */
  if(k==SDLK_TAB){if(!rep&&!md&&!en_ativo()&&!pr_sem_abas()&&!fn_pagina())nav=nav<0?0:-1;return 1;}
  if(nav>=0){
    /* Cabecalho 1100..1103: setas movem apenas candidato; OK confirma; Baixo cancela. */
    if(k==SDLK_LEFT&&nav>0)nav--;
    else if(k==SDLK_RIGHT&&nav<3)nav++;
    else if(k==SDLK_DOWN)nav=-1;
    else if((k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!rep)activate(1100+nav);
    return 1;
  }
  /* Multiview: every control (slots, layout chips, global chips, picker rows)
   * registers its rect while drawing; the arrows follow the spatial map. */
  if(gv_arrow(k)&&mv_event_arrow(k))return 1;
  if(gv_arrow(k)&&pr_seta(k))return 1;
  if(gv_arrow(k)&&en_digitando()){en_nav(k);return 1;}
  if(k==SDLK_UP||k==SDLK_DOWN||k==SDLK_LEFT||k==SDLK_RIGHT){
    /* Paged lists: Up/Down walk the whole list and the page follows. */
    if(k==SDLK_UP||k==SDLK_DOWN){
      int d=k==SDLK_DOWN?1:-1;
      if(!strcmp(screen,"parental-lista")&&focus>=0&&focus<900){
        int t=focus+d,ok=t>=0&&(rules_mode?guia_canal_regra_campos(t,NULL,NULL,NULL,NULL,NULL):t<group_count);
        if(ok){focus=t;return 1;}
      }

      if(!strcmp(screen,"setup-categorias")&&focus>=2&&focus<2+group_count){
        int vis[G5_GROUPS],nv=cat_vis(vis),p=0;for(int j=0;j<nv;j++)if(vis[j]==focus-2)p=j;
        int col=en_ativo()?1:2,t=p+col*d;if(d>0&&t>=nv&&(p/2+1)*2<nv)t=nv-1;
        if(t>=0&&t<nv){focus=2+vis[t];return 1;}
      }
    }
    if(!nav_spatial(k)&&k==SDLK_UP&&!md&&!en_ativo())nav=0;
    return 1;
  }
  if((k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!rep&&focus>=0){
    if(!en_ativo())activate(focus);
    else if(en_digitando()&&focus>=100){mn_afunda(focus);activate(focus);}   /* letra nao espera */
    else mn_tocar(focus);
  }
  return 1;
}
int g5ui_event(const SDL_Event *e){
  if(!screen[0])return 0;
  if(e->type==SDL_KEYDOWN||e->type==SDL_TEXTINPUT)mn_ok_rodar();   /* nada espera os 130 ms do toque */
  if(e->type==SDL_KEYDOWN){
    SDL_Keycode d=e->key.keysym.sym;
    if(gv_arrow(d)){mn_dirx=d==SDLK_RIGHT?1:d==SDLK_LEFT?-1:0;mn_diry=d==SDLK_DOWN?1:d==SDLK_UP?-1:0;}
  }
  if(e->type==SDL_TEXTINPUT&&edit<0&&en_digitando()){en_inserir(e->text.text);return 1;}
  unsigned pose=gv_foco_pose();
  if(e->type==SDL_KEYDOWN&&(e->key.keysym.sym==SDLK_RETURN||e->key.keysym.sym==SDLK_KP_ENTER))gv_ok_pressionado=1;
  if(e->type==SDL_KEYUP){
    SDL_Keycode ku=e->key.keysym.sym;
    if(ku==SDLK_RETURN||ku==SDLK_KP_ENTER){
      gv_ok_pressionado=0;
      if(gv_ok_solta_consumir){gv_ok_solta_consumir=0;gv_ok_desde=0;gv_ok_longo=0;if(gv_consumir_keyup==ku)gv_consumir_keyup=0;return 1;}
    }
    if(gv_consumir_keyup&&ku==gv_consumir_keyup){gv_consumir_keyup=0;return 1;}
  }
  /* Voltar segurado fecha so o teclado: a repeticao nao desce para a pagina. */
  if(e->type==SDL_KEYDOWN&&edit_tecla){
    if(e->key.repeat&&e->key.keysym.sym==edit_tecla)return 1;
    edit_tecla=0;
  }
  /* Prioridade estrita: confirmacao/PIN (exceto teclado proprio edit==7) > teclado > resto. */
  int pin_frente=(!strcmp(screen,"parental-pin")||!strcmp(screen,"parental-desbloqueio"))&&edit!=7;
  if(!pin_frente&&edit>=0&&teclado_aberto()){
    teclado_evento(e);
    gv_ok_desde=0;gv_ok_longo=0;
    if(!teclado_aberto()){
      if(e->type==SDL_KEYDOWN)gv_consumir_keyup=edit_tecla=e->key.keysym.sym;
      if(gv_ok_pressionado)gv_ok_solta_consumir=1;
    }
    return 1;
  }
  if(e->type==SDL_KEYDOWN&&gv_arrow(e->key.keysym.sym))gv_exit_armed=0;
  int handled=g5ui_event_inner(e);
  if(e->type==SDL_KEYDOWN&&!e->key.repeat&&gv_arrow(e->key.keysym.sym)&&pose==gv_foco_pose()){
    SDL_Keycode k=e->key.keysym.sym;
    if(k==SDLK_LEFT||k==SDLK_RIGHT)anim_borda_bater(&gv_borda_x,k==SDLK_LEFT?-6:6);
    else anim_borda_bater(&gv_borda_y,k==SDLK_UP?-6:6);
  }return handled;
}
static int gv_sports(void);
static int gs_picker_busca(const char *texto);
/* Escrevendo nos dados do provedor: letra de teclado fisico e texto, e tecla de
 * cor nao troca de tela no meio (o que se digitou iria embora). */
int g5ui_digitando(void){return screen[0]&&en_digitando();}
static void en_teclado_fisico(void){
  static int ligou;int quer=g5ui_digitando();
  if(quer&&!ligou&&SDL_GetEventState(SDL_TEXTINPUT)!=SDL_ENABLE){SDL_EventState(SDL_TEXTINPUT,SDL_ENABLE);ligou=1;}
  else if(!quer&&ligou){if(!teclado_aberto())SDL_EventState(SDL_TEXTINPUT,SDL_DISABLE);ligou=0;}
}
void g5ui_update(void){
  mn_ok_passo();en_teclado_fisico();
  context();
  if(!atomic_load(&busy)&&!strncmp(screen,"vod-",4)&&guia_catalog_refresh_revision()!=vod_refresh_revision){
    if(draft.type==0)vod_begin();else{action[0]=0;start(2);}
  }
  input_passo();
  if(gv_is(screen))gv_tick();
  gs_tick();
  {int agora=!strncmp(screen,"multiview-",10);
   if(mv_aberto&&!agora){   /* left Multiview: extra decoders stop at once */
     video_mv_parar_todos();memset(&mvctl,0,sizeof mvctl);memset(mv_extra_on,0,sizeof mv_extra_on);
     mv_main_req=0;for(int i=0;i<4;i++){mv_ok[i]=0;mv_born[i]=0;}
     if((!gv_is(screen)||gv_sports()||!guia_preview_ligado())&&player_mini_no_guia_ativo())player_fechar_mini();
   }
   mv_aberto=agora;
   if(agora)mv_tick();}
  if(atomic_load_explicit(&metadata.ready,memory_order_acquire)){
    atomic_store(&metadata.ready,0);atomic_store(&metadata.busy,0);
    if(metadata.ok&&metadata.profile==profile&&!strcmp(metadata.account,account)&&metadata.revision==vod_revision){vod_info=vod_info_pending;vod_info_ref=metadata.ref;}
  }
  if(lease.expires&&lease.expires<=time(NULL)){
    erase(&lease,sizeof lease);
    gv_vizinhos_limpar();
    guia_antecipar_vizinhos(-1,-1,-1);
    if(player_id_canal()[0])player_encerrar();
    dirty=1;
  }
  if(catalog_fetch_pending&&!atomic_load(&busy)){catalog_fetch_pending=0;action[0]=0;start(2);}
  if(atomic_load_explicit(&ready,memory_order_acquire)){
    int phone_fetch=0,fallback_fetch=0;
    atomic_store(&busy,0);atomic_store(&ready,0);erase(&work_draft,sizeof work_draft);
    if(!worker_cancel&&worker_generation==catalog_generation&&worker_profile==profile&&!strcmp(worker_account,account)){
      if(operation==6||operation==7||operation==8){
        vod_snapshot_served|=worker_snapshot_served;
        if(vod_fallback_required()){vod_cache_checked=1;vod_lazy=0;fallback_fetch=1;source_loaded=0;}
        else if(!worker_ok&&(operation==6||operation==7))vod_failed=1;
        if(worker_ok||operation==6){
          int old_focus=focus;float old_scroll=vod_scroll;
          vod_index_inventory(&vod_pending);
          vod_free(&vod_data);vod_data=vod_pending;memset(&vod_pending,0,sizeof vod_pending);
          vod_rebuild();focus=old_focus;vod_scroll=old_scroll;
          source_loaded=!fallback_fetch&&(operation!=8||!worker_categories_missing);vod_failed=!worker_ok;
          if(operation==6||operation==8)vod_categories_pending=!fallback_fetch&&worker_categories_missing;
          if(operation==7){
            int k=vod_request_kind;
            char (*done)[64]=realloc(vod_done[k],(vod_done_count[k]+1)*sizeof *done);
            if(!done)vod_failed=1;
            else{vod_done[k]=done;snprintf(done[vod_done_count[k]++],64,"%s",vod_request_id);}
          }
          for(int r=0;r<vod_data.nrows&&group_count<G5_GROUPS;r++){
            const char *name=vod_data.rows[r].name;int found=0;
            for(int g=0;g<group_count;g++)found|=!strcmp(groups[g],name);
            if(!found){snprintf(groups[group_count],64,"%s",name);group_on[group_count++]=!adult_group(name);}
          }
        }else vod_failed=1;
      }
      /* Pagina de serie: a resposta de uma pagina que ja saiu e descartada; a
       * falha vira o estado de erro (V-08) e a temporada pedida pode ter
       * caido na primeira que existe. */
      if(operation==4){
        if(v21_serie_pedido!=v21_serie_ger||strcmp(screen,"vod-serie-temporadas")){free(staging);staging=NULL;}
        else if(!worker_ok){v21_serie_estado=2;if(nav<0)focus=V21_ID_DE_NOVO;}
        else{v21_nseasons=worker_nseasons;memcpy(v21_seasons,worker_seasons,sizeof v21_seasons);selected_season=worker_season;v21_serie_estado=0;}
      }
      if(operation==1)test_ok=worker_ok;
      if(operation==3){
        if(worker_ok){if(pin_settings==1)go("parental-ajustes");else if(pin_settings==3){if(pr_tem(1,gv_pin_canal))pr_alternar(1,gv_pin_canal);gv_snap_force=1;go("canal-opcoes");focus=1928;}else if(pin_settings==2){rules.hide_adult=0;save_rules();go("setup-categorias");}
          else if(!strcmp(previous,"parental-desbloqueio")){char h[16],m[80];
            g5_grant(&lease,profile,locked_item.source,NULL,time(NULL),lease_seconds,1);go("parental-ajustes");focus=7;
            gd_hora((time_t)lease.expires,h,sizeof h);snprintf(m,sizeof m,i18n("Liberado até %s"),h);glem_aviso_curto(m);}
          else{g5_grant(&lease,profile,locked_item.source,locked_item.id,time(NULL),lease_seconds,1);if(locked_item.kind==G5_LIVE&&!strncmp(previous,"multiview-",10))go(previous);else if(locked_item.kind==G5_LIVE)g5ui_close();else go(previous[0]?previous:"vod-filmes");}}
        else{go("parental-pin");snprintf(message,sizeof message,"%s",i18n(pin_result==0?"PIN incorreto":"Não foi possível verificar o PIN"));}
      }else if(staging&&worker_ok&&operation!=6&&operation!=7&&operation!=8){if(operation==4){free(series_catalog);series_catalog=inventory;series_count=count;parent_series=selected;}else free(inventory);inventory=staging;staging=NULL;count=staging_count;if(operation!=4){total=staging_total;build_groups();}source_loaded=1;
        if(operation==2){vod_failed=0;categories_missing=worker_categories_missing;vod_categories_pending=0;vod_selected_slot=-1;vod_free(&vod_data);vod_data=vod_pending;memset(&vod_pending,0,sizeof vod_pending);merge_mixed_vod();vod_rebuild();}
        if(operation==4){episodes_mode=1;selected=0;v21_serie_foco_inicial();v21_cw_serie_tocar();}
        if(committed)dirty=1;
        if(operation==2&&strstr(screen,"vod-"))focus=VOD_ITEM;
      }
      if(phone_stage==1&&operation==1){phone_stage=worker_ok?4:0;phone_fetch=worker_ok;if(!worker_ok)celular_status("{\"s\":\"err\"}");}
      else if(phone_stage==4&&operation==2){phone_stage=worker_ok?2:0;if(worker_ok)phone_status_counts("ok");else celular_status("{\"s\":\"err\"}");}
      if(!worker_ok&&operation!=3&&operation!=5&&operation!=4){
        if(operation==2)source_loaded=0; /* Retry a failed catalog on the next open. */
        snprintf(message,sizeof message,"%s",i18n("Falha na conexão"));
      }
    }
    free(staging);staging=NULL;vod_free(&vod_pending);
    if(fallback_fetch){action[0]=0;if(!start(2))source_loaded=0;}
    if(phone_fetch&&!start(2)){phone_stage=0;celular_status("{\"s\":\"err\"}");}
  }
  if(vod_begin_pending&&!atomic_load(&busy)){vod_begin_pending=0;vod_begin();}
  vod_tick();
  if(!strncmp(screen,"vod-",4)&&strcmp(screen,"vod-titulo")&&strcmp(screen,"vod-serie-temporadas")&&vod_size&&!atomic_load(&busy)&&!atomic_load(&metadata.busy)){
    int ref=vod_order[vod_hero<vod_size?vod_hero:0];
    if(ref>=0){
    if(vod_info_request!=ref||vod_info_revision!=vod_revision){vod_info_request=ref;vod_info_since=SDL_GetTicks();vod_info_revision=vod_revision;}
    else if(vod_info_since&&SDL_GetTicks()-vod_info_since>350){
      G5Item *it=vod_item(ref);vod_info_since=0;
      if(it&&!restricted(it)&&!strcmp(it->source,"xtream")&&xtream_configurado()){
        snprintf(action,sizeof action,it->kind==G5_SERIES?"get_series_info&series_id=%s":"get_vod_info&vod_id=%s",it->id);start(5);action[0]=0;
      }
    }
  }
  }
  if(edit>=0&&!teclado_aberto()){
    int r=teclado_resultado();int field=edit;edit=-1;
    if(r==TECLADO_PRONTO){const char *t=teclado_texto();
      if(field==0){use_saved=0;snprintf(draft.server,sizeof draft.server,"%s",t);}else if(field==1){use_saved=0;snprintf(draft.user,sizeof draft.user,"%s",t);}
      else if(field==2){use_saved=0;snprintf(draft.password,sizeof draft.password,"%s",t);}else if(field==3)snprintf(draft.playlist,sizeof draft.playlist,"%s",t);
      else if(field==4){
        if(!*t||g5_http_url(t)){
          snprintf(draft.xmltv,sizeof draft.xmltv,"%s",t);
          if(strcmp(screen,"setup-epg")){draft.epg=1;g5ui_save_source(draft.playlist,draft.xmltv,draft.type,draft.live,draft.movies,draft.series,draft.epg);epg_recarregar();guia_recarregar(0);}
          if(!strncmp(screen,"fontes-",7)&&g5p_ativo())fn_xmltv_verificar();
        }else glem_aviso_curto(i18n("Endereço inválido"));
      }
      else if(field==5&&gs_picker_busca(t));
      else if(field==5){snprintf(query,sizeof query,"%s",t);gd_busca_invalidar();focus=!strcmp(screen,"busca-tv")?5150:gv_sports()?focus:-1;}
      else if(field==6)snprintf(draft.name,sizeof draft.name,"%s",t);
      else if(field==7){snprintf(pin_value,sizeof pin_value,"%s",t);start(3);}
      else if(field>=11&&field<=14&&fn_pagina()==5)fe_digitado(field-11,t);
      else if(field==8&&sources_edit[0]){
        if(*t&&!strpbrk(t,"\t\r\n")){
          LtvPref *pref=ltv_pref(sources_edit,1);if(pref){snprintf(pref->nome,sizeof pref->nome,"%s",t);ltv_pref_gravar();}
        }
      }else if((field==9||field==10)&&gv_ed_canal_id[0]){
        char eid[192],eval[640],lote[1024];
        gv_json_esc(eid,sizeof eid,gv_ed_canal_id);
        int ok_val=field==9?(*t&&!strpbrk(t,"\t\r\n")):(!*t||g5_http_url(t));
        if(ok_val){
          int temp_ses=0;
          if(!edremoto_ativo()){char cod[16];time_t exp=0;temp_ses=edremoto_gerar_codigo(cod,sizeof cod,&exp);}
          if(field==9){
            gv_json_esc(eval,sizeof eval,t);
            snprintf(lote,sizeof lote,"[{\"id\":\"%s\",\"nome\":\"%s\"}]",eid,eval);
          }else if(*t){
            gv_json_esc(eval,sizeof eval,t);
            snprintf(lote,sizeof lote,"[{\"id\":\"%s\",\"logo\":\"%s\"}]",eid,eval);
          }else snprintf(lote,sizeof lote,"[{\"id\":\"%s\",\"limparLogo\":true}]",eid);
          edremoto_aplicar_lote(lote,1);
          if(temp_ses)edremoto_encerrar();
          gv_snap_force=1;dirty=1;
        }else if(field==10)glem_aviso_curto(i18n("Endereço inválido"));
      }
    }if(field==8)sources_edit[0]=0;if(field==9||field==10)gv_ed_canal_id[0]=0;
    edit_saida=SDL_GetTicks()|1;   /* o texto e apagado da memoria quando o cartao termina de sair */
  }
  if(!strcmp(screen,"setup-celular-tv")||(!strcmp(screen,"setup-pronto")&&phone_stage==3)){
    char data[CEL_CORPO_MAX+1];
    if(celular_pegar(data,sizeof data)){
      int pstep=js_int(data,NULL,"step",0);
      if(atomic_load(&busy))erase(data,sizeof data);
      else if(pstep==3&&phone_stage==3){erase(data,sizeof data);gv_voltar();}
      if(pstep==0||pstep==1){
        draft.type=js_int(data,NULL,"type",0);js_texto(data,NULL,"name",draft.name,sizeof draft.name);js_texto(data,NULL,"server",draft.server,sizeof draft.server);js_texto(data,NULL,"user",draft.user,sizeof draft.user);js_texto(data,NULL,"password",draft.password,sizeof draft.password);
        js_texto(data,NULL,"playlist",draft.playlist,sizeof draft.playlist);
      }
      char file[3100]="";js_texto_linhas(data,NULL,"file",file,sizeof file);
      if(pstep==1){
        /* Authenticate first, then fetch real catalog counts and categories. */
        message[0]=0;use_saved=0;action[0]=0;if(file[0]){draft.type=2;snprintf(draft.file,sizeof draft.file,"%s",file);}
        draft.live=draft.movies=draft.series=1;draft.epg=0;phone_stage=1;
        atomic_store(&phone_parts,0);for(int i=0;i<3;i++)atomic_store(&phone_counts[i],0);
        celular_status("{\"s\":\"fetch\"}");
        if(!start(1)){phone_stage=0;celular_status("{\"s\":\"err\"}");}
      }else if(pstep==2&&phone_stage==2){
        draft.live=js_num(data,NULL,"live",1)!=0;draft.movies=js_num(data,NULL,"movies",1)!=0;draft.series=js_num(data,NULL,"series",1)!=0;draft.epg=js_num(data,NULL,"epg",1)!=0;
        js_texto(data,NULL,"xmltv",draft.xmltv,sizeof draft.xmltv);
        if(draft.xmltv[0]&&!g5_http_url(draft.xmltv))celular_status("{\"s\":\"err\"}");
        else if(!draft.live&&!draft.movies&&!draft.series)celular_status("{\"s\":\"err\"}");
        else{
          for(int i=0;i<group_count;i++)group_on[i]=!adult_group(groups[i]);
          // js_array/js_prox only iterate objects and strings, not numeric IDs.
          char off[CEL_CORPO_MAX+1];if(js_bruto(data,NULL,"off",off,sizeof off)&&off[0]=='['){const char *g=off+1;
            for(int n=0;n<G5_GROUPS;n++){while(isspace((unsigned char)*g))g++;char *end;long i=strtol(g,&end,10);if(end==g)break;
              g=end;while(isspace((unsigned char)*g))g++;if(*g!=','&&*g!=']')break;if(i>=0&&i<group_count)group_on[i]=0;if(*g==']')break;g++;
            }
          }
          persist();
          if(save_failed)celular_status("{\"s\":\"err\"}");
          else{if(!draft.live)drop_kind(G5_LIVE);if(!draft.movies)drop_kind(G5_MOVIE);if(!draft.series)drop_kind(G5_SERIES);phone_status_counts("done");phone_stage=3;go("setup-pronto");}
        }
      }else if(pstep==0){
        draft.live=js_num(data,NULL,"live",1)!=0;draft.movies=js_num(data,NULL,"movies",1)!=0;draft.series=js_num(data,NULL,"series",1)!=0;draft.epg=js_num(data,NULL,"epg",1)!=0;
        js_texto(data,NULL,"xmltv",draft.xmltv,sizeof draft.xmltv);
        if(file[0]){
          G5Playlist p;G5Item *items=calloc(G5_CAP,sizeof *items);g5_playlist_init(&p,items,G5_CAP);
          if(items&&g5_playlist_feed(&p,file,strlen(file))&&g5_playlist_finish(&p)>=0){free(inventory);inventory=items;count=p.count;total=p.total;draft.type=2;snprintf(draft.file,sizeof draft.file,"%s",file);build_groups();test_ok=1;go("setup-importar");}
          else{free(items);snprintf(message,sizeof message,"%s",i18n("Formato não suportado"));}
        }else{use_saved=0;go("setup-teste");start(1);}celular_fechar();
      }
      erase(file,sizeof file);erase(data,sizeof data);
    }
  }
}
int g5ui_changed(void){int r=dirty;dirty=0;return r;}
/* O que o Guia mandou tocar (titulo e episodio): a Folha Fontes do VOD
 * (V-19) mostra este contexto mesmo depois que a guia sai da frente. */
static G5Item v21_toca_tit,v21_toca_ep;
static int v21_toca_ok,v21_toca_tem_ep;
/* Intencao de Recomecar do cartao Continuar assistindo. Ela atravessa a
 * escolha de fonte como intencao de sessao; nunca apaga o ponto antes disso. */
static int v21_recomecar_pendente, v21_recomecar_agora;
static char v21_recomecar_chave[48];
int g5ui_play_recomecar(void){return v21_recomecar_agora;}
/* O id do episodio como o addon o publicou ("tmdb:1399:12:34"), so quando traz
 * o par T:E inteiro; o app o usa como alvo da busca (T0 e 2+ digitos incluidos). */
static char v21_toca_alvo[64];
const char *g5ui_play_alvo(void){return v21_toca_alvo;}
const char *g5ui_play_cabecalhos(void){return dvr_play_cabs;}
int g5ui_play(CatItem *item,char *url,size_t cap){
  if(dvr_play_pending==2){
    dvr_play_pending=0;
    if(!guia_canal_arquivo_url(dvr_play_id,dvr_play_ini,dvr_play_fim,0,url,cap,dvr_play_cabs,sizeof dvr_play_cabs)){
      dvr_play_cabs[0]=0;glem_aviso_curto(i18n("O canal não guarda mais este programa"));return 0;}
    memset(item,0,sizeof *item);
    snprintf(item->imdb,sizeof item->imdb,"arq:%lld:%.60s",(long long)dvr_play_ini,dvr_play_id);
    snprintf(item->titulo,sizeof item->titulo,"%s",dvr_play_title);
    snprintf(item->tipo,sizeof item->tipo,"movie");
    return 1;
  }
  dvr_play_cabs[0]=0;
  if(dvr_play_pending){
    dvr_play_pending=0;
    if(!dvr_play_path[0]||access(dvr_play_path,R_OK)!=0)return 0;
    memset(item,0,sizeof *item);
    snprintf(item->imdb,sizeof item->imdb,"dvr:%s",dvr_play_id);
    snprintf(item->titulo,sizeof item->titulo,"%s",dvr_play_title[0]?dvr_play_title:i18n("Gravação DVR"));
    snprintf(item->tipo,sizeof item->tipo,"movie");
    snprintf(url,cap,"%s",dvr_play_path);
    return 1;
  }
  if(!playing||selected<0||selected>=count)return 0;playing=0;v21_toca_ok=0;v21_toca_alvo[0]=0;G5Item *it=&inventory[selected];if(!item_source_on(it)||restricted(it))return 0;
  /* So uma tentativa real de reproducao consome o pedido. A consulta roda em
   * todo quadro; limpar aqui em cima apagava Recomecar enquanto a temporada
   * ainda carregava os episodios. */
  int recomecarPend=v21_recomecar_pendente;
  char recomecarChave[sizeof v21_recomecar_chave];
  snprintf(recomecarChave,sizeof recomecarChave,"%s",v21_recomecar_chave);
  v21_recomecar_pendente=0;v21_recomecar_agora=0;v21_recomecar_chave[0]=0;
  int addon=it->source[0]=='a'&&!it->url[0];
  if(addon){const char *base=guia_vod_origem(it->source);if(!base||!base[0])return 0;url[0]=0;}
  else if(it->url[0])snprintf(url,cap,"%s",it->url);else if(!xtream_vod_url(it->id,it->ext[0]?it->ext:"mp4",it->kind==G5_EPISODE,url,(unsigned)cap))return 0;
  memset(item,0,sizeof *item);
  if(addon){
    /* Episodio de addon ("tt999999:1:2" ou T/E no item): o par vai ao player
     * antes da trava e a V-19 mostra titulo e episodio. Sem par completo
     * (anime com episodio absoluto), o id segue inteiro, como sempre. */
    int t=it->season,e=it->episode;
    if(e<=0&&idbase_tem_episodio(it->id))idbase_episodio(it->id,&t,&e);
    int ep=(it->kind==G5_EPISODE||idbase_tem_episodio(it->id))&&t>=0&&e>0;
    if(ep)idbase_copiar(it->id,item->imdb,sizeof item->imdb);else snprintf(item->imdb,sizeof item->imdb,"%s",it->id);
    snprintf(item->origem,sizeof item->origem,"%s",it->source);v21_toca_tit=*it;v21_toca_tem_ep=ep;v21_toca_ok=1;
    if(ep){v21_toca_tit.kind=G5_SERIES;v21_toca_ep=*it;v21_toca_ep.season=t;v21_toca_ep.episode=e;v21_toca_ep.name[0]=0;
      item->temporada=t;item->episodio=e;}
    if(ep&&!idbase_e_imdb(it->id)&&idbase_tem_episodio(it->id)){
      int a=-1,b=-1;idbase_episodio(it->id,&a,&b);
      if(a==t&&b==e)snprintf(v21_toca_alvo,sizeof v21_toca_alvo,"%.*s:%d:%d",(int)idbase_len(it->id),it->id,t,e);
    }
  }
  else{
    /* Progress key per title (Fluxo 05 V-06/V-10): "g5-<source>:<id>" keeps
     * the whole id under idbase_len — "g5:xtream:<id>" collapsed every Xtream
     * title into the key "g5:xtream". An episode is the series' key plus T/E. */
    const G5Item *dono=it->kind==G5_EPISODE&&episodes_mode&&series_catalog?&series_catalog[parent_series]:it;
    v21_chave_conteudo(dono,item->imdb,sizeof item->imdb);
    v21_toca_tit=*dono;v21_toca_tem_ep=it->kind==G5_EPISODE;if(v21_toca_tem_ep){v21_toca_ep=*it;if(v21_toca_ep.episode<=0)v21_toca_ep.episode=selected+1;}
    if(v21_toca_tem_ep&&v21_toca_tit.kind!=G5_SERIES)v21_toca_tit.kind=G5_SERIES;
    v21_toca_ok=1;
    if(it->kind==G5_EPISODE){item->temporada=it->season;item->episodio=it->episode>0?it->episode:selected+1;
      snprintf(item->nomeEpisodio,sizeof item->nomeEpisodio,"%s",it->name);}
  }
  snprintf(item->titulo,sizeof item->titulo,"%s",it->name);snprintf(item->tipo,sizeof item->tipo,"%s",it->kind==G5_SERIES||it->kind==G5_EPISODE||item->episodio>0?"series":"movie");snprintf(item->poster,sizeof item->poster,"%s",it->poster);
  if(recomecarPend&&recomecarChave[0]){
    char chaveItem[48];
    int epItem=!strcmp(item->tipo,"series")&&item->episodio>0;
    prog_chave(chaveItem,sizeof chaveItem,item->imdb,epItem?item->temporada:0,epItem?item->episodio:0);
    v21_recomecar_agora=!strcmp(chaveItem,recomecarChave);
  }
  return 1;
}
// A concessao tem 48 bytes. Use a mesma chave da fonte no pedido e na
// conferencia, sem truncar URLs que compartilhem um prefixo de configuracao.
static const char *origemPin(const char *source,char chave[LTV_CHAVE]){
  if(!source||!*source)return "";
  if(!strcmp(source,"*"))return "*";
  ltv_chave_fonte(LTV_ADDON,source,chave,LTV_CHAVE);
  return chave;
}
int g5ui_channel_allowed(const char *id,const char *name,const char *group,const char *source){
  char chave[LTV_CHAVE];
  const char *origem=origemPin(source,chave);
  if(*origem&&!ltv_fonte_ligada(origem))return 0;
  if(committed&&!strncmp(id?id:"","xtream:",7)&&(!draft.live||!group_allowed(group?group:"")))return 0;
  /* Sem bloqueio que o alcance, o canal passa. Roda uma vez por canal da lista: montar o
   * registro de 4 KB aqui era parte dos 360 ms por passada (31/12/2026). */
  if(!rules.kids&&!rules.blocked_group[0]&&!rules.blocked_channel[0]&&rules.group_count<=0&&rules.channel_count<=0
     &&(!rules.hide_adult||(!adult_group(group)&&!adult_group(name))))return 1;
  G5Item it;it.kind=G5_LIVE;it.age=-1;   /* restricted so le os campos preenchidos aqui */
  snprintf(it.id,sizeof it.id,"%s",id?id:"");snprintf(it.name,sizeof it.name,"%s",name?name:"");snprintf(it.group,sizeof it.group,"%s",group?group:"");snprintf(it.source,sizeof it.source,"%s",origem);it.adult=adult_group(it.group)||adult_group(it.name);return !restricted(&it);
}
int g5ui_channel_hidden(const char *id,const char *name,const char *group,const char *source){
  if(committed&&!strncmp(id?id:"","xtream:",7)&&(!draft.live||!group_allowed(group?group:"")))return 1;
  return (rules.hide_locked||rules.kids)&&!g5ui_channel_allowed(id,name,group,source);
}
void g5ui_liberar_canal(const char *id,const char *source,int segundos){
  char chave[LTV_CHAVE];
  context();g5_grant(&lease,profile,origemPin(source,chave),id,time(NULL),segundos,1);
}
int g5ui_check_channel(const CatItem *item){
  context();
  char group[96]="";guia_info_canal(item->imdb,NULL,NULL,group,sizeof group);
  if(!group[0])snprintf(group,sizeof group,"%s",item->genero);
  memset(&locked_item,0,sizeof locked_item);
  snprintf(locked_item.id,sizeof locked_item.id,"%s",item->imdb);snprintf(locked_item.group,sizeof locked_item.group,"%s",group);
  if(g5ui_channel_allowed(item->imdb,item->titulo,group,guia_canal_origem()))return 1;
  memset(&locked_item,0,sizeof locked_item);snprintf(locked_item.id,sizeof locked_item.id,"%s",item->imdb);char chave[LTV_CHAVE];snprintf(locked_item.source,sizeof locked_item.source,"%s",origemPin(guia_canal_origem(),chave));snprintf(locked_item.group,sizeof locked_item.group,"%s",group);locked_item.kind=G5_LIVE;go("parental-canal-bloqueado");return 0;
}
int g5ui_preview_sem_som(void){return gv_is(screen)&&ajustes_guia_previa_sem_som();}
int g5ui_multiview_channel(CatItem *item){
  /* The main slot's open request, edge-triggered by mv_tick's controller.
   * Never reopens the channel already on the air (layout switch, entry with
   * the preview playing): a slot is (re)opened only on a channel change or a
   * real stream error with backoff — periodic refreshes never reach here. */
  if(strncmp(screen,"multiview-",10)||!mv_main_req)return 0;
  mv_main_req=0;
  if(mv_main<0||mv_main>3)return 0;
  G5Item *it=&mv_items[mv_main];if(!it->id[0]||restricted(it))return 0;
  memset(item,0,sizeof *item);
  mv_canal_player_id(it,item->imdb,sizeof item->imdb);
  if(!strcmp(player_id_canal(),item->imdb))return 0;
  /* Capacity of the requested channel's own account; the main session it
   * replaces frees its connection when it belongs to that same account. */
  XtreamConta c;int max=-1,used=0;
  if(mv_conta(mv_fonte[mv_main],&c)){max=c.maxConexoes;used=c.conexoes;
    char ch[LTV_CHAVE];
    if(used>0&&player_id_canal()[0]&&guia_fonte_do_canal(player_id_canal(),ch,sizeof ch)&&!strcmp(ch,mv_fonte[mv_main]))used--;}
  if(!g5_live_slots(1,1,max,used)){go("multiview-limite");return 0;}
  snprintf(item->titulo,sizeof item->titulo,"%s",it->name);snprintf(item->tipo,sizeof item->tipo,"channel");return 1;
}
int g5ui_live(const char *id,char *url,size_t cap){
  if(!ltv_fonte_ligada("g5m3u")||strncmp(id,"g5live:",7))return 0;
  for(int i=0;i<mv_count;i++)if(!strcmp(id+7,mv_items[i].id)&&mv_items[i].url[0]&&!restricted(&mv_items[i])){snprintf(url,cap,"%s",mv_items[i].url);return 1;}
  for(int i=0;i<count;i++)if(inventory[i].kind==G5_LIVE&&!strcmp(id+7,inventory[i].id)&&group_allowed(inventory[i].group)&&!restricted(&inventory[i])){snprintf(url,cap,"%s",inventory[i].url);return 1;}return 0;
}
int g5ui_m3u_channels(G5Item *out,int cap){
  context();int n=0;
  if(!ltv_fonte_ligada("g5m3u")||!committed)return 0;
  if(sources_adding){
    if(!sources_saved_draft.live||!sources_saved_draft.type)return 0;
    for(int i=0;i<sources_saved_count&&n<cap;i++)if(sources_saved_inventory[i].kind==G5_LIVE){
      int on=1;for(int g=0;g<sources_saved_groups;g++)if(!strcmp(sources_saved_names[g],sources_saved_inventory[i].group)){on=sources_saved_on[g];break;}
      if(on)out[n++]=sources_saved_inventory[i];
    }
  }else if(draft.live&&draft.type)for(int i=0;i<count&&n<cap;i++)if(inventory[i].kind==G5_LIVE&&group_allowed(inventory[i].group))out[n++]=inventory[i];
  return n;
}
const char *g5ui_xmltv(void){return ltv_fonte_ligada("g5m3u")?(sources_adding?(sources_saved_draft.epg?sources_saved_draft.xmltv:""):(draft.epg?draft.xmltv:"")):"";}
int g5ui_provider_epg(void){return !committed||(sources_adding?sources_saved_draft.epg:draft.epg);}

/* ==========================================================================
 * GUIA TV v5 — A TELA PRINCIPAL DO GUIA (mock v5: guia.html + v4.js "newGuide"
 * + v5.css, aprovado pelo dono). Substitui o desenho do guia de sempre: barra
 * de cima com abas, linha de chips, barra lateral Biblioteca/Categorias, heroi
 * "ASSISTINDO AGORA" com o cartao de preview, canais fixados, grade com regua
 * e "agora", cartoes, esportes e os estados de folha/erro/vazio. Os dados vem
 * do guia de sempre (guia.c) pelas funcoes publicas — nenhuma fixture aqui.
 * ========================================================================== */
/* Desktop: start right of the native sidebar, like Home/Explore; TV keeps 48..1872. */
#define GV_X (layout_desktop_ativo()?ajustes_conteudo_x():ANC(48.0f))
#define GV_W (layout_desktop_ativo()?NV_TELA_W-48.0f-GV_X:NV_TELA_W-ANC(96.0f))   /* TV: 1824 */
#define GV_SB_W 360.0f
#define GV_MX (GV_X+384.0f*gv_side)
#define GV_MW (GV_W-384.0f*gv_side)
#define GV_TOP_Y (layout_desktop_ativo()?64.0f:24.0f)
#define GV_TOP_H 56.0f
#define GV_CHIP_Y (layout_desktop_ativo()?136.0f:96.0f)
#define GV_CHIP_H 56.0f
#define GV_BASE (layout_desktop_ativo()?208.0f:168.0f)        /* topo da sidebar e do heroi (256 com faixa de erro) */
#define GV_HERO_H 360.0f
#define GV_SOURCE_Y 1046.0f
#define GV_SOURCE_H 30.0f
#define GV_GRID_BOTTOM 1044.0f
#define GV_ROW_H 77.0f
#define GV_ROW_H_FOC 106.0f
#define GV_ROW_GAP 10.0f
#define GV_RULER_H 44.0f
#define GV_GRID_X (GV_MX + 340.0f + 8.0f)   /* 340 px stable EPG channel gutter */
#define GV_GRID_W (GV_END-GV_GRID_X)
#define GV_END (GV_MX + GV_MW)               /* borda direita do conteudo */

/* Canal do guia, copiado para a tela v5 desenhar sem depender dos estaticos. */
#define GV_PROGS 24
typedef struct {
  char id[80], nome[140], logo[480], grupo[64], base[NV_ADDON_URL_MAX];
  int num, fav, np, raw_idx;
  EpgProg p[GV_PROGS];
  /* Own titles and synopsis across the two-second cache: EPG publication
   * frees the arenas. */
  char titulo[GV_PROGS][240];
  char descr[GV_PROGS][384];
} GVCh;
/* gv_ch is a window of the filtered list starting at gv_off; gv_lin, gv_top
 * and gv_match count the whole filtered list, so every channel is reachable. */
#define GV_WIN 24
#define GV_FAV "\001fav"        /* gv_grupo: Biblioteca > Favoritos */
#define GV_RECENT "\002rec"     /* gv_grupo: Biblioteca > Recentes */
static GVCh gv_ch[GV_WIN];
static unsigned gv_janela_revisao;
static GVCh gv_pins[6]; static int gv_npins;
#define GV_NCAT 30000                  /* same bound as the guide inventory */
#define GV_CAT_WIN (8+(int)((885.0f/gfx_escala_txt()-885.0f)/51.0f))                   /* rows that fit in the sidebar */
/* Crescem juntos com o numero real de categorias (gv_cat_cabe): as 30000 vagas
 * fixas eram 2,1 MiB, e uma lista comum tem de dezenas a poucas centenas. */
static char (*gv_cat)[64]; static int *gv_cat_n;
/* Até três canais por categoria, na ordem da fonte. Índice + 1 reserva zero. */
static uint16_t (*gv_cat_amostra)[3];
static int gv_cat_cabe(int n){
  static int cap;
  if(n<=cap)return 1;
  if(n>GV_NCAT)return 0;
  int novo=cap?cap*2:256;while(novo<n)novo*=2;if(novo>GV_NCAT)novo=GV_NCAT;
  char (*a)[64]=realloc(gv_cat,(size_t)novo*sizeof *a);if(!a)return 0;
  gv_cat=a;
  int *b=realloc(gv_cat_n,(size_t)novo*sizeof *b);if(!b)return 0;
  gv_cat_n=b;
  uint16_t (*c)[3]=realloc(gv_cat_amostra,(size_t)novo*sizeof *c);if(!c)return 0;
  gv_cat_amostra=c;
  cap=novo;
  return 1;
}
static int gv_cat_off;               /* first category row drawn (scroll) */
static char gv_fonte[LTV_CHAVE]; /* Stable source selection; empty means all live. */
static char gv_grupo[64];   /* filtro de categoria ("Todos ao vivo" quando vazio) */
static int gv_zone, gv_lin, gv_pin, gv_sb, gv_chipi, gv_card;
static float gv_card_scroll;
/* Cartoes (guiav5_doca.inc): lado 0 = categorias, 1 = lista de canais. */
static int gd_cart_lado,gd_cart_lin;
/* Nao trocar de publicador ao remontar a janela de canais. */
static char gv_foco_manter[80],gv_foco_base[NV_ADDON_URL_MAX];
static void gv_manter_linha(const char *id,const char *base){
  snprintf(gv_foco_manter,sizeof gv_foco_manter,"%s",id);
  snprintf(gv_foco_base,sizeof gv_foco_base,"%s",base?base:"");
}
static int gv_mesma_linha(const char *id,const char *base,const char *alvo,const char *origem){
  return !strcmp(id,alvo)&&(!origem||!*origem||(base&&!strcmp(base,origem)));
}
static int gv_tdesl;        /* grade adiantada, em minutos (passos de 30) */
static time_t gv_tfoc;      /* instante do programa em foco; 0 = agora */
/* Tudo o que uma seta pode mexer: se nada disso muda, a lista acabou. */
static unsigned gv_foco_pose(void){
  long long v[]={focus,nav,gv_zone,gv_lin,(long long)gv_tfoc,gv_tdesl,gv_pin,gv_card,gd_cart_lin,gd_cart_lado,gv_sb,gv_side_open,
    gs_page,vod_selected_slot,mv_target};
  unsigned h=gv_ff_hash(screen);
  for(size_t i=0;i<sizeof v/sizeof *v;i++)h=(h^(unsigned)v[i]^(unsigned)(v[i]>>32))*16777619u;
  return h;
}
static int gv_verif_estado;   /* folhas: 0 verificando 1 ok 2 falha */

static const char *gv_nome_disp(const GVCh *c,char *buf,size_t cap){
  if(!c)return "";
  EdremotoCanalEdicao ed;
  if(edremoto_obter_edicao(c->id,&ed)&&ed.nome[0])return guia_nome_tela(ed.nome,buf,cap);
  return guia_nome_tela(c->nome,buf,cap);
}

/* Aparelho de estado: quais "screens" sao da tela principal do guia. */
static int gv_is(const char *s){
  static const char *const ss[]={"grade","cartoes","preview","preview-grade","preview-foco",
    "preview-hero-cheio","preview-troca","dock","catchup","categorias","numero","opcoes","vincular-epg","busca-tv",
    "canal-opcoes","dvr-lista","dvr-gravar","dvr-regras","arquivo","edremoto-tv","ajustes","pastas","epg-saude","epg-verificando","epg-adicionado","epg-falha",
    "erros","vazio","fontes-erro","esportes-ligas","esportes-liga","esportes-favoritos",
    "esportes-ajustes","esportes-onde-assistir","esportes-noticias","esportes-hoje",
    "esportes-proximos","esportes-resultados","esportes-modalidades","esportes-catalogo",
    "esportes-visibilidade","esportes-modalidades-config","esportes-artigo","esportes-canais","esportes-times","esportes-evento",NULL};
  for(int i=0;ss[i];i++)if(!strcmp(s,ss[i]))return 1;
  return 0;
}
static int gv_sheet(void){
  const char *s=screen;
  return !strcmp(s,"pastas")||!strcmp(s,"canal-opcoes")||!strcmp(s,"epg-saude")||!strcmp(s,"erros")
    ||!strcmp(s,"ajustes")||!strcmp(s,"epg-verificando")||!strcmp(s,"epg-adicionado")||!strcmp(s,"epg-falha");
}
static int gv_sports(void){return !strncmp(screen,"esportes-",9);}
static void gv_hora(time_t t,char *dst,size_t n){struct tm m;localtime_r(&t,&m);hora_tela(dst,n,&m);}
static int gv_past(void){return !strcmp(screen,"catchup");}
/* Inicio da janela de 2 h da grade: meia hora corrente (duas horas antes no
 * Rever), adiantada por gv_tdesl. */
static time_t gv_tbase(void){
  time_t t=time(NULL)-(gv_past()?7200:0);
  return t-t%(30*60);
}
static time_t gv_t0(void){return gv_tbase()+(time_t)gv_tdesl*60;}
static int gv_filtra(const char *id,const char *cat){
  if(!gv_grupo[0])return 1;
  if(!strcmp(gv_grupo,GV_FAV))return guia_e_favorito(id);
  return !strcmp(gv_grupo,cat?cat:"");
}
static int gv_num_de(int i){int n=guia_canal_numero(i);return n>0?n:i+1;}
static void gv_copia(GVCh *c,int i,const char *id,const char *nome,const char *logo,const char *cat,const char *base,int progs){
  memset(c,0,sizeof *c);
  EdremotoCanalEdicao ed;
  const char *elogo=(edremoto_obter_edicao(id,&ed)&&ed.logo[0])?ed.logo:logo;
  snprintf(c->id,sizeof c->id,"%s",id);snprintf(c->nome,sizeof c->nome,"%s",nome);
  snprintf(c->logo,sizeof c->logo,"%s",elogo?elogo:"");snprintf(c->grupo,sizeof c->grupo,"%s",cat?cat:"");
  snprintf(c->base,sizeof c->base,"%s",base?base:"");
  c->raw_idx=i;c->num=gv_num_de(i);c->fav=guia_e_favorito(id);
  if(!progs)return;
  time_t t0=gv_t0();
  EpgProg raw[GV_PROGS];
  int raw_n=guia_programa_faixa(id,t0-3600,t0+6*3600,raw,GV_PROGS);
  if(raw_n>GV_PROGS)raw_n=GV_PROGS;
  for(int a=1;a<raw_n;a++){
    EpgProg key=raw[a];int b=a-1;
    while(b>=0&&(raw[b].ini>key.ini||(raw[b].ini==key.ini&&raw[b].fim<key.fim))){raw[b+1]=raw[b];b--;}
    raw[b+1]=key;
  }
  int out=0;
  for(int k=0;k<raw_n&&out<GV_PROGS;k++){
    if(raw[k].fim<=raw[k].ini)continue;
    const char *tk=raw[k].titulo?raw[k].titulo:"";
    const char *dk=raw[k].desc?raw[k].desc:"";
    if(out>0&&raw[k].ini<c->p[out-1].fim){
      if(!strcmp(tk,c->titulo[out-1])){
        if(!c->descr[out-1][0]&&dk[0])snprintf(c->descr[out-1],sizeof c->descr[out-1],"%s",dk);
        continue;
      }
      if(raw[k].fim<=c->p[out-1].fim)continue;
      c->p[out-1].fim=raw[k].ini;
      if(c->p[out-1].fim<=c->p[out-1].ini)out--;
    }
    c->p[out]=raw[k];
    snprintf(c->titulo[out],sizeof c->titulo[out],"%s",tk);
    c->p[out].titulo=c->titulo[out];
    snprintf(c->descr[out],sizeof c->descr[out],"%s",dk);
    c->p[out].desc=c->descr[out];
    out++;
  }
  c->np=out;
}
/* Recolhe os canais, contagens e categorias do guia publicado. Barato: o
 * guia ja publica tudo em memoria; e refeito por tela aberta, quando a janela
 * muda e a cada 2 s (a grade EPG chega depois da lista). A lista inteira e
 * percorrida: um canal bloqueado no meio nao corta o resto. */
/* A fonte escolhida pode sair do inventario ou ser desligada. Manter a chave
 * velha filtraria todos os canais e mostraria uma grade vazia; sem
 * correspondente ligado, volta para "todas". */
static void gv_fonte_validar(void){
  if(!gv_fonte[0])return;
  GuiaFonteSaude f;
  for(int i=0;guia_fonte_saude(i,&f);i++)if(f.chave&&!strcmp(f.chave,gv_fonte)&&guia_fonte_ligada(i))return;
  gv_fonte[0]=0;gv_off=gv_lin=gv_top=gd_cart_lin=0;gv_snap_force=1;
}

/* A ordem da ultima passada completa: gv_idx[k] e o canal cru da linha k do
 * filtro. Com ela, rolar, andar no horario e receber programacao copiam so as
 * GV_WIN linhas da janela. Numa lista de 25.558 canais a passada completa
 * parava o desenho por 360 ms na C9 a cada passo da Grade (31/12/2026). */
static int *gv_idx,gv_idx_cap,gv_idx_ok;
static unsigned gv_idx_lista;
static char gv_idx_grupo[sizeof gv_grupo],gv_idx_fonte[sizeof gv_fonte];
static int gv_snap_janela;   /* so a janela mudou: refaz as linhas, nao a lista */
static void gv_idx_por(int k,int raw){
  if(k>=gv_idx_cap){
    int novo=gv_idx_cap?gv_idx_cap*2:512;while(novo<=k)novo*=2;
    int *a=realloc(gv_idx,(size_t)novo*sizeof *a);
    if(!a){gv_idx_ok=0;return;}
    gv_idx=a;gv_idx_cap=novo;
  }
  gv_idx[k]=raw;
}
/* Bloqueios, liberacao por PIN e favoritos que valiam na ultima passada: mudou um, a lista
 * inteira tem de ser refeita ja, senao um nome bloqueado segue nos fixados. */
static G5Rules gv_idx_regras;
static G5Lease gv_idx_lib;
static unsigned gv_idx_favs;
static int gv_bloqueio_mudou(void){
  return gv_idx_favs!=guia_favoritos_revisao()||memcmp(&gv_idx_lib,&lease,sizeof lease)||memcmp(&gv_idx_regras,&rules,sizeof rules);
}
static int gv_idx_vale(void){
  return gv_idx_ok&&!gv_bloqueio_mudou()&&gv_idx_lista==guia_busca_revisao()&&!strcmp(gv_idx_grupo,gv_grupo)&&!strcmp(gv_idx_fonte,gv_fonte);
}
/* Refaz so as linhas da janela. 0 = a ordem guardada nao serve, e quem chamou
 * faz a passada completa. */
static int gv_copiar_janela(void){
  if(gv_snap_force||gv_foco_manter[0]||!gv_idx_vale()||gv_off<0||(gv_match>0&&gv_off>=gv_match))return 0;
  int n=gv_match-gv_off;if(n>GV_WIN)n=GV_WIN;if(n<0)n=0;
  EdremotoCanalEdicao ed;const char *id,*nome,*logo,*cat,*base;
  for(int k=0;k<n;k++)
    if(!guia_canal_campos(gv_idx[gv_off+k],&id,NULL,NULL,NULL,NULL)||(edremoto_obter_edicao(id,&ed)&&ed.oculto))return 0;
  for(int k=0;k<n;k++){
    int i=gv_idx[gv_off+k];
    guia_canal_campos(i,&id,&nome,&logo,&cat,&base);
    gv_copia(&gv_ch[k],i,id,nome,logo,cat,base,1);
  }
  /* O logotipo do fixado chega com a programacao, depois da lista. */
  for(int k=0;k<gv_npins;k++){
    int i=gv_pins[k].raw_idx;
    if(!guia_canal_campos(i,&id,&nome,&logo,&cat,&base)||strcmp(id,gv_pins[k].id)||(edremoto_obter_edicao(id,&ed)&&ed.oculto))return 0;
    gv_copia(&gv_pins[k],i,id,nome,logo,cat,base,0);
  }
  gv_n=n;gv_snap_janela=0;
  if(gv_lin>=gv_match)gv_lin=gv_match>0?gv_match-1:0;
  return 1;
}
/* Linha do filtro com este canal, -1 se nao ha. raw<0 aceita qualquer publicador de `base`. */
static int gv_idx_achar(const char *id,const char *base,int raw){
  const char *cid,*cbase;
  for(int k=0;k<gv_match;k++){
    if(raw>=0&&gv_idx[k]!=raw)continue;
    if(guia_canal_campos(gv_idx[k],&cid,NULL,NULL,NULL,&cbase)&&gv_mesma_linha(cid,cbase,id,base))return k;
  }
  return -1;
}
/* Categoria da passada em curso pelo ponteiro do nome: os canais da mesma
 * categoria apontam para o mesmo texto, e a busca linear fica para o primeiro. */
#define GV_CAT_MEMO 1024
static struct{const char *nome;int g;} gv_cat_memo[GV_CAT_MEMO];
static int gv_cat_de(const char *nome){
  unsigned m=((unsigned)((uintptr_t)nome>>3)*2654435761u)>>22;
  if(gv_cat_memo[m].nome==nome)return gv_cat_memo[m].g;
  int g;for(g=0;g<gv_cats;g++)if(!strcmp(gv_cat[g],nome))break;
  if(g==gv_cats){
    if(!gv_cat_cabe(g+1))return g;
    snprintf(gv_cat[g],sizeof gv_cat[g],"%s",nome);gv_cat_n[g]=0;gv_cats=g+1;
  }
  gv_cat_memo[m].nome=nome;gv_cat_memo[m].g=g;
  return g;
}

/* Os canais visiveis da ultima passada completa, com a categoria e as marcas de
 * cada um: trocar de categoria na faixa filtra daqui, sem reler a lista. */
typedef struct{int i;uint16_t g;uint8_t fav,oculto;}GVVis;
static GVVis *gv_vis;
static int gv_vis_n,gv_vis_cap,gv_vis_ok;
static void gv_vis_por(int i,int g,int fav,int oculto){
  if(gv_vis_n>=gv_vis_cap){
    int novo=gv_vis_cap?gv_vis_cap*2:512;
    GVVis *a=realloc(gv_vis,(size_t)novo*sizeof *a);
    if(!a){gv_vis_ok=0;return;}
    gv_vis=a;gv_vis_cap=novo;
  }
  if(g>UINT16_MAX){gv_vis_ok=0;return;}
  gv_vis[gv_vis_n++]=(GVVis){i,(uint16_t)g,(uint8_t)(fav!=0),(uint8_t)(oculto!=0)};
}
/* gv_grupo mudou e mais nada: refaz a ordem e copia a janela. 0 = quem chamou
 * faz a passada completa (Recentes, fonte escolhida, ordem do dono, lista nova). */
static int gv_refiltrar(void){
  char ord_id[1][96];
  if(gv_snap_force||gv_foco_manter[0]||!gv_vis_ok||!gv_idx_ok||!gv_total_n||gv_fonte[0]||gv_idx_fonte[0]||
     gv_idx_lista!=guia_busca_revisao()||gv_bloqueio_mudou()||!strcmp(gv_grupo,GV_RECENT)||
     strlen(gv_grupo)>=sizeof gv_grupo-1||edremoto_ordem(ord_id,1)>0)return 0;
  int fav=!strcmp(gv_grupo,GV_FAV),g=-1;
  if(gv_grupo[0]&&!fav){
    for(g=0;g<gv_cats;g++)if(!strcmp(gv_cat[g],gv_grupo))break;
    if(g==gv_cats)return 0;
  }
  gv_match=0;
  for(int v=0;v<gv_vis_n;v++){
    const GVVis *c=&gv_vis[v];
    if(!c->oculto&&(fav?c->fav:g<0||c->g==g))gv_idx_por(gv_match++,c->i);
  }
  if(!gv_idx_ok||(!gv_match&&!fav))return 0;
  memcpy(gv_idx_grupo,gv_grupo,sizeof gv_grupo);
  return gv_copiar_janela();
}
/* Conferencia parada: o que muda sem revisao (favorito, oculto, regra da fonte
 * vindos de fora) aparece no sinal da lista. Ele e refeito em fatias, poucas por
 * quadro, e so uma diferenca pede a passada completa. */
#ifndef GV_CONFERE_MS
#define GV_CONFERE_MS 10000u
#endif
static uint64_t gv_sinal,gv_conf_h;
static int gv_conf_i;
static uint64_t gv_sinal_mais(uint64_t h,uint64_t v){h=(h^v)*1099511628211ull;return h^(h>>29);}
static uint64_t gv_sinal_canal(uint64_t h,int i,const char *id,const char *nome,const char *cat,int fav,const EdremotoCanalEdicao *ed){
  h=gv_sinal_mais(h,(uint64_t)i<<2|(uint64_t)(fav!=0)<<1|(uint64_t)(ed&&ed->oculto));
  h=gv_sinal_mais(h,(uint64_t)(uintptr_t)id);
  h=gv_sinal_mais(h,(uint64_t)(uintptr_t)nome);
  h=gv_sinal_mais(h,(uint64_t)(uintptr_t)cat);
  if(ed)for(const char *p=ed->logo;*p;p++)h=gv_sinal_mais(h,(unsigned char)*p);
  return h;
}
static uint64_t gv_sinal_fim(uint64_t h){
  int rec[64],nr=guia_canais_recentes(rec,64);char ord[64][96];int no=edremoto_ordem(ord,64);
  h=gv_sinal_mais(h,(uint64_t)nr<<8|(uint64_t)no);
  for(int k=0;k<nr;k++)h=gv_sinal_mais(h,(uint64_t)rec[k]);
  for(int k=0;k<no;k++)for(const char *p=ord[k];*p;p++)h=gv_sinal_mais(h,(unsigned char)*p);
  return h;
}
/* 1 = a lista ja nao e a da ultima passada. */
static int gv_conferir_fatia(Uint32 agora,Uint32 *ult){
  static Uint32 antes;
  Uint32 dt=agora-antes;antes=agora;
  if(!gv_conf_i&&agora-*ult<GV_CONFERE_MS)return 0;
  int n=dt>48?2400:dt<16?800:(int)dt*50,fim=0;
  const char *id,*nome,*cat;EdremotoCanalEdicao ed;
  guia_lote(1);
  for(;n>0;n--,gv_conf_i++){
    if(!guia_canal_regra_campos(gv_conf_i,NULL,NULL,NULL,NULL,NULL)){fim=1;break;}
    if(!guia_canal_campos(gv_conf_i,&id,&nome,NULL,&cat,NULL))continue;
    int tem=edremoto_obter_edicao(id,&ed);
    gv_conf_h=gv_sinal_canal(gv_conf_h,gv_conf_i,id,nome,cat,guia_e_favorito(id),tem?&ed:NULL);
  }
  guia_lote(0);
  if(!fim)return 0;
  int mudou=gv_sinal_fim(gv_conf_h)!=gv_sinal;
  gv_conf_i=0;gv_conf_h=0;*ult=agora;
  return mudou;
}

static void gv_snapshot(void){
  static Uint32 ult,ult_janela,ult_cheia; static char ult_screen[48]; static unsigned ult_rev;
  Uint32 agora=SDL_GetTicks();
  unsigned rev=epg_revisao();
  int carregando=guia_epg_carregando();
  /* A lista mudou: passada completa, no maximo 4 vezes por segundo na carga.
   * So a programacao mudou, ou so a janela andou: refaz as linhas da janela.
   * Parado, a conferencia em fatias a cada 10 s cobre o que nao tem revisao. */
  static unsigned ult_lista;unsigned lista=guia_busca_revisao();
  gv_fonte_validar();
  /* Filtro vazio com lista carregada (Favoritos sem canal) tambem respeita o intervalo. */
  if((gv_n||gv_total_n) && !gv_snap_force && (lista==ult_lista||agora-ult_cheia<250u) && !strcmp(ult_screen,screen) && !gv_bloqueio_mudou()
     && !(lista==ult_lista&&gv_conferir_fatia(agora,&ult))){
    if(!gv_snap_janela&&agora-ult_janela<(rev!=ult_rev?250u:carregando?2000u:10000u))return;
    if(gv_copiar_janela()){ult_janela=agora;ult_rev=rev;return;}
  }
  int auto_refresh=!gv_snap_force&&gv_n>0&&!gv_foco_manter[0];
  if(auto_refresh){
    int idx=(!strcmp(gv_pagina,"cartoes")?gd_cart_lin:gv_lin)-gv_off;
    if(idx>=0&&idx<gv_n)gv_manter_linha(gv_ch[idx].id,gv_ch[idx].base);
  }
  if(gd_faixa_quadro)gd_faixa_quadro=1;
  gv_janela_revisao=lista;
  ult=ult_janela=ult_cheia=agora;gv_conf_i=0;gv_conf_h=gv_sinal=0;gv_vis_n=0;gv_vis_ok=1;ult_rev=rev;ult_lista=lista;gv_snap_force=gv_snap_janela=0;snprintf(ult_screen,sizeof ult_screen,"%s",screen);
  gv_n=0;gv_match=0;gv_npins=0;gv_favs=0;gv_recent_n=0;gv_cats=0;gv_cats_total=0;gv_total_n=0;
  gv_idx_favs=guia_favoritos_revisao();memcpy(&gv_idx_regras,&rules,sizeof rules);memcpy(&gv_idx_lib,&lease,sizeof lease);
  gv_idx_ok=1;gv_idx_lista=lista;memcpy(gv_idx_grupo,gv_grupo,sizeof gv_grupo);memcpy(gv_idx_fonte,gv_fonte,sizeof gv_fonte);
  memset(gv_cat_memo,0,sizeof gv_cat_memo);
  int rec_idx[64];gv_recent_n=guia_canais_recentes(rec_idx,64);
  int manter_pos=-1,copiar_de_novo=0;
  char ord_ids[64][96];int n_ord=strcmp(gv_grupo,GV_RECENT)?edremoto_ordem(ord_ids,64):0;
  const char *id,*nome,*logo,*cat,*base;
  EdremotoCanalEdicao ed;
  guia_lote(1);
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    if(!guia_canal_campos(i,&id,&nome,NULL,&cat,&base))continue;
    gv_total_n++;
    int tem=edremoto_obter_edicao(id,&ed),hidden=tem&&ed.oculto;
    const char *catv=(cat&&cat[0])?cat:i18n("Outros");
    int fav=guia_e_favorito(id);
    gv_sinal=gv_sinal_canal(gv_sinal,i,id,nome,cat,fav,tem?&ed:NULL);
    {
      int g=gv_cat_de(catv);
      gv_vis_por(i,g,fav,hidden);
      if(g<gv_cats)gv_cat_n[g]++;
      if(g<gv_cats && gv_cat_n[g]<=3)
        gv_cat_amostra[g][gv_cat_n[g]-1]=hidden||i>=UINT16_MAX?0:(uint16_t)(i+1);
    }
    if(fav&&!hidden){gv_favs++;
      if(gv_npins<6){guia_canal_campos(i,NULL,NULL,&logo,NULL,NULL);gv_copia(&gv_pins[gv_npins++],i,id,nome,logo,cat,base,0);}}
    if(!strcmp(gv_grupo,GV_RECENT)||hidden)continue;
    if(gv_fonte[0]&&strcmp(gv_fonte,guia_canal_fonte(i)))continue;
    if(!gv_filtra(id,catv))continue;
    if(n_ord>0){
      int in_ord=0;for(int o=0;o<n_ord;o++)if(!strcmp(id,ord_ids[o])){in_ord=1;break;}
      if(in_ord)continue;
    }
    if(!n_ord){
      int k=gv_match++;gv_idx_por(k,i);
      if(manter_pos<0&&gv_foco_manter[0]&&gv_mesma_linha(id,base,gv_foco_manter,gv_foco_base))manter_pos=k;
      if(k<gv_off||k>=gv_off+GV_WIN)continue;
      guia_canal_campos(i,NULL,NULL,&logo,NULL,NULL);
      gv_copia(&gv_ch[gv_n++],i,id,nome,logo,cat,base,1);
    }
  }
  if(n_ord>0&&strcmp(gv_grupo,GV_RECENT)){
    for(int o=0;o<n_ord;o++){
      for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
        if(!guia_canal_campos(i,&id,&nome,&logo,&cat,&base)||strcmp(id,ord_ids[o]))continue;
        if(edremoto_obter_edicao(id,&ed)&&ed.oculto)break;
        const char *catv=(cat&&cat[0])?cat:i18n("Outros");
        if(gv_fonte[0]&&strcmp(gv_fonte,guia_canal_fonte(i)))continue;
        if(!gv_filtra(id,catv))break;
        int k=gv_match++;gv_idx_por(k,i);
        if(manter_pos<0&&gv_foco_manter[0]&&gv_mesma_linha(id,base,gv_foco_manter,gv_foco_base))manter_pos=k;
        if(k>=gv_off&&k<gv_off+GV_WIN)gv_copia(&gv_ch[gv_n++],i,id,nome,logo,cat,base,1);
        break;
      }
    }
    for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
      if(!guia_canal_campos(i,&id,&nome,&logo,&cat,&base))continue;
      if(edremoto_obter_edicao(id,&ed)&&ed.oculto)continue;
      int in_ord=0;for(int o=0;o<n_ord;o++)if(!strcmp(id,ord_ids[o])){in_ord=1;break;}
      if(in_ord)continue;
      const char *catv=(cat&&cat[0])?cat:i18n("Outros");
      if(gv_fonte[0]&&strcmp(gv_fonte,guia_canal_fonte(i)))continue;
      if(!gv_filtra(id,catv))continue;
      int k=gv_match++;gv_idx_por(k,i);
      if(manter_pos<0&&gv_foco_manter[0]&&gv_mesma_linha(id,base,gv_foco_manter,gv_foco_base))manter_pos=k;
      if(k<gv_off||k>=gv_off+GV_WIN)continue;
      gv_copia(&gv_ch[gv_n++],i,id,nome,logo,cat,base,1);
    }
  }
  if(!strcmp(gv_grupo,GV_RECENT)){
    for(int r=0;r<gv_recent_n;r++){
      int idx=rec_idx[r];
      if(!guia_canal_campos(idx,&id,&nome,&logo,&cat,&base))continue;
      if(edremoto_obter_edicao(id,&ed)&&ed.oculto)continue;
      if(gv_fonte[0]&&strcmp(gv_fonte,guia_canal_fonte(idx)))continue;
      int k=gv_match++;gv_idx_por(k,idx);
      if(manter_pos<0&&gv_foco_manter[0]&&gv_mesma_linha(id,base,gv_foco_manter,gv_foco_base))manter_pos=k;
      if(k<gv_off||k>=gv_off+GV_WIN)continue;
      gv_copia(&gv_ch[gv_n++],idx,id,nome,logo,cat,base,1);
    }
  }
  guia_lote(0);
  gv_sinal=gv_sinal_fim(gv_sinal);
  if(gv_foco_manter[0]){
    if(manter_pos>=0){
      gv_lin=manter_pos;
      int cartoes=!strcmp(gv_pagina,"cartoes");
      int dentro=cartoes?manter_pos>=gv_off&&manter_pos<gv_off+4:manter_pos>=gv_off&&manter_pos<gv_off+GV_WIN;
      if(cartoes)gd_cart_lin=manter_pos;
      if(!dentro){
        gv_off=manter_pos-(cartoes?3:GV_WIN/3);if(gv_off<0)gv_off=0;
        copiar_de_novo=1;
      }
    }
    gv_foco_manter[0]=gv_foco_base[0]=0;
  }
  gv_cats_total=gv_cats;
  /* G-13: categoria nomeada do provedor que esvaziou apos refresh volta para todos os canais. */
  if(gv_grupo[0]&&strcmp(gv_grupo,GV_FAV)&&strcmp(gv_grupo,GV_RECENT)&&gv_match==0&&gv_total_n>0){
    gv_grupo[0]=0;gv_off=gv_lin=gv_top=gd_cart_lin=0;gv_snap_force=1;gv_snapshot();return;
  }
  if(gv_lin>=gv_match)gv_lin=gv_match>0?gv_match-1:0;
  if(copiar_de_novo){gv_snap_force=1;gv_snapshot();return;}
  if(!strcmp(gv_pagina,"cartoes")){
    if(gd_cart_lin<0)gd_cart_lin=0;
    else if(gd_cart_lin>=gv_match)gd_cart_lin=gv_match>0?gv_match-1:0;
    if(gv_match>0&&gv_off>=gv_match){
      /* Recuperacao de janela invalida: como Cartoes desenha so quatro canais
       * do topo, o inicio tambem precisa deixar o foco entre essas linhas. */
      int foco=gd_cart_lin<gv_match?gd_cart_lin:gv_match-1;
      int off=foco-3;
      if(off<0)off=0;
      else if(off>gv_match-1)off=gv_match-1;
      gv_off=off;gv_lin=gd_cart_lin=foco;
      gv_snap_force=1;gv_snapshot();return;
    }
  }
}
/* So gv_off mudou. */
static void gv_snapshot_mover(void){
  if(gv_copiar_janela())return;
  gv_snap_force=1;gv_snapshot();
}
/* Cartoes desenha quatro canais por vez. Como `gv_off` tambem e o inicio da
 * janela copiada, revelar uma linha fora dessas quatro desloca os dois. */
static void gk_tocar(int id);
static int gk_tem(void),gk_linhas(void),gk_pagina(void),gk_seta(SDL_Keycode k),gk_voltar(void);
static void gd_cart_revelar_linha(void){
  if(strcmp(gv_pagina,"cartoes"))return;
  if(gv_match<1){gd_cart_lin=gv_lin=gv_off=0;return;}
  if(gd_cart_lin<0)gd_cart_lin=0;
  else if(gd_cart_lin>=gv_match)gd_cart_lin=gv_match-1;
  int off=gd_topo(gv_off,gd_cart_lin,gk_tem()?gk_linhas():4,gv_match,1);
  gv_lin=gd_cart_lin;
  if(off!=gv_off){gv_off=off;gv_snapshot_mover();}
}
/* Mantem o foco dentro da janela copiada (recentra e refaz a copia). */
static void gv_janela(void){
  if(!strcmp(gv_pagina,"cartoes"))return;   /* Cartoes mostra sempre o topo da janela preservada */
  if(gv_lin<0)gv_lin=0;
  if(gv_n&&gv_lin>=gv_off+2&&(gv_lin<gv_off+gv_n-2||gv_off+gv_n>=gv_match))return;
  if(!gv_n&&!gv_match)return;
  int off=gv_lin-GV_WIN/3;if(off<0)off=0;
  if(off!=gv_off||!gv_n){gv_off=off;gv_snapshot_mover();}
}
static GVCh *gv_focus(void){return gv_lin>=gv_off&&gv_lin<gv_off+gv_n?&gv_ch[gv_lin-gv_off]:NULL;}
/* Instante que o foco aponta: o programa escolhido com DIREITA/ESQUERDA, ou
 * agora (no Rever, o ultimo que ja terminou). */
static time_t gv_tempo(void){return gv_tfoc?gv_tfoc:time(NULL);}
static EpgProg *gv_prog(GVCh *c){
  if(!c||!c->np)return NULL;
  time_t t=gv_tempo();
  if(gv_past()&&!gv_tfoc){EpgProg *u=NULL;for(int i=0;i<c->np;i++)if(c->p[i].fim<=t)u=&c->p[i];if(u)return u;}
  for(int i=0;i<c->np;i++)if(c->p[i].ini<=t&&t<c->p[i].fim)return &c->p[i];
  for(int i=0;i<c->np;i++)if(c->p[i].ini>t)return &c->p[i];
  return NULL;
}
/* Selo de qualidade so quando o nome do provedor diz; nada inventado. */
static const char *gv_quali(const char *nome){
  int h=nv_res_do_texto(nome);
  return h>=2160?"4K":h>=1080?"FHD":h>=720?"HD":h>0?"SD":"";
}
/* Primeira letra do nome (UTF-8 inteiro), como o azulejo do mock. */
static void gv_iniciais(const char *nome,char *dst,size_t n){
  while(*nome==' ')nome++;
  size_t l=1;
  if((unsigned char)*nome>=0xC0){while(nome[l]&&((unsigned char)nome[l]&0xC0)==0x80)l++;}
  if(!*nome)l=0;
  if(l>n-1)l=n-1;
  memcpy(dst,nome,l);dst[l]=0;
  if(l==1)dst[0]=(char)toupper((unsigned char)dst[0]);
}

/* --- pecas visuais do guia v5 -------------------------------------------- */
/* Folhas e modais por cima da pagina: a pagina de baixo perde o foco. */
static int gv_overlay_nome(const char *s){
  return !strcmp(s,"numero")||!strcmp(s,"opcoes")||!strcmp(s,"canal-opcoes")
    ||!strcmp(s,"vincular-epg")||!strcmp(s,"busca-tv")||!strcmp(s,"dvr-lista")||!strcmp(s,"dvr-gravar")||!strcmp(s,"dvr-regras")||!strcmp(s,"arquivo")||!strcmp(s,"edremoto-tv")
    ||!strcmp(s,"ajustes")||!strcmp(s,"pastas")||!strncmp(s,"epg-",4)||!strcmp(s,"erros")
    ||!strcmp(s,"fontes-erro")||!strcmp(s,"esportes-ajustes")||!strcmp(s,"esportes-onde-assistir");
}
static int gv_overlay(void){return gv_overlay_nome(screen);}
/* Telas cujo D-pad e a ordem espacial dos controles desenhados. */
static int gv_lista(void){return gv_overlay()||!gv_total_n||!strcmp(screen,"vazio")||gv_sports();}

/* --- movimento: o foco desliza, a grade rola, folhas e paginas entram ------- */
static float gv_folha_t=1,gv_pag_t=1;
static char gv_pag_de[48];static float gv_pag_ms=1e3f,gv_pag_copia_ms=1e3f;   /* pagina que sai na troca */
static float gv_rol,gv_rol_v,gv_tmin,gv_tmin_v;
static int gv_reg;          /* controles desenhados agora entram no D-pad */
/* Back history: each sheet over a sheet keeps the one below and its focus;
 * the page keeps its focus while a sheet or a v5 page is open. */
typedef struct{char nome[48];int foco;}GVNivel;
static GVNivel gv_pilha[6];static int gv_npilha,gv_pfoco=-1,gv_saida_foco;
static void gv_registra(int id,float x,float y,float w,float h){if(gv_reg)reg_focus(id,x,y,w,h);}
/* Regra unica de foco (lib 09/12): linha, celula e cartao do Guia ganham o
 * anel $text-primary de 2 px sobre a superficie de foco. */
static void gv_linha_foco(GfxRect r,float raioPx,float a){
  plrui_linha_foco(r,raioPx,a);
  /* Com o contorno ligado quem traca e o vidro; o Solido nao traca sozinho. */
  if(a>.002f&&r.h>0&&!(ajustes_vidro()&&ajustes_vidro_contorno()))gfx_anel(r,raioPx/r.h,2.0f,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),GFX_TOK_A(NV_C_TEXT_PRIMARY)*a);
}
static int gv_btn_foc(int id){
  if(!strcmp(screen,"parental-pin"))return !sem_foco&&nav<0&&focus==id;
  if(!gv_is(screen))return id>=1100&&id<1108?nav>=0&&nav==id-1100:!sem_foco&&nav<0&&focus==id;
  if(focus!=id||sem_foco)return 0;
  if(gv_lista())return gv_reg;
  return gv_zone==2||gv_zone==5||gv_zone==7||gv_zone==8;
}

static void gv_label(TxtEstilo st,const char *t,float x,float y,float w,int dim){
  if(st==TXT_TITULO2)st=TXT_V2_A3TIT;
  if(st==TXT_HEADLINE)st=TXT_V2_GRUPO;
  TxtLinha l=txt_linha_corta_bruta(st,t,dim?154:243,dim?156:242,dim?158:239,255,w);txt_desenhar(l,x,y);
}
/* Chip (DESIGN 5): repouso branco 8% / #24262C, ligado = acento 22% com texto
 * no acento, foco = pilula cheia no acento com a tinta de contraste. */
static void gv_tinta(float f,int sel,float *cr,float *cg,float *cb){
  float t=gv_pilula_tinta(),v=gv_ff_tinta(f);
  if(sel)ajustes_acento(cr,cg,cb);
  else{*cr=.953f;*cg=.949f;*cb=.937f;}
  *cr=anim_mistura(*cr,t,v);*cg=anim_mistura(*cg,t,v);*cb=anim_mistura(*cb,t,v);
}
static void gv_fundo_ctrl(GfxRect r,int sel){
  if(sel){float ar,ag,ab;ajustes_acento(&ar,&ag,&ab);gfx_cor(r,.5f,ar,ag,ab,.22f);return;}
  if(ajustes_vidro())gfx_cor(r,.5f,1,1,1,T21_CHIP_REST);else gfx_cor(r,.5f,.141f,.149f,.173f,1);
}
static void gv_button(int id,const char *text,const char *icon,float x,float y,float w,int lit,int small){
  float h=small?50.0f:56.0f,f=gv_ff(id),ax=x,ay=y;GfxRect r=gv_ff_ceder((GfxRect){x,y,w,h},f);float cr,cg,cb;
  x=r.x;y=r.y;
  if(f<1){if(lit)gv_fundo_ctrl(r,1);else plrui_botao_repouso(r,1);}
  gv_pilula_foco(r,f);
  gv_tinta(f,lit,&cr,&cg,&cb);
  if(icon&&*icon)gfx_icone((GfxRect){x+18,y+(h-25)/2,25,25},icon,cr,cg,cb,1);
  {TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_CORPO,text,255,255,255,255,w-(icon?70:44));
   txt_desenhar_tom(l,icon?x+50:x+(w-(float)l.w)/2,y+(h-(float)l.h)/2,cr,cg,cb,1);}
  x=ax;y=ay;
  ponteiro_alvo(x,y,w,h,point_focus,point_activate,id,0);
  gv_registra(id,x,y,w,h);
}
static int gv_sem_veu;      /* the screen draws the one veil under the sheets */
static void gv_dim(float top,float a){
  if(gv_sem_veu)return;
  int options=!strcmp(screen,"ajustes")||(!strcmp(gv_sai,"ajustes")&&gv_sai_t>0);
  gfx_cor((GfxRect){0,top,options?NV_LAYOUT_REAL_W:1920,(options?NV_LAYOUT_REAL_H:1080)-top},0,0,0,0,fminf(a,T21_VEIL)*gv_veu_t);
}

/* --- barra de cima das paginas v5 fora do Guia (setup, fontes, VOD) --------- */
static void gv_topbar(void){
  gv_label(TXT_ILHA_TITULO,i18n("Guia TV"),GV_X,GV_TOP_Y+4,210,0);
  const char *names[]={"Grade","Cartões","Esportes","Filmes e séries"};
  const char *icons[]={"aj_layout-list","aj_layout-dashboard","aj_activity","aj_film"};
  int g=gv_is(screen),ativa=!g?(!strncmp(screen,"vod-",4)?3:-1):gv_sports()?2:!strcmp(gv_pagina,"cartoes")?1:0;
  float ws[4],tw=8,x=GV_X+240;
  for(int i=0;i<4;i++){ws[i]=(float)txt_linha(TXT_ILHA_CORPO,names[i],243,242,239,255).w+76;tw+=ws[i]+(i?4:0);}
  /* Seletor segmentado (DESIGN 5): trilho 5%, aba ativa 14%, foco no acento. */
  if(ajustes_vidro())gfx_cor((GfxRect){x,GV_TOP_Y,tw,GV_TOP_H},.5f,1,1,1,T21_SEG_TRACK);
  else gfx_cor((GfxRect){x,GV_TOP_Y,tw,GV_TOP_H},.5f,.114f,.118f,.137f,1);
  x+=4;
  for(int i=0;i<4;i++){
    GfxRect r={x,GV_TOP_Y+4,ws[i],GV_TOP_H-8};
    int on=i==ativa;float f=gv_ff_de(gv_ff_dono(1100+i),1100+i,g?gv_btn_foc(1100+i):nav==i);
    if(on&&f<1){if(ajustes_vidro())gfx_cor(r,.5f,1,1,1,T21_SEG_SELECTED);else gfx_cor(r,.5f,GFX_TOK_RGB(NV_C_SOLID_SEG_ON),1);}
    gv_pilula_foco(r,f);
    float c=anim_mistura(on?.953f:.62f,gv_pilula_tinta(),gv_ff_tinta(f));
    int quiet_vod=!g&&ativa==3&&on;
    if(!quiet_vod)gfx_icone((GfxRect){x+18,GV_TOP_Y+14,28,28},icons[i],c,c,c,1);
    {TxtLinha l=txt_linha_corta(TXT_ILHA_CORPO,names[i],255,255,255,255,ws[i]-66);
     txt_desenhar_tom(l,quiet_vod?x+(ws[i]-l.w)/2:x+54,GV_TOP_Y+(GV_TOP_H-(float)l.h)/2,c,c,c,1);}
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,1100+i,0);
    gv_registra(1100+i,r.x,r.y,r.w,r.h);
    x+=ws[i]+4;
  }
  gv_button(1104,i18n("Buscar"),"aj_search",GV_X,GV_CHIP_Y,160,0,0);
  gv_button(1105,i18n("Opções"),"aj_sliders-horizontal",GV_X+172,GV_CHIP_Y,170,0,0);
  gv_button(1106,i18n("Multiview"),"aj_layout-dashboard",GV_X+354,GV_CHIP_Y,190,0,0);
  gv_button(1107,i18n("Minha noite"),"aj_tv-minimal-play",GV_X+556,GV_CHIP_Y,230,0,0);
  time_t now=time(NULL);struct tm tm;localtime_r(&now,&tm);char clock[16];hora_tela(clock,sizeof clock,&tm);
  gv_label(TXT_ILHA_NOME,clock,1826,GV_TOP_Y+12,90,0);
}
/* --- barra lateral: Biblioteca e Categorias ------------------------------ */
/* Ordem do D-pad na lateral: 2-3 Biblioteca, 6-13 categorias. */
#define GV_SB_N (6+GV_NCAT)
/* gv_sb carries the absolute category index (6+i); gv_cat_off picks the
 * eight rows that are drawn. The D-pad scrolls the window under the focus. */
static int gv_sb_tem(int idx){return (idx>=2&&idx<=5)||(idx>=6&&idx<6+gv_cats);}
static void gv_cat_scroll(void){
  int sel=gv_sb>=6?gv_sb-6:0;
  if(sel<gv_cat_off)gv_cat_off=sel;
  if(sel>=gv_cat_off+GV_CAT_WIN)gv_cat_off=sel-GV_CAT_WIN+1;
  if(gv_cat_off>gv_cats-GV_CAT_WIN)gv_cat_off=gv_cats>GV_CAT_WIN?gv_cats-GV_CAT_WIN:0;
}
static const char *gv_cat_icone(const char *n){
  /* Icones da prancha (G-12/G-13): trofeu, jornal, rosto infantil, antena. */
  if(strstr(n,"sport")||strstr(n,"Sport")||strstr(n,"SPORT")||strstr(n,"ESPORT"))return "aj_trophy";
  if(strstr(n,"otíc")||strstr(n,"OTÍC")||strstr(n,"News")||strstr(n,"news")||strstr(n,"NEWS"))return "aj_newspaper";
  if(strstr(n,"Kid")||strstr(n,"KID")||strstr(n,"Infant")||strstr(n,"INFANT"))return "aj_baby";
  if(strstr(n,"Free")||strstr(n,"Abert")||strstr(n,"ABERT"))return "aj_radio-tower";
  if(strstr(n,"Film")||strstr(n,"film")||strstr(n,"Cine")||strstr(n,"Movie"))return "aj_film";
  if(strstr(n,"Adult")||strstr(n,"adult")||strstr(n,"XXX"))return "aj_eye-off";
  return "aj_tv-minimal-play";
}
static int gv_sb_foc(void){
  if(gv_side_open)return gv_sb;
  if(gv_sports()&&gv_reg)return focus>=1302&&focus<1305?focus-1300:focus>=1320&&focus<1320+gv_cats?focus-1314:-1;
  return gv_zone==3&&!gv_overlay()?gv_sb:-1;
}

/* --- heroi e previa (o desenho mora em guiav5_doca.inc) --------------------- */
/* The preview fills the screen: the guide is a glass dock over the video. */
static GfxRect gv_preview_rect(void){return (GfxRect){0,0,NV_TELA_W,NV_TELA_H};}
static float gv_progresso(const EpgProg *p){
  if(!p||p->fim<=p->ini)return 0;
  return anim_clamp((float)(time(NULL)-p->ini)/(float)(p->fim-p->ini),0,1);
}
static GVCh *gv_canal_cartao(void){return gv_card>=gv_off&&gv_card<gv_off+gv_n?&gv_ch[gv_card-gv_off]:gv_focus();}
/* The now-watching card owns the playing identity, independently of grid focus
 * and filters. Cache the inventory index, validating it after publication. */
static GVCh *gv_hero_channel(GVCh *selected){
  static GVCh watching;static int index=-1;
  if(!guia_preview_no_ar())return selected;
  const char *id=guia_canal_grupo_id(player_id_canal()),*cid,*name,*logo,*group,*base;
  const char *origem=guia_preview_origem();
  if(!guia_canal_campos(index,&cid,&name,&logo,&group,&base)||strcmp(cid,id)||strcmp(base,origem)){
    for(index=0;guia_canal_regra_campos(index,NULL,NULL,NULL,NULL,NULL);index++)
      if(guia_canal_campos(index,&cid,&name,&logo,&group,&base)&&!strcmp(cid,id)&&!strcmp(base,origem))break;
    if(!guia_canal_campos(index,&cid,&name,&logo,&group,&base))return NULL;
  }
  gv_copia(&watching,index,cid,name,logo,group,base,1);
  return &watching;
}
static int gv_proximo_apos(const char *id,const EpgProg *p,EpgProg *out){
  time_t now=time(NULL),ref=(p&&p->ini>now)?p->ini:now;
  for(int i=0;i<8;i++){
    if(!guia_programa_proximo(id,ref,i,out))return 0;
    if(!p)return 1;
    if(out->fim<=p->fim)continue;
    if(p->titulo&&out->titulo&&!strcmp(out->titulo,p->titulo)&&out->ini<p->fim)continue;
    if(out->ini<=p->ini)continue;
    return 1;
  }
  return 0;
}
/* --- canais fixados (os favoritos, na ordem do guia) ---------------------- */
/* Ir para canal fora da janela: canal da linha cuja previa automatica fica
 * travada ate o foco mudar de canal (ou o Guia reabrir/filtrar). */
static char gv_prev_trava[80];
static GVCh *gv_pin_ch(int i){return i>=0&&i<gv_npins?&gv_pins[i]:NULL;}
static GVCh *gv_canal_focado(void){
  if(gv_zone==1)return gv_pin_ch(gv_pin);
  /* Cartoes na TV: com o foco nas categorias o cartao aberto continua sendo o canal. */
  if(gv_zone==6)return (gd_cart_lado||gk_pagina())&&gd_cart_lin>=gv_off&&gd_cart_lin<gv_off+gv_n?&gv_ch[gd_cart_lin-gv_off]:NULL;
  return gv_focus();
}
static GVCh *gv_canal_focado_ou_primeiro(void){GVCh *c=gv_canal_focado();return c?c:gv_n?&gv_ch[0]:NULL;}
/* --- faixa de erro das fontes (fontes-erro) -------------------------------- */
/* The first enabled source whose last fetch failed. A source the owner turned
 * off and a list still fresh on disk are not failures. */
static int gv_fonte_falha(GuiaFonteSaude *f){
  for(int i=0;guia_fonte_saude(i,f);i++)if(guia_fonte_ligada(i)&&(f->saude==LTV_SAUDE_FORA||f->semResposta))return 1;
  return 0;
}

/* --- folhas (sheets) do guia principal ------------------------------------- */
/* Ilha da folha (DESIGN 2): material da ilha, raio 28, sem contorno. */
static float gv_sheet_base(float x,float y,float w,float h){
  t21_ilha_folha((GfxRect){x,y,w,h},T21_R_SHEET,1);return x+32;
}
static void gv_sheet_head(float x,float y,const char *title,const char *sub){
  gv_label(TXT_TITULO2,title,x,y,900,0);
  gv_label(TXT_ILHA_CORPO,sub,x,y+58,1200,1);
}
/* Linha de folha: so a focada ganha superficie (plrui_linha_foco). */
static void gv_opt(int id,const char *icon,const char *name,const char *sub,float x,float y,float w,int h){
  GfxRect r={x,y,w,h};float rr=20.0f/h,f=gv_ff(id);
  if(ajustes_vidro())gfx_cor(r,rr,1,1,1,.05f*(1-f));else if(f<1)gfx_cor(r,rr,GFX_TOK_RGB(NV_C_SOLID_SEG),1);
  gv_linha_foco(r,20,f);
  gfx_icone((GfxRect){x+20,y+(h-25)/2,25,25},icon,.953f,.949f,.937f,1);
  if(sub){gv_label(TXT_ILHA_NOME,name,x+60,y+(h-54)/2,w-80,0);gv_label(TXT_ILHA_SUB,sub,x+60,y+(h-54)/2+30,w-80,1);}
  else{TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_NOME,name,243,242,239,255,w-80);txt_desenhar(l,x+60,y+(h-(float)l.h)/2);}
  ponteiro_alvo(x,y,w,h,point_focus,point_activate,id,0);
  gv_registra(id,x,y,w,h);
}
/* Ir para o numero: igual primeiro, senao o primeiro que comeca com os
 * digitos; a lista inteira, nao so a janela copiada. */
static int gv_numero_alvo(const char **id_out,const char **nome_out){
  int pref=-1,n=(int)strlen(gv_numero);const char *id,*nome,*pid=NULL,*pnome=NULL;
  if(!n)return -1;
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL))continue;
    if(gv_fonte[0]&&strcmp(gv_fonte,guia_canal_fonte(i)))continue;
    char nn[24];snprintf(nn,sizeof nn,"%d",gv_num_de(i));
    if(!strcmp(nn,gv_numero)){if(id_out)*id_out=id;if(nome_out)*nome_out=nome;return i;}
    if(pref<0&&!strncmp(nn,gv_numero,(size_t)n)){pref=i;pid=id;pnome=nome;}
  }
  if(pref>=0){if(id_out)*id_out=pid;if(nome_out)*nome_out=pnome;}
  return pref;
}
static int gv_epg_sug[3],gv_epg_nsug;
/* Options owns its list navigation and nested pickers; the guide stays behind it. */
static int gv_aj_sub,gv_aj_source_off;
static float gv_aj_scroll;
static GfxRect gv_aj_body;
#ifdef NV_TOUCH_UI
static ToqueRolagem gv_aj_touch;
static int gv_aj_rolar(const PonteiroRolagem *e){return !strcmp(screen,"ajustes")&&toquerol_evento(&gv_aj_touch,e);}
#endif
static float gv_aj_scale(void){return layout_modo_mobile()?1.6f:1;}
static void gv_aj_target(int id,GfxRect r){
  if(!gv_reg)return;
  if(id!=1936){
    float bottom=fminf(r.y+r.h,gv_aj_body.y+gv_aj_body.h);
    r.y=fmaxf(r.y,gv_aj_body.y);r.h=bottom-r.y;if(r.h<=0)return;
  }
  float k=gv_aj_scale();r.x*=k;r.y*=k;r.w*=k;r.h*=k;
  ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);gv_registra(id,r.x,r.y,r.w,r.h);
}
static const int gv_aj_ids[]={1936,1940,1944,1945,1947,1948,1949,1937,1938,1939,1959};
static const char *gv_aj_title(int sub){
  if(sub==1962)return i18n("Setas no canal");
  return i18n(sub==1944?"Quando iniciar a prévia":sub==1947?"Alcance do guia":sub==1937?"Gerenciar fontes":sub==1949?"Saúde do EPG":"Opções da grade");
}
static int gv_aj_selected(int sub){
  if(sub==1962)return canallista_setas_canal()?1964:1963;
  return sub==1944?(ajustes_guia_previa_destacar()?1943:1944):sub==1947?(ajustes_guia_dias()==7?1958:ajustes_guia_dias()==3?1947:1946):sub==1937?1955:1975;
}
static void gd_folha_troca_iniciar(const char *ant);
static int gd_ilha_troca;
/* Na TV a escolha troca dentro da mesma Ilha: a altura anda e o conteudo
 * novo entra, como nas outras trocas de folha. */
static void gv_aj_troca(void){if(layout_tv_ativo()){gd_folha_troca_iniciar(NULL);gd_ilha_troca=1;}}
static void gv_aj_back(void){
  gv_aj_troca();
  focus=gv_aj_sub;gv_aj_sub=0;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&gv_aj_touch);
#endif
}
static void gv_aj_open(int id){
  gv_aj_troca();
  gv_aj_sub=id;gv_aj_source_off=0;gv_aj_scroll=0;focus=gv_aj_selected(id);
#ifdef NV_TOUCH_UI
  toquerol_limpar(&gv_aj_touch);
#endif
  GuiaFonteSaude source;if((id==1937||id==1949)&&guia_fonte_saude(0,&source))focus=1985;
}
static void gv_aj_row(int id,const char *icon,const char *title,const char *caption,const char *value,int toggle,int selected,float x,float y,float w){
  GfxRect r={x,y,w,64};
  float f=gv_ff(id);
  gv_linha_foco(r,T21_R_ROW,f);
  gfx_icone((GfxRect){x+18,y+19,26,26},icon,.953f,.949f,.937f,.65f+.35f*f);
  float tail=toggle>=0?78:value?fminf(w*.36f,280):48;
  float tw=w-92-tail;
  TxtLinha t=txt_linha_corta_bruta(TXT_ILHA_NOME,title,243,242,239,255,tw);
  if(layout_modo_mobile()&&!caption&&txt_linha_bruta(TXT_ILHA_NOME,title,243,242,239,255).w>tw)
    txt_bloco_bruto(TXT_ILHA_NOME,title,243,242,239,x+60,y+6,tw,26,1,2);
  else txt_desenhar(t,x+60,y+(caption?9:(64-t.h)/2));
  if(caption)gv_label(TXT_ILHA_APOIO,caption,x+60,y+38,tw,1);
  if(toggle>=0){
    static float on[9],velocity[9];static int ready;
    int i=id==1940?0:id==1945?1:id>=1985&&id<1991?3+id-1985:2;
    if(!ready){on[0]=guia_preview_ligado();on[1]=ajustes_guia_previa_sem_som();on[2]=ajustes_vidro();ready=1;}
    if(gv_reg)on[i]=anim_mola2(&velocity[i],on[i],toggle,gv_dt,T21_FOCO);
    ajustes_ui_interruptor(x+w-20,y+32,on[i],1);
  }else{
    if(value){TxtLinha v=txt_linha_corta_bruta(TXT_ILHA_SUB,value,154,156,158,255,tail-34);txt_desenhar(v,x+w-48-v.w,y+(64-v.h)/2);}
    if(selected||!gv_aj_sub||gv_aj_sub==1937||gv_aj_sub==1949)
      gfx_icone((GfxRect){x+w-36,y+22,20,20},selected?"aj_check":"aj_chevron-right",.75f,.76f,.78f,1);
  }
  gv_aj_target(id,r);
}
static void gv_ajustes_sheet(void){
  gv_dim(0,.42f);
  float k=gv_aj_scale(),sw=NV_LAYOUT_REAL_W/k,sh=NV_LAYOUT_REAL_H/k;
  float w=fminf(1040,sw-(nv_inset_e+nv_inset_d)/k-48);
  float h=fminf(1000,sh-(nv_inset_t+nv_inset_b)/k-48);
  float x=(sw+(nv_inset_e-nv_inset_d)/k-w)/2,y=(sh+(nv_inset_t-nv_inset_b)/k-h)/2;
  t21_ilha_folha((GfxRect){x,y,w,h},T21_R_MODAL,1);
  x+=32;w-=64;
  plrui_kicker(i18n("Guia TV"),x,y+30,154,156,158,1);
  gv_label(TXT_ILHA_TITULO,gv_aj_title(gv_aj_sub),x,y+64,w-80,0);
  /* Header disc is the only action above the list: Up reaches it, Back closes. */
  GfxRect back={x+w-56,y+30,56,56};
  float bf=gv_ff(1936),ink=anim_mistura(.953f,gv_pilula_tinta(),gv_ff_tinta(bf));
  if(bf<1)plrui_botao_repouso(back,1);
  gv_pilula_foco(back,bf);
  gfx_icone((GfxRect){back.x+16,back.y+16,24,24},gv_aj_sub?"aj_arrow-left":"aj_x",ink,ink,ink,1);
  if(gv_reg)ponteiro_camada();
  gv_aj_target(1936,back);
  gv_aj_body=(GfxRect){x,y+124,w,h-144};
  float end=gv_aj_sub?(gv_aj_sub==1937||gv_aj_sub==1949?852:gv_aj_sub==1947?476:410):980;
  float limit=fmaxf(0,end-124-gv_aj_body.h),fy=-1;
  if(!gv_aj_sub){
    const float rows[]={0,162,232,302,434,504,636,706,776,846,916};
    for(int i=1;i<11;i++)if(gv_aj_ids[i]==focus)fy=rows[i];
  }else if(gv_aj_sub==1944||gv_aj_sub==1947){
    int first=gv_aj_sub==1944?1943:1946;
    if(focus==first||focus==first+1)fy=194+(focus-first)*76;
    else if(gv_aj_sub==1947&&focus==1958)fy=194+2*76;
  }else if(focus>=1985&&focus<1991)fy=194+(focus-1985)*76;
  else if(focus==1955||focus==1975)fy=688;
  else if(focus==1956||focus==1957)fy=788;
  int reveal=1;
#ifdef NV_TOUCH_UI
  toquerol_vincular(&gv_aj_touch,gv_aj_body,k,0,limit,1,&gv_aj_scroll);
  reveal=!toquerol_livre(&gv_aj_touch);
  if(gv_reg)ponteiro_rolagem(gv_aj_rolar);
#endif
  if(reveal&&fy>=0){
    gv_aj_scroll=fmaxf(gv_aj_scroll,fy+64-124-gv_aj_body.h);
    gv_aj_scroll=fminf(gv_aj_scroll,fy-124);
  }
  gv_aj_scroll=fmaxf(0,fminf(gv_aj_scroll,limit));
  GfxRecorteAnt clip=gfx_recorte_dentro(x,gv_aj_body.y,w,gv_aj_body.h);
  y-=gv_aj_scroll;
  if(gv_aj_sub){
    gv_label(TXT_ILHA_SUB,i18n("Opções da grade"),x,y+124,w,1);
    gfx_cor((GfxRect){x,y+165,w,1},0,1,1,1,.08f);
    int sub=gv_aj_sub,sel=gv_aj_selected(sub);
    if(sub==1944||sub==1947){
      const char *a=sub==1944?"Ao destacar":"Um dia";
      const char *b=sub==1944?"Ao selecionar":"Três dias";
      const char *c=sub==1947?"7 dias":NULL;
      int first=sub==1944?1943:1946;
      gv_aj_row(first,"aj_monitor",i18n(a),NULL,NULL,-1,sel==first,x,y+194,w);
      gv_aj_row(first+1,"aj_monitor",i18n(b),NULL,NULL,-1,sel==first+1,x,y+270,w);
      if(c) gv_aj_row(1958,"aj_monitor",i18n(c),NULL,NULL,-1,sel==1958,x,y+346,w);
      gv_label(TXT_ILHA_SUB,i18n(sub==1947?"Menos dias usam menos memória.":"Escolha quando um vídeo começa."),x+18,y+(sub==1947?426:374),w-36,1);
    }else{
      GuiaFonteSaude source;int n=0;
      for(;n<6&&guia_fonte_saude(gv_aj_source_off+n,&source);n++){
        char status[120];snprintf(status,sizeof status,i18n("%d de %d canais com guia"),source.comGuia,source.canais);
        gv_aj_row(1985+n,sub==1937?"aj_tv-minimal-play":"aj_calendar",source.nome,status,NULL,sub==1937?guia_fonte_ligada(gv_aj_source_off+n):-1,0,x,y+194+n*76,w);
      }
      if(!n)gv_label(TXT_ILHA_SUB,i18n("Nenhuma fonte"),x+18,y+212,w-36,1);
      if(sub==1937){
        gv_aj_row(1955,"aj_plus",i18n("Adicionar fonte"),NULL,NULL,-1,0,x,y+688,w);
      }else gv_aj_row(1975,"aj_plus",i18n("Adicionar XMLTV"),NULL,NULL,-1,0,x,y+688,w);
      if(gv_aj_source_off)gv_aj_row(1956,"aj_arrow-left",i18n("Anterior"),NULL,NULL,-1,0,x,y+788,200);
      if(guia_fonte_saude(gv_aj_source_off+6,&source))gv_aj_row(1957,"aj_chevron-right",i18n("Próximo"),NULL,NULL,-1,0,x+w-200,y+788,200);
    }
    gfx_recorte_voltar(clip);return;
  }
  plrui_kicker(i18n("Prévia"),x+18,y+132,154,156,158,1);
  gv_aj_row(1940,"aj_tv-minimal-play",i18n("Prévia ao vivo no guia"),NULL,NULL,guia_preview_ligado(),0,x,y+162,w);
  gv_aj_row(1944,"aj_play",i18n("Quando iniciar a prévia"),NULL,i18n(ajustes_guia_previa_destacar()?"Ao destacar":"Ao selecionar"),-1,0,x,y+232,w);
  gv_aj_row(1945,"aj_volume-2",i18n("Prévia sem som"),NULL,NULL,ajustes_guia_previa_sem_som(),0,x,y+302,w);
  gfx_cor((GfxRect){x+18,y+384,w-36,1},0,1,1,1,.08f);
  plrui_kicker(i18n("Aparência"),x+18,y+404,154,156,158,1);
  gv_aj_row(1947,"aj_calendar-days",i18n("Alcance do guia"),i18n(epg_memoria_baixa()?"Menos dias usam menos memória. Em Automático com pouca RAM, o guia mostra só as próximas 24 horas.":"Menos dias usam menos memória."),i18n(ajustes_guia_dias()==7?"7 dias":ajustes_guia_dias()==3?"Três dias":"Um dia"),-1,0,x,y+434,w);
  gv_aj_row(1948,"aj_palette",i18n("Interface de vidro"),NULL,NULL,ajustes_vidro(),0,x,y+504,w);
  gfx_cor((GfxRect){x+18,y+586,w-36,1},0,1,1,1,.08f);
  plrui_kicker(i18n("Guia"),x+18,y+606,154,156,158,1);
  gv_aj_row(1949,"aj_calendar",i18n("Saúde do EPG"),NULL,NULL,-1,0,x,y+636,w);
  gv_aj_row(1937,"aj_settings-2",i18n("Gerenciar fontes"),NULL,NULL,-1,0,x,y+706,w);
  gv_aj_row(1938,"aj_shield-check",i18n("Controle parental"),NULL,NULL,-1,0,x,y+776,w);
  gv_aj_row(1939,"aj_layout-dashboard",i18n("Multiview"),NULL,NULL,-1,0,x,y+846,w);
  gv_aj_row(1959,"aj_activity",i18n("Diagnóstico da Live TV"),NULL,NULL,-1,0,x,y+916,w);
  gfx_recorte_voltar(clip);
}
static void gv_pastas_sheet(void){
  gv_dim(0,.42f);
  float x=gv_sheet_base(360,190,1440,420);
  gv_sheet_head(x,222,i18n("Suas pastas"),i18n("Pastas agrupam categorias de várias fontes. Os canais ficam nas categorias originais."));
  gv_button(1950,i18n("Nova pasta"),"aj_folders",x,336,300,1,1);
  /* folder order comes back with real folders */
  txt_bloco(TXT_ILHA_CORPO,i18n("Sem pastas ainda. Crie uma para reunir as categorias que você mais abre."),154,156,158,x,412,680,32,1,2);
  float rx=x+760;
  gv_label(TXT_TITULO2,i18n("Categorias nesta pasta"),rx,336,616,0);
  {float bx=rx,by=392;
  for(int i=0;i<4&&i<gv_cats;i++){
    char b[96];snprintf(b,sizeof b,"%s · %d",gv_cat[i],gv_cat_n[i]);
    float w=(float)txt_linha_bruta(TXT_ILHA_CORPO,b,243,242,239,255).w+24;
    if(bx+w>rx+616){bx=rx;by+=56;}
    gfx_cor((GfxRect){bx,by,w,44},12.0f/44,.168f,.176f,.204f,1);
    gv_label(TXT_ILHA_CORPO,b,bx+12,by+8,w-20,0);bx+=w+12;}
  gv_label(TXT_ILHA_SUB,i18n("Excluir a pasta remove só a pasta. Categorias e canais ficam."),rx,by+70,616,1);}
}
static void gv_epg_sheet(void){
  gv_dim(0,.42f);
  int failed=!strcmp(screen,"epg-falha"),loaded=!strcmp(screen,"epg-adicionado");
  float x=gv_sheet_base(360,190,1440,500);
  gv_sheet_head(x,222,i18n("Adicionar fonte XMLTV"),i18n("O guia é verificado antes de salvar."));
  gv_label(TXT_ILHA_SUB,i18n("URL do XMLTV"),x,336,400,1);
  GfxRect f={x,368,700,64};gfx_cor(f,20.0f/64,.114f,.118f,.137f,1);
  gv_label(TXT_ILHA_CORPO,draft.xmltv[0]?draft.xmltv:"https://example.com/guia.xml",x+20,388,600,!draft.xmltv[0]);
  const char *ic=failed?"aj_triangle-alert":loaded?"aj_check":"aj_activity";
  gfx_icone((GfxRect){x,462,36,36},ic,failed?.95f:(loaded?.62f:.6f),failed?.6f:(loaded?.87f:.6f),failed?.43f:(loaded?.86f:.6f),1);
  gv_label(TXT_TITULO2,i18n(failed?"Falha na verificação":loaded?"Fonte adicionada e carregada":"Verificando fonte EPG…"),x+56,460,900,0);
  gv_label(TXT_ILHA_CORPO,i18n(failed?"Verifique a URL e tente novamente. O guia atual será mantido.":loaded?"":"Lendo XMLTV e conferindo os identificadores."),x+56,518,1000,1);
  if(loaded){GuiaFonteSaude f;int com=0,tot=0;for(int i=0;guia_fonte_saude(i,&f);i++){com+=f.comGuia;tot+=f.canais;}
    char t[120];snprintf(t,sizeof t,i18n("%d de %d canais com guia"),com,tot);gv_label(TXT_ILHA_CORPO,t,x+56,518,1000,1);}
  gv_button(1960,i18n(failed?"Verificar URL":loaded?"Concluir":"Cancelar"),failed?"aj_pencil":loaded?"aj_check":"aj_x",x,590,340,0,0);
  if(failed)gv_button(1961,i18n("Tentar novamente"),"aj_rotate-cw",x+370,590,340,0,0);
}
static void gv_erros_sheet(void){
  gv_dim(0,.42f);
  float x=gv_sheet_base(360,190,1440,700);
  gv_sheet_head(x,222,i18n("Recuperação do guia"),i18n("O retorno das fontes e dos vídeos aparece no guia, sem perder o canal escolhido."));
  const char *ts[]={"Lista inacessível","Nenhum canal na lista","Vídeo expirado ou acesso negado","Formato de vídeo incompatível","Transmissão atrasada"};
  const char *ds[]={"Não foi possível ler a lista. Os últimos canais ficam.","Confira a URL ou peça uma lista de canais ao provedor.","O provedor recusou o acesso. Confira suas credenciais.","Escolha um vídeo compatível do seu provedor.","Voltar para a transmissão atual."};
  const char *bs[]={"Tentar novamente","Editar URL","Atualizar acesso","Escolher vídeo","Ir ao vivo"};
  const char *icons[]={"aj_wifi-off","aj_list-video","aj_key","aj_triangle-alert","aj_rotate-ccw-clock"};
  for(int i=0;i<5;i++){
    float y=336+i*108;
    gfx_icone((GfxRect){x,y,32,32},icons[i],.7f,.71f,.72f,1);
    gv_label(TXT_ILHA_NOME,i18n(ts[i]),x+56,y,700,0);
    gv_label(TXT_ILHA_SUB,i18n(ds[i]),x+56,y+34,900,1);
    gv_button(1980+i,i18n(bs[i]),NULL,x+1060,y-8,280,i==4,1);
    gfx_cor((GfxRect){x,y+86,1380,1},0,1,1,1,.12f);
  }
}
static void gv_fontes_erro_modal(void){
  gv_dim(248,.5f);
  float x=gv_sheet_base(1072,272,800,452);
  gv_label(TXT_TITULO2,i18n("Adicionar fonte"),x,300,600,0);
  gv_button(1990,i18n("Lista M3U"),NULL,x,372,180,1,1);
  gv_button(1991,i18n("Guia XMLTV"),NULL,x+192,372,210,0,1);
  gv_button(1992,i18n("Xtream"),NULL,x+414,372,150,0,1);
  gv_label(TXT_ILHA_SUB,i18n("URL"),x,446,100,1);
  GfxRect f={x,480,736,64};gfx_cor(f,20.0f/64,.114f,.118f,.137f,1);
  gv_label(TXT_ILHA_CORPO,draft.playlist[0]?draft.playlist:"https://example.com/lista.m3u",x+20,500,600,!draft.playlist[0]);
  gv_label(TXT_ILHA_SUB,i18n("Verificada antes de salvar. Seus canais continuam disponíveis se o link falhar."),x,560,700,1);
  gv_button(1993,i18n("Testar e adicionar"),"aj_check",x,640,340,1,1);
  gv_button(1994,i18n("Digitar no celular"),"aj_smartphone",x+360,640,320,0,1);
}

#include "guiav5_pecas.inc"
static void gv_pilula_foco(GfxRect r,float f){if(ajustes_foco_acento())plrui_pilula_foco(r,f);else gd_papel_foco(r,r.h*.5f,f);}
static float gv_pilula_tinta(void){return ajustes_foco_acento()?ajustes_tinta_foco()/255.0f:(float)(GD_PAPEL_TINTA>>24)/255.0f;}
static void gv_pag_copiar(const char *nova);
#include "guiav5_esportes.inc"

/* TV search adapters: the scope itself lives in Spotlight. */
static const G5Item *gv_busca_catalogo(int i,int *n){
  *n=count;
  if(i<0)return inventory;
  return i<count&&group_allowed(inventory[i].group)&&!restricted(&inventory[i])?&inventory[i]:NULL;
}
static void gv_busca_resultado(const SpotTVResultado *r){
  if(r->tipo==SPOT_TV_VOD){
    if(r->indice>=0&&r->indice<count&&!strcmp(inventory[r->indice].id,r->id)&&group_allowed(inventory[r->indice].group)&&!restricted(&inventory[r->indice])){
      gv_deixa();select_item(r->indice);
    }return;
  }
  if(r->tipo==SPOT_TV_CATEGORIA){gv_filtrar(r->id,"grade");return;}
  if(r->tipo==SPOT_TV_ESPORTE){
    const EspEvento *hit=NULL;
    for(int i=0;!hit&&i<esportes_eventos_n();i++){const EspEvento *e=esportes_evento(i);if(e&&!strcmp(e->id,r->id))hit=e;}
    for(int i=0;!hit&&i<esportes_favoritos_n();i++){const EspEvento *e=esportes_favoritos_evento(i);if(e&&!strcmp(e->id,r->id))hit=e;}
    for(int i=0;!hit&&i<esportes_catalogo_n();i++)for(int j=0;!hit&&j<esportes_catalogo_eventos_n(i);j++){
      const EspEvento *e=esportes_catalogo_evento(i,j);if(e&&!strcmp(e->id,r->id))hit=e;
    }
    gs_start();
    if(hit)gs_event_open(hit);
    else{gv_go("esportes-hoje");snprintf(query,sizeof query,"%s",r->nome);}
    return;
  }
  gv_filtrar("","grade");
  int pos=0;
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    const char *id;
    if(!guia_canal_campos(i,&id,NULL,NULL,NULL,NULL))continue;
    if(!strcmp(id,guia_canal_grupo_id(r->id))){gv_lin=pos;break;}pos++;
  }
  gv_tfoc=r->tipo==SPOT_TV_PROGRAMA?r->inicio:0;
  if(gv_tfoc>time(NULL))gv_tdesl=(int)((gv_tfoc-gv_tbase())/1800)*30;
  gv_janela();gv_snap_force=1;gv_snapshot();gv_zone=0;
  guia_focar_id(r->id);
  if(r->tipo==SPOT_TV_CANAL)gv_assistir(r->id);
}
static void gv_busca_abrir(void){
  if((!source_loaded||categories_missing)&&!atomic_load(&busy)){
    if(xtream_configurado()){use_saved=1;load_saved_credentials();draft.movies=draft.series=1;start(2);}
    else if(draft.playlist[0])start(2);
  }
  spot_abrir_tv(gv_busca_catalogo,gv_busca_resultado);
}

/* --- dispatcher da tela principal ------------------------------------------ */
static int gv_cartoes(void){return !strcmp(gv_pagina,"cartoes");}
static size_t gv_json_esc(char *dst,size_t cap,const char *src){
  size_t w=0;
  if(!dst||!cap)return 0;
  for(const char *p=src?src:"";*p&&w+6<cap;p++){
    unsigned char ch=(unsigned char)*p;
    if(ch=='"'||ch=='\\'){dst[w++]='\\';dst[w++]=(char)ch;}
    else if(ch=='<'){memcpy(dst+w,"\\u003c",6);w+=6;}
    else if(ch=='>'){memcpy(dst+w,"\\u003e",6);w+=6;}
    else if(ch=='\n'||ch=='\r'||ch=='\t')dst[w++]=' ';
    else if(ch>=32)dst[w++]=(char)ch;
  }
  dst[w]=0;
  return w;
}
#include "guiav5_doca.inc"
#include "dvrregra.h"
#include "guiav5_dvr_comp.inc"
#include "guiav5_gravar.inc"
#include "guiav5_arquivo.inc"
#include "guiav5_multiview.inc"
#include "guiav5_vod21.inc"
/* Pecas do Guia para as paginas v5 fora dele (label, panel, button, modal). A
 * linha em foco e o papel claro: o texto escrito por cima dela troca de tinta. */
/* Durante a troca ha duas linhas claras a meio: a que apaga e a que acende. */
static struct{GfxRect r;float f;unsigned seq;}g5p_papel[4];
static void g5p_papel_foco(GfxRect r,float raio,float f){
  static int n;
  if(f<=0)return;
  gd_papel_foco(r,raio,f);n=(n+1)&3;
  g5p_papel[n].r=r;g5p_papel[n].f=f;g5p_papel[n].seq=g5_quadro_seq;
}
static unsigned g5p_tinta(float x,float y,int dim){
  float f=0;
  for(int i=0;i<4;i++){
    GfxRect r=g5p_papel[i].r;
    if(g5p_papel[i].seq==g5_quadro_seq&&x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)f=fmaxf(f,g5p_papel[i].f);
  }
  return gd_mistura(dim?NV_C_GLASS_FG_66:NV_C_GLASS_FG,GD_PAPEL_TINTA,gv_ff_tinta(f));
}
static void g5p_label(TxtEstilo style,const char *text,float x,float y,float width,int dim){
  TxtEstilo e=style==TXT_TITULO2||style==TXT_V2_A3TIT||style==TXT_ILHA_TITULO?TXT_VOD_40B
    :style==TXT_HEADLINE||style==TXT_V2_GRUPO?GD_TITLE:style==TXT_ILHA_NOME?GD_BODYL_SEL
    :style==TXT_ILHA_CORPO?GD_BODYL:style==TXT_ILHA_SUB?GD_APOIO:style==TXT_ILHA_APOIO||style==TXT_V2_KICK?GD_CAP:style;
  gd_tx(e,text,g5p_tinta(x,y,dim),x,y,width);
}
/* PAINEL PARADO SOBRE O FUNDO CHAPADO. O vidro e o degrade da prancha eram duas
 * camadas com mistura cobrindo 3/4 da tela: 18 ms de GPU por quadro na TCL, com
 * a tela parada, so para tingir uma cor lisa. O vidro de um fundo liso e uma cor
 * por linha: as duas camadas saem contadas numa tabela, com o mesmo pontilhado,
 * e o miolo vira uma copia opaca. Quem se move ou tem outra coisa por tras
 * continua nas duas camadas de sempre. */
#define G5P_TAB_W 128   /* o ruido do shader se repete a cada 64 pontos */
static struct{GLuint tex;unsigned ctx;int h,y;float chave[14];}g5p_tab;
static int g5p_tab_desligada;   /* testes: compara com as duas camadas */
/* A cor final na fracao t (0 = topo): gfx_vidro_material(ILHA) sobre o fundo,
 * mais gd_painel_cor. O brilho do canto superior (.055) entra pela media da
 * linha; no fosco, menor, porque a copia desfocada perde parte dele nos 8 bits. */
static void g5p_cor_linha(float t,float *c){
  static const float fundo[3]={G5_FUNDO_RGB},placa[3]={.067f,.075f,.094f};
  int fosco=gfx_vidro_fosco_efetivo();
  float vidro=fosco?.62f+.10f*t:.78f+.06f*t,luz=.10f*nv_ambiente_forca,brilho=0;
  for(int i=0;i<8;i++){
    float x=(i+.5f)/8-.22f,y=(t+.35f)*1.25f,g=anim_clamp(1-(x*x+y*y)*1.2f,0,1);
    brilho+=g*g*(fosco?.033f:.055f)/8;
  }
  if(gfx_efeitos_minimos())brilho=0;
  float dg=anim_mistura(217,242,t)/255.0f;
  const float topo[3]={GFX_TOK_RGB(NV_C_HOME21_C_171B23)},base[3]={GFX_TOK_RGB(NV_C_HOME21_C_0B0D10)};
  for(int i=0;i<3;i++){
    float v=fosco?anim_mistura(anim_mistura(fundo[i],placa[i],vidro),nv_luz_viva[i],luz)+brilho
                 :anim_mistura(fundo[i],anim_mistura(placa[i],nv_luz_viva[i],luz)+brilho,vidro);
    c[i]=anim_mistura(v,anim_mistura(topo[i],base[i],t),dg);
  }
}
static void g5p_tab_soltar(void){
  if(g5p_tab.tex&&g5p_tab.ctx==gfx_ctx_geracao())gfx_tex_rgba_destruir(g5p_tab.tex);
  memset(&g5p_tab,0,sizeof g5p_tab);
}
static GLuint g5p_tabela(int y0,int h){
  float k[14],amp=ajustes_suavizar_degrades();int leve=gfx_efeitos_leves(),igual;
  for(int i=0;i<4;i++)g5p_cor_linha(i/3.0f,k+i*3);
  k[12]=amp;k[13]=leve;
  igual=g5p_tab.tex&&g5p_tab.h==h&&g5p_tab.y==y0&&g5p_tab.ctx==gfx_ctx_geracao()&&k[12]==g5p_tab.chave[12]&&k[13]==g5p_tab.chave[13];
  for(int i=0;igual&&i<12;i++)igual=fabsf(k[i]-g5p_tab.chave[i])<.25f/255;   /* a luz viva anda devagar */
  if(igual)return g5p_tab.tex;
  unsigned char *px=malloc((size_t)h*G5P_TAB_W*4),*p=px;
  if(!px)return 0;
  for(int y=0;y<h;y++){
    float c[3];g5p_cor_linha((y+.5f)/h,c);
    int gy=NV_TELA_H-1-y0-y;   /* gl_FragCoord conta de baixo */
    for(int x=0;x<G5P_TAB_W;x++,p+=4){
      float n;
      if(leve){int a=x&1,b=gy&1;n=.5f*a+.75f*b-a*b+.125f;}
      else{float f=(x+.5f)*.06711056f+(gy+.5f)*.00583715f;f=52.9829189f*(f-floorf(f));n=f-floorf(f);}
      for(int i=0;i<3;i++)p[i]=(unsigned char)(anim_clamp(c[i]*255+(n-.5f)*amp,0,255)+.5f);
      p[3]=255;
    }
  }
  g5p_tab_soltar();
  g5p_tab.tex=gfx_tex_rgba_criar(G5P_TAB_W,h,px);free(px);
  g5p_tab.ctx=gfx_ctx_geracao();g5p_tab.h=h;g5p_tab.y=y0;memcpy(g5p_tab.chave,k,sizeof k);
  return g5p_tab.tex;
}
static int g5p_painel_parado(GfxRect r){
  float R=GD_RAIO;int h=(int)r.h;
  if(g5p_tab_desligada||!ajustes_vidro()||!g5_comum(screen)||sem_foco||page_t<1||gv_side>.001f||
     gfx_opacidade_grupo<.999f||gfx_transformado()||gfx_snap_ativo()||gfx_mini_ativo()||h!=r.h||h<4*R)return 0;
  GLuint tex=g5p_tabela((int)r.y,h);
  if(!tex)return 0;
  for(int i=0;i<2;i++){   /* topo e base: so a faixa do canto, com o mesmo SDF */
    float c[2][3],y=i?r.y+r.h-2*R:r.y,pos[2]={0,1};unsigned cor[2];
    for(int k=0;k<2;k++){
      g5p_cor_linha((y+k*2*R-r.y)/r.h,c[k]);
      cor[k]=(unsigned)(c[k][0]*255+.5f)<<24|(unsigned)(c[k][1]*255+.5f)<<16|(unsigned)(c[k][2]*255+.5f)<<8|255u;
    }
    GfxRecorteAnt ant=gfx_recorte_dentro(r.x,i?r.y+r.h-R:r.y,r.w,R);
    gfx_degrade((GfxRect){r.x,y,r.w,2*R},R,0,2,pos,cor);
    gfx_recorte_voltar(ant);
  }
  GfxRecorteAnt ant=gfx_recorte_dentro(r.x,r.y+R,r.w,r.h-2*R);
  for(int x=(int)r.x/G5P_TAB_W*G5P_TAB_W;x<r.x+r.w;x+=G5P_TAB_W)   /* o ruido no lugar em que o shader o poe */
    gfx_rect((GfxRect){x,r.y,G5P_TAB_W,r.h},tex,GFX_SNAP,0,0,0,0,1,1,1,1);
  gfx_recorte_voltar(ant);
  return 1;
}
static void g5p_painel(GfxRect r,int folha,float a){
  if(!folha&&a>=1&&g5p_painel_parado(r))return;
  if(folha)gd_sombra(r,NV_R_ISLAND,a);
  gd_painel(r,folha?(float)NV_R_ISLAND:GD_RAIO,folha,a);
}
static void g5p_cartao(GfxRect r,float raio,float f){
  gd_cor(r,raio,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP,f<1?1:0);
  g5p_papel_foco(r,raio,f);
}
static void g5p_nicho(GfxRect r){g5p_cartao(r,GD_RAIO,0);}
static void g5p_meio(const char *text,float cx,float y,float w){
  gd_tx(GD_TITLE,text,NV_C_GLASS_FG,cx-fminf(gd_larg(GD_TITLE,text),w)*.5f,y,w);
}
static void g5p_numero(const char *n,GfxRect r,int atual){
  gd_tx(GD_BODYL,n,atual?GD_PAPEL_TINTA:NV_C_GLASS_FG_66,r.x+(r.w-gd_larg(GD_BODYL,n))*.5f,r.y+(r.h-gd_caixa(GD_BODYL))*.5f,r.w);
}
static void g5p_bloco(const char *text,float x,float y,float w,float ld,int max){
  if(g5p_ativo())txt_bloco(GD_BODYL,text,(int)(NV_C_GLASS_FG_66>>24),(int)(NV_C_GLASS_FG_66>>16&255u),(int)(NV_C_GLASS_FG_66>>8&255u),x,y,w,ld,(NV_C_GLASS_FG_66&255u)/255.0f,max);
  else txt_bloco(TXT_ILHA_CORPO,text,180,182,190,x,y,w,ld,1,max);
}
static void g5p_campo(GfxRect r){gd_cor(r,NV_R_TILE,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);}
static void g5p_botao(int id,const char *text,const char *icon,GfxRect r,int row,float f,int lit){
  (void)id;
  float v=gv_ff_tinta(f);
  if(row){
    g5p_papel_foco(r,NV_R_TILE,f);
    unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
    if(icon&&*icon)gd_icone(icon,r.x+20,r.y+(r.h-24)*.5f,24,ink);
    gd_tx(GD_BODYL,text,ink,r.x+(icon&&*icon?60:24),r.y+(r.h-gd_caixa(GD_BODYL))*.5f,r.w-(icon&&*icon?84:48));
    return;
  }
  TxtEstilo e=f>.5f?GD_BODYL_SEL:GD_BODYL;
  unsigned ink=gd_mistura(NV_C_GLASS_FG,ajustes_foco_acento()?gd_tinta_foco():GD_PAPEL_TINTA,v);
  if(f<1)gd_cor(r,r.h*.5f,lit?ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON:ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP,1);
  gv_pilula_foco(r,f);
  /* O rotulo centrado engorda no foco: a posicao sai da largura intermediaria. */
  float ic=icon&&*icon?28.0f:0.0f,tw=fminf(gd_larg_f(text,f),r.w-32-ic),x=r.x+(r.w-ic-tw)*.5f;
  if(ic>0)gd_icone(icon,x,r.y+(r.h-20)*.5f,20,ink);
  gd_tx(e,text,ink,x+ic,r.y+(r.h-gd_caixa(e))*.5f,r.w-32-ic+4);
}
#include "guiav5_entrada.inc"
#include "guiav5_parental.inc"
#include "guiav5_fontes.inc"
static void gv_draw_sheet(int err){
  if(gd_folha_ilha(screen)||!strcmp(screen,"numero")){TXT_INI();gd_ilha_desenhar(screen);TXT_FIM();}
  else if(!strcmp(screen,"dvr-lista"))gv_dvr_sheet();
  else if(!strcmp(screen,"ajustes"))gv_ajustes_sheet();
  else if(!strcmp(screen,"pastas"))gv_pastas_sheet();
  else if(!strncmp(screen,"epg-",4))gv_epg_sheet();
  else if(!strcmp(screen,"erros"))gv_erros_sheet();
  else if(err)gv_fontes_erro_modal();
}
/* Draws the guide screen `nome` in place of the current one: the page under
 * a sheet, or a sheet that is closing. */
static void gv_como(const char *nome,void (*f)(void)){
  char cur[48];snprintf(cur,sizeof cur,"%s",screen);snprintf(screen,sizeof screen,"%s",nome);
  f();snprintf(screen,sizeof screen,"%s",cur);
}
/* So as paginas cujo desenho nao muda nada fora dele podem sair em fusao. */
static int gv_pag_fantasma(const char *s){return !strcmp(s,"grade")||!strcmp(s,"cartoes")||!strcmp(s,"esportes-ligas");}
static void gv_pag_desenhar_velha(void){if(!strcmp(screen,"esportes-ligas"))gv_sports_screen();else gd_pagina(0);}
/* Desenha a tela `nome`, parada e sem alvos, a `ms` da saida de 80 ms. */
static void gv_saindo(const char *nome,void (*f)(void),float ms){
  float og=gfx_opacidade_grupo,dt=gv_dt;int reg=gv_reg,sf=sem_foco,sp=gd_sem_ponteiro,pa=gv_ff_parado;
  gfx_opacidade_grupo=og*anim_clamp(1-ms/80,0,1);
  gv_dt=0;gv_reg=0;sem_foco=1;gd_sem_ponteiro=1;gv_ff_parado=1;
  gv_como(nome,f);
  gv_dt=dt;gv_reg=reg;sem_foco=sf;gd_sem_ponteiro=sp;gv_ff_parado=pa;gfx_opacidade_grupo=og;
}
/* A pagina que sai some em 80 ms embaixo da que entra, em vez de cortar. */
static GfxMini gv_pag_copia;
static int gv_pag_tarde;   /* a pagina de agora entrou com outra saindo */
static void gv_pag_trocar(const char *nova,int vm5){
  if(strcmp(gv_pag_ult,nova)){
    int esp=!strncmp(nova,"esportes-",9)&&!strncmp(gv_pag_ult,"esportes-",9);
    gv_pag_ms=!vm5&&!esp&&!(v21_vm5_guia(nova)&&v21_vm5_guia(gv_pag_ult))&&gv_pag_t<.5f&&gv_pag_fantasma(gv_pag_ult)?0:1e3f;
    snprintf(gv_pag_de,sizeof gv_pag_de,"%s",gv_pag_ult);snprintf(gv_pag_ult,sizeof gv_pag_ult,"%s",nova);
    gv_pag_tarde=gv_pag_ms<80||gv_pag_copia_ms<80;
  }
  if(gv_pag_ms>=80)return;
  gv_pag_ms+=gv_dt*1000;
  gv_saindo(gv_pag_de,gv_pag_desenhar_velha,gv_pag_ms);
}
/* As paginas de Esportes repartem lista, filtro e rolagem: a que sai nao pode ser
 * redesenhada com o estado da nova, entao fica uma copia dela para a fusao. */
static void gv_pag_copia_soltar(void){gfx_mini_liberar(&gv_pag_copia);gv_pag_copia_ms=1e3f;}
static void gv_pag_copiar(const char *nova){
  /* jogo e competicao saem do proprio cartao (T0b, T7); folha nao troca de pagina */
  if(gv_overlay()||gv_overlay_nome(nova)||strncmp(screen,"esportes-",9)||strcmp(gv_pag_ult,screen)||gs_t7.ativo||
     !strcmp(screen,"esportes-evento")||!strcmp(screen,"esportes-liga")||!strcmp(nova,"esportes-evento")||!strcmp(nova,"esportes-liga"))return;
  gv_pag_copia_soltar();
  float esc=gfx_px_por_unidade(),og=gfx_opacidade_grupo;
  if(gfx_mini_ativo()||gfx_snap_ativo()||!gfx_mini_alvo(&gv_pag_copia,(int)(NV_TELA_W*esc+.5f),(int)(NV_TELA_H*esc+.5f)))return;
  gfx_mini_comecar(&gv_pag_copia,0,0,esc);
  gfx_opacidade_grupo=1;
  char de[48];snprintf(de,sizeof de,"%s",screen);   /* gv_como escreve em screen */
  gv_saindo(de,gv_sports_screen,0);
  gfx_opacidade_grupo=og;
  if(!gfx_mini_ativo()){gv_pag_copia_soltar();return;}
  gfx_mini_terminar();
  gv_pag_copia_ms=0;
}
static void gv_pag_copia_desenhar(void){
  if(gv_pag_copia_ms>=80)return;
  gv_pag_copia_ms+=gv_dt*1000;
  if(gv_pag_copia_ms>=80||!gv_sports()){gv_pag_copia_soltar();return;}
  gfx_mini_desenhar(&gv_pag_copia,(GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,1-gv_pag_copia_ms/80);
}
static void g5_sai_desenhar(float dt,void (*f)(void)){
  if(g5_sai_ms>=80)return;
  g5_sai_ms+=dt*1000;gv_saindo(g5_sai,f,g5_sai_ms);
}
static int gv_ilha_nome(const char *s){return gd_folha_ilha(s)||!strcmp(s,"numero");}
static void gv_folha(void){
  char nome[48];snprintf(nome,sizeof nome,"%s",screen);gv_ff_camada=nome;
  if(gv_sports())gv_sports_screen();else gv_draw_sheet(!strcmp(screen,"fontes-erro"));
  gv_ff_camada=NULL;
}
static void g5_sai_guia(void){
  if(!gv_overlay()){gd_cabecalho();gv_pag_desenhar_velha();return;}
  gv_como(gv_pag_ult,gv_pag_desenhar_velha);gd_cabecalho();   /* a folha sai com a pagina dela */
  if(!gv_ilha_nome(screen))gv_dim(0,.42f);
  else if(strcmp(screen,"numero"))gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_FLOW00_HERO_SCRIM_65,gv_veu_t);
  gv_sem_veu=1;gv_folha();gv_sem_veu=0;
}
/* Island sheets grow from the clock capsule (T5/T10); the others keep the
 * T21 scale-and-fade entrance. */
static float gv_folha_t_ult;
static void gv_folha_em(float t){
  float og=gfx_opacidade_grupo;
  if(gv_ilha_nome(screen)){
    if(gd_ilha_est.ativa)gd_ilha_sync_est();
    else gd_ilha_passo(t,!gv_reg?0:1);
    if(gd_ilha_troca&&gv_reg){
      int red=gv_reduzir_movimento();
      gd_ilha_k=1.0f;gd_ilha_forma_a=1.0f;
      /* a folha velha sai em 80 ms e a nova espera 40: os dois textos nao se cruzam a meio tom */
      gd_ilha_a=(float)(red?f05_sat((gd_folha_troca_ms-40.0)/80.0):f05_ilha_conteudo_alfa(gd_folha_troca_ms));
      gv_folha();
      if(gd_folha_ant[0]&&gd_folha_troca_ms<80.0){
        int reg0=gv_reg,ptr0=gd_sem_ponteiro;float a0=gd_ilha_a;
        gv_reg=0;gd_sem_ponteiro=1;gd_folha_so_conteudo=1;gv_ff_parado=1;
        gd_ilha_a=(float)(1.0-gd_folha_troca_ms/80.0);
        gv_como(gd_folha_ant,gv_folha);
        gv_ff_parado=0;gd_folha_so_conteudo=0;gd_ilha_a=a0;gd_sem_ponteiro=ptr0;gv_reg=reg0;
      }
      if(gd_folha_troca_ms>=(red?F05_DUR_REDUZIDO_MS:F05_DUR_ILHA_ABRIR_MS)&&!gd_folha_morph_ativo)gd_ilha_troca=0;
      gfx_opacidade_grupo=og;return;
    }
    gv_folha();gfx_opacidade_grupo=og;return;
  }
  gfx_opacidade_grupo=og*t;
  if(!strcmp(screen,"ajustes")){
    float k=gv_aj_scale(),s=anim_mistura(T21_SHEET_SCALE,1,t);
    gfx_transformar(0,0,k*s,NV_LAYOUT_REAL_W*(1-s)/2,NV_LAYOUT_REAL_H*(1-s)/2);
  }else if(t<1)gfx_transformar(960,540,anim_mistura(T21_SHEET_SCALE,1,t),0,0);
  gv_folha();gfx_sem_transformar();gfx_opacidade_grupo=og;
}
static void gv_fantasma(void){
  gv_reg=0;gd_sem_ponteiro=1;gv_ff_parado=1;
  gv_folha_em(gv_ilha_nome(screen)?gv_sai_t:anim_suave(gv_sai_t));
  gv_ff_parado=0;gd_sem_ponteiro=0;
}
static int gv_zona_ok(int z);
static int gv_achar_canal_pos(const char *cid,const char *base){
  if(!cid||!cid[0])return -1;
  for(int k=0;k<gv_n;k++)if(gv_mesma_linha(gv_ch[k].id,gv_ch[k].base,cid,base))return gv_off+k;
  if(gv_match>gv_n){
    if(gv_snap_force||!gv_idx_vale()){gv_snap_force=1;gv_snapshot();}
    int pos=gv_idx_ok?gv_idx_achar(cid,base,-1):-1;
    if(pos>=0){gv_off=pos-pos%GV_WIN;gv_snapshot_mover();}
    return pos;
  }
  return -1;
}
static void gv_salvar_foco_id(G5FocoId *dst){
  if(!dst)return;
  memset(dst,0,sizeof *dst);
  dst->ativo=1;
  snprintf(dst->pagina,sizeof dst->pagina,"%s",gv_pagina);
  snprintf(dst->grupo,sizeof dst->grupo,"%s",gv_grupo);
  snprintf(dst->fonte,sizeof dst->fonte,"%s",gv_fonte);
  dst->zona=gv_zone;dst->lin=gv_lin;dst->pin=gv_pin;dst->card=gv_card;
  dst->cart_lado=gd_cart_lado;dst->cart_lin=gd_cart_lin;dst->focus_id=focus;
  dst->tdesl=gv_tdesl;dst->tfoc=gv_tfoc;
  if(gv_zone==8||gv_zone==9){
    int primeiro=gv_zone==8?GD_ID_FILTRO+3:GD_ID_CATEGORIA+2;
    int i=focus-primeiro;
    if(i>=0&&i<gv_cats)snprintf(dst->categoria,sizeof dst->categoria,"%s",gv_cat[i]);
    return;
  }
  GVCh *c=gv_canal_focado();
  if(c)snprintf(dst->canal_id,sizeof dst->canal_id,"%s",c->id);
}
static void gv_restaurar_foco_id(const G5FocoId *src){
  if(!src||!src->ativo)return;
  if(gv_snap_force||gv_snap_janela||!gv_n)gv_snapshot();
  if(!gv_total_n){gv_zone=5;focus=layout_tv_ativo()?1703:1700;return;}
  int z=src->zona;
  if(z==8||z==9){
    gv_zone=z;
    int primeiro=z==8?GD_ID_FILTRO+3:GD_ID_CATEGORIA+2;
    focus=src->focus_id;
    if(focus<primeiro)return;
    focus=z==8?GD_ID_FILTRO+gd_filtro_ativo():GD_ID_CATEGORIA;
    for(int i=0;i<gv_cats;i++){
      if(!strcmp(src->categoria,gv_cat[i])){focus=primeiro+i;break;}
    }
    return;
  }
  if(z==0){
    if(gv_match<1){gv_zone=gv_zona_ok(1)?1:5;focus=gv_zone==5?1105:-1;return;}
    int pos=gv_achar_canal_pos(src->canal_id,NULL);
    if(pos<0)pos=src->lin<gv_match?src->lin:gv_match-1;
    if(pos<0)pos=0;
    gv_lin=pos;gv_zone=0;focus=-1;
    gv_janela();
    {int vis=gd_vis(gd_doca());
     if(gv_lin<gv_top)gv_top=gv_lin;
     if(gv_lin>=gv_top+vis)gv_top=gv_lin-vis+1;
     if(gv_top<0)gv_top=0;}
    if(gv_tfoc){
      GVCh *c=gv_focus();time_t now=time(NULL);
      if(!c||!c->np||gv_tfoc>now+(time_t)ajustes_guia_dias()*86400){gv_tfoc=0;gv_tdesl=0;}
    }
    return;
  }
  if(z==6){
    if(!gv_cartoes()){gv_zone=0;focus=-1;return;}
    gv_zone=6;focus=-1;
    if(src->cart_lado){
      if(gv_match<1){gd_cart_lado=0;gv_card=0;gd_cart_revelar();return;}
      int pos=gv_achar_canal_pos(src->canal_id,NULL);
      if(pos<0)pos=src->cart_lin<gv_match?src->cart_lin:gv_match-1;
      if(pos<0)pos=0;
      gd_cart_lado=1;gd_cart_lin=gv_lin=pos;gd_cart_revelar_linha();
    }else{
      int nt=gd_tile_count();
      gd_cart_lado=0;gv_card=src->card<nt?src->card:(nt>0?nt-1:0);gd_cart_revelar();
    }
    return;
  }
  if(z==1){
    if(!gv_zona_ok(1)){gv_zone=gv_cartoes()?6:0;focus=-1;return;}
    int p=-1;
    if(src->canal_id[0])for(int i=0;i<gv_npins;i++)if(!strcmp(gv_pins[i].id,src->canal_id)){p=i;break;}
    if(p<0)p=src->pin<gv_npins?src->pin:gv_npins-1;
    if(p<0){gd_filtros_entrar();return;}
    gv_zone=1;gv_pin=p;focus=-1;return;
  }
  if(z==7){
    if(gd_faixa()){gv_zone=7;int f1=gd_faixa()==2?1710:1410;focus=(src->focus_id==f1||src->focus_id==f1+1)?src->focus_id:f1;return;}
    gv_zone=gv_cartoes()?6:0;focus=-1;return;
  }
  if(z==5){
    gv_zone=5;focus=(src->focus_id>=1100&&src->focus_id<=1107)?src->focus_id:1104;return;
  }
  gv_zone=gv_zona_ok(z)?z:(gv_cartoes()?6:0);
  focus=z==2?-1:src->focus_id;
}
static void gv_screen(void){
  static Uint32 ult;Uint32 agora=SDL_GetTicks();
  gv_dt=ult&&agora>ult?fminf((float)(agora-ult)/1000.0f,.05f):0;
  if(agora-ult>400)gv_dt=1/60.0f;   /* voltando de outra tela: o 1o quadro nao gasta 50 ms da entrada */
  ult=agora;
  gv_snapshot();gv_janela();
  GuiaFonteSaude falha;
  int err=!strcmp(screen,"fontes-erro")&&gv_fonte_falha(&falha),ov=gv_overlay();
  float og=gfx_opacidade_grupo;
  int ilha=ov&&gv_ilha_nome(screen);
  int red=gv_reduzir_movimento();
  if(ilha){
    if(!gd_ilha_est.ativa||!gd_ilha_est.abrindo)f05_ilha_iniciar_abrir(&gd_ilha_est,red);
    if(fabsf(gv_folha_t-gv_folha_t_ult)>0.005f&&gd_ilha_est.dur_ms>0.0)
      gd_ilha_est.t_ms=f05_sat((double)gv_folha_t)*gd_ilha_est.dur_ms;
    f05_ilha_avancar(&gd_ilha_est,(double)gv_dt*1000.0);
    gv_folha_t=gd_ilha_est.dur_ms>0.0?(float)f05_sat(gd_ilha_est.t_ms/gd_ilha_est.dur_ms):1.0f;
    gv_folha_t_ult=gv_folha_t;
    gd_ilha_sync_est();
    gd_folha_troca_avancar(gv_dt);
    gv_veu_t=!strcmp(screen,"numero")?0.0f:(float)f05_ilha_veu_alfa_atual(&gd_ilha_est);
    gv_veu_raw=gv_veu_t;
  }else{
    gv_folha_t=t21_entrada(gv_folha_t,gv_dt,1);
    gv_folha_t_ult=gv_folha_t;
    if(gv_sai[0]&&gv_ilha_nome(gv_sai)){
      if(gd_ilha_est.ativa&&!gd_ilha_est.abrindo){
        f05_ilha_avancar(&gd_ilha_est,(double)gv_dt*1000.0);
        gd_ilha_sync_est();
        gv_sai_t=gd_ilha_est.ativa&&gd_ilha_est.dur_ms>0.0?(float)(1.0-f05_sat(gd_ilha_est.t_ms/gd_ilha_est.dur_ms)):0.0f;
        gv_veu_t=!strcmp(gv_sai,"numero")?0.0f:(float)f05_ilha_veu_alfa_atual(&gd_ilha_est);
        gv_veu_raw=gv_veu_t;
        if(!gd_ilha_est.ativa){gv_sai[0]=0;gv_sai_t=0;}
      }else{gv_sai[0]=0;gv_sai_t=0;gv_veu_raw=gv_veu_t=0;}
    }else{
      gv_veu_raw=gv_ramp_ms(gv_veu_raw,gv_dt,ov&&strcmp(screen,"numero"),(float)F05_DUR_VEU_MS);
      gv_veu_t=gv_veu_raw;
      gv_sai_t=t21_entrada(gv_sai_t,gv_dt,0);
    }
  }
  /* Filtro sem canais: o foco fica na faixa, nunca numa grade vazia. */
  if(!ov&&gv_total_n&&!gv_sports()&&!gk_pagina()&&gv_match<1&&(gv_zone==0||(gv_zone==6&&gd_cart_lado)))gd_filtros_entrar();
  gv_pag_t=g5_passo(gv_pag_t,gv_dt);
  int sai=gv_sai_t>0&&gv_sai[0]&&strcmp(gv_sai,screen);
  /* the closing sheet sits under a sheet opened over it, over one it returns to */
  int sai_sob=sai&&ov&&gv_npilha&&!strcmp(gv_pilha[gv_npilha-1].nome,gv_sai);
  /* One island at a time: an island sheet over (or back to) another island
   * keeps the shape and only swaps the content. */
  if(sai&&ilha&&gv_ilha_nome(gv_sai)){sai=0;sai_sob=0;gv_sai_t=0;}
  /* T10-lat (G-12): 280 ms expo + 28 px normal; reduzido posiciona caixa e fade 120 ms (0 px slide). */
  if(!gv_side_open&&gv_side<=0.0f)gv_side_t=0.0f;
  else if(gv_side_open&&gv_side>=1.0f&&gv_side_t==0.0f)gv_side_t=1.0f;
  if(red){
    float passo=(float)((double)gv_dt*1000.0/F05_DUR_REDUZIDO_MS);
    gv_side_t=gv_side_open?1.0f:0.0f;
    gv_side=gv_side_t;
    gd_lado_red_t=gv_side_open?fminf(1.0f,gd_lado_red_t+passo):fmaxf(0.0f,gd_lado_red_t-passo);
    gd_lado_alfa=(float)f05_reduzido_alfa((double)gd_lado_red_t*F05_DUR_REDUZIDO_MS);
    gd_lado_dx=0.0f;
  }else{
    gv_side_t=gv_ramp_ms(gv_side_t,gv_dt,gv_side_open,(float)F05_DUR_LATERAL_MS);
    gv_side=(float)f05_vm4_lateral((double)gv_side_t*F05_DUR_LATERAL_MS);
    gd_lado_red_t=gv_side_t;
    gd_lado_alfa=gv_side;
    gd_lado_dx=-28.0f*(1.0f-gv_side);
  }
  gd_doca_passo(gv_dt);
  int dock_bloqueada=gd_doca_opcoes_sem_input();
  gd_doca_opcoes_passo(gv_dt);
  if(dock_bloqueada&&!gd_doca_opcoes_sem_input()&&!ov&&gd_doca_opcoes_ret_ativo){
    gd_doca_opcoes_ret_ativo=0;
    if(gv_ov_origem.ativo){gv_restaurar_foco_id(&gv_ov_origem);gv_ov_origem.ativo=0;}
    else{gv_zone=5;focus=1105;}
  }
  int topo=gv_lista();   /* Tabs and content share the same focus registry. */
  int vm5=v21_vm5_volta();
  GfxRect doca;
  /* Vitrine: a pagina sai de cena e, onde o assunto e o canal, o video vai para o quadro. */
  {const char *v=ov?screen:sai?gv_sai:"";int tem=gd_vit_tem(v)&&!gv_sports()&&strncmp(ov?gv_pagina:screen,"esportes-",9);
   gd_vit_k=tem?gv_veu_t:0;
   gd_vit_v=red?(float)(tem&&ov&&gd_vit_video(v)):gv_ramp_ms(gd_vit_v,gv_dt,tem&&ov&&gd_vit_video(v),(float)F05_DUR_ILHA_ABRIR_MS);}
  /* O fundo fica em px reais (a copia da cena pede fator 1); a dock mede no fator dela. */
  int parada;{TXT_INI();parada=gd_doca_parada_na_cena(vm5,&doca);TXT_FIM();}
  gd_video(parada?&doca:NULL);
  /* VM5 volta: o backdrop do VOD fica sobre o video e cruza quando a previa
   * reabre; as fileiras do VOD saem por cima da Grade, que entra sem subir. */
  if(vm5){v21_vm5_cena_a=v21_vm5_cena();v21_cena_desenhar();v21_vm5_cena_a=1;v21_vm5_fantasma(page_draw,v21_vm5_sai());}
  g5_sai_desenhar(gv_dt,mv_fantasma);
  gv_pag_trocar(ov?gv_pagina:screen,vm5);
  gv_pag_copia_desenhar();
  /* Troca de pagina: o conteudo entra subindo, nunca aparece de estalo. */
  float pa=vm5?v21_vm5_entra():g5_entra(gv_pag_t,gv_pag_tarde||g5_sai_ms<1e3f),sobe=g5_sobe(gv_pag_t);
  if(gv_pag_t>=1)g5_sai_ms=1e3f;
  /* Abrindo, a pagina sai quando o cartao do canal esta comecando a acender: dois
   * textos nao se cruzam a meio tom, e a tela nao fica vazia no meio da troca.
   * Fechando, ela volta assim que o cartao comeca a apagar e termina junto com
   * a folha. */
  /* Reaberta no meio da saida, cartao e pagina voltam pelas curvas da saida:
   * pela de entrada os dois trocariam de valor num quadro. */
  int volta_folha=ov&&gd_ilha_voltando();
  float vit_sai=ov&&!volta_folha?1-anim_clamp(gd_vit_k*1.6f,0,1):anim_suave(anim_clamp(1-gd_vit_k/.78f,0,1));
  pa*=vit_sai;
  float cab=(g5_sai_ms<1e3f?og*pa:og)*vit_sai;   /* vindo do Multiview o cabecalho entra com a pagina */
  int esp=!strncmp(ov?gv_pagina:screen,"esportes-",9);
  int ptr_ant=gd_sem_ponteiro;
  if(ov)gd_sem_ponteiro=1;   /* camada de origem desenha sem registrar eventos/hitboxes */
  if(esp){
    gfx_opacidade_grupo=cab;gv_reg=topo&&!ov;gd_cabecalho();gv_reg=0;
    gfx_opacidade_grupo=og*pa;if(gv_pag_t<1)gfx_transformar(960,540,1,0,sobe);
    if(gv_side_open||gd_lado_alfa>.001f){gv_reg=topo&&gv_side_open&&!ov;gd_lado();gv_reg=0;}
    if(ov){gfx_sem_transformar();gfx_opacidade_grupo=og;
      int sf=sem_foco;sem_foco=1;gv_como(gv_pagina,gv_sports_screen);sem_foco=sf;}   /* focus e da folha */
    else{gv_reg=1;gv_sports_screen();gv_reg=0;}
    gfx_sem_transformar();gfx_opacidade_grupo=og;
  }else{
    gfx_opacidade_grupo=og*pa;if(gv_pag_t<1&&!vm5)gfx_transformar(960,540,1,0,sobe);
    gd_pagina(sai&&!ov);gd_doca_na_cena=0;
    gfx_sem_transformar();gfx_opacidade_grupo=og;
    gv_reg=topo&&gv_side_open&&!ov;gd_lado();gv_reg=0;
    gfx_opacidade_grupo=cab;gv_reg=topo&&!ov;gd_cabecalho();gv_reg=0;gfx_opacidade_grupo=og;
  }
  gd_sem_ponteiro=ptr_ant;
  if(ov||sai){
    int e2=ov?err:!strcmp(gv_sai,"fontes-erro")&&gv_fonte_falha(&falha);
    const char *qual=ov?screen:gv_sai;
    if(gv_ilha_nome(qual)){
      /* $flow00-hero-scrim-65 sob a folha; o Ir para canal fica sem veu. */
      if(gd_vit_k>0){if(gd_vit_v<1)gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_GLASS_BG,.92f*gd_vit_k*(1-gd_vit_v));}
      else if(strcmp(qual,"numero"))gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_FLOW00_HERO_SCRIM_65,gv_veu_t);
      if(gd_vit_k>0){TXT_INI();if(ov)gd_vitrine(qual,gd_vit_k,volta_folha);else gv_como(gv_sai,gd_vitrine_sai);TXT_FIM();}
    }else gv_dim(e2?248:0,e2?.5f:.42f);
    gv_sem_veu=1;
    if(sai_sob)gv_como(gv_sai,gv_fantasma);
    if(ov){gv_reg=1;ponteiro_camada();gv_folha_em(gv_ilha_nome(screen)?gv_folha_t:anim_suave(gv_folha_t));gv_reg=0;}
    if(sai&&!sai_sob)gv_como(gv_sai,gv_fantasma);
    gv_sem_veu=0;
  }
  if((ov||!gd_doca_opcoes_sem_input())&&strcmp(screen,"ajustes")&&gv_lista()&&!gv_side_open&&num_focus){int ok=0;for(int i=0;i<num_focus;i++)if(next_focus[i]==focus)ok=1;
    /* T0b abre pela agenda. Antes de a aba aceitar input, ela ainda não
     * está em next_focus. Preservar o destino em vez de focar Voltar. */
    if(!strcmp(screen,"esportes-evento")&&gs_mc_fase==GS_MC_T0B&&focus==2090+gs_tab&&!gs_evento_abas_ativas())ok=1;
    if(!ok){int sp=gv_sports(),alvo=next_focus[0];
      if(sp||(!gv_total_n&&!ov)){int achou=0;for(int i=0;i<num_focus;i++)if(next_focus[i]>=(sp?2000:1700)){alvo=next_focus[i];achou=1;break;}
        /* Guia vazio no 1o quadro: o corpo (Lista M3U...) ainda nao se
         * registrou; sem isso o foco caia em Opcoes e ficava la. */
        if(!achou&&!sp&&gv_zone!=5)alvo=-1;}
      focus=alvo;}}
  (void)err;
}
/* --- eventos da tela principal -------------------------------------------- */
static void gv_go(const char *name){
  if(!strcmp(name,"busca")){gv_busca_abrir();return;}
  if(!strcmp(screen,"numero")&&strcmp(name,"numero")){gv_numero[0]=0;gv_numero_desde=0;}
  snprintf(previous,sizeof previous,"%s",screen);
  int f0=focus;
  if(gv_overlay_nome(name)){
    int troca_ilha=gv_overlay()&&gv_ilha_nome(screen)&&gv_ilha_nome(name);
    gd_ilha_troca=troca_ilha;
    num_focus=0;   /* registro do quadro anterior (dock) nao vale sob a folha nova */
    if(gv_overlay()){
      if(gv_npilha<6){snprintf(gv_pilha[gv_npilha].nome,sizeof gv_pilha[0].nome,"%s",screen);gv_pilha[gv_npilha++].foco=focus;}
      if(troca_ilha){
        gd_folha_troca_iniciar(screen);
        gv_sai[0]=0;gv_sai_t=0;
        if(!gd_ilha_est.ativa)f05_ilha_iniciar_abrir(&gd_ilha_est,gv_reduzir_movimento());
        gd_ilha_est.abrindo=1;gd_ilha_est.t_ms=gd_ilha_est.dur_ms;gd_ilha_sync_est();
        gv_folha_t=1.0f;gv_folha_t_ult=1.0f;
      }else{
        snprintf(gv_sai,sizeof gv_sai,"%s",screen);gv_sai_t=1;gv_folha_t=0;gv_folha_t_ult=0;
      }
    }else{
      gv_pfoco=focus;gv_npilha=0;
      gv_salvar_foco_id(&gv_ov_origem);
      if(gv_ilha_nome(name))gd_ilha_abrir(name);   /* antes de esquecer a que sai */
      gv_folha_t=0;gv_folha_t_ult=0;gv_sai[0]=0;gv_sai_t=0;
      gd_folha_troca_reset();
    }
  }else{
    if(strcmp(gv_pagina,name)&&!(v21_vm5_guia(gv_pagina)&&v21_vm5_guia(name)))gv_pag_t=0;
    snprintf(gv_pagina,sizeof gv_pagina,"%s",name);gv_npilha=0;
    gd_ilha_est.ativa=0;gd_ilha_est.abrindo=0;gv_sai[0]=0;gv_sai_t=0;
    gd_folha_troca_reset();gd_ilha_troca=0;
  }
  go(name);
  if(!strcmp(name,"opcoes")){gv_ok_desde=0;gd_op_sub=0;}
  if(!strcmp(name,"canal-opcoes"))gd_canal_sub=0;
  if(!strcmp(name,"epg-saude"))gd_saude_pag=0;
  if(!strcmp(name,"busca-tv"))gd_busca_invalidar();
  if(!strcmp(name,"ajustes")){gv_aj_sub=0;gv_aj_scroll=0;
#ifdef NV_TOUCH_UI
    toquerol_limpar(&gv_aj_touch);
#endif
  }
  focus=!strcmp(name,"ajustes")?layout_tv_ativo()?1947:1940:!strcmp(name,"opcoes")?5120:-1;
  if((gv_zone==5||gv_zone==4)&&!gv_overlay_nome(name))focus=f0;   /* a tab keeps its focus */
  if(!strcmp(name,"dock"))gv_zone=1;
  if(!strcmp(name,"categorias")&&gv_total_n){gv_zone=9;focus=GD_ID_CATEGORIA;}
  if(!strcmp(name,"cartoes")){if(gk_tem()&&strcmp(gv_pagina,"cartoes"))gd_cart_lado=1;gv_tdesl=0;gv_tfoc=0;if(gv_zone==0)gv_zone=6;}
  if(!strcmp(name,"grade")&&gv_zone==6)gv_zone=0;
  if(!strncmp(name,"epg-",4)&&strcmp(name,"epg-saude"))gv_verif_estado=!strcmp(name,"epg-adicionado")?1:!strcmp(name,"epg-falha")?2:0;
}
/* Leaving the guide for a v5 page (setup, sources, parental, VOD): Back from
 * that page comes here again, focus included. */
static void gv_deixa(void){
  gv_vizinhos_limpar();
  snprintf(gv_saida,sizeof gv_saida,"%s",screen);gv_saida_foco=focus;
  if(!gv_overlay())gv_pfoco=focus;
}
/* Abertura vinda de fora (guia_abrir): a pagina entra e o foco volta a grade
 * no agora. Folhas abertas assim ficam sobre a pagina corrente. */
static void gv_abrir(const char *name){
  gv_npilha=0;gv_saida[0]=0;gd_doca_opcoes_ret_ativo=0;
  gv_numero[0]=0;gv_numero_desde=0;gv_ov_origem.ativo=0;
  gd_doca_opcoes.alfa=gd_doca_opcoes.tempo=1;
  gd_doca_opcoes.ocultar=0;
  if(gv_overlay_nome(name)){
    gv_folha_t=0;gv_folha_t_ult=0;gv_veu_raw=0;gd_folha_troca_reset();gd_ilha_troca=0;
    if(gv_ilha_nome(name)){f05_ilha_iniciar_abrir(&gd_ilha_est,gv_reduzir_movimento());gd_ilha_sync_est();}
    if(!strcmp(name,"ajustes")){gv_aj_sub=0;focus=layout_tv_ativo()?1947:1940;}
    else if(!strcmp(name,"opcoes")){gd_op_sub=0;focus=5120;}
    return;
  }
  snprintf(gv_pagina,sizeof gv_pagina,"%s",name);
  gd_ilha_est.ativa=0;gd_ilha_est.abrindo=0;gv_sai[0]=0;gv_sai_t=0;
  gd_folha_troca_reset();gd_ilha_troca=0;
  gv_pag_ult[0]=0;gv_pag_ms=1e3f;gv_pag_copia_soltar();
  gv_pag_t=0;gv_tdesl=0;gv_tfoc=0;gv_tmin=0;gv_pfoco=-1;gv_side_t=0;gd_lado_red_t=0;gd_lado_alfa=0;gd_lado_dx=0;
  gv_zone=!strcmp(name,"cartoes")?6:0;gv_side_open=0;gv_exit_armed=0;gv_prev_trava[0]=0;
  focus=-1;   /* o foco da tela anterior nao vira pilula: OK na linha sintoniza */
}
/* Volta um nivel: da folha para a folha de baixo, da pagina v5 para a tela do
 * guia que a abriu, ou para a pagina do guia; o foco volta para onde estava.
 * A folha que fecha encolhe e some sobre o que fica (gv_sai). */
static void gv_voltar(void){
  if(!strcmp(screen,"edremoto-tv"))celular_fechar();
  if(!strcmp(screen,"numero")){gv_numero[0]=0;gv_numero_desde=0;}
  if(!strcmp(screen,"ajustes")&&!gv_aj_sub&&sources_options){sources_options=0;go("fontes-gerenciar");focus=204;return;}
  if(!strcmp(screen,"ajustes")&&gv_aj_sub){gv_aj_back();return;}
  if(!strcmp(screen,"opcoes")&&gd_op_sub){gv_aj_troca();focus=gd_op_sub;gd_op_sub=0;return;}
  if(!strcmp(screen,"canal-opcoes")&&gd_canal_sub){gv_aj_troca();focus=1927;gd_canal_sub=0;return;}
  int ov=gv_overlay();
  if(ov&&gv_npilha){
    GVNivel n=gv_pilha[--gv_npilha];
    num_focus=0;gv_ok_desde=0;gv_ok_longo=0;if(gv_ok_pressionado)gv_ok_solta_consumir=1;
    if(gv_ilha_nome(screen)&&gv_ilha_nome(n.nome)){
      gd_folha_troca_iniciar(screen);gd_ilha_troca=1;
      gv_sai[0]=0;gv_sai_t=0;
    }else{
      snprintf(gv_sai,sizeof gv_sai,"%s",screen);gv_sai_t=1;
    }
    go(n.nome);focus=n.foco;gv_folha_t=1;gv_folha_t_ult=1;return;
  }
  if(ov){
    snprintf(gv_sai,sizeof gv_sai,"%s",screen);
    if(gv_ilha_nome(screen)){
      if(gd_ilha_est.ativa&&gd_ilha_est.abrindo&&gd_ilha_est.dur_ms>0.0&&fabsf(gv_folha_t-gv_folha_t_ult)>0.005f)
        gd_ilha_est.t_ms=f05_sat((double)gv_folha_t)*gd_ilha_est.dur_ms;
      f05_ilha_iniciar_fechar(&gd_ilha_est,gv_reduzir_movimento());
      gd_ilha_sync_est();
      gd_folha_troca_reset();gd_ilha_troca=0;
      double base_ms=gd_ilha_est.reduzido?F05_DUR_REDUZIDO_MS:F05_DUR_ILHA_FECHAR_MS;
      gv_sai_t=gd_ilha_est.ativa&&base_ms>0.0?(float)f05_sat(gd_ilha_est.dur_ms/base_ms):0.0f;
    }else gv_sai_t=1.0f;
    num_focus=0;   /* remove hitboxes antigas no 1o quadro da saida */
    gv_ok_desde=0;gv_ok_longo=0;if(gv_ok_pressionado)gv_ok_solta_consumir=1;
  }
  if(!gv_is(screen)&&gv_saida[0]){
    char a[48];snprintf(a,sizeof a,"%s",gv_saida);gv_saida[0]=0;go(a);focus=gv_saida_foco;
    if(gv_overlay()){gv_folha_t=0;gv_folha_t_ult=0;}else gv_pag_t=0;return;}
  int volta_opcoes=!strcmp(screen,"opcoes")&&gd_doca_opcoes_oculta();
  go(gv_pagina[0]?gv_pagina:"grade");gv_pag_t=ov?1:0;
  if(volta_opcoes&&gd_doca_opcoes.alfa<1.0f){
    gd_doca_opcoes_ret_ativo=1;
    gv_zone=gv_ov_origem.ativo?gv_ov_origem.zona:5;
    focus=-1;
  }else if(ov&&gv_ov_origem.ativo){
    gd_doca_opcoes_ret_ativo=0;
    gv_restaurar_foco_id(&gv_ov_origem);
    gv_ov_origem.ativo=0;
  }else{
    focus=gv_pfoco;
    if(volta_opcoes){gv_zone=5;focus=1105;}
  }
}
/* Novo filtro (chip ou lateral): a grade recomeca no primeiro canal. */
static void gv_filtrar(const char *grupo,const char *pagina){
  gd_doca_opcoes_ret_ativo=0;gv_ov_origem.ativo=0;
  if(strcmp(gv_grupo,grupo))gd_grade_guardar();
  snprintf(gv_grupo,sizeof gv_grupo,"%s",grupo);gv_prev_trava[0]=0;
  gv_lin=gv_top=gv_off=gv_card=gd_cart_lin=0;gv_card_scroll=0;gv_rol=gv_rol_v=0;gv_tdesl=0;gv_tfoc=0;
  if(!gv_refiltrar()){gv_snap_force=1;gv_snapshot();}
  gv_zone=gv_cartoes()&&!strcmp(pagina,"cartoes")?6:0;gv_side_open=0;
  gv_go(pagina);
}
/* Programa futuro: OK marca/desmarca o lembrete (como no guia de sempre). */
static int gv_lembrete(GVCh *c,EpgProg *p){
  if(!c||!p||p->ini<=time(NULL))return 0;
  char msg[200];
  int r=guia_lembrete_alternar(c->id,c->nome,p->titulo,c->base,p->ini,p->fim);
  if(r==1)snprintf(msg,sizeof msg,i18n("Lembrete marcado: %s"),p->titulo);
  else if(r==0)snprintf(msg,sizeof msg,"%s",i18n("Lembrete cancelado"));
  else snprintf(msg,sizeof msg,"%s",i18n("Não cabe mais lembrete"));
  glem_aviso_curto(msg);
  return 1;
}
static void gv_acionar(const GVCh *c,int automatica){
  if(c&&!guia_acionar_linha(c->raw_idx,gv_janela_revisao,c->id,c->base,automatica))
    gv_snap_force=1;
}
static void gv_assistir(const char *id){
  if(!id||!id[0])return;
  if(!guia_preview_ligado()||(player_mini_no_guia_ativo()&&!strcmp(guia_canal_grupo_id(id),guia_canal_grupo_id(player_id_canal()))))guia_pedir_canal_id(id);
  else{guia_registrar_reproducao(id);guia_pedir_preview_id(id);}
}
/* Ir para canal: OK e os 2 s confirmam pelo mesmo caminho. A linha destacada
 * passa a ser o canal escolhido quando ele esta na janela da grade; senao a
 * previa automatica fica travada ate o proximo movimento de foco, para nao
 * pedir de volta o canal anterior 600 ms depois. */
static void gv_numero_confirmar(void){
  const char *id=NULL;int alvo=gv_numero_alvo(&id,NULL);
  char escolhido[96]="";if(alvo>=0&&id)snprintf(escolhido,sizeof escolhido,"%s",id);
  int tinha=gv_numero[0]!=0;
  gv_numero[0]=0;gv_numero_desde=0;
  if(!strcmp(screen,"numero"))gv_voltar();
  if(!escolhido[0]){
    if(tinha)glem_aviso_curto(i18n("Nenhum canal com esse número"));
    return;
  }
  int achou=0;
  if(gv_cartoes()){
    /* Cartoes desenha so quatro linhas do topo; um achado abaixo delas ainda
     * precisa mover a janela para virar uma linha visivel. */
    for(int k=0;k<gv_n;k++)if(gv_ch[k].raw_idx==alvo&&!strcmp(gv_ch[k].id,escolhido)){
      int pos=gv_off+k;
      if(k>=4){gv_off=pos-3;if(gv_off<0)gv_off=0;gv_snap_force=1;gv_snapshot();}
      gd_cart_lado=1;gd_cart_lin=gv_lin=pos;gv_zone=6;focus=-1;achou=1;break;}
  }else for(int k=0;k<gv_n;k++)if(gv_ch[k].raw_idx==alvo&&!strcmp(gv_ch[k].id,escolhido)){gv_lin=gv_off+k;gv_zone=0;gv_janela();achou=1;break;}
  /* Fora da janela copiada (GV_WIN linhas): procura na ordem da lista
   * filtrada e leva o foco ate o canal. Captura 5f30363d7: com 381 canais o
   * 102 sintonizava mas a Grade ficava na linha 0. */
  if(!achou&&gv_match>gv_n){
    if(gv_snap_force||!gv_idx_vale()){gv_snap_force=1;gv_snapshot();}
    int pos=gv_idx_ok?gv_idx_achar(escolhido,NULL,alvo):-1;
    if(pos>=0){
      if(gv_cartoes()){gv_off=pos;gd_cart_lado=1;gd_cart_lin=gv_lin=pos;gv_zone=6;focus=-1;}
      else{gv_off=pos-GV_WIN/3<0?0:pos-GV_WIN/3;gv_lin=pos;gv_zone=0;}
      achou=1;
      gv_snapshot_mover();
    }
  }
  gv_prev_trava[0]=0;
  if(!achou){GVCh *f=gv_focus();if(f){snprintf(gv_prev_trava,sizeof gv_prev_trava,"%s",f->id);gv_manter_linha(f->id,f->base);gv_snap_force=1;}}
  const char *origem;
  if(guia_canal_campos(alvo,NULL,NULL,NULL,NULL,&origem)){
    if(achou)gv_manter_linha(escolhido,origem);
    guia_acionar_linha(alvo,guia_busca_revisao(),escolhido,origem,0);
  }
  if(achou){gv_snap_force=1;gv_snapshot();}
}
/* Volta da tela cheia: a linha do canal que esta no ar recebe o foco. Trocar
 * de canal pelo mini guia muda o canal sem passar pela Grade, e o cabecalho e
 * o foco continuavam no de antes. Quem ja esta na linha certa fica como esta;
 * o filtro so cai quando o canal nao cabe nele. */
void g5ui_focar_canal(const char *id){
  if(!id||!id[0]||!gv_is(gv_pagina)||(strcmp(gv_pagina,"grade")&&!gv_cartoes()))return;
  char alvo[96];snprintf(alvo,sizeof alvo,"%s",guia_canal_grupo_id(id));
  gv_snap_force=1;gv_snapshot();
  GVCh *l=gv_focus(),*c=gv_canal_focado();
  const char *base=guia_preview_origem();
  if((l&&gv_mesma_linha(l->id,l->base,alvo,base))||(c&&gv_mesma_linha(c->id,c->base,alvo,base)))return;
  int pos=gv_achar_canal_pos(alvo,base);
  if(pos<0&&(gv_grupo[0]||gv_fonte[0])){
    char grupo[sizeof gv_grupo],fonte[sizeof gv_fonte];
    memcpy(grupo,gv_grupo,sizeof grupo);memcpy(fonte,gv_fonte,sizeof fonte);
    int off=gv_off;
    gv_grupo[0]=gv_fonte[0]=0;gv_off=0;gv_snap_force=1;gv_snapshot();
    pos=gv_achar_canal_pos(alvo,base);
    if(pos<0){   /* canal fora do Guia (oculto, lista antiga): o filtro fica */
      memcpy(gv_grupo,grupo,sizeof grupo);memcpy(gv_fonte,fonte,sizeof fonte);
      gv_off=off;gv_snap_force=1;gv_snapshot();
    }
  }
  if(pos<0)return;
  gv_manter_linha(alvo,base);
  gv_prev_trava[0]=0;gv_tfoc=0;gv_tdesl=0;
  gv_snap_force=1;gv_snapshot();
  gv_lin=pos;
  if(gv_cartoes()){gd_cart_lado=1;gd_cart_lin=pos;gv_zone=6;}
  else{gv_zone=0;gv_janela();}
  gv_side_open=0;focus=-1;
}
static int gv_activate(void){
  if(!gv_overlay()&&!gv_sports()&&gv_total_n&&(gv_zone==8||gv_zone==9)){
    int faixa=gd_filtro_foco();
    if(focus==GD_ID_VER_TODOS){gd_filtro_aplicar(0);gv_zone=gv_cartoes()?6:0;focus=-1;return 1;}
    /* OK no filtro aplicado abre todas as categorias; um clique em outro
     * filtro so aplica. */
    if(faixa>=0&&gd_faixa_seg.pende)gd_filtro_soltar();
    if(focus==GD_ID_TODAS||(faixa>=0&&faixa==gd_filtro_ativo())){
      /* A fonte pode ter mudado de ordem. Recentes só existe na faixa. */
      gv_zone=9;focus=GD_ID_CATEGORIA;
      for(int j=1;j<2+gv_cats;j++){
        if(!strcmp(gv_grupo,gd_grupo_filtro(j==1?1:j+1))){focus+=j;break;}
      }
      return 1;
    }
    if(gv_zone==8){if(faixa>=0)gd_filtro_aplicar(faixa);return 1;}
    int i=focus-GD_ID_CATEGORIA;
    if(i>=2)i++;
    if(i>=0&&i<3+gv_cats){
      focus=-1;
      gv_filtrar(gd_grupo_filtro(i),gv_cartoes()?"cartoes":"grade");
    }
    return 1;
  }
  GVCh *c;
  if(!strcmp(screen,"numero")){gv_numero_confirmar();return 1;}
  /* Smart Pin: so a partir da faixa, e no canal que a faixa nomeia. */
  if((focus==1410||focus==1411)&&gv_is(screen)&&!gv_overlay()&&gv_zone==7&&gd_faixa()==1){
    GVCh *sc=gd_sugerido();
    if(sc){if(focus==1410)guia_fixar_id(sc->id,1);else guia_sugestao_fixar_dispensar(sc->id);gv_snap_force=1;}
    gv_zone=0;focus=-1;return 1;}
  if(focus==1415&&!gv_overlay()){ajustes_definir_guia_previa_sem_som(!ajustes_guia_previa_sem_som());return 1;}
  if(gv_is(screen)&&!gv_overlay()&&gv_zone==7&&gd_faixa()==2&&(focus==1710||focus==1711)){
    if(focus==1710){guia_recarregar(0);gv_snap_force=1;}
    else{c=gv_canal_focado_ou_primeiro();snprintf(livetv_diag_canal,sizeof livetv_diag_canal,"%s",c?c->id:"");livetv_diag_pedida=1;}
    return 1;}
  if(!strcmp(screen,"opcoes")){
    if(focus==5120||focus==5121||focus==5110||focus==5123){gv_aj_troca();gd_op_sub=focus;focus=gd_op_escolhido(gd_op_sub);return 1;}
    if(focus==5122){ajustes_definir_guia_previa_sem_som(!ajustes_guia_previa_sem_som());return 1;}
    if(focus==5124){guia_recarregar(0);gv_snap_force=1;gd_op_atualiza=SDL_GetTicks()|1;return 1;}
    if(focus>=5125&&focus<=5131){   /* mudou, e o foco volta a linha (J-23) */
      if(focus<=5127){if(guia_preview_ligado()!=(focus!=5127))guia_definir_preview(focus!=5127);if(focus!=5127)ajustes_definir_guia_previa_destacar(focus==5125);}
      else if(focus<=5129){if((focus==5129)!=gd_doca_alta)gd_doca_alternar_altura();}
      else if((focus==5131)!=gd_op_ordem()){ajustes_rapido_passo(ajustes_rapido_op("guiaOrdemLocal"),1);gv_snap_force=1;}
      gv_voltar();return 1;}
    if(focus>=5100&&focus<=5105){
      int filtro=focus;gd_op_sub=0;int sport=gd_filtro_cat("sport"),film=gd_filtro_cat("film");
      gv_voltar();
      if(filtro==5102){gd_doca_opcoes_ret_ativo=0;gv_zone=0;focus=-1;gv_tdesl=0;gv_tfoc=0;gv_snap_force=1;gv_go("catchup");gv_zone=0;focus=-1;return 1;}
      gv_fonte[0]=0;
      const char *g=filtro==5101?GV_FAV:filtro==5103?GV_RECENT:filtro==5104&&sport>=0?gv_cat[sport]:filtro==5105&&film>=0?gv_cat[film]:"";
      char grupo[64];snprintf(grupo,sizeof grupo,"%s",g);
      gv_filtrar(grupo,gv_cartoes()?"cartoes":"grade");return 1;}
    if(focus==5111){int d=ajustes_guia_dias();ajustes_definir_guia_dias(d==1?3:d==3?7:1);gv_tdesl=0;gv_tfoc=0;gv_snap_force=1;epg_recarregar();return 1;}
    if(focus>=GD_OP_FONTE_ID&&focus<GD_OP_FONTE_ID+GD_OP_FONTE_MAX){GuiaFonteSaude f;if(guia_fonte_saude(focus-GD_OP_FONTE_ID,&f)){gd_op_sub=0;gv_voltar();snprintf(gv_fonte,sizeof gv_fonte,"%s",f.chave);gv_filtrar("",gv_cartoes()?"cartoes":"grade");}return 1;}
    if(focus==5132){
      /* So regras, sem nada agendado nem salvo: a lista estaria vazia. */
      if(dvrregra_n()&&layout_tv_ativo()&&!dvr_listar_agendados(NULL,0)&&!dvr_listar_gravacoes(NULL,0)){gr_sel=-1;gv_go("dvr-regras");focus=GR_REGRA;return 1;}
      gv_go("dvr-lista");return 1;}
    if(focus==5133){gv_edremoto_abrir();return 1;}
    if(focus==5134){sources_options=0;gv_go("ajustes");return 1;}
    if(focus==5135){gv_go("pastas");return 1;}
    return 1;}
  if(!strcmp(screen,"busca-tv")){
    /* Campo: no desktop o teclado do app; na TV o campo abre a Busca do
     * Spotlight (teclado proprio, IME e voz), como Voz e Usar o celular. */
    if(focus==5150){
#ifdef NV_DESKTOP_UI
      input(5,i18n("Buscar"),query,0);
#else
      gv_voltar();gv_busca_abrir();
#endif
      return 1;}
    if(focus>=5151&&focus<5151+gd_nachados){
      GdAchado *h=&gd_achados[focus-5151];
      if(h->gen!=gd_busca_gen)return 1;
      SpotTVResultado r={.tipo=h->tipo,.indice=-1,.inicio=h->ini};
      snprintf(r.id,sizeof r.id,"%s",h->id);snprintf(r.nome,sizeof r.nome,"%s",h->nome);
      gv_voltar();gv_busca_resultado(&r);return 1;}
    if(focus==5158){query[0]=0;gd_busca_invalidar();focus=5150;return 1;}
    if(focus==5156||focus==5157){gv_voltar();gv_busca_abrir();return 1;}
    return 1;}
  if(!strcmp(screen,"vincular-epg")){
    c=gv_canal_focado_ou_primeiro();
    if(!c){gv_voltar();return 1;}
    if(focus==5140){
      char limpo[160];guia_nome_limpo(c->nome,limpo,sizeof limpo);
      snprintf(query,sizeof query,"%s",limpo[0]?limpo:c->nome);
      gv_go("busca-tv");focus=5150;
    }else if(focus==5146)gv_voltar();
    else if(focus>=5141&&focus<=5143){int idx=focus-5141;
      if(idx<gv_epg_nsug){int ep=gv_epg_sug[idx];guia_epg_manual_definir(c->id,epg_canal_fonte(ep),epg_canal_id(ep));gv_snap_force=1;gv_voltar();}}
    else if(focus==5144){guia_epg_manual_definir(c->id,NULL,NULL);gv_snap_force=1;gv_voltar();}
    else if(focus==5145){guia_epg_manual_definir(c->id,"","-");gv_snap_force=1;gv_voltar();}
    return 1;}
  if(!strcmp(screen,"canal-opcoes")){
    c=gv_canal_focado_ou_primeiro();
    if(!c){gv_voltar();return 1;}
    if(gd_canal_sub){
      int i=focus-GD_CF_ID;
      if(i>=0&&i<gd_ncf){
        if(!gd_cf[i].uso&&guia_canal_trocar(c->id,gd_cf[i].id))gv_snap_force=1;
        gv_voltar();}
      return 1;}
    if(focus==1927){gv_aj_troca();gd_canal_sub=1;focus=GD_CF_ID;return 1;}
    if(focus==1928){
      if(!gd_perfil_pin())return 1;   /* a linha ja diz o que falta */
      snprintf(gv_pin_canal,sizeof gv_pin_canal,"%s",c->id);
      if(pr_tem(1,c->id))want_pin(3);else{pr_alternar(1,c->id);gv_snap_force=1;}
      return 1;}
    if(focus==1920){guia_alternar_favorito(c->id);gv_snap_force=1;gv_voltar();}
    else if(focus==1921){
      char disp[160];const char *nd=gv_nome_disp(c,disp,sizeof disp);
      snprintf(gv_ed_canal_id,sizeof gv_ed_canal_id,"%s",c->id);
      input(9,i18n("Editar nome do canal"),nd[0]?nd:c->nome,0);
    }else if(focus==1924){
      snprintf(gv_ed_canal_id,sizeof gv_ed_canal_id,"%s",c->id);
      input(10,i18n("Buscar logo do canal"),c->logo,0);
    }else if(focus==1925){gv_go("pastas");}
    else if(focus==1926){EpgProg *p=gv_prog(c);if(p&&p->ini>time(NULL))gv_lembrete(c,p);else{
        EpgProg nx;if(guia_programa_proximo(c->id,time(NULL),0,&nx)){GVCh k=*c;gv_lembrete(&k,&nx);}}gv_voltar();}
    else if(focus==1923){
      gv_go("vincular-epg");
      char limpo[160];guia_nome_limpo(c->nome,limpo,sizeof limpo);
      gv_epg_nsug=epg_sugerir_pct(limpo[0]?limpo:c->nome,gv_epg_sug,gd_epg_pct,3);
      if(!gv_epg_nsug)gv_epg_nsug=epg_sugerir_pct(c->nome,gv_epg_sug,gd_epg_pct,3);
      focus=gv_epg_nsug>0?5141:5140;
    }
    else if(focus==1916){
      char motivo[192]="";
      if(!dvr_suportado(motivo,sizeof motivo)){
        glem_aviso_curto(motivo[0]?motivo:i18n("Indisponível nesta TV"));
      }else{
        time_t now=time(NULL);EpgProg *p=gv_prog(c),nx;
        if(p&&p->fim<=now){
          glem_aviso_curto(i18n("Não foi possível agendar a gravação"));
          gv_voltar();return 1;
        }
        if(!p&&guia_programa_proximo(c->id,now,0,&nx))p=&nx;
        time_t pini=p?p->ini:now,pfim=p?p->fim:now+3600;
        const char *ptit=(p&&p->titulo&&p->titulo[0])?p->titulo:c->nome;
        if(dvr_agendado(c->id,pini)){
          int ok=dvr_cancelar(c->id,pini);
          glem_aviso_curto(i18n(ok?"Gravação cancelada":"Não foi possível cancelar"));
        }else{
          char disp[160];const char *nd=gv_nome_disp(c,disp,sizeof disp);
          if(p&&layout_tv_ativo()){gr_abrir_programa(c->id,nd[0]?nd:c->nome,ptit,pini,pfim);return 1;}
          int ok=dvr_agendar(c->id,nd[0]?nd:c->nome,ptit,pini,pfim,0);
          glem_aviso_curto(i18n(ok?"Gravação agendada":"Não foi possível agendar a gravação"));
        }
        gv_voltar();
      }
    }
    return 1;}
  if(gr_ativar())return 1;
  if(aq_ativar())return 1;
  if(gv_dvr_comp_activate())return 1;
  if(gv_sheet()||!strncmp(screen,"epg-",4)){
    if(!strcmp(screen,"ajustes")){
      if(focus==1936){gv_voltar();return 1;}
      if(!gv_aj_sub&&focus==1937){sources_options=0;g5ui_open("fontes-gerenciar");return 1;}
      if(!gv_aj_sub&&focus==1949&&layout_tv_ativo()){gv_go("epg-saude");focus=1970;return 1;}
      if(!gv_aj_sub&&(focus==1944||focus==1947||focus==1949||focus==1962)){gv_aj_open(focus);return 1;}
      if(gv_aj_sub==1962){
        if(focus==1965)canallista_atalhos_ver();else canallista_setas_definir(focus==1964);
        return 1;
      }
      if(gv_aj_sub==1937||gv_aj_sub==1949){
        if(focus>=1985&&focus<1991){
          if(gv_aj_sub==1937){guia_fonte_alternar(gv_aj_source_off+focus-1985);gv_snap_force=1;}
          else epg_recarregar();
        }else if(focus==1955)g5ui_open("setup-tipo");
        else if(focus==1975)input(4,"URL XMLTV",draft.xmltv,0);
        else if(focus==1956||focus==1957){gv_aj_source_off+=focus==1956?-6:6;focus=1985;}
        return 1;
      }
      if(focus==1940)guia_definir_preview(!guia_preview_ligado());
      else if(focus==1943||focus==1944)ajustes_definir_guia_previa_destacar(focus==1943);
      else if(focus==1945)ajustes_definir_guia_previa_sem_som(!ajustes_guia_previa_sem_som());
      else if(focus==1946||focus==1947||focus==1958){ajustes_definir_guia_dias(focus==1958?7:focus==1947?3:1);gv_tdesl=0;gv_tfoc=0;gv_snap_force=1;epg_recarregar();}
      else if(focus==1948)ajustes_definir_vidro(!ajustes_vidro());
      else if(focus==1938)want_pin(1);
      else if(focus==1966)ajustes_tv_pedido=1;
      else if(focus==1939)g5ui_open("multiview-2");
      else if(focus==1959){
        c=gv_canal_focado_ou_primeiro();
        snprintf(livetv_diag_canal,sizeof livetv_diag_canal,"%s",c?c->id:"");
        livetv_diag_pedida=1;
      }
    }else if(!strcmp(screen,"pastas")){
      /* sem pastas ainda: nada a abrir */
    }else if(!strncmp(screen,"epg-",4)&&strcmp(screen,"epg-saude")){
      if(focus==1960)gv_voltar();else if(focus==1961)gv_go("epg-verificando");
    }else if(!strcmp(screen,"epg-saude")){
      gd_saude_montar();
      if(focus==1975)input(4,"URL XMLTV",draft.xmltv,0);
      else if(focus==1976&&gd_saude_pag>0){gd_saude_pag--;focus=1970;}
      else if(focus==1977&&(gd_saude_pag+1)*GD_SAUDE_PAG<gd_saude_total){gd_saude_pag++;focus=1970;}
      else if(focus>=1970&&focus<1970+GD_SAUDE_PAG){
        int idx=gd_saude_pag*GD_SAUDE_PAG+(focus-1970);
        if(idx>=0&&idx<gd_saude_total){
          if(gd_saude_itens[idx].tipo==0&&gd_saude_itens[idx].falha_ou_cache)guia_recarregar(0);
          epg_recarregar();gv_snap_force=1;gv_voltar();
        }
      }
    }
    return 1;}
  if(!strcmp(screen,"fontes-erro")){
    if(focus>=1990&&focus<1993)gv_go("epg-verificando");
    else if(focus==1710){guia_recarregar(0);gv_voltar();}
    else if(focus==1711){
      c=gv_canal_focado_ou_primeiro();
      snprintf(livetv_diag_canal,sizeof livetv_diag_canal,"%s",c?c->id:"");
      livetv_diag_pedida=1;
    }else gv_voltar();return 1;}
  if((!strcmp(screen,"vazio")||!gv_total_n)&&!gv_sports()&&focus>=1700){
    GuiaFonteSaude source;
    if(focus>=4000&&guia_fonte_saude(focus-4000,&source)&&!guia_fonte_ligada(focus-4000)){
      if(guia_fonte_alternar(focus-4000)){gv_snap_force=dirty=1;gv_zone=0;focus=-1;if(!strcmp(screen,"vazio"))gv_go("grade");}
    }
    else if(focus==1710){guia_recarregar(0);gv_snap_force=1;}
    else if(focus==1700||focus==1701){use_saved=0;draft.type=focus==1700?1:0;draft.live=draft.movies=draft.series=draft.epg=1;g5ui_open("setup-credenciais");}
    else if(focus==1702){input(4,"URL XMLTV",draft.xmltv,0);}
    else if(focus==1704){use_saved=0;draft.type=1;draft.live=draft.movies=draft.series=draft.epg=1;g5ui_open("setup-arquivo");}
    else if(focus==1703){use_saved=0;draft.live=draft.movies=draft.series=draft.epg=1;phone();}
    else g5ui_open("fontes-gerenciar");
    return 1;
  }
  int topo=(focus>=1100&&focus<1108)||(focus>=1200&&focus<1300)||(gv_sports()&&((focus>=1302&&focus<=1305)||(focus>=1320&&focus<1320+gv_cats)));
  if(topo){
    if(focus<1108)gv_zone=5;else if(focus<1300){gv_zone=4;gv_chipi=focus-1200;}
    else{gv_zone=3;gv_sb=focus<=1305?focus-1300:focus-1314;}
  }
  if(gv_sports()&&!topo)return gs_activate();
  if(gv_zone==5){
    int id=focus-1100;
    if(id==0)gv_go("grade");
    else if(id==1)gv_go("cartoes");
    else if(id==2)gv_go("esportes-ligas");
    else if(id==3){g5ui_open("vod-filmes");if(strcmp(screen,"vod-kids")){nav=3;vod_return_focus=VOD_ITEM;}}
    else if(id==4){query[0]=0;gv_go("busca-tv");focus=5150;}
    else if(id==5){sources_options=0;gv_go("opcoes");focus=5120;}
    else if(id==6)g5ui_open("multiview-2");
    else if(id==7)minha_noite_pedida=1;
    return 1;}
  if(gv_zone==3){
    if(gv_overlay()){gv_voltar();gv_zone=3;}
    if(gv_sb>=6&&gv_sb-6<gv_cats)gv_filtrar(gv_cat[gv_sb-6],gv_cartoes()?"cartoes":"grade");
    else if(gv_sb==2)gv_filtrar("",gv_cartoes()?"cartoes":"grade");
    else if(gv_sb==3)gv_filtrar(GV_FAV,gv_cartoes()?"cartoes":"grade");
    else if(gv_sb==5){gv_tdesl=0;gv_tfoc=0;gv_snap_force=1;gv_go("catchup");gv_zone=0;}
    else if(gv_sb==4)gv_filtrar(GV_RECENT,gv_cartoes()?"cartoes":"grade");
    return 1;}
  if(gv_zone==2){c=gv_hero_channel(gv_cartoes()?gv_canal_cartao():gv_focus());if(c)gv_acionar(c,0);return 1;}
  if(gv_zone==1){if(gv_pin>=gv_npins){gd_filtros_entrar();return 1;}c=gv_canal_focado();if(c)gv_acionar(c,0);return 1;}
  if(gv_zone==6&&!gd_cart_lado){
    GdTile t;
    if(gd_tile_get(gv_card,&t)){char g[64];snprintf(g,sizeof g,"%s",t.grupo);int k=gv_card;
      if(gk_pagina())gk_tocar(k);
      if(gk_pagina()&&!strcmp(gv_grupo,g))g[0]=0;   /* OK na categoria ligada limpa o filtro */
      gv_fonte[0]=0;float rol=gv_card_scroll;gv_filtrar(g,"cartoes");gv_card_scroll=rol;   /* a grade de cartoes nao anda no OK */
      gv_zone=6;gd_cart_lado=0;gv_card=k;gd_cart_revelar();}
    return 1;}
  if(gv_zone==6||gv_zone==0){c=gv_canal_focado();if(gk_pagina())gk_tocar(1000+gd_cart_lin);
    if(c){EpgProg *p=gv_prog(c);
      /* Sem programa no ar, uma grade atrasada pode expor so o proximo
       * programa. Ele nao vira lembrete no OK do agora; isso so vale depois
       * de a pessoa navegar explicitamente no tempo. */
      if(p&&p->ini>time(NULL)&&!gv_tfoc)p=NULL;
      if(aq_passou(c->id,p)){aq_tocar(c->id,p->titulo&&p->titulo[0]?p->titulo:c->nome,p->ini,p->fim);return 1;}
      if(!gv_lembrete(c,p))gv_acionar(c,0);}
    return 1;}
  return 1;
}
/* OK segurado (NV_HOLD, segurar.h): opcoes do canal; no dock, desafixa. */
static void gv_ok_segurado(void){
  if(gv_sports()&&focus>=2200&&focus<2200+GS_LISTA_VIS){
    int i=gs_page*GS_LISTA_COLS+focus-2200;if(i<gs_n){gs_selected=gs_games[i];gs_open("esportes-onde-assistir");}return;
  }
  if(gv_zone==1){GVCh *c=gv_canal_focado();if(c){guia_alternar_favorito(c->id);gv_snap_force=1;if(gv_pin>0&&gv_pin>=gv_npins-1)gv_pin--;}return;}
  if((gv_zone==0||(gv_zone==6&&gd_cart_lado))&&gv_canal_focado()&&layout_tv_ativo()){   /* D-20 */
    GVCh *c=gv_canal_focado();EpgProg *p=gv_prog(c);char d[160];
    if(aq_passou(c->id,p)){aq_abrir_passou(c->id,gv_nome_disp(c,d,sizeof d),p);return;}
  }
  if((gv_zone==0||(gv_zone==6&&gd_cart_lado))&&gv_canal_focado()){gv_go("canal-opcoes");focus=1927;}
}
static int gv_zona_ok(int z){
  if(z==1)return gv_total_n>0;
  if(z==7)return gd_faixa()!=0;
  if(z==6)return gv_cartoes()&&gv_n>0;
  if(z==0)return !gv_cartoes()&&gv_match>0;
  return 1;
}
static void gv_tempo_ajustar_grade(void){
  time_t t0=gv_tbase();
  int min=(int)((gv_tempo()-t0)/60);
  while(min<gv_tdesl&&gv_tdesl>0)gv_tdesl-=30;
  while(min>=gv_tdesl+90)gv_tdesl+=30;
  /* Seta presa: a janela vai na frente do foco, que nao chega na borda. */
  if(gd_segura(0)>0)while(min>=gv_tdesl+60)gv_tdesl+=30;
  else if(gd_segura(0)<0)while(gv_tdesl>0&&min<gv_tdesl+30)gv_tdesl-=30;
  if(gv_tdesl<0)gv_tdesl=0;
  int max_minutes=ajustes_guia_dias()*24*60;
  if(gv_tdesl>max_minutes)gv_tdesl=max_minutes;
  gv_snap_janela=1;
}
static int gv_tempo_agora(void){
  if(!gv_tfoc)return 0;
  gv_tfoc=0;gv_tempo_ajustar_grade();
  return 1;
}
/* Proximo programa (dir 1) ou anterior (-1) do canal em foco; a grade anda em
 * passos de meia hora para o programa caber na janela. Em programas longos
 * (> 1 h, G-03) preserva o cursor temporal de 30 min dentro do alcance. */
static int gv_tempo_passo(int dir){
  GVCh *c=gv_focus();EpgProg *p=gv_prog(c);
  time_t now=time(NULL),cur=gv_tempo(),alvo=0;
  time_t limite=now+(time_t)ajustes_guia_dias()*86400;
  if(dir<0&&gv_tfoc&&(!c||!c->np))return gv_tempo_agora();
  if(!c||!c->np)return 0;
  /* Passo de meia hora dentro de um programa longo (G-03): o foco fica no mesmo
   * bloco, entao a janela anda junto. Sem isso a seta nao mudava nada na tela. */
  int passo_interno=0;
  if(dir>0){
    if(p&&p->ini>now&&!gv_tfoc)alvo=p->ini;
    else if(p&&p->ini<=cur&&p->fim>cur+2100&&p->fim-p->ini>3600){
      alvo=cur+1800;passo_interno=1;
    }else{
      time_t de=p?p->fim:cur;
      for(int i=0;i<c->np;i++)if(c->p[i].ini>=de){alvo=c->p[i].ini;break;}
    }
    if(!alvo)return 0;
  }else{
    if(!p)return gv_tempo_agora();
    if(gv_tfoc&&gv_tfoc>p->ini&&p->fim-p->ini>3600){
      time_t ant=gv_tfoc-1800;
      if(!gv_past()&&ant<=now&&p->ini<=now)return gv_tempo_agora();
      alvo=ant>p->ini?ant:p->ini;passo_interno=-1;
    }else{
      for(int i=c->np-1;i>=0;i--)if(c->p[i].fim<=p->ini){alvo=c->p[i].ini;break;}
      if(!alvo)return gv_past()?0:gv_tempo_agora();
      if(!gv_past()&&alvo<now&&p->ini<=now)return 0;   /* ao vivo: ESQUERDA vai a lateral */
      if(!gv_past()&&alvo<now&&p->ini>now)return gv_tempo_agora();
    }
  }
  if(alvo>limite)return 0;
  gv_tfoc=alvo<=now&&now<alvo+60&&!gv_past()?0:alvo;
  if(!gv_past()&&alvo<=now){
    for(int i=0;i<c->np;i++)if(c->p[i].ini==alvo&&c->p[i].fim>now){gv_tfoc=0;break;}
  }
  if(passo_interno)gv_tdesl+=30*passo_interno;
  gv_tempo_ajustar_grade();
  return 1;
}
static void gv_mover_linha(int d){
  int n=gv_match;if(n<1)return;
  int l=gv_lin+d;if(l<0)l=0;if(l>n-1)l=n-1;
  gd_margem=1;gv_lin=l;gv_janela();
}
/* A biblioteca lateral nao tem mais entrada pelo controle: as categorias
 * vivem na faixa (G-16) e na grade (G-17). O painel fica para a leitura do
 * estado antigo e para os testes de identidade. */
static __attribute__((unused)) void gv_side_enter(void){
  if(!gv_total_n&&!gv_sports())return;
  gv_exit_armed=0;
  if(gv_zone!=3){gv_return_zone=gv_zone;gv_return_focus=focus;gv_salvar_foco_id(&gv_side_origem);}
  if(!gv_side_open){
    if(gv_past())gv_sb=5;
    else if(!gv_grupo[0])gv_sb=2;
    else if(!strcmp(gv_grupo,GV_FAV))gv_sb=3;
    else if(!strcmp(gv_grupo,GV_RECENT))gv_sb=4;
    else{
      int achou=0;
      for(int i=0;i<gv_cats;i++)if(!strcmp(gv_cat[i],gv_grupo)){gv_sb=6+i;achou=1;break;}
      if(!achou)gv_sb=2;
    }
  }
  gv_side_open=1;gv_zone=3;if(!gv_sb_tem(gv_sb))gv_sb=2;
}
static void gv_side_leave(void){
  gv_side_open=0;
  if(gv_side_origem.ativo){
    gv_restaurar_foco_id(&gv_side_origem);
    gv_side_origem.ativo=0;
  }else{
    gv_zone=gv_return_zone;focus=gv_return_focus;
    gd_doca_ajustar_recorte_baixo();
  }
}
/* Options has one vertical focus target per row, including each picker. */
static void gv_ajustes_move(SDL_Keycode k){
#ifdef NV_TOUCH_UI
  toquerol_limpar(&gv_aj_touch);
#endif
  int ids[16],n=0;
  int tv=layout_tv_ativo();   /* a Ilha nao tem disco de fechar: Voltar fecha */
  if(!gv_aj_sub){n=(int)(sizeof gv_aj_ids/sizeof *gv_aj_ids)-tv;memcpy(ids,gv_aj_ids+tv,(size_t)n*sizeof *ids);
    if(tv){static const int t[]={1947,1948,1962,1937,1949,1938,1959,1966};n=(int)(sizeof t/sizeof *t);memcpy(ids,t,sizeof t);}   /* a ordem da folha (A-01) */
  }else if(gv_aj_sub==1962){ids[n++]=1963;ids[n++]=1964;ids[n++]=1965;}
  else{
    if(!tv)ids[n++]=1936;
    if(gv_aj_sub==1944||gv_aj_sub==1947){
      int first=gv_aj_sub==1944?1943:1946;ids[n++]=first;ids[n++]=first+1;
      if(gv_aj_sub==1947)ids[n++]=1958;
    }else{
      GuiaFonteSaude source;
      for(int i=0;i<6&&guia_fonte_saude(gv_aj_source_off+i,&source);i++)ids[n++]=1985+i;
      ids[n++]=gv_aj_sub==1937?1955:1975;
      if(gv_aj_source_off)ids[n++]=1956;
      if(guia_fonte_saude(gv_aj_source_off+6,&source))ids[n++]=1957;
    }
  }
  if(k==SDLK_LEFT||k==SDLK_RIGHT){
    if(k==SDLK_RIGHT&&focus==1956&&ids[n-1]==1957)focus=1957;
    else if(k==SDLK_LEFT&&focus==1957&&gv_aj_source_off)focus=1956;
    return;
  }
  for(int i=0;i<n;i++)if(ids[i]==focus){int next=i+(k==SDLK_UP?-1:1);if(next>=0&&next<n)focus=ids[next];return;}
}
static void gv_point_focus(int id){
  if(gv_overlay()||gv_sports())return;
  if(id>=1100&&id<=1107)gv_zone=5;
  else if(id>=GD_ID_FILTRO&&id<=GD_ID_VER_TODOS)gv_zone=8;
  else if(id>=GD_ID_CATEGORIA&&id<GD_ID_CATEGORIA+2+gv_cats)gv_zone=9;
  else if(id==1314)gv_zone=2;
  else if(id>=1400&&id<1400+gv_npins){gv_zone=1;gv_pin=id-1400;}
  else if(((id==1410||id==1411)&&gd_faixa()==1)||((id==1710||id==1711)&&gd_faixa()==2)){gv_zone=7;focus=id;}
  else if(id>=GD_ID_TILE&&id<GD_ID_TILE+gd_tile_count()){gv_zone=6;gd_cart_lado=0;gv_card=id-GD_ID_TILE;gd_cart_revelar();}
  else if(!gv_cartoes()&&id>=GD_ID_LINHA&&id<GD_ID_LINHA+gv_match){gv_zone=0;gv_lin=id-GD_ID_LINHA;gv_janela();}
  else if(gv_cartoes()&&id>=GD_ID_CARTAO&&id<GD_ID_CARTAO+gv_match){gv_zone=6;gd_cart_lado=1;gd_cart_lin=gv_lin=id-GD_ID_CARTAO;}
}
static int gv_event(SDL_Keycode k,int repeat){
  if(!gv_overlay()&&gd_doca_opcoes_sem_input())return 1;
  if((!strcmp(screen,"dvr-lista")||!strcmp(screen,"edremoto-tv"))&&gv_dvr_comp_event(k,repeat))return 1;
  if(gr_tela()&&!((k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE)&&repeat)&&gr_tecla(k))return 1;
  int ok=k==SDLK_RETURN||k==SDLK_KP_ENTER;
  int back=k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE;
  if(back&&repeat)return 1;   /* repeticao nunca dispara exclusoes ou fechamentos em serie */
  if(!gv_overlay()&&!gv_sports()&&!gv_side_open&&gv_total_n&&(gv_zone==8||gv_zone==9)){
    if(back){
      gv_consumir_keyup=k;
      if(gv_zone==9)gd_filtros_entrar();
      /* Subiu com Voltar (ou sem canais para voltar): de novo, sai do Guia. */
      else if(gv_exit_armed||gv_match<1||layout_desktop_ativo()){guia_fechar();g5ui_close();gv_exit_armed=0;}
      else{gd_filtro_soltar();gv_zone=gv_cartoes()?6:0;focus=-1;}
      return 1;
    }
    if(ok)return repeat?1:gv_activate();
    if(gv_zone==9){
      int i=focus-GD_ID_CATEGORIA,n=2+gv_cats,c=GD_COL_CATEGORIAS;
      if(i<0||i>=n)i=0;
      if(k==SDLK_LEFT&&i%c)i--;
      if(k==SDLK_RIGHT&&i%c<c-1&&i+1<n)i++;
      if(k==SDLK_UP&&i>=c)i-=c;
      if(k==SDLK_DOWN&&(i/c+1)*c<n)i=i+c<n?i+c:n-1;
      focus=GD_ID_CATEGORIA+i;return 1;
    }
    if(k==SDLK_LEFT||k==SDLK_RIGHT){if(focus!=GD_ID_VER_TODOS)gd_filtro_andar(k==SDLK_LEFT?-1:1,repeat);}
    else if(k==SDLK_UP){if(focus==GD_ID_VER_TODOS)gd_filtros_entrar();else{gd_filtro_soltar();gv_zone=5;focus=1104;}}
    else if(k==SDLK_DOWN){
      gd_filtro_soltar();
      if(gv_match<1){focus=GD_ID_VER_TODOS;return 1;}
      gv_zone=1;gv_pin=0;focus=-1;
    }
    if(k!=SDLK_DOWN)return 1;
  }
  if(!strcmp(screen,"ajustes")&&gv_arrow(k)){gv_ajustes_move(k);return 1;}
  if(gv_side_open){
    if(k==SDLK_RIGHT||back){
      if(back){gv_consumir_keyup=k;if(gv_ok_pressionado)gv_ok_solta_consumir=1;}
      gv_side_leave();gv_exit_armed=k!=SDLK_RIGHT;return 1;
    }
    if(k==SDLK_UP||k==SDLK_DOWN){int d=k==SDLK_UP?-1:1,s=gv_sb+d;while(s>=0&&s<GV_SB_N&&!gv_sb_tem(s))s+=d;if(s>=0&&s<GV_SB_N)gv_sb=s;return 1;}
    if(ok&&!repeat){if(!gv_is(screen))gv_go("grade");gv_zone=3;gv_activate();gv_side_open=0;return 1;}
    return 1;
  }
  if(back){
    gv_ok_desde=0;gv_ok_longo=0;
    gv_consumir_keyup=k;if(gv_ok_pressionado)gv_ok_solta_consumir=1;
    /* G-07: Backspace apaga um digito renovando 2 s; Escape/AC_BACK cancela direto. */
    if(!strcmp(screen,"numero")){
      if(k==SDLK_BACKSPACE&&gv_numero[0]){
        size_t n=strlen(gv_numero);gv_numero[n-1]=0;gv_numero_desde=SDL_GetTicks();
        if(n>1)return 1;
      }
      gv_numero[0]=0;gv_numero_desde=0;gv_voltar();return 1;
    }
    /* G-08: Back nos resultados retorna ao campo de busca antes de fechar. */
    if(!strcmp(screen,"busca-tv")&&focus!=5150){focus=5150;return 1;}
    if(gv_sports()){gs_back();return 1;}
    if(gv_overlay()){gv_voltar();return 1;}
    if(gv_past()){gv_go(gv_cartoes()?"cartoes":"grade");if(gv_zone!=6)gv_zone=0;return 1;}
    if(gk_voltar())return 1;
    /* Desktop: the native sidebar is always there, so Back leaves the page. */
    if(gv_exit_armed||layout_desktop_ativo()){guia_fechar();g5ui_close();gv_exit_armed=0;return 1;}
    if((gv_zone==0||gv_zone==6)&&gv_total_n){gd_filtros_entrar();gv_exit_armed=1;return 1;}
    /* Retrace the vertical controls before leaving content. */
    if(gv_total_n){
      if(gv_zone==5){
        if(focus<1104){focus=1104;return 1;}
        gv_zone=gv_zona_ok(1)?1:gv_cartoes()?6:0;return 1;
      }
      if(gv_zone==7){gv_zone=0;focus=-1;return 1;}
      if(gv_zone==2){gv_zone=gv_zona_ok(1)?1:gv_cartoes()?6:0;return 1;}
      if(gv_zone==1){gv_zone=gv_cartoes()?6:0;return 1;}
    }
    guia_fechar();g5ui_close();return 1;}
  if(gv_lista()){
    /* Cabecalho 1100..1103 (antes de gs_arrow): setas movem candidato; Baixo cancela;
     * Esquerda em 1100 so abre Biblioteca na rota local do Guia (nao em Esportes nem vazio). */
    if(!gv_overlay()&&focus>=1100&&focus<=1103){
      if(k==SDLK_LEFT){
        if(focus>1100)focus--;
        return 1;
      }
      if(k==SDLK_RIGHT){if(focus<1103)focus++;return 1;}
      if(k==SDLK_DOWN){
        if(gv_zone==5&&gv_return_focus>=1700){gv_zone=gv_return_zone;focus=gv_return_focus;return 1;}
        if(!gv_sports()&&!gv_total_n&&!layout_tv_ativo()){focus=1104;return 1;}
        if(gv_sports()&&gv_return_focus>=2000){gv_zone=gv_return_zone;focus=gv_return_focus;return 1;}
        nav_spatial(SDLK_DOWN);return 1;
      }
      if(k==SDLK_UP)return 1;
      if(ok&&!repeat){activate(focus);return 1;}
      return 1;
    }
    if(gv_sports()&&gv_arrow(k)&&gs_arrow(k,repeat))return 1;
    /* Folha aberta: as setas andam so entre os controles dela (o fundo nao se
     * registra com folha aberta); sem vizinho, o foco fica onde esta. */
    if(gv_overlay()&&!gv_sports()&&gv_arrow(k)){nav_spatial(k);return 1;}
    if(gv_zone==5&&k==SDLK_DOWN&&gv_return_focus>=1700){gv_zone=gv_return_zone;focus=gv_return_focus;return 1;}
    if(focus>=1104&&focus<=1107){
      if(k==SDLK_LEFT){if(focus>1104)focus--;return 1;}
      if(k==SDLK_RIGHT){if(focus<1107)focus++;return 1;}
      if(k==SDLK_UP){focus=1100+(gv_sports()?2:gv_cartoes()?1:0);return 1;}
      if(ok&&!repeat){activate(focus);return 1;}
    }
    if(k==SDLK_UP&&focus>=1200&&gv_total_n){gv_return_focus=focus;gv_return_zone=gv_zone;gv_zone=5;focus=1100+(gv_sports()?2:0);return 1;}
    if(k==SDLK_LEFT){
      int at=-1,left=0;for(int i=0;i<num_focus;i++)if(next_focus[i]==focus)at=i;
      if(at>=0)for(int i=0;i<num_focus;i++)if(i!=at&&next_focus[i]>=1700&&focus_rect[i].x+focus_rect[i].w<=focus_rect[at].x+1&&fabsf(focus_rect[i].y-focus_rect[at].y)<30)left=1;
      if(!left)return 1;
    }
    if(k==SDLK_UP||k==SDLK_DOWN||k==SDLK_LEFT||k==SDLK_RIGHT){
      if(!nav_spatial(k)){
        if(k==SDLK_UP){gv_zone=5;focus=1100+(gv_sports()?2:0);}
      }return 1;
    }
    if(ok&&!repeat){
      gv_ok_desde=0;
      if(!gv_sports()&&!gv_overlay()&&!gv_total_n&&layout_tv_ativo()&&focus>=1700){mn_tocar(focus);return 1;}
      if(gv_sports()&&focus>=2200&&focus<2200+(gfx_escala_txt()<1?GS_LISTA_VIS:6)){gv_ok_desde=SDL_GetTicks();if(!gv_ok_desde)gv_ok_desde=1;gv_ok_longo=0;return 1;}
      return gv_activate();
    }
    if(!strcmp(screen,"vazio")||!gv_total_n||gv_sports())return 1;
    if(!(k>=SDLK_0&&k<=SDLK_9))return 1;
  }
  if(k>=SDLK_0&&k<=SDLK_9&&(!gv_overlay()||!strcmp(screen,"numero"))){
    if(repeat)return 1;
    size_t n=strlen(gv_numero);
    if(n<4){gv_numero[n]=(char)('0'+(k-SDLK_0));gv_numero[n+1]=0;gv_numero_desde=SDL_GetTicks();}
    if(strcmp(screen,"numero"))gv_go("numero");
    return 1;}
  if(!strcmp(screen,"numero")){if(ok&&!repeat)return gv_activate();return 1;}
  /* t: dock baixa <-> alta, so na aba Grade (contrato q6pa3s, T4). */
  if(k==SDLK_t&&!repeat&&!gv_overlay()&&!gv_sports()){
    if(!gv_cartoes())gd_doca_alternar_altura();
    return 1;
  }
  if(ok){
    /* Abas e controles nao tem acao de segurar: respondem ao apertar. */
    if(gv_zone==5&&!gv_overlay()&&!gv_side_open){
      if(repeat)return 1;
      gv_ok_desde=0;gv_ok_solta_consumir=gv_ok_pressionado;return gv_activate();
    }
    if(!repeat){gv_ok_desde=SDL_GetTicks();if(!gv_ok_desde)gv_ok_desde=1;gv_ok_longo=0;}
    return 1;}
  if(gk_seta(k))return 1;
  int chp=k==SDLK_PAGEUP||k==SDLK_PAGEDOWN;
  if(chp&&gv_zone==0){gv_mover_linha((k==SDLK_PAGEUP?-1:1)*gd_vis(gd_doca()));return 1;}
  if(chp&&gv_zone==6&&gd_cart_lado){
    int salto=(k==SDLK_PAGEUP?-1:1)*4,alvo=gd_cart_lin+salto;
    if(alvo<0)alvo=0;else if(alvo>=gv_match)alvo=gv_match>0?gv_match-1:0;
    gd_cart_lin=alvo;gd_cart_revelar_linha();return 1;
  }
  if(chp)return 1;
  /* Vertical chain: tabs, actions (zone 5), favorites (1), the dock banner
   * (7: Smart Pin or source error), then the grid (0) or the Cards (6). */
  int grid=gv_cartoes()?6:0;
  int faixa=gv_zona_ok(7)&&grid==0;
  int f1=gd_faixa()==2?1710:1410;
  if(gv_zone==6){
    int nt=gd_tile_count(),nl=gv_n<4?gv_n:4;
    if(gd_cart_lado){
      if(k==SDLK_UP){if(gd_cart_lin>0){gd_cart_lin--;gd_cart_revelar_linha();}else gv_zone=1;}
      else if(k==SDLK_DOWN){if(gd_cart_lin+1<gv_match){gd_cart_lin++;gd_cart_revelar_linha();}}
      else if(k==SDLK_RIGHT){gd_cart_lado=0;if(gv_card>=nt)gv_card=0;gd_cart_revelar();}
      else if(k==SDLK_LEFT)gd_filtros_entrar();
      gv_lin=gd_cart_lin;
    }else{
      GfxRect d=gd_doca();int nc=gd_cart_cols(d),rows=gd_cart_rows(d);
      if(gv_card<0)gv_card=0;if(gv_card>=nt)gv_card=nt?nt-1:0;
      int col=nc?gv_card%nc:0;
      if(k==SDLK_UP){if(gv_card>=nc)gv_card-=nc;else gv_zone=1;}
      else if(k==SDLK_DOWN){if(gv_card+nc<nt)gv_card+=nc;}
      else if(k==SDLK_RIGHT){if(col<nc-1&&gv_card+1<nt)gv_card++;}
      else if(k==SDLK_LEFT){
        if(col>0)gv_card--;
        else if(nl>0&&gv_match>0){
          int row=gv_card/nc-(int)gv_card_scroll;
          if(row<0)row=0;if(row>=rows)row=rows-1;if(row>=nl)row=nl-1;
          gd_cart_lado=1;gd_cart_lin=gv_off+row;gv_lin=gd_cart_lin;
        }else gd_filtros_entrar();
      }
      if(!gd_cart_lado)gd_cart_revelar();
    }
    if(gv_zone==1&&gv_pin>gv_npins)gv_pin=gv_npins;
    return 1;}
  if(gv_zone==7){
    int f2=f1+1;
    if(!faixa){gv_zone=0;return 1;}
    if(focus!=f1&&focus!=f2)focus=f1;
    if(k==SDLK_LEFT){if(focus==f2)focus=f1;else gd_filtros_entrar();}
    else if(k==SDLK_RIGHT){if(focus==f1)focus=f2;}
    else if(k==SDLK_UP){gv_zone=1;focus=-1;}
    else if(k==SDLK_DOWN){gv_zone=0;focus=-1;gd_margem=0;gv_lin=gv_top;gv_janela();}
    return 1;}
  if(k==SDLK_UP){
    if(gv_zone==0&&gv_lin>0)gv_mover_linha(-1);
    else if(gv_zone==0&&faixa){gv_zone=7;focus=f1;}
    else if(gv_zone==0||gv_zone==1||gv_zone==2){
      if(gv_zone==0&&gv_zona_ok(1))gv_zone=1;
      else{gv_zone=5;focus=1104;}
    }
    else if(gv_zone==5&&focus>=1104)focus=1100+(gv_cartoes()?1:0);
    else if(gv_zone==3){int s2=gv_sb-1;while(s2>=0&&!gv_sb_tem(s2))s2--;if(s2>=0)gv_sb=s2;}
    if(gv_zone==1&&gv_pin>=gv_npins)gd_filtros_entrar();
    return 1;}
  if(k==SDLK_DOWN){
    /* Sair das pílulas limpa o foco: com 1104 retido, o OK na Grade ou num
     * favorito caía no ramo `topo` e abria a Busca em vez de sintonizar. */
    if(gv_zone==5){if(focus<1104)focus=1104;else{gv_zone=gv_zona_ok(1)?1:grid;focus=-1;if(gv_zone==0){gd_margem=0;gv_lin=gv_top;gv_janela();}}}
    else if(gv_zone==2)gv_zone=gv_zona_ok(1)?1:grid;
    else if(gv_zone==1){
      if(faixa){gv_zone=7;focus=f1;}
      else{gv_zone=grid;if(grid==0){gd_margem=0;gv_lin=gv_top;gv_janela();}}
    }
    else if(gv_zone==0){if(gv_lin+1<gv_match)gv_mover_linha(1);}
    else if(gv_zone==3){int s2=gv_sb+1;while(s2<GV_SB_N&&!gv_sb_tem(s2))s2++;if(s2<GV_SB_N)gv_sb=s2;}
    if(gv_zone==1&&gv_pin>=gv_npins)gd_filtros_entrar();
    return 1;}
  if(k==SDLK_LEFT){
    if(gv_zone==0){if(!gv_tempo_passo(-1))gd_filtros_entrar();}   /* em «agora», de qualquer linha */
    else if(gv_zone==1&&gv_pin>0)gv_pin--;
    else if(gv_zone==1&&gv_pin==0)gd_filtros_entrar();
    else if(gv_zone==2)gd_filtros_entrar();
    else if(gv_zone==5&&focus>1100&&focus!=1104)focus--;
    return 1;}
  if(k==SDLK_RIGHT){
    if(gv_zone==3)gv_side_leave();
    else if(gv_zone==0)gv_tempo_passo(1);
    else if(gv_zone==1&&gv_pin<gv_npins-1)gv_pin++;
    else if(gv_zone==5&&focus<(focus<1104?1103:1107))focus++;
    return 1;}
  return 1;
}
static void gv_tecla_solta(SDL_Keycode k){
  if(!gv_overlay()&&gd_doca_opcoes_sem_input()){gv_ok_desde=0;gv_ok_longo=0;return;}
  if(gv_sports()&&gv_arrow(k)){if(gs_key==k)gs_key=0;return;}
  if(k==SDLK_LEFT||k==SDLK_RIGHT){gd_filtro_soltar();return;}
  if(k!=SDLK_RETURN&&k!=SDLK_KP_ENTER)return;
  if(gv_ok_solta_consumir){gv_ok_solta_consumir=0;gv_ok_desde=0;gv_ok_longo=0;return;}
  if(gv_ok_desde&&!gv_ok_longo){
    if(gv_side_open){gv_ok_desde=0;return;}
    if(!gv_sports()){
      if(gv_zone==3)focus=1300+gv_sb;
      if(gv_zone==4)focus=1200+gv_chipi;
      /* OK do controle na Grade, favoritos, Cartoes ou faixa: um ID de
       * pilula, chip ou lateral retido nao pode abrir Busca/Opcoes. */
      if(gv_zone!=3&&gv_zone!=4&&gv_zone!=5&&!gv_overlay()&&focus>=1100&&focus<1400)focus=-1;
    }
    gv_ok_desde=0;gv_activate();return;}
  gv_ok_desde=0;gv_ok_longo=0;
}
// A linha visivel da v5 pode estar em Favoritos, Recentes ou numa ordem
// personalizada. Os indices brutos evitam procurar o id na lista inteira e
// permitem consultar a origem completa, sem a truncar no GVCh de exibicao.
static int gv_viz_atual=-1, gv_viz_antes=-1, gv_viz_depois=-1, gv_viz_pos;
static unsigned gv_viz_revisao;
static void gv_vizinhos_limpar(void){
  if(gv_viz_atual<0)return;
  gv_viz_atual=-1;
  guia_antecipar_vizinhos(-1,-1,-1);
}
static void gv_vizinhos(GVCh *c){
  if(!c||gv_overlay()||gv_sports()||(gv_zone!=0&&gv_zone!=6)||
     gv_janela_revisao!=guia_busca_revisao()){
    gv_vizinhos_limpar();return;
  }
  int pos=gv_zone==6?gd_cart_lin:gv_lin, k=pos-gv_off;
  if(k<0||k>=gv_n||c!=&gv_ch[k]){gv_vizinhos_limpar();return;}
  int antes=k>0?gv_ch[k-1].raw_idx:-1, depois=k+1<gv_n?gv_ch[k+1].raw_idx:-1;
  if(gv_viz_atual==c->raw_idx&&gv_viz_antes==antes&&gv_viz_depois==depois&&
     gv_viz_revisao==gv_janela_revisao)return;
  int sobe=gv_viz_atual>=0&&pos<gv_viz_pos;
  gv_viz_atual=c->raw_idx;gv_viz_antes=antes;gv_viz_depois=depois;
  gv_viz_pos=pos;gv_viz_revisao=gv_janela_revisao;
  guia_antecipar_vizinhos(c->raw_idx,sobe?antes:depois,sobe?depois:antes);
}

static void gv_tick(void){
  static int preview_idx=-1;
  static unsigned preview_rev;
  static Uint32 preview_since;
  GVCh *c=gv_canal_focado();
  gv_vizinhos(c);
  if(gv_prev_trava[0]&&(!c||strcmp(c->id,gv_prev_trava)))gv_prev_trava[0]=0;
  if(!gv_prev_trava[0]&&!gv_overlay()&&!gv_sports()&&(gv_zone==0||gv_zone==6)&&c&&guia_preview_ligado()&&ajustes_guia_previa_destacar()){
    if(preview_idx!=c->raw_idx||preview_rev!=gv_janela_revisao){
      preview_idx=c->raw_idx;preview_rev=gv_janela_revisao;preview_since=SDL_GetTicks();
    }else if(SDL_GetTicks()-preview_since>=600)gv_acionar(c,1);
  }else{preview_idx=-1;preview_since=SDL_GetTicks();}
  if(gv_ok_desde&&!gv_ok_longo&&segurar_venceu(SDL_GetTicks(),gv_ok_desde,"guia")){gv_ok_longo=1;gv_ok_segurado();}
  /* Controle sem evento de soltar: a faixa aplica quando a repeticao para. */
  if(gd_faixa_seg.pende&&SDL_GetTicks()-gd_faixa_seg.ms>=400)gd_filtro_soltar();
  gv_dvr_comp_tick();
  if(gv_numero[0]&&gv_numero_desde&&SDL_GetTicks()-gv_numero_desde>=GD_IRCANAL_MS){
    gv_numero_confirmar();
  }
}

/* Camada bloqueante (PIN parental, teclado ou confirmacao explicita no Guia):
 * enquanto ativa, o lembrete E-04 e adiado e nao intercepta teclado. */
int g5ui_camada_bloqueante(void){
  if(!g5ui_active())return 0;
  if(!strcmp(screen,"parental-pin")||!strcmp(screen,"parental-desbloqueio"))return 1;
  if(edit>=0&&teclado_aberto())return 1;
  if(!strcmp(screen,"dvr-lista")&&dvr_conf_ativo)return 1;
  if(!strcmp(screen,"fontes-gerenciar")&&sources_remove>=0)return 1;
  if(!strcmp(screen,"fontes-remover"))return 1;
  return 0;
}

static int gv_cel_item(char *dst,size_t cap,size_t *w,int i,const char *id,const char *nome){
  char e[256],m[320],um[640],buf[160];EdremotoCanalEdicao ed;
  int tem=edremoto_obter_edicao(id,&ed);
  gv_json_esc(e,sizeof e,id);
  gv_json_esc(m,sizeof m,guia_nome_tela(tem&&ed.nome[0]?ed.nome:nome,buf,sizeof buf));
  int k=snprintf(um,sizeof um,"%s[\"%s\",\"%s\",%d,%d]",*w?",":"",e,m,tem&&ed.oculto,guia_canal_numero(i));
  if(k<0||k>=(int)sizeof um)return 1;          /* um canal impossivel nao trava a lista */
  if(*w+(size_t)k>=cap)return 0;
  memcpy(dst+*w,um,(size_t)k+1);*w+=(size_t)k;
  return 1;
}
int g5ui_celular_lista(int de,char *dst,size_t cap){
  static char ord[64][96];
  const char *id,*nome;size_t w=0;int n=0,cabe=1,no=edremoto_ordem(ord,64);
  if(!dst||!cap)return 0;
  dst[0]=0;
  guia_preparar_busca();
  for(int o=0;o<no;o++)for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL)||!id||strcmp(id,ord[o]))continue;
    if(n++>=de&&cabe)cabe=gv_cel_item(dst,cap,&w,i,id,nome);
    break;
  }
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    int o=0;
    if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL)||!id||!id[0])continue;
    while(o<no&&strcmp(id,ord[o]))o++;
    if(o<no)continue;
    if(n++>=de&&cabe)cabe=gv_cel_item(dst,cap,&w,i,id,nome);
  }
  return n;
}
int g5ui_celular_aplicar(const char *lote){
  int temp=0,ok;
  if(!edremoto_ativo()){char cod[16];time_t exp=0;temp=edremoto_gerar_codigo(cod,sizeof cod,&exp);}
  ok=edremoto_aplicar_lote(lote,1);
  if(temp)edremoto_encerrar();
  if(ok){gv_snap_force=1;dirty=1;}
  return ok;
}
