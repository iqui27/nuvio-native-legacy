/* Fluxo 05 · Lote 6 · R3 (PR #1101): o lado do Guia da revisao R2, pelo
 * caminho do app (activate / g5ui_event / g5ui_update) sobre a fixture do
 * harness do lote (fluxo05_lote6_shot.c). Sem rede nem segredos.
 *
 *   P1-1  «Continuar assistindo»: filme e serie com o mesmo id Xtream sao
 *         titulos distintos (o tipo do registro decide).
 *   P1-3  V-10 e pagina de serie: o especial T0 fica em T0 (nao vira T1).
 *   P2    Biblioteca Kids: a aba vazia fica na Biblioteca com o seletor;
 *         V-12 so com o catalogo inteiro sem titulo liberado.
 *
 * -DR3_BASE compila contra a ponta anterior (fab37fee1) para a prova RED.
 * Uso: fluxo05_lote6_r3 <dir-saida>; sai 1 se algum caso falhar. */
#define main l6_shot_main
#include "fluxo05_lote6_shot.c"
#undef main

static int falhas,casos;
static SDL_Window *r3_janela;
static const char *r3_dir;
#define CHECK(cond,msg) do{casos++;if(cond)printf("PASS: %s\n",msg);else{falhas++;printf("FAIL: %s (%s:%d)\n",msg,__FILE__,__LINE__);}fflush(stdout);}while(0)

static void quadros(int n){for(int i=0;i<n;i++)quadro();}
/* NUVIO_R3_SHOT=1: guarda o estado vazio da aba (1920x1080, Vidro ou Solido). */
static void r3_shot(const char *nome){
  if(!getenv("NUVIO_R3_SHOT"))return;
  char n[96];snprintf(n,sizeof n,"%s-%s",nome,vidro?"vidro":"solido");
  captura(r3_janela,r3_dir,n);
}
static void r3_reinicio(void){
  leave_episodes_shot();
  episodes_mode=0;free(series_catalog);series_catalog=NULL;fixture();serie_fixture();vod_reindex();
}
/* A resposta do get_series_info com as temporadas 0 (especiais) e 1. */
static void r3_responde(void){
  assert(atomic_load(&busy)&&operation==4);
  worker_nseasons=2;worker_seasons[0]=0;worker_seasons[1]=1;
  worker_ok=1;staging=calloc(5,sizeof *staging);assert(staging);
  for(int i=0;i<5;i++){item(&staging[i],G5_EPISODE,"",FALLOUT_T1[i].nome,FALLOUT_T1[i].arte,i);
    staging[i].episode=FALLOUT_T1[i].ep;staging[i].season=worker_season;staging[i].duration=FALLOUT_T1[i].min;}
  staging_count=5;atomic_store_explicit(&ready,1,memory_order_release);g5ui_update();assert(!atomic_load(&busy));
}
static void cid_de(const G5Item *it,char *id,size_t n){snprintf(id,n,"g5-%s:%s",it->source,it->id);}
static int cw_n(void){return vod_rows&&v21_cw(&vod_layout[0])?vod_layout[0].count:0;}

/* P1-1: «Rua sem Saída» (filme) passa a ter o mesmo id Xtream do «Fallout». */
static void caso_mesmo_id(void){
  r3_reinicio();progresso_limpar();
  char rua_id[80];snprintf(rua_id,sizeof rua_id,"%s",inventory[2].id);
  snprintf(inventory[2].id,sizeof inventory[2].id,"%s",inventory[fallout].id);vod_reindex();
  char id[128];cid_de(&inventory[fallout],id,sizeof id);
  assert(prog_gravar_local(id,1,2,600,58*60,1));
  base("vod-filmes",VOD_ITEM);vod_filter();
  G5Item *c0=cw_n()>0?vod_item(vod_order[0]):NULL;
  CHECK(cw_n()==1&&c0&&c0->kind==G5_SERIES&&!strcmp(c0->name,"Fallout 4K"),
        "P1-1 registro da serie 77-T1E2 com o filme de mesmo id: o cartao e da serie, nao do filme");
  assert(prog_gravar_local(id,0,0,1500,3000,1));
  SDL_Delay(1100);   /* a assinatura do progresso relê o disco no maximo 1x/s */
  base("vod-filmes",VOD_ITEM);vod_filter();
  int filme=0,serie=0;
  for(int q=0;q<cw_n();q++){G5Item *it=vod_item(vod_order[q]);if(!it)continue;
    if(it->kind==G5_SERIES&&!strcmp(it->name,"Fallout 4K"))serie++;
    if(it->kind==G5_MOVIE&&!strcmp(it->name,"Rua sem Saída 4K"))filme++;}
  CHECK(cw_n()==2&&filme==1&&serie==1,"P1-1 filme e serie de mesmo id: um cartao para cada, cada um com o seu registro");
  snprintf(inventory[2].id,sizeof inventory[2].id,"%s",rua_id);vod_reindex();
  progresso_limpar();
}
/* P1-3: o especial T0:E2 do «Fallout» (g5-xtream:<id>_s0e2). */
/* R4: o registro remoto «show» (Trakt) e o filme de mesmo id Xtream: dois
 * cartoes, cada um com o seu ponto, ja antes de prog_invalidar() e depois,
 * com o filme registrado antes ou depois da serie. */
static void r4_show(int filme_antes){
 char m[160];
 r3_reinicio();progresso_limpar();strcpy(inventory[76].id,"99876");strcpy(inventory[2].id,"77");strcpy(inventory[fallout].id,"77");vod_reindex();
 char id[128];cid_de(&inventory[fallout],id,sizeof id);ProgRegistro item={0};strcpy(item.contentId,id);strcpy(item.tipo,"show");item.temporada=1;item.episodio=2;item.posSeg=400;item.durSeg=3000;
 if(filme_antes)assert(prog_gravar_local(id,0,0,1500,3000,1));
 item.lastWatchedMs=shot_prog_relogio();assert(prog_aplicar_remoto(&item));
 if(!filme_antes)assert(prog_gravar_local(id,0,0,1500,3000,1));
 base("vod-filmes",VOD_ITEM);
 for(int q=0;q<2;q++){
  if(q)prog_invalidar();
  int refs[8],n=v21_cw_montar(refs,8),filme=0,serie=0;
  for(int i=0;i<n;i++){G5Item *a=vod_item(refs[i]);ProgRegistro p={0};prog_por_chave(v21_cw_chave[i],&p);
   filme+=a->kind==G5_MOVIE&&!strcmp(a->name,"Rua sem Saída 4K")&&p.posSeg==1500;serie+=a->kind==G5_SERIES&&!strcmp(a->name,"Fallout 4K")&&p.posSeg==400;}
  snprintf(m,sizeof m,"R4 show e movie 77 (%s primeiro, %s prog_invalidar): um cartao do filme e um da serie, cada um com o seu ponto",filme_antes?"filme":"show",q?"depois do":"antes do");
  CHECK(n==2&&filme==1&&serie==1,m);
 }
 progresso_limpar();
}
static void caso_t0(void){
  r3_reinicio();progresso_limpar();
  char id[128];cid_de(&inventory[fallout],id,sizeof id);
  assert(prog_gravar_local(id,0,2,600,58*60,1));
  base("vod-filmes",VOD_ITEM);vod_filter();
  playing=0;activate(VOD_ITEM+0);
  int pagina=!strcmp(screen,"vod-serie-temporadas");
  if(pagina){quadro();if(atomic_load(&busy))r3_responde();}
  CHECK(pagina&&selected_season==0&&playing&&episodes_mode&&inventory[selected].season==0&&inventory[selected].episode==2,
        "P1-3 V-10 OK no especial T0:E2 dispara T0:E2 (nao T1:E2)");
  CatItem ci;char url[512];
  if(pagina&&selected>=0)snprintf(inventory[selected].url,sizeof inventory[selected].url,"%s","http://fixture.invalid/fallout-s0e2.mkv");
  int tocou=playing&&g5ui_play(&ci,url,sizeof url);
  CHECK(tocou&&!strcmp(ci.tipo,"series")&&ci.temporada==0&&ci.episodio==2,"P1-3 o player recebe T0:E2");
  playing=0;leave_episodes_shot();
  r3_reinicio();
  base("vod-series",VOD_ITEM);
  int p=pos_nome("Fallout 4K");focus=VOD_ITEM+p;vod_return_focus=focus;vod_hero=p;
  activate(focus);quadro();
  CHECK(!strcmp(screen,"vod-serie-temporadas")&&selected_season==0,"P1-3 a pagina da serie abre na temporada recente T0 (especiais)");
  if(atomic_load(&busy))r3_responde();
  leave_episodes_shot();progresso_limpar();
}
/* Biblioteca Kids com so filmes ou so series liberados. */
static void kids_series_fixture(int idade){
  count=0;
  for(int i=0;i<3;i++){
    item(&inventory[count],G5_SERIES,"SERIES: Animação",KIDS[i].nome,KIDS[i].arte,count);
    inventory[count].age=idade;count++;
  }
  total=count;build_groups();vod_reindex();
}
static void kids_abrir(int series){
  nav=-1;vod_sidebar=0;gv_side=0;catalog_group[0]=0;query[0]=0;v21k_series=series;
  g5ui_open("vod-filmes");quadros(4);
}
static void kids_aba(int id){focus=id;v21k_ativar(id);quadros(6);}
static void caso_kids(void){
  leave_episodes_shot();progresso_limpar();
  if(!perfil_infantil_ativo())kids_ligar();
  kids21_fixture();
  kids_abrir(0);
  CHECK(!strcmp(screen,"vod-kids")&&v21k_n==7,"Kids so com filmes: a Biblioteca abre em Filmes com 7 titulos");
  kids_aba(V21K_SERIES);
  CHECK(!strcmp(screen,"vod-kids")&&v21k_series==1&&v21k_n==0&&focus==V21K_SERIES,
        "Kids so com filmes: «Séries» vazia fica na Biblioteca, com o seletor (nao vai a V-12)");
  r3_shot("R3-kids-so-filmes-aba-series");
  kids_aba(V21K_FILMES);
  CHECK(!strcmp(screen,"vod-kids")&&v21k_series==0&&v21k_n==7,"Kids so com filmes: «Filmes» volta aos 7 titulos");
  kids_series_fixture(0);
  kids_abrir(1);
  CHECK(!strcmp(screen,"vod-kids")&&v21k_n==3,"Kids so com series: a Biblioteca abre em Séries com 3 titulos");
  kids_aba(V21K_FILMES);
  CHECK(!strcmp(screen,"vod-kids")&&v21k_series==0&&v21k_n==0&&focus==V21K_FILMES,
        "Kids so com series: «Filmes» vazia fica na Biblioteca, com o seletor (nao vai a V-12)");
  r3_shot("R3-kids-so-series-aba-filmes");
  kids_aba(V21K_SERIES);
  CHECK(!strcmp(screen,"vod-kids")&&v21k_n==3,"Kids so com series: «Séries» volta aos 3 titulos");
  kids_series_fixture(18);
  kids_abrir(0);
  CHECK(strcmp(screen,"vod-kids")!=0,"Kids sem titulo liberado no catalogo inteiro: segue para a V-12");
}

int main(int argc,char **argv){
  const char *dir=argc>1?argv[1]:"/tmp/fluxo05-lote6-r3";
  mkdir(dir,0755);r3_dir=dir;
  setvbuf(stdout,NULL,_IONBF,0);
  { time_t r=time(NULL);struct tm t;setenv("TZ","UTC",1);tzset();gmtime_r(&r,&t);t.tm_hour=21;t.tm_min=33;t.tm_sec=0;shot_agora=timegm(&t); }
  assets=getenv("NUVIO_SHOT_ASSETS");if(assets&&!*assets)assets=NULL;
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
#ifdef __linux__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
#endif
  SDL_Window *w=SDL_CreateWindow("Fluxo 05 Lote 6 R3",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);assert(w);r3_janela=w;
  assert(SDL_GL_CreateContext(w));SDL_GL_SetSwapInterval(0);glViewport(0,0,1920,1080);gfx_tamanho_alvo(1920,1080);
  assert(gfx_iniciar());assert(txt_iniciar("deploy/app",1));tex_iniciar(64);gfx_icones_dir("deploy/app/art");badges_carregar("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nselected_theme 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nguiaDiasLocal 1\nfonteOcultarDvLocal 0\ntamanhoMaxLocal 3\nescolherFonteManual 1\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  gfx_escala_txt_definir(ajustes_escala_texto());
  {const char *v=getenv("NUVIO_SHOT_VIDRO");vidro=v&&*v?atoi(v)!=0:1;}ajustes_definir_vidro(vidro);
  context();
  { const char *nomes[]={"M"};setenv("NUVIO_AJ_QUADROS","1",1);perfis_teste_definir(nomes,NULL,1,1);unsetenv("NUVIO_AJ_QUADROS"); }
  fixture();serie_fixture();
  prog_definir_relogio(shot_prog_relogio);

  caso_mesmo_id();r4_show(0);r4_show(1);
  caso_t0();
  caso_kids();

  printf("R3: %d/%d PASS%s\n",casos-falhas,casos,falhas?" (com falhas)":"");
  tex_encerrar();txt_encerrar();gfx_encerrar();SDL_DestroyWindow(w);SDL_Quit();
  return falhas?1:0;
}
