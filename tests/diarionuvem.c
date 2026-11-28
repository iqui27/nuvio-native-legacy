// O COFRE DO DIARIO, parte pura: a chave do servidor, o corpo do lote e a
// leitura da restauracao (o formato de servidor/recomendacoes/src/diario.js).
// Rede, sessao, perfil e ilha sao dubles: nada sai daqui.
#include "diarionuvem.h"
#include "ilha.h"
#include "perfis.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "../src/diarionuvem.c"

static int active = 1, logged;
static ContaPerfil profiles[2] = {{.indice = 1, .primario = 1}, {.indice = 2}};
int perfis_ativo(void) { return active; }
int perfis_n(void) { return 2; }
const ContaPerfil *perfis_item(int i) { return i >= 0 && i < 2 ? &profiles[i] : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return &profiles[active - 1]; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
const char *i18n(const char *s) { return s; }
int sessao_logada(void) { return logged; }
int sessao_token_copiar(char *dst, size_t n) { snprintf(dst, n, "%s", logged ? "test" : ""); return logged; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) { (void)u; (void)s; (void)c; *st = 0; return NULL; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; *st = 0; return NULL; }
void ilha_avisar_ex(const IlhaAvisoEx *a) { (void)a; }
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned ms, int k) { (void)c; (void)t; (void)i; (void)x; (void)ms; (void)k; }
int ilha_tem(const char *c) { (void)c; return 0; }

int main(void) {
  DiarioEntrada v[3], w[4];
  char chave[64], corpo[8192];
  int mais; long long ate;
  memset(v, 0, sizeof v);
  snprintf(v[0].id, sizeof v[0].id, "tt0111161"); v[0].origem = 'p'; v[0].quando = 1790000000; v[0].nota10 = 9;
  v[0].flags = DIARIO_F_REVER | DIARIO_F_CORACAO; v[0].hora = 118; v[0].seg = 8000; v[0].cor = 0x112233;
  snprintf(v[1].id, sizeof v[1].id, "tt0900"); v[1].origem = 'c'; v[1].temporada = 2; v[1].episodio = 5;
  v[1].quando = 1790001000; v[1].hora = -1; v[1].flags = DIARIO_F_DATA_APROX;
  diarionuvem_chave(&v[0], chave, sizeof chave); assert(!strcmp(chave, "tt0111161"));
  diarionuvem_chave(&v[1], chave, sizeof chave); assert(!strcmp(chave, "tt0900_s2e5"));
  diario_nome_definir("tt0111161", "Um \"Sonho\" de Liberdade", 1994, "");
  assert(diarionuvem_json_lote(v, 2, corpo, sizeof corpo) > 0);
  assert(strstr(corpo, "\"itens\":[{\"chave\":\"tt0111161\",\"quando\":1790000000,\"nota10\":9,\"flags\":5"));
  assert(strstr(corpo, "\"titulo\":\"Um \\\"Sonho\\\" de Liberdade\",\"ano\":1994"));
  assert(strstr(corpo, "\"chave\":\"tt0900_s2e5\"") && strstr(corpo, "\"origem\":\"c\"") && strstr(corpo, "\"hora\":-1"));
  assert(!diarionuvem_json_lote(v, 2, corpo, 40));     // nao cabe: 0, nunca meio JSON

  { const char *r = "{\"itens\":[{\"chave\":\"tt0900_s2e5\",\"quando\":1790001000,\"nota10\":0,\"flags\":32,"
      "\"tags\":0,\"cor\":0,\"seg\":0,\"hora\":-1,\"origem\":\"c\",\"tmdb\":0,\"dormiu\":0,\"dur\":0,\"com\":0,"
      "\"titulo\":\"Ruptura\",\"ano\":2022,\"link\":\"\",\"atualizado\":5},"
      "{\"chave\":\"tt0111161\",\"quando\":1790000000,\"nota10\":9,\"flags\":133,\"tags\":16,\"cor\":1122867,"
      "\"seg\":8000,\"hora\":118,\"origem\":\"p\",\"tmdb\":278,\"dormiu\":0,\"dur\":8500,\"com\":0,"
      "\"titulo\":\"\",\"ano\":0,\"link\":\"https://boxd.it/abc\",\"atualizado\":7},"
      "{\"chave\":\"kitsu:1_sX\",\"quando\":1790002000,\"nota10\":99,\"origem\":\"l\"}],\"mais\":1,\"ate\":7}";
    char t[64]; int ano;
    assert(diarionuvem_ler_itens(r, w, 4, &mais, &ate) == 3 && mais == 1 && ate == 7);
    assert(!strcmp(w[0].id, "tt0900") && w[0].temporada == 2 && w[0].episodio == 5 && w[0].tipo == 's');
    assert(w[0].flags == DIARIO_F_DATA_APROX && w[0].hora == -1 && w[0].origem == 'c');
    assert(!strcmp(w[1].id, "tt0111161") && w[1].tmdb == 278 && w[1].cor == 0x112233 && w[1].durSeg == 8500);
    assert((w[1].flags & DIARIO_F_REVIEW) && w[1].tags == 16 && w[1].nota10 == 9);
    assert(!strcmp(w[2].id, "kitsu:1_sX") && w[2].temporada == 0 && w[2].nota10 == 0);   // nota invalida zera
    assert(diario_nome("tt0900", t, sizeof t, &ano, NULL, 0) && !strcmp(t, "Ruptura") && ano == 2022); }
  assert(diarionuvem_ler_itens("{\"erro\":\"cofre\"}", w, 4, &mais, &ate) == -1);
  assert(!diarionuvem_disponivel());     // sem sessao: nada sai
  // Stale restore must never enter the new account's store or names cache.
  {
    Job j = {0};
    diario_dono("account-a");
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR;
    j.status = 200;
    j.resp = "{\"itens\":[{\"chave\":\"ttprivate\",\"quando\":1790000000,\"titulo\":\"Private\"}]}";
    diario_dono("account-b");
    tratar(&j);
    assert(diario_n(1) == 0);
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO_PERGUNTADO);
    diario_dono("account-a");
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    atomic_store(&ocupado, 1);
    diarionuvem_definir(0);
    assert(diario_nuvem_consent_pendente(1));
    j.dono = diario_dono_geracao(); j.tipo = J_COFRE; j.ligado = 0;
    j.status = 503; tratar(&j);
    assert(diario_nuvem_consent_pendente(1));
    j.status = 200; tratar(&j);
    assert(!diario_nuvem_consent_pendente(1));
    atomic_store(&ocupado, 0);
  }
  // A queued deletion must dispatch for its original profile after switching.
  for (int target = 1; target <= 2; target++) {
    diario_dono(target == 1 ? "retry-primary" : "retry-secondary");
    active = target;
    diario_nuvem_definir(target, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(target, DIARIO_NUVEM_SIM);
    atomic_store(&ocupado, 1);
    diarionuvem_definir(0);
    assert(diario_nuvem_consent_pendente(target));
    active = 3 - target; logged = 1;
    atomic_store(&ocupado, 0);
    diarionuvem_passo();
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    Job *pending = atomic_exchange(&pronto, NULL);
    assert(pending && pending->tipo == J_COFRE && !pending->ligado && pending->perfil == target);
    assert(target == 1 ? !pending->pf[0] : !strcmp(pending->pf, "X-Nuvio-Perfil: 2"));
    jobLivre(pending); atomic_store(&ocupado, 0);
  }
  // "Agora nao" (botao 2) persiste NAO localmente sem armar consentPendente nem apagar servidor.
  {
    diario_dono("agora-nao");
    active = 1; logged = 1;
    atomic_store(&ocupado, 0); esperarAte = 0;
    { DiarioEntrada e = {0}; snprintf(e.id, sizeof e.id, "tt5001"); e.origem = 'p'; e.quando = 1790000000;
      assert(diario_adicionar(1, &e) == 1); }
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO_PERGUNTADO);
    diarionuvem_acao(2);
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO);
    assert(!diario_nuvem_consent_pendente(1));
    diarionuvem_passo();
    usleep(10000);
    assert(!atomic_load(&pronto) && !atomic_load(&ocupado));
  }
  // 409 "cofre" atualiza para NAO localmente sem rearmar consentPendente.
  {
    Job j = {0};
    diario_dono("cofre-409");
    active = 1; logged = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_LOTE;
    j.status = 409; j.resp = "{\"erro\":\"cofre\"}";
    tratar(&j);
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO);
    assert(!diario_nuvem_consent_pendente(1));
    esperarAte = 0;
    diarionuvem_passo();
    usleep(10000);
    assert(!atomic_load(&pronto) && !atomic_load(&ocupado));
  }
  // Restore da nuvem nao marca F_NUVEM (zero re-upload) e pedirLote reduz j->n ao estourar cap.
  {
    Job j = {0};
    diario_dono("restore-e-lote");
    active = 1; logged = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR;
    j.status = 200;
    j.resp = "{\"itens\":[{\"chave\":\"tt6001\",\"quando\":1790000000,\"titulo\":\"Filme A\"},"
             "{\"chave\":\"tt6001\",\"quando\":1790090000,\"flags\":1,\"titulo\":\"Filme A\"}],\"mais\":0,\"ate\":10}";
    tratar(&j);
    assert(diario_n(1) == 2);
    assert(diario_nuvem_pendentes(1) == 0);
    // Agora adiciona 100 entradas com titulos longos para estourar cap (52 KB) em pedirLote().
    char longTitle[160];
    memset(longTitle, '"', 159);
    longTitle[159] = 0;
    for (int i = 0; i < LOTE_MAX; i++) {
      DiarioEntrada e = {0};
      snprintf(e.id, sizeof e.id, "kitsu:12345678901234_%03u", (unsigned)i & 0xffu);
      e.tipo = DIARIO_SERIE; e.temporada = 12; e.episodio = 345;
      e.origem = 'p';
      e.quando = 1790100000LL + i * 100;
      e.tmdb = 123456789; e.cor = 0xffffff; e.seg = 12345; e.durSeg = 12345; e.dormiuSeg = 1234;
      e.flags = 0x1ff; e.tags = 0xfff; e.nota10 = 10; e.comPerfis = 255;
      diario_nome_definir(e.id, longTitle, 2020, "");
      assert(diario_adicionar(1, &e) == 1);
    }
    assert(diario_nuvem_pendentes(1) == LOTE_MAX);
    esperarAte = 0;
    atomic_store(&ocupado, 0);
    // Forca passo (esperando != ultimo ou chamando pedirLote direto).
    pedirLote();
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    Job *pending = atomic_exchange(&pronto, NULL);
    assert(pending && pending->tipo == J_LOTE && pending->n > 0 && pending->n < LOTE_MAX);
    int sent = pending->n;
    pending->status = 200; pending->resp = strdup("{\"ok\":1}");
    tratar(pending);
    jobLivre(pending);
    atomic_store(&ocupado, 0);
    assert(diario_nuvem_pendentes(1) == LOTE_MAX - sent);
  }
  printf("diarionuvem: ok\n");
  return 0;
}
