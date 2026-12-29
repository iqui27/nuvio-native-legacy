// Gravar sempre. Ver dvrregra.h.
#include "dvrregra.h"
#include "dados.h"
#include "epg.h"
#include "guia.h"
#include "guiav5ui.h"
#include "idioma.h"
#include "liveturbo.h"
#include "mediaurl.h"
#include "perfis.h"
#include "xtream.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- puras -------------------------------------------------------------------------------
// "Severance T2 E5", "Severance S02E05: Trojan's Horse" e "Severance (R)" sao "Severance".
static int numero(const char **p) { int n = 0; while (isdigit((unsigned char)**p)) { (*p)++; n++; } return n; }
static const char *marca(const char *s) {     // onde comeca a temporada ou o episodio; NULL = nao tem
  for (const char *p = s; *p; p++) {
    const char *q = p; int c = toupper((unsigned char)*p);
    if (p != s && isalnum((unsigned char)p[-1])) continue;
    if (c == 'T' || c == 'S' || c == 'E') {
      q++; if (c == 'E' && toupper((unsigned char)*q) == 'P') q++;
      while (*q == '.' || *q == ' ') q++;
      if (numero(&q) && (c == 'E' || !isalpha((unsigned char)*q) || toupper((unsigned char)*q) == 'E')) return p;
    }
    if (isdigit((unsigned char)*p)) { if (numero(&q) <= 2 && (*q == 'x' || *q == 'X') && isdigit((unsigned char)q[1]) && p != s) return p; }
  }
  return NULL;
}
void dvrregra_titulo_base(const char *t, char *out, size_t n) {
  const char *m; size_t k;
  if (!n) return;
  snprintf(out, n, "%s", t ? t : "");
  m = marca(out);
  if (m && m > out + 1) out[m - out] = 0;
  { char *p = strrchr(out, '('); if (p && p > out + 1 && strlen(p) <= 6) *p = 0; }     // (R), (HD), (2024)
  for (k = strlen(out); k && (strchr(" :,;|.-", out[k - 1]) != NULL); ) out[--k] = 0;
  if (k > 3 && !strcmp(out + k - 3, "\xe2\x80\x93")) { k -= 3; out[k] = 0; while (k && out[k - 1] == ' ') out[--k] = 0; }
}
static int mesmo(const char *a, const char *b) {
  char x[160], y[160]; dvrregra_titulo_base(a, x, sizeof x); dvrregra_titulo_base(b, y, sizeof y);
  return x[0] && !strcasecmp(x, y);
}
static unsigned somar(unsigned h, const char *s) { for (; s && *s; s++) { h ^= (unsigned char)tolower((unsigned char)*s); h *= 16777619u; } return h; }
unsigned dvrregra_episodio(const char *titulo, const char *desc, time_t ini) {
  unsigned h = somar(2166136261u, titulo);
  // Com o episodio no titulo ou uma descricao, a reprise tem o mesmo texto. Sem nenhum
  // dos dois, o melhor que da para saber e o dia: a novela de amanha e outra.
  if (titulo && marca(titulo)) return h | 1u;
  if (desc && desc[0]) return somar(h, desc) | 1u;
  { struct tm m; char d[16]; localtime_r(&ini, &m); strftime(d, sizeof d, "%Y%m%d", &m); return somar(h, d) | 1u; }
}
void dvrregra_alvo_time(const EspEvento *e, int p, char *o, size_t n) { snprintf(o, n, "%s|%s|%s", e->modalidade, e->ligaId, e->participantes[p].id); }
void dvrregra_alvo_liga(const EspEvento *e, char *o, size_t n) { snprintf(o, n, "%s|%s", e->modalidade, e->ligaId); }

// --- disco --------------------------------------------------------------------------------
// Uma linha por regra e uma por feito: o que a regra ja agendou, para nao repetir nem
// recriar o que a pessoa cancelou, e para saber que gravacao e de quem.
typedef struct { unsigned regra, item; time_t ini; char canal[96]; } Feito;
#define FEITOS 400
static DvrRegra regras[DVRR_MAX]; static int nRegras;
static Feito feitos[FEITOS]; static int nFeitos;
static int lido = -1;
static unsigned chave(const DvrRegra *r) {
  char t[8]; unsigned h; snprintf(t, sizeof t, "%d|", r->tipo);
  h = somar(somar(2166136261u, t), r->alvo);
  return (r->tipo == DVRR_SERIE ? somar(h, r->titulo) : h) | 1u;
}
static void arquivo(char *b, size_t n) { snprintf(b, n, "dvr-regras-p%d.txt", perfis_ativo()); }
static void limpar(char *s) { for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' '; }
static void ler(void) {
  char a[48], *t, *l, *ctx = NULL;
  if (lido == perfis_ativo()) return;
  lido = perfis_ativo(); nRegras = nFeitos = 0;
  arquivo(a, sizeof a); t = dados_ler(a);
  for (l = t ? strtok_r(t, "\n", &ctx) : NULL; l; l = strtok_r(NULL, "\n", &ctx)) {
    if (l[0] == 'R' && nRegras < DVRR_MAX) {
      DvrRegra r; char *c[9]; int n = 0;
      for (char *p = l; n < 9; ) { c[n++] = p; if (!(p = strchr(p, '\t'))) break; *p++ = 0; }
      if (n < 9) continue;
      memset(&r, 0, sizeof r);
      r.tipo = atoi(c[1]); r.todas = atoi(c[2]); r.guardar = atoi(c[3]); r.antes = atoi(c[4]); r.depois = atoi(c[5]);
      snprintf(r.alvo, sizeof r.alvo, "%s", c[6]); snprintf(r.titulo, sizeof r.titulo, "%s", c[7]); snprintf(r.logo, sizeof r.logo, "%s", c[8]);
      if (r.tipo >= 0 && r.tipo <= DVRR_LIGA && r.alvo[0]) regras[nRegras++] = r;
    } else if (l[0] == 'F' && nFeitos < FEITOS) {
      Feito f; long long q; memset(&f, 0, sizeof f);
      if (sscanf(l, "F\t%x\t%x\t%lld\t%95[^\n]", &f.regra, &f.item, &q, f.canal) == 4) { f.ini = (time_t)q; feitos[nFeitos++] = f; }
    }
  }
  free(t);
}
static int gravar(void) {
  char a[48], *b; size_t w = 0, cap = (size_t)nRegras * 900u + (size_t)nFeitos * 150u + 64u; int ok;
  if (!(b = malloc(cap))) return 0;
  b[0] = 0;
  for (int i = 0; i < nRegras; i++) { const DvrRegra *r = &regras[i];
    w += (size_t)snprintf(b + w, cap - w, "R\t%d\t%d\t%d\t%d\t%d\t%s\t%s\t%s\n", r->tipo, r->todas, r->guardar, r->antes, r->depois, r->alvo, r->titulo, r->logo); }
  for (int i = 0; i < nFeitos; i++) w += (size_t)snprintf(b + w, cap - w, "F\t%x\t%x\t%lld\t%s\n", feitos[i].regra, feitos[i].item, (long long)feitos[i].ini, feitos[i].canal);
  arquivo(a, sizeof a); ok = dados_gravar(a, b); free(b);
  return ok;
}
int dvrregra_n(void) { ler(); return nRegras; }
const DvrRegra *dvrregra_item(int i) { ler(); return i >= 0 && i < nRegras ? &regras[i] : NULL; }
int dvrregra_achar(int tipo, const char *alvo, const char *titulo) {
  ler();
  for (int i = 0; i < nRegras; i++) if (regras[i].tipo == tipo && !strcmp(regras[i].alvo, alvo) && (tipo != DVRR_SERIE || mesmo(regras[i].titulo, titulo))) return i;
  return -1;
}

// --- o que a regra ja fez -----------------------------------------------------------------
static int jaFez(unsigned regra, unsigned item) { for (int i = 0; i < nFeitos; i++) if (feitos[i].regra == regra && feitos[i].item == item) return 1; return 0; }
static void anotar(unsigned regra, unsigned item, const char *canal, time_t ini) {
  if (nFeitos == FEITOS) { memmove(feitos, feitos + 1, sizeof *feitos * (FEITOS - 1)); nFeitos--; }
  feitos[nFeitos].regra = regra; feitos[nFeitos].item = item; feitos[nFeitos].ini = ini;
  snprintf(feitos[nFeitos++].canal, sizeof feitos[0].canal, "%s", canal);
}
static int eDela(unsigned regra, const char *canal, time_t ini) {
  for (int i = 0; i < nFeitos; i++) if (feitos[i].regra == regra && feitos[i].ini == ini && !strcmp(feitos[i].canal, canal)) return 1;
  return 0;
}
static int maisNova(const void *a, const void *b) { time_t x = ((const DvrGravacao *)a)->ini, y = ((const DvrGravacao *)b)->ini; return x < y ? 1 : x > y ? -1 : 0; }
int dvrregra_gravacoes(int i, DvrGravacao *out, int max) {
  const DvrRegra *r = dvrregra_item(i); DvrGravacao *g; int n = dvr_listar_gravacoes(NULL, 0), k = 0; unsigned c;
  if (!r || n < 1 || !(g = malloc(sizeof *g * (size_t)n))) return 0;
  n = dvr_listar_gravacoes(g, n); c = chave(r);
  for (int j = 0; j < n; j++) if (eDela(c, g[j].canalId, g[j].ini)) g[k++] = g[j];
  if (k) qsort(g, (size_t)k, sizeof *g, maisNova);
  for (int j = 0; out && j < k && j < max; j++) out[j] = g[j];
  free(g);
  return k;
}
int dvrregra_proximo(int i, DvrAgendamento *out) {
  const DvrRegra *r = dvrregra_item(i); DvrAgendamento a[64]; int n = dvr_listar_agendados(a, 64), achou = -1; unsigned c;
  if (!r) return 0;
  c = chave(r);
  for (int j = 0; j < n && j < 64; j++) if ((a[j].estado == DVR_AG_PENDENTE || a[j].estado == DVR_AG_GRAVANDO) && eDela(c, a[j].canalId, a[j].ini) && (achou < 0 || a[j].ini < a[achou].ini)) achou = j;
  if (achou < 0) return 0;
  *out = a[achou]; return 1;
}
// So apaga gravacao DESTA regra, e so com um limite que a pessoa escolheu.
static void guardarSo(int i) {
  DvrGravacao g[40]; int n = dvrregra_gravacoes(i, g, 40), lim = regras[i].guardar;
  if (lim < 1 || n <= lim) return;
  for (int j = lim; j < n && j < 40; j++) dvr_apagar_gravacao(g[j].id);
}

// --- agendar ------------------------------------------------------------------------------
static Uint32 proxima; static int vez, cursorEv, cursorCanal;
static int salvou;
int dvrregra_conexoes(const char *id) {
  XtreamConta c; char u[NV_MEDIA_URL_MAX], ua[256], ref[512];
  if (xtream_canal_limitado(id)) return 1;
  if (xtream_conta_canal(id, &c)) return c.maxConexoes > 0 ? c.maxConexoes : 0;
  return guia_m3u_canal(id, u, sizeof u, ua, sizeof ua, ref, sizeof ref) ? liveturbo_limite(u) : 0;
}
int dvrregra_choque(const char *id, time_t ini, time_t fim, DvrAgendamento *out) {
  static DvrAgendamento a[64]; char f[128] = "", g[128]; int n, m = 0, teto = dvrregra_conexoes(id);
  if (teto <= 0 || !guia_fonte_do_canal(id, f, sizeof f)) return 0;
  n = dvr_listar_agendados(a, 64);
  for (int j = 0; j < n; j++) {
    if ((a[j].estado != DVR_AG_PENDENTE && a[j].estado != DVR_AG_GRAVANDO) || a[j].doArquivo || ini >= a[j].fim || fim <= a[j].ini) continue;
    if (!strcmp(a[j].canalId, id) && a[j].ini == ini) continue;
    if (!guia_fonte_do_canal(a[j].canalId, g, sizeof g) || strcmp(f, g)) continue;
    if (m != j) a[m] = a[j];
    m++;
  }
  // A ocupação só aumenta no início da janela ou de uma gravação.
  // Intervalos consecutivos podem usar a mesma conexão.
  if (m < teto) return 0;
  for (int i = 0; i < m; i++) {
    time_t instante = a[i].ini > ini ? a[i].ini : ini;
    int simultaneas = 0, primeira = -1;
    for (int j = 0; j < m; j++) {
      if (a[j].ini > instante || a[j].fim <= instante) continue;
      if (primeira < 0) primeira = j;
      if (++simultaneas == teto) {
        if (out) *out = a[primeira];
        return 1;
      }
    }
  }
  return 0;
}
static void agendar(int i, unsigned item, const char *canal, const char *nome, const char *titulo, time_t ini, time_t fim) {
  time_t t = time(NULL);
  ini -= regras[i].antes * 60; fim += regras[i].depois * 60;
  if (ini < t) ini = t;
  // Conta cheia: quem chegou primeiro fica. Se este canal guarda o que passa, o programa
  // vem do arquivo depois; senao volta a ser tentado enquanto nao comecar.
  if (dvrregra_choque(canal, ini, fim, NULL)) {
    if (guia_canal_arquivo_dias(canal) && dvr_guardar_arquivo(canal, nome, titulo, ini, fim)) { anotar(chave(&regras[i]), item, canal, ini); salvou = 1; }
    return;
  }
  if (dvr_agendar(canal, nome, titulo, ini, fim, 0)) {
    anotar(chave(&regras[i]), item, canal, ini); salvou = 1;
    printf("[dvr] regra %d agendou um programa\n", i); fflush(stdout);
  }
}
static void serie(int i) {
  const DvrRegra *r = &regras[i]; static EpgProg p[400]; time_t t = time(NULL); unsigned c = chave(r);
  const char *id, *nome = r->alvo; int n = guia_programa_faixa(r->alvo, t, t + 7 * 86400, p, 400);
  for (int k = 0; guia_canal_campos(k, &id, &nome, NULL, NULL, NULL); k++) if (!strcmp(id, r->alvo)) break;
  for (int k = 0; k < n; k++) {
    unsigned item;
    if (!p[k].titulo || !mesmo(p[k].titulo, r->titulo)) continue;
    item = r->todas ? (unsigned)p[k].ini | 1u : dvrregra_episodio(p[k].titulo, p[k].desc, p[k].ini);
    if (!jaFez(c, item)) agendar(i, item, r->alvo, nome && nome[0] ? nome : r->alvo, p[k].titulo, p[k].ini, p[k].fim);
  }
}
static int daRegra(const DvrRegra *r, const EspEvento *e) {
  char m[32] = "", l[80] = "", t[80] = "";
  if (!e || e->nParticipantes != 2 || e->estado > 1) return 0;
  sscanf(r->alvo, "%31[^|]|%79[^|]|%79[^|]", m, l, t);
  if (strcmp(m, e->modalidade)) return 0;
  if (r->tipo == DVRR_LIGA) return !strcmp(l, e->ligaId);
  // No futebol o numero do time e o mesmo em todo campeonato; fora dele, so na liga.
  return (!strcmp(m, "soccer") || !strcmp(l, e->ligaId)) && (!strcmp(t, e->participantes[0].id) || !strcmp(t, e->participantes[1].id));
}
static const EspEvento *evento(int k) {       // seguidos e o que a agenda ja carregou
  int n = esportes_favoritos_n();
  if (k < n) return esportes_favoritos_evento(k);
  k -= n;
  if (k < (n = esportes_eventos_n())) return esportes_evento(k);
  k -= n;
  for (int i = 0; i < esportes_catalogo_n(); i++) { n = esportes_catalogo_eventos_n(i); if (k < n) return esportes_catalogo_evento(i, k); k -= n; }
  return NULL;
}
// Uma fatia: um jogo por vez, 200 canais por quadro. 1 = acabou a regra.
static int jogos(int i) {
  const DvrRegra *r = &regras[i]; time_t t = time(NULL); unsigned c = chave(r);
  for (;; cursorEv++, cursorCanal = 0) {
    const EspEvento *e = evento(cursorEv); GuiaListaCanal ch; EpgProg p[12]; unsigned item; time_t fim;
    if (!e) return 1;
    item = somar(2166136261u, e->id) | 1u;
    // A grade cobre uns dois dias: antes disso o jogo fica para depois.
    if (!daRegra(r, e) || e->inicio <= 0 || e->inicio > t + 3 * 86400 || t > e->inicio + 5400 || jaFez(c, item)) continue;
    fim = e->fim > e->inicio ? e->fim : e->inicio + (!strcmp(e->modalidade, "soccer") ? 8100 : 10800);
    for (int k = 0; k < 200; k++, cursorCanal++) {
      int n;
      if (!guia_lista_canal(cursorCanal, &ch)) { cursorEv++; cursorCanal = 0; return 0; }
      if (ch.bloqueado) continue;
      n = guia_programa_faixa(ch.id, e->inicio - 1800, e->inicio + 3600, p, 12);
      for (int q = 0; q < n; q++) if (p[q].titulo && esportes_corresponde(e, p[q].titulo, p[q].ini, p[q].fim)) {
        agendar(i, item, ch.id, ch.nome, e->nome, e->inicio, fim); cursorEv++; cursorCanal = 0; return 0;
      }
    }
    return 0;
  }
}
void dvrregra_passo(Uint32 agora) {
  if (!dvr_suportado(NULL, 0) || !dvrregra_n()) return;
  if (!guia_lista_revisao()) {                // sem abrir o Guia nesta sessao: a lista vem do cache
    static int pediu;
    if (!pediu && agora > 60000u) { pediu = 1; guia_carregar(); }
    return;
  }
  // Grade, agenda ou lista nova: confere ja, no maximo uma vez a cada 15 s.
  { static unsigned e, l, g; static Uint32 em;
    if (!vez && (e != epg_revisao() || g != esportes_revisao() || l != guia_lista_revisao()) && (Uint32)(agora - em) > 15000u) {
      e = epg_revisao(); g = esportes_revisao(); l = guia_lista_revisao(); em = agora; proxima = 0; } }
  if (!vez && proxima && (Sint32)(agora - proxima) < 0) return;
  if (vez >= nRegras) {                       // fim da volta: grava uma vez so, e descansa
    if (salvou) { salvou = 0; gravar(); }
    for (int i = 0; i < nRegras; i++) guardarSo(i);
    vez = 0; proxima = agora + 300000u; return;
  }
  if (regras[vez].tipo == DVRR_SERIE) { serie(vez++); cursorEv = cursorCanal = 0; }
  else if (jogos(vez)) { vez++; cursorEv = cursorCanal = 0; }
}
int dvrregra_salvar(const DvrRegra *r) {
  DvrRegra n = *r; int i; DvrRegra ant;
  limpar(n.alvo); limpar(n.titulo); limpar(n.logo);
  if (n.tipo == DVRR_SERIE) { char b[160]; dvrregra_titulo_base(n.titulo, b, sizeof b); snprintf(n.titulo, sizeof n.titulo, "%s", b); }
  if (!n.alvo[0] || !n.titulo[0]) return 0;
  i = dvrregra_achar(n.tipo, n.alvo, n.titulo);
  if (i < 0 && nRegras == DVRR_MAX) return 0;
  if (i < 0) { i = nRegras++; memset(&ant, 0, sizeof ant); } else ant = regras[i];
  regras[i] = n;
  if (!gravar()) { if (ant.alvo[0]) regras[i] = ant; else nRegras--; return 0; }
  vez = 0; cursorEv = cursorCanal = 0; proxima = 0;
  return 1;
}
int dvrregra_remover(int i) {
  const DvrRegra *r = dvrregra_item(i); DvrAgendamento a[64]; int n; unsigned c; DvrRegra ant;
  if (!r) return 0;
  ant = *r; c = chave(r); n = dvr_listar_agendados(a, 64);
  memmove(regras + i, regras + i + 1, sizeof *regras * (size_t)(nRegras - 1 - i)); nRegras--;
  if (!gravar()) { memmove(regras + i + 1, regras + i, sizeof *regras * (size_t)(nRegras - i)); regras[i] = ant; nRegras++; return 0; }
  for (int j = 0; j < n && j < 64; j++) if (a[j].estado == DVR_AG_PENDENTE && eDela(c, a[j].canalId, a[j].ini)) dvr_cancelar(a[j].canalId, a[j].ini);
  vez = 0; cursorEv = cursorCanal = 0;
  return 1;
}
int dvrregra_prever_serie(const char *canal, const char *titulo, int todas, DvrRegraVez *out, int max) {
  static EpgProg p[400]; static unsigned visto[400]; time_t t = time(NULL); int n = guia_programa_faixa(canal, t, t + 7 * 86400, p, 400), k = 0;
  for (int i = 0; i < n; i++) {
    unsigned item; int rep = 0;
    if (!p[i].titulo || !mesmo(p[i].titulo, titulo)) continue;
    item = todas ? (unsigned)p[i].ini | 1u : dvrregra_episodio(p[i].titulo, p[i].desc, p[i].ini);
    for (int j = 0; j < k && !rep; j++) rep = visto[j] == item;
    if (rep) continue;
    visto[k] = item;
    if (out && k < max) { memset(&out[k], 0, sizeof out[k]); out[k].ini = p[i].ini; out[k].fim = p[i].fim; snprintf(out[k].titulo, sizeof out[k].titulo, "%s", p[i].titulo); }
    k++;
  }
  return k;
}
