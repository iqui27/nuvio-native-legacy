// Fluxo 11, k4vOg. A mesma caixa serve ao desenho e ao ponteiro em P1, P3 e P5a.
#ifndef NV_PLRACAO_H
#define NV_PLRACAO_H
#include "anim.h"
#include "gfx.h"
#include "movfoco.h"
#include "nv_tokens.h"
#include "plrui.h"
#include "text.h"
#include <math.h>
#include <string.h>

#define PLR_ACAO_H 60.0f
#define PLR_ACAO_BASE 136.0f
#define PLR_ACAO_TRILHO 180.0f

// F11: o mesmo degradê de borda no OSD e na pausa. Compor a camada de
// tela cheia na própria rampa mantém uma passada com dither (GFX_GRAD4).
static inline GfxRect plrVeuParadas(float w, float h, float altura, float base, float ponto, float meio, float fim,
                                    float pos[3], unsigned cor[3]) {
  float topo = fmaxf(0, h - altura);
  GfxRect r = {0, base > 0 ? 0 : topo, w, base > 0 ? h : h - topo};
  float inicio = (topo - r.y) / r.h;
  pos[0] = inicio; pos[1] = inicio + ponto * (1 - inicio); pos[2] = 1;
  cor[0] = (unsigned)lroundf(255 * base);
  cor[1] = (unsigned)lroundf(255 * (base + (1 - base) * meio));
  cor[2] = (unsigned)lroundf(255 * (base + (1 - base) * fim));
  return r;
}
static inline void plrVeuBase(float w, float h, float altura, float base, float ponto, float meio, float fim) {
  float pos[3];
  unsigned cor[3];
  if (w <= 0 || h <= 0 || altura <= 0) return;
  GfxRect r = plrVeuParadas(w, h, altura, base, ponto, meio, fim, pos, cor);
  gfx_degrade(r, 0, 0, 3, pos, cor);
}

// Os veus de leitura da P3: a tela com a base (plrVeuBase) e as sombras atras da
// ficha e, com `direita`, do elenco. `a` = a pausa, `painel` = a ficha (0 na tela
// ambiente). Uma passada; as tres de antes quando ela nao pode sair.
static inline void plrVeuPausa(float w, float h, float altura, float base, float ponto, float a, float painel, int direita) {
  const unsigned cheia[3] = {NV_C_FLOW00_HERO_SCRIM_65, NV_C_VEU_TELA_SOLIDO, NV_C_FLOW00_HERO_SCRIM_OPEN};
  float dy = h - 1080.0f;
  GfxVeuElipse el[2] = {{{-560, 260 + dy, 1570, 680}, {0.45f, 0.68f, 1}}, {{560, 285 + dy, 1744, 640}, {0.35f, 0.62f, 1}}};
  unsigned cor[3];
  for (int i = 0; i < 3; i++) cor[i] = (cheia[i] & ~255u) | (unsigned)((cheia[i] & 255u) * painel);
  if (painel > 0.004f && base > 0 && w > 0 && h > 0 && altura > 0) {
    float pos[3], f = (float)((cor[0] & 255u) + (cor[1] & 255u)) / (float)((cheia[0] & 255u) + (cheia[1] & 255u));
    float forca[2] = {f, direita ? f : 0};
    unsigned corV[3];
    plrVeuParadas(w, h, altura, base, ponto, 0.55f * a, 0.85f * a, pos, corV);
    if (gfx_veu_leitura(w, h, pos, corV, el, cheia, forca)) return;
  }
  plrVeuBase(w, h, altura, base, ponto, 0.55f * a, 0.85f * a);
  if (painel <= 0.004f) return;
  for (int i = 0; i < 1 + (direita != 0); i++)
    gfx_degrade_radial(el[i].r, 0.5f, 0.5f, 0.5f, 0.5f, 3, el[i].pos, cor);
}

// P3 · M5 (prancha u5l3PM): luz que atravessa a peca de ponta a ponta a cada
// `periodo` segundos; `t` = segundos desde a entrada do painel. t <= 0 (movimento
// reduzido) ou aparelho fraco: nada. O primeiro quadro e o desenho parado.
static inline void plrLuzPassa(GfxRect r, float raioPx, float t, float periodo, float alcance,
                               unsigned cor, float a) {
  if (t <= 0 || a <= 0.004f || r.w <= 0 || r.h <= 0 || gfx_efeitos_leves()) return;
  float fase = fmodf(t, periodo) / periodo;
  gfx_luz_canto(r, raioPx / r.h, r.w * fase, r.h * 0.5f, alcance, GFX_TOK_RGB(cor),
                GFX_TOK_A(cor) * a * sinf(fase * 3.14159265f));
}

// Onda de -1 a 1 com esse periodo em segundos; 0 parada.
static inline float plrOnda(float t, float periodo) {
  return t > 0 ? sinf(t * 6.2831853f / periodo) : 0;
}

// Lista das folhas do player: a posicao vai ate a linha de cima numa mola so, 1
// passo por quadro, e segurar a tecla rola sem parar. Folha que acabou de abrir
// (ou sem relogio, ou reduzido) ja nasce no lugar.
typedef struct { float pos, vel; unsigned quadro; } PlrRola;
static inline float plrRola(PlrRola *r, float alvo) {
  if (anim_quadro_id && r->quadro == anim_quadro_id) return r->pos;
  if (anim_politica_reduzida || anim_dt_quadro <= 0.0f || anim_quadro_id - r->quadro > 12u) {
    r->pos = alvo; r->vel = 0;
  } else r->pos = anim_mola2(&r->vel, r->pos, alvo, anim_dt_quadro, NV_MOTION_GLIDE_W);
  if (fabsf(alvo - r->pos) < 0.002f) { r->pos = alvo; r->vel = 0; }
  r->quadro = anim_quadro_id;
  return r->pos;
}
// A linha de cima para `foco` ficar a vista com a vizinha ja aparecendo: so nas
// pontas da lista o foco encosta na borda.
static inline int plrRolaTopo(int topo, int foco, int n, int vis) {
  int folga = vis >= 3 ? 1 : 0;
  if (foco < topo + folga) topo = foco - folga;
  else if (foco > topo + vis - 1 - folga) topo = foco - vis + 1 + folga;
  if (topo > n - vis) topo = n - vis;
  return topo < 0 ? 0 : topo;
}
// Enquanto rola, a lista fica dentro da sua area E da ilha que a contem.
static inline GfxRecorteAnt plrRecorte(GfxRect a) {
  return gfx_recorte_dentro(a.x, a.y, a.w, a.h);
}

// UMA FILEIRA CURTA DE BOTOES SOLTOS, para quem desenha uma vez por quadro (movfoco.h).
// Fileira que acabou de aparecer nasce assentada no foco dela, sem chegar de lado; e o OK
// ainda apertado de antes nao afunda o botao que a tela nova abriu em foco.
typedef struct { MovFoco m; unsigned quadro, toque; } PlrFileira;
static inline const MovFoco *plrFileira(PlrFileira *l, int foco) {
  int nova;
  if (l->m.nasceu && anim_quadro_id && l->quadro == anim_quadro_id) return &l->m;
  nova = !l->m.nasceu || anim_dt_quadro <= 0.0f || anim_quadro_id - l->quadro > FOCO_VIVO_VAO;
  if (nova) l->m.nasceu = 0;
  else if (foco >= 0 && foco_toque_g.id && anim_quadro_id - foco_toque_g.q <= 2u) l->toque = foco_toque_g.id;
  movfoco_passo(&l->m, foco, foco_toque_g.ap && l->toque == foco_toque_g.id, anim_dt_quadro);
  if (nova && foco >= 0 && foco < MOVF_N) {
    l->m.x[foco] = 1.0f; l->m.v[foco] = l->m.k[foco] = l->m.kv[foco] = 0.0f;
  }
  l->quadro = anim_quadro_id;
  return &l->m;
}
// A seta bateu na ponta da fileira (dir -1 esquerda, +1 direita).
static inline void plrFileiraBorda(PlrFileira *l, int dir) { if (l->m.nasceu) movfoco_borda(&l->m, dir); }

// A SETA ALEM DO FIM DE UMA LISTA OU GRADE: so o item em foco cede uns 4 px e volta.
typedef struct { AnimBorda x, y; unsigned quadro; } PlrBorda;
static inline void plrBordaBater(PlrBorda *b, int dx, int dy) {
  if (dx) anim_borda_bater(&b->x, (float)dx);
  if (dy) anim_borda_bater(&b->y, (float)dy);
}
static inline void plrBordaPasso(PlrBorda *b) {
  if (anim_quadro_id && b->quadro == anim_quadro_id) return;
  anim_borda_passo(&b->x, anim_dt_quadro, 0); anim_borda_passo(&b->y, anim_dt_quadro, 0);
  b->quadro = anim_quadro_id;
}
static inline float plrBordaX(PlrBorda *b) { plrBordaPasso(b); return b->x.x; }
static inline float plrBordaY(PlrBorda *b) { plrBordaPasso(b); return b->y.x; }
// O item `r` na escala `s` (foco_vivo_escala) e na borda, por cima da transformacao que ja
// vale; gfx_transforma_por devolve a de antes. O alvo do ponteiro vem antes, no repouso.
static inline GfxTransforma plrItemIni(GfxRect r, float s, PlrBorda *b, int focado) {
  GfxTransforma t = gfx_transforma_ler();
  float dx = 0.0f, dy = 0.0f;
  if (b) {
    plrBordaPasso(b);
    if (focado) { dx = b->x.x; dy = b->y.x; }
  }
  if (s != 1.0f || dx != 0.0f || dy != 0.0f)
    gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, dx, dy);
  return t;
}

// Troca de texto no mesmo lugar: o antigo sai em 80 ms e o novo entra na mola do texto
// (MOV_TEXTO), subindo plrTrocaDy. Nunca ficam os dois a meio tom.
// Trocas mais rapidas que isso (tecla segurada) mostram o novo na hora.
typedef struct { int atual, antes; float ms; unsigned quadro; } PlrTroca;
static inline void plrTroca(PlrTroca *t, int id, float *sai, float *entra) {
  if (!anim_quadro_id || t->quadro != anim_quadro_id) {
    int parado = anim_dt_quadro <= 0.0f || anim_quadro_id - t->quadro > 12u;
    t->ms = fminf(1000.0f, t->ms + anim_dt_quadro * 1000.0f);
    if (parado) { t->atual = t->antes = id; t->ms = 1000.0f; }
    else if (id != t->atual) { t->ms = t->ms < 200.0f ? 1000.0f : 0.0f; t->antes = t->atual; t->atual = id; }
    t->quadro = anim_quadro_id;
  }
  *sai = t->antes != t->atual ? 1.0f - anim_clamp(t->ms / 80.0f, 0.0f, 1.0f) : 0.0f;
  *entra = t->ms >= 1000.0f ? 1.0f
         : anim_politica_reduzida ? anim_clamp((t->ms + 16.0f) / (float)NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f)
         : anim_curva_mola((t->ms + 16.0f) * 0.001f, (float)NV_MOTION_TEXT_W);
}
static inline float plrTrocaDy(float entra) {
  return anim_politica_reduzida ? 0.0f : (1.0f - entra) * (float)NV_MOTION_TEXT_DY;
}

typedef struct {
  const char *icone, *rotulo, *extra; // extra = contador de cenas ou convite a enviar
  float foco, largura;
  int marcada;
  float pulso;   // P3 · M5: respiro de 1,4% da pilula em foco (-1..1; 0 = parada)
  float chute;   // o icone reage ao ganhar o foco (MovFoco.k; 0 = parado)
  // Rotulo que muda no lugar (Pausar/Continuar): o de antes some enquanto o novo sobe.
  const char *iconeAntes, *rotuloAntes;
  float sai, entra;   // so valem com `rotuloAntes`
} PlrAcaoTV;

static inline PlrAcaoTV plrAcaoMedir(const char *icone, const char *rotulo, float foco,
                                      const char *extra, int marcada) {
  float f = anim_clamp(foco, 0, 1);
  int play = !strcmp(icone, "pl_play-f");
  float repouso = (marcada ? 65 : 66) + txt_largura(marcada ? TXT_G20B : TXT_G20M, rotulo);
  float ativo = (marcada ? 80 : play ? 88 : 89) + txt_largura(TXT_G21B, rotulo);
  if (extra) {
    float w = (float)txt_largura(TXT_G18M, extra);
    repouso += (marcada ? 24 : 12) + w;
    ativo += (marcada ? 44 : 12) + w;
  }
  return (PlrAcaoTV){icone, rotulo, extra, f, f <= 0 || f >= 1 ? roundf(anim_mistura(repouso, ativo, f)) : anim_mistura(repouso, ativo, f), marcada, 0.0f, 0.0f, NULL, NULL, 0.0f, 1.0f};
}

// O rotulo muda no mesmo botao (Pausar/Continuar, Marcar cena/Cena marcada): o antigo some,
// o novo sobe, e a caixa vai de uma largura a outra em vez de pular. `id` = o rotulo que
// vale agora; `velho` = a acao medida com o de antes.
typedef struct { PlrTroca t; float sobra, sobraV; } PlrAcaoTroca;
static inline void plrAcaoTrocar(PlrAcaoTroca *s, PlrAcaoTV *b, int id, PlrAcaoTV velho) {
  int era = s->t.atual;
  float sai, entra;
  plrTroca(&s->t, id, &sai, &entra);
  if (s->t.antes == s->t.atual) { s->sobra = s->sobraV = 0.0f; return; }
  if (era != s->t.atual) s->sobra += velho.largura - b->largura;
  s->sobra = mov_mola_assenta(&s->sobraV, s->sobra, 0.0f, anim_dt_quadro, MOV_TEXTO);
  b->largura += s->sobra;
  if (s->t.ms >= 1000.0f) return;
  b->iconeAntes = velho.icone; b->rotuloAntes = velho.rotulo;
  b->sai = sai; b->entra = entra;
}

// Preserve as acoes curtas. So as mais largas dividem o espaco que sobrou.
static inline void plrAcaoEncaixar(PlrAcaoTV *lista, int n, float espaco, float gap) {
  float livre = espaco - gap * (n - 1);
  float teto = 0;
  int pendentes = n;
  while (pendentes > 0) {
    float cota = livre / pendentes;
    int antes = pendentes;
    for (int i = 0; i < n; i++) {
      float w = lista[i].largura;
      if (w > teto && w <= cota) { livre -= w; pendentes--; }
    }
    teto = cota;
    if (pendentes == antes) break;
  }
  for (int i = 0; i < n; ++i) lista[i].largura = fmaxf(0, fminf(lista[i].largura, teto));
}

// A mesma palavra em dois papeis (peso ou corpo): as duas linhas ocupam o mesmo
// retangulo, que vai de um tamanho ao outro, e a tinta entra no desenho. A letra
// engrossa no lugar, sem salto de largura nem textura nova.
static inline void plrTextoMorfa(TxtLinha de, TxtLinha para, float f, float x, float cy,
                                 float r, float g, float b, float a) {
  if (f <= 0.002f) { txt_desenhar_tom(de, x, cy - de.h * 0.5f, r, g, b, a); return; }
  if (f >= 0.998f) { txt_desenhar_tom(para, x, cy - para.h * 0.5f, r, g, b, a); return; }
  float w = anim_mistura(de.w, para.w, f), h = anim_mistura(de.h, para.h, f);
  float k = anim_clamp((f - 0.2f) / 0.6f, 0, 1);
  GfxRect q = {x, cy - h * 0.5f, w, h};
  if (k < 0.998f) txt_desenhar_rect(de, q, r, g, b, a * (1 - k * k));
  if (k > 0.002f) txt_desenhar_rect(para, q, r, g, b, a * k);
}

static inline float plrTokMistura(unsigned de, unsigned para, float f, int canal) {
  float p[3] = {GFX_TOK_RGB(de)}, q[3] = {GFX_TOK_RGB(para)};
  return anim_mistura(p[canal], q[canal], plrui_tinta_f(f));
}

// O icone da acao, com a reacao de quem ganhou o foco. Em repouso o play e so contorno;
// cheio e o foco (P3 · poses de foco).
static inline void plrAcaoIcone(GfxRect ic, const char *nome, float f, float chute, float r, float g, float b, float a) {
  float giro = chute != 0.0f ? movfoco_giro(nome) : 0.0f;
  if (a <= 0.002f) return;
  if (!strcmp(nome, "pl_play-f")) {
    if (f < 0.998f) movfoco_icone(ic, "aj_play", r, g, b, a * (1 - f), chute, giro);
    if (f > 0.002f) movfoco_icone(ic, nome, r, g, b, a * f, chute, giro);
  } else movfoco_icone(ic, nome, r, g, b, a, chute, giro);
}

// O tamanho e a subida do foco nao saem daqui: a fileira embrulha a chamada na pose do
// MovFoco (movfoco.h), e a caixa devolvida continua a de repouso.
// Tudo sai do mesmo `foco`: placa, sombra, largura, tinta, tamanho do icone,
// peso da letra e os adornos do contador.
static inline GfxRect plrAcaoDesenhar(PlrAcaoTV b, float x, float y, float a) {
  GfxRect r = {x, y, b.largura, PLR_ACAO_H};
  float f = b.foco, cy = y + r.h * 0.5f;
  int play = !strcmp(b.icone, "pl_play-f");
  TxtEstilo estR = b.marcada ? TXT_G20B : TXT_G20M;
  unsigned tintaR = b.marcada ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG;
  float tr = plrTokMistura(tintaR, NV_C_GLASS_BG, f, 0), tg = plrTokMistura(tintaR, NV_C_GLASS_BG, f, 1),
        tb = plrTokMistura(tintaR, NV_C_GLASS_BG, f, 2);
  float tam = anim_mistura(b.marcada ? 19 : 20, b.marcada || play ? 18 : 19, f);
  if (a <= 0.002f || r.w < tam) return r;
  if (f > 0.002f) {
    gfx_rect((GfxRect){x-24, y-16, r.w+48, r.h+48}, 0, GFX_SOMBRA, 1, 0, 0, 0.5f,
             GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * f * a);
    // So a caixa respira: o texto fica no lugar e nao perde nitidez.
    float ew = r.w * 0.007f * b.pulso * f, eh = r.h * 0.007f * b.pulso * f;
    gfx_cor((GfxRect){r.x - ew, r.y - eh, r.w + ew * 2, r.h + eh * 2}, 0.5f,
            GFX_TOK_RGB(NV_C_AC_GRAFITE), f * a);
  }
  // Quando a fila aperta a caixa, ceda primeiro a margem interna.
  float extra = b.extra ? (b.marcada ? anim_mistura(24, 44, f) : 12) + txt_largura(TXT_G18M, b.extra) : 0;
  float rotulo = anim_mistura(txt_largura(estR, b.rotulo), txt_largura(TXT_G21B, b.rotulo), f);
  float conteudo = tam + 10 + rotulo + extra;
  float pad = fminf(anim_mistura(18, b.marcada ? 26 : 30, f), fmaxf(8, (r.w - conteudo) * 0.5f));
  pad = fminf(pad, (r.w - tam) * 0.5f);
  float ix = x + pad, tx = ix + tam + 10;
  float disponivel = x + r.w - pad - tx;
  GfxRect ic = {ix, cy - tam * 0.5f, tam, tam};
  float ia = a * (b.marcada ? 1 : anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 1, f));
  float entra = b.rotuloAntes ? b.entra : 1.0f, dyT = b.rotuloAntes ? plrTrocaDy(entra) : 0.0f;
  plrAcaoIcone(ic, b.icone, f, b.chute, tr, tg, tb, ia * entra);
  if (b.rotuloAntes) plrAcaoIcone(ic, b.iconeAntes, f, b.chute, tr, tg, tb, ia * b.sai);
  if (disponivel < 12) return r;
  if (extra + 40 > disponivel) extra = 0;
  // So corta quando a palavra nao cabe, e entao em degraus: a largura muda a
  // cada quadro da mola e cada corte diferente seria uma textura nova.
  float cabe = disponivel - extra + 1;
  if (cabe >= rotulo || b.rotuloAntes) cabe = 1e6f;   // na troca a caixa ainda vai a caminho do tamanho
  else cabe = fmaxf(12, floorf(cabe / 16) * 16);
  TxtLinha de = txt_linha_corta(estR, b.rotulo, 255, 255, 255, 255, cabe);
  TxtLinha para = f > 0.002f ? txt_linha_corta(TXT_G21B, b.rotulo, 255, 255, 255, 255, cabe) : de;
  float ta = a * (b.marcada ? 1 : anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1, f));
  plrTextoMorfa(de, para, f, tx, cy + dyT, tr, tg, tb, ta * entra);
  if (b.rotuloAntes && b.sai > 0.002f)
    plrTextoMorfa(txt_linha(estR, b.rotuloAntes, 255, 255, 255, 255), txt_linha(TXT_G21B, b.rotuloAntes, 255, 255, 255, 255),
                  f, tx, cy, tr, tg, tb, ta * b.sai);
  if (extra) {
    float ex = tx + anim_mistura(de.w, para.w, f) + 12;
    if (b.marcada) {
      if (f < 0.998f) gfx_cor((GfxRect){ex-2, cy-2, 4, 4}, 0.5f, tr, tg, tb, a * (1 - f));
      if (f > 0.002f) {
        gfx_cor((GfxRect){ex-2, cy-9, 1, 18}, 0, tr, tg, tb, 0.24f*a*f);
        gfx_icone((GfxRect){ex+9, cy-8, 16, 16}, "aj_send", tr, tg, tb, a * f);
      }
      ex += anim_mistura(12, 32, f);
    }
    TxtLinha item = txt_linha(TXT_G18M, b.extra, 255, 255, 255, 255);
    txt_desenhar_tom(item, ex, cy - item.h * 0.5f, tr, tg, tb, a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_55), 1, f));
  }
  return r;
}
#endif
