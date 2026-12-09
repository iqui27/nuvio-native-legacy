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
#include "../src/guiav5ui.c"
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
  printf("[shot] %s\n",path);fflush(stdout);
}
/* Assenta molas e entradas em tempo real (90 quadros, ~1,4 s). */
static void captura(SDL_Window *w,const char *dir,const char *nome){
  for(int f=0;f<90;f++){quadro();if(f==89)salvar(dir,nome);SDL_GL_SwapWindow(w);SDL_Delay(8);}
}

/* --- fixture da prancha ---------------------------------------------------- */
typedef struct{const char *id,*nome;int cat,fav,num;const char *p[3];}Fx;
static const Fx FX[]={
  {"c101","HBO HD 4K",0,1,101,{"The Last of Us","Dune: Prophecy","The Batman"}},
  {"c102","Sky Sports HD",1,1,102,{"Friday football","Post-match","F1 Paddock live"}},
  {"c103","BBC One HD",2,1,103,{"Severance","BBC News at Ten","The Graham Norton Show"}},
  {"c104","TNT Sports HD",1,1,104,{"Champions League tonight","Rugby Premiership","Boxing night live"}},
  {"c105","Globo HD",4,0,105,{"Jornal Nacional","Novela das nove","Futebol na Globo"}},
  {"c106","SporTV HD",1,0,106,{"Seleção SporTV","Redação SporTV","Troca de Passes"}},
  {"c107","CNN Brasil HD",2,0,107,{"CNN Prime Time","Jornal da CNN","CNN Noite"}},
  {"c108","Record HD",4,0,108,{"Jornal da Record","Reality ao vivo","Câmera Record"}},
};
static const char *CATS[]={"Sports","News","Movies","Kids","Free-to-air"};
static int CAT_N[]={6,4,5,3,6};
static int fx_n;
static char fx_ids[24][16],fx_nomes[24][40];

static void semear(int com_epg,int tres_fontes){
  /* Grade 21:00-22:05-23:00-00:00 (UTC), mais canais EPG para as sugestoes. */
  time_t h=shot_agora-shot_agora%3600;
  char *xml=malloc(64000),a[24],b[24];size_t n=0;assert(xml);
  n+=(size_t)snprintf(xml+n,64000-n,"<?xml version=\"1.0\"?><tv>");
  static const char *extra[]={"HBO","HBO 2"};
  for(unsigned k=0;k<sizeof FX/sizeof*FX;k++)
    n+=(size_t)snprintf(xml+n,64000-n,"<channel id=\"%s\"><display-name>%s</display-name></channel>",FX[k].nome,FX[k].nome);
  for(unsigned k=0;k<2;k++)
    n+=(size_t)snprintf(xml+n,64000-n,"<channel id=\"%s.us\"><display-name>%s</display-name></channel>",extra[k],extra[k]);
  if(com_epg){
    const int ini[4]={0,65,120,180};
    for(unsigned k=0;k<sizeof FX/sizeof*FX;k++)for(int j=0;j<3;j++){
      xtv2(a,h+(time_t)ini[j]*60);xtv2(b,h+(time_t)ini[j+1]*60);
      n+=(size_t)snprintf(xml+n,64000-n,"<programme channel=\"%s\" start=\"%s\" stop=\"%s\"><title>%s</title></programme>",FX[k].nome,a,b,FX[k].p[j]);
    }
  }
  snprintf(xml+n,64000-n,"</tv>");
  epg_xml_processar(xml);free(xml);

  nCats=5;
  if(!cats)cats=calloc(8,sizeof*cats);
  if(!canais)canais=calloc(32,sizeof*canais);
  if(!catIni)catIni=calloc(8,sizeof*catIni);
  if(!catN)catN=calloc(8,sizeof*catN);
  assert(cats&&canais&&catIni&&catN);
  /* 24 canais: os 8 da prancha e 16 de enchimento, nas 5 categorias. */
  int porCat[5]={0};fx_n=0;
  for(unsigned k=0;k<sizeof FX/sizeof*FX;k++)porCat[FX[k].cat]++;
  for(int k=(int)(sizeof FX/sizeof*FX);k<24;k++){
    int c=0;while(porCat[c]>=CAT_N[c])c++;porCat[c]++;
  }
  memset(porCat,0,sizeof porCat);
  int ordem[24];int m=0;
  for(unsigned k=0;k<sizeof FX/sizeof*FX;k++)ordem[m++]=(int)k;
  for(int k=m;k<24;k++)ordem[k]=-1-k;
  nCanais=24;
  for(int i=0;i<24;i++){
    GCanal *c=&canais[i];*c=(GCanal){0};
    if(ordem[i]>=0){const Fx *f=&FX[ordem[i]];
      snprintf(fx_ids[i],sizeof fx_ids[i],"%s",f->id);snprintf(fx_nomes[i],sizeof fx_nomes[i],"%s",f->nome);
      c->cat=f->cat;c->fav=f->fav;c->numero=f->num;}
    else{int c2=0;int cnt[5]={0};for(int k=0;k<i;k++)cnt[canais[k].cat]++;
      while(cnt[c2]>=CAT_N[c2])c2++;
      snprintf(fx_ids[i],sizeof fx_ids[i],"c%d",101+i);snprintf(fx_nomes[i],sizeof fx_nomes[i],"Channel %d HD",101+i);
      c->cat=c2;c->numero=101+i;}
    c->id=fx_ids[i];c->nome=fx_nomes[i];c->base="fixture";c->tipo="channel";c->logo=c->desc="";c->epg=-1;c->fonte=0;
  }
  for(int i=0;i<nCats;i++){cats[i]=(GCat){CATS[i],0,i};}
  /* catIni/catN: canais agrupados por categoria na ordem do guia. */
  {int pos=0;for(int k=0;k<nCats;k++){catIni[k]=pos;int cnt=0;for(int i=0;i<24;i++)if(canais[i].cat==k)cnt++;catN[k]=cnt;pos+=cnt;}}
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
  dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nliveGuideDaysLocal 3\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  gfx_escala_txt_definir(ajustes_escala_texto());
  int vidro=!getenv("NUVIO_SHOT_VIDRO")||atoi(getenv("NUVIO_SHOT_VIDRO"));
  ajustes_definir_vidro(vidro);
  assert(ajustes_idioma()==0);   /* pt: regra de 08/12, capturas em pt; o Devin traduz no merge */
  context();
  gd_vivo_fixture=fundo!=NULL;
  ajustes_definir_guia_previa_sem_som(1);   /* as pranchas mostram a previa sem som */
  semear(1,0);

  if(quer("eg21Y")){base("grade");captura(w,dir,"eg21Y");}
  if(quer("hRnRR")){base("grade");gd_doca_alta=1;gd_doca_p=1;captura(w,dir,"hRnRR");}
  if(quer("zlvdD")){base("grade");gv_tempo_passo(1);captura(w,dir,"zlvdD");}
  if(quer("v9dWog")){base("grade");abre("opcoes",5100);captura(w,dir,"v9dWog");}
  if(quer("vcOsl")){base("grade");abre("canal-opcoes",1923);abre("vincular-epg",5141);captura(w,dir,"vcOsl");}
  if(quer("M6EJSG")){
    for(int k=0;k<3;k++)guia_registrar_reproducao("c106");
    base("grade");gv_zone=7;focus=1410;captura(w,dir,"M6EJSG");
    guia_sugestao_fixar_dispensar("c106");
  }
  if(quer("JWJ5Q")){base("grade");snprintf(gv_numero,sizeof gv_numero,"102");gv_go("numero");gv_folha_t=1;
    /* A prancha mostra 65% do tempo restante: o inicio acompanha cada quadro. */
    for(int f=0;f<90;f++){gv_numero_desde=SDL_GetTicks()-(Uint32)(GD_IRCANAL_MS*.35f);quadro();if(f==89)salvar(dir,"JWJ5Q");SDL_GL_SwapWindow(w);SDL_Delay(8);}
    gv_numero_desde=0;gv_voltar();}
  if(quer("q6vwLw")){base("grade");abre("busca-tv",5150);snprintf(query,sizeof query,"sport");gd_achou_q[0]=1;captura(w,dir,"q6vwLw");}
  if(quer("JCjLM")){
    ltvF[0].deCache=1;ltvF[0].saude=LTV_SAUDE_FORA;
    ltvF[0].atualizada=(long long)(shot_agora-83*60);   /* grade salva as 20:10 */
    base("grade");gv_zone=7;focus=1710;captura(w,dir,"JCjLM");
    ltvF[0].deCache=0;ltvF[0].saude=LTV_SAUDE_OK;ltvF[0].atualizada=(long long)(shot_agora-240);
  }
  if(quer("jOl99")){base("grade");gv_side_enter();gv_sb=6;captura(w,dir,"jOl99");}
  if(quer("wA7Od")){base("cartoes");gv_zone=6;gd_cart_lado=0;gv_card=2;captura(w,dir,"wA7Od");}
  if(quer("z4DxSp")){base("grade");abre("canal-opcoes",1923);captura(w,dir,"z4DxSp");}
  if(quer("J9EphP")){semear(1,1);base("grade");abre("epg-saude",1970);captura(w,dir,"J9EphP");semear(1,0);}
  if(quer("p2ekqc")){
    /* Carregando: lista pronta e grade ainda sem programas; o EPG da fonte baixando. */
    semear(0,0);
    for(int i=0;i<nCanais;i++)canais[i].epg=-1;
    shot_epg_carregando=1;base("grade");captura(w,dir,"p2ekqc");shot_epg_carregando=0;
  }
  if(quer("twyDP")){nCanais=0;nLtvF=0;nCats=0;gd_vivo_fixture=0;base("grade");focus=1700;captura(w,dir,"twyDP");}
  tex_encerrar();txt_encerrar();gfx_encerrar();SDL_DestroyWindow(w);SDL_Quit();
  return 0;
}
