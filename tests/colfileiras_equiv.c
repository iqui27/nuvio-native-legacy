// EQUIVALENCIA DE colfileiras_sincronizar. Ela passou a pular a passada quando
// nada do que le mudou e a procurar por hash; o resultado tem de ser o MESMO de
// antes em qualquer sequencia. Um sorteio de semente fixa faz o que a vida faz —
// respostas da conta, ordem, addon que sai e volta (com o id descoberto depois),
// troca de perfil e de conta, escolhas na TV, listas fixadas — e, a cada passo, o
// estado inteiro entra numa soma: chaves, ordem, visibilidade, revisoes, fontes e
// cada gravacao em disco. OURO foi anotado com o codigo ANTERIOR a mudanca
// (4d0d9c84e~1, na pilha da PR 1344). Mudou uma regra de proposito? NV_OURO=1 imprime a soma nova.
#include "colfileiras.h"
#include "colecoes.h"
#include "catordem.h"
#include "fileiras.h"
#include "addons.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define OURO UINT64_C(0x906d73c1710b3444)

static uint64_t soma = 14695981039346656037ull;
static void s_(const char *s) { do soma = (soma ^ (unsigned char)*s) * 1099511628211ull; while (*s++); }
static void n_(long v) { char b[32]; snprintf(b, sizeof b, "%ld", v); s_(b); }
static unsigned semente = 20261223u;
static int sorte(int n) { semente = semente * 1664525u + 1013904223u; return (int)((semente >> 16) % (unsigned)n); }

// ---- addons: lista viva, com versao; o id chega depois SEM subir a versao
#define NA 5
static struct { char id[32], base[64]; int ativo; } lista[NA];
static int nLista, donoLista;
static unsigned versao = 1;
static const char *IDS[NA] = { "org.um", "org.dois", "org.tres", "org.um", "org.cinco" };
int addons_n(void) { return nLista; }
int addons_base_desligada(const char *b) { (void)b; return 0; }
const char *addons_base(int i) { return i >= 0 && i < nLista ? lista[i].base : ""; }
const char *addons_id_manifesto(int i) { return i >= 0 && i < nLista ? lista[i].id : ""; }
const char *addons_base_por_id(const char *id) {
  for (int i = 0; i < nLista; i++) if (lista[i].id[0] && !strcmp(lista[i].id, id)) return lista[i].base;
  return "";
}
void addons_catalogo_chave(const char *id, const char *base, const char *tipo,
                           const char *cat, char *dst, unsigned tam) {
  int iguais = 0;
  for (int i = 0; id && *id && i < nLista; i++) {
    if (!strcmp(lista[i].base, base)) break;
    if (!strcmp(lista[i].id, id)) iguais++;
  }
  if (iguais || !id || !*id) snprintf(dst, tam, "%s_%s_%s", base, tipo, cat);
  else snprintf(dst, tam, "%s_%s_%s", id, tipo, cat);
}
unsigned addons_versao(void) { return versao; }
int addons_perfil_da_lista(void) { return donoLista; }
int addons_travar_lista(unsigned v, int p) { return p > 0 && v == versao && p == donoLista; }
void addons_destravar_lista(void) {}
static void refazerLista(int perfil) {
  nLista = 0;
  for (int i = 0; i < NA; i++) if (sorte(4)) {
    snprintf(lista[nLista].id, sizeof lista[0].id, "%s", sorte(3) ? IDS[i] : "");
    snprintf(lista[nLista].base, sizeof lista[0].base, "https://a%d.example/chave", i);
    lista[nLista++].ativo = sorte(5) != 0;
  }
  donoLista = perfil;
  versao++;
}

static const char *usuario = "conta-A";
const char *sessao_usuario(void) { return usuario; }

// ---- disco em memoria; toda gravacao conta
static struct { char nome[48]; char *txt; } disco[16];
static int falhaDisco;
char *dados_ler(const char *nome) {
  for (int i = 0; i < 16; i++) if (disco[i].txt && !strcmp(disco[i].nome, nome)) return strdup(disco[i].txt);
  return NULL;
}
int dados_gravar(const char *nome, const char *txt) {
  s_("gravou"); s_(nome);
  if (falhaDisco) return 0;
  s_(txt);
  for (int i = 0; i < 16; i++) if (!disco[i].txt || !strcmp(disco[i].nome, nome)) {
    snprintf(disco[i].nome, sizeof disco[i].nome, "%s", nome);
    free(disco[i].txt); disco[i].txt = strdup(txt);
    return 1;
  }
  return 0;
}
void fil_teste_recarregar(void);

// ---- respostas da conta
static char json[96 << 10];
static const char *colecoes(void) {
  size_t k = (size_t)snprintf(json, sizeof json, "{\"collections\":[");
  int nc = sorte(5), pasta = 0;
  for (int c = 0; c < nc; c++) {
    int id = sorte(6);
    k += (size_t)snprintf(json + k, sizeof json - k, "%s{\"id\":\"c%d\",\"title\":\"%s %d\",\"folders\":[",
                          c ? "," : "", id, sorte(6) ? "Grupo" : "Outro", id);
    for (int f = 0, nf = 1 + sorte(4); f < nf; f++, pasta++) {
      k += (size_t)snprintf(json + k, sizeof json - k, "%s{\"id\":\"p%d\",\"title\":\"Pasta\",\"sources\":[", f ? "," : "", pasta);
      for (int s = 0, ns = 1 + sorte(4); s < ns; s++) {
        int a = sorte(NA);
        k += (size_t)snprintf(json + k, sizeof json - k, "%s{\"addonId\":\"%s\",", s ? "," : "", sorte(5) ? IDS[a] : "");
        if (sorte(2)) k += (size_t)snprintf(json + k, sizeof json - k, "\"addonBaseUrl\":\"https://a%d.example/chave\",", a);
        k += (size_t)snprintf(json + k, sizeof json - k, "\"type\":\"%s\",\"catalogId\":\"k%d\"}", sorte(2) ? "movie" : "series", sorte(9));
      }
      k += (size_t)snprintf(json + k, sizeof json - k, "]}");
    }
    k += (size_t)snprintf(json + k, sizeof json - k, "]}");
  }
  snprintf(json + k, sizeof json - k, "]}");
  return json;
}
static const char *ordemConta(void) {
  static char o[16 << 10];
  size_t k = (size_t)snprintf(o, sizeof o, "{\"items\":[");
  for (int i = 0, n = sorte(25); i < n; i++) {
    k += (size_t)snprintf(o + k, sizeof o - k, i ? "," : "");
    if (!sorte(4)) k += (size_t)snprintf(o + k, sizeof o - k, "{\"is_collection\":true,\"collection_id\":\"c%d\"", sorte(6));
    else k += (size_t)snprintf(o + k, sizeof o - k, "{\"addon_id\":\"%s\",\"type\":\"%s\",\"catalog_id\":\"k%d\"",
                               IDS[sorte(NA)], sorte(2) ? "movie" : "series", sorte(9));
    k += (size_t)snprintf(o + k, sizeof o - k, ",\"order\":%d,\"enabled\":%s}", i, sorte(3) ? "true" : "false");
  }
  snprintf(o + k, sizeof o - k, "]}");
  return o;
}
static void chaveQualquer(char *k, size_t n) {
  addons_catalogo_chave(IDS[sorte(NA)], nLista ? lista[sorte(nLista)].base : "", sorte(2) ? "movie" : "series",
                        (const char *[]){ "k0","k1","k2","k3","k4","k5","k6","k7","k8","k9","k10" }[sorte(11)], k, (unsigned)n);
}

static void retrato(void) {
  n_(fil_n()); n_(fil_revisao()); n_(col_revisao()); n_(fil_tem_ordem()); s_(fil_hero_fonte());
  for (int i = 0; i < fil_n(); i++) {
    const char *k = fil_chave(i);
    s_(k); s_(fil_titulo(i));
    n_(fil_linha_oculta(i) | fil_oculta(k) << 1 | fil_adicionada_na_tv(k) << 2 | fil_linha_sem_addon(i) << 3 |
       fil_linha_vista(i) << 4 | fil_linha_na_home(i) << 5);
    n_(fil_estado(i)); n_(fil_escolhida(k)); n_(fil_ordem(k)); n_(fil_tipo(k));
  }
  n_(col_n());
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    s_(f->id); s_(f->groupId); n_(f->nSources);
    for (int j = 0; j < f->nSources; j++) { s_(f->sources[j].base); s_(f->sources[j].catId); }
  }
}

static int perfil = 1;
static void passo(int op) {
  char k[FIL_CHAVE];
  int e;
  switch (op) {
    case 0: case 1: colfileiras_receber(colecoes()); break;
    case 2: colfileiras_receber(json[0] ? json : colecoes()); break;   // a mesma de novo
    case 3: colfileiras_receber_cache(colecoes()); break;
    case 4: colfileiras_receber_semente(colecoes()); break;
    case 5: case 6: catordem_ler(ordemConta()); break;
    case 7: catordem_esquecer(); break;
    case 8: refazerLista(sorte(5) ? perfil : 0); break;
    case 9: if (nLista) snprintf(lista[sorte(nLista)].id, sizeof lista[0].id, "%s", IDS[sorte(NA)]); break;
    case 10: case 11: {                                             // descoberta
      const char *ids[NA], *bases[NA]; int at[NA];
      for (int i = 0; i < nLista; i++) { ids[i] = lista[i].id; bases[i] = lista[i].base; at[i] = lista[i].ativo; }
      fil_podar_catalogos_de(ids, bases, nLista, donoLista, versao);
      if (sorte(2)) fil_marcar_sem_addon(ids, bases, at, nLista, donoLista);
      if (sorte(2)) {
        static char d[12][FIL_CHAVE]; const char *dp[12];
        for (int i = 0; i < 12; i++) { chaveQualquer(d[i], FIL_CHAVE); dp[i] = sorte(9) ? d[i] : NULL; }
        fil_marcar_declaradas(dp, 12, donoLista);
      }
      break; }
    case 12: case 13: case 14:
      for (int i = sorte(8); i >= 0; i--) {
        chaveQualquer(k, sizeof k);
        if (sorte(4)) fil_registrar(k, k, "Addon", "movie", sorte(20));
        else fil_registrar_se_couber(k, k, "Addon", "movie");
      }
      if (sorte(2)) fil_gravar_registro();
      break;
    case 15: fil_registrar("continue_watching", "Continuar", "", "", 2); break;
    case 16: fil_adicionar(sorte(fil_n() + 1), &e); break;
    case 17: fil_remover(sorte(fil_n() + 1)); break;
    case 18: fil_alternar(sorte(fil_n() + 1)); break;
    case 19: if (!sorte(4)) fil_mover(sorte(fil_n() + 1), sorte(2) ? 1 : -1); break;
    case 20: {                                                      // a Home montou
      static char c[24][FIL_CHAVE]; const char *cp[24]; int n = fil_n() < 24 ? fil_n() : 24;
      for (int i = 0; i < n; i++) { snprintf(c[i], FIL_CHAVE, "%s", fil_chave(sorte(fil_n()))); cp[i] = c[i]; }
      fil_espelhar_ordem(cp, NULL, n);
      break; }
    case 21: fil_normalizar(); break;
    case 22: snprintf(k, sizeof k, "collection_c%d", sorte(6)); fil_definir_ordem(k, sorte(FIL_ORD_N)); break;
    case 23: fil_definir_limite(3 + sorte(12)); break;
    case 24: {                                                      // listas fixadas
      ColSource fs; ColFolder f;
      memset(&fs, 0, sizeof fs); memset(&f, 0, sizeof f);
      snprintf(fs.addonId, sizeof fs.addonId, "%s", IDS[sorte(NA)]);
      snprintf(fs.type, sizeof fs.type, "movie"); snprintf(fs.catId, sizeof fs.catId, "k%d", sorte(9));
      snprintf(f.id, sizeof f.id, "fixa"); snprintf(f.group, sizeof f.group, "Fixadas"); f.nSources = 1; f.sources = &fs;
      col_extra_definir(&f, sorte(3) != 0);
      break; }
    case 25: if (sorte(2)) fil_teste_recarregar(); break;
    case 26: usuario = sorte(3) ? "conta-A" : "conta-B"; break;
    case 27: case 28:                                               // troca de perfil
      perfil = 1 + sorte(3);
      fil_definir_perfil(perfil);
      if (sorte(2)) colfileiras_sincronizar();                      // a Home na janela do #294
      col_esquecer_perfil();
      if (sorte(3)) refazerLista(perfil);
      break;
    case 29: falhaDisco = !sorte(6); break;
    case 30: if (!sorte(6)) fil_esquecer(); break;
    case 31: chaveQualquer(k, sizeof k); fil_definir_hero_fonte(sorte(3) ? k : ""); break;
  }
}

int main(void) {
  int passos = 2000;
  fil_definir_perfil(perfil);
  refazerLista(perfil);
  for (int i = 0; i < passos; i++) {
    for (int j = sorte(3); j >= 0; j--) passo(sorte(32));
    for (int j = sorte(3); j >= 0; j--) colfileiras_sincronizar();
    retrato();
  }
  // TABELA CHEIA: o registro do grupo passa a despejar, e a chave da foto e outra.
  fil_definir_perfil(4); col_esquecer_perfil(); falhaDisco = 0; refazerLista(4); perfil = 4;
  for (int i = 0; i < FIL_MAX; i++) {
    char k[FIL_CHAVE]; snprintf(k, sizeof k, "org.dois_movie_cheia%03d", i);
    fil_registrar(k, k, "Addon", "movie", 1);
  }
  for (int i = 0; i < 300; i++) {
    passo(sorte(26)); colfileiras_sincronizar();
    if (sorte(2)) colfileiras_sincronizar();
    retrato();
  }
  if (getenv("NV_OURO")) { fprintf(stderr, "OURO 0x%016llx\n", (unsigned long long)soma); return 0; }
  if (soma != OURO) { fprintf(stderr, "FALHOU: soma 0x%016llx\n", (unsigned long long)soma); return 1; }
  fprintf(stderr, "ok: %d passos sorteados dao o mesmo resultado de antes da mudanca\n", passos);
  return 0;
}
