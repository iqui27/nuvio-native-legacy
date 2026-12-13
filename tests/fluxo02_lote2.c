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

static void album(void) {
  const char *const nomes[]={"Starlight (MobLand Main Title)","Stick or Twist","Harrigans’ War","Sins of the Father","Starlight (Reprise)",
    "The Fixer","The River","Family","The Drop","London","Favors","Old Debts","Soho","The Truce","A Long Night","The Table","Eddie","Kingmaker"};
  char capa[256], json[8000];
  caminho(capa,sizeof capa,"tcl-ep4.jpg");
  size_t off=(size_t)snprintf(json,sizeof json,"{\"album\":{\"titulo\":\"MobLand\",\"artista\":\"Matt Bellamy & Ilan Eshkeri\",\"capa\":\"%s\"},\"faixas\":[",capa);
  const char *const artes[]={ARTE,"tcl-ep1.jpg","tcl-ep4.jpg","tcl-ep2.jpg","tcl-ep3.jpg"};
  for (int i=0;i<18;i++) {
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
    "{\"username\":\"papaboogy\",\"language\":\"en\",\"created_at\":\"2026-11-23T21:33:00Z\",\"comment\":\"Episode seven has a surprising ending.\",\"likes\":212,\"user_rating\":10,\"spoiler\":true},"
    "{\"username\":\"toastedzen\",\"language\":\"en\",\"created_at\":\"2026-11-27T21:33:00Z\",\"comment\":\"Not many things on TV I enjoy more than Tom Hardy in full London fixer mode with Guy Ritchie pacing.\",\"likes\":124,\"user_rating\":8},"
    "{\"username\":\"TrUSP33D\",\"language\":\"en\",\"created_at\":\"2026-11-25T21:33:00Z\",\"comment\":\"The opening episode grabs you by the collar in five minutes and never lets go.\",\"likes\":86,\"user_rating\":8}]";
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
    const int duracao[]={45,44,41,46,48,50,52};
    const char *const imagens[]={"tcl-ep1.jpg","tcl-ep2.jpg","tcl-ep3.jpg","tcl-ep4.jpg"};
    CatEp eps[17]={0};
    for (int i=0;i<10;i++) {
      eps[i].temporada=1; eps[i].episodio=i+1;
      vistoep_definir(id,1,i+1,1);
    }
    for (int i=0;i<7;i++) {
      CatEp *ep=&eps[i+10];
      ep->temporada=2; ep->episodio=i+1; ep->nota=ep->notaImdb=notas[i];
      snprintf(ep->nome,sizeof ep->nome,"%s",titulos[i]);
      snprintf(ep->dataIso,sizeof ep->dataIso,"%s",datas[i]);
      snprintf(ep->duracao,sizeof ep->duracao,"%dm",duracao[i]);
      if (i<4) caminho(ep->thumb,sizeof ep->thumb,imagens[i]);
    }
    strcpy(eps[11].sinopse,"Harry tracks a leaking courier through Soho while Conrad forces an uneasy truce between the families.");
    cat_definir_episodios(0,eps,17);
    vistoep_definir(id,2,1,1);
  }
  frases(id,vazio);
  const HomeItem origem={0};
  detail_abrir(&origem);
  publicarExtras(id,vazio);
  if (!vazio) album();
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

static int tocarAlvo(int c,float y,float h);
static int tocarControle(int faixa,int acao);
static int tocarRevelar(void);

static PonteiroAlvo alvoLeitura(float y,float h) {
  const PonteiroAlvo *alvos;
  int n=ponteiro_teste_lista(&alvos);
  for (int i=n-1;i>=0;i--) {
    if (alvos[i].focar && alvos[i].h==h && fabsf(alvos[i].y-y)<20) return alvos[i];
  }
  return (PonteiroAlvo){0};
}

static void trocarEpisodioDuranteOK(void) {
  CatEp eps[17];
  for (int i=0;i<17;i++) eps[i]=*cat_episodio(0,i);
  eventoTecla(SDLK_RETURN,SDL_KEYDOWN);
  // Sem S2 E1, a coluna 1 passa de S2 E2 para S2 E3 no catálogo republicado.
  CatEp atualizados[16];
  memcpy(atualizados,eps,10*sizeof eps[0]);
  memcpy(atualizados+10,eps+11,6*sizeof eps[0]);
  cat_definir_episodios(0,atualizados,16);
  quadro(0);
  CONF(cat_episodio(0,11)->episodio==3,"a republicação troca S2 E2 por S2 E3 na coluna armada");
  eventoTecla(SDLK_RETURN,SDL_KEYUP);
  CONF(reacao_nota(ID_DADOS ":2:2")==0 && reacao_nota(ID_DADOS ":2:3")==0,
       "republicar episódios entre KEYDOWN e KEYUP invalida a reação armada");
  cat_definir_episodios(0,eps,17);
  assentar();
}

static void setasDuranteEntrada(void) {
  tecla(SDLK_DOWN);
  tecla(SDLK_UP);
  assentar();
  medir("Continue S2:E2","Baixo e Cima rápidos devolvem o foco ao hero");

  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  assentar();
  medir("S2 E2","Baixo e Baixo rápidos preservam o episódio lembrado no Progresso");
  mover(SDLK_DOWN,1); mover(SDLK_DOWN,2);
  medir("Cast","de Progress, Ratings inclui a linha de reações antes de About");
  mover(SDLK_ESCAPE,1);

  assentar();
  tecla(SDLK_DOWN);
  CONF(detail_shot_rolagem()<.65f,"nova entrada começou antes do Back rápido");
  tecla(SDLK_ESCAPE);
  assentar();
  medir("Continue S2:E2","Back durante a entrada retorna ao hero e encerra a mola");
}

static void cheios(void) {
  abrir(0);
  medir("Continue S2:E2","o Continue escolhe o episódio com retomada");
  setasDuranteEntrada();
  tecla(SDLK_DOWN);
  for (int i=0;i<600 && detail_shot_rolagem()<.65f;i++) detail_atualizar(.001f,SDL_GetTicks());
  quadro(0);
  float p=detail_shot_rolagem();
  CONF(fabsf(p-.65f)<.004f,"a mola real cruza 65% na entrada");
  gravar("rolagem-transicao-65","");
  tecla(SDLK_RETURN);
  CONF(!detail_pediu_reproduzir(),"OK durante a transição não toca o episódio");
  eventoTecla(SDLK_RETURN,SDL_KEYDOWN);
  assentar();
  eventoTecla(SDLK_RETURN,SDL_KEYDOWN); // TPK repete KEYDOWN sem a flag repeat.
  eventoTecla(SDLK_RETURN,SDL_KEYUP);
  CONF(!detail_pediu_reproduzir(),"OK pressionado durante a mola continua bloqueado ao soltar depois");
  gravar("episodes-assentado","S2 E2");
  CONF(!ajustes_detalhe_progresso_trilha(),"perfil antigo sem a chave usa Barras por padrão");
  mover(SDLK_DOWN,1); gravar("progress-padrao","S2 E2");
  ajustes(1);
  CONF(ajustes_detalhe_progresso_trilha(),"preferência de Trilha lida do perfil de teste");
  assentar(); gravar("progress-trilha","S2 E2");
  mover(SDLK_RIGHT,1);
  medir("S2 E3","a Trilha focaliza o vale");
  gravarPng("prova","trilha-baixa-focada");
  mover(SDLK_RIGHT,4);
  medir("S2 E7","a Trilha focaliza o pico");
  gravarPng("prova","trilha-pico-focado");
  mover(SDLK_LEFT,5);
  tecla(SDLK_RETURN);
  int temp=0, ep=0;
  CONF(detail_pediu_reproduzir() && detail_ep_foco(&temp,&ep) && temp==2 && ep==2,
       "OK na Trilha pede a reprodução real do ponto S2 E2");
  ajustes(0);
  mover(SDLK_DOWN,2);
  CONF(reacao_nota(ID_DADOS ":2:2")==0,"o Ratings canônico começa sem voto salvo no cartão");
  gravar("ratings","S2 E2");
  mover(SDLK_DOWN,1); medir("Loved it","Baixo entra nas reações sem roubar o foco inicial da nota");
  gravarPng("prova","ratings-reacoes-focadas");
  mover(SDLK_RIGHT,1); medir("Liked it","Direita move o destaque entre as reações");
  mover(SDLK_UP,1); medir("S2 E2","Cima devolve o foco à nota do episódio");
  mover(SDLK_DOWN,1); mover(SDLK_RIGHT,1);
  trocarEpisodioDuranteOK();
  medir("S2 E2","a nota do episódio volta a receber o foco após invalidar a reação");
  tecla(SDLK_RETURN); assentar();
  medir("Loved","OK na nota do episódio abre a reação herdada");
  CONF(dethero_nota_aberta() && reacao_nota(ID_DADOS ":2:2")==0,
       "OK no cartão abre o modal sem gravar voto");
  mover(SDLK_ESCAPE,1);
  mover(SDLK_DOWN,1); mover(SDLK_RETURN,1);
  CONF(!dethero_nota_aberta() && reacao_nota(ID_DADOS ":2:2")==dethero_nota_valor(DETHERO_NOTA_AMEI) &&
       !reacao_nota(ID_DADOS ":2:3") && !reacao_nota(ID_DADOS),
       "OK em Loved it grava apenas a reação do episódio, sem modal");
  mover(SDLK_UP,1); gravarPng("prova","ratings-voto-salvo");
  CONF(tocarAlvo(DETHERO_NOTA_CURTI,810,62),"Ratings registrou o alvo tátil de Curti");
  CONF(reacao_nota(ID_DADOS ":2:2")==dethero_nota_valor(DETHERO_NOTA_CURTI) && reacao_nota(ID_DADOS)==0,
       "toque grava Curti no episódio selecionado");
  mover(SDLK_UP,1);
  mover(SDLK_RIGHT,6);
  medir("Season by the numbers · S2 E1","a última nota dá acesso a Números dentro de Ratings");
  CONF(!serieaud_pronto(),"Números fica acessível pelas notas do catálogo sem estatísticas do provedor");
  gravarPng("prova","ratings-numeros-sem-audiencia");
  const int notas[]={81,84,79,86,88,82,91};
  assert(dados_gravar_leve("serieaud-" ID_DADOS "-t2.txt",
     "# nuvio serieaud v1\n" ID_DADOS "\t2\t1796074380\t2150\t1700\n"
     "1\t470\t490\t10\t70\n2\t450\t475\t22\t83\n3\t405\t425\t8\t76\n4\t405\t432\t12\t70\n"
     "5\t385\t395\t17\t62\n6\t350\t373\t5\t64\n7\t345\t372\t16\t80\n"));
  extras_shot_notas_temporada(2,notas,7);
  mover(SDLK_RIGHT,1);
  medir("Season by the numbers · S2 E2","direita navega pelas estatísticas de episódio");
  Uint32 inicio=SDL_GetTicks();
  while (serieaud_carregando() && SDL_GetTicks()-inicio<5000) quadros(1);
  quadros(5);
  CONF(serieaud_pronto() && serieaud_retencao(1)==957,
       "Números lê o cache do provedor e calcula a retenção de S2 E2");
  float fim = detail_shot_numeros_fim();
  printf("  geometria: limite inferior dos cartões de Números y=%.2f\n",fim);
  CONF(fim>900 && fim<=1032,"os três cartões de Números cabem na faixa segura de TV");
  gravarPng("prova","ratings-numeros");
  mover(SDLK_DOWN,1); medir("Cast","Baixo de Números chega a About no mesmo passo");
  mover(SDLK_UP,1);
  medir("Season by the numbers · S2 E2","About restaura o foco de Ratings inclusive em Números");
  mover(SDLK_LEFT,7); medir("S2 E2","esquerda retorna da estatística às notas de episódio");
  CONF(tocarAlvo(7,978,48),"o rodapé de Ratings preserva o acesso tátil a Números");
  medir("Season by the numbers · S2 E1","o toque troca o conteúdo dentro de Ratings");
  CONF(tocarAlvo(6,NV_SP_TV_SAFE+2*NV_SP_BLOCKS,56),
       "o atalho de Ratings recebe toque abaixo da ilha do relógio");
  medir("S2 E7","tocar Ratings volta à nota sem abrir a reação");
  mover(SDLK_LEFT,5);
  mover(SDLK_DOWN,2); gravar("about-chips","Cast");
  mover(SDLK_UP,1); medir("S2 E2","About restaura a nota selecionada");
  mover(SDLK_DOWN,2);
  char criador[192], periodo[24];
  extras_ficha_creditos(ID_DADOS,criador,sizeof criador,periodo,sizeof periodo);
  CONF(!strcmp(criador,"Ronan Bennett") && !strcmp(periodo,"2025–2026"),"About recebe criador e período da ficha do TMDB");
  extras_ficha_creditos(ID_DADOS ":2:2",criador,sizeof criador,periodo,sizeof periodo);
  CONF(!strcmp(criador,"Ronan Bennett") && !strcmp(periodo,"2025–2026"),"a ficha normaliza um IMDb composto");
  extras_ficha_creditos(ID_VAZIO ":2:2",criador,sizeof criador,periodo,sizeof periodo);
  CONF(!criador[0] && !periodo[0],"a ficha do TMDB não empresta créditos a outro título");
  mover(SDLK_RETURN,1);
  mover(SDLK_RIGHT,2);
  assert(pessoa_ler(7306,"{\"name\":\"Tom Hardy\",\"biography\":\"Tom Hardy plays Harry Da Souza, the fixer caught between two London crime families.\"}","2026-12-01"));
  assentar(); gravar("cast-orbita","Tom Hardy");
  PessoaBioResumo bio={0};
  pessoa_bio_resumo(7306,&bio);
  CONF(strstr(bio.texto,"Tom Hardy plays Harry")!=NULL,"o cache traz a bio do ator focado");
  pessoa_bio_resumo(64,&bio);
  CONF(!bio.texto[0],"trocar de ator não reutiliza a bio anterior");
  assert(pessoa_ler(7306,"{\"name\":\"Tom Hardy\",\"biography\":\"Updated biography.\"}","2026-12-01"));
  pessoa_bio_resumo(7306,&bio);
  CONF(!strcmp(bio.texto,"Updated biography."),"a publicação atualiza o cache da bio");
  mover(SDLK_DOWN,1);
  mover(SDLK_RIGHT,1);
  int oficial, tempVideo;
  CONF(extras_trailer_metadados(1,&oficial,&tempVideo)==EX_VIDEO_TRAILER && oficial && !tempVideo,
       "o card usa o campo oficial de TMDB sem atribuir temporada ao trailer do título");
  gravar("trailers-orbita","Official Series Trailer");
  trailerimdb_shot_definir(ID_DADOS,"Official Series Trailer","https://nvteste.invalid/trailer.mp4",1080);
  trailer_teste_falso(1);
  mover(SDLK_RETURN,1);
  CONF(trailer_cheia(),"OK no cartão de trailer abre o player cheio do Lote 1");
  mover(SDLK_ESCAPE,1);
  medir("Official Series Trailer","Back do trailer restaura o cartão de origem");
  trailer_teste_falso(-1);
  CONF(!musicaui_previa_disponivel(),"consultar a capacidade antes de Music não inicializa a prévia");
  mover(SDLK_DOWN,1);
  CONF(musicaui_previa_disponivel(),"a atualização de Music prepara a capacidade da prévia");
  mover(SDLK_RIGHT,2);
  VideoSimulacao simulacao={.aceita=1,.ativaAoTocar=1,.pronto=1,.pos=12,.duracao=30};
  video_simular(&simulacao);
  tecla(SDLK_RETURN); assentar();
  CONF(musicaui_previa_em_curso(ID_DADOS,2,2) && !strcmp(video_url_atual(),PREVIA),"OK na faixa abre sua prévia no backend do player");
  gravar("music","Harrigans’ War");
  CONF(tocarControle(2,-1) && musicaui_previa_em_curso(ID_DADOS,2,1) && !strcmp(video_url_atual(),PREVIA_ANTERIOR),
       "Anterior por toque carrega a prévia da faixa anterior");
  CONF(tocarControle(1,2) && musicaui_previa_em_curso(ID_DADOS,2,2) && !strcmp(video_url_atual(),PREVIA),
       "prévia aleatória por toque carrega a outra faixa elegível");
  simulacao.pos=30; simulacao.tocando=1;
  video_simular(&simulacao); quadros(1);
  CONF(!video_tocando(),"a prévia aleatória termina aos 30 s sem enfileirar outra faixa");
  simulacao.pos=12; simulacao.tocando=0;
  video_simular(&simulacao);
  CONF(tocarControle(0,0) && musicaui_aberta(),"Abrir álbum por toque encaminha ao player com fila");
  mover(SDLK_RIGHT,1); mover(SDLK_RETURN,1);
  char primeiraPrevia[768]; snprintf(primeiraPrevia,sizeof primeiraPrevia,"%s",video_url_atual());
  CONF(video_tocando() && (!strcmp(primeiraPrevia,PREVIA) || !strcmp(primeiraPrevia,PREVIA_ANTERIOR)),
       "o Shuffle do álbum toca uma das prévias elegíveis");
  simulacao.pos=30; simulacao.tocando=1;
  video_simular(&simulacao); quadros(1);
  simulacao.pos=12; simulacao.tocando=0;
  video_simular(&simulacao); quadros(2);
  CONF(video_tocando() && !strcmp(video_url_atual(),!strcmp(primeiraPrevia,PREVIA) ? PREVIA_ANTERIOR : PREVIA),
       "o Shuffle do álbum avança para a outra prévia da fila");
  mover(SDLK_ESCAPE,2);
  for (int i=0;i<150 && musicaui_visivel();i++) quadros(1);
  CONF(tocarControle(2,0) && musicaui_previa_em_curso(ID_DADOS,2,2),"o controle de reproduzir retoma uma prévia");
  mover(SDLK_DOWN,1);
  CONF(!musicaui_previa_em_curso(ID_DADOS,2,2),"sair de Music encerra a prévia");
  video_simular(NULL);
  mover(SDLK_RIGHT,1); gravar("comments","toastedzen");
  mover(SDLK_LEFT,1); medir("papaboogy","cartão com spoiler tem foco sem revelar a história");
  mover(SDLK_RETURN,1);
  gravarPng("prova","comments-spoiler-protegido");
  medir("papaboogy","OK mantém a proteção na órbita de Comments");
  CONF(!sinopse_aberta(),"OK na órbita não revela spoiler nem abre leitor");
  mover(SDLK_RIGHT,3); mover(SDLK_RETURN,1);
  eventoTecla(SDLK_RETURN,SDL_KEYDOWN);
  eventoTecla(SDLK_RETURN,SDL_KEYDOWN); // TPK pode repetir sem marcar repeat.
  eventoTecla(SDLK_RETURN,SDL_KEYUP);
  assentar();
  int protegido=0;
  CONF(sinopse_shot_comentario(&protegido)==1 && protegido,
       "OK sobre spoiler abre protegido mesmo com KEYDOWN repetido");
  gravarPng("prova","comments-leitor-protegido");
  mover(SDLK_RIGHT,1);
  CONF(sinopse_shot_comentario(&protegido)==2 && !protegido,"Direita navega do spoiler ao comentário seguinte");
  mover(SDLK_LEFT,1);
  CONF(sinopse_shot_comentario(&protegido)==1 && protegido,"Esquerda chega ao spoiler sem revelar o texto");
  mover(SDLK_RETURN,1);
  CONF(sinopse_shot_comentario(&protegido)==1 && !protegido,"OK deliberado revela apenas no leitor");
  gravarPng("prova","comments-leitor-revelado");
  // Lote 4 (C-05, Fi5Mo): revelado, o foco do leitor e a pilula "Mark as
  // helpful" — o OK marca e o leitor fica; Back fecha e devolve a lista.
  mover(SDLK_RETURN,1);
  CONF(sinopse_aberta() && sinopse_shot_util()==1,"após revelar, OK marca como útil e mantém o leitor");
  mover(SDLK_ESCAPE,1);
  CONF(!sinopse_aberta(),"após revelar, Back fecha o leitor e devolve o foco à lista");
  mover(SDLK_RETURN,1);
  CONF(sinopse_shot_comentario(&protegido)==1 && protegido,"reabrir na mesma linha mantém o spoiler protegido");
  CONF(tocarRevelar() && sinopse_shot_comentario(&protegido)==1 && !protegido,
       "o toque em Revelar spoiler revela o comentário");
  mover(SDLK_ESCAPE,1);
  CONF(!sinopse_aberta(),"Back do leitor devolve o foco à lista");
  mover(SDLK_ESCAPE,1);
  mover(SDLK_LEFT,3); mover(SDLK_RETURN,1);
  CONF(!sinopse_aberta(),"a revelação no leitor não se propaga à órbita");
  mover(SDLK_RIGHT,1);
  medir("toastedzen","Back da lista devolve o foco à órbita de Comments");
  PonteiroAlvo comentarios=alvoLeitura(826,58);
  mover(SDLK_DOWN,1); mover(SDLK_RIGHT,1); gravar("quotes-fim","Harry Da Souza");
  PonteiroAlvo frases=alvoLeitura(720,60);
  mover(SDLK_LEFT,2); medir("Eddie Harrigan","Quotes no início não faz wrap");
  mover(SDLK_DOWN,1); medir("Details","Details condicional permanece abaixo de Quotes");
  gravarPng("prova","details");
  mover(SDLK_UP,1); medir("Eddie Harrigan","Details devolve o foco a Quotes");
  mover(SDLK_UP,1); medir("toastedzen","Comments lembra a coluna ao voltar de Quotes");
  mover(SDLK_ESCAPE,1); medir("Continue S2:E2","Back das seções retorna ao primário");
  // Reabra com a rolagem em zero para iniciar uma entrada real desde o hero.
  abrir(0);
  tecla(SDLK_DOWN); quadro(0);
  CONF(comentarios.focar && frases.focar && detail_shot_rolagem()<.65f,
       "a entrada começa com alvos conhecidos de Comments e Quotes da captura anterior");
  // Entrega o foco do alvo registrado no quadro anterior, antes do KEYUP de toque.
  if (comentarios.focar) comentarios.focar(comentarios.a,comentarios.b);
  if (frases.focar) frases.focar(frases.a,frases.b);
  assentar();
  medir("S2 E2","alvos de Comments e Quotes não roubam foco durante a entrada");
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

static void vazios(void) {
  const char *const nomes[]={"Episodes","Rating","Cast","Trailers","Comments","Quotes"};
  const char *const estados[]={"vazio-episodes","vazio-rating","vazio-cast","vazio-trailers","vazio-comments","vazio-quotes"};
  abrir(1);
  assert(SDL_SemWaitTimeout(metaPedida,10000)==0);
  for (int i=0;i<6;i++) {
    mover(SDLK_DOWN,1);
    medir("Cast","rolagem pula as seções vazias e entra em About");
    mover(SDLK_LEFT,8);
    if (i) mover(SDLK_RIGHT,i);
    mover(SDLK_RETURN,1);
    if (i == 0) {
      CONF(detail_shot_aba_vazia()==-1,"Episodes mostra carregando enquanto a resposta está retida");
      assert(SDL_SemPost(metaLiberada)==0);
      Uint32 inicio=SDL_GetTicks();
      while (detail_shot_aba_vazia()==-1 && SDL_GetTicks()-inicio<5000) quadros(1);
      quadro(0);
    }
    CONF(detail_shot_aba_vazia()==1,"atalho na aba com resposta vazia, através de About");
    gravar(estados[i],nomes[i]);
    mover(SDLK_DOWN,1);
    medir(nomes[i],"Baixo mantém o foco na aba vazia");
    mover(SDLK_UP,1);
    CONF(detail_shot_aba_vazia()==0,"Cima fecha a aba e restaura os chips de About");
    medir(nomes[i],"Cima preserva o chip que abriu a aba vazia");
    mover(SDLK_RETURN,1);
    CONF(detail_shot_aba_vazia()==1,"OK reabre a aba vazia a partir do mesmo chip");
    mover(SDLK_ESCAPE,1);
    medir("Watch","Back do vazio devolve o foco ao hero");
    // About lembra a coluna. Reponha Cast antes de voltar ao topo para a rodada seguinte.
    mover(SDLK_DOWN,1); mover(SDLK_LEFT,8); mover(SDLK_RIGHT,2); mover(SDLK_ESCAPE,1);
  }
  mover(SDLK_DOWN,1);
  CONF(tocarAlvo(2,224,56),"About registrou a área de toque de Cast");
  medir("Cast","toque no chip entra com foco em Cast");
  CONF(detail_shot_aba_vazia()==1,"toque usa a mesma aba vazia que OK");
  mover(SDLK_ESCAPE,1);
  medir("Watch","Back após toque retorna ao hero");
}

static void ordemFilme(void) {
  const char *id="tt9900014";
  const char *const trailers[]={"Comentários"};
  CatItem ci={0};
  strcpy(ci.imdb,id); strcpy(ci.tipo,"movie"); strcpy(ci.titulo,"Title with extras");
  ci.nota=83;
  caminho(ci.backdrop,sizeof ci.backdrop,ARTE);
  cat_definir_tudo(&ci,1,NULL,0);
  frases(id,1);
  const HomeItem origem={0};
  detail_abrir(&origem);
  extras_shot_titulo(id,NULL,0,trailers,1,0,0);
  const char *const relacionados[]={"tt9900020","tt9900021"};
  const char *const titulos[]={"Related one","Related two"};
  char poster[256]; caminho(poster,sizeof poster,"tcl-ep1.jpg");
  const char *const anos[]={"2024","2023"};
  const char *const posters[]={poster,poster};
  extras_shot_relacionados_ids(titulos,anos,posters,relacionados,2);
  assentar();
  mover(SDLK_DOWN,1); medir("Rating","filme entra em Ratings, sem Episodes nem Progress");
  // F02 (R-05 -> R-06 -> R-07 -> R-08): Ratings, About, Cast (vazio, pulado),
  // Trailers. Music, Comments, Quotes e Collection vazios: More like this.
  mover(SDLK_DOWN,1); medir("Cast","filme entra no About logo após Ratings, como nas pranchas");
  mover(SDLK_DOWN,1); medir("Comentários","filme pula Elenco vazio e chega a Trailers com o nome do provedor");
  mover(SDLK_DOWN,1); medir("More like this","relacionados continua acessível na ordem de filme");
  gravarPng("prova","more-like-this");
  ajustesLocale(0,IDIOMA_FR);
  CONF(!strcmp(i18n("Progresso da temporada"),"Progression de la saison") && !strcmp(i18n("Barras"),"Barres"),
       "perfil em francês recebe os rótulos de Ajustes localizados");
  CONF(strcmp(i18n("Comentários"),"Comentários")!=0,"francês traduz o rótulo da interface");
  mover(SDLK_UP,1); medir("Comentários","a tradução da interface não substitui o nome do trailer do provedor");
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
  CONF(ajustes_escala_texto()==1 && !strcmp(idioma_iso(ajustes_idioma()),"en"),"escala e locale do mapa");
  // Aquecer os arquivos locais pelo cache de produção antes de amostrar a mola.
  const char *const imagens[]={"tcl-ep1.jpg","tcl-ep2.jpg","tcl-ep3.jpg","tcl-ep4.jpg"};
  for (int i=0;i<4;i++) {
    char arq[256]; caminho(arq,sizeof arq,imagens[i]);
    for (int j=0;j<90 && !tex_obter(arq);j++) { tex_bombear(12); SDL_Delay(4); }
  }
  cheios(); vazios(); ordemFilme();
  detail_fechar_seco();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(janela);
  printf("fluxo02_lote2: %s\n",falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
