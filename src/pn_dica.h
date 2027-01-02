// pn_dica.h — Balão de dica ancorado numa peça da tela (PR 15 · prancha 7edb5875).
// Usa a mesma superfície de vidro e ponta de 18 px de pn_menu.h.
// Uma vez só por dica (dados_gravar, como pipintro.c), um balão por vez, nunca pega foco.
#ifndef NV_PN_DICA_H
#define NV_PN_DICA_H
#include "dados.h"
#include "pn_menu.h"
#include <stdlib.h>

#define PN_DICA_MAX_W      520.0f
#define PN_DICA_ATRASO_MS  900u
#define PN_DICA_FICA_MS   6000u

typedef struct {
  int estado;          // 0=inativo, 1=aguardando 900ms, 2=visivel, 3=recolhendo
  char chave[48];
  char icone[48];
  char titulo[96];
  char frase[192];
  GfxRect ancora;
  Uint32 tIni;
  int gravado;
} PnDica;

static PnDica pnDicaAtual;

static inline int pn_dica_vista(const char *chave) {
  char arq[80], *s;
  if (!chave || !chave[0]) return 1;
  snprintf(arq, sizeof arq, "dica-%s.txt", chave);
  s = dados_ler(arq);
  if (!s) return 0;
  free(s);
  return 1;
}

static inline void pn_dica_marcar(const char *chave) {
  char arq[80];
  if (!chave || !chave[0]) return;
  snprintf(arq, sizeof arq, "dica-%s.txt", chave);
  dados_gravar(arq, "1\n");
}

// Um balão por vez. Se a dica já foi vista, ignora.
static inline void pn_dica_armar(const char *chave, const char *icone, const char *titulo,
                                 const char *frase, GfxRect ancora, Uint32 agora) {
  if (!chave || !chave[0] || pnDicaAtual.estado != 0) return;
  if (pn_dica_vista(chave)) return;
  memset(&pnDicaAtual, 0, sizeof pnDicaAtual);
  pnDicaAtual.estado = 1;
  snprintf(pnDicaAtual.chave, sizeof pnDicaAtual.chave, "%s", chave);
  snprintf(pnDicaAtual.icone, sizeof pnDicaAtual.icone, "%s", icone ? icone : "aj_layers");
  snprintf(pnDicaAtual.titulo, sizeof pnDicaAtual.titulo, "%s", titulo ? titulo : "");
  snprintf(pnDicaAtual.frase, sizeof pnDicaAtual.frase, "%s", frase ? frase : "");
  pnDicaAtual.ancora = ancora;
  pnDicaAtual.tIni = agora ? agora : 1u;
}

static inline void pn_dica_atualizar_ancora(const char *chave, GfxRect ancora) {
  if (pnDicaAtual.estado && chave && !strcmp(pnDicaAtual.chave, chave) && ancora.w > 0.0f)
    pnDicaAtual.ancora = ancora;
}

// Qualquer tecla recolhe o balão sem consumir o evento.
static inline void pn_dica_fechar(Uint32 agora) {
  if (pnDicaAtual.estado == 1) {
    pnDicaAtual.estado = 0;
  } else if (pnDicaAtual.estado == 2) {
    pnDicaAtual.estado = 3;
    pnDicaAtual.tIni = agora ? agora : 1u;
  }
}

static inline void pn_dica_desenhar(Uint32 agora, int reduzido) {
  PnDica *d = &pnDicaAtual;
  if (d->estado == 0 || d->ancora.w <= 0.0f) return;

  if (d->estado == 1) {
    if (agora - d->tIni < PN_DICA_ATRASO_MS) return;
    d->estado = 2;
    d->tIni = agora ? agora : 1u;
    if (!d->gravado) { pn_dica_marcar(d->chave); d->gravado = 1; }
  }

  float ms = (float)(agora - d->tIni);
  float tEsc = 1.0f, op = 1.0f;
  if (d->estado == 2) {
    if (ms >= (float)PN_DICA_FICA_MS) {
      d->estado = 3;
      d->tIni = agora ? agora : 1u;
      ms = 0.0f;
    } else {
      tEsc = reduzido ? 1.0f : pn_balao_mola(ms / PN_MENU_ABRIR_MS);
      op   = reduzido ? 1.0f : pn_balao_mola(ms / PN_MENU_OP_IN_MS);
    }
  }
  if (d->estado == 3) {
    if (reduzido || ms >= PN_MENU_FECHAR_MS) { d->estado = 0; return; }
    tEsc = 1.0f - pn_balao_mola(ms / PN_MENU_FECHAR_MS);
    op   = 1.0f - pn_balao_mola(ms / PN_MENU_OP_OUT_MS);
  }
  if (op <= 0.004f) return;

  // Medidas da prancha 7edb5875: largura até 520, padding 22 26 24 22, ícone 48, título 22/600, frase 19
  float w = PN_DICA_MAX_W;
  float txOff = 22.0f + 48.0f + 16.0f;
  float tw = w - txOff - 26.0f;
  TxtLinha tl = txt_linha_corta_bruta(TXT_VOD_22B, d->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
  float fraseH = d->frase[0] ? 54.0f : 0.0f;
  float h = 22.0f + (float)tl.h + (d->frase[0] ? 8.0f + fraseH : 0.0f) + 24.0f;
  if (h < 96.0f) h = 96.0f;

  float pontaX = d->ancora.x + d->ancora.w * 0.5f;
  float x = d->ancora.x;
  if (x + w > NV_TELA_W - 104.0f) x = d->ancora.x + d->ancora.w - w;
  if (x < 96.0f) x = 96.0f;
  float y = d->ancora.y + d->ancora.h + 14.0f;

  GfxRect panel = { x, y, w, h };
  float esc = anim_mistura(0.86f, 1.0f, tEsc);
  float dy  = anim_mistura(-8.0f, 0.0f, tEsc);

  gfx_transformar(pontaX, y - 10.0f, esc, 0.0f, dy);
  pn_balao_superficie(panel, pontaX, op);

  // Ícone da peça num círculo de 48 à esquerda
  GfxRect cir = { x + 22.0f, y + 22.0f, 48.0f, 48.0f };
  gfx_cor(cir, 0.5f, 1.0f, 1.0f, 1.0f, 0.10f * op);
  gfx_icone((GfxRect){ cir.x + 12.0f, cir.y + 12.0f, 24.0f, 24.0f }, d->icone, GFX_TOK_RGB(NV_C_GLASS_FG), op);

  // Título 22/600 e no máximo uma frase 19 apagada (sem botão "Entendi")
  txt_desenhar_alpha(tl, x + txOff, y + 22.0f, op);
  if (d->frase[0]) {
    txt_bloco_corta(TXT_VOD_18R, d->frase, GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                    x + txOff, y + 22.0f + (float)tl.h + 8.0f, tw, 26.0f, 0.72f * op, 2);
  }
  gfx_sem_transformar();
}
#endif
