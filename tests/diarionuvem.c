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

static char *paginaJson(int n, long long primeiroAtualizado, int mais, long long ate) {
  char *s = malloc(160000);
  size_t off = 0;
  if (!s) return NULL;
  off += (size_t)snprintf(s + off, 160000 - off, "{\"itens\":[");
  for (int i = 0; i < n; i++) {
    off += (size_t)snprintf(s + off, 160000 - off, "%s{\"chave\":\"ttpag_s1e%d\",\"quando\":%lld,\"atualizado\":%lld}",
                            i ? "," : "", i + 1, 1790004100LL + i, primeiroAtualizado + i);
  }
  off += (size_t)snprintf(s + off, 160000 - off, "],\"mais\":%d,\"ate\":%lld}", mais, ate);
  return s;
}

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
      "{\"chave\":\"kitsu:1_sX\",\"quando\":1790002000,\"origem\":\"l\",\"atualizado\":8}],\"mais\":1,\"ate\":8}";
    char t[64]; int ano;
    assert(diarionuvem_ler_itens(r, w, 4, &mais, &ate) == 3 && mais == 1 && ate == 8);
    assert(!strcmp(w[0].id, "tt0900") && w[0].temporada == 2 && w[0].episodio == 5 && w[0].tipo == 's');
    assert(w[0].flags == DIARIO_F_DATA_APROX && w[0].hora == -1 && w[0].origem == 'c');
    assert(!strcmp(w[1].id, "tt0111161") && w[1].tmdb == 278 && w[1].cor == 0x112233 && w[1].durSeg == 8500);
    assert((w[1].flags & DIARIO_F_REVIEW) && w[1].tags == 16 && w[1].nota10 == 9);
    assert(!strcmp(w[2].id, "kitsu:1_sX") && w[2].temporada == 0 && w[2].nota10 == 0);   // campos opcionais caem no padrao
    assert(diario_nome("tt0900", t, sizeof t, &ano, NULL, 0) && !strcmp(t, "Ruptura") && ano == 2022); }
  assert(diarionuvem_ler_itens("{\"erro\":\"cofre\"}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[],\"mais\":0,\"ate\":0}", w, 4, &mais, &ate) == 0 && ate == 0);
  assert(diarionuvem_ler_itens("{\"itens\":null,\"mais\":0,\"ate\":0}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[1],\"mais\":0,\"ate\":0}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("[{\"itens\":[],\"mais\":0,\"ate\":0}]", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttcorte\",\"quando\":1,\"atualizado\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttsematual\",\"quando\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttnum\",\"quando\":1.5,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt\\\\u0000x\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt11111111111111111111111111111111111111\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt111111111111111111111111111111111111111\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":\"p\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1 && w[0].origem == DIARIO_ORIG_PLAYER);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":\"pX\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":\"x\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  { char tituloParcial[64] = "";
    assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttcacheparcial\",\"quando\":1,\"atualizado\":1,\"titulo\":\"Nao Cachear\"},{\"chave\":\"ttquebrado\",\"quando\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
    assert(!diario_nome("ttcacheparcial", tituloParcial, sizeof tituloParcial, NULL, NULL, 0) && !tituloParcial[0]);
  }
  { char jsonFuturo[320];
    long long q1 = (long long)time(NULL) + 86400, q3 = (long long)time(NULL) + 3 * 86400;
    snprintf(jsonFuturo, sizeof jsonFuturo, "{\"itens\":[{\"chave\":\"ttfuturook\",\"quando\":%lld,\"atualizado\":1}],\"mais\":0,\"ate\":1}", q1);
    assert(diarionuvem_ler_itens(jsonFuturo, w, 4, &mais, &ate) == 1);
    snprintf(jsonFuturo, sizeof jsonFuturo, "{\"itens\":[{\"chave\":\"ttfuturobad\",\"quando\":%lld,\"atualizado\":1}],\"mais\":0,\"ate\":1}", q3);
    assert(diarionuvem_ler_itens(jsonFuturo, w, 4, &mais, &ate) == -1);
  }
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
  // Uma pagina truncada/incoerente nao aplica prefixo, nao cacheia titulo,
  // preserva historico e envios pendentes e deixa o pull para retry.
  {
    Job j = {0};
    DiarioEntrada localEnt;
    char tituloInvalido[64] = "";
    int n0, pend0;
    memset(&localEnt, 0, sizeof localEnt);
    diario_dono("integrity-owner");
    active = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    memset(restaurarPend, 0, sizeof restaurarPend);
    memset(restaurarDesde, 0, sizeof restaurarDesde);
    restaurarPend[1] = 1;
    snprintf(localEnt.id, sizeof localEnt.id, "ttlocalpendente");
    localEnt.origem = DIARIO_ORIG_PLAYER;
    localEnt.quando = 1790000000;
    assert(diario_adicionar(1, &localEnt) == 1);
    n0 = diario_n(1);
    pend0 = diario_nuvem_pendentes(1);
    assert(n0 == 1 && pend0 == 1);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR; j.status = 200;

    j.resp = "{\"itens\":[{\"chave\":\"ttparcial\",\"quando\":1790004000,\"atualizado\":1,\"titulo\":\"Nao Cachear\"}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(restaurarPend[1] == 1 && restaurarDesde[1] == 0);
    assert(!diario_nome("ttparcial", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    restaurarDesde[1] = 100;
    j.resp = "{\"itens\":[{\"chave\":\"ttvelho\",\"quando\":1790004000,\"atualizado\":100}],\"mais\":0,\"ate\":100}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(restaurarPend[1] == 1 && restaurarDesde[1] == 100);

    j.resp = "{\"itens\":[{\"chave\":\"ttinflado\",\"quando\":1790004001,\"atualizado\":102,\"titulo\":\"Nao Cachear\"}],\"mais\":0,\"ate\":999999999999999}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(restaurarPend[1] == 1 && restaurarDesde[1] == 100);
    assert(!diario_nome("ttinflado", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    restaurarDesde[1] = 99;
    j.resp = paginaJson(500, 100, 1, 599);
    assert(j.resp != NULL);
    tratar(&j);
    assert(diario_n(1) == n0 + 500 && diario_nuvem_pendentes(1) == pend0);
    assert(restaurarPend[1] == 1 && restaurarDesde[1] == 599);
    free(j.resp);

    j.resp = "{\"itens\":[],\"mais\":0,\"ate\":599}";
    tratar(&j);
    assert(diario_n(1) == n0 + 500 && diario_nuvem_pendentes(1) == pend0);
    assert(restaurarPend[1] == 0 && restaurarDesde[1] == 599);
  }
  // Restore recusado por destino cheio/incerto nao pode avançar nem terminar:
  // a mesma pagina fica pendente para uma nova tentativa.
  {
    static DiarioEntrada cheios[DIARIO_MAX];
    Job j = {0};
    int i;
    diario_dono("restore-full-owner");
    active = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    memset(restaurarPend, 0, sizeof restaurarPend);
    memset(restaurarDesde, 0, sizeof restaurarDesde);
    for (i = 0; i < DIARIO_MAX; i++) {
      memset(&cheios[i], 0, sizeof cheios[i]);
      snprintf(cheios[i].id, sizeof cheios[i].id, "tt66%05d", i);
      cheios[i].tipo = DIARIO_FILME;
      cheios[i].origem = DIARIO_ORIG_PLAYER;
      cheios[i].quando = 1790000000LL + i;
      cheios[i].hora = -1;
    }
    assert(diario_adicionar_lote(1, cheios, DIARIO_MAX) == DIARIO_MAX);
    restaurarPend[1] = 1;
    restaurarDesde[1] = 599;
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR; j.status = 200;
    j.resp = "{\"itens\":[{\"chave\":\"ttcheio\",\"quando\":1790004000,\"atualizado\":700}],\"mais\":0,\"ate\":700}";
    tratar(&j);
    assert(restaurarPend[1] == 1 && restaurarDesde[1] == 599);
    assert(!diario_por_titulo(1, "ttcheio", NULL, 0));
  }
  printf("diarionuvem: ok\n");
  return 0;
}
