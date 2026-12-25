#include "modal21.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "layout.h"
#include "movfoco.h"
#include "relogiocap.h"
#include "okgesto.h"
#include "text.h"
#include <math.h>
#include <string.h>

static int teclaVoltarM21(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
         (int)e->key.keysym.scancode == NV_SCANCODE_BACK;
}

float modal21_botao_largura(const char *rotulo, const char *icone) {
  float txtW = 0.0f;
  if (rotulo && rotulo[0]) {
    TxtLinha l = txt_linha(TXT_PAPEL_BODY_L_STRONG, rotulo, 255, 255, 255, 255);
    txtW = (float)l.w;
  }
  float w = txtW + MODAL21_BOTAO_PAD_X * 2.0f;
  if (icone && icone[0])
    w += MODAL21_BOTAO_ICONE + (txtW > 0.0f ? MODAL21_BOTAO_ICONE_GAP : 0.0f);
  return w;
}

// Cada botao e reconhecido pelo rotulo: o chamador so sabe quem esta focado agora, e a
// placa acende e apaga no lugar. Rotulo repetido no mesmo quadro e outro botao (a ordem
// de desenho os separa).
static int botaoItem(const char *rotulo, const char *icone) {
  static struct { unsigned h, q; int n; } rep[24];
  unsigned h = 2166136261u;
  for (const char *c = rotulo; c && *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
  for (const char *c = icone; c && *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
  int livre = 0, n = 0, i;
  for (i = 0; i < 24; i++) {
    if (rep[i].n && rep[i].h == h && rep[i].q == anim_quadro_id) { n = rep[i].n++; break; }
    if (rep[i].q != anim_quadro_id) livre = i;
  }
  if (i == 24) { rep[livre].h = h; rep[livre].q = anim_quadro_id; rep[livre].n = 1; }
  return (int)((h ^ ((unsigned)n * 40503u)) & 0x7fffffffu);
}

// A LINHA DE BOTOES (movfoco.h) para quem so conhece um botao por vez: o botao em foco
// cresce, sobe, chega do lado da seta e afunda no OK; os da mesma linha abrem espaco.
// So muda o desenho: o retangulo de quem chama (toque, medida) continua o de repouso.
static struct { const void *dono; GfxRect r; int item; float f, forma, vel, lado, ladoV; unsigned toque, q; } botaoUlt;
static MovPose botaoPoseUlt = { 1.0f, 0.0f, 0.0f };   // a do ultimo desenhado: o fio do P6 vai junto

static MovPose botaoPose(const void *dono, GfxRect r, int item, int focado, float *luz) {
  enum { VIZ = 12 };
  static struct { const void *dono; int item; float x, y, forma; unsigned q; } viz[VIZ];
  MovPose p = { 1.0f, 0.0f, 0.0f };
  int novo, i, vaga = 0;
  *luz = modal21_foco(dono, item, focado);
  FocoVivo *e = foco_vivo_acha(dono, item, &novo);
  if (focado) {
    int perto = botaoUlt.dono == dono && botaoUlt.q && anim_quadro_id - botaoUlt.q <= 2u;
    if (perto && item != botaoUlt.item) {
      if (fabsf(r.x - botaoUlt.r.x) < 1.0f && fabsf(r.y - botaoUlt.r.y) < 1.0f) {
        // O botao aceso so trocou de rotulo (Reproduzir, Pausar): a placa fica acesa, no
        // tamanho em que estava, e o toque termina.
        if (e->v < botaoUlt.f) {
          *luz = e->v = botaoUlt.f;
          e->forma = botaoUlt.forma; e->vel = botaoUlt.vel; e->toque = botaoUlt.toque;
        }
      } else if (e->forma < 0.5f && fabsf(r.y - botaoUlt.r.y) < r.h * 0.5f) {
        botaoUlt.lado = r.x > botaoUlt.r.x ? -MOVF_LADO_PX : MOVF_LADO_PX;
        botaoUlt.ladoV = 0.0f;
      }
    }
    if (botaoUlt.q != anim_quadro_id)
      botaoUlt.lado = anim_dt_quadro > 0.0f
        ? mov_mola_assenta(&botaoUlt.ladoV, botaoUlt.lado, 0.0f, anim_dt_quadro, MOVF_LADO_W, MOVF_LADO_Z) : 0.0f;
    botaoUlt.dono = dono; botaoUlt.r = r; botaoUlt.item = item; botaoUlt.q = anim_quadro_id;
    botaoUlt.f = e->v; botaoUlt.forma = e->forma; botaoUlt.vel = e->vel; botaoUlt.toque = e->toque;
  }
  for (i = 0; i < VIZ; i++) {
    if (viz[i].dono == dono && viz[i].item == item) { vaga = i; break; }
    if (anim_quadro_id - viz[i].q > anim_quadro_id - viz[vaga].q) vaga = i;
  }
  viz[vaga].dono = dono; viz[vaga].item = item; viz[vaga].q = anim_quadro_id;
  viz[vaga].x = r.x; viz[vaga].y = r.y; viz[vaga].forma = e->forma;
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) return p;
  p.s = (1.0f + ((r.w <= r.h * 1.2f ? MOVF_CIRCULO : MOVF_BOTAO) - 1.0f) * e->forma) * foco_vivo_toque(dono, item, focado);
  p.dy = -MOVF_SOBE_PX * e->forma;
  if (focado) p.dx = botaoUlt.lado;
  for (i = 0; i < VIZ; i++)
    if (i != vaga && viz[i].dono == dono && viz[i].forma != 0.0f && anim_quadro_id - viz[i].q <= 1u &&
        fabsf(viz[i].y - r.y) < r.h * 0.5f)
      p.dx += (r.x > viz[i].x ? MOVF_VIZ_PX : -MOVF_VIZ_PX) * viz[i].forma;
  return p;
}

void modal21_botao_borda(int dir) {
  // Tecla presa: um impulso por vez, nao soma.
  if (!anim_politica_reduzida && botaoUlt.lado * (float)dir <= 2.0f) botaoUlt.ladoV = (float)dir * MOVF_BORDA_V;
}

static float botaoPintar(GfxRect r, const char *rotulo, const char *icone, float f, int estilo, float a);

float modal21_botao(GfxRect r, const char *rotulo, const char *icone,
                    int focado, int estilo, float a) {
  static char dono;
  int aceso = focado && estilo != MODAL21_BTN_DESABILITADO;
  float f;
  if (r.h <= 0.0f) r.h = MODAL21_BOTAO_H;
  if (r.w <= 0.0f) r.w = modal21_botao_largura(rotulo, icone);
  botaoPoseUlt = botaoPose(&dono, r, botaoItem(rotulo, icone), aceso, &f);
  if (a <= 0.002f) return r.w;
  GfxTransforma ant = movfoco_ini(r, botaoPoseUlt);
  botaoPintar(r, rotulo, icone, f, estilo, a);
  movfoco_fim(ant);
  return r.w;
}

float modal21_botao_f(GfxRect r, const char *rotulo, const char *icone,
                      float f, int estilo, float a) {
  static char dono, lido;
  int item = botaoItem(rotulo, icone), novo;
  float luz;
  f = estilo == MODAL21_BTN_DESABILITADO ? 0.0f : anim_clamp(f, 0.0f, 1.0f);
  if (r.h <= 0.0f) r.h = MODAL21_BOTAO_H;
  if (r.w <= 0.0f) r.w = modal21_botao_largura(rotulo, icone);
  // Quem ja anima a luz so entrega `f`: subindo (ou cheia) e o botao em foco.
  FocoVivo *u = foco_vivo_acha(&lido, item, &novo);
  int focado = f > 0.999f || (f > 0.0f && (novo || anim_quadro_id - u->q > FOCO_VIVO_VAO ? f > 0.5f : f > u->v));
  u->v = f; u->q = anim_quadro_id;
  botaoPoseUlt = botaoPose(&dono, r, item, focado, &luz);
  if (a <= 0.002f) return r.w;
  GfxTransforma ant = movfoco_ini(r, botaoPoseUlt);
  botaoPintar(r, rotulo, icone, f, estilo, a);
  movfoco_fim(ant);
  return r.w;
}

static float botaoPintar(GfxRect r, const char *rotulo, const char *icone, float f, int estilo, float a) {
  unsigned rep = estilo == MODAL21_BTN_PERIGO ? NV_C_PRESSURE_CRIT
               : estilo == MODAL21_BTN_DESABILITADO ? NV_C_GLASS_FG_38 : NV_C_GLASS_FG;
  unsigned foc = estilo == MODAL21_BTN_FOCO_BRANCO ? NV_C_GLASS_BG : gfx_mat_foco_tinta();
  if (f > 0.002f) {
    if (estilo == MODAL21_BTN_FOCO_BRANCO) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a * f);
    else gfx_material_tv(r, 0.5f, GFX_MAT_FOCO, a * f);
  }
  float c[3], cr[3] = { GFX_TOK_RGB(rep) }, cf[3] = { GFX_TOK_RGB(foc) };
  for (int i = 0; i < 3; i++) c[i] = anim_mistura(cr[i], cf[i], modal21_tinta(f));
  float alfaTxt = a * anim_mistura(GFX_TOK_A(rep), 1.0f, modal21_tinta(f));

  TxtEstilo est = f > 0.5f ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L;
  int temIc = icone && icone[0];
  float padIc = temIc ? MODAL21_BOTAO_ICONE + MODAL21_BOTAO_ICONE_GAP : 0.0f;
  float maxTxtW = r.w - 24.0f - padIc;
  if (maxTxtW < 16.0f) maxTxtW = 16.0f;
  TxtLinha l = (rotulo && rotulo[0])
    ? txt_linha_corta(est, rotulo, 255, 255, 255, 255, maxTxtW)
    : (TxtLinha){ 0 };
  float conteudoW = (float)l.w;
  if (temIc) conteudoW += MODAL21_BOTAO_ICONE + (l.w > 0 ? MODAL21_BOTAO_ICONE_GAP : 0.0f);
  float cx = r.x + (r.w - conteudoW) * 0.5f;
  if (temIc) {
    gfx_icone((GfxRect){ cx, r.y + (r.h - MODAL21_BOTAO_ICONE) * 0.5f,
                         MODAL21_BOTAO_ICONE, MODAL21_BOTAO_ICONE },
              icone, c[0], c[1], c[2], alfaTxt);
    cx += MODAL21_BOTAO_ICONE + MODAL21_BOTAO_ICONE_GAP;
  }
  if (l.w > 0) txt_desenhar_tom(l, cx, r.y + (r.h - (float)l.h) * 0.5f, c[0], c[1], c[2], alfaTxt);
  return r.w;
}

void modal21_p6_resetar(Modal21P6 *p) {
  if (!p) return;
  p->armado = 0;
  p->armadoEm = 0;
  p->esperandoSoltura = 0;
  p->esperandoSolturaId = 0;
}

int modal21_p6_foco(Modal21P6 *p, int focado) {
  if (!p) return MODAL21_P6_NADA;
  p->focado = focado ? 1 : 0;
  if (!p->focado && p->armado) {
    modal21_p6_resetar(p);
    return MODAL21_P6_DESARMOU;
  }
  return MODAL21_P6_NADA;
}

int modal21_p6_atualizar(Modal21P6 *p, Uint32 agora) {
  if (!p || !p->armado) return MODAL21_P6_NADA;
  if ((Sint32)(agora - p->armadoEm) >= (Sint32)MODAL21_P6_PRAZO_MS) {
    modal21_p6_resetar(p);
    return MODAL21_P6_EXPIROU;
  }
  return MODAL21_P6_NADA;
}

float modal21_p6_fio_frac(const Modal21P6 *p, Uint32 agora, int reduzida) {
  if (!p || !p->armado) return 0.0f;
  Sint32 dec = (Sint32)(agora - p->armadoEm);
  if (dec >= (Sint32)MODAL21_P6_PRAZO_MS) return 0.0f;
  if (reduzida) return 1.0f;
  if (dec <= 0) return 1.0f;
  return 1.0f - (float)dec / (float)MODAL21_P6_PRAZO_MS;
}

int modal21_p6_evento(Modal21P6 *p, const SDL_Event *e, Uint32 agora) {
  if (!p || !e) return MODAL21_P6_NADA;
  if (okgesto_perdeu_foco(e)) {
    p->esperandoSoltura = 0;
    p->esperandoSolturaId = 0;
    return MODAL21_P6_NADA;
  }
  int okId = okgesto_id(e);
  if (!okId) return MODAL21_P6_NADA;
  if (e->type == SDL_KEYUP) {
    if (p->esperandoSoltura && (!p->esperandoSolturaId || p->esperandoSolturaId == okId)) {
      p->esperandoSoltura = 0;
      p->esperandoSolturaId = 0;
    }
    return MODAL21_P6_NADA;
  }
  if (e->type != SDL_KEYDOWN) return MODAL21_P6_NADA;
  if (!p->focado || e->key.repeat || p->esperandoSoltura) return MODAL21_P6_NADA;
  if (modal21_p6_atualizar(p, agora) == MODAL21_P6_EXPIROU || !p->armado) {
    p->armado = 1;
    p->armadoEm = agora;
    p->esperandoSoltura = 1;
    p->esperandoSolturaId = okId;
    return MODAL21_P6_ARMOU;
  }
  p->armado = 0;
  p->armadoEm = 0;
  p->esperandoSoltura = 1;
  p->esperandoSolturaId = okId;
  return MODAL21_P6_CONFIRMOU;
}

float modal21_p6_largura(const char *rotRepouso, const char *rotArmado) {
  float w0 = modal21_botao_largura(rotRepouso, NULL);
  float w1 = modal21_botao_largura(rotArmado, NULL);
  return w0 > w1 ? w0 : w1;
}

void modal21_p6_desenhar(const Modal21P6 *p, GfxRect r, const char *rotRepouso,
                          const char *rotArmado, int focado, Uint32 agora, float a) {
  int armado = p && p->armado && focado &&
               (Sint32)(agora - p->armadoEm) < (Sint32)MODAL21_P6_PRAZO_MS;
  const char *rot = armado ? rotArmado : rotRepouso;
  if (r.h <= 0.0f) r.h = MODAL21_BOTAO_H;
  if (r.w <= 0.0f) r.w = modal21_p6_largura(rotRepouso, rotArmado);
  modal21_botao(r, rot, NULL, focado, MODAL21_BTN_NORMAL, a);
  if (armado && a > 0.002f) {
    int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
    float frac = modal21_p6_fio_frac(p, agora, red);
    float maxW = r.w - 2.0f * MODAL21_P6_FIO_INSET;
    if (frac > 0.0f && maxW > 1.0f) {
      unsigned ink = gfx_mat_foco_tinta();
      GfxRect fio = {
        r.x + MODAL21_P6_FIO_INSET,
        r.y + r.h - MODAL21_P6_FIO_MARGEM - MODAL21_P6_FIO_H,
        maxW * frac,
        MODAL21_P6_FIO_H
      };
      GfxTransforma ant = movfoco_ini(r, botaoPoseUlt);
      gfx_cor(fio, 0.5f, GFX_TOK_RGB(ink), 0.90f * a);
      movfoco_fim(ant);
    }
  }
}

static float bezierComp(float a1, float a2, float u) {
  float inv = 1.0f - u;
  return 3.0f * inv * inv * u * a1 + 3.0f * inv * u * u * a2 + u * u * u;
}

static float bezierDeriv(float a1, float a2, float u) {
  float inv = 1.0f - u;
  return 3.0f * inv * inv * a1 + 6.0f * inv * u * (a2 - a1) + 3.0f * u * u * (1.0f - a2);
}

float modal21_bezier(float x1, float y1, float x2, float y2, float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  float lo = 0.0f, hi = 1.0f, u = t;
  for (int i = 0; i < 6; i++) {
    float x = bezierComp(x1, x2, u) - t;
    if (fabsf(x) < 1e-5f) return bezierComp(y1, y2, u);
    if (x < 0.0f) lo = u; else hi = u;
    float d = bezierDeriv(x1, x2, u);
    if (fabsf(d) < 1e-5f) break;
    float next = u - x / d;
    u = (next > lo && next < hi) ? next : 0.5f * (lo + hi);
  }
  for (int i = 0; i < 12; i++) {
    float x = bezierComp(x1, x2, u);
    if (fabsf(x - t) < 1e-5f) break;
    if (x < t) lo = u; else hi = u;
    u = 0.5f * (lo + hi);
  }
  return bezierComp(y1, y2, u);
}

float modal21_curva_abrir(float t)  { return modal21_bezier(0.16f, 1.0f, 0.30f, 1.0f, t); }
float modal21_curva_fechar(float t) { return modal21_bezier(0.40f, 0.0f, 1.00f, 1.0f, t); }
float modal21_curva_tela(float t)   { return modal21_bezier(0.20f, 0.80f, 0.20f, 1.0f, t); }

_Static_assert((int)MODAL21_CAB_AVATAR == (int)REL_AV && (int)MODAL21_CAB_VAO == (int)REL_GAP && (int)MODAL21_CAB_DIR == (int)REL_PAD,
               "o cabecalho da folha nao e o da capsula");
GfxRect modal21_p5_origem_padrao(void) {
  return (GfxRect){ NV_TELA_W - REL_MARGEM_D - REL_W, REL_TOPO, REL_W, REL_H };   // a capsula do relogio
}

GfxRect modal21_p5_destino_pergunta(float altura) {
  return (GfxRect){
    (NV_TELA_W - MODAL21_PERGUNTA_W) * 0.5f,
    roundf((NV_TELA_H - altura) * 0.5f),
    MODAL21_PERGUNTA_W,
    altura
  };
}

GfxRect modal21_p5_destino_folha(float largura, float altura) {
  float w = largura > 0.0f ? largura : MODAL21_FOLHA_W;
  return (GfxRect){ NV_TELA_W - MODAL21_FOLHA_MARGEM - w, MODAL21_FOLHA_TOPO, w, altura };
}

// Folha e Pergunta andam por mola; a tela cheia e o movimento reduzido, pelo relogio.
static int porMola(const Modal21P5 *m) { return m->forma != MODAL21_FORMA_TELA && !m->reduzida; }
static float alfaDeP(float p) { return anim_clamp((p - 0.6f) / 0.4f, 0.0f, 1.0f); }   // o conteudo entra nos ultimos 40%
// Um passo do trecho atual. Quem termina a folha de uma vez passa um dt grande.
static void molaPasso(Modal21P5 *m, float dt, float w, float z) {
  for (; dt > 0.0f; dt -= 0.05f)
    m->mola = anim_mola_z(&m->molaV, m->mola, 1.0f, dt < 0.05f ? dt : 0.05f, w, z);
}
static GfxRect rectEntre(GfxRect a, GfxRect b, float k) {
  return (GfxRect){ anim_mistura(a.x, b.x, k), anim_mistura(a.y, b.y, k),
                    anim_mistura(a.w, b.w, k), anim_mistura(a.h, b.h, k) };
}

int modal21_p5_abrir(Modal21P5 *m, int forma, GfxRect origem, float rOrigem,
                     GfxRect destino, float rDestino,
                     int origemOculta, int viaOk, int reduzida) {
  if (!m) return 0;
  // Reabrir no meio da saida: a forma volta de onde esta, com a velocidade que tem.
  // As fusoes (tela cheia, movimento reduzido) ainda terminam antes.
  int volta = m->estado == M21_FECHANDO;
  if (volta && (m->reduzida || reduzida || m->snapFechando || forma == MODAL21_FORMA_TELA || !porMola(m))) return 0;
  GfxRect deRect = m->curRect;
  float deRaio = m->curRaio, deP = m->p, deV = -m->molaV * m->revP;   // m->revP: a saida anda em p
  memset(m, 0, sizeof *m);
  if (origem.w <= 0.0f || origem.h <= 0.0f) origem = modal21_p5_origem_padrao();
  if (rOrigem <= 0.0f) rOrigem = origem.h * 0.5f;
  m->forma = forma;
  m->origem = origem;
  m->rOrigem = rOrigem;
  m->destino = destino;
  m->rDestino = rDestino;
  m->origemOculta = origemOculta ? 1 : 0;
  m->reduzida = reduzida ? 1 : 0;
  m->esperandoSolturaAbrir = viaOk ? 1 : 0;
  m->estado = M21_ABRINDO;
  if (m->reduzida) {
    m->durMs = (float)NV_MOTION_FADE_REDUCED_MS;
    m->curRect = destino;
    m->curRaio = rDestino;
    m->p = 1.0f;
    m->formaA = 0.0f;
    m->veuA = 0.0f;
    m->alfaConteudo = 0.0f;
  } else {
    m->durMs = (forma == MODAL21_FORMA_TELA) ? 500.0f : 320.0f;
    m->curRect = origem;
    m->curRaio = rOrigem;
    m->p = 0.0f;
    m->formaA = 1.0f;
    m->veuA = 0.0f;
    m->alfaConteudo = 0.0f;
    if (volta) {
      m->curRect = deRect; m->curRaio = deRaio;
      m->p = m->veuA = deP;
      m->alfaConteudo = alfaDeP(deP);
      m->molaV = deV / fmaxf(1.0f - deP, 0.01f);
    }
    m->iniRect = m->curRect; m->iniRaio = m->curRaio; m->iniP = m->p;
  }
  return 1;
}

#define M21_FIM_P    0.006f                                // falta menos que isto: ja e a capsula
#define M21_SAIR_MS  (7200.0f / (float)NV_MOTION_OUT_W)    // quando MOV_SAIR chega la
int modal21_p5_fechar(Modal21P5 *m) {
  if (!m) return 0;
  if (m->estado == M21_FECHADO || m->estado == M21_FECHANDO) return 0;
  m->revRect = m->curRect;
  m->revRaio = m->curRaio;
  m->revVeu = m->veuA;
  m->revAlfa = m->alfaConteudo;
  m->revFormaA = m->formaA;
  m->revP = m->p;
  m->quadrosLentosSeguidos = 0;
  { float v = m->estado == M21_ABRINDO || m->assentando ? m->molaV * (1.0f - m->iniP) : 0.0f;
    m->mola = 0.0f;
    m->molaV = -v / fmaxf(m->revP, 0.01f);
    m->assentando = 0; }
  if (m->reduzida) {
    float baseA = anim_clamp(m->formaA, 0.0f, 1.0f);
    m->snapFechando = 1;
    m->revAlfa = baseA;
    m->revFormaA = baseA;
    m->revVeu = baseA;
    m->durMs = (float)NV_MOTION_FADE_REDUCED_MS * baseA;
  } else if (m->estado == M21_SNAP_ABRINDO) {
    float baseA = anim_clamp(m->formaA, 0.0f, 1.0f);
    m->snapFechando = 1;
    m->revAlfa = m->alfaConteudo;
    m->revFormaA = baseA;
    m->revVeu = m->veuA;
    m->durMs = (float)NV_MOTION_FADE_REDUCED_MS * baseA;
  } else {
    float frac = (m->estado == M21_ABRINDO) ? m->revP : 1.0f;
    m->snapFechando = 0;
    // Por mola o tempo e so a estimativa de quem some junto (o veu das Opcoes do player).
    m->durMs = porMola(m) ? (frac < M21_FIM_P ? 0.0f : M21_SAIR_MS) : (float)NV_MOTION_EXIT_MS * frac;
  }
  m->tMs = 0.0f;
  m->estado = M21_FECHANDO;
  if (m->durMs < 1.0f) {
    m->estado = M21_FECHADO;
    m->curRect = m->origem;
    m->curRaio = m->rOrigem;
    m->p = 0.0f;
    m->veuA = 0.0f;
    m->alfaConteudo = 0.0f;
    m->formaA = 0.0f;
  }
  return 1;
}

void modal21_p5_atualizar(Modal21P5 *m, float dt) {
  if (!m || m->estado == M21_FECHADO) return;
  if (m->estado == M21_ABERTO) {
    if (!m->assentando) return;
    molaPasso(m, dt, MOV_FOLHA);
    if (fabsf(m->mola - 1.0f) < 0.0005f && fabsf(m->molaV) < 0.02f) { m->mola = 1.0f; m->molaV = 0.0f; m->assentando = 0; }
    m->curRect = rectEntre(m->iniRect, m->destino, m->mola);
    m->curRaio = anim_mistura(m->iniRaio, m->rDestino, m->mola);
    return;
  }
  if (dt > 0.0333f) m->quadrosLentosSeguidos++;
  else m->quadrosLentosSeguidos = 0;

  if (m->quadrosLentosSeguidos > 2) {
    m->quadrosLentosSeguidos = 0;
    if (m->estado == M21_ABRINDO) {
      m->estado = M21_SNAP_ABRINDO;
      m->curRect = m->destino;
      m->curRaio = m->rDestino;
      m->p = 1.0f;
      m->veuA = 1.0f;
      m->formaA = 1.0f;
      m->durMs = (float)NV_MOTION_FADE_REDUCED_MS;
      m->tMs = m->alfaConteudo * m->durMs;
      return;
    }
    if (m->estado == M21_SNAP_ABRINDO) {
      m->estado = M21_ABERTO;
      m->alfaConteudo = 1.0f;
      return;
    }
    m->estado = M21_FECHADO;
    m->curRect = m->origem;
    m->curRaio = m->rOrigem;
    m->p = 0.0f;
    m->veuA = 0.0f;
    m->alfaConteudo = 0.0f;
    m->formaA = 0.0f;
    return;
  }

  m->tMs += (dt > 0.0f ? dt * 1000.0f : 0.0f);
  float u = m->durMs > 0.0f ? anim_clamp(m->tMs / m->durMs, 0.0f, 1.0f) : 1.0f;
  if (m->estado == M21_ABRINDO) {
    if (m->reduzida) {
      m->formaA = u;
      m->veuA = u;
      m->alfaConteudo = u;
      m->curRect = m->destino;
      m->curRaio = m->rDestino;
      m->p = 1.0f;
    } else {
      if (porMola(m)) {
        // O OK e liberado pelo alfa do conteudo (cheio quando a forma chega), e nao
        // quando a mola para: o resto do assentar corre ja ABERTO.
        molaPasso(m, dt, MOV_FOLHA);
        m->p = m->veuA = anim_clamp(anim_mistura(m->iniP, 1.0f, m->mola), 0.0f, 1.0f);
        m->formaA = 1.0f;
        m->curRect = rectEntre(m->iniRect, m->destino, m->mola);
        m->curRaio = anim_mistura(m->iniRaio, m->rDestino, m->mola);
        m->alfaConteudo = alfaDeP(m->p);
        if (m->mola >= 1.0f && m->p >= 1.0f) {
          m->estado = M21_ABERTO;
          m->alfaConteudo = 1.0f;
          m->assentando = 1;
        }
        return;
      }
      float p = modal21_curva_tela(u);
      m->p = p;
      m->veuA = p;
      m->formaA = 1.0f;
      m->curRect.x = anim_mistura(m->origem.x, m->destino.x, p);
      m->curRect.y = anim_mistura(m->origem.y, m->destino.y, p);
      m->curRect.w = anim_mistura(m->origem.w, m->destino.w, p);
      m->curRect.h = anim_mistura(m->origem.h, m->destino.h, p);
      m->curRaio = anim_mistura(m->rOrigem, m->rDestino, p);
      m->alfaConteudo = alfaDeP(p);
    }
    if (u >= 1.0f) {
      m->estado = M21_ABERTO;
      m->curRect = m->destino;
      m->curRaio = m->rDestino;
      m->p = 1.0f;
      m->veuA = 1.0f;
      m->alfaConteudo = 1.0f;
      m->formaA = 1.0f;
    }
  } else if (m->estado == M21_SNAP_ABRINDO) {
    m->alfaConteudo = u;
    if (u >= 1.0f) {
      m->estado = M21_ABERTO;
      m->alfaConteudo = 1.0f;
    }
  } else if (m->estado == M21_FECHANDO) {
    if (m->snapFechando || m->reduzida) {
      float rem = 1.0f - u;
      m->formaA = m->revFormaA * rem;
      m->veuA = m->revVeu * rem;
      m->alfaConteudo = m->revAlfa * rem;
      m->curRect = m->destino;
      m->curRaio = m->rDestino;
    } else if (porMola(m)) {
      molaPasso(m, dt, MOV_SAIR);
      m->p = anim_clamp(m->revP * (1.0f - m->mola), 0.0f, 1.0f);
      m->veuA = m->p;
      m->formaA = 1.0f;
      m->curRect = rectEntre(m->revRect, m->origem, m->mola);
      m->curRaio = anim_mistura(m->revRaio, m->rOrigem, m->mola);
      m->alfaConteudo = alfaDeP(m->p);
      u = m->p < M21_FIM_P ? 1.0f : 0.0f;
    } else {
      float k = modal21_curva_fechar(u);
      float rem = 1.0f - k;
      m->p = m->revP * rem;
      m->veuA = m->revVeu * rem;
      m->formaA = 1.0f;
      m->curRect.x = anim_mistura(m->origem.x, m->revRect.x, rem);
      m->curRect.y = anim_mistura(m->origem.y, m->revRect.y, rem);
      m->curRect.w = anim_mistura(m->origem.w, m->revRect.w, rem);
      m->curRect.h = anim_mistura(m->origem.h, m->revRect.h, rem);
      m->curRaio = anim_mistura(m->rOrigem, m->revRaio, rem);
      m->alfaConteudo = alfaDeP(m->p);
    }
    if (u >= 1.0f) {
      m->estado = M21_FECHADO;
      m->curRect = m->origem;
      m->curRaio = m->rOrigem;
      m->p = 0.0f;
      m->veuA = 0.0f;
      m->alfaConteudo = 0.0f;
      m->formaA = 0.0f;
    }
  }
}

int modal21_p5_pode_ativar(const Modal21P5 *m) {
  return m && m->estado == M21_ABERTO && m->alfaConteudo >= 1.0f &&
         !m->esperandoSolturaAbrir && !m->okBloqueadoAntesAlfa1;
}

int modal21_p5_evento(Modal21P5 *m, const SDL_Event *e, int *acaoAtivar, int *acaoVoltar) {
  if (acaoAtivar) *acaoAtivar = 0;
  if (acaoVoltar) *acaoVoltar = 0;
  if (!m || !e || m->estado == M21_FECHADO) return 0;

  if (okgesto_perdeu_foco(e)) {
    m->esperandoSolturaAbrir = 0;
    m->okBloqueadoAntesAlfa1 = 0;
    m->okBloqueadoId = 0;
    return 0;
  }

  int okId = okgesto_id(e);
  if (e->type == SDL_KEYUP) {
    if (okId && (!m->okBloqueadoId || m->okBloqueadoId == okId)) {
      m->esperandoSolturaAbrir = 0;
      m->okBloqueadoAntesAlfa1 = 0;
      m->okBloqueadoId = 0;
    }
    return 0;
  }

  if (e->type != SDL_KEYDOWN) return 0;

  if (m->estado == M21_FECHANDO) return 1;

  if (teclaVoltarM21(e)) {
    if (e->key.repeat) return 1;
    int abertoAntes = (m->estado == M21_ABERTO && m->alfaConteudo >= 1.0f);
    if (modal21_p5_fechar(m) && abertoAntes && acaoVoltar) *acaoVoltar = 1;
    return 1;
  }

  if (m->alfaConteudo < 1.0f) {
    if (okId) {
      m->okBloqueadoAntesAlfa1 = 1;
      if (!m->okBloqueadoId) m->okBloqueadoId = okId;
    }
    return 1;
  }

  if (okId) {
    if (!e->key.repeat && modal21_p5_pode_ativar(m)) {
      if (acaoAtivar) *acaoAtivar = 1;
    }
    return 1;
  }

  return 0;
}

void modal21_p5_relogio_inset(const Modal21P5 *m, float *dx, float *dy) {
  float p = m ? anim_clamp(m->p, 0.0f, 1.0f) : 1.0f;
  float alvoX = (m && m->forma == MODAL21_FORMA_FOLHA) ? 32.0f : 48.0f;
  float alvoY = (m && m->forma == MODAL21_FORMA_FOLHA) ? 12.0f : 48.0f;
  if (dx) *dx = anim_mistura(22.0f, alvoX, p);
  if (dy) *dy = anim_mistura(12.0f, alvoY, p);
}

int modal21_p5_capsula_oculta(const Modal21P5 *m) {
  return m && m->origemOculta && m->estado != M21_FECHADO;
}

static void desenharSuperficieModal(GfxRect tela, GfxRect r, float raioPx,
                                    float a, float veuMul, float formaMul,
                                    int formaTela, int comSombra, int papel) {
  if (a <= 0.002f) return;
  if (tela.w <= 0.0f) tela.w = NV_TELA_W;
  if (tela.h <= 0.0f) tela.h = NV_TELA_H;
  int modoVidro = ajustes_vidro();
  int usarBlur = modoVidro && !gfx_efeitos_leves() && !gfx_efeitos_minimos();
  GLuint blur = usarBlur ? gfx_modal_blur_obter() : 0;

  unsigned veuTok = modoVidro
    ? (formaTela ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_PERGUNTA_VIDRO)
    : NV_C_VEU_TELA_SOLIDO;
  gfx_cor(tela, 0.0f, GFX_TOK_RGB(veuTok), GFX_TOK_A(veuTok) * veuMul * a);
  if (modoVidro) gfx_vidro_cobrir();

  float fa = formaMul * a;
  if (r.w <= 0.0f || r.h <= 0.0f || fa <= 0.002f) return;
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;

  if (comSombra)
    gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f },
                   1.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.38f * fa, r, raioPx, fa);

  if (usarBlur) {
    GLuint ant = gfx_vidro_fonte_fixa(blur);
    gfx_material_tv(r, raio, papel, fa);
    gfx_vidro_fonte_fixa(ant);
  } else if (modoVidro) {
    unsigned fundoTok = (papel == GFX_MAT_MODAL) ? NV_C_GLASS_MODAL : NV_C_GLASS_ISLAND;
    gfx_cor(r, raio, GFX_TOK_RGB(fundoTok), GFX_TOK_A(fundoTok) * fa);
    if (ajustes_vidro_contorno() && !gfx_vidro_sem_aro)
      gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, (papel == GFX_MAT_MODAL ? 0.16f : 0.14f) * fa);
  } else {
    gfx_material_tv(r, raio, papel, fa);
  }
}

void modal21_p5_desenhar_fundo(const Modal21P5 *m, float a) {
  if (!m || m->estado == M21_FECHADO || a <= 0.002f) return;
  int formaTela = (m->forma == MODAL21_FORMA_TELA);
  int papel = (formaTela || m->p >= 0.5f) ? GFX_MAT_MODAL : GFX_MAT_ILHA;
  desenharSuperficieModal((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H },
                          m->curRect, m->curRaio, a, m->veuA, m->formaA,
                          formaTela, !formaTela, papel);
}

void modal21_desenhar_fundo(GfxRect tela, GfxRect box, float raioPx, float a) {
  desenharSuperficieModal(tela, box, raioPx, a, 1.0f, 1.0f, 0, 1, GFX_MAT_MODAL);
}

// Para quem desenha em `destino`: o conteudo acompanha a superficie que cresce ou
// recolhe, preso ao canto dela, em vez de ficar parado e ser cortado pela borda.
GfxRecorteAnt modal21_p5_conteudo_iniciar(const Modal21P5 *m) {
  GfxRecorteAnt ant = modal21_p5_recorte_iniciar(m);
  if (m && m->destino.w > 0.0f && m->curRect.w > 0.0f)
    gfx_transformar(m->destino.x, m->destino.y, m->curRect.w / m->destino.w,
                    m->curRect.x - m->destino.x, m->curRect.y - m->destino.y);
  return ant;
}

void modal21_p5_conteudo_encerrar(GfxRecorteAnt ant) {
  gfx_sem_transformar();
  gfx_recorte_voltar(ant);
}

GfxRecorteAnt modal21_p5_recorte_iniciar(const Modal21P5 *m) {
  if (!m || m->curRect.w <= 0.0f || m->curRect.h <= 0.0f)
    return gfx_recorte_dentro(0.0f, 0.0f, 0.0f, 0.0f);
  return gfx_recorte_dentro(m->curRect.x, m->curRect.y, m->curRect.w, m->curRect.h);
}

void modal21_p5_recorte_encerrar(GfxRecorteAnt ant) {
  gfx_recorte_voltar(ant);
}

float modal21_crossfade(float tMs, float durMs, int reduzida) {
  if (reduzida || durMs <= 0.0f) return 1.0f;
  float u = anim_clamp(tMs / durMs, 0.0f, 1.0f);
  return 0.55f + 0.45f * u;
}

// f09-I07 (GkdCj, weRF0): titulo 28, e a hora, o fio e o avatar da capsula no canto.
float modal21_cabecalho(GfxRect box, float padX, float topoY, const char *titulo,
                        const char *hora, const char *inicial, unsigned corBadge, float a) {
  float cy = topoY + 20.0f;
  // Nas Folhas o titulo divide a linha com a hora; nas Perguntas ele senta 2 px acima.
  float cyTit = topoY + (box.w > MODAL21_FOLHA_W ? 17.0f : 19.0f);
  if (a <= 0.002f) return topoY + MODAL21_CAB_H;

  float rightX = box.x + box.w - modal21_cab_dir(box, padX);
  if (inicial && inicial[0]) {
    float sz = MODAL21_CAB_AVATAR;
    if (inicial[0] != ' ') {
      unsigned badgeTok = corBadge ? corBadge : NV_C_AVATAR_VIOLET;
      GfxRect br = { rightX - sz, cy - sz * 0.5f, sz, sz };
      gfx_cor(br, 0.5f, GFX_TOK_RGB(badgeTok), a);
      TxtLinha bi = txt_linha(TXT_PAPEL_LABEL_S, inicial, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(bi, br.x + (sz - (float)bi.w) * 0.5f, cy - (float)bi.h * 0.5f, a);
    }
    rightX -= sz + MODAL21_CAB_VAO;
    if (hora && hora[0]) rel_fio(rightX, cy, a);
    rightX -= MODAL21_CAB_VAO;
  }
  if (hora && hora[0]) {
    rightX = rel_so_hora(rightX, cy, hora, a) - 20.0f;
  }
  if (titulo && titulo[0]) {
    float maxW = rightX - (box.x + padX);
    if (maxW > 8.0f) {
      GfxRecorteAnt ant = gfx_recorte_dentro(box.x + padX, topoY - 6.0f, maxW, 52.0f);
      TxtLinha tl = txt_linha(TXT_PAPEL_TITLE, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(tl, box.x + padX, cyTit - (float)tl.h * 0.5f, a);
      gfx_recorte_voltar(ant);
    }
  }
  return topoY + MODAL21_CAB_H;
}

void modal21_desenhar_erro_rotulos(GfxRect box, const char *titulo, const char *mensagem,
                                   const char *hora, const char *inicial, unsigned corBadge,
                                   const char *rot0, const char *rot1, int foco, float a) {
  if (a <= 0.002f) return;
  int folha = box.w <= MODAL21_FOLHA_W;
  float padX = folha ? MODAL21_FOLHA_PADX : MODAL21_PERGUNTA_PAD;
  float topo = folha ? MODAL21_FOLHA_PADY : MODAL21_PERGUNTA_PAD;
  float padY = folha ? MODAL21_FOLHA_BASE : MODAL21_PERGUNTA_PAD;
  float areaW = box.w - padX - (folha ? MODAL21_FOLHA_DIR : padX);
  float y = modal21_cabecalho(box, padX, box.y + topo, titulo, hora, inicial, corBadge, a);
  if (mensagem && mensagem[0]) {
    txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, mensagem, GFX_TOK_BYTES(NV_C_GLASS_FG),
                          box.x + padX, y, areaW, MODAL21_LINHA,
                          a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  }
  const char *r0 = (rot0 && rot0[0]) ? rot0 : "Tentar de novo";
  const char *r1 = (rot1 && rot1[0]) ? rot1 : "Fechar";
  float folga = folha ? MODAL21_FOLHA_BOTAO_FOLGA : 0.0f;
  float natW[2] = { modal21_botao_largura(r0, NULL) + folga, modal21_botao_largura(r1, NULL) + folga };
  float outW[2] = { natW[0], natW[1] };
  // PdEOG divide a largura; a Folha do U5 (tSZrD) deixa os dois no tamanho natural.
  if (folha) modal21_botoes_caber(areaW, 2, natW, outW);
  else modal21_botoes_dividir(areaW, 2, natW, outW);
  float by = box.y + box.h - padY - MODAL21_BOTAO_H;
  float bx = box.x + padX;
  modal21_botao((GfxRect){ bx, by, outW[0], MODAL21_BOTAO_H }, r0, NULL, foco == 0, MODAL21_BTN_NORMAL, a);
  modal21_botao((GfxRect){ bx + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H }, r1, NULL, foco == 1, MODAL21_BTN_NORMAL, a);
}

float modal21_pulso(Uint32 agora, int reduzida) {
  if (reduzida) return 0.66f;
  float periodo = (float)NV_MOTION_BREATHE_MS;
  float fase = fmodf((float)agora, periodo) / periodo;
  return 0.725f + 0.275f * cosf(fase * 6.2831853f);
}
