#include "ajustes.h"
#include "app.h"
#include "catalogo.h"
#include "dados.h"
#include "dethero.h"
#include "reacao.h"
#include "detail.h"
#include "extras.h"
#include "gfx.h"
#include "gl_compat.h"
#include "home.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "logoapp.h"
#include "metaprov.h"
#include "musica.h"
#include "sinopse.h"
#include "musicaui.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "pessoa.h"
#include "serieaud.h"
#include "seriefrases.h"
#include "tex_cache.h"
#include "text.h"
#include "trailer.h"
#include "trailerimdb.h"
#include "video.h"
#include "vistoep.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

#define ID_DADOS "tt9900012"
#define ID_VAZIO "tt9900013"
#define ARTE "MOBLD_US_S02_THM_16x9_1920x1080_NoLogo_NB.jpg"
#define PREVIA "https://nvteste.invalid/harrigans-war.mp3"
#define PREVIA_ANTERIOR "https://nvteste.invalid/stick-or-twist.mp3"
#define CONF(cond, msg) do { if (cond) printf("  ok: %s\n", msg); else { printf("  FALHA: %s\n", msg); falhas++; } } while (0)
static GLuint fbo, textura;
static int falhas;
static const char *saida, *assets, *dir;
static SDL_sem *metaPedida, *metaLiberada;

static char *metaFixture(const char *url, int seg, int *status, void *ctx) {
  (void)seg; (void)ctx;
  if (!strstr(url,"/meta/series/" ID_VAZIO ".json")) {
    if (status) *status=404;
    return NULL;
  }
  assert(SDL_SemPost(metaPedida)==0);
  assert(SDL_SemWaitTimeout(metaLiberada,10000)==0);
  // A resposta permanece disponível se o catálogo pedir o mesmo título de novo.
  assert(SDL_SemPost(metaLiberada)==0);
  if (status) *status=200;
  return strdup("{\"meta\":{\"name\":\"MobLand\",\"videos\":[]}}");
}

// Fixture de relógio da ilha. Os gestos e as molas continuam no SDL_GetTicks.
time_t time(time_t *dst) {
  if (dst) *dst = (time_t)1796074380;
  return (time_t)1796074380;
}

void trakt_shot_ativo(int v);
void nvbackend_shot_rec_ativo(int v);

static void despachar(SDL_Event *e) {
  if (!ponteiro_evento(e,app_evento)) app_evento(e);
}

static void eventoTecla(SDL_Keycode k, Uint32 tipo) {
  SDL_Event e={0};
  e.key.keysym.sym=k; e.key.keysym.scancode=SDL_GetScancodeFromKey(k);
  e.type=tipo; despachar(&e);
}

static void tecla(SDL_Keycode k) {
  eventoTecla(k,SDL_KEYDOWN);
  eventoTecla(k,SDL_KEYUP);
}

static void quadro(float dt) {
  Uint32 agora=SDL_GetTicks();
  SDL_PumpEvents();
  tex_bombear(12);
  detail_atualizar(dt,agora);
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); ponteiro_quadro(agora);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo);
  glViewport(0,0,1920,1080);
  glClearColor(0,0,0,1);
  glClear(GL_COLOR_BUFFER_BIT);
  detail_desenhar(agora);
  ilha_relogio_visivel(!detail_relogio_oculto());
  ilha_posicionar(1);
  ilha_coberta(detail_cobre_ilha());
  ilha_desenhar(agora);
  ponteiro_desenhar();
}

static void quadros(int n) {
  while (n-- > 0) { quadro(1.f/60); SDL_Delay(6); }
}
static void assentar(void) {
  for (int i=0;i<42;i++) detail_atualizar(1.f/60,SDL_GetTicks());
  quadros(5);
}

static void caminho(char *out,size_t n,const char *arquivo) {
  snprintf(out,n,"%s/%s",assets,arquivo);
}

static void ajustesLocale(int trilha, int locale) {
  char s[220];
  int n=snprintf(s,sizeof s,"idioma %d\ntrailerHero 1\ntrailerAuto 1\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n",locale);
  if (trilha>=0) snprintf(s+n,sizeof s-n,"detalheProgressoTrilhaLocal %d\n",trilha);
  assert(dados_gravar_leve("ajustes.txt",s));
  ajustes_dir(dir);
  ajustes_acento_entrada(1);
}

static void ajustes(int trilha) { ajustesLocale(trilha, IDIOMA_EN); }

static void frases(const char *id,int vazia) {
  char caminho[100], texto[720];
  snprintf(caminho,sizeof caminho,"frases-%s.txt",id);
  snprintf(texto,sizeof texto,"# nuvio seriefrases v1\n%lld\t%s\t0\n%s",(long long)time(NULL),vazia ? "" : "MobLand",
           vazia ? "" :
           "Q\tEddie Harrigan\tLoyalty is the only thing in this house that doesn’t come cheap.\n"
           "Q\tHarry Da Souza\tI get six weeks in solitary and I come out with a plan.\n"
           "Q\tConrad Harrigan\tNobody gets out of this family clean. Not even me.\n"
           "F\tEmissora\tParamount+\n");
  assert(dados_gravar_leve(caminho,texto));
}

static void album(int n) {
  const char *const nomes[]={"Starlight (MobLand Main Title)","Stick or Twist","Harrigans’ War","Sins of the Father","Starlight (Reprise)",
    "The Fixer","The River","Family","The Drop","London","Favors","Old Debts","Soho","The Truce","A Long Night","The Table","Eddie","Kingmaker"};
  char capa[256], json[8000];
  caminho(capa,sizeof capa,"tcl-ep4.jpg");
  size_t off=(size_t)snprintf(json,sizeof json,"{\"album\":{\"titulo\":\"MobLand\",\"artista\":\"Matt Bellamy & Ilan Eshkeri\",\"capa\":\"%s\"},\"faixas\":[",capa);
  const char *const artes[]={ARTE,"tcl-ep1.jpg","tcl-ep4.jpg","tcl-ep2.jpg","tcl-ep3.jpg"};
  for (int i=0;i<n;i++) {
    char arte[256]="";
    if (i<5) caminho(arte,sizeof arte,artes[i]);
    off+=(size_t)snprintf(json+off,sizeof json-off,"%s{\"n\":%d,\"titulo\":\"%s\",\"artista\":\"Matt Bellamy & Ilan Eshkeri\",\"dur\":255,\"previa\":\"%s\",\"arte\":\"%s\"}",
                          i ? "," : "",i+1,nomes[i],i==2 ? PREVIA : i==1 ? PREVIA_ANTERIOR : "",arte);
  }
  snprintf(json+off,sizeof json-off,"]}");
  assert(mus_shot_publicar(ID_DADOS,2,json));
}

static void publicarExtras(const char *id,int vazio) {
  const int temporadas[]={1,2};
  const char *const trailers[]={"Season 2 Teaser","Official Series Trailer","Inside MobLand","Guy Ritchie’s London","Featurette","Behind the Scenes","Recap"};
  const char *const arquivos[]={ARTE,ARTE,"tcl-ep1.jpg","tcl-ep2.jpg","tcl-ep3.jpg","tcl-ep4.jpg",ARTE};
  char arte[7][256]; const char *miniaturas[7];
  for (int i=0;i<7;i++) { caminho(arte[i],sizeof arte[i],arquivos[i]); miniaturas[i]=arte[i]; }
  const char *comentarios="["
    "{\"username\":\"papaboogy\",\"language\":\"en\",\"created_at\":\"2026-11-23T21:33:00Z\",\"comment\":\"Did not see Kevin turning on Conrad at the building site coming. That last shot of Harry walking away from the camera says more than the whole season.\\n\\nThe silence after the siren is the loudest moment on TV this year.\",\"likes\":212,\"user_rating\":10,\"spoiler\":true},"
    "{\"username\":\"toastedzen\",\"language\":\"en\",\"created_at\":\"2026-11-27T21:33:00Z\",\"comment\":\"Not many things I enjoy more than Tom Hardy with an accent.\",\"likes\":124,\"user_rating\":8},"
    "{\"username\":\"TrUSP33D\",\"language\":\"en\",\"created_at\":\"2026-11-25T21:33:00Z\",\"comment\":\"I have to say… The 1st episode will grab your attention! Brosnan and Mirren are having the time of their lives, and Guy Ritchie never lets the pace drop for a minute.\",\"likes\":86,\"user_rating\":8}]";
  extras_shot_titulo(id,temporadas,vazio ? 0 : 2,trailers,vazio ? 0 : 7,vazio ? 0 : 11,vazio ? 0 : 17);
  extras_shot_conteudo(id,vazio ? "[]" : comentarios,miniaturas);
  if (!vazio) extras_shot_ficha(id,
    "{\"first_air_date\":\"2025-03-30\",\"last_air_date\":\"2026-04-23\",\"created_by\":[{\"name\":\"Ronan Bennett\"}],"
    "\"videos\":{\"results\":[{\"site\":\"YouTube\",\"type\":\"Teaser\",\"key\":\"00000000001\",\"name\":\"Season 2 Teaser\"},"
    "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"00000000002\",\"name\":\"Official Series Trailer\",\"official\":true}]}}");
}

static void abrir(int vazio) {
  const char *id=vazio ? ID_VAZIO : ID_DADOS;
  CatItem ci={0};
  snprintf(ci.imdb,sizeof ci.imdb,"%s",id);
  strcpy(ci.tipo,"series"); strcpy(ci.titulo,"MobLand");
  strcpy(ci.genero,"Crime · Drama"); strcpy(ci.meta,"2025–2026");
  strcpy(ci.direcao,"Guy Ritchie");
  strcpy(ci.sinopse,"Harry Da Souza, the fixer London’s crime families can’t do without, is pulled between the Harrigans and the Stevensons.");
  caminho(ci.backdrop,sizeof ci.backdrop,ARTE);
  caminho(ci.backdropCatalogo,sizeof ci.backdropCatalogo,ARTE);
  caminho(ci.logo,sizeof ci.logo,"MobLand_wordmark.png");
  if (!vazio) {
    const char *const nomes[]={"Lara Pulver","Anson Boon","Tom Hardy","Pierce Brosnan","Paddy Considine"};
    const char *const papeis[]={"Bella Harrigan","Eddie Harrigan","Harry Da Souza","Conrad Harrigan","Kevin Harrigan"};
    const char *const fotos[]={"generated-4-3.png","generated-5-2.png","generated-11.png","generated-3-2.png","generated-2-2-2.png"};
    ci.nElenco=5;
    for (int i=0;i<ci.nElenco;i++) {
      snprintf(ci.elenco[i].nome,sizeof ci.elenco[i].nome,"%s",nomes[i]);
      snprintf(ci.elenco[i].papel,sizeof ci.elenco[i].papel,"%s",papeis[i]);
      caminho(ci.elenco[i].foto,sizeof ci.elenco[i].foto,fotos[i]);
      if (i==2) ci.elenco[i].tmdb=7306;
    }
    ci.nTemporadas=2; ci.temporadas[0]=1; ci.temporadas[1]=2;
    ci.nota=83; ci.temporada=2; ci.episodio=2; ci.progresso=50; ci.restanteMin=22;
    strcpy(ci.nomeEpisodio,"The Afterhours");
  }
  cat_definir_tudo(&ci,1,NULL,0);
  if (!vazio) {
    const char *const titulos[]={"Old Debts","The Afterhours","The Lion’s Den","Blood & Mortar","Paper Crowns","The Long Table","Kingmaker"};
    const char *const datas[]={"2026-03-12","2026-03-19","2026-03-26","2026-04-02","2026-04-09","2026-04-16","2026-04-23"};
    const int notas[]={81,84,79,86,88,82,91};
    const int duracao[]={52,44,41,46,48,50,58};
    // Sinopses medidas nos refs (ToKX6/eIowM/hYiZf/EPUjR/dBkLb); E3/E6 seguem o mesmo tom.
    const char *const sinopses[]={
      "Season 2 opens with the families counting losses and Harry quietly settling a debt nobody admits to.",
      "Harry tracks a leaking courier through Soho while Conrad forces an uneasy truce between the families.",
      "A sit-down in the lion’s den goes wrong, and Harry has one night to keep the peace.",
      "A building site in Bermondsey hides more than concrete, and Kevin decides he is done taking orders.",
      "Eddie stages a show of loyalty that fools nobody, least of all his mother.",
      "The long table fills for the first time in years, and every seat is a negotiation.",
      "The truce breaks for good, and Harry has to choose which family walks out of London.",
    };
    // Temporada 1 (refs F6fxTg/hMsWT + prateleira do palco ksVSz): titulos,
    // datas semanais a partir de 30/03/2025 e arte so em E1..E4 (pacote tcl-ep*).
    const char *const titulos1[]={"Stick or Twist","Old Ties","The Cotswolds","Harrigans’ War","Blood Money",
      "The Truce","The Long Game","King’s Road","Smoke and Oak","Half of London"};
    const char *const datas1[]={"2025-03-30","2025-04-06","2025-04-13","2025-04-20","2025-04-27",
      "2025-05-04","2025-05-11","2025-05-18","2025-05-25","2025-06-01"};
    const int notas1[]={81,80,79,84,82,78,83,81,79,85};
    const int duracao1[]={50,47,44,49,46,43,51,45,48,55};
    const char *const imagens[]={"tcl-ep1.jpg","tcl-ep2.jpg","tcl-ep3.jpg","tcl-ep4.jpg"};
    const char *const sinopse1[]={
      "Harry Da Souza is pulled into a war between the Harrigans and the Stevensons after a kidnapping goes wrong.",
      "Old ties bind the families, and Harry learns what loyalty costs in this house.",
      "A weekend in the Cotswolds turns into the Harrigans’ most dangerous negotiation.",
      "Harrigans’ war spills onto the streets, and Harry counts the bodies he can still save.",
      "Blood money moves through the docks, and someone inside the family is skimming.",
      "The truce holds for a single evening, long enough for both families to reload.",
      "The long game ends where it started: a pub, a debt, and a loaded envelope.",
      "King’s Road lights up as Conrad makes the Stevensons an offer they cannot refuse.",
      "Smoke and oak hide the evidence while Harry erases the season’s worst mistake.",
      "Half of London answers to the Harrigans now, and Harry wonders what the other half costs.",
    };
    CatEp eps[17]={0};
    for (int i=0;i<10;i++) {
      eps[i].temporada=1; eps[i].episodio=i+1;
      eps[i].nota=eps[i].notaImdb=notas1[i];
      snprintf(eps[i].nome,sizeof eps[i].nome,"%s",titulos1[i]);
      snprintf(eps[i].dataIso,sizeof eps[i].dataIso,"%s",datas1[i]);
      snprintf(eps[i].duracao,sizeof eps[i].duracao,"%dm",duracao1[i]);
      snprintf(eps[i].sinopse,sizeof eps[i].sinopse,"%s",sinopse1[i]);
      if (i<4) caminho(eps[i].thumb,sizeof eps[i].thumb,imagens[i]);
      vistoep_definir(id,1,i+1,1);
    }
    for (int i=0;i<7;i++) {
      CatEp *ep=&eps[i+10];
      ep->temporada=2; ep->episodio=i+1; ep->nota=ep->notaImdb=notas[i];
      snprintf(ep->nome,sizeof ep->nome,"%s",titulos[i]);
      snprintf(ep->dataIso,sizeof ep->dataIso,"%s",datas[i]);
      snprintf(ep->duracao,sizeof ep->duracao,"%dm",duracao[i]);
      snprintf(ep->sinopse,sizeof ep->sinopse,"%s",sinopses[i]);
      if (i<4) caminho(ep->thumb,sizeof ep->thumb,imagens[i]);
    }
    cat_definir_episodios(0,eps,17);
    vistoep_definir(id,2,1,1);
  }
  frases(id,vazio);
  const HomeItem origem={0};
  detail_abrir(&origem);
  publicarExtras(id,vazio);
  if (!vazio) album(18);
  if (!vazio) {
    // As imagens do pacote chegam pelo cache de texturas de produção. Espere
    // a decodificação antes de registrar os quadros de duração fixa.
    const char *artes[]={"tcl-ep1.jpg","tcl-ep2.jpg","tcl-ep3.jpg","tcl-ep4.jpg",
      "generated-4-3.png","generated-5-2.png","generated-11.png","generated-3-2.png","generated-2-2-2.png"};
    char urls[9][256];
    for (int i=0;i<9;i++) caminho(urls[i],sizeof urls[i],artes[i]);
    int prontas=0;
    for (int tentativa=0;tentativa<600 && prontas<9;tentativa++) {
      prontas=0;
      tex_novo_quadro();
      for (int i=0;i<9;i++) prontas+=tex_obter(urls[i])!=0;
      tex_bombear(12); SDL_Delay(6);
    }
    CONF(prontas==9,"arte do pacote carregada no cache de produção");
  }
  for (int i=0;i<180 && !detail_assentado();i++) quadros(1);
  assentar();
  CONF(detail_assentado(),"detalhe aberto pelo fluxo de produção");
}

static void medir(const char *esperado,const char *verificacao) {
  char f[256]; detail_shot_foco(f,sizeof f);
  if (strcmp(f,esperado)) printf("    medido <%s>, esperado <%s>\n",f,esperado);
  CONF(!strcmp(f,esperado),verificacao);
}

static void gravarPng(const char *prefixo, const char *estado) {
  char nome[1024];
  if (!strcmp(saida,"-")) return;
  unsigned char *pix=malloc(1920*1080*4);
  SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);
  assert(pix && s);
  glReadPixels(0,0,1920,1080,GL_RGBA,GL_UNSIGNED_BYTE,pix);
  for (int y=0;y<1080;y++) {
    unsigned char *linha=(unsigned char *)s->pixels+y*s->pitch;
    memcpy(linha,pix+(1079-y)*1920*4,1920*4);
    for (int x=0;x<1920;x++) linha[x*4+3]=255;
  }
  snprintf(nome,sizeof nome,"%s/%s-%s.png",saida,prefixo,estado);
  assert(IMG_SavePNG(s,nome)==0);
  SDL_FreeSurface(s); free(pix);
}

static void gravar(const char *estado,const char *foco) {
  char f[256]; detail_shot_foco(f,sizeof f);
  printf("estado=%s locale=%s foco=\"%s\"\n",estado,idioma_iso(ajustes_idioma()),f);
  medir(foco,estado);
  gravarPng("after",estado);
}

static void mover(SDL_Keycode k,int n) {
  for (int i=0;i<n;i++) { tecla(k); quadro(1.f/60); }
  assentar();
}

static void tocarCentro(const PonteiroAlvo *a) {
  SDL_Event e={0};
  e.type=SDL_FINGERDOWN; e.tfinger.touchId=1; e.tfinger.fingerId=1;
  e.tfinger.x=(a->x+a->w*.5f)/1920; e.tfinger.y=(a->y+a->h*.5f)/1080;
  e.tfinger.timestamp=SDL_GetTicks(); despachar(&e);
  quadros(1);
  e.type=SDL_FINGERUP; e.tfinger.timestamp=SDL_GetTicks(); despachar(&e);
  assentar();
}

static int tocarAlvo(int c,float y,float h) {
  const PonteiroAlvo *alvos;
  int n=ponteiro_teste_lista(&alvos);
  for (int i=n-1;i>=0;i--) {
    const PonteiroAlvo *a=&alvos[i];
    if (!a->focar || a->b!=c || fabsf(a->y-y)>20 || a->h!=h) continue;
    tocarCentro(a);
    return 1;
  }
  return 0;
}

static int tocarControle(int faixa,int acao) {
  const PonteiroAlvo *alvos;
  int n=ponteiro_teste_lista(&alvos);
  for (int i=n-1;i>=0;i--) {
    const PonteiroAlvo *a=&alvos[i];
    if (a->focar || !a->ativar || a->a!=faixa || a->b!=acao || fabsf(a->y-814)>20 || a->h!=55) continue;
    tocarCentro(a);
    return 1;
  }
  return 0;
}

static int tocarRevelar(void) {
  const PonteiroAlvo *alvos;
  int n=ponteiro_teste_lista(&alvos);
  for (int i=n-1;i>=0;i--) {
    const PonteiroAlvo *a=&alvos[i];
    // Fluxo 02 (Lote 4, uChfo): a pilula "Reveal comment" do leitor novo fica
    // na base esquerda do painel — estreita e baixa, longe do alvo de tela
    // cheia que fecha o leitor.
    if (a->focar || !a->ativar || a->w>600 || a->h<40 || a->h>80 || a->y<600 || a->y>800) continue;
    tocarCentro(a);
    return 1;
  }
  return 0;
}


// ===========================================================================
// FLUXO 02 · LOTES 3-6 — orbita de episodios, comunidade, estilos e movimento
// ===========================================================================

#include "ajustes_ux.h"
#include "badges.h"
#include "celbotao.h"
#include "detmais.h"
#include "episodios.h"
#include "rewatchui.h"
#include "anim.h"

static FILE *motionLog;
static void motionAbrir(void) {
  char nome[1024];
  if (!strcmp(saida,"-")) return;
  snprintf(nome,sizeof nome,"%s/../motion.log",saida);
  motionLog=fopen(nome,"w");
}
// TRACE = a medida bruta; PASS/FAIL = a assercao deterministica do Lote 6.
static void motionTra(const char *fmt, ...) {
  char b[320]; va_list ap; va_start(ap,fmt); vsnprintf(b,sizeof b,fmt,ap); va_end(ap);
  printf("  motion: %s\n",b);
  if (motionLog) fprintf(motionLog,"TRACE %s\n",b);
}
static void motionAssert(int ok,const char *fmt, ...) {
  char b[320]; va_list ap; va_start(ap,fmt); vsnprintf(b,sizeof b,fmt,ap); va_end(ap);
  printf("  motion %s: %s\n",ok?"PASS":"FAIL",b);
  if (motionLog) fprintf(motionLog,"%s %s\n",ok?"PASS":"FAIL",b);
  if (!ok) falhas++;
}

// Grava um estado cujo foco NAO passa por detail_shot_foco (leitores, menus):
// o rotulo sintetico e conferido pelo roteador de pares.
static void gravarLivre(const char *estado,const char *focoSintetico) {
  printf("estado=%s locale=%s foco=\"%s\"\n",estado,idioma_iso(ajustes_idioma()),focoSintetico);
  gravarPng("after",estado);
}

// Segura o OK por `ms` milissegundos reais e solta (o gesto mede SDL_GetTicks).
static void segurarOk(int ms) {
  eventoTecla(SDLK_RETURN,SDL_KEYDOWN);
  Uint32 ini=SDL_GetTicks();
  while (SDL_GetTicks()-ini<(Uint32)ms) quadros(1);
  eventoTecla(SDLK_RETURN,SDL_KEYUP);
  quadros(2); assentar();
}

// Reabre a pagina com outro estilo (paginaEstiloLocal 0 Orbit, 1 Tabs,
// 2 Stage, 3 Showcase). A chave e do aparelho; ajustes_dir rele o perfil.
static void reabrirEstilo(int estilo) {
  char s[260];
  snprintf(s,sizeof s,"idioma %d\ntrailerHero 1\ntrailerAuto 1\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\npaginaEstiloLocal %d\n",IDIOMA_EN,estilo);
  assert(dados_gravar_leve("ajustes.txt",s));
  ajustes_dir(dir);
  detail_fechar_seco();
  abrir(0);
}

// --- LOTE 3 · ORBITA -------------------------------------------------------

static void lote3Orbita(void) {
  abrir(0);
  medir("Continue S2:E2","o Continue escolhe o episodio com retomada");
  mover(SDLK_DOWN,1);
  medir("S2 E2","Baixo entra na orbita no episodio com retomada");
  mover(SDLK_UP,1);
  gravar("orbita-repouso","Season 2");
  mover(SDLK_LEFT,1);
  gravar("orbita-troca-temporada","Season 1");
  mover(SDLK_RIGHT,1);
  medir("Season 2","Direita devolve a pilula da temporada em curso");
  mover(SDLK_DOWN,1);
  medir("S2 E1","Baixo da pilula volta ao inicio da temporada");
  mover(SDLK_RIGHT,3);
  gravar("orbita-meio","S2 E4");
  // E-08: hold no episodio do meio abre o menu do episodio na TV.
  segurarOk(760);
  CONF(episodios_menu_aberto(),"hold no cartao abre o menu do episodio (E-08)");
  CONF(episodios_menu_foco()==0,"o menu do episodio entra com o foco na primeira linha");
  assentar();   // a mola do painel assenta com o foco na primeira linha
  gravarLivre("menu-episodio","menu:0");
  mover(SDLK_ESCAPE,1);
  CONF(!episodios_menu_aberto_qualquer(),"Back fecha o menu do episodio");
  // Vai para a temporada 1 pela pilula e mede o primeiro episodio.
  mover(SDLK_UP,1); mover(SDLK_LEFT,1);
  medir("Season 1","pilula da temporada anterior antes do OK");
  mover(SDLK_RETURN,1);
  medir("S1 E1","OK na pilula de uma temporada toda vista cai no primeiro episodio");
  mover(SDLK_LEFT,1);
  gravar("orbita-limite-primeiro","S1 E1");
  mover(SDLK_RIGHT,1);
  medir("S1 E2","Direita sai do limite normalmente");
  // Atravessa de volta: pilula Season 2 -> primeiro nao visto (S2 E2).
  mover(SDLK_UP,1); mover(SDLK_RIGHT,1);
  medir("Season 2","pilula de volta na temporada em curso");
  mover(SDLK_RETURN,1);
  medir("S2 E2","OK na pilula cai no proximo a ver, nao no E1 visto");
  mover(SDLK_LEFT,1);
  gravar("orbita-episodio-visto","S2 E1");
  // Replay com confirmacao (vcR3S): toque curto no episodio visto.
  mover(SDLK_RETURN,1);
  CONF(rewatchui_confirmar_aberta(),"toque curto no visto abre a confirmacao de replay");
  medir("Start over","a confirmacao entra com o foco em recomecar");
  gravarPng("prova","orbita-replay-confirma");
  mover(SDLK_ESCAPE,1);
  CONF(!rewatchui_confirmar_aberta(),"Back da confirmacao devolve a orbita");
  mover(SDLK_RIGHT,4);
  gravar("orbita-sem-arte","S2 E5");
  mover(SDLK_RIGHT,2);
  medir("S2 E7","ultimo episodio da temporada final");
  mover(SDLK_RIGHT,1);
  gravar("orbita-limite-ultimo","S2 E7");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","Back da orbita devolve o hero");
}

// --- LOTE 4 · COMUNIDADE E SPOILER ------------------------------------------

// Desce pela rolagem ate o rotulo aparecer no foco.
static void descerAte(const char *rotulo,int maxPassos) {
  char f[256];
  for (int i=0;i<=maxPassos;i++) {
    detail_shot_foco(f,sizeof f);
    if (!strcmp(f,rotulo)) return;
    mover(SDLK_DOWN,1);
  }
  detail_shot_foco(f,sizeof f);
  if (strcmp(f,rotulo)) printf("    medido <%s> procurando <%s>\n",f,rotulo);
}

static void lote4Comunidade(void) {
  abrir(0);
  mover(SDLK_DOWN,1);
  medir("S2 E2","orbita pronta para descer");
  descerAte("papaboogy",10);
  medir("papaboogy","o primeiro cartao de Comments e o spoiler, sem revelar");
  mover(SDLK_RETURN,1);
  CONF(!sinopse_aberta(),"OK na orbita nao revela nem abre leitor sobre spoiler");
  mover(SDLK_RIGHT,1);
  medir("toastedzen","o segundo cartao nao tem spoiler");
  mover(SDLK_RETURN,1);
  int oculto=-1;
  CONF(sinopse_shot_comentario(&oculto)==2 && !oculto,"OK abre o leitor direto no comentario sem spoiler");
  gravarLivre("comentario-leitor","leitor:2");
  mover(SDLK_RIGHT,1);
  CONF(sinopse_shot_comentario(&oculto)==3,"Direita pagina o leitor para o comentario seguinte");
  gravarLivre("comentario-pagina-2","leitor:3");
  mover(SDLK_LEFT,2);
  CONF(sinopse_shot_comentario(&oculto)==1 && oculto,"Esquerda chega ao spoiler protegido no leitor");
  gravarLivre("spoiler-oculto","leitor:1:protegido");
  mover(SDLK_RETURN,1);
  CONF(sinopse_shot_comentario(&oculto)==1 && !oculto,"OK deliberado revela o spoiler so no leitor");
  gravarLivre("spoiler-revelado","leitor:1:revelado");
  mover(SDLK_ESCAPE,1);
  // Frases: o leitor cheio abre direto do cartao.
  descerAte("Eddie Harrigan",10);
  medir("Eddie Harrigan","primeira frase da orbita de Quotes");
  mover(SDLK_RETURN,1);
  CONF(sinopse_shot_frase()==1,"OK na frase abre o leitor cheio");
  mover(SDLK_RIGHT,1);
  CONF(sinopse_shot_frase()==2,"Direita pagina o leitor de frases");
  // C-03 (x22br): a captura e na frase do Harry Da Souza, como na prancha.
  gravarLivre("frase-leitor","frase:2");
  mover(SDLK_ESCAPE,1);
  CONF(!sinopse_aberta(),"Back fecha o leitor de frases");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","Back das secoes retorna ao hero");
}

// --- LOTE 5 · ESTILOS --------------------------------------------------------

// MORE («…») do hero [spec]: ultima posicao da linha.
static void abrirMore(void) {
  mover(SDLK_RIGHT,7);
  medir("More options","o «…» e a ultima acao da linha do hero");
  mover(SDLK_RETURN,1);
  CONF(detmais_aberto(),"OK no «…» abre o More");
}

static void capturaMore(const char *estado50,const char *estadoAssentado) {
  abrirMore();
  detmais_shot_mola(0.5f);
  for (int i=0;i<4;i++) quadros(1);
  gravarLivre(estado50,"");
  detmais_shot_mola(-1.0f);
  for (int i=0;i<90 && !detmais_pronto();i++) quadros(1);
  assentar();
  char f[256]; detail_shot_foco(f,sizeof f);
  printf("  more assentado foco=<%s>\n",f);
  gravar(estadoAssentado,"Sources for S2:E2");
  mover(SDLK_ESCAPE,1);
  CONF(!detmais_aberto(),"Back fecha o More");
}

static void lote5Estilos(void) {
  // TABS (1)
  reabrirEstilo(1);
  gravar("tabs-entrada","Continue S2:E2");
  mover(SDLK_DOWN,1);
  medir("S2 E2","Tabs entra na orbita de episodios");
  mover(SDLK_ESCAPE,1);
  medir("Episodes","Back de Episodes sobe para a barra de abas");
  gravar("tabs-barra","Episodes");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","Back da barra devolve o hero das Tabs");
  capturaMore("tabs-more-50pct","tabs-more-assentado");
  // STAGE (2)
  reabrirEstilo(2);
  gravar("stage-entrada","Continue S2:E2");
  mover(SDLK_DOWN,1);
  medir("S2 E2","Stage entra na orbita de episodios");
  gravar("stage-episodio-palco","S2 E2");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","Back de Episodes no palco volta direto ao hero");
  capturaMore("stage-more-50pct","stage-more-assentado");
  // SHOWCASE (3)
  reabrirEstilo(3);
  gravar("showcase-entrada","Continue S2:E2");
  mover(SDLK_DOWN,1);
  gravar("showcase-episodes-proximo","S2 E2");
  mover(SDLK_ESCAPE,1);
  medir("Episodes","Back de Episodes na vitrine sobe para a barra");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","Back da barra devolve o hero da vitrine");
  // a vitrine nao tem 50% no mapa: so o assentado
  abrirMore();
  for (int i=0;i<90 && !detmais_pronto();i++) quadros(1);
  assentar();
  gravar("showcase-more-assentado","Sources for S2:E2");
  mover(SDLK_ESCAPE,1);
  CONF(!detmais_aberto(),"Back fecha o More na vitrine");
  reabrirEstilo(0);
}

// ABAS VAZIAS (B-05/D-05): a musica vazia derruba a secao de Music. Publica
// um album sem faixas e abre a aba pelo chip.
static void musicaVazia(void) {
  assert(mus_shot_publicar(ID_DADOS,2,"{\"album\":{\"titulo\":\"MobLand\",\"artista\":\"x\"},\"faixas\":[]}"));
}

static void lote5Vazios(void) {
  // TABS: chip Music na barra -> aba vazia
  reabrirEstilo(1);
  musicaVazia();   // abrir() republica o album cheio; esvazia DEPOIS de abrir
  mover(SDLK_DOWN,1); mover(SDLK_ESCAPE,1);
  medir("Episodes","barra de abas das Tabs pronta");
  mover(SDLK_RIGHT,6);
  medir("Music","chip de Music na barra das Tabs");
  mover(SDLK_RETURN,1);
  CONF(detail_shot_aba_vazia()==1,"Music vazia abre a aba vazia nas Tabs");
  gravar("tabs-aba-vazia","Music");
  mover(SDLK_ESCAPE,1); mover(SDLK_ESCAPE,1);
  // STAGE: a mesma aba vazia no palco
  reabrirEstilo(2);
  musicaVazia();
  mover(SDLK_DOWN,1);
  descerAte("Cast",12);
  medir("Cast","linha Sobre do palco alcancada");
  mover(SDLK_RIGHT,4);
  medir("Music","chip de Music na linha Sobre do palco");
  mover(SDLK_RETURN,1);
  CONF(detail_shot_aba_vazia()==1,"Music vazia abre a aba vazia no palco");
  gravar("stage-palco-vazio","Music");
  mover(SDLK_ESCAPE,1); mover(SDLK_ESCAPE,1);
  reabrirEstilo(0);
}

// P-01: a tela de Ajustes com a linha "Page style" focada.
static void lote5Settings(void) {
  ajustes_recursos("deploy/app/art");
  badges_carregar("deploy/app/art");
  detail_fechar_seco();
  ajustes_iniciar();
  CONF(ajustes_teste_focar_opcao(ajustes_teste_op_pagina_estilo()),"Page style existe na tela de Ajustes");
  for (int i=0;i<70;i++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
    ajustes_atualizar(1.f/60,SDL_GetTicks());
    celb_atualizar(1.f/60);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glViewport(0,0,1920,1080);
    glClearColor(0.025f,0.025f,0.03f,1.0f); glClear(GL_COLOR_BUFFER_BIT);
    ajustes_desenhar(SDL_GetTicks());
    SDL_Delay(6);
  }
  gravarLivre("settings-page-style","ajustes:page-style");
}

// --- LOTE 6 · MOVIMENTO ------------------------------------------------------

static void lote6Movimento(void) {
  anim_politica_reduzida=0;
  reabrirEstilo(0);
  // 1. ORBITA NORMAL: a mola leva tempo para girar e assenta no alvo exato.
  mover(SDLK_DOWN,1);
  medir("S2 E2","orbita pronta para a amostra de movimento");
  float s0=detail_shot_scroll_episodios();
  tecla(SDLK_RIGHT);           // S2 E2 -> S2 E3: alvo 460px a mais
  float meio=-1, atraso=-1;
  for (int i=0;i<200;i++) {
    detail_atualizar(1.f/60,SDL_GetTicks());
    float s=detail_shot_scroll_episodios();
    if (meio<0 && s>s0+30) meio=(float)i*(1000.f/60);
    if (fabsf(s-(s0+460.0f))<1.0f) { atraso=(float)i*(1000.f/60); break; }
    SDL_Delay(2);
  }
  motionTra("orbita normal: passo de 460px, movimento apos %.0f ms, assentado em %.0f ms",meio,atraso);
  motionAssert(meio>=0 && meio<300,"orbita comeca a girar antes de 300 ms (normal)");
  motionAssert(atraso>=100 && atraso<=1500,"orbita assenta no alvo entre 100 ms e 1,5 s (normal)");
  quadros(4);
  motionAssert(fabsf(detail_shot_scroll_episodios()-(s0+460.0f))<2.0f,"orbita assentada no passo exato de 460 px");
  gravarPng("prova","motion-orbita-normal");
  mover(SDLK_ESCAPE,1);
  // 2. ORBITA REDUZIDA: o mesmo passo e um SNAP (sem deslocamento da mola).
  anim_politica_reduzida=1;
  mover(SDLK_DOWN,1);
  s0=detail_shot_scroll_episodios();
  tecla(SDLK_RIGHT);
  detail_atualizar(1.f/60,SDL_GetTicks());
  float snap=detail_shot_scroll_episodios();
  motionTra("orbita reduzida: scroll %.1f -> %.1f num quadro",s0,snap);
  motionAssert(fabsf(snap-(s0+460.0f))<2.0f,"orbita reduzida pula ao alvo num unico quadro (snap)");
  gravarPng("prova","motion-orbita-reduzida");
  mover(SDLK_ESCAPE,1);
  // 3. HERO/pg REDUZIDO: fade linear de 120 ms (NV_MOTION_FADE_REDUCED_MS).
  {
    float amostras[16]; int n=0;
    tecla(SDLK_DOWN);
    while (detail_shot_pg()<1.0f && n<16) {
      detail_atualizar(1.f/60,SDL_GetTicks());
      amostras[n++]=detail_shot_pg();
      SDL_Delay(1);
    }
    motionTra("pg reduzido: %d quadros ate 1.0; p1=%.3f p2=%.3f",n,n>0?amostras[0]:-1,n>1?amostras[1]:-1);
    motionAssert(n<=9,"pg reduzido assenta em ate 9 quadros de 16,7 ms (120 ms + entrada)");
    float linear=1;
    if (n>3) { float passo=amostras[1]-amostras[0];
      for (int i=2;i<n-1;i++) if (fabsf((amostras[i]-amostras[i-1])-passo)>0.02f) linear=0; }
    motionAssert(n<=3 || linear,"pg reduzido e um fade linear, nao uma mola");
    gravarPng("prova","motion-pg-reduzido");
    mover(SDLK_ESCAPE,1);
  }
  // 4. HERO/pg NORMAL: a mola leva bem mais que 120 ms e cruza 65%.
  anim_politica_reduzida=0;
  {
    int q8=-1, qcruza=-1;
    tecla(SDLK_DOWN);
    for (int i=0;i<200;i++) {
      detail_atualizar(1.f/60,SDL_GetTicks());
      float p=detail_shot_pg();
      if (qcruza<0 && p>=0.65f) qcruza=i;
      if (q8<0 && i==7) q8=(int)(p*1000);
      if (p>=0.999f) break;
      SDL_Delay(1);
    }
    motionTra("pg normal: aos 8 quadros %.3f, cruzou 65%% no quadro %d",q8/1000.0f,qcruza);
    motionAssert(q8>=0 && q8<990,"pg normal ainda nao assentou em 8 quadros (mola, nao fade)");
    motionAssert(qcruza>0,"a subida do hero cruza 65%% da rolagem");
    gravarPng("prova","motion-pg-normal-65");
    mover(SDLK_ESCAPE,1);
  }
  // 5. MENU E-08 REDUZIDO: fade de 120 ms na TV (sem mola).
  anim_politica_reduzida=1;
  mover(SDLK_DOWN,1);
  mover(SDLK_RIGHT,2);
  {
    eventoTecla(SDLK_RETURN,SDL_KEYDOWN);
    Uint32 ini=SDL_GetTicks();
    while (SDL_GetTicks()-ini<760) quadros(1);
    eventoTecla(SDLK_RETURN,SDL_KEYUP);
    quadro(1.f/60);
    CONF(episodios_menu_aberto(),"menu E-08 aberto no movimento reduzido");
    float a60=-1, a130=-1;
    for (int i=0;i<20;i++) {
      detail_atualizar(1.f/60,SDL_GetTicks());
      if (a60<0 && i==3) {
        a60=episodios_menu_anim();
        // Prova visual do fade pela metade: rende o quadro AGORA (sem a
        // capsula de hold, que so existia enquanto o OK estava pressionado).
        // Antes a captura herdava o ultimo quadro do while de 760 ms — a
        // capsula em 100% e o menu ainda fechado.
        Uint32 agora=SDL_GetTicks();
        txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); ponteiro_quadro(agora);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glViewport(0,0,1920,1080);
        glClearColor(0,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        detail_desenhar(agora);
        ilha_relogio_visivel(!detail_relogio_oculto());
        ilha_posicionar(1);
        ilha_coberta(detail_cobre_ilha());
        ilha_desenhar(agora);
        ponteiro_desenhar();
        gravarPng("prova","motion-menu-e08-reduzido");
      }
      if (i==7) { a130=episodios_menu_anim(); break; }
      SDL_Delay(1);
    }
    motionTra("menu E-08 reduzido: anim %.3f aos 4 quadros, %.3f aos 8",a60,a130);
    motionAssert(a60>0.3f && a60<0.7f,"menu E-08 reduzido em fade pela metade aos ~67 ms");
    motionAssert(a130>=0.999f,"menu E-08 reduzido completo aos ~133 ms (120 ms de fade)");
    mover(SDLK_ESCAPE,1);
  }
  // 6. MENU E-08 NORMAL: mola mais lenta que o fade de 120 ms.
  anim_politica_reduzida=0;
  {
    eventoTecla(SDLK_RETURN,SDL_KEYDOWN);
    Uint32 ini=SDL_GetTicks();
    while (SDL_GetTicks()-ini<760) quadros(1);
    eventoTecla(SDLK_RETURN,SDL_KEYUP);
    quadro(1.f/60);
    CONF(episodios_menu_aberto(),"menu E-08 aberto no movimento normal");
    float a8=-1, aFinal=-1; int quadrosAte=0;
    for (int i=0;i<160;i++) {
      detail_atualizar(1.f/60,SDL_GetTicks());
      if (i==7) a8=episodios_menu_anim();
      if (episodios_menu_anim()>=0.999f) { aFinal=episodios_menu_anim(); quadrosAte=i; break; }
      SDL_Delay(1);
    }
    motionTra("menu E-08 normal: anim %.3f aos 8 quadros, completo em %d",a8,quadrosAte);
    motionAssert(a8>=0 && a8<0.999f,"menu E-08 normal nao assentou em 8 quadros (mola)");
    motionAssert(aFinal>=0.999f,"menu E-08 normal assenta pela mola");
    mover(SDLK_ESCAPE,1);
    mover(SDLK_ESCAPE,1);
  }
  // 7. RESPIRACAO DO PALCO: so existe no movimento normal.
  reabrirEstilo(2);
  anim_politica_reduzida=0;
  float maior=0;
  Uint32 ini2=SDL_GetTicks();
  while (SDL_GetTicks()-ini2<3500) {
    quadros(2);
    float r=fabsf(detail_shot_palco_respirar());
    if (r>maior) maior=r;
  }
  motionTra("palco normal: |respirar| max %.2f px em 3,5 s",maior);
  motionAssert(maior>1.0f,"o palco respira no movimento normal");
  anim_politica_reduzida=1;
  quadros(3);
  motionAssert(fabsf(detail_shot_palco_respirar())<0.01f,"o palco NAO respira no movimento reduzido");
  anim_politica_reduzida=0;
  reabrirEstilo(0);
}

// --- REVISAO DO PR #1028 (Devin, BUG_0001..BUG_0007) --------------------------
// Cada cenario reproduz o achado pelo mesmo caminho de producao (D-pad, toque
// e roteador de app.c). Nenhum deles grava estado= (fora dos 27 pares).

#include "epcoment.h"

static int contarAlvos(float y,float h,int b) {
  const PonteiroAlvo *alvos;
  int n=ponteiro_teste_lista(&alvos), k=0;
  for (int i=0;i<n;i++)
    if (alvos[i].focar && fabsf(alvos[i].y-y)<1.5f && fabsf(alvos[i].h-h)<1.5f && (b<0 || alvos[i].b==b)) k++;
  return k;
}
static const PonteiroAlvo *alvoCartao(float h,int b) {
  const PonteiroAlvo *alvos;
  int n=ponteiro_teste_lista(&alvos);
  for (int i=n-1;i>=0;i--)
    if (alvos[i].focar && !alvos[i].ativar && fabsf(alvos[i].h-h)<1.5f && alvos[i].b==b) return &alvos[i];
  return NULL;
}

static void reabrirEstiloEscala(int estilo,int escala) {
  char s[260];
  snprintf(s,sizeof s,"idioma %d\ntrailerHero 1\ntrailerAuto 1\nescalaTextoLocal %d\nescalaTextoVersaoLocal 1\npaginaEstiloLocal %d\n",IDIOMA_EN,escala,estilo);
  assert(dados_gravar_leve("ajustes.txt",s));
  ajustes_dir(dir);
  detail_fechar_seco();
  abrir(0);
}

// BUG_0002: o "Marcar como util" do spoiler revelado (C-05) e o alvo de foco
// do leitor: OK e toque alternam a marca, Back fecha, Esq/Dir paginam.
static void revisaoUtil(void) {
  reabrirEstilo(0);
  mover(SDLK_DOWN,1);
  descerAte("papaboogy",10);
  mover(SDLK_RIGHT,1); mover(SDLK_RETURN,1); mover(SDLK_LEFT,1);
  int oculto=-1;
  CONF(sinopse_shot_comentario(&oculto)==1 && oculto,"BUG_0002: leitor no spoiler protegido");
  mover(SDLK_RETURN,1);
  CONF(sinopse_shot_comentario(&oculto)==1 && !oculto && sinopse_shot_util()==0,"BUG_0002: spoiler revelado, ainda nao marcado como util");
  mover(SDLK_RETURN,1);
  CONF(sinopse_aberta() && sinopse_shot_util()==1,"BUG_0002: OK no Mark as helpful marca o comentario e mantem o leitor");
  gravarPng("prova","revisao-util-marcado");
  CONF(tocarRevelar() && sinopse_aberta() && sinopse_shot_util()==0,"BUG_0002: o toque na pilula alterna a marca (alvo de ponteiro)");
  mover(SDLK_RIGHT,1);
  CONF(sinopse_shot_comentario(&oculto)==2,"BUG_0002: Direita continua paginando o leitor");
  mover(SDLK_ESCAPE,1);
  CONF(!sinopse_aberta(),"BUG_0002: Back continua fechando o leitor");
  mover(SDLK_ESCAPE,1);
}

// BUG_0003: no palco, levar o seletor de secoes ate Episodes (sem OK) mantem
// o palco de episodios e o seletor na tela.
static void revisaoPalcoSeletor(void) {
  reabrirEstilo(2);
  mover(SDLK_DOWN,1);
  descerAte("Cast",12);
  medir("Cast","BUG_0003: seletor de secoes do palco alcancado");
  gravarPng("prova","revisao-palco-seletor-cast");
  mover(SDLK_LEFT,2);
  medir("Episodes","BUG_0003: seletor no chip Episodes sem OK");
  quadros(3);
  gravarPng("prova","revisao-palco-seletor-episodes");
  int alvos=contarAlvos(968.0f,52.0f,-1);
  printf("    alvos do seletor do palco: %d\n",alvos);
  CONF(alvos>=6,"BUG_0003: o seletor do palco segue desenhado com o foco em Episodes");
  mover(SDLK_RIGHT,1);
  gravarPng("prova","revisao-palco-seletor-ratings");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","BUG_0003: Back do seletor do palco volta ao hero");
}

static void vitrineCapturarMusica(void) {
  int vidroAnterior=ajustes_vidro();
  for (int vidro=0;vidro<=1;vidro++) {
    ajustes_definir_vidro(vidro);
    album(12);
    assentar();
    CONF(ajustes_vidro()==vidro && mus_faixas(ID_DADOS,2)==12,"vitrine: album com 12 faixas no material da captura");
    gravarPng("prova",vidro ? "musica-12-faixas-vidro" : "musica-12-faixas-solido");
    album(0);
    assentar();
    CONF(mus_faixas(ID_DADOS,2)==0,"vitrine: album sem total disponivel na captura");
    gravarPng("prova",vidro ? "musica-sem-total-vidro" : "musica-sem-total-solido");
  }
  ajustes_definir_vidro(vidroAnterior);
  album(18);
}

// BUG_0004: a 130% (~1477x831 virtuais) os cartoes da vitrine ficam na tela e
// o cartao em foco rola para dentro dela; a 100% nada muda (S-01..S-03).
static void revisaoVitrine130(void) {
  reabrirEstiloEscala(3,5);
  CONF(fabsf(ajustes_escala_texto()-1.3f)<.001f,"BUG_0004: escala de 130% ativa");
  mover(SDLK_DOWN,1); mover(SDLK_ESCAPE,1);
  medir("Episodes","BUG_0004: barra da vitrine a 130%");
  for (int c=0;c<7;c++) {
    const PonteiroAlvo *a=alvoCartao(147.0f*1.3f,c);
    char f[256]; detail_shot_foco(f,sizeof f);
    if (a) printf("    130%% foco=<%s> cartao %d: x=%.0f y=%.0f w=%.0f h=%.0f\n",f,c,a->x,a->y,a->w,a->h);
    char msg[160]; snprintf(msg,sizeof msg,"BUG_0004: cartao %d em foco inteiro na tela a 130%%",c);
    CONF(a && a->x>=0 && a->y>=0 && a->x+a->w<=1920.5f && a->y+a->h<=1080.5f,msg);
    CONF(a && a->y >= dethero_piso() * 1.3f + 24.0f, "BUG_0004: cartao da vitrine a 130% nao sobrepoe o progresso do hero");
    if (c==6) gravarPng("prova","revisao-vitrine-130-music");
    if (c<6) mover(SDLK_RIGHT,1);
  }
  medir("Music","BUG_0004: ultimo cartao da vitrine a 130%");
  reabrirEstiloEscala(3,2);
  mover(SDLK_DOWN,1); mover(SDLK_ESCAPE,1); mover(SDLK_RIGHT,6);
  const PonteiroAlvo *a=alvoCartao(147.0f,6);
  CONF(a && fabsf(a->x-(96.0f+6*248.0f))<.5f && fabsf(a->y-819.0f)<.5f,"BUG_0004: a 100% o cartao Music fica em x1584 y819 (S-01)");
  vitrineCapturarMusica();
  mover(SDLK_ESCAPE,1); mover(SDLK_ESCAPE,1);
}

// BUG_0005: o menu do episodio da TV (E-08) nao tem painel de comentarios; os
// comentarios nao podem capturar Direita/Cima/Baixo/OK do menu.
static void revisaoMenuTvComentarios(void) {
  reabrirEstilo(0);
  extras_shot_comentarios_ep(ID_DADOS,2,4,
    "[{\"username\":\"epfan\",\"language\":\"en\",\"created_at\":\"2026-04-03T21:33:00Z\",\"comment\":\"Great episode.\",\"likes\":3,\"user_rating\":9},"
    "{\"username\":\"epfan2\",\"language\":\"en\",\"created_at\":\"2026-04-04T21:33:00Z\",\"comment\":\"Loved the ending.\",\"likes\":2,\"user_rating\":7}]");
  mover(SDLK_DOWN,1);
  mover(SDLK_RIGHT,2);
  medir("S2 E4","BUG_0005: cartao S2 E4 para o menu do episodio");
  segurarOk(760);
  CONF(episodios_menu_aberto(),"BUG_0005: menu do episodio aberto na TV");
  int f0=episodios_menu_foco();
  mover(SDLK_DOWN,1);
  int f1=episodios_menu_foco();
  mover(SDLK_UP,1);
  CONF(f1!=f0 && episodios_menu_foco()==f0,"BUG_0005: Cima/Baixo andam no menu antes de Direita");
  mover(SDLK_RIGHT,1);
  CONF(epcoment_foco()<0,"BUG_0005: Direita nao entra num painel de comentarios invisivel");
  mover(SDLK_DOWN,1);
  CONF(episodios_menu_foco()==f1,"BUG_0005: Baixo depois de Direita continua no menu do episodio");
  mover(SDLK_ESCAPE,1);
  CONF(!episodios_menu_aberto_qualquer(),"BUG_0005: Back fecha o menu do episodio");
  mover(SDLK_ESCAPE,1);
}

// BUG_0006: Tabs/Showcase com a aba vazia aberta: o 1o Back fecha so o painel
// (foco no chip), o 2o volta ao hero.
static void revisaoBackAbaVazia(int estilo,int passos) {
  reabrirEstilo(estilo);
  musicaVazia();
  mover(SDLK_DOWN,1); mover(SDLK_ESCAPE,1);
  mover(SDLK_RIGHT,passos);
  medir("Music","BUG_0006: chip Music na barra");
  mover(SDLK_RETURN,1);
  CONF(detail_shot_aba_vazia()==1,"BUG_0006: aba vazia aberta");
  mover(SDLK_ESCAPE,1);
  CONF(detail_shot_aba_vazia()==0,"BUG_0006: o 1o Back fecha o painel da aba vazia");
  medir("Music","BUG_0006: o 1o Back mantem o foco no chip da aba");
  mover(SDLK_ESCAPE,1);
  medir("Continue S2:E2","BUG_0006: o 2o Back volta ao hero");
}

// BUG_0007: com o More aberto na vitrine, os cartoes seguem no quadro (S-03)
// mas nao registram alvos de ponteiro por cima da ilha.
static void revisaoVitrineMore(void) {
  reabrirEstilo(3);
  quadros(2);
  CONF(contarAlvos(819.0f,147.0f,-1)==7,"BUG_0007: a vitrine registra os 7 cartoes com o More fechado");
  abrirMore();
  for (int i=0;i<90 && !detmais_pronto();i++) quadros(1);
  assentar();
  int n=contarAlvos(819.0f,147.0f,-1);
  printf("    alvos de cartao com o More aberto: %d\n",n);
  CONF(n==0,"BUG_0007: com o More aberto os cartoes da vitrine nao roubam o ponteiro");
  mover(SDLK_ESCAPE,1);
  CONF(!detmais_aberto(),"BUG_0007: Back fecha o More");
}

// BUG_0001: Page style no More abre Settings › Page style (P-01) pelo roteador.
static void revisaoMoreEstilo(void) {
  reabrirEstilo(0);
  abrirMore();
  for (int i=0;i<90 && !detmais_pronto();i++) quadros(1);
  assentar();
  for (int i=0;i<16 && detmais_acao(detmais_foco())!=DMAIS_ESTILO;i++) mover(SDLK_DOWN,1);
  CONF(detmais_acao(detmais_foco())==DMAIS_ESTILO,"BUG_0001: linha Page style em foco no More");
  mover(SDLK_RETURN,1);
  quadros(30);
  printf("    tela=<%s> opcao=%d esperada=%d\n",app_tela_nome(),ajustes_opcao_em_foco(),ajustes_teste_op_pagina_estilo());
  CONF(!strcmp(app_tela_nome(),"ajustes"),"BUG_0001: Page style do More abre a tela de Ajustes");
  CONF(ajustes_opcao_em_foco()==ajustes_teste_op_pagina_estilo(),"BUG_0001: Ajustes abre com o foco em Page style");
}


// ===========================================================================
// REVISAO DA PONTA 8c05c2373 — preferencia de fonte das notas de episodio
// (0001) e hover da vitrine a 130% (0002). Os CONFs codificam o comportamento
// corrigido; na arvore sem o remendo eles falham com os valores crus impressos.
// ===========================================================================

static void catalogoSemNotasDiretas(void) {
  CatEp eps[17]={0};
  for (int i=0;i<10;i++) { eps[i].temporada=1; eps[i].episodio=i+1; }
  for (int i=0;i<7;i++) { eps[i+10].temporada=2; eps[i+10].episodio=i+1; }
  cat_definir_episodios(0,eps,17);
}

static void notaEpModo(int modo) {
  char s[260];
  snprintf(s,sizeof s,"idioma %d\nnotaEpisodio %d\n",IDIOMA_EN,modo);
  assert(dados_gravar_leve("ajustes.txt",s));
  ajustes_dir(dir);
}

static void reservasNotaEp(const int *trakt,const int *tmdb) {
  if (trakt) extras_shot_notas_temporada(2,trakt,7);
  if (tmdb) extras_shot_notas_temporada_tmdb(2,tmdb,7);
  assentar();
}

static int colNotaEp(int c,int *fonte) { return detail_shot_nota_ep(c,fonte); }

static void revisaoFonteNotaEp(void) {
  const int trakt7[]={81,84,79,86,88,82,91};
  const int tmdb7[]={71,74,69,76,78,72,77};
  // A) reserva so-Trakt com preferencia so-TMDB: nada pode vazar.
  notaEpModo(2);
  detail_fechar_seco(); abrir(0);
  catalogoSemNotasDiretas();
  reservasNotaEp(trakt7,NULL);
  int vazou=0;
  for (int c=0;c<7;c++) { int f=-2,v=colNotaEp(c,&f);
    printf("    [0001] reserva-Trakt modo-TMDB col %d nota=%d fonte=%d\n",c,v,f);
    if (v>0) vazou++; }
  CONF(!vazou,"0001: reserva Trakt invisivel na preferencia so-TMDB");
  // B) reserva so-TMDB na mesma preferencia: aparece com fonte efetiva TMDB.
  detail_fechar_seco(); abrir(0);
  catalogoSemNotasDiretas();
  reservasNotaEp(NULL,tmdb7);
  int vis=0, fonteOk=1;
  for (int c=0;c<7;c++) { int f=-2,v=colNotaEp(c,&f);
    printf("    [0001] reserva-TMDB modo-TMDB col %d nota=%d fonte=%d\n",c,v,f);
    if (v>0) { vis++; if (f!=EX_TMDB) fonteOk=0; } }
  CONF(vis==7,"0001: reserva TMDB visivel nas 7 colunas na preferencia so-TMDB");
  CONF(fonteOk,"0001: fonte efetiva TMDB reportada como TMDB");
  // C) as DUAS fontes tem nota para o mesmo episodio e so TMDB esta ligada:
  // mostra a nota TMDB (71..), nao a Trakt (81..) e nem some com a nota.
  detail_fechar_seco(); abrir(0);
  catalogoSemNotasDiretas();
  reservasNotaEp(trakt7,tmdb7);
  int certas=0;
  for (int c=0;c<7;c++) { int f=-2,v=colNotaEp(c,&f);
    printf("    [0001] duas-fontes modo-TMDB col %d nota=%d fonte=%d (esperada %d)\n",c,v,f,tmdb7[c]);
    if (v==tmdb7[c] && f==EX_TMDB) certas++; }
  CONF(certas==7,"0001: duas fontes no mesmo episodio, so-TMDB ligada: mostra a nota TMDB");
  // D) controle do caminho de sempre: modo seguir-titulo com Trakt ligada, a
  // reserva Trakt continua mandando — a trava nao mata o caso da 4e7c4b809.
  notaEpModo(0);
  detail_fechar_seco(); abrir(0);
  catalogoSemNotasDiretas();
  reservasNotaEp(trakt7,tmdb7);
  int traktWin=0;
  for (int c=0;c<7;c++) { int f=-2,v=colNotaEp(c,&f);
    printf("    [0001] duas-fontes seguir-titulo col %d nota=%d fonte=%d (esperada %d)\n",c,v,f,trakt7[c]);
    if (v==trakt7[c] && f==EX_TRAKT) traktWin++; }
  CONF(traktWin==7,"0001: seguir-titulo preserva a precedencia Trakt da fusao historica");
  // Repoe o ambiente para os proximos blocos da suite.
  notaEpModo(0);
  detail_fechar_seco(); abrir(0);
  assentar();
}

static void injetarMotion(float x,float y) {
  SDL_Event e={0};
  e.type=SDL_MOUSEMOTION; e.motion.x=(int)(x+.5f); e.motion.y=(int)(y+.5f);
  e.motion.which=0; e.motion.timestamp=SDL_GetTicks();
  despachar(&e);
}
static void hoverMouse(float x,float y) {
  // Depois de teclas o cursor escondido exige 350 ms e 32+ px de deslocamento
  // do ponto de retomada (filtro de tremor): varre de longe ate o alvo, como
  // uma mao de verdade, e entao fica parada sobre ele.
  float x0=x-140.0f; if (x0<8) x0=8;
  for (int i=0;i<50;i++) {
    float t=(float)i/49.0f;
    injetarMotion(x0+(x-x0)*t,y);
    quadro(1.f/60); SDL_Delay(9);
  }
  for (int i=0;i<40;i++) { quadro(1.f/60); SDL_Delay(8); }
  assentar();
}
static void clicarMouse(float x,float y) {
  SDL_Event e={0};
  e.type=SDL_MOUSEBUTTONDOWN; e.button.button=SDL_BUTTON_LEFT;
  e.button.x=(int)(x+.5f); e.button.y=(int)(y+.5f);
  e.button.which=0; e.button.timestamp=SDL_GetTicks();
  despachar(&e); quadros(2);
  memset(&e,0,sizeof e);
  e.type=SDL_MOUSEBUTTONUP; e.button.button=SDL_BUTTON_LEFT;
  e.button.x=(int)(x+.5f); e.button.y=(int)(y+.5f);
  e.button.which=0; e.button.timestamp=SDL_GetTicks();
  despachar(&e);
  for (int i=0;i<24;i++) { quadro(1.f/60); SDL_Delay(8); }
  assentar();
}

// 0002: a 130%, hover no cartao Quotes (5) nao desloca a fileira; o clique
// ativa exatamente o cartao sob o ponteiro — o mesmo destino do OK no chip
// pelo controle remoto (controle), jamais o vizinho Music.
static void revisaoHoverCliqueVitrine(void) {
  reabrirEstiloEscala(3,5);
  mover(SDLK_DOWN,1); mover(SDLK_ESCAPE,1);
  medir("Episodes","0002: barra da vitrine a 130%");
  const PonteiroAlvo *a5=alvoCartao(147.0f*1.3f,5);
  CONF(a5!=NULL,"0002: cartao Quotes registrado parcialmente a 130%");
  if (!a5) return;
  float x0=a5->x, mx=a5->x+a5->w*.5f, my=a5->y+a5->h*.5f;
  if (mx>1900) mx=1900;
  hoverMouse(mx,my);
  char f[256]; detail_shot_foco(f,sizeof f);
  printf("    [0002] pos-hover foco=<%s>\n",f);
  const PonteiroAlvo *b5=alvoCartao(147.0f*1.3f,5);
  printf("    [0002] cartao5 x: antes=%.1f depois=%.1f\n",x0,b5?b5->x:-1.f);
  CONF(strstr(f,"Quotes")!=NULL,"0002: hover foca o cartao Quotes");
  CONF(b5 && fabsf(b5->x-x0)<1.5f,"0002: a fileira nao se move sob o ponteiro parado");
  int hit=ponteiro_teste_hit(mx,my);
  const PonteiroAlvo *alv; int nn=ponteiro_teste_lista(&alv);
  CONF(hit>=0 && hit<nn && alv[hit].b==5 && alv[hit].focar && !alv[hit].ativar,
       "0002: o hit-test no ponto do clique resolve o proprio cartao Quotes");
  clicarMouse(mx,my);
  char fClick[256]; detail_shot_foco(fClick,sizeof fClick);
  printf("    [0002] pos-clique foco=<%s> musicaui=%d\n",fClick,musicaui_aberta());
  CONF(!musicaui_aberta(),"0002: o clique NAO cai no cartao vizinho Music");
  // Controle: o mesmo destino pelo remoto — descer ate a barra, 5x Direita, OK.
  reabrirEstiloEscala(3,5);
  mover(SDLK_DOWN,1); mover(SDLK_ESCAPE,1);
  mover(SDLK_RIGHT,5);
  medir("Quotes","0002: controle remoto alcanca o chip Quotes");
  mover(SDLK_RETURN,1);
  char fRemoto[256]; detail_shot_foco(fRemoto,sizeof fRemoto);
  printf("    [0002] clique=<%s> remoto=<%s>\n",fClick,fRemoto);
  CONF(!strcmp(fClick,fRemoto),"0002: ativacao por clique tem o mesmo destino do controle remoto");
  mover(SDLK_ESCAPE,1); mover(SDLK_ESCAPE,1);
  reabrirEstiloEscala(3,2);
}

static void revisaoPr1028(void) {
  anim_politica_reduzida=0;
  revisaoUtil();
  revisaoPalcoSeletor();
  revisaoVitrine130();
  revisaoMenuTvComentarios();
  revisaoBackAbaVazia(1,6);
  revisaoBackAbaVazia(3,6);
  revisaoVitrineMore();
  revisaoMoreEstilo();
  revisaoFonteNotaEp();
  revisaoHoverCliqueVitrine();
}

int main(int argc,char **argv) {
  dir=getenv("NUVIO_DADOS"); assets=getenv("FLUXO02_LOTE2_ASSETS"); saida=argc>1 ? argv[1] : "-";
  assert(dir && assets);
  setenv("TZ","UTC",1); tzset();
  dados_iniciar(dir); ajustes(-1);
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);
  metaPedida=SDL_CreateSemaphore(0); metaLiberada=SDL_CreateSemaphore(0);
  assert(metaPedida && metaLiberada);
  metaprov_shot_get(metaFixture);
  IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#endif
  SDL_Window *janela=SDL_CreateWindow("Fluxo 02",0,0,64,64,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  assert(janela);
  SDL_GLContext gl=SDL_GL_CreateContext(janela);
  assert(gl);
  glGenTextures(1,&textura); glBindTexture(GL_TEXTURE_2D,textura);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1920,1080,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
  glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textura,0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(1920,1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app",1)); tex_iniciar(96);
  gfx_icones_dir("deploy/app/art"); logoapp_iniciar("deploy/app/art");
  app_shot_sessao_pronta(); ponteiro_teste_janela(1920,1080); ponteiro_teste_toque(1);
  // B-04/D-04/S-03 (nGLkT/oqBbl/eMZh8): o menu More da prancha tem 10 linhas,
  // com "Add to a list" (conta Trakt) e "Recommend to a friend" (servico de
  // recados). Sao os mesmos gates de producao, acesos pelo hook de captura —
  // nada de desenho falso: a linha so aparece porque o estado existe.
  trakt_shot_ativo(1); nvbackend_shot_rec_ativo(1);
  CONF(ajustes_escala_texto()==1 && !strcmp(idioma_iso(ajustes_idioma()),"en"),"escala e locale do mapa");
  // Aquecer os arquivos locais pelo cache de produção antes de amostrar a mola.
  const char *const imagens[]={"tcl-ep1.jpg","tcl-ep2.jpg","tcl-ep3.jpg","tcl-ep4.jpg"};
  for (int i=0;i<4;i++) {
    char arq[256]; caminho(arq,sizeof arq,imagens[i]);
    for (int j=0;j<90 && !tex_obter(arq);j++) { tex_bombear(12); SDL_Delay(4); }
  }
  motionAbrir();
  lote3Orbita(); lote4Comunidade(); lote5Estilos(); lote5Vazios(); lote5Settings(); lote6Movimento();
  revisaoPr1028();
  detail_fechar_seco();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(janela);
  if (motionLog) fclose(motionLog);
  printf("fluxo02_3a6: %s\n",falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
