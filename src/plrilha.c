// A ilha do relogio dentro do player — ver plrilha.h.
//
// CUSTO, a mesma regra da ilha.c: uma sombra do tamanho da ilha, o miolo, a
// luz de canto, o texto do cabecalho e o corpo de quem pediu. Nada de tela
// cheia.
#include "central.h"
#include "f05_mov.h"
#include "guialembrete.h"
#include "horafmt.h"
#include "plrilha.h"
#include "player.h"
#include "ilha.h"
#include "tela21.h"
#include "plrui.h"
#include "plracao.h"
#include "plrcurva.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "layout.h"
#include "relogiocap.h"
#include "menu.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "text.h"
#include "relogiofim.h"
#include "desempenho.h"
#include "velocidade.h"
#include "ponteiro.h"
#include "juntosui.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// A mola da ilha (ilha.c, ILHA_MOLA_W/Z; o Spotlight usa a mesma, SP_MOLA).
#define MOLA_W NV_MOTION_ISLAND_PILL_W
#define MOLA_Z NV_MOTION_ISLAND_PILL_Z
// A capsula e a de relogiocap.h (topo 35, 56 de alto); a folha que nasce dela tem
// o topo em 31 e a linha da hora em 64. A borda direita e 1872 nas duas.
// Margem e topo sao da tela REAL: a folha fica alinhada a capsula de ilha.c em
// qualquer Tamanho da interface.
#define X_ESQ   ((float)NV_SP_TV_SAFE / gfx_escala_txt())
#define CAB_H   64.0f
#define PIL_H   REL_H
// O topo da caixa de altura `h`: a linha da hora fica em REL_YC da capsula a folha.
#define CAIXA_TOPO(h) (REL_TOPO / gfx_escala_txt() + REL_H * 0.5f - anim_clamp((h) * 0.5f, PIL_H * 0.5f, CAB_H * 0.5f))
_Static_assert((int)(REL_YC - CAB_H * 0.5f) == MODAL21_FOLHA_TOPO_PX, "folha fora da linha da capsula");
#define PIL_MIN_W REL_W              // a capsula do relogio, a mesma do app (relogiocap.h)
#define PIL_AVATAR_D REL_AV
#define PIL_AVATAR_PAD_D REL_PAD
#define PIL_AVATAR_GAP REL_GAP
#define RAIO_CORPO 36.0f
// A frase do aviso no player: mais larga que a da ilha de fora (760), porque
// os avisos de fonte do player sao frases inteiras e nao ha nada ao lado.
#define PLR_TEXTO_MAX 1300.0f
// Painel superior largo (1776 px): acima de 840 px a ancora vai da direita
// (1872) para o centro; em 1776 px ele fica simetrico em x = 72..1848.
#define PAINEL_CENTRO_W0 840.0f
#define PAINEL_CENTRO_W1 1776.0f

static PlrIlhaPedido ped, ult;      // o deste quadro e o ultimo com corpo
static int temPed, temUlt, escondida, suprimida, cederRelogio;
static char pedTexto[200], pedDir[80], pedIcone[32];
static char ultTexto[200], ultDir[80], ultIcone[32];
static float relA, relAntes, p0RelA;          // opacidade do OSD e do estado limpo P0
static double falta = -1.0;
// #202: a velocidade da reproducao (centesimos); fora de 1x vai na pilula,
// depois do "termina as", no acento.
static int velCent = VEL_NORMAL;
static float W, vW, H, vH, A, corpoA, textoA = 1.0f;
static GfxRect ultRect;
// Estados das passagens M6 (folha), M11a (pergunta) e M12a (aviso); ver cada funcao.
static struct { int on, abre, trocando; float deW, deH, paraW, paraH, t, dur; } fol;
static struct { int on, abre, daPilula; GfxRect origem, de, r; float t, dur, deRaio, raio, deC; } per;
static GfxRect pilVista;
static int pilVistaOk;
static struct { int on, antes; float t, deW; } vol;
static int ultOk;
static AnimRelogio ultQuadro;
static int dir;
// MEDIDOR DE DESEMPENHO (desempenho.h): so na pilula da HORA sozinha (sem
// pedido nem corpo saindo). dsP = a forma deste quadro; dsA = o corpo dele.
static int dsP;
static float dsA;

// M12a pill morph state (pill-only transitions without body):
// expand 320 ms expo-out, collapse 180 ms ease-in; reduced = instant width + 120 ms crossfade.
typedef struct {
  int ativa;
  char texto[200], icone[32], fim[RELOGIO_FIM_MAX];
  PlrIlhaCorpo linha;
  float linhaW;
  void *u;
  int corIcone, respira, pontos, ponto, velCent;
  // F11-31 (P12): Assistir Juntos unificado na unica Ilha ixXfD (avatares V/R/B + "Sala · N").
  int salaAtiva, salaNVis;
  char salaRotulo[32];
  char salaInic[3][8];
  unsigned salaCores[3];
  int salaOnline[3];
} PlrPilConteudo;

#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
#ifndef NV_JUNTOSUI_ILHA_RESUMO_WEAK
#define NV_JUNTOSUI_ILHA_RESUMO_WEAK
__attribute__((weak)) int juntosui_ilha_resumo(JuntosIlhaResumo *out) {
  if (out) memset(out, 0, sizeof *out);
  return 0;
}
#endif
#ifndef NV_F10_PLRILHA_SUPRIME_WEAK
#define NV_F10_PLRILHA_SUPRIME_WEAK
__attribute__((weak)) int juntosui_suprime_plrilha_player(void) { return 0; }
#endif
#ifndef NV_F10_PLRILHA_ANEL_WEAK
#define NV_F10_PLRILHA_ANEL_WEAK
__attribute__((weak)) double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut) {
  (void)agoraMs;
  if (alphaOut) *alphaOut = 0.0;
  return 0.0;
}
#endif
#endif

static PlrPilConteudo pilAtual, pilSaindo;
static int pilMorphAtivo, pilMorphExpande, pilMorphReduzido;
static float pilMorphT, pilMorphDur, pilMorphDeW, pilMorphParaW;
static float pilFadeEntra = 1.0f, pilFadeSai = 0.0f;
/* E-08 / T10-PAAPc: ancora limpa do player ao vivo (1682, 35, 182, 58) e
 * supressao coordenada durante o lembrete E-04 para manter relogio unico. */
static int plrilhaLiveGlemEraAtivo;
static float plrilhaLiveGlemFechaMs;

#ifdef NV_SHOT_HOOKS
static time_t horaFixa;
void plrilha_shot_hora(time_t t) { horaFixa = t; }
static GfxRect shotCentro;
int plrilha_shot_centro(GfxRect *r) { *r = shotCentro; return r->w > 0; }
static float shotTxtX, shotFimX;
static int shotTemFim;
void plrilha_shot_linha(float *t, float *f, int *tf) { *t = shotTxtX; *f = shotFimX; *tf = shotTemFim; }
void plrilha_shot_reset(void) {
  temPed = temUlt = escondida = suprimida = cederRelogio = 0;
  relA = relAntes = p0RelA = 0.0f; falta = -1.0; velCent = VEL_NORMAL;
  W = vW = H = vH = A = corpoA = 0.0f; textoA = 1.0f;
  ultOk = 0; ultQuadro.ms = 0;
  memset(&pilAtual, 0, sizeof pilAtual);
  memset(&pilSaindo, 0, sizeof pilSaindo);
  pilMorphAtivo = 0; pilFadeEntra = 1.0f; pilFadeSai = 0.0f;
  memset(&fol, 0, sizeof fol); memset(&vol, 0, sizeof vol); memset(&per, 0, sizeof per); pilVistaOk = 0;
  plrilhaLiveGlemEraAtivo = 0; plrilhaLiveGlemFechaMs = 0.0f;
}
#endif

// MOLA CRITICAMENTE AMORTECIDA (Z = 1): a da ilha (MOLA_Z) e subamortecida e
// estoura a largura-alvo das folhas/perguntas (652/658/864/1807 px em vez de
// 640/760/840/1776). Com Z = 1 a largura chega ao alvo sem cruzar, e o clamp
// final crava o valor exato (nenhum quadro passa do alvo, nem de leve).
#define MOLA_Z_FIRME 1.0f
static float molaFirme(float *v, float x, float alvo, float dt) {
  float ini = x - alvo;
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) { *v = 0.0f; return alvo; }
  x = anim_mola_ilha(v, x, alvo, dt, MOLA_W, MOLA_Z_FIRME);
  if (ini * (x - alvo) < 0.0f || (fabsf(x - alvo) < 0.05f && fabsf(*v) < 0.5f)) { *v = 0.0f; return alvo; }
  return x;
}

static void copiar(PlrIlhaPedido *d, const PlrIlhaPedido *s, char *t, char *dr, char *ic) {
  *d = *s;
  snprintf(t, 200, "%s", s->texto ? s->texto : "");
  snprintf(dr, 80, "%s", s->direita ? s->direita : "");
  snprintf(ic, 32, "%s", s->icone ? s->icone : "");
  d->texto = t[0] ? t : NULL;
  d->direita = dr[0] ? dr : NULL;
  d->icone = ic[0] ? ic : NULL;
}

// CARTAO CENTRAL (dono, 03/10: "ao abrir o filme pode deixar o componente de
// opening source no meio da tela, centralizado, mesmo sem o relogio"): o
// pedido com `centro` nao passa pela ilha do canto. Vira um cartao no mesmo
// material, so com o corpo, no centro, que entra e sai por alfa.
static PlrIlhaPedido cen, cenUlt;
static char cenT[200], cenD[80], cenI[32], cenUT[200], cenUD[80], cenUI[32];
static int temCen;
static float cenA, cenCorpoA, cenW, cenH, cenVW, cenVH;
static AnimRelogio cenQuadro;
int plrilha_centro_visivel(void) { return cenA >= .01f || temCen; }
// Quanto a pilula da HORA segura depois que um corpo com `voltaRelogio` acaba,
// antes de encolher e sair (o corpo vira o relogio e ai some).
#define HORA_SEGURA_MS 800u
static Uint32 horaAte;
static int prevVolta;
static int baixaVisivel;
int plrilha_baixa_visivel(void) { return baixaVisivel; }

// O tom do aviso na regra unica da ilha (player.h, PLR_TOM_*).
static int pedeOlhar(int tom) { return tom == 1 || tom == 3; }
static void corDoTom(int tom, float *r, float *g, float *b) {
  unsigned c = tom == 1 ? NV_C_PRESSURE_WARN : tom == 3 ? NV_C_PRESSURE_CRIT : tom == 4 ? NV_C_PRESSURE_OK : NV_C_GLASS_FG;
  if (tom == 2) { ajustes_acento(r, g, b); return; }
  *r = GFX_TOK_R(c); *g = GFX_TOK_G(c); *b = GFX_TOK_B(c);
}

void plrilha_pedir(const PlrIlhaPedido *p) {
  if (p->centro && p->w > 0.0f && p->h > 0.0f) {
    copiar(&cen, p, cenT, cenD, cenI);
    temCen = 1;
    if (p->modal && temPed && ped.baixa) temPed = 0;
    return;
  }
  // The opening guide yields to centered modals, panels and amber warnings, in either order.
  // Ordinary notices wait behind its body, like notices behind other panels.
  if (p->baixa && temCen && cen.modal) return;
  if (p->baixa && temPed && (ped.w > 0.0f || pedeOlhar(ped.corIcone))) return;
  if (temPed && ped.baixa && (p->w > 0.0f || pedeOlhar(p->corIcone))) temPed = 0;
  // Quem tem corpo vence quem e so aviso: a lista aberta nao vira toast.
  if (temPed && ped.w > 0.0f && p->w <= 0.0f) return;
  copiar(&ped, p, pedTexto, pedDir, pedIcone);
  temPed = 1;
}

void plrilha_relogio(float a, double f) {
  if (a <= 0.0f) {
    falta = f;
    return;
  }
  if (f >= 0.0 || relA <= 0.0f) falta = f;
  if (a > relA) relA = a;
}

static int fimTexto(char *out, size_t n, int maiuscula) {
  time_t t;
  if (!out || !n) return 0;
  out[0] = 0;
  if (falta < 0.0) return 0;
  t = time(NULL);
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  if (maiuscula) relogio_fim(out, n, t, falta);
  else relogio_fim_ilha(out, n, t, falta);
  return out[0] != 0;
}
int plrilha_fim_atual(char *out, size_t n) { return fimTexto(out, n, 0); }
int plrilha_fim_capsula(char *out, size_t n) { return fimTexto(out, n, 1); }

void plrilha_relogio_p0(float a) {
  if (a > p0RelA) p0RelA = a;
}

void plrilha_suprimir_quadro(void) { suprimida = 1; }
static GfxRect nasce;
static int nasceHora;   // quem volta ja desenhava a hora da capsula
static int pilNasce;    // e o conteudo da capsula: entra pronto, sem morph
void plrilha_nascer_de(GfxRect r) { nasce = r; nasceHora = 0; }
void plrilha_nascer_com_hora(GfxRect r) { nasce = r; nasceHora = 1; }
void plrilha_ceder_relogio(void) { cederRelogio = 1; }

void plrilha_velocidade(int cent) { velCent = cent > 0 ? cent : VEL_NORMAL; }

static char titulo[256];
void plrilha_titulo(const char *t) { snprintf(titulo, sizeof titulo, "%s", t ? t : ""); }

// Sem pedido com corpo NO QUADRO o ultimo nao vale mais (ver plrilha_desenhar):
// quem esconde a ilha antes dos pedidos (estatisticas) impediria ate a troca
// de um corpo pelo outro — a ilha nova nasceria com o cabecalho dela sobre o
// corpo antigo um quadro inteiro.
void plrilha_esconder(void) { escondida = 1; temUlt = 0; corpoA = 0.0f; }

int plrilha_relogio_no_ar(void) { return relAntes > 0.01f; }

int plrilha_direita(void) {
  return 1;   // sempre a direita (dono, 03/10)
}

int plrilha_rect(GfxRect *r) { if (ultOk && r) *r = ultRect; return ultOk; }
float plrilha_corpo_alfa(void) { return temUlt ? corpoA : 0.0f; }

// --- a linha da pilula ------------------------------------------------------------
typedef struct {
  TxtLinha txt, hora, fim, dir, vel;
  float w;                 // largura do conteudo (sem o recuo)
  float ds;                // o trecho do medidor na linha (0 = nada)
  float dsEsq;             // TV: ate onde ele abre quando ha corpo embaixo
  int temIcone, temTxt, temFim, temVel;
  float daPil;   // 1 = o cabecalho ainda e a capsula (hora grande, sem titulo); 0 = e o da folha
} Linha;

void plrilha_hora_atual(char *h, size_t n) {
  time_t t = time(NULL);
  struct tm lt;
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  if (!h || n == 0) return;
  localtime_r(&t, &lt);
  hora_tela(h, n, &lt);
}

// A hora da capsula: 28/700 na TV (VMxv6, XfFd3), o mesmo corpo da pilula de
// fora do player. Em 21 e em 24 ela ficava pequena a distancia.
static TxtEstilo horaEst(void) { return layout_tv_ativo() ? rel_estilo() : TXT_ILHA_NOME; }

static void horaAgora(char *h, size_t n, char *fim, size_t nf, int maiuscula) {
  time_t t = time(NULL);
  struct tm lt;
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  localtime_r(&t, &lt);
  hora_tela(h, n, &lt);
  if (fim && nf > 0) {
    fim[0] = 0;
    if (falta >= 0.0) {
      if (maiuscula) relogio_fim(fim, nf, t, falta);
      else relogio_fim_ilha(fim, nf, t, falta);
    }
  }
}

// O trecho esquerdo da capsula (F11-06, F11-06b, F11-07): icone de 24, vao de 14
// ate o texto e o filete entre o texto e "Termina as".
// A linha da pilula e a do app (ilha.c: ICONE, VAO e o corpo do aviso).
#define D21_ICONE     28.0f
#define D21_ICONE_VAO 12.0f
#define D21_TXT       TXT_PAPEL_BODY_L
#define D21_SEP_VAO   15.0f
// A tinta do "Termina as" e so da hora: mexer nela nao toca no texto dos botoes.
#define HORA_FIM_A    GFX_TOK_A(NV_C_GLASS_FG_66)
#define D21_SALA_VAO  10.0f
static float montar(const PlrIlhaPedido *p, Linha *L, int modoD21) {
  char h[16], fim[RELOGIO_FIM_MAX];
  float w = 0.0f;
  memset(L, 0, sizeof *L);
  horaAgora(h, sizeof h, fim, sizeof fim, modoD21);
  L->temIcone = p && p->icone;
  L->temTxt = p && p->texto;
  L->temFim = (!p || !p->semFim) && fim[0];
  L->hora = txt_linha(horaEst(), h,
                      GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  if (L->temIcone) w += modoD21 ? D21_ICONE + D21_ICONE_VAO : 24.0f + 12.0f;
  if (p && p->respira) w += 10.0f + 14.0f;
  if (L->temTxt) {
    TxtEstilo est = modoD21 ? D21_TXT : (p->tituloLeve ? PLR_TIT_ESTILO : TXT_ILHA_NOME);
    if ((p->tituloP5c || p->folha) && !modoD21) est = TXT_PAPEL_TITLE;
    if (p->tituloLeve && !p->folha && !modoD21)
      L->txt = txt_linha_corta(est, p->texto, PLR_TIT_R, PLR_TIT_G, PLR_TIT_B, 255, PLR_TEXTO_MAX);
    else
      L->txt = txt_linha_corta(est, p->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PLR_TEXTO_MAX);
    w += (float)L->txt.w + (modoD21 ? 0.0f : 12.0f);
  }
  if (p && p->pontos > 0) w += (modoD21 ? 12.0f : 4.0f) + p->pontos * 8.0f + (p->pontos - 1) * 7.0f + (modoD21 ? 0.0f : 12.0f);
  if (!modoD21 && (L->temTxt || (p && p->pontos > 0))) w += 1.0f + 12.0f;
  w += (float)L->hora.w;
  if (L->temFim) {
    L->fim = txt_linha(modoD21 ? D21_TXT : TXT_G19M, fim, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    w += (modoD21 ? 20.0f : 12.0f + 1.0f + 12.0f) + (float)L->fim.w;
  }
  if (velCent != VEL_NORMAL) {
    char v[16];
    float ar, ag, ab;
    vel_rotulo(v, sizeof v, velCent);
    plrui_decimal(v);
    ajustes_acento(&ar, &ag, &ab);
    L->vel = txt_linha(modoD21 ? D21_TXT : TXT_G19M, v,
                       (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    L->temVel = 1;
    w += (modoD21 ? 16.0f : 12.0f + 1.0f + 12.0f) + (float)L->vel.w;
  }
  if (p && p->direita) L->dir = p->cabFontes && p->w > 400.0f ? txt_linha_corta(TXT_PAPEL_TITLE, p->direita, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, p->w - 210.0f)
                                                 : txt_linha(p->cabFontes ? TXT_PAPEL_TITLE : TXT_G19M, p->direita, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  L->ds = dsP ? desempenho_linha_w(dsP) : 0.0f;
  w += L->ds;
  L->w = w;
  return w;
}

// So a sala antes do "Termina as": o filete fica entre os dois (F11-31).
static int soSalaD21(const PlrPilConteudo *c) {
  return c->salaAtiva && c->salaNVis > 0 && c->salaRotulo[0] && !c->icone[0] && !c->respira &&
         !c->texto[0] && c->pontos <= 0 && c->velCent == VEL_NORMAL;
}

static float larguraEsquerdaD21(const PlrPilConteudo *c) {
  float w = 0.0f;
  if (!c || !c->ativa) return 0.0f;
  if (c->linha) return c->linhaW;
  if (c->salaAtiva && c->salaNVis > 0) {
    float avD = 28.0f, avPasso = 20.0f;
    w += avD + (float)(c->salaNVis - 1) * avPasso;
    if (c->salaRotulo[0]) {
      w += 10.0f + (float)txt_largura(TXT_PAPEL_CAPTION_STRONG, c->salaRotulo);
    }
  }
  if (c->icone[0]) {
    if (w > 0.0f) w += 14.0f;
    w += D21_ICONE + D21_ICONE_VAO;
  }
  if (c->respira) {
    // P3-4: com icone o vao de 12 px ja saiu depois dele; desenharEsquerdaD21
    // so soma os 14 px quando NAO ha icone — a largura tem de bater com isso.
    if (w > 0.0f && !c->icone[0]) w += 14.0f;
    w += 10.0f + 14.0f;
  }
  if (c->texto[0]) {
    float tw = (float)txt_largura(D21_TXT, c->texto);
    if (w > 0.0f && !c->icone[0] && !c->respira) w += 14.0f;
    w += tw > PLR_TEXTO_MAX ? PLR_TEXTO_MAX : tw;
  }
  if (c->pontos > 0) w += (c->texto[0] ? 14.0f : 0.0f) + c->pontos * 8.0f + (c->pontos - 1) * 7.0f;
  if (c->velCent != VEL_NORMAL) {
    char v[16];
    vel_rotulo(v, sizeof v, c->velCent);
    plrui_decimal(v);
    if (w > 0.0f) w += 14.0f;
    w += (float)txt_largura(D21_TXT, v);
  }
  if (c->fim[0]) {
    if (w > 0.0f) w += c->texto[0] ? D21_SEP_VAO * 2.0f + 1.0f :
                      soSalaD21(c) ? D21_SALA_VAO * 2.0f + 1.0f : 16.0f;
    w += (float)txt_largura(D21_TXT, c->fim);
  }
  return w;
}

static void capturarConteudoD21(const PlrIlhaPedido *p, int temEsquerdaOsd,
                                int compactoAnel, PlrPilConteudo *out) {
  char h[16], fim[RELOGIO_FIM_MAX];
  JuntosIlhaResumo jr;
  memset(out, 0, sizeof *out);
  horaAgora(h, sizeof h, fim, sizeof fim, 1);
  out->velCent = velCent;
  if (p && p->linha) {
    out->ativa = 1;
    out->linha = p->linha;
    out->linhaW = p->linhaW;
    out->u = p->u;
    return;
  }
  if (!compactoAnel && !(p && p->soHoraSala) && juntosui_ilha_resumo(&jr) && jr.ativo && jr.nVisiveis > 0) {
    int nv = jr.nVisiveis > 3 ? 3 : jr.nVisiveis;
    out->ativa = 1;
    out->salaAtiva = 1;
    out->salaNVis = nv;
    snprintf(out->salaRotulo, sizeof out->salaRotulo, "%s", jr.rotuloSala);
    for (int i = 0; i < nv; i++) {
      snprintf(out->salaInic[i], sizeof out->salaInic[i], "%s", jr.iniciais[i]);
      out->salaCores[i] = jr.cores[i];
      out->salaOnline[i] = jr.online[i];
    }
  }
  if (p && (p->icone || p->respira || p->texto || p->pontos > 0)) {
    out->ativa = 1;
    if (p->icone) snprintf(out->icone, sizeof out->icone, "%s", p->icone);
    out->corIcone = p->corIcone;
    out->respira = p->respira;
    if (p->texto) snprintf(out->texto, sizeof out->texto, "%s", p->texto);
    out->pontos = p->pontos;
    out->ponto = p->ponto;
    if (!p->semFim && fim[0]) snprintf(out->fim, sizeof out->fim, "%s", fim);
  } else if (temEsquerdaOsd && fim[0]) {
    out->ativa = 1;
    snprintf(out->fim, sizeof out->fim, "%s", fim);
  } else if (velCent != VEL_NORMAL && temEsquerdaOsd) {
    out->ativa = 1;
  }
}

static int conteudoD21Igual(const PlrPilConteudo *a, const PlrPilConteudo *b) {
  if (a->linha != b->linha || a->salaAtiva != b->salaAtiva || a->salaNVis != b->salaNVis ||
      strcmp(a->salaRotulo, b->salaRotulo) != 0)
    return 0;
  for (int i = 0; i < a->salaNVis; i++) {
    if (a->salaCores[i] != b->salaCores[i] || a->salaOnline[i] != b->salaOnline[i] ||
        strcmp(a->salaInic[i], b->salaInic[i]) != 0)
      return 0;
  }
  return a->ativa == b->ativa &&
         a->corIcone == b->corIcone &&
         a->respira == b->respira &&
         a->pontos == b->pontos &&
         a->ponto == b->ponto &&
         a->velCent == b->velCent &&
         strcmp(a->icone, b->icone) == 0 &&
         strcmp(a->texto, b->texto) == 0 &&
         strcmp(a->fim, b->fim) == 0;
}

// `borda`: a borda esquerda da capsula enquanto ela anda (canal ao vivo). Cada
// peca acende so quando ja esta coberta; sem isto a borda cortava letras.
static float cobreD21(float x, float borda) { return anim_clamp((x - borda + 4.0f) / 20.0f, 0.0f, 1.0f); }
static void desenharEsquerdaD21(const PlrPilConteudo *c, float xRight, float yc, float a, float borda) {
  float x;
  float lw = larguraEsquerdaD21(c);
  int desenhou = 0;
  if (!c || !c->ativa || lw <= 0.0f || a <= 0.004f) return;
  x = xRight - lw;
  if (c->linha) { c->linha((GfxRect){x, yc - 32, lw, 64}, a * cobreD21(x, borda), c->u); return; }
  if (c->salaAtiva && c->salaNVis > 0) {
    const float avD = 28.0f, avPasso = 20.0f;
    for (int i = 0; i < c->salaNVis; i++) {
      float ax = x + (float)i * avPasso;
      GfxRect av = { ax, yc - avD * 0.5f, avD, avD };
      unsigned cor = c->salaCores[i] ? c->salaCores[i] : NV_C_SENSE_BLUE;
      float av_a = a * cobreD21(ax, borda), oa = (c->salaOnline[i] ? 1.0f : 0.48f) * av_a;
      gfx_cor(av, 0.5f, GFX_TOK_RGB(cor), oa);
      gfx_anel(av, 0.5f, 1.5f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.75f * av_a);
      if (c->salaInic[i][0]) {
        TxtLinha li = txt_linha(TXT_G14B, c->salaInic[i], GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
        txt_desenhar_alpha(li, av.x + (av.w - (float)li.w) * 0.5f,
                           av.y + (av.h - (float)li.h) * 0.5f, oa);
      }
    }
    x += avD + (float)(c->salaNVis - 1) * avPasso;
    if (c->salaRotulo[0]) {
      TxtLinha ls = txt_linha(TXT_PAPEL_CAPTION_STRONG, c->salaRotulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      x += 10.0f;
      txt_desenhar_alpha(ls, x, yc - (float)ls.h * 0.5f, a * cobreD21(x, borda));
      x += (float)ls.w;
    }
    desenhou = 1;
  }
  if (c->icone[0]) {
    float cr, cg, cb;
    if (desenhou) x += 14.0f;
    corDoTom(c->corIcone, &cr, &cg, &cb);
    gfx_icone((GfxRect){ x, yc - D21_ICONE * 0.5f, D21_ICONE, D21_ICONE }, c->icone, cr, cg, cb, a * cobreD21(x, borda));
    x += D21_ICONE + D21_ICONE_VAO;
    desenhou = 1;
  }
  if (c->respira) {
    if (desenhou && !c->icone[0]) x += 14.0f;
    plrui_respira(x + 5.0f, yc, 10.0f, SDL_GetTicks(), a * cobreD21(x, borda));
    x += 10.0f + 14.0f;
    desenhou = 1;
  }
  if (c->texto[0]) {
    if (desenhou && !c->icone[0] && !c->respira) x += 14.0f;
    TxtLinha lt = txt_linha_corta(D21_TXT, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PLR_TEXTO_MAX);
#ifdef NV_SHOT_HOOKS
    shotTxtX = x;
#endif
    txt_desenhar_alpha(lt, x, yc - (float)lt.h * 0.5f, a * cobreD21(x, borda));
    x += (float)lt.w;
    desenhou = 1;
  }
  if (c->pontos > 0) {
    float ar, ag, ab;
    int i;
    ajustes_acento(&ar, &ag, &ab);
    if (c->texto[0]) x += 14.0f;
    for (i = 0; i < c->pontos; i++) {
      GfxRect d = { x, yc - 4.0f, 8.0f, 8.0f };
      if (i == c->ponto) gfx_cor(d, 0.5f, ar, ag, ab, a * cobreD21(x, borda));
      else gfx_cor(d, 0.5f, 1.0f, 1.0f, 1.0f, 0.25f * a * cobreD21(x, borda));
      x += 8.0f + 7.0f;
    }
    x -= 7.0f;
    desenhou = 1;
  }
  if (c->velCent != VEL_NORMAL) {
    char v[16];
    float ar, ag, ab;
    TxtLinha lv;
    vel_rotulo(v, sizeof v, c->velCent);
    plrui_decimal(v);
    ajustes_acento(&ar, &ag, &ab);
    if (desenhou) x += 14.0f;
    lv = txt_linha(D21_TXT, v, (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    txt_desenhar_alpha(lv, x, yc - (float)lv.h * 0.5f, a * cobreD21(x, borda));
    x += (float)lv.w;
    desenhou = 1;
  }
  if (c->fim[0]) {
    TxtLinha lf = txt_linha(D21_TXT, c->fim, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    if (c->texto[0]) {   // "Pausado | Termina as": o mesmo filete da hora (F11-07)
      gfx_cor((GfxRect){ x + D21_SEP_VAO, yc - 11.0f, 1.0f, 22.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
              fminf(1.0f, GFX_TOK_A(NV_C_GLASS_DIVIDER) * 1.8f) * a * cobreD21(x, borda));
      x += D21_SEP_VAO * 2.0f + 1.0f;
    } else if (soSalaD21(c)) {   // "Sala · 3 | Termina as" (F11-31)
      gfx_cor((GfxRect){ x + D21_SALA_VAO, yc - 11.0f, 1.0f, 22.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
              fminf(1.0f, GFX_TOK_A(NV_C_GLASS_DIVIDER) * 1.8f) * a * cobreD21(x, borda));
      x += D21_SALA_VAO * 2.0f + 1.0f;
    } else if (desenhou) x += 16.0f;
    txt_desenhar_alpha(lf, x, yc - (float)lf.h * 0.5f, a * plrui_apoio(HORA_FIM_A) * cobreD21(x, borda));
#ifdef NV_SHOT_HOOKS
    shotFimX = x + (float)lf.w;
    shotTemFim = 1;
#endif
  }
}

void plrilha_fim_desenhar(const char *fim, float vaga, float yc, float a) {
  PlrPilConteudo c;
  float sepX = vaga - PIL_AVATAR_GAP - 1.0f;
  if (!fim || !fim[0] || a <= 0.004f) return;
  memset(&c, 0, sizeof c);
  c.ativa = 1; c.velCent = VEL_NORMAL;
  snprintf(c.fim, sizeof c.fim, "%s", fim);
  gfx_cor((GfxRect){ sepX, yc - 11.0f, 1.0f, 22.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
          fminf(1.0f, GFX_TOK_A(NV_C_GLASS_DIVIDER) * 1.8f) * a);
  desenharEsquerdaD21(&c, sepX - PIL_AVATAR_GAP, yc, a, -1.0e9f);
}

// tOff/tK: o texto sai da linha (#205, `insetEsq`): ele desenha em x+tOff e
// abre mao do seu espaco na razao tK (1 = fora da linha; o resto encolhe para
// a direita, onde o relogio continua encostado).
// A capsula vira o cabecalho da folha (e volta) em 120 ms: a hora vai de um corpo
// ao outro encostada no avatar, o "Termina as" sai e o titulo entra.
static float cabK;
static char cabTitulo[160];
static float cabX, cabMs = 1000.0f, topoK, topoFolha;
static char cabAntes[160];
static PlrPilConteudo cabPil;
// O titulo espera o "Termina as" sair: na caixa ainda estreita os dois se cruzam.
static float cabTituloA(float k) { return anim_clamp((k - 0.3f) / 0.7f, 0.0f, 1.0f); }
static void horaCabecalho(float direita, float yc, float k, float a) {
  char h[16];
  horaAgora(h, sizeof h, NULL, 0, 1);
  TxtLinha g = txt_linha(horaEst(), h, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  TxtLinha m = txt_linha(TXT_HERO_META, h, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  plrTextoMorfa(g, m, k, direita - anim_mistura((float)g.w, (float)m.w, k), yc, 1, 1, 1, a);
}
static void desenharLinha(const PlrIlhaPedido *p, const Linha *L, float x, float yc, float a, float tOff, float tK) {
  float cr = 1, cg = 1, cb = 1;
  if (a < 0.01f) return;
  if (L->temIcone) {
    corDoTom(p->corIcone, &cr, &cg, &cb);
    gfx_icone((GfxRect){ x, yc - 12.0f, 24.0f, 24.0f }, p->icone, cr, cg, cb, a);
    x += 24.0f + 12.0f;
  }
  if (p && p->respira) {
    plrui_respira(x + 5.0f, yc, 10.0f, SDL_GetTicks(), a);
    x += 10.0f + 14.0f;
  }
  if (L->temTxt) {
    // Na folha a linha de base do titulo fica 3 px acima da da hora (F11-03).
    txt_desenhar_alpha(L->txt, x + tOff, yc - (float)L->txt.h * 0.5f - (p->folha || p->tituloP5c ? 3.0f : 0.0f),
                       a * cabTituloA(1.0f - L->daPil) * (p->folha ? anim_clamp((cabMs - 40.0f) / 120.0f, 0.0f, 1.0f) : 1.0f));
    if (p->folha && cabMs < 64.0f)
      txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, cabAntes, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PLR_TEXTO_MAX),
                         x + tOff, yc - (float)L->txt.h * 0.5f - 3.0f, a * (1.0f - (cabMs + 16.0f) / 80.0f));
#ifdef NV_SHOT_HOOKS
    shotTxtX = x + tOff;
#endif
    x += ((float)L->txt.w + 12.0f) * (1.0f - tK);
  }
  if (p && p->pontos > 0) {
    float ar, ag, ab;
    int i;
    ajustes_acento(&ar, &ag, &ab);
    x += 4.0f;
    for (i = 0; i < p->pontos; i++) {
      GfxRect d = { x, yc - 4.0f, 8.0f, 8.0f };
      if (i == p->ponto) gfx_cor(d, 0.5f, ar, ag, ab, a);
      else if (layout_tv_ativo()) gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_TEXT_MUTED), GFX_TOK_A(NV_C_TEXT_MUTED) * a);
      else gfx_cor(d, 0.5f, 1, 1, 1, 0.25f * a);
      x += 8.0f + 7.0f;
    }
    x += 12.0f - 7.0f;
  }
  if (L->temTxt || (p && p->pontos > 0)) {
    // O separador pertence ao texto: quando ele sai da linha (tK -> 1) o
    // separador sai junto, senao sobra um `|` orfao a esquerda do relogio.
    float ks = (p && p->pontos > 0) ? 1.0f : 1.0f - tK;
    if (ks > 0.01f) plrui_sep(x, yc, a * ks);
    x += (1.0f + 12.0f) * ks;
  }
  // NA TV a informacao vem antes e a hora fecha a linha, encostada no rosto:
  // medidor | velocidade | "Termina as" | hora (dono, 31/12/2026).
  if (layout_tv_ativo()) {
    // Virando folha, a capsula que sai ainda mostra a velocidade e o "Termina as".
    float ai = a * (1.0f - L->daPil);
    if (L->ds > 0.0f) { desempenho_linha_tv(dsP, L->dsEsq, x + L->ds, yc, a); x += L->ds; }
    if (L->temVel) {
      txt_desenhar_alpha(L->vel, x, yc - (float)L->vel.h * 0.5f + 1.0f, ai);
      x += (float)L->vel.w + 12.0f;
      plrui_sep(x, yc, ai);
      x += 1.0f + 12.0f;
    }
    if (L->temFim) {
      txt_desenhar_alpha(L->fim, x, yc - (float)L->fim.h * 0.5f + 1.0f, ai * plrui_apoio(HORA_FIM_A));
      x += (float)L->fim.w + 12.0f;
      plrui_sep(x, yc, ai);
      x += 1.0f + 12.0f;
    }
  }
  if (L->daPil > 0.0f) horaCabecalho(x + (float)L->hora.w, yc, 1.0f - L->daPil, a);
  else txt_desenhar_alpha(L->hora, x, yc - (float)L->hora.h * 0.5f, a);
  x += (float)L->hora.w;
  if (layout_tv_ativo()) {
#ifdef NV_SHOT_HOOKS
    shotFimX = x; shotTemFim = L->temFim;
#endif
    return;
  }
  if (L->temFim) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->fim, x, yc - (float)L->fim.h * 0.5f + 1.0f, a * plrui_apoio(HORA_FIM_A));
    x += (float)L->fim.w;
  }
  if (L->temVel) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->vel, x, yc - (float)L->vel.h * 0.5f + 1.0f, a);
    x += (float)L->vel.w;
  }
  if (L->ds > 0.0f) desempenho_linha(dsP, x, yc, a);
#ifdef NV_SHOT_HOOKS
  shotFimX = x; shotTemFim = L->temFim;
#endif
}

static void plrilha_desenharCorpo_(Uint32 agora);
#define CORPO_ENTRA     0.33f
#define CORPO_ENTRA_DUR 0.45f
// O CORPO NASCE DA PILULA (M6): a caixa abre em 320 ms expo-out, volta em 180 ms
// ease-in, e o miolo aparece quando a caixa ja tem 90% da forma (CORPO_ENTRA).
// Esperar 60% do TEMPO deixava o painel pronto e vazio por ~130 ms. Trocar de folha com a casca de pe
// anima so o que mudou, a partir do tamanho atual. Reduzido: a caixa nao se
// deforma; a folha inteira entra e sai em fade de 120 ms (`trocando` segura o
// tamanho velho ate o fade zerar).
static void formaDoCorpo(float wAntes, float hAntes, float alvoW, float alvoH, int corpo, float dt, int red) {
  float u, c;
  if (!layout_tv_ativo()) { memset(&fol, 0, sizeof fol); return; }
  if (red) {
    int era = fol.on;
    fol.on = corpo; fol.abre = 1; fol.dur = 1.0f; fol.t = 1.0f; fol.paraW = alvoW; fol.paraH = alvoH;
    if (era != corpo && wAntes > 0.0f) { if (corpo) A = 0.0f; else fol.trocando = 1; }
    if (fol.trocando && wAntes > 0.0f) { W = wAntes; H = hAntes; }
    return;
  }
  fol.trocando = 0;
  if (corpo) {
    if (!fol.on || !fol.abre || fabsf(alvoW - fol.paraW) > 0.5f || fabsf(alvoH - fol.paraH) > 0.5f) {
      fol.on = fol.abre = 1; fol.t = 0.0f; fol.dur = PLR_CURVA_ABRE_MS;
      fol.deW = wAntes > 0.0f ? wAntes : PIL_MIN_W; fol.deH = hAntes > 0.0f ? hAntes : PIL_H;
      fol.paraW = alvoW; fol.paraH = alvoH;
    }
  } else if (fol.on && fol.abre) {
    fol.abre = 0; fol.t = 0.0f; fol.dur = PLR_CURVA_FECHA_MS;
    fol.deW = wAntes; fol.deH = hAntes;
  }
  if (!fol.on) return;
  if (!fol.abre) { fol.paraW = alvoW; fol.paraH = alvoH; }
  fol.t = fminf(fol.t + dt * 1000.0f, fol.dur);
  u = fol.t / fol.dur;
  c = fol.abre ? modal21_curva_abrir(u) : modal21_curva_fechar(u);
  W = anim_mistura(fol.deW, fol.paraW, c);
  H = anim_mistura(fol.deH, fol.paraH, c);
  vW = vH = 0.0f;
  if (!fol.abre && u >= 1.0f) fol.on = 0;
}
// M11a: a PERGUNTA central (erro de fonte, Retomar) nasce da caixa da Ilha em
// 320 ms expo-out e volta para ela em 180 ms ease-in; corpo e botoes entram em
// CORPO_ENTRA. Interrompida, parte da caixa atual. Reduzido: fade no lugar.
static int perguntaDaIlha(const PlrIlhaPedido *p) {
  return p->modal == 1 && p->destino.w > 0.0f && layout_tv_ativo() && !player_eh_canal() &&
         !(anim_politica_reduzida || ajustes_animacoes_reduzidas());
}
static void perguntaMorph(int quer, float dt) {
  float u, c;
  if (quer && !per.on) {
    per.on = 1; per.abre = 0;
    per.daPilula = pilVistaOk;
    per.origem = per.r = pilVistaOk ? pilVista : modal21_p5_origem_padrao();
    per.raio = per.origem.h * 0.5f;
    cenA = per.daPilula ? 1.0f : 0.0f; cenCorpoA = 0.0f;
  }
  if (quer != per.abre) {
    per.abre = quer; per.t = 0.0f; per.dur = quer ? PLR_CURVA_ABRE_MS : PLR_CURVA_FECHA_MS;
    per.de = per.r; per.deRaio = per.raio; per.deC = cenCorpoA;
  }
  per.t = fminf(per.t + dt * 1000.0f, per.dur);
  u = per.t / per.dur;
  c = quer ? modal21_curva_abrir(u) : modal21_curva_fechar(u);
  { GfxRect para = quer ? cenUlt.destino : per.origem;
    per.r.x = anim_mistura(per.de.x, para.x, c); per.r.y = anim_mistura(per.de.y, para.y, c);
    per.r.w = anim_mistura(per.de.w, para.w, c); per.r.h = anim_mistura(per.de.h, para.h, c);
    per.raio = anim_mistura(per.deRaio, quer ? RAIO_CORPO : per.origem.h * 0.5f, c); }
  if (quer) {
    cenA = fmaxf(cenA, anim_clamp(u / 0.20f, 0.0f, 1.0f));   // sem a capsula no ar, a caixa acende no comeco
    cenCorpoA = fmaxf(per.deC, anim_clamp((u - CORPO_ENTRA) / CORPO_ENTRA_DUR, 0.0f, 1.0f));
  } else {
    cenA = fminf(cenA, 1.0f - anim_clamp((u - 0.60f) / 0.40f, 0.0f, 1.0f));
    cenCorpoA = per.deC * (1.0f - anim_clamp(u / 0.40f, 0.0f, 1.0f));
    if (u >= 1.0f) { cenA = 0.0f; per.on = 0; }
  }
  cenW = per.r.w; cenH = per.r.h; cenVW = cenVH = 0.0f;
}
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
static void cartaoCentro(Uint32 agora) {
  float dt = anim_passo_peca(&cenQuadro, agora, 0, 1.0f / 60.0f, 0.1f);
  int quer = temCen;
  if (temCen) copiar(&cenUlt, &cen, cenUT, cenUD, cenUI);
  int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  int morph = (quer || per.on) && perguntaDaIlha(&cenUlt);
  if (!morph) per.on = 0;
  if (!quer && !per.on) { pilVista = ultRect; pilVistaOk = ultOk && A > 0.5f && H <= CAB_H + 1.0f; }
  if (morph) perguntaMorph(quer, dt);
  else {
    // Reduzido: a caixa some no tamanho dela, sem encolher.
    float alvoW = quer || red ? cenUlt.w : PIL_H * 0.6f, alvoH = quer || red ? cenUlt.h : PIL_H * 0.6f;
    if (cenW <= 0.0f || red) { cenW = alvoW; cenH = alvoH; }
    cenW = molaFirme(&cenVW, cenW, alvoW, dt);
    cenH = molaFirme(&cenVH, cenH, alvoH, dt); }
  if (morph) {
    // perguntaMorph ja resolveu caixa e alfas
  } else if (red) {
    cenA = passoFadeReduzido(cenA, quer ? 1.0f : 0.0f, dt);
    cenCorpoA = cenA;
  } else {
    cenA = anim_mola(cenA, quer ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
    cenCorpoA = anim_mola(cenCorpoA, quer ? 1.0f : 0.0f, dt, quer ? NV_MOLA_TELA : NV_MOLA_DESFOCO);
  }
  temCen = 0;
#ifdef NV_SHOT_HOOKS
  shotCentro = (GfxRect){0};
#endif
  if (cenA < 0.01f) { cenA = cenCorpoA = 0.0f; cenW = cenH = 0.0f; cenVW = cenVH = 0.0f; return; }
  { const PlrIlhaPedido *c = &cenUlt;
    float w = cenW < 8.0f ? 8.0f : cenW, h = cenH < 8.0f ? 8.0f : cenH;
    GfxRect R = { (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
    GfxRect F = { (NV_TELA_W - c->w) * 0.5f, (NV_TELA_H - c->h) * 0.5f, c->w, c->h };
    if (c->destino.w > 0) {
      F = c->destino;
      R.x = F.x + (F.w - w) * .5f;
      R.y = F.y + (F.h - h) * .5f;
    }
#ifdef NV_SHOT_HOOKS
    shotCentro = R;
#endif
    if (c->topoPersonalizado > 0.0f) R.y = c->topoPersonalizado + (c->h - h) * 0.5f;
    if (c->ancoraTopo) F.y = R.y;
    float cresce = anim_clamp((h - PIL_H) / 120.0f, 0.0f, 1.0f);
    float raio = RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce);
    if (raio > h * 0.5f) raio = h * 0.5f;
    if (raio > w * 0.5f) raio = w * 0.5f;
    if (morph) {   // o corpo acompanha a caixa, sem escalar
      R = per.r; raio = per.raio;
      F.x = R.x + (R.w - F.w) * 0.5f; F.y = R.y;
#ifdef NV_SHOT_HOOKS
      shotCentro = R;
#endif
    }
    if (c->semContorno) t21_ilha_folha(R, raio, cenA);
    else if (c->video) plrui_material_video(R, raio, cenA);
    else plrui_material_s(R, raio, c->modal, cenA, c->semSombra);
    gfx_recorte(R.x, R.y, R.w, R.h);
    if (c->corpo && cenCorpoA > 0.01f) c->corpo(F, cenCorpoA * cenA, c->u);
    gfx_sem_recorte(); }
}

typedef struct { GfxRect r; float raioPx, a, leitura; int semSombra; } PlacaFolha;
static void placaFolha(void *v) {
  const PlacaFolha *d = v;
  plrui_folha_tampa(d->leitura);
  plrui_material_s(d->r, d->raioPx, 0, d->a, d->semSombra);
  plrui_folha_leitura(d->r, d->raioPx, d->leitura);
}

void plrilha_desenhar(Uint32 agora) {
  ESCALA_INI();
  plrilha_desenharCorpo_(agora);
  cartaoCentro(agora);
  ESCALA_FIM();
}

// M12a: o aviso que acaba sem OSD embaixo devolve a pilula a capsula em 180 ms
// ease-in e apaga no fim do caminho, em vez de sumir num quadro so.

static void plrilha_desenharCorpo_(Uint32 agora) {
  float dt = anim_passo_peca(&ultQuadro, agora, 0, 1.0f / 60.0f, 0.1f);
  const PlrIlhaPedido *p;
  PlrIlhaPedido vazio;
  Linha L;
  float alvoW, alvoH, pilH, x, conteudoW, cresce, wAntes, hAntes;
  int corpo, quer, voltando, d21Pilula, red, liveCanal, glemAtivo;
  PlrPilConteudo novoPil;
  red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  wAntes = W; hAntes = H;
  memset(&vazio, 0, sizeof vazio);
  dir = plrilha_direita();
  liveCanal = player_eh_canal();
  glemAtivo = glem_cartao_aberto();
  if (glemAtivo) {
    plrilhaLiveGlemEraAtivo = 1;
    plrilhaLiveGlemFechaMs = 0.0f;
  } else if (plrilhaLiveGlemEraAtivo) {
    plrilhaLiveGlemEraAtivo = 0;
    plrilhaLiveGlemFechaMs = red ? 0.0f : (float)F05_DUR_ILHA_FECHAR_MS;
  } else if (plrilhaLiveGlemFechaMs > 0.0f) {
    plrilhaLiveGlemFechaMs -= dt * 1000.0f;
    if (plrilhaLiveGlemFechaMs < 0.0f) plrilhaLiveGlemFechaMs = 0.0f;
  }
  if (liveCanal && (glemAtivo || plrilhaLiveGlemFechaMs > 0.0f)) suprimida = 1;

  if (temPed && ped.w > 0.0f) { copiar(&ult, &ped, ultTexto, ultDir, ultIcone); temUlt = 1; }
  else if (!corpoA) temUlt = 0;   // escondida neste quadro zerou o ultimo
  p = temPed ? &ped : &vazio;
  corpo = temPed && ped.w > 0.0f;
  if (prevVolta && !temPed && ajustes_relogio_ligado()) horaAte = agora + HORA_SEGURA_MS;
  prevVolta = temPed && ped.w > 0.0f && ped.voltaRelogio;
  if (temPed || !ajustes_relogio_ligado()) horaAte = 0;
  double ringA = 0.0;
  double ringFill = juntosui_anel_carga_player(0u, &ringA);
  int anelAtivo = (ringFill > 0.001 && ringA > 0.001);
  // Canal ao vivo segue a regra do filme: com os controles escondidos fica so o
  // video, sem relogio (dono, 23/12/2026; substitui o repouso ao vivo do Fluxo 05).
  quer = !escondida && (temPed || relA > 0.01f || p0RelA > 0.01f ||
                        anelAtivo ||
                        central_segurar_progresso(agora) > 0.0f ||
                        (horaAte && (int)(horaAte - agora) > 0));

  // M6: sem OSD embaixo a folha tambem VOLTA para a caixa da Ilha em 180 ms; a
  // pilula apaga no fim do caminho em vez de a folha sumir parada no meio.
  voltando = !quer && !red && !escondida && !corpo && fol.on;

  if (quer || red || escondida || suprimida || temCen || corpo || fol.on) vol.on = 0;
  else if (vol.antes && !vol.on && W > 0.0f) { vol.on = 1; vol.t = 0.0f; vol.deW = W; }
  vol.antes = temPed && !corpo && A > 0.5f;

  if (!temPed && temUlt && corpoA > 0.02f) p = &ult;
  dsP = p == &vazio && quer ? desempenho_forma() : DS_DESLIGADO;
  pilH = PIL_H;
  d21Pilula = !corpo && dsP == DS_DESLIGADO && !(p->insetEsq > 0.0f);

  { int folha = !d21Pilula && p->folha;
    const char *tit = p->insetEsq > 0.0f && p->texto ? p->texto : "";   // sem titulo aqui: ele e do corpo
    if (folha && cabK <= 0.0f) cabPil = pilAtual;
    cabK = anim_clamp(cabK + (folha ? dt : -dt) / 0.12f, 0.0f, 1.0f);
    if (folha && (red || hAntes <= 0.0f)) cabK = 1.0f;
    if (red && !folha) cabK = 0.0f;
    if (folha) {
      cabMs = fminf(1000.0f, cabMs + dt * 1000.0f);
      if (strcmp(cabTitulo, tit)) {   // outra pagina na mesma ilha: os titulos cruzam
        snprintf(cabAntes, sizeof cabAntes, "%s", cabTitulo);
        cabMs = hAntes > 0.0f && !red ? 0.0f : 1000.0f;
        snprintf(cabTitulo, sizeof cabTitulo, "%s", tit);
      }
      cabX = p->insetEsq;
    }
    // O topo proprio de uma pagina (e o recuo do cabecalho dela) chega andando.
    float quer = p->topoPersonalizado > 0.0f ? 1.0f : 0.0f;
    if (quer > 0.0f) topoFolha = p->topoPersonalizado;
    topoK = red || hAntes <= 0.0f ? quer : anim_mola(topoK, quer, dt, NV_MOLA_FOCO);
    if (fabsf(topoK - quer) < 0.004f) topoK = quer; }

  if (d21Pilula) {
    char hStr[16];
    float clockW, leftW;
    horaAgora(hStr, sizeof hStr, NULL, 0, 1);
    clockW = rel_vaga((float)txt_largura(horaEst(), hStr));
    // Keep P0 at REL_W with only clock + avatar unless OSD/toast supplies left content.
    capturarConteudoD21(temPed ? p : NULL, relA > 0.01f || (horaAte && (int)(horaAte - agora) > 0), anelAtivo, &novoPil);
    leftW = larguraEsquerdaD21(&novoPil);
    alvoW = (leftW > 0.0f ? 24.0f + leftW + 2.0f * PIL_AVATAR_GAP + 1.0f : REL_PAD) + clockW + 2.0f * PIL_AVATAR_GAP + 1.0f + PIL_AVATAR_D + PIL_AVATAR_PAD_D;
    if (alvoW < PIL_MIN_W) alvoW = PIL_MIN_W;
    if (liveCanal && novoPil.fim[0] && alvoW < PIL_MIN_W + 141.0f) alvoW = PIL_MIN_W + 141.0f;
    alvoH = PIL_H;

    // Nascida de uma folha que ja mostrava a capsula: o conteudo entra pronto.
    if (pilNasce && quer) {
      pilAtual = novoPil;
      memset(&pilSaindo, 0, sizeof pilSaindo);
      pilMorphAtivo = 0;
      pilFadeEntra = 1.0f;
      pilFadeSai = 0.0f;
      W = alvoW;
    }
    pilNasce = 0;
    if (!pilAtual.ativa && !novoPil.ativa && !pilMorphAtivo) {
      pilAtual = novoPil;
      pilFadeEntra = 1.0f;
      pilFadeSai = 0.0f;
    } else if (W <= 0.0f && !temPed && quer) {
      pilAtual = novoPil;   // o OSD traz a capsula inteira, so por alfa (M1)
      pilMorphAtivo = 0;
    } else if (!conteudoD21Igual(&pilAtual, &novoPil) && quer) {
      if (W > 0.0f) pilSaindo = pilAtual;
      else memset(&pilSaindo, 0, sizeof pilSaindo);
      pilAtual = novoPil;
      pilMorphDeW = W > 0.0f ? W : PIL_MIN_W;   // o aviso cresce da capsula de repouso (M12a)
      pilMorphParaW = alvoW;
      pilMorphExpande = alvoW >= pilMorphDeW;
      pilMorphT = 0.0f;
      pilMorphDur = red ? (float)NV_MOTION_FADE_REDUCED_MS : (pilMorphExpande ? 320.0f : 180.0f);
      pilMorphReduzido = red;
      pilMorphAtivo = 1;
    } else if (novoPil.linha && quer) {
      pilAtual = novoPil;
      if (pilMorphAtivo) pilMorphParaW = alvoW;
    }

    if (pilMorphAtivo && quer) {
      pilMorphT += dt * 1000.0f;
      float u = pilMorphDur > 0.0f ? anim_clamp(pilMorphT / pilMorphDur, 0.0f, 1.0f) : 1.0f;
      if (pilMorphReduzido) {
        W = pilMorphParaW;
        vW = 0.0f;
        pilFadeEntra = u;
        pilFadeSai = 1.0f - u;
      } else {
        float curva = pilMorphExpande ? modal21_curva_abrir(u) : modal21_curva_fechar(u);
        W = anim_mistura(pilMorphDeW, pilMorphParaW, curva);
        vW = 0.0f;
        // Fusao: o que sai ainda some quando o novo ja aparece; a capsula nunca fica vazia.
        pilFadeSai = 1.0f - anim_clamp(pilMorphT / 80.0f, 0.0f, 1.0f);
        pilFadeEntra = anim_clamp((pilMorphT - 60.0f) / fminf(160.0f, pilMorphDur - 60.0f), 0.0f, 1.0f);
      }
      if (u >= 1.0f) {
        pilMorphAtivo = 0;
        pilFadeEntra = 1.0f;
        pilFadeSai = 0.0f;
        memset(&pilSaindo, 0, sizeof pilSaindo);
        W = alvoW;
      }
      H = PIL_H;
      vH = 0.0f;
    } else if (vol.on) {
      float u;
      vol.t = fminf(vol.t + dt * 1000.0f, PLR_CURVA_FECHA_MS);
      u = vol.t / PLR_CURVA_FECHA_MS;
      W = anim_mistura(vol.deW, PIL_MIN_W, modal21_curva_fechar(u));
      H = PIL_H; vW = vH = 0.0f;
      pilMorphAtivo = 0; pilFadeSai = 0.0f;
      pilFadeEntra = 1.0f - anim_clamp(u / 0.40f, 0.0f, 1.0f);
    } else {
      if (voltando) { alvoW = PIL_MIN_W; alvoH = PIL_H; pilMorphAtivo = 0; }
      else if (!quer) { alvoW = W > 0.0f ? W : PIL_MIN_W; alvoH = H > 0.0f ? H : PIL_H; pilMorphAtivo = 0; }
      if (W <= 0.0f) { W = alvoW; H = alvoH; }
      W = molaFirme(&vW, W, alvoW, dt);
      H = molaFirme(&vH, H, alvoH, dt);
      pilFadeEntra = 1.0f;
      pilFadeSai = 0.0f;
    }
    memset(&L, 0, sizeof L);
    L.hora = txt_linha(horaEst(), hStr, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    L.w = (float)L.hora.w;
  } else {
    pilMorphAtivo = 0;
    pilFadeEntra = 1.0f;
    pilFadeSai = 0.0f;
    memset(&pilAtual, 0, sizeof pilAtual);
    conteudoW = montar(p, &L, 0);
    alvoW = corpo ? ped.w : conteudoW + 28.0f * 2.0f;
    // O medidor na TV e a capsula crescida: os recuos e o rosto sao os dela.
    if (!corpo && dsP != DS_DESLIGADO && layout_tv_ativo())
      alvoW = REL_PAD + conteudoW + (rel_vaga((float)L.hora.w) - (float)L.hora.w) * 0.5f + REL_COLA + REL_PAD;
    alvoH = corpo ? CAB_H + ped.h : pilH;
    { float bw = 0.0f, bh = 0.0f;
      desempenho_corpo_tam(dsP, &bw, &bh);
      // Com corpo, a linha de cima abre na margem dele (28), nao na da capsula.
      if (bh > 0.0f && layout_tv_ativo()) alvoW += 28.0f - REL_PAD;
      if (bh > 0.0f) { if (bw > alvoW) alvoW = bw; alvoH = CAB_H + bh; }
      dsA = red ? (bh > 0.0f ? 1.0f : 0.0f)
          : anim_mola(dsA, bh > 0.0f && fabsf(H - alvoH) < 0.2f * alvoH ? 1.0f : 0.0f, dt, NV_MOLA_TELA); }
    if (voltando) { alvoW = PIL_MIN_W; alvoH = PIL_H; }
    else if (!quer) { alvoW = W > 0.0f ? W : PIL_MIN_W; alvoH = H > 0.0f ? H : PIL_H; }
    if (W <= 0.0f) { W = alvoW; H = alvoH; }
    W = molaFirme(&vW, W, alvoW, dt);
    H = molaFirme(&vH, H, alvoH, dt);
  }
  formaDoCorpo(wAntes, hAntes, alvoW, alvoH, corpo, dt, red);

  if (red) A = passoFadeReduzido(A, quer && !fol.trocando ? 1.0f : 0.0f, dt);
  else if (voltando) A = fol.on ? fminf(A, 1.0f - anim_clamp((fol.t / fol.dur - 0.60f) / 0.40f, 0.0f, 1.0f)) : 0.0f;
  else if (vol.on) A = fminf(A, 1.0f - anim_clamp((vol.t / PLR_CURVA_FECHA_MS - 0.60f) / 0.40f, 0.0f, 1.0f));
  else A = anim_mola(A, quer ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  // M1: so com o OSD por tras, a capsula sai na opacidade dele (era corte no fim).
  { float osdA = fmaxf(relA, p0RelA);
    if (osdA > 0.01f && osdA < relAntes && !fol.on && !temPed && !temUlt && !anelAtivo && !horaAte &&
        central_segurar_progresso(agora) <= 0.0f) A = fminf(A, osdA);
    relAntes = osdA; }
  if (fol.trocando && A <= 0.01f) { fol.trocando = 0; W = alvoW; H = alvoH; }

  { float alvoC = 0.0f;
    if (corpo && fabsf(H - alvoH) < 0.35f * alvoH && fabsf(W - alvoW) < 0.35f * alvoW) alvoC = 1.0f;
    if (red) corpoA = fol.trocando && !corpo ? 1.0f : alvoC;
    else if (fol.on) corpoA = fol.abre ? fmaxf(corpoA, anim_clamp((fol.t / fol.dur - CORPO_ENTRA) / CORPO_ENTRA_DUR, 0.0f, 1.0f))
                                       : fminf(corpoA, 1.0f - anim_clamp(fol.t / fol.dur / 0.40f, 0.0f, 1.0f));
    else corpoA = anim_mola(corpoA, alvoC, dt, alvoC > corpoA ? NV_MOLA_TELA : NV_MOLA_DESFOCO);
    if (!corpo && corpoA < 0.02f) { corpoA = 0.0f; temUlt = 0; } }
  textoA = anim_mola(textoA, 1.0f, dt, NV_MOLA_TELA);

  { int supF10 = juntosui_suprime_plrilha_player();
    // M11a: a pilula VIRA a pergunta; ela so volta quando a caixa chega de volta.
    int sup = suprimida || supF10 || (temCen && perguntaDaIlha(&cen)) || per.on, esc = escondida;
    int ceder = cederRelogio && !liveCanal && !temPed && !temUlt && !anelAtivo &&
                relA <= .01f && dsP == DS_DESLIGADO && central_segurar_progresso(agora) <= 0.f;
    cederRelogio = 0;
    baixaVisivel = !escondida && !sup && temPed && ped.baixa;
    temPed = 0; relA = 0.0f; p0RelA = 0.0f; escondida = 0; suprimida = 0;
    // Suprimida (Opcoes / P3-F10 sem Ilha / Ilha F10 N05-N02-aviso no topo direito),
    // escondida, ou sem pilula nem corpo (M11b, P6a, P8, P5a sozinho):
    // zero residuo recortado ou relogio duplo em 1419,31 . 453x64.
    if (sup || esc || (temCen && !quer) || (!quer && !voltando && !vol.on && !(temUlt && corpoA > 0.01f) && !red)) {
      ultOk = 0; A = 0.0f; W = H = 0.0f; vW = vH = 0.0f; pilMorphAtivo = 0; fol.on = fol.trocando = 0; vol.on = 0;
      if (sup && nasce.w > 0.0f) {
        W = nasce.w; H = nasce.h; A = 1.0f;
        memset(&pilAtual, 0, sizeof pilAtual);
        cabK = nasceHora ? 0.0f : 1.0f; cabTitulo[0] = 0;
        pilNasce = nasceHora;
      }
      nasce.w = 0.0f;
      return;
    }
    // Mantenha a mola em repouso. Ao fim do aviso a cápsula reaparece
    // no mesmo lugar, sem uma segunda entrada ou dois relógios.
    if (ceder) { ultOk = 0; return; }
  }
  if (A < 0.01f && !fol.trocando && !quer) { ultOk = 0; W = H = 0.0f; vW = vH = 0.0f; pilMorphAtivo = 0; fol.on = 0; vol.on = 0; return; }
  if (A < 0.01f) { ultOk = 0; return; }

  x = (dir ? NV_TELA_W - X_ESQ : X_ESQ);
  { float w = (W < H && H <= CAB_H) ? H : W, h = H < 8.0f ? 8.0f : H;
    float topo = anim_mistura(CAIXA_TOPO(h), topoFolha, topoK);
    GfxRect R = { dir ? x - w : x, topo, w, h };
    // O painel superior de 1776 px nasce da pilula ancorada a direita e termina
    // CENTRADO (x = 72..1848): a ancora escorrega com a largura, sem salto.
    if (dir && w > PAINEL_CENTRO_W0) {
      float kc = anim_clamp((w - PAINEL_CENTRO_W0) / (PAINEL_CENTRO_W1 - PAINEL_CENTRO_W0), 0.0f, 1.0f);
      R.x += ((NV_TELA_W - w) * 0.5f - R.x) * kc;
    }
    // Sem pedido, OSD, corpo nem hora a ilha so encolhe e some: o miolo vazio
    // sai de cena SEM o recorte do relogio/avatar (o "fantasma" 1:58 21:20 A).
    int conteudoVivo = quer || voltando || vol.on || (temUlt && corpoA > 0.01f);
    float raioPx = h * 0.5f;
    int placaPronta = 0;
    cresce = anim_clamp((h - pilH) / 120.0f, 0.0f, 1.0f);
    if (raioPx > RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce))
      raioPx = RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce);
    if (raioPx > h * 0.5f) raioPx = h * 0.5f;
    ultRect = R; ultOk = 1;
    if (p->ponteiroOk && !corpo && A > 0.99f && fabsf(W - alvoW) < 1.0f && fabsf(H - alvoH) < 1.0f)
      ponteiro_alvo(R.x, R.y, R.w, R.h, NULL, p->ponteiroOk, 0, 0);

    { int prevSemAro = gfx_vidro_sem_aro;
      if (d21Pilula) {
        if (!(temUlt && ult.semSombra))
          gfx_sombra_sob((GfxRect){ R.x - 12.0f, R.y - 2.0f, R.w + 24.0f, R.h + 24.0f },
                         1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
                         0.42f * A, R, raioPx, A);
        gfx_vidro_sem_aro = 1;
      }
      // A placa das folhas (com a camada de leitura) e o que mais pesa sobre o video.
      placaPronta = !d21Pilula && layout_tv_ativo() && ajustes_vidro() && temUlt && (ult.folha || ult.tituloP5c) &&
                    !(ult.folha && ult.baixa) && !ult.cabecalhoPilula && !ult.modal && !ult.video && corpoA > 0.01f;
      if (placaPronta) {
        PlacaFolha d = { R, raioPx, A, A * corpoA, ult.semSombra };
        gfx_cena_sobre_video(GFX_CENA_FOLHA, placaFolha, &d);
      } else if (!d21Pilula && layout_tv_ativo() && !ajustes_vidro() && !temUlt)
        ilha_material_solido(R, raioPx / R.h, 0.0f, A);
      else if (temUlt && ult.video) plrui_material_video(R, raioPx, A);
      else plrui_material_s(R, raioPx, (temUlt ? ult.modal : 0), A, d21Pilula || (temUlt && ult.semSombra));
      gfx_vidro_sem_aro = prevSemAro; }
    // P3 · M5: o brilho da capsula anda devagar enquanto o OSD esta no ar.
    if (d21Pilula && layout_tv_ativo() && !ajustes_animacoes_reduzidas()) {
      static Uint32 luzT0;
      if (A < 0.5f || !luzT0) luzT0 = agora;
      plrLuzPassa(R, raioPx, (float)(agora - luzT0) * 0.001f, ajustes_vidro() ? 18.0f : 21.0f,
                  R.h * 2.0f, NV_C_GLASS_CHIP, A);
    }
    if (d21Pilula && p->video && p->linha && layout_tv_ativo()) {
      // Linhas sem corpo vivem no pedido atual. Apenas folhas com largura
      // propria ficam em ult. Preserve o texto e a hora desenhados a seguir.
      gfx_cor(R, raioPx / R.h, GFX_TOK_RGB(NV_C_BG_NEUTRAL), GFX_TOK_A(NV_C_GLASS_FG_66) * A);
    } else if (temUlt && ult.folha && ult.baixa && corpoA > 0.01f && layout_tv_ativo()) {
      // Guia parental (F11-17): camada lisa, sem a luz de canto das folhas.
      if (!ajustes_vidro()) gfx_cor(R, raioPx / R.h, GFX_TOK_RGB(NV_C_SOLID_LOBBY_BG), A * corpoA);
      else if (!gfx_efeitos_leves() && !gfx_efeitos_minimos())
        gfx_cor(R, raioPx / R.h, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.58f * A * corpoA);
    } else if (temUlt && ult.cabecalhoPilula && corpoA > 0.01f) {
      // A conversa da Plateia pode cair sobre uma cena clara do filme.
      gfx_cor(R, raioPx / R.h, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.35f * A * corpoA);
    } else if (temUlt && (ult.folha || ult.tituloP5c) && !ult.modal && corpoA > 0.01f && !placaPronta) plrui_folha_leitura(R, raioPx, A * corpoA);

    central_segurar_desenhar(R, raioPx / (R.h > 1.0f ? R.h : 1.0f), A, agora);
    gfx_recorte(R.x, R.y, R.w, R.h);

    if (d21Pilula) {
      float hc = h > CAB_H ? CAB_H : h;   // a folha ainda encolhendo: a hora fica no lugar
      float yc = R.y + hc * 0.5f;
      float avD = PIL_AVATAR_D, avPad = PIL_AVATAR_PAD_D;
      float ax = R.x + R.w - avPad - avD;
      float ay = R.y + (hc - avD) * 0.5f;
      float sepX = ax - PIL_AVATAR_GAP - 1.0f;
      float vaga = rel_vaga((float)L.hora.w), vx = sepX - PIL_AVATAR_GAP - vaga;
      float hx = vx + (vaga - (float)L.hora.w) * 0.5f;
      float leftSepX = vx - PIL_AVATAR_GAP - 1.0f;
      float xLeftEnd = leftSepX - PIL_AVATAR_GAP;
#ifdef NV_SHOT_HOOKS
      shotTxtX = hx; shotFimX = hx + (float)L.hora.w; shotTemFim = 0;
#endif
      if (conteudoVivo) {
      if (cabK > 0.0f) {   // a folha que acabou de recolher ainda entrega o titulo
        TxtLinha t = txt_linha_corta(TXT_PAPEL_TITLE, cabTitulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PLR_TEXTO_MAX);
        horaCabecalho(hx + (float)L.hora.w, yc, cabK, A);
        if (cabTitulo[0]) txt_desenhar_alpha(t, R.x + cabX, yc - (float)t.h * 0.5f - 3.0f, A * cabTituloA(cabK));
      } else txt_desenhar_alpha(L.hora, hx, yc - (float)L.hora.h * 0.5f, A);
      rel_fio(sepX, yc, A);
      menu_avatar_d21(ax, ay, avD, A);
      }
      if (conteudoVivo) {
        float leftA = 0.0f;
        // Canal ao vivo: o texto a esquerda aparece onde a capsula ja o cobre.
        // Crescendo, ele saia cortado pela borda («nizando…»).
        float borda = liveCanal ? R.x : -1.0e9f;
        if (pilMorphAtivo && pilSaindo.ativa && pilFadeSai > 0.01f) {
          desenharEsquerdaD21(&pilSaindo, xLeftEnd, yc, A * pilFadeSai, borda);
          if (pilFadeSai > leftA) leftA = pilFadeSai;
        }
        if (pilAtual.ativa && pilFadeEntra > 0.01f) {
          desenharEsquerdaD21(&pilAtual, xLeftEnd, yc, A * pilFadeEntra, borda);
          if (pilFadeEntra > leftA) leftA = pilFadeEntra;
        }
        if (pilMorphAtivo && pilSaindo.ativa && pilAtual.ativa) leftA = 1.0f;   // o divisor e dos dois
        if (leftA > 0.01f) {
          gfx_cor((GfxRect){ leftSepX, yc - 11.0f, 1.0f, 22.0f }, 0.0f,
                  GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
                  fminf(1.0f, GFX_TOK_A(NV_C_GLASS_DIVIDER) * 1.8f) * A * leftA);
        }
      }
    } else if (p->cabecalhoPilula) {
      char hora[16];
      float yc = R.y + fminf(h, CAB_H) * 0.5f;
      float ax = R.x + R.w - PIL_AVATAR_PAD_D - PIL_AVATAR_D;
      horaAgora(hora, sizeof hora, NULL, 0, 1);
      TxtLinha hl = txt_linha(TXT_HERO_META, hora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      float hx = ax - 20 - hl.w;
      txt_desenhar_alpha(hl, hx, yc - hl.h * 0.5f, A);
      menu_avatar(ax, yc - PIL_AVATAR_D * 0.5f, PIL_AVATAR_D, A);
      if (hx > R.x + 56 && corpoA > .01f) {
        GfxRect cab = {R.x + 32, R.y, hx - R.x - 56, CAB_H};
        if (p->cab) p->cab(cab, A * corpoA, p->u);
        else if (p->texto) {
          TxtLinha t = txt_linha_corta(TXT_PAPEL_TITLE, p->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cab.w);
          txt_desenhar_alpha(t, cab.x, yc - t.h * .5f, A * corpoA);
        }
      }
      if (temUlt && corpoA > .01f && ult.corpo && h > CAB_H + 4)
        ult.corpo((GfxRect){R.x, R.y + CAB_H, R.w, h - CAB_H}, A * corpoA, ult.u);
    } else {
      float cabH = h < CAB_H ? h : CAB_H;
      float yc = R.y + cabH * 0.5f;
      float recuoAvatar = PIL_AVATAR_PAD_D;
      yc += 12.0f * topoK;
      recuoAvatar = anim_mistura(recuoAvatar, 32.0f, topoK);
      float ie = p->insetEsq > 0.0f ? p->insetEsq : 28.0f, k = 0.0f;
      // CABECALHO LIMPO das folhas e perguntas: [Titulo] ... 21:20 | (A). O avatar
      // fecha a linha a direita do relogio, como na pilula; sem avatar (aviso)
      // a linha encosta nos 28 px de sempre.
      int tv = layout_tv_ativo(), dsTv = tv && dsP != DS_DESLIGADO;
      int cabAv = dsTv || ((corpo || p == &ult || (temUlt && corpoA > 0.01f)) && dsP == DS_DESLIGADO);   // `ult`: no quadro em que o corpo zera a hora nao salta
      float bordaD = cabAv ? recuoAvatar + PIL_AVATAR_D + PIL_AVATAR_GAP + 1.0f + PIL_AVATAR_GAP : 28.0f;
      // A hora fica no meio da vaga, no pixel da capsula de onde a folha nasceu.
      if (cabAv && (tv || !L.temFim)) bordaD += (rel_vaga((float)L.hora.w) - (float)L.hora.w) * 0.5f;
      if (conteudoVivo) {
        float lx = R.x + (R.w - L.w) * 0.5f;
        int ins = p->insetEsq > 0.0f && L.temTxt;
        // Com o texto fora da linha (insetEsq) o separador dele sai junto: nada de `|` orfao.
        float wAnc = L.w - (ins ? (float)L.txt.w + 12.0f + (p->pontos > 0 ? 0.0f : 13.0f) : 0.0f);
        float ex = R.x + R.w - bordaD - wAnc;
        k = anim_clamp((R.w - (wAnc + 28.0f + bordaD)) / 40.0f, 0.0f, 1.0f);
        if (dsTv) { k = 1.0f; L.dsEsq = R.x + 28.0f; }   // a hora parada na direita enquanto a caixa cresce
        L.daPil = p->folha ? 1.0f - cabK : 0.0f;
        if (L.daPil > 0.0f && cabPil.ativa)
          desenharEsquerdaD21(&cabPil, R.x + R.w - bordaD - (float)L.hora.w - 2.0f * PIL_AVATAR_GAP - 1.0f, yc,
                              A * anim_clamp(1.0f - cabK * 2.5f, 0.0f, 1.0f), -1.0e9f);
        lx = lx + (ex - lx) * k;
        desenharLinha(p, &L, lx, yc, A * textoA, ins ? (R.x + ie - lx) * k : 0.0f, ins ? k : 0.0f);
        if (cabAv && k > 0.0f) {
          float ax = R.x + R.w - recuoAvatar - PIL_AVATAR_D;
          float aa = A * textoA * k;
          rel_fio(ax - PIL_AVATAR_GAP - 1.0f, yc, aa);
          menu_avatar_d21(ax, yc - PIL_AVATAR_D * 0.5f, PIL_AVATAR_D, aa);
        }
      }
      if (conteudoVivo && p->direita && k > 0.0f)
        txt_desenhar_alpha(L.dir, R.x + ie, yc - (float)L.dir.h * 0.5f + 1.0f, A * k * (p->cabFontes ? 1.0f : plrui_apoio(140.0f / 255.0f)));
      else if (conteudoVivo && !dsTv && titulo[0] && k > 0.0f && !(p->insetEsq > 0.0f)) {
        float max = alvoW - L.w - 28.0f - ie - 24.0f - (bordaD - 28.0f);
        if (max > 40.0f) {
          TxtLinha t = txt_linha_corta(TXT_G19M, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, max);
          txt_desenhar_alpha(t, R.x + ie, yc - (float)t.h * 0.5f + 1.0f, A * k * plrui_apoio(200.0f / 255.0f));
        }
      }
      if (!p->semDivisor && !p->tituloP5c && h > CAB_H + 4.0f && dsP == DS_DESLIGADO)
        gfx_cor((GfxRect){ R.x, R.y + CAB_H, R.w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * A * cresce);
      if (temUlt && corpoA > 0.01f && ult.corpo && h > CAB_H + 4.0f) {
        GfxRect c = { R.x, R.y + CAB_H, R.w, h - CAB_H };
        // Com a caixa em movimento o miolo ja fica na largura e no lugar finais;
        // senao o texto deslizava e era medido de novo a cada quadro.
        if (fol.on && ult.w > 0.0f && ult.w <= PAINEL_CENTRO_W0) { if (dir) c.x += R.w - ult.w; c.w = ult.w; }
        ult.corpo(c, A * corpoA, ult.u);
      }
      if (dsP != DS_DESLIGADO && dsA > 0.01f && h > CAB_H + 4.0f)
        desempenho_corpo(dsP, (GfxRect){ R.x, R.y + CAB_H, R.w, h - CAB_H }, A * dsA);
    }
    gfx_sem_recorte(); }
}
