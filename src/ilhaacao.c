// Acao feita na ilha — ver ilhaacao.h.
#include "ilhaacao.h"
#include "ilha.h"
#include "layout.h"
#include "idioma.h"
#include "tex_cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static IlhaDesfazer ultFn;
static void *ultCtx;
static char ultDesfeito[96];
static int ultAbre, pediuAbre;
static char ultAlvo[96], pediuAlvo[96], pagina[64];

int ilhaacao_tem_desfazer(void) { return ultFn != NULL; }

void ilhaacao_abrir_sessao(void) {
  free(ultCtx); ultCtx = NULL; ultFn = NULL;
  ultAbre = pediuAbre = 0;
}

void ilhaacao_pagina(const char *imdb) { snprintf(pagina, sizeof pagina, "%s", imdb ? imdb : ""); }

int ilhaacao_pediu_abrir(char *alvo, size_t tam) {
  int p = pediuAbre;
  pediuAbre = 0;
  if (p) snprintf(alvo, tam, "%s", pediuAlvo);
  return p;
}

static void botao(IlhaModal *m, const char *rotulo, const char *icone) {
  snprintf(m->botao[m->nBotoes], sizeof m->botao[0], "%s", rotulo);
  snprintf(m->botaoIcone[m->nBotoes++], sizeof m->botaoIcone[0], "%s", icone);
}

// A folha de 640: o que foi feito no cabecalho, a obra com os dados dela, e
// Desfazer · Detalhes · Fechar. Sem obra, a frase vira o titulo ao lado do icone.
static void folha(IlhaModal *m, const IlhaAcao *a) {
  const char *cab = a->cab && a->cab[0] ? a->cab : a->frase, *ic = a->icone && a->icone[0] ? a->icone : a->tipo == ILHA_ERRO ? "aj_triangle-alert" : "aj_check";
  int obra = a->titulo && a->titulo[0];
  if (!strcmp(ic, "check")) ic = "aj_check";
  snprintf(m->cabIcone, sizeof m->cabIcone, "%s", obra || a->tipo == ILHA_ERRO ? ic : "aj_check");
  snprintf(m->kicker, sizeof m->kicker, "%s", obra ? cab : a->tipo == ILHA_ERRO ? i18n("Não deu certo") : i18n("Feito"));
  snprintf(m->titulo, sizeof m->titulo, "%s", obra ? a->titulo : a->frase);
  if (a->linha) snprintf(m->linha, sizeof m->linha, "%s", a->linha);
  if (a->onde) snprintf(m->estado, sizeof m->estado, "%s", a->onde);
  if (a->fala && a->fala[0]) snprintf(m->fala, sizeof m->fala, "%s", a->fala);
  // O que a pessoa fez com um titulo leva o cartaz; a cena so quando ele falta.
  const char *arte = a->thumb && a->thumb[0] ? a->thumb : a->arte && a->arte[0] && !tex_falhou(a->arte) ? a->arte : "";
  snprintf(m->arte, sizeof m->arte, "%s", arte);
  m->midia = arte == a->thumb ? ILHA_MIDIA_CARTAZ : ILHA_MIDIA_CENA;
  if (!arte[0]) snprintf(m->icone, sizeof m->icone, "%s", a->ladrilho ? a->ladrilho : ic);
  m->vistos = a->vistos; m->total = a->total;
  if (a->faltaTitulo) snprintf(m->faltaTitulo, sizeof m->faltaTitulo, "%s", a->faltaTitulo);
  if (a->faltaArte) snprintf(m->faltaArte, sizeof m->faltaArte, "%s", a->faltaArte);
  if (ultFn) botao(m, i18n("Desfazer"), "aj_undo-2");
  if (ultAbre) botao(m, ultAbre == ILHAACAO_ABRE_CACA ? i18n("Ver filmes") : i18n("Detalhes"),
                     ultAbre == ILHAACAO_ABRE_CACA ? "aj_clapperboard" : "aj_info");
  botao(m, i18n("Fechar"), "aj_x");
}

void ilhaacao_feita(const IlhaAcao *a) {
  static IlhaModal m;
  if (!a || !a->frase || !a->frase[0]) return;
  free(ultCtx); ultCtx = NULL; ultFn = NULL; ultAbre = 0;
  if (layout_tv_ativo() && a->abre && a->alvo && a->alvo[0] && strcmp(pagina, "*") &&
      !(a->abre == ILHAACAO_ABRE_TITULO && !strcmp(a->alvo, pagina))) {
    ultAbre = a->abre;
    snprintf(ultAlvo, sizeof ultAlvo, "%s", a->alvo);
  }
  if (a->desfazer) {
    if (a->ctx && a->ctxN) {
      ultCtx = malloc(a->ctxN);
      if (ultCtx) { memcpy(ultCtx, a->ctx, a->ctxN); ultFn = a->desfazer; }
    } else ultFn = a->desfazer;
  }
  snprintf(ultDesfeito, sizeof ultDesfeito, "%s", a->desfeito ? a->desfeito : i18n("Desfeito"));
  memset(&m, 0, sizeof m);
  m.tipo = a->tipo;
  m.voltarMantem = a->voltarMantem && ultFn != NULL;
  if (layout_tv_ativo()) folha(&m, a);
  else {
    snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Feito"));
    snprintf(m.titulo, sizeof m.titulo, "%s", a->titulo && a->titulo[0] ? a->titulo : a->frase);
    if (a->titulo && a->titulo[0]) snprintf(m.linha, sizeof m.linha, "%s", a->frase);
    if (a->onde) snprintf(m.nota, sizeof m.nota, "%s", a->onde);
    if (a->arte && a->arte[0] && !tex_falhou(a->arte)) {
      snprintf(m.arte, sizeof m.arte, "%s", a->arte);
      tex_obter_larg(a->arte, 480.0f);   // aquece: o modal abre depois do voo
    } else if (a->thumb && a->thumb[0]) snprintf(m.arte, sizeof m.arte, "%s", a->thumb);
    else snprintf(m.icone, sizeof m.icone, "%s", a->icone && a->icone[0] ? a->icone : "check");
    if (ultFn) botao(&m, i18n("Desfazer"), "aj_rotate-cw");
    botao(&m, i18n("Ok"), "");
  }
  ilha_acao(a->icone, a->frase, a->tipo, a->voar ? a->thumb : NULL, NULL, &m);
}

void ilhaacao_botao(int qual) {
  if (qual == 1 && ultFn) {
    IlhaDesfazer fn = ultFn;
    void *c = ultCtx;
    ultFn = NULL; ultCtx = NULL;   // uma vez so
    fn(c);
    free(c);
    ilha_acao("aj_rotate-cw", ultDesfeito, ILHA_INFO, NULL, NULL, NULL);
  } else if (layout_tv_ativo()) {
    int abrir = ultAbre && qual == (ultFn ? 2 : 1) ? ultAbre : 0;
    ilhaacao_abrir_sessao();
    if (abrir) { pediuAbre = abrir; snprintf(pediuAlvo, sizeof pediuAlvo, "%s", ultAlvo); }
  }
}
