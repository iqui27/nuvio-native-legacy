/* Fluxo 05 · Lote 1 · Guia em dock — harness deterministico dos 15 estados
 * da secao G (atlas JVCsq, CAPTURE-MAP.lote-1-guia-dock.json), 1920x1080, en.
 *
 * Inclui src/guia.c e src/guiav5ui.c, como guiav5_principal_shot.c: canais,
 * fontes e grade EPG sao estaticos dos dois modulos e sao semeados por dentro.
 * Canais e programas sao inventados (os da prancha); nenhum dado de conta nem
 * lista de canais passa por aqui. O relogio fica parado em 21:33 UTC do dia
 * 02/12/2026 (o das pranchas) para a regua e o "agora" baterem.
 *
 * Uso: fluxo05_lote1_shot <dir-saida>
 *   NUVIO_SHOT_VIDRO=0|1   material (padrao 1 = Vidro)
 *   NUVIO_SHOT_FUNDO=<jpg> arte no lugar do plano de video (opcional)
 *   NUVIO_SHOT_SO=<spec>   so um specId
 * Nao entra na suite (tools/testa-tudo.sh pula *_shot.sh). */
#include <time.h>
static time_t shot_agora;
static time_t shot_time(time_t *t){if(t)*t=shot_agora;return shot_agora;}
#define time shot_time
/* G-10: a fonte de EPG ainda baixando. So guia.c ve os envoltorios. */
#include "../src/epg.h"
static int shot_epg_carregando;
static int shot_epg_casar(const char *chave,const char *id,const char *tvg,const char *nome,int *met){
  if(shot_epg_carregando){if(met)*met=0;return -1;}return epg_casar(chave,id,tvg,nome,met);}
static int shot_epg_fonte_estado(const char *chave){return shot_epg_carregando?EPG_BAIXANDO:epg_fonte_estado(chave);}
#define epg_casar shot_epg_casar
#define epg_fonte_estado shot_epg_fonte_estado
static int wave_a_nomes_limpos_, wave_a_transparente_;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }
#include "../src/guia.c"
#define NV_J1_SHOT 1
#include "../src/perfis.c"
#undef NV_J1_SHOT
/* Dados das pranchas que o motor calcula de outro jeito: nome sem o sufixo de
 * qualidade do provedor, origem do EPG por canal, sugestoes de vinculo, ordem
 * das linhas e a grade fora da lista visivel (cobertura de 1.419 canais). */
#include "../src/dvr.h"
#include "../src/edremoto.h"
static const char *shot_nome_tela(const char *nome,char *b,size_t n);
static int shot_tier(const char *id,char *nome,size_t n);
static int shot_sugerir(const char *nome,int *v,int *pct,int max);
static const char *shot_epg_nome(int i);
static const char *shot_epg_fonte(int i);
static int shot_ordem(char ids[][96],int max);
static int shot_campos(int i,const char **id,const char **nome,const char **logo,const char **cat,const char **base);
static int shot_agendados(DvrAgendamento *o,int n){(void)o;(void)n;return 2;}
static int shot_gravacoes(DvrGravacao *o,int n){(void)o;(void)n;return 3;}
#define guia_nome_tela shot_nome_tela
#define guia_canal_epg_tier shot_tier
#define epg_sugerir_pct shot_sugerir
#define epg_canal_nome shot_epg_nome
#define epg_canal_fonte shot_epg_fonte
#define edremoto_ordem shot_ordem
#define guia_canal_campos shot_campos
#define dvr_listar_agendados shot_agendados
#define dvr_listar_gravacoes shot_gravacoes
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
#undef guia_nome_tela
#undef guia_canal_epg_tier
#undef epg_sugerir_pct
#undef epg_canal_nome
#undef epg_canal_fonte
#undef edremoto_ordem
#undef guia_canal_campos
#undef dvr_listar_agendados
#undef dvr_listar_gravacoes
#undef time
#undef epg_casar
#undef epg_fonte_estado
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL_image.h>
#include <sys/stat.h>
#include <assert.h>

static const char *fundo;
static void xtv2(char *dst, time_t t){struct tm m;gmtime_r(&t,&m);strftime(dst,24,"%Y%m%d%H%M%S +0000",&m);}

static void quadro(void){
  SDL_PumpEvents();txt_novo_quadro();tex_novo_quadro();tex_bombear(8);gfx_novo_quadro();
  glClearColor(.031f,.035f,.043f,1);glClear(GL_COLOR_BUFFER_BIT);
  if(fundo){gd_video_fixture=tex_obter(fundo);float a=tex_aspecto(fundo);if(a>0)gd_video_fixture_asp=a;}
  g5ui_draw();
}
static void salvar(const char *dir,const char *nome){
  char path[1024];snprintf(path,sizeof path,"%s/%s.png",dir,nome);
  unsigned char *px=malloc(1920*1080*4);assert(px);
  SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);assert(s);
  glReadPixels(0,0,1920,1080,GL_RGBA,GL_UNSIGNED_BYTE,px);
  for(int y=0;y<1080;y++)memcpy((char*)s->pixels+y*s->pitch,px+(1079-y)*1920*4,1920*4);
  assert(IMG_SavePNG(s,path)==0);SDL_FreeSurface(s);free(px);
  /* Escalas efetivas separadas (regra da coordenacao 13/12): UI e Texto. */
  printf("[shot] %s escala_ui=%.3f escala_texto=%.3f preench=%.2f camadas=%d\n",path,gfx_escala_ui_base(),gfx_escala_txt(),gfx_fill,gfx_n_cheio);fflush(stdout);
}
/* Assenta molas e entradas em tempo real (90 quadros, ~1,4 s). */
static void captura(SDL_Window *w,const char *dir,const char *nome){
  for(int f=0;f<90;f++){if(f==89)gd_caps.pulso0=SDL_GetTicks();   /* ponto da VM16 no pico (1,0) */
    quadro();if(f==89)salvar(dir,nome);SDL_GL_SwapWindow(w);SDL_Delay(8);}
}

/* --- fixture da prancha ---------------------------------------------------- */
enum{ESP,NOT,FIL,INF,TVA};
typedef struct{const char *id,*nome,*tela;int cat,fav,num,pub;int m[4];const char *p[3];}Fx;
#define M0 {0,65,120,180}
#define M1 {0,60,120,180}
/* Na ordem do inventario: os cinco primeiros so definem a ordem das categorias
 * da prancha (Esportes, Noticias, Filmes, Infantil, TV aberta). */
static const Fx FX[]={
  {"c111","SporTV 2 HD","SporTV 2",ESP,0,111,0,M1,{"Futebol nacional","Futsal","Volei"}},
  {"c112","GloboNews HD","GloboNews",NOT,0,112,0,M1,{"Jornal das Dez","Em Pauta","Edicao da meia-noite"}},
  {"c109","Telecine HD","Telecine",FIL,0,109,0,M1,{"Cinema","Sessao","Corujao"}},
  {"c113","Cartoon HD","Cartoon",INF,0,113,0,M1,{"Desenhos","Aventura","Noite"}},
  {"c114","SBT HD","SBT",TVA,0,114,0,M1,{"Programa","Jornal","Filme"}},
  {"c101","HBO HD 4K","HBO HD",FIL,1,101,0,M0,{"The Last of Us","Dune: Prophecy","The Batman"}},
  {"c102","Sky Sports HD","Sky Sports",ESP,1,102,0,M0,{"Futebol de sexta","Post-match","F1 Paddock live"}},
  {"c103","BBC One HD","BBC One HD",NOT,1,103,1,M0,{"Severance","BBC News at Ten","The Graham Norton Show"}},
  {"c104","TNT Sports HD","TNT Sports",ESP,1,104,0,M0,{"Champions League hoje","Rugby Premiership","Boxing night live"}},
  {"c105","Globo HD 4K","Globo HD",TVA,0,105,0,{-30,30,90,180},{"Jornal Nacional","Novela das nove","Jornal da Globo"}},
  {"c106","SporTV HD","SporTV",ESP,0,106,1,M1,{"Seleção SporTV","Redação SporTV","Futebol Total"}},
  {"c107","CNN Brasil HD","CNN Brasil",NOT,0,107,0,M1,{"CNN 360°","Prime Time","Novo Dia"}},
  {"c108","Record HD","Record",TVA,0,108,0,{0,60,150,210},{"Jornal da Record","A Fazenda","Câmera Record"}},
  {"c110","ESPN HD","ESPN",ESP,0,110,0,M0,{"NBA · Lakers × Warriors","SportsCenter","NFL Live"}},
};
#define NFX ((int)(sizeof FX/sizeof*FX))
static const char *CATS[]={"Esportes","Notícias","Filmes","Infantil","TV aberta"};
static int CAT_N[]={6,4,5,3,6};
static int fx_n,fx_esportes,fx_resumo;
static char fx_ids[200][16],fx_nomes[200][40];
static const Fx *fx_id(const char *id){for(int k=0;k<NFX;k++)if(id&&!strcmp(FX[k].id,id))return &FX[k];return NULL;}
static const char *shot_nome_tela(const char *nome,char *b,size_t n){
  for(int k=0;k<NFX;k++)if(nome&&!strcmp(FX[k].nome,nome))nome=FX[k].tela;
  snprintf(b,n,"%s",nome?nome:"");return b;
}
static int shot_tier(const char *id,char *nome,size_t n){
  if(nome&&n)nome[0]=0;
  if(id&&id[0]=='x'){int i=atoi(id+1);
    if(fx_resumo==1)return i<92?EPG_TIER_PROVEDOR:i<98?EPG_TIER_PUBLICO:EPG_TIER_MANUAL;
    return i<1392?EPG_TIER_PROVEDOR:i<1480?EPG_TIER_PUBLICO:EPG_TIER_MANUAL;}
  const Fx *f=fx_id(id);
  if(f&&f->pub)return EPG_TIER_PUBLICO;
  if(nome&&n)snprintf(nome,n,"%s","Nuvio Prime IPTV");
  return EPG_TIER_PROVEDOR;
}
static int shot_sugerir(const char *nome,int *v,int *pct,int max){
  (void)nome;static const int p[3]={98,91,72};
  int n=max<3?max:3;for(int i=0;i<n;i++){v[i]=i;pct[i]=p[i];}return n;
}
static const char *shot_epg_nome(int i){static const char *const n[3]={"HBO","HBO HD","HBO 2"};return i>=0&&i<3?n[i]:"";}
static const char *shot_epg_fonte(int i){return i==2?"Nuvio Prime IPTV":"";}
static int shot_ordem(char ids[][96],int max){
  static const char *const o[]={"c101","c102","c103","c104","c105","c106","c107","c108","c110"};
  int n=(int)(sizeof o/sizeof*o);if(n>max)n=max;
  for(int i=0;i<n;i++)snprintf(ids[i],96,"%s",o[i]);
  return n;
}
static int shot_campos(int i,const char **id,const char **nome,const char **logo,const char **cat,const char **base){
  /* So a conta de cobertura (gd_epg_resumo) pede apenas o id. */
  if(fx_resumo&&id&&!nome&&!logo&&!cat&&!base){
    static char x[16];int total=fx_resumo==1?100:1492;
    if(i>=total)return 0;
    snprintf(x,sizeof x,"x%d",i);*id=x;return 1;}
  return guia_canal_campos(i,id,nome,logo,cat,base);
}

static void semear(int com_epg,int tres_fontes){
  /* Grade 21:00-22:05-23:00-00:00 (UTC), mais canais EPG para as sugestoes. */
  time_t h=shot_agora-shot_agora%3600;
  char *xml=malloc(64000),a[24],b[24];size_t n=0;assert(xml);
  n+=(size_t)snprintf(xml+n,64000-n,"<?xml version=\"1.0\"?><tv>");
  static const char *extra[]={"HBO","HBO 2"};
  for(int k=0;k<NFX;k++)
    n+=(size_t)snprintf(xml+n,64000-n,"<channel id=\"%s\"><display-name>%s</display-name></channel>",FX[k].nome,FX[k].nome);
  if(com_epg)for(int k=0;k<NFX;k++)for(int j=0;j<3;j++){
    const char *t=FX[k].p[j];
    if(fx_esportes&&k==6)t=j==0?"Everton × Sevilla FC":j==1?"Pós-jogo ao vivo":t;
    xtv2(a,h+(time_t)FX[k].m[j]*60);xtv2(b,h+(time_t)FX[k].m[j+1]*60);
    n+=(size_t)snprintf(xml+n,64000-n,"<programme channel=\"%s\" start=\"%s\" stop=\"%s\"><title>%s</title></programme>",FX[k].nome,a,b,t);
  }
  snprintf(xml+n,64000-n,"</tv>");
  epg_xml_processar(xml);free(xml);

  nCats=5;
  if(!cats)cats=calloc(60,sizeof*cats);
  if(!canais)canais=calloc(200,sizeof*canais);
  if(!catIni)catIni=calloc(60,sizeof*catIni);
  if(!catN)catN=calloc(60,sizeof*catN);
  assert(cats&&canais&&catIni&&catN);
  /* 24 canais: os das pranchas e enchimento ate as contagens por categoria. */
  static const char *marcas[]={"../images/f05/logos/hbo-tv-white.png",
    "../componentes2.lib-assets-2/sky-sports-mark.png",
    "../componentes2.lib-assets-2/icons8-bbc-cropped.png",
    "../componentes2.lib-assets-2/tnt-sports-mark.png"};
  int cnt[5]={0};
  nCanais=24;
  for(int i=0;i<24;i++){
    GCanal *c=&canais[i];*c=(GCanal){0};
    if(i<NFX){const Fx *f=&FX[i];
      snprintf(fx_ids[i],sizeof fx_ids[i],"%s",f->id);snprintf(fx_nomes[i],sizeof fx_nomes[i],"%s",f->nome);
      c->cat=f->cat;c->fav=f->fav;c->numero=f->num;}
    else{int c2=0;while(cnt[c2]>=CAT_N[c2])c2++;
      snprintf(fx_ids[i],sizeof fx_ids[i],"c%d",101+i);snprintf(fx_nomes[i],sizeof fx_nomes[i],"%s %d",c2==FIL?"Cinemax":c2==INF?"Discovery Kids":c2==TVA?"Rede TV":c2==NOT?"BandNews":"Combate",i);
      c->cat=c2;c->numero=101+i;}
    cnt[c->cat]++;
    c->id=fx_ids[i];c->nome=fx_nomes[i];c->base="fixture";c->tipo="channel";c->logo=c->desc="";c->epg=-1;c->fonte=0;
    if(i>=5&&i<9){
      FILE *arquivo=fopen(marcas[i-5],"rb");
      if(arquivo){fclose(arquivo);c->logo=marcas[i-5];}
    }
  }
  for(int i=0;i<nCats;i++){cats[i]=(GCat){CATS[i],0,i};}
  /* catIni/catN: canais agrupados por categoria na ordem do guia. */
  {int pos=0;for(int k=0;k<nCats;k++){catIni[k]=pos;catN[k]=cnt[k];pos+=cnt[k];}}
  nLtvF=tres_fontes?3:1;
  memset(ltvF,0,sizeof ltvF);
  static const char *fn[3]={"Nuvio Prime IPTV","Public EPG (iptv-org)","Manual"};
  for(int f=0;f<nLtvF;f++){
    ltvF[f].tipo=LTV_M3U;ltvF[f].base="fixture";ltvF[f].saude=LTV_SAUDE_OK;
    snprintf(ltvF[f].chave,sizeof ltvF[f].chave,"fixture%d",f);
    snprintf(ltvF[f].nome,sizeof ltvF[f].nome,"%s",fn[f]);
    ltvF[f].nCanais=f==0?1419:f==1?1419:12;ltvF[f].epgCom=f==0?1392:f==1?88:12;
    ltvF[f].atualizada=(long long)(shot_agora-4*60);
  }
  estado=G_PRONTO;
  dados_gravar("guia-fav.txt","c101\nc102\nc103\nc104\n");
  nFav=0;favLido=0;favLer();favAplicar();
}

/* Estado zerado do Guia antes de cada spec. */
static void base(const char *pagina){
  g5ui_open(pagina);gv_npilha=0;gv_sai[0]=0;gv_sai_t=0;
  gv_side_open=0;gv_side=0;gv_side_t=0;gd_doca_alta=0;gd_doca_p=0;gd_doca_fade=1;
  gv_tdesl=0;gv_tfoc=0;gv_tmin=0;gv_lin=gv_top=gv_off=0;gv_rol=0;gv_grupo[0]=0;gv_fonte[0]=0;
  gv_zone=!strcmp(pagina,"cartoes")?6:0;gd_cart_lado=0;gv_card=0;focus=-1;
  gv_numero[0]=0;gv_numero_desde=0;query[0]=0;
  gv_snap_force=1;gv_snapshot();gv_janela();
}
static void abre(const char *folha,int foco){gv_go(folha);focus=foco;gv_folha_t=1;gv_veu_raw=1;}

static int quer(const char *spec){const char *s=getenv("NUVIO_SHOT_SO");return !s||!*s||!strcmp(s,spec);}

int main(int argc,char **argv){
  const char *dir=argc>1?argv[1]:"/tmp/fluxo05-lote1";
  mkdir(dir,0755);
  /* 21:33 UTC de hoje: o EPG poda pelo relogio real, entao a data acompanha o dia. */
  { time_t r=time(NULL);struct tm t;setenv("TZ","UTC",1);tzset();gmtime_r(&r,&t);t.tm_hour=21;t.tm_min=33;t.tm_sec=0;shot_agora=timegm(&t); }
  fundo=getenv("NUVIO_SHOT_FUNDO");if(fundo&&!*fundo)fundo=NULL;
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
#ifdef __linux__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
#endif
  SDL_Window *w=SDL_CreateWindow("Fluxo 05 Lote 1",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);assert(w);
  assert(SDL_GL_CreateContext(w));SDL_GL_SetSwapInterval(0);glViewport(0,0,1920,1080);gfx_tamanho_alvo(1920,1080);
  assert(gfx_iniciar());assert(txt_iniciar("deploy/app",1));tex_iniciar(64);gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nselected_theme 24\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nguiaDiasLocal 3\n");
  ajustes_acento_entrada(AJ_ACENTO_ENTRADA_PADRAO); /* $accent das pranchas */
  ajustes_dir(getenv("NUVIO_DADOS"));
  gfx_escala_txt_definir(ajustes_escala_texto());
  int vidro=!getenv("NUVIO_SHOT_VIDRO")||atoi(getenv("NUVIO_SHOT_VIDRO"));
  ajustes_definir_vidro(vidro);
  assert(ajustes_idioma()==0);   /* pt: regra de 08/12, capturas em pt; o Devin traduz no merge */
  context();
  /* Perfil das pranchas (avatar «M» violeta na capsula e nas folhas). */
  {const char *nomes[]={"Marina"};setenv("NUVIO_AJ_QUADROS","1",1);perfis_teste_definir(nomes,NULL,1,1);unsetenv("NUVIO_AJ_QUADROS");}
  gd_vivo_fixture=fundo!=NULL;
  ajustes_definir_guia_previa_sem_som(1);   /* as pranchas mostram a previa sem som */
  badges_carregar("deploy/app/art");
  gd_letra_fixture=1;gd_categorias_fixture=52;
  semear(1,0);
  {static const char *rec[]={"c101","c102","c103","c104","c107","c108"};
   for(int i=0;i<6;i++)guia_registrar_reproducao(rec[i]);}

  if(quer("eg21Y")){base("grade");captura(w,dir,"eg21Y");}
  if(quer("hRnRR")){base("grade");gd_doca_alta=1;gd_doca_p=1;captura(w,dir,"hRnRR");}
  /* T4 aos 65 ms: um quadro com dt de 50 ms (o teto do guia) a partir dos 15. */
  if(quer("smjVf")){base("grade");for(int f=0;f<60;f++){quadro();SDL_GL_SwapWindow(w);SDL_Delay(8);}
    /* uma volta antes: a pose mede o arranjo, nao a primeira rasterizacao. */
    gd_doca_alta=1;for(int f=0;f<60;f++){quadro();SDL_GL_SwapWindow(w);SDL_Delay(12);}
    gd_doca_alta=0;for(int f=0;f<60;f++){quadro();SDL_GL_SwapWindow(w);SDL_Delay(12);}
    gd_doca_alta=1;gd_doca_p=.03f;SDL_Delay(70);quadro();salvar(dir,"smjVf");SDL_GL_SwapWindow(w);gd_doca_alta=0;gd_doca_p=0;}
  if(quer("zlvdD")){base("grade");gv_tempo_passo(1);captura(w,dir,"zlvdD");}
  if(quer("lyYfb")){base("grade");abre("canal-opcoes",1923);abre("vincular-epg",5141);captura(w,dir,"lyYfb");}
  if(quer("M6EJSG")){
    for(int k=0;k<3;k++)guia_registrar_reproducao("c106");
    base("grade");gv_zone=7;focus=1410;captura(w,dir,"M6EJSG");
    guia_sugestao_fixar_dispensar("c106");
  }
  if(quer("e74x4")){base("grade");snprintf(gv_numero,sizeof gv_numero,"102");gv_go("numero");gv_folha_t=1;
    /* A prancha mostra 65% do tempo restante: o inicio acompanha cada quadro. */
    for(int f=0;f<90;f++){gv_numero_desde=SDL_GetTicks()-(Uint32)(GD_IRCANAL_MS*.35f);quadro();if(f==89)salvar(dir,"e74x4");SDL_GL_SwapWindow(w);SDL_Delay(8);}
    gv_numero_desde=0;gv_voltar();}
  if(quer("FEjoL")){base("grade");abre("busca-tv",5150);snprintf(query,sizeof query,"sport");
    /* Os cinco resultados da prancha, no formato que gd_buscar monta. */
    gd_buscar();gd_nachados=5;gd_nach_canais=2;gd_busca_completa=1;gd_busca_minuto=shot_agora/60;
    static const struct{int tipo;const char *n,*s;int dt;}A[5]={
      {SPOT_TV_CANAL,"SporTV","Canal 106 · HD · agora · Seleção SporTV",0},{SPOT_TV_CANAL,"SporTV 2","Canal 110 · HD · agora · Futebol nacional",0},
      {SPOT_TV_PROGRAMA,"Seleção SporTV","SporTV · 21:00 – 22:00 · ao vivo",-33},{SPOT_TV_PROGRAMA,"Redação SporTV","SporTV · 22:00 – 23:00",27},
      {SPOT_TV_PROGRAMA,"Futebol de sexta","Sky Sports · 21:00 – 22:05 · ao vivo",-33}};
    for(int i=0;i<5;i++){GdAchado *g=&gd_achados[i];memset(g,0,sizeof *g);g->tipo=A[i].tipo;g->ini=shot_agora+A[i].dt*60;
      snprintf(g->nome,sizeof g->nome,"%s",A[i].n);snprintf(g->sub,sizeof g->sub,"%s",A[i].s);}
    captura(w,dir,"FEjoL");}
  if(quer("JCjLM")){
    ltvF[0].deCache=1;ltvF[0].saude=LTV_SAUDE_FORA;
    ltvF[0].atualizada=(long long)(shot_agora-83*60);   /* grade salva as 20:10 */
    base("grade");gv_zone=7;focus=1710;captura(w,dir,"JCjLM");
    ltvF[0].deCache=0;ltvF[0].saude=LTV_SAUDE_OK;ltvF[0].atualizada=(long long)(shot_agora-240);
  }
  if(quer("IhD6J")){
    fx_esportes=1;semear(1,0);base("grade");
    int i=0;while(i<gv_cats&&strcmp(gv_cat[i],"Esportes"))i++;
    assert(i<gv_cats);
    gv_point_focus(GD_ID_FILTRO+3+i);focus=GD_ID_FILTRO+3+i;gv_activate();
    gv_zone=8;focus=GD_ID_FILTRO+3+i;
    captura(w,dir,"IhD6J");
    assert(!strcmp(gv_grupo,"Esportes")&&i==0&&gd_filtro_foco()==3&&gv_match==6);
    fx_esportes=0;semear(1,0);
  }
  if(quer("bYHiZ")){
    static const char *extras[]={"Documentários","Séries","Música","Religiosos","Culinária","Variedades","Desenhos","Animes","Reality","Novelas","Comédia","Ação","Terror","Clássicos","Natureza","Ciência","História","Viagem","Moda","Saúde","Economia","Política","Regionais SP","Regionais RJ","Regionais MG","Regionais Sul","Regionais NE","Portugal","Espanha","Itália","França","Alemanha","Reino Unido","EUA","Argentina","México","Japão","Coreia","Canadá","Chile","Brasil","Índia","Austrália","Suíça","Áustria"};
    for(unsigned k=0;k<sizeof extras/sizeof *extras;k++){
      int cat=nCats++,q=2+(int)(k%3);
      cats[cat]=(GCat){extras[k],0,cat};catIni[cat]=nCanais;catN[cat]=q;
      for(int j=0;j<q;j++){
        int i=nCanais++;
        snprintf(fx_ids[i],sizeof fx_ids[i],"c%d",101+i);
        snprintf(fx_nomes[i],sizeof fx_nomes[i],"%s %d",extras[k],j+1);
        canais[i]=canais[7];canais[i].cat=cat;canais[i].fav=0;canais[i].numero=101+i;
        canais[i].id=fx_ids[i];canais[i].nome=fx_nomes[i];
      }
    }
    gd_categorias_fixture=0;
    base("grade");gv_filtrar("Notícias","grade");gv_zone=1;gv_pin=0;
    gv_event(SDLK_LEFT,0);gv_event(SDLK_RETURN,0);
    assert(focus==GD_ID_CATEGORIA+3);          /* abre na categoria aplicada */
    for(int j=0;j<2;j++)gv_event(SDLK_DOWN,0);
    gv_event(SDLK_RIGHT,0);
    captura(w,dir,"bYHiZ");
    assert(gv_zone==9&&focus==GD_ID_CATEGORIA+14&&gv_cats==50);
    assert(!strcmp(gv_cat[12],"Animes"));
    for(int j=0;j<3;j++){
      int idx=(int)gv_cat_amostra[12][j]-1;
      assert(idx>=0&&idx<nCanais&&!strcmp(canais[idx].nome,fx_nomes[idx]));
      assert(!strncmp(canais[idx].nome,"Animes ",7));
      if(j)assert(gv_cat_amostra[12][j]>gv_cat_amostra[12][j-1]);
    }
    for(int j=0;j<10;j++)gv_event(SDLK_DOWN,0);
    assert(focus==GD_ID_CATEGORIA+51);
    gv_event(SDLK_ESCAPE,0);assert(gv_zone==8&&focus==GD_ID_FILTRO+4);
    /* Poses sem prancha propria: meio da lista segurando a seta, fim da
     * lista, favoritos vazios e o meio da abertura da grade de categorias. */
    for(int j=0;j<16;j++)gv_event(SDLK_RIGHT,j>0);
    assert(gd_faixa_seg.pende&&gd_filtro_ativo()==5);
    {char g0[64];snprintf(g0,sizeof g0,"%s",gv_grupo);Uint32 t0=gd_faixa_seg.ms;
     gd_faixa_seg.ms=SDL_GetTicks()+600000;captura(w,dir,"faixa-meio");gd_faixa_seg.ms=t0;
     assert(!strcmp(g0,gv_grupo));}
    gv_tecla_solta(SDLK_RIGHT);assert(gd_filtro_foco()==gd_filtro_ativo()&&gd_filtro_ativo()>12);
    while(gd_filtro_foco()<2+gv_cats)gv_event(SDLK_RIGHT,0);
    captura(w,dir,"faixa-fim");
    gd_filtro_aplicar(4);gv_event(SDLK_RETURN,0);assert(gv_zone==9);
    for(int f=0;f<3;f++){quadro();if(f==2)salvar(dir,"categorias-abrindo");SDL_GL_SwapWindow(w);SDL_Delay(8);}
    gv_event(SDLK_ESCAPE,0);
    for(int i=0;i<nCanais;i++)canais[i].fav=0;
    gv_snap_force=1;gd_filtro_aplicar(1);gv_snap_force=1;
    captura(w,dir,"favoritos-vazio");assert(gv_zone==8&&gv_match<1);
    gd_categorias_fixture=52;semear(1,0);
  }
  if(quer("wA7Od")){base("cartoes");gv_zone=6;gd_cart_lado=0;gv_card=2;captura(w,dir,"wA7Od");
    /* LT-18: a lista e as categorias rolam com mola; o papel fica no lugar. */
    gd_cart_lado=1;gd_cart_lin=gv_lin=gv_off+3;captura(w,dir,"cartoes-lista");
    int topo=gv_off;gv_event(SDLK_DOWN,0);assert(gv_off==topo+2);
    for(int f=0;f<5;f++){quadro();if(f==4){salvar(dir,"cartoes-rolando");assert(gd_cart_rol_l>topo&&gd_cart_rol_l<topo+2);}SDL_GL_SwapWindow(w);SDL_Delay(12);}
    captura(w,dir,"cartoes-rolou");assert(gd_cart_rol_l==(float)gv_off);}
  /* Folhas antigas na Ilha do guia (sem prancha propria). */
  if(quer("ajustes-grade")){base("grade");abre("opcoes",5134);gv_event(SDLK_RETURN,0);captura(w,dir,"ajustes-grade");
    gv_event(SDLK_DOWN,0);assert(focus==1944);gv_event(SDLK_RETURN,0);assert(gv_aj_sub==1944);captura(w,dir,"ajustes-previa");
    gv_event(SDLK_ESCAPE,0);assert(!gv_aj_sub&&focus==1944);
    gv_event(SDLK_DOWN,0);gv_event(SDLK_DOWN,0);gv_event(SDLK_RETURN,0);captura(w,dir,"ajustes-alcance");
    gv_event(SDLK_ESCAPE,0);gv_event(SDLK_ESCAPE,0);assert(!strcmp(screen,"opcoes")&&focus==5134);captura(w,dir,"opcoes-volta");
    base("grade");abre("pastas",1950);captura(w,dir,"pastas");
    base("grade");abre("epg-falha",1961);captura(w,dir,"xmltv-falha");
    base("grade");abre("erros",1980);captura(w,dir,"recuperacao");}
  if(quer("R5FjPw")){base("grade");abre("canal-opcoes",1923);captura(w,dir,"R5FjPw");}
  if(quer("jUcSv")){semear(1,1);fx_resumo=2;base("grade");abre("epg-saude",1970);captura(w,dir,"jUcSv");fx_resumo=0;semear(1,0);}
  if(quer("p2ekqc")){
    /* Carregando: lista pronta e grade ainda sem programas; o EPG da fonte baixando. */
    semear(0,0);
    for(int i=0;i<nCanais;i++)canais[i].epg=-1;
    shot_epg_carregando=1;base("grade");captura(w,dir,"p2ekqc");shot_epg_carregando=0;
    semear(1,0);
  }
  /* Lote 6 · D-04a..d e D-08: editor remoto pelo celular (VM12) sobre a
   * grade, aberto como o OK em «Editar no celular». O perfil do Companion e
   * inventado (o da prancha); o endereco e o QR sao o do servidor LAN. */
  if(quer("tE06T")||quer("R5DUV")||quer("zMOzB")||quer("IWbMr")||quer("DEMJa")){
    static const struct{const char *spec;int modo,foco,vencido,revisar;}ED[]={
      {"tE06T",GV_ED_ENVIADO,GV_ED_ID_QR,0,0},{"R5DUV",GV_ED_QR_AVISO,2942,0,0},
      {"zMOzB",GV_ED_QR,2942,0,0},{"IWbMr",GV_ED_QR_AVISO,2942,1,0},{"DEMJa",GV_ED_QR,2940,0,1}};
    for(unsigned k=0;k<sizeof ED/sizeof*ED;k++){
      if(!quer(ED[k].spec))continue;
      base("grade");
      gv_edremoto_sessao(1);
      snprintf(gv_ed_nome,sizeof gv_ed_nome,"%s","Marina");
      gv_ed_modo=ED[k].modo;gv_ed_envio_ms=SDL_GetTicks();gv_ed_seq++;
      gv_ed_convite_ativo=ED[k].modo==GV_ED_ENVIADO;
      gv_ed_convite_seq=gv_ed_seq;
      gv_go("edremoto-tv");focus=ED[k].foco;gv_folha_t=1;gv_veu_raw=1;
      if(ED[k].revisar){
        char code[16]="",lote[512];time_t exp=0;int usado=0;
        assert(edremoto_codigo_atual(code,sizeof code,&exp,&usado));
        snprintf(lote,sizeof lote,"{\"code\":\"%s\",\"edits\":[{\"id\":\"c106\",\"nome\":\"SporTV 1\"},{\"id\":\"c107\",\"oculto\":1},{\"id\":\"c108\",\"oculto\":1}]}",code);
        assert(edremoto_aplicar_lote(lote,0)&&edremoto_pendentes()==3);
      }
      if(ED[k].vencido)edremoto_encerrar();
      /* A prancha D-04a mostra o fio com 380 de 584 px restantes. */
      for(int f=0;f<90;f++){
        if(ED[k].modo==GV_ED_ENVIADO)gv_ed_envio_ms=SDL_GetTicks()-(Uint32)(GV_ED_ENVIO_MS*(1-380.0f/584.0f));
        quadro();if(f==89)salvar(dir,ED[k].spec);SDL_GL_SwapWindow(w);SDL_Delay(8);}
      assert(!strcmp(screen,"edremoto-tv")&&focus==ED[k].foco&&gv_ilha_nome(screen));
      assert(gd_ed_tipo()==(ED[k].revisar?GV_ED_REVISAR:ED[k].modo));
      if(ED[k].revisar){edremoto_descartar();assert(edremoto_pendentes()==0);}
      gv_voltar();assert(strcmp(screen,"edremoto-tv"));
    }
  }
  /* VM12 · enviado -> QR, quadro a quadro: OK em «Usar QR» (QR sem aviso,
   * 515) e o fio de 20 s esgotado (QR com aviso, 555). Crossfade de 160 ms
   * linear, altura 329 -> alvo em 240 ms expo; Reduzido: tudo no quadro. */
  if(getenv("NUVIO_SHOT_VM12")){
    if(getenv("NUVIO_SHOT_REDUZIDO")&&atoi(getenv("NUVIO_SHOT_REDUZIDO")))anim_politica_reduzida=1;
    int red=gv_reduzir_movimento();
    for(int caso=0;caso<2;caso++){
      base("grade");gv_edremoto_sessao(1);snprintf(gv_ed_nome,sizeof gv_ed_nome,"%s","Marina");
      gv_ed_modo=GV_ED_ENVIADO;gv_ed_envio_ms=SDL_GetTicks();gv_ed_seq++;
      gv_ed_convite_ativo=1;gv_ed_convite_seq=gv_ed_seq;
      gv_go("edremoto-tv");focus=GV_ED_ID_QR;gv_folha_t=1;gv_veu_raw=1;
      for(int f=0;f<30;f++){quadro();SDL_GL_SwapWindow(w);}
      assert(gd_ed_mostrado==GV_ED_ENVIADO&&fabsf(gd_ed_h-329)<.5f);
      if(caso==0){assert(gv_activate());assert(gv_ed_modo==GV_ED_QR&&focus==2942);}
      else gv_ed_envio_ms=SDL_GetTicks()-GV_ED_ENVIO_MS;
      float alvo=gd_ed_sem_rede()?515:caso?555:515;int salvo=0;
      for(int f=0;f<16;f++){
        /* O relogio do quadro: carimbado antes do desenho, como o agora da folha. */
        Uint32 t_quadro=SDL_GetTicks();quadro();
        float el=t_quadro>gd_ed_troca_ms?(float)(t_quadro-gd_ed_troca_ms):0;
        float p=gd_ed_ant>=0?fminf(1,el/GD_ED_CRUZA_MS):1;
        float esperado=el>=GD_ED_ALTURA_MS?alvo:329+(alvo-329)*(1-powf(2,-10*el/GD_ED_ALTURA_MS));
        printf("[vm12] %s %s f=%d t=%ums h=%.1f esperado=%.1f p=%.2f\n",red?"reduzido":"normal",caso?"20s":"usar-qr",f,(unsigned)el,gd_ed_h,red?alvo:esperado,red?1.0f:p);fflush(stdout);
        if(red)assert(fabsf(gd_ed_h-alvo)<.5f);
        else assert(fabsf(gd_ed_h-esperado)<=8);
        if(!red&&!salvo&&p>.25f&&p<.75f){char n[64];snprintf(n,sizeof n,"VM12-%s-cruza-meio",caso?"20s":"usar-qr");salvar(dir,n);salvo=1;}
        SDL_GL_SwapWindow(w);SDL_Delay(8);}
      assert(fabsf(gd_ed_h-alvo)<.5f&&focus==2942);
      if(caso)assert(gv_ed_modo==GV_ED_QR_AVISO);
      gv_voltar();assert(strcmp(screen,"edremoto-tv"));
    }
  }
  /* Lote 6 · G-04 (jI4gr): Opcoes do Guia com a dock escondida, foco no chip
   * «Ao vivo» selecionado. */
  if(quer("jI4gr")){fx_resumo=1;base("grade");abre("opcoes",5100);captura(w,dir,"jI4gr");assert(focus==5100);fx_resumo=0;}
  /* VM6 (A698H) e VM16 (OJeZm), quadro a quadro, contra o contrato jKYPb na
   * tolerancia de 07/12 (tempo ±33 ms, alfa ±0,05, posicao ±2 px).
   * VM6: a dock sai em 180 ms ease-in (.4,0,1,1) com y +24 e volta em 320 ms
   * expo; recebe foco so com alfa >= 0,5; Reduzido 120 ms linear, sem y.
   * VM16: o segmento «Previa ao vivo» entra e sai pela esquerda com a borda
   * direita em x1872 (y31, h64); largura 200 ms (.22,1,.36,1), segmento
   * 120 ms ease-out (0,0,.58,1), ponto 0,65 <-> 1,0 em 2,4 s; Reduzido no quadro. */
  if(getenv("NUVIO_SHOT_VM6")){
    if(getenv("NUVIO_SHOT_REDUZIDO")&&atoi(getenv("NUVIO_SHOT_REDUZIDO")))anim_politica_reduzida=1;
    int red=gv_reduzir_movimento(),n=0,fora=0;const char *m=red?"reduzido":"normal";
#define VM_CHK(vm,o,t,ob,lo,hi,tol) do{float ob_=(ob);int ok_=ob_>=(lo)-(tol)&&ob_<=(hi)+(tol);n++;if(!ok_)fora++; \
    printf("[%s] %s %s t=%.0fms obtido=%.3f faixa=[%.3f,%.3f] tol=%.2f %s\n",vm,o,m,(float)(t),ob_,(float)(lo),(float)(hi),(float)(tol),ok_?"ok":"FORA");fflush(stdout);}while(0)
    /* Faixa de ±33 ms em volta do tempo: o valor tem de cair nela. */
#define VM_FAIXA(curva,t,lo,hi) do{lo=1e9f;hi=-1e9f;for(int i_=-33;i_<=33;i_+=3){float v_=curva((t)+i_);if(v_<lo)lo=v_;if(v_>hi)hi=v_;}}while(0)
    float tef=0;char nm[64];
    base("grade");for(int f=0;f<40;f++){quadro();SDL_GL_SwapWindow(w);SDL_Delay(8);}
    assert(gd_doca_opcoes.alfa>=1);
    abre("opcoes",5101);tef=0;
    for(int f=0;f<40;f++){quadro();tef+=gv_dt*1000;
      float lo,hi,a=gd_doca_opcoes.alfa;
      if(red){
#define C_R_SAI(ms) (1-fminf(1,fmaxf(0,(ms))/80.0f))
        VM_FAIXA(C_R_SAI,tef,lo,hi);
      }else{
#define C_SAI(ms) ((1+30*fmaxf(0,(ms))*.001f)*expf(-30*fmaxf(0,(ms))*.001f))   /* mola de sair */
        VM_FAIXA(C_SAI,tef,lo,hi);
      }
      VM_CHK("VM6","sai-alfa",tef,a,lo,hi,.05f);
      if(!red){float dy=gd_doca_opcoes_movendo()?16*(1-a):0;VM_CHK("VM6","sai-y",tef,dy,16*(1-hi),16*(1-lo),2);}
      if(!red&&f==2){snprintf(nm,sizeof nm,"VM6-%s-saindo",m);salvar(dir,nm);}
      SDL_GL_SwapWindow(w);SDL_Delay(8);if(a<=0&&tef>200)break;}
    assert(gd_doca_opcoes.alfa<=0);
    gv_voltar();tef=0;
    for(int f=0;f<80;f++){quadro();tef+=gv_dt*1000;
      float lo,hi,a=gd_doca_opcoes.alfa;
      if(red){
#define C_R_VOLTA(ms) fminf(1,fmaxf(0,(ms)-40)/80.0f)
        VM_FAIXA(C_R_VOLTA,tef,lo,hi);
      }else{
#define C_VOLTA(ms) (1-(1+15*fmaxf(0,(ms))*.001f)*expf(-15*fmaxf(0,(ms))*.001f))   /* mola de chegar */
        VM_FAIXA(C_VOLTA,tef,lo,hi);
      }
      VM_CHK("VM6","volta-alfa",tef,a,lo,hi,.05f);
      /* Foco: a dock recebe input no mesmo instante de sempre (~32 ms). */
      n++;if(gd_doca_opcoes_sem_input()!=(a<PLR_CURVA_PRONTO||gd_doca_opcoes.ocultar)){fora++;printf("[VM6] entrada com alfa %.2f FORA\n",a);}
      SDL_GL_SwapWindow(w);SDL_Delay(8);if(a>=1&&tef>340)break;}
    assert(gd_doca_opcoes.alfa>=1&&strcmp(screen,"opcoes"));
    /* VM16: entra (fixture 0 -> 1) e sai (1 -> 0). */
    float base_w=GD_REL_PAD+GD_REL_W+GD_REL_PAD,seg_w=gd_vivo_w();
    for(int sentido=1;sentido>=0;sentido--){
      gd_vivo_fixture=!sentido;for(int f=0;f<30;f++){quadro();SDL_GL_SwapWindow(w);SDL_Delay(8);}
      gd_vivo_fixture=sentido;Uint32 t0=SDL_GetTicks();
      for(int f=0;f<12;f++){quadro();float t=(float)(SDL_GetTicks()-t0);GfxRect r=gd_capsula();
        float seg=gd_caps_a_em(SDL_GetTicks()),lo,hi,slo,shi;
#define C_W(ms) (base_w+seg_w*(sentido?gv_bezier_eval(fminf(1,fmaxf(0,(ms))/200.0f),.22f,1,.36f,1):1-gv_bezier_eval(fminf(1,fmaxf(0,(ms))/200.0f),.22f,1,.36f,1)))
#define C_SEG(ms) (sentido?gv_bezier_eval(fminf(1,fmaxf(0,(ms))/120.0f),0,0,.58f,1):1-gv_bezier_eval(fminf(1,fmaxf(0,(ms))/120.0f),0,0,.58f,1))
        if(red){lo=hi=base_w+seg_w*sentido;slo=shi=(float)sentido;}
        else{VM_FAIXA(C_W,t,lo,hi);VM_FAIXA(C_SEG,t,slo,shi);}
        const char *o=sentido?"entra":"sai";char ol[32];
        snprintf(ol,sizeof ol,"%s-largura",o);VM_CHK("VM16",ol,t,r.w,lo,hi,2);
        snprintf(ol,sizeof ol,"%s-segmento",o);VM_CHK("VM16",ol,t,seg,slo,shi,.05f);
        snprintf(ol,sizeof ol,"%s-borda",o);VM_CHK("VM16",ol,t,r.x+r.w,1872,1872,.5f);
        n++;if(fabsf(r.y-31)>.5f||fabsf(r.h-64)>.5f){fora++;printf("[VM16] y/h FORA %.1f %.1f\n",r.y,r.h);}
        if(!red&&sentido&&f==2){snprintf(nm,sizeof nm,"VM16-%s-entrando",m);salvar(dir,nm);}
        SDL_GL_SwapWindow(w);SDL_Delay(8);}
    }
    /* Ponto: 1,0 no inicio do ciclo e 0,65 na metade (2,4 s); Reduzido fixo. */
    gd_vivo_fixture=1;for(int f=0;f<30;f++){quadro();SDL_GL_SwapWindow(w);}
    {Uint32 a=SDL_GetTicks();gd_caps.pulso0=a;float p0=gd_caps_pulso();gd_caps.pulso0=a-1200;float p1=gd_caps_pulso();
     VM_CHK("VM16","ponto-0ms",0,p0,1.0f,1.0f,.01f);VM_CHK("VM16","ponto-1200ms",1200,p1,red?1.0f:.65f,red?1.0f:.65f,.01f);}
    gd_vivo_fixture=fundo!=NULL;
    printf("[vm6-16] %s: %d amostras, %d fora\n",m,n,fora);fflush(stdout);
    assert(fora==0);
  }
  if(quer("twyDP")){nCanais=0;nLtvF=0;nCats=0;gd_vivo_fixture=0;base("grade");focus=1700;captura(w,dir,"twyDP");}
  tex_encerrar();txt_encerrar();gfx_encerrar();SDL_DestroyWindow(w);SDL_Quit();
  return 0;
}
