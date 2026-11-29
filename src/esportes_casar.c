// Ver esportes_casar.h.
#include "esportes_casar.h"
#include "esportes_canal.h"
#include "esportes.h"
#include "buscanorm.h"
#include "guia.h"
#include "guiav5ui.h"
#include "epg.h"
#include "xtepg.h"
#include "perfis.h"
#include "dados.h"
#include <SDL2/SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int prefPerfil = -1, desligado;
static void prefLer(void) {
  if (prefPerfil == perfis_ativo()) return;
  char arq[64], *t;
  prefPerfil = perfis_ativo(); desligado = 0;
  snprintf(arq, sizeof arq, "esportes-casar-p%d.txt", prefPerfil);
  if ((t = dados_ler(arq))) { desligado = t[0] == '0'; free(t); }
}
int espcasar_ligado(void) { prefLer(); return !desligado; }
int espcasar_definir(int ligado) {
  char arq[64];
  prefLer();
  snprintf(arq, sizeof arq, "esportes-casar-p%d.txt", prefPerfil);
  if (!dados_gravar(arq, ligado ? "1\n" : "0\n")) return 0;
  desligado = !ligado;
  return 1;
}

#define ESPCASAR_MAX_PREFS 128
typedef struct {
  char chave[128], norm[128], id[128], nome[160];
} CanalPref;
static CanalPref canalPrefs[ESPCASAR_MAX_PREFS];
static int       nCanalPrefs, canalPrefPerfil = -1;
static unsigned  canalPrefRev;

static void limparCampo(const char *src, char *dst, size_t cap) {
  size_t w = 0;
  if (!dst || !cap) return;
  for (const char *s = src ? src : ""; *s && w + 1 < cap; s++) {
    unsigned char c = (unsigned char)*s;
    dst[w++] = (c == '\t' || c == '\r' || c == '\n') ? ' ' : (char)c;
  }
  dst[w] = 0;
}

static void chaveNorm(const char *kind, const char *mod, const char *val, char *out, size_t cap) {
  char mn[48], vn[160], vnClean[128]; size_t w = 0; int sp = 1;
  out[0] = 0;
  if (!val || !val[0]) return;
  busca_normalizar(mod ? mod : "", mn, sizeof mn);
  busca_normalizar(val, vn, sizeof vn);
  for (const char *s = vn; *s && w + 1 < sizeof vnClean; s++) {
    if (*s == '\t' || *s == '\r' || *s == '\n' || *s == ' ') {
      if (!sp && w + 1 < sizeof vnClean) vnClean[w++] = ' ';
      sp = 1;
    } else {
      vnClean[w++] = *s;
      sp = 0;
    }
  }
  while (w > 0 && vnClean[w - 1] == ' ') w--;
  vnClean[w] = 0;
  if (!vnClean[0]) return;
  snprintf(out, cap, "%s|%s|%s", kind, mn, vnClean);
}

static void canalPrefLer(void) {
  int p = perfis_ativo();
  char arq[64], *txt;
  if (canalPrefPerfil == p) return;
  canalPrefPerfil = p;
  nCanalPrefs = 0;
  snprintf(arq, sizeof arq, "esportes-canal-pref-p%d.txt", p);
  txt = dados_ler(arq);
  if (!txt) return;
  for (char *lin = txt; lin && *lin && nCanalPrefs < ESPCASAR_MAX_PREFS; ) {
    char *fim = strchr(lin, '\n');
    if (fim) *fim++ = 0;
    size_t len = strlen(lin);
    while (len > 0 && lin[len - 1] == '\r') lin[--len] = 0;
    char *t1 = strchr(lin, '\t');
    char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    if (t1 && t2 && t3) {
      *t1++ = 0; *t2++ = 0; *t3++ = 0;
      if (lin[0] && t1[0]) {
        CanalPref *e = &canalPrefs[nCanalPrefs++];
        snprintf(e->chave, sizeof e->chave, "%s", lin);
        snprintf(e->norm, sizeof e->norm, "%s", t1);
        snprintf(e->id, sizeof e->id, "%s", t2);
        snprintf(e->nome, sizeof e->nome, "%s", t3);
      }
    }
    lin = fim;
  }
  free(txt);
}

static int canalPrefGravar(void) {
  char arq[64], buf[ESPCASAR_MAX_PREFS * 560]; size_t off = 0;
  snprintf(arq, sizeof arq, "esportes-canal-pref-p%d.txt", canalPrefPerfil);
  buf[0] = 0;
  for (int i = 0; i < nCanalPrefs; i++) {
    int n = snprintf(buf + off, sizeof buf - off, "%s\t%s\t%s\t%s\n",
                     canalPrefs[i].chave, canalPrefs[i].norm,
                     canalPrefs[i].id, canalPrefs[i].nome);
    if (n <= 0 || (size_t)n >= sizeof buf - off) break;
    off += (size_t)n;
  }
  if (!dados_gravar(arq, buf)) return 0;
  canalPrefRev++;
  return 1;
}

static void prefDefinirChave(const char *chave, const char *norm, const char *id, const char *nome) {
  if (!chave || !chave[0]) return;
  for (int i = 0; i < nCanalPrefs; i++) {
    if (!strcmp(canalPrefs[i].chave, chave)) {
      memmove(canalPrefs + i, canalPrefs + i + 1, (size_t)(nCanalPrefs - i - 1) * sizeof *canalPrefs);
      nCanalPrefs--;
      break;
    }
  }
  if (!norm || !norm[0]) return;
  if (nCanalPrefs >= ESPCASAR_MAX_PREFS) nCanalPrefs = ESPCASAR_MAX_PREFS - 1;
  memmove(canalPrefs + 1, canalPrefs, (size_t)nCanalPrefs * sizeof *canalPrefs);
  memset(&canalPrefs[0], 0, sizeof canalPrefs[0]);
  snprintf(canalPrefs[0].chave, sizeof canalPrefs[0].chave, "%s", chave);
  snprintf(canalPrefs[0].norm, sizeof canalPrefs[0].norm, "%s", norm);
  limparCampo(id, canalPrefs[0].id, sizeof canalPrefs[0].id);
  limparCampo(nome, canalPrefs[0].nome, sizeof canalPrefs[0].nome);
  nCanalPrefs++;
}

static const CanalPref *prefBuscarChave(const char *chave) {
  if (!chave || !chave[0]) return NULL;
  for (int i = 0; i < nCanalPrefs; i++) if (!strcmp(canalPrefs[i].chave, chave)) return &canalPrefs[i];
  return NULL;
}

static const CanalPref *prefParaEvento(const EspEvento *ev) {
  char k[128]; const CanalPref *p;
  if (!ev) return NULL;
  canalPrefLer();
  for (int i = 0; i < ev->nParticipantes; i++) {
    chaveNorm("tid", ev->modalidade, ev->participantes[i].id, k, sizeof k);
    if ((p = prefBuscarChave(k))) return p;
    chaveNorm("tm", ev->modalidade, ev->participantes[i].nome, k, sizeof k);
    if ((p = prefBuscarChave(k))) return p;
  }
  chaveNorm("lid", ev->modalidade, ev->ligaId, k, sizeof k);
  if ((p = prefBuscarChave(k))) return p;
  chaveNorm("lg", ev->modalidade, ev->liga, k, sizeof k);
  if ((p = prefBuscarChave(k))) return p;
  return NULL;
}

int espcasar_preferir_canal(const EspEvento *ev, int participante,
                            const char *canalId, const char *canalNome) {
  char norm[128] = "", k[128]; int mudou = 0;
  if (!ev) return 0;
  canalPrefLer();
  if (canalNome && canalNome[0]) esportes_canal_normalizar(canalNome, norm, sizeof norm);
  if (participante >= 0) {
    if (participante >= ev->nParticipantes) return 0;
    if (ev->participantes[participante].id[0]) {
      chaveNorm("tid", ev->modalidade, ev->participantes[participante].id, k, sizeof k);
      prefDefinirChave(k, norm, canalId, canalNome);
      mudou = 1;
    }
    if (ev->participantes[participante].nome[0]) {
      chaveNorm("tm", ev->modalidade, ev->participantes[participante].nome, k, sizeof k);
      prefDefinirChave(k, norm, canalId, canalNome);
      mudou = 1;
    }
  } else {
    for (int i = 0; i < ev->nParticipantes; i++) {
      if (ev->participantes[i].id[0]) {
        chaveNorm("tid", ev->modalidade, ev->participantes[i].id, k, sizeof k);
        prefDefinirChave(k, norm, canalId, canalNome);
        mudou = 1;
      }
      if (ev->participantes[i].nome[0]) {
        chaveNorm("tm", ev->modalidade, ev->participantes[i].nome, k, sizeof k);
        prefDefinirChave(k, norm, canalId, canalNome);
        mudou = 1;
      }
    }
    if (ev->ligaId[0]) {
      chaveNorm("lid", ev->modalidade, ev->ligaId, k, sizeof k);
      prefDefinirChave(k, norm, canalId, canalNome);
      mudou = 1;
    }
    if (ev->liga[0]) {
      chaveNorm("lg", ev->modalidade, ev->liga, k, sizeof k);
      prefDefinirChave(k, norm, canalId, canalNome);
      mudou = 1;
    }
  }
  return mudou ? canalPrefGravar() : 0;
}

int espcasar_canal_preferido(const EspEvento *ev, char *norm, size_t nNorm,
                             char *id, size_t nId, char *nome, size_t nNome) {
  const CanalPref *p = prefParaEvento(ev);
  if (norm && nNorm) norm[0] = 0;
  if (id && nId) id[0] = 0;
  if (nome && nNome) nome[0] = 0;
  if (!p) return 0;
  if (norm && nNorm) snprintf(norm, nNorm, "%s", p->norm);
  if (id && nId) snprintf(id, nId, "%s", p->id);
  if (nome && nNome) snprintf(nome, nNome, "%s", p->nome);
  return 1;
}

static int prefNomeQualidade(const char *nome) {
  char low[160]; int q = 0;
  busca_normalizar(nome ? nome : "", low, sizeof low);
  if (strstr(low, "4k") || strstr(low, "uhd") || strstr(low, "fhd") || strstr(low, "1080")) q += 4;
  else if (strstr(low, "hd") || strstr(low, "720")) q += 2;
  else if (strstr(low, " sd")) q -= 1;
  return q;
}

int espcasar_resolver_canal_preferido(const EspEvento *ev,
                                      char *id, size_t nId,
                                      char *nome, size_t nNome,
                                      char *base, size_t nBase) {
  char savedNorm[128], savedId[128], savedNome[160];
  int melhor = -1;
  if (id && nId) id[0] = 0;
  if (nome && nNome) nome[0] = 0;
  if (base && nBase) base[0] = 0;
  if (!espcasar_canal_preferido(ev, savedNorm, sizeof savedNorm,
                                savedId, sizeof savedId, savedNome, sizeof savedNome)) return 0;
  const char *bestId = NULL, *bestNome = NULL, *bestBase = NULL;
  for (int i = 0; ; i++) {
    const char *cid = NULL, *cnome = NULL, *cgrupo = NULL, *cbase = NULL;
    if (!guia_canal_regra_campos(i, NULL, NULL, NULL, NULL, NULL)) break;
    if (!guia_canal_campos(i, &cid, &cnome, NULL, &cgrupo, &cbase) ||
        !guia_busca_elegivel(i) || !g5ui_channel_allowed(cid, cnome, cgrupo, cbase)) continue;
    int mesmoNome = savedNorm[0] && esportes_canal_mesmo(cnome, savedNorm);
    int mesmoId = savedId[0] && cid && !strcmp(cid, savedId);
    if (!mesmoNome && !(mesmoId && !savedNorm[0])) continue;
    int score = (mesmoNome ? 1000 : 0) + (mesmoId ? 20 : 0) + prefNomeQualidade(cnome);
    if (score > melhor && (!nId || strlen(cid ? cid : "") < nId)) {
      melhor = score;
      bestId = cid; bestNome = cnome; bestBase = cbase;
    }
  }
  if (melhor < 0 || !bestId || !bestId[0]) return 0;
  if (id && nId) snprintf(id, nId, "%s", bestId);
  if (nome && nNome) snprintf(nome, nNome, "%s", bestNome ? bestNome : "");
  if (base && nBase) snprintf(base, nBase, "%s", bestBase ? bestBase : "");
  return 1;
}

// Jogos na mesma hora: cada lembrete guarda o proprio canal, porque o cartao
// de um sai um segundo depois do outro e nao da tempo de varrer a lista de novo.
#define ESPCASAR_ALVOS 4
typedef struct {
  char      alvo[80];                // Lembrete.canal do jogo que se procura
  time_t    ini;
  EspEvento ev;
  // `v` = a varredura em curso; `f` = a ultima que chegou ao fim. Enquanto uma
  // nova nao termina, o cartao ainda pode usar o canal da anterior.
  struct { int nota; char id[128], nome[200], base[600]; } v, f;
} Alvo;
static Alvo      alvos[ESPCASAR_ALVOS];
static int       nAlvos, cursor;
static unsigned  revGuia, revEpg, revEsp, revPref;
static Uint32    fimVarredura;
static int       revistas;

static int esporte(const Lembrete *l) {
  return !strncmp(l->canal, "sport:", 6) || !strncmp(l->base, "sports|", 7);
}
static int mesmo(const EspEvento *e, const char *mod, const char *id, size_t nId) {
  // A chave "sport:" guarda so 40 letras do id: ai basta o comeco bater.
  return e && !strcmp(e->modalidade, mod) && !strncmp(e->id, id, nId) && (nId >= 40 || !e->id[nId]);
}
// O evento completo (siglas, emissoras) se a agenda ainda o tem; senao, o que
// o titulo do lembrete permite refazer.
static void montarEvento(const Lembrete *l, Alvo *a) {
#define ev a->ev
  char mod[32] = "", liga[80] = "", id[100] = "";
  if (!strncmp(l->base, "sports|", 7)) sscanf(l->base + 7, "%31[^|]|%79[^|]|%99[^|]", mod, liga, id);
  else sscanf(l->canal + 6, "%31[^:]:%79[^:]:%99[^\n]", mod, liga, id);
  size_t n = strlen(id);
  if (n) {
    for (int i = 0; i < esportes_jogos_seguidos_n(); i++) if (mesmo(esportes_jogo_seguido(i), mod, id, n)) { ev = *esportes_jogo_seguido(i); return; }
    for (int i = 0; i < esportes_favoritos_n(); i++) if (mesmo(esportes_favoritos_evento(i), mod, id, n)) { ev = *esportes_favoritos_evento(i); return; }
    for (int i = 0; i < esportes_eventos_n(); i++) if (mesmo(esportes_evento(i), mod, id, n)) { ev = *esportes_evento(i); return; }
    for (int i = 0; i < esportes_catalogo_n(); i++)
      for (int j = 0; j < esportes_catalogo_eventos_n(i); j++)
        if (mesmo(esportes_catalogo_evento(i, j), mod, id, n)) { ev = *esportes_catalogo_evento(i, j); return; }
  }
  esportes_canal_evento_do_titulo(l->titulo, mod, l->ini, l->fim, &ev);
  // Lembrete.nome e o nome da liga: sem ele a grade de um jogo feminino nao casa.
  snprintf(ev.liga, sizeof ev.liga, "%s", l->nome);
#undef ev
}
static void preparar(const Lembrete *l, Alvo *a) {
  montarEvento(l, a);
  // O horario do lembrete manda: e ele que a pessoa marcou.
  a->ev.inicio = l->ini; if (a->ev.fim <= a->ev.inicio) a->ev.fim = l->fim;
  if (a->ev.estado == 3) a->ev.estado = 0;
}

void espcasar_passo(time_t agora) {
  const Lembrete *ls[ESPCASAR_ALVOS]; int n = 0, novo = 0;
  if (!espcasar_ligado() || lembrete_perfil() != perfis_ativo()) { nAlvos = 0; return; }
  for (int i = 0; i < lembrete_n(); i++) {
    const Lembrete *c = lembrete_item(i); int at;
    if (c->avisado || !esporte(c) || agora < c->ini - ESPCASAR_ANTES_S || agora >= c->fim) continue;
    for (at = 0; at < n && ls[at]->ini <= c->ini; at++) {}
    if (at >= ESPCASAR_ALVOS) continue;
    if (n < ESPCASAR_ALVOS) n++;
    memmove(ls + at + 1, ls + at, (size_t)(n - at - 1) * sizeof *ls);
    ls[at] = c;
  }
  if (!n) { nAlvos = 0; return; }
  // Quem ja estava sendo procurado leva junto o que achou.
  { static Alvo antes[ESPCASAR_ALVOS]; int nAntes = nAlvos;
    memcpy(antes, alvos, sizeof antes);
    for (int k = 0; k < n; k++) {
      int j;
      for (j = 0; j < nAntes; j++) if (!strcmp(antes[j].alvo, ls[k]->canal) && antes[j].ini == ls[k]->ini) break;
      if (j < nAntes) { alvos[k] = antes[j]; continue; }
      memset(&alvos[k], 0, sizeof alvos[k]);
      snprintf(alvos[k].alvo, sizeof alvos[k].alvo, "%s", ls[k]->canal); alvos[k].ini = ls[k]->ini;
      preparar(ls[k], &alvos[k]);
      novo = 1;
      printf("[esporte-canal] procurando canal: %s\n", ls[k]->titulo); fflush(stdout);
    }
    nAlvos = n; }
  if (novo) {
    cursor = revistas = 0;
    revGuia = guia_busca_revisao(); revEpg = epg_revisao(); revEsp = esportes_revisao(); revPref = canalPrefRev;
    guia_carregar(); epg_iniciar();
  }
  epg_passo(); xtepg_passo();
  // A agenda mudou (emissora nova, por exemplo): refaz os eventos.
  if (revEsp != esportes_revisao()) {
    revEsp = esportes_revisao();
    for (int k = 0; k < nAlvos; k++) { preparar(ls[k], &alvos[k]); alvos[k].v.nota = 0; alvos[k].v.id[0] = 0; }
    cursor = 0; fimVarredura = 0;
  }
  if (revGuia != guia_busca_revisao() || revEpg != epg_revisao() || revPref != canalPrefRev) {
    revGuia = guia_busca_revisao(); revEpg = epg_revisao(); revPref = canalPrefRev; cursor = 0; fimVarredura = 0;
    for (int k = 0; k < nAlvos; k++) { alvos[k].v.nota = 0; alvos[k].v.id[0] = 0; }
  }
  char prefs[ESPCASAR_ALVOS][128];
  for (int k = 0; k < nAlvos; k++) {
    prefs[k][0] = 0;
    espcasar_canal_preferido(&alvos[k].ev, prefs[k], sizeof prefs[k], NULL, 0, NULL, 0);
  }
  Uint32 t0 = SDL_GetTicks();
  for (int lote = 0; lote < 8 && SDL_GetTicks() - t0 < 2; lote++) {
    const char *id, *nome, *grupo, *base;
    if (!guia_canal_regra_campos(cursor, NULL, NULL, NULL, NULL, NULL)) {
      // Fim da lista. A grade curta do Xtream chega sem mudar revisao nenhuma:
      // olha de novo umas poucas vezes, guardando o melhor ja achado. Poucas
      // porque cada passada pede a grade curta de quem saiu do cache (192).
      // Lista ainda carregando nao e fim: o canal ja achado segue valendo.
      if (guia_busca_carregando()) break;
      if (!fimVarredura) {
        fimVarredura = t0 ? t0 : 1;
        for (int k = 0; k < nAlvos; k++) alvos[k].f = alvos[k].v;
      } else if (cursor && revistas < ESPCASAR_REVER_MAX && t0 - fimVarredura >= ESPCASAR_REVER_MS) {
        cursor = 0; fimVarredura = 0; revistas++;
      }
      break;
    }
    fimVarredura = 0;
    int i = cursor++;
    if (!guia_canal_campos(i, &id, &nome, NULL, &grupo, &base) || !guia_busca_elegivel(i) ||
        !g5ui_channel_allowed(id, nome, grupo, base)) continue;
    for (int k = 0; k < nAlvos; k++) {
      Alvo *a = &alvos[k];
      EpgProg ps[16]; int confirma = 0;
      time_t ate = a->ev.fim > a->ev.inicio ? a->ev.fim : a->ev.inicio + 6 * 3600;
      int np = guia_busca_programas(i, a->ev.inicio - 3 * 3600, ate, 0, ps, 16);
      for (int p = 0; p < np; p++) if (esportes_corresponde(&a->ev, ps[p].titulo, ps[p].ini, ps[p].fim)) confirma = 1;
      int v = prefs[k][0]
        ? esportes_canal_nota_pref(&a->ev, nome, confirma, prefs[k])
        : esportes_canal_nota(&a->ev, nome, confirma);
      if (v > a->v.nota) {
        a->v.nota = v;
        snprintf(a->v.id, sizeof a->v.id, "%s", id); snprintf(a->v.nome, sizeof a->v.nome, "%s", nome);
        snprintf(a->v.base, sizeof a->v.base, "%s", base ? base : "");
      }
    }
  }
}

int espcasar_canal(const Lembrete *l, char *id, size_t nId, char *nome, size_t nNome,
                   char *base, size_t nBase) {
  const Alvo *a = NULL;
  if (!l || !espcasar_ligado()) return 0;
  for (int k = 0; k < nAlvos; k++) if (!strcmp(alvos[k].alvo, l->canal) && alvos[k].ini == l->ini) a = &alvos[k];
  if (!a) return 0;
  int f = a->f.nota > a->v.nota;
  int nota = f ? a->f.nota : a->v.nota;
  const char *aId = f ? a->f.id : a->v.id, *aNome = f ? a->f.nome : a->v.nome, *aBase = f ? a->f.base : a->v.base;
  if (nota < ESP_CANAL_CERTO || !aId[0] || strlen(aId) >= nId) return 0;
  snprintf(id, nId, "%s", aId); snprintf(nome, nNome, "%s", aNome); snprintf(base, nBase, "%s", aBase);
  printf("[esporte-canal] %s -> %s (nota %d)\n", l->titulo, aNome, nota); fflush(stdout);
  return 1;
}
