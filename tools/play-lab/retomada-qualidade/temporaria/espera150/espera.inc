// Exclusivo à bancada. Não permite hosts externos, query, fragmentos,
// cabeçalhos de terceiro, redirecionamentos ou resolução de arquivos.
#ifndef NV_LAB_150
#error "Variante isolada de 150 ms"
#endif
enum { RV_TESTANDO = 4 };
static struct {
  int habilitada, viva, decidiu, semSonda, status, erro, ok;
  unsigned porta;
  uint64_t inicio, cancelou, terminou;
  char url[96];
  pthread_t fio;
  RedeJob *job;
  _Atomic int fim;
} rv150;

static uint64_t rv_micros(void) {
  struct timespec t;
  assert(clock_gettime(CLOCK_MONOTONIC, &t) == 0);
  return (uint64_t)t.tv_sec * 1000000u + t.tv_nsec / 1000u;
}
static void *rv_testar(void *p) {
  (void)p;
  // Só há um pedido, com orçamento contado antes de criar o fio.
  const char *cab[] = {"Range: bytes=0-127", NULL};
  uint64_t gasto = rv_micros() - rv150.inicio;
  if (gasto < 150000) {
    RedePedido pedido = { .url = rv150.url, .cabecalhos = cab,
      .max_bytes = 128, .prazo_ms = 150 - (unsigned)(gasto/1000u),
      .seguir = 0, .job = rv150.job };
    RedeResposta r = {0};
    int sucesso = rede_pedir(&pedido, &r);
    rv150.status = r.status; rv150.erro = r.erro;
    rv150.ok = sucesso && r.erro == REDE_OK && r.status == 206 &&
               !strcasecmp(r.mime, "video/mp4") && r.n_corpo == 128 &&
               r.corpo && !memcmp(r.corpo + 4, "ftyp", 4);
    rede_resposta_limpar(&r);
    rede_fio_fechar();
  }
  rv150.terminou = rv_micros();
  atomic_store_explicit(&rv150.fim, 1, memory_order_release);
  return NULL;
}

static int rv_comecar(const char *alvo, const Stream *s) {
  if (!rv150.habilitada || rv150.viva || !rv150.porta || rv150.porta > 65535 ||
      !rv_politica(alvo) || preparo.tem || preparoRodando || preparoEspera || fioFonteVivo ||
      ajustes_fonte_preparar() || ajustes_fonte_precarregar() || player_quer_sair() ||
      !stream_lista_do_alvo(alvo) || stream_idade_ms() > 30000u || stream_preferida() >= 0 ||
      stream_atual() >= 0 || addons_estado() == ADD_BUSCANDO || stream_n() != 2) return 0;
  int i = stream_automatico();
  const Stream *u = stream_item(i);
  if (!rv_equivalentes(s, u) || !stream_automatico_disponivel(i)) return 0;
  char teste[96], hd[96];
  snprintf(teste, sizeof teste, "http://127.0.0.1:%u/outra.mp4", rv150.porta);
  snprintf(hd, sizeof hd, "http://127.0.0.1:%u/hd.mp4", rv150.porta);
  if (strcmp(u->url, teste) || strcmp(s->url, hd)) return 0;
  RedeGrupo *g = rede_grupo_criar();
  if (!g) return 0;
  rv150.job = rede_job_criar(g); rede_grupo_soltar(g);
  if (!rv150.job) return 0;
  rv150.inicio = rv_micros();
  rv150.terminou = rv150.cancelou = 0;
  rv150.decidiu = rv150.ok = rv150.status = rv150.erro = 0;
  strcpy(rv150.url, teste);
  atomic_store(&rv150.fim, 0);
  if (pthread_create(&rv150.fio, NULL, rv_testar, NULL)) {
    rede_job_soltar(rv150.job); rv150.job = NULL;
    return 0;
  }
  rv150.viva = 1;
  rv_vincular(RV_TESTANDO, alvo, u); rv.indice = i;
  strcpy(rv.reserva, s->url);
  // A única sonda desta intenção foi redirecionada à alternativa 4K.
  fontevolta_conferir_fonte(NULL);
  aguardandoFonte = 0;
  return 1;
}

static int tocarFonteGuardada(int deCw);
static void rv_acompanhar(void) {
  if (!rv150.viva) return;
  int fim = atomic_load_explicit(&rv150.fim, memory_order_acquire);
  if (!rv150.decidiu) {
    char alvo[64] = "";
    if (player_aberto() && !player_quer_sair()) alvoPlayer(alvo, sizeof alvo);
    int ativo = rv.estado == RV_TESTANDO && alvo[0] && !aguardandoFonte &&
                !strcmp(alvo, rv.alvo) && nv_perfil_sessao_atual(rv.sessao) &&
                rv.perfil == perfis_ativo() && stream_atual() < 0 &&
                rv.pedido == atomic_load_explicit(&stalkerGeracao, memory_order_acquire);
    int valido = ativo && rv_mesma(alvo, 0) && stream_preferida() < 0;
    int noPrazo = (fim ? rv150.terminou : rv_micros()) - rv150.inicio < 150000;
    if (valido && !fim && noPrazo) return;
    rv150.decidiu = 1;
    if (!fim) {
      rv150.cancelou = rv_micros();
      rede_job_cancelar(rv150.job);
    }
    if (ativo) {
      const Stream *s = stream_item(rv.indice);
      static Stream hd;
      int tem = fontevolta_pegar(alvo, sessao_usuario(), perfis_ativo(), SDL_GetTicks(), &hd) &&
                !strcmp(hd.url, rv.reserva) && rv_origem(alvo, sessao_usuario(), perfis_ativo(), hd.url) == RV_RECUO_HD;
      if (valido && fim && noPrazo && rv150.ok && tem && s && !strcmp(s->url, rv150.url) &&
          stream_automatico_disponivel(rv.indice) && stream_automatico() == rv.indice &&
          rv_equivalentes(&hd, s)) {
        fontePedidoGeracao = novaGeracaoFonte(); limparFontePendente();
        rv.pedido = fontePedidoGeracao;
        rv.estado = RV_PROMOVIDA;
        fonteEscolhida = rv.indice; aguardandoFonte = 2;
      } else {
        rv_limpar(); rv150.semSonda = 1;
        if (!tocarFonteGuardada(0)) { renovarListaDoPlayer(); aguardandoFonte = 1; }
        rv150.semSonda = 0;
      }
    } else if (rv.estado == RV_TESTANDO) rv_limpar();
  }
  // Não bloquear o quadro esperando a liberação do socket.
  if (fim) {
    pthread_join(rv150.fio, NULL);
    rede_job_soltar(rv150.job);
    rv150.job = NULL; rv150.viva = 0;
  }
}
