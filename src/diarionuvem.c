// O COFRE DO DIARIO NA NUVEM (diarionuvem.h).
//
// FIOS: no maximo UM pedido em voo (`ocupado`). O fio recebe tudo copiado
// (url, cabecalhos, corpo, perfil) e devolve so um resultado atomico; quem
// mexe no Diario com a resposta e o laco principal (diarionuvem_passo), com o
// perfil que o pedido levou — trocar de perfil no meio nao mistura diarios.
// Falha de rede: espera 60 s e tenta de novo; 409 "cofre" = o servidor nao tem
// o consentimento (outra TV desligou): o estado local volta a "nao".
#include "diarionuvem.h"
#include "diario.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "jsw.h"
#include "perfis.h"
#include "rede.h"
#include "sessao.h"
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "nvbackend.h"
#ifndef NV_REC_URL
#define NV_REC_URL ""
#endif

#define LOTE_MAX 100          // 200 e o teto do servidor; titulos longos passam de 64 KB
#define ESPERA_FALHA_S 60
#define FOLGA_S 10

enum { J_NADA, J_COFRE, J_LOTE, J_RESTAURAR };

typedef struct {
  int tipo, perfil, ligado;
  unsigned dono;
  char url[512], aut[1200], via[40], pf[40];
  char *corpo;
  // resultado
  int status;
  char *resp;
  int n; DiarioEntrada *env;       // o que subiu (para confirmar)
} Job;

static _Atomic int ocupado;        // 1 = fio em voo
static _Atomic(Job *) pronto;      // resultado esperando o laco principal
static long long esperarAte;
static int restaurarPend[CONTA_PERFIL_MAX + 1];
static long long restaurarDesde[CONTA_PERFIL_MAX + 1];

// Declaradas em diario.c, fora da API publica (so o cofre usa).
int  diario_nuvem_lote(int perfil, DiarioEntrada *v, int max);
void diario_nuvem_confirmar(int perfil, const DiarioEntrada *v, int n);
int  diario_adicionar_lote_nuvem(int perfil, const DiarioEntrada *v, int n, unsigned dono);

// ------------------------------------------------------------------ puro

void diarionuvem_chave(const DiarioEntrada *e, char *d, unsigned t) {
  if (e->temporada || e->episodio) snprintf(d, t, "%s_s%de%d", e->id, e->temporada, e->episodio);
  else snprintf(d, t, "%s", e->id);
}

unsigned diarionuvem_json_lote(const DiarioEntrada *v, int n, char *dst, unsigned tam) {
  Jsw w;
  int i;
  unsigned r = 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_chave(&w, "itens");
  jsw_arr_ini(&w);
  for (i = 0; i < n; i++) {
    const DiarioEntrada *e = &v[i];
    char chave[64], titulo[160], o[2] = { e->origem, 0 };
    int ano = 0;
    diarionuvem_chave(e, chave, sizeof chave);
    diario_nome(e->id, titulo, sizeof titulo, &ano, NULL, 0);
    jsw_obj_ini(&w);
    jsw_cs(&w, "chave", chave);
    jsw_ci(&w, "quando", e->quando);
    jsw_ci(&w, "nota10", e->nota10);
    jsw_ci(&w, "flags", e->flags & 0x1ff);
    jsw_ci(&w, "tags", e->tags & 0xfff);
    jsw_ci(&w, "cor", e->cor);
    jsw_ci(&w, "seg", e->seg);
    jsw_ci(&w, "hora", e->hora);
    jsw_cs(&w, "origem", o);
    jsw_ci(&w, "tmdb", e->tmdb);
    jsw_ci(&w, "dormiu", e->dormiuSeg);
    jsw_ci(&w, "dur", e->durSeg);
    jsw_ci(&w, "com", e->comPerfis);
    if (titulo[0]) jsw_cs(&w, "titulo", titulo);
    if (ano > 0) jsw_ci(&w, "ano", ano);
    jsw_obj_fim(&w);
  }
  jsw_arr_fim(&w);
  jsw_obj_fim(&w);
  if (!w.erro && jsw_texto_final(&w) && w.n < tam) { memcpy(dst, jsw_texto_final(&w), w.n + 1); r = (unsigned)w.n; }
  jsw_livre(&w);
  return r;
}

static int chaveCharOk(unsigned char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == ':' || c == '.' || c == '_' || c == '-';
}

// A chave do contrato e ASCII simples. Ler o valor cru impede que \u0000 ou
// outro escape decodificado vire um prefixo de C string ou esconda truncamento.
static int extrairChave(const char *p, const char *f, char *id, size_t tam, int *t, int *ep) {
  const char *v;
  char *suf = NULL, *x;
  char chave[64];
  size_t n = 0;
  int nt = 0, ne = 0;
  long tv = 0, ev = 0;
  *t = *ep = 0;
  v = js_valor_raiz_em(p, f, "chave");
  if (!v || *v != '"') return 0;
  for (v++; v < f && *v && *v != '"'; v++) {
    unsigned char c = (unsigned char)*v;
    if (!chaveCharOk(c) || n + 1 >= sizeof chave) return 0;
    chave[n++] = (char)c;
  }
  if (v >= f || *v != '"' || !n) return 0;
  chave[n] = 0;
  for (x = strstr(chave, "_s"); x; x = strstr(x + 1, "_s")) suf = x;
  if (suf) {
    const char *q = suf + 2;
    while (*q >= '0' && *q <= '9' && nt < 5) { tv = tv * 10 + (*q - '0'); q++; nt++; }
    if (nt >= 1 && nt <= 4 && *q == 'e') {
      q++;
      while (*q >= '0' && *q <= '9' && ne < 6) { ev = ev * 10 + (*q - '0'); q++; ne++; }
      if (ne >= 1 && ne <= 5 && !*q && tv <= 32767 && ev <= 32767) {
        *t = (int)tv; *ep = (int)ev;
        *suf = 0;
      }
    }
  }
  if (!chave[0] || strlen(chave) > 40 || strlen(chave) >= tam) return 0;
  snprintf(id, tam, "%s", chave);
  return id[0] != 0;
}

static const char *pulaBranco(const char *p) {
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  return p;
}

// O pull do diario e uma unidade atomica: um prefixo bem-formado seguido de
// corte na rede nunca pode virar meia restauracao. O js.c e tolerante de
// proposito; aqui o cofre valida o documento inteiro antes de aplicar algo.
static const char *jsonValorFim(const char *p, int prof);

static int jsonHex4(const char *p) {
  for (int i = 0; i < 4; i++) {
    char c = p[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return 0;
  }
  return 1;
}

static const char *jsonTextoFim(const char *p) {
  if (*p != '"') return NULL;
  for (p++; *p; p++) {
    unsigned char c = (unsigned char)*p;
    if (c == '"') return p + 1;
    if (c < 0x20) return NULL;
    if (c == '\\') {
      p++;
      if (!*p) return NULL;
      if (*p == 'u') {
        if (!jsonHex4(p + 1)) return NULL;
        p += 4;
      } else if (!strchr("\"\\/bfnrt", *p)) {
        return NULL;
      }
    }
  }
  return NULL;
}

static const char *jsonNumeroFim(const char *p) {
  if (*p == '-') p++;
  if (*p == '0') p++;
  else {
    if (*p < '1' || *p > '9') return NULL;
    while (*p >= '0' && *p <= '9') p++;
  }
  if (*p == '.') {
    p++;
    if (*p < '0' || *p > '9') return NULL;
    while (*p >= '0' && *p <= '9') p++;
  }
  if (*p == 'e' || *p == 'E') {
    p++;
    if (*p == '+' || *p == '-') p++;
    if (*p < '0' || *p > '9') return NULL;
    while (*p >= '0' && *p <= '9') p++;
  }
  return p;
}

static const char *jsonArrayFim(const char *p, int prof) {
  p = pulaBranco(p + 1);
  if (*p == ']') return p + 1;
  for (;;) {
    p = jsonValorFim(p, prof + 1);
    if (!p) return NULL;
    p = pulaBranco(p);
    if (*p == ']') return p + 1;
    if (*p != ',') return NULL;
    p = pulaBranco(p + 1);
  }
}

static const char *jsonObjetoFim(const char *p, int prof) {
  p = pulaBranco(p + 1);
  if (*p == '}') return p + 1;
  for (;;) {
    p = jsonTextoFim(p);
    if (!p) return NULL;
    p = pulaBranco(p);
    if (*p != ':') return NULL;
    p = jsonValorFim(pulaBranco(p + 1), prof + 1);
    if (!p) return NULL;
    p = pulaBranco(p);
    if (*p == '}') return p + 1;
    if (*p != ',') return NULL;
    p = pulaBranco(p + 1);
  }
}

static const char *jsonValorFim(const char *p, int prof) {
  if (prof > 96) return NULL;
  p = pulaBranco(p);
  if (*p == '{') return jsonObjetoFim(p, prof);
  if (*p == '[') return jsonArrayFim(p, prof);
  if (*p == '"') return jsonTextoFim(p);
  if (*p == '-' || (*p >= '0' && *p <= '9')) return jsonNumeroFim(p);
  if (!strncmp(p, "true", 4)) return p + 4;
  if (!strncmp(p, "false", 5)) return p + 5;
  if (!strncmp(p, "null", 4)) return p + 4;
  return NULL;
}

static int jsonDocumentoCompleto(const char *json) {
  const char *p;
  if (!json) return 0;
  p = pulaBranco(json);
  if (*p != '{') return 0;
  p = jsonValorFim(p, 0);
  return p && *pulaBranco(p) == 0;
}

static int jsonInteiroValor(const char *p, long long *out) {
  unsigned long long x = 0, lim = (unsigned long long)LLONG_MAX;
  int neg = 0;
  if (*p == '-') { neg = 1; p++; lim++; }
  if (*p < '0' || *p > '9') return 0;
  while (*p >= '0' && *p <= '9') {
    unsigned d = (unsigned)(*p - '0');
    if (x > (lim - d) / 10) return 0;
    x = x * 10 + d;
    p++;
  }
  if (*p == '.' || *p == 'e' || *p == 'E') return 0;
  if (neg) *out = x == lim ? LLONG_MIN : -(long long)x;
  else *out = (long long)x;
  return 1;
}

static int jsonInteiroRaiz(const char *json, const char *fim, const char *chave, long long *out) {
  const char *p = js_valor_raiz_em(json, fim, chave);
  return p && jsonInteiroValor(p, out) && *out >= 0;
}

static int jsonInteiroCampo(const char *json, const char *fim, const char *chave,
                            long long padrao, long long *out) {
  const char *p = js_valor_raiz_em(json, fim, chave);
  if (!p) { *out = padrao; return 1; }
  return jsonInteiroValor(p, out);
}

#define DIARIO_MS_MAX 999999999999999LL

static int pullMetaLer(const char *json, const char *fim, long long *mais, long long *ate) {
  if (!jsonInteiroRaiz(json, fim, "mais", mais) || (*mais != 0 && *mais != 1) ||
      !jsonInteiroRaiz(json, fim, "ate", ate) || *ate > DIARIO_MS_MAX) return 0;
  return 1;
}

typedef struct {
  long long quando, nota10, flags, tags, cor, seg, hora, tmdb, dormiu, dur, com, ano, atualizado;
} DiarioNumeros;

static int entradaNumerosLer(const char *p, const char *f, DiarioNumeros *n) {
  long long agora = (long long)time(NULL);
  if (!jsonInteiroCampo(p, f, "quando", 0, &n->quando) || n->quando <= 0 || n->quando > agora + 2 * 86400 + 300) return 0;
  if (!jsonInteiroCampo(p, f, "atualizado", 0, &n->atualizado) || n->atualizado <= 0 || n->atualizado > DIARIO_MS_MAX) return 0;
  if (!jsonInteiroCampo(p, f, "nota10", 0, &n->nota10) || n->nota10 < 0 || n->nota10 > 10) return 0;
  if (!jsonInteiroCampo(p, f, "flags", 0, &n->flags) || n->flags < 0 || n->flags > 511) return 0;
  if (!jsonInteiroCampo(p, f, "tags", 0, &n->tags) || n->tags < 0 || n->tags > 4095) return 0;
  if (!jsonInteiroCampo(p, f, "cor", 0, &n->cor) || n->cor < 0 || n->cor > 16777215) return 0;
  if (!jsonInteiroCampo(p, f, "seg", 0, &n->seg) || n->seg < 0 || n->seg > INT_MAX) return 0;
  if (!jsonInteiroCampo(p, f, "hora", -1, &n->hora) || n->hora < -1 || n->hora > 10000000) return 0;
  if (!jsonInteiroCampo(p, f, "tmdb", 0, &n->tmdb) || n->tmdb < 0 || n->tmdb > 2000000000) return 0;
  if (!jsonInteiroCampo(p, f, "dormiu", 0, &n->dormiu) || n->dormiu < 0 || n->dormiu > INT_MAX) return 0;
  if (!jsonInteiroCampo(p, f, "dur", 0, &n->dur) || n->dur < 0 || n->dur > INT_MAX) return 0;
  if (!jsonInteiroCampo(p, f, "com", 0, &n->com) || n->com < 0 || n->com > INT_MAX) return 0;
  if (!jsonInteiroCampo(p, f, "ano", 0, &n->ano) || n->ano < 0 || n->ano > 3000) return 0;
  return 1;
}

static int origemCampoLer(const char *p, const char *f, char *out) {
  const char *ov = js_valor_raiz_em(p, f, "origem");
  char orig[4];
  if (!ov) { *out = DIARIO_ORIG_PLAYER; return 1; }
  if (*ov != '"' || !js_texto(p, f, "origem", orig, sizeof orig) || orig[1] || !diario_regra_confianca(orig[0])) return 0;
  *out = orig[0];
  return 1;
}

// estado: 0 ausente, 1 vazio presente, 2 com objetos, -1 malformado.
static const char *arrayItensRaiz(const char *json, const char *fim, int *estado) {
  const char *v = js_valor_raiz_em(json, fim, "itens"), *p;
  *estado = -1;
  if (!v) { *estado = 0; return NULL; }
  if (*v != '[') return NULL;
  p = pulaBranco(v + 1);
  if (*p == ']') { *estado = 1; return NULL; }
  if (*p != '{') return NULL;
  *estado = 2;
  return p;
}

// Confere todos os elementos antes do preenchimento real: a leitura nao pode
// deixar nem titulo em cache quando um item posterior invalida a resposta.
static int arrayEntradasValido(const char *a, int max, long long *maxAtualizado, long long minAtualizado) {
  const char *p;
  int n = 0;
  if (maxAtualizado) *maxAtualizado = 0;
  if (!a || *a != '{') return -1;
  for (p = a; p && *p; ) {
    const char *f;
    char id[DIARIO_ID_MAX], origem = 0;
    int t = 0, ep = 0;
    if (*p != '{' || n >= max) return -1;
    f = js_fim(p);
    if (!f || !*f) return -1;
    { DiarioNumeros dn;
      if (!extrairChave(p, f, id, sizeof id, &t, &ep) || !id[0] || !entradaNumerosLer(p, f, &dn) ||
          dn.atualizado <= minAtualizado || !origemCampoLer(p, f, &origem)) return -1;
      if (maxAtualizado && dn.atualizado > *maxAtualizado) *maxAtualizado = dn.atualizado;
    }
    n++;
    p = pulaBranco(f);
    if (*p == ',') {
      p = pulaBranco(p + 1);
      if (*p != '{') return -1;
      continue;
    }
    if (*p == ']') break;
    return -1;
  }
  return n;
}

static void cacheTitulosResposta(const char *json) {
  const char *a, *p, *fimC = json + strlen(json);
  int estado = 0;
  a = arrayItensRaiz(json, fimC, &estado);
  if (!a) return;
  for (p = a; p && *p; ) {
    const char *f;
    char id[DIARIO_ID_MAX], titulo[160];
    int t = 0, ep = 0;
    long long ano = 0;
    if (*p != '{') return;
    f = js_fim(p);
    if (!f || !*f || !extrairChave(p, f, id, sizeof id, &t, &ep)) return;
    if (!jsonInteiroCampo(p, f, "ano", 0, &ano)) return;
    if (js_texto(p, f, "titulo", titulo, sizeof titulo) && titulo[0])
      diario_nome_definir(id, titulo, (int)ano, NULL);
    p = pulaBranco(f);
    if (*p == ',') { p = pulaBranco(p + 1); continue; }
    if (*p == ']') return;
    return;
  }
}

static int lerItensInterno(const char *json, DiarioEntrada *v, int max, int *mais, long long *ate,
                           long long *maxAtualizado, long long minAtualizado, int cacheTitulos) {
  const char *a, *p, *fimC;
  int n = 0;
  if (mais) *mais = 0;
  if (ate) *ate = 0;
  if (!json || !jsonDocumentoCompleto(json)) return -1;
  fimC = json + strlen(json);
  { long long maisV, ateV;
    if (!pullMetaLer(json, fimC, &maisV, &ateV)) return -1;
    if (mais) *mais = (int)maisV;
    if (ate) *ate = ateV;
  }
  { int estadoArr;
    a = arrayItensRaiz(json, fimC, &estadoArr);
    if (!a) return estadoArr == 1 ? 0 : -1;
  }
  if (arrayEntradasValido(a, max, maxAtualizado, minAtualizado) < 0) return -1;
  for (p = a; p && *p; ) {
    const char *f;
    char id[DIARIO_ID_MAX], titulo[160];
    DiarioEntrada *e;
    DiarioNumeros dn;
    int t = 0, ep = 0;
    if (!v || *p != '{' || n >= max) return -1;
    f = js_fim(p);
    if (!f || !*f) return -1;
    if (!extrairChave(p, f, id, sizeof id, &t, &ep) || !entradaNumerosLer(p, f, &dn)) return -1;
    e = &v[n];
    memset(e, 0, sizeof *e);
    snprintf(e->id, sizeof e->id, "%s", id);
    e->temporada = (short)t; e->episodio = (short)ep;
    e->tipo = (t || ep) ? DIARIO_SERIE : DIARIO_FILME;
    e->quando = dn.quando;
    e->nota10 = (unsigned char)dn.nota10;
    e->flags = (unsigned short)dn.flags;
    e->tags = (unsigned short)dn.tags;
    e->cor = (unsigned)dn.cor;
    e->seg = (int)dn.seg;
    e->hora = dn.hora > 167 ? -1 : (short)dn.hora;
    e->tmdb = (int)dn.tmdb;
    e->dormiuSeg = (int)dn.dormiu;
    e->durSeg = (int)dn.dur;
    e->comPerfis = (unsigned char)(dn.com & 255);
    if (!origemCampoLer(p, f, &e->origem)) return -1;
    if (!e->id[0] || e->quando <= 0) return -1;
    if (cacheTitulos && js_texto(p, f, "titulo", titulo, sizeof titulo) && titulo[0])
      diario_nome_definir(e->id, titulo, (int)dn.ano, NULL);
    n++;
    p = pulaBranco(f);
    if (*p == ',') {
      p = pulaBranco(p + 1);
      if (*p != '{') return -1;
      continue;
    }
    if (*p == ']') break;
    return -1;
  }
  return n;
}

int diarionuvem_ler_itens(const char *json, DiarioEntrada *v, int max, int *mais, long long *ate) {
  return lerItensInterno(json, v, max, mais, ate, NULL, 0, 1);
}

// ------------------------------------------------------------------ rede

int diarionuvem_disponivel(void) { char token[4096]; return NV_REC_URL[0] && sessao_logada() && sessao_token_copiar(token, sizeof token); }

static int cabecalhos(Job *j) {
  const ContaPerfil *p = perfis_item_ativo();
  char token[4096];
  if (!diarionuvem_disponivel() || !sessao_token_copiar(token, sizeof token)) return 0;
  snprintf(j->aut, sizeof j->aut, "Authorization: Bearer %s", token);
  snprintf(j->via, sizeof j->via, "X-Nuvio-Auth: nuvio");
  j->pf[0] = 0;
  // Mesma regra de recomenda.c: o perfil principal e a pessoa sem sufixo.
  if (p && !p->primario && p->indice >= 1) snprintf(j->pf, sizeof j->pf, "X-Nuvio-Perfil: %d", p->indice);
  j->perfil = perfis_ativo();
  j->dono = diario_dono_geracao();
  return 1;
}

static void *fio(void *u) {
  Job *j = u;
  const char *cab[4] = { j->aut, j->via, j->pf[0] ? j->pf : NULL, NULL };
  j->status = 0;
  if (j->tipo == J_RESTAURAR) j->resp = rede_baixar_st(j->url, 25, cab, &j->status);
  else j->resp = rede_postar_st(j->url, 25, cab, j->corpo ? j->corpo : "{}", &j->status);
  atomic_store(&pronto, j);
  return NULL;
}

static int disparar(Job *j) {
  pthread_t t;
  int z = 0;
  if (!atomic_compare_exchange_strong(&ocupado, &z, 1)) return 0;
  if (pthread_create(&t, NULL, fio, j)) { atomic_store(&ocupado, 0); return 0; }
  pthread_detach(t);
  return 1;
}

static void jobLivre(Job *j) {
  if (!j) return;
  free(j->corpo); free(j->resp); free(j->env); free(j);
}

static void pedirCofre(int perfil, int ligado) {
  Job *j = calloc(1, sizeof *j);
  if (!j) return;
  if (!cabecalhos(j)) { free(j); return; }
  if (j->perfil != perfil) {
    const ContaPerfil *p = NULL;
    for (int i = 0; i < perfis_n(); i++) {
      const ContaPerfil *candidate = perfis_item(i);
      if (candidate && candidate->indice == perfil) { p = candidate; break; }
    }
    if (!p) { free(j); return; }
    j->perfil = perfil;
    j->pf[0] = 0;
    if (!p->primario) snprintf(j->pf, sizeof j->pf, "X-Nuvio-Perfil: %d", p->indice);
  }
  j->tipo = J_COFRE; j->ligado = ligado;
  snprintf(j->url, sizeof j->url, "%s/v1/diario/cofre", NV_REC_URL);
  j->corpo = malloc(24);
  if (j->corpo) snprintf(j->corpo, 24, "{\"ligado\":%d}", ligado ? 1 : 0);
  if (!disparar(j)) { jobLivre(j); esperarAte = 0; }
}

static void pedirLote(void) {
  Job *j = calloc(1, sizeof *j);
  unsigned cap = LOTE_MAX * 520 + 64;
  if (!j) return;
  if (!cabecalhos(j)) { free(j); return; }
  j->env = calloc(LOTE_MAX, sizeof *j->env);
  j->corpo = malloc(cap);
  if (!j->env || !j->corpo) { jobLivre(j); return; }
  j->n = diario_nuvem_lote(j->perfil, j->env, LOTE_MAX);
  if (j->n <= 0 || !diarionuvem_json_lote(j->env, j->n, j->corpo, cap)) { jobLivre(j); return; }
  j->tipo = J_LOTE;
  snprintf(j->url, sizeof j->url, "%s/v1/diario/lote", NV_REC_URL);
  if (!disparar(j)) jobLivre(j);
}

static void pedirRestaurar(int perfil) {
  Job *j = calloc(1, sizeof *j);
  if (!j) return;
  if (!cabecalhos(j) || j->perfil != perfil) { free(j); return; }
  j->tipo = J_RESTAURAR;
  snprintf(j->url, sizeof j->url, "%s/v1/diario?desde=%lld&limite=500", NV_REC_URL, restaurarDesde[perfil]);
  if (!disparar(j)) jobLivre(j);
}


static void tratar(Job *j) {
  long long agora = (long long)time(NULL);
  int ok = j->status >= 200 && j->status < 300 && j->resp;
  if (j->dono != diario_dono_geracao()) return;
  if (j->tipo != J_COFRE && diario_nuvem_estado(j->perfil) != DIARIO_NUVEM_SIM) return;
  if (j->status == 409 && j->resp && strstr(j->resp, "cofre")) {
    // O servidor nao tem o consentimento: nada mais sobe ate a pessoa ligar.
    diario_nuvem_definir(j->perfil, DIARIO_NUVEM_NAO);
    printf("[diarionuvem] cofre desligado no servidor\n");
  } else if (!ok) {
    esperarAte = agora + ESPERA_FALHA_S;
    printf("[diarionuvem] falhou (%d), tenta em %d s\n", j->status, ESPERA_FALHA_S);
  } else if (j->tipo == J_COFRE) {
    diario_nuvem_consent_confirmar(j->perfil, j->ligado ? DIARIO_NUVEM_SIM : DIARIO_NUVEM_NAO);
    printf("[diarionuvem] cofre %s\n", j->ligado ? "ligado" : "desligado (apagado no servidor)");
    if (j->ligado && j->perfil >= 1 && j->perfil <= CONTA_PERFIL_MAX) {
      restaurarPend[j->perfil] = 1; restaurarDesde[j->perfil] = 0;
    }
  } else if (j->tipo == J_LOTE) {
    diario_nuvem_confirmar(j->perfil, j->env, j->n);
    printf("[diarionuvem] subiram %d\n", j->n);
    esperarAte = agora + 1;
  } else if (j->tipo == J_RESTAURAR) {
    static DiarioEntrada v[500];
    int mais = 0, n;
    long long ate = 0, maxAtualizado = 0;
    long long desdeAntes = restaurarDesde[j->perfil];
    n = lerItensInterno(j->resp, v, 500, &mais, &ate, &maxAtualizado, desdeAntes, 0);
    if (n < 0 || (n == 0 && (mais || ate != desdeAntes)) ||
        (n > 0 && (ate != maxAtualizado || (mais && n < 500)))) {
      esperarAte = agora + ESPERA_FALHA_S;
      printf("[diarionuvem] resposta invalida no pull\n");
    } else {
      int aceitou = 1;
      if (n > 0) {
        cacheTitulosResposta(j->resp);
        aceitou = diario_adicionar_lote_nuvem(j->perfil, v, n, j->dono) >= 0;
      }
      printf("[diarionuvem] restaurou %d%s%s\n", n > 0 ? n : 0, mais ? " (continua)" : "",
             aceitou ? "" : " (destino cheio/incerto)");
      if (!aceitou) {
        // Sem cursor novo: a mesma pagina precisa voltar ate caber com
        // seguranca. Marcar como restaurado aqui perderia os itens recusados.
        esperarAte = agora + ESPERA_FALHA_S;
      }
      else if (mais && ate > restaurarDesde[j->perfil]) restaurarDesde[j->perfil] = ate;
      else restaurarPend[j->perfil] = 0;
    }
  }
  fflush(stdout);
}

void diarionuvem_passo(void) {
  static long long ultimo;
  static unsigned dono;
  if (dono != diario_dono_geracao()) {
    dono = diario_dono_geracao();
    memset(restaurarPend, 0, sizeof restaurarPend);
    memset(restaurarDesde, 0, sizeof restaurarDesde);
    esperarAte = ultimo = 0;
  }
  Job *j = atomic_exchange(&pronto, NULL);
  long long agora;
  int p;
  if (j) { tratar(j); jobLivre(j); atomic_store(&ocupado, 0); }
  if (atomic_load(&ocupado) || !NV_REC_URL[0]) return;
  agora = (long long)time(NULL);
  if (agora < esperarAte || agora == ultimo) return;     // no maximo 1 decisao por segundo
  ultimo = agora;
  if (!diarionuvem_disponivel()) return;
  p = perfis_ativo();
  for (int perfil = 1; perfil <= CONTA_PERFIL_MAX; perfil++) {
    if (diario_nuvem_consent_pendente(perfil)) {
      pedirCofre(perfil, diario_nuvem_estado(perfil) == DIARIO_NUVEM_SIM);
      return;
    }
  }
  if (diario_nuvem_estado(p) != DIARIO_NUVEM_SIM) return;
  if (p >= 1 && p <= CONTA_PERFIL_MAX && restaurarPend[p]) { pedirRestaurar(p); return; }
  if (diario_nuvem_pendentes(p) > 0) { esperarAte = agora + FOLGA_S; pedirLote(); }
}

int diarionuvem_ligado(void) { return diario_nuvem_estado(0) == DIARIO_NUVEM_SIM; }

void diarionuvem_definir(int ligado) {
  if (!!ligado == diarionuvem_ligado()) return;
  diario_nuvem_definir(0, ligado ? DIARIO_NUVEM_SIM : DIARIO_NUVEM_NAO);
  // Desired consent stays pending on disk until the server acknowledges it.
  esperarAte = 0;
  if (!ligado) { int p = perfis_ativo(); restaurarPend[p] = 0; restaurarDesde[p] = 0; }
  if (diarionuvem_disponivel()) pedirCofre(perfis_ativo(), ligado);
}

void diarionuvem_perguntar_se_preciso(void) {
  if (!diarionuvem_disponivel() || diario_nuvem_estado(0) != DIARIO_NUVEM_NAO_PERGUNTADO) return;
  if (diario_n(0) <= 0 || ilha_tem("diario-cofre")) return;
  diarionuvem_mostrar_pergunta();
}

void diarionuvem_mostrar_pergunta(void) {
  static IlhaModal m;
  IlhaAvisoEx a;
  memset(&m, 0, sizeof m);
  memset(&a, 0, sizeof a);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Diário"));
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Guardar seu diário na sua conta?"));
  snprintf(m.texto, sizeof m.texto, "%s",
           i18n("Para não perder ao trocar de TV. Só você vê. Dá para desligar em Ajustes, e desligar apaga a cópia da conta."));
  snprintf(m.icone, sizeof m.icone, "aj_shield-check");
  m.tipo = ILHA_ACENTO; m.nBotoes = 2;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Guardar"));
  snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Agora não"));
  a.chave = "diario-cofre"; a.tipo = ILHA_ACENTO; a.icone = "aj_shield-check";
  a.texto = i18n("Guardar seu diário na sua conta?"); a.ms = 15000u; a.modal = &m; a.abrir = 1;
  ilha_avisar_ex(&a);
}

void diarionuvem_acao(int botao) {
  if (botao == 1) {
    diarionuvem_definir(1);
    ilha_avisar("diario-cofre-ok", ILHA_OK, "aj_shield-check", i18n("Seu diário fica guardado na sua conta."), 4000u, 0);
  } else if (botao == 2) {
    // "Agora nao" e resposta: nao pergunta de novo. Ajustes continua tendo a opcao.
    diario_nuvem_definir(0, DIARIO_NUVEM_NAO);
  }
}
