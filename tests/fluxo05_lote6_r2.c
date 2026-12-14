/* Fluxo 05 · Lote 6 · R2 (PR #1101): regressoes da revisao cruzada no Guia,
 * pelo caminho do app (activate / g5ui_event / g5ui_update), sobre a fixture
 * do harness do lote (fluxo05_lote6_shot.c). Sem rede nem segredos.
 *
 *   P1-2  Editor remoto: a folha abre no QR (nao chama o Companion) e
 *         «Novo codigo» volta ao QR; sem endereco LAN, o aviso de rede.
 *   P1-3  Filmes/Series na capsula devolvem o catalogo da pagina de serie.
 *   P1-4  A Folha Fontes do VOD (V-19) abre pelo titulo que o Guia tocou;
 *         OK escolhe e Voltar fecha sem escolher.
 *   P2    V-10 OK retoma (filme e serie), V-10 sem grupo desligado, 8a
 *         temporada, 780 episodios contra os ids 800+, V-16 poster <-> 810.
 *
 * -DR2_BASE compila contra a ponta anterior (6ca536418) para a prova RED.
 * Uso: fluxo05_lote6_r2 <dir-saida>; sai 1 se algum caso falhar. */
static int r2_chamadas;
#define companion_chamar_celular r2_chamar_celular
#define companion_dispositivos r2_dispositivos
#define main l6_shot_main
#include "fluxo05_lote6_shot.c"
#undef main
#undef companion_chamar_celular
#undef companion_dispositivos

#ifdef R2_BASE
#define V21_ID_EP 100
#define GV_ED_SEM_REDE 4
static int g5ui_fontes_vod_atual(void){return 0;}
#endif

int r2_chamar_celular(const char *cel,const char *motivo){(void)cel;(void)motivo;r2_chamadas++;return 1;}
int r2_dispositivos(CompDispositivo *d,int max){
  if(max<1)return 0;memset(d,0,sizeof *d);
  snprintf(d->celId,sizeof d->celId,"cel-r2");snprintf(d->nome,sizeof d->nome,"Marina");d->online=1;d->visivel=1;
  return 1;
}

static int falhas,casos;
#define CHECK(cond,msg) do{casos++;if(cond)printf("PASS: %s\n",msg);else{falhas++;printf("FAIL: %s (%s:%d)\n",msg,__FILE__,__LINE__);}fflush(stdout);}while(0)

static void r2_tecla(SDL_Keycode k){SDL_Event e={.type=SDL_KEYDOWN};e.key.keysym.sym=k;g5ui_event(&e);}
static void quadros(int n){for(int i=0;i<n;i++)quadro();}
static int achar(const char *nome){for(int i=0;i<count;i++)if(!strcmp(inventory[i].name,nome))return i;return -1;}
/* A resposta do get_series_info com n temporadas (op4_responde fixa 2). */
static void r2_responde(const FxEp *eps,int n,int nseasons){
  assert(atomic_load(&busy)&&operation==4);
  worker_nseasons=nseasons;for(int i=0;i<nseasons;i++)worker_seasons[i]=i+1;
  worker_ok=1;staging=calloc(n>0?n:1,sizeof *staging);assert(staging);
  for(int i=0;i<n;i++){item(&staging[i],G5_EPISODE,"",eps[i].nome,eps[i].arte,i);
    staging[i].episode=eps[i].ep;staging[i].season=worker_season;staging[i].duration=eps[i].min;}
  staging_count=n;atomic_store_explicit(&ready,1,memory_order_release);g5ui_update();assert(!atomic_load(&busy));
}
/* Cada caso parte do catalogo inteiro: na ponta anterior o proprio defeito
 * deixa os episodios no lugar do catalogo, e o RED precisa seguir. */
static void r2_reinicio(void){
  leave_episodes_shot();
  if(achar("Fallout 4K")<0){episodes_mode=0;free(series_catalog);series_catalog=NULL;fixture();serie_fixture();vod_reindex();}
}
static void serie_entrar(void){
  r2_reinicio();
  base("vod-series",VOD_ITEM);
  int p=pos_nome("Fallout 4K");focus=VOD_ITEM+p;vod_return_focus=focus;vod_hero=p;
  activate(focus);assert(!strcmp(screen,"vod-serie-temporadas"));
  quadro();assert(atomic_load(&busy));
}
static void serie_assentar(void){quadro();v21_vm7_modo=1;v21_vm7_dir=1;v21_vm7_ms=v21_vm7_dur();quadros(2);}

/* P1-3: o catalogo volta inteiro (nao fica preso aos 5 episodios). */
static void caso_catalogo(void){
  r2_reinicio();int n=count;
  for(int c=0;c<2;c++){
    int id=c?V21_ID_SERIES:V21_ID_FILMES;
    serie_entrar();op4_responde(1,FALLOUT_T1,5);serie_assentar();
    assert(episodes_mode&&count==5);
    playing=0;activate(id);
    char m[160];snprintf(m,sizeof m,"P1-3 %s na pagina de serie devolve o catalogo (%d titulos, sem episodios)",c?"«Séries» (812)":"«Filmes» (811)",n);
    CHECK(!episodes_mode&&count==n&&!series_catalog&&achar("Fallout 4K")>=0&&!strcmp(screen,c?"vod-series":"vod-filmes")&&!playing,m);
    vod_filter();
    CHECK(vod_size>5,"P1-3 as fileiras do catalogo voltam (mais que os 5 episodios)");
  }
  /* Com o pedido em voo o Guia recusa OK («Aguarde…»); Voltar sai e a
   * resposta tardia nao pode trocar o catalogo pelos episodios. */
  serie_entrar();r2_tecla(SDLK_ESCAPE);op4_responde(1,FALLOUT_T1,5);
  printf("  [catalogo] pendente: em=%d count=%d n=%d screen=%s\n",episodes_mode,count,n,screen);
  CHECK(!episodes_mode&&count==n&&!strcmp(screen,"vod-series"),"P1-3 Voltar com a temporada pendente: a resposta tardia e descartada");
}
/* P2: 780 episodios; os ids da lista nao colidem com 811/870/E771. */
static void caso_780(void){
  static FxEp eps[780];static char nomes[780][24];
  for(int i=0;i<780;i++){snprintf(nomes[i],sizeof nomes[i],"Episódio %d",i+1);eps[i]=(FxEp){i+1,42,nomes[i],NULL};}
  r2_reinicio();int n=count;
  serie_entrar();r2_responde(eps,780,2);serie_assentar();
  CHECK(episodes_mode&&count==780,"780 episodios carregados na T1");
  playing=0;focus=V21_ID_TEMPORADA;activate(V21_ID_TEMPORADA);
  CHECK(!playing&&atomic_load(&busy)&&operation==4,"780: OK na pilula «Temporada 1» (870) recarrega a temporada, nao toca o E771");
  if(atomic_load(&busy))r2_responde(eps,780,2);
  serie_assentar();playing=0;focus=V21_ID_FILMES;activate(V21_ID_FILMES);
  CHECK(!playing&&!strcmp(screen,"vod-filmes")&&count==n,"780: OK em «Filmes» (811) troca de tela, nao toca o E712");
  serie_entrar();r2_responde(eps,780,2);serie_assentar();
  playing=0;activate(V21_ID_EP+779);
  CHECK(playing&&selected==779&&inventory[selected].episode==780,"780: OK no E780 toca o E780");
  playing=0;
}
/* P2: 10 temporadas; ↓ desde a T1 passa pela 8a sem cair na capsula. */
static void caso_temporadas(void){
  r2_reinicio();
  serie_entrar();r2_responde(FALLOUT_T1,5,10);serie_assentar();
  focus=V21_ID_TEMPORADA;quadros(2);
  int ok=1,ult=focus;
  for(int k=1;k<10;k++){r2_tecla(SDLK_DOWN);quadros(2);if(focus!=V21_ID_TEMPORADA+k){ok=0;printf("  [temporadas] k=%d focus=%d\n",k,focus);break;}ult=focus;}
  CHECK(ok&&ult==V21_ID_TEMPORADA+9,"10 temporadas: ↓ anda T1..T10 (8a inclusa) e o foco fica na coluna");
  r2_tecla(SDLK_UP);quadros(2);
  CHECK(focus==V21_ID_TEMPORADA+8,"10 temporadas: ↑ volta para a T9");
  for(int k=0;k<8;k++){r2_tecla(SDLK_UP);quadros(1);}
  quadros(2);
  CHECK(focus==V21_ID_TEMPORADA,"10 temporadas: ↑ volta a T1 com a coluna rolada de volta");
}
/* P2: V-10 OK retoma; poster comum abre a ficha; grupo desligado sai. */
static void caso_cw(void){
  r2_reinicio();progresso_limpar();
  cw_fixture();
  base("vod-filmes",VOD_ITEM);vod_filter();
  CHECK(vod_rows&&v21_cw(&vod_layout[0])&&vod_layout[0].count==3,"V-10: «Continuar assistindo» com 3 cartoes");
  playing=0;activate(VOD_ITEM+0);
  CHECK(playing&&!strcmp(screen,"vod-filmes")&&selected>=0&&selected<count&&!strcmp(inventory[selected].name,"Perdido em Marte 4K"),
        "V-10: OK no cartao do filme toca (sem abrir a ficha)");
  playing=0;
  base("vod-filmes",VOD_ITEM+1);activate(VOD_ITEM+1);
  int pagina=!strcmp(screen,"vod-serie-temporadas");
  if(pagina){quadro();if(atomic_load(&busy))op4_responde(1,FALLOUT_T1,5);}
  CHECK(pagina&&playing&&episodes_mode&&selected_season==1&&inventory[selected].episode==1,
        "V-10: OK no cartao da serie toca o T1:E1 salvo");
  playing=0;leave_episodes_shot();
  base("vod-filmes",VOD_ITEM);
  int p=pos_nome("Rua sem Saída 4K");focus=VOD_ITEM+p;activate(focus);
  CHECK(!playing&&!strcmp(screen,"vod-titulo"),"V-10: poster comum continua abrindo a ficha");
  base("vod-filmes",VOD_ITEM);
  int g=-1;for(int i=0;i<group_count;i++)if(!strcmp(groups[i],"FILMES: Ficção científica"))g=i;
  assert(g>=0);group_on[g]=0;vod_filter();
  int marte_cw=0,n_cw=vod_rows&&v21_cw(&vod_layout[0])?vod_layout[0].count:0;
  for(int q=0;q<n_cw;q++){G5Item *it=vod_item(vod_order[q]);if(it&&!strcmp(it->name,"Perdido em Marte 4K"))marte_cw=1;}
  CHECK(n_cw==2&&!marte_cw,"V-10: titulo de grupo desligado nao aparece no «Continuar assistindo»");
  group_on[g]=1;vod_filter();
  progresso_limpar();
}
/* P2: V-16 — ↑ do poster vai a «Tentar novamente»; ↓ e Voltar voltam. */
static void caso_v16(void){
  r2_reinicio();
  base("vod-filmes",VOD_ITEM+2);vod_failed=1;quadros(2);
  r2_tecla(SDLK_UP);
  CHECK(focus==810,"V-16: ↑ no poster da 1a fileira vai a «Tentar novamente»");
  r2_tecla(SDLK_DOWN);
  CHECK(focus==VOD_ITEM+2,"V-16: ↓ em «Tentar novamente» volta ao poster de origem");
  r2_tecla(SDLK_UP);r2_tecla(SDLK_ESCAPE);
  CHECK(focus==VOD_ITEM+2&&nav<0&&!strcmp(screen,"vod-filmes"),"V-16: Voltar em «Tentar novamente» volta ao poster");
  vod_failed=0;
}
/* P1-2: editor remoto pelo celular. */
static void caso_editor(void){
  r2_reinicio();
  r2_chamadas=0;
  gv_edremoto_abrir();
  CHECK(r2_chamadas==0&&gv_ed_modo==GV_ED_QR&&focus==2942&&!strcmp(screen,"edremoto-tv"),
        "P1-2: com Companion pareado a folha abre no QR, sem chamar o celular nem esperar 20 s");
  const char *u=celular_url();int com_rede=u&&u[0];
  if(com_rede)CHECK(gd_ed_tipo()==GV_ED_QR,"P1-2: com IPv4 privado a folha mostra o QR da sessao LAN");
  else CHECK(gd_ed_tipo()==GV_ED_SEM_REDE,"P1-2: sem rede a folha mostra o aviso de rede (nao a placa do QR vazia)");
  printf("[editor] url=%s tipo=%d\n",com_rede?u:"(vazia)",gd_ed_tipo());
  gv_ed_modo=GV_ED_QR_AVISO;gv_edremoto_novo();
  CHECK(gv_ed_modo==GV_ED_QR,"P1-2: «Novo código» sai do aviso e volta ao QR");
  CHECK(r2_chamadas==0,"P1-2: nenhuma chamada ao Companion");
  gv_voltar();
}
/* P1-4: a Folha Fontes do VOD pelo titulo que o Guia tocou. */
static void caso_fontes(void){
  r2_reinicio();progresso_limpar();
  sev_fixture();
  serie_entrar();op4_responde(1,FALLOUT_T1,5);serie_assentar();
  selected=2;snprintf(inventory[2].url,sizeof inventory[2].url,"%s","http://fixture.invalid/fallout-e3.mkv");
  playing=1;CatItem ci;char url[512];
  int tocou=g5ui_play(&ci,url,sizeof url);
  CHECK(tocou&&ci.temporada==1&&ci.episodio==3&&!strcmp(ci.tipo,"series"),"P1-4: o Guia toca Fallout T1:E3");
  com_folha=1;
  int abriu=g5ui_fontes_vod_atual();
  CHECK(abriu&&stream_folha_aberta()&&stream_folha_vod_ativa()&&strstr(v21_fv.nome,"Fallout")&&strstr(v21_fv.linha,"3"),
        "P1-4: a escolha manual abre a Folha Fontes do VOD (V-19) com Fallout · T1:E3");
  quadros(30);
  {SDL_Event ev={0};ev.type=SDL_KEYDOWN;ev.key.keysym.sym=SDLK_RETURN;stream_folha_evento(&ev);
   ev.type=SDL_KEYUP;stream_folha_evento(&ev);}
  int esc=-1,escolheu=stream_folha_escolheu(&esc);
  CHECK(escolheu&&esc>=0&&esc<11,"P1-4: OK na folha escolhe a fonte em foco");
  {Uint32 t0=SDL_GetTicks();while((stream_folha_aberta()||stream_folha_vod_ativa())&&SDL_GetTicks()-t0<3000){quadro();SDL_Delay(4);}}
  playing=1;tocou=g5ui_play(&ci,url,sizeof url);
  abriu=tocou&&g5ui_fontes_vod_atual();quadros(30);
  {SDL_Event ev={0};ev.type=SDL_KEYDOWN;ev.key.keysym.sym=SDLK_ESCAPE;stream_folha_evento(&ev);
   ev.type=SDL_KEYUP;stream_folha_evento(&ev);}
  {Uint32 t0=SDL_GetTicks();while((stream_folha_aberta()||stream_folha_vod_ativa())&&SDL_GetTicks()-t0<3000){quadro();SDL_Delay(4);}}
  esc=-1;escolheu=stream_folha_escolheu(&esc);
  CHECK(abriu&&!escolheu&&!stream_folha_aberta()&&!stream_folha_vod_ativa(),"P1-4: Voltar fecha a folha sem escolher");
  com_folha=0;
  inventory[2].url[0]=0;
}

int main(int argc,char **argv){
  const char *dir=argc>1?argv[1]:"/tmp/fluxo05-lote6-r2";
  mkdir(dir,0755);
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
  SDL_Window *w=SDL_CreateWindow("Fluxo 05 Lote 6 R2",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);assert(w);
  assert(SDL_GL_CreateContext(w));SDL_GL_SetSwapInterval(0);glViewport(0,0,1920,1080);gfx_tamanho_alvo(1920,1080);
  assert(gfx_iniciar());assert(txt_iniciar("deploy/app",1));tex_iniciar(64);gfx_icones_dir("deploy/app/art");badges_carregar("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nselected_theme 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nguiaDiasLocal 1\nfonteOcultarDvLocal 0\ntamanhoMaxLocal 3\nescolherFonteManual 1\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  gfx_escala_txt_definir(ajustes_escala_texto());
  vidro=1;ajustes_definir_vidro(1);
  context();
  { const char *nomes[]={"M"};setenv("NUVIO_AJ_QUADROS","1",1);perfis_teste_definir(nomes,NULL,1,1);unsetenv("NUVIO_AJ_QUADROS"); }
  fixture();serie_fixture();
  prog_definir_relogio(shot_prog_relogio);

  caso_catalogo();
  caso_780();
  caso_temporadas();
  caso_cw();
  caso_v16();
  caso_editor();
  caso_fontes();

  printf("R2: %d/%d PASS%s\n",casos-falhas,casos,falhas?" (com falhas)":"");
  tex_encerrar();txt_encerrar();gfx_encerrar();SDL_DestroyWindow(w);SDL_Quit();
  return falhas?1:0;
}
