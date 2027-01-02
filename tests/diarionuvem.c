// O COFRE DO DIARIO, parte pura: a chave do servidor, o corpo do lote e a
// leitura da restauracao (o formato de servidor/recomendacoes/src/diario.js).
// Rede, sessao, perfil e ilha sao dubles: nada sai daqui.
#include "diarionuvem.h"
#include "ilha.h"
#include "modal21.h"
#include "perfis.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "../src/diarionuvem.c"
int layout_modo_mobile(void) { return 0; }   // TV: a folha de 640 da ilha

static int active = 1, logged;
static ContaPerfil profiles[2] = {{.indice = 1, .primario = 1}, {.indice = 2}};
static struct { char nome[96]; char *txt; } memArqs[256];
static int nMemArqs;
static IlhaModal ultModal;
static char ultChave[64];
static int nAvisosEx;
static int corromperDiarioPrincipal;

static void memArqsZerar(void) {
  for (int i = 0; i < nMemArqs; i++) { free(memArqs[i].txt); memArqs[i].txt = NULL; memArqs[i].nome[0] = 0; }
  nMemArqs = 0;
}

static const char *memArqVer(const char *n) {
  for (int i = 0; i < nMemArqs; i++) if (!strcmp(memArqs[i].nome, n)) return memArqs[i].txt;
  return NULL;
}

int perfis_ativo(void) { return active; }
int perfis_n(void) { return 2; }
const ContaPerfil *perfis_item(int i) { return i >= 0 && i < 2 ? &profiles[i] : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return &profiles[active - 1]; }
char *dados_ler(const char *n) {
  const char *s;
  if (corromperDiarioPrincipal && !strncmp(n, "diario-u", 8) && !strstr(n, "-novo"))
    return strdup("# nuvio diario v1 dono=00\nlinha-quebrada");
  s = memArqVer(n);
  return s ? strdup(s) : NULL;
}
int dados_gravar(const char *n, const char *c) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = strdup(c ? c : "");
      return 1;
    }
  }
  if (nMemArqs < (int)(sizeof memArqs / sizeof memArqs[0])) {
    snprintf(memArqs[nMemArqs].nome, sizeof memArqs[nMemArqs].nome, "%s", n);
    memArqs[nMemArqs].txt = strdup(c ? c : "");
    nMemArqs++;
  }
  return 1;
}
int dados_apagar(const char *n) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = NULL;
      memArqs[i].nome[0] = 0;
      return 1;
    }
  }
  return 1;
}
const char *i18n(const char *s) { return s; }
int sessao_logada(void) { return logged; }
int sessao_token_copiar(char *dst, size_t n) { snprintf(dst, n, "%s", logged ? "test" : ""); return logged; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) { (void)u; (void)s; (void)c; *st = 0; return NULL; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; *st = 0; return NULL; }
void ilha_avisar_ex(const IlhaAvisoEx *a) {
  nAvisosEx++;
  snprintf(ultChave, sizeof ultChave, "%s", a && a->chave ? a->chave : "");
  if (a && a->modal) ultModal = *a->modal;
}
static int avisosCofreDesligado;
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned ms, int k) {
    (void)t; (void)i; (void)x; (void)ms; (void)k;
    if (c && !strcmp(c, "diario-cofre-off")) avisosCofreDesligado++;
}
int ilha_tem(const char *c) { (void)c; return 0; }

static char *paginaJson(int nItens, int nDel, long long primeiroAtualizado, int mais, long long ate) {
  size_t cap = 262144;
  char *s = malloc(cap);
  size_t off = 0;
  if (!s) return NULL;
  off += (size_t)snprintf(s + off, cap - off, "{\"itens\":[");
  for (int i = 0; i < nItens; i++) {
    off += (size_t)snprintf(s + off, cap - off, "%s{\"chave\":\"ttpag_s1e%d\",\"quando\":%lld,\"atualizado\":%lld}",
                            i ? "," : "", i + 1, 1790004100LL + i, primeiroAtualizado + i);
  }
  off += (size_t)snprintf(s + off, cap - off, "],\"apagados\":[");
  for (int i = 0; i < nDel; i++) {
    off += (size_t)snprintf(s + off, cap - off, "%s{\"chave\":\"ttdel_s1e%d\",\"quando\":%lld,\"atualizado\":%lld}",
                            i ? "," : "", i + 1, 1790000100LL + i, primeiroAtualizado + nItens + i);
  }
  off += (size_t)snprintf(s + off, cap - off, "],\"mais\":%d,\"ate\":%lld}", mais, ate);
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
  { const char *vazio = "{\"itens\":[],\"apagados\":[],\"mais\":0,\"ate\":0,\"rev\":0}";
    assert(diarionuvem_ler_itens(vazio, w, 4, &mais, &ate) == 0 && mais == 0 && ate == 0);
    assert(diarionuvem_ler_itens("{\"itens\":[1]}", w, 4, &mais, &ate) == -1);
    assert(diarionuvem_ler_itens("{\"itens\":[", w, 4, &mais, &ate) == -1);
    assert(diarionuvem_ler_itens("{\"itens\":null}", w, 4, &mais, &ate) == -1);
    assert(diarionuvem_ler_itens("{\"apagados\":[]}", w, 4, &mais, &ate) == -1); }
  assert(diarionuvem_ler_itens("{\"itens\":[],\"mais\":0,\"ate\":0}", w, 4, &mais, &ate) == 0 && ate == 0);
  assert(diarionuvem_ler_itens("{\"itens\":null,\"mais\":0,\"ate\":0}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[1],\"mais\":0,\"ate\":0}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("[{\"itens\":[],\"mais\":0,\"ate\":0}]", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttcorte\",\"quando\":1,\"atualizado\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttsemcolchete\",\"quando\":1,\"atualizado\":1},\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttsematual\",\"quando\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttnum\",\"quando\":1.5,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt\\\\u0000x\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt11111111111111111111111111111111111111\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt111111111111111111111111111111111111111\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt11111111111111111111111111111111111111_s12e345\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1 && !strcmp(w[0].id, "tt11111111111111111111111111111111111111") && w[0].temporada == 12 && w[0].episodio == 345);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt1_s9999e99999\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt1_s02e5\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt1_s2e05\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt1_s0e0\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"tt1_s0e1\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1 && w[0].temporada == 0 && w[0].episodio == 1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":\"p\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1 && w[0].origem == DIARIO_ORIG_PLAYER);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigems\",\"quando\":1,\"atualizado\":1,\"origem\":\"s\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == 1 && w[0].origem == DIARIO_ORIG_SIMKL);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":\"pX\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
  assert(diarionuvem_ler_itens("{\"itens\":[{\"chave\":\"ttorigem\",\"quando\":1,\"atualizado\":1,\"origem\":\"p\\u0000x\"}],\"mais\":0,\"ate\":1}", w, 4, &mais, &ate) == -1);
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
  // Validacao estrita de diarionuvem_ler_apagados: ausente/vazio -> 0; truncado/malformado -> -1.
  { DiarioEntrada dOut[2];
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"mais\":0,\"ate\":0}", dOut, 2) == 0);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[],\"mais\":0,\"ate\":0}", dOut, 2) == 0);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":null,\"mais\":0,\"ate\":0}", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[1],\"mais\":0,\"ate\":0}", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[{\"chave\":\"ttdel1\",\"quando\":1,\"atualizado\":1}", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[{\"chave\":\"ttdel1\",\"quando\":1,\"atualizado\":1},{\"chave\":\"ttdel2\",\"quando\":2", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[{\"chave\":\"ttdel1\",\"quando\":1}],\"mais\":0,\"ate\":1}", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[{\"chave\":\"ttdel1\",\"atualizado\":1}],\"mais\":0,\"ate\":1}", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[{\"chave\":\"tt\\\\u0000d\",\"quando\":1,\"atualizado\":1}],\"mais\":0,\"ate\":1}", dOut, 2) == -1);
    assert(diarionuvem_ler_apagados("{\"itens\":[],\"apagados\":[{\"chave\":\"ttd1\",\"quando\":1,\"atualizado\":1},{\"chave\":\"ttd2\",\"quando\":2,\"atualizado\":2},{\"chave\":\"ttd3\",\"quando\":3,\"atualizado\":3}],\"mais\":0,\"ate\":3}", dOut, 2) == -1);
  }
  assert(!diarionuvem_disponivel());     // sem sessao: nada sai
  // An empty valid pull must not clear a pending local upload; malformed data stays an error.
  {
    Job j = {0};
    DiarioEntrada local = {0};
    DiarioNuvemStatus st;
    diario_dono("empty-pull-pending");
    active = 1; logged = 1;
    snprintf(local.id, sizeof local.id, "tt8000");
    local.origem = 'p'; local.quando = 1790003000; local.nota10 = 8;
    assert(diario_adicionar(1, &local) == 1);
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    assert(diario_nuvem_pendentes(1) == 1);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR; j.status = 200;
    j.resp = strdup("{\"itens\":[],\"apagados\":[],\"mais\":0,\"ate\":0,\"rev\":0}");
    tratar(&j);
    assert(diario_n(1) == 1 && diario_nuvem_pendentes(1) == 1);
    free(j.resp);
    j.resp = strdup("{\"erro\":\"missing itens\"}");
    tratar(&j);
    diarionuvem_status(&st);
    assert(st.erro == 1 && diario_n(1) == 1 && diario_nuvem_pendentes(1) == 1);
    free(j.resp);
    logged = 0;
  }
  // Stale restore must never enter the new account's store or names cache.
  {
    Job j = {0};
    diario_dono("account-a");
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR;
    j.status = 200;
    j.resp = "{\"itens\":[{\"chave\":\"ttprivate\",\"quando\":1790000000,\"atualizado\":1,\"titulo\":\"Private\"}],\"mais\":0,\"ate\":1}";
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
    avisosCofreDesligado = 0;
    j.status = 503; tratar(&j);
    assert(diario_nuvem_consent_pendente(1) && !avisosCofreDesligado);
    j.status = 200; tratar(&j);
    assert(!diario_nuvem_consent_pendente(1) && avisosCofreDesligado == 1);
    tratar(&j);
    assert(avisosCofreDesligado == 1);
    // A pergunta da conta A não pode apagar o Diário da conta B nem o de outro perfil.
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diarionuvem_pedir_desligar();
    diario_dono("account-b");
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diarionuvem_acao_desligar(2);
    assert(diarionuvem_ligado());
    diarionuvem_pedir_desligar();
    active = 2;
    diario_nuvem_definir(2, DIARIO_NUVEM_SIM);
    diarionuvem_acao_desligar(2);
    assert(diarionuvem_ligado() && diario_nuvem_estado(1) == DIARIO_NUVEM_SIM);
    active = 1;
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
    j.resp = "{\"itens\":[{\"chave\":\"tt6001\",\"quando\":1790000000,\"atualizado\":9,\"titulo\":\"Filme A\"},"
             "{\"chave\":\"tt6001\",\"quando\":1790090000,\"flags\":1,\"atualizado\":10,\"titulo\":\"Filme A\"}],\"mais\":0,\"ate\":10}";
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
  // apagar JSON, enviar e confirmar tombstones, pull bidirecional, cursor persistido, status, sync agora e modal desligar.
  {
    DiarioEntrada del[2], itens[1], outDel[4];
    char body[4096], nomeCur[96];
    memset(del, 0, sizeof del);
    memset(itens, 0, sizeof itens);
    snprintf(del[0].id, sizeof del[0].id, "tt0111161"); del[0].quando = 1790000000;
    snprintf(del[1].id, sizeof del[1].id, "tt0900"); del[1].temporada = 2; del[1].episodio = 5; del[1].quando = 1790001000;
    snprintf(itens[0].id, sizeof itens[0].id, "tt0816692"); itens[0].origem = 's'; itens[0].quando = 1790003000;
    assert(diarionuvem_json_lote_ex(itens, 1, del, 2, body, sizeof body) > 0);
    assert(strstr(body, "\"origem\":\"s\"") && strstr(body, "\"apagar\":[") && strstr(body, "\"chave\":\"tt0900_s2e5\""));
    assert(diarionuvem_json_lote_ex(NULL, 0, del, 1, body, sizeof body) > 0);
    assert(strstr(body, "\"itens\":[]") && strstr(body, "\"apagar\":[{\"chave\":\"tt0111161\""));

    const char *pullJson = "{\"itens\":[{\"chave\":\"tt7001\",\"quando\":1790000000,\"origem\":\"s\",\"titulo\":\"Novo Remoto\",\"atualizado\":4100}],"
      "\"apagados\":[{\"chave\":\"tt7002\",\"quando\":1790000500,\"atualizado\":4150},{\"chave\":\"tt0900_s1e3\",\"quando\":1790000600,\"atualizado\":4200}],\"mais\":0,\"ate\":4200,\"rev\":9}";
    assert(diarionuvem_ler_apagados(pullJson, outDel, 4) == 2);
    assert(!strcmp(outDel[0].id, "tt7002") && outDel[0].quando == 1790000500 && outDel[0].temporada == 0);
    assert(!strcmp(outDel[1].id, "tt0900") && outDel[1].temporada == 1 && outDel[1].episodio == 3);
    assert(diarionuvem_ler_rev(pullJson) == 9);

    memArqsZerar();
    diario_dono("bidir-owner");
    active = 1; logged = 1;
    atomic_store(&ocupado, 0);
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);

    // Entradas locais: uma fica, outra sera apagada pelo pull, outra sera apagada localmente (tombstone -> push).
    DiarioEntrada a = {0}, b = {0}, c = {0};
    snprintf(a.id, sizeof a.id, "tt7002"); a.origem = 'p'; a.quando = 1790000500;
    snprintf(b.id, sizeof b.id, "tt7003"); b.origem = 'p'; b.quando = 1790000700;
    snprintf(c.id, sizeof c.id, "tt0900"); c.tipo = DIARIO_SERIE; c.temporada = 1; c.episodio = 3; c.origem = 'p'; c.quando = 1790000600;
    assert(diario_adicionar(1, &a) == 1);
    assert(diario_adicionar(1, &b) == 1);
    assert(diario_adicionar(1, &c) == 1);
    // Confirma upload inicial das 3 entradas, depois apaga tt7003 para gerar tombstone pendente.
    { DiarioEntrada loteInit[4]; int nl = diario_nuvem_lote(1, loteInit, 4);
      assert(nl == 3);
      diario_nuvem_confirmar(1, loteInit, nl); }
    assert(diario_nuvem_pendentes(1) == 0);
    assert(diario_apagar(1, "tt7003", 0, 0, 1790000700) == 1);
    assert(diario_nuvem_pendentes(1) == 1);

    // Falha no lote marca erro e preserva tombstone.
    pedirLote();
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    Job *pLote = atomic_exchange(&pronto, NULL);
    assert(pLote && pLote->tipo == J_LOTE && pLote->n == 0 && pLote->nDel == 1 && strstr(pLote->corpo, "tt7003"));
    pLote->status = 500;
    tratar(pLote);
    jobLivre(pLote);
    atomic_store(&ocupado, 0);
    DiarioNuvemStatus st;
    diarionuvem_status(&st);
    assert(st.disponivel == 1 && st.ligado == 1 && st.erro == 1 && st.pendentes == 1);

    // Retry via sincronizar_agora envia tombstone, confirma e em seguida puxa itens + apagados.
    diarionuvem_sincronizar_agora();
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    pLote = atomic_exchange(&pronto, NULL);
    assert(pLote && pLote->tipo == J_LOTE && pLote->nDel == 1);
    pLote->status = 200; pLote->resp = strdup("{\"ok\":1,\"gravadas\":0,\"apagadas\":1,\"rev\":8}");
    tratar(pLote);
    jobLivre(pLote);
    atomic_store(&ocupado, 0);
    assert(diario_nuvem_pendentes(1) == 0);

    // Agora passo dispara pull imediato armado por sincronizar_agora.
    diarionuvem_passo();
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    Job *pPull = atomic_exchange(&pronto, NULL);
    assert(pPull && pPull->tipo == J_RESTAURAR && strstr(pPull->url, "desde=0"));
    pPull->status = 200; pPull->resp = strdup(pullJson);
    tratar(pPull);
    jobLivre(pPull);
    atomic_store(&ocupado, 0);
    // tt7002 e tt0900:1:3 foram removidos por tombstone remoto sem criar novo tombstone pendente; tt7001 entrou.
    assert(diario_n(1) == 1 && diario_nuvem_pendentes(1) == 0);
    diarionuvem_status(&st);
    assert(!st.erro && !st.sincronizando && st.revisao == 9 && st.ultimaSync > 0);
    snprintf(nomeCur, sizeof nomeCur, "diario-sync-desde-%08x-p1.txt", diario_dono_hash());
    assert(memArqVer(nomeCur) && strncmp(memArqVer(nomeCur), "4200 9 ", 7) == 0);

    // Recarregar o mesmo dono preserva cursor e revisao em disco; pull periodico espera 15 min.
    diario_dono("outro");
    diario_dono("bidir-owner");
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    diarionuvem_status(&st);
    assert(st.revisao == 9 && st.ultimaSync > 0);
    ultimoPull[1] = (long long)time(NULL) - 100;
    esperarAte = 0;
    diarionuvem_passo();
    usleep(10000);
    assert(!atomic_load(&pronto) && !atomic_load(&ocupado));
    ultimoPull[1] = (long long)time(NULL) - 901;
    ultimoPasso = 0;
    diarionuvem_passo();
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    pPull = atomic_exchange(&pronto, NULL);
    assert(pPull && pPull->tipo == J_RESTAURAR && strstr(pPull->url, "desde=4200"));
    jobLivre(pPull);
    atomic_store(&ocupado, 0);

    // G07: o OK inicial mantém o diário. Só a segunda ação pode desligar o cofre.
    nAvisosEx = 0;
    diarionuvem_pedir_desligar();
    assert(nAvisosEx == 1 && !strcmp(ultChave, "diario-cofre-desligar"));
    assert(ultModal.nBotoes == 2 && ultModal.focoInicial == 0);
    assert(!strcmp(ultModal.botao[0], "Manter") && !strcmp(ultModal.botao[1], "Apagar da conta"));
    assert(ultModal.cabecalho == 1 && ultModal.botaoEstilo[0] == MODAL21_BTN_NORMAL);
    assert(ultModal.botaoEstilo[1] == MODAL21_BTN_PERIGO);
    diarionuvem_acao_desligar(ultModal.focoInicial + 1);
    assert(diarionuvem_ligado() == 1);
    atomic_store(&ocupado, 1);
    avisosCofreDesligado = 0;
    // Um retorno repetido depois de Manter não é uma nova confirmação.
    diarionuvem_acao_desligar(2);
    assert(diarionuvem_ligado() && !avisosCofreDesligado);
    diarionuvem_pedir_desligar();
    diarionuvem_acao_desligar(2);
    assert(!diarionuvem_ligado() && diario_nuvem_consent_pendente(1) && !avisosCofreDesligado);
    diarionuvem_status(&st);
    assert(st.revisao == 0 && st.ultimaSync == 0);
    atomic_store(&ocupado, 0);
  }
  // Atomicidade e paginacao estrita no J_RESTAURAR:
  // pagina truncada, "itens" sem "]", "apagados" truncado/malformado, "mais":1 com ate
  // ausente/zero/nao-crescente/incompleto nao aplicam nada, nao cacheiam titulo, nao
  // avancam cursor e mantem pullPend + erroSync=1.
  {
    Job j = {0};
    DiarioEntrada localEnt, apagarAlvo;
    char tituloInvalido[64] = "";
    int n0, pend0;
    memArqsZerar();
    memset(&localEnt, 0, sizeof localEnt);
    memset(&apagarAlvo, 0, sizeof apagarAlvo);
    diario_dono("integrity-owner");
    active = 1; logged = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    carregarCursor(1);
    pullPend[1] = 2;
    syncDesde[1] = 0;
    erroSync[1] = 0;
    snprintf(localEnt.id, sizeof localEnt.id, "ttlocalpendente");
    localEnt.origem = DIARIO_ORIG_PLAYER;
    localEnt.quando = 1790000000;
    assert(diario_adicionar(1, &localEnt) == 1);
    snprintf(apagarAlvo.id, sizeof apagarAlvo.id, "ttapagaremoto");
    apagarAlvo.origem = DIARIO_ORIG_PLAYER;
    apagarAlvo.quando = 1790000500;
    assert(diario_adicionar_lote_nuvem(1, &apagarAlvo, 1, diario_dono_geracao()) == 1);
    n0 = diario_n(1);
    pend0 = diario_nuvem_pendentes(1);
    assert(n0 == 2 && pend0 == 1);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR; j.status = 200;

    // 1) Pagina truncada apos 1 item (sem "]" nem "}").
    j.resp = "{\"itens\":[{\"chave\":\"ttparcial\",\"quando\":1790004000,\"atualizado\":1,\"titulo\":\"Nao Cachear\"}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 0 && erroSync[1] == 1);
    assert(!diario_nome("ttparcial", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    // 2) "itens" sem colchete de fechamento "]".
    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttsemcol\",\"quando\":1790004000,\"atualizado\":1,\"titulo\":\"Nao Cachear\"},\"mais\":0,\"ate\":1}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 0 && erroSync[1] == 1);
    assert(!diario_nome("ttsemcol", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    // 3) "apagados" truncado apos 1 item valido e 1 tombstone valido: nada entra nem apaga.
    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttokantesdel\",\"quando\":1790004000,\"atualizado\":1,\"titulo\":\"Nao Cachear\"}],"
             "\"apagados\":[{\"chave\":\"ttapagaremoto\",\"quando\":1790000500,\"atualizado\":2},{\"chave\":\"ttdelcortado\"";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 0 && erroSync[1] == 1);
    assert(!diario_nome("ttokantesdel", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    // 4) JSON completo, mas "apagados" malformado (null ou elemento sem quando/atualizado): nada aplica.
    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttokantesdel2\",\"quando\":1790004000,\"atualizado\":1,\"titulo\":\"Nao Cachear\"}],"
             "\"apagados\":[{\"chave\":\"ttapagaremoto\",\"quando\":1790000500,\"atualizado\":2},{\"chave\":\"ttdelsemquando\"}],\"mais\":0,\"ate\":2}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 0 && erroSync[1] == 1);
    assert(!diario_nome("ttokantesdel2", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttokantesdel3\",\"quando\":1790004000,\"atualizado\":1,\"titulo\":\"Nao Cachear\"}],"
             "\"apagados\":null,\"mais\":0,\"ate\":1}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 0 && erroSync[1] == 1);
    assert(!diario_nome("ttokantesdel3", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    // 5) "mais":1 com ate ausente, 0 ou nao crescente (ate <= desdeAntes).
    syncDesde[1] = 100;
    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttsemate\",\"quando\":1790004000,\"atualizado\":101}],\"mais\":1}";
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);

    erroSync[1] = 0;
    j.resp = "{\"itens\":[],\"apagados\":[],\"mais\":1,\"ate\":0}";
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);

    erroSync[1] = 0;
    j.resp = "{\"itens\":[],\"apagados\":[],\"mais\":1,\"ate\":100}";
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);

    erroSync[1] = 0;
    j.resp = paginaJson(500, 0, 101, 1, 100);
    assert(j.resp != NULL);
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);
    free(j.resp);

    // 6) "mais":1 com menos de 500 registros na pagina (pagina cortada).
    erroSync[1] = 0;
    j.resp = paginaJson(10, 5, 101, 1, 115);
    assert(j.resp != NULL);
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);
    free(j.resp);

    // 7) Item com atualizado <= desdeAntes, tombstone com atualizado <= desdeAntes, ou ate inflado.
    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttvelho\",\"quando\":1790004000,\"atualizado\":100}],\"mais\":0,\"ate\":100}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);

    erroSync[1] = 0;
    j.resp = "{\"itens\":[],\"apagados\":[{\"chave\":\"ttapagaremoto\",\"quando\":1790000500,\"atualizado\":100}],\"mais\":0,\"ate\":100}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);

    erroSync[1] = 0;
    j.resp = "{\"itens\":[{\"chave\":\"ttinflado\",\"quando\":1790004001,\"atualizado\":102,\"titulo\":\"Nao Cachear\"}],\"mais\":0,\"ate\":999999999999999}";
    tratar(&j);
    assert(diario_n(1) == n0 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);
    assert(!diario_nome("ttinflado", tituloInvalido, sizeof tituloInvalido, NULL, NULL, 0) && !tituloInvalido[0]);

    // 8) Overflow de total (itens + apagados > 500) e "rev" invalido sao rejeitados atomicamente.
    erroSync[1] = 0;
    j.resp = paginaJson(300, 201, 101, 1, 601);
    assert(j.resp != NULL);
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);
    free(j.resp);

    erroSync[1] = 0;
    j.resp = "{\"itens\":[],\"apagados\":[],\"mais\":0,\"ate\":100,\"rev\":\"invalida\"}";
    tratar(&j);
    assert(diario_n(1) == n0 && pullPend[1] == 2 && syncDesde[1] == 100 && erroSync[1] == 1);

    // 9) Pagina mista cheia valida (300 itens + 200 apagados = 500, mais=1, ate=maxAt) -> aceita e continua pull.
    syncDesde[1] = 99;
    erroSync[1] = 0;
    j.resp = paginaJson(300, 200, 100, 1, 599);
    assert(j.resp != NULL);
    tratar(&j);
    assert(diario_n(1) == n0 + 300 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 2 && syncDesde[1] == 599 && erroSync[1] == 0);
    free(j.resp);

    // 10) Pagina somente de apagados valida (itens=[], apagados=[1], mais=0, ate=650) -> apaga e conclui pull.
    j.resp = "{\"itens\":[],\"apagados\":[{\"chave\":\"ttapagaremoto\",\"quando\":1790000500,\"atualizado\":650}],\"mais\":0,\"ate\":650,\"rev\":12}";
    tratar(&j);
    assert(diario_n(1) == n0 + 300 - 1 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 0 && syncDesde[1] == 650 && syncRev[1] == 12 && erroSync[1] == 0);

    // 11) Pagina vazia valida com ate == desdeAntes conclui pull preservando historico e pendentes.
    pullPend[1] = 1;
    j.resp = "{\"itens\":[],\"mais\":0,\"ate\":650}";
    tratar(&j);
    assert(diario_n(1) == n0 + 300 - 1 && diario_nuvem_pendentes(1) == pend0);
    assert(pullPend[1] == 0 && syncDesde[1] == 650 && erroSync[1] == 0);

    // 12) Erro apos cursor valido nao altera syncRev, syncUltima, ultimoPull nem arquivo de cursor,
    // e mantem isolamento do perfil 2 (pullPend[2]/syncDesde[2]/erroSync[2]).
    {
      char nomeCur[96], curAntes[128];
      long long revAntes = syncRev[1], ultAntes = syncUltima[1], pullAntes = ultimoPull[1];
      snprintf(nomeCur, sizeof nomeCur, "diario-sync-desde-%08x-p1.txt", diario_dono_hash());
      assert(memArqVer(nomeCur) != NULL);
      snprintf(curAntes, sizeof curAntes, "%s", memArqVer(nomeCur));
      carregarCursor(2);
      pullPend[2] = 1; syncDesde[2] = 777; erroSync[2] = 0;
      pullPend[1] = 2;
      j.resp = "{\"itens\":[{\"chave\":\"ttquebra\",\"quando\":1790004000,\"atualizado\":700}";
      tratar(&j);
      assert(erroSync[1] == 1 && pullPend[1] == 2 && syncDesde[1] == 650);
      assert(syncRev[1] == revAntes && syncUltima[1] == ultAntes && ultimoPull[1] == pullAntes);
      assert(!strcmp(memArqVer(nomeCur), curAntes));
      assert(pullPend[2] == 1 && syncDesde[2] == 777 && erroSync[2] == 0);
    }

    // 13) Pagina de 500 itens (sem apagados) com mais=1 e pagina cheia exata (500) com mais=0.
    {
      int antes500 = diario_n(1);
      erroSync[1] = 0;
      j.resp = paginaJson(500, 0, 700, 1, 1199);
      assert(j.resp != NULL);
      tratar(&j);
      assert(diario_n(1) == antes500 + 200); // 300 ja existiam em ttpag_s1e1..300, 200 novas (301..500)
      assert(pullPend[1] == 2 && syncDesde[1] == 1199 && erroSync[1] == 0);
      free(j.resp);

      j.resp = paginaJson(500, 0, 1200, 0, 1699);
      assert(j.resp != NULL);
      tratar(&j);
      assert(diario_n(1) == antes500 + 200 && diario_nuvem_pendentes(1) == pend0);
      assert(pullPend[1] == 0 && syncDesde[1] == 1699 && erroSync[1] == 0);
      free(j.resp);
    }

    // 14) Tombstone local pendente bloqueia ressurreicao pelo pull em tratar(J_RESTAURAR).
    {
      DiarioEntrada vitima = {0};
      int antesDel;
      snprintf(vitima.id, sizeof vitima.id, "ttressurreicao");
      vitima.origem = DIARIO_ORIG_PLAYER;
      vitima.quando = 1790008000;
      assert(diario_adicionar_lote_nuvem(1, &vitima, 1, diario_dono_geracao()) == 1);
      antesDel = diario_n(1);
      assert(diario_apagar(1, "ttressurreicao", 0, 0, 1790008000) == 1);
      assert(diario_n(1) == antesDel - 1);
      j.resp = "{\"itens\":[{\"chave\":\"ttressurreicao\",\"quando\":1790008000,\"atualizado\":1800}],\"apagados\":[],\"mais\":0,\"ate\":1800,\"rev\":15}";
      tratar(&j);
      assert(diario_n(1) == antesDel - 1 && syncDesde[1] == 1800 && erroSync[1] == 0);
    }
  }
  memArqsZerar();

  // Restore recusado por destino cheio/incerto nao pode avancar nem terminar:
  // a mesma pagina fica pendente para uma nova tentativa.
  {
    static DiarioEntrada cheios[DIARIO_MAX];
    Job j = {0};
    int i;
    diario_dono("restore-full-owner");
    active = 1; logged = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    carregarCursor(1);
    pullPend[1] = 2;
    syncDesde[1] = 599;
    erroSync[1] = 0;
    for (i = 0; i < DIARIO_MAX; i++) {
      memset(&cheios[i], 0, sizeof cheios[i]);
      snprintf(cheios[i].id, sizeof cheios[i].id, "tt66%05d", i);
      cheios[i].tipo = DIARIO_FILME;
      cheios[i].origem = DIARIO_ORIG_PLAYER;
      cheios[i].quando = 1790000000LL + i;
      cheios[i].hora = -1;
    }
    assert(diario_adicionar_lote(1, cheios, DIARIO_MAX) == DIARIO_MAX);
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR; j.status = 200;
    j.resp = "{\"itens\":[{\"chave\":\"ttcheio\",\"quando\":1790004000,\"atualizado\":700}],\"apagados\":[],\"mais\":0,\"ate\":700,\"rev\":16}";
    tratar(&j);
    // Recusa por destino cheio: a continuacao prioritaria NAO sobrevive —
    // retida, ela passaria na frente dos uploads a cada passo e, com o
    // destino cheio de forma persistente, edicoes/remocoes locais nunca
    // sairiam (fome). O cursor nao avancou: o pull periodico retenta a
    // mesma pagina depois que os uploads fluirem.
    assert(pullPend[1] == 0 && syncDesde[1] == 599 && erroSync[1] == 1);
    assert(!diario_por_titulo(1, "ttcheio", NULL, 0));

    // Prova positiva da fome resolvida: com a restauracao retida em backoff,
    // uma edicao local pendente e EFETIVAMENTE despachada como upload quando
    // o backoff expira — nao e so a flag, o corpo do lote sai com a entrada.
    {
      DiarioEntrada ed = {0};
      snprintf(ed.id, sizeof ed.id, "tt6600001");
      ed.tipo = DIARIO_FILME;
      ed.origem = DIARIO_ORIG_PLAYER;
      ed.quando = 1790000001LL;
      ed.hora = -1;
      // edita uma entrada ja existente: vira pendencia de upload
      assert(diario_avaliar(1, "tt6600000", 'f', 7) == 1);
      assert(diario_nuvem_pendentes(1) > 0);
      esperarAte = 0;                       // backoff expirado
      ultimoPasso = 0;
      atomic_store(&ocupado, 0);
      diarionuvem_passo();
      for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
      Job *pUp = atomic_exchange(&pronto, NULL);
      assert(pUp && "upload tinha de ser despachado com a restauracao retida");
      assert(pUp->tipo == J_LOTE);
      assert(pUp->corpo && strstr(pUp->corpo, "tt6600000"));
      printf("[prova-f2] upload efetivo durante restauracao retida: tipo=%d corpo-tem-entrada=sim\n", pUp->tipo);
      pUp->status = 200; pUp->resp = strdup("{\"ok\":1,\"gravadas\":1,\"apagadas\":0,\"rev\":17}");
      tratar(pUp);
      jobLivre(pUp);
      atomic_store(&ocupado, 0);
    }
    (void)0;
  }

  // Tombstone remoto tambem segura o cursor quando a particao local esta
  // incerta: ausencia na memoria nao prova remocao nem autoriza avanco.
  {
    Job j = {0};
    diario_dono("restore-delete-blocked-owner");
    corromperDiarioPrincipal = 1;
    active = 1; logged = 1;
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    carregarCursor(1);
    pullPend[1] = 2;
    syncDesde[1] = 699;
    erroSync[1] = 0;
    j.dono = diario_dono_geracao(); j.perfil = 1; j.tipo = J_RESTAURAR; j.status = 200;
    j.resp = "{\"itens\":[],\"apagados\":[{\"chave\":\"ttdelbloq\",\"quando\":1790004100,\"atualizado\":700}],\"mais\":0,\"ate\":700,\"rev\":17}";
    tratar(&j);
    assert(pullPend[1] == 0 && syncDesde[1] == 699 && erroSync[1] == 1);   // idem: fome de uploads evitada
    assert(diario_apagar_nuvem(1, "ttdelbloq", 0, 0, 1790004100, diario_dono_geracao()) == -1);
    corromperDiarioPrincipal = 0;
  }
  // PERFIL REMOVIDO: a vaga 3 nao esta mais na lista, e mesmo assim a copia
  // dela sai do servidor antes de qualquer envio do perfil novo.
  {
    DiarioEntrada e = {0};
    Job *k;
    diario_dono("vaga-owner");
    active = 1; logged = 1;
    snprintf(e.id, sizeof e.id, "tt0903747"); e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER;
    e.quando = 1790005000; e.hora = -1;
    assert(diario_adicionar(3, &e) == 1 && diario_adicionar(1, &e) == 1);
    diario_nuvem_definir(3, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(3, DIARIO_NUVEM_SIM);
    diario_gravar_agora();
    unsigned dono = diario_dono_geracao();
    assert(diario_perfil_apagar(3, 0) == 1);
    assert(diario_n(3) == 0 && diario_n(1) == 1);
    assert(diario_adicionar_lote_se_dono(3, &e, 1, dono) <= 0 && diario_n(3) == 0);  // importacao velha
    assert(diario_nuvem_estado(3) == DIARIO_NUVEM_NAO_PERGUNTADO);
    // O pedido sobrevive ao reinicio.
    diario_esquecer();
    assert(diario_nuvem_consent_pendente(3) == DIARIO_PEND_APAGAR);
    // O perfil novo liga a copia antes de a antiga sair.
    diario_nuvem_definir(3, DIARIO_NUVEM_SIM);
    assert(diario_nuvem_consent_pendente(3) == DIARIO_PEND_APAGAR);
    {
      esperarAte = 0; ultimoPasso = 0; atomic_store(&ocupado, 0);
      diarionuvem_passo();
      for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
      k = atomic_exchange(&pronto, NULL);
      assert(k && k->tipo == J_APAGAR && k->perfil == 3 && !k->ligado);
      assert(!strcmp(k->pf, "X-Nuvio-Perfil: 3") && strstr(k->url, "/v1/pessoa/apagar"));
      // Worker que ainda nao tem a rota: sai ao menos a copia do Diario.
      k->status = 404; tratar(k);
      assert(diario_nuvem_consent_pendente(3) == DIARIO_PEND_APAGAR);
      jobLivre(k); atomic_store(&ocupado, 0);
      pedirCofre(3, 1);
      for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
      k = atomic_exchange(&pronto, NULL);
      assert(k && k->tipo == J_COFRE && !k->ligado && strstr(k->url, "/v1/diario/cofre"));
      assert(!strcmp(k->pf, "X-Nuvio-Perfil: 3") && strstr(k->corpo, "\"ligado\":0"));
      semRotaApagar = 0;
      k->status = 503; tratar(k);                       // falhou: continua pedido
      assert(diario_nuvem_consent_pendente(3) == DIARIO_PEND_APAGAR);
      k->status = 200; k->resp = strdup("{\"ligado\":0}"); tratar(k); jobLivre(k);
      atomic_store(&ocupado, 0);
    }
    assert(diario_nuvem_consent_pendente(3) == DIARIO_PEND_CONSENT);
    assert(diario_nuvem_estado(3) == DIARIO_NUVEM_SIM);
    // Outro aparelho ja reocupou a vaga 2: o pedido velho nao pode sair.
    diario_perfil_apagar(2, 0);
    pedirCofre(2, 0);
    assert(!atomic_load(&ocupado) && !diario_nuvem_consent_pendente(2));
    // Reocupada nesta TV, o que ha no servidor e de quem saiu: sai.
    diario_perfil_apagar(2, 1);
    pedirCofre(2, 0);
    for (int i = 0; i < 1000 && !atomic_load(&pronto); i++) usleep(1000);
    k = atomic_exchange(&pronto, NULL);
    assert(k && k->tipo == J_APAGAR && k->perfil == 2);
    k->status = 200; k->resp = strdup("{\"ok\":1}"); tratar(k); jobLivre(k);
    atomic_store(&ocupado, 0);
    assert(!diario_nuvem_consent_pendente(2));
    // Antigo principal com outro no lugar: a copia ja e do outro, nada sai.
    diario_perfil_apagar(1, 0);
    profiles[0].indice = 4; active = 2;
    pedirCofre(1, 0);
    assert(!atomic_load(&ocupado) && !diario_nuvem_consent_pendente(1));
    profiles[0].indice = 1; active = 1;
  }
  printf("diarionuvem: ok\n");
  return 0;
}
