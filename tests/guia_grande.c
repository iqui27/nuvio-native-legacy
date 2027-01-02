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
int iptv_contas(IptvConta *out,int n){
  assert(n>=2);
  out[0]=(IptvConta){.tipo=IPTV_XTREAM,.ativa=1};
  out[1]=(IptvConta){.tipo=IPTV_M3U,.id=1,.ativa=1};
  return 2;
}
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
// #1284: a lista de referencia tem 46.754 entradas em 111 grupos.
static void listaGrande(int tipo, int ultimo) {
  enum { total = 46754, grupos = 111 };
  const char *chave = tipo == LTV_XTREAM ? "xt" : "ma00000001";
  int f = sFonteChave(chave, tipo, "Lista", "");
  assert(f == 0);
  XtCtx xt = {.fl = f};
  M3uCtx m = {.fl = f, .conta = 1, .contaId = 1, .origem = "https://example.invalid"};
  if (tipo == LTV_M3U) {
    m.nsel = sGruposEscolhidos(f, m.sel, 256);
    m.capIndice = 65536;
    m.indice = calloc(m.capIndice, sizeof *m.indice);
    assert(m.indice);
  }
  int brutos[grupos], aceitos[grupos], visiveis[grupos] = {0};
  int numero = 0;
  for (int g = 0; g < grupos; g++) {
    char grupo[32];
    snprintf(grupo, sizeof grupo, "G%d", g);
    brutos[g] = total / grupos + (g < total % grupos);
    if (tipo == LTV_XTREAM) xtCat(grupo, g, brutos[g], &xt);
    int antes = sNCanais;
    for (int i = 0; i < brutos[g]; i++) {
      char nome[48], id[48], url[96];
      snprintf(nome, sizeof nome, "Canal %d", ++numero);
      if (tipo == LTV_XTREAM) {
        snprintf(id, sizeof id, "xtream:%d", numero);
        XtreamItem item = {.id=id, .nome=nome, .categoria=grupo, .catOrdem=g, .logo="", .epgId=""};
        assert(xtCanal(&item, &xt));
      } else {
        snprintf(url, sizeof url, "https://example.invalid/live/%d.ts", numero);
        LtvM3uCanal item = {.nome=nome, .url=url, .grupo=grupo, .tvgId="", .tvgNome="", .logo="", .ua="", .referer=""};
        assert(m3uCanal(&item, &m));
      }
    }
    aceitos[g] = sNCanais - antes;
  }
  free(xt.giDe);
  free(m.indice);
  stagingAprontar();
  adotarStaging();
  assert(ltvF[f].total == total && ltvF[f].ngi == grupos);
  for (int i = 0; i < nLinhas(); i++) {
    int g = atoi(cats[linhaCatDe(i)].nome + 1);
    assert(g >= 0 && g < grupos);
    visiveis[g] = linhaN(i);
  }
  int descartados = 0, vagas = sTeto;
  for (int g = 0; g < grupos; g++) {
    assert(ltvF[f].gi[g].n == brutos[g]);
    int esperado = ultimo && g != grupos - 1 ? 0 : brutos[g];
    if (esperado > vagas) esperado = vagas;
    assert(aceitos[g] == esperado);
    vagas -= esperado;
    assert(aceitos[g] == visiveis[g]);
    descartados += brutos[g] - aceitos[g];
  }
  assert(visiveis[grupos - 1] == (ultimo ? 421 : 0));
  assert(nCanais == (ultimo ? 421 : sTeto) && descartados == total - nCanais);
  cacheGravar();
}

static void cacheParcial(int tipo) {
  const char *chave = tipo == LTV_XTREAM ? "xt" : "ma00000001";
  const char *grupo = "G110";
  LtvPref *pref = ltv_pref(chave, 1);
  assert(pref);
  stagingZerar();
  sTeto = ltv_teto_canais(2, 2500);
  listaGrande(tipo, 0);
  stagingZerar();
  assert(cacheFonteFresca(chave) && sNCanais == sTeto);
  stagingZerar();
  // Mais vagas na nova carga, ou uma categoria do prefixo foi ocultada.
  sTeto = ltv_teto_canais(3, 4096);
  assert(!cacheFonteFresca(chave) && !sNLtvF);
  sTeto = ltv_teto_canais(2, 2500);
  sCategoriasOcultas[0] = categoriaChaveFonte(&ltvF[0], "G0");
  sNCategoriasOcultas = 1;
  assert(!cacheFonteFresca(chave) && !sNLtvF);
  sNCategoriasOcultas = 0;
  snprintf(sInventarioCat, sizeof sInventarioCat, "%s", grupo);
  assert(!cacheFonteFresca(chave) && !sNLtvF);
  sInventarioCat[0] = 0;
  ltv_pref_definir_grupos(pref, &grupo, 1);
  assert(!cacheFonteFresca(chave) && !sNLtvF);
  listaGrande(tipo, 1);
  stagingZerar();
  assert(cacheFonteFresca(chave) && sNCanais == 421);
  stagingZerar();
  ltv_pref_definir_grupos(pref, NULL, 0);
  assert(!cacheFonteFresca(chave) && !sNLtvF);
  assert(cacheFonteLer(chave) == 421); // queda de rede ainda permite o cache parcial
  printf("PASS: %s 46754 entries, 111 groups, 20000 admitted, 421 recovered in G110\n", ltv_tipo_nome(tipo));
}

static void cacheEInventarioM3u(void) {
  stagingZerar();
  sTeto = ltv_teto_canais(2, 2500);
  const char *chave = "ma00000001";
  int f = sFonteChave(chave, LTV_M3U, "Lista", "");
  int indice[4] = {0};
  M3uCtx m = {.fl = f, .conta = 1, .contaId = 1, .origem = "https://example.invalid",
              .capIndice = 4, .indice = indice};
  LtvM3uCanal item = {.nome="Canal", .url="https://example.invalid/live/1.ts", .grupo="G0",
                      .tvgId="", .tvgNome="", .logo="", .ua="", .referer=""};
  assert(m3uCanal(&item, &m) && m3uCanal(&item, &m));
  stagingAprontar();
  adotarStaging();
  assert(ltvF[f].total == 2 && nCanais == 1 && !ltvF[f].cortada);
  cacheGravar();
  stagingZerar();
  assert(cacheFonteFresca(chave) && sNCanais == 1);
  // O inventario consulta inclusive grupos fora da selecao de exibicao.
  stagingZerar();
  snprintf(sInventarioCat, sizeof sInventarioCat, "G0");
  m.fl = sFonteChave(chave, LTV_M3U, "Lista", "");
  m.sel[0] = "G1";
  m.nsel = 1;
  memset(indice, 0, sizeof indice);
  assert(m3uCanal(&item, &m) && sNInventario == 1 && !sNCanais);
  sInventarioCat[0] = 0;
}

int main(int argc,char **argv) {
 assert(argc==2);pasta=argv[1];
 cacheParcial(LTV_XTREAM);
 cacheParcial(LTV_M3U);
 cacheEInventarioM3u();
 seed(12000,600);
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
