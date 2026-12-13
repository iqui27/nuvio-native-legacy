// Exercise the real cold Next transition without external addon/intro HTTP.
#define addons_buscar nextBuscar
#define addons_buscar_legendas nextLegendas
#include "../src/app.c"
#undef addons_buscar
#undef addons_buscar_legendas
#include <assert.h>
#include "../src/intro.h"

static char requested[64];
static int nextIntro(const char *url,char **body,int *status) {
  (void)url;*body=NULL;*status=204;return 204;
}
void nextBuscar(const char *id,const char *tipo) {
  (void)tipo;snprintf(requested,sizeof requested,"%s",id);
}
void nextLegendas(const char *id,const char *tipo) {(void)id;(void)tipo;}

static void fecharFolhaTeste(void) {
  if (!stream_folha_aberta()) return;
  SDL_Event esc = {0};
  esc.type = SDL_KEYDOWN;
  esc.key.keysym.sym = SDLK_ESCAPE;
  stream_folha_evento(&esc);
  assert(!stream_folha_aberta());
}

int main(void) {
  setvbuf(stdout,NULL,_IONBF,0);
  const char *dir=getenv("NUVIO_DADOS");assert(dir && strstr(dir,"nuvio-"));
  dados_iniciar(dir);assert(!strcmp(dados_dir(),dir));
  // player_definir_episodio also requests intro markers on detached workers.
  // They are unrelated to source matching and must not initialize live TLS
  // while this short fixture is already exiting under ASan/LSan.
  intro_definir_buscador(nextIntro);
  char path[512];snprintf(path,sizeof path,"%s/ajustes.txt",dir);
  FILE *f=fopen(path,"w");assert(f);
  fputs("escolherFonteManual 0\nproximoAutoLocal 0\nfonteGrupoLocal 0\nclassifPlayerLocal 1\n",f);fclose(f);
  ajustes_dir(dir);assert(ajustes_fonte_manual() && ajustes_proximo_auto());
  fontepref_definir_perfil(1);fontepref_configurar(1,3600,1,1);
  CatItem item={0};CatEp eps[2]={{0}};
  snprintf(item.imdb,sizeof item.imdb,"tt4000020");
  snprintf(item.tipo,sizeof item.tipo,"series");item.temporada=item.episodio=1;
  item.nTemporadas=1;item.temporadas[0]=1; // Complete cached metadata: no background fetch.
  eps[0].temporada=eps[1].temporada=1;eps[0].episodio=1;eps[1].episodio=2;
  cat_definir(&item,1);cat_definir_episodios(0,eps,2);
  Stream source={0};source.altura=1080;source.emCache=1;source.fileIdx=-1;
  snprintf(source.url,sizeof source.url,"https://fixture.invalid/episode-1.mkv");
  snprintf(source.provedor,sizeof source.provedor,"AIOStreams");
  snprintf(source.bingeGroup,sizeof source.bingeGroup,"aio|1080p|remux");
  snprintf(source.arquivo,sizeof source.arquivo,"Show.S01E01.1080p.BluRay.REMUX.AVC.DTS-HD.MA.5.1-GRP.mkv");
  player_abrir(0,NULL);player_definir_episodio(1,1);
  fontepref_guardar(item.imdb,&source);fontepref_tocando(item.imdb,&source);
  // This calls player close/open AND the source-search reset, as does the
  // countdown or the player's Next button when no prepared result is ready.
  abrirProximoEpisodio(1,2,1);
  assert(!strcmp(requested,"tt4000020:1:2") && aguardandoFonte==1);
  assert(escolhaDoNext(item.imdb,NULL,0));
  assert(!escolhaDoNext("tt4000021",NULL,0));
  Stream next[2]={source,source};
  snprintf(next[0].bingeGroup,sizeof next[0].bingeGroup,"other-release");
  snprintf(next[0].arquivo,sizeof next[0].arquivo,"Show.S01E02.2160p.WEB-DL.HEVC-OTHER.mkv");
  next[0].altura=2160;
  snprintf(next[1].arquivo,sizeof next[1].arquivo,"Show.S01E02.1080p.BluRay.REMUX.AVC.DTS-HD.MA.5.1-GRP.mkv");
  stream_definir_lista(next,2);
  assert(fontepref_binge_tocando(item.imdb)==1);
  // A regular Play/manual episode selection must clear Next intent again.
  buscarParaPlayer();assert(!escolhaDoNext(item.imdb,NULL,0));
  assert(ajustes_fonte_manual());
  // Disabled group preference must still prevent following the playing file.
  snprintf(buscaNextAlvo,sizeof buscaNextAlvo,"%s",requested);
  fontepref_configurar(1,3600,0,1);assert(!escolhaDoNext(item.imdb,NULL,0));
  fontepref_configurar(1,3600,1,1);
  // Play on the title page right after E1 finished (owner, 25/11): the short
  // press on E2 follows the source that played, like Next; once only, only the
  // episode after the finished one, only what played in this process.
  buscarParaPlayer();player_definir_episodio(1,1);fontepref_tocando(item.imdb,&source);
  player_teste_concluiu();
  player_definir_episodio(1,1);detalheSeguirDepoisDoFim("tt4000020:1:1");
  assert(!escolhaDoNext(item.imdb,NULL,0));           // not the next episode: sheet
  player_teste_concluiu();
  player_definir_episodio(1,2);detalheSeguirDepoisDoFim("tt4000020:1:2");
  assert(escolhaDoNext(item.imdb,NULL,0));             // E2 after E1: like Next
  assert(fontepref_binge_tocando(item.imdb)==1);
  buscarParaPlayer();detalheSeguirDepoisDoFim("tt4000020:1:2");
  assert(!escolhaDoNext(item.imdb,NULL,0));           // consumed: the next Play is manual
  player_definir_episodio(1,1);player_teste_concluiu();fontepref_definir_perfil(2);
  // Saved hand choice on disk without playing in RAM (semear == 2) must NOT auto-follow
  // on title-page Play after episode end (only what played in this process, semear == 1).
  assert(fontepref_guardar(item.imdb,&source)==1);
  player_definir_episodio(1,2);detalheSeguirDepoisDoFim("tt4000020:1:2");
  assert(!escolhaDoNext(item.imdb,NULL,0));           // another profile / semear==2: sheet

  // P1 #3: Next inside player -> exit mid-E2 -> normal Play on E2 must open sheet (no stale marker).
  fontepref_definir_perfil(1);fontepref_configurar(1,3600,1,1);
  player_encerrar();player_abrir(0,NULL);player_definir_episodio(1,1);
  fontepref_tocando(item.imdb,&source);
  player_teste_concluiu();
  abrirProximoEpisodio(1,2,1);
  player_encerrar();                                  // exited mid-E2
  player_abrir(0,NULL);player_definir_episodio(1,2);
  buscarParaPlayer();detalheSeguirDepoisDoFim("tt4000020:1:2");
  assert(!escolhaDoNext(item.imdb,NULL,0));           // stale marker cleared: manual sheet
  // Direct lembrarFonte() clear without abrirProximoEpisodio: any closed non-finished session clears it.
  player_definir_episodio(1,1);player_teste_concluiu();
  player_encerrar();                                  // closes non-finished session -> lembrarFonte clears
  player_abrir(0,NULL);player_definir_episodio(1,2);
  buscarParaPlayer();detalheSeguirDepoisDoFim("tt4000020:1:2");
  assert(!escolhaDoNext(item.imdb,NULL,0));

  // P1 #2a: manual mode + priority 3 ("From addon") must NEVER skip the sheet,
  // even with a positive Next/post-end match.
  f=fopen(path,"w");assert(f);
  fputs("escolherFonteManual 0\nproximoAutoLocal 0\nfonteGrupoLocal 0\nfontePrioridadeLocal 3\nclassifPlayerLocal 1\n",f);
  fclose(f);
  ajustes_dir(dir);assert(ajustes_fonte_manual() && ajustes_fonte_prioridade()==3);
  fontepref_configurar(1,3600,1,1);
  Stream probe[2]={source,source};
  snprintf(probe[0].bingeGroup,sizeof probe[0].bingeGroup,"other-release");
  snprintf(probe[0].arquivo,sizeof probe[0].arquivo,"Show.S01E02.2160p.WEB-DL.HEVC-OTHER.mkv");
  snprintf(probe[0].url,sizeof probe[0].url,"http://127.0.0.1:1/other.mkv");
  probe[0].altura=2160;
  snprintf(probe[1].arquivo,sizeof probe[1].arquivo,"Show.S01E02.1080p.BluRay.REMUX.AVC.DTS-HD.MA.5.1-GRP.mkv");
  snprintf(probe[1].url,sizeof probe[1].url,"http://127.0.0.1:1/matched.mkv");
  player_definir_episodio(1,1);fontepref_tocando(item.imdb,&source);player_teste_concluiu();
  player_definir_episodio(1,2);buscarParaPlayer();detalheSeguirDepoisDoFim("tt4000020:1:2");
  stream_definir_lista(probe,2);
  assert(escolhaDoNext(item.imdb,NULL,0) && fontepref_binge_tocando(item.imdb)==1);
  assert(stream_verificar_indice_sessao(1,nv_perfil_sessao_ler())==-1);
  fecharFolhaTeste();folhaParaTocar=0;aguardandoFonte=2;
  assert(iniciarEscolhaManualNext(novaGeracaoFonte(),1)==0);
  assert(stream_folha_aberta() && folhaParaTocar==1 && aguardandoFonte==0);
  fecharFolhaTeste();

  // P1 #2b: manual mode + priority 0 ("Balanced") -> FJOB_NEXT_MANUAL verifies ONLY
  // the matched candidate; when it fails, opens the sheet and NEVER probes/plays probe[0].
  f=fopen(path,"w");assert(f);
  fputs("escolherFonteManual 0\nproximoAutoLocal 0\nfonteGrupoLocal 0\nfontePrioridadeLocal 0\nclassifPlayerLocal 1\n",f);
  fclose(f);
  ajustes_dir(dir);assert(ajustes_fonte_manual() && ajustes_fonte_prioridade()==0);
  fontepref_configurar(1,3600,1,1);
  player_definir_episodio(1,1);fontepref_tocando(item.imdb,&source);player_teste_concluiu();
  player_definir_episodio(1,2);buscarParaPlayer();detalheSeguirDepoisDoFim("tt4000020:1:2");
  stream_definir_lista(probe,2);
  assert(stream_fonte_estado(0)==FA_OK);
  unsigned g=novaGeracaoFonte();
  fontePedidoGeracao=g;fonteEscolhida=-2;folhaParaTocar=0;aguardandoFonte=2;
  assert(iniciarEscolhaManualNext(g,1)==1);
  assert(fonteNextManualIdx==1);
  while (fioFonteVivo) { processarFonteJob(); SDL_Delay(2); }
  assert(fonteEscolhida==-1);
  assert(stream_fonte_estado(0)==FA_OK);              // unrelated release was NEVER probed
  assert(stream_fonte_estado(1)==FA_RUIM);            // only matched candidate was probed
  int eraNextManual=(fonteNextManualIdx>=0);
  fonteNextManualIdx=-1;aguardandoFonte=0;
  assert(abrirFolhaManualSeNextFalhou(eraNextManual)==1);
  assert(stream_folha_aberta() && folhaParaTocar==1);
  fecharFolhaTeste();

  limparFonteVOD();player_encerrar();intro_desligar();
  puts("PASS: cold Next preserves playing-source intent through search reset; manual Play and disabled group remain manual");
  puts("PASS: Play on the title page right after the end follows the finished episode's source once");
  puts("PASS: P1 #2 (From addon + failed matched candidate opens sheet without probing unrelated) and P1 #3 (stale marker cleared)");
  return 0;
}
