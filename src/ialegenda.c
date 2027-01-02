// IALEGENDA — cliente assincrono das operacoes de legenda do worker.
// Ver ialegenda.h para o contrato. Plano "IA via worker": zero inferencia
// na TV, play nunca espera, escolha manual prevalece, texto so sai com
// consentimento.
//
// TRANSPORTE: POST cancelavel via rede_pedir para falas, autenticado como o
// farol. Na bancada o teste injeta um poster simulado — nenhum teste toca
// rede de verdade, muito menos producao.
//
// VALIDACAO ESPELHADA no worker: id desconhecido, faltante ou duplicado na
// resposta derruba a resposta INTEIRA. A ordem nao precisa cobrir todas as
// candidatas (o worker pode recusar empate), mas todo id devolvido tem de
// ser do lote enviado.

#include "ialegenda.h"
#include "recomenda.h"  // NV_AUT_TAM

#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "aiojson.h"

#ifndef NV_TESTE_IALEGENDA
#include "rede.h"
#include "dados.h"
#include "farolconsent.h"
// A bancada pode ligar o cliente sem o catalogo, perfis ou servidor.
__attribute__((weak)) size_t nv_rec_url_copiar(char *s, size_t n) {
  (void)s; (void)n; return 0;
}
__attribute__((weak)) int recomenda_ativo(void) { return 0; }
__attribute__((weak)) unsigned rede_pedido_capacidades(void) { return 0; }
__attribute__((weak)) int perfis_ativo(void) { return 1; }
__attribute__((weak)) uint64_t perfis_identidade_geracao(void) { return 0; }
__attribute__((weak)) unsigned long long farolconsent_identidade(int *trakt, unsigned long long *g) {
  if (trakt) *trakt = 0;
  if (g) *g = 0;
  return 0;
}
__attribute__((weak)) int perfil_infantil_ativo(void) { return 0; }
__attribute__((weak)) int perfil_ajustes_travados(int p) { (void)p; return 0; }
#endif

#define IALEG_MAX_CANDIDATAS 24
#define IALEG_TIMEOUT_SEG   20
#define IALEG_RESP_MAX      (256 * 1024)

/* ------------------------------ estado ---------------------------------- */

static atomic_int cfgAtivo = 1;
// So em memoria, restrito ao perfil e a identidade da sessao. Reusar o
// mesmo numero de perfil depois de trocar de conta nunca reativa o envio.
static int perfilConsentido;
static uint64_t identidadeConsentida;
static int cfgSemAuth = 0;
static char urlOverride[384];

#define IALEG_BYOK_CHAVE_MAX 96
// Referencia da #1538: o episodio inteiro cabe na cota gratuita do
// flash-lite; o endpoint NUNCA recebe a chave na URL.
#define IALEG_GEMINI_MODELO "gemini-3.1-flash-lite"
#define IALEG_GEMINI_URL "https://generativelanguage.googleapis.com/v1beta/models/" IALEG_GEMINI_MODELO ":generateContent"

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// Desempate.
static unsigned desGeracao;
static int      desEstado = IALEG_DESOCUPADO;
static char     desIds[IALEG_MAX_CANDIDATAS][24];
static int      desN;
static unsigned desGenResposta;
static uint64_t desIdentidade;

// Traducao.
static unsigned traGeracao;
static char    *traFila; // Enquanto aguarda autenticacao, cancelar libera de imediato.
static int      traEstado = IALEG_DESOCUPADO;
static char     traIds[IALEG_MAX_FALAS][24];
static char    *traTextos[IALEG_MAX_FALAS];   // malloc cada, NULL = sem traducao
static int      traN;
static unsigned traGenResposta;
static char traUrl[448];
static int64_t tentarApos; // Retry-After pode chegar a INT_MAX mesmo em TVs de 32 bits.
static uint64_t cotaIdentidade;
static int cotaPerfil;
static void iaCancelarTraducaoLocked(void);

/* ------------------------------ helpers --------------------------------- */

static int iaPerfil(void) {
#ifndef NV_TESTE_IALEGENDA
  return perfis_ativo();
#else
  return 1;
#endif
}

static uint64_t iaIdentidade(void) {
#ifndef NV_TESTE_IALEGENDA
  uint64_t conta = farolconsent_identidade(NULL, NULL);
  return (perfis_identidade_geracao() * UINT64_C(1099511628211)) ^ conta;
#else
  return 0;
#endif
}

int ialegenda_perfil_bloqueado(void) {
#ifndef NV_TESTE_IALEGENDA
  int p = iaPerfil();
  return p <= 0 || perfil_infantil_ativo() || perfil_ajustes_travados(p);
#else
  return 0;
#endif
}

static int iaAutorizada(void) {
#ifndef NV_TESTE_IALEGENDA
  return cfgAtivo && !ialegenda_perfil_bloqueado() && farolconsent_llm_ativo();
#else
  return cfgAtivo;
#endif
}

void ialegenda_definir_ativo(int ativo) {
  cfgAtivo = ativo != 0;
  if (!ativo) {
    ialegenda_definir_consentimento(0);
    ialegenda_desempate_cancelar();
  }
}
int  ialegenda_ativo(void) { return cfgAtivo; }
void ialegenda_definir_consentimento(int c) {
  uint64_t id = c ? iaIdentidade() : 0;
  int p = c && iaAutorizada() ? iaPerfil() : 0;
  pthread_mutex_lock(&trava);
  if (!p || p != perfilConsentido || id != identidadeConsentida) iaCancelarTraducaoLocked();
  perfilConsentido = p;
  identidadeConsentida = id;
  pthread_mutex_unlock(&trava);
}

int ialegenda_consentimento(void) {
  uint64_t id = iaIdentidade();
  int p = iaPerfil();
  pthread_mutex_lock(&trava);
  int permitido = p > 0 && p == perfilConsentido && id == identidadeConsentida;
  if (!permitido && perfilConsentido) {
    // Uma troca observada invalida a escolha desta abertura, ainda que a
    // conta anterior volte antes de entrar na tela do Farol.
    perfilConsentido = 0;
    identidadeConsentida = 0;
    iaCancelarTraducaoLocked();
  }
  pthread_mutex_unlock(&trava);
  return permitido && iaAutorizada();
}
void ialegenda_definir_sem_auth(int s) { cfgSemAuth = s != 0; }

void ialegenda_definir_url(const char *base) {
  if (!base) { urlOverride[0] = 0; return; }
  snprintf(urlOverride, sizeof urlOverride, "%s", base);
  size_t n = strlen(urlOverride);
  while (n > 0 && urlOverride[n - 1] == '/') urlOverride[--n] = 0;
}

// Escape JSON minimo para strings de metadados/falas.
static size_t jsEscape(char *dst, size_t cap, const char *s) {
  size_t n = 0;
  for (; *s && n + 7 < cap; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') { dst[n++] = '\\'; dst[n++] = (char)c; }
    else if (c == '\n') { dst[n++] = '\\'; dst[n++] = 'n'; }
    else if (c == '\r') { dst[n++] = '\\'; dst[n++] = 'r'; }
    else if (c == '\t') { dst[n++] = '\\'; dst[n++] = 't'; }
    else if (c < 32) { n += (size_t)snprintf(dst + n, cap - n, "\\u%04x", c); }
    else dst[n++] = (char)c;
  }
  dst[n] = 0;
  return n;
}

// Zera segredo sem o compilador poder descartar a escrita antes do free.
static void iaZerar(void *p, size_t n) {
  volatile unsigned char *v = (volatile unsigned char *)p;
  while (n--) *v++ = 0;
}

/* ---------------------------- BYOK Gemini ------------------------------- */

// Copia apenas o formato documentado das chaves Google para a memoria de
// trabalho. Qualquer outro byte (espaco, quebra de linha, aspas, controle)
// invalida a chave inteira: ela nunca pode virar um segundo cabecalho.
static int iaChaveCopiar(const char *txt, char *dst, size_t cap) {
  size_t n = 0;
  if (!txt || !dst || cap < 2) return 0;
  const unsigned char *ini = (const unsigned char *)txt;
  while (*ini && *ini <= ' ') ini++;
  const unsigned char *fim = ini + strlen((const char *)ini);
  while (fim > ini && fim[-1] <= ' ') fim--;
  for (const unsigned char *p = ini; p < fim; p++) {
    unsigned char c = *p;
    int ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
             (c >= 'A' && c <= 'Z') || c == '_' || c == '-' || c == '.';
    if (!ok || n + 1 >= cap) { dst[0] = 0; return 0; }
    dst[n++] = (char)c;
  }
  dst[n] = 0;
  if (n >= 2 && !strncmp(dst, "AQ", 2) && !strchr(dst, '.') && n + 2 <= cap) {
    memmove(dst + 3, dst + 2, n - 1);
    dst[2] = '.';
    n++;
  }
  return n >= 8;
}

static int iaChaveGeminiArquivo(char *dst, size_t cap) {
#ifdef NV_TESTE_IALEGENDA
  (void)dst; (void)cap;
  return 0;
#else
  int ok = 0;
  char *txt = dados_ler("gemini.txt");   // mesma chave pessoal do "O que eu perdi?"
  if (txt) {
    ok = iaChaveCopiar(txt, dst, cap);
    iaZerar(txt, strlen(txt));
    free(txt);
  }
  return ok;
#endif
}

static IaLegChaveGemini chaveGeminiFn = iaChaveGeminiArquivo;
void ialegenda_definir_chavegemini(IaLegChaveGemini fn) {
  chaveGeminiFn = fn ? fn : iaChaveGeminiArquivo;
}

static int iaChaveGemini(char *dst, size_t cap) {
  char bruto[IALEG_BYOK_CHAVE_MAX + 16];
  if (dst && cap) dst[0] = 0;
  if (!chaveGeminiFn || !chaveGeminiFn(bruto, sizeof bruto)) return 0;
  int ok = iaChaveCopiar(bruto, dst, cap);
  iaZerar(bruto, sizeof bruto);
  return ok;
}

/* ---------------------------- transporte -------------------------------- */

static char *posterReal(const char *url, int segundos, const char *const *cab,
                        const char *corpo, int *http) {
#ifdef NV_TESTE_IALEGENDA
  (void)url; (void)segundos; (void)cab; (void)corpo; (void)http;
  return NULL;
#else
  return rede_postar_st(url, segundos, cab, corpo, http);
#endif
}

static IaLegPoster posterAtual = posterReal;
void ialegenda_definir_poster(IaLegPoster p) { posterAtual = p ? p : posterReal; }

// Auth do worker: o mesmo vinculo de dispositivo do farol. Fraco para o
// teste nao precisar do aparelho inteiro.
__attribute__((weak)) int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                                               char *via, size_t nv, char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np;
  return 0;
}

static int iaBase(char *dst, size_t cap) {
  if (!cfgAtivo) return 0;
  if (urlOverride[0]) snprintf(dst, cap, "%s", urlOverride);
#ifndef NV_TESTE_IALEGENDA
  else if (recomenda_ativo() && nv_rec_url_copiar(dst, cap)) {
    size_t n = strlen(dst);
    while (n && dst[n - 1] == '/') dst[--n] = 0;
  }
#endif
  else return 0;
  return dst[0] != 0;
}

// O Worker nao divulga o modelo. Sua identidade local e a versao do
// contrato e o servidor. A chave pessoal nunca participa do cache.
int ialegenda_traducao_modelo(char *dst, size_t cap) {
  char chave[IALEG_BYOK_CHAVE_MAX], base[416];
  int direto = iaChaveGemini(chave, sizeof chave);
  iaZerar(chave, sizeof chave);
  if (!direto && !iaBase(base, sizeof base)) return 0;
  int n = direto ? snprintf(dst, cap, "%s", IALEG_GEMINI_URL)
                 : snprintf(dst, cap, "%s/v1/ia/traduzir", base);
  return n > 0 && (size_t)n < cap;
}

int ialegenda_traducao_mesmo_modelo(const char *modelo) {
  pthread_mutex_lock(&trava);
  int mesmo = traEstado == IALEG_PRONTO && !strcmp(traUrl, modelo);
  pthread_mutex_unlock(&trava);
  return mesmo;
}

static int iaMesmoServidor(const char *url, const char *rota) {
  char base[416];
  if (!iaBase(base, sizeof base)) return 0;
  size_t n = strlen(base);
  return !strncmp(url, base, n) && !strcmp(url + n, rota);
}

int ialegenda_servico_disponivel(void) {
  char base[416], chave[IALEG_BYOK_CHAVE_MAX];
#ifndef NV_TESTE_IALEGENDA
  if (!urlOverride[0] && !(rede_pedido_capacidades() & REDE_CAP_CORPO)) return 0;
#endif
  if (iaBase(base, sizeof base)) return 1;
  // BYOK nao depende do worker nem do vinculo do Farol; a UI da chave fica
  // para a etapa de Ajustes, mas o servico ja existe quando gemini.txt tem
  // uma chave valida.
  return iaChaveGemini(chave, sizeof chave);
}

static int montarAuth(const char **cab, char *aut, size_t na, char *via, size_t nv,
                      char *perfil, size_t np) {
  if (cfgSemAuth) return 1;   // bancada: o worker simulado nao pede vinculo
#ifndef NV_TESTE_IALEGENDA
  unsigned long long g, depois;
  int trakt;
  unsigned long long conta = farolconsent_identidade(&trakt, &g);
  if (!conta || !recomenda_cabecalhos(cab, aut, na, via, nv, perfil, np)) return 0;
  // Uma troca A -> B -> A durante a captura tambem invalida o cabecalho.
  // Se o Trakt falhar, nao enviar texto via Nuvio com a permissao dele.
  return conta == farolconsent_identidade(NULL, &depois) && g == depois &&
         !strcmp(via, trakt ? "X-Nuvio-Auth: trakt" : "X-Nuvio-Auth: nuvio");
#else
  return recomenda_cabecalhos(cab, aut, na, via, nv, perfil, np);
#endif
}

static int iaIniciarFio(void *(*funcao)(void *), void *arg) {
  pthread_t t;
  pthread_attr_t attr;
  if (pthread_attr_init(&attr)) return 0;
  int ok = !pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) &&
           !pthread_create(&t, &attr, funcao, arg);
  pthread_attr_destroy(&attr);
  return ok;
}

static int iaIdValido(const char *s, size_t max) {
  const char *abc = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
  return s && *s && strnlen(s, max + 1) <= max && !s[strspn(s, abc)];
}

static int iaIdiomaValido(const char *s) {
  const char *abc = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
  if (!s) return 0;
  size_t n = strspn(s, "abcdefghijklmnopqrstuvwxyz");
  if (n < 2 || n > 3) return 0;
  if (!s[n]) return 1;
  if (s[n] != '-') return 0;
  s += n + 1;
  n = strspn(s, abc);
  return n >= 2 && n <= 4 && !s[n];
}

// O nome do arquivo do addon nao e confiavel. Conserva somente indicios
// conhecidos de versao, sem ecoar o caminho, dominio ou identificadores.
static void iaVersao(const char *rotulo, char *dst, size_t cap) {
  static const char *const marcas[] = {
    "BluRay", "WEB-DL", "WEBRip", "HDTV", "DVD", "Extended", "Remux",
    "Theatrical", "Director", "IMAX", "2160p", "1080p", "720p"
  };
  size_t n = 0;
  dst[0] = 0;
  for (size_t i = 0; i < sizeof marcas / sizeof marcas[0]; i++) {
    size_t tam = strlen(marcas[i]);
    for (const char *p = rotulo; *p; p++) {
      if (strncasecmp(p, marcas[i], tam)) continue;
      if (n + tam + 2 > cap) return;
      if (n) dst[n++] = ' ';
      memcpy(dst + n, marcas[i], tam + 1);
      n += tam;
      break;
    }
  }
}

// O Worker mede texto em unidades UTF-16. Um codigo fora do BMP ocupa
// duas. Recusar UTF-8 truncado e controles evita corromper o lote inteiro.
static int iaTexto(const char *texto, int limite) {
  int letras = 0;
  if (!texto || strstr(texto, "://") || strchr(texto, '@')) return 0;
  for (const unsigned char *p = (const unsigned char *)texto; *p;) {
    if ((*p < 32 && *p != '\n' && *p != '\r') || *p == 127 ||
        !strncasecmp((const char *)p, "www.", 4)) return 0;
    if (*p > 32) letras = 1;
    unsigned c = *p++;
    if (c >= 128) {
      if (c < 0xc2 || c > 0xf4 || (c == 0xe0 && *p < 0xa0) ||
          (c == 0xed && *p >= 0xa0) || (c == 0xf0 && *p < 0x90) ||
          (c == 0xf4 && *p >= 0x90)) return 0;
      int restantes = c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
      if (restantes == 3) limite--;
      while (restantes--) if ((*p++ & 0xc0) != 0x80) return 0;
    }
    if (--limite < 0) return 0;
  }
  return letras;
}

int ialegenda_fala_valida(const char *texto) { return iaTexto(texto, 500); }

/* ----------------------------- desempate -------------------------------- */

typedef struct {
  unsigned gen;
  uint64_t identidade;
  char url[448];
  char *corpo;
  int n;
  char ids[IALEG_MAX_CANDIDATAS][24];
} DesJob;

static void *desempateFio(void *u) {
  DesJob *j = (DesJob *)u;
  const char *cab[6] = {0};
  char aut[NV_AUT_TAM], via[64], perfil[128];
  int http = 0, ok = 0;
  char *resp = NULL;

  cab[0] = "Content-Type: application/json";
  if (montarAuth(cab + 1, aut, sizeof aut, via, sizeof via, perfil, sizeof perfil) &&
      iaAutorizada() && j->identidade == iaIdentidade() &&
      iaMesmoServidor(j->url, "/v1/ia/legenda")) {
    pthread_mutex_lock(&trava);
    int atual = j->gen == desGeracao;
    pthread_mutex_unlock(&trava);
    if (atual) resp = posterAtual(j->url, IALEG_TIMEOUT_SEG, cab, j->corpo, &http);
  }

  if (resp && http >= 200 && http < 300 && j->identidade == iaIdentidade() && iaAutorizada()) {
    AioJsonArena arena;
    AioJsonDoc doc;
    if (aiojson_arena_init(&arena, IALEG_RESP_MAX) &&
        aiojson_parse(&arena, resp, strlen(resp), &doc) == AIOJSON_OK) {
      const AioJsonNode *raiz = doc.root;
      const AioJsonNode *ordem = raiz ? aiojson_obj_get(raiz, "ordem") : NULL;
      if (ordem && ordem->type == AIOJSON_ARRAY && ordem->u.arr.count <= IALEG_MAX_CANDIDATAS) {
        char ids[IALEG_MAX_CANDIDATAS][24];
        int n = 0, valido = 1;
        for (AioJsonElem *e = ordem->u.arr.first; e && valido; e = e->next) {
          if (!e->val || e->val->type != AIOJSON_STRING || e->val->u.str.len >= 24 || !e->val->u.str.len) { valido = 0; break; }
          // todo id devolvido tem de ser do lote enviado, sem repetir
          int pertence = 0, repete = 0;
          for (int q = 0; q < j->n; q++)
            if ((size_t)strlen(j->ids[q]) == e->val->u.str.len &&
                !memcmp(j->ids[q], e->val->u.str.text, e->val->u.str.len)) pertence = 1;
          for (int q = 0; q < n; q++)
            if ((size_t)strlen(ids[q]) == e->val->u.str.len &&
                !memcmp(ids[q], e->val->u.str.text, e->val->u.str.len)) repete = 1;
          if (!pertence || repete) { valido = 0; break; }
          memcpy(ids[n], e->val->u.str.text, e->val->u.str.len);
          ids[n][e->val->u.str.len] = 0;
          n++;
        }
        if (valido && n > 0) {
          pthread_mutex_lock(&trava);
          if (j->gen == desGeracao) {
            memcpy(desIds, ids, sizeof ids);
            desN = n;
            desGenResposta = j->gen;
            desIdentidade = j->identidade;
            desEstado = IALEG_PRONTO;
            ok = 1;
          }
          pthread_mutex_unlock(&trava);
        }
      }
    }
    aiojson_arena_free(&arena);
  }
  if (!ok) {
    pthread_mutex_lock(&trava);
    if (j->gen == desGeracao) desEstado = IALEG_FALHOU;
    pthread_mutex_unlock(&trava);
  }
  free(resp);
  free(j->corpo);
  free(j);
  return NULL;
}

int ialegenda_desempate_pedir(const char *conjunto, const char *idiomaPref,
                              const IaLegCandidata *cand, int n) {
  return ialegenda_desempate_pedir_midia(conjunto, idiomaPref, cand, n, -1, -1);
}

int ialegenda_desempate_pedir_midia(const char *conjunto, const char *idiomaPref,
                                    const IaLegCandidata *cand, int n, int temporada, int episodio) {
  char base[416];
  uint64_t identidade = iaIdentidade();
  if (!iaAutorizada() || !iaIdValido(conjunto, 48) || !cand || n < 1 || n > IALEG_MAX_CANDIDATAS ||
      !iaBase(base, sizeof base)) return 0;
  if (!idiomaPref || !*idiomaPref) idiomaPref = "pt-BR";
  if (!iaIdiomaValido(idiomaPref)) return 0;
  int filme = temporada == -1 && episodio == -1;
  if (!filme && (temporada < 0 || temporada > 100 || episodio < 0 || episodio > 2000)) return 0;
  for (int i = 0; i < n; i++) {
    if (!iaIdValido(cand[i].id, sizeof cand[i].id - 1) ||
        !memchr(cand[i].idioma, 0, sizeof cand[i].idioma) || !iaIdiomaValido(cand[i].idioma) ||
        !memchr(cand[i].rotulo, 0, sizeof cand[i].rotulo)) return 0;
    for (int k = 0; k < i; k++) if (!strcmp(cand[k].id, cand[i].id)) return 0;
  }

  DesJob *j = (DesJob *)calloc(1, sizeof *j);
  if (!j) return 0;
  j->identidade = identidade;
  // Corpo: metadados de candidatas, nunca conteudo nem url.
  size_t cap = 1024 + (size_t)n * 320;
  j->corpo = (char *)malloc(cap);
  if (!j->corpo) { free(j); return 0; }
  size_t o = 0;
  o += (size_t)snprintf(j->corpo + o, cap - o, "{\"conjunto\":\"");
  o += jsEscape(j->corpo + o, cap - o, conjunto);
  o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"tipo\":\"%s\"", filme ? "filme" : "episodio");
  if (!filme) o += (size_t)snprintf(j->corpo + o, cap - o,
      ",\"temporada\":%d,\"episodio\":%d", temporada, episodio);
  o += (size_t)snprintf(j->corpo + o, cap - o, ",\"idioma_alvo\":\"");
  o += jsEscape(j->corpo + o, cap - o, idiomaPref);
  o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"consentiu\":true,\"candidatas\":[");
  for (int i = 0; i < n; i++) {
    if (i) j->corpo[o++] = ',';
    o += (size_t)snprintf(j->corpo + o, cap - o, "{\"id\":\"");
    o += jsEscape(j->corpo + o, cap - o, cand[i].id);
    o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"idioma\":\"");
    o += jsEscape(j->corpo + o, cap - o, cand[i].idioma);
    o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"sdh\":%s,\"forcada\":false",
                          cand[i].sdh ? "true" : "false");
    char versao[96];
    iaVersao(cand[i].rotulo, versao, sizeof versao);
    if (versao[0]) {
      o += (size_t)snprintf(j->corpo + o, cap - o, ",\"versao\":\"");
      o += jsEscape(j->corpo + o, cap - o, versao);
      o += (size_t)snprintf(j->corpo + o, cap - o, "\"");
    }
    o += (size_t)snprintf(j->corpo + o, cap - o, "}");
  }
  o += (size_t)snprintf(j->corpo + o, cap - o, "]}");
  j->corpo[o] = 0;

  snprintf(j->url, sizeof j->url, "%s/v1/ia/legenda", base);
  for (int i = 0; i < n; i++) snprintf(j->ids[i], 24, "%s", cand[i].id);
  j->n = n;

  pthread_mutex_lock(&trava);
  desGeracao++;
  j->gen = desGeracao;
  desEstado = IALEG_PENDENTE;
  desN = 0;
  pthread_mutex_unlock(&trava);

  if (!iaIniciarFio(desempateFio, j)) {
    pthread_mutex_lock(&trava);
    if (j->gen == desGeracao) desEstado = IALEG_FALHOU;
    pthread_mutex_unlock(&trava);
    free(j->corpo);
    free(j);
    return 0;
  }
  return 1;
}

int ialegenda_desempate_estado(unsigned *geracao) {
  pthread_mutex_lock(&trava);
  int e = desEstado;
  if (geracao) *geracao = desGenResposta;
  pthread_mutex_unlock(&trava);
  return e;
}

int ialegenda_desempate_resultado(unsigned geracao, char ids[][24], int max) {
  if (!ids || max < 1 || !iaAutorizada()) return 0;
  uint64_t identidade = iaIdentidade();
  pthread_mutex_lock(&trava);
  int n = 0;
  if (desEstado == IALEG_PRONTO && geracao == desGenResposta && desIdentidade == identidade) {
    n = desN < max ? desN : max;
    for (int i = 0; i < n; i++) snprintf(ids[i], 24, "%s", desIds[i]);
  }
  pthread_mutex_unlock(&trava);
  return n;
}

void ialegenda_desempate_cancelar(void) {
  pthread_mutex_lock(&trava);
  desGeracao++;
  desEstado = IALEG_DESOCUPADO;
  desN = 0;
  pthread_mutex_unlock(&trava);
}

/* ----------------------------- traducao --------------------------------- */

typedef struct {
  unsigned gen;
  uint64_t identidade;
  char url[448];
  char *corpo;
  int n;
  char ids[IALEG_MAX_FALAS][24];
  int aguardarSeg;
  int byok;
  char chave[IALEG_BYOK_CHAVE_MAX];
} TraJob;

// O callback de progresso da rede nao consulta disco, configuracao ou UI.
// O cancelamento invalida tanto a transferencia quanto sua publicacao.
static int iaParar(void *u) {
  TraJob *j = (TraJob *)u;
  if (j->identidade != iaIdentidade() || !cfgAtivo) return 1;
  int perfil = iaPerfil();
  pthread_mutex_lock(&trava);
  int parar = j->gen != traGeracao || !perfilConsentido || perfilConsentido != perfil ||
              j->identidade != identidadeConsentida;
  pthread_mutex_unlock(&trava);
  return parar;
}

static int iaUrlTraducaoPermitida(const TraJob *j) {
  if (j->byok) return !strcmp(j->url, IALEG_GEMINI_URL);
  return iaMesmoServidor(j->url, "/v1/ia/traduzir");
}

static char *iaEnviar(TraJob *j, const char **cab, int *http) {
  if (iaParar(j) || !ialegenda_consentimento() || !iaUrlTraducaoPermitida(j)) return NULL;
#ifndef NV_TESTE_IALEGENDA
  if (posterAtual == posterReal) {
    RedePedido pedido = {0};
    RedeResposta resposta = {0};
    pedido.metodo = "POST";
    pedido.url = j->url;
    pedido.cabecalhos = cab;
    pedido.corpo = j->corpo;
    pedido.n_corpo = strlen(j->corpo);
    pedido.prazo_ms = IALEG_TIMEOUT_SEG * 1000;
    pedido.max_bytes = IALEG_RESP_MAX;
    pedido.parar = iaParar;
    pedido.parar_usuario = j;
    char *retorno = NULL;
    if (rede_pedir(&pedido, &resposta) && resposta.erro == REDE_OK) {
      *http = resposta.status;
      j->aguardarSeg = resposta.retry_after_s;
      retorno = resposta.corpo;
      resposta.corpo = NULL;
    }
    rede_resposta_limpar(&resposta);
    return retorno;
  }
#endif
  return posterAtual(j->url, IALEG_TIMEOUT_SEG, cab, j->corpo, http);
}

static int iaLerFalas(TraJob *j, const AioJsonNode *falas) {
  if (!falas || falas->type != AIOJSON_OBJECT) return 0;
  char *salvas[IALEG_MAX_FALAS] = {0};
  int ok = 0, n = 0;
  for (AioJsonMember *m = falas->u.obj.first; m; m = m->next) {
    int i = 0;
    while (i < j->n && (strlen(j->ids[i]) != m->keyLen ||
           memcmp(j->ids[i], m->key, m->keyLen))) i++;
    if (i == j->n || salvas[i] || !m->val || m->val->type != AIOJSON_STRING) goto fim;
    size_t tam = m->val->u.str.len;
    if (!tam || tam >= sizeof ((IaLegFala *)0)->texto) goto fim;
    salvas[i] = malloc(tam + 1);
    if (!salvas[i]) goto fim;
    memcpy(salvas[i], m->val->u.str.text, tam);
    salvas[i][tam] = '\0';
    // O campo e uma fala. Uma resposta com novos intervalos e invalida.
    if (strlen(salvas[i]) != tam || !iaTexto(salvas[i], 1000) ||
        strstr(salvas[i], "-->")) goto fim;
    n++;
  }
  if (n != j->n || iaParar(j) || !ialegenda_consentimento()) goto fim;
  pthread_mutex_lock(&trava);
  if (j->gen == traGeracao && perfilConsentido) {
    for (int i = 0; i < n; i++) {
      traTextos[i] = salvas[i];
      salvas[i] = NULL;
    }
    traGenResposta = j->gen;
    traEstado = IALEG_PRONTO;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
fim:
  for (int i = 0; i < j->n; i++) free(salvas[i]);
  return ok;
}

// Junta os trechos textuais do generateContent, ignorando partes de
// pensamento. A resposta util e o JSON interno pedido no prompt; qualquer
// markdown ou explicacao extra derruba a validacao estrita de iaLerFalas.
static char *iaGeminiTexto(const char *resp) {
  if (!resp) return NULL;
  AioJsonArena arena;
  AioJsonDoc doc;
  char *out = NULL;
  if (!aiojson_arena_init(&arena, IALEG_RESP_MAX)) return NULL;
  if (aiojson_parse(&arena, resp, strlen(resp), &doc) != AIOJSON_OK || !doc.root) goto fim;
  const AioJsonNode *cands = aiojson_obj_get(doc.root, "candidates");
  if (!cands || cands->type != AIOJSON_ARRAY) goto fim;
  for (AioJsonElem *ce = cands->u.arr.first; ce && !out; ce = ce->next) {
    const AioJsonNode *cand = ce->val;
    if (!cand || cand->type != AIOJSON_OBJECT) continue;
    const AioJsonNode *content = aiojson_obj_get(cand, "content");
    const AioJsonNode *parts = content ? aiojson_obj_get(content, "parts") : NULL;
    if (!parts || parts->type != AIOJSON_ARRAY) continue;
    size_t cap = 1024, n = 0;
    out = malloc(cap);
    if (!out) goto fim;
    out[0] = 0;
    for (AioJsonElem *pe = parts->u.arr.first; pe; pe = pe->next) {
      const AioJsonNode *part = pe->val;
      if (!part || part->type != AIOJSON_OBJECT) continue;
      const AioJsonNode *thought = aiojson_obj_get(part, "thought");
      if (thought && thought->type == AIOJSON_BOOL && thought->u.boolVal) continue;
      const AioJsonNode *txt = aiojson_obj_get(part, "text");
      if (!txt || txt->type != AIOJSON_STRING) continue;
      while (n + txt->u.str.len + 1 > cap) {
        if (cap >= IALEG_RESP_MAX) { free(out); out = NULL; goto fim; }
        cap *= 2;
        char *novo = realloc(out, cap);
        if (!novo) { free(out); out = NULL; goto fim; }
        out = novo;
      }
      memcpy(out + n, txt->u.str.text, txt->u.str.len);
      n += txt->u.str.len;
      out[n] = 0;
    }
    if (!out[0]) { free(out); out = NULL; }
  }
fim:
  aiojson_arena_free(&arena);
  return out;
}

// So o erro estruturado da rota desliga a opcao. Um proxy, uma queda de
// rede ou um 503 transitorio continuam permitindo nova tentativa explicita.
static int iaTraducaoDesligada(int http, const char *resp) {
  if (http != 503 || !resp || strlen(resp) > 1024) return 0;
  AioJsonArena arena;
  AioJsonDoc doc;
  int desligada = 0;
  if (aiojson_arena_init(&arena, 4096) &&
      aiojson_parse(&arena, resp, strlen(resp), &doc) == AIOJSON_OK && doc.root) {
    const AioJsonNode *e = aiojson_obj_get(doc.root, "erro");
    if (e && e->type == AIOJSON_STRING) {
      const char *const motivos[] = {"traducao desligada", "ia desligada", "ia sem configuracao"};
      for (size_t i = 0; i < sizeof motivos / sizeof *motivos; i++) {
        if (e->u.str.len == strlen(motivos[i]) && !memcmp(e->u.str.text, motivos[i], e->u.str.len))
          desligada = 1;
      }
    }
  }
  aiojson_arena_free(&arena);
  return desligada;
}

static void *traducaoFio(void *u) {
  TraJob *j = (TraJob *)u;
  const char *cab[6] = {0};
  char aut[NV_AUT_TAM], via[64], perfil[128], cabChave[128];
  int http = 0, ok = 0, autenticado = 0;
  char *resp = NULL;

  cab[0] = "Content-Type: application/json";
  if (j->byok) {
    if (!iaParar(j) && snprintf(cabChave, sizeof cabChave, "x-goog-api-key: %s", j->chave)
        < (int)sizeof cabChave) {
      cab[1] = cabChave;
      autenticado = 1;
    }
  } else {
    autenticado = !iaParar(j) &&
        montarAuth(cab + 1, aut, sizeof aut, via, sizeof via, perfil, sizeof perfil);
  }
  pthread_mutex_lock(&trava);
  if (j->gen == traGeracao) {
    j->corpo = traFila;
    traFila = NULL;
  }
  pthread_mutex_unlock(&trava);
  if (autenticado && j->corpo) resp = iaEnviar(j, cab, &http);
  if (j->byok) iaZerar(cabChave, sizeof cabChave);
  free(j->corpo);

  if (resp && http >= 200 && http < 300 && !iaParar(j)) {
    char *geminiJson = j->byok ? iaGeminiTexto(resp) : NULL;
    const char *fonte = j->byok ? geminiJson : resp;
    if (fonte) {
      AioJsonArena arena;
      AioJsonDoc doc;
      if (aiojson_arena_init(&arena, IALEG_RESP_MAX) &&
          aiojson_parse(&arena, fonte, strlen(fonte), &doc) == AIOJSON_OK) {
        const AioJsonNode *raiz = doc.root;
        const AioJsonNode *falas = raiz ? aiojson_obj_get(raiz, "falas") : NULL;
        ok = iaLerFalas(j, falas);
      }
      aiojson_arena_free(&arena);
    }
    free(geminiJson);
  }
  if (!ok) {
    int64_t agora = (int64_t)time(NULL);
    int desligada = iaTraducaoDesligada(http, resp);
    pthread_mutex_lock(&trava);
    if (j->gen == traGeracao) {
      traEstado = http == 429 ? IALEG_COTA : desligada ? IALEG_DESLIGADA : IALEG_FALHOU;
      if (http == 429) {
        cotaIdentidade = j->identidade;
        cotaPerfil = perfilConsentido;
        tentarApos = 0;
        // Um lote em cache ainda pode ser servido mesmo com a cota diaria
        // esgotada. Respeitar o prazo explicito e exigir gesto para repetir.
        if (j->aguardarSeg > 0) tentarApos = agora + j->aguardarSeg;
      }
    }
    pthread_mutex_unlock(&trava);
  }
  free(resp);
  iaZerar(j->chave, sizeof j->chave);
  free(j);
  return NULL;
}

int ialegenda_traducao_espera_s(void) {
  uint64_t id = iaIdentidade();
  int p = iaPerfil();
  pthread_mutex_lock(&trava);
  int64_t ate = cotaPerfil == p && cotaIdentidade == id ? tentarApos : 0;
  pthread_mutex_unlock(&trava);
  if (!ate) return 0;
  int64_t espera = ate - (int64_t)time(NULL);
  return espera <= 0 ? 0 : espera >= INT_MAX ? INT_MAX : (int)espera;
}

int ialegenda_traducao_em_intervalo(void) {
  return ialegenda_traducao_espera_s() > 0;
}

int ialegenda_traducao_pedir(const char *conjunto, const IaLegFala *falas, int n) {
  // Sem consentimento NADA sai: nem pedido se monta, nem chave se le.
  uint64_t identidade = iaIdentidade();
  if (!ialegenda_consentimento() || ialegenda_traducao_em_intervalo() || !iaIdValido(conjunto, 48) ||
      !falas || n < 1 || n > IALEG_MAX_FALAS) return 0;
  size_t cap = 1536;
  for (int i = 0; i < n; i++) {
    if (!iaIdValido(falas[i].id, sizeof falas[i].id - 1) ||
        !memchr(falas[i].texto, 0, sizeof falas[i].texto) ||
        !ialegenda_fala_valida(falas[i].texto)) return 0;
    for (int k = 0; k < i; k++) if (!strcmp(falas[k].id, falas[i].id)) return 0;
    cap += strlen(falas[i].texto) * 2 + 128;
  }

  char base[416] = "";
  char chave[IALEG_BYOK_CHAVE_MAX];
  int byok = iaChaveGemini(chave, sizeof chave);
  if (!byok && !iaBase(base, sizeof base)) return 0;

  TraJob *j = (TraJob *)calloc(1, sizeof *j);
  if (!j) return 0;
  j->identidade = identidade;
  j->byok = byok;
  j->corpo = (char *)malloc(cap);
  if (!j->corpo) { free(j); return 0; }
  size_t o = 0;
  if (byok) {
    // Piloto travado no contrato do worker: en -> pt-BR. O prompt nao leva
    // titulo, instante, URL, perfil ou a chave; so os textos da janela.
    o += (size_t)snprintf(j->corpo + o, cap - o, "{\"contents\":[{\"parts\":[{\"text\":\"");
    o += jsEscape(j->corpo + o, cap - o,
        "Translate every subtitle line from English into Brazilian Portuguese. "
        "Return valid JSON only, without markdown or explanation, exactly shaped "
        "{\"falas\":{\"<id>\":\"<translation>\"}}. Include every input id exactly once. "
        "Never add ids, omit ids, include timings, nor translate timestamps. Lines:\n");
    j->corpo[o++] = '[';
    for (int i = 0; i < n; i++) {
      if (i) j->corpo[o++] = ',';
      o += jsEscape(j->corpo + o, cap - o, "{\"id\":\"");
      o += jsEscape(j->corpo + o, cap - o, falas[i].id);
      o += jsEscape(j->corpo + o, cap - o, "\",\"texto\":\"");
      o += jsEscape(j->corpo + o, cap - o, falas[i].texto);
      o += jsEscape(j->corpo + o, cap - o, "\"}");
    }
    j->corpo[o++] = ']';
    o += (size_t)snprintf(j->corpo + o, cap - o,
        "\"}]}],\"generationConfig\":{\"temperature\":0.1,\"responseMimeType\":\"application/json\"}}");
  } else {
    o += (size_t)snprintf(j->corpo + o, cap - o, "{\"conjunto\":\"");
    o += jsEscape(j->corpo + o, cap - o, conjunto);
    // Piloto travado no worker: en -> pt-BR. Tempos NUNCA sao enviados.
    o += (size_t)snprintf(j->corpo + o, cap - o,
        "\",\"idioma_origem\":\"en\",\"idioma_alvo\":\"pt-BR\",\"consentiu\":true,\"blocos\":[");
    for (int i = 0; i < n; i++) {
      if (i) j->corpo[o++] = ',';
      o += (size_t)snprintf(j->corpo + o, cap - o, "{\"id\":\"");
      o += jsEscape(j->corpo + o, cap - o, falas[i].id);
      o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"texto\":\"");
      o += jsEscape(j->corpo + o, cap - o, falas[i].texto);
      o += (size_t)snprintf(j->corpo + o, cap - o, "\"}");
    }
    o += (size_t)snprintf(j->corpo + o, cap - o, "]}");
  }
  j->corpo[o] = 0;

  if (o > IALEG_MAX_CORPO_TRAD || iaIdentidade() != identidade || !ialegenda_consentimento()) {
    free(j->corpo);
    free(j);
    return 0;
  }
  if (byok) snprintf(j->url, sizeof j->url, "%s", IALEG_GEMINI_URL);
  else snprintf(j->url, sizeof j->url, "%s/v1/ia/traduzir", base);
  for (int i = 0; i < n; i++) snprintf(j->ids[i], 24, "%s", falas[i].id);
  j->n = n;

  int perfil = iaPerfil();
  pthread_mutex_lock(&trava);
  if (!perfilConsentido || perfilConsentido != perfil || identidade != identidadeConsentida) {
    pthread_mutex_unlock(&trava);
    free(j->corpo);
    free(j);
    return 0;
  }
  free(traFila);
  traFila = j->corpo;
  j->corpo = NULL;
  traGeracao++;
  j->gen = traGeracao;
  traEstado = IALEG_PENDENTE;
  for (int i = 0; i < IALEG_MAX_FALAS; i++) { free(traTextos[i]); traTextos[i] = NULL; }
  memcpy(traUrl, j->url, sizeof traUrl);
  traN = n;
  memcpy(traIds, j->ids, sizeof j->ids);
  pthread_mutex_unlock(&trava);

  if (byok) memcpy(j->chave, chave, sizeof j->chave);
  iaZerar(chave, sizeof chave);
  if (!iaIniciarFio(traducaoFio, j)) {
    pthread_mutex_lock(&trava);
    if (j->gen == traGeracao) {
      free(traFila); traFila = NULL;
      traEstado = IALEG_FALHOU;
    }
    pthread_mutex_unlock(&trava);
    iaZerar(j->chave, sizeof j->chave);
    free(j);
    return 0;
  }
  return 1;
}

int ialegenda_traducao_estado(unsigned *geracao) {
  pthread_mutex_lock(&trava);
  int e = traEstado;
  if (geracao) *geracao = traGenResposta;
  pthread_mutex_unlock(&trava);
  return e;
}

int ialegenda_traducao_texto(unsigned geracao, const char *id, char *dst, size_t tam) {
  if (!id || !dst || !tam) return 0;
  int achou = 0, perfil = iaPerfil();
  uint64_t identidade = iaIdentidade();
  pthread_mutex_lock(&trava);
  if (traEstado == IALEG_PRONTO && geracao == traGenResposta && perfilConsentido &&
      perfil == perfilConsentido && identidade == identidadeConsentida) {
    for (int i = 0; i < traN; i++) {
      if (!strcmp(traIds[i], id) && traTextos[i]) {
        snprintf(dst, tam, "%s", traTextos[i]);
        achou = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return achou;
}

static void iaCancelarTraducaoLocked(void) {
  traGeracao++;
  free(traFila); traFila = NULL;
  traEstado = IALEG_DESOCUPADO;
  for (int i = 0; i < IALEG_MAX_FALAS; i++) { free(traTextos[i]); traTextos[i] = NULL; }
  traN = 0;
}

void ialegenda_traducao_cancelar(void) {
  pthread_mutex_lock(&trava);
  iaCancelarTraducaoLocked();
  pthread_mutex_unlock(&trava);
}
