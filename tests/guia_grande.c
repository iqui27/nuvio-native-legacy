// Large source-keyed guide retains packed strings, category ownership and caches.
#include "perfis.h"
#define NV_PERFIL_SESSAO_FORTE
#include "../src/guia.c"
#include <assert.h>
#include <time.h>
static const char *pasta;
int ajustes_livetv_sugerir(void){return 0;}
int ajustes_livetv_agrupar(void){return 0;}
int g5ui_channel_hidden(const char *id,const char *name,const char *group,const char *source){(void)id;(void)name;(void)group;(void)source;return 0;}
const char *livecat_secao(const char *n,int *r){(void)n;*r=0;return NULL;}
int xtream_e_id(const char *id){(void)id;return 0;}
uint64_t perfis_sessao_geracao(void){return 1;}
int perfis_sessao_atual(uint64_t s){return s==1;}
int perfis_sessao_travar(uint64_t s){return s==1;}
void perfis_sessao_destravar(void){}
int perfis_ativo(void){return 1;}
int addons_n(void){return 1;}
const char *addons_base(int i){(void)i;return "https://addon.invalid";}
int addons_ativo(int i){(void)i;return 1;}
const char *addons_nome(int i){(void)i;return "Addon";}
const char *i18n(const char *s){return s;}
int ajustes_guia_ordem(void){return 0;}
int ajustes_guia_fonte(void){return 0;}
int iptv_contas(IptvConta *out,int n){(void)out;(void)n;return 0;}
char *dados_ler(const char *n){(void)n;return NULL;}
int dados_gravar(const char *n,const char *s){(void)n;(void)s;return 1;}
char *dados_caminho(char *out,unsigned n,const char *nome){snprintf(out,n,"%s/%s",pasta,nome);return out;}
void marco(const char *s){(void)s;}
static void seed(int total,int ng) {
 stagingZerar();sTeto=30000;
 int f=sFonte(LTV_ADDON,"https://addon.invalid","Addon","https://addon.invalid");assert(f>=0);
 for(int i=0;i<total;i++) {
  char id[80],nome[80],grupo[80];snprintf(id,sizeof id,"channel:%d",i);snprintf(nome,sizeof nome,"Channel %d",i);snprintf(grupo,sizeof grupo,"Group %05d",i%ng);
  GCru c={.id=id,.nome=nome,.grupo=grupo,.logo="",.desc="",.epgId="",.tvgNome="",.url="",.ua="",.ref="",.tipo="channel"};
  sGrupoInfo(f,grupo,1);sCanalAdd(f,&c);
 }
 assert(sNCanais<=G_CANDIDATOS_MAX);adotarStaging();
 int expected=total;
 assert(nCanais==expected && nCats==ng && nLinhas()==nCats);
 assert(ltvF[0].ngi==ng && nInventario<=G_INVENTARIO_MAX);
 assert(!sCatHash && !sGrupoHash);
}
static void cargaDescartada(void) {
 stagingZerar();sTeto=30000;
 int fa=sFonte(LTV_ADDON,"https://addon-a.invalid","Addon A","https://addon-a.invalid");assert(fa>=0);
 for(int i=0;i<140;i++) {
  char id[80],nome[80],grupo[80];snprintf(id,sizeof id,"channel:a%d",i);snprintf(nome,sizeof nome,"Channel A%d",i);snprintf(grupo,sizeof grupo,"Group A%03d",i);
  GCru c={.id=id,.nome=nome,.grupo=grupo,.logo="",.desc="",.epgId="",.tvgNome="",.url="",.ua="",.ref="",.tipo="channel"};
  sGrupoInfo(fa,grupo,1);sCanalAdd(fa,&c);
 }
 assert(sCatHash && sGrupoHash);
 int fb=sFonte(LTV_ADDON,"https://addon-b.invalid","Addon B","https://addon-b.invalid");assert(fb>=0);
 GFonteStage inicio=fonteStageInicio();
 for(int i=0;i<140;i++) {
  char id[80],nome[80],grupo[80];snprintf(id,sizeof id,"channel:b%d",i);snprintf(nome,sizeof nome,"Channel B%d",i);snprintf(grupo,sizeof grupo,"Group B%03d",i);
  GCru c={.id=id,.nome=nome,.grupo=grupo,.logo="",.desc="",.epgId="",.tvgNome="",.url="",.ua="",.ref="",.tipo="channel"};
  sGrupoInfo(fb,grupo,1);sCanalAdd(fb,&c);
 }
 int antes=inicio.cats;
 assert(sNCats==antes+140);
 fonteStageDescartar(fb,inicio);
 assert(!sCatHash && !sGrupoHash && sNCats==antes);
 int cat=sCatDe(fb,"Group B000");
 assert(cat==antes && sNCats==antes+1);
 int gi=sGrupoInfo(fb,"Group B000",1);
 assert(gi==0 && sLtvF[fb].ngi==1);
}
int main(int argc,char **argv) {
 assert(argc==2);pasta=argv[1];seed(12000,600);
 for(int c=0;c<nCats;c++)for(int k=0;k<catN[c];k++) {
  char id[80];snprintf(id,sizeof id,"channel:%d",c+k*600);assert(!strcmp(canais[catIni[c]+k].id,id));
 }
 int retained=nCanais, retainedCats=nCats;
 assert(sizeof(GCanal)<240);cacheGravar();stagingZerar();sTeto=30000;
 char key[24];ltv_chave_fonte(LTV_ADDON,"https://addon.invalid",key,sizeof key);
 assert(cacheFonteLer(key)==retained);adotarStaging();assert(nCanais==retained && nCats==retainedCats);
 clock_t escala0=clock();
 seed(30000,3000);
 double escalaCpu=(double)(clock()-escala0)/CLOCKS_PER_SEC;
 assert(escalaCpu<20.0);
 assert(guia_categorias(NULL,0)==3000);
 // Full-capacity overrides must save in bounded work, including unchanged saves.
 GuiaCategoria *draft=calloc(G_MAX_OCULTAS,sizeof *draft);assert(draft);
 for(int i=0;i<G_MAX_OCULTAS;i++)draft[i]=(GuiaCategoria){.chave=(uint64_t)i+1,.sessao=1,.oculta=1};
 assert(guia_categorias_definir(draft,G_MAX_OCULTAS));assert(nCategoriasOcultas==G_MAX_OCULTAS);
 assert(guia_categorias_definir(draft,G_MAX_OCULTAS));
 for(int i=0;i<G_MAX_OCULTAS;i++)draft[i].oculta=0;
 assert(guia_categorias_definir(draft,G_MAX_OCULTAS));assert(!nCategoriasOcultas && nCategoriasVisiveis==G_MAX_OCULTAS);
 free(draft);nCategoriasVisiveis=0;
 cargaDescartada();
 // Source capacity covers32 native accounts plus add-ons/URL sources (>14).
 stagingZerar();sTeto=30000;
 for(int i=0;i<40;i++) {char ch[24];snprintf(ch,sizeof ch,"a%08x",i);assert(sFonteChave(ch,LTV_ADDON,"Source","")==i);}
 assert(sNLtvF==40);
 // Platform budget remains upstream's cross-platform measured budget.
 assert(ltv_teto_canais(3,4096)>=30000);assert(ltv_teto_canais(0,900)<=5000);
 puts("PASS: 12000/30000-channel scans, packed cache, discarded-load hash reset, 3000-group inventory, 30000-key bulk saves, 40 sources, preserved TV/Android admission caps");
}
