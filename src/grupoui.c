#include "grupoui.h"
#include "tela21.h"
#include "escala.h"
#include "gfx.h"
#include "plrui.h"
#include "qrtex.h"
#include "svdesenho.h"
#include "tex_cache.h"
#include "text.h"
#include "ajustes.h"
#include "idioma.h"
#include "ponteiro.h"
#include "teclavoltar.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define GR_BG_R   0.051f
#define GR_BG_G   0.051f
#define GR_BG_B   0.051f

#define GR_OURO_R 1.000f
#define GR_OURO_G 0.816f
#define GR_OURO_B 0.424f

#define GR_OURO_IR 255
#define GR_OURO_IG 208
#define GR_OURO_IB 108

#define GR_INK_R   13
#define GR_INK_G   13
#define GR_INK_B   13

enum {
  Z_MONT_TIPO = 0,
  Z_MONT_DUR,
  Z_MONT_CLIMA,
  Z_MONT_ACOES,
  Z_VOT_ACOES,
  Z_VOT_EXTRA,
  Z_MATCH_ACOES,
  Z_MATCH_RUNNERS,
  Z_DES_CONT,
  Z_DES_ACOES,
  Z_MODAL_SUG
};

static struct {
  int       aberta;
  float     prog;
  int       zona;
  int       idx;
  GrupoFase ultimaFase;

  int       modalSugerir;
  int       modalIdx;
  int       modalDesl;

  int       sorteando;
  float     sorteoRest;
  float     sorteoTotal;

  GLuint    qrTex;
  char      qrUrlCache[256];
} G;

static float mola_aproximar(float v, float alvo, float vel, float dt) {
  float k;
  if (ajustes_animacoes_reduzidas_usuario() || dt <= 0.0f) return alvo;
  k = 1.0f - expf(-vel * dt);
  if (k > 1.0f) k = 1.0f;
  return v + (alvo - v) * k;
}

static void qr_sincronizar(const GrupoMotor *m) {
  char url[256] = {0};
  if (!m) return;
  if (m->qrUrl[0]) snprintf(url, sizeof url, "%s", m->qrUrl);
  else if (m->codigo[0]) grupo_qr_url(m->codigo, url, sizeof url);
  if (!url[0]) return;
  if (!G.qrTex || strcmp(G.qrUrlCache, url) != 0) {
    if (qr_textura(&G.qrTex, url))
      snprintf(G.qrUrlCache, sizeof G.qrUrlCache, "%s", url);
  }
}

static void resetar_foco_fase(const GrupoMotor *m) {
  GrupoFase f = m ? m->fase : GR_MONTANDO;
  G.ultimaFase = f;
  if (f == GR_MONTANDO) {
    G.zona = Z_MONT_TIPO;
    G.idx = 0;
  } else if (f == GR_VOTANDO) {
    G.zona = Z_VOT_ACOES;
    G.idx = (m && m->cartaAtual >= m->nPilha) ? 0 : 2; /* Topo por padrao */
  } else if (f == GR_MATCH) {
    G.zona = Z_MATCH_ACOES;
    G.idx = 0;
  } else if (f == GR_DESEMPATE) {
    G.zona = Z_DES_CONT;
    G.idx = 0;
  }
}

static GrupoFase fase_visual_atual(const GrupoMotor *m) {
  if (!m) return GR_MONTANDO;
  if (G.sorteando) return GR_DESEMPATE;
  return m->fase;
}

static void cb_focar(int zona, int idx) {
  G.zona = zona;
  G.idx = idx;
  if (zona == Z_MODAL_SUG) G.modalIdx = idx;
}

static void executar_acao(int zona, int idx);

static void cb_ativar(int zona, int idx) {
  cb_focar(zona, idx);
  executar_acao(zona, idx);
}

static void registrar_foco_mouse(GfxRect r, int zona, int idx) {
  ponteiro_alvo(r.x, r.y, r.w, r.h, cb_focar, cb_ativar, zona, idx);
}

static void txt_bruto(TxtEstilo est, const char *s, int r, int g, int b,
                      float x, float y, float alpha) {
  TxtLinha l;
  if (!s || !s[0] || alpha <= 0.001f) return;
  l = txt_linha_bruta(est, s, r, g, b, 255);
  txt_desenhar_alpha(l, x, y, alpha);
}

static void txt_corta_bruto(TxtEstilo est, const char *s, int r, int g, int b,
                            float x, float y, float maxW, float alpha) {
  TxtLinha l;
  if (!s || !s[0] || maxW <= 8.0f || alpha <= 0.001f) return;
  l = txt_linha_corta_bruta(est, s, r, g, b, 255, maxW);
  txt_desenhar_alpha(l, x, y, alpha);
}

static float medir_bruto_w(TxtEstilo est, const char *s) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_bruta(est, s, 255, 255, 255, 255);
  return (float)l.w;
}

static void desenhar_chip(GfxRect r, const char *rotulo, int selecionado,
                          int focado, float alpha, int zona, int idx) {
  float raio = r.h > 0.0f ? 0.5f : 0.0f;
  TxtLinha l;
  int tr, tg, tb;

  registrar_foco_mouse(r, zona, idx);

  if (focado) {
    gfx_cor(r, raio, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.96f);
    gfx_anel_fora(r, raio, 3.0f, 2.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.65f);
    tr = GR_INK_R; tg = GR_INK_G; tb = GR_INK_B;
  } else if (selecionado) {
    gfx_cor(r, raio, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.18f);
    gfx_anel(r, raio, 1.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.75f);
    tr = GR_OURO_IR; tg = GR_OURO_IG; tb = GR_OURO_IB;
  } else {
    gfx_cor(r, raio, 1.0f, 1.0f, 1.0f, alpha * 0.07f);
    gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, alpha * 0.16f);
    tr = 232; tg = 234; tb = 240;
  }

  l = txt_linha_corta_bruta(TXT_ILHA_SEG, rotulo, tr, tg, tb, 255, r.w - 28.0f);
  txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * 0.5f,
                     r.y + (r.h - (float)l.h) * 0.5f - 1.0f, alpha);
}

static float largura_botao_gr(const char *rotulo, const char *icone) {
  float lw = medir_bruto_w(TXT_ILHA_NOME, rotulo);
  return 44.0f + (icone ? 28.0f : 0.0f) + lw;
}

static void desenhar_botao(GfxRect r, const char *rotulo, const char *icone,
                           int primario, int focado, int desabilitado,
                           float alpha, int zona, int idx) {
  float raio = r.h > 0.0f ? 14.0f / r.h : 0.0f;
  float ic = 22.0f;
  float pad = 20.0f;
  float tw, total, tx;
  int tr, tg, tb;
  float aBtn = desabilitado ? alpha * 0.42f : alpha;
  TxtLinha l;

  if (!desabilitado) registrar_foco_mouse(r, zona, idx);

  if (focado && !desabilitado) {
    gfx_cor(r, raio, GR_OURO_R, GR_OURO_G, GR_OURO_B, aBtn);
    gfx_anel_fora(r, raio, 3.0f, 2.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, aBtn * 0.72f);
    tr = GR_INK_R; tg = GR_INK_G; tb = GR_INK_B;
  } else if (primario && !desabilitado) {
    gfx_cor(r, raio, GR_OURO_R, GR_OURO_G, GR_OURO_B, aBtn * 0.22f);
    gfx_anel(r, raio, 1.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, aBtn * 0.85f);
    tr = GR_OURO_IR; tg = GR_OURO_IG; tb = GR_OURO_IB;
  } else {
    gfx_cor(r, raio, 1.0f, 1.0f, 1.0f, aBtn * 0.08f);
    gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, aBtn * 0.16f);
    tr = 236; tg = 238; tb = 244;
  }

  l = txt_linha_corta_bruta(TXT_ILHA_NOME, rotulo, tr, tg, tb, 255,
                            r.w - pad * 2.0f - (icone ? ic + 10.0f : 0.0f));
  tw = (float)l.w;
  total = tw + (icone ? ic + 10.0f : 0.0f);
  tx = r.x + (r.w - total) * 0.5f;
  if (icone) {
    gfx_icone((GfxRect){tx, r.y + (r.h - ic) * 0.5f, ic, ic},
              icone, tr / 255.0f, tg / 255.0f, tb / 255.0f, aBtn);
    tx += ic + 10.0f;
  }
  txt_desenhar_alpha(l, tx, r.y + (r.h - (float)l.h) * 0.5f - 1.0f, aBtn);
}

static void desenhar_poster(GfxRect r, const GrupoCarta *c, float foco,
                            float raioPx, float alpha) {
  GLuint tex = 0;
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  GfxRecorteAnt ant;

  if (!c) return;
  if (c->poster[0]) tex = tex_obter_larg(c->poster, r.w);

  gfx_cor(r, raio, 0.08f, 0.085f, 0.11f, alpha);

  if (tex != 0) {
    ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    gfx_tex_aspect_atual = tex_aspecto(c->poster);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tex, GFX_CARD, foco, 0.0f, 0.0f, raio, 1.0f, 1.0f, 1.0f, alpha);
    gfx_tex_aspect_atual = 0.0f;
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_recorte_voltar(ant);
  } else {
    char rodape[64] = {0};
    const char *tp = c->tipo == GR_TIPO_SERIES ? i18n("Série") : i18n("Filme");
    gfx_veu_css((GfxRect){r.x, r.y + r.h * 0.42f, r.w, r.h * 0.58f},
                0, 1.4f, 1.0f, alpha * 0.65f);
    gfx_icone((GfxRect){r.x + r.w * 0.5f - 18.0f, r.y + 18.0f, 36.0f, 36.0f},
              "aj_film", GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.48f);
    txt_corta_bruto(TXT_ILHA_HORA, tp, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                    r.x + 14.0f, r.y + 62.0f, r.w - 28.0f, alpha * 0.85f);
    txt_bloco_bruto(r.w >= 200.0f ? TXT_ILHA_TITULO : TXT_ILHA_NOME, c->titulo,
                    244, 244, 248, r.x + 14.0f, r.y + r.h * 0.38f,
                    r.w - 28.0f, r.w >= 200.0f ? 34.0f : 28.0f, alpha, 3);
    if (c->ano > 0 && c->durLabel[0])
      snprintf(rodape, sizeof rodape, "%d · %s", c->ano, c->durLabel);
    else if (c->ano > 0)
      snprintf(rodape, sizeof rodape, "%d", c->ano);
    else
      snprintf(rodape, sizeof rodape, "%s", c->durLabel);
    txt_corta_bruto(TXT_ILHA_HORA, rodape, 180, 184, 194,
                    r.x + 14.0f, r.y + r.h - 32.0f, r.w - 28.0f, alpha * 0.85f);
  }

  if (foco > 0.05f) {
    gfx_anel_fora(r, raio, 3.0f, 2.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * foco);
  } else {
    gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, alpha * 0.14f);
  }
}

static void desenhar_wash(const GrupoMotor *m, GrupoFase fase, float alpha) {
  const GrupoCarta *alvo = NULL;
  GLuint tex = 0;
  GfxRect tela = {0.0f, 0.0f, 1920.0f, 1080.0f};

  if (m) {
    if (fase == GR_MATCH && m->vencedorIdx >= 0 && m->vencedorIdx < m->nPilha)
      alvo = &m->pilha[m->vencedorIdx];
    else if (fase == GR_DESEMPATE && m->desempate.idxA >= 0 && m->desempate.idxA < m->nPilha)
      alvo = &m->pilha[m->desempate.idxA];
    else if (fase == GR_VOTANDO && m->cartaAtual >= 0 && m->cartaAtual < m->nPilha)
      alvo = &m->pilha[m->cartaAtual];
    else if (m->nPilha > 0)
      alvo = &m->pilha[0];
    else if (m->nPool > 0)
      alvo = &m->pool[0];
  }

  gfx_cor(tela, 0.0f, 0.032f, 0.034f, 0.044f, alpha);
  if (alvo) {
    if (alvo->backdrop[0]) tex = tex_obter_hero(alvo->backdrop);
    if (!tex && alvo->poster[0]) tex = tex_obter_larg(alvo->poster, 640.0f);
    if (tex != 0) {
      gfx_card_forcar_cover_atual = 1.0f;
      gfx_rect(tela, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.0f,
               1.0f, 1.0f, 1.0f, alpha * 0.24f);
      gfx_card_forcar_cover_atual = 0.0f;
    }
  }
  gfx_veu_css_base(tela, 2, 1.2f, 0.92f, alpha * 0.74f, alpha * 0.56f);
  gfx_veu_css(tela, 0, 1.5f, 0.55f, alpha * 0.80f);
}

static void texto_voto(int voto, char *dst, size_t n) {
  if (voto == GR_VOTO_SUPER) snprintf(dst, n, "%s", i18n("Super"));
  else if (voto == GR_VOTO_TOPO) snprintf(dst, n, "%s", i18n("Topo"));
  else if (voto == GR_VOTO_PASSO) snprintf(dst, n, "%s", i18n("Passar"));
  else snprintf(dst, n, "%s", i18n("Na fila"));
}

static void resumir_votos_carta(const GrupoMotor *m, int pilhaIdx, char *dst, size_t n) {
  int i;
  size_t pos = 0;
  if (!dst || n == 0) return;
  dst[0] = '\0';
  if (!m || !grupo_motor_votos_revelados(m) || pilhaIdx < 0 || pilhaIdx >= m->nPilha) return;
  for (i = 0; i < m->nMembros; i++) {
    int v = grupo_motor_voto_membro_visivel(m, i, pilhaIdx);
    char vt[24] = {0};
    int w;
    if (v == GR_VOTO_NENHUM) continue;
    texto_voto(v, vt, sizeof vt);
    w = snprintf(dst + pos, n - pos, "%s%s: %s",
                 pos > 0 ? "  ·  " : "",
                 m->membros[i].nome[0] ? m->membros[i].nome : i18n("Colega"),
                 vt);
    if (w < 0 || (size_t)w >= n - pos) break;
    pos += (size_t)w;
  }
}

static void desenhar_cabecalho(const GrupoMotor *m, GrupoFase fase, float mar, float alpha) {
  const char *titulo;
  char etapas[3][40];
  float relogioW = ajustes_relogio_ligado() ? 196.0f : 0.0f;
  float dirMax = 1920.0f - mar - relogioW;
  float x = mar, y = 42.0f;
  float ew = 0.0f;
  int ativo = fase == GR_MONTANDO ? 0 : (fase == GR_VOTANDO ? 1 : 2);
  int i;

  txt_tracking(TXT_ILHA_SECAO, i18n("NOITE EM GRUPO"),
               GR_OURO_IR, GR_OURO_IG, GR_OURO_IB, x, y, alpha, 2.5f);

  if (fase == GR_MONTANDO) titulo = i18n("Montar rodada");
  else if (fase == GR_VOTANDO) titulo = i18n("Votação ao vivo");
  else if (fase == GR_DESEMPATE) titulo = i18n("Desempate");
  else if (m && m->semMatch) titulo = i18n("Sem consenso ainda");
  else titulo = i18n("Deu match!");

  txt_bruto(TXT_ILHA_TITULO, titulo, 246, 246, 250, x, y + 30.0f, alpha);
  ew = medir_bruto_w(TXT_ILHA_TITULO, titulo);

  snprintf(etapas[0], sizeof etapas[0], "%s", i18n("1 · Montar"));
  snprintf(etapas[1], sizeof etapas[1], "%s", i18n("2 · Votar"));
  snprintf(etapas[2], sizeof etapas[2], "%s", i18n("3 · Resultado"));
  {
    float px = x + ew + 34.0f;
    float py = y + 40.0f;
    for (i = 0; i < 3; i++) {
      float pw = medir_bruto_w(TXT_ILHA_SEG, etapas[i]) + 28.0f;
      GfxRect pr = {px, py, pw, 32.0f};
      if (px + pw > dirMax - 360.0f) break;
      if (i == ativo) {
        gfx_cor(pr, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.22f);
        gfx_anel(pr, 0.5f, 1.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.80f);
        txt_bruto(TXT_ILHA_SEG, etapas[i], GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                  px + 14.0f, py + 5.0f, alpha);
      } else {
        gfx_cor(pr, 0.5f, 1.0f, 1.0f, 1.0f, alpha * 0.05f);
        txt_bruto(TXT_ILHA_SEG, etapas[i], 150, 154, 166,
                  px + 14.0f, py + 5.0f, alpha * 0.90f);
      }
      px += pw + 10.0f;
    }
  }

  /* Pilula de presenca no topo direito respeitando a Ilha do Relogio */
  if (m) {
    char salaTxt[48] = {0};
    int online = 0;
    float pw = 360.0f;
    float ph = 52.0f;
    GfxRect pill = {dirMax - pw, y + 20.0f, pw, ph};
    float ax = pill.x + 12.0f;
    int shown = 0;

    for (i = 0; i < m->nMembros; i++)
      if (m->membros[i].online || m->membros[i].eu) online++;
    if (online <= 1) snprintf(salaTxt, sizeof salaTxt, "%s", i18n("Só você"));
    else snprintf(salaTxt, sizeof salaTxt, i18n("%d na sala"), online);

    t21_ilha_folha(pill, ph * 0.5f, alpha);
    for (i = 0; i < m->nMembros && shown < 3; i++) {
      GfxRect av = {ax, pill.y + 9.0f, 34.0f, 34.0f};
      svd_avatar(av, m->membros[i].avatar, m->membros[i].nome, m->membros[i].id, alpha);
      ax += 24.0f;
      shown++;
    }
    if (shown > 0) ax += 14.0f;
    txt_corta_bruto(TXT_ILHA_SEG, salaTxt, 232, 234, 240, ax, pill.y + 15.0f,
                    pill.x + pill.w - ax - 138.0f, alpha);
    if (m->codigo[0]) {
      GfxRect cr = {pill.x + pill.w - 130.0f, pill.y + 9.0f, 120.0f, 34.0f};
      gfx_cor(cr, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.16f);
      gfx_anel(cr, 0.5f, 1.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.65f);
      txt_corta_bruto(TXT_ILHA_SEG, m->codigo, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                      cr.x + 12.0f, cr.y + 6.0f, cr.w - 24.0f, alpha);
    }
  }
}

static void desenhar_montando(const GrupoMotor *m, float mar, float alpha) {
  GfxRect esq = {mar, 148.0f, 1056.0f, 800.0f};
  GfxRect dir = {mar + 1088.0f, 148.0f, 1920.0f - 2.0f * mar - 1088.0f, 800.0f};
  const char *tipos[3];
  const char *durs[3];
  const char *climas[5];
  static const unsigned climaBits[5] = {
    GR_CLIMA_QUALQUER, GR_CLIMA_PENSAR, GR_CLIMA_EPICO, GR_CLIMA_TENSO, GR_CLIMA_LEVE
  };
  float fy = esq.y + 28.0f;
  float fx;
  int i;

  tipos[0] = i18n("Todos");
  tipos[1] = i18n("Filmes");
  tipos[2] = i18n("Séries");

  durs[0] = i18n("Qualquer");
  durs[1] = i18n("Até 2h");
  durs[2] = i18n("Maratona");

  climas[0] = i18n("Qualquer clima");
  climas[1] = i18n("Para pensar");
  climas[2] = i18n("Épico");
  climas[3] = i18n("Tenso");
  climas[4] = i18n("Leve");

  t21_ilha_folha(esq, T21_R_MODAL, alpha);
  t21_ilha_folha(dir, T21_R_MODAL, alpha);

  /* Filtros */
  txt_bruto(TXT_ILHA_HORA, i18n("TIPO"), 160, 164, 174, esq.x + 32.0f, fy + 10.0f, alpha);
  fx = esq.x + 152.0f;
  for (i = 0; i < 3; i++) {
    float w = medir_bruto_w(TXT_ILHA_SEG, tipos[i]) + 40.0f;
    desenhar_chip((GfxRect){fx, fy, w, 40.0f}, tipos[i], m->filtro.tipo == i,
                  G.zona == Z_MONT_TIPO && G.idx == i, alpha, Z_MONT_TIPO, i);
    fx += w + 10.0f;
  }

  fy += 54.0f;
  txt_bruto(TXT_ILHA_HORA, i18n("DURAÇÃO"), 160, 164, 174, esq.x + 32.0f, fy + 10.0f, alpha);
  fx = esq.x + 152.0f;
  for (i = 0; i < 3; i++) {
    float w = medir_bruto_w(TXT_ILHA_SEG, durs[i]) + 40.0f;
    desenhar_chip((GfxRect){fx, fy, w, 40.0f}, durs[i], m->filtro.dur == i,
                  G.zona == Z_MONT_DUR && G.idx == i, alpha, Z_MONT_DUR, i);
    fx += w + 10.0f;
  }

  fy += 54.0f;
  txt_bruto(TXT_ILHA_HORA, i18n("CLIMA"), 160, 164, 174, esq.x + 32.0f, fy + 10.0f, alpha);
  fx = esq.x + 152.0f;
  for (i = 0; i < 5; i++) {
    float w = medir_bruto_w(TXT_ILHA_SEG, climas[i]) + 34.0f;
    int sel = (i == 0) ? (m->filtro.climas == 0u)
                       : ((m->filtro.climas & climaBits[i]) != 0u);
    desenhar_chip((GfxRect){fx, fy, w, 40.0f}, climas[i], sel,
                  G.zona == Z_MONT_CLIMA && G.idx == i, alpha, Z_MONT_CLIMA, i);
    fx += w + 8.0f;
  }

  /* Divisoria sutil + cabecalho da pilha */
  fy += 58.0f;
  gfx_cor((GfxRect){esq.x + 32.0f, fy, esq.w - 64.0f, 1.0f}, 0.0f, 1.0f, 1.0f, 1.0f, alpha * 0.10f);
  fy += 18.0f;

  {
    char cnt[64];
    if (m->nPilha == 1)
      snprintf(cnt, sizeof cnt, i18n("%d título na pilha"), m->nPilha);
    else
      snprintf(cnt, sizeof cnt, i18n("%d títulos na pilha"), m->nPilha);
    txt_bruto(TXT_ILHA_SECAO, cnt, 240, 242, 246, esq.x + 32.0f, fy, alpha);
  }

  fy += 42.0f;
  if (m->nPilha == 0) {
    GfxRect vz = {esq.x + 32.0f, fy + 8.0f, esq.w - 64.0f, 340.0f};
    gfx_cor(vz, 0.06f, 1.0f, 1.0f, 1.0f, alpha * 0.04f);
    gfx_anel(vz, 0.06f, 1.0f, 1.0f, 1.0f, 1.0f, alpha * 0.12f);
    gfx_icone((GfxRect){vz.x + vz.w * 0.5f - 28.0f, vz.y + 44.0f, 56.0f, 56.0f},
              "aj_funnel", GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.78f);
    {
      const char *t1 = i18n("Nenhum título combina com estes filtros");
      const char *t2 = i18n("Afrouxe os filtros acima ou sugira um título para a noite.");
      float w1 = medir_bruto_w(TXT_ILHA_TITULO, t1);
      float w2 = medir_bruto_w(TXT_ILHA_CORPO, t2);
      txt_corta_bruto(TXT_ILHA_TITULO, t1, 246, 246, 250,
                      vz.x + (vz.w - (w1 < vz.w - 48.0f ? w1 : vz.w - 48.0f)) * 0.5f,
                      vz.y + 124.0f, vz.w - 48.0f, alpha);
      txt_corta_bruto(TXT_ILHA_CORPO, t2, 174, 178, 188,
                      vz.x + (vz.w - (w2 < vz.w - 64.0f ? w2 : vz.w - 64.0f)) * 0.5f,
                      vz.y + 184.0f, vz.w - 64.0f, alpha);
    }
  } else {
    int maxCards = m->nPilha < 6 ? m->nPilha : 6;
    float cw = 148.0f;
    float ch = 222.0f; /* proporcao exata 2:3 */
    float gap = 18.0f;
    float px = esq.x + 32.0f;
    for (i = 0; i < maxCards; i++) {
      GfxRect cr = {px, fy, cw, ch};
      char meta[64] = {0};
      desenhar_poster(cr, &m->pilha[i], 0.0f, 12.0f, alpha);
      if (m->pilha[i].extra) {
        GfxRect tag = {cr.x + 8.0f, cr.y + 8.0f, 76.0f, 24.0f};
        gfx_cor(tag, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.92f);
        txt_corta_bruto(TXT_ILHA_HORA, i18n("Extra"), GR_INK_R, GR_INK_G, GR_INK_B,
                        tag.x + 10.0f, tag.y + 3.0f, tag.w - 16.0f, alpha);
      }
      txt_corta_bruto(TXT_ILHA_SEG, m->pilha[i].titulo, 240, 242, 246,
                      cr.x, cr.y + cr.h + 10.0f, cw, alpha);
      if (m->pilha[i].ano > 0)
        snprintf(meta, sizeof meta, "%d · %s", m->pilha[i].ano, m->pilha[i].durLabel);
      else
        snprintf(meta, sizeof meta, "%s", m->pilha[i].durLabel);
      txt_corta_bruto(TXT_ILHA_HORA, meta, 160, 164, 174,
                      cr.x, cr.y + cr.h + 36.0f, cw, alpha);
      px += cw + gap;
    }
  }

  /* Acoes da montagem */
  {
    float ay = esq.y + esq.h - 92.0f;
    float ax = esq.x + 32.0f;
    const char *b0 = i18n("Abrir votação");
    const char *b1 = i18n("Sugerir título");
    const char *b2 = i18n("Limpar filtros");
    float w0 = largura_botao_gr(b0, "aj_play");
    float w1 = largura_botao_gr(b1, "aj_plus");
    float w2 = largura_botao_gr(b2, "aj_rotate-ccw");

    desenhar_botao((GfxRect){ax, ay, w0, 56.0f}, b0, "aj_play",
                   m->nPilha > 0, G.zona == Z_MONT_ACOES && G.idx == 0,
                   m->nPilha == 0, alpha, Z_MONT_ACOES, 0);
    ax += w0 + 16.0f;
    desenhar_botao((GfxRect){ax, ay, w1, 56.0f}, b1, "aj_plus",
                   0, G.zona == Z_MONT_ACOES && G.idx == 1,
                   m->nSugestoes <= 0, alpha, Z_MONT_ACOES, 1);
    ax += w1 + 16.0f;
    desenhar_botao((GfxRect){ax, ay, w2, 56.0f}, b2, "aj_rotate-ccw",
                   0, G.zona == Z_MONT_ACOES && G.idx == 2,
                   0, alpha, Z_MONT_ACOES, 2);
  }

  /* Painel direito: QR + Codigo + Participantes ao vivo */
  {
    float px = dir.x + 32.0f;
    float py = dir.y + 28.0f;
    GfxRect qrCard = {px, py, 224.0f, 224.0f};
    GfxRect qrImg  = {px + 12.0f, py + 12.0f, 200.0f, 200.0f};
    float tx = px + 248.0f;
    float tw = dir.x + dir.w - 32.0f - tx;

    gfx_cor(qrCard, 0.08f, 0.98f, 0.98f, 0.99f, alpha);
    if (G.qrTex) {
      gfx_rect(qrImg, G.qrTex, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.0f, 1, 1, 1, alpha);
    }

    txt_tracking(TXT_ILHA_HORA, i18n("ENTRAR PELO CELULAR"),
                 GR_OURO_IR, GR_OURO_IG, GR_OURO_IB, tx, py + 4.0f, alpha, 1.8f);
    txt_bruto(TXT_V2_TIT, m->codigo, 250, 250, 252, tx, py + 32.0f, alpha);
    txt_bloco_bruto(TXT_ILHA_SUB,
                    i18n("Escaneie o código no celular para votar em segredo junto com a TV."),
                    188, 192, 200, tx, py + 104.0f, tw, 26.0f, alpha, 3);

    {
      GfxRect dot = {tx, py + 194.0f, 10.0f, 10.0f};
      const char *stTxt = m->conectado ? i18n("Sala ao vivo pronta") : i18n("Modo local nesta TV");
      if (m->conectado)
        gfx_cor(dot, 0.5f, 0.34f, 0.86f, 0.56f, alpha);
      else
        gfx_cor(dot, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.85f);
      txt_corta_bruto(TXT_ILHA_HORA, stTxt, 210, 212, 220,
                      tx + 18.0f, py + 188.0f, tw - 18.0f, alpha);
    }

    py += 256.0f;
    gfx_cor((GfxRect){px, py, dir.w - 64.0f, 1.0f}, 0.0f, 1.0f, 1.0f, 1.0f, alpha * 0.10f);
    py += 20.0f;
    txt_bruto(TXT_ILHA_SECAO, i18n("Quem está na rodada"), 240, 242, 246, px, py, alpha);
    py += 40.0f;

    for (i = 0; i < m->nMembros && py + 62.0f < dir.y + dir.h - 24.0f; i++) {
      const GrupoMembro *mb = &m->membros[i];
      GfxRect row = {px, py, dir.w - 64.0f, 56.0f};
      GfxRect av  = {row.x + 12.0f, row.y + 8.0f, 40.0f, 40.0f};
      const char *st = mb->online ? i18n("Na sala") : i18n("Offline");
      gfx_cor(row, 0.22f, 1.0f, 1.0f, 1.0f, alpha * 0.05f);
      svd_avatar(av, mb->avatar, mb->nome, mb->id, alpha);
      txt_corta_bruto(TXT_ILHA_NOME, mb->nome[0] ? mb->nome : i18n("Você"),
                      244, 244, 248, row.x + 64.0f, row.y + 8.0f, row.w - 190.0f, alpha);
      txt_corta_bruto(TXT_ILHA_HORA, mb->dispositivo[0] ? mb->dispositivo : i18n("Na TV"),
                      158, 162, 172, row.x + 64.0f, row.y + 32.0f, row.w - 190.0f, alpha);
      txt_corta_bruto(TXT_ILHA_HORA, st,
                      mb->online ? 130 : 148, mb->online ? 228 : 150, mb->online ? 164 : 158,
                      row.x + row.w - 96.0f, row.y + 18.0f, 84.0f, alpha);
      py += 64.0f;
    }
  }
}

static void desenhar_modal_sugerir(const GrupoMotor *m, float alpha) {
  GfxRect tela = {0.0f, 0.0f, 1920.0f, 1080.0f};
  GfxRect mod  = {440.0f, 168.0f, 1040.0f, 744.0f};
  float y = mod.y + 110.0f;
  int vis = 5;
  int i;

  if (!G.modalSugerir) return;

  gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, alpha * 0.72f);
  t21_ilha_folha(mod, T21_R_MODAL, alpha);

  txt_bruto(TXT_ILHA_TITULO, i18n("Sugerir título"), 246, 246, 250,
            mod.x + 36.0f, mod.y + 28.0f, alpha);
  txt_corta_bruto(TXT_ILHA_SUB, i18n("Escolha um título extra para entrar na pilha da rodada"),
                  174, 178, 188, mod.x + 36.0f, mod.y + 72.0f, mod.w - 72.0f, alpha);

  if (m->nSugestoes <= 0) {
    txt_bruto(TXT_ILHA_CORPO, i18n("Nenhuma sugestão extra disponível no momento."),
              186, 190, 198, mod.x + 36.0f, mod.y + 168.0f, alpha);
  } else {
    if (G.modalIdx < G.modalDesl) G.modalDesl = G.modalIdx;
    if (G.modalIdx >= G.modalDesl + vis) G.modalDesl = G.modalIdx - vis + 1;
    for (i = G.modalDesl; i < m->nSugestoes && i < G.modalDesl + vis; i++) {
      const GrupoCarta *s = &m->sugestoes[i];
      GfxRect row = {mod.x + 32.0f, y, mod.w - 64.0f, 96.0f};
      GfxRect minip = {row.x + 12.0f, row.y + 9.0f, 52.0f, 78.0f};
      int foc = (G.zona == Z_MODAL_SUG && G.modalIdx == i);
      int j, naPilha = 0;
      char meta[160] = {0};

      for (j = 0; j < m->nPilha; j++) {
        if (strcmp(m->pilha[j].imdb, s->imdb) == 0) { naPilha = 1; break; }
      }

      registrar_foco_mouse(row, Z_MODAL_SUG, i);
      if (foc) {
        gfx_cor(row, 0.16f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.22f);
        gfx_anel(row, 0.16f, 2.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.90f);
      } else {
        gfx_cor(row, 0.16f, 1.0f, 1.0f, 1.0f, alpha * 0.05f);
      }

      desenhar_poster(minip, s, 0.0f, 6.0f, alpha);
      txt_corta_bruto(TXT_ILHA_NOME, s->titulo, 246, 246, 250,
                      row.x + 82.0f, row.y + 18.0f, row.w - 260.0f, alpha);
      snprintf(meta, sizeof meta, "%d · %s · %s", s->ano, s->durLabel, s->generos);
      txt_corta_bruto(TXT_ILHA_HORA, meta, 174, 178, 188,
                      row.x + 82.0f, row.y + 52.0f, row.w - 260.0f, alpha);

      {
        const char *badge = naPilha ? i18n("Já na pilha") : i18n("Adicionar");
        GfxRect br = {row.x + row.w - 156.0f, row.y + 28.0f, 136.0f, 40.0f};
        desenhar_chip(br, badge, !naPilha && foc, foc && !naPilha, alpha, Z_MODAL_SUG, i);
      }
      y += 106.0f;
    }
  }

  {
    const char *fechar = i18n("Fechar");
    float fw = largura_botao_gr(fechar, "aj_x");
    desenhar_botao((GfxRect){mod.x + mod.w - 36.0f - fw, mod.y + mod.h - 78.0f, fw, 52.0f},
                   fechar, "aj_x", 0,
                   G.zona == Z_MODAL_SUG && G.modalIdx == m->nSugestoes,
                   0, alpha, Z_MODAL_SUG, m->nSugestoes);
  }
}

static void desenhar_votando(const GrupoMotor *m, float mar, float alpha) {
  GfxRect esq = {mar, 148.0f, 1116.0f, 796.0f};
  GfxRect dirTop = {mar + 1148.0f, 148.0f, 1920.0f - 2.0f * mar - 1148.0f, 344.0f};
  GfxRect dirBot = {mar + 1148.0f, 514.0f, 1920.0f - 2.0f * mar - 1148.0f, 430.0f};
  int i;

  t21_ilha_folha(esq, T21_R_MODAL, alpha);
  t21_ilha_folha(dirTop, T21_R_MODAL, alpha);
  t21_ilha_folha(dirBot, T21_R_MODAL, alpha);

  if (m->cartaAtual < m->nPilha && m->cartaAtual >= 0) {
    const GrupoCarta *c = &m->pilha[m->cartaAtual];
    int superDisp = grupo_motor_super_disponivel(m);
    GfxRect poster = {esq.x + 36.0f, esq.y + 42.0f, 336.0f, 504.0f}; /* exato 2:3 */
    float tx = poster.x + poster.w + 38.0f;
    float tw = esq.x + esq.w - 36.0f - tx;
    char cont[48], meta[256] = {0};

    desenhar_poster(poster, c, 0.0f, 16.0f, alpha);

    snprintf(cont, sizeof cont, i18n("Carta %d de %d"), m->cartaAtual + 1, m->nPilha);
    {
      float cw = medir_bruto_w(TXT_ILHA_SEG, cont) + 32.0f;
      GfxRect cr = {tx, esq.y + 42.0f, cw, 34.0f};
      gfx_cor(cr, 0.5f, 1.0f, 1.0f, 1.0f, alpha * 0.08f);
      txt_bruto(TXT_ILHA_SEG, cont, 232, 234, 240, cr.x + 16.0f, cr.y + 6.0f, alpha);

      {
        const char *spTxt = superDisp ? i18n("Super-voto disponível") : i18n("Super-voto usado");
        float sw = medir_bruto_w(TXT_ILHA_SEG, spTxt) + 36.0f;
        GfxRect sr = {cr.x + cw + 12.0f, cr.y, sw, 34.0f};
        if (superDisp) {
          gfx_cor(sr, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.16f);
          gfx_anel(sr, 0.5f, 1.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.72f);
          txt_bruto(TXT_ILHA_SEG, spTxt, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                    sr.x + 18.0f, sr.y + 6.0f, alpha);
        } else {
          gfx_cor(sr, 0.5f, 1.0f, 1.0f, 1.0f, alpha * 0.05f);
          txt_bruto(TXT_ILHA_SEG, spTxt, 146, 150, 160,
                    sr.x + 18.0f, sr.y + 6.0f, alpha);
        }
      }
    }

    txt_corta_bruto(TXT_V2_TIT, c->titulo, 248, 248, 252, tx, esq.y + 96.0f, tw, alpha);
    snprintf(meta, sizeof meta, "%d · %s · %s%s%s",
             c->ano, c->durLabel, c->generos,
             c->notaStr[0] ? " · " : "", c->notaStr);
    txt_corta_bruto(TXT_ILHA_CORPO, meta, 184, 188, 198, tx, esq.y + 164.0f, tw, alpha);

    if (c->motivo[0]) {
      float mw = medir_bruto_w(TXT_ILHA_SEG, c->motivo) + 64.0f;
      if (mw > tw) mw = tw;
      GfxRect mr = {tx, esq.y + 208.0f, mw, 38.0f};
      gfx_cor(mr, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.12f);
      gfx_icone((GfxRect){mr.x + 14.0f, mr.y + 9.0f, 20.0f, 20.0f},
                "aj_sparkles", GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha);
      txt_corta_bruto(TXT_ILHA_SEG, c->motivo, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                      mr.x + 42.0f, mr.y + 8.0f, mr.w - 56.0f, alpha);
    }

    txt_bloco_bruto(TXT_DET_SIN, c->pitch, 214, 218, 226,
                    tx, esq.y + 272.0f, tw, 32.0f, alpha, 5);

    /* Botoes tateis de voto */
    {
      float by = esq.y + esq.h - 102.0f;
      float bx = esq.x + 36.0f;
      const char *b0 = i18n("Passar");
      const char *b1 = i18n("Super-voto");
      const char *b2 = i18n("Topo");
      const char *b3 = i18n("Voltar");
      float w0 = largura_botao_gr(b0, "aj_x");
      float w1 = largura_botao_gr(b1, "aj_star");
      float w2 = largura_botao_gr(b2, "aj_thumbs-up");
      float w3 = largura_botao_gr(b3, "aj_arrow-left");

      desenhar_botao((GfxRect){bx, by, w0, 62.0f}, b0, "aj_x",
                     0, G.zona == Z_VOT_ACOES && G.idx == 0, 0, alpha, Z_VOT_ACOES, 0);
      bx += w0 + 16.0f;
      desenhar_botao((GfxRect){bx, by, w1, 62.0f}, b1, "aj_star",
                     0, G.zona == Z_VOT_ACOES && G.idx == 1, !superDisp, alpha, Z_VOT_ACOES, 1);
      bx += w1 + 16.0f;
      desenhar_botao((GfxRect){bx, by, w2, 62.0f}, b2, "aj_thumbs-up",
                     1, G.zona == Z_VOT_ACOES && G.idx == 2, 0, alpha, Z_VOT_ACOES, 2);
      bx += w2 + 16.0f;
      desenhar_botao((GfxRect){bx, by, w3, 62.0f}, b3, "aj_arrow-left",
                     0, G.zona == Z_VOT_ACOES && G.idx == 3, 0, alpha, Z_VOT_ACOES, 3);
    }
  } else {
    const char *t1 = i18n("Suas escolhas estão fechadas!");
    const char *t2 = i18n("Aguardando os colegas terminarem para revelar os votos.");
    const char *b0 = i18n("Fechar e revelar agora");
    const char *b1 = i18n("Voltar última carta");
    float w0 = largura_botao_gr(b0, "aj_circle-check");
    float w1 = largura_botao_gr(b1, "aj_arrow-left");
    float bx = esq.x + (esq.w - (w0 + 16.0f + w1)) * 0.5f;

    gfx_icone((GfxRect){esq.x + esq.w * 0.5f - 32.0f, esq.y + 180.0f, 64.0f, 64.0f},
              "aj_circle-check", GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha);
    txt_bruto(TXT_ILHA_TITULO, t1, 246, 246, 250,
              esq.x + (esq.w - medir_bruto_w(TXT_ILHA_TITULO, t1)) * 0.5f,
              esq.y + 266.0f, alpha);
    txt_bruto(TXT_ILHA_CORPO, t2, 184, 188, 198,
              esq.x + (esq.w - medir_bruto_w(TXT_ILHA_CORPO, t2)) * 0.5f,
              esq.y + 324.0f, alpha);
    desenhar_botao((GfxRect){bx, esq.y + 420.0f, w0, 60.0f}, b0, "aj_circle-check",
                   1, G.zona == Z_VOT_ACOES && G.idx == 0, 0, alpha, Z_VOT_ACOES, 0);
    desenhar_botao((GfxRect){bx + w0 + 16.0f, esq.y + 420.0f, w1, 60.0f}, b1, "aj_arrow-left",
                   0, G.zona == Z_VOT_ACOES && G.idx == 1, 0, alpha, Z_VOT_ACOES, 1);
  }

  /* Topo direita: Sigilo dos colegas */
  {
    float px = dirTop.x + 28.0f;
    float py = dirTop.y + 24.0f;
    txt_bruto(TXT_ILHA_SECAO, i18n("Votos em segredo"), 242, 244, 248, px, py, alpha);
    txt_corta_bruto(TXT_ILHA_HORA, i18n("Ninguém vê as preferências antes da rodada fechar."),
                    162, 166, 176, px, py + 28.0f, dirTop.w - 56.0f, alpha);
    py += 62.0f;

    for (i = 0; i < m->nMembros && py + 52.0f < dirTop.y + dirTop.h - 46.0f; i++) {
      const GrupoMembro *mb = &m->membros[i];
      char progTxt[32];
      float frac = m->nPilha > 0 ? (float)mb->pos / (float)m->nPilha : 0.0f;
      if (frac > 1.0f) frac = 1.0f;
      if (mb->pronto) snprintf(progTxt, sizeof progTxt, "%s", i18n("Pronto"));
      else snprintf(progTxt, sizeof progTxt, i18n("%d de %d"), mb->pos, m->nPilha);

      svd_avatar((GfxRect){px, py + 4.0f, 34.0f, 34.0f}, mb->avatar, mb->nome, mb->id, alpha);
      txt_corta_bruto(TXT_ILHA_SEG, mb->nome[0] ? mb->nome : i18n("Colega"),
                      238, 240, 246, px + 46.0f, py + 2.0f, dirTop.w - 190.0f, alpha);
      txt_corta_bruto(TXT_ILHA_HORA, progTxt,
                      mb->pronto ? GR_OURO_IR : 162, mb->pronto ? GR_OURO_IG : 166,
                      mb->pronto ? GR_OURO_IB : 176,
                      dirTop.x + dirTop.w - 118.0f, py + 4.0f, 90.0f, alpha);
      plrui_trilho((GfxRect){px + 46.0f, py + 30.0f, dirTop.w - 102.0f, 5.0f},
                   frac, -1.0f, -1.0f, -1.0f, alpha);
      py += 50.0f;
    }

    if (m->nMembros > 1 && m->cartaAtual < m->nPilha) {
      const char *enc = i18n("Encerrar votação");
      float ew = largura_botao_gr(enc, "aj_circle-check");
      desenhar_botao((GfxRect){px, dirTop.y + dirTop.h - 54.0f, ew, 42.0f},
                     enc, "aj_circle-check", 0, G.zona == Z_VOT_EXTRA, 0,
                     alpha, Z_VOT_EXTRA, 0);
    }
  }

  /* Base direita: Sua fila pessoal */
  {
    float px = dirBot.x + 28.0f;
    float py = dirBot.y + 22.0f;
    txt_bruto(TXT_ILHA_SECAO, i18n("Sua fila"), 242, 244, 248, px, py, alpha);
    py += 38.0f;

    for (i = 0; i < m->nPilha && py + 46.0f < dirBot.y + dirBot.h - 14.0f; i++) {
      GfxRect row = {px, py, dirBot.w - 56.0f, 42.0f};
      char vt[24];
      int v = m->pilha[i].meuVoto;
      int cur = (i == m->cartaAtual);
      texto_voto(v, vt, sizeof vt);
      if (cur) {
        gfx_cor(row, 0.25f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.16f);
        gfx_anel(row, 0.25f, 1.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.72f);
      } else {
        gfx_cor(row, 0.25f, 1.0f, 1.0f, 1.0f, alpha * 0.04f);
      }
      txt_corta_bruto(TXT_ILHA_SEG, m->pilha[i].titulo, 238, 240, 246,
                      row.x + 14.0f, row.y + 10.0f, row.w - 130.0f, alpha);
      txt_corta_bruto(TXT_ILHA_HORA, vt,
                      v == GR_VOTO_SUPER ? GR_OURO_IR : (v == GR_VOTO_PASSO ? 140 : 210),
                      v == GR_VOTO_SUPER ? GR_OURO_IG : (v == GR_VOTO_PASSO ? 144 : 214),
                      v == GR_VOTO_SUPER ? GR_OURO_IB : (v == GR_VOTO_PASSO ? 152 : 222),
                      row.x + row.w - 102.0f, row.y + 11.0f, 88.0f, alpha);
      py += 48.0f;
    }
  }
}

static void desenhar_match(const GrupoMotor *m, float mar, float alpha) {
  GfxRect esq = {mar, 148.0f, 1056.0f, 796.0f};
  GfxRect dir = {mar + 1088.0f, 148.0f, 1920.0f - 2.0f * mar - 1088.0f, 796.0f};
  int i;

  t21_ilha_folha(esq, T21_R_MODAL, alpha);
  t21_ilha_folha(dir, T21_R_MODAL, alpha);

  if (m->semMatch || m->vencedorIdx < 0 || m->vencedorIdx >= m->nPilha) {
    const char *t1 = i18n("Nenhum título ganhou votos hoje");
    const char *t2 = i18n("Todo mundo passou os títulos desta rodada. Tente abrir os filtros ou sugerir algo novo.");
    const char *btn = i18n("Nova rodada");
    float bw = largura_botao_gr(btn, "aj_rotate-ccw");

    gfx_icone((GfxRect){esq.x + esq.w * 0.5f - 32.0f, esq.y + 210.0f, 64.0f, 64.0f},
              "aj_users", GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha);
    txt_bruto(TXT_ILHA_TITULO, t1, 246, 246, 250,
              esq.x + (esq.w - medir_bruto_w(TXT_ILHA_TITULO, t1)) * 0.5f,
              esq.y + 296.0f, alpha);
    txt_bloco_bruto(TXT_ILHA_CORPO, t2, 184, 188, 198,
                    esq.x + 120.0f, esq.y + 356.0f, esq.w - 240.0f, 32.0f, alpha, 3);
    desenhar_botao((GfxRect){esq.x + (esq.w - bw) * 0.5f, esq.y + 468.0f, bw, 60.0f},
                   btn, "aj_rotate-ccw", 1, 1, 0, alpha, Z_MATCH_ACOES, 1);
    return;
  }

  {
    const GrupoCarta *w = &m->pilha[m->vencedorIdx];
    int pts = grupo_motor_pontos_carta(m, m->vencedorIdx);
    GfxRect poster = {esq.x + 36.0f, esq.y + 42.0f, 296.0f, 444.0f};
    float tx = poster.x + poster.w + 38.0f;
    float tw = esq.x + esq.w - 36.0f - tx;
    char ptsTxt[48], meta[256] = {0}, votosTxt[256] = {0};
    const char *kicker = m->unanime ? i18n("UNANIMIDADE DO GRUPO") : i18n("ESCOLHA DA NOITE");

    desenhar_poster(poster, w, 1.0f, 16.0f, alpha);
    txt_tracking(TXT_ILHA_SECAO, kicker, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                 tx, esq.y + 42.0f, alpha, 2.0f);
    txt_corta_bruto(TXT_V2_TIT, w->titulo, 248, 248, 252, tx, esq.y + 82.0f, tw, alpha);

    snprintf(meta, sizeof meta, "%d · %s · %s%s%s",
             w->ano, w->durLabel, w->generos, w->notaStr[0] ? " · " : "", w->notaStr);
    txt_corta_bruto(TXT_ILHA_CORPO, meta, 184, 188, 198, tx, esq.y + 150.0f, tw, alpha);

    if (pts == 1) snprintf(ptsTxt, sizeof ptsTxt, i18n("%d ponto"), pts);
    else snprintf(ptsTxt, sizeof ptsTxt, i18n("%d pontos"), pts);
    {
      float pw = medir_bruto_w(TXT_ILHA_SEG, ptsTxt) + 32.0f;
      GfxRect pr = {tx, esq.y + 194.0f, pw, 36.0f};
      gfx_cor(pr, 0.5f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.20f);
      gfx_anel(pr, 0.5f, 1.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.80f);
      txt_bruto(TXT_ILHA_SEG, ptsTxt, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                pr.x + 16.0f, pr.y + 7.0f, alpha);
    }

    txt_bloco_bruto(TXT_DET_SIN, w->pitch, 214, 218, 226,
                    tx, esq.y + 252.0f, tw, 32.0f, alpha, 4);

    resumir_votos_carta(m, m->vencedorIdx, votosTxt, sizeof votosTxt);
    txt_bruto(TXT_ILHA_HORA, i18n("Votos revelados"), 158, 162, 172,
              esq.x + 36.0f, esq.y + 522.0f, alpha);
    txt_bloco_bruto(TXT_ILHA_CORPO, votosTxt, 232, 234, 240,
                    esq.x + 36.0f, esq.y + 548.0f, esq.w - 72.0f, 32.0f, alpha, 3);

    /* CTAs principais */
    {
      float by = esq.y + esq.h - 102.0f;
      float bx = esq.x + 36.0f;
      const char *b0 = i18n("Assistir agora juntos");
      const char *b1 = i18n("Nova rodada");
      float w0 = largura_botao_gr(b0, "aj_play");
      float w1 = largura_botao_gr(b1, "aj_rotate-ccw");

      desenhar_botao((GfxRect){bx, by, w0, 64.0f}, b0, "aj_play",
                     1, G.zona == Z_MATCH_ACOES && G.idx == 0, 0, alpha, Z_MATCH_ACOES, 0);
      desenhar_botao((GfxRect){bx + w0 + 18.0f, by, w1, 64.0f}, b1, "aj_rotate-ccw",
                     0, G.zona == Z_MATCH_ACOES && G.idx == 1, 0, alpha, Z_MATCH_ACOES, 1);
    }
  }

  /* Coluna direita: Tambem passaram perto */
  {
    float px = dir.x + 32.0f;
    float py = dir.y + 28.0f;
    txt_bruto(TXT_ILHA_SECAO, i18n("Também passaram perto"), 242, 244, 248, px, py, alpha);
    py += 44.0f;

    if (m->nRunners <= 0) {
      txt_bloco_bruto(TXT_ILHA_SUB,
                      i18n("Quando outro título receber votos, você pode promovê-lo aqui."),
                      166, 170, 180, px, py + 12.0f, dir.w - 64.0f, 26.0f, alpha, 3);
    } else {
      for (i = 0; i < m->nRunners && i < 2; i++) {
        int rIdx = m->runners[i];
        const GrupoCarta *rc;
        GfxRect card = {px, py, dir.w - 64.0f, 198.0f};
        GfxRect minip = {card.x + 14.0f, card.y + 15.0f, 112.0f, 168.0f};
        int foc = (G.zona == Z_MATCH_RUNNERS && G.idx == i);
        int rPts;
        char rPtsTxt[32], vRes[160];

        if (rIdx < 0 || rIdx >= m->nPilha) continue;
        rc = &m->pilha[rIdx];
        rPts = grupo_motor_pontos_carta(m, rIdx);
        registrar_foco_mouse(card, Z_MATCH_RUNNERS, i);

        if (foc) {
          gfx_cor(card, 0.12f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.18f);
          gfx_anel(card, 0.12f, 2.0f, GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha * 0.90f);
        } else {
          gfx_cor(card, 0.12f, 1.0f, 1.0f, 1.0f, alpha * 0.06f);
          gfx_anel(card, 0.12f, 1.0f, 1.0f, 1.0f, 1.0f, alpha * 0.12f);
        }

        desenhar_poster(minip, rc, foc ? 1.0f : 0.0f, 10.0f, alpha);
        txt_corta_bruto(TXT_ILHA_NOME, rc->titulo, 246, 246, 250,
                        card.x + 144.0f, card.y + 20.0f, card.w - 164.0f, alpha);

        if (rPts == 1) snprintf(rPtsTxt, sizeof rPtsTxt, i18n("%d ponto"), rPts);
        else snprintf(rPtsTxt, sizeof rPtsTxt, i18n("%d pontos"), rPts);
        txt_bruto(TXT_ILHA_SEG, rPtsTxt, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
                  card.x + 144.0f, card.y + 56.0f, alpha);

        resumir_votos_carta(m, rIdx, vRes, sizeof vRes);
        txt_bloco_bruto(TXT_ILHA_HORA, vRes, 180, 184, 194,
                        card.x + 144.0f, card.y + 88.0f, card.w - 164.0f, 22.0f, alpha, 2);

        {
          float pw = largura_botao_gr(i18n("Promover"), "aj_chevron-right");
          if (pw < 152.0f) pw = 152.0f;
          if (pw > card.w - 164.0f) pw = card.w - 164.0f;
          desenhar_botao((GfxRect){card.x + 144.0f, card.y + 140.0f, pw, 40.0f},
                         i18n("Promover"), "aj_chevron-right", 0, foc, 0,
                         alpha, Z_MATCH_RUNNERS, i);
        }
        py += 216.0f;
      }
    }
  }
}

static void desenhar_desempate(const GrupoMotor *m, float mar, float alpha) {
  int idx[2];
  float wCard = 788.0f;
  float hCard = 604.0f;
  float yCard = 216.0f;
  float xA = mar;
  float xB = 1920.0f - mar - wCard;
  int animIdx = -1;
  int c;
  char banner[160];

  idx[0] = m->desempate.idxA;
  idx[1] = m->desempate.idxB;

  if (G.sorteando && G.sorteoTotal > 0.0f) {
    float frac = 1.0f - (G.sorteoRest / G.sorteoTotal);
    animIdx = ((int)(frac * 12.0f)) & 1;
  }

  if (m->desempate.votosA == 1)
    snprintf(banner, sizeof banner, "%s",
             i18n("Empate no topo com 1 ponto. Escolham juntos ou girem o sorteio justo."));
  else
    snprintf(banner, sizeof banner,
             i18n("Empate no topo com %d pontos. Escolham juntos ou girem o sorteio justo."),
             m->desempate.votosA);
  txt_corta_bruto(TXT_ILHA_CORPO, banner, 214, 218, 226, mar, 156.0f,
                  1920.0f - 2.0f * mar, alpha);

  for (c = 0; c < 2; c++) {
    int pIdx = idx[c];
    const GrupoCarta *ct;
    GfxRect card = {c == 0 ? xA : xB, yCard, wCard, hCard};
    GfxRect poster = {card.x + 28.0f, card.y + 28.0f, 260.0f, 390.0f};
    float tx = poster.x + poster.w + 30.0f;
    float tw = card.x + card.w - 28.0f - tx;
    int foc = (G.sorteando && animIdx == c) || (!G.sorteando && G.zona == Z_DES_CONT && G.idx == c);
    char meta[160] = {0}, votos[220] = {0}, ptsTxt[48];

    if (pIdx < 0 || pIdx >= m->nPilha) continue;
    ct = &m->pilha[pIdx];

    t21_ilha_folha(card, T21_R_MODAL, alpha);
    registrar_foco_mouse(card, Z_DES_CONT, c);
    if (foc)
      gfx_anel_fora(card, T21_R_MODAL / card.h, 4.0f, 3.0f,
                    GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha);

    desenhar_poster(poster, ct, foc ? 1.0f : 0.0f, 14.0f, alpha);
    txt_corta_bruto(TXT_ILHA_TITULO, ct->titulo, 248, 248, 252, tx, card.y + 34.0f, tw, alpha);
    snprintf(meta, sizeof meta, "%d · %s · %s", ct->ano, ct->durLabel, ct->generos);
    txt_corta_bruto(TXT_ILHA_SUB, meta, 174, 178, 188, tx, card.y + 90.0f, tw, alpha);

    {
      int cPts = (c == 0 ? m->desempate.votosA : m->desempate.votosB);
      if (cPts == 1) snprintf(ptsTxt, sizeof ptsTxt, i18n("%d ponto"), cPts);
      else snprintf(ptsTxt, sizeof ptsTxt, i18n("%d pontos"), cPts);
    }
    txt_bruto(TXT_ILHA_SECAO, ptsTxt, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
              tx, card.y + 132.0f, alpha);
    txt_bloco_bruto(TXT_ILHA_CORPO, ct->pitch, 210, 214, 222,
                    tx, card.y + 174.0f, tw, 30.0f, alpha, 4);

    resumir_votos_carta(m, pIdx, votos, sizeof votos);
    txt_bloco_bruto(TXT_ILHA_SEG, votos, 224, 226, 234,
                    card.x + 28.0f, card.y + 444.0f, card.w - 56.0f, 26.0f, alpha, 2);

    desenhar_botao((GfxRect){card.x + 28.0f, card.y + card.h - 82.0f, 220.0f, 54.0f},
                   i18n("Escolher este"), "aj_check", 0, foc, G.sorteando,
                   alpha, Z_DES_CONT, c);
  }

  /* Medalhao central VS */
  {
    GfxRect vs = {916.0f, yCard + hCard * 0.5f - 44.0f, 88.0f, 88.0f};
    const char *vsTxt = i18n("VS");
    gfx_cor(vs, 0.5f, GR_BG_R, GR_BG_G, GR_BG_B, alpha * 0.96f);
    gfx_anel(vs, 0.5f, G.sorteando ? 3.5f : 2.0f,
             GR_OURO_R, GR_OURO_G, GR_OURO_B, alpha);
    txt_bruto(TXT_ILHA_SECAO, vsTxt, GR_OURO_IR, GR_OURO_IG, GR_OURO_IB,
              vs.x + (vs.w - medir_bruto_w(TXT_ILHA_SECAO, vsTxt)) * 0.5f,
              vs.y + 30.0f, alpha);
  }

  /* Barra inferior do sorteio justo */
  {
    const char *b0 = G.sorteando ? i18n("Sorteando com justiça...") : i18n("Girar sorteio justo");
    const char *b1 = i18n("Nova rodada");
    float w0 = largura_botao_gr(b0, "aj_shuffle");
    float w1 = largura_botao_gr(b1, "aj_rotate-ccw");
    float bx = 960.0f - (w0 + 18.0f + w1) * 0.5f;
    float by = 856.0f;

    desenhar_botao((GfxRect){bx, by, w0, 62.0f}, b0, "aj_shuffle",
                   1, G.sorteando || (G.zona == Z_DES_ACOES && G.idx == 0),
                   G.sorteando, alpha, Z_DES_ACOES, 0);
    desenhar_botao((GfxRect){bx + w0 + 18.0f, by, w1, 62.0f}, b1, "aj_rotate-ccw",
                   0, !G.sorteando && G.zona == Z_DES_ACOES && G.idx == 1,
                   G.sorteando, alpha, Z_DES_ACOES, 1);
  }
}

static void executar_acao(int zona, int idx) {
  const GrupoMotor *m = grupo_motor();
  GrupoFiltro f = m->filtro;

  if (G.sorteando) {
    G.sorteando = 0;
    G.sorteoRest = 0.0f;
    resetar_foco_fase(m);
    return;
  }

  if (zona == Z_MODAL_SUG) {
    if (idx < m->nSugestoes) {
      if (grupo_sugerir(idx)) {
        G.modalSugerir = 0;
        G.zona = Z_MONT_ACOES;
        G.idx = 0;
      }
    } else {
      G.modalSugerir = 0;
      G.zona = Z_MONT_ACOES;
      G.idx = 1;
    }
    return;
  }

  if (zona == Z_MONT_TIPO) {
    f.tipo = idx;
    grupo_aplicar_filtro(f);
  } else if (zona == Z_MONT_DUR) {
    f.dur = idx;
    grupo_aplicar_filtro(f);
  } else if (zona == Z_MONT_CLIMA) {
    static const unsigned bits[5] = {
      GR_CLIMA_QUALQUER, GR_CLIMA_PENSAR, GR_CLIMA_EPICO, GR_CLIMA_TENSO, GR_CLIMA_LEVE
    };
    if (idx == 0) f.climas = GR_CLIMA_QUALQUER;
    else {
      f.climas ^= bits[idx];
      if (f.climas == 0u) f.climas = GR_CLIMA_QUALQUER;
    }
    grupo_aplicar_filtro(f);
  } else if (zona == Z_MONT_ACOES) {
    if (idx == 0) {
      if (m->nPilha > 0) grupo_abrir_votacao();
      else { G.idx = 2; }
    } else if (idx == 1) {
      if (m->nSugestoes > 0) {
        G.modalSugerir = 1;
        G.modalIdx = 0;
        G.modalDesl = 0;
        G.zona = Z_MODAL_SUG;
      }
    } else if (idx == 2) {
      grupo_limpar_filtros();
    }
  } else if (zona == Z_VOT_ACOES) {
    if (m->cartaAtual >= m->nPilha) {
      if (idx == 0) grupo_fechar_votacao();
      else grupo_voltar_voto();
    } else {
      if (idx == 0) grupo_votar(GR_VOTO_PASSO);
      else if (idx == 1) {
        if (grupo_votar(GR_VOTO_SUPER)) G.idx = 2; /* foco nao fica preso em botao desabilitado */
      }
      else if (idx == 2) grupo_votar(GR_VOTO_TOPO);
      else if (idx == 3) grupo_voltar_voto();
      if (grupo_motor()->fase == GR_VOTANDO &&
          grupo_motor()->cartaAtual >= grupo_motor()->nPilha)
        G.idx = 0;
    }
  } else if (zona == Z_VOT_EXTRA) {
    grupo_fechar_votacao();
  } else if (zona == Z_MATCH_ACOES) {
    if (idx == 0) grupo_pedir_assistir();
    else if (idx == 1) grupo_nova_rodada();
  } else if (zona == Z_MATCH_RUNNERS) {
    if (idx >= 0 && idx < m->nRunners) {
      if (grupo_promover(m->runners[idx])) {
        G.zona = Z_MATCH_ACOES;
        G.idx = 0;
      }
    }
  } else if (zona == Z_DES_CONT) {
    grupo_desempate_escolher(idx);
  } else if (zona == Z_DES_ACOES) {
    if (idx == 0) {
      if (grupo_desempate_sortear()) {
        if (!ajustes_animacoes_reduzidas_usuario()) {
          G.sorteando = 1;
          G.sorteoTotal = 0.95f;
          G.sorteoRest = 0.95f;
          G.ultimaFase = GR_DESEMPATE;
        }
      }
    } else if (idx == 1) {
      grupo_nova_rodada();
    }
  }

  m = grupo_motor();
  if (!G.sorteando && m->fase != G.ultimaFase) resetar_foco_fase(m);
}

static int lidar_dpad(SDL_Keycode k) {
  const GrupoMotor *m = grupo_motor();
  GrupoFase f = fase_visual_atual(m);

  if (G.sorteando) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      G.sorteando = 0;
      G.sorteoRest = 0.0f;
      resetar_foco_fase(m);
    }
    return 1;
  }

  if (G.modalSugerir) {
    int maxIdx = m->nSugestoes; /* ultimo indice = Fechar */
    if (k == SDLK_UP) {
      if (G.modalIdx > 0) G.modalIdx--;
    } else if (k == SDLK_DOWN) {
      if (G.modalIdx < maxIdx) G.modalIdx++;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      executar_acao(Z_MODAL_SUG, G.modalIdx);
    }
    return 1;
  }

  if (f == GR_MONTANDO) {
    if (k == SDLK_DOWN) {
      if (G.zona == Z_MONT_TIPO) { G.zona = Z_MONT_DUR; if (G.idx > 2) G.idx = 2; }
      else if (G.zona == Z_MONT_DUR) { G.zona = Z_MONT_CLIMA; }
      else if (G.zona == Z_MONT_CLIMA) {
        G.zona = Z_MONT_ACOES;
        G.idx = m->nPilha > 0 ? 0 : 2;
      }
    } else if (k == SDLK_UP) {
      if (G.zona == Z_MONT_ACOES) { G.zona = Z_MONT_CLIMA; if (G.idx > 4) G.idx = 4; }
      else if (G.zona == Z_MONT_CLIMA) { G.zona = Z_MONT_DUR; if (G.idx > 2) G.idx = 2; }
      else if (G.zona == Z_MONT_DUR) { G.zona = Z_MONT_TIPO; if (G.idx > 2) G.idx = 2; }
    } else if (k == SDLK_LEFT) {
      if (G.idx > 0) G.idx--;
    } else if (k == SDLK_RIGHT) {
      int lim = (G.zona == Z_MONT_CLIMA) ? 4 : 2;
      if (G.idx < lim) G.idx++;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_VOTANDO) {
    if (m->cartaAtual >= m->nPilha) {
      if (k == SDLK_LEFT && G.idx > 0) G.idx--;
      else if (k == SDLK_RIGHT && G.idx < 1) G.idx++;
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
        executar_acao(Z_VOT_ACOES, G.idx);
      return 1;
    }
    if (k == SDLK_LEFT && G.zona == Z_VOT_ACOES) {
      if (G.idx > 0) G.idx--;
      if (G.idx == 1 && !grupo_motor_super_disponivel(m)) G.idx = 0;
    } else if (k == SDLK_RIGHT && G.zona == Z_VOT_ACOES) {
      if (G.idx < 3) G.idx++;
      if (G.idx == 1 && !grupo_motor_super_disponivel(m)) G.idx = 2;
    } else if (k == SDLK_DOWN && G.zona == Z_VOT_ACOES && m->nMembros > 1) {
      G.zona = Z_VOT_EXTRA;
      G.idx = 0;
    } else if (k == SDLK_UP && G.zona == Z_VOT_EXTRA) {
      G.zona = Z_VOT_ACOES;
      G.idx = 2;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_MATCH) {
    if (m->semMatch || m->vencedorIdx < 0) {
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
        executar_acao(Z_MATCH_ACOES, 1);
      return 1;
    }
    if (k == SDLK_LEFT) {
      if (G.zona == Z_MATCH_ACOES && G.idx > 0) G.idx--;
      else if (G.zona == Z_MATCH_RUNNERS) { G.zona = Z_MATCH_ACOES; G.idx = 0; }
    } else if (k == SDLK_RIGHT) {
      if (G.zona == Z_MATCH_ACOES) {
        if (G.idx == 0) G.idx = 1;
        else if (m->nRunners > 0) { G.zona = Z_MATCH_RUNNERS; G.idx = 0; }
      }
    } else if (k == SDLK_DOWN && G.zona == Z_MATCH_RUNNERS) {
      if (G.idx + 1 < m->nRunners) G.idx++;
    } else if (k == SDLK_UP && G.zona == Z_MATCH_RUNNERS) {
      if (G.idx > 0) G.idx--;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_DESEMPATE) {
    if (k == SDLK_DOWN && G.zona == Z_DES_CONT) {
      G.zona = Z_DES_ACOES;
      G.idx = 0;
    } else if (k == SDLK_UP && G.zona == Z_DES_ACOES) {
      G.zona = Z_DES_CONT;
      G.idx = 0;
    } else if (k == SDLK_LEFT) {
      if (G.idx > 0) G.idx--;
    } else if (k == SDLK_RIGHT) {
      if (G.idx < 1) G.idx++;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  return 1;
}

void grupoui_abrir(void) {
  grupo_abrir_sessao();
  G.aberta = 1;
  G.modalSugerir = 0;
  G.modalIdx = 0;
  G.modalDesl = 0;
  G.sorteando = 0;
  G.sorteoRest = 0.0f;
  resetar_foco_fase(grupo_motor());
  if (ajustes_animacoes_reduzidas_usuario()) G.prog = 1.0f;
}

void grupoui_fechar(void) {
  G.aberta = 0;
  G.modalSugerir = 0;
  G.sorteando = 0;
  grupo_fechar_sessao();
  if (ajustes_animacoes_reduzidas_usuario()) G.prog = 0.0f;
}

int grupoui_aberta(void) {
  return G.aberta;
}

int grupoui_evento_sdl(const SDL_Event *e) {
  const GrupoMotor *m;
  if (!G.aberta || !e) return 0;

  if (nv_tecla_voltar(e)) {
    if (e->type != SDL_KEYDOWN) return 1;
    if (G.sorteando) {
      G.sorteando = 0;
      G.sorteoRest = 0.0f;
      return 1;
    }
    if (G.modalSugerir) {
      G.modalSugerir = 0;
      G.zona = Z_MONT_ACOES;
      G.idx = 1;
      return 1;
    }
    m = grupo_motor();
    if (m->fase == GR_VOTANDO) {
      grupo_voltar_voto();
      m = grupo_motor();
      if (m->fase != G.ultimaFase) resetar_foco_fase(m);
      return 1;
    }
    grupoui_fechar();
    return 1;
  }

  if (e->type == SDL_KEYDOWN) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN ||
        k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      ponteiro_ocultar();
      return lidar_dpad(k);
    }
  }
  return 0;
}

void grupoui_atualizar(float dt, Uint32 agora) {
  const GrupoMotor *m;
  if (G.aberta) grupo_atualizar((uint32_t)agora);
  G.prog = t21_entrada(G.prog, dt, G.aberta);
  if (G.aberta) G.prog = mola_aproximar(G.prog, 1.0f, 14.0f, dt);

  if (G.sorteando) {
    if (ajustes_animacoes_reduzidas_usuario()) {
      G.sorteoRest = 0.0f;
      G.sorteando = 0;
    } else {
      G.sorteoRest -= dt;
      if (G.sorteoRest <= 0.0f) {
        G.sorteoRest = 0.0f;
        G.sorteando = 0;
      }
    }
    if (!G.sorteando) resetar_foco_fase(grupo_motor());
  }

  m = grupo_motor();
  if (G.aberta && !G.sorteando && m->fase != G.ultimaFase) {
    resetar_foco_fase(m);
  }
}

void grupoui_desenhar(Uint32 agora) {
  const GrupoMotor *m;
  GrupoFase fase;
  float alpha, mar, cw;
  (void)agora;

  if (!G.aberta && G.prog <= 0.01f) return;

  m = grupo_motor();
  fase = fase_visual_atual(m);
  alpha = G.prog > 0.0f ? G.prog : 1.0f;
  if (alpha > 1.0f) alpha = 1.0f;

  qr_sincronizar(m);
  ESCALA_REAL_INI();
  ponteiro_camada();
  ajustes_area_conteudo(NV_CONTENT_PAD, NV_LEGACY_CONTENT_RIGHT, &mar, &cw);
  (void)cw;

  desenhar_wash(m, fase, alpha);
  desenhar_cabecalho(m, fase, mar, alpha);

  if (fase == GR_MONTANDO) desenhar_montando(m, mar, alpha);
  else if (fase == GR_VOTANDO) desenhar_votando(m, mar, alpha);
  else if (fase == GR_DESEMPATE) desenhar_desempate(m, mar, alpha);
  else desenhar_match(m, mar, alpha);

  if (G.modalSugerir) desenhar_modal_sugerir(m, alpha);

  /* Dicas de controle no rodape */
  {
    const char *teclas[3] = { "Setas", "OK", "Voltar" };
    const char *rotulos[3] = {
      "Navegar",
      fase == GR_VOTANDO ? "Votar" : "Selecionar",
      G.modalSugerir ? "Fechar" : (fase == GR_VOTANDO ? "Carta anterior" : "Fechar")
    };
    plrui_dicas(teclas, rotulos, 3, mar, 1026.0f, 0, alpha);
  }

  ESCALA_REAL_FIM();
}

int grupoui_pediu_assistir_juntos(char *imdbOut, size_t nImdb,
                                  char *tituloOut, size_t nTit) {
  return grupo_consumir_assistir(imdbOut, nImdb, tituloOut, nTit);
}

int grupoui_codigo_ativo(char *cod, size_t n) {
  const GrupoMotor *m;
  if (!cod || n == 0) return 0;
  cod[0] = '\0';
  if (!G.aberta) return 0;
  m = grupo_motor();
  if (!m->codigo[0]) return 0;
  snprintf(cod, n, "%s", m->codigo);
  return 1;
}

GrupoFase grupoui_fase_atual(void) {
  return grupo_motor()->fase;
}

void grupoui_teste_esquecer(void) {
  if (G.qrTex) {
    glDeleteTextures(1, &G.qrTex);
    G.qrTex = 0;
  }
  memset(&G, 0, sizeof G);
  grupo_encerrar();
}

GrupoMotor *grupoui_teste_motor_mut(void) {
  return grupo_motor_mut();
}

void grupoui_teste_foco(int *zona, int *idx) {
  if (zona) *zona = G.zona;
  if (idx) *idx = G.idx;
}

void grupoui_teste_modal_sugerir(int *aberta, int *idx) {
  if (aberta) *aberta = G.modalSugerir;
  if (idx) *idx = G.modalIdx;
}

int grupoui_teste_sorteando(void) {
  return G.sorteando;
}

unsigned grupoui_teste_qr_tex(void) {
  return (unsigned)G.qrTex;
}

int grupoui_teste_ultimo_qr_url(char *dst, size_t n) {
  if (!dst || n == 0) return 0;
  dst[0] = '\0';
  if (!G.qrUrlCache[0]) return 0;
  snprintf(dst, n, "%s", G.qrUrlCache);
  return 1;
}
