// O CICLO INTEIRO, com sync.c, colecoes.c, colfileiras.c, fileiras.c, contalib.c e
// contacache.c de verdade: o que o fio do sync le e o desenho adota deixa o MESMO
// estado de quando o desenho lia tudo. Ciclos sorteados com resposta boa, vazia,
// cortada, repetida, servidor fora (copia e semente), troca de perfil e saida da
// conta com o ciclo no ar. OURO veio do codigo anterior (8c9a0bbe0); NV_SEMENTE=n
// roda outro sorteio e so imprime a soma. Rede, disco e perfis sao os dubles de
// syncordem.c. SANITIZE=thread olha a entrega entre os dois fios.
#include <string.h>
#include "nvtmp.h"
#define main syncordem_main
#define sessao_rpc syncordem_rpc
#define sessao_tabela syncordem_tabela
#define nuvem_rpc_com syncordem_nuvem_rpc_com
#define nuvem_tabela syncordem_nuvem_tabela
#define col_definir_json so_col_definir_json
#define col_revisao so_col_revisao
#define col_resposta_valida so_col_resposta_valida
#define colfileiras_sincronizar so_cf_sincronizar
#define colfileiras_receber so_cf_receber
#define colfileiras_receber_cache so_cf_receber_cache
#define colfileiras_receber_semente so_cf_receber_semente
#define colfileiras_perfil_vazio so_cf_perfil_vazio
#define colfileiras_contexto so_cf_contexto
#define contalib_aplicar_catalogo so_aplicar_catalogo
#define contalib_aplicar_vistos so_aplicar_vistos
#define contalib_esquecer so_cl_esquecer
#define contalib_ler_biblioteca so_ler_biblioteca
#define contalib_ler_vistos so_ler_vistos
#define contalib_vistos_revisao so_vistos_revisao
#define contalib_reconciliar so_reconciliar
#define contalib_mantidos_contar so_mantidos
#define vistoep_esquecer so_vistoep_esquecer
#define desc_refazer_continuar so_refazer
#include "syncordem.c"
#undef main
#undef sessao_rpc
#undef sessao_tabela
#undef nuvem_rpc_com
#undef nuvem_tabela
#undef col_definir_json
#undef col_revisao
#undef col_resposta_valida
#undef colfileiras_sincronizar
#undef colfileiras_receber
#undef colfileiras_receber_cache
#undef colfileiras_receber_semente
#undef colfileiras_perfil_vazio
#undef colfileiras_contexto
#undef contalib_aplicar_catalogo
#undef contalib_aplicar_vistos
#undef contalib_esquecer
#undef contalib_ler_biblioteca
#undef contalib_ler_vistos
#undef contalib_vistos_revisao
#undef contalib_reconciliar
#undef contalib_mantidos_contar
#undef vistoep_esquecer
#undef desc_refazer_continuar
#include "colecoes.h"
#include "colfileiras.h"
#include "contalib.h"
#include "catalogo.h"
#include "fileiras.h"
#include <stdarg.h>
#include <stdint.h>

#define OURO UINT64_C(0x3de590458fbdf9ce)

static uint64_t soma = 14695981039346656037ull;
static void s_(const char *s) { do soma = (soma ^ (unsigned char)*s) * 1099511628211ull; while (*s++); }
static void n_(long v) { char b[32]; snprintf(b, sizeof b, "%ld", v); s_(b); }
static unsigned semente = 20261223u;
static int sorte(int n) { semente = semente * 1664525u + 1013904223u; return (int)((semente >> 16) % (unsigned)n); }

// ---- o que os modulos de verdade pedem
static int refeitas;
void desc_refazer_continuar(void) { refeitas++; }
const char *addons_base_por_id(const char *id) { return !strcmp(id, "org.dois") ? "https://dois.example" : ""; }
int addons_n(void) { return 1; }
int addons_base_desligada(const char *b) { (void)b; return 0; }
const char *addons_base(int i) { return i ? "" : "https://dois.example"; }
const char *addons_id_manifesto(int i) { return i ? "" : "org.dois"; }
int cf_precisa_migrar(void) { return 0; }
int cf_migrar_legado(int k) { (void)k; return 1; }
void addons_catalogo_chave(const char *id, const char *base, const char *tipo, const char *cat, char *dst, unsigned tam) {
  (void)base; snprintf(dst, tam, "%s_%s_%s", id, tipo, cat);
}
unsigned addons_versao(void) { return 1; }
int addons_travar_lista(unsigned v, int p) { (void)v; (void)p; return 0; }
void addons_destravar_lista(void) {}
char *dados_caminho(char *dst, unsigned n, const char *nome) { snprintf(dst, n, "%s/%s", dados_dir(), nome); return dst; }
int contapend_lista_pendente(const char *id) { return id[strlen(id) - 1] == '7'; }
int contapend_estado(const char *i, const char *t, int a, int b, long long m, int v) { (void)i; (void)t; (void)a; (void)b; (void)m; (void)v; return 1; }
void salvos_remover_remoto(const char *id) { s_("salvo-"); s_(id); }
int ajustes_fonte_biblioteca(void) { return 0; }
void contapend_podar(long long d) { (void)d; s_("podou"); }
// Catalogo que so anota: os itens que a conta acrescentou.
static CatItem cat[700];
static int catN = 1;
int cat_n(void) { return catN; }
const CatItem *cat_item(int i) { return &cat[i % catN]; }
int cat_indice_por_imdb(const char *id) { for (int i = 1; i < catN; i++) if (!strcmp(cat[i].imdb, id)) return i; return -1; }
void cat_marcar_fonte(int i, int f) { cat[i].naLista = 1; cat[i].fontes |= f; cat[i].listaFontes |= 1u; }
int cat_marcar_fonte_lote(const char *const *ids, int q, int f, int *pr) {
  int a = 0;
  for (int k = 0; k < q; k++) { int i = cat_indice_por_imdb(ids[k]); if (pr) pr[k] = i; if (i >= 0) { cat_marcar_fonte(i, f); a++; } }
  return a;
}
int cat_acrescentar_lote(const CatItem *v, int q, int *s) {
  if (q > 700 - catN) q = 700 - catN;
  for (int k = 0; k < q; k++) { cat[catN] = v[k]; if (s) s[k] = catN; catN++; }
  return q;
}
void cat_remover_conta(const char *id) { int i = cat_indice_por_imdb(id); s_("tira-"); s_(id); if (i >= 0) cat[i].naLista = 0; }
void cat_historico_definir_tempo(const char *i, const char *t, int v, long long m) { s_("hist-"); s_(i); s_(t); n_(v); n_((long)(m % 1000000007)); }

// ---- o que a conta responde: por perfil, sorteado antes de cada ciclo
enum { COL, BIB, VIS, SUPS };
static char *resposta[3][SUPS];   // [perfil][superficie]
static int   http[SUPS], addonsFora;
static int   pararEm = -1, parado, passe;   // segura a RPC desta superficie
static void p_(char *d, size_t n, size_t *k, const char *f, ...) {
  va_list a; va_start(a, f); *k += (size_t)vsnprintf(d + *k, n - *k, f, a); va_end(a);
}
static char *montar(int s) {
  static char b[256 << 10];
  size_t k = 0;
  int n = s == COL ? sorte(5) : sorte(6) ? sorte(40) : 0;
  if (s == BIB && !sorte(8)) n = 500 + sorte(200);   // passa do teto e da pagina
  if (s == COL) {
    if (!sorte(8)) return strdup("[]");
    p_(b, sizeof b, &k, "[{\"collections_json\":{\"collections\":[");
    for (int c = 0; c < n; c++) {
      p_(b, sizeof b, &k, "%s{\"id\":\"c%d\",\"title\":\"G%d\",\"folders\":[", c ? "," : "", c, c);
      for (int f = 0, nf = 1 + sorte(4); f < nf; f++)
        p_(b, sizeof b, &k, "%s{\"id\":\"p%d%d\",\"title\":\"P\",\"coverImageUrl\":\"https://x/%d.jpg\",\"sources\":[{\"addonId\":\"%s\",\"type\":\"movie\",\"catalogId\":\"k%d\"}]}",
           f ? "," : "", c, f, sorte(3), sorte(2) ? "org.dois" : "org.um", sorte(9));
      p_(b, sizeof b, &k, "]}");
    }
    p_(b, sizeof b, &k, "]}}]");
  } else {
    p_(b, sizeof b, &k, "[");
    for (int i = 0; i < n; i++)
      p_(b, sizeof b, &k, s == BIB ? "%s{\"content_id\":\"tt%05d\",\"content_type\":\"movie\",\"name\":\"T\",\"genres\":[\"Drama\"],\"added_at\":%lld}"
                                   : "%s{\"content_id\":\"tt%05d\",\"content_type\":\"movie\",\"watched_at\":%lld}",
         i ? "," : "", sorte(n > 100 ? 900 : 60), 1700000000000LL + sorte(5000));
    p_(b, sizeof b, &k, "]");
  }
  if (!sorte(15)) b[k - (size_t)(1 + sorte((int)k / 2))] = 0;
  return strdup(b);
}
static int qual(const char *f) {
  return !strcmp(f, "sync_pull_collections") ? COL : !strcmp(f, "sync_pull_library") ? BIB : !strcmp(f, "sync_pull_watched_items") ? VIS : -1;
}
char *sessao_rpc(const char *f, const char *c, int *st) {
  int s = qual(f), p = strstr(c, "\"p_profile_id\":2") ? 2 : 1;
  if (s < 0) return syncordem_rpc(f, c, st);
  pthread_mutex_lock(&trava);
  if (pararEm == s) {
    parado = 1; pthread_cond_broadcast(&sinal);
    while (!passe) pthread_cond_wait(&sinal, &trava);
    pararEm = -1; parado = passe = 0;
  }
  pthread_mutex_unlock(&trava);
  *st = http[s];
  if (*st != 200) return strdup("{\"error\":\"x\"}");
  if (s == BIB && !strstr(c, "\"p_offset\":0")) return strdup("[]");   // a primeira pagina leva tudo
  return strdup(resposta[p][s] ? resposta[p][s] : "[]");
}
char *sessao_tabela(const char *t, const char *q, int *st) {
  if (addonsFora && !strcmp(t, "addons")) { *st = 503; return strdup("{}"); }
  return syncordem_tabela(t, q, st);
}
char *nuvem_rpc_com(const char *f, const char *c, const char *t, int *s) { (void)t; return sessao_rpc(f, c, s); }
char *nuvem_tabela(const char *f, const char *c, const char *t, int *s) { (void)t; return sessao_tabela(f, c, s); }

// ateTerminar de syncordem.c olha so o estado, que a saida da conta zera com o fio
// ainda na rede: aqui so vale o ciclo do perfil de agora recolhido.
static void assentar(void) {
  int i;
  for (i = 0; i < 200000 && (!sync_perfil_pronto() || sync_estado() == SYNC_RODANDO); i++) { sync_passo(1000); usleep(200); }
  if (i == 200000) { fprintf(stderr, "FALHOU: o ciclo nao terminou\n"); exit(1); }
  sync_passo(1000);
}
static void trocar(int novo) {   // o que app.c faz na escolha de perfil
  int antes = ativo;
  escolher(novo);
  fil_definir_perfil(novo);
  col_esquecer_perfil();
  contalib_esquecer();
  sync_trocar_perfil(antes);
  if (sorte(2)) sync_abrir_sessao(antes);
}
static void retrato(void) {
  n_(ativo); n_(remontagens); n_(repeticoes); n_(refeitas); n_(sync_servidor_fora()); n_(sync_usando_copia());
  n_(col_n()); n_(col_revisao()); n_(col_tem_conta()); n_(col_conta_fresca()); n_(col_hash_estrutura());
  for (int i = 0; i < col_n(); i++) { const ColFolder *f = col_folder(i); s_(f->id); s_(f->cover); s_(f->sources[0].base); }
  n_(fil_n()); n_(fil_revisao());
  for (int i = 0; i < fil_n(); i++) { s_(fil_chave(i)); n_(fil_oculta(fil_chave(i))); }
  n_(contalib_n()); n_(contalib_n_vistos()); n_(contalib_vistos_revisao());
  for (int i = 0; i < contalib_n(); i++) { s_(contalib_item(i)->id); s_(contalib_item(i)->genero); }
  n_(catN);
  for (int i = 1; i < catN; i++) { s_(cat[i].imdb); s_(cat[i].genero); n_(cat[i].naLista); }
}

int main(void) {
  const char *s = getenv("NV_SEMENTE"), *v = getenv("NV_PASSOS");
  int voltas = v ? atoi(v) : 150;
  if (s) semente = (unsigned)atoi(s);
  escolher(1);
  fil_definir_perfil(1);
  for (int i = 0; i < voltas; i++) {
    for (int p = 1; p < 3; p++) for (int k = 0; k < SUPS; k++) if (!resposta[p][k] || !sorte(3)) {
      free(resposta[p][k]); resposta[p][k] = montar(k);
    }
    for (int k = 0; k < SUPS; k++) http[k] = sorte(8) ? 200 : sorte(2) ? 503 : 400;
    addonsFora = !sorte(12);
    if (!sorte(6)) catN = 1;                     // a descoberta republicou o catalogo
    int meio = sorte(6);
    if (meio < 3 && !addonsFora) {               // algo acontece com o ciclo no ar
      pthread_mutex_lock(&trava); pararEm = sorte(SUPS); pthread_mutex_unlock(&trava);
      sync_iniciar();
      pthread_mutex_lock(&trava);
      while (!parado) {
        pthread_mutex_unlock(&trava); sync_passo(1000); usleep(200); pthread_mutex_lock(&trava);
      }
      pthread_mutex_unlock(&trava);
      sync_passo(1000);
      if (meio == 0) { trocar(3 - ativo); sync_iniciar(); }
      else if (meio == 1) {                      // saiu da conta e entrou outra
        sync_esquecer_usuario();
        usuario = strcmp(usuario, "conta-a") ? "conta-a" : "conta-b";
        escolher(1); fil_definir_perfil(1); col_esquecer_perfil();
      }
      pthread_mutex_lock(&trava); passe = 1; pthread_cond_broadcast(&sinal); pthread_mutex_unlock(&trava);
    } else {
      if (meio == 3) trocar(3 - ativo);
      sync_iniciar();
    }
    assentar();
    retrato();
    if (getenv("NV_TRILHA")) fprintf(stderr, "%d meio %d perfil %d http %d %d %d addons %d col %d bib %d vis %d rem %d ref %d soma %016llx\n", i, meio, ativo,
        http[0], http[1], http[2], !addonsFora, col_n(), contalib_n(), contalib_n_vistos(), remontagens, refeitas, (unsigned long long)soma);
  }
  sync_esquecer_usuario();
  retrato();
  if (getenv("NV_OURO") || s) { fprintf(stderr, "OURO 0x%016llx\n", (unsigned long long)soma); return 0; }
  if (soma != OURO) { fprintf(stderr, "FALHOU: soma 0x%016llx\n", (unsigned long long)soma); return 1; }
  fprintf(stderr, "ok: %d ciclos sorteados deixam o mesmo estado de antes da mudanca\n", voltas);
  return 0;
}
