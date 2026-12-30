// O hero [spec] da pagina do titulo e as pecas dos overlays — ver dethero.h.
#include "dethero.h"
#include "okgesto.h"
#include "detail_troca.inc"
// Desenha na camada de quem chama (o detalhe liga a escala de texto): a tela
// e a da escala ATIVA, e a coluna se ancora na base dela (escala.h).
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include "agenda.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "notasfontes.h"
#include "badges.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "reacao.h"
#include "text.h"
#include "detail_troca.inc"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ---- geometria da prancha srj7l (px a 1080p) ------------------------------
#define DH_X            120.0f   // a coluna
#define DH_LOGO_Y       600.0f   // caixa do logo
#define DH_LOGO_W       640.0f
#define DH_LOGO_H       122.0f
#define DH_META_Y       746.0f
#define DH_ACOES_Y      797.0f
#define DH_BOTAO        64.0f    // altura das acoes = lado dos circulares
#define DH_ICONE_PRIM   24.0f
#define DH_ICONE_CIRC   26.0f
#define DH_ETIQ_GAP     24.0f    // do More ate a etiqueta da acao em foco
#define DH_ETIQ_DY      14.0f    // a etiqueta em y 811
#define DH_ETIQ_PAD_V   6.0f
#define DH_PROG_Y       885.0f
#define DH_TRILHO_Y     912.0f
#define DH_TRILHO_W     420.0f
#define DH_TRILHO_H     4.0f
#define DH_SIN_Y        940.0f
#define DH_SIN_W        760.0f
#define DH_SIN_LEAD     25.0f
#define DH_SIN_LINHAS   2
#define DH_SELO_PAD_V   2.0f     // selo IMDb: padding 2 x 8
#define DH_GLOW_DY      12.0f    // brilho do acento: (0, 12), blur 40
#define DH_GLOW_BLUR    40.0f
// Os veus (paradas em fracao da tela).
#define DH_VEU_LADO_MEIO 0.38f
#define DH_VEU_LADO_FIM  0.72f
#define DH_VEU_BASE_INI  0.50f
#define DH_VEU_BASE_MEIO 0.86f
// Painel dos overlays: sombra (0, 18) blur 40; o veu modal a 0,70.
#define DH_PAINEL_DY    18.0f
#define DH_PAINEL_BLUR  40.0f
#define DH_VEU_MODAL    0.70f
#define DH_TECLA_PAD_V  4.0f     // dica: tecla com padding 4 x 10
#define DH_TECLA_PAD_H  10.0f
#define DH_SETA_W       12.0f    // os triangulos das setas na tecla
#define DH_SETA_H       14.0f
#define DH_SETA_GAP     4.0f
// "Reacao de hoje" (BExHu): painel de 760 a 32 do circular, conector 32x2.
#define DH_NOTA_W       760.0f
#define DH_NOTA_Y       560.0f
#define DH_NOTA_CONECTOR 32.0f
#define DH_NOTA_CONECTOR_H 2.0f
// Notas de cada reacao (1 a 10, a escala de reacao_nota_definir).
#define DH_NOTA_AMEI    10
#define DH_NOTA_CURTI   8
#define DH_NOTA_NAO     3

// LINE-HEIGHT "AUTO" DO PENCIL (a mesma conta de login.c): ascender + descender
// da Inter, 1,2109375 do corpo. E a caixa das linhas soltas da prancha.
#define DH_LEAD_AUTO 1.2109375f
#define DH_CAIXA(corpo) ((float)(corpo) * DH_LEAD_AUTO)
#define DH_TXT(P) txt_papel(NV_TXT_##P##_SIZE, NV_TXT_##P##_WEIGHT)

// A COLUNA E ANCORADA NA BASE DA TELA: a prancha e 1080 de altura; numa camada
// ampliada (escala de texto 130% = tela de 831) a coluna sobe o que a tela
// encolheu, e a distancia ate a base (o piso de 1032) fica a mesma. Em 100%
// e 0, o pixel de sempre.
static float dy(void) { return NV_TELA_H - NV_TELA_BASE_H; }
// CINEMA B (cinema-b.md · CB-01 OtT0u, estudo t4DDj): o hero do estilo
// Vitrine e a "Visao geral" do Cinema B. A mesma coluna ancorada na base, mas
// com todo texto a 26 px: logo 640x106 em y 478, meta em 610, acoes em 667
// (vao 16, primario com 43 de lado), linha do episodio em 757 com o tempo
// restante alinhado a direita, trilho 760x8 em 801 e a sinopse em 835 (3
// linhas, entrelinha 35). Substitui a coluna de topo do Showcase (pWA1G).
#define DHV_X         120.0f
// CF-01 (Blade Runner 2049, sinopse em 3 linhas) e CB-01 (Ruptura, 2 linhas):
// a coluna e ancorada na base. Com sinopse mais curta tudo desce 30 por linha
// que falta (cbLinhasDesce). O logo cabe em 640 x 180 com a base 26 acima da
// meta: o empilhado do Blade Runner sai 365 x 180, o largo de Ruptura 640 x 106.
#define DHV_LOGO_BASE 689.0f
#define DHV_LOGO_W    640.0f
#define DHV_LOGO_H    180.0f
#define DHV_META_Y    715.0f
#define DHV_ACOES_Y   776.0f
#define DHV_PROG_Y    862.0f
#define DHV_TRILHO_Y  906.0f
#define DHV_TRILHO_W  760.0f
#define DHV_TRILHO_H  8.0f
#define DHV_SIN_Y     940.0f
#define DHV_SIN_W     760.0f
#define DHV_SIN_LEAD  30.0f
#define DHV_SIN_LINHAS 3
// Os botoes sao os de sempre (bt, detail_troca.inc): 56 de altura, vao de 12.
// Onde a obra existe (servidores): marca de 26 e o nome, no fim da meta.
#define DHV_SRV_ICONE 26.0f
#define DHV_ETIQ_GAP  20.0f   // do ultimo circular ate a pilula do nome (CB-19)
#define DHV_ETIQ_DY   4.5f    // pilula de 47 no centro da linha
#define DHV_ETIQ_H    47.0f
#define DHV_ETIQ_PAD  18.0f
#define DHV_PISO      (DHV_SIN_Y + DHV_SIN_LEAD * (float)DHV_SIN_LINHAS)
static int vitrineAtiva = 0;
static float colX(void) { return vitrineAtiva ? DHV_X : DH_X; }
// Cinema B sem a linha do episodio (nada em andamento): a coluna continua
// ancorada na base. Logo, meta e acoes descem o que a linha e o trilho
// ocupariam (757..835), em vez de deixar o vao acima da sinopse. Chega por
// mola quando o andamento aparece ou some.
#define DHV_SEM_PROG  (DHV_SIN_Y - DHV_PROG_Y)
static float vitrineDesce = 0.0f;
// Linhas que faltam na sinopse (0..2) vezes o passo: o quadro mede antes de
// desenhar (dethero_desenhar), e a coluna inteira desce junto.
static float vitrineLinhas = 0.0f;
static float desce(void) { return vitrineAtiva ? vitrineDesce + vitrineLinhas : 0.0f; }
static float logoH(void);
static float logoY(void) { return vitrineAtiva ? DHV_LOGO_BASE - logoH() + dy() + desce() : DH_LOGO_Y + dy(); }
static float logoW(void) { return vitrineAtiva ? DHV_LOGO_W : DH_LOGO_W; }
static float logoH(void) { return vitrineAtiva ? DHV_LOGO_H : DH_LOGO_H; }

static float metaY(void) { return (vitrineAtiva ? DHV_META_Y : DH_META_Y) + dy() + desce(); }
static float sinY(void) { return (vitrineAtiva ? DHV_SIN_Y + vitrineLinhas : DH_SIN_Y) + dy(); }
static float sinW(void) { return vitrineAtiva ? DHV_SIN_W : DH_SIN_W; }
static float sinLead(void) { return vitrineAtiva ? DHV_SIN_LEAD : DH_SIN_LEAD; }
static float acoesY(void) { return (vitrineAtiva ? DHV_ACOES_Y : DH_ACOES_Y) + dy() + desce(); }
static float progY(void) { return (vitrineAtiva ? DHV_PROG_Y + vitrineLinhas : DH_PROG_Y) + dy(); }
static float trilhoY(void) { return (vitrineAtiva ? DHV_TRILHO_Y + vitrineLinhas : DH_TRILHO_Y) + dy(); }
static float trilhoW(void) { return vitrineAtiva ? DHV_TRILHO_W : DH_TRILHO_W; }
static float trilhoH(void) { return vitrineAtiva ? DHV_TRILHO_H : DH_TRILHO_H; }
static float vaoAcoes(void) { return vitrineAtiva ? 12.0f : (float)NV_SP_BUTTONS; }
static float ladoAcoes(void) { return vitrineAtiva ? BT_ACAO : DH_BOTAO; }
float dethero_piso(void) {
  if (vitrineAtiva) return DHV_PISO + dy();
  return DH_SIN_Y + dy() + DH_SIN_LEAD * (float)DH_SIN_LINHAS;
}

static void corRet(GfxRect r, float raioPx, unsigned cor, float a) {
  if (r.h <= 0.0f || r.w <= 0.0f) return;
  gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static void aro(GfxRect r, float raioPx, unsigned cor, float a) {
  if (r.h <= 0.0f || r.w <= 0.0f) return;
  gfx_anel(r, raioPx / r.h, (float)NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Sombra difusa sob `r` (raio em px), deslocada `dy` e com `blur`.
static void sombra(GfxRect r, float raioPx, float dy, float blur, float cr, float cg, float cb,
                   float ca) {
  GfxRect s = { r.x - blur, r.y + dy - blur, r.w + 2.0f * blur, r.h + 2.0f * blur };
  if (ca <= 0.002f || s.h <= 0.0f) return;
  gfx_rect(s, 0, GFX_SOMBRA, 1.0f, 2.0f * blur, 0, (raioPx + blur) / s.h, cr, cg, cb, ca);
}
// Texto ja traduzido numa caixa de altura `caixa`, a esquerda.
static float textoEm(TxtEstilo est, const char *s, unsigned cor, float x, float y, float caixa,
                     float larg, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = linhaTinta(est, s, cor, larg > 1.0f ? larg : 1.0f);
  linhaPintar(l, cor, x, y + (caixa - (float)l.h) * 0.5f, a);
  return (float)l.w;
}

// ---------------------------------------------------------------- fundo e veus

void dethero_fundo(GLuint tex, float aspecto, float a) {
  dethero_fundo_em((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, tex, aspecto, a);
}
// A mesma arte num retangulo maior que a tela (o zoom das pranchas).
void dethero_fundo_em(GfxRect r, GLuint tex, float aspecto, float a) {
  if (!tex || a <= 0.002f) return;
  gfx_tex_aspect_atual = aspecto;
  gfx_rect(r, tex, GFX_DETALHE, 0.0f, 0, 1, 0.0f, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.0f;
}

// Degrade de `cor` com `base` (chapado da mesma cor) por baixo: uma passada.
static void veuFaixa(GfxRect r, int borda, unsigned cor, float pico, float base, float a) {
  gfx_rect(r, 0, GFX_VEU_CSS, 1.0f, (float)borda, 1.0f, base * a, GFX_TOK_RGB(cor), pico * a);
}
// O alfa que, sobre um chapado `base`, compoe `alvo`: 1-(1-base)(1-x) = alvo.
static float sobre(float alvo, float base) {
  return base >= 1.0f ? 0.0f : 1.0f - (1.0f - alvo) / (1.0f - base);
}

void dethero_veus(float a) {
  const float w = NV_TELA_W, h = NV_TELA_H;
  const float l95 = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95), l65 = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_65);
  const float b90 = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_90), b100 = GFX_TOK_A(NV_C_BG_NEUTRAL);
  if (a <= 0.002f) return;
  // Lateral: 95% na borda, 65% em 38%, aberto em 72%.
  veuFaixa((GfxRect){ 0, 0, w * DH_VEU_LADO_MEIO, h }, 2, NV_C_FLOW00_HERO_SCRIM_95,
           sobre(l95, l65), l65, a);
  veuFaixa((GfxRect){ w * DH_VEU_LADO_MEIO, 0, w * (DH_VEU_LADO_FIM - DH_VEU_LADO_MEIO), h }, 2,
           NV_C_FLOW00_HERO_SCRIM_65, l65, 0.0f, a);
  // Base: aberto em 50%, 90% em 86%, $bg-neutral cheio em 100%.
  veuFaixa((GfxRect){ 0, h * DH_VEU_BASE_INI, w, h * (DH_VEU_BASE_MEIO - DH_VEU_BASE_INI) }, 0,
           NV_C_FLOW00_HERO_SCRIM_90, b90, 0.0f, a);
  veuFaixa((GfxRect){ 0, h * DH_VEU_BASE_MEIO, w, h * (1.0f - DH_VEU_BASE_MEIO) }, 0,
           NV_C_BG_NEUTRAL, sobre(b100, b90), b90, a);
}

static unsigned scrim(float alfa) {
  return (NV_C_BG_NEUTRAL & 0xFFFFFF00u) | (unsigned)(anim_clamp(alfa, 0.0f, 1.0f) * 255.0f + 0.5f);
}
// A arte do cartao e os veus juntos (gfx_janela_veus); 0 = desenhe os dois.
static int veusJanela(GfxRect r, float raioPx, float ox, float a, GLuint tex, float asp, float pg, float e) {
  const float l95 = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95), l65 = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_65);
  const float b90 = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_90);
  const float px[3] = { 0.0f, DH_VEU_LADO_MEIO, DH_VEU_LADO_FIM };
  const float py[3] = { DH_VEU_BASE_INI, DH_VEU_BASE_MEIO, 1.0f };
  const unsigned cx[3] = { scrim(sobre(l95, l65) * a), scrim(l65 * a), scrim(0.0f) };
  const unsigned cy[3] = { scrim(0.0f), scrim(b90 * a), scrim(a) };
  float p[3], q[3];
  int i;
  if (a <= 0.002f || r.w <= 0.0f || r.h <= 0.0f) return 0;
  for (i = 0; i < 3; i++) p[i] = (px[i] * NV_TELA_W + ox - r.x) / r.w;
  for (i = 0; i < 3; i++) q[i] = (py[i] * NV_TELA_H - r.y) / r.h;
  if (tex) return gfx_janela_veus(r, tex, asp, raioPx, pg, e, a, p, cx, q, cy);
  gfx_degrade_par(r, raioPx, 3, p, cx, 3, q, cy);
  return 1;
}
void dethero_veus_janela(GfxRect r, float raioPx, float ox, float a) { veusJanela(r, raioPx, ox, a, 0, 0.0f, 0.0f, 0.0f); }
int dethero_janela(GfxRect r, GLuint tex, float asp, float raioPx, float ox, float pg, float e, float a) {
  return tex ? veusJanela(r, raioPx, ox, a, tex, asp, pg, e) : 0;
}

// ---------------------------------------------------------------- botoes

static const char *iconeAcao(int acao, int salvo) {
  switch (acao) {
    case DET_HERO_CONTINUAR: return "aj_play";
    case DET_HERO_SALVAR:    return salvo ? "aj_check" : "aj_plus";
    case DET_HERO_ASSISTIDO: return "aj_circle-check";
    case DET_HERO_TRAILER:   return "aj_clapperboard";
    case DET_HERO_JUNTOS:    return "aj_users";
    case DET_HERO_NOTA:      return "aj_smile";
    case DET_HERO_MAIS:      return "aj_ellipsis";
  }
  return "";
}

static float larguraPrimario(const char *rot) {
  if (vitrineAtiva) return bt_larg("aj_play", rot, NULL, BT_ACAO);
  float tw = rot && rot[0] ? (float)txt_largura(DH_TXT(LABEL), rot) : 0.0f;
  return 2.0f * (float)NV_SP_FLOW00_INSET + DH_ICONE_PRIM + (float)NV_SP_BUTTONS + tw;
}

// O brilho do acento atras de uma peca em foco ($accent-glow, y+12, blur 40).
// A box-shadow do Pencil (0, 12, blur 40) em forma fechada (gfx_sombra_caixa,
// sigma = blur/2): a mesma conta da prancha. A cor e o acento ativo com o alfa
// de $accent-glow.
static void brilho(GfxRect r, float k, float a) {
  brilhofoco(r, r.h * 0.5f, DH_GLOW_DY, DH_GLOW_BLUR, k * a);
}
static void fundoFoco(GfxRect r, float raioPx, float k, float a) {
  float ar, ag, ab;
  corRet(r, raioPx, NV_C_GLASS_CHIP, (1.0f - k) * a);
  if (k <= 0.01f) return;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(r, raioPx / r.h, ar, ag, ab, k * a);
}

// ASSISTIDO: o circulo se enche do destaque e da um salto quando o estado muda.
static int heroVisto;
static float vistoQ, vistoV;
static void botaoVisto(GfxRect r, float k, float a) {
  static Uint32 ant;
  Uint32 agora = SDL_GetTicks();
  float dt = ant ? (float)(Uint32)(agora - ant) / 1000.0f : 1.0f, alvo = heroVisto ? 1.0f : 0.0f, q, salto;
  GfxTransforma tr = gfx_transforma_ler();
  if (agora != ant) {
    if (dt > 0.3f || anim_politica_reduzida) { vistoQ = alvo; vistoV = 0.0f; }   // pagina nova: ja no estado
    else vistoQ = anim_mola2(&vistoV, vistoQ, alvo, fminf(dt, 0.05f), 14.0f);
    ant = agora;
  }
  q = anim_clamp(vistoQ, 0.0f, 1.0f);
  salto = 1.0f + 0.22f * sinf(q * 3.14159f);
  if (salto > 1.001f) gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, salto, 0.0f, 0.0f);
  bt(r.x, r.y, r.h, q > 0.5f ? "aj_check-check" : "aj_circle-check", NULL, NULL, 0, NULL, k, BT_PAGINA, a);
  if (q > 0.004f && k < 0.99f) {   // com o foco o botao ja e o acetinado do destaque
    float cr, cg, cb, d = r.h * q, am = a * (1.0f - anim_clamp(k, 0.0f, 1.0f));
    ajustes_acento(&cr, &cg, &cb);
    gfx_cor((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d }, 0.5f, cr, cg, cb, am);
    gfx_icone((GfxRect){ r.x + (r.w - 25.0f) * 0.5f, r.y + (r.h - 25.0f) * 0.5f, 25.0f, 25.0f }, q > 0.5f ? "aj_check-check" : "aj_circle-check", 1, 1, 1, am);
  }
  gfx_transforma_por(tr);
}
void dethero_botao(GfxRect r, int acao, const char *rotulo, int salvo, float k, float a) {
  if (a <= 0.002f || r.w <= 0.0f) return;
  if (vitrineAtiva && acao == DET_HERO_ASSISTIDO) { botaoVisto(r, k, a); return; }
  if (vitrineAtiva) { bt(r.x, r.y, r.h, iconeAcao(acao, salvo), acao == DET_HERO_CONTINUAR ? rotulo : NULL, NULL, 0, NULL, k, BT_PAGINA, a); return; }
  brilho(r, k, a);
  fundoFoco(r, r.h * 0.5f, k, a);
  if (acao == DET_HERO_CONTINUAR) {
    unsigned cor = tintaviva(NV_C_GLASS_FG_88, NV_C_GLASS_FG, k);
    float x = r.x + (float)NV_SP_FLOW00_INSET;
    gfx_icone((GfxRect){ x, r.y + (r.h - DH_ICONE_PRIM) * 0.5f, DH_ICONE_PRIM, DH_ICONE_PRIM },
              iconeAcao(acao, salvo), GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
    x += DH_ICONE_PRIM + (float)NV_SP_BUTTONS;
    textoEm(DH_TXT(LABEL), rotulo, cor, x, r.y, r.h, r.x + r.w - x, a);
    return;
  }
  { unsigned cor = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, k);
  gfx_icone((GfxRect){ r.x + (r.w - DH_ICONE_CIRC) * 0.5f, r.y + (r.h - DH_ICONE_CIRC) * 0.5f,
                       DH_ICONE_CIRC, DH_ICONE_CIRC },
            iconeAcao(acao, salvo), GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a); }
}

void dethero_medir(const DetHeroDados *d, DetHeroSaida *out) {
  float x;
  int i;
  vitrineAtiva = d->vitrine != 0;
  x = colX();
  memset(out, 0, sizeof *out);
  for (i = 0; i < DET_HERO_N; i++) {
    float w;
    if (i != DET_HERO_CONTINUAR && !d->tem[i]) continue;
    w = i == DET_HERO_CONTINUAR ? larguraPrimario(d->primario) : ladoAcoes();
    out->botao[i] = (GfxRect){ x, acoesY(), w, ladoAcoes() };
    x += w + vaoAcoes();
    // STAGE (iqYfG): a pilula "S2:E2 · 22m left" gruda no primario com 4 px e
    // ocupa lugar na linha — sem a reserva ela cobria o circular seguinte.
    if (i == DET_HERO_CONTINUAR && d->chipEp && d->chipEp[0]) {
      TxtLinha cl = txt_linha_corta_bruta(DH_TXT(LABEL), d->chipEp,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 320.0f);
      x += 4.0f + cl.w + 2.0f * (float)NV_SP_BLOCKS;
    }
  }
}

// ---------------------------------------------------------------- coluna

// Quebra de `s` em linhas de DHV_SIN_W com TXT_CB_22R (a mesma regra do
// txt_bloco: palavra inteira, quebra no espaco). Devolve quantas linhas o
// texto inteiro pede.
static int sinopseContar(const char *s) {
  char linha[900];
  int n = 0;
  size_t ln = 0;
  const char *p = s;
  linha[0] = 0;
  while (*p) {
    const char *q = p;
    char tenta[900];
    size_t pal;
    while (*q == ' ') q++;
    pal = strcspn(q, " ");
    if (!pal) break;
    snprintf(tenta, sizeof tenta, "%s%s%.*s", linha, ln ? " " : "", (int)pal, q);
    if (ln && (float)txt_largura(TXT_CB_22R, tenta) > DHV_SIN_W) {
      n++;
      snprintf(linha, sizeof linha, "%.*s", (int)pal, q);
    } else snprintf(linha, sizeof linha, "%s", tenta);
    ln = strlen(linha);
    p = q + pal;
  }
  return ln ? n + 1 : n;
}
// CF-01: a sinopse do Hero para na ultima frase inteira que cabe nas 3
// linhas («...o que resta da sociedade no caos.»), sem reticencias. So quando
// nem a primeira frase cabe o bloco corta com «...». `linhas` = as que sobram.
static int sinopseCortada;
int dethero_sinopse_cortada(void) { return sinopseCortada; }
static void sinopseCurta(const char *s, char *dst, size_t cap, int *linhas) {
  // Mede palavra por palavra: guarda o ultimo texto (o Hero pede todo quadro).
  static char ultEnt[900], ultSai[900];
  static int ultN = -1;
  int n;
  if (ultN >= 0 && !strcmp(s, ultEnt)) {
    snprintf(dst, cap, "%s", ultSai);
    if (linhas) *linhas = ultN;
    return;
  }
  n = sinopseContar(s);
  snprintf(dst, cap, "%s", s);
  if (n > DHV_SIN_LINHAS) {
    size_t fim = 0, i;
    for (i = 0; s[i] && i + 1 < cap; i++) {
      if ((s[i] == '.' || s[i] == '!' || s[i] == '?') && (s[i + 1] == ' ' || !s[i + 1])) {
        char tenta[900];
        snprintf(tenta, sizeof tenta, "%.*s", (int)(i + 1), s);
        if (sinopseContar(tenta) <= DHV_SIN_LINHAS) fim = i + 1;
        else break;
      }
    }
    if (fim) { snprintf(dst, cap, "%.*s", (int)fim, s); n = sinopseContar(dst); }
    else n = DHV_SIN_LINHAS;
  }
  n = n < 1 ? 1 : n > DHV_SIN_LINHAS ? DHV_SIN_LINHAS : n;
  snprintf(ultEnt, sizeof ultEnt, "%s", s);
  snprintf(ultSai, sizeof ultSai, "%s", dst);
  ultN = n;
  if (linhas) *linhas = n;
}

static void logo(const DetHeroDados *d, float a, GfxRect *onde) {
  if (d->logo && d->logoAspecto > 0.0f) {
    float w = logoW(), h = w / d->logoAspecto, y = logoY();
    if (h > logoH()) { h = logoH(); w = h * d->logoAspecto; }
    if (vitrineAtiva) y += logoH() - h;
    *onde = (GfxRect){ colX(), y, w, h };
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ colX(), y, w, h }, d->logo, d->logoMarca ? GFX_MARCA : GFX_TEXTO,
             0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    return;
  }
  // rMVS2: sem logo, o titulo em $txt-hero na base da caixa do logo.
  if (d->titulo && d->titulo[0]) {
    TxtEstilo est = DH_TXT(HERO);
    float caixa = DH_CAIXA(NV_TXT_HERO_SIZE);
    TxtLinha l = txt_linha_corta_bruta(est, d->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, logoW());
    float y = logoY() + logoH() - caixa + (caixa - (float)l.h) * 0.5f;
    txt_tracking(est, d->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), colX(), y, a,
                 (float)NV_TRACKING_FLOW00_HERO);
  }
}

static void metaLinha(const DetHeroDados *d, float a, float my) {
  float caixa = DH_CAIXA(vitrineAtiva ? 26 : NV_TXT_BODY_L_SIZE), x = colX();
  x += textoEm(vitrineAtiva ? TXT_CB_22M : DH_TXT(BODY_L), d->meta, NV_C_GLASS_FG_88, x, my, caixa,
               logoW() * 2.0f, a);
  if (vitrineAtiva && d->notas) {
    int i;
    if (d->meta && d->meta[0] && d->notas->n) x += (float)NV_SP_ITEMS;
    for (i = 0; i < d->notas->n; i++) {
      const int f = d->notas->fonte[i], cru = d->notas->cru[i];
      if (i) x += (float)NV_SP_ITEMS;
      if (f == EX_TMDB) {
        // CB-01 (OtT0u): "TMDB" 22/600 em placa clara de 31 (raio 8), nota 22/600.
        char nt[16];
        GfxRect selo = { x, my, (float)txt_largura(TXT_CB_22B, "TMDB") + 2.0f * (float)NV_SP_IN_BADGE, caixa };
        badge_nota_texto(nt, sizeof nt, nf_norm100(f, cru));
        corRet(selo, (float)NV_R_BADGE, NV_C_GLASS_FG_88, a);
        textoEm(TXT_CB_22B, "TMDB", NV_C_GLASS_BG, selo.x + (float)NV_SP_IN_BADGE, my, caixa, selo.w, a);
        x += selo.w + (float)NV_SP_IN_BADGE;
        x += textoEm(TXT_CB_22B, nt, NV_C_GLASS_FG, x, my, caixa, logoW(), a);
      } else x += notasui_item_destaque(f, cru, x, my + caixa * 0.5f, a);
    }
  } else if (d->imdb && d->imdb[0]) {
    TxtEstilo est = DH_TXT(CAPTION_STRONG);
    float cs = DH_CAIXA(NV_TXT_CAPTION_STRONG_SIZE);
    GfxRect selo;
    if (d->meta && d->meta[0]) x += (float)NV_SP_ITEMS;
    selo.w = (float)txt_largura(est, "IMDb") + 2.0f * (float)NV_SP_IN_BADGE;
    selo.h = cs + 2.0f * DH_SELO_PAD_V;
    selo.x = x;
    selo.y = my + (caixa - selo.h) * 0.5f;
    corRet(selo, (float)NV_R_BADGE, NV_C_STATUS_YELLOW, a);
    textoEm(est, "IMDb", NV_C_GLASS_BG, selo.x + (float)NV_SP_IN_BADGE, selo.y, selo.h, selo.w, a);
    x += selo.w + (float)NV_SP_IN_BADGE;
    x += textoEm(vitrineAtiva ? TXT_CB_22B : est, d->imdb, vitrineAtiva ? NV_C_GLASS_FG : NV_C_GLASS_FG_88,
                 x, my, caixa, logoW(), a);
  }
  // OS SERVIDORES QUE TEM A OBRA (Plex, Jellyfin, Emby), que o hero antigo
  // mostrava em capsulas: marca e nome no fim da meta. A escolha das fontes de
  // cada um fica no "..." (detmais.h, DMAIS_PLEX..DMAIS_EMBY).
  { static const char *const NOME[] = { "Plex", "Jellyfin", "Emby" };
    static const char *const MARCA[] = { "../marcas/plex", "../marcas/jellyfin", "../marcas/emby" };
    TxtEstilo est = vitrineAtiva ? TXT_CB_22B : DH_TXT(BODY_L);
    int p;
    for (p = 0; p < 3; p++) if (d->servidores & (1 << p)) {
      if (x > colX()) x += (float)NV_SP_ITEMS;
      gfx_icone((GfxRect){ x, my + (caixa - DHV_SRV_ICONE) * 0.5f, DHV_SRV_ICONE, DHV_SRV_ICONE },
                MARCA[p], GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG) * a);
      x += DHV_SRV_ICONE + (float)NV_SP_IN_BADGE;
      x += textoEm(est, NOME[p], NV_C_GLASS_FG_88, x, my, caixa, logoW(), a);
    } }
}

static void metaSala(const DetHeroDados *d, float a) {
  const int anterior = vitrineAtiva;
  vitrineAtiva = 1;
  metaLinha(d, a, 610);
  vitrineAtiva = anterior;
}
void dethero_meta_sala(const char *meta, const char *tmdb, const char *imdb, float a) {
  const DetHeroDados d = { .meta = meta, .tmdb = tmdb, .imdb = imdb };
  metaSala(&d, a);
}
void dethero_meta_sala_notas(const char *meta, const NotasPlano *notas, float a) {
  const DetHeroDados d = { .meta = meta, .notas = notas };
  metaSala(&d, a);
}

static void etiqueta(const char *s, float x, float a) {
  if (vitrineAtiva) {
    // CB-19 (T6Sdw): pilula $glass-island com desfoque, nome em 26/600.
    GfxRect p;
    if (!s || !s[0] || a <= 0.002f) return;
    p.w = (float)txt_largura(TXT_CB_22B, s) + 2.0f * DHV_ETIQ_PAD;
    p.h = DHV_ETIQ_H;
    p.x = x - DH_ETIQ_GAP + DHV_ETIQ_GAP;
    p.y = acoesY() + DHV_ETIQ_DY;
    if (ajustes_vidro()) gfx_vidro_chip(p, 0.5f, 0.0f, a);
    corRet(p, p.h * 0.5f, NV_C_GLASS_ISLAND, a);
    textoEm(TXT_CB_22B, s, NV_C_GLASS_FG, p.x + DHV_ETIQ_PAD, p.y, p.h, p.w, a);
    return;
  }
  TxtEstilo est = DH_TXT(CAPTION_STRONG);
  float cs = DH_CAIXA(NV_TXT_CAPTION_STRONG_SIZE);
  GfxRect p;
  if (!s || !s[0] || a <= 0.002f) return;
  p.w = (float)txt_largura(est, s) + 2.0f * (float)NV_SP_FLOW00_HINT;
  p.h = cs + 2.0f * DH_ETIQ_PAD_V;
  p.x = x;
  p.y = acoesY() + DH_ETIQ_DY;
  corRet(p, p.h * 0.5f, NV_C_GLASS_CHIP, a);
  textoEm(est, s, NV_C_GLASS_FG, p.x + (float)NV_SP_FLOW00_HINT, p.y, p.h, p.w, a);
}

static float ultimoAcoesY, ultimoPrimW, ultimoPrimH, ultimoSalaDy = 106.0f;
static float ultimoCirc[DET_HERO_N];
static int ultimoNCirc;
float dethero_primario_h(void) { return ultimoPrimH; }
static char ultimoPrimRot[160];
static const char *ultimoCircIco[DET_HERO_N];
const char *dethero_primario_rotulo(void) { return ultimoPrimRot; }
const char *dethero_circulo_icone(int k) { return k >= 0 && k < ultimoNCirc ? ultimoCircIco[k] : NULL; }
float dethero_circulo_x(int k) { return k >= 0 && k < ultimoNCirc ? ultimoCirc[k] : -1.0f; }
float dethero_sala_dy(int comProg) {
  float y = ultimoAcoesY > 0 ? ultimoAcoesY - 670.0f : 106.0f, teto = comProg ? 149.0f : 212.0f;
  ultimoSalaDy = y < 0 ? 0 : y > teto ? teto : y;
  return ultimoSalaDy;
}
float dethero_sala_dy_atual(void) { return ultimoSalaDy; }
float dethero_acoes_y(void) { return ultimoAcoesY; }
float dethero_primario_w(void) { return ultimoPrimW; }

void dethero_desenhar(const DetHeroDados *d, float a, DetHeroSaida *out) {
  DetHeroSaida s;
  float fimLinha;
  int i;
  if (!d) return;
  heroVisto = d->visto;
  vitrineLinhas = 0.0f;
  if (d->vitrine) sinopseCortada = 0;
  if (d->vitrine && d->sinopse && d->sinopse[0]) {
    char curta[900];
    int n = 0;
    sinopseCurta(d->sinopse, curta, sizeof curta, &n);
    sinopseCortada = sinopseContar(d->sinopse) > DHV_SIN_LINHAS;
    vitrineLinhas = (float)(DHV_SIN_LINHAS - n) * DHV_SIN_LEAD;
  } else if (d->vitrine) vitrineLinhas = (float)DHV_SIN_LINHAS * DHV_SIN_LEAD;
  { static Uint32 tick;
    Uint32 ag = SDL_GetTicks();
    float alvo = (d->vitrine && !(d->progresso && d->progresso[0])) ? DHV_SEM_PROG : 0.0f;
    float dt = tick ? (float)(Uint32)(ag - tick) : 1000.0f;
    tick = ag;
    // Primeiro quadro (ou pagina nova depois de muito tempo): no lugar, sem viagem.
    if (dt > 250.0f || ajustes_animacoes_reduzidas()) vitrineDesce = alvo;
    else {
      vitrineDesce += (alvo - vitrineDesce) * (1.0f - expf(-(float)NV_MOTION_GLIDE_W * dt * 0.001f));
      if (fabsf(alvo - vitrineDesce) < 0.5f) vitrineDesce = alvo;
    } }
  dethero_medir(d, &s);
  if (out) *out = s;
  ultimoAcoesY = acoesY(); ultimoPrimW = s.botao[DET_HERO_CONTINUAR].w; ultimoPrimH = s.botao[DET_HERO_CONTINUAR].h;
  ultimoNCirc = 0;
  for (i = 0; i < DET_HERO_N; i++) if (i != DET_HERO_CONTINUAR && s.botao[i].w > 0.0f) { ultimoCircIco[ultimoNCirc] = iconeAcao(i, d->salvo); ultimoCirc[ultimoNCirc++] = s.botao[i].x; }
  snprintf(ultimoPrimRot, sizeof ultimoPrimRot, "%s", d->primario ? d->primario : "");
  if (a <= 0.002f) return;
  fimLinha = colX();
  logo(d, a, &s.logo);
  metaLinha(d, a, metaY());
  for (i = 0; i < DET_HERO_N; i++) {
    GfxRect r = s.botao[i];
    if (r.w <= 0.0f) continue;
    fimLinha = r.x + r.w;
    if (i == DET_HERO_MAIS && d->maisOculto) continue;
    // Cinema B: a luz vem do foco vivo, para o botao subir e assentar com a mola dele.
    static const char dono;
    dethero_botao(r, i, d->primario, d->salvo, vitrineAtiva ? foco_vivo(&dono, i, i == d->focoEtiqueta) : d->foco[i], a);
  }
  { // M-11: a etiqueta sai (rampa curta), troca o nome e entra deslizando 10 px
    // a partir dos botoes. Movimento reduzido e os outros estilos: troca seca.
    static int mostra = -1;
    static float k;
    static Uint32 tick;
    Uint32 ag = SDL_GetTicks();
    float dt = tick ? (float)(Uint32)(ag - tick) * 0.001f : 1.0f;
    int alvo = (d->focoEtiqueta > DET_HERO_CONTINUAR && d->focoEtiqueta < DET_HERO_N &&
                s.botao[d->focoEtiqueta].w > 0.0f && !d->maisOculto) ? d->focoEtiqueta : -1;
    tick = ag;
    if (!vitrineAtiva || ajustes_animacoes_reduzidas() || dt > 0.25f) { mostra = alvo; k = 1.0f; }
    else if (mostra != alvo) {
      k = anim_rampa(k, 0.0f, dt, 70.0f);
      if (k <= 0.001f || mostra < 0) { mostra = alvo; k = 0.0f; }
    } else k = anim_rampa(k, 1.0f, dt, 180.0f);
    if (mostra >= 0 && d->etiqueta[mostra]) {
      float e = anim_saida(k);
      etiqueta(d->etiqueta[mostra], fimLinha + DH_ETIQ_GAP - 10.0f * (1.0f - e), a * e);
    } }
  // STAGE (iqYfG): o andamento do episodio e o chip grudado no primario —
  // vidro $glass-seg com o rotulo curto, no lugar da linha de progresso.
  if (d->chipEp && d->chipEp[0] && s.botao[DET_HERO_CONTINUAR].w > 0.0f) {
    GfxRect prim = s.botao[DET_HERO_CONTINUAR];
    TxtEstilo est = DH_TXT(LABEL);
    TxtLinha cl = txt_linha_corta_bruta(est, d->chipEp, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 320.0f);
    GfxRect pilula = { prim.x + prim.w + 4.0f, prim.y, cl.w + 2.0f * (float)NV_SP_BLOCKS, prim.h };
    corRet(pilula, pilula.h * 0.5f, NV_C_GLASS_SEG, a);
    txt_desenhar_alpha(cl, pilula.x + (float)NV_SP_BLOCKS, pilula.y + (pilula.h - (float)cl.h) * 0.5f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_88));
  }
  if (vitrineAtiva && d->progresso && d->progresso[0]) {
    // CB-01: "T2:E4 · Vale da aflição" a esquerda, "27 min restantes" a direita.
    float caixa = DH_CAIXA(26), dw = 0.0f;
    if (d->progressoDir && d->progressoDir[0]) {
      dw = (float)txt_largura(TXT_CB_22M, d->progressoDir);
      textoEm(TXT_CB_22M, d->progressoDir, NV_C_GLASS_FG_88, colX() + trilhoW() - dw, progY(), caixa,
              dw + 2.0f, a);
    }
    textoEm(TXT_CB_22B, d->progresso, NV_C_GLASS_FG, colX(), progY(), caixa,
            trilhoW() - dw - (dw > 0.0f ? 24.0f : 0.0f), a);
    if (d->progressoPct >= 0.0f) {
      GfxRect t = { colX(), trilhoY(), trilhoW(), trilhoH() };
      float p = anim_clamp(d->progressoPct, 0.0f, 1.0f), ar, ag, ab;
      corRet(t, t.h * 0.5f, NV_C_EO_PROGRESS_TRACK, a);
      // $accent-title: a cor de destaque do app (da arte com "Da arte").
      ajustes_acento(&ar, &ag, &ab);
      s.trilho = t; s.trilhoCor[0] = ar; s.trilhoCor[1] = ag; s.trilhoCor[2] = ab;
      if (p > 0.0f) { t.w *= p; gfx_cor(t, 0.5f, ar, ag, ab, a); }
    }
  } else if (d->progresso && d->progresso[0]) {
    textoEm(DH_TXT(CAPTION_STRONG), d->progresso, NV_C_GLASS_FG_88, colX(), progY(),
            DH_CAIXA(NV_TXT_CAPTION_STRONG_SIZE), sinW(), a);
    if (d->progressoPct >= 0.0f) {
      GfxRect t = { colX(), trilhoY(), trilhoW(), DH_TRILHO_H };
      float p = anim_clamp(d->progressoPct, 0.0f, 1.0f);
      s.trilho = t;
      s.trilhoCor[0] = GFX_TOK_R(NV_C_GLASS_FG); s.trilhoCor[1] = GFX_TOK_G(NV_C_GLASS_FG);
      s.trilhoCor[2] = GFX_TOK_B(NV_C_GLASS_FG);
      corRet(t, DH_TRILHO_H * 0.5f, NV_C_GLASS_FG_32, a);
      if (p > 0.0f) { t.w *= p; corRet(t, DH_TRILHO_H * 0.5f, NV_C_GLASS_FG, a); }
    }
  }
  if (vitrineAtiva && d->sinopse && d->sinopse[0]) {
    char curta[900];
    sinopseCurta(d->sinopse, curta, sizeof curta, NULL);
    txt_bloco_corta_bruto(TXT_CB_22R, curta, GFX_TOK_BYTES(NV_C_GLASS_FG_88), colX(), sinY(),
                          sinW(), sinLead(), a * GFX_TOK_A(NV_C_GLASS_FG_88), DHV_SIN_LINHAS);
  }
  else if (d->sinopse && d->sinopse[0])
    txt_bloco_corta_bruto(DH_TXT(BODY), d->sinopse, GFX_TOK_BYTES(NV_C_GLASS_FG_88), colX(), sinY(),
                          sinW(), sinLead(), a * GFX_TOK_A(NV_C_GLASS_FG_88), DH_SIN_LINHAS);
  if (out) *out = s;
}

// ---------------------------------------------------------------- painel

void dethero_veu_modal(float a) {
  if (a <= 0.002f) return;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL),
          DH_VEU_MODAL * a);
}

void dethero_painel(GfxRect r, float a) {
  if (a <= 0.002f) return;
  sombra(r, (float)NV_R_CONTAINER, DH_PAINEL_DY, DH_PAINEL_BLUR, GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
         GFX_TOK_A(NV_C_FLOW00_SHADOW) * a);
  corRet(r, (float)NV_R_CONTAINER, NV_C_GLASS_TINTA, a);
  aro(r, (float)NV_R_CONTAINER, NV_C_GLASS_ROW_FOCUS, a);
}

float dethero_kicker(float x, float y, const char *s, float a) {
  char caps[256];
  TxtEstilo est = DH_TXT(LABEL_S);
  float caixa = DH_CAIXA(NV_TXT_LABEL_S_SIZE);
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  idioma_maiusc_em(ajustes_idioma(), caps, sizeof caps, s);
  if (a > 0.002f) {
    l = txt_linha_bruta(est, caps, GFX_TOK_BYTES(NV_C_GLASS_FG_62), 255);
    txt_tracking(est, caps, GFX_TOK_BYTES(NV_C_GLASS_FG_62), x, y + (caixa - (float)l.h) * 0.5f,
                 a * GFX_TOK_A(NV_C_GLASS_FG_62), (float)NV_TRACKING_FLOW00_KICKER);
  }
  return caixa;
}

float dethero_linha(int corpo, int peso, unsigned cor, float x, float y, float larg,
                    const char *s, float a) {
  float caixa = DH_CAIXA(corpo);
  if (a > 0.002f) textoEm(txt_papel(corpo, peso), s, cor, x, y, caixa, larg, a);
  return caixa;
}

float dethero_paragrafo(int corpo, int peso, unsigned cor, float x, float y, float larg,
                        float lead, const char *s, int maxLinhas, float a) {
  if (!s || !s[0]) return 0.0f;
  return txt_bloco_corta_bruto(txt_papel(corpo, peso), s, GFX_TOK_BYTES(cor), x, y, larg,
                               (float)corpo * lead, a * GFX_TOK_A(cor), maxLinhas);
}

float dethero_pilula(GfxRect r, const char *icone, const char *rot, float k, float a) {
  TxtEstilo est = DH_TXT(LABEL);
  float tw = rot && rot[0] ? (float)txt_largura(est, rot) : 0.0f;
  float iw = icone ? DH_ICONE_PRIM + (float)NV_SP_BUTTONS : 0.0f;
  float w = 2.0f * (float)NV_SP_FLOW00_INSET + iw + tw;
  unsigned cor = tintaviva(NV_C_GLASS_FG_88, NV_C_GLASS_FG, k);
  float x;
  if (r.w <= 0.0f || a <= 0.002f) return w;
  brilho(r, k, a);
  fundoFoco(r, r.h * 0.5f, k, a);
  x = r.x + (r.w - iw - tw) * 0.5f;
  if (icone) {
    gfx_icone((GfxRect){ x, r.y + (r.h - DH_ICONE_PRIM) * 0.5f, DH_ICONE_PRIM, DH_ICONE_PRIM },
              icone, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
    x += iw;
  }
  textoEm(est, rot, cor, x, r.y, r.h, tw + 1.0f, a);
  return w;
}

float dethero_dica_altura(void) {
  return DH_CAIXA(NV_TXT_CAPTION_STRONG_SIZE) + 2.0f * DH_TECLA_PAD_V;
}

// Triangulo cheio (GFX_PLAY aponta para a direita) girado para `rad`.
static void seta(float cx, float cy, float rad, float a) {
  GfxRect t = { cx - DH_SETA_W * 0.5f, cy - DH_SETA_H * 0.5f, DH_SETA_W, DH_SETA_H };
  if (rad != 0.0f) gfx_girar(rad, cx, cy);
  gfx_rect(t, 0, GFX_PLAY, 0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG) * a);
  if (rad != 0.0f) gfx_sem_girar();
}

float dethero_dica(float x, float y, const char *tecla, int setas, const char *texto, float a) {
  TxtEstilo est = DH_TXT(CAPTION_STRONG);
  float h = dethero_dica_altura(), miolo;
  GfxRect c;
  if (setas == DETHERO_TECLA_TEXTO) miolo = tecla ? (float)txt_largura(est, tecla) : 0.0f;
  else miolo = 2.0f * DH_SETA_H + DH_SETA_GAP;
  c = (GfxRect){ x, y, miolo + 2.0f * DH_TECLA_PAD_H, h };
  if (a > 0.002f) {
    corRet(c, (float)NV_R_BADGE, NV_C_GLASS_CHIP, a);
    if (setas == DETHERO_TECLA_TEXTO) textoEm(est, tecla, NV_C_GLASS_FG, c.x + DH_TECLA_PAD_H, y, h, miolo + 1.0f, a);
    else {
      float cx = c.x + DH_TECLA_PAD_H + DH_SETA_H * 0.5f, cy = y + h * 0.5f;
      const float meia = (float)M_PI * 0.5f;
      seta(cx, cy, setas == DETHERO_SETAS_LADO ? (float)M_PI : -meia, a);
      seta(cx + DH_SETA_H + DH_SETA_GAP, cy, setas == DETHERO_SETAS_LADO ? 0.0f : meia, a);
    }
  }
  x = c.x + c.w + (float)NV_SP_IN_BADGE;
  if (texto && texto[0]) {
    float w = a > 0.002f ? textoEm(est, texto, NV_C_GLASS_FG_62, x, y, h, NV_TELA_W, a)
                         : (float)txt_largura(est, texto);
    x += w;
  }
  return x - c.x;
}

// ---------------------------------------------------------------- reacao de hoje

// notaOkArmado: a tecla fisica (okgesto_id) do OK descido AQUI; notaOkItem o
// item focado nesse KEYDOWN (e o que o KEYUP grava).
static int notaAberta, notaFoco, notaOkArmado, notaOkItem;
static char notaChave[48], notaImdb[32];
static GfxRect notaAncora;

int dethero_nota_valor(int item) {
  return item == DETHERO_NOTA_AMEI ? DH_NOTA_AMEI : item == DETHERO_NOTA_CURTI ? DH_NOTA_CURTI
       : item == DETHERO_NOTA_NAO ? DH_NOTA_NAO : 0;
}
int dethero_nota_item(int nota) {
  if (nota >= 9 || nota <= 0) return DETHERO_NOTA_AMEI;   // sem nota: Loved (BExHu)
  return nota >= 6 ? DETHERO_NOTA_CURTI : DETHERO_NOTA_NAO;
}
void dethero_nota_abrir(const char *chave, const char *imdb, GfxRect ancora) {
  snprintf(notaChave, sizeof notaChave, "%s", chave ? chave : "");
  snprintf(notaImdb, sizeof notaImdb, "%s", imdb ? imdb : "");
  notaAncora = ancora;
  notaAberta = notaChave[0] != 0;
  notaFoco = dethero_nota_item(notaAberta ? reacao_nota(notaChave) : 0);
  notaOkArmado = 0;
}
void dethero_nota_fechar(void) { notaAberta = 0; notaOkArmado = 0; }
void dethero_nota_soltar_ok(void) { notaOkArmado = 0; }
int dethero_nota_aberta(void) { return notaAberta; }
int dethero_nota_foco(void) { return notaFoco; }

int dethero_nota_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!notaAberta) return 0;
  k = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP ? e->key.keysym.sym : 0;
  if (e->type == SDL_KEYUP && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    // So o OK descido AQUI conta: o KEYUP do OK que abriu o painel nao grava.
    if (!notaOkArmado || okgesto_id(e) != notaOkArmado) return 0;
    notaOkArmado = 0;
    notaFoco = notaOkItem;
    if (notaFoco == DETHERO_NOTA_SINO) {
      if (notaImdb[0]) agenda_alternar_lembrete(notaImdb);
      return 0;
    }
    reacao_nota_definir(notaChave, dethero_nota_valor(notaFoco));
    dethero_nota_fechar();
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 0;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!notaOkArmado && !e->key.repeat) { notaOkArmado = okgesto_id(e); notaOkItem = notaFoco; }
  } else if (notaOkArmado && (k == SDLK_LEFT || k == SDLK_RIGHT)) return 0;   // o OK descido segura o item
  else if (k == SDLK_LEFT) notaFoco = det_mover(notaFoco, DETHERO_NOTA_N, -1);
  else if (k == SDLK_RIGHT) notaFoco = det_mover(notaFoco, DETHERO_NOTA_N, 1);
  else if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
           e->key.keysym.scancode == NV_SCANCODE_BACK) dethero_nota_fechar();
  return 0;
}

static void notaPtr(int item, int b) { (void)b; if (notaAberta) notaFoco = item; }

void dethero_nota_desenhar(const DetHeroNota *n, float a) {
  static const char *const rot[DETHERO_NOTA_SINO] = { "Amei", "Curti", "Não é para mim" };
  static const char *const ico[DETHERO_NOTA_N] = { "aj_heart", "aj_thumbs-up", "aj_thumbs-down", "aj_bell" };
  float pad = (float)NV_SP_COLUMNS, gap = (float)NV_SP_ITEMS, y, x, in, hNota;
  const char *nota = i18n("Sua reação aparece como “Você” em Nota. Voltar fecha sem salvar.");
  GfxRect p, r;
  int i;
  if (!notaAberta || !n || a <= 0.002f) return;
  in = DH_NOTA_W - 2.0f * pad;
  hNota = dethero_paragrafo(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, 0, 0, in,
                            DH_LEAD_AUTO, nota, 2, 0.0f);
  p.x = notaAncora.x + notaAncora.w + DH_NOTA_CONECTOR;
  p.y = notaAncora.y - (DH_ACOES_Y - DH_NOTA_Y);
  if (p.y < (float)NV_SP_COLUMNS) p.y = (float)NV_SP_COLUMNS;
  p.w = DH_NOTA_W;
  p.h = pad + DH_CAIXA(NV_TXT_LABEL_S_SIZE) + gap + DH_CAIXA(NV_TXT_TITLE_SIZE) + gap + DH_BOTAO +
        gap + hNota + pad;
  if (p.x + p.w > NV_TELA_W - (float)NV_SP_COLUMNS) p.x = NV_TELA_W - (float)NV_SP_COLUMNS - p.w;
  dethero_veu_modal(a);
  // O circular do Rate fica em foco ACIMA do veu, ligado ao painel.
  dethero_botao(notaAncora, DET_HERO_NOTA, NULL, 0, 1.0f, a);
  corRet((GfxRect){ notaAncora.x + notaAncora.w, notaAncora.y + (notaAncora.h - DH_NOTA_CONECTOR_H) * 0.5f,
                    p.x - notaAncora.x - notaAncora.w, DH_NOTA_CONECTOR_H },
         0.0f, NV_C_GLASS_DIVIDER, a);
  ponteiro_camada();
  dethero_painel(p, a);
  x = p.x + pad; y = p.y + pad;
  y += dethero_kicker(x, y, n->kicker, a) + gap;
  y += dethero_linha(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, NV_C_GLASS_FG, x, y, in, n->pergunta, a) + gap;
  for (i = 0; i < DETHERO_NOTA_N; i++) {
    float k = i == notaFoco ? 1.0f : 0.0f;
    if (i == DETHERO_NOTA_SINO) {
      r = (GfxRect){ x, y, DH_BOTAO, DH_BOTAO };
      brilho(r, k, a);
      fundoFoco(r, r.h * 0.5f, k, a);
      gfx_icone((GfxRect){ r.x + (r.w - DH_ICONE_CIRC) * 0.5f, r.y + (r.h - DH_ICONE_CIRC) * 0.5f,
                           DH_ICONE_CIRC, DH_ICONE_CIRC },
                ico[i], GFX_TOK_RGB(NV_C_GLASS_FG), (n->sinoLigado ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_88)) * a);
    } else {
      const char *s = i18n(rot[i]);
      r = (GfxRect){ x, y, dethero_pilula((GfxRect){0}, ico[i], s, 0, 0), DH_BOTAO };
      dethero_pilula(r, ico[i], s, k, a);
    }
    ponteiro_alvo(r.x, r.y, r.w, r.h, notaPtr, NULL, i, 0);
    x += r.w + gap;
  }
  y += DH_BOTAO + gap;
  dethero_paragrafo(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, p.x + pad, y, in,
                    DH_LEAD_AUTO, nota, 2, a);
}

// ---------------------------------------------------------------- trailer (ZnzeM)

#define DH_TR_VEU_TOPO_H  260.0f
#define DH_TR_VEU_BASE_Y  740.0f
#define DH_TR_TITULO_Y    72.0f
#define DH_TR_CONTROLES_Y 900.0f
#define DH_TR_CONTROLES_W 1680.0f
#define DH_TR_TRILHO_H    6.0f

void dethero_tempo(char *buf, size_t cap, double seg) {
  long t = seg > 0.0 && seg == seg ? (long)(seg + 0.5) : 0;
  if (t >= 3600) snprintf(buf, cap, "%ld:%02ld:%02ld", t / 3600, (t / 60) % 60, t % 60);
  else snprintf(buf, cap, "%ld:%02ld", t / 60, t % 60);
}

void dethero_trailer_moldura(const DetHeroTrailer *t, float a) {
  const float w = NV_TELA_W, h = NV_TELA_H, gap = (float)NV_SP_ITEMS;
  const float cs = DH_CAIXA(NV_TXT_CAPTION_STRONG_SIZE);
  TxtEstilo cap = DH_TXT(CAPTION_STRONG);
  char kick[160], caps[192], conta[64], t1[24], t2[24];
  float x = DH_X, y;
  if (!t || a <= 0.002f) return;
  veuFaixa((GfxRect){ 0, 0, w, DH_TR_VEU_TOPO_H }, 1, NV_C_FLOW00_HERO_SCRIM_90,
           GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_90), 0.0f, a);
  veuFaixa((GfxRect){ 0, DH_TR_VEU_BASE_Y + dy(), w, h - DH_TR_VEU_BASE_Y - dy() }, 0, NV_C_FLOW00_HERO_SCRIM_95,
           GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95), 0.0f, a);
  // Kicker: serie · Trailer k of n, em maiusculas, sem tracking.
  conta[0] = 0;
  if (t->n > 0) snprintf(conta, sizeof conta, i18n("Trailer %d de %d"), t->k, t->n);
  snprintf(kick, sizeof kick, "%s%s%s", t->serie ? t->serie : "",
           t->serie && t->serie[0] && conta[0] ? " · " : "", conta);
  idioma_maiusc_em(ajustes_idioma(), caps, sizeof caps, kick);
  y = DH_TR_TITULO_Y;
  y += dethero_linha(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT, NV_C_GLASS_FG_62, x, y,
                     DH_TR_CONTROLES_W, caps, a) + (float)NV_SP_IN_BADGE;
  dethero_linha(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, NV_C_GLASS_FG, x, y, DH_TR_CONTROLES_W,
                t->nome, a);
  // Progresso: tempo · trilho · duracao numa linha de 1680.
  y = DH_TR_CONTROLES_Y + dy();
  if (t->dur > 0.0) {
    float p = (float)(t->pos / t->dur), w1, w2;
    GfxRect tr;
    dethero_tempo(t1, sizeof t1, t->pos);
    dethero_tempo(t2, sizeof t2, t->dur);
    w1 = textoEm(cap, t1, NV_C_GLASS_FG, x, y, cs, DH_TR_CONTROLES_W, a);
    w2 = (float)txt_largura(cap, t2);
    textoEm(cap, t2, NV_C_GLASS_FG_62, x + DH_TR_CONTROLES_W - w2, y, cs, w2 + 1.0f, a);
    tr = (GfxRect){ x + w1 + gap, y + (cs - DH_TR_TRILHO_H) * 0.5f,
                    DH_TR_CONTROLES_W - w1 - w2 - 2.0f * gap, DH_TR_TRILHO_H };
    corRet(tr, DH_TR_TRILHO_H * 0.5f, NV_C_GLASS_FG_32, a);
    p = anim_clamp(p, 0.0f, 1.0f);
    if (p > 0.0f) { tr.w *= p; corRet(tr, DH_TR_TRILHO_H * 0.5f, NV_C_GLASS_FG, a); }
  }
  y += cs + gap;
  x += dethero_dica(x, y, i18n("OK"), DETHERO_TECLA_TEXTO, i18n(t->pausado ? "Reproduzir" : "Pausar"), a) + gap;
  x += dethero_dica(x, y, NULL, DETHERO_SETAS_LADO, i18n("Avançar/voltar 10 s"), a) + gap;
  dethero_dica(x, y, i18n("Voltar"), DETHERO_TECLA_TEXTO, i18n("Fechar e voltar ao Trailer"), a);
}
