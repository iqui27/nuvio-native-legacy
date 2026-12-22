// O DESENHO DA TELA DO DOLBY VISION EM MKV (dvtela.h).
//
// P9a / P9a-B (Cinema): sem cartao pesado — apenas a marca "— DOLBY VISION —"
// acima do logo e 1 linha calma de passo (dvtela_abertura_marca / linha).
// P9b (Detalhada / HDR10): cartao centrado de 720 px (Solido opaco NV_C_GLASS_SOLID,
// Vidro modal denso), selo "Dolby Vision · Perfil N", 5 etapas, progresso e
// botao TpX3G 60 px "Tocar em HDR10" liberado apos 800 ms (sem dica Voltar).
#include "dvtela.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "corviva.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "nv_tokens.h"
#include "plrui.h"
#include "tex_cache.h"
#include "text.h"
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include "ponteiro.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define C_W        DVT_CARTAO_W          // 720 px (spec P9b / iz24m)
#define C_H         436.0f                  // cartao cheio: as 5 etapas
#define C_Y         344.0f
#define C_RAIO     ((float)NV_R_ISLAND_MODAL)
#define C_PAD        32.0f
#define LIN_H        41.0f
#define DICA_H       34.0f
#define ANEL_D       32.0f
#define DV_MARCA     TXT_AJ_KBD   // 15/700
#define DV_TRACK     4.0f

static char arteUrl[600];
static Uint32 ultQuadro;
#ifdef NV_SHOT_HOOKS
static Uint32 relogioFixo;
void dvtela_shot_relogio(Uint32 ms) { relogioFixo = ms; }
#endif

// As molas do desenho (independentes da maquina, que so diz o estado).
typedef struct {
  float vao, vaoV;
  float luz, luzV;
  float linhaAudio;
  float feito[DVT_PASSOS], feitoV[DVT_PASSOS];
} Molas;
static Molas molas = { .vao = 1.0f };
static Molas molasPrevia = { .vao = 1.0f };

void dvtela_definir_arte(const char *url) {
  snprintf(arteUrl, sizeof arteUrl, "%s", url ? url : "");
}

// "A_TRUEHD" -> "TrueHD": como o app chama o codec em todo lugar.
static const char *nomeCodec(const char *c) {
  if (!c || !*c) return "";
  if (!strcmp(c, "A_TRUEHD") || !strncmp(c, "A_MLP", 5)) return "TrueHD";
  if (!strcmp(c, "A_EAC3")) return "E-AC-3";
  if (!strcmp(c, "A_AC3")) return "AC-3";
  if (!strncmp(c, "A_DTS", 5)) return "DTS";
  if (!strncmp(c, "A_AAC", 5)) return "AAC";
  if (!strcmp(c, "A_FLAC")) return "FLAC";
  if (!strcmp(c, "A_OPUS")) return "Opus";
  return c[0] == 'A' && c[1] == '_' ? c + 2 : c;
}

// Superficie do cartao P9b: $glass-modal nos dois materiais, opaco no Solido.
static void vidro(GfxRect r, float raioPx, float a) {
  float raio = raioPx / (r.h > 1.0f ? r.h : 1.0f);
  gfx_vidro_ou_solido(r, raio, GFX_VIDRO_DENS_MODAL, a,
                      GFX_TOK_RGB(NV_C_GLASS_MODAL), 1.0f);
  if (layout_tv_ativo()) plrui_folha_leitura(r, raioPx, a);
  gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_STROKE_SOFT),
           GFX_TOK_A(NV_C_STROKE_SOFT) * (ajustes_vidro() ? 0.90f : 0.65f) * a);
}

// ------------------------------------------------------------------- os passos
typedef struct { const char *icone; char rot[96]; int feito, atual, visivel; } Linha;

static int montarLinhas(const DvtelaEstado *e, Linha L[DVT_PASSOS]) {
  int i, atual = -1;
  memset(L, 0, sizeof(Linha) * DVT_PASSOS);
  L[DVT_PASSO_LER].icone = "aj_file-text";
  snprintf(L[DVT_PASSO_LER].rot, sizeof L[0].rot, "%s", i18n("Lendo o arquivo"));
  L[DVT_PASSO_LER].feito = e->passo >= DVT_PASSO_ACHOU;
  L[DVT_PASSO_ACHOU].icone = "aj_sparkles";
  if (e->perfil > 0) snprintf(L[DVT_PASSO_ACHOU].rot, sizeof L[0].rot, i18n("Dolby Vision perfil %d"), e->perfil);
  else snprintf(L[DVT_PASSO_ACHOU].rot, sizeof L[0].rot, "%s", i18n("Procurando o Dolby Vision"));
  L[DVT_PASSO_ACHOU].feito = e->perfil > 0;
  L[DVT_PASSO_AUDIO].icone = "aj_audio-lines";
  if (e->audioTrocado)
    snprintf(L[DVT_PASSO_AUDIO].rot, sizeof L[0].rot, i18n("Áudio %s trocado por %s"),
             nomeCodec(e->audioDe), nomeCodec(e->audioPara));
  L[DVT_PASSO_AUDIO].feito = 1;
  L[DVT_PASSO_ABRIR].icone = "aj_download";
  snprintf(L[DVT_PASSO_ABRIR].rot, sizeof L[0].rot, "%s", i18n("Abrindo a fonte"));
  L[DVT_PASSO_ABRIR].feito = e->passo >= DVT_PASSO_IMAGEM;
  L[DVT_PASSO_IMAGEM].icone = "aj_image";
  snprintf(L[DVT_PASSO_IMAGEM].rot, sizeof L[0].rot, "%s", i18n("Preparando a imagem"));
  L[DVT_PASSO_IMAGEM].feito = 0;
  for (i = 0; i < DVT_PASSOS; i++) {
    L[i].visivel = i != DVT_PASSO_AUDIO || e->audioTrocado;
    if (L[i].visivel && !L[i].feito && atual < 0) atual = i;
  }
  if (atual >= 0) L[atual].atual = 1;
  return atual;
}

static float progressoPassos(const DvtelaEstado *e, const Linha L[DVT_PASSOS]) {
  int i, vis = 0, feitos = 0;
  for (i = 0; i < DVT_PASSOS; i++) {
    if (!L[i].visivel) continue;
    vis++;
    if (L[i].feito) feitos++;
    else if (L[i].atual) feitos++;
  }
  if (vis <= 0) return 0.15f;
  if (!e->ativa && e->saida == DVT_SAIDA_DV) return 1.0f;
  return anim_clamp(((float)feitos - 0.35f) / (float)vis, 0.12f, 0.95f);
}

static void passos(const DvtelaEstado *e, const Molas *m, float x, float y, float w, float a, float *progOut) {
  Linha L[DVT_PASSOS];
  float yy = y;
  int i;
  montarLinhas(e, L);
  if (progOut) *progOut = progressoPassos(e, L);
  for (i = 0; i < DVT_PASSOS; i++) {
    float vis = i == DVT_PASSO_AUDIO ? m->linhaAudio : (L[i].visivel ? 1.0f : 0.0f);
    float cy = yy + LIN_H * 0.5f, f = m->feito[i];
    float dotD = 10.0f, feitoF = anim_clamp(f, 0.0f, 1.0f), dotA, txtA;
    if (vis <= 0.01f) continue;
    // F11-22: a etapa atual em $glass-fg, a feita em 66 e a futura em 38 com o
    // marcador apagado (preto).
    dotA = L[i].atual ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_66) * feitoF;
    txtA = L[i].atual ? 1.0f : anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_38), GFX_TOK_A(NV_C_GLASS_FG_66), feitoF);
    { GfxRect d = { x, cy - dotD * 0.5f, dotD, dotD };
      if (dotA < 0.99f) gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW), (1.0f - feitoF) * a * vis);
      gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), dotA * a * vis); }
    { TxtLinha l = txt_linha_corta(L[i].atual ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L, L[i].rot,
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 24.0f);
      txt_desenhar_alpha(l, x + 24.0f, cy - (float)l.h * 0.5f, txtA * a * vis); }
    yy += LIN_H * vis;
  }
}

static void ponteiroBotao(int a, int b) { (void)a; (void)b; }
static int dvtPont;
int dvtela_teste_ponteiro(void) { return dvtPont; }

// ------------------------------------------------------------------ o cartao
// As molas seguem o estado real usando exclusivamente tokens NV_MOLA_* / NV_MOTION_*.
static void molasSeguir(Molas *m, const DvtelaEstado *e, float dt) {
  int i;
  float alvoVao = e->passo >= DVT_PASSO_IMAGEM ? 0.0f : e->passo >= DVT_PASSO_ABRIR ? 0.45f : 1.0f;
  Linha L[DVT_PASSOS];
  if (!e->ativa && e->saida == DVT_SAIDA_DV) alvoVao = 0.0f;
  m->vao = anim_mola2(&m->vaoV, m->vao, alvoVao, dt, NV_MOTION_ISLAND_MODAL_W);
  m->luz = anim_mola2(&m->luzV, m->luz, e->perfil > 0 ? 1.0f : 0.0f, dt, NV_MOTION_ISLAND_MODAL_W);
  m->linhaAudio = anim_mola(m->linhaAudio, e->audioTrocado ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  montarLinhas(e, L);
  for (i = 0; i < DVT_PASSOS; i++)
    m->feito[i] = anim_mola2(&m->feitoV[i], m->feito[i], L[i].feito ? 1.0f : 0.0f, dt, NV_MOTION_GLIDE_W);
}

static void molasZerar(Molas *m) {
  memset(m, 0, sizeof *m);
  m->vao = 1.0f;
}

// Cartao P9b (720 px, iz24m / P9b-dv-detalhada-solido): selo Dolby Vision · Perfil N,
// titulo "Preparando a reproducao", anel (parado em 110 deg no reduzido), 5 etapas,
// barra de progresso e botao TpX3G 60 px "Tocar em HDR10" sem dica "Voltar · Sair".
static void cartao(const DvtelaEstado *e, const Molas *m, Uint32 agora, float a, float cx0, float cy0,
                   float dica, int foco, int comPonteiro, int pronto) {
  // Sem a troca de audio a lista tem uma etapa a menos; a dica dos 60 s pede uma linha.
  GfxRect c = { cx0, cy0, C_W, C_H - LIN_H * (1.0f - m->linhaAudio) + DICA_H * dica };
  float tx = cx0 + C_PAD, ty = cy0 + C_PAD, base = cy0 + c.h;
  float innerW = C_W - 2.0f * C_PAD;
  float prog = 0.25f;
  int red = ajustes_animacoes_reduzidas() || anim_politica_reduzida;

  gfx_sombra_sob((GfxRect){ c.x - 44.0f, c.y - 16.0f, c.w + 88.0f, c.h + 76.0f }, 1.0f, 0, 0.14f,
                 GFX_TOK_RGB(NV_C_FLOW00_SHADOW), 0.60f * a, c, C_RAIO, a);
  vidro(c, C_RAIO, a);

  // Cabecalho: selo "Dolby Vision · Perfil N" + titulo "Preparando a reproducao" + anel.
  { char seloTxt[64];
    TxtLinha lSelo, lTit;
    float seloW, seloH = 31.0f, cabCY = ty + 17.0f;
    if (e->perfil > 0) {
      char perfBuf[24];
      snprintf(perfBuf, sizeof perfBuf, i18n("Perfil %d"), e->perfil);
      snprintf(seloTxt, sizeof seloTxt, "%s \xc2\xb7 %s", i18n("Dolby Vision"), perfBuf);
    } else {
      snprintf(seloTxt, sizeof seloTxt, "%s", i18n("Dolby Vision"));
    }
    lSelo = txt_linha(TXT_PAPEL_CAPTION_STRONG, seloTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    seloW = (float)lSelo.w + 24.0f;
    { GfxRect rSelo = { tx, cabCY - seloH * 0.5f, seloW, seloH };
      if (ajustes_vidro())
        gfx_cor(rSelo, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
      else
        gfx_cor(rSelo, 0.5f, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
      gfx_anel(rSelo, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
      txt_desenhar_alpha(lSelo, rSelo.x + 12.0f, cabCY - (float)lSelo.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_88) * a); }

    lTit = txt_linha_corta(TXT_PAPEL_TITLE, i18n("Preparando a reprodução"),
                           GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, innerW - seloW - ANEL_D - 28.0f);
    txt_desenhar_alpha(lTit, tx + seloW + 14.0f, cabCY - (float)lTit.h * 0.5f, a);

    // Anel de espera (32 px): gira a 1,2 s/volta no normal, parado em 110 deg no reduzido.
    { GfxRect rAnel = { tx + innerW - ANEL_D, cabCY - ANEL_D * 0.5f, ANEL_D, ANEL_D };
      float ini = dvtela_anel_inicio(agora, red);
      gfx_anel(rAnel, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
      gfx_arco(rAnel, 3.0f, ini, 0.28f, GFX_TOK_RGB(NV_C_GLASS_FG), a); } }

  // 5 etapas reais do preparo DV.
  passos(e, m, tx, ty + 48.0f, innerW, a, &prog);

  // Barra fina de progresso das etapas.
  { float yProg = base - 137.0f;
    gfx_cor((GfxRect){ tx, yProg, innerW, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_PROGRESS_TRACK),
            GFX_TOK_A(NV_C_FLOW00_PROGRESS_TRACK) * a);
    if (innerW * prog > 2.0f)
      gfx_cor((GfxRect){ tx, yProg, innerW * prog, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    gfx_cor((GfxRect){ tx, yProg + 24.0f, innerW, 1.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
            GFX_TOK_A(NV_C_GLASS_DIVIDER) * a); }

  // Dica calma apos 60 s sem mudanca (em ambar via NV_C_AMBER).
  if (dica > 0.01f) {
    float yd = base - 137.0f - DICA_H;
    gfx_icone((GfxRect){ tx, yd + 2.0f, 18.0f, 18.0f }, "aj_clock", GFX_TOK_RGB(NV_C_AMBER), dica * a);
    txt_bloco_corta(TXT_CAPTION2, i18n("A fonte está lenta. Dá para esperar ou assistir em HDR10."),
                    GFX_TOK_BYTES(NV_C_AMBER), tx + 26.0f, yd, innerW - 26.0f, 22.0f, 0.92f * dica * a, 1);
  }

  // Botao TpX3G 60 px "Tocar em HDR10" (liberado apos 800 ms, SEM dica "Voltar · Sair").
  { const char *rot = i18n("Tocar em HDR10");
    GfxRect b = { tx, base - C_PAD - DVT_BOTAO_H, innerW, DVT_BOTAO_H };
    int ativo = foco && pronto;
    unsigned btnTok = ativo ? NV_C_GLASS_BG : NV_C_GLASS_FG;
    TxtLinha lBtn = txt_linha(TXT_PAPEL_BODY_L_STRONG, rot, GFX_TOK_BYTES(btnTok), 255);
    float icSz = 22.0f, gap = 12.0f;
    float totW = icSz + gap + (float)lBtn.w;
    float bx = b.x + (b.w - totW) * 0.5f;
    float by = b.y + b.h * 0.5f;
    if (comPonteiro && pronto) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroBotao, NULL, 0, 0);
    if (ativo) {
      gfx_rect((GfxRect){ b.x - 16.0f, b.y - 4.0f, b.w + 32.0f, b.h + 24.0f }, 0, GFX_SOMBRA,
               1.0f, 0, 0, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW), 0.55f * a);
      gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_AC_GRAFITE), a);
      gfx_icone((GfxRect){ bx, by - icSz * 0.5f, icSz, icSz }, "aj_tv",
                GFX_TOK_RGB(NV_C_GLASS_BG), a);
      txt_desenhar_alpha(lBtn, bx + icSz + gap, by - (float)lBtn.h * 0.5f, a);
    } else {
      if (ajustes_vidro())
        gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
      else
        gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
      gfx_icone((GfxRect){ bx, by - icSz * 0.5f, icSz, icSz }, "aj_tv",
                GFX_TOK_RGB(NV_C_GLASS_FG), 0.55f * a);
      txt_desenhar_alpha(lBtn, bx + icSz + gap, by - (float)lBtn.h * 0.5f, 0.55f * a);
    } }
}

// A CARA CINEMA (#205 · P9a / P9a-B): sem cartao pesado. desenharCinema (player.c)
// desenha arte, logo, anel e linhas e chama estes dois encaixes.
#ifdef NV_SHOT_HOOKS
static GfxRect zonaMarca, zonaLinha, zonaMarcaAnt, zonaLinhaAnt;
void dvtela_abertura_zonas(float marca[4], float linha[4]) {
  marca[0] = zonaMarca.x; marca[1] = zonaMarca.y; marca[2] = zonaMarca.w; marca[3] = zonaMarca.h;
  linha[0] = zonaLinha.x; linha[1] = zonaLinha.y; linha[2] = zonaLinha.w; linha[3] = zonaLinha.h;
  if (marca[2] <= 0) memcpy(marca, &zonaMarcaAnt, sizeof zonaMarcaAnt);
  if (linha[2] <= 0) memcpy(linha, &zonaLinhaAnt, sizeof zonaLinhaAnt);
}
#define ZONA(z, r) do { (z) = (r); if ((r).w > 0) (z##Ant) = (r); } while (0)
#else
#define ZONA(z, r) ((void)0)
#endif

// A marca: — DOLBY VISION — espacada entre fios de 52 px acima do logo.
void dvtela_abertura_marca(int canto, float x, float topo, float a) {
  float luz = molas.luz;
  a *= dvtela_alfa();
  ZONA(zonaMarca, ((GfxRect){ 0, 0, 0, 0 }));
  if (a < 0.004f) return;
  { float larg;   // 15/700 espacada, entre dois fios de 56 px
    float mx, my = topo - (canto ? 31.0f : 43.0f), aw = (0.62f + 0.38f * luz) * a, fio = GFX_TOK_A(NV_C_GLASS_FG_45) * aw;
    larg = txt_tracking(DV_MARCA, "DOLBY VISION", GFX_TOK_BYTES(NV_C_GLASS_FG), -1.0f, 0.0f, 0.0f, DV_TRACK) - DV_TRACK;
    mx = canto ? x : x - larg * 0.5f;
    ZONA(zonaMarca, ((GfxRect){ mx - 76.0f, my - 30.0f, larg + 152.0f, 60.0f }));
    txt_tracking(DV_MARCA, "DOLBY VISION", GFX_TOK_BYTES(NV_C_GLASS_FG), mx, my - 9.0f, aw, DV_TRACK);
    gfx_cor((GfxRect){ mx + larg + 20.0f, my, 56.0f, 1.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_45), fio);
    if (!canto)
      gfx_cor((GfxRect){ mx - 76.0f, my, 56.0f, 1.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_45), fio); }
}

// UMA linha calma de passo (P9a/P9a-B), so com o sinal real.
float dvtela_abertura_linha(int canto, float x, float y, float a) {
  const DvtelaEstado *e = dvtela_estado();
  char lin[96];
  const char *p;
  float k = dvtela_alfa();
  a *= k;
  ZONA(zonaLinha, ((GfxRect){ 0, 0, 0, 0 }));
  if (a < 0.004f) return 34.0f * k;
  if (e->passo >= DVT_PASSO_IMAGEM) p = i18n("Preparando a imagem");
  else if (e->passo >= DVT_PASSO_ABRIR) p = i18n("Abrindo a fonte");
  else if (e->audioTrocado && e->passo >= DVT_PASSO_AUDIO)
    { snprintf(lin, sizeof lin, i18n("Áudio %s trocado por %s"), nomeCodec(e->audioDe), nomeCodec(e->audioPara)); p = lin; }
  else if (e->perfil > 0) { snprintf(lin, sizeof lin, i18n("Dolby Vision perfil %d"), e->perfil); p = lin; }
  else p = i18n("Lendo o arquivo");
  { TxtLinha l = txt_linha(TXT_G19M, p, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float lx = canto ? x : x - l.w * 0.5f;
    txt_desenhar_alpha(l, lx, y, 0.92f * a);
    ZONA(zonaLinha, ((GfxRect){ lx, y, (float)l.w, (float)l.h })); }
  return 34.0f * k;
}

void dvtela_abertura_zona_linha(float y, float w) {
#ifdef NV_SHOT_HOOKS
  zonaLinha = (GfxRect){ 0, y, w > 0 ? w : NV_TELA_W, 34.0f };
#else
  (void)y; (void)w;
#endif
}

void dvtela_desenhar(Uint32 agora) {
  const DvtelaEstado *e = dvtela_estado();
  float a = dvtela_alfa(), dt;
  int red = ajustes_animacoes_reduzidas() || anim_politica_reduzida;
  if (!dvtela_visivel() || a <= 0.002f) { ultQuadro = 0; return; }
#ifdef NV_SHOT_HOOKS
  if (relogioFixo) agora = relogioFixo;
#endif
  dt = ultQuadro ? (float)(agora - ultQuadro) / 1000.0f : 1.0f / 60.0f;
  if (dt > 0.1f || dt < 0.0f) dt = 1.0f / 60.0f;
  ultQuadro = agora;
  molasSeguir(&molas, e, dt);
  if (e->ativa && e->passo == DVT_PASSO_LER && e->perfil == 0 && agora - e->entrouEm < 50u) {
    molasZerar(&molas);
  }

  dvtPont = 0;
  if (e->ativa) {
    ponteiro_camada();
    if (a >= 0.999f) {
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
      dvtPont = 1;
    }
  }

  // P9a / P9a-B (Cinema): sem cartao pesado — o player desenha Cinema com
  // dvtela_abertura_marca e dvtela_abertura_linha.
  if (dvtela_variante() == DVT_VAR_CINEMA) return;

  // P9b (Detalhada / HDR10): cartao 720 px centrado abaixo do logo, sem cobrir
  // a Ilha do relogio no topo direito nem o logo do titulo.
  { ESCALA_SE_COUBER_INI(C_W, C_H);
    float sobe = red ? 0.0f : (1.0f - a) * 18.0f;
    float cy = C_Y + sobe;
    cartao(e, &molas, agora, a, (NV_TELA_W - C_W) * 0.5f, cy,
           dvtela_dica_alfa(), dvtela_foco_botao(), dvtPont, dvtela_ok_pronto(agora));
    ESCALA_SE_COUBER_FIM(); }
}

// A PREVIA DAS NOVIDADES (novidades_cartao.h): o MESMO cartao de 720 px em miniatura.
void dvtela_previa_zerar(void) { molasZerar(&molasPrevia); }

void dvtela_previa_avancar(const DvtelaEstado *e, float dt) { molasSeguir(&molasPrevia, e, dt); }

void dvtela_previa_desenhar(float x, float y, float s, const DvtelaEstado *e, Uint32 agora, float a) {
  gfx_transformar(x, y, s, 0.0f, 0.0f);
  cartao(e, &molasPrevia, agora, a, x, y, 0.0f, 1, 0, 1);
  gfx_sem_transformar();
}

float dvtela_previa_largura(void) { return C_W; }
float dvtela_previa_altura(void) { return C_H; }
