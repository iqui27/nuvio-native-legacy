// DIARIO VISUAL ("Revista do Mes") — Onda 1 do Bloco 09 (diarioui.h).
#include "diarioui.h"
#include "diario.h"
#include "diarionuvem.h"
#include "dormiu.h"
#include "ajustes.h"
#include "anim.h"
#include "corviva.h"
#include "focoprof.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "menu.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "simkl.h"
#include "tex_cache.h"
#include "text.h"
#include "trakt.h"
#include "perfisessao.h"
#include "modal21.h"
#include "modal21_topo.h"
#define NV_TXT_TELA
#include "tela21.h"

extern void reacao_nota_sincronizar(const char *imdb, int nota) NV_PERFIL_OPCIONAL;

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef DIARIO_ORIG_SIMKL
#define DIARIO_ORIG_SIMKL 's'
#endif

#ifdef NV_DIARIOUI_SEM_NUVEM_H
typedef struct {
  int disponivel, ligado, sincronizando, pendentes, erro;
  long long ultimaSync, revisao;
} DiarioNuvemStatus;
void diarionuvem_status(DiarioNuvemStatus *s);
void diarionuvem_sincronizar_agora(void);
#endif

#ifdef NV_DIARIOUI_TEST
long long diarioui_relogio_teste;
#endif

// ------------------------------------------------------------------ constantes

enum {
  DF_TUDO = 0,
  DF_FILMES,
  DF_SERIES,
  DF_COM_NOTA,
  DF_SONO,
  DF_JUNTOS,
  DF_N
};

enum {
  Z_CAB = 0,
  Z_FILTROS,
  Z_ACOES,
  Z_MURAL,
  Z_PAG
};

enum {
  CAB_PERFIL = 0,
  CAB_MES_ANT,
  CAB_MES_PROX,
  CAB_COFRE,
  CAB_N
};

enum {
  FOLHA_NADA = 0,
  FOLHA_NOTA,
  FOLHA_ACOES,
  FOLHA_SYNC
};

enum {
  ACT_DATA = 0,
  ACT_RETOMAR,
  ACT_NAO_DORMI,
  ACT_APAGAR,
  ACT_FECHAR,
  ACT_MAX
};

#define MURAL_COLS   4
#define MURAL_ROWS   2
#define MURAL_PAG    (MURAL_COLS * MURAL_ROWS)
#define TAG_COLS     4
#define TAG_LIMITE   3

static const char *const FILTRO_ROT[DF_N] = {
  "Tudo", "Filmes", "Séries", "Com nota", "Sono", "Juntos"
};

static const char *const MESES[12] = {
  "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
  "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
};

static const char *const TAG_ROT[DIARIO_TAG_N] = {
  "Visual", "Trilha sonora", "Atuações", "Roteiro",
  "Final", "Ritmo lento", "Chorei", "Ri muito",
  "Assustador", "Quero rever", "Superestimado", "Subestimado"
};

// ------------------------------------------------------------------ estado

typedef struct {
  int aberto, querSair, pediuRelogio;
  int pediuTitulo, pediuRetomar, pediuSync;
  char titId[DIARIO_ID_MAX];
  char titTipo;
  char retId[DIARIO_ID_MAX];
  int retT, retE, retSeg, retDur;

  int ano, mes;
  int anoAtual, mesAtual;
  int filtro;
  int pagina;
  int muralSel;
  int zona, focoIdx;

  int folha;
  DiarioEntrada folhaEnt;
  int notaLinha, notaCol;
  int acaoLinha, acaoCol;
  int syncFoco;

  DiarioEntrada *itens;
  int nItens, capItens;
  int nFiltro[DF_N];

  unsigned ultGeracao, ultDono;
  int ultPerfil;

  float entrada, folhaAnim;
  float ambR, ambG, ambB;
  float segSel, segFoco;
  float focoCab[CAB_N];
  float focoAcao[3];
  float focoMural[MURAL_PAG];
  float focoPag[2];
  float focoEmpty;
  float tempo;
} Estado;

static Estado S;

typedef struct {
  int ids[ACT_MAX];
  int n;
} ListaAcoes;

typedef struct {
  float cx, cw, topY, botY;
  float hdrY, filterY, bodyY, bodyH;
  float leftX, leftW, rightX, rightW;
  float pw, ph, gapX, gapY, gridX, gridY;
  float pagY;
} Geo;

// ------------------------------------------------------------------ puro

static long long agoraParede(void) {
#ifdef NV_DIARIOUI_TEST
  if (diarioui_relogio_teste) return diarioui_relogio_teste;
#endif
  return (long long)time(NULL);
}

static void dataDeEpoch(long long q, int *ano, int *mes, int *dia) {
  time_t t = (time_t)q;
  struct tm m;
  memset(&m, 0, sizeof m);
  localtime_r(&t, &m);
  if (ano) *ano = m.tm_year + 1900;
  if (mes) *mes = m.tm_mon + 1;
  if (dia) *dia = m.tm_mday;
}

static void janelaMes(int ano, int mes, long long *de, long long *ate) {
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  *de = (long long)mktime(&m);
  memset(&m, 0, sizeof m);
  m.tm_year = mes == 12 ? ano - 1900 + 1 : ano - 1900;
  m.tm_mon = mes == 12 ? 0 : mes;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  *ate = (long long)mktime(&m);
}

static int filtroCasa(const DiarioEntrada *e, int f) {
  if (!e) return 0;
  switch (f) {
    case DF_FILMES:   return e->tipo == DIARIO_FILME;
    case DF_SERIES:   return e->tipo == DIARIO_SERIE;
    case DF_COM_NOTA: return e->nota10 > 0;
    case DF_SONO:     return (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) != 0;
    case DF_JUNTOS:   return (e->flags & DIARIO_F_JUNTOS) != 0 || e->comPerfis != 0;
    default:          return 1;
  }
}

static int podeAvancarMes(int ano, int mes, int anoMax, int mesMax) {
  return ano < anoMax || (ano == anoMax && mes < mesMax);
}

static void mesAnterior(int *ano, int *mes) {
  if (*mes > 1) (*mes)--;
  else if (*ano > 1900) { (*ano)--; *mes = 12; }
}

static int mesProximo(int *ano, int *mes, int anoMax, int mesMax) {
  if (!podeAvancarMes(*ano, *mes, anoMax, mesMax)) return 0;
  if (*mes < 12) (*mes)++;
  else { (*ano)++; *mes = 1; }
  return 1;
}

static int paginasTotal(int n) {
  return n > 0 ? (n + MURAL_PAG - 1) / MURAL_PAG : 1;
}

static int itensNaPagina(int n, int pag) {
  int ini = pag * MURAL_PAG, resto;
  if (pag < 0 || ini >= n) return 0;
  resto = n - ini;
  return resto > MURAL_PAG ? MURAL_PAG : resto;
}

static int contarBits(unsigned mask, int bits) {
  int i, c = 0;
  for (i = 0; i < bits; i++) if (mask & (1u << i)) c++;
  return c;
}

static unsigned alternarTagComLimite(unsigned tags, int idx, int limite) {
  unsigned bit, mask = (1u << DIARIO_TAG_N) - 1u;
  tags &= mask;
  if (idx < 0 || idx >= DIARIO_TAG_N) return tags;
  bit = 1u << idx;
  if (tags & bit) return tags & ~bit;
  if (contarBits(tags, DIARIO_TAG_N) >= limite) return tags;
  return tags | bit;
}

static const char *origemRotulo(char origem) {
  switch (origem) {
    case DIARIO_ORIG_PLAYER:     return "Player";
    case DIARIO_ORIG_TRAKT:      return "Trakt";
    case DIARIO_ORIG_SIMKL:      return "Simkl";
    case DIARIO_ORIG_CONTA:      return "Conta";
    case DIARIO_ORIG_LETTERBOXD: return "Letterboxd";
    default:                     return "Manual";
  }
}

static const char *origemIcone(char origem) {
  switch (origem) {
    case DIARIO_ORIG_PLAYER:     return "aj_play";
    case DIARIO_ORIG_TRAKT:      return "aj_shield-check";
    case DIARIO_ORIG_SIMKL:      return "aj_shield-check";
    case DIARIO_ORIG_CONTA:      return "aj_cloud";
    case DIARIO_ORIG_LETTERBOXD: return "aj_book-open";
    default:                     return "aj_tag";
  }
}

static int mesmoRegistro(const DiarioEntrada *a, const DiarioEntrada *b) {
  return a && b && !strcmp(a->id, b->id) &&
         a->temporada == b->temporada && a->episodio == b->episodio &&
         a->quando == b->quando;
}

// ------------------------------------------------------------------ carga

typedef struct {
  int filtro;
  int cont[DF_N];
  DiarioEntrada *v;
  int n, cap, falha;
} ColetaCtx;

static int coletarVisita(const DiarioEntrada *e, void *ctx) {
  ColetaCtx *c = ctx;
  int f;
  for (f = 0; f < DF_N; f++) if (filtroCasa(e, f)) c->cont[f]++;
  if (!filtroCasa(e, c->filtro)) return 1;
  if (c->n == c->cap) {
    int ncap = c->cap ? c->cap * 2 : 32;
    DiarioEntrada *nv = realloc(c->v, sizeof(DiarioEntrada) * (size_t)ncap);
    if (!nv) { c->falha = 1; return 0; }
    c->v = nv;
    c->cap = ncap;
  }
  c->v[c->n++] = *e;
  return 1;
}

static void atualizarCalendarioHoje(void) {
  dataDeEpoch(agoraParede(), &S.anoAtual, &S.mesAtual, NULL);
  if (S.anoAtual < 1970) { S.anoAtual = 2026; S.mesAtual = 1; }
}

static void recarregar(int preservar) {
  DiarioEntrada alvo;
  int tinhaAlvo = preservar && S.itens && S.muralSel >= 0 && S.muralSel < S.nItens;
  DiarioFiltro f;
  ColetaCtx c;
  long long de = 0, ate = 0;
  int i, totPag;
  memset(&alvo, 0, sizeof alvo);
  if (tinhaAlvo) alvo = S.itens[S.muralSel];
  atualizarCalendarioHoje();
  if (S.ano <= 0 || S.mes < 1 || S.mes > 12) { S.ano = S.anoAtual; S.mes = S.mesAtual; }
  if (!podeAvancarMes(S.ano, S.mes, S.anoAtual, S.mesAtual) &&
      (S.ano > S.anoAtual || S.mes > S.mesAtual)) {
    S.ano = S.anoAtual; S.mes = S.mesAtual;
  }
  janelaMes(S.ano, S.mes, &de, &ate);
  memset(&f, 0, sizeof f);
  f.de = de;
  f.ate = ate;
  f.decrescente = 1;
  memset(&c, 0, sizeof c);
  c.filtro = S.filtro;
  c.v = S.itens;
  c.cap = S.capItens;
  diario_percorrer(0, &f, coletarVisita, &c);
  S.itens = c.v;
  S.capItens = c.cap;
  S.nItens = c.n;
  for (i = 0; i < DF_N; i++) S.nFiltro[i] = c.cont[i];
  S.ultGeracao = diario_geracao(0);
  S.ultDono = diario_dono_geracao();
  S.ultPerfil = perfis_ativo();

  if (S.nItens <= 0) {
    S.muralSel = 0;
    S.pagina = 0;
    if (S.zona == Z_ACOES || S.zona == Z_PAG) { S.zona = Z_MURAL; S.focoIdx = 0; }
    else if (S.zona == Z_MURAL) S.focoIdx = 0;
    return;
  }

  if (tinhaAlvo) {
    int achou = -1;
    for (i = 0; i < S.nItens; i++) if (mesmoRegistro(&S.itens[i], &alvo)) { achou = i; break; }
    if (achou >= 0) S.muralSel = achou;
  }
  if (S.muralSel < 0) S.muralSel = 0;
  if (S.muralSel >= S.nItens) S.muralSel = S.nItens - 1;
  totPag = paginasTotal(S.nItens);
  S.pagina = S.muralSel / MURAL_PAG;
  if (S.pagina >= totPag) S.pagina = totPag - 1;
  if (S.zona == Z_PAG && totPag <= 1) S.zona = Z_MURAL;
  if (S.zona == Z_MURAL) {
    int np = itensNaPagina(S.nItens, S.pagina);
    if (!(S.nItens <= 7 && S.focoIdx == 7)) {
      if (S.focoIdx >= np) S.focoIdx = np > 0 ? np - 1 : 0;
      S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
    }
  }
}

static const DiarioEntrada *entradaFoco(void) {
  if (!S.itens || S.nItens <= 0 || S.muralSel < 0 || S.muralSel >= S.nItens) return NULL;
  return &S.itens[S.muralSel];
}

static void nomeArteEntrada(const DiarioEntrada *e, char *titulo, size_t tamTit,
                            int *ano, char *poster, size_t tamPost) {
  if (titulo && tamTit) titulo[0] = 0;
  if (ano) *ano = 0;
  if (poster && tamPost) poster[0] = 0;
  if (!e) return;
  diario_nome(e->id, titulo, tamTit, ano, poster, tamPost);
  if (poster && tamPost && !poster[0] && !strncmp(e->id, "tt", 2))
    snprintf(poster, tamPost, "https://images.metahub.space/poster/medium/%s/img", e->id);
  if (titulo && tamTit && !titulo[0]) snprintf(titulo, tamTit, "%s", e->id);
}

static void corAlvoEntrada(const DiarioEntrada *e, float amb[3], float marca[3]) {
  if (e && e->cor != 0) {
    CorvivaTokens tok;
    float rgb[3] = {
      ((e->cor >> 16) & 0xffu) / 255.0f,
      ((e->cor >> 8) & 0xffu) / 255.0f,
      (e->cor & 0xffu) / 255.0f
    };
    corviva_tokens(rgb, &tok);
    amb[0] = rgb[0]; amb[1] = rgb[1]; amb[2] = rgb[2];
    marca[0] = tok.marca[0]; marca[1] = tok.marca[1]; marca[2] = tok.marca[2];
    return;
  }
  ajustes_acento(&amb[0], &amb[1], &amb[2]);
  ajustes_acento_marca(&marca[0], &marca[1], &marca[2]);
}

// ------------------------------------------------------------------ acoes

static void montarAcoesFolha(const DiarioEntrada *e, ListaAcoes *out) {
  out->n = 0;
  if (!e) return;
  out->ids[out->n++] = ACT_DATA;
  if (e->dormiuSeg > 0 && (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)))
    out->ids[out->n++] = ACT_RETOMAR;
  if (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL))
    out->ids[out->n++] = ACT_NAO_DORMI;
  out->ids[out->n++] = ACT_APAGAR;
  out->ids[out->n++] = ACT_FECHAR;
}

static void fecharFolha(void) {
  if (S.folha == FOLHA_NADA) return;
  S.folha = FOLHA_NADA;
  ponteiro_ocultar();
}

static int syncDisponivel(void) {
  DiarioNuvemStatus st;
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
  return st.disponivel && st.ligado && !st.sincronizando;
}

static void abrirFolha(int qual) {
  const DiarioEntrada *e = entradaFoco();
  if (qual != FOLHA_SYNC && !e) return;
  S.folha = qual;
  if (e) S.folhaEnt = *e;
  else memset(&S.folhaEnt, 0, sizeof S.folhaEnt);
  S.notaLinha = 0; S.notaCol = 0;
  S.acaoLinha = 0; S.acaoCol = 0;
  S.syncFoco = (qual == FOLHA_SYNC && !syncDisponivel()) ? 1 : 0;
  if (ajustes_animacoes_reduzidas_usuario()) S.folhaAnim = 1.0f;
  ponteiro_ocultar();
}

static void selecionarFiltro(int f) {
  if (f < 0 || f >= DF_N || S.filtro == f) return;
  S.filtro = f;
  S.pagina = 0;
  S.muralSel = 0;
  if (S.zona == Z_MURAL) S.focoIdx = 0;
  recarregar(0);
}

static void trocarMes(int delta) {
  int mudou = 0;
  if (delta < 0) {
    int a0 = S.ano, m0 = S.mes;
    mesAnterior(&S.ano, &S.mes);
    mudou = (a0 != S.ano || m0 != S.mes);
  } else if (delta > 0) {
    mudou = mesProximo(&S.ano, &S.mes, S.anoAtual, S.mesAtual);
  }
  if (!mudou) return;
  S.pagina = 0;
  S.muralSel = 0;
  if (S.zona == Z_MURAL) S.focoIdx = 0;
  recarregar(0);
  ponteiro_ocultar();
}

static void trocarPagina(int delta) {
  int tot = paginasTotal(S.nItens), np;
  int nova = S.pagina + delta;
  if (nova < 0) nova = 0;
  if (nova >= tot) nova = tot - 1;
  if (nova == S.pagina) return;
  S.pagina = nova;
  np = itensNaPagina(S.nItens, S.pagina);
  S.muralSel = S.pagina * MURAL_PAG;
  if (S.zona == Z_MURAL) {
    if (S.focoIdx >= np) S.focoIdx = np > 0 ? np - 1 : 0;
    S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
  }
  ponteiro_ocultar();
}

static void pedirDetalhes(const DiarioEntrada *e) {
  if (!e || !e->id[0]) return;
  snprintf(S.titId, sizeof S.titId, "%s", e->id);
  S.titTipo = e->tipo ? e->tipo : DIARIO_FILME;
  S.pediuTitulo = 1;
  ponteiro_ocultar();
}

static void pedirRetomar(const DiarioEntrada *e) {
  if (!e || !e->id[0] || e->dormiuSeg <= 0) return;
  snprintf(S.retId, sizeof S.retId, "%s", e->id);
  S.retT = e->temporada;
  S.retE = e->episodio;
  S.retSeg = e->dormiuSeg;
  S.retDur = e->durSeg;
  S.pediuRetomar = 1;
  fecharFolha();
}

static void sincronizarFolhaEntrada(void) {
  const DiarioEntrada *e = entradaFoco();
  if (e && !strcmp(e->id, S.folhaEnt.id) &&
      e->temporada == S.folhaEnt.temporada &&
      e->episodio == S.folhaEnt.episodio) {
    S.folhaEnt = *e;
  }
}

static void definirNotaEntrada(int nota10) {
  if (nota10 < 0) nota10 = 0;
  if (nota10 > 10) nota10 = 10;
  if (diario_definir_nota(0, S.folhaEnt.id, S.folhaEnt.temporada,
                          S.folhaEnt.episodio, S.folhaEnt.quando, nota10)) {
    char idNota[64];
    int ehEp = S.folhaEnt.tipo == DIARIO_SERIE && S.folhaEnt.episodio > 0;
    const char *midia = S.folhaEnt.tipo == DIARIO_FILME ? "movie" : "series";
    S.folhaEnt.nota10 = (unsigned char)nota10;
    if (nota10 == 0 && S.notaLinha == 0) S.notaCol = 0;
    if (!ehEp) {
      diario_avaliar(0, S.folhaEnt.id, S.folhaEnt.tipo, nota10);
    }
    if (ehEp) snprintf(idNota, sizeof idNota, "%s:%d:%d",
                       S.folhaEnt.id, S.folhaEnt.temporada, S.folhaEnt.episodio);
    else snprintf(idNota, sizeof idNota, "%s", S.folhaEnt.id);
    if (reacao_nota_sincronizar) reacao_nota_sincronizar(idNota, nota10);
    if (nota10 > 0) {
      if (trakt_ativo()) trakt_avaliar(idNota, midia, nota10);
      if (!ehEp && simkl_ativo()) simkl_avaliar(S.folhaEnt.id, midia, nota10);
    }
    recarregar(1);
    sincronizarFolhaEntrada();
  }
}

static void alternarCoracaoEntrada(void) {
  unsigned tem = (S.folhaEnt.flags & DIARIO_F_CORACAO) != 0;
  if (diario_definir_flags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                           S.folhaEnt.episodio, S.folhaEnt.quando,
                           tem ? 0u : DIARIO_F_CORACAO,
                           tem ? DIARIO_F_CORACAO : 0u)) {
    recarregar(1);
    sincronizarFolhaEntrada();
  }
}

static void alternarTagEntrada(int tagIdx) {
  unsigned novas = alternarTagComLimite(S.folhaEnt.tags, tagIdx, TAG_LIMITE);
  if (novas == (unsigned)S.folhaEnt.tags) return;
  if (diario_definir_tags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                          S.folhaEnt.episodio, S.folhaEnt.quando, novas)) {
    S.folhaEnt.tags = (unsigned short)novas;
    recarregar(1);
    sincronizarFolhaEntrada();
  }
}

static int podeMudarDataMais(const DiarioEntrada *e) {
  return e && e->quando > 0 && e->quando + 86400LL <= agoraParede();
}

static void mudarDataEntrada(int deltaDias) {
  long long novo = S.folhaEnt.quando + (long long)deltaDias * 86400LL;
  int aNovo, mNovo, i;
  if (deltaDias > 0 && !podeMudarDataMais(&S.folhaEnt)) return;
  if (novo <= 0) return;
  if (!diario_definir_data(0, S.folhaEnt.id, S.folhaEnt.temporada,
                           S.folhaEnt.episodio, S.folhaEnt.quando, novo)) return;
  S.folhaEnt.quando = novo;
  S.folhaEnt.flags &= (unsigned short)~DIARIO_F_DATA_APROX;
  dataDeEpoch(novo, &aNovo, &mNovo, NULL);
  if (aNovo > 0 && mNovo >= 1 && mNovo <= 12) { S.ano = aNovo; S.mes = mNovo; }
  recarregar(0);
  for (i = 0; i < S.nItens; i++) {
    if (mesmoRegistro(&S.itens[i], &S.folhaEnt)) {
      S.muralSel = i;
      S.pagina = i / MURAL_PAG;
      S.folhaEnt = S.itens[i];
      break;
    }
  }
}

static void limparSonoEntrada(void) {
  unsigned mask = DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL;
  if (!diario_definir_flags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                            S.folhaEnt.episodio, S.folhaEnt.quando, 0u, mask)) return;
  recarregar(1);
  if (S.filtro == DF_SONO) {
    fecharFolha();
    return;
  }
  sincronizarFolhaEntrada();
  {
    ListaAcoes la;
    montarAcoesFolha(&S.folhaEnt, &la);
    if (S.acaoLinha >= la.n) S.acaoLinha = la.n > 0 ? la.n - 1 : 0;
  }
}

static void apagarEntradaDiario(void) {
  if (!diario_apagar(0, S.folhaEnt.id, S.folhaEnt.temporada,
                     S.folhaEnt.episodio, S.folhaEnt.quando)) return;
  fecharFolha();
  recarregar(0);
  if (S.nItens > 0) {
    S.zona = Z_MURAL;
    S.focoIdx = S.muralSel % MURAL_PAG;
  } else {
    S.zona = Z_MURAL;
    S.focoIdx = 0;
  }
}

// ------------------------------------------------------------------ geometria

static void calcularGeo(Geo *g) {
  float colGap = 28.0f, muralH;
  memset(g, 0, sizeof *g);
  t21_inicio(&g->cx, &g->cw);
  g->topY = ANC(36.0f);
  g->botY = ANC(1026.0f);
  g->hdrY = g->topY;
  g->filterY = g->hdrY + 72.0f;
  g->bodyY = g->filterY + 68.0f;
  g->bodyH = fmaxf(320.0f, g->botY - g->bodyY);
  g->leftX = g->cx;
  g->leftW = floorf((g->cw - colGap) * 0.36f);
  g->rightX = g->leftX + g->leftW + colGap;
  g->rightW = g->cw - g->leftW - colGap;
  g->gapX = 20.0f;
  g->gapY = 20.0f;
  muralH = g->bodyH - 54.0f;
  g->pw = floorf(fminf((g->rightW - 3.0f * g->gapX) * 0.25f,
                       ((muralH - g->gapY) * 0.5f) * (2.0f / 3.0f)));
  if (g->pw < 96.0f) g->pw = 96.0f;
  g->ph = floorf(g->pw * 1.5f);
  g->gridX = g->rightX + (g->rightW - (4.0f * g->pw + 3.0f * g->gapX)) * 0.5f;
  g->gridY = g->bodyY + fmaxf(0.0f, (muralH - (2.0f * g->ph + g->gapY)) * 0.5f);
  g->pagY = g->gridY + 2.0f * g->ph + g->gapY + 14.0f;
}

static GfxRect rectMuralSlot(const Geo *g, int slot) {
  int col = slot % MURAL_COLS, lin = slot / MURAL_COLS;
  return (GfxRect){
    g->gridX + (float)col * (g->pw + g->gapX),
    g->gridY + (float)lin * (g->ph + g->gapY),
    g->pw, g->ph
  };
}

static void textoMesAno(int ano, int mes, char *dst, size_t tam) {
  const char *nome = (mes >= 1 && mes <= 12) ? i18n(MESES[mes - 1]) : "";
  idioma_mes_ano(ajustes_idioma(), nome, ano, dst, tam);
}

static void rotuloCofre(char *dst, size_t tam) {
  DiarioNuvemStatus st;
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
  if (!st.disponivel)
    snprintf(dst, tam, "%s · %s", i18n("Cofre"), i18n("Indisponível"));
  else if (!st.ligado)
    snprintf(dst, tam, "%s · %s", i18n("Cofre"), i18n("Desligado"));
  else if (st.erro)
    snprintf(dst, tam, "%s · %s", i18n("Cofre"), i18n("Erro"));
  else if (st.sincronizando)
    snprintf(dst, tam, "%s · %s", i18n("Cofre"), i18n("Sincronizando…"));
  else if (st.pendentes > 0)
    snprintf(dst, tam, "%s · %d", i18n("Cofre"), st.pendentes);
  else
    snprintf(dst, tam, "%s · %s", i18n("Cofre"), i18n("Em dia"));
}

static void rectsCabecalho(const Geo *g, GfxRect r[CAB_N], GfxRect *rTit, GfxRect *rMesBox) {
  float x = g->cx, cy = g->hdrY + 30.0f;
  char mesTxt[64], cofreTxt[80];
  float wPerf = plrui_botao_largura("Perfil", "pl_chevron-left");
  TxtLinha tit = txt_linha(TXT_TITULO3, "Diário", 243, 242, 239, 255);
  float wMes, wCof;
  r[CAB_PERFIL] = (GfxRect){ x, cy - 30.0f, wPerf, 60.0f };
  x += wPerf + 18.0f;
  if (rTit) *rTit = (GfxRect){ x, cy - (float)tit.h * 0.5f, (float)tit.w + 26.0f, (float)tit.h };
  x += (float)tit.w + 46.0f;

  textoMesAno(S.ano, S.mes, mesTxt, sizeof mesTxt);
  wMes = fmaxf(196.0f, (float)txt_largura(TXT_ILHA_SEG, mesTxt) + 32.0f);
  if (rMesBox) *rMesBox = (GfxRect){ x, cy - 28.0f, 44.0f + wMes + 44.0f, 56.0f };
  r[CAB_MES_ANT] = (GfxRect){ x + 4.0f, cy - 24.0f, 42.0f, 48.0f };
  r[CAB_MES_PROX] = (GfxRect){ x + 4.0f + 42.0f + wMes, cy - 24.0f, 42.0f, 48.0f };
  x += 4.0f + 42.0f + wMes + 42.0f + 22.0f;

  rotuloCofre(cofreTxt, sizeof cofreTxt);
  wCof = (float)txt_largura(TXT_G21B, cofreTxt) + 56.0f + 22.0f + 12.0f;
  {
    float px = 0, py = 0, pw = 0, ph = 0, sc = gfx_escala_tela_txt();
    float maxDir = g->cx + g->cw - 260.0f;
    if (menu_pilula_rect(&px, &py, &pw, &ph) && menu_pilula_alfa() > 0.01f)
      maxDir = fminf(maxDir, px / sc - 24.0f);
    if (x + wCof > maxDir) wCof = fmaxf(120.0f, maxDir - x);
  }
  r[CAB_COFRE] = (GfxRect){ x, cy - 30.0f, wCof, 60.0f };
}

static void rectsFiltros(const Geo *g, GfxRect r[DF_N], float *totW) {
  float x = g->cx + 5.0f, ih = 48.0f;
  int i;
  for (i = 0; i < DF_N; i++) {
    float w = (float)txt_largura(TXT_AJ_SEG, i18n(FILTRO_ROT[i])) + 44.0f;
    if (i > 0 && S.nFiltro[i] > 0) {
      char nb[16];
      snprintf(nb, sizeof nb, "%d", S.nFiltro[i]);
      w += 10.0f + (float)txt_largura(TXT_ILHA_NUM, nb);
    }
    r[i] = (GfxRect){ x, g->filterY + 5.0f, w, ih };
    x += w + 4.0f;
  }
  if (totW) *totW = x - g->cx + 1.0f;
}

static void rectsAcoesEditorial(const Geo *g, GfxRect r[3]) {
  static const char *const rots[3] = { "Nota e tags", "Ações", "Detalhes" };
  static const char *const icos[3] = { "aj_star", "aj_tag", "aj_play" };
  float pad = 26.0f, gap = 10.0f, bw[3], tot = 0.0f, x, y;
  int i;
  for (i = 0; i < 3; i++) {
    bw[i] = plrui_botao_largura(rots[i], icos[i]);
    tot += bw[i] + (i ? gap : 0.0f);
  }
  if (tot <= g->leftW - 2.0f * pad) {
    x = g->leftX + pad;
    y = g->bodyY + g->bodyH - pad - 60.0f;
    for (i = 0; i < 3; i++) { r[i] = (GfxRect){ x, y, bw[i], 60.0f }; x += bw[i] + gap; }
    return;
  }
  // 2 linhas em escalas de texto maiores: nunca corta rotulo.
  x = g->leftX + pad;
  y = g->bodyY + g->bodyH - pad - 130.0f;
  r[0] = (GfxRect){ x, y, bw[0], 60.0f };
  if (bw[0] + gap + bw[1] <= g->leftW - 2.0f * pad) {
    r[1] = (GfxRect){ x + bw[0] + gap, y, bw[1], 60.0f };
    r[2] = (GfxRect){ x, y + 70.0f, bw[2], 60.0f };
  } else {
    r[1] = (GfxRect){ x, y + 70.0f, bw[1], 60.0f };
    r[2] = (GfxRect){ x + bw[1] + gap, y + 70.0f, bw[2], 60.0f };
  }
}

static GfxRect rectFolha(float w, float h) {
  float mw = fminf(w, NV_TELA_W - 2.0f * T21_SHEET_MARGIN);
  float mh = fminf(h, NV_TELA_H - 2.0f * T21_SHEET_MARGIN);
  float a = anim_suave(S.folhaAnim);
  float s = anim_mistura(T21_SHEET_SCALE, 1.0f, a);
  float rw = mw * s, rh = mh * s;
  return (GfxRect){ (NV_TELA_W - rw) * 0.5f, (NV_TELA_H - rh) * 0.5f, rw, rh };
}

// ------------------------------------------------------------------ ponteiro

static void ptrFecharTela(int a, int b) { (void)a; (void)b; S.querSair = 1; ponteiro_ocultar(); }
static void ptrFecharFolha(int a, int b) { (void)a; (void)b; fecharFolha(); }
static void ptrFocarZona(int z, int idx) { S.zona = z; S.focoIdx = idx; }

static void ptrFocarMural(int z, int slot) {
  int np = itensNaPagina(S.nItens, S.pagina);
  (void)z;
  if (S.folha != FOLHA_NADA) return;
  S.zona = Z_MURAL;
  S.focoIdx = slot;
  if (slot >= 0 && slot < np) S.muralSel = S.pagina * MURAL_PAG + slot;
}

static void ptrAtivarCab(int z, int id) {
  (void)z;
  if (S.folha != FOLHA_NADA) return;
  S.zona = Z_CAB; S.focoIdx = id;
  if (id == CAB_PERFIL) ptrFecharTela(0, 0);
  else if (id == CAB_MES_ANT) trocarMes(-1);
  else if (id == CAB_MES_PROX) trocarMes(1);
  else if (id == CAB_COFRE) abrirFolha(FOLHA_SYNC);
}

static void ptrAtivarFiltro(int z, int f) {
  (void)z;
  if (S.folha != FOLHA_NADA) return;
  S.zona = Z_FILTROS; S.focoIdx = f;
  selecionarFiltro(f);
}

static void ptrAtivarAcao(int z, int i) {
  const DiarioEntrada *e = entradaFoco();
  (void)z;
  if (S.folha != FOLHA_NADA || !e) return;
  S.zona = Z_ACOES; S.focoIdx = i;
  if (i == 0) abrirFolha(FOLHA_NOTA);
  else if (i == 1) abrirFolha(FOLHA_ACOES);
  else if (i == 2) pedirDetalhes(e);
}

static void ptrAtivarMural(int z, int slot) {
  int np = itensNaPagina(S.nItens, S.pagina);
  (void)z;
  if (S.folha != FOLHA_NADA) return;
  if (S.nItens == 0) {
    ponteiro_ocultar();
    if (S.filtro != DF_TUDO) selecionarFiltro(DF_TUDO);
    else trocarMes(-1);
    return;
  }
  if (S.nItens <= 7 && slot == 7) { ponteiro_ocultar(); trocarMes(-1); return; }
  if (slot >= 0 && slot < np) {
    S.muralSel = S.pagina * MURAL_PAG + slot;
    S.zona = Z_ACOES;
    S.focoIdx = 0;
  }
}

static void ptrAtivarPag(int z, int dir) {
  (void)z;
  if (S.folha != FOLHA_NADA) return;
  S.zona = Z_PAG; S.focoIdx = dir ? 1 : 0;
  trocarPagina(dir ? 1 : -1);
}

static void ptrNotaEstrela(int nota, int b) { (void)b; S.notaLinha = 0; S.notaCol = 0; definirNotaEntrada(nota); }
static void ptrNotaFocarEstrela(int nota, int b) { (void)nota; (void)b; S.notaLinha = 0; S.notaCol = 0; }
static void ptrNotaLimpar(int a, int b) { (void)a; (void)b; S.notaLinha = 0; S.notaCol = 0; definirNotaEntrada(0); }
static void ptrNotaCoracao(int a, int b) { (void)a; (void)b; S.notaLinha = 1; S.notaCol = 0; alternarCoracaoEntrada(); }
static void ptrNotaTag(int idx, int b) { (void)b; S.notaLinha = 2 + idx / TAG_COLS; S.notaCol = idx % TAG_COLS; alternarTagEntrada(idx); }
static void ptrNotaFocarTag(int idx, int b) { (void)b; S.notaLinha = 2 + idx / TAG_COLS; S.notaCol = idx % TAG_COLS; }
static void ptrNotaFocar(int lin, int col) { S.notaLinha = lin; S.notaCol = col; }

static void ptrAcaoFocar(int act, int sub) {
  ListaAcoes la;
  int i;
  montarAcoesFolha(&S.folhaEnt, &la);
  for (i = 0; i < la.n; i++) {
    if (la.ids[i] == act) {
      S.acaoLinha = i;
      S.acaoCol = (act == ACT_DATA && sub > 0) ? 1 : 0;
      return;
    }
  }
}
static void ptrAcaoExec(int act, int sub) {
  if (act == ACT_DATA) mudarDataEntrada(sub < 0 ? -1 : 1);
  else if (act == ACT_RETOMAR) pedirRetomar(&S.folhaEnt);
  else if (act == ACT_NAO_DORMI) limparSonoEntrada();
  else if (act == ACT_APAGAR) apagarEntradaDiario();
  else if (act == ACT_FECHAR) fecharFolha();
}

static void ptrSyncFocar(int id, int b) {
  (void)b;
  if (id == 0 && !syncDisponivel()) { S.syncFoco = 1; return; }
  S.syncFoco = id;
}
static void ptrSyncAtivar(int id, int b) {
  (void)b;
  if (id == 0 && !syncDisponivel()) { S.syncFoco = 1; return; }
  S.syncFoco = id;
  if (id == 0) { diarionuvem_sincronizar_agora(); S.pediuSync = 1; }
  else fecharFolha();
}

// ------------------------------------------------------------------ entrada

static int ehVoltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
         k == SDLK_DELETE || e->key.keysym.scancode == (SDL_Scancode)NV_SCANCODE_BACK;
}

static int ehOk(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

static void eventoFolhaNota(SDL_Keycode k, int ok) {
  if (k == SDLK_UP && S.notaLinha > 0) {
    S.notaLinha--;
    if (S.notaLinha == 0 && S.notaCol > 1) S.notaCol = 0;
    if (S.notaLinha == 0 && S.folhaEnt.nota10 == 0) S.notaCol = 0;
    if (S.notaLinha == 1) S.notaCol = 0;
  } else if (k == SDLK_DOWN && S.notaLinha < 5) {
    S.notaLinha++;
    if (S.notaLinha == 1 || S.notaLinha == 5) S.notaCol = 0;
    else if (S.notaCol >= TAG_COLS) S.notaCol = TAG_COLS - 1;
  } else if (k == SDLK_LEFT) {
    if (S.notaLinha == 0) {
      if (S.notaCol == 1) S.notaCol = 0;
      else if (S.folhaEnt.nota10 > 0) definirNotaEntrada((int)S.folhaEnt.nota10 - 1);
    } else if (S.notaLinha >= 2 && S.notaLinha <= 4 && S.notaCol > 0) {
      S.notaCol--;
    }
  } else if (k == SDLK_RIGHT) {
    if (S.notaLinha == 0 && S.notaCol == 0) {
      if (S.folhaEnt.nota10 < 10) definirNotaEntrada((int)S.folhaEnt.nota10 + 1);
      else if (S.folhaEnt.nota10 > 0) S.notaCol = 1;
    } else if (S.notaLinha >= 2 && S.notaLinha <= 4 && S.notaCol + 1 < TAG_COLS) {
      S.notaCol++;
    }
  } else if (ok) {
    if (S.notaLinha == 0) {
      if (S.notaCol == 1) definirNotaEntrada(0);
      else S.notaLinha = 1;
    } else if (S.notaLinha == 1) alternarCoracaoEntrada();
    else if (S.notaLinha >= 2 && S.notaLinha <= 4)
      alternarTagEntrada((S.notaLinha - 2) * TAG_COLS + S.notaCol);
    else fecharFolha();
  }
}

static void eventoFolhaAcoes(SDL_Keycode k, int ok) {
  ListaAcoes la;
  montarAcoesFolha(&S.folhaEnt, &la);
  if (la.n <= 0) { fecharFolha(); return; }
  if (S.acaoLinha >= la.n) S.acaoLinha = la.n - 1;
  if (k == SDLK_UP && S.acaoLinha > 0) { S.acaoLinha--; S.acaoCol = 0; }
  else if (k == SDLK_DOWN && S.acaoLinha + 1 < la.n) { S.acaoLinha++; S.acaoCol = 0; }
  else if (k == SDLK_LEFT && la.ids[S.acaoLinha] == ACT_DATA) S.acaoCol = 0;
  else if (k == SDLK_RIGHT && la.ids[S.acaoLinha] == ACT_DATA) {
    if (podeMudarDataMais(&S.folhaEnt)) S.acaoCol = 1;
  } else if (ok) {
    int id = la.ids[S.acaoLinha];
    if (id == ACT_DATA) ptrAcaoExec(ACT_DATA, S.acaoCol == 0 ? -1 : 1);
    else ptrAcaoExec(id, 0);
  }
}

static void eventoFolhaSync(SDL_Keycode k, int ok) {
  int disp = syncDisponivel();
  if (!disp && S.syncFoco == 0) S.syncFoco = 1;
  if ((k == SDLK_LEFT || k == SDLK_UP) && disp) S.syncFoco = 0;
  else if (k == SDLK_RIGHT || k == SDLK_DOWN) S.syncFoco = 1;
  else if (ok) {
    if (S.syncFoco == 0 && !disp) { S.syncFoco = 1; return; }
    ptrSyncAtivar(S.syncFoco, 0);
  }
}

static void moverMural(SDL_Keycode k) {
  int np = itensNaPagina(S.nItens, S.pagina), slot = S.focoIdx;
  if (S.nItens == 0) {
    if (k == SDLK_UP) { S.zona = Z_FILTROS; S.focoIdx = S.filtro; }
    return;
  }
  if (k == SDLK_LEFT) {
    if (slot == 7 && S.nItens <= 7) {
      if (np > 4) { S.focoIdx = np - 1; S.muralSel = S.pagina * MURAL_PAG + S.focoIdx; }
      else { S.zona = Z_ACOES; S.focoIdx = 2; }
    } else if (slot % MURAL_COLS > 0) {
      S.focoIdx--;
      S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
    } else {
      S.zona = Z_ACOES;
      S.focoIdx = 2;
    }
  } else if (k == SDLK_RIGHT) {
    if (slot == 7 && S.nItens <= 7) return;
    if (slot % MURAL_COLS + 1 < MURAL_COLS && slot + 1 < np) {
      S.focoIdx++;
      S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
    } else if (S.nItens <= 7 && slot < 7 && (slot / MURAL_COLS == 1 || np <= 4)) {
      S.focoIdx = 7;
    }
  } else if (k == SDLK_UP) {
    if (slot == 7 && S.nItens <= 7 && np >= 4) {
      S.focoIdx = 3;
      S.muralSel = S.pagina * MURAL_PAG + 3;
    } else if (slot >= MURAL_COLS && slot < MURAL_PAG) {
      S.focoIdx -= MURAL_COLS;
      S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
    } else {
      S.zona = Z_FILTROS;
      S.focoIdx = S.filtro;
    }
  } else if (k == SDLK_DOWN) {
    if (slot < MURAL_COLS) {
      if (slot + MURAL_COLS < np) {
        S.focoIdx = slot + MURAL_COLS;
        S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
      } else if (S.nItens <= 7) {
        S.focoIdx = 7;
      } else if (paginasTotal(S.nItens) > 1) {
        S.zona = Z_PAG; S.focoIdx = S.pagina + 1 < paginasTotal(S.nItens) ? 1 : 0;
      }
    } else if (paginasTotal(S.nItens) > 1) {
      S.zona = Z_PAG;
      S.focoIdx = S.pagina + 1 < paginasTotal(S.nItens) ? 1 : 0;
    }
  }
}

static void eventoPrincipal(SDL_Keycode k, int ok) {
  int totPag = paginasTotal(S.nItens);
  if (k == SDLK_PAGEUP && totPag > 1) { trocarPagina(-1); return; }
  if (k == SDLK_PAGEDOWN && totPag > 1) { trocarPagina(1); return; }

  if (S.zona == Z_CAB) {
    if (k == SDLK_LEFT && S.focoIdx > 0) {
      S.focoIdx--;
      if (S.focoIdx == CAB_MES_PROX && !podeAvancarMes(S.ano, S.mes, S.anoAtual, S.mesAtual))
        S.focoIdx = CAB_MES_ANT;
    } else if (k == SDLK_RIGHT && S.focoIdx + 1 < CAB_N) {
      S.focoIdx++;
      if (S.focoIdx == CAB_MES_PROX && !podeAvancarMes(S.ano, S.mes, S.anoAtual, S.mesAtual))
        S.focoIdx = CAB_COFRE;
    } else if (k == SDLK_UP) {
      if (ajustes_menu_topo()) S.querSair = 1;
      else S.pediuRelogio = 1;
    } else if (k == SDLK_DOWN) {
      S.zona = Z_FILTROS; S.focoIdx = S.filtro;
    } else if (ok) {
      ptrAtivarCab(Z_CAB, S.focoIdx);
    }
    return;
  }

  if (S.zona == Z_FILTROS) {
    if (k == SDLK_LEFT && S.focoIdx > 0) S.focoIdx--;
    else if (k == SDLK_RIGHT && S.focoIdx + 1 < DF_N) S.focoIdx++;
    else if (k == SDLK_UP) { S.zona = Z_CAB; S.focoIdx = CAB_MES_ANT; }
    else if (k == SDLK_DOWN) {
      if (S.nItens > 0) {
        S.zona = S.focoIdx <= 1 ? Z_ACOES : Z_MURAL;
        S.focoIdx = S.zona == Z_ACOES ? 0 : (S.muralSel % MURAL_PAG);
      } else { S.zona = Z_MURAL; S.focoIdx = 0; }
    } else if (ok) {
      selecionarFiltro(S.focoIdx);
    }
    return;
  }

  if (S.zona == Z_ACOES) {
    if (k == SDLK_LEFT && S.focoIdx > 0) S.focoIdx--;
    else if (k == SDLK_RIGHT) {
      if (S.focoIdx < 2) S.focoIdx++;
      else if (S.nItens > 0) { S.zona = Z_MURAL; S.focoIdx = S.muralSel % MURAL_PAG; }
    } else if (k == SDLK_UP) {
      S.zona = Z_FILTROS; S.focoIdx = S.filtro;
    } else if (ok) {
      ptrAtivarAcao(Z_ACOES, S.focoIdx);
    }
    return;
  }

  if (S.zona == Z_PAG) {
    if (k == SDLK_LEFT) S.focoIdx = 0;
    else if (k == SDLK_RIGHT) S.focoIdx = 1;
    else if (k == SDLK_UP) {
      int np = itensNaPagina(S.nItens, S.pagina);
      S.zona = Z_MURAL;
      S.focoIdx = np > 0 ? np - 1 : 0;
      S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
    } else if (ok) {
      trocarPagina(S.focoIdx == 0 ? -1 : 1);
    }
    return;
  }

  // Z_MURAL
  if (ok) ptrAtivarMural(Z_MURAL, S.focoIdx);
  else moverMural(k);
}

void diarioui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  if (!S.aberto || !e) return;
  TXT_INI();
  if (e->type == SDL_MOUSEWHEEL && S.folha == FOLHA_NADA && paginasTotal(S.nItens) > 1) {
    if (e->wheel.y < 0) trocarPagina(1);
    else if (e->wheel.y > 0) trocarPagina(-1);
    TXT_FIM();
    return;
  }
  if (e->type != SDL_KEYDOWN) { TXT_FIM(); return; }
  k = e->key.keysym.sym;
  ok = ehOk(k) && !e->key.repeat;
  if (ehVoltar(e)) {
    if (!e->key.repeat) {
      if (S.folha != FOLHA_NADA) fecharFolha();
      else ptrFecharTela(0, 0);
    }
    TXT_FIM();
    return;
  }
  if (S.folha == FOLHA_NOTA) eventoFolhaNota(k, ok);
  else if (S.folha == FOLHA_ACOES) eventoFolhaAcoes(k, ok);
  else if (S.folha == FOLHA_SYNC) eventoFolhaSync(k, ok);
  else eventoPrincipal(k, ok);
  TXT_FIM();
}

// ------------------------------------------------------------------ ciclo

void diarioui_abrir(void) {
  float amb[3], marca[3];
  memset(&S, 0, sizeof S);
  S.aberto = 1;
  atualizarCalendarioHoje();
  S.ano = S.anoAtual;
  S.mes = S.mesAtual;
  S.filtro = DF_TUDO;
  S.zona = Z_MURAL;
  S.focoIdx = 0;
  S.entrada = ajustes_animacoes_reduzidas_usuario() ? 1.0f : 0.0f;
  recarregar(0);
  corAlvoEntrada(entradaFoco(), amb, marca);
  S.ambR = amb[0]; S.ambG = amb[1]; S.ambB = amb[2];
  ponteiro_ocultar();
}

void diarioui_fechar(void) {
  S.aberto = 0;
  S.folha = FOLHA_NADA;
  S.folhaAnim = 0.0f;
  S.entrada = 0.0f;
  S.querSair = 0;
  S.pediuRelogio = 0;
  free(S.itens);
  S.itens = NULL;
  S.nItens = S.capItens = 0;
  ponteiro_ocultar();
}

int diarioui_aberto(void) { return S.aberto; }

int diarioui_cobre_ilha(void) {
  return (S.aberto || S.entrada > 0.002f) && S.folha == FOLHA_SYNC;
}

int diarioui_quer_sair(void) { int v = S.querSair; S.querSair = 0; return v; }
int diarioui_pediu_relogio(void) { int v = S.pediuRelogio; S.pediuRelogio = 0; return v; }

int diarioui_pediu_titulo(char *id, size_t tam, char *tipo) {
  if (!S.pediuTitulo) return 0;
  S.pediuTitulo = 0;
  if (id && tam) snprintf(id, tam, "%s", S.titId);
  if (tipo) *tipo = S.titTipo;
  return S.titId[0] != 0;
}

int diarioui_pediu_retomar(char *id, size_t tam, int *t, int *e, int *seg, int *dur) {
  if (!S.pediuRetomar) return 0;
  S.pediuRetomar = 0;
  if (id && tam) snprintf(id, tam, "%s", S.retId);
  if (t) *t = S.retT;
  if (e) *e = S.retE;
  if (seg) *seg = S.retSeg;
  if (dur) *dur = S.retDur;
  return S.retId[0] != 0;
}

int diarioui_pediu_sync(void) { int v = S.pediuSync; S.pediuSync = 0; return v; }

void diarioui_atualizar(float dt, Uint32 agora) {
  float amb[3], marca[3];
  int red = ajustes_animacoes_reduzidas_usuario(), i;
  (void)agora;
  if (S.aberto && (S.ultGeracao != diario_geracao(0) ||
                   S.ultDono != diario_dono_geracao() ||
                   S.ultPerfil != perfis_ativo())) {
    recarregar(1);
    if (S.folha != FOLHA_NADA && S.folha != FOLHA_SYNC) sincronizarFolhaEntrada();
  }
  S.tempo += dt;
  S.entrada = t21_entrada(S.entrada, dt, S.aberto);
  S.folhaAnim = t21_entrada(S.folhaAnim, dt, S.aberto && S.folha != FOLHA_NADA);
  if (!S.aberto && S.entrada <= 0.002f) {
    S.entrada = 0.0f;
    free(S.itens); S.itens = NULL; S.nItens = S.capItens = 0;
    return;
  }
  corAlvoEntrada(entradaFoco(), amb, marca);
  if (red) {
    S.ambR = amb[0]; S.ambG = amb[1]; S.ambB = amb[2];
  } else {
    S.ambR = anim_mola(S.ambR, amb[0], dt, 5.0f);
    S.ambG = anim_mola(S.ambG, amb[1], dt, 5.0f);
    S.ambB = anim_mola(S.ambB, amb[2], dt, 5.0f);
  }
  {
    float sAlvo = (S.folha == FOLHA_NADA && S.zona == Z_FILTROS) ? (float)S.focoIdx : (float)S.filtro;
    float fAlvo = (S.folha == FOLHA_NADA && S.zona == Z_FILTROS) ? 1.0f : 0.0f;
    S.segSel = red ? sAlvo : anim_mola(S.segSel, sAlvo, dt, T21_FOCO);
    S.segFoco = red ? fAlvo : anim_mola(S.segFoco, fAlvo, dt, T21_FOCO);
  }
  for (i = 0; i < CAB_N; i++) {
    float alvo = (S.folha == FOLHA_NADA && S.zona == Z_CAB && S.focoIdx == i) ? 1.0f : 0.0f;
    S.focoCab[i] = red ? alvo : anim_mola(S.focoCab[i], alvo, dt, T21_FOCO);
  }
  for (i = 0; i < 3; i++) {
    float alvo = (S.folha == FOLHA_NADA && S.zona == Z_ACOES && S.focoIdx == i) ? 1.0f : 0.0f;
    S.focoAcao[i] = red ? alvo : anim_mola(S.focoAcao[i], alvo, dt, T21_FOCO);
  }
  for (i = 0; i < MURAL_PAG; i++) {
    float alvo = (S.folha == FOLHA_NADA && S.zona == Z_MURAL && S.nItens > 0 && S.focoIdx == i) ? 1.0f : 0.0f;
    S.focoMural[i] = red ? alvo : anim_mola(S.focoMural[i], alvo, dt, T21_FOCO);
  }
  for (i = 0; i < 2; i++) {
    float alvo = (S.folha == FOLHA_NADA && S.zona == Z_PAG && S.focoIdx == i) ? 1.0f : 0.0f;
    S.focoPag[i] = red ? alvo : anim_mola(S.focoPag[i], alvo, dt, T21_FOCO);
  }
  {
    float alvo = (S.folha == FOLHA_NADA && S.zona == Z_MURAL && S.nItens == 0) ? 1.0f : 0.0f;
    S.focoEmpty = red ? alvo : anim_mola(S.focoEmpty, alvo, dt, T21_FOCO);
  }
}

// ------------------------------------------------------------------ desenho

static void desenharEstrelas(float x, float y, float tam, float gap, int nota10,
                             float cr, float cg, float cb, float a) {
  int i;
  for (i = 0; i < 5; i++) {
    GfxRect r = { x + (float)i * (tam + gap), y, tam, tam };
    float fill = anim_clamp((float)(nota10 - 2 * i) * 0.5f, 0.0f, 1.0f);
    gfx_icone(r, "pl_star", 0.953f, 0.949f, 0.937f, 0.28f * a);
    if (fill > 0.001f) {
      GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, tam * fill, tam);
      gfx_icone(r, "pl_star-f", cr, cg, cb, 0.95f * a);
      gfx_recorte_voltar(ant);
    }
  }
}

static void desenharBotaoIcone(GfxRect r, const char *ico, float foco, int habilitado, float a) {
  float f = anim_clamp(foco, 0.0f, 1.0f), k = (f > 0.5f ? (float)plrui_tinta() : 235.0f) / 255.0f;
  float alpha = habilitado ? a : 0.28f * a;
  if (f > 0.005f && habilitado) plrui_pilula_foco(r, f * a);
  if (f < 0.995f) gfx_cor(r, 0.5f, 1, 1, 1, (habilitado ? 0.08f : 0.04f) * (1.0f - f) * a);
  gfx_icone((GfxRect){ r.x + (r.w - 20.0f) * 0.5f, r.y + (r.h - 20.0f) * 0.5f, 20.0f, 20.0f },
            ico, k, k, k, alpha);
}

static void desenharCabecalho(const Geo *g, float a, int ptr) {
  GfxRect r[CAB_N], rTit, rMesBox;
  char mesTxt[64], cofreTxt[80];
  int podeProx = podeAvancarMes(S.ano, S.mes, S.anoAtual, S.mesAtual);
  TxtLinha tl;
  rectsCabecalho(g, r, &rTit, &rMesBox);

  plrui_botao(r[CAB_PERFIL].x, r[CAB_PERFIL].y, "Perfil", "pl_chevron-left", S.focoCab[CAB_PERFIL], a);
  if (ptr) ponteiro_alvo(r[CAB_PERFIL].x, r[CAB_PERFIL].y, r[CAB_PERFIL].w, r[CAB_PERFIL].h,
                         ptrFocarZona, ptrAtivarCab, Z_CAB, CAB_PERFIL);

  tl = txt_linha(TXT_TITULO3, "Diário", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
  txt_desenhar_alpha(tl, rTit.x, rTit.y, a);

  // Seletor < [Mes Ano] >
  plrui_material_plano(rMesBox, 28.0f, a);
  desenharBotaoIcone(r[CAB_MES_ANT], "pl_chevron-left", S.focoCab[CAB_MES_ANT], 1, a);
  if (ptr) ponteiro_alvo(r[CAB_MES_ANT].x, r[CAB_MES_ANT].y, r[CAB_MES_ANT].w, r[CAB_MES_ANT].h,
                         ptrFocarZona, ptrAtivarCab, Z_CAB, CAB_MES_ANT);

  textoMesAno(S.ano, S.mes, mesTxt, sizeof mesTxt);
  tl = txt_linha_corta_bruta(TXT_ILHA_SEG, mesTxt, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255,
                             r[CAB_MES_PROX].x - (r[CAB_MES_ANT].x + r[CAB_MES_ANT].w) - 16.0f);
  txt_desenhar_alpha(tl,
                     r[CAB_MES_ANT].x + r[CAB_MES_ANT].w +
                     (r[CAB_MES_PROX].x - (r[CAB_MES_ANT].x + r[CAB_MES_ANT].w) - (float)tl.w) * 0.5f,
                     rMesBox.y + (rMesBox.h - (float)tl.h) * 0.5f, a);

  desenharBotaoIcone(r[CAB_MES_PROX], "aj_chevron-right", S.focoCab[CAB_MES_PROX], podeProx, a);
  if (ptr && podeProx)
    ponteiro_alvo(r[CAB_MES_PROX].x, r[CAB_MES_PROX].y, r[CAB_MES_PROX].w, r[CAB_MES_PROX].h,
                  ptrFocarZona, ptrAtivarCab, Z_CAB, CAB_MES_PROX);

  // Pilula Cofre
  rotuloCofre(cofreTxt, sizeof cofreTxt);
  {
    float f = anim_clamp(S.focoCab[CAB_COFRE], 0.0f, 1.0f);
    int ink = f > 0.5f ? plrui_tinta() : 225;
    float k = (float)ink / 255.0f;
    TxtLinha cl = txt_linha_corta_bruta(TXT_G21B, cofreTxt, ink, ink, ink, 255,
                                        fmaxf(40.0f, r[CAB_COFRE].w - 86.0f));
    if (f > 0.005f) plrui_pilula_foco(r[CAB_COFRE], f * a);
    if (f < 0.995f) plrui_botao_repouso(r[CAB_COFRE], (1.0f - f) * a);
    gfx_icone((GfxRect){ r[CAB_COFRE].x + 26.0f, r[CAB_COFRE].y + 19.0f, 22.0f, 22.0f },
              "aj_cloud", k, k, k, a);
    txt_desenhar_alpha(cl, r[CAB_COFRE].x + 26.0f + 22.0f + 12.0f,
                       r[CAB_COFRE].y + (r[CAB_COFRE].h - (float)cl.h) * 0.5f, a);
    if (ptr) ponteiro_alvo(r[CAB_COFRE].x, r[CAB_COFRE].y, r[CAB_COFRE].w, r[CAB_COFRE].h,
                           ptrFocarZona, ptrAtivarCab, Z_CAB, CAB_COFRE);
  }
}

static void desenharFiltros(const Geo *g, float a, int ptr) {
  const char *rot[DF_N];
  int cont[DF_N], i;
  GfxRect r[DF_N];
  for (i = 0; i < DF_N; i++) {
    rot[i] = i18n(FILTRO_ROT[i]);
    cont[i] = i > 0 && S.nFiltro[i] > 0 ? S.nFiltro[i] : -1;
  }
  plrui_seg_ex(rot, cont, DF_N, S.filtro, S.segSel, S.segFoco, g->cx, g->filterY, a, 1);
  if (ptr) {
    rectsFiltros(g, r, NULL);
    for (i = 0; i < DF_N; i++)
      ponteiro_alvo(r[i].x, r[i].y, r[i].w, r[i].h, ptrFocarZona, ptrAtivarFiltro, Z_FILTROS, i);
  }
}

static void desenharEditorial(const Geo *g, float a, int ptr) {
  const DiarioEntrada *e = entradaFoco();
  GfxRect card = { g->leftX, g->bodyY, g->leftW, g->bodyH };
  float pad = 26.0f, iw = g->leftW - 2.0f * pad;
  float amb[3], marca[3];
  char titulo[160], poster[NV_TEX_URL_MAX], sub[128], diaTxt[64];
  int ano = 0, dia = 0, mes = 0;
  float postW = fminf(196.0f, floorf(iw * 0.36f)), postH = floorf(postW * 1.5f);
  GfxRect postR = { g->leftX + pad, g->bodyY + pad, postW, postH };
  GLuint tex;
  float tx = postR.x + postR.w + 22.0f, tw = g->leftX + g->leftW - pad - tx, ty = postR.y;
  float y;
  if (!e) return;

  t21_ilha(card, T21_R_SHEET, a);
  corAlvoEntrada(e, amb, marca);
  nomeArteEntrada(e, titulo, sizeof titulo, &ano, poster, sizeof poster);
  tex = poster[0] ? tex_obter_larg(poster, postW) : 0;

  // Poster 2:3 grande
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(poster);
    gfx_rect(postR, tex, GFX_CARD, 0, 0, 0, T21_R_CARD / postR.h, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0;
  } else {
    gfx_cor(postR, T21_R_CARD / postR.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
            NV_COR_ESQUELETO_B, a);
    txt_bloco_bruto(TXT_ILHA_SUB, titulo, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                    postR.x + 14.0f, postR.y + 18.0f, postR.w - 28.0f, 24.0f, 0.7f * a, 4);
  }

  // Dia editorial grande
  if (e->flags & DIARIO_F_DATA_APROX) {
    TxtLinha dl = txt_linha_corta(TXT_ROW_TITULO, "~ data aprox.", 255, 255, 255, 255, tw);
    txt_desenhar_tom(dl, tx, ty, marca[0], marca[1], marca[2], a);
    ty += (float)dl.h + 10.0f;
  } else {
    char mesC[24], mesU[32];
    TxtLinha dl;
    dataDeEpoch(e->quando, NULL, &mes, &dia);
    snprintf(mesC, sizeof mesC, "%s", idioma_mes_curto(ajustes_idioma(), mes - 1));
    idioma_maiusc_em(ajustes_idioma(), mesU, sizeof mesU, mesC);
    snprintf(diaTxt, sizeof diaTxt, "%d %s", dia, mesU);
    dl = txt_linha_corta_bruta(TXT_TITULO3, diaTxt, 255, 255, 255, 255, tw);
    txt_desenhar_tom(dl, tx, ty, marca[0], marca[1], marca[2], a);
    ty += (float)dl.h + 10.0f;
  }

  // Titulo
  ty += txt_bloco_bruto(TXT_ILHA_TITULO, titulo, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                        tx, ty, tw, 42.0f, a, 3) + 8.0f;

  // Subtitulo (ano / tipo / T:E)
  {
    const char *tipoRot = i18n(e->tipo == DIARIO_SERIE ? "Série" : "Filme");
    if (e->tipo == DIARIO_SERIE && (e->temporada > 0 || e->episodio > 0)) {
      char te[24];
      snprintf(te, sizeof te, i18n("T%d:E%d"), e->temporada, e->episodio);
      if (ano > 0) snprintf(sub, sizeof sub, "%d · %s", ano, te);
      else snprintf(sub, sizeof sub, "%s · %s", tipoRot, te);
    } else if (ano > 0) {
      snprintf(sub, sizeof sub, "%d · %s", ano, tipoRot);
    } else {
      snprintf(sub, sizeof sub, "%s", tipoRot);
    }
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_SUB, sub, T21_TEXT_R, T21_TEXT_G,
                                             T21_TEXT_B, 255, tw),
                       tx, ty, T21_TEXT_SECONDARY * a);
    ty += 32.0f;
  }

  // Selo de origem (+ Rever se houver)
  {
    const char *origR = i18n(origemRotulo(e->origem));
    const char *origI = origemIcone(e->origem);
    TxtLinha ol = txt_linha(TXT_ILHA_NUM, origR, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    float sw = 14.0f + 16.0f + 8.0f + (float)ol.w + 14.0f;
    GfxRect sr = { tx, ty, fminf(tw, sw), 32.0f };
    plrui_material_plano(sr, 16.0f, a);
    gfx_icone((GfxRect){ sr.x + 12.0f, sr.y + 8.0f, 16.0f, 16.0f }, origI, 0.92f, 0.92f, 0.92f, a);
    txt_desenhar_alpha(ol, sr.x + 34.0f, sr.y + (sr.h - (float)ol.h) * 0.5f, 0.85f * a);
    if ((e->flags & DIARIO_F_REVER) && sr.x + sr.w + 96.0f <= tx + tw) {
      float rx = sr.x + sr.w + 10.0f;
      TxtLinha rl = txt_linha(TXT_ILHA_NUM, "Rever", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      GfxRect rr = { rx, ty, fminf(tx + tw - rx, 34.0f + (float)rl.w + 14.0f), 32.0f };
      plrui_material_plano(rr, 16.0f, a);
      gfx_icone((GfxRect){ rr.x + 10.0f, rr.y + 8.0f, 16.0f, 16.0f },
                "aj_rotate-ccw-clock", marca[0], marca[1], marca[2], a);
      txt_desenhar_alpha(rl, rr.x + 30.0f, rr.y + (rr.h - (float)rl.h) * 0.5f, 0.85f * a);
    }
  }

  y = postR.y + postR.h + 24.0f;

  // Estrelas 5* com meia + coracao
  {
    desenharEstrelas(g->leftX + pad, y, 28.0f, 5.0f, e->nota10, marca[0], marca[1], marca[2], a);
    float sx = g->leftX + pad + 5.0f * 28.0f + 4.0f * 5.0f + 14.0f;
    if (e->nota10 > 0) {
      char nb[24];
      TxtLinha nl;
      snprintf(nb, sizeof nb, "%d.%d", e->nota10 / 2, (e->nota10 % 2) * 5);
      plrui_decimal(nb);
      nl = txt_linha_bruta(TXT_ILHA_NOME, nb, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      txt_desenhar_alpha(nl, sx, y + (28.0f - (float)nl.h) * 0.5f, a);
      sx += (float)nl.w + 14.0f;
    } else {
      TxtLinha nl = txt_linha(TXT_ILHA_SUB, "Sem nota", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      txt_desenhar_alpha(nl, sx, y + (28.0f - (float)nl.h) * 0.5f, T21_TEXT_SUPPORT * a);
      sx += (float)nl.w + 14.0f;
    }
    if (e->flags & DIARIO_F_CORACAO)
      gfx_icone((GfxRect){ sx, y + 3.0f, 22.0f, 22.0f }, "aj_heart", 0.95f, 0.36f, 0.48f, a);
    y += 44.0f;
  }

  // Ate 3 tags aplicadas
  if (e->tags) {
    float bx = g->leftX + pad;
    int i, mostradas = 0;
    for (i = 0; i < DIARIO_TAG_N && mostradas < TAG_LIMITE; i++) {
      if (!(e->tags & (1u << i))) continue;
      TxtLinha tl = txt_linha(TXT_ILHA_NUM, TAG_ROT[i], T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      float bw = (float)tl.w + 46.0f;
      if (bx > g->leftX + pad && bx + bw > g->leftX + g->leftW - pad) break;
      plrui_material_plano((GfxRect){ bx, y, bw, 34.0f }, 17.0f, a);
      gfx_icone((GfxRect){ bx + 12.0f, y + 9.0f, 16.0f, 16.0f }, "aj_tag",
                marca[0], marca[1], marca[2], 0.9f * a);
      txt_desenhar_alpha(tl, bx + 32.0f, y + (34.0f - (float)tl.h) * 0.5f, 0.9f * a);
      bx += bw + 8.0f;
      mostradas++;
    }
    if (mostradas > 0) y += 46.0f;
  }

  // Nota de sono se DIARIO_F_DORMIU (ou suspeita com ponto)
  if ((e->flags & DIARIO_F_DORMIU) && e->dormiuSeg > 0) {
    char rot[16], frase[96];
    GfxRect sr = { g->leftX + pad, y, iw, 40.0f };
    dormiu_rotulo(e->dormiuSeg, rot, sizeof rot);
    snprintf(frase, sizeof frase, i18n("Cochilo por volta de ~%s"), rot);
    gfx_cor(sr, 12.0f / sr.h, marca[0], marca[1], marca[2], 0.14f * a);
    gfx_icone((GfxRect){ sr.x + 12.0f, sr.y + 10.0f, 20.0f, 20.0f }, "aj_moon",
              marca[0], marca[1], marca[2], a);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_SUB, frase, T21_TEXT_R, T21_TEXT_G,
                                             T21_TEXT_B, 255, sr.w - 50.0f),
                       sr.x + 40.0f, sr.y + 8.0f, 0.92f * a);
    y += 50.0f;
  }

  // Juntos (se aplicavel e houver espaco)
  if (((e->flags & DIARIO_F_JUNTOS) || e->comPerfis) && y + 36.0f < g->bodyY + g->bodyH - 140.0f) {
    gfx_icone((GfxRect){ g->leftX + pad, y + 4.0f, 18.0f, 18.0f }, "aj_users",
              0.85f, 0.85f, 0.85f, 0.8f * a);
    txt_desenhar_alpha(txt_linha(TXT_ILHA_SUB, "Juntos", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255),
                       g->leftX + pad + 26.0f, y + 1.0f, 0.78f * a);
  }

  // 3 botoes pilula
  {
    static const char *const rots[3] = { "Nota e tags", "Ações", "Detalhes" };
    static const char *const icos[3] = { "aj_star", "aj_tag", "aj_play" };
    GfxRect br[3];
    int i;
    rectsAcoesEditorial(g, br);
    for (i = 0; i < 3; i++) {
      plrui_botao(br[i].x, br[i].y, rots[i], icos[i], S.focoAcao[i], a);
      if (ptr) ponteiro_alvo(br[i].x, br[i].y, br[i].w, br[i].h, ptrFocarZona, ptrAtivarAcao, Z_ACOES, i);
    }
  }
}

static void desenharCardMural(GfxRect r, const DiarioEntrada *e, float f, float a) {
  GfxRect rz = foco_zoom(r, f);
  float raio = T21_R_CARD / rz.h;
  char titulo[160], poster[NV_TEX_URL_MAX], diaB[16];
  int ano = 0, dia = 0, temRodape;
  GLuint tex;
  nomeArteEntrada(e, titulo, sizeof titulo, &ano, poster, sizeof poster);
  tex = poster[0] ? tex_obter_larg(poster, rz.w) : 0;

  foco_anel(rz, raio, f, a);
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(poster);
    gfx_rect(rz, tex, GFX_CARD, f, 0, 0, raio, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0;
  } else {
    gfx_cor(rz, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    txt_bloco_bruto(TXT_ILHA_SUB, titulo, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                    rz.x + 12.0f, rz.y + 46.0f, rz.w - 24.0f, 24.0f, 0.85f * a, 4);
  }

  // Selo de dia no canto superior esquerdo
  if (e->flags & DIARIO_F_DATA_APROX) snprintf(diaB, sizeof diaB, "~");
  else { dataDeEpoch(e->quando, NULL, NULL, &dia); snprintf(diaB, sizeof diaB, "%d", dia); }
  {
    TxtLinha dl = txt_linha_bruta(TXT_ILHA_NUM, diaB, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    float sw = fmaxf(32.0f, (float)dl.w + 18.0f);
    GfxRect sr = { rz.x + 10.0f, rz.y + 10.0f, sw, 28.0f };
    gfx_cor(sr, 0.5f, 0.051f, 0.051f, 0.051f, 0.82f * a);
    txt_desenhar_alpha(dl, sr.x + (sr.w - (float)dl.w) * 0.5f,
                       sr.y + (sr.h - (float)dl.h) * 0.5f, a);
  }

  temRodape = e->nota10 > 0 || (e->flags & (DIARIO_F_CORACAO | DIARIO_F_REVER |
               DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_JUNTOS)) || e->comPerfis;
  if (temRodape) {
    float amb[3], marca[3];
    float ix = rz.x + rz.w - 10.0f, iy = rz.y + rz.h - 28.0f;
    corAlvoEntrada(e, amb, marca);
    gfx_veu_base(rz, raio, 0.30f, 0.88f * a);
    if (e->nota10 > 0)
      desenharEstrelas(rz.x + 10.0f, iy + 1.0f, 15.0f, 2.0f, e->nota10, marca[0], marca[1], marca[2], a);
    if ((e->flags & DIARIO_F_JUNTOS) || e->comPerfis) {
      ix -= 16.0f;
      gfx_icone((GfxRect){ ix, iy, 16.0f, 16.0f }, "aj_users", 0.9f, 0.9f, 0.9f, a);
      ix -= 5.0f;
    }
    if (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) {
      ix -= 16.0f;
      gfx_icone((GfxRect){ ix, iy, 16.0f, 16.0f }, "aj_moon", marca[0], marca[1], marca[2], a);
      ix -= 5.0f;
    }
    if (e->flags & DIARIO_F_REVER) {
      ix -= 16.0f;
      gfx_icone((GfxRect){ ix, iy, 16.0f, 16.0f }, "aj_rotate-ccw-clock", 0.9f, 0.9f, 0.9f, a);
      ix -= 5.0f;
    }
    if (e->flags & DIARIO_F_CORACAO) {
      ix -= 16.0f;
      gfx_icone((GfxRect){ ix, iy, 16.0f, 16.0f }, "aj_heart", 0.95f, 0.36f, 0.48f, a);
    }
  }
}

static void desenharCardMesAnterior(GfxRect r, float f, float a) {
  GfxRect rz = foco_zoom(r, f);
  int aAnt = S.ano, mAnt = S.mes;
  char mesAnt[64];
  TxtLinha l1, l2;
  mesAnterior(&aAnt, &mAnt);
  textoMesAno(aAnt, mAnt, mesAnt, sizeof mesAnt);
  t21_ilha(rz, T21_R_CARD, a);
  plrui_linha_foco(rz, T21_R_CARD, f * a);
  gfx_icone((GfxRect){ rz.x + (rz.w - 34.0f) * 0.5f, rz.y + rz.h * 0.36f, 34.0f, 34.0f },
            "pl_chevron-left", 0.92f, 0.92f, 0.92f, (0.65f + 0.35f * f) * a);
  l1 = txt_linha_corta(TXT_ILHA_NOME, "Mês anterior", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, rz.w - 24.0f);
  txt_desenhar_alpha(l1, rz.x + (rz.w - (float)l1.w) * 0.5f, rz.y + rz.h * 0.52f, a);
  l2 = txt_linha_corta_bruta(TXT_ILHA_SUB, mesAnt, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, rz.w - 24.0f);
  txt_desenhar_alpha(l2, rz.x + (rz.w - (float)l2.w) * 0.5f, rz.y + rz.h * 0.52f + 32.0f,
                     T21_TEXT_SECONDARY * a);
}

static void desenharMural(const Geo *g, float a, int ptr) {
  int np = itensNaPagina(S.nItens, S.pagina), totPag = paginasTotal(S.nItens), i;
  for (i = 0; i < np; i++) {
    GfxRect r = rectMuralSlot(g, i);
    const DiarioEntrada *e = &S.itens[S.pagina * MURAL_PAG + i];
    float st = anim_atraso(S.tempo, i, T21_STAGGER_MS, T21_ENTER_MS);
    desenharCardMural(r, e, S.focoMural[i], a * st);
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ptrFocarMural, ptrAtivarMural, Z_MURAL, i);
  }
  if (S.nItens <= 7) {
    GfxRect r = rectMuralSlot(g, 7);
    float f = (S.folha == FOLHA_NADA && S.zona == Z_MURAL && S.focoIdx == 7) ? 1.0f : 0.0f;
    desenharCardMesAnterior(r, f, a);
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ptrFocarZona, ptrAtivarMural, Z_MURAL, 7);
  }
  if (totPag > 1) {
    char pTxt[32];
    TxtLinha pl;
    GfxRect rAnt, rProx;
    snprintf(pTxt, sizeof pTxt, "%d / %d", S.pagina + 1, totPag);
    pl = txt_linha_bruta(TXT_ILHA_SEG, pTxt, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    float totW = 44.0f + 18.0f + (float)pl.w + 18.0f + 44.0f;
    float x0 = g->rightX + (g->rightW - totW) * 0.5f;
    rAnt = (GfxRect){ x0, g->pagY, 44.0f, 44.0f };
    rProx = (GfxRect){ x0 + 44.0f + 18.0f + (float)pl.w + 18.0f, g->pagY, 44.0f, 44.0f };
    desenharBotaoIcone(rAnt, "pl_chevron-left", S.focoPag[0], S.pagina > 0, a);
    txt_desenhar_alpha(pl, x0 + 44.0f + 18.0f, g->pagY + (44.0f - (float)pl.h) * 0.5f, a);
    desenharBotaoIcone(rProx, "aj_chevron-right", S.focoPag[1], S.pagina + 1 < totPag, a);
    if (ptr) {
      if (S.pagina > 0) ponteiro_alvo(rAnt.x, rAnt.y, rAnt.w, rAnt.h, ptrFocarZona, ptrAtivarPag, Z_PAG, 0);
      if (S.pagina + 1 < totPag) ponteiro_alvo(rProx.x, rProx.y, rProx.w, rProx.h, ptrFocarZona, ptrAtivarPag, Z_PAG, 1);
    }
  }
}

static void desenharVazio(const Geo *g, float a, int ptr) {
  float w = fminf(780.0f, g->cw), h = fminf(380.0f, g->bodyH);
  GfxRect r = { g->cx + (g->cw - w) * 0.5f, g->bodyY + (g->bodyH - h) * 0.38f, w, h };
  const char *tit, *txt, *acao;
  GfxRect btn;
  if (diario_n(0) <= 0) {
    tit = i18n("Seu Diário ainda está vazio");
    txt = i18n("Filmes e episódios assistidos aparecem aqui automaticamente.");
    acao = i18n("Mês anterior");
  } else if (S.filtro != DF_TUDO) {
    tit = i18n("Nenhuma entrada neste filtro");
    txt = i18n("Experimente outro filtro ou veja todos os registros do mês.");
    acao = i18n("Tudo");
  } else {
    tit = i18n("Nenhuma entrada neste mês");
    txt = i18n("Navegue para meses anteriores ou sincronize seu histórico.");
    acao = i18n("Mês anterior");
  }
  btn = t21_estado(r, T21_EMPTY, "aj_book-open", tit, txt, acao, S.tempo, a);
  if (ptr && btn.w > 0 && btn.h > 0)
    ponteiro_alvo(btn.x, btn.y, btn.w, btn.h, ptrFocarZona, ptrAtivarMural, Z_MURAL, 0);
}

static void desenharFolhaNota(float a, int ptr) {
  GfxRect r = rectFolha(860.0f, 620.0f);
  float px = r.x + T21_SHEET_PAD, py = r.y + T21_SHEET_PAD, pw = r.w - 2.0f * T21_SHEET_PAD;
  char titulo[160], notaTxt[32];
  float amb[3], marca[3], y;
  int i, nTags = contarBits(S.folhaEnt.tags, DIARIO_TAG_N);

  t21_ilha_folha(r, T21_R_SHEET, a);
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  corAlvoEntrada(&S.folhaEnt, amb, marca);
  nomeArteEntrada(&S.folhaEnt, titulo, sizeof titulo, NULL, NULL, 0);

  plrui_kicker("Diário", px, py, 160, 160, 168, a);
  y = py + 24.0f;
  txt_desenhar_alpha(txt_linha_corta(T21_SHEET_TITLE, "Nota e tags", T21_TEXT_R, T21_TEXT_G,
                                     T21_TEXT_B, 255, pw), px, y, a);
  y += 46.0f;
  txt_desenhar_alpha(txt_linha_corta_bruta(T21_META, titulo, T21_TEXT_R, T21_TEXT_G,
                                           T21_TEXT_B, 255, pw), px, y, T21_TEXT_SECONDARY * a);
  y += 38.0f;

  // Linha 0: Estrelas 0..10
  {
    GfxRect sr = { px, y, pw, 62.0f };
    int fEst = S.notaLinha == 0 && S.notaCol == 0;
    plrui_material_plano(sr, 16.0f, a);
    if (fEst) plrui_linha_foco(sr, 16.0f, a);
    desenharEstrelas(px + 18.0f, y + 11.0f, 38.0f, 8.0f, S.folhaEnt.nota10,
                     marca[0], marca[1], marca[2], a);
    if (ptr) {
      for (i = 0; i < 5; i++) {
        float sx = px + 18.0f + (float)i * 46.0f;
        ponteiro_alvo(sx - 4.0f, y, 23.0f, 62.0f, ptrNotaFocarEstrela, ptrNotaEstrela, i * 2 + 1, 0);
        ponteiro_alvo(sx + 19.0f, y, 23.0f, 62.0f, ptrNotaFocarEstrela, ptrNotaEstrela, i * 2 + 2, 0);
      }
    }
    if (S.folhaEnt.nota10 > 0) {
      snprintf(notaTxt, sizeof notaTxt, "%d.%d / 5", S.folhaEnt.nota10 / 2, (S.folhaEnt.nota10 % 2) * 5);
      plrui_decimal(notaTxt);
    } else {
      snprintf(notaTxt, sizeof notaTxt, "%s", i18n("Sem nota"));
    }
    txt_desenhar_alpha(txt_linha_bruta(TXT_ILHA_NOME, notaTxt, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255),
                       px + 266.0f, y + 16.0f, a);
    if (S.folhaEnt.nota10 > 0) {
      float bw = plrui_botao_largura("Limpar", NULL);
      float bx = px + pw - bw - 10.0f, by = y + 3.0f;
      plrui_botao(bx, by, "Limpar", NULL, S.notaLinha == 0 && S.notaCol == 1 ? 1.0f : 0.0f, a);
      if (ptr) ponteiro_alvo(bx, by, bw, 56.0f, ptrNotaFocar, ptrNotaLimpar, 0, 1);
    }
    y += 76.0f;
  }

  // Linha 1: Toggle Gostei
  {
    int tem = (S.folhaEnt.flags & DIARIO_F_CORACAO) != 0;
    float bw = plrui_botao_largura("Gostei", "aj_heart") + 28.0f;
    GfxRect hr = { px, y, bw, 56.0f };
    float f = S.notaLinha == 1 ? 1.0f : 0.0f;
    if (f > 0.5f) plrui_pilula_foco(hr, a);
    else if (tem) gfx_cor(hr, 0.5f, 0.95f, 0.36f, 0.48f, 0.22f * a);
    else plrui_botao_repouso(hr, a);
    {
      int ink = f > 0.5f ? plrui_tinta() : 239;
      float ik = (float)ink / 255.0f;
      gfx_icone((GfxRect){ px + 22.0f, y + 17.0f, 22.0f, 22.0f }, "aj_heart",
                tem && f < 0.5f ? 0.95f : ik, tem && f < 0.5f ? 0.36f : ik, tem && f < 0.5f ? 0.48f : ik, a);
      TxtLinha hl = txt_linha(TXT_G21B, "Gostei", ink, ink, ink, 255);
      txt_desenhar_alpha(hl, px + 54.0f, y + (56.0f - (float)hl.h) * 0.5f, a);
    }
    if (ptr) ponteiro_alvo(hr.x, hr.y, hr.w, hr.h, ptrNotaFocar, ptrNotaCoracao, 1, 0);
    y += 72.0f;
  }

  // Linhas 2..4: Grade 4x3 de tags (max 3)
  {
    char cab[48];
    float tw = (pw - (TAG_COLS - 1) * 10.0f) / (float)TAG_COLS;
    snprintf(cab, sizeof cab, "%s (%d/%d)", i18n("Tags · até 3"), nTags, TAG_LIMITE);
    txt_desenhar_alpha(txt_linha_bruta(TXT_ILHA_SUB, cab, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255),
                       px, y, T21_TEXT_SECONDARY * a);
    y += 30.0f;
    for (i = 0; i < DIARIO_TAG_N; i++) {
      int lin = i / TAG_COLS, col = i % TAG_COLS;
      GfxRect tr = { px + (float)col * (tw + 10.0f), y + (float)lin * 54.0f, tw, 44.0f };
      int sel = (S.folhaEnt.tags & (1u << i)) != 0;
      int foc = S.notaLinha == 2 + lin && S.notaCol == col;
      int ink = foc ? plrui_tinta() : 239;
      float ik = (float)ink / 255.0f;
      if (foc) plrui_pilula_foco(tr, a);
      else if (sel) gfx_cor(tr, 0.5f, marca[0], marca[1], marca[2], 0.22f * a);
      else plrui_material_plano(tr, 22.0f, a);
      if (sel) {
        gfx_icone((GfxRect){ tr.x + 12.0f, tr.y + 13.0f, 18.0f, 18.0f }, "aj_check",
                  foc ? ik : marca[0], foc ? ik : marca[1], foc ? ik : marca[2], a);
      }
      {
        float tx = tr.x + (sel ? 36.0f : 14.0f);
        TxtLinha tl = txt_linha_corta(TXT_ILHA_SUB, TAG_ROT[i], ink, ink, ink, 255, tr.x + tr.w - 10.0f - tx);
        txt_desenhar_alpha(tl, tx, tr.y + (tr.h - (float)tl.h) * 0.5f, a);
      }
      if (ptr) ponteiro_alvo(tr.x, tr.y, tr.w, tr.h, ptrNotaFocarTag, ptrNotaTag, i, 0);
    }
    y += 3.0f * 54.0f + 16.0f;
  }

  // Botao Fechar
  {
    float fw = plrui_botao_largura("Fechar", NULL);
    GfxRect fr = { px, r.y + r.h - T21_SHEET_PAD - 60.0f, fw, 60.0f };
    plrui_botao(fr.x, fr.y, "Fechar", NULL, S.notaLinha == 5 ? 1.0f : 0.0f, a);
    if (ptr) ponteiro_alvo(fr.x, fr.y, fr.w, fr.h, ptrNotaFocar, ptrFecharFolha, 5, 0);
  }
}

static void desenharFolhaAcoes(float a, int ptr) {
  ListaAcoes la;
  float h;
  GfxRect r;
  float px, py, pw, y;
  char titulo[160], dataStr[64], mesC[24];
  int ano = 0, mes = 0, dia = 0, i;

  montarAcoesFolha(&S.folhaEnt, &la);
  h = 308.0f + (float)la.n * 74.0f;
  r = rectFolha(820.0f, h);
  px = r.x + T21_SHEET_PAD;
  py = r.y + T21_SHEET_PAD;
  pw = r.w - 2.0f * T21_SHEET_PAD;

  t21_ilha_folha(r, T21_R_SHEET, a);
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);

  nomeArteEntrada(&S.folhaEnt, titulo, sizeof titulo, NULL, NULL, 0);
  dataDeEpoch(S.folhaEnt.quando, &ano, &mes, &dia);
  snprintf(mesC, sizeof mesC, "%s", idioma_mes_curto(ajustes_idioma(), mes - 1));
  idioma_data_curta(ajustes_idioma(), dia, mesC, ano, dataStr, sizeof dataStr);

  plrui_kicker("Diário", px, py, 160, 160, 168, a);
  y = py + 24.0f;
  txt_desenhar_alpha(txt_linha_corta(T21_SHEET_TITLE, "Ações da entrada", T21_TEXT_R,
                                     T21_TEXT_G, T21_TEXT_B, 255, pw), px, y, a);
  y += 46.0f;
  {
    char sub[240];
    snprintf(sub, sizeof sub, "%s · %s", titulo, dataStr);
    txt_desenhar_alpha(txt_linha_corta_bruta(T21_META, sub, T21_TEXT_R, T21_TEXT_G,
                                             T21_TEXT_B, 255, pw), px, y, T21_TEXT_SECONDARY * a);
  }
  y += 44.0f;

  for (i = 0; i < la.n; i++) {
    int id = la.ids[i];
    int foc = S.acaoLinha == i;
    if (id == ACT_DATA) {
      float bw1 = plrui_botao_largura("Mudar data (-1 dia)", "pl_chevron-left");
      float bw2 = plrui_botao_largura("+1 dia", "aj_chevron-right");
      int okMais = podeMudarDataMais(&S.folhaEnt);
      plrui_botao(px, y, "Mudar data (-1 dia)", "pl_chevron-left",
                  foc && S.acaoCol == 0 ? 1.0f : 0.0f, a);
      plrui_botao(px + bw1 + 12.0f, y, "+1 dia", "aj_chevron-right",
                  foc && S.acaoCol == 1 && okMais ? 1.0f : 0.0f, okMais ? a : 0.45f * a);
      if (ptr) {
        ponteiro_alvo(px, y, bw1, 60.0f, ptrAcaoFocar, ptrAcaoExec, ACT_DATA, -1);
        if (okMais) ponteiro_alvo(px + bw1 + 12.0f, y, bw2, 60.0f, ptrAcaoFocar, ptrAcaoExec, ACT_DATA, 1);
      }
      y += 74.0f;
    } else if (id == ACT_RETOMAR) {
      char rot[16], lbl[64];
      float bw;
      dormiu_rotulo(S.folhaEnt.dormiuSeg, rot, sizeof rot);
      snprintf(lbl, sizeof lbl, i18n("Retomar de ~%s"), rot);
      bw = (float)txt_largura(TXT_G21B, lbl) + 56.0f + 34.0f;
      GfxRect br = { px, y, fminf(pw, bw), 60.0f };
      if (foc) plrui_pilula_foco(br, a);
      else plrui_botao_repouso(br, a);
      {
        int ink = foc ? plrui_tinta() : 225;
        float ik = (float)ink / 255.0f;
        gfx_icone((GfxRect){ br.x + 28.0f, br.y + 19.0f, 22.0f, 22.0f }, "aj_rotate-ccw-clock", ik, ik, ik, a);
        txt_desenhar_alpha(txt_linha_corta_bruta(TXT_G21B, lbl, ink, ink, ink, 255, br.w - 72.0f),
                           br.x + 62.0f, br.y + 17.0f, a);
      }
      if (ptr) ponteiro_alvo(br.x, br.y, br.w, br.h, ptrAcaoFocar, ptrAcaoExec, ACT_RETOMAR, 0);
      y += 74.0f;
    } else if (id == ACT_NAO_DORMI) {
      float bw = plrui_botao_largura("Marcar como \"Não dormi\"", "aj_moon");
      plrui_botao(px, y, "Marcar como \"Não dormi\"", "aj_moon", foc ? 1.0f : 0.0f, a);
      if (ptr) ponteiro_alvo(px, y, bw, 60.0f, ptrAcaoFocar, ptrAcaoExec, ACT_NAO_DORMI, 0);
      y += 74.0f;
    } else if (id == ACT_APAGAR) {
      GfxRect ar = { px, y, pw, 98.0f };
      plrui_material_plano(ar, 18.0f, a);
      if (foc) plrui_linha_foco(ar, 18.0f, a);
      gfx_icone((GfxRect){ ar.x + 20.0f, ar.y + 18.0f, 24.0f, 24.0f }, "aj_trash-2",
                0.94f, 0.42f, 0.42f, a);
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_NOME, "Apagar só do Diário",
                                         243, 210, 210, 255, pw - 74.0f),
                         ar.x + 56.0f, ar.y + 16.0f, a);
      txt_bloco_corta(T21_SUPPORT,
                      "Remove apenas este registro do Diário. Não desmarca como assistido na conta, Trakt ou Simkl.",
                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, ar.x + 56.0f, ar.y + 46.0f,
                      pw - 74.0f, 22.0f, T21_TEXT_SECONDARY * a, 2);
      if (ptr) ponteiro_alvo(ar.x, ar.y, ar.w, ar.h, ptrAcaoFocar, ptrAcaoExec, ACT_APAGAR, 0);
      y += 112.0f;
    } else if (id == ACT_FECHAR) {
      float bw = plrui_botao_largura("Fechar", NULL);
      plrui_botao(px, r.y + r.h - T21_SHEET_PAD - 60.0f, "Fechar", NULL, foc ? 1.0f : 0.0f, a);
      if (ptr) ponteiro_alvo(px, r.y + r.h - T21_SHEET_PAD - 60.0f, bw, 60.0f,
                             ptrAcaoFocar, ptrAcaoExec, ACT_FECHAR, 0);
    }
  }
}

static void desenharLinhaSync(float x, float y, float w, const char *ico,
                              const char *nome, const char *estado, float a) {
  GfxRect sr = { x, y, w, 74.0f };
  plrui_material_plano(sr, 18.0f, a);
  gfx_icone((GfxRect){ x + 20.0f, y + 23.0f, 28.0f, 28.0f }, ico, 0.90f, 0.90f, 0.92f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_NOME, nome, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w * 0.45f),
                     x + 64.0f, y + 22.0f, a);
  {
    TxtLinha el = txt_linha_corta_bruta(TXT_ILHA_SUB, estado, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w * 0.50f);
    txt_desenhar_alpha(el, x + w - 22.0f - (float)el.w, y + (sr.h - (float)el.h) * 0.5f,
                       T21_TEXT_SECONDARY * a);
  }
}

static void desenharFolhaSync(float a, int ptr) {
  DiarioNuvemStatus st;
  char stCofre[128], stTrakt[64], stSimkl[64];
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
  int disp = st.disponivel && st.ligado && !st.sincronizando;
  if (!disp && S.syncFoco == 0) S.syncFoco = 1;

  float mh = disp ? 448.0f : 292.0f;
  GfxRect r = { (NV_TELA_W - MODAL21_PERGUNTA_W) * 0.5f, (NV_TELA_H - mh) * 0.5f,
                MODAL21_PERGUNTA_W, mh };
  float px = r.x + 32.0f, pw = r.w - 64.0f;

  if (!st.disponivel) snprintf(stCofre, sizeof stCofre, "%s", i18n("Indisponível"));
  else if (!st.ligado) snprintf(stCofre, sizeof stCofre, "%s", i18n("Desligado"));
  else if (st.erro) snprintf(stCofre, sizeof stCofre, "%s", i18n("Erro"));
  else if (st.sincronizando) snprintf(stCofre, sizeof stCofre, "%s", i18n("Sincronizando…"));
  else if (st.pendentes > 0) snprintf(stCofre, sizeof stCofre, "%s · %d", i18n("Ligado"), st.pendentes);
  else snprintf(stCofre, sizeof stCofre, "%s", i18n("Em dia"));

  if (trakt_ativo()) {
    if (trakt_recusada() || trakt_sessao_e_morta()) snprintf(stTrakt, sizeof stTrakt, "%s", i18n("Erro"));
    else snprintf(stTrakt, sizeof stTrakt, "%s", i18n("Conectado"));
  } else if (trakt_aguardando()) snprintf(stTrakt, sizeof stTrakt, "%s", i18n("Sincronizando…"));
  else snprintf(stTrakt, sizeof stTrakt, "%s", i18n("Desconectado"));

  if (simkl_ativo()) snprintf(stSimkl, sizeof stSimkl, "%s", i18n("Conectado"));
  else if (simkl_aguardando()) snprintf(stSimkl, sizeof stSimkl, "%s", i18n("Sincronizando…"));
  else snprintf(stSimkl, sizeof stSimkl, "%s", i18n("Desconectado"));

  if (ptr) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, ptrFecharFolha, 0, 0);
  }
  modal21_desenhar_fundo((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, r, (float)NV_R_ISLAND_MODAL, a);
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);

  float y = modal21_cabecalho_relogio(r, 32.0f, r.y + 32.0f, i18n("Sincronização do Diário"), a);
  if (disp) {
    desenharLinhaSync(px, y, pw, "aj_cloud", i18n("Cofre na nuvem"), stCofre, a);
    y += 82.0f;
    desenharLinhaSync(px, y, pw, "aj_shield-check", "Trakt", stTrakt, a);
    y += 82.0f;
    desenharLinhaSync(px, y, pw, "aj_shield-check", "Simkl", stSimkl, a);
  } else {
    const char *msg = st.sincronizando
      ? i18n("A sincronização já está em andamento. Seu diário continua salvo aqui.")
      : !st.disponivel
        ? i18n("Sincronização indisponível no momento. Seu diário continua salvo aqui.")
        : i18n("Sincronização na nuvem desligada. Seu diário continua salvo aqui.");
    TxtLinha lm = txt_linha_corta(TXT_PAPEL_BODY_L, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, pw);
    txt_desenhar_alpha(lm, px, y, a * GFX_TOK_A(NV_C_GLASS_FG_88));
    y += (float)lm.h + 14.0f;
    {
      char sub[256];
      snprintf(sub, sizeof sub, "%s: %s", i18n("Cofre na nuvem"), stCofre);
      TxtLinha ls = txt_linha_corta(TXT_PAPEL_CAPTION, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, pw);
      txt_desenhar_alpha(ls, px, y, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    }
  }

  {
    const char *rSync = i18n("Sincronizar agora");
    const char *rFechar = i18n("Fechar");
    float by = r.y + r.h - 32.0f - MODAL21_BOTAO_H;
    float natW[2] = { modal21_botao_largura(rSync, disp ? "aj_rotate-ccw-clock" : NULL),
                      modal21_botao_largura(rFechar, NULL) };
    float outW[2] = { natW[0], natW[1] };
    modal21_botoes_dividir(pw, 2, natW, outW);
    modal21_botao((GfxRect){ px, by, outW[0], MODAL21_BOTAO_H }, rSync,
                  disp ? "aj_rotate-ccw-clock" : NULL,
                  disp && S.syncFoco == 0,
                  disp ? MODAL21_BTN_NORMAL : MODAL21_BTN_DESABILITADO, a);
    modal21_botao((GfxRect){ px + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H }, rFechar,
                  NULL, S.syncFoco == 1, MODAL21_BTN_NORMAL, a);
    if (ptr) {
      if (disp) ponteiro_alvo(px, by, outW[0], MODAL21_BOTAO_H, ptrSyncFocar, ptrSyncAtivar, 0, 0);
      ponteiro_alvo(px + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H, ptrSyncFocar, ptrSyncAtivar, 1, 0);
    }
  }
}

static void desenharFolha(float a) {
  float fa = anim_suave(S.folhaAnim) * a;
  int ptr = S.aberto && S.folha != FOLHA_NADA && S.folhaAnim > 0.5f;
  if (fa <= 0.002f || S.folha == FOLHA_NADA) return;
  if (S.folha == FOLHA_SYNC) {
    desenharFolhaSync(fa, ptr);
    return;
  }
  if (ajustes_vidro()) {
    gfx_vidro_camada = 1;
    gfx_vidro((GfxRect){ -8, -8, NV_TELA_W + 16, NV_TELA_H + 16 }, 0.0f,
              GFX_VIDRO_PAINEL, 0.0f, T21_VEIL_BLUR, fa);
    gfx_vidro_camada = 0;
    gfx_vidro_cobrir();
  } else {
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
            GFX_TOK_RGB(NV_C_VEU_TELA_SOLIDO), GFX_TOK_A(NV_C_VEU_TELA_SOLIDO) * fa);
  }
  if (ptr) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFecharFolha, 0, 0);
  }
  if (S.folha == FOLHA_NOTA) desenharFolhaNota(fa, ptr);
  else if (S.folha == FOLHA_ACOES) desenharFolhaAcoes(fa, ptr);
}

void diarioui_desenhar(Uint32 agora) {
  float a = anim_suave(S.entrada);
  Geo g;
  int ptrMain;
  (void)agora;
  if (!S.aberto && S.entrada <= 0.002f) return;
  TXT_INI();
  calcularGeo(&g);

  // Fundo #0D0D0D + brilho ambiente corviva
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.051f, 0.051f, 0.051f, a);
  gfx_luz_canto((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f,
                NV_TELA_W * 0.25f, NV_TELA_H * 0.32f, NV_TELA_W * 0.72f,
                S.ambR, S.ambG, S.ambB, 0.19f * a);

  ptrMain = S.aberto && S.folha == FOLHA_NADA && a > 0.5f;
  desenharCabecalho(&g, a, ptrMain);
  desenharFiltros(&g, a, ptrMain);
  if (S.nItens > 0) {
    desenharEditorial(&g, a, ptrMain);
    desenharMural(&g, a, ptrMain);
  } else {
    desenharVazio(&g, a, ptrMain);
  }

  {
    const char *keys[2] = { "OK", "Voltar" };
    const char *lbls[2] = { "Selecionar", "Perfil" };
    plrui_dicas(keys, lbls, 2, g.cx + g.cw, ANC(1054.0f), 1, 0.85f * a);
  }

  if (S.folha != FOLHA_NADA || S.folhaAnim > 0.002f) desenharFolha(a);
  TXT_FIM();
}

// ------------------------------------------------------------------ testes

int diarioui_teste_sync_foco(void) { return S.syncFoco; }
int diarioui_teste_sync_disponivel(void) { return syncDisponivel(); }

#ifdef NV_DIARIOUI_TEST
int diarioui_teste_n(void) { return S.nItens; }
int diarioui_teste_item(int i, DiarioEntrada *s) {
  if (!S.itens || i < 0 || i >= S.nItens) return 0;
  if (s) *s = S.itens[i];
  return 1;
}
void diarioui_teste_mes(int *ano, int *mes) {
  if (ano) *ano = S.ano;
  if (mes) *mes = S.mes;
}
int diarioui_teste_filtro(void) { return S.filtro; }
int diarioui_teste_pagina(void) { return S.pagina; }
int diarioui_teste_paginas_total(void) { return paginasTotal(S.nItens); }
int diarioui_teste_folha(void) { return S.folha; }
int diarioui_teste_zona(int *foco) { if (foco) *foco = S.focoIdx; return S.zona; }
int diarioui_teste_mural_sel(void) { return S.muralSel; }
int diarioui_teste_filtro_contagem(int f) { return (f >= 0 && f < DF_N) ? S.nFiltro[f] : 0; }
unsigned diarioui_teste_alternar_tag(unsigned tags, int idx, int lim) {
  return alternarTagComLimite(tags, idx, lim);
}
int diarioui_teste_acoes_folha(int *ids, int max) {
  ListaAcoes la;
  int i;
  montarAcoesFolha(&S.folhaEnt, &la);
  for (i = 0; i < la.n && i < max; i++) ids[i] = la.ids[i];
  return la.n;
}
#endif
