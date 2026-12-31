// Recomeço/retomada: o seek recusado e o Start over na reassistida não podem
// gravar um ponto baixo por cima do progresso salvo (local, arquivo, parcial).
// Inclui a fixture do trailer (pipeline falso, NV_SHOT_HOOKS) e exercita a
// saída real do player.
#define main fixture_main
#include "player_visto_trailer.c"
#undef main
#include "partes.h"
#include "fontevolta.h"
#include "streams.h"
#include "dados.h"
#include "rewatch.h"
#include "sessao.h"

static double pontoLocal(const char *chave) {
  ProgRegistro r;
  prog_invalidar();
  return prog_por_chave(chave, &r) ? r.posSeg : -1.0;
}

static double pontoArquivo(const char *alvo) {
  PartesPonto p;
  return partes_ponto_pegar(alvo, sessao_usuario(), perfis_ativo(), &p) ? p.pos : -1.0;
}

static void guardarArquivo(const char *alvo, double pos) {
  PartesPonto p = { 0, 1, 1, pos };
  partes_arquivo_definir(alvo, 0, 1, 1);
  partes_ponto_guardar(alvo, sessao_usuario(), perfis_ativo(), &p);
}

static void filmeComPonto(const char *id, double pos, double duracao, int pct) {
  CatItem c = {0};
  assert(prog_gravar_local(id, 0, 0, pos, duracao, 1));
  strcpy(c.imdb, id); strcpy(c.tipo, "movie"); c.progresso = pct;
  cat_definir(&c, 1);
  nTrakt = nVisto = 0; dur = duracao; creditos = 0;
}

// So o percentual do catalogo, sem registro local: arma o guarda pelo
// percentual inteiro truncado (a janela de incerteza de 1%).
static void filmeSoCatalogo(const char *id, double duracao, int pct) {
  CatItem c = {0};
  strcpy(c.imdb, id); strcpy(c.tipo, "movie"); c.progresso = pct;
  cat_definir(&c, 1);
  nTrakt = nVisto = 0; dur = duracao; creditos = 0;
}

static void filmeSemPonto(const char *id, double duracao) {
  CatItem c = {0};
  strcpy(c.imdb, id); strcpy(c.tipo, "movie"); c.progresso = 0;
  cat_definir(&c, 1);
  nTrakt = nVisto = 0; dur = duracao; creditos = 0;
}

static void serieRewatch(const char *id, int parcial) {
  CatItem c = {0}; CatEp ep = {0};
  strcpy(c.imdb, id); strcpy(c.tipo, "series");
  strcpy(c.meta, "17 min");
  c.temporada = 1; c.episodio = 1; c.progresso = 0;
  ep.temporada = ep.episodio = 1;
  snprintf(ep.duracao, sizeof ep.duracao, "17 min");
  cat_definir(&c, 1);
  cat_definir_episodios(0, &ep, 1);
  rewatch_iniciar(id, RW_ORIGEM_TITULO);
  rewatch_parcial(id, 1, 1, parcial);
  nTrakt = nVisto = 0; dur = 1020; creditos = 0;
}

static void abrirSerie(void) {
  pos = 0;
  player_abrir(0, fonte);
  player_definir_episodio(1, 1);
  quadro(); quadro();
}

static void recomecarConfirmado(void) {
  if (player_retomar_pergunta_aberta()) player_retomar_pergunta_responder(0);
  else player_recomecar();
  quadro();
}

static int parcialDe(const char *id) {
  int t = 0, e = 0, p = 0;
  return rewatch_parcial_de(id, &t, &e, &p) && t == 1 && e == 1 ? p : -1;
}

// A troca automatica: a fonte nova abre com o instante da anterior.
static void trocarFonte(double instante, double duracaoNova) {
  player_definir_retomada_fonte(instante);
  player_voltar_a_esperar();
  dur = duracaoNova; pos = 0;
  player_definir_fonte(fonte);
  quadro(); quadro();
}

static void pontoAlemDaFonteNova(void) {
  int n;
  // 7500 s numa fonte de 7000 s: nao busca alem do fim, nao marca visto, e
  // sair aos 40 s conserva o ponto salvo.
  filmeComPonto("tt90004830", 7500, 9000, 83);
  dur = 7000; pos = 0; n = nBuscas;
  player_abrir(0, NULL);
  player_definir_retomada_fonte(7500);
  player_definir_fonte(fonte); quadro(); quadro();
  assert(nBuscas == n && pos == 0);
  assert(!player_retomar_pergunta_aberta());
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004830") - 7500) < 1.0);
  assert(nVisto == 0);

  // A curta cai antes de 30 s: a terceira, longa, volta aos 7500 s.
  filmeComPonto("tt90004831", 7500, 9000, 83);
  dur = 7000; pos = 0;
  player_abrir(0, NULL);
  player_definir_retomada_fonte(7500);
  player_definir_fonte(fonte); quadro(); quadro();
  tocar(10, 1);
  n = nBuscas;
  trocarFonte(10, 9000);
  assert(nBuscas == n + 1 && fabs(pos - 7500) < 1.0);
  player_encerrar();

  // A curta toca 100 s e cai: a terceira continua dos 100 s, e a guarda
  // segue valendo para o ponto recusado.
  filmeComPonto("tt90004832", 7500, 9000, 83);
  dur = 7000; pos = 0;
  player_abrir(0, NULL);
  player_definir_retomada_fonte(7500);
  player_definir_fonte(fonte); quadro(); quadro();
  tocar(100, 1);
  trocarFonte(100, 9000);
  assert(fabs(pos - 100) < 1.0);
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004832") - 7500) < 1.0);

  // Reassistida: a fonte curta comeca do inicio e o parcial de 60% fica.
  serieRewatch("tt90004835", 60);
  pos = 0; dur = 950; n = nBuscas;
  player_abrir(0, NULL);
  player_definir_episodio(1, 1);
  player_definir_retomada_fonte(960);
  player_definir_fonte(fonte); quadro(); quadro();
  assert(nBuscas == n && pos == 0);
  tocar(40, 1);
  player_encerrar();
  assert(parcialDe("tt90004835") == 60 && nTrakt == 0);
  rewatch_encerrar("tt90004835");

  // O mesmo arquivo com o ponto no fim, e um ponto que cabe: uma busca so.
  for (int i = 0; i < 2; i++) {
    double ponto = i ? 3000 : 7000;
    filmeSemPonto(i ? "tt90004834" : "tt90004833", 7000);
    pos = 0; n = nBuscas;
    player_abrir(0, NULL);
    player_definir_retomada_fonte(ponto);
    player_definir_fonte(fonte); quadro(); quadro(); quadro();
    assert(nBuscas == n + 1 && fabs(pos - ponto) < 1.0);
    player_encerrar();
  }
}

// A fonte curta nao vira a do Retomar, e a guarda atravessa a reabertura.
static void fonteCurtaNaReabertura(void) {
  Stream l = {0}, g;
  double recusado;
  l.fileIdx = -1;
  snprintf(l.url, sizeof l.url, "%s", fonte);
  stream_definir_lista(&l, 1);
  stream_definir_atual(0);
  // So uma conta guarda a fonte do Retomar.
  assert(dados_gravar("sessao.txt", "eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJ0ZXN0ZSJ9.x\n\n0"));
  sessao_iniciar();
  assert(*sessao_usuario());
  fontevolta_esquecer_tudo();
  filmeComPonto("tt90004840", 7500, 9000, 83);
  dur = 9000; pos = 0;
  player_abrir(0, NULL);
  player_definir_fonte(fonte); quadro(); quadro();
  player_encerrar();
  assert(fontevolta_pegar("tt90004840", sessao_usuario(), perfis_ativo(), nv_test_ticks(), &g));

  fontevolta_esquecer_tudo();
  filmeComPonto("tt90004841", 7500, 9000, 83);
  dur = 7000; pos = 0;
  player_abrir(0, NULL);
  player_definir_retomada_fonte(7500);
  player_definir_fonte(fonte); quadro(); quadro();
  tocar(100, 1);
  recusado = player_ponto_recusado();
  assert(fabs(recusado - 7500) < 1.0);
  // Saindo da curta, ela nao vira a fonte do Retomar.
  player_encerrar();
  assert(!fontevolta_pegar("tt90004841", sessao_usuario(), perfis_ativo(), nv_test_ticks(), &g));
  dur = 7000; pos = 0;
  player_abrir(0, NULL);
  player_definir_retomada_fonte(7500);
  player_definir_fonte(fonte); quadro(); quadro();
  tocar(100, 1);
  // Reabertura da mesma fonte (Sense): fecha, abre e repoe a guarda.
  player_voltar_a_esperar();
  player_encerrar_fonte();
  pos = 0;
  player_abrir(0, NULL);
  assert(player_ponto_recusado() == 0.0);
  player_repor_ponto_recusado(recusado);
  player_definir_retomada_fonte(100);
  player_definir_fonte(fonte); quadro(); quadro();
  assert(fabs(pos - 100) < 1.0);
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004841") - 7500) < 1.0);

  // Concluido pela fonte curta: a fonte guardada sai, como em qualquer conclusao.
  fontevolta_esquecer_tudo();
  filmeComPonto("tt90004842", 7500, 9000, 83);
  dur = 9000; pos = 0;
  player_abrir(0, NULL);
  player_definir_fonte(fonte); quadro(); quadro();
  player_encerrar();
  assert(fontevolta_pegar("tt90004842", sessao_usuario(), perfis_ativo(), nv_test_ticks(), &g));
  dur = 7000; pos = 0;
  player_abrir(0, NULL);
  player_definir_retomada_fonte(7500);
  player_definir_fonte(fonte); quadro(); quadro();
  tocar(6990, 1);
  assert(player_ponto_recusado() > 0.0);
  player_encerrar();
  assert(!fontevolta_pegar("tt90004842", sessao_usuario(), perfis_ativo(), nv_test_ticks(), &g));
  stream_definir_lista(NULL, 0);
}

// O video de aviso de 120 s no lugar do titulo (C9: 68% virou 16%).
static void curto(const char *id, const char *meta, double saved) {
  CatItem c = {0};
  if (saved > 0) assert(prog_gravar_local(id, 0, 0, saved, 840, 1));
  strcpy(c.imdb, id); strcpy(c.tipo, "movie");
  c.progresso = saved > 0 ? (int)(saved * 100 / 840) : 0;
  if (meta) snprintf(c.meta, sizeof c.meta, "%s", meta);
  cat_definir(&c, 1);
  nTrakt = nVisto = nScrobble = 0; dur = 120; creditos = 0; pos = 0;
  player_abrir(0, fonte);
  player_do_inicio();   // sem a guarda do ponto: so a regra do aviso segura
  quadro(); quadro();
  tocar(115, 1);
  for (int i = 0; i < 1500; i++) quadro();
  player_shot_checkpoint();
}

static void avisoEmTituloCurto(void) {
  curto("tt90004840", "14 min", 571);
  guardarArquivo("tt90004840", 571);
  assert(fabs(pontoLocal("tt90004840") - 571) < 1.0);   // checkpoint
  assert(player_guarda_arquivo() && !player_recomeco_ativo());   // o ponto do arquivo (app.c)
  player_encerrar();
  assert(fabs(pontoLocal("tt90004840") - 571) < 1.0);   // saida
  assert(fabs(pontoArquivo("tt90004840") - 571) < 1.0);
  assert(nScrobble == 0 && nTrakt == 0 && nVisto == 0);
  partes_arquivo_limpar();
  // Curta de 2 min de verdade, e titulo sem minutagem: gravam como antes.
  curto("tt90004841", "2 min", 0);
  assert(!player_guarda_arquivo());
  player_encerrar();
  assert(pontoLocal("tt90004841") > 100 && nScrobble > 0);
  curto("tt90004842", NULL, 0);
  player_encerrar();
  assert(pontoLocal("tt90004842") > 100);
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(""); ling_local_legenda("none");
  ticks = 1;

  // (a) Seek recusado com 4800 s salvos, inclusive no ponto do arquivo.
  // Sem proteger o arquivo, sair aos 40 s grava 40 s por cima dos 4800 s.
  filmeComPonto("tt90004800", 4800, 7200, 66);
  guardarArquivo("tt90004800", 4800);
  pos = 0; seekRecusado = 1; seekDesistiu = 0;
  player_abrir(0, fonte); quadro(); quadro();
  assert(responderRetomar());
  seekDesistiu = 1; quadro();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004800") - 4800) < 1.0);
  assert(fabs(pontoArquivo("tt90004800") - 4800) < 1.0);
  seekRecusado = seekDesistiu = 0;
  partes_arquivo_limpar();

  // Seek recusado e depois passou dos 4800 s: vale a posição real, no
  // progresso local e no ponto do arquivo.
  filmeComPonto("tt90004801", 4800, 7200, 66);
  guardarArquivo("tt90004801", 4800);
  pos = 0; seekRecusado = 1; seekDesistiu = 0;
  player_abrir(0, fonte); quadro(); quadro();
  assert(responderRetomar());
  seekDesistiu = 1; quadro();
  tocar(4900, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004801") - 4900) < 2.0);
  assert(fabs(pontoArquivo("tt90004801") - 4900) < 2.0);
  seekRecusado = seekDesistiu = 0;
  partes_arquivo_limpar();

  // (b) Reassistida com parcial 60%. Start over e saída aos 3%: o parcial
  // fica, e o checkpoint/Trakt não publicam o ponto baixo.
  serieRewatch("tt90004802", 60);
  abrirSerie();
  recomecarConfirmado();
  tocar(30, 1);
  player_shot_checkpoint();
  player_encerrar();
  assert(parcialDe("tt90004802") == 60);
  assert(nTrakt == 0);
  rewatch_encerrar("tt90004802");

  // Seek recusado na reassistida: a retomada de 60% não pôde saltar; sair
  // aos 3% não pode reduzir o parcial.
  serieRewatch("tt90004803", 60);
  seekRecusado = 1; seekDesistiu = 0;
  abrirSerie();
  assert(responderRetomar());
  seekDesistiu = 1; quadro();
  tocar(30, 1);
  player_encerrar();
  assert(parcialDe("tt90004803") == 60);
  seekRecusado = seekDesistiu = 0;
  rewatch_encerrar("tt90004803");

  // Start over confirmado, sessão normal: sair antes do ponto antigo
  // conserva 4800 s; passar dele grava a posição real.
  filmeComPonto("tt90004804", 4800, 7200, 66);
  guardarArquivo("tt90004804", 4800);
  player_abrir(0, fonte); quadro(); quadro();
  recomecarConfirmado();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004804") - 4800) < 1.0);
  assert(fabs(pontoArquivo("tt90004804") - 4800) < 1.0);
  partes_arquivo_limpar();

  filmeComPonto("tt90004805", 4800, 7200, 66);
  guardarArquivo("tt90004805", 4800);
  player_abrir(0, fonte); quadro(); quadro();
  recomecarConfirmado();
  tocar(5000, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004805") - 5000) < 2.0);
  assert(fabs(pontoArquivo("tt90004805") - 5000) < 2.0);
  partes_arquivo_limpar();

  // Start over confirmado na reassistida, saída DEPOIS do parcial: 70% vale.
  serieRewatch("tt90004806", 60);
  abrirSerie();
  recomecarConfirmado();
  tocar(714, 1);
  player_encerrar();
  assert(parcialDe("tt90004806") == 70);
  rewatch_encerrar("tt90004806");

  // API legada player_do_inicio: sem guarda, a saída grava o ponto novo.
  // Chamar antes dos quadros: a pergunta P8 ainda não abriu, e responder
  // "Do início" nela armaria o Start over confirmado.
  filmeComPonto("tt90004807", 4800, 7200, 66);
  player_abrir(0, fonte);
  player_do_inicio();
  quadro(); quadro();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoLocal("tt90004807") - 40) < 2.0);

  // Ponto SÓ no arquivo de partes: sem registro local nem % no catálogo.
  // Seek recusado e saída aos 40 s não podem baixar os 4800 s do arquivo.
  filmeSemPonto("tt90004808", 7200);
  guardarArquivo("tt90004808", 4800);
  pos = 0; seekRecusado = 1; seekDesistiu = 0;
  player_abrir(0, fonte); quadro(); quadro();
  seekDesistiu = 1; quadro();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoArquivo("tt90004808") - 4800) < 1.0);
  seekRecusado = seekDesistiu = 0;
  partes_arquivo_limpar();

  // Start over confirmado com ponto só no arquivo: a saída cedo conserva
  // 4800 s; passar do ponto grava a posição real.
  filmeSemPonto("tt90004809", 7200);
  guardarArquivo("tt90004809", 4800);
  player_abrir(0, fonte); quadro(); quadro();
  player_recomecar();
  quadro();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoArquivo("tt90004809") - 4800) < 1.0);
  partes_arquivo_limpar();

  filmeSemPonto("tt90004810", 7200);
  guardarArquivo("tt90004810", 4800);
  player_abrir(0, fonte); quadro(); quadro();
  player_recomecar();
  quadro();
  tocar(4900, 1);
  player_encerrar();
  assert(fabs(pontoArquivo("tt90004810") - 4900) < 2.0);
  partes_arquivo_limpar();

  // Outra fonte: arquivoAntigoSoltar não pode apagar o ponto só do arquivo
  // enquanto a sessão ainda está antes dos 4800 s.
  filmeSemPonto("tt90004811", 7200);
  guardarArquivo("tt90004811", 4800);
  partes_arquivo_limpar();
  pos = 0; seekRecusado = 1; seekDesistiu = 0;
  player_abrir(0, fonte); quadro(); quadro();
  seekDesistiu = 1; quadro();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoArquivo("tt90004811") - 4800) < 1.0);
  seekRecusado = seekDesistiu = 0;

  // API legada com ponto só no arquivo: sem guarda, a saída grava 40 s.
  filmeSemPonto("tt90004812", 7200);
  guardarArquivo("tt90004812", 4800);
  player_abrir(0, fonte);
  player_do_inicio();
  quadro(); quadro();
  tocar(40, 1);
  player_encerrar();
  assert(fabs(pontoArquivo("tt90004812") - 40) < 2.0);
  partes_arquivo_limpar();

  // Retroceder depois de passar do ponto: o guarda se desfez na passagem,
  // entao sair aos 100 s grava 100 s — reler o ponto regravado pela propria
  // sessao (ou o original) bloquearia a saida para sempre.
  filmeSemPonto("tt90004813", 7200);
  guardarArquivo("tt90004813", 4800);
  player_abrir(0, fonte); quadro(); quadro();
  player_recomecar();
  quadro();
  tocar(4900, 1);
  // Os checkpoints de 30 s da reproducao real teriam rodado muito antes dos
  // 4900 s: e neles que o guarda do arquivo se desfaz na passagem.
  player_shot_checkpoint();
  pos = 100; quadro(); quadro();
  player_encerrar();
  fprintf(stderr, "retrocesso: arquivo=%.0f local=%.0f\n",
          pontoArquivo("tt90004813"), pontoLocal("tt90004813"));
  assert(fabs(pontoArquivo("tt90004813") - 100) < 2.0);
  partes_arquivo_limpar();

  // Filme em duas partes, ponto na parte 2 (arquivo 102) aos 1000 s. Na parte
  // 1 a 1500 s os segundos crus ja passam de 1000, mas a parte 2 nem comecou:
  // o guarda nao pode se desfazer — sem o conserto a saida grava a posicao da
  // parte 1 por cima do ponto da parte 2.
  filmeSemPonto("tt90004815", 6000);
  { static PartesLista mpl;
    static ParteArq mpArq[2];
    memset(&mpl, 0, sizeof mpl);
    memset(mpArq, 0, sizeof mpArq);
    mpl.arq = mpArq;
    mpl.usenet = 0; mpl.item = 1; mpl.n = 2;
    mpl.arq[0].id = 101; mpl.arq[0].bytes = 300000000; mpl.arq[0].tipo = PARTE_EP;
    mpl.arq[1].id = 102; mpl.arq[1].bytes = 300000000; mpl.arq[1].tipo = PARTE_EP;
    partes_sessao_iniciar("tt90004815", &mpl, 0);
    partes_arquivo_definir("tt90004815", 0, 1, 102);
    PartesPonto mpp = { 0, 1, 102, 1000 };
    partes_ponto_guardar("tt90004815", sessao_usuario(), perfis_ativo(), &mpp);
    player_abrir(0, fonte); quadro(); quadro();
    player_recomecar();
    quadro();
    tocar(1500, 1);
    player_shot_checkpoint();
    player_encerrar();
    double mpa = pontoArquivo("tt90004815");
    printf("multipartes-parte1: arquivo=%.0f\n", mpa);
    assert(mpa == 1000.0);
    partes_sessao_parar("fim do teste"); }

  // Colisao de file_id ENTRE ITENS (o P1 da revisao): o ponto e da copia do
  // item 99 (file 101, 4800 s) e o Start over toca a copia do item 1, que
  // repete o numero 101 na parte 1. Na parte 2 a 200 s o casamento so por
  // file_id dizia "passou" e a saida gravava 200 por cima dos 4800; casando
  // item e usenet, o ponto alheio cai nos segundos crus e o guarda segura.
  filmeSemPonto("tt90004816", 6000);
  { static PartesLista cpl;
    static ParteArq cpArq[2];
    memset(&cpl, 0, sizeof cpl);
    memset(cpArq, 0, sizeof cpArq);
    cpl.arq = cpArq;
    cpl.usenet = 0; cpl.item = 1; cpl.n = 2;
    cpl.arq[0].id = 101; cpl.arq[0].bytes = 300000000; cpl.arq[0].tipo = PARTE_EP;
    cpl.arq[1].id = 102; cpl.arq[1].bytes = 300000000; cpl.arq[1].tipo = PARTE_EP;
    partes_sessao_iniciar("tt90004816", &cpl, 1);
    partes_arquivo_definir("tt90004816", 0, 1, 102);
    PartesPonto cpp = { 0, 99, 101, 4800 };
    partes_ponto_guardar("tt90004816", sessao_usuario(), perfis_ativo(), &cpp);
    player_abrir(0, fonte); quadro(); quadro();
    player_recomecar();
    quadro();
    tocar(200, 1);
    player_shot_checkpoint();
    player_encerrar();
    double cpa = pontoArquivo("tt90004816");
    printf("multipartes-colisao: arquivo=%.0f\n", cpa);
    assert(cpa == 4800.0);
    partes_sessao_parar("fim do teste"); }

  // O mesmo item e file_id nao bastam: o ponto usenet=1 nao pertence a uma
  // sessao torrent. Mesmo numa parte posterior, 200 s crus ainda nao passaram
  // do ponto alheio de 4800 s e nao podem substitui-lo.
  filmeSemPonto("tt90004817", 6000);
  { static PartesLista upl;
    static ParteArq upArq[2];
    memset(&upl, 0, sizeof upl);
    memset(upArq, 0, sizeof upArq);
    upl.arq = upArq;
    upl.usenet = 0; upl.item = 1; upl.n = 2;
    upl.arq[0].id = 101; upl.arq[0].bytes = 300000000; upl.arq[0].tipo = PARTE_EP;
    upl.arq[1].id = 102; upl.arq[1].bytes = 300000000; upl.arq[1].tipo = PARTE_EP;
    partes_sessao_iniciar("tt90004817", &upl, 1);
    partes_arquivo_definir("tt90004817", 0, 1, 102);
    PartesPonto upp = { 1, 1, 101, 4800 };
    partes_ponto_guardar("tt90004817", sessao_usuario(), perfis_ativo(), &upp);
    player_abrir(0, fonte); quadro(); quadro();
    player_recomecar();
    quadro();
    tocar(200, 1);
    player_shot_checkpoint();
    player_encerrar();
    PartesPonto upa = {0};
    assert(partes_ponto_pegar("tt90004817", sessao_usuario(), perfis_ativo(), &upa));
    assert(upa.usenet == 1 && upa.item == 1 && upa.arquivo == 101 && upa.pos == 4800.0);
    partes_sessao_parar("fim do teste"); }

  // Parte posterior, mesma origem e mesmo item: com o ponto na parte 2 e a
  // sessao na parte 3, a ordem lexicografica ja passou do salvo mesmo que os
  // segundos desta parte sejam menores; a saida grava o arquivo atual.
  filmeSemPonto("tt90004818", 6000);
  { static PartesLista lpl;
    static ParteArq lpArq[3];
    memset(&lpl, 0, sizeof lpl);
    memset(lpArq, 0, sizeof lpArq);
    lpl.arq = lpArq;
    lpl.usenet = 1; lpl.item = 1; lpl.n = 3;
    lpl.arq[0].id = 101; lpl.arq[0].bytes = 300000000; lpl.arq[0].tipo = PARTE_EP;
    lpl.arq[1].id = 102; lpl.arq[1].bytes = 300000000; lpl.arq[1].tipo = PARTE_EP;
    lpl.arq[2].id = 103; lpl.arq[2].bytes = 300000000; lpl.arq[2].tipo = PARTE_EP;
    partes_sessao_iniciar("tt90004818", &lpl, 2);
    partes_arquivo_definir("tt90004818", 1, 1, 103);
    PartesPonto lpp = { 1, 1, 102, 1000 };
    partes_ponto_guardar("tt90004818", sessao_usuario(), perfis_ativo(), &lpp);
    player_abrir(0, fonte); quadro(); quadro();
    player_recomecar();
    quadro();
    tocar(200, 1);
    player_shot_checkpoint();
    player_encerrar();
    PartesPonto lpa = {0};
    assert(partes_ponto_pegar("tt90004818", sessao_usuario(), perfis_ativo(), &lpa));
    assert(lpa.usenet == 1 && lpa.item == 1 && lpa.arquivo == 103 && fabs(lpa.pos - 200.0) < 2.0);
    partes_sessao_parar("fim do teste"); }

  // Passou do ponto do TITULO mas nao do ponto do arquivo: o guarda do
  // arquivo e so o ultimo recurso de quando nao houve ponto do titulo.
  // Start over com o titulo em 40% e o arquivo em 4800 s: assistir a 3600 s
  // (50%) e sair grava a posicao real — manter os 4800 s era o P3.
  filmeComPonto("tt90004814", 2880, 7200, 40);
  guardarArquivo("tt90004814", 4800);
  player_abrir(0, fonte); quadro(); quadro();
  recomecarConfirmado();
  tocar(3600, 1);
  player_shot_checkpoint();
  player_encerrar();
  fprintf(stderr, "alem-titulo: arquivo=%.0f local=%.0f\n",
          pontoArquivo("tt90004814"), pontoLocal("tt90004814"));
  assert(fabs(pontoArquivo("tt90004814") - 3600) < 2.0);
  assert(fabs(pontoLocal("tt90004814") - 3600) < 2.0);
  partes_arquivo_limpar();

  // Percentual so de catalogo (66%, inteiro truncado): o ponto real fica em
  // [66%, 67%). Sair dentro da janela conserva o guarda — nada se grava por
  // cima do ponto salvo.
  filmeSoCatalogo("tt90004820", 7200, 66);
  player_abrir(0, fonte); quadro(); quadro();
  recomecarConfirmado();
  tocar(4800, 1);   // 66,67% — dentro da janela [4752, 4824)
  player_shot_checkpoint();
  player_encerrar();
  assert(pontoLocal("tt90004820") < 1.0);
  assert(nTrakt == 0);

  // Passou da janela inteira (67,08%): o ponto antigo passou de verdade, a
  // posicao real grava.
  filmeSoCatalogo("tt90004821", 7200, 66);
  player_abrir(0, fonte); quadro(); quadro();
  recomecarConfirmado();
  tocar(4830, 1);
  player_shot_checkpoint();
  player_encerrar();
  assert(fabs(pontoLocal("tt90004821") - 4830) < 2.0);

  pontoAlemDaFonteNova();
  avisoEmTituloCurto();
  fonteCurtaNaReabertura();

  SDL_Quit();
  puts("PASS: seek recusado e rewatch preservam o ponto salvo; Start over legitimo continua");
  return 0;
}
