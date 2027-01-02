// A CAPSULA DO RELOGIO, uma medida so no app inteiro (D21 do DESIGN.md). Tamanho
// escolhido pelo dono em 25/12/2026 (opcao "A"), no lugar dos 189 x 64 de 22/12.
// Topo 35, 56 de alto, borda direita em 1872; 18 | hora 24/500 centrada numa
// vaga de 68 | 11 | fio 1 x 18 | 11 | avatar 28 | 18. A vaga e fixa porque os
// algarismos nao tem a mesma largura: sem ela a capsula mudava de tamanho a cada
// minuto. Quem desenha a hora na TV (a ilha, o player, o Guia, as folhas) usa
// ESTAS medidas; nenhuma tela tem as suas.
// As folhas que nascem dela tem o topo em 31, 4 px acima: rel_linha() da a linha
// da hora em qualquer ponto do caminho, e ela nao sai de REL_YC.
#ifndef NV_RELOGIOCAP_H
#define NV_RELOGIOCAP_H
#include "ajustes.h"
#include "gfx.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "text.h"
#include <math.h>

#define REL_TOPO     35.0f
#define REL_H        56.0f
#define REL_YC       (REL_TOPO + REL_H * 0.5f)
#define REL_MARGEM_D 48.0f
#define REL_PAD      18.0f
#define REL_VAGA     68.0f
#define REL_GAP      11.0f
#define REL_FIO      18.0f
#define REL_AV       28.0f
#define REL_DIR      (NV_TELA_W - REL_MARGEM_D - REL_PAD)          // a borda direita do avatar (1854)
#define REL_COLA     (REL_GAP + 1.0f + REL_GAP + REL_AV)          // do fim da vaga ao fim do avatar
#define REL_W        (REL_PAD + REL_VAGA + REL_COLA + REL_PAD)    // a capsula em repouso (155)

// O peso e do dono: Ajustes > Movimento e relogio > "Números do relógio" (500 ou
// 700, no mesmo tamanho e na mesma vaga). Fora da TV a hora continua em 21/500
// numa vaga de 64.
static inline TxtEstilo rel_estilo(void) { return !layout_tv_ativo() ? TXT_PAPEL_BODY : ajustes_relogio_negrito() ? TXT_V2_LN_B : TXT_V2_LN; }

// A linha da hora numa superficie de topo `y`: 28 na capsula, 32 na folha, e o
// meio do caminho enquanto uma vira a outra.
static inline float rel_linha_de(float y, float topo) { return y + REL_H * 0.5f + fminf(fabsf(y - topo), 4.0f); }
// Com a interface menor o repouso segue no mesmo pixel real, que na camada e
// REL_TOPO / fator. Quem mede em 1080p e soma o deslocamento depois usa rel_linha_de.
static inline float rel_linha(float y) {
  float t = gfx_escala_txt();
  return rel_linha_de(y, t < 1.0f && gfx_escala() != 1.0f ? REL_TOPO / t : REL_TOPO);
}

// A vaga de uma hora de largura w: 68, ou mais no formato de 12 h. As horas de 24 h
// mais largas passam um pouco (00:00 mede 70 em 500 e 74 em 700): centradas, elas
// entram na folga dos lados e a capsula fica em 155 o dia todo.
#define REL_SOBRA 8.0f
static inline float rel_vaga(float w) {
  float v = layout_tv_ativo() ? REL_VAGA : 64.0f;
  return w <= v + (layout_tv_ativo() ? REL_SOBRA : 0.0f) ? v : w;
}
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
