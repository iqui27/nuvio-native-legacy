#ifdef GRUPO_TESTE_SESSAO
/* Cliente e fio reais. Nenhum modulo de rede, perfil ou catalogo e linkado. */
#include "../src/grupo.c"
#include <unistd.h>
#endif

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "grupo.h"

#ifdef GRUPO_TESTE_SESSAO

static pthread_t principal;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t mudou = PTHREAD_COND_INITIALIZER;
static int enviados, liberados, concluidos, cancelados, abriu, fechou;
static int reterToken, tokenPendente;
static uint64_t perfil = 1;
static CatItem filme = { .imdb = "tt0000001", .tipo = "movie" };

const char *i18n(const char *s) { return s; }
int cat_n(void) { return 1; }
const CatItem *cat_item(int i) { assert(i == 0); return &filme; }
int perfil_infantil_ativo(void) { return 0; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int perfis_ativo(void) { return 1; }
int perfis_precisa_escolher(void) { return 0; }
uint64_t perfis_sessao_geracao(void) { return __atomic_load_n(&perfil, __ATOMIC_ACQUIRE); }
int perfis_sessao_atual(uint64_t g) { return g == perfis_sessao_geracao(); }
size_t nv_rec_url_copiar(char *dst, size_t n) {
  return (size_t)snprintf(dst, n, "https://grupo.invalid");
}
const char *recomenda_meu_id(void) { return "eu"; }
const char *recomenda_meu_nome(void) { return "Teste"; }
int recomenda_ativo(void) { return 0; }
int recomenda_cabecalhos(const char **cab, char *aut, size_t na, char *via, size_t nv,
                         char *pf, size_t np) { assert(0); return 0; }
int sessao_logada(void) { return 1; }
int sessao_token_copiar(char *dst, size_t n) {
  assert(!pthread_equal(principal, pthread_self()));
  pthread_mutex_lock(&trava);
  if (reterToken) {
    tokenPendente = 1;
    pthread_cond_broadcast(&mudou);
    while (reterToken) pthread_cond_wait(&mudou, &trava);
  }
  pthread_mutex_unlock(&trava);
  return snprintf(dst, n, "sintetico") > 0;
}

struct DiscordWs { int ativo; };
static DiscordWs conexao;
DiscordWs *dws_abrir(const char *url) {
  assert(!conexao.ativo && strstr(url, "wss://grupo.invalid/grupo/ws?b="));
  ++abriu;
  conexao.ativo = 1;
  return &conexao;
}
int dws_estado(DiscordWs *w) { assert(w->ativo); return DWS_ABERTO; }
char *dws_receber(DiscordWs *w) { assert(w->ativo); return NULL; }
int dws_enviar(DiscordWs *w, const char *msg) { assert(w->ativo && msg[0]); return 0; }
void dws_fechar(DiscordWs *w) { assert(w->ativo); ++fechou; w->ativo = 0; }

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  char resposta[256];
  const char *titulo = strstr(p->corpo, "\"titulo\":\"");
  assert(!pthread_equal(principal, pthread_self()));
  assert(!strcmp(p->metodo, "POST") && !strcmp(p->url, "https://grupo.invalid/v1/grupo"));
  assert(!strcmp(p->cabecalhos[0], "Authorization: Bearer sintetico"));
  assert(!strcmp(p->cabecalhos[2], "X-Nuvio-Perfil: 1"));
  assert(titulo);
  titulo += strlen("\"titulo\":\"");
  pthread_mutex_lock(&trava);
  int vez = ++enviados;
  pthread_cond_broadcast(&mudou);
  while (liberados < vez) pthread_cond_wait(&mudou, &trava);
  pthread_mutex_unlock(&trava);
  /* A rede pode terminar com 200 mesmo depois de solicitada a interrupcao. */
  assert(p->parar);
  int cancelado = p->parar(p->parar_usuario);
  pthread_mutex_lock(&trava);
  if (cancelado) ++cancelados;
  ++concluidos;
  pthread_cond_broadcast(&mudou);
  pthread_mutex_unlock(&trava);
  snprintf(resposta, sizeof resposta, "{\"id\":\"%c\",\"codigo\":\"482913\","
           "\"web\":\"https://grupo.invalid\",\"bilhete\":\"%c\"}", *titulo, *titulo);
  r->status = 200;
  r->corpo = strdup(resposta);
  assert(r->corpo);
  r->n_corpo = strlen(r->corpo);
  return REDE_OK;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); }

static void abrir(char titulo) {
  snprintf(filme.titulo, sizeof filme.titulo, "%c", titulo);
  grupo_abrir_sessao();
}
static void aguardar(const int *contador, int valor) {
  pthread_mutex_lock(&trava);
  while (*contador < valor) pthread_cond_wait(&mudou, &trava);
  pthread_mutex_unlock(&trava);
}
static void definir(int *contador, int valor) {
  pthread_mutex_lock(&trava);
  *contador = valor;
  pthread_cond_broadcast(&mudou);
  pthread_mutex_unlock(&trava);
}
static void aguardar_resposta_pronta(void) {
  for (;;) {
    pthread_mutex_lock(&C.mtx);
    int pronta = C.resp.corpo != NULL;
    pthread_mutex_unlock(&C.mtx);
    if (pronta) return;
    nanosleep(&(struct timespec){0, 1000000}, NULL);
  }
}

int main(void) {
  char imdb[GR_IMDB_MAX], titulo[GR_TITULO_MAX], codigo[GR_CODIGO_MAX];
  alarm(10); /* Falha se fechar/reabrir esperar a rede na thread principal. */
  principal = pthread_self();

  /* A em voo, B ainda na fila. Somente C pode conectar. */
  abrir('A');
  aguardar(&enviados, 1);
  snprintf(codigo, sizeof codigo, "%s", grupo_motor()->codigo);
  grupo_fechar_sessao();
  abrir('B');
  assert(strcmp(codigo, grupo_motor()->codigo));
  abrir('C');
  definir(&liberados, 1);
  aguardar(&enviados, 2);
  grupo_atualizar(0);
  assert(!grupo_motor()->grupoId[0] && !abriu && grupo_offline_fallback());
  assert(cancelados == 1);
  definir(&liberados, 2);
  aguardar_resposta_pronta();
  grupo_atualizar(1);
  assert(abriu == 1 && !strcmp(grupo_motor()->grupoId, "C") && grupo_conectado());
  assert(grupo_abrir_votacao() && grupo_votar(GR_VOTO_TOPO));
  assert(grupo_pedir_assistir());
  assert(grupo_consumir_assistir(imdb, sizeof imdb, titulo, sizeof titulo));
  assert(!strcmp(imdb, filme.imdb) && !strcmp(titulo, "C"));
  assert(!grupo_consumir_assistir(imdb, sizeof imdb, titulo, sizeof titulo));
  assert(grupo_pedir_assistir());
  grupo_fechar_sessao();
  assert(fechou == 1 && !grupo_conectado() && !grupo_motor()->pediuAssistir);
  assert(!grupo_consumir_assistir(imdb, sizeof imdb, titulo, sizeof titulo));
  assert(!grupo_pedir_assistir());

  /* Resposta pronta, antes de o quadro a consumir: reabrir ou trocar perfil. */
  abrir('D');
  definir(&liberados, 3);
  aguardar_resposta_pronta();
  abrir('E');
  aguardar(&enviados, 4);
  grupo_atualizar(2);
  assert(!grupo_motor()->grupoId[0] && abriu == 1);
  definir(&liberados, 4);
  aguardar_resposta_pronta();
  __atomic_add_fetch(&perfil, 1, __ATOMIC_RELEASE);
  assert(!grupo_abrir_votacao());
  grupo_atualizar(3);
  assert(!grupo_motor()->grupoId[0] && abriu == 1);

  /* Perfil muda com o mesmo indice durante o POST e com acao local pendente. */
  abrir('F');
  aguardar(&enviados, 5);
  assert(grupo_abrir_votacao() && grupo_votar(GR_VOTO_TOPO));
  assert(grupo_pedir_assistir());
  __atomic_add_fetch(&perfil, 1, __ATOMIC_RELEASE);
  assert(!grupo_consumir_assistir(imdb, sizeof imdb, titulo, sizeof titulo));
  assert(!grupo_pedir_assistir());
  definir(&liberados, 5);
  aguardar(&concluidos, 5);
  assert(cancelados == 2);
  grupo_atualizar(4);
  assert(!grupo_motor()->pediuAssistir && !grupo_motor()->grupoId[0] && abriu == 1);

  /* Fechar durante renovacao: nem enviar o POST anterior com o token novo. */
  definir(&reterToken, 1);
  abrir('G');
  aguardar(&tokenPendente, 1);
  grupo_fechar_sessao();
  abrir('H');
  definir(&reterToken, 0);
  definir(&liberados, 6);
  aguardar_resposta_pronta();
  grupo_atualizar(5);
  assert(abriu == 2 && !strcmp(grupo_motor()->grupoId, "H") && grupo_conectado());
  assert(!grupo_consumir_assistir(imdb, sizeof imdb, titulo, sizeof titulo));
  grupo_encerrar();
  assert(fechou == 2 && enviados == 6 && cancelados == 2);
  alarm(0);
  puts("OK Grupo: isolamento de abertura, perfil, autenticacao, POST, WS e pedido de assistir");
  return 0;
}

#elif defined(GRUPO_MOTOR_PURO)

static GrupoCarta fazer_carta(const char *imdb, const char *titulo, int ano,
                              const char *durLabel, const char *gen,
                              int tipo, int durMin, unsigned climas, int extra) {
  GrupoCarta c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", imdb);
  snprintf(c.titulo, sizeof c.titulo, "%s", titulo);
  c.ano = ano;
  snprintf(c.durLabel, sizeof c.durLabel, "%s", durLabel);
  snprintf(c.generos, sizeof c.generos, "%s", gen);
  snprintf(c.pitch, sizeof c.pitch, "Sinopse de teste para %s.", titulo);
  snprintf(c.motivo, sizeof c.motivo, "%s", extra ? "Sugestão extra da noite" : "Do seu catálogo");
  snprintf(c.notaStr, sizeof c.notaStr, "8,4 ★");
  c.tipo = tipo;
  c.durMin = durMin;
  c.climas = climas;
  c.extra = extra;
  return c;
}

static void semear_motor(GrupoMotor *m, uint32_t semente) {
  GrupoCarta c;
  grupo_motor_iniciar(m, semente);
  grupo_motor_definir_codigo(m, "482913");
  grupo_motor_definir_membro_eu(m, "tv1", "Henrique", "", "Na TV");

  c = fazer_carta("tt2543164", "A Chegada", 2016, "1h56", "Ficção / Drama",
                  GR_TIPO_FILMES, 116, GR_CLIMA_PENSAR, 0);
  assert(grupo_motor_adicionar_pool(m, &c) == 1);

  c = fazer_carta("tt15239678", "Duna: Parte Dois", 2024, "2h46", "Ficção / Aventura",
                  GR_TIPO_FILMES, 166, GR_CLIMA_EPICO, 0);
  assert(grupo_motor_adicionar_pool(m, &c) == 1);

  c = fazer_carta("tt11280740", "Ruptura", 2022, "2 temps.", "Ficção / Suspense",
                  GR_TIPO_SERIES, 240, GR_CLIMA_PENSAR | GR_CLIMA_TENSO, 0);
  assert(grupo_motor_adicionar_pool(m, &c) == 1);

  c = fazer_carta("tt0477348", "Onde os Fracos Não Têm Vez", 2007, "2h02", "Crime / Suspense",
                  GR_TIPO_FILMES, 122, GR_CLIMA_TENSO, 0);
  assert(grupo_motor_adicionar_pool(m, &c) == 1);

  c = fazer_carta("tt0816692", "Interestelar", 2014, "2h49", "Ficção / Drama",
                  GR_TIPO_FILMES, 169, GR_CLIMA_EPICO | GR_CLIMA_PENSAR, 1);
  assert(grupo_motor_adicionar_sugestao(m, &c) == 1);

  c = fazer_carta("tt27995114", "Black Doves", 2024, "6 ep.", "Suspense",
                  GR_TIPO_SERIES, 240, GR_CLIMA_TENSO, 1);
  assert(grupo_motor_adicionar_sugestao(m, &c) == 1);
}

static void teste_filtros_e_pilha_vazia(void) {
  GrupoMotor m;
  GrupoFiltro f = { GR_TIPO_SERIES, GR_DUR_QUALQUER, GR_CLIMA_LEVE };
  int i;

  semear_motor(&m, 11u);
  assert(m.nPilha == 4);

  /* Combinacao sem titulos compativeis NAO repoe excluidos */
  grupo_motor_aplicar_filtro(&m, f);
  assert(m.nPilha == 0);
  assert(grupo_motor_abrir_votacao(&m) == 0);

  /* Filtro restrito so mantem series compativeis */
  f.climas = GR_CLIMA_TENSO;
  grupo_motor_aplicar_filtro(&m, f);
  assert(m.nPilha == 1);
  assert(strcmp(m.pilha[0].imdb, "tt11280740") == 0);
  for (i = 0; i < m.nPilha; i++)
    assert(m.pilha[i].tipo == GR_TIPO_SERIES);

  grupo_motor_limpar_filtros(&m);
  assert(m.nPilha == 4);
}

static void teste_sugerir_titulo(void) {
  GrupoMotor m;
  GrupoFiltro f = { GR_TIPO_SERIES, GR_DUR_QUALQUER, GR_CLIMA_QUALQUER };
  int i, achou = 0;

  semear_motor(&m, 22u);
  grupo_motor_aplicar_filtro(&m, f);
  assert(m.nPilha == 1);

  /* Sugerir filme sob filtro de series deve adaptar o filtro para manter consistencia */
  assert(grupo_motor_sugerir(&m, 0) == 1);
  for (i = 0; i < m.nPilha; i++) {
    if (strcmp(m.pilha[i].imdb, "tt0816692") == 0) achou++;
  }
  assert(achou == 1);

  /* Nao duplica se sugerir novamente o mesmo titulo */
  assert(grupo_motor_sugerir(&m, 0) == 1);
  achou = 0;
  for (i = 0; i < m.nPilha; i++) {
    if (strcmp(m.pilha[i].imdb, "tt0816692") == 0) achou++;
  }
  assert(achou == 1);
}

static void teste_teto_super_voto(void) {
  GrupoMotor m;
  int idxAna;

  semear_motor(&m, 33u);
  idxAna = grupo_motor_adicionar_membro(&m, "cel1", "Ana", "", "No celular", 1);
  assert(idxAna == 1);
  assert(grupo_motor_abrir_votacao(&m) == 1);
  assert(m.fase == GR_VOTANDO);

  /* Local usa seu unico Super-voto na carta 0 */
  assert(grupo_motor_super_disponivel(&m) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_SUPER) == 1);
  assert(grupo_motor_super_disponivel(&m) == 0);
  assert(m.cartaAtual == 1);

  /* Segundo Super-voto na mesma rodada deve ser bloqueado */
  assert(grupo_motor_votar(&m, GR_VOTO_SUPER) == 0);
  assert(m.cartaAtual == 1);

  /* Colega tambem tem teto de 1 Super-voto por rodada */
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 0, GR_VOTO_SUPER) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 1, GR_VOTO_SUPER) == 0);

  /* Voltar para carta 0 reembolsa o Super-voto */
  assert(grupo_motor_voltar_voto(&m) == 1);
  assert(m.cartaAtual == 0);
  assert(grupo_motor_super_disponivel(&m) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_super_disponivel(&m) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_SUPER) == 1);
  assert(grupo_motor_super_disponivel(&m) == 0);
}

static void teste_voto_secreto_e_revelacao(void) {
  GrupoMotor m;
  int idxAna;

  semear_motor(&m, 44u);
  idxAna = grupo_motor_adicionar_membro(&m, "cel1", "Ana", "", "No celular", 1);
  assert(idxAna == 1);
  assert(grupo_motor_abrir_votacao(&m) == 1);

  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 0, GR_VOTO_SUPER) == 1);

  /* Sigilo estrito antes do fechamento */
  assert(m.fase == GR_VOTANDO);
  assert(grupo_motor_votos_revelados(&m) == 0);
  assert(grupo_motor_pontos_carta(&m, 0) == -1);
  assert(grupo_motor_voto_membro_visivel(&m, idxAna, 0) == 0);
  assert(grupo_motor_voto_membro_visivel(&m, 0, 0) == GR_VOTO_TOPO);
  assert(m.membros[idxAna].pos == 1);

  assert(grupo_motor_fechar_votacao(&m) == 1);
  assert(grupo_motor_votos_revelados(&m) == 1);
  assert(grupo_motor_pontos_carta(&m, 0) == 3); /* 1 (topo) + 2 (super) */
  assert(grupo_motor_voto_membro_visivel(&m, idxAna, 0) == GR_VOTO_SUPER);
}

static void teste_vencedor_promocao_watch_together(void) {
  GrupoMotor m;
  int idxAna, runner;
  char imdb[GR_IMDB_MAX], tit[GR_TITULO_MAX];

  semear_motor(&m, 55u);
  idxAna = grupo_motor_adicionar_membro(&m, "cel1", "Ana", "", "No celular", 1);
  assert(grupo_motor_abrir_votacao(&m) == 1);

  /* Carta 0 recebe Super + Topo (4 pts, unanime). Carta 1 recebe Topo + Topo (2 pts, unanime). */
  assert(grupo_motor_votar(&m, GR_VOTO_SUPER) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_PASSO) == 1);

  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 0, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 1, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 2, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 3, GR_VOTO_PASSO) == 1);

  assert(m.fase == GR_MATCH);
  assert(m.vencedorIdx == 0);
  assert(m.unanime == 1);
  assert(m.nRunners >= 1);
  runner = m.runners[0];
  assert(runner == 1);

  /* Promover alternativa e verificar evento unico com titulo/imdb promovidos */
  assert(grupo_motor_promover(&m, runner) == 1);
  assert(m.vencedorIdx == 1);
  assert(grupo_motor_pedir_assistir(&m) == 1);

  memset(imdb, 0, sizeof imdb);
  memset(tit, 0, sizeof tit);
  assert(grupo_motor_consumir_assistir(&m, imdb, sizeof imdb, tit, sizeof tit) == 1);
  assert(strcmp(imdb, "tt15239678") == 0);
  assert(strcmp(tit, "Duna: Parte Dois") == 0);
  assert(grupo_motor_consumir_assistir(&m, imdb, sizeof imdb, tit, sizeof tit) == 0);
}

static void teste_desempate_justo_deterministico_travado(void) {
  GrupoMotor m;
  int idxAna, travado, winsA = 0, winsB = 0;
  uint32_t s;

  semear_motor(&m, 12345u);
  idxAna = grupo_motor_adicionar_membro(&m, "cel1", "Ana", "", "No celular", 1);
  assert(grupo_motor_abrir_votacao(&m) == 1);

  /* Empate perfeito no topo: carta 0 e carta 1 com 2 pontos cada */
  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_PASSO) == 1);

  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 0, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 1, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 2, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 3, GR_VOTO_PASSO) == 1);

  assert(m.fase == GR_DESEMPATE);
  assert(m.desempate.idxA == 0);
  assert(m.desempate.idxB == 1);
  assert(m.desempate.sorteadoIdx == -1);

  /* Sorteio justo trava o resultado: re-chamar NUNCA alterna */
  assert(grupo_motor_sortear_desempate(&m, 777u) == 1);
  travado = m.desempate.sorteadoIdx;
  assert(travado == 0 || travado == 1);
  assert(m.fase == GR_MATCH);
  assert(m.vencedorIdx == travado);

  assert(grupo_motor_sortear_desempate(&m, 999999u) == 1);
  assert(m.desempate.sorteadoIdx == travado);
  assert(m.vencedorIdx == travado);

  /* Justica estatistica em 256 sementes */
  for (s = 1u; s <= 256u; s++) {
    GrupoMotor tmp;
    int ia;
    semear_motor(&tmp, s);
    ia = grupo_motor_adicionar_membro(&tmp, "cel1", "Ana", "", "No celular", 1);
    assert(grupo_motor_abrir_votacao(&tmp) == 1);
    assert(grupo_motor_votar(&tmp, GR_VOTO_TOPO) == 1);
    assert(grupo_motor_votar(&tmp, GR_VOTO_TOPO) == 1);
    assert(grupo_motor_votar(&tmp, GR_VOTO_PASSO) == 1);
    assert(grupo_motor_votar(&tmp, GR_VOTO_PASSO) == 1);
    assert(grupo_motor_registrar_voto_membro(&tmp, ia, 0, GR_VOTO_TOPO) == 1);
    assert(grupo_motor_registrar_voto_membro(&tmp, ia, 1, GR_VOTO_TOPO) == 1);
    assert(grupo_motor_registrar_voto_membro(&tmp, ia, 2, GR_VOTO_PASSO) == 1);
    assert(grupo_motor_registrar_voto_membro(&tmp, ia, 3, GR_VOTO_PASSO) == 1);
    assert(tmp.fase == GR_DESEMPATE);
    assert(grupo_motor_sortear_desempate(&tmp, s * 2654435761u) == 1);
    if (tmp.desempate.sorteadoIdx == 0) winsA++;
    else if (tmp.desempate.sorteadoIdx == 1) winsB++;
    else assert(0);
  }
  assert(winsA >= 80 && winsB >= 80);

  /* Escolha manual no desempate tambem resolve e trava */
  semear_motor(&m, 88u);
  idxAna = grupo_motor_adicionar_membro(&m, "cel1", "Ana", "", "No celular", 1);
  assert(grupo_motor_abrir_votacao(&m) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_votar(&m, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 0, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 1, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 2, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_registrar_voto_membro(&m, idxAna, 3, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_desempate_escolher(&m, 1) == 1);
  assert(m.fase == GR_MATCH);
  assert(m.vencedorIdx == 1);
}

static void teste_qr_url_e_json_http_ws(void) {
  GrupoMotor m;
  char qr[256], ws[384], bil[256], json[4096];
  const char *postResp =
      "{\"id\":\"grp_99\",\"codigo\":\"912345\",\"web\":\"https://juntos.nuvio.tv\","
      "\"bilhete\":\"tok_abc123\"}";
  const char *wsJoin =
      "{\"t\":\"membro\",\"id\":\"cel2\",\"nome\":\"Lucas\",\"dispositivo\":\"Celular\",\"on\":1}";
  const char *wsPos =
      "{\"t\":\"progresso\",\"id\":\"cel2\",\"pos\":4294967296}";
  const char *wsVoto =
      "{\"t\":\"voto\",\"id\":\"cel2\",\"imdb\":\"tt2543164\",\"voto\":2}";
  const char *wsFechar =
      "{\"t\":\"resultado\",\"sorteado\":\"tt15239678\"}";

  grupo_motor_qr_url_de("", "482913", qr, sizeof qr);
  assert(strcmp(qr, "https://nuvio.app/g/482913") == 0);
  grupo_motor_qr_url_de("https://juntos.exemplo.org/", "482913", qr, sizeof qr);
  assert(strcmp(qr, "https://juntos.exemplo.org/g/482913") == 0);

  semear_motor(&m, 99u);
  assert(grupo_motor_gerar_criar_json(&m, json, sizeof json) == 1);
  assert(strstr(json, "\"pilha\"") != NULL);
  assert(strstr(json, "tt2543164") != NULL);

  assert(grupo_motor_receber_post_json(&m, postResp, strlen(postResp),
                                       ws, sizeof ws, bil, sizeof bil) == 1);
  assert(strcmp(m.codigo, "912345") == 0);
  assert(strcmp(m.qrUrl, "https://juntos.nuvio.tv/g/912345") == 0);
  assert(strcmp(ws, "wss://juntos.nuvio.tv/grupo/ws?b=tok_abc123") == 0);
  assert(m.offlineFallback == 0);

  assert(grupo_motor_abrir_votacao(&m) == 1);
  assert(grupo_motor_receber_ws(&m, wsJoin, strlen(wsJoin)) == 1);
  assert(m.nMembros == 2);
  assert(grupo_motor_receber_ws(&m, wsPos, strlen(wsPos)) == 1);
  assert(m.membros[1].pos == INT_MAX);
  assert(grupo_motor_receber_ws(&m, wsVoto, strlen(wsVoto)) == 1);
  assert(grupo_motor_voto_membro_visivel(&m, 1, 0) == 0); /* ainda secreto! */
  assert(grupo_motor_receber_ws(&m, wsFechar, strlen(wsFechar)) == 1);
  assert(m.fase == GR_MATCH);
  assert(m.desempate.sorteadoIdx == 1);
  assert(m.vencedorIdx == 1);
}

int main(void) {
  teste_filtros_e_pilha_vazia();
  teste_sugerir_titulo();
  teste_teto_super_voto();
  teste_voto_secreto_e_revelacao();
  teste_vencedor_promocao_watch_together();
  teste_desempate_justo_deterministico_travado();
  teste_qr_url_e_json_http_ws();
  printf("OK grupo_onda5 motor puro (7 suites)\n");
  return 0;
}

#else /* !GRUPO_MOTOR_PURO: teste completo UI + SDL2 + GLES2 */

#include <SDL2/SDL.h>
#include <GLES2/gl2.h>
#include <stdlib.h>
#include "grupoui.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "ajustes.h"

void testar(int s) { (void)s; }

static SDL_Window *W;
static SDL_GLContext CTX;

static void enviar_tecla(SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(sym);
  assert(grupoui_evento_sdl(&e));
  e.type = SDL_KEYUP;
  grupoui_evento_sdl(&e);
}

static void desenhar_quadro(float dt, Uint32 agora, int validarPixels) {
  GLenum err;
  unsigned char px[4 * 4 * 4];
  int soma = 0, i;

  gfx_novo_quadro();
  glViewport(0, 0, 1920, 1080);
  glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  grupoui_atualizar(dt, agora);
  grupoui_desenhar(agora);

  err = glGetError();
  assert(err == GL_NO_ERROR);

  if (validarPixels) {
    glReadPixels(960, 540, 4, 4, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (i = 0; i < 4 * 4 * 4; i++) soma += px[i];
    assert(soma > 0);
  }
  SDL_GL_SwapWindow(W);
}

static void semear_ui(void) {
  GrupoMotor *m = grupoui_teste_motor_mut();
  GrupoCarta c;
  m->nPool = 0;
  m->nSugestoes = 0;
  m->nPilha = 0;

  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt2543164");
  snprintf(c.titulo, sizeof c.titulo, "A Chegada");
  c.ano = 2016;
  snprintf(c.durLabel, sizeof c.durLabel, "1h56");
  snprintf(c.generos, sizeof c.generos, "Ficção / Drama");
  snprintf(c.notaStr, sizeof c.notaStr, "8,0 ★");
  snprintf(c.pitch, sizeof c.pitch, "Linguista investiga naves desconhecidas.");
  snprintf(c.motivo, sizeof c.motivo, "Bem avaliado");
  c.tipo = GR_TIPO_FILMES;
  c.durMin = 116;
  c.climas = GR_CLIMA_PENSAR;
  grupo_motor_adicionar_pool(m, &c);

  snprintf(c.imdb, sizeof c.imdb, "tt15239678");
  snprintf(c.titulo, sizeof c.titulo, "Duna: Parte Dois");
  c.ano = 2024;
  snprintf(c.durLabel, sizeof c.durLabel, "2h46");
  snprintf(c.generos, sizeof c.generos, "Ficção / Épico");
  c.climas = GR_CLIMA_EPICO;
  c.durMin = 166;
  grupo_motor_adicionar_pool(m, &c);

  snprintf(c.imdb, sizeof c.imdb, "tt11280740");
  snprintf(c.titulo, sizeof c.titulo, "Ruptura");
  c.ano = 2022;
  snprintf(c.durLabel, sizeof c.durLabel, "2 temps.");
  snprintf(c.generos, sizeof c.generos, "Suspense / Ficção");
  c.tipo = GR_TIPO_SERIES;
  c.durMin = 240;
  c.climas = GR_CLIMA_PENSAR | GR_CLIMA_TENSO;
  grupo_motor_adicionar_pool(m, &c);

  snprintf(c.imdb, sizeof c.imdb, "tt0816692");
  snprintf(c.titulo, sizeof c.titulo, "Interestelar");
  c.ano = 2014;
  snprintf(c.durLabel, sizeof c.durLabel, "2h49");
  snprintf(c.generos, sizeof c.generos, "Ficção / Drama");
  c.tipo = GR_TIPO_FILMES;
  c.durMin = 169;
  c.climas = GR_CLIMA_EPICO | GR_CLIMA_PENSAR;
  c.extra = 1;
  grupo_motor_adicionar_sugestao(m, &c);

  grupo_motor_limpar_filtros(m);
  grupo_motor_adicionar_membro(m, "cel_ana", "Ana", "", "No celular", 1);
}

int main(void) {
  char cod[16], qrUrl[256], imdb[GR_IMDB_MAX], tit[GR_TITULO_MAX];
  int aberta, mIdx, travado, i;
  GrupoMotor *m;

  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

  W = SDL_CreateWindow("grupo_onda5", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                       1920, 1080, SDL_WINDOW_OPENGL);
  if (!W) {
    fprintf(stderr, "SDL_CreateWindow falhou: %s\n", SDL_GetError());
  }
  assert(W != NULL);
  CTX = SDL_GL_CreateContext(W);
  if (!CTX) {
    fprintf(stderr, "SDL_GL_CreateContext falhou: %s\n", SDL_GetError());
  }
  assert(CTX != NULL);
  SDL_GL_MakeCurrent(W, CTX);

  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() != 0);
  gfx_icones_dir("deploy/app/art");
  assert(txt_iniciar("deploy/app", 1.0f) != 0);
  assert(tex_iniciar(16) != 0);

  /* 1. Abertura em Montar rodada + QR nitido */
  grupoui_abrir();
  semear_ui();
  assert(grupoui_aberta() == 1);
  assert(grupoui_fase_atual() == GR_MONTANDO);
  assert(grupoui_codigo_ativo(cod, sizeof cod) == 1);
  assert(strlen(cod) == 6);

  desenhar_quadro(0.25f, 100u, 1);
  assert(grupoui_teste_qr_tex() != 0u);
  assert(grupoui_teste_ultimo_qr_url(qrUrl, sizeof qrUrl) == 1);
  assert(strstr(qrUrl, "/g/") != NULL);
  assert(strstr(qrUrl, cod) != NULL);

  /* 2. Com cartas, S-24 inicia em Abrir votação. Testa o caminho real
   * até Tipo, passando pela pilha e pelos dois filtros inferiores. */
  int acoes, zona, idx;
  grupoui_teste_foco(&acoes, &idx);
  assert(idx == 0 && grupoui_teste_motor_mut()->nPilha == 3);
  enviar_tecla(SDLK_UP); /* Pilha */
  enviar_tecla(SDLK_UP); /* Clima */
  enviar_tecla(SDLK_UP); /* Duração */
  enviar_tecla(SDLK_UP); /* Tipo */
  grupoui_teste_foco(&zona, &idx);
  assert(zona != acoes && idx == 0);
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RETURN); /* Tipo = Series */
  assert(grupoui_teste_motor_mut()->filtro.tipo == GR_TIPO_SERIES);
  assert(grupoui_teste_motor_mut()->nPilha == 1);
  enviar_tecla(SDLK_DOWN);
  enviar_tecla(SDLK_DOWN);   /* Z_MONT_CLIMA */
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RETURN); /* Clima = Leve => pilha vazia! */
  assert(grupoui_teste_motor_mut()->nPilha == 0);
  desenhar_quadro(0.016f, 120u, 1);

  enviar_tecla(SDLK_DOWN);   /* Z_MONT_ACOES foca Limpar filtros */
  grupoui_teste_foco(&zona, &idx);
  assert(zona == acoes && idx == 2);
  enviar_tecla(SDLK_RETURN);
  assert(grupoui_teste_motor_mut()->nPilha == 3);
  desenhar_quadro(0.016f, 140u, 1);

  /* 3. Modal + Sugerir titulo */
  enviar_tecla(SDLK_LEFT); /* volta de Limpar filtros (2) para + Sugerir titulo (1) */
  enviar_tecla(SDLK_RETURN);
  grupoui_teste_modal_sugerir(&aberta, &mIdx);
  assert(aberta == 1);
  desenhar_quadro(0.016f, 160u, 1);
  enviar_tecla(SDLK_RETURN); /* Sugere Interestelar */
  grupoui_teste_modal_sugerir(&aberta, &mIdx);
  assert(aberta == 0);
  assert(grupoui_teste_motor_mut()->nPilha == 4);

  /* 4. Abrir votacao e testar sigilo + teto de super-voto + empate */
  enviar_tecla(SDLK_RETURN); /* Z_MONT_ACOES idx 0 -> Abrir votacao */
  assert(grupoui_fase_atual() == GR_VOTANDO);
  m = grupoui_teste_motor_mut();

  /* Colega Ana marca Topo na carta 0, Super na carta 1 e Passo nas demais (antes de revelar) */
  assert(grupo_motor_registrar_voto_membro(m, 1, 0, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(m, 1, 1, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(m, 1, 2, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_registrar_voto_membro(m, 1, 3, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_votos_revelados(m) == 0);
  desenhar_quadro(0.016f, 180u, 1);

  /* Carta 0: local usa Super-voto (vale 2 + 1 = 3 pts, vencedor claro) */
  enviar_tecla(SDLK_LEFT); /* Super-voto (idx 1) */
  enviar_tecla(SDLK_RETURN);
  assert(m->pilha[0].meuVoto == GR_VOTO_SUPER);
  assert(grupo_motor_super_disponivel(m) == 0);

  /* Carta 1: Teto de Super-voto impede foco/selecao no botao Super-voto */
  enviar_tecla(SDLK_LEFT); /* de Topo (2) pula direto para Passo (0)! */
  enviar_tecla(SDLK_RIGHT); /* volta direto para Topo (2) */
  enviar_tecla(SDLK_RETURN);
  assert(m->pilha[1].meuVoto == GR_VOTO_TOPO);

  /* Cartas 2 e 3: Passo */
  enviar_tecla(SDLK_LEFT);
  enviar_tecla(SDLK_RETURN);
  enviar_tecla(SDLK_RETURN);
  assert(grupoui_fase_atual() == GR_MATCH);
  assert(m->vencedorIdx == 0);
  desenhar_quadro(0.016f, 200u, 1);

  /* Cenario de empate + sorteio justo animado travado */
  grupo_motor_nova_rodada(m);
  grupo_motor_abrir_votacao(m);
  assert(grupo_motor_registrar_voto_membro(m, 1, 0, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(m, 1, 1, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_registrar_voto_membro(m, 1, 2, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_registrar_voto_membro(m, 1, 3, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_votar(m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(m, GR_VOTO_TOPO) == 1);
  assert(grupo_motor_votar(m, GR_VOTO_PASSO) == 1);
  assert(grupo_motor_votar(m, GR_VOTO_PASSO) == 1);
  assert(grupoui_fase_atual() == GR_DESEMPATE);
  desenhar_quadro(0.016f, 220u, 1);

  /* Dispara Girar sorteio justo */
  enviar_tecla(SDLK_DOWN); /* Z_DES_ACOES, 0 */
  enviar_tecla(SDLK_RETURN);
  assert(grupoui_teste_sorteando() == 1);
  travado = m->desempate.sorteadoIdx;
  assert(travado == 0 || travado == 1);
  for (i = 0; i < 6; i++) {
    desenhar_quadro(0.08f, (Uint32)(240 + i * 80), 1);
    assert(m->desempate.sorteadoIdx == travado);
  }
  desenhar_quadro(1.0f, 900u, 1);
  assert(grupoui_teste_sorteando() == 0);
  assert(grupoui_fase_atual() == GR_MATCH);
  assert(m->vencedorIdx == travado);

  /* 5. Promover alternativa e abrir Watch Together com evento unico */
  enviar_tecla(SDLK_RIGHT);
  enviar_tecla(SDLK_RIGHT); /* Z_MATCH_RUNNERS idx 0 */
  enviar_tecla(SDLK_RETURN);
  assert(m->vencedorIdx != travado);
  desenhar_quadro(0.016f, 950u, 1);

  enviar_tecla(SDLK_RETURN); /* Assistir agora juntos */
  assert(grupoui_pediu_assistir_juntos(imdb, sizeof imdb, tit, sizeof tit) == 1);
  assert(strcmp(imdb, m->pilha[m->vencedorIdx].imdb) == 0);
  assert(strcmp(tit, m->pilha[m->vencedorIdx].titulo) == 0);
  assert(grupoui_pediu_assistir_juntos(imdb, sizeof imdb, tit, sizeof tit) == 0);

  /* 6. Fechar com Voltar */
  enviar_tecla(SDLK_ESCAPE);
  assert(grupoui_aberta() == 0);
  desenhar_quadro(0.25f, 1200u, 0);

  grupoui_teste_esquecer();
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(CTX);
  SDL_DestroyWindow(W);
  SDL_Quit();
  printf("OK grupo_onda5 UI + GLES2 1920x1080 (todas 4 cenas + modal)\n");
  return 0;
}

#endif /* GRUPO_MOTOR_PURO */
