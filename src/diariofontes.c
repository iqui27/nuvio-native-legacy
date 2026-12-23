// FONTES DO DIARIO (diariofontes.h).
#include "diariofontes.h"
#include "diario.h"
#include "diarionomes.h"
#include "dormiu.h"
#include "farolsinal.h"
#include "contalib.h"
#include "corviva.h"
#include "perfis.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifndef DIARIOFONTES_CONTA_RETRY_S
#define DIARIOFONTES_CONTA_RETRY_S 30
#endif
#ifndef DIARIOFONTES_PLAYER_RETRY_S
#define DIARIOFONTES_PLAYER_RETRY_S 5
#endif

static struct {
  int ativo;
  char id[DIARIO_ID_MAX];
  char tipo;
  int t, e;
  long tmdb;                // o que o catalogo sabia (0 = ainda sem detalhe)
  double seg;               // tocado neste episodio
  short hora;               // dia*24+hora local do inicio deste episodio
  int gravado;              // a vez deste episodio ja foi ao diario
  long long tentarDepois;   // backoff depois de recusa de destino
  long long quando;         // primeiro instante em que concluiu
  double dur;
} P;

int diariofontes_ano(const char *m) {
  int i, a = 0;
  if (!m) return 0;
  for (i = 0; i < 4; i++) { if (m[i] < '0' || m[i] > '9') return 0; a = a * 10 + (m[i] - '0'); }
  return (a >= 1870 && a <= 2200) ? a : 0;
}

static char diarioTipoDe(const char *tipo, int t, int e) {
  if (tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "show") || !strcmp(tipo, "s")))
    return DIARIO_SERIE;
  if (e > 0 || t > 0) return DIARIO_SERIE;
  if (tipo && (!strcmp(tipo, "movie") || !strcmp(tipo, "m")))
    return DIARIO_FILME;
  return 0;
}

void diariofontes_nome(const CatItem *ci) {
  if (!ci || !ci->imdb[0] || !ci->titulo[0]) return;
  diario_nome_definir_tipo(ci->imdb,
                           diarioTipoDe(ci->tipo, ci->temporada ? ci->temporada : ci->nTemporadas, ci->episodio),
                           ci->titulo, diariofontes_ano(ci->meta), ci->poster);
}

void diariofontes_marcar_manual(const char *id, const char *tipo, int t, int e,
                                const char *titulo, int ano, const char *poster) {
  char base[DIARIO_ID_MAX];
  int t2 = 0, e2 = 0;
  DiarioEntrada d;
  if (!id || !id[0]) return;
  diario_separar_id(id, base, sizeof base, &t2, &e2);
  if (!base[0]) return;
  if (!t && !e) { t = t2; e = e2; }
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", base);
  d.tipo = ((tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "show") || !strcmp(tipo, "s"))) || t || e)
           ? DIARIO_SERIE : DIARIO_FILME;
  if (titulo && titulo[0]) diario_nome_definir_tipo(base, diarioTipoDe(tipo, t, e), titulo, ano, poster);
  d.temporada = (short)t;
  d.episodio = (short)e;
  d.origem = DIARIO_ORIG_MANUAL;
  d.flags = DIARIO_F_DATA_APROX;
  d.hora = -1;
  d.quando = (long long)time(NULL);
  diario_adicionar(0, &d);
}

static short horaAgora(void) {
  time_t t = time(NULL);
  struct tm tmv;
  localtime_r(&t, &tmv);
  return (short)(tmv.tm_wday * 24 + tmv.tm_hour);
}

static unsigned corDaCena(void) {
  CorvivaPaleta p;
  memset(&p, 0, sizeof p);
  if (!corviva_cena_paleta(&p)) return 0;
  { int r = (int)(p.acento[0] * 255.0f + 0.5f), g = (int)(p.acento[1] * 255.0f + 0.5f),
        b = (int)(p.acento[2] * 255.0f + 0.5f);
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    return (unsigned)((r << 16) | (g << 8) | b); }
}

static void gravarVez(int forcar) {
  DiarioEntrada d;
  long long agora;
  if (!P.ativo || P.gravado || !P.id[0]) return;
  agora = (long long)time(NULL);
  if (!forcar && agora < P.tentarDepois) return;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", P.id);
  d.tipo = P.tipo;
  d.temporada = (short)P.t; d.episodio = (short)P.e;
  d.origem = DIARIO_ORIG_PLAYER;
  if (!P.quando) P.quando = agora;
  d.quando = P.quando;
  d.seg = (int)(P.seg + 0.5);
  d.hora = P.hora;
  d.cor = corDaCena();
  d.durSeg = (int)(P.dur + 0.5);
  // So marca a reproducao como entregue quando o Diario aceitou/fundiu.
  // Se o destino esta cheio ou incerto, manter gravado=0 permite a saida do
  // player (ou outra conclusao ainda em tela) tentar de novo em vez de perder
  // silenciosamente a vez assistida.
  if (diario_adicionar(0, &d) >= 0) {
    P.gravado = 1;
    P.tentarDepois = 0;
  } else {
    P.tentarDepois = agora + DIARIOFONTES_PLAYER_RETRY_S;
  }
}

void diariofontes_player_passo(const CatItem *ci, int t, int e, double pos, double dur,
                               int tocando, int concluiu, float dt) {
  char id[DIARIO_ID_MAX];
  char tipo;
  if (!ci || !ci->imdb[0]) return;
  diario_separar_id(ci->imdb, id, sizeof id, NULL, NULL);
  tipo = (!strcmp(ci->tipo, "series") || !strcmp(ci->tipo, "show") || t > 0 || e > 0) ? DIARIO_SERIE : DIARIO_FILME;
  if (!P.ativo || strcmp(P.id, id) || P.tipo != tipo || P.t != t || P.e != e) {
    memset(&P, 0, sizeof P);
    P.ativo = 1;
    snprintf(P.id, sizeof P.id, "%s", id);
    P.tipo = tipo; P.t = t; P.e = e;
    P.tmdb = ci->tmdb;
    P.hora = horaAgora();
    if (ci->titulo[0])
      diario_nome_definir_tipo(ci->imdb, tipo, ci->titulo, diariofontes_ano(ci->meta), ci->poster);
  }
  P.dur = dur;
  if (tocando && dt > 0 && dt < 5) P.seg += dt;
  if (concluiu) gravarVez(0);
  dormiu_player_passo(id, tipo, t, e, pos, dur, tocando, concluiu, dt);
}

void diariofontes_player_saiu(double pos, double dur, int concluiu) {
  if (P.ativo && concluiu) { if (dur > 0) P.dur = dur; gravarVez(1); }
  dormiu_player_saiu(pos, dur, concluiu);
  // O Farol ouve a saida: o que nao concluiu pode ser abandono cedo (sono e
  // falha de fonte ja sao filtrados la dentro). DEPOIS do dormiu, para a
  // suspeita de sono desta sessao ja existir quando o sinal julgar.
  farolsinal_saida(P.id, P.tipo, P.t, P.e, P.tmdb, pos, dur, concluiu);
  P.ativo = 0;
}

// ------------------------------------------------------------------- conta

#define DIARIOFONTES_NOMES_QUADRO 48
void diariofontes_passo(void) {
  static unsigned revCat, revCatCont, revVista;
  static int nomeCursor, nomesFaltam;
  static int nLibUlt = -1, perfilVisto = -1, perfilImportado = -1, perfilBloqueado = -1;
  static long long importacaoBloqueadaAte;
  unsigned rCat = cat_revisao_itens(), rCont = cat_revisao_conteudo();
  unsigned rev = contalib_vistos_revisao();
  int nLib = contalib_n();
  int perfil = perfis_ativo(), n, i, k = 0;
  static DiarioEntrada lote[512];
  // Nomes do catalogo ja carregado (Continue Watching, fileiras da Home, busca).
  // Em fatias: o catalogo muda varias vezes por segundo na entrada da Home, e
  // reler centenas de titulos no mesmo quadro segurava o desenho. A volta e
  // circular: mudanca nova pede outra volta inteira sem recomecar do primeiro.
  if (rCat != revCat || rCont != revCatCont) {
    revCat = rCat; revCatCont = rCont;
    nomesFaltam = cat_n();
  }
  if (nomesFaltam > 0) {
    int nc = cat_n();
    if (nomesFaltam > nc) nomesFaltam = nc;
    for (i = 0; i < DIARIOFONTES_NOMES_QUADRO && nomesFaltam > 0; i++, nomesFaltam--) {
      if (nomeCursor >= nc) nomeCursor = 0;
      diariofontes_nome(cat_item(nomeCursor++));
    }
  }
  // Nomes da biblioteca da conta: de graca, ja estao na memoria.
  if (nLib != nLibUlt || perfil != perfilVisto) {
    nLibUlt = nLib;
    perfilVisto = perfil;
    for (i = 0; i < nLib; i++) {
      const ContaLibItem *it = contalib_item(i);
      if (it && it->titulo[0])
        diario_nome_definir_tipo(it->id, diarioTipoDe(it->tipo, 0, 0),
                                 it->titulo, diariofontes_ano(it->meta), it->poster);
    }
  }
  {
    long long agora = (long long)time(NULL);
    int falha = 0;
    if ((rev == revVista && perfil == perfilImportado) ||
        (perfil == perfilBloqueado && agora < importacaoBloqueadaAte)) return;
    n = contalib_n_vistos();
    if (n <= 0) {
      revVista = rev; perfilImportado = perfil;
      if (perfil == perfilBloqueado) { perfilBloqueado = -1; importacaoBloqueadaAte = 0; }
      return;
    }
    for (i = 0; i < n; i++) {
      const ContaVisto *v = contalib_visto(i);
      DiarioEntrada *d;
      if (!v || !v->id[0] || v->vistoMs <= 0) continue;   // sem data nao vira entrada
      d = &lote[k++];
      memset(d, 0, sizeof *d);
      snprintf(d->id, sizeof d->id, "%s", v->id);
      d->tipo = (!strcmp(v->tipo, "series") || !strcmp(v->tipo, "show") || v->temporada || v->episodio) ? DIARIO_SERIE : DIARIO_FILME;
      d->temporada = (short)v->temporada; d->episodio = (short)v->episodio;
      d->origem = DIARIO_ORIG_CONTA;
      d->quando = v->vistoMs / 1000;
      d->hora = -1;
      // A conta guarda o instante da MARCA: para quem marcou a serie inteira de
      // uma vez, nao e quando viu. A tela diz "data aproximada".
      d->flags = DIARIO_F_DATA_APROX;
      if (k == (int)(sizeof lote / sizeof lote[0])) {
        if (diario_adicionar_lote(0, lote, k) < 0) falha = 1;
        k = 0;
      }
    }
    if (k && diario_adicionar_lote(0, lote, k) < 0) falha = 1;
    if (!falha) {
      revVista = rev; perfilImportado = perfil;
      if (perfil == perfilBloqueado) { perfilBloqueado = -1; importacaoBloqueadaAte = 0; }
    } else {
      // Revisao da conta so e consumida depois que todos os lotes entram. Um
      // destino temporariamente bloqueado volta a tentar sem esperar nova
      // revisao externa; lotes parciais sao idempotentes na fusao.
      perfilBloqueado = perfil;
      importacaoBloqueadaAte = agora + DIARIOFONTES_CONTA_RETRY_S;
    }
  }
}
