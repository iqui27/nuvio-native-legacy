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
  /* Escalas efetivas separadas (regra da coordenacao 13/12): UI e Texto. */
  printf("[shot] %s escala_ui=%.3f escala_texto=%.3f\n",path,gfx_escala_ui_base(),gfx_escala_txt());fflush(stdout);
}
/* Assenta molas e entradas em tempo real (90 quadros, ~1,4 s). */
static void captura(SDL_Window *w,const char *dir,const char *nome){
  for(int f=0;f<90;f++){if(f==89)gd_caps.pulso0=SDL_GetTicks();   /* ponto da VM16 no pico (1,0) */
    quadro();if(f==89)salvar(dir,nome);SDL_GL_SwapWindow(w);SDL_Delay(8);}
}

/* --- fixture da prancha ---------------------------------------------------- */
typedef struct{const char *id,*nome;int cat,fav,num;const char *p[3];}Fx;
static const Fx FX[]={
  {"c101","HBO HD 4K",0,1,101,{"The Last of Us","Dune: Prophecy","The Batman"}},
  {"c102","Sky Sports HD",1,1,102,{"Everton × Sevilla FC","Pós-jogo ao vivo","F1 Paddock live"}},
  {"c103","BBC One HD",2,1,103,{"Severance","BBC News at Ten","The Graham Norton Show"}},
  {"c104","TNT Sports HD",1,1,104,{"Champions League tonight","Rugby Premiership","Boxing night live"}},
  {"c105","Globo HD",4,0,105,{"Jornal Nacional","Novela das nove","Futebol na Globo"}},
  {"c106","SporTV HD",1,0,106,{"Seleção SporTV","Redação SporTV","Troca de Passes"}},
  {"c107","CNN Brasil HD",2,0,107,{"CNN Prime Time","Jornal da CNN","CNN Noite"}},
  {"c108","Record HD",4,0,108,{"Jornal da Record","Reality ao vivo","Câmera Record"}},
  {"c109","ESPN",1,0,109,{"NBA · Lakers vs Warriors","SportsCenter","UFC ao vivo"}},
};
static const char *CATS[]={"Filmes","Esportes","Notícias","Infantil","TV Aberta"};
static int CAT_N[]={5,6,4,3,6};
static int fx_n;
static char fx_ids[160][16],fx_nomes[160][40];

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
  if(!cats)cats=calloc(52,sizeof*cats);
  if(!canais)canais=calloc(160,sizeof*canais);
  if(!catIni)catIni=calloc(52,sizeof*catIni);
  if(!catN)catN=calloc(52,sizeof*catN);
  assert(cats&&canais&&catIni&&catN);
  /* 24 canais: os 9 da prancha e 15 de enchimento, nas 5 categorias. */
  int porCat[5]={0};fx_n=0;
  for(unsigned k=0;k<sizeof FX/sizeof*FX;k++)porCat[FX[k].cat]++;
  for(int k=(int)(sizeof FX/sizeof*FX);k<24;k++){
    int c=0;while(porCat[c]>=CAT_N[c])c++;porCat[c]++;
  }
  memset(porCat,0,sizeof porCat);
  int ordem[24];int m=0;
  for(unsigned k=0;k<sizeof FX/sizeof*FX;k++)ordem[m++]=(int)k;
  for(int k=m;k<24;k++)ordem[k]=-1-k;
  static const char *marcas[]={"../images/f05/logos/hbo-tv-white.png",
    "../componentes2.lib-assets-2/sky-sports-mark.png",
    "../componentes2.lib-assets-2/icons8-bbc-cropped.png",
    "../componentes2.lib-assets-2/tnt-sports-mark.png"};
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
    if(i<(int)(sizeof marcas/sizeof *marcas)){
      FILE *arquivo=fopen(marcas[i],"rb");
      if(arquivo){fclose(arquivo);c->logo=marcas[i];}
    }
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
  dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nguiaDiasLocal 1\n");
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
  semear(1,0);

  if(quer("eg21Y")){base("grade");captura(w,dir,"eg21Y");}
  if(quer("hRnRR")){base("grade");gd_doca_alta=1;gd_doca_p=1;captura(w,dir,"hRnRR");}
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
  if(quer("FEjoL")){base("grade");abre("busca-tv",5150);snprintf(query,sizeof query,"sport");gd_achou_q[0]=1;captura(w,dir,"FEjoL");}
  if(quer("JCjLM")){
    ltvF[0].deCache=1;ltvF[0].saude=LTV_SAUDE_FORA;
    ltvF[0].atualizada=(long long)(shot_agora-83*60);   /* grade salva as 20:10 */
    base("grade");gv_zone=7;focus=1710;captura(w,dir,"JCjLM");
    ltvF[0].deCache=0;ltvF[0].saude=LTV_SAUDE_OK;ltvF[0].atualizada=(long long)(shot_agora-240);
  }
  if(quer("IhD6J")){
    base("grade");
    int i=0;while(i<gv_cats&&strcmp(gv_cat[i],"Esportes"))i++;
    assert(i<gv_cats);
    gv_point_focus(GD_ID_FILTRO+3+i);focus=GD_ID_FILTRO+3+i;gv_activate();
    gv_zone=8;focus=GD_ID_FILTRO+3+i;
    captura(w,dir,"IhD6J");
    assert(!strcmp(gv_grupo,"Esportes")&&i+3<gd_filtros_visiveis&&gv_match>0);
  }
  if(quer("bYHiZ")){
    static const char *extras[]={"Documentários","Séries","Música","Religiosos","Culinária","Variedades","Desenhos","Animes","Reality","Novelas","Comédia","Ação","Terror","Clássicos","Natureza","Ciência","História","Viagem","Moda","Saúde","Economia","Política","Regionais SP","Regionais RJ","Regionais MG","Regionais Sul","Regionais NE","Portugal","Espanha","Itália","França","Alemanha","Reino Unido","EUA","Argentina","México","Japão","Coreia","Canadá","Chile","Brasil","Índia","Austrália","Suíça","Áustria"};
    for(unsigned k=0;k<sizeof extras/sizeof *extras;k++){
      int cat=nCats++;
      cats[cat]=(GCat){extras[k],0,cat};catIni[cat]=nCanais;catN[cat]=3;
      for(int j=0;j<3;j++){
        int i=nCanais++;
        snprintf(fx_ids[i],sizeof fx_ids[i],"c%d",101+i);
        snprintf(fx_nomes[i],sizeof fx_nomes[i],"%s %d",extras[k],j+1);
        canais[i]=canais[7];canais[i].cat=cat;canais[i].numero=101+i;
        canais[i].id=fx_ids[i];canais[i].nome=fx_nomes[i];
      }
    }
    base("grade");gv_zone=1;gv_pin=0;
    gv_event(SDLK_LEFT,0);gv_event(SDLK_RETURN,0);
    for(int j=0;j<2;j++)gv_event(SDLK_DOWN,0);
    for(int j=0;j<4;j++)gv_event(SDLK_RIGHT,0);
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
    gv_event(SDLK_ESCAPE,0);assert(gv_zone==8&&focus==GD_ID_TODAS);
    semear(1,0);
  }
  if(quer("wA7Od")){base("cartoes");gv_zone=6;gd_cart_lado=0;gv_card=2;captura(w,dir,"wA7Od");}
  if(quer("R5FjPw")){base("grade");abre("canal-opcoes",1923);captura(w,dir,"R5FjPw");}
  if(quer("jUcSv")){semear(1,1);base("grade");abre("epg-saude",1970);captura(w,dir,"jUcSv");semear(1,0);}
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
  if(quer("jI4gr")){base("grade");abre("opcoes",5100);captura(w,dir,"jI4gr");assert(focus==5100);}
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
    for(int f=0;f<14;f++){quadro();tef+=gv_dt*1000;
      float lo,hi,a=gd_doca_opcoes.alfa;
      if(red){
#define C_R_SAI(ms) (1-fminf(1,fmaxf(0,(ms))/120.0f))
        VM_FAIXA(C_R_SAI,tef,lo,hi);
      }else{
#define C_SAI(ms) (1-gv_bezier_eval(fminf(1,fmaxf(0,(ms))/180.0f),.4f,0,1,1))
        VM_FAIXA(C_SAI,tef,lo,hi);
      }
      VM_CHK("VM6","sai-alfa",tef,a,lo,hi,.05f);
      if(!red){float dy=gd_doca_opcoes_movendo()?24*(1-a):0;VM_CHK("VM6","sai-y",tef,dy,24*(1-hi),24*(1-lo),2);}
      if(!red&&f==2){snprintf(nm,sizeof nm,"VM6-%s-saindo",m);salvar(dir,nm);}
      SDL_GL_SwapWindow(w);SDL_Delay(8);if(a<=0&&tef>200)break;}
    assert(gd_doca_opcoes.alfa<=0);
    gv_voltar();tef=0;
    for(int f=0;f<16;f++){quadro();tef+=gv_dt*1000;
      float lo,hi,a=gd_doca_opcoes.alfa;
      if(red){
#define C_R_VOLTA(ms) fminf(1,fmaxf(0,(ms))/120.0f)
        VM_FAIXA(C_R_VOLTA,tef,lo,hi);
      }else{
#define C_VOLTA(ms) ((ms)>=320?1:1-exp2f(-10*fmaxf(0,(ms))/320.0f))
        VM_FAIXA(C_VOLTA,tef,lo,hi);
      }
      VM_CHK("VM6","volta-alfa",tef,a,lo,hi,.05f);
      /* Foco: a dock so recebe input com alfa >= 0,5. */
      n++;if(gd_doca_opcoes_sem_input()!=(a<.5f||gd_doca_opcoes.ocultar)){fora++;printf("[VM6] entrada com alfa %.2f FORA\n",a);}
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
