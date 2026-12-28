// Estreia 2.1 da TV, Fluxo 00. O controlador entrega textos já localizados,
// preferências, imagens e um relógio. O desenho nunca avança a migração.
#include "estreia21_ui.h"
#include "estreia21_tokens.h"
#include "bidi.h"
#include "idioma.h"
#include "login.h"
#include "ponteiro.h"
#include "text.h"
#include "tex_cache.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define E21_TELA ((GfxRect){0, 0, 1920, 1080})
#define E21_PI 3.14159265f
#define E21_ARTE "estreia21/telas/"

static float limitar(float f) { return fminf(1, fmaxf(0, f)); }
static float curva(float ini, float fim, float t) {
  float u = limitar((t - ini) / (fim - ini));
  return u * u * (3 - 2 * u);
}
static int tem(const char *s) { return s && *s; }
static unsigned alfa(unsigned cor, float a) {
  return (cor & ~255u) | (unsigned)((cor & 255u) * limitar(a) + .5f);
}
static void chapa(GfxRect r, float raio, unsigned cor, float a) {
  if (a > .002f && r.w > 0 && r.h > 0) gfx_cor(r, raio / r.h, GFX_TOK_RGBA(cor) * a);
}
static void icone(const char *nome, float cx, float cy, float d, unsigned tinta, float a) {
  if (tem(nome) && a > .002f)
    gfx_icone((GfxRect){cx - d / 2, cy - d / 2, d, d}, nome, GFX_TOK_RGBA(tinta) * a);
}
static void luz(GfxRect r, float x, float y, float w, float h, unsigned tinta, float a) {
  const float p[] = {0, 1};
  const unsigned c[] = {alfa(tinta, a), alfa(tinta, 0)};
  if (a > .002f) gfx_degrade_radial(r, x, y, w / 2, h / 2, 2, p, c);
}
static void imagem(const E21Quadro *q, int tipo, GfxRect r, float a, int expressao) {
  if (q->imagem && a > .002f) q->imagem(tipo, r, limitar(a), expressao);
}
static GLuint recurso(const char *nome, float largura, float *asp) {
  char caminho[768];
  gfx_arte_caminho(nome, caminho, sizeof caminho);
  GLuint tex = tex_obter_larg(caminho, largura);
  if (asp) *asp = tex ? tex_aspecto(caminho) : 0;
  return tex;
}
static void arte(const char *nome, GfxRect r, float raio, float a) {
  float asp;
  GLuint tex = recurso(nome, r.w, &asp);
  if (tex) gfx_arte_cover(r, tex, asp, raio, 0, a);
  else chapa(r, raio, NV_E21_TV_ARO, a);
}
static int painel(const E21Quadro *q) {
  return q->tela == E21_AJUSTES || q->tela == E21_BIBLIOTECA;
}
static int instalacao(const E21Quadro *q) {
  return q->tela == E21_NOVA || q->tela == E21_CONECTADA;
}
static int manual(const E21Quadro *q) { return q->manual || q->reduzido; }
static float tempo(const E21Quadro *q) { return limitar(q->progresso) * E21_DURACAO * .001f; }
static float troca(const E21Quadro *q, float ms) {
  if (q->reduzido || q->focoAnterior < 0 || q->focoAnterior == q->foco) return 1;
  return curva(0, ms, q->tempoFoco);
}
static float foco(const E21Quadro *q, int i) {
  float p = troca(q, NV_E21_FOCO_MS);
  return i == q->foco ? p : i == q->focoAnterior ? 1 - p : 0;
}
static float escala(void) {
  float k = gfx_escala_txt();
  return k > 0 ? fminf(1.30f, fmaxf(.85f, k)) : 1;
}

static GfxRect linha(const E21Quadro *q, int i) {
  int p = painel(q), y = p ? NV_E21_Y_PAINEL : NV_E21_Y_LINHAS;
  int passo = p ? NV_E21_PASSO_PAINEL : NV_E21_PASSO;
  return (GfxRect){NV_E21_X_LINHA, y + i * passo, p ? NV_E21_W_PAINEL : NV_E21_W_LINHA, passo - 6};
}
static GfxRect botao(const E21Quadro *q, int i) {
  int migra = q->tela == E21_MIGRANDO;
  float x = migra || painel(q) ? 125 : 126;
  float y = migra ? NV_E21_Y_REPRODUCAO : painel(q) ? NV_E21_Y_ACOES : NV_E21_Y_BOTOES;
  float total = 0, k = fmaxf(1, escala());
  for (int b = 0; b < q->nBotoes && b < 4; b++) total += q->botoes[b].largura;
  // O contador e o aparelho ilustrado têm suas próprias colunas, mesmo
  // com tipo grande. A área de toque ainda pode crescer na vertical.
  float fim = migra ? 705 : instalacao(q) ? 904 : 1795;
  float extra = (k - 1) * NV_E21_H_BOTAO;
  if (total > 0) k = fminf(k, (fim - x - (q->nBotoes - 1) * NV_E21_VAO) / total);
  for (int b = 0; b < i; b++) x += q->botoes[b].largura * k + NV_E21_VAO;
  return (GfxRect){x, y - extra / 2, q->botoes[i].largura * k, NV_E21_H_BOTAO + extra};
}
static GfxRect elevar(GfxRect r, float f) {
  return (GfxRect){r.x - 4 * f, r.y - 4.5f * f, r.w + 8 * f, r.h + 4 * f};
}
static int dentro(GfxRect r, int x, int y) {
  return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}
int estreia21_ui_alvo(const E21Quadro *q, int x, int y) {
  if (!q) return -1;
  if (q->tela != E21_MIGRANDO)
    for (int i = 0; i < q->nLinhas && i < 8; i++) if (dentro(linha(q, i), x, y)) return i;
  for (int i = 0; i < q->nBotoes && i < 4; i++)
    if (dentro(elevar(botao(q, i), foco(q, E21_BOTOES + i)), x, y)) return E21_BOTOES + i;
  return -1;
}

// A linha branca é a mesma em repouso e em foco. O encaixe é feito antes
// da pintura para não rasterizar outra textura em cada passo da animação.
// Os textos formatados e nomes não passam outra vez pelo tradutor.
enum { ESQ, CENTRO, DIR };
typedef struct { TxtLinha l; float w, h; } Letra;
static Letra medir(const char *s, TxtEstilo estilo, float k, float largura) {
  Letra t = {0};
  if (!tem(s) || largura <= 0) return t;
  // No corte de texto da Inter do SDL, o avanço nominal é maior do que
  // no desenho com a entreletra negativa. Compensar a largura da linha
  // preserva o kerning, as ligaduras e os grupos de escrita RTL.
  float avanco = estilo == TXT_VOD_42S || estilo == TXT_VOD_30S ? .954f :
                 estilo == TXT_VOD_21M || estilo == TXT_VOD_20M ? .970f :
                 estilo == TXT_VOD_28R || estilo == TXT_VOD_26R ? .961f : .965f;
  k *= escala();
  t.l = txt_linha_corta_bruta(estilo, s, 255, 255, 255, 255, largura / (.81f * avanco * k));
  if (!t.l.w) return t;
  k = fminf(k, largura / (t.l.w * avanco));
  t.w = t.l.w * k * avanco;
  t.h = t.l.h * k;
  return t;
}
static void pintar(Letra t, float x, float cy, unsigned c, float a) {
  if (!t.l.tex || a <= .002f) return;
  GfxRect r = {roundf(x), roundf(cy - t.h / 2), t.w, t.h};
  txt_desenhar_rect(t.l, r, GFX_TOK_RGBA(c) * a);
}
static void texto(const char *s, TxtEstilo estilo, float k, float x, float cy, float w,
                  int alin, unsigned c, float a) {
  if (a <= .002f) return;
  Letra t = medir(s, estilo, k, w);
  pintar(t, x + (alin == CENTRO ? (w - t.w) / 2 : alin == DIR ? w - t.w : 0), cy, c, a);
}

// Os títulos usam a entreletra negativa da Inter (-.047 em). Só o grupo do
// título é ampliado, para preservar as margens e o alinhamento dos controles.
void estreia21_ui_titulo(const char *s, float x, float cy, float px, float largura, float a) {
  if (!tem(s) || a <= .002f) return;
  // A fonte de reserva árabe usa outra altura de linha. Centralize a
  // sequência pronta para preservar as ligações e a linha de apoio.
  if (bidi_tem_arabe(s)) {
    TxtLinha l = txt_linha_bruta(TXT_VOD_68B, s, 255, 255, 255, 255);
    float k = fminf(px * fminf(1.12f, escala()) / 68, largura / fmaxf(1, l.w));
    pintar((Letra){l, l.w * k, l.h * k}, x, cy, NV_E21_BRANCO, a);
    return;
  }
  const float espaco = -.047f * 68;
  float w = txt_tracking(TXT_VOD_68B, s, 255, 255, 255, -1, 0, 0, espaco);
  float k = fminf(px * fminf(1.12f, escala()) / 68, largura / fmaxf(1, w));
  GfxTransforma antes = gfx_transforma_ler();
  gfx_transformar_sobre(x, cy, k, 0, 0);
  txt_tracking(TXT_VOD_68B, s, 255, 255, 255, x, cy - 41, a, espaco);
  gfx_transforma_por(antes);
}
static void sombra(GfxRect r, float raio, float a) {
  if (gfx_efeitos_minimos() || a <= .002f) return;
  gfx_sombra_caixa(r, raio, 0, 16, 36, alfa(NV_E21_SOMBRA, a));
  gfx_sombra_caixa(r, raio, 0, 2, 5, alfa(NV_E21_SOMBRA_CURTA, a));
}
static void acetinado21(GfxRect r, float raio, unsigned cima, unsigned baixo, float a) {
  const float p[] = {0, 1};
  const unsigned c[] = {alfa(cima, a), alfa(baixo, a)};
  gfx_degrade(r, raio, 0, 2, p, c);
}
void estreia21_ui_botao(const E21Quadro *q, int i, GfxRect r) {
  if (!q || i < 0 || i >= 4 || r.w <= 0 || r.h <= 0) return;
  const E21Botao *b = &q->botoes[i];
  float f = foco(q, E21_BOTOES + i);
  r = elevar(r, f);
  float raio = r.h / 2, cy = r.y + raio;
  unsigned tinta = f >= .49f ? NV_E21_TINTA_BOTAO : NV_E21_BRANCO;
  sombra(r, raio, f);
  if (f < .999f) {
    if (q->solido) chapa(r, raio, NV_E21_SOLIDO, 1);
    else {
      chapa(r, raio, NV_E21_VIDRO, 1);
      chapa(r, raio, NV_E21_VIDRO_TOM, 1);
    }
  }
  if (f > .002f) {
    acetinado21(r, raio, q->atualizacao ? NV_E21_ROSA_A : NV_E21_GELO_A,
               q->atualizacao ? NV_E21_ROSA_B : NV_E21_GELO_B, f);
    float t = q->tempoFoco * .001f;
    if (!q->reduzido && !gfx_efeitos_leves() && q->foco == E21_BOTOES + i &&
        q->focoAnterior >= 0 && q->focoAnterior != q->foco && t > .09f && t < .99f) {
      float x = curva(.09f, .99f, t) * (r.w + 160) - 80;
      gfx_luz_canto(r, .5f, x, 0, 95, GFX_TOK_RGBA(NV_E21_BRANCO) * .25f);
    }
  }
  gfx_anel(r, .5f, 1, GFX_TOK_RGBA(f >= .49f ? NV_E21_FIO_ATIVO : NV_E21_FIO));
  float k = fminf(escala(), (r.h - 10) / 30), d = tem(b->icone) ? 22 * k : 0;
  float margem = d > 0 ? d + 12 : 0;
  if (!tem(b->rotulo)) return;
  // Um corte como “Utiliser…” tornaria indistinguíveis as alternativas
  // de entrada. Em uma tradução longa o texto tem prioridade sobre o ícone.
  TxtLinha nome = txt_linha_bruta(TXT_VOD_22S, b->rotulo, 255, 255, 255, 255);
  float natural = fmaxf(1, nome.w * .965f);
  if (natural * .88f > r.w - 24 - margem) d = margem = 0;
  float z = fminf(escala() * (1 + .006f * f), (r.w - 24 - margem) / natural);
  Letra l = {nome, natural * z, nome.h * z};
  float x = r.x + (r.w - l.w - margem) / 2;
  if (d > 0) {
    float t = q->tempoFoco * .001f;
    float pulso = !q->reduzido && q->focoAnterior >= 0 && q->focoAnterior != q->foco &&
                  q->foco == E21_BOTOES + i && t < .6f ? .34f * expf(-8.4f*t) * sinf(18.2f*t) : 0;
    icone(b->icone, x + d / 2, cy, d * (1 + pulso), tinta, 1);
  }
  pintar(l, x + margem, cy, tinta, 1);
}

static void alvo(const E21Quadro *q, GfxRect r, int i) {
  if (q->focar && q->ativar) ponteiro_alvo(r.x, r.y, r.w, r.h, q->focar, q->ativar, i, q->geracao);
}
static void acoes(const E21Quadro *q) {
  for (int i = 0; i < q->nBotoes && i < 4; i++) {
    GfxRect r = botao(q, i);
    estreia21_ui_botao(q, i, r);
    alvo(q, elevar(r, foco(q, E21_BOTOES + i)), E21_BOTOES + i);
  }
}
static void estado(int e, float cx, float cy, float d, unsigned tinta, float giro, float a) {
  if (e == E21_AGUARDA) {
    float lado = d * (20.f / 24);
    gfx_arco((GfxRect){cx - lado / 2, cy - lado / 2, lado, lado}, d / 12, giro, .8f,
             GFX_TOK_RGBA(tinta) * a);
  } else if (e != E21_NORMAL) {
    const char *ic = e == E21_OK ? "aj_circle-check" : e == E21_ALERTA ? "aj_circle-alert" : "aj_circle-minus";
    icone(ic, cx, cy, d, tinta, a);
  }
}
static unsigned tintaEstado(int e) {
  return e == E21_OK ? NV_E21_OK : e == E21_ALERTA ? NV_E21_ALERTA :
         e == E21_NEUTRO ? NV_E21_NEUTRO : NV_E21_BRANCO;
}
static void opcoes(const E21Quadro *q) {
  for (int i = 0; i < q->nLinhas && i < 8; i++) {
    const E21Linha *l = &q->linhas[i];
    GfxRect r = linha(q, i);
    alvo(q, r, i);
    float f = foco(q, i), cy = r.y + r.h / 2;
    int claro = !q->discreto && f >= .45f;
    unsigned tinta = claro ? NV_E21_TINTA : NV_E21_BRANCO;
    if (i) chapa((GfxRect){187, r.y - 3, r.w - 113, 1}, 0, NV_E21_DIVISAO, 1);
    if (f > .002f) {
      if (q->discreto) {
        chapa(r, NV_E21_R_LINHA, NV_E21_DISCRETO, f);
        gfx_anel(r, NV_E21_R_LINHA / r.h, 2, GFX_TOK_RGBA(NV_E21_DISCRETO_ARO) * f);
      } else acetinado21(r, NV_E21_R_LINHA, NV_E21_BRANCO, NV_E21_PAPEL_B, f);
    }
    icone(l->icone, r.x + 38, cy, 28, claro ? tinta : NV_E21_ICONE, 1);
    float w = r.w - (l->estado == E21_NORMAL ? 142 : 184);
    texto(l->rotulo, TXT_VOD_26S, 1, 186, cy - 17.75f, w, ESQ, tinta, 1);
    texto(l->valor, TXT_VOD_21M, 1, 186, cy + 18.75f, w, ESQ,
          claro ? NV_E21_TINTA_FRACA : q->discreto && f > .45f ? NV_E21_BRANCO : NV_E21_SUAVE, 1);
    estado(l->estado, r.x + r.w - 84, cy, 24, claro ? tinta : tintaEstado(l->estado),
           q->reduzido ? .25f : (q->agora % 1100) / 1100.f, 1);
    icone("aj_chevron-right", r.x + r.w - 37, cy, 24, claro ? tinta : NV_E21_SETA, 1);
  }
}

#include "estreia21_ui_previa.inc"
#include "estreia21_ui_migracao.inc"

void estreia21_ui_desenhar(const E21Quadro *q) {
  if (!q) return;
  float escalaAnterior = gfx_escala();
  gfx_escala_sair(1);
  ponteiro_camada();
  estreia21_ui_fundo(q);
  if (q->tela == E21_MIGRANDO) migracao(q);
  else {
    previa(q);
    opcoes(q);
  }
  cabecalho(q);
  acoes(q);
  rodape(q);
  gfx_escala_sair(escalaAnterior);
}
