// Caracterização da troca automática de VOD. Cada execução parte de uma lista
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

// Só URLs diretas, sem busca pendente nem resolvedor externo.
AddEstado addons_estado(void) { return ADD_PRONTO; }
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
  int pesado, chegando, primeiraAddon, sinal;
  unsigned prazo;
  int outroCorte; // 1 ou 2 para a alternativa divergente no comparador de áudio, 0 se nenhuma.
} Caso;
static const Caso casos[] = {
  // Nestas listas, o VOD comum verifica A antes de B. A política por add-on pode inverter.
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

static void preparar(const Caso *c) {
  Stream *s = calloc(3, sizeof *s);
  assert(s);
  for (int i = 0; i < 3; i++) {
    int v = c->versao[i];
    snprintf(s[i].url, sizeof s[i].url, "https://midia.invalid/%d.mp4", i);
    strcpy(s[i].provedor, "Teste");
    snprintf(s[i].rotulo, sizeof s[i].rotulo, "Obra %s", versoes[v].edicao);
    s[i].fileIdx = -1;
    s[i].altura = versoes[v].altura;
    s[i].dolbyVision = versoes[v].dv;
  }
  stream_definir_lista(s, 3);
  free(s);
  assert(stream_n() == 3 && stream_automatico() == 0);
  stream_definir_atual(0);
  geracaoTeste = stream_lista_geracao();
  for (int i = 0; i < 3; i++) {
    const Stream *item = stream_item(i);
    int v = c->versao[i];
    const char *ed = stream_edicao(item);
    assert(!strcmp(ed ? ed : "", versoes[v].edicao));
    assert(item->altura == versoes[v].altura && item->dolbyVision == versoes[v].dv);
    // Sem rótulo, o comparador de áudio assume cinema. Não prova a edição.
    if (i) assert(stream_outro_corte(stream_item(0), item) == (i == c->outroCorte));
  }
}

static unsigned prazoAbertura(const Caso *c) {
  InicioAbertura g = {.pesado = c->pesado, .dadoChegando = c->chegando,
                      .proximaSemPerda = stream_proxima_sem_perda(0)};
  assert(g.proximaSemPerda == c->sinal);
  unsigned prazo = inicio_abre_prazo_ms(&g);
  assert(prazo == c->prazo);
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

static int verificarAddon(FonteFalhaSessao *sessao, int escolhida) {
  char url[NV_MEDIA_URL_MAX];
  int indice, servico;
  assert(stream_falha_verificar(sessao, geracaoTeste, escolhida, NULL, NULL,
                               &indice, &servico, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(servico == FONTEFALHA_DIRETA && indice >= 0 && indice < 3);
  assert(!strcmp(url, stream_item(indice)->url));
  return indice;
}

int main(int argc, char **argv) {
  alarm(15);
  char *fim;
  assert(argc == 2);
  long id = strtol(argv[1], &fim, 10);
  assert(fim != argv[1] && !*fim && id >= 0 && id < (long)(4 * sizeof casos / sizeof casos[0]));
  const Caso *c = &casos[id / 4];
  int politica = (id / 2) % 2, falha = id % 2;
  int primeira = politica ? c->primeiraAddon : 1;
  int esperada = falha ? 3 - primeira : primeira;  // A e B têm índices 1 e 2.
  preparar(c);

  FonteFalhaSessao *sessao = NULL;
  if (politica) {
    FonteFalhaConfig cfg;
    fontefalha_config(&cfg);
    cfg.addons = 1;
    sessao = fontefalha_sessao_nova(&cfg, 0, 0);
    assert(sessao && verificarAddon(sessao, 0) == 0);
    assert(stream_falha_tem_proxima(sessao, geracaoTeste));
    assert(total == 1 && tentadas[0] == 0 && sondas == 1);
  }
  unsigned prazo = prazoAbertura(c);
  assert(sondas == politica && stream_atual() == 0);
  // Com a fonte inicial indisponível, a fila normal continua sendo o controle
  // mesmo nos cenários em que o relógio ainda não venceu aos 15.001 ms.
  int destino;
  sondas = 0;
  falhasAte = falha;
  if (politica) {
    assert(fontefalha_tentativas(sessao) == 1);
    destino = verificarAddon(sessao, -1);
    assert(total == 2 + falha && fontefalha_tentativas(sessao) == total);
    assert(tentadas[1] == primeira && tentadas[total - 1] == destino);
    fontefalha_sessao_liberar(sessao);
  } else {
    int conferidas;
    stream_vod_falhou(0);
    assert(stream_proxima_vod(0) == primeira);
    destino = stream_verificar_proxima_vod(0, 2, &conferidas);
    assert(conferidas == 1 + falha);
  }
  assert(sondas == 1 + falha && destino == esperada);
  assert(stream_lista_geracao() == geracaoTeste && stream_atual() == 0);
  if (falha) assert(stream_item(primeira)->conferencia == FA_RUIM);
  const Stream *a = stream_item(0), *b = stream_item(destino);
  assert(b->conferencia == FA_OK);
  assert(a->altura == versoes[c->versao[0]].altura && a->dolbyVision == versoes[c->versao[0]].dv);
  assert(b->altura == versoes[c->versao[esperada]].altura && b->dolbyVision == versoes[c->versao[esperada]].dv);
  assert(stream_outro_corte(a, b) == (destino == c->outroCorte));
  int perda = b->altura < a->altura || b->dolbyVision < a->dolbyVision;
  printf("CASO %ld %s %s %d %u %d\n", id, c->nome, politica ? "addons" : "vod", falha, prazo, perda);
  stream_definir_lista(NULL, 0);
  free(disco);
  return 0;
}
