// Trava de serie: modelo, regra pura e arquivo. Ver trava.h.
#include "trava.h"
#include "dados.h"
#include "idioma.h"
#include "js.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ================================================================ regra pura

int trava_ep_cmp(int t1, int e1, int t2, int e2) {
  if (t1 != t2) return t1 < t2 ? -1 : 1;
  if (e1 != e2) return e1 < e2 ? -1 : 1;
  return 0;
}

static int comecou(const TravaMembro *m) { return m->t > 0 && m->e > 0; }

// O proximo episodio depois de (t, e). Sem saber quantos episodios a temporada
// tem, o proximo e (t, e+1): na virada de temporada isso SEGURA a pessoa no
// E1 da seguinte ate o catalogo dizer que (t, e) era o ultimo. Errar para o
// lado de esperar e o erro seguro — "Assistir mesmo assim" existe para isso.
static void proximo(int t, int e, TravaNEps nEps, void *ctx, int *pt, int *pe) {
  if (t <= 0 || e <= 0) { *pt = 1; *pe = 1; return; }
  { int n = nEps ? nEps(ctx, t) : 0;
    if (n > 0 && e >= n) { *pt = t + 1; *pe = 1; return; } }
  *pt = t; *pe = e + 1;
}

int trava_membro_deixa(const TravaMembro *m, int t, int e, TravaNEps nEps, void *ctx) {
  int pt, pe;
  if (t <= 0) return 1;                     // especial fica fora da regra
  if (comecou(m) && trava_ep_cmp(t, e, m->t, m->e) <= 0) return 1;
  proximo(comecou(m) ? m->t : 0, comecou(m) ? m->e : 0, nEps, ctx, &pt, &pe);
  return trava_ep_cmp(t, e, pt, pe) <= 0;
}

int trava_n_dentro(const Trava *tv) {
  int i, k = 0;
  for (i = 0; tv && i < tv->n; i++) if (tv->m[i].estado == TRAVA_DENTRO) k++;
  return k;
}

int trava_liberado(const Trava *tv, int eu, int t, int e, int jaVisto,
                   TravaNEps nEps, void *ctx, int *quem, int *nQuem) {
  int i, k = 0;
  if (nQuem) *nQuem = 0;
  if (!tv || tv->modo != TRAVA_SEPARADOS || tv->pausada || t <= 0 || jaVisto) return 1;
  for (i = 0; i < tv->n; i++) {
    if (i == eu || tv->m[i].estado != TRAVA_DENTRO) continue;
    if (!trava_membro_deixa(&tv->m[i], t, e, nEps, ctx)) {
      if (quem) quem[k] = i;
      k++;
    }
  }
  if (nQuem) *nQuem = k;
  return k == 0;
}

int trava_limite(const Trava *tv, int eu, TravaNEps nEps, void *ctx, int *t, int *e) {
  int i, achou = 0, mt = 0, me = 0;
  if (!tv || tv->modo != TRAVA_SEPARADOS || tv->pausada) return 0;
  for (i = 0; i < tv->n; i++) {
    const TravaMembro *m = &tv->m[i];
    int pt, pe;
    if (i == eu || m->estado != TRAVA_DENTRO) continue;
    proximo(comecou(m) ? m->t : 0, comecou(m) ? m->e : 0, nEps, ctx, &pt, &pe);
    if (!achou || trava_ep_cmp(pt, pe, mt, me) < 0) { mt = pt; me = pe; achou = 1; }
  }
  if (!achou) return 0;
  if (t) *t = mt;
  if (e) *e = me;
  return 1;
}

int trava_membro_do_perfil(const Trava *tv, int perfil) {
  int i;
  if (!tv || perfil < 1) return -1;
  for (i = 0; i < tv->n; i++) if (tv->m[i].perfil == perfil) return i;
  return -1;
}

int trava_tem_amigo(const Trava *tv) {
  int i;
  if (!tv) return 0;
  for (i = 0; i < tv->n; i++) {
    if (tv->m[i].estado == TRAVA_SAIU) continue;
    if (tv->m[i].perfil < 1) return 1;
  }
  return 0;
}

static long long agora(void);

int trava_licenca_ativa(const Trava *tv, const char *pessoa, int t, int e, long long ag) {
  char ep[32];
  int i, n;
  long long now;
  if (!tv || !pessoa || !pessoa[0] || t <= 0 || e <= 0) return 0;
  snprintf(ep, sizeof ep, "T%dE%d", t, e);
  n = tv->nLic > TRAVA_LICENCAS ? TRAVA_LICENCAS : tv->nLic;
  now = ag > 0 ? ag : agora();
  for (i = 0; i < n; i++) {
    const TravaLicenca *l = &tv->lic[i];
    if (strcmp(l->de, pessoa) || strcmp(l->ep, ep)) continue;
    if (l->resposta == 1) return 1;
    if (l->resposta == 0) return 0;
    if (l->resposta == -1)
      return l->criado > 0 && now > l->criado && now - l->criado > 600 ? 1 : -1;
  }
  return 0;
}

void trava_ep_texto(int t, int e, char *dst, unsigned tam) {
  snprintf(dst, tam, i18n("T%dE%d"), t, e);
}

static const char *nomeOuPadrao(const Trava *tv, int i, TravaNome nomeDe, void *ctx) {
  const char *s = nomeDe ? nomeDe(ctx, i) : NULL;
  if (s && s[0]) return s;
  if (tv && i >= 0 && i < tv->n) {
    if (tv->m[i].nome[0]) return tv->m[i].nome;
    if (tv->m[i].pessoa[0]) return tv->m[i].pessoa;
  }
  return "";
}

// "Jerry", "Jerry e Sandra", "Jerry e mais 2".
static void juntarNomes(const int *quem, int n, TravaNome nomeDe, void *ctx,
                        char *dst, unsigned tam) {
  const char *a = n > 0 && nomeDe ? nomeDe(ctx, quem[0]) : "";
  if (!a) a = "";
  if (n <= 1) snprintf(dst, tam, "%s", a);
  else if (n == 2) {
    const char *b = nomeDe ? nomeDe(ctx, quem[1]) : "";
    snprintf(dst, tam, i18n("%s e %s"), a, b ? b : "");
  } else snprintf(dst, tam, i18n("%s e mais %d"), a, n - 1);
}

void trava_esperando_texto(const int *quem, int n, TravaNome nomeDe, void *ctx,
                           char *dst, unsigned tam) {
  char nomes[160];
  if (n < 1) { dst[0] = 0; return; }
  juntarNomes(quem, n, nomeDe, ctx, nomes, sizeof nomes);
  snprintf(dst, tam, i18n("Esperando %s"), nomes);
}

int trava_frase(const Trava *tv, int eu, TravaNome nomeDe, void *ctx,
                char *dst, unsigned tam) {
  int i, algum = 0, iguais = 1, atras[TRAVA_MEMBROS], nAtras = 0, frente = -1;
  const TravaMembro *me;
  char ep[32], ep2[32], nomes[160];
  dst[0] = 0;
  if (!tv || eu < 0 || eu >= tv->n) return TRAVA_FRASE_NADA;
  me = &tv->m[eu];
  if (tv->pausada) {
    snprintf(dst, tam, "%s", i18n("Trava pausada. Ninguém espera."));
    return TRAVA_FRASE_PAUSADA;
  }
  for (i = 0; i < tv->n; i++) {
    const TravaMembro *m = &tv->m[i];
    if (m->estado != TRAVA_DENTRO && i != eu) continue;
    if (comecou(m)) algum = 1;
    if (trava_ep_cmp(m->t, m->e, me->t, me->e)) iguais = 0;
  }
  if (!algum) {
    snprintf(dst, tam, "%s", i18n("Vocês ainda não começaram."));
    return TRAVA_FRASE_NAO_COMECARAM;
  }
  if (tv->modo == TRAVA_JUNTOS) {
    int mt = 0, mE = 0;
    for (i = 0; i < tv->n; i++)
      if ((tv->m[i].estado == TRAVA_DENTRO || i == eu) &&
          trava_ep_cmp(tv->m[i].t, tv->m[i].e, mt, mE) > 0) { mt = tv->m[i].t; mE = tv->m[i].e; }
    trava_ep_texto(mt, mE, ep, sizeof ep);
    snprintf(dst, tam, i18n("Assistir Juntos: vocês estão no %s."), ep);
    return TRAVA_FRASE_JUNTOS;
  }
  if (trava_n_dentro(tv) < 2) {
    snprintf(dst, tam, "%s", i18n("Sem passar na frente: aguardando aceitar o convite."));
    return TRAVA_FRASE_NAO_COMECARAM;
  }
  if (iguais) {
    trava_ep_texto(me->t, me->e, ep, sizeof ep);
    snprintf(dst, tam, i18n("Vocês estão no mesmo episódio, %s."), ep);
    return TRAVA_FRASE_MESMO;
  }
  for (i = 0; i < tv->n; i++) {
    const TravaMembro *m = &tv->m[i];
    if (i == eu || m->estado != TRAVA_DENTRO) continue;
    if (trava_ep_cmp(m->t, m->e, me->t, me->e) < 0) atras[nAtras++] = i;
    else if (trava_ep_cmp(m->t, m->e, me->t, me->e) > 0 &&
             (frente < 0 || trava_ep_cmp(m->t, m->e, tv->m[frente].t, tv->m[frente].e) > 0))
      frente = i;
  }
  if (nAtras > 0) {
    // O episodio em que VOCE para: o proximo depois do seu (na mesma
    // temporada; a frase nao conhece a contagem de episodios).
    if (comecou(me)) trava_ep_texto(me->t, me->e + 1, ep, sizeof ep);
    else trava_ep_texto(1, 1, ep, sizeof ep);
    if (nAtras == 1) {
      const TravaMembro *m = &tv->m[atras[0]];
      const char *nome = nomeOuPadrao(tv, atras[0], nomeDe, ctx);
      if (!comecou(m))
        snprintf(dst, tam, i18n("%s ainda não começou: você espera no %s."), nome, ep);
      else if (m->t == me->t && me->e - m->e == 1)
        snprintf(dst, tam, i18n("%s está 1 episódio atrás: você espera no %s."), nome, ep);
      else if (m->t == me->t)
        snprintf(dst, tam, i18n("%s está %d episódios atrás: você espera no %s."),
                 nome, me->e - m->e, ep);
      else {
        trava_ep_texto(m->t, m->e, ep2, sizeof ep2);
        snprintf(dst, tam, i18n("%s está no %s: você espera no %s."), nome, ep2, ep);
      }
      return TRAVA_FRASE_ESPERA_UM;
    }
    juntarNomes(atras, nAtras, nomeDe, ctx, nomes, sizeof nomes);
    snprintf(dst, tam, i18n("Você espera por %s no %s."), nomes, ep);
    return TRAVA_FRASE_ESPERA_VARIOS;
  }
  if (frente >= 0) {
    const char *nome = nomeOuPadrao(tv, frente, nomeDe, ctx);
    trava_ep_texto(tv->m[frente].t, tv->m[frente].e, ep, sizeof ep);
    snprintf(dst, tam, i18n("Você está atrás: %s está no %s."), nome, ep);
    return TRAVA_FRASE_ATRAS;
  }
  return TRAVA_FRASE_NADA;
}

// ================================================================ estado

static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static Trava travas[TRAVA_MAX];
static int nTravas;
static TravaOp fila[TRAVA_FILA_MAX];
static int nFila;
static char conta[80];
static TravaPerfil perfis[TRAVA_PERFIS_MAX];
static int nPerfis, ativo = 1;
static char etag[96];
static long long rev;
static unsigned geracao;
static unsigned identidadeGeracao;
static long long (*relogio)(void);
static TravaAlcance alcances[8];
static int nAlcances;

static long long agora(void) { return relogio ? relogio() : (long long)time(NULL); }
void trava_relogio(long long (*f)(void)) { relogio = f; }
unsigned trava_geracao(void) { return geracao; }
unsigned trava_identidade_geracao(void) { return __atomic_load_n(&identidadeGeracao, __ATOMIC_RELAXED); }
void trava_invalidar_autorizacoes(void) { __atomic_add_fetch(&identidadeGeracao, 1, __ATOMIC_RELAXED); }

static void limpo(char *d, size_t tam, const char *s) {
  size_t k = 0;
  if (!s) s = "";
  while (s[k] && k + 1 < tam) {
    d[k] = (s[k] == '\t' || s[k] == '\n' || s[k] == '\r') ? ' ' : s[k];
    k++;
  }
  d[k] = 0;
}

static void serieDe(const char *s, char *d, size_t tam) {
  size_t k = 0;
  d[0] = 0;
  if (!s) return;
  while (s[k] && s[k] != ':' && k + 1 < tam) { d[k] = s[k]; k++; }
  d[k] = 0;
}

static void arquivo(char *d, size_t tam) {
  char u[64];
  size_t k = 0, j = 0;
  while (conta[k] && j + 1 < sizeof u) {
    char c = conta[k++];
    if (isalnum((unsigned char)c) || c == '-') u[j++] = c;
  }
  u[j] = 0;
  snprintf(d, tam, "travas-%s.txt", u[0] ? u : "local");
}

// So com o mutex.
static void gravar(void) {
  char nome[96], *buf, *p;
  size_t tam = 256 + (size_t)nFila * 300;
  int i, k;
  for (i = 0; i < nTravas; i++)
    tam += 900 + (size_t)travas[i].n * 560 + (size_t)travas[i].nLic * 160;
  buf = (char *)malloc(tam);
  if (!buf) return;
  p = buf;
  p += snprintf(p, tam - (size_t)(p - buf), "v1\nR\t%lld\t%s\n", rev, etag);
  for (i = 0; i < nTravas; i++) {
    const Trava *t = &travas[i];
    p += snprintf(p, tam - (size_t)(p - buf), "T\t%s\t%s\t%d\t%d\t%d\t%d\t%lld\t%lld\t%s\t%s\t%s\n",
                  t->id, t->serie, t->modo, t->pin, t->pausada, t->local,
                  t->criado, t->atualizado, t->criador[0] ? t->criador : "-",
                  t->titulo, t->poster);
    for (k = 0; k < t->n; k++) {
      const TravaMembro *m = &t->m[k];
      p += snprintf(p, tam - (size_t)(p - buf), "M\t%d\t%d\t%d\t%d\t%lld\t%s\t%s\t%s\n",
                    m->perfil, m->estado, m->t, m->e, m->em,
                    m->pessoa[0] ? m->pessoa : "-",
                    m->nome[0] ? m->nome : "-",
                    m->avatar[0] ? m->avatar : "-");
    }
    for (k = 0; k < t->nLic && k < TRAVA_LICENCAS; k++) {
      const TravaLicenca *l = &t->lic[k];
      p += snprintf(p, tam - (size_t)(p - buf), "L\t%s\t%s\t%lld\t%d\n",
                    l->de[0] ? l->de : "-", l->ep[0] ? l->ep : "-", l->criado, l->resposta);
    }
  }
  for (i = 0; i < nFila; i++)
    p += snprintf(p, tam - (size_t)(p - buf), "O\t%s\t%s\t%d\t%d\t%d\t%s\t%d\t%s\n",
                  fila[i].op, fila[i].id, fila[i].a, fila[i].b, fila[i].c,
                  fila[i].pessoa[0] ? fila[i].pessoa : "-", fila[i].perfil,
                  fila[i].ep[0] ? fila[i].ep : "-");
  arquivo(nome, sizeof nome);
  dados_gravar(nome, buf);
  free(buf);
}

static void mudou(void) { geracao++; gravar(); }

// Separa `l` (modificada) em ate `max` campos por TAB.
static int campos(char *l, char **c, int max) {
  int n = 0;
  c[n++] = l;
  while (n < max) {
    char *t = strchr(c[n - 1], '\t');
    if (!t) break;
    *t = 0;
    c[n++] = t + 1;
  }
  return n;
}

void trava_carregar(void) {
  char nome[96], *s, *l;
  pthread_mutex_lock(&mtx);
  nTravas = nFila = nAlcances = 0;
  etag[0] = 0;
  rev = 0;
  arquivo(nome, sizeof nome);
  s = dados_ler(nome);
  if (s) {
    l = s;
    while (l && *l) {
      char *fim = strchr(l, '\n'), *c[12];
      int n;
      if (fim) *fim = 0;
      n = campos(l, c, 12);
      if (c[0][0] == 'R' && n >= 2) {
        rev = atoll(c[1]);
        if (n >= 3) snprintf(etag, sizeof etag, "%s", c[2]);
      } else if (c[0][0] == 'T' && n >= 12 && nTravas < TRAVA_MAX) {
        Trava *t = &travas[nTravas++];
        memset(t, 0, sizeof *t);
        snprintf(t->id, sizeof t->id, "%s", c[1]);
        snprintf(t->serie, sizeof t->serie, "%s", c[2]);
        t->modo = atoi(c[3]); t->pin = atoi(c[4]); t->pausada = atoi(c[5]);
        t->local = atoi(c[6]);
        t->criado = atoll(c[7]); t->atualizado = atoll(c[8]);
        snprintf(t->criador, sizeof t->criador, "%s", strcmp(c[9], "-") ? c[9] : "");
        snprintf(t->titulo, sizeof t->titulo, "%s", c[10]);
        snprintf(t->poster, sizeof t->poster, "%s", c[11]);
      } else if (c[0][0] == 'M' && n >= 7 && nTravas > 0) {
        Trava *t = &travas[nTravas - 1];
        if (t->n < TRAVA_MEMBROS) {
          TravaMembro *m = &t->m[t->n++];
          memset(m, 0, sizeof *m);
          m->perfil = atoi(c[1]); m->estado = atoi(c[2]);
          m->t = atoi(c[3]); m->e = atoi(c[4]); m->em = atoll(c[5]);
          snprintf(m->pessoa, sizeof m->pessoa, "%s", strcmp(c[6], "-") ? c[6] : "");
          if (n >= 8 && strcmp(c[7], "-")) snprintf(m->nome, sizeof m->nome, "%s", c[7]);
          if (n >= 9 && strcmp(c[8], "-")) snprintf(m->avatar, sizeof m->avatar, "%s", c[8]);
        }
      } else if (c[0][0] == 'L' && n >= 5 && nTravas > 0) {
        Trava *t = &travas[nTravas - 1];
        if (t->nLic < TRAVA_LICENCAS) {
          TravaLicenca *lic = &t->lic[t->nLic++];
          memset(lic, 0, sizeof *lic);
          snprintf(lic->de, sizeof lic->de, "%s", strcmp(c[1], "-") ? c[1] : "");
          snprintf(lic->ep, sizeof lic->ep, "%s", strcmp(c[2], "-") ? c[2] : "");
          lic->criado = atoll(c[3]);
          lic->resposta = atoi(c[4]);
        }
      } else if (c[0][0] == 'O' && n >= 7 && nFila < TRAVA_FILA_MAX) {
        TravaOp *o = &fila[nFila++];
        memset(o, 0, sizeof *o);
        snprintf(o->op, sizeof o->op, "%s", c[1]);
        snprintf(o->id, sizeof o->id, "%s", c[2]);
        o->a = atoi(c[3]); o->b = atoi(c[4]); o->c = atoi(c[5]);
        snprintf(o->pessoa, sizeof o->pessoa, "%s", strcmp(c[6], "-") ? c[6] : "");
        o->perfil = n >= 8 ? atoi(c[7]) : 1;
        if (n >= 9 && strcmp(c[8], "-")) snprintf(o->ep, sizeof o->ep, "%s", c[8]);
      }
      l = fim ? fim + 1 : NULL;
    }
    free(s);
  }
  geracao++;
  pthread_mutex_unlock(&mtx);
  if (nTravas || nFila)
    printf("[trava] %d travas, %d operacoes na fila\n", nTravas, nFila);
}

void trava_esquecer(void) {
  pthread_mutex_lock(&mtx);
  nTravas = nFila = nAlcances = nPerfis = 0;
  conta[0] = etag[0] = 0;
  trava_invalidar_autorizacoes();
  rev = 0;
  geracao++;
  pthread_mutex_unlock(&mtx);
}

void trava_definir_conta(const char *sub) {
  int troca;
  pthread_mutex_lock(&mtx);
  troca = strcmp(conta, sub ? sub : "") != 0;
  if (troca) {
    snprintf(conta, sizeof conta, "%s", sub ? sub : "");
    trava_invalidar_autorizacoes();
  }
  pthread_mutex_unlock(&mtx);
  if (troca) trava_carregar();
}
const char *trava_conta(void) { return conta; }

void trava_definir_perfis(const TravaPerfil *v, int n, int at) {
  int i;
  pthread_mutex_lock(&mtx);
  if (n > TRAVA_PERFIS_MAX) n = TRAVA_PERFIS_MAX;
  if (n < 0) n = 0;
  for (i = 0; i < n; i++) perfis[i] = v[i];
  nPerfis = n;
  if (ativo != (at > 0 ? at : 1)) trava_invalidar_autorizacoes();
  ativo = at > 0 ? at : 1;
  pthread_mutex_unlock(&mtx);
}
int trava_n_perfis(void) { return nPerfis; }
const TravaPerfil *trava_perfil(int i) { return i >= 0 && i < nPerfis ? &perfis[i] : NULL; }
const TravaPerfil *trava_perfil_indice(int indice) {
  int i;
  for (i = 0; i < nPerfis; i++) if (perfis[i].indice == indice) return &perfis[i];
  return NULL;
}
int trava_perfil_ativo(void) { return ativo; }

void trava_pessoa_do_perfil(int indice, char *dst, unsigned tam) {
  const TravaPerfil *p = trava_perfil_indice(indice);
  dst[0] = 0;
  if (!conta[0] || indice < 1) return;
  // O PRINCIPAL nao manda X-Nuvio-Perfil e e "nuvio:<sub>"; sem a lista,
  // o perfil 1 e o principal (a mesma regra do web e de perfis.c).
  if ((p && p->primario) || (!p && indice == 1)) snprintf(dst, tam, "nuvio:%s", conta);
  else snprintf(dst, tam, "nuvio:%s:%d", conta, indice);
}

// "nuvio:<sub>" -> perfil principal; "nuvio:<sub>:<i>" -> i; outro -> 0.
static int perfilDaPessoa(const char *pessoa) {
  size_t n = strlen(conta);
  int i;
  const char *d;
  if (!conta[0] || !pessoa || strncmp(pessoa, "nuvio:", 6) || strncmp(pessoa + 6, conta, n)) return 0;
  pessoa += 6 + n;
  if (!*pessoa) {
    for (i = 0; i < nPerfis; i++) if (perfis[i].primario) return perfis[i].indice;
    return 1;
  }
  if (*pessoa != ':' || !isdigit((unsigned char)pessoa[1])) return 0;
  for (d = pessoa + 1; *d; d++) if (!isdigit((unsigned char)*d)) return 0;
  return atoi(pessoa + 1);
}

int trava_n(void) { return nTravas; }
const Trava *trava_i(int i) { return i >= 0 && i < nTravas ? &travas[i] : NULL; }
static int achar(const char *id) {
  int i;
  for (i = 0; id && i < nTravas; i++) if (!strcmp(travas[i].id, id)) return i;
  return -1;
}
const Trava *trava_por_id(const char *id) { int i = achar(id); return i >= 0 ? &travas[i] : NULL; }

int trava_da_serie(const char *serie, int perfil, int *idx, int max) {
  char s[24];
  int i, k = 0;
  serieDe(serie, s, sizeof s);
  if (!s[0]) return 0;
  for (i = 0; i < nTravas; i++) {
    int m;
    if (strcmp(travas[i].serie, s)) continue;
    m = trava_membro_do_perfil(&travas[i], perfil);
    if (m < 0 || travas[i].m[m].estado != TRAVA_DENTRO) continue;
    if (idx && k < max) idx[k] = i;
    k++;
  }
  return k;
}

int trava_convites(int *idx, int max) {
  int i, k = 0;
  for (i = 0; i < nTravas; i++) {
    int m = trava_membro_do_perfil(&travas[i], ativo);
    if (m < 0 || travas[i].m[m].estado != TRAVA_CONVIDADO) continue;
    if (idx && k < max) idx[k] = i;
    k++;
  }
  return k;
}

int trava_esperando_perfil(int perfil, char *serie, size_t ns, char *titulo, size_t nt,
                           char *quem, size_t nq, int *t, int *e) {
  int i, melhor = -1, melhorFrente = -1;
  if (serie && ns) serie[0] = 0;
  if (titulo && nt) titulo[0] = 0;
  if (quem && nq) quem[0] = 0;
  if (t) *t = 0;
  if (e) *e = 0;
  if (perfil < 1) return 0;
  for (i = 0; i < nTravas; i++) {
    const Trava *tv = &travas[i];
    int eu, j, frente = -1;
    if (tv->modo != TRAVA_SEPARADOS || tv->pausada) continue;
    eu = trava_membro_do_perfil(tv, perfil);
    if (eu < 0 || tv->m[eu].estado != TRAVA_DENTRO) continue;
    for (j = 0; j < tv->n; j++) {
      const TravaMembro *m = &tv->m[j];
      if (j == eu || m->estado != TRAVA_DENTRO) continue;
      if (trava_ep_cmp(m->t, m->e, tv->m[eu].t, tv->m[eu].e) > 0 &&
          (frente < 0 || trava_ep_cmp(m->t, m->e, tv->m[frente].t, tv->m[frente].e) > 0))
        frente = j;
    }
    if (frente >= 0 && (melhor < 0 || tv->atualizado > travas[melhor].atualizado)) {
      melhor = i;
      melhorFrente = frente;
    }
  }
  if (melhor < 0 || melhorFrente < 0) return 0;
  {
    const Trava *tv = &travas[melhor];
    const TravaMembro *f = &tv->m[melhorFrente];
    const char *nome = "";
    if (f->perfil > 0) {
      const TravaPerfil *tp = trava_perfil_indice(f->perfil);
      if (tp && tp->nome[0]) nome = tp->nome;
    }
    if (!nome[0]) nome = f->nome[0] ? f->nome : f->pessoa;
    if (serie && ns) snprintf(serie, ns, "%s", tv->serie);
    if (titulo && nt) snprintf(titulo, nt, "%s", tv->titulo[0] ? tv->titulo : tv->serie);
    if (quem && nq) snprintf(quem, nq, "%s", nome);
    if (t) *t = f->t > 0 ? f->t : 1;
    if (e) *e = f->t > 0 ? f->e + 1 : 1;
  }
  return 1;
}

int trava_todos_prontos(const char *serie, int perfil, int t, int e, TravaNEps nEps, void *ctx) {
  char s[24];
  int i, k, achou = 0;
  serieDe(serie, s, sizeof s);
  if (!s[0] || perfil < 1 || t <= 0 || e <= 0) return 0;
  for (i = 0; i < nTravas; i++) {
    const Trava *tv = &travas[i];
    int eu, algumComecou = 0;
    if (strcmp(tv->serie, s) || tv->modo != TRAVA_SEPARADOS || tv->pausada) continue;
    eu = trava_membro_do_perfil(tv, perfil);
    if (eu < 0 || tv->m[eu].estado != TRAVA_DENTRO) continue;
    if (trava_n_dentro(tv) < 2) continue;
    achou = 1;
    if (!trava_liberado(tv, eu, t, e, 0, nEps, ctx, NULL, NULL)) return 0;
    if (comecou(&tv->m[eu])) algumComecou = 1;
    for (k = 0; k < tv->n; k++) {
      if (k == eu || tv->m[k].estado != TRAVA_DENTRO) continue;
      if (trava_ep_cmp(tv->m[k].t, tv->m[k].e, tv->m[eu].t, tv->m[eu].e) < 0) return 0;
      if (comecou(&tv->m[k])) algumComecou = 1;
    }
    if (!algumComecou) return 0;
  }
  return achou;
}

// So com o mutex. Nunca passa do teto: sem lugar, a operacao mais velha de
// "passo" sai (a posicao vai de novo no proximo passo, e o GET reconcilia).
static void enfileirarEx(const char *op, const char *id, const char *pessoa, const char *ep,
                         int a, int b, int c) {
  TravaOp *o;
  // Mudar os membros ou a proteção localmente exige nova leitura da
  // autorização. A fila pode ser descartada inclusive numa recusa HTTP.
  if (strcmp(op, "passo") && strcmp(op, "licenca") && strcmp(op, "licresp")) {
    int i = achar(id);
    if (i >= 0)
      for (int k = 0; k < travas[i].nLic; k++) travas[i].lic[k].geracaoServidor = 0;
  }
  if (nFila >= TRAVA_FILA_MAX) {
    int i;
    for (i = 0; i < nFila; i++) if (!strcmp(fila[i].op, "passo")) break;
    if (i == nFila) return;
    memmove(&fila[i], &fila[i + 1], sizeof fila[0] * (size_t)(nFila - i - 1));
    nFila--;
  }
  o = &fila[nFila++];
  memset(o, 0, sizeof *o);
  snprintf(o->op, sizeof o->op, "%s", op);
  snprintf(o->id, sizeof o->id, "%s", id);
  if (pessoa) limpo(o->pessoa, sizeof o->pessoa, pessoa);
  if (ep) limpo(o->ep, sizeof o->ep, ep);
  o->perfil = ativo;
  o->a = a; o->b = b; o->c = c;
}

static void enfileirar(const char *op, const char *id, const char *pessoa, int a, int b, int c) {
  enfileirarEx(op, id, pessoa, NULL, a, b, c);
}

static void preencherMembro(TravaMembro *m, int perfil) {
  memset(m, 0, sizeof *m);
  m->perfil = perfil;
  m->estado = TRAVA_DENTRO;
  trava_pessoa_do_perfil(perfil, m->pessoa, sizeof m->pessoa);
}

static void preencherAmigo(TravaMembro *m, const char *pessoa, const char *nome) {
  memset(m, 0, sizeof *m);
  m->perfil = 0;
  m->estado = TRAVA_CONVIDADO;
  limpo(m->pessoa, sizeof m->pessoa, pessoa);
  if (nome && nome[0]) limpo(m->nome, sizeof m->nome, nome);
}

int trava_criar_com_amigos(const char *serie, const char *titulo, const char *poster,
                           int modo, int pin, const int *pf, int nPerfis,
                           const char *const *amigos, const char *const *nomes, int nAmigos) {
  Trava *t;
  int i, k, r;
  char s[24];
  serieDe(serie, s, sizeof s);
  if (!s[0]) return -1;
  pthread_mutex_lock(&mtx);
  if (nTravas >= TRAVA_MAX) { pthread_mutex_unlock(&mtx); return -1; }
  t = &travas[nTravas];
  memset(t, 0, sizeof *t);
  snprintf(t->id, sizeof t->id, "l-%08x%04x", (unsigned)(agora() & 0xffffffff),
           (unsigned)(rand() & 0xffff));
  snprintf(t->serie, sizeof t->serie, "%s", s);
  limpo(t->titulo, sizeof t->titulo, titulo);
  limpo(t->poster, sizeof t->poster, poster);
  t->local = 1;
  t->criado = t->atualizado = agora();
  trava_pessoa_do_perfil(ativo, t->criador, sizeof t->criador);
  preencherMembro(&t->m[t->n++], ativo);
  for (i = 0; pf && i < nPerfis && t->n < TRAVA_MEMBROS; i++) {
    int dup = 0;
    if (pf[i] < 1) continue;
    for (k = 0; k < t->n; k++) if (t->m[k].perfil == pf[i]) dup = 1;
    if (!dup) preencherMembro(&t->m[t->n++], pf[i]);
  }
  for (i = 0; amigos && i < nAmigos && t->n < TRAVA_MEMBROS; i++) {
    int dup = 0, pp;
    if (!amigos[i] || !amigos[i][0]) continue;
    pp = perfilDaPessoa(amigos[i]);
    if (pp > 0) {
      for (k = 0; k < t->n; k++) if (t->m[k].perfil == pp) dup = 1;
      if (!dup) preencherMembro(&t->m[t->n++], pp);
      continue;
    }
    for (k = 0; k < t->n; k++) if (t->m[k].pessoa[0] && !strcmp(t->m[k].pessoa, amigos[i])) dup = 1;
    if (!dup) preencherAmigo(&t->m[t->n++], amigos[i], nomes ? nomes[i] : NULL);
  }
  if (t->n < 2) { pthread_mutex_unlock(&mtx); return -1; }
  if (trava_tem_amigo(t)) { t->modo = TRAVA_SEPARADOS; t->pin = 0; }
  else {
    t->modo = modo == TRAVA_JUNTOS ? TRAVA_JUNTOS : TRAVA_SEPARADOS;
    t->pin = pin ? 1 : 0;
  }
  r = nTravas++;
  enfileirar("criar", t->id, NULL, 0, 0, 0);
  mudou();
  pthread_mutex_unlock(&mtx);
  printf("[trava] criada %s em %s (%s, %d membros)\n", travas[r].id, s,
         travas[r].modo == TRAVA_JUNTOS ? "juntos" : "separados", travas[r].n);
  return r;
}

int trava_criar(const char *serie, const char *titulo, const char *poster,
                int modo, int pin, const int *pf, int n) {
  return trava_criar_com_amigos(serie, titulo, poster, modo, pin, pf, n, NULL, NULL, 0);
}

enum { CAMPO_MODO, CAMPO_PIN, CAMPO_PAUSADA };
static int definirCampo(const char *id, int qual, int v) {
  static const char *const ops[] = { "modo", "pin", "pausar" };
  int i, r = 0, *c;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    if ((qual == CAMPO_MODO && v == TRAVA_JUNTOS && trava_tem_amigo(&travas[i])) ||
        (qual == CAMPO_PIN && v != 0 && trava_tem_amigo(&travas[i]))) {
      pthread_mutex_unlock(&mtx);
      return 0;
    }
    c = qual == CAMPO_MODO ? &travas[i].modo : qual == CAMPO_PIN ? &travas[i].pin
                                                                 : &travas[i].pausada;
    if (*c != v) {
      *c = v;
      travas[i].atualizado = agora();
      enfileirar(ops[qual], id, NULL, v, 0, 0);
      mudou();
      r = 1;
    }
  }
  pthread_mutex_unlock(&mtx);
  return r;
}
int trava_definir_modo(const char *id, int modo) {
  return definirCampo(id, CAMPO_MODO, modo == TRAVA_JUNTOS ? 0 : 1);
}
int trava_definir_pin(const char *id, int pin) { return definirCampo(id, CAMPO_PIN, pin ? 1 : 0); }
int trava_definir_pausada(const char *id, int p) { return definirCampo(id, CAMPO_PAUSADA, p ? 1 : 0); }

static int definirMembrosLocked(const char *id, const int *pf, int nPerfis,
                                const char *const *amigos, const char *const *nomes, int nAmigos) {
  int i = achar(id), k, r = 0;
  if (i < 0) return 0;
  {
    Trava *t = &travas[i];
    Trava novo = *t;
    novo.n = 0;
    // O ativo fica sempre (sair e outro gesto: trava_apagar ou trava_sair).
    for (k = 0; k < t->n; k++)
      if (t->m[k].perfil == ativo) { novo.m[novo.n++] = t->m[k]; break; }
    for (k = 0; pf && k < nPerfis && novo.n < TRAVA_MEMBROS; k++) {
      int j, dup = 0, velho = -1;
      if (pf[k] < 1) continue;
      for (j = 0; j < novo.n; j++) if (novo.m[j].perfil == pf[k]) dup = 1;
      if (dup) continue;
      for (j = 0; j < t->n; j++) if (t->m[j].perfil == pf[k]) velho = j;
      if (velho >= 0) { novo.m[novo.n] = t->m[velho]; novo.m[novo.n].estado = TRAVA_DENTRO; novo.n++; }
      else preencherMembro(&novo.m[novo.n++], pf[k]);
    }
    for (k = 0; amigos && k < nAmigos && novo.n < TRAVA_MEMBROS; k++) {
      int j, dup = 0, velho = -1, pp;
      if (!amigos[k] || !amigos[k][0]) continue;
      pp = perfilDaPessoa(amigos[k]);
      if (pp > 0) {
        for (j = 0; j < novo.n; j++) if (novo.m[j].perfil == pp) dup = 1;
        if (!dup) {
          for (j = 0; j < t->n; j++) if (t->m[j].perfil == pp) velho = j;
          if (velho >= 0) { novo.m[novo.n] = t->m[velho]; novo.m[novo.n].estado = TRAVA_DENTRO; novo.n++; }
          else preencherMembro(&novo.m[novo.n++], pp);
        }
        continue;
      }
      for (j = 0; j < novo.n; j++)
        if (novo.m[j].pessoa[0] && !strcmp(novo.m[j].pessoa, amigos[k])) dup = 1;
      if (dup) continue;
      for (j = 0; j < t->n; j++)
        if (t->m[j].pessoa[0] && !strcmp(t->m[j].pessoa, amigos[k])) velho = j;
      if (velho >= 0) {
        novo.m[novo.n] = t->m[velho];
        novo.m[novo.n].perfil = 0;
        if (novo.m[novo.n].estado == TRAVA_SAIU) novo.m[novo.n].estado = TRAVA_CONVIDADO;
        if (nomes && nomes[k] && nomes[k][0]) limpo(novo.m[novo.n].nome, sizeof novo.m[novo.n].nome, nomes[k]);
        novo.n++;
      } else preencherAmigo(&novo.m[novo.n++], amigos[k], nomes ? nomes[k] : NULL);
    }
    if (novo.n >= 2) {
      int igual = novo.n == t->n;
      if (trava_tem_amigo(&novo)) { novo.modo = TRAVA_SEPARADOS; novo.pin = 0; }
      igual = igual && novo.modo == t->modo && novo.pin == t->pin;
      for (k = 0; igual && k < novo.n; k++)
        igual = novo.m[k].perfil == t->m[k].perfil &&
                novo.m[k].estado == t->m[k].estado &&
                !strcmp(novo.m[k].pessoa, t->m[k].pessoa);
      if (!igual) {
        novo.atualizado = agora();
        *t = novo;
        enfileirar("membros", id, NULL, 0, 0, 0);
        mudou();
        r = 1;
      }
    }
  }
  return r;
}

int trava_definir_membros_ext(const char *id, const int *pf, int nPerfis,
                              const char *const *amigos, const char *const *nomes, int nAmigos) {
  int r;
  pthread_mutex_lock(&mtx);
  r = definirMembrosLocked(id, pf, nPerfis, amigos, nomes, nAmigos);
  pthread_mutex_unlock(&mtx);
  return r;
}

int trava_definir_membros(const char *id, const int *pf, int n) {
  const char *amigos[TRAVA_MEMBROS];
  const char *nomes[TRAVA_MEMBROS];
  int na = 0, i, k, r;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    for (k = 0; k < travas[i].n && na < TRAVA_MEMBROS; k++) {
      if (travas[i].m[k].perfil == 0 && travas[i].m[k].estado != TRAVA_SAIU &&
          travas[i].m[k].pessoa[0]) {
        amigos[na] = travas[i].m[k].pessoa;
        nomes[na] = travas[i].m[k].nome;
        na++;
      }
    }
  }
  r = definirMembrosLocked(id, pf, n, amigos, nomes, na);
  pthread_mutex_unlock(&mtx);
  return r;
}

static void removerTravaLocked(int i, const char *op) {
  int local = travas[i].local;
  char id[TRAVA_ID_MAX];
  snprintf(id, sizeof id, "%s", travas[i].id);
  memmove(&travas[i], &travas[i + 1], sizeof travas[0] * (size_t)(nTravas - i - 1));
  nTravas--;
  if (local) {
    // Nunca chegou ao servidor: as operacoes dela saem junto.
    int k = 0, j;
    for (j = 0; j < nFila; j++) if (strcmp(fila[j].id, id)) fila[k++] = fila[j];
    nFila = k;
  } else if (op) enfileirar(op, id, NULL, 0, 0, 0);
  mudou();
}

int trava_apagar(const char *id) {
  int i, r = 0;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    removerTravaLocked(i, "apagar");
    r = 1;
  }
  pthread_mutex_unlock(&mtx);
  return r;
}

int trava_aceitar(const char *id) {
  int i, eu, r = 0;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    eu = trava_membro_do_perfil(&travas[i], ativo);
    if (eu >= 0 && travas[i].m[eu].estado == TRAVA_CONVIDADO) {
      travas[i].m[eu].estado = TRAVA_DENTRO;
      travas[i].atualizado = agora();
      if (!travas[i].local) enfileirar("aceitar", id, NULL, 0, 0, 0);
      mudou();
      r = 1;
    }
  }
  pthread_mutex_unlock(&mtx);
  return r;
}

static int sairOuRecusar(const char *id, int somenteConvite) {
  int i, eu, r = 0;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    eu = trava_membro_do_perfil(&travas[i], ativo);
    if (eu >= 0 && travas[i].m[eu].estado != TRAVA_SAIU &&
        (!somenteConvite || travas[i].m[eu].estado == TRAVA_CONVIDADO)) {
      const char *op = travas[i].m[eu].estado == TRAVA_CONVIDADO ? "recusar" : "sair";
      int k, resto = 0, outroLocal = 0;
      for (k = 0; k < travas[i].n; k++) {
        if (k == eu || travas[i].m[k].estado == TRAVA_SAIU) continue;
        resto++;
        if (travas[i].m[k].perfil > 0) outroLocal = 1;
      }
      if (resto < 2 || !outroLocal) removerTravaLocked(i, op);
      else {
        travas[i].m[eu].estado = TRAVA_SAIU;
        travas[i].atualizado = agora();
        if (!travas[i].local) enfileirar(op, id, NULL, 0, 0, 0);
        mudou();
      }
      r = 1;
    }
  }
  pthread_mutex_unlock(&mtx);
  return r;
}

int trava_recusar(const char *id) { return sairOuRecusar(id, 1); }
int trava_sair(const char *id) { return sairOuRecusar(id, 0); }

static void upsertLicenca(Trava *tv, const char *de, const char *ep, long long criado, int resp) {
  int k;
  for (k = 0; k < tv->nLic && k < TRAVA_LICENCAS; k++) {
    if (!strcmp(tv->lic[k].de, de) && !strcmp(tv->lic[k].ep, ep)) {
      if (criado > 0 && tv->lic[k].criado <= 0) tv->lic[k].criado = criado;
      tv->lic[k].resposta = resp;
      tv->lic[k].geracaoServidor = 0; // alteração local ou reaplicada da fila
      return;
    }
  }
  if (tv->nLic >= TRAVA_LICENCAS) {
    memmove(&tv->lic[1], &tv->lic[0], sizeof tv->lic[0] * (TRAVA_LICENCAS - 1));
    tv->nLic = TRAVA_LICENCAS - 1;
  } else if (tv->nLic > 0) {
    memmove(&tv->lic[1], &tv->lic[0], sizeof tv->lic[0] * (size_t)tv->nLic);
  }
  memset(&tv->lic[0], 0, sizeof tv->lic[0]);
  limpo(tv->lic[0].de, sizeof tv->lic[0].de, de);
  limpo(tv->lic[0].ep, sizeof tv->lic[0].ep, ep);
  tv->lic[0].criado = criado;
  tv->lic[0].resposta = resp;
  tv->nLic++;
}

int trava_licenca_pedir(const char *id, int t, int e) {
  int i;
  char pessoa[TRAVA_PESSOA_MAX], ep[32];
  if (!id || t < 1 || e < 1) return 0;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    trava_pessoa_do_perfil(ativo, pessoa, sizeof pessoa);
    if (!pessoa[0]) snprintf(pessoa, sizeof pessoa, "perfil:%d", ativo);
    snprintf(ep, sizeof ep, "T%dE%d", t, e);
    upsertLicenca(&travas[i], pessoa, ep, agora(), -1);
    travas[i].atualizado = agora();
    if (!travas[i].local) enfileirar("licenca", id, pessoa, t, e, 0);
    mudou();
    pthread_mutex_unlock(&mtx);
    return 1;
  }
  pthread_mutex_unlock(&mtx);
  return 0;
}

int trava_licenca_responder(const char *id, const char *de, const char *ep, int permitir) {
  int i, v = permitir ? 1 : 0;
  if (!id || !de || !de[0] || !ep || !ep[0]) return 0;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0) {
    upsertLicenca(&travas[i], de, ep, agora(), v);
    travas[i].atualizado = agora();
    if (!travas[i].local) enfileirarEx("licresp", id, de, ep, 0, 0, v);
    mudou();
    pthread_mutex_unlock(&mtx);
    return 1;
  }
  pthread_mutex_unlock(&mtx);
  return 0;
}

// So com o mutex. Registra "alcancou voce" quando o membro `k` passa do ponto
// em que o perfil ativo esperava por ele.
static void notarAlcance(const Trava *t, int k, int antesT, int antesE) {
  int eu = trava_membro_do_perfil(t, ativo);
  const TravaMembro *me, *m;
  if (eu < 0 || k == eu || t->modo != TRAVA_SEPARADOS || t->pausada) return;
  me = &t->m[eu]; m = &t->m[k];
  if (!comecou(me)) return;
  if (trava_ep_cmp(antesT, antesE, me->t, me->e) < 0 &&
      trava_ep_cmp(m->t, m->e, me->t, me->e) >= 0 && nAlcances < 8) {
    TravaAlcance *a = &alcances[nAlcances++];
    snprintf(a->id, sizeof a->id, "%s", t->id);
    a->membro = k; a->t = m->t; a->e = m->e;
  }
}

int trava_passo(const char *serie, int perfil, int t, int e, int desfazer) {
  char s[24];
  int i, k = 0;
  serieDe(serie, s, sizeof s);
  // (0, 0) so pelo Desfazer: volta a "nao comecou".
  if (!s[0] || (desfazer ? (t < 0 || e < 0 || (t == 0) != (e == 0)) : (t <= 0 || e <= 0))) return 0;
  pthread_mutex_lock(&mtx);
  for (i = 0; i < nTravas; i++) {
    Trava *tv = &travas[i];
    int m;
    if (strcmp(tv->serie, s)) continue;
    m = trava_membro_do_perfil(tv, perfil);
    if (m < 0 || tv->m[m].estado != TRAVA_DENTRO) continue;
    if (desfazer ? trava_ep_cmp(t, e, tv->m[m].t, tv->m[m].e) != 0
                 : trava_ep_cmp(t, e, tv->m[m].t, tv->m[m].e) > 0) {
      int at = tv->m[m].t, ae = tv->m[m].e;
      tv->m[m].t = t; tv->m[m].e = e; tv->m[m].em = agora();
      tv->atualizado = tv->m[m].em;
      if (!desfazer) notarAlcance(tv, m, at, ae);
      enfileirar("passo", tv->id, tv->m[m].pessoa, t, e, desfazer ? 1 : 0);
      k++;
    }
  }
  if (k) mudou();
  pthread_mutex_unlock(&mtx);
  return k;
}

int trava_posicao(const char *id, int perfil, int t, int e, long long em) {
  int i, m, r = 0;
  pthread_mutex_lock(&mtx);
  i = achar(id);
  if (i >= 0 && (m = trava_membro_do_perfil(&travas[i], perfil)) >= 0 &&
      trava_ep_cmp(t, e, travas[i].m[m].t, travas[i].m[m].e) > 0) {
    int at = travas[i].m[m].t, ae = travas[i].m[m].e;
    travas[i].m[m].t = t; travas[i].m[m].e = e; travas[i].m[m].em = em;
    notarAlcance(&travas[i], m, at, ae);
    mudou();
    r = 1;
  }
  pthread_mutex_unlock(&mtx);
  return r;
}

int trava_alcance_proximo(TravaAlcance *ev) {
  int r = 0;
  pthread_mutex_lock(&mtx);
  if (nAlcances > 0) {
    *ev = alcances[0];
    memmove(&alcances[0], &alcances[1], sizeof alcances[0] * (size_t)(nAlcances - 1));
    nAlcances--;
    r = 1;
  }
  pthread_mutex_unlock(&mtx);
  return r;
}

// ================================================================ servidor

const char *trava_etag(void) { return etag; }
void trava_definir_etag(const char *e) {
  pthread_mutex_lock(&mtx);
  snprintf(etag, sizeof etag, "%s", e ? e : "");
  gravar();
  pthread_mutex_unlock(&mtx);
}
long long trava_rev(void) { return rev; }
void trava_definir_rev(long long r) {
  pthread_mutex_lock(&mtx);
  if (r != rev) { rev = r; gravar(); }
  pthread_mutex_unlock(&mtx);
}

// Numero na profundidade 1 de um objeto JSON [ini, fim), evitando colisao com
// chaves internas como `licencas[].criado`.
static double jsNumRaiz(const char *ini, const char *fim, const char *chave, double padrao) {
  const char *p = ini;
  size_t cn;
  int prof = 0;
  if (!ini || !chave) return padrao;
  cn = strlen(chave);
  if (!fim) fim = ini + strlen(ini);
  while (p < fim && *p && *p != '{') p++;
  for (; p < fim && *p; p++) {
    if (*p == '"') {
      const char *q = p + 1;
      for (; q < fim && *q; q++) {
        if (*q == '\\' && q + 1 < fim && q[1]) q++;
        else if (*q == '"') break;
      }
      if (q >= fim || *q != '"') break;
      if (prof == 1) {
        const char *v = q + 1;
        while (v < fim && (unsigned char)*v <= ' ') v++;
        if (v < fim && *v == ':' && (size_t)(q - p - 1) == cn && !memcmp(p + 1, chave, cn)) {
          const char *s = v + 1;
          while (s < fim && (unsigned char)*s <= ' ') s++;
          if (s < fim && *s == '"') s++;
          if (s < fim && ((*s >= '0' && *s <= '9') || *s == '-' || *s == '.')) {
            char num[64], *fn;
            const char *e = s;
            size_t len;
            double d;
            while (e < fim && ((*e >= '0' && *e <= '9') || *e == '-' || *e == '+' ||
                               *e == '.' || *e == 'e' || *e == 'E')) e++;
            len = (size_t)(e - s);
            if (len < sizeof num) {
              memcpy(num, s, len); num[len] = 0;
              d = strtod(num, &fn);
              if (fn != num) return d;
            }
          }
        }
      }
      p = q;
    } else if (*p == '{' || *p == '[') prof++;
    else if (*p == '}' || *p == ']') { if (--prof <= 0) break; }
  }
  return padrao;
}

static int temFilaOp(const char *id, const char *op, int perfil) {
  int j;
  for (j = 0; j < nFila; j++) {
    if (strcmp(fila[j].id, id)) continue;
    if (op && strcmp(fila[j].op, op)) continue;
    if (perfil > 0 && fila[j].perfil != perfil) continue;
    return 1;
  }
  return 0;
}

// O serviço envia inteiros JSON. Valor ausente, fracionário ou fora da
// faixa não pode virar uma pendência antiga por truncamento ou valor padrão.
static long long inteiroLicenca(const char *obj, const char *fim, const char *chave) {
  const char *s = js_valor_raiz_em(obj, fim, chave);
  if (!s || s >= fim || (*s != '-' && !isdigit((unsigned char)*s))) return 0;
  errno = 0;
  char *apos;
  long long v = strtoll(s, &apos, 10);
  if (errno || apos == s) return 0;
  while (apos < fim && isspace((unsigned char)*apos)) apos++;
  return apos < fim && (*apos == ',' || *apos == '}') ? v : 0;
}

int trava_aplicar_servidor(const char *json, int perfil) {
  const char *a;
  Trava novas[TRAVA_MAX];
  int n = 0, i, k;
  unsigned identidade = trava_identidade_geracao();
  long long recebido = agora();
  if (!json || !js_tem(json, NULL, "travas")) return 0;
  memset(novas, 0, sizeof novas);
  a = js_array(json, NULL, "travas");
  while (a && *a == '{' && n < TRAVA_MAX) {
    const char *f = js_fim(a), *mm, *ll;
    Trava *t = &novas[n];
    char tmp[TRAVA_PESSOA_MAX];
    memset(t, 0, sizeof *t);
    if (!f) break;
    js_texto_raiz_em(a, f, "id", t->id, sizeof t->id);
    js_texto_raiz_em(a, f, "serie", tmp, sizeof tmp);
    serieDe(tmp, t->serie, sizeof t->serie);
    js_texto_raiz_em(a, f, "titulo", tmp, sizeof tmp);
    limpo(t->titulo, sizeof t->titulo, tmp);
    { char p[400] = ""; js_texto_raiz_em(a, f, "poster", p, sizeof p); limpo(t->poster, sizeof t->poster, p); }
    js_texto_raiz_em(a, f, "criador", t->criador, sizeof t->criador);
    t->modo = (int)jsNumRaiz(a, f, "modo", 1) == 0 ? TRAVA_JUNTOS : TRAVA_SEPARADOS;
    t->pin = (int)jsNumRaiz(a, f, "pin", 0) ? 1 : 0;
    t->pausada = (int)jsNumRaiz(a, f, "pausada", 0) ? 1 : 0;
    t->criado = (long long)jsNumRaiz(a, f, "criado", 0);
    t->atualizado = (long long)jsNumRaiz(a, f, "atualizado", 0);
    mm = js_array(a, f, "membros");
    while (mm && *mm == '{' && t->n < TRAVA_MEMBROS) {
      const char *mf = js_fim(mm);
      TravaMembro *m = &t->m[t->n];
      char ntmp[64] = "", atmp[256] = "";
      if (!mf) break;
      memset(m, 0, sizeof *m);
      js_texto(mm, mf, "pessoa", m->pessoa, sizeof m->pessoa);
      js_texto(mm, mf, "nome", ntmp, sizeof ntmp);
      js_texto(mm, mf, "av", atmp, sizeof atmp);
      limpo(m->nome, sizeof m->nome, ntmp);
      limpo(m->avatar, sizeof m->avatar, atmp);
      m->estado = js_int(mm, mf, "estado", TRAVA_DENTRO);
      m->t = js_int(mm, mf, "t", 0);
      m->e = js_int(mm, mf, "e", 0);
      m->em = (long long)js_num(mm, mf, "em", 0);
      if (m->pessoa[0]) t->n++;
      mm = js_prox(mf);
    }
    ll = js_array(a, f, "licencas");
    while (ll && *ll == '{' && t->nLic < TRAVA_LICENCAS) {
      const char *lf = js_fim(ll);
      TravaLicenca *l = &t->lic[t->nLic];
      if (!lf) break;
      memset(l, 0, sizeof *l);
      js_texto_raiz_em(ll, lf, "de", l->de, sizeof l->de);
      js_texto_raiz_em(ll, lf, "ep", l->ep, sizeof l->ep);
      l->criado = inteiroLicenca(ll, lf, "criado");
      long long resp = inteiroLicenca(ll, lf, "resposta");
      l->resposta = resp == 1 || resp == -1 ? (int)resp : 0;
      // Este campo não faz parte do arquivo em disco. Só a resposta
      // recebida nesta identidade pode autorizar uma espera da conta.
      if (perfil == ativo && conta[0] && l->criado > 0 && l->criado <= recebido)
        l->geracaoServidor = identidade;
      if (l->de[0] && l->ep[0]) t->nLic++;
      ll = js_prox(lf);
    }
    if (t->id[0] && t->serie[0] && t->n > 0) n++;
    a = js_prox(f);
  }
  pthread_mutex_lock(&mtx);
  for (i = 0; i < n; ) {
    Trava *t = &novas[i];
    int velho, j;
    if (temFilaOp(t->id, "apagar", 0)) {
      memmove(&novas[i], &novas[i + 1], sizeof novas[0] * (size_t)(n - i - 1));
      n--;
      continue;
    }
    velho = achar(t->id);
    if (temFilaOp(t->id, NULL, 0))
      for (k = 0; k < t->nLic; k++) t->lic[k].geracaoServidor = 0;
    if (velho >= 0 && temFilaOp(t->id, "membros", 0)) {
      t->n = travas[velho].n;
      memcpy(t->m, travas[velho].m, sizeof t->m);
      t->modo = travas[velho].modo;
      t->pin = travas[velho].pin;
    }
    for (k = 0; k < t->n; k++) {
      TravaMembro *m = &t->m[k];
      m->perfil = perfilDaPessoa(m->pessoa);
      if (m->perfil == perfil && (temFilaOp(t->id, "sair", perfil) || temFilaOp(t->id, "recusar", perfil)))
        m->estado = TRAVA_SAIU;
      else if (m->perfil == perfil && temFilaOp(t->id, "aceitar", perfil) && m->estado == TRAVA_CONVIDADO)
        m->estado = TRAVA_DENTRO;
      // A posicao local MAIS ADIANTADA fica: o passo dela pode estar na fila.
      if (velho >= 0 && m->perfil > 0) {
        int jv = trava_membro_do_perfil(&travas[velho], m->perfil);
        if (jv >= 0) {
          const TravaMembro *v = &travas[velho].m[jv];
          if (trava_ep_cmp(v->t, v->e, m->t, m->e) > 0) {
            m->t = v->t; m->e = v->e; m->em = v->em;
          }
        }
      }
    }
    if (velho >= 0) {
      for (k = 0; k < t->n; k++) {
        const TravaMembro *m = &t->m[k];
        int jv = -1;
        if (m->perfil > 0) jv = trava_membro_do_perfil(&travas[velho], m->perfil);
        else {
          for (j = 0; j < travas[velho].n; j++)
            if (travas[velho].m[j].pessoa[0] && !strcmp(travas[velho].m[j].pessoa, m->pessoa)) { jv = j; break; }
        }
        if (jv >= 0) {
          const TravaMembro *v = &travas[velho].m[jv];
          if (m->estado == TRAVA_DENTRO && v->estado == TRAVA_DENTRO &&
              trava_ep_cmp(m->t, m->e, v->t, v->e) > 0)
            notarAlcance(t, k, v->t, v->e);
        }
      }
      if (temFilaOp(t->id, "modo", 0)) t->modo = travas[velho].modo;
      if (temFilaOp(t->id, "pin", 0)) t->pin = travas[velho].pin;
      if (temFilaOp(t->id, "pausar", 0)) t->pausada = travas[velho].pausada;
    }
    for (j = 0; j < nFila; j++) {
      const TravaOp *op = &fila[j];
      if (strcmp(op->id, t->id)) continue;
      if (!strcmp(op->op, "licenca")) {
        char ep[32];
        snprintf(ep, sizeof ep, "T%dE%d", op->a, op->b);
        upsertLicenca(t, op->pessoa, ep, agora(), -1);
      } else if (!strcmp(op->op, "licresp")) {
        upsertLicenca(t, op->pessoa, op->ep, agora(), op->c);
      }
    }
    i++;
  }
  // As locais (ainda nao confirmadas) e as que tem operacao na fila ficam como
  // estao: o servidor ainda nao sabe delas.
  for (i = 0; i < nTravas && n < TRAVA_MAX; i++) {
    int j, temOp = 0, ja = 0;
    for (j = 0; j < n; j++) if (!strcmp(novas[j].id, travas[i].id)) ja = 1;
    if (ja) continue;
    for (j = 0; j < nFila; j++)
      if (!strcmp(fila[j].id, travas[i].id) && strcmp(fila[j].op, "passo") &&
          strcmp(fila[j].op, "apagar") && strcmp(fila[j].op, "sair") && strcmp(fila[j].op, "recusar"))
        temOp = 1;
    if (travas[i].local || temOp || trava_membro_do_perfil(&travas[i], perfil) < 0)
      novas[n++] = travas[i];
  }
  memcpy(travas, novas, sizeof travas[0] * (size_t)n);
  nTravas = n;
  mudou();
  pthread_mutex_unlock(&mtx);
  return 1;
}

void trava_confirmar(const char *idLocal, const char *idServidor) {
  int i, j;
  if (!idLocal || !idServidor || !idServidor[0]) return;
  pthread_mutex_lock(&mtx);
  i = achar(idLocal);
  if (i >= 0) {
    snprintf(travas[i].id, sizeof travas[i].id, "%s", idServidor);
    travas[i].local = 0;
    for (j = 0; j < nFila; j++)
      if (!strcmp(fila[j].id, idLocal)) snprintf(fila[j].id, sizeof fila[j].id, "%s", idServidor);
    mudou();
  }
  pthread_mutex_unlock(&mtx);
}

int trava_fila_n(void) { return nFila; }
int trava_fila_ver(int i, TravaOp *op) {
  int r = 0;
  pthread_mutex_lock(&mtx);
  if (i >= 0 && i < nFila) { *op = fila[i]; r = 1; }
  pthread_mutex_unlock(&mtx);
  return r;
}
void trava_fila_feita(int n) {
  pthread_mutex_lock(&mtx);
  if (n > nFila) n = nFila;
  if (n > 0) {
    memmove(&fila[0], &fila[n], sizeof fila[0] * (size_t)(nFila - n));
    nFila -= n;
    gravar();
  }
  pthread_mutex_unlock(&mtx);
}

int trava_fila_tirar(const TravaOp *op) {
  int i, r = 0;
  pthread_mutex_lock(&mtx);
  for (i = 0; i < nFila; i++) {
    const TravaOp *o = &fila[i];
    if (!strcmp(o->op, op->op) && !strcmp(o->id, op->id) && !strcmp(o->pessoa, op->pessoa) &&
        !strcmp(o->ep, op->ep) && o->a == op->a && o->b == op->b && o->c == op->c) {
      memmove(&fila[i], &fila[i + 1], sizeof fila[0] * (size_t)(nFila - i - 1));
      nFila--;
      gravar();
      r = 1;
      break;
    }
  }
  pthread_mutex_unlock(&mtx);
  return r;
}
