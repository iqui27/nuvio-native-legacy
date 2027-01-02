// Desenho do OSD do canal ao vivo, do banner do zapping e do cartao de erro.
// Ver aovivo.h; separado da conta para ela ser testada sem GL.
//
// A MESMA CARA DO GUIA (revisao de 29/09/2026, pedido do dono: "ver se esta
// bom e se esta seguindo nossa identidade e o estilo do guia de TV atual").
// A primeira versao tinha vocabulario proprio para coisas que o guia ja
// resolve, e cada uma virou a do guia:
//   - marca do canal numa PLACA escura translucida -> guia_logo_desenhar, a
//     regra do dono de 16/09 ("sem azulejo"; recortado vira branco);
//   - numero numa pilula cinza e nome em 56 px, disputando com o titulo do
//     programa -> numero cinza solto + nome em HEADLINE, como a linha do canal
//     do heroi do guia; o degrau grande fica com o PROGRAMA (TITULO2);
//   - AO VIVO com ponto, em TXT_MINI, ao lado do nome -> o selo do guia, na
//     linha do horario do programa (e o programa que esta no ar);
//   - "HD": volta a ser um selo neutro de texto de 23 px (pranchas D-05/D-06
//     de 22/12, no lugar da MARCA de formato); categoria como texto solto -> a etiqueta do guia;
//   - "A SEGUIR" num bloco a direita, cortado em 520 px e sem alinhar com
//     nada -> a linha unica do guia (rotulo, hora, titulo) na coluna do texto;
//   - barra de 8 px na largura do bloco -> o trilho de 4 px do heroi do guia;
//   - pilulas de botao com numeros proprios (68 px, texto de 20 px, repouso em
//     branco a 14%) -> botao_pilula secundario de botoes.c, a tabela unica;
//   - "Carregando o fluxo" em AMBAR cravado -> texto secundario neutro.
// GLASS UI (03/10): tudo isso passa a ser ilha — a do canal no canto, a hora
// em pilula, Informacoes, o zapping e o erro; a barra e a do player e o
// "Carregando o fluxo" volta ao ambar, agora como estado de aviso.
#include "horafmt.h"
#include "aovivo.h"
#include "ajustes.h"
#include "anim.h"
#include "badges.h"
#include "botoes.h"
#include "f05_mov.h"
#include "guia.h"
#include "nv_tokens.h"
#include "pausao.h"
#include "gfx.h"
#include "tex_cache.h"
#include "text.h"
#include "layout.h"
#include "relogiocap.h"
#include "menu.h"
#include "idioma.h"
#include "plracao.h"
#include "plrui.h"
#include "plrilha.h"
#include "telefoneui.h"
#include "rolagemtoque.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// --- desenho ---------------------------------------------------------------------
#define AV_X        NV_ILHA_MARGEM_D    // PLR_MARGEM: recuo do banner/selos
#define AV_OSD_X    96.0f               // D-05/D-06: OSD (96, 706, 1728, 298)
#define AV_OSD_Y    706.0f
#define AV_OSD_W    1728.0f
#define AV_OSD_H    298.0f
#define AV_REGUA_Y  890.0f              // regua (96, 890, 1728, 24)
#define AV_REGUA_H  24.0f
#define AV_LOGO_TOM 0.965f              // G_LOGO_CLARO do guia: marca recortada em branco

// Duracao em relogio, sem palavra (nao precisa de traducao): 3:12, 1:04:09.
static void relogioDur(char *b, size_t n, int seg) {
  if (seg < 0) seg = 0;
  if (seg >= 3600) snprintf(b, n, "%d:%02d:%02d", seg / 3600, (seg / 60) % 60, seg % 60);
  else snprintf(b, n, "%02d:%02d", seg / 60, seg % 60);
}

// Atraso do estado (D-05): "2 min 14 s", com as unidades escritas.
static void atrasoDur(char *b, size_t n, int seg) {
  if (seg < 0) seg = 0;
  if (seg >= 3600) snprintf(b, n, i18n("%d h %02d min"), seg / 3600, (seg / 60) % 60);
  else if (seg >= 60) snprintf(b, n, "%d min %d s", seg / 60, seg % 60);
  else snprintf(b, n, "%d s", seg);
}

static void hhmm(char *b, size_t n, time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  hora_tela(b, n, &lt);
}

static void hhmmss(char *b, size_t n, time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  snprintf(b, n, "%02d:%02d:%02d", lt.tm_hour, lt.tm_min, lt.tm_sec);
}

static const char *icone(int b) {
  switch (b) {
    case AV_B_PAUSA: return NULL;   // play/pause conforme o estado
    case AV_B_GUIA: return "aj_layout-grid";
    case AV_B_PROX: return "aj_chevron-up";
    case AV_B_ANT: return "aj_chevron-down";
    case AV_B_FAV: return "pl_star";   // pl_star-f com o canal nos favoritos (iconeDe)
    case AV_B_AUDIO: return "pl_audio-lines";
    case AV_B_LEGENDA: return "pl_captions";
    case AV_B_INFO: return "pl_info";
    case AV_B_RECARREGAR: return "pl_rotate-ccw";
    case AV_B_FONTE: return "pl_layers";
    case AV_B_AOVIVO: return "aj_radio";
    case AV_B_VOLTAR30: return "aj_rotate-ccw";
    case AV_B_ASPECTO: return "pl_ratio";
    case AV_B_ULTIMO: return "pl_chevron-left";
    case AV_B_CANAIS: return "aj_list";
    case AV_B_RECENTES: return "aj_history";
    case AV_B_JOGO: return "aj_trophy";
    default: return NULL;
  }
}

const char *aovivo_rotulo(int b) {
  switch (b) {
    case AV_B_PAUSA: return "Pausar";
    case AV_B_GUIA: return "Guia";
    case AV_B_ANT: return "Canal −";
    case AV_B_PROX: return "Canal +";
    case AV_B_FAV: return "Favorito";
    case AV_B_AUDIO: return "Áudio";
    case AV_B_LEGENDA: return "Legendas";
    case AV_B_INFO: return "Informações";
    case AV_B_RECARREGAR: return "Recarregar";
    case AV_B_FONTE: return "Fonte";
    case AV_B_AOVIVO: return "Voltar ao vivo";
    case AV_B_VOLTAR30: return "Voltar 30 s";
    case AV_B_ASPECTO: return "Proporção";
    case AV_B_ULTIMO: return "Último canal";
    case AV_B_CANAIS: return "Canais";
    case AV_B_RECENTES: return "Recentes";
    case AV_B_JOGO: return "Jogo";
    default: return "";
  }
}

const char *aovivo_rotulo_osd(const AoVivoOsd *o, int b) {
  if (!o) return aovivo_rotulo(b);
  if (b == AV_B_PAUSA) return o->pausado ? "Retomar" : "Pausar";
  if (b == AV_B_FAV && o->favorito) return "Nos favoritos";
  // O modo em vigor no proprio botao (Original, Zoom cinema...): o OK cicla,
  // e a pessoa ve para onde foi sem toast.
  if (b == AV_B_ASPECTO && o->aspecto && o->aspecto[0]) return o->aspecto;
  return aovivo_rotulo(b);
}
static const char *rotuloDe(const AoVivoOsd *o, int b) {
  return aovivo_rotulo_osd(o, b);
}

void aovivo_formatar_atraso(int atrasoS, char *out, size_t n) {
  char d[24];
  if (!out || !n) return;
  out[0] = 0;
  if (atrasoS <= 0) return;
  relogioDur(d, sizeof d, atrasoS);
  snprintf(out, n, "\xe2\x88\x92%s", d);
}

const char *aovivo_usb_aviso(const AoVivoOsd *o) {
  if (!o) return "";
  if (o->tsUsbEstado == 2) return i18n("Conecte um pendrive para pausar.");
  if (o->tsUsbAviso[0]) return o->tsUsbAviso;
  switch (o->tsUsbEstado) {
    case 3: return i18n("USB somente leitura: gravação do timeshift bloqueada");
    case 4: return i18n("USB sem espaço livre para timeshift local");
    default: return "";
  }
}
static const char *iconeDe(const AoVivoOsd *o, int b) {
  // FAVORITO: estrela CHEIA quando o canal esta nos favoritos, contorno quando
  // nao (dono, 03/10: "o favorito tem que deixar a estrela filled quando
  // clicar"). `favorito` e relido a cada quadro (guia_e_favorito), entao o OK
  // troca o desenho no quadro seguinte.
  if (b == AV_B_FAV) return o->favorito ? "pl_star-f" : "pl_star";
  return b == AV_B_PAUSA ? (o->pausado ? "aj_play" : "aj_pause") : icone(b);
}

// --- O OSD DO CANAL (D-05 / D-06 / T9) ----------------------------------------
// OSD (96, 706, 1728, 298), regua (96, 890, 1728, 24), fileira em y = 944 h = 60.
// Sem vidro no corpo do OSD (apenas degradê inferior: 0 passadas de blur).
#define AV_BTN_Y    (AV_OSD_Y + 238.0f)   // 944 em 1080
#define AV_BTN_D    60.0f

static int osdAquecendo;   // aovivo_osd_aquecer: so para criar as texturas
#ifdef NV_TOUCH_UI
static AoVivoToqueFn toqueAcao;
static int toqueQuadro;
static float toqueRol;
static ToqueRolagem toqueLista;
static int toqueFoco = -2;
void aovivo_toque_reiniciar(void) {
  toqueRol = 0; toquerol_limpar(&toqueLista); toqueFoco = -2;
}
void aovivo_toque_definir(AoVivoToqueFn fn, int quadro) {
  toqueAcao = fn; toqueQuadro = quadro;
}
static void toqueBotao(int acao, int quadro) { if (toqueAcao) toqueAcao(acao, 0, quadro); }
static void toqueErro(int acao, int quadro) { if (toqueAcao) toqueAcao(acao, 1, quadro); }
static int toqueRolar(const PonteiroRolagem *e) {
  if (!toqueAcao) return 0;
  return toquerol_evento(&toqueLista, e);
}
#endif

// O FOCO DA FILEIRA E DO CARTAO DE ERRO EM MOLA (o dono: "tudo meio
// duro"). O disco vira a pilula com o nome crescendo, em ~120 ms na mola
// padrao de foco (NV_MOLA_FOCO), em vez de saltar num quadro. O desenho
// fotografa o estado (tests/aovivo_shot) e NAO recebe dt do player: o relogio
// e o SDL_GetTicks da ultima passada DAQUELA superficie (um por superficie,
// para o erro desenhado todo quadro nao manter o OSD "fresco" e entregar o
// quadro no meio do voo), e `osdPasso` e puro para o teste
// (tests/animacoes205.c) dirigir os quadros que quiser.
static float    osdFoco[AV_B_N], erroFocoA[3];
static unsigned char osdFocoPronto[AV_B_N], erroFocoPronto[3];
static Uint32 osdUlt, erroUlt;
static unsigned osdQuadro, erroQuadro;
static int osdFocoAlvo = -1, erroFocoAlvo = -1;
// D-05 / D-06: a fileira em repouso tem quatro acoes. As demais (faixas,
// informacoes, fonte...) continuam na mesma ordem e entram quando o foco chega a
// quarta: nenhuma sai do player, so nao disputam o quadro da prancha.
#define AV_BTN_PRIM 4
static float osdExtra;
static int   osdExtraAlvo, osdExtraPronto;
static float osdRol, osdDt;        // rolagem da fileira que nao cabe
static int   osdRolPronto;
static void osdPasso(float dt) {
  int i, red = ajustes_animacoes_reduzidas();
  osdDt = red ? 0.0f : dt;
  for (i = 0; i < AV_B_N; i++) {
    float alvo = (i == osdFocoAlvo) ? 1.0f : 0.0f;
    // Cada APARICAO nasce assentada no foco atual (o alvo e zerado quando a
    // superficie sai da tela, antes do passo): "pronto" vale por visita, nao
    // por processo.
    if (!osdFocoPronto[i]) { osdFoco[i] = alvo; osdFocoPronto[i] = 1; }
    else osdFoco[i] = red ? alvo : anim_mola(osdFoco[i], alvo, dt, NV_MOLA_FOCO);
  }
  if (!osdExtraPronto || red) { osdExtra = (float)osdExtraAlvo; osdExtraPronto = 1; }
  else osdExtra = anim_mola(osdExtra, (float)osdExtraAlvo, dt, NV_MOLA_FOCO);
  if (osdFocoAlvo < 0) memset(osdFocoPronto, 0, sizeof osdFocoPronto);
}
static void erroPasso(float dt) {
  int i, red = ajustes_animacoes_reduzidas();
  for (i = 0; i < 3; i++) {
    float alvo = (i == erroFocoAlvo) ? 1.0f : 0.0f;
    if (!erroFocoPronto[i]) { erroFocoA[i] = alvo; erroFocoPronto[i] = 1; }
    else erroFocoA[i] = red ? alvo : anim_mola(erroFocoA[i], alvo, dt, NV_MOLA_FOCO);
  }
  if (erroFocoAlvo < 0) memset(erroFocoPronto, 0, sizeof erroFocoPronto);
}
// dt da superficie (SDL_GetTicks DELA, com teto de 50 ms) e se ela REAPARECEU:
// reaparecer e nao ter desenhado no quadro anterior (gfx_quadro_n), nao um
// buraco de relogio — um engasgo de 250 ms com o OSD na tela nao pode virar um
// salto, e o cartao de erro desenhado todo quadro nao mexe no OSD.
static float tic(Uint32 *ult, unsigned *quadro, int *reapareceu) {
  Uint32 agora = SDL_GetTicks();
  float dt = *ult ? (float)(agora - *ult) / 1000.0f : 0.0f;
  *reapareceu = gfx_quadro_n - *quadro > 1u;
  *ult = agora; *quadro = gfx_quadro_n;
  return dt > 0.05f ? 0.05f : dt;
}
static void osdTic(void) {
  int reapareceu;
  float dt = tic(&osdUlt, &osdQuadro, &reapareceu);
  if (reapareceu) { memset(osdFocoPronto, 0, sizeof osdFocoPronto); osdExtraPronto = osdRolPronto = 0; }
  osdPasso(dt);
}
static void erroTic(void) {
  int reapareceu;
  float dt = tic(&erroUlt, &erroQuadro, &reapareceu);
  if (reapareceu) memset(erroFocoPronto, 0, sizeof erroFocoPronto);
  erroPasso(dt);
}

// Com nome em repouso: acoes primarias da Live TV (D-05/D-06). Demais botoes
// ficam em disco compacto e abrem em pilula no foco (tests/animacoes205.c).
static int comNome(const AoVivoOsd *o, int b) {
  return !iconeDe(o, b) || b == AV_B_PAUSA || b == AV_B_VOLTAR30 ||
         b == AV_B_AOVIVO || b == AV_B_GUIA || b == AV_B_CANAIS || b == AV_B_RECENTES || b == AV_B_JOGO;
}
static float larguraBotaoAv(const AoVivoOsd *o, int b, float foco) {
  const char *ic = iconeDe(o, b);
  const char *rot = i18n(rotuloDe(o, b));
  float wf = 30.0f * 2.0f + (ic ? 20.0f + 10.0f : 0.0f) + (float)txt_largura(txt_papel_vod(21, 700), rot);
  if (comNome(o, b)) {
    float wr = 18.0f * 2.0f + (ic ? 20.0f + 10.0f : 0.0f) + (float)txt_largura(txt_papel_vod(20, 500), rot);
    return anim_mistura(wr, wf, foco);
  }
  return anim_mistura(AV_BTN_D, wf, foco);
}

// Foco dos botoes da Live TV (D-05/D-06): papel claro com tinta escura e a
// sombra curta do CTA nos dois materiais; com "Foco na cor de destaque", o
// acento, como no resto do app. `cor` = tinta do rotulo e do icone.
static void focoBotaoAv(GfxRect r, float f, float a, float cor[3]) {
  static const float claro[3] = { GFX_TOK_RGB(NV_C_GLASS_FG) }, escuro[3] = { GFX_TOK_RGB(NV_C_HOME21_C_14171D) };
  int i, acento = ajustes_foco_acento();
  float v = plrui_tinta_f(f), t = (float)plrui_tinta() / 255.0f;
  for (i = 0; i < 3; i++) cor[i] = anim_mistura(claro[i], acento ? t : escuro[i], v);
  if (f <= 0.005f) return;
  if (acento) { plrui_pilula_foco(r, a * f); return; }
  gfx_rect((GfxRect){ r.x - 22.0f, r.y - 4.0f, r.w + 44.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, GFX_TOK_A(NV_C_FLOW00_SHADOW) * a * f);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), a * f);
}

// Estado a direita da fileira (D-06 pendrive, D-05 Pausado | atraso, ou buffer).
// Devolve a largura ocupada (0 = nada) para a fileira nao invadir o aviso.
static float desenharEstadoDireita(const AoVivoOsd *o, float xDir, float y, float a, int medir) {
  float yc = y + AV_BTN_D * 0.5f;
  if (o->tsUsbEstado >= 2 || o->tsUsbAviso[0]) {
    const char *uav = aovivo_usb_aviso(o);
    if (uav[0]) {
      TxtLinha lu = txt_linha_corta_bruta(txt_papel_vod(20, 500), uav, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 560.0f);
      float w = 22.0f + 10.0f + (float)lu.w;
      if (!medir) {
        float sx = xDir - w;
        if (o->tsUsbEstado >= 3)
          gfx_icone((GfxRect){ sx, yc - 11.0f, 22.0f, 22.0f }, "aj_usb",
                    GFX_TOK_RGB(NV_C_PRESSURE_WARN), a);
        else
          gfx_icone((GfxRect){ sx, yc - 11.0f, 22.0f, 22.0f }, "aj_usb",
                    GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_88) * a);
        txt_desenhar_alpha(lu, sx + 32.0f, yc - (float)lu.h * 0.5f, a);
      }
      return w;
    }
  }
  if (o->pausado || o->atrasoS > 0) {
    char d[48], atr[96] = "";
    TxtLinha lp = { 0 }, la = { 0 };
    float w = 0.0f;
    if (o->pausado) {
      lp = txt_linha(txt_papel_vod(22, 600), "Pausado", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      w += 20.0f + 14.0f + (float)lp.w;
    }
    if (o->atrasoS > 0) {
      atrasoDur(d, sizeof d, o->atrasoS);
      snprintf(atr, sizeof atr, i18n("%s de atraso"), d);
      la = txt_linha_corta_bruta(txt_papel_vod(20, 500), atr, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 360.0f);
      if (w > 0.0f) w += 14.0f + 1.0f + 14.0f;
      w += (float)la.w;
    }
    if (!medir && w > 0.0f) {
      float sx = xDir - w;
      if (o->pausado) {
        gfx_icone((GfxRect){ sx, yc - 10.0f, 20.0f, 20.0f }, "aj_pause",
                  GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
        sx += 34.0f;
        txt_desenhar_alpha(lp, sx, yc - (float)lp.h * 0.5f, a);
        sx += (float)lp.w;
      }
      if (o->atrasoS > 0) {
        if (o->pausado) {
          sx += 14.0f;
          gfx_cor((GfxRect){ sx, yc - 11.0f, 1.0f, 22.0f }, 0.0f,
                  GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
          sx += 15.0f;
        }
        txt_desenhar_alpha(la, sx, yc - (float)la.h * 0.5f,
                           GFX_TOK_A(NV_C_GLASS_FG_88) * a);
      }
    }
    return w;
  }
  if (o->bufferando) {
    TxtLinha lb = txt_linha(TXT_ILHA_SUB, "Carregando o fluxo…",
                            GFX_TOK_BYTES(NV_C_PRESSURE_WARN), 255);
    if (!medir) txt_desenhar_alpha(lb, xDir - (float)lb.w, yc - (float)lb.h * 0.5f, a);
    return (float)lb.w;
  }
  return 0.0f;
}

static void fileiraBotoes(const AoVivoOsd *o, float y, float maxX, float aFila) {
  float x = AV_OSD_X, rowW = maxX - AV_OSD_X, tvScroll = 0.0f;
  int i, clipped = 0;
  if (rowW < 120.0f) rowW = 120.0f;
#ifdef NV_TOUCH_UI
  int phone = telefoneui_ativo(), pont = phone && toqueAcao && aFila > .99f && !osdAquecendo && !o->saindo;
  GfxRect faixa = { AV_OSD_X, y, rowW, AV_BTN_D };
  if (phone) {
    osdExtra = 1.0f;
    if (toqueFoco != o->foco) { toquerol_limpar(&toqueLista); toqueFoco = o->foco; }
    float total = 0, fx = 0, fw = 0;
    for (i = 0; i < o->nBotoes; i++) {
      float w = larguraBotaoAv(o, o->botoes[i], osdFoco[o->botoes[i]]);
      if (i == o->foco) { fx = total; fw = w; }
      total += w + (i + 1 < o->nBotoes ? 14.0f : 0.0f);
    }
    float max = fmaxf(0, total - faixa.w);
    if (!toquerol_livre(&toqueLista)) {
      if (fx < toqueRol) toqueRol = fx;
      if (fx + fw > toqueRol + faixa.w) toqueRol = fx + fw - faixa.w;
    }
    toqueRol = toquerol_clamp(toqueRol, 0, max);
    if (!osdAquecendo && !o->saindo) toquerol_vincular(&toqueLista, faixa, gfx_escala(), 0, max, 0, &toqueRol);
    if (pont) ponteiro_rolagem(toqueRolar);
    gfx_recorte(faixa.x, faixa.y, faixa.w, faixa.h); x -= toqueRol; clipped = 1;
  }
#endif
  if (!clipped && o->foco >= 0 && o->foco < o->nBotoes) {
    float cur = 0.0f, fx = 0.0f, fw = 0.0f;
    for (i = 0; i < o->nBotoes; i++) {
      float w = larguraBotaoAv(o, o->botoes[i], osdFoco[o->botoes[i]]);
      if (i == o->foco) { fx = cur; fw = w; break; }
      cur += w + 14.0f;
    }
    tvScroll = fx + fw > rowW ? fx + fw - rowW : 0.0f;
    // A fileira rola em mola: quem anda e ela, o foco acende no lugar.
    if (!osdRolPronto || osdDt <= 0.0f) { osdRol = tvScroll; osdRolPronto = 1; }
    else osdRol = anim_mola(osdRol, tvScroll, osdDt, NV_MOLA_FOCO);
    if (osdRol > 0.5f || tvScroll > 0.0f) {
      x -= osdRol;
      gfx_recorte(AV_OSD_X, y - 6.0f, rowW, AV_BTN_D + 12.0f);
      clipped = 1;
    }
  }
  for (i = 0; i < o->nBotoes; i++) {
    int b = o->botoes[i];
    float a = i < AV_BTN_PRIM ? aFila : aFila * osdExtra;
    // FOCO EM MOLA: largura, placa, icone, rotulo e tinta saem do mesmo f. A
    // linha e branca e a cor entra no desenho; so o peso troca, no meio.
    float f = osdFoco[b], nome = comNome(o, b) ? 1.0f : 0.0f, al = nome > 0.5f ? 1.0f : f;
    const char *ic = iconeDe(o, b), *rot = rotuloDe(o, b);
    float w = larguraBotaoAv(o, b, f);
    GfxRect r = { x, y, w, AV_BTN_D };
#ifdef NV_TOUCH_UI
    if (!phone && !clipped && x + w > maxX) break;
    if ((phone || clipped) && (x + w <= AV_OSD_X || x >= maxX)) { x += w + 14.0f; continue; }
#else
    if (!clipped && x + w > maxX) break;
    if (clipped && (x + w <= AV_OSD_X || x >= maxX)) { x += w + 14.0f; continue; }
#endif
    if (a <= 0.004f) { x += w + 14.0f; continue; }
    float cor[3], v = plrui_tinta_f(f), tx = x + anim_mistura(18.0f, 30.0f, f);
    if (f < 0.995f && !nome) plrui_disco_osd(r, a * (1.0f - f));
    focoBotaoAv(r, f, a, cor);
    if (ic) {
      // Um icone so: no disco ele nasce no centro com 24 e assenta com 20 no recuo do rotulo.
      float is = nome > 0.5f ? 20.0f : anim_mistura(24.0f, 20.0f, f);
      float ix = nome > 0.5f ? tx : anim_mistura(x + (AV_BTN_D - 24.0f) * 0.5f, tx, f);
      gfx_icone((GfxRect){ ix, y + (AV_BTN_D - is) * 0.5f, is, is }, ic, cor[0], cor[1], cor[2],
                a * anim_mistura(GFX_TOK_A(nome > 0.5f ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG_88), 1.0f, v));
      tx += 30.0f;
    }
    if (f > 0.005f || nome > 0.5f) {
      TxtLinha l = txt_linha(f > 0.5f ? txt_papel_vod(21, 700) : txt_papel_vod(20, 500), rot, 255, 255, 255, 255);
      txt_desenhar_tom(l, tx, y + (AV_BTN_D - (float)l.h) * 0.5f, cor[0], cor[1], cor[2],
                       a * al * anim_mistura(plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)), 1.0f, v));
    }
#ifdef NV_TOUCH_UI
    if (pont) {
      float ax = fmaxf(x, faixa.x), ar = fminf(x + w, faixa.x + faixa.w);
      if (ar > ax) ponteiro_alvo(ax, y, ar - ax, AV_BTN_D, NULL, toqueBotao, b, toqueQuadro);
    }
#endif
    x += w + 14.0f;
  }
  if (clipped) gfx_sem_recorte();
}

// A marca do canal numa caixa clara de raio 16 (usada no banner de zap e erro).
static void caixaLogo(const char *logo, const char *nome, GfxRect r, float a) {
  guia_logo_placa(logo, nome, r, 16.0f, 0.0f, 0.0f, a);
}

// Regua unica do OSD ao vivo (D-05/D-06/T9): (96, 890, 1728, 24).
// Usa f05_t9_cursor; oculta fracao quando duracao e invalida; ponto $status-red
// distinto do cursor branco. Textos ficam acima da regua (sem colidir com ela).
static void desenharReguaAoVivo(const AoVivoOsd *o, float a) {
  const AoVivoEpg *e = &o->epg;
  float rx = AV_OSD_X, ry = AV_REGUA_Y, rw = AV_OSD_W, rh = AV_REGUA_H;
  float barH = 6.0f, barY = ry + (rh - barH) * 0.5f;   // centro em y = 902
  float labelY = AV_OSD_Y + 152.0f;                     // y = 858, acima da regua
  double dur = (e->temAgora && e->agoraFim > e->agoraIni)
      ? (double)(e->agoraFim - e->agoraIni) : 0.0;
  double vivo = dur > 0.0 ? f05_sat((double)e->progresso) : -1.0;
  int atraso = o->atrasoS > 0 ? o->atrasoS : 0;
  double cur = dur > 0.0 ? f05_t9_cursor(vivo, (double)atraso, dur) : -1.0;
  float rightLimitX = rx + rw;

  // Sem duracao valida: oculta fracao, mantem aviso discreto de grade ausente.
  if (cur < 0.0) {
    TxtLinha sg = txt_linha(txt_papel_vod(18, 500), "Sem grade de programação",
                            GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    gfx_cor((GfxRect){ rx, barY, rw, barH }, 0.5f,
            GFX_TOK_RGB(NV_C_FLOW00_PROGRESS_TRACK),
            GFX_TOK_A(NV_C_FLOW00_PROGRESS_TRACK) * a);
    txt_desenhar_alpha(sg, rx + rw - (float)sg.w, labelY,
                       plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)) * a);
    return;
  }

  // 1) Horario do programa (21:00 - 22:05) alinhado a direita acima da regua
  { char h1[16], h2[16], rng[48];
    TxtLinha tr;
    hhmm(h1, sizeof h1, e->agoraIni);
    hhmm(h2, sizeof h2, e->agoraFim);
    snprintf(rng, sizeof rng, "%s  \xe2\x80\x93  %s", h1, h2);
    tr = txt_linha_bruta(txt_papel_vod(17, 500), rng, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    rightLimitX = rx + rw - (float)tr.w;
    txt_desenhar_alpha(tr, rightLimitX, labelY + 2.0f,
                       plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)) * a); }

  // 2) Trilho unico: fundo, trecho atrasado (cur..vivo) em $glass-fg-45 e assistido em $glass-fg
  gfx_cor((GfxRect){ rx, barY, rw, barH }, 0.5f,
          GFX_TOK_RGB(NV_C_FLOW00_PROGRESS_TRACK),
          GFX_TOK_A(NV_C_FLOW00_PROGRESS_TRACK) * a);
  if (vivo > cur + 0.0005) {
    float bx = rx + rw * (float)cur;
    float bw = rw * (float)(vivo - cur);
    gfx_cor((GfxRect){ bx, barY, bw, barH }, bw >= barH ? 0.5f : 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_FG_45), GFX_TOK_A(NV_C_GLASS_FG_45) * a);
  }
  if (rw * (float)cur > 0.5f) {
    float fw = rw * (float)cur;
    // Assistido: #D6D9E0 -> branco ate o cursor (p1FKtU / f3oqb).
    { const float gp[2] = { 0.0f, 1.0f };
      const unsigned ga = (unsigned)(a * 255.0f + 0.5f);
      const unsigned gc[2] = { (NV_C_HOME21_C_DBDDE0 & ~255u) | ga, (NV_C_TEXT_PRIMARY & ~255u) | ga };
      gfx_degrade((GfxRect){ rx, barY, fw, barH }, fw >= barH ? barH * 0.5f : 0.0f, 1, 2, gp, gc); }
  }

  // 3) Cursor da pausa/atraso (risco vertical branco) distinto do ponto ao vivo
  { float lx = rx + rw * (float)vivo;
    float cx = rx + rw * (float)cur;
    const char *avTxt = i18n("AO VIVO");
    TxtLinha lav = txt_linha_bruta(txt_papel_vod(16, 700), avTxt, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    float avW = 9.0f + 7.0f + (float)lav.w;
    float avX = lx - avW * 0.5f;
    if (avX < rx) avX = rx;
    if (avX + avW > rightLimitX - 18.0f) avX = rightLimitX - 18.0f - avW;
    if (avX < rx) avX = rx;

    // O risco do cursor existe tambem no ao vivo, por baixo do ponto (D-06).
    {
      gfx_cor((GfxRect){ cx - 2.0f, ry + 2.0f, 4.0f, rh - 4.0f }, 0.1f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
      if (atraso > 0) {
        char pHora[16];
        time_t curT = e->agoraIni + (time_t)(cur * dur + 0.5);
        TxtLinha tp;
        float px;
        hhmmss(pHora, sizeof pHora, curT);
        tp = txt_linha_bruta(txt_papel_vod(17, 600), pHora, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
        px = cx - (float)tp.w * 0.5f;
        if (px + (float)tp.w > avX - 24.0f) px = avX - 24.0f - (float)tp.w;
        if (px < rx) px = rx;
        txt_desenhar_alpha(tp, px, labelY, a);
      }
    }

    // Ponto $status-red (14 x 14 em y = 895, centro na regua) e rotulo "• AO VIVO"
    gfx_cor((GfxRect){ lx - 7.0f, ry + 5.0f, 14.0f, 14.0f }, 0.5f,
            GFX_TOK_RGB(NV_C_PRESSURE_CRIT), a);
    gfx_cor((GfxRect){ avX, labelY + ((float)lav.h - 9.0f) * 0.5f, 9.0f, 9.0f }, 0.5f,
            GFX_TOK_RGB(NV_C_PRESSURE_CRIT), a);
    txt_desenhar_alpha(lav, avX + 16.0f, labelY, a); }
}

// A REGUA DO JOGO (E-23): lances na hora em que passaram. 96, 904, 1728 x 8.
static void jogoTx(TxtEstilo e, const char *s, unsigned tok, float *x, float yc, float a) {
  TxtLinha l = txt_linha_bruta(e, s, GFX_TOK_BYTES(tok), 255);
  txt_desenhar_alpha(l, *x, yc - (float)l.h * 0.5f, a * GFX_TOK_A(tok));
  *x += (float)l.w;
}
static void jogoEscudo(const char *url, const char *sigla, float x, float yc, float l, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, l) : 0;
  if (t) gfx_logo((GfxRect){ x, yc - l * 0.5f, l, l }, t, a);
  else { TxtLinha s = txt_linha_corta_bruta(txt_papel_vod(20, 700), sigla ? sigla : "", GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, l);
    txt_desenhar_alpha(s, x + (l - (float)s.w) * 0.5f, yc - (float)s.h * 0.5f, a); }
}
static void jogoPlacar(const AoVivoJogo *j, float a) {
  float x = AV_OSD_X, yc = AV_OSD_Y - 60.0f;
  jogoEscudo(j->escudoCasa, j->siglaCasa, x, yc, 64.0f, a); x += 84.0f;
  jogoTx(txt_papel_vod(40, 700), j->casa, NV_C_TEXT_PRIMARY, &x, yc, a); x += 20.0f;
  jogoTx(txt_papel_vod(56, 700), j->placar, NV_C_TEXT_PRIMARY, &x, yc, a); x += 20.0f;
  jogoTx(txt_papel_vod(40, 700), j->fora, NV_C_TEXT_PRIMARY, &x, yc, a); x += 20.0f;
  jogoEscudo(j->escudoFora, j->siglaFora, x, yc, 64.0f, a);
  x = AV_OSD_X; yc = AV_OSD_Y + 10.0f;
  gfx_cor((GfxRect){ x, yc - 6.0f, 12.0f, 12.0f }, 0.5f, GFX_TOK_RGB(j->revendo ? NV_C_BLUE : NV_C_PRESSURE_CRIT), a); x += 26.0f;
  jogoTx(txt_papel_vod(24, 700), j->momento, NV_C_TEXT_PRIMARY, &x, yc, a); x += 14.0f;
  { TxtLinha l = txt_linha_corta_bruta(txt_papel_vod(24, 500), j->onde, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 900.0f);
    txt_desenhar_alpha(l, x, yc - (float)l.h * 0.5f, a * 0.88f); }
}
static void desenharReguaJogo(const AoVivoOsd *o, float a) {
  static float focoA[AV_JOGO_LANCES];
  const AoVivoJogo *j = o->jogo; const AoVivoEpg *e = &o->epg;
  double dur = (double)(e->agoraFim - e->agoraIni), vivo = f05_sat((double)e->progresso);
  double cur = f05_t9_cursor(vivo, (double)(o->atrasoS > 0 ? o->atrasoS : 0), dur);
  float rx = AV_OSD_X, rw = AV_OSD_W, y = 904.0f, yc = 908.0f; char h[16]; int i, passada;
  { float x = rx; hhmm(h, sizeof h, e->agoraIni); jogoTx(txt_papel_vod(20, 600), h, NV_C_GLASS_FG_88, &x, 874.0f, a); }
  { TxtLinha l; hhmm(h, sizeof h, e->agoraFim); l = txt_linha_bruta(txt_papel_vod(20, 600), h, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(l, rx + rw - (float)l.w, 874.0f - (float)l.h * 0.5f, a * 0.88f); }
  gfx_cor((GfxRect){ rx, y, rw, 8.0f }, 0.5f, 1, 1, 1, 0.17f * a);
  if (vivo > cur) gfx_cor((GfxRect){ rx, y, fmaxf(8.0f, rw * (float)vivo), 8.0f }, 0.5f, 1, 1, 1, 0.32f * a);
  if (cur > 0) gfx_cor((GfxRect){ rx, y, fmaxf(8.0f, rw * (float)cur), 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
  // O focado por ultimo, por cima dos vizinhos.
  for (passada = 0; passada < 2; passada++)
    for (i = 0; i < j->n; i++) {
      float alvo = j->foco == i ? 1.0f : 0.0f, f, d, cx = rx + rw * j->l[i].frac, ic, t;
      if ((alvo > 0.5f) != passada) continue;
      focoA[i] = osdDt > 0.0f ? anim_mola(focoA[i], alvo, osdDt, NV_MOLA_FOCO) : alvo;
      f = focoA[i]; d = anim_mistura(30.0f, 52.0f, f); ic = d * 0.5f;
      { GfxRect r = { cx - d * 0.5f, yc - d * 0.5f, d, d }; float al = a * (j->l[i].apagado && f < 0.5f ? 0.82f : 1.0f);
        if (f < 0.995f) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_SOLID_SEG), al);
        if (f > 0.005f) { float c[3]; focoBotaoAv(r, f, a, c); }
        t = 0.045f;
        if (f > 0.5f) gfx_icone((GfxRect){ cx - ic * 0.5f, yc - ic * 0.5f, ic, ic }, j->l[i].icone, t, t, t, a);
        else if (j->l[i].cartao) gfx_icone((GfxRect){ cx - ic * 0.5f, yc - ic * 0.5f, ic, ic }, j->l[i].icone, 0.949f, j->l[i].cartao == 2 ? 0.36f : 0.788f, j->l[i].cartao == 2 ? 0.36f : 0.298f, al);
        else gfx_icone((GfxRect){ cx - ic * 0.5f, yc - ic * 0.5f, ic, ic }, j->l[i].icone, 1, 1, 1, al); }
    }
  gfx_cor((GfxRect){ rx + rw * (float)vivo - 11.0f, yc - 11.0f, 22.0f, 22.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), a);
  // Rotulo do foco, sobre o lance.
  if (j->foco >= 0 && (j->oculto || j->foco < j->n)) {
    const char *t1 = j->oculto ? i18n("Lances ocultos") : j->l[j->foco].tempo, *t2 = j->oculto ? "" : j->l[j->foco].titulo;
    const char *t3 = j->oculto ? i18n("OK mostra neste jogo") : j->revendo ? i18n("Voltar leva ao vivo") : j->l[j->foco].apagado ? i18n("Não foi guardado nesta TV") : i18n("OK para rever");
    TxtLinha a1 = txt_linha_bruta(txt_papel_vod(24, 700), t1, 255, 255, 255, 255), a2 = txt_linha_corta_bruta(txt_papel_vod(24, 700), t2, 255, 255, 255, 255, 620.0f),
             a3 = txt_linha_bruta(txt_papel_vod(21, 500), t3, 255, 255, 255, 255);
    float g1 = t1[0] ? (float)a1.w + 14.0f : 0.0f, g2 = t2[0] ? (float)a2.w + 14.0f : 0.0f, w = 52.0f + g1 + g2 + (float)a3.w, c[3];
    float cx = j->oculto ? rx + rw * (float)vivo : rx + rw * j->l[j->foco].frac, x = fmaxf(rx, fminf(cx - w * 0.5f, rx + rw - w));
    GfxRect r = { x, 790.0f, w, 64.0f };
    focoBotaoAv(r, 1.0f, a, c); x += 26.0f;
    if (t1[0]) txt_desenhar_tom(a1, x, 822.0f - (float)a1.h * 0.5f, c[0], c[1], c[2], a);
    x += g1; if (t2[0]) txt_desenhar_tom(a2, x, 822.0f - (float)a2.h * 0.5f, c[0], c[1], c[2], a);
    x += g2; txt_desenhar_tom(a3, x, 822.0f - (float)a3.h * 0.5f, c[0], c[1], c[2], a * 0.82f);
  }
}

static void aovivo_osd_desenharCorpo_(const AoVivoOsd *o, float a);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void aovivo_osd_desenhar(const AoVivoOsd *o, float a) {
  if (!o || a <= 0.004f) return;
  ESCALA_INI();
  aovivo_osd_desenharCorpo_(o, a);
  ESCALA_FIM();
}
// Quando a imagem chega por baixo do nome, da lista ou do guia os controles nao
// aparecem; desenhados uma vez fora da tela, o primeiro OK nao envia textura no
// meio da animacao (MOVIMENTO 9).
void aovivo_osd_aquecer(const AoVivoOsd *o) {
  GfxTransforma t = gfx_transforma_ler();
  gfx_transformar(0.0f, 0.0f, 1.0f, 0.0f, 4096.0f);
  osdAquecendo = 1;
  aovivo_osd_desenhar(o, 1.0f);
  osdAquecendo = 0;
  gfx_transforma_por(t);
}
static void aovivo_osd_desenharCorpo_(const AoVivoOsd *o, float a) {
  const AoVivoEpg *e = &o->epg;
  time_t agoraT = time(NULL);
  float statusW;
  if (a <= 0.004f || !o) return;
  // O alvo das molas e o foco DESTE quadro; o relogio e interno porque o
  // desenho nao recebe dt (o player chama por quadro, o shot fotografa).
  osdFocoAlvo = o->nBotoes > 0 && o->foco >= 0 && !(o->jogo && o->jogo->foco >= 0) ? o->botoes[o->foco] : -1;
  osdExtraAlvo = o->foco >= AV_BTN_PRIM - 1;
  osdTic();

  // Passa o tempo restante do programa para a ilha do relogio unica (relogiocap.h).
  if (e->temAgora && e->agoraFim > agoraT && !osdAquecendo && !o->saindo)
    plrilha_relogio(a, (double)(e->agoraFim - agoraT));

  // A sombra inferior e a do OSD do filme (plrVeuBase, M1): a rampa antiga dava 22%
  // atras do titulo e ele sumia sobre imagem clara. Sem vidro nem blur no OSD.
  plrVeuBase(NV_TELA_W, NV_TELA_H, 540.0f, 0.0f, 0.45f, 0.55f * a, 0.85f * a);

  if (o->jogo) { jogoPlacar(o->jogo, a); desenharReguaJogo(o, a); goto controles; }

  // --- BLOCO DO PROGRAMA E CANAL (96, 706, 1728, 176) -----------------------
  { const char *tit = (e->temAgora && e->agoraTit[0]) ? e->agoraTit
                    : (o->nome && o->nome[0] ? o->nome : i18n("Canal"));
    TxtLinha lt = txt_linha_corta_bruta(txt_papel_vod(66, 700), tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1200.0f);
    txt_desenhar_alpha(lt, AV_OSD_X, AV_OSD_Y - 2.0f, a); }

  // Linha do canal e recepcao (y = 706 + 78 = 784, h = 36)
  { float cy = AV_OSD_Y + 78.0f, cx = AV_OSD_X;
    if (o->logo && o->logo[0]) {
      guia_logo_placa(o->logo, o->nome, (GfxRect){ cx, cy - 2.0f, 68.0f, 40.0f }, 10.0f, 0.0f, 0.0f, a);
      cx += 68.0f + 14.0f;
    }
    { char chTxt[140] = "";
      if (o->numero > 0) snprintf(chTxt, sizeof chTxt, i18n("Canal %d"), o->numero);
      else if (o->nome && o->nome[0]) snprintf(chTxt, sizeof chTxt, "%s", o->nome);
      if (chTxt[0]) {
        TxtLinha lc = txt_linha_corta_bruta(txt_papel_vod(22, 500), chTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520.0f);
        txt_desenhar_alpha(lc, cx, cy + (36.0f - (float)lc.h) * 0.5f, a);
        cx += (float)lc.w + 12.0f;
      } }
    // Qualidade num selo neutro de 23 px (D-05/D-06): "HD" 17/600 sobre branco.
    if (o->res[0]) {
      TxtLinha lq = txt_linha_bruta(txt_papel_vod(17, 600), o->res, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      GfxRect rq = { cx, cy + 7.0f, (float)lq.w + 12.0f, 23.0f };
      gfx_cor(rq, 6.0f / rq.h, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
      txt_desenhar_alpha(lq, cx + 6.0f, rq.y + (rq.h - (float)lq.h) * 0.5f, a);
      cx += rq.w + 12.0f;
    }
    if (o->favorito) {
      gfx_icone((GfxRect){ cx, cy + 9.0f, 18.0f, 18.0f }, "pl_star-f",
                GFX_TOK_RGB(NV_C_GOLD), a);
    } }

  // Proxima atracao ("A seguir · 22:05 · Dune: Prophecy", y = 706 + 120 = 826)
  if (e->temProx) {
    char hp[16], proxBuf[240];
    TxtLinha lp;
    hhmm(hp, sizeof hp, e->proxIni);
    snprintf(proxBuf, sizeof proxBuf, "%s  \xc2\xb7  %s  \xc2\xb7  %s",
             i18n("A seguir"), hp, e->proxTit);
    lp = txt_linha_corta_bruta(txt_papel_vod(18, 500), proxBuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1180.0f);
    txt_desenhar_alpha(lp, AV_OSD_X, AV_OSD_Y + 120.0f,
                       plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)) * a);
  }

  // --- REGUA (96, 890, 1728, 24) --------------------------------------------
  desenharReguaAoVivo(o, a);

controles:
  // --- CONTROLES E ESTADO (96, 944, 1728, 60) -------------------------------
  statusW = desenharEstadoDireita(o, AV_OSD_X + AV_OSD_W, AV_BTN_Y, a, 1);
  fileiraBotoes(o, AV_BTN_Y,
                AV_OSD_X + AV_OSD_W - (statusW > 0.0f ? statusW + 24.0f : 0.0f), a);
  if (statusW > 0.0f)
    desenharEstadoDireita(o, AV_OSD_X + AV_OSD_W, AV_BTN_Y, a, 0);
}


// INFORMACOES: o CORPO da ilha do relogio (plrilha.h), pedido por player.c com
// "Informacoes" no cabecalho. As MESMAS marcas do OSD de filme no topo e as
// linhas "rotulo ...... valor" com fio entre elas. Era um cartao proprio a
// direita, abaixo da pilula da hora, que nao saia dela.
float aovivo_info_altura(const AoVivoOsd *o) {
  if (!o || o->nInfo <= 0) return 0.0f;
  return 18.0f + (o->nMarcas ? 32.0f + 16.0f : 0.0f) + o->nInfo * 46.0f + 16.0f;
}
void aovivo_info_corpo(GfxRect c, float a, void *u) {
  const AoVivoOsd *o = (const AoVivoOsd *)u;
  float y = c.y + 18.0f, mx = c.x + 30.0f, pw = c.w;
  int i;
  if (!o || a <= 0.004f) return;
  if (o->nMarcas) {
    for (i = 0; i < o->nMarcas; i++)
      mx += marca_formato((FormatoMarca)o->marcas[i], mx, y, 32.0f, 0.953f, 0.949f, 0.937f, a * 0.8f) + 18.0f;
    y += 32.0f + 16.0f;
  }
  for (i = 0; i < o->nInfo; i++) {
    char rot[72];
    const char *val = strstr(o->info[i], ": ");
    snprintf(rot, sizeof rot, "%.*s", val ? (int)(val - o->info[i]) : (int)strlen(o->info[i]), o->info[i]);
    if (i || o->nMarcas) gfx_cor((GfxRect){ c.x + 30.0f, y, pw - 60.0f, 1.0f }, 0.0f, 1, 1, 1, 0.07f * a);
    { TxtLinha lr = txt_linha_corta(TXT_G18R, rot, 243, 242, 239, 128, pw * 0.5f);
      txt_desenhar_alpha(lr, c.x + 30.0f, y + 23.0f - (float)lr.h * 0.5f, a); }
    if (val) { TxtLinha lv = txt_linha_corta(TXT_G18R, val + 2, 243, 242, 239, 255, pw * 0.5f - 40.0f);
               txt_desenhar_alpha(lv, c.x + pw - 30.0f - lv.w, y + 23.0f - (float)lv.h * 0.5f, a); }
    y += 46.0f;
  }
}

// TROCA DE CANAL (numero digitado e zapping): a MESMA ilha "Ir para canal" do
// guia (G-07 e74x4), que estica a capsula do relogio no canto: marca, numero,
// nome, relogio e avatar numa linha de 540 x 80. O numero leva o fio de 2 px que
// esvazia ate confirmar; o zapping desce uma segunda linha com o programa e
// "Trocando de canal…" (ou "+3 canais"). Eram dois cartoes proprios: um de
// 900 x 132 no pe da tela e outro solto no canto.
#define AV_TR_DIR   (NV_TELA_W - 48.0f)
#define AV_TR_Y     31.0f
#define AV_TR_W     540.0f
#define AV_TR_WMAX  820.0f
#define AV_TR_H     80.0f
#define AV_TR_H_ZAP 122.0f
#define AV_TR_CAPS_W REL_W                 // a capsula do relogio (plrilha.c)
#define AV_TR_CAPS_H REL_H
typedef struct {
  int zap, numero, salto, achou;
  float resta;
  char dig[16], nome[200], logo[480], agora[160];
} AvTroca;
static AvTroca troca;
static F05Ilha trocaIlha;
static Uint32  trocaTic;
static float   trocaW, trocaH;   // a caixa aberta: muda de tamanho em mola
static float   trocaDt;          // passo deste quadro, em segundos
static int     trocaPedida;
static char    numLogo[480];
static float   numResta = 1.0f;

void aovivo_numero_contexto(const char *logo, float resta) {
  snprintf(numLogo, sizeof numLogo, "%s", logo ? logo : "");
  numResta = resta < 0.0f ? 0.0f : resta > 1.0f ? 1.0f : resta;
}
static int trocaReduzida(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }
static void trocaPasso(void) {
  Uint32 agora = SDL_GetTicks();
  float dt = trocaTic ? (float)(agora - trocaTic) : 0.0f;
  trocaTic = agora;
  if (dt > 100.0f) dt = 100.0f;
  trocaDt = dt / 1000.0f;
  f05_ilha_avancar(&trocaIlha, (double)dt);
}
static void trocaCorpo(float a) {
  const AvTroca *t = &troca;
  float k = (float)f05_ilha_caixa_frac(&trocaIlha);
  float fa = (float)f05_ilha_forma_alfa(&trocaIlha) * a;
  float ca = (float)f05_ilha_conteudo_alfa_atual(&trocaIlha) * a;
  float w = AV_TR_W, wFim, h = t->zap ? AV_TR_H_ZAP : AV_TR_H, x, tx, dirX, relW, yc = AV_TR_Y + 33.0f;
  char hh[16], num[20];
  TxtLinha ld, ln;
  if (fa <= 0.004f) return;
  // A ilha E a capsula do relogio esticada: a do player cede o quadro.
  plrilha_suprimir_quadro();
  plrilha_hora_atual(hh, sizeof hh);
  relW = rel_largura(hh) - REL_PAD + REL_GAP;
  num[0] = 0;
  if (t->zap) { if (t->numero > 0) snprintf(num, sizeof num, "%d", t->numero); }
  else snprintf(num, sizeof num, "%s", t->dig);
  ld = txt_linha(txt_papel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), num, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  // O nome manda na largura: 540 da prancha, ate 820 num nome comprido.
  ln = t->achou
     ? txt_linha_corta_bruta(txt_papel_vod(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), t->nome,
                             GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, 420.0f)
     : txt_linha_corta(txt_papel_vod(18, 500), t->nome, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, 420.0f);
  { float quer = 78.0f + (num[0] ? (float)ld.w + 28.0f : 0.0f) + (float)ln.w + 14.0f + relW;
    /* Numero ainda incompleto: a ilha abraca os digitos e so cresce quando o
     * canal aparece. Nos 540 da prancha o meio ficava vazio. */
    float min = !t->zap && ln.w <= 0 ? 0.0f : AV_TR_W;
    w = quer < min ? min : quer > AV_TR_WMAX ? AV_TR_WMAX : quer; }
  // Outro nome ou a linha do zapping com a ilha ja aberta: a caixa vai em mola.
  if (trocaW <= 0.0f || trocaReduzida()) { trocaW = w; trocaH = h; }
  else {
    trocaW = anim_mola(trocaW, w, trocaDt, NV_MOLA_FOCO);
    trocaH = anim_mola(trocaH, h, trocaDt, NV_MOLA_FOCO);
  }
  wFim = w; w = trocaW; h = trocaH;
  { float rw = (float)f05_mix(AV_TR_CAPS_W, w, k), rh = (float)f05_mix(AV_TR_CAPS_H, h, k);
    float raio = (float)f05_mix(AV_TR_CAPS_H * 0.5f, 40.0, k);
    GfxRect R = { AV_TR_DIR - rw, (float)f05_mix(REL_TOPO, AV_TR_Y, k), rw, rh };
    const float gp[2] = { 0.0f, 1.0f };
    const unsigned ga = (unsigned)((ajustes_vidro() ? 0.96f : 1.0f) * fa * 255.0f + 0.5f);
    const unsigned gc[2] = { (NV_C_HOME21_C_1B2029 & ~255u) | ga, (NV_C_GLASS_TINTA & ~255u) | ga };
    int semAro = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    plrui_material(R, raio, 1, fa);
    gfx_vidro_sem_aro = semAro;
    gfx_degrade(R, raio, 0, 2, gp, gc);
    gfx_recorte(R.x, R.y, R.w, R.h); }
  // Relogio e avatar: na mesma ancora da capsula, sempre opacos.
  rel_desenhar(AV_TR_DIR - REL_PAD, REL_YC, hh, fa);
  x = AV_TR_DIR - w;
  dirX = AV_TR_DIR - relW;
  if (ca > 0.004f) {
    GfxRect disco = { x + 16.0f, AV_TR_Y + 9.0f, 48.0f, 48.0f };
    if (t->achou) {
      if (t->logo[0]) guia_logo_placa(t->logo, t->nome, disco, 24.0f, 0.66f, 0.0f, ca);
      else gfx_cor(disco, 0.5f, GFX_TOK_RGB(NV_C_EO_TEXT), ca);
      if (!t->logo[0]) gfx_icone((GfxRect){ disco.x + 12.0f, disco.y + 12.0f, 24.0f, 24.0f }, "aj_tv", GFX_TOK_RGB(NV_C_GLASS_TINTA), ca);
    } else {
      gfx_cor(disco, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * ca);
      gfx_icone((GfxRect){ disco.x + 12.0f, disco.y + 12.0f, 24.0f, 24.0f }, "aj_tv", GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_66) * ca);
    }
    tx = x + 78.0f;
    if (num[0]) {
      txt_desenhar_alpha(ld, tx, yc - (float)ld.h * 0.5f, ca);
      tx += (float)ld.w + 28.0f;
    }
    /* O nome e o ponto acendem quando a caixa ja tem espaco para eles
     * (MOVIMENTO 6): com a ilha ainda crescendo, o nome encostava no relogio.
     * Sem nome (digitos no meio do caminho) o ponto nao fica solto. */
    float cabe = anim_clamp((dirX - tx - (float)ln.w) / 12.0f, 0.0f, 1.0f);
    if (num[0] && ln.w > 0) gfx_cor((GfxRect){ tx - 16.0f, yc - 2.0f, 4.0f, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_45), GFX_TOK_A(NV_C_GLASS_FG_45) * ca * cabe);
    txt_desenhar_alpha(ln, tx, yc - (float)ln.h * 0.5f, ca * cabe * GFX_TOK_A(t->achou ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66));
    gfx_cor((GfxRect){ dirX, AV_TR_Y + 19.0f, 1.0f, 28.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * ca);
    if (t->zap) {
      char s[64];
      float yl = AV_TR_Y + 90.0f, sx;
      TxtLinha st;
      if (t->salto > 1 || t->salto < -1) snprintf(s, sizeof s, i18n("%+d canais"), t->salto);
      else snprintf(s, sizeof s, "%s", i18n("Trocando de canal…"));
      st = txt_linha(txt_papel_vod(18, 500), s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      sx = AV_TR_DIR - 32.0f - (float)st.w;
      plrui_respira_cor(sx - 16.0f, yl, 8.0f, SDL_GetTicks(), ca, NV_C_GLASS_FG);
      txt_desenhar_alpha(st, sx, yl - (float)st.h * 0.5f, ca * GFX_TOK_A(NV_C_GLASS_FG_66));
      if (t->agora[0]) {
        TxtLinha ag = txt_linha_corta(txt_papel_vod(18, 500), t->agora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                      sx - 36.0f - (AV_TR_DIR - wFim + 32.0f));   // corte pela largura final: 1 textura
        txt_desenhar_alpha(ag, x + 32.0f, yl - (float)ag.h * 0.5f, ca * GFX_TOK_A(NV_C_GLASS_FG_88));
      }
    } else {
      GfxRect fio = { x + 40.0f, AV_TR_Y + 70.0f, w - 80.0f, 2.0f };
      gfx_cor(fio, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * ca);
      if (t->resta > 0.0f)
        gfx_cor((GfxRect){ fio.x, fio.y, fio.w * t->resta, 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_88), GFX_TOK_A(NV_C_GLASS_FG_88) * ca);
    }
  }
  gfx_sem_recorte();
}
static void trocaDesenhar(float a) {
  if (a <= 0.004f) return;
  ESCALA_INI();
  trocaCorpo(a);
  ESCALA_FIM();
}
static void trocaPedir(const AvTroca *n, float a) {
  // Tempo parado (a ilha fechada ha um tempo) nao conta para a entrada nova.
  if (!trocaIlha.ativa) { trocaTic = 0; trocaW = trocaH = 0.0f; }
  if (n->zap && trocaPedida && !troca.zap) return;   // o numero digitado manda no quadro
  if (!trocaIlha.ativa || !trocaIlha.abrindo) {
    // Reabrir no meio do fechamento segue da largura em que ela esta.
    double frac = trocaIlha.ativa ? f05_ilha_caixa_frac(&trocaIlha) : 0.0, t = 0.0;
    f05_ilha_iniciar_abrir(&trocaIlha, trocaReduzida());
    if (!trocaIlha.reduzido) while (t < trocaIlha.dur_ms && f05_ilha_abrir(t) < frac) t += 4.0;
    trocaIlha.t_ms = t;
  }
  troca = *n;
  trocaPedida = 1;
  trocaPasso();
  trocaDesenhar(a);
}
// Uma vez por quadro, depois dos dois: sem pedido, a ilha volta a capsula.
void aovivo_troca_fechar(float a) {
  if (trocaPedida) { trocaPedida = 0; return; }
  if (!trocaIlha.ativa) return;
  // O player fechou com a ilha aberta: nao encolher a de outra sessao.
  if (trocaTic && SDL_GetTicks() - trocaTic > 1000u) { trocaIlha.ativa = 0; return; }
  if (trocaIlha.abrindo) f05_ilha_iniciar_fechar(&trocaIlha, trocaReduzida());
  trocaPasso();
  if (trocaIlha.ativa) trocaDesenhar(a);
}
void aovivo_banner_desenhar(const AoVivoBanner *b, float a) {
  AvTroca n;
  if (!b) return;
  memset(&n, 0, sizeof n);
  n.zap = n.achou = 1; n.numero = b->numero; n.salto = b->salto;
  snprintf(n.nome, sizeof n.nome, "%s", b->nome && b->nome[0] ? b->nome : "Canal");
  snprintf(n.logo, sizeof n.logo, "%s", b->logo ? b->logo : "");
  snprintf(n.agora, sizeof n.agora, "%s", b->agoraTit ? b->agoraTit : "");
  trocaPedir(&n, a);
}
void aovivo_numero_desenhar(const char *digitos, const char *nome, const char *fonte, float a) {
  AvTroca n;
  size_t u = 0;
  if (!digitos || !digitos[0]) return;
  memset(&n, 0, sizeof n);
  for (; *digitos && u + 1 < sizeof n.dig; digitos++) if (*digitos != ' ') n.dig[u++] = *digitos;
  // nome "" = os digitos ainda podem virar um canal: disco neutro, sem frase.
  n.achou = nome && nome[0];
  n.resta = numResta;
  if (!nome) snprintf(n.nome, sizeof n.nome, "%s", i18n("Nenhum canal com esse número"));
  else if (n.achou && fonte && fonte[0]) snprintf(n.nome, sizeof n.nome, "%s  \xc2\xb7  %s", nome, fonte);
  else snprintf(n.nome, sizeof n.nome, "%s", nome);
  if (n.achou) snprintf(n.logo, sizeof n.logo, "%s", numLogo);
  trocaPedir(&n, a);
}

// O CANAL NAO ABRIU: a ilha modal (a mesma do erro de filme), com o canal no
// kicker, a frase, o motivo do Xtream e as acoes que o texto cita — Recarregar,
// Fonte, Guia — e a dica de CH+/CH-. player.c leva o foco (aovivo_erro_foco).
// Botao do erro: repouso na tecla neutra e foco no papel claro com tinta escura,
// como a fileira do OSD (D-05/D-06).
static float botaoErro(float x, float y, const char *rot, const char *ic, float f, float a) {
  float cor[3];
  // Largura no peso do foco: a fileira nao anda quando o foco troca.
  float w = 24.0f + 20.0f + 10.0f + (float)txt_linha(txt_papel_vod(22, 700), rot, 0, 0, 0, 255).w + 28.0f;
  TxtLinha l = txt_linha(txt_papel_vod(22, f > 0.5f ? 700 : 500), rot, 255, 255, 255, 255);
  GfxRect r = { x, y, w, 60.0f };
  unsigned tecla = ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY;
  if (f < 0.995f) gfx_cor(r, 0.5f, GFX_TOK_RGB(tecla), GFX_TOK_A(tecla) * a * (1.0f - f));
  focoBotaoAv(r, f, a, cor);
  { float cx = x + (w - (30.0f + (float)l.w)) * 0.5f;
    gfx_icone((GfxRect){ cx, y + 20.0f, 20.0f, 20.0f }, ic, cor[0], cor[1], cor[2], a);
    txt_desenhar_tom(l, cx + 30.0f, y + (60.0f - (float)l.h) * 0.5f, cor[0], cor[1], cor[2], a); }
  return w;
}
static int erroFoco;
void aovivo_erro_foco(int foco) { erroFoco = foco; }
static void aovivo_erro_desenharCorpo_(const char *nome, const char *logo, const char *titulo,
                          const char *dica, float a);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void aovivo_erro_desenhar(const char *nome, const char *logo, const char *titulo,
                          const char *dica, float a) {
  ESCALA_INI();
  aovivo_erro_desenharCorpo_(nome, logo, titulo, dica, a);
  ESCALA_FIM();
}
static void aovivo_erro_desenharCorpo_(const char *nome, const char *logo, const char *titulo,
                          const char *dica, float a) {
  const float w = telefoneui_largura(960.0f, NV_TELA_W, 48.0f), pad = 44.0f, tw = w - 2.0f * pad;
  const char *tit = titulo && titulo[0] ? titulo : "Não foi possível abrir a fonte";
  const char *dc = dica && dica[0] ? dica : "Abra Fontes para escolher outra opção ou recarregar.";
  const char *rot[3] = { titulo && !strcmp(titulo, i18n("Esta linha está em uso em outra tela")) ? "Tentar de novo" : "Recarregar", "Fonte", "Guia" };
  static const char *ic[3] = { "aj_rotate-ccw", "aj_layers", "aj_layout-list" };
  float x = (NV_TELA_W - w) * 0.5f, y = 290.0f, h, hTit, hDica, yy, lead;
  erroFocoAlvo = erroFoco;
  erroTic();
  int i;
  if (a <= 0.004f) return;
  lead = (float)txt_linha(TXT_ILHA_PERGUNTA, "Ag", 0, 0, 0, 255).h + 7.0f;
  hTit = txt_bloco_corta(TXT_ILHA_PERGUNTA, tit, 0, 0, 0, -1.0f, 0.0f, tw, lead, 0.0f, 2);
  hDica = txt_bloco_corta(txt_papel_vod(22, 400), dc, 0, 0, 0, -1.0f, 0.0f, tw, 30.0f, 0.0f, 2);
  h = pad + 38.0f + 8.0f + hTit + 14.0f + hDica + 34.0f + 60.0f + 22.0f + 30.0f + pad;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    const float bh = 88, gap = 12, bw = (tw - 2 * gap) / 3;
    const int ac[3] = {AV_B_RECARREGAR, AV_B_FONTE, AV_B_GUIA};
    int pont = toqueAcao && a > .99f;
    h = pad + 38 + 8 + hTit + 14 + hDica + 28 + bh + pad;
    y = fmaxf(24, (NV_TELA_H - h) * .5f);
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, .031f, .035f, .043f, a);
    plrui_material((GfxRect){x, y, w, h}, 36, 1, a);
    if (pont) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
    }
    yy = y + pad;
    caixaLogo(logo, nome, (GfxRect){x + pad, yy, 66, 38}, a);
    TxtLinha nm = txt_linha_corta(TXT_G18R, nome && nome[0] ? nome : "Canal", 243, 242, 239, 150, tw - 80);
    txt_desenhar_alpha(nm, x + pad + 80, yy + (38 - nm.h) * .5f, a);
    yy += 46;
    txt_bloco_corta(TXT_ILHA_PERGUNTA, tit, 243, 242, 239, x + pad, yy, tw, lead, a, 2);
    yy += hTit + 14;
    txt_bloco_corta(TXT_ILHA_TEXTO, dc, 243, 242, 239, x + pad, yy, tw, 30, a * .62f, 2);
    yy += hDica + 28;
    for (i = 0; i < 3; i++) {
      GfxRect r = {x + pad + i * (bw + gap), yy, bw, bh};
      float f = erroFocoA[i];
      int cor = f > 0.5f ? plrui_tinta() : 230;
      if (f > 0.005f) plrui_pilula_foco(r, a * f);
      if (f < 0.995f) plrui_disco_osd(r, a * (1.0f - f));
      float th = txt_bloco_corta(TXT_G21B, rot[i], cor, cor, cor, -1, 0, bw - 24, 24, 0, 3);
      txt_bloco_corta(TXT_G21B, rot[i], cor, cor, cor, r.x + 12, yy + (bh - th) * .5f, bw - 24, 24, a, 3);
      if (pont) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, toqueErro, ac[i], toqueQuadro);
    }
    return;
  }
#endif
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  { GfxRect painel = { x, y, w, h };
    const float gp[2] = { 0.0f, 1.0f };
    const unsigned ga = (unsigned)((ajustes_vidro() ? 0.96f : 1.0f) * a * 255.0f + 0.5f);
    const unsigned gc[2] = { (NV_C_HOME21_C_212636 & ~255u) | ga, (NV_C_HOME21_C_14171D & ~255u) | ga };
    int semAro = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    plrui_material(painel, (float)NV_R_PANEL_LG, 1, a);
    gfx_vidro_sem_aro = semAro;
    gfx_degrade(painel, (float)NV_R_PANEL_LG, 0, 2, gp, gc); }
  yy = y + pad;
  caixaLogo(logo, nome, (GfxRect){ x + pad, yy, 66.0f, 38.0f }, a);
  { TxtLinha nm = txt_linha_corta_bruta(txt_papel_vod(18, 500), nome && nome[0] ? nome : "Canal",
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw - 80.0f);
    txt_desenhar_alpha(nm, x + pad + 80.0f, yy + (38.0f - (float)nm.h) * 0.5f, a * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66))); }
  yy += 38.0f + 8.0f;
  txt_bloco_corta(TXT_ILHA_PERGUNTA, tit, GFX_TOK_BYTES(NV_C_GLASS_FG), x + pad, yy, tw, lead, a, 2);
  yy += hTit + 14.0f;
  txt_bloco_corta(txt_papel_vod(22, 400), dc, GFX_TOK_BYTES(NV_C_GLASS_FG), x + pad, yy, tw, 30.0f, a * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)), 2);
  yy += hDica + 34.0f;
  { float bx = x + pad;
    for (i = 0; i < 3; i++) bx += botaoErro(bx, yy, i18n(rot[i]), ic[i], erroFocoA[i], a) + 12.0f; }
  yy += 60.0f + 22.0f;
  { const char *k[2] = { "CH+", "CH\xe2\x88\x92" }, *r[2] = { "Próximo canal", "Canal anterior" };
    plrui_dicas(k, r, 2, x + pad, yy + 15.0f, 0, a); }
}

