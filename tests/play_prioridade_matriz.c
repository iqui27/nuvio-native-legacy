// O mesmo arquivo produz duas unidades. Compartilhamos os dublês de
// rede, relógio, perfil e regras do worker. O app, a publicação de lotes,
// a fila, a classificação, a verificação e os limites são do produto.
#ifdef NDEBUG
#error "A matriz requer assert"
#endif
#ifdef MATRIZ_WORKER
#define main mainFontefalhaWorker
#include "fontefalha_worker.c"
#undef main

void matrizAjustar(int uso, int primeira, int grupoA, int teto, unsigned mascara) {
  resetar();
  ordemUsoTeste = uso;
  preferirBTeste = 1; // na ordem estrita B vem antes de A e C, que empatam
  primeiraTeste = primeira;
  grupoATeste = grupoA;
  qualidadeTeste = teto ? "1080p" : "Automatica";
  disponiveis = mascara;
  estadoAddons = ADD_BUSCANDO;
}
void matrizCompletar(void) { estadoAddons = ADD_PRONTO; }
void matrizOutroPerfil(void) { perfilTeste++; }
int matrizSondas(void) { return nPedidos + nHttp; }
void matrizFalhar(int sim) { errar = sim; }

#else
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include <assert.h>

void matrizAjustar(int uso, int primeira, int grupoA, int teto, unsigned mascara);
void matrizCompletar(void);
void matrizOutroPerfil(void);
int matrizSondas(void);
void matrizFalhar(int sim);

static const char alvoMatriz[] = "tt1234567:1:1";
static const char baseMatriz[] = "tt1234567";
static AddonAba abasMatriz[3];
static unsigned revisaoAbas;
static int memoriaMatriz, extraMatriz, mudarPerfil;
void audioext_alvo(const char *alvo) { (void)alvo; }
const char *i18n(const char *s) { return s; }
const char *player_id_canal(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
int ajustes_fonte_prazo_ms(void) { return 5000; }
int servidores_casamento_ativo(void) { return 0; }
int perfis_ativo(void) {
  if (mudarPerfil) matrizOutroPerfil();
  return (int)perfis_sessao_geracao();
}
const FontePref *fontepref_memoria(const char *base) {
  static FontePref fp;
  assert(!strcmp(base, baseMatriz));
  return memoriaMatriz ? &fp : NULL;
}
int addons_origem_extra_ativa(void) { return extraMatriz; }
unsigned addons_parcial_rev(void) { return revisaoAbas; }
int addons_parcial_abas(AddonAba *dst, int max) {
  assert(max >= 3);
  memcpy(dst, abasMatriz, sizeof abasMatriz);
  return 3;
}
void addons_drenar(void) {}

static void iniciarAbas(void) {
  const char *chaves[3];
  for (int i = 0; i < 3; i++) {
    AddonAba *a = &abasMatriz[i];
    snprintf(a->nome, sizeof a->nome, "Addon %c", 'A' + i);
    fontefalha_addon_chave(a->nome, a->chave, sizeof a->chave);
    a->ordem = i;
    chaves[i] = a->chave;
  }
  fontefalha_addons_registrar(chaves, 3);
}

enum { NORMAL, SEGUNDO_GRUPO, EXCLUIDA, ABAIXO, TETO_1080, CACHE_PENDENTE, DUPLA, N_CENARIOS };
static void publicarLote(int i, int nativo, int altura, int cenario) {
  AddonAba *a = &abasMatriz[i];
  Stream f = {0};
  strcpy(f.provedor, a->nome);
  strcpy(f.addonChave, a->chave);
  f.addonOrdem = i;
  f.altura = altura;
  snprintf(f.rotulo, sizeof f.rotulo, "%dp %s", altura, i ? "BluRay" : "WEB-DL");
  if (nativo) {
    snprintf(f.infoHash, sizeof f.infoHash, "%040d", i + 1);
    f.emCache = i != 0 || cenario != CACHE_PENDENTE;
  } else snprintf(f.url, sizeof f.url, "https://midia.invalid/%d.mp4", i);
  // Duas fontes empatadas no mesmo add-on. Mesmo hash, arquivos distintos.
  int antes = stream_n(), qtd = i == 0 && cenario == DUPLA ? 2 : 1;
  Stream lote[2] = {f, f};
  if (qtd == 2) {
    if (nativo) lote[1].fileIdx = 1;
    else strcpy(lote[1].url, "https://midia.invalid/outra.mp4");
  }
  stream_lista_acrescentar(lote, qtd, i);
  assert(stream_n() == antes + qtd);
  a->estado = ADDON_ABA_PRONTO;
  revisaoAbas++;
}

static void limparLista(void) {
  stream_definir_alvo(alvoMatriz);
  stream_definir_lista(NULL, 0);
  for (int i = 0; i < 3; i++) abasMatriz[i].estado = ADDON_ABA_BUSCANDO;
  revisaoAbas++;
}

typedef struct {
  int indice, servico;
  char url[NV_MEDIA_URL_MAX];
} Escolha;

static Escolha conferir(void) {
  Escolha e;
  FonteFalhaSessao *s = fontefalha_sessao_clonar(fonteFalha);
  int antes = matrizSondas();
  assert(s && !fontefalha_tentativas(s));
  assert(stream_falha_verificar(s, fonteFalhaLista, -1, NULL, NULL, &e.indice,
                               &e.servico, e.url, sizeof e.url) == FONTEFALHA_PROXIMA);
  assert(e.indice >= 0 && e.url[0]);
  assert(matrizSondas() == antes + 1 && fontefalha_tentativas(s) == 1);
  fontefalha_sessao_liberar(s);
  return e;
}

// B pode ser o primeiro na recuperação mesmo instalado depois de A.
// O serviço primário é movido no próprio perfil, sem alterar a lista.
typedef struct {
  const char *nome;
  int provedores, addons, bPrimeiro, servico, limite;
  unsigned mascara;
} Politica;
static const Politica politicas[] = {
  {"addons",     0, 1, 0, 0,  3,  3},
  {"provedores", 1, 0, 0, 0,  1,  3},
  {"ambos",      1, 1, 0, 0,  1,  3},
  {"invertida",  1, 1, 1, 1, 10, 15},
  {"terceiro",   1, 1, 1, 0,  3,  4},
  {"quarto",     1, 1, 0, 0,  1,  8}
};
static void configurar(const Politica *p) {
  assert(fontefalha_definir_provedores(p->provedores));
  assert(fontefalha_definir_addons(p->addons));
  const char *chave = abasMatriz[p->bPrimeiro].chave;
  if (fontefalha_addon_posicao(chave) != 0) assert(fontefalha_addon_mover(chave, -1));
  if (fontefalha_provedor_posicao(p->servico) != 0)
    assert(fontefalha_provedor_mover(p->servico, -1));
  for (int i = 0; i < 4; i++) assert(fontefalha_provedor_definir_limite(i, p->limite));
  for (int i = 0; i < 3; i++) assert(fontefalha_addon_definir_limite(abasMatriz[i].chave, p->limite));
}

static const int ordens[][3] = {
  {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
};
typedef struct { int casos, prontas, nativas, urls; } Contagem;

static void publicar(const int *ordem, int total, int nativas, int cenario) {
  limparLista();
  for (int j = 0; j < total; j++) {
    int i = ordem[j];
    int altura = (i == 0 && cenario == ABAIXO) || (i != 2 && cenario == TETO_1080) ? 1080 : 2160;
    publicarLote(i, nativas & (1 << i), altura, cenario);
  }
}

// Um prefixo por execução. A referência é uma coleta independente, inclusive
// das marcas de conferência da primeira sonda. A ordem e os lotes são iguais.
static void comparar(const Politica *p, int chegada, int total, int nativas, int cenario,
                     int uso, int primeira, Contagem *q) {
  q->casos++;
  int grupoA = cenario == EXCLUIDA ? -1 : cenario == SEGUNDO_GRUPO;
  matrizAjustar(uso, primeira, grupoA, cenario == TETO_1080, p->mascara);
  publicar(ordens[chegada], total, nativas, cenario);
  FonteFalhaSessao *direta = previaFalhaParcial(alvoMatriz, baseMatriz, 0);
  assert(!previaFalhaParcial(alvoMatriz, baseMatriz, 1));
  assert(!!preparoRota.tem == !!direta);
  FonteFalhaSessao *ficha = previaFalhaParcial(alvoMatriz, baseMatriz, 0);
  assert(!!ficha == !!direta && !preparoRota.tem && !matrizSondas());
  if (!direta) return;
  assert(!strcmp(autoMotivo, "preparo_revalidado"));
  assert(fontefalha_lista_parcial(direta) && fontefalha_lista_parcial(ficha));
  assert(adotarPoliticaFonte(direta, -1));
  Escolha a = conferir();
  assert(adotarPoliticaFonte(ficha, -1));
  Escolha b = conferir();
  assert(a.indice == b.indice && a.servico == b.servico && !strcmp(a.url, b.url));
  const Stream *s = stream_item(a.indice);
  assert(s && s->altura == (cenario == TETO_1080 ? 1080 : 2160));
  assert(stream_grupo_regra(a.indice) == 0);
  int addon = s->addonOrdem, hash = !!s->infoHash[0];
  assert(addon >= 0 && addon < 3 && hash == !!(nativas & (1 << addon)));
  assert((p->provedores && hash) ? (a.servico >= 0 && a.servico < 4 &&
          (p->mascara & (1u << a.servico))) : a.servico == FONTEFALHA_DIRETA);
  if (hash) q->nativas++; else q->urls++;
  assert(!politicaPodeRetomar());

  publicar(ordens[chegada], 3, nativas, cenario);
  matrizCompletar();
  assert(iniciarPoliticaFonte(-1, 0) && !fontefalha_lista_parcial(fonteFalha));
  Escolha completa = conferir();
  if (a.indice != completa.indice || a.servico != completa.servico ||
      addon != stream_item(completa.indice)->addonOrdem || strcmp(a.url, completa.url)) {
    fprintf(stderr, "PRIO divergencia %s chegada %d prefixo %d nativas %d cenario %d uso %d primeira %d parcial %d %d completa %d %d\n",
            p->nome, chegada, total, nativas, cenario, uso, primeira,
            addon, a.servico, stream_item(completa.indice)->addonOrdem, completa.servico);
    abort();
  }
  q->prontas++;
}

static void matriz(void) {
  Contagem total = {0};
  for (unsigned j = 0; j < sizeof politicas / sizeof *politicas; j++) {
    const Politica *p = &politicas[j];
    configurar(p);
    Contagem q = {0};
    for (int chegada = 0; chegada < 6; chegada++)
      for (int k = 1; k <= 2; k++)
        for (int h = 0; h < 8; h++)
          for (int c = 0; c < N_CENARIOS; c++)
            for (int uso = 0; uso <= 2; uso++)
              for (int primeira = 0; primeira < 2; primeira++)
                comparar(p, chegada, k, h, c, uso, primeira, &q);
    assert(q.nativas && q.nativas + q.urls == q.prontas && q.casos > q.prontas);
    printf("PRIO politica %s %d %d %d %d %d\n", p->nome, q.casos, q.prontas, q.casos - q.prontas, q.nativas, q.urls);
    total.casos += q.casos; total.prontas += q.prontas;
    total.nativas += q.nativas; total.urls += q.urls;
  }
  printf("PRIO total %d %d %d %d %d\n", total.casos, total.prontas, total.casos - total.prontas,
         total.nativas, total.urls);
}

// A comparação sozinha passaria se o app sempre esperasse. Estes controles
// fixam tanto os caminhos liberados quanto os vetos previstos na política.
#define controle(libera) conferirControle((libera), __LINE__)
static void conferirControle(int libera, int linha) {
  revisaoAbas++;
  FonteFalhaSessao *s = previaFalhaParcial(alvoMatriz, baseMatriz, 0);
  if (!!s != libera || matrizSondas()) {
    fprintf(stderr, "PRIO controle linha %d esperava %d obteve %d sondas %d\n",
            linha, libera, !!s, matrizSondas());
    abort();
  }
  assert(!s || (fontefalha_lista_parcial(s) && !fontefalha_tentativas(s)));
  fontefalha_sessao_liberar(s);
}

static void controles(void) {
  configurar(&politicas[0]);
  matrizAjustar(FR_ORDEM_NAO, 0, 0, 0, 3);
  publicar(ordens[2], 1, 0, NORMAL);
  controle(0); // B chegou, A de maior prioridade ainda não
  abasMatriz[0].estado = ADDON_ABA_FALHOU;
  controle(1);
  extraMatriz = 1; controle(0); extraMatriz = 0; // plugin ainda sem aba
  abasMatriz[1].estado = ADDON_ABA_BUSCANDO;
  controle(0); // segunda leva da própria vencedora
  abasMatriz[1].estado = ADDON_ABA_PRONTO;
  publicar(ordens[0], 1, 0, NORMAL);
  controle(1);
  memoriaMatriz = 1; controle(0); memoriaMatriz = 0;
  stream_preferir(0); controle(0); stream_preferir(-1);
  mudarPerfil = 1; controle(0); mudarPerfil = 0;
  controle(1);
  // Mesmo alvo e lista, mas o ator trocou depois da classificação local.
  assert(!previaFalhaParcial(alvoMatriz, baseMatriz, 1) && preparoRota.tem);
  matrizOutroPerfil();
  FonteFalhaSessao *s = previaFalhaParcial(alvoMatriz, baseMatriz, 0);
  assert(s && !preparoRota.tem && !strcmp(autoMotivo, "prioridade_com_recuperacao"));
  fontefalha_sessao_liberar(s);
  assert(!matrizSondas());

  matrizAjustar(FR_ORDEM_ESTRITA, 0, 0, 0, 3);
  publicar(ordens[0], 1, 0, NORMAL);
  abasMatriz[1].estado = ADDON_ABA_FALHOU;
  controle(0); // A e C empatam, falta C
  publicar(ordens[2], 1, 0, NORMAL);
  controle(1); // B é o primeiro na ordem do usuário
  matrizAjustar(FR_ORDEM_DESEMPATE, 0, 0, 0, 3);
  controle(0);
  matrizAjustar(FR_ORDEM_NAO, 0, 0, 0, 3);
  publicar(ordens[0], 1, 1, ABAIXO); controle(0);
  publicar(ordens[0], 1, 1, CACHE_PENDENTE); controle(0);
  matrizAjustar(FR_ORDEM_NAO, 0, 1, 0, 3);
  publicar(ordens[0], 1, 0, SEGUNDO_GRUPO); controle(0);
  publicarLote(1, 0, 2160, NORMAL); controle(1);
  configurar(&politicas[2]);
  matrizAjustar(FR_ORDEM_NAO, 0, 0, 0, 3);
  publicar(ordens[0], 1, 0, NORMAL); controle(0); // ainda pode vir hash
  publicar(ordens[0], 1, 1, NORMAL); controle(1);
  matrizAjustar(FR_ORDEM_NAO, 0, 0, 0, 0);
  publicar(ordens[0], 1, 0, NORMAL); controle(1); // sem provedor elegível, URL basta
  puts("PRIO controles ok");
}

// Uma falha consome exatamente uma vaga. Com o add-on anterior ainda no
// topo, a segunda tentativa depende do limite do serviço e do add-on.
static void falha(int limiteServico, int limiteAddon, int indice, int servico) {
  assert(fontefalha_provedor_definir_limite(0, limiteServico));
  assert(fontefalha_addon_definir_limite(abasMatriz[0].chave, limiteAddon));
  matrizAjustar(FR_ORDEM_NAO, 0, 0, 0, 3);
  publicar(ordens[0], 1, 1, DUPLA);
  FonteFalhaSessao *s = previaFalhaParcial(alvoMatriz, baseMatriz, 0);
  assert(s && !matrizSondas());
  FonteFalhaSessao *worker = fontefalha_sessao_clonar(s);
  fontefalha_sessao_liberar(s);
  assert(worker && adotarPoliticaFonte(worker, -1));
  Escolha e;
  matrizFalhar(1);
  assert(stream_falha_verificar(worker, fonteFalhaLista, -1, NULL, NULL, &e.indice,
                               &e.servico, e.url, sizeof e.url) == FONTEFALHA_ESPERAR);
  matrizFalhar(0);
  assert(matrizSondas() == 1 && fontefalha_tentativas(worker) == 1);
  publicarLote(1, 1, 2160, NORMAL);
  assert(!politicaPodeRetomar());
  publicarLote(2, 1, 2160, NORMAL);
  matrizCompletar();
  assert(politicaPodeRetomar() && !fontefalha_lista_parcial(worker));
  assert(stream_falha_verificar(worker, fonteFalhaLista, -1, NULL, NULL, &e.indice,
                               &e.servico, e.url, sizeof e.url) == FONTEFALHA_PROXIMA);
  assert(matrizSondas() == 2 && fontefalha_tentativas(worker) == 2);
  assert(e.indice == indice && e.servico == servico);
  printf("PRIO falha %d %d %d %d\n", limiteServico, limiteAddon, e.indice, e.servico);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  fontefalha_dir(argv[1]);
  iniciarAbas();
  controles();
  falha(1, 1, 0, 1);
  falha(2, 1, 2, 0);
  falha(2, 2, 1, 0);
  matriz();
  fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  limparLista();
  return 0;
}
#endif
