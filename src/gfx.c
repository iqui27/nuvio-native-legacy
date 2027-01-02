#include "gfx.h"
#include "encaixe.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gfx_smartphone_png.h"
#include "layout.h"
#include "nv_tokens.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#ifdef NV_ANDROID
#include <sys/system_properties.h>
#endif
#include "anim.h"
#include "corviva.h"
#include "gpunivel.h"
#include "ajustes.h"
#include "esmaecer.h"
#include "ponteiro.h"
#include "nv_tokens.h"

// A MISTURA, com o estado lembrado. gfx_rect desliga a mistura num desenho
// opaco e a devolve ao que estava — nao a "ligada" — porque quem gera o
// desfoque e a luz assada ja a desligou em volta de varios desenhos.
static int blendLigado = 1;
static void gfxBlend(int on) {
  if (on) glEnable(GL_BLEND); else glDisable(GL_BLEND);
  blendLigado = on ? 1 : 0;
}

// Um programa por modo, e os uniforms de cada um: as posicoes NAO coincidem
// entre programas, entao guardar um conjunto so devolveria lixo no segundo
// shader que usasse a mesma variavel.
// Os uniforms proprios do GFX_VIDRO, na ordem de Programa.vid.
enum { VID_V0, VID_V1, VID_UVPX, VID_SCRT, VID_SCRB, VID_ARO, VID_AROLUZ, VID_LUZBORDA,
       VID_LUZDIR, VID_ESPEC, VID_DENS, VID_AMOSTRA, VID_RUIDO, VID_RUIDOESC, VID_NU };
static const char *const VID_NOMES[VID_NU] = {
  "uV0", "uV1", "uUvPx", "uScrT", "uScrB", "uAro", "uAroLuz", "uLuzBorda",
  "uLuzDir", "uEspec", "uDens", "uAmostra", "uRuido", "uRuidoEsc" };
typedef struct {
  GLuint prog;
  GLint rect, tela, tex, foco, reflexo, par, raio, cor, asp, texAsp, forcarCover, veuTela, heroiVeu, borda, varre, veu, desl, fundo,
        grad0, grad1, grad2, gradTintaBranca, tempo, reg0, reg1, reg2, reg3, vaza, acento;
  GLint amb, ambOn;         // uAmb/uAmbOn: so os tres modos de arte com rampa
  GLint texB, texAspB, alfaB;   // camadas do destaque (gfx_hero_camadas)
  GLint alt;     // uAlt: altura do rect em pixels do alvo (a rampa de 1 px do SDF)
  GLint margem;  // uMargem do VS: 1 px de folga no quad dos modos de SDF
  GLint jan;     // uJan: janela do GFX_JANELA
  GLint peso;    // uPeso: GFX_TEXTO faux-bold scale/offsets in highp
  GLint origemRuido;
  float origemRuidoAtual;
  GLint dither;  // uDither: amplitude, 0 disables colour and alpha noise
  GLint azul;    // uAzul: ruido azul dos degrades escuros (unidade 4)
  GLint veuTex;  // uVeu: o veu assado do destaque, na troca (unidade 5)
  GLint dose;    // uDose: amplitude do ruido azul (0 = desligado)
  GLint leve;    // uLeve: 1 = efeitos leves (sem dither), ver gfx_definir_efeitos_leves
  GLint sub;     // uSub do VS: o pedaco do rect desenhado (gfx_sombra_vazada)
  float subAtual[4];
  GLint din;     // uDin: cor do topo e queda do fundo da Dinamica (GFX_VITRINE_DIN)
  GLint vid[VID_NU];   // os uniforms do GFX_VIDRO (VID_NOMES), postos por gfx_vidro
  GLint vtex, vdensv, vamostrav;   // os mesmos dados no vertex shader (solve uma vez por rect)
  GLint g4c[4], g4p;   // uG4c0..3 e uG4p: GFX_GRAD4, GFX_SOMBRA_CX, GFX_BRILHO
  GLint g4d, g4q;      // uG4d[4] e uG4q: o segundo degrade do GFX_DEGRADE_PAR
  GLint rampa;         // uRampa[4]: o PV_GRAD (ver rampaReta)
  GLint giro, vira;    // uGiro e uVira do VS: rotacao de grupo (gfx_girar, gfx_virar)
  float giroAtual[4], viraAtual[4];
  float ditherAtual;
  float altAtual, margemAtual, leveAtual;  // o ultimo valor enviado: so chama o GL se mudar
  float telaAtual[2];       // o uTela enviado (muda so dentro de uma miniatura)
  unsigned cacheIni;
  float reflexoAtual, bordaAtual, vazaAtual, forcarCoverAtual, veuTelaAtual;
  float acentoAtual[3], fundoAtual[3], veuAtual[4], heroiVeuAtual[4];
  float gradAtual[9], regAtual[12];
} Programa;
enum {
  PCACHE_REFLEXO = 1u, PCACHE_FORCAR_COVER = 2u, PCACHE_VEU_TELA = 4u,
  PCACHE_HEROI_VEU = 8u, PCACHE_BORDA = 16u, PCACHE_VEU = 32u,
  PCACHE_FUNDO = 64u, PCACHE_ACENTO = 128u, PCACHE_GRAD = 256u,
  PCACHE_REG = 512u, PCACHE_VAZA = 1024u
};
static Programa progs[GFX_NMODOS];
// A FUSAO SELETIVA DO FUNDO (luzDinEscolher). Fora de progsVar: nao muda os indices PV_*.
static Programa luzDinAnalitica;
static int luzDinFalhou, luzDinAnaliticaFalhou;
static GLint luzDinFbo = -1;
static Programa progsB3Off[2];
static int progsB3OffFalhou[2];
static int b3Ativo = -1;

// --- PROGRAMAS ENXUTOS -------------------------------------------------------
// O corpo de alguns modos junta caminhos que um desenho comum nunca toma (o
// especular do foco, o contain, as passadas do desfoque). A GPU reserva
// registradores e fios pelo PIOR caminho, entao o desenho comum pagava por eles.
// MEDIDO na TCL Smart TV Pro (Mali-G52, 23/12/2026), fileira da Home parada, por
// quadro: sombra 6,8 ms, cartao 6,4, degrade 5,7, brilho 4,3. gfx_rect troca de
// programa sozinho quando os uniforms garantem o MESMO pixel (varEscolher).
enum { PV_CARD, PV_CARD_VEU, PV_FUNDO, PV_SOMBRA, PV_BRILHO, PV_ARTE, PV_ARTE_VEU, PV_FUNDO_VEU, PV_JANELA_VEUS, PV_FUNDO_TAB,
       PV_VITRINE_DIN, PV_VEU_CSS, PV_VITRINE_DUAS, PV_COPIA, PV_GRAD, PV_GRAD_LEVE,
       PV_RADIAL, PV_RADIAL_LEVE, PV_CANTO, PV_CANTO_LEVE, PV_CARD_FOCO, PV_GRAD_TAB, PV_FOLHA, PV_N };
static const struct { short modo; const char *defs; } PV[PV_N] = {
  [PV_COPIA]     = { GFX_COPIA,    "#define NV_VAR_COPIA 1\n" },
  [PV_CARD]     = { GFX_CARD,      "#define NV_VAR_REPOUSO 1\n" },
  [PV_CARD_VEU] = { GFX_CARD,      "#define NV_VAR_REPOUSO 1\n#define NV_VAR_VEU 1\n" },
  [PV_FOLHA]    = { GFX_MINI,      "#define NV_VAR_FOLHA 1\n" },
  [PV_CARD_FOCO] = { GFX_CARD,     "#define NV_VAR_FOCO 1\n" },
  [PV_FUNDO]    = { GFX_FUNDO_DIN, "#define NV_VAR_OPACO 1\n" },
  [PV_SOMBRA]   = { GFX_SOMBRA_CX, "#define NV_VAR_TABELA 1\n#define NV_SOMBRA_R 2.9\n" },
  [PV_BRILHO]   = { GFX_BRILHO,    "#define NV_VAR_DESENHO 1\n" },
  [PV_ARTE]     = { GFX_ARTE_M6,   "#define NV_VAR_ARTE 1\n" },
  [PV_ARTE_VEU] = { GFX_ARTE_M6,   "#define NV_VAR_ARTE 1\n#define NV_VAR_VEU 1\n" },
  [PV_FUNDO_VEU] = { GFX_FUNDO_VEU, "#define NV_VAR_UMA 1\n" },
  [PV_JANELA_VEUS] = { GFX_JANELA, "#define NV_VAR_VEUS 1\n" },
  [PV_FUNDO_TAB] = { GFX_FUNDO_DIN, "#define NV_VAR_TAB 1\n" },
  [PV_VITRINE_DIN] = { GFX_VITRINE_DIN, "#define NV_VAR_PARADA 1\n" },
  [PV_VEU_CSS]   = { GFX_VEU_CSS,  "#define NV_VAR_RETA 1\n" },
  [PV_VITRINE_DUAS] = { GFX_VITRINE_DIN, "#define NV_VAR_PARADA 1\n#define NV_VAR_DUAS 1\n" },
  // O par difere so no pontilhado: cada TV usa (e monta) um dos dois.
  [PV_GRAD]      = { GFX_GRAD4,    "#define NV_VAR_RETO 1\n#define NV_DITHER_BAYER 1\n#define NV_RUIDO_FIXO nv_ruido_bayer()\n" },
  [PV_GRAD_LEVE] = { GFX_GRAD4,    "#define NV_VAR_RETO 1\n#define NV_RUIDO_FIXO nv_ruido_leve()\n" },
  [PV_GRAD_TAB]  = { GFX_GRAD4,    "#define NV_VAR_VEU_TAB 1\n" },
  [PV_RADIAL]      = { GFX_GRAD4,  "#define NV_VAR_RADIAL 1\n#define NV_VAR_RAMPA 1\n#define NV_DITHER_BAYER 1\n#define NV_RUIDO_FIXO nv_ruido_bayer()\n" },
  [PV_RADIAL_LEVE] = { GFX_GRAD4,  "#define NV_VAR_RADIAL 1\n#define NV_VAR_RAMPA 1\n#define NV_RUIDO_FIXO nv_ruido_leve()\n" },
  [PV_CANTO]       = { GFX_GRAD4,  "#define NV_VAR_CANTO 1\n#define NV_VAR_RAMPA 1\n#define NV_DITHER_BAYER 1\n#define NV_RUIDO_FIXO nv_ruido_bayer()\n" },
  [PV_CANTO_LEVE]  = { GFX_GRAD4,  "#define NV_VAR_CANTO 1\n#define NV_VAR_RAMPA 1\n#define NV_RUIDO_FIXO nv_ruido_leve()\n" },
};
static Programa progsVar[PV_N];
static int varFalhou[PV_N];
#ifdef NV_ALFA_RETO
// O ULTIMO PASSE COM ALFA RETO (alfareto.h): cada modo de copia com a divisao no fim. Filtrar
// primeiro (a cor multiplicada e a que se pode somar) e dividir por ultimo: dividida antes, a borda
// do texto misturaria a cor do vizinho transparente, que e preta.
enum { RETO_TEXEL, RETO_COPIA, RETO_NITIDA, RETO_EASU, RETO_LANCZOS, RETO_RCAS, RETO_N };
static Programa progsReto[RETO_N];
static int retoFalhou[RETO_N], retoPedido;
int gfx_reto_feito, gfx_furos_abertos, gfx_furo_marca;
// Abaixo de meio passo o alfa vira 0 em 8 bits, e a cor tambem. O max evita 0/0: esta GPU calcula
// os dois lados de um `? :`. Cor acima do alfa (sobra de filtro ou de luz somada) para em 1.
#define RETO_CONTA(c) "vec4(min(" c ".rgb / max(" c ".a, 0.00196), vec3(1.0)) * step(0.00196, " c ".a), " c ".a)"
static const char *FS_RETO_TEXEL =
  "void main(){\n"
  "  vec4 c = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y));\n"
  "  gl_FragColor = " RETO_CONTA("c") ";\n"
  "}\n";
static const char *FS_RETO_FIM =
  "#undef main\n"
  "void main(){\n"
  "  nvPasse();\n"
  "  vec4 c = gl_FragColor;\n"
  "  gl_FragColor = " RETO_CONTA("c") ";\n"
  "}\n";
#define GFX_FURO_ABERTO() gfx_furos_abertos++;
#define GFX_FURO_INTEIRO() gfx_furo_marca = 1 + gfx_n_rect + gfx_n_outros;
#else
#define GFX_FURO_ABERTO()
#define GFX_FURO_INTEIRO()
#endif
static GLuint sombraTab;        // sombraTabela: a textura do PV_SOMBRA
#define FUNDO_TAB_W 64
static struct { GLuint tex[3]; int lado, h; float chave[7]; short *ruido; unsigned char *px; } fundoTab;   // ver fundoTabela
#define VEU_TAB_H 1024
#define VEU_TAB_N 8
static struct { GLuint tex[VEU_TAB_N]; float chave[VEU_TAB_N][13]; int lado, usos; } veuTab;   // ver veuTabela
static struct { GLuint tex; float chave[17]; int leve, falhou; } leitura;   // ver gfx_veu_leitura
// Ver gfx_veu_luz. `pend`: a luz espera a arte que vem (gfx_veu_luz_juntar); 2 = saiu com ela.
static struct { GLuint tex; GfxVeuLuz forma; float c[4][4], p[4]; int pend; } veuLuz;
unsigned gfx_var_desligadas;   // bit n = PV_n desligada (testes e medida na TV)
static float folhaRuidoX;    // deslocamento do material vazio em pixels
static int folhaPedida;        // gfx_folha_desenhar: o proximo GFX_MINI e a janela da folha pronta
static int janelaVeusPedido;   // gfx_janela_veus: o proximo GFX_JANELA leva as duas rampas
static int arteVeuPedido;      // gfx_arte_cover_veu: o proximo GFX_ARTE_M6 leva o degrade
static int vitrineLado;        // gfx_vitrine_desliza: 1 e 2 = os dois lados da troca que empurra, opacos
static int vitrineDuas;        // gfx_vitrine_duas: 1 = o proximo GFX_VITRINE leva a arte que sai; 2 = coube

static int gfxModoB3Idx(int m) {
  if (m == GFX_VINHETA) return 0;
  if (m == GFX_GRAD4)   return 1;
  return -1;
}

static int gfxOptContem(const char *texto, const char *chave) {
  if (!texto || !*texto || !chave || !*chave) return 0;
  size_t klen = strlen(chave);
  const char *p = texto;
  while (*p) {
    while (*p && !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                   (*p >= '0' && *p <= '9') || *p == '_' || *p == '-')) p++;
    const char *ini = p;
    while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
           (*p >= '0' && *p <= '9') || *p == '_' || *p == '-') p++;
    size_t n = (size_t)(p - ini);
    if (n == klen || n == 3) {
      int matchKey = (n == klen), matchAll = (n == 3);
      for (size_t i = 0; i < n; i++) {
        char c = ini[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (matchKey && c != chave[i]) matchKey = 0;
        if (matchAll && c != "all"[i]) matchAll = 0;
      }
      if (matchKey || matchAll) return 1;
    }
  }
  return 0;
}

static int gfxOptB3Ler(void) {
  const char *env = getenv("NUVIO_OPT_OFF");
  if (env && gfxOptContem(env, "b3")) return 0;
  FILE *f = nv_opt_arquivo();
  if (f) {
    char buf[256];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);
    if (gfxOptContem(buf, "b3")) return 0;
  }
  return 1;
}
// Parametros dos modos do Fluxo 01 (GFX_GRAD4, GFX_SOMBRA_CX, GFX_BRILHO): quem
// chama preenche antes do gfx_rect; so esses programas declaram os uniforms.
static float gfxG4c[4][4], gfxG4p[4];
static float gfxG4d[4][4], gfxG4q[4];
static float gfxRampa[4][4];   // so varEscolher escreve: gfxG4c/gfxG4p servem a mais de um gfx_rect
static int progAtual = -1;
// Proporcao da textura corrente, para o "cover". Fica global porque o desenho e
// imediato: quem chama define antes de cada rect com textura.
float gfx_tex_aspect_atual = 0.0f;
int gfx_arte_opaca_atual = 0;
float gfx_janela_atual[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
// TEXTURA (cor de destaque "Textura"): a do titulo em cena, posta uma vez por
// quadro por ajustes_textura_quadro. 0 = desligada.
static GLuint txTex;
static float txJan[4], txAsp, txForca, txVeu, txVeuBranco, txUv[4];
void gfx_textura_definir(GLuint tex, const float janela[4], float aspecto,
                         float forca, float veu, int veuBranco) {
  txTex = tex;
  if (!tex || !janela) return;
  memcpy(txJan, janela, sizeof txJan);
  txAsp = aspecto; txForca = forca; txVeu = veu; txVeuBranco = veuBranco ? 1.0f : 0.0f;
}
int gfx_textura_ativa(void) { return txTex != 0; }
float gfx_card_forcar_cover_atual = 0.0f;
float gfx_card_veu_tela_atual = 0.0f;
float gfx_card_heroi_veu_atual[4];
// O pedaco do rect que o proximo gfx_rect desenha (uSub). So gfx_sombra_vazada
// mexe, e devolve a (0,0,1,1) antes de sair.
static float subAtual[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
// Camadas do destaque (gfx_hero_camadas): a camada B e o fundo, lidos por
// gfx_rect no desenho imediato que a funcao dispara.
static GLuint camTexB;
static float  camAspB, camAlfaB;
// 1 = desenhar o rebordo claro que marca o cartaz em foco; 0 = nao desenhar.
// Vive aqui, e nao num parametro de gfx_rect, pela mesma razao do aspecto da
// textura: sao dezenas de chamadas e a resposta e a mesma para todas dentro do
// mesmo quadro. Quem o define e a tela, a partir do ajuste da pessoa.
float gfx_borda_foco_atual = 1.0f;
// Deslocamento da faixa especular do cartaz em foco (revela.h): 0 = no lugar
// de repouso. Mesmo regime do rebordo: global, e quem mexe devolve a 0.
float gfx_varre_atual = 0.0f;
// O VEU DA BASE DENTRO DA ARTE (gfx.h, gfx_veu_card_atual).
float gfx_veu_card_atual[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
int gfx_veu_na_arte = 0;
// Deslize horizontal da ARTE dentro do retangulo do destaque (GFX_HERO,
// GFX_HERO_CHEIO, GFX_VITRINE), em fracao da largura dele: a imagem anda e as
// rampas/veu ficam paradas; o que sai do retangulo nao pinta. 0 = no lugar.
// Mesmo regime do rebordo: global, e quem mexe devolve a 0.
float gfx_desliza_atual = 0.0f;
float gfx_opacidade_grupo = 1.0f;
float gfx_osd_mult = 1.0f;
float gfx_hdr_ui = 1.0f;
int gfx_sobre_claro = 0;
int gfx_foco_sem_sombra = 0;
int gfx_hdr_output;
// --- a area do foco (gfx.h) ---
static struct { int on; float x, y, w, h; } focoArea;
static int focoPintando;
void gfx_foco_area_limpar(void) { focoArea.on = 0; }
// Tamanho real do alvo da tela (em retina, maior que 1920x1080). Guardado aqui
// porque toda volta de FBO precisa restaurar o viewport com ele.
static int telaW = (int)NV_TELA_BASE_W, telaH = (int)NV_TELA_BASE_H;
// MINIATURA (gfx_mini_*): o espaco de layout que o VS mapeia no viewport e a
// escala do alvo. Fora dela, a tela cheia de sempre.
static float uTelaW = NV_TELA_BASE_W, uTelaH = NV_TELA_BASE_H;
static int   miniAtiva, miniPxW, miniPxH;
static float miniX0, miniY0, miniEsc;
// O alvo da TELA (o ultimo gfx_tamanho_alvo): a unidade de gfx_fill_gpu. Os
// alvos pequenos (luz assada, snapshot) mudam telaW por dentro e contam pelo
// tamanho deles.
static int telaRealW = (int)NV_TELA_BASE_W, telaRealH = (int)NV_TELA_BASE_H;
// A tesoura ligada por gfx_recorte, em pixels do alvo (origem embaixo).
static int recorteAtivo;
static GLint recorteBox[4];
// Pixels que o quad `r` (layout) pinta no alvo atual: cortado pelo alvo e pela
// tesoura, em telas do alvo da tela. Ignora giro e miniatura (aproximado).
static double fillGpuArea(GfxRect r, const float sub[4]) {
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  float x0 = (r.x + r.w * sub[0]) * ex, x1 = (r.x + r.w * sub[2]) * ex;
  float y0 = (NV_TELA_H - (r.y + r.h * sub[3])) * ey, y1 = (NV_TELA_H - (r.y + r.h * sub[1])) * ey;
  if (x0 < 0.0f) x0 = 0.0f;
  if (y0 < 0.0f) y0 = 0.0f;
  if (x1 > (float)telaW) x1 = (float)telaW;
  if (y1 > (float)telaH) y1 = (float)telaH;
  if (recorteAtivo) {
    float sx0 = (float)recorteBox[0], sy0 = (float)recorteBox[1];
    float sx1 = sx0 + (float)recorteBox[2], sy1 = sy0 + (float)recorteBox[3];
    if (x0 < sx0) x0 = sx0;
    if (y0 < sy0) y0 = sy0;
    if (x1 > sx1) x1 = sx1;
    if (y1 > sy1) y1 = sy1;
  }
  if (x1 <= x0 || y1 <= y0 || telaRealW <= 0 || telaRealH <= 0) return 0.0;
  return (double)(x1 - x0) * (double)(y1 - y0) / ((double)telaRealW * (double)telaRealH);
}
/* Pixels do alvo da tela por unidade de layout (1920 de largura): 1 em 1080p, 2 em 4K. */
float gfx_px_por_unidade(void) { return (float)telaRealW / NV_TELA_W; }
int gfx_opt_fora(const char *chave) {
  const char *e = getenv("NUVIO_OPT_OFF");
  return e && gfxOptContem(e, chave);
}
void gfx_tamanho_alvo(int w, int h) {
  luzDinFbo = -1;   // a superficie pode trocar sem mudar de tamanho
  telaW = w; telaH = h; telaRealW = w; telaRealH = h;
#ifdef NV_TOUCH_UI
  uTelaW = NV_TELA_W; uTelaH = NV_TELA_H;
#endif
}
void gfx_tamanho_tela(int *w, int *h) { *w = telaRealW; *h = telaRealH; }
// Tamanho da interface (gfx.h). escAtiva multiplica o retangulo de layout
// antes de tudo: o SDF, os raios e as espessuras sao fracoes do proprio rect,
// e uAlt sai da altura JA ampliada — a rampa de borda segue com 1 px do alvo.
// As passadas internas de tela cheia (luz assada, snapshot, desfoques) desligam
// o fator: elas falam em tela real, nao em layout de camada.
static float escUi = 1.0f, escTxt = 1.0f, escAtiva = 1.0f, miniEscAnt = 1.0f;
static int escUiFixa, escTxtFixa;   // NUVIO_TAMANHO_UI e NUVIO_ESCALA_TELA (capturas): Ajustes nao sobrescreve
// ESCALA DE TEXTO E COMPONENTES (gfx.h): multiplica o que o "Tamanho da
// interface" nao cobre. As camadas ampliadas usam o produto (gfx_escala_ui);
// home, detalhe e biblioteca ligam so ela (gfx_escala_txt_entrar).
void gfx_escala_ui_definir(float s) { if (!escUiFixa) escUi = (s >= 0.8f && s <= 2.0f) ? s : 1.0f; }
void gfx_escala_txt_definir(float s) { if (!escTxtFixa) escTxt = (s >= 0.8f && s <= 1.5f) ? s : 1.0f; }
float gfx_escala_ui(void) { return escUi * escTxt; }
float gfx_escala_ui_base(void) { return escUi; }
float gfx_escala_txt(void) { return escTxt; }
// Abaixo de 100% a tela inteira fica menor, cartaz incluido: nada volta ao px antigo.
float gfx_poster_k(void) { return escAtiva != 1.0f && escTxt > 1.0f ? 1.0f / escTxt : 1.0f; }
float gfx_escala(void) { return escAtiva; }
float gfx_escala_entrar(void) { float a = escAtiva; escAtiva = escUi * escTxt; return a; }
float gfx_escala_tela_txt(void) { return (escTxt != 1.0f && escAtiva == escTxt) ? escTxt : 1.0f; }
float gfx_escala_txt_entrar(void) { float a = escAtiva; escAtiva = escTxt; return a; }
void gfx_escala_sair(float anterior) { escAtiva = anterior; }
// TRANSFORMACAO DE GRUPO (gfx_transformar): escala em torno de (ox, oy) e
// deslocamento, em coordenadas de layout, ANTES do fator da camada. As
// passadas internas (ESC_REAL, miniatura) desligam junto com o fator.
// CASCATA (gfx_cascata): um deslocamento vertical a mais que cada desenho
// recebe com atraso proporcional a propria altura na tela — o topo assenta
// primeiro, o pe por ultimo. Vive junto da transformacao e sobrevive a
// gfx_transformar / gfx_sem_transformar internos; desliga com amp 0.
static struct { int on; float ox, oy, s, dx, dy; float cAmp, cT, cAtr, cDur; } gfxTr, miniTrAnt;
static float gfxCascGrupo = -1.0f;   // uma peca de varios desenhos anda inteira
float gfx_cascata_grupo(float y) { float ant = gfxCascGrupo; gfxCascGrupo = y; return ant; }
static float gfxCascRef = -1.0f;   // texto: a linha inteira usa a altura do bloco
void gfx_transformar(float ox, float oy, float s, float dx, float dy) {
  gfxTr.on = !(s == 1.0f && dx == 0.0f && dy == 0.0f) || gfxTr.cAmp != 0.0f;
  gfxTr.ox = ox; gfxTr.oy = oy; gfxTr.s = s; gfxTr.dx = dx; gfxTr.dy = dy;
}
void gfx_sem_transformar(void) {
  gfxTr.on = gfxTr.cAmp != 0.0f;
  gfxTr.ox = gfxTr.oy = 0.0f; gfxTr.s = 1.0f; gfxTr.dx = gfxTr.dy = 0.0f;
}
void gfx_cascata(float amp, float t, float atraso, float dur) {
  int ident = gfxTr.s == 1.0f && gfxTr.dx == 0.0f && gfxTr.dy == 0.0f;
  if (dur <= 0.0f || t >= atraso + dur) amp = 0.0f;
  gfxTr.cAmp = amp; gfxTr.cT = t; gfxTr.cAtr = atraso; gfxTr.cDur = dur > 0.0f ? dur : 1.0f;
  if (amp != 0.0f) { if (!gfxTr.on) { gfxTr.ox = gfxTr.oy = 0.0f; gfxTr.s = 1.0f; gfxTr.dx = gfxTr.dy = 0.0f; } gfxTr.on = 1; }
  else if (gfxTr.on && ident) gfxTr.on = 0;
}
static float gfxCascDy(float y) {
  float k, u;
  if (gfxTr.cAmp == 0.0f) return 0.0f;
  if (gfxCascGrupo <= -2.0f) return 0.0f;
  if (gfxCascGrupo >= 0.0f) y = gfxCascGrupo;
  else if (gfxCascRef >= 0.0f) y = gfxCascRef;
  k = y / 1080.0f; k = k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
  u = 1.0f - (gfxTr.cT - gfxTr.cAtr * k) / gfxTr.cDur;
  u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
  return gfxTr.cAmp * u * u * u;   // cubica de saida, como anim_saida
}
GfxTransforma gfx_transforma_ler(void) {
  GfxTransforma t = { gfxTr.on, gfxTr.ox, gfxTr.oy, gfxTr.s, gfxTr.dx, gfxTr.dy };
  return t;
}
void gfx_transforma_por(GfxTransforma t) {
  gfxTr.on = t.on; gfxTr.ox = t.ox; gfxTr.oy = t.oy; gfxTr.s = t.s; gfxTr.dx = t.dx; gfxTr.dy = t.dy;
}
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  // x' = tx + s*x por dentro; X = ox + (x' - ox)*S + DX por fora. Com o centro
  // em 0, o produto cabe na mesma forma: escala S*s e deslocamento direto.
  float tx = cx - cx * s + dx, ty = cy - cy * s + dy;
  if (gfxTr.on) {
    tx = gfxTr.ox + (tx - gfxTr.ox) * gfxTr.s + gfxTr.dx;
    ty = gfxTr.oy + (ty - gfxTr.oy) * gfxTr.s + gfxTr.dy;
    s *= gfxTr.s;
  }
  gfx_transformar(0.0f, 0.0f, s, tx, ty);
}
int gfx_transformado(void) { return gfxTr.on; }
// GIRO DE GRUPO (gfx_girar): cos, sin e o pivo em pixels do alvo. Identidade
// = (1, 0, 0, 0). Aplicado no vertice, depois do fator da camada.
static float giroLayout[3];          // angulo e pivo como quem chamou pediu
static int   giroOn;
static float viraLayout[4];          // gfx_virar: pivo, cos - 1 e sin / distancia
// giroOn: bit 0 = gfx_girar, bit 1 = gfx_virar. Os atalhos do gfx so perguntam
// se ha giro, e os dois os desligam do mesmo jeito.
void gfx_girar(float rad, float cx, float cy) {
  giroOn = (giroOn & 2) | (rad != 0.0f);
  giroLayout[0] = rad; giroLayout[1] = cx; giroLayout[2] = cy;
}
void gfx_sem_girar(void) { giroOn &= 2; }
void gfx_virar(float rad, float cx, float cy, float dist) {
  giroOn = (giroOn & 1) | (rad != 0.0f ? 2 : 0);
  viraLayout[0] = cx; viraLayout[1] = cy;
  viraLayout[2] = cosf(rad) - 1.0f; viraLayout[3] = sinf(rad) / dist;
}
void gfx_sem_virar(void) { giroOn &= 1; }
// cos/sin do giro no plano e os quatro numeros do uVira, em pixels do alvo.
static void giroUniformes(float g[4], float v[4]) {
  float e = escAtiva;
  g[0] = 1.0f; g[1] = g[2] = g[3] = 0.0f;
  v[0] = v[1] = v[2] = v[3] = 0.0f;
  if (giroOn & 1) {
    g[0] = cosf(giroLayout[0]); g[1] = sinf(giroLayout[0]);
    g[2] = giroLayout[1] * e;   g[3] = giroLayout[2] * e;
  }
  if (giroOn & 2) {
    v[0] = viraLayout[0] * e; v[1] = viraLayout[1] * e;
    v[2] = viraLayout[2];     v[3] = viraLayout[3] / e;
  }
}
#define GFX_TR_RECT(x, y, w, h) do { if (gfxTr.on) { \
    x = gfxTr.ox + ((x) - gfxTr.ox) * gfxTr.s + gfxTr.dx; \
    y = gfxTr.oy + ((y) - gfxTr.oy) * gfxTr.s + gfxTr.dy + gfxCascDy(y); \
    w *= gfxTr.s; h *= gfxTr.s; } } while (0)
// A grade fisica da tela para o texto (gfx.h): so quando o desenho vai direto
// a ela, sem ampliacao, transformacao ou giro, e a escala nao e 1:1.
int gfx_texto_grade(float *ex, float *ey) {
  static int ligado = -1;   // NUVIO_OPT_OFF=txtgrade: a grade antiga
  if (ligado < 0) ligado = !gfx_opt_fora("txtgrade");
  if (!ligado || escAtiva != 1.0f || gfxTr.on || giroOn || miniAtiva ||
      telaW != telaRealW || telaH != telaRealH || uTelaW != NV_TELA_W || uTelaH != NV_TELA_H) return 0;
  *ex = (float)telaRealW / NV_TELA_W; *ey = (float)telaRealH / NV_TELA_H;
  return *ex != 1.0f || *ey != 1.0f;
}
#define ESC_REAL_INI() float escGuard_ = escAtiva; int trGuard_ = gfxTr.on, giGuard_ = giroOn; escAtiva = 1.0f; gfxTr.on = 0; giroOn = 0
#define ESC_REAL_FIM() escAtiva = escGuard_; gfxTr.on = trGuard_; giroOn = giGuard_

static GLuint snapFbo = 0, snapTex = 0;
static GLuint fundoFixoFonte;  // zero tambem invalida o nome GL reciclado
static int snapW = 0, snapH = 0;
// O alvo de tela guardado enquanto o desenho vai para o snapshot: gfx_recorte
// converte layout em pixel pelo tamanho do ALVO, e com o da tela o recorte de
// uma fileira caia no lugar errado do FBO.
static int snapTelaW = 0, snapTelaH = 0, snapAtivo = 0;
// E o alvo que estava ligado antes: volta para ELE, e nao para o 0. Mesma
// disciplina de gfx_desfocado — quem desenha a tela num FBO (os testes de
// captura com janela escondida) nao perde o alvo no meio do quadro.
static GLint snapFboAnt = 0, snapVpAnt[4];
// Dois alvos: o desfoque gaussiano e separavel, entao uma passada escreve no
// segundo e a outra volta para o primeiro.
static GLuint borFbo[4] = {0,0,0,0}, borTex[4] = {0,0,0,0};
static int borW = 0, borH = 0;

static const char *VS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "attribute vec2 aPos;\n"
  "uniform vec4 uRect;\n"
  "uniform vec2 uTela;\n"
  // MARGEM DE 1 PX NOS MODOS DE SDF. O quad era o proprio rect, entao tudo que
  // o SDF pintasse com d > 0 caia fora dele e era cortado: a metade de fora da
  // rampa da borda sumia nos lados retos (a borda saia dura, com degrau de
  // pixel quando o rect anda em fracao) e o GFX_ANEL, que era centrado na
  // borda, perdia a metade de fora do traco nos lados retos e a mantinha nos
  // cantos — traco de 1 px no reto e 2 px na curva, o contorno "quebrado".
  // Com a margem a rampa inteira cabe no quad; vUv continua 0..1 NO RECT (a
  // margem sai com vUv um pouco fora disso, e o SDF da cobertura 0 la).
  // uMargem e 0 nos modos sem SDF (texto, icones, rampas) e no retangulo de
  // canto vivo (raio 0), que seguem iguais — ver gfx_rect.
  // Rect vazio ou invertido nao cresce: a divisao abaixo nao pode ver zero.
  "uniform float uMargem;\n"
  "varying highp vec2 vUv;\n"
  // vAmb: a posicao do fragmento NA TELA, em 0..1 (x da esquerda, y de
  // baixo — a orientacao de gl_FragCoord), para ler a luz ambiente assada.
  // E o mesmo numero que gl_FragCoord.xy dividido pelo tamanho do alvo dava,
  // so que interpolado do vertice. MEDIDO na C9 (Mali-G71): a coordenada de
  // textura derivada de gl_FragCoord no fragmento custava ~15 ms por passada
  // de tela cheia (home nas fileiras a 45 fps; 60 so com esta troca);
  // interpolada, nada. Nos centros de pixel os dois numeros sao iguais.
  "varying highp vec2 vAmb;\n"
  // uSub: o PEDACO do rect que o quad cobre (x0, y0, x1, y1 em fracao dele;
  // (0,0,1,1) = o rect inteiro). vUv continua medido no rect inteiro, entao o
  // fragmento de um pedaco e o MESMO do desenho inteiro — e o que deixa
  // gfx_sombra_vazada pular o miolo de uma sombra que um painel opaco cobre.
  // A margem de 1 px so cresce nos lados do pedaco que sao borda do rect.
  "uniform vec4 uSub;\n"
  // uGiro: rotacao de grupo (gfx_girar) — cos, sin e o pivo em pixels. O
  // default de um uniform recem-linkado e 0, e por isso gfx_iniciar manda
  // (1, 0, 0, 0) a todo programa: com cos 0 tudo colapsaria no pivo.
  "uniform vec4 uGiro;\n"
  // uVira: giro em torno do eixo vertical (gfx_virar) — pivo, cos - 1 e
  // sin / distancia. Zero, o default do GL, e a identidade. O w do vertice
  // leva a perspectiva: a arte e o texto afinam junto, sem dobrar na diagonal.
  "uniform vec4 uVira;\n"
  // O density solve do GFX_VIDRO, uma vez por retangulo em vez de uma vez por
  // fragmento. As cinco amostras e o resultado sao uniformes no desenho; em
  // GPUs com vertex texture units isso tira cinco leituras redundantes de cada
  // pixel de vidro. vDensNeed < 0 pede o caminho do fragmento.
  "uniform sampler2D uTexV;\n"
  "uniform vec4 uDensV;\n"
  "uniform vec4 uAmostraV;\n"
  "varying highp float vDensNeed;\n"
  "float vd_lum_v(vec3 c){ return dot(c * c, vec3(0.2126, 0.7152, 0.0722)); }\n"
  "void main(){\n"
  "  vDensNeed = -1.0;\n"
  "#ifdef NV_VTEX\n"
  "  if (uDensV.w > 0.5) {\n"
  "    float lg = vd_lum_v(texture2D(uTexV, uAmostraV.xy).rgb);\n"
  "    lg = max(lg, vd_lum_v(texture2D(uTexV, uAmostraV.xy + uAmostraV.zw).rgb));\n"
  "    lg = max(lg, vd_lum_v(texture2D(uTexV, uAmostraV.xy - uAmostraV.zw).rgb));\n"
  "    lg = max(lg, vd_lum_v(texture2D(uTexV, uAmostraV.xy + vec2(uAmostraV.z, -uAmostraV.w)).rgb));\n"
  "    lg = max(lg, vd_lum_v(texture2D(uTexV, uAmostraV.xy - vec2(uAmostraV.z, -uAmostraV.w)).rgb));\n"
  // Sem `lg > x ? .. / lg : 0.0`: a GPU calcula os dois lados, e com a amostra preta
  // (lg = 0) a divisao da infinito e o painel inteiro sai preto (C9, 26/12/2026).
  "    vDensNeed = 1.0 - sqrt(uDensV.x / max(lg, max(uDensV.x, 0.0001)));\n"
  "  }\n"
  "#endif\n"
  "  vec2 a = mix(uSub.xy, uSub.zw, aPos);\n"
  "  vec2 sg = mix(-step(uSub.xy, vec2(0.0)), step(vec2(1.0), uSub.zw), aPos);\n"
  "  vec2 e = sg * uMargem * step(0.5, min(uRect.z, uRect.w));\n"
  "  vUv = a + e / max(uRect.zw, vec2(0.5));\n"
  "  vec2 p = uRect.xy + a * uRect.zw + e;\n"
  "  vec2 dg = p - uGiro.zw;\n"
  "  p = uGiro.zw + vec2(dg.x*uGiro.x - dg.y*uGiro.y, dg.x*uGiro.y + dg.y*uGiro.x);\n"
  "  vec2 dv = p - uVira.xy;\n"
  "  float w = 1.0 + dv.x*uVira.w;\n"
  "  p = uVira.xy + vec2(dv.x + dv.x*uVira.z, dv.y) / w;\n"
  "  vAmb = vec2(p.x/uTela.x, 1.0-p.y/uTela.y);\n"
  "  gl_Position = vec4((p.x/uTela.x*2.0-1.0)*w, (1.0-p.y/uTela.y*2.0)*w, 0.0, w);\n"
  "}\n";

// O SDF corrige pela proporcao do rect (uAspect), senao o canto de um card
// landscape sai oval.
// UM PROGRAMA POR MODO. Antes isto era um shader unico com um `uniform int
// uModo` e oito caminhos. Mesmo com o if sendo coerente para o desenho inteiro,
// a GPU reserva registradores pelo PIOR caminho do shader, e menos
// registradores livres significa menos fragmentos em voo ao mesmo tempo — a
// Mali-G71 desta TV entregava ~40fps com apenas duas camadas de tela cheia.
// Com um programa enxuto por modo cada desenho usa so o que precisa.
// Tamanho da copia desfocada (gfx_desfocado); o GFX_SNAP precisa dele no shader.
#define NV_DESF_W 96
#define NV_DESF_H 54
#define NV_STR_(x) #x
#define NV_STR(x) NV_STR_(x)

#include "gfx_sgsr.h"
#include "arte_medida.h"
#include "gfx_upscale.h"

static const char *FS_CABECA =
  NV_GLSL_PREFIXO
  // YaGL (emulador Tizen 10) trata `!` e `defined` com mesma precedencia e
  // associatividade a esquerda em `#if`, causando SIGSEGV em `#if !defined(...)`.
  "#ifndef GL_ES\n"
  "#define NV_TEM_HIGHP 1\n"
  "#else\n"
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
  "#define NV_TEM_HIGHP 1\n"
  "#endif\n"
  "#endif\n"
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
  "varying highp vec2 vUv;\n"
  "varying highp vec2 vAmb;\n"
  "#else\n"
  "varying mediump vec2 vUv;\n"
  "varying mediump vec2 vAmb;\n"
  "#endif\n"
  "uniform sampler2D uTex;\n"
  "uniform float uFoco;\n"
  "uniform float uBorda;\n"
  "uniform float uVarre;\n"
  "uniform vec4  uVeu;     // GFX_CARD: dois veus da base (fracao, alfa)\n"
  "#ifdef NV_TEM_HIGHP\n"
  "uniform highp vec2 uPar;\n"
  "#else\n"
  "uniform mediump vec2 uPar;\n"
  "#endif\n"
  "uniform float uRaio;\n"
  "uniform vec4  uCor;\n"
  "uniform float uAspect;\n"
  // NITIDEZ DA ARTE (dono, C9, 25/12/2026: "icones, imagens" moles). O filtro e
  // MIPMAP_NEAREST e arredonda o nivel: com a arte entre 1,41x e 2x o tamanho do
  // desenho (a qualidade Alta decodifica a 1,6x) ele descia um nivel e AMPLIAVA uma
  // copia menor que a tela. Meio nivel a menos: nunca usa copia menor que o desenho.
  "#define NV_NIT -0.5\n"
  "uniform float uTexAsp;   // w/h da TEXTURA; 0 = nao ajustar\n"
  "uniform float uForceCover;\n"
  "uniform float uVeuTela;   // GFX_CARD: os veus de borda da tela de perfis, no fragmento (gfx.h)\n"
  "uniform vec4  uJan;\n"
  // A COR DO FUNDO DA PAGINA, para as rampas que dissolvem a arte nela
  // (destaque, destaque cheio, detalhe). Era vec3(0.051) cravado em cada uma;
  // com o tema dinamico estilizado o fundo e tingido (layout.h,
  // NV_COR_FUNDO_R), e a rampa cravada deixaria uma emenda onde a arte acaba.
  "uniform vec3  uFundo;\n"
  "uniform vec3  uAcento;\n"
  // Cor viva: paradas do degrade, relogio, luzes de regiao e o "vazar" das
  // rampas (imersiva: a arte se apaga em alfa em vez de se fundir no fundo,
  // e o que aparece por tras e a luz ambiente). Cada programa so declara de
  // fato o que usa — o resto some no link e volta -1.
  "uniform vec3  uGrad0;\n"
  "uniform vec3  uGrad1;\n"
  "uniform vec3  uGrad2;\n"
  "uniform float uTempo;\n"
  "uniform vec3  uReg0;\n"
  "uniform vec3  uReg1;\n"
  "uniform vec3  uReg2;\n"
  "uniform vec3  uReg3;\n"
  "uniform float uVaza;\n"
  "uniform vec4  uDin;\n"
  // A LUZ AMBIENTE ASSADA, LIDA PELO PROPRIO SHADER DA ARTE (30/09/2026).
  //
  // Com o tema imersivo o destaque de tela cheia sai com alfa = 1 - rampa
  // (uVaza) e e MISTURADO sobre a luz ambiente pintada antes dele: duas
  // camadas de tela cheia, uma delas com a leitura da tela que a mistura
  // exige. MEDIDO na C9 (Mali-G71, home parada, imersiva): 44 fps; sem o
  // destaque, 60; sem a luz, 53. Aqui a luz entra como SEGUNDA TEXTURA
  // (uAmb, unidade 1, em coordenadas de tela) e a mistura e feita no
  // fragmento: mix(c, amb, rampa) e exatamente c*a + amb*(1-a) com
  // a = 1 - rampa, o mesmo pixel do blend, so que OPACO e sem a leitura da
  // tela. O quad da luz por baixo deixa de ser pintado (gfx_ambiente
  // "pendente", ver gfx_rect). uAmbOn liga o caminho; a UV da luz e vAmb, a
  // posicao na tela vinda do vertex shader — nao gl_FragCoord (ver o VS).
  // One page scrim for both the expanding window and settled Detail.
  "float nv_detail_veil(vec2 uv){\n"
  "  float ax = uv.x < 0.45 ? mix(0.8,0.35,uv.x/0.45) : mix(0.35,0.0,clamp((uv.x-0.45)/0.25,0.0,1.0));\n"
  "  float ay = uv.y < 0.25 ? 0.0 : uv.y < 0.55 ? mix(0.0,0.55,(uv.y-0.25)/0.30) : mix(0.55,0.92,(uv.y-0.55)/0.45);\n"
  "  return 1.0-(1.0-ax)*(1.0-ay);\n"
  "}\n"
  "uniform sampler2D uAmb;\n"
  "uniform float uAmbOn;\n"
  // CAMADAS DO DESTAQUE NUMA PASSADA SO (gfx_hero_camadas, GFX_*_CAM). Durante o
  // crossfade a arte que sai e a que entra eram DUAS passadas de tela cheia
  // misturadas sobre a luz pintada antes: tres
  // telas, duas delas lendo a tela. MEDIDO na C9 (Mali-G71): 42 ms por quadro
  // enquanto durava, em toda troca de destaque da navegacao; a mesma passada
  // opaca, ~4 ms. Aqui o fragmento faz a conta que o blend fazia, na ordem:
  // fundo (luz assada ou cor do fundo), depois a camada B
  // (uTexB/uAlfaB, a arte que sai), depois a camada A (uTex/uCor.a). Cada
  // camada passa pelo mesmo nv_dither que passava sozinha, entao o pixel e o
  // do blend a menos do arredondamento do mixer de 8 bits.
  "uniform sampler2D uTexB;\n"
  "uniform float uTexAspB;\n"
  "uniform float uAlfaB;\n"
  // DITHER DOS DEGRADES (25/09/2026, foto do dono: "o gradiente fica duro").
  //
  // MEDIDO na captura do framebuffer da C9 (Mali-G71, R8G8B8A8): a luz do
  // canto da gaveta de Categorias sobe de (18,18,20) a (23,28,33) em 43 faixas
  // de 1/255 de ~10 px cada; a luz do painel de previa, (20,20,22)->(21,21,24)
  // em faixas de ate 171 px. O degrau e SEMPRE 1/255 — nunca 2 dentro de uma
  // rampa —, entao nao e precisao do shader nem superficie de 16 bits: e o
  // 8 bits do framebuffer num degrade escuro e de pouco contraste, que o OLED
  // mostra como contorno. Remedio: ruido de meio degrau antes de quantizar.
  //
  // O ruido entra NA COR, dividido pelo alfa. Com o blend
  // SRC_ALPHA/ONE_MINUS_SRC_ALPHA o resultado e c*a + dst*(1-a): somar n/a em
  // c desloca o pixel final em exatamente n, sem saber o destino. Ruido no
  // alfa nao resolveria o RGB sobre GL — o deslocamento seria n*|c-dst|, diferente por canal e
  // quase nulo num veu sobre fundo escuro. O clamp limita o deslocamento ao
  // fisicamente possivel ([-c*a, (1-c)*a]): num veu preto o ruido so clareia,
  // o que ainda desfaz o contorno. Opaco (a = 1) e o ruido puro.
  //
  // Ruido: interleaved gradient noise (Jimenez) sobre gl_FragCoord, parado no
  // tempo — ruido temporal cintilaria. Precisa de highp (o fract de 52,98*x
  // em fp16 vira padrao); sem highp, Bayer 4x4, exato em fp16. Custo: ~6 ALU.
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
  "#define NV_HP highp\n"
  "#else\n"
  "#define NV_HP mediump\n"
  "#endif\n"
  "#ifdef NV_MATERIAL_FOLHA\n"
  "uniform NV_HP float uOrigemRuido;\n"
  "#define NV_PIXEL (gl_FragCoord.xy + vec2(uOrigemRuido, 0.0))\n"
  "#else\n"
  "#define NV_PIXEL gl_FragCoord.xy\n"
  "#endif\n"
  "float nv_ruido_bayer(){\n"
  "  NV_HP vec2 g = NV_PIXEL;\n"
  "  NV_HP vec2 qh = fract(g * 0.25);\n"
  "  mediump vec2 q = qh;\n"
  "  mediump vec2 b1 = step(0.5, q);\n"
  "  mediump vec2 b0 = step(0.5, q * 2.0 - b1);\n"
  "  mediump vec2 bx = vec2(b0.x, b1.x);\n"
  "  mediump vec2 by = vec2(b0.y, b1.y);\n"
  "  mediump vec2 m = 0.5 * bx + (0.75 - bx) * by;\n"
  "  return m.x + m.y * 0.25 + 0.03125;\n"
  "}\n"
  "#ifdef NV_DITHER_BAYER\n"
  "float nv_ruido(){ return nv_ruido_bayer(); }\n"
  "#else\n"
  "#ifdef NV_TEM_HIGHP\n"
  "float nv_ruido(){\n"
  "  NV_HP vec2 g = NV_PIXEL;\n"
  "  highp float f = fract(dot(g, vec2(0.06711056, 0.00583715)));\n"
  "  return fract(52.9829189 * f);\n"
  "}\n"
  "#else\n"
  "float nv_ruido(){ return nv_ruido_bayer(); }\n"
  "#endif\n"
  "#endif\n"
  // 2x2 BAYER (levels 0, .5, .75, .25 — the classic matrix), ~7 ALU ops. The
  // 4x4 above costs ~23 ops (two mod/floor/dot/fract rounds plus the tail), and
  // on the GPUs that run with light effects every op per pixel is what the
  // frame is made of: MEASURED on the TCL Smart TV Pro (Mali-G52, GPU timer
  // query, 06/10/2026) ~0.25 ms per shader op per full screen, so a dithered
  // full-screen veil paid ~4 ms for the dither alone. With a 1/255 amplitude
  // four levels already break the band into steps the eye does not resolve.
  "float nv_ruido_leve(){\n"
  "  NV_HP vec2 g = NV_PIXEL;\n"
  "  NV_HP vec2 f = fract(g * 0.5);\n"
  "  vec2 p = step(0.5, f);\n"
  "  return 0.5 * p.x + 0.75 * p.y - p.x * p.y + 0.125;\n"
  "}\n"
  // uLeve > 0.5 = EFEITOS LEVES (gpunivel.h, nivel 1): o ruido passa a ser o
  // BAYER 4x4 (mediump, exato em fp16, poucas ALU) em vez do highp. Antes a
  // cor saia SEM ruido nenhum, e as faixas de 8 bits voltavam justamente nas
  // TVs mais fracas — MEDIDO na TCL Smart TV Pro (Mali-G52, fica no nivel 1:
  // "[gpu-nivel] decidido: fica no nivel 1", 40 fps), dono 02/10: "o fundo
  // ta com o degrade ruim na TCL". O desvio e uniforme para o desenho
  // inteiro, entao todo fragmento toma o mesmo lado.
  "uniform float uLeve;\n"
  "uniform float uDither;\n"
  // NV_RUIDO_FIXO: o programa ja nasce com UM dos dois. A escolha por uniform faz
  // a GPU contar os dois em cada ponto.
  "#ifndef NV_RUIDO_FIXO\n"
  "#define NV_RUIDO_FIXO (uLeve > 0.5 ? nv_ruido_leve() : nv_ruido())\n"
  "#endif\n"
  "vec4 nv_dither(vec3 c, float a){\n"
  "  if (uDither == 0.0) return vec4(c, a);\n"
  "  float n = (NV_RUIDO_FIXO - 0.5) * (uDither / 255.0);\n"
  // The TV mixes the video plane using framebuffer alpha. RGB noise alone
  // cannot break its bands. Opaque/transparent endpoints must stay exact;
  // over opaque GL content the separate alpha blend still yields one.
  "  float ad = (a > 0.0 && a < 1.0) ? clamp(a + 2.0*n, 0.0, 1.0) : a;\n"
  "  return vec4(clamp(c + n / max(a, 0.004), 0.0, 1.0), ad);\n"
  "}\n"
  // uAlt = altura do rect em PIXELS DO ALVO. O SDF mede em fracao da altura,
  // entao 1 px la e 1/uAlt; e o que deixa a rampa da borda com 1 px em
  // qualquer tamanho (ver borda() em FS_SDF).
  "uniform float uAlt;\n"
  // O inicio do arco participa de uma rampa de 0.003 volta. So os dois
  // aneis precisam preservar o angulo ate a subtracao em fract().
  "#ifdef NV_INICIO_ARCO\n"
  "uniform NV_HP float uDesliza;\n"
  "#else\n"
  "uniform float uDesliza;\n"
  "#endif\n"
  // GFX_TEXTO faux bold: line scale and copy offsets. mediump would put a
  // ~1000-texel line up to half a texel off (soft or shimmering glyphs).
  "uniform NV_HP vec3 uPeso;\n"
  // O fundo social (GFX_SOCIAL), como funcao da posicao na tela (y para
  // baixo), para o modo SOCIAL e para servir de fundo em gfx_hero_camadas.
  "vec3 nv_social(vec2 p){\n"
  "  float glow = 1.0-smoothstep(0.0,0.95,length((p-vec2(0.88,0.18))*vec2(1.0,1.25)));\n"
  "  float ribbon = 1.0-smoothstep(0.04,0.40,abs(p.y-0.12-p.x*0.44));\n"
  "  vec3 c = mix(vec3(0.105,0.065,0.095),vec3(0.40,0.14,0.18),glow);\n"
  "  c += vec3(0.065,0.028,0.020)*ribbon*glow;\n"
  "  c = mix(c,vec3(0.047,0.045,0.055),smoothstep(0.44,1.0,p.y));\n"
  "  return c;\n"
  "}\n";

// SDF de retangulo arredondado, corrigido pela proporcao — sem a correcao o
// canto de um card landscape sai oval.
//
// p E q EM highp (onde a GPU tem): o parametro era mediump e rebaixava o vUv
// highp para fp16 na entrada. fp16 tem 11 bits de mantissa: num cartao de
// 1500x900 o p.x anda em degraus de 1/2048 da altura, e a posicao da borda
// erra ate 0,4 px (simulado em fp16; 0,3 px numa linha de Ajustes de
// 1200x96, 0,1 px numa pilula) — com rampa de 1 px isso e borda tremida. q =
// |p| - b e pequeno perto da borda (erro simulado depois: 0,02 px). A luz
// estreita do foco usa a distancia em NV_HP ate o smoothstep. A mascara
// borda() e os demais consumidores continuam recebendo float comum.
//
// borda(d) e a cobertura com rampa de UM PIXEL centrada na borda. Era
// smoothstep(0.006,-0.006,d): 1,2% da ALTURA, que numa pilula de 56 px da
// 0,7 px (serrilha nas pontas) e num painel de 900 px da 11 px (borda
// borrada). Um clamp linear sobre a distancia em pixels e o antialias de SDF
// de livro, e custa menos que o smoothstep.
static const char *FS_SDF =
  "NV_HP float sdf(NV_HP vec2 uv, NV_HP float r, NV_HP float asp){\n"
  "  NV_HP vec2 p = (uv - 0.5) * vec2(asp, 1.0);\n"
  "  NV_HP vec2 qh = abs(p) - (vec2(0.5*asp, 0.5) - r);\n"
  "  return min(max(qh.x,qh.y),0.0) + length(max(qh,0.0)) - r;\n"
  "}\n"
  "float borda(float d){ return clamp(0.5 - d * uAlt, 0.0, 1.0); }\n"
  // Rect with square corners (uRaio 0, the full-screen passes): the SDF would
  // give 1 in every pixel of the quad (uAlt is 8192 there, the ramp is a step
  // at the rect edge, and the quad IS the rect). ~15 ops per pixel saved on
  // every full-screen veil, destaque and background; a uniform branch costs
  // nothing on Mali. The rounded case is untouched.
  "float bordaR(NV_HP vec2 uv, float r, float asp){ return r > 0.0 ? borda(sdf(uv, r, asp)) : 1.0; }\n";

// "cover": recorta o excedente em vez de deformar a arte.
static const char *FS_COVER =
  "vec2 coverAsp(vec2 uv, float asp){\n"
  "  if (asp <= 0.0) return uv;\n"
  "  float ra = uAspect / asp;\n"
  "  if (ra > 1.0) uv.y = (uv.y - 0.5) / ra + 0.5;\n"
  "  else          uv.x = (uv.x - 0.5) * ra + 0.5;\n"
  "  return uv;\n"
  "}\n"
  "vec2 cover(vec2 uv){ return coverAsp(uv, uTexAsp); }\n"
  "";

// PONTILHADO DOS DEGRADES ESCUROS (OLED; dono, 24/12/2026: "consigo ver as linhas").
// O quadro que sai daqui ja era liso, mas a TV o converte para brilho+cor de video em
// 8 bits e arredonda DE NOVO, com menos niveis (16-235): ruido fraco, ou com o brilho
// compensado entre canais, some nessa conta e a escada volta no painel. Escolhido por
// simulacao dessa conversao: azul triangular, independente por canal, +-1,5 nivel, em
// ciclo de 4 quadros (o olho soma os quatro). nv_azul_min e a dose dos alvos assados.
// A curva e as 4 fases vem prontas em texturas (azulLigar): por ponto, so uma leitura.
// NV_ESC = quantas vezes os alvos pequenos guardam a cor (mais niveis no escuro).
#define NV_ESC "2.5"
#define NV_ESC_SALA "3.5"   // o teto de luz da sala deixa cada canal abaixo de 0,28
#define FS_AZUL \
  "uniform sampler2D uAzul;\n" \
  "uniform float uDose;\n" \
  "vec3 nv_azul(){\n" \
  "  NV_HP vec2 g = gl_FragCoord.xy * 0.015625;\n" \
  "  return (texture2D(uAzul, g).rgb * 2.0 - 1.0) * uDose;\n" \
  "}\n" \
  "vec3 nv_azul_min(){\n" \
  "  if (uDither == 0.0) return vec3(0.0);\n" \
  "  NV_HP vec2 g = gl_FragCoord.xy * 0.015625;\n" \
  "  vec3 t = texture2D(uAzul, g).rgb * 2.0 - 1.0, k = 1.0 - abs(t);\n" \
  "  return sign(t) * (1.0 - k * k) * (0.5 / 255.0);\n" \
  "}\n"
// GLSL ES 1.00, 8.3: smoothstep exige limites crescentes. A descida e o
// complemento da subida. Nos arcos, use a distancia ate o fim para evitar
// arredondar separadamente dois limites separados por apenas 0.003 volta.
static const char *FS_CORPO[GFX_NMODOS] = {
  // GFX_CARD — arte inteira com cantos e especular no foco (sem zoom nem corte)
  "uniform float uReflexo;\n"
  "#ifdef HERO_CARD\n"
  "uniform vec4 uHeroiVeu;\n"
  "#endif\n"
  // VARIANTE ENXUTA (ver "PROGRAMAS ENXUTOS"): cartao em repouso, sem foco, sem
  // contain e sem os veus da tela de perfis. O mesmo pixel do corpo inteiro.
  "#ifdef NV_VAR_REPOUSO\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  vec3 cor = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb * 0.80;\n"
  "#ifdef NV_VAR_VEU\n"
  "  float yb = 1.0 - vUv.y;\n"
  "  float t1 = 1.0 - smoothstep(0.42, 1.0, yb / max(uVeu.x, 0.001));\n"
  "  float t2 = 1.0 - smoothstep(0.42, 1.0, yb / max(uVeu.z, 0.001));\n"
  "  float v = 1.0 - (1.0 - uVeu.y * t1 * t1) * (1.0 - uVeu.w * t2 * t2);\n"
  "  cor = mix(cor, vec3(0.02, 0.02, 0.03), v);\n"
  "#endif\n"
  "  gl_FragColor = vec4(cor, m * uCor.a);\n"
  "}\n"
  // O CARTAO EM FOCO, sem `discard`, sem contain e sem os veus dos perfis: o miolo
  // opaco (varMiolo) sai sem mistura e a GPU nem sombreia o fundo e a sombra que
  // ele esconde. O mesmo pixel do corpo inteiro.
  "#elif defined(NV_VAR_FOCO)\n"
  "void main(){\n"
  "  NV_HP float d = sdf(vUv, uRaio, uAspect);\n"
  "  vec3 cor = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "  float e = (dot(vUv-0.5, vec2(0.5029,-0.8644)) + uPar.x*3.0 + uVarre) * 3.0;\n"
  "  cor += exp(-e*e) * (0.16 + 0.10*min(abs(uVarre),1.0)) * uFoco * uReflexo;\n"
  "  cor *= (0.80 + 0.20*uFoco);\n"
  "  cor += (1.0 - smoothstep(0.0,0.010,abs(d))) * uFoco * 0.35 * uBorda;\n"
  "  if (uVeu.y > 0.0 || uVeu.w > 0.0) {\n"
  "    float yb = 1.0 - vUv.y;\n"
  "    float t1 = 1.0 - smoothstep(0.42, 1.0, yb / max(uVeu.x, 0.001));\n"
  "    float t2 = 1.0 - smoothstep(0.42, 1.0, yb / max(uVeu.z, 0.001));\n"
  "    float v = 1.0 - (1.0 - uVeu.y * t1 * t1) * (1.0 - uVeu.w * t2 * t2);\n"
  "    cor = mix(cor, vec3(0.02, 0.02, 0.03), v);\n"
  "  }\n"
  "  gl_FragColor = vec4(cor, borda(d) * uCor.a);\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  // Modern episode images keep square lower corners above the text panel.
  "  NV_HP float d = sdf(vUv, uVeu.x < -1.5 && vUv.y > 0.5 ? 0.0 : uRaio, uAspect);\n"
  "  float m = borda(d);\n"
  "  if (m <= 0.001) discard;\n"
  // COVER VIRA CONTAIN quando a arte foge muito da moldura (issue #89):
  // catalogo como o Xperience declara fileira deitada mas serve o poster
  // retrato de sempre — cover num card 16:9 cortava ~60% da altura. Aqui
  // a amostragem abre no eixo oposto e a faixa recebe a cor do esqueleto,
  // a mesma do card vazio. Dentro de +/-25% de proporcao segue cover.
  "#ifdef HERO_CARD\n"
  "  vec3 cor = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "#else\n"
  "  float ra = uAspect / max(uTexAsp, 0.01);\n"
  "  float contem = (uForceCover < 0.5 && uTexAsp > 0.05 && (ra < 0.80 || ra > 1.25)) ? 1.0 : 0.0;\n"
  "  vec2 uv0 = cover(vUv);\n"
  "  if (contem > 0.5) {\n"
  "    uv0 = vUv;\n"
  "    if (ra > 1.0) uv0.x = (uv0.x - 0.5) * ra + 0.5;\n"
  "    else          uv0.y = (uv0.y - 0.5) / ra + 0.5;\n"
  "  }\n"
  // SEM OVER-SCAN E SEM ZOOM NO FOCO (issue #176). Havia aqui uma amostragem a
  // 0.94 em repouso e 0.89 com foco (3% e ate 5,5% cortados de cada borda,
  // "reserva de parallax" do Top Shelf da Apple) mais o deslocamento uPar. So
  // que a arte que chega e o cartaz inteiro, e provedores como o TopPosters
  // gravam a nota na BASE da imagem: o foco a cortava justo onde ela mora. Quem
  // cresce no foco e o cartao inteiro (moldura + arte, home.c), nunca a arte
  // por dentro. uPar segue so na luz, que nao corta nada.
  "  vec2 uv = uv0;\n"
  "  vec3 cor = (contem > 0.5 && (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0))\n"
  "    ? vec3(0.173)\n"
  "    : texture2D(uTex, clamp(uv, 0.0, 1.0), NV_NIT).rgb;\n"
  "#endif\n"
  "  if (uFoco > 0.004) {\n"
  // uVarre = a LUZ ENTRANDO (revela.h): a faixa nasce fora do canto
  // inferior esquerdo e desliza ate o repouso; em 0 e o especular de sempre.
  // Um pouco mais forte enquanto anda, para o olho seguir a passagem.
  "    float e = (dot(vUv-0.5, vec2(0.5029,-0.8644)) + uPar.x*3.0 + uVarre) * 3.0;\n"
  "    cor += exp(-e*e) * (0.16 + 0.10*min(abs(uVarre),1.0)) * uFoco * uReflexo;\n"
  "    cor *= (0.80 + 0.20*uFoco);\n"
  // O REBORDO E OPCIONAL (Ajustes > Borda no cartaz em foco). O resto do
  // bloco de foco fica: o cartaz em foco continua mais claro e com o
  // especular, entao desligar a borda nao deixa o foco invisivel.
  "    cor += (1.0 - smoothstep(0.0,0.010,abs(d))) * uFoco * 0.35 * uBorda;\n"
  "  } else cor *= 0.80;\n"
  // THE EDGE VEILS OF THE PROFILE PICKER, IN THE CARD (gfx_card_veu_tela_atual).
  // Over a black background a black veil of alpha v is cor *= (1 - v), so the
  // poster wall can carry the two veils itself: the same ramps as GFX_VEU_TOPO
  // (0..330 px, 0.92) and GFX_VEU_BAIXO (780..1080 px, 0.95), measured on the
  // screen (vAmb.y counts from the bottom). Same pixel, two full-width passes
  // less per frame (0.59 screens). MEASURED on the TCL Smart TV Pro
  // (Mali-G52): the picker frame is fill-bound at ~7-8 ms per screen.
  "#ifndef HERO_CARD\n"
  "  if (uVeuTela > 0.5) {\n"
  "    NV_HP float sy = 1.0 - vAmb.y;\n"
  "    float vt = (1.0 - smoothstep(0.15, 1.0, sy / 0.3055556)) * 0.92;\n"
  "    float tb = clamp((sy - 0.7222222) / 0.2777778, 0.0, 1.0);\n"
  "    float gb = tb * tb * (3.0 - 2.0 * tb); gb = gb * gb * 0.95;\n"
  "    cor *= (1.0 - vt) * (1.0 - gb);\n"
  "  }\n"
  "#endif\n"
  // O VEU DA BASE NO MESMO FRAGMENTO DA ARTE (gfx_veu_card_atual). Desenhado
  // como passada separada, ele e a arte dividiam a MESMA cobertura de borda:
  // no pixel da borda a arte entra com m e o veu escurece so m dela, entao
  // ali sobra arte quase sem veu — um fio claro na base e na curva de baixo
  // do card (fotos do dono, 01/10/2026). Aqui o veu escurece a arte inteira
  // e so depois a borda recorta. Mesma rampa do GFX_BRILHO_TOPO com
  // uPar = (1, 0.42) sobre um retangulo de `fracao` da altura.
  // Compile the tint only for Hero artwork; ordinary cards keep their shader.
  "#ifdef HERO_CARD\n"
  "  float a = (1.0-smoothstep(0.30,0.66,vUv.x))*uHeroiVeu.a;\n"
  "  cor = mix(cor, uHeroiVeu.rgb, a);\n"
  "#endif\n"
  // Opaque episode art carries its black veil and watched tint in one pass.
  "  if (uVeu.x < 0.0) {\n"
  "    float t = clamp(vUv.y, 0.0, 1.0);\n"
  "    float g = mix(0.06, 0.18, smoothstep(0.00, 0.22, t));\n"
  "    g = mix(g, 0.62, smoothstep(0.22, 0.52, t));\n"
  "    g = mix(g, 0.86, smoothstep(0.52, 0.82, t));\n"
  "    g = mix(g, 0.95, smoothstep(0.82, 1.00, t));\n"
  "    if (uVeu.x < -1.5) g = smoothstep(0.55, 1.0, t) * 0.65;\n"
  "    cor = mix(vec3(0.133), cor, uVeu.y) * (1.0 - g) * (1.0 - uVeu.z);\n"
  "  } else if (uVeu.y > 0.0 || uVeu.w > 0.0) {\n"
  "    float yb = 1.0 - vUv.y;\n"
  "    float t1 = 1.0 - smoothstep(0.42, 1.0, yb / max(uVeu.x, 0.001));\n"
  "    float t2 = 1.0 - smoothstep(0.42, 1.0, yb / max(uVeu.z, 0.001));\n"
  "    float v = 1.0 - (1.0 - uVeu.y * t1 * t1) * (1.0 - uVeu.w * t2 * t2);\n"
  "    cor = mix(cor, vec3(0.02, 0.02, 0.03), v);\n"
  "  }\n"
  "  gl_FragColor = uVeu.x < 0.0 ? nv_dither(cor, m * uCor.a) : vec4(cor, m * uCor.a);\n"
  "}\n"
  "#endif\n",

  // GFX_SOMBRA — mancha difusa atras do item em foco
  "void main(){\n"
  "  float d = sdf(vUv, uRaio, uAspect);\n"
  // MANCHA COM QUEDA RADIAL: 1 no centro, 0 na borda do retangulo, com a
  // curva ao quadrado para a luz morrer devagar. Era smoothstep(0.22,-0.03,d)
  // — um disco solido com 20% de penumbra, que na tela de perfis saia como
  // uma laje colorida. A cor vem de uCor (preto = sombra; a cor de um perfil
  // = luz ambiente em perfilsel.c). Nao havia chamador em src/ antes disso.
  // uPar.x > 0: a queda e de uPar.x PIXELS a partir da borda (o box-shadow
  // do CSS), e nao da metade da altura. Numa peca ALTA e estreita (a rail do
  // menu, 88 x 700) a distancia em fracao da altura nunca passava de ~0,06 e
  // a mancha nao aparecia. uAlt e a altura em px do alvo.
  "  float t = uPar.x > 0.0 ? clamp(-d * uAlt / uPar.x, 0.0, 1.0)\n"
  "                         : clamp(-d * 2.0, 0.0, 1.0);\n"
  "  gl_FragColor = nv_dither(uCor.rgb, t * t * uFoco * uCor.a);\n"
  "}\n",

  // GFX_COR — retangulo/pilula de cor solida
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a*m);\n"
  "}\n",

  // GFX_HERO — arte da faixa superior, dissolvendo no fundo.
  //
  // As duas rampas sao as do app web, MEDIDAS nos pseudo-elementos de
  // .home-modern-hero-media (getComputedStyle, nao leitura de folha):
  //
  //   ::before  horizontal, cobrindo os 639px ESQUERDOS de 1421 (= 45% da UV):
  //             #0d0d0d -> 0.86 em 22% -> 0.56 em 46% -> 0.16 em 76% -> 0
  //   ::after   vertical, altura toda:
  //             0 ate 82% -> 0.25 em 89.2% -> 0.65 em 95.5% -> solido no fim
  //
  // Sao rampas LINEARES POR PARTES, entao a conta usa clamp e nao smoothstep:
  // um smoothstep unico nao passa pelos pontos intermediarios (em 89.2% dava
  // 0.35 no lugar de 0.25) e e justamente o miolo da rampa que se enxerga.
  //
  // O que estava aqui antes vinha do app da Apple: o fade vertical comecava em
  // 45% da altura, quase o dobro de cedo, e o horizontal MULTIPLICAVA a cor
  // (c*0.35) em vez de fundir no fundo — o que deixava a borda dura visivel em
  // vez de dissolver.
  "void main(){\n"
  "  float xd = vUv.x - uDesliza;\n"
  "  float dentro = step(0.0, xd) * step(xd, 1.0);\n"
  "  vec3 c = texture2D(uTex, clamp(cover(vec2(xd, vUv.y)), 0.0, 1.0), NV_NIT).rgb;\n"
  "  vec3 bg = uFundo;\n"   // #0d0d0d fora do estilizado
  "  float y = vUv.y;\n"
  "  float av = clamp((y-0.820)/0.072,0.0,1.0)*0.25\n"
  "           + clamp((y-0.892)/0.063,0.0,1.0)*0.40\n"
  "           + clamp((y-0.955)/0.045,0.0,1.0)*0.35;\n"
  "  float t = vUv.x/0.45;\n"
  "  float ah = 1.0 - clamp(t/0.22,0.0,1.0)*0.14\n"
  "                 - clamp((t-0.22)/0.24,0.0,1.0)*0.30\n"
  "                 - clamp((t-0.46)/0.30,0.0,1.0)*0.40\n"
  "                 - clamp((t-0.76)/0.24,0.0,1.0)*0.16;\n"
  "  ah *= step(vUv.x, 0.45);\n"
  // uPar.x > 0.5 = SO AS RAMPAS, como veu com alpha: por cima do trailer que
  // toca atras do canvas no lugar da arte (trailer.h). Mesma regra do
  // GFX_DETALHE.
  "  if (uPar.x > 0.5) { vec3 vb = (uAmbOn > 0.5) ? texture2D(uAmb, vAmb).rgb : bg;\n"
  "    gl_FragColor = nv_dither(vb, clamp(ah + av - ah*av, 0.0, 1.0) * uCor.a); return; }\n"
  "  if (uAmbOn > 0.5) { vec3 amb = texture2D(uAmb, vAmb).rgb;\n"
  "    gl_FragColor = nv_dither(mix(c, amb, clamp(ah + av - ah*av, 0.0, 1.0)), 1.0); return; }\n"
  "  if (uVaza > 0.5) { gl_FragColor = nv_dither(c, uCor.a * dentro * (1.0 - clamp(ah + av - ah*av, 0.0, 1.0))); return; }\n"
  "  c = mix(c, bg, clamp(ah + av - ah*av, 0.0, 1.0));\n"
  "  gl_FragColor = nv_dither(c, uCor.a * dentro);\n"
  "}\n",

  // GFX_VEU — escurece a base E a esquerda, onde fica o texto sobreposto
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  float gb = smoothstep(0.34, 1.0, vUv.y);\n"
  "  float ge = (1.0 - smoothstep(0.0, 0.62, vUv.x)) * 0.78;\n"
  // Hero A uses a tinted horizontal veil; other callers keep the original ramp.
  "  float a = uPar.x > 0.5 ? 1.0-smoothstep(0.30,0.66,vUv.x) : clamp(gb+ge-gb*ge,0.0,1.0);\n"
  "  gl_FragColor = nv_dither(uPar.x > 0.5 ? uCor.rgb : vec3(0.0), a*uCor.a*m);\n"
  "}\n",

  // GFX_TEXTO — a forma da letra vem do ALPHA da textura, nunca do RGB
  "void main(){\n"
  // uFoco = 1 - gfx_hdr_ui (UI em HDR, esmaecer.h); 0 fora do HDR.
  "  vec4 g = texture2D(uTex, vUv, NV_NIT);\n"
  // EAmXJ: avaliacao em prata. uPar = inicio e largura do glifo, uRaio = centro do reflexo.
  "  if (uPar.y < -1.0 && uPar.x >= 0.0) {\n"
  "    float d = uPar.x + vUv.x * (-1.0-uPar.y) + (0.5-vUv.y)*0.26;\n"
  "    float e = (d-uRaio)*9.0;\n"
  "    vec3 metal = mix(vec3(0.73,0.84,0.82),vec3(1.0),0.52+0.48*cos(12.0*d+2.4));\n"
  "    metal = mix(metal,vec3(1.0),0.76*exp(-e*e));\n"
  "    gl_FragColor = vec4(metal*(1.0-uFoco),g.a*uCor.a); return;\n"
  "  }\n"
  // Negative uPar.x composes snapped faux-bold copies of the cached glyphs.
  "  if (uPar.x < 0.0) {\n"
  "    NV_HP vec2 uv = vec2(vUv.x / uPeso.x, vUv.y);\n"
  "    g = texture2D(uTex, uv, NV_NIT);\n"
  "    g.a *= step(uv.x, 1.0) * uCor.a;\n"
  "    vec3 rgb = g.rgb * g.a;\n"
  "    if (uPeso.y >= 0.0) {\n"
  "      NV_HP vec2 p = uv - vec2(uPeso.y, 0.0);\n"
  "      vec4 h = texture2D(uTex, p, NV_NIT);\n"
  "      float a = h.a * uCor.a * step(0.0, p.x) * step(p.x, 1.0);\n"
  "      rgb = h.rgb * a + rgb * (1.0-a); g.a = a + g.a * (1.0-a);\n"
  "    }\n"
  "    if (uPeso.z >= 0.0) {\n"
  "      NV_HP vec2 p = uv - vec2(uPeso.z, 0.0);\n"
  "      vec4 h = texture2D(uTex, p, NV_NIT);\n"
  "      float a = h.a * uCor.a * step(0.0, p.x) * step(p.x, 1.0);\n"
  "      rgb = h.rgb * a + rgb * (1.0-a); g.a = a + g.a * (1.0-a);\n"
  "    }\n"
  "    gl_FragColor = vec4(rgb / max(g.a, 0.00001) * uCor.rgb * (1.0-uFoco), g.a); return;\n"
  "  }\n"
  // Positive uPar.y enables sub-rect UV scaling (uPar = active/bucket scale,
  // uRaio = half-texel inset) for bucketed RGBA subtitle textures.
  "  if (uPar.y > 0.0) {\n"
  "    vec2 uv = min(vUv * uPar, max(uPar - vec2(uRaio), vec2(0.0)));\n"
  "    g = texture2D(uTex, uv, NV_NIT);\n"
  "    gl_FragColor = vec4(g.rgb * (1.0 - uFoco), g.a * uCor.a); return;\n"
  "  }\n"
  // uPar.x liga o tint RGB do texto em cache; logos mantem a cor original.
  "  vec3 tint = uPar.x > 0.5 ? uCor.rgb : vec3(1.0);\n"
  "  gl_FragColor = vec4(g.rgb * tint * (1.0 - uFoco), g.a * uCor.a);\n"
  "}\n",

  // GFX_FUNDO — arte desfocada por mipmap (uFoco carrega o bias), com o
  // gradiente medido no aparelho: claro no topo, quase preto na base, vinheta
  "void main(){\n"
#ifdef NV_DESKTOP_UI
  // Approved Mac picker: sharp upper art, progressively softer lower art.
  "  if (uPar.x > 0.5) {\n"
  "    vec2 uv=vUv; float ratio=uAspect/max(uTexAsp,0.001);\n"
  "    if(ratio>1.0) uv.y=(uv.y-0.5)/ratio+0.5; else uv.x=(uv.x-0.5)*ratio+0.5;\n"
  // Backdrops intentionally have no mip pyramid; use a small Gaussian kernel.
  "    vec2 step=vec2(14.0/1440.0,14.0/867.0)*smoothstep(0.12,0.85,vUv.y);\n"
  "    vec3 c=vec3(0.0);\n"
  "    for(int y=-2;y<=2;y++) for(int x=-2;x<=2;x++) {\n"
  "      float wx=x==0?6.0:(x==-1||x==1?4.0:1.0),wy=y==0?6.0:(y==-1||y==1?4.0:1.0);\n"
  "      c+=texture2D(uTex,clamp(uv+vec2(float(x),float(y))*step,0.0,1.0), NV_NIT).rgb*wx*wy/256.0;\n"
  "    }\n"
  "    gl_FragColor=nv_dither(mix(c,uCor.rgb,uFoco),uCor.a); return;\n"
  "  }\n"
#endif
  // A textura ja chega desfocada pelo gaussiano de duas passadas.
  "  vec3 cb = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y), NV_NIT).rgb;\n"
  // Curva conferida contra uma captura do app da Apple na mesma TV: a base
  // dele fica bem mais escura que a minha estava (L~39 contra L~84 a 5/6 da
  // altura) e a vinheta lateral e bem mais funda (L~55 na borda contra L~139 no
  // centro, no topo). Sem escurecer a base o texto branco das secoes de baixo
  // perde contraste; sem a vinheta a pagina nao tem centro.
  // A queda comeca tarde: no original o fundo se mantem claro ate perto da
  // metade e so entao escurece. Perseguir o brilho ABSOLUTO da referencia seria
  // erro — ele depende da arte do titulo, que e outra — entao o que se copia
  // aqui e a forma da curva.
  // Comeca a cair mais cedo e de mais baixo: com o pico em 1.12 a faixa do
  // meio ficava clara demais e o texto cinza dos cards sem foco sumia dentro
  // dela. O fundo existe para dar cor a pagina, nao para competir com o texto.
  "  float ky = mix(0.92, 0.05, smoothstep(0.16, 0.98, vUv.y));\n"
  "  float vg = 1.0 - 0.66 * (1.0 - smoothstep(0.0, 0.46, min(vUv.x, 1.0 - vUv.x)));\n"
  "  gl_FragColor = nv_dither(cb * ky * vg, uCor.a);\n"
  "}\n",

  // GFX_VEU_TOPO — degrade de cima para baixo, sob o cabecalho fixo
  "void main(){\n"
  "  gl_FragColor = nv_dither(vec3(0.0), (1.0 - smoothstep(0.15,1.0,vUv.y))*uCor.a);\n"
  "}\n",

  // GFX_SNAP — imagem ja pronta: sem SDF, sem efeito, so o quad.
  // uPar.y > 0.5 diz que a fonte e um FBO: como o alvo de render tem a origem
  // no canto INFERIOR e o resto do app trabalha com y crescendo para baixo, a
  // imagem sai de cabeca para baixo se lida direto.
  // uFoco > 0: um veu de cor uCor.rgb com essa forca na MESMA passada (o veu
  // de 28% da "Arte borrada", gfx_luz_canal_desenhar); mix com 0 devolve a
  // textura exata. uPar.x > 0.5: a cor sai pelo nv_dither (o Frost). Os outros
  // chamadores passam 0 nos dois.
  // uPar.x > 1.5: a fonte e a copia desfocada de NV_DESF_W x NV_DESF_H
  // esticada na tela inteira (o fundo do Cinema). O bilinear puro, ~20x
  // ampliado, deixa as emendas dos texels a vista em losangos que o dither nao
  // apaga; o B-spline cubico por 4 leituras bilineares (GPU Gems 2, cap. 20)
  // tem derivada continua e a rampa sai lisa.
  "vec3 nv_bspline(vec2 uv){\n"
  "  vec2 ts = vec2(" NV_STR(NV_DESF_W) ".0, " NV_STR(NV_DESF_H) ".0);\n"
  "  vec2 p = uv * ts - 0.5, f = fract(p), c = p - f + 0.5;\n"
  "  vec2 f2 = f * f, f3 = f2 * f, e = 1.0 - f;\n"
  "  vec2 w0 = e * e * e / 6.0, w1 = (4.0 - 6.0 * f2 + 3.0 * f3) / 6.0;\n"
  "  vec2 w3 = f3 / 6.0, w2 = 1.0 - w0 - w1 - w3;\n"
  "  vec2 g0 = w0 + w1, g1 = w2 + w3;\n"
  "  vec2 a = (c - 1.0 + w1 / g0) / ts, b = (c + 1.0 + w3 / g1) / ts;\n"
  "  return g0.y * (g0.x * texture2D(uTex, a, NV_NIT).rgb + g1.x * texture2D(uTex, vec2(b.x, a.y), NV_NIT).rgb)\n"
  "       + g1.y * (g0.x * texture2D(uTex, vec2(a.x, b.y), NV_NIT).rgb + g1.x * texture2D(uTex, b, NV_NIT).rgb);\n"
  "}\n"
  "void main(){\n"
  "  vec2 uv = (uPar.y > 0.5) ? vec2(vUv.x, 1.0 - vUv.y) : vUv;\n"
  "  vec3 t = uPar.x > 1.5 ? nv_bspline(uv) : texture2D(uTex, uv, NV_NIT).rgb;\n"
  "  vec3 c = mix(t, uCor.rgb, uFoco);\n"
  "  gl_FragColor = uPar.x > 0.5 ? nv_dither(c, uCor.a) : vec4(c, uCor.a);\n"
  "}\n",

  // GFX_PLAY — triangulo apontando para a direita. Existe como primitiva
  // porque depender do glifo U+25B6 da fonte e loteria: se a familia embarcada
  // nao tiver o caractere, o simbolo simplesmente nao aparece, e desenhar um
  // retangulo no lugar (o que eu tinha feito) fica pior que nao ter nada.
  "void main(){\n"
  "  NV_HP float dy = abs(vUv.y - 0.5) * 2.0;\n"
  "  float m = (1.0 - smoothstep(-0.02, 0.02, vUv.x - (1.0 - dy)));\n"
  "  if (m <= 0.001) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_BLUR — uma passada de desfoque gaussiano de 9 amostras. uPar da a
  // direcao e o passo (horizontal numa passada, vertical na outra). Separar em
  // duas passadas custa 18 leituras em vez das 81 de um kernel 9x9.
  // uFoco > 0,5: pontilha antes de guardar (as copias desfocadas). Um desfoque
  // largo em 256 niveis vira escada, e quem o clareia mostra o degrau na OLED.
  FS_AZUL
  "void main(){\n"
  "  vec3 c = texture2D(uTex, vUv, NV_NIT).rgb * 0.1633;\n"
  "  c += (texture2D(uTex, vUv + uPar, NV_NIT).rgb        + texture2D(uTex, vUv - uPar, NV_NIT).rgb)        * 0.1531;\n"
  "  c += (texture2D(uTex, vUv + uPar*2.0, NV_NIT).rgb    + texture2D(uTex, vUv - uPar*2.0, NV_NIT).rgb)    * 0.1224;\n"
  "  c += (texture2D(uTex, vUv + uPar*3.0, NV_NIT).rgb    + texture2D(uTex, vUv - uPar*3.0, NV_NIT).rgb)    * 0.0836;\n"
  "  c += (texture2D(uTex, vUv + uPar*4.0, NV_NIT).rgb    + texture2D(uTex, vUv - uPar*4.0, NV_NIT).rgb)    * 0.0477;\n"
  "  if (uFoco > 0.5) c += nv_azul_min();\n"
  "  gl_FragColor = vec4(c, 1.0);\n"
  "}\n",

  // GFX_DETALHE — backdrop da tela de titulo, ja com a vinheta.
  //
  // MEDIDO no app web (getComputedStyle em .series-detail-vignette, nao leitura
  // de folha): um linear-gradient(90deg) de #0d0d0d indo a transparente, com
  // NOVE paradas — 0%:1.00  7.8%:0.95  17.16%:0.84  28.08%:0.70  40.56%:0.52
  // 51.48%:0.34  60.84%:0.18  70.2%:0.07  78%:0. Depois de 78% a arte aparece
  // limpa. Como no hero da home, sao rampas LINEARES POR PARTES: um smoothstep
  // unico erra o miolo, que e justamente onde o texto branco se apoia.
  //
  // A arte entra em "cover" com ancoragem CENTRAL, que e o que o web faz na
  // pratica: a regra e `background-position:100% 0`, mas o backdrop e 16:9 num
  // quadro 16:9 e nao sobra nada para deslocar.
  "void main(){\n"
  "  vec3 c = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  // O Cinema B ja aplica os veus depois da arte. Com vinheta zero, inclusive
  // no crossfade, nao calcular a curva CSS nem amostrar a luz que pesa zero.
  "  if (uFoco == 0.0 && uPar.x <= 0.5) {\n"
  "    gl_FragColor = nv_dither(c, uAmbOn > 0.5 ? 1.0 : uCor.a); return;\n"
  "  }\n"
  "  vec3 bg = uFundo;\n"   // #0d0d0d fora do estilizado
  "  float x = vUv.x;\n"
  // CURVA LISA NO LUGAR DAS RAMPAS (dono, 29/09/2026: "o gradiente do
  // detalhe ainda esta duro"). As oito rampas lineares por partes do web tem
  // quinas de inclinacao em cada parada; na TV, com 8 bits por canal, cada
  // quina vira uma faixa visivel, e a ultima (78%) termina com inclinacao
  // nao-nula — a arte "comeca" numa linha. 1 - smoothstep(0, 0.82, x) passa
  // pelas mesmas paradas com erro <= 0,05 (0.975/0.887/0.507/0.166/0.055 contra
  // 0.95/0.84/0.52/0.18/0.07) e chega a zero com inclinacao zero.
  //
  // E a BASE: a arte terminava seca na borda de baixo, onde a pagina continua
  // no fundo liso. Uma rampa vertical nos ultimos 30% leva a arte ao fundo sem
  // borda; as duas se combinam como camadas (1-(1-a)(1-b)).
  "  float a = 1.0 - smoothstep(0.0, 0.82, x);\n"
  "  float ab = smoothstep(0.70, 1.0, vUv.y) * 0.92;\n"
  "  a = 1.0 - (1.0 - a) * (1.0 - ab);\n"
  // Approved detail v2 CSS stops, fused into the existing dithered pass.
  "  if (uPar.y > 0.5) {\n"
  "    a = nv_detail_veil(vUv);\n"
  "  }\n"
  // uFoco = FORCA da vinheta: 1 no topo, 0 com a pagina rolada. No web a
  // vinheta e uma CAMADA IRMA do backdrop e tem opacidade propria — ao rolar,
  // `.detail-scrolled` leva a arte a 0.15 E a vinheta a 0 (components.css:17348).
  // Aqui os dois estao fundidos num modo so, por fill rate (ver gfx.h:21-25),
  // entao a opacidade da vinheta precisa entrar como uniforme. Sem isto ela
  // ficava em forca TOTAL sobre uma arte ja a 15%, e os 78% da esquerda — que e
  // exatamente onde o texto se apoia — viravam preto solido.
  // uPar.x > 0.5 = SO A VINHETA, como veu com alpha, sem textura. E o que a
  // pagina desenha por cima do trailer (trailer.h): o video e um plano ATRAS
  // do canvas, visto por um furo, e o texto do titulo precisa do mesmo
  // escuro a esquerda que teria sobre a arte. Mesmo perfil, mesma uFoco.
  "  if (uPar.x > 0.5) { gl_FragColor = nv_dither(bg, clamp(a,0.0,1.0) * uFoco * uCor.a); return; }\n"
  "  if (uAmbOn > 0.5) { vec3 amb = texture2D(uAmb, vAmb).rgb;\n"
  "    gl_FragColor = nv_dither(mix(c, amb, clamp(a,0.0,1.0) * uFoco), 1.0); return; }\n"
  "  if (uVaza > 0.5) { gl_FragColor = nv_dither(c, uCor.a * (1.0 - clamp(a,0.0,1.0) * uFoco)); return; }\n"
  "  c = mix(c, bg, clamp(a,0.0,1.0) * uFoco);\n"
  "  gl_FragColor = nv_dither(c, uCor.a);\n"
  "}\n",

  // GFX_HERO_CHEIO — hero ocupando a tela inteira.
  //
  // MEDIDO nos pseudo-elementos de .home-modern-hero-media com
  // `modernHeroFullScreenBackdropEnabled` ligado (1920x1062 em 0,0):
  //
  //   ::before  horizontal, cobrindo os 1248px ESQUERDOS de 1920 (= 65%):
  //             #0d0d0d -> 0.90 em 22% -> 0.80 em 46% -> 0.42 em 76% -> 0
  //   ::after   vertical, altura toda:
  //             0 ate 64% -> 0.35 em 74.8% -> 0.75 em 85.6% -> solido no fim
  //
  // As paradas percentuais sao as MESMAS do hero em faixa; o que muda e a
  // cobertura (65% da largura em vez de 45%) e a profundidade. Faz sentido: com
  // a arte ocupando a tela toda, o texto precisa de mais fundo escuro sob ele.
  "void main(){\n"
  "  float xd = vUv.x - uDesliza;\n"
  "  float dentro = step(0.0, xd) * step(xd, 1.0);\n"
  "  vec3 c = texture2D(uTex, clamp(cover(vec2(xd, vUv.y)), 0.0, 1.0), NV_NIT).rgb;\n"
  "  vec3 bg = uFundo;\n"
  "  float y = vUv.y;\n"
  "  float av = clamp((y-0.640)/0.108,0.0,1.0)*0.35\n"
  "           + clamp((y-0.748)/0.108,0.0,1.0)*0.40\n"
  "           + clamp((y-0.856)/0.144,0.0,1.0)*0.25;\n"
  "  float t = vUv.x/0.65;\n"
  "  float ah = 1.0 - clamp(t/0.22,0.0,1.0)*0.10\n"
  "                 - clamp((t-0.22)/0.24,0.0,1.0)*0.10\n"
  "                 - clamp((t-0.46)/0.30,0.0,1.0)*0.38\n"
  "                 - clamp((t-0.76)/0.24,0.0,1.0)*0.42;\n"
  "  ah *= step(vUv.x, 0.65);\n"
  "  if (uPar.x > 0.5) { vec3 vb = (uAmbOn > 0.5) ? texture2D(uAmb, vAmb).rgb : bg;\n"
  "    gl_FragColor = nv_dither(vb, clamp(ah + av - ah*av, 0.0, 1.0) * uCor.a); return; }\n"
  "  if (uAmbOn > 0.5) { vec3 amb = texture2D(uAmb, vAmb).rgb;\n"
  "    gl_FragColor = nv_dither(mix(c, amb, clamp(ah + av - ah*av, 0.0, 1.0)), 1.0); return; }\n"
  "  if (uVaza > 0.5) { gl_FragColor = nv_dither(c, uCor.a * dentro * (1.0 - clamp(ah + av - ah*av, 0.0, 1.0))); return; }\n"
  "  c = mix(c, bg, clamp(ah + av - ah*av, 0.0, 1.0));\n"
  "  gl_FragColor = nv_dither(c, uCor.a * dentro);\n"
  "}\n",

  // GFX_ANEL — contorno, cheio ou tracejado, sem miolo.
  //
  // Existe porque o selo de "episodio nao assistido" da pagina de titulo e um
  // ANEL, e com GFX_COR saia um disco cinza. Pintar o miolo da cor do fundo nao
  // resolve: ali o veu esta em 0.06 e o fundo aparece atraves dele, entao o
  // "tampao" ficaria visivel como uma mancha mais clara.
  //
  // O SDF ja existente da a distancia com sinal ate a borda; um anel e
  // simplesmente `abs(d) < espessura`. Por isso este modo custa o mesmo que
  // GFX_COR e serve para retangulo arredondado tanto quanto para circulo (raio
  // 0.5 no menor lado = circulo).
  //
  // Parametros, reaproveitando uPar para nao criar uniform novo:
  //   uPar.x = espessura do traco, na mesma escala normalizada de uRaio
  //            (fracao da ALTURA do rect: 2 px = 2.0/r.h — gfx_anel faz a conta)
  //   uPar.y = numero de tracos do pontilhado; 0 (ou <0.5) = anel continuo
  //
  // O TRACO FICA POR DENTRO DO RECT, de d = -esp ate d = 0, com rampa de 1 px
  // nas duas bordas. Era `smoothstep(esp, esp*0.55, abs(d))`: um traco CENTRADO
  // na borda, com a metade de fora caindo fora do quad. Nos lados retos essa
  // metade era cortada (sobrava o lado de dentro, com a borda de fora dura) e
  // nos cantos ela aparecia. Medido: na pilula "Depois" (56 px, traco de
  // 1,5 px) uma linha de pixel no reto e duas na diagonal da curva; no anel
  // de 3 px do Reproduzir, 2,3 px no reto e 4,4 px a 45 graus. E o mesmo
  // "squircle" que agendaui.c e salvospainel.c descrevem num circulo: reto
  // nos quatro lados (o corte do quad) e cheio nas diagonais. E a rampa era
  // 45% da espessura: abaixo de ~2 px ela tinha menos de 1 px e serrilhava.
  // Agora a espessura e a mesma em todo o contorno e igual a pedida, e a borda
  // de fora do anel coincide com a do rect: anel e miolo desenhados no mesmo
  // rect dao UMA borda so. Anel por fora de outra peca: gfx_anel_fora.
  "void main(){\n"
  "  float d = sdf(vUv, uRaio, uAspect);\n"
  "  float esp = max(uPar.x, 0.0015);\n"
  "  float m = borda(d) * clamp(0.5 + (d + esp) * uAlt, 0.0, 1.0);\n"
  "  if (m <= 0.002) discard;\n"
  "  if (uPar.y > 0.5) {\n"
  "    NV_HP vec2 p = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  "    NV_HP float t = fract((atan(p.y, p.x) / 6.2831853 + 0.5) * uPar.y);\n"
  // Ciclo de 50%: metade traco, metade vao, com as pontas suavizadas para o
  // pontilhado nao cintilar quando o circulo e pequeno.
  "    m *= (1.0 - smoothstep(0.44, 0.56, t));\n"
  "    if (m <= 0.002) discard;\n"
  "  }\n"
  // ARCO (gfx_arco): uPar.y < 0 = comprimento em voltas, a partir de uDesliza
  // (fracao de volta, 0 = topo), no sentido horario.
  "  if (uPar.y < 0.0) {\n"
  "    NV_HP vec2 q = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  "    NV_HP float ta = fract(atan(q.x, -q.y) / 6.2831853 - uDesliza);\n"
  "    m *= smoothstep(0.0, 0.003, ta) * smoothstep(0.0, 0.003, -uPar.y - ta);\n"
  "    if (m <= 0.002) discard;\n"
  "  }\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_OLHO — o olho de "marcar assistido".
  //
  // A lente e a INTERSECCAO de dois discos de raio grande deslocados para cima
  // e para baixo; e a construcao classica da forma de amendoa, e sai mais
  // barata (duas distancias) que tentar dois arcos de Bezier. O contorno e
  // `abs(d) < esp`, como no GFX_ANEL, e a iris e um disco cheio no centro.
  //
  // uPar.x > 0.5 acrescenta o risco na diagonal (estado "nao assistido"): uma
  // faixa em torno da reta y = x, com a borda apagada dos dois lados para o
  // traco nao serrilhar.
  "void main(){\n"
  "  NV_HP vec2 p = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  // Centros a +-0.62 e raio 0.78: a amendoa resultante tem cerca de 1.0 de
  // largura por 0.32 de altura, que e a proporcao do glifo do web.
  "  NV_HP float d = max(length(p - vec2(0.0, 0.62)) - 0.78,\n"
  "                length(p + vec2(0.0, 0.62)) - 0.78);\n"
  // Traco de 0.055 e nao 0.038: ao lado de um "+" de 5px o contorno fino fazia
  // o olho parecer de outra familia de icone. A iris tambem cresceu.
  "  NV_HP float esp = 0.055;\n"
  "  float m = 1.0 - smoothstep(esp*0.45, esp, abs(d));\n"
  "  m = max(m, (1.0 - smoothstep(0.160, 0.185, length(p))));\n"
  // O risco: apaga um sulco no olho e desenha a barra dentro dele, para que o
  // traco se leia por cima da lente como no SVG (que usa dois caminhos).
  // O risco atravessa o olho inteiro, com um sulco de fundo para ele se
  // destacar por cima da lente — e o que o SVG faz com dois caminhos.
  "  if (uPar.x > 0.5) {\n"
  "    NV_HP float r = (p.x - p.y) * 0.7071;\n"
  "    m *= smoothstep(0.045, 0.075, abs(r));\n"
  "    float lim = step(max(abs(p.x), abs(p.y) * 1.6), 0.60);\n"
  "    m = max(m, (1.0 - smoothstep(0.026, 0.045, abs(r))) * lim);\n"
  "  }\n"
  "  if (m <= 0.002) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_FONTES — tres barras empilhadas, a de baixo mais curta: e o simbolo de
  // "lista de fontes". Substituiu o glifo do YouTube no terceiro botao redondo:
  // o app nao toca trailer do YouTube, e um botao que promete o que nao faz e
  // pior que um botao com outra funcao.
  "void main(){\n"
  "  NV_HP vec2 p = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  // Tres barras de 0.12 de altura, centradas em -0.28, 0 e +0.28. A de baixo
  // tem metade da largura, que e o que faz o simbolo ler como lista e nao como
  // grade.
  "  float m = 0.0;\n"
  "  for (int i = 0; i < 3; i++) {\n"
  "    NV_HP float cy = (float(i) - 1.0) * 0.28;\n"
  "    NV_HP float larg = (i == 2) ? 0.24 : 0.46;\n"
  "    NV_HP vec2 q = abs(p - vec2(0.0, cy)) - vec2(larg, 0.06) + 0.06;\n"
  "    NV_HP float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 0.06;\n"
  "    m = max(m, (1.0 - smoothstep(-0.012, 0.012, d)));\n"
  "  }\n"
  "  if (m <= 0.002) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_MARCA — a forma vem do ALPHA, a cor de uCor. Ver a nota em gfx.h.
  "void main(){\n"
  "  float m = texture2D(uTex, vUv, NV_NIT).a;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_VEU_BAIXO — vertical puro, transparente em cima. Ver a nota em gfx.h.
  //
  // A COR VEM DE uCor.rgb e nao e mais preto cravado. Preto cravado obriga quem
  // usa o veu para APAGAR uma arte contra o fundo da pagina a deixar uma
  // emenda: o veu converge para (0,0,0), o fundo e #0D0D0D, e onde a arte
  // termina fica um degrau reto de ponta a ponta da tela. Foi o que a captura
  // da escolha de perfil mostrou. Os tres chamadores anteriores ja passavam
  // 0,0,0, entao para eles nada muda.
  "void main(){\n"
  "  float t = clamp(vUv.y, 0.0, 1.0);\n"
  "  float g = t * t * (3.0 - 2.0 * t);\n"
  "  g = g * g;\n"
  "  gl_FragColor = nv_dither(uCor.rgb, g * uCor.a);\n"
  "}\n",
  // GFX_SOCIAL: broad off-centre light, quiet left side for copy.
  "void main(){\n"
  "  gl_FragColor = nv_dither(nv_social(vUv),uCor.a);\n"
  "}\n",

  // GFX_AVATAR: mascara radial exata. O GFX_CARD usa o SDF de retangulo
  // arredondado e over-scan de parallax; num circulo pequeno isso deixava a
  // aresta irregular e deslocava a fotografia dentro do disco.
  "void main(){\n"
  "  vec2 p=(vUv-0.5)*vec2(uAspect,1.0);\n"
  "  float d=length(p);\n"
  // Rampa de 1 px POR DENTRO do disco (o quad deste modo nao tem margem).
  // Era smoothstep(0.500,0.486): 1,4% da altura, 0,4 px num disco de 27.
  "  float m=clamp((0.5-d)*uAlt,0.0,1.0);\n"
  "  if(m<=0.001) discard;\n"
  // uPar.y sobe a janela do cover (fracao da textura): rosto no alto do retrato.
  "  vec2 uvc=cover(vUv); uvc.y-=uPar.y;\n"
  "  vec3 c=texture2D(uTex,clamp(uvc,0.0,1.0), NV_NIT).rgb;\n"
  "  gl_FragColor=vec4(c,m*uCor.a);\n"
  "}\n",

  // GFX_RETRATO: preserva o enquadramento vertical do profile still e o
  // ancora a direita. Fora da fotografia o shader fica transparente, deixando
  // o hero de base aparecer sem a emenda de um segundo painel.
  "void main(){\n"
  // O pipeline pode entregar JPEG/RGB ou PNG com alpha real. Nao tentamos
  // adivinhar o fundo por luminancia: cabelo e roupa escuros tambem sao pixels
  // validos e um chroma-key heuristico os apagaria. Sem matte, o fallback e a
  // foto inteira com uma dissolucao de borda segura; com alpha, a silhueta
  // fornecida pela origem permanece intacta.
  // Zoom editorial: a referencia nao mostra o retrato inteiro; mostra a
  // cabeca ocupando o hero e saindo pela borda direita. O recorte vertical
  // amplia o rosto sem esticar a textura.
  "  float cropY=0.05;\n"
  "  float cropH=0.78;\n"
  "  float dispW=clamp((uTexAsp/uAspect)/cropH,0.46,0.90);\n"
  "  float x0=1.0-dispW;\n"
  "  float localX=clamp((vUv.x-x0)/dispW,0.0,1.0);\n"
  "  vec2 uv=vec2(localX,cropY+vUv.y*cropH);\n"
  "  float inside=step(x0,vUv.x)*step(vUv.x,1.0);\n"
  "  vec4 pix=texture2D(uTex,clamp(uv,0.0,1.0), NV_NIT);\n"
  "  vec3 c=pix.rgb;\n"
  // Dissolve amplo nas quatro bordas: o retrato se mistura com o banner em
  // vez de denunciar um retangulo cinza. O centro continua inteiro para o
  // rosto manter detalhe e contraste.
  "  float left=smoothstep(0.0,0.28,localX);\n"
  "  float right=1.0-smoothstep(0.82,1.0,localX);\n"
  "  float top=smoothstep(0.0,0.12,vUv.y);\n"
  "  float bottom=1.0-smoothstep(0.68,0.99,vUv.y);\n"
  "  float mask=inside*left*right*top*bottom*pix.a;\n"
  "  if(mask<=0.001) discard;\n"
  "  gl_FragColor=nv_dither(c,uCor.a*mask);\n"
  "}\n",

  // GFX_DISCO: preenchimento circular com antialias. Ao ficar atras do avatar
  // produz um aro perfeito sem esconder pixels da imagem nem criar rebarbas.
  "void main(){\n"
  "  vec2 p=(vUv-0.5)*vec2(uAspect,1.0);\n"
  "  float m=clamp((0.5-length(p))*uAlt,0.0,1.0);\n"
  "  if(m<=0.001) discard;\n"
  "  gl_FragColor=vec4(uCor.rgb,uCor.a*m);\n"
  "}\n",

  // Production illustration: do not crop, recolor, flatten or add fake detail.
  // The caller fits the source aspect within the header, anchored right.
  "void main(){\n"
  "  vec4 c=texture2D(uTex,vUv, NV_NIT);\n"
  "  float edge=smoothstep(0.0,0.32,vUv.x);\n"
  "  edge*=smoothstep(0.0,0.045,vUv.y);\n"
  "  edge*=1.0-smoothstep(0.84,1.0,vUv.y);\n"
  "  gl_FragColor=nv_dither(c.rgb,c.a*uCor.a*edge);\n"
  "}\n",

  // GFX_VEU_CARD — a rampa de cinco paradas do card de episodio, por pixel.
  //
  // Escrita como tres mix() encadeados em vez de um laco: GLSL ES 1.00 nao
  // garante laco com limite variavel, e tres mix compilam para o mesmo punhado
  // de instrucoes que o laco geraria.
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
  "  highp float t = clamp(vUv.y, 0.0, 1.0);\n"
  "  highp float g = mix(0.06, 0.18, smoothstep(0.00, 0.22, t));\n"
  "  g = mix(g, 0.62, smoothstep(0.22, 0.52, t));\n"
  "  g = mix(g, 0.86, smoothstep(0.52, 0.82, t));\n"
  "  g = mix(g, 0.95, smoothstep(0.82, 1.00, t));\n"
  "#else\n"
  "  mediump float t = clamp(vUv.y, 0.0, 1.0);\n"
  "  float g = mix(0.06, 0.18, smoothstep(0.00, 0.22, t));\n"
  "  g = mix(g,   0.62, smoothstep(0.22, 0.52, t));\n"
  "  g = mix(g,   0.86, smoothstep(0.52, 0.82, t));\n"
  "  g = mix(g,   0.95, smoothstep(0.82, 1.00, t));\n"
  "#endif\n"
  "  gl_FragColor = nv_dither(uCor.rgb, uCor.a * g * m);\n"
  "}\n",

  // GFX_BRILHO_TOPO — realce claro no alto, rampa por pixel, cantos do card.
  //
  // A rampa e o smoothstep AO QUADRADO, pelo mesmo motivo escrito em
  // GFX_VEU_BAIXO: com a rampa linear o olho enxerga a segunda derivada e
  // aparece uma emenda onde ela comeca — que e exatamente o "risco" que um
  // retangulo chapado ja fazia, so que mais fraco.
  "void main(){\n"
  "  float d = sdf(vUv, uRaio, uAspect);\n"
  "  float m = borda(d);\n"
  "  if (m <= 0.001) discard;\n"
  // uPar.y > 0 VIRA A RAMPA DE BAIXO PARA CIMA (veu escuro sob a legenda do
  // cartao deitado): cheia da base ate uPar.y e zero em uPar.x, medidos da
  // base. Com uPar.y = 0 a conta e a de sempre, o realce do topo.
  "  float yy = uPar.y > 0.0 ? 1.0 - vUv.y : vUv.y;\n"
  "  float t = 1.0 - smoothstep(uPar.y, max(uPar.x, uPar.y + 0.001), yy);\n"
  "  gl_FragColor = nv_dither(uCor.rgb, uCor.a * t * t * m);\n"
  "}\n",

  // GFX_ARTE — a textura intacta, recortada pelos cantos. Ver a nota em gfx.h.
  // A leitura vem ANTES do discard: depois dele a derivada do vizinho descartado
  // e indefinida e a GPU cai no menor mipmap, um ponto da cor media em cada canto.
  "void main(){\n"
  "  vec4 t = texture2D(uTex, vUv, NV_NIT);\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  // uFoco > 0 = ARTE DE TELA CHEIA COM O VEU DOS AJUSTES NA MESMA PASSADA (so
  // com arte opaca e alfa 1, ver gfx_arte_veu): preto de alfa V(x), V = uFoco
  // no meio, subindo ate uFoco + (1-uFoco)*uPar.x na borda esquerda e
  // uFoco + (1-uFoco)*uPar.y na direita — o mesmo degrade das duas metades de
  // GFX_VEU_CSS, com o mesmo ruido (so clareia, como o do veu preto).
  "  if (uFoco > 0.0) {\n"
  "    float v = uFoco + (1.0 - uFoco) * (vUv.x < 0.5 ? uPar.x * (1.0 - 2.0 * vUv.x) : uPar.y * (2.0 * vUv.x - 1.0));\n"
  "    gl_FragColor = nv_dither(t.rgb * (1.0 - v), 1.0);\n"
  "    return;\n"
  "  }\n"
  "  gl_FragColor = vec4(t.rgb, t.a * uCor.a * m);\n"
  "}\n",

  // GFX_LUZ — a queda radial do GFX_SOMBRA, presa aos cantos do painel. A
  // distancia e medida em fracao da ALTURA nos dois eixos (o x multiplica por
  // uAspect), senao a luz sai oval num painel deitado.
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
  "#define GFX_LUZ_PREC highp\n"
  "#else\n"
  "#define GFX_LUZ_PREC mediump\n"
  "#endif\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  GFX_LUZ_PREC vec2 p = (vUv - uPar) * vec2(uAspect, 1.0);\n"
  // O falloff linear ao quadrado ainda mostrava um limite circular em TVs com
  // pouca precisao de fragmento. Usar highp quando a GPU oferece evita que
  // mediump arredonde as faixas de alfa; o easing cubico abre a penumbra e
  // deixa o falloff no mesmo formato nas TVs GLES2 sem highp.
  "  GFX_LUZ_PREC float t = clamp(1.0 - length(p) / max(uFoco, 0.001), 0.0, 1.0);\n"
  "  GFX_LUZ_PREC float suave = t * t * (3.0 - 2.0 * t);\n"
  "  gl_FragColor = nv_dither(uCor.rgb, suave * suave * uCor.a * m);\n"
  "}\n",

  // GFX_SINO — contorno de sino pequeno e resolvido no fragmento. E usado
  // pelo toast porque uma textura nova poderia ainda estar no fio de decode
  // quando o aviso entra; um glifo nativo precisa estar presente no primeiro
  // frame e continua limpo quando a TV reduz a escala.
  "void main(){\n"
  "  vec2 p = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  "  float dome = length((p - vec2(0.0, 0.035)) / vec2(0.275, 0.285)) - 1.0;\n"
  "  float shell = 1.0 - smoothstep(0.008, 0.045, abs(dome));\n"
  "  shell *= 1.0 - step(0.225, p.y);\n"
  "  vec2 qb = abs(p - vec2(0.0, 0.225)) - vec2(0.31, 0.035);\n"
  "  float bd = length(max(qb, 0.0)) + min(max(qb.x, qb.y), 0.0) - 0.035;\n"
  "  float base = 1.0 - smoothstep(0.008, 0.026, bd);\n"
  "  float top = 1.0 - smoothstep(0.010, 0.028, length((p - vec2(0.0, -0.285)) / vec2(0.045, 0.045)) - 1.0);\n"
  "  float clapper = 1.0 - smoothstep(0.010, 0.028, length((p - vec2(0.0, 0.300)) / vec2(0.055, 0.040)) - 1.0);\n"
  "  float m = max(max(shell, base), max(top, clapper));\n"
  "  if (m <= 0.002) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_ESQUELETO — o card CARREGANDO: a superficie #2C2C2C com uma faixa
  // clara que atravessa a TELA (nao cada card por si). uPar.x = onde a onda
  // esta, em fracao da largura da tela; uPar.y = x do card, na mesma fracao;
  // uFoco = largura do card, idem. Assim os cards de uma fileira acendem em
  // sequencia, como uma so luz passando, e a conta e a mesma do GFX_COR mais
  // um exp — nenhum desenho a mais.
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  float x = uPar.y + vUv.x * uFoco + (1.0 - vUv.y) * 0.05 - uPar.x;\n"
  "  float b = exp(-x*x*70.0);\n"
  "  gl_FragColor = vec4(uCor.rgb + b * 0.05, uCor.a * m);\n"
  "}\n",

  // GFX_LINHA — distancia ao segmento; nucleo liso e halo quadratico. Tudo em
  // unidades da altura do retangulo, que e a unica escala que o shader tem.
  "void main(){\n"
  "  vec2 p = vUv * vec2(uAspect, 1.0);\n"
  "  float g = uRaio;\n"
  "  vec2 a = vec2(g, uPar.x > 0.5 ? 1.0 - g : g);\n"
  "  vec2 b = vec2(uAspect - g, uPar.x > 0.5 ? g : 1.0 - g);\n"
  "  vec2 ab = b - a;\n"
  "  float t = clamp(dot(p - a, ab) / max(dot(ab, ab), 0.000001), 0.0, 1.0);\n"
  "  float d = length(p - a - ab * t);\n"
  "  float nucleo = 1.0 - smoothstep(uFoco * 0.5, uFoco * 1.6, d);\n"
  "  float h = clamp(1.0 - d / max(g, 0.0001), 0.0, 1.0);\n"
  "  float m = max(nucleo, h * h * 0.32);\n"
  "  if (m <= 0.003) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * m);\n"
  "}\n",

  // GFX_CEU — hash de celula sem seno (o seno de numero grande em mediump vira
  // listra na Mali); highp so onde existe.
  "\n#ifdef GL_ES\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#endif\n#endif\n"
  "float h12(vec2 c){\n"
  "  vec3 p3 = fract(vec3(c.xyx) * 0.1031);\n"
  "  p3 += dot(p3, p3.yzx + 33.33);\n"
  "  return fract((p3.x + p3.y) * p3.z);\n"
  "}\n"
  "void main(){\n"
  "  vec2 q = vUv * vec2(uAspect, 1.0);\n"
  "  vec2 gr = q * 58.0 + uPar;\n"
  "  vec2 c = floor(gr);\n"
  "  vec2 f = fract(gr) - 0.5;\n"
  "  float h = h12(c);\n"
  "  float h2 = fract(h * 17.13);\n"
  "  vec2 o = (vec2(h2, fract(h * 31.7)) - 0.5) * 0.55;\n"
  "  float d = length(f - o);\n"
  "  float tw = 0.62 + 0.38 * sin(uFoco * (0.6 + 1.8 * h2) + h * 40.0);\n"
  "  float s = step(0.972, h) * (1.0 - smoothstep(0.02, 0.07 + 0.10 * h2 * h2, d)) * tw * (0.35 + 0.65 * h2);\n"
  "  float s2 = step(0.996, h) * (1.0 - smoothstep(0.0, 0.40, d)) * 0.20;\n"
  // A coluna de leitura (direita) fica com metade das estrelas.
  "  s *= 1.0 - 0.55 * smoothstep(0.68, 0.72, vUv.x);\n"
  "  float n1 = 1.0 - smoothstep(0.0, 0.95, length((q - vec2(uAspect * 0.36, 0.50)) * vec2(0.62, 1.0)));\n"
  "  float n2 = 1.0 - smoothstep(0.0, 0.70, length((q - vec2(uAspect * 0.80, 0.18)) * vec2(0.80, 1.0)));\n"
  "  vec3 base = vec3(0.018, 0.019, 0.030) + uCor.rgb * (0.20 * n1 * n1) + vec3(0.20, 0.24, 0.42) * (0.07 * n2 * n2);\n"
  "  gl_FragColor = nv_dither(base + vec3(0.82, 0.86, 1.0) * (s + s2), 1.0);\n"
  "}\n",

  // GFX_COR_GRAD — o GFX_COR com as tres paradas do degrade no lugar da cor.
  // A direcao e quase horizontal (78/22): num botao deitado o degrade inteiro
  // cabe no que o olho ve, e a sombra fica no canto de baixo a direita, onde a
  // luz de uma superficie iluminada de cima-esquerda cairia. O deslocamento
  // lento (uTempo) e a luz passeando pelo material, ~9 s por volta; o brilho
  // de 6% no topo e o que faz a superficie ler como material e nao como tinta.
  // Com tinta branca, as paradas ja estao no limite de luminosidade. O topo
  // conserva a cor da arte e o relevo vem da sombra na base da pilula.
  "uniform float uGradTintaBranca;\n"
  "vec3 grad3(float t){\n"
  "  t = clamp(t, 0.0, 1.0);\n"
  "  return t < 0.5 ? mix(uGrad0, uGrad1, t * 2.0) : mix(uGrad1, uGrad2, t * 2.0 - 1.0);\n"
  "}\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  float t = vUv.x * 0.78 + vUv.y * 0.22 + 0.10 * sin(uTempo * 0.7);\n"
  "  vec3 base = grad3(t);\n"
  "  vec3 c = uGradTintaBranca > 0.5 ? base * (1.0 - vUv.y * 0.06)\n"
  "                                  : base + (1.0 - vUv.y) * 0.06;\n"
  "  gl_FragColor = nv_dither(c, uCor.a * m);\n"
  "}\n",

  // GFX_ANEL_GRAD — o anel do GFX_ANEL com o degrade GIRANDO em volta dele:
  // a parada clara anda pelo contorno (uma volta a cada ~7 s). E o anel de
  // foco "vivo"; parado com animacoes reduzidas.
  "vec3 grad3(float t){\n"
  "  t = clamp(t, 0.0, 1.0);\n"
  "  return t < 0.5 ? mix(uGrad0, uGrad1, t * 2.0) : mix(uGrad1, uGrad2, t * 2.0 - 1.0);\n"
  "}\n"
  "void main(){\n"
  "  float d = sdf(vUv, uRaio, uAspect);\n"
  "  float esp = max(uPar.x, 0.0015);\n"
  "  float m = borda(d) * clamp(0.5 + (d + esp) * uAlt, 0.0, 1.0);\n"
  "  if (m <= 0.002) discard;\n"
  "  NV_HP vec2 p = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  "  if (uPar.y > 0.5) {\n"
  "    NV_HP float tt = fract((atan(p.y, p.x) / 6.2831853 + 0.5) * uPar.y);\n"
  "    m *= (1.0 - smoothstep(0.44, 0.56, tt));\n"
  "    if (m <= 0.002) discard;\n"
  "  }\n"
  "  if (uPar.y < 0.0) {\n"   // o arco do GFX_ANEL
  "    NV_HP float ta = fract(atan(p.x, -p.y) / 6.2831853 - uDesliza);\n"
  "    m *= smoothstep(0.0, 0.003, ta) * smoothstep(0.0, 0.003, -uPar.y - ta);\n"
  "    if (m <= 0.002) discard;\n"
  "  }\n"
  "  float g = 0.5 + 0.5 * cos(atan(p.y, p.x) - uTempo * 0.9);\n"
  "  gl_FragColor = vec4(grad3(g), uCor.a * m);\n"
  "}\n",

  // GFX_AMBIENTE — quatro luzes de regiao, grandes e macias, respirando.
  //
  // Os centros ficam FORA da tela (a luz entra pelas bordas, como a de uma
  // parede atras da TV) e oscilam alguns por cento em periodos diferentes, e a
  // intensidade de cada uma tambem: nunca duas batem juntas, entao a tela nao
  // "pulsa", ela respira. A cor e a media PONDERADA das luzes e o alfa a soma
  // delas, no maximo 0,72 (era 0,5 e a luz quase nao
  // aparecia) — tinge forte, mas o texto branco por cima ainda le.
  //
  // DITHER: o nv_dither do cabecalho. O daqui somava n/255 na cor E no alfa
  // sem dividir pelo alfa, e com o alfa em no maximo 0,5 o pixel final andava
  // um quarto de degrau — pouco para desfazer a faixa que a C9 mostrava.
  // highp onde existe: a soma das quatro luzes e larga e lenta.
  "\n#ifdef GL_ES\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#endif\n#endif\n"
  "float luz(vec2 q, vec2 c, float r){\n"
  "  float k = 1.0 - smoothstep(0.0, r, length(q - c));\n"
  "  return k * k;\n"
  "}\n"
  "void main(){\n"
  "  float A = uAspect;\n"
  "  vec2 q = vUv * vec2(A, 1.0);\n"
  "  float b = uTempo * 0.35;\n"
  "  float wE = luz(q, vec2(-0.12*A + 0.03*sin(b),         0.55 + 0.06*sin(b*0.7)), 1.30) * (0.85 + 0.15*sin(b*0.9));\n"
  "  float wD = luz(q, vec2( 1.12*A + 0.03*sin(b+2.0),     0.45 + 0.06*cos(b*0.8)), 1.30) * (0.85 + 0.15*sin(b*1.1+1.7));\n"
  "  float wT = luz(q, vec2( 0.55*A + 0.08*sin(b*0.5+1.0), -0.28), 1.15) * (0.85 + 0.15*sin(b*0.7+3.1));\n"
  "  float wB = luz(q, vec2( 0.45*A + 0.08*cos(b*0.6),     1.28), 1.15) * (0.85 + 0.15*sin(b*1.3+4.4));\n"
  "  float w = wE + wD + wT + wB;\n"
  "  vec3 c = (uReg0*wE + uReg1*wD + uReg2*wT + uReg3*wB) / max(w, 0.001);\n"
  "  gl_FragColor = nv_dither(c, min(w, 1.0) * 0.72 * uCor.a);\n"
  "}\n",

  // GFX_VITRINE — ver gfx.h. O veu escurece PARA PRETO (o fundo da pagina e
  // #0D0D0D, indistinguivel dele), sem depender de uFundo. As duas rampas sao
  // as do GFX_VEU (base e esquerda), com a esquerda mais larga: no Dinamica o
  // texto ocupa 40% da largura e no banner do Padrao, 45%.
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  NV_HP vec2 uv = vec2(vUv.x - uDesliza, vUv.y);\n"   // como no GFX_VITRINE_DIN: em mediump a arte tremia 1 texel
  "  float dentro = step(0.0, uv.x) * step(uv.x, 1.0);\n"
  "  NV_HP float ra = uAspect / max(uTexAsp, 0.01);\n"
  "  if (uTexAsp > 0.0) {\n"
  "    if (ra > 1.0) uv.y = uv.y / ra + uPar.x * (1.0 - 1.0 / ra);\n"
  "    else          uv.x = (uv.x - 0.5) * ra + 0.5;\n"
  "  }\n"
  "  vec3 c = texture2D(uTex, clamp(uv, 0.0, 1.0), NV_NIT).rgb;\n"
  // Cinema do Fluxo00. A imagem e os dois veus entram juntos em alfa
  // sobre o fundo vivo. A borda superior nunca cobre a cor de cada perfil.
  "  if (uPar.y < 0.0) {\n"
  "    float fade = smoothstep(0.0, 1.0, vUv.y / -uPar.y);\n"
  "    float esq = uCor.r * max(1.0 - vUv.x / 0.55, 0.0);\n"
  "    float dir = uCor.g * max((vUv.x - 0.55) / 0.45, 0.0);\n"
  "    float base = uCor.b * max((vUv.y - 0.25) / 0.75, 0.0);\n"
  "    c = mix(c, vec3(16.0, 12.0, 11.0) / 255.0, esq + dir);\n"
  "    c = mix(c, vec3(10.0, 9.0, 12.0) / 255.0, base);\n"
  "    gl_FragColor = nv_dither(c, uCor.a * m * dentro * fade);\n"
  "    return;\n"
  "  }\n"
  "  float ge = (1.0 - smoothstep(0.0, 0.62, vUv.x)) * 0.80 * uFoco;\n"
  "  float gb = smoothstep(uCor.r > 0.0 ? uCor.r : 0.38, 1.0, vUv.y) * 0.72 * uFoco;\n"
  "  c *= 1.0 - clamp(ge + gb - ge * gb, 0.0, 1.0);\n"
  "  float d = smoothstep(0.66, 1.0, vUv.y);\n"
  "  float a = uCor.a * m * dentro * (1.0 - uPar.y * d * d);\n"
  "  gl_FragColor = (uLeve > 0.5 && a > 0.5) ? vec4(c, a) : nv_dither(c, a);\n"   // see GFX_VITRINE_DIN
  "}\n",

  // GFX_FUNDO_DIN — ver gfx.h. SO COR: um degrade vertical de uma cor so. O
  // topo e uCor.rgb, a base e essa cor vezes uFoco (a "queda"), com curva suave,
  // e o dither de sempre para a rampa escura nao virar degrau na C9. Sem
  // textura, sem laco, sem SDF: uma multiplicacao por pixel. uPar.x > 0 e o
  // esvanecer de ALFA da base da faixa (o degrad da marca na pagina de
  // colecao): sem ele a borda inferior do rect e um degrau duro.
  FS_AZUL
  // NV_VAR_TAB: o degrade e o pontilhado ja contados em fundoTabela.
  "#ifdef NV_VAR_TAB\n"
  "void main(){\n"
  "  NV_HP float x = gl_FragCoord.x * 0.015625;\n"
  "  gl_FragColor = vec4(texture2D(uTex, vec2(fract(x), vUv.y), NV_NIT).rgb, 1.0);\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  "#ifdef NV_VAR_OPACO\n"
  "  vec3 co = uCor.rgb * mix(1.0, uFoco, smoothstep(0.0, 1.0, vUv.y));\n"
  "  float no = uDither == 0.0 ? 0.0 : ((uLeve > 0.5 ? nv_ruido_leve() : nv_ruido()) - 0.5) * (uDither / 255.0);\n"
  "  gl_FragColor = vec4(co + no, 1.0);\n"
  "  return;\n"
  "#endif\n"
  "  vec3 c = uCor.rgb * mix(1.0, uFoco, smoothstep(0.0, 1.0, vUv.y));\n"
  "  float a = uCor.a;\n"
  "  if (uPar.x > 0.0) a *= 1.0 - smoothstep(uPar.x, uPar.y > uPar.x ? uPar.y : 1.0, vUv.y);\n"
  "  gl_FragColor = vec4(clamp(c + nv_azul(), 0.0, 1.0), a);\n"
  "}\n"
  "#endif\n",

  // GFX_COPIA — ampliacao do alvo interno (gpunivel.c). RGB E ALPHA da
  // textura, que e o que diferencia do GFX_SNAP (la o alpha vem de uCor): o
  // furo de alpha 0 por onde o plano de video aparece tem de sobreviver.
  // NV_VAR_COPIA: a cena parada (gfx_cena_parada), texel a texel, sem ampliar.
  "#ifdef NV_VAR_COPIA\n"
  "void main(){ gl_FragColor = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y), NV_NIT); }\n"
  "#else\n"
  NV_SGSR_SHADER
  "#endif\n",

  // GFX_HERO_CAM / GFX_HERO_CHEIO_CAM — AS CAMADAS DO DESTAQUE NUMA PASSADA
  // (gfx_hero_camadas). Programas PROPRIOS, e nao um ramo nos shaders do
  // destaque: a GPU reserva registradores pelo pior caminho do programa, e
  // com o ramo dentro deles a passada comum do destaque tambem ficou mais
  // lenta (MEDIDO na C9: fileira parada 60 -> 49 fps; a social, 30).
  //
  // O fragmento faz a conta que o blend fazia, na ordem: fundo (luz assada
  // em uAmb ou a cor do fundo), a camada B (uTexB/uAlfaB, a
  // arte que sai) e a camada A (uTex/uCor.a). Cada camada passa pelo mesmo
  // nv_dither e pela mesma rampa que passava sozinha, entao o pixel e o do
  // blend a menos do arredondamento do mixer de 8 bits. As rampas sao as do
  // GFX_HERO e do GFX_HERO_CHEIO, copiadas.
  "void main(){\n"
  "  float xd = vUv.x - uDesliza;\n"
  "  float dentro = step(0.0, xd) * step(xd, 1.0);\n"
  "  vec3 c = texture2D(uTex, clamp(cover(vec2(xd, vUv.y)), 0.0, 1.0), NV_NIT).rgb;\n"
  "  vec3 bg = uFundo;\n"
  "  float y = vUv.y;\n"
  "  float av = clamp((y-0.820)/0.072,0.0,1.0)*0.25\n"
  "           + clamp((y-0.892)/0.063,0.0,1.0)*0.40\n"
  "           + clamp((y-0.955)/0.045,0.0,1.0)*0.35;\n"
  "  float t = vUv.x/0.45;\n"
  "  float ah = 1.0 - clamp(t/0.22,0.0,1.0)*0.14\n"
  "                 - clamp((t-0.22)/0.24,0.0,1.0)*0.30\n"
  "                 - clamp((t-0.46)/0.30,0.0,1.0)*0.40\n"
  "                 - clamp((t-0.76)/0.24,0.0,1.0)*0.16;\n"
  "  ah *= step(vUv.x, 0.45);\n"
  "  float rampa = clamp(ah + av - ah*av, 0.0, 1.0);\n"
  "  vec3 dst = (uAmbOn > 0.5) ? texture2D(uAmb, vAmb).rgb : bg;\n"
  "  vec3 cB = texture2D(uTexB, clamp(coverAsp(vec2(xd, vUv.y), uTexAspB), 0.0, 1.0)).rgb;\n"
  "  vec4 dB = (uVaza > 0.5) ? nv_dither(cB, uAlfaB * dentro * (1.0 - rampa)) : nv_dither(mix(cB, bg, rampa), uAlfaB * dentro);\n"
  "  vec4 dA = (uVaza > 0.5) ? nv_dither(c, uCor.a * dentro * (1.0 - rampa)) : nv_dither(mix(c, bg, rampa), uCor.a * dentro);\n"
  "  dst = mix(dst, dB.rgb, dB.a);\n"
  "  dst = mix(dst, dA.rgb, dA.a);\n"
  "  gl_FragColor = vec4(dst, 1.0);\n"
  "}\n",

  "void main(){\n"
  "  float xd = vUv.x - uDesliza;\n"
  "  float dentro = step(0.0, xd) * step(xd, 1.0);\n"
  "  vec3 c = texture2D(uTex, clamp(cover(vec2(xd, vUv.y)), 0.0, 1.0), NV_NIT).rgb;\n"
  "  vec3 bg = uFundo;\n"
  "  float y = vUv.y;\n"
  "  float av = clamp((y-0.640)/0.108,0.0,1.0)*0.35\n"
  "           + clamp((y-0.748)/0.108,0.0,1.0)*0.40\n"
  "           + clamp((y-0.856)/0.144,0.0,1.0)*0.25;\n"
  "  float t = vUv.x/0.65;\n"
  "  float ah = 1.0 - clamp(t/0.22,0.0,1.0)*0.10\n"
  "                 - clamp((t-0.22)/0.24,0.0,1.0)*0.10\n"
  "                 - clamp((t-0.46)/0.30,0.0,1.0)*0.38\n"
  "                 - clamp((t-0.76)/0.24,0.0,1.0)*0.42;\n"
  "  ah *= step(vUv.x, 0.65);\n"
  "  float rampa = clamp(ah + av - ah*av, 0.0, 1.0);\n"
  "  vec3 dst = (uAmbOn > 0.5) ? texture2D(uAmb, vAmb).rgb : bg;\n"
  "  vec3 cB = texture2D(uTexB, clamp(coverAsp(vec2(xd, vUv.y), uTexAspB), 0.0, 1.0)).rgb;\n"
  "  vec4 dB = (uVaza > 0.5) ? nv_dither(cB, uAlfaB * dentro * (1.0 - rampa)) : nv_dither(mix(cB, bg, rampa), uAlfaB * dentro);\n"
  "  vec4 dA = (uVaza > 0.5) ? nv_dither(c, uCor.a * dentro * (1.0 - rampa)) : nv_dither(mix(c, bg, rampa), uCor.a * dentro);\n"
  "  dst = mix(dst, dB.rgb, dB.a);\n"
  "  dst = mix(dst, dA.rgb, dA.a);\n"
  "  gl_FragColor = vec4(dst, 1.0);\n"
  "}\n",
  // GFX_JANELA — o cartao do carrossel. Ver a nota em gfx.h.
  // uFoco = forca do veu, uPar.x = apagar da pagina rolada, uPar.y = qual veu.
  // Variante enxuta (gfx_janela_veus): a arte e as duas rampas da prancha num
  // fragmento so, um pontilhado. uG4p = deslocamento e escala do cover, ja
  // contados no C; uG4c0/1 = rampa em x, uG4c2/3 = em y (posicoes e alfas).
  "#ifdef NV_VAR_VEUS\n"
  "uniform vec4 uG4c0, uG4c1, uG4c2, uG4c3;\n"
  "uniform NV_HP vec4 uG4p;\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  vec3 c = texture2D(uTex, clamp(uG4p.xy + vUv * uG4p.zw, 0.0, 1.0), NV_NIT).rgb;\n"
  "  c = mix(c, uFundo, uPar.x * (1.0 - uPar.y));\n"
  "  float h = uG4c1.x + dot(clamp((vUv.xx - uG4c0.xz) * uG4c0.yw, 0.0, 1.0), uG4c1.yz);\n"
  "  float v = uG4c3.x + dot(clamp((vUv.yy - uG4c2.xz) * uG4c2.yw, 0.0, 1.0), uG4c3.yz);\n"
  "  float w = 1.0 - (1.0 - h) * (1.0 - v), aj = uCor.a * (1.0 - uPar.x * uPar.y);\n"
  "  float a = 1.0 - (1.0 - aj) * (1.0 - w);\n"
  "  gl_FragColor = nv_dither((c * aj * (1.0 - w) + uCor.rgb * w) / max(a, 0.0001), a * m);\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  NV_HP vec2 u = uJan.xy + vUv * uJan.zw;\n"
  // No estado de CARTAO o veu e so o canto de baixo a esquerda, sob o texto
  // (uPar.y = 0); na pagina cheia, a vinheta do GFX_DETALHE (uPar.y = 1).
  // SO O VEU DO ESTADO EM CENA E CALCULADO: assentado (uPar.y 0 ou 1) o outro
  // conjunto de rampas era computado e jogado fora, ~18 ops por pixel num
  // cartao de 0,8 tela. MEDIDO na TCL Smart TV Pro (Mali-G52, GPU timer): o
  // cartao do titulo custava 15,5 ms, ~90 ops por pixel. Ramo uniforme.
  "  float a;\n"
  "  if (uPar.y < 0.001) {\n"
  "    float ac = (1.0 - smoothstep(0.18, 0.72, u.x)) * smoothstep(0.18, 0.68, u.y);\n"
  "    float base = smoothstep(0.56, 1.0, u.y) * 0.60;\n"
  "    a = 1.0 - (1.0 - ac) * (1.0 - base);\n"
  "  } else if (uPar.y > 0.999) {\n"
  "    a = nv_detail_veil(u);\n"
  "  } else {\n"
  "    float ap = nv_detail_veil(u);\n"
  "    float ac = (1.0 - smoothstep(0.18, 0.72, u.x)) * smoothstep(0.18, 0.68, u.y);\n"
  "    float base = smoothstep(0.56, 1.0, u.y) * 0.60;\n"
  "    ac = 1.0 - (1.0 - ac) * (1.0 - base);\n"
  "    a = mix(ac, ap, uPar.y);\n"
  "  }\n"
  // SO O VEU (uCor.r < 0.5): o trailer toca no cartao, atras do canvas, pelo
  // furo; o veu fica por cima com alpha, para o texto seguir no mesmo escuro.
  "  if (uCor.r < 0.5) { float va = clamp(a, 0.0, 1.0) * uFoco;\n"
  "    va = 1.0 - (1.0 - va) * (1.0 - uPar.x * (1.0 - uPar.y));\n"
  "    gl_FragColor = nv_dither(uFundo, va * uCor.a * m * (1.0 - uPar.x * uPar.y)); return; }\n"
  "  NV_HP vec2 uv = u;\n"
  "  if (uTexAsp > 0.0) { float ra = 1.7777778 / uTexAsp;\n"
  "    if (ra > 1.0) uv.y = (uv.y - 0.5) / ra + 0.5; else uv.x = (uv.x - 0.5) * ra + 0.5; }\n"
  "  vec3 c = texture2D(uTex, clamp(uv, 0.0, 1.0), NV_NIT).rgb;\n"
  // A janela converge para a mesma composicao do GFX_DETALHE: a vinheta
  // revela a base ambiente/Frost, e a rolagem apaga a arte por alfa. No
  // cartao fechado (uPar.y=0) preserva o veu opaco anterior.
  "  float v = clamp(a, 0.0, 1.0) * uFoco;\n"
  "  float e = clamp(uPar.y, 0.0, 1.0);\n"
  "  float vaz = uVaza > 0.5 ? e : 0.0;\n"
  "  c = mix(c, uFundo, v * (1.0 - vaz));\n"
  "  c = mix(c, uFundo, uPar.x * (1.0 - e));\n"
  // Efeitos leves: sem dither onde a arte domina (v < 0.5), como no destaque.
  "  float aj = uCor.a * m * (1.0 - v * vaz) * (1.0 - uPar.x * e);\n"
  "  gl_FragColor = (uLeve > 0.5 && v < 0.5) ? vec4(c, aj) : nv_dither(c, aj);\n"
  "}\n"
  "#endif\n",

  // GFX_VEU_CSS — degrade de uma borda a outra (ver gfx.h). Sem SDF: o veu e
  // sempre um retangulo de borda de tela.
  "void main(){\n"
  "  float d = uPar.x < 0.5 ? 1.0 - vUv.y : uPar.x < 1.5 ? vUv.y : uPar.x < 2.5 ? vUv.x : 1.0 - vUv.x;\n"
  "  d = clamp(d / max(uPar.y, 0.001), 0.0, 1.0);\n"
  "#ifdef NV_VAR_RETA\n"   // uFoco 1: rampa reta, sem o pow
  "  float g = 1.0 - d;\n"
  "#else\n"
  "  float g = uFoco > 0.0 ? pow(1.0 - d, uFoco) : 1.0 - smoothstep(0.0, 1.0, d);\n"
  "#endif\n"
  // uRaio (que este modo nao usa para canto) = um chapado da MESMA cor por
  // baixo do degrade, ja composto: 1-(1-base)(1-veu). 0 = so o degrade.
  "  gl_FragColor = nv_dither(uCor.rgb, uRaio + (1.0 - uRaio) * uCor.a * g);\n"
  "}\n",

  // GFX_MINI — o alvo de uma miniatura (gfx_mini_*): a textura e um FBO
  // (origem embaixo), recortada pelos cantos. uFoco = quanto da altura dela,
  // a partir do alto, cabe no rect (1 = toda).
  // Variante da folha pronta (gfx_folha_desenhar): duas imagens lado a lado vistas pela
  // janela uJan, uFoco entre elas. Atlas alinhado no canto superior direito:
  // uPar = tamanho normalizado de cada imagem, uCor.rg = meio texel.
  "#ifdef NV_VAR_FOLHA\n"
  "void main(){\n"
  "  NV_HP vec2 u = uJan.xy + vUv * uJan.zw;\n"
  "  u = clamp(u * uPar, uCor.rg, uPar - uCor.rg);\n"
  "  NV_HP vec2 cheia = vec2(1.0 - uPar.x + u.x, 1.0 - u.y);\n"
  "  vec3 c = mix(texture2D(uTex, cheia - vec2(uPar.x, 0.0), NV_NIT).rgb, texture2D(uTex, cheia, NV_NIT).rgb, uFoco);\n"
  "  gl_FragColor = nv_dither(c, uCor.a * bordaR(vUv, uRaio, uAspect));\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  vec4 t = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y), NV_NIT);\n"
  "  gl_FragColor = nv_dither(t.rgb / max(t.a, 0.004), t.a * uCor.a * m);\n"
  "}\n"
  "#endif\n",

  // GFX_TEXTURA — a pilula/barra feita do MATERIAL do titulo (cor de destaque
  // "Textura", acentos-mockup.html quadros 8-10). uJan = recorte da textura em
  // UV (origem xy, tamanho zw) ja em "cover" para este rect; uCor.rgb = a cor
  // lisa por baixo (o transparente do logo mostra ela) e uCor.a o alfa; uFoco
  // = forca da textura (1 Textura, 0,35 sutil); uPar.x = alfa do veu atras do
  // rotulo (elipse 62% x 78% em 56%/50%, como o radial-gradient do mockup) e
  // uPar.y = 1 veu branco (tinta escura), 0 preto. Cantos pelo SDF, grao pelo
  // nv_dither.
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  vec4 t = texture2D(uTex, uJan.xy + vUv * uJan.zw, NV_NIT);\n"
  "  vec3 c = mix(uCor.rgb, t.rgb, t.a * uFoco);\n"
  "  vec2 q = (vUv - vec2(0.56, 0.5)) / vec2(0.62, 0.78);\n"
  "  c = mix(c, vec3(uPar.y), uPar.x * clamp(1.0 - length(q), 0.0, 1.0));\n"
  "  gl_FragColor = nv_dither(c, uCor.a * m);\n"
  "}\n",

  // GFX_VIDRO — TV 2.1 unified 4-role glass/translucent surface:
  // 1 px linear AA SDF in pixel coordinates, optional strictly-interior 1 px rim,
  // fused broad soft light + ambient tint, density solve & soft knee in Tier A.
  "uniform vec4 uV0;\n"
  "uniform vec4 uV1;\n"
  "uniform NV_HP vec2 uUvPx;\n"
  "uniform vec4 uScrT;\n"
  "uniform vec4 uScrB;\n"
  "uniform vec4 uAro;\n"
  "uniform vec4 uAroLuz;\n"
  "uniform vec4 uLuzBorda;\n"
  "uniform vec3 uLuzDir;\n"
  "uniform vec4 uEspec;\n"
  "uniform vec4 uDens;\n"
  "uniform NV_HP vec4 uAmostra;\n"
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
  "varying highp float vDensNeed;\n"
  "#else\n"
  "varying mediump float vDensNeed;\n"
  "#endif\n"
  "uniform sampler2D uRuido;\n"
  "uniform NV_HP vec2 uRuidoEsc;\n"
  "vec3 vd_dither(vec3 c){ return uDither == 0.0 ? c : clamp(c + (texture2D(uRuido, vAmb * uRuidoEsc).r - 0.5) * (uDither / 255.0), 0.0, 1.0); }\n"
  "NV_HP float vd_box(NV_HP vec2 p, NV_HP vec2 b, NV_HP float r){\n"
  "  NV_HP vec2 q = abs(p) - b + vec2(r);\n"
  "  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;\n"
  "}\n"
  "float vd_lum(vec3 c){ return dot(c * c, vec3(0.2126, 0.7152, 0.0722)); }\n"
  "vec4 vd_scrim(float fy, float need){\n"
  "  vec4 s = mix(uScrT, uScrB, fy);\n"
  "  s.a = max(s.a, min(need + (uScrB.a - uScrT.a) * fy, mix(uDens.y, uDens.z, fy)));\n"
  "  return s;\n"
  "}\n"
  "vec3 vd_acab(vec3 base, float glow, float rimw){\n"
  "  vec3 c = mix(base, uLuzDir, uLuzBorda.y);\n"
  "  c += vec3(glow);\n"
  "  if (rimw > 0.0) c = mix(c, uAro.rgb, rimw);\n"
  "  return c;\n"
  "}\n"
  "void main(){\n"
  "  NV_HP vec2 p = (vUv - 0.5) * 2.0 * uV0.xy;\n"
  "  NV_HP float d = vd_box(p, uV0.xy, uV0.z);\n"
  "  float cov = clamp(0.5 - d, 0.0, 1.0);\n"
  "  if (cov <= 0.001) discard;\n"
  "  float rimW = max(uV1.z, 1.0);\n"
  "  float fy = clamp(p.y / max(uV0.y, 1.0) * 0.5 + 0.5, 0.0, 1.0);\n"
  "  vec2 lp = (vUv - vec2(0.22, -0.35)) * vec2(1.0, 1.25);\n"
  "  float glow = clamp(1.0 - dot(lp, lp) * 1.2, 0.0, 1.0);\n"
  "  glow = glow * glow * uLuzBorda.x;\n"
  "  if (uV1.w < 0.5) {\n"
  "    float rimw = uAro.a > 0.001 ? clamp(clamp(0.5 + d + rimW, 0.0, 1.0) * cov * uAro.a, 0.0, 1.0) : 0.0;\n"
  "    vec4 s = mix(uScrT, uScrB, fy);\n"
  "    vec3 c = vd_acab(s.rgb, glow, 0.0);\n"
  "    float a0 = s.a * cov;\n"
  "    float al = a0 + rimw * (1.0 - a0);\n"
  "    if (rimw > 0.0) c = (uAro.rgb * rimw + c * a0 * (1.0 - rimw)) / max(al, 0.001);\n"
  "    gl_FragColor = vec4(vd_dither(c), min(al, cov) * uCor.a);\n"
  "    return;\n"
  "  }\n"
  "#ifdef NV_VTEX\n"
  "  float need = vDensNeed;\n"
  "#else\n"
  "  float need = 0.0;\n"
  "  if (uDens.w > 0.5) {\n"
  "    float lg = vd_lum(texture2D(uTex, uAmostra.xy, NV_NIT).rgb);\n"
  "    lg = max(lg, vd_lum(texture2D(uTex, uAmostra.xy + uAmostra.zw, NV_NIT).rgb));\n"
  "    lg = max(lg, vd_lum(texture2D(uTex, uAmostra.xy - uAmostra.zw, NV_NIT).rgb));\n"
  "    lg = max(lg, vd_lum(texture2D(uTex, uAmostra.xy + vec2(uAmostra.z, -uAmostra.w), NV_NIT).rgb));\n"
  "    lg = max(lg, vd_lum(texture2D(uTex, uAmostra.xy - vec2(uAmostra.z, -uAmostra.w), NV_NIT).rgb));\n"
  "    need = 1.0 - sqrt(uDens.x / max(lg, max(uDens.x, 0.0001)));\n"
  "  }\n"
  "#endif\n"
  "  vec4 sc = vd_scrim(fy, need);\n"
  "  vec3 bg = texture2D(uTex, vAmb, NV_NIT).rgb;\n"
  // Miolo estrito: rimw e exatamente zero e a cobertura exatamente um. Sai o
  // mesmo pixel do caminho geral abaixo, sem a composicao de aro/especular da
  // borda; a maioria dos fragmentos do painel usa este early-out barato.
  "  if (0.5 + d + rimW <= 0.0) {\n"
  "    if (uLuzBorda.z > 1.001) {\n"
  "      float bl = dot(bg, vec3(0.2126, 0.7152, 0.0722));\n"
  "      bg = clamp(mix(vec3(bl), bg, uLuzBorda.z), 0.0, 1.0);\n"
  "    }\n"
  "    vec3 fi = mix(bg, sc.rgb, sc.a);\n"
  "    fi = mix(fi, uLuzDir, uLuzBorda.y);\n"
  "    fi += vec3(glow);\n"
  "    float kneeI = uLuzBorda.w;\n"
  "    if (kneeI > 0.01) {\n"
  "      float mcI = max(fi.r, max(fi.g, fi.b));\n"
  "      if (mcI > kneeI * 0.75) {\n"
  "        float exI = (mcI - kneeI * 0.75) / (kneeI * 0.25);\n"
  "        float mpI = kneeI * 0.75 + (kneeI * 0.25) * (exI / (1.0 + exI));\n"
  "        fi *= mpI / max(mcI, 0.0001);\n"
  "      }\n"
  "    }\n"
  "    if (uEspec.y > 0.001) {\n"
  "      vec4 bsI = mix(uScrT, uScrB, fy);\n"
  "      vec3 bfI = vd_acab(bsI.rgb, glow, 0.0);\n"
  "      fi = mix(fi, bfI, clamp(uEspec.y, 0.0, 1.0));\n"
  "    }\n"
  "    gl_FragColor = vec4(vd_dither(fi), uCor.a);\n"
  "    return;\n"
  "  }\n"
  "  float rimw = uAro.a > 0.001 ? clamp(clamp(0.5 + d + rimW, 0.0, 1.0) * cov * uAro.a, 0.0, 1.0) : 0.0;\n"
  "  if (uLuzBorda.z > 1.001) {\n"
  "    float bl = dot(bg, vec3(0.2126, 0.7152, 0.0722));\n"
  "    bg = clamp(mix(vec3(bl), bg, uLuzBorda.z), 0.0, 1.0);\n"
  "  }\n"
  "  vec3 f = mix(bg, sc.rgb, sc.a);\n"
  "  f = mix(f, uLuzDir, uLuzBorda.y);\n"
  "  f += vec3(glow);\n"
  "  float knee = uLuzBorda.w;\n"
  "  if (knee > 0.01) {\n"
  "    float mc = max(f.r, max(f.g, f.b));\n"
  "    if (mc > knee * 0.75) {\n"
  "      float ex = (mc - knee * 0.75) / (knee * 0.25);\n"
  "      float mp = knee * 0.75 + (knee * 0.25) * (ex / (1.0 + ex));\n"
  "      f *= mp / max(mc, 0.0001);\n"
  "    }\n"
  "  }\n"
  "  if (rimw > 0.0) f = mix(f, uAro.rgb, rimw);\n"
  "  if (uEspec.y > 0.001) {\n"
  "    vec4 bs = mix(uScrT, uScrB, fy);\n"
  "    vec3 bf = vd_acab(bs.rgb, glow, rimw);\n"
  "    f = mix(f, bf, clamp(uEspec.y, 0.0, 1.0));\n"
  "  }\n"
  "  gl_FragColor = vec4(vd_dither(f), cov * uCor.a);\n"
  "}\n",

  // GFX_VITRINE_DIN — o corpo do GFX_VITRINE (copiado: um ramo no programa
  // dele reservaria registradores pelo pior caminho, ver GFX_HERO_CAM) e, por
  // baixo, o degrade do GFX_FUNDO_DIN na altura de TELA do fragmento (vAmb.y
  // conta de baixo). A arte e misturada no fundo aqui, e o pixel sai opaco:
  // mix(fundo, arte, alfa) e o que a mistura do GFX_VITRINE fazia sobre o
  // fundo ja pintado.
  // Variante enxuta: canto vivo e sem deslize (o destaque assentado). O cover vem
  // pronto em uG4p (varEscolher).
  "#ifdef NV_VAR_PARADA\n"
  // NV_VAR_DUAS (gfx_vitrine_duas): a troca de destaque, com a arte que sai
  // (uTexB/uAlfaB, cover em uG4c0) entre o fundo e a que entra.
  "uniform NV_HP vec4 uG4p;\n"
  "#ifdef NV_VAR_DUAS\n"
  "uniform NV_HP vec4 uG4c0;\n"
  "#endif\n"
  "void main(){\n"
  "  vec3 c = texture2D(uTex, clamp(uG4p.xy + vUv * uG4p.zw, 0.0, 1.0), NV_NIT).rgb;\n"
  "  float luz = 1.0 - (1.0 - smoothstep(0.0, 0.62, vUv.x)) * 0.80 * uFoco;\n"
  "  luz *= 1.0 - smoothstep(uCor.r > 0.0 ? uCor.r : 0.38, 1.0, vUv.y) * 0.72 * uFoco;\n"
  "  c *= luz;\n"
  "  float d = smoothstep(0.66, 1.0, vUv.y);\n"
  "  float base = 1.0 - uPar.y * d * d;\n"
  "  float a = clamp(uCor.a * base, 0.0, 1.0);\n"
  "  vec3 bg = uDin.rgb * mix(1.0, uDin.a, smoothstep(0.0, 1.0, 1.0 - vAmb.y));\n"
  "#ifdef NV_VAR_DUAS\n"
  "  vec3 cB = texture2D(uTexB, clamp(uG4c0.xy + vUv * uG4c0.zw, 0.0, 1.0)).rgb * luz;\n"
  "  bg = mix(bg, cB, clamp(uAlfaB * base, 0.0, 1.0));\n"
  "#endif\n"
  "  vec3 o = mix(bg, c, a);\n"
  "  gl_FragColor = (uLeve > 0.5 && a > 0.5) ? vec4(o, 1.0) : nv_dither(o, 1.0);\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  NV_HP vec2 uv = vec2(vUv.x - uDesliza, vUv.y);\n"
  "  float dentro = step(0.0, uv.x) * step(uv.x, 1.0);\n"
  "  NV_HP float ra = uAspect / max(uTexAsp, 0.01);\n"
  "  if (uTexAsp > 0.0) {\n"
  "    if (ra > 1.0) uv.y = uv.y / ra + uPar.x * (1.0 - 1.0 / ra);\n"
  "    else          uv.x = (uv.x - 0.5) * ra + 0.5;\n"
  "  }\n"
  "  vec3 c = texture2D(uTex, clamp(uv, 0.0, 1.0), NV_NIT).rgb;\n"
  "  float ge = (1.0 - smoothstep(0.0, 0.62, vUv.x)) * 0.80 * uFoco;\n"
  "  float gb = smoothstep(uCor.r > 0.0 ? uCor.r : 0.38, 1.0, vUv.y) * 0.72 * uFoco;\n"
  "  c *= 1.0 - clamp(ge + gb - ge * gb, 0.0, 1.0);\n"
  "  float d = smoothstep(0.66, 1.0, vUv.y);\n"
  "  float a = clamp(uCor.a * m * dentro * (1.0 - uPar.y * d * d), 0.0, 1.0);\n"
  "  vec3 bg = uDin.rgb * mix(1.0, uDin.a, smoothstep(0.0, 1.0, 1.0 - vAmb.y));\n"
  // Light effects: no dither where the art dominates (a > 0.5). Photo content
  // has its own noise; the band the dither fights lives in the background
  // gradient and the dissolve, which keep it. The regions are large and
  // contiguous, so the branch only diverges along one line.
  "  vec3 o = mix(bg, c, a);\n"
  "  gl_FragColor = (uLeve > 0.5 && a > 0.5) ? vec4(o, 1.0) : nv_dither(o, 1.0);\n"
  "}\n"
  "#endif\n",

  // GFX_HOLOFOTE — see gfx.h. Distances in units of the height (x * uAspect).
  "void main(){\n"
  "  vec2 p = (vUv - uPar) * vec2(uAspect, 1.0);\n"
  "  vec2 q = p / vec2(max(uRaio, 0.001), max(uFoco, 0.001));\n"
  "  float luz = 1.0 - smoothstep(0.5184, 1.6384, dot(q, q));\n"
  // tan(12 degrees), with a soft edge and a source above the viewport.
  "  float meia = (vUv.y + 0.24) * 0.21256;\n"
  "  float dx = abs(vUv.x - uCor.g) * uAspect;\n"
  "  float feixe = (1.0 - smoothstep(meia * 0.65, meia, dx))\n"
  "              * (1.0 - smoothstep(0.0, max(uCor.r, 0.001), vUv.y));\n"
  "  vec2 pool = vec2(dx / max(uCor.b * 1.7, 0.001), (vUv.y - uCor.r - 0.018) / 0.035);\n"
  "  float luzChao = 1.0 - smoothstep(0.0, 1.0, dot(pool, pool));\n"
  "  float l = (uLeve > 0.5 ? 0.0 : 1.0) * uCor.a * max(0.25 * feixe, 0.42 * luzChao);\n"
  // One horizontal neighbour ramp, fused into the existing fullscreen quad.
  "  float posterH = uFoco * 1.25;\n"
  "  float edge = uCor.g - uCor.b / uAspect / 1.1;\n"
  "  float band = step(uCor.r - posterH * 0.83, vUv.y) * step(vUv.y, uCor.r - posterH * 0.17);\n"
  "  float ramp = band * step(vUv.x, edge) * mix(0.80, 0.18, clamp(vUv.x / max(edge, 0.001), 0.0, 1.0));\n"
  "  float d = uCor.a * (1.0 - luz);\n"
  "  d = 1.0 - (1.0 - d) * (1.0 - ramp * uCor.a);\n"
  "  float a = d + l * (1.0 - d);\n"
  "  vec3 c = uAcento * l * (1.0 - d) / max(a, 0.001)\n"
  "         + vec3(0.012, 0.014, 0.022) * d / max(a, 0.001);\n"
  "  gl_FragColor = nv_dither(c, a);\n"
  "}\n",

  "", // GFX_CARD_HERO reuses GFX_CARD in the shader compiler.
  // GFX_PALCO_CHAO: only the floor pool; scissored to its narrow band.
  "void main(){\n"
  "  float dx = abs(vUv.x - uCor.g) * uAspect;\n"
  "  vec2 p = vec2(dx / max(uCor.b * 1.7, 0.001), (vUv.y - uCor.r - 0.018) / 0.035);\n"
  "  float l = (uLeve > 0.5 ? 0.0 : 1.0) * uCor.a * 0.42 * (1.0 - smoothstep(0.0, 1.0, dot(p, p)));\n"
  "  gl_FragColor = nv_dither(uAcento, l);\n"
  "}\n",
  // GFX_PALCO_ARTE — see gfx.h. Cover anchored 30% from the top, like the
  // approved CSS (object-position: center 30%).
  "void main(){\n"
  "  float v = uPar.x, a = uCor.a;\n"
  "  vec2 uv = vUv;\n"
  "  float ra = uAspect / max(uTexAsp, 0.01);\n"
  "  if (ra > 1.0) uv.y = uv.y / ra + 0.3 * (1.0 - 1.0 / ra);\n"
  "  else          uv.x = uv.x * ra + uPar.y * (1.0 - ra);\n"
  "  vec3 c = texture2D(uTex, clamp(uv, 0.0, 1.0), NV_NIT).rgb;\n"
  "  float l = dot(c, vec3(0.299, 0.587, 0.114));\n"
  "  if (v < 0.5) a *= smoothstep(0.0, 0.3, vUv.x) * (1.0 - smoothstep(0.55, 1.0, vUv.y));\n"
  "  else if (v < 1.5) {\n"
  "    c = clamp(mix(vec3(l), c, 1.5), 0.0, 1.0);\n"
  "    a *= 0.75 * (1.0 - smoothstep(0.2, 0.75, length((vUv - vec2(0.5, 0.15)) / vec2(1.2, 0.9))));\n"
  "  } else if (v < 3.5) {\n"
  "    float q = (vUv.x - uFoco * (1.0 - vUv.y)) / (1.0 - uFoco);\n"
  "    a *= smoothstep(0.0, 0.004, q) * (1.0 - smoothstep(0.996, 1.0, q)) * (1.0 - smoothstep(0.5, 1.0, vUv.y));\n"
  "    if (v > 2.5) c = mix(c, vec3(l), 0.6) * 0.55;\n"
  "  } else {\n"
  "    l = clamp((l - 0.5) * 1.15 + 0.5, 0.0, 1.0);\n"
  "    c = mix(vec3(0.05, 0.02, 0.04), uAcento, l) * 0.75;\n"
  "    a *= 1.0 - smoothstep(0.2, 0.58, vUv.y);\n"
  "  }\n"
  "  gl_FragColor = nv_dither(c, a);\n"
  "}\n",
  NV_SHARP_BILINEAR_SHADER,
  // Explicit slots keep independently merged output passes aligned with GfxModo.
  // Decode sRGB, convert primaries for PQ, and anchor SDR white at 203 nits.
  [GFX_HDR_OUTPUT] = "void main(){\n"
  "  vec4 t=texture2D(uTex,vec2(vUv.x,1.0-vUv.y), NV_NIT);\n"
  "  vec3 s=clamp(t.rgb/max(t.a,0.00001),0.0,1.0);\n"
  "  vec3 c=mix(s/12.92,pow((s+0.055)/1.055,vec3(2.4)),step(vec3(0.04045),s));\n"
  "  if(abs(uFoco-2.0)>0.1)\n"
  "    c=mat3(0.627404,0.069097,0.016392,0.329283,0.919540,0.088013,0.043313,0.011362,0.895595)*c;\n"
  "  if(uFoco<1.5||uFoco>4.5){\n"
  "    vec3 p=pow(c*0.0203,vec3(0.1593017578125));\n"
  "    c=pow((0.8359375+18.8515625*p)/(1.0+18.6875*p),vec3(78.84375));\n"
  "    if(uFoco>4.5)c=(vec3(64.0)+c*876.0)/1023.0;\n"
  "  }else if(abs(uFoco-3.0)<0.1){\n"
  "    float y=max(dot(c,vec3(0.2627,0.6780,0.0593)),0.000001);\n"
  "    vec3 e=c*pow(0.203,1.0/1.2)*pow(y,1.0/1.2-1.0);\n"
  "    c=mix(sqrt(3.0*e),0.17883277*log(max(12.0*e-0.28466892,vec3(0.000001)))+0.55991073,step(vec3(1.0/12.0),e));\n"
  "  }else c*=203.0/80.0;\n"
  "  gl_FragColor=vec4(c*t.a,t.a);\n"
  "}\n",
  [GFX_COPIA_EASU] = NV_EASU_SHADER,
  [GFX_COPIA_LANCZOS] = NV_LANCZOS_SHADER,
  [GFX_RCAS] = NV_RCAS_SHADER,
  // Filmography .arte + .veu: retain every CSS stop in one dithered pass.
  [GFX_FILMO_FUNDO] =
  "vec3 filmoHsl(float h,float s,float l){\n"
  "  vec3 p=clamp(abs(fract(h+vec3(0.0,2.0/3.0,1.0/3.0))*6.0-3.0)-1.0,0.0,1.0);\n"
  "  return l+s*(p-0.5)*(1.0-abs(2.0*l-1.0));\n"
  "}\n"
  "void main(){\n"
  "  float h=uPar.x,y=vUv.y;\n"
  "  vec3 top=filmoHsl(h,0.42,0.22),mid=filmoHsl(h+35.0/360.0,0.48,0.38);\n"
  "  vec3 low=filmoHsl(h+35.0/360.0,0.40,0.11);\n"
  "  vec3 c=y<0.58?mix(top,mid,y/0.58):y<0.60?mix(mid,low,(y-0.58)/0.02):mix(low,vec3(12.0,10.0,12.0)/255.0,(y-0.60)/0.40);\n"
  "  float light=clamp(1.0-length((vUv-vec2(0.74,0.28))/vec2(0.38,0.30))/0.70,0.0,1.0);\n"
  "  c=mix(c,filmoHsl(h,0.72,0.70),light);\n"
  "  float bottom=clamp((y-0.28)/0.38,0.0,1.0);\n"
  "  c=mix(c,vec3(13.0/255.0),bottom);\n"
  "  float shade=vUv.x<0.36?mix(0.94,0.74,vUv.x/0.36):mix(0.74,0.12,clamp((vUv.x-0.36)/0.34,0.0,1.0));\n"
  "  c=mix(c,vec3(8.0,8.0,10.0)/255.0,shade);\n"
  "  gl_FragColor=nv_dither(c,uCor.a);\n"
  "}\n",
  // GFX_VINHETA — see gfx.h.
  [GFX_VINHETA] =
  "void main(){\n"
  // Veu do detalhe (-1), Home Moderna (-2) e Dinamica (-3). Login usa raios positivos.
  "  if (uPar.x < -0.5) {\n"
  "    vec2 q = vec2(vUv.x,1.0-vUv.y);\n"
  "    float k = uPar.y;\n"
  "    float a;\n"
  "    float tint;\n"
  "    if (uPar.x > -1.5) {\n"
  "      float r=length(q/(vec2(1.0,0.92)*mix(0.48,1.0,k)));\n"
  "      float el=0.95*(1.0-smoothstep(0.08,1.02,r))*mix(0.62,1.0,k);\n"
  "      float base=smoothstep(0.56,1.0,vUv.y)*mix(0.2,1.0,k);\n"
  "      a=el+base-el*base;\n"
  "      vec2 d=q/vec2(0.42,0.34);\n"
  "      tint=(0.5*exp(-dot(d,d))+0.3*smoothstep(0.72,1.0,vUv.y))*mix(0.25,1.0,k);\n"
  "    } else {\n"
  "      float dyn=step(2.5,-uPar.x);\n"
  "      float y=vUv.y*1080.0-960.0+mix(395.0,810.0,dyn)*k;\n"
  "      float r=length(vec2(q.x,vUv.y-0.90+0.32*k))/0.91;\n"
  "      float el=(1.0-mix(0.95,0.67,1.0-dyn)*k)*(0.97-0.24*min(r/0.39,1.0)-0.73*clamp((r-0.39)/0.61,0.0,1.0));\n"
  "      float mid=0.56+0.18*k;\n"
  "      float base=mid*clamp((y+395.0)/299.0,0.0,1.0)+(1.0-mid)*clamp((y+96.0)/204.0,0.0,1.0);\n"
  "      a=el+base-el*base;\n"
  "      tint=0.65*el;\n"
  "    }\n"
  "    vec3 neutral=vec3(8.0,8.0,9.0)/255.0;\n"
  "    vec3 base=mix(neutral,vec3(16.0,10.0,4.0)/255.0,uCor.r);\n"
  "    vec3 light=mix(neutral,vec3(40.0,14.0,0.0)/255.0,uCor.r);\n"
  "    base=mix(base,vec3(8.0,12.0,16.0)/255.0,uCor.b);\n"
  "    light=mix(light,vec3(13.0,27.0,35.0)/255.0,uCor.b);\n"
  // -4: o veu da Dinamica para o alvo pequeno (veuDinAssar), pre-multiplicado e na
  // escala NV_ESC que o GFX_HERO_LUZ espera.
  "    if (uPar.x < -3.5) {\n"
  "      NV_HP float n=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715))))-0.5;\n"
  "      a=clamp(a,0.0,1.0);\n"
  "      gl_FragColor=clamp(vec4(mix(base,light,tint)*a*" NV_ESC ",a)+n/255.0,0.0,1.0); return;\n"
  "    }\n"
  "    gl_FragColor=nv_dither(mix(base,light,tint),clamp(a,0.0,1.0)*uCor.a); return;\n"
  "  }\n"
  "#ifdef NV_DITHER_BAYER\n"
  "  mediump vec2 uv = vUv;\n"
  "  mediump vec2 par = uPar;\n"
  "  float r = length((uv - 0.5) * 2.0);\n"
  "  float d = par.y - par.x; d = abs(d) < 0.001 ? 0.001 : d;\n"
  "  float t = clamp((r - par.x) / d, 0.0, 1.0);\n"
  "#else\n"
  "  float r=length((vUv-0.5)*2.0);\n"
  "  float d=uPar.y-uPar.x; d=abs(d)<0.001?0.001:d;\n"
  "  float t=clamp((r-uPar.x)/d,0.0,1.0);\n"
  "#endif\n"
  "  gl_FragColor=nv_dither(uCor.rgb,t*uCor.a);\n"
  "}\n",
  // GFX_TELA_ARTE — see gfx.h.
  [GFX_TELA_ARTE] =
  "void main(){\n"
  "  float m=bordaR(vUv,uRaio,uAspect);\n"
  "  vec2 s=vec2(vAmb.x,1.0-vAmb.y);\n"
  "  float ra=uPar.x/max(uTexAsp,0.01);\n"
  "  if(ra>1.0) s.y=(s.y-0.5)/ra+0.5; else s.x=(s.x-0.5)*ra+0.5;\n"
  "  gl_FragColor=nv_dither(texture2D(uTex,clamp(s,0.0,1.0), NV_NIT).rgb,uCor.a*m);\n"
  "}\n",
  // GFX_GRAD4 — degrade linear do Pencil: ate 4 paradas RGBA em uG4c0..3 nas
  // posicoes uG4p (crescentes; as nao usadas repetem a ultima). uPar.x > 0.5 =
  // horizontal (rotation 270), senao vertical (180). Interpolacao em RGBA nao
  // pre-multiplicado, como o Pencil; o alfa da parada multiplica o do grupo.
  [GFX_GRAD4] =
  // Variante enxuta: canto vivo, uma tinta so (os veus de leitura) e sem radial.
  // O alfa e a soma de tres rampas saturadas. uRampa: inicios + alfa inicial,
  // inversos + eixo, degraus, tinta (rampaReta).
  // NV_VAR_VEU_TAB: o alfa e o pontilhado do veu preto ja contados em veuTabela.
  "#ifdef NV_VAR_VEU_TAB\n"
  "uniform NV_HP vec4 uRampa[4];\n"
  "void main(){\n"
  "  NV_HP vec2 p = vec2(gl_FragCoord.x * 0.25, vUv.y * uRampa[0].x);\n"
  "  gl_FragColor = vec4(0.0, 0.0, 0.0, texture2D(uTex, p, NV_NIT).a);\n"
  "}\n"
  "#else\n"
  "#ifdef NV_VAR_RETO\n"
  "uniform vec4 uRampa[4];\n"
  "void main(){\n"
  "  float t = uRampa[1].w > 0.5 ? vUv.x : vUv.y;\n"
  "  vec3 k = clamp((vec3(t) - uRampa[0].xyz) * uRampa[1].xyz, 0.0, 1.0);\n"
  "  float a = (uRampa[0].w + dot(k, uRampa[2].xyz)) * uCor.a;\n"
  "  gl_FragColor = nv_dither(uRampa[3].rgb, a > 0.0005 ? a : 0.0);\n"
  "}\n"
  // As mesmas paradas com tintas diferentes, sem desvio nem `discard`: passado o fim de
  // um trecho a mistura dele vale 1 e o proximo parte da cor certa. uRampa: inicios,
  // inversos + eixo e, no radial, centro e inverso dos semi-eixos.
  // #ifdef aninhado: o YaGL (emulador da Samsung) cai com #if e #elif.
  "#else\n"
  "#ifdef NV_VAR_RAMPA\n"
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4c1;\n"
  "uniform vec4 uG4c2;\n"
  "uniform NV_HP vec4 uRampa[4];\n"
  "#ifdef NV_VAR_RADIAL\n"
  "void main(){\n"
  "  NV_HP vec2 d = (vUv - uRampa[2].xy) * uRampa[2].zw;\n"
  "  float t = min(sqrt(dot(d, d)), 1.0);\n"
  "  vec2 k = clamp((vec2(t) - uRampa[0].xy) * uRampa[1].xy, 0.0, 1.0);\n"
  "  vec4 c = mix(mix(uG4c0, uG4c1, k.x), uG4c2, k.y);\n"
  "  float a = c.a * uCor.a;\n"
  "#else\n"
  "uniform vec4 uG4c3;\n"
  "void main(){\n"
  "  float t = uRampa[1].w > 0.5 ? vUv.x : vUv.y;\n"
  "  vec3 k = clamp((vec3(t) - uRampa[0].xyz) * uRampa[1].xyz, 0.0, 1.0);\n"
  "  vec4 c = mix(mix(mix(uG4c0, uG4c1, k.x), uG4c2, k.y), uG4c3, k.z);\n"
  "  float a = c.a * uCor.a * bordaR(vUv, uRaio, uAspect);\n"
  "#endif\n"
  "  gl_FragColor = nv_dither(c.rgb, a > 0.0005 ? a : 0.0);\n"
  "}\n"
  "#else\n"
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4c1;\n"
  "uniform vec4 uG4c2;\n"
  "uniform vec4 uG4c3;\n"
  "uniform vec4 uG4p;\n"
  // O canto arredondado com `discard` logo na entrada e os trechos em `if` saia errado na
  // LG C9 (Mali-G71, 24/12/2026): do painel do Dock so ficava um disco do raio do canto.
  "void main(){\n"
  "  float t = clamp(uPar.x > 0.5 ? vUv.x : vUv.y, 0.0, 1.0);\n"
  "  if (uPar.y > 0.5) t = clamp(length((vUv - uG4c3.xy) / uG4c3.zw), 0.0, 1.0);\n"
  "  vec3 k = clamp((vec3(t) - uG4p.xyz) / max(uG4p.yzw - uG4p.xyz, vec3(0.0001)), 0.0, 1.0);\n"
  "  vec4 c = mix(mix(mix(uG4c0, uG4c1, k.x), uG4c2, k.y), uG4c3, k.z);\n"
  "  float a = c.a * uCor.a * bordaR(vUv, uRaio, uAspect);\n"
  "  if (a <= 0.0005) discard;\n"
  "  gl_FragColor = nv_dither(c.rgb, a);\n"
  "}\n"
  "#endif\n"
  "#endif\n"
  "#endif\n",
  // GFX_SOMBRA_CX — box-shadow do CSS em forma fechada. O quad e o retangulo
  // da sombra crescido 3 sigma; uG4p e a caixa (ja deslocada) em fracao do
  // quad e uG4c0.x o sigma em fracao da ALTURA do quad. Retangulo desfocado
  // por gaussiano = produto das duas integrais (erf) em x e em y: exato nos
  // lados; o canto arredondado da peca (r <= sigma) some no proprio desfoque.
  [GFX_SOMBRA_CX] =
  "uniform vec4 uG4c0;\n"
  "uniform NV_HP vec4 uG4c1;\n"
  "uniform vec4 uG4p;\n"
  // erf(4) ja arredonda para 1 em float. Na faixa comprida do cartao so
  // a borda perto do fragmento costuma precisar do polinomio e da exponencial.
  "float nvErf(float x){\n"
  "  float s = sign(x), a = abs(x);\n"
  "  if (a >= 4.0) return s;\n"
  "  float t = 1.0 / (1.0 + 0.3275911 * a);\n"
  "  float y = 1.0 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736) * t + 0.254829592) * t * exp(-a * a);\n"
  "  return s * y;\n"
  "}\n"
  "void main(){\n"
  "  vec2 k = vec2(uAspect, 1.0);\n"
  // As faixas de A5 devem amostrar a mesma sombra que o quad inteiro.
  // Interpolar vUv de novo em cada faixa mudava o ultimo bit do alfa.
  // Variante enxuta: a tabela (sombraTabela) guarda o produto das duas integrais,
  // e a distancia que conta em cada eixo e a do lado mais proximo.
  "#ifdef NV_VAR_TABELA\n"
  "  NV_HP vec2 pt = vUv * k, t0 = uG4p.xy * k, t1 = (uG4p.xy + uG4p.zw) * k;\n"
  "  vec2 dt = min(pt - t0, t1 - pt) / (max(uG4c0.x, 0.0001) * 1.41421356);\n"
  "  float at = texture2D(uTex, dt * (0.5 / NV_SOMBRA_R) + 0.5, NV_NIT).a * uCor.a;\n"
  "  gl_FragColor = nv_dither(uCor.rgb, at <= 0.002 ? 0.0 : at);\n"
  "  return;\n"
  "#endif\n"
  "  vec2 p = uG4c1.x > 0.0 ? gl_FragCoord.xy * uG4c1.xy + uG4c1.zw : vUv * k;\n"
  "  vec2 b0 = uG4p.xy * k, b1 = (uG4p.xy + uG4p.zw) * k;\n"
  "  float q = 1.0 / (max(uG4c0.x, 0.0001) * 1.41421356);\n"
  "  float ax = 0.5 * (nvErf((p.x - b0.x) * q) - nvErf((p.x - b1.x) * q));\n"
  "  float ay = 0.5 * (nvErf((p.y - b0.y) * q) - nvErf((p.y - b1.y) * q));\n"
  "  float a = ax * ay;\n"
  // Canto maior que o desfoque (pilula): a sombra segue a curva da peca. O produto
  // continua valendo como teto, para a peca baixa nao ganhar peso no meio.
  "  if (uG4c0.y > 0.0) {\n"
  "    vec2 h2 = (b1 - b0) * 0.5, qh = abs(p - (b0 + b1) * 0.5) - (h2 - uG4c0.y);\n"
  "    float d = min(max(qh.x, qh.y), 0.0) + length(max(qh, 0.0)) - uG4c0.y;\n"
  "    a = min(a, 0.5 - 0.5 * nvErf(d * q));\n"
  "  }\n"
  "  a *= uCor.a;\n"
  "  if (a <= 0.002) discard;\n"
  "  gl_FragColor = nv_dither(uCor.rgb, a);\n"
  "}\n",
  // GFX_BRILHO — tres usos, todos no alvo do brilho, que cobre o quad inteiro
  // (a caixa crescida 3 sigma de cada lado). efeitos-fundo.md §6: a arte e
  // RECORTADA na elipse e so entao desfocada, a elipse inteira.
  //   uPar.x > 3.5: Dual Kawase upsample de 8 amostras (passo uG4p.xy, ganho uG4p.z).
  //   uPar.x > 2.5: Dual Kawase downsample de 5 amostras (passo uG4p.xy).
  //   uPar.x > 1.5: uma passada do gaussiano de 9 amostras em RGBA
  //     pre-multiplicado, passo uG4p.xy (a cor e o alfa borram juntos).
  //   uPar.x > 0.5: o PREPARO — a arte (uTex) em cover, janela uG4c0, dentro
  //     da elipse inscrita na caixa uG4p (fracao do quad), pre-multiplicada.
  //   senao: o DESENHO, o alvo ja desfocado esticado no quad, com o alfa dele.
  [GFX_BRILHO] =
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4p;\n"
  "void main(){\n"
  "#ifndef NV_VAR_DESENHO\n"
  "  if (uPar.x > 3.5) {\n"
  "    vec2 o = uG4p.xy;\n"
  "    vec4 c = texture2D(uTex, vUv + vec2(-2.0 * o.x, 0.0), NV_NIT);\n"
  "    c += texture2D(uTex, vUv + vec2( 2.0 * o.x, 0.0), NV_NIT);\n"
  "    c += texture2D(uTex, vUv + vec2(0.0, -2.0 * o.y), NV_NIT);\n"
  "    c += texture2D(uTex, vUv + vec2(0.0,  2.0 * o.y), NV_NIT);\n"
  "    c += 2.0 * texture2D(uTex, vUv + vec2(-o.x, -o.y), NV_NIT);\n"
  "    c += 2.0 * texture2D(uTex, vUv + vec2( o.x, -o.y), NV_NIT);\n"
  "    c += 2.0 * texture2D(uTex, vUv + vec2(-o.x,  o.y), NV_NIT);\n"
  "    c += 2.0 * texture2D(uTex, vUv + vec2( o.x,  o.y), NV_NIT);\n"
  "    gl_FragColor = c * (uG4p.z * (1.0 / 12.0));\n"
  "    return;\n"
  "  }\n"
  "  if (uPar.x > 2.5) {\n"
  "    vec2 o = uG4p.xy;\n"
  "    vec4 c = texture2D(uTex, vUv, NV_NIT) * 4.0;\n"
  "    c += texture2D(uTex, vUv - o, NV_NIT);\n"
  "    c += texture2D(uTex, vUv + o, NV_NIT);\n"
  "    c += texture2D(uTex, vUv + vec2(o.x, -o.y), NV_NIT);\n"
  "    c += texture2D(uTex, vUv - vec2(o.x, -o.y), NV_NIT);\n"
  "    gl_FragColor = c * 0.125;\n"
  "    return;\n"
  "  }\n"
  "  if (uPar.x > 1.5) {\n"
  "    vec2 d = uG4p.xy;\n"
  "    vec4 c = texture2D(uTex, vUv, NV_NIT) * 0.1633;\n"
  "    c += (texture2D(uTex, vUv + d, NV_NIT)     + texture2D(uTex, vUv - d, NV_NIT))     * 0.1531;\n"
  "    c += (texture2D(uTex, vUv + d*2.0, NV_NIT) + texture2D(uTex, vUv - d*2.0, NV_NIT)) * 0.1224;\n"
  "    c += (texture2D(uTex, vUv + d*3.0, NV_NIT) + texture2D(uTex, vUv - d*3.0, NV_NIT)) * 0.0836;\n"
  "    c += (texture2D(uTex, vUv + d*4.0, NV_NIT) + texture2D(uTex, vUv - d*4.0, NV_NIT)) * 0.0477;\n"
  "    gl_FragColor = c;\n"
  "    return;\n"
  "  }\n"
  "  if (uPar.x > 0.5) {\n"
  "    vec2 ab = uG4p.zw * 0.5;\n"
  "    float m = clamp((1.0 - length((vUv - uG4p.xy - ab) / ab)) * 32.0 + 0.5, 0.0, 1.0);\n"
  "    vec2 uv = clamp((vUv - uG4p.xy) / uG4p.zw, 0.0, 1.0);\n"
  "    gl_FragColor = vec4(texture2D(uTex, uG4c0.xy + uv * uG4c0.zw, NV_NIT).rgb * m, m);\n"
  "    return;\n"
  "  }\n"
  "#endif\n"
  "  vec2 uv = vUv;\n"
  "  if (uPar.y > 0.5) uv.y = 1.0 - uv.y;\n"
  "  vec4 t = texture2D(uTex, uv, NV_NIT);\n"
  "  float a = t.a * uCor.a;\n"
  "  if (a <= 0.002) discard;\n"
  "  gl_FragColor = nv_dither(t.rgb / max(t.a, 0.004), a);\n"
  "}\n",  // uPar.x > 0.5: um LOGO — a textura como veio, cor e alfa dela (o
  // retangulo ja vem no aspecto da imagem, "contain" feito no C).
  [GFX_ARTE_M6] =
  // Variante enxuta: a arte colorida, e (NV_VAR_VEU) o degrade do cartao no
  // MESMO fragmento (gfx_arte_cover_veu): uma passada e um desenho a menos por
  // cartao, e a borda recorta arte e veu juntos.
  "#ifdef NV_VAR_VEU\n"
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4c1;\n"
  "uniform vec4 uG4c2;\n"
  "uniform vec4 uG4c3;\n"
  "uniform vec4 uG4p;\n"
  "#endif\n"
  "#ifdef NV_VAR_ARTE\n"
  "void main(){\n"
  "  float m = bordaR(vUv, (uPar.y > 0.5 && vUv.y > 0.5) ? 0.0 : uRaio, uAspect);\n"
  "  vec3 c = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "#ifdef NV_VAR_VEU\n"
  "  float t = clamp(vUv.y, 0.0, 1.0);\n"
  "  vec4 g = mix(uG4c0, uG4c1, clamp((t - uG4p.x) / max(uG4p.y - uG4p.x, 0.0001), 0.0, 1.0));\n"
  "  g = mix(g, uG4c2, clamp((t - uG4p.y) / max(uG4p.z - uG4p.y, 0.0001), 0.0, 1.0));\n"
  "  g = mix(g, uG4c3, clamp((t - uG4p.z) / max(uG4p.w - uG4p.z, 0.0001), 0.0, 1.0));\n"
  "  c = nv_dither(mix(c, g.rgb, g.a), 1.0).rgb;\n"
  "#endif\n"
  "  gl_FragColor = vec4(c, uCor.a * m);\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  "  float m = bordaR(vUv, (uPar.y > 0.5 && vUv.y > 0.5) ? 0.0 : uRaio, uAspect);\n"
  // A leitura vem antes do discard: depois dele o nivel da textura fica
  // indefinido na borda, e saiam pontos claros no canto arredondado.
  "  vec4 t = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT);\n"
  "  if (m <= 0.001) discard;\n"
  "  float ta = uPar.x > 0.5 ? t.a : 1.0;\n"
  "  if (ta <= 0.002) discard;\n"
  // uFoco = quanto da cor sai (Cinema B: episodio a ver e o que falta no
  // Progresso em preto e branco). 0 = a arte como e.
  "  vec3 c = mix(t.rgb, vec3(dot(t.rgb, vec3(0.299, 0.587, 0.114))), clamp(uFoco, 0.0, 1.0));\n"
  "  gl_FragColor = vec4(c, uCor.a * m * ta);\n"
  "}\n"
  "#endif\n",
  // O CRISTAL DE VIDRO do Fluxo 07 (shaders/f07-cristal-v1.glsl, aprovado na
  // prancha). uFoco = nivel 0..5, com fracao; uPar = forma (CQ_FAM_*) e lado em
  // px; uCor = cor da familia. Caro: so cristal.inc o chama, para dentro de um
  // alvo que ele guarda, uma vez por cristal e nivel.
  [GFX_LOGO] =
  // Claro <-> escuro com o matiz mantido; cor viva clara nao escurece.
  "vec3 vira(vec3 c, float k){\n"
  "  float a = max(c.r, max(c.g, c.b)), b = min(c.r, min(c.g, c.b)), d = 1.0 - a - b;\n"
  "  return c + d * k * (d < 0.0 ? 1.0 - smoothstep(0.15, 0.5, a - b) : 1.0);\n"
  "}\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect);\n"
  "  if (m <= 0.001) discard;\n"
  "  vec2 u = uJan.xy + vUv * uJan.zw;\n"
  "  vec2 d = step(vec2(0.0), u) * step(u, vec2(1.0));\n"
  "  vec4 t = texture2D(uTex, clamp(u, 0.0, 1.0), NV_NIT);\n"
  // Longe da marca (meia largura em uFoco, meia altura em uTexAsp) o fundo liso
  // assume: o contorno do azulejo do arquivo nao aparece.
  "  vec2 q = abs(vUv - 0.5) - vec2(uFoco, uTexAsp);\n"
  "  float w = 1.0 - smoothstep(0.0, 0.05, max(q.x, q.y));\n"
  "  vec3 c = mix(uCor.rgb, vira(t.rgb, uPar.y), t.a * d.x * d.y * w);\n"
  "  gl_FragColor = vec4(vira(c, uPar.x), uCor.a * m);\n"
  "}\n",
  [GFX_CRISTAL_F07] =
  "#ifdef GL_ES\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#endif\n#endif\n"
  "float smax(float a,float b,float k){float h=max(k-abs(a-b),0.)/k;return max(a,b)+h*h*k*.25;}\n"
  "float gD;vec2 gN;float gBest;float gSec;\n"
  "void pl(vec2 p,vec2 n,float r,float k){\n"
  "  float v=dot(p,n)-r;\n"
  "  if(v>gBest){gSec=gBest;gBest=v;gN=n;}else if(v>gSec){gSec=v;}\n"
  "  gD=smax(gD,v,k);\n"
  "}\n"
  "void poly(vec2 p,float n,float off,float r,float k){\n"
  "  for(int i=0;i<16;i++){if(float(i)>=n)break;float a=off+float(i)*6.2831853/n;pl(p,vec2(cos(a),sin(a)),r,k);}\n"
  "}\n"
  "void field(vec2 p){\n"
  "  gD=-9.;gBest=-9.;gSec=-9.;gN=vec2(0.,1.);\n"
  "  if(uPar.x<.5)poly(p,6.,0.,.60,.10);\n"
  "  else if(uPar.x<1.5)poly(p,4.,0.,.57,.62);\n"
  "  else if(uPar.x<2.5)poly(p,4.,.7853982,.52,.16);\n"
  "  else if(uPar.x<3.5){pl(p,vec2(0.,1.),.54,.14);pl(p,vec2(1.,0.),.54,.14);pl(p,vec2(-1.,0.),.54,.14);pl(p,vec2(.72,-.694),.47,.14);pl(p,vec2(-.72,-.694),.47,.14);}\n"
  "  else if(uPar.x<4.5){poly(p,16.,0.,.62,.05);gD=length(p)-.63;}\n"
  "  else poly(p,8.,.3926991,.61,.08);\n"
  "}\n"
  "float hash(float n){return fract(sin(n*91.7)*4375.5);}\n"
  "vec3 env(vec3 r,vec3 c){\n"
  "  float soft=smoothstep(.12,.45,r.y)*(1.0 - smoothstep(.72,1.02,r.y));\n"
  "  float strip=exp(-pow((r.x*.82+r.y*.57-.62)*7.,2.));\n"
  "  float left=exp(-pow((r.x+.72)*6.,2.))*.55;\n"
  "  float under=(1.0 - smoothstep(-.85,-.25,r.y));\n"
  "  return vec3(1.,.99,.97)*(soft*.75+strip*1.1+left)+c*under*1.1;\n"
  "}\n"
  "float core(vec2 q,float lv){\n"
  "  vec2 c=q-vec2(0.,-.26);\n"
  "  float g=exp(-dot(c*vec2(1.,1.1),c*vec2(1.,1.1))*mix(11.,4.2,lv));\n"
  "  float n=uFoco<1.5?8.:uFoco<2.5?10.:uFoco<3.5?12.:14.;\n"
  "  float a=atan(c.x,c.y)/6.2831853*n;\n"
  "  float id=floor(a);\n"
  "  float tw=.62+.55*hash(id+n)+.16*sin(0.*.7+id*2.4);\n"
  "  float near=smoothstep(.02,.30,length(c));\n"
  "  float split=step(.5,fract(a))*.16-.08;\n"
  "  return g*mix(1.05,tw+split,near);\n"
  "}\n"
  "void main(){\n"
  "  vec2 p=(vUv*2.-1.)*vec2(1.,-1.);\n"
  "  float px=2.5/uPar.y;\n"
  "  p*=1.+.05*dot(p,vec2(0.));\n"
  "  field(p);\n"
  "  float d=gD,ins=-gD;vec2 nb=gN;float seam=gBest-gSec;\n"
  "  float a=smoothstep(-px,px,ins);\n"
  "  float lv=clamp(uFoco/5.,0.,1.);\n"
  "  vec3 c=uCor.rgb;\n"
  "  float gold=smoothstep(3.,4.,uFoco)*(1.-smoothstep(4.,5.,uFoco));\n"
  "  float plat=smoothstep(4.,5.,uFoco);\n"
  "  c=mix(c,vec3(1.,.70,.20),gold*.94);\n"
  "  c=mix(c,vec3(.90,.95,1.),plat*.62);\n"
  "  float b1=.075,b2=.185,b3=.30;\n"
  "  float s1=1.-smoothstep(b1-px,b1+px,ins);\n"
  "  float s2=(1.-smoothstep(b2-px,b2+px,ins))*(1.-s1);\n"
  "  float cut=smoothstep(1.5,2.,uFoco);\n"
  "  float s3=(1.-smoothstep(b3-px,b3+px,ins))*(1.-s1)*(1.-s2)*cut;\n"
  "  float slope=s1*1.35+s2*.62+s3*.20;\n"
  "  vec3 N=normalize(vec3(nb*slope+vec2(0.)*.30,1.));\n"
  "  vec3 R=vec3(2.*N.z*N.xy,2.*N.z*N.z-1.);\n"
  "  float fr=.05+.95*pow(1.-N.z,1.6);\n"
  "  vec2 rf=N.xy*.40;\n"
  "  float lum=.10+lv*1.75;\n"
  "  vec3 inner=vec3(core(p-rf*.95,lv),core(p-rf,lv),core(p-rf*1.05,lv));\n"
  "  vec3 deep=c*c*1.25;\n"
  "  vec3 col=vec3(.020,.022,.030)+c*.018;\n"
  "  col+=mix(deep,c,smoothstep(.25,1.,inner.g))*inner*lum;\n"
  "  col+=mix(c,vec3(1.),.55)*pow(clamp(inner.g,0.,1.2),4.)*lv*.55;\n"
  "  col+=env(R,c*(.25+lv))*fr*(.38+.62*smoothstep(-.5,.5,uFoco));\n"
  "  float table=(1.-s1)*(1.-s2)*(1.-s3);\n"
  "  float sheen=(1.0 - smoothstep(.0,.42,abs(p.x*.55+p.y*.84-.40-0.*.5)))*table;\n"
  "  col+=vec3(1.)*sheen*.055;\n"
  "  float up=.30+.70*smoothstep(-.4,1.,nb.y);\n"
  "  col+=vec3(1.)*exp(-abs(ins-.006)*150.)*.62*up;\n"
  "  col+=mix(vec3(1.),c,.35)*exp(-abs(ins-b1)*210.)*.34*up;\n"
  "  col+=mix(vec3(1.),c,.45)*exp(-abs(ins-b2)*230.)*.26*up;\n"
  "  col+=c*exp(-abs(ins-b3)*240.)*.22*cut;\n"
  "  col+=vec3(1.)*exp(-seam*95.)*(s1+s2*.7)*.16;\n"
  "  vec3 iri=.5+.5*cos(6.2831853*(vec3(0.,.33,.67)+R.x*.9+R.y*.7+0.*.04));\n"
  "  col+=iri*(s1+s2*.6)*plat*.26;\n"
  "  col*=mix(.55,1.,smoothstep(0.,1.,uFoco));\n"
  "  float edge=(1.0 - smoothstep(.66,1.,length(p)));\n"
  "  vec3 glow=c*exp(-max(d,0.)*5.2)*lv*.22*edge;\n"
  "  float L=dot(col,vec3(.299,.587,.114));col*=1./(1.+L*.42);col=max(mix(vec3(dot(col,vec3(.333))),col,1.22),0.);col=min(col,1.);\n"
  "  vec3 P=col*a+glow*(1.-a);float A=max(a*.94,max(P.r,max(P.g,P.b))*(1.-a));gl_FragColor=vec4(P/max(A,.004),A*uCor.a);\n"
  "}\n",
  [GFX_AREA_GRAFICO] =
  "void main(){\n"
  "  if (vUv.y < mix(uPar.x, uPar.y, vUv.x)) discard;\n"
  "  gl_FragColor = vec4(uCor.rgb, uCor.a * clamp(1.0 - vUv.y, 0.0, 1.0));\n"
  "}\n",
  [GFX_HERO_M6] =
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4c1;\n"
  "uniform vec4 uG4c2;\n"
  "uniform vec4 uG4p;\n"
  "void main(){\n"
  "  vec3 col = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "  float tx = clamp(vUv.x, 0.0, 1.0);\n"
  "  float a1 = uG4c0.x;\n"
  "  if (tx > uG4c1.x) a1 = mix(uG4c0.x, uG4c0.y, clamp((tx - uG4c1.x) / max(uG4c1.y - uG4c1.x, 0.00001), 0.0, 1.0));\n"
  "  if (tx > uG4c1.y) a1 = mix(uG4c0.y, uG4c0.z, clamp((tx - uG4c1.y) / max(uG4c1.z - uG4c1.y, 0.00001), 0.0, 1.0));\n"
  "  float ty = clamp(vUv.y, 0.0, 1.0);\n"
  "  float a2 = uG4c2.x;\n"
  "  if (ty > uG4p.x) a2 = mix(uG4c2.x, uG4c2.y, clamp((ty - uG4p.x) / max(uG4p.y - uG4p.x, 0.00001), 0.0, 1.0));\n"
  "  if (ty > uG4p.y) a2 = mix(uG4c2.y, uG4c2.z, clamp((ty - uG4p.y) / max(uG4p.z - uG4p.y, 0.00001), 0.0, 1.0));\n"
  "  float a = a1 + a2 - a1 * a2;\n"
  "  col = mix(col, uCor.rgb, a);\n"
  "  gl_FragColor = a > 0.0005 ? nv_dither(col, 1.0) : vec4(col, 1.0);\n"
  "}\n",
  [GFX_LUZ_DIN] =
  "void main(){\n"
  // A arte passa das bordas: vUv pertence ao cover e vAmb ao degrade da tela.
  "  vec3 bg = uDin.rgb * mix(1.0, uDin.a, smoothstep(0.0, 1.0, 1.0 - vAmb.y));\n"
  "  vec3 luz = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "  gl_FragColor = vec4(mix(nv_dither(bg, 1.0).rgb, luz, uCor.a), 1.0);\n"
  "}\n",
  [GFX_ARTE_CB] =
  // Compor em alfa premultiplicado, na ordem base, anterior, atual. A saida
  // volta a alfa reto para misturar com o hero ainda visivel durante a mola.
  // CORTINA (dono, 26/12): uPar = sentido da tecla (0,1 desce; 1,0 vai a
  // direita) e uFoco o avanco. A cena nova sobe do escuro com a borda larga e
  // as duas nunca somam: onde se encontram fica a cor de fundo. As duas leituras
  // ficam fora de desvio por pixel (derivada do mipmap).
  "void main(){\n"
  "  if (abs(uPar.x) + abs(uPar.y) > 0.5) {\n"
  "    float k = (uFoco * 1.55 - (0.5 - dot(vUv - 0.5, uPar))) / 0.55;\n"
  "    float oa = 1.0 - smoothstep(0.0, 0.62, k), ob = smoothstep(0.30, 1.0, k);\n"
  "    vec3 a = texture2D(uTexB, clamp(coverAsp(vUv + uPar * 0.055 * uFoco, uTexAspB), 0.002, 0.998), NV_NIT).rgb;\n"
  // uAlfaB 0: sem cena nova, a que sai se recolhe e mostra o que ja esta na tela.
  "    if (uAlfaB < 0.5) {\n"
  "      float r = 1.0 - ob;\n"
  "      gl_FragColor = vec4(nv_dither((a * oa + uCor.rgb * (1.0 - oa) * r) / max(r, 0.01), 1.0).rgb, r);\n"
  "      return;\n"
  "    }\n"
  "    vec3 b = texture2D(uTex, clamp(cover(vUv - uPar * 0.075 * (1.0 - uFoco)), 0.002, 0.998), NV_NIT).rgb;\n"
  "    vec3 c = a * oa + b * ob + uCor.rgb * (1.0 - oa) * (1.0 - ob);\n"
  "    gl_FragColor = vec4(nv_dither(min(c, vec3(1.0)), 1.0).rgb, uCor.a);\n"
  "    return;\n"
  "  }\n"
  "  vec4 dst = vec4(uCor.rgb * uCor.a, uCor.a);\n"
  "  if (uAlfaB > 0.002) {\n"
  "    vec4 b = nv_dither(texture2D(uTexB, clamp(coverAsp(vUv,uTexAspB),0.0,1.0)).rgb, uAlfaB);\n"
  "    dst = mix(dst, vec4(b.rgb,1.0), b.a);\n"
  "  }\n"
  "  if (uFoco > 0.002) {\n"
  "    vec4 a = nv_dither(texture2D(uTex, clamp(cover(vUv),0.0,1.0), NV_NIT).rgb, uFoco);\n"
  "    dst = mix(dst, vec4(a.rgb,1.0), a.a);\n"
  "  }\n"
  "  gl_FragColor = vec4(dst.rgb / max(dst.a,0.0001),dst.a);\n"
  "}\n",
  [GFX_VEUS_CB] =
  // As duas rampas do Pencil tem a mesma tinta. Os trechos constantes nao
  // custam nada: cada mudanca de alfa e uma rampa saturada entre duas paradas.
  "uniform vec4 uG4p, uG4c0, uG4c1, uG4c2, uG4c3;\n"
  "void main(){\n"
  "  float t = uPar.x > 1.5 ? length(vec2(vUv.x / (uPar.x - 2.0), (vUv.y - uRaio) / uPar.y))\n"
  "          : uPar.x > 0.5 ? vUv.x : 1.0 - vUv.y;\n"
  "  float v = uG4c3.z + dot(clamp((vUv.y-uG4p)*uG4c0,0.0,1.0),uG4c1);\n"
  "  float h = uG4c3.w + dot(clamp((t-uG4c2.xy)*uG4c2.zw,0.0,1.0),uG4c3.xy);\n"
  "  vec4 a = v > 0.0005 ? nv_dither(uCor.rgb,clamp(v,0.0,1.0)) : vec4(0.0);\n"
  "  vec4 b = h > 0.0005 ? nv_dither(uCor.rgb,clamp(h,0.0,1.0)) : vec4(0.0);\n"
  "  float wa = a.a*(1.0-b.a), alpha = wa+b.a;\n"
  "  gl_FragColor = vec4((a.rgb*wa + b.rgb*b.a) / max(alpha,0.0001),alpha);\n"
  "}\n",
  [GFX_FUNDO_VEU] =
  // O GFX_SNAP de uma fonte FBO e o GFX_VEU_CSS por cima dele, na mesma passada
  // opaca. O fundo e arredondado a 8 bits antes do veu, como saia na tela.
  // Variante enxuta: rampa reta (uFoco 1, o veu da Busca) e UM pontilhado so, no
  // fim. Dois pontilhados e um pow por pixel da tela inteira seguravam a Busca
  // parada em 48 fps na TCL; sem este modo ela dava 60 (23/12).
  "#ifdef NV_VAR_UMA\n"
  "void main(){\n"
  "  float b = uPar.x - 8.0 * step(7.5, uPar.x);\n"
  "  vec3 c = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y), NV_NIT).rgb;\n"
  "  float d = b < 0.5 ? 1.0 - vUv.y : b < 1.5 ? vUv.y : b < 2.5 ? vUv.x : 1.0 - vUv.x;\n"
  "  float g = 1.0 - clamp(d / max(uPar.y, 0.001), 0.0, 1.0);\n"
  "  gl_FragColor = nv_dither(mix(c, uCor.rgb, uRaio + (1.0 - uRaio) * uCor.a * g), 1.0);\n"
  "}\n"
  "#else\n"
  "void main(){\n"
  "  float pont = step(7.5, uPar.x), b = uPar.x - 8.0 * pont;\n"
  "  vec3 c = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y), NV_NIT).rgb;\n"
  "  if (pont > 0.5) c = nv_dither(c, 1.0).rgb;\n"
  "  c = floor(c * 255.0 + 0.5) / 255.0;\n"
  "  float d = b < 0.5 ? 1.0 - vUv.y : b < 1.5 ? vUv.y : b < 2.5 ? vUv.x : 1.0 - vUv.x;\n"
  "  d = clamp(d / max(uPar.y, 0.001), 0.0, 1.0);\n"
  "  float g = uFoco > 0.0 ? pow(1.0 - d, uFoco) : 1.0 - smoothstep(0.0, 1.0, d);\n"
  "  vec4 v = nv_dither(uCor.rgb, uRaio + (1.0 - uRaio) * uCor.a * g);\n"
  "  gl_FragColor = vec4(mix(c, v.rgb, v.a), 1.0);\n"
  "}\n"
  "#endif\n",
  [GFX_DEGRADE_PAR] =
  // Dois GFX_GRAD4 cruzados do mesmo rect (uG4c/uG4p em x, uG4d/uG4q em y),
  // compostos aqui: cada um com o seu dither, como nas duas passadas.
  "uniform vec4 uG4c0, uG4c1, uG4c2, uG4c3, uG4p;\n"
  "uniform vec4 uG4d[4], uG4q;\n"
  "vec4 rampa(float t, vec4 p, vec4 a, vec4 b, vec4 c, vec4 d){\n"
  "  vec3 k = clamp((vec3(t) - p.xyz) / max(p.yzw - p.xyz, vec3(0.0001)), 0.0, 1.0);\n"
  "  return t > p.z ? mix(c, d, k.z) : t > p.y ? mix(b, c, k.y) : mix(a, b, k.x);\n"
  "}\n"
  "void main(){\n"
  "  float m = bordaR(vUv, uRaio, uAspect) * uCor.a;\n"
  "  vec4 a = rampa(clamp(vUv.x,0.0,1.0), uG4p, uG4c0, uG4c1, uG4c2, uG4c3);\n"
  "  vec4 b = rampa(clamp(vUv.y,0.0,1.0), uG4q, uG4d[0], uG4d[1], uG4d[2], uG4d[3]);\n"
  "  a = a.a * m > 0.0005 ? nv_dither(a.rgb, a.a * m) : vec4(0.0);\n"
  "  b = b.a * m > 0.0005 ? nv_dither(b.rgb, b.a * m) : vec4(0.0);\n"
  "  float wa = a.a * (1.0 - b.a), alpha = wa + b.a;\n"
  "  if (alpha <= 0.0005) discard;\n"
  "  gl_FragColor = vec4((a.rgb * wa + b.rgb * b.a) / alpha, alpha);\n"
  "}\n",
  [GFX_VEU_LEITURA] =
  // O que passa (1 - alfa) por cada camada multiplica: e a conta das tres passadas
  // em qualquer ponto da fusao. A textura traz as duas manchas em forca cheia (R e G
  // o alfa, B e A a tinta ja multiplicada por ele). Sai em cor pre-multiplicada.
  "uniform vec4 uG4p, uG4c0, uG4c1, uG4c2;\n"
  "void main(){\n"
  "  vec2 k = clamp((vec2(vUv.y) - uG4p.xy) * uG4p.zw, 0.0, 1.0);\n"
  "  vec4 e = texture2D(uTex, vUv, NV_NIT);\n"
  "  vec2 t = 1.0 - uG4c1.xy * e.xy;\n"
  "  float a = 1.0 - (uG4c0.x - dot(k, uG4c0.yz)) * t.x * t.y;\n"
  "  float q = uG4c1.x * e.z * t.y + uG4c1.y * e.w;\n"
  "  float n = (NV_RUIDO_FIXO - 0.5) * (uDither / 255.0) * min(a * 250.0, 1.0);\n"
  "  gl_FragColor = vec4(uG4c2.rgb * q + n, a + 2.0 * n);\n"
  "}\n",
  // A LUZ DA HOME (gfx_veu_luz). A textura guarda so a FORMA, que nunca muda: R e G o
  // alfa dos veus lateral e vertical, B o alfa da luz radial, A quanto dela e a cor do
  // centro. As cores e a forca (uG4p.x) entram no desenho. Cada camada deixa passar
  // 1 - alfa, entao a conta e a das tres passadas em qualquer ponto da fusao.
#define NV_LUZ_PESOS(TEX) \
  "uniform vec4 uG4p, uG4c0, uG4c1, uG4c2;\n" \
  "void main(){\n" \
  "  vec4 e = texture2D(" TEX ", vUv);\n" \
  "  vec3 v = 1.0 - uG4p.x * e.rgb;\n" \
  "  float veu = v.x * v.y, passa = veu * v.z, meio = min(1.0 - e.a, e.b * uG4p.y);\n" \
  "  vec3 luz = uG4c0.rgb + e.a * uG4c1.rgb + meio * uG4c2.rgb;\n" \
  "  vec3 soma = uG4c0.rgb * (v.z - passa) + luz * (1.0 - v.z);\n"
  [GFX_VEU_LUZ] =
  NV_LUZ_PESOS("uTex")
  "  float n = (NV_RUIDO_FIXO - 0.5) * (uDither / 255.0) * min((1.0 - passa) * 250.0, 1.0);\n"
  "  gl_FragColor = vec4(soma + n, 1.0 - passa + 2.0 * n * step(0.002, passa));\n"
  "}\n",
  // O GFX_LUZ_DIN com a mesma luz por cima, numa passada opaca so.
  [GFX_LUZ_DIN_VEU] =
  NV_LUZ_PESOS("uTexB")
  "  vec3 bg = uDin.rgb * mix(1.0, uDin.a, smoothstep(0.0, 1.0, 1.0 - vAmb.y));\n"
  "  vec3 arte = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "  gl_FragColor = nv_dither(mix(bg, arte, uCor.a) * passa + soma, 1.0);\n"
  "}\n",
  [GFX_CRISTAL] =
  // uPar = (base, lado); uG4c0 = (livre, bisel, ancoraY, px) em fracao da
  // altura; (o envio dos uG4c depende de o programa usar uG4p)
  // uG4p.x = reflexo periodico (-9 = nenhum).
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4p;\n"
  FS_AZUL
  "float luma(vec3 c){ return dot(c, vec3(0.299,0.587,0.114)); }\n"
  "vec2 enq(vec2 uv){\n"
  "  if (uTexAsp <= 0.0) return uv;\n"
  "  float ra = uAspect / uTexAsp;\n"
  "  if (ra > 1.0) uv.y = uv.y / ra + (1.0 - 1.0/ra) * uG4c0.z;\n"
  "  else          uv.x = (uv.x - 0.5) * ra + 0.5;\n"
  "  return uv;\n"
  "}\n"
  "void main(){\n"
  "  float d = sdf(vUv, uRaio, uAspect);\n"
  "  float m = borda(d);\n"
  "  if (m <= 0.001) discard;\n"
  "  vec2 inv = vec2(1.0/uAspect, 1.0);\n"
  "  vec2 p = (vUv - 0.5) * vec2(uAspect, 1.0);\n"
  "  vec2 q = abs(p) - (vec2(0.5*uAspect, 0.5) - uRaio);\n"
  "  vec2 n = max(q.x,q.y) > 0.0 ? normalize(max(q,0.0) + 0.00001) : (q.x > q.y ? vec2(1.0,0.0) : vec2(0.0,1.0));\n"
  "  n *= vec2(p.x < 0.0 ? -1.0 : 1.0, p.y < 0.0 ? -1.0 : 1.0);\n"
  "  float pro = max(-d, 0.0);\n"
  "  float lab = clamp(1.0 - pro / uG4c0.y, 0.0, 1.0);\n"
  "  float curva = lab * lab * uFoco;\n"
  "  vec2 uv = vUv - n * curva * uG4c0.y * 2.2 * inv;\n"
  "  float fb = uPar.x > 0.0 ? smoothstep(uPar.x, min(uPar.x + 0.34, 1.0), vUv.y) : 0.0;\n"
  "  float fl = uPar.y >= 2.0 ? 1.0 : uPar.y > 0.0 ? 1.0 - smoothstep(uPar.y * 0.45, uPar.y, vUv.x) : 0.0;\n"
  "  float fosco = max(fb, fl);\n"
  // O desfoque vem PRONTO (uTexB, gfx_desfocado: uma vez por arte, guardado);
  // sem a copia ainda (uG4p.y = 0) o texto fica so sobre o escurecido.
  "  vec2 ue = clamp(enq(uv), 0.004, 0.996);\n"
  "  vec3 c = texture2D(uTex, ue, NV_NIT).rgb;\n"
  "  if (fosco > 0.0) c = mix(c, texture2D(uTexB, ue).rgb, fosco * uG4p.y);\n"
  "  float l = luma(c);\n"
  "  c = mix(vec3(l), c, 1.0 + fosco * 0.25 - (1.0 - uFoco) * 0.12);\n"
  "  c *= (1.0 - 0.58 * fb) * (1.0 - 0.62 * fl);\n"
  "  l = luma(c);\n"
  "  c *= min(1.0, mix(1.0, 0.30, fosco) / max(l, 0.001));\n"
  "  c *= mix(0.78, 1.0, uFoco);\n"
  "  if (uFoco > 0.004) {\n"
  "    vec3 z = mix(c, texture2D(uTexB, clamp(enq(vUv - n * 0.07 * inv), 0.004, 0.996)).rgb, uG4p.y);\n"
  "    vec3 luz = mix(z / max(max(z.r, max(z.g, z.b)), 0.08), vec3(1.0), 0.55);\n"
  // A luz CORRE pela borda enquanto a mola do foco chega e para no canto.
  "    float gi = (1.0 - uFoco) * 2.2;\n"
  "    vec2 L = vec2(-0.62 * cos(gi) + 0.78 * sin(gi), -0.62 * sin(gi) - 0.78 * cos(gi));\n"
  "    float k1 = pow(max(dot(n, L), 0.0), 2.6), k2 = pow(max(dot(n, -L), 0.0), 4.0);\n"
  "    float fio = 1.0 - smoothstep(1.2, 2.6, pro / uG4c0.w);\n"
  "    c *= 1.0 - 0.22 * lab * (1.0 - k1) * (1.0 - k2) * uFoco * (1.0 - fio);\n"
  "    c += luz * fio * (0.10 + 0.95 * k1 + 0.55 * k2) * uFoco;\n"
  "    c += luz * lab * lab * (0.20 * k1 + 0.10 * k2) * uFoco;\n"
  "    float e = (dot(vUv - 0.5, vec2(0.5029, -0.8644)) + uVarre) * 3.6;\n"
  "    c += luz * exp(-e * e) * 0.22 * min(abs(uVarre) * 3.0, 1.0) * uFoco;\n"
  "    float s = (vUv.x - vUv.y * 0.45 - uG4p.x) / 0.13;\n"
  "    c += luz * exp(-min(s * s, 40.0)) * 0.12 * uFoco;\n"
  "  }\n"
  "  c += (1.0 - smoothstep(0.8, 1.8, pro / uG4c0.w)) * 0.07 * (1.0 - uFoco);\n"
  "  gl_FragColor = vec4(clamp(c + nv_azul() * fosco, 0.0, 1.0), m * uCor.a);\n"
  "}\n",
  [GFX_SALA] =
  // uFoco > 0,5: a luz projetada (uTex desfocada). Senao o FUNDO DA SALA:
  // uG4p = topo + queda do degrade; uG4c0 = alfas (atual, anterior); uPar = centro.
  // Sem dither: sai num alvo pequeno, e quem o amplia (GFX_SNAP) pontilha.
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4p;\n"
  FS_AZUL
  "vec3 tinta(vec3 c, float k){\n"
  "  float l = dot(c, vec3(0.299,0.587,0.114));\n"
  "  c = max(mix(vec3(l), c, 1.08), 0.0);\n"
  "  return c / (max(max(l, 0.12), max(c.r, max(c.g, c.b)) * 0.72) * k);\n"
  "}\n"
  // A copia desfocada tem 256 niveis e a tinta multiplica por ate 8 numa arte
  // escura: a media de 9 leituras devolve os niveis que faltam.
  "vec3 lisa(sampler2D t, vec2 uv){\n"
  "  vec2 d = vec2(0.030, 0.045);\n"
  "  vec3 c = texture2D(t, uv).rgb * 2.0;\n"
  "  c += texture2D(t, uv + vec2(d.x, 0.0)).rgb + texture2D(t, uv - vec2(d.x, 0.0)).rgb;\n"
  "  c += texture2D(t, uv + vec2(0.0, d.y)).rgb + texture2D(t, uv - vec2(0.0, d.y)).rgb;\n"
  "  c += texture2D(t, uv + d * 0.7).rgb + texture2D(t, uv - d * 0.7).rgb;\n"
  "  c += texture2D(t, uv + vec2(d.x, -d.y) * 0.7).rgb + texture2D(t, uv - vec2(d.x, -d.y) * 0.7).rgb;\n"
  "  return c * 0.1;\n"
  "}\n"
  "void main(){\n"
  "  if (uFoco > 0.5) {\n"
  "    float abre = 1.0 + vUv.y * 0.55;\n"
  "    float x = (vUv.x - 0.5) * 1.55 / abre;\n"
  "    vec3 c = tinta(texture2D(uTex, vec2(clamp(x + 0.5, 0.02, 0.98), 0.96 - vUv.y * 0.5), NV_NIT).rgb, 2.2);\n"
  "    float lado = 1.0 - smoothstep(0.26 + 0.05 * vUv.y, 0.40 + 0.10 * vUv.y, abs(x));\n"
  "    float q = 1.0 - clamp(vUv.y, 0.0, 1.0);\n"
  "    gl_FragColor = vec4(clamp(c + nv_azul() * 1.5, 0.0, 1.0), clamp(lado * q * sqrt(q) * uCor.a, 0.0, 1.0));\n"
  "    return;\n"
  "  }\n"
  "  vec2 e = (vUv - uPar) * vec2(1.05, 1.25);\n"
  "  float a = 0.05 + 0.95 * exp(-dot(e, e) * 4.2);\n"
  "  vec3 c = uG4p.rgb * mix(1.0, uG4p.a, smoothstep(0.0, 1.0, vUv.y));\n"
  "  if (uG4c0.y > 0.0) c = mix(c, tinta(lisa(uTexB, clamp(coverAsp(vUv, uTexAspB), 0.0, 1.0)), 3.4), a * uG4c0.y);\n"
  "  if (uG4c0.x > 0.0) c = mix(c, tinta(lisa(uTex, clamp(cover(vUv), 0.0, 1.0)), 3.4), a * uG4c0.x);\n"
  // TETO DE LUZ do fundo: o texto cinza por cima fica >= 4,5:1 com qualquer arte.
  "  float l = max(dot(c, vec3(0.299,0.587,0.114)), max(c.r, max(c.g, c.b)) * 0.60);\n"
  "  c *= 0.150 / (0.150 + l * l / (0.150 + l));\n"
  "  gl_FragColor = vec4(clamp(c * " NV_ESC_SALA " + nv_azul_min(), 0.0, 1.0), 1.0);\n"
  "}\n",
  [GFX_FUNDO_FINO] =
  FS_AZUL
  "void main(){\n"
  "  vec3 c = texture2D(uTex, vec2(vUv.x, 1.0 - vUv.y), NV_NIT).rgb / " NV_ESC_SALA ";\n"
  "  gl_FragColor = vec4(clamp(c + nv_azul(), 0.0, 1.0), uCor.a);\n"
  "}\n",
  [GFX_VEU_ASSA] =
  // As mesmas paradas de homeluz.c (F5 B8 24 00 / 00 45 DA FF / 49 66 00), em
  // float e na mesma ordem. Sai pre-multiplicado, a cor vezes NV_ESC.
  FS_AZUL
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4c1;\n"
  "uniform vec4 uG4c2;\n"
  "uniform vec4 uG4p;\n"
  // Curva suave (Hermite monotona) PELOS MESMOS PONTOS da prancha: em trechos retos
  // a inclinacao quebra em cada parada, e o olho ve uma linha ali (banda de Mach).
  "float hm(float t, float x0, float x1, float y0, float y1, float m0, float m1){\n"
  "  float h = x1 - x0, u = clamp((t - x0) / h, 0.0, 1.0), u2 = u * u, u3 = u2 * u;\n"
  "  return y0 * (2.0*u3 - 3.0*u2 + 1.0) + y1 * (3.0*u2 - 2.0*u3) + h * (m0 * (u3 - 2.0*u2 + u) + m1 * (u3 - u2));\n"
  "}\n"
  "float r4(float t, vec4 p, vec4 a, vec4 m){\n"
  "  if (t < p.y) return hm(t, p.x, p.y, a.x, a.y, m.x, m.y);\n"
  "  if (t < p.z) return hm(t, p.y, p.z, a.y, a.z, m.y, m.z);\n"
  "  return hm(t, p.z, p.w, a.z, a.w, m.z, m.w);\n"
  "}\n"
  "vec4 sobre(vec4 b, vec3 c, float a){ return vec4(b.rgb * (1.0 - a) + c * a, b.a + a - b.a * a); }\n"
  "void main(){\n"
  "  vec4 v = vec4(0.0);\n"
  "  v = sobre(v, uG4c0.rgb, r4(vUv.x, vec4(0.0, 0.30, 0.56, 0.80), vec4(0.9608, 0.7216, 0.1412, 0.0), vec4(-0.40, -1.175, -0.931, 0.0)) * uG4p.x);\n"
  "  v = sobre(v, uG4c0.rgb, r4(vUv.y, vec4(0.32, 0.60, 0.86, 1.0), vec4(0.0, 0.2706, 0.8549, 1.0), vec4(0.0, 1.351, 1.418, 0.0)) * uG4p.x);\n"
  "  float t = clamp(length((vUv - vec2(0.08, 0.93)) / vec2(0.625, 0.61)), 0.0, 1.0);\n"
  "  float k1 = smoothstep(0.0, 0.58, t), k2 = smoothstep(0.58, 1.0, t);\n"
  "  vec3 c = mix(mix(uG4c2.rgb, uG4c1.rgb, k1), uG4c0.rgb, k2);\n"
  "  v = sobre(v, c, mix(mix(0.2863, 0.4, k1), 0.0, k2) * uG4p.x);\n"
  "  vec3 n = nv_azul_min();\n"
  "  gl_FragColor = clamp(vec4(v.rgb * " NV_ESC " + n, v.a + n.g), 0.0, 1.0);\n"
  "}\n",
  [GFX_HERO_LUZ] =
  // uPar.x > 0,5: so os veus, com alfa (troca de arte, trailer). O pontilhado
  // acompanha o veu: onde a arte aparece limpa ela sai exata, sem granulado.
  FS_AZUL
  "void main(){\n"
  "  vec4 v = texture2D(uTexB, vec2(vUv.x, 1.0 - vUv.y));\n"
  "  v.rgb /= " NV_ESC ";\n"
  "  vec3 n = nv_azul() * smoothstep(0.10, 0.60, v.a);\n"
  "  if (uPar.x > 0.5) { gl_FragColor = vec4(clamp((v.rgb + n) / max(v.a, 0.004), 0.0, 1.0), v.a * uCor.a); return; }\n"
  "  vec2 p = (vUv - 0.5) * (1.0 - 0.08 * uPar.y) + 0.5; p.y += 0.04 * uPar.y;\n"
  "  vec3 c = texture2D(uTex, clamp(cover(p), 0.0, 1.0), NV_NIT).rgb;\n"
  "  float a = uPar.y > 0.0 ? smoothstep(0.0, 1.0, (1.45 - 1.70 * uPar.y - vUv.y) / 0.45) : 1.0;\n"
  "  gl_FragColor = vec4(clamp(c * (1.0 - v.a) + v.rgb + n, 0.0, 1.0), a);\n"
  "}\n",
  [GFX_CRISTAL_R] =
  // uG4c0 = enquadramento pronto (escala, deslocamento); uG4p = (inicio da
  // base, tem copia desfocada, 1 px, lado).
  "uniform vec4 uG4c0;\n"
  "uniform vec4 uG4p;\n"
  FS_AZUL
  "void main(){\n"
  "  float d = sdf(vUv, uRaio, uAspect);\n"
  "  float m = borda(d);\n"
  "  if (m <= 0.001) discard;\n"
  "  vec2 uv = clamp(vUv * uG4c0.xy + uG4c0.zw, 0.004, 0.996);\n"
  "  vec3 c = texture2D(uTex, uv, NV_NIT).rgb;\n"
  "  if (uG4p.x + uG4p.w > 0.0) {\n"
  "    float fb = uG4p.x > 0.0 ? clamp((vUv.y - uG4p.x) * uPar.x, 0.0, 1.0) : 0.0;\n"
  "    float fl = uG4p.w >= 2.0 ? 1.0 : uG4p.w > 0.0 ? clamp((uG4p.w - vUv.x) * uPar.y, 0.0, 1.0) : 0.0;\n"
  "    float f = max(fb, fl); f = f * f * (3.0 - 2.0 * f);\n"
  "    if (f > 0.0) {\n"
  "      vec3 b = mix(c, texture2D(uTexB, uv).rgb, uG4p.y) * 0.42;\n"
  "      b *= min(1.0, 0.30 / max(dot(b, vec3(0.299,0.587,0.114)), 0.001));\n"
  "      c = mix(c, b, f) + nv_azul() * f;\n"
  "    }\n"
  "  }\n"
  "  c = c * 0.78 + clamp(1.6 + d / uG4p.z, 0.0, 1.0) * 0.07;\n"
  "  gl_FragColor = vec4(c, m * uCor.a);\n"
  "}\n",
  [GFX_HERO_DUO] =
  // uFoco = mistura; uPar = (percurso da deriva, lado). As duas andam POUCO e no mesmo
  // sentido, com folga de zoom para a borda nunca entrar, e no fim a nova esta no
  // mesmo lugar do cover parado. O veu animado sai depois, nas duas situacoes.
  "void main(){\n"
  "  float e = uPar.x, r = 1.0 - e;\n"
  // Com direcao a fusao VARRE a tela, numa faixa de 60% da largura: dois rostos nunca
  // ficam inteiros um sobre o outro.
  "  float k = uPar.y == 0.0 ? uFoco : smoothstep(0.0, 1.0, (uFoco * 1.6 - 0.5 - (0.5 - vUv.x) * uPar.y) / 0.6);\n"
  "  vec2 p = vUv - 0.5;\n"
  "  vec2 a = p * (1.0 - 0.06 * r) + 0.5; a.x -= uPar.y * 0.028 * r;\n"
  "  vec2 b = p * (1.0 - 0.06 * e) + 0.5; b.x += uPar.y * 0.028 * e;\n"
  "  vec3 c = mix(texture2D(uTexB, clamp(coverAsp(b, uTexAspB), 0.0, 1.0), NV_NIT).rgb,\n"
  "               texture2D(uTex, clamp(cover(a), 0.0, 1.0), NV_NIT).rgb, k);\n"
  "  gl_FragColor = vec4(c,1.0);\n"
  "}\n",
  [GFX_BANNER] =
  // As capas de estudio sao degrades de ~9 KB para a tela inteira: chegam com
  // degraus de 3 a 5 niveis, que nenhum pontilhado por cima esconde (dono, C9,
  // 24/12/2026). Onde a arte difere pouco da copia desfocada ela E um degrade, e
  // vale a copia; onde ha desenho, a arte. A saida e por ALFA: escurecer a arte
  // deixava uma faixa preta entre ela e a luz do fundo.
  FS_AZUL
  "void main(){\n"
  "  vec2 uv = clamp(cover(vUv), 0.0, 1.0);\n"
  "  vec3 c = texture2D(uTex, uv, NV_NIT).rgb;\n"
  "  vec2 d = vec2(0.0031, 0.0056);\n"
  "  vec3 b = (texture2D(uTexB, uv + d).rgb + texture2D(uTexB, uv - d).rgb\n"
  "          + texture2D(uTexB, uv + vec2(d.x, -d.y)).rgb + texture2D(uTexB, uv - vec2(d.x, -d.y)).rgb) * 0.25;\n"
  "  vec3 e = abs(c - b);\n"
  "  c = mix(b, c, smoothstep(0.026, 0.060, max(e.r, max(e.g, e.b))));\n"
  "  float a = (1.0 - 0.80 * (1.0 - smoothstep(0.0, 0.62, vUv.x))) * (1.0 - smoothstep(0.25, 1.0, vUv.y)) * uCor.a;\n"
  "  gl_FragColor = vec4(clamp(c + nv_azul(), 0.0, 1.0), a);\n"
  "}\n",
};

// So para o GFX_LUZ_DIN sem veu. A via opaca conserva o programa original.
// uFoco, livre neste modo, escolhe a origem do pontilhado. A geral usa a
// mesma fase de FS_AZUL. A tabela repete FUNDO_TAB_W colunas e arredonda em
// duas etapas, como fundoTabela, sem criar ou enviar uma textura a cada cor.
static const char *const FS_LUZ_DIN_ANALITICA =
  FS_AZUL
  "void main(){\n"
  "  vec3 bg = uDin.rgb * mix(1.0, uDin.a, smoothstep(0.0, 1.0, 1.0 - vAmb.y));\n"
  "  vec3 luz = texture2D(uTex, clamp(cover(vUv), 0.0, 1.0), NV_NIT).rgb;\n"
  "  NV_HP vec3 b;\n"
  "  if (uFoco > 1.5) {\n"
  "    NV_HP vec2 g = vec2(mod(gl_FragCoord.x, 64.0), gl_FragCoord.y);\n"
  "    NV_HP float f = fract(dot(g, vec2(0.06711056, 0.00583715)));\n"
  "    NV_HP float n = uLeve > 0.5 ? nv_ruido_leve() : fract(52.9829189 * f);\n"
  "    NV_HP float d = floor((n - 0.5) * uDither * 256.0 + 0.5);\n"
  // Promover antes de multiplicar. 65280 excede o alcance minimo de mediump.
  "    b = bg;\n"
  "    b = clamp(floor((floor(b * 65280.0 + 128.5) + d) / 256.0) / 255.0, 0.0, 1.0);\n"
  "  } else {\n"
  "    b = clamp(bg + nv_azul(), 0.0, 1.0);\n"
  "    b = floor(b * 255.0 + 0.5) / 255.0;\n"
  "  }\n"
  "  gl_FragColor = vec4(mix(b, luz, uCor.a), 1.0);\n"
  "}\n";

// Cada corpo declara o que usa; montar so o necessario mantem o shader enxuto.
static const struct { int sdf, cover; } PRECISA[GFX_NMODOS] = {
  {1,1}, {1,0}, {1,0}, {0,1}, {1,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0},
  {0,1}, {0,1},
  {1,0},   /* GFX_ANEL */
  {0,0},   /* GFX_OLHO    — SDF proprio, nao o do retangulo */
  {0,0},   /* GFX_FONTES  — idem */
  {0,0},   /* GFX_MARCA   — so o alpha da textura: sem SDF, sem cover */
  {0,0},   /* GFX_VEU_BAIXO — degrade vertical puro */
  {0,0},   /* GFX_SOCIAL */
  {0,1},   /* GFX_AVATAR */
  {0,0},   /* GFX_RETRATO */
  {0,0},   /* GFX_DISCO */
  {0,0},   /* GFX_EDITORIAL */
  {1,0},   /* GFX_VEU_CARD — precisa do SDF: o veu segue os cantos do card */
  {1,0},   /* GFX_BRILHO_TOPO — idem, e pelo mesmo motivo */
  {1,0},   /* GFX_ARTE — SDF para os cantos; sem cover, a arte nao e recortada */
  {1,0},   /* GFX_LUZ — SDF para os cantos do painel */
  {0,0},   /* GFX_SINO — glifo vetorial, sem textura nem SDF de retangulo */
  {1,0}    /* GFX_ESQUELETO — SDF para os cantos do card */,
  {0,0},   /* GFX_LINHA — distancia ao segmento, sem SDF de retangulo */
  {0,0},   /* GFX_CEU — procedural, sem textura */
  {1,0},   /* GFX_COR_GRAD — SDF do GFX_COR */
  {1,0},   /* GFX_ANEL_GRAD — SDF do GFX_ANEL */
  {0,0},   /* GFX_AMBIENTE — procedural, tela cheia */
  {1,0},   /* GFX_VITRINE — SDF para os cantos; o cover e proprio (ancoragem) */
  {0,0},   /* GFX_FUNDO_DIN — procedural, so cor, tela cheia */
  {0,0},   /* GFX_COPIA — so a leitura da textura */
  {0,1},   /* GFX_HERO_CAM */
  {0,1},   /* GFX_HERO_CHEIO_CAM */
  {1,0},   /* GFX_JANELA — SDF da abertura; o cover e o do quadro da tela */
  {0,0},   /* GFX_VEU_CSS — degrade puro, sem SDF */
  {1,0},   /* GFX_MINI — SDF dos cantos; a textura e um FBO */
  {1,0},   /* GFX_TEXTURA — SDF dos cantos; o recorte vem pronto em uJan */
  {1,0},   /* GFX_VIDRO — SDF proprio em pixels; o {1,..} so liga a margem de 1 px do quad */
  {1,0},   /* GFX_VITRINE_DIN — o do GFX_VITRINE */
  {0,0},   /* GFX_HOLOFOTE — procedural, tela cheia */
  {1,1},   /* GFX_CARD_HERO — same artwork, compiled with the reading tint */
  {0,0},   /* GFX_PALCO_CHAO — procedural floor pool */
  {0,0},   /* GFX_PALCO_ARTE — own anchored cover */
  {0,0},   /* GFX_COPIA_NITIDA */
  {0,0}, {0,0}, {0,0},   /* GFX_COPIA_EASU, GFX_COPIA_LANCZOS, GFX_RCAS */
  {0,0},   /* GFX_HDR_OUTPUT */
  {0,0},   /* GFX_FILMO_FUNDO */
  {0,0},   /* GFX_VINHETA — procedural */
  {1,0},   /* GFX_TELA_ARTE — cantos do recorte */
  {1,0},   /* GFX_GRAD4 — SDF dos cantos */
  {0,0},   /* GFX_SOMBRA_CX — forma fechada propria */
  {0,0},   /* GFX_BRILHO — elipse propria */
  {1,1},   /* GFX_ARTE_M6 — SDF dos cantos + cover */
  {0,0},   /* GFX_AREA_GRAFICO — recorte linear sem textura */
  {0,1},   /* GFX_HERO_M6 — cover + veus lateral/base numa passada opaca */
  {0,1},   /* GFX_LUZ_DIN */
  {0,1},   /* GFX_ARTE_CB */
  {0,0},   /* GFX_VEUS_CB */
  {0,0},   /* GFX_FUNDO_VEU */
  {1,0},   /* GFX_DEGRADE_PAR — SDF dos cantos */
  {0,0},   /* GFX_VEU_LEITURA */
  {0,0},   /* GFX_VEU_LUZ */
  {0,1},   /* GFX_LUZ_DIN_VEU */
  {1,0},   /* GFX_CRISTAL — SDF; o enquadramento e proprio (ancora) */
  {0,1},   /* GFX_SALA */
  {1,0},   /* GFX_CRISTAL_R */
  {0,1},   /* GFX_HERO_LUZ */
  {0,0},   /* GFX_VEU_ASSA */
  {0,0},   /* GFX_FUNDO_FINO */
  {0,1},   /* GFX_BANNER */
  {0,1},   /* GFX_HERO_DUO */
  {0,0},   /* GFX_CRISTAL_F07 — forma propria, sem textura */
  {1,0}    /* GFX_LOGO — SDF; o recorte vem em uJan */
};

static GLuint compila(GLenum tipo, const char *src) {
  GLuint s = glCreateShader(tipo);
  glShaderSource(s, 1, &src, NULL);
  glCompileShader(s);
  GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { char log[700]; glGetShaderInfoLog(s, 700, NULL, log); printf("gfx shader: %s\n", log); }
  return s;
}

// Monta o programa de um modo. Quase todos nascem em gfx_iniciar; o vidro
// (o fragment shader mais pesado) so no primeiro desenho dele, porque numa
// Mali-G52 sem cache o link de todos juntos segurava a tela preta por 12 s e
// quem desligou o vidro (o padrao) nunca o desenha.
static GLuint vsProg;
static GLuint quadVbo = 0;
static GLuint loteProg = 0, loteVbo = 0;
static float loteTelaAnt[2] = { -1.0f, -1.0f }, loteGAnt[4], loteVAnt[4] = { -1.0f, 0.0f, 0.0f, 0.0f };
static float loteCorAnt[4] = { -1.0f, 0.0f, 0.0f, 0.0f }, loteFocoAnt = -1.0f;
static int loteUniformesProntos;
static void loteCacheLimpar(void) {
  loteTelaAnt[0] = loteTelaAnt[1] = loteGAnt[0] = loteCorAnt[0] = -1.0f;
  loteFocoAnt = -1.0f;
  loteUniformesProntos = 0;
}

static GLint loteTela = -1, loteGiro = -1, loteVira = -1, loteTex = -1, loteCor = -1, loteFoco = -1;
static int loteFalhou = 0;
static int gfxVtex;
static int linkOcorreu;
int gfx_link_ocorreu(void) { int r = linkOcorreu; linkOcorreu = 0; return r; }
static int progMontarDef(Programa *dst, int m, int usarBayer, const char *defs) {
  GLuint vs = vsProg;
  char fonte[20000];
  const char *cabSemPref = FS_CABECA + (sizeof(NV_GLSL_PREFIXO) - 1);
  snprintf(fonte, sizeof fonte, "%s%s%s%s%s%s%s%s%s%s%s",
           NV_GLSL_PREFIXO, defs,
           (m == GFX_GRAD4 || m == GFX_MINI) ? "#define NV_MATERIAL_FOLHA 1\n" : "",
           gfxVtex ? "#define NV_VTEX 1\n" : "",
           (m == GFX_ANEL || m == GFX_ANEL_GRAD) ? "#define NV_INICIO_ARCO 1\n" : "",
           usarBayer ? "#define NV_DITHER_BAYER 1\n" : "",
           cabSemPref, m == GFX_CARD_HERO ? "#define HERO_CARD\n" : "",
           PRECISA[m].sdf ? FS_SDF : "", PRECISA[m].cover ? FS_COVER : "",
           dst == &luzDinAnalitica ? FS_LUZ_DIN_ANALITICA :
           FS_CORPO[m == GFX_CARD_HERO ? GFX_CARD : m]);
#ifdef NV_ALFA_RETO
  if (dst == &progsReto[RETO_TEXEL])
    snprintf(fonte, sizeof fonte, "%s%s%s", NV_GLSL_PREFIXO, cabSemPref, FS_RETO_TEXEL);
  else if (dst > progsReto && dst < progsReto + RETO_N) {
    size_t n = strlen(fonte);
    snprintf(fonte + n, sizeof fonte - n, "%s", FS_RETO_FIM);
  }
#endif
  GLuint p = glCreateProgram();
  GLuint fs = compila(GL_FRAGMENT_SHADER, fonte);
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos");
  linkOcorreu = 1;
  glLinkProgram(p);
  glDeleteShader(fs);
  GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) { char log[700]; glGetProgramInfoLog(p, 700, NULL, log);
             printf("gfx link modo %d: %s\n", m, log); glDeleteProgram(p); return 0; }
  dst->prog = p;
  dst->rect = glGetUniformLocation(p, "uRect");
  dst->tela = glGetUniformLocation(p, "uTela");
  dst->tex  = glGetUniformLocation(p, "uTex");
  dst->foco = glGetUniformLocation(p, "uFoco");
  dst->reflexo = glGetUniformLocation(p, "uReflexo");
  dst->par  = glGetUniformLocation(p, "uPar");
  dst->raio = glGetUniformLocation(p, "uRaio");
  dst->peso = glGetUniformLocation(p, "uPeso");
  dst->cor  = glGetUniformLocation(p, "uCor");
  dst->asp  = glGetUniformLocation(p, "uAspect");
  dst->texAsp = glGetUniformLocation(p, "uTexAsp");
  dst->forcarCover = glGetUniformLocation(p, "uForceCover");
  dst->veuTela = glGetUniformLocation(p, "uVeuTela");
  dst->heroiVeu = glGetUniformLocation(p, "uHeroiVeu");
  dst->borda  = glGetUniformLocation(p, "uBorda");
  dst->varre  = glGetUniformLocation(p, "uVarre");
  dst->veu    = glGetUniformLocation(p, "uVeu");
  dst->desl   = glGetUniformLocation(p, "uDesliza");
  dst->fundo  = glGetUniformLocation(p, "uFundo");
  dst->acento = glGetUniformLocation(p, "uAcento");
  dst->grad0  = glGetUniformLocation(p, "uGrad0");
  dst->grad1  = glGetUniformLocation(p, "uGrad1");
  dst->grad2  = glGetUniformLocation(p, "uGrad2");
  dst->gradTintaBranca = m == GFX_COR_GRAD ? glGetUniformLocation(p, "uGradTintaBranca") : -1;
  dst->tempo  = glGetUniformLocation(p, "uTempo");
  dst->reg0   = glGetUniformLocation(p, "uReg0");
  dst->reg1   = glGetUniformLocation(p, "uReg1");
  dst->reg2   = glGetUniformLocation(p, "uReg2");
  dst->reg3   = glGetUniformLocation(p, "uReg3");
  dst->vaza   = glGetUniformLocation(p, "uVaza");
  dst->amb    = glGetUniformLocation(p, "uAmb");
  dst->ambOn  = glGetUniformLocation(p, "uAmbOn");
  dst->texB   = glGetUniformLocation(p, "uTexB");
  dst->texAspB = glGetUniformLocation(p, "uTexAspB");
  dst->alfaB  = glGetUniformLocation(p, "uAlfaB");
  dst->alt    = glGetUniformLocation(p, "uAlt");
  dst->margem = glGetUniformLocation(p, "uMargem");
  dst->origemRuidoAtual = 0.0f;
  dst->origemRuido = glGetUniformLocation(p, "uOrigemRuido");
  dst->dither = glGetUniformLocation(p, "uDither");
  dst->azul = glGetUniformLocation(p, "uAzul");
  dst->dose = glGetUniformLocation(p, "uDose");
  dst->leve   = glGetUniformLocation(p, "uLeve");
  dst->jan    = glGetUniformLocation(p, "uJan");
  dst->sub    = glGetUniformLocation(p, "uSub");
  dst->giro   = glGetUniformLocation(p, "uGiro");
  dst->vira   = glGetUniformLocation(p, "uVira");
  dst->din    = glGetUniformLocation(p, "uDin");
  dst->g4c[0] = glGetUniformLocation(p, "uG4c0");
  dst->g4c[1] = glGetUniformLocation(p, "uG4c1");
  dst->g4c[2] = glGetUniformLocation(p, "uG4c2");
  dst->g4c[3] = glGetUniformLocation(p, "uG4c3");
  dst->g4p    = glGetUniformLocation(p, "uG4p");
  dst->g4d    = glGetUniformLocation(p, "uG4d");
  dst->g4q    = glGetUniformLocation(p, "uG4q");
  dst->rampa  = glGetUniformLocation(p, "uRampa");
  for (int v = 0; v < VID_NU; v++) dst->vid[v] = glGetUniformLocation(p, VID_NOMES[v]);
  dst->vtex = glGetUniformLocation(p, "uTexV");
  dst->vdensv = glGetUniformLocation(p, "uDensV");
  dst->vamostrav = glGetUniformLocation(p, "uAmostraV");
  dst->altAtual = -1.0f;
  dst->telaAtual[0] = NV_TELA_W; dst->telaAtual[1] = NV_TELA_H;
  dst->margemAtual = 0.0f;   // o default de um uniform recem-linkado e 0
  dst->leveAtual = 0.0f;
  dst->ditherAtual = -1.0f;
  dst->cacheIni = 0;
  glUseProgram(p);
  glUniform2f(dst->tela, NV_TELA_W, NV_TELA_H);
  // O default de um uniform recem-linkado e 0: o pedaco tem de nascer inteiro.
  if (dst->sub >= 0) glUniform4f(dst->sub, 0.0f, 0.0f, 1.0f, 1.0f);
  dst->subAtual[0] = dst->subAtual[1] = 0.0f;
  dst->subAtual[2] = dst->subAtual[3] = 1.0f;
  if (dst->giro >= 0) glUniform4f(dst->giro, 1.0f, 0.0f, 0.0f, 0.0f);
  dst->giroAtual[0] = 1.0f;
  dst->giroAtual[1] = dst->giroAtual[2] = dst->giroAtual[3] = 0.0f;
  memset(dst->viraAtual, 0, sizeof dst->viraAtual);
  glUniform1i(dst->tex, 0);
  if (dst->amb >= 0) glUniform1i(dst->amb, 1);
  if (dst->texB >= 0) glUniform1i(dst->texB, 2);
  if (dst->azul >= 0) glUniform1i(dst->azul, 4);
  if (dst->vid[VID_RUIDO] >= 0) glUniform1i(dst->vid[VID_RUIDO], 3);
  if (dst->vtex >= 0) glUniform1i(dst->vtex, 0);
  return 1;
}
static int progMontarEm(Programa *dst, int m, int usarBayer) { return progMontarDef(dst, m, usarBayer, ""); }
static int progMontar(int m) {
  return progMontarEm(&progs[m], m, gfxModoB3Idx(m) >= 0);
}

#ifdef NV_ALFA_RETO
static Programa *retoPrograma(int modo) {
  int i = modo == GFX_COPIA ? (retoPedido == GFX_RETO_TEXEL ? RETO_TEXEL : RETO_COPIA)
        : modo == GFX_COPIA_NITIDA ? RETO_NITIDA : modo == GFX_COPIA_EASU ? RETO_EASU
        : modo == GFX_COPIA_LANCZOS ? RETO_LANCZOS : modo == GFX_RCAS ? RETO_RCAS : -1;
  if (i < 0 || retoFalhou[i]) return NULL;
  if (!progsReto[i].prog) {
    progAtual = -1;
    if (!progMontarDef(&progsReto[i], modo, 0, i == RETO_TEXEL ? "" : "#define main nvPasse\n")) {
      retoFalhou[i] = 1;
      return NULL;
    }
  }
  return &progsReto[i];
}
void gfx_reto_usar(int modo) { retoPedido = modo; }
int gfx_reto_preparar(void) {
  int ant = retoPedido, ok;
  retoPedido = GFX_RETO_TEXEL;
  ok = retoPrograma(GFX_COPIA) != NULL;
  retoPedido = ant;
  return ok;
}
#endif

int gfx_iniciar(void) {
  static char vsFonte[8192];
  GLint vtUnits = 0;
#ifdef GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS
  glGetIntegerv(GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &vtUnits);
#endif
  if (getenv("NUVIO_SEM_VTEX")) vtUnits = 0;   // teste do fallback de GPUs sem textura no VS
  // O define tem de ficar depois do NV_GLSL_PREFIXO: no GLSL de desktop a
  // linha #version precisa continuar sendo a primeira.
  b3Ativo = gfxOptB3Ler();
  gfxVtex = vtUnits > 0;
  if (gfxVtex) {
    const char *nl = strchr(VS, '\n');
    if (nl) snprintf(vsFonte, sizeof vsFonte, "%.*s\n#define NV_VTEX 1\n%s", (int)(nl - VS), VS, nl + 1);
    else snprintf(vsFonte, sizeof vsFonte, "%s", VS);
    vsProg = compila(GL_VERTEX_SHADER, vsFonte);
  } else vsProg = compila(GL_VERTEX_SHADER, VS);
  // Capturas (tests/*_shot): NUVIO_TAMANHO_UI=1.2 liga o "Tamanho da
  // interface" sem passar por Ajustes. No app quem define e ajustes.c.
  { const char *t = getenv("NUVIO_TAMANHO_UI"); if (t && *t) { gfx_escala_ui_definir((float)atof(t)); escUiFixa = 1; } }
  { const char *t = getenv("NUVIO_ESCALA_TELA"); if (t && *t) { gfx_escala_txt_definir((float)atof(t)); escTxtFixa = 1; } }
  for (int m = 0; m < GFX_NMODOS; m++) {
    if (m == GFX_VIDRO || m >= GFX_COPIA_EASU) continue;   // sob demanda   // sob demanda: progMontar em gfx_rect
    if (m == GFX_VIDRO || m >= GFX_COPIA_EASU) continue;   // sob demanda: progMontar em gfx_rect
    if (!progMontar(m)) return 0;
  }
  glUseProgram(progs[GFX_CARD].prog);
  progAtual = GFX_CARD;

  // O quad vai num BUFFER, nao num ponteiro para memoria do processo.
  //
  // GLES2 e o GL de desktop aceitam array do cliente em glVertexAttribPointer,
  // e por isso isto funcionou na TV LG e no Mac durante todo o projeto. O
  // WebGL NAO aceita: o alvo Tizen roda dentro do Chromium, que recusa cada
  // desenho com "INVALID_OPERATION: drawArrays: no buffer is bound to enabled
  // attribute" — em WARNING, sem parar nada. O app subia, media quadro, escrevia
  // telemetria, e a tela ficava PRETA. Foi o primeiro defeito do port.
  //
  // O buffer e unico e fica ligado para sempre: todo desenho do app e este
  // mesmo quad de 4 vertices, deformado pelo uniform uRect no vertex shader.
  // Nenhum outro ponto do codigo liga GL_ARRAY_BUFFER, entao nao ha o que
  // restaurar por quadro.
  {
    static const GLfloat quad[] = { 0,0, 1,0, 0,1, 1,1 };
    glGenBuffers(1, &quadVbo);
    glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  }
  gfxBlend(1);
  // Blend SEPARADO para cor e alpha, e o GL_ONE do alpha nao e detalhe.
  //
  // Com GL_SRC_ALPHA nos dois canais, cada desenho translucido computa
  // dst.a = a*a + dst.a*(1-a) — ou seja, ele FURA a propria superficie. Um veu
  // a 40% derruba o alpha do destino de 1.0 para 0.76. Na TV o compositor
  // mistura a janela com o que esta atras dela usando esse alpha, entao o
  // buraco aparece como uma mancha escura; numa captura por glReadPixels ele e
  // invisivel, porque a captura le a cor e nao a composicao. Isso vale para
  // TODOS os veus e fades do app, nao so para a tela de video.
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  return 1;
}

static GfxMini warmAlvo;
#ifdef NV_WEBOS
static GfxMini veuGuia;
static float veuGuiaBaixo, veuGuiaDither;
static int veuGuiaEfeitosLeves, veuGuiaFalhou;
#endif
static void desfEncerrar(void);
static void iconesEncerrar(void);
static void vidLiberar(void);
static int heroM6Falhou;
static GLuint veuFitaProg, veuFitaVbo, cineProg;
static int veuFitaFalhou, cineFalhou;

static unsigned gfxCtxGen = 1u;
static GLuint azulTex[4];   // uma por fase do ciclo, ja na curva triangular
float gfx_fundo_rampa[3] = { -1.0f, -1.0f, -1.0f };
unsigned gfx_ctx_geracao(void) { return gfxCtxGen; }
static void cenaLiberar(void);
static void auroraLiberar(void);

static void veuDinEsquecer(void);
void gfx_encerrar(void) {
  gfxCtxGen++;
  glDeleteTextures(4, azulTex);   // 0 e ignorado; o contexto novo refaz
  memset(azulTex, 0, sizeof azulTex);
  gfx_mini_liberar(&warmAlvo);
  gfx_piso_liberar();
  cenaLiberar();
  auroraLiberar();
#ifdef NV_WEBOS
  gfx_mini_liberar(&veuGuia);
  veuGuiaFalhou = 0;
#endif
  iconesEncerrar();
  desfEncerrar();
  vidLiberar();
  gfx_brilho_encerrar();
  if (veuFitaProg) { glDeleteProgram(veuFitaProg); veuFitaProg = 0; }
  if (veuFitaVbo) { glDeleteBuffers(1, &veuFitaVbo); veuFitaVbo = 0; }
  veuFitaFalhou = 0;
  if (cineProg) { glDeleteProgram(cineProg); cineProg = 0; }
  cineFalhou = 0;
  if (loteProg) { glDeleteProgram(loteProg); loteProg = 0; }
  if (loteVbo) { glDeleteBuffers(1, &loteVbo); loteVbo = 0; }
  if (quadVbo) { glDeleteBuffers(1, &quadVbo); quadVbo = 0; }
  loteTela = loteGiro = loteVira = loteTex = loteCor = loteFoco = -1;
  loteFalhou = 0;
  for (int m = 0; m < GFX_NMODOS; m++)
    if (progs[m].prog) { glDeleteProgram(progs[m].prog); progs[m].prog = 0; }
  if (luzDinAnalitica.prog) glDeleteProgram(luzDinAnalitica.prog);
  memset(&luzDinAnalitica, 0, sizeof luzDinAnalitica);
  luzDinFalhou = luzDinAnaliticaFalhou = 0;
  luzDinFbo = -1;
  for (int i = 0; i < 2; i++) {
    if (progsB3Off[i].prog) glDeleteProgram(progsB3Off[i].prog);
    memset(&progsB3Off[i], 0, sizeof progsB3Off[i]);
    progsB3OffFalhou[i] = 0;
  }
  for (int i = 0; i < PV_N; i++) {
    if (progsVar[i].prog) glDeleteProgram(progsVar[i].prog);
    memset(&progsVar[i], 0, sizeof progsVar[i]);
    varFalhou[i] = 0;
  }
#ifdef NV_ALFA_RETO
  for (int i = 0; i < RETO_N; i++) if (progsReto[i].prog) glDeleteProgram(progsReto[i].prog);
  memset(progsReto, 0, sizeof progsReto);
  memset(retoFalhou, 0, sizeof retoFalhou);
#endif
  if (sombraTab) { glDeleteTextures(1, &sombraTab); sombraTab = 0; }
  if (leitura.tex) glDeleteTextures(1, &leitura.tex);
  memset(&leitura, 0, sizeof leitura);
  veuDinEsquecer();
  if (veuLuz.tex) glDeleteTextures(1, &veuLuz.tex);
  memset(&veuLuz, 0, sizeof veuLuz);
  glDeleteTextures(3, fundoTab.tex);   // 0 e ignorado
  free(fundoTab.px); free(fundoTab.ruido); memset(&fundoTab, 0, sizeof fundoTab);
  glDeleteTextures(VEU_TAB_N, veuTab.tex);
  memset(&veuTab, 0, sizeof veuTab);
  b3Ativo = -1;
  progAtual = -1;
  heroM6Falhou = 0;
}

// Ultima textura vista no bind. O driver ate ignora rebind do mesmo nome, mas
// so depois de pagar a entrada na chamada — e num quadro cheio de texto a
// MESMA textura de glifo e desenhada varias vezes seguida.
static GLuint texAtual = 0;

// Chamar quando uma textura e destruida (o nome pode ser reutilizado por
// glGenTextures) ou quando alguem deu glBindTexture por fora do gfx_rect
// (upload de arte, raster de glifo) — nos dois casos o cache mentiria.
// tex = 0 significa "esqueca tudo": e o que os uploads usam.
static void desfEsquecerFonte(GLuint tex);
static void vidroEsquecerFonte(GLuint tex);
static void briEsquecerFonte(GLuint tex);
static void salaEsquecer(GLuint tex);
static void salaAssar(void);
static void veuAssar(void);
static void veuDinAssar(void);
void gfx_tex_esquecer(GLuint tex) {
  if (tex == 0 || texAtual == tex) texAtual = 0;
  // Textura de arte que vai ser destruida: a copia desfocada dela deixa de
  // valer, porque o nome pode voltar de glGenTextures com OUTRA imagem.
  if (tex && tex == fundoFixoFonte) fundoFixoFonte = 0;
  if (tex) desfEsquecerFonte(tex);
  // O nome volta de glGenTextures com outra imagem e o mesmo hash: o backdrop
  // guardado do vidro deixa de valer. (tex = 0 e o bind por fora, todo quadro
  // no alvo interno do gpunivel — nao muda conteudo.)
  if (tex) vidroEsquecerFonte(tex);
  // O mesmo para a copia do brilho do foco (M6): o nome reciclado traria a
  // elipse da arte antiga.
  if (tex) briEsquecerFonte(tex);
  if (tex) salaEsquecer(tex);
}

GLuint gfx_tex_rgba_criar(int w, int h, const unsigned char *rgba) {
  GLuint t = 0;
  if (w <= 0 || h <= 0 || !rgba) return 0;
  glGenTextures(1, &t);
  if (!t) return 0;
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  gfx_tex_esquecer(0);
  return t;
}

void gfx_tex_rgba_destruir(GLuint tex) {
  if (!tex) return;
  gfx_tex_esquecer(tex);
  glDeleteTextures(1, &tex);
}

int    gfx_n_text = 0;
int    gfx_n_rect = 0, gfx_n_prog = 0, gfx_n_bind = 0, gfx_n_outros = 0;
unsigned gfx_furo_assin = 0;
double gfx_ms_rect = 0.0, gfx_ms_outros = 0.0;
// PREENCHIMENTO SUBMETIDO no quadro, em telas cheias (1920x1080 = 1,0).
// Nesta Mali o custo e de fragmento, nao de chamada: a nota no topo deste
// arquivo diz que DUAS camadas de tela cheia derrubavam o quadro para ~40fps.
// Sem contar a area, "quantas camadas cheias tem esta tela" e chute — com o
// contador e uma medida por quadro.
double gfx_fill = 0.0;
double gfx_fill_vis = 0.0;
double gfx_fill_gpu = 0.0, gfx_fill_gpu_mist = 0.0;
double gfx_fill_gpu_ult = 0.0, gfx_fill_gpu_mist_ult = 0.0;
unsigned long long gfx_modos_desligados = 0;
#ifdef NV_SHOT_HOOKS
unsigned gfx_shot_sombras = 0;  // sheet-sized GFX_SOMBRA draws, for tests
#endif
int    gfx_n_cheio = 0;   // desenhos que cobrem >= 50% da tela
int    gfx_n_cheio_gpu = 0;   // o mesmo, sem as passadas que pintam um alvo pequeno
// So na medida (tests/fluidez_perf.c, -DNV_FLUIDEZ_PERF): quantos desses foram
// desenhados COM mistura, que e a leitura da tela que a Mali paga a mais.
int    gfx_n_cheio_mistura = 0;
double gfx_fill_modo[GFX_NMODOS];
int gfx_rastro_grandes;
double gfx_fill_modo_ult[GFX_NMODOS];   // o do quadro anterior (o log le este)
static int efeitosLeves = 0;
// Dentro do ASSADO de um fundo (gfx_luz_canal) as GFX_LUZ valem mesmo com
// efeitos leves: o assado e pintado uma vez por cor, nao por quadro. Sem isto
// o Frost de toda TV no nivel 1 (TCL, Samsung Q80A: "[cor] fundo frost lido:
// esperado 61,60,59 ... tela 20,21,25") saia so com a base, quase preto.
static int assandoCanal = 0;
void gfx_definir_efeitos_leves(int leves) { efeitosLeves = leves ? 1 : 0; }
int  gfx_efeitos_leves(void) { return efeitosLeves; }
int gfx_veu_card_por(float fracao, float alfa) {
  int i;
  if (fracao <= 0.0f || alfa <= 0.001f) return 0;
  if (fracao > 1.0f) fracao = 1.0f;
  for (i = 0; i < 4; i += 2)
    if (gfx_veu_card_atual[i + 1] <= 0.0f) {
      gfx_veu_card_atual[i] = fracao; gfx_veu_card_atual[i + 1] = alfa; return 1; }
  return 0;
}
void gfx_veu_card_limpar(void) {
  memset(gfx_veu_card_atual, 0, sizeof gfx_veu_card_atual);
  gfx_veu_na_arte = 0;
}
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa) {
  GfxRect v;
  if (fracao <= 0.0f || alfa <= 0.001f) return;
  if (fracao > 1.0f) fracao = 1.0f;
  // Ja foi junto da arte (gfx_veu_na_arte): so o veu que ESTA na lista sai;
  // um pedido que nao foi previsto continua desenhado como antes.
  if (gfx_veu_na_arte) {
    int i;
    for (i = 0; i < 4; i += 2)
      if (gfx_veu_card_atual[i + 1] > 0.0f &&
          fabsf(gfx_veu_card_atual[i] - fracao) < 1e-4f &&
          fabsf(gfx_veu_card_atual[i + 1] - alfa) < 1e-4f) return;
  }
  v = (GfxRect){ card.x, card.y + card.h * (1.0f - fracao), card.w, card.h * fracao };
  // GFX_BRILHO_TOPO com uPar.y > 0: cheio da BASE ate 42% e zero no topo do
  // retangulo. O raio vira fracao da altura DESTE retangulo (o shader mede
  // pela altura), senao o canto do veu fecha mais que o do card.
  gfx_rect(v, 0, GFX_BRILHO_TOPO, 0, 1.0f, 0.42f, raio / fracao,
           0.02f, 0.02f, 0.03f, alfa);
}
// REALCE DO TOPO SO NA FAIXA QUE A RAMPA COBRE. O GFX_BRILHO_TOPO era pedido
// com o retangulo do cartao INTEIRO e a rampa cortava dentro (uPar.x): abaixo
// dela o fragmento saia com alfa 0 — e ainda assim era executado e misturado,
// em ~90% da area do cartao. MEDIDO na C9 (30/09/2026, Moderna, imersiva):
// 0,76 tela de GFX_BRILHO_TOPO por quadro, e sem ele a home ia de 44 a 60 fps.
//
// Aqui o retangulo e a faixa da rampa MAIS o raio do canto: os cantos de baixo
// do sub-retangulo caem onde a rampa ja e zero, entao o SDF arredondado ali
// nao apaga nada, e os cantos de cima sao os do cartao (mesmo raio em pixels,
// mesma borda). O pixel e o mesmo; a area submetida cai para `alcance` + raio.
void gfx_brilho_topo(GfxRect r, float raio, float alcance,
                     float cr, float cg, float cb, float ca) {
  float rpx, h2;
  GfxRect f;
  if (r.w <= 0.0f || r.h <= 0.0f || ca <= 0.001f || alcance <= 0.0f) return;
  if (alcance > 1.0f) alcance = 1.0f;
  rpx = raio * r.h;   // o shader mede o raio pela ALTURA (ver sdf em FS_SDF)
  if (rpx < 0.0f) rpx = 0.0f;
  h2 = r.h * alcance + rpx + 1.0f;
  if (h2 >= r.h) { gfx_rect(r, 0, GFX_BRILHO_TOPO, 0, alcance, 0, raio, cr, cg, cb, ca); return; }
  f = (GfxRect){ r.x, r.y, r.w, h2 };
  // O mesmo raio em pixels, agora em fracao da altura DESTE retangulo.
  gfx_rect(f, 0, GFX_BRILHO_TOPO, 0, r.h * alcance / h2, 0, rpx / h2, cr, cg, cb, ca);
}
// A ARTE DE TELA CHEIA DOS AJUSTES COM O VEU NA MESMA PASSADA. Devolve 0 (e nao
// desenha nada) quando nao da para garantir o mesmo pixel das duas passadas —
// arte e veu separados, o caminho de sempre: textura nao opaca, alfa < 1,
// opacidade de grupo, canto, deslize. `base` = alfa do veu no meio; `aEsq` e
// `aDir` = o que o degrade soma nas bordas (como em gfx_veu_css_base).
int gfx_arte_veu(GfxRect r, GLuint tex, float base, float aEsq, float aDir, float a) {
  if (!tex || !gfx_arte_opaca_atual || gfx_opacidade_grupo < 0.999f || a < 0.999f ||
      gfx_desliza_atual != 0.0f || snapAtivo || base <= 0.002f || base >= 1.0f) return 0;
  if (!(r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H)) return 0;
  if (progs[GFX_ARTE].foco < 0 || progs[GFX_ARTE].par < 0) return 0;
  gfx_rect(r, tex, GFX_ARTE, base, aEsq, aDir, 0.0f, 1, 1, 1, 1.0f);
  return 1;
}
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_rect(r, 0, GFX_VEU_CSS, curva, (float)borda, fim > 0.0f ? fim : 1.0f, 0.0f, 0, 0, 0, a);
}
// O veu com um chapado preto de alfa `base` por baixo, na mesma passada: o que
// era gfx_cor(r, 0, 0,0,0, base) + gfx_veu_css(...) vira uma camada so. A
// opacidade de grupo entra no chapado aqui (no degrade ela entra pelo uCor).
void gfx_veu_css_base(GfxRect r, int borda, float curva, float fim, float a, float base) {
  float b = base * gfx_opacidade_grupo;
  if (r.w <= 0.0f || r.h <= 0.0f || (a <= 0.002f && b <= 0.002f)) return;
  if (b > 1.0f) b = 1.0f;
  if (b < 0.0f) b = 0.0f;
  gfx_rect(r, 0, GFX_VEU_CSS, curva, (float)borda, fim > 0.0f ? fim : 1.0f, b, 0, 0, 0, a);
}
static int efeitosMinimos = 0;
void gfx_definir_efeitos_minimos(int m) { efeitosMinimos = m ? 1 : 0; }
int  gfx_efeitos_minimos(void) { return efeitosMinimos; }
static double gfxFreqMs = 0.0;
static unsigned azulQuadro; static int azulVivo = -1;
static int desfGeradosQuadro = 0;   // ver gfx_desfocado
// Estado da luz ambiente (ver a nota "A LUZ AMBIENTE PENDENTE", em gfx_rect).
static GLuint ambTex;          // a que se LE neste quadro (ambTexPar[ambLado])
#define AMB_N 4
static GLuint ambTexPar[AMB_N], ambFboPar[AMB_N];
static int ambLado;
int gfx_n_assados;
static float ambChave[20];
static int ambPendente, ambIntacta;
static float telaLisa[4];   // ambIntacta = 3: a cor da tela toda (o veu por cima do furo)
// A FONTE INTACTA: a textura que E a tela agora (ambIntacta = 1), lida pelo
// uAmb dos modos de arte. A luz imersiva (ambTex) ou um fundo de tela cheia
// adiado por gfx_luz_canal_adiar (o Frost assado). 0 = nenhuma.
static GLuint ambFonte;
static int assandoAmb;
// O que gfx_ambiente_descarregar pinta: a textura e se passa pelo nv_dither.
static GLuint ambPendTex;
static int ambPendPont;
// O FUNDO DA DINAMICA ADIADO (gfx_fundo_din_desenhar): cor do topo e queda.
static int dinPendente;
// FUNDO DA DINAMICA ADIADO PARA O FIM DO QUADRO, POR BAIXO DO QUE JA FOI
// DESENHADO (Android). A tela e limpa transparente (alfa 0); todo desenho
// mistura com SRC_ALPHA/ONE_MINUS_SRC_ALPHA e o alfa do destino vira a
// COBERTURA do que ja esta pintado (premultiplicado, porque o fundo era preto
// com alfa 0). No fim, o degrade entra com (ONE_MINUS_DST_ALPHA, ONE): o mesmo
// pixel da ordem de pintor, so que agora ele e pintado DEPOIS dos cartoes — e
// cada cartaz opaco deixou uma marca no buffer de profundidade
// (gfx_mascara_opaca), entao o fragmento do fundo embaixo dele e descartado
// antes de ser sombreado. MEDIDO na TCL Smart TV Pro (Mali-G52, GPU timer):
// o degrade de tela cheia custava 6,4 ms por quadro e ~70% dele ficava
// escondido sob as fileiras. Qualquer leitura da tela ou furo de video chama
// dinDescarregar antes, que resolve o fundo naquele ponto (correto em
// qualquer momento). Fora do Android (sem como medir) fica o caminho antigo.
static int dinAdiado, dinAdiadoOk = -1;
// A cena parada (gfx_cena_parada): 1 = os desenhos so fazem as contas, 2 = pintam e
// somam, 3 = a propria copia (fora das contas do vidro).
static int cenaModo;
static unsigned cenaSoma;
static void cenaSomar(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary,
                      float raio, float cr, float cg, float cb, float ca);
static void cenaVencer(void);
// Os retangulos OPACOS pintados neste quadro (gfx_mascara_opaca): o fundo
// adiado so e pintado no COMPLEMENTO deles. Nada de buffer de profundidade:
// MEDIDO na TCL (06/10), marcar os cartazes na profundidade custava mais
// fragmentos do que poupava — nesta GPU o custo e por fragmento invocado,
// nao por byte escrito — e o recorte em CPU nao invoca nenhum.
#define DIN_NOP 160
static GfxRect dinOp[DIN_NOP];
static int dinNOp;
static void dinResolverAdiado(void);
static float dinPend[4];
static void dinDescarregar(void);
static void dinPintar(float y0);
static int foscoBloq; // este quadro tem video vivo por baixo (gfx_vidro_fosco_bloquear)
unsigned gfx_quadro_n;
// O BACKDROP DO VIDRO (gfx_vidro): um snapshot desfocado em meia resolucao,
// dividido pelas superficies do quadro e reaproveitado entre quadros enquanto
// o que foi pintado antes de cada vidro nao muda. vidroHash resume TODO
// desenho do quadro ate aqui (vidroDesenho, chamado por gfx_rect e pelos
// furos). Regioes em layout de tela (x0, y0, x1, y1).
#define VID_N 16
#define VID_NFUROS 4
static int vidroNVidros, vidroNFuros;
static unsigned vidroHash, vidroHashModal;
// One shared full-screen backdrop per frame for every glass, every target,
// reused while nothing under the glasses changes. The old per-region path
// (Android until 2.0.5) cost the TCL home 4 copies + 20 blur passes per
// animated frame (tests/vidro_c9.sh, android tier).
// Capture slots: a frame whose glasses need several captures (a draw between
// them reaches the next one's read region, e.g. detail cards under a section
// title) keeps each in its own half-res target, so a static frame reuses all
// of them. Slot k is vidSlot[k], quarter res like vidFundo.
#define VID_NSLOTS 8
static unsigned vidroSlotHash[VID_NSLOTS];
static int vidroSlotValido[VID_NSLOTS], vidroSlot, vidroRecapturou;
static int ultimoVeto = -1, vetoEmTransicao, vetoParaB;
static int vidroSlotRecap[VID_NSLOTS];
static float vidroRecapBox[4];
// Conservative texture dependencies: collisions only cause extra captures.
// Retiring a foreground label must not invalidate an unrelated backdrop.
#define VID_DEP_WORDS 32
static unsigned vidroDep[VID_DEP_WORDS], fundoDep[VID_DEP_WORDS], vidroSlotDep[VID_NSLOTS][VID_DEP_WORDS];
static void vidroDepAnotar(GLuint tex) {
  if (tex) vidroDep[(tex / 32) % VID_DEP_WORDS] |= 1u << (tex % 32);
}
static float vidroLeAnt[4], vidroLeCur[4];   // union of what the glasses read, last/this frame
// The same as up to VID_NREG boxes, merged where they overlap: what the backdrop
// capture copies and blurs (vidroFundoFechar).
#define VID_NREG 4
static float vidroRegAnt[VID_NREG][4], vidroRegCur[VID_NREG][4];
static int vidroNRegAnt, vidroNRegCur;
static float vidroModalRegAnt[VID_NREG][4], vidroModalRegCur[VID_NREG][4];
static float vidroModalBoxAnt[VID_NREG][4];
static unsigned vidroModalRegHash[VID_NREG];
static int vidroNModalRegAnt, vidroNModalRegCur;
static float vidroDesde[4];   // caixa do que foi pintado na tela desde a ultima captura
static float vidroVidros[VID_N][4], vidroFuros[VID_NFUROS][4];
static unsigned char vidroIlhas[VID_N];
int gfx_vidro_capturas, gfx_vidro_passadas;
int gfx_vidro_camada;
double gfx_vidro_fill, gfx_vidro_copia;
// BACKDROP-ONLY SOURCE (docs/fosco-nova.md): the glasses read a blurred copy
// of the backdrop layer alone (art, light, veils: every draw before the
// frame's first content draw), captured when that layer changes. Rows
// scrolling and focus moving under the glass no longer recapture. Off
// (-DNV_VIDRO_SO_FUNDO=0) = the old capture of everything under each glass.
#ifndef NV_VIDRO_SO_FUNDO
#define NV_VIDRO_SO_FUNDO 1
#endif
int gfx_vidro_so_fundo = NV_VIDRO_SO_FUNDO;
// fundoFim: 0 layer still open, 1 closed and vidFundo holds it, 2 closed
// without it (old path). fundoDepois: a full-screen draw (modal veil) came
// after the layer, so the glasses need the old path to see it.
static int fundoFim, fundoDepois, fundoValido;
static unsigned fundoHash;
// A backdrop crossfading under moving glass (detail page title <-> episodes,
// #205): every frame changed the hash and recaptured + reblurred it, a copy
// that flushes the tiles on Mali (C9/TCL lag both ways). While the caller sets
// a step key, one capture serves every frame of the same step; the exact hash
// path resumes once the key is cleared (-1, every frame). Only the regions the
// glasses read are captured: the rest of the screen never reaches a blurred
// pixel, and copying it cost a full screen of bandwidth on every crossfade step.
static int fundoPasso = -1, fundoPassoCap = -1;
void gfx_vidro_fundo_passo(int passo) { fundoPasso = passo; }
// Retained clean backdrop (vidBackdrop, full screen, before foreground), valid
// apart from the regional blur: a glass entering a new region after foreground
// blurs from it instead of the live framebuffer.
static int retidoValido, retidoQuadro, retidoFalhou;
static unsigned retidoHash, retidoDep[VID_DEP_WORDS];
static GLuint ultimoFundoCanalTex, canalFonteQuadro;
static GLuint vidModalTmp, vidModalTmpFbo, vidModalTex, vidModalFbo;
static unsigned vidBackdropScreenHash = 2166136261u, vidModalHash;
static unsigned vidModalDep[VID_DEP_WORDS];
static int vidModalW, vidModalH, vidModalValido, vidModalCapturadoQuadro;
int gfx_modal_blur_capturas, gfx_modal_blur_passadas, gfx_modal_blur_w, gfx_modal_blur_h;
static void vidroFundoFechar(void);
static int vidroFundoModo(GfxRect r, GfxModo m) {
  static const unsigned long long FUNDO =
    1ull << GFX_HERO | 1ull << GFX_FUNDO | 1ull << GFX_VEU_TOPO | 1ull << GFX_SNAP | 1ull << GFX_DETALHE |
    1ull << GFX_HERO_CHEIO | 1ull << GFX_VEU_BAIXO | 1ull << GFX_SOCIAL | 1ull << GFX_EDITORIAL |
    1ull << GFX_BRILHO_TOPO | 1ull << GFX_LUZ | 1ull << GFX_CEU | 1ull << GFX_AMBIENTE | 1ull << GFX_VITRINE |
    1ull << GFX_FUNDO_DIN | 1ull << GFX_HERO_CAM | 1ull << GFX_HERO_CHEIO_CAM | 1ull << GFX_VEU_CSS |
    1ull << GFX_VITRINE_DIN | 1ull << GFX_PALCO_ARTE | 1ull << GFX_HERO_M6;
  if (((unsigned)m < 64 && ((FUNDO >> (unsigned)m) & 1ull)) ||
      (m != GFX_VIDRO && r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H))
    return 1;
  if (gpun_opt_b2()) {
    if (m == GFX_ARTE_M6 && r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W) return 1;
    if ((m == GFX_GRAD4 || m == GFX_DEGRADE_PAR || m == GFX_VEU_LUZ) && r.x <= 0.0f && r.x + r.w >= NV_TELA_W) return 1;
  }
  return 0;
}
// Os hashes do vidro so sao comparados dentro da sessao: palavra a palavra,
// nao byte a byte. O desenho e o mesmo; cada iteracao cobre quatro bytes.
static unsigned vidroSoma32(unsigned h, uint32_t u) {
  h ^= u;
  h *= 16777619u;
  return h ^ (h >> 13);
}
static unsigned vidroSomaBuf32(unsigned h, const void *p, size_t n) {
  const unsigned char *b = p;
  while (n >= 4) {
    uint32_t u;
    memcpy(&u, b, sizeof u);
    h = vidroSoma32(h, u);
    b += 4; n -= 4;
  }
  while (n--) h = (h ^ *b++) * 16777619u;
  return h;
}
static void vidroSomaPar(const void *p, const void *modal, size_t n) {
  const unsigned char *b = p, *m = modal;
  while (n >= 4) {
    uint32_t u, v;
    memcpy(&u, b, sizeof u); memcpy(&v, m, sizeof v);
    vidroHash = vidroSoma32(vidroHash, u);
    vidroHashModal = vidroSoma32(vidroHashModal, v);
    b += 4; m += 4; n -= 4;
  }
  while (n--) {
    vidroHash = (vidroHash ^ *b++) * 16777619u;
    vidroHashModal = (vidroHashModal ^ *m++) * 16777619u;
  }
}
static void vidroSoma(const void *p, size_t n) {
  vidroHash = vidroSomaBuf32(vidroHash, p, n);
  vidroHashModal = vidroSomaBuf32(vidroHashModal, p, n);
}
static void vidroBackdropSoma(const void *p, size_t n) {
  vidBackdropScreenHash = vidroSomaBuf32(vidBackdropScreenHash, p, n);
}
static void vidroQuant(float *dst, const float *src, int n) {
  int i;
  for (i = 0; i < n; i++) {
    float q = floorf(src[i] * 256.0f + 0.5f);
    dst[i] = q == 0.0f ? 0.0f : q;
  }
}
static void vidroSomaQ(const float *src, int n) {
  float q[16];
  while (n > 0) {
    int k = n > 16 ? 16 : n;
    vidroQuant(q, src, k);
    vidroSoma(q, (size_t)k * sizeof q[0]);
    src += k;
    n -= k;
  }
}
static void vidroBackdropSomaQ(const float *src, int n) {
  float q[16];
  while (n > 0) {
    int k = n > 16 ? 16 : n;
    vidroQuant(q, src, k);
    vidroBackdropSoma(q, (size_t)k * sizeof q[0]);
    src += k;
    n -= k;
  }
}
static void vidroSomaBuf(unsigned *h, const void *p, size_t n) {
  *h = vidroSomaBuf32(*h, p, n);
}
static void vidroSomaBufQ(unsigned *h, const float *src, int n) {
  float q[16];
  while (n > 0) {
    int k = n > 16 ? 16 : n;
    vidroQuant(q, src, k);
    vidroSomaBuf(h, q, (size_t)k * sizeof q[0]);
    src += k;
    n -= k;
  }
}
static void vidroUne(float a[4], float x0, float y0, float x1, float y1) {
  if (a[2] <= a[0]) { a[0] = x0; a[1] = y0; a[2] = x1; a[3] = y1; return; }
  if (x0 < a[0]) a[0] = x0;
  if (y0 < a[1]) a[1] = y0;
  if (x1 > a[2]) a[2] = x1;
  if (y1 > a[3]) a[3] = y1;
}
static int vidroCruza(const float a[4], const float b[4]) {
  return a[2] > a[0] && b[2] > b[0] && a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3];
}
static int vidroContem(const float a[4], const float b[4]) {
  return a[2] > a[0] && a[0] <= b[0] && a[1] <= b[1] && a[2] >= b[2] && a[3] >= b[3];
}
static void vidroRegUne(float r[][4], int *n, const float b[4]) {
  float u[4];
  int i;
  memcpy(u, b, sizeof u);
  for (i = 0; i < *n; i++)
    if (vidroCruza(r[i], u)) {
      vidroUne(u, r[i][0], r[i][1], r[i][2], r[i][3]);
      memcpy(r[i], r[--*n], sizeof u); i = -1;
    }
  if (*n == VID_NREG) { vidroUne(r[*n - 1], u[0], u[1], u[2], u[3]); return; }
  memcpy(r[(*n)++], u, sizeof u);
}
static int vidroRegContem(const float r[][4], int n, const float b[4]) {
  int i;
  for (i = 0; i < n; i++) if (vidroContem(r[i], b)) return 1;
  return 0;
}
static int vidroRegCruza(const float r[][4], int n, const float b[4]) {
  int i;
  for (i = 0; i < n; i++) if (vidroCruza(r[i], b)) return 1;
  return 0;
}
#define VID_ALCANCE 68.0f   // BLUR_REACH: ate onde a lente e o desfoque leem fora do vidro
#define VID_FOLGA 64.0f     // slack around last frame's glass regions (scroll per frame)
// Quantize modal coverage to whole layout pixels and ignore reads beyond the screen.
static void vidroRegModal(float reg[4], const float lido[4], float folga) {
  reg[0] = fmaxf(0.0f, floorf(lido[0]) - folga);
  reg[1] = fmaxf(0.0f, floorf(lido[1]) - folga);
  reg[2] = fminf(NV_TELA_W, ceilf(lido[2]) + folga);
  reg[3] = fminf(NV_TELA_H, ceilf(lido[3]) + folga);
}
#ifdef NV_SHOT_HOOKS
// tests/dina_pisca_shot.c: a copia do backdrop tem de acontecer com o fundo
// da Dinamica adiado JA resolvido na tela (dinAdiado = 0). 1 = leu o
// framebuffer transparente do clear — a faixa que piscava no Apple TV+frost.
int gfx_vidro_copia_com_din_adiado;
#endif
static int vidroDentro(GfxRect r) {
  float b[4] = { r.x, r.y, r.x + r.w, r.y + r.h };
  int i;
  for (i = 0; i < vidroNVidros; i++) if (vidroContem(vidroVidros[i], b)) return 1;
  return 0;
}
// Conteudo que muda sem passar pelo hash (textura reenviada no lugar, nome
// de textura reaproveitado): nenhum vidro reaproveita a captura antiga.
void gfx_modal_blur_invalidar(void) { vidModalValido = 0; vidModalCapturadoQuadro = 0; }
void gfx_vidro_sujar(void) {
  memset(vidroSlotValido, 0, sizeof vidroSlotValido); fundoValido = 0;
  retidoValido = retidoQuadro = 0;
  vidModalValido = 0; vidModalCapturadoQuadro = 0;
}
static void vidroEsquecerFonte(GLuint tex) {
  unsigned word = (tex / 32) % VID_DEP_WORDS, bit = 1u << (tex % 32);
  if (fundoDep[word] & bit) fundoValido = 0;
  if (retidoDep[word] & bit) retidoValido = retidoQuadro = 0;
  if (vidModalDep[word] & bit) { vidModalValido = 0; vidModalCapturadoQuadro = 0; }
  for (int i = 0; i < VID_NSLOTS; i++)
    if (vidroSlotDep[i][word] & bit) vidroSlotValido[i] = 0;
}
static int vidroFrost(void);
static int vidroColetaConfigAtiva(void) {
  if (vetoEmTransicao) return 1;   // o crossfade A/B ainda pode ler o fundo retido
  return ajustes_vidro_fosco() && vidroFrost() && !efeitosMinimos;
}
static int vidroColetaAtiva(void) { return vidroColetaConfigAtiva() && !foscoBloq; }
// Sem frost possivel o vidro sai chapado e nenhuma captura reusa estes hashes.
// Nao coletar nada aqui e invisivel; ao religar, gfx_novo_quadro invalida o cache.
// Todo desenho do quadro, ja em layout de tela (r depois de GFX_TR_RECT e da
// escala): entra no hash, e o que cai na tela entra na caixa vidroDesde.
static void vidroDesenho(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary,
                         float raio, float cr, float cg, float cb, float ca, int comAmbLigado) {
  if (assandoAmb || assandoCanal || cenaModo == 3 || !vidroColetaAtiva()) return;
  const Programa *P = &progs[modo];
  const int optB2 = gpun_opt_b2();
  float v[24] = { r.x, r.y, r.w, r.h, foco, parx, pary, raio, cr, cg, cb, ca, gfx_opacidade_grupo,
                  subAtual[0], subAtual[1], subAtual[2], subAtual[3], gfx_tex_aspect_atual,
                  gfx_desliza_atual, gfx_varre_atual, gfx_borda_foco_atual, nv_ambiente_forca,
                  gfx_card_forcar_cover_atual, gfx_card_veu_tela_atual };
  int e[9] = { (int)modo, (int)tex, recorteAtivo, blendLigado, giroOn, miniAtiva, snapAtivo,
               efeitosLeves, telaW };
  int conta = 1;
  int texEhAmb = ambTex && P->tex >= 0 && tex == ambTex;
  int usaAmb = texEhAmb || (comAmbLigado && ambTex && ambFonte == ambTex);
  // Only what can reach the pixels the glasses read decides reuse. Unsettled
  // easing drifts below 1/256 forever (detail veil, logo, island shadow), a
  // draw wholly off the screen paints nothing, a draw outside what last
  // frame's glasses read changes no blurred pixel (the player's progress bar
  // under a clock island in the letterbox band of 2.39:1 video), and the
  // Explore sky's clock rides in `foco`: hashed raw, each made every frame
  // "changed" and recaptured the backdrop at 60 fps.
  unsigned modalMask = 0u;
  if (!snapAtivo && !miniAtiva && !giroOn && telaW == telaRealW && telaH == telaRealH) {
    float b[4] = { r.x, r.y, r.x + r.w, r.y + r.h };
    int cruzaModal = 0;
    if (optB2 && vidroNModalRegAnt > 0) {
      for (int mi = 0; mi < vidroNModalRegAnt; mi++)
        if (vidroCruza(vidroModalBoxAnt[mi], b)) modalMask |= (1u << mi);
      cruzaModal = modalMask != 0u;
    }
    if (r.x >= NV_TELA_W || r.y >= NV_TELA_H || r.x + r.w <= 0.0f || r.y + r.h <= 0.0f) return;
    if (optB2 && (vidroNRegAnt > 0 || vidroNModalRegAnt > 0))
      conta = cruzaModal || vidroRegCruza(vidroRegAnt, vidroNRegAnt, b);
    else
      conta = vidroCruza(vidroLeAnt, b);
    // The first content draw closes the backdrop layer: vidroHash is its hash.
    // Every backdrop draw enters it, wherever it lands: the copy is then
    // valid for a glass anywhere on the screen (the focus glass moving).
    if (gfx_vidro_so_fundo && modo != GFX_SOMBRA) {
      if (!fundoFim && !vidroFundoModo(r, modo)) vidroFundoFechar();
      else if (fundoFim && modo != GFX_VIDRO && r.x <= 0.0f && r.y <= 0.0f &&
               r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H) fundoDepois = 1;
      if (!fundoFim) {
        conta = 1;
        if (modo != GFX_SNAP || tex != ultimoFundoCanalTex) ultimoFundoCanalTex = 0;
      }
    }
    if (optB2 && conta && (!gfx_vidro_so_fundo || fundoFim) && !gfx_vidro_camada && !cruzaModal &&
        (modo == GFX_VIDRO || vidroDentro(r) || (modo == GFX_SOMBRA && (fundoFim || vidroNVidros > 0))))
      conta = 0;
  }
  {
    int i;
    if (optB2) {
      if (P->sub < 0) v[13] = v[14] = v[15] = v[16] = 0.0f;
      if (P->texAsp < 0) v[17] = 0.0f;
      if (P->desl < 0) v[18] = 0.0f;
      if (P->varre < 0) v[19] = 0.0f;
      if (P->borda < 0) v[20] = 0.0f;
      if (P->vaza < 0 && !usaAmb) v[21] = 0.0f;
      if (P->forcarCover < 0) v[22] = 0.0f;
      if (P->veuTela < 0) v[23] = 0.0f;
    }
    if (modo == GFX_CEU) v[4] = v[5] = floorf(v[4] * 2.0f);   // sky: twice a second
    for (i = 0; i < 24; i++) {
      float q = floorf(v[i] * 256.0f + 0.5f);
      v[i] = (optB2 && q == 0.0f) ? 0.0f : q;
    }
  }
  {
    // O assado alterna texturas. A chave do vidro segue a luz que elas carregam.
    if (texEhAmb) e[1] = -1;
    if (modo != GFX_VIDRO && modo != GFX_SOMBRA && !snapAtivo && !miniAtiva && !giroOn &&
        telaW == telaRealW && telaH == telaRealH) {
      if (!texEhAmb && P->tex >= 0) vidroDepAnotar(tex);
      if (P->texB >= 0) vidroDepAnotar(camTexB);
      if (comAmbLigado && ambFonte && ambFonte != ambTex) {
        vidroDepAnotar(ambFonte);
        vidroBackdropSoma(&ambFonte, sizeof ambFonte);
      }
      vidroBackdropSoma(v, sizeof v);
      vidroBackdropSoma(e, sizeof e);
      if (recorteAtivo) vidroBackdropSoma(recorteBox, sizeof recorteBox);
      if (optB2) {
        if (P->jan >= 0) vidroBackdropSomaQ(modo == GFX_TEXTURA ? txUv : gfx_janela_atual, 4);
        if (P->veu >= 0) vidroBackdropSomaQ(gfx_veu_card_atual, 4);
        if (P->heroiVeu >= 0) vidroBackdropSomaQ(gfx_card_heroi_veu_atual, 4);
        if (P->g4p >= 0) {
          vidroBackdropSomaQ(gfxG4p, 4);
          for (int gi = 0; gi < 4; gi++) if (P->g4c[gi] >= 0) vidroBackdropSomaQ(gfxG4c[gi], 4);
          if (P->g4q >= 0) { vidroBackdropSomaQ(gfxG4q, 4); vidroBackdropSomaQ(gfxG4d[0], 16); }
        }
        if (P->tempo >= 0 || usaAmb) {
          float tqModal = floorf(nv_tempo_viva);
          if (tqModal == 0.0f) tqModal = 0.0f;
          vidroBackdropSoma(&tqModal, sizeof tqModal);
        }
        if (usaAmb) {
          float luz[4] = { nv_ambiente_forca, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B };
          vidroBackdropSomaQ(luz, 4);
        }
        if (P->reg0 >= 0 || usaAmb) vidroBackdropSomaQ(&nv_ambiente_viva[0][0], 12);
        if (P->grad0 >= 0) vidroBackdropSomaQ(&nv_grad_viva[0][0], 9);
        if (P->din >= 0) vidroBackdropSomaQ(dinPend, 4);
        if (P->texB >= 0) {
          vidroBackdropSoma(&camTexB, sizeof camTexB);
          vidroBackdropSomaQ(&camAlfaB, 1);
          if (P->texAspB >= 0) vidroBackdropSomaQ(&camAspB, 1);
        }
      } else {
        if (P->jan >= 0) vidroBackdropSoma(modo == GFX_TEXTURA ? txUv : gfx_janela_atual, sizeof txUv);
        if (P->veu >= 0) vidroBackdropSoma(gfx_veu_card_atual, sizeof gfx_veu_card_atual);
        if (P->heroiVeu >= 0) vidroBackdropSoma(gfx_card_heroi_veu_atual, sizeof gfx_card_heroi_veu_atual);
        if (P->tempo >= 0 || usaAmb) {
          float tqModal = floorf(nv_tempo_viva);
          vidroBackdropSoma(&tqModal, sizeof tqModal);
        }
        if (usaAmb) {
          float luz[] = { nv_ambiente_forca, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B };
          vidroBackdropSoma(luz, sizeof luz);
        }
        if (P->reg0 >= 0 || usaAmb) vidroBackdropSoma(nv_ambiente_viva, sizeof nv_ambiente_viva);
        if (P->grad0 >= 0) vidroBackdropSoma(nv_grad_viva, sizeof nv_grad_viva);
        if (P->din >= 0) vidroBackdropSoma(dinPend, sizeof dinPend);
        if (P->texB >= 0) {
          vidroBackdropSoma(&camTexB, sizeof camTexB);
          vidroBackdropSoma(&camAlfaB, sizeof camAlfaB);
        }
      }
    }
    if (conta) {
      if (!texEhAmb && P->tex >= 0) vidroDepAnotar(tex);
      if (P->texB >= 0) vidroDepAnotar(camTexB);
      if (optB2) {
        unsigned dm = 2166136261u;
        if (comAmbLigado && ambFonte && ambFonte != ambTex) {
          vidroDepAnotar(ambFonte);
          vidroSoma(&ambFonte, sizeof ambFonte);
          if (modalMask) vidroSomaBuf(&dm, &ambFonte, sizeof ambFonte);
        }
        vidroSoma(v, sizeof v);
        vidroSoma(e, sizeof e);
        if (recorteAtivo) vidroSoma(recorteBox, sizeof recorteBox);
        if (modalMask) {
          vidroSomaBuf(&dm, v, sizeof v);
          vidroSomaBuf(&dm, e, sizeof e);
          if (recorteAtivo) vidroSomaBuf(&dm, recorteBox, sizeof recorteBox);
        }
        if (giroOn) { vidroSomaQ(giroLayout, 3); if (modalMask) vidroSomaBufQ(&dm, giroLayout, 3); }
        if (P->jan >= 0) {
          const float *jp = modo == GFX_TEXTURA ? txUv : gfx_janela_atual;
          vidroSomaQ(jp, 4);
          if (modalMask) vidroSomaBufQ(&dm, jp, 4);
        }
        if (P->veu >= 0) { vidroSomaQ(gfx_veu_card_atual, 4); if (modalMask) vidroSomaBufQ(&dm, gfx_veu_card_atual, 4); }
        if (P->heroiVeu >= 0) { vidroSomaQ(gfx_card_heroi_veu_atual, 4); if (modalMask) vidroSomaBufQ(&dm, gfx_card_heroi_veu_atual, 4); }
        if (P->g4p >= 0) {
          vidroSomaQ(gfxG4p, 4);
          if (modalMask) vidroSomaBufQ(&dm, gfxG4p, 4);
          for (int gi = 0; gi < 4; gi++) if (P->g4c[gi] >= 0) {
            vidroSomaQ(gfxG4c[gi], 4);
            if (modalMask) vidroSomaBufQ(&dm, gfxG4c[gi], 4);
          }
          if (P->g4q >= 0) {
            vidroSomaQ(gfxG4q, 4); vidroSomaQ(gfxG4d[0], 16);
            if (modalMask) { vidroSomaBufQ(&dm, gfxG4q, 4); vidroSomaBufQ(&dm, gfxG4d[0], 16); }
          }
        }
        if (P->tempo >= 0 || usaAmb) {
          float tq = floorf(nv_tempo_viva * 12.0f), tqModal = floorf(nv_tempo_viva);
          if (tq == 0.0f) tq = 0.0f;
          if (tqModal == 0.0f) tqModal = 0.0f;
          vidroSomaPar(&tq, &tqModal, sizeof tq);
          if (modalMask) vidroSomaBuf(&dm, &tqModal, sizeof tqModal);
        }
        if (usaAmb) {
          float luz[4] = { nv_ambiente_forca, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B };
          vidroSomaQ(luz, 4);
          if (modalMask) vidroSomaBufQ(&dm, luz, 4);
        }
        if (P->reg0 >= 0 || usaAmb) { vidroSomaQ(&nv_ambiente_viva[0][0], 12); if (modalMask) vidroSomaBufQ(&dm, &nv_ambiente_viva[0][0], 12); }
        if (P->grad0 >= 0) { vidroSomaQ(&nv_grad_viva[0][0], 9); if (modalMask) vidroSomaBufQ(&dm, &nv_grad_viva[0][0], 9); }
        if (P->din >= 0) { vidroSomaQ(dinPend, 4); if (modalMask) vidroSomaBufQ(&dm, dinPend, 4); }
        if (P->texB >= 0) {
          vidroSoma(&camTexB, sizeof camTexB);
          vidroSomaQ(&camAlfaB, 1);
          if (P->texAspB >= 0) vidroSomaQ(&camAspB, 1);
          if (modalMask) {
            vidroSomaBuf(&dm, &camTexB, sizeof camTexB);
            vidroSomaBufQ(&dm, &camAlfaB, 1);
            if (P->texAspB >= 0) vidroSomaBufQ(&dm, &camAspB, 1);
          }
        }
        if (modalMask) {
          for (int mi = 0; mi < vidroNModalRegAnt; mi++)
            if ((modalMask >> mi) & 1u) vidroSomaBuf(&vidroModalRegHash[mi], &dm, sizeof dm);
        }
      } else {
        if (comAmbLigado && ambFonte && ambFonte != ambTex) {
          vidroDepAnotar(ambFonte);
          vidroSoma(&ambFonte, sizeof ambFonte);
        }
        vidroSoma(v, sizeof v);
        vidroSoma(e, sizeof e);
        if (recorteAtivo) vidroSoma(recorteBox, sizeof recorteBox);
        if (giroOn) vidroSoma(giroLayout, sizeof giroLayout);
        if (P->jan >= 0) vidroSoma(modo == GFX_TEXTURA ? txUv : gfx_janela_atual, sizeof txUv);
        if (P->veu >= 0) vidroSoma(gfx_veu_card_atual, sizeof gfx_veu_card_atual);
        if (P->heroiVeu >= 0) vidroSoma(gfx_card_heroi_veu_atual, sizeof gfx_card_heroi_veu_atual);
        if (P->tempo >= 0 || usaAmb) {
          // Frost follows the shader at 12 Hz. Behind a modal veil its blur
          // samples this uniform once a second; all other draw inputs keep their keys.
          float tq = floorf(nv_tempo_viva * 12.0f), tqModal = floorf(nv_tempo_viva);
          vidroSomaPar(&tq, &tqModal, sizeof tq);
        }
        if (usaAmb) {
          float luz[] = { nv_ambiente_forca, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B };
          vidroSoma(luz, sizeof luz);
        }
        if (P->reg0 >= 0 || usaAmb) vidroSoma(nv_ambiente_viva, sizeof nv_ambiente_viva);
        if (P->grad0 >= 0) vidroSoma(nv_grad_viva, sizeof nv_grad_viva);
        if (P->din >= 0) vidroSoma(dinPend, sizeof dinPend);
        if (P->texB >= 0) { vidroSoma(&camTexB, sizeof camTexB); vidroSoma(&camAlfaB, sizeof camAlfaB); }
      }
    }
  }
  // So o que cai na TELA (nao num assado, snapshot ou miniatura) e nao o
  // proprio vidro: dois vidros que se cruzam ja vao chapados. Nem a SOMBRA
  // caida de cada vidro, nem o conteudo DENTRO de um vidro ja pintado (rotulo,
  // capsula, icone): com eles os vidros do quadro convergem numa captura so,
  // como no PlxNative (gfx::blur_region_union, um cache de desfoque por quadro;
  // widgets_glass_budget_tests.rs). Sem isso a barra, o perfil, a ilha e o
  // painel recapturavam um a um: 4 capturas, 20 passadas por quadro.
  if (modo != GFX_VIDRO && modo != GFX_SOMBRA && !snapAtivo && !miniAtiva &&
      telaW == telaRealW && telaH == telaRealH && !vidroDentro(r))
    vidroUne(vidroDesde, r.x, r.y, r.x + r.w, r.y + r.h);
}
// Furo para o video (alfa 0): o vidro que o cruza vai chapado — o que esta
// atras dele e o plano de video, que a captura nao ve.
static void vidroFuro(GfxRect r) {
  float *f;
  if (vidroNFuros >= VID_NFUROS) { f = vidroFuros[VID_NFUROS - 1]; f[0] = f[1] = -1e9f; f[2] = f[3] = 1e9f; return; }
  f = vidroFuros[vidroNFuros++];
  f[0] = r.x; f[1] = r.y; f[2] = r.x + r.w; f[3] = r.y + r.h;
}
static void vidroAplicar(Programa *P, GfxRect r);
static Uint32 trocaVetoMs;
static int a5OffArq = -1;

static int a5TokenOff(const char *texto) {
  if (!texto) return 0;
  while (*texto) {
    while (*texto && !((*texto >= 'a' && *texto <= 'z') || (*texto >= 'A' && *texto <= 'Z') ||
                       (*texto >= '0' && *texto <= '9') || *texto == '_' || *texto == '-')) texto++;
    const char *ini = texto;
    while ((*texto >= 'a' && *texto <= 'z') || (*texto >= 'A' && *texto <= 'Z') ||
           (*texto >= '0' && *texto <= '9') || *texto == '_' || *texto == '-') texto++;
    size_t tam = (size_t)(texto - ini);
    if (tam == 2 && (ini[0] == 'a' || ini[0] == 'A') && ini[1] == '5') return 1;
    if (tam == 3 && (ini[0] == 'a' || ini[0] == 'A') &&
        (ini[1] == 'l' || ini[1] == 'L') && (ini[2] == 'l' || ini[2] == 'L')) return 1;
  }
  return 0;
}

static void a5AtualizarArquivo(void) {
  FILE *arq = nv_opt_arquivo();
  int off = 0;
  if (arq) {
    char buf[256];
    while (fgets(buf, sizeof buf, arq)) {
      if (a5TokenOff(buf)) { off = 1; break; }
    }
    fclose(arq);
  }
  a5OffArq = off;
}

static int a5_opt_ativo(void) {
  const char *env = getenv("NUVIO_OPT_OFF");
  if (env && a5TokenOff(env)) return 0;
  if (a5OffArq < 0) a5AtualizarArquivo();
  return a5OffArq == 0;
}

static float vetoCf;
static int furoAtivo;
static GfxRect furoTela;
static int misturaEspecial;

void gfx_novo_quadro(void) {
  gpun_opt_b2_atualizar();
  gfx_quadro_n++;
  b3Ativo = gfxOptB3Ler();
  a5AtualizarArquivo();
  {
    int vn = gpun_fosco_vetado() ? 1 : 0;
    if (ultimoVeto >= 0 && vn != ultimoVeto) {
      trocaVetoMs = SDL_GetTicks();
      vetoEmTransicao = 1;
      vetoParaB = vn;
    }
    ultimoVeto = vn;
    vetoCf = 0.0f;
    if (vetoEmTransicao) {
      Uint32 dt = SDL_GetTicks() - trocaVetoMs;
      if (dt >= 120u) vetoEmTransicao = 0;
      else vetoCf = vetoParaB ? (float)dt / 120.0f : 1.0f - (float)dt / 120.0f;
    }
  }
  if (!vidroColetaConfigAtiva()) {
    // O primeiro quadro com frost de volta recaptura do framebuffer atual;
    // nenhum slot aprendido enquanto ele estava desligado pode ressurgir.
    gfx_vidro_sujar();
    memset(vidroLeCur, 0, sizeof vidroLeCur);
    vidroNRegCur = vidroNModalRegCur = 0;
  }
  cenaVencer();
  gfx_n_text = 0;
  gfx_n_rect = gfx_n_prog = gfx_n_bind = gfx_n_outros = 0;
  gfx_furo_assin = 0;
  gfx_ms_rect = gfx_ms_outros = 0.0;
  gfx_fill = 0.0; gfx_fill_vis = 0.0; gfx_n_cheio = 0; gfx_n_cheio_mistura = 0;
  gfx_fill_gpu_ult = gfx_fill_gpu; gfx_fill_gpu_mist_ult = gfx_fill_gpu_mist;
  gfx_fill_gpu = 0.0; gfx_fill_gpu_mist = 0.0; gfx_n_cheio_gpu = 0;
  memcpy(gfx_fill_modo_ult, gfx_fill_modo, sizeof gfx_fill_modo);
  memset(gfx_fill_modo, 0, sizeof gfx_fill_modo);
  desfGeradosQuadro = 0;
  azulQuadro++;
  if (azulVivo < 0) { const char *e = getenv("NUVIO_OPT_OFF"); azulVivo = !(e && gfxOptContem(e, "vivo")); }
  ambPendente = 0; ambIntacta = 0; foscoBloq = 0;
  furoAtivo = 0; misturaEspecial = 0;
  memset(vidroDesde, 0, sizeof vidroDesde);
  vidroHash = vidroHashModal = vidBackdropScreenHash = 2166136261u; vidroNVidros = 0; vidroNFuros = 0;
  memset(vidroDep, 0, sizeof vidroDep);
  memcpy(vidroLeAnt, vidroLeCur, sizeof vidroLeAnt); memset(vidroLeCur, 0, sizeof vidroLeCur);
  memcpy(vidroRegAnt, vidroRegCur, sizeof vidroRegAnt); vidroNRegAnt = vidroNRegCur; vidroNRegCur = 0;
  memcpy(vidroModalRegAnt, vidroModalRegCur, sizeof vidroModalRegAnt);
  vidroNModalRegAnt = vidroNModalRegCur; vidroNModalRegCur = 0;
  for (int mi = 0; mi < vidroNModalRegAnt; mi++)
    vidroRegModal(vidroModalBoxAnt[mi], vidroModalRegAnt[mi], VID_FOLGA);
  vidroSlot = -1; vidroRecapturou = 0;
  memset(vidroSlotRecap, 0, sizeof vidroSlotRecap);
  memset(vidroRecapBox, 0, sizeof vidroRecapBox);
  for (int mi = 0; mi < VID_NREG; mi++) vidroModalRegHash[mi] = 2166136261u;
  fundoFim = fundoDepois = 0; fundoPasso = -1; retidoQuadro = 0;
  ultimoFundoCanalTex = 0; canalFonteQuadro = 0;
  gfx_vidro_capturas = 0; gfx_vidro_passadas = 0; gfx_vidro_com_fonte = 0; gfx_vidro_chapados = 0; gfx_vidro_area = 0;
  vidModalCapturadoQuadro = 0;
  gfx_modal_blur_capturas = 0; gfx_modal_blur_passadas = 0;
  gfx_vidro_fill = gfx_vidro_copia = 0.0;
  ambFonte = 0; dinPendente = 0; dinAdiado = 0; dinNOp = 0;
  gfx_n_assados = 0;
}
// Relogio dos pontos de GL que NAO sao gfx_rect: recorte, FBO do snapshot e as
// tres passadas do desfoque. Numa GPU de ladrilhos trocar de alvo de render no
// meio do quadro forca descarga do ladrilho — e o suspeito natural para o custo
// de CPU que sobra dentro de app_desenhar depois de descontar gfx_rect e texto.
#define GFX_OUTRO_INI() \
  if (gfxFreqMs == 0.0) gfxFreqMs = 1000.0 / (double)SDL_GetPerformanceFrequency(); \
  Uint64 tO_ = SDL_GetPerformanceCounter()
#define GFX_OUTRO_FIM() do { \
  gfx_ms_outros += (double)(SDL_GetPerformanceCounter() - tO_) * gfxFreqMs; \
  gfx_n_outros++; } while (0)

// A LUZ AMBIENTE PENDENTE (ver a nota de uAmb no cabecalho dos shaders).
//
// main.c pede a luz logo depois do clear, com alfa 1. Em vez de pintar o quad
// de tela cheia na hora, gfx_ambiente ANOTA o pedido; o primeiro gfx_rect do
// quadro decide: se ele proprio e um desenho OPACO DE TELA CHEIA (o destaque
// cheio ou o fundo do detalhe lendo a luz pelo uAmb, ou o fundo da Dinamica),
// a luz por baixo nao apareceria em pixel nenhum e o quad e dispensado; senao
// a luz e pintada ANTES dele, como sempre foi. Quem termina o quadro chama
// gfx_ambiente_descarregar, para um quadro sem desenho nenhum nao ficar sem
// ela. O resultado na tela e o mesmo; o que muda e uma camada cheia a menos.
static float ambPendAlfa;
// ambIntacta = 1: a tela ainda e so o clear + a luz (nada foi pintado por
// cima), condicao para o shader misturar com a luz em vez de com a tela.
// Qualquer desenho derruba; gfx_ambiente levanta.
// ambIntacta = 2: a tela e so o furo de tela cheia do video, (0,0,0,0) em todo
// pixel. Levantado por gfx_furo; um veu chapado por cima vira outro clear.
static void ambPintar(float alfa);
void gfx_ambiente_descarregar(void) {
  int rec;
  float g;
  dinDescarregar();
  if (!ambPendente) return;
  ambPendente = 0;
  // O pedido foi feito sem tesoura (tela cheia): a que estiver ligada agora e
  // do desenho que o disparou, nao do fundo.
  // O mesmo vale para a opacidade de grupo: o pedido foi feito com ela em 1.
  rec = recorteAtivo;
  g = gfx_opacidade_grupo;
  if (rec) { glDisable(GL_SCISSOR_TEST); recorteAtivo = 0; }
  gfx_opacidade_grupo = 1.0f;
  ambPintar(ambPendAlfa);
  gfx_opacidade_grupo = g;
  if (rec) { glEnable(GL_SCISSOR_TEST); recorteAtivo = 1; }
}
// O fundo pendente SO FORA de `furo` (coordenadas de quem chama), que um painel
// opaco pinta em seguida com alfa 1: as mesmas faixas uSub de gfx_sombra_vazada,
// cada uma um pedaco do MESMO quad de tela cheia, entao todo pixel visivel e o
// de ambPintar. Os Ajustes sem vidro (a C9 do dono) pintavam o Frost inteiro
// embaixo da ilha de 0,82 tela. Sem como recortar, descarrega inteiro.
static int ambCmpF(const void *a, const void *b) {
  float x = *(const float *)a, y = *(const float *)b;
  return x < y ? -1 : x > y;
}
void gfx_ambiente_descarregar_fora(const GfxRect *furos, int n) {
  float fx[4][4], ys[10], sub[4];
  int rec, i, k, ny = 0;
  float g;
  dinDescarregar();
  if (!ambPendente) return;
  if (n > 4 || giroOn || ambPendAlfa < 0.999f || progs[GFX_SNAP].sub < 0) { gfx_ambiente_descarregar(); return; }
  for (i = 0; i < n; i++) {   // em fracao da tela, como o uSub
    GfxRect f = furos[i];
    GFX_TR_RECT(f.x, f.y, f.w, f.h);
    if (escAtiva != 1.0f) { f.x *= escAtiva; f.y *= escAtiva; f.w *= escAtiva; f.h *= escAtiva; }
    fx[i][0] = fmaxf(f.x / NV_TELA_W, 0.0f); fx[i][2] = fminf((f.x + f.w) / NV_TELA_W, 1.0f);
    fx[i][1] = fmaxf(f.y / NV_TELA_H, 0.0f); fx[i][3] = fminf((f.y + f.h) / NV_TELA_H, 1.0f);
    if (fx[i][2] <= fx[i][0] || fx[i][3] <= fx[i][1]) fx[i][0] = fx[i][2] = fx[i][1] = fx[i][3] = 0.0f;
  }
  ambPendente = 0;
  rec = recorteAtivo;
  g = gfx_opacidade_grupo;
  if (rec) { glDisable(GL_SCISSOR_TEST); recorteAtivo = 0; }
  gfx_opacidade_grupo = 1.0f;
  memcpy(sub, subAtual, sizeof sub);
  ys[ny++] = 0.0f; ys[ny++] = 1.0f;
  for (i = 0; i < n; i++) { ys[ny++] = fx[i][1]; ys[ny++] = fx[i][3]; }
  qsort(ys, (size_t)ny, sizeof ys[0], ambCmpF);
  // Faixas horizontais entre as bordas dos furos; em cada uma, os vaos entre
  // os furos que a atravessam viram pedacos do quad (poucos furos: varredura).
  for (k = 0; k + 1 < ny; k++) {
    float y0 = ys[k], y1 = ys[k + 1], x = 0.0f;
    if (y1 - y0 <= 0.0f) continue;
    for (;;) {
      float prox = 1.0f, fim = x;
      for (i = 0; i < n; i++)
        if (fx[i][1] <= y0 && fx[i][3] >= y1 && fx[i][2] > x) {
          if (fx[i][0] <= x) { if (fx[i][2] > fim) fim = fx[i][2]; }
          else if (fx[i][0] < prox) prox = fx[i][0];
        }
      if (fim > x) { x = fim; continue; }   // dentro de um furo: pula
      subAtual[0] = x; subAtual[1] = y0; subAtual[2] = prox; subAtual[3] = y1;
      if (prox > x) ambPintar(1.0f);
      if (prox >= 1.0f) break;
      x = prox;
    }
  }
  memcpy(subAtual, sub, sizeof sub);
  gfx_opacidade_grupo = g;
  if (rec) { glEnable(GL_SCISSOR_TEST); recorteAtivo = 1; }
}
// O pendente pintado JA com um veu de cor (cr, cg, cb) a `va` por cima, numa
// passada opaca: o GFX_SNAP faz mix(textura, cor, uFoco), que e o pixel do
// veu misturado sobre ele. Ver o veu de tela cheia em gfx_rect.
static void ambPintarVeu(float cr, float cg, float cb, float va);



static int optA4Contem(const char *s, const char *chave) {
  if (!s || !*s) return 0;
  size_t klen = strlen(chave);
  while (*s) {
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r' || *s == ',' || *s == ';') s++;
    if (!*s) break;
    const char *ini = s;
    while (*s && *s != ' ' && *s != '\t' && *s != '\n' && *s != '\r' && *s != ',' && *s != ';') s++;
    size_t len = (size_t)(s - ini);
    if (len == klen || len == 3) {
      int igualK = len == klen, igualAll = len == 3;
      for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)ini[i];
        if (ch >= 'A' && ch <= 'Z') ch = (unsigned char)(ch + ('a' - 'A'));
        if (igualK && ch != (unsigned char)chave[i]) igualK = 0;
        if (igualAll && ch != (unsigned char)"all"[i]) igualAll = 0;
      }
      if (igualK || igualAll) return 1;
    }
  }
  return 0;
}

int gfx_opt_a4_ativo(void) {
  static unsigned arqQuadro = ~0u;
  static int arqDesliga = 0;
  if (optA4Contem(getenv("NUVIO_OPT_OFF"), "a4")) return 0;
  if (arqQuadro != gfx_quadro_n) {
    arqQuadro = gfx_quadro_n;
    arqDesliga = 0;
    FILE *arq = nv_opt_arquivo();
    if (arq) {
      char buf[256];
      size_t lido = fread(buf, 1, sizeof buf - 1, arq);
      buf[lido] = '\0';
      fclose(arq);
      arqDesliga = optA4Contem(buf, "a4");
    }
  }
  return !arqDesliga;
}

void gfx_furo_definir(const GfxRect *furo) {
  if (!furo || furo->w <= 0.0f || furo->h <= 0.0f || !gfx_opt_a4_ativo()) {
    furoAtivo = 0;
    return;
  }
  furoTela = *furo;
  furoAtivo = 1;
}

void gfx_furo_limpar(void) {
  furoAtivo = 0;
}

int gfx_cortar_invisiveis;
// A TABELA DA SOMBRA: S(u)*S(v), com S = 0,5 * (1 + erf), de -NV_SOMBRA_R a
// +NV_SOMBRA_R sigmas*raiz(2). Num retangulo com 6 sigmas ou mais em cada eixo o
// lado de longe ja vale 1, entao o produto das quatro erf do shader e UMA leitura.
#define SOMBRA_TAB 64
static int sombraTabela(void) {
  static unsigned char px[SOMBRA_TAB * SOMBRA_TAB];
  float s[SOMBRA_TAB];
  GLint alin = 4;
  if (sombraTab) return 1;
  for (int i = 0; i < SOMBRA_TAB; i++)
    s[i] = 0.5f * (1.0f + erff((((float)i + 0.5f) / SOMBRA_TAB * 2.0f - 1.0f) * 2.9f));
  for (int y = 0; y < SOMBRA_TAB; y++)
    for (int x = 0; x < SOMBRA_TAB; x++) px[y * SOMBRA_TAB + x] = (unsigned char)(s[x] * s[y] * 255.0f + 0.5f);
  glGenTextures(1, &sombraTab);
  if (!sombraTab) return 0;
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, sombraTab);
  glGetIntegerv(GL_UNPACK_ALIGNMENT, &alin);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, SOMBRA_TAB, SOMBRA_TAB, 0, GL_ALPHA, GL_UNSIGNED_BYTE, px);
  glPixelStorei(GL_UNPACK_ALIGNMENT, alin);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_2D, 0); texAtual = 0;
  return 1;
}
// O DEGRADE DO FUNDO JA CONTADO. Uma cor so de cima a baixo mais o pontilhado: a
// GPU refazia a conta em dois milhoes de pontos por quadro (5,0 ms dos 18,4 da
// fileira da Home parada na TCL, 23/12). A tabela tem a altura da tela e 64
// colunas do MESMO ruido do shader (que ali se repete a cada 64 pontos). O ruido
// e contado uma vez; a cor, so quando muda.
static GLuint fundoTabela(const float *cor, float queda) {
  float amp = ajustes_suavizar_degrades();
  float k[7] = { cor[0], cor[1], cor[2], queda, amp, (float)efeitosLeves, (float)telaH };
  GLint alin = 4;
  if (snapAtivo || miniAtiva || assandoAmb || telaH < 2 || telaH != telaRealH) return 0;
  if (fundoTab.tex[fundoTab.lado] && !memcmp(k, fundoTab.chave, sizeof k)) return fundoTab.tex[fundoTab.lado];
  if (fundoTab.h != telaH) {
    free(fundoTab.px); free(fundoTab.ruido);
    fundoTab.px = malloc((size_t)telaH * FUNDO_TAB_W * 3);
    fundoTab.ruido = malloc((size_t)telaH * FUNDO_TAB_W * sizeof(short));
    fundoTab.h = fundoTab.px && fundoTab.ruido ? telaH : 0;
    if (!fundoTab.h) return 0;
    fundoTab.chave[6] = 0.0f;
  }
  if (memcmp(k + 4, fundoTab.chave + 4, 3 * sizeof *k)) {
    for (int y = 0; y < telaH; y++)
      for (int x = 0; x < FUNDO_TAB_W; x++) {
        int gy = telaH - 1 - y;   // gl_FragCoord conta de baixo
        float px = (float)(x & 1), py = (float)(gy & 1), n = 0.5f * px + 0.75f * py - px * py + 0.125f;
        if (!efeitosLeves) {
          float f = ((float)x + 0.5f) * 0.06711056f + ((float)gy + 0.5f) * 0.00583715f;
          f = 52.9829189f * (f - floorf(f));
          n = f - floorf(f);
        }
        fundoTab.ruido[y * FUNDO_TAB_W + x] = (short)lrintf((n - 0.5f) * amp * 256.0f);
      }
  }
  for (int y = 0; y < telaH; y++) {
    float t = ((float)y + 0.5f) / (float)telaH, m = 1.0f + (queda - 1.0f) * t * t * (3.0f - 2.0f * t);
    const short *n = fundoTab.ruido + y * FUNDO_TAB_W;
    unsigned char *p = fundoTab.px + (size_t)y * FUNDO_TAB_W * 3;
    int b[3];
    for (int c = 0; c < 3; c++) b[c] = (int)(cor[c] * m * 65280.0f + 128.5f);
    for (int x = 0; x < FUNDO_TAB_W; x++)
      for (int c = 0; c < 3; c++) {
        int v = b[c] + n[x];
        p[x * 3 + c] = (unsigned char)(v < 0 ? 0 : v > 65535 ? 255 : v >> 8);
      }
  }
  fundoTab.lado = (fundoTab.lado + 1) % 3;   // a GPU ainda pode estar lendo a anterior
  glActiveTexture(GL_TEXTURE0);
  if (!fundoTab.tex[fundoTab.lado]) glGenTextures(1, &fundoTab.tex[fundoTab.lado]);
  texAtual = fundoTab.tex[fundoTab.lado];
  glBindTexture(GL_TEXTURE_2D, texAtual);
  glGetIntegerv(GL_UNPACK_ALIGNMENT, &alin);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, FUNDO_TAB_W, telaH, 0, GL_RGB, GL_UNSIGNED_BYTE, fundoTab.px);
  glPixelStorei(GL_UNPACK_ALIGNMENT, alin);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  memcpy(fundoTab.chave, k, sizeof k);
  return texAtual;
}
static int vidroDentroDoFuro(const float tela[4]);
// O VEU PRETO SOBRE O VIDEO JA CONTADO. Os controles do player poem dois degrades pretos
// por cima do video, 0,77 tela por quadro, e a GPU refazia rampa e pontilhado em cada
// ponto. O pontilhado se repete a cada 4 colunas e a rampa so muda por linha: a tabela
// guarda 4 x altura alfas, os mesmos do PV_GRAD. So sobre o furo do video, onde o fundo
// e (0,0,0,0) e a cor preta nao tem o que pontilhar. Usa a rampa que rampaReta deixou.
static GLuint veuTabela(GfxRect r, float alfa) {
  const float ey = (float)telaH / NV_TELA_H, h = r.h * ey, y = r.y * ey, amp = ajustes_suavizar_degrades();
  const float tela[4] = { r.x, r.y, r.x + r.w, r.y + r.h };
  const int nh = (int)lrintf(h), ny = (int)lrintf(y);
  unsigned char px[4 * VEU_TAB_H];
  float k[13], ruido[4][4];
  GLint alin = 4;
  if (snapAtivo || miniAtiva || assandoAmb || giroOn || telaH != telaRealH || nh < 2 || nh > VEU_TAB_H ||
      fabsf(h - (float)nh) > 0.001f || fabsf(y - (float)ny) > 0.001f || !vidroDentroDoFuro(tela)) return 0;
  memcpy(k, gfxRampa[0], 4 * sizeof *k); memcpy(k + 4, gfxRampa[1], 3 * sizeof *k); memcpy(k + 7, gfxRampa[2], 3 * sizeof *k);
  k[10] = alfa; k[11] = amp + (efeitosLeves ? 100.0f : 0.0f); k[12] = (float)(nh + ((telaH - ny) & 3) * 2048);
  for (int i = 0; i < VEU_TAB_N; i++)
    if (veuTab.tex[i] && !memcmp(k, veuTab.chave[i], sizeof k)) {
      gfxRampa[0][0] = (float)nh / VEU_TAB_H;
      return veuTab.tex[i];
    }
  for (int gy = 0; gy < 4; gy++)
    for (int x = 0; x < 4; x++) {
      const float ax = (float)(x & 1), ay = (float)(gy & 1), bx = (float)(x >> 1), by = (float)(gy >> 1);
      float n;
      if (efeitosLeves) n = 0.5f * ax + 0.75f * ay - ax * ay + 0.125f;   // nv_ruido_leve
      else {                                                              // nv_ruido_bayer
        const float mx = 0.5f * ax + (0.75f - ax) * ay, my = 0.5f * bx + (0.75f - bx) * by;
        n = mx + my * 0.25f + 0.03125f;
      }
      ruido[gy][x] = 2.0f * (n - 0.5f) * amp;
    }
  for (int l = 0; l < nh; l++) {
    const float t = ((float)l + 0.5f) / (float)nh, *n = ruido[(telaH - 1 - ny - l) & 3];   // gl_FragCoord conta de baixo
    float a = k[3];
    for (int i = 0; i < 3; i++) a += anim_clamp((t - k[i]) * k[4 + i], 0.0f, 1.0f) * k[7 + i];
    a *= alfa;
    for (int x = 0; x < 4; x++)
      px[l * 4 + x] = a <= 0.0005f ? 0 : (unsigned char)(anim_clamp(a * 255.0f + (a < 1.0f ? n[x] : 0.0f), 0.0f, 255.0f) + 0.5f);
  }
  veuTab.lado = (veuTab.lado + 1) % VEU_TAB_N;   // a GPU ainda pode estar lendo as anteriores
  glActiveTexture(GL_TEXTURE0);
  int nova = !veuTab.tex[veuTab.lado];
  if (nova) glGenTextures(1, &veuTab.tex[veuTab.lado]);
  texAtual = veuTab.tex[veuTab.lado];
  if (!texAtual) return 0;
  glBindTexture(GL_TEXTURE_2D, texAtual);
  glGetIntegerv(GL_UNPACK_ALIGNMENT, &alin);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  if (nova) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 4, VEU_TAB_H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);   // 4 x 1024: potencia de dois
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  }
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 4, nh, GL_ALPHA, GL_UNSIGNED_BYTE, px);
  glPixelStorei(GL_UNPACK_ALIGNMENT, alin);
  memcpy(veuTab.chave[veuTab.lado], k, sizeof k);
  gfxRampa[0][0] = (float)nh / VEU_TAB_H;
  return texAtual;
}
static void varMontar(int v) {
  if (progsVar[v].prog || varFalhou[v]) return;
  if ((v == PV_SOMBRA && !sombraTabela()) || !progMontarDef(&progsVar[v], PV[v].modo, 0, PV[v].defs))
    varFalhou[v] = 1;
  progAtual = -1;
}
int gfx_veu_tabelas(void) { return veuTab.usos; }   // desenhos que sairam da tabela
int gfx_programas_enxutos(void) {   // quantos estao prontos
  int n = 0;
  for (int v = 0; v < PV_N; v++) n += progsVar[v].prog != 0;
  return n;
}
// O programa enxuto deste desenho, ou -1. Nunca liga um programa aqui: quem monta
// e gfx_aquecer, com a tela parada; ate la vale o corpo inteiro, que da o mesmo pixel.
// O cover do destaque (ancora vertical `anc`) como deslocamento e escala do uv.
static void vitrineCover(float *o, float razao, float asp, float anc) {
  float ra = razao / fmaxf(asp, 0.01f);
  o[0] = o[1] = 0.0f; o[2] = o[3] = 1.0f;
  if (asp > 0.0f && ra > 1.0f) { o[1] = anc * (1.0f - 1.0f / ra); o[3] = 1.0f / ra; }
  else if (asp > 0.0f) { o[0] = 0.5f - 0.5f * ra; o[2] = ra; }
}
// As paradas de gfxG4c/gfxG4p como tres rampas que somam: 0 = tintas diferentes ou
// um degrau curto demais para a soma dar o mesmo que o trecho a trecho do corpo.
static int rampaReta(float eixo) {
  for (int i = 0; i < 3; i++) {
    float d = gfxG4p[i + 1] - gfxG4p[i];
    if (memcmp(gfxG4c[i + 1], gfxG4c[0], 3 * sizeof(float)) || !(d >= 0.0001f)) return 0;
    gfxRampa[0][i] = gfxG4p[i]; gfxRampa[1][i] = 1.0f / d;
    gfxRampa[2][i] = gfxG4c[i + 1][3] - gfxG4c[i][3];
    gfxRampa[3][i] = gfxG4c[0][i];
  }
  gfxRampa[0][3] = gfxG4c[0][3]; gfxRampa[1][3] = eixo;
  return 1;
}
// As paradas de gfxG4p como rampas para PV_CANTO e PV_RADIAL (`n` trechos). Degrau curto
// demais fica com o corpo inteiro, como em rampaReta.
static int rampaCores(int n, float eixo) {
  for (int i = 0; i < n; i++) {
    float d = gfxG4p[i + 1] - gfxG4p[i];
    if (!(d >= 0.0001f)) return 0;
    gfxRampa[0][i] = gfxG4p[i]; gfxRampa[1][i] = 1.0f / d;
  }
  gfxRampa[1][3] = eixo;
  return 1;
}
static int varEscolher(GfxModo modo, GfxRect r, float raio, float foco, float parx, float pary, const float *cor, float ca, GLuint *tex) {
  float razao = r.h > 0.0f ? r.w / r.h : 1.0f;
  int v = -1;
  if (modo == GFX_FUNDO_DIN) {
    if (parx <= 0.0f && ca * gfx_opacidade_grupo >= 0.999f) {
      GLuint t;
      v = PV_FUNDO;
      if (progsVar[PV_FUNDO_TAB].prog && !((gfx_var_desligadas >> PV_FUNDO_TAB) & 1u) &&
          r.x <= 0.0f && r.y == 0.0f && r.x + r.w >= NV_TELA_W && r.h == NV_TELA_H) {
        if (!tex) return PV_FUNDO_TAB;   // luzDinEscolher so pergunta: sem refazer a tabela
        if ((t = fundoTabela(cor, foco))) {
          *tex = t;
          return PV_FUNDO_TAB;
        }
      }
    }
  } else if (modo == GFX_VITRINE_DIN) {
    if (raio <= 0.0f && (gfx_desliza_atual == 0.0f || vitrineLado)) {
      vitrineCover(gfxG4p, razao, gfx_tex_aspect_atual, parx);
      gfxG4p[0] -= gfx_desliza_atual * gfxG4p[2];   // so a arte anda; o veu e o dissolve ficam
      v = PV_VITRINE_DIN;
      if (vitrineDuas) { vitrineCover(gfxG4c[0], razao, camAspB, parx); v = PV_VITRINE_DUAS; }
    }
  } else if (modo == GFX_VEU_CSS) {
    if (foco == 1.0f) v = PV_VEU_CSS;
  } else if (modo == GFX_FUNDO_VEU) {
    if (foco == 1.0f) v = PV_FUNDO_VEU;
  } else if (modo == GFX_COPIA) {
    if (cenaModo == 3) v = PV_COPIA;
  } else if (!blendLigado || misturaEspecial) return -1;   // sem `discard`, a mistura e que apaga o canto
  else if (modo == GFX_CARD) {
    static const float zero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    const float *u = gfx_veu_na_arte ? zero : gfx_veu_card_atual;
    float asp = gfx_tex_aspect_atual, ra = razao / (asp > 0.01f ? asp : 0.01f);
    int contem = gfx_card_forcar_cover_atual < 0.5f && asp > 0.05f && (ra < 0.80f || ra > 1.25f);
    if (!contem && gfx_card_veu_tela_atual <= 0.5f && u[0] >= 0.0f) {
      if (foco > 0.004f) v = PV_CARD_FOCO;
      else v = u[1] > 0.0f || u[3] > 0.0f ? PV_CARD_VEU : PV_CARD;
    }
  } else if (modo == GFX_MINI) {
    if (folhaPedida) v = PV_FOLHA;
  } else if (modo == GFX_SOMBRA_CX) {
    if (gfxG4c[0][1] <= 0.0f && gfxG4p[2] * razao >= 6.0f * gfxG4c[0][0] && gfxG4p[3] >= 6.0f * gfxG4c[0][0]) v = PV_SOMBRA;
  } else if (modo == GFX_GRAD4) {
    if (raio <= 0.0f && pary <= 0.5f && b3Ativo > 0 && rampaReta(parx)) {
      GLuint t;
      v = efeitosLeves ? PV_GRAD_LEVE : PV_GRAD;
      if (tex && parx <= 0.5f && progsVar[PV_GRAD_TAB].prog && !((gfx_var_desligadas >> PV_GRAD_TAB) & 1u) &&
          gfxG4c[0][0] + gfxG4c[0][1] + gfxG4c[0][2] <= 0.0f && (t = veuTabela(r, ca * gfx_opacidade_grupo))) {
        *tex = t; veuTab.usos++;
        return PV_GRAD_TAB;
      }
    }
    else if (pary > 0.5f && raio <= 0.0f && b3Ativo > 0 && rampaCores(2, 0.0f)) {
      gfxRampa[2][0] = gfxG4c[3][0]; gfxRampa[2][1] = gfxG4c[3][1];
      gfxRampa[2][2] = 1.0f / gfxG4c[3][2]; gfxRampa[2][3] = 1.0f / gfxG4c[3][3];
      v = efeitosLeves ? PV_RADIAL_LEVE : PV_RADIAL;
    } else if (pary <= 0.5f && b3Ativo > 0 && rampaCores(3, parx)) v = efeitosLeves ? PV_CANTO_LEVE : PV_CANTO;
  } else if (modo == GFX_BRILHO) {
    if (parx <= 0.5f) v = PV_BRILHO;
  } else if (modo == GFX_JANELA) {
    if (janelaVeusPedido) v = PV_JANELA_VEUS;
  } else if (modo == GFX_ARTE_M6) {
    if (arteVeuPedido) v = PV_ARTE_VEU;
    else if (parx <= 0.5f && foco <= 0.0f) v = PV_ARTE;
  }
  if (v < 0 || !progsVar[v].prog || (gfx_var_desligadas >> v) & 1u) return -1;
  if (v == PV_SOMBRA) *tex = sombraTab;
  return v;
}

// O FUNDO E A ARTE NUMA PASSADA, COM O PONTILHADO QUE O FUNDO TERIA SOZINHO. O
// GFX_LUZ_DIN pontilha sempre como PV_FUNDO; quando o fundo sairia pelo corpo inteiro
// (azul) ou pela tabela, o grao trocava ao entrar e sair da fusao e a diferenca passava
// de 2 niveis em 40 de 120 comparacoes na TCL G08 (30/12/2026). Mesmo numero de passadas.
enum { LUZ_ORIGINAL, LUZ_GERAL, LUZ_TABELA };
// NUVIO_OPT_OFF=fusaosel volta ao GFX_LUZ_DIN de antes. No Android, ao vivo:
//   adb shell setprop debug.nuvio.optoff fusaosel
#if NV_LAB_FUSAO_CUSTO
static int fusaoCustoAntiga;   // gfx_fusao_custo.inc
#endif
static int luzDinSeletiva(void) {
#if NV_LAB_FUSAO_CUSTO
  if (fusaoCustoAntiga) return 0;
#endif
  static int env = -1;
  if (env < 0) { const char *e = getenv("NUVIO_OPT_OFF"); env = !(e && gfxOptContem(e, "fusaosel")); }
#ifdef NV_ANDROID
  { char pv[PROP_VALUE_MAX] = "";
    if (env && __system_property_get("debug.nuvio.optoff", pv) > 0 && gfxOptContem(pv, "fusaosel")) return 0; }
#endif
  return env;
}
static int luzDinMontarAnalitica(void) {
  if (luzDinAnalitica.prog || luzDinAnaliticaFalhou) return luzDinAnalitica.prog != 0;
  luzDinAnaliticaFalhou = 1;
#ifdef GL_ES_VERSION_2_0
  // A tabela arredonda em 1/65280 de nivel: so com precisao alta de verdade.
  GLint alcance[2] = {0, 0}, bits = 0;
  glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, alcance, &bits);
  if (bits < 23 || alcance[1] < 16) return 0;
#endif
  if (progMontarEm(&luzDinAnalitica, GFX_LUZ_DIN, 0)) luzDinAnaliticaFalhou = 0;
  progAtual = -1;
  return !luzDinAnaliticaFalhou;
}
// O programa arredonda o fundo em 8 bits, como o alvo faria entre as duas passadas.
// O mesmo alvo dispensa nova consulta.
static int luzDinAlvo8(void) {
  GLint fbo = -1, r = 0, g = 0, b = 0;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
  if (fbo >= 0 && fbo == luzDinFbo) return 1;
  glGetIntegerv(GL_RED_BITS, &r); glGetIntegerv(GL_GREEN_BITS, &g); glGetIntegerv(GL_BLUE_BITS, &b);
  luzDinFbo = r == 8 && g == 8 && b == 8 ? fbo : -1;
  return luzDinFbo >= 0;
}
// Qual pontilhado o fundo pendente teria em dinPintar. Na duvida, a fusao de antes:
// nunca uma passada a mais.
static int luzDinEscolher(void) {
  const GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  float g = gfx_opacidade_grupo;
  int via;
  if (veuLuz.pend == 1 || !luzDinSeletiva() || !luzDinAlvo8()) return LUZ_ORIGINAL;
  gfx_opacidade_grupo = 1.0f;   // como dinPintar
  via = varEscolher(GFX_FUNDO_DIN, tela, 0, dinPend[3], 0, 0, dinPend, 1, NULL);
  gfx_opacidade_grupo = g;
  // Com o antigo pronto, o novo espera a tela parada (gfx_aquecer): nada de link na entrada do destaque.
  if (via == PV_FUNDO || (!luzDinAnalitica.prog && progs[GFX_LUZ_DIN].prog) || !luzDinMontarAnalitica()) return LUZ_ORIGINAL;
  return via == PV_FUNDO_TAB ? LUZ_TABELA : LUZ_GERAL;
}

// O MIOLO DO CARTAO SEM MISTURA. A arte opaca so precisa misturar na borda; com a
// mistura ligada no cartao inteiro a GPU le a tela e sombreia tambem o fundo que ele
// esconde. O mesmo retangulo sai em cinco pedacos uSub (como gfx_cor_painel): o
// miolo opaco e sem SDF, e a moldura (raio + 1 px) como antes. As arestas comuns
// sao a mesma conta, entao nao ha fresta nem pixel pintado duas vezes.
#define VAR_MIOLO PV_N   // bit em gfx_var_desligadas
static int varMiolo(GfxRect r, float raio, float ca) {
  return !((gfx_var_desligadas >> VAR_MIOLO) & 1u) && raio > 0.0f && raio < 0.4f && !giroOn &&
         ca * gfx_opacidade_grupo >= 0.999f && r.w * r.h >= 0.015f * NV_TELA_W * NV_TELA_H && r.w > 64.0f &&
         subAtual[0] == 0.0f && subAtual[1] == 0.0f && subAtual[2] == 1.0f && subAtual[3] == 1.0f;
}
static void desenharMiolo(Programa *P, GfxRect r, float raio) {
  float px = NV_TELA_H / (float)(telaH > 0 ? telaH : 1);   // 1 px do alvo em px do layout
  float x = 2.0f * px / r.w, y = raio + px / r.h;
  const float moldura[4][4] = {
    { 0, 0, 1, y }, { 0, 1.0f - y, 1, 1 }, { 0, y, x, 1.0f - y }, { 1.0f - x, y, 1, 1.0f - y } };
  for (int i = 0; i < 4; i++) {
    glUniform4fv(P->sub, 1, moldura[i]);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }
  glUniform4f(P->sub, x, y, 1.0f - x, 1.0f - y);
  glUniform1f(P->raio, 0.0f);
  glDisable(GL_BLEND);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  glEnable(GL_BLEND);
  glUniform4f(P->sub, 0.0f, 0.0f, 1.0f, 1.0f);   // o que P->subAtual ja diz
}

void gfx_rect_furos(GfxRect r, GLuint tex, GfxModo modo, float foco,
                    float parx, float pary, float raio, float cr, float cg,
                    float cb, float ca, const GfxRect *furos, int n) {
  float saved[4], y = r.y;
  GfxRect t = r;   // as gfx_rect will draw it: group transform, then text scale
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  memcpy(saved, subAtual, sizeof saved);
  while (y < r.y + r.h) {
    float end = r.y + r.h, x = r.x;
    for (int i = 0; i < n; i++) {
      if (furos[i].y > y) end = fminf(end, furos[i].y);
      if (furos[i].y + furos[i].h > y) end = fminf(end, furos[i].y + furos[i].h);
    }
    while (x < r.x + r.w) {
      float next = r.x + r.w, skip = x;
      for (int i = 0; i < n; i++) if (furos[i].y <= y && furos[i].y + furos[i].h >= end) {
        if (furos[i].x <= x) skip = fmaxf(skip, furos[i].x + furos[i].w);
        else next = fminf(next, furos[i].x);
      }
      if (skip > x) { x = skip; continue; }
      subAtual[0] = (x-r.x)/r.w; subAtual[1] = (y-r.y)/r.h;
      subAtual[2] = (next-r.x)/r.w; subAtual[3] = (end-r.y)/r.h;
      if (fillGpuArea(t, subAtual) > 0.0)
        gfx_rect(r, tex, modo, foco, parx, pary, raio, cr, cg, cb, ca);
      x = next;
    }
    y = end;
  }
  memcpy(subAtual, saved, sizeof saved);
}

// ARTWORK DRAW PROBE (arte_medida.h, NV_ART_DRAW_MEASURE=1): decoded cache
// size against the physical px of this draw on the screen target. Off-screen
// passes (snapshot, mini, ambient: telaW != screen; borrao/desfocado
// scratch passes: ARTE_FORA scope), rotation, text and
// the Texture-mode title surface are skipped; non-cache textures fail lookup.
// gfx_rect_furos strips (subAtual != 0,0,1,1) are skipped in arte_medida.c.
// Called after every early return of gfx_rect, with the uAspect it sends.
static void arteMedir(GfxRect r, GLuint tex, GfxModo modo) {
  char l[320];
  if (arte_medida_ligada < 0 && !arte_medida_resolver()) return;
  if (modo == GFX_TEXTO || modo == GFX_TEXTURA || snapAtivo || miniAtiva || giroOn ||
      telaW != telaRealW || telaH != telaRealH) return;
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  if (arte_medida_amostra(tex, (int)modo, gfx_tex_aspect_atual,
                          modo == GFX_CARD && gfx_card_forcar_cover_atual < 0.5f,
                          r.h > 0 ? r.w / r.h : 1.0f, subAtual,
                          r.x * ex, (NV_TELA_H - (r.y + r.h)) * ey, (r.x + r.w) * ex, (NV_TELA_H - r.y) * ey,
                          recorteAtivo ? (const int *)recorteBox : NULL, telaW, telaH,
                          escAtiva * (gfxTr.on ? gfxTr.s : 1.0f), ex, tex_dims_gl, l, sizeof l))
    fputs(l, stdout);
}
static void focoTela(GfxRect *r) {
  GFX_TR_RECT(r->x, r->y, r->w, r->h);
  if (escAtiva != 1.0f) { r->x *= escAtiva; r->y *= escAtiva; r->w *= escAtiva; r->h *= escAtiva; }
}
int gfx_foco_dentro(GfxRect r) {
  float cx, cy;
  if (!focoArea.on || gfx_sobre_claro || focoPintando) return 0;
  focoTela(&r); cx = r.x + r.w * 0.5f; cy = r.y + r.h * 0.5f;
  if (r.w > focoArea.w + 8.0f || r.h > focoArea.h + 8.0f) return 0;
  return cx > focoArea.x && cx < focoArea.x + focoArea.w && cy > focoArea.y && cy < focoArea.y + focoArea.h ? focoArea.on : 0;
}
static void focoPapelPintar(GfxRect r, float raio, float F, float a, int claro) {
  float k = F * a;
  if (k <= 0.004f) return;
  if (claro) {
    static const float pos[2] = { 0.0f, 1.0f };
    float raioPx = raio * r.h;
    if (raioPx > r.h * 0.5f) raioPx = r.h * 0.5f;
    unsigned c[2] = {
      (NV_C_QR_PAPER & ~255u) | (unsigned)(k * 255.0f + 0.5f),
      (NV_C_PN_FOCO_PE & ~255u) | (unsigned)(k * 255.0f + 0.5f)
    };
    if (!gfx_foco_sem_sombra && !efeitosMinimos) {
      gfx_sombra_caixa(r, raioPx, 0, 12, 30, (NV_C_PN_SOMBRA_LARGA & ~255u) | (unsigned)(GFX_TOK_A(NV_C_PN_SOMBRA_LARGA) * k * 255.0f + 0.5f));
      gfx_sombra_caixa(r, raioPx, 0, 2, 6, (NV_C_PN_SOMBRA_JUSTA & ~255u) | (unsigned)(GFX_TOK_A(NV_C_PN_SOMBRA_JUSTA) * k * 255.0f + 0.5f));
    }
    gfx_degrade(r, raioPx, 0, 2, pos, c);
  } else {
    gfx_cor((GfxRect){ r.x - 4.0f * F, r.y - 4.0f * F, r.w + 8.0f * F, r.h + 8.0f * F }, raio, 1, 1, 1, 0.17f * k);
  }
}
void gfx_foco_pintar(GfxRect r, float raio, float f, float a) {
  float F = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f, k = F * a;
  if (k <= 0.004f || !ajustes_player_foco) return;
  focoArea.on = 0; focoPintando++;
  focoPapelPintar(r, raio, F, a, ajustes_player_foco == 1);
  focoPintando--;
  if (k > 0.5f) { focoTela(&r); focoArea.x = r.x; focoArea.y = r.y; focoArea.w = r.w; focoArea.h = r.h; focoArea.on = ajustes_player_foco; }
}
// Antes de cada desenho. 1 = nao desenhar (o contorno do foco).
static int focoAntes(GfxRect r, GfxModo modo, float *cr, float *cg, float *cb, float *ca) {
  int d;
  if (!focoArea.on || focoPintando || gfx_sobre_claro) return 0;
  focoTela(&r);
  if (r.x <= focoArea.x + 1.0f && r.y <= focoArea.y + 1.0f && r.x + r.w >= focoArea.x + focoArea.w - 1.0f && r.y + r.h >= focoArea.y + focoArea.h - 1.0f) {
    if (modo == GFX_ANEL && r.w < focoArea.w + 40.0f && r.h < focoArea.h + 40.0f) return 1;
    // Uma camada nova por cima (folha, menu, veu): o que vier agora ja nao e da linha.
    if ((r.w > focoArea.w + 12.0f || r.h > focoArea.h + 12.0f) && *ca * gfx_opacidade_grupo > 0.25f && modo != GFX_ANEL && modo != GFX_TEXTO) focoArea.on = 0;
    return 0;
  }
  if (modo != GFX_COR && modo != GFX_MARCA && modo != GFX_ANEL) return 0;
  { float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    if (cx < focoArea.x || cx > focoArea.x + focoArea.w || cy < focoArea.y || cy > focoArea.y + focoArea.h) return 0; }
  d = gfx_sobre_claro; gfx_sobre_claro = focoArea.on;
  gfx_tinta_sobre_claro(modo == GFX_COR, cr, cg, cb, ca);
  gfx_sobre_claro = d;
  return 0;
}
#include "ruidoazul.h"
static void azulLigar(int fase) {
  glActiveTexture(GL_TEXTURE4);
  if (!azulTex[fase]) {
    static const float FASES[4] = { 0.0f, 0.5f, 0.25f, 0.75f };
    static unsigned char px[64 * 64 * 4];
    for (int i = 0; i < 4096; i++) {   // um deslocamento por canal: independentes
      int x = i & 63, y = i >> 6;
      const int de[3] = { i, ((y + 23) & 63) * 64 + ((x + 41) & 63), ((y + 46) & 63) * 64 + ((x + 18) & 63) };
      for (int c = 0; c < 3; c++) {
        float u = ((float)NV_RUIDO_AZUL[de[c]] + 0.5f) / 256.0f + FASES[fase], t;
        u = (u - floorf(u)) * 2.0f - 1.0f;
        t = 1.0f - sqrtf(1.0f - fabsf(u));
        px[i * 4 + c] = (unsigned char)((u < 0.0f ? -t : t) * 127.5f + 128.0f);
      }
      px[i * 4 + 3] = 255;
    }
    glGenTextures(1, &azulTex[fase]);
    glBindTexture(GL_TEXTURE_2D, azulTex[fase]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  } else glBindTexture(GL_TEXTURE_2D, azulTex[fase]);
  glActiveTexture(GL_TEXTURE0);
}
// ENCAIXE EM REPOUSO. A 100% o layout ja fala em pixels inteiros; com a escala da
// camada (115%, 130%) toda borda cairia em fracao de pixel, e a suavizacao de 1 px
// do SDF a espalharia por dois: era o serrilhado que tirou a escala em 14/12/2026.
// Aqui a peca PARADA vai ao pixel do alvo; andando, segue a fracao, para a mola nao
// virar degrau. "Parada" = o mesmo retangulo no quadro anterior: a correcao, de ate
// meio pixel, entra ao longo de ENC_QUADROS. O texto tem a propria grade (text.c).
#define ENC_N 2048u   // potencia de 2
#define ENC_QUADROS 6u
static struct { Uint32 chave; unsigned quadro, conta; } encTab[ENC_N];
static float encRepouso(GfxRect r, int modo) {
  Uint32 b[4], h = 2166136261u ^ (Uint32)modo;
  memcpy(b, &r, sizeof b);
  for (int i = 0; i < 4; i++) { h = (h ^ b[i]) * 16777619u; h ^= h >> 15; }
  if (!h) h = 1;
  unsigned vaga = h & (ENC_N - 1u);
  for (unsigned i = 0; i < 4; i++) {
    unsigned k = (h + i) & (ENC_N - 1u);
    if (encTab[k].chave == h) {
      unsigned d = gfx_quadro_n - encTab[k].quadro;
      if (d > 1) encTab[k].conta = 0;
      else if (d == 1 && encTab[k].conta < ENC_QUADROS) encTab[k].conta++;
      encTab[k].quadro = gfx_quadro_n;
      return (float)encTab[k].conta / (float)ENC_QUADROS;
    }
    if (gfx_quadro_n - encTab[k].quadro > gfx_quadro_n - encTab[vaga].quadro) vaga = k;
  }
  encTab[vaga].chave = h; encTab[vaga].quadro = gfx_quadro_n; encTab[vaga].conta = 0;
  return 0.0f;
}
// r ja em coordenadas de tela (depois da escala da camada).
static GfxRect encaixarParado(GfxRect r, GfxModo modo) {
  static int ligado = -1;   // NUVIO_OPT_OFF=encaixe: a fracao de antes
  if (ligado < 0) ligado = !gfx_opt_fora("encaixe");
  if (!ligado || escAtiva == 1.0f || gfxTr.on || giroOn || miniAtiva || snapAtivo ||
      telaW != telaRealW || telaH != telaRealH || r.w <= 0.0f || r.h <= 0.0f ||
      (r.w >= NV_TELA_W && r.h >= NV_TELA_H) ||
      modo == GFX_TEXTO || modo == GFX_SOMBRA || modo == GFX_SOMBRA_CX || modo == GFX_BRILHO || modo == GFX_LUZ)
    return r;
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  float t = encRepouso(r, (int)modo);
  if (t <= 0.0f) return r;
  GfxRect a;
  gfx_encaixar_borda(r.x, r.w, ex, &a.x, &a.w);
  gfx_encaixar_borda(r.y, r.h, ey, &a.y, &a.h);
  // Disco e icone continuam quadrados: a altura segue a largura.
  if (fabsf(r.w - r.h) < 0.01f && ex == ey) a.h = a.w;
  r.x += (a.x - r.x) * t; r.y += (a.y - r.y) * t;
  r.w += (a.w - r.w) * t; r.h += (a.h - r.h) * t;
  return r;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float parx, float pary, float raio,
              float cr, float cg, float cb, float ca) {
  // Superficie grande na cor exata do destaque e foco ou escolha: segue o estilo. Barra, ponto e
  // selo pequeno continuam na cor da pessoa.
  if (ajustes_player_foco && modo == GFX_COR && !focoPintando && !gfx_sobre_claro && r.h >= 40.0f && r.w >= 40.0f && r.h < 260.0f && ca > 0.01f &&
      cr == nv_acento_viva[0] && cg == nv_acento_viva[1] && cb == nv_acento_viva[2]) { gfx_foco_pintar(r, raio, 1.0f, ca); return; }
  if (focoAntes(r, modo, &cr, &cg, &cb, &ca)) return;
  if (ajustes_player_foco && (modo == GFX_SOMBRA || modo == GFX_SOMBRA_CX) && fmaxf(cr, fmaxf(cg, cb)) - fminf(cr, fminf(cg, cb)) > 0.12f) { cr = cg = cb = 0.0f; ca *= 0.8f; }   // sem luz colorida
  if (gfx_sobre_claro && (modo == GFX_COR || modo == GFX_MARCA || modo == GFX_ANEL)) gfx_tinta_sobre_claro(modo == GFX_COR, &cr, &cg, &cb, &ca);
  GfxRect rOrig = r;
  GfxModo modoOrig = modo;
  float focoOrig = foco, parxOrig = parx, paryOrig = pary;
  float crOrig = cr, cgOrig = cg, cbOrig = cb, caOrig = ca;
  int comAmb = 0, veuAmb = 0, opaco = 0, cheia, clearCor, duplo = 0;
  float clearA = 1.0f;
  int viaLuz = LUZ_ORIGINAL;
  float din[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, dinResto = -1.0f;
  if ((int)modo < 0 || (int)modo >= GFX_NMODOS) return;
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo() && modo == GFX_ANEL && pary == 0) {
    if (ponteiro_mouse()) return;
    parx=2.0f/(fmaxf(1,r.h)*gfx_escala());
    ajustes_acento(&cr,&cg,&cb); ca*=.4f;
  }
#endif
  if (modo == GFX_VIDRO && !progs[modo].prog) return;   // gfx_vidro so chega aqui com o programa pronto
  if (modo >= GFX_COPIA_EASU && !progs[modo].prog) {
    // Opt-in upscaler: link on first use; a failed link falls back to the bilinear copy.
    static int falhou[GFX_NMODOS];
    if (falhou[modo] || !progMontar(modo)) { falhou[modo] = 1; if (modo == GFX_CRISTAL_F07 || modo == GFX_LOGO) return; modo = GFX_COPIA; parx = 0.0f; pary = 1.0f; }
    progAtual = -1;
  }
  if (modo == GFX_CARD && gfx_card_heroi_veu_atual[3] > 0.0f) modo = GFX_CARD_HERO;
  // Grupo a 0 = "desenhar sem aparecer" (quem mede uma previa ou pede as
  // texturas de uma cena que ainda nao entrou): todo modo multiplica o alfa
  // pelo grupo, entao nada chegaria a tela — nao gasta a GPU com isso.
  if (gfx_opacidade_grupo <= 0.0f) return;
  // BRILHO DA INTERFACE DO PLAYER: multiplica a cor, nao o alfa (esmaecer.h).
  if (gfx_osd_mult < 0.999f &&
      (modo == GFX_COR || modo == GFX_ANEL || modo == GFX_MARCA)) {
    cr *= gfx_osd_mult; cg *= gfx_osd_mult; cb *= gfx_osd_mult;
  }
  // UI EM HDR (esmaecer.h): o texto pelo uFoco do proprio shader (o RGB dele
  // vem da textura); retangulos de cor e logos pela cor. Arte nao muda.
  // O brilho vai pelo mesmo caminho: a linha sem tinta nao le a cor, e saia mais clara que a vizinha.
  if (modo == GFX_TEXTO) foco = 1.0f - gfx_hdr_ui * gfx_osd_mult;
  else if (gfx_hdr_ui < 0.999f && (!tex || modo == GFX_MARCA))
    esmaecer_cor_hdr(gfx_hdr_ui, &cr, &cg, &cb, &ca);
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) {
    r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva;
    r = encaixarParado(r, modo);
  }
  if (gfx_cortar_invisiveis && !giroOn && !miniAtiva && fillGpuArea(r, subAtual) == 0.0) return;
  if (furoAtivo && !giroOn && !miniAtiva && !snapAtivo &&
      telaW == telaRealW && telaH == telaRealH) {
    int ehClear = modo == GFX_COR && !misturaEspecial && raio <= 0.0f &&
                  ca * gfx_opacidade_grupo >= 0.999f &&
                  r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H &&
                  subAtual[0] == 0.0f && subAtual[1] == 0.0f &&
                  subAtual[2] == 1.0f && subAtual[3] == 1.0f;
    if (!ehClear && r.w > 0.0f && r.h > 0.0f) {
      if (r.x >= furoTela.x + 2.0f && r.y >= furoTela.y + 2.0f &&
          r.x + r.w <= furoTela.x + furoTela.w - 2.0f &&
          r.y + r.h <= furoTela.y + furoTela.h - 2.0f)
        return;
      float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
      int cx0 = recorteAtivo ? (int)recorteBox[0] : 0;
      int cy0 = recorteAtivo ? (int)recorteBox[1] : 0;
      int cx1 = recorteAtivo ? (int)(recorteBox[0] + recorteBox[2]) : telaW;
      int cy1 = recorteAtivo ? (int)(recorteBox[1] + recorteBox[3]) : telaH;
      int hx0 = (int)ceilf(furoTela.x * ex);
      int hx1 = (int)floorf((furoTela.x + furoTela.w) * ex);
      int hy0 = (int)ceilf((NV_TELA_H - (furoTela.y + furoTela.h)) * ey);
      int hy1 = (int)floorf((NV_TELA_H - furoTela.y) * ey);
      if (hx0 < cx0) hx0 = cx0;
      if (hy0 < cy0) hy0 = cy0;
      if (hx1 > cx1) hx1 = cx1;
      if (hy1 > cy1) hy1 = cy1;
      int rx0 = (int)floorf((r.x + r.w * subAtual[0]) * ex);
      int rx1 = (int)ceilf((r.x + r.w * subAtual[2]) * ex);
      int ry0 = (int)floorf((NV_TELA_H - (r.y + r.h * subAtual[3])) * ey);
      int ry1 = (int)ceilf((NV_TELA_H - (r.y + r.h * subAtual[1])) * ey);
      if (rx0 < cx0) rx0 = cx0;
      if (ry0 < cy0) ry0 = cy0;
      if (rx1 > cx1) rx1 = cx1;
      if (ry1 > cy1) ry1 = cy1;
      int ix0 = rx0 > hx0 ? rx0 : hx0, iy0 = ry0 > hy0 ? ry0 : hy0;
      int ix1 = rx1 < hx1 ? rx1 : hx1, iy1 = ry1 < hy1 ? ry1 : hy1;
      if (ix1 > ix0 && iy1 > iy0 && (double)(ix1 - ix0) * (double)(iy1 - iy0) >= 16384.0) {
        const int faixas[4][4] = {
          { cx0, hy1, cx1, cy1 },
          { cx0, cy0, cx1, hy0 },
          { cx0, hy0, hx0, hy1 },
          { hx1, hy0, cx1, hy1 }
        };
        int recAnt = recorteAtivo;
        GLint boxAnt[4];
        memcpy(boxAnt, recorteBox, sizeof boxAnt);
        furoAtivo = 0;
        if (ambPendente) gfx_ambiente_descarregar();
        for (int k = 0; k < 4; k++) {
          int bx0 = faixas[k][0], by0 = faixas[k][1], bx1 = faixas[k][2], by1 = faixas[k][3];
          if (bx1 <= bx0 || by1 <= by0) continue;
          if (bx1 <= rx0 || bx0 >= rx1 || by1 <= ry0 || by0 >= ry1) continue;
          recorteAtivo = 1;
          recorteBox[0] = (GLint)bx0; recorteBox[1] = (GLint)by0;
          recorteBox[2] = (GLint)(bx1 - bx0); recorteBox[3] = (GLint)(by1 - by0);
          glEnable(GL_SCISSOR_TEST);
          glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]);
          gfx_rect(rOrig, tex, modoOrig, focoOrig, parxOrig, paryOrig, raio,
                   crOrig, cgOrig, cbOrig, caOrig);
        }
        recorteAtivo = recAnt;
        memcpy(recorteBox, boxAnt, sizeof recorteBox);
        if (recAnt) {
          glEnable(GL_SCISSOR_TEST);
          glScissor(boxAnt[0], boxAnt[1], boxAnt[2], boxAnt[3]);
        } else {
          glDisable(GL_SCISSOR_TEST);
        }
        furoAtivo = 1;
        return;
      }
    }
  }
  // A COR DO DESTAQUE E A ASSINATURA. Com o degrade ligado, todo retangulo ou
  // anel pintado EXATAMENTE com o destaque vivo (os tres floats que
  // ajustes_acento devolveu, sem conta no meio) e superficie de destaque, e
  // vira degrade aqui. Quem escurece ou mistura o destaque (ar*0.8) nao casa e
  // segue chapado, que e o certo: aquilo ja e outra cor. Tres comparacoes por
  // retangulo, e so com o degrade ligado.
  if (nv_grad_ativo && (modo == GFX_COR || modo == GFX_ANEL) &&
      cr == nv_acento_viva[0] && cg == nv_acento_viva[1] && cb == nv_acento_viva[2])
    modo = modo == GFX_COR ? GFX_COR_GRAD : GFX_ANEL_GRAD;
  // TEXTURA, pela mesma assinatura: todo GFX_COR CHEIO (alfa >= 0,9) na cor
  // exata do destaque e superficie de foco/estado — pilula em foco, barra de
  // progresso, disco do aviso — e vira o recorte do titulo. Chip ligado (22%)
  // e lavagem de foco nao casam: ficam na cor lisa, que e o Da arte.
  // O recorte entra em "cover" no rect: a janela do titulo (3,2:1) inteira
  // numa pilula, uma faixa dela numa barra fina.
  else if (txTex && modo == GFX_COR && ca * gfx_opacidade_grupo >= 0.9f && r.w > 0.0f && r.h > 0.0f &&
           cr == nv_acento_viva[0] && cg == nv_acento_viva[1] && cb == nv_acento_viva[2]) {
    float A = r.w / r.h, vw = txJan[2], vh;
    if (vw * txAsp / txJan[3] > A) vw = txJan[3] * A / txAsp;   // recorte mais largo que o rect
    vh = vw * txAsp / A;
    txUv[0] = txJan[0] + (txJan[2] - vw) * 0.5f; txUv[1] = txJan[1] + (txJan[3] - vh) * 0.5f;
    txUv[2] = vw; txUv[3] = vh;
    modo = GFX_TEXTURA; tex = txTex; foco = txForca;
    parx = r.h >= 30.0f ? txVeu : 0.0f;   // o veu e atras do ROTULO: barra e disco nao tem
    pary = txVeuBranco;
  }
  // Efeitos leves: os dois realces que so enfeitam (brilho no alto do card,
  // luz de canto de painel) nao sao desenhados. Nenhum carrega informacao — o
  // foco continua marcado pelo anel e pelo especular do GFX_CARD.
  //
  // SO O REALCE CLARO SAI. O GFX_BRILHO_TOPO tambem desenha VEU ESCURO
  // (gfx_veu_base, os veus da previa em novidades160.c): a mesma rampa em
  // preto, atras de texto. Esse carrega informacao — sem ele o "Temporada 1 ·
  // Episodio 2" do Continuar assistindo some na arte clara. MEDIDO na TCL
  // Smart TV Pro (Android 14, Mali-G52, D1 14886: "[gpu-nivel] nivel 1 -> 1
  // (salvo)"): no nivel 1 o card do CW saia sem veu. Os realces sao brancos
  // (soma >= 2,6); os veus, quase pretos.
  if (efeitosLeves && ((modo == GFX_LUZ && !assandoCanal) ||
      (modo == GFX_BRILHO_TOPO && cr + cg + cb > 1.5f))) return;
  // Efeitos minimos: sombra e halo tambem saem (o anel continua marcando o foco).
  if (efeitosMinimos && (modo == GFX_SOMBRA || modo == GFX_HOLOFOTE || modo == GFX_PALCO_CHAO ||
                         modo == GFX_SOMBRA_CX || modo == GFX_BRILHO)) return;
#ifdef NV_SHOT_HOOKS
  if (modo == GFX_SOMBRA && r.w > 600.0f && r.h > 600.0f) gfx_shot_sombras++;
#endif
  if (gfx_modos_desligados && (unsigned)modo < 64 && ((gfx_modos_desligados >> (unsigned)modo) & 1ull)) return;
  // O FUNDO DA DINAMICA ADIADO (gfx_fundo_din_desenhar) E O DESTAQUE POR CIMA
  // DELE NUMA PASSADA SO. O destaque (GFX_VITRINE) de largura inteira, a partir
  // do topo, alfa 1 e sem canto cobre o fundo com alfa 1 em ~2/3 da altura e o
  // dissolve na base: o fundo inteiro era uma tela opaca pintada e quase toda
  // escondida, e o destaque, uma tela inteira misturada por cima. Aqui o
  // GFX_VITRINE_DIN calcula o degrade do fundo no proprio fragmento e sai
  // OPACO; o que sobra abaixo do retangulo (destaque rolado) leva o fundo no
  // fim deste desenho. Vale tambem com a arte apagando (o destaque que rola): a
  // mistura com alfa e a mesma conta. Qualquer outro primeiro desenho pinta o fundo antes,
  // como sempre.
  if (dinPendente) {
    // A primeira camada de m6LuzDin cobre a tela. Compor com o degrade aqui
    // poupa uma passada inteira, inclusive no crossfade (a segunda arte continua
    // com seu alfa original). Nunca fundir depois de um card ou de um furo.
    if (modo == GFX_ARTE_M6 && tex && !gfx_n_rect && !gfx_modos_desligados &&
        !giroOn && !snapAtivo && !miniAtiva && !recorteAtivo && !gfxTr.on &&
        !furoAtivo && !gfx_hdr_output && gfx_hdr_ui == 1.0f && blendLigado &&
        raio == 0 && foco == 0 && parx == 0 && pary == 0 && gfx_desliza_atual == 0 &&
        r.x <= 0 && r.y <= 0 && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H &&
        subAtual[0] == 0 && subAtual[1] == 0 && subAtual[2] == 1 && subAtual[3] == 1) {
      viaLuz = luzDinEscolher();
      if (viaLuz == LUZ_ORIGINAL && !progs[GFX_LUZ_DIN].prog && !luzDinFalhou) {
        luzDinFalhou = !progMontar(GFX_LUZ_DIN);
        progAtual = -1;
      }
      if (viaLuz != LUZ_ORIGINAL || progs[GFX_LUZ_DIN].prog) {
        memcpy(din, dinPend, sizeof din);
        dinPendente = dinAdiado = 0;
        modo = GFX_LUZ_DIN;
        opaco = 1;
        if (veuLuz.pend == 1 && progs[GFX_LUZ_DIN_VEU].prog) {
          modo = GFX_LUZ_DIN_VEU;
          duplo = 1;
          camTexB = veuLuz.tex;
          memcpy(gfxG4c, veuLuz.c, sizeof gfxG4c); memcpy(gfxG4p, veuLuz.p, sizeof gfxG4p);
          veuLuz.pend = 2;
        }
      }
    }
    if (modo == GFX_VITRINE && pary >= 0.0f && tex && !giroOn && !snapAtivo && !miniAtiva && !recorteAtivo &&
        raio <= 0.0f && gfx_opacidade_grupo >= 0.999f && (gfx_desliza_atual == 0.0f || vitrineLado) &&
        progs[GFX_VITRINE_DIN].din >= 0 && !((gfx_modos_desligados >> (unsigned)GFX_FUNDO_DIN) & 1ull)) {
      float rx = r.x, ry = r.y, rw = r.w, rh = r.h;   // r ja em coordenadas de tela
      if (rx <= 0.0f && rx + rw >= NV_TELA_W && ry <= 0.0f && rh > 0.0f) {
        memcpy(din, dinPend, sizeof din);
        dinPendente = 0; dinAdiado = 0;
        modo = GFX_VITRINE_DIN;
        if (vitrineDuas) vitrineDuas = 2;
        if (ry + rh < NV_TELA_H && vitrineLado != 1) dinResto = (ry + rh) / NV_TELA_H;
      }
    }
    if (modo != GFX_VITRINE_DIN && !dinAdiado) dinDescarregar();   // adiado: fica para o fim
  }
  if (vitrineDuas == 1) return;   // nao coube numa passada: quem pediu desenha as duas artes
  // VEU DE TELA CHEIA SOBRE O FUNDO PENDENTE (a luz imersiva, ou o Frost
  // adiado): o "dt-cobre" de 55% da pagina do titulo rolada era uma tela
  // inteira misturada sobre a passada opaca do fundo. Aqui o fundo sai com o
  // veu na MESMA passada opaca (GFX_SNAP: mix(fundo, cor, alfa)), que e o
  // pixel da mistura, e o veu nao e desenhado.
  if (ambPendente && modo == GFX_COR && raio <= 0.0f && !giroOn && !recorteAtivo) {
    float va = ca * gfx_opacidade_grupo, rx = r.x, ry = r.y, rw = r.w, rh = r.h;
    if (va > 0.001f && va < 0.999f && rx <= 0.0f && ry <= 0.0f && rx + rw >= NV_TELA_W && ry + rh >= NV_TELA_H) {
      ambPendente = 0;
      ambPintarVeu(cr, cg, cb, va);
      return;
    }
  }
  // O MESMO COM O VEU EM DEGRADE (o da Busca): fundo e veu numa passada opaca.
  if (ambPendente && modo == GFX_VEU_CSS && ambPendAlfa >= 0.999f && gfx_opacidade_grupo >= 0.999f && blendLigado &&
      !misturaEspecial && !giroOn && !recorteAtivo && !gfx_modos_desligados && gfx_desliza_atual == 0.0f &&
      r.x == 0.0f && r.y == 0.0f && r.w == NV_TELA_W && r.h == NV_TELA_H && subAtual[0] == 0.0f &&
      subAtual[1] == 0.0f && subAtual[2] == 1.0f && subAtual[3] == 1.0f) {
    static int falhou;
    if (!progs[GFX_FUNDO_VEU].prog && !falhou) { falhou = !progMontar(GFX_FUNDO_VEU); progAtual = -1; }
    if (!falhou) {
      ambPendente = 0;
      modo = GFX_FUNDO_VEU;
      tex = ambPendTex; opaco = 1;
      if (ambPendPont) parx += 8.0f;
    }
  }
  // ARTE COM RAMPA SOBRE A LUZ AMBIENTE INTACTA, opaca: o shader le a luz
  // (uAmb) e faz a mistura. So com alfa 1, sem deslize (o `dentro` do shader
  // deixaria o lado de fora transparente), sem o modo "so a rampa" (uPar.x) e
  // fora de snapshot. As condicoes sao as mesmas em que o blend daria alfa
  // final 1 em todo pixel do retangulo.
  if ((modo == GFX_HERO || modo == GFX_HERO_CHEIO || modo == GFX_DETALHE) &&
      ambIntacta == 1 && ambFonte &&
      nv_ambiente_forca > 0.001f && !efeitosMinimos && !snapAtivo &&
      parx <= 0.5f && ca * gfx_opacidade_grupo >= 0.999f && gfx_desliza_atual == 0.0f &&
      progs[modo].ambOn >= 0)
    comAmb = 1;
  // SO A RAMPA (uPar.x) SOBRE O TRAILER DO HERO (#290): o veu tem de fundir
  // no MESMO fundo em que a arte parada funde. Com a luz ambiente esse fundo e
  // a luz (o caminho comAmb acima mistura nela), entao o veu le a luz como
  // cor; a mistura continua ligada (o veu e alfa sobre o furo do video).
  else if ((modo == GFX_HERO || modo == GFX_HERO_CHEIO) && parx > 0.5f && ambFonte &&
           nv_ambiente_forca > 0.001f && !efeitosMinimos && !snapAtivo &&
           progs[modo].ambOn >= 0)
    veuAmb = 1;
  // SEM luz ambiente, a mesma arte com alfa 1 ja saia com alfa 1 em todo
  // pixel (c misturada no fundo pelo proprio shader): a mistura era um no-op
  // que ainda lia a tela. Desliga-la nao muda um pixel.
  else if ((modo == GFX_HERO || modo == GFX_HERO_CHEIO || modo == GFX_DETALHE) &&
           nv_ambiente_forca <= 0.001f && parx <= 0.5f &&
           ca * gfx_opacidade_grupo >= 0.999f && gfx_desliza_atual == 0.0f)
    opaco = 1;
  // ARTE OPACA DE TELA CHEIA, canto vivo, alfa 1: o fragmento sai com alfa 1 em
  // todo pixel do retangulo (que cobre a tela), entao a mistura era um no-op que
  // ainda lia a tela. Mesma condicao de arteCobre abaixo.
  else if (modo == GFX_ARTE && gfx_arte_opaca_atual && raio <= 0.0f &&
           r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H &&
           ca * gfx_opacidade_grupo >= 0.999f && gfx_desliza_atual == 0.0f && !snapAtivo)
    opaco = 1;
  // GFX_ARTE_M6 em cover tambem sai com alfa 1 quando nao ha canto nem o modo
  // logo: ta = 1 e m = 1 em todo pixel. Sem essa marca a arte fullscreen da
  // cena do Perfil lia uma tela inteira por quadro na mistura (C9, 29/12/2026).
  else if (modo == GFX_ARTE_M6 && tex && !arteVeuPedido && raio <= 0.0f &&
           parx <= 0.5f && foco <= 0.0f && ca * gfx_opacidade_grupo >= 0.999f &&
           gfx_desliza_atual == 0.0f && !snapAtivo)
    opaco = 1;
  // Modos cujo alfa de saida e o proprio uCor.a (ou 1): com alfa 1 a mistura
  // tambem era um no-op com leitura da tela. Fundo social, ceu da Explorar,
  // snapshot/luz assada e a arte desfocada do fundo.
  else if ((modo == GFX_SOCIAL || modo == GFX_CEU || modo == GFX_SNAP || modo == GFX_FUNDO ||
            (modo == GFX_JANELA && raio <= 0.0f && cr > 0.5f &&
             nv_ambiente_forca <= 0.001f && parx <= 0.0f)) &&
           ca * gfx_opacidade_grupo >= 0.999f)
    opaco = 1;
  else if (modo == GFX_COR && !misturaEspecial && !snapAtivo &&
           ca * gfx_opacidade_grupo >= 0.9999f && gfx_opt_a4_ativo() &&
           (raio <= 0.0f ||
            (r.w > 0.0f && r.h > 0.0f &&
             subAtual[0] * r.w >= raio * r.h + 2.0f &&
             (1.0f - subAtual[2]) * r.w >= raio * r.h + 2.0f &&
             subAtual[1] * r.h >= raio * r.h + 2.0f &&
             (1.0f - subAtual[3]) * r.h >= raio * r.h + 2.0f)))
    opaco = 1;
  // CAMADAS DO DESTAQUE (gfx_hero_camadas): a passada e opaca e o fragmento
  // compoe fundo + B + A. A luz entra como uAmb quando e ela o fundo (as
  // condicoes ja foram conferidas em gfx_hero_camadas).
  if (modo == GFX_HERO_CAM || modo == GFX_HERO_CHEIO_CAM) {
    duplo = 1; opaco = 1;
    comAmb = nv_ambiente_forca > 0.001f;
  }
  if (modo == GFX_ARTE_CB) { duplo = 1; opaco = ca == 1.0f; }
  if (vitrineDuas) duplo = 1;
  if (modo == GFX_CRISTAL || modo == GFX_CRISTAL_R || modo == GFX_SALA || modo == GFX_HERO_LUZ || modo == GFX_BANNER || modo == GFX_HERO_DUO) duplo = 1;
  if (modo == GFX_VITRINE_DIN || modo == GFX_HERO_M6 || (modo == GFX_HERO_LUZ && parx < 0.5f && pary <= 0.0f) || modo == GFX_FUNDO_FINO || modo == GFX_VEU_ASSA || modo == GFX_HERO_DUO) opaco = 1;
  cheia = !giroOn && r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H;
  // COR CHAPADA DE TELA CHEIA, canto vivo e alfa 1 (o fundo opaco que varias
  // telas pintam por cima do clear): e um glClear com essa cor — o mesmo
  // pixel (a mistura de alfa 1 devolve a cor e alfa 1), sem passar dois
  // milhoes de fragmentos pelo pipeline. Respeita a tesoura, como o quad.
  clearCor = modo == GFX_COR && !misturaEspecial && cheia && raio <= 0.0f &&
             ca * gfx_opacidade_grupo >= 0.999f &&
             subAtual[0] == 0.0f && subAtual[1] == 0.0f &&
             subAtual[2] == 1.0f && subAtual[3] == 1.0f;
  if (ambPendente) {
    // Tela cheia e opaco: a luz por baixo nao apareceria. Senao, ela primeiro.
    // A ARTE OPACA DE TELA CHEIA (o fundo dos Ajustes e da pagina do titulo,
    // fundo.c) tambem esconde a luz: todo texel tem alfa 255 (tex_opaca) e o
    // GFX_ARTE sem canto le a textura inteira no retangulo. A mistura continua
    // ligada — so a franja de 1 px da borda da TELA, se tiver cobertura parcial,
    // passa a misturar com o clear em vez da luz. Uma tela cheia a menos por
    // quadro nos Ajustes com a Imersiva (tests/fluidez_perf.sh, cenario dono).
    int arteCobre = modo == GFX_ARTE && gfx_arte_opaca_atual && raio <= 0.0f &&
                    ca * gfx_opacidade_grupo >= 0.999f && gfx_desliza_atual == 0.0f;
    if (cheia && (comAmb || clearCor || opaco || arteCobre || modo == GFX_FUNDO_DIN)) ambPendente = 0;
    else gfx_ambiente_descarregar();
  }
  if (gfxFreqMs == 0.0) gfxFreqMs = 1000.0 / (double)SDL_GetPerformanceFrequency();
  (void)gfxFreqMs;
#ifdef NV_PERF_FINO
  Uint64 t0 = SDL_GetPerformanceCounter();
#endif
  if (cenaModo == 1 || cenaModo == 2) {
    cenaSomar(r, tex, modo, foco, parx, pary, raio, cr, cg, cb, ca);
    // A luz do ambiente anda dentro da MESMA textura: quadro com ela nunca e igual.
    if (comAmb || veuAmb || modo == GFX_SNAP || modo == GFX_AMBIENTE)
      cenaSoma = vidroSomaBuf32(cenaSoma, &gfx_quadro_n, sizeof gfx_quadro_n);
    if (cenaModo == 1) {
      vidroDesenho(r, tex, modo, foco, parx, pary, raio, cr, cg, cb, ca, comAmb || veuAmb);
      ambIntacta = 0;
      return;
    }
  }
  gfx_n_rect++;
  if(modo==GFX_TEXTO)gfx_n_text++;
  if (modo == GFX_SOMBRA_CX) {
    // Coordenadas em unidades de altura do quad, depois da escala e da mola.
    if (!giroOn && !miniAtiva && telaW > 0 && telaH > 0 && r.h > 0) {
      gfxG4c[1][0] = NV_TELA_W / (telaW * r.h);
      gfxG4c[1][1] = -NV_TELA_H / (telaH * r.h);
      gfxG4c[1][2] = -r.x / r.h;
      gfxG4c[1][3] = (NV_TELA_H - r.y) / r.h;
    } else memset(gfxG4c[1], 0, sizeof gfxG4c[1]);
  }
  vidroDesenho(r, tex, modo, foco, parx, pary, raio, cr, cg, cb, ca, comAmb || veuAmb);
  { float area = (r.w * r.h) / (NV_TELA_W * NV_TELA_H) *
                 (subAtual[2] - subAtual[0]) * (subAtual[3] - subAtual[1]);
    if (gfx_rastro_grandes && (area >= 0.12f || (modo == GFX_COR && area >= 0.01f)))
      printf("[qd-rect] modo=%d %.0fx%.0f@%.0f,%.0f a=%.2f raio=%.0f tex=%u\n", (int)modo, r.w, r.h, r.x, r.y,
             ca * gfx_opacidade_grupo, raio, (unsigned)tex);
    gfx_fill += area;
    gfx_fill_modo[modo] += area;
    { float sx0 = r.x + r.w * subAtual[0], sy0 = r.y + r.h * subAtual[1];
      float sx1 = r.x + r.w * subAtual[2], sy1 = r.y + r.h * subAtual[3];
      float x0 = sx0 < 0.0f ? 0.0f : sx0, y0 = sy0 < 0.0f ? 0.0f : sy0;
      float x1 = sx1 > NV_TELA_W ? NV_TELA_W : sx1;
      float y1 = sy1 > NV_TELA_H ? NV_TELA_H : sy1;
      if (x1 > x0 && y1 > y0) {
        double vis = (double)((x1 - x0) * (y1 - y0)) / (NV_TELA_W * NV_TELA_H);
        gfx_fill_vis += vis;
        // "Cheia" = cobre meia tela NA TELA: a parte de um cartao vizinho que
        // sai pela borda nao custa fill, entao nao conta.
        if (vis < 0.5) area = 0.0f;
      } else area = 0.0f; }
    if (area >= 0.5f) { gfx_n_cheio++;
#ifdef NV_FLUIDEZ_PERF
      if (!comAmb && !opaco && !clearCor && glIsEnabled(GL_BLEND)) gfx_n_cheio_mistura++;
#endif
    } }
  // O VEU SOBRE O VIDEO (folhas do player): misturar uma cor de alfa `a` sobre
  // (0,0,0,0) da (cor * a, a). O clear escreve isso sem passar a tela inteira
  // pelos fragmentos: era a camada mais cara da folha de Legendas na TCL. Um
  // segundo veu (a folha pinta dois) mistura com a cor que o primeiro deixou.
  if (modo == GFX_COR && ambIntacta >= 2 && cheia && raio <= 0.0f && blendLigado && !misturaEspecial &&
      !recorteAtivo && !cenaModo && !snapAtivo && !miniAtiva && gfx_desliza_atual == 0.0f && !nv_grad_ativo &&
      subAtual[0] == 0.0f && subAtual[1] == 0.0f && subAtual[2] == 1.0f && subAtual[3] == 1.0f) {
    float av = fminf(ca * gfx_opacidade_grupo, 1.0f);
    clearCor = 1;
    clearA = av + telaLisa[3] * (1.0f - av);
    cr = cr * av + telaLisa[0] * (1.0f - av);
    cg = cg * av + telaLisa[1] * (1.0f - av);
    cb = cb * av + telaLisa[2] * (1.0f - av);
  }
  if (clearCor) {
    GFX_OUTRO_INI();
    glClearColor(cr, cg, cb, clearA);
    glClear(GL_COLOR_BUFFER_BIT);
    GFX_OUTRO_FIM();
    ambIntacta = ambIntacta >= 2 && !recorteAtivo && !snapAtivo && !miniAtiva ? 3 : 0;
    if (ambIntacta) {   // como a tela de 8 bits guardou
      const float c[4] = { cr, cg, cb, clearA };
      for (int i = 0; i < 4; i++) telaLisa[i] = roundf(anim_clamp(c[i], 0.0f, 1.0f) * 255.0f) / 255.0f;
    }
    return;
  }
  if (!miniAtiva) {
    double ag = fillGpuArea(r, subAtual);
    gfx_fill_gpu += ag;
    gfx_n_cheio_gpu += ag >= 0.5;
    if (blendLigado && !comAmb && !opaco) gfx_fill_gpu_mist += ag;
  }
  if (arte_medida_ligada && tex) arteMedir(r, tex, modo);   // opt-in; one compare when off
  Programa *P = &progs[modo];
  int progId = (int)modo;
  int b3Idx = gfxModoB3Idx((int)modo);
  if (b3Idx >= 0) {
    if (b3Ativo < 0) b3Ativo = gfxOptB3Ler();
    if (!b3Ativo) {
      if (!progsB3Off[b3Idx].prog && !progsB3OffFalhou[b3Idx]) {
        if (!progMontarEm(&progsB3Off[b3Idx], (int)modo, 0)) progsB3OffFalhou[b3Idx] = 1;
        progAtual = -1;
      }
      if (progsB3Off[b3Idx].prog) {
        P = &progsB3Off[b3Idx];
        progId = GFX_NMODOS + b3Idx;
      }
    }
  }
  int miolo = 0;
  { int v = varEscolher(modo, r, raio, foco, parx, pary, (const float[3]){ cr, cg, cb }, ca, &tex);
    miolo = (v == PV_CARD || v == PV_CARD_VEU || v == PV_CARD_FOCO || v == PV_FOLHA || v == PV_ARTE || v == PV_ARTE_VEU) && varMiolo(r, raio, ca);
    if (v >= 0) { P = &progsVar[v]; progId = GFX_NMODOS + 2 + v; } }
  if (modo == GFX_LUZ_DIN && viaLuz != LUZ_ORIGINAL) {
    P = &luzDinAnalitica;
    progId = GFX_NMODOS + 2 + PV_N;   // depois das variantes enxutas
    foco = (float)viaLuz;
  }
#ifdef NV_ALFA_RETO
  if (retoPedido) {
    Programa *R = retoPrograma((int)modo);
    if (R) { P = R; progId = GFX_NMODOS + 3 + PV_N + (int)(R - progsReto); gfx_reto_feito = 1; }
  }
#endif
  if (progAtual != progId) { glUseProgram(P->prog); progAtual = progId; gfx_n_prog++; }
  // Uniform que o shader do modo nao declara volta como -1 do link; passar -1
  // ao glUniform e no-op valido mas ainda paga a travessia da chamada GL. Num
  // quadro tipico da home sao centenas de gfx_rect, a maioria em modos que nao
  // usam foco/parallax/texAsp, entao o teste barato aqui poupa a chamada cara.
  glUniform4f(P->rect, r.x, r.y, r.w, r.h);
  if (P->foco >= 0)   glUniform1f(P->foco, foco);
  // #410: o especular da arte tambem obedece a Reflexo/Profundidade.
  // uFoco continua inteiro: contraste e rebordo nao sao intensidade de reflexo.
  if (P->reflexo >= 0) {
    float v = ajustes_profundidade() ? ajustes_profundidade_brilho() : 0.0f;
    if (!(P->cacheIni & PCACHE_REFLEXO) || P->reflexoAtual != v) {
      glUniform1f(P->reflexo, v);
      P->reflexoAtual = v; P->cacheIni |= PCACHE_REFLEXO;
    }
  }
  if (P->par >= 0)    glUniform2f(P->par, parx, pary);
  if (P->raio >= 0)   glUniform1f(P->raio, raio);
  if (P->peso >= 0 && parx < 0) glUniform3f(P->peso, -parx, pary, raio);
  if (P->asp >= 0)    glUniform1f(P->asp, r.h > 0 ? r.w / r.h : 1.0f);
  if (P->texAsp >= 0) glUniform1f(P->texAsp, gfx_tex_aspect_atual);
  if (P->jan >= 0) {
    const float *j = modo == GFX_TEXTURA ? txUv : gfx_janela_atual;
    glUniform4f(P->jan, j[0], j[1], j[2], j[3]);
  }
  if (P->forcarCover >= 0 && (!(P->cacheIni & PCACHE_FORCAR_COVER) || P->forcarCoverAtual != gfx_card_forcar_cover_atual)) {
    glUniform1f(P->forcarCover, gfx_card_forcar_cover_atual);
    P->forcarCoverAtual = gfx_card_forcar_cover_atual; P->cacheIni |= PCACHE_FORCAR_COVER;
  }
  if (P->veuTela >= 0 && (!(P->cacheIni & PCACHE_VEU_TELA) || P->veuTelaAtual != gfx_card_veu_tela_atual)) {
    glUniform1f(P->veuTela, gfx_card_veu_tela_atual);
    P->veuTelaAtual = gfx_card_veu_tela_atual; P->cacheIni |= PCACHE_VEU_TELA;
  }
  if (P->heroiVeu >= 0 && (!(P->cacheIni & PCACHE_HEROI_VEU) || memcmp(P->heroiVeuAtual, gfx_card_heroi_veu_atual, sizeof P->heroiVeuAtual))) {
    glUniform4fv(P->heroiVeu, 1, gfx_card_heroi_veu_atual);
    memcpy(P->heroiVeuAtual, gfx_card_heroi_veu_atual, sizeof P->heroiVeuAtual); P->cacheIni |= PCACHE_HEROI_VEU;
  }
  if (P->borda >= 0) {
    float v = (layout_desktop_ativo() || layout_tv_ativo()) ? 0.0f : gfx_borda_foco_atual;
    if (!(P->cacheIni & PCACHE_BORDA) || P->bordaAtual != v) {
      glUniform1f(P->borda, v);
      P->bordaAtual = v; P->cacheIni |= PCACHE_BORDA;
    }
  }
  if (P->varre >= 0)  glUniform1f(P->varre, gfx_varre_atual);
  // Depois da arte (gfx_veu_na_arte) a lista so serve para gfx_veu_base pular
  // os mesmos veus: nenhum outro GFX_CARD do card (miniatura) ganha veu.
  if (P->veu >= 0) {
    static const float zero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    const float *v = gfx_veu_na_arte ? zero : gfx_veu_card_atual;
    if (!(P->cacheIni & PCACHE_VEU) || memcmp(P->veuAtual, v, sizeof P->veuAtual)) {
      glUniform4fv(P->veu, 1, v);
      memcpy(P->veuAtual, v, sizeof P->veuAtual); P->cacheIni |= PCACHE_VEU;
    }
  }
  if (P->desl >= 0)   glUniform1f(P->desl, gfx_desliza_atual);
  // So os tres modos de rampa declaram uFundo: e uma chamada por destaque ou
  // fundo de detalhe desenhado, nao por retangulo.
  if (P->fundo >= 0) {
    float fundo[3] = { NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B };
    if (gfx_fundo_rampa[0] >= 0.0f) memcpy(fundo, gfx_fundo_rampa, sizeof fundo);
    if (!(P->cacheIni & PCACHE_FUNDO) || memcmp(P->fundoAtual, fundo, sizeof P->fundoAtual)) {
      glUniform3f(P->fundo, fundo[0], fundo[1], fundo[2]);
      memcpy(P->fundoAtual, fundo, sizeof P->fundoAtual); P->cacheIni |= PCACHE_FUNDO;
    }
  }
  if (P->acento >= 0) {
    float v[3]; ajustes_acento(&v[0], &v[1], &v[2]);
    if (!(P->cacheIni & PCACHE_ACENTO) || memcmp(P->acentoAtual, v, sizeof P->acentoAtual)) {
      glUniform3f(P->acento, v[0], v[1], v[2]);
      memcpy(P->acentoAtual, v, sizeof P->acentoAtual); P->cacheIni |= PCACHE_ACENTO;
    }
  }
  // Cor viva: so os modos que declaram (degrade, luz, rampas) pagam a chamada.
  if (P->grad0 >= 0 && (!(P->cacheIni & PCACHE_GRAD) || memcmp(P->gradAtual, nv_grad_viva, sizeof P->gradAtual))) {
    glUniform3fv(P->grad0, 1, nv_grad_viva[0]);
    glUniform3fv(P->grad1, 1, nv_grad_viva[1]);
    glUniform3fv(P->grad2, 1, nv_grad_viva[2]);
    if (P->gradTintaBranca >= 0)
      glUniform1f(P->gradTintaBranca, ajustes_tinta_foco() == 255 ? 1.0f : 0.0f);
    memcpy(P->gradAtual, nv_grad_viva, sizeof P->gradAtual); P->cacheIni |= PCACHE_GRAD;
  }
  if (P->tempo >= 0)  glUniform1f(P->tempo, nv_tempo_viva);
  if (P->reg0 >= 0 && (!(P->cacheIni & PCACHE_REG) || memcmp(P->regAtual, nv_ambiente_viva, sizeof P->regAtual))) {
    glUniform3fv(P->reg0, 1, nv_ambiente_viva[0]);
    glUniform3fv(P->reg1, 1, nv_ambiente_viva[1]);
    glUniform3fv(P->reg2, 1, nv_ambiente_viva[2]);
    glUniform3fv(P->reg3, 1, nv_ambiente_viva[3]);
    memcpy(P->regAtual, nv_ambiente_viva, sizeof P->regAtual); P->cacheIni |= PCACHE_REG;
  }
  if (P->vaza >= 0) {
    float v = nv_ambiente_forca > 0.001f ? 1.0f : 0.0f;
    if (!(P->cacheIni & PCACHE_VAZA) || P->vazaAtual != v) {
      glUniform1f(P->vaza, v);
      P->vazaAtual = v; P->cacheIni |= PCACHE_VAZA;
    }
  }
  if (P->din >= 0)    glUniform4f(P->din, din[0], din[1], din[2], din[3]);
  if (P->g4p >= 0 || P->rampa >= 0) {   // os enxutos do degrade trocam uG4p por uRampa
    for (int i = 0; i < 4; i++) if (P->g4c[i] >= 0) glUniform4fv(P->g4c[i], 1, gfxG4c[i]);
    if (P->g4p >= 0) glUniform4fv(P->g4p, 1, gfxG4p);
    if (P->g4q >= 0) { glUniform4fv(P->g4q, 1, gfxG4q); glUniform4fv(P->g4d, 4, gfxG4d[0]); }
  }
  if (P->rampa >= 0) glUniform4fv(P->rampa, 4, gfxRampa[0]);
  if (duplo) {
    glUniform1f(P->texAspB, camAspB);
    glUniform1f(P->alfaB, camAlfaB * gfx_opacidade_grupo);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, camTexB);
    glActiveTexture(GL_TEXTURE0);
  }
  if (P->ambOn >= 0) {
    glUniform1f(P->ambOn, comAmb || veuAmb ? 1.0f : 0.0f);
    if (comAmb || veuAmb) {
      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_2D, ambFonte);
      glActiveTexture(GL_TEXTURE0);
    }
  }
  // Altura em pixels do ALVO (o layout e 1920x1080; em retina ou num snapshot
  // o alvo tem outro tamanho): a rampa de borda do SDF mede 1 px dele.
  //
  // RETANGULO DE CANTO VIVO (raio 0) FICA COMO ERA: borda no pixel, sem
  // margem nem rampa (uAlt enorme = degrau). Fio de 1 px, ponteiro de
  // relogio e divisoria caem em posicao fracionaria; com a rampa eles viram
  // duas linhas a meia forca — borrados. So a curva precisa de antialias.
  // Os dois valores ficam em cache por programa: fileira de cartoes iguais
  // nao repete a chamada.
  if (P->tela >= 0 && (P->telaAtual[0] != uTelaW || P->telaAtual[1] != uTelaH)) {
    glUniform2f(P->tela, uTelaW, uTelaH);
    P->telaAtual[0] = uTelaW; P->telaAtual[1] = uTelaH;
  }
  { float alt = r.h * (miniAtiva ? miniEsc : (float)telaH / NV_TELA_H), mg = 0.0f;
    if (PRECISA[modo].sdf) {
      if (raio > 0.0f) mg = 1.0f; else alt = 8192.0f;
    }
    if (P->alt >= 0 && alt != P->altAtual) { glUniform1f(P->alt, alt); P->altAtual = alt; }
    if (P->margem >= 0 && mg != P->margemAtual) { glUniform1f(P->margem, mg); P->margemAtual = mg; } }
  if (P->giro >= 0) {
    float g[4], v[4];
    giroUniformes(g, v);
    if (memcmp(P->giroAtual, g, sizeof g)) {
      glUniform4f(P->giro, g[0], g[1], g[2], g[3]);
      memcpy(P->giroAtual, g, sizeof g);
    }
    if (P->vira >= 0 && memcmp(P->viraAtual, v, sizeof v)) {
      glUniform4f(P->vira, v[0], v[1], v[2], v[3]);
      memcpy(P->viraAtual, v, sizeof v);
    }
  }
  if (P->sub >= 0 && memcmp(P->subAtual, subAtual, sizeof subAtual)) {
    glUniform4f(P->sub, subAtual[0], subAtual[1], subAtual[2], subAtual[3]);
    memcpy(P->subAtual, subAtual, sizeof subAtual);
  }
  if (P->azul >= 0) {
    float d = ajustes_suavizar_degrades();
    azulLigar(azulVivo && !miniAtiva && !snapAtivo ? (int)(azulQuadro & 3u) : 0);
    glUniform1f(P->dose, d == 0.0f ? 0.0f : (1.0f + 0.5f * d) / 255.0f);
  }
  if (P->origemRuido >= 0 && P->origemRuidoAtual != folhaRuidoX) {
    glUniform1f(P->origemRuido, folhaRuidoX);
    P->origemRuidoAtual = folhaRuidoX;
  }
  if (P->dither >= 0) {
    float amplitude = ajustes_suavizar_degrades();
    if (P->ditherAtual != amplitude) {
      P->ditherAtual = amplitude;
      glUniform1f(P->dither, amplitude);
    }
  }
  if (P->leve >= 0 && (float)efeitosLeves != P->leveAtual) {
    P->leveAtual = (float)efeitosLeves;
    glUniform1f(P->leve, P->leveAtual);
  }
  if (P->cor >= 0)    glUniform4f(P->cor, cr, cg, cb, ca * gfx_opacidade_grupo);
  if (modo == GFX_VIDRO) vidroAplicar(P, r);
  if (tex && tex != texAtual) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    texAtual = tex;
    gfx_n_bind++;
  }
  { int semMistura = (comAmb || opaco) && blendLigado;
    if (semMistura) glDisable(GL_BLEND);
    if (perftv_enabled) {
      perftv_blur += modo == GFX_BLUR;
      perftv_glass += modo == GFX_VIDRO;
    }
    if (miolo) desenharMiolo(P, r, raio);
    else glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    if (semMistura) glEnable(GL_BLEND); }
  if (comAmb || veuAmb) {
    // Solta a luz da unidade 1: ela volta a ser ALVO em gfx_ambiente_preparar,
    // e alvo ligado a uma unidade e o laco que o GLES deixa indefinido.
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
  }
  ambIntacta = 0;
#ifdef NV_PERF_FINO
  gfx_ms_rect += (double)(SDL_GetPerformanceCounter() - t0) * gfxFreqMs;
#endif
  // O destaque nao chegou ao pe da tela: o fundo da Dinamica no resto.
  if (dinResto >= 0.0f) {
    memcpy(dinPend, din, sizeof dinPend);
    dinPintar(dinResto);
  }
}

#define LOTE_UV \
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n" \
  "varying highp vec2 vUv;\n" \
  "#else\n" \
  "varying mediump vec2 vUv;\n" \
  "#endif\n"

static const char *LOTE_VS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "attribute vec2 aPos;\n"
  "attribute vec2 aUv;\n"
  LOTE_UV
  "uniform vec2 uTela;\n"
  "uniform vec4 uGiro;\n"
  "uniform vec4 uVira;\n"
  "void main(){\n"
  "  vUv = aUv;\n"
  "  vec2 dg = aPos - uGiro.zw;\n"
  "  vec2 p = uGiro.zw + vec2(dg.x*uGiro.x - dg.y*uGiro.y, dg.x*uGiro.y + dg.y*uGiro.x);\n"
  "  vec2 dv = p - uVira.xy;\n"
  "  float w = 1.0 + dv.x*uVira.w;\n"
  "  p = uVira.xy + vec2(dv.x + dv.x*uVira.z, dv.y) / w;\n"
  "  gl_Position = vec4((p.x/uTela.x*2.0-1.0)*w, (1.0-p.y/uTela.y*2.0)*w, 0.0, w);\n"
  "}\n";

static const char *LOTE_FS =
  NV_GLSL_PREFIXO
  LOTE_UV
  "uniform sampler2D uTex;\n"
  "uniform vec4 uCor;\n"
  "uniform float uFoco;\n"
  "void main(){\n"
  "  vec4 g = texture2D(uTex, vUv);\n"
  "  gl_FragColor = vec4(g.rgb * uCor.rgb * (1.0 - uFoco), g.a * uCor.a);\n"
  "}\n";

#undef LOTE_UV

int gfx_texto_lote_falhou(void) { return loteFalhou; }

void gfx_texto_lote_forcar_falha(int falhar) {
  if (falhar && loteProg) {
    glDeleteProgram(loteProg);
    loteProg = 0;
  }
  loteFalhou = falhar ? 1 : 0;
}

static int loteMontar(void) {
  if (loteProg) return 1;
  if (loteFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, LOTE_VS);
  GLuint fs = compila(GL_FRAGMENT_SHADER, LOTE_FS);
  GLuint p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos");
  glBindAttribLocation(p, 1, "aUv");
  linkOcorreu = 1;
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs);
  glDeleteShader(fs);
  if (!ok) {
    char log[700];
    glGetProgramInfoLog(p, 700, NULL, log);
    printf("gfx link lote texto: %s\n", log);
    glDeleteProgram(p);
    loteFalhou = 1;
    return 0;
  }
  loteProg = p;
  loteTela = glGetUniformLocation(p, "uTela");
  loteGiro = glGetUniformLocation(p, "uGiro");
  loteVira = glGetUniformLocation(p, "uVira");
  loteTex  = glGetUniformLocation(p, "uTex");
  loteCor  = glGetUniformLocation(p, "uCor");
  loteFoco = glGetUniformLocation(p, "uFoco");
  glUseProgram(p);
  glUniform1i(loteTex, 0);
  progAtual = -1;
  loteCacheLimpar();
  if (!loteVbo) glGenBuffers(1, &loteVbo);
  return 1;
}

int gfx_texto_lote(GLuint tex, const GfxGlifoQuad *quads, int nQuads,
                   GfxRect bounds, float cr, float cg, float cb, float ca) {
  if (!tex || !quads || nQuads <= 0) return 1;
  if (ca <= 0.0f || gfx_opacidade_grupo <= 0.0f) return 1;
  if (gfx_modos_desligados && ((gfx_modos_desligados >> (unsigned)GFX_TEXTO) & 1ull)) return 1;
  if (gfx_osd_mult < 0.999f) {
    cr *= gfx_osd_mult; cg *= gfx_osd_mult; cb *= gfx_osd_mult;
  }
  float foco = 1.0f - gfx_hdr_ui;
  GFX_TR_RECT(bounds.x, bounds.y, bounds.w, bounds.h);
  if (escAtiva != 1.0f) {
    bounds.x *= escAtiva; bounds.y *= escAtiva;
    bounds.w *= escAtiva; bounds.h *= escAtiva;
  }
  if (gfx_cortar_invisiveis && !giroOn && !miniAtiva && fillGpuArea(bounds, subAtual) == 0.0) return 1;
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  if (!loteMontar()) return 0;

  unsigned qh = 0;
  if (vidroColetaAtiva()) {
    qh = 2166136261u;
    for (int i = 0; i < nQuads; i++) {
      const float *fp = &quads[i].x;
      for (size_t k = 0; k < sizeof quads[i] / sizeof(float); k++) {
        uint32_t u;
        memcpy(&u, fp + k, sizeof u);
        qh = (qh ^ u) * 16777619u;
      }
    }
  }
  gfx_n_rect++;
  gfx_n_text++;
  vidroDesenho(bounds, tex, GFX_TEXTO, foco,
               (float)(qh & 65535u), (float)((qh >> 16) & 65535u),
               0.0f, cr, cg, cb, ca, 0);
  {
    float area = (bounds.w * bounds.h) / (NV_TELA_W * NV_TELA_H);
    gfx_fill += area;
    gfx_fill_modo[GFX_TEXTO] += area;
    float x0 = bounds.x < 0.0f ? 0.0f : bounds.x;
    float y0 = bounds.y < 0.0f ? 0.0f : bounds.y;
    float x1 = bounds.x + bounds.w > NV_TELA_W ? NV_TELA_W : bounds.x + bounds.w;
    float y1 = bounds.y + bounds.h > NV_TELA_H ? NV_TELA_H : bounds.y + bounds.h;
    if (x1 > x0 && y1 > y0)
      gfx_fill_vis += (double)((x1 - x0) * (y1 - y0)) / (NV_TELA_W * NV_TELA_H);
  }
  if (!miniAtiva) {
    double ag = fillGpuArea(bounds, subAtual);
    gfx_fill_gpu += ag;
    if (blendLigado) gfx_fill_gpu_mist += ag;
  }

  if (progAtual != -2) {
    glUseProgram(loteProg);
    progAtual = -2;
    gfx_n_prog++;
  }
  if (!loteUniformesProntos || loteTelaAnt[0] != uTelaW || loteTelaAnt[1] != uTelaH) {
    glUniform2f(loteTela, uTelaW, uTelaH);
    loteTelaAnt[0] = uTelaW; loteTelaAnt[1] = uTelaH;
  }
  {
    float g[4], v[4];
    giroUniformes(g, v);
    if (!loteUniformesProntos || memcmp(loteGAnt, g, sizeof g)) {
      glUniform4f(loteGiro, g[0], g[1], g[2], g[3]);
      memcpy(loteGAnt, g, sizeof g);
    }
    if (!loteUniformesProntos || memcmp(loteVAnt, v, sizeof v)) {
      glUniform4f(loteVira, v[0], v[1], v[2], v[3]);
      memcpy(loteVAnt, v, sizeof v);
    }
  }
  { float cor[4] = { cr, cg, cb, ca * gfx_opacidade_grupo };
    if (!loteUniformesProntos || memcmp(loteCorAnt, cor, sizeof cor)) {
      glUniform4f(loteCor, cor[0], cor[1], cor[2], cor[3]);
      memcpy(loteCorAnt, cor, sizeof cor);
    }
    if (!loteUniformesProntos || loteFocoAnt != foco) {
      glUniform1f(loteFoco, foco);
      loteFocoAnt = foco;
    }
    loteUniformesProntos = 1; }
  if (tex != texAtual) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    texAtual = tex;
    gfx_n_bind++;
  }

  glBindBuffer(GL_ARRAY_BUFFER, loteVbo);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat),
                        (const void *)(2 * sizeof(GLfloat)));

  {
    GLfloat verts[256 * 6 * 4];
    int off = 0;
    while (off < nQuads) {
      int chunk = nQuads - off;
      if (chunk > 256) chunk = 256;
      int nv = 0;
      for (int i = 0; i < chunk; i++) {
        GfxGlifoQuad q = quads[off + i];
        gfxCascRef = quads[0].y;   // os glifos da linha andam juntos
        GFX_TR_RECT(q.x, q.y, q.w, q.h);
        gfxCascRef = -1.0f;
        if (escAtiva != 1.0f) {
          q.x *= escAtiva; q.y *= escAtiva;
          q.w *= escAtiva; q.h *= escAtiva;
        }
        if (q.w <= 0.0f || q.h <= 0.0f) continue;
        float x0 = q.x, y0 = q.y, x1 = q.x + q.w, y1 = q.y + q.h;
        GLfloat *d = verts + nv * 4;
        d[0] = x0; d[1] = y0; d[2] = q.u0; d[3] = q.v0;
        d[4] = x1; d[5] = y0; d[6] = q.u1; d[7] = q.v0;
        d[8] = x0; d[9] = y1; d[10] = q.u0; d[11] = q.v1;
        d[12] = x1; d[13] = y0; d[14] = q.u1; d[15] = q.v0;
        d[16] = x1; d[17] = y1; d[18] = q.u1; d[19] = q.v1;
        d[20] = x0; d[21] = y1; d[22] = q.u0; d[23] = q.v1;
        nv += 6;
      }
      if (nv > 0) {
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(nv * 4 * (int)sizeof(GLfloat)),
                     verts, GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, nv);
      }
      off += chunk;
    }
  }

  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
  return 1;
}

// --- FLUXO 04 · D8-11..14: o fluxo de luz do Sense (sense-personal-stream-v1)
// Porte do shader da prancha (NEYGp/shaders/sense-personal-stream-v1.glsl):
// o UV vem do proprio retangulo (v = 0 no topo, o "y = 1 - uv.y" do canvas),
// nao do gl_FragCoord, e um canto arredondado em pixels recorta a forma.
// field 0 = cabecalho (cor com alfa); 1 = preenchimento opaco do campo.
static GLuint fluxoProg, fluxoVbo;
static GLint fluxoTela, fluxoTam, fluxoRaio, fluxoT, fluxoField, fluxoAlfa;
static int fluxoFalhou;
static const char *FLUXO_VS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "attribute vec2 aPos;\nattribute vec2 aUv;\nvarying vec2 vUv;\n"
  "uniform vec2 uTela;\n"
  "void main(){ vUv = aUv; gl_Position = vec4(aPos.x/uTela.x*2.0-1.0, 1.0-aPos.y/uTela.y*2.0, 0.0, 1.0); }\n";
static const char *FLUXO_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\n"
  "uniform vec2 uTam;\nuniform float uRaio;\nuniform float uT;\nuniform float uField;\nuniform float uAlfa;\n"
  "void main(){\n"
  "float x=vUv.x,y=vUv.y,t=uT;\n"
  "vec2 p=vUv*uTam; vec2 q=abs(p-uTam*0.5)-(uTam*0.5-vec2(uRaio));\n"
  "float sd=length(max(q,0.0))+min(max(q.x,q.y),0.0)-uRaio; float m=clamp(0.5-sd,0.0,1.0);\n"
  "if(uField>5.5){\n"
  "vec2 pw=(vec2(x,1.0-y)-.5)*vec2(526.,16.); float k=floor(pw.x/8.+.5); float xx=k*8.; float u=xx/263.;\n"
  "float fd=1.-smoothstep(.66,.94,abs(u)); float pu=.5+.5*cos(6.2831853*t/3.2-6.*u);\n"
  "float yy=1.7*sin(8.*u-1.963495*t)*fd; float rr=.8+.75*pu; float dd=length(vec2(pw.x-xx,pw.y-yy));\n"
  "float ed=max(.55,263./uTam.x); float co=1.-smoothstep(rr-ed,rr+ed,dd); float li=exp(-.017*(pw.y-yy)*(pw.y-yy));\n"
  "vec3 ti=mix(vec3(.41,.53,1.),vec3(.77,.85,1.),.26+.65*pu); float al=fd*(co*(.42+.52*pu)+li*.085);\n"
  "gl_FragColor=vec4(ti,min(1.,al)*uAlfa); return;}\n"
  "if(uField>4.5){\n"
  "vec2 p=(vec2(x,1.0-y)-.5)*2.; vec2 q=abs(p); float d=length(q-vec2(1.01))-1.; d=max(d,length(p)-.898);\n"
  "float aa=2.6/uTam.y; float a=1.-smoothstep(-aa,aa,d); float h=.16*exp(-3.7*dot(p,p));\n"
  "vec3 col=mix(vec3(.41,.51,1.),vec3(.83,.93,1.),clamp(.56+.42*p.y-.34*p.x,0.,1.));\n"
  "gl_FragColor=vec4(col,(a+h*(1.-a))*uAlfa); return;}\n"
  "if(uField>3.5){\n"
  "vec2 uv=vec2(x,1.0-y)-.5; float s=t;\n"
  "uv.x+=.14*sin(4.6*uv.y+s)+.07*cos(5.*uv.x-s*.76);\n"
  "uv.y+=.21*sin(4.5*uv.x-s*.87)+.11*cos(3.9*uv.y+s);\n"
  "float z=4.6*uv.x+1.45*uv.y+s+.76*sin(3.6*uv.y-s*.66);\n"
  "vec3 bl=vec3(.15,.38,1.),sk=vec3(.05,.82,.96),ir=vec3(.58,.27,1.),pk=vec3(1.,.26,.63);\n"
  "vec3 pg=mix(bl,ir,.5+.5*sin(z));\n"
  "pg=mix(pg,pk,.94*smoothstep(-.78,1.,cos(z+.85*sin(s*.65))));\n"
  "pg=mix(pg,sk,.98*smoothstep(-.74,1.,sin(z-1.28+.54*cos(s*.7))));\n"
  "float li=.77+.29*smoothstep(.17,.5,abs(y-.5));\n"
  "vec3 ti=pg*li+vec3(.028,.018,.067);\n"
  "float lu=dot(ti,vec3(.213,.715,.072));\n"
  "ti*=mix(min(1.,.39/max(.001,lu)),1.,smoothstep(.18,.46,abs(y-.5)));\n"
  "gl_FragColor=vec4(ti,m*uAlfa); return;}\n"
  "if(uField>1.5){\n"
  "float k=x*6.283185; float w=.5+.5*sin(t*.63-k*.75);\n"
  "vec3 hue=mix(vec3(.19,.56,1.),vec3(.53,.32,1.),.5+.5*sin(k-t*.61));\n"
  "hue=mix(hue,vec3(1.,.32,.71),pow(.5+.5*cos(k*1.36-t*.7),3.)*.92);\n"
  "hue=mix(hue,vec3(.14,.88,.99),pow(.5+.5*sin(k*.88+t*.6),4.));\n"
  "float d=abs(y-.78-.07*sin(k*1.25+t)-.06*cos(k*2.-t*.87));\n"
  "float e=abs(y-.76-.085*cos(k*.96-t*.67)-.03*sin(k*2.4+t));\n"
  "float silk=.38*exp(-24.*d)+.24*exp(-15.*e)+.33*exp(-7.*d)+.28*exp(-6.*e)+.21*exp(-92.*d)+.1*exp(-68.*e);\n"
  "float mask=smoothstep(0.,.15,x)*(1.-smoothstep(.78,1.,x))*(1.-smoothstep(.84,1.,y))*smoothstep(.52,.77,y);\n"
  "float lz=clamp(mask*silk*(.55+.45*w),0.,1.);\n"
  "if(uField<2.5){ gl_FragColor=vec4(hue+.065*vec3(.8,.9,1.),lz*m*uAlfa); return; }\n"
  "float py=p.y, cy=uTam.y-7.0;\n"
  "float o1=2.0*sin(k*.9+t*.8), o2=2.0*cos(k*1.3-t*.7);\n"
  "float b1=exp(-pow((py-cy-o1)/3.2,2.)), b2=exp(-pow((py-cy-o2)/4.4,2.))*.7;\n"
  "float ponta=smoothstep(0.,.12,x)*(1.-smoothstep(.88,1.,x));\n"
  "float faixa=step(uTam.y-12.0,py)*ponta*clamp(b1+b2,0.,1.);\n"
  "gl_FragColor=vec4(hue,faixa*m*uAlfa); return;}\n"
  "float z=5.4*x+1.4*sin(4.*y+.72*t)+.95*sin(3.*x-t)+t*.58;\n"
  "vec3 blue=vec3(.18,.47,1.),mint=vec3(.09,.89,1.),pink=vec3(1.,.29,.65),iris=vec3(.61,.36,1.);\n"
  "vec3 col=mix(blue,iris,.5+.5*cos(z));\n"
  "col=mix(col,mint,.85*smoothstep(.02,1.,sin(z+.36*cos(t))));\n"
  "col=mix(col,pink,.91*smoothstep(.18,1.,sin(z-2.99)));\n"
  "if(uField>.5){\n"
  "float r=x*4.6+1.15*sin(3.3*y+1.45*t)+.62*cos(4.3*x-t)-1.5*t;\n"
  "col=mix(blue,iris,.5+.5*sin(r));\n"
  "col=mix(col,mint,.8*smoothstep(-.3,1.,cos(r+.7)));\n"
  "col=mix(col,pink,.83*smoothstep(-.1,1.,cos(r-2.45)));\n"
  "float k=.36+.23*smoothstep(.24,.52,abs(y-.5))+.16*x*x;\n"
  "gl_FragColor=vec4(vec3(.038,.052,.136)+col*k,m*uAlfa);\n"
  "}else{\n"
  "float a=.48+.10*sin(7.*x+t)+.075*cos(x*9.-.85*t);\n"
  "float b=.46+.15*sin(x*6.-t*.72)+.045*sin(x*13.+t);\n"
  "float f=0.;\n"
  "for(int i=0;i<12;i++){ float kk=float(i)/11.; float line=mix(a,b,kk)+.035*sin(kk*3.14)*sin(x*10.+t);\n"
  "  float d=abs(y-line); f+=.078*exp(-d*164.)+.025*exp(-d*21.); }\n"
  "float g=exp(-abs(y-a)*6.5)*.19;\n"
  "float al=(g+f)*smoothstep(.42,.86,x)+.10*(1.-y);\n"
  "al=clamp(al,0.,.94)*(1.-smoothstep(.75,1.,y));\n"
  "gl_FragColor=vec4(col,al*m*uAlfa);\n"
  "}\n}\n";
static int fluxoMontar(void) {
  if (fluxoProg) return 1;
  if (fluxoFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS);
  GLuint fs = compila(GL_FRAGMENT_SHADER, FLUXO_FS);
  GLuint p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs); glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv");
  linkOcorreu = 1;
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs); glDeleteShader(fs);
  if (!ok) {
    char log[700];
    glGetProgramInfoLog(p, 700, NULL, log);
    printf("gfx link fluxo sense: %s\n", log);
    glDeleteProgram(p);
    fluxoFalhou = 1;
    return 0;
  }
  fluxoProg = p;
  fluxoTela = glGetUniformLocation(p, "uTela");
  fluxoTam = glGetUniformLocation(p, "uTam");
  fluxoRaio = glGetUniformLocation(p, "uRaio");
  fluxoT = glGetUniformLocation(p, "uT");
  fluxoField = glGetUniformLocation(p, "uField");
  fluxoAlfa = glGetUniformLocation(p, "uAlfa");
  progAtual = -1;
  if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  return 1;
}
int gfx_sense_fluxo(GfxRect r, float raioPx, float fase, int field, float a) {
  float raio = raioPx;
  if (a <= 0.001f || gfx_opacidade_grupo <= 0.0f || r.w < 1.0f || r.h < 1.0f) return 1;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; raio *= escAtiva; }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  if (!fluxoMontar()) return 0;
  gfx_n_rect++;
  glUseProgram(fluxoProg);
  progAtual = -1;
  gfx_n_prog++;
  glUniform2f(fluxoTela, uTelaW, uTelaH);
  glUniform2f(fluxoTam, r.w, r.h);
  glUniform1f(fluxoRaio, raio);
  glUniform1f(fluxoT, fase);
  glUniform1f(fluxoField, (float)field);
  glUniform1f(fluxoAlfa, a * gfx_opacidade_grupo);
  glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  { float x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    GLfloat v[24] = { x0, y0, 0, 0,  x1, y0, 1, 0,  x0, y1, 0, 1,
                      x1, y0, 1, 0,  x1, y1, 1, 1,  x0, y1, 0, 1 };
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof v, v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6); }
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
  return 1;
}

// --- VEU DE PERFIS: fitas em malha -----------------------------------------
// O raster de 320x180 (p8_veu.c) ficava com a fita em degraus de 6 px. Aqui
// cada fita e uma tira que so cobre a propria area, e o fragmento tira a borda
// da distancia em pixels. Soma na cor e preserva o alfa do destino.
static GLuint veuFitaProg, veuFitaVbo;
static GLint veuFitaTela, veuFitaRet, veuFitaCor, veuFitaLinha, veuFitaModo, veuFitaAlfa;
static int veuFitaFalhou;
static const char *VEU_FITA_VS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "attribute vec2 aPos;\nattribute vec4 aDado;\nattribute float aInc;\n"
  "varying vec4 vDado;\nvarying vec3 vUv;\n"
  "uniform vec2 uTela;\nuniform vec4 uRet;\n"
  "void main(){ vDado = aDado; vUv = vec3(aPos, aInc); vec2 p = uRet.xy + aPos*uRet.zw;\n"
  "  gl_Position = vec4(p.x/uTela.x*2.0-1.0, 1.0-p.y/uTela.y*2.0, 0.0, 1.0); }\n";
static const char *VEU_FITA_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n#endif\n"
  "varying vec4 vDado;\nvarying vec3 vUv;\n"
  "uniform vec4 uRet;\nuniform vec3 uCor;\nuniform float uLinha;\nuniform float uModo;\nuniform float uAlfa;\n"
  "void main(){\n"
  "  float w = 0.0;\n"
  "  if (uModo > 1.5) w = vDado.z*clamp(vDado.y + 0.5 - abs(vDado.x), 0.0, 1.0);\n"
  "  else if (uModo > 0.5) { w = max(0.0, 1.0 - dot(vDado.xy, vDado.xy)); w = w*w*vDado.z; }\n"
  "  else {\n"
  "    float px = abs(vDado.x)*uRet.w*vUv.z, vao = abs(vDado.y)*uRet.w;\n"
  "    float q = vDado.x/(abs(vDado.y) < 0.001 ? 0.001 : vDado.y);\n"
  "    if (q >= 0.0 && q < 1.0) {\n"
  "      vec3 z = vec3(0.10, 0.29, 0.62);\n"
  "      vec3 fio = max(vec3(0.0), 1.0 - abs(vec3(q) - z)*vao);\n"
  "      w = (1.0-q)*(1.0-q)*vDado.w*min(px + 0.5, 1.0) + 0.10*vDado.z*dot(1.0 - z, fio);\n"
  "    }\n"
  "    w += uLinha*vDado.z*max(0.0, 1.0 - px/1.5);\n"
  // Mesma mascara eliptica do raster (centro 50%, 42%).
  "    float r = length(vec2((vUv.x-0.5)*1.41421, (vUv.y-0.42)*1.2192));\n"
  "    w *= r < 0.49 ? 0.6 + 0.4*clamp((r-0.05)/0.44, 0.0, 1.0) : 1.0 - 0.6*clamp((r-0.49)/0.38, 0.0, 1.0);\n"
  "  }\n"
  "  float n = fract(52.9829189*fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5;\n"
  "  gl_FragColor = vec4(uCor*(w*uAlfa) + (w > 0.0 ? n/255.0 : 0.0), 1.0);\n"
  "}\n";
int gfx_veu_pronto(void) {
  if (veuFitaProg) return 1;
  if (veuFitaFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, VEU_FITA_VS);
  GLuint fs = compila(GL_FRAGMENT_SHADER, VEU_FITA_FS);
  GLuint p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs); glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aDado"); glBindAttribLocation(p, 2, "aInc");
  linkOcorreu = 1;
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs); glDeleteShader(fs);
  if (!ok) {
    char log[700];
    glGetProgramInfoLog(p, 700, NULL, log);
    printf("gfx link fitas do veu: %s\n", log);
    glDeleteProgram(p);
    veuFitaFalhou = 1;
    return 0;
  }
  veuFitaProg = p;
  veuFitaTela = glGetUniformLocation(p, "uTela");
  veuFitaRet = glGetUniformLocation(p, "uRet");
  veuFitaCor = glGetUniformLocation(p, "uCor");
  veuFitaLinha = glGetUniformLocation(p, "uLinha");
  veuFitaModo = glGetUniformLocation(p, "uModo");
  veuFitaAlfa = glGetUniformLocation(p, "uAlfa");
  progAtual = -1;
  if (!veuFitaVbo) glGenBuffers(1, &veuFitaVbo);
  return 1;
}
int gfx_veu_malha(GfxRect r, const GfxVeuVert *v, int n, int modo,
                  const float cor[3], float linha, float a) {
  const GLsizei passo = (GLsizei)sizeof(GfxVeuVert);
  if (a <= 0.001f || gfx_opacidade_grupo <= 0.0f || n < 3) return 1;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  if (!gfx_veu_pronto()) return 0;
  gfx_n_rect++;
  glUseProgram(veuFitaProg);
  progAtual = -1;
  gfx_n_prog++;
  gfxBlend(1);
  glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
  glUniform2f(veuFitaTela, uTelaW, uTelaH);
  glUniform4f(veuFitaRet, r.x, r.y, r.w, r.h);
  glUniform3f(veuFitaCor, cor[0] / 255.0f, cor[1] / 255.0f, cor[2] / 255.0f);
  glUniform1f(veuFitaLinha, linha);
  glUniform1f(veuFitaModo, (float)modo);
  glUniform1f(veuFitaAlfa, a * gfx_opacidade_grupo);
  glBindBuffer(GL_ARRAY_BUFFER, veuFitaVbo);
  glEnableVertexAttribArray(1);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, passo, (const void *)offsetof(GfxVeuVert, x));
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, passo, (const void *)offsetof(GfxVeuVert, d));
  glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, passo, (const void *)offsetof(GfxVeuVert, inc));
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)n * passo, v, GL_STREAM_DRAW);
  glDrawArrays(modo == 1 ? GL_TRIANGLES : GL_TRIANGLE_STRIP, 0, n);
  glDisableVertexAttribArray(2);
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  ambIntacta = 0;
  return 1;
}

// --- PREVIA DE PERFIS: a arte recortada pelo horizonte ----------------------
// A borda de cima da malha E o horizonte: o ceu nao gasta fragmento e o veu
// vivo aparece atras das montanhas. Os dois veus sao os do GFX_VITRINE (Cinema).
static GLuint cineProg;
static GLint cineTela, cineRet, cineUv, cineVeu, cineAlfa;
static int cineFalhou;
static const char *CINE_VS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "attribute vec2 aPos;\nattribute float aHz;\n"
  "varying vec2 vUv;\nvarying vec2 vTex;\nvarying float vDist;\n"
  "uniform vec2 uTela;\nuniform vec4 uRet;\nuniform vec4 uUv;\n"
  "void main(){ vUv = aPos; vTex = uUv.xy + aPos*uUv.zw; vDist = (aPos.y - aHz)*uRet.w; vec2 p = uRet.xy + aPos*uRet.zw;\n"
  "  gl_Position = vec4(p.x/uTela.x*2.0-1.0, 1.0-p.y/uTela.y*2.0, 0.0, 1.0); }\n";
static const char *CINE_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n#endif\n"
  "varying vec2 vUv;\nvarying vec2 vTex;\nvarying float vDist;\n"
  "uniform sampler2D uTex;\nuniform vec3 uVeu;\nuniform float uAlfa;\n"
  "void main(){\n"
  "  vec3 c = texture2D(uTex, vTex).rgb;\n"
  "  c = mix(c, vec3(16.0, 12.0, 11.0)/255.0, uVeu.x*max(1.0 - vUv.x/0.55, 0.0) + uVeu.y*max((vUv.x - 0.55)/0.45, 0.0));\n"
  "  c = mix(c, vec3(10.0, 9.0, 12.0)/255.0, uVeu.z*max((vUv.y - 0.25)/0.75, 0.0));\n"
  // Onde a montanha passa do topo do painel, o degrade curto evita o corte reto.
  "  float a = smoothstep(1.0, 9.0, vDist)*smoothstep(0.0, 0.14, vUv.y);\n"
  "  float n = fract(52.9829189*fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5;\n"
  "  gl_FragColor = vec4(c + n/255.0, a*uAlfa);\n"
  "}\n";
int gfx_cinema_horizonte(GfxRect r, GLuint tex, float ancora, const unsigned char *hz, int n,
                         const float veu[3], float a) {
  static GLfloat v[512 * 2 * 3];
  float ra, texAsp = gfx_tex_aspect_atual > 0.01f ? gfx_tex_aspect_atual : 16.0f / 9.0f;
  if (!tex || !hz || n < 2 || n > 512 || cineFalhou) return 0;
  if (a <= 0.001f || gfx_opacidade_grupo <= 0.0f) return 1;
  if (!cineProg) {
    GLuint vs = compila(GL_VERTEX_SHADER, CINE_VS), fs = compila(GL_FRAGMENT_SHADER, CINE_FS);
    GLuint p = glCreateProgram();
    GLint ok = 0;
    glAttachShader(p, vs); glAttachShader(p, fs);
    glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aHz");
    linkOcorreu = 1;
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    glDeleteShader(vs); glDeleteShader(fs);
    if (!ok) {
      char log[700];
      glGetProgramInfoLog(p, 700, NULL, log);
      printf("gfx link horizonte: %s\n", log);
      glDeleteProgram(p);
      cineFalhou = 1;
      return 0;
    }
    cineProg = p;
    cineTela = glGetUniformLocation(p, "uTela"); cineRet = glGetUniformLocation(p, "uRet");
    cineUv = glGetUniformLocation(p, "uUv"); cineVeu = glGetUniformLocation(p, "uVeu");
    cineAlfa = glGetUniformLocation(p, "uAlfa");
    if (!veuFitaVbo) glGenBuffers(1, &veuFitaVbo);
  }
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  gfx_n_rect++;
  glUseProgram(cineProg);
  progAtual = -1;
  gfx_n_prog++;
  gfxBlend(1);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, tex);
  glUniform1i(glGetUniformLocation(cineProg, "uTex"), 0);
  glUniform2f(cineTela, uTelaW, uTelaH);
  glUniform4f(cineRet, r.x, r.y, r.w, r.h);
  ra = r.w / r.h / texAsp;
  if (ra > 1.0f) glUniform4f(cineUv, 0.0f, ancora * (1.0f - 1.0f / ra), 1.0f, 1.0f / ra);
  else           glUniform4f(cineUv, 0.5f - 0.5f * ra, 0.0f, ra, 1.0f);
  glUniform3f(cineVeu, veu[0], veu[1], veu[2]);
  glUniform1f(cineAlfa, a * gfx_opacidade_grupo);
  for (int i = 0; i < n; i++) {
    float x = (float)i / (float)(n - 1), h = (float)hz[i] / 510.0f;
    GLfloat *q = v + i * 6;
    q[0] = x; q[1] = h; q[2] = h;
    q[3] = x; q[4] = 1.0f; q[5] = h;
  }
  glBindBuffer(GL_ARRAY_BUFFER, veuFitaVbo);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 3 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 3 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)n * 6 * sizeof(GLfloat)), v, GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 2 * n);
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
  return 1;
}

// --- FLUXO 04 · atualizacao 15/12: os cinco materiais do Sense -------------
// Porte literal de atualizacao-15-12/shaders/*.glsl. O UV e o do retangulo
// (o gl_FragCoord local do arquivo, com y de baixo para cima), `res` o tamanho
// do retangulo; a saida vem pre-multiplicada no arquivo e aqui sai dividida
// pelo alfa para a mistura SRC_ALPHA do app (mesmo pixel final).
static GLuint smatProg;
static GLint smatTela, smatRes, smatRaio, smatClock, smatStill, smatP1, smatP2, smatMat, smatAlfa;
static int smatFalhou;
static const char *SMAT_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\nuniform vec2 res;\nuniform float clockTime,still,uP1,uP2,uMat,uRaio,uAlfa;\nuniform vec4 uQ;\nuniform float uAlt;\n"
  "float smM;\n"
  "#define SM_SAIDA(c,a) vec4((c)/max((a),1e-4),clamp((a),0.0,1.0)*smM*uAlfa)\n"
  "float soft_seda(float d,float width){float v=d/width;return exp(-v*v);}\n"
  "float soft_fluido(float v){return exp(-v*v);}\n"
  "float bell_ilha(float d){return exp(-d*d);}\n"
  "void m_seda(){\n"
  "float field=uP1;\n"
  "vec2 uv=vec2(vUv.x,1.0-vUv.y);\n"
  " float x=uv.x,y=1.-uv.y,t=clockTime*(1.-still)*.27;\n"
  " float a=.46+.103*sin(6.4*x+t)+.049*cos(10.*x-.74*t);\n"
  " float b=.47+.14*sin(6.8*x-.83*t+.8)+.035*cos(11.*x+t);\n"
  " float u=x+.095*sin(t+2.2*y)+.045*sin(7.*x-.61*t);\n"
  " vec3 cyan=vec3(.08,.79,1.),blue=vec3(.16,.38,.99),violet=vec3(.58,.29,1.),rose=vec3(.99,.24,.62);\n"
  " vec3 color=mix(blue,violet,smoothstep(.05,.44,u));\n"
  " color=mix(color,rose,.9*soft_seda(u-.66,.16));\n"
  " color=mix(color,cyan,smoothstep(.71,1.04,u));\n"
  " float drape=soft_seda(y-a,.15)*.21+soft_seda(y-b,.082)*.17+soft_seda(y-a,.024)*.115;\n"
  " float alpha=(.18*soft_seda(y-.18,.46)+drape*smoothstep(.34,.86,x))*(1.-smoothstep(.62,.98,y));\n"
  " if(field>.5){\n"
  "  float wave=.5+.32*sin(5.*x+t)+.14*sin(7.*x-.8*t);\n"
  "  color=mix(cyan,violet,smoothstep(-.05,.42,u));\n"
  "  color=mix(color,rose,.73*soft_seda(u-.75,.24));\n"
  "  alpha=.21+.14*soft_seda(y-wave,.4)+.13*abs(y*2.-1.)+.06*x;\n"
  " }\n"
  " gl_FragColor=SM_SAIDA(color*alpha,alpha);\n"
  "}\n"
  "void m_fluido(){\n"
  "float phase=uP1;\n"
  "vec2 uv=vec2(vUv.x,1.0-vUv.y);\n"
  " float x=uv.x,y=uv.y;\n"
  " float t=6.2831853*(phase+(1.-still)*clockTime/5.6);\n"
  " float mask=1.-smoothstep(.43,.63,x);\n"
  " float flow=10.5*x-t;\n"
  " float lift=.5+.5*cos(flow);\n"
  " float height=.13+.21*lift+.045*sin(17.*x-2.*t);\n"
  " float fold=.05+.085*lift+.04*sin(14.*x-t+.9);\n"
  " float s=x+.093*sin(t+1.8*y)+.032*cos(flow+2.*y);\n"
  " vec3 hue=mix(vec3(.22,.82,1.),vec3(.19,.40,1.),smoothstep(.015,.23,s));\n"
  " hue=mix(hue,vec3(.61,.36,1.),smoothstep(.19,.39,s));\n"
  " hue=mix(hue,vec3(1.,.36,.68),.82*soft_fluido((s-.475)/.095));\n"
  " float halo=.17*soft_fluido((x-.085)/.14)*soft_fluido((y-.4)/.56);\n"
  " float veil=(.34+.21*lift)*soft_fluido(y/height)+.25*soft_fluido((y-fold)/.088)+.14*soft_fluido(y/.04);\n"
  " float a=mask*min(.93,.065+halo+veil);\n"
  " gl_FragColor=SM_SAIDA(hue*a,a);\n"
  "}\n"
  "void m_rim(){\n"
  "float mode=uP1;\n"
  "vec2 uv=vec2(vUv.x,1.0-vUv.y);\n"
  " float t=clockTime*.52*(1.-still);\n"
  " vec2 p=(uv-.5)*res/res.y;\n"
  " p.x-=clamp(p.x,-.5*(res.x/res.y-1.),.5*(res.x/res.y-1.));\n"
  " float d=(.5-length(p))*64.;\n"
  " float edge=1.-smoothstep(.8,1.8,d);\n"
  " float phase=uv.x*5.3+uv.y*.86+t;\n"
  " float u=.5+.5*cos(phase);\n"
  " vec3 hue=mix(vec3(.21,.82,1.),vec3(.57,.41,1.),smoothstep(.02,.58,u));\n"
  " hue=mix(hue,vec3(1.,.34,.72),smoothstep(.58,1.,u));\n"
  " float a=edge*(.46+.36*pow(.5+.5*sin(phase*1.6-t*.4),3.));\n"
  " if(mode>.5){\n"
  "  float wave=.5+.26*sin(uv.x*5.6-1.7*t)+.12*cos(uv.x*8.+t);\n"
  "  float v=uv.y-wave;\n"
  "  float wash=.16+.22*exp(-8.*v*v)+.075*uv.x;\n"
  "  if(mode<1.5)wash*=.72+.28*cos(1.9*t-3.*uv.x);\n"
  "  a=max(a,wash);\n"
  " }\n"
  " gl_FragColor=SM_SAIDA(hue*a,a);\n"
  "}\n"
  "void m_ilha(){\n"
  "float state=uP1,variant=uP2;\n"
  "vec2 uv=vec2(vUv.x,1.0-vUv.y);\n"
  " float t=clockTime*.52*(1.-still);\n"
  " float x=uv.x,y=uv.y;\n"
  " float w=res.x/res.y;\n"
  " vec2 p=(uv-.5)*vec2(w,1.);\n"
  " p.x-=clamp(p.x,.5-.5*w,.5*w-.5);\n"
  " float d=max(0.,.5-length(p));\n"
  " float u=x+.072*sin(t+2.*y)+.038*sin(8.*x-t);\n"
  " vec3 ice=vec3(.28,.84,1.),blue=vec3(.19,.42,1.),lilac=vec3(.59,.40,1.),pink=vec3(1.,.39,.67);\n"
  " vec3 col=mix(ice,blue,smoothstep(.01,.22,u));\n"
  " col=mix(col,lilac,smoothstep(.21,.44,u));\n"
  " col=mix(col,pink,.85*bell_ilha((u-.52)/.089));\n"
  " float mask=1.-smoothstep(.42,.65,x);\n"
  " float wave=.13+.063*sin(10.*x-t)+.045*cos(16.*x+t);\n"
  " float amplitude=.73+.22*sin(9.*x-t);\n"
  " float a=(.14+.46*bell_ilha(y/(wave+.16))+.31*bell_ilha(d/.047)*(1.-y))*amplitude+.14*bell_ilha((x-.09)/.15);\n"
  " if(variant>.5)a=(.22+.52*bell_ilha((y-.5)/.48))*bell_ilha((x-.075)/(.14+.03*sin(t)))+.06;\n"
  " if(variant>1.5)a=.88*bell_ilha(d/.035)+.23*bell_ilha(d/.145)+.045;\n"
  " if(state>.5){col=mix(ice,blue,smoothstep(0.,.44,x));a=.11+.25*bell_ilha((x-.075)/.126)+.29*bell_ilha(d/.055)*(1.-y);}\n"
  " if(state>1.5){col=vec3(.06,.85,.73);a=.23*bell_ilha((x-.072)/.135)+.085*bell_ilha(y/.25);}\n"
  " if(state>2.5){col=vec3(.55,.65,.79);a=.095*bell_ilha((x-.1)/.23);}\n"
  " a*=mask;\n"
  " gl_FragColor=SM_SAIDA(col*a,a);\n"
  "}\n"
  "void m_veu(){\n"
  "float state=uP1;\n"
  "vec2 uv=vec2(vUv.x,1.0-vUv.y);\n"
  " float t=clockTime*0.64*(1.-still);\n"
  " float x=uv.x, y=uv.y;\n"
  " float u=x+.085*sin(t+2.3*y)+.036*cos(4.4*x-.73*t);\n"
  " float crest=.46+.29*sin(6.25*x-t)+.09*cos(10.*x+.7*t);\n"
  " float fold=exp(-9.*pow(abs(y-crest),2.));\n"
  " float edge=exp(-42.*pow(abs(y-crest-.09),2.));\n"
  " vec3 aqua=vec3(.08,.75,.94), indigo=vec3(.43,.28,.99), berry=vec3(.96,.22,.64);\n"
  " vec3 hue=mix(aqua,indigo,smoothstep(.02,.45,u));\n"
  " hue=mix(hue,berry,smoothstep(.31,.71,u));\n"
  " if(state>1.5)hue=mix(vec3(.03,.85,.69),indigo,smoothstep(0.,.75,u));\n"
  " if(state>2.5)hue=vec3(.38,.49,.72);\n"
  " float fade=1.-smoothstep(.43,1.,x);\n"
  " float alpha=(.16+.25*fold+.07*edge+.06*abs(2.*y-1.))*(.12+.88*fade);\n"
  " if(state>.5)alpha*=.76;\n"
  " if(state>2.5)alpha*=.42;\n"
  " gl_FragColor=SM_SAIDA(hue*alpha,alpha);\n"
  "}\n"
  "float soft_painel(float d,float w){float v=d/w;return exp(-v*v);}\n"
  "void m_painel(){\n"
  " float px=uP1/res.x;\n"
  " float y=vUv.y*res.y*px/300.;\n"
  " if(y>1.){gl_FragColor=vec4(0.);return;}\n"
  " float x=1.-(1.-vUv.x)*uP1/760.;\n"
  " float t=clockTime*(1.-still)*.27;\n"
  " float a=.46+.103*sin(6.4*x+t)+.049*cos(10.*x-.74*t);\n"
  " float b=.47+.14*sin(6.8*x-.83*t+.8)+.035*cos(11.*x+t);\n"
  " float u=x+.095*sin(t+2.2*y)+.045*sin(7.*x-.61*t);\n"
  " vec3 cyan=vec3(.08,.79,1.),blue=vec3(.16,.38,.99),violet=vec3(.58,.29,1.),rose=vec3(.99,.24,.62);\n"
  " vec3 color=mix(blue,violet,smoothstep(.05,.44,u));\n"
  " color=mix(color,rose,.9*soft_painel(u-.66,.16));\n"
  " color=mix(color,cyan,smoothstep(.71,1.04,u));\n"
  " float drape=soft_painel(y-a,.15)*.21+soft_painel(y-b,.082)*.17+soft_painel(y-a,.024)*.115;\n"
  " float alpha=(.18*soft_painel(y-.18,.46)+drape*smoothstep(.34,.86,x))*(1.-smoothstep(.62,.98,y));\n"
  " gl_FragColor=SM_SAIDA(color*alpha,alpha);\n"
  "}\n"
  // A SEDA (shaders/painel-sense-material-v1.glsl, estilo 0): medidas em px do painel, uP1 =
  // largura, uP2 = fundo azul, uQ = fase, entrada, ativo e linha da dobra. A dobra vive nos
  // 760 px da direita. `entrada` abre a cor a partir do icone do Sense na faixa.
  "vec3 tom_pano(float u){\n"
  " vec3 c=mix(vec3(.30,.80,.98),vec3(.23,.44,.98),smoothstep(0.,.45,u));\n"
  " return mix(c,vec3(.50,.36,.96),smoothstep(.42,1.,u));\n"
  "}\n"
  "void m_pano(){\n"
  " float s=uP1/res.x,fas=uQ.x,ent=uQ.y,atv=uQ.z,fio=uQ.w;\n"
  " float px=vUv.x*uP1,y=vUv.y*res.y*s;\n"
  " float x=1.-(uP1-px)/760.;\n"
  " float noite=.92*(1.-smoothstep(120.,470.,y));\n"
  " float lado=smoothstep(.10,.98,x);\n"
  " vec3 luz=vec3(0.);\n"
  " for(int i=0;i<2;i++){\n"
  "  float k=float(i);\n"
  "  float c=mix(196.,92.,smoothstep(0.,1.,x))+k*58.-15.*sin(3.4*x+fas*.8+k*1.2)-6.*sin(6.8*x-fas*.55+k*2.1)-atv*13.*sin(5.2*x-fas*2.2+k);\n"
  "  float d=y-c;\n"
  "  float corpo=d>0.?exp(-d/(92.+k*50.)):exp(d/(9.+k*20.+34.*(1.-fio)));\n"
  "  float crista=exp(-d*d/3.0)*(1.-k)*fio;\n"
  "  float forca=(.40-.16*k)*(1.+.5*atv);\n"
  "  float bri=.70+.30*sin(4.0*x+1.7*k-fas*.6);\n"
  "  vec3 cor=tom_pano(clamp(1.02-x+.20*k+.08*sin(fas*.4+3.*x),0.,1.));\n"
  "  luz+=cor*(corpo*forca*bri+crista*.30*bri)*lado;\n"
  " }\n"
  " float r=length(vec2(px-(uP1-336.),y-66.)),R=ent*1180.;\n"
  " float porta=ent>.999?1.:1.-smoothstep(R-300.,R,r);\n"
  " float fr=(r-R+150.)/90.;\n"
  " float frente=ent>.999?0.:exp(-fr*fr)*.16*sin(3.1416*ent);\n"
  " luz=luz*porta+tom_pano(clamp(x,0.,1.))*frente;\n"
  " noite*=porta*uP2;\n"
  " vec3 azul=mix(vec3(.036,.054,.122),vec3(.044,.056,.104),smoothstep(0.,420.,y));\n"
  " vec3 l=1.-exp(-1.35*luz);\n"
  " l*=1.-smoothstep(uAlt-130.,uAlt,y); noite*=1.-smoothstep(uAlt-130.,uAlt,y);\n"
  " float al=max(l.r,max(l.g,l.b));\n"
  " float a=al+noite*(1.-al);\n"
  " vec3 c=l+azul*noite*(1.-al);\n"
  " float n=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5;\n"
  " gl_FragColor=SM_SAIDA(max(c+vec3(n/200.)*step(.004,a),0.),a);\n"
  "}\n"
  "void main(){\n"
  "vec2 p=vUv*res; vec2 q=abs(p-res*0.5)-(res*0.5-vec2(uRaio));\n"
  "float sd=length(max(q,0.0))+min(max(q.x,q.y),0.0)-uRaio; smM=clamp(0.5-sd,0.0,1.0);\n"
  "if(uMat<0.5)m_seda(); else if(uMat<1.5)m_fluido(); else if(uMat<2.5)m_rim(); else if(uMat<3.5)m_ilha(); else if(uMat<4.5)m_veu(); else if(uMat<5.5)m_painel(); else m_pano();\n"
  "}\n";

static Uint32 smatAtraso;
void gfx_sense_relogio_segurar(unsigned ms) { smatAtraso += ms; }
float gfx_sense_relogio(void) {
  // Relogio visivel compartilhado (segundos, monotonico); volta a cada ~70 min
  // para o float do shader nao perder precisao.
  return (float)((SDL_GetTicks() - smatAtraso) & (4u * 1024u * 1024u - 1u)) / 1000.0f;
}
static GLint smatQ, smatAlt;
static float smatAltV = 640.0f;
static int smatMontar(void) {
  if (smatProg) return 1;
  if (smatFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS);
  GLuint fs = compila(GL_FRAGMENT_SHADER, SMAT_FS);
  GLuint p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs); glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv");
  linkOcorreu = 1;
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs); glDeleteShader(fs);
  if (!ok) {
    char log[700];
    glGetProgramInfoLog(p, 700, NULL, log);
    printf("gfx link materiais sense: %s\n", log);
    glDeleteProgram(p);
    smatFalhou = 1;
  } else {
    smatProg = p;
    smatTela = glGetUniformLocation(p, "uTela");
    smatRes = glGetUniformLocation(p, "res");
    smatRaio = glGetUniformLocation(p, "uRaio");
    smatClock = glGetUniformLocation(p, "clockTime");
    smatStill = glGetUniformLocation(p, "still");
    smatP1 = glGetUniformLocation(p, "uP1");
    smatP2 = glGetUniformLocation(p, "uP2");
    smatMat = glGetUniformLocation(p, "uMat");
    smatAlfa = glGetUniformLocation(p, "uAlfa");
    smatQ = glGetUniformLocation(p, "uQ");
    smatAlt = glGetUniformLocation(p, "uAlt");
    progAtual = -1;
    if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  }
  return smatProg != 0;
}
static float smatPano[4] = { 1.7f, 1.0f, 0.0f, 1.0f };
int gfx_sense_material(GfxRect r, float raioPx, int mat, float still, float p1, float p2, float a) {
  float raio = raioPx;
  if (a <= 0.001f || gfx_opacidade_grupo <= 0.0f || r.w < 1.0f || r.h < 1.0f) return 1;
  if (!smatMontar()) return 0;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; raio *= escAtiva; }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  gfx_n_rect++;
  glUseProgram(smatProg);
  progAtual = -1;
  gfx_n_prog++;
  glUniform2f(smatTela, uTelaW, uTelaH);
  glUniform2f(smatRes, r.w, r.h);
  glUniform1f(smatRaio, raio);
  glUniform1f(smatClock, gfx_sense_relogio());
  glUniform1f(smatStill, still);
  glUniform1f(smatP1, p1);
  glUniform1f(smatP2, p2);
  glUniform1f(smatMat, (float)mat);
  glUniform1f(smatAlfa, a * gfx_opacidade_grupo);
  glUniform1f(smatAlt, smatAltV);
  glUniform4f(smatQ, smatPano[0], smatPano[1], smatPano[2], smatPano[3]);
  glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  { float x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    GLfloat v[24] = { x0, y0, 0, 0,  x1, y0, 1, 0,  x0, y1, 0, 1,
                      x1, y0, 1, 0,  x1, y1, 1, 1,  x0, y1, 0, 1 };
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof v, v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6); }
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
  return 1;
}

int gfx_sense_pano(GfxRect r, float raioPx, const GfxPano *p, float a) {
  smatPano[0] = p->fase; smatPano[1] = p->entra; smatPano[2] = p->ativo; smatPano[3] = p->fio; smatAltV = p->alt;
  return gfx_sense_material(r, raioPx, GFX_SM_PANO, 1.0f, p->larg, p->fundo, a);
}
// ASSADA: a cor e larga e lisa, entao a Seda sai em meia resolucao e so e refeita quando
// algum valor muda. Parada, custa uma textura.
void gfx_sense_pano_assado(GfxPanoCache *c, GfxRect r, float raioPx, const GfxPano *p, float a) {
  int w = (int)(p->larg * 0.5f), h = 320;
  if (a <= 0.001f || r.w < 1.0f) return;
  if (gfx_mini_ativo() || !gfx_mini_alvo(&c->m, w, h)) { gfx_sense_pano((GfxRect){ r.x, r.y, r.w, fminf(r.h, 640.0f) }, raioPx, p, a); return; }
  if (!c->tem || c->ctx != gfx_ctx_geracao() || memcmp(&c->p, p, sizeof *p)) {
    gfx_mini_comecar(&c->m, 0.0f, 0.0f, 0.5f);
    gfx_sense_pano((GfxRect){ 0.0f, 0.0f, p->larg, 640.0f }, 0.0f, p, 1.0f);
    gfx_mini_terminar();
    c->p = *p; c->tem = 1; c->ctx = gfx_ctx_geracao();
  }
  { GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    gfx_mini_desenhar(&c->m, (GfxRect){ r.x, r.y, r.w, 640.0f * r.w / p->larg }, raioPx, a);
    gfx_recorte_voltar(q); }
}

static const char *LUZ_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\nuniform vec2 res;\nuniform float uRaio,uAlfa,uFase,uMarca;\nuniform vec4 A,B,C,D;\n"
  "vec3 tom(float u){vec3 c=mix(vec3(.34,.88,1.),vec3(.25,.47,1.),smoothstep(0.,.40,u));return mix(c,vec3(.61,.41,1.),smoothstep(.34,.92,u));}\n"
  "void luz(){\n"
  " float s=64./res.y;vec2 p=vec2(vUv.x,1.-vUv.y)*res*s;float W=res.x*s,fase=uFase;\n"
  " float x=p.x,dx=(x-W*B.x)/max(B.y,1.),env=exp(-dx*dx)*(1.-.62*smoothstep(W-215.,W-120.,x));\n"
  " float w1=(sin(.0205*x-fase)+.42*sin(.043*x-1.62*fase+1.1))/1.42;\n"
  " float w2=(sin(.0262*x-.81*fase+2.1)+.42*sin(.0495*x-1.27*fase+.4))/1.42;\n"
  " float ya=A.x+A.y*env*(.52+.48*w1),yb=A.x+A.y*env*(.52+.48*w2)+A.z*env;\n"
  " float fio=0.,bruma=0.;\n"
  " for(int i=0;i<5;i++){float k=float(i)*.25,y=mix(ya,yb,k)+A.z*.25*env*sin(k*3.1416)*sin(.031*x+fase*.7),e=p.y-y,q=abs(k-.5)*2.;"
  "fio+=(.30+.55*q*q)*exp(-e*e/(.85+.55*k));bruma+=.085*exp(-abs(e)/4.6);}\n"
  " float topo=max(ya,yb),corpo=exp(-max(p.y-topo,0.)/5.)*(.16+.12*exp(-p.y/9.));\n"
  " float px=mix(-70.,W+70.,D.x),z=(x-px)/44.,pac=D.y*exp(-z*z);\n"
  " float cc=(x-W*B.x-58.)/19.,corte=1.-B.z*exp(-cc*cc);\n"
  " float cz=(ya-yb)/3.2,cruza=exp(-cz*cz)*smoothstep(2.,7.,A.y)*exp(-abs(p.y-ya)/4.5);\n"
  " vec3 cor=tom(clamp(x/W*1.15+.07*sin(fase*.43+x*.006),0.,1.));\n"
  " cor=mix(cor,vec3(1.,.44,.72),.62*cruza*env);cor=mix(cor,C.rgb,C.a);\n"
  " vec2 r=vec2(x-clamp(x,32.,max(32.,W-32.)),p.y-32.);float borda=max(0.,32.-length(r));\n"
  " float aro=exp(-borda*borda/1.7)*(.30+.70*exp(-p.y/17.));\n"
  " vec2 g=(p-vec2(39.,32.))/vec2(27.,25.);float halo=B.w*.34*exp(-dot(g,g));\n"
  " float l=A.w*env*(fio+bruma+corpo)+pac*(1.25*fio+bruma+.5*corpo);\n"
  " l=l*corte+halo+aro*(D.w*env*corte+.9*pac);\n"
  " l*=mix(1.,.5,smoothstep(17.,34.,p.y)*(1.-smoothstep(56.,62.,p.y)));\n"
  " float alfa=1.-exp(-1.35*l);\n"
  " vec3 saida=mix(cor,vec3(1.),.42*clamp(A.w*env*fio+pac*fio-.35,0.,1.)*(1.-.4*C.a));\n"
  " vec2 q=abs(vUv*res-res*.5)-(res*.5-vec2(uRaio));float sd=length(max(q,0.))+min(max(q.x,q.y),0.)-uRaio;\n"
  " gl_FragColor=vec4(saida,alfa*clamp(.5-sd,0.,1.)*uAlfa);\n"
  "}\n"
  "void marca(){\n"
  " vec2 p=(vec2(vUv.x,1.-vUv.y)-.5)*2.*20./17.;p/=1.+.1*A.z;\n"
  " float an=1.570796*A.x,cs=cos(an),sn=sin(an);vec2 r=mat2(cs,sn,-sn,cs)*p,m=abs(r);\n"
  " float aa=1.4*20./17./res.y,d=max(length(m-vec2(1.01+A.y))-1.,length(p)-.9);\n"
  " vec3 cor=mix(vec3(.41,.51,1.),vec3(.83,.93,1.),clamp(.56+.42*p.y-.34*p.x,0.,1.));\n"
  " gl_FragColor=vec4(cor,(1.-smoothstep(-aa,aa,d))*uAlfa);\n"
  "}\n"
  "void main(){if(uMarca>.5)marca();else luz();}\n";
static GLuint luzProg;
static int luzFalhou;
static GLint luzU[11];
static int luzMontar(void) {
  static const char *const NOME[11] = { "uTela", "res", "uRaio", "uAlfa", "uFase", "uMarca", "A", "B", "C", "D", "" };
  if (luzProg) return 1;
  if (luzFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS), fs = compila(GL_FRAGMENT_SHADER, LUZ_FS), p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs); glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv");
  linkOcorreu = 1;
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs); glDeleteShader(fs);
  if (!ok) {
    char log[700];
    glGetProgramInfoLog(p, 700, NULL, log);
    printf("gfx link luz do sense: %s\n", log);
    glDeleteProgram(p);
    luzFalhou = 1;
  } else {
    luzProg = p;
    for (int i = 0; i < 10; i++) luzU[i] = glGetUniformLocation(p, NOME[i]);
    progAtual = -1;
    if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  }
  return luzProg != 0;
}
static int luzDesenhar(GfxRect r, float raio, float marca, float fase, const float *a, const float *b, const float *c, const float *d, float op) {
  static const float ZERO[4];
  if (op <= 0.001f || gfx_opacidade_grupo <= 0.0f || r.w < 1.0f || r.h < 1.0f) return 1;
  if (!luzMontar()) return 0;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; raio *= escAtiva; }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  gfx_n_rect++;
  glUseProgram(luzProg);
  progAtual = -1;
  gfx_n_prog++;
  glUniform2f(luzU[0], uTelaW, uTelaH);
  glUniform2f(luzU[1], r.w, r.h);
  glUniform1f(luzU[2], raio);
  glUniform1f(luzU[3], op * gfx_opacidade_grupo);
  glUniform1f(luzU[4], fase);
  glUniform1f(luzU[5], marca);
  glUniform4fv(luzU[6], 1, a);
  glUniform4fv(luzU[7], 1, b ? b : ZERO);
  glUniform4fv(luzU[8], 1, c ? c : ZERO);
  glUniform4fv(luzU[9], 1, d ? d : ZERO);
  glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  { float x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    GLfloat v[24] = { x0, y0, 0, 0,  x1, y0, 1, 0,  x0, y1, 0, 1,
                      x1, y0, 1, 0,  x1, y1, 1, 1,  x0, y1, 0, 1 };
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof v, v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6); }
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
  return 1;
}
int gfx_sense_luz(GfxRect r, float raioPx, float fase, const float a[4], const float b[4], const float c[4], const float d[4], float op) {
  return luzDesenhar(r, raioPx, 0.0f, fase, a, b, c, d, op);
}
int gfx_sense_marca(GfxRect r, float giro, float abre, float pulso, float op) {
  const float a[4] = { giro, abre, pulso, 0.0f };
  return luzDesenhar(r, 0.0f, 1.0f, 0.0f, a, NULL, NULL, NULL, op);
}

#include "gfx_aurora.inc"

static const char *SCARD_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\nuniform vec2 res;\nuniform float uRaio,uAlfa;\nuniform vec4 A;\nuniform sampler2D uTex,uTex2;\n"
  "vec3 tom(float u){return mix(vec3(.863,.922,1.),vec3(.561,.624,.933),smoothstep(0.,1.,u));}\n"
  "float sdf(vec2 p,vec2 h){vec2 q=abs(p)-(h-vec2(uRaio));return length(max(q,0.))+min(max(q.x,q.y),0.)-uRaio;}\n"
  "void main(){\n"
  // O fundo do giro: a Home nitida virando a desfocada (A.y) sob o veu (A.z), numa passada opaca.
  " if(A.x>99.){vec2 u=vec2(vUv.x,1.-vUv.y);gl_FragColor=vec4(mix(mix(texture2D(uTex,u).rgb,texture2D(uTex2,u).rgb,A.y),vec3(.020,.022,.030),A.z),1.);return;}\n"
  " if(A.x>0.){float d=sdf(vUv*res-res*.5,res*.5);\n"
  "  gl_FragColor=vec4(tom((vUv.x+vUv.y)*.5),clamp(.5-d,0.,1.)*clamp(.5+d+A.x,0.,1.)*uAlfa);return;}\n"
  // Girando, o quadro passa 8% dos lados e 24% da altura (a borda que vem a frente cresce);
  // daqui sai o ponto do card que este pixel ve.
  " vec2 s=(vUv-.5)*res*(1.-A.x*vec2(.08,.24));float D=1700.,c=cos(A.y),n=sin(A.y);\n"
  " float X=s.x*D/(c*D-s.x*n),k=(D+X*n)/D,Y=s.y*k;\n"
  " float d=sdf(vec2(X,Y),res*.5),px=max(k/max(abs(c),.05),k);\n"
  " if(k<=0.||d>px){gl_FragColor=vec4(0.);return;}\n"
  " vec2 uv=vec2(X,Y)/res+.5;float ya=uv.y/A.w;vec3 base=vec3(.078,.078,.082),col=base;\n"
  " if(A.z>0.&&ya<1.){float ra=res.x/(res.y*A.w);vec2 z=ra<A.z?vec2(ra/A.z,1.):vec2(1.,A.z/ra);\n"
  "  col=mix(texture2D(uTex,vec2(uv.x,ya)*z+(1.-z)*.5).rgb,base,smoothstep(.36,.97,ya));}\n"
  " col*=1.-.42*abs(n)*(1.-.5*uv.x);\n"
  " col=mix(col,tom((uv.x+uv.y)*.5),smoothstep(-2.5-px,-2.5,d));\n"
  " gl_FragColor=vec4(col,clamp(.5-d/px,0.,1.)*uAlfa);\n"
  "}\n";
static GLuint scardProg;
static int scardFalhou;
static GLint scardU[7];
static int scardMontar(void) {
  static const char *const NOME[7] = { "uTela", "res", "uRaio", "uAlfa", "A", "uTex", "uTex2" };
  if (scardProg) return 1;
  if (scardFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS), fs = compila(GL_FRAGMENT_SHADER, SCARD_FS), p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs); glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv");
  linkOcorreu = 1;
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs); glDeleteShader(fs);
  if (!ok) {
    char log[700];
    glGetProgramInfoLog(p, 700, NULL, log);
    printf("gfx link card do sense: %s\n", log);
    glDeleteProgram(p);
    scardFalhou = 1;
  } else {
    scardProg = p;
    for (int i = 0; i < 7; i++) scardU[i] = glGetUniformLocation(p, NOME[i]);
    progAtual = -1;
    if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  }
  return scardProg != 0;
}
// `v`: retangulos em px com o uv deles, 4 + 4 floats cada.
static void scardDesenhar(GfxRect r, float raio, const float A[4], float a, GLuint tex, const float (*v)[8], int n) {
  GLfloat vb[4 * 24]; int k = 0;
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  gfx_n_rect++;
  glUseProgram(scardProg);
  progAtual = -1;
  gfx_n_prog++;
  glUniform2f(scardU[0], uTelaW, uTelaH);
  glUniform2f(scardU[1], r.w, r.h);
  glUniform1f(scardU[2], raio);
  glUniform1f(scardU[3], a * gfx_opacidade_grupo);
  glUniform4fv(scardU[4], 1, A);
  if (tex) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glUniform1i(scardU[5], 0); gfx_tex_esquecer(0); }
  for (int i = 0; i < n; i++) {
    const float x0 = v[i][0], y0 = v[i][1], x1 = v[i][2], y1 = v[i][3], u0 = v[i][4], w0 = v[i][5], u1 = v[i][6], w1 = v[i][7];
    const GLfloat q[24] = { x0, y0, u0, w0,  x1, y0, u1, w0,  x0, y1, u0, w1,  x1, y0, u1, w0,  x1, y1, u1, w1,  x0, y1, u0, w1 };
    memcpy(vb + k, q, sizeof q); k += 24;
  }
  glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)k * sizeof(GLfloat)), vb, GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, 6 * n);
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
}
void gfx_sense_aro(GfxRect r, float raioPx, float esp, float a) {
  if (a <= 0.004f || gfx_opacidade_grupo <= 0.0f || r.w < 8.0f || r.h < 8.0f || !scardMontar()) return;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; raioPx *= escAtiva; esp *= escAtiva; }
  raioPx = fminf(raioPx, fminf(r.w, r.h) * 0.5f);
  const float A[4] = { esp, 0, 0, 0 }, cy = fminf(raioPx + 1.0f, r.h * 0.5f), cx = fminf(esp + 1.5f, r.w * 0.5f), e = 1.0f;
  const float x[4] = { r.x - e, r.x + cx, r.x + r.w - cx, r.x + r.w + e }, y[4] = { r.y - e, r.y + cy, r.y + r.h - cy, r.y + r.h + e };
  const int f[4][4] = { { 0, 0, 3, 1 }, { 0, 2, 3, 3 }, { 0, 1, 1, 2 }, { 2, 1, 3, 2 } };
  float v[4][8];
  for (int i = 0; i < 4; i++) {
    v[i][0] = x[f[i][0]]; v[i][1] = y[f[i][1]]; v[i][2] = x[f[i][2]]; v[i][3] = y[f[i][3]];
    for (int j = 0; j < 4; j++) v[i][4 + j] = j & 1 ? (v[i][j] - r.y) / r.h : (v[i][j] - r.x) / r.w;
  }
  scardDesenhar(r, raioPx, A, a, 0, (const float (*)[8])v, 4);
}
static const char *FIO_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\nuniform float uAlfa;\nuniform vec4 A;\nuniform vec4 B;\n"   // A = w0, w1, ate, comprimento; B = luz, forca, meia faixa
  "void main(){\n"
  " float x=vUv.x*A.w,v=abs(vUv.y)*B.z,w=.5*mix(A.x,A.y,vUv.x),fim=(A.z-vUv.x)*A.w;\n"
  " float ponta=clamp(fim+.5,0.,1.),h=v/B.z;h=1.-h*h;\n"
  " float a=clamp(w+.5-v,0.,1.)+.15*h*h*h;\n"
  " vec2 q=vec2(x-B.x*A.w,v);float l=B.y*exp(-dot(q,q)/170.);\n"
  " vec3 c=mix(vec3(.46,.52,.77),vec3(.863,.922,1.),vUv.x);c=mix(c,vec3(1.),clamp(l,0.,1.));\n"
  " gl_FragColor=vec4(c,clamp(a*ponta+l,0.,1.)*uAlfa);\n"
  "}\n";
static GLuint fioProg; static int fioFalhou; static GLint fioU[4];
static int fioMontar(void) {
  if (fioProg) return 1;
  if (fioFalhou) return 0;
  GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS), fs = compila(GL_FRAGMENT_SHADER, FIO_FS), p = glCreateProgram();
  GLint ok = 0;
  glAttachShader(p, vs); glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv");
  linkOcorreu = 1;
  glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok);
  glDeleteShader(vs); glDeleteShader(fs);
  if (!ok) { char log[700]; glGetProgramInfoLog(p, 700, NULL, log); printf("gfx link fio do sense: %s\n", log); glDeleteProgram(p); fioFalhou = 1; return 0; }
  fioProg = p;
  fioU[0] = glGetUniformLocation(p, "uTela"); fioU[1] = glGetUniformLocation(p, "uAlfa"); fioU[2] = glGetUniformLocation(p, "A"); fioU[3] = glGetUniformLocation(p, "B");
  progAtual = -1;
  if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  return 1;
}
void gfx_sense_fio(const float *xy, int n, float w0, float w1, float ate, float luz, float forca, float a) {
  static GLfloat vb[GFX_FIO_MAX * 8]; float L = 0, s = 0; int k = 0; const float e = escAtiva, faixa = 22.0f * e;
  if (n < 2 || n > GFX_FIO_MAX || a <= 0.004f || ate <= 0.0f || gfx_opacidade_grupo <= 0.0f || !fioMontar()) return;
  for (int i = 1; i < n; i++) L += hypotf(xy[i * 2] - xy[i * 2 - 2], xy[i * 2 + 1] - xy[i * 2 - 1]);
  if (L < 1.0f) return;
  for (int i = 0; i < n; i++) {
    const int p = i ? i - 1 : 0, q = i < n - 1 ? i + 1 : i;
    float dx = xy[q * 2] - xy[p * 2], dy = xy[q * 2 + 1] - xy[p * 2 + 1]; const float m = hypotf(dx, dy); if (m > 1e-4f) { dx /= m; dy /= m; } else { dx = 1; dy = 0; }
    if (i) s += hypotf(xy[i * 2] - xy[i * 2 - 2], xy[i * 2 + 1] - xy[i * 2 - 1]);
    for (int l = -1; l <= 1; l += 2) { vb[k++] = xy[i * 2] * e - dy * faixa * (float)l; vb[k++] = xy[i * 2 + 1] * e + dx * faixa * (float)l; vb[k++] = s / L; vb[k++] = (float)l; }
  }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  gfx_n_rect++; glUseProgram(fioProg); progAtual = -1; gfx_n_prog++;
  glUniform2f(fioU[0], uTelaW, uTelaH); glUniform1f(fioU[1], a * gfx_opacidade_grupo);
  glUniform4f(fioU[2], w0 * e, w1 * e, ate, L * e); glUniform4f(fioU[3], luz, forca, faixa, 0);
  glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo); glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)k * sizeof(GLfloat)), vb, GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, n * 2);
  glDisableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
}
static const char *CENA_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\nuniform float uAlfa;\nuniform vec4 A;\nuniform vec4 B;\nuniform sampler2D uTex;\n"   // A = centro, raio, brilho; B = escala da arte, canto do texto
  "void main(){\n"
  " vec2 p=vUv*vec2(1920.,1080.);float d=distance(p,A.xy);\n"
  " vec3 c=texture2D(uTex,(vUv-.5)*B.xy+.5).rgb;\n"
  " float v=length((vUv-B.zw)/vec2(1.1,1.2));v=v<.34?mix(.96,.76,v/.34):.76*(1.-smoothstep(.34,.74,v));\n"
  " c=c*(1.-v)*(1.-smoothstep(A.z*.72,A.z,d));\n"
  " float x=d/(A.z*1.02);c+=vec3(.725,.776,1.)*.22*A.w*max(0.,1.-abs(x-.865)/.135);\n"
  " c+=(fract(52.9829*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))))-.5)/255.;\n"
  " gl_FragColor=vec4(max(c,0.),uAlfa);\n"
  "}\n";
void gfx_sense_cena(GLuint t, float asp, float cx, float cy, float r, int canto, float brilho, float a) {
  static GLuint prog; static int falhou; static GLint u[5]; float x0, y0, x1, y1; const float e = escAtiva, R = r * 1.02f + 2.0f;
  a *= gfx_opacidade_grupo;
  if (!t || asp <= 0.0f || a <= 0.004f || r < 2.0f || falhou) return;
  if (!prog) {
    static const char *const N[5] = { "uTela", "uAlfa", "A", "B", "uTex" }; GLint ok = 0;
    GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS), fs = compila(GL_FRAGMENT_SHADER, CENA_FS), p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, fs); glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv"); linkOcorreu = 1;
    glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok); glDeleteShader(vs); glDeleteShader(fs);
    if (!ok) { char log[700]; glGetProgramInfoLog(p, 700, NULL, log); printf("gfx link cena do descanso: %s\n", log); glDeleteProgram(p); falhou = 1; return; }
    prog = p; for (int i = 0; i < 5; i++) u[i] = glGetUniformLocation(p, N[i]);
    progAtual = -1; if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  }
  x0 = fmaxf(cx - R, 0); y0 = fmaxf(cy - R, 0); x1 = fminf(cx + R, 1920); y1 = fminf(cy + R, 1080);
  if (x1 <= x0 || y1 <= y0) return;
  { const float tela = 1920.0f / 1080.0f, sx = asp > tela ? tela / asp : 1.0f, sy = asp > tela ? 1.0f : asp / tela;
    const float u0 = x0 / 1920, v0 = y0 / 1080, u1 = x1 / 1920, v1 = y1 / 1080;
    const GLfloat q[24] = { x0*e, y0*e, u0, v0,  x1*e, y0*e, u1, v0,  x0*e, y1*e, u0, v1,  x1*e, y0*e, u1, v0,  x1*e, y1*e, u1, v1,  x0*e, y1*e, u0, v1 };
    if (dinPendente) dinDescarregar();
    if (ambPendente) gfx_ambiente_descarregar();
    gfx_n_rect++; glUseProgram(prog); progAtual = -1; gfx_n_prog++;
    glUniform2f(u[0], uTelaW, uTelaH); glUniform1f(u[1], a); glUniform4f(u[2], cx, cy, r, brilho); glUniform4f(u[3], sx, sy, canto == 1 ? 1.0f : 0.0f, canto == 2 ? 0.0f : 1.0f);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, t); glUniform1i(u[4], 0); gfx_tex_esquecer(0);
    if (a >= 0.999f) glDisable(GL_BLEND);
    glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo); glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof q, q, GL_STREAM_DRAW); glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
    if (a >= 0.999f) glEnable(GL_BLEND); }
  ambIntacta = 0;
}
static const char *COST_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\nuniform float uAlfa;\nuniform vec4 A;\nuniform vec4 B;\nuniform vec4 C;\nuniform vec4 D;\nuniform vec4 E;\nuniform sampler2D uTex;\nuniform sampler2D uTex2;\n"
  // A = x, k, escuro A, escuro B; B = 1/tamanho de cada arte; C = centro x de cada, luz, comprimento; D.xy = tem arte
  "void main(){\n"
  " vec2 p=vUv*E.xy;float d=p.x-(A.x+A.y*(1.-2.*vUv.y));vec3 c;\n"
  " if(d<0.)c=D.x*texture2D(uTex,vec2((p.x-C.x)*B.x,(p.y-E.y*.5)*B.y)+.5).rgb*(1.-A.z);\n"
  " else c=D.y*texture2D(uTex2,vec2((p.x-C.y)*B.z,(p.y-E.y*.5)*B.w)+.5).rgb*(1.-A.w);\n"
  " float y=vUv.y,v=y<.26?mix(.62,.02,y/.26):y<.42?mix(.02,.14,(y-.26)/.16):mix(.14,.95,smoothstep(.42,.94,y));\n"
  " c=mix(c,vec3(.027,.031,.043),v);\n"
  " float e=abs(d)*.99,l=(1.-smoothstep(C.w-.004,C.w,y))*(clamp(2.-e,0.,1.)+.30*exp(-e/9.)+.16*exp(-e/46.));vec2 q=vec2(d,(y-.5)*E.y);l+=C.z*.8*exp(-dot(q,q)/E.w);\n"
  " c=mix(c,mix(vec3(.863,.922,1.),vec3(.561,.624,.933),y),clamp(l,0.,1.));\n"
  " vec2 m=abs(p-E.xy*.5)-(E.xy*.5-vec2(E.z));float s=length(max(m,0.))+min(max(m.x,m.y),0.)-E.z;\n"
  " gl_FragColor=vec4(c,uAlfa*(E.z>0.?clamp(.5-s,0.,1.):1.));\n"
  "}\n";
void gfx_sense_costura(GLuint ta, float pa, GLuint tb, float pb, float x, float k, float escA, float escB, float luz, float comp, float a) {
  gfx_sense_costura_em((GfxRect){ 0, 0, 1920, 1080 }, 0, ta, pa, tb, pb, x, k, escA, escB, luz, comp, a);
}
void gfx_sense_costura_em(GfxRect rc, float raio, GLuint ta, float pa, GLuint tb, float pb, float x, float k, float escA, float escB, float luz, float comp, float a) {
  static GLuint prog; static int falhou; static GLint u[9];
  if (a <= 0.004f || falhou) return;
  if (!prog) {
    static const char *const N[9] = { "uTela", "uAlfa", "A", "B", "C", "D", "uTex", "uTex2", "E" }; GLint ok = 0;
    GLuint vs = compila(GL_VERTEX_SHADER, FLUXO_VS), fs = compila(GL_FRAGMENT_SHADER, COST_FS), p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, fs); glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUv"); linkOcorreu = 1;
    glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok); glDeleteShader(vs); glDeleteShader(fs);
    if (!ok) { char log[700]; glGetProgramInfoLog(p, 700, NULL, log); printf("gfx link costura: %s\n", log); glDeleteProgram(p); falhou = 1; return; }
    prog = p; for (int i = 0; i < 9; i++) u[i] = glGetUniformLocation(p, N[i]);
    if (!fluxoVbo) glGenBuffers(1, &fluxoVbo);
  }
  const float W = rc.w, H = rc.h, e = escAtiva, z = 1.14f, asp = W / H, ha = pa >= asp ? H * z : W * z / pa, hb = pb >= asp ? H * z : W * z / pb, wa = ha * pa, wb = hb * pb;
  float ca, cb;
  if (raio <= 0.0f) {   // tela cheia: cada arte acompanha a costura, dentro da sobra que o zoom deixa
    const float sa = fmaxf((wa - W) * .5f, 0), sb = fmaxf((wb - W) * .5f, 0);
    ca = W * .5f + anim_clamp((x * .5f - W * .5f) * .88f, -sa, W * .25f); cb = W * .5f + anim_clamp(x * .44f, -sb, sb + 300);
  } else {              // no card: a cena centrada no pedaco que se ve dela, sem descobrir a borda
    ca = fminf(fmaxf(x * .5f, x + k - wa * .5f), wa * .5f); cb = fmaxf(fminf((x + W) * .5f, x - k + wb * .5f), W - wb * .5f);
  }
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  gfx_n_rect++; glUseProgram(prog); progAtual = -1; gfx_n_prog++;
  glUniform2f(u[0], uTelaW, uTelaH); glUniform1f(u[1], a * gfx_opacidade_grupo); glUniform4f(u[2], x, k, escA, escB);
  glUniform4f(u[3], 1.0f / wa, 1.0f / ha, 1.0f / wb, 1.0f / hb); glUniform4f(u[4], ca, cb, luz, comp); glUniform4f(u[5], ta ? 1.0f : 0.0f, tb ? 1.0f : 0.0f, 0, 0);
  glUniform4f(u[8], W, H, raio, 16000.0f * (H / 1080.0f) * (H / 1080.0f) + 900.0f);
  glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tb ? tb : ta); glUniform1i(u[7], 1); gfx_tex_esquecer(1);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, ta ? ta : tb); glUniform1i(u[6], 0); gfx_tex_esquecer(0);
  glBindBuffer(GL_ARRAY_BUFFER, fluxoVbo); glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));
  { const float x0 = rc.x * e, y0 = rc.y * e, x1 = (rc.x + W) * e, y1 = (rc.y + H) * e; const GLfloat v[16] = { x0, y0, 0, 0,  x1, y0, 1, 0,  x0, y1, 0, 1,  x1, y1, 1, 1 }; glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof v, v, GL_STREAM_DRAW); }
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  glDisableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
  ambIntacta = 0;
}
int gfx_sense_virada(GfxRect r, float raioPx, float ang, GLuint tex, float asp, float arteFrac, float a) {
  if (a <= 0.004f || r.w < 8.0f || r.h < 8.0f) return 1;
  if (!scardMontar()) return 0;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; raioPx *= escAtiva; }
  // Parado o quadro e o proprio card; girando, sobra lugar para a borda que vem a frente.
  const float q = fabsf(ang) < 0.001f ? 0.0f : 1.0f;
  const float A[4] = { -q, ang, tex ? fmaxf(asp, 0.01f) : 0.0f, fmaxf(arteFrac, 0.05f) }, dx = r.w * q * 0.04f, dy = r.h * q * 0.12f;
  const float v[1][8] = { { r.x - dx, r.y - dy, r.x + r.w + dx, r.y + r.h + dy, 0, 0, 1, 1 } };
  scardDesenhar(r, raioPx, A, a, tex, v, 1);
  return 1;
}

void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  gfx_rect(r, 0, GFX_COR, 0, 0, 0, raio, cr, cg, cb, ca);
}
// SOMBRA SOB UM PAINEL OPACO, SEM O MIOLO. A mancha (GFX_SOMBRA) de uma ilha
// cobre o retangulo da ilha inteira, e a ilha opaca pintada logo depois
// esconde tudo o que caiu dentro dela: era preenchimento com mistura jogado
// fora. MEDIDO (tests/fluidez_perf.sh, Ajustes): 0,90 tela de GFX_SOMBRA por
// quadro, ~0,7 dela embaixo das duas ilhas. Aqui a mesma mancha sai em ate
// quatro faixas em volta de `furo` (o miolo da ilha que ela cobre de certeza,
// ja descontado o canto arredondado). Cada faixa e o MESMO rect com outro uSub,
// entao todo fragmento desenhado e identico ao do desenho inteiro.
// So chame se o que vier por cima pinta `furo` inteiro com alfa 1.
void gfx_sombra_vazada(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb, float ca,
                       GfxRect furo) {
  float x0, y0, x1, y1;
  if (s.w <= 0.0f || s.h <= 0.0f) return;
  x0 = (furo.x - s.x) / s.w; x1 = (furo.x + furo.w - s.x) / s.w;
  y0 = (furo.y - s.y) / s.h; y1 = (furo.y + furo.h - s.y) / s.h;
  if (furo.w <= 0.0f || furo.h <= 0.0f || x0 <= 0.0f || y0 <= 0.0f || x1 >= 1.0f || y1 >= 1.0f ||
      progs[GFX_SOMBRA].sub < 0) {
    gfx_rect(s, 0, GFX_SOMBRA, foco, parx, 0, raio, cr, cg, cb, ca);
    return;
  }
  // A luz ambiente pendente sai ANTES, com o quad inteiro: senao ela seria
  // pintada de dentro do primeiro gfx_rect abaixo, ja com o uSub da faixa (a
  // Agenda da C9 saia com a luz so na faixa de cima).
  gfx_ambiente_descarregar();
  { const float f[4][4] = { { 0, 0, 1, y0 }, { 0, y1, 1, 1 }, { 0, y0, x0, y1 }, { x1, y0, 1, y1 } };
    int k;
    for (k = 0; k < 4; k++) {
      memcpy(subAtual, f[k], sizeof subAtual);
      gfx_rect(s, 0, GFX_SOMBRA, foco, parx, 0, raio, cr, cg, cb, ca);
    }
    subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f; }
}
// A sombra de uma ILHA/folha (`painel`, canto `raioPx` em pixels) que vai ser
// pintada por cima com alfa `alfaPainel`. Com o miolo opaco (>= 0,98 depois da
// opacidade de grupo) a mancha sai sem o que ele cobre. A 0,98 sobram 2% da
// mancha atras do miolo: no maximo 0,02 x 0,45 do fundo, menos de 1 nivel de
// 8 bits sobre o fundo escuro destas telas.
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect painel, float raioPx, float alfaPainel) {
  float m = raioPx + 2.0f;
  if (alfaPainel * gfx_opacidade_grupo >= 0.98f && painel.w > 2.0f * m && painel.h > 2.0f * m)
    gfx_sombra_vazada(s, foco, parx, raio, cr, cg, cb, ca,
                      (GfxRect){ painel.x + m, painel.y + m, painel.w - 2.0f * m, painel.h - 2.0f * m });
  else gfx_rect(s, 0, GFX_SOMBRA, foco, parx, 0, raio, cr, cg, cb, ca);
}
// AS CAMADAS DO DESTAQUE NUMA PASSADA (GFX_HERO_CAM / GFX_HERO_CHEIO_CAM). Devolve 0
// quando nao pode garantir o mesmo pixel do caminho em duas passadas — e
// nesse caso NAO desenha nada; quem chama segue pelo caminho de sempre.
//   texA/aspA/alfaA: a arte que entra (ou a unica); texB/aspB/alfaB: a que
//   sai (texB 0 = so uma camada). O fundo e a luz ambiente assada (imersiva)
//   ou a cor do fundo. (Um fundo social por baixo foi tentado e MEDIDO na C9:
//   a passada ficou mais lenta que o fundo pintado + arte misturada, 30 fps
//   contra 38-45; a fileira social segue pelo caminho de sempre.)
int gfx_hero_camadas(GfxRect r, GfxModo modo, GLuint texA, float aspA, float alfaA,
                     GLuint texB, float aspB, float alfaB) {
  GfxModo cam;
  if (modo == GFX_HERO) cam = GFX_HERO_CAM;
  else if (modo == GFX_HERO_CHEIO) cam = GFX_HERO_CHEIO_CAM;
  else return 0;
  if (!texA && !texB) return 0;
  if (efeitosMinimos || snapAtivo || gfx_desliza_atual != 0.0f || progs[cam].texB < 0) return 0;
  if (gfx_modos_desligados && ((gfx_modos_desligados >> (unsigned)modo) & 1ull)) return 0;
  // Com a luz imersiva o fundo e a luz assada: ela precisa existir e estar
  // intacta (nada desenhado por cima ainda neste quadro).
  if (nv_ambiente_forca > 0.001f && !(ambIntacta == 1 && ambFonte && progs[cam].ambOn >= 0))
    return 0;
  if (!texA) { texA = texB; aspA = aspB; alfaA = alfaB; texB = 0; }
  camTexB = texB ? texB : texA;
  camAspB = texB ? aspB : aspA;
  camAlfaB = texB ? alfaB : 0.0f;
  gfx_tex_aspect_atual = aspA;
  gfx_rect(r, texA, cam, 0, 0, 0, 0, 0, 0, 0, alfaA);
  gfx_tex_aspect_atual = 0.0f;
  // Solta a camada B da unidade 2: a textura pode ser a de um cartao que vem
  // logo abaixo, e um objeto ligado em duas unidades ao mesmo tempo nao e
  // garantido igual em todo driver.
  glActiveTexture(GL_TEXTURE2);
  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(GL_TEXTURE0);
  return 1;
}
// A TROCA DE DESTAQUE DA DINAMICA. O fundo pendente, a arte que sai e a que
// entra eram tres telas cheias, duas delas misturadas: 22 ms de GPU por quadro
// na TCL Smart TV Pro (Mali-G52, 23/12/2026), quadros de 17 e 33 ms alternados
// em toda a fusao. Aqui saem num fragmento opaco. Devolve 0 sem desenhar as
// artes quando nao cabe (fundo ja pintado, recorte, programa ainda nao pronto).
int gfx_vitrine_duas(GfxRect r, GLuint texA, float aspA, float alfaA, GLuint texB, float aspB, float alfaB,
                     float veu, float ancora, float dissolve, float raio, float veuIni) {
  int coube;
  if (!texA || !texB || !dinPendente || gfx_modos_desligados || raio > 0.0f || gfx_desliza_atual != 0.0f ||
      !progsVar[PV_VITRINE_DUAS].prog || ((gfx_var_desligadas >> PV_VITRINE_DUAS) & 1u)) return 0;
  camTexB = texB; camAspB = aspB; camAlfaB = alfaB;
  vitrineDuas = 1;
  gfx_tex_aspect_atual = aspA;
  gfx_rect(r, texA, GFX_VITRINE, veu, ancora, dissolve, raio, veuIni, 0, 0, alfaA);
  gfx_tex_aspect_atual = 0.0f;
  coube = vitrineDuas == 2;
  vitrineDuas = 0;
  if (coube) {   // solta a unidade 2, como em gfx_hero_camadas
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
  }
  return coube;
}
// A TROCA QUE EMPURRA (gfx.h). Cada arte ja era cortada no proprio lado, mas saia
// misturada sobre o fundo de tela cheia: duas telas por quadro. MEDIDO na TCL
// (23/12/2026): 21 a 28 ms de GPU, quadros alternando 17 e 33. Os dois lados saem
// opacos, com o fundo calculado no fragmento, e dividem a mesma aresta (uSub).
int gfx_vitrine_desliza(GfxRect r, GLuint texA, float aspA, float dA, GLuint texB, float aspB, float dB,
                        float veu, float ancora, float dissolve, float veuIni) {
  float sub[4], meio = dA > 0.0f ? dA : 1.0f + dA;
  if (!texA || !texB || !dinPendente || gfx_modos_desligados || giroOn || snapAtivo || miniAtiva || recorteAtivo ||
      gfx_opacidade_grupo < 0.999f || fabsf(fabsf(dA - dB) - 1.0f) > 0.0001f || fabsf(dA) > 1.0f ||
      r.x > 0.0f || r.x + r.w < NV_TELA_W || r.y > 0.0f || r.h <= 0.0f || dissolve < 0.0f ||
      progs[GFX_VITRINE_DIN].din < 0 || ((gfx_modos_desligados >> (unsigned)GFX_FUNDO_DIN) & 1ull) ||
      subAtual[0] != 0.0f || subAtual[1] != 0.0f || subAtual[2] != 1.0f || subAtual[3] != 1.0f ||
      !progsVar[PV_VITRINE_DIN].prog || ((gfx_var_desligadas >> PV_VITRINE_DIN) & 1u)) return 0;
  memcpy(sub, subAtual, sizeof sub);
  for (int lado = 1; lado <= 2; lado++) {
    int entra = lado == 1;
    subAtual[0] = entra == (dA > 0.0f) ? meio : 0.0f;
    subAtual[2] = entra == (dA > 0.0f) ? 1.0f : meio;
    if (subAtual[2] <= subAtual[0] && lado == 1) continue;   // o que entra ainda nao apareceu
    vitrineLado = lado;
    dinPendente = 1;
    gfx_tex_aspect_atual = entra ? aspA : aspB;
    gfx_desliza_atual = entra ? dA : dB;
    gfx_rect(r, entra ? texA : texB, GFX_VITRINE, veu, ancora, dissolve, 0.0f, veuIni, 0, 0, 1.0f);
  }
  vitrineLado = 0;
  gfx_tex_aspect_atual = gfx_desliza_atual = 0.0f;
  memcpy(subAtual, sub, sizeof sub);
  return 1;
}
// A LUZ DA "DINAMICA IMERSIVA" E ASSADA NUM QUADRO PEQUENO. MEDIDO na C9 do
// dono em 26/09/2026: com o tema ligado a home parada caia para 34 fps, pior
// quadro 50 ms — o GFX_AMBIENTE rodava quatro smoothstep, um hash e highp em
// CADA um dos 2 milhoes de pixels, todo quadro, duas vezes quando o detalhe
// estava por cima. A luz e enorme e macia: 320x180 guarda tudo o que ela tem,
// e o bilinear da ampliacao e o proprio desfoque. O quadro pequeno e
// redesenhado so quando algo muda — cores, forca, o fundo tingido — ou a cada
// 1/12 s pela respiracao, que e lenta (periodos de dezenas de segundos). O
// custo por quadro vira um quad com UMA leitura de textura.
//
// O assado ja inclui o FUNDO por baixo (clear na cor de NV_COR_FUNDO) e sai
// OPACO: nos dois chamadores a luz entra logo acima de um fundo liso dessa
// mesma cor (o clear de main.c; o gfx_cor do detalhe com o mesmo alfa), entao
// pintar fundo+luz com o alfa do chamador da o mesmo resultado.
#define AMB_W 320
#define AMB_H 180
static GLuint ambFbo;
static int ambFalhou;

// O ALVO LIGADO AGORA, para devolver a ele — e nao ao 0 — depois de criar um
// FBO. Com o alvo interno do nivel 2 (gpunivel.c) a "tela" do quadro e um FBO,
// e voltar cegamente ao 0 no meio do desenho mandaria o resto do quadro para a
// janela, fora da ampliacao.
static GLint fboLigado(void) {
  GLint f = 0;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &f);
  return f;
}

// OS QUADROS PEQUENOS DA LUZ: criacao e assado, os MESMOS para a luz imersiva
// e para os canais de fundo (gfx_luz_canal: "Arte borrada" e "Frost"). Na C9
// este e o caminho que a luz imersiva usa desde 26/09 e que sai certo: alvo
// GL_RGB 320x180, LINEAR + CLAMP, clear na cor do fundo e o desenho por cima.
// Cria `n` pares textura+FBO. Devolve 1 se todos ficaram completos; senao
// apaga o que criou e devolve 0. Nenhuma textura fica ligada a unidade 0: elas
// vao ser alvo (alvo ligado para leitura e o laco que o GLES deixa indefinido).
static int ambCriarAlvos(GLuint *tex, GLuint *fbo, int n) {
  GLint ant = fboLigado();
  int k, ok = 1;
  glActiveTexture(GL_TEXTURE0);
  for (k = 0; k < n; k++) {
    glGenTextures(1, &tex[k]);
    glBindTexture(GL_TEXTURE_2D, tex[k]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, AMB_W, AMB_H, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fbo[k]);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[k]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex[k], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) ok = 0;
  }
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  gfx_tex_esquecer(0);  // os binds acima foram por fora do gfx_rect
  if (!ok) {
    glDeleteFramebuffers(n, fbo); glDeleteTextures(n, tex);
    memset(fbo, 0, sizeof(GLuint) * (size_t)n); memset(tex, 0, sizeof(GLuint) * (size_t)n);
  }
  return ok;
}
// Pinta `pintar(ctx)` (coordenadas de layout de tela cheia) no quadro pequeno
// `fbo`, por cima do clear na cor do fundo. O estado do quadro em volta nao
// entra no assado (recorte, opacidade de grupo, deslize, luz pendente, escala
// da camada, mistura) e volta como estava.
static void ambAssarEm(GLuint fbo, void (*pintar)(void *), void *ctx) {
  GLint fboAnt, vpAnt[4];
  int twAnt = telaW, thAnt = telaH, pend = ambPendente, intacta = ambIntacta, blendAnt = blendLigado, recAnt, dinAnt;
  float g = gfx_opacidade_grupo, desl = gfx_desliza_atual;
  GLboolean tesoura;
  GFX_OUTRO_INI();
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fboAnt);
  glGetIntegerv(GL_VIEWPORT, vpAnt);
  tesoura = glIsEnabled(GL_SCISSOR_TEST);
  if (tesoura) glDisable(GL_SCISSOR_TEST);
  recAnt = recorteAtivo; recorteAtivo = 0;
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, 0);
  texAtual = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  telaW = AMB_W; telaH = AMB_H;
  glViewport(0, 0, AMB_W, AMB_H);
  // A mistura e posta, nao lembrada: quem desliga por fora (gpunivel, player)
  // nao passa pelo gfxBlend, e o cache pode mentir. Sem ela a luz SUBSTITUI o
  // clear em vez de somar (tests/fundo_assado.sh, caso 3).
  gfxBlend(1);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  ambPendente = 0; ambIntacta = 0;   // a luz pendente e da tela, nao do assado
  dinAnt = dinPendente; dinPendente = 0;
  gfx_opacidade_grupo = 1.0f; gfx_desliza_atual = 0.0f;
  { ESC_REAL_INI();
    int assandoAnt = assandoAmb;
    assandoAmb = 1;
    pintar(ctx);
    assandoAmb = assandoAnt;
    ESC_REAL_FIM(); }
  gfx_opacidade_grupo = g; gfx_desliza_atual = desl;
  ambPendente = pend; ambIntacta = intacta; dinPendente = dinAnt;
  gfxBlend(blendAnt);
  telaW = twAnt; telaH = thAnt;
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
  glViewport(vpAnt[0], vpAnt[1], vpAnt[2], vpAnt[3]);
  if (tesoura) glEnable(GL_SCISSOR_TEST);
  recorteAtivo = recAnt;
  GFX_OUTRO_FIM();
}
// O desenho de um assado de luz: as quatro luzes de regiao (nv_ambiente_viva)
// com a forca de agora.
static void ambPintarLuz(void *ctx) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  (void)ctx;
  gfx_rect(tela, 0, GFX_AMBIENTE, 0, 0, 0, 0, 1, 1, 1, nv_ambiente_forca);
}

static int ambPreparar(void) {
  if (ambFbo) return 1;
  if (ambFalhou) return 0;
  // QUATRO QUADROS PEQUENOS, em rodizio: o assado de um quadro escreve no que
  // NAO foi lido nos quadros anteriores (ver ambAssar).
  if (!ambCriarAlvos(ambTexPar, ambFboPar, AMB_N)) {
    printf("[cor] luz imersiva sem quadro pequeno (fbo incompleto): desenho direto\n");
    ambFbo = ambTex = 0; ambFalhou = 1;
    return 0;
  }
  ambLado = 0; ambTex = ambTexPar[0]; ambFbo = ambFboPar[0];
  memset(ambChave, 0, sizeof ambChave);
  ambChave[0] = -1.0f;
  return 1;
}

static void ambAssar(void) {
  float k[20];
  int i, j, n = 0;
  k[n++] = floorf(nv_tempo_viva * 12.0f);
  k[n++] = nv_ambiente_forca;
  k[n++] = NV_COR_FUNDO_R; k[n++] = NV_COR_FUNDO_G; k[n++] = NV_COR_FUNDO_B;
  for (i = 0; i < 4; i++) for (j = 0; j < 3; j++) k[n++] = nv_ambiente_viva[i][j];
  if (!memcmp(k, ambChave, sizeof(float) * (size_t)n)) return;
  memcpy(ambChave, k, sizeof(float) * (size_t)n);
  // ALTERNA O ALVO: a GPU pode ainda estar lendo o assado do quadro anterior
  // (a arte por cima dele) quando este novo comeca; escrever no MESMO alvo
  // obriga o driver a esperar aquele desenho terminar antes de assar.
  ambLado = (ambLado + 1) % AMB_N; ambTex = ambTexPar[ambLado]; ambFbo = ambFboPar[ambLado];
  gfx_n_assados++;
  ambAssarEm(ambFbo, ambPintarLuz, NULL);
}

void gfx_ambiente_preparar(void) {
  salaAssar();
  veuAssar();
  veuDinAssar();
  if (nv_ambiente_forca <= 0.003f || efeitosMinimos || snapAtivo || !ambPreparar()) return;
  ambAssar();
}

void gfx_ambiente(float alfa) {
  float a = nv_ambiente_forca * alfa;
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  // Efeitos minimos: uma tela cheia a menos por quadro; o clear ja pinta o fundo.
  if (a <= 0.003f || efeitosMinimos) return;
  // Dentro de um snapshot (outro FBO ativo) ou sem FBO: o caminho antigo.
  if (snapAtivo || !ambPreparar() || ambChave[0] < 0.0f) {
    gfx_ambiente_descarregar();
    { ESC_REAL_INI();
      gfx_rect(tela, 0, GFX_AMBIENTE, 0, 0, 0, 0, 1, 1, 1, a);
      ESC_REAL_FIM(); }
    return;
  }
  // O pedido de main.c (alfa 1, logo depois do clear): fica pendente ate o
  // primeiro desenho decidir (ver gfx_rect). A tela e so o clear ate aqui.
  if (alfa >= 0.999f && gfx_opacidade_grupo >= 0.999f && !ambPendente) {
    ambPendente = 1; ambPendAlfa = alfa; ambIntacta = 1;
    ambPendTex = ambTex; ambPendPont = 0; ambFonte = ambTex;
    return;
  }
  gfx_ambiente_descarregar();
  ambPendTex = ambTex; ambPendPont = 0;
  ambPintar(alfa);
}
// O FUNDO DE TELA CHEIA ADIADO (gfx.h). Mesmo regime da luz pendente: o
// primeiro desenho decide se o fundo e pintado antes dele, lido pelo uAmb da
// arte, ou levado junto de um veu de tela cheia.
int gfx_luz_canal_adiar(GLuint tex, int pontilhar) {
  if (!tex || snapAtivo || miniAtiva || recorteAtivo || giroOn || dinPendente ||
      gfx_opacidade_grupo < 0.999f) return 0;
  // Um fundo opaco de tela cheia: a luz que estivesse pendente nao apareceria.
  ambPendente = 1; ambPendAlfa = 1.0f; ambIntacta = 1;
  ambPendTex = tex; ambPendPont = pontilhar ? 1 : 0; ambFonte = tex;
  return 1;
}
static void ambPintarVeu(float cr, float cg, float cb, float va) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float aspAnt = gfx_tex_aspect_atual, deslAnt = gfx_desliza_atual,
        coverAnt = gfx_card_forcar_cover_atual, g = gfx_opacidade_grupo;
  int bl = blendLigado;
  ESC_REAL_INI();
  gfx_desliza_atual = 0.0f; gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
  gfx_opacidade_grupo = 1.0f;
  gfxBlend(0);
  gfx_rect(tela, ambPendTex, GFX_SNAP, va, ambPendPont ? 1.0f : 0.0f, 1.0f, 0.0f, cr, cg, cb, 1.0f);
  gfxBlend(bl);
  ambIntacta = 0;   // a tela agora e o fundo COM o veu, nao a fonte
  ultimoFundoCanalTex = 0;
  gfx_opacidade_grupo = g;
  gfx_tex_aspect_atual = aspAnt; gfx_desliza_atual = deslAnt;
  gfx_card_forcar_cover_atual = coverAnt;
  ESC_REAL_FIM();
}
static void ambPintar(float alfa) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  // O ESTADO DO DESENHO DE QUEM CHAMOU VOLTA COMO ESTAVA. Com a luz pendente
  // (gfx_ambiente_descarregar), este quad e pintado DE DENTRO do gfx_rect do
  // primeiro desenho do quadro — o destaque do Padrao (GFX_VITRINE), que ja
  // tinha posto a proporcao da textura em gfx_tex_aspect_atual. Zerar aqui
  // sem devolver mandava uTexAsp = 0 para a arte: sem cover, a imagem
  // inteira esticada na faixa 1920x528 (dono, 01/10/2026, C9 com a
  // "Dinamica imersiva"; circulos viravam elipses no tests/homelayouts_shot).
  float aspAnt = gfx_tex_aspect_atual, deslAnt = gfx_desliza_atual,
        coverAnt = gfx_card_forcar_cover_atual;
  ESC_REAL_INI();
  gfx_desliza_atual = 0.0f; gfx_card_forcar_cover_atual = 0.0f;
  // O assado mora em gfx_ambiente_preparar, ANTES do clear da tela: trocar de
  // alvo com a tela ja limpa obriga a GPU de ladrilhos a gravar e reler a tela.
  // (Medido na C9: nao era isso que custava — era a mistura, abaixo — mas o
  // lugar certo de trocar de alvo continua sendo antes do clear.)
  gfx_tex_aspect_atual = 0.0f;
  // OPACO SEM MISTURA quando o chamador e o clear de main.c (alfa 1): o assado
  // ja traz o fundo por baixo, entao ele SUBSTITUI o clear e a GPU nao precisa
  // ler a tela para misturar. MEDIDO na C9: o mesmo quad com mistura custava o
  // bastante para a home parada cair de 60 para 48 fps.
  if (alfa >= 0.999f && gfx_opacidade_grupo >= 0.999f) {
    int intacta = ambIntacta, bl = blendLigado;
    gfxBlend(0);
    gfx_rect(tela, ambPendTex, GFX_SNAP, 0, ambPendPont ? 1.0f : 0.0f, 1.0f, 0.0f, 0, 0, 0, 1.0f);
    // Volta como estava, e nao ligada: quem disparou este fundo pode ser um furo, que
    // e desenhado SEM mistura. Religada aqui, o alfa 0 dele nao escrevia nada e a luz
    // ficava no lugar do video (previa do Guia no Android, 23/12/2026).
    gfxBlend(bl);
    // A luz pintada sobre o clear continua sendo "so a luz": o destaque que
    // vier depois ainda pode misturar com ela pelo uAmb.
    ambIntacta = intacta;
    if (intacta) ambFonte = ambPendTex;
    ultimoFundoCanalTex = ambPendTex;
  } else {
    gfx_rect(tela, ambPendTex, GFX_SNAP, 0, ambPendPont ? 1.0f : 0.0f, 1.0f, 0.0f, 0, 0, 0, alfa);
    ultimoFundoCanalTex = 0;
  }
  gfx_tex_aspect_atual = aspAnt; gfx_desliza_atual = deslAnt;
  gfx_card_forcar_cover_atual = coverAnt;
  ESC_REAL_FIM();
}
// --- FUNDO DA HOME DINAMICA ---------------------------------------------------
//
// SO COR. O fundo antigo assava a arte do titulo desfocada em 160x90 (quatro
// passadas por troca, mais um quad de tela cheia com leitura de textura e, na
// dissolucao, um SEGUNDO quad de tela cheia com mistura) e custava demais na
// C9. Agora e um unico quad OPACO, sem mistura e sem textura: um degrade
// vertical de UMA cor (a do titulo em foco, cruzada no CPU por home.c). Nada e
// assado, nada e decodificado, nenhum FBO.
// ADIADO: o pedido fica pendente ate o primeiro desenho do quadro (ver o
// GFX_VITRINE_DIN em gfx_rect). O fundo e opaco e de tela cheia, entao a luz
// pendente embaixo dele nao apareceria em pixel nenhum.
void gfx_fundo_din_desenhar(const float topo[3], float queda) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (!snapAtivo && !miniAtiva && !recorteAtivo && !giroOn && gfx_opacidade_grupo >= 0.999f) {
    dinDescarregar();
    dinPend[0] = topo[0]; dinPend[1] = topo[1]; dinPend[2] = topo[2]; dinPend[3] = queda;
    dinPendente = 1;
    ambPendente = 0; ambIntacta = 0;
    // Adiado ate o fim do quadro (ver dinAdiado): so com a tela ainda vazia e
    // um canal alfa de verdade na janela. Sem alfa (EGL de reserva RGB888 ou
    // RGB565, main.c) o ONE_MINUS_DST_ALPHA le sempre 0 e o degrade nunca
    // apareceria: fica o caminho antigo.
    // #318: ficou ligado. O Xiaomi do relato estava no layout 0 (sem fundo da
    // Dinamica) e consertou com a teste-318.1 do mesmo jeito; o que foi
    // desligado de vez foram o descarte (gpunivel.c) e o gputempo.
    if (dinAdiadoOk < 0) {
#ifdef NV_ANDROID
      GLint fboAnt = fboLigado(), bitsA = 0;
      if (fboAnt) glBindFramebuffer(GL_FRAMEBUFFER, 0);
      glGetIntegerv(GL_ALPHA_BITS, &bitsA);
      if (fboAnt) glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
      // DESLIGADO (23/12/2026). MEDIDO na TCL Smart TV Pro (Mali-G52), fileira da
      // Home parada: 58,8 ms por quadro com o fundo no fim, 36,9 com ele primeiro
      // e opaco. Misturar pela cobertura do destino custa mais do que os
      // fragmentos escondidos que poupava. debug.nuvio.dinadiado 1 religa.
      { char pv[PROP_VALUE_MAX] = "";
        dinAdiadoOk = bitsA >= 8 && __system_property_get("debug.nuvio.dinadiado", pv) > 0 && pv[0] == '1'; }
      printf("[fundo-din] adiado para o fim do quadro: %s (alfa da janela %d bits)\n",
             dinAdiadoOk ? "sim" : "nao", (int)bitsA);
#else
      dinAdiadoOk = 0;
      printf("[fundo-din] adiado para o fim do quadro: nao\n");
#endif
    }
    dinAdiado = dinAdiadoOk && gfx_n_rect == 0 && !gfx_modos_desligados;
    if (dinAdiado) {
      GFX_OUTRO_INI();
      glClearColor(0.0f, 0.0f, 0.0f, 0.0f);   // alfa 0: a cobertura comeca vazia
      glClear(GL_COLOR_BUFFER_BIT);
      GFX_OUTRO_FIM();
      dinNOp = 0;
    }
    return;
  }
  gfx_tex_aspect_atual = 0.0f;
  ESC_REAL_INI();
  gfxBlend(0);   // substitui o clear: a GPU nao le a tela para misturar
  gfx_rect(tela, 0, GFX_FUNDO_DIN, queda, 0, 0, 0.0f, topo[0], topo[1], topo[2], 1.0f);
  gfxBlend(1);
  ESC_REAL_FIM();
}
// O fundo pendente (dinPend) de `y0` (fracao da altura) ate a base: o mesmo
// quad de tela cheia com uSub, entao o degrade e o mesmo pixel do inteiro.
// Sem tesoura e com o estado de quem disparou devolvido.
static void dinPintar(float y0) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float aspAnt = gfx_tex_aspect_atual, deslAnt = gfx_desliza_atual, g = gfx_opacidade_grupo, sub[4];
  int bl = blendLigado, rec = recorteAtivo;
  if (y0 >= 1.0f) return;
  ESC_REAL_INI();
  if (rec) { glDisable(GL_SCISSOR_TEST); recorteAtivo = 0; }
  memcpy(sub, subAtual, sizeof sub);
  subAtual[0] = 0.0f; subAtual[1] = y0 > 0.0f ? y0 : 0.0f; subAtual[2] = 1.0f; subAtual[3] = 1.0f;
  gfx_tex_aspect_atual = 0.0f; gfx_desliza_atual = 0.0f; gfx_opacidade_grupo = 1.0f;
  gfxBlend(0);
  gfx_rect(tela, 0, GFX_FUNDO_DIN, dinPend[3], 0, 0, 0.0f, dinPend[0], dinPend[1], dinPend[2], 1.0f);
  gfxBlend(bl);
  memcpy(subAtual, sub, sizeof sub);
  gfx_tex_aspect_atual = aspAnt; gfx_desliza_atual = deslAnt; gfx_opacidade_grupo = g;
  if (rec) { glEnable(GL_SCISSOR_TEST); recorteAtivo = 1; }
  ESC_REAL_FIM();
}
static void dinDescarregar(void) {
  if (!dinPendente) return;
  dinPendente = 0;
  if (dinAdiado) { dinAdiado = 0; dinResolverAdiado(); return; }
  dinPintar(0.0f);
}
// O fundo adiado, por baixo do que ja foi pintado (ver dinAdiado): mistura
// (ONE_MINUS_DST_ALPHA, ONE), so no complemento dos retangulos opacos. O
// complemento sai em faixas horizontais entre as bordas dos retangulos; em
// cada faixa, os vaos entre os intervalos (ordenados e fundidos) viram um
// pedaco do MESMO quad de tela cheia (uSub), entao o degrade e o mesmo pixel.
static int dinCmpF(const void *a, const void *b) {
  float x = *(const float *)a, y = *(const float *)b;
  return x < y ? -1 : x > y;
}
static void dinQuad(float x0, float y0, float x1, float y1) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (x1 - x0 < 0.5f || y1 - y0 < 0.5f) return;
  subAtual[0] = x0 / NV_TELA_W; subAtual[1] = y0 / NV_TELA_H;
  subAtual[2] = x1 / NV_TELA_W; subAtual[3] = y1 / NV_TELA_H;
  gfx_rect(tela, 0, GFX_FUNDO_DIN, dinPend[3], 0, 0, 0.0f, dinPend[0], dinPend[1], dinPend[2], 1.0f);
}
static void dinResolverAdiado(void) {
  float aspAnt = gfx_tex_aspect_atual, deslAnt = gfx_desliza_atual, g = gfx_opacidade_grupo, sub[4];
  float ys[2 * DIN_NOP + 2];
  int bl = blendLigado, rec = recorteAtivo, ny = 0, i, k;
  ESC_REAL_INI();
  if (rec) { glDisable(GL_SCISSOR_TEST); recorteAtivo = 0; }
  memcpy(sub, subAtual, sizeof sub);
  gfx_tex_aspect_atual = 0.0f; gfx_desliza_atual = 0.0f; gfx_opacidade_grupo = 1.0f;
  gfxBlend(1);
  glBlendFuncSeparate(GL_ONE_MINUS_DST_ALPHA, GL_ONE, GL_ONE_MINUS_DST_ALPHA, GL_ONE);
  ys[ny++] = 0.0f; ys[ny++] = NV_TELA_H;
  for (i = 0; i < dinNOp; i++) {
    float a = dinOp[i].y, b = dinOp[i].y + dinOp[i].h;
    if (a > 0.0f && a < NV_TELA_H) ys[ny++] = a;
    if (b > 0.0f && b < NV_TELA_H) ys[ny++] = b;
  }
  qsort(ys, (size_t)ny, sizeof ys[0], dinCmpF);
  for (k = 0; k + 1 < ny; k++) {
    float y0 = ys[k], y1 = ys[k + 1], x = 0.0f;
    float xs[DIN_NOP][2]; int nx = 0;
    if (y1 - y0 < 0.5f) continue;
    for (i = 0; i < dinNOp; i++)
      if (dinOp[i].y <= y0 + 0.01f && dinOp[i].y + dinOp[i].h >= y1 - 0.01f) {
        float a = dinOp[i].x, b = dinOp[i].x + dinOp[i].w;
        if (a < 0.0f) a = 0.0f;
        if (b > NV_TELA_W) b = NV_TELA_W;
        if (b > a) { xs[nx][0] = a; xs[nx][1] = b; nx++; }
      }
    // ordena por x0 (insercao: poucos por faixa) e varre os vaos
    for (i = 1; i < nx; i++) {
      float t0 = xs[i][0], t1 = xs[i][1]; int j = i - 1;
      while (j >= 0 && xs[j][0] > t0) { xs[j + 1][0] = xs[j][0]; xs[j + 1][1] = xs[j][1]; j--; }
      xs[j + 1][0] = t0; xs[j + 1][1] = t1;
    }
    for (i = 0; i < nx; i++) {
      if (xs[i][0] > x) dinQuad(x, y0, xs[i][0], y1);
      if (xs[i][1] > x) x = xs[i][1];
    }
    if (x < NV_TELA_W) dinQuad(x, y0, NV_TELA_W, y1);
  }
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  // ALFA 1 SOB OS CARTAZES (#318). Fora deles o degrade (alfa 1) ja fechou o
  // alfa em 1; dentro, o alfa e o que o cartaz deixou, e um cartaz "opaco" com
  // aArte 0,999 ou arte com transparencia deixaria alfa < 1 numa superficie
  // TRANSLUCIDA (NuvioActivity: PixelFormat.TRANSLUCENT, media overlay), e o
  // compositor mostraria o que estiver atras. Um clear so do alfa, com
  // tesoura, em cada retangulo: nenhum fragmento sombreado, o RGB (ja
  // premultiplicado sobre preto) fica igual. Nenhum furo vive ali: os dois
  // furos resolvem o fundo antes de abrir o buraco (gfx_furo, gfx_furo_raio).
  if (dinNOp > 0) {
    float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
    glEnable(GL_SCISSOR_TEST);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    for (i = 0; i < dinNOp; i++) {
      int x0 = (int)floorf(dinOp[i].x * ex + 0.5f), x1 = (int)floorf((dinOp[i].x + dinOp[i].w) * ex + 0.5f);
      int y0 = (int)floorf((NV_TELA_H - (dinOp[i].y + dinOp[i].h)) * ey + 0.5f);
      int y1 = (int)floorf((NV_TELA_H - dinOp[i].y) * ey + 0.5f);
      if (x1 <= x0 || y1 <= y0) continue;
      glScissor(x0, y0, x1 - x0, y1 - y0);
      glClear(GL_COLOR_BUFFER_BIT);
    }
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    if (rec) glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]);
    else glDisable(GL_SCISSOR_TEST);
  }
  gfxBlend(bl);
  memcpy(subAtual, sub, sizeof sub);
  gfx_tex_aspect_atual = aspAnt; gfx_desliza_atual = deslAnt; gfx_opacidade_grupo = g;
  if (rec) { glEnable(GL_SCISSOR_TEST); recorteAtivo = 1; }
  dinNOp = 0;
  ESC_REAL_FIM();
}
// UM CARTAZ OPACO sobre o fundo adiado (ver dinAdiado): guarda dois
// retangulos em cruz, 1 px para dentro e sem os cantos (raio + 1 px), para a
// rampa de borda do SDF e as quinas arredondadas continuarem vendo o fundo.
// Com a tesoura ativa guarda so a parte visivel. Nenhuma chamada GL.
void gfx_mascara_opaca(GfxRect r, float raioPx) {
  float c, m = 1.0f;
  GfxRect a, b;
  if (!dinPendente || !dinAdiado || miniAtiva || snapAtivo || giroOn ||
      gfx_opacidade_grupo < 0.999f) return;
  if (escAtiva != 1.0f) {
    // dinOp fala em px da tela. O encaixe move a borda ate meio pixel: 2 px para dentro.
    r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; raioPx *= escAtiva;
    m = 2.0f;
  }
  c = (raioPx > 0.0f ? raioPx : 0.0f) + m;
  if (r.w < 2.0f * c + 4.0f || r.h < 2.0f * c + 4.0f || dinNOp + 2 > DIN_NOP) return;
  a = (GfxRect){ r.x + c, r.y + m, r.w - 2.0f * c, r.h - 2.0f * m };
  b = (GfxRect){ r.x + m, r.y + c, r.w - 2.0f * m, r.h - 2.0f * c };
  if (recorteAtivo) {
    // recorteBox e em pixels do buffer, origem embaixo: volta ao layout.
    float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
    GfxRect rc = { (float)recorteBox[0] / ex, NV_TELA_H - (float)(recorteBox[1] + recorteBox[3]) / ey,
                   (float)recorteBox[2] / ex, (float)recorteBox[3] / ey };
    GfxRect t[2] = { a, b };
    int i;
    for (i = 0; i < 2; i++) {
      float x0 = t[i].x > rc.x ? t[i].x : rc.x;
      float y0 = t[i].y > rc.y ? t[i].y : rc.y;
      float x1 = t[i].x + t[i].w < rc.x + rc.w ? t[i].x + t[i].w : rc.x + rc.w;
      float y1 = t[i].y + t[i].h < rc.y + rc.h ? t[i].y + t[i].h : rc.y + rc.h;
      if (x1 > x0 && y1 > y0) dinOp[dinNOp++] = (GfxRect){ x0, y0, x1 - x0, y1 - y0 };
    }
    return;
  }
  dinOp[dinNOp++] = a;
  dinOp[dinNOp++] = b;
}

// PAINEL OPACO GRANDE (o miolo solido das ilhas dos Ajustes, sem vidro): o
// interior e um glClear tesourado na cor exata — a mistura de alfa 1 devolve
// a mesma cor e alfa 1 — e so a faixa do canto passa pelo shader, em ate quatro
// pedacos uSub do MESMO rect (o mesmo pixel do desenho inteiro, como em
// gfx_sombra_vazada). Na C9 do dono o miolo da ilha (0,82 tela) era a maior
// camada MISTURADA por quadro dos Ajustes. Sem as condicoes, gfx_cor de sempre.
void gfx_cor_painel(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  GfxRect r0 = r;   // gfx_cor/gfx_rect aplicam a transformacao e a escala sozinhos
  float m, sub[4], ex, ey, area, x0, y0, x1, y1;
  int sx0, sy0, sx1, sy1;
  if (r.w <= 0.0f || r.h <= 0.0f) return;
  if (furoAtivo) { gfx_cor(r0, raio, cr, cg, cb, ca); return; }
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; }
  m = raio * r.h + 2.0f;
  if (raio <= 0.0f || ca * gfx_opacidade_grupo < 0.9999f || snapAtivo || miniAtiva || giroOn ||
      gfxTr.on || subAtual[0] != 0.0f || subAtual[1] != 0.0f ||
      subAtual[2] != 1.0f || subAtual[3] != 1.0f ||
      (nv_grad_ativo && cr == nv_acento_viva[0] && cg == nv_acento_viva[1] && cb == nv_acento_viva[2]) ||
      gfx_osd_mult < 0.999f || gfx_hdr_ui < 0.999f ||
      r.w - 2.0f * m < 64.0f || r.h - 2.0f * m < 64.0f) {
    gfx_cor(r0, raio, cr, cg, cb, ca);
    return;
  }
  ex = (float)telaW / NV_TELA_W; ey = (float)telaH / NV_TELA_H;
  if (gfx_opt_a4_ativo()) {
    int cx0 = recorteAtivo ? (int)recorteBox[0] : 0;
    int cy0 = recorteAtivo ? (int)recorteBox[1] : 0;
    int cx1 = recorteAtivo ? (int)(recorteBox[0] + recorteBox[2]) : telaW;
    int cy1 = recorteAtivo ? (int)(recorteBox[1] + recorteBox[3]) : telaH;
    int ty0 = (int)ceilf((r.y + m) * ey), ty1 = (int)floorf((r.y + r.h - m) * ey);
    sx0 = (int)ceilf((r.x + m) * ex);
    sx1 = (int)floorf((r.x + r.w - m) * ex);
    sy0 = telaH - ty1;
    sy1 = telaH - ty0;
    if (sx0 < cx0) sx0 = cx0;
    if (sy0 < cy0) sy0 = cy0;
    if (sx1 > cx1) sx1 = cx1;
    if (sy1 > cy1) sy1 = cy1;
    if (sx1 - sx0 < 32 || sy1 - sy0 < 32) {
      gfx_cor(r0, raio, cr, cg, cb, ca);
      return;
    }
    int rx0 = (int)floorf(r.x * ex) - 1;
    int rx1 = (int)ceilf((r.x + r.w) * ex) + 1;
    int ry0 = (int)floorf((NV_TELA_H - (r.y + r.h)) * ey) - 1;
    int ry1 = (int)ceilf((NV_TELA_H - r.y) * ey) + 1;
    if (rx0 < cx0) rx0 = cx0;
    if (ry0 < cy0) ry0 = cy0;
    if (rx1 > cx1) rx1 = cx1;
    if (ry1 > cy1) ry1 = cy1;
    dinDescarregar();
    if (ambPendente) gfx_ambiente_descarregar();
    { int recAnt = recorteAtivo;
      GLint boxAnt[4];
      float cc[4];
      memcpy(boxAnt, recorteBox, sizeof boxAnt);
      glGetFloatv(GL_COLOR_CLEAR_VALUE, cc);
      glEnable(GL_SCISSOR_TEST);
      glScissor(sx0, sy0, sx1 - sx0, sy1 - sy0);
      glClearColor(cr, cg, cb, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      glClearColor(cc[0], cc[1], cc[2], cc[3]);
      area = ((float)(sx1 - sx0) / ex * (float)(sy1 - sy0) / ey) / (NV_TELA_W * NV_TELA_H);
      gfx_fill += area; gfx_fill_modo[GFX_COR] += area;
      if (area >= 0.5f) gfx_n_cheio++;
      ambIntacta = 0;
      { const int faixas[4][4] = {
          { rx0, sy1, rx1, ry1 },
          { rx0, ry0, rx1, sy0 },
          { rx0, sy0, sx0, sy1 },
          { sx1, sy0, rx1, sy1 }
        };
        for (int k = 0; k < 4; k++) {
          int bx0 = faixas[k][0], by0 = faixas[k][1], bx1 = faixas[k][2], by1 = faixas[k][3];
          if (bx1 <= bx0 || by1 <= by0) continue;
          recorteAtivo = 1;
          recorteBox[0] = (GLint)bx0; recorteBox[1] = (GLint)by0;
          recorteBox[2] = (GLint)(bx1 - bx0); recorteBox[3] = (GLint)(by1 - by0);
          glEnable(GL_SCISSOR_TEST);
          glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]);
          gfx_rect(r0, 0, GFX_COR, 0, 0, 0, raio, cr, cg, cb, ca);
        } }
      recorteAtivo = recAnt;
      memcpy(recorteBox, boxAnt, sizeof recorteBox);
      if (recAnt) {
        glEnable(GL_SCISSOR_TEST);
        glScissor(boxAnt[0], boxAnt[1], boxAnt[2], boxAnt[3]);
      } else {
        glDisable(GL_SCISSOR_TEST);
      } }
    return;
  }
  if (recorteAtivo || progs[GFX_COR].sub < 0) {
    gfx_cor(r0, raio, cr, cg, cb, ca);
    return;
  }
  // O clear e as faixas so se encontram sem fresta com o miolo alinhado em pixels.
  x0 = (r.x + m) * ex; x1 = (r.x + r.w - m) * ex;
  y0 = (NV_TELA_H - (r.y + r.h - m)) * ey;
  y1 = (NV_TELA_H - (r.y + m)) * ey;
  sx0 = (int)floorf(x0 + 0.5f); sx1 = (int)floorf(x1 + 0.5f);
  sy0 = (int)floorf(y0 + 0.5f); sy1 = (int)floorf(y1 + 0.5f);
  if (x0 != sx0 || x1 != sx1 || y0 != sy0 || y1 != sy1 || sx1 <= sx0 || sy1 <= sy0) {
    gfx_cor(r0, raio, cr, cg, cb, ca);
    return;
  }
  dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();   // o clear do miolo cobriria o fundo
  // o interior: clear na cor do painel
  { float cc[4];
    glGetFloatv(GL_COLOR_CLEAR_VALUE, cc);
    glEnable(GL_SCISSOR_TEST);
    glScissor(sx0, sy0, sx1 - sx0, sy1 - sy0);
    glClearColor(cr, cg, cb, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(cc[0], cc[1], cc[2], cc[3]);
    glDisable(GL_SCISSOR_TEST); }
  area = ((r.w - 2.0f * m) * (r.h - 2.0f * m)) / (NV_TELA_W * NV_TELA_H);
  gfx_fill += area; gfx_fill_modo[GFX_COR] += area;
  if (area >= 0.5f) gfx_n_cheio++;
  ambIntacta = 0;
  // a faixa do canto, em pedacos do mesmo rect
  memcpy(sub, subAtual, sizeof sub);
  { // uSub conta do topo, como o rect.
    const float f[4][4] = {
      { 0, 0, 1, m / r.h }, { 0, 1 - m / r.h, 1, 1 },
      { 0, m / r.h, m / r.w, 1 - m / r.h }, { 1 - m / r.w, m / r.h, 1, 1 - m / r.h } };
    int k;
    for (k = 0; k < 4; k++) {
      memcpy(subAtual, f[k], sizeof subAtual);
      gfx_rect(r0, 0, GFX_COR, 0, 0, 0, raio, cr, cg, cb, ca);
    }
    subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f; }
}

void gfx_anel(GfxRect r, float raio, float esp,
              float cr, float cg, float cb, float ca) {
  if (r.h <= 0.0f || esp <= 0.0f) return;
  // Contorno de foco (cor do destaque ou branco grosso): no cartao sai, que ele ja cresce; no
  // controle pequeno vira uma camada clara, para nao ficar sem aviso.
  if (ajustes_player_foco && ca > 0.30f && r.h > 20.0f && r.w > 20.0f &&
      ((cr == nv_acento_viva[0] && cg == nv_acento_viva[1] && cb == nv_acento_viva[2]) ||
       (cr > 0.9f && cg > 0.9f && cb > 0.9f && ca > 0.55f && esp >= 1.9f))) {
    if (r.h < 130.0f) { focoPintando++; gfx_cor(r, raio, 1, 1, 1, 0.16f * ca); focoPintando--; }
    return;
  }
  // A ring has no fill: past max(corner, stroke) + 2 px inside the rect the
  // shader writes alpha 0. Large rings draw only the four border strips (same
  // rect, other uSub, so each fragment is identical to the whole draw). Only
  // the corners need the radius; between them the edges are stroke + 2 thick.
  { float m = (raio * r.h > esp ? raio * r.h : esp) + 2.0f, e = esp + 2.0f;
    if (r.w * r.h >= 40000.0f && r.w > 4.0f * m && r.h > 4.0f * m && progs[GFX_ANEL].sub >= 0) {
      float x0 = m / r.w, x1 = 1.0f - x0, y0 = m / r.h, y1 = 1.0f - y0;
      float ex = e / r.w, ey = e / r.h;
      const float f[8][4] = { { 0, 0, x0, y0 }, { x1, 0, 1, y0 }, { 0, y1, x0, 1 }, { x1, y1, 1, 1 },
                              { x0, 0, x1, ey }, { x0, 1 - ey, x1, 1 },
                              { 0, y0, ex, y1 }, { 1 - ex, y0, 1, y1 } };
      int k;
      if (ambPendente) gfx_ambiente_descarregar();   // keeps a deferred Dynamic background deferred
      for (k = 0; k < 8; k++) {
        memcpy(subAtual, f[k], sizeof subAtual);
        gfx_rect(r, 0, GFX_ANEL, 0, esp / r.h, 0, raio, cr, cg, cb, ca);
      }
      subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f;
      return;
    } }
  gfx_rect(r, 0, GFX_ANEL, 0, esp / r.h, 0, raio, cr, cg, cb, ca);
}
void gfx_arco(GfxRect r, float esp, float ini, float frac,
              float cr, float cg, float cb, float ca) {
  if (r.h <= 0.0f || frac <= 0.0f) return;
  gfx_desliza_atual = ini;
  gfx_rect(r, 0, GFX_ANEL, 0, esp / r.h, frac >= 0.999f ? 0.0f : -frac, 0.5f, cr, cg, cb, ca);
  gfx_desliza_atual = 0.0f;
}
// CONCENTRICO: o rect cresce g = folga + esp de cada lado e o raio em pixels
// cresce o MESMO g. Com o raio normalizado copiado da peca (o erro comum), o
// canto do anel fica mais fechado que o da peca e o vao entre os dois engorda
// na diagonal — ou afina, quando a peca e mais redonda que o anel.
void gfx_anel_fora(GfxRect peca, float raio, float folga, float esp,
                   float cr, float cg, float cb, float ca) {
  float g = folga + esp;
  GfxRect r = { peca.x - g, peca.y - g, peca.w + 2.0f * g, peca.h + 2.0f * g };
  if (peca.h <= 0.0f) return;
  gfx_anel(r, (raio * peca.h + g) / r.h, esp, cr, cg, cb, ca);
}
void gfx_cartao_foco_vidro(GfxRect r, float raio, float foco, float alfa,
                           float cr, float cg, float cb) {
  float f, luminancia, lavagem, baseR, baseG, baseB;
  GfxRect halo;
  if (r.w <= 0.0f || r.h <= 0.0f || alfa <= 0.001f) return;
  f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco);
  if (ajustes_vidro()) {   // vidro: superficie fina + contorno branco, sem mancha
    gfx_vidro_painel(r, raio, 0.45f, alfa);
    if (f > 0.01f) gfx_anel(r, raio, 3.0f, cr, cg, cb, 0.96f * f * alfa);
    return;
  }
  luminancia = cr * 0.2126f + cg * 0.7152f + cb * 0.0722f;
  lavagem = 0.29f * (1.0f - 0.48f * (luminancia > 0.65f ? (luminancia - 0.65f) / 0.35f : 0.0f));
  baseR = 0.057f + cr * 0.028f;
  baseG = 0.062f + cg * 0.028f;
  baseB = 0.078f + cb * 0.032f;
  if (f > 0.001f) {
    float folga = 0.38f;
    halo.x = r.x - r.h * folga;
    halo.y = r.y - r.h * folga;
    halo.w = r.w + r.h * folga * 2.0f;
    halo.h = r.h * (1.0f + folga * 2.0f);
    gfx_rect(halo, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             cr, cg, cb, 0.44f * f * alfa);
  }
  // O fundo deixa transparecer o painel de tras; duas passadas leves criam a
  // lavagem de cor e a reflexao larga de vidro sem contorno nem degraus.
  gfx_cor(r, raio, baseR, baseG, baseB, alfa * (0.93f - 0.08f * f));
  if (f > 0.001f) {
    gfx_rect(r, 0, GFX_VEU_CARD, 0, 0, 0, raio,
             cr, cg, cb, lavagem * f * alfa);
    gfx_brilho_topo(r, raio, 0.38f, 0.88f, 0.92f, 1.0f, 0.13f * f * alfa);
  }
}
// Cor do miolo do vidro: 0,16 e um degrau ACIMA do fundo escuro da pagina, e
// nao um preto — sobre #0D0D0D um miolo preto some e so o aro sobra.
#define VIDRO_MIOLO 0.16f
static float vidroTom(float cinza);
// VIDRO SEM CONTORNO (dono, 29-30/09: "tirar o contorno", "bem glass mesmo").
// O fio de 1,5 px fazia cada componente ler como caixa desenhada; a separacao
// vem do miolo translucido e, no foco, do aro na cor do realce.
// O VIDRO — port do pipeline de vidro do PlxNative (github.com/GLinnik21/plx-native,
// commit 9d2777fe; GPL-3.0-or-later, Copyright (c) 2026 Gleb Linnik and
// contributors; ver docs/CREDITS.md). De rust-modules/gfx/src/gfx.rs: a captura
// da regiao atras das superficies (glCopyTexSubImage2D, BLUR_REACH 68 e a folga
// de 20 do BLUR_MARGIN), duas reducoes pela metade, o Kawase de 4 amostras de
// shaders/fs_blur.frag em 1/4 (BLUR_TAPS 0,35 e 0,75 texel) e a subida a 1/2
// (BLUR_UP_TAP 1,25 texel do alvo) — 5 passadas —, e o tile de dither TPDF
// (noise_tex, lowbias32). De shaders/fs_glass.frag: o corpo do GFX_VIDRO.
// Daqui: os alvos em coordenada de tela (o vAmb le o backdrop sem conta), o
// reuso entre quadros pelo hash dos desenhos (vidroDesenho) e o caminho chapado.
//
// O FOSCO ANTIGO lia a luz de 320x180 da PALETA do titulo, nao o que esta atras
// do painel: com um titulo verde o vidro sobre cinza saia verde (dono, 14/10:
// "o glass UI no frost ta tendo aberracao de cor, ficando meio verde"). Agora
// a fonte e a propria tela (tests/vidro_neutro.sh).
//
// COM VIDEO VIVO POR BAIXO a tela nao e o fundo (o plano de video fica atras
// dela, pelo alfa 0 do furo): o player avisa por quadro e o vidro sai chapado.
#define VID_RUIDO_N 256
static GLuint vidGrab, vidH2, vidH2Fbo, vidQa, vidQaFbo, vidQb, vidQbFbo, vidRuido, vidProg;
static GLuint vidSlot[VID_NSLOTS], vidSlotFbo[VID_NSLOTS], vidFundo, vidFundoFbo, vidBackdrop;
static float vidroSlotReg[VID_NSLOTS][VID_NREG][4];
static int vidroSlotNReg[VID_NSLOTS];
static GLint vidLocR, vidLocT, vidLocO, vidLocUp;
static int vidW, vidH, vidFalhou;
// Blur budget: the half-res target never exceeds 960x540 (the 1080p chain), so
// a 4K screen pays the 1080p fill and blurs the same in layout units.
static int vidBw, vidBh;
void gfx_vidro_fosco_bloquear(void) { foscoBloq = 1; }
// A full-screen veil was just drawn over the glasses so far: they are now plain
// backdrop, so a modal island over them frosts instead of going flat.
void gfx_vidro_cobrir(void) { vidroNVidros = 0; }
// O vidro ja esta na tela pela copia do piso: quem desenha dentro dele tem de
// continuar contando como coberto, igual ao quadro em que ele foi pintado.
void gfx_vidro_registrar(GfxRect r) {
  if (r.w <= 0.0f || r.h <= 0.0f || vidroNVidros >= VID_N || !progs[GFX_VIDRO].prog) return;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; }
  vidroIlhas[vidroNVidros] = 0;
  { const float tela[4] = { r.x, r.y, r.x + r.w, r.y + r.h };
    memcpy(vidroVidros[vidroNVidros++], tela, sizeof tela); }
}
int gfx_vidro_com_fonte, gfx_vidro_chapados;
int gfx_vidro_area;   // glass area (px^2) drawn this frame

static const char *VID_VS =
  NV_GLSL_PREFIXO
  "#define NV_HP highp\n"
  "attribute vec2 aPos;\n"
  "uniform NV_HP vec4 uR;\n"
  "varying NV_HP vec2 vC;\n"
  "void main(){ vC = mix(uR.xy, uR.zw, aPos); gl_Position = vec4(vC * 2.0 - 1.0, 0.0, 1.0); }\n";
static const char *VID_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n#define NV_HP highp\n#else\n#define NV_HP mediump\n#endif\n"
  "varying NV_HP vec2 vC;\n"
  "uniform sampler2D uT;\n"
  "uniform NV_HP vec2 uO;\n"
  "uniform float uUp;\n"
  "void main(){\n"
  "  if (uUp > 0.5) {\n"
  "    vec4 c = texture2D(uT, vC + vec2(-2.0 * uO.x, 0.0));\n"
  "    c += texture2D(uT, vC + vec2( 2.0 * uO.x, 0.0));\n"
  "    c += texture2D(uT, vC + vec2(0.0, -2.0 * uO.y));\n"
  "    c += texture2D(uT, vC + vec2(0.0,  2.0 * uO.y));\n"
  "    c += 2.0 * texture2D(uT, vC + vec2(-uO.x, -uO.y));\n"
  "    c += 2.0 * texture2D(uT, vC + vec2( uO.x, -uO.y));\n"
  "    c += 2.0 * texture2D(uT, vC + vec2(-uO.x,  uO.y));\n"
  "    c += 2.0 * texture2D(uT, vC + vec2( uO.x,  uO.y));\n"
  "    gl_FragColor = c * (1.0 / 12.0);\n"
  "    return;\n"
  "  }\n"
  "  vec4 c = texture2D(uT, vC + vec2( uO.x,  uO.y));\n"
  "  c += texture2D(uT, vC + vec2(-uO.x,  uO.y));\n"
  "  c += texture2D(uT, vC + vec2( uO.x, -uO.y));\n"
  "  c += texture2D(uT, vC + vec2(-uO.x, -uO.y));\n"
  "  gl_FragColor = c * 0.25;\n"
  "}\n";

static int vidGrabFalhou;   // sem memoria: nao tenta de novo a cada quadro
static void vidLiberar(void) {
  GLuint t[5] = { vidGrab, vidH2, vidQa, vidQb, vidRuido }, f[3] = { vidH2Fbo, vidQaFbo, vidQbFbo };
  glDeleteTextures(5, t); glDeleteFramebuffers(3, f);
  vidGrab = vidH2 = vidQa = vidQb = vidRuido = vidH2Fbo = vidQaFbo = vidQbFbo = 0; vidGrabFalhou = 0;
  if (vidProg) glDeleteProgram(vidProg);
  vidProg = 0; vidW = vidH = 0;
  glDeleteTextures(VID_NSLOTS, vidSlot); glDeleteFramebuffers(VID_NSLOTS, vidSlotFbo);
  memset(vidSlot, 0, sizeof vidSlot); memset(vidSlotFbo, 0, sizeof vidSlotFbo);
  memset(vidroSlotValido, 0, sizeof vidroSlotValido);
  memset(vidroSlotNReg, 0, sizeof vidroSlotNReg);
  glDeleteTextures(1, &vidFundo); glDeleteFramebuffers(1, &vidFundoFbo);
  vidFundo = vidFundoFbo = 0; fundoValido = 0;
  glDeleteTextures(1, &vidModalTmp); glDeleteFramebuffers(1, &vidModalTmpFbo);
  glDeleteTextures(1, &vidModalTex); glDeleteFramebuffers(1, &vidModalFbo);
  vidModalTmp = vidModalTmpFbo = vidModalTex = vidModalFbo = 0;
  vidModalW = vidModalH = vidModalValido = vidModalCapturadoQuadro = 0;
  glDeleteTextures(1, &vidBackdrop); vidBackdrop = 0;
  retidoValido = retidoQuadro = retidoFalhou = 0;
  gfx_tex_esquecer(0);
}
static GLuint vidTex(int w, int h, GLenum fmt) {
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return t;
}
// Alvo de render: GL_RGB, o formato que a C9 desenha certo (ambCriarAlvos);
// RGBA so se o RGB nao fechar o FBO.
static int vidAlvo(GLuint *t, GLuint *f, int w, int h) {
  static const GLenum fmt[2] = { GL_RGB, GL_RGBA };
  int i;
  for (i = 0; i < 2; i++) {
    *t = vidTex(w, h, fmt[i]);
    glGenFramebuffers(1, f);
    glBindFramebuffer(GL_FRAMEBUFFER, *f);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *t, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) return 1;
    glDeleteFramebuffers(1, f); glDeleteTextures(1, t); *f = *t = 0;
  }
  return 0;
}
// lowbias32 (Chris Wellons), como no noise_tex deles.
static unsigned vidHash32(unsigned x) {
  x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
  return x;
}
// O tile TPDF: a media de dois hashes independentes e triangular em [0, 255];
// o shader o centra e escala a +-1 LSB (2/255).
static void vidRuidoPreparar(void) {
  unsigned char *px;
  unsigned i;
  if (vidRuido) return;
  px = malloc(VID_RUIDO_N * VID_RUIDO_N * 4);
  if (!px) return;
  for (i = 0; i < VID_RUIDO_N * VID_RUIDO_N; i++) {
    unsigned a = vidHash32(i ^ 0x9E3779B9u) >> 24, b = vidHash32(i ^ 0x85EBCA6Bu) >> 24;
    px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = (unsigned char)((a + b + 1) / 2); px[i * 4 + 3] = 255;
  }
  glActiveTexture(GL_TEXTURE0);
  glGenTextures(1, &vidRuido);
  glBindTexture(GL_TEXTURE_2D, vidRuido);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, VID_RUIDO_N, VID_RUIDO_N, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glBindTexture(GL_TEXTURE_2D, 0);
  gfx_tex_esquecer(0);
  free(px);
}
// A copia da tela (vidGrab, tela cheia) e o meio alvo H2 so nascem no primeiro
// caminho que os usa: a Home com o fundo retido nao le a tela, e o H2 so entra
// acima de 2x a cadeia (4K, larguras impares). ~7 MiB a menos em 1080p.
// NUVIO_OPT_OFF=vidpreguica: os dois junto com os outros, como antes.
static int vidPreguica(void) {
  static int ligado = -1;
  if (ligado < 0) { const char *e = getenv("NUVIO_OPT_OFF"); ligado = !(e && gfxOptContem(e, "vidpreguica")); }
  return ligado;
}
// Liga (criando) a copia da tela na unidade ativa. 0 = sem memoria: chapado.
static int vidGrabLigar(void) {
  if (vidGrab) { glBindTexture(GL_TEXTURE_2D, vidGrab); return 1; }
  if (vidGrabFalhou) return 0;
  while (glGetError() != GL_NO_ERROR) { }
  vidGrab = vidTex(telaW, telaH, GL_RGB);
  gfx_tex_esquecer(0);
  if (vidGrab && glGetError() != GL_OUT_OF_MEMORY) return 1;
  glDeleteTextures(1, &vidGrab); vidGrab = 0; vidGrabFalhou = 1;
  return 0;
}
static int vidH2Preparar(void) {
  GLint ant;
  int ok;
  if (vidH2) return 1;
  ant = fboLigado();
  glActiveTexture(GL_TEXTURE0);
  ok = vidAlvo(&vidH2, &vidH2Fbo, vidBw, vidBh);
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  gfx_tex_esquecer(0);
  if (!ok) { printf("[vidro] alvos do desfoque incompletos: vidro chapado\n"); vidLiberar(); vidFalhou = 1; }
  return ok;
}
static int vidPreparar(void) {
  GLint ant;
  GLuint vs, fs;
  GLint ok = 0;
  if (vidFalhou) return 0;
  if (vidW == telaW && vidH == telaH && vidQa) return 1;
  if (vidW) vidLiberar();
  ant = fboLigado();
  glActiveTexture(GL_TEXTURE0);
  if (!vidProg) {
    vidProg = glCreateProgram();
    vs = compila(GL_VERTEX_SHADER, VID_VS); fs = compila(GL_FRAGMENT_SHADER, VID_FS);
    glAttachShader(vidProg, vs); glAttachShader(vidProg, fs);
    glBindAttribLocation(vidProg, 0, "aPos");
    linkOcorreu = 1;
    glLinkProgram(vidProg);
    glDeleteShader(vs); glDeleteShader(fs);
    glGetProgramiv(vidProg, GL_LINK_STATUS, &ok);
    if (!ok) { printf("[vidro] desfoque sem programa: vidro chapado\n"); vidFalhou = 1; return 0; }
    vidLocR = glGetUniformLocation(vidProg, "uR");
    vidLocT = glGetUniformLocation(vidProg, "uT");
    vidLocO = glGetUniformLocation(vidProg, "uO");
    vidLocUp = glGetUniformLocation(vidProg, "uUp");
  }
  // A copia da tela e sempre GL_RGB: glCopyTexSubImage2D aceita destino com
  // menos canais que o alvo lido, de RGB565 a RGBA8.
  if (!vidPreguica()) vidGrab = vidTex(telaW, telaH, GL_RGB);
  vidBw = telaW / 2 < 960 ? telaW / 2 : 960; vidBh = telaH / 2 < 540 ? telaH / 2 : 540;
  { int qw = vidBw / 2 > 0 ? vidBw / 2 : 1, qh = vidBh / 2 > 0 ? vidBh / 2 : 1;
    int ew = qw / 2 > 0 ? qw / 2 : 1, eh = qh / 2 > 0 ? qh / 2 : 1;
    ok = (vidPreguica() || vidAlvo(&vidH2, &vidH2Fbo, vidBw, vidBh)) &&
         vidAlvo(&vidQa, &vidQaFbo, qw, qh) &&
         vidAlvo(&vidQb, &vidQbFbo, ew, eh); }
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  gfx_tex_esquecer(0);
  vidW = telaW; vidH = telaH;
  if (!ok) { printf("[vidro] alvos do desfoque incompletos: vidro chapado\n"); vidLiberar(); vidFalhou = 1; return 0; }
  return 1;
}
// Uma passada do desfoque: `src` -> alvo `fbo` (w x h), so na regiao uv
// (x0, y0, x1, y1, origem embaixo), amostras a +-o em UV.
static void vidPassada(GLuint src, GLuint fbo, int w, int h, const float uv[][4], int n, float ox, float oy, int up) {
  int i;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, w, h);
  // Nothing outside the regions is read (vidroFundoFechar), so a tiler need not
  // load the old target. A clear, not the discard: defined contents (#318).
  glClear(GL_COLOR_BUFFER_BIT);
  glUniform2f(vidLocO, ox, oy);
  glUniform1f(vidLocUp, up ? 1.0f : 0.0f);
  glBindTexture(GL_TEXTURE_2D, src);
  for (i = 0; i < n; i++) {
    glUniform4f(vidLocR, uv[i][0], uv[i][1], uv[i][2], uv[i][3]);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gfx_vidro_fill += (double)w * h * (uv[i][2] - uv[i][0]) * (uv[i][3] - uv[i][1]) /
                      ((double)telaRealW * telaRealH);
  }
  gfx_vidro_passadas++;
  if (perftv_enabled) perftv_blur++;
}
// Captura e desfoca as `n` regioes `reg` (layout de tela) da tela atual em
// `dst` (vidFundo or a slot, 1/4 of the 1080p chain). Each pass binds its
// target once and draws every region.
static int vidCapturar(const float reg[][4], int n, GLuint dst, GLuint dstFbo, GLuint source, int ateTresPassadas) {
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H, uv[VID_NREG][4], fq;
  int x0, y0, x1, y1, qw, qh, ew, eh, tesoura, i, k = 0;
  double copia = 0.0;
  GLint fboAnt, vp[4];
  if (!vidPreparar()) return 0;
  // A regiao com a folga de 6 texels de 1/4: cobre VID_ALCANCE e a extensao
  // +-2 do Dual Kawase upsample sem vazar fora das regioes capturadas.
  qw = vidBw / 2 > 0 ? vidBw / 2 : 1; qh = vidBh / 2 > 0 ? vidBh / 2 : 1;
  ew = qw / 2 > 0 ? qw / 2 : 1; eh = qh / 2 > 0 ? qh / 2 : 1;
  fq = 6.0f;
  for (i = 0; i < n && k < VID_NREG; i++) {
    float *u = uv[k];
    x0 = (int)floorf(reg[i][0] * ex); x1 = (int)ceilf(reg[i][2] * ex);
    y0 = (int)floorf((NV_TELA_H - reg[i][3]) * ey); y1 = (int)ceilf((NV_TELA_H - reg[i][1]) * ey);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > telaW) x1 = telaW;
    if (y1 > telaH) y1 = telaH;
    if (x1 <= x0 || y1 <= y0) continue;
    u[0] = (float)x0 / telaW - fq / qw; u[1] = (float)y0 / telaH - fq / qh;
    u[2] = (float)x1 / telaW + fq / qw; u[3] = (float)y1 / telaH + fq / qh;
    if (u[0] < 0.0f) u[0] = 0.0f;
    if (u[1] < 0.0f) u[1] = 0.0f;
    if (u[2] > 1.0f) u[2] = 1.0f;
    if (u[3] > 1.0f) u[3] = 1.0f;
    k++;
  }
  if (!k) return 0;
  if (!ateTresPassadas && telaW > 2 * vidBw && !vidH2Preparar()) return 0;
  if (!source) { glActiveTexture(GL_TEXTURE0); if (!vidGrabLigar()) return 0; }
  GFX_OUTRO_INI();
  fboAnt = fboLigado();
  glGetIntegerv(GL_VIEWPORT, vp);
  tesoura = glIsEnabled(GL_SCISSOR_TEST);
  if (tesoura) glDisable(GL_SCISSOR_TEST);
  glActiveTexture(GL_TEXTURE0);
  if (!source || !gpun_opt_b2()) glBindTexture(GL_TEXTURE_2D, vidGrab);
  // A retained clean backdrop (source) needs no copy of the live screen.
  for (i = 0; !source && i < k; i++) {
    x0 = (int)floorf(uv[i][0] * telaW); x1 = (int)ceilf(uv[i][2] * telaW);
    y0 = (int)floorf(uv[i][1] * telaH); y1 = (int)ceilf(uv[i][3] * telaH);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x0, y0, x1 - x0, y1 - y0);
    copia += (double)(x1 - x0) * (y1 - y0);
  }
  glDisable(GL_BLEND);
  glUseProgram(vidProg);
  glUniform1i(vidLocT, 0);
  // Down to 1/4 of the 1080p chain as box filters: four bilinear taps at +-o
  // texels average a 2o+2 square. Uncapped, the old 2x2 to 1/2 then 2x2 to
  // 1/4 is one 4x4 box (one pass); capped (4K) a 4x4 box to 960x540 first.
  if (!ateTresPassadas && telaW > 2 * vidBw) {
    float o = (float)telaW / vidBw * 0.5f - 1.0f;
    vidPassada(source ? source : vidGrab, vidH2Fbo, vidBw, vidBh, uv, k, o / telaW, o / telaH, 0);
    vidPassada(vidH2, vidQaFbo, qw, qh, uv, k, 0.0f, 0.0f, 0);
  } else {
    float o = (float)telaW / qw * 0.5f - 1.0f;
    vidPassada(source ? source : vidGrab, vidQaFbo, qw, qh, uv, k, o / telaW, o / telaH, 0);
  }
  if (efeitosLeves || ajustes_vidro_qualidade() == 3) {
    vidPassada(vidQa, dstFbo, qw, qh, uv, k, 1.0f / qw, 1.0f / qh, 0);
  } else {
    vidPassada(vidQa, vidQbFbo, ew, eh, uv, k, 1.0f / qw, 1.0f / qh, 0);
    vidPassada(vidQb, dstFbo, qw, qh, uv, k, 0.5f / ew, 0.5f / eh, 1);
  }
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
  glViewport(vp[0], vp[1], vp[2], vp[3]);
  if (tesoura) glEnable(GL_SCISSOR_TEST);
  if (blendLigado) glEnable(GL_BLEND);
  progAtual = -1; texAtual = 0;
  gfx_vidro_capturas++;
  gfx_vidro_copia += copia / ((double)telaRealW * telaRealH);
  GFX_OUTRO_FIM();
  return 1;
}

// Blur last frame's regions from the backdrop before foreground draws. Every
// changed backdrop captures immediately, including cuts during fades.
static float fundoReg[VID_NREG][4];
static int fundoNReg;
static int vidroFrost(void) {
  int q = ajustes_vidro_qualidade();
  return q == 0 || q == 2 || q == 3;
}
// Copies the whole clean backdrop (the screen before foreground) into
// vidBackdrop. 0 = no texture (allocation failed): callers copy live regions.
static int vidReter(void) {
  if (retidoFalhou) return 0;
  glActiveTexture(GL_TEXTURE0);
  if (!vidBackdrop) {
    vidBackdrop = vidTex(telaW, telaH, GL_RGB);
    if (!vidBackdrop || glGetError() == GL_OUT_OF_MEMORY) {
      glDeleteTextures(1, &vidBackdrop); vidBackdrop = 0; retidoFalhou = 1;
      glBindTexture(GL_TEXTURE_2D, 0); texAtual = 0;
      return 0;
    }
  } else glBindTexture(GL_TEXTURE_2D, vidBackdrop);
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, telaW, telaH);
  glBindTexture(GL_TEXTURE_2D, 0); texAtual = 0;
  gfx_vidro_copia += (double)telaW * telaH / ((double)telaRealW * telaRealH);
  memcpy(retidoDep, vidroDep, sizeof retidoDep);
  retidoHash = vidroHash; retidoValido = 1;
  return 1;
}
static void vidroFundoFechar(void) {
  // Last frame's read regions plus VID_FOLGA: a glass that scrolled a few px
  // (detail page, title -> season tabs) stays inside them instead of forcing a
  // second, full-screen capture every frame of the scroll.
  float reg[VID_NREG][4];
  int n = vidroNRegAnt, i, fora = 0;
  int ativo = ajustes_vidro() && vidroFrost();
  // VID_FOLGA is speculative reuse slack. A keyed crossfade recaptures for the
  // new step anyway, so the slack only enlarges the copy without buying reuse.
  float folga = fundoPasso >= 0 ? 0.0f : VID_FOLGA;
  for (i = 0; i < n; i++) {
    reg[i][0] = vidroRegAnt[i][0] - folga; reg[i][1] = vidroRegAnt[i][1] - folga;
    reg[i][2] = vidroRegAnt[i][2] + folga; reg[i][3] = vidroRegAnt[i][3] + folga;
  }
  fundoFim = 2;
  if (gfx_quadro_n < 3 || foscoBloq || !ajustes_vidro_fosco() || efeitosMinimos) return;
  if (!vidPreparar()) return;
  // No glass last frame (frost just resumed or appeared): its regions are
  // unknown, so blur the whole screen once, before foreground, instead of one
  // capture per glass. Not for smoked glass or over a video hole: no backdrop read.
  if (!n && !vidroNModalRegAnt && !vidroNFuros && ativo) {
    reg[0][0] = reg[0][1] = 0; reg[0][2] = NV_TELA_W; reg[0][3] = NV_TELA_H; n = 1;
  }
  // A copia le a TELA: o fundo da Dinamica adiado tem de sair nela antes
  // (dinAdiado), senao a copia fica com o framebuffer transparente do
  // clear e o vidro le preto/lixo ate a proxima mudanca de hash — a faixa
  // que pisca no "Apple TV + frost". Os outros pontos de leitura da tela
  // (furo, mini, alvo) ja resolvem o fundo; aqui faltava.
  dinDescarregar();
  if (fundoPasso < 0) fundoPassoCap = -1;   // a later crossfade starts with a fresh capture
  if (!n && vidroNModalRegAnt) {
    fundoNReg = 0; fundoValido = 0; fundoFim = 1;
    return;
  }
  for (i = 0; i < vidroNRegAnt; i++) fora |= !vidroRegContem(fundoReg, fundoNReg, vidroRegAnt[i]);
  canalFonteQuadro = (ultimoFundoCanalTex && !fundoDepois && !dinPendente && !dinAdiado) ? ultimoFundoCanalTex : 0;
  retidoQuadro = !canalFonteQuadro && retidoValido && retidoHash == vidroHash;
  if (!canalFonteQuadro && !retidoQuadro && fundoPasso < 0 && ativo)
    retidoQuadro = vidReter();
  if (!fundoValido || fora || (fundoPasso >= 0 ? fundoPasso != fundoPassoCap : fundoHash != vidroHash)) {
#ifdef NV_SHOT_HOOKS
    if (!fundoValido || fundoHash != vidroHash) gfx_vidro_copia_com_din_adiado += dinAdiado;
#endif
    fundoValido = 0;
    if (!vidFundo) {
      GLint ant = fboLigado();
      int ok = vidAlvo(&vidFundo, &vidFundoFbo, vidBw / 2, vidBh / 2);
      glBindTexture(GL_TEXTURE_2D, 0);
      glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
      gfx_tex_esquecer(0);
      if (!ok) return;
    }
    // Copy only the regions it blurs: a full-screen copy on every changed
    // frame (each Home hero crossfade frame) cost a screen of bandwidth.
    GLuint src = canalFonteQuadro ? canalFonteQuadro : (retidoQuadro ? vidBackdrop : 0);
    if (n && !vidCapturar((const float (*)[4])reg, n, vidFundo, vidFundoFbo, src, 0)) return;
    memcpy(fundoReg, reg, n * sizeof fundoReg[0]); fundoNReg = n;
    for (i = 0; i < n; i++) {   // past a screen edge there is nothing to read
      float *f = fundoReg[i];
      if (f[0] <= 0.0f) f[0] = -1e9f;
      if (f[1] <= 0.0f) f[1] = -1e9f;
      if (f[2] >= NV_TELA_W) f[2] = 1e9f;
      if (f[3] >= NV_TELA_H) f[3] = 1e9f;
    }
    memcpy(fundoDep, vidroDep, sizeof fundoDep);
    fundoHash = vidroHash; fundoPassoCap = fundoPasso; fundoValido = 1;
  }
  fundoFim = 1;
}

// O backdrop desfocado para o vidro `r` (layout de tela), ou 0 = chapado.
static GLuint vidroFonte(GfxRect r, int somenteRegiao) {
  // The home chrome can draw between glass regions: its bounding box defeats
  // region sharing and causes four copies + twenty blur draws per frame.
  // Share the backdrop only until an intervening backdrop draw reaches the
  // next glass's sampling region (for example, a modal's full-screen veil).
  // Cross-frame reuse only while vidroHash matches and this glass reads only
  // what last frame's glasses read (the hash covers just that): any change
  // there forces a recapture, so a stale backdrop is never sampled after a
  // transition.
  // Each capture point of the frame is a slot: a glass whose read region an
  // intervening draw reached moves to the next slot. A slot is reused across
  // frames while vidroHash at its point matches and no earlier slot was
  // recaptured this frame (its pixels may sit under this one's read region).
  float lido[4] = { r.x - VID_ALCANCE, r.y - VID_ALCANCE, r.x + r.w + VID_ALCANCE, r.y + r.h + VID_ALCANCE };
  unsigned hash;
  int sl;
  GLuint *tex, *fbo;
  if (gfx_quadro_n < 3) return 0;
  vidroUne(vidroLeCur, lido[0], lido[1], lido[2], lido[3]);
  if (!somenteRegiao) {
    if (fundoDepois) vidroRegUne(vidroModalRegCur, &vidroNModalRegCur, lido);
    else vidroRegUne(vidroRegCur, &vidroNRegCur, lido);
  }
  // Backdrop-only source; the old path below only for a glass over a
  // full-screen draw after the backdrop (modal veil) or without a copy.
  if (gfx_vidro_so_fundo && !somenteRegiao) {
    if (!fundoFim) vidroFundoFechar();
    // A new region misses for one frame and takes the slot path below.
    if (fundoFim == 1 && !fundoDepois && vidroRegContem(fundoReg, fundoNReg, lido)) return vidFundo;
  }
  if (fundoDepois || somenteRegiao) vidroRegModal(lido, lido, 0.0f);
  const int optB2 = gpun_opt_b2();
  int modalHashOk = 1;
  if (!vidQa || vidW != telaW || vidH != telaH) { if (!vidPreparar()) return 0; }
  else if (vidroSlot >= 0 && vidroSlotValido[vidroSlot] &&
           vidroRegContem(vidroSlotReg[vidroSlot], vidroSlotNReg[vidroSlot], lido) &&
           !vidroCruza(vidroDesde, lido)) {
    if (optB2 && vidroSlotRecap[vidroSlot])
      vidroUne(vidroRecapBox, r.x, r.y, r.x + r.w, r.y + r.h);
    return vidSlot[vidroSlot];
  }
  if (fundoDepois && optB2) {
    int miFound = -1;
    for (int mi = 0; mi < vidroNModalRegAnt; mi++)
      if (vidroContem(vidroModalRegAnt[mi], lido)) { miFound = mi; break; }
    if (miFound < 0) {
      for (int mi = 0; mi < vidroNModalRegAnt; mi++)
        if (vidroContem(vidroModalBoxAnt[mi], lido)) { miFound = mi; break; }
    }
    if (miFound < 0) {
      hash = vidroHashModal;
      modalHashOk = 0;
    } else if (vidroSlot < 0) {
      hash = 2166136261u;
      for (int mi = 0; mi < vidroNModalRegAnt; mi++)
        vidroSomaBuf(&hash, &vidroModalRegHash[mi], sizeof vidroModalRegHash[mi]);
    } else {
      hash = vidroModalRegHash[miFound];
    }
  } else {
    hash = fundoDepois ? vidroHashModal : vidroHash;
  }
  sl = vidroSlot + 1 < VID_NSLOTS ? vidroSlot + 1 : VID_NSLOTS - 1;
  tex = &vidSlot[sl]; fbo = &vidSlotFbo[sl];
  if (!*tex) {
    GLint ant = fboLigado();
    int ok = vidAlvo(tex, fbo, vidBw / 2, vidBh / 2);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
    gfx_tex_esquecer(0);
    if (!ok) return 0;
  }
  memset(vidroDesde, 0, sizeof vidroDesde);
  if (!((optB2 ? (modalHashOk && !vidroCruza(vidroRecapBox, lido)) : !vidroRecapturou) &&
        vidroSlotValido[sl] && vidroSlotHash[sl] == hash &&
        vidroRegContem(vidroSlotReg[sl], vidroSlotNReg[sl], lido))) {
    float reg[VID_NREG][4] = {{ 0, 0, NV_TELA_W, NV_TELA_H }};
    int n = 1;
    if (fundoDepois || somenteRegiao) {
      float folga = !somenteRegiao && vidroSlot < 0 ? VID_FOLGA : 0.0f;
      vidroRegModal(reg[0], lido, folga);
      // The first modal glass can capture the previous frame's neighboring
      // panels too. A draw that reaches the next glass still forces its own slot.
      if (!somenteRegiao && vidroSlot < 0) {
        for (int i = 0; i < vidroNModalRegAnt; i++) {
          float ant[4];
          vidroRegModal(ant, vidroModalRegAnt[i], VID_FOLGA);
          vidroRegUne(reg, &n, ant);
        }
      }
    }
    vidroSlotValido[sl] = 0;
    // Modal veils need the live framebuffer, limited to the panels' sampling regions.
    GLuint source = (!somenteRegiao && gfx_vidro_so_fundo && fundoFim == 1 && !fundoDepois)
                    ? (canalFonteQuadro ? canalFonteQuadro : (retidoQuadro ? vidBackdrop : 0)) : 0;
    if (!vidCapturar((const float (*)[4])reg, n, *tex, *fbo, source, somenteRegiao)) return 0;
    memcpy(vidroSlotReg[sl], reg, n * sizeof reg[0]); vidroSlotNReg[sl] = n;
    memcpy(vidroSlotDep[sl], vidroDep, sizeof vidroDep);
    vidroSlotHash[sl] = hash; vidroSlotValido[sl] = 1; vidroRecapturou = 1;
    vidroSlotRecap[sl] = 1;
    vidroUne(vidroRecapBox, r.x, r.y, r.x + r.w, r.y + r.h);
  }
  vidroSlot = sl;
  return *tex;
}

// Os parametros do proximo GFX_VIDRO, postos por gfx_vidro e enviados por
// gfx_rect (vidroAplicar) com o retangulo ja em layout de tela.
static struct {
  int tipo;
  GLuint fonte;   // the blurred backdrop, 0 = chapado
  float raio, scrT[4], scrB[4], aro, luzBorda[4], luzDir[3], espec[4], dens[4];
} vidPend;
static void vidroAplicar(Programa *P, GfxRect r) {
  const GLint *u = P->vid;
  float sx = miniAtiva ? miniEsc : (float)telaW / NV_TELA_W;
  float sy = miniAtiva ? miniEsc : (float)telaH / NV_TELA_H;
  float hw = r.w * sx * 0.5f, hh = r.h * sy * 0.5f, rp = vidPend.raio * r.h * sy;
  if (rp > hw) rp = hw;
  if (rp > hh) rp = hh;
  glUniform4f(u[VID_V0], hw, hh, rp, 1.0f);
  glUniform4f(u[VID_V1], 0.0f, 0.0f, sy > 1.0f ? sy : 1.0f, vidPend.fonte ? 1.0f : 0.0f);
  glUniform2f(u[VID_UVPX], 1.0f / (float)telaW, -1.0f / (float)telaH);
  glUniform4fv(u[VID_SCRT], 1, vidPend.scrT);
  glUniform4fv(u[VID_SCRB], 1, vidPend.scrB);
  glUniform4f(u[VID_ARO], 1.0f, 1.0f, 1.0f, vidPend.aro);
  glUniform4f(u[VID_AROLUZ], 1.0f, 1.0f, 1.0f, 0.0f);
  glUniform4fv(u[VID_LUZBORDA], 1, vidPend.luzBorda);
  glUniform3fv(u[VID_LUZDIR], 1, vidPend.luzDir);
  glUniform4fv(u[VID_ESPEC], 1, vidPend.espec);
  glUniform4fv(u[VID_DENS], 1, vidPend.dens);
  glUniform4f(u[VID_AMOSTRA], (r.x + r.w * 0.5f) / NV_TELA_W, 1.0f - (r.y + r.h * 0.5f) / NV_TELA_H,
              r.w * 0.25f / NV_TELA_W, r.h * 0.25f / NV_TELA_H);
  if (P->vdensv >= 0) glUniform4fv(P->vdensv, 1, vidPend.dens);
  if (P->vamostrav >= 0) glUniform4f(P->vamostrav, (r.x + r.w * 0.5f) / NV_TELA_W,
                                     1.0f - (r.y + r.h * 0.5f) / NV_TELA_H,
                                     r.w * 0.25f / NV_TELA_W, r.h * 0.25f / NV_TELA_H);
  glUniform2f(u[VID_RUIDOESC], (float)telaW / VID_RUIDO_N, (float)telaH / VID_RUIDO_N);
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, vidRuido);
  glActiveTexture(GL_TEXTURE0);
}

// Tint alpha of glass over live video: low enough to see the picture through it,
// dark enough to keep the labels readable over a bright frame. "Opacidade do
// vidro" still scales it (k = 1 at the default 78 %).
static float vidroVideoAlfa(void) {
  float t = ajustes_vidro_opacidade();
  float d = 0.30f + t * 0.45f;   // 65 % at the default 78 %
  return d;}
// Glass inside a 2.1 island (pill, chip, card) carries no rim: islands are borderless.
static int vidroNaIlha(const float tela[4]) {
  int i;
  for (i = 0; i < vidroNVidros; i++) if (vidroIlhas[i] && vidroCruza(vidroVidros[i], tela)) return 1;
  return 0;
}
static int vidroSobreVideo(const float tela[4]) {
  int i, video = foscoBloq;
  for (i = 0; !video && i < vidroNFuros; i++) video = vidroCruza(vidroFuros[i], tela);
  return video;
}
static int vidroDentroDoFuro(const float tela[4]) {
  for (int i = 0; i < vidroNFuros; i++) if (vidroContem(vidroFuros[i], tela)) return 1;
  return 0;
}
// O programa do vidro e montado aqui, a partir do 3o quadro: o link pesado nao
// segura o primeiro quadro, e ate la (ou se o driver o recusar) o painel sai
// no solido de gfx_chrome, nunca sem fundo.
static int vidroPronto(void) {
  static int falhou;
  if (progs[GFX_VIDRO].prog) return 1;
  if (falhou || gfx_quadro_n < 3) return 0;
  if (progMontar(GFX_VIDRO)) { progAtual = -1; return 1; }   // o link deixou o programa do vidro em uso
  falhou = 1;
  return 0;
}
static GLuint vidroFonteFixa;
GLuint gfx_vidro_fonte_fixa(GLuint tex) {
  GLuint anterior = vidroFonteFixa;
  vidroFonteFixa = tex;
  return anterior;
}
// 1 = the next glass draws carry no light rim (2.1 mock surfaces: "sem aro").
// Callers set it around one draw and clear it.
int gfx_vidro_sem_aro;
void gfx_vidro_painel_sem_aro(GfxRect r, float raio, float fundo, float a) {
  int previous = gfx_vidro_sem_aro;
  gfx_vidro_sem_aro = 1;
  gfx_vidro_painel(r, raio, fundo, a);
  gfx_vidro_sem_aro = previous;
}
static float vidroTom(float cinza);
typedef struct {
  int papel, tipo, forcarChapado;
  float scrR, scrG, scrB, scrTA, scrBA;
  float vidTA, vidBA, vidVideoA;
  float solR, solG, solB, solVideoA;
  float densLuma, densTop, densBot;
  float luzBroad, ambFator, vib, knee, aroAlfa;
} GfxMatPerfil;

static GfxMatPerfil matPerfilTv(int papel) {
  // Sobre o video vivo nao ha desfoque: com pouca tinta a cena passa e tinge a folha (a Ilha
  // marrom). Por isso o vidro fica denso ali, e o Solido e opaco de verdade.
  switch (papel) {
    case GFX_MAT_MODAL:
      return (GfxMatPerfil){
        GFX_MAT_MODAL, GFX_VIDRO_PAINEL, 0,
        0.055f, 0.059f, 0.071f, 0.84f, 0.88f,   // $glass-modal (#0E0F12 a .86)
        0.86f, 0.90f, 0.90f,             // sobre o video nao ha desfoque: so a placa protege o texto
        0.094f, 0.102f, 0.122f, 1.00f,   // #181A1F, sempre opaca
        0.105f, 0.80f, 0.88f,
        0.055f, 0.08f, 1.08f, 0.28f, 0.16f
      };
    case GFX_MAT_CHROME:
      return (GfxMatPerfil){
        GFX_MAT_CHROME, GFX_VIDRO_BARRA, 0,
        0.067f, 0.075f, 0.090f, 0.58f, 0.68f,
        0.76f, 0.82f, 0.92f,
        0.071f, 0.075f, 0.086f, 1.0f,   // #121316
        0.115f, 0.74f, 0.84f,
        0.040f, 0.08f, 1.12f, 0.32f, 0.14f
      };
    case GFX_MAT_CONTROLE_ANINHADO:
      return (GfxMatPerfil){
        GFX_MAT_CONTROLE_ANINHADO, GFX_VIDRO_PAINEL, 1,
        0.114f, 0.125f, 0.157f, 0.72f, 0.78f,
        0.72f, 0.78f, 0.88f,
        0.141f, 0.149f, 0.173f, 1.0f,   // #24262C
        0.115f, 0.78f, 0.86f,
        0.030f, 0.06f, 1.00f, 0.0f, 0.14f
      };
    case GFX_MAT_CONTROLE:
      return (GfxMatPerfil){
        GFX_MAT_CONTROLE, GFX_VIDRO_PAINEL, 1,
        0.090f, 0.098f, 0.125f, 0.68f, 0.74f,
        0.68f, 0.74f, 0.88f,
        0.110f, 0.114f, 0.133f, 1.0f,   // #1C1D22
        0.115f, 0.76f, 0.84f,
        0.030f, 0.06f, 1.00f, 0.0f, 0.14f
      };
    case GFX_MAT_ILHA:
    default:
      return (GfxMatPerfil){
        GFX_MAT_ILHA, GFX_VIDRO_ILHA, 0,
        0.067f, 0.075f, 0.094f, 0.62f, 0.72f,
        0.78f, 0.84f, 0.92f,
        0.071f, 0.075f, 0.086f, 1.00f,   // #121316, sempre opaca
        0.115f, 0.76f, 0.86f,
        0.055f, 0.10f, 1.12f, 0.32f, 0.14f
      };
  }
}

static int vidroChapado(GfxRect t, const float tela[4], int forcar) {
  if (forcar || !ajustes_vidro_fosco() || efeitosMinimos || snapAtivo || miniAtiva || giroOn ||
      t.x >= NV_TELA_W || t.y >= NV_TELA_H || t.x + t.w <= 0.0f || t.y + t.h <= 0.0f)
    return 1;
  for (int i = 0; !gfx_vidro_camada && i < vidroNVidros; i++)
    if (vidroCruza(vidroVidros[i], tela)) return 1;
  return 0;
}

// A TAMPA DO VIDRO: uma cor chapada que cobriria este mesmo vidro logo depois
// (a camada de leitura das folhas). Sobre o video o miolo tambem e chapado, e as
// duas misturas viram uma: mesmo pixel, uma passada a menos no painel inteiro.
static float vidroTampa[4];
static int vidroTampaEst;   // 1 = pedida, 2 = ja entrou no vidro
void gfx_vidro_tampa(float cr, float cg, float cb, float ca) {
  vidroTampa[0] = cr; vidroTampa[1] = cg; vidroTampa[2] = cb; vidroTampa[3] = ca;
  vidroTampaEst = ca > 0.002f;
}
int gfx_vidro_tampa_gasta(void) {
  int gasta = vidroTampaEst == 2;
  vidroTampaEst = 0;
  return gasta;
}
static void vidroTampar(float a) {
  float c[4], va = vidPend.scrT[3], alfa, wc, wg, y, k;
  if (vidroTampaEst != 1) return;
  vidroTampaEst = 0;
  if (vidPend.fonte || vidPend.aro > 0.0f || vidPend.scrB[3] != va || a < 0.999f || gfx_opacidade_grupo < 0.999f) return;
  memcpy(c, vidroTampa, sizeof c);
  if (gfx_osd_mult < 0.999f) { c[0] *= gfx_osd_mult; c[1] *= gfx_osd_mult; c[2] *= gfx_osd_mult; }
  esmaecer_cor_hdr(gfx_hdr_ui, &c[0], &c[1], &c[2], &c[3]);   // como gfx_rect faria com a cor
  alfa = 1.0f - (1.0f - va) * (1.0f - c[3]);
  if (alfa <= 0.002f) return;
  wc = c[3] / alfa; wg = va * (1.0f - c[3]) / alfa;
  y = vidPend.luzBorda[1]; k = 1.0f - wg * y;
  if (k <= 0.01f) return;
  for (int i = 0; i < 3; i++) {
    vidPend.scrT[i] = (wc * c[i] + wg * (1.0f - y) * vidPend.scrT[i]) / k;
    vidPend.scrB[i] = (wc * c[i] + wg * (1.0f - y) * vidPend.scrB[i]) / k;
  }
  vidPend.scrT[3] = vidPend.scrB[3] = alfa;
  vidPend.luzBorda[0] *= wg; vidPend.luzBorda[1] = wg * y;
  vidroTampaEst = 2;
}

static void vidroEmitir(GfxRect r, float raio, int tipo, int chapadoForc, int semOclusao,
                        float tr, float tg, float tb, float ta,
                        float br, float bg, float bb, float ba,
                        float dens0, float dens1, float dens2,
                        float luzBroad, float ambAlpha, float vib, float knee,
                        float aroA, float videoA, float a) {
  GfxRect t = r;
  float tela[4];
  int chapado, video, fumaca, semAro, contorno = ajustes_vidro_contorno();
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  if (!vidroPronto()) {
    gfx_cor(r, raio, 0x12 / 255.0f, 0x13 / 255.0f, 0x16 / 255.0f, 0.96f * a);
    if (contorno && !gfx_vidro_sem_aro && tipo != GFX_VIDRO_ILHA)
      gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, 0.18f * a);
    return;
  }
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  tela[0] = t.x; tela[1] = t.y; tela[2] = t.x + t.w; tela[3] = t.y + t.h;
  chapado = vidroChapado(t, tela, chapadoForc);
  video = vidroSobreVideo(tela);
  fumaca = video || !vidroFrost();
  if (fumaca) chapado = 1;
  semAro = gfx_vidro_sem_aro || (!contorno && layout_tv_ativo()) ||
           (!layout_tv_ativo() && (tipo == GFX_VIDRO_ILHA || vidroNaIlha(tela)));
  if (!semOclusao && vidroNVidros < VID_N) {
    vidroIlhas[vidroNVidros] = tipo == GFX_VIDRO_ILHA;
    memcpy(vidroVidros[vidroNVidros++], tela, sizeof tela);
  }
  memset(&vidPend, 0, sizeof vidPend);
  vidPend.tipo = tipo; vidPend.raio = raio;
  vidRuidoPreparar();
  if (vidroFonteFixa && !chapadoForc && !fumaca && ajustes_vidro_fosco() &&
      !efeitosMinimos && !snapAtivo && !miniAtiva && !giroOn)
    vidPend.fonte = vidroFonteFixa;
  else if (!chapado) {
    gfx_ambiente_descarregar();
    vidPend.fonte = vidroFonte(t, semOclusao);
  } else if (vetoEmTransicao && vetoParaB && !chapadoForc && !video && !efeitosMinimos && !snapAtivo && !miniAtiva && !giroOn && vidFundo) {
    vidPend.fonte = vidFundo;
  }
  vidPend.scrT[0] = tr; vidPend.scrT[1] = tg; vidPend.scrT[2] = tb;
  vidPend.scrB[0] = br; vidPend.scrB[1] = bg; vidPend.scrB[2] = bb;
  if (video) {
    vidPend.scrT[3] = vidPend.scrB[3] = videoA;
  } else {
    vidPend.scrT[3] = ta; vidPend.scrB[3] = ba;
  }
  vidPend.dens[0] = dens0; vidPend.dens[1] = dens1; vidPend.dens[2] = dens2; vidPend.dens[3] = dens0 < 0.99f ? 1.0f : 0.0f;
  vidPend.aro = semAro ? 0.0f : (layout_tv_ativo() ? (contorno ? aroA : 0.0f) : aroA);
  vidPend.luzBorda[0] = efeitosMinimos ? 0.0f : luzBroad;
  vidPend.luzBorda[1] = ambAlpha;
  vidPend.luzBorda[2] = vib;
  vidPend.luzBorda[3] = knee;
  vidPend.luzDir[0] = nv_luz_viva[0];
  vidPend.luzDir[1] = nv_luz_viva[1];
  vidPend.luzDir[2] = nv_luz_viva[2];
  vidPend.espec[0] = video ? 1.0f : 0.0f;
  vidPend.espec[1] = (vetoEmTransicao && !chapadoForc && !video && !efeitosMinimos && !snapAtivo && !miniAtiva && !giroOn && vidPend.fonte) ? vetoCf : 0.0f;
  if (video) vidroTampar(a);
  gfx_vidro_com_fonte += vidPend.fonte != 0;
  gfx_vidro_chapados += vidPend.fonte == 0;
  gfx_vidro_area += (int)(r.w * r.h);
  gfx_rect(r, vidPend.fonte, GFX_VIDRO, 0, 0, 0, raio, 1, 1, 1, a);
}

// O aparelho e os ajustes de agora admitem o desfoque compartilhado?
int gfx_modal_blur_possivel(void) {
  return ajustes_vidro() && ajustes_vidro_fosco() && vidroFrost() && !efeitosLeves && !efeitosMinimos;
}
// O desfoque ja capturado, sem olhar o que foi desenhado neste quadro: para quem sabe que o
// fundo e o mesmo da captura (uma copia congelada). 0 = nao ha; chame gfx_modal_blur_obter.
GLuint gfx_modal_blur_manter(void) {
  if (!gfx_modal_blur_possivel() || foscoBloq || vidroNFuros > 0 || snapAtivo || miniAtiva || giroOn ||
      telaW != telaRealW || telaH != telaRealH || vidModalW != telaW || vidModalH != telaH) return 0;
  return vidModalValido ? vidModalTex : 0;
}
GLuint gfx_modal_blur_obter(void) {
  static const float uv[1][4] = {{ 0.0f, 0.0f, 1.0f, 1.0f }};
  int mw, mh, tesoura;
  GLint fboAnt, vp[4];
  if (!ajustes_vidro() || !ajustes_vidro_fosco() || !vidroFrost() ||
      foscoBloq || vidroNFuros > 0 ||
      efeitosLeves || efeitosMinimos || snapAtivo || miniAtiva || giroOn ||
      telaW <= 0 || telaH <= 0 || telaW != telaRealW || telaH != telaRealH) {
    vidModalValido = 0;
    vidModalCapturadoQuadro = 0;
    gfx_modal_blur_w = 0; gfx_modal_blur_h = 0;
    return 0;
  }
  gfx_ambiente_descarregar();
  dinDescarregar();
  mw = telaW / 4; if (mw > 480) mw = 480; if (mw < 1) mw = 1;
  mh = telaH / 4; if (mh > 270) mh = 270; if (mh < 1) mh = 1;
  gfx_modal_blur_w = mw; gfx_modal_blur_h = mh;
  if (vidModalValido && vidModalTex && vidModalW == telaW && vidModalH == telaH &&
      (vidModalHash == vidBackdropScreenHash || vidModalCapturadoQuadro))
    return vidModalTex;
  if (!vidPreparar()) return 0;
  if (!vidModalTmp || !vidModalTex || vidModalW != telaW || vidModalH != telaH) {
    GLint ant = fboLigado();
    glDeleteTextures(1, &vidModalTmp); glDeleteFramebuffers(1, &vidModalTmpFbo);
    glDeleteTextures(1, &vidModalTex); glDeleteFramebuffers(1, &vidModalFbo);
    vidModalTmp = vidModalTmpFbo = vidModalTex = vidModalFbo = 0;
    if (!vidAlvo(&vidModalTmp, &vidModalTmpFbo, mw, mh) ||
        !vidAlvo(&vidModalTex, &vidModalFbo, mw, mh)) {
      glDeleteTextures(1, &vidModalTmp); glDeleteFramebuffers(1, &vidModalTmpFbo);
      glDeleteTextures(1, &vidModalTex); glDeleteFramebuffers(1, &vidModalFbo);
      vidModalTmp = vidModalTmpFbo = vidModalTex = vidModalFbo = 0;
      vidModalValido = 0;
      glBindTexture(GL_TEXTURE_2D, 0);
      glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
      gfx_tex_esquecer(0);
      return 0;
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
    gfx_tex_esquecer(0);
  }
  glActiveTexture(GL_TEXTURE0);
  if (!vidGrabLigar()) return 0;
  GFX_OUTRO_INI();
  fboAnt = fboLigado();
  glGetIntegerv(GL_VIEWPORT, vp);
  tesoura = glIsEnabled(GL_SCISSOR_TEST);
  if (tesoura) glDisable(GL_SCISSOR_TEST);
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, telaW, telaH);
  glDisable(GL_BLEND);
  glUseProgram(vidProg);
  glUniform1i(vidLocT, 0);
  { float ox = (float)telaW / (float)mw * 0.5f - 1.0f;
    float oy = (float)telaH / (float)mh * 0.5f - 1.0f;
    if (ox < 0.0f) ox = 0.0f;
    if (oy < 0.0f) oy = 0.0f;
    vidPassada(vidGrab, vidModalTmpFbo, mw, mh, uv, 1, ox / (float)telaW, oy / (float)telaH, 0);
    vidPassada(vidModalTmp, vidModalFbo, mw, mh, uv, 1, 1.5f / (float)mw, 1.5f / (float)mh, 1); }
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
  glViewport(vp[0], vp[1], vp[2], vp[3]);
  if (tesoura) glEnable(GL_SCISSOR_TEST);
  if (blendLigado) glEnable(GL_BLEND);
  progAtual = -1; texAtual = 0;
  vidModalHash = vidBackdropScreenHash;
  vidModalW = telaW; vidModalH = telaH;
  vidModalValido = 1;
  vidModalCapturadoQuadro = 1;
  memcpy(vidModalDep, vidroDep, sizeof vidModalDep);
  gfx_vidro_capturas++;
  gfx_vidro_copia += (double)telaW * telaH / ((double)telaRealW * telaRealH);
  gfx_modal_blur_capturas++;
  gfx_modal_blur_passadas += 2;
  GFX_OUTRO_FIM();
  return vidModalTex;
}

// "Foco na cor de destaque" vale na TV; fora dela o foco do botao segue no acento.
static int focoNoAcento(void) {
  return !layout_tv_ativo() || ajustes_foco_acento();
}
unsigned gfx_mat_foco_tinta(void) {
  if (layout_tv_ativo()) return ajustes_foco_branco() ? NV_C_GLASS_BG : NV_C_GLASS_FG;
  return focoNoAcento() ? (ajustes_tinta_sobre_acento() << 8) | 255u : NV_C_GLASS_BG;
}

static void materialTv(GfxRect r, float raio, int papel, float a, int semCaptura, int semOclusao) {
  GfxRect t = r;
  float tela[4];
  int video, contorno = ajustes_vidro_contorno();
  GfxMatPerfil m = matPerfilTv(papel);
  m.forcarChapado |= semCaptura;
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  if (papel == GFX_MAT_FOCO) {
    focoPapelPintar(r, raio, 1.0f, a, ajustes_foco_branco());
    return;
  }
  if (papel == GFX_MAT_FOCO_ACENTO) {
    float ar, ag, ab;
    if (ajustes_player_foco) { gfx_foco_pintar(r, raio, 1.0f, a); return; }   // Claro ou Discreto, sem a cor de destaque
    ajustes_acento(&ar, &ag, &ab);
    // O brilho colorido so sai com "Cor do foco" no acento; sem ele a pilula de
    // acento leva a sombra neutra das pranchas ($shadow-cta-focus, 6 / 22).
    if (!efeitosMinimos) {
      if (focoNoAcento())
        gfx_rect((GfxRect){ r.x - 22.0f, r.y - 4.0f, r.w + 44.0f, r.h + 40.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab,
                 GFX_TOK_A(NV_C_ACCENT_GLOW) * a);
      else
        gfx_rect((GfxRect){ r.x - 22.0f, r.y - 16.0f, r.w + 44.0f, r.h + 44.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
                 GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * a);
    }
    gfx_cor(r, raio, ar, ag, ab, a);
    return;
  }
  if (!ajustes_vidro()) {
    GFX_TR_RECT(t.x, t.y, t.w, t.h);
    if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
    tela[0] = t.x; tela[1] = t.y; tela[2] = t.x + t.w; tela[3] = t.y + t.h;
    video = vidroSobreVideo(tela);
    gfx_cor(r, raio, m.solR, m.solG, m.solB, (video ? m.solVideoA : 1.0f) * a);
    if (contorno && !gfx_vidro_sem_aro)
      gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, m.aroAlfa * a);
    return;
  }
  {
    int foscoProv = !m.forcarChapado && ajustes_vidro_fosco() && vidroFrost() && !efeitosMinimos && !snapAtivo && !miniAtiva && !giroOn;
    float ta = foscoProv ? m.scrTA : m.vidTA;
    float ba = foscoProv ? m.scrBA : m.vidBA;
    float d0 = m.densLuma, d1 = m.densTop, d2 = m.densBot;
    if (m.papel == GFX_MAT_CHROME) {
      float al = gfx_chrome_tinta(), cd[3];
      gfx_chrome_dens(cd);
      d0 = cd[0]; d1 = cd[1]; d2 = cd[2];
      if (!foscoProv && al < 0.72f) al = 0.72f;
      if (foscoProv) { ta = 0.90f * al; ba = 1.06f * al; if (ta < 0.52f) ta = 0.52f; if (ba < 0.62f) ba = 0.62f; }
    }
    vidroEmitir(r, raio, m.tipo, m.forcarChapado, semOclusao,
                m.scrR, m.scrG, m.scrB, ta, m.scrR, m.scrG, m.scrB, ba,
                d0, d1, d2, m.luzBroad, m.ambFator * nv_ambiente_forca, m.vib, m.knee,
                m.aroAlfa, m.vidVideoA, a);
  }
}

void gfx_material_tv(GfxRect r, float raio, int papel, float a) {
  materialTv(r, raio, papel, a, 0, 0);
}

void gfx_material_tv_regional(GfxRect r, float raio, int papel, float a, int semCaptura) {
  // A superficie em movimento nao veda a captura da folha acima.
  materialTv(r, raio, papel, a, semCaptura, 1);
}

void gfx_cartaz_tv(GfxRect r, float raio, float foco, float a) {
  (void)raio;
  gfx_vidro_elevacao(r, foco, a);
}

void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a) {
  GfxRect t = r;
  float d = dens, tela[4], k = gfx_vidro_opacidade();
  int chapado, video, fumaca, semAro, contorno = ajustes_vidro_contorno();
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  if (layout_tv_ativo() && tipo == GFX_VIDRO_BARRA) {
    gfx_material_tv(r, raio, GFX_MAT_CHROME, a);
    return;
  }
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  tela[0] = t.x; tela[1] = t.y; tela[2] = t.x + t.w; tela[3] = t.y + t.h;
  chapado = !ajustes_vidro_fosco() || efeitosMinimos || snapAtivo || miniAtiva || giroOn;
  video = vidroSobreVideo(tela);
  fumaca = video || !vidroFrost();
  if (fumaca) chapado = 1;
  if (tipo == GFX_VIDRO_BARRA) {
    float al = gfx_chrome_tinta(), cd[3];
    int claro = chapado || fumaca;
    gfx_chrome_dens(cd);
    if (video) al = vidroVideoAlfa();
    else if (claro && al < 0.62f) al = 0.62f;
    semAro = gfx_vidro_sem_aro || (layout_tv_ativo() && !contorno);
    vidroEmitir(r, raio, tipo, 0, 0,
                0x12 / 255.0f, 0x14 / 255.0f, 0x18 / 255.0f, 0.90f * al,
                0x12 / 255.0f, 0x14 / 255.0f, 0x18 / 255.0f, 1.06f * al,
                cd[0], cd[1], cd[2],
                0.04f, 0.08f * nv_ambiente_forca, 1.12f, 0.32f,
                semAro ? 0.0f : 0.14f, vidroVideoAlfa(), a);
    return;
  }
  {
    float c = vidroTom(cinza);
    float d0 = 0.125f, d1 = 0.72f, d2 = 0.82f;
    if (d > 1.0f) d = 1.0f;
    if (fumaca) d = d < 0.50f ? 0.50f : d > 0.86f ? 0.86f : d;
    if (k < 1.0f) k = 1.0f;
    d0 = d0 / (k * k); d1 *= k; d2 *= k;
    vidroEmitir(r, raio, tipo, 0, 0,
                c, c, c, fumaca ? d : d * 0.85f,
                c, c, c, d,
                d0, d1, d2,
                0.055f, 0.10f * nv_ambiente_forca, 1.10f, 0.32f,
                0.14f, vidroVideoAlfa(), a);
  }
}

// A SOMBRA DE QUEM SOBE (Glass UI 2.0: .gl.foco 0 18px 44px, .cz.foco 0 22px
// 50px): mancha preta difusa, caida 18 px, para desenhar ANTES da superficie
// ou da arte em foco. E a elevacao do foco; quem chama nao desenha aro.
void gfx_vidro_elevacao(GfxRect r, float foco, float a) { gfx_vidro_elevacao_sob(r, foco, a, 0.0f, 0.0f); }
// A mesma, sem o que uma superficie de alfa `alfaR` em `r` (canto `raioPx`) vai tapar.
void gfx_vidro_elevacao_sob(GfxRect r, float foco, float a, float raioPx, float alfaR) {
  float f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco);
  GfxRect s = { r.x - 44.0f, r.y - 44.0f + 18.0f, r.w + 88.0f, r.h + 88.0f };
  if (f <= 0.01f || a <= 0.001f || layout_desktop_ativo()) return;
  // A sombra do foco e mais forte que a da ilha: mesmo a 98% ainda aparece.
  if (alfaR < 1.0f || gfx_opacidade_grupo < 1.0f) alfaR = 0.0f;
  gfx_sombra_sob(s, 1.0f, 0, 0.5f, 0, 0, 0, 0.82f * f * a, r, raioPx, alfaR);
}

// OS CANAIS DE FUNDO DA LUZ ASSADA (fundo.c: "Arte borrada" e "Frost" de tela
// cheia). MEDIDO no Mac (tests/fluidez_perf.sh, Ajustes): o Frost direto pinta
// por quadro um clear, um GFX_VEU_CSS e tres GFX_LUZ do tamanho da tela, todos
// com mistura; a "Arte borrada" direta reaproveitava o quadro da luz imersiva,
// e com a Imersiva ligada as duas chaves se revezavam (dois assados por quadro)
// mais um quad da luz com mistura e o veu de 28% por cima.
//
// C9 (Mali-G71), 05/10/2026: o assado proprio do 1bcd6ebe (gfx_fundo_assado:
// RGBA, desenhado pelo GFX_FOSCO) saiu escuro na TV — a Borrada so com o veu,
// o Frost so com a base — com a conferencia de um padrao de cor passando e o
// Mac e o ANGLE iguais ao direto. A causa na TV nao foi provada. Por isso aqui
// os fundos usam o caminho da LUZ IMERSIVA, o que a C9 ja mostra certo: os
// MESMOS ambCriarAlvos/ambAssarEm (GL_RGB 320x180, clear na cor do fundo) e a
// mesma passada de tela do ambPintar (GFX_SNAP, opaca e sem mistura com alfa
// 1). Cada canal tem os seus quadros e a sua chave, entao a Borrada nao
// disputa o quadro da Imersiva. O veu da Borrada nao e assado: entra na mesma
// passada (uFoco do GFX_SNAP), e o quadro sem veu e a fonte do vidro fosco.
// fundo.c ainda confere UMA vez o pixel da tela contra a conta feita no CPU
// e, se errar, volta ao desenho direto pela sessao (ver fundo.c).
#define CAN_N 3      // canais: 0 Arte borrada, 1 Frost (a imersiva e o ambTex),
                     // 2 o degrade radial opaco de tela cheia (gfx_degrade_radial)
#define CAN_RADIAL 2
#define CAN_ALVOS 2  // conteudo parado: dois alvos alternados bastam
static GLuint canTex[CAN_N][CAN_ALVOS], canFbo[CAN_N][CAN_ALVOS];
static int canLado[CAN_N], canPronto[CAN_N], canLeve[CAN_N], canFalhou;
static unsigned long long canModos[CAN_N];
static float canChave[CAN_N][24];
int gfx_n_fundo_assados;
int gfx_fundo_assado_desligado;
GLuint gfx_luz_canal(int canal, const float *chave, int n, void (*pintar)(void *), void *ctx) {
  if (canal < 0 || canal >= CAN_N || n > 24 || canFalhou || gfx_fundo_assado_desligado ||
      snapAtivo || miniAtiva) return 0;
  // Contexto perdido/refeito: o nome deixou de ser textura. Refaz os alvos.
  if (canTex[canal][0] && !glIsTexture(canTex[canal][0])) {
    memset(canTex[canal], 0, sizeof canTex[canal]); memset(canFbo[canal], 0, sizeof canFbo[canal]);
    canPronto[canal] = 0;
  }
  if (!canTex[canal][0]) {
    if (!ambCriarAlvos(canTex[canal], canFbo[canal], CAN_ALVOS)) {
      printf("[cor] fundo de luz sem quadro pequeno (fbo incompleto): desenho direto\n");
      fflush(stdout);
      canFalhou = 1;
      return 0;
    }
    canPronto[canal] = 0;
  }
  // Os efeitos leves tiram as GFX_LUZ do desenho; o instrumento de campo
  // desliga modos: os dois entram na chave.
  if (canPronto[canal] && canLeve[canal] == efeitosLeves && canModos[canal] == gfx_modos_desligados &&
      !memcmp(chave, canChave[canal], sizeof(float) * (size_t)n))
    return canTex[canal][canLado[canal]];
  memcpy(canChave[canal], chave, sizeof(float) * (size_t)n);
  canPronto[canal] = 1; canLeve[canal] = efeitosLeves; canModos[canal] = gfx_modos_desligados;
  canLado[canal] = (canLado[canal] + 1) % CAN_ALVOS;
  gfx_n_fundo_assados++;
  assandoCanal = 1;
  ambAssarEm(canFbo[canal][canLado[canal]], pintar, ctx);
  assandoCanal = 0;
  return canTex[canal][canLado[canal]];
}
// A passada de tela do ambPintar: GFX_SNAP de tela cheia (fonte FBO), opaca e
// sem mistura com alfa 1. `veu` (rgb + forca) entra no fragmento; `pontilhar`
// passa a cor pelo nv_dither (o Frost direto era pontilhado).
void gfx_luz_canal_desenhar(GLuint tex, float a, const float *veu, int pontilhar) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float aspAnt = gfx_tex_aspect_atual, deslAnt = gfx_desliza_atual, coverAnt = gfx_card_forcar_cover_atual;
  if (!tex || a <= 0.003f) return;
  gfx_tex_aspect_atual = 0.0f; gfx_desliza_atual = 0.0f; gfx_card_forcar_cover_atual = 0.0f;
  { ESC_REAL_INI();
    if (veu) gfx_rect(tela, tex, GFX_SNAP, veu[3], pontilhar ? 1.0f : 0.0f, 1.0f, 0.0f, veu[0], veu[1], veu[2], a);
    else gfx_rect(tela, tex, GFX_SNAP, 0.0f, pontilhar ? 1.0f : 0.0f, 1.0f, 0.0f, 0, 0, 0, a);
    ESC_REAL_FIM(); }
  if (a >= 0.999f && !veu && !snapAtivo && !miniAtiva && !recorteAtivo && !giroOn && gfx_opacidade_grupo >= 0.999f)
    ultimoFundoCanalTex = tex;
  else ultimoFundoCanalTex = 0;
  gfx_tex_aspect_atual = aspAnt; gfx_desliza_atual = deslAnt; gfx_card_forcar_cover_atual = coverAnt;
}
// DIAGNOSTICO (fundo.c, o despejo de uma vez por fundo por execucao): leituras
// de uma vez, nunca por quadro.
static int bmpGravar(const char *caminho, unsigned char *px, int w, int h) {
  // 32 bits, linhas de baixo para cima (a ordem do glReadPixels), R<->B trocados.
  unsigned char cab[54] = { 0 };
  unsigned int n = (unsigned int)w * (unsigned int)h * 4u, tam = 54u + n, i;
  char tmp[600];
  FILE *f;
  for (i = 0; i < n; i += 4) { unsigned char t = px[i]; px[i] = px[i + 2]; px[i + 2] = t; }
  cab[0] = 'B'; cab[1] = 'M';
  cab[2] = tam & 255; cab[3] = (tam >> 8) & 255; cab[4] = (tam >> 16) & 255; cab[5] = (tam >> 24) & 255;
  cab[10] = 54; cab[14] = 40;
  cab[18] = w & 255; cab[19] = (w >> 8) & 255;
  cab[22] = h & 255; cab[23] = (h >> 8) & 255;
  cab[26] = 1; cab[28] = 32;
  cab[34] = n & 255; cab[35] = (n >> 8) & 255; cab[36] = (n >> 16) & 255; cab[37] = (n >> 24) & 255;
  snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  f = fopen(tmp, "wb");
  if (!f) return 0;
  fwrite(cab, 1, 54, f); fwrite(px, 1, n, f); fclose(f);
  return rename(tmp, caminho) == 0;
}
int gfx_luz_canal_bmp(GLuint tex, const char *caminho) {
  int canal, k, ok = 0;
  unsigned char *px;
  GLint ant;
  for (canal = 0; canal < CAN_N; canal++) for (k = 0; k < CAN_ALVOS; k++)
    if (tex && canTex[canal][k] == tex) goto achou;
  return 0;
achou:
  px = malloc((size_t)AMB_W * AMB_H * 4);
  if (!px) return 0;
  ant = fboLigado();
  glBindFramebuffer(GL_FRAMEBUFFER, canFbo[canal][k]);
  glReadPixels(0, 0, AMB_W, AMB_H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  ok = bmpGravar(caminho, px, AMB_W, AMB_H);
  free(px);
  return ok;
}
int gfx_luz_canal_px(GLuint tex, float u, float v, unsigned char rgb[3]) {
  int canal, k;
  unsigned char px[4];
  GLint ant;
  for (canal = 0; canal < CAN_N; canal++) for (k = 0; k < CAN_ALVOS; k++)
    if (tex && canTex[canal][k] == tex) goto achou;
  return 0;
achou:
  ant = fboLigado();
  glBindFramebuffer(GL_FRAMEBUFFER, canFbo[canal][k]);
  // u da esquerda, v de cima (layout); o FBO tem a origem embaixo
  glReadPixels((int)(u * AMB_W), (int)((1.0f - v) * AMB_H), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  rgb[0] = px[0]; rgb[1] = px[1]; rgb[2] = px[2];
  return 1;
}
int gfx_tela_px(float u, float v, unsigned char rgb[3]) {
  unsigned char px[4];
  int x = (int)(u * (float)telaW), y = (int)((1.0f - v) * (float)telaH);
  if (snapAtivo || miniAtiva || telaW <= 0 || telaH <= 0) return 0;
  if (x >= telaW) x = telaW - 1;
  if (y >= telaH) y = telaH - 1;
  glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
  rgb[0] = px[0]; rgb[1] = px[1]; rgb[2] = px[2];
  return 1;
}
int gfx_tela_bmp(const char *caminho) {
  // A tela inteira lida uma vez e gravada pela metade (um pixel de cada 2x2):
  // ~2 MB num 1080p, no /tmp da TV.
  int w = telaW, h = telaH, w2, h2, x, y, ok;
  unsigned char *px, *meio;
  if (snapAtivo || miniAtiva || w <= 1 || h <= 1) return 0;
  w2 = w / 2; h2 = h / 2;
  px = malloc((size_t)w * h * 4);
  meio = malloc((size_t)w2 * h2 * 4);
  if (!px || !meio) { free(px); free(meio); return 0; }
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (y = 0; y < h2; y++) for (x = 0; x < w2; x++)
    memcpy(meio + ((size_t)y * w2 + x) * 4, px + ((size_t)(y * 2) * w + x * 2) * 4, 4);
  ok = bmpGravar(caminho, meio, w2, h2);
  free(px); free(meio);
  return ok;
}
// 78% e o vidro de sempre: o fator escala o alfa do miolo (folha e painel).
float gfx_vidro_opacidade(void) { return ajustes_vidro_opacidade() / 0.78f; }
// O tom do miolo tambem segue a opacidade: abaixo de 78% clareia (fosco), acima
// escurece. So o alfa nao aparecia no vidro escuro sobre pagina escura (dono,
// 15/10: "todos acompanhando a opacidade, visivelmente"). 78% = o tom de sempre.
static float vidroTom(float cinza) {
  float c = cinza + (0.78f - ajustes_vidro_opacidade()) * 0.5f;
  return c < 0.0f ? 0.0f : c > 1.0f ? 1.0f : c;
}
// A LUZ DE BORDA DE TODO VIDRO (a do player: radial-gradient(120% 80% at 22%
// -40%, branco 10% -> 0 a 60%)). gfx_vidro (painel) e gfx_vidro_chip a
// desenham; ninguem desenha outra por cima.
void gfx_vidro_luz(GfxRect r, float raio, float a) {
  gfx_luz_canto(r, raio, r.w * 0.22f, -r.h * 0.40f, (r.w > r.h ? r.w : r.h) * 0.62f,
                1, 1, 1, 0.10f * a);
}
// O vidro sem passada de fundo (chip, selo, trilho, fundo de foco): o miolo
// chapado do gfx_vidro_painel, no mesmo tom e alfa pela opacidade, com o aro e
// a luz de borda. Barato: cabe um por fileira.
void gfx_vidro_chip(GfxRect r, float raio, float fundo, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, raio, GFX_MAT_CONTROLE, a); return; }
  float c = vidroTom(VIDRO_MIOLO), d = fundo * gfx_vidro_opacidade(), tela[4];
  GfxRect t = r;
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  tela[0] = t.x; tela[1] = t.y; tela[2] = t.x + t.w; tela[3] = t.y + t.h;
  if (vidroSobreVideo(tela)) d = vidroVideoAlfa();   // over video: light tint
  gfx_cor(r, raio, c, c, c, (d > 1.0f ? 1.0f : d) * a);
  if (!gfx_vidro_sem_aro && !vidroNaIlha(tela)) gfx_vidro_aro(r, raio, 1.0f, 1, 1, 1, 0.14f * a);
  gfx_vidro_luz(r, raio, a);
}
// A27 tint: the existing "Opacidade do vidro" (60..92 %) is the clear->tinted
// parameter t (78 % -> 0.5), scrim alpha 0.16 + 0.62 t, never below the floor
// that keeps the clock and the tab labels legible over bright art.
float gfx_chrome_tinta(void) {
  float t = (ajustes_vidro_opacidade() - 0.52f) / 0.52f, al;
  t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
  al = 0.16f + 0.62f * t;
  return al < GFX_CHROME_TINTA_MIN ? GFX_CHROME_TINTA_MIN : al;
}
// k = opacidade/0.78. Below 78% the old 0.125/(k*k) raised the luma ceiling
// (0.211 at 60%) and dropped the caps, so over white the scrim thinned and the
// clock fell to ~1.9:1. The clear end must not go thinner than the 78% glass:
// clamp k up to 1. Above 78% the ceiling still falls and the caps still rise,
// so more opacity keeps adding tint. At 78% the numbers stay 0.125/0.72/0.82.
void gfx_chrome_dens(float out[3]) {
  float k = gfx_vidro_opacidade();
  if (k < 1.0f) k = 1.0f;
  out[0] = 0.125f / (k * k); out[1] = 0.72f * k; out[2] = 0.82f * k;
}
void gfx_chrome(GfxRect r, float raio, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, raio, GFX_MAT_CHROME, a); return; }
  if (ajustes_vidro()) { gfx_vidro(r, raio, GFX_VIDRO_BARRA, 0.0f, 0.0f, a); return; }
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
}
void gfx_vidro_material(GfxRect r, float raio, float dens, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, raio, dens >= 0.84f ? GFX_MAT_MODAL : GFX_MAT_ILHA, a); return; }
  gfx_vidro(r, raio, GFX_VIDRO_PAINEL, 0.06f, dens * gfx_vidro_opacidade(), a);
}
void gfx_vidro_ou_solido(GfxRect r, float raio, float dens, float a,
                         float sr, float sg, float sb, float sa) {
  if (layout_tv_ativo()) { gfx_material_tv(r, raio, dens >= 0.84f ? GFX_MAT_MODAL : GFX_MAT_ILHA, a); return; }
  if (ajustes_vidro()) gfx_vidro_material(r, raio, dens, a);
  else gfx_cor(r, raio, sr, sg, sb, sa * a);
}
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, raio, fundo >= 0.75f ? GFX_MAT_ILHA : GFX_MAT_CONTROLE, a); return; }
  gfx_vidro(r, raio, GFX_VIDRO_PAINEL, VIDRO_MIOLO, fundo * gfx_vidro_opacidade(), a);
}
// IMERSIVA NO VIDRO (acentos-mockup.html, quadro 5): a ilha leva 16% da luz
// do destaque (L 0,42, croma <= 0,11), entrando e saindo com a luz ambiente.
// Fora da Imersiva nv_ambiente_forca e 0 e isto nao desenha nada.
void gfx_vidro_matiz(GfxRect r, float raio, float a) {
  float f = 0.16f * nv_ambiente_forca * a;
  if (f <= 0.002f || r.w <= 0.0f || r.h <= 0.0f) return;
  gfx_cor(r, raio, nv_luz_viva[0], nv_luz_viva[1], nv_luz_viva[2], f);
}
// MIOLO + MATIZ NUMA PASSADA SO. As duas camadas sao cor lisa no MESMO
// retangulo com os MESMOS cantos, e "B sobre A sobre o fundo" e, pela conta da
// mistura (SRC_ALPHA/ONE_MINUS_SRC_ALPHA na cor, ONE/ONE_MINUS_SRC_ALPHA no
// alfa), uma camada so com
//   alfa = aA + aB - aA*aB   e   cor = (cB*aB + cA*aA*(1-aB)) / alfa.
// Nesta GPU o custo e o de preenchimento: cada ilha de vidro com a Imersiva
// eram duas camadas misturadas do tamanho dela (tests/fluidez_perf.sh, Ajustes
// no cenario do dono: 0,84 tela por quadro so de matiz). O pixel muda so pelo
// arredondamento de 8 bits da camada intermediaria (1 nivel) e na franja de
// 1 px do canto, onde a cobertura parcial entra uma vez em vez de duas.
// A opacidade de grupo entra NA CONTA (cada camada a recebia sozinha).
void gfx_vidro_miolo(GfxRect r, float raio, float cr, float cg, float cb, float ca, float a) {
  float f = 0.16f * nv_ambiente_forca * a, g = gfx_opacidade_grupo, aA, aB, al;
  if (r.w <= 0.0f || r.h <= 0.0f) return;
  // Sem matiz, ou com a matiz na cor exata do destaque com o degrade ligado (o
  // gfx_rect a trocaria pelo degrade): as duas passadas de sempre.
  if (f <= 0.002f || g <= 0.001f ||
      (nv_grad_ativo && nv_luz_viva[0] == nv_acento_viva[0] &&
       nv_luz_viva[1] == nv_acento_viva[1] && nv_luz_viva[2] == nv_acento_viva[2])) {
    gfx_cor(r, raio, cr, cg, cb, ca);
    gfx_vidro_matiz(r, raio, a);
    return;
  }
  aA = ca * g; if (aA > 1.0f) aA = 1.0f; if (aA < 0.0f) aA = 0.0f;
  aB = f * g;  if (aB > 1.0f) aB = 1.0f;
  al = aA + aB - aA * aB;
  if (al <= 0.0f) return;
  gfx_cor(r, raio,
          (nv_luz_viva[0] * aB + cr * aA * (1.0f - aB)) / al,
          (nv_luz_viva[1] * aB + cg * aA * (1.0f - aB)) / al,
          (nv_luz_viva[2] * aB + cb * aA * (1.0f - aB)) / al,
          al / g);
}
// Painel lateral/flutuante (menu, Fontes, Salvos): o material padrao.
void gfx_vidro_folha(GfxRect r, float raio, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, raio, GFX_MAT_MODAL, a); return; }
  gfx_vidro_material(r, raio, GFX_VIDRO_DENS, a);
}
void gfx_vidro_folha_com_sombra(GfxRect r, float raioPx, float a) {
  GLuint anterior = vidroFonteFixa;
  if (fundoDepois && !anterior && r.w > 0.0f && r.h > 0.0f && a > 0.001f && vidroFrost()) {
    GfxRect t = r;
    GFX_TR_RECT(t.x, t.y, t.w, t.h);
    if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
    const float tela[4] = { t.x, t.y, t.x + t.w, t.y + t.h };
    if (!vidroChapado(t, tela, 0) && !vidroSobreVideo(tela) && vidroPronto()) {
      // The sheet's own shadow is chrome. Take the backdrop before drawing
      // it so a growing sheet can reuse its blur while the shadow follows it.
      gfx_ambiente_descarregar();
      vidroFonteFixa = vidroFonte(t, 0);
    }
  }
  gfx_sombra_sob((GfxRect){ r.x - 18.0f, r.y - 8.0f, r.w + 36.0f, r.h + 40.0f }, 1.0f, 0, 0.5f,
                0, 0, 0, .42f * a, r, raioPx, 0.0f);
  if (r.h > 0.0f) gfx_vidro_folha(r, raioPx / r.h, a);
  vidroFonteFixa = anterior;
}
void gfx_vidro_borda(GfxRect r, float raio, float a) {
  if (efeitosMinimos || r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  gfx_vidro_aro(r, raio, 1.0f, 1, 1, 1, 0.22f * a);
  if (!layout_tv_ativo()) gfx_brilho_topo(r, raio, 0.50f, 1.0f, 1.0f, 1.0f, 0.18f * a);
}
void gfx_vidro_aro(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  if (!ajustes_vidro() || !ajustes_vidro_contorno()) return;
  gfx_anel(r, raio, esp, cr, cg, cb, ca);
}
// Cartao/linha em repouso dentro de uma folha de vidro: um veu claro, sem aro.
void gfx_vidro_superficie(GfxRect r, float raio, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  gfx_cor(r, raio, 1, 1, 1, 0.05f * gfx_vidro_opacidade() * a);
}
// A linha sobe um degrau de superficie. No vidro, a opcao de contorno
// acrescenta um aro neutro; o desktop tem o anel do teclado.
void gfx_vidro_foco(GfxRect r, float raio, float foco, float a) {
  float f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco);
  if (f <= 0.01f || a <= 0.001f) return;
  if (gfx_foco_placa(r, raio, f, a)) return;
  gfx_vidro_elevacao(r, f, a);
  if (layout_tv_ativo()) {
    if (ajustes_vidro()) {
      gfx_cor(r, raio, 0.169f, 0.176f, 0.204f, 0.55f * f * a);
      if (ajustes_vidro_contorno()) gfx_anel(r, raio, 1.0f, 1, 1, 1, 0.55f * f * a);
    } else {
      gfx_cor(r, raio, 0.169f, 0.176f, 0.204f, f * a);   // #2B2D34
    }
    return;
  }
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, 0.14f * f * a);
  else gfx_cor(r, raio, NV_COR_FOCO_RGB, f * a);
}
// So o desktop tem placa propria (anel do teclado); devolve 1 quando ja desenhou o foco.
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) {
  float f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco), cr, cg, cb;
  if (layout_desktop_ativo()) {
    if (f > .01f && !ponteiro_mouse()) {
      ajustes_acento(&cr,&cg,&cb);
      gfx_anel(r,raio,2/gfx_escala(),cr,cg,cb,f*a);
    }
    return 1;
  }
  if (ajustes_player_foco) { gfx_foco_pintar(r, raio, f, a); return 1; }
  return 0;
}
void gfx_vidro_cartao(GfxRect r, float raio, float foco, float a) {
  float f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco);
  if (f <= 0.01f || a <= 0.001f) return;
  if (layout_desktop_ativo()) return;
  (void)raio;
  // CARTAZ EM FOCO (tv.css .cz.foco): sombra caida e escala. Sem halo nem
  // anel, de acento ou nao — o realce colorido ficou so para controles.
  gfx_vidro_elevacao(r, f, a);
}
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float foco, float a) {
  float f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco), cr, cg, cb;
  if (f <= 0.01f || a <= 0.001f) return;
  if (layout_desktop_ativo()) {
    gfx_cor(r,raio,1,1,1,.08f*f*a);
    if (!ponteiro_mouse()) gfx_anel(r,raio,2/gfx_escala(),1,1,1,f*a);
    return;
  }
  if (ajustes_player_foco) { gfx_foco_pintar(r, raio, f, a); return; }
  ajustes_acento(&cr, &cg, &cb);
  // Coloured accents supply their own frost, including Library tabs/chips
  // without a glass backing. 0.92 preserves >= 90 % of solid accent chroma.
  // White/grey keeps the solid pill of the reference.
  if (ajustes_vidro() && !efeitosMinimos) {
    float mx = cr > cg ? (cr > cb ? cr : cb) : (cg > cb ? cg : cb);
    float mn = cr < cg ? (cr < cb ? cr : cb) : (cg < cb ? cg : cb);
    if (mx - mn > 0.1f) {
      if (layout_tv_ativo())
        vidroEmitir(r, raio, GFX_VIDRO_PAINEL, 0, 0,
                    0.067f, 0.075f, 0.094f, 0.55f,
                    0.067f, 0.075f, 0.094f, 0.55f,
                    1.0f, 0.55f, 0.55f,
                    0.0f, 0.0f, 1.0f, 0.0f,
                    0.0f, vidroVideoAlfa(), f * a);
      else gfx_vidro_painel(r, raio, 0.55f, f * a);
      gfx_cor(r, raio, cr, cg, cb, GFX_VIDRO_ACENTO_ALFA * f * a);
      gfx_vidro_aro(r, raio, 1.0f, 1, 1, 1, 0.30f * f * a);
      gfx_brilho_topo(r, raio, 0.45f, 1.0f, 1.0f, 1.0f, 0.16f * f * a);
      return;
    }
  }
  gfx_cor(r, raio, cr, cg, cb, f * a);
}
// Texto sobre a pilula cheia: a tinta que contrasta com o realce (escura sobre
// realce claro, branca sobre escuro); fora do foco, o cinza claro de sempre.
// 1 quando o vidro deste quadro desfoca o fundo de verdade; 0 no chapado
// (efeitos minimos, sem fosco, captura, mini, giro): ai o fundo passa nitido
// pelo scrim e quem desenha uma folha opaca precisa cobri-lo.
int gfx_vidro_fosco_efetivo(void) {
  return ajustes_vidro() && ajustes_vidro_fosco() && vidroFrost() && !efeitosMinimos &&
         !snapAtivo && !miniAtiva && !giroOn;
}
int gfx_vidro_tinta(float foco) {
  if (layout_desktop_ativo() || foco < 0.5f) return 235;
  if (ajustes_player_foco) return ajustes_tinta_foco();
  return ajustes_acento_tinta(NULL, NULL, NULL) < 0.5f ? 20 : 255;
}
unsigned gfx_vidro_tinta_rgb(float foco) {
  if (layout_desktop_ativo() || foco < 0.5f) return GFX_CINZA_RGB(235);
  return ajustes_tinta_preenchimento(20, 255);
}
// Superficie de um painel/pilula NA COR DO REALCE (acao principal em repouso):
// o vidro comum com uma lavagem do realce e aro na cor dele. Sem realce
// (tema branco) fica um degrau mais claro que o vidro, sem cor nenhuma.
void gfx_vidro_painel_acento(GfxRect r, float raio, float fundo, float a) {
  float cr, cg, cb;
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  ajustes_acento(&cr, &cg, &cb);
  gfx_vidro_painel(r, raio, fundo, a);
  gfx_cor(r, raio, cr, cg, cb, 0.20f * a);
  gfx_vidro_aro(r, raio, 1.5f, cr, cg, cb, 0.55f * a);
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float ca) {
  float x0, y0, x1, y1, dy, dx;
  if (r.w <= 0.0f || r.h <= 0.0f || ca <= 0.001f) return;
  // Outside the circle of radius `alcance` the shader writes alpha 0: draw
  // only the piece of the rect the circle can reach (uSub keeps vUv, so every
  // drawn fragment is the same). 2 px of slack; the glass light reaches about
  // a fifth of a side sheet, so most of its fill was alpha-0 fragments.
  x0 = (cx - alcance - 2.0f) / r.w; x1 = (cx + alcance + 2.0f) / r.w;
  y0 = (cy - alcance - 2.0f) / r.h; y1 = (cy + alcance + 2.0f) / r.h;
  dy = cy < 0.0f ? -cy : cy > r.h ? cy - r.h : 0.0f;   // nearest row inside the rect
  if (dy >= alcance) return;
  dx = sqrtf(alcance * alcance - dy * dy) + 2.0f;
  if ((cx - dx) / r.w > x0) x0 = (cx - dx) / r.w;
  if ((cx + dx) / r.w < x1) x1 = (cx + dx) / r.w;
  x0 = x0 < 0.0f ? 0.0f : x0; y0 = y0 < 0.0f ? 0.0f : y0;
  x1 = x1 > 1.0f ? 1.0f : x1; y1 = y1 > 1.0f ? 1.0f : y1;
  if (x1 <= x0 || y1 <= y0) return;
  if (progs[GFX_LUZ].sub < 0 || (x0 <= 0.0f && y0 <= 0.0f && x1 >= 1.0f && y1 >= 1.0f)) {
    gfx_rect(r, 0, GFX_LUZ, alcance / r.h, cx / r.w, cy / r.h, raio, cr, cg, cb, ca);
    return;
  }
  if (ambPendente) gfx_ambiente_descarregar();   // pending light first; deferred background stays deferred
  subAtual[0] = x0; subAtual[1] = y0; subAtual[2] = x1; subAtual[3] = y1;
  gfx_rect(r, 0, GFX_LUZ, alcance / r.h, cx / r.w, cy / r.h, raio, cr, cg, cb, ca);
  subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f;
}
// Buraco transparente por onde o plano de video do aparelho aparece.
//
// Precisa ser com o blend DESLIGADO. Com blend ligado, escrever alpha 0 apenas
// mistura com o que ja esta no destino e o alpha final continua 1 — a
// superficie segue opaca e o video permanece invisivel, sem nenhum erro. E o
// alpha aqui e o canal de composicao da janela, entao isto so tem efeito com
// SDL_GL_ALPHA_SIZE 8 pedido antes de criar a janela.
// O FURO RETO E UM CLEAR COM TESOURA, nao um quad. O quad opaco de tela cheia
// (o plano de video no player, o trailer no destaque cheio) passava pelo
// pipeline inteiro so para escrever (0,0,0,0); numa GPU de ladrilhos o clear
// de um retangulo e o caminho barato para o mesmo resultado. A tesoura cobre
// exatamente os pixels que o quad cobriria (centro do pixel dentro do rect:
// de round(x0) a round(x1)), e o recorte que estava ativo volta depois.
void gfx_furo(GfxRect r) {
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  int x0, x1, y0, y1, cheia;
  GFX_TR_RECT(r.x, r.y, r.w, r.h);
  if (escAtiva != 1.0f) { r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva; }
  if (r.w <= 0.0f || r.h <= 0.0f) return;
  if (gfx_modos_desligados && ((gfx_modos_desligados >> (unsigned)GFX_COR) & 1ull)) return;
  cheia = r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H;
  // A luz pendente ficaria por cima do furo se saisse depois dele; sob um
  // furo de tela cheia ela nao apareceria em pixel nenhum.
  if (dinPendente) { if (cheia) dinPendente = 0; else dinDescarregar(); }
  if (ambPendente) { if (cheia) ambPendente = 0; else gfx_ambiente_descarregar(); }
  ambIntacta = 0;
  if (cenaModo) cenaSomar(r, 0, GFX_COR, 0, 0, 0, -1.0f, 0, 0, 0, 0);
  if (cenaModo != 1) gfx_n_rect++;
  vidroFuro(r);
  vidroDesenho(r, 0, GFX_COR, 0, 0, 0, -1.0f, 0, 0, 0, 0, 0);
  if (cenaModo != 1) {
    float area = (r.w * r.h) / (NV_TELA_W * NV_TELA_H) *
                 (subAtual[2] - subAtual[0]) * (subAtual[3] - subAtual[1]);
    if (gfx_rastro_grandes) printf("[qd-rect] furo %.0fx%.0f@%.0f,%.0f\n", r.w, r.h, r.x, r.y);
    gfx_fill += area; gfx_fill_modo[GFX_COR] += area;
    if (area >= 0.5f) gfx_n_cheio++; }
  x0 = (int)floorf(r.x * ex + 0.5f); x1 = (int)floorf((r.x + r.w) * ex + 0.5f);
  y0 = (int)floorf((NV_TELA_H - (r.y + r.h)) * ey + 0.5f);
  y1 = (int)floorf((NV_TELA_H - r.y) * ey + 0.5f);
  if (x1 <= x0 || y1 <= y0) return;
  GFX_FURO_ABERTO()
  gfx_furo_assin = gfx_furo_assin * 31u + (unsigned)x0 * 7919u + (unsigned)y0 * 104729u +
                   (unsigned)x1 * 1299709u + (unsigned)y1 * 15485863u + 1u;
  if (cenaModo == 1) return;
  GFX_OUTRO_INI();
  glEnable(GL_SCISSOR_TEST);
  glScissor(x0, y0, x1 - x0, y1 - y0);
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  if (recorteAtivo) glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]);
  else glDisable(GL_SCISSOR_TEST);
  if (cheia && !recorteAtivo) { ambIntacta = 2; memset(telaLisa, 0, sizeof telaLisa); }
  GFX_OUTRO_FIM();
  if (cheia && !recorteAtivo) { GFX_FURO_INTEIRO() }
}

void gfx_furo_raio(GfxRect r, float raio) {
  // O fundo adiado sai ANTES do buraco, como no gfx_furo: resolvido depois,
  // o ONE_MINUS_DST_ALPHA pintaria o degrade dentro do furo e o video sumiria.
  GfxRect t = r;
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  // De tela cheia e canto vivo (a previa do Guia): o clear, que tambem dispensa a luz
  // pendente. Nenhum pixel dela apareceria.
  if (raio <= 0.0f && !giroOn && !miniAtiva && !snapAtivo && !recorteAtivo &&
      t.x <= 0.0f && t.y <= 0.0f && t.x + t.w >= NV_TELA_W && t.y + t.h >= NV_TELA_H) {
    gfx_furo(r);
    return;
  }
  GFX_FURO_ABERTO()
  gfx_ambiente_descarregar();
  vidroFuro(t);
  gfxBlend(0);
  gfx_rect(r, 0, GFX_COR, 0, 0, 0, raio, 0, 0, 0, 0);
  gfxBlend(1);
}

#ifdef NV_WEBOS
int gfx_furo_veu_guia(float baixo) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  // A copia substitui a tela inteira. Recortes e transformacoes ficam no
  // caminho que desenha o furo e os dois veus no alvo corrente.
  if (veuGuiaFalhou || !progs[GFX_COPIA].prog || !progs[GFX_VEU_CSS].prog ||
      gfx_modos_desligados || miniAtiva || snapAtivo || giroOn || recorteAtivo ||
      gfxTr.on || gfx_opacidade_grupo != 1.0f ||
      gfx_hdr_ui < 0.999f || !blendLigado ||
      subAtual[0] != 0.0f || subAtual[1] != 0.0f || subAtual[2] != 1.0f || subAtual[3] != 1.0f ||
      telaW != (int)NV_TELA_W || telaH != (int)NV_TELA_H) return 0;

  float dither = ajustes_suavizar_degrades();
  int refazer = !veuGuia.fbo || veuGuiaBaixo != baixo ||
                veuGuiaDither != dither || veuGuiaEfeitosLeves != efeitosLeves;
  if (refazer && !gfx_mini_alvo(&veuGuia, telaW, telaH)) {
    veuGuiaFalhou = 1;
    return 0;
  }
  GFX_FURO_ABERTO()
  dinPendente = ambPendente = ambIntacta = 0;
  if (refazer) {
    // Compoe as duas rampas sobre RGBA zero, com a mesma ordem e quantizacao
    // do furo seguido pelos veus. O alfa final abre o plano de video.
    GLfloat clear[4];
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
    gfx_mini_comecar(&veuGuia, 0.0f, 0.0f, 1.0f);
    gfx_rect(tela, 0, GFX_VEU_CSS, 0, 0, 1.0f, 0, GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_95), baixo);
    gfx_rect(tela, 0, GFX_VEU_CSS, 0, 2, 0.76f, 0, GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_95), 1.0f);
    gfx_mini_terminar();
    glClearColor(clear[0], clear[1], clear[2], clear[3]);
    veuGuiaBaixo = baixo;
    veuGuiaDither = dither;
    veuGuiaEfeitosLeves = efeitosLeves;
  }
  vidroFuro(tela);
  gfxBlend(0);
  { ESC_REAL_INI();
    gfx_rect(tela, veuGuia.tex, GFX_COPIA, 0, 0, 1, 0, 1, 1, 1, 1);
    ESC_REAL_FIM(); }
  gfxBlend(1);
  return 1;
}
#endif

// A CENA PARADA. O fundo da previa do Guia (furo e dois veus de tela) e a dock de
// vidro (GFX_VIDRO e o degrade, 0,5 a 0,75 tela cada) sao os mesmos pixels enquanto a
// dock nao muda, e eram quase todo o quadro: MEDIDO na TCL (Mali-G52, 23/12/2026), 17
// fps com a previa (5,3 telas) e 40 sem ela (1,4 tela, 1,0 de vidro e degrade).
//
// Depois de tres quadros iguais a tela pintada ate aqui (cor E alfa, com o furo) vira
// uma textura, e os quadros seguintes a escrevem numa passada opaca. A imagem e a
// mesma por construcao: a copia e do que as passadas pintaram, no mesmo tamanho.
//
// So o pedaco que `desenhar` tocou e copiado e escrito (cenaCaixa). Sem previa o fundo
// e um glClear, que nao custa fragmento: ele vem em `fundo` e segue pintado todo quadro,
// e a copia fica do tamanho da dock (0,5 tela no lugar de vidro + degrade, 1,0).
//
// Quem diz que nada mudou sao os proprios desenhos: `desenhar` roda todo quadro. Com
// a copia pronta ele roda MUDO (so as contas: o hash e a lista de vidros seguem como
// no quadro pintado, e o vidro desenhado depois nao percebe diferenca) e a soma do que
// ele pediria e comparada com a da copia. Mudou qualquer numero, o estado volta e ele
// pinta de verdade no mesmo quadro.
//
// No webOS (2) so a placa das folhas do player, a unica medida la: na C9 (31/12/2026)
// a folha de Legendas foi de 47 para 60 quadros por segundo.
#if defined(NV_ANDROID)
int gfx_cena_ligada = 1;
#elif defined(NV_WEBOS)
int gfx_cena_ligada = 2;
#else
int gfx_cena_ligada = 0;
#endif
int gfx_cena_usos, gfx_cena_copias;
#define CENA_IGUAIS 3
#define CENA_VENCE_MS 20000u
static struct {
  GLuint tex;
  int w, h, iguais, pronta;
  unsigned soma, quadro;
  Uint32 uso;
  int cx[4];   // o pedaco copiado, em pixels do alvo, origem no topo
} cenas[GFX_CENAS];
static float cenaCaixa[4];   // o que `desenhar` tocou nesta passada, em layout
static int cenaFalhou;
static void cenaSoltar(int i) {
  if (cenas[i].tex) { gfx_tex_esquecer(cenas[i].tex); glDeleteTextures(1, &cenas[i].tex); }
  memset(&cenas[i], 0, sizeof cenas[i]);
}
static void cenaLiberar(void) {
  for (int i = 0; i < GFX_CENAS; i++) cenaSoltar(i);
  cenaFalhou = 0;
}
static void cenaVencer(void) {   // fora do Guia a memoria volta
  for (int i = 0; i < GFX_CENAS; i++)
    if (cenas[i].tex && SDL_GetTicks() - cenas[i].uso > CENA_VENCE_MS) cenaSoltar(i);
}
static void cenaSomar(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary,
                      float raio, float cr, float cg, float cb, float ca) {
  const float v[] = { r.x, r.y, r.w, r.h, foco, parx, pary, raio, cr, cg, cb, ca, gfx_opacidade_grupo,
                      subAtual[0], subAtual[1], subAtual[2], subAtual[3], gfx_tex_aspect_atual,
                      gfx_desliza_atual, ajustes_suavizar_degrades() };
  const int e[] = { (int)modo, (int)tex, blendLigado, misturaEspecial, recorteAtivo, efeitosLeves,
                    b3Ativo, telaW, telaH, progs[modo].prog != 0 };
  cenaSoma = vidroSomaBuf32(vidroSomaBuf32(cenaSoma, v, sizeof v), e, sizeof e);
  cenaCaixa[0] = fminf(cenaCaixa[0], r.x); cenaCaixa[2] = fmaxf(cenaCaixa[2], r.x + r.w);
  cenaCaixa[1] = fminf(cenaCaixa[1], r.y); cenaCaixa[3] = fmaxf(cenaCaixa[3], r.y + r.h);
  if (recorteAtivo) cenaSoma = vidroSomaBuf32(cenaSoma, recorteBox, sizeof recorteBox);
  if (progs[modo].g4p >= 0) {
    cenaSoma = vidroSomaBuf32(cenaSoma, gfxG4c, sizeof gfxG4c);
    cenaSoma = vidroSomaBuf32(cenaSoma, gfxG4p, sizeof gfxG4p);
  }
  if (modo == GFX_VIDRO) cenaSoma = vidroSomaBuf32(cenaSoma, &vidPend, sizeof vidPend);
}
// O que um desenho mudo mexe e o quadro ainda vai ler.
#define CENA_ESTADO(X) \
  X(ambPendente) X(ambIntacta) X(dinPendente) X(dinAdiado) X(vidroNVidros) X(vidroNFuros) \
  X(vidroHash) X(vidroHashModal) X(vidBackdropScreenHash) X(vidroDep) X(vidroDesde) X(vidroLeCur) \
  X(vidroRegCur) X(vidroNRegCur) X(vidroModalRegCur) X(vidroNModalRegCur) X(vidroModalRegHash) \
  X(vidroSlot) X(vidroRecapturou) X(vidroSlotRecap) X(vidroRecapBox) X(fundoFim) X(fundoDepois) \
  X(gfx_furo_assin) X(retidoQuadro) X(ultimoFundoCanalTex) X(canalFonteQuadro) \
  X(gfx_vidro_com_fonte) X(gfx_vidro_chapados) X(gfx_vidro_area)
#define CENA_CAMPO(v) unsigned char c_##v[sizeof v];
static struct { CENA_ESTADO(CENA_CAMPO) } cenaGuardado;
#define CENA_GUARDA(v) memcpy(cenaGuardado.c_##v, &v, sizeof v);
#define CENA_VOLTA(v)  memcpy(&v, cenaGuardado.c_##v, sizeof v);
static int cenaLisa;   // gfx_cena_sobre_video: o fundo e uma cor so, e ela entra na soma
static int cenaPode(void) {
  return (gfx_cena_ligada == 1 || (gfx_cena_ligada == 2 && cenaLisa)) && !cenaFalhou && !cenaModo && progs[GFX_COPIA].prog && blendLigado &&
         !gfx_modos_desligados && !misturaEspecial && !miniAtiva && !snapAtivo && !assandoAmb &&
         !giroOn && !recorteAtivo && !gfxTr.on && !furoAtivo && !vetoEmTransicao &&
         (cenaLisa || gfx_hdr_ui >= 0.999f) && gfx_opacidade_grupo == 1.0f && !gfx_hdr_output &&
         subAtual[0] == 0.0f && subAtual[1] == 0.0f && subAtual[2] == 1.0f && subAtual[3] == 1.0f;
}
static void cenaCaixaZerar(void) {
  cenaCaixa[0] = NV_TELA_W; cenaCaixa[1] = NV_TELA_H; cenaCaixa[2] = cenaCaixa[3] = 0.0f;
}
static void cenaCopiar(int i) {
  GLint ant = 0;
  const float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  // 2 px a mais: a rampa de borda do SDF pinta 1 px para fora do retangulo.
  int x0 = (int)floorf(cenaCaixa[0] * ex) - 2, x1 = (int)ceilf(cenaCaixa[2] * ex) + 2;
  int y0 = (int)floorf(cenaCaixa[1] * ey) - 2, y1 = (int)ceilf(cenaCaixa[3] * ey) + 2;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > telaW) x1 = telaW;
  if (y1 > telaH) y1 = telaH;
  if (x1 <= x0 || y1 <= y0) return;
  int nova = !cenas[i].tex || cenas[i].w != telaW || cenas[i].h != telaH;
  GFX_OUTRO_INI();
  glActiveTexture(GL_TEXTURE0);
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &ant);
  if (nova) {
    unsigned soma = cenas[i].soma, quadro = cenas[i].quadro;
    cenaSoltar(i);
    cenas[i].soma = soma; cenas[i].quadro = quadro; cenas[i].iguais = CENA_IGUAIS;
    cenas[i].w = telaW; cenas[i].h = telaH; cenas[i].uso = SDL_GetTicks();
    while (glGetError() != GL_NO_ERROR) {}
    glGenTextures(1, &cenas[i].tex);
    glBindTexture(GL_TEXTURE_2D, cenas[i].tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, telaW, telaH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  } else glBindTexture(GL_TEXTURE_2D, cenas[i].tex);
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, x0, telaH - y1, x0, telaH - y1, x1 - x0, y1 - y0);
  cenas[i].cx[0] = x0; cenas[i].cx[1] = y0; cenas[i].cx[2] = x1; cenas[i].cx[3] = y1;
  // Uma tela sem alfa, ou sem memoria: seguem as passadas de sempre.
  if (nova && glGetError() != GL_NO_ERROR) { cenaSoltar(i); cenaFalhou = 1; }
  else cenas[i].pronta = 1;
  glBindTexture(GL_TEXTURE_2D, (GLuint)ant);
  GFX_OUTRO_FIM();
  gfx_cena_copias++;
  if (nova && !cenaFalhou) varMontar(PV_COPIA);
}
void gfx_cena_parada(int i, void (*fundo)(void *), void (*desenhar)(void *), void *ctx) {
  const GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (!cenaPode()) {
    cenas[i].iguais = 0;
    if (fundo) fundo(ctx);
    desenhar(ctx);
    return;
  }
  int capturas = gfx_vidro_capturas;
  double copia = gfx_vidro_copia;
  unsigned somaFundo;
  cenas[i].uso = SDL_GetTicks();
  cenaSoma = 2166136261u;
  if (fundo) { cenaModo = 2; fundo(ctx); cenaModo = 0; }
  if (cenaLisa) {
    const float e[] = { telaLisa[0], telaLisa[1], telaLisa[2], telaLisa[3], gfx_hdr_ui, escAtiva };
    cenaSoma = vidroSomaBuf32(cenaSoma, e, sizeof e);
  } else cenaSoma = vidroSomaBuf32(cenaSoma, &escAtiva, sizeof escAtiva);
  somaFundo = cenaSoma;
  if (cenas[i].pronta && cenas[i].w == telaW && cenas[i].h == telaH) {
    CENA_ESTADO(CENA_GUARDA)
    cenaModo = 1;
    desenhar(ctx);
    cenaModo = 0;
    if (cenaSoma == cenas[i].soma && capturas == gfx_vidro_capturas && copia == gfx_vidro_copia) {
      float asp = gfx_tex_aspect_atual;
      const int *c = cenas[i].cx;
      subAtual[0] = (float)c[0] / telaW; subAtual[1] = (float)c[1] / telaH;
      subAtual[2] = (float)c[2] / telaW; subAtual[3] = (float)c[3] / telaH;
      cenaModo = 3; gfxBlend(0);
      { ESC_REAL_INI();
        gfx_rect(tela, cenas[i].tex, GFX_COPIA, 0, 0, 1, 0, 1, 1, 1, 1);
        ESC_REAL_FIM(); }
      gfxBlend(1); cenaModo = 0;
      subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f;
      gfx_tex_aspect_atual = asp;
      gfx_cena_usos++;
      return;
    }
    CENA_ESTADO(CENA_VOLTA)
    // Uma captura feita aqui leu a tela ainda sem o fundo: nao serve para ninguem.
    if (capturas != gfx_vidro_capturas || copia != gfx_vidro_copia) gfx_vidro_sujar();
    cenas[i].pronta = cenas[i].iguais = 0;
    capturas = gfx_vidro_capturas; copia = gfx_vidro_copia;
  }
  cenaModo = 2; cenaSoma = somaFundo;
  cenaCaixaZerar();
  desenhar(ctx);
  cenaModo = 0;
  cenas[i].iguais = cenas[i].iguais && capturas == gfx_vidro_capturas &&
                      copia == gfx_vidro_copia && cenaSoma == cenas[i].soma && cenas[i].quadro == gfx_quadro_n - 1u
                      ? cenas[i].iguais + 1 : 1;
  cenas[i].soma = cenaSoma; cenas[i].quadro = gfx_quadro_n;
  if (cenas[i].iguais >= CENA_IGUAIS) cenaCopiar(i);
}

// A PLACA DE UMA FOLHA DO PLAYER. Sombra, vidro e luz cobrem 0,9 tela com conta por
// ponto e ficam parados enquanto o foco anda pelas linhas. Vale so se a tela ainda e o
// furo do video, com ou sem o veu chapado: ai o que ha por baixo e uma cor so, conhecida.
void gfx_cena_sobre_video(int i, void (*desenhar)(void *), void *ctx) {
  if (ambIntacta < 2 || cenaModo) { desenhar(ctx); return; }
  cenaLisa = 1;
  gfx_cena_parada(i, NULL, desenhar, ctx);
  cenaLisa = 0;
}

// O furo com cantos E o veu do cartao numa passada so. gfx_furo_raio + o
// GFX_JANELA so-veu eram duas camadas do tamanho do cartao sobre o video vivo:
// o furo apaga o pixel (0,0,0,0) e o veu mistura por cima do zero, que e
// rgb*a e a. Esta escreve esse resultado direto (SRC_ALPHA, ZERO / ONE, ZERO:
// o destino e ignorado, ele ia ser apagado mesmo). Mesmo SDF, mesmo descarte
// dos cantos, mesmo pixel. `veu`, `rolada` e `exp` sao os de gfx_rect/JANELA.
void gfx_furo_raio_veu(GfxRect r, float raio, float veu, float rolada, float exp, float ca) {
  GfxRect t = r;
  GFX_FURO_ABERTO()
  dinDescarregar();
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  vidroFuro(t);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ZERO, GL_ONE, GL_ZERO);
  gfx_rect(r, 0, GFX_JANELA, veu, rolada, exp, raio, 0, 0, 0, ca);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

// FURO PARCIAL: multiplica cor e alfa do retangulo por 1 - a (a = 1 e o
// gfx_furo). O trailer do destaque entrando e saindo: o furo inteiro com a arte
// a (1 - a) por cima deixava as rampas da arte (alfa < 1 no "vazar" sobre o
// Frost) abertas para o plano de video ate a = 0,005, e ai o Frost voltava de
// uma vez (tests/pisca3_shot.c, home-stall: salto de 35 contra 0,9).
void gfx_furo_alfa(GfxRect r, float a) {
  GfxRect t = r;
  if (a >= 0.995f) { gfx_furo(r); return; }
  if (a <= 0.0f) return;
  GFX_FURO_ABERTO()
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  ambIntacta = 0;
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  vidroFuro(t);
  misturaEspecial = 1;
  glBlendFuncSeparate(GL_ZERO, GL_SRC_ALPHA, GL_ZERO, GL_SRC_ALPHA);
  gfx_rect(r, 0, GFX_COR, 0, 0, 0, 0.0f, 0, 0, 0, 1.0f - a);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  misturaEspecial = 0;
}

// Multiplica TUDO o que ja foi desenhado neste quadro (cor e alfa, que e
// pre-multiplicado na superficie) por `a`: onde havia home opaca passa a
// haver home * a sobre o plano de video * (1 - a). Um quad de tela cheia.
void gfx_dissolver_tela(float a) {
  GfxRect t = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (a >= 0.999f) return;
  if (a < 0.0f) a = 0.0f;
  GFX_FURO_ABERTO()
  misturaEspecial = 1;
  glBlendFuncSeparate(GL_ZERO, GL_SRC_ALPHA, GL_ZERO, GL_SRC_ALPHA);
  { ESC_REAL_INI();
    gfx_rect(t, 0, GFX_COR, 0, 0, 0, 0.0f, 0, 0, 0, a);
    ESC_REAL_FIM(); }
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  misturaEspecial = 0;
}

void gfx_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  // Com animacoes reduzidas, a superficie parada: e o mesmo "carregando" sem
  // nada passando por cima.
  if (anim_politica_reduzida) { gfx_cor(r, raio, cr, cg, cb, ca); return; }
  // Ciclo de 1,8 s: 1,35 s atravessando (de -0,25 a 1,35 da tela) e o resto
  // com a onda fora, para a tela respirar entre uma passada e outra.
  Uint32 ms = SDL_GetTicks() % 1800u;
  float onda = -0.25f + 1.60f * ((float)ms / 1350.0f);
  gfx_rect(r, 0, GFX_ESQUELETO, r.w / NV_TELA_W, onda, r.x / NV_TELA_W, raio,
           cr, cg, cb, ca);
}

void gfx_textura(GfxRect r, GLuint tex) {
  gfx_rect(r, tex, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, 1);
}

int gfx_snap_iniciar(int w, int h) {
  snapW = w; snapH = h;
  glGenTextures(1, &snapTex);
  glBindTexture(GL_TEXTURE_2D, snapTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);  // o bind acima foi por fora do gfx_rect
  glGenFramebuffers(1, &snapFbo);
  GLint ant = fboLigado();
  glBindFramebuffer(GL_FRAMEBUFFER, snapFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, snapTex, 0);
  GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  if (st != GL_FRAMEBUFFER_COMPLETE) {
    printf("snapshot indisponivel (fbo 0x%x) — seguindo sem ele\n", st);
    glDeleteFramebuffers(1, &snapFbo); glDeleteTextures(1, &snapTex);
    snapFbo = snapTex = 0;
    return 0;
  }
  return 1;
}

int gfx_snap_ok(void) { return snapFbo != 0; }

static unsigned snapGeracao;
int gfx_snap_ativo(void) { return snapAtivo; }
unsigned gfx_snap_geracao(void) { return snapGeracao; }
void gfx_snap_comecar(void) {
  if (!snapFbo || snapAtivo) return;
  snapGeracao++;
  gfx_ambiente_descarregar();   // a luz e da tela, nao do snapshot
  GFX_OUTRO_INI();
  snapTelaW = telaW; snapTelaH = telaH;
  telaW = snapW; telaH = snapH;
  snapAtivo = 1;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &snapFboAnt);
  glGetIntegerv(GL_VIEWPORT, snapVpAnt);
  glBindFramebuffer(GL_FRAMEBUFFER, snapFbo);
  if (gpun_opt_b2()) gpun_descartar_cor(0);
  // uTela continua em coordenadas de tela cheia: o viewport menor faz a
  // reducao sozinho, e nenhum codigo de layout precisa saber que existe FBO.
  glViewport(0, 0, snapW, snapH);
  GFX_OUTRO_FIM();
}

// 1 se o snapshot (ainda ligado como alvo) saiu PRETO nas faixas de baixo da
// metade esquerda — onde ha home por baixo do painel. Tres linhas de 1100 px
// lidas do FBO: uns 13 KB, so quando a copia e (re)pintada. Existe porque a
// copia parada do painel de Salvos saiu preta na TCL (Android) sem erro de GL:
// o sintoma do dono e a home sumida atras do Social.
int gfx_snap_vazio(int *maxCanal) {
  static unsigned char lin[1100 * 4];
  int k, i, mx = 0, n = snapW < 1100 ? snapW : 1100;
  if (!snapFbo || !snapAtivo) return 0;
  for (k = 0; k < 3; k++) {
    int y = snapH * (k == 0 ? 3 : k == 1 ? 5 : 7) / 10;
    glReadPixels(0, y, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, lin);
    for (i = 0; i < n * 4; i += 4) {
      if (lin[i] > mx) mx = lin[i];
      if (lin[i + 1] > mx) mx = lin[i + 1];
      if (lin[i + 2] > mx) mx = lin[i + 2];
    }
  }
  if (maxCanal) *maxCanal = mx;
  return mx <= 3;
}

void gfx_snap_terminar(void) {
  if (!snapFbo || !snapAtivo) return;
  GFX_OUTRO_INI();
  telaW = snapTelaW; telaH = snapTelaH;
  snapAtivo = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)snapFboAnt);
  glViewport(snapVpAnt[0], snapVpAnt[1], snapVpAnt[2], snapVpAnt[3]);
  GFX_OUTRO_FIM();
}

GLuint gfx_snap_tex(void) { return snapTex; }
void gfx_snap_fundo(float raioPx, float p, float veu, float cr, float cg, float cb) {
  char k[32];
  if (!snapTex || snapAtivo) return;
  // A chave leva a geracao: outra tela no mesmo alvo pede outra copia.
  snprintf(k, sizeof k, "snap#%u", snapGeracao);
  const GLuint d = gfx_desfocado_tela(snapTex, k, raioPx);
  const GfxRect r = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (d && p < 0.999f && scardMontar()) {
    GfxRect t = r; const float A[4] = { 100.0f, p, veu * p, 0 };
    if (escAtiva != 1.0f) { t.w *= escAtiva; t.h *= escAtiva; }
    const float v[1][8] = { { 0, 0, t.w, t.h, 0, 0, 1, 1 } };
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, d);
    glUseProgram(scardProg); glUniform1i(scardU[6], 1);
    gfxBlend(0);
    scardDesenhar(t, 0, A, 1.0f, snapTex, v, 1);
    gfxBlend(1);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, 0); glActiveTexture(GL_TEXTURE0);
    return;
  }
  // O veu vai na mesma passada (uFoco), e parado so a copia desfocada e pintada: eram tres
  // telas cheias por quadro, e a C9 caia para 30 fps.
  gfx_tex_aspect_atual = 0.0f;
  { ESC_REAL_INI();
    if (!d || p < 0.999f) gfx_rect(r, snapTex, GFX_SNAP, veu * p, 0.0f, 1.0f, 0.0f, cr, cg, cb, 1.0f);
    if (d && p > 0.004f) gfx_rect(r, d, GFX_SNAP, veu * p, p < 0.999f ? 0.0f : 2.0f, 1.0f, 0.0f, cr, cg, cb, p < 0.999f ? p : 1.0f);   // 2: B-spline, so parado (4 leituras)
    ESC_REAL_FIM(); }
}

void gfx_snap_desenhar_veu(float r, float g, float b, float forca) {
  if (!snapTex) return;
  GfxRect t = { 0, 0, NV_TELA_W, NV_TELA_H };
  gfx_tex_aspect_atual = 0.0f;
  { ESC_REAL_INI();
    gfx_rect(t, snapTex, GFX_SNAP, forca, 0.0f, 1.0f, 0.0f, r, g, b, 1.0f);
    ESC_REAL_FIM(); }
}
void gfx_snap_desenhar(void) { gfx_snap_desenhar_veu(0, 0, 0, 0); }

// O PISO: a tela como esta agora, copiada para uma textura. Serve a quem
// empilha varias camadas paradas (salvospainel.c): elas sao pintadas uma vez, a
// tela e copiada, e os quadros seguintes desenham so a copia. Sao os mesmos
// pixels, porque a copia sai da propria tela; por isso o vidro com desfoque
// tambem entra, o que um alvo a parte (GfxMini) nao permite.
static GLuint pisoTex;
static int pisoW, pisoH;
static unsigned pisoGer;
unsigned gfx_piso_geracao(void) { return pisoGer; }
void gfx_piso_liberar(void) {
  if (pisoTex) { gfx_tex_esquecer(pisoTex); glDeleteTextures(1, &pisoTex); }
  pisoTex = 0; pisoW = pisoH = 0;
}
int gfx_piso_ok(void) { return pisoTex && pisoW == telaW && pisoH == telaH; }
int gfx_piso_copiar(void) {
  if (snapAtivo || miniAtiva || giroOn || gfxTr.on || telaW <= 0 || telaH <= 0 ||
      gfx_opacidade_grupo != 1.0f || gfx_osd_mult != 1.0f || gfx_hdr_ui != 1.0f) return 0;
  gfx_ambiente_descarregar();
  dinDescarregar();
  if (pisoTex && (pisoW != telaW || pisoH != telaH)) gfx_piso_liberar();
  GFX_OUTRO_INI();
  glActiveTexture(GL_TEXTURE0);
  if (!pisoTex) {
    glGenTextures(1, &pisoTex);
    if (!pisoTex) { GFX_OUTRO_FIM(); return 0; }
    glBindTexture(GL_TEXTURE_2D, pisoTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, telaW, telaH, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    pisoW = telaW; pisoH = telaH;
  } else glBindTexture(GL_TEXTURE_2D, pisoTex);
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, telaW, telaH);
  pisoGer++;
  gfx_tex_esquecer(0);
  // O nome da textura fica, o conteudo mudou: nenhum vidro reaproveita captura.
  gfx_vidro_sujar();
  GFX_OUTRO_FIM();
  return 1;
}
static int folhaArea(GfxRect r, GLint area[4]) {
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  int x = (int)floorf(r.x * ex + 0.5f), y = (int)floorf(r.y * ey + 0.5f);
  int w = (int)floorf(r.w * ex + 0.5f), h = (int)floorf(r.h * ey + 0.5f);
  if (!progsVar[PV_FOLHA].prog || snapAtivo || miniAtiva || giroOn || gfxTr.on || escAtiva != 1.0f || telaW <= 0 || telaH <= 0 ||
      gfx_opacidade_grupo != 1.0f || gfx_osd_mult != 1.0f || gfx_hdr_ui != 1.0f ||
      x < 0 || y < 0 || w < 1 || h < 1 || w > 2048 || x + w > telaW || y + h > telaH) return 0;
  area[0] = x; area[1] = telaH - y - h;
  area[2] = w; area[3] = h;
  return 1;
}

// O mesmo atlas de gfx_folha_desenhar, sem ler a tela. Nao entrar em
// miniAtiva: mudaria o fade do rodape e a resolucao da seda do Sense.
int gfx_folha_assar(GfxMini *m, GfxRect r, void (*pintar)(int, Uint32), Uint32 agora) {
  GLint area[4], vp[4];
  if (!folhaArea(r, area)) return 0;
  int x = area[0], w = area[2];
  // -1 pede a copia antiga. 0 recusa o preparo pelos gates comuns.
  if (x < w || x + w > 4096 || r.w * ((float)telaW / NV_TELA_W) != (float)w) return -1;
  gfx_ambiente_descarregar();
  dinDescarregar();
  glActiveTexture(GL_TEXTURE0);
  // Manter a metade cheia nas coordenadas exatas da tela preserva a
  // interpolacao, as sombras e a tesoura. A altura do alvo nao muda por aba.
  if (!gfx_mini_alvo(m, x + w, area[1] + area[3]) || !m->tex || !m->fbo) return -1;
  GLint ant = fboLigado();
  glGetIntegerv(GL_VIEWPORT, vp);
  int blend = blendLigado;
  GfxRecorteAnt rec = { recorteAtivo, { recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3] } };
  int furo = furoAtivo;
  furoAtivo = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, m->fbo);
  gfx_sem_recorte();
  glClear(GL_COLOR_BUFFER_BIT);
  glViewport(0, 0, telaW, telaH);
  pintar(1, agora);
  gfx_recorte(r.x - r.w, r.y, r.w, r.h);
  folhaRuidoX = (float)w;
  pintar(0, agora);
  folhaRuidoX = 0.0f;
  furoAtivo = furo;
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  glViewport(vp[0], vp[1], vp[2], vp[3]);
  gfx_recorte_voltar(rec);
  gfxBlend(blend);
  vidroEsquecerFonte(m->tex);
  return 1;
}

int gfx_folha_copiar(GfxMini *m, GfxRect r, int qual) {
  GLint area[4];
  if (!folhaArea(r, area)) return 0;
  int w = area[2], h = area[3];
  gfx_ambiente_descarregar();
  dinDescarregar();
  GFX_OUTRO_INI();
  if (m->fbo) gfx_mini_liberar(m);
  glActiveTexture(GL_TEXTURE0);
  if (!m->tex) glGenTextures(1, &m->tex);
  if (!m->tex) { GFX_OUTRO_FIM(); return 0; }
  glBindTexture(GL_TEXTURE_2D, m->tex);
  if (m->w != 2 * w || m->h != h) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2 * w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m->w = 2 * w; m->h = h;
  }
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, qual ? w : 0, 0, area[0], area[1], w, h);
  gfx_tex_esquecer(0);
  vidroEsquecerFonte(m->tex);   // a tela nao mudou: o desfoque capturado segue valendo
  GFX_OUTRO_FIM();
  return 1;
}
int gfx_folha_desenhar(const GfxMini *m, GfxRect r, GfxRect lugar, float raioPx, float cheia, float a) {
  float ant[4];
  if (!m->tex || !progsVar[PV_FOLHA].prog || r.w < 1.0f || r.h < 1.0f || lugar.w < 1.0f || lugar.h < 1.0f) return 0;
  memcpy(ant, gfx_janela_atual, sizeof ant);
  gfx_janela_atual[0] = (r.x - lugar.x) / lugar.w; gfx_janela_atual[1] = (r.y - lugar.y) / lugar.h;
  gfx_janela_atual[2] = r.w / lugar.w;             gfx_janela_atual[3] = r.h / lugar.h;
  gfx_tex_aspect_atual = 0.0f;
  float w = m->fbo ? floorf(lugar.w * ((float)telaW / NV_TELA_W) + 0.5f) / m->w : 0.5f;
  float h = m->fbo ? floorf(lugar.h * ((float)telaH / NV_TELA_H) + 0.5f) / m->h : 1.0f;
  folhaPedida = 1;
  gfx_rect(r, m->tex, GFX_MINI, fmaxf(0.0f, fminf(1.0f, cheia)), w, h, raioPx / r.h, 0.5f / m->w, 0.5f / m->h, 1, a);
  folhaPedida = 0;
  memcpy(gfx_janela_atual, ant, sizeof ant);
  return 1;
}
void gfx_piso_desenhar(void) {
  if (!pisoTex) return;
  GfxRect r = { 0, 0, NV_TELA_W, NV_TELA_H };
  gfx_tex_aspect_atual = 0.0f;
  { ESC_REAL_INI();
    gfx_rect(r, pisoTex, GFX_SNAP, 0, 0.0f, 1.0f, 0.0f, 0, 0, 0, 1.0f);
    ESC_REAL_FIM(); }
}

// Somente a composicao opaca (arte e veus). Texto, video, foco e molas nunca
// entram no snapshot. A primeira ocorrencia vai direto: nao trocar de FBO
// em cada quadro enquanto a pessoa percorre rapidamente varias artes.
int gfx_fundo_fixo(GLuint tex, float aspecto, int variante,
                   void (*pintar)(GLuint, float, int)) {
  return gfx_fundo_fixo_tom(tex, aspecto, variante, 0, pintar);
}

int gfx_fundo_fixo_tom(GLuint tex, float aspecto, int variante, float tom,
                       void (*pintar)(GLuint, float, int)) {
  static unsigned geracao, contexto, ultimo;
  static int pronta, anterior, leve;
  static float asp, dither, tomAnterior, escala;
  static void (*desenho)(GLuint, float, int);
  if (!tex || !snapFbo || snapAtivo || miniAtiva || giroOn || recorteAtivo ||
      gfxTr.on || gfx_opacidade_grupo != 1.0f ||
      gfx_hdr_output || gfx_hdr_ui != 1.0f || gfx_osd_mult != 1.0f ||
      gfx_modos_desligados || gfx_desliza_atual != 0.0f || !blendLigado ||
      telaW != snapW || telaH != snapH || subAtual[0] != 0 || subAtual[1] != 0 ||
      subAtual[2] != 1 || subAtual[3] != 1) return 0;
  float ruido = ajustes_suavizar_degrades();
  int igual = fundoFixoFonte == tex && asp == aspecto && desenho == pintar &&
              anterior == variante && tomAnterior == tom && escala == escAtiva &&
              leve == efeitosLeves && dither == ruido &&
              contexto == gfx_ctx_geracao() && geracao == snapGeracao;
  unsigned intervalo = gfx_quadro_n - ultimo;
  ultimo = gfx_quadro_n;
  if (!igual) {
    fundoFixoFonte = tex; asp = aspecto; desenho = pintar; anterior = variante;
    tomAnterior = tom; escala = escAtiva;
    leve = efeitosLeves; dither = ruido; contexto = gfx_ctx_geracao();
    geracao = snapGeracao; pronta = 0;
    return 0;
  }
  if (!pronta) {
    if (intervalo != 1) return 0;
    gfx_snap_comecar();
    pintar(tex, aspecto, variante);
    gfx_snap_terminar();
    geracao = snapGeracao;
    pronta = 1;
    // O nome do snapshot nao mudou, mas o vidro por cima le pixels novos.
    gfx_vidro_sujar();
  }
  gfx_snap_desenhar();
  return 1;
}

void gfx_snap_encerrar(void) {
  snapGeracao++;
  if (snapFbo) glDeleteFramebuffers(1, &snapFbo);
  if (snapTex) glDeleteTextures(1, &snapTex);
  snapFbo = snapTex = 0;
}

// --- icones ------------------------------------------------------------------
static char dirIcones[512];
static char dirArteGfx[512] = "deploy/app/art";
void gfx_arte_caminho(const char *rel, char *out, unsigned n) {
  snprintf(out, n, "%s/%s", dirArteGfx, rel);
}
static GLuint smartphoneTex;
static int smartphoneTentou;

// O TPK atualiza somente libnuvio.so: res/art ainda pode vir de um pacote
// anterior ao botao do celular. Um icone essencial novo precisa acompanhar o
// nucleo. E o MESMO PNG Lucide do pacote, sem desenho aproximado; 1244 bytes
// no binario e 64 KiB de textura, somente quando usado pela primeira vez.
// Nao passa pelo cache de arquivo: ausencia de arte antiga nao entra no ciclo
// de decode/recuo nem deixa o botao vazio. Uma falha de decode/alocacao tambem
// nao vira trabalho por quadro; encerrar o contexto permite outra tentativa.
static GLuint smartphoneObter(void) {
  SDL_RWops *rw;
  SDL_Surface *s, *rgba;
  if (smartphoneTentou) return smartphoneTex;
  smartphoneTentou = 1;
  rw = SDL_RWFromConstMem(gfx_smartphone_png, sizeof gfx_smartphone_png);
  s = rw ? IMG_Load_RW(rw, 1) : NULL;
  if (!s) return 0;
  rgba = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(s);
  if (!rgba) return 0;
  glGenTextures(1, &smartphoneTex);
  if (smartphoneTex) {
    glBindTexture(GL_TEXTURE_2D, smartphoneTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rgba->w, rgba->h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gfx_tex_esquecer(0);
  }
  SDL_FreeSurface(rgba);
  return smartphoneTex;
}

static void iconesEncerrar(void) {
  if (smartphoneTex) {
    gfx_tex_esquecer(smartphoneTex);
    glDeleteTextures(1, &smartphoneTex);
  }
  smartphoneTex = 0;
  smartphoneTentou = 0;
}

void gfx_icones_dir(const char *dirArte) {
  snprintf(dirArteGfx, sizeof dirArteGfx, "%s", dirArte ? dirArte : ".");
  snprintf(dirIcones, sizeof dirIcones, "%s/icones", dirArte ? dirArte : ".");
}

// ICONE FRIO: o primeiro uso espera o decode e o traco surgia inteiro num quadro.
// Quem foi visto esperando acende em 120 ms; o que ja estava no cache, nunca.
#define ICONE_FRIO_N 256
#define ICONE_FRIO_MS 120.0f
static float iconeAcende(const char *nome, int tem) {
  static struct { unsigned h; Uint32 espera, chegou; } frio[ICONE_FRIO_N];
  unsigned h = 2166136261u;
  Uint32 agora = SDL_GetTicks();
  for (const char *c = nome; *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
  int i = (int)(h % ICONE_FRIO_N);
  if (!tem) {
    frio[i].h = h; frio[i].espera = agora ? agora : 1u; frio[i].chegou = 0;
    return 0.0f;
  }
  if (frio[i].h != h || !frio[i].espera) return 1.0f;
  if (!frio[i].chegou) {
    // Saiu da tela antes de chegar: quem volta encontra o icone pronto.
    if (agora - frio[i].espera > 200u) { frio[i].espera = 0; return 1.0f; }
    frio[i].chegou = agora ? agora : 1u;
  }
  float a = ((float)(agora - frio[i].chegou) + 16.0f) / ICONE_FRIO_MS;
  if (a >= 1.0f) { frio[i].espera = 0; return 1.0f; }
  return a;
}

void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  char cam[600];
  GLuint t;
  if (!nome || !nome[0] || ca <= 0.0f || r.w <= 0.0f || r.h <= 0.0f) return;
  if (!strcmp(nome, "aj_smartphone")) t = smartphoneObter();
  else {
    if (!dirIcones[0]) return;
    // Caminho ABSOLUTO: o diretorio de trabalho do app nao e a pasta da arte,
    // e com caminho relativo o IMG_Load falha e o icone some sem erro.
    // Mesma armadilha ja documentada em extras_caminho_marca.
    snprintf(cam, sizeof cam, "%s/%s.png", dirIcones, nome);
    // Pede pela largura de desenho: um icone de 38px nao precisa dos 128 do
    // arquivo, e o teto por uso e o que mantem o cache fora do vermelho.
    t = tex_obter_larg(cam, r.w);
    ca *= iconeAcende(nome, t != 0);
  }
  if (!t) return;
  gfx_tex_aspect_atual = 0.0f;   // o arquivo ja e quadrado
  gfx_rect(r, t, GFX_MARCA, 0, 0, 0, 0.0f, cr, cg, cb, ca);
}

void gfx_recorte(float x, float y, float w, float h) {
  GFX_OUTRO_INI();
  if (w <= 0.0f || h <= 0.0f) { glEnable(GL_SCISSOR_TEST); glScissor(0, 0, 0, 0);
                                recorteAtivo = 1; memset(recorteBox, 0, sizeof recorteBox);
                                GFX_OUTRO_FIM(); return; }
  // Duas conversoes acontecem aqui, e em nenhum outro lugar do app:
  //
  // 1. glScissor conta do canto INFERIOR esquerdo; o resto trabalha com y
  //    crescendo para baixo.
  // 2. glScissor fala em PIXEIS DO BUFFER, nao nas coordenadas de layout. Em
  //    tela retina o buffer tem o dobro do tamanho, e sem a escala o recorte
  //    cobria um quarto da area pedida — o menu lateral perdia os dois
  //    primeiros itens e os rotulos saiam cortados no meio da palavra.
  float ex = (float)telaW / NV_TELA_W, ey = (float)telaH / NV_TELA_H;
  GFX_TR_RECT(x, y, w, h);
  if (escAtiva != 1.0f) { x *= escAtiva; y *= escAtiva; w *= escAtiva; h *= escAtiva; }
  int yy = (int)((NV_TELA_H - (y + h)) * ey);
  if (miniAtiva) {   // layout -> pixel do alvo da miniatura
    ex = ey = miniEsc;
    x -= miniX0;
    yy = (int)((float)miniPxH - (y + h - miniY0) * miniEsc);
  }
  glEnable(GL_SCISSOR_TEST);
  glScissor((int)(x * ex), yy, (int)(w * ex), (int)(h * ey));
  recorteAtivo = 1;
  recorteBox[0] = (int)(x * ex); recorteBox[1] = yy;
  recorteBox[2] = (int)(w * ex); recorteBox[3] = (int)(h * ey);
  GFX_OUTRO_FIM();
}
void gfx_sem_recorte(void) { glDisable(GL_SCISSOR_TEST); recorteAtivo = 0; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  GfxRecorteAnt ant = { recorteAtivo, { recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3] } };
  gfx_recorte(x, y, w, h);
  if (!ant.ativo) return ant;
  int x0 = recorteBox[0] > ant.box[0] ? recorteBox[0] : ant.box[0];
  int y0 = recorteBox[1] > ant.box[1] ? recorteBox[1] : ant.box[1];
  int x1 = recorteBox[0] + recorteBox[2] < ant.box[0] + ant.box[2] ? recorteBox[0] + recorteBox[2] : ant.box[0] + ant.box[2];
  int y1 = recorteBox[1] + recorteBox[3] < ant.box[1] + ant.box[3] ? recorteBox[1] + recorteBox[3] : ant.box[1] + ant.box[3];
  recorteBox[0] = x0; recorteBox[1] = y0;
  recorteBox[2] = x1 > x0 ? x1 - x0 : 0; recorteBox[3] = y1 > y0 ? y1 - y0 : 0;
  glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]);
  return ant;
}
void gfx_recorte_voltar(GfxRecorteAnt ant) {
  if (!ant.ativo) { gfx_sem_recorte(); return; }
  memcpy(recorteBox, ant.box, sizeof recorteBox);
  glEnable(GL_SCISSOR_TEST); recorteAtivo = 1;
  glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]);
}

static int criaAlvo(int i, int w, int h) {
  glGenTextures(1, &borTex[i]);
  glBindTexture(GL_TEXTURE_2D, borTex[i]);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);  // o bind acima foi por fora do gfx_rect
  glGenFramebuffers(1, &borFbo[i]);
  GLint ant = fboLigado();
  glBindFramebuffer(GL_FRAMEBUFFER, borFbo[i]);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, borTex[i], 0);
  GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  return st == GL_FRAMEBUFFER_COMPLETE;
}

int gfx_borrao_iniciar(int w, int h) {
  borW = w; borH = h;
  // 0/1 = par do detalhe (ping-pong do gaussiano), 2/3 = par da home
  if (!criaAlvo(0, w, h) || !criaAlvo(1, w, h) ||
      !criaAlvo(2, w, h) || !criaAlvo(3, w, h)) {
    gfx_borrao_encerrar();
    printf("desfoque indisponivel: seguindo sem ele\n");
    return 0;
  }
  return 1;
}

// Desenha a arte no alvo e passa duas vezes o gaussiano. So roda quando a arte
// muda — o resultado fica guardado na textura.
void gfx_borrao_gerar(int via, unsigned int tex, float texAspecto) {
  int a0 = via ? 2 : 0, a1 = via ? 3 : 1;
  if (!borFbo[a0] || !tex) return;
  GfxRect cheio = { 0, 0, NV_TELA_W, NV_TELA_H };
  gfx_ambiente_descarregar();   // pendente e da tela, nao deste alvo
  { static int nLog;   // #318: o desfoque em FBO roda quando a tela nova traz arte nova
    if (nLog < 40) { nLog++; printf("[transicao] desfoque de fundo (FBO %s) t=%u\n", via ? "home" : "detalhe", (unsigned)SDL_GetTicks()); } }
  ESC_REAL_INI();
  GFX_OUTRO_INI();
  ARTE_FORA_INI();   // borW x borH scratch target, telaW unchanged: not the screen
  GLint fboAnt = fboLigado(), vpAnt[4];
  glGetIntegerv(GL_VIEWPORT, vpAnt);
  gfxBlend(0);
  glViewport(0, 0, borW, borH);

  glBindFramebuffer(GL_FRAMEBUFFER, borFbo[a0]);
  // As tres passadas cobrem o alvo inteiro, opacas: o que havia nele nao
  // interessa, e dizer isso a GPU de ladrilhos poupa a leitura dele.
  gpun_descartar_cor(0);
  gfx_tex_aspect_atual = texAspecto;
  gfx_rect(cheio, tex, GFX_SNAP, 0, 0, 0, 0.0f, 0, 0, 0, 1.0f);
  gfx_tex_aspect_atual = 0.0f;

  // O passo e maior que um texel: com passo de um texel o desfoque mal cobre
  // 4px do alvo, que esticado 4x ainda deixa a estrutura da imagem visivel.
  float px = NV_BLUR_PASSO / (float)borW, py = NV_BLUR_PASSO / (float)borH;
  glBindFramebuffer(GL_FRAMEBUFFER, borFbo[a1]);
  gpun_descartar_cor(0);
  gfx_rect(cheio, borTex[a0], GFX_BLUR, 0, px, 0.0f, 0.0f, 0, 0, 0, 1.0f);
  glBindFramebuffer(GL_FRAMEBUFFER, borFbo[a0]);
  gpun_descartar_cor(0);
  gfx_rect(cheio, borTex[a1], GFX_BLUR, 0, 0.0f, py, 0.0f, 0, 0, 0, 1.0f);

  gfxBlend(1);
  // Volta ao alvo de ANTES (a janela, ou o alvo interno do nivel 2), e nao ao 0.
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
  glViewport(vpAnt[0], vpAnt[1], vpAnt[2], vpAnt[3]);
  ARTE_FORA_FIM();
  GFX_OUTRO_FIM();
  ESC_REAL_FIM();
}

void gfx_borrao_desenhar(int via, GfxRect r, float alpha) {
  int a0 = via ? 2 : 0;
  if (!borTex[a0]) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, borTex[a0], GFX_FUNDO, 0, 0, 0, 0.0f, 0, 0, 0, alpha);
}

// --- FLUXO 01 · M6: degrade, sombra e brilho do foco ------------------------
// Os tres programas sao montados sob demanda (como os do upscaler): a Home de
// hero fixo e a unica tela que os usa, e o arranque nao paga a compilacao.
static int progM6(GfxModo m) {
  static int falhou[4];
  int i = (int)m - (int)GFX_GRAD4;
  if (i < 0 || i > 3) return 0;
  if (progs[m].prog) return 1;
  if (falhou[i]) return 0;
  if (!progMontar(m)) { falhou[i] = 1; return 0; }
  progAtual = -1;
  return 1;
}
static void corRgba(unsigned c, float out[4]) {
  out[0] = (float)((c >> 24) & 255u) / 255.0f;
  out[1] = (float)((c >> 16) & 255u) / 255.0f;
  out[2] = (float)((c >> 8) & 255u) / 255.0f;
  out[3] = (float)(c & 255u) / 255.0f;
}

static int a2TokenOff(const char *texto) {
  if (!texto) return 0;
  const unsigned char *cursor = (const unsigned char *)texto;
  while (*cursor) {
    while (*cursor && (*cursor <= ' ' || *cursor == ',' || *cursor == ';' || *cursor == ':'))
      cursor++;
    if (!*cursor) break;
    const unsigned char *inicio = cursor;
    while (*cursor && *cursor > ' ' && *cursor != ',' && *cursor != ';' && *cursor != ':')
      cursor++;
    size_t tamanho = (size_t)(cursor - inicio);
    if (tamanho == 2 && (inicio[0] == 'a' || inicio[0] == 'A') && inicio[1] == '2')
      return 1;
    if (tamanho == 3 && (inicio[0] == 'a' || inicio[0] == 'A') &&
        (inicio[1] == 'l' || inicio[1] == 'L') && (inicio[2] == 'l' || inicio[2] == 'L'))
      return 1;
  }
  return 0;
}

static int a2_opt_ativo(void) {
  static int arqLido = 0;
  static int arqOff = 0;
  static unsigned arqQuadro = 0;
  const char *env = getenv("NUVIO_OPT_OFF");
  if (env && a2TokenOff(env)) return 0;
  if (!arqLido || gfx_quadro_n == 0 || arqQuadro != gfx_quadro_n) {
    char buf[512];
    int desativado = 0;
    FILE *arquivo = nv_opt_arquivo();
    if (arquivo) {
      size_t lidos = fread(buf, 1, sizeof buf - 1, arquivo);
      buf[lidos] = '\0';
      fclose(arquivo);
      if (a2TokenOff(buf)) desativado = 1;
    }
#ifdef NV_ANDROID
    if (!desativado) {
      char prop[PROP_VALUE_MAX] = "";
      if (__system_property_get("debug.nuvio.optoff", prop) > 0 && a2TokenOff(prop))
        desativado = 1;
    }
#endif
    arqOff = desativado;
    arqQuadro = gfx_quadro_n;
    arqLido = 1;
  }
  return !arqOff;
}

static int degradeIntervaloAtivo(int n, const float *pos, const float cores[4][4],
                                 float dimPx, float *outT0, float *outT1) {
  int primeiro = -1, ultimo = -1;
  for (int idx = 0; idx < n; idx++) {
    if (!isfinite(pos[idx]) || (idx > 0 && pos[idx] < pos[idx - 1])) {
      *outT0 = 0.0f;
      *outT1 = 1.0f;
      return 1;
    }
    if (cores[idx][3] > 0.0f) {
      if (primeiro < 0) primeiro = idx;
      ultimo = idx;
    }
  }
  if (primeiro < 0 || gfx_opacidade_grupo <= 0.0f) return 0;

  float t0 = 0.0f;
  float t1 = 1.0f;
  float margem = 0.0f;
  if (dimPx > 0.0f) {
    float fator = (escAtiva > 0.0f && escAtiva < 1.0f) ? escAtiva : 1.0f;
    if (miniAtiva && miniEsc > 0.0f && miniEsc < 1.0f) fator *= miniEsc;
    else if (!miniAtiva && telaH > 0 && telaH < (int)NV_TELA_H)
      fator *= (float)telaH / NV_TELA_H;
    if (fator < 0.05f) fator = 0.05f;
    margem = 2.0f / (dimPx * fator);
  }
  if (primeiro > 0) {
    float limInf = pos[primeiro - 1];
    if (limInf > 0.0f) {
      t0 = limInf - margem;
      if (t0 > 0.0f && dimPx > 0.0f) t0 = floorf(t0 * dimPx) / dimPx;
      if (t0 < 0.0f) t0 = 0.0f;
    }
  }
  if (ultimo < n - 1) {
    float limSup = pos[ultimo + 1];
    if (limSup < 1.0f) {
      t1 = limSup + margem;
      if (t1 < 1.0f && dimPx > 0.0f) t1 = ceilf(t1 * dimPx) / dimPx;
      if (t1 > 1.0f) t1 = 1.0f;
    }
  }
  if (t1 <= t0) return 0;
  *outT0 = t0;
  *outT1 = t1;
  return 1;
}

// Nao usar o composto se o estado mudaria o alfa entre as passadas. Dentro
// do snapshot o desenho original serve tambem de referencia pixel a pixel.
// Os compostos sao sempre de tela cheia, com medidas em fracao dela: a camada
// ampliada ou reduzida (escala.h) nao os toca, e eles saem em pixel real.
static int compostoCb(GfxModo modo) {
  static int falhou[2];
  if (gfx_modos_desligados || gfx_opacidade_grupo != 1.0f || !blendLigado ||
      gfx_hdr_output || gfx_hdr_ui != 1.0f || gfx_osd_mult != 1.0f ||
      snapAtivo || miniAtiva || giroOn || gfxTr.on || recorteAtivo ||
      gfx_desliza_atual != 0 || misturaEspecial) return 0;
  if (progs[modo].prog) return 1;
  int i = modo == GFX_VEUS_CB;
  if (falhou[i]) return 0;
  falhou[i] = !progMontarEm(&progs[modo], modo, i);
  progAtual = -1;
  return !falhou[i];
}

int gfx_arte_cb(GLuint atual, float asp, float alfa, GLuint anterior, float aspAnt, float base) {
  if (!atual || base <= .002f || (!anterior && base == 1.0f) || !compostoCb(GFX_ARTE_CB)) return 0;
  camTexB = anterior ? anterior : atual;
  camAspB = anterior ? aspAnt : asp;
  camAlfaB = anterior ? base : 0;
  gfx_tex_aspect_atual = asp;
  { ESC_REAL_INI();
    gfx_rect((GfxRect){0,0,NV_TELA_W,NV_TELA_H}, atual, GFX_ARTE_CB,
             alfa, 0, 0, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), base);
    ESC_REAL_FIM(); }
  gfx_tex_aspect_atual = 0;
  glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, 0); glActiveTexture(GL_TEXTURE0);
  return 1;
}

int gfx_cortina_cb(GLuint nova, float asp, GLuint anterior, float aspAnt, float e, float dx, float dy, float a) {
  if (!anterior || a <= .002f || !compostoCb(GFX_ARTE_CB)) return 0;
  camTexB = anterior; camAspB = aspAnt; camAlfaB = nova ? 1.0f : 0.0f;
  if (!nova) { nova = anterior; asp = aspAnt; a = 0.999f; }   // recolhe: a saida tem alfa por pixel
  gfx_tex_aspect_atual = asp;
  { ESC_REAL_INI();
    gfx_rect((GfxRect){0,0,NV_TELA_W,NV_TELA_H}, nova, GFX_ARTE_CB,
             e, dx, dy, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
    ESC_REAL_FIM(); }
  gfx_tex_aspect_atual = 0;
  glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, 0); glActiveTexture(GL_TEXTURE0);
  return 1;
}

// Empacota apenas trechos de alfa variavel, preservando o arredondamento de
// cbAlfa em cada parada. Cores distintas ou mais trechos usam gfx_degrade.
static int rampasCb(const GfxVeuCb *d, float a, int max, float *inicio, float *inv,
                    float *delta, float *base) {
  if (d->n < 2 || d->n > 8 || d->p[0] != 0) return 0;
  int n = 0, ultimo = 0;
  for (int i = 0; i < d->n; i++) {
    if ((d->c[i] >> 8) != (NV_C_BG_NEUTRAL >> 8)) return 0;
    int b = (int)((d->c[i] & 255u) * a + .5f);
    if (!i) *base = b / 255.0f;
    else if (b != ultimo) {
      float largura = d->p[i] - d->p[i-1];
      if (n == max || largura <= .0005f) return 0;
      inicio[n] = d->p[i-1]; inv[n] = 1.0f / largura;
      delta[n++] = (b - ultimo) / 255.0f;
    }
    ultimo = b;
  }
  return 1;   // depois da ultima parada a soma das rampas fica no alfa dela, como em cbDegrade
}

int gfx_veus_cb(const GfxVeuCb *vertical, const GfxVeuCb *segundo, int horizontal, float alfa) {
  if (!b3Ativo || alfa <= .002f || alfa > 1 || !compostoCb(GFX_VEUS_CB)) return 0;
  memset(gfxG4p, 0, sizeof gfxG4p); memset(gfxG4c, 0, sizeof gfxG4c);
  if (!rampasCb(vertical, alfa, 4, gfxG4p, gfxG4c[0], gfxG4c[1], &gfxG4c[3][2]) ||
      !rampasCb(segundo, alfa, 2, gfxG4c[2], gfxG4c[2]+2, gfxG4c[3], &gfxG4c[3][3])) return 0;
  // Radial: uPar = (2 + rx, ry), uRaio = cy (o corpo do GFX_VEUS_CB nao usa canto).
  if (horizontal == GFX_VEU_RADIAL && (segundo->rx <= 0.0f || segundo->ry <= 0.0f)) return 0;
  ESC_REAL_INI();
  if (horizontal == GFX_VEU_RADIAL)
    gfx_rect((GfxRect){0,0,NV_TELA_W,NV_TELA_H}, 0, GFX_VEUS_CB,
             0, 2.0f + segundo->rx, segundo->ry, segundo->cy, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 1);
  else
    gfx_rect((GfxRect){0,0,NV_TELA_W,NV_TELA_H}, 0, GFX_VEUS_CB,
             0, (float)horizontal, 0, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 1);
  ESC_REAL_FIM();
  return 1;
}

void gfx_degrade(GfxRect r, float raioPx, int horizontal, int n,
                 const float *pos, const unsigned *cor) {
  if (n < 1 || !pos || !cor || r.w <= 0.0f || r.h <= 0.0f || !progM6(GFX_GRAD4)) return;
  if (n > 4) n = 4;
  for (int i = 0; i < 4; i++) {
    corRgba(cor[i < n ? i : n - 1], gfxG4c[i]);
    // Parada que nao existe fica alem de 1: a rampa ate ela e da mesma cor.
    gfxG4p[i] = i < n ? pos[i] : 1.0f + (float)i;
  }
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  if (a2_opt_ativo() && progs[GFX_GRAD4].sub >= 0 &&
      subAtual[0] == 0.0f && subAtual[1] == 0.0f &&
      subAtual[2] == 1.0f && subAtual[3] == 1.0f) {
    float t0 = 0.0f, t1 = 1.0f;
    if (!degradeIntervaloAtivo(n, pos, gfxG4c, horizontal ? r.w : r.h, &t0, &t1)) return;
    if (t0 > 0.0f || t1 < 1.0f) {
      float subAnt[4];
      if (ambPendente) gfx_ambiente_descarregar();
      memcpy(subAnt, subAtual, sizeof subAnt);
      if (horizontal) { subAtual[0] = t0; subAtual[2] = t1; }
      else { subAtual[1] = t0; subAtual[3] = t1; }
      gfx_rect(r, 0, GFX_GRAD4, 0.0f, horizontal ? 1.0f : 0.0f, 0.0f, raio, 1.0f, 1.0f, 1.0f, 1.0f);
      memcpy(subAtual, subAnt, sizeof subAtual);
      return;
    }
  }
  gfx_rect(r, 0, GFX_GRAD4, 0.0f, horizontal ? 1.0f : 0.0f, 0.0f, raio, 1.0f, 1.0f, 1.0f, 1.0f);
}

// gfx_degrade(r, raioPx, 1, nx...) e, por cima, gfx_degrade(r, raioPx, 0, ny...):
// o par de veus de leitura (lado e base) de quase toda arte grande. Onde os dois
// se cruzam o pixel e pintado uma vez so.
void gfx_degrade_par(GfxRect r, float raioPx, int nx, const float *px, const unsigned *cx,
                     int ny, const float *py, const unsigned *cy) {
  static int falhou;
  float x0 = 0.0f, x1 = 1.0f, y0 = 0.0f, y1 = 1.0f, raio, sub[4];
  int i, junta = nx > 0 && ny > 0 && px && py && cx && cy && r.w > 0.0f && r.h > 0.0f && b3Ativo &&
                 blendLigado && !misturaEspecial && !gfx_modos_desligados && progM6(GFX_GRAD4) &&
                 subAtual[0] == 0.0f && subAtual[1] == 0.0f && subAtual[2] == 1.0f && subAtual[3] == 1.0f;
  if (junta && !progs[GFX_DEGRADE_PAR].prog) {
    if (!falhou) { falhou = !progMontarEm(&progs[GFX_DEGRADE_PAR], GFX_DEGRADE_PAR, 1); progAtual = -1; }
    junta = !falhou;
  }
  if (nx > 4) nx = 4;
  if (ny > 4) ny = 4;
  if (junta) {
    for (i = 0; i < 4; i++) {
      corRgba(cx[i < nx ? i : nx - 1], gfxG4c[i]); gfxG4p[i] = i < nx ? px[i] : 1.0f + (float)i;
      corRgba(cy[i < ny ? i : ny - 1], gfxG4d[i]); gfxG4q[i] = i < ny ? py[i] : 1.0f + (float)i;
    }
    junta = degradeIntervaloAtivo(nx, px, gfxG4c, r.w, &x0, &x1) &&
            degradeIntervaloAtivo(ny, py, gfxG4d, r.h, &y0, &y1);
  }
  if (!junta) {
    gfx_degrade(r, raioPx, 1, nx, px, cx);
    gfx_degrade(r, raioPx, 0, ny, py, cy);
    return;
  }
  raio = raioPx > 0.0f ? fminf(raioPx / r.h, 0.5f) : 0.0f;
  if (ambPendente) gfx_ambiente_descarregar();   // antes do uSub, como em gfx_degrade
  if (progs[GFX_DEGRADE_PAR].sub < 0) y0 = 0.0f, y1 = 1.0f;
  memcpy(sub, subAtual, sizeof sub);
  subAtual[1] = y0; subAtual[3] = y1;
  gfx_rect(r, 0, GFX_DEGRADE_PAR, 0.0f, 0.0f, 0.0f, raio, 1.0f, 1.0f, 1.0f, 1.0f);
  // Fora da faixa do vertical so ha o lateral.
  subAtual[0] = x0; subAtual[2] = x1;
  if (y0 > 0.0f) {
    subAtual[1] = 0.0f; subAtual[3] = y0;
    gfx_rect(r, 0, GFX_GRAD4, 0.0f, 1.0f, 0.0f, raio, 1.0f, 1.0f, 1.0f, 1.0f);
  }
  if (y1 < 1.0f) {
    subAtual[1] = y1; subAtual[3] = 1.0f;
    gfx_rect(r, 0, GFX_GRAD4, 0.0f, 1.0f, 0.0f, raio, 1.0f, 1.0f, 1.0f, 1.0f);
  }
  memcpy(subAtual, sub, sizeof sub);
}

// OS VEUS DE LEITURA DA PAUSA NUMA PASSADA: o veu de tela com a rampa da base e as
// duas manchas elipticas. Eram tres GFX_GRAD4 com mistura, dois deles com raiz por
// ponto, e a pausa PARADA ficava em 39 fps na TCL (Mali-G52, 23/12: 2,07 telas de
// GFX_GRAD4, 25,6 ms). As manchas nao mudam de lugar: vao em forca cheia numa
// textura pequena e a forca de cada uma entra no desenho.
#define LEIT_W 320
#define LEIT_H 180
static int leituraMontar(void) {
  if (progs[GFX_VEU_LEITURA].prog && leitura.leve == efeitosLeves) return 1;
  if (leitura.falhou) return 0;
  if (progs[GFX_VEU_LEITURA].prog) glDeleteProgram(progs[GFX_VEU_LEITURA].prog);
  progs[GFX_VEU_LEITURA].prog = 0;
  leitura.leve = efeitosLeves;
  leitura.falhou = !progMontarDef(&progs[GFX_VEU_LEITURA], GFX_VEU_LEITURA, 0, efeitosLeves
      ? "#define NV_RUIDO_FIXO nv_ruido_leve()\n" : "#define NV_RUIDO_FIXO nv_ruido_bayer()\n");
  progAtual = -1;
  return !leitura.falhou;
}
static GLuint leituraTextura(float tw, float th, const GfxVeuElipse el[2], const unsigned cor[3]) {
  float k[17], a0 = (float)(cor[0] & 255u) / 255.0f, a1 = (float)(cor[1] & 255u) / 255.0f;
  unsigned char *px;
  GLint alin = 4;
  int m = 0;
  for (int i = 0; i < 2; i++) {
    k[m++] = el[i].r.x; k[m++] = el[i].r.y; k[m++] = el[i].r.w; k[m++] = el[i].r.h;
    for (int j = 0; j < 3; j++) k[m++] = el[i].pos[j];
  }
  k[m++] = tw; k[m++] = th; k[m++] = a0 + 2.0f * a1;
  if (leitura.tex && !memcmp(k, leitura.chave, sizeof k)) return leitura.tex;
  px = calloc(LEIT_W * LEIT_H, 4);
  if (!px) return 0;
  for (int i = 0; i < 2; i++) {
    const float *p = el[i].pos;
    for (int y = 0; y < LEIT_H; y++) {
      float dy = ((((float)y + 0.5f) / LEIT_H * th - el[i].r.y) / el[i].r.h - 0.5f) * 2.0f;
      if (dy * dy >= 1.0f) continue;
      for (int x = 0; x < LEIT_W; x++) {
        float dx = ((((float)x + 0.5f) / LEIT_W * tw - el[i].r.x) / el[i].r.w - 0.5f) * 2.0f;
        float d2 = dx * dx + dy * dy, t, a, w;   // w = quanto da tinta das pontas (a do meio e preta)
        if (d2 >= p[2] * p[2]) continue;
        t = sqrtf(d2);
        if (t <= p[0]) a = a0, w = 1.0f;
        else if (t <= p[1]) { w = 1.0f - (t - p[0]) / (p[1] - p[0]); a = a1 + (a0 - a1) * w; }
        else { w = (t - p[1]) / (p[2] - p[1]); a = a1 * (1.0f - w); }
        px[(y * LEIT_W + x) * 4 + i] = (unsigned char)(a * 255.0f + 0.5f);
        px[(y * LEIT_W + x) * 4 + 2 + i] = (unsigned char)(a * w * 255.0f + 0.5f);
      }
    }
  }
  glActiveTexture(GL_TEXTURE0);
  if (leitura.tex) gfx_tex_rgba_destruir(leitura.tex);
  glGetIntegerv(GL_UNPACK_ALIGNMENT, &alin);
  leitura.tex = gfx_tex_rgba_criar(LEIT_W, LEIT_H, px);
  glPixelStorei(GL_UNPACK_ALIGNMENT, alin);
  free(px);
  if (leitura.tex) memcpy(leitura.chave, k, sizeof k);
  return leitura.tex;
}
int gfx_veu_leitura(float w, float h, const float pos[3], const unsigned cor[3], const GfxVeuElipse el[2],
                    const unsigned corEl[3], const float forca[2]) {   // w x h: a tela na escala de quem chama
  const float g = gfx_opacidade_grupo;
  float a[3];
  GLuint tex;
  if (!blendLigado || misturaEspecial || gfx_modos_desligados || b3Ativo <= 0 || ((gfx_var_desligadas >> PV_GRAD) & 1u) ||
      subAtual[0] != 0.0f || subAtual[1] != 0.0f || subAtual[2] != 1.0f || subAtual[3] != 1.0f) return 0;
  for (int i = 0; i < 3; i++) { a[i] = (float)(cor[i] & 255u) / 255.0f; if (cor[i] >> 8) return 0; }
  for (int i = 0; i < 2; i++)
    if (!(pos[i + 1] - pos[i] >= 0.0001f) || !(el[i].pos[0] < el[i].pos[1] && el[i].pos[1] < el[i].pos[2]) ||
        el[i].pos[2] > 1.0f || el[i].r.w <= 0.0f || el[i].r.h <= 0.0f) return 0;
  if ((corEl[0] ^ corEl[2]) >> 8 || corEl[1] >> 8 || (corEl[2] & 255u)) return 0;
  // O link nunca cai na entrada ou na saida: se nao foi feito antes (gfx_aquecer), espera a pausa parar.
  if ((!progs[GFX_VEU_LEITURA].prog || leitura.leve != efeitosLeves) && (forca[0] < 0.98f || !leituraMontar())) return 0;
  tex = leituraTextura(w, h, el, corEl);
  if (!tex) return 0;
  if (dinPendente) dinDescarregar();   // antes de trocar a mistura
  if (ambPendente) gfx_ambiente_descarregar();
  memset(gfxG4c, 0, sizeof gfxG4c);
  for (int i = 0; i < 2; i++) {
    gfxG4p[i] = pos[i]; gfxG4p[2 + i] = 1.0f / (pos[i + 1] - pos[i]);
    gfxG4c[0][1 + i] = (a[i + 1] - a[i]) * g;
    gfxG4c[1][i] = forca[i] * g;
  }
  gfxG4c[0][0] = 1.0f - a[0] * g;
  corRgba(corEl[0], gfxG4c[2]);
  misturaEspecial = 1;
  glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  gfx_rect((GfxRect){ 0, 0, w, h }, tex, GFX_VEU_LEITURA, 0, 0, 0, 0, 1, 1, 1, 1);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  misturaEspecial = 0;
  return 1;
}

// OS VEUS E A LUZ DA HOME NUMA PASSADA: lateral e vertical na tinta `base` e a luz
// radial (luz no centro, sombra em `meio`, some na borda). Eram um GFX_DEGRADE_PAR e um
// radial, os dois com mistura e contas por ponto sobre a arte de tela cheia: a Home
// PARADA na LG C9 (Mali-G71 de 2 nucleos) ficava em 22 fps (24/12/2026).
#define LUZ_TW 320
#define LUZ_TH 180
static float luzRampa(const float *p, const float *a, float t) {   // 4 paradas crescentes
  if (t <= p[0]) return a[0];
  for (int i = 0; i < 3; i++)
    if (t <= p[i + 1]) return a[i] + (a[i + 1] - a[i]) * (t - p[i]) / fmaxf(p[i + 1] - p[i], 0.0001f);
  return a[3];
}
static int veuLuzPronta(const GfxVeuLuz *d, const float base[3], const float luz[3], const float sombra[3], float a) {
  if (!(d->meio > 0.0f && d->meio < 1.0f) || d->rx <= 0.0f || d->ry <= 0.0f || d->aMeio <= 0.0f || d->aCentro > d->aMeio) return 0;
  if (!veuLuz.tex || memcmp(&veuLuz.forma, d, sizeof *d)) {
    unsigned char *px = malloc(LUZ_TW * LUZ_TH * 4);
    GLint alin = 4;
    if (!px) return 0;
    for (int y = 0; y < LUZ_TH; y++) {
      float v = ((float)y + 0.5f) / LUZ_TH, dy = (v - d->cy) / d->ry, av = luzRampa(d->py, d->ay, v);
      for (int x = 0; x < LUZ_TW; x++) {
        float u = ((float)x + 0.5f) / LUZ_TW, dx = (u - d->cx) / d->rx, t = sqrtf(dx * dx + dy * dy);
        float k = t / d->meio, q[4] = { luzRampa(d->px, d->ax, u), av, 0.0f, 0.0f };
        if (k < 1.0f) { q[2] = d->aCentro + (d->aMeio - d->aCentro) * k; q[3] = 1.0f - k; }
        else if (t < 1.0f) q[2] = d->aMeio * (1.0f - (t - d->meio) / (1.0f - d->meio));
        for (int i = 0; i < 4; i++) px[(y * LUZ_TW + x) * 4 + i] = (unsigned char)(q[i] * 255.0f + 0.5f);
      }
    }
    glActiveTexture(GL_TEXTURE0);
    if (veuLuz.tex) gfx_tex_rgba_destruir(veuLuz.tex);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alin);
    veuLuz.tex = gfx_tex_rgba_criar(LUZ_TW, LUZ_TH, px);
    glPixelStorei(GL_UNPACK_ALIGNMENT, alin);
    free(px);
    if (!veuLuz.tex) return 0;
    memcpy(&veuLuz.forma, d, sizeof *d);
  }
  memset(veuLuz.c, 0, sizeof veuLuz.c);
  for (int i = 0; i < 3; i++) {
    veuLuz.c[0][i] = base[i]; veuLuz.c[1][i] = luz[i] - base[i]; veuLuz.c[2][i] = sombra[i] - base[i];
  }
  veuLuz.p[0] = a; veuLuz.p[1] = 1.0f / d->aMeio; veuLuz.p[2] = veuLuz.p[3] = 0.0f;
  return 1;
}
static int veuLuzPode(void) {
  return blendLigado && !misturaEspecial && !gfx_modos_desligados && b3Ativo > 0 && !(gfx_var_desligadas & (1u << PV_RADIAL)) &&
         !gfx_hdr_output && gfx_hdr_ui == 1.0f &&
         subAtual[0] == 0.0f && subAtual[1] == 0.0f && subAtual[2] == 1.0f && subAtual[3] == 1.0f;
}
int gfx_veu_luz(GfxRect r, const GfxVeuLuz *d, const float base[3], const float luz[3], const float sombra[3], float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || !progs[GFX_VEU_LUZ].prog || !veuLuzPode() ||
      !veuLuzPronta(d, base, luz, sombra, a * gfx_opacidade_grupo)) return 0;
  if (dinPendente) dinDescarregar();   // antes de trocar a mistura
  if (ambPendente) gfx_ambiente_descarregar();
  memcpy(gfxG4c, veuLuz.c, sizeof gfxG4c); memcpy(gfxG4p, veuLuz.p, sizeof gfxG4p);
  misturaEspecial = 1;
  glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  gfx_rect(r, veuLuz.tex, GFX_VEU_LUZ, 0, 0, 0, 0, 1, 1, 1, 1);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  misturaEspecial = 0;
  return 1;
}
void gfx_veu_luz_juntar(const GfxVeuLuz *d, const float base[3], const float luz[3], const float sombra[3], float a) {
  veuLuz.pend = dinPendente && gfx_opacidade_grupo >= 0.999f && progs[GFX_LUZ_DIN_VEU].prog && veuLuzPode() &&
                veuLuzPronta(d, base, luz, sombra, a);
}
int gfx_veu_luz_juntou(void) {
  int foi = veuLuz.pend == 2;
  veuLuz.pend = 0;
  return foi;
}

// Os programas que so nascem no meio de um movimento (entrada do titulo, troca de
// secao, veu da Busca): um por chamada, com a tela parada, para o link nao cair no
// primeiro quadro da animacao.
void gfx_aquecer(void) {
  static const struct { unsigned char modo, bayer; } LISTA[] = {
    {GFX_LUZ_DIN_VEU, 0}, {GFX_VEU_LUZ, 1}, {GFX_ARTE_CB, 0}, {GFX_VEUS_CB, 1}, {GFX_GRAD4, 1}, {GFX_DEGRADE_PAR, 1}, {GFX_FUNDO_VEU, 0},
    {GFX_LUZ_DIN, 0}, {GFX_SOMBRA_CX, 0} };
  static unsigned i, ger;
  if (ger != gfxCtxGen) { ger = gfxCtxGen; i = 0; }
  // Com PV_FUNDO pronto a fusao volta ao GFX_LUZ_DIN: ele nasce antes, com a tela parada.
  // A copia da tela nasce com a tela parada: a fusao do fundo da Home e o primeiro modal a leem.
  if (vidQa && !vidGrab && !vidGrabFalhou && vidW == telaW && vidH == telaH) {
    glActiveTexture(GL_TEXTURE0); vidGrabLigar(); gfx_tex_esquecer(0); return;
  }
  if (luzDinAnalitica.prog && !progs[GFX_LUZ_DIN].prog && !luzDinFalhou) {
    luzDinFalhou = !progMontar(GFX_LUZ_DIN);
    progAtual = -1;
    return;
  }
  // Primeiro os enxutos: sao os que a tela parada ja esta desenhando.
  for (int v = 0; v < PV_N; v++)
    if (v != (efeitosLeves ? PV_GRAD : PV_GRAD_LEVE) && v != (efeitosLeves ? PV_RADIAL : PV_RADIAL_LEVE) &&
        v != (efeitosLeves ? PV_CANTO : PV_CANTO_LEVE) && !progsVar[v].prog && !varFalhou[v]) { varMontar(v); return; }
  while (i < sizeof LISTA / sizeof *LISTA && progs[LISTA[i].modo].prog) i++;
  if (i >= sizeof LISTA / sizeof *LISTA) {
    // As luzes do Sense: sem isto o link caia no quadro em que a aba abre
    // (233 ms na TCL, 24/12).
    if (!fluxoProg && !fluxoFalhou) { fluxoMontar(); return; }
    if (!smatProg && !smatFalhou) { smatMontar(); return; }
    if (!luzProg && !luzFalhou) { luzMontar(); return; }
    if (leitura.falhou || (progs[GFX_VEU_LEITURA].prog && leitura.leve == efeitosLeves)) {
      if (!luzDinAnalitica.prog && !luzDinAnaliticaFalhou && luzDinSeletiva()) luzDinMontarAnalitica();
      return;
    }
    leituraMontar();
    return;
  }
  progMontarEm(&progs[LISTA[i].modo], LISTA[i].modo, LISTA[i].bayer);
  progAtual = -1;
  i++;
}

// Fluxo 01 · luz ambiente (piloto B): degrade radial eliptico de ate 3
// paradas. Centro (cx,cy) e semi-eixos (rx,ry) em fracao do retangulo `r`
// (vUv, y para baixo). t = clamp(|(uv - c) / raio|, 0, 1). A geometria vai
// em uG4c3; a 4a parada nao existe (uG4p.w > 1).
typedef struct { float c[4], pos[3]; unsigned cor[3]; int n; } RadialTela;
static void pintarRadialTela(void *ctx) {
  const RadialTela *d = ctx;
  gfx_degrade_radial((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H },
                     d->c[0], d->c[1], d->c[2], d->c[3], d->n, d->pos, d->cor);
}
// O FUNDO OPACO DE TELA CHEIA e assado uma vez (o quadro pequeno do Frost) e
// lido como textura, sem mistura. Desenhado direto ele custava a tela inteira
// de GFX_GRAD4 COM mistura e ainda a luz de ambiente por baixo, que ele cobre:
// a Agenda parada ficava em 22-25 fps na TCL (23/12). 0 = desenhe direto.
static int radialDeTela(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor) {
  RadialTela d = { { cx, cy, rx, ry }, { 0 }, { 0 }, n };
  float k[20], c[4];
  int m = 0;
  GLuint t;
  // Em pixel real; 0,01 e a sobra da conta quando a camada tem fator.
  if (escAtiva != 1.0f) {
    r.x *= escAtiva; r.y *= escAtiva; r.w *= escAtiva; r.h *= escAtiva;
    if (fabsf(r.w - NV_TELA_W) < 0.01f) r.w = NV_TELA_W;
    if (fabsf(r.h - NV_TELA_H) < 0.01f) r.h = NV_TELA_H;
  }
  if (assandoAmb || snapAtivo || miniAtiva || recorteAtivo || giroOn || efeitosMinimos ||
      gfxTr.on || gfx_opacidade_grupo < 0.999f ||
      r.x > 0.0f || r.y > 0.0f || r.x + r.w < NV_TELA_W || r.y + r.h < NV_TELA_H ||
      r.w > NV_TELA_W || r.h > NV_TELA_H) return 0;
  k[m++] = cx; k[m++] = cy; k[m++] = rx; k[m++] = ry; k[m++] = (float)n;
  for (int i = 0; i < n; i++) {
    corRgba(cor[i], c);
    if (c[3] < 0.999f) return 0;
    d.pos[i] = pos[i]; d.cor[i] = cor[i];
    k[m++] = pos[i]; k[m++] = c[0]; k[m++] = c[1]; k[m++] = c[2];
  }
  t = gfx_luz_canal(CAN_RADIAL, k, m, pintarRadialTela, &d);
  if (!t) return 0;
  if (!gfx_luz_canal_adiar(t, 1)) gfx_luz_canal_desenhar(t, 1.0f, NULL, 1);
  return 1;
}

void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor) {
  if (n < 1 || !pos || !cor || r.w <= 0.0f || r.h <= 0.0f || rx <= 0.0f || ry <= 0.0f ||
      !progM6(GFX_GRAD4)) return;
  if (n > 3) n = 3;
  if (radialDeTela(r, cx, cy, rx, ry, n, pos, cor)) return;
  for (int i = 0; i < 3; i++) {
    corRgba(cor[i < n ? i : n - 1], gfxG4c[i]);
    gfxG4p[i] = i < n ? pos[i] : 1.0f + (float)i;
  }
  gfxG4p[3] = 4.0f;
  gfxG4c[3][0] = cx; gfxG4c[3][1] = cy; gfxG4c[3][2] = rx; gfxG4c[3][3] = ry;
  gfx_rect(r, 0, GFX_GRAD4, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
}

void gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur,
                      unsigned cor) {
  float sig = blur * 0.5f, c[4];
  if (sig < 0.5f || card.w <= 0.0f || card.h <= 0.0f || !progM6(GFX_SOMBRA_CX)) return;
  GfxRect box = { card.x + dx, card.y + dy, card.w, card.h };
  GfxRect q = { box.x - 3.0f * sig, box.y - 3.0f * sig, box.w + 6.0f * sig, box.h + 6.0f * sig };
  gfxG4p[0] = (box.x - q.x) / q.w; gfxG4p[1] = (box.y - q.y) / q.h;
  gfxG4p[2] = box.w / q.w;         gfxG4p[3] = box.h / q.h;
  gfxG4c[0][0] = sig / q.h; gfxG4c[0][1] = raioPx > sig * 0.9f ? fminf(raioPx, fminf(box.w, box.h) * 0.5f) / q.h : 0.0f;   // canto menor some no desfoque
  gfxG4c[0][2] = gfxG4c[0][3] = 0.0f;
  corRgba(cor, c);
  gfx_rect(q, 0, GFX_SOMBRA_CX, 0.0f, 0.0f, 0.0f, 0.0f, c[0], c[1], c[2], c[3]);
}

static float clamp01Gfx(float val) {
  return val < 0.0f ? 0.0f : (val > 1.0f ? 1.0f : val);
}

static void sombraCaixaSob(GfxRect card, float raioPx, float dx, float dy, float blur,
                           unsigned cor, float alfaCartao, int manterCurva) {
  float sig = blur * 0.5f, corF[4];
  if (sig < 0.5f || card.w <= 0.0f || card.h <= 0.0f || !progM6(GFX_SOMBRA_CX)) return;
  if (efeitosMinimos || (gfx_modos_desligados && ((gfx_modos_desligados >> (unsigned)GFX_SOMBRA_CX) & 1ull)))
    return;
  if (!a5_opt_ativo() || alfaCartao * gfx_opacidade_grupo < 0.999f || giroOn ||
      progs[GFX_SOMBRA_CX].sub < 0 ||
      subAtual[0] != 0.0f || subAtual[1] != 0.0f || subAtual[2] != 1.0f || subAtual[3] != 1.0f) {
    gfx_sombra_caixa(card, raioPx, dx, dy, blur, cor);
    return;
  }
  float escTela = escAtiva * (gfxTr.on ? gfxTr.s : 1.0f);
  float pxPorX = escTela * (miniAtiva ? miniEsc : (float)telaW / NV_TELA_W);
  float pxPorY = escTela * (miniAtiva ? miniEsc : (float)telaH / NV_TELA_H);
  float pxMin = fminf(pxPorX, pxPorY);
  float pad = fmaxf(2.0f, 2.0f / fmaxf(pxMin, 0.25f));
  float raioEf = raioPx > 0.0f ? fminf(raioPx, card.h * 0.5f) : 0.0f;
  float margemCanto = raioEf + pad;
  int temH = card.w > 2.0f * margemCanto && card.h > 2.0f * pad;
  int temV = card.w > 2.0f * pad && card.h > 2.0f * margemCanto;
  if (!temH && !temV) {
    gfx_sombra_caixa(card, raioPx, dx, dy, blur, cor);
    return;
  }
  GfxRect box = { card.x + dx, card.y + dy, card.w, card.h };
  GfxRect quad = { box.x - 3.0f * sig, box.y - 3.0f * sig, box.w + 6.0f * sig, box.h + 6.0f * sig };
  float quadPxW = quad.w * pxPorX;
  float quadPxH = quad.h * pxPorY;
  if (quadPxW < 4.0f || quadPxH < 4.0f) {
    gfx_sombra_caixa(card, raioPx, dx, dy, blur, cor);
    return;
  }
  float ux0 = clamp01Gfx(ceilf((card.x + pad - quad.x) * pxPorX) / quadPxW);
  float ux1 = clamp01Gfx(ceilf((card.x + margemCanto - quad.x) * pxPorX) / quadPxW);
  float ux2 = clamp01Gfx(floorf((card.x + card.w - margemCanto - quad.x) * pxPorX) / quadPxW);
  float ux3 = clamp01Gfx(floorf((card.x + card.w - pad - quad.x) * pxPorX) / quadPxW);
  float uy0 = clamp01Gfx(ceilf((card.y + pad - quad.y) * pxPorY) / quadPxH);
  float uy1 = clamp01Gfx(ceilf((card.y + margemCanto - quad.y) * pxPorY) / quadPxH);
  float uy2 = clamp01Gfx(floorf((card.y + card.h - margemCanto - quad.y) * pxPorY) / quadPxH);
  float uy3 = clamp01Gfx(floorf((card.y + card.h - pad - quad.y) * pxPorY) / quadPxH);
  int pulaH = temH && ux2 > ux1 && uy3 > uy0;
  int pulaV = temV && ux3 > ux0 && uy2 > uy1;
  if (!pulaH && !pulaV) {
    gfx_sombra_caixa(card, raioPx, dx, dy, blur, cor);
    return;
  }
  if (!pulaV) { uy1 = uy0; uy2 = uy0; }
  if (!pulaH) { uy0 = uy1; uy3 = uy2; }
  gfx_ambiente_descarregar();
  gfxG4p[0] = (box.x - quad.x) / quad.w; gfxG4p[1] = (box.y - quad.y) / quad.h;
  gfxG4p[2] = box.w / quad.w;            gfxG4p[3] = box.h / quad.h;
  gfxG4c[0][0] = sig / quad.h;
  gfxG4c[0][1] = manterCurva && raioPx > sig * 0.9f ? fminf(raioEf, card.w * 0.5f) / quad.h : 0.0f;
  gfxG4c[0][2] = gfxG4c[0][3] = 0.0f;
  corRgba(cor, corF);
  {
    const float faixas[8][4] = {
      { 0.0f, 0.0f, 1.0f, uy0  },
      { 0.0f, uy0,  ux1,  uy1  },
      { ux2,  uy0,  1.0f, uy1  },
      { 0.0f, uy1,  ux0,  uy2  },
      { ux3,  uy1,  1.0f, uy2  },
      { 0.0f, uy2,  ux1,  uy3  },
      { ux2,  uy2,  1.0f, uy3  },
      { 0.0f, uy3,  1.0f, 1.0f },
    };
    int idx;
    for (idx = 0; idx < 8; idx++) {
      if (faixas[idx][2] <= faixas[idx][0] || faixas[idx][3] <= faixas[idx][1]) continue;
      memcpy(subAtual, faixas[idx], sizeof subAtual);
      gfx_rect(quad, 0, GFX_SOMBRA_CX, 0.0f, 0.0f, 0.0f, 0.0f, corF[0], corF[1], corF[2], corF[3]);
    }
    subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f;
  }
}

void gfx_sombra_caixa_sob(GfxRect card, float raioPx, float dx, float dy, float blur,
                          unsigned cor, float alfaCartao) {
  sombraCaixaSob(card, raioPx, dx, dy, blur, cor, alfaCartao, 0);
}

void gfx_sombra_sob_arte(GfxRect card, float raioPx, float dx, float dy, float blur,
                         unsigned cor, float alfaArte) {
  // Na cascata a sombra e a arte podem receber deslocamentos diferentes.
  if (alfaArte < 1.0f || gfx_opacidade_grupo != 1.0f || gfxTr.on || miniAtiva ||
      gfx_modos_desligados || !progM6(GFX_ARTE_M6)) {
    gfx_sombra_caixa(card, raioPx, dx, dy, blur, cor);
    return;
  }
  sombraCaixaSob(card, raioPx, dx, dy, blur, cor, alfaArte, 1);
}

// O alvo do brilho: um par pequeno (lado maior 128 px) para o gaussiano em
// ping-pong, do tamanho do quad desenhado (a caixa + 3 sigma de cada lado),
// em RGBA: a elipse recortada tem alfa, e ele borra junto com a cor. Duas
// vagas: o brilho que sai do cartao antigo e o que entra no novo convivem
// durante a mola do foco (efeitos-fundo.md §6). Cada vaga so e refeita
// quando a arte, a caixa ou o desfoque dela mudam; parado, o quadro so
// desenha os quads.
#define NV_BRILHO_LADO 128
#define NV_BRILHO_N 4
#define NV_BRILHO_N_BASE 2
#define NV_BRILHO_KAWASE_GANHO 0.8691f
typedef struct {
  GLuint fbo[3], tex[3];
  int w, h, w1, h1, w2, h2, ok, modoB1, alocadoB1, flipY;
  GLuint src, outTex;
  float chave[4];
  unsigned uso;
} Brilho;
static Brilho bri[NV_BRILHO_N];
static unsigned briUso;
int gfx_brilho_geracoes, gfx_brilho_fbo_trocas;

static int briOptTokenOff(const char *s) {
  if (!s) return 0;
  while (*s) {
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r' || *s == ',' || *s == ';' || *s == ':') s++;
    if (!*s) break;
    const char *ini = s;
    while (*s && *s != ' ' && *s != '\t' && *s != '\n' && *s != '\r' && *s != ',' && *s != ';' && *s != ':') s++;
    size_t len = (size_t)(s - ini);
    if ((len == 2 && (ini[0] == 'b' || ini[0] == 'B') && ini[1] == '1') ||
        (len == 3 && (ini[0] == 'a' || ini[0] == 'A') && (ini[1] == 'l' || ini[1] == 'L') &&
         (ini[2] == 'l' || ini[2] == 'L')))
      return 1;
  }
  return 0;
}

static int briOptB1Ativo(void) {
  if (briOptTokenOff(getenv("NUVIO_OPT_OFF"))) return 0;
  FILE *arq = nv_opt_arquivo();
  if (arq) {
    char buf[256];
    size_t lido = fread(buf, 1, sizeof buf - 1, arq);
    fclose(arq);
    buf[lido] = '\0';
    if (briOptTokenOff(buf)) return 0;
  }
  return 1;
}

static int briChaveCompativel(const float c[4], float texAsp, float boxW, float boxH, float sig) {
  if (fabsf(c[0] - texAsp) > 0.02f) return 0;
  if (fabsf(c[3] - sig) > fmaxf(1.0f, 0.05f * sig)) return 0;
  if (c[1] <= 1.0f || c[2] <= 1.0f) return 0;
  float asp = boxW / boxH, aspCache = c[1] / c[2];
  if (fabsf(asp - aspCache) > 0.06f * fmaxf(asp, aspCache)) return 0;
  float escW = boxW / c[1], escH = boxH / c[2];
  return escW >= 0.72f && escW <= 1.40f && escH >= 0.72f && escH <= 1.40f;
}

static void briSoltar(Brilho *b) {
  for (int i = 0; i < 3; i++) {
    if (b->fbo[i]) glDeleteFramebuffers(1, &b->fbo[i]);
    if (b->tex[i]) { gfx_tex_esquecer(b->tex[i]); glDeleteTextures(1, &b->tex[i]); }
  }
  memset(b, 0, sizeof *b);
}

void gfx_brilho_encerrar(void) {
  for (int i = 0; i < NV_BRILHO_N; i++) briSoltar(&bri[i]);
}

static void briEsquecerFonte(GLuint tex) {
  for (int i = 0; i < NV_BRILHO_N; i++)
    if (bri[i].src == tex) { bri[i].ok = 0; bri[i].src = 0; }
}

static int briCriarNivel(GLuint *texOut, GLuint *fboOut, int w, int h) {
  glGenTextures(1, texOut);
  glBindTexture(GL_TEXTURE_2D, *texOut);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glGenFramebuffers(1, fboOut);
  glBindFramebuffer(GL_FRAMEBUFFER, *fboOut);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *texOut, 0);
  return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

static int briAlvo(Brilho *b, int w, int h, int b1) {
  if (b->tex[0] && w == b->w && h == b->h && b1 == b->alocadoB1) return 1;
  briSoltar(b);
  GLint ant = fboLigado();
  int w1 = b1 ? (w + 1) / 2 : w;
  int h1 = b1 ? (h + 1) / 2 : h;
  if (b1 && w1 < 8) w1 = 8;
  if (b1 && h1 < 8) h1 = 8;
  int w2 = (w1 + 1) / 2, h2 = (h1 + 1) / 2;
  if (w2 < 4) w2 = 4;
  if (h2 < 4) h2 = 4;
  int ok = briCriarNivel(&b->tex[0], &b->fbo[0], w, h) &&
           briCriarNivel(&b->tex[1], &b->fbo[1], w1, h1) &&
           (!b1 || briCriarNivel(&b->tex[2], &b->fbo[2], w2, h2));
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  gfx_tex_esquecer(0);   // os binds acima foram por fora do gfx_rect
  if (!ok) { briSoltar(b); return 0; }
  b->w = w; b->h = h;
  b->w1 = w1; b->h1 = h1;
  b->w2 = b1 ? w2 : 0; b->h2 = b1 ? h2 : 0;
  b->alocadoB1 = b1;
  return 1;
}

int gfx_brilho_gerar(GLuint tex, float texAsp, float boxW, float boxH, float blur) {
  if (ajustes_player_foco) return 0;   // sem brilho colorido no foco: tamanho e sombra bastam
  if (!tex || boxW <= 1.0f || boxH <= 1.0f || !progM6(GFX_BRILHO)) return 0;
  // Com efeitos minimos (ou o modo desligado) o gfx_rect engole as passadas:
  // a vaga ficaria marcada pronta com o conteudo de antes.
  if (efeitosMinimos || ((gfx_modos_desligados >> (unsigned)GFX_BRILHO) & 1ull)) return 0;
  int optB1 = briOptB1Ativo();
  int nVagas = optB1 ? NV_BRILHO_N : NV_BRILHO_N_BASE;
  float sig = blur * 0.5f, qW = boxW + 6.0f * sig, qH = boxH + 6.0f * sig;
  int w, h;
  if (qW >= qH) { w = NV_BRILHO_LADO; h = (int)(NV_BRILHO_LADO * qH / qW + 0.5f); }
  else          { h = NV_BRILHO_LADO; w = (int)(NV_BRILHO_LADO * qW / qH + 0.5f); }
  if (w < 8) w = 8;
  if (h < 8) h = 8;
  float chave[4] = { texAsp, boxW, boxH, sig };
  for (int i = 0; i < nVagas; i++) {
    if (!bri[i].ok || bri[i].src != tex || bri[i].modoB1 != optB1) continue;
    int bate = optB1 ? briChaveCompativel(bri[i].chave, texAsp, boxW, boxH, sig)
                     : !memcmp(chave, bri[i].chave, sizeof chave);
    if (bate) {
      bri[i].uso = ++briUso;
      return i + 1;
    }
  }
  int k = 0;
  for (int i = 1; i < nVagas; i++) if (bri[i].uso < bri[k].uso) k = i;
  Brilho *b = &bri[k];
  b->ok = 0; b->src = 0; b->outTex = 0;
  if (!briAlvo(b, w, h, optB1)) return 0;
  GfxRect cheio = { 0, 0, NV_TELA_W, NV_TELA_H };
  float A = boxW / boxH, T = texAsp > 0.0f ? texAsp : A, jan[4];
  // Cover: a janela da arte com o aspecto da caixa, centrada.
  if (T > A) { jan[2] = A / T; jan[3] = 1.0f; jan[0] = (1.0f - jan[2]) * 0.5f; jan[1] = 0.0f; }
  else       { jan[2] = 1.0f; jan[3] = T / A; jan[0] = 0.0f; jan[1] = (1.0f - jan[3]) * 0.5f; }
  gfx_ambiente_descarregar();
  ESC_REAL_INI();
  GFX_OUTRO_INI();
  ARTE_FORA_INI();
  GLint fboAnt = fboLigado(), vpAnt[4];
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1.0f;
  glGetIntegerv(GL_VIEWPORT, vpAnt);
  int telaWAnt = telaW, telaHAnt = telaH;
  telaW = w; telaH = h;   // o preenchimento conta pelo alvo de 256 px, nao pela tela
  gfxBlend(0);
  glViewport(0, 0, w, h);
  glBindFramebuffer(GL_FRAMEBUFFER, b->fbo[0]);
  gpun_descartar_cor(0);
  gfx_tex_aspect_atual = 0.0f;
  gfxG4p[0] = 3.0f * sig / qW; gfxG4p[1] = 3.0f * sig / qH;
  gfxG4p[2] = boxW / qW;       gfxG4p[3] = boxH / qH;
  memcpy(gfxG4c[0], jan, sizeof jan);
  gfx_rect(cheio, tex, GFX_BRILHO, 0, 1.0f, 0.0f, 0.0f, 1, 1, 1, 1.0f);
  float sigT = sig * (float)w / qW;
  if (optB1) {
    // Dual Kawase em piramide (4 passadas: preparo 1x -> down 1/2 -> down 1/4 -> up 1/2).
    float passoK = sqrtf(fmaxf(0.0f, sigT * sigT - 4.0f)) / 3.4f;
    glViewport(0, 0, b->w1, b->h1);
    glBindFramebuffer(GL_FRAMEBUFFER, b->fbo[1]);
    gpun_descartar_cor(0);
    gfxG4p[0] = passoK / (float)w; gfxG4p[1] = passoK / (float)h;
    gfxG4p[2] = 0.0f; gfxG4p[3] = 0.0f;
    gfx_rect(cheio, b->tex[0], GFX_BRILHO, 0, 3.0f, 0.0f, 0.0f, 1, 1, 1, 1.0f);
    glViewport(0, 0, b->w2, b->h2);
    glBindFramebuffer(GL_FRAMEBUFFER, b->fbo[2]);
    gpun_descartar_cor(0);
    gfxG4p[0] = passoK / (float)b->w1; gfxG4p[1] = passoK / (float)b->h1;
    gfx_rect(cheio, b->tex[1], GFX_BRILHO, 0, 3.0f, 0.0f, 0.0f, 1, 1, 1, 1.0f);
    glViewport(0, 0, b->w1, b->h1);
    glBindFramebuffer(GL_FRAMEBUFFER, b->fbo[1]);
    gpun_descartar_cor(0);
    gfxG4p[0] = passoK / (float)b->w1; gfxG4p[1] = passoK / (float)b->h1;
    gfxG4p[2] = NV_BRILHO_KAWASE_GANHO; gfxG4p[3] = 0.0f;
    gfx_rect(cheio, b->tex[2], GFX_BRILHO, 0, 4.0f, 0.0f, 0.0f, 1, 1, 1, 1.0f);
    b->outTex = b->tex[1];
    b->flipY = 0;
    gfx_brilho_geracoes++;
    gfx_brilho_fbo_trocas += 4;
  } else {
    // Tres pares do gaussiano de 9 amostras (sigma ~2,45 passos por passada):
    // sigma total = 2,45 * passo * raiz 3. Tres passadas finas no lugar de uma
    // larga: passo menor, sem as listras de amostra esparsa.
    float passo = sigT / (2.45f * 1.7320508f);
    for (int i = 0; i < 3; i++) {
      glBindFramebuffer(GL_FRAMEBUFFER, b->fbo[1]);
      gpun_descartar_cor(0);
      gfxG4p[0] = passo / (float)w; gfxG4p[1] = 0.0f;
      gfx_rect(cheio, b->tex[0], GFX_BRILHO, 0, 2.0f, 0.0f, 0.0f, 1, 1, 1, 1.0f);
      glBindFramebuffer(GL_FRAMEBUFFER, b->fbo[0]);
      gpun_descartar_cor(0);
      gfxG4p[0] = 0.0f; gfxG4p[1] = passo / (float)h;
      gfx_rect(cheio, b->tex[1], GFX_BRILHO, 0, 2.0f, 0.0f, 0.0f, 1, 1, 1, 1.0f);
    }
    b->outTex = b->tex[0];
    b->flipY = 1;
    gfx_brilho_geracoes++;
    gfx_brilho_fbo_trocas += 7;
  }
  telaW = telaWAnt; telaH = telaHAnt;
  gfxBlend(1);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
  glViewport(vpAnt[0], vpAnt[1], vpAnt[2], vpAnt[3]);
  gfx_opacidade_grupo = og;
  ARTE_FORA_FIM();
  GFX_OUTRO_FIM();
  ESC_REAL_FIM();
  memcpy(b->chave, chave, sizeof chave);
  b->src = tex; b->modoB1 = optB1; b->ok = 1; b->uso = ++briUso;
  return k + 1;
}

void gfx_brilho_desenhar(int id, GfxRect box, float blur, float a) {
  gfx_brilho_desenhar_fora(id, box, blur, a, (GfxRect){ 0, 0, 0, 0 });
}
void gfx_brilho_desenhar_fora(int id, GfxRect box, float blur, float a, GfxRect furo) {
  float sig = blur * 0.5f;
  if (id < 1 || id > NV_BRILHO_N) return;
  const Brilho *b = &bri[id - 1];
  if (!b->ok || !b->outTex || box.w <= 0.0f || box.h <= 0.0f || a <= 0.0f) return;
  GfxRect q = { box.x - 3.0f * sig, box.y - 3.0f * sig, box.w + 6.0f * sig, box.h + 6.0f * sig };
  gfx_tex_aspect_atual = 0.0f;
  float x0 = clamp01Gfx((furo.x - q.x) / q.w), x1 = clamp01Gfx((furo.x + furo.w - q.x) / q.w);
  float y0 = clamp01Gfx((furo.y - q.y) / q.h), y1 = clamp01Gfx((furo.y + furo.h - q.y) / q.h);
  if (furo.w <= 0.0f || furo.h <= 0.0f || x1 <= x0 || y1 <= y0 || giroOn || progs[GFX_BRILHO].sub < 0 ||
      subAtual[0] != 0.0f || subAtual[1] != 0.0f || subAtual[2] != 1.0f || subAtual[3] != 1.0f) {
    gfx_rect(q, b->outTex, GFX_BRILHO, 0, 0.0f, b->flipY ? 1.0f : 0.0f, 0.0f, 1, 1, 1, a);
    return;
  }
  gfx_ambiente_descarregar();
  const float faixas[4][4] = { { 0, 0, 1, y0 }, { 0, y0, x0, y1 }, { x1, y0, 1, y1 }, { 0, y1, 1, 1 } };
  for (int i = 0; i < 4; i++) {
    if (faixas[i][2] <= faixas[i][0] || faixas[i][3] <= faixas[i][1]) continue;
    memcpy(subAtual, faixas[i], sizeof subAtual);
    gfx_rect(q, b->outTex, GFX_BRILHO, 0, 0.0f, b->flipY ? 1.0f : 0.0f, 0.0f, 1, 1, 1, a);
  }
  subAtual[0] = subAtual[1] = 0.0f; subAtual[2] = subAtual[3] = 1.0f;
}

// --- ESTUDO HOME CRISTAL ------------------------------------------------------
int gfx_home_estilo = 1;
// Com a fileira ainda entrando (grupo 0) o gfx_rect nao desenha nada, e a copia
// ficava guardada PRETA. Ela e feita sempre com o grupo cheio.
static GLuint cristalDesf(GLuint tex) {
  float g = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1.0f;
  GLuint t = gfx_desfocado(tex, "cristal");
  gfx_opacidade_grupo = g;
  return t;
}
void gfx_cristal(GfxRect r, GLuint tex, float asp, float raio, float f, float base,
                 float lado, float ancY, float varre, float a) {
  if (!tex || r.w <= 0.0f || r.h <= 0.0f || a * gfx_opacidade_grupo <= 0.002f) return;
  f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  if (f <= 0.004f) {
    float ra = asp > 0.01f ? r.w / r.h / asp : 1.0f;
    GLuint b = base > 0.0f || lado > 0.0f ? cristalDesf(tex) : 0;
    gfxG4c[0][0] = ra > 1.0f ? 1.0f : ra; gfxG4c[0][1] = ra > 1.0f ? 1.0f / ra : 1.0f;
    gfxG4c[0][2] = ra > 1.0f ? 0.0f : 0.5f - 0.5f * ra;
    gfxG4c[0][3] = ra > 1.0f ? (1.0f - 1.0f / ra) * ancY : 0.0f;
    gfxG4p[0] = base; gfxG4p[1] = b ? 1.0f : 0.0f; gfxG4p[2] = 1.0f / r.h; gfxG4p[3] = lado;
    camTexB = b ? b : tex; camAspB = 0.0f; camAlfaB = 1.0f;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(r, tex, GFX_CRISTAL_R, 0, 1.0f / fmaxf(0.05f, fminf(0.34f, 1.0f - base)),
             lado > 0.0f ? 1.0f / (lado * 0.55f) : 0.0f, raio, 1, 1, 1, a);
    return;
  }
  float menor = fminf(r.w, r.h), t = (float)(SDL_GetTicks() % 7000u) / 1500.0f;
  gfxG4c[0][0] = 0.0f;
  gfxG4c[0][1] = fminf(12.0f, menor * 0.06f) / r.h;
  gfxG4c[0][2] = ancY;
  gfxG4c[0][3] = 1.0f / r.h;
  gfxG4p[0] = t < 1.0f && !ajustes_animacoes_reduzidas() ? t * 1.9f - 0.7f : -9.0f;
  // O nome da textura basta como chave: gfx_tex_esquecer solta a copia dela.
  GLuint desfeita = base > 0.0f || lado > 0.0f || f > 0.004f ? cristalDesf(tex) : 0;
  gfxG4p[1] = desfeita ? 1.0f : 0.0f;
  camTexB = desfeita ? desfeita : tex; camAspB = 0.0f; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = asp;
  gfx_varre_atual = varre;
  gfx_rect(r, tex, GFX_CRISTAL, f, base, lado, raio, 1, 1, 1, a);
  gfx_varre_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}
void gfx_projecao(GfxRect r, GLuint tex, float a) {
  if (!tex || a <= 0.0f) return;
  camTexB = tex; camAspB = 0.0f; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, tex, GFX_SALA, 1.0f, 0, 0, 0.0f, 1, 1, 1, a);
}
// O ASSADO MORA ANTES DO CLEAR (gfx_ambiente_preparar), um quadro atrasado.
// Assar no meio do quadro obriga a GPU de ladrilhos a gravar e reler a tela. Tres
// alvos em rodizio: nunca escreve no que a tela ainda le.
#define SALA_ALVOS 3
static GfxMini salaAlvo[SALA_ALVOS];
static int salaAtual = -1, salaPede;
static float salaK[11], salaFeito[11];   // o ultimo e o pontilhado: assado com ele, muda com ele
static GLuint salaTex[2], salaTexFeito[2];
static void salaAssar(void) {
  if (!salaPede) return;
  salaPede = 0;
  int n = (salaAtual + 1) % SALA_ALVOS;
  GfxMini *m = &salaAlvo[n];
  if (!gfx_mini_alvo(m, 240, 135)) return;
  const GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float g = gfx_opacidade_grupo, aspAnt = gfx_tex_aspect_atual; GLfloat clear[4];
  glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
  gfx_opacidade_grupo = 1.0f;
  gfx_mini_comecar(m, 0, 0, 240.0f / NV_TELA_W);
  gfxG4c[0][0] = salaTex[1] ? salaK[7] : 0.0f; gfxG4c[0][1] = salaTex[0] ? salaK[6] : 0.0f;
  memcpy(gfxG4p, salaK, 4 * sizeof *salaK);
  camTexB = salaTex[0] ? salaTex[0] : salaTex[1]; camAspB = salaK[4]; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = salaK[5];
  gfxBlend(0);
  gfx_rect(tela, salaTex[1] ? salaTex[1] : salaTex[0], GFX_SALA, 0, salaK[8], salaK[9], 0.0f, 1, 1, 1, 1);
  gfxBlend(1);
  gfx_mini_terminar();
  gfx_opacidade_grupo = g; gfx_tex_aspect_atual = aspAnt;
  glClearColor(clear[0], clear[1], clear[2], clear[3]);
  memcpy(salaFeito, salaK, sizeof salaFeito); memcpy(salaTexFeito, salaTex, sizeof salaTexFeito);
  salaAtual = n;
}
static void salaEsquecer(GLuint tex) { if (tex == salaTex[0] || tex == salaTex[1]) salaPede = 0; }
void gfx_sala_fundo(const float topo[3], float queda, const GLuint tex[2], const float asp[2],
                    const float a[2], float cx, float cy) {
  const GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float k[11] = { topo[0], topo[1], topo[2], queda, asp[0], asp[1], a[0], a[1], cx, cy, ajustes_suavizar_degrades() };
  int mudou = salaAtual < 0 || tex[0] != salaTexFeito[0] || tex[1] != salaTexFeito[1];
  for (int i = 0; i < 11 && !mudou; i++) mudou = fabsf(k[i] - salaFeito[i]) > 0.002f;
  if (mudou) { memcpy(salaK, k, sizeof k); salaTex[0] = tex[0]; salaTex[1] = tex[1]; salaPede = 1; }
  if (salaAtual < 0 || !salaAlvo[salaAtual].tex) return;   // 1o quadro: fica o degrade que ja esta pendente
  dinPendente = dinAdiado = 0; ambPendente = 0; ambIntacta = 0;   // cobre a tela, opaco
  gfx_tex_aspect_atual = 0.0f;
  ESC_REAL_INI();
  gfx_rect(tela, salaAlvo[salaAtual].tex, GFX_FUNDO_FINO, 0, 0, 0, 0.0f, 0, 0, 0, 1.0f);
  ESC_REAL_FIM();
}

// --- VEUS DO DESTAQUE ASSADOS --------------------------------------------------
// MEDIDO na C9 (24/12/2026): a arte mais tres degrades de tela cheia misturados
// deixavam o destaque em 24-30 fps. Os degrades so mudam com a paleta da arte.
static GfxMini veuAlvo[SALA_ALVOS];
static int veuAtual = -1, veuPede;
static float veuK[10], veuFeito[10];   // o ultimo e o pontilhado, como na sala
static void veuAssar(void) {
  if (!veuPede) return;
  veuPede = 0;
  int n = (veuAtual + 1) % SALA_ALVOS;
  if (!gfx_mini_alvo(&veuAlvo[n], 480, 270)) return;
  GLfloat clear[4]; float g = gfx_opacidade_grupo;
  glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
  gfx_opacidade_grupo = 1.0f;
  gfx_mini_comecar(&veuAlvo[n], 0, 0, 480.0f / NV_TELA_W);
  memset(gfxG4c, 0, sizeof gfxG4c); memset(gfxG4p, 0, sizeof gfxG4p);
  for (int c = 0; c < 3; c++) memcpy(gfxG4c[c], veuK + c * 3, 3 * sizeof *veuK);
  gfxG4p[0] = 1.0f;
  gfxBlend(0);
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_VEU_ASSA, 0, 0, 0, 0.0f, 1, 1, 1, 1);
  gfxBlend(1);
  gfx_mini_terminar();
  gfx_opacidade_grupo = g;
  glClearColor(clear[0], clear[1], clear[2], clear[3]);
  memcpy(veuFeito, veuK, sizeof veuFeito);
  veuAtual = n;
}
int gfx_veu_assado(const float base[3], const float sombra[3], const float luz[3]) {
  float k[10]; int mudou = veuAtual < 0;
  static int ligado = -1;   // NUVIO_OPT_OFF=herolz: os degrades direto na tela
  if (ligado < 0) { const char *e = getenv("NUVIO_OPT_OFF"); ligado = !(e && gfxOptContem(e, "herolz")); }
  if (!ligado) return 0;
  memcpy(k, base, 3 * sizeof *k); memcpy(k + 3, sombra, 3 * sizeof *k); memcpy(k + 6, luz, 3 * sizeof *k);
  k[9] = ajustes_suavizar_degrades();
  for (int i = 0; i < 10 && !mudou; i++) mudou = fabsf(k[i] - veuFeito[i]) > 0.0015f;
  if (mudou) { memcpy(veuK, k, sizeof k); veuPede = 1; }
  return veuAtual >= 0 && veuAlvo[veuAtual].tex != 0;
}
// O VEU DA DINAMICA (veuhero.h) ASSADO. Contado na tela inteira ele custava ~16 ms por
// quadro na TCL G08 e prendia a Home em 36 fps. Aqui sai em 1/16 dos pontos, antes do
// clear, so quando a mola ou a temperatura mudam; a tela paga uma leitura.
static GfxMini veuDinAlvo[SALA_ALVOS];
static int veuDinAtual = -1, veuDinPede;
static float veuDinK[3], veuDinFeito[3];   // mola da fileira, quente, fria
// O contexto novo nao conhece os alvos do anterior.
static void veuDinEsquecer(void) {
  for (int i = 0; i < SALA_ALVOS; i++) gfx_mini_liberar(&veuDinAlvo[i]);
  veuDinAtual = -1; veuDinPede = 0;
}
static void veuDinAssar(void) {
  if (!veuDinPede) return;
  veuDinPede = 0;
  int n = (veuDinAtual + 1) % SALA_ALVOS;   // a GPU ainda pode estar lendo o anterior
  if (!gfx_mini_alvo(&veuDinAlvo[n], 480, 270)) return;
  GLfloat clear[4]; float g = gfx_opacidade_grupo;
  glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
  gfx_opacidade_grupo = 1.0f;
  gfx_mini_comecar(&veuDinAlvo[n], 0, 0, 480.0f / NV_TELA_W);
  gfxBlend(0);
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_VINHETA, 0, -4.0f, veuDinK[0], 0.0f,
           veuDinK[1], 0.0f, veuDinK[2], 1.0f);
  gfxBlend(1);
  gfx_mini_terminar();
  gfx_opacidade_grupo = g;
  glClearColor(clear[0], clear[1], clear[2], clear[3]);
  memcpy(veuDinFeito, veuDinK, sizeof veuDinFeito);
  veuDinAtual = n;
}
int gfx_veu_din(float k, float quente, float fria) {
  static int ligado = -1;   // NUVIO_OPT_OFF=herolz: o veu direto na tela
  if (ligado < 0) { const char *e = getenv("NUVIO_OPT_OFF"); ligado = !(e && gfxOptContem(e, "herolz")); }
  if (!ligado || miniAtiva) return 0;
  const float novo[3] = { k, quente, fria };
  float dif = 0.0f;
  for (int i = 0; i < 3; i++) dif = fmaxf(dif, fabsf(novo[i] - veuDinFeito[i]));
  if (veuDinAtual < 0 || memcmp(novo, veuDinFeito, sizeof novo)) { memcpy(veuDinK, novo, sizeof novo); veuDinPede = 1; }
  // Em movimento o assado esta a um quadro. Num salto (outra tela, outra arte), nao serve.
  return veuDinAtual >= 0 && veuDinAlvo[veuDinAtual].tex != 0 && dif <= 0.15f;
}
static int heroLuzCom(GfxRect r, GLuint tex, float asp, float sai, GLuint veu);
int gfx_hero_veu_din(GfxRect r, GLuint tex, float asp) {
  return veuDinAtual >= 0 && heroLuzCom(r, tex, asp, 0.0f, veuDinAlvo[veuDinAtual].tex);
}
static int heroLuzPronto(void) {
  static int falhou;
  if (progs[GFX_HERO_LUZ].prog) return 1;
  if (falhou || !progMontar(GFX_HERO_LUZ)) { falhou = 1; return 0; }
  progAtual = -1;
  return 1;
}
int gfx_veu_din_desenhar(GfxRect r, float a) {
  if (veuDinAtual < 0 || !heroLuzPronto()) return 0;
  camTexB = veuDinAlvo[veuDinAtual].tex; camAspB = 0.0f; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, camTexB, GFX_HERO_LUZ, 0, 1.0f, 0, 0.0f, 1, 1, 1, a);
  return 1;
}
int gfx_hero_luz(GfxRect r, GLuint tex, float asp, float sai) {
  return veuAtual >= 0 && heroLuzCom(r, tex, asp, sai, veuAlvo[veuAtual].tex);
}
static int heroLuzCom(GfxRect r, GLuint tex, float asp, float sai, GLuint veu) {
  if (!tex || !veu || gfx_opacidade_grupo < 0.999f || snapAtivo || miniAtiva || giroOn || !heroLuzPronto()) return 0;
  if (sai <= 0.0f && !recorteAtivo && r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H) {
    dinPendente = dinAdiado = 0; ambPendente = 0; ambIntacta = 0;   // cobre a tela, opaco
  }
  // Com o destaque parado ha ~1 s, monta os programas da troca e da colecao: montados
  // na hora, a primeira troca engasgava.
  { static int parado; parado = sai > 0.0f ? 0 : parado + 1;
    const int m = parado == 60 ? GFX_HERO_DUO : parado == 90 ? GFX_BANNER : -1;
    if (m >= 0 && !progs[m].prog) { (void)progMontar(m); progAtual = -1; } }
  camTexB = veu; camAspB = 0.0f; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = asp;
  gfx_rect(r, tex, GFX_HERO_LUZ, 0, 0, sai, 0.0f, 1, 1, 1, 1.0f);
  gfx_tex_aspect_atual = 0.0f;
  return 1;
}
int gfx_hero_duo(GfxRect r, GLuint tex, float asp, GLuint antes, float aspAntes, float mistura, float anda, float dir) {
  static int falhou;
  if (!tex || !antes || gfx_opacidade_grupo < 0.999f || snapAtivo || miniAtiva || giroOn) return 0;
  if (!progs[GFX_HERO_DUO].prog) {
    if (falhou || !progMontar(GFX_HERO_DUO)) { falhou = 1; return 0; }
    progAtual = -1;
  }
  if (!recorteAtivo && r.x <= 0.0f && r.y <= 0.0f && r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H) {
    dinPendente = dinAdiado = 0; ambPendente = 0; ambIntacta = 0;   // cobre a tela, opaco
  }
  camTexB = antes; camAspB = aspAntes; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = asp;
  gfx_rect(r, tex, GFX_HERO_DUO, mistura, anda, dir, 0.0f, 1, 1, 1, 1.0f);
  gfx_tex_aspect_atual = 0.0f;
  return 1;
}
int gfx_banner(GfxRect r, GLuint tex, GLuint desf, float asp, float a) {
  static int falhou;
  if (!tex || !desf || a <= 0.004f) return 0;
  if (!progs[GFX_BANNER].prog) {
    if (falhou || !progMontar(GFX_BANNER)) { falhou = 1; return 0; }
    progAtual = -1;
  }
  camTexB = desf; camAspB = 0.0f; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = asp;
  gfx_rect(r, tex, GFX_BANNER, 0, 0, 0, 0.0f, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0.0f;
  return 1;
}
void gfx_veu_assado_desenhar(GfxRect r, float a) {
  if (veuAtual < 0 || a <= 0.004f) return;
  camTexB = veuAlvo[veuAtual].tex; camAspB = 0.0f; camAlfaB = 1.0f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, camTexB, GFX_HERO_LUZ, 0, 1.0f, 0, 0.0f, 1, 1, 1, a);
}

void gfx_logo(GfxRect r, GLuint tex, float a) {
  if (!tex || r.w <= 0.0f || r.h <= 0.0f || a <= 0.0f || !progM6(GFX_ARTE_M6)) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, tex, GFX_ARTE_M6, 0.0f, 1.0f, 0.0f, 0.0f, 1, 1, 1, a);
}
void gfx_arte_cover_pb(GfxRect r, GLuint tex, float texAsp, float raioPx, int soTopo, float pb, float a) {
  if (!tex || r.w <= 0.0f || r.h <= 0.0f || a <= 0.0f || !progM6(GFX_ARTE_M6)) return;
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_tex_aspect_atual = texAsp;
  gfx_rect(r, tex, GFX_ARTE_M6, pb, 0.0f, soTopo ? 1.0f : 0.0f, raio, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0.0f;
}
void gfx_arte_cover(GfxRect r, GLuint tex, float texAsp, float raioPx, int soTopo, float a) {
  gfx_arte_cover_pb(r, tex, texAsp, raioPx, soTopo, 0.0f, a);
}

// A arte do cartao com o degrade vertical por cima (`y0` e `h` em px a partir do
// topo de `r`; paradas e cores como em gfx_degrade), numa passada so. Com a arte
// ainda entrando, ou sem o programa pronto, sai em duas, como antes.
// O CARTAO DO TITULO COM OS VEUS DA PRANCHA NUMA PASSADA. Separados eram a arte
// com mistura e duas rampas de tela quase cheia por cima, em cada quadro: a pagina
// do titulo em forma de cartao ficava em 19 fps na TCL (23/12). As paradas tem a
// mesma tinta; so o alfa muda. 0 = nao da para juntar, desenhe separado.
int gfx_janela_veus(GfxRect r, GLuint tex, float texAsp, float raioPx, float pg, float e, float a,
                    const float *px, const unsigned *cx, const float *py, const unsigned *cy) {
  float c[4], f[4], ra, sx, sy, ox, oy;
  if (!tex || r.w <= 0.0f || r.h <= 0.0f || !blendLigado || misturaEspecial || gfx_modos_desligados ||
      gfx_desliza_atual != 0.0f || !progsVar[PV_JANELA_VEUS].prog ||
      ((gfx_var_desligadas >> PV_JANELA_VEUS) & 1u)) return 0;
  for (int i = 0; i < 3; i++)
    if ((cx[i] ^ cx[0]) & ~255u || (cy[i] ^ cx[0]) & ~255u) return 0;
  for (int k = 0; k < 2; k++) {
    const float *p = k ? py : px;
    const unsigned *q = k ? cy : cx;
    for (int i = 0; i < 3; i++) f[i] = (float)(q[i] & 255u) / 255.0f;
    gfxG4c[2 * k][0] = p[0]; gfxG4c[2 * k][1] = 1.0f / fmaxf(p[1] - p[0], 0.0001f);
    gfxG4c[2 * k][2] = p[1]; gfxG4c[2 * k][3] = 1.0f / fmaxf(p[2] - p[1], 0.0001f);
    gfxG4c[2 * k + 1][0] = f[0]; gfxG4c[2 * k + 1][1] = f[1] - f[0];
    gfxG4c[2 * k + 1][2] = f[2] - f[1]; gfxG4c[2 * k + 1][3] = 0.0f;
  }
  ox = gfx_janela_atual[0]; oy = gfx_janela_atual[1]; sx = gfx_janela_atual[2]; sy = gfx_janela_atual[3];
  ra = texAsp > 0.0f ? 1.7777778f / texAsp : 1.0f;
  if (ra > 1.0f) { oy = (oy - 0.5f) / ra + 0.5f; sy /= ra; }
  else { ox = (ox - 0.5f) * ra + 0.5f; sx *= ra; }
  gfxG4p[0] = ox; gfxG4p[1] = oy; gfxG4p[2] = sx; gfxG4p[3] = sy;
  corRgba(cx[0], c);
  janelaVeusPedido = 1;
  gfx_rect(r, tex, GFX_JANELA, 0.0f, pg, e, raioPx > 0.0f ? fminf(raioPx / r.h, 0.5f) : 0.0f, c[0], c[1], c[2], a);
  janelaVeusPedido = 0;
  return 1;
}
void gfx_arte_cover_veu(GfxRect r, GLuint tex, float texAsp, float raioPx, float a,
                        float y0, float h, int n, const float *pos, const unsigned *cor) {
  int junta = tex && n >= 2 && n <= 4 && raioPx > 0.0f && r.w > 0.0f && r.h > 0.0f && a * gfx_opacidade_grupo >= 0.999f &&
              blendLigado && !misturaEspecial && !gfx_modos_desligados && progM6(GFX_ARTE_M6) &&
              progsVar[PV_ARTE_VEU].prog && !((gfx_var_desligadas >> PV_ARTE_VEU) & 1u) &&
              (y0 <= 0.5f || !(cor[0] & 255u)) && (y0 + h >= r.h - 1.0f || !(cor[n - 1] & 255u));
  if (!junta) {
    gfx_arte_cover(r, tex, texAsp, raioPx, 0, a);
    gfx_degrade((GfxRect){ r.x, r.y + y0, r.w, h }, raioPx, 0, n, pos, cor);
    return;
  }
  for (int i = 0; i < 4; i++) {
    corRgba(cor[i < n ? i : n - 1], gfxG4c[i]);
    gfxG4p[i] = i < n ? (y0 + pos[i] * h) / r.h : 2.0f + (float)i;
  }
  arteVeuPedido = 1;
  gfx_arte_cover(r, tex, texAsp, raioPx, 0, a);
  arteVeuPedido = 0;
}

static int optTokEq(const char *a, size_t n, const char *b) {
  for (size_t i = 0; i < n; i++) {
    char ca = a[i];
    if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
    if (b[i] != ca) return 0;
  }
  return b[n] == '\0';
}

static int optContemToken(const char *s, const char *chave) {
  if (!s || !*s || !chave || !*chave) return 0;
  const char *p = s;
  while (*p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' ||
           *p == ',' || *p == ';' || *p == ':') p++;
    if (!*p) break;
    const char *ini = p;
    while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' &&
           *p != ',' && *p != ';' && *p != ':') p++;
    size_t n = (size_t)(p - ini);
    if (optTokEq(ini, n, chave) || optTokEq(ini, n, "all")) return 1;
  }
  return 0;
}

int gfx_opt_a3_ativo(void) {
  const char *env = getenv("NUVIO_OPT_OFF");
  if (env && optContemToken(env, "a3")) return 0;
  FILE *f = nv_opt_arquivo();
  if (f) {
    char buf[256];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = '\0';
    if (optContemToken(buf, "a3")) return 0;
  }
  return 1;
}

static int progHeroM6(void) {
  if (progs[GFX_HERO_M6].prog) return 1;
  if (heroM6Falhou) return 0;
  if (!progMontar(GFX_HERO_M6)) { heroM6Falhou = 1; return 0; }
  progAtual = -1;
  return 1;
}

int gfx_hero_m6(GfxRect r, GLuint tex, float texAsp, unsigned bgCor) {
  if (!gfx_opt_a3_ativo() || !tex || r.w <= 0.0f || r.h <= 0.0f) return 0;
  if (gfx_modos_desligados && ((gfx_modos_desligados >> (unsigned)GFX_HERO_M6) & 1ull)) return 0;
  if (snapAtivo || miniAtiva || giroOn || recorteAtivo || gfx_opacidade_grupo < 0.999f) return 0;
  if (!progHeroM6()) return 0;
  gfxG4c[0][0] = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95);
  gfxG4c[0][1] = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_65);
  gfxG4c[0][2] = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_OPEN);
  gfxG4c[0][3] = 0.0f;
  gfxG4c[1][0] = 0.0f;
  gfxG4c[1][1] = 0.38f;
  gfxG4c[1][2] = 0.72f;
  gfxG4c[1][3] = 1.0f;
  gfxG4c[2][0] = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_OPEN);
  gfxG4c[2][1] = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_90);
  gfxG4c[2][2] = GFX_TOK_A(NV_C_BG_NEUTRAL);
  gfxG4c[2][3] = 0.0f;
  gfxG4p[0] = 0.50f;
  gfxG4p[1] = 0.86f;
  gfxG4p[2] = 1.0f;
  gfxG4p[3] = 1.0f;
  gfx_tex_aspect_atual = texAsp;
  gfx_rect(r, tex, GFX_HERO_M6, 0.0f, 0.0f, 0.0f, 0.0f, GFX_TOK_RGB(bgCor), 1.0f);
  gfx_tex_aspect_atual = 0.0f;
  return 1;
}

void gfx_borrao_encerrar(void) {
  for (int i = 0; i < 4; i++) {
    if (borFbo[i]) { glDeleteFramebuffers(1, &borFbo[i]); borFbo[i] = 0; }
    if (borTex[i]) { glDeleteTextures(1, &borTex[i]); borTex[i] = 0; }
  }
}

// --- MINIATURA DESFOCADA (blurUnwatchedEpisodes, #133) ------------------------
//
// O ajuste "Desfocar nao assistidos" era lido da conta e da tela de Ajustes e
// NAO ERA USADO EM LUGAR NENHUM: ajustes_desfocar_nao_assistidos() so tinha um
// chamador, o teste da conta. No LG, no Mac e no Tizen o card saia nitido.
//
// POR QUE ASSIM, e nao um shader de desfoque direto no card: um kernel 2D por
// pixel custaria dezenas de leituras de textura em cada um dos 640x414 pixels
// de cada card, a cada quadro — e a pagina de detalhe ja e a tela que anda
// perto do limite de preenchimento (ver gfx_fill). Nem mipmap com bias serve:
// no Tizen o WebGL 1 recusa piramide em textura NPOT (tex_cache.c), e o still
// do episodio quase nunca e potencia de dois.
//
// Aqui a arte e reduzida UMA VEZ para um alvo de 96x54 pelas duas passadas do
// GFX_BLUR que o fundo do detalhe ja usa, e o resultado fica guardado. No
// quadro, o card desenha essa textura minuscula esticada com filtro linear:
// o mesmo custo de um card nitido. A geracao sao dois quads de 96x54, limitada
// a NV_DESF_POR_QUADRO por quadro.
#define NV_DESF_N 32            // cards visiveis (varias fileiras, acabamento Cristal) + folga
#define NV_DESF_POR_QUADRO 2
// Passo do gaussiano em texels do alvo. Com 9 amostras o borrao alcanca
// +-4 passos: 1.6 * 4 / 96 = ~6.7% da largura para cada lado, ~43 px num card
// de 640. Rosto e texto do still somem; a cor e a composicao continuam.
#define NV_DESF_PASSO 1.6f
// A arte chega com 480 px de largura (16:9 -> 270 de altura). A reducao vai em
// duas passadas, 480x270 -> 96x270 -> 96x54, cada uma so encolhendo um eixo,
// com taps a um texel da arte. Uma passada direta lia uma linha em cinco
// (alias): o fundo virava amostra esparsa da imagem, com manchas e listras.
#define NV_DESF_SRC_W 480
#define NV_DESF_MID_H 270

typedef struct { GLuint src, tex; unsigned long chave, uso; float passo; } Desf;
static Desf desf[NV_DESF_N];
static GLuint desfFbo = 0, desfTmp = 0, desfTmp2 = 0, desfMid = 0;
static int desfFalhou = 0;
static unsigned long desfRelogio = 0;

static unsigned long desfHash(const char *s) {
  unsigned long h = 5381;
  if (s) while (*s) h = h * 33u + (unsigned char)*s++;
  return h;
}

static void desfEsquecerFonte(GLuint tex) {
  for (int i = 0; i < NV_DESF_N; i++)
    if (desf[i].src == tex) { desf[i].src = 0; desf[i].chave = 0; }
}

static GLuint desfNovaTex(int w, int h) {
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  // RGBA e nao RGB: e o unico formato que o WebGL 1 GARANTE renderizavel.
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);  // o bind acima foi por fora do gfx_rect
  return t;
}

static int desfPreparar(void) {
  GLenum st;
  if (desfFbo) return 1;
  if (desfFalhou) return 0;
  desfMid = desfNovaTex(NV_DESF_W, NV_DESF_MID_H);
  desfTmp = desfNovaTex(NV_DESF_W, NV_DESF_H);
  desfTmp2 = desfNovaTex(NV_DESF_W, NV_DESF_H);
  glGenFramebuffers(1, &desfFbo);
  glBindFramebuffer(GL_FRAMEBUFFER, desfFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, desfTmp, 0);
  st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  if (st != GL_FRAMEBUFFER_COMPLETE) {
    printf("[desfoque] alvo da miniatura incompleto (0x%x): cards sem desfoque\n",
           (unsigned)st);
    fflush(stdout);
    desfFalhou = 1;
    desfEncerrar();
    return 0;
  }
  return 1;
}

// Uma passada de desfoque/reducao de src para dst (w x h). ux/uy: passo em uv.
static void desfPasso(GLuint src, GLuint dst, int w, int h, float ux, float uy) {
  GfxRect cheio = { 0, 0, NV_TELA_W, NV_TELA_H };
  glBindFramebuffer(GL_FRAMEBUFFER, desfFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, dst, 0);
  glViewport(0, 0, w, h);
  gpun_descartar_cor(0);
  gfx_rect(cheio, src, GFX_BLUR, 1.0f, ux, uy, 0.0f, 0, 0, 0, 1.0f);
}

static GLuint desfComPasso(GLuint src, const char *chave, float passo) {
  unsigned long h = desfHash(chave);
  int i, vago = -1;
  if (!src) return 0;
  desfRelogio++;
  for (i = 0; i < NV_DESF_N; i++)
    if (desf[i].tex && desf[i].src == src && desf[i].chave == h && desf[i].passo == passo) {
      desf[i].uso = desfRelogio;
      return desf[i].tex;
    }
  if (desfGeradosQuadro >= NV_DESF_POR_QUADRO) return 0;
  gfx_ambiente_descarregar();   // pendente e da tela, nao deste alvo
  { static int nLog;   // #318: idem, a copia desfocada de um cartaz
    if (nLog < 40) { nLog++; printf("[transicao] copia desfocada (FBO) t=%u\n", (unsigned)SDL_GetTicks()); } }
  // Vaga: primeiro uma sem fonte, senao a usada ha mais tempo.
  for (i = 0; i < NV_DESF_N; i++)
    if (!desf[i].src) { vago = i; break; }
  if (vago < 0) {
    vago = 0;
    for (i = 1; i < NV_DESF_N; i++)
      if (desf[i].uso < desf[vago].uso) vago = i;
  }
  {
    GLint fboAnt = 0, vp[4];
    GLboolean tesoura = glIsEnabled(GL_SCISSOR_TEST);
    GLboolean mistura = glIsEnabled(GL_BLEND);
    GLuint dst;
    float aspAnt = gfx_tex_aspect_atual;
    // Estado lido do GL de proposito, e so aqui: o card pode estar sendo
    // desenhado dentro do snapshot da home ou sob gfx_recorte, e voltar
    // cegamente para o framebuffer 0 com o viewport da tela estragaria os dois.
    // Custa um glGet por miniatura NOVA, nao por quadro.
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fboAnt);
    glGetIntegerv(GL_VIEWPORT, vp);
    if (!desfPreparar()) { glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt); return 0; }
    if (!desf[vago].tex) desf[vago].tex = desfNovaTex(NV_DESF_W, NV_DESF_H);
    dst = desf[vago].tex;
    ESC_REAL_INI();
    GFX_OUTRO_INI();
    glDisable(GL_SCISSOR_TEST);
    gfxBlend(0);
    gfx_tex_aspect_atual = 0.0f;   // a arte INTEIRA, esticada; o card recorta depois
    ARTE_FORA_INI();   // desfPasso: scratch FBO, telaW unchanged
    // Escrever num FBO inverte o eixo y (ver GFX_SNAP): cada passada inverte, e
    // as quatro deixam o resultado de pe para o GFX_CARD, como uma arte comum.
    // 1-2: reducao, horizontal e depois vertical, taps a um texel da arte.
    desfPasso(src, desfMid, NV_DESF_W, NV_DESF_MID_H, 1.0f / NV_DESF_SRC_W, 0.0f);
    desfPasso(desfMid, desfTmp, NV_DESF_W, NV_DESF_H, 0.0f, 1.0f / NV_DESF_MID_H);
    // 3-4: desfoque gaussiano, horizontal e depois vertical, no alvo 96x54.
    desfPasso(desfTmp, desfTmp2, NV_DESF_W, NV_DESF_H, passo / (float)NV_DESF_W, 0.0f);
    desfPasso(desfTmp2, dst, NV_DESF_W, NV_DESF_H, 0.0f, passo / (float)NV_DESF_H);
    ARTE_FORA_FIM();
    gfx_tex_aspect_atual = aspAnt;
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fboAnt);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
    gfxBlend(mistura);
    if (tesoura) glEnable(GL_SCISSOR_TEST);
    GFX_OUTRO_FIM();
    ESC_REAL_FIM();
  }
  desf[vago].src = src;
  desf[vago].chave = h;
  desf[vago].passo = passo;
  desf[vago].uso = desfRelogio;
  desfGeradosQuadro++;
  return desf[vago].tex;
}

GLuint gfx_desfocado(GLuint src, const char *chave) {
  return desfComPasso(src, chave, NV_DESF_PASSO);
}

GLuint gfx_desfocado_tela(GLuint src, const char *chave, float raioPx) {
  // O kernel de nove taps cobre quatro passos para cada lado.
  return desfComPasso(src, chave, raioPx * NV_DESF_W / (4.0f * NV_TELA_W));
}

// DIAGNOSTICO DE UMA VEZ (fundo.c, "Arte borrada"): um pixel da copia
// desfocada `tex` (u da esquerda, v de cima, 0..1). A copia sai de pe, entao
// a linha 0 do alvo e o topo da imagem. Devolve 0 se `tex` nao e uma copia.
int gfx_desfocado_px(GLuint tex, float u, float v, unsigned char rgb[3]) {
  unsigned char px[4];
  GLint ant;
  int i, x, y, achou = 0;
  for (i = 0; i < NV_DESF_N; i++) if (tex && desf[i].tex == tex) achou = 1;
  if (!achou || !desfFbo) return 0;
  x = (int)(u * NV_DESF_W); y = (int)(v * NV_DESF_H);
  if (x < 0) x = 0; if (x >= NV_DESF_W) x = NV_DESF_W - 1;
  if (y < 0) y = 0; if (y >= NV_DESF_H) y = NV_DESF_H - 1;
  ant = fboLigado();
  glBindFramebuffer(GL_FRAMEBUFFER, desfFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, desfTmp, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  rgb[0] = px[0]; rgb[1] = px[1]; rgb[2] = px[2];
  return 1;
}

static void desfEncerrar(void) {
  for (int i = 0; i < NV_DESF_N; i++) {
    if (desf[i].tex) { gfx_tex_esquecer(desf[i].tex); glDeleteTextures(1, &desf[i].tex); }
    desf[i].tex = desf[i].src = 0; desf[i].chave = desf[i].uso = 0;
  }
  if (desfFbo) { glDeleteFramebuffers(1, &desfFbo); desfFbo = 0; }
  if (desfTmp) { gfx_tex_esquecer(desfTmp); glDeleteTextures(1, &desfTmp); desfTmp = 0; }
  if (desfTmp2) { gfx_tex_esquecer(desfTmp2); glDeleteTextures(1, &desfTmp2); desfTmp2 = 0; }
  if (desfMid) { gfx_tex_esquecer(desfMid); glDeleteTextures(1, &desfMid); desfMid = 0; }
}

// --- MINIATURA ---------------------------------------------------------------------
// Uma tela de verdade desenhada num alvo proprio e mostrada reduzida (a previa
// das Novidades, o inspetor do Guia de uso). O desenho continua em coordenadas
// de layout: o uTela e o viewport fazem a reducao, como no snapshot, e a
// regiao [x0, x0 + w/esc] x [y0, y0 + h/esc] do layout cobre o alvo inteiro.
static GLint miniFboAnt, miniVpAnt[4];
static int miniRecAnt;
int gfx_mini_alvo(GfxMini *m, int w, int h) {
  GLint ant;
  GLenum st;
  if (m->fbo && m->w == w && m->h == h) return 1;
  gfx_mini_liberar(m);
  glGenTextures(1, &m->tex);
  glBindTexture(GL_TEXTURE_2D, m->tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  glGenFramebuffers(1, &m->fbo);
  ant = fboLigado();
  glBindFramebuffer(GL_FRAMEBUFFER, m->fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m->tex, 0);
  st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  m->w = w; m->h = h;
  if (st != GL_FRAMEBUFFER_COMPLETE) { gfx_mini_liberar(m); return 0; }
  return 1;
}
int gfx_mini_ativo(void) { return miniAtiva; }
static int miniManter;
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc) {
  if (!m->fbo || miniAtiva || esc <= 0.0f) return;
  // O fundo pendente (luz, Frost adiado, fundo da Dinamica) e da TELA: sai
  // nela antes de o desenho ir para o alvo da miniatura.
  gfx_ambiente_descarregar();
  GFX_OUTRO_INI();
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &miniFboAnt);
  glGetIntegerv(GL_VIEWPORT, miniVpAnt);
  miniRecAnt = recorteAtivo;
  glBindFramebuffer(GL_FRAMEBUFFER, m->fbo);
  glDisable(GL_SCISSOR_TEST);
  recorteAtivo = 0;
  glClearColor(0, 0, 0, 0);
  if (!miniManter) glClear(GL_COLOR_BUFFER_BIT);
  // A miniatura e uma tela REAL de 1920x1080 reduzida: dentro dela nao ha
  // camada ampliada (escala.h), venha de onde vier quem a desenha.
  miniEscAnt = escAtiva; escAtiva = 1.0f;
  miniTrAnt = gfxTr; gfxTr.on = 0;
  miniAtiva = 1; miniPxW = m->w; miniPxH = m->h;
  miniX0 = x0; miniY0 = y0; miniEsc = esc;
  uTelaW = x0 + (float)m->w / esc;
  uTelaH = y0 + (float)m->h / esc;
  glViewport((GLint)(-x0 * esc), 0, (GLsizei)(uTelaW * esc + 0.5f), (GLsizei)(uTelaH * esc + 0.5f));
  GFX_OUTRO_FIM();
}
void gfx_mini_retomar(GfxMini *m, float x0, float y0, float esc) {
  miniManter = 1;
  gfx_mini_comecar(m, x0, y0, esc);
  miniManter = 0;
}
void gfx_mini_terminar(void) {
  if (!miniAtiva) return;
  GFX_OUTRO_INI();
  miniAtiva = 0;
  escAtiva = miniEscAnt;
  gfxTr = miniTrAnt;
  uTelaW = NV_TELA_W; uTelaH = NV_TELA_H;
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)miniFboAnt);
  glViewport(miniVpAnt[0], miniVpAnt[1], miniVpAnt[2], miniVpAnt[3]);
  glDisable(GL_SCISSOR_TEST);
  if (miniRecAnt) { glEnable(GL_SCISSOR_TEST); glScissor(recorteBox[0], recorteBox[1], recorteBox[2], recorteBox[3]); }
  recorteAtivo = miniRecAnt;
  GFX_OUTRO_FIM();
}
void gfx_tex_aquecer(GLuint tex) {
  if (!tex || !progs[GFX_SNAP].prog || miniAtiva || snapAtivo) return;
  if (!gfx_mini_alvo(&warmAlvo, 1, 1)) return;
  GLfloat clear[4];
  float grupo = gfx_opacidade_grupo, aspecto = gfx_tex_aspect_atual;
  glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
  gfx_mini_comecar(&warmAlvo, 0, 0, 1.0f / NV_TELA_W);
  gfx_opacidade_grupo = 1.0f; gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){0, 0, NV_TELA_W, NV_TELA_W}, tex, GFX_SNAP,
           0, 0, 1, 0, 1, 1, 1, 1);
  if (gpun_opt_b2()) gpun_descartar_cor(0);
  gfx_mini_terminar();
  gfx_opacidade_grupo = grupo; gfx_tex_aspect_atual = aspecto;
  glClearColor(clear[0], clear[1], clear[2], clear[3]);
}

void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) {
  if (!m->tex || r.w < 1.0f || r.h < 1.0f) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, m->tex, GFX_MINI, 0, 0, 0, raioPx / r.h, 1, 1, 1, a);
}
// Dentro da miniatura: a imagem some no retangulo `r` (layout), de nada no
// alto a `alfa` na base — o mask-image do mockup. Multiplica cor e alfa do
// alvo (o GFX_MINI desfaz a cor na leitura).
void gfx_mini_esvanecer(GfxRect r, float alfa) {
  if (!miniAtiva) return;
  glBlendFuncSeparate(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
  gfx_veu_css(r, 0, 1.0f, 1.0f, alfa);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}
int gfx_grupo_comecar(GfxGrupo *g, GfxRect r, float alpha) {
  float esc = gfx_px_por_unidade();
  int px0, py0, pw, ph;
  g->ativo = 0;
  if (alpha >= 0.999f || alpha <= 0.0f || miniAtiva || snapAtivo || esc <= 0.0f ||
      r.w <= 0.0f || r.h <= 0.0f) return 0;
  px0 = (int)floorf(r.x * esc); py0 = (int)floorf(r.y * esc);
  pw = (int)ceilf((r.x + r.w) * esc) - px0; ph = (int)ceilf((r.y + r.h) * esc) - py0;
  /* Sizes in steps, so a new caption rarely reallocates the target. */
  pw = (pw + 255) & ~255; ph = (ph + 63) & ~63;
  if (pw > 4096 || ph > 4096 || !gfx_mini_alvo(&g->m, pw, ph)) return 0;
  g->x0 = (float)px0 / esc; g->y0 = (float)py0 / esc; g->esc = esc;
  gfx_mini_comecar(&g->m, g->x0, g->y0, esc);
  if (!miniAtiva) return 0;
  g->grupoAnt = gfx_opacidade_grupo; gfx_opacidade_grupo = 1.0f;
  g->ativo = 1;
  return 1;
}
void gfx_grupo_terminar(GfxGrupo *g, float alpha) {
  if (!g->ativo) return;
  g->ativo = 0;
  gfx_mini_terminar();
  gfx_opacidade_grupo = g->grupoAnt;
  gfx_mini_desenhar(&g->m, (GfxRect){ g->x0, g->y0, (float)g->m.w / g->esc, (float)g->m.h / g->esc }, 0.0f, alpha);
}
void gfx_mini_liberar(GfxMini *m) {
  if (m->fbo) glDeleteFramebuffers(1, &m->fbo);
  if (m->tex) { glDeleteTextures(1, &m->tex); gfx_tex_esquecer(m->tex); }
  m->fbo = m->tex = 0; m->w = m->h = 0;
}
#if NV_LAB_FUSAO_CUSTO
#include "gfx_fusao_custo.inc"
#endif
