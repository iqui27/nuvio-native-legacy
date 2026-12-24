/* Fluxo 05 · Lote 6 · VOD + Companion — harness deterministico dos estados
 * do CAPTURE-MAP.lote-6-vod-companion.json, 1920x1080, pt.
 *
 * Inclui src/guia.c e src/guiav5ui.c (como fluxo05_lote1_shot.c): o catalogo
 * VOD, o foco e as molas sao estaticos do modulo e sao semeados por dentro.
 * Titulos e sinopses sao os da prancha (inventados); as artes vem de
 * NUVIO_SHOT_ASSETS (os assets do Pencil, fora do repositorio). Nenhum dado
 * de conta nem de provedor passa por aqui. Relogio parado em 21:33.
 *
 * Uso: fluxo05_lote6_shot <dir-saida>
 *   NUVIO_SHOT_VIDRO=0|1     material (padrao 1 = Vidro); o nome do PNG e o
 *                            specId do material (KxNf8 / kiGo9 ...)
 *   NUVIO_SHOT_ASSETS=<dir>  raiz dos assets (componentes2.lib-assets-2/...)
 *   NUVIO_SHOT_SO=<code>     so um estado (V-01, ...)
 *   NUVIO_SHOT_REDUZIDO=1    Movimento Reduzido
 * Nao entra na suite (tools/testa-tudo.sh pula *_shot.sh). */
#include <time.h>
#include <pthread.h>
#include <string.h>
static time_t shot_agora;
static time_t shot_time(time_t *t){if(t)*t=shot_agora;return shot_agora;}
#define time shot_time
/* O fio do catalogo (load) nao sai para a rede: start(4) faz toda a sua
 * contabilidade e o harness responde como o fio responderia (op4_responde). */
static void *load(void *unused);
static int shot_fio_falso;
static int shot_pthread_create(pthread_t *t,const pthread_attr_t *a,void *(*fn)(void *),void *arg){
  if(fn==load){shot_fio_falso=1;memset(t,0,sizeof *t);return 0;}
  return pthread_create(t,a,fn,arg);
}
static int shot_pthread_detach(pthread_t t){if(shot_fio_falso){shot_fio_falso=0;return 0;}return pthread_detach(t);}
#define pthread_create shot_pthread_create
#define pthread_detach shot_pthread_detach
static int wave_a_nomes_limpos_, wave_a_transparente_;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }
#define NV_J1_SHOT 1
#include "../src/perfis.c"
#undef NV_J1_SHOT
#include "../src/guia.c"
#include "../src/guiav5ui.c"
/* cubic-bezier do CSS, para conferir as curvas que ainda sao dela. */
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
#undef time
#undef pthread_create
#undef pthread_detach
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "juntosui.h"
#include "ondever.h"
#include "fonteantecipa.h"
#include "streamfit.h"
#include "streams.h"
#include "video.h"
/* Ganchos de captura (NV_SHOT_HOOKS nos objetos de streams/juntosui/ondever/video). */
void juntosui_shot_hora(const char *hhmm);
void juntosui_shot_perfil(const char *inicial);
void ondever_shot(const char *imdb, const OndeVer *l, int n);
void video_shot_pode_forcar_sdr(int sim);
#include <SDL2/SDL_image.h>
#include <sys/stat.h>
#include <assert.h>
#include <ctype.h>

static const char *assets;
static int vidro;
static int com_folha;   /* V-19: a Folha Fontes de streams.c por cima, como o app.c;
                         * 2 = rota do player (desenharFundoFolhaVod: so o fundo do Guia) */

static void quadro(void){
  SDL_PumpEvents();txt_novo_quadro();tex_novo_quadro();tex_bombear(8);gfx_novo_quadro();
  glClearColor(.031f,.035f,.043f,1);glClear(GL_COLOR_BUFFER_BIT);
  if(com_folha)stream_folha_atualizar(1.0f/60.0f,SDL_GetTicks());
  if(com_folha==2){float o=gfx_osd_mult,h=gfx_hdr_ui;gfx_osd_mult=gfx_hdr_ui=1.0f;g5ui_fontes_vod_fundo();gfx_osd_mult=o;gfx_hdr_ui=h;}
  else g5ui_draw();
  if(com_folha)stream_folha_desenhar(SDL_GetTicks());
}
static void salvar(const char *dir,const char *nome){
  char path[1024];snprintf(path,sizeof path,"%s/%s.png",dir,nome);
  unsigned char *px=malloc(1920*1080*4);assert(px);
  SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);assert(s);
  glReadPixels(0,0,1920,1080,GL_RGBA,GL_UNSIGNED_BYTE,px);
  for(int y=0;y<1080;y++)memcpy((char*)s->pixels+y*s->pitch,px+(1079-y)*1920*4,1920*4);
  assert(IMG_SavePNG(s,path)==0);SDL_FreeSurface(s);free(px);
  /* Escalas efetivas separadas (regra da coordenacao 13/12): UI e Texto. */
  printf("[shot] %s escala_ui=%.3f escala_texto=%.3f\n",path,gfx_escala_ui_base(),gfx_escala_txt());fflush(stdout);
}
/* Assenta molas, cena e texturas em tempo real (90 quadros, ~1,4 s). */
static void captura(SDL_Window *w,const char *dir,const char *nome){
  for(int f=0;f<90;f++){if(f==89)gd_caps.pulso0=SDL_GetTicks();   /* ponto da VM16 no pico (1,0) */
    quadro();if(f==89)salvar(dir,nome);SDL_GL_SwapWindow(w);SDL_Delay(8);}
}

/* --- fixture da prancha (KxNf8) ------------------------------------------- */
typedef struct{const char *nome,*arte;}FxT;
static const FxT SUSPENSE[8]={
  {"O Poço 720p","generated-9.png"},{"Corredor 9","generated-7.png"},{"Rua sem Saída 4K","generated-6.png"},
  {"Inverno Longo","generated-17.png"},{"Porto Frio","generated-18.png"},{"Órbita","generated-8.png"},
  {"Maré Alta","generated.png"},{"Cine Drive-in","generated-10.png"}};
static const FxT DRAMA[8]={
  {"A Herdeira","generated-10-2.png"},{"Linha Direta","generated-11.png"},{"Conselho","generated-14.png"},
  {"O Advogado","generated-2-2-2.png"},{"Família Prado","generated-3-2.png"},{"Mãe e Filha","generated-4-3.png"},
  {"Recomeço","generated-5-2.png"},{"Café Central","generated-7-2.png"}};
static void arte(char *dst,size_t n,const char *f){
  if(f&&*f&&assets)snprintf(dst,n,"%s/componentes2.lib-assets-2/%s",assets,f);else dst[0]=0;
}
static void item(G5Item *it,int kind,const char *grupo,const char *nome,const char *poster,int i){
  *it=(G5Item){.kind=kind,.age=-1};
  snprintf(it->id,sizeof it->id,"%d",i+1);snprintf(it->source,sizeof it->source,"xtream");
  snprintf(it->group,sizeof it->group,"%s",grupo);snprintf(it->name,sizeof it->name,"%s",nome);
  arte(it->poster,sizeof it->poster,poster);
  snprintf(it->ext,sizeof it->ext,"mkv");snprintf(it->year,sizeof it->year,"2024");
}
static void fixture(void){
  /* 85 filmes em 4 categorias (Suspense 24, Drama 17, Comedia 31, Infantil 13) e 12
   * series. A prancha V-03 diz Drama 18 e Infantil 12 na lateral, mas Drama 17
   * na fileira (V-01/V-03) e 85 no total: vale a fileira e o total. */
  static const char *pool[]={"generated-9.png","generated-7.png","generated-17.png","generated-18.png","generated-8.png","generated.png","generated-10.png","generated-11.png"};
  free(inventory);inventory=calloc(97+16,sizeof *inventory);assert(inventory);count=0;
  char nome[64];
  for(int i=0;i<24;i++){
    if(i<8)item(&inventory[count],G5_MOVIE,"FILMES: Suspense",SUSPENSE[i].nome,SUSPENSE[i].arte,count);
    else{snprintf(nome,sizeof nome,"Suspense %d",i+1);item(&inventory[count],G5_MOVIE,"FILMES: Suspense",nome,pool[i%8],count);}
    snprintf(inventory[count].genre,sizeof inventory[count].genre,"Suspense");count++;
  }
  for(int i=0;i<17;i++){
    if(i<8)item(&inventory[count],G5_MOVIE,"FILMES: Drama",DRAMA[i].nome,DRAMA[i].arte,count);
    else{snprintf(nome,sizeof nome,"Drama %d",i+1);item(&inventory[count],G5_MOVIE,"FILMES: Drama",nome,pool[i%8],count);}
    snprintf(inventory[count].genre,sizeof inventory[count].genre,"Drama");count++;
  }
  for(int i=0;i<31;i++){snprintf(nome,sizeof nome,"Comédia %d",i+1);item(&inventory[count],G5_MOVIE,"FILMES: Comédia",nome,pool[i%8],count);count++;}
  for(int i=0;i<13;i++){snprintf(nome,sizeof nome,"Infantil %d",i+1);item(&inventory[count],G5_MOVIE,"FILMES: Infantil",nome,pool[i%8],count);count++;}
  for(int i=0;i<12;i++){snprintf(nome,sizeof nome,"Série %d",i+1);item(&inventory[count],G5_SERIES,"SERIES: Drama",nome,pool[i%8],count);count++;}
  /* O titulo focado da prancha: «Rua sem Saída». */
  G5Item *rua=&inventory[2];
  arte(rua->backdrop,sizeof rua->backdrop,"generated-20.png");
  snprintf(rua->rating,sizeof rua->rating,"7.6");rua->duration=114;rua->age=16;
  snprintf(rua->plot,sizeof rua->plot,"Um taxista aceita a última corrida da noite e descobre que o passageiro sabe demais sobre a cidade.");
  /* V-03 (iDjFj): «O Poço» no heroi do palco aberto. */
  G5Item *poco=&inventory[0];
  arte(poco->backdrop,sizeof poco->backdrop,"generated-9.png");
  snprintf(poco->year,sizeof poco->year,"2023");snprintf(poco->genre,sizeof poco->genre,"Suspense");
  snprintf(poco->rating,sizeof poco->rating,"6.9");poco->duration=102;poco->age=14;snprintf(poco->ext,sizeof poco->ext,"mp4");
  snprintf(poco->plot,sizeof poco->plot,"Uma engenheira desce ao fundo de um poço abandonado para buscar o irmão e encontra uma cidade inteira lá embaixo.");
  total=count;source_loaded=1;draft.name[0]=0;
  build_groups();
}

/* --- serie «Fallout» (gEhQj V-06 .. L1HqcW V-09) ------------------------- */
typedef struct{int ep,min;const char *nome,*arte;}FxEp;
static const FxEp FALLOUT_T1[5]={
  {1,74,"O Fim","cw/fallout-hero.jpg"},{2,58,"O Alvo","cw/fallout-hero.jpg"},{3,59,"A Cabeça","cw/fallout-hero.jpg"},
  {4,51,"Os Ghouls",NULL},{5,58,"O Passado",NULL}};
static const int FALLOUT_TEMPS[2]={1,2};
static int fallout;   /* indice no inventario do catalogo */
static void serie_fixture(void){
  fallout=count;
  item(&inventory[count],G5_SERIES,"SERIES: Ficção científica","Fallout 4K","cw/fallout-hero.jpg",count);
  G5Item *f=&inventory[count++];
  arte(f->backdrop,sizeof f->backdrop,"cw/fallout-hero.jpg");
  snprintf(f->genre,sizeof f->genre,"Ficção científica");snprintf(f->rating,sizeof f->rating,"8.4");f->age=16;
  snprintf(f->plot,sizeof f->plot,"Duzentos anos depois do apocalipse, uma moradora de abrigo sai para a superfície e descobre um mundo hostil e estranho.");
  total=count;build_groups();
}
/* Relogio do progresso: cada gravacao 1 min depois da anterior (a ordem do
 * «mais recente primeiro» fica a da fixture). */
static long long shot_prog_ms=1765000000000ll;
static long long shot_prog_relogio(void){return shot_prog_ms+=60000;}
static void serie_progresso(void){
  /* VM11: E2 visto e E3 em andamento (59 min, faltam 31, barra 115/240). */
  assert(!episodes_mode&&fallout>=0&&fallout<count);
  G5Item *f=&inventory[fallout];
  char id[128],k[96];snprintf(id,sizeof id,"g5-%s:%s",f->source,f->id);
  assert(prog_gravar_local(id,1,2,58*60*.97,58*60,1));
  assert(prog_gravar_local(id,1,3,1696,59*60,1));
  ProgRegistro r;prog_chave(k,sizeof k,id,1,3);
  if(!prog_por_chave(k,&r)){
    ProgRegistro t[PROG_MAX];int n=prog_ler(t,PROG_MAX);
    fprintf(stderr,"[prog] sem %s (id %s) perfil=%d n=%d\n",k,id,perfis_ativo(),n);
    for(int i=0;i<n;i++)fprintf(stderr,"[prog]  %d %s %s\n",t[i].perfil,t[i].chave,t[i].contentId);
    assert(0);
  }
}
static void filme_progresso(const G5Item *it,double pos,double dur){
  char id[128];snprintf(id,sizeof id,"g5-%s:%s",it->source,it->id);assert(prog_gravar_local(id,0,0,pos,dur,1));
}
static void progresso_limpar(void){
  ProgRegistro r[PROG_MAX];int n=prog_ler(r,PROG_MAX);
  for(int i=0;i<n;i++)prog_remover(r[i].chave);
  assert(prog_ler(r,PROG_MAX)==0);
}
/* V-10 (tJ3Bl): a fileira 2 da prancha e Drama e o total segue 85. Drama
 * passa a frente; duas comedias viram «Perdido em Marte» e «O Grande Truque»
 * (Ficção científica / Suspense), com as artes cw/ da lib. */
static int marte,truque;
/* Inventario antes do cw_fixture: V-13..V-18 seguem a ordem das pranchas
 * (Suspense primeiro, «Rua sem Saída» na 3a posicao, 24 titulos). */
static G5Item *inv_antes_cw,*inv_cw;static int inv_antes_n;
static void inv_trocar(G5Item *de){
  memcpy(inventory,de,(size_t)count*sizeof *inventory);fallout=-1;
  for(int i=0;i<count;i++)if(!strcmp(inventory[i].name,"Fallout 4K"))fallout=i;
  assert(fallout>=0);build_groups();vod_reindex();
}
static void ordem_pranchas_v13(int liga){
  assert(inv_antes_cw&&inv_antes_n==count&&!episodes_mode);
  if(liga){if(!inv_cw)inv_cw=malloc((size_t)count*sizeof *inv_cw);assert(inv_cw);
    memcpy(inv_cw,inventory,(size_t)count*sizeof *inv_cw);inv_trocar(inv_antes_cw);}
  else inv_trocar(inv_cw);
}
static void cw_fixture(void){
  if(!inv_antes_cw){inv_antes_n=count;inv_antes_cw=malloc((size_t)count*sizeof *inv_antes_cw);assert(inv_antes_cw);
    memcpy(inv_antes_cw,inventory,(size_t)count*sizeof *inv_antes_cw);}
  G5Item *novo=calloc(count,sizeof *novo);assert(novo);int n=0;
  for(int pass=0;pass<2;pass++)for(int i=0;i<count;i++){int drama=!strcmp(inventory[i].group,"FILMES: Drama");if(drama==!pass)novo[n++]=inventory[i];}
  assert(n==count);memcpy(inventory,novo,count*sizeof *novo);free(novo);
  marte=truque=fallout=-1;
  for(int i=0;i<count;i++){
    if(!strcmp(inventory[i].name,"Comédia 30"))marte=i;
    if(!strcmp(inventory[i].name,"Comédia 31"))truque=i;
    if(!strcmp(inventory[i].name,"Fallout 4K"))fallout=i;
  }
  assert(marte>=0&&truque>=0&&fallout>=0);
  G5Item *m=&inventory[marte],*t=&inventory[truque];
  snprintf(m->name,sizeof m->name,"Perdido em Marte 4K");snprintf(m->group,sizeof m->group,"FILMES: Ficção científica");
  arte(m->backdrop,sizeof m->backdrop,"cw/martian-hero.jpg");arte(m->poster,sizeof m->poster,"cw/martian-hero.jpg");
  snprintf(m->year,sizeof m->year,"2015");snprintf(m->genre,sizeof m->genre,"Ficção científica");snprintf(m->rating,sizeof m->rating,"8.0");
  m->duration=144;m->age=12;
  snprintf(m->plot,sizeof m->plot,"Um astronauta dado como morto fica sozinho em Marte e precisa sobreviver até o próximo resgate.");
  snprintf(t->name,sizeof t->name,"O Grande Truque");snprintf(t->group,sizeof t->group,"FILMES: Suspense");
  arte(t->backdrop,sizeof t->backdrop,"cw/prestige-hero.jpg");arte(t->poster,sizeof t->poster,"cw/prestige-hero.jpg");
  build_groups();vod_reindex();
  /* Mais recente primeiro: Marte (40%, faltam 1h 26), Fallout T1E1 (70%,
   * faltam 18), O Grande Truque (15%, faltam 1h 50). */
  filme_progresso(t,20*60,130*60);
  {G5Item *f=&inventory[fallout];char id[128];snprintf(id,sizeof id,"g5-%s:%s",f->source,f->id);assert(prog_gravar_local(id,1,1,42*60,60*60,1));}
  filme_progresso(m,58*60,144*60);
}
/* A resposta do get_series_info que o fio daria; a conclusao e a do app. */
static void op4_responde(int ok,const FxEp *eps,int n){
  assert(atomic_load(&busy)&&operation==4);
  worker_nseasons=2;memcpy(worker_seasons,FALLOUT_TEMPS,sizeof FALLOUT_TEMPS);
  worker_ok=ok;staging_count=0;
  if(ok){
    staging=calloc(n>0?n:1,sizeof *staging);assert(staging);
    for(int i=0;i<n;i++){
      item(&staging[i],G5_EPISODE,"",eps[i].nome,eps[i].arte,i);
      staging[i].episode=eps[i].ep;staging[i].season=worker_season;staging[i].duration=eps[i].min;
    }
    staging_count=n;
  }
  atomic_store_explicit(&ready,1,memory_order_release);
  g5ui_update();
  assert(!atomic_load(&busy));
}
/* Pelo caminho do app: foco no poster em «Séries», OK (vod_select), a pagina
 * pede a temporada do progresso mais recente (start(4)) e o fio responde. */
static void base(const char *tela,int foco);
static void leave_episodes_shot(void);
/* Posicao do titulo nas fileiras de categoria (fora do Continuar assistindo). */
static int pos_nome(const char *nome){
  int de=vod_rows&&v21_cw(&vod_layout[0])?vod_layout[0].count:0;
  for(int p=de;p<vod_size;p++){G5Item *it=vod_item(vod_order[p]);if(it&&!strcmp(it->name,nome))return p;}
  fprintf(stderr,"[shot] sem «%s»\n",nome);assert(0);return -1;
}
static void serie_abrir(void){
  /* A pagina anterior (V-06) deixa o inventario com os episodios: volta ao catalogo. */
  leave_episodes_shot();
  serie_progresso();
  base("vod-series",VOD_ITEM);
  int p=pos_nome("Fallout 4K");focus=VOD_ITEM+p;vod_return_focus=focus;vod_hero=p;
  activate(focus);
  assert(!strcmp(screen,"vod-serie-temporadas"));
  quadro();
  assert(atomic_load(&busy)&&selected_season==1);
  op4_responde(1,FALLOUT_T1,5);
  quadro();                       /* a lista da T1 chega a tela */
  v21_vm7_modo=1;v21_vm7_dir=1;v21_vm7_ms=v21_vm7_dur();   /* VM7 assentada: a captura e o estado em repouso */
}
static int pilula_t2(void){return V21_ID_TEMPORADA+1;}
/* De volta ao inventario do catalogo depois da pagina de serie. */
static void leave_episodes_shot(void){if(episodes_mode&&series_catalog)leave_episodes();}

/* Estado zerado do VOD antes de cada estado. */
static void base(const char *tela,int foco){
  nav=-1;vod_sidebar=0;gv_side=0;gv_side_v=0;gv_side_t=0;v21_lado_a=0;v21_x0=V21_M;catalog_group[0]=0;query[0]=0;
  memset(vod_focus_ids,0,sizeof vod_focus_ids);memset(vod_focus,0,sizeof vod_focus);
  vod_scroll=vod_scroll_v=0;
  /* Cada piloto parte de um catálogo independente, sem restaurar a identidade do anterior. */
  v21_foco_id.ok=0;
  go(tela);vod_filter();
  for(int r=0;r<vod_rows;r++){vod_layout[r].scroll=0;vod_layout[r].velocity=0;}
  focus=foco;vod_return_focus=foco;vod_hero=foco>=VOD_ITEM?foco-VOD_ITEM:0;
  v21_vm7_modo=1;v21_vm7_dir=1;v21_vm7_ms=v21_vm7_dur();
  v21_cena_reset();v21_capturar_cena=1;
}
static int quer(const char *code){const char *s=getenv("NUVIO_SHOT_SO");return !s||!*s||!strcmp(s,code);}
typedef struct{const char *code,*vidro,*solido;}Spec;
static const char *spec_de(const Spec *s){return vidro?s->vidro:s->solido;}
static int tem(const Spec *s){return quer(s->code)&&spec_de(s);}
static const Spec V01={"V-01","KxNf8","kiGo9"};
/* LT-09: ficha de filme do provedor (sem prancha; molde da V-06). */
static const Spec FILME={"LT-09","LT-09-solto","LT-09-solto"};
static const Spec FILME_CW={"LT-09-cw","LT-09-cw","LT-09-cw"};
static const Spec V03={"V-03","iDjFj",NULL};
static const Spec V05={"V-05","YkOLX",NULL};
static const Spec V06={"V-06","gEhQj","xSDLc"};
static const Spec V07={"V-07","zr0a4",NULL};
static const Spec V08={"V-08","sbApo",NULL};
static const Spec V09={"V-09","L1HqcW",NULL};
static const Spec V10={"V-10","tJ3Bl","vPYjk"};
static const Spec V10b={"V-10b","R2eFub",NULL};
static const Spec V11={"V-11","N7WE0R","R9qxoe"};
static const Spec V12={"V-12","x5L0u5","A8jTY"};
static const Spec V13={"V-13","eVFHV",NULL};
static const Spec V14={"V-14","CcjhF",NULL};
static const Spec V15={"V-15","n7qvL3",NULL};
static const Spec V16={"V-16","kirNR",NULL};
static const Spec V17={"V-17","kkPRY",NULL};
static const Spec V18={"V-18","CTm1e",NULL};
/* A cena de «Rua sem Saída» assentada, como a do ultimo titulo visto antes
 * do estado (as pranchas V-15, V-17 e V-18 a mantem atras). */
static void cena_rua(void){base("vod-filmes",VOD_ITEM+2);for(int f=0;f<8;f++)quadro();}

/* --- perfil Kids (N7WE0R V-11, x5L0u5 V-12) ------------------------------- */
/* O perfil ativo vira infantil pelo caminho do app (perfil_infantil_definir)
 * e as regras ficam as que o app forca no Kids (guiav5ui.c, load do perfil). */
static void kids_ligar(void){
  const char *nomes[]={"Kids"};setenv("NUVIO_AJ_QUADROS","1",1);perfis_teste_definir(nomes,NULL,1,1);unsetenv("NUVIO_AJ_QUADROS");
  assert(perfil_infantil_definir(perfis_ativo(),1)&&perfil_infantil_ativo());
  rules.kids=rules.hide_adult=rules.hide_locked=rules.ask_unrated=1;rules.max_age=10;
}
/* Os 7 titulos infantis da prancha (classificacao Livre), em 4 categorias de
 * 7: as duas fileiras da prancha e mais duas (a lateral da prancha conta
 * Animacao 7, Aventura 5, Familia 7, Infantil 7; vale a fileira). */
static const FxT KIDS[7]={
  {"Academia Unicórnio: Segredos Revelados HD","kids-1.png"},{"Hora de Aventura","kids-2.png"},{"O Mundo de Craig","kids-3.png"},
  {"LEGO One Piece","kids-4.png"},{"Beorne Show","kids-5.png"},{"O Ônibus Mágico","kids-6.png"},{"Aaahh!!! Monstros","kids-7.png"}};
static void kids_fixture(void){
  static const char *grupos[4]={"FILMES: Animação e Família","FILMES: Aventura e Família","FILMES: Família","FILMES: Infantil"};
  count=0;
  for(int g=0;g<4;g++)for(int i=0;i<7;i++){
    const FxT *k=&KIDS[g==1?(i+3)%7:i];
    item(&inventory[count],G5_MOVIE,grupos[g],k->nome,k->arte,count);
    inventory[count].age=0;snprintf(inventory[count].genre,sizeof inventory[count].genre,"Animação");count++;
  }
  G5Item *h=&inventory[0];
  arte(h->backdrop,sizeof h->backdrop,"unicorn-still.jpg");
  snprintf(h->year,sizeof h->year,"2023");snprintf(h->rating,sizeof h->rating,"8.1");h->duration=72;snprintf(h->ext,sizeof h->ext,"mp4");
  snprintf(h->plot,sizeof h->plot,"Sophia e sua unicórnio Estrela Selvagem embarcam numa jornada mágica pela ilha para proteger a academia.");
  total=count;build_groups();vod_reindex();
}

/* --- V-19 / V-19S (RLIVo / emibU): Folha Fontes sobre o VOD ---------------
 * Severance T1:E4 (57:10, retomada em 18:42; 21:20 + 38 min = «termina às
 * 21:58»). Fontes na API real: 4K HDR 3, 1080p SDR 4, 720p SDR 2 e duas DV
 * perfil 5 sem HDR10 (ocultas nesta TV sem DV). A escolha anterior
 * (stream_preferir), o que toca (stream_definir_atual) e a fonte acima da
 * conexao (StreamFit: host medido a ~12 Mbps, 9,6 GB em 57 min pedem ~22). */
/* --- V-21 / V-21S (rUESx / oHP3Y): Biblioteca Kids dedicada --------------
 * Os 7 titulos da prancha numa categoria, classificacao Livre; o perfil Kids
 * entra pelo caminho do app (g5ui_open("vod-filmes") abre a Biblioteca). */
static const Spec V21={"V-21","rUESx","oHP3Y"};
static void kids21_fixture(void){
  count=0;
  for(int i=0;i<7;i++){
    item(&inventory[count],G5_MOVIE,"FILMES: Animação",KIDS[i].nome,KIDS[i].arte,count);
    inventory[count].age=0;snprintf(inventory[count].genre,sizeof inventory[count].genre,"Animação");count++;
  }
  G5Item *h=&inventory[0];
  arte(h->backdrop,sizeof h->backdrop,"unicorn-still.jpg");
  snprintf(h->year,sizeof h->year,"2023");snprintf(h->rating,sizeof h->rating,"8.1");h->duration=72;snprintf(h->ext,sizeof h->ext,"mp4");
  snprintf(h->plot,sizeof h->plot,"Sophia e sua unicórnio Estrela Selvagem embarcam numa jornada mágica pela ilha para proteger a academia.");
  total=count;build_groups();vod_reindex();
}
static void tecla(SDL_Keycode k,int rep){SDL_Event ev={0};ev.type=SDL_KEYDOWN;ev.key.keysym.sym=k;ev.key.repeat=rep;g5ui_event(&ev);}

/* --- NUVIO_SHOT_VMTAB: provas de movimento quadro a quadro (jKYPb) ----------
 * Cada amostra carimba o input e compara o valor do codigo com a curva do
 * contrato na tolerancia aprovada (07/12): tempo ±33 ms, posicao ±8 px nos
 * quadros intermediarios (±2 px assentada), alfa ±0,05. As molas e as
 * rampas andam pelo dt do quadro limitado a 50 ms (contrato), entao o tempo
 * de referencia delas e o efetivo (soma dos dt <= 50 ms); as rampas por
 * relogio (VM3 espera, VM5) usam o tempo real. */
static int vm_n,vm_fora;
static Uint32 vm_t0;static float vm_eff;
static void vm_carimbo(void){vm_t0=SDL_GetTicks();vm_eff=0;}
/* Relogio efetivo: soma do dt que o proprio quadro usou (gv_dt, teto 50 ms).
 * Chamado depois de quadro(); o 1o dt conta desde o quadro anterior ao input
 * (<= 1 quadro: 16,7 ms a 60 Hz; na bancada llvmpipe ~45 ms). */
static float vm_passo(void){vm_eff+=gv_dt*1000.0f;return vm_eff;}
static void vm_base(const char *tela,int foco){base(tela,foco);v21_capturar_cena=0;}
static float vm_real(void){return (float)(SDL_GetTicks()-vm_t0);}
typedef float (*VmCurva)(float ms);
static float vmc_mola1(float ms){return ms<=0?0:1-expf(-(float)NV_MOTION_FOCUS_K*ms/1000.0f);}
static float vmc_mola2(float ms){float w=NV_MOTION_GLIDE_W,t=ms/1000.0f;return ms<=0?0:1-(1+w*t)*expf(-w*t);}
static float vmc_chega(float ms){float t=fmaxf(0,ms)*.001f;return 1-(1+15*t)*expf(-15*t);}
static float vmc_some(float ms){float t=fmaxf(0,ms)*.001f;return 1-(1+30*t)*expf(-30*t);}
static float vmc_lin120(float ms){return anim_clamp(ms/120.0f,0,1);}
static float vmc_lin160(float ms){return anim_clamp(ms/160.0f,0,1);}
static float vmc_lin200(float ms){return anim_clamp(ms/200.0f,0,1);}
static float vmc_sai120(float ms){return 1-anim_clamp(ms/120.0f,0,1);}
static float vmc_entra5(float ms){return anim_clamp((ms-120.0f)/160.0f,0,1);}
static float vmc_vm7sai(float ms){return 1-gv_bezier_eval(anim_clamp(ms/120.0f,0,1),.4f,0,1,1);}
static float vmc_vm7entra(float ms){return ms<=80?0:ms>=320?1:1-exp2f(-10*(ms-80)/240.0f);}
static float vmc_vm7dy(float ms){return 24*(1-vmc_vm7entra(ms));}
static float vmc_um(float ms){return ms>=0?1:0;}
/* Confere `obtido` contra base + escala * curva(t), com a janela de ±33 ms. */
static void vm_chk(const char *vm,const char *o,float ms,float obtido,VmCurva c,float base,float escala,float tol){
  float lo=1e9f,hi=-1e9f;
  for(int i=-33;i<=33;i+=3){float v=base+escala*c(ms+(float)i);lo=fminf(lo,v);hi=fmaxf(hi,v);}
  int ok=obtido>=lo-tol&&obtido<=hi+tol;vm_n++;if(!ok)vm_fora++;
  printf("[%s] %s t=%.0fms obtido=%.3f curva=%.3f faixa=[%.3f,%.3f] tol=%.2f %s\n",vm,o,ms,obtido,base+escala*c(ms),lo,hi,tol,ok?"ok":"FORA");
  fflush(stdout);
}
static void vm_quadro(SDL_Window *w){quadro();SDL_GL_SwapWindow(w);SDL_Delay(8);}
static void vm_assenta(SDL_Window *w,int n){for(int f=0;f<n;f++)vm_quadro(w);}
/* VM11 mede a cor da barra (acento a 45% do branco, V-10b) no framebuffer
 * antes da troca de buffers. */
static float vm_barra(GfxRect m){
  unsigned cor=v21_acento_claro();
  int r=cor>>24,g=(cor>>16)&255,b=(cor>>8)&255;
  int x0=(int)m.x+10,x1=(int)(m.x+m.w)-10,best=0;
  for(int y=(int)m.y+300;y<=(int)m.y+312;y++){
    unsigned char px[4*400];int n=x1-x0;if(n>400)n=400;
    glReadPixels(x0,1080-1-y,n,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
    int run=0;
    for(int i=0;i<n;i++){
      if(abs(px[4*i]-r)<24&&abs(px[4*i+1]-g)<24&&abs(px[4*i+2]-b)<24)run=i+1;
      else if(run||i>=4)break;
    }
    if(run>best)best=run;
  }
  return (float)best;
}
static GfxRect vm_rect(int id){for(int i=0;i<num_focus;i++)if(next_focus[i]==id)return focus_rect[i];return (GfxRect){0};}
static void vm_tab(SDL_Window *w,const char *dir){
  int red=v21_reduzido();const char *m=red?"reduzido":"normal";char n[96];
  printf("[vmtab] modo=%s material=%s\n",m,vidro?"vidro":"solido");
  leave_episodes_shot();progresso_limpar();
  /* Poses oHcWC → UUUM6 → bi7Lp → u6Li3, em execução separada das
   * medições abaixo para que salvar o PNG não altere o relógio do ensaio. */
  G5Item *origem=&inventory[1];
  arte(origem->backdrop,sizeof origem->backdrop,"generated-7.png");
  snprintf(origem->rating,sizeof origem->rating,"7.4");origem->duration=114;origem->age=16;
  snprintf(origem->plot,sizeof origem->plot,"Uma médica de plantão segue um chamado até uma ala que desapareceu dos mapas do hospital.");
  snprintf(origem->name,sizeof origem->name,"Corredor 9 4K");
  vm_base("vod-filmes",VOD_ITEM+1);vm_assenta(w,60);quadro();
  assert(vod_item(vod_order[1])==origem && vod_item(vod_order[2])==&inventory[2]);
  assert(v21_ncam==1 && !strcmp(v21_cam[0].path,origem->backdrop));
  salvar(dir,"oHcWC");SDL_GL_SwapWindow(w);tecla(SDLK_RIGHT,0);
  int fusao=0,destino=0;
  for(int f=0;f<100&&!destino;f++){
    quadro();assert(focus==VOD_ITEM+2 && v21_ncam>0);
    V21Camada *cam=&v21_cam[v21_ncam-1];
    if(!f){assert(!strcmp(cam->path,origem->backdrop));salvar(dir,"UUUM6");}
    if(!strcmp(cam->path,inventory[2].backdrop)){
      if(!red&&!fusao&&cam->a>=.40f&&cam->a<1){
        printf("[VM123] bi7Lp alfa=%.3f\n",cam->a);salvar(dir,"bi7Lp");fusao=1;
      }
      if(cam->a>=1&&v21_ncam==1){salvar(dir,"u6Li3");destino=1;}
    }
    SDL_GL_SwapWindow(w);SDL_Delay(8);
  }
  assert(destino&&(red||fusao));
  /* VM1: foco no poster (mola k 25; Reduzido no quadro). */
  vm_base("vod-filmes",VOD_ITEM+2);vm_assenta(w,40);
  /* O alvo ganha backdrop: sem ele a cena espera o metadado (teto 1200 ms). */
  G5Item *vm3=vod_item(vod_order[3]);char vm3b[sizeof vm3->backdrop];snprintf(vm3b,sizeof vm3b,"%s",vm3->backdrop);
  if(!vm3->backdrop[0])arte(vm3->backdrop,sizeof vm3->backdrop,"generated-9.png");
  {int n0=v21_ncam;float tpush=-1,teff0=-1,tfoco=-1,ini=0,ini_ant=0,ant_push=-1;Uint32 pd0=v21_parado_desde;char p0[480];snprintf(p0,sizeof p0,"%s",v21_ncam?v21_cam[v21_ncam-1].path:"");
   tecla(SDLK_RIGHT,0);vm_carimbo();
   for(int f=0;f<80;f++){ini_ant=ini;ini=vm_real();quadro();float t=vm_passo(),tr=vm_real();
     /* A espera conta do quadro em que o foco mudou (v21_parado_desde, relogio de parede). */
     if(tfoco<0&&v21_parado_desde!=pd0)tfoco=(float)(Sint32)(v21_parado_desde-vm_t0);
     if(f<14){
       vm_chk("VM1",red?"entra(reduzido)":"entra",t,v21_foco_de(VOD_ITEM+3),red?vmc_um:vmc_mola1,0,1,.05f);
       vm_chk("VM1",red?"sai(reduzido)":"sai",t,1-v21_foco_de(VOD_ITEM+2),red?vmc_um:vmc_mola1,0,1,.05f);}
     /* VM3: o fundo so troca com o foco parado 300 ms e cruza em 200 ms. */
     V21Camada *c=v21_ncam?&v21_cam[v21_ncam-1]:NULL;
     if(tpush<0&&(v21_ncam!=n0||(c&&(c->a<1||strcmp(c->path,p0))))){tpush=tr;ant_push=f?ini_ant:tfoco;
       printf("[VM3] empilha t=%.0fms foco=%.0fms quadro_ant_ini=%.0fms quadro=%.0fms (espera 300 ms)\n",tr,tfoco,f?ini_ant:-1.0f,tr-ini);}
     /* A camada so anda com a arte na GPU: o cruzamento conta do 1o quadro com a > 0. */
     if(tpush>=0&&c&&teff0<0&&c->a>0){teff0=t-gv_dt*1000.0f;printf("[VM3] arte na GPU %.0f ms depois de empilhar\n",tr-tpush);}
     if(teff0>=0&&c){vm_chk("VM3",red?"cruza(reduzido)":"cruza",t-teff0,c->a,red?vmc_um:vmc_lin200,0,1,.05f);if(c->a>=1&&v21_ncam==1&&f>=14)break;}
     SDL_GL_SwapWindow(w);SDL_Delay(8);}
   /* 300 ms + 1 quadro, qualquer que seja a duracao do quadro: empilha no quadro
    * que ja passou de 300 ms e o quadro anterior comecou antes dos 300 ms. */
   {float e=tpush-tfoco,ea=ant_push-tfoco;int ok=tfoco>=0&&tpush>=0&&e>=300-1&&(ea<300);
    vm_n++;if(!ok){vm_fora++;printf("[VM3] espera FORA empilha=%.0fms quadro_ant=%.0fms (desde o foco)\n",e,ea);}
    else printf("[VM3] espera ok empilha=%.0fms quadro_ant=%.0fms (300 ms + 1 quadro)\n",e,ea);}}
  snprintf(vm3->backdrop,sizeof vm3->backdrop,"%s",vm3b);
  /* Imagem do 1o quadro da VM1, numa repeticao fora da medicao. */
  tecla(SDLK_LEFT,0);vm_assenta(w,40);tecla(SDLK_RIGHT,0);quadro();
  snprintf(n,sizeof n,"VM1-%s-q1",m);salvar(dir,n);SDL_GL_SwapWindow(w);vm_assenta(w,40);
  /* VM2 na fileira: → alem do 6o visivel; entre fileiras: ↓ (mola2 w 11,5). */
  vm_base("vod-filmes",VOD_ITEM+5);vm_assenta(w,40);
  {float s0=vod_layout[0].scroll,ts[40],vs[40];int k=0;tecla(SDLK_RIGHT,0);vm_carimbo();
   for(int f=0;f<40;f++){quadro();ts[k]=vm_passo();vs[k++]=vod_layout[0].scroll;SDL_GL_SwapWindow(w);SDL_Delay(8);}
   float sf=vod_layout[0].scroll;printf("[VM2] fileira %.1f -> %.1f px\n",s0,sf);
   for(int i=0;i<k&&i<16;i++)vm_chk("VM2",red?"fileira(reduzido)":"fileira",ts[i],vs[i],red?vmc_um:vmc_mola2,s0,sf-s0,i<k-1?8:2);}
  vm_base("vod-filmes",VOD_ITEM+2);vm_assenta(w,40);
  {float s0=vod_scroll,ts[40],vs[40];int k=0;tecla(SDLK_DOWN,0);vm_carimbo();
   for(int f=0;f<40;f++){quadro();ts[k]=vm_passo();vs[k++]=vod_scroll;if(f==2&&!red){snprintf(n,sizeof n,"VM2-%s-entre-fileiras",m);salvar(dir,n);}SDL_GL_SwapWindow(w);SDL_Delay(8);}
   float sf=vod_scroll;printf("[VM2] entre fileiras %.1f -> %.1f px\n",s0,sf);
   for(int i=0;i<k&&i<16;i++)vm_chk("VM2",red?"entre(reduzido)":"entre",ts[i],vs[i],red?vmc_um:vmc_mola2,s0,sf-s0,8);}
  /* VM4: lateral abre na mola de chegar e fecha na de sair (Reduzido: fade 120 ms). */
  vm_base("vod-filmes",VOD_ITEM);vm_assenta(w,30);
  tecla(SDLK_LEFT,0);vm_carimbo();assert(vod_sidebar);
  for(int f=0;f<16;f++){quadro();float t=vm_passo();
    vm_chk("VM4",red?"abre-x(reduzido)":"abre-x",t,v21_x0,red?vmc_um:vmc_chega,V21_M,V21_PALCO_X-V21_M,8);
    vm_chk("VM4",red?"abre-alfa(reduzido)":"abre-alfa",t,v21_lado_a,red?vmc_lin120:vmc_chega,0,1,.05f);
    if(f==2){snprintf(n,sizeof n,"VM4-%s-abrindo",m);salvar(dir,n);}
    SDL_GL_SwapWindow(w);SDL_Delay(8);}
  tecla(SDLK_ESCAPE,0);vm_carimbo();
  for(int f=0;f<16;f++){quadro();float t=vm_passo();
    vm_chk("VM4",red?"fecha-x(reduzido)":"fecha-x",t,v21_x0,red?vmc_um:vmc_some,V21_PALCO_X,V21_M-V21_PALCO_X,8);
    vm_chk("VM4",red?"fecha-alfa(reduzido)":"fecha-alfa",t,v21_lado_a,red?vmc_lin120:vmc_some,1,-1,.05f);
    SDL_GL_SwapWindow(w);SDL_Delay(8);}
  assert(!vod_sidebar&&focus==VOD_ITEM);
  /* VM7: abrir a serie (sai 120 ease-in; entra de 80 ms, 240 ms expo, y +24). */
  serie_progresso();vm_base("vod-series",VOD_ITEM);vm_assenta(w,30);
  {int p=pos_nome("Fallout 4K");focus=VOD_ITEM+p;vod_return_focus=focus;vod_hero=p;}
  vm_assenta(w,20);activate(focus);vm_carimbo();assert(!strcmp(screen,"vod-serie-temporadas"));
  {int respondeu=0;
   for(int f=0;f<16;f++){quadro();float t=vm_passo();
     if(!respondeu&&atomic_load(&busy)){op4_responde(1,FALLOUT_T1,5);respondeu=1;}
     float sa,sdy,ca,cdy;v21_vm7_alfas(&sa,&sdy,&ca,&cdy);
     vm_chk("VM7",red?"abre-serie(reduzido)":"abre-serie",t,sa,red?vmc_lin120:vmc_vm7entra,0,1,.05f);
     vm_chk("VM7",red?"abre-fileiras(reduzido)":"abre-fileiras",t,ca,red?vmc_lin120:vmc_vm7sai,red?1:0,red?-1:1,.05f);
     if(!red)vm_chk("VM7","abre-y",t,sdy,vmc_vm7dy,0,1,8);
     if(f==3){snprintf(n,sizeof n,"VM7-%s-abrindo",m);salvar(dir,n);}
     SDL_GL_SwapWindow(w);SDL_Delay(8);}}
  /* VM8: trocar de temporada (crossfade 160 ms linear; Reduzido no quadro). */
  vm_assenta(w,20);focus=pilula_t2();activate(focus);
  {int respondeu=0;
   for(int f=0;f<24;f++){quadro();
     if(!respondeu){if(atomic_load(&busy)){op4_responde(1,FALLOUT_T1,5);respondeu=1;vm_carimbo();}SDL_GL_SwapWindow(w);SDL_Delay(8);continue;}
     float t=vm_passo();
     vm_chk("VM8",red?"cruza(reduzido)":"cruza",t,v21_vista.cruza,red?vmc_um:vmc_lin160,0,1,.05f);
     if(f==3&&!red){snprintf(n,sizeof n,"VM8-%s-cruza",m);salvar(dir,n);}
     SDL_GL_SwapWindow(w);SDL_Delay(8);}
   vm_n++;if(!respondeu){vm_fora++;printf("[VM8] a temporada nao foi pedida FORA\n");}}
  /* VM9: rolagem da lista de episodios (mola2 w 11,5, passo 167 px). */
  vm_assenta(w,20);focus=V21_ID_EP;vm_assenta(w,10);
  {float r0=v21_ep_rol,a0=v21_ep_alvo;int g=0;
   for(int i=0;i<4&&v21_ep_alvo==a0;i++){tecla(SDLK_DOWN,0);g++;}
   vm_carimbo();float alvo=v21_ep_alvo;printf("[VM9] %d setas: alvo %.0f -> %.0f px\n",g,a0,alvo);
   for(int f=0;f<16;f++){quadro();float t=vm_passo();
     vm_chk("VM9",red?"rola(reduzido)":"rola",t,v21_ep_rol,red?vmc_um:vmc_mola2,r0,alvo-r0,8);
     SDL_GL_SwapWindow(w);SDL_Delay(8);}}
  tecla(SDLK_ESCAPE,0);vm_assenta(w,30);leave_episodes_shot();progresso_limpar();
  /* VM11: a barra do poster nao anima; o valor novo e o do 1o quadro. */
  {filme_progresso(&inventory[0],.30*102*60,102*60);
   vm_base("vod-filmes",VOD_ITEM);int p=pos_nome("O Poço 720p"),q=pos_nome("Rua sem Saída 4K");
   focus=VOD_ITEM+q;vod_return_focus=focus;vod_hero=q;vm_assenta(w,40);
   quadro();GfxRect mr=vm_rect(VOD_ITEM+p);float antes=vm_barra(mr),trilha=mr.w-20;
   SDL_GL_SwapWindow(w);
   filme_progresso(&inventory[0],.55*102*60,102*60);quadro();float depois=vm_barra(mr);SDL_GL_SwapWindow(w);
   printf("[VM11] barra %.0f px (%.2f) -> 1o quadro %.0f px (%.2f), trilha %.0f\n",antes,antes/trilha,depois,depois/trilha,trilha);
   vm_n+=2;if(fabsf(antes/trilha-.30f)>.03f)vm_fora++;if(fabsf(depois/trilha-.55f)>.03f)vm_fora++;}
  progresso_limpar();
  /* VM5: Grade -> VOD -> Grade (sai 120; entra clamp((t-120)/160); cena 200). */
  g5ui_open("grade");vm_assenta(w,30);gv_zone=5;focus=1103;vm_assenta(w,4);
  activate(1103);vm_carimbo();
  if(strcmp(screen,"vod-filmes")||nav!=3){printf("[VM5] activate(1103): screen=%s nav=%d FORA\n",screen,nav);vm_n++;vm_fora++;}
  {int desceu=0,pediu=0;
   for(int f=0;f<24;f++){
     /* Amostrar antes de desenhar: o relógio pode cruzar 0,5 durante o render. */
     int liberado=f>0&&!v21_vm5_segura_input(); /* VM5 inicia no primeiro desenho. */
     quadro();float t=vm_real();if(!f){vm_n++;if(!v21_vm5_ida()){vm_fora++;printf("[VM5] ida nao comecou FORA\n");}else printf("[VM5] ida no 1o quadro (t0-input %d ms)\n",(int)(v21_vm5.t0-vm_t0));}
     vm_chk("VM5",red?"ida-sai(reduzido)":"ida-sai",t,v21_vm5_ativo_sai(),vmc_sai120,0,1,.05f);
     vm_chk("VM5",red?"ida-entra(reduzido)":"ida-entra",t,v21_vm5_ativo_entra(),red?vmc_lin120:vmc_entra5,0,1,.05f);
     vm_chk("VM5",red?"ida-cena(reduzido)":"ida-cena",t,v21_vm5_ativo_cena(),red?vmc_um:vmc_lin200,0,1,.05f);
     if(!pediu&&v21_vm5.ativo&&v21_vm5_entra()<.45f){tecla(SDLK_DOWN,0);pediu=1;vm_n++;if(nav!=3){vm_fora++;printf("[VM5] ↓ antes de alfa .5 FORA\n");}else printf("[VM5] ↓ com fileiras a %.2f: segurado\n",v21_vm5_entra());}
     if(!desceu&&liberado){if(!pediu)tecla(SDLK_DOWN,0);desceu=1;vm_n++;if(nav>=0||focus!=VOD_ITEM){vm_fora++;printf("[VM5] ↓ FORA nav=%d foco=%d\n",nav,focus);}else printf("[VM5] ↓ a %.0fms entra no 1o cartao\n",t);}
     if(f==2){snprintf(n,sizeof n,"VM5-%s-ida-sai",m);salvar(dir,n);}
     SDL_GL_SwapWindow(w);SDL_Delay(8);}}
  vm_assenta(w,20);nav=0;activate(1100);vm_carimbo();
  for(int f=0;f<30&&(!f||v21_vm5.ativo);f++){quadro();float t=vm_real();if(!f){vm_n++;if(!v21_vm5_volta()){vm_fora++;printf("[VM5] volta nao comecou FORA\n");}}
    vm_chk("VM5",red?"volta-sai(reduzido)":"volta-sai",t,v21_vm5_ativo_sai(),vmc_sai120,0,1,.05f);
    vm_chk("VM5",red?"volta-entra(reduzido)":"volta-entra",t,v21_vm5_ativo_entra(),red?vmc_lin120:vmc_entra5,0,1,.05f);
    printf("[VM5] volta-cena t=%.0fms c=%.3f (cruza quando a previa reabre; teto 1200 ms)\n",t,v21_vm5_ativo_cena());
    if(f==2){snprintf(n,sizeof n,"VM5-%s-volta-sai",m);salvar(dir,n);}
    SDL_GL_SwapWindow(w);SDL_Delay(8);}
  printf("[vmtab] %s: %d amostras, %d fora\n",m,vm_n,vm_fora);fflush(stdout);
  assert(vm_fora==0);
}
static const Spec V19={"V-19","RLIVo","emibU"};
static G5Item sev,sev_ep;
static Stream sev_fontes[11];
static void sev_fonte(int i,const char *prov,const char *host,const char *arquivo,const char *selos,int altura,long mb,const char *audio,int dv){
  Stream *s=&sev_fontes[i];memset(s,0,sizeof *s);
  snprintf(s->rotulo,sizeof s->rotulo,"Severance · T1:E4");snprintf(s->arquivo,sizeof s->arquivo,"%s",arquivo);
  snprintf(s->descricao,sizeof s->descricao,"%s",selos);
  snprintf(s->provedor,sizeof s->provedor,"%s",prov);
  {char k[32];snprintf(k,sizeof k,"%s",prov);for(char *p=k;*p;p++)*p=(char)tolower((unsigned char)*p);snprintf(s->addonChave,sizeof s->addonChave,"%s",k);}
  snprintf(s->url,sizeof s->url,"https://%s/v/%d.mkv",host,i);
  s->altura=altura;s->dolbyVision=dv;s->tamanhoMB=mb;s->fileIdx=-1;s->conferencia=FA_OK;
  s->tamanhoBytes=(uint64_t)mb*1024ull*1024ull;
  s->badges=badges_detectar(selos);
  if(audio)snprintf(s->audioIdiomas,sizeof s->audioIdiomas,"%s",audio);
}
static void sev_fixture(void){
  sev=(G5Item){.kind=G5_SERIES,.age=16};
  snprintf(sev.id,sizeof sev.id,"900");snprintf(sev.source,sizeof sev.source,"xtream");
  snprintf(sev.group,sizeof sev.group,"SERIES: Drama");snprintf(sev.name,sizeof sev.name,"Severance");
  snprintf(sev.year,sizeof sev.year,"2022");
  arte(sev.backdrop,sizeof sev.backdrop,"f01/severance-hero.jpg");
  sev_ep=(G5Item){.kind=G5_SERIES,.season=1,.episode=4,.duration=57};
  snprintf(sev_ep.name,sizeof sev_ep.name,"The You You Are");
  snprintf(sev_ep.plot,sizeof sev_ep.plot,"O eu externo de Mark descobre mais sobre Petey. A rebelião de Helly cresce e uma sessão de bem-estar abala Irving.");
  {char id[128];snprintf(id,sizeof id,"g5-%s:%s",sev.source,sev.id);assert(prog_gravar_local(id,1,4,18*60+42,57*60+10,1));}
  sev_fonte(0,"Torrentio","t.exemplo.invalido","Severance.S01E04.2160p.dvhe.05.mkv","2160p dv",2160,4800,"en",1);
  sev_fonte(1,"Comet","c.exemplo.invalido","Severance.S01E04.1080p.dvhe.05.mkv","1080p dv",1080,2100,"en",1);
  sev_fonte(2,"Torrentio","t.exemplo.invalido","Severance.S01E04.2160p.DV.Remux.mkv","2160p dv remux atmos 7.1",2160,22938,"en",1);
  sev_fonte(3,"Comet","lento.exemplo.invalido","Severance.S01E04.2160p.HDR10.WEB-DL.mkv","2160p hdr10 web-dl ddp 5.1",2160,9830,"en",0);
  sev_fonte(4,"Torrentio","t.exemplo.invalido","Severance.S01E04.2160p.x265.mkv","2160p hdr10 hevc ddp 5.1",2160,5939,"en,pt",0);
  sev_fonte(5,"Torrentio","t.exemplo.invalido","Severance.S01E04.1080p.Remux.mkv","1080p remux dts ac3",1080,1843,"pt,en",0);
  sev_fonte(6,"Comet","c.exemplo.invalido","Severance.S01E04.1080p.WEB-DL.mkv","1080p web-dl ddp 5.1",1080,2458,"en",0);
  sev_fonte(7,"Debrid","d.exemplo.invalido","Severance.S01E04.1080p.WEB.mkv","1080p web-dl dd5.1",1080,1946,"en",0);
  sev_fonte(8,"Torrentio","t.exemplo.invalido","Severance.S01E04.1080p.x265.mkv","1080p hevc ac3",1080,1126,"pt",0);
  sev_fonte(9,"Comet","c.exemplo.invalido","Severance.S01E04.720p.mp4","720p web-dl",720,922,"pt",0);
  sev_fonte(10,"Torrentio","t.exemplo.invalido","Severance.S01E04.720p.x265.mkv","720p hevc aac",720,610,"en",0);
  {OndeVer ov[2];memset(ov,0,sizeof ov);snprintf(ov[0].nome,sizeof ov[0].nome,"Apple TV+");snprintf(ov[1].nome,sizeof ov[1].nome,"Prime Video");
   ondever_shot("tt11280740",ov,2);}
  {uint64_t agora=streamfit_agora_ms();int lento[12]={12000,11000,12500,13000,11500,12000,12800,11800,12200,12400,11900,12100};
   streamfit_rede(1);assert(streamfit_passiva(1,"https://lento.exemplo.invalido",lento,12,agora-4*60000)==12);}
  VideoSimulacao vs={0};vs.aceita=1;video_simular(&vs);video_shot_pode_forcar_sdr(1);
  stream_definir_tela(1,0);stream_definir_decoder4k(1,1,1,1);
  stream_filtro_tipo("series");stream_definir_alvo("tt11280740:1:4");
  stream_fit_duracao("tt11280740:1:4",57*60+10,SF_DUR_MEDIA);
  stream_definir_lista(sev_fontes,11);
  /* A prancha toca a fonte que o app recomenda para esta TV (uma linha com
   * «Reproduzindo agora · Melhor para esta TV»): a que toca e a automatica. */
  stream_preferir(2);stream_definir_atual(stream_automatico());
  stream_folha_item(-1);
  juntosui_shot_hora("21:20");juntosui_shot_perfil("A");
}
int main(int argc,char **argv){
  const char *dir=argc>1?argv[1]:"/tmp/fluxo05-lote6";
  mkdir(dir,0755);
  { time_t r=time(NULL);struct tm t;setenv("TZ","UTC",1);tzset();gmtime_r(&r,&t);t.tm_hour=21;t.tm_min=33;t.tm_sec=0;shot_agora=timegm(&t); }
  assets=getenv("NUVIO_SHOT_ASSETS");if(assets&&!*assets)assets=NULL;
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
#ifdef __linux__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
#endif
  SDL_Window *w=SDL_CreateWindow("Fluxo 05 Lote 6",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);assert(w);
  assert(SDL_GL_CreateContext(w));SDL_GL_SetSwapInterval(0);glViewport(0,0,1920,1080);gfx_tamanho_alvo(1920,1080);
  assert(gfx_iniciar());assert(txt_iniciar("deploy/app",1));tex_iniciar(64);gfx_icones_dir("deploy/app/art");badges_carregar("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nselected_theme 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nguiaDiasLocal 1\nfonteOcultarDvLocal 0\ntamanhoMaxLocal 3\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  gfx_escala_txt_definir(ajustes_escala_texto());
  vidro=!getenv("NUVIO_SHOT_VIDRO")||atoi(getenv("NUVIO_SHOT_VIDRO"));
  ajustes_definir_vidro(vidro);
  if(getenv("NUVIO_SHOT_REDUZIDO")&&atoi(getenv("NUVIO_SHOT_REDUZIDO")))anim_politica_reduzida=1;
  assert(ajustes_idioma()==0);   /* pt: regra de 08/12, capturas em pt */
  context();
  /* Destaque padrao ($accent): pilulas em acento; o anel do poster e
   * $text-primary por si (L8QB1). */
  { const char *nomes[]={"M"};setenv("NUVIO_AJ_QUADROS","1",1);perfis_teste_definir(nomes,NULL,1,1);unsetenv("NUVIO_AJ_QUADROS"); }
  fixture();
  serie_fixture();
  prog_definir_relogio(shot_prog_relogio);

  /* O ensaio de movimento usa o catálogo inicial, antes de Kids e das séries. */
  if(getenv("NUVIO_SHOT_VMTAB")){
    vm_tab(w,dir);
    goto encerrar;
  }
  if(tem(&V01)){
    base("vod-filmes",VOD_ITEM+2);captura(w,dir,spec_de(&V01));
    /* V-01: o heroi e o do foco e a capsula nao tem foco. */
    assert(vod_hero==2&&nav<0&&focus==VOD_ITEM+2);
  }
  for(int cw=0;cw<2;cw++)if(tem(cw?&FILME_CW:&FILME)){
    /* LT-09: OK no cartao abre a ficha com o foco no filme; OK de novo toca. */
    if(cw)filme_progresso(&inventory[2],2280,114*60);
    base("vod-filmes",VOD_ITEM+2);focus=VOD_ITEM+pos_nome("Rua sem Saída 4K");vod_return_focus=focus;vod_hero=focus-VOD_ITEM;
    for(int f=0;f<30;f++){quadro();SDL_GL_SwapWindow(w);SDL_Delay(8);}
    activate(focus);assert(!strcmp(screen,"vod-titulo")&&selected==2&&focus==0);
    captura(w,dir,spec_de(cw?&FILME_CW:&FILME));
    assert(v21_filme_progresso(NULL)==cw&&focus==0&&nav<0);
    tecla(SDLK_ESCAPE,0);assert(!strcmp(screen,"vod-filmes")&&focus>=VOD_ITEM&&!strcmp(vod_item(vod_order[focus-VOD_ITEM])->name,"Rua sem Saída 4K"));
    progresso_limpar();
  }
  if(tem(&V03)){
    /* V-03: lateral aberta pelo ← no 1º cartao, foco em «Filmes» (800). */
    base("vod-filmes",VOD_ITEM+0);
    vod_return_focus=VOD_ITEM+0;vod_sidebar=1;focus=800;
    captura(w,dir,spec_de(&V03));
    assert(vod_sidebar&&focus==800&&vod_hero==0&&gv_side>.999f&&v21_x0>435.9f);
  }
  if(tem(&V05)){
    /* V-05: «Rua sem Saída» bloqueado pelo perfil (regra por titulo); a arte
     * e o nome somem, o heroi pede o PIN. A prancha mostra «HD · MP4». */
    G5Item salvo=inventory[2];
    snprintf(inventory[2].name,sizeof inventory[2].name,"Rua sem Saída 720p");snprintf(inventory[2].ext,sizeof inventory[2].ext,"mp4");
    snprintf(rules.blocked_channel,sizeof rules.blocked_channel,"%s",inventory[2].id);
    base("vod-filmes",VOD_ITEM+2);captura(w,dir,spec_de(&V05));
    assert(restricted(&inventory[2])&&!restricted(&inventory[1]));
    rules.blocked_channel[0]=0;inventory[2]=salvo;
  }
  if(tem(&V06)){
    /* V-06: foco no proximo a ver (E3 em andamento), lista rolada 1 linha. */
    serie_abrir();captura(w,dir,spec_de(&V06));
    fprintf(stderr,"[v06] em=%d count=%d focus=%d topo=%d ns=%d estado=%d season=%d\n",episodes_mode,count,focus,v21_ep_topo,v21_nseasons,v21_serie_estado,selected_season);
    assert(episodes_mode&&count==5&&focus==V21_ID_EP+2&&v21_ep_topo==1&&v21_nseasons==2);
  }
  if(tem(&V07)||tem(&V08)||tem(&V09)){
    /* V-07: OK na pilula «Temporada 2»; a resposta ainda nao veio. */
    serie_abrir();
    focus=pilula_t2();activate(focus);
    assert(atomic_load(&busy)&&selected_season==2&&v21_serie_estado==1&&focus==pilula_t2());
    if(tem(&V07))captura(w,dir,spec_de(&V07));
    if(tem(&V08)){
      /* V-08: a temporada nao veio (falha); o foco vai a «Tentar novamente». */
      op4_responde(0,NULL,0);
      assert(v21_serie_estado==2&&focus==V21_ID_DE_NOVO);
      captura(w,dir,spec_de(&V08));
      focus=V21_ID_DE_NOVO;activate(focus);assert(atomic_load(&busy)&&selected_season==2);
    }
    if(tem(&V09)){
      /* V-09: a temporada 2 veio vazia; o foco fica na pilula. */
      focus=pilula_t2();
      op4_responde(1,NULL,0);
      assert(v21_serie_estado==0&&episodes_mode&&count==0&&focus==pilula_t2());
      captura(w,dir,spec_de(&V09));
    }
  }
  if(tem(&V10b)){
    /* V-10b: barras no poster de O Poço (68%), Corredor 9 (35%) e Rua sem
     * Saída (42%, em foco). A fileira Continuar fica acima, fora do recorte. */
    leave_episodes_shot();progresso_limpar();
    filme_progresso(&inventory[0],.68*102*60,102*60);
    filme_progresso(&inventory[1],.35*95*60,95*60);
    filme_progresso(&inventory[2],.42*114*60,114*60);
    base("vod-filmes",VOD_ITEM);
    int p=pos_nome("Rua sem Saída 4K");focus=VOD_ITEM+p;vod_return_focus=focus;vod_hero=p;
    assert(vod_rows>1&&v21_cw(&vod_layout[0])&&vod_layout[0].count==3&&vod_row_at(p)==1);
    /* A barra de progresso usa a cor semantica definida pelo renderer atual. */
    captura(w,dir,spec_de(&V10b));
  }
  if(tem(&V10)){
    /* V-10: foco no 1º cartao do Continuar assistindo («Perdido em Marte»). */
    leave_episodes_shot();progresso_limpar();cw_fixture();
    base("vod-filmes",VOD_ITEM);
    assert(vod_rows>1&&v21_cw(&vod_layout[0])&&vod_layout[0].count==3);
    {const char *esperado[3]={"Perdido em Marte 4K","Fallout 4K","O Grande Truque"};
     for(int i=0;i<3;i++){G5Item *it=vod_item(vod_order[i]);assert(it&&!strcmp(it->name,esperado[i]));}}
    {G5Item *d=vod_item(vod_order[vod_layout[1].start]);assert(d&&!strcmp(d->group,"FILMES: Drama")&&vod_layout[1].count==17);}
    captura(w,dir,spec_de(&V10));
    assert(focus==VOD_ITEM&&vod_hero==0&&nav<0);
  }
  int ordem_v13=0;
  if(tem(&V13)||tem(&V14)||tem(&V15)||tem(&V16)||tem(&V17)||tem(&V18)){leave_episodes_shot();progresso_limpar();
    if(inv_antes_cw){ordem_pranchas_v13(1);ordem_v13=1;}}
  if(tem(&V14)){
    /* V-14: a categoria ativa («Suspense») esta a caminho (start(7) em voo);
     * o catalogo fica na tela e o horizonte diz «· carregando». */
    base("vod-filmes",VOD_ITEM);
    int rua_pos=pos_nome("Rua sem Saída 4K");
    focus=VOD_ITEM+rua_pos;vod_return_focus=focus;vod_hero=rua_pos;
    int r=vod_row_at(rua_pos);atomic_store(&busy,1);operation=7;snprintf(vod_request_id,sizeof vod_request_id,"%s",vod_layout[r].id);
    captura(w,dir,spec_de(&V14));
    assert(v21_com_titulos()&&!v21_carregando()&&nav<0);
    assert(focus==VOD_ITEM+rua_pos&&vod_hero==rua_pos&&atomic_load(&busy)&&operation==7);
    atomic_store(&busy,0);operation=0;vod_request_id[0]=0;
  }
  if(tem(&V16)){
    /* V-16: a recarga falhou com o catalogo na tela; aviso com «Tentar
     * novamente» (810) acima da capsula, foco no poster. */
    base("vod-filmes",VOD_ITEM);
    int rua_pos=pos_nome("Rua sem Saída 4K");
    focus=VOD_ITEM+rua_pos;vod_return_focus=focus;vod_hero=rua_pos;vod_failed=1;
    captura(w,dir,spec_de(&V16));
    assert(v21_aviso_recarga()&&focus==VOD_ITEM+rua_pos);
    /* dHvSJ: ↑ do poster vai direto a «Tentar novamente»; ↓ volta ao poster. */
    vod_navigate(SDLK_UP);assert(focus==810);
    vod_navigate(SDLK_DOWN);assert(focus==VOD_ITEM+rua_pos);
    focus=V21_ID_FILMES;vod_navigate(SDLK_UP);assert(focus==810);
    vod_navigate(SDLK_DOWN);assert(focus==VOD_ITEM+rua_pos);
    vod_failed=0;
  }
  if(tem(&V15)||tem(&V18)){
    /* V-15 / V-18: o catalogo veio vazio, com falha (810) ou sem falha
     * («Adicionar fonte»); a cena do ultimo titulo fica atras. */
    int n=count;
    if(tem(&V15)){
      cena_rua();count=0;vod_failed=1;
      captura(w,dir,spec_de(&V15));
      assert(vod_size==0&&focus==810&&v21_acao_estado()==810);
      vod_navigate(SDLK_UP);assert(focus==V21_ID_FILMES);vod_navigate(SDLK_DOWN);assert(focus==810);
      vod_failed=0;count=n;
    }
    if(tem(&V18)){
      cena_rua();count=0;
      int anteriores=gv_total_n;gv_total_n=24;
      captura(w,dir,spec_de(&V18));
      gv_total_n=anteriores;
      assert(vod_size==0&&focus==V21_ID_ADD_FONTE);
      count=n;
    }
  }
  if(tem(&V17)){
    /* V-17: a busca nao achou nada; «Limpar» (815) em foco limpa a busca. */
    cena_rua();
    snprintf(query,sizeof query,"%s","Viagem a Saturno");go("vod-busca");focus=VOD_ITEM+2;
    captura(w,dir,spec_de(&V17));
    assert(vod_size==0&&focus==V21_ID_LIMPAR);
    activate(focus);assert(!query[0]);
  }
  if(tem(&V13)){
    /* V-13: a 1a carga do catalogo em voo, sem titulo nenhum: esqueleto
     * (VM10, no pico do pulso), foco em Buscar, sem cena. */
    int n=count;
    base("vod-filmes",VOD_ITEM);count=0;atomic_store(&busy,1);operation=2;
    captura(w,dir,spec_de(&V13));
    assert(v21_carregando()&&focus==V21_ID_BUSCAR&&v21_esq>.999f&&!v21_ncam);
    atomic_store(&busy,0);operation=0;count=n;
    /* VM10 · V-13 -> catalogo carregado: o crossfade de 160 ms quadro a
     * quadro; salva o 1o quadro com as duas geometrias sobrepostas. */
    if(getenv("NUVIO_SHOT_VM10")){
      int salvo=0;Uint32 t0=SDL_GetTicks();
      for(int f=0;f<12;f++){quadro();
        printf("[vm10] f=%d t=%ums esq=%.3f\n",f,SDL_GetTicks()-t0,v21_esq);fflush(stdout);
        if(!salvo&&v21_esq<.75f&&v21_esq>.25f){salvar(dir,"VM10-cruza-meio");salvo=1;}
        if(f==11)salvar(dir,"VM10-carregado");
        SDL_GL_SwapWindow(w);SDL_Delay(8);}
    }
  }
  if(ordem_v13)ordem_pranchas_v13(0);
  if(tem(&V12)||tem(&V11)){leave_episodes_shot();progresso_limpar();kids_ligar();}
  if(tem(&V12)){
    /* V-12: Kids sem nada liberado (o catalogo e todo sem classificacao ou
     * acima de 10): vazio, sem cena, foco em Buscar. */
    base("vod-filmes",VOD_ITEM);
    captura(w,dir,spec_de(&V12));
    assert(vod_size==0&&focus==V21_ID_BUSCAR&&nav<0&&!v21_ncam);
  }
  if(tem(&V11)){
    /* V-11: catalogo infantil, lateral aberta pelo ← no 1º cartao, foco em
     * «Filmes» (800); sem «Adicionar fonte» nem nota adulta. */
    kids_fixture();
    base("vod-filmes",VOD_ITEM+0);
    vod_return_focus=VOD_ITEM+0;vod_sidebar=1;focus=800;
    captura(w,dir,spec_de(&V11));
    assert(vod_size==28&&vod_sidebar&&focus==800&&vod_hero==0&&gv_side>.999f);
    for(int i=0;i<num_focus;i++)assert(next_focus[i]!=806);
  }
  if(tem(&V21)){
    /* V-21: entrada do Kids no VOD; foco no 1o poster (1,08, sem aro). */
    leave_episodes_shot();progresso_limpar();
    if(!perfil_infantil_ativo())kids_ligar();
    kids21_fixture();
    nav=-1;vod_sidebar=0;gv_side=0;catalog_group[0]=0;query[0]=0;v21k_series=0;
    g5ui_open("vod-filmes");
    assert(!strcmp(screen,"vod-kids"));
    if(getenv("NUVIO_SHOT_VM15")){
      /* VM15 d9VN1: entrada (painel -20 -> 0, grade 0 -> 1) e foco 1,00 -> 1,08,
       * quadro a quadro; depois → para o 2o poster e uma rajada de 3 setas. */
      v21_capturar_cena=0;Uint32 t0=SDL_GetTicks();
      for(int f=0;f<30;f++){quadro();
        float tt=anim_clamp((float)(SDL_GetTicks()-v21k_desde)/(v21_reduzido()?V21K_REDUZ_MS:V21K_ENTRA_MS),0,1);
        printf("[vm15] entra t=%ums p=%.3f f0=%.3f det=%.3f\n",SDL_GetTicks()-t0,tt,v21k_f[0],v21k_det_t);fflush(stdout);
        if(f==4){char n[64];snprintf(n,sizeof n,"VM15-entrando-%s",spec_de(&V21));salvar(dir,n);}
        SDL_GL_SwapWindow(w);SDL_Delay(8);}
      tecla(SDLK_RIGHT,0);t0=SDL_GetTicks();
      for(int f=0;f<24;f++){quadro();
        printf("[vm15] foco t=%ums f0=%.3f f1=%.3f det=%.3f bg=%.3f heroi=%d\n",SDL_GetTicks()-t0,v21k_f[0],v21k_f[1],v21k_det_t,v21k_bg_t,v21k_heroi);fflush(stdout);
        if(f==5){char n[64];snprintf(n,sizeof n,"VM15-foco-%s",spec_de(&V21));salvar(dir,n);}
        SDL_GL_SwapWindow(w);SDL_Delay(8);}
      t0=SDL_GetTicks();
      for(int r=0;r<3;r++){tecla(SDLK_RIGHT,r>0);quadro();
        printf("[vm15] rajada t=%ums foco=%d f=%.3f det=%.3f bgpara=%d heroi=%d\n",SDL_GetTicks()-t0,v21k_idx(focus),v21k_f[v21k_idx(focus)],v21k_det_t,v21k_bg_para,v21k_heroi);fflush(stdout);
        SDL_GL_SwapWindow(w);SDL_Delay(30);}
      for(int f=0;f<16;f++){quadro();printf("[vm15] pos-rajada t=%ums det=%.3f bgpara=%d bgt=%.3f\n",SDL_GetTicks()-t0,v21k_det_t,v21k_bg_para,v21k_bg_t);fflush(stdout);SDL_GL_SwapWindow(w);SDL_Delay(8);}
      for(int r=0;r<4;r++)tecla(SDLK_LEFT,0);
      assert(v21k_idx(focus)==0);
    }
    v21_capturar_cena=1;
    captura(w,dir,spec_de(&V21));
    assert(v21k_n==7&&v21k_idx(focus)==0&&v21k_heroi==0&&nav<0);
    /* Navegacao: ← na 1a coluna vai ao Assistir agora; → volta; ↑ ao cabecalho. */
    tecla(SDLK_LEFT,0);assert(focus==V21K_ASSISTIR);
    tecla(SDLK_RIGHT,0);assert(v21k_idx(focus)==0);
    tecla(SDLK_DOWN,0);assert(v21k_idx(focus)==5);
    tecla(SDLK_UP,0);tecla(SDLK_UP,0);assert(focus==V21K_BUSCAR);
    tecla(SDLK_UP,0);assert(focus==V21K_FILMES);
    for(int i=0;i<num_focus;i++)assert(next_focus[i]!=V21_ID_FONTES&&next_focus[i]!=806);
    /* OK no 2o poster abre o titulo; Voltar devolve a Biblioteca com o foco nele. */
    {int id=VOD_ITEM+v21k_lista[1];focus=id;tecla(SDLK_RETURN,0);assert(!strcmp(screen,"vod-titulo"));
     tecla(SDLK_ESCAPE,0);quadro();assert(!strcmp(screen,"vod-kids")&&focus==id&&v21k_heroi==1);}
    tecla(SDLK_ESCAPE,0);assert(strcmp(screen,"vod-kids"));
  }
  if(tem(&V19)){
    /* V-19: OK num episodio que pede escolha manual; a folha abre na
     * recomendada (que e a que toca), com o 4K no topo e o contexto da serie
     * atras. Relogio da folha 21:20. */
    leave_episodes_shot();progresso_limpar();
    time_t salvo=shot_agora;
    {struct tm t;gmtime_r(&shot_agora,&t);t.tm_hour=21;t.tm_min=20;shot_agora=timegm(&t);}
    sev_fixture();
    base("vod-series",VOD_ITEM);com_folha=getenv("NUVIO_SHOT_V19ROTA")?2:1;
    g5ui_fontes_vod(&sev,&sev_ep);
    assert(stream_folha_aberta()&&stream_folha_vod_ativa());
    printf("[v19] preferida=%d automatico=%d\n",stream_preferida(),stream_automatico());
    captura(w,dir,spec_de(&V19));
    assert(stream_folha_anim()>.999f&&v21_fv_e>.999f);
    if(getenv("NUVIO_SHOT_VM13")){
      /* VM13 q8nrlH: fecha e reabre, quadro a quadro (x = 1112 + (1-p) 808). */
      SDL_Event ev={0};ev.type=SDL_KEYDOWN;ev.key.keysym.sym=SDLK_ESCAPE;
      Uint32 t0=SDL_GetTicks();stream_folha_evento(&ev);
      for(int f=0;f<20;f++){quadro();printf("[vm13] fecha t=%u p=%.3f veu=%.3f\n",SDL_GetTicks()-t0,stream_folha_anim(),v21_fv_e);fflush(stdout);SDL_GL_SwapWindow(w);SDL_Delay(8);}
      assert(!stream_folha_aberta());
      stream_definir_atual(stream_automatico());g5ui_fontes_vod(&sev,&sev_ep);t0=SDL_GetTicks();
      for(int f=0;f<24;f++){quadro();printf("[vm13] abre t=%u p=%.3f veu=%.3f\n",SDL_GetTicks()-t0,stream_folha_anim(),v21_fv_e);fflush(stdout);
        if(f==5)salvar(dir,"VM13-abrindo");SDL_GL_SwapWindow(w);SDL_Delay(8);}
    }
    {SDL_Event ev={0};ev.type=SDL_KEYDOWN;ev.key.keysym.sym=SDLK_ESCAPE;stream_folha_evento(&ev);}
    /* O fechamento no VOD anda pelo relogio (180 ms) e so conclui num
     * atualizar depois do fim: espera o fechamento (teto 3 s), nao quadros. */
    {Uint32 t0=SDL_GetTicks();
     while((stream_folha_aberta()||stream_folha_vod_ativa())&&SDL_GetTicks()-t0<3000){quadro();SDL_Delay(4);}}
    if(stream_folha_aberta()||stream_folha_vod_ativa())
      fprintf(stderr,"[v19] fecha: aberta=%d vod=%d anim=%.3f screen=%s kids=%d\n",stream_folha_aberta(),stream_folha_vod_ativa(),stream_folha_anim(),screen,perfil_infantil_ativo());
    assert(!stream_folha_aberta()&&!stream_folha_vod_ativa());
    com_folha=0;shot_agora=salvo;
  }
encerrar:
  tex_encerrar();txt_encerrar();gfx_encerrar();SDL_DestroyWindow(w);SDL_Quit();
  return 0;
}
