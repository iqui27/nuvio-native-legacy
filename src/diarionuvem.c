// O COFRE DO DIARIO NA NUVEM (diarionuvem.h).
//
// FIOS: no maximo UM pedido em voo (`ocupado`). O fio recebe tudo copiado
// (url, cabecalhos, corpo, perfil) e devolve so um resultado atomico; quem
// mexe no Diario com a resposta e o laco principal (diarionuvem_passo), com o
// perfil que o pedido levou — trocar de perfil no meio nao mistura diarios.
// Falha de rede: espera 60 s e tenta de novo; 409 "cofre" = o servidor nao tem
// o consentimento (outra TV desligou): o estado local volta a "nao".
#include "diarionuvem.h"
#include "dados.h"
#include "diario.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "jsw.h"
#include "perfis.h"
#include "rede.h"
#include "sessao.h"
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
#define PULL_PERIODO_S (15 * 60)

enum { J_NADA, J_COFRE, J_LOTE, J_RESTAURAR };

typedef struct {
  int tipo, perfil, ligado;
  unsigned dono;
  char url[512], aut[4128], via[40], pf[40];
  char *corpo;
  // resultado
  int status;
  char *resp;
  int n; DiarioEntrada *env;       // o que subiu (para confirmar)
  int nDel; DiarioEntrada *del;    // tombstones enviados (para confirmar)
} Job;

static _Atomic int ocupado;        // 1 = fio em voo
static _Atomic(Job *) pronto;      // resultado esperando o laco principal
static long long esperarAte;
static long long ultimoPasso;
static int forcarAgora;
static unsigned cursorDono;
static int cursorCarregado[CONTA_PERFIL_MAX + 1];
static int pullPend[CONTA_PERFIL_MAX + 1];
static int erroSync[CONTA_PERFIL_MAX + 1];
static long long syncDesde[CONTA_PERFIL_MAX + 1];
static long long syncRev[CONTA_PERFIL_MAX + 1];
static long long syncUltima[CONTA_PERFIL_MAX + 1];
static long long ultimoPull[CONTA_PERFIL_MAX + 1];

// Declaradas em diario.c, fora da API publica (so o cofre usa).
int  diario_nuvem_lote(int perfil, DiarioEntrada *v, int max);
void diario_nuvem_confirmar(int perfil, const DiarioEntrada *v, int n);
int  diario_adicionar_lote_nuvem(int perfil, const DiarioEntrada *v, int n, unsigned dono);

static int perfilValido(int p) {
  int r = p ? p : perfis_ativo();
  return (r >= 1 && r <= CONTA_PERFIL_MAX) ? r : 1;
}

static void arquivoCursor(int perfil, char *dst, size_t tam) {
  snprintf(dst, tam, "diario-sync-desde-%08x-p%d.txt", diario_dono_hash(), perfil);
}

static void resetEstadoMemoria(void) {
  cursorDono = diario_dono_geracao();
  memset(cursorCarregado, 0, sizeof cursorCarregado);
  memset(pullPend, 0, sizeof pullPend);
  memset(erroSync, 0, sizeof erroSync);
  memset(syncDesde, 0, sizeof syncDesde);
  memset(syncRev, 0, sizeof syncRev);
  memset(syncUltima, 0, sizeof syncUltima);
  memset(ultimoPull, 0, sizeof ultimoPull);
  esperarAte = 0;
  ultimoPasso = 0;
  forcarAgora = 0;
}

static void conferirDonoCursor(void) {
  if (cursorDono != diario_dono_geracao()) resetEstadoMemoria();
}

static void carregarCursor(int perfil) {
  int p = perfilValido(perfil);
  char nome[96], *txt;
  long long d = 0, rev = 0, ult = 0;
  conferirDonoCursor();
  if (cursorCarregado[p]) return;
  cursorCarregado[p] = 1;
  arquivoCursor(p, nome, sizeof nome);
  txt = dados_ler(nome);
  if (!txt) return;
  if (sscanf(txt, "%lld %lld %lld", &d, &rev, &ult) >= 1) {
    if (d > 0) syncDesde[p] = d;
    if (rev > 0) syncRev[p] = rev;
    if (ult > 0) syncUltima[p] = ult;
  }
  free(txt);
}

static void gravarCursor(int perfil) {
  int p = perfilValido(perfil);
  char nome[96], buf[96];
  conferirDonoCursor();
  cursorCarregado[p] = 1;
  arquivoCursor(p, nome, sizeof nome);
  snprintf(buf, sizeof buf, "%lld %lld %lld\n", syncDesde[p], syncRev[p], syncUltima[p]);
  dados_gravar(nome, buf);
}

static void zerarCursor(int perfil) {
  int p = perfilValido(perfil);
  conferirDonoCursor();
  pullPend[p] = 0;
  erroSync[p] = 0;
  syncDesde[p] = 0;
  syncRev[p] = 0;
  syncUltima[p] = 0;
  ultimoPull[p] = 0;
  gravarCursor(p);
}

// ------------------------------------------------------------------ puro

void diarionuvem_chave(const DiarioEntrada *e, char *d, unsigned t) {
  if (e->temporada || e->episodio) snprintf(d, t, "%s_s%de%d", e->id, e->temporada, e->episodio);
  else snprintf(d, t, "%s", e->id);
}

static int extrairChave(const char *p, const char *f, char *id, size_t tam, int *t, int *ep) {
  char chave[64], *s;
  *t = *ep = 0;
  if (!js_texto(p, f, "chave", chave, sizeof chave) || !chave[0]) return 0;
  s = strstr(chave, "_s");
  // "tt123_s2e5": o sufixo so vale se for exatamente _s<n>e<n> no fim.
  if (s && sscanf(s, "_s%de%d", t, ep) == 2) {
    char fim[24]; snprintf(fim, sizeof fim, "_s%de%d", *t, *ep);
    if (!strcmp(s, fim)) *s = 0; else *t = *ep = 0;
  }
  snprintf(id, tam, "%s", chave);
  return id[0] != 0;
}

unsigned diarionuvem_json_lote_ex(const DiarioEntrada *v, int n,
                                  const DiarioEntrada *apagar, int nApagar,
                                  char *dst, unsigned tam) {
  Jsw w;
  int i;
  unsigned r = 0;
  if (!dst || !tam || (n <= 0 && nApagar <= 0)) return 0;
  if ((n > 0 && !v) || (nApagar > 0 && !apagar)) return 0;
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
  if (nApagar > 0) {
    jsw_chave(&w, "apagar");
    jsw_arr_ini(&w);
    for (i = 0; i < nApagar; i++) {
      const DiarioEntrada *e = &apagar[i];
      char chave[64];
      diarionuvem_chave(e, chave, sizeof chave);
      jsw_obj_ini(&w);
      jsw_cs(&w, "chave", chave);
      jsw_ci(&w, "quando", e->quando);
      jsw_obj_fim(&w);
    }
    jsw_arr_fim(&w);
  }
  jsw_obj_fim(&w);
  if (!w.erro && jsw_texto_final(&w) && w.n < tam) { memcpy(dst, jsw_texto_final(&w), w.n + 1); r = (unsigned)w.n; }
  jsw_livre(&w);
  return r;
}

unsigned diarionuvem_json_lote(const DiarioEntrada *v, int n, char *dst, unsigned tam) {
  return diarionuvem_json_lote_ex(v, n, NULL, 0, dst, tam);
}

int diarionuvem_ler_itens(const char *json, DiarioEntrada *v, int max, int *mais, long long *ate) {
  const char *a, *p, *fimC;
  int n = 0;
  if (mais) *mais = 0;
  if (ate) *ate = 0;
  if (!json) return -1;
  fimC = json + strlen(json);
  if (mais) *mais = (int)js_num(json, fimC, "mais", 0);
  if (ate) *ate = (long long)js_num(json, fimC, "ate", 0);
  a = js_array(json, fimC, "itens");
  if (!a) return js_array_presente(json, fimC, "itens") ? 0 : -1;
  for (p = a; p && *p && n < max; ) {
    const char *f;
    char orig[4], titulo[160], id[DIARIO_ID_MAX];
    DiarioEntrada *e;
    int t = 0, ep = 0;
    while (*p && *p != '{' && *p != ']') p++;
    if (*p != '{') break;
    f = js_fim(p);
    if (!f) break;
    e = &v[n];
    memset(e, 0, sizeof *e);
    if (extrairChave(p, f, id, sizeof id, &t, &ep)) {
      snprintf(e->id, sizeof e->id, "%s", id);
      e->temporada = (short)t; e->episodio = (short)ep;
      e->tipo = (t || ep) ? DIARIO_SERIE : DIARIO_FILME;
      e->quando = (long long)js_num(p, f, "quando", 0);
      e->nota10 = (unsigned char)js_num(p, f, "nota10", 0);
      e->flags = (unsigned short)js_num(p, f, "flags", 0);
      e->tags = (unsigned short)js_num(p, f, "tags", 0);
      e->cor = (unsigned)js_num(p, f, "cor", 0);
      e->seg = (int)js_num(p, f, "seg", 0);
      e->hora = (short)js_num(p, f, "hora", -1);
      e->tmdb = (int)js_num(p, f, "tmdb", 0);
      e->dormiuSeg = (int)js_num(p, f, "dormiu", 0);
      e->durSeg = (int)js_num(p, f, "dur", 0);
      e->comPerfis = (unsigned char)js_num(p, f, "com", 0);
      e->origem = js_texto(p, f, "origem", orig, sizeof orig) && orig[0] ? orig[0] : DIARIO_ORIG_PLAYER;
      if (e->nota10 > 10) e->nota10 = 0;
      if (js_texto(p, f, "titulo", titulo, sizeof titulo) && titulo[0])
        diario_nome_definir(e->id, titulo, (int)js_num(p, f, "ano", 0), NULL);
      if (e->id[0] && e->quando > 0) n++;
    }
    p = f;
  }
  return n;
}

int diarionuvem_ler_apagados(const char *json, DiarioEntrada *v, int max) {
  const char *a, *p, *fimC;
  int n = 0;
  if (!json) return -1;
  fimC = json + strlen(json);
  a = js_array(json, fimC, "apagados");
  if (!a) return 0;
  for (p = a; p && *p && n < max; ) {
    const char *f;
    char id[DIARIO_ID_MAX];
    DiarioEntrada *e;
    int t = 0, ep = 0;
    while (*p && *p != '{' && *p != ']') p++;
    if (*p != '{') break;
    f = js_fim(p);
    if (!f) break;
    e = &v[n];
    memset(e, 0, sizeof *e);
    if (extrairChave(p, f, id, sizeof id, &t, &ep)) {
      snprintf(e->id, sizeof e->id, "%s", id);
      e->temporada = (short)t; e->episodio = (short)ep;
      e->tipo = (t || ep) ? DIARIO_SERIE : DIARIO_FILME;
      e->quando = (long long)js_num(p, f, "quando", 0);
      if (e->id[0] && e->quando > 0) n++;
    }
    p = f;
  }
  return n;
}

long long diarionuvem_ler_rev(const char *json) {
  if (!json) return 0;
  return (long long)js_num(json, json + strlen(json), "rev", 0);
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
  free(j->corpo); free(j->resp); free(j->env); free(j->del); free(j);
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
  j->del = calloc(LOTE_MAX, sizeof *j->del);
  j->corpo = malloc(cap);
  if (!j->env || !j->del || !j->corpo) { jobLivre(j); return; }
  j->n = diario_nuvem_lote(j->perfil, j->env, LOTE_MAX);
  j->nDel = diario_nuvem_apagados(j->perfil, j->del, LOTE_MAX);
  while ((j->n > 0 || j->nDel > 0) &&
         !diarionuvem_json_lote_ex(j->env, j->n, j->del, j->nDel, j->corpo, cap)) {
    if (j->n >= j->nDel && j->n > 0) j->n /= 2;
    else if (j->nDel > 0) j->nDel /= 2;
    else break;
  }
  if (j->n <= 0 && j->nDel <= 0) { jobLivre(j); return; }
  j->tipo = J_LOTE;
  snprintf(j->url, sizeof j->url, "%s/v1/diario/lote", NV_REC_URL);
  if (!disparar(j)) jobLivre(j);
}

static void pedirRestaurar(int perfil) {
  Job *j = calloc(1, sizeof *j);
  int p = perfilValido(perfil);
  if (!j) return;
  if (!cabecalhos(j) || j->perfil != p) { free(j); return; }
  carregarCursor(p);
  j->tipo = J_RESTAURAR;
  snprintf(j->url, sizeof j->url, "%s/v1/diario?desde=%lld&limite=500", NV_REC_URL, syncDesde[p]);
  if (!disparar(j)) jobLivre(j);
}

static void tratar(Job *j) {
  long long agora = (long long)time(NULL);
  int ok = j->status >= 200 && j->status < 300 && j->resp;
  int p = perfilValido(j->perfil);
  if (j->dono != diario_dono_geracao()) return;
  if (j->tipo != J_COFRE && diario_nuvem_estado(j->perfil) != DIARIO_NUVEM_SIM) return;
  conferirDonoCursor();
  if (j->status == 409 && j->resp && strstr(j->resp, "cofre")) {
    // O servidor nao tem o consentimento: nada mais sobe ate a pessoa ligar.
    diario_nuvem_definir_local(j->perfil, DIARIO_NUVEM_NAO);
    zerarCursor(p);
    forcarAgora = 0;
    printf("[diarionuvem] cofre desligado no servidor\n");
  } else if (!ok) {
    erroSync[p] = 1;
    forcarAgora = 0;
    esperarAte = agora + ESPERA_FALHA_S;
    printf("[diarionuvem] falhou (%d), tenta em %d s\n", j->status, ESPERA_FALHA_S);
  } else if (j->tipo == J_COFRE) {
    diario_nuvem_consent_confirmar(j->perfil, j->ligado ? DIARIO_NUVEM_SIM : DIARIO_NUVEM_NAO);
    printf("[diarionuvem] cofre %s\n", j->ligado ? "ligado" : "desligado (apagado no servidor)");
    erroSync[p] = 0;
    if (j->ligado) {
      zerarCursor(p);
      pullPend[p] = 2;
    } else {
      zerarCursor(p);
      forcarAgora = 0;
    }
  } else if (j->tipo == J_LOTE) {
    long long rev = diarionuvem_ler_rev(j->resp);
    carregarCursor(p);
    if (j->n > 0) diario_nuvem_confirmar(j->perfil, j->env, j->n);
    if (j->nDel > 0) diario_nuvem_confirmar_apagados(j->perfil, j->del, j->nDel);
    if (rev > syncRev[p]) syncRev[p] = rev;
    syncUltima[p] = agora;
    erroSync[p] = 0;
    gravarCursor(p);
    printf("[diarionuvem] subiram %d (apagou %d)\n", j->n, j->nDel);
    esperarAte = (forcarAgora || pullPend[p] == 2) ? 0 : (agora + 1);
  } else if (j->tipo == J_RESTAURAR) {
    static DiarioEntrada v[500];
    static DiarioEntrada del[500];
    int mais = 0, n, nDel;
    long long ate = 0, rev = diarionuvem_ler_rev(j->resp), desdeAntes;
    carregarCursor(p);
    n = diarionuvem_ler_itens(j->resp, v, 500, &mais, &ate);
    if (n < 0) {
      erroSync[p] = 1;
      forcarAgora = 0;
      esperarAte = agora + ESPERA_FALHA_S;
      printf("[diarionuvem] resposta invalida no pull\n");
    } else {
      nDel = diarionuvem_ler_apagados(j->resp, del, 500);
      if (n > 0) diario_adicionar_lote_nuvem(j->perfil, v, n, j->dono);
      for (int i = 0; i < nDel; i++)
        diario_apagar_nuvem(j->perfil, del[i].id, del[i].temporada, del[i].episodio, del[i].quando, j->dono);
      desdeAntes = syncDesde[p];
      if (ate > syncDesde[p]) syncDesde[p] = ate;
      if (rev > syncRev[p]) syncRev[p] = rev;
      syncUltima[p] = agora;
      ultimoPull[p] = agora;
      erroSync[p] = 0;
      gravarCursor(p);
      printf("[diarionuvem] restaurou %d, apagou %d%s\n", n, nDel > 0 ? nDel : 0, mais ? " (continua)" : "");
      if (mais && ate > desdeAntes) {
        pullPend[p] = 2;
        esperarAte = 0;
      } else {
        pullPend[p] = 0;
        if (!diario_nuvem_pendentes(j->perfil)) forcarAgora = 0;
      }
    }
  }
  fflush(stdout);
}

void diarionuvem_passo(void) {
  conferirDonoCursor();
  Job *j = atomic_exchange(&pronto, NULL);
  long long agora;
  int p, pa;
  if (j) { tratar(j); jobLivre(j); atomic_store(&ocupado, 0); }
  if (atomic_load(&ocupado) || !NV_REC_URL[0]) return;
  agora = (long long)time(NULL);
  p = perfis_ativo();
  pa = perfilValido(p);
  if (agora < esperarAte) return;
  if (agora == ultimoPasso && !forcarAgora && pullPend[pa] != 2) return; // no maximo 1 decisao por segundo
  ultimoPasso = agora;
  if (!diarionuvem_disponivel()) return;
  for (int perfil = 1; perfil <= CONTA_PERFIL_MAX; perfil++) {
    if (diario_nuvem_consent_pendente(perfil)) {
      pedirCofre(perfil, diario_nuvem_estado(perfil) == DIARIO_NUVEM_SIM);
      return;
    }
  }
  if (diario_nuvem_estado(p) != DIARIO_NUVEM_SIM) return;
  carregarCursor(pa);
  if (pullPend[pa] == 2) { pedirRestaurar(pa); return; }
  if (diario_nuvem_pendentes(p) > 0) {
    esperarAte = forcarAgora ? 0 : (agora + FOLGA_S);
    pedirLote();
    return;
  }
  if (pullPend[pa] || agora >= ultimoPull[pa] + PULL_PERIODO_S) pedirRestaurar(pa);
}

int diarionuvem_ligado(void) { return diario_nuvem_estado(0) == DIARIO_NUVEM_SIM; }

void diarionuvem_definir(int ligado) {
  int p;
  if (!!ligado == diarionuvem_ligado()) return;
  diario_nuvem_definir(0, ligado ? DIARIO_NUVEM_SIM : DIARIO_NUVEM_NAO);
  // Desired consent stays pending on disk until the server acknowledges it.
  esperarAte = 0;
  forcarAgora = 0;
  p = perfilValido(0);
  zerarCursor(p);
  if (diarionuvem_disponivel()) pedirCofre(perfis_ativo(), ligado);
}

void diarionuvem_status(DiarioNuvemStatus *s) {
  int p;
  if (!s) return;
  memset(s, 0, sizeof *s);
  p = perfilValido(0);
  carregarCursor(p);
  s->disponivel = diarionuvem_disponivel();
  s->ligado = diarionuvem_ligado();
  s->sincronizando = atomic_load(&ocupado) ? 1 : 0;
  s->pendentes = diario_nuvem_pendentes(p);
  s->erro = erroSync[p];
  s->ultimaSync = syncUltima[p];
  s->revisao = syncRev[p];
}

void diarionuvem_sincronizar_agora(void) {
  int p;
  if (!diarionuvem_disponivel() || !diarionuvem_ligado()) return;
  p = perfilValido(0);
  carregarCursor(p);
  pullPend[p] = 1;
  erroSync[p] = 0;
  esperarAte = 0;
  forcarAgora = 1;
  diarionuvem_passo();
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
    // "Agora nao" e resposta local: nao pergunta de novo e nao apaga a nuvem.
    diario_nuvem_definir_local(0, DIARIO_NUVEM_NAO);
  }
}

void diarionuvem_pedir_desligar(void) {
  static IlhaModal m;
  IlhaAvisoEx a;
  memset(&m, 0, sizeof m);
  memset(&a, 0, sizeof a);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Diário"));
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Apagar diário da conta?"));
  snprintf(m.texto, sizeof m.texto, "%s",
           i18n("Desligar remove a cópia guardada na sua conta. Seu diário neste aparelho continua intacto."));
  snprintf(m.icone, sizeof m.icone, "aj_shield");
  m.tipo = ILHA_ERRO; m.nBotoes = 2;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Apagar da nuvem"));
  snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Manter ligado"));
  a.chave = "diario-cofre-desligar"; a.tipo = ILHA_ERRO; a.icone = "aj_shield";
  a.texto = i18n("Apagar diário da conta?"); a.ms = 15000u; a.modal = &m; a.abrir = 1;
  ilha_avisar_ex(&a);
}

void diarionuvem_acao_desligar(int botao) {
  if (botao == 1) {
    diarionuvem_definir(0);
    ilha_avisar("diario-cofre-off", ILHA_INFO, "aj_shield", i18n("Cópia da nuvem apagada."), 4000u, 0);
  }
}
