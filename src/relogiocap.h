// A CAPSULA DO RELOGIO, uma medida so no app inteiro (D21 do DESIGN.md; dono,
// 22/12: "a ilha do relogio nao ta com padrao de tamanho em todas as partes").
// Topo 31, 64 de alto, borda direita em 1872; 22 | hora 22/500 centrada numa
// vaga de 60 | 21 | avatar 36 | 22, sem fio (dono, 24/12: a Ilha compacta). A
// vaga e fixa porque os algarismos nao tem a mesma largura: sem ela a capsula
// mudava de tamanho a cada minuto. Quem desenha a hora na TV (a ilha, o
// player, o Guia, as folhas) usa ESTAS medidas; nenhuma tela tem as suas.
#ifndef NV_RELOGIOCAP_H
#define NV_RELOGIOCAP_H
#include "gfx.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "text.h"
#include <math.h>

#define REL_TOPO     31.0f
#define REL_H        64.0f
#define REL_YC       (REL_TOPO + REL_H * 0.5f)
#define REL_MARGEM_D 48.0f
#define REL_PAD      22.0f
#define REL_VAGA     60.0f
#define REL_GAP      10.0f
#define REL_FIO      0.0f      // sem fio desde 24/12
#define REL_AV       36.0f
#define REL_COLA     (REL_GAP + 1.0f + REL_GAP + REL_AV)          // do fim da vaga ao fim do avatar
#define REL_W        (REL_PAD + REL_VAGA + REL_COLA + REL_PAD)    // a capsula em repouso (161)

// Fora da TV a hora continua em 21/500 numa vaga de 64.
static inline TxtEstilo rel_estilo(void) { return layout_tv_ativo() ? TXT_CB_22M : TXT_PAPEL_BODY; }

// A vaga de uma hora de largura w: 60, ou mais no formato de 12 h.
static inline float rel_vaga(float w) { return fmaxf(layout_tv_ativo() ? REL_VAGA : 64.0f, w); }
static inline float rel_hora_w(const char *hora) { return (float)txt_largura(rel_estilo(), hora); }
static inline float rel_largura(const char *hora) {
  return REL_PAD + rel_vaga(rel_hora_w(hora)) + REL_COLA + REL_PAD;
}
// So a hora, centrada na vaga que termina em `fim`. Devolve o comeco da vaga.
static inline float rel_so_hora(float fim, float yc, const char *hora, float a) {
  TxtLinha l = txt_linha(rel_estilo(), hora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float vaga = rel_vaga((float)l.w), x = fim - vaga;
  txt_desenhar_alpha(l, x + (vaga - (float)l.w) * 0.5f, yc - (float)l.h * 0.5f, a);
  return x;
}
static inline void rel_fio(float x, float yc, float a) {
  if (REL_FIO <= 0.0f) return;
  gfx_cor((GfxRect){ x, yc - REL_FIO * 0.5f, 1.0f, REL_FIO }, 0.0f,
          GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
}
// Hora, fio e avatar terminando em `dir` (a borda direita do AVATAR; na capsula
// e nas folhas, a borda direita da superficie menos REL_PAD). Devolve o comeco
// da vaga da hora, para o titulo parar antes dela.
static inline float rel_desenhar(float dir, float yc, const char *hora, float a) {
  if (a <= 0.002f) return dir - REL_COLA - REL_VAGA;
  menu_avatar_d21(dir - REL_AV, yc - REL_AV * 0.5f, REL_AV, a);
  rel_fio(dir - REL_AV - REL_GAP - 1.0f, yc, a);
  return rel_so_hora(dir - REL_COLA, yc, hora, a);
}
#endif
