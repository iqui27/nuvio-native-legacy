// Testes unitarios do motor de intencoes e acoes reversiveis (Nuvio Sense Onda 2).
#include "agenda.h"
#include "video.h"
#include "../src/senseacao.h"
#include "../src/senseoverlay.h"
#include "../src/catalogo.h"
#include "../src/farol.h"
#include "../src/farolconsent.h"
#include "../src/lembrete.h"
#include "../src/rede.h"
#include "../src/idiomacod.h"
#include "../src/idioma.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// ------------------------------------------------ mocks de estado da TV ------
static int mockIdioma = IDIOMA_PT;
int ajustes_idioma(void) { return mockIdioma; }

static CatItem mockCat[8];
static int mockCatN = 0;

static int mockConsent = FAROL_CONSENT_SO_TV;
static int mockInfantil = 0;
static int mockTravado = 0;
static int mockSeguro = 0;
static int mockOffline = 0;

static struct {
  int id;
  char nome[32];
  int ativo;
} mockCats[8];
static int mockCatsSeq = 1;
static int mockCatDeImdb[8]; // 0 = nenhuma, indexado por mockCat

static struct {
  int salvo[8];
} mockSalvos;

static Lembrete mockLems[16];
static int mockLemN = 0;
static char mockAvisoCurto[160];

static char mockFileiraChave[32];
static char mockFileiraTitulo[96];
static int mockFileiraAtiva = 0;
static int mockFalhaRemoverFileira;
static int mockFileiraNItens = 0;

static int mockRelogio;
static int mockFalhaAjuste;
static int mockDvLigado = 0; // 0=Desligado, 1=Ligado
static int mockCorAtual = 0;
static int mockTemaCor = 0;
static int mockHttpChamadas = 0;
static int mockHttpStatus = 200;
static char mockHttpCorpo[4096];

static long long mockRelogioSec = 1700000000LL;
static long long relogioTeste(void) { return mockRelogioSec; }

// Catalogo
int cat_n(void) { return mockCatN; }
const CatItem *cat_item(int i) { return (i >= 0 && i < mockCatN) ? &mockCat[i] : NULL; }
int cat_indice_por_imdb(const char *imdb) {
  if (!imdb) return -1;
  for (int i = 0; i < mockCatN; i++)
    if (!strcmp(mockCat[i].imdb, imdb)) return i;
  return -1;
}
int cat_copiar_item(int indice, CatItem *saida) {
  if (indice < 0 || indice >= mockCatN || !saida) return 0;
  *saida = mockCat[indice];
  return 1;
}
// Identidade estavel (id + tipo), como catalogo.c: nunca o indice.
#ifndef SENSE_ACAO_SEM_COPIAR_POR_ID
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida) {
  if (!id || !*id || !saida) return 0;
  for (int i = 0; i < mockCatN; i++)
    if (!strcmp(mockCat[i].imdb, id) && (!tipo || !*tipo || !strcmp(mockCat[i].tipo, tipo))) {
      *saida = mockCat[i];
      return 1;
    }
  return 0;
}
#endif

// Perfis / privacidade / rede
int farolconsent_estado(void) { return mockConsent; }
int perfis_ativo(void) { return 1; }
int perfil_infantil_ativo(void) { return mockInfantil; }
int perfil_ajustes_travados(int idx) { (void)idx; return mockTravado; }
int seguro_perfil_ativo(void) { return mockSeguro; }
int rede_saude_offline(void) { return mockOffline; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
const char *app_tela_nome(void) { return "home"; }
size_t nv_rec_url_copiar(char *dst, size_t tam) {
  snprintf(dst, tam, "https://rec.teste.local");
  return strlen(dst);
}
int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                         char *via, size_t nv, char *perfil, size_t np) {
  (void)cab;
  snprintf(aut, na, "Authorization: Bearer tok");
  snprintf(via, nv, "X-Nuvio-Via: nuvio");
  snprintf(perfil, np, "X-Nuvio-Perfil: 1");
  return 1;
}
void trakt_http_recusada(void) {}

RedePararEstado rede_parar_trocar(int (*parar)(void *), void *u) {
  (void)parar; (void)u;
  RedePararEstado r = { NULL, NULL, 0 };
  return r;
}

int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido;
  mockHttpChamadas++;
  memset(resposta, 0, sizeof *resposta);
  resposta->erro = REDE_OK;
  resposta->status = mockHttpStatus;
  if (mockHttpCorpo[0]) {
    size_t n = strlen(mockHttpCorpo);
    resposta->corpo = malloc(n + 1);
    memcpy(resposta->corpo, mockHttpCorpo, n + 1);
    resposta->n_corpo = n;
  }
  return 0;
}

// Series e pessoas: a peca pronta e o que muda aqui e so quem pede e quem recebe.
static PecaPedido mockPeca, pecaRecebida;
static int mockPecaTem, mockPecaOk = 1, mockPecaFalha, mockPecaTipo = PCT_CARTAZES, mockPecaChamadas;
int sensepeca_entender(const char *f, const PecaPedido *antes, PecaPedido *o) {
  (void)antes;
  if (!mockPecaTem) return 0;
  *o = mockPeca; snprintf(o->frase, sizeof o->frase, "%s", f);
  return 1;
}
int sensepeca_responder(const PecaPedido *p, const PecaAmbiente *a, PecaResposta *o) {
  mockPecaChamadas++; pecaRecebida = *p;
  memset(o, 0, sizeof *o);
  assert(a->hoje[0] && a->pais[0] && a->resta(a->u) > 0);
  if (mockPecaFalha) ++*a->falhas;
  if (!mockPecaOk) return 0;
  o->tipo = mockPecaTipo; o->rede = 1; o->pedido = *p; o->nItens = 1;
  o->item[0].tipo = PI_FILME; o->item[0].tmdb = 13; snprintf(o->item[0].nome, sizeof o->item[0].nome, "Forrest Gump");
  snprintf(o->item[0].imdb, sizeof o->item[0].imdb, "tt0109830");
  snprintf(o->linha, sizeof o->linha, "%s", mockPecaTipo == PCT_FILEIRA ? "" : "Forrest Gump tem a maior nota");
  if (mockPecaTipo == PCT_FILEIRA) snprintf(o->fileira, sizeof o->fileira, "Melhores de Tom Hanks");
  return 1;
}
int sensepeca_data_local(const PecaPedido *p, const PecaLocal *l, const char *h, PecaResposta *o) { (void)p; (void)l; (void)h; (void)o; return 0; }
void sensepeca_sem_rede(const PecaPedido *p, int off, PecaResposta *o) {
  memset(o, 0, sizeof *o); o->tipo = PCT_LINHAS; o->rede = 1; o->pedido = *p;
  snprintf(o->linha, sizeof o->linha, "%s", off ? "OFF" : "FALHOU");
}

void rede_resposta_limpar(RedeResposta *resposta) {
  if (!resposta) return;
  free(resposta->corpo);
  free(resposta->cabecalhos);
  memset(resposta, 0, sizeof *resposta);
}

// Salvos & categorias (SENSE_ACAO_SALVOS_REAIS liga src/salvos.c e src/salvosorg.c)
#ifdef SENSE_ACAO_SALVOS_REAIS
#include "../src/salvosorg.h"
#else
int salvos_tem(const char *imdb) {
  int idx = cat_indice_por_imdb(imdb);
  return idx >= 0 ? mockSalvos.salvo[idx] : 0;
}
int salvos_definir(const CatItem *ci, int salvo) {
  int idx = ci ? cat_indice_por_imdb(ci->imdb) : -1;
  if (idx >= 0) mockSalvos.salvo[idx] = salvo ? 1 : 0;
  return 1;
}
int sorg_n_categorias(void) {
  int c = 0;
  for (int i = 0; i < 8; i++) if (mockCats[i].ativo) c++;
  return c;
}
int sorg_categoria_id(int idx) {
  for (int i = 0, p = 0; i < 8; i++)
    if (mockCats[i].ativo) { if (p == idx) return mockCats[i].id; p++; }
  return 0;
}
const char *sorg_categoria_nome_id(int id) {
  for (int i = 0; i < 8; i++)
    if (mockCats[i].ativo && mockCats[i].id == id) return mockCats[i].nome;
  return NULL;
}
int sorg_criar_categoria(const char *nome) {
  for (int i = 0; i < 8; i++)
    if (mockCats[i].ativo && !strcasecmp(mockCats[i].nome, nome)) return mockCats[i].id;
  for (int i = 0; i < 8; i++) {
    if (!mockCats[i].ativo) {
      mockCats[i].ativo = 1;
      mockCats[i].id = mockCatsSeq++;
      snprintf(mockCats[i].nome, sizeof mockCats[i].nome, "%s", nome);
      return mockCats[i].id;
    }
  }
  return 0;
}
void sorg_excluir_categoria(int id) {
  for (int i = 0; i < 8; i++) if (mockCats[i].ativo && mockCats[i].id == id) mockCats[i].ativo = 0;
  for (int i = 0; i < 8; i++) if (mockCatDeImdb[i] == id) mockCatDeImdb[i] = 0;
}
int sorg_categoria_de(const char *imdb) {
  int idx = cat_indice_por_imdb(imdb);
  return idx >= 0 ? mockCatDeImdb[idx] : 0;
}
void sorg_mover(const char *imdb, int id) {
  int idx = cat_indice_por_imdb(imdb);
  if (idx >= 0) mockCatDeImdb[idx] = id;
}
#endif

// Lembretes
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  for (int i = 0; i < mockLemN; i++) {
    if (!strcmp(mockLems[i].canal, canal) && mockLems[i].ini == ini &&
        !strcmp(mockLems[i].titulo, titulo))
      return i;
  }
  return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  int pos = lembrete_achar(canal, ini, titulo);
  if (pos >= 0) {
    if (pos + 1 < mockLemN) memmove(&mockLems[pos], &mockLems[pos + 1], sizeof(Lembrete) * (size_t)(mockLemN - pos - 1));
    mockLemN--;
    return 0;
  }
  if (mockLemN >= 16) return -1;
  Lembrete *l = &mockLems[mockLemN++];
  memset(l, 0, sizeof *l);
  snprintf(l->canal, sizeof l->canal, "%s", canal);
  snprintf(l->nome, sizeof l->nome, "%s", nome);
  snprintf(l->titulo, sizeof l->titulo, "%s", titulo);
  snprintf(l->base, sizeof l->base, "%s", base ? base : "");
  l->ini = ini;
  l->fim = fim;
  return 1;
}
void glem_aviso_curto(const char *texto) { snprintf(mockAvisoCurto, sizeof mockAvisoCurto, "%s", texto ? texto : ""); }

// Fileira usuario
int farol_fileira_usuario_criar(const char *titulo, const FarolUsrItem *itens,
                                int n, char *chaveOut, size_t chaveCap) {
  (void)itens;
  if (!titulo || !titulo[0] || n < 1) return 0;
  snprintf(mockFileiraChave, sizeof mockFileiraChave, "sense_usr_0");
  snprintf(mockFileiraTitulo, sizeof mockFileiraTitulo, "%s", titulo);
  mockFileiraAtiva = 1;
  mockFileiraNItens = n;
  if (chaveOut && chaveCap) snprintf(chaveOut, chaveCap, "%s", mockFileiraChave);
  return 1;
}
int farol_fileira_usuario_remover(const char *chave) {
  if (mockFalhaRemoverFileira || !chave || strcmp(chave, mockFileiraChave) != 0) return 0;
  mockFileiraAtiva = 0;
  return 1;
}

// Ajustes rapidos
int ajustes_rapido_op(const char *chave) {
  if (!strcmp(chave, "dolbyVision")) return 1;
  if (!strcmp(chave, "relogioTelaLocal")) return 2;
  if (!strcmp(chave, "corDestaque")) return 9000;
  return -1;
}
const char *ajustes_rapido_rotulo(int op) { return op == 1 ? "Dolby Vision" : ""; }
const char *ajustes_rapido_valor(int op) { return op == 1 ? (mockDvLigado ? "Ligado" : "Desligado") : ""; }
int ajustes_rapido_ligado(int op) { return op == 1 ? mockDvLigado : (op == 2 ? mockRelogio : -1); }
int ajustes_rapido_passo(int op, int dir) {
  (void)dir;
  if (mockFalhaAjuste) return 0;
  if (op == 2) { mockRelogio = !mockRelogio; return 1; }
  if (op == 1) { mockDvLigado = !mockDvLigado; return 1; }
  return 0;
}
int ajustes_rapido_cor_n(void) { return 3; }
const char *ajustes_rapido_cor_nome(int i) {
  static const char *N[3] = { "Branco", "Azul profundo", "Verde" };
  return (i >= 0 && i < 3) ? N[i] : "";
}
int ajustes_rapido_cor_atual(void) { return mockCorAtual; }
int ajustes_rapido_cor_definir(int i) {
  if (i < 0 || i >= 3) return 0;
  mockCorAtual = i;
  mockTemaCor = i == 0 ? 0 : (i == 1 ? 16 : 7);
  return 1;
}
int ajustes_rapido_cor_retrato(void) { return mockTemaCor; }
int ajustes_rapido_cor_restaurar(int tema) {
  if (tema == 12) { mockTemaCor = tema; mockCorAtual = -1; return 1; }
  if (tema == 0) { mockTemaCor = tema; mockCorAtual = 0; return 1; }
  if (tema == 16) { mockTemaCor = tema; mockCorAtual = 1; return 1; }
  if (tema == 7) { mockTemaCor = tema; mockCorAtual = 2; return 1; }
  return 0;
}

// ------------------------------------------------------------ setup & tests --
static void popularCatalogo(void) {
  memset(mockCat, 0, sizeof mockCat);
  mockCatN = 4;

  snprintf(mockCat[0].imdb, sizeof mockCat[0].imdb, "tt1160419");
  snprintf(mockCat[0].tipo, sizeof mockCat[0].tipo, "movie");
  snprintf(mockCat[0].titulo, sizeof mockCat[0].titulo, "Duna");
  snprintf(mockCat[0].genero, sizeof mockCat[0].genero, "Ficção científica · Aventura");
  snprintf(mockCat[0].meta, sizeof mockCat[0].meta, "2021 · 155 min");
  snprintf(mockCat[0].direcao, sizeof mockCat[0].direcao, "Denis Villeneuve");
  snprintf(mockCat[0].sinopse, sizeof mockCat[0].sinopse, "Paul Atreides viaja para Arrakis.");
  mockCat[0].nota = 84;

  snprintf(mockCat[1].imdb, sizeof mockCat[1].imdb, "tt0816692");
  snprintf(mockCat[1].tipo, sizeof mockCat[1].tipo, "movie");
  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Interestelar");
  snprintf(mockCat[1].genero, sizeof mockCat[1].genero, "Ficção científica · Drama");
  snprintf(mockCat[1].meta, sizeof mockCat[1].meta, "2014 · 169 min");
  snprintf(mockCat[1].direcao, sizeof mockCat[1].direcao, "Christopher Nolan");
  mockCat[1].nota = 87;

  snprintf(mockCat[2].imdb, sizeof mockCat[2].imdb, "tt1392214");
  snprintf(mockCat[2].tipo, sizeof mockCat[2].tipo, "movie");
  snprintf(mockCat[2].titulo, sizeof mockCat[2].titulo, "Os Suspeitos");
  snprintf(mockCat[2].genero, sizeof mockCat[2].genero, "Suspense · Crime");
  snprintf(mockCat[2].meta, sizeof mockCat[2].meta, "2013 · 153 min");
  mockCat[2].nota = 82;

  snprintf(mockCat[3].imdb, sizeof mockCat[3].imdb, "tt0133093");
  snprintf(mockCat[3].tipo, sizeof mockCat[3].tipo, "movie");
  snprintf(mockCat[3].titulo, sizeof mockCat[3].titulo, "Matrix");
  snprintf(mockCat[3].genero, sizeof mockCat[3].genero, "Ficção científica · Ação");
  snprintf(mockCat[3].meta, sizeof mockCat[3].meta, "1999 · 95 min");
  mockCat[3].nota = 88;
}

static void esperarPronto(SenseResposta *out) {
  for (int i = 0; i < 100; i++) {
    SenseEstado st = senseacao_estado(out);
    if (st == SENSE_EST_PRONTO || st == SENSE_EST_ERRO) return;
    usleep(5000);
  }
  assert(0 && "timeout esperando senseacao_estado");
}

// Devin r4905933702: o catalogo e trocado entre a previa da lista (SN06) e o
// Criar. O indice antigo do 1o titulo passa a apontar para "Os Suspeitos", ja
// salvo em outra lista. So os titulos confirmados (id + tipo) entram, e cada um
// e revalidado pela politica do perfil atual; nada ocupa o lugar de ninguem.
static void testar_lista_previa_catalogo_trocado(void) {
  SenseResposta r;
  SenseTitulo previa[SENSE_TITULOS_MAX];
  int nPrevia = 0, suspense, criada, kS, k0, k1;
  popularCatalogo();
  memset(&mockSalvos, 0, sizeof mockSalvos);
  memset(mockCats, 0, sizeof mockCats);
  memset(mockCatDeImdb, 0, sizeof mockCatDeImdb);
  mockConsent = FAROL_CONSENT_SO_TV;
  mockInfantil = 0;
  assert(senseacao_pedir("Cria uma lista de ficção científica") > 0);
  for (int i = 0; i < 100 && senseacao_overlay_estado(&r) != SENSE_EST_PRONTO; i++) usleep(5000);
  assert(senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  for (int b = 0; b < r.nBlocos; b++) {
    const SenseBloco *bl = &r.blocos[b];
    if (bl->tipo != SENSE_B_ACAO) continue;
    assert(bl->acaoTipo == SENSE_AC_CRIAR_LISTA && !bl->acaoExecutada);
    nPrevia = bl->nTitulos;
    memcpy(previa, bl->titulos, sizeof previa[0] * (size_t)nPrevia);
    break;
  }
  assert(nPrevia >= 2 && sorg_n_categorias() == 0);
  for (int i = 0; i < nPrevia; i++) assert(strcmp(previa[i].imdb, "tt1392214"));
  k0 = previa[0].catIndice;
  assert(k0 >= 0 && k0 != 2 && !strcmp(mockCat[k0].imdb, previa[0].imdb));

  // Catalogo novo: "Os Suspeitos" no indice antigo do 1o titulo, ja salvo em
  // "Suspense"; o 2o titulo virou 18 anos e o perfil agora e infantil.
  CatItem troca = mockCat[k0];
  mockCat[k0] = mockCat[2];
  mockCat[2] = troca;
  snprintf(mockCat[k0].genero, sizeof mockCat[k0].genero, "Suspense");
  suspense = sorg_criar_categoria("Suspense");
  kS = cat_indice_por_imdb("tt1392214");
  assert(kS == k0);
  mockSalvos.salvo[kS] = 1;
  mockCatDeImdb[kS] = suspense;
  k1 = cat_indice_por_imdb(previa[1].imdb);
  assert(k1 >= 0);
  snprintf(mockCat[k1].classificacao, sizeof mockCat[k1].classificacao, "18");
  mockInfantil = 1;

  assert(senseacao_overlay_lista(r.geracao, 1));
  mockInfantil = 0;
  assert(sorg_n_categorias() == 2);
  criada = sorg_categoria_id(1);
  assert(criada > 0 && criada != suspense);
  assert(mockSalvos.salvo[kS] == 1 && mockCatDeImdb[kS] == suspense);
  k0 = cat_indice_por_imdb(previa[0].imdb);
  assert(k0 == 2 && mockSalvos.salvo[k0] == 1 && mockCatDeImdb[k0] == criada);
  assert(mockSalvos.salvo[k1] == 0 && mockCatDeImdb[k1] == 0);
  for (int i = 2; i < nPrevia; i++) {
    int k = cat_indice_por_imdb(previa[i].imdb);
    assert(k >= 0 && mockSalvos.salvo[k] == 1 && mockCatDeImdb[k] == criada);
  }

  assert(senseacao_desfazer() == 1);
  assert(mockSalvos.salvo[kS] == 1 && mockCatDeImdb[kS] == suspense);
  popularCatalogo();
  memset(&mockSalvos, 0, sizeof mockSalvos);
  memset(mockCats, 0, sizeof mockCats);
  memset(mockCatDeImdb, 0, sizeof mockCatDeImdb);
  puts("  lista: previa confirmada por id + tipo com catalogo trocado: ok");
}

static void testar_quantidade_na_comparacao(void) {
  SenseResposta r;
  int chamadasAntes = mockHttpChamadas;
  static const char *const pedidos[] = {
    "Comparar Duna e Guardiões da Lua",
    "Comparar Duna e Guardiões da Lua, os 2",
    "Comparar Duna e Guardiões da Lua, as 2?"
  };
  mockOffline = 1;
  mockCatN = 3;
  snprintf(mockCat[1].imdb, sizeof mockCat[1].imdb, "tt9000001");
  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Guardiões da Lua de Cristal");
  for (size_t i = 0; i < sizeof pedidos / sizeof *pedidos; i++) {
    assert(senseacao_pedir(pedidos[i]));
    esperarPronto(&r);
    assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
    assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
    assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt9000001"));
    assert(!strstr(r.fala, "confirmar a sequência"));
    assert(!r.usouServidor && mockHttpChamadas == chamadasAntes);
  }

  snprintf(mockCat[1].imdb, sizeof mockCat[1].imdb, "tt9000000");
  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Os 2");
  senseacao_resolver_local("Comparar Duna e Os 2, os 2", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt9000000"));
  assert(!strstr(r.fala, "confirmar a sequência"));
  mockOffline = 0;
  popularCatalogo();
  senseacao_iniciar();
}

static void testar_quantidade_com_dois_batman(void) {
  SenseResposta r;
  int chamadasAntes = mockHttpChamadas;
  static const char *const pedidos[] = {
    "Comparar Duna e O Cavaleiro das Trevas",
    "Comparar Duna e O Cavaleiro das Trevas, os 2"
  };
  mockOffline = 1;
  mockCatN = 3;
  snprintf(mockCat[1].imdb, sizeof mockCat[1].imdb, "tt0468569");
  snprintf(mockCat[2].imdb, sizeof mockCat[2].imdb, "tt1345836");
  snprintf(mockCat[2].titulo, sizeof mockCat[2].titulo, "Batman: O Cavaleiro das Trevas Ressurge");
  for (int comPrefixo = 0; comPrefixo <= 1; comPrefixo++) {
    char imdbSemQuantidade[SENSE_TITULOS_MAX][sizeof r.blocos[0].titulos[0].imdb];
    int nSemQuantidade = 0;
    snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "%s",
             comPrefixo ? "Batman: O Cavaleiro das Trevas" : "O Cavaleiro das Trevas");
    for (size_t i = 0; i < sizeof pedidos / sizeof *pedidos; i++) {
      assert(senseacao_pedir(pedidos[i]));
      esperarPronto(&r);
      const SenseBloco *b = &r.blocos[0];
      assert(!strcmp(r.intencao, "comparar") && b->nTitulos >= 2);
      assert(!strcmp(b->titulos[0].imdb, "tt1160419"));
      assert(!strcmp(b->titulos[1].imdb, "tt0468569"));
      assert(comPrefixo || b->nTitulos == 2);
      assert(!strstr(r.fala, "confirmar a sequência"));
      assert(!r.usouServidor && mockHttpChamadas == chamadasAntes);
      if (!i) {
        nSemQuantidade = b->nTitulos;
        for (int j = 0; j < b->nTitulos; j++)
          snprintf(imdbSemQuantidade[j], sizeof imdbSemQuantidade[j], "%s", b->titulos[j].imdb);
      } else {
        assert(b->nTitulos == nSemQuantidade);
        for (int j = 0; j < b->nTitulos; j++)
          assert(!strcmp(b->titulos[j].imdb, imdbSemQuantidade[j]));
      }
    }
  }
  mockOffline = 0;
  popularCatalogo();
  senseacao_iniciar();
}

static void testar_sequencia_offline(void) {
  SenseResposta r;
  int chamadasAntes = mockHttpChamadas;
  int consentAntes = mockConsent;
  mockOffline = 1;
  mockConsent = FAROL_CONSENT_SIM;
  mockCat[0] = mockCat[3];
  mockCat[0].meta[0] = 0;
  mockCat[1] = mockCat[0];
  snprintf(mockCat[1].imdb, sizeof mockCat[1].imdb, "tt0234215");
  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Matrix Reloaded");
  mockCatN = 2;

  assert(senseacao_pedir("Comparar Matrix e Matrix 2"));
  esperarPronto(&r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0234215"));

  assert(senseacao_pedir("Comparar Matrix e Matrix 2, os 2"));
  esperarPronto(&r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0234215"));
  assert(!strstr(r.fala, "confirmar a sequência"));

  CatItem original = mockCat[0];
  mockCat[0] = mockCat[1];
  mockCat[1] = original;
  assert(senseacao_pedir("Matrix"));
  esperarPronto(&r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos >= 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(senseacao_pedir("Matrix 2"));
  esperarPronto(&r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos == 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0234215"));

  snprintf(mockCat[0].imdb, sizeof mockCat[0].imdb, "tt0242653");
  snprintf(mockCat[0].titulo, sizeof mockCat[0].titulo, "Matrix Revolutions");
  for (int comAno = 0; comAno <= 1; comAno++) {
    if (comAno) {
      snprintf(mockCat[0].meta, sizeof mockCat[0].meta, "2003 · 129 min");
      snprintf(mockCat[1].meta, sizeof mockCat[1].meta, "1999 · 136 min");
    }
    for (int comQuantidade = 0; comQuantidade <= 1; comQuantidade++) {
      assert(senseacao_pedir(comQuantidade ? "Comparar Matrix e Matrix 2, os 2" : "Comparar Matrix e Matrix 2"));
      esperarPronto(&r);
      assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 1);
      assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
      assert(strstr(r.fala, "confirmar a sequência"));
    }

    assert(senseacao_pedir("Buscar Matrix 2"));
    esperarPronto(&r);
    assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos == 0);
    assert(strstr(r.fala, "confirmar a sequência"));
  }
  mockCatN = 1;
  senseacao_resolver_local("Comparar Matrix 2 e Matrix Revolutions", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0242653"));
  assert(strstr(r.fala, "confirmar a sequência"));
  assert(!r.usouServidor && mockHttpChamadas == chamadasAntes);
  snprintf(mockCat[0].imdb, sizeof mockCat[0].imdb, "tt0234215");
  snprintf(mockCat[0].titulo, sizeof mockCat[0].titulo, "Matrix Reloaded");
  mockCatN = 2;
  mockConsent = consentAntes;
  mockOffline = 0;
  senseacao_iniciar();

  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "The Matrix");
  senseacao_resolver_local("Comparar Matrix 2 e The Matrix", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0234215"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0133093"));

  snprintf(mockCat[1].meta, sizeof mockCat[1].meta, "1999 · 95 min");
  snprintf(mockCat[0].meta, sizeof mockCat[0].meta, "2003 · 138 min");
  mockCat[2] = mockCat[0];
  snprintf(mockCat[2].imdb, sizeof mockCat[2].imdb, "tt0242653");
  snprintf(mockCat[2].titulo, sizeof mockCat[2].titulo, "Matrix Revolutions");
  mockCatN = 3;
  snprintf(mockCat[2].meta, sizeof mockCat[2].meta, "2004 · 129 min");
  senseacao_resolver_local("Comparar Matrix 3 e Matrix 2", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0242653"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0234215"));

  snprintf(mockCat[2].meta, sizeof mockCat[2].meta, "2003 · 129 min");
  senseacao_resolver_local("Comparar Matrix e Matrix 2", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0234215"));

  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Noite");
  snprintf(mockCat[2].titulo, sizeof mockCat[2].titulo, "Noite 2: Parte Dois");
  senseacao_resolver_local("Comparar Noite e Noite 2", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0242653"));
  snprintf(mockCat[2].titulo, sizeof mockCat[2].titulo, "Noite de Estrelas");
  senseacao_resolver_local("Comparar Noite e Noite 2", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(strstr(r.fala, "confirmar a sequência"));
  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Outro Filme");
  senseacao_resolver_local("Comparar Noite 2 e Outro Filme", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt0133093"));
  assert(strstr(r.fala, "confirmar a sequência"));
  senseacao_resolver_local("Buscar Noite 2", &r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos == 0);
  assert(strstr(r.fala, "confirmar a sequência"));
  popularCatalogo();
}

static int utf8_valido(const char *texto) {
  const unsigned char *p = (const unsigned char *)texto;
  if (!p) return 0;
  while (*p) {
    if (*p < 0x80) { p++; continue; }
    if (*p >= 0xC2 && *p <= 0xDF) {
      if (!p[1] || (p[1] & 0xC0) != 0x80) return 0;
      p += 2;
      continue;
    }
    if (*p >= 0xE0 && *p <= 0xEF) {
      if (!p[1] || (p[1] & 0xC0) != 0x80 || !p[2] || (p[2] & 0xC0) != 0x80) return 0;
      if ((*p == 0xE0 && p[1] < 0xA0) || (*p == 0xED && p[1] >= 0xA0)) return 0;
      p += 3;
      continue;
    }
    if (*p >= 0xF0 && *p <= 0xF4) {
      if (!p[1] || (p[1] & 0xC0) != 0x80 || !p[2] || (p[2] & 0xC0) != 0x80 ||
          !p[3] || (p[3] & 0xC0) != 0x80) return 0;
      if ((*p == 0xF0 && p[1] < 0x90) || (*p == 0xF4 && p[1] >= 0x90)) return 0;
      p += 4;
      continue;
    }
    return 0;
  }
  return 1;
}

static void preencher_utf8_no_limite(char *dst, size_t cap, size_t limite,
                                     const char *prefixo) {
  size_t n = strlen(prefixo);
  assert(cap > limite + 3 && n <= limite);
  memcpy(dst, prefixo, n);
  while (n + 2 <= limite) {
    dst[n++] = (char)0xC3;
    dst[n++] = (char)0xA9;
  }
  while (n < limite) dst[n++] = 'x';
  dst[n++] = (char)0xE7;
  dst[n++] = (char)0x95;
  dst[n++] = (char)0x8C;
  dst[n] = 0;
  assert(utf8_valido(dst));
}

static void testar_montagens_utf8(void) {
  char tituloDuna[160], tituloMatrix[160], nomeLongo[128];
  preencher_utf8_no_limite(tituloDuna, sizeof tituloDuna, 119, "Duna ");
  preencher_utf8_no_limite(tituloMatrix, sizeof tituloMatrix, 119, "Matrix");
  preencher_utf8_no_limite(nomeLongo, sizeof nomeLongo, 89, "");

  for (int idioma = 0; idioma < IDIOMA_N; idioma++) {
    SenseResposta comparar = {0};
    mockIdioma = idioma;
    popularCatalogo();
    snprintf(mockCat[0].titulo, sizeof mockCat[0].titulo, "%s", tituloDuna);
    snprintf(mockCat[3].titulo, sizeof mockCat[3].titulo, "%s", tituloMatrix);
    senseacao_resolver_local("Comparar Duna e Matrix", &comparar);
    assert(!strcmp(comparar.intencao, "comparar") && comparar.nBlocos == 1);
    assert(utf8_valido(comparar.blocos[0].corpo));

    SenseResposta lembrete = {0};
    lembrete.nBlocos = 1;
    lembrete.blocos[0].tipo = SENSE_B_ACAO;
    lembrete.blocos[0].acaoTipo = SENSE_AC_CRIAR_LEMBRETE;
    snprintf(lembrete.blocos[0].acaoAlvo, sizeof lembrete.blocos[0].acaoAlvo, "%s", nomeLongo);
    snprintf(lembrete.blocos[0].acaoChave, sizeof lembrete.blocos[0].acaoChave, "1700000000");
    snprintf(lembrete.blocos[0].acaoValor, sizeof lembrete.blocos[0].acaoValor, "21:00");
    assert(senseacao_executar_acao(&lembrete));
    assert(utf8_valido(lembrete.blocos[0].acaoResumo));
    assert(utf8_valido(lembrete.undoResumo) && utf8_valido(mockAvisoCurto));
    assert(senseacao_desfazer() == 1);

    SenseResposta fileira = {0};
    fileira.nBlocos = 1;
    fileira.blocos[0].tipo = SENSE_B_ACAO;
    fileira.blocos[0].acaoTipo = SENSE_AC_CRIAR_FILEIRA;
    snprintf(fileira.blocos[0].acaoAlvo, sizeof fileira.blocos[0].acaoAlvo, "%s", nomeLongo);
    fileira.blocos[0].nTitulos = 1;
    snprintf(fileira.blocos[0].titulos[0].imdb, sizeof fileira.blocos[0].titulos[0].imdb, "tt1160419");
    snprintf(fileira.blocos[0].titulos[0].tipo, sizeof fileira.blocos[0].titulos[0].tipo, "movie");
    snprintf(fileira.blocos[0].titulos[0].titulo, sizeof fileira.blocos[0].titulos[0].titulo, "Duna");
    assert(senseacao_executar_acao(&fileira));
    assert(utf8_valido(fileira.blocos[0].acaoResumo) && utf8_valido(fileira.undoResumo));
    assert(senseacao_desfazer() == 1);
  }

  mockIdioma = IDIOMA_PT;
  popularCatalogo();
}

#ifndef SENSE_ACAO_SEM_MAIN
// ---- os produtores das cenas do palco (Fluxo 04, O2..O7) -------------------
static struct { int aberto, tocando, falhou, fonte; unsigned buf; VideoStats vs; } mockPl;
int player_aberto(void) { return mockPl.aberto; }
int stream_atual(void) { return mockPl.fonte; }
int video_tocando(void) { return mockPl.tocando; }
int video_falhou(void) { return mockPl.falhou; }
unsigned video_bufferando_ms(void) { return mockPl.buf; }
void video_estatisticas(VideoStats *v) { *v = mockPl.vs; }
static int mockComMinutos;   /* os demais testes rodam sem o leitor de duracao */
int farolacha_minutos_meta(const char *meta) {
  const char *m = mockComMinutos ? strstr(meta, " min") : NULL;
  while (m && m > meta && m[-1] >= '0' && m[-1] <= '9') m--;
  return m ? atoi(m) : 0;
}
static AgItem mockAg;
static int mockAgLigado;
const AgItem *agenda_registro(const char *imdb) { return !strcmp(imdb, mockAg.imdb) ? &mockAg : NULL; }
int agenda_pode_lembrar(const char *imdb) { return !strcmp(imdb, mockAg.imdb) && mockAg.dataProx[0]; }
int agenda_lembrete(const char *imdb) { return !strcmp(imdb, mockAg.imdb) && mockAgLigado; }
int agenda_alternar_lembrete(const char *imdb) { if (strcmp(imdb, mockAg.imdb)) return 0; return mockAgLigado = !mockAgLigado; }

static const char *fatoDe(const SenseBloco *b, const char *k) {
  for (int i = 0; i < b->nFatos; i++) if (!strncmp(b->fatos[i][0], k, strlen(k))) return b->fatos[i][1][0] ? b->fatos[i][1] : b->fatos[i][0];
  return NULL;
}
static unsigned relPl = 5000;
static void rodarPlayer(int seg, unsigned buf) {
  for (int q = 0; q < seg * 10; q++) { mockPl.buf = buf; relPl += 100; senseacao_diag_amostrar(relPl); }
}
static void testar_cenas_do_palco(void) {
  SenseResposta r;
  const SenseBloco *b = &r.blocos[0];
  struct tm d;
  time_t base;
  popularCatalogo();
  mockConsent = FAROL_CONSENT_SIM;   /* com servidor disponivel, estas seguem locais */
  int http = mockHttpChamadas;
  mockComMinutos = 1;

  /* O3-02: abrir pelo titulo exato, sem navegar sozinho */
  assert(senseacao_pedir("Abrir Duna") > 0);
  assert(senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(b->tipo == SENSE_B_ACAO && b->acaoTipo == SENSE_AC_NENHUMA && !b->acaoExecutada && b->nTitulos == 1);
  assert(!strcmp(r.fala, "Duna") && !strcmp(b->fatos[0][0], "hero"));
  assert(fatoDe(b, "pill:nav") && fatoDe(b, "pill:salvar") && !strcmp(b->corpo, "2021   ·   2 h 35 min"));
  { char nav[48]; assert(!senseacao_consumir_navegacao(nav, sizeof nav)); }
  /* sem o titulo exato, a frase segue o caminho de antes */
  senseacao_resolver_local("Abrir Ajustes", &r);
  assert(!strcmp(r.intencao, "abrir_central"));
  senseacao_resolver_local("Abrir filme que nao existe", &r);
  assert(strcmp(r.intencao, "obra"));

  /* O3-01: em andamento, com episodio, restante e a hora de ontem */
  snprintf(mockCat[1].tipo, sizeof mockCat[1].tipo, "series");
  snprintf(mockCat[1].titulo, sizeof mockCat[1].titulo, "Ruptura");
  mockCat[1].progresso = 55; mockCat[1].temporada = 2; mockCat[1].episodio = 4; mockCat[1].restanteMin = 22;
  base = (time_t)mockRelogioSec; localtime_r(&base, &d);
  d.tm_mday--; d.tm_hour = 23; d.tm_min = 10; d.tm_isdst = -1;
  mockCat[1].retomadoMs = (long long)mktime(&d) * 1000;
  assert(senseacao_pedir("Continuar Ruptura de onde parei") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(b->tipo == SENSE_B_ACAO && !strcmp(b->fatos[0][0], "progresso") && !strcmp(b->fatos[0][1], "55"));
  assert(strstr(b->acaoResumo, "22 min restantes") && strstr(b->acaoResumo, "ontem às 23:10"));
  assert(!strcmp(fatoDe(b, "pill:retomar"), "Retomar T2 E4") && fatoDe(b, "pill:inicio"));

  /* O3-03: filme com estreia futura; o aviso liga e desliga */
  snprintf(mockAg.imdb, sizeof mockAg.imdb, "%.23s", mockCat[2].imdb);
  snprintf(mockAg.dataProx, sizeof mockAg.dataProx, "2099-12-12");
  assert(senseacao_pedir("abrir os suspeitos") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(b->acaoBloqueada && strstr(b->acaoResumo, "12/12/2099") && fatoDe(b, "pill:parecidos"));
  assert(!strcmp(fatoDe(b, "pill:avisar"), "Avisar na estreia"));
  assert(senseacao_avisar_titulo() == 1 && mockAgLigado);
  senseacao_overlay_estado(&r);
  assert(!strcmp(fatoDe(b, "pill:avisar"), "Aviso ligado"));
  assert(senseacao_avisar_titulo() == 0 && !mockAgLigado);
  mockAg.imdb[0] = 0;

  senseacao_resolver_local("Algo parecido com Duna", &r);
  assert(!strcmp(r.intencao, "parecidos") && b->nTitulos >= 1);
  for (int i = 0; i < b->nTitulos; i++) assert(strcmp(b->titulos[i].titulo, "Duna"));

  /* O2-01: a ficha vira capa + texto no palco */
  snprintf(mockCat[0].poster, sizeof mockCat[0].poster, "p.png");
  mockConsent = FAROL_CONSENT_SO_TV;
  assert(senseacao_pedir("Me fala sobre Duna") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(r.nBlocos == 1 && b->tipo == SENSE_B_TEXTO && b->nTitulos == 1 && strstr(b->corpo, "Denis Villeneuve"));
  assert(!strcmp(r.sugestoes[0], "Abrir Duna"));
  /* o atalho volta como pergunta e abre a obra em qualquer idioma, com o verbo
     antes, depois ou colado no titulo */
  { static const int LINGUA[] = { IDIOMA_PT, IDIOMA_EN, IDIOMA_FR, IDIOMA_DE, IDIOMA_RU, IDIOMA_TR, IDIOMA_JA, IDIOMA_AR };
    for (size_t i = 0; i < sizeof LINGUA / sizeof *LINGUA; i++) {
      char atalho[80];
      mockIdioma = LINGUA[i];
      assert(senseacao_pedir("Me fala sobre Duna") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
      snprintf(atalho, sizeof atalho, i18n("Abrir %s"), "Duna");
      assert(r.nSugestoes > 0 && !strcmp(r.sugestoes[0], atalho));
      assert(senseacao_pedir(atalho) > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
      assert(!strcmp(r.intencao, "obra") && b->nTitulos == 1 && !strcmp(b->titulos[0].titulo, "Duna"));
    }
    mockIdioma = IDIOMA_FR;
    senseacao_resolver_local("ouvrir duna", &r);
    assert(!strcmp(r.intencao, "obra"));
    mockIdioma = IDIOMA_JA;
    senseacao_resolver_local("Duna", &r);
    assert(strcmp(r.intencao, "obra"));
    mockIdioma = IDIOMA_PT; }
  mockConsent = FAROL_CONSENT_SIM;

  /* O2-04: quatro linhas posicionais, a vazia fica vazia; o mais curto na manchete */
  senseacao_resolver_local("Comparar Duna e Matrix", &r);
  assert(b->nFatos == 8 && !strcmp(b->fatos[0][1], "84%") && !strcmp(b->fatos[1][1], "88%"));
  assert(!b->fatos[2][1][0] && !strcmp(b->fatos[6][1], "Denis Villeneuve") && !b->fatos[7][1][0]);
  assert(!strcmp(r.fala, "Matrix é a opção mais curta, com 1 h 35 min."));

  /* O6-05/06: as 21h40, ate 23h30 cabem 110 minutos */
  { long long antes = mockRelogioSec;
    base = (time_t)mockRelogioSec; localtime_r(&base, &d);
    d.tm_hour = 21; d.tm_min = 40; d.tm_sec = 0; d.tm_isdst = -1;
    mockRelogioSec = (long long)mktime(&d);
    popularCatalogo();
    mockCat[2].meta[0] = 0;
    assert(senseacao_pedir("O que dá tempo de ver até 23h30?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
    assert(senseacao_janela_segundos() == 110 * 60);
    assert(b->tipo == SENSE_B_TITULOS && b->nTitulos == 2 && !strcmp(r.fala, "1 filme que termina até 23h30"));
    assert(!strcmp(b->titulos[0].motivo, "95 min · termina às 23h15") && !strcmp(b->titulos[1].motivo, "Sem duração"));
    assert(strstr(b->corpo, "21h40") && strstr(b->corpo, "110 minutos"));
    /* filme começado conta o que falta, na janela e na ordem */
    mockCat[0].progresso = 73; mockCat[0].restanteMin = 40;
    assert(senseacao_pedir("O que dá tempo de ver até 23h30?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
    assert(b->nTitulos == 3 && !strcmp(b->titulos[0].titulo, "Duna"));
    assert(!strcmp(b->titulos[0].motivo, "40 min · termina às 22h20") && !strcmp(b->titulos[1].motivo, "95 min · termina às 23h15"));
    /* fora da janela de horário vale a duração inteira */
    senseacao_resolver_local("abrir Duna", &r);
    assert(!strcmp(r.intencao, "obra") && strstr(b->corpo, "2 h 35 min"));
    /* a partir de 90% o ponto guardado não encurta o filme */
    mockCat[0].progresso = 95; mockCat[0].restanteMin = 8;
    assert(senseacao_pedir("O que dá tempo de ver até 23h30?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
    assert(b->nTitulos == 2 && !strcmp(b->titulos[0].titulo, "Matrix"));
    assert(senseacao_pedir("O que dá tempo de ver até 22h?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
    popularCatalogo();
    assert(senseacao_pedir("O que dá tempo de ver até 22h?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
    assert(b->tipo == SENSE_B_TEXTO && !strcmp(r.fala, "Nenhum título termina até 22h"));
    assert(strstr(b->corpo, "20 minutos") && strstr(b->corpo, "95 minutos") && !strcmp(r.sugestoes[0], "Até 22h30"));
    /* a exclusao de genero vale tambem na busca por horario: Matrix (acao, 95 min)
       caberia, mas fica fora, e a duracao mais curta citada e a de quem sobrou */
    senseacao_resolver_local("Filmes sem ação até 23h30", &r);
    assert(!strcmp(r.intencao, "janela") && b->tipo == SENSE_B_TEXTO && !strcmp(r.fala, "Nenhum título termina até 23h30"));
    assert(strstr(b->corpo, "110 minutos") && strstr(b->corpo, "153 minutos") && !strstr(b->corpo, "95 minutos"));
    senseacao_resolver_local("Filmes sem terror nem ação até 23h30", &r);
    assert(b->tipo == SENSE_B_TEXTO && strstr(b->corpo, "110 minutos") && !strstr(b->corpo, "95 minutos"));
    senseacao_resolver_local("Filmes sem terror nem anime até 23h30", &r);
    assert(b->tipo == SENSE_B_TITULOS && !strcmp(b->titulos[0].titulo, "Matrix"));
    /* a propria sugestao e um pedido */
    senseacao_resolver_local("Até meia-noite", &r);
    assert(!strcmp(r.intencao, "janela") && b->tipo == SENSE_B_TITULOS && strstr(r.fala, "0h"));
    /* as 21h40, "ate 11h" passa das 12 h: nao vira uma duracao de 11 horas nem
       reaproveita o tempo dito antes */
    mockConsent = FAROL_CONSENT_SO_TV;
    senseacao_janela_definir(3600);
    assert(senseacao_pedir("O que dá tempo de ver até 11h?") > 0);
    assert(senseacao_janela_segundos() == 0);
    senseacao_resolver_local("O que dá tempo de ver até 11h?", &r);
    assert(strcmp(r.intencao, "janela"));
    assert(senseacao_pedir("Tenho 2 horas") > 0 && senseacao_janela_segundos() == 7200);
    mockConsent = FAROL_CONSENT_SIM;
    static const char *const DURACAO[] = { "filmes de até 90 min", "filmes de até 2h", "algo de até 2 horas", "filme até 2 horas" };
    for (int i = 0; i < 4; i++) { senseacao_resolver_local(DURACAO[i], &r); assert(strcmp(r.intencao, "janela")); }
    senseacao_janela_definir(0);
    mockRelogioSec = antes; }

  /* O7-06 sem sessao, O7-04 sem 1o quadro, O7-05 com 3 pausas medidas */
  memset(&mockPl, 0, sizeof mockPl); video_stats_vazio(&mockPl.vs);
  rodarPlayer(1, 0);
  assert(senseacao_pedir("Por que o vídeo está travando?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(b->tipo == SENSE_B_DIAG && !fatoDe(b, "pill:") && !strcmp(fatoDe(b, "est"), "1,0,0"));
  mockPl.aberto = 1; mockPl.vs.primeiroByteMs = 420; rodarPlayer(2, 0);
  mockPl.falhou = 1; rodarPlayer(1, 0); mockPl.aberto = 0; rodarPlayer(1, 0);
  assert(senseacao_pedir("Por que o vídeo não abre?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(!strcmp(r.fala, "O vídeo não iniciou") && !strcmp(b->fatos[2][1], "Respondeu em 0,4 s."));
  assert(!strcmp(fatoDe(b, "est"), "1,1,2") && fatoDe(b, "pill:tentar") && !fatoDe(b, "chart:"));
  video_stats_vazio(&mockPl.vs);
  mockPl.falhou = 0; mockPl.aberto = 1; mockPl.tocando = 1; mockPl.fonte = 1; mockPl.vs.bufferPct = 90;
  rodarPlayer(20, 0);
  for (int p = 0; p < 3; p++) { mockPl.vs.bufferPct = 4; rodarPlayer(1, 300); mockPl.vs.bufferPct = 36; rodarPlayer(4, 0); }
  assert(senseacao_pedir("Por que o vídeo está travando?") > 0 && senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  assert(!strcmp(r.fala, "O vídeo parou 3 vezes em 30 segundos") && !strcmp(b->fatos[0][0], "EV_BUFFER 36"));
  { const char *g = fatoDe(b, "chart:"); int v = 0;
    assert(g && strlen(g) == 6 + 30);
    for (; *g; g++) v += *g == '-';
    assert(v >= 3 && v <= 6 && fatoDe(b, "pauses:")); }   /* uma pausa pode pegar a virada do segundo */
  mockPl.fonte = 2; rodarPlayer(2, 0);   /* outra fonte: comeca do zero */
  senseacao_resolver_local("Por que o vídeo está travando?", &r);
  assert(!strcmp(r.fala, "Nenhuma pausa em 30 segundos"));
  memset(&mockPl, 0, sizeof mockPl); video_stats_vazio(&mockPl.vs); rodarPlayer(1, 0);

  assert(mockHttpChamadas == http);
  mockComMinutos = 0;
  mockConsent = FAROL_CONSENT_SO_TV;
  popularCatalogo();
  puts("  cenas do palco (obra, comparar, janela, diagnostico): ok");
}

static void testar_pecas(void) {
  SenseResposta r;
  PecaPedido q;
  mockConsent = FAROL_CONSENT_NAO_PERGUNTADO;   // dado publico: nao depende do consentimento do Sense
  mockPecaTem = 1; mockHttpChamadas = 0;
  memset(&mockPeca, 0, sizeof mockPeca); mockPeca.quer = PQ_FILMES; snprintf(mockPeca.pessoa, sizeof mockPeca.pessoa, "Tom Hanks");
  assert(senseacao_pedir("filmes com Tom Hanks") > 0);
  assert(senseacao_peca_pensando(&q) >= 1 && q.quer == PQ_FILMES);
  esperarPronto(&r);
  assert(r.peca.tipo == PCT_CARTAZES && !strcmp(r.intencao, "peca") && !mockHttpChamadas);

  // Voltar: a peca anterior entra pronta, sem consultar nada.
  { PecaResposta antes = r.peca; int n = mockPecaChamadas;
    mockPeca.quer = PQ_ELENCO;
    senseacao_pedir("quem faz Silo"); esperarPronto(&r); assert(r.peca.pedido.quer == PQ_ELENCO);
    assert(senseacao_repor_peca(&antes) > 0 && senseacao_peca_pensando(&q) == 2);
    esperarPronto(&r); assert(r.peca.pedido.quer == PQ_FILMES && mockPecaChamadas == n + 1); }

  // A rede caiu no meio: diz isso, nunca "nada encontrado".
  mockPecaOk = 0; mockPecaFalha = 1;
  senseacao_pedir("quem faz Silo"); esperarPronto(&r); assert(r.peca.tipo == PCT_LINHAS && !strcmp(r.peca.linha, "FALHOU"));
  mockPecaFalha = 0;
  senseacao_pedir("quem faz Silo"); esperarPronto(&r); assert(!r.peca.tipo);
  mockPecaOk = 1; mockOffline = 1;
  senseacao_pedir("quem faz Silo"); esperarPronto(&r); assert(!strcmp(r.peca.linha, "OFF"));
  mockOffline = 0;

  // Perfil infantil e perfil seguro nunca saem do aparelho.
  { int n = mockPecaChamadas;
    mockInfantil = 1; senseacao_pedir("quem faz Silo"); esperarPronto(&r); mockInfantil = 0;
    mockSeguro = 1; senseacao_pedir("quem faz Silo"); esperarPronto(&r); mockSeguro = 0;
    assert(mockPecaChamadas == n && !r.peca.tipo); }

  // A fileira e criada, diz que foi e desfaz.
  mockPeca.quer = PQ_FILEIRA; mockPecaTipo = PCT_FILEIRA; mockFileiraAtiva = 0;
  senseacao_pedir("crie uma fileira com os melhores do Tom Hanks"); esperarPronto(&r);
  (void)senseacao_overlay_estado(&r);
  assert(mockFileiraAtiva == 1 && !strcmp(mockFileiraTitulo, "Melhores de Tom Hanks") && r.peca.chave[0] && r.peca.bot[0].acao == PCA_DESFAZER);
  assert(senseacao_desfazer() == 1 && !mockFileiraAtiva);
  mockPecaTipo = PCT_CARTAZES;

  // O servidor so entende a frase; quem responde e o dado.
  mockPecaTem = 0; mockConsent = FAROL_CONSENT_SIM; mockHttpChamadas = 0;
  snprintf(mockHttpCorpo, sizeof mockHttpCorpo, "{\"ok\":1,\"origem\":\"llm\",\"intencao\":\"peca\",\"blocos\":[],\"pergunta\":{\"quer\":\"filmes\",\"obra\":\"\",\"pessoa\":\"Tom Hanks\",\"tipo\":\"filme\",\"ordenar\":\"recente\"}}");
  senseacao_pedir("aquele cara do náufrago, o que ele fez por último"); esperarPronto(&r);
  assert(mockHttpChamadas == 1 && r.peca.tipo == PCT_CARTAZES);
  assert(pecaRecebida.quer == PQ_FILMES && pecaRecebida.midia == PMID_FILME && pecaRecebida.ordem == PORD_RECENTE && !strcmp(pecaRecebida.pessoa, "Tom Hanks"));
  assert(!strcmp(pecaRecebida.frase, "aquele cara do náufrago, o que ele fez por último"));
  { int n = mockPecaChamadas;   // sem nome nao ha o que buscar
    snprintf(mockHttpCorpo, sizeof mockHttpCorpo, "{\"ok\":1,\"intencao\":\"peca\",\"pergunta\":{\"quer\":\"elenco\",\"obra\":\"\"}}");
    senseacao_pedir("aquele cara do náufrago"); esperarPronto(&r); assert(mockPecaChamadas == n && !r.peca.tipo); }
  mockHttpCorpo[0] = 0; mockConsent = FAROL_CONSENT_SO_TV;
  puts("  series e pessoas: pedido, voltar, sem rede, perfis, fileira e servidor: ok");
}

int main(void) {
  SenseResposta r;
  popularCatalogo();
  senseacao_teste_relogio(relogioTeste);
  senseacao_iniciar();
  testar_quantidade_na_comparacao();
  testar_quantidade_com_dois_batman();
  testar_sequencia_offline();
  testar_montagens_utf8();
  testar_lista_previa_catalogo_trocado();
  testar_cenas_do_palco();
  testar_pecas();

  mockIdioma = IDIOMA_EN;
  senseacao_resolver_local("Como configurar legendas?", &r);
  assert(!strcmp(r.fala, "Set up subtitles in Nuvio"));
  assert(!strcmp(r.blocos[1].fatos[0][0], "Path"));
  assert(!strcmp(r.blocos[1].fatos[0][1], "Settings › Languages and subtitles"));
  assert(!strcmp(r.sugestoes[0], "Abrir Ajustes"));
  assert(!strcmp(i18n(r.sugestoes[0]), "Open Settings"));
  senseacao_resolver_local("Comparar Duna e Matrix", &r);
  assert(strstr(r.blocos[0].corpo, "Duna") && strstr(r.blocos[0].corpo, "Matrix"));
  assert(strstr(r.blocos[0].corpo, "check the rating, genre, and summary"));

  // CONTRATO V0kx8c/padeP (locale=en): a pilula "See other sources" do
  // diagnostico submete a frase JA TRADUZIDA — o resolver local tem de
  // reconhecer "show other sources" (a traducao exata da chave canonica),
  // a forma curta "other sources" e a propria i18n da chave no idioma ativo,
  // senao o pedido de continuacao cai no fallback generico offline.
  senseacao_resolver_local("show other sources", &r);
  assert(!strcmp(r.intencao, "outras_fontes"));
  assert(r.nBlocos >= 2 && r.blocos[0].acaoTipo == SENSE_AC_DIAGNOSTICAR);
  senseacao_resolver_local("other sources", &r);
  assert(!strcmp(r.intencao, "outras_fontes"));
  senseacao_resolver_local(i18n("mostrar outras fontes"), &r);
  assert(!strcmp(r.intencao, "outras_fontes"));
  mockIdioma = IDIOMA_PT;

  // Em PT a chave canonica segue resolvendo (e as variantes EN tambem, se
  // digitadas a mao).
  senseacao_resolver_local("mostrar outras fontes", &r);
  assert(!strcmp(r.intencao, "outras_fontes"));

  // 1. Todas as 10 intencoes locais
  senseacao_resolver_local("Como configurar legendas?", &r);
  assert(!strcmp(r.intencao, "responder_nuvio"));
  assert(r.nBlocos >= 2 && r.blocos[0].tipo == SENSE_B_TEXTO && r.blocos[1].tipo == SENSE_B_FICHA);

  senseacao_resolver_local("Me fala sobre Duna", &r);
  assert(!strcmp(r.intencao, "responder_titulo"));
  assert(r.nBlocos >= 2 && r.blocos[0].tipo == SENSE_B_FICHA);
  assert(strstr(r.blocos[0].cabecalho, "Duna") != NULL);

  senseacao_resolver_local("Me fala sobre FilmeInexistenteXYZ", &r);
  assert(!strcmp(r.intencao, "responder_titulo"));
  assert(r.nBlocos >= 1 && r.blocos[0].tipo == SENSE_B_TEXTO);
  assert(strstr(r.blocos[0].cabecalho, "Duna") == NULL);

  senseacao_resolver_local("Quero filmes de ficção científica", &r);
  assert(!strcmp(r.intencao, "buscar"));
  assert(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_TITULOS && r.blocos[0].nTitulos >= 2);

  // Titulo exato formado so por stopwords/curtas nao vira busca vazia.
  mockCatN = 5;
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt10168312");
  snprintf(mockCat[4].tipo, sizeof mockCat[4].tipo, "series");
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "What If...?");
  snprintf(mockCat[4].genero, sizeof mockCat[4].genero, "Animação · Ação");
  mockCat[4].nota = 74;
  senseacao_resolver_local("Buscar What If…?", &r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos >= 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt10168312"));
  popularCatalogo();

  senseacao_resolver_local("Comparar Duna e Matrix", &r);
  assert(!strcmp(r.intencao, "comparar"));
  assert(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_COMPARAR && r.blocos[0].nTitulos >= 2);

  // Dois titulos longos e acentuados do catalogo offline nao podem virar
  // sugestoes genericas de fallback na comparacao.
  mockCatN = 6;
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9000001");
  snprintf(mockCat[4].tipo, sizeof mockCat[4].tipo, "movie");
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "O Último Guardião da Noite Eterna do Reino Perdido Além das Montanhas Sombrias Secretas Antigas");
  snprintf(mockCat[4].genero, sizeof mockCat[4].genero, "Ação");
  mockCat[4].nota = 81;
  snprintf(mockCat[5].imdb, sizeof mockCat[5].imdb, "tt9000002");
  snprintf(mockCat[5].tipo, sizeof mockCat[5].tipo, "movie");
  snprintf(mockCat[5].titulo, sizeof mockCat[5].titulo, "A Incrível Jornada do Coração Partido na Cidade Esquecida");
  snprintf(mockCat[5].genero, sizeof mockCat[5].genero, "Drama");
  mockCat[5].nota = 83;
  senseacao_resolver_local("Comparar O Último Guardião da Noite Eterna do Reino Perdido Além das Montanhas Sombrias Secretas Antigas e A Incrível Jornada do Coração Partido na Cidade Esquecida", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt9000001"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt9000002"));
  popularCatalogo();

  // Entradas repetidas do mesmo titulo nao podem tomar o lugar do segundo
  // titulo mencionado na comparacao.
  mockCat[4] = mockCat[0];
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9000003");
  mockCatN = 5;
  senseacao_resolver_local("Comparar Duna e Matrix", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0133093"));
  popularCatalogo();

  // Com dois titulos exatos, a busca por tokens ainda completa um terceiro
  // titulo abreviado em vez de parar nos dois primeiros.
  senseacao_resolver_local("Comparar Duna e Matrix com Inter", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 3);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0133093"));
  assert(!strcmp(r.blocos[0].titulos[2].imdb, "tt0816692"));

  // Quando os dois nomes estao abreviados, cada metade ainda vale para a sua obra.
  mockCatN = 5;
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt15398776");
  snprintf(mockCat[4].tipo, sizeof mockCat[4].tipo, "movie");
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "Oppenheimer");
  snprintf(mockCat[4].genero, sizeof mockCat[4].genero, "Drama");
  mockCat[4].nota = 83;
  senseacao_resolver_local("Comparar Inter e Oppen", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  { int viInter = 0, viOppen = 0;
    for (int i = 0; i < r.blocos[0].nTitulos; i++) {
      viInter |= !strcmp(r.blocos[0].titulos[i].imdb, "tt0816692");
      viOppen |= !strcmp(r.blocos[0].titulos[i].imdb, "tt15398776");
    }
    assert(viInter && viOppen); }
  popularCatalogo();

  // Duas versoes com o mesmo nome podem ser comparadas quando a frase repete
  // o titulo; sem um terceiro pedido, nenhum filme extra entra so por compartilhar
  // palavras com um titulo exato.
  popularCatalogo();
  mockCat[4] = mockCat[0];
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9000003");
  mockCatN = 5;
  senseacao_resolver_local("Comparar Duna e Duna", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt9000003"));
  popularCatalogo();
  for (int i = 4; i <= 6; i++) {
    snprintf(mockCat[i].tipo, sizeof mockCat[i].tipo, "movie");
    snprintf(mockCat[i].titulo, sizeof mockCat[i].titulo, "Halloween");
  }
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9002007");
  snprintf(mockCat[4].meta, sizeof mockCat[4].meta, "2007 · 109 min");
  snprintf(mockCat[5].imdb, sizeof mockCat[5].imdb, "tt9002018");
  snprintf(mockCat[5].meta, sizeof mockCat[5].meta, "2018 · 106 min");
  snprintf(mockCat[6].imdb, sizeof mockCat[6].imdb, "tt9001978");
  snprintf(mockCat[6].meta, sizeof mockCat[6].meta, "1978 · 91 min");
  mockCatN = 7;
  senseacao_resolver_local("Comparar Halloween 1978 e Halloween 2018", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt9001978"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt9002018"));
  popularCatalogo();
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9000004");
  snprintf(mockCat[4].tipo, sizeof mockCat[4].tipo, "movie");
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "Matrix Resurrections");
  mockCatN = 5;
  senseacao_resolver_local("Comparar Duna contra Matrix", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  senseacao_resolver_local("Comparar Matrix Resurrections e Duna", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt9000004"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt1160419"));
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "Duna vs Matrix");
  senseacao_resolver_local("Comparar Duna vs Matrix", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0133093"));
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "Versus");
  senseacao_resolver_local("Comparar Duna versus Matrix", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt0133093"));
  popularCatalogo();
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9000004");
  snprintf(mockCat[4].tipo, sizeof mockCat[4].tipo, "movie");
  snprintf(mockCat[4].titulo, sizeof mockCat[4].titulo, "Contra o Tempo");
  mockCatN = 5;
  senseacao_resolver_local("Contra", &r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos >= 1);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt9000004"));
  senseacao_resolver_local("Comparar Duna contra Matrix com Xyz", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos == 2);
  senseacao_resolver_local("Comparar Duna e Contra", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt9000004"));
  popularCatalogo();
  mockCat[4] = mockCat[0];
  snprintf(mockCat[4].imdb, sizeof mockCat[4].imdb, "tt9001984");
  snprintf(mockCat[4].meta, sizeof mockCat[4].meta, "1984 · 140 min");
  snprintf(mockCat[5].imdb, sizeof mockCat[5].imdb, "tt90001984");
  snprintf(mockCat[5].tipo, sizeof mockCat[5].tipo, "movie");
  snprintf(mockCat[5].titulo, sizeof mockCat[5].titulo, "1984");
  mockCatN = 6;
  senseacao_resolver_local("Comparar Duna e 1984", &r);
  assert(!strcmp(r.intencao, "comparar") && r.blocos[0].nTitulos >= 2);
  assert(!strcmp(r.blocos[0].titulos[0].imdb, "tt1160419"));
  assert(!strcmp(r.blocos[0].titulos[1].imdb, "tt90001984"));
  popularCatalogo();

  senseacao_resolver_local("Meu vídeo está travando", &r);
  assert(!strcmp(r.intencao, "diagnosticar"));
  /* O7-06 (wQKcx): sem player, a resposta e do palco e nao leva a pessoa embora */
  assert(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_DIAG && r.blocos[0].acaoTipo == SENSE_AC_NENHUMA);
  senseacao_resolver_local("Abrir o diagnóstico completo", &r);
  assert(r.blocos[0].tipo == SENSE_B_ACAO && r.blocos[0].acaoTipo == SENSE_AC_DIAGNOSTICAR);

  senseacao_resolver_local("Abrir central de controle", &r);
  assert(!strcmp(r.intencao, "abrir_central"));
  assert(r.blocos[0].tipo == SENSE_B_ACAO && r.blocos[0].acaoTipo == SENSE_AC_ABRIR_TELA);
  assert(!strcmp(r.blocos[0].acaoAlvo, "central"));

  // Fallback offline entende pedidos de catalogo em alemao e russo.
  senseacao_resolver_local("Kurze Science Fiction Filme", &r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos >= 2);
  senseacao_resolver_local("короткий фантастика фильм", &r);
  assert(!strcmp(r.intencao, "buscar") && r.blocos[0].nTitulos >= 2);

  // Sem par nao ha topo do catalogo: a resposta vazia diz o motivo.
  { static const struct { const char *f; int vazio; } V[] = {
      { "tenho 40 minutos livres hoje?", SENSE_VAZIO_NAO_SEI }, { "coloca na Globo por favor agora mesmo", SENSE_VAZIO_NAO_SEI },
      { "o que está passando agora na TV?", SENSE_VAZIO_NAO_SEI }, { "como troco de perfil?", SENSE_VAZIO_NAO_SEI },
      { "filmes com Tom Hanks", SENSE_VAZIO_SEM_PAR }, { "Xyzabc", SENSE_VAZIO_SEM_PAR },
      { "lembra daquele filme do cara preso no sonho?", SENSE_VAZIO_SEM_PAR },
      { "Criar fileira de xyzabc na Home", SENSE_VAZIO_SEM_PAR } };
    for (size_t i = 0; i < sizeof V / sizeof *V; i++) {
      senseacao_resolver_local(V[i].f, &r);
      if (r.vazio != V[i].vazio || strcmp(r.intencao, "buscar") || r.nBlocos != 1 || r.blocos[0].tipo != SENSE_B_TEXTO || r.blocos[0].nTitulos) {
        printf("FALHA \"%s\": vazio=%d intencao=%s titulos=%d\n", V[i].f, r.vazio, r.intencao, r.blocos[0].nTitulos);
        assert(0);
      }
    } }
  // Pedido vago e so tipo continuam ganhando titulos.
  senseacao_resolver_local("me recomenda alguma coisa", &r);
  assert(!r.vazio && r.blocos[0].nTitulos > 0);
  senseacao_resolver_local("quero ver um filme", &r);
  assert(!r.vazio && r.blocos[0].nTitulos > 0);
  // Palavra pela metade nao casa: «o que eu vejo» nao e «o que e».
  senseacao_resolver_local("o que eu vejo hoje?", &r);
  assert(strcmp(r.intencao, "responder_nuvio"));
  // Pergunta sobre titulo sem dizer qual nao responde com um qualquer.
  senseacao_resolver_local("quem dirige?", &r);
  assert(r.blocos[0].nTitulos == 0);
  // Negacao em frances e turco (que nega depois) tira o genero em vez de busca-lo.
  { static const char *const N[] = { "quelque chose sans horreur", "un film sans scènes d’horreur", "korku olmayan bir film", "etwas ohne horror" };
    int g = -1; char antes[sizeof mockCat[0].genero];
    for (int i = 0; i < mockCatN; i++) if (!strcmp(mockCat[i].tipo, "movie")) { g = i; break; }
    assert(g >= 0);
    memcpy(antes, mockCat[g].genero, sizeof antes);
    snprintf(mockCat[g].genero, sizeof mockCat[g].genero, "Horror");
    for (size_t i = 0; i < sizeof N / sizeof *N; i++) {
      senseacao_resolver_local(N[i], &r);
      assert(!r.vazio && r.blocos[0].nTitulos > 0);
      for (int t = 0; t < r.blocos[0].nTitulos; t++) assert(strcmp(r.blocos[0].titulos[t].imdb, mockCat[g].imdb));
    }
    memcpy(mockCat[g].genero, antes, sizeof antes); }
  // Lista sem titulo do assunto nasce vazia, sem enchimento.
  senseacao_resolver_local("Cria uma lista de xyzabc", &r);
  assert(!strcmp(r.intencao, "criar_lista") && r.blocos[0].nTitulos == 0);
  { int n = mockCatN; mockCatN = 0;
    senseacao_resolver_local("um suspense", &r);
    assert(r.vazio == SENSE_VAZIO_CARREGANDO);
    mockCatN = n; }

  puts("  local intents (Q&A, movie, search, compare, diag, open): ok");

  // 2. Criar lista com acento preservado + contexto + Undo
  mockConsent = FAROL_CONSENT_SO_TV;
  assert(senseacao_pedir("Quero filmes de ficção científica") > 0);
  esperarPronto(&r);
  SenseTitulo ctx[SENSE_TITULOS_MAX];
  assert(senseacao_titulos_ctx(ctx, SENSE_TITULOS_MAX) >= 2);

  assert(senseacao_pedir("Cria uma lista de ficção científica") > 0);
  esperarPronto(&r);
  assert(r.temUndo && r.undoDisponivel && !r.undoDesfeito);
  assert(sorg_n_categorias() == 1);
  assert(strstr(sorg_categoria_nome_id(sorg_categoria_id(0)), "Ficção científica") != NULL);
  assert(mockSalvos.salvo[0] == 1 || mockSalvos.salvo[1] == 1);
  assert(senseacao_desfazer() == 1);
  assert(sorg_n_categorias() == 0);
  assert(mockSalvos.salvo[0] == 0 && mockSalvos.salvo[1] == 0);

  // 3. Criar lembrete às 21h + Undo
  assert(senseacao_pedir("Me lembre às 21h de assistir Duna") > 0);
  esperarPronto(&r);
  assert(r.temUndo && mockLemN == 1);
  assert(strstr(mockAvisoCurto, "21:00") != NULL);
  assert(senseacao_desfazer() == 1);
  assert(mockLemN == 0);

  // 4. Criar fileira na Home + Undo
  assert(senseacao_pedir("Cria uma fileira de suspense na Home") > 0);
  esperarPronto(&r);
  assert(r.temUndo && mockFileiraAtiva == 1);
  assert(strstr(mockFileiraTitulo, "Suspense") != NULL);
  mockFalhaRemoverFileira = 1;
  assert(senseacao_desfazer() == 0 && mockFileiraAtiva);
  esperarPronto(&r);
  assert(r.undoDisponivel && !r.undoDesfeito);
  assert(!strcmp(r.fala, "Falha ao gravar."));
  mockFalhaRemoverFileira = 0;
  assert(senseacao_desfazer() == 1);
  assert(mockFileiraAtiva == 0);

  // 5. Mudar ajuste (toggle e cor) + Undo
  mockDvLigado = 0;
  assert(senseacao_pedir("Ativar Dolby Vision") > 0);
  esperarPronto(&r);
  assert(mockDvLigado == 1 && r.temUndo);
  assert(senseacao_desfazer() == 1);
  assert(mockDvLigado == 0);

  mockCorAtual = 0;
  mockTemaCor = 0;
  assert(senseacao_pedir("Mudar cor de destaque para azul") > 0);
  esperarPronto(&r);
  assert(mockCorAtual == 1 && r.temUndo);
  assert(senseacao_desfazer() == 1);
  assert(mockCorAtual == 0);

  // Undo reverte uma ação, não todo o histórico.
  assert(senseacao_pedir("Mudar cor de destaque para azul") > 0);
  esperarPronto(&r);
  assert(mockCorAtual == 1);
  assert(senseacao_pedir("Mudar cor de destaque para verde") > 0);
  esperarPronto(&r);
  assert(mockCorAtual == 2);
  assert(senseacao_desfazer() == 1);
  assert(mockCorAtual == 1);
  assert(senseacao_desfazer() == 0);

  mockCorAtual = -1; // Ajustes retorna -1 para um tema dinâmico, como "Da arte".
  mockTemaCor = 12;
  assert(senseacao_pedir("Mudar cor de destaque para verde") > 0);
  esperarPronto(&r);
  assert(mockCorAtual == 2 && r.temUndo);
  assert(senseacao_desfazer() == 1);
  assert(mockCorAtual == -1 && mockTemaCor == 12);

  assert(senseacao_pedir("Mudar cor de destaque") > 0);
  esperarPronto(&r);
  assert(mockCorAtual == 0 && mockTemaCor == 0);
  assert(senseacao_desfazer() == 1);
  assert(mockCorAtual == -1 && mockTemaCor == 12);

  puts("  execucao imediata + Desfazer (lista, lembrete, fileira, ajuste): ok");

  // 6. Bloqueio em perfil infantil / travado
  mockInfantil = 1;
  mockDvLigado = 0;
  assert(senseacao_pedir("Ativar Dolby Vision") > 0);
  esperarPronto(&r);
  assert(mockDvLigado == 0 && r.blocos[0].acaoBloqueada == 1 && !r.temUndo);

  mockInfantil = 0;
  mockTravado = 1;
  assert(senseacao_pedir("Cria uma lista de ação") > 0);
  esperarPronto(&r);
  assert(sorg_n_categorias() == 0 && r.blocos[0].acaoBloqueada == 1);
  mockTravado = 0;

  // 7. Portoes de privacidade: sem consentimento, infantil, seguro, offline = 0 HTTP
  mockHttpChamadas = 0;
  mockConsent = FAROL_CONSENT_NAO_PERGUNTADO;
  senseacao_pedir("Como configurar legendas?");
  esperarPronto(&r);
  assert(mockHttpChamadas == 0);

  mockConsent = FAROL_CONSENT_SIM;
  mockInfantil = 1;
  senseacao_pedir("Como configurar legendas?");
  esperarPronto(&r);
  assert(mockHttpChamadas == 0);
  mockInfantil = 0;

  mockOffline = 1;
  senseacao_pedir("Como configurar legendas?");
  esperarPronto(&r);
  assert(mockHttpChamadas == 0);
  mockOffline = 0;

  // 8. Resposta JSON do servidor e parse completo + execucao de acao remota
  snprintf(mockHttpCorpo, sizeof mockHttpCorpo,
           "{\"ok\":1,\"intencao\":\"criar_fileira\",\"titulo\":\"Fileira criada\",\"subtitulo\":\"Ficcao pronta na Home\","
           "\"blocos\":[{\"tipo\":\"acao\",\"subtipo\":\"fileira\",\"nome\":\"Espaco\",\"itens\":[{\"imdb\":\"tt1160419\",\"tipo\":\"movie\",\"titulo\":\"Duna\",\"ano\":2021,\"nota\":84}]},"
           "{\"tipo\":\"texto\",\"titulo\":\"Dica\",\"corpo\":\"Voce pode reorganizar nos Ajustes.\"}],"
           "\"sugestoes\":[\"Comparar top 3\"]}");
  assert(senseacao_pedir("Cria uma fileira sobre espaco na Home") > 0);
  esperarPronto(&r);
  assert(mockHttpChamadas == 1 && r.usouServidor == 1);
  assert(mockFileiraAtiva == 1 && !strcmp(mockFileiraTitulo, "Espaco"));
  assert(r.temUndo && senseacao_desfazer() == 1 && mockFileiraAtiva == 0);

  // 9. Resposta invalida do servidor cai para fallback local sem erro
  snprintf(mockHttpCorpo, sizeof mockHttpCorpo, "INVALIDO{{{");
  assert(senseacao_pedir("Como configurar legendas?") > 0);
  esperarPronto(&r);
  assert(r.usouServidor == 0 && !strcmp(r.intencao, "responder_nuvio"));

  // Quando a origem é o fallback do servidor, o relógio é interpretado pela TV.
  snprintf(mockHttpCorpo, sizeof mockHttpCorpo,
           "{\"ok\":1,\"origem\":\"local\",\"intencao\":\"buscar\","
           "\"blocos\":[{\"tipo\":\"texto\",\"titulo\":\"Sense\",\"corpo\":\"Fallback\"}]}");
  mockDvLigado = 0;
  assert(senseacao_pedir("ligar o relógio") > 0);
  esperarPronto(&r);
  assert(mockRelogio == 1 && mockDvLigado == 0 && r.blocos[0].acaoExecutada);

  mockDvLigado = 1;
  assert(senseacao_pedir("desligar Dolby Vision") > 0);
  esperarPronto(&r);
  assert(mockRelogio == 1 && mockDvLigado == 0 && r.blocos[0].acaoExecutada);

  const char *ajusteFallback =
      "{\"ok\":1,\"origem\":\"local\",\"intencao\":\"mudar_ajuste\","
      "\"blocos\":[{\"tipo\":\"acao\",\"subtipo\":\"ajuste\",\"chave_ajuste\":\"%s\",\"valor\":\"desligar\"}]}";
  senseacao_resolver_local("disable Dolby Vision", &r);
  assert(strcmp(r.intencao, "mudar_ajuste"));
  mockDvLigado = 1;
  snprintf(mockHttpCorpo, sizeof mockHttpCorpo, ajusteFallback, "dolbyVision");
  assert(senseacao_pedir("disable Dolby Vision") > 0);
  esperarPronto(&r);
  assert(r.usouServidor && !strcmp(r.intencao, "mudar_ajuste") &&
         r.blocos[0].acaoExecutada && mockDvLigado == 0);

  mockDvLigado = 1;
  snprintf(mockHttpCorpo, sizeof mockHttpCorpo, ajusteFallback, "chaveDesconhecida");
  assert(senseacao_pedir("disable Dolby Vision") > 0);
  esperarPronto(&r);
  assert(!r.usouServidor && strcmp(r.intencao, "mudar_ajuste") && mockDvLigado == 1);
  mockDvLigado = 0;

  const char *semChave =
      "{\"ok\":1,\"intencao\":\"mudar_ajuste\",\"blocos\":[{\"tipo\":\"acao\",\"subtipo\":\"ajuste\"}]}";
  assert(senseacao_parsear_resposta(semChave, strlen(semChave), &r));
  assert(!senseacao_executar_acao(&r) && mockDvLigado == 0);

  mockFalhaAjuste = 1;
  senseacao_resolver_local("ligar Dolby Vision", &r);
  assert(!senseacao_executar_acao(&r) && !r.blocos[0].acaoExecutada && mockDvLigado == 0);

  senseacao_encerrar();
  puts("  privacidade, bloqueio infantil, parse JSON, servidor e fallback: ok");
  return 0;
}
#endif
