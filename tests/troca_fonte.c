// Regressão da troca automática de VOD. Cada execução parte de uma lista
// nova e usa o relógio, HTTP, perfil e disco em memória de fontesmortas.c.
#define main main_fontesmortas
// Os formatadores da fixture também existem em vazao.c, necessário ao Stream-fit.
#define vazao_fmt_mbps fmt_mbps_teste
#define vazao_fmt_gb fmt_gb_teste
#include "fontesmortas.c"
#undef vazao_fmt_gb
#undef vazao_fmt_mbps
#undef main
#include "inicio.h"
#include <unistd.h>

#ifdef NDEBUG
#error "troca_fonte precisa das verificacoes de assert"
#endif

// Só URLs diretas. O teste pode simular a coleta de add-ons ainda aberta.
static int coletando;
int addons_busca_parcial(void) { return coletando; }
AddEstado addons_estado(void) { return coletando ? ADD_BUSCANDO : ADD_PRONTO; }
int debrid_resolver_servico_cache(int d, const char *h, int f, char *u, unsigned n, int *o) {
  (void)d; (void)h; (void)f; (void)u; (void)n; (void)o;
  abort();
}
void farol_ev(FarolMod mod, int ev, int sev, int32_t a, int32_t b, const char *tok) {
  (void)mod; (void)ev; (void)sev; (void)a; (void)b; (void)tok;
}

static int tentadas[3], total;
static unsigned geracaoTeste;
void farolacao_fonte_tentada_marcar(unsigned geracao, int indice) {
  assert(geracao == geracaoTeste && total < 3);
  tentadas[total++] = indice;
}

enum { FHD, HD720, UHD, DV, CINEMA, SEM_ROTULO, CINEMA_HD720 };
static const struct { int altura, dv; const char *edicao; } versoes[] = {
  [FHD] = {1080, 0, "Extended"}, [HD720] = {720, 0, "Extended"},
  [UHD] = {2160, 0, "Extended"}, [DV] = {1080, 1, "Extended"},
  [CINEMA] = {1080, 0, "Theatrical"}, [SEM_ROTULO] = {1080, 0, ""},
  [CINEMA_HD720] = {720, 0, "Theatrical"}
};
typedef struct {
  const char *nome;
  int versao[3];  // atual, alternativa A, alternativa B
  int pesado, chegando, primeiraAddon;
  int sinal1571; unsigned prazo1571;  // Caracterização anterior, preservada para comparação.
  int outroCorte; // 1 ou 2 para a alternativa divergente no comparador de áudio, 0 se nenhuma.
} Caso;
static const Caso casos[] = {
  // O VOD comum percorre A antes de B. A política por add-on pode inverter.
  // Os IDs 0..47 mantêm os parâmetros originais. 48..95 declaram faixa e áudio.
  {"menor_primeiro",     {FHD, HD720, FHD},             0, 0, 2, 1, 15000, 0},
  {"igual_primeiro",     {FHD, FHD, HD720},             0, 0, 1, 1, 15000, 0},
  {"duas_menores",       {FHD, HD720, HD720},           0, 0, 1, 0, 30000, 0},
  {"duas_iguais",        {FHD, FHD, FHD},               0, 0, 1, 1, 15000, 0},
  {"ja_recebe_dados",    {FHD, HD720, FHD},             0, 1, 2, 1, 30000, 0},
  {"4k_pesado",          {UHD, HD720, UHD},             1, 0, 2, 1, 60000, 0},
  {"4k_sem_selo",        {UHD, HD720, UHD},             0, 0, 2, 1, 15000, 0},
  {"dv_pesado",          {DV, FHD, DV},                 1, 0, 2, 1, 60000, 0},
  {"corte_diferente",    {FHD, CINEMA, FHD},            0, 0, 1, 1, 15000, 1},
  {"corte_ausente",      {CINEMA, SEM_ROTULO, CINEMA},  0, 0, 1, 1, 15000, 0},
  {"corte_desconhecido", {SEM_ROTULO, SEM_ROTULO, FHD}, 0, 0, 1, 1, 15000, 2},
  {"corte_e_resolucao",  {FHD, CINEMA_HD720, FHD},      0, 0, 2, 1, 15000, 1}
};
_Static_assert(sizeof casos / sizeof casos[0] == 12, "atualize a contagem em troca_fonte.sh");

// Oráculo independente da escolha em streams.c. Na troca preventiva cada
// bit indica uma alternativa permitida. Depois de um erro real todas são
// permitidas e o que muda é a vez: 0 não perde nada conhecido, 1 tem
// qualidade menor, 2 é outro corte. O corte Theatrical sem selo na reserva
// não prova equivalência para reduzir a espera.
enum { A = 1 << 1, B = 1 << 2 };
static const struct { int nivel[2], curtaOriginal, curtaDeclarada; } reservas[] = {
  {{1,0}, 0, B},    // menor_primeiro
  {{0,1}, 0, A},    // igual_primeiro
  {{1,1}, 0, 0},    // duas_menores
  {{0,0}, 0, A|B},  // duas_iguais
  {{1,0}, 0, B},    // ja_recebe_dados
  {{1,0}, 0, B},    // 4k_pesado
  {{1,0}, 0, B},    // 4k_sem_selo
  {{1,0}, B, B},    // dv_pesado: faixa incerta depois do DV declarado
  {{2,0}, 0, B},    // corte_diferente
  {{0,0}, 0, B},    // corte_ausente
  {{0,2}, 0, A},    // corte_desconhecido
  {{2,0}, 0, B}     // corte_e_resolucao
};
_Static_assert(sizeof reservas / sizeof reservas[0] == sizeof casos / sizeof casos[0],
               "falta a expectativa de uma lista");

static void fonte(Stream *s, int i, const char *corte, int altura, int dv,
                  const char *faixa, const char *audio) {
  snprintf(s->url, sizeof s->url, "https://midia.invalid/%d.mp4", i);
  strcpy(s->provedor, "Teste");
  snprintf(s->rotulo, sizeof s->rotulo, "Obra %s%s%s", corte, *faixa ? " " : "", faixa);
  s->fileIdx = -1;
  s->altura = altura;
  s->dolbyVision = dv;
  snprintf(s->audioIdiomas, sizeof s->audioIdiomas, "%s", audio);
}

static void publicar(Stream *s, int nFontes) {
  stream_definir_lista(s, nFontes);
  free(s);
  assert(stream_n() == nFontes && stream_automatico() == 0);
  stream_definir_atual(0);
  geracaoTeste = stream_lista_geracao();
}

static void preparar(const Caso *c, int declarada) {
  Stream *s = calloc(3, sizeof *s);
  assert(s);
  if (declarada) ling_local_audio("pt");
  for (int i = 0; i < 3; i++) {
    int v = c->versao[i];
    fonte(&s[i], i, versoes[v].edicao, versoes[v].altura, versoes[v].dv,
          declarada ? (versoes[v].dv ? "DV" : "SDR") : "", declarada ? "pt" : "");
  }
  publicar(s, 3);
  for (int i = 0; i < 3; i++) {
    const Stream *item = stream_item(i);
    int v = c->versao[i];
    const char *ed = stream_edicao(item);
    assert(!strcmp(ed ? ed : "", versoes[v].edicao));
    assert(item->altura == versoes[v].altura && item->dolbyVision == versoes[v].dv);
    assert(!strcmp(item->audioIdiomas, declarada ? "pt" : ""));
    if (i) assert(stream_outro_corte(stream_item(0), item) == (i == c->outroCorte));
  }
}

static FonteFalhaSessao *abrirAddon(void) {
  FonteFalhaConfig cfg;
  fontefalha_config(&cfg);
  cfg.addons = 1;
  FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, 0);
  char url[NV_MEDIA_URL_MAX];
  int indice, servico;
  assert(s && stream_falha_verificar(s, geracaoTeste, 0, NULL, NULL, &indice, &servico,
                                     url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(indice == 0 && servico == FONTEFALHA_DIRETA && !strcmp(url, stream_item(0)->url));
  assert(total == 1 && tentadas[0] == 0 && sondas == 1);
  return s;
}

static int prever(FonteFalhaSessao *s, int primeiraComum, int compativeis) {
  int sinal;
  if (s) {
    assert(stream_falha_tem_proxima(s, geracaoTeste) == (primeiraComum > 0));
    assert(!stream_falha_proxima_sem_perda(s, geracaoTeste + 1));
    coletando = 1;
    assert(!stream_falha_proxima_sem_perda(s, geracaoTeste));
    coletando = 0;
    sinal = stream_falha_proxima_sem_perda(s, geracaoTeste);
    assert(fontefalha_tentativas(s) == 1 && total == 1);
  } else {
    assert(stream_proxima_vod(0) == primeiraComum);
    sinal = stream_proxima_sem_perda(0);
  }
  assert(sinal == !!compativeis && stream_atual() == 0 && sondas == !!s);
  for (int i = 1; i < stream_n(); i++) {
    assert(stream_troca_sem_perda(geracaoTeste, 0, i) == !!(compativeis & (1 << i)));
    assert(!stream_troca_sem_perda(geracaoTeste + 1, 0, i));
    assert(!stream_troca_sem_perda(geracaoTeste, 1, i));
  }
  return sinal;
}

static unsigned prazoAbertura(const Caso *c, int sinal) {
  InicioAbertura g = {.pesado = c->pesado, .dadoChegando = c->chegando,
                      .proximaSemPerda = c->sinal1571};
  assert(inicio_abre_prazo_ms(&g) == c->prazo1571);
  g.proximaSemPerda = sinal;
  unsigned prazo = inicio_abre_prazo_ms(&g);
  assert(prazo == (c->pesado ? 60000u : c->chegando || !sinal ? 30000u : 15000u));
  g.desdeMs = 15001;
  assert(inicio_abre_vencida(&g) == (prazo == 15000));
  g.desdeMs = prazo;
  assert(!inicio_abre_vencida(&g));
  g.desdeMs++;
  assert(inicio_abre_vencida(&g));
  g.quadro = 1;
  assert(!inicio_abre_vencida(&g));
  g.quadro = 0;
  g.tocou = 1;
  assert(!inicio_abre_vencida(&g));
  return prazo;
}

// Cada pedido tem orçamento para duas sondas. Também verificamos os índices
// que não podiam ser consultados, inclusive quando todas as opções falharam.
static int verificar(FonteFalhaSessao *s, int curta, int falha, int primeira, int esperada, int nivel) {
  int destino = -1, consultas = (primeira >= 0) + (falha && esperada >= 0);
  sondas = 0;
  falhasAte = falha;
  if (s) {
    char url[NV_MEDIA_URL_MAX];
    int servico;
    int r = stream_falha_verificar_pedido(s, geracaoTeste, -1, NULL, NULL,
                                          &destino, &servico, url, sizeof url, curta ? 0 : -1);
    assert(r == (esperada < 0 ? FONTEFALHA_FIM : FONTEFALHA_PROXIMA));
    assert(destino == esperada && servico == FONTEFALHA_DIRETA);
    assert(destino < 0 ? !url[0] : !strcmp(url, stream_item(destino)->url));
    assert(total == 1 + consultas && fontefalha_tentativas(s) == total);
    if (consultas) assert(tentadas[1] == primeira);
    if (destino >= 0) assert(tentadas[total - 1] == destino);
  } else {
    int conferidas;
    stream_vod_falhou(0);
    destino = stream_verificar_proxima_vod_pedido(0, 2, &conferidas, nv_perfil_sessao_ler(),
                                                  geracaoTeste, curta, NULL, NULL);
    assert(conferidas == consultas && destino == esperada);
  }
  assert(sondas == consultas && stream_lista_geracao() == geracaoTeste && stream_atual() == 0);
  for (int i = 1; i < stream_n(); i++) {
    if (i == destino) assert(stream_item(i)->conferencia == FA_OK);
    else if (falha && i == primeira) assert(stream_item(i)->conferencia == FA_RUIM);
    else {
      assert(stream_item(i)->conferencia == FA_NADA);
      assert(!stream_automatico_excluida(i) && stream_vod_falhou_ha(i) < 0);
    }
  }
  if (destino >= 0) {
    const Stream *a = stream_item(0), *b = stream_item(destino);
    if (!nivel) {
      assert((!curta && !b->altura) || b->altura >= a->altura);
      assert(b->dolbyVision >= a->dolbyVision);
    }
    if (nivel < 2) assert(!stream_outro_corte(a, b));
    if (curta) assert(!nivel && stream_troca_sem_perda(geracaoTeste, 0, destino));
  }
  return destino;
}

// Distinguir fila esgotada de uma reserva incerta que ficou para depois.
// Simula um erro real posterior no mesmo estado, sem limpar as tentativas,
// a falha da primeira sonda, a lista ou a sessão. A UI não é exercitada aqui.
static int verificarDepois(FonteFalhaSessao *s, int esperada) {
  int destino = -1, tem = esperada >= 0;
  assert(sondas == 1 && falhasAte == 1);
  if (s) {
    char url[NV_MEDIA_URL_MAX];
    int servico;
    assert(!stream_falha_proxima_sem_perda(s, geracaoTeste));
    assert(stream_falha_tem_proxima(s, geracaoTeste) == tem);
    assert(fontefalha_tentativas(s) == 2 && total == 2);
    int r = stream_falha_verificar(s, geracaoTeste, -1, NULL, NULL, &destino,
                                  &servico, url, sizeof url);
    assert(r == (tem ? FONTEFALHA_PROXIMA : FONTEFALHA_FIM));
    assert(total == 2 + tem && fontefalha_tentativas(s) == total);
    if (tem) {
      assert(servico == FONTEFALHA_DIRETA && tentadas[2] == esperada);
      assert(!strcmp(url, stream_item(esperada)->url));
    }
  } else {
    int conferidas;
    assert(!stream_proxima_sem_perda(0) && stream_proxima_vod(0) == esperada);
    destino = stream_verificar_proxima_vod(0, 1, &conferidas);
    assert(conferidas == tem);
  }
  assert(destino == esperada && sondas == 1 + tem);
  assert(stream_atual() == 0 && stream_lista_geracao() == geracaoTeste);
  if (tem) assert(stream_item(destino)->conferencia == FA_OK);
  return destino;
}

static void executarCaso(int id) {
  int declarada = id >= 48, k = id % 48 / 4, politica = id / 2 % 2, falha = id % 2;
  const Caso *c = &casos[k];
  preparar(c, declarada);
  FonteFalhaSessao *s = politica ? abrirAddon() : NULL;
  int na = reservas[k].nivel[0], nb = reservas[k].nivel[1];
  int alternativas = declarada ? reservas[k].curtaDeclarada : reservas[k].curtaOriginal;
  // A vez após erro real. No empate de nível vale a ordem da rota.
  int vez = na < nb ? 1 : nb < na ? 2 : politica ? c->primeiraAddon : 1;
  int sinal = prever(s, vez, alternativas);
  unsigned prazo = prazoAbertura(c, sinal);
  int curta = prazo == 15000;
  int fila = curta ? alternativas : A|B;
  int prioridade = curta && politica ? c->primeiraAddon : curta ? 1 : vez;
  int primeira = !fila ? -1 : fila & (1 << prioridade) ? prioridade : 3 - prioridade;
  int esperada = !falha ? primeira : fila == (A|B) ? 3 - primeira : -1;
  int nivel = esperada > 0 ? reservas[k].nivel[esperada - 1] : 0;
  int destino = verificar(s, curta, falha, primeira, esperada, nivel);
  int perda = -1;
  if (destino >= 0) {
    int v = c->versao[destino];
    const Stream *b = stream_item(destino);
    assert(b->altura == versoes[v].altura && b->dolbyVision == versoes[v].dv);
    assert((destino == c->outroCorte) == (nivel == 2));
    const Stream *a = stream_item(0);
    perda = b->altura < a->altura || b->dolbyVision < a->dolbyVision;
    // A troca preventiva nunca perde. Após erro só depois de esgotar as iguais.
    assert(!perda || nivel);
    if (nivel) assert(!curta && (falha || reservas[k].nivel[2 - esperada] >= nivel));
  }
  int consultas = sondas, depois = -2;
  if (curta && destino < 0) {
    // Falhou a única equivalente. O erro real posterior ainda tem a outra.
    assert(alternativas == A || alternativas == B);
    depois = verificarDepois(s, alternativas == A ? 2 : 1);
  }
  fontefalha_sessao_liberar(s);
  // Sem destino não é reprodução bem-sucedida. O campo de perda usa -1.
  // Última coluna: -2 sem reconsulta, -1 sem reserva, ou o índice recuperado.
  printf("CASO %d %s %s %d %u %d %s %d %d %d %d %d\n", id, c->nome,
         politica ? "addons" : "vod", falha, prazo, perda,
         declarada ? "declarada" : "original", sinal, primeira, consultas, destino, depois);
}

// Fonte A em reprodução, B compatível falha, C tem uma lacuna ou uma
// incompatibilidade, D confirma todos os requisitos. A ordem explícita do
// add-on força a passagem por C, mesmo se a altura desconhecida tirar pontos.
enum { ALTURA, FAIXA, IDIOMA, CORTE, HDR_AUSENTE, HDR_SDR, PT_EN, DV_AUSENTE };
static const char *const nomesFila[] = {
  "altura_incerta", "faixa_incerta", "pt_incerto", "corte_incerto",
  "hdr_sem_selo", "hdr_para_sdr", "pt_para_en", "dv_sem_selo"
};
static void executarFila(int id) {
  int k = (id - 96) / 4, politica = id / 2 % 2, curta = id % 2;
  int hdr = k == ALTURA || k == IDIOMA || k == HDR_AUSENTE || k == HDR_SDR;
  int dv = k == DV_AUSENTE;
  const char *visual = dv ? "DV" : hdr ? "HDR" : "SDR";
  Stream *l = calloc(4, sizeof *l);
  assert(l);
  ling_local_audio("pt");
  for (int i = 0; i < 4; i++) {
    const char *faixa = visual, *audio = "pt", *corte = "Theatrical";
    int altura = 1080;
    if (i == 2) {
      if (k == ALTURA) altura = 0;
      if (k == FAIXA || k == HDR_AUSENTE || k == DV_AUSENTE) faixa = "";
      if (k == HDR_SDR) faixa = "SDR";
      if (k == IDIOMA || k == PT_EN) {
        audio = k == PT_EN ? "en" : "";
        strcpy(l[i].legendaIdiomas, "pt");  // Legenda não comprova áudio.
      }
      if (k == CORTE) corte = "";
    }
    fonte(&l[i], i, corte, altura, dv && i != 2, faixa, audio);
    l[i].addonOrdem = i;
  }
  publicar(l, 4);
  FonteFalhaSessao *s = politica ? abrirAddon() : NULL;
  int podeRecuperarC = k == ALTURA || k == FAIXA || k == IDIOMA || k == CORTE;
  int compativeis = (1 << 1) | (1 << 3);
  assert(prever(s, 1, compativeis));
  // Um erro real continua podendo usar a alternativa incerta, sem que a
  // antecipação consuma nela a segunda e última sonda.
  int destino = verificar(s, curta, 1, 1, !curta && podeRecuperarC ? 2 : 3, 0);
  fontefalha_sessao_liberar(s);
  assert(sondas == 2);
  printf("FILA %d %s %s %s %d %d %d\n", id, nomesFila[k], politica ? "addons" : "vod",
         curta ? "curta" : "erro", sondas, destino, stream_item(2)->conferencia);
}

// Mesmos índices e quantidade em outra geração, índices fora da lista e
// altura ausente não autorizam a troca. A sonda antiga nem chega à rede.
static void recusarListaAntiga(void) {
  preparar(&casos[0], 1);
  unsigned antiga = geracaoTeste;
  assert(stream_troca_sem_perda(antiga, 0, 0) && stream_troca_sem_perda(antiga, 0, 1) == 0);
  assert(!stream_troca_sem_perda(antiga, -1, 2) && !stream_troca_sem_perda(antiga, 3, 2));
  assert(!stream_troca_sem_perda(antiga, 0, -1) && !stream_troca_sem_perda(antiga, 0, 3));
  int segura = stream_troca_sem_perda(antiga, 0, 2);
  assert(segura);
  preparar(&casos[0], 1);
  assert(stream_lista_geracao() != antiga);
  assert(!stream_troca_sem_perda(antiga, 0, 0) && !stream_troca_sem_perda(antiga, 0, 2));
  assert(stream_troca_sem_perda(stream_lista_geracao(), 0, 2) == segura);
  int conferidas = -1, antes = sondas;
  assert(stream_verificar_proxima_vod_sessao(0, 2, &conferidas, nv_perfil_sessao_ler(), antiga) == -1);
  assert(!conferidas && sondas == antes);

  // Altura ausente não comprova equivalência, nem se faltar nos dois lados.
  Stream *v = calloc(3, sizeof *v);
  assert(v);
  for (int i = 0; i < 3; i++) fonte(&v[i], i, "Theatrical", i == 2 ? 1080 : 0, 0, "SDR", "pt");
  stream_definir_lista(v, 3);
  free(v);
  unsigned nova = stream_lista_geracao();
  stream_definir_atual(0);
  assert(!stream_troca_sem_perda(nova, 0, 1) && !stream_troca_sem_perda(nova, 0, 2));
  stream_definir_atual(2);
  assert(!stream_troca_sem_perda(nova, 2, 0));
}

// Nomes de montagem em português e espanhol, com espaço, ponto, traço e
// sublinhado. A frase solta não vira corte.
static void verificarNomesDeCorte(void) {
  static const struct { const char *frase, *nome; } n[] = {
    {"Versão do Diretor", "Director's Cut"}, {"VERSÃO DO DIRETOR", "Director's Cut"},
    {"Versao do Diretor", "Director's Cut"}, {"Corte do Diretor", "Director's Cut"},
    {"Montagem do Diretor", "Director's Cut"}, {"Versión del Director", "Director's Cut"},
    {"VERSIÓN DEL DIRECTOR", "Director's Cut"}, {"Version del Director", "Director's Cut"},
    {"Corte del Director", "Director's Cut"}, {"Montaje del Director", "Director's Cut"},
    {"Extendida", "Extended"}, {"Extendido", "Extended"}, {"Versión sin Cortes", "Uncut"},
    {"VERSIÓN SIN CORTES", "Uncut"}, {"Version sin Cortes", "Uncut"}, {"Sin Censura", "Uncut"},
    {"Versão do Realizador", "Director's Cut"}, {"VERSÃO DO REALIZADOR", "Director's Cut"},
    {"Versao do Realizador", "Director's Cut"}, {"Montagem do Realizador", "Director's Cut"},
    {"Sem Censura", "Uncut"}, {"Versão de Cinema", "Theatrical"},
    {"VERSÃO DE CINEMA", "Theatrical"}, {"Versao de Cinema", "Theatrical"},
    // Com selo junto vale o corte, como em "IMAX Director's Cut".
    {"IMAX Versão do Diretor", "Director's Cut"}, {"Remastered Extendida", "Extended"},
    {"IMAX Sem Censura", "Uncut"}, {"IMAX Remastered", "IMAX"},
    {"comentários do diretor", ""}, {"comentarios del director", ""},
    {"Reproducción sin cortes", ""}, {"Versão dublada", ""}, {"corte sem diretor", ""}
  };
  static const char sep[] = " ._-";
  for (size_t k = 0; k < sizeof n / sizeof n[0]; k++)
    for (int j = 0; sep[j]; j++) {
      Stream s = {0};
      snprintf(s.arquivo, sizeof s.arquivo, "Obra.%s.1080p.mkv", n[k].frase);
      for (char *p = s.arquivo; *p; p++) if (*p == ' ') *p = sep[j];
      const char *ed = stream_edicao(&s);
      if (strcmp(ed ? ed : "", n[k].nome)) {
        fprintf(stderr, "corte de '%s': '%s', esperado '%s'\n", s.arquivo, ed ? ed : "", n[k].nome);
        abort();
      }
    }
  // Contra fonte sem etiqueta: nada de troca antecipada, e após o erro ela
  // fica por último (outro corte).
  Stream *l = calloc(3, sizeof *l);
  assert(l);
  ling_local_audio("pt");
  fonte(&l[0], 0, "Versão do Diretor", 1080, 0, "SDR", "pt");
  fonte(&l[1], 1, "", 1080, 0, "SDR", "pt");
  fonte(&l[2], 2, "Corte do Diretor", 720, 0, "SDR", "pt");
  publicar(l, 3);
  assert(stream_outro_corte(stream_item(0), stream_item(1)));
  assert(!stream_troca_sem_perda(geracaoTeste, 0, 1));
  assert(stream_proxima_vod(0) == 2);
  ling_local_audio("");
}

// Duas bibliotecas pessoais, nos campos que descreverMidia (plex.c) e
// descreverFonte (jellyfin.c) preenchem: sem idioma de áudio e sem "SDR".
static void fontePlex(Stream *s, int i, const char *edicao, const char *hdr) {
  snprintf(s->url, sizeof s->url, "https://plex.invalid/%d.mkv", i);
  strcpy(s->provedor, "Plex");
  strcpy(s->bingeGroup, "plex|DirectPlay");
  strcpy(s->rotulo, "1080p · Direct play");
  snprintf(s->descricao, sizeof s->descricao, "%s · v1\nHEVC%s%s · EAC3 5.1 · mkv",
           *edicao ? edicao : "Plex", *hdr ? " · " : "", hdr);
  snprintf(s->arquivo, sizeof s->arquivo, "/filmes/obra-%d.mkv", i);
  s->fileIdx = -1;
  s->altura = 1080;
}
static void fonteJellyfin(Stream *s, int i, const char *versao, const char *hdr) {
  snprintf(s->url, sizeof s->url, "https://jellyfin.invalid/%d.mkv", i);
  strcpy(s->provedor, "Sala");
  strcpy(s->bingeGroup, "jellyfin|DirectPlay");
  strcpy(s->rotulo, "1080p · Direct play");
  snprintf(s->descricao, sizeof s->descricao, "%s\nHEVC%s%s · EAC3 5.1 · MKV",
           *versao ? versao : "Obra", *hdr ? " · " : "", hdr);
  snprintf(s->arquivo, sizeof s->arquivo, "obra-%d.mkv", i);
  s->fileIdx = -1;
  s->altura = 1080;
}
static void verificarDuasBibliotecas(void) {
  // Plex tocando. Jellyfin oferece primeiro a candidata B e depois a C.
  static const struct { const char *a, *b, *c; int vez, compativeis; } casos[] = {
    {"Extended", "Extended", "Theatrical", 1, 1 << 1},
    {"Extended", "Theatrical", "Extended", 2, 1 << 2},
    {"Extended", "", "Extended", 2, 1 << 2},
    {"Versão do Diretor", "", "Director's Cut", 2, 1 << 2},
    {"", "Extended", "", 2, 1 << 2}
  };
  static const char *const hdr[] = {"HDR10", ""};
  for (int pref = 0; pref <= 1; pref++)
    for (int h = 0; h < 2; h++)
      for (size_t k = 0; k < sizeof casos / sizeof casos[0]; k++) {
        ling_local_audio(pref ? "pt" : "*");
        Stream *l = calloc(3, sizeof *l);
        assert(l);
        fontePlex(&l[0], 0, casos[k].a, hdr[h]);
        fonteJellyfin(&l[1], 1, casos[k].b, hdr[h]);
        fonteJellyfin(&l[2], 2, casos[k].c, hdr[h]);
        stream_definir_lista(l, 3);
        free(l);
        stream_definir_atual(0);
        assert(stream_proxima_vod(0) == casos[k].vez);
        // Sem idioma ou faixa declarados não há evidência para antecipar.
        int ok = !pref && *hdr[h] ? casos[k].compativeis : 0;
        for (int i = 1; i < 3; i++)
          assert(stream_troca_sem_perda(stream_lista_geracao(), 0, i) == !!(ok & (1 << i)));
        assert(stream_proxima_sem_perda(0) == !!ok);
        // Com o filme andando a da mesma montagem serve.
        assert(stream_proxima_mesma(0));
      }
  // Só resta outra montagem: não troca o que toca; após erro ela serve.
  ling_local_audio("*");
  Stream *u = calloc(2, sizeof *u);
  assert(u);
  fontePlex(&u[0], 0, "Extended", "");
  fonteJellyfin(&u[1], 1, "", "");
  stream_definir_lista(u, 2);
  free(u);
  stream_definir_atual(0);
  assert(!stream_proxima_mesma(0) && stream_proxima_vod(0) == 1);
  // Rede lenta: a primeira candidata nao mantem (altura incerta), a terceira sim.
  ling_local_audio("*");
  u = calloc(3, sizeof *u);
  assert(u);
  for (int i = 0; i < 3; i++) fontePlex(&u[i], i, "", "");
  u[1].altura = 0;
  strcpy(u[1].rotulo, "Direct play");
  // Direct stream pontua abaixo: a de altura incerta vem antes dela na fila.
  strcpy(u[2].bingeGroup, "plex|DirectStream");
  stream_definir_lista(u, 3);
  free(u);
  stream_definir_atual(0);
  assert(stream_proxima_mesma(0));
  {
    FonteFalhaConfig cfg = {0};
    fontefalha_config(&cfg);
    cfg.addons = 1;
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, 0);
    char url[NV_MEDIA_URL_MAX];
    int indice, servico;
    // A que toca ja conta como tentada; a previa e o worker escolhem a terceira.
    geracaoTeste = stream_lista_geracao();
    total = sondas = 0;
    assert(s && stream_falha_verificar(s, stream_lista_geracao(), 0, NULL, NULL, &indice, &servico,
                                       url, sizeof url) == FONTEFALHA_PROXIMA && indice == 0);
    assert(stream_falha_proxima_mesma(s, stream_lista_geracao()));
    assert(stream_falha_verificar_pedido(s, stream_lista_geracao(), -1, NULL, NULL, &indice, &servico,
                                         url, sizeof url, -2) == FONTEFALHA_PROXIMA && indice == 2);
    fontefalha_sessao_liberar(s);
    total = sondas = 0;
  }
  // Ja desceu de 4K para 1080p, os dois HDR: a que mantem a que toca vem antes
  // de uma 4K sem faixa declarada, que nao serve com o filme andando.
  u = calloc(4, sizeof *u);
  assert(u);
  for (int i = 0; i < 4; i++) {
    fontePlex(&u[i], i, "", i == 2 ? "" : "HDR10");
    if (i == 0 || i == 2) { u[i].altura = 2160; strcpy(u[i].rotulo, "4K · Direct play"); }
  }
  stream_definir_lista(u, 4);
  free(u);
  stream_definir_atual(0);
  stream_automatico_excluir(0);
  stream_definir_atual_automatico(1);
  assert(stream_proxima_vod(1) == 2);
  assert(stream_proxima_mesma(1));
  ling_local_audio("");
}

int main(int argc, char **argv) {
  alarm(15);
  char *fim;
  assert(argc == 2);
  long id = strtol(argv[1], &fim, 10);
  assert(fim != argv[1] && !*fim && id >= 0 &&
         id < 96 + (long)(4 * sizeof nomesFila / sizeof nomesFila[0]));
  if (id == 0) {
    recusarListaAntiga();
    verificarNomesDeCorte();
    verificarDuasBibliotecas();
  }
  if (id < 96) executarCaso((int)id);
  else executarFila((int)id);
  stream_definir_lista(NULL, 0);
  free(disco);
  return 0;
}
