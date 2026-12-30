// Uso exclusivo na cópia privada. Uma vigência, um filme, apenas loopback.
#ifndef NV_LAB_404
#error "Bancada isolada da reserva"
#endif

enum { RV_EM_ANALISE = 4, LAB_AGORA = 0, LAB_DEPOIS = 1, LAB_JUNTAS = 2, LAB_GUARDA = 3 };
static struct {
  int modo, orcamento, viva, decidiu, reaproveitar, compartilhada, status, erro, ok;
  unsigned porta, revisao;
  uint64_t origem, inicio, cancelou, terminou, decidiuEm, recuou, bytes;
  char url[96];
  pthread_t fio;
  RedeJob *job;
  int semURL, dupla404, descartes, tardia, conferirTardia;
  _Atomic int fim, iniciouHD, resultadoHD, statusHD, extras;
  _Atomic uint64_t comecoHD, fimHD;
} rv100;

static uint64_t rv_micros(void) {
  struct timespec t;
  assert(clock_gettime(CLOCK_MONOTONIC, &t) == 0);
  return (uint64_t)t.tv_sec * 1000000u + t.tv_nsec / 1000u;
}

// Observa a resposta do mesmo GET de 64 B. Sem segunda resolução, sem
// mudar corpo, status, endereço ou valor devolvido pela rede da aplicação.
static _Thread_local int lab_hd_local;
extern int __real_rede_url_final_tipo(const char *, int, const char *const *, char *,
                                      unsigned, int *, char *, unsigned, long *);
int __wrap_rede_url_final_tipo(const char *url, int segundos, const char *const *cab,
                               char *dst, unsigned n, int *http, char *mime, unsigned m, long *corpo) {
  int ok = __real_rede_url_final_tipo(url, segundos, cab, dst, n, http, mime, m, corpo);
  if (lab_hd_local) atomic_store(&rv100.statusHD, http ? *http : -1);
  else if (rv100.origem) atomic_fetch_add(&rv100.extras, 1);
  return ok;
}

static int lab_hd_vencida(void) {
  return rv100.modo == LAB_GUARDA && atomic_load_explicit(&rv100.fimHD, memory_order_acquire) &&
         !atomic_load(&rv100.resultadoHD) && atomic_load(&rv100.statusHD) == 404;
}

// Dublê de observação. A decisão vem do GET original de 64 B.
static int lab_conferencia_cronometrada(const char *url, const char *cab, int prazo) {
  char alvo[96];
  snprintf(alvo, sizeof alvo, "http://127.0.0.1:%u/hd.mp4", rv100.porta);
  assert(prazo == 5 && !strcmp(url, alvo) && (!cab || !*cab));
  assert(atomic_fetch_add(&rv100.iniciouHD, 1) == 0);
  atomic_store(&rv100.comecoHD, rv_micros());
  lab_hd_local = 1;
  int ok = stream_url_serve_prazo(url, cab, prazo);
  lab_hd_local = 0;
  atomic_store(&rv100.resultadoHD, ok);
  atomic_store_explicit(&rv100.fimHD, rv_micros(), memory_order_release);
  return ok;
}

// Começa a conferência no recuo. No paralelo, já existe uma tentativa para
// a mesma URL, no mesmo pedido. Se tiver sido invalidada, reinicia normalmente.
static void lab_conferir_reserva(const Stream *s) {
  if (rv100.reaproveitar && rv100.modo >= LAB_JUNTAS && s && !s->cabecalhos[0] &&
      !strcmp(s->url, rv.reserva) && fontevolta_conferencia() != FV_NADA) {
    rv100.compartilhada = 1;
    return;
  }
  fontevolta_conferir_fonte(s);
}

static int lab_faixa(const RedeResposta *r) {
  // Contrato estrito do servidor sintético. Recusa offset, comprimento e
  // tipo incorretos, mais de um Content-Range ou um aviso com MIME de vídeo.
  if (!r->cabecalhos || !r->corpo || r->status != 206 || r->n_corpo != 128 ||
      strcasecmp(r->mime, "video/mp4") || memcmp(r->corpo, "\0\0\0\030ftyp", 8)) return 0;
  const char *esperado = "Content-Range: bytes 0-127/65536\r\n";
  int n = 0;
  for (const char *p = r->cabecalhos; p && *p; ) {
    if (!strncasecmp(p, "Content-Range:", 14)) {
      if (strncasecmp(p, esperado, strlen(esperado))) return 0;
      ++n;
    }
    p = strchr(p, '\n');
    if (p) p++;
  }
  return n == 1;
}

static int lab_interromper(void *p) {
  (void)p;
  return rv100.modo >= LAB_JUNTAS && atomic_load_explicit(&rv100.fimHD, memory_order_acquire) != 0 && !lab_hd_vencida();
}
static void *lab_pedir_4k(void *p) {
  (void)p;
  const char *cab[] = {"Range: bytes=0-127", NULL};
  uint64_t gasto = rv_micros() - rv100.origem;
  unsigned limite = (unsigned)rv100.orcamento;
  if (gasto < limite * 1000u && !lab_interromper(NULL)) {
    RedePedido pedido = { .url = rv100.url, .cabecalhos = cab,
      .max_bytes = 128, .max_cabecalhos = 4096, .prazo_ms = limite - (unsigned)(gasto/1000u),
      .seguir = 0, .job = rv100.job, .parar = lab_interromper };
    RedeResposta r = {0};
    int sucesso = rede_pedir(&pedido, &r);
    rv100.status = r.status;
    rv100.erro = r.erro;
    rv100.bytes = r.bytes_fio;
    rv100.ok = sucesso && r.erro == REDE_OK && lab_faixa(&r);
    rede_resposta_limpar(&r);
    rede_fio_fechar();
  }
  rv100.terminou = rv_micros();
  atomic_store_explicit(&rv100.fim, 1, memory_order_release);
  return NULL;
}

static int lab_equivalente(const Stream *s, const Stream *c) {
  if (!rv_equivalentes(s, c) || !s->addonChave[0] || !c->addonIdentidade ||
      !c->arquivoReal || strcmp(c->container, "mp4") ||
      strcmp(s->legendaIdiomas, c->legendaIdiomas) || c->dolbyVision ||
      c->cacheNegado || c->appResolvido || c->tsContinuo) return 0;
  // O registro persistido guarda a chave, não o inteiro de instalação.
  // Também exigimos o par na lista corrente, com identidade e chave comuns.
  const Stream *b = NULL;
  for (int j = 0; j < stream_n(); ++j) {
    const Stream *u = stream_item(j);
    if (u && !strcmp(s->url, u->url)) { b = u; break; }
  }
  return b && b->addonIdentidade == c->addonIdentidade && !strcmp(b->addonChave, s->addonChave) &&
         rv_equivalentes(b, c) && !strcmp(b->arquivo, s->arquivo) && !strcmp(b->legendaIdiomas, s->legendaIdiomas);
}

static int rv_comecar(const char *alvo, const Stream *s) {
  if (!rv100.modo || rv100.viva || !rv100.porta || rv100.porta > 65535 ||
      !rv_politica(alvo) || preparo.tem || preparoRodando || preparoEspera || fioFonteVivo ||
      ajustes_fonte_preparar() || ajustes_fonte_precarregar() || player_quer_sair() ||
      !stream_lista_do_alvo(alvo) || stream_idade_ms() > 30000u || stream_preferida() >= 0 ||
      stream_atual() >= 0 || addons_estado() == ADD_BUSCANDO || stream_n() != 2) return 0;
  assert(rv100.orcamento >= 80 && rv100.orcamento <= 120);
  int i = stream_automatico();
  const Stream *u = stream_item(i);
  if (!lab_equivalente(s, u) || !stream_automatico_disponivel(i)) return 0;
  char teste[96], hd[96];
  snprintf(teste, sizeof teste, "http://127.0.0.1:%u/outra.mp4", rv100.porta);
  snprintf(hd, sizeof hd, "http://127.0.0.1:%u/hd.mp4", rv100.porta);
  if (strcmp(u->url, teste) || strcmp(s->url, hd)) return 0;
  RedeGrupo *g = rede_grupo_criar();
  if (!g) return 0;
  rv100.job = rede_job_criar(g); rede_grupo_soltar(g);
  if (!rv100.job) return 0;
  rv100.inicio = rv_micros();
  if (rv100.inicio - rv100.origem >= (uint64_t)rv100.orcamento * 1000) {
    rede_job_soltar(rv100.job); rv100.job = NULL; return 0;
  }
  rv100.revisao = stream_lista_revisao();
  strcpy(rv100.url, teste);
  if (pthread_create(&rv100.fio, NULL, lab_pedir_4k, NULL)) {
    rede_job_soltar(rv100.job); rv100.job = NULL;
    return 0;
  }
  rv100.viva = 1;
  rv_vincular(RV_EM_ANALISE, alvo, u); rv.indice = i;
  strcpy(rv.reserva, s->url);
  fontevolta_conferir_fonte(rv100.modo >= LAB_JUNTAS ? s : NULL);
  aguardandoFonte = 0;
  return 1;
}

// Recuo limitado ao pedido local. Só o 404 da própria URL permite
// descartá-la. Não criar marca persistente de fonte morta por sonda.
static void lab_recuo_404(const char *alvo, int ambas, int mesma) {
  assert(!rv100.semURL && !rv100.tardia && lab_hd_vencida());
  rv100.semURL = !rv_entrega;
  rv100.tardia = !!rv_entrega;
  rv100.dupla404 = ambas;
  if (!rv100.recuou) rv100.recuou = rv_micros();
  int ih = -1, iu = -1;
  if (mesma && stream_lista_do_alvo(alvo) && stream_n() == 2) {
    for (int i = 0; i < 2; i++) {
      const Stream *s = stream_item(i);
      if (s && !strcmp(s->url, rv.reserva)) ih = i;
      if (s && !strcmp(s->url, rv100.url)) iu = i;
    }
  }
  if (!rv100.tardia) fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), "HTTP 404");
  if (ih >= 0) rv100.descartes += stream_automatico_excluir(ih);
  if (iu >= 0 && ambas) rv100.descartes += stream_automatico_excluir(iu);
  if (!rv100.tardia) limparFonteVOD();
  fonteEscolhida = -1;
  // Com duas recusas inequívocas, passar pelo worker após excluir apenas
  // os dois índices desta geração. Caso inconclusivo: não sondar de novo
  // nem descartar a 4K; usar a saída normal do app para nenhuma fonte.
  aguardandoFonte = rv100.descartes == 2 ? 1 : 2;
}

// Se a HD responde depois de termos passado a URL, o vigia real já parou
// o player. Só reaproveitar o diagnóstico dentro do mesmo pedido e lista.
static int lab_tardia(void) {
  char alvo[64] = "";
  if (!rv100.conferirTardia || !lab_hd_vencida() || !rv_entrega || rv100.tardia ||
      !player_aberto() || player_quer_sair() || !nv_perfil_sessao_atual(rv.sessao) ||
      rv.perfil != perfis_ativo() || rv.lista != stream_lista_geracao() ||
      rv100.revisao != stream_lista_revisao() ||
      rv.pedido != atomic_load_explicit(&stalkerGeracao, memory_order_acquire)) return 0;
  alvoPlayer(alvo, sizeof alvo);
  if (strcmp(alvo, rv.alvo) || !rv_politica(alvo) || stream_n() != 2 || !stream_lista_do_alvo(alvo)) return 0;
  int fim = atomic_load_explicit(&rv100.fim, memory_order_acquire);
  lab_recuo_404(alvo, fim && rv100.status == 404 && rv100.erro == REDE_OK, 1);
  return 1;
}

static int tocarFonteGuardada(int deCw);
static void rv_acompanhar(void) {
  if (!rv100.viva) return;
  int fim = atomic_load_explicit(&rv100.fim, memory_order_acquire);
  if (!rv100.decidiu) {
    char alvo[64] = "";
    if (player_aberto() && !player_quer_sair()) alvoPlayer(alvo, sizeof alvo);
    int ativo = rv.estado == RV_EM_ANALISE && alvo[0] && !aguardandoFonte &&
                !strcmp(alvo, rv.alvo) && nv_perfil_sessao_atual(rv.sessao) &&
                rv.perfil == perfis_ativo() && stream_atual() < 0 &&
                rv.pedido == atomic_load_explicit(&stalkerGeracao, memory_order_acquire);
    int valido = ativo && rv_mesma(alvo, 0) && stream_preferida() < 0 &&
                 stream_lista_revisao() == rv100.revisao && stream_idade_ms() <= 30000u;
    uint64_t limite = rv100.origem + (uint64_t)rv100.orcamento * 1000;
    uint64_t pronta = atomic_load_explicit(&rv100.fimHD, memory_order_acquire);
    if (rv100.modo >= LAB_JUNTAS && pronta && pronta < limite && !lab_hd_vencida()) limite = pronta;
    // Se a candidata já voltou 404, dar à reserva em voo a mesma
    // oportunidade de confirmar ou negar esse link até o limite do pedido.
    int esperarHD = rv100.modo == LAB_GUARDA && fim && rv100.status == 404 && !pronta;
    if (valido && (!fim || esperarHD) && rv_micros() < limite) return;
    rv100.decidiuEm = rv_micros();
    rv100.decidiu = 1;
    if (!fim) {
      rv100.cancelou = rv_micros();
      rede_job_cancelar(rv100.job);
    }
    if (ativo) {
      const Stream *s = stream_item(rv.indice);
      static Stream hd;
      int tem = fontevolta_pegar(alvo, sessao_usuario(), perfis_ativo(), SDL_GetTicks(), &hd) &&
                !strcmp(hd.url, rv.reserva) && rv_origem(alvo, sessao_usuario(), perfis_ativo(), hd.url) == RV_RECUO_HD;
      if (valido && fim && rv100.terminou < limite && rv100.ok && tem && s && !strcmp(s->url, rv100.url) &&
          stream_automatico_disponivel(rv.indice) && stream_automatico() == rv.indice &&
          lab_equivalente(&hd, s)) {
        if (rv100.modo >= LAB_JUNTAS) fontevolta_conferir_fonte(NULL);
        fontePedidoGeracao = novaGeracaoFonte(); limparFontePendente();
        rv.pedido = fontePedidoGeracao;
        rv.estado = RV_PROMOVIDA;
        fonteEscolhida = rv.indice; aguardandoFonte = 2;
      } else if (tem && lab_hd_vencida()) {
        lab_recuo_404(alvo, fim && rv100.status == 404 && rv100.erro == REDE_OK, valido);
      } else {
        rv100.reaproveitar = tem && rv100.modo >= LAB_JUNTAS;
        rv100.conferirTardia = valido && tem && rv100.modo == LAB_GUARDA;
        rv_limpar();
        if (!tocarFonteGuardada(0)) { renovarListaDoPlayer(); aguardandoFonte = 1; }
        rv100.reaproveitar = 0;
      }
    } else {
      if (rv.estado == RV_EM_ANALISE) rv_limpar();
      if (rv100.modo >= LAB_JUNTAS) fontevolta_conferir_fonte(NULL);
    }
  }
  if (fim) {
    pthread_join(rv100.fio, NULL);
    rede_job_soltar(rv100.job);
    rv100.job = NULL; rv100.viva = 0;
  }
}
