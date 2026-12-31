// ASSISTIR JUNTOS "PLATEIA" (proposta de 24/12): a sala na propria pagina do
// titulo, a contagem que entra em foco, a conversa sob a Ilha, a regua na
// pilula, a escrita, o painel que nasce da Ilha e o resumo do fim.
//
// Incluido por juntosui.c (usa os estaticos dele). Prototipo:
// docs/fluxos/fluxo10/plateia.html; movimento: docs/motion/README.md.
#include "movfoco.h"
#include "movimento.h"
#include "avrecorte.h"
#include "buscanorm.h"
#include "detail.h"
#include "dethero.h"
#include "teclado.h"
#include "logotitulo.h"
#include "perfilinfantil.h"
#include "badges.h"
#include "revela.h"

static MovFoco lobbyMov, reacMov;
static int okLobby, focoConv, plLista, plTecladoMeu;
static float tempoEntrada, convScroll, plFolhaW[2];
static Uint32 plCueDesde;
static void plListaAbrir(void), plListaFechar(void);
static int plListaNaTela(void);
static void plReguaApertar(int i);
static GfxRect telaReal(void) { return f10s_tela_real(&f10); }
static const CatItem *itemSala(void) { return f10s_item_sala(juntos_motor()); }
static void rostoMembro(const JsMembro *p, const char **url, const char **nome) {
  f10s_rosto_membro(&f10, juntos_motor(), p, url, nome);
}
static int membroSemFonte(int i, const JsMembro *p) {
  (void)i;
  return f10s_membro_sem_fonte(&f10, juntos_motor(), p);
}
static const char *nomeCelularAtual(void) {
  static char nome[96];
  if (f10.shotCelNome[0]) return f10.shotCelNome;
  if (f10.convCelNome[0]) return f10.convCelNome;
  return f10s_companion_obter_alvo(&f10, NULL, 0, nome, sizeof nome) ? nome : NULL;
}
static int convModoAtual(void) {
  return f10.convCelAtivo ? 3 : f10s_conv_modo(&f10, f10AgoraMs());
}
static void convidarAmigo(int i) {
  const JsMotor *m = juntos_motor();
  Uint32 em;
  if (!m || i < 0 || i >= f10.nAmigos || f10.amigos[i].marcado || jsm_membro(m, f10.amigos[i].id)) return;
  if (plEnvioDe(f10.amigos[i].id, &em) == PL_ENVIANDO) return;
  const char *ids[] = { f10.amigos[i].id };
  plEnvioPor(f10.amigos[i].id, PL_ENVIANDO);
  if (!juntos_convidar(ids, 1)) plEnvioPor(f10.amigos[i].id, PL_ERRO);
}
static void pontFocarReacao(int linha, int col) { (void)linha; if (f10.camada == F10_CAM_REACOES) foco = col; }
static void pontAtivarReacao(int linha, int col) { (void)linha; if (f10.camada == F10_CAM_REACOES) plReguaApertar(col); }
static void pontFocarConvite(int a, int b);
static void pontAtivarConvite(int a, int b);
static const char *rotuloBotao(int b) {
  switch (b) {
    case F10_ACT_COMECAR:      // sem sala no servidor ainda nao ha o que comecar: o botao diz
      if (!juntos_motor() || !juntos_motor()->temSala) return i18n("Preparando…");
      return f10s_todos_prontos(&f10, juntos_motor()) ? i18n("Começar juntos") : i18n("Começar agora");
    case F10_ACT_CONVIDAR: return i18n("Convidar");
    case F10_ACT_AJUSTES: return i18n("Ajustes da sala");
    case F10_ACT_ESCOLHER_FONTE: return i18n("Escolher fonte");
    case F10_ACT_TENTAR_NOVO: return i18n("Tentar de novo");
    case F10_ACT_ENCERRAR_SALA: return i18n("Encerrar sala");
    default: return i18n("Sair da sala");
  }
}
static const char *frase(const char *k) {
  if (!strcmp(k, "pausa_rapidinho")) return i18n("Pausa rapidinho");
  if (!strcmp(k, "volta_um_pouco")) return i18n("Volta um pouco");
  if (!strcmp(k, "legenda")) return i18n("Legenda?");
  if (!strcmp(k, "ja_volto")) return i18n("Já volto");
  if (!strcmp(k, "que_cena")) return i18n("Que cena!");
  if (!strcmp(k, "volta_10s")) return i18n("Volta 10 s?");
  return "";
}
#include "focus.h"
static float linhaCentro(TxtEstilo es, const char *s, float cx, float y, uint32_t tok, float a, float maxW) {
  return f10s_texto_centro_tok(es, s, cx, y, tok, a, maxW);
}
static const char *fraseEspera(const JsMembro *p) {
  if (!p->on) return i18n("%s está ausente.");
  if (!strcmp(p->st, "procurando")) return i18n("%s está procurando fonte.");
  if (!strcmp(p->st, "carregando")) return i18n("%s está carregando o título.");
  if (!strcmp(p->st, "entrando")) return i18n("%s está entrando.");
  if (!strcmp(p->st, "semfonte")) return i18n("%s está sem fonte.");
  if (!strcmp(p->st, "erro")) return i18n("%s teve um erro.");
  return i18n("%s está se preparando.");
}
static float ilhaCompactaW(void) {
  char h[16];
  obterHoraTexto(h, sizeof h);
  return rel_largura(h);
}

static int temLinhaCelularConvite(void) {
  return nomeCelularAtual() != NULL;
}

static int convItemValido(int f, int modo) {
  if (f == -3) return f10.nAmigos > 3;      // "Buscar amigo"
  if (f == -2) return modo == 1;
  if (f == -1) return modo == 2 || temLinhaCelularConvite();
  return f >= 0 && f < f10.nAmigos && (f < 8);
}

static int convPrimeiroFoco(int modo, const JsMotor *m) {
  if (modo == 1) return -2;
  for (int i = 0; i < f10.nAmigos && (i < 8); i++) {
    int dentro = 0;
    for (int j = 0; m && j < m->sala.n; j++) dentro |= !strcmp(m->sala.m[j].id, f10.amigos[i].id);
    if (!dentro) return i;
  }
  if (f10.nAmigos > 0) return 0;
  return -1;
}
static void pontFocarConvite(int a, int b) {
  (void)b;
  if (f10.camada == F10_CAM_SALA && f10.mostrarConvite && convItemValido(a, convModoAtual())) focoConv = a;
}
static void pontAtivarConvite(int a, int b) {
  const JsMotor *m = juntos_motor();
  int modo = convModoAtual();
  (void)b;
  if (f10.camada != F10_CAM_SALA || !f10.mostrarConvite || !convItemValido(a, modo)) return;
  focoConv = a;
  if (a == -3) plListaAbrir();
  else if (a == -2) { f10s_qr_solicitar_novo(&f10, f10AgoraMs()); f10.forcarQr = 1; }
  else if (a == -1) {
    if (modo == 2) {
      f10.forcarQr = 1;
      f10s_qr_solicitar_novo(&f10, f10AgoraMs());
      focoConv = convPrimeiroFoco(convModoAtual(), m);
    } else {
      f10s_enviar_companion(&f10, f10AgoraMs());
    }
  } else convidarAmigo(a);
}

static float plForma(float t, float w, float z) {
  if (ajustes_animacoes_reduzidas_usuario() || anim_politica_reduzida) return t >= 0 ? 1.0f : 0.0f;
  if (t <= 0.0f) return 0.0f;
  if (z >= 0.999f) return 1.0f - (1.0f + w * t) * expf(-w * t);
  { float a = z * w, q = w * sqrtf(1.0f - z * z);
    return 1.0f - expf(-a * t) * (cosf(q * t) + a / q * sinf(q * t)); }
}
static float plSeg(Uint32 desde) { return desde ? (float)(Uint32)(agoraUlt - desde) / 1000.0f : 0.0f; }

// Sem desfoque animado (pedido do dono): o movimento e a opacidade ficam.
#define PL_TROCA(raio, alfa) MOV_DESFOCA(0.0f, alfa)
// O que a linha mostra: enviando, enviado, erro ou a pessoa ja na sala.
typedef struct { const char *texto, *icone; unsigned cor; int estado; float t; } PlSinal;
static PlSinal plSinal(const char *id, int marcado, int dentro) {
  Uint32 em = 0;
  PlSinal v = { NULL, NULL, NV_C_GLASS_FG_66, plEnvioDe(id, &em), 0 };
  v.t = em ? plSeg(em) : 9;
  if (dentro) { v.texto = i18n("Na sala"); v.icone = "aj_check"; v.cor = NV_C_PRESSURE_OK; v.estado = PL_ENVIADO; }
  else if (marcado || v.estado == PL_ENVIADO) { v.texto = i18n("Convite enviado"); v.icone = "aj_check"; v.cor = NV_C_PRESSURE_OK; v.estado = PL_ENVIADO; }
  else if (v.estado == PL_ENVIANDO) { v.texto = i18n("Enviando…"); v.cor = NV_C_GLASS_FG_88; }
  else if (v.estado == PL_ERRO) { v.texto = i18n("Não foi possível enviar agora."); v.icone = "aj_triangle-alert"; v.cor = NV_C_PRESSURE_WARN; }
  return v;
}
// O selo do estado num quadrado de centro (cx, cy): roda, estoura ou avisa.
static void plSinalIcone(PlSinal v, float cx, float cy, float lado, float a) {
  float r, g, b, al, k, o;
  if (v.estado == PL_ENVIANDO) {
    gfx_arco((GfxRect){ cx - lado * 0.5f, cy - lado * 0.5f, lado, lado }, 3, fmodf(agoraUlt / 800.0f, 1), 0.3f, 0.95f, 0.95f, 0.94f, a);
    return;
  }
  if (!v.icone) return;
  unpackTok(v.cor, &r, &g, &b, &al);
  k = plForma(v.t, 18, 0.55f); o = plForma(v.t, 5, 1);
  if (o < 0.98f) { float os = lado * (1 + 0.9f * o);
    gfx_anel((GfxRect){ cx - os * 0.5f, cy - os * 0.5f, os, os }, 0.5f, 2, r, g, b, 0.8f * (1 - o) * a); }
  if (k <= 0.02f) return;
  gfx_cor((GfxRect){ cx - lado * 0.5f * k, cy - lado * 0.5f * k, lado * k, lado * k }, 0.5f, r, g, b, a);
  gfx_icone((GfxRect){ cx - lado * 0.31f * k, cy - lado * 0.31f * k, lado * 0.62f * k, lado * 0.62f * k }, v.icone, 0.03f, 0.08f, 0.06f, a);
}
// O OK afunda e devolve; o erro balanca.
static MovPose plSinalPose(PlSinal v) {
  MovPose p = { 1, 0, 0 };
  if (ajustes_animacoes_reduzidas_usuario()) return p;
  if (v.t < 0.22f) p.s = 1 - 0.035f * sinf(v.t / 0.22f * 3.14159f);
  if (v.estado == PL_ERRO && v.t < 0.6f) p.dx = 7 * sinf(v.t * 46) * expf(-7 * v.t);
  return p;
}
// UM ITEM QUE APARECE: sobe 16 px e cresce o que falta; ao sair sobe 8. `v` 0..1. Parado, uma passada so.
static MovTap plItemIni(float v, int saindo, float cx, float cy) {
  MovTap t;
  GfxTransforma ant = gfx_transforma_ler();
  if (!ajustes_animacoes_reduzidas_usuario())
    gfx_transformar_sobre(cx, cy, 0.965f + 0.035f * v, 0, (1 - v) * (saindo ? -8.0f : 16.0f));
  t = movtap_ini(0.0f, v);
  (void)ant;
  return t;
}
#define PL_ITEM(v_, cx_, cy_) \
  for (GfxTransforma A_ = gfx_transforma_ler(), *B_ = &A_; B_; gfx_transforma_por(A_), B_ = NULL) \
    for (MovTap T_ = plItemIni((v_), 0, (cx_), (cy_)); movtap_prox(&T_);)

// TEXTO QUE ROLA: o velho sobe e desfoca, o novo entra por baixo.
typedef struct { char novo[200], velho[200]; Uint32 em; } PlRolo;
static float plRolo(PlRolo *q, const char *t, TxtEstilo es, float x, float y, float alinha, unsigned tok, float a, float maxW) {
  float cr, cg, cb, ca, v, u, h;
  TxtLinha l;
  int ir, ig, ib;
  if (strcmp(q->novo, t)) {
    // Um numero que anda ("42%") troca no lugar; so a frase nova rola.
    size_t n = strcspn(t, "0123456789"), m = strcspn(q->novo, "0123456789");
    if (!(n == m && n > 3 && !strncmp(t, q->novo, n)) ) {
      memcpy(q->velho, q->novo, sizeof q->velho); q->em = agoraUlt ? agoraUlt : 1;
    }
    snprintf(q->novo, sizeof q->novo, "%s", t);
  }
  unpackTok(tok, &cr, &cg, &cb, &ca);
  ir = (int)(cr * 255 + .5f); ig = (int)(cg * 255 + .5f); ib = (int)(cb * 255 + .5f);
  // O antigo sai em 70 ms e so entao o novo entra: os dois nunca se leem juntos.
  u = q->em ? 1 - anim_clamp(plSeg(q->em) / 0.07f, 0, 1) : 0; v = q->em ? plForma(plSeg(q->em) - 0.07f, 22, 1) : 1;
  if (q->velho[0] && u > 0.02f) {
    l = maxW > 0 ? txt_linha_corta(es, q->velho, ir, ig, ib, 255, maxW) : txt_linha(es, q->velho, ir, ig, ib, 255);
    PL_TROCA((1 - u) * 6, u) txt_desenhar_alpha(l, x - l.w * alinha, y - (1 - u) * 12, a * ca);
  }
  l = maxW > 0 ? txt_linha_corta(es, t, ir, ig, ib, 255, maxW) : txt_linha(es, t, ir, ig, ib, 255);
  h = (float)l.w;
  PL_TROCA((1 - v) * 6, v) txt_desenhar_alpha(l, x - l.w * alinha, y + (1 - v) * 12, a * ca);
  return h;
}

// --- pecas ------------------------------------------------------------------------------
static char plDir[400];
void juntosui_arte(const char *dir) { snprintf(plDir, sizeof plDir, "%s", dir ? dir : ""); }

#define PL_NOME TXT_PAPEL_BODY
#define PL_ESTADO TXT_G19M
static float plDt;                 // o passo do quadro, para o que e suave por taxa
static float plRec, plRecV;        // 0..1: a pagina recua atras da folha

static void plEmoji(const char *k, float cx, float cy, float lado, float gestoS, float a) {
  char p[520];
  GLuint t;
  float s = 1, dx = 0, rot = 0;
  if (a <= 0.004f || !k[0]) return;
  snprintf(p, sizeof p, "%s/juntos/%s.png", plDir, k);
  t = tex_obter_larg(p, 64.0f);
  if (!t) return;
  // Cada reacao se move como o que ela e; uma vez, e some em 1,2 s.
  if (gestoS > 0.0f && gestoS < 1.8f && !ajustes_animacoes_reduzidas_usuario()) {
    float d = expf(-2.2f * gestoS);
    if (!strcmp(k, "coracao")) s = 1 + 0.38f * fmaxf(0, sinf(gestoS * 11)) * d;
    else if (!strcmp(k, "risada")) rot = 0.26f * sinf(gestoS * 21) * d;
    else if (!strcmp(k, "susto")) dx = 3.4f * sinf(gestoS * 52) * d;
    else if (!strcmp(k, "palmas")) s = 1 + 0.20f * fabsf(sinf(gestoS * 16)) * d;
    else rot = -0.32f * sinf(gestoS * 8) * d;
  }
  if (rot != 0.0f) {
    GfxTransforma tr = gfx_transforma_ler();
    float gx = cx, gy = cy;
    if (tr.on) { gx = tr.ox + (cx - tr.ox) * tr.s + tr.dx; gy = tr.oy + (cy - tr.oy) * tr.s + tr.dy; }
    gfx_girar(rot, gx, gy);
  }
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ cx - lado * s * 0.5f + dx, cy - lado * s * 0.5f, lado * s, lado * s }, t, GFX_TEXTO,
           0, 0, 0, 0, 1, 1, 1, a);
  if (rot != 0.0f) gfx_sem_girar();
}

// Rosto de alguem: a foto, ou a inicial na cor dele.
// Sem fundo e sem contorno (dono, 24/12). O desenho recortado; a foto, em
// circulo; sem foto, a inicial.
static void plRosto(GfxRect r, const char *id, const char *nome, const char *av, float a) {
  if (a <= 0.004f || r.w < 1.0f) return;
  if (avrec_desenhar(r, av, a)) return;
  if (av && av[0]) {
    GLuint t = tex_obter_larg(av, 96.0f);
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(av);
      gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, a);
      gfx_tex_aspect_atual = 0.0f;
      return;
    }
  }
  rec_avatar(r, NULL, nome && nome[0] ? nome : "?", id, a);
}

// O material da Ilha, um so para a pilula e para as folhas: vidro escurecido,
// luz no canto e um fio na borda.
static void plVidro(GfxRect R, float a) {
  float raio = fminf(36.0f, R.h * 0.5f) / R.h;
  gfx_sombra_caixa(R, raio * R.h, 0, 14, 40, f10s_pack_rgba(0, 0, 0, (int)(110 * a)));
  if (ajustes_vidro()) { gfx_vidro_painel(R, raio, 0.80f, a); gfx_cor(R, raio, GFX_TOK_RGB(NV_C_GLASS_BG), 0.46f * a); }
  else corTok(R, raio, NV_C_GLASS_SOLID, a);
  gfx_luz_canto(R, raio, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.05f * a);
  gfx_anel(R, raio, 1, 1, 1, 1, 0.09f * a);
}

// OS ROSTOS ACENDEM: a sombra desce pela foto numa faixa macia. `luz` 0..1.
static void plSombraRosto(GfxRect av, const char *url, float luz, float a) {
  GLuint rec = avrec_textura(url);      // recortado: a sombra tem a forma do desenho
  const int N = 12;
  float c = av.y + av.h * (1.12f - luz * 1.24f), m = av.h * 0.14f;      // o corte e a meia-luz em volta
  GfxRect d = { av.x - 0.6f, av.y - 0.6f, av.w + 1.2f, av.h + 1.2f };
  int i;
  if (luz >= 0.999f) return;
  for (i = -1; i < N; i++) {
    float y0 = i < 0 ? av.y - 2 : c - m + 2 * m * i / N, y1 = i < 0 ? c - m : c - m + 2 * m * (i + 1) / N;
    float f = i < 0 ? 1 : 1 - anim_suave((i + 0.5f) / N);
    GfxRecorteAnt q;
    if (y0 < av.y - 2) y0 = av.y - 2;
    if (y1 > av.y + av.h + 2) y1 = av.y + av.h + 2;
    if (y1 - y0 < 0.2f) continue;
    q = gfx_recorte_dentro(av.x - 2, y0, av.w + 4, y1 - y0);
    if (rec) { gfx_tex_aspect_atual = 0.0f; gfx_rect(av, rec, GFX_MARCA, 0, 0, 0, 0, 0.030f, 0.040f, 0.050f, 0.86f * f * a); }
    else gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.84f * f * a);
    gfx_recorte_voltar(q);
  }
}

// Botao da pagina: a pilula (com rotulo) ou o circular. Foco no acento do app.
static void plBotao(GfxRect r, const char *icone, PlRolo *rolo, const char *rot, float f, const MovFoco *mf, int i, int desab, float a) {
  float fr, fg, fb, fa, k = mf && i >= 0 && i < MOVF_N ? mf->k[i] : 0;
  if (desab) a *= 0.38f;
  if (a <= 0.004f) return;
  f = desab ? 0.0f : anim_clamp(f, 0.0f, 1.0f);
  corTok(r, 0.5f, NV_C_GLASS_CHIP, (1.0f - f) * a);
  movfoco_acetinado(r, mf && i >= 0 ? mf->idade[i] : 9, f, a);
  unsigned tinta = movfoco_tinta(f, 1);
  unpackTok(tinta, &fr, &fg, &fb, &fa);
  if (rot) {
    float w = txt_largura(TXT_PAPEL_LABEL, rot), x = r.x + (r.w - w - 36.0f) * 0.5f;      // icone 24 + vao 12
    movfoco_icone((GfxRect){ x, r.y + (r.h - 24) * 0.5f, 24, 24 }, icone, fr, fg, fb, a, k, movfoco_giro(icone));
    plRolo(rolo, rot, TXT_PAPEL_LABEL, x + 36.0f, r.y + (r.h - txt_linha(TXT_PAPEL_LABEL, rot, 255, 255, 255, 255).h) * 0.5f, 0, tinta, a, 0);
  } else
    movfoco_icone((GfxRect){ r.x + (r.w - 26) * 0.5f, r.y + (r.h - 26) * 0.5f, 26, 26 }, icone, fr, fg, fb, a, k, movfoco_giro(icone));
}
// Botao de dentro da Ilha: fino, sem fundo em repouso, branco no foco.
static float plFinoW(const char *rot, const char *ic) {
  return 32.0f + (ic ? 18.0f + (rot && rot[0] ? 9.0f : 0.0f) : 0.0f) + (rot && rot[0] ? txt_largura(TXT_G19M, rot) : 0);
}
static void plFino(GfxRect r, const char *ic, const char *rot, float f, const MovFoco *mf, int i, int chip, float a) {
  float c, x, w, q;
  f = anim_clamp(f, 0.0f, 1.0f);
  if (a <= 0.004f) return;
  q = anim_suave(f * 1.4f - 0.2f); c = 0.95f - 0.90f * q;      // a tinta acompanha a luz
  if (f > 0.01f) gfx_sombra_caixa(r, r.h * 0.5f, 0, 10, 24, f10s_pack_rgba(0, 0, 0, (int)(135 * f * a)));
  if (chip) corTok(r, 0.5f, NV_C_GLASS_CHIP, (1.0f - f) * a);
  movfoco_volume(r, 1, 1, 1, mf ? mf->idade[i] : 9, f * a);
  w = plFinoW(rot, ic) - 32.0f;
  x = r.x + (r.w - w) * 0.5f;
  if (ic) { movfoco_icone((GfxRect){ x, r.y + (r.h - 19) * 0.5f, 19, 19 }, ic, c, c, c, a, mf ? mf->k[i] : 0, movfoco_giro(ic)); x += 27.0f; }
  if (rot && rot[0]) {
    int t = (int)(c * 255);
    TxtLinha l = txt_linha(TXT_G19M, rot, t, t, t, 255);
    txt_desenhar_alpha(l, x, r.y + (r.h - l.h) * 0.5f, a);
  }
}
static void plFio(float x, float y, float w, float a) { gfx_cor((GfxRect){ x, y, w, 1 }, 0, 1, 1, 1, 0.12f * a); }

// "Temporada 2 · Episodio 4" (ou "" num filme).
static void plEpisodio(const char *ep, const char *tit, char *b, size_t n) {
  int t = 0, e = 0;
  const char *c = ep ? strchr(ep, ':') : NULL;
  if (c) sscanf(c + 1, "%d:%d", &t, &e);
  if (t > 0 && e > 0) { char q[40]; snprintf(q, sizeof q, i18n("T%d:E%d"), t, e); snprintf(b, n, "%s · %s", tit, q); }
  else snprintf(b, n, "%s", tit);
}
// A linha sob o logo, que ja diz o nome: so a temporada e o episodio.
static void plSoEpisodio(const JsMotor *m, char *b, size_t n) {
  int t = 0, e = 0;
  const char *c = strchr(m->sala.ep, ':');
  if (c) sscanf(c + 1, "%d:%d", &t, &e);
  if (t > 0 && e > 0) snprintf(b, n, i18n("T%d:E%d"), t, e);
  else snprintf(b, n, i18n("Sua sala privada · %d de %d lugares"), m->sala.n, 5);
}
static const char *plTitulo(const JsMotor *m) { return m && m->sala.titulo[0] ? m->sala.titulo : juntos_titulo(); }

// --- a arte: nitida, e as copias desfocadas de "puxar o foco" ---------------------------
static void plArteZ(float borrao, float zoom, float a) {
  GfxTransforma tr = gfx_transforma_ler();
  const char *arte = (f10s_vidro(&f10) || f10.arteFundoSolido) ? arteSala() : NULL;
  GLuint t = arte ? tex_obter_hero(arte) : 0;
  GfxRect r = telaReal();
  float asp;
  corTok(r, 0.0f, NV_C_SOLID_INFO, a);
  if (!t) { gfx_transforma_por(tr); return; }
  asp = tex_aspecto(arte);
  r = (GfxRect){ r.x - r.w * zoom * 0.5f, r.y - r.h * zoom * 0.5f, r.w * (1 + zoom), r.h * (1 + zoom) };
  gfx_arte_cover(r, t, asp, 0.0f, 0, a);
  if (borrao > 0.004f) {
    // Tres copias prontas (nao se desfoca por quadro), cruzadas em sequencia.
    static const float RAIO[3] = { 14, 38, 96 };
    int i;
    for (i = 0; i < 3; i++) {
      char ch[560];
      float f = anim_suave(borrao * 3.0f - i);
      GLuint b;
      snprintf(ch, sizeof ch, "%s#pl%d", arte, i);
      b = gfx_desfocado_tela(t, ch, RAIO[i]);
      if (b && f > 0.004f) gfx_arte_cover(r, b, asp, 0.0f, 0, a * f);
    }
  }
  gfx_transforma_por(tr);
}
// Os veus do hero: lateral e de base, para a sala nascer no lugar da pagina.
static void plVeus(float a) {      // os mesmos da pagina do titulo
  GfxTransforma tr = gfx_transforma_ler();
  gfx_sem_transformar();
  dethero_veus(a);
  gfx_transforma_por(tr);
}

// --- a conversa sob a Ilha --------------------------------------------------------------
#define PL_FALAS 3
#define PL_FALA_H 48.0f
typedef struct {
  int fica;                           // na sala de espera: sem a nota de onde veio
  int uso, np, tv, pts, meu;          // tv: digitado na TV; pts: ainda escrevendo; meu: "Enviada"
  char k[16], txt[256];               // reacao OU texto
  char id[5][JSP_ID], nome[5][JSP_NOME], av[5][256];
  Uint32 desde, ate, soma;            // soma: quando a ultima pessoa entrou na linha
  float y, vy, h;                     // h: altura na sala de espera (a mensagem longa quebra)
} PlFala;
static PlFala plFala[PL_FALAS];
// NA ESPERA a conversa fica: nada para atrapalhar, e quem chega depois le o que
// ja foi dito. So as reacoes e o "escrevendo" passam.
#define PL_ESPERA_N 12
static PlFala plSala[PL_ESPERA_N];
static GfxRect plVeuR;               // o veu de leitura, do quadro anterior
static float plVeuA, plVeuFolha, plVeuFolhaV;      // plVeuFolha: a cena escurece um tom atras do painel
static struct { char nome[JSP_NOME], id[JSP_ID], av[256], txt[256], k[16]; int tv; } plHist[3];
static int plHistN;

// --- o que fica para o resumo -------------------------------------------------------------
#define PL_MARCAS 160
static struct { float pos; char k[16]; int quem; } plMarca[PL_MARCAS];
static struct {
  int marcas, n, valido, temporada, episodio, proximo;
  char imdb[64], eu[JSP_ID];
  uint64_t perfil;
  char id[5][JSP_ID], nome[5][JSP_NOME], av[5][256];
  char titulo[128], ep[64], arte[NV_ARTE_URL_MAX];
  float ini, fim;
  Uint32 comecou, abriu;
} plRes;

static void plLimpar(void) { plVeuA = 0; plCueDesde = 0; memset(plFala, 0, sizeof plFala); memset(plSala, 0, sizeof plSala); plHistN = 0; }

static int plPos(float *pos) {
  const JsMotor *m = juntos_motor();
  double t = 0, p;
  if (!m || !m->p.pos) return 0;
  p = m->p.pos(m->p.u, &t);
  if (!(p >= 0)) return 0;
  *pos = (float)p;
  return 1;
}
static int plQuem(const char *id) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m ? jsm_membro(m, id) : NULL;
  const char *url = "", *nome = "";
  int i;
  for (i = 0; i < plRes.n; i++) if (!strcmp(plRes.id[i], id)) return i;
  if (!p || plRes.n >= 5) return -1;
  rostoMembro(p, &url, &nome);
  i = plRes.n++;
  snprintf(plRes.id[i], sizeof plRes.id[i], "%s", id);
  snprintf(plRes.nome[i], sizeof plRes.nome[i], "%s", !strcmp(id, m->eu) ? i18n("Você") : nome ? nome : "");
  snprintf(plRes.av[i], sizeof plRes.av[i], "%s", url ? url : "");
  return i;
}
// A cada quadro do filme: quem esta, o trecho visto, e o episodio.
static void plResumoPasso(void) {
  const JsMotor *m = juntos_motor();
  const char *arte;
  float pos;
  if (!m || !m->temSala || m->sala.rel.estado != JSE_TOCANDO || f10.lobbyAberto || !noPlayer() || !plPos(&pos)) return;
  if (strcmp(plRes.ep, m->sala.ep)) {      // outro episodio: outra historia
    memset(&plRes, 0, sizeof plRes);
    snprintf(plRes.ep, sizeof plRes.ep, "%s", m->sala.ep);
    plRes.perfil = perfis_identidade_geracao();
    snprintf(plRes.eu, sizeof plRes.eu, "%s", m->eu);
    plRes.ini = plRes.fim = pos;
    plRes.comecou = agoraUlt ? agoraUlt : 1;
  }
  snprintf(plRes.titulo, sizeof plRes.titulo, "%s", plTitulo(m));
  if (!plRes.arte[0] && (arte = arteSala()) != NULL) snprintf(plRes.arte, sizeof plRes.arte, "%s", arte);
  if (pos < plRes.ini) plRes.ini = pos;
  if (pos > plRes.fim) plRes.fim = pos;
  for (int i = 0; i < m->sala.n; i++) plQuem(m->sala.m[i].id);
}
static void plMarcar(const char *k, const char *quem) {
  float pos;
  int q = plQuem(quem);
  if (q < 0 || plRes.marcas >= PL_MARCAS || !plRes.comecou || !plPos(&pos)) return;
  plMarca[plRes.marcas].pos = pos;
  plMarca[plRes.marcas].quem = q;
  snprintf(plMarca[plRes.marcas].k, sizeof plMarca[0].k, "%s", k);
  plRes.marcas++;
}
// A sala acabou. O resumo so abre se houve plateia: duas pessoas, um minuto e
// ao menos uma reacao. Sem isso nao ha o que mostrar, e a tela nao aparece.
static void plResumoAbrir(void) {
  if (plRes.valido && plRes.perfil == perfis_identidade_geracao()) { f10.camada = F10_CAM_RESUMO; return; }
  if (juntos_ativo() || plRes.n < 2 || plRes.marcas < 1 || plRes.fim - plRes.ini < 60.0f ||
      plRes.perfil != perfis_identidade_geracao()) {
    memset(&plRes, 0, sizeof plRes);
    return;
  }
  /* Nunca deduzir o proximo episodio apenas somando um ao numero. */
  int idx, n = 0;
  if (sscanf(plRes.ep, "%63[^:]:%d:%d", plRes.imdb, &plRes.temporada, &plRes.episodio) == 3 &&
      plRes.temporada > 0 && plRes.episodio > 0 && plRes.episodio < 99999 &&
      (idx = cat_indice_por_imdb_tipo(plRes.imdb, "series")) >= 0) {
    const CatEp *eps = cat_episodios(idx, &n);
    for (int i = 0; i < n; i++) if (eps[i].temporada == plRes.temporada && eps[i].episodio == plRes.episodio + 1) {
      plRes.proximo = eps[i].episodio;
      break;
    }
  }
  plRes.valido = 1;
  plRes.abriu = 0;
  f10.camada = F10_CAM_RESUMO; foco = 0;
}

// O foco numa pessoa e o do app (elenco, fileiras redondas): cresce e sobe, com
// sombra embaixo; o nome acende. Nada de anel nem capsula.
static void plFocoRosto(GfxRect r, const char *av, float f, float a) {
  f = anim_clamp(f, 0, 1);
  if (f <= 0.01f) return;
  if (avrec_textura(av)) {      // recortado: so um chao, para nao virar um disco atras
    GfxRect c = { r.x + r.w * 0.22f, r.y + r.h * 0.90f, r.w * 0.56f, r.h * 0.08f };
    gfx_sombra_caixa(c, c.h * 0.5f, 0, 6, 18, f10s_pack_rgba(0, 0, 0, (int)(170 * f * a)));
  } else gfx_sombra_caixa(r, r.h * 0.5f, 0, 14, 32, f10s_pack_rgba(0, 0, 0, (int)(165 * f * a)));
}
static const char *plReac(int i);
static int plReacN(void);
static void plFalar(const char *quem, const char *k, const char *txt, int tv, unsigned ms) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m ? jsm_membro(m, quem) : NULL;
  const char *url = "", *nome = "?";
  int i, j, alvo = -1, espera = f10.lobbyAberto && !f10.conviteSobrePlayer, N = espera ? PL_ESPERA_N : PL_FALAS;
  PlFala *V = espera ? plSala : plFala;
  int meu = m && !strcmp(quem, m->eu);
  if (p) rostoMembro(p, &url, &nome);
  if (meu) nome = i18n("Você");
  // Quem estava escrevendo: a linha dele vira a mensagem, no mesmo lugar.
  for (i = 0; i < N; i++) if (V[i].uso && V[i].pts && !strcmp(V[i].id[0], quem)) {
    if (!txt && !k) { V[i].ate = agoraUlt + ms; return; }
    if (txt) alvo = i; else V[i].uso = 0;
  }
  if (espera && txt) ms = UINT32_MAX / 4u;  // prazo longo, dentro da janela segura de SDL_TICKS_PASSED
  if (k) {
    plMarcar(k, quem);
    // Reacoes iguais e vivas se juntam numa linha so.
    for (i = 0; i < N; i++) {
      PlFala *f = &V[i];
      if (!f->uso || strcmp(f->k, k) || (Sint32)(f->ate - agoraUlt) < 250) continue;
      for (j = 0; j < f->np; j++) if (!strcmp(f->id[j], quem)) break;
      if (j == f->np && f->np < 5) {
        snprintf(f->id[j], sizeof f->id[j], "%s", quem);
        snprintf(f->nome[j], sizeof f->nome[j], "%s", nome);
        snprintf(f->av[j], sizeof f->av[j], "%s", url ? url : "");
        f->np++;
      }
      f->soma = agoraUlt; f->ate = agoraUlt + ms;
      return;
    }
  }
  float yv = alvo >= 0 ? V[alvo].y : espera ? 14.0f : -14.0f;
  for (i = 0; i < N && alvo < 0; i++) if (!V[i].uso) alvo = i;
  if (alvo < 0) { alvo = 0; for (i = 1; i < N; i++) if ((Sint32)(V[i].desde - V[alvo].desde) < 0) alvo = i; }
  { PlFala *f = &V[alvo];
    memset(f, 0, sizeof *f);
    f->uso = 1; f->np = 1; f->tv = tv; f->meu = meu; f->pts = !k && !txt; f->fica = espera;
    if (k) snprintf(f->k, sizeof f->k, "%s", k);
    if (txt) snprintf(f->txt, sizeof f->txt, "%s", txt);
    snprintf(f->id[0], sizeof f->id[0], "%s", quem);
    snprintf(f->nome[0], sizeof f->nome[0], "%s", nome);
    snprintf(f->av[0], sizeof f->av[0], "%s", url ? url : "");
    f->desde = f->soma = agoraUlt ? agoraUlt : 1; f->ate = agoraUlt + ms;
    f->y = yv; }
  if (txt) {
    memmove(&plHist[1], &plHist[0], 2 * sizeof plHist[0]);
    memset(&plHist[0], 0, sizeof plHist[0]);
    snprintf(plHist[0].nome, sizeof plHist[0].nome, "%s", nome);
    snprintf(plHist[0].id, sizeof plHist[0].id, "%s", quem);
    snprintf(plHist[0].av, sizeof plHist[0].av, "%s", url ? url : "");
    snprintf(plHist[0].txt, sizeof plHist[0].txt, "%s", txt);
    plHist[0].tv = tv;
    if (plHistN < 3) plHistN++;
  }
}

static float plTextoW(const char *s) { return fminf(720.0f, txt_largura(TXT_PAPEL_SECTION, s)); }

static const char *plNota(const PlFala *f) { return f->k[0] || f->pts || f->fica ? "" : f->meu ? i18n("Enviada") : f->tv ? "" : i18n("pelo celular"); }
static float plNotaW(const PlFala *f) { const char *n = plNota(f); return n[0] ? 12 + txt_largura(TXT_PAPEL_CAPTION, n) : 0; }
static float plFraseW(const PlFala *f) { return f->pts ? 41 : plTextoW(f->txt); }

void juntosui_veu_falas(void) {
  float esc, x, y;
  if (!f10.plateia || !noPlayer() || f10.lobbyAberto || (plVeuA <= 0.01f && plVeuFolha <= 0.01f)) return;
  esc = gfx_escala_entrar();
  if (plVeuFolha > 0.01f) corTok((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0, NV_C_BG_NEUTRAL, 0.24f * plVeuFolha);
  x = (NV_VTELA_W - 1920) / 2; y = (NV_VTELA_H - 1080) / 2;
  gfx_transformar(960, 540, 1, x, y);
  gfx_sombra_caixa(plVeuR, 90, 0, 0, 314, f10s_pack_rgba(0, 0, 0, (int)(240 * plVeuA)));
  gfx_sem_transformar();
  gfx_escala_sair(esc);
}
static void plFalaLinha(PlFala *f, float dir, float cy, float t, float a) {
    float x;
    int j;
    if (f->k[0]) {
      float g = plSeg(f->soma), z = anim_clamp(t / 0.42f, 0, 1) - 1, p = 1 + 2.1f * z * z * z + 1.1f * z * z;   // estoura e assenta
      plEmoji(f->k, dir - 17, cy, 34 * p, g, a);
      x = dir - 34 - 12;
      for (j = f->np - 1; j >= 0; j--) {
        float e = j == f->np - 1 ? plForma(g, 18, 0.72f) : 1;
        x -= j == f->np - 1 ? 34 : 26;
        plRosto((GfxRect){ x + 17 - 17 * e, cy - 17 * e, 34 * e, 34 * e }, f->id[j], f->nome[j], f->av[j], a);
      }
      return;
    }
    { float nw = txt_largura(PL_NOME, f->nome[0]), tw = plFraseW(f);
      TxtLinha no = txt_linha(PL_NOME, f->nome[0], 243, 242, 239, 255);
      const JsMotor *m = juntos_motor();
      int meu = m && !strcmp(f->id[0], m->eu);
      if (plNota(f)[0]) {      // de onde veio, ou que ja saiu daqui; bem baixo, depois da frase
        TxtLinha nt = txt_linha(TXT_PAPEL_CAPTION, plNota(f), 243, 242, 239, 255);
        txt_desenhar_alpha(nt, dir - nt.w, cy - nt.h * 0.5f, a * 0.6f * anim_suave((t - 0.45f) / 0.4f));
      }
      x = dir - plNotaW(f) - tw;
      txt_desenhar_alpha(no, x - 12 - nw, cy - no.h * 0.5f, a * 0.74f);
      plRosto((GfxRect){ x - 12 - nw - 12 - 34, cy - 17, 34, 34 }, f->id[0], f->nome[0], f->av[0], a);
      if (f->pts) {
        for (j = 0; j < 3; j++) { float v = ajustes_animacoes_reduzidas_usuario() ? 0.5f : fmaxf(0, sinf(agoraUlt / 150.0f - j * 0.85f));
          gfx_cor((GfxRect){ x + j * 16, cy - 4.5f - 6 * v, 9, 9 }, 0.5f, 1, 1, 1, a * (0.4f + 0.6f * v)); }
        return;
      }
      // A frase dos outros chega palavra por palavra; a sua ja estava escrita.
      if (tw < 719 && f->h < 49 && strlen(f->txt) < 90 && !meu && t < 1.6f && !ajustes_animacoes_reduzidas_usuario()) {
        char pal[260], ate[260];
        const char *q = f->txt;
        int k = 0;
        while (*q) {
          size_t c = strcspn(q, " "), pre = (size_t)(q - f->txt);
          float v = anim_suave((t - 0.10f - k * 0.06f) / 0.34f), off;
          memcpy(ate, f->txt, pre); ate[pre] = 0;
          memcpy(pal, q, c); pal[c] = 0;
          off = pre ? txt_largura(TXT_PAPEL_SECTION, ate) : 0;
          if (c) { TxtLinha l = txt_linha(TXT_PAPEL_SECTION, pal, 255, 255, 255, 255);
            PL_TROCA((1 - v) * 7, v) txt_desenhar_alpha(l, x + off, cy - l.h * 0.5f + (1 - v) * 9, a); }
          q += c; while (*q == ' ') q++;
          k++;
        }
      } else if (f->h > 49) {      // so na espera: ate quatro linhas
        txt_bloco_corta_bruto(TXT_PAPEL_SECTION, f->txt, 255, 255, 255, x, cy - 17, tw, 33, a, 4);
      } else {
        TxtLinha l = txt_linha_corta(TXT_PAPEL_SECTION, f->txt, 255, 255, 255, 255, 720);
        txt_desenhar_alpha(l, x + (meu ? -(1 - plForma(t, 10, 0.9f)) * 60 : 0), cy - l.h * 0.5f, a);
      }
    }
}
static void plDesenharFalas(void) {
  GfxRect tela = telaReal(), ir;
  float topo = 31.0f + 64.0f + 14.0f + f10.cantoY, dir = tela.x + tela.w - 48.0f * (1.0f + f10.margem), dt, maxW = 0, veu = 0, baixo = 0;
  static Uint32 antes;
  int i, j, ordem[PL_FALAS], n = 0;
  dt = antes ? fminf((float)(Uint32)(agoraUlt - antes) / 1000.0f, 0.05f) : 0; antes = agoraUlt;
  // Sob a Ilha, na altura em que ela estiver (a pilula, a regua ou uma folha).
  if (plrilha_rect(&ir) && ir.x + ir.w > 960.0f) topo = tela.y + ir.y + ir.h + 14.0f;
  for (i = 0; i < PL_FALAS; i++) {
    if (plFala[i].uso && (Sint32)(agoraUlt - plFala[i].ate) > 260) plFala[i].uso = 0;
    if (plFala[i].uso) {
      for (j = n++; j > 0 && (Sint32)(plFala[ordem[j - 1]].desde - plFala[i].desde) < 0; j--) ordem[j] = ordem[j - 1];
      ordem[j] = i;
    }
  }
  if (!n) { plVeuA = 0; return; }
  for (i = 0; i < n; i++) {
    PlFala *f = &plFala[ordem[i]];
    float s = (Sint32)(agoraUlt - f->ate) > 0 ? 0 : anim_clamp((float)(Sint32)(f->ate - agoraUlt) / 260.0f, 0, 1);
    float a = fminf(plForma(plSeg(f->desde), 15, 1), anim_suave(s));
    float w = 34.0f + 26.0f * (f->np - 1) + (f->k[0] ? 48.0f : 24.0f + txt_largura(PL_NOME, f->nome[0]) + plFraseW(f) + plNotaW(f));
    f->y = mov_mola(&f->vy, f->y, i * PL_FALA_H, dt, 16.0f, 0.9f);
    if (w * a > maxW) maxW = w * a;
    if (a > veu) veu = a;
    if (f->y + PL_FALA_H * a > baixo) baixo = f->y + PL_FALA_H * a;
  }
  // O veu de leitura: sem aresta, do tamanho do que esta escrito.
  // Quem desenha e juntosui_veu_falas, no quadro seguinte e ANTES da Ilha: por
  // cima dela o veu apagaria a regua e as folhas.
  // Uma reacao curta tambem precisa de contraste na area da pilula.
  maxW = fmaxf(maxW, 548);
  plVeuR = (GfxRect){ dir - maxW - 90, topo - 300, maxW + 560, baixo + 415 };
  plVeuA = veu;
  for (i = n - 1; i >= 0; i--) {
    PlFala *f = &plFala[ordem[i]];
    float t = plSeg(f->desde), y = topo + f->y, cy = y + PL_FALA_H * 0.5f;
    float s = (Sint32)(agoraUlt - f->ate) > 0 ? 0 : anim_suave(anim_clamp((float)(Sint32)(f->ate - agoraUlt) / 260.0f, 0, 1));
    float a = fminf(plForma(t, 15, 1), s);
    if (a <= 0.01f) continue;
    plFalaLinha(f, dir, cy, t, a);
  }
}

// A conversa da sala de espera: embaixo, a direita, a mais nova na ultima linha.
// As antigas se apagam ao subir; as folhas da Ilha abrem acima dela.
static int plConversa(int *ordem) {
  int i, j, n = 0;
  for (i = 0; i < PL_ESPERA_N; i++) {
    PlFala *f = &plSala[i];
    if (f->uso && (Sint32)(agoraUlt - f->ate) > 260) f->uso = 0;
    if (!f->uso) continue;
    if (f->h < 1) f->h = f->txt[0] && txt_largura(TXT_PAPEL_SECTION, f->txt) > 720 ?
        fmaxf(PL_FALA_H, 15 + txt_bloco_corta_bruto(TXT_PAPEL_SECTION, f->txt, 255, 255, 255, 0, 0, 720, 33, 0, 4)) : PL_FALA_H;
    if (f->pts) f->h = PL_FALA_H;
    for (j = n++; j > 0 && !plSala[ordem[j - 1]].pts && (f->pts || (Sint32)(plSala[ordem[j - 1]].desde - f->desde) < 0); j--) ordem[j] = ordem[j - 1];
    ordem[j] = i;
  }
  return n;
}
#ifdef NV_SHOT_HOOKS
int juntosui_shot_conversa_n(void) { int o[PL_ESPERA_N]; return plConversa(o); }
#endif
// `base`: onde termina a ultima linha. Com quatro pessoas ou mais, a fileira de
// rostos chega ali embaixo e a conversa sobe para cima dela.
static void plDesenharConversa(float base, float topo, float a) {
  static Uint32 antes;
  int ordem[PL_ESPERA_N], i, n = plConversa(ordem);
  float dt = antes ? fminf((float)(Uint32)(agoraUlt - antes) / 1000.0f, 0.05f) : 0, pe = 0, maxW = 0, alto = 0, dir = 1872;
  antes = agoraUlt;
  if (!n || a <= 0.01f) return;
  for (i = 0; i < n; i++) {
    PlFala *f = &plSala[ordem[i]];
    float w = 34.0f + 26.0f * (f->np - 1) + (f->k[0] ? 48.0f : 24.0f + txt_largura(PL_NOME, f->nome[0]) + plFraseW(f) + plNotaW(f));
    pe += f->h;
    f->y = mov_mola(&f->vy, f->y, -pe, dt, 16.0f, 0.9f);
    if (base + f->y < topo - f->h) continue;
    if (w > maxW) maxW = w;
    if (-f->y > alto) alto = -f->y;
  }
  { float v = a * fminf(1, plForma(plSeg(plSala[ordem[n - 1]].desde), 10, 1));
    gfx_sombra_caixa((GfxRect){ dir - maxW - 40, base - alto - 10, maxW + 300, alto + 200 }, 60, 0, 0, 170, f10s_pack_rgba(0, 0, 0, (int)(205 * v))); }
  for (i = n - 1; i >= 0; i--) {
    PlFala *f = &plSala[ordem[i]];
    float t = plSeg(f->desde), y = base + f->y, e;
    float s = (Sint32)(agoraUlt - f->ate) > 0 ? 0 : anim_suave(anim_clamp((float)(Sint32)(f->ate - agoraUlt) / 260.0f, 0, 1));
    e = fminf(plForma(t, 15, 1), s) * a * anim_clamp((y - topo) / 120.0f + 0.35f, 0, 1);
    if (e > 0.01f) plFalaLinha(f, dir, y + PL_FALA_H * 0.5f, t, e);
  }
}

// --- a regua: na propria pilula --------------------------------------------------------
// As seis da prancha; o servidor aceita estas e as antigas.
/* So as seis primeiras aparecem na regua. As outras duas podem vir do celular. */
static const char *const plReacoes[] = { "coracao", "risada", "susto", "fogo", "festa", "curtir", "palmas", "hein" };
static int plReacN(void) { return 6; }
static const char *plReac(int i) { return i >= 0 && i < plReacN() ? plReacoes[i] : ""; }
static const char *PL_FRASES[4] = { "que_cena", "ja_volto", "pausa_rapidinho", "volta_10s" };
static char plRascunho[200];     // o que se escreve na propria Ilha
static float plLapis;     // 0..1, o rotulo "Escrever" aberto
static int plBarra = -1;   // foco na regua da Ilha na SALA DE ESPERA; -1 = nos botoes
static int plNaEspera(void) { return f10.camada == F10_CAM_SALA && !f10.mostrarConvite && !f10.cinemaAtivo && !f10.countdown.active; }
static int plEscrevendo, plEscFoco;
static float plIlhaW, plIlhaH = 64;
static MovFoco plEscMov;
static void plEscritaApertar(void);
static void plIlhaEspera(float a);
static int plFsViva(void);
static int fsAberta(void);
static int fsTecla(const SDL_Event *e, SDL_Keycode k, int voltar, int ok);
static void fsPasso(float dt);
static void fsDesenhar(void);
static void plCelular(float x, float y, float a, int ligado);
static void plAbrirTeclado(void);
static int plIlhaViva(void);
static Uint32 plCelAvisoEm;      // quando o celular desta pessoa conectou
static int plCelEu(const JsMotor *m) {
  for (int i = 0; m && i < m->sala.n; i++) if (!strcmp(m->sala.m[i].id, m->eu)) return m->sala.m[i].celOn;
  return 0;
}
static void plPontAbrirIlha(int a, int b) { (void)a; (void)b; if (plNaEspera()) plBarra = 0; }
static void plBarraApertar(void);
static int plPodeDigitarAqui(void);
static float plReguaW(void) { return plReacN() * 46.0f + 21.0f + 44.0f + plLapis * (9.0f + txt_largura(TXT_G19M, i18n("Escrever"))); }
static void plReguaLinha(GfxRect r, float a, void *u) {
  float x = r.x, cy = r.y + r.h * 0.5f;
  int i, nR = plReacN();
  (void)u;
  for (i = 0; i < nR; i++, x += 46.0f) {
    MovPose p = movfoco_pose_faixa(&reacMov, i, MOVF_EMOJI, 0, nR - 1);
    float f = anim_clamp(reacMov.x[i], 0, 1);
    float e = f10.camadaVisual == F10_CAM_REACOES ? plForma(tempoEntrada - i * 0.034f, 18, 0.72f) : 1;
    if (f > 0.01f) { float d = 52 * (0.8f + 0.2f * f);      // b8cGZ6: pilula 52x44 atras do emoji
      gfx_cor((GfxRect){ x + 23 - d * 0.5f, cy - 22, d, 44 }, 0.5f, 1, 1, 1, 0.17f * f * a); }
    { float viz = i > 0 && i - 1 == reacMov.foco ? reacMov.x[i - 1] : i < nR - 1 && i + 1 == reacMov.foco ? reacMov.x[i + 1] : 0;
      PL_TROCA((1 - e) * 9, anim_clamp(e, 0, 1))
        plEmoji(plReac(i), x + 23 + p.dx * 0.7f, cy - 3 * f, 26 * (1 + 0.35f * f + 0.1f * viz) * (0.8f + 0.2f * e),
                i == reacMov.foco ? reacMov.idade[i] - 0.06f : 0, a); }
    if (f10.camada == F10_CAM_REACOES) ponteiro_alvo(x, cy - 24, 46, 48, pontFocarReacao, pontAtivarReacao, 0, i);
  }
  gfx_cor((GfxRect){ x + 10, cy - 10, 1, 20 }, 0, 1, 1, 1, 0.14f * a);
  x += 21.0f;
  for (i = nR; i <= nR && (plPodeDigitarAqui() || f10.camada == F10_CAM_REACOES); i++) {
    float f = reacMov.x[i], w = i == nR ? 44.0f + plLapis * (9.0f + txt_largura(TXT_G19M, i18n("Escrever"))) : 44.0f;
    GfxRect b = { x, cy - 22, w, 44 };
    MovPose ps = movfoco_pose_faixa(&reacMov, i, MOVF_BOTAO, nR, nR);
    GfxTransforma tq;
    const char *nm = i == nR ? "aj_pencil" : "aj_users";
    float c;
    f = anim_clamp(f, 0, 1);
    c = 0.95f - 0.90f * anim_suave(f * 1.4f - 0.2f);
    tq = movfoco_ini(b, ps);
    if (f > 0.01f) gfx_sombra_caixa(b, 22, 0, 9, 22, f10s_pack_rgba(0, 0, 0, (int)(130 * f * a)));
    movfoco_volume(b, 1, 1, 1, reacMov.idade[i], f * a);
    movfoco_icone((GfxRect){ x + 12.5f, cy - 9.5f, 19, 19 }, nm, c, c, c, a, reacMov.k[i], movfoco_giro(nm));
    if (i == nR && plLapis > 0.45f) {
      int t = (int)(c * 255);
      TxtLinha l = txt_linha(TXT_G19M, i18n("Escrever"), t, t, t, 255);
      txt_desenhar_alpha(l, x + 40, cy - l.h * 0.5f, a * anim_suave((plLapis - 0.45f) / 0.5f));
    }
    movfoco_fim(tq);
    if (f10.camada == F10_CAM_REACOES) ponteiro_alvo(b.x, b.y, b.w, b.h, pontFocarReacao, pontAtivarReacao, 0, i);
    x += w;
  }
}
static void plReguaApertar(int i) {
  const JsMotor *m = juntos_motor();
  if (i < plReacN()) { if (m) jsm_reacao((JsMotor *)m, plReac(i)); f10.camada = F10_CAM_NADA; }
  else { f10.camada = F10_CAM_ESCREVER; foco = 0; plRascunho[0] = 0; }
}

enum { PLI_FRASE = 10, PLI_CELULAR = 20, PLI_TECLADO, PLI_ESCREVER, PLI_TRAVA, PLI_ESPERA,
       PLI_PAUSA, PLI_SAIR, PLI_VOLTAR, PLI_NAO, PLI_PASSAR, PLI_REMOVER, PLI_PESSOA = 60 };
// --- itens focaveis de uma folha: geometria e foco no mesmo lugar -------------------------
#define PL_ITENS 20
typedef struct { GfxRect r; int id; const char *ic; char rot[96]; } PlItem;
static PlItem plItem[PL_ITENS];
static int plItemN;
static MovFoco plFolhaMov;
static float plFluxoX, plFluxoY;
static void plItemPor(int id, const char *ic, const char *rot, float x0, float larg, float h, float gap) {
  PlItem *t;
  float w = plFinoW(rot, ic);
  if (plItemN >= PL_ITENS) return;
  if (plFluxoX > x0 && plFluxoX + w > x0 + larg) { plFluxoX = x0; plFluxoY += h + gap; }
  t = &plItem[plItemN++];
  t->r = (GfxRect){ plFluxoX, plFluxoY, w, h };
  t->id = id; t->ic = ic;
  snprintf(t->rot, sizeof t->rot, "%s", rot ? rot : "");
  plFluxoX += w + gap;
}
static void plItemAndar(SDL_Keycode k) {
  GfxRect r[PL_ITENS];
  int i, dx = (k == SDLK_RIGHT) - (k == SDLK_LEFT), dy = (k == SDLK_DOWN) - (k == SDLK_UP), nx;
  if (!plItemN) return;
  if (foco < 0) foco = 0;
  if (foco >= plItemN) foco = plItemN - 1;
  if (dx) {      // na linha: o vizinho, sem saltar para outra
    nx = foco + dx;
    if (nx >= 0 && nx < plItemN && fabsf(plItem[nx].r.y - plItem[foco].r.y) < 4) foco = nx;
    else movfoco_borda(&plFolhaMov, dx);
    return;
  }
  for (i = 0; i < plItemN; i++) r[i] = plItem[i].r;
  nx = focus_rect_nearest(r, plItemN, foco, 0, dy);
  if (nx >= 0) foco = nx;
}
static MovPose plItemPose(int i, float esc) {
  int a = i, b = i;
  while (a > 0 && fabsf(plItem[a - 1].r.y - plItem[i].r.y) < 4) a--;
  while (b + 1 < plItemN && fabsf(plItem[b + 1].r.y - plItem[i].r.y) < 4) b++;
  return movfoco_pose_faixa(&plFolhaMov, i, esc, a, b);
}
static void plItemApertar(int i);
static void plPontFocar(int a, int b) { (void)b; if (a < plItemN) foco = a; }
static void plPontAtivar(int a, int b) { (void)b; if (a < plItemN) { foco = a; plItemApertar(a); } }
static void plItensDesenhar(int chip, F10Camada dona, float a) {
  int i, passo;
  for (passo = 0; passo < 2; passo++)            // o em foco por cima
    for (i = 0; i < plItemN; i++) {
      PlItem *t = &plItem[i];
      GfxTransforma ant;
      float en = plForma(tempoEntrada - 0.12f - (i > 7 ? 7 : i) * 0.034f, 15, 1);
      if ((i == foco) != passo || t->id >= PLI_PESSOA) continue;
      PL_ITEM(en, t->r.x + t->r.w * 0.5f, t->r.y + t->r.h * 0.5f) {
      if (t->id < 6 && t->id >= 0) {
        MovPose p = plItemPose(i, MOVF_EMOJI);
        float f = anim_clamp(plFolhaMov.x[i], 0, 1);
        if (f > 0.01f) gfx_cor((GfxRect){ t->r.x + (t->r.w - 44) * 0.5f, t->r.y, 44, 44 }, 0.5f, 1, 1, 1, 0.15f * f * a);
        plEmoji(plReac(t->id), t->r.x + t->r.w * 0.5f + p.dx * 0.7f, t->r.y + t->r.h * 0.5f + p.dy, 26 * p.s, i == plFolhaMov.foco ? plFolhaMov.idade[i] - 0.06f : 0, a);
      } else {
        ant = movfoco_ini(t->r, plItemPose(i, MOVF_BOTAO));
        plFino(t->r, t->ic, t->rot, plFolhaMov.x[i], &plFolhaMov, i, chip, a);
        movfoco_fim(ant);
      }
      }
      if (f10.camada == dona && !(dona == F10_CAM_ESCREVER && plRascunho[0]))
        pontAlvo(t->r, plPontFocar, plPontAtivar, i, 0);
    }
}


// --- escrever -----------------------------------------------------------------------------
// O campo e o proprio cabecalho da Ilha. Digita-se direto (teclado do
// computador ou da TV); as frases ficam embaixo e continuam a um toque.
static int plPodeDigitar(void) {
  const JsMotor *m = juntos_motor();
  return m && m->sala.chatTv && !jsm_sou_infantil(m) && !perfil_infantil_ativo();
}
static int plPodeDigitarAqui(void) { return plPodeDigitar(); }
static float plEscreverW(void) {
  float w = 40, i;
  for (i = 0; i < 4; i++) w += plFinoW(frase(PL_FRASES[(int)i]), NULL) + 6;
  if (plPodeDigitar() && !plRascunho[0]) w += plFinoW(i18n("Teclado da TV"), "aj_pencil") + 6;
  if (nomeCelularAtual()) w += plFinoW(i18n("Escrever no celular"), "aj_smartphone") + 6;
  return fminf(1180, fmaxf(804, w));
}
static float plEscreverMontar(void) {
  float x0 = 610 + 22, y0 = 360 - 7, larg = plEscreverW() - 40;
  int i;
  plItemN = 0; plFluxoX = x0; plFluxoY = y0;
  for (i = 0; i < 4; i++) plItemPor(PLI_FRASE + i, NULL, frase(PL_FRASES[i]), x0, larg, 34, 6);
  if (plPodeDigitar() && !plRascunho[0]) plItemPor(PLI_TECLADO, "aj_pencil", i18n("Teclado da TV"), x0, larg, 34, 6);
  if (nomeCelularAtual()) plItemPor(PLI_CELULAR, "aj_smartphone", i18n("Escrever no celular"), x0, larg, 34, 6);
  return plFluxoY + 34 + 17 - 360;
}
static void plCampo(GfxRect r, float a, void *u) {
  TxtLinha l;
  float x = r.x, w = 0, cy = r.y + r.h * 0.5f;
  (void)u;
  if (!plRascunho[0]) {
    l = txt_linha_corta(TXT_PAPEL_BODY_L, i18n(plPodeDigitar() ? "Escreva uma mensagem" : "Escrever"), 243, 242, 239, 255, r.w);
    txt_desenhar_alpha(l, x + 6, cy - l.h * 0.5f, a * 0.55f);
  } else {
    float mais;
    GfxRecorteAnt q;
    l = txt_linha(TXT_PAPEL_BODY_L_STRONG, plRascunho, 255, 255, 255, 255);
    mais = fmaxf(0, l.w + 8 - r.w);            // o fim da frase fica sempre a vista
    q = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    txt_desenhar_alpha(l, x - mais, cy - l.h * 0.5f, a);
    gfx_recorte_voltar(q);
    w = l.w - mais + 4;
  }
  if (plPodeDigitar()) {
    float pisca = ajustes_animacoes_reduzidas_usuario() ? 1 : anim_clamp(0.5f + 2.2f * cosf(agoraUlt / 1000.0f * 6.0f), 0, 1);
    gfx_cor((GfxRect){ x + w, cy - 14, 2.5f, 28 }, 0, GFX_TOK_RGB(NV_C_SKY), a * pisca);
  }
}
// 1 = a tecla era do texto.
static int plEscreverTecla(const SDL_Event *e, SDL_Keycode k) {
  const JsMotor *m = juntos_motor();
  size_t c = strlen(plRascunho);
  if (!plPodeDigitar()) return 0;
  if (e->type == SDL_TEXTINPUT) {
    if (c + strlen(e->text.text) < sizeof plRascunho - 1 && (c || e->text.text[0] != ' ')) {
      strcat(plRascunho, e->text.text);
      static Uint32 ultimo;
      if (!ultimo || (Uint32)(agoraUlt - ultimo) >= 1500u) {
        jsm_digitando((JsMotor *)m);
        ultimo = agoraUlt ? agoraUlt : 1;
      }
    }
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 0;
  if (k == SDLK_BACKSPACE && c) {
    do c--; while (c && ((unsigned char)plRascunho[c] & 0xC0) == 0x80);
    plRascunho[c] = 0;
    return 1;
  }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && c) {
    if (jsm_chat((JsMotor *)m, plRascunho) > 0) {
      plRascunho[0] = 0;
      plEscrevendo = 0;
      if (f10.camada != F10_CAM_SALA) f10.camada = F10_CAM_NADA;
    } else juntosui_erro("rede");
    return 1;
  }
  if (c && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) return 1;
  return k >= 32 && k < 127;      // a letra em si chega por SDL_TEXTINPUT
}
static Folha plTecFolha;
static int plFraseK;
// O TECLADO DOS AJUSTES, na folha que nasce da Ilha (dono, 29/12): campo, teclas,
// "Digitar pelo celular" e, se o celular desta pessoa esta na sala, o aviso.
static void plAbrirTeclado(void) {
  const JsMotor *m = juntos_motor();
  if (f10.camada != F10_CAM_SALA) f10.camada = F10_CAM_NADA;
  plBarra = -1; plIlhaW = 0; plIlhaH = 64;      // a folha toma o lugar da Ilha
  plTecladoMeu = 1;
  teclado_apresentacao(TECLADO_FOLHA_TV);
  teclado_folha_aviso(plCelEu(m) ? i18n("Celular conectado") : NULL);
  { const char *f[4]; for (int i = 0; i < 4; i++) f[i] = frase(PL_FRASES[i]); teclado_folha_frases(f, 4); }
  teclado_abrir_com(i18n("Escrever"), "", 120,
                    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,!?'-:", NULL);
  teclado_aceitar_utf8(1);
}
static void plTecladoFolhaDesenhar(void) {
  plTecFolha.escala = fminf(1.0f, gfx_escala_txt());
  if (plTecladoMeu && teclado_folha()) teclado_folha_montar(&plTecFolha, 7);
  else tfFechar(&plTecFolha);
  tfDesenhar(&plTecFolha);
}
static char plBusca[64];
static int plFilN, plLFoco;
static void plFiltrar(void);
static void plTecladoPasso(float dt) {
  const JsMotor *m = juntos_motor();
  int r;
  tfAtualizar(&plTecFolha, dt);
  if (!plTecladoMeu) return;
  teclado_atualizar(dt, agoraUlt);
  r = teclado_resultado();
  if (plTecladoMeu == 2) { if (r == TECLADO_PRONTO) { snprintf(plBusca, sizeof plBusca, "%s", teclado_texto()); plFiltrar(); if (plFilN) plLFoco = 0; } }
  else if (r == TECLADO_PRONTO && (plFraseK = teclado_frase_escolhida()) >= 0) {
    if (m && jsm_frase((JsMotor *)m, PL_FRASES[plFraseK]) <= 0) juntosui_erro("rede");
  }
  else if (r == TECLADO_PRONTO && m && plPodeDigitar() && teclado_texto()[0] &&
           jsm_chat((JsMotor *)m, teclado_texto()) <= 0) juntosui_erro("rede");
  if (r != TECLADO_NADA || !teclado_aberto()) plTecladoMeu = 0;
}

// --- o pedido "volta um pouco" ---------------------------------------------------------------
static Uint32 plVoltarDesde;
static float plVoltarPos;
static void plVoltarMontar(void) {
  float x0 = 610 + 32;
  plItemN = 0; plFluxoX = x0; plFluxoY = 360 + 118;
  plItemPor(PLI_VOLTAR, "aj_rotate-ccw", i18n("Voltar para todos"), x0, 576, 42, 10);
  plItemPor(PLI_NAO, "aj_x", i18n("Agora não"), x0, 576, 42, 10);
}
static void plTempo(char *b, size_t n, float s) {
  int t = s > 0 ? (int)s : 0;
  if (t >= 3600) snprintf(b, n, "%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
  else snprintf(b, n, "%d:%02d", t / 60, t % 60);
}
static void plDesenharVoltar(float a) {
  float x = 642, w = 576, t = plSeg(plVoltarDesde), k;
  char b[24];
  GfxRect av = { x, 360 + 16, 72, 72 };
  TxtLinha l;
  plVoltarMontar();
  PL_ITEM(plForma(tempoEntrada - 0.06f, 15, 1), av.x + 36, av.y + 36) plRosto(av, pedidoId, pedidoNome, pedidoAv, a);
  PL_ITEM(plForma(tempoEntrada - 0.10f, 15, 1), x + 200, 360 + 20) textoTok(TXT_PAPEL_SECTION, frase("volta_10s"), x + 96, 360 + 8, NV_C_GLASS_FG, a, 440);
  // A agulha recua os 10 s, para a pessoa ver o que vai acontecer.
  k = plForma(t - 0.7f, 6.5f, 1);
  { float px = x + 96, pw = w - 96, agora_ = px + pw * 0.75f, antes_ = px + pw * 0.25f, ag = agora_ + (antes_ - agora_) * k;
    gfx_cor((GfxRect){ px, 360 + 52, pw, 4 }, 0.5f, 1, 1, 1, 0.18f * a);
    gfx_cor((GfxRect){ ag, 360 + 52, agora_ - ag + 1, 4 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    gfx_cor((GfxRect){ ag - 8, 360 + 46, 16, 16 }, 0.5f, 1, 1, 1, a);
    plTempo(b, sizeof b, plVoltarPos - 10 * k);
    l = txt_linha(TXT_PAPEL_CAPTION_STRONG, b, 243, 242, 239, 255);
    txt_desenhar_alpha(l, ag - l.w * 0.5f, 360 + 68, a);
    if (k > 0.5f) { plTempo(b, sizeof b, plVoltarPos);
      l = txt_linha(TXT_PAPEL_CAPTION, b, 243, 242, 239, 255);
      txt_desenhar_alpha(l, agora_ - l.w * 0.5f, 360 + 68, a * 0.62f * (k * 2 - 1)); } }
  plItensDesenhar(0, F10_CAM_VOLTAR, a);
}

// --- o painel da sala, durante o filme ----------------------------------------------------------
// Quem controla pode escolher uma pessoa e passar o controle ou remover. So na
// anfitria; para os outros, as pessoas nao recebem foco porque nao fariam nada.
static char plQuemId[JSP_ID];
static Uint32 plRemoverEm;       // o primeiro toque em "Remover" pede confirmacao
static int plGerencia(void) { const JsMotor *m = juntos_motor(); return m && juntos_sou_anfitriao() && m->sala.n > 1; }
static const JsMembro *plEscolhida(void) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m && plQuemId[0] ? jsm_membro(m, plQuemId) : NULL;
  int i;
  if (p && strcmp(p->id, m->eu)) return p;
  /* Uma confirmacao nao vale para o proximo membro que ocupar o lugar. */
  plRemoverEm = 0;
  for (i = 0; m && i < m->sala.n; i++) if (strcmp(m->sala.m[i].id, m->eu)) { snprintf(plQuemId, sizeof plQuemId, "%s", m->sala.m[i].id); return &m->sala.m[i]; }
  return NULL;
}
static float plCol(int n) { return 576.0f / (n > 3 ? n : 3); }
static float plPainelMontar(void) {
  const JsMotor *m = juntos_motor();
  float x0 = 610 + 22, y = 360 + 198, cw;
  int i, n, ger = plGerencia();
  plItemN = 0;
  if (!m) return 200;
  n = m->sala.n < 5 ? m->sala.n : 5; cw = plCol(n);
  if (ger) {
    if (foco < n - 1 && foco >= 0) {          // o foco na pessoa e quem a escolhe
      int k = -1;
      for (i = 0; i < n; i++) if (strcmp(m->sala.m[i].id, m->eu) && ++k == foco && strcmp(plQuemId, m->sala.m[i].id)) {
        snprintf(plQuemId, sizeof plQuemId, "%s", m->sala.m[i].id); plRemoverEm = 0; }
    }
    for (i = 0; i < n; i++) if (strcmp(m->sala.m[i].id, m->eu)) {
      PlItem *t = &plItem[plItemN++];
      t->r = (GfxRect){ 642 + (576 - n * cw) * 0.5f + cw * i, 372, cw, 168 };
      t->id = PLI_PESSOA + i; t->ic = NULL; t->rot[0] = 0;
    }
    if (plEscolhida()) {
      const char *rem = i18n(plRemoverEm ? "Remover mesmo?" : "Remover da sala"), *pas = i18n("Passar o controle");
      float w = plFinoW(pas, "aj_crown") + plFinoW(rem, "aj_user-minus") + 8;
      plFluxoX = 930 - w * 0.5f; plFluxoY = y;
      plItemPor(PLI_PASSAR, "aj_crown", pas, x0, 700, 40, 8);
      plItemPor(PLI_REMOVER, "aj_user-minus", rem, x0, 700, 40, 8);
      y += 56;
    }
  }
  if (plHistN) y += 16 + plHistN * 42 + 8;
  y += NV_SP_FLOW00_COMPACT;
  plFluxoX = x0; plFluxoY = y;
  for (i = 0; i < plReacN(); i++) {
    PlItem *t = &plItem[plItemN++];
    t->r = (GfxRect){ plFluxoX, y, 54, 44 }; t->id = i; t->ic = NULL; t->rot[0] = 0;
    plFluxoX += 54;
  }
  plFluxoX += 20;
  plItemPor(PLI_ESCREVER, "aj_pencil", "", x0, 596, 44, 6);
  // O convite fica nas Opcoes do player e Fontes na barra de reproducao.
  plFluxoX = x0 + 12; plFluxoY = y + 44 + 18;
  if (juntos_sou_anfitriao()) {
    plItemPor(PLI_TRAVA, "aj_lock", m->sala.controleAnf ? i18n("Só eu controlo") : i18n("Todos controlam"), x0, 596, 40, 4);
    { char q[96]; snprintf(q, sizeof q, "%s: %d s", i18n("Espera"), m->sala.espera); plItemPor(PLI_ESPERA, "aj_timer", q, x0, 596, 40, 4); }
  } else if (!juntos_pode_controlar()) plItemPor(PLI_PAUSA, "aj_pause", i18n("Pedir pausa"), x0, 596, 40, 4);
  plItemPor(PLI_SAIR, "aj_log-out", i18n("Sair"), x0, 596, 40, 4);
  return plFluxoY + 40 + 20 - 360;
}
static void plPainelAbrir(void) {
  int i;
  plQuemId[0] = 0; plRemoverEm = 0; foco = 0;
  if (!juntos_motor()) return;
  plPainelMontar();
  if (!plGerencia()) for (i = 0; i < plItemN; i++) if (plItem[i].id == 0) foco = i;
}
static const char *plEstadoPainel(const JsMembro *p) {
  if (p->anf && p->on) return i18n("Controla a sala");
  if (p->on && !p->alc && (!strcmp(p->st, "tocando") || !strcmp(p->st, "pausado"))) return i18n("Em sincronia");
  if (!p->on) return i18n("ausente");
  if (!strcmp(p->st, "semfonte")) return i18n("Sem fonte");
  return p->alc ? i18n("Sincronizando…") : i18n("Carregando");
}
static void plDesenharPainelIlha(float a) {
  const JsMotor *m = juntos_motor();
  float cw, y = 372;
  int i, n, ger = plGerencia(), k = -1;
  if (!m) return;
  plPainelMontar();
  n = m->sala.n < 5 ? m->sala.n : 5;
  cw = plCol(n);
  for (i = 0; i < n; i++) {
    const JsMembro *p = &m->sala.m[i];
    const char *url = "", *nome = "", *rot;
    float cx = 642 + (576 - n * cw) * 0.5f + cw * (i + 0.5f), f = 0;
    int meu = !strcmp(p->id, m->eu);
    MovPose ps = { 1, 0, 0 };
    char est[160];
    if (!meu && ger) { k++; f = anim_clamp(plFolhaMov.x[k], 0, 1); ps = plItemPose(k, MOVF_EMOJI); }
    PL_ITEM(plForma(tempoEntrada - 0.06f - i * 0.034f, 15, 1), cx, y + 60) {
    rostoMembro(p, &url, &nome);
    { float d = 92 + 16 * f;
      GfxRect rosto = { cx - d * 0.5f + ps.dx * 0.6f, y, d, d };
      plFocoRosto(rosto, url, f, a);
      plRosto(rosto, p->id, nome, url, a * (p->on ? 1 : 0.4f)); }
    if (p->anf) {
      gfx_cor((GfxRect){ cx + 24, y - 6, 32, 32 }, 0.5f, GFX_TOK_RGB(NV_C_AC_GRAFITE), a);
      gfx_icone((GfxRect){ cx + 31.5f, y + 1.5f, 17, 17 }, "aj_crown", 0.05f, 0.05f, 0.06f, a);
    }
    rot = meu ? i18n("Você") : nome;
    { // Como no elenco e nas fileiras redondas: o nome acende, sem capsula.
      float luz = !ger || !strcmp(plQuemId, p->id) ? 1 : 0.65f;
      TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, rot, 243, 243, 239, 255, cw - 8);
      txt_desenhar_alpha(l, cx - l.w * 0.5f, y + 102 + 14 * f + (36 - l.h) * 0.5f, a * luz); }
    snprintf(est, sizeof est, "%s", plEstadoPainel(p));
    if (est[0] >= 'a' && est[0] <= 'z') est[0] -= 32;
    linhaCentro(TXT_PAPEL_CAPTION, est, cx, y + 145 + 14 * f, NV_C_GLASS_FG_88, a, cw - 8);
    }
  }
  y = 360 + 198 + (ger && plEscolhida() ? 56 : 0);
  if (plHistN) {
    plFio(642, y, 576, a);
    y += 12;
    for (i = 0; i < plHistN; i++, y += 42) PL_ITEM(plForma(tempoEntrada - 0.16f - i * 0.034f, 15, 1), 930, y + 21) {
      TxtLinha no = txt_linha_corta(PL_NOME, plHist[i].nome, 243, 242, 239, 255, 130);
      const char *nt = plHist[i].tv ? "" : i18n("pelo celular");
      float nw = nt[0] ? txt_largura(TXT_PAPEL_CAPTION, nt) + 12 : 0;
      TxtLinha tx = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, plHist[i].txt, 255, 255, 255, 255, 576 - 40 - no.w - 12 - nw);
      plRosto((GfxRect){ 642, y + 6, 30, 30 }, plHist[i].id, plHist[i].nome, plHist[i].av, a);
      txt_desenhar_alpha(no, 682, y + (42 - no.h) * 0.5f, a * 0.66f);
      txt_desenhar_alpha(tx, 682 + no.w + 12, y + (42 - tx.h) * 0.5f, a);
      if (nt[0]) textoTok(TXT_PAPEL_CAPTION, nt, 682 + no.w + 24 + tx.w, y + 12, NV_C_GLASS_FG_66, a, nw);
    }
    y += 12;
  }
  plFio(642, y, 576, a);
  for (i = 0; i < plItemN; i++) if (plItem[i].id == PLI_ESCREVER) {
    GfxRect r = plItem[i].r;
    const float h = NV_SP_FLOW00_COMPACT;
    corTok((GfxRect){ r.x - h * 0.5f, r.y + (r.h - h) * 0.5f, 1, h }, 0, NV_C_GLASS_FG_32, a);
    break;
  }
  plItensDesenhar(0, F10_CAM_PAINEL, a);
}

static void plItemApertar(int i) {
  const JsMotor *m = juntos_motor();
  int id;
  if (i < 0 || i >= plItemN) return;
  id = plItem[i].id;
  if (id >= PLI_PESSOA) {      // OK na pessoa leva as acoes dela
    for (id = 0; id < plItemN; id++) if (plItem[id].id == PLI_PASSAR) foco = id;
    return;
  }
  if (id < 6) { if (m) jsm_reacao((JsMotor *)m, plReac(id)); f10.camada = F10_CAM_NADA; return; }
  if (id >= PLI_FRASE && id < PLI_FRASE + 4) { if (m) jsm_frase((JsMotor *)m, PL_FRASES[id - PLI_FRASE]); f10.camada = F10_CAM_NADA; return; }
  switch (id) {
    case PLI_CELULAR:
      f10s_enviar_companion(&f10, f10AgoraMs()); f10.camada = F10_CAM_NADA;
      break;
    case PLI_TECLADO: plAbrirTeclado(); break;
    case PLI_ESCREVER: f10.camada = F10_CAM_ESCREVER; foco = 0; plRascunho[0] = 0; break;
    case PLI_PASSAR:
      if (m && jsm_membro(m, plQuemId) && juntos_passar_controle(plQuemId) > 0)
        f10.camada = F10_CAM_NADA;
      break;
    case PLI_REMOVER: { const JsMembro *p = m ? jsm_membro(m, plQuemId) : NULL;
      if (!p) { plRemoverEm = 0; break; }
      if (!plRemoverEm) { plRemoverEm = agoraUlt ? agoraUlt : 1; break; }
      if (juntos_remover_membro(p->id) > 0) f10.camada = F10_CAM_NADA;
      plRemoverEm = 0;
      break;
    }
    case PLI_TRAVA: if (m) juntos_controle_anfitriao(!m->sala.controleAnf); break;
    case PLI_ESPERA: if (m) juntos_definir_espera(f10s_prox_espera(m)); break;
    case PLI_PAUSA:
      juntos_pedir_pausa(); f10.camada = F10_CAM_NADA;
      player_toast_ex(i18n("Pedido de pausa enviado"), 2500, "aj_pause", PLR_TOM_INFO);
      break;
    case PLI_SAIR: juntosui_perguntar_sair(); break;
    case PLI_VOLTAR: { float p; f10.camada = F10_CAM_NADA; if (plPos(&p)) juntos_ao_buscar(p > 10 ? p - 10 : 0); break; }
    case PLI_NAO: f10.camada = F10_CAM_NADA; break;
  }
}

// --- eventos da sala ---------------------------------------------------------------------------
static void plEvento(const JsEvento *e) {
  const JsMotor *m = juntos_motor();
  int souEu = m && !strcmp(e->quem, m->eu);
  if (!m || !f10_kids_allow_display(f10p_eh_infantil(m), e->tipo == JSV_REACAO ? F10_MSG_REACTION :
                                     e->tipo == JSV_FRASE ? F10_MSG_PHRASE : F10_MSG_CHAT)) return;
  if (e->tipo == JSV_DIGITANDO) { if (!souEu) plFalar(e->quem, NULL, NULL, 1, 4000); }
  else if (e->tipo == JSV_REACAO) {
    /* A chave recebida nunca compoe o caminho de um arquivo local. */
    for (size_t i = 0; i < sizeof plReacoes / sizeof plReacoes[0]; i++) {
      if (!strcmp(e->k, plReacoes[i])) { plFalar(e->quem, plReacoes[i], NULL, 0, 3600); break; }
    }
  }
  else if (e->tipo == JSV_CHAT) plFalar(e->quem, NULL, e->txt, e->n, 6500);
  else if (e->tipo == JSV_FRASE) {
    plFalar(e->quem, NULL, frase(e->k), 1, 5200);
    // "Volta um pouco" com quem pode voltar: a Ilha oferece os 10 s. Nunca
    // toma o lugar de algo que a pessoa abriu.
    if (!souEu && (!strcmp(e->k, "volta_um_pouco") || !strcmp(e->k, "volta_10s")) && juntos_pode_controlar() && noPlayer() && !f10.lobbyAberto &&
        f10.camada == F10_CAM_NADA && !osdVisivel() && !teclado_aberto() && plPos(&plVoltarPos)) {
      const JsMembro *p = m ? jsm_membro(m, e->quem) : NULL;
      const char *url = "", *nome = "";
      if (p) rostoMembro(p, &url, &nome);
      snprintf(pedidoId, sizeof pedidoId, "%s", e->quem);
      snprintf(pedidoNome, sizeof pedidoNome, "%s", nome);
      snprintf(pedidoAv, sizeof pedidoAv, "%s", url ? url : "");
      plVoltarDesde = agoraUlt ? agoraUlt : 1;
      f10.camada = F10_CAM_VOLTAR; foco = 0;
      plVoltarMontar();
    }
  }
}

// --- a contagem: a cena entra em foco --------------------------------------------------------------
                               // o filme comecou: a arte se dissolve e fica o nome do episodio
static float plContagemFalta(void) {
  const JsMotor *m = juntos_motor();
#ifdef NV_SHOT_HOOKS
  if (f10.countdown.active) return f10.countdown.last_digit - 0.45f;
#endif
  if (!m || !m->temSala) return 0;
  return (float)((m->sala.rel.t0 - jsr_servidor(&m->rel, (double)nv_ticks64())) / 1000.0);
}
// O algarismo fino da prancha (Inter 200, 260 px): nao ha essa face no app, e
// por isso sao tres imagens.
static void plNumero(const char *arq, float cx, float cy) {
  char c[600];
  GLuint t;
  snprintf(c, sizeof c, "%s/%s", plDir, arq);
  t = tex_obter_larg(c, 300.0f);
  if (!t) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ cx - 150, cy - 150, 300, 300 }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, gfx_opacidade_grupo > 0 ? 1 : 0);
}
static void plPilulaHora(float a);
static void plDesenharContagem(int num) {
  const JsMotor *m = juntos_motor();
  float falta = plContagemFalta(), t = (float)num - falta;    // segundos dentro deste numero
  float foco_ = anim_clamp(falta / 3.0f, 0, 1), nx, x;
  char s[8], nomes[220] = "";
  TxtLinha l;
  int i, n;
  plArteZ(0, 0.03f + 0.05f * foco_, 1);
  corTok(telaReal(), 0, NV_C_BG_NEUTRAL, 0.16f + 0.34f * foco_);
  snprintf(s, sizeof s, "%d", num);
  { // Cada numero chega de tras do foco; o anterior passa pela lente e some.
    GfxTransforma ant = gfx_transforma_ler();
    int q, red = ajustes_animacoes_reduzidas_usuario();
    for (q = 0; q < 2; q++) {
      float v = q ? plForma(t + (num == 3 ? 0.25f : 0), 11, 1) : 1 - plForma(t, 13, 1);
      char c[8];
      if (!q && num >= 3) continue;
      snprintf(c, sizeof c, "%d", q ? num : num + 1);
      if (v < 0.01f) continue;
      l = (TxtLinha){ 0 };
      gfx_transformar_sobre(960, 480, red ? 1 : q ? 0.86f + 0.14f * v : 1 + (1 - v) * 0.22f, 0, 0);
      PL_TROCA((1 - v) * 26, v) { char nm[40]; snprintf(nm, sizeof nm, "juntos/n%s.png", c); (void)l; plNumero(nm, 960, 480); }
      gfx_transforma_por(ant);
    } }
  // Apertou comecar: a barra sai junto com o primeiro numero e nao volta.
  if (num >= 3) plPilulaHora(1 - anim_suave(t / 0.35f));
  if (!m) return;
  n = m->sala.n < 5 ? m->sala.n : 5;
  nx = n * 52.0f - (n - 1) * 10.0f;
  x = 960 - nx * 0.5f;
  { float ch = num == 3 ? plForma(t - 0.02f, 11, 1) : 1, pu = 1 + 0.05f * expf(-7 * t) * sinf(fminf(3.14f, t * 14));
  GfxTransforma gr = gfx_transforma_ler();
  gfx_transformar_sobre(960, 694, pu, 0, 0);
  PL_ITEM(ch, 960, 694) { x = 960 - nx * 0.5f; nomes[0] = 0;
  for (i = 0; i < n; i++) {
    const char *url = "", *nome = "";
    rostoMembro(&m->sala.m[i], &url, &nome);
    plRosto((GfxRect){ x, 668, 52, 52 }, m->sala.m[i].id, nome, url, 1);
    x += 42;
    { size_t c = strlen(nomes);
      snprintf(nomes + c, sizeof nomes - c, "%s%s", c ? ", " : "", !strcmp(m->sala.m[i].id, m->eu) ? i18n("Você") : nome); }
  }
  linhaCentro(TXT_PAPEL_BODY_L, nomes, 960, 757, NV_C_GLASS_FG_88, 1, 1200); }
  gfx_transforma_por(gr); }
}
static void plDesenharCue(void) {
  const JsMotor *m = juntos_motor();
  float t = plSeg(plCueDesde), a, sai = anim_suave((t - 4.2f) / 0.5f);
  char b[260];
  if (!plCueDesde || t > 4.8f || !m) { plCueDesde = 0; return; }
  a = 1.0f - anim_suave(t / 0.9f);
  if (a > 0.004f) { plArteZ(0, 0.03f * a, a); corTok(telaReal(), 0, NV_C_BG_NEUTRAL, 0.16f * a); }
  { float e = plForma(t - 0.35f, 8, 1) * (1 - sai);
    juntosOrigem(120 * f10.margem - f10.sobraX, f10.sobraY - 80 * f10.margem);      // canto de baixo, a esquerda
    if (e > 0.01f) PL_ITEM(e, 300, 950) { e = 1;
      { const float p2[2] = { 0, 1 }; const unsigned c2[2] = { f10s_pack_rgba(5, 8, 11, 0), f10s_pack_rgba(5, 8, 11, (int)(125 * e)) };
        gfx_degrade((GfxRect){ -120 * f10.margem, 680, NV_VTELA_W, 400 + 80 * f10.margem }, 0, 0, 2, p2, c2); }

      logotitulo_desenhar(itemSala(), plTitulo(m), TXT_PAPEL_DISPLAY, 120, 912 + (1 - e) * 14, 260, 43, 700, e);
      plSoEpisodio(m, b, sizeof b);
      const CatItem *ci = itemSala();
      if (ci && ci->nomeEpisodio[0] && ci->episodio > 0) {
        char id[96];
        snprintf(id, sizeof id, "%s:%d:%d", ci->imdb, ci->temporada, ci->episodio);
        if (!strcmp(id, m->sala.ep)) snprintf(b + strlen(b), sizeof b - strlen(b), " · %s", ci->nomeEpisodio);
      }
      textoTok(TXT_PAPEL_BODY_L, b, 120, 968 + (1 - e) * 14, NV_C_GLASS_FG_88, e, 900);
    }
    juntosOrigem(0, 0); }
}

// --- a sala ---------------------------------------------------------------------------------------
static Uint32 plProntoEm[5], plLugarEm[5];     // quando acendeu; quando chegou
static char plLugarId[5][JSP_ID];
static const char *plIconeSala(int b) {
  switch (b) {
    case F10_ACT_COMECAR: return "aj_play";
    case F10_ACT_CONVIDAR: return "aj_user-plus";
    case F10_ACT_AJUSTES: return "aj_sliders-horizontal";
    case F10_ACT_ESCOLHER_FONTE: return "aj_layers";
    case F10_ACT_TENTAR_NOVO: return "aj_refresh-cw";
    default: return "aj_power";
  }
}
static void plEstadoMembro(int i, const JsMembro *p, char *b, size_t n) {
  if (membroSemFonte(i, p)) snprintf(b, n, "%s", i18n("Sem fonte"));
  else if (f10s_membro_pronto(p)) {      // "pronto" (ready), e nao "Pronto", que em ingles virou "Done"
    snprintf(b, n, "%s", i18n("pronto"));
    if (b[0] >= 'a' && b[0] <= 'z') b[0] -= 32;
  }
  else if (!p->on) snprintf(b, n, "%s", i18n("ausente"));
  else if (!strcmp(p->st, "procurando")) snprintf(b, n, "%s", i18n("Procurando fonte"));
  else if (p->pct > 0) snprintf(b, n, "%s %d%%", i18n("Carregando"), p->pct);
  else snprintf(b, n, "%s", i18n("Carregando"));
}
// O nome, que vira placa clara no foco.
static void plPlaca(const char *s, float x, float y, float larg, float f, float a) {
  TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, s, 243, 243, 239, 255, larg - 28);
  txt_desenhar_alpha(l, x, y + (36 - l.h) * 0.5f, a * (0.65f + 0.35f * anim_clamp(f, 0, 1)));
}
static void plLugar(int i, const JsMembro *p, float x, float y, float w, float f, float a) {
  float s = 72.0f * (1 + 0.12f * f), cx = x + 36, cy = y + 36, tx = x + 92, tw = w - 100;
  GfxRect av = { cx - s * 0.5f, cy - s * 0.5f - 2.5f * f, s, s };
  const JsMotor *m = juntos_motor();
  char est[96];
  int podeFocar = f10.camada == F10_CAM_SALA && !f10.mostrarConvite && !stream_folha_aberta() && !f10s_t28b();
  if (podeFocar) pontAlvo((GfxRect){ x, y, w - 8, 72 }, f10s_ptr_focar_sala, f10s_ptr_ativar_sala, -(i + 1), -(i + 1));
  if (!p) {
    float c = 0.95f;
    if (f > 0.01f) { gfx_sombra_caixa(av, s * 0.5f, 0, 10, 24, f10s_pack_rgba(0, 0, 0, (int)(120 * f * a))); gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_AC_GRAFITE), f * a); }
    corTok(av, 0.5f, NV_C_GLASS_CHIP, (1 - f) * a);
    if (f > 0.5f) c = 0.05f;
    gfx_icone((GfxRect){ cx - 13, cy - 13 - 2.5f * f, 26, 26 }, "aj_user-plus", c, c, c, a);
    plPlaca(i18n("Mais um lugar"), tx, y + 6, tw, f, a);
    textoTok(PL_ESTADO, i18n("Convidar"), tx, y + 41, NV_C_GLASS_FG_88, a, tw);
    return;
  }
  { const char *url = "", *nome = "";
    static PlRolo rEst[5];
    static float luzV[5];
    int pronto = !membroSemFonte(i, p) && f10s_membro_pronto(p);
    float luz = pronto ? 1 : p->on ? 0.10f + anim_clamp(p->pct / 100.0f, 0, 1) * 0.80f : 0, desde, pulo;
    rostoMembro(p, &url, &nome);
    // A luz sobe sem degrau, mesmo quando o numero salta.
    luzV[i] = ajustes_animacoes_reduzidas_usuario() ? luz : luzV[i] + (luz - luzV[i]) * (1 - expf(-5.0f * plDt));
    if (pronto && luzV[i] > 0.985f) luzV[i] = 1;
    if (pronto && luzV[i] >= 0.985f && !plProntoEm[i]) plProntoEm[i] = agoraUlt ? agoraUlt : 1;
    if (!pronto) plProntoEm[i] = 0;
    desde = plSeg(plProntoEm[i]);
    pulo = pronto && plProntoEm[i] && desde < 1.2f && !ajustes_animacoes_reduzidas_usuario() ? 1 + 0.10f * sinf(desde * 16) * expf(-5.5f * desde) : 1;
    { float sp = s * pulo; av = (GfxRect){ cx - sp * 0.5f, cy - sp * 0.5f - 5 * f, sp, sp }; }
    plRosto(av, p->id, nome, url, a);
    plSombraRosto(av, url, luzV[i], a);
    if (plProntoEm[i]) {
      float k = plForma(desde - 0.10f, 18, 0.55f), o = plForma(desde, 5, 1), okR, okG, okB, okA;
      unpackTok(NV_C_PRESSURE_OK, &okR, &okG, &okB, &okA);
      if (o < 0.98f) { float os = s * (1 + 0.55f * o);
        gfx_anel((GfxRect){ cx - os * 0.5f, cy - os * 0.5f, os, os }, 0.5f, 2, GFX_TOK_RGB(NV_C_SENSE_GELO), 0.8f * (1 - o) * a); }
      if (k > 0.01f) { GfxRect sl = { cx + 26 - 13 * k, cy + 25 - 13 * k - 5 * f, 26 * k, 26 * k };
        gfx_cor((GfxRect){ sl.x - 3 * k, sl.y - 3 * k, sl.w + 6 * k, sl.h + 6 * k }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), a);
        gfx_cor(sl, 0.5f, okR, okG, okB, a);
        gfx_icone((GfxRect){ sl.x + 5 * k, sl.y + 5 * k, 16 * k, 16 * k }, "aj_check", 0.02f, 0.12f, 0.07f, a); }
    } else if (membroSemFonte(i, p)) {
      float r, g, b, al; unpackTok(NV_C_PRESSURE_WARN, &r, &g, &b, &al);
      gfx_icone((GfxRect){ cx + 14, cy + 14, 24, 24 }, "aj_triangle-alert", r, g, b, a);
    }
    plPlaca(m && !strcmp(p->id, m->eu) ? i18n("Você") : nome, tx, y + 6, tw, 1, a);
    plEstadoMembro(i, p, est, sizeof est);
    plRolo(&rEst[i], est, PL_ESTADO, tx, y + 41, 0, membroSemFonte(i, p) ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG_88, a, tw);
  }
}
// Os rostos dos outros, um sobre o outro (sem anel e sem fundo). Devolve a largura.
static float plPilha(const JsMotor *m, float x, float cy, float lado, int so, float a) {
  int i, k = 0;
  for (i = 0; i < m->sala.n && k < 4; i++) {
    const JsMembro *p = &m->sala.m[i];
    const char *url = "", *nome = "";
    if (!strcmp(p->id, m->eu) || (so >= 0 && i != so)) continue;
    rostoMembro(p, &url, &nome);
    if (a > 0) plRosto((GfxRect){ x + k * lado * 0.80f, cy - lado * 0.5f, lado, lado }, p->id, nome, url, a * (p->on ? 1 : 0.4f));
    k++;
  }
  return k ? lado + (k - 1) * lado * 0.80f : 0;
}
// A pilula do canto: quem falta, ou todos.
static void plPilulaSala(const JsMotor *m, float a) {
  char t[200];
  const char *url = "", *nome = "";
  int i, falta = -1;
  float w = ilhaCompactaW(), x, pw;
  TxtLinha l;
  for (i = 0; i < m->sala.n && falta < 0; i++) if (membroSemFonte(i, &m->sala.m[i]) || !f10s_membro_pronto(&m->sala.m[i])) falta = i;
  if (falta >= 0 && strcmp(m->sala.m[falta].id, m->eu) && !membroSemFonte(falta, &m->sala.m[falta])) {
    rostoMembro(&m->sala.m[falta], &url, &nome);
    snprintf(t, sizeof t, i18n("Aguardando %s"), nome);
  } else if (falta >= 0) {
    if (!strcmp(m->sala.m[falta].id, m->eu)) { plEstadoMembro(falta, &m->sala.m[falta], t, sizeof t); falta = -2; }
    else { char q[160]; rostoMembro(&m->sala.m[falta], &url, &nome);
      snprintf(q, sizeof q, fraseEspera(&m->sala.m[falta]), nome);
      i = (int)strlen(q); if (i && q[i - 1] == '.') q[i - 1] = 0;
      snprintf(t, sizeof t, "%s", q); }
  } else snprintf(t, sizeof t, "%s", i18n(m->sala.n > 1 ? "Todos prontos" : "pronto"));
  if (t[0] >= 'a' && t[0] <= 'z') t[0] -= 32;
  if (m->sala.rel.estado == JSE_LOBBY && m->sala.autoMs > 0 && !f10s_t28b()) {
    int s = (int)ceil(fmax(0.0, (jsr_local(&m->rel, m->sala.autoMs) - (double)nv_ticks64()) / 1000.0));
    if (s > 0) { size_t c = strlen(t); snprintf(t + c, sizeof t - c, i18n(" · %d s"), s); }
  }
  l = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, t, 243, 242, 239, 255, 520);
  pw = plPilha(m, 0, 0, 38, falta >= 0 ? falta : -1, 0);
  w += (pw > 0 ? pw + 12 : 0) + l.w + 24;
  const int cel = plCelEu(m);
  if (cel) w += 34;
  { static float W, V; static Uint32 ant; float dt = ant ? fminf((Uint32)(agoraUlt - ant) / 1000.0f, .05f) : 0;
    if (!ant || agoraUlt - ant > 500) W = w;
    ant = agoraUlt; W = mov_mola(&V, W, w, dt, 16, 0.84f);
    x = 1872 - W;
    plVidro((GfxRect){ x, 31, W, 64 }, a);
    { GfxRecorteAnt r = gfx_recorte_dentro(x, 31, W, 64);
      static PlRolo q;
      if (cel) {      // o celular desta pessoa esta na sala
        float cr, cg, cb, ca; unpackTok(NV_C_PRESSURE_OK, &cr, &cg, &cb, &ca);
        gfx_icone((GfxRect){ x + 20, 51, 24, 24 }, "aj_smartphone", cr, cg, cb, a);
        x += 34;
      }
      plPilha(m, x + 22, 63, 38, falta >= 0 ? falta : -1, a);
      plRolo(&q, t, TXT_PAPEL_BODY_L_STRONG, x + 22 + (pw > 0 ? pw + 12 : 0), 31 + (64 - l.h) * 0.5f, 0, NV_C_GLASS_FG, a, 520);
      gfx_recorte_voltar(r); } }
  juntosui_desenhar_relogio(1850.0f, 43.0f, a);
}
// So a hora, no mesmo vidro: contagem, comeco e resumo.
static void plPilulaHora(float a) {
  float w = ilhaCompactaW();
  if (a <= 0.01f) return;
  juntosOrigem(f10.cantoX, f10.cantoY);
  plVidro((GfxRect){ 1872 - w, 31, w, 64 }, a);
  juntosui_desenhar_relogio(1850.0f, 43.0f, a);
  juntosOrigem(0, 0);
}
static void plConvite(void);
/* A retomada do catalogo so vale para o episodio escolhido na sala. */
static int plProgresso(const JsMotor *m, const CatItem *ci) {
  const float px = 120 * (1 + f10.margem);
  char ep[220], tempo[64] = "";
  int t = 0, e = 0;
  float r, g, b;
  const char *sep = strchr(m->sala.ep, ':');
  if (!ci) return 0;
  if (sep && sscanf(sep + 1, "%d:%d", &t, &e) != 2) return 0;
  if (ci->temporada != t || ci->episodio != e || (!t && ci->progresso <= 0)) return 0;
  ep[0] = 0;
  if (t && e) {
    plSoEpisodio(m, ep, sizeof ep);
    size_t n = strlen(ep);
    if (ci->nomeEpisodio[0]) snprintf(ep + n, sizeof ep - n, " · %s", ci->nomeEpisodio);
  }
  if (ci->restanteMin > 0) snprintf(tempo, sizeof tempo, i18n("%d min restantes"), ci->restanteMin);
  TxtLinha dir = txt_linha_corta(TXT_CB_22M, tempo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 320);
  textoTok(TXT_CB_22B, ep, px, 754, NV_C_GLASS_FG, 1, 740 - dir.w);
  if (dir.w) txt_desenhar_alpha(dir, px + 760 - dir.w, 754, 0.88f);
  if (ci->progresso > 0) {
    ajustes_acento(&r, &g, &b);
    corTok((GfxRect){px, 796, 760, 6}, .5f, NV_C_GLASS_CHIP, 1);
    gfx_cor((GfxRect){px, 796, 760 * anim_clamp(ci->progresso / 100.f, 0, 1), 6}, .5f, r, g, b, 1);
  }
  return 1;
}
// A sala desenha nas coordenadas da pagina do titulo, que comeca em 0,0 e nao no
// meio. A pagina acompanha a tela virtual: a origem completa o que dethero_sala_dy
// nao traz (acima de 100%; dali para baixo a conta ja vem feita e isto da 0).
static void plOrigemPagina(int comProg) {
  const float v = 2 * f10.sobraY, ac = dethero_acoes_y(), y = ac > 0 ? ac - 670 - v : 106;
  juntosOrigem(-f10.sobraX, anim_clamp(y, 0, comProg ? 149 : 212) + v - dethero_sala_dy(comProg) - f10.sobraY);
}
static void plDesenharSala(void) {
  const JsMotor *m = juntos_motor();
  F10FocusItem items[F10S_MAX_ITEMS];
  int i, nb, n, cad, folhas;
  f10s_sala_build_items(&f10, m, items, NULL, &nb, NULL);
  float x, e, lw;
  const float px = 120 * (1 + f10.margem);
  char linha[260];
  if (!m) return;
  if (f10.conviteSobrePlayer) { if (f10.camada == F10_CAM_SALA) ponteiro_camada(); juntosOrigem(f10.cantoX, f10.cantoY); plConvite(); juntosOrigem(0, 0); return; }
  n = m->sala.n < 5 ? m->sala.n : 5;
  cad = n;
  for (i = 0; i < 5; i++) {
    const char *id = i < n ? m->sala.m[i].id : "";
    if (strcmp(plLugarId[i], id)) {
      snprintf(plLugarId[i], sizeof plLugarId[i], "%s", id);
      plLugarEm[i] = id[0] ? (agoraUlt ? agoraUlt : 1) : 0; plProntoEm[i] = 0;
    }
  }
  { // A SALA E A PROPRIA PAGINA DO TITULO: a arte e os veus sao os mesmos, entao
    // so os botoes que nao ficam se dissolvem (0,2 s). Nada pisca.
    float op0 = gfx_opacidade_grupo;
    static PlRolo rPrim, rEtq;
    static float etqX;
    GfxTransforma pag;
    float dy;
    // O relogio da virada e so da ENTRADA na sala: voltar de uma folha nao refaz.
    static Uint32 viraEm, visto;
    const int entrou = !visto || agoraUlt - visto > 300;
    float tv;
    if (entrou) viraEm = agoraUlt ? agoraUlt : 1;
    visto = agoraUlt ? agoraUlt : 1;
    tv = plSeg(viraEm);
    if (entrou && dethero_primario_rotulo()[0]) {      // o rotulo rola de "Continuar" para "Comecar"
      snprintf(rPrim.novo, sizeof rPrim.novo, "%s", dethero_primario_rotulo()); rPrim.velho[0] = 0; rPrim.em = 0; }
    const CatItem *ci = itemSala();
    // Arte e veus entram de uma vez: sao os da propria pagina. Em fusao, os
    // botoes antigos ficavam aparecendo por baixo dos novos.
    plArteZ(0, 0.03f * plRec, 1); plVeus(1);
    corTok(telaReal(), 0, NV_C_BG_NEUTRAL, 0.40f * plRec);
    gfx_opacidade_grupo = op0;
    if (f10.camada == F10_CAM_SALA && !f10.mostrarConvite) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
    }
    plOrigemPagina(ci && ci->progresso > 0);
    pag = gfx_transforma_ler();
    // Atras de uma folha a pagina recua: encolhe, escurece e sai de foco.
    gfx_transformar_sobre(px, 640, 1 - 0.035f * plRec, 0, 0);
    // Titulo e meta ja estavam na pagina, no mesmo lugar: nao piscam.
    PL_TROCA(plRec * 2.0f, 1 - 0.4f * plRec) {
      if (!detail_hero_sala(m->sala.ep)) {
        dy = dethero_sala_dy(ci && ci->progresso > 0);
        logotitulo_desenhar(ci, plTitulo(m), TXT_CB_96B, px, 478 + dy, 640, 106, 760, 1);
        if (ci && ci->meta[0]) snprintf(linha, sizeof linha, "%s%s%s", ci->genero, ci->genero[0] ? " · " : "", ci->meta);
        else plSoEpisodio(m, linha, sizeof linha);
        const char *tmdb = NULL;
#ifdef NV_SHOT_HOOKS
        tmdb = shotTmdb;
#endif
        { GfxTransforma ant = gfx_transforma_ler();
          gfx_transformar_sobre(0, 0, 1, 0, dy);
          dethero_meta_sala(linha, tmdb, NULL, 1);
          gfx_transforma_por(ant); }
      }
      dy = dethero_sala_dy_atual();
      if (plRec < 0.98f) { const float opA = gfx_opacidade_grupo; gfx_opacidade_grupo *= 1 - anim_clamp(plRec * 1.6f, 0, 1);
      x = px; lw = 0;
      for (i = 0; i < nb; i++) {
        int desab = !items[i].enabled, pil = i == 0;
        const char *rot = rotuloBotao(items[i].action_id);
        float w = pil ? fmaxf(330, 64 + 36 + txt_largura(TXT_PAPEL_LABEL, rot)) : 64;
        // A pilula parte da largura que tinha no titulo e vira a da sala.
        if (pil && dethero_primario_w() > 0) w = dethero_primario_w() + (w - dethero_primario_w()) * plForma(tv, 17, 0.86f);
        float f = f10.camada == F10_CAM_SALA && !f10.mostrarConvite && !stream_folha_aberta() ? lobbyMov.x[i] : 0;
        // O botao sai de onde estava no titulo (mesmo centro) e vira o da sala.
        const float em = plForma(tv, 17, 0.86f), h0 = dethero_primario_h() > 0 ? dethero_primario_h() : 64;
        const float h = h0 + (64 - h0) * em, de = pil ? x : dethero_circulo_x(i - 1);
        GfxRect r = { de >= 0 && !pil ? de + (x - de) * em : x, 698 + dy - h * 0.5f, pil ? w : h, h };
        GfxTransforma d;
        if (!desab && f10.camada == F10_CAM_SALA && !f10.mostrarConvite) pontAlvo(r, f10s_ptr_focar_sala, f10s_ptr_ativar_sala, i, items[i].action_id);
        d = movfoco_ini(r, movfoco_pose_faixa(&lobbyMov, i, pil ? MOVF_BOTAO : MOVF_CIRCULO, 0, nb - 1));
        e = anim_clamp(plForma(tv - i * 0.02f, 20, 1), 0, 1);
        if (pil) plBotao(r, plIconeSala(items[i].action_id), &rPrim, rot, f, &lobbyMov, i, desab, 1);
        else if (e > 0.99f || !dethero_circulo_icone(i - 1)) plBotao(r, plIconeSala(items[i].action_id), NULL, NULL, f, &lobbyMov, i, desab, 1);
        else {      // o circulo nunca fica vazio: o icone velho vira o novo
          const float lv = 25 * (1 - 0.4f * e), ln = 25 * (0.6f + 0.4f * e);
          corTok(r, 0.5f, NV_C_GLASS_CHIP, 1);
          gfx_icone((GfxRect){ r.x + (r.w - lv) * 0.5f, r.y + (r.h - lv) * 0.5f, lv, lv }, dethero_circulo_icone(i - 1), 0.95f, 0.95f, 0.94f, 1 - e);
          gfx_icone((GfxRect){ r.x + (r.w - ln) * 0.5f, r.y + (r.h - ln) * 0.5f, ln, ln }, plIconeSala(items[i].action_id), 0.95f, 0.95f, 0.94f, e * (desab ? 0.38f : 1));
        }
        movfoco_fim(d);
        x += w + 12.0f; lw = x;
      }
      // Os circulares que a sala nao usa apagam onde estavam.
      { float some = 1 - plForma(tv, 30, 1);
        for (i = nb - 1; some > 0.02f && dethero_circulo_x(i) >= 0; i++) {
          const float l = 56 * (0.6f + 0.4f * some), x0 = dethero_circulo_x(i) + (56 - l) * 0.5f, y0 = 670 + dy + (56 - l) * 0.5f;
          corTok((GfxRect){ x0, y0, l, l }, 0.5f, NV_C_GLASS_CHIP, some);
          gfx_icone((GfxRect){ x0 + l * 0.28f, y0 + l * 0.28f, l * 0.44f, l * 0.44f }, dethero_circulo_icone(i), 0.95f, 0.95f, 0.94f, some); } }
      // O nome da acao em foco, no mesmo chip da pagina do titulo.
      { int fi = lobbyMov.foco;
        float v = fi > 0 && fi < nb ? plForma(lobbyMov.idade[fi] - 0.09f, 16, 1) : 0;
        if (v > 0.01f) {
          const char *t = rotuloBotao(items[fi].action_id);
          float w = txt_largura(TXT_PAPEL_BODY_L_STRONG, t) + 40;
          TxtLinha l = txt_linha(TXT_PAPEL_BODY_L_STRONG, t, 243, 242, 239, 255);
          (void)rEtq; (void)etqX;
          w = l.w + 36;
          gfx_cor((GfxRect){ lw - (1 - v) * 14, 676.5f + dy, w, 43 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.80f * v);
          txt_desenhar_alpha(l, lw + 18 - (1 - v) * 14, 676.5f + dy + (43 - l.h) * 0.5f, v);
        } }
      { float w = fminf(256.0f, 1680.0f / (cad > 0 ? cad : 1)), yP;
        { GfxTransforma ant = gfx_transforma_ler();
          gfx_transformar_sobre(0, 0, 1, 0, dy);
          yP = plProgresso(m, ci) ? 828 : 772;
          gfx_transforma_por(ant); }
        yP += dy;
        for (i = 0; i < cad; i++) {
          float f = 0;
          float v = plForma(tempoEntrada - 0.10f - i * 0.045f, 15, 1);
          if (i < n && plLugarEm[i]) v = fminf(v, plForma(plSeg(plLugarEm[i]), 15, 1));
          if (v > 0.995f) plLugar(i, i < n ? &m->sala.m[i] : NULL, px + i * w, yP, w, f, 1);
          else PL_ITEM(v, px + i * w + 120, yP + 36) plLugar(i, i < n ? &m->sala.m[i] : NULL, px + i * w, yP, w, 0, 1);
        } }
      gfx_opacidade_grupo = opA; }
    }
    gfx_transforma_por(pag);
  }
  if (plRec < .99f) {
    float base = n > 3 ? 752 : 1012;
    juntosOrigem(f10.cantoX, f10.sobraY - 68 * f10.margem);      // canto de baixo, a direita
    plDesenharConversa(base, base - 372, (1 - plRec) * anim_suave(tempoEntrada / 0.3f));
  }
  folhas = f10.mostrarConvite || plFolhaW[0] > 0.01f || plFsViva() ||
           f10.camada == F10_CAM_SAIR_ENTRAR || f10.camada == F10_CAM_SAIR || stream_folha_aberta();
  juntosOrigem(f10.cantoX, f10.cantoY);
  if (!folhas && !plTecladoMeu) {
    if (!plIlhaViva()) { plPilulaSala(m, 1); if (plNaEspera()) pontAlvo((GfxRect){ 1420, 31, 452, 64 }, NULL, plPontAbrirIlha, 0, 0); }
    else plIlhaEspera(1);
  }
  plConvite();
  fsDesenhar();
  juntosOrigem(0, 0);
}

// --- a folha que nasce da Ilha -------------------------------------------------------------------
static Uint32 plFolhaEm[2], plFolhaFim[2];     // quando abriu, quando fechou
static float plFolhaItem(int q, int i) {
  if (plFolhaFim[q]) return 1 - plForma(plSeg(plFolhaFim[q]), 30, 1);
  return plForma(plSeg(plFolhaEm[q]) - 0.09f - (i > 7 ? 7 : i) * 0.034f, 15, 1);
}
static float plFolhaV[2];    // 0 = convite, 1 = ajustes: 0..1 com mola
static GfxRect plFolhaRect(GfxRect r, float k) {
  float w0 = ilhaCompactaW(), w = w0 + (r.w - w0) * k, h = 64 + (r.h - 64) * k;
  return (GfxRect){ r.x + r.w - w, r.y, w, h };
}

static void plCasca(GfxRect R, float veu, float a) {
  if (veu > 0.004f) corTok(telaReal(), 0, NV_C_BG_NEUTRAL, veu);
  plVidro(R, a);
  juntosui_desenhar_relogio(R.x + R.w - 22.0f, R.y + 12.0f, a);
}

// --- convidar ----------------------------------------------------------------------------------------
#define PL_AMIGO_W 192.0f
static MovFoco plConvMov, plConvBt;      // os rostos; [0] gerar outro, [1] QR/celular
static PlRolo plConvEst[FOLHA_AMIGOS];
// A LISTA COM BUSCA: a mesma Ilha, com o campo no lugar do titulo. Na fileira
// ficam 8 rostos; aqui, todos, com quem esta online primeiro e depois por nome.
#define PL_LINHA_H 68.0f
#define PL_LISTA_VIS 6
static int plFil[FOLHA_AMIGOS];      // plLFoco -1 = o campo
static float plLRol, plLRolV, plLMola[FOLHA_AMIGOS], plLMolaV[FOLHA_AMIGOS], plListaK, plListaKV;
static Uint32 plListaEm;
static int plListaNaTela(void) { return plLista && f10.mostrarConvite && f10.camada == F10_CAM_SALA; }
static int plOrdem(const void *pa, const void *pb) {
  int a = *(const int *)pa, b = *(const int *)pb, r;
  char x[96], y[96];
  if (!f10.amigos[a].online != !f10.amigos[b].online) return !f10.amigos[a].online - !f10.amigos[b].online;
  busca_normalizar(f10.amigos[a].nome, x, sizeof x); busca_normalizar(f10.amigos[b].nome, y, sizeof y);
  r = strcmp(x, y);
  return r ? r : a - b;
}
static void plFiltrar(void) {
  char q[96], n[96];
  int i, antes = plLFoco >= 0 && plLFoco < plFilN ? plFil[plLFoco] : -1;
  busca_normalizar(plBusca, q, sizeof q);
  for (i = plFilN = 0; i < f10.nAmigos; i++) {
    busca_normalizar(f10.amigos[i].nome, n, sizeof n);
    if (!q[0] || strstr(n, q)) plFil[plFilN++] = i;
  }
  qsort(plFil, (size_t)plFilN, sizeof plFil[0], plOrdem);
  if (plLFoco >= 0) {      // o foco segue a pessoa; se ela saiu do filtro, volta ao comeco
    plLFoco = plFilN ? 0 : -1;
    for (i = 0; i < plFilN; i++) if (plFil[i] == antes) plLFoco = i;
  }
}
static void plListaAbrir(void) {
  plLista = 1; plBusca[0] = 0; plLFoco = -1; plLRol = plLRolV = 0;
  plListaEm = agoraUlt ? agoraUlt : 1;
  memset(plLMola, 0, sizeof plLMola);
  plFiltrar();
  if (plFilN) plLFoco = 0;
}
#ifdef NV_SHOT_HOOKS
int juntosui_shot_lista_n(void) { return plFilN; }
float juntosui_shot_conv_scroll(void) { return convScroll; }
#endif
static void plListaFechar(void) { plLista = 0; plBusca[0] = 0; }
static void plListaTeclado(void) {      // o teclado da TV, para quem so tem o controle
  plTecladoMeu = 2;
  teclado_abrir_com(i18n("Buscar amigo"), "", 40, "abcdefghijklmnopqrstuvwxyz0123456789 .-_", plBusca);
  teclado_aceitar_utf8(1);
}
static void plListaTecla(const SDL_Event *e, SDL_Keycode k) {
  size_t c = strlen(plBusca);
  if (e->type == SDL_TEXTINPUT) {
    if (c + strlen(e->text.text) < sizeof plBusca - 1 && (c || e->text.text[0] != ' ')) {
      strcat(plBusca, e->text.text);
      plLFoco = -1; plFiltrar();
    }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (k == SDLK_BACKSPACE && c) {
    do c--; while (c && ((unsigned char)plBusca[c] & 0xC0) == 0x80);
    plBusca[c] = 0; plLFoco = -1; plFiltrar();
    return;
  }
  if (nv_tecla_voltar(e)) {      // primeiro limpa a busca, depois fecha a lista
    if (plBusca[0]) { plBusca[0] = 0; plLFoco = -1; plFiltrar(); }
    else { plListaFechar(); focoConv = -3; }
    return;
  }
  if (k == SDLK_DOWN) { if (plLFoco + 1 < plFilN) plLFoco++; }
  else if (k == SDLK_UP) { if (plLFoco >= 0) plLFoco--; }
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (plLFoco >= 0 && plLFoco < plFilN) convidarAmigo(plFil[plLFoco]);
    else if (plBusca[0] && plFilN == 1) convidarAmigo(plFil[0]);
    else plListaTeclado();
  }
}
static void plPontLinha(int a, int b) { (void)b; if (plListaNaTela() && a < plFilN) plLFoco = a; }
static void plPontConvidar(int a, int b) { (void)b; if (plListaNaTela() && a >= 0 && a < plFilN) { plLFoco = a; convidarAmigo(plFil[a]); } else if (plListaNaTela() && a < 0) { plLFoco = -1; plListaTeclado(); } }
static void plListaPasso(float dt) {
  int i;
  float max, alvo;
  plListaK = mov_mola_assenta(&plListaKV, plListaK, plLista ? 1 : 0, dt, 16, 0.9f);
  if (!plLista) return;
  max = fmaxf(0, plFilN * PL_LINHA_H - PL_LISTA_VIS * PL_LINHA_H);
  alvo = anim_clamp(((plLFoco < 0 ? 0 : plLFoco) - (PL_LISTA_VIS - 2)) * PL_LINHA_H, 0, max);
  // Rola so quando o foco chega perto da borda.
  { static float parado; float t = (plLFoco < 0 ? 0 : plLFoco) * PL_LINHA_H;
    if (parado > max) parado = max;
    if (t - PL_LINHA_H < parado) parado = fmaxf(0, t - PL_LINHA_H);
    if (t + 2 * PL_LINHA_H > parado + PL_LISTA_VIS * PL_LINHA_H) parado = alvo;
    if (plLFoco < 0) parado = 0;
    alvo = anim_clamp(parado, 0, max); }
  plLRol = mov_mola_assenta(&plLRolV, plLRol, alvo, dt, 18, 1);
  for (i = 0; i < FOLHA_AMIGOS; i++) plLMola[i] = mov_mola_assenta(&plLMolaV[i], plLMola[i], i == plLFoco ? 1 : 0, dt, 22, 1);
}
// A LISTA EM TRES NIVEIS (dono, 29/12: "nao tem diferenciacao do que e lista,
// componente etc"): a folha com o titulo, o CAMPO com cara de campo e a CAIXA da
// lista, com linhas divididas, o foco de borda a borda e a acao em cada linha.
static void plListaDesenhar(float bx, float bw, float a) {
  const JsMotor *m = juntos_motor();
  const float wx = bx - 20, ww = bw + 40, fy = 101, y0 = 173, h = PL_LISTA_VIS * PL_LINHA_H;
  float x = wx + 56, w = 0;
  int i, ativa = plListaNaTela();
  char b[160];
  TxtLinha l;
  textoTok(TXT_PAPEL_TITLE, i18n("Convidar"), bx, 46, NV_C_GLASS_FG, a, 300);
  { GfxRect c = { wx, fy, ww, 56 };
    float pisca;
    static float fm, fv; fm = mov_mola_assenta(&fv, fm, plLFoco < 0 ? 1 : 0, plDt, 22, 1);
    gfx_cor(c, 0.5f, 1, 1, 1, (0.09f + 0.87f * fm) * a);
    if (fm < 0.99f) gfx_anel(c, 0.5f, 1.5f, 1, 1, 1, 0.16f * (1 - fm) * a);
    { float k = 0.95f - 0.90f * anim_suave(fm);
      int t = (int)(k * 255);
      gfx_icone((GfxRect){ wx + 20, fy + 17, 22, 22 }, "aj_search", k, k, k, a * 0.85f);
      if (!plBusca[0]) { snprintf(b, sizeof b, "%s · %d", i18n("Buscar amigo"), f10.nAmigos);
        l = txt_linha_corta(TXT_PAPEL_BODY_L, b, t, t, t, 255, ww - 80);
        txt_desenhar_alpha(l, x, fy + 28 - l.h * 0.5f, a * 0.65f); }
      else { GfxRecorteAnt q = gfx_recorte_dentro(x, fy, ww - 80, 56);
        float mais;
        l = txt_linha(TXT_PAPEL_BODY_L_STRONG, plBusca, t, t, t, 255);
        mais = fmaxf(0, l.w + 8 - (ww - 80));
        txt_desenhar_alpha(l, x - mais, fy + 28 - l.h * 0.5f, a);
        gfx_recorte_voltar(q);
        w = l.w - mais + 4; }
      pisca = ajustes_animacoes_reduzidas_usuario() ? 1 : anim_clamp(0.5f + 2.2f * cosf(agoraUlt / 1000.0f * 6.0f), 0, 1);
      if (plLFoco < 0) gfx_cor((GfxRect){ x + w, fy + 15, 2.5f, 26 }, 0, k, k, k, a * pisca); }
    if (ativa) pontAlvo(c, NULL, plPontConvidar, -1, 0); }
  { GfxRect caixa = { wx, y0 - 8, ww, h + 16 };
    gfx_cor(caixa, 24 / caixa.h, 0, 0, 0, 0.30f * a);
    gfx_anel(caixa, 24 / caixa.h, 1.5f, 1, 1, 1, 0.08f * a); }
  if (!plFilN) {
    textoTok(TXT_PAPEL_BODY_L, i18n("Ninguém com esse nome"), bx, y0 + 24, NV_C_GLASS_FG_66, a, bw);
    return;
  }
  { GfxRecorteAnt r = gfx_recorte_dentro(wx, y0, ww, h);
    for (i = 0; i < plFilN; i++) {
      int id = plFil[i], j, dentro = 0;
      float y = y0 + i * PL_LINHA_H - plLRol, f = anim_clamp(plLMola[i], 0, 1), e, cy = y + PL_LINHA_H * 0.5f;
      if (y + PL_LINHA_H < y0 || y > y0 + h) continue;
      for (j = 0; m && j < m->sala.n; j++) dentro |= !strcmp(m->sala.m[j].id, f10.amigos[id].id);
      e = plForma(plSeg(plListaEm) - 0.05f - (i > 7 ? 7 : i) * 0.030f, 15, 1);
      // o fio entre linhas some junto do foco
      if (i + 1 < plFilN && f < 0.5f && anim_clamp(plLMola[i + 1], 0, 1) < 0.5f)
        gfx_cor((GfxRect){ wx + 80, y + PL_LINHA_H - 0.5f, ww - 100, 1 }, 0, 1, 1, 1, 0.09f * a);
      PL_ITEM(e, wx + ww * 0.5f, cy) {
        PlSinal v = plSinal(f10.amigos[id].id, f10.amigos[id].marcado, dentro);
        GfxRect linha = { wx + 6, y + 3, ww - 12, PL_LINHA_H - 6 };
        GfxTransforma ant = movfoco_ini(linha, plSinalPose(v));
        const int claro = f > 0.5f;
        const unsigned tinta = claro ? NV_C_GLASS_BG : NV_C_GLASS_FG;
        float dir = linha.x + linha.w - 8, livre;
        if (f > 0.01f) {
          gfx_sombra_caixa(linha, 16, 0, 8, 22, movfoco_cor(0, 0, 0, 0.45f * f * a));
          movfoco_volume_raio(linha, 16, 0.975f, 0.98f, 0.985f, plSeg(plListaEm), f * a);
        }
        plRosto((GfxRect){ wx + 18, cy - 24, 48, 48 }, f10.amigos[id].id, f10.amigos[id].nome, f10.amigos[id].av, a);
        if (f10.amigos[id].online) {
          float cr, cg, cb, ca; unpackTok(NV_C_PRESSURE_OK, &cr, &cg, &cb, &ca);
          gfx_cor((GfxRect){ wx + 52, cy + 10, 16, 16 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), a);
          gfx_cor((GfxRect){ wx + 55, cy + 13, 10, 10 }, 0.5f, cr, cg, cb, a);
        }
        if (v.texto) {
          float tw = txt_largura(PL_ESTADO, v.texto);
          if (tw > 300) tw = 300;
          textoTok(PL_ESTADO, v.texto, dir - tw - 10, cy - 12, claro ? NV_C_GLASS_BG : v.cor, a, 300);
          plSinalIcone(v, dir - tw - 32, cy, 22, a);
          livre = tw + 60;
        } else if (claro) {
          float tw = txt_largura(PL_ESTADO, i18n("Convidar")), pw = tw + 58;
          GfxRect p = { dir - pw, cy - 22, pw, 44 };
          gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), f * a);
          gfx_icone((GfxRect){ p.x + 16, cy - 10, 20, 20 }, "aj_user-plus", 0.95f, 0.95f, 0.94f, f * a);
          textoTok(PL_ESTADO, i18n("Convidar"), p.x + 42, cy - 12, NV_C_GLASS_FG, f * a, 200);
          livre = pw + 16;
        } else {
          GfxRect p = { dir - 46, cy - 20, 40, 40 };
          gfx_cor(p, 0.5f, 1, 1, 1, 0.09f * a);
          gfx_icone((GfxRect){ p.x + 10, p.y + 10, 20, 20 }, "aj_user-plus", 0.95f, 0.95f, 0.94f, 0.75f * a);
          livre = 62;
        }
        livre = linha.x + linha.w - (wx + 80) - livre - 8;
        textoTok(TXT_PAPEL_BODY_L_STRONG, f10.amigos[id].nome, wx + 80, cy - 26, tinta, a, livre);
        textoTok(PL_ESTADO, f10.amigos[id].online ? i18n("Online agora") : i18n("Offline"), wx + 80, cy + 2, claro ? NV_C_GLASS_BG : NV_C_GLASS_FG_66, claro ? 0.7f * a : a, livre);
        movfoco_fim(ant);
      }
      if (ativa) pontAlvo((GfxRect){ wx, y, ww, PL_LINHA_H }, plPontLinha, plPontConvidar, i, 0);
    }
    gfx_recorte_voltar(r); }
  if (plFilN > PL_LISTA_VIS) {      // a barra de rolagem diz que e uma lista e onde se esta
    float total = plFilN * PL_LINHA_H, th = fmaxf(36, h * h / total), ty = y0 + (h - th) * anim_clamp(plLRol / (total - h), 0, 1);
    gfx_cor((GfxRect){ wx + ww + 3, ty, 4, th }, 2.0f / th, 1, 1, 1, 0.35f * a);
  }
}
static float plCelK, plCelKV;      // 0 = QR, 1 = "Celular conectado"
static Uint32 plCelEm;
static void plCelPasso(float dt) {
  if (f10.convCelAtivo && !plCelEm) plCelEm = agoraUlt ? agoraUlt : 1;
  if (!f10.convCelAtivo) plCelEm = 0;
  if (plFolhaW[0] < 0.02f) { plCelK = f10.convCelAtivo; plCelKV = 0; }      // ja abre no estado certo
  else plCelK = mov_mola_assenta(&plCelKV, plCelK, f10.convCelAtivo, dt, 15, 0.9f);
}
static float plConviteH(int modo) {
  int botoes = convItemValido(-1, modo) || convItemValido(-3, modo);
  float h = modo == 2 ? 483 : botoes ? 577 : 519;
  if (modo != 2) h += ((botoes ? 483 : 425) - h) * plCelK;
  return h + (142 + PL_LISTA_VIS * PL_LINHA_H + 28 - h) * plListaK;
}
static void plCelular(float x, float y, float a, int ligado) {
  // O aviso cai no celular desenhado 0,6 s depois que a folha abre.
  static Uint32 desde; static int estava;
  int aberto = f10.mostrarConvite;
  float t, k, v;
  GfxRecorteAnt r;
  if (aberto && !estava) desde = agoraUlt ? agoraUlt : 1;
  estava = aberto;
  t = plSeg(desde) - 0.6f; k = plForma(t, 15, 0.62f);
  v = t > 0 && t < 0.5f && !ajustes_animacoes_reduzidas_usuario() ? 2.4f * sinf(t * 46) * expf(-9 * t) : 0;
  x += v;
  const GfxRect celular = { x, y, 62, 110 };
  const float stops[] = { 0, 1 };
  const unsigned tela[] = { NV_C_V3_LINE, NV_C_GLASS_BG };
  const unsigned aviso[] = { NV_C_AC_AZUL_ARTICO, NV_C_SENSE_BLUE, NV_C_AVATAR_VIOLET };
  const float faixa[] = { 0, 0.5f, 1 };
  float op = gfx_opacidade_grupo;
  gfx_opacidade_grupo = op * a;
  gfx_sombra_caixa(celular, 14, 0, 8, 20, NV_C_FLOW00_SHADOW);
  gfx_degrade(celular, 14, 0, 2, stops, tela);
  gfx_opacidade_grupo = op;
  gfx_anel(celular, 14 / 110.0f, 2, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
  corTok((GfxRect){ x + 21, y + 7, 20, 5 }, 0.5f, NV_C_GLASS_FG_32, a);
  r = gfx_recorte_dentro(x + 2, y + 2, 58, 106);
  if (ligado) {      // na sala: a tela acende e o visto estoura uma vez
    float p = plForma(plSeg(plCelEm ? plCelEm : plCelAvisoEm) - 0.28f, 18, 0.5f), d = 36 * p, r_, g, b_, al;
    unpackTok(NV_C_PRESSURE_OK, &r_, &g, &b_, &al);
    gfx_cor((GfxRect){ x + 2, y + 2, 58, 106 }, 12 / 106.0f, r_, g, b_, 0.14f * a * anim_clamp(p, 0, 1));
    if (d > 0.5f) { gfx_cor((GfxRect){ x + 31 - d * 0.5f, y + 57 - d * 0.5f, d, d }, 0.5f, r_, g, b_, a);
      gfx_icone((GfxRect){ x + 31 - d * 0.31f, y + 57 - d * 0.31f, d * 0.62f, d * 0.62f }, "aj_check", GFX_TOK_RGB(NV_C_GLASS_BG), a); }
  } else { float ny = y + 20 - (1 - k) * 52, na = a * anim_clamp(k * 2, 0, 1);
    corTok((GfxRect){ x + 6, ny, 50, 27 }, 8 / 27.0f, NV_C_GLASS_FG, na);
    gfx_opacidade_grupo = op * na;
    gfx_degrade((GfxRect){ x + 11, ny + 7, 13, 13 }, 4, 1, 3, faixa, aviso);
    gfx_opacidade_grupo = op;
    corTok((GfxRect){ x + 28, ny + 8, 22, 4 }, 0.5f, NV_C_V3_LINE, na);
    corTok((GfxRect){ x + 28, ny + 15, 15, 4 }, 0.5f, NV_C_V3_LINE, 0.5f * na); }
  gfx_recorte_voltar(r);
}
static void plConvite(void) {
  const JsMotor *m = juntos_motor();
  float k = plFolhaW[0], a = 1, y, bx = 1264, bw = 576;
  int modo = convModoAtual(), i, ativa = f10.camada == F10_CAM_SALA && f10.mostrarConvite;
  GfxRect r = { 1232, 31, 640, plConviteH(modo) }, R;
  GfxRecorteAnt cl;
  char b[180];
  if (k <= 0.01f) return;
  if (ativa) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, f10s_ptr_fechar_convite, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  R = plFolhaRect(r, k);
  plCasca(R, f10.conviteSobrePlayer ? 0.30f * anim_clamp(k, 0, 1) : 0, anim_clamp(k * 5, 0, 1));
  cl = gfx_recorte_dentro(R.x, R.y, R.w, R.h);
  if (plListaK > 0.02f) PL_TROCA((1 - anim_clamp(plListaK, 0, 1)) * 10, anim_clamp(plListaK * 1.6f - 0.6f, 0, 1)) plListaDesenhar(bx, bw, a);
  if (plListaK > 0.98f) { gfx_recorte_voltar(cl); return; }
  if (plLista) ativa = 0;
  PL_TROCA(anim_clamp(plListaK, 0, 1) * 10, 1 - anim_clamp(plListaK * 1.8f, 0, 1)) {
  PL_ITEM(plFolhaItem(0, 0), bx + 60, 62) textoTok(TXT_PAPEL_TITLE, i18n("Convidar"), bx, 46, NV_C_GLASS_FG, a, 380);
  y = 31 + 72;
  if (modo == 2) {
    const char *c = nomeCelularAtual();
    float fr, fg, fb, fa; unpackTok(NV_C_GLASS_FG_88, &fr, &fg, &fb, &fa);
    PL_ITEM(plFolhaItem(0, 1), bx + 43, y + 50) plCelular(bx + 12, y + 4, a, 0);
    (void)c;
    snprintf(b, sizeof b, "%s", i18n("Avisamos no seu celular"));
    PL_ITEM(plFolhaItem(0, 2), bx + 280, y + 30) textoTok(TXT_PAPEL_SECTION, b, bx + 104, y + 31, NV_C_GLASS_FG, a, bw - 104);
    PL_ITEM(plFolhaItem(0, 3), bx + 280, y + 64) txt_bloco_corta(PL_ESTADO, i18n("Abra o aviso do Nuvio para chamar mais gente."), (int)(fr * 255), (int)(fg * 255), (int)(fb * 255),
                    bx + 104, y + 66, bw - 104, 25, a * fa * 0.88f, 2);
    y += 130;
  } else {
    float ck = anim_clamp(plCelK, 0, 1);
    if (juntos_codigo()[0]) snprintf(b, sizeof b, "%.3s-%s", juntos_codigo(), juntos_codigo() + 3);
    else snprintf(b, sizeof b, "%s", i18n("Preparando…"));
    // O celular leu o QR: o codigo sai e o telefone entra no lugar.
    if (ck > 0.02f) PL_TROCA((1 - ck) * 9, anim_clamp(ck * 1.7f - 0.7f, 0, 1)) {
      PL_ITEM(plFolhaItem(0, 1), bx + 43, y + 50) plCelular(bx + 12, y + 4, a, 1);
      PL_ITEM(plFolhaItem(0, 2), bx + 280, y + 30) textoTok(TXT_PAPEL_SECTION, i18n("Celular conectado"), bx + 104, y + 31, NV_C_GLASS_FG, a, bw - 104);
      PL_ITEM(plFolhaItem(0, 3), bx + 280, y + 64) {      // os amigos ainda entram pelo codigo
        float w = txt_largura(PL_ESTADO, i18n("Código da sala"));
        textoTok(PL_ESTADO, i18n("Código da sala"), bx + 104, y + 67, NV_C_GLASS_FG_88, a, 300);
        textoTok(PL_ESTADO, b, bx + 104 + w + 9, y + 67, NV_C_GLASS_FG_88, a, 200); }
    }
    if (ck < 0.98f) PL_TROCA(ck * 12, 1 - anim_clamp(ck * 2, 0, 1)) {
    GfxRect q = { bx, y, 198, 198 };
    GLuint t = f10s_qr_textura(juntos_url_celular(), modo == 1, f10.genGuard.qr_gen);
    PL_ITEM(plFolhaItem(0, 1), q.x + 99, q.y + 99) {
    corTok(q, 10 / q.h, NV_C_QR_PAPER, a);
    if (t) gfx_rect((GfxRect){ q.x + 24, q.y + 24, 150, 150 }, t, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, a);
    else gfx_arco((GfxRect){ q.x + 69, q.y + 69, 60, 60 }, 4, fmodf(agoraUlt / 1100.0f, 1), 0.25f, 0.05f, 0.05f, 0.06f, a);
    }
    PL_ITEM(plFolhaItem(0, 2), bx + 390, y + 90) {
    textoTok(TXT_PAPEL_BODY_L, i18n("Aponte a câmera ou digite"), bx + 230, y + 49, NV_C_GLASS_FG_88, a, bw - 230);
    textoTok(TXT_PAPEL_HERO, b, bx + 230, y + 79, NV_C_GLASS_FG, a, bw - 230);
    if (modo == 1) {
      GfxRect g = { bx + 230, y + 146, plFinoW(i18n("Gerar outro"), "aj_refresh-cw") + 8, 44 };
      plFino(g, "aj_refresh-cw", i18n("Gerar outro"), plConvBt.x[0], &plConvBt, 0, 1, a);
      if (ativa) pontAlvo(g, pontFocarConvite, pontAtivarConvite, -2, 0);
    }
    }
    }
    y += 218 - 88 * ck;
  }
  PL_ITEM(plFolhaItem(0, 4), bx + bw * 0.5f, y) plFio(bx, y, bw, a);
  y += 17;
  if (!f10.nAmigos) textoTok(TXT_PAPEL_BODY, i18n("Nenhum amigo na lista ainda."), bx, y + 50, NV_C_GLASS_FG_66, a, bw);
  { GfxRecorteAnt lista = gfx_recorte_dentro(bx - 16, y - 16, bw + 32, 196);
    int nf = f10.nAmigos < 8 ? f10.nAmigos : 8;
    float ini = nf * PL_AMIGO_W < bw ? (bw - nf * PL_AMIGO_W) * 0.5f : 0;
    for (i = 0; i < nf; i++) {
      float cx = bx + ini + PL_AMIGO_W * (i + 0.5f) - convScroll, f = anim_clamp(plConvMov.x[i], 0, 1);
      int dentro = 0, j;
      MovPose p = movfoco_pose_faixa(&plConvMov, i, MOVF_FOCO_ROSTO, 0, nf - 1);
      GfxTransforma ant;
      const char *st;
      PlSinal v;
      for (j = 0; m && j < m->sala.n; j++) dentro |= !strcmp(m->sala.m[j].id, f10.amigos[i].id);
      v = plSinal(f10.amigos[i].id, f10.amigos[i].marcado, dentro);
      { MovPose q = plSinalPose(v); p.s *= q.s; p.dx += q.dx; }
      if (cx < bx - 90 || cx > bx + bw + 90) continue;
      PL_ITEM(plFolhaItem(0, 5 + i), cx, y + 70) {
      p.dy = -5 * f;
      ant = movfoco_ini((GfxRect){ cx - 48, y, 96, 96 }, p);
      plFocoRosto((GfxRect){ cx - 48, y, 96, 96 }, f10.amigos[i].av, f, a);
      plRosto((GfxRect){ cx - 48, y, 96, 96 }, f10.amigos[i].id, f10.amigos[i].nome, f10.amigos[i].av, a * (0.72f + 0.28f * f));
      plSinalIcone(v, cx + 33, y + 81, 26, a);
      movfoco_fim(ant);
      cx += p.dx;      // o nome anda com o rosto
      { float lw_ = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, f10.amigos[i].nome, 243, 242, 239, 255, PL_AMIGO_W - 28).w;
        plPlaca(f10.amigos[i].nome, cx - lw_ * 0.5f, y + 105 + 7 * f, PL_AMIGO_W, f, a); }
      st = v.texto ? (v.estado == PL_ERRO ? i18n("Tentar de novo") : v.texto) : f > 0.5f ? i18n("Convidar") : f10.amigos[i].online ? i18n("Online agora") : i18n("Offline");
      plRolo(&plConvEst[i], st, PL_ESTADO, cx, y + 144 + 5 * f, 0.5f, NV_C_GLASS_FG_88, a, PL_AMIGO_W - 8);
      }
      if (ativa) pontAlvo((GfxRect){ cx - PL_AMIGO_W * 0.5f, y, PL_AMIGO_W, 160 }, pontFocarConvite, pontAtivarConvite, i, 0);
    }
    gfx_recorte_voltar(lista); }
  y += 191;
  { // embaixo: buscar entre todos e a outra forma de convidar, lado a lado
    int b1 = convItemValido(-3, modo), b2 = convItemValido(-1, modo);
    char tb[96], t[140]; const char *ic = modo == 2 ? "aj_qr-code" : "aj_smartphone"; GfxRect g;
    float wb, wt = 0;
    snprintf(tb, sizeof tb, "%s · %d", i18n("Buscar amigo"), f10.nAmigos);
    wb = b1 ? plFinoW(tb, "aj_search") + 8 : 0;
    if (modo == 2) snprintf(t, sizeof t, "%s", i18n("Usar QR code"));
    else snprintf(t, sizeof t, i18n("Enviar para o celular de %s"), nomeCelularAtual() ? nomeCelularAtual() : "");
    if (b2) wt = fminf(plFinoW(t, ic) + 8, bw - wb - 8);
    if (b1) {
      GfxRect s = { bx + (bw - wb - (b2 ? wt + 8 : 0)) * 0.5f, y, wb, 40 };
      PL_ITEM(plFolhaItem(0, 7), s.x + s.w * 0.5f, s.y + 20) {
        GfxTransforma ant = movfoco_ini(s, movfoco_pose_faixa(&plConvBt, 1, MOVF_BOTAO, 1, 2));
        plFino(s, "aj_search", tb, plConvBt.x[1], &plConvBt, 1, 0, a);
        movfoco_fim(ant); }
      if (ativa) pontAlvo(s, pontFocarConvite, pontAtivarConvite, -3, 0);
    }
    if (b2) {
    g.w = wt; g.h = 40; g.x = bx + (bw - wb - wt - (b1 ? 8 : 0)) * 0.5f + (b1 ? wb + 8 : 0); g.y = y;
    PL_ITEM(plFolhaItem(0, 7), g.x + g.w * 0.5f, g.y + 20) {
      GfxTransforma ant = movfoco_ini(g, movfoco_pose_faixa(&plConvBt, 2, MOVF_BOTAO, 1, 2));
      plFino(g, ic, t, plConvBt.x[2], &plConvBt, 2, 0, a);
      movfoco_fim(ant); }
    if (ativa) pontAlvo(g, pontFocarConvite, pontAtivarConvite, -1, 0);
    }
  }
  }
  gfx_recorte_voltar(cl);
}
// As setas na folha nova: amigos andam de lado; em cima e embaixo, os botoes.
static int plConviteTecla(SDL_Keycode k, int modo) {
  const JsMotor *m = juntos_motor();
  int d = (k == SDLK_RIGHT) - (k == SDLK_LEFT);
  if (d) {
    if (focoConv == -3 && d > 0 && convItemValido(-1, modo)) { focoConv = -1; return 1; }
    if (focoConv == -1 && d < 0 && convItemValido(-3, modo)) { focoConv = -3; return 1; }
    if (focoConv < 0) return 1;
    if (focoConv + d >= 0 && convItemValido(focoConv + d, modo)) focoConv += d; else movfoco_borda(&plConvMov, d);
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (focoConv == -2 && f10.nAmigos) focoConv = convPrimeiroFoco(0, m) >= 0 ? convPrimeiroFoco(0, m) : 0;
    else if (focoConv >= 0 && convItemValido(-3, modo)) focoConv = -3;
    else if (focoConv >= 0 && convItemValido(-1, modo)) focoConv = -1;
    return 1;
  }
  if (k == SDLK_UP) {
    if ((focoConv == -1 || focoConv == -3) && f10.nAmigos) focoConv = convPrimeiroFoco(0, m) >= 0 ? convPrimeiroFoco(0, m) : 0;
    else if (convItemValido(-2, modo)) focoConv = -2;
    return 1;
  }
  return 0;
}

// --- o resumo --------------------------------------------------------------------------------------------
static void plFocarResumo(int a, int b) {
  (void)b;
  if (f10.camada == F10_CAM_RESUMO) foco = a;
}
static void plPontResumo(int a, int b) {
  (void)b;
  if (f10.camada != F10_CAM_RESUMO) return;
  if (!plRes.proximo || a == 2) { f10.camada = F10_CAM_NADA; return; }
  if (plRes.perfil != perfis_identidade_geracao() || juntos_ativo()) return;
  int idx = cat_indice_por_imdb_tipo(plRes.imdb, "series");
  if (idx < 0) { f10.camada = F10_CAM_NADA; return; }
  char amigos[5][JSP_ID];
  int n = 0;
  for (int i = 0; i < plRes.n; i++) if (strcmp(plRes.id[i], plRes.eu))
    snprintf(amigos[n++], JSP_ID, "%s", plRes.id[i]);
  /* A folha permite revisar os convidados antes de criar a nova sala. */
  juntosui_abrir_folha_amigos(idx, plRes.temporada, a == 0 ? plRes.proximo : plRes.episodio, amigos, n);
}
// A ordem de chegada pode diferir do tempo de video depois de um recuo.
// Em cada faixa, distribui as marcas proximas sem mudar seus tempos reais.
static void plDistribuirMarcas(int quem, float dur, float larg, float *x, float *tam) {
  int ordem[PL_MARCAS], n = 0;
  for (int i = 0; i < plRes.marcas; i++) if (plMarca[i].quem == quem) {
    int j = n++;
    while (j && plMarca[ordem[j - 1]].pos > plMarca[i].pos) {
      ordem[j] = ordem[j - 1]; j--;
    }
    ordem[j] = i;
  }
  if (!n) return;
  float passo = fminf(44, larg / n);
  for (int j = 0; j < n; j++) {
    int i = ordem[j];
    float alvo = larg * anim_clamp((plMarca[i].pos - plRes.ini) / dur, 0, 1);
    float min = j ? x[ordem[j - 1]] + passo : 0;
    x[i] = anim_clamp(alvo, min, larg - (n - 1 - j) * passo);
    tam[i] = passo * (38.0f / 44.0f);
  }
}
static void plDesenharResumo(void) {
  GfxRect tela = telaReal();
  // Titulo preso ao topo, botoes ao pe, e a regua de margem a margem.
  const float px = 120 * (1 + f10.margem) - f10.sobraX, yt = 116 * f10.margem - f10.sobraY, yb = f10.sobraY - 135 * f10.margem;
  float t, x0 = px + 320, larg = 1360 + 2 * f10.sobraX - 240 * f10.margem, q, ag, a = anim_suave(tempoEntrada / .25f), dur = fmaxf(1, plRes.fim - plRes.ini), y;
  char b[320], ep[240];
  int i;
  GLuint tex;
  if (!plRes.valido || a <= 0.004f) return;
  if (!plRes.abriu) plRes.abriu = agoraUlt ? agoraUlt : 1;
  t = plSeg(plRes.abriu);
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
  corTok(tela, 0, NV_C_BG_NEUTRAL, a);
  if (plRes.arte[0] && (tex = tex_obter_hero(plRes.arte)) != 0) {
    gfx_arte_cover(tela, tex, tex_aspecto(plRes.arte), 0, 0, 0.065f * a);
  }
  PL_ITEM(plForma(t - 0.05f, 13, 1), px + 280, 146 + yt) textoTok(TXT_PAPEL_HERO, i18n("Vocês viram juntos"), px, 116 + yt, NV_C_GLASS_FG, a, 1500);
  plEpisodio(plRes.ep, plRes.titulo, ep, sizeof ep);
  { char r[80], t0[16], t1[16];
    if (plRes.marcas == 1) snprintf(r, sizeof r, "%s", i18n("1 reação")); else snprintf(r, sizeof r, i18n("%d reações"), plRes.marcas);
    plTempo(t0, sizeof t0, plRes.ini); plTempo(t1, sizeof t1, plRes.fim);
    snprintf(b, sizeof b, "%s · %s · %s – %s", ep, r, t0, t1); }
  PL_ITEM(plForma(t - 0.10f, 13, 1), px + 280, 204 + yt) textoTok(TXT_PAPEL_BODY_L, b, px, 192 + yt, NV_C_GLASS_FG_88, a, 1600);
  plPilulaHora(a);
  // A luz percorre o episodio e acende cada reacao na passagem.
  q = ajustes_animacoes_reduzidas_usuario() ? 1 : anim_clamp((t - 0.5f) / 2.9f, 0, 1);
  ag = 0.6f * anim_suave(q) + 0.4f * q;
  { float passo = plRes.n > 3 ? 90 : 110, topo = 570 - (plRes.n - 1) * passo * 0.5f, hx = -1; char ht[16] = "";
    for (i = 0; i < plRes.n; i++) {
      float e = plForma(t - 0.16f - i * 0.045f, 13, 1);
      int nr = 0, z;
      static PlRolo rN[5];
      char c[64];
      y = topo + i * passo;
      for (z = 0; z < plRes.marcas; z++) nr += plMarca[z].quem == i && (plMarca[z].pos - plRes.ini) / dur <= ag;
      if (nr == 1) snprintf(c, sizeof c, "%s", i18n("1 reação")); else snprintf(c, sizeof c, i18n("%d reações"), nr);
      PL_ITEM(e, px + 120, y) {
        plRosto((GfxRect){ px, y - 38, 72, 72 }, plRes.id[i], plRes.nome[i], plRes.av[i], a);
        textoTok(TXT_PAPEL_BODY_L_STRONG, plRes.nome[i], px + 88, y - 29, NV_C_GLASS_FG, a, 210);
        plRolo(&rN[i], c, PL_ESTADO, px + 88, y + 1, 0, NV_C_GLASS_FG_88, a, 210);
      }
      gfx_cor((GfxRect){ x0, y, larg * e, 2 }, 0, 1, 1, 1, 0.11f * a);
      gfx_cor((GfxRect){ x0, y, larg * ag, 2 }, 0, 1, 1, 1, 0.10f * a);
    }
    // O instante em que mais gente reagiu junta ganha uma faixa de luz.
    { int z, w, melhor = -1, mq = 1; float px = 0;
      for (z = 0; z < plRes.marcas; z++) { unsigned g = 0; int c = 0;
        for (w = 0; w < plRes.marcas; w++) if (fabsf(plMarca[w].pos - plMarca[z].pos) <= 12) g |= 1u << plMarca[w].quem;
        for (w = 0; w < 5; w++) c += g >> w & 1;
        if (c > mq) { mq = c; melhor = z; px = plMarca[z].pos; } }
      if (melhor >= 0 && q >= 1) { float f = plForma(t - 3.4f, 10, 0.9f), h = (plRes.n - 1) * passo + 120; float fx;
        fx = x0 + anim_clamp((px - plRes.ini) / dur, 0, 1) * larg; hx = fx; plTempo(ht, sizeof ht, px);
        gfx_cor((GfxRect){ fx - 34, topo - 80 + (h + 30) * (1 - f), 68, (h + 30) * f }, 34 / fmaxf(68, (h + 30) * f), GFX_TOK_RGB(NV_C_SENSE_GELO), 0.20f * a);
        // A cena do titulo, sobre o instante.
        if (plRes.arte[0] && (tex = tex_obter_hero(plRes.arte)) != 0 && topo > 420) {
          float v = plForma(t - 3.6f, 13, 0.85f), cx_ = fminf(fmaxf(fx, x0 + 168), x0 + larg - 168);
          GfxRect c = { cx_ - 168, topo - 272, 336, 189 };
          PL_ITEM(v, cx_, topo - 83) { gfx_sombra_caixa(c, 18, 0, 16, 40, f10s_pack_rgba(0, 0, 0, (int)(140 * a)));
            gfx_arte_cover(c, tex, tex_aspecto(plRes.arte), 18, 0, a);
            gfx_anel(c, 18.0f / 189, 1.5f, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_32) * a); } } } }
    float marcaX[PL_MARCAS], marcaTam[PL_MARCAS];
    for (i = 0; i < plRes.n; i++) plDistribuirMarcas(i, dur, larg, marcaX, marcaTam);
    for (i = 0; i < plRes.marcas; i++) {
      float p = anim_clamp((plMarca[i].pos - plRes.ini) / dur, 0, 1), k, desde;
      if (ag < p) continue;
      // Quando a luz passou por ele: inverso aproximado de `ag` (monotona).
      { float lo = 0, hi = 1; int z; for (z = 0; z < 12; z++) { float md = (lo + hi) * 0.5f; if (0.6f * anim_suave(md) + 0.4f * md < p) lo = md; else hi = md; }
        desde = t - 0.5f - lo * 2.9f; }
      k = plForma(desde, 17, 0.5f);
      plEmoji(plMarca[i].k, x0 + marcaX[i], topo + plMarca[i].quem * passo + 1, marcaTam[i] * anim_clamp(k, 0, 1), desde, a);
    }
    if (q > 0 && q < 1) {
      float g = anim_clamp(q * 8, 0, 1) * anim_clamp((1 - q) * 8, 0, 1) * a;
      GfxRect l = { x0 + ag * larg - 1, topo - 70, 2, (plRes.n - 1) * passo + 140 };
      gfx_sombra_caixa(l, 1, 0, 0, 34, f10s_pack_rgba(156, 211, 227, (int)(200 * g)));
      gfx_cor(l, 0, 1, 1, 1, g);
    }
    y = topo + (plRes.n - 1) * passo + 104;
    for (i = 0; i < 3; i++) {
      plTempo(b, sizeof b, plRes.ini + dur * i * 0.5f);
      if (hx > 0 && fabsf(x0 + larg * i * 0.5f - hx) < 90) continue;
      linhaCentro(TXT_PAPEL_CAPTION, b, x0 + larg * i * 0.5f, y, NV_C_GLASS_FG_66, a, 160);
    }
    if (hx > 0) linhaCentro(TXT_PAPEL_BODY_L_STRONG, ht, hx, y - 4, NV_C_GLASS_FG, a, 160); }
  { static PlRolo rotulo;
    char rot[160], epProx[48];
    int n = plRes.proximo ? 3 : 1;
    if (plRes.proximo) {
      snprintf(epProx, sizeof epProx, i18n("T%d:E%d"), plRes.temporada, plRes.proximo);
      snprintf(rot, sizeof rot, i18n("%s juntos"), epProx);
    } else snprintf(rot, sizeof rot, "%s", i18n("Fechar"));
    GfxRect r = {px + 6, 881 + yb, fmaxf(330, 100 + txt_largura(TXT_PAPEL_LABEL, rot)), 64};
    plItemN = 0;
    for (int j = 0; j < n; j++) {
      const char *ic = j == 2 ? "aj_power" : j == 1 ? "aj_rotate-ccw" : plRes.proximo ? "aj_play" : "aj_check";
      pontAlvo(r, plFocarResumo, plPontResumo, j, 0);
      GfxTransforma ant = movfoco_ini(r, movfoco_pose_faixa(&plFolhaMov, j, j ? MOVF_CIRCULO : MOVF_BOTAO, 0, n - 1));
      PL_ITEM(plForma(t - 0.3f, 13, 1), r.x + r.w * 0.5f, r.y + 32)
        plBotao(r, ic, &rotulo, j ? NULL : rot, plFolhaMov.x[j], &plFolhaMov, j, 0, a);
      movfoco_fim(ant);
      r.x += r.w + 16; r.w = 64;
    }
    if (foco == 1 || foco == 2) textoTok(TXT_PAPEL_BODY_L_STRONG, i18n(foco == 1 ? "Assistir de novo" : "Fechar"), r.x, 896 + yb, NV_C_GLASS_FG, a, 520);
  }
}

// A ILHA NA SALA DE ESPERA: UMA CASCA SO, como em "Ilha · folha" (Movimento
// Nuvio). Ela cresce em volta da hora (16 · 0,84 / 0,86), o conteudo chega em
// cascata e, ao fechar, sai junto antes de a forma encolher.
static void plPontBarra(int a, int b) { (void)a; if (f10.camada == F10_CAM_SALA && !plEscrevendo) plBarra = b; }
static void plPontBarraOk(int a, int b) { (void)a; if (f10.camada == F10_CAM_SALA) { plBarra = b; plBarraApertar(); } }
static void plPontEscrita(int a, int b) { (void)a; if (plEscrevendo) plEscFoco = b; }
static void plPontEscritaOk(int a, int b) { (void)a; if (plEscrevendo) { plEscFoco = b; plEscritaApertar(); } }
static int plEscItens(void) { return 4 + (plPodeDigitar() ? 1 : 0); }
// 0 = pilula, 1 = regua, 2 = escrever, 3 = aviso do celular
static int plIlhaModo(void) {
  if (plEscrevendo) return 2;
  if (plBarra >= 0) return 1;
  return plCelAvisoEm && plSeg(plCelAvisoEm) < 4.5f ? 3 : 0;
}
static int plIlhaViva(void) { return plIlhaModo() || plIlhaW > ilhaCompactaW() + 6 || plIlhaH > 67; }
static void plIlhaEspera(float a) {
  static float V, VH;
  static Uint32 ant, em[4];
  static int antes;
  const float dt = ant ? fminf((Uint32)(agoraUlt - ant) / 1000.0f, .05f) : 0;
  const int modo = plIlhaModo();
  const float rw = plReguaW() - (plPodeDigitar() ? 0 : 65);
  float W = modo == 1 ? 16 + rw + 24 + 150 : modo >= 2 ? 640 : ilhaCompactaW();
  float H = modo == 2 ? 164 + plEscItens() * 52.0f : modo == 3 ? 208 : 64;
  float x;
  if (!ant || agoraUlt - ant > 500) { plIlhaW = ilhaCompactaW(); plIlhaH = 64; V = VH = 0; antes = 0; }
  ant = agoraUlt;
  if (modo != antes) { if (modo) em[modo] = agoraUlt ? agoraUlt : 1; antes = modo; }
  plIlhaW = mov_mola(&V, plIlhaW, W, dt, 16, 0.84f);
  plIlhaH = mov_mola(&VH, plIlhaH, H, dt, 16, 0.86f);
  x = 1872 - plIlhaW;
  plVidro((GfxRect){ x, 31, plIlhaW, plIlhaH }, a);
  { GfxRecorteAnt r = gfx_recorte_dentro(x, 31, plIlhaW, plIlhaH);
    if (modo == 1) {
      PL_ITEM(plForma(plSeg(em[1]) - 0.06f, 15, 1), x + 16 + rw * 0.5f, 63) plReguaLinha((GfxRect){ x + 16, 41, rw, 44 }, a, NULL);
    } else if (modo == 2) {
      const float px = 1872 - 640;
      GfxRect c = { px + 16, 107, 608, 56 };
      PL_ITEM(plForma(plSeg(em[2]) - 0.05f, 15, 1), px + 120, 63) textoTok(TXT_PAPEL_TITLE, i18n("Escrever"), px + 32, 46, NV_C_GLASS_FG, a, 300);
      PL_ITEM(plForma(plSeg(em[2]) - 0.09f, 15, 1), px + 320, 135) {
        gfx_cor(c, 0.5f, 1, 1, 1, 0.09f * a);
        gfx_anel(c, 0.5f, 1.5f, 1, 1, 1, 0.20f * a);
        plCampo((GfxRect){ c.x + 20, c.y + 6, c.w - 40, 44 }, a, NULL); }
      for (int i = 0; i < plEscItens(); i++) {
        GfxRect s = { px + 16, 177 + i * 52.0f, 608, 44 };
        PL_ITEM(plForma(plSeg(em[2]) - 0.12f - i * 0.034f, 15, 1), px + 320, s.y + 22) {
          GfxTransforma ant_ = movfoco_ini(s, movfoco_pose_faixa(&plEscMov, i, 1.0f, 0, plEscItens() - 1));
          plFino(s, i == 4 ? "aj_pencil" : NULL, i == 4 ? i18n("Teclado da TV") : frase(PL_FRASES[i]), plEscMov.x[i], &plEscMov, i, 0, a);
          movfoco_fim(ant_); }
        pontAlvo(s, plPontEscrita, plPontEscritaOk, 0, i);
      }
    } else if (modo == 3) {      // ZTAGF: o celular desenhado, o que aconteceu e o que fazer
      const float px = 1872 - 640;
      char b[96];
      PL_ITEM(plForma(plSeg(em[3]) - 0.07f, 15, 1), px + 75, 162) plCelular(px + 44, 107, a, 1);
      PL_ITEM(plForma(plSeg(em[3]) - 0.11f, 15, 1), px + 350, 148) textoTok(TXT_PAPEL_SECTION, i18n("Celular conectado"), px + 136, 134, NV_C_GLASS_FG, a, 470);
      snprintf(b, sizeof b, "%s  %.3s-%s", i18n("Código da sala"), juntos_codigo(), strlen(juntos_codigo()) > 3 ? juntos_codigo() + 3 : "");
      PL_ITEM(plForma(plSeg(em[3]) - 0.14f, 15, 1), px + 350, 178) textoTok(PL_ESTADO, b, px + 136, 170, NV_C_GLASS_FG_88, a, 470);
    }
    gfx_recorte_voltar(r); }
  juntosui_desenhar_relogio(1850.0f, 43.0f, a);
  if (modo == 1) for (int i = 0; i < plReacN() + (plPodeDigitar() ? 1 : 0); i++) pontAlvo((GfxRect){ x + 16 + i * 46, 39, 46, 48 }, plPontBarra, plPontBarraOk, 0, i);
}

#include "juntosfolha.inc"

// --- passo e pedidos por quadro ---------------------------------------------------------------------------
static void plPasso(float dt) {
  int folha = f10.camada == F10_CAM_ESCREVER || f10.camada == F10_CAM_VOLTAR || f10.camada == F10_CAM_PAINEL || f10.camada == F10_CAM_RESUMO;
  static int abertas[2];
  int i_, quer[2] = { f10.camada == F10_CAM_SALA && f10.mostrarConvite, f10.camada == F10_CAM_AJUSTES };
  plDt = dt;
  fsPasso(dt);
  for (i_ = 0; i_ < 2; i_++) if (quer[i_] != abertas[i_]) {
    abertas[i_] = quer[i_];
    if (quer[i_]) { plFolhaEm[i_] = agoraUlt ? agoraUlt : 1; plFolhaFim[i_] = 0; }
    else plFolhaFim[i_] = agoraUlt ? agoraUlt : 1;
  }
  plRec = mov_mola_assenta(&plRecV, plRec, quer[0] || quer[1] || stream_folha_aberta() || f10.camada == F10_CAM_SAIR_ENTRAR || f10.camada == F10_CAM_SAIR, dt, 13, 1);
  movfoco_passo(&plConvBt, quer[0] && !plLista && focoConv < 0 ? (focoConv == -2 ? 0 : focoConv == -3 ? 1 : 2) : -1, okLobby, dt);
  if (!quer[0] && plLista) plListaFechar();
  plCelPasso(dt);
  plListaPasso(dt);
  plVeuFolha = mov_mola_assenta(&plVeuFolhaV, plVeuFolha, f10.camada == F10_CAM_PAINEL || f10.camada == F10_CAM_VOLTAR, dt, 12, 1);
  if (plRemoverEm && plSeg(plRemoverEm) > 4) plRemoverEm = 0;
  plResumoPasso();
  plTecladoPasso(dt);
#if defined(NV_DESKTOP_UI) || defined(__APPLE__)
  { static int lig; int q = (f10.camada == F10_CAM_ESCREVER && plPodeDigitar()) || plListaNaTela() || (plEscrevendo && plNaEspera() && plPodeDigitar());
    if (q != lig) { lig = q; if (q) SDL_StartTextInput(); else if (!teclado_aberto()) SDL_StopTextInput(); } }
#endif
  // Com texto no campo, OK envia o rascunho e nao a sugestao abaixo.
  int editando = f10.camada == F10_CAM_ESCREVER && plRascunho[0];
  movfoco_passo(&plFolhaMov, folha && !editando ? foco : -1, okLobby, dt);
  movfoco_passo(&plConvMov, f10.camada == F10_CAM_SALA && f10.mostrarConvite && focoConv >= 0 ? focoConv : -1, okLobby, dt);
  { static float v; int q = (f10.camada == F10_CAM_REACOES && foco == plReacN()) || plBarra == plReacN();
    plLapis = mov_mola_assenta(&v, plLapis, q ? 1 : 0, dt, 18, 0.9f); }
  plFolhaW[0] = mov_mola_assenta(&plFolhaV[0], plFolhaW[0], f10.camada == F10_CAM_SALA && f10.mostrarConvite, dt, f10.mostrarConvite ? 16 : 24, f10.mostrarConvite ? 0.85f : 1);
  plFolhaW[1] = mov_mola_assenta(&plFolhaV[1], plFolhaW[1], f10.camada == F10_CAM_AJUSTES, dt, f10.camada == F10_CAM_AJUSTES ? 16 : 24, f10.camada == F10_CAM_AJUSTES ? 0.85f : 1);
  if (f10.camada == F10_CAM_VOLTAR && plSeg(plVoltarDesde) > 12) f10.camada = F10_CAM_NADA;
  if (f10.camada == F10_CAM_RESUMO && (!plRes.valido || plRes.perfil != perfis_identidade_geracao()))
    f10.camada = F10_CAM_NADA;
  if (f10.camada != F10_CAM_RESUMO && f10.camadaVisual != F10_CAM_RESUMO && plRes.valido) memset(&plRes, 0, sizeof plRes);
  if (f10.camada == F10_CAM_ESCREVER) plEscreverMontar();
  else if (f10.camada == F10_CAM_PAINEL) plPainelMontar();
  if (folha && f10.camada != F10_CAM_RESUMO && foco >= plItemN) foco = plItemN ? plItemN - 1 : 0;
}
static void plCorpo(F10Camada c, float a) {
  if (c == F10_CAM_ESCREVER) { plEscreverMontar(); plItensDesenhar(1, F10_CAM_ESCREVER, a); }
  else if (c == F10_CAM_VOLTAR) plDesenharVoltar(a);
  else if (c == F10_CAM_PAINEL) plDesenharPainelIlha(a);
}
static void plTurma(GfxRect r, float a, void *u) { const JsMotor *m = juntos_motor(); (void)u; if (m) plPilha(m, r.x, r.y + r.h * 0.5f, 38, -1, a); }
// 1 = pediu a Ilha do player.

static int plUsaIlha(void) {
  if (!f10.plateia || !noPlayer() || f10.lobbyAberto || f10.conviteSobrePlayer || f10.escolhendoFilme ||
      f10p_eh_infantil(juntos_motor()) || central_aberta() || travaAbertaSegura()) return 0;
  return f10.camada == F10_CAM_REACOES || f10.camada == F10_CAM_ESCREVER ||
         f10.camada == F10_CAM_VOLTAR || (f10.camada == F10_CAM_PAINEL && !f10.painelModoQueda);
}

static void plEncerrar(void) {
  plResumoAbrir();
  plLimpar();
  plListaFechar();
  if (plTecladoMeu) teclado_fechar_imediato();
  plTecladoMeu = okLobby = 0;
  plRascunho[0] = 0;
  tempoEntrada = convScroll = 0;
  memset(plLugarId, 0, sizeof plLugarId);
  memset(plHist, 0, sizeof plHist);
}

int juntosui_digitando(void) {
  return f10.plateia && !plTecladoMeu && (plListaNaTela() ||
         (f10.camada == F10_CAM_ESCREVER && noPlayer() && plPodeDigitar()) || (plEscrevendo && plNaEspera() && plPodeDigitar()));
}

static void plBarraApertar(void) {
  const JsMotor *m = juntos_motor();
  if (plBarra < plReacN()) { if (m && jsm_reacao((JsMotor *)m, plReac(plBarra)) <= 0) juntosui_erro("rede"); }
  else plAbrirTeclado();
}
static void plEscritaApertar(void) {
  const JsMotor *m = juntos_motor();
  if (plEscFoco < 4) {
    if (m && jsm_frase((JsMotor *)m, PL_FRASES[plEscFoco]) <= 0) juntosui_erro("rede");
    plEscrevendo = 0;
  } else { plEscrevendo = 0; plAbrirTeclado(); }
}
static int plEntrada(const SDL_Event *e) {
  if (plTecladoMeu && teclado_aberto()) { teclado_evento(e); return 1; }
  if (e->type == SDL_TEXTINPUT) {
    if (plListaNaTela()) { plListaTecla(e, 0); return 1; }
    return (f10.camada == F10_CAM_ESCREVER || (plEscrevendo && plNaEspera())) && plEscreverTecla(e, 0);
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  int ok = ehOk(k), voltar = nv_tecla_voltar(e);
  int seta = k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN;
  if (ok) okLobby = e->type == SDL_KEYDOWN && f10.camada != F10_CAM_NADA;
  if (f10.camada == F10_CAM_RESUMO) {
    if (e->type != SDL_KEYDOWN || e->key.repeat) return 1;
    if (voltar) f10.camada = F10_CAM_NADA;
    else if (ok) plPontResumo(foco, 0);
    else if (k == SDLK_RIGHT && plRes.proximo && foco < 2) foco++;
    else if (k == SDLK_LEFT && foco > 0) foco--;
    return 1;
  }
  if (plNaEspera() && !stream_folha_aberta()) {      // ↑ abre a Ilha; ↓ ou Voltar volta aos botoes
    const int n = plReacN() + (plPodeDigitar() ? 1 : 0);
    const JsMotor *sm = juntos_motor();
    if (plEscrevendo) {
      if (e->type != SDL_KEYDOWN) return 1;
      if (plRascunho[0]) {
        if (k == SDLK_ESCAPE) plRascunho[0] = 0;
        else plEscreverTecla(e, k);
      } else if (voltar) plEscrevendo = 0;
      else if (k == SDLK_DOWN && plEscFoco + 1 < plEscItens()) plEscFoco++;
      else if (k == SDLK_UP) { if (plEscFoco > 0) plEscFoco--; else plEscrevendo = 0; }
      else if (ok && !e->key.repeat) plEscritaApertar();
      return 1;
    }
    // O botao da Ilha (S no Mac, azul e CH+ na TV) abre e fecha aqui tambem.
    if (k == SDLK_s || k == SDLK_PAGEUP || (int)e->key.keysym.scancode == NV_SCANCODE_BLUE || (int)e->key.keysym.scancode == NV_SCANCODE_CH_UP) {
      if (e->type == SDL_KEYDOWN && !e->key.repeat) plBarra = plBarra < 0 ? 0 : -1;
      return 1;
    }
    (void)sm;
    if (plBarra < 0) {
      if (k == SDLK_UP) { if (e->type == SDL_KEYDOWN) plBarra = 0; return 1; }
    } else {
      if (e->type != SDL_KEYDOWN) return 1;
      if (voltar || k == SDLK_DOWN) plBarra = -1;
      else if (k == SDLK_LEFT && plBarra > 0) plBarra--;
      else if (k == SDLK_RIGHT && plBarra + 1 < n) plBarra++;
      else if (ok && !e->key.repeat) plBarraApertar();
      return 1;
    }
  }
  if (f10.camada == F10_CAM_SALA && f10.mostrarConvite) {
    if (f10.cinemaAtivo || f10.countdown.active) return 0;
    if (e->type == SDL_KEYUP || (e->key.repeat && !seta && k != SDLK_BACKSPACE)) return 1;
    if (plLista) { plListaTecla(e, k); return 1; }
    if (voltar) return 0;
    if (ok) pontAtivarConvite(focoConv, 0);
    else if (seta) plConviteTecla(k, convModoAtual());
    return 1;
  }
  if (fsAberta()) return fsTecla(e, k, voltar, ok);
  if (!plUsaIlha()) return 0;
  if (e->type == SDL_KEYUP || (e->key.repeat && !seta && k != SDLK_BACKSPACE)) return 1;
  if (f10.camada == F10_CAM_ESCREVER && plEscreverTecla(e, k)) return 1;
  if (voltar || (f10.camada == F10_CAM_PAINEL && (f10p_eh_ch_up(e) || f10p_eh_ch_down(e)))) {
    f10.camada = F10_CAM_NADA;
  } else if (f10.camada == F10_CAM_REACOES) {
    if (ok) plReguaApertar(foco);
    else if (k == SDLK_LEFT && foco > 0) foco--;
    else if (k == SDLK_RIGHT && foco < plReacN()) foco++;
    else if (k == SDLK_DOWN) f10_player_abrir_painel(&f10, f10AgoraMs(), 0);
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) movfoco_borda(&reacMov, k == SDLK_LEFT ? -1 : 1);
  } else if (ok) plItemApertar(foco);
  else if (seta) plItemAndar(k);
  return 1;
}

static void plAtualizar(float dt, int emCinema) {
  static F10Camada anterior;
  static int convite;
  static float vel;
  int aberta = f10.camada == F10_CAM_SALA && f10.mostrarConvite;
  if ((emCinema || anterior == F10_CAM_CONTAGEM) && !f10.countdown.active && !f10.lobbyAberto &&
      !f10.cinemaAtivo && noPlayer()) plCueDesde = agoraUlt ? agoraUlt : 1;
  if (anterior != f10.camada) {
    tempoEntrada = 0;
    if (f10.camada == F10_CAM_PAINEL && plUsaIlha()) plPainelAbrir();
    if (f10.camada == F10_CAM_REACOES) foco = 0;
    if (f10.camada != F10_CAM_ESCREVER) plRascunho[0] = 0;
    anterior = f10.camada;
  }
  if (aberta && !convite) { focoConv = convPrimeiroFoco(convModoAtual(), juntos_motor()); convScroll = vel = 0; }
  convite = aberta;
  if (aberta && !plLista) {
    if (!convItemValido(focoConv, convModoAtual())) focoConv = convPrimeiroFoco(convModoAtual(), juntos_motor());
    // A lista pode encolher enquanto a busca ou o QR esta aberto. Nunca
    // mantenha uma janela de tres avatares alem do ultimo contato.
    int nf = f10.nAmigos < 8 ? f10.nAmigos : 8;
    float limite = nf > 3 ? (nf - 3) * PL_AMIGO_W : 0;
    if (convScroll > limite) { convScroll = limite; vel = 0; }
    if (focoConv >= 0) {
      float alvo = anim_clamp(convScroll, (focoConv - 2) * PL_AMIGO_W, focoConv * PL_AMIGO_W);
      convScroll = anim_clamp(mov_mola_assenta(&vel, convScroll, alvo, dt, 18, 1), 0, limite);
    }
  }
  if (f10.camada == F10_CAM_SALA && !aberta && !f10.cinemaAtivo && juntos_motor()) {
    F10FocusItem itens[F10S_MAX_ITEMS];
    int32_t pref;
    int n = f10s_sala_build_items(&f10, juntos_motor(), itens, NULL, NULL, &pref);
    foco = f10_focus_resolve(itens, n, &f10.focoSala, pref);
  }
  if (!f10p_eh_infantil(juntos_motor())) {
    if (f10.camada != F10_CAM_REACOES) f10_surf_reset(&f10.surfRegua);
    if (f10.camada != F10_CAM_PAINEL && !f10.painelModoQueda) f10_surf_reset(&f10.surfPainel);
  }
  tempoEntrada += dt;
  movfoco_passo(&lobbyMov, f10.camada == F10_CAM_SALA && !aberta && plBarra < 0 ? foco : -1, okLobby, dt);
  if (f10.camada != F10_CAM_SALA) { plBarra = -1; plEscrevendo = 0; }
  { static int tinha; const int tem = plCelEu(juntos_motor());
    if (tem && !tinha) plCelAvisoEm = agoraUlt ? agoraUlt : 1;
    tinha = tem; }
  movfoco_passo(&plEscMov, plEscrevendo && !plRascunho[0] ? plEscFoco : -1, okLobby, dt);
  movfoco_passo(&reacMov, f10.camada == F10_CAM_REACOES ? foco : aberta ? -1 : plBarra, okLobby, dt);
  plPasso(dt);
}

static int plPedir(void) {
  static char tit[160];
  PlrIlhaPedido p = { 0 };
  if (plTecladoMeu || f10.countdown.active || f10.cinemaAtivo) return 0;
  if (!plUsaIlha() && (f10.camada != F10_CAM_NADA || !noPlayer() || f10.escolhendoFilme ||
      f10.surfIlha.active || f10.conviteSobrePlayer || travaAbertaSegura() || central_aberta())) return 0;
  if (f10.camada == F10_CAM_REACOES && noPlayer()) {
    p.linha = plReguaLinha; p.linhaW = plReguaW(); p.semFim = 1; p.video = 1;
    plrilha_pedir(&p);
    return 1;
  }
  // Enquanto alguem fala, a pilula mostra com quem se assiste (prancha 8).
  if (f10.camada == F10_CAM_NADA && noPlayer() && !f10.lobbyAberto && !osdVisivel() && !player_controles_visiveis()) {
    const JsMotor *m = juntos_motor();
    int i, vivas = 0;
    for (i = 0; i < PL_FALAS; i++) vivas |= plFala[i].uso && (Sint32)(agoraUlt - plFala[i].ate) < 0;
    if (vivas && m && m->sala.n > 1) {
      p.linha = plTurma; p.linhaW = plPilha(m, 0, 0, 38, -1, 0); p.semFim = 1; p.video = 1;
      plrilha_pedir(&p);
      return 1;
    }
  }
  if (!noPlayer() || (f10.camada != F10_CAM_ESCREVER && f10.camada != F10_CAM_VOLTAR && f10.camada != F10_CAM_PAINEL)) return 0;
  corpoBase = (GfxRect){ 610, 360, f10.camada == F10_CAM_ESCREVER ? plEscreverW() : 640, 180 };
  if (f10.camada == F10_CAM_ESCREVER) { corpoBase.h = plEscreverMontar(); snprintf(tit, sizeof tit, "%s", i18n("Escrever")); }
  else if (f10.camada == F10_CAM_PAINEL) { corpoBase.h = plPainelMontar(); { const JsMotor *m = juntos_motor(); snprintf(tit, sizeof tit, i18n("Sala · %d de %d"), m ? m->sala.n : 1, m && m->sala.max ? m->sala.max : 5); } }
  else { plVoltarMontar(); corpoBase.h = plFluxoY + 42 + 20 - 360; snprintf(tit, sizeof tit, i18n("%s quer voltar 10 s"), pedidoNome); }
  p.w = corpoBase.w; p.h = corpoBase.h; p.corpo = desenharCorpo; p.u = (void *)(intptr_t)f10.camada;
  if (f10.camada == F10_CAM_ESCREVER) p.cab = plCampo;
  p.texto = tit; p.semFim = 1; p.video = 1; p.cabecalhoPilula = 1;
  plrilha_pedir(&p);
  return 1;
}
