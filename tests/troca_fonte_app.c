// Integração sem tela. O relógio do player e a rede são controlados aqui.
// O relógio de abertura, a fila, a política do add-on, o worker e o
// consumidor do resultado vêm de app.c, streams.c, inicio.c e fontefalha.c.
#define SDL_GetTicks relogioDaAbertura
#include "fontesmortas_orcamento.c"
#include <pthread.h>

#ifdef NDEBUG
#error "troca_fonte_app requer assert"
#endif

static Uint32 instante = 1000;
static int imagem, entregas, esperas, falhas, entregue = -1;
static int travada;   // a fonte guardada ja tocou e parou
static int soCorte;   // a pergunta do outro corte espera mais uma vez, com o filme ja parado
static const char *enderecos[] = {
  "https://midia.invalid/0.mp4", "https://midia.invalid/1.mp4",
  "https://midia.invalid/2.mp4", "https://midia.invalid/3.mp4"
};
static int indiceDireto(const char *url) {
  for (int i = 0; i < 4; i++) if (!strcmp(url, enderecos[i])) return i;
  foraDoCenario(__func__);
}

Uint32 SDLCALL relogioDaAbertura(void) { return instante; }
// A UI ainda mostra o carregamento. Só o backend avisou que já deu imagem.
int player_carregando(void) { return 1; }
static int foraCache;
int player_fonte_fora_cache(void) { return foraCache; }
int video_fonte_tocou(void) { return imagem || travada; }
int video_reconectando(void) { return 0; }
int video_dv_ativo(void) { return 0; }
double video_buffer_fim(void) { return 0; }
static unsigned travadaMs;
unsigned video_bufferando_ms(void) { return travadaMs; }
const char *video_erro_texto(void) { return ""; }
const char *video_url_atual(void) { return entregue < 0 ? "" : enderecos[entregue]; }
void video_parar(void) { foraDoCenario(__func__); }
void player_erro_fonte(void) { foraDoCenario(__func__); }
void player_erro_fonte_motivo(const char *s, const char *d) {
  (void)s; (void)d; foraDoCenario(__func__);
}
void player_inicio_falha(void) { assert(!imagem); falhas++; }
void player_voltar_a_esperar(void) { assert(!imagem && (soCorte || falhas == esperas + 1)); esperas++; }
void player_definir_fonte(const char *u) {
  assert(!imagem && (soCorte || entregas == esperas));
  entregue = indiceDireto(u);
  assert(entregue == stream_atual());
  entregas++;
}
void vtregenvio_falha(int motivo, int abriu, int dec, int trocou) {
  (void)trocou; assert(travada ? motivo == 3 : motivo == (falhaReal ? 1 : 2) && !abriu && !dec);
}
int tbabrir_servico(const Stream *s) { (void)s; return -1; }
int g5ui_fontes_vod_atual(void) { return 0; }
void fontepref_id_base(const char *id, char *dst, unsigned tam) { (void)id; (void)dst; (void)tam; foraDoCenario(__func__); }
AddonsConsulta *addons_consulta_capturar(void) { return NULL; }
void addons_buscar(const char *imdb, const char *tipo) { (void)imdb; (void)tipo; foraDoCenario(__func__); }
void servidores_dica(const char *id, const char *titulo, int ano) { (void)id; (void)titulo; (void)ano; foraDoCenario(__func__); }
int srvidx_ano_de(const char *meta) { (void)meta; return 0; }
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
int redesonda_origem(const char *b, char *d, unsigned n) { (void)b; if (n) d[0] = 0; return 0; }
void redesonda_extra(const char *o) { (void)o; }
int redesonda_extra_falhou(void) { return 0; }
void fontevolta_esquecer_alvo(const char *a, const char *u, int p, const char *m) { (void)a; (void)u; (void)p; (void)m; }
void farol_registrar_consertou(int a) { (void)a; }
void farol_registrar_resultado(int a, int ok) { (void)a; (void)ok; }
// So resta outro corte: a fila e a decisao sao as reais, a tela e um duble.
static int corteAjuste, corteTela, corteResposta, corteGravados, cortePerguntas, corteFolha;
int ajustes_outro_corte(void) { return corteAjuste; }
void ajustes_definir_outro_corte(int v) { corteAjuste = v; corteGravados++; }
int player_outro_corte_perguntar(void) { corteTela = 1; cortePerguntas++; return 1; }
int player_outro_corte_aberta(void) { return corteTela; }
int player_outro_corte_resposta(void) {
  int r = corteResposta;
  if (r) corteTela = corteResposta = 0;
  return r;
}
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
void tbabrir_chave(char *o, unsigned n, const char *u, const char *h,
                   const char *a, uint64_t t) { foraDoCenario(__func__); }
int tbabrir_recuperar(const Stream *s, const char *u) { foraDoCenario(__func__); }
void tex_aliviar(void) { foraDoCenario(__func__); }
void txt_aliviar(void) { foraDoCenario(__func__); }
void assrender_aliviar(void) { foraDoCenario(__func__); }
#pragma GCC diagnostic pop

// A barreira é no HTTP do worker real. Nunca usar sleep para decidir se a
// imagem chegou antes ou depois da resposta. O alarme só limita travamentos.
static pthread_mutex_t travaSonda = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinalSonda = PTHREAD_COND_INITIALIZER;
static int liberar, primeiraFalha, consultas, ordem[3];
static int hls, leiturasPlaylist, prazoPlaylist;
static const char playlist[] =
  "#EXTM3U\n#EXT-X-TARGETDURATION:6\n#EXTINF:6,\nparte.ts\n#EXT-X-ENDLIST\n";
// O GET da playlist é uma operação distinta da resolução da URL.
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  assert(hls && !strcmp(u, enderecos[2]) && !c && st && s > 0);
  leiturasPlaylist++;
  prazoPlaylist = s;
  *st = 200;
  char *corpo = strdup(playlist);
  assert(corpo);
  return corpo;
}
int rede_url_final_tipo(const char *u, int s, const char *const *c, char *d,
                        unsigned t, int *st, char *m, unsigned mt, long *b) {
  (void)s; (void)c;
  pthread_mutex_lock(&travaSonda);
  assert(consultas < 3);
  ordem[consultas++] = indiceDireto(u);
  pthread_cond_signal(&sinalSonda);
  while (!liberar) pthread_cond_wait(&sinalSonda, &travaSonda);
  int ok = consultas != 1 || !primeiraFalha;
  pthread_mutex_unlock(&travaSonda);
  if (st) *st = ok ? 200 : 503;
  if (b) *b = ok ? (hls ? (long)strlen(playlist) : 5000000) : 0;
  if (m && mt) snprintf(m, mt, "%s", hls ? "application/vnd.apple.mpegurl" : "video/mp4");
  snprintf(d, t, "%s", ok ? u : "");
  return ok;
}
static void esperarPrimeira(void) {
  pthread_mutex_lock(&travaSonda);
  while (!consultas) pthread_cond_wait(&sinalSonda, &travaSonda);
  assert(consultas == 1 && ordem[0] == 2);
  pthread_mutex_unlock(&travaSonda);
}
static void soltarPrimeira(void) {
  pthread_mutex_lock(&travaSonda);
  liberar = 1;
  pthread_cond_signal(&sinalSonda);
  pthread_mutex_unlock(&travaSonda);
}
static void recolher(void) {
  assert(fioFonteVivo);
  while (atomic_load_explicit(&fonteJob.estado, memory_order_acquire) != FJOB_DONE) usleep(1000);
  observarOrigemCurta();
  processarFonteJob();
  assert(!fioFonteVivo);
}
static void consumir(void) {
  confirmarTrocaCurta();
  consumirFonte();
  assert(!folhaAberta && !aguardandoFonte && !trocaCurtaPendente());
}

// A mesma lista dos IDs 85 e 87 de troca_fonte. A opção 1 não declara
// Theatrical, a 2 confirma. Uma quarta opção detecta sonda após cancelamento.
static void abrir(int politica, int quarta) {
  int quantidade = quarta ? 4 : 3;
  Stream *l = calloc(quantidade, sizeof *l);
  assert(l);
  ling_local_audio("pt");
  for (int i = 0; i < quantidade; i++) {
    strcpy(l[i].url, enderecos[i]);
    strcpy(l[i].provedor, "Teste");
    strcpy(l[i].rotulo, i == 1 ? "Obra  SDR" : "Obra Theatrical SDR");
    strcpy(l[i].audioIdiomas, "pt");
    l[i].fileIdx = -1; l[i].altura = 1080;
  }
  stream_definir_lista(l, quantidade);
  free(l);
  assert(stream_n() == quantidade && stream_automatico() == 0);
  if (politica) {
    FonteFalhaConfig cfg;
    fontefalha_config(&cfg);
    cfg.addons = 1;
    assert(adotarPoliticaFonte(fontefalha_sessao_nova(&cfg, 0, 0), -1));
    assert(stream_falha_semear_manual(fonteFalha, 0, fonteFalhaLista, enderecos[0]));
  }
  fontePedidoGeracao = novaGeracaoFonte();
  fonteVODAutomatica = 1;
  aguardandoFonte = 2;
  fonteEscolhida = 0;
  consumir();
  assert(entregas == 1 && entregue == 0 && fonteVODTentativas == 1);
  assert(fonteVODDesde == instante && !consultas);
  assert(!stream_troca_sem_perda(stream_lista_geracao(), 0, 1));
  assert(stream_troca_sem_perda(stream_lista_geracao(), 0, 2));
  if (quarta) assert(stream_troca_sem_perda(stream_lista_geracao(), 0, 3));
}
static void conferirOrigem(Uint32 inicio) {
  assert(stream_atual() == 0 && entregue == 0 && entregas == 1);
  assert(fonteVODAutomatica && fonteVODDesde == inicio);
  assert(!esperas && !falhas && !folhaAberta);
  assert(!stream_automatico_excluida(0) && stream_vod_falhou_ha(0) < 0);
}
static void vigiar(Uint32 inicio, unsigned decorrido) {
  instante = inicio + decorrido;
  tentarProximaFonteVOD();
}

// A 1 e do mesmo corte e a conferencia a recusa; a 2 e outro corte. A resposta
// -1 da fila vira a pergunta, com a fonte que falhou ainda de referencia.
static void soOutroCorte(int politica, const char *como) {
  int automatico = !strcmp(como, "corte_auto"), manual = !strcmp(como, "corte_manual");
  semRegraSense = soCorte = primeiraFalha = liberar = 1;
  Stream *l = calloc(3, sizeof *l);
  assert(l);
  ling_local_audio("pt");
  for (int i = 0; i < 3; i++) {
    strcpy(l[i].url, enderecos[i]);
    strcpy(l[i].provedor, "Teste");
    strcpy(l[i].rotulo, i == 2 ? "Obra Extended SDR" : i ? "Obra  SDR" : "Obra Theatrical SDR");
    strcpy(l[i].audioIdiomas, "pt");
    l[i].fileIdx = -1; l[i].altura = 1080;
  }
  static CatItem filme;
  if (!strcmp(como, "corte_guardada")) {   // a lista tem de ser do titulo que toca
    snprintf(filme.imdb, sizeof filme.imdb, "tt0000001");
    filmeTeste = &filme;
    stream_definir_alvo(filme.imdb);
  }
  stream_definir_lista(l, 3);
  free(l);
  if (politica) {
    FonteFalhaConfig cfg;
    fontefalha_config(&cfg);
    cfg.addons = 1;
    assert(adotarPoliticaFonte(fontefalha_sessao_nova(&cfg, 0, 0), -1));
    assert(stream_falha_semear_manual(fonteFalha, 0, fonteFalhaLista, enderecos[0]));
  }
  fontePedidoGeracao = novaGeracaoFonte();
  fonteVODAutomatica = 1; aguardandoFonte = 2; fonteEscolhida = 0;
  consumir();
  Uint32 inicio = fonteVODDesde;
  if (!strcmp(como, "corte_guardada")) {
    // O Continuar abriu a fonte guardada, que travou: o vigia dela so assume
    // porque ha outro corte, e a troca que ele arma vira a mesma pergunta.
    voltaFonte = *stream_item(0);
    if (fonteFalha) { fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL; }
    fonteVODAutomatica = 0; guardadaTocando = guardadaAutomatica = 1;
    assert(stream_automatico_excluir(1) == 1);
    voltaDesde = inicio;
    (void)travadaPedeTroca();
    travada = 1; travadaMs = VOD_FONTE_BUFFER_MS + 1; instante += 40000;
    vigiarTravadaGuardada();
    assert(fonteVODAutomatica && !guardadaTocando && stream_atual() == 0 && !cortePerguntas);
    tentarProximaFonteVOD();
    assert(cortePerguntas == 1 && corteTela && !fioFonteVivo && !consultas && entregas == 1 && !folhaAberta);
    assert(stream_atual() == 0 && !fonteVODDesde);
    printf("APP %s %s\n", politica ? "addons" : "vod", como);
    limparFonteVOD();
    stream_definir_lista(NULL, 0);
    return;
  }
  vigiar(inicio, 30001);
  assert(fioFonteVivo && !cortePerguntas);
  recolher(); consumir();
  assert(consultas == 1 && ordem[0] == 1 && cortePerguntas == 1 && corteTela);
  assert(stream_atual() == 0 && entregas == 1 && !fonteVODDesde && fonteVODAutomatica);
  for (int i = 0; i < 3; i++) { instante += 60000; tentarProximaFonteVOD(); atenderOutroCorte(); }
  assert(consultas == 1 && entregas == 1 && cortePerguntas == 1 && !fioFonteVivo && !corteGravados);
  corteResposta = automatico ? PLR_OUTRO_CORTE_AUTOMATICO : manual ? PLR_OUTRO_CORTE_MANUAL : PLR_OUTRO_CORTE_VOLTAR;
  atenderOutroCorte();
  assert(corteGravados == (automatico || manual));
  if (automatico) {
    assert(fioFonteVivo && !folhaAberta);
    recolher();
    consumir();
    assert(entregas == 2 && consultas == 2 && ordem[1] == 2 && entregue == 2 && stream_atual() == 2 && cortePerguntas == 1);
  } else {
    assert(folhaAberta == 1 && !fioFonteVivo && consultas == 1 && !fonteVODAutomatica);
  }
  printf("APP %s %s\n", politica ? "addons" : "vod", como);
  limparFonteVOD();
  stream_definir_lista(NULL, 0);
}

// A fonte cai com add-ons por responder e so ha outro corte ate ali: espera por
// eles, sem cartao. O mesmo corte que chega toca sozinho; sem ele, pergunta.
static void outroCorteParcial(const char *como) {
  int mesmo = !strcmp(como, "corte_parcial_mesmo");
  semRegraSense = soCorte = liberar = loteParcial = buscaParcial = 1;
  int cota = !strcmp(como, "corte_parcial_cota");   // "Outra fonte se falhar" = 1
  primeiraLista = cota || !strcmp(como, "corte_parcial_primeira");
  if (cota) reporVezes = 1;
  Stream *l = calloc(3, sizeof *l);
  assert(l);
  ling_local_audio("pt");
  for (int i = 0; i < 3; i++) {
    strcpy(l[i].url, enderecos[i]);
    strcpy(l[i].provedor, i == 1 ? "Outro" : "Teste");
    strcpy(l[i].rotulo, i == 1 ? "Obra Extended SDR" : "Obra Theatrical SDR");
    strcpy(l[i].audioIdiomas, "pt");
    l[i].fileIdx = -1; l[i].altura = 1080;
  }
  stream_definir_lista(l, 2);
  fontePedidoGeracao = novaGeracaoFonte();
  fonteVODAutomatica = 1; aguardandoFonte = 2; fonteEscolhida = 0;
  consumir();
  assert(entregas == 1);
  foraCache = !strcmp(como, "corte_parcial_cache");
  vigiar(fonteVODDesde, 30001);
  foraCache = 0;
  assert(aguardandoFonte == 1 && esperas == 1 && stream_atual() == 0 && !fioFonteVivo && !folhaAberta && !cortePerguntas);
  for (int i = 0; i < 3; i++) { instante += 1000; processarBusca(); consumirFonte(); tentarProximaFonteVOD(); }
  assert(aguardandoFonte == 1 && esperas == 1 && !fioFonteVivo && !consultas);
  if (mesmo) stream_lista_acrescentar(l + 2, 1, 1);
  if (cota) {   // chega mais um do outro corte: a conferencia negada nao gasta a cota
    strcpy(l[2].rotulo, "Obra Extended SDR");
    stream_lista_acrescentar(l + 2, 1, 1);
    processarBusca();
    assert(fioFonteVivo);
    recolher(); consumirFonte();
    assert(aguardandoFonte == 1 && !cortePerguntas && !folhaAberta && fonteVODTentativas == 1);   // so a que tocou
  }
  buscaParcial = 0;
  free(l);
  processarBusca();
  assert(fioFonteVivo && fonteJob.tipo == FJOB_ADDON);
  recolher(); consumir();
  if (mesmo) assert(entregas == 2 && entregue == 2 && stream_atual() == 2 && !cortePerguntas);
  else assert(entregas == 1 && cortePerguntas == 1 && corteTela && stream_atual() == 0 && !fonteVODDesde);
  assert(!folhaAberta && !corteGravados);
  printf("APP vod %s\n", como);
  reporVezes = 2;
  limparFonteVOD();
  stream_definir_lista(NULL, 0);
}

int main(int argc, char **argv) {
  alarm(15);
  assert(argc == 3);
  int politica = !strcmp(argv[1], "addons");
  if (!strncmp(argv[2], "corte_parcial", 13)) { outroCorteParcial(argv[2]); return 0; }
  if (!strncmp(argv[2], "corte_", 6)) { soOutroCorte(politica, argv[2]); return 0; }
  int esgotada = !strcmp(argv[2], "esgotada");
  int hlsImagem = !strcmp(argv[2], "hls_imagem");
  int hlsValida = !strcmp(argv[2], "hls_valida");
  int durante = hlsImagem || !strcmp(argv[2], "imagem");
  int resposta = hlsValida || !strcmp(argv[2], "resposta");
  int confirmar = !strcmp(argv[2], "confirmacao");
  int cancelar = !strcmp(argv[2], "cancelar");
  int segunda = !strcmp(argv[2], "segunda");
  // A origem curta FALHA de verdade enquanto a reserva chega.
  int falha = !strcmp(argv[2], "falha");
  if (falha) resposta = 1;
  assert((politica || !strcmp(argv[1], "vod")) &&
         esgotada + durante + resposta + confirmar + cancelar + segunda == 1);
  // Mesmos metadados e respostas em cancelar e segunda. Só muda a imagem.
  primeiraFalha = esgotada || cancelar || segunda;
  hls = hlsImagem || hlsValida;
  if (hls) enderecos[2] = "https://midia.invalid/2.m3u8";
  abrir(politica, cancelar || segunda);
  Uint32 inicio = fonteVODDesde;
  vigiar(inicio, 15000);
  assert(!fioFonteVivo && !consultas);
  vigiar(inicio, 15001);
  assert(fioFonteVivo && fonteCurtaMantida && trocaCurtaPendente());
  assert(fonteJob.tipo == (politica ? FJOB_FALHA : FJOB_PROXIMA_VOD));
  esperarPrimeira();
  conferirOrigem(inicio);
  if (durante || cancelar) {
    imagem = 1;
    observarOrigemCurta();
    assert(atomic_load_explicit(&fonteJob.cancelarReserva, memory_order_acquire));
  }
  soltarPrimeira();
  recolher();
  if (hls) {
    fprintf(stderr, "HLS %s %s %d %d %d\n", argv[1], argv[2], consultas, leiturasPlaylist, prazoPlaylist);
    assert(leiturasPlaylist == hlsValida);
  }
  assert(consultas == 1 + segunda && stream_item(1)->conferencia == FA_NADA);
  conferirOrigem(inicio);
  if (confirmar || resposta || segunda) assert(fonteEscolhida == 2 + segunda && aguardandoFonte == 2);
  if (confirmar) imagem = 1; // sucesso da origem entre recolher o job e consumir
  falhaReal = falha;
  consumir();
  if (esgotada) {
    conferirOrigem(inicio);
    assert(stream_item(2)->conferencia == FA_RUIM);
    assert((politica ? fontefalha_tentativas(fonteFalha) : fonteVODTentativas) == 2);
    vigiar(inicio, 15002); vigiar(inicio, 29999); vigiar(inicio, 30000);
    assert(!fioFonteVivo && consultas == 1);
    conferirOrigem(inicio);
    vigiar(inicio, 30001);
    assert(fioFonteVivo && !trocaCurtaPendente());
    recolher();
    consumir();
    assert(consultas == 2 && ordem[1] == 1 && entregue == 1);
    assert(entregas == 2 && esperas == 1 && falhas == 1 && fonteVODTentativas == 3);
  } else if (resposta || segunda) {
    if (segunda) assert(ordem[1] == 3 && stream_item(2)->conferencia == FA_RUIM);
    assert(entregue == 2 + segunda && entregas == 2);
    assert(esperas == 1 && falhas == 1 && fonteVODTentativas == 2 + segunda);
  } else {
    vigiar(inicio, 30001);
    conferirOrigem(inicio);
    assert(!fioFonteVivo && consultas == 1);
    if (cancelar) assert(stream_item(3)->conferencia == FA_NADA);
  }
  // Uma vez cada: troca preventiva e troca_prazo, falha real e troca_falha.
  if (esgotada || resposta || segunda)
    assert(nMotivos == 1 && motivos[0] == (falha ? PM_FALHA : PM_PRAZO));
  else assert(!nMotivos);
  printf("APP %s %s %d %d %d %d %d\n", argv[1], argv[2], consultas, entregue, entregas, esperas, falhas);
  limparFonteVOD();
  stream_definir_lista(NULL, 0);
  return 0;
}
