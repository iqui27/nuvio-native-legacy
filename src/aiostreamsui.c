#include "aiostreamsui.h"
#include "aiojson.h"
#include "aiopair.h"
#include "aiohub_mov.h"
#include "aiohub_pecas.h"
#include "aiohub_regras.h"
#include "addons.h"
#include "addonstats.h"
#include "aionotice.h"
#include "ajustes.h"
#include "anim.h"
#include "focovivo.h"
#include "catalogo.h"
#include "celular.h"
#include "celbotao.h"
#include "debrid.h"
#include "descoberta.h"
#include "fileiras.h"
#include "fontefalha.h"
#include "gfx.h"
#include "idioma.h"
#include "js.h"
#include "layout.h"
#include "relogiocap.h"
#include "escala.h"
#include "nv_tokens.h"
#include "nuvem.h"
#include "tela21.h"
#include "revela.h"
#include "botoes.h"
#include "teclavoltar.h"
#include "perfis.h"
#include "ponteiro.h"
#include "focus.h"
#include "qr.h"
#include "rede.h"
#include "sessao.h"
#include "teclado.h"
#include "text.h"
#include "tex_cache.h"
#include "streams.h"
#include "addonsui.h"
#include "sync.h"
#include "jsw.h"
#include "linguas.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include <stdatomic.h>

int rede_aio_sessao_definir(const char *escopo, const char *url, const char *valor, int maxAgeSeg);
int rede_aio_sessao_cabecalho(const char *escopo, const char *url, char *dst, size_t n);
void rede_aio_sessao_limpar(const char *escopo);

enum { SEM, INSTANCIA, IMPORTAR, SERVICOS, PRONTO, PAINEL, CONTA, FONTES, FILTROS, CATALOGOS, SAUDE, AVANCADO, LINKS, LEGENDAS, TITULO, TITULO_BUSCA, REVISAR };
static const char *const titulos[] = {
  "Conectar", "Instâncias", "Link de instalação", "Configurar no celular", "Pronto",
  "Visão geral", "Conta e instância", "Add-ons e serviços", "Filtros e ordenação",
  "Catálogos e formato", "Diagnóstico", "Avançado", "Links", "Legendas",
  "Inspecionar título", "Buscar título", "Revisar e aplicar"
};
static const char *const icons[] = {"aj_layout-dashboard","aj_user","aj_puzzle","aj_sliders-horizontal","aj_library","aj_activity","aj_settings-2"};
static const char *const hosts[] = {"https://aiostreams.fortheweak.cloud","https://aiostreamsfortheweebsstable.midnightignite.me","https://aiostreams.elfhosted.com","https://aiostreams.viren070.me","https://aiostreams.stremio.ru","https://aio.atbphosting.com","https://aiostreams.12312023.xyz"};
static const char *const nomes[] = {"Yeb’s", "Midnight’s", "ElfHosted", "Viren’s", "Kuu’s", "ATBP Hosting", "Omni’s"};
static const char AIO_ALFA_SENHA[] =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
  " .,_-@!#$%&*+=?/\\:;'\"()[]{}<>^~`|";
static const char AIO_ALFA_BUSCA[] =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
  " .:-_'!?&/+(),";

static int aberto, pagina, foco, lateral, hostIdx, indice = -1, entrada, pendente, perfil;
static int instanciaSelecionada = -1;
static unsigned instanciaVersao;
static Uint32 proximaConsulta;

typedef struct { int foco; int lateral; } AioNavFoco;
static GfxRect *navigationRects;
static AioNavFoco *navigationTargets;
static int navigationCount, navigationCap;
static struct { int page, focus, side; } history[64];
static int historyCount;
static void navEnsure(int need) {
  if (need <= navigationCap) return;
  int next = navigationCap ? navigationCap * 2 : 256;
  while (next < need) next *= 2;
  GfxRect *nr = realloc(navigationRects, (size_t)next * sizeof *nr);
  if (!nr) return;
  navigationRects = nr;
  AioNavFoco *nt = realloc(navigationTargets, (size_t)next * sizeof *nt);
  if (!nt) return;
  navigationTargets = nt;
  navigationCap = next;
}
static void navigationTarget(float x,float y,float w,float h,PonteiroFn focusFn,PonteiroFn activate,int a,int b) {
  if (focusFn) {
    navEnsure(navigationCount + 1);
    if (navigationCount < navigationCap) {
      navigationRects[navigationCount]=(GfxRect){x,y,w,h};
      navigationTargets[navigationCount++]=(AioNavFoco){a, b};
    }
  }
  ponteiro_alvo(x,y,w,h,focusFn,activate,a,b);
}
#define ponteiro_alvo navigationTarget
static int saindo, paginaAnterior=-1, regraVisivel=-1, evidenciaVisivel;
static float sidebarOpen;
static int dashboardReturn;
static void manualConnect(void);
/* Declarações antecipadas de HUB-2 / HUB-3 / HUB-4 (incluídos após aiostreamsui_edit.inc). */
static char hub2ResFoco;   // dono do foco vivo da pagina de recursos
static void hub2MpAbrir(Uint32 agora, int retornoFoco);
static void hub2MpFechar(void);
static int  hub2MpAtivo(void);
static int  hub2MpConsumirDetalheIdx(void);
static uint32_t hub2MpPedidoGen(void);
static void hub2MpNotificarStatus(uint32_t pedidoGen, int ok, int httpStatus, Uint32 agora);
static int  hub2MpEvento(const SDL_Event *e, Uint32 agora);
static void hub2MpAtualizar(float dt, Uint32 agora);
static void hub2MpDesenhar(Uint32 agora);
static void hub2ResAbrir(int addonIdx, int retornoFoco, Uint32 agora);
static void hub2ResFechar(void);
static int  hub2ResAtivo(void);
static void hub2ResFocarTipos(void);
static int  hub2ResEvento(const SDL_Event *e, Uint32 agora);
static void hub2ResAtualizar(float dt, Uint32 agora);
static void hub2ResDesenhar(Uint32 agora);

static void hub3ResetTransientState(void);
static int  hub3PickerAbrir(const char *dotPath, const char *contexto,
                            const AioPresetOption *opt, int multi,
                            const char *const *selecionados, int nSelecionados);
static void hub3PickerFechar(void);
static int  hub3PickerAberto(void);
static int  hub3PickerEvento(const SDL_Event *e);
static void hub3PickerAtualizar(float dt, Uint32 agora);
static void hub3PickerDesenhar(Uint32 agora);
static int  hub3NntpAbrir(int svcIdx, const char *serversPath);
static void hub3NntpFechar(void);
static int  hub3NntpAberto(void);
static int  hub3NntpEvento(const SDL_Event *e);
static void hub3NntpAtualizar(float dt, Uint32 agora);
static void hub3NntpDesenhar(Uint32 agora);
static void hub3ProxyAbrir(void);
static void hub3ProxyFechar(void);
static int  hub3ProxyEvento(const SDL_Event *e);
static void hub3ProxyAtualizar(float dt, Uint32 agora);
static void hub3ProxyDesenhar(Uint32 agora);
static void hub3HealthAbrir(Uint32 agora);
static void hub3HealthFechar(void);
static int  hub3HealthEvento(const SDL_Event *e, Uint32 agora);
static void hub3HealthAtualizar(float dt, Uint32 agora);
static void hub3HealthDesenhar(Uint32 agora);
static void hub3HealthNotificarResultado(int httpStatus, int retryAfterS, Uint32 agora);

static void hub4PerguntaReset(void);
static void hub4PerguntaAbrirSaidaRascunho(int nPendentes, void (*cb)(int, void *), void *ctx);
static void hub4PerguntaFechar(void);
static int  hub4PerguntaAberta(void);
static int  hub4PerguntaBloqueiaFundo(void);
static int  hub4PerguntaEvento(const SDL_Event *e);
static void hub4PerguntaAtualizar(float dt);
static void hub4PerguntaDesenhar(Uint32 agora);
static void hub4ToastReset(void);
static void hub4ToastMostrar(const char *msg, int comAcao, Uint32 agora);
static HubToastVisual hub4ToastAvaliar(Uint32 agora);
static float hub4ToastLargura(const HubToastVisual *vis);
static void hub4ToastDesenhar(const HubToastVisual *vis, GfxRect pill, float cresce, float a);
static void hub4TmplReset(void);
static int  hub4TmplAbrirPrevia(const AioCommunityItem *item, const char *anteriorJson, size_t anteriorLen);
static int  hub4TmplEvento(const SDL_Event *e);
static void hub4TmplAtualizar(float dt, Uint32 agora);
static void hub4TmplDesenhar(Uint32 agora);
static void hub4RevisarReset(void);
static void hub4RevisarAbrir(void);
static int  hub4RevisarEvento(const SDL_Event *e);
static void hub4RevisarDesenhar(Uint32 agora);
static int  hub4RecarregarBasePreservandoRascunho(void);
static int  hub4RevisarAguardandoRecarga(void);
static int  hub4RevisarAplicarNovaBaseline(const char *novaR0Json, size_t novaR0Len);
static void hub4RevisarNotificarAplicado(Uint32 agora);
static void hub4RevisarNotificarDesfeito(Uint32 agora);
static void hub4RevisarNotificarConflito(Uint32 agora);
static void hub4RevisarNotificarErroEnvio(void);
static void hub4RevisarAbrirModalAplicar(void);
static int  hub4RevisarEnvioEmVoo(void);
static void hub4RevisarAbrirModalConflito(void);
static void hub4RevisarDispararEnvioUnico(int op, int forceOverwrite);
static void hub4PairReset(void);
static int  hub4PairIniciar(const char *origem, const char *apiBaseUrl);
static void hub4PairDefinirCallbackAutorizado(void (*cb)(const char *, const char *, void *), void *ctx);
static void hub4PairCancelar(void);
static int  hub4PairAtivo(void);
static int  hub4PairEvento(const SDL_Event *e);
static void hub4PairAtualizar(float dt, Uint32 agora);
static void hub4PairDesenharInspetor(float x, float y, float w, float h, Uint32 agora);
// HUB-1 layout, typography, surface tokens, motion (MV-01/MV-02/MV-08) & W1WJJ Pergunta.
// INTERFACE MENOR QUE 100% (escala.h): o Hub inteiro desenha entre HUB_INI e HUB_FIM, na tela
// virtual. As margens ficam no mesmo pixel (120 esq. / 104 dir.) e a largura que sobra vai para a lista.
static float hubFator(void) { float t = gfx_escala_txt(); return t < 1.0f ? t : 1.0f; }
static float hubTxtK(void) { return gfx_escala_txt() / hubFator(); }
static float hubLigar(void) {
  float ant = gfx_escala_txt_entrar();
  if (gfx_escala_txt() >= 1.0f) gfx_escala_sair(ant);
  return ant;
}
#define HUB_INI()            float hubAnt_ = hubLigar()
#define HUB_FIM()            gfx_escala_sair(hubAnt_)
#define HUB_ANC(v)           ((v) / hubFator())   /* px da tela real, em unidades da camada */
#define HUB_DW               (NV_LAYOUT_REAL_W / hubFator() - NV_LAYOUT_REAL_W)
#define HUB_DH               (NV_LAYOUT_REAL_H / hubFator() - NV_LAYOUT_REAL_H)
#define HUB_DIR              (HUB_DW - (HUB_ANC(NV_LEGACY_CONTENT_RIGHT) - NV_LEGACY_CONTENT_RIGHT))
#define HUB_PE               (HUB_DH - (HUB_ANC(80.0f) - 80.0f))
#define HUB_SOBRA            (HUB_DIR - (HUB_ANC(NV_CONTENT_PAD) - NV_CONTENT_PAD))
#define HUB_TOPO             (HUB_ANC(REL_TOPO) - REL_TOPO)
#define HUB_RAIL_X           HUB_ANC(NV_CONTENT_PAD)
#define HUB_RAIL_W           88.0f
#define HUB_ISLAND_Y         120.0f
#define HUB_ISLAND_H         (880.0f + HUB_PE)
#define HUB_LIST_X           (HUB_RAIL_X + 112.0f)
#define HUB_LIST_W           (704.0f + HUB_SOBRA)
#define HUB_INSP_X           (960.0f + HUB_DIR)
#define HUB_INSP_W           856.0f
#define HUB_WIDE_W           (1584.0f + HUB_SOBRA)
#define HUB_INSP_PAD         28.0f
#define HUB_TITULO           ((TxtEstilo)TXT_VOD_32S)   /* titulo de ilha */
#define HUB_WIZ_X            (1048.0f + HUB_DIR)   /* painel do assistente; a cena fica solta a esquerda */
#define HUB_WIZ_W            768.0f
#define HUB_W1WJJ_ACT_SLOT_H 72.0f
#define HUB_W1WJJ_ACT_TOP_GAP 12.0f
#define HUB_W1WJJ_BTN_H      60.0f
#define HUB_AVISO_MAX        700.0f    /* texto do aviso, na Ilha da hora */
#define HUB_MV01_REPEAT_MS   125u
#define HUB_MV02_OUT_S       0.090f
#define HUB_MV02_IN_S        0.220f
#define HUB_MV02_RED_S       0.120f
#define HUB_MV02_PISO        0.2f      /* a pagina velha da lugar a nova sem quadro vazio */

static float abertura, corpo=1, corpoIn=1, entradaTempo, scrollFoco, scrollVel;
static float hubShellAlpha = 1.0f;
static int hubDestinoPagina = -1;
static float focoAnim[2][AIO_DETAIL_MAX+40];
static float listaPos, deslocamento;
static Uint32 lastRepeatMs;
static HubRepeatThrottle hubRepeat;
static HubSkeletonAnim hubDashSkel;
static uint32_t hubDashSkelGen;
static HubWizardAnim hubWizAnim;
static char importarDraftLink[2048];
static int pairReturnActive, pairReturnPage, pairReturnAddon = -1;
static char pairReturnQuery[128], pairReturnAlvo[128], pairReturnTipo[32];
static char toastTexto[256], toastUltimoMsg[256];
static int hubPerguntaOpen, hubPerguntaFocus, hubPerguntaAction;
static float hubPerguntaAnim;
static char hubPerguntaTitulo[192], hubPerguntaSub[256], hubPerguntaOrigem[128], hubPerguntaCta[96];
static int railOriginPage = -1, railOriginFoco = 0;

#ifdef NV_SHOT_HOOKS
static int hubShotId;
static AioHub1ShotCfg hubShotCfg;
#endif

static int hubReduzido(void) {
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.reducedMotion) return 1;
#endif
  return anim_politica_reduzida || ajustes_animacoes_reduzidas_usuario();
}
static int hubVidro(void) { return ajustes_vidro() != 0; }
static float hubR(unsigned tok) { return (float)((tok >> 24) & 0xFFu) / 255.0f; }
static float hubG(unsigned tok) { return (float)((tok >> 16) & 0xFFu) / 255.0f; }
static float hubB(unsigned tok) { return (float)((tok >> 8) & 0xFFu) / 255.0f; }
static float hubA(unsigned tok) { return (float)(tok & 0xFFu) / 255.0f; }
static float hubRaio(float h, float raioPx) {
  if (h <= 0.0f) return 0.0f;
  float p = raioPx > h * 0.5f ? h * 0.5f : raioPx;
  return p / h;
}
static void hubCor(GfxRect r, float raioPx, unsigned tok, float a) {
  float aa = hubA(tok) * a;
  if (aa <= 0.001f || r.w <= 0.0f || r.h <= 0.0f) return;
  gfx_cor(r, hubRaio(r.h, raioPx), hubR(tok), hubG(tok), hubB(tok), aa);
}
static void hubAnel(GfxRect r, float raioPx, float esp, unsigned tok, float a) {
  float aa = hubA(tok) * a;
  if (aa <= 0.001f || r.w <= 0.0f || r.h <= 0.0f) return;
  gfx_anel(r, hubRaio(r.h, raioPx), esp, hubR(tok), hubG(tok), hubB(tok), aa);
}
static TxtEstilo hubPapel(int corpoPx, int peso) { return txt_papel(corpoPx, peso); }
/* Grupo de lista em frase, e nao em caixa alta. O alemao fica como veio: la o substantivo leva
 * maiuscula, e baixar tudo escreveria errado. */
static const char *hubFrase(const char *s) {
  static char b[8][160];
  static unsigned vez;
  char *d = b[vez++ % 8u], *ini = d, *fim = d + 156;
  int palavra = 0, aberta = 0;
  if (!s || !strcmp(i18n("Instância"), "Instanz")) return s;
  for (const char *p = s; *p; p++) if (islower((unsigned char)*p)) return s;   /* ja em frase, ou nome tecnico */
  for (const unsigned char *p = (const unsigned char *)s; *p && d < fim;) {
    int c1 = p[0], c2 = c1 >= 0xC2 && c1 <= 0xDF ? p[1] : 0, letra = isalpha(c1) || c2;
    if (!letra) { if (isdigit(c1)) aberta = 1; palavra = 0; *d++ = (char)*p++; continue; }
    if (!palavra) {   /* siglas ficam */
      static const char *const SIGLA[] = {"AIO", "NNTP", "SEL", "URL", "HOME"};
      size_t k = 0, len = 0;
      while (isalpha(p[len])) len++;
      for (; k < 5; k++) if (len == strlen(SIGLA[k]) && !strncmp((const char *)p, SIGLA[k], len)) break;
      if (k < 5) { for (size_t q = 0; q < len && d < fim; q++, p++) *d++ = (char)(k == 4 && q ? tolower(*p) : *p); aberta = palavra = 1; continue; }
    }
    int baixa = aberta || palavra;
    aberta = palavra = 1;
    if (!c2) { *d++ = (char)(baixa ? tolower(c1) : c1); p++; continue; }
    if (baixa) {
      if (c1 == 0xC3 && c2 >= 0x80 && c2 <= 0x9E && c2 != 0x97) c2 += 0x20;             /* latino */
      else if ((c1 == 0xC4 || c1 == 0xC5) && !(c2 & 1) && !(c1 == 0xC5 && c2 >= 0xB8) && !(c1 == 0xC4 && c2 >= 0xB0)) c2++;
      else if (c1 == 0xCE && c2 >= 0x91 && c2 <= 0x9F) c2 += 0x20;                      /* grego */
      else if (c1 == 0xCE && c2 >= 0xA0 && c2 <= 0xA9) { c1 = 0xCF; c2 -= 0x20; }
      else if (c1 == 0xD0 && c2 >= 0x90 && c2 <= 0x9F) c2 += 0x20;                      /* cirilico */
      else if (c1 == 0xD0 && c2 >= 0xA0 && c2 <= 0xAF) { c1 = 0xD1; c2 -= 0x20; }
      else if (c1 == 0xD0 && c2 >= 0x80 && c2 <= 0x8F) { c1 = 0xD1; c2 += 0x10; }
    }
    *d++ = (char)c1; *d++ = (char)c2; p += 2;
  }
  *d = 0;
  return ini;
}
/* So a dica que a tela nao mostra sozinha: OK, Voltar e as setas de lista ja sao de costume. */
static float hubDicas(const char *const *k, const char *const *l, int n, float x, float yc, int dir, float a) {
  const char *kk[4], *ll[4];
  int m = 0;
  for (int i = 0; i < n && m < 4; i++) {
    int fica = !strcmp(k[i], "CH+ CH−") || (!strcmp(k[i], "◀ ▶") && strcmp(l[i], "Botões")) || !strcmp(l[i], "Sair sem trocar") ||
               !strcmp(l[i], "QR com detalhes") || !strcmp(l[i], "Cancelar espera") || !strcmp(l[i], "Diagnóstico · teste segue");
    if (fica) { kk[m] = k[i]; ll[m++] = l[i]; }
  }
  return m ? plrui_dicas(kk, ll, m, x, yc, dir, a) : 0.0f;
}
static float hubExpoOut(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return 1.0f - powf(2.0f, -10.0f * t);
}
static void hubToastMostrar(const char *msg, int comAcao, Uint32 agora) {
  if (!msg || !msg[0]) return;
  hub4ToastMostrar(msg, comAcao, agora);
}
static void hubSkeletonIniciar(Uint32 agora) {
  Uint32 t = agora ? agora : SDL_GetTicks();
  hubDashSkelGen = hubSkeletonAbrir(&hubDashSkel, t);
}
static int hubSkeletonAtivo(Uint32 agora);
static int hubReadOnlyWgt(void) {
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.readOnlyWgt) return 1;
#endif
  return !aio_transporte_permite_edicao();
}
#ifdef NV_SHOT_HOOKS
static void hubPerguntaAbrir(const char *origem, const char *titulo, const char *sub, const char *cta, int action) {
  snprintf(hubPerguntaOrigem, sizeof hubPerguntaOrigem, "%s", origem ? origem : "AIOStreams");
  snprintf(hubPerguntaTitulo, sizeof hubPerguntaTitulo, "%s", titulo ? titulo : "");
  snprintf(hubPerguntaSub, sizeof hubPerguntaSub, "%s", sub ? sub : "");
  snprintf(hubPerguntaCta, sizeof hubPerguntaCta, "%s", cta ? cta : i18n("Confirmar"));
  hubPerguntaAction = action;
  hubPerguntaFocus = 0;
  hubPerguntaOpen = 1;
  if (hubReduzido()) hubPerguntaAnim = 1.0f;
}
#endif
static void hubPerguntaFechar(void) {
  hubPerguntaOpen = 0;
  if (hubReduzido()) hubPerguntaAnim = 0.0f;
}
static int catalogoSelecionado, linkSelecionado=-1, linkInstQr, maisHosts;
/* Trocar de cena dentro do Hub: a tecla que muda de pagina ou de folha deixa uma copia do
 * quadro, que se apaga por cima da cena nova. As ilhas da nova ja estao inteiras por baixo
 * (as iguais nao piscam) e o texto dela so sobe quando o da copia quase saiu, para as duas
 * listas nao se lerem juntas. Troca que chega pela rede cai na do corpo. */
static struct { GfxMini m; float t; int ativa; } hubTroca;
static int hubBasePronta;   /* fundo e ilhas ja sairam neste quadro */
static void hubIlha(GfxRect r) {
  if (hubBasePronta) return;
  float a = gfx_opacidade_grupo;
  if (hubTroca.ativa) gfx_opacidade_grupo = hubShellAlpha;
  plrui_material(r, NV_R_ISLAND, 0, 1.0f);
  gfx_opacidade_grupo = a;
}
static void hubTrocaSoltar(void) {
  gfx_mini_liberar(&hubTroca.m);
  hubTroca.ativa = 0;
}
static void hubResetTransientState(void) {
  hubPerguntaOpen = 0;
  hubPerguntaFocus = 0;
  hubPerguntaAction = 0;
  hubPerguntaAnim = 0.0f;
  hubPerguntaTitulo[0] = 0;
  hubPerguntaSub[0] = 0;
  hubPerguntaOrigem[0] = 0;
  hubPerguntaCta[0] = 0;
  toastTexto[0] = 0;
  toastUltimoMsg[0] = 0;
  lastRepeatMs = 0;
  hubRepeatReset(&hubRepeat);
  hubSkeletonReset(&hubDashSkel);
  hubDashSkelGen = 0;
  hubWizardAnimReset(&hubWizAnim, SEM);
  hubWipeMem(importarDraftLink, sizeof importarDraftLink);
  pairReturnActive = 0;
  pairReturnPage = PAINEL;
  pairReturnAddon = -1;
  pairReturnQuery[0] = pairReturnAlvo[0] = pairReturnTipo[0] = 0;
  hub2MpFechar();
  hub2ResFechar();
  hub3ResetTransientState();
  hub4PerguntaReset();
  hub4ToastReset();
  hub4TmplReset();
  hub4RevisarReset();
  hub4PairCancelar();
  hub4PairReset();
  railOriginPage = -1;
  railOriginFoco = 0;
  abertura = 0.0f;
  corpo = 1.0f;
  corpoIn = 1.0f;
  entradaTempo = 0.0f;
  scrollFoco = 0.0f;
  scrollVel = 0.0f;
  hubShellAlpha = 1.0f;
  hubDestinoPagina = -1;
  hubTrocaSoltar();
  hubpeca_liberar();
  linkSelecionado = -1;
  linkInstQr = 0;
  memset(focoAnim, 0, sizeof focoAnim);
}

static float janela(int manter,int total,int visiveis,int ativo) {
  float pos=ativo ? anim_clamp(scrollFoco-manter,0,fmaxf(0,total-visiveis)) : 0;
  // The spring can settle just below an integer; truncation would hide the focused last row.
  return fabsf(pos-roundf(pos))<.001f ? roundf(pos) : pos;
}
// Row at r slots from the window top fades in/out across one slot, so a fractional offset never pops.
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static float rolaAlfa(float r,int vis) { return anim_clamp(r+1,0,1)*anim_clamp(vis-r,0,1); }
static float focoDe(int i,int nav) {
  return i>=0 && i<AIO_DETAIL_MAX+40 ? focoAnim[nav!=0][i] : 0;
}
// O passo do assistente que sai leva o foco que tinha; o que entra nasce com o dele aceso.
static int wizFoco = -1, wizFocoAntes = -1;
static float focoPasso(int i, int atual) { return atual ? focoDe(i, 0) : i == wizFocoAntes ? 1.0f : 0.0f; }
static int regraSelecionada=-1, evidenciaSelecionada;
static void dashboardMovimento(float dt);
static void hubCenaAssentar(void) {
  paginaAnterior = pagina;
  regraVisivel = regraSelecionada;
  evidenciaVisivel = evidenciaSelecionada;
  corpo = 1.0f;
  corpoIn = 1.0f;
  entradaTempo = 10.0f;
  memset(focoAnim, 0, sizeof focoAnim);
  if (foco >= 0 && foco < AIO_DETAIL_MAX + 40) focoAnim[lateral != 0][foco] = 1.0f;
}
// O detalhe a direita troca de assunto com o foco: a tinta nova sobe em 160 ms em vez
// de saltar. So o texto; a ilha, os botoes e a troca de pagina seguem com o que e deles.
#define HUB_DETALHE_S 0.160f
static unsigned detalheDe;
static float detalheT = 1.0f;
static float detalheA(void) {
#ifdef NV_SHOT_HOOKS
  if (hubShotId) return 1.0f;   /* a captura e um quadro so: o texto ja assentou */
#endif
  return 0.4f + 0.6f * anim_suave(detalheT);
}
/* A CENA no alto do inspetor. Correndo a lista, a cena antiga segura 140 ms antes de trocar:
 * o foco responde na hora e so se pinta a cena em que a pessoa parou. */
#define HUB_CENA_Y       148.0f
#define HUB_CENA_K       ((HUB_INSP_W - 2.0f * HUB_INSP_PAD) / HP_W)   /* a arte nasceu mais larga que a ilha */
#define HUB_CENA_TEXTO   (HUB_CENA_Y + HP_H * HUB_CENA_K + 24.0f)   /* onde o texto comeca, embaixo dela */
#define HUB_CENA_ESPERA  140u
// A cena e uma textura feita no tamanho em que aparece: sai em px da tela real, ja multiplicada,
// em vez de ser pintada maior e reduzida.
#define HUB_CENA_INI(r) \
  float cenaAnt_ = gfx_escala_txt_entrar(), cenaK_ = hubFator(); \
  gfx_escala_sair(cenaK_ < 1.0f ? 1.0f : cenaAnt_); \
  if (cenaK_ < 1.0f) (r) = (GfxRect){floorf((r).x * cenaK_ + 0.5f), floorf((r).y * cenaK_ + 0.5f), (r).w * cenaK_, (r).h * cenaK_}
#define HUB_CENA_FIM() gfx_escala_sair(cenaAnt_)
static float hubInspY = 152.0f;
static const HubPeca *hubCenaFailover(int64_t ms);
static const HubPeca *hubCenaRascunho(int n, int aplicado);
static HubPeca hubPz;
static HubPeca *hubPeca(int tipo) {
  memset(&hubPz, 0, sizeof hubPz);
  hubPz.tipo = tipo; hubPz.foco = -1;
  return &hubPz;
}
static HubPecaItem *hubPecaItem(HubPeca *p, const char *a, const char *b, float v, int on) {
  HubPecaItem *it = &p->item[p->n < HP_ITENS ? p->n++ : HP_ITENS - 1];
  memset(it, 0, sizeof *it);
  snprintf(it->a, sizeof it->a, "%s", a ? a : "");
  snprintf(it->b, sizeof it->b, "%s", b ? b : "");
  it->v = v; it->on = on;
  return it;
}
static void hubCenaDesenhar(const HubPeca *p, float a) {
  static HubPeca atual, alvo;
  static Uint32 mudou;
  Uint32 t = SDL_GetTicks();
  if (memcmp(&alvo, p, sizeof alvo)) { alvo = *p; mudou = t; }
  int ja = atual.tipo != alvo.tipo || hubReduzido() || t - mudou >= HUB_CENA_ESPERA;
#ifdef NV_SHOT_HOOKS
  if (hubShotId) ja = 1;
#endif
  if (ja) atual = alvo;
  { GfxRect r = {HUB_INSP_X + HUB_INSP_PAD, HUB_CENA_Y, HP_W * HUB_CENA_K, HP_H * HUB_CENA_K};
    HUB_CENA_INI(r); hubpeca_desenhar(&atual, r, a); HUB_CENA_FIM(); }
  hubInspY = HUB_CENA_TEXTO;
}
static void movimento(float dt) {
  int red = hubReduzido();
  detalheT = red ? 1.0f : fminf(1.0f, detalheT + dt / HUB_DETALHE_S);
  abertura=t21_entrada(abertura,dt,!saindo);
  dashboardMovimento(dt);
  sidebarOpen=anim_mola(sidebarOpen,lateral?1:0,dt,NV_MOLA_FOCO);
  hub4PerguntaAtualizar(dt);
  hubWizardAnimAtualizar(&hubWizAnim, dt, red);
  if (hubTroca.ativa) {
    hubTroca.t += dt * 1000.0f / (float)(red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_SETTINGS_SCENE_MS);
    if (dt <= 0.0f || hubTroca.t >= 1.0f) hubTrocaSoltar();
  }
  if (hubPerguntaOpen) {
    hubPerguntaAnim = red ? 1.0f : anim_clamp(hubPerguntaAnim + dt / 0.320f, 0.0f, 1.0f);
  } else if (hubPerguntaAnim > 0.0f) {
    hubPerguntaAnim = red ? 0.0f : anim_clamp(hubPerguntaAnim - dt / 0.140f, 0.0f, 1.0f);
  }
  if(paginaAnterior<0) {
    paginaAnterior=pagina; regraVisivel=regraSelecionada; evidenciaVisivel=evidenciaSelecionada;
    corpo=1; corpoIn=1; entradaTempo=10.0f;
  }
  if (paginaAnterior < PAINEL && pagina < PAINEL && paginaAnterior != pagina) {
    /* MV-10: no assistente a coluna da história fica fixa e apenas a coluna direita desliza. */
    wizFocoAntes = wizFoco;
    hubCenaAssentar();
  }
  wizFoco = lateral ? -1 : foco;
  int mesma=paginaAnterior==pagina && regraVisivel==regraSelecionada && evidenciaVisivel==evidenciaSelecionada;
  if (!mesma) {
    float outDur = red ? (HUB_MV02_RED_S * 0.5f) : HUB_MV02_OUT_S;
    corpo = anim_clamp(corpo - (outDur > 0.0f ? (1.0f - HUB_MV02_PISO) * dt / outDur : 1.0f), HUB_MV02_PISO, 1.0f);
    if (corpo <= HUB_MV02_PISO + 0.0001f) {
      paginaAnterior=pagina; regraVisivel=regraSelecionada; evidenciaVisivel=evidenciaSelecionada;
      entradaTempo=0.06f; corpoIn=0; scrollFoco=0; scrollVel=0;
      memset(focoAnim,0,sizeof focoAnim);
    }
  } else if (corpoIn < 1.0f) {
    float inDur = red ? (HUB_MV02_RED_S * 0.5f) : HUB_MV02_IN_S;
    corpoIn = anim_clamp(corpoIn + (inDur > 0.0f ? dt / inDur : 1.0f), 0.0f, 1.0f);
    float falta = 1.0f - corpoIn;
    corpo = 1.0f - (1.0f - HUB_MV02_PISO) * (red ? falta : falta * falta * falta);
  } else {
    // Nunca zero: o texto novo ja se apronta por baixo da copia, e nao depois dela.
    corpo = !hubTroca.ativa ? 1.0f : fmaxf(0.01f, red ? (hubTroca.t - 0.15f) / 0.85f : anim_suave((hubTroca.t - 0.2f) / 0.6f));
  }
  entradaTempo+=dt;
  if (red) { scrollFoco = (float)(lateral ? 0 : foco); scrollVel = 0.0f; }
  else scrollFoco=anim_mola2(&scrollVel,scrollFoco,lateral?0:foco,dt,NV_MOLA2_SCROLL);
  {
    for (int nav = 0; nav < 2; nav++) {
      for (int i = 0; i < AIO_DETAIL_MAX + 40; i++) {
        float alvo = (!saindo && lateral == nav && foco == i) ? 1.0f : 0.0f, *f = &focoAnim[nav][i];
        if (*f == alvo) continue;
        *f = red ? alvo : anim_mola(*f, alvo, dt, NV_MOLA_FOCO);
        if (fabsf(*f - alvo) < 0.004f) *f = alvo;
      }
    }
  }
}

static unsigned versao, geracao;
static int soManifesto;   // Configuration source is distinct from API authorization.
static time_t ultimaAtualizacao;
static int dashboardLinha[6], dashboardFoco;
static float dashboardScroll[6], dashboardVel[6];
static int dashboardTotal(int card);
static void dashboard(void);
static void dashboardMovimento(float dt) {
  if (hubReduzido()) { for (int i = 0; i < 6; i++) { dashboardScroll[i] = (float)dashboardLinha[i]; dashboardVel[i] = 0.0f; } return; }
  for(int i=0;i<6;i++) dashboardScroll[i]=anim_mola2(&dashboardVel[i],dashboardScroll[i],dashboardLinha[i],dt,NV_MOLA2_SCROLL);
}
static void trace(void);
static char arteFundo[700], arteLogo[700];
void aioui_arte(const char *dir) {
  snprintf(arteFundo,sizeof arteFundo,"%s/aiostreams/backdrop.jpg",dir);
  snprintf(arteLogo,sizeof arteLogo,"%s/aiostreams/logo.png",dir);
}
enum { AIO_AUTH_NONE = 0, AIO_AUTH_SESSION, AIO_AUTH_BASIC };
enum { AIO_OP_INSPECT = 0, AIO_OP_CREATE_USER, AIO_OP_LOGOUT_SESSION, AIO_OP_APPLY_DRAFT, AIO_OP_UNDO_SAVE, AIO_OP_FETCH_CATALOGS, AIO_OP_PREVIEW_FORMAT, AIO_OP_HEALTH_TEST, AIO_OP_SYNC_RESOLVE, AIO_OP_VARIANTS_EVAL, AIO_OP_COMMUNITY_LIST };
#define AIO_EDIT_MAX_PATHS 64
#define AIO_RATE_SLOTS 12
typedef struct { int active, resource, retryAfterS; Uint32 untilMs; char apiBase[1024]; } AioRateSlot;
static AioRateSlot rateSlots[AIO_RATE_SLOTS];

enum {
  SUB_NENHUM = 0,
  SUB_CONTA_STATUS, SUB_CONTA_EXPORT,
  SUB_FONTES_SERVICOS, SUB_FONTES_SERVICO_ADD, SUB_FONTES_SERVICO_DET,
  SUB_FONTES_POSTERS,
  SUB_FONTES_PRESETS, SUB_FONTES_PRESET_DET, SUB_FONTES_MARKETPLACE,
  SUB_FILTROS_LISTAS, SUB_FILTROS_BUCKET, SUB_FILTROS_LIMITES, SUB_FILTROS_REGRAS_BOOL, SUB_FILTROS_ORDEM, SUB_FILTROS_ORDEM_ADD, SUB_FILTROS_PROXY,
  SUB_CATALOGOS_REMOTOS, SUB_CATALOGOS_MODS, SUB_CATALOGOS_MOD_DET, SUB_CATALOGOS_MERGED, SUB_CATALOGOS_MERGED_DET, SUB_CATALOGOS_FORMATTER,
  SUB_SAUDE_TESTE,
  SUB_AV_SEL_SYNC, SUB_AV_SYNC_LIST, SUB_AV_GROUPS, SUB_AV_GROUP_DET,
  SUB_AV_PROXY, SUB_AV_PLAYBACK, SUB_AV_VARIANTS, SUB_AV_VARIANT_DET,
  SUB_AV_COMMUNITY, SUB_AV_PROFILES_CLIENTS, SUB_AV_ANALYTICS, SUB_AV_WATCHSTATE
};

typedef struct {
  AioJsonArena arena;
  int arenaReady;
  char *r0Json; size_t r0Len;
  char *draftJson; size_t draftLen;
  int hasParentConfig, hasVariants;
  char variantSummary[64];
  char touchedPaths[AIO_EDIT_MAX_PATHS][128];
  int nTouched;
  AioJsonDiffItem cachedDiffs[AIO_EDIT_MAX_PATHS];
  int cachedDiffN;
  int cachedPendingCount;
  int cachedExcludeUncached;
  int cachedLeveIdx, cachedLeveLigada, cachedLeveChaves, cachedLimiteGlobal; /* aiostreamsui_leve.inc */
  int cachedLeveServidor, cachedLeveHerda;
  int cachedCleanResults;
  int cachedPresetActive[AIO_MAX];
  int hasConflict, conflictOp;
  char conflictPath[128];
  char *r1ConflictJson; size_t r1ConflictLen;
  int hasUndo;
  Uint32 undoExpiresMs;
  char *undoR0Json; size_t undoR0Len;
  char *undoAppliedJson; size_t undoAppliedLen;
  char undoPaths[AIO_EDIT_MAX_PATHS][128];
  int nUndoPaths;
  AioStatusCatalog *statusCat;
  AioRemoteCatalogList *remoteCats;
  AioFormatPreview formatPreview;
  int hasFormatPreview;
  AioHealthResult *healthResult;
  AioUsenetDiag cachedUsenetDiag;
  AioSyncResolveResult *syncResult;
  AioVariantsEvalResult *variantsResult;
  AioCommunityList *communityList;
} AioEditState;
static AioEditState editState = { .cachedExcludeUncached = -1, .cachedCleanResults = -1 };
static int subModo, subIdx, subGrupo, subBucket, subScopeIdx, subConfirmDel, subRetFoco, subInputKind, subOptIdx, tituloPointOff;
static char subInputPath[192], subInputStrVal[512];

static AioSnapshot snap;
static char usuario[96], base[2048], host[256], apiBase[1024], alvo[128], tipo[32], mensagem[256];
static char configure[1280], configAuth[2048], configUuid[128], configOrigin[256], configApiBase[1024], sessScope[96];
static AioIdentidade identidade;
static int authMode, searchNeedsAuth, pendingSessionUpgrade;
/* Resultado da tentativa do Companion, publicado pela UI ao aplicar a resposta. */
static unsigned celGeracao, celTentativa;
static int celEstado, celDireto, celSalvo;
enum { CEL_AIO_TEMPORARIO, CEL_AIO_INSTALADO, CEL_AIO_LOCAL, CEL_AIO_CONTA, CEL_AIO_SINCRONIZANDO, CEL_AIO_NAO_SALVO };
static char buscaTermo[128];
// 1,8 MiB: so existe depois do primeiro historico lido (loadHistory). Quem le
// passa por histCount, que so deixa de ser 0 com o vetor alocado.
static AddonAioRequest (*histMem)[10];
static AddonAioRequest (*histGarantir(void))[10] {
  if (!histMem) histMem = calloc(1, sizeof *histMem);
  return histMem;
}
#define histCache (*histGarantir())
static int histCount, histSel = -1;
static int nuvioSyncState;
static unsigned nuvioSyncGeracao, nuvioSyncPedido;
typedef struct {
  unsigned geracao, pedido;
  char token[3000], usuario[96];
  char *payload;
  int local;
} AioEnvio;
static atomic_int nuvioSyncBusy;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int ocupado, entregue, entregaInstalar, entregaOp;
static unsigned entregaGeracao;
// O retrato que o fio entrega E o `s` do proprio fio (troca de dono sob `trava`),
// solto quando a tela consome. Antes era uma copia fixa de 1,4 MiB.
static AioSnapshot *entregaMem;
#define entrega (*entregaMem)
static char entregaBase[2048];
static int entregaWriteConflict, entregaWriteOk, entregaAuthMode, entregaSearchNeedsAuth, entregaDiscardPass;
static int entregaHasParent, entregaHasVariants, entregaNTouched, entregaHasFmtPreview, entregaOpHttp, entregaOpRetry;
static char *entregaRawJson, *entregaAfterJson, *entregaR1Json;
static size_t entregaRawLen, entregaAfterLen, entregaR1Len;
static char entregaTouchedPaths[AIO_EDIT_MAX_PATHS][128], entregaConflictPath[128], entregaCreatedUuid[128], entregaCreatedAuth[2048], entregaVariantSummary[64];
static char proximaEp[1024];
static AioStatusCatalog *entregaStatusCat;
static AioRemoteCatalogList *entregaRemoteCats;
static AioFormatPreview entregaFmtPreview;
static AioHealthResult *entregaHealthRes;
static AioSyncResolveResult *entregaSyncRes;
static AioVariantsEvalResult *entregaVariantsRes;
static AioCommunityList *entregaCommunity;

typedef struct {
  unsigned geracao;
  int op, instalar, diagnostic, forceOverwrite, authMode, pendingSessionUpgrade, nTouched, scopePerfil;
  int hasUserData;
  AioUsenetDiag fallbackUsenet;
  char base[2048], host[256], apiBase[1024], id[128], tipo[32];
  char instalarUuid[128];
  char auth[2048], authOrigin[256], authApiBase[1024], scope[96], scopeUser[128], createPassword[768];
  char *r0Json, *payloadJson;
  size_t r0Len, payloadLen;
  char touchedPaths[AIO_EDIT_MAX_PATHS][128];
} Pedido;

static void wipeBuf(void *p, size_t n) {
  volatile unsigned char *v = p;
  while (n--) *v++ = 0;
}
static int mesmoApiBase(const char *a, const char *b) {
  if (!a || !b || !a[0] || !b[0]) return 0;
  size_t la = strlen(a), lb = strlen(b);
  while (la > 1 && a[la - 1] == '/') la--;
  while (lb > 1 && b[lb - 1] == '/') lb--;
  return la == lb && !strncmp(a, b, la);
}
static void buildScope(const char *user, int prof, const char *epUrl, const char *cfgId, char *out, size_t n) {
  char raw[1400];
  snprintf(raw, sizeof raw, "%s|%d|%s|%s",
    (user && *user) ? user : "@local", prof, epUrl ? epUrl : "", cfgId ? cfgId : "");
  unsigned long long h = 14695981039346656037ULL;
  for (const unsigned char *p = (const unsigned char *)raw; *p; p++) { h ^= *p; h *= 1099511628211ULL; }
  snprintf(out, n, "aio-%016llx", h);
  wipeBuf(raw, sizeof raw);
}
static void updateScope(void) {
  buildScope(usuario, perfil, apiBase[0] ? apiBase : host, identidade.config_id, sessScope, sizeof sessScope);
}
static void rateCooldownSet(const char *ep, int resource, int retryS, Uint32 agora) {
  if (!ep || !*ep || retryS <= 0) return;
  if (retryS > 3600) retryS = 3600;
  int slot = -1;
  for (int i = 0; i < AIO_RATE_SLOTS; i++) {
    if (rateSlots[i].active && rateSlots[i].resource == resource && !strcmp(rateSlots[i].apiBase, ep)) {
      slot = i; break;
    }
    if (slot < 0 && !rateSlots[i].active) slot = i;
  }
  if (slot < 0) slot = 0;
  rateSlots[slot].active = 1;
  rateSlots[slot].resource = resource;
  rateSlots[slot].retryAfterS = retryS;
  rateSlots[slot].untilMs = agora + (Uint32)retryS * 1000u;
  snprintf(rateSlots[slot].apiBase, sizeof rateSlots[slot].apiBase, "%s", ep);
}
static int rateCooldownRemaining(const char *ep, int resource, Uint32 agora) {
  if (!ep || !*ep) return 0;
  for (int i = 0; i < AIO_RATE_SLOTS; i++) {
    if (!rateSlots[i].active || rateSlots[i].resource != resource || strcmp(rateSlots[i].apiBase, ep)) continue;
    if (SDL_TICKS_PASSED(agora, rateSlots[i].untilMs)) { rateSlots[i].active = 0; return 0; }
    Uint32 left = rateSlots[i].untilMs - agora;
    return (int)((left + 999u) / 1000u);
  }
  return 0;
}
static int rateMaxActive(const char *ep, Uint32 agora) {
  if (!ep || !*ep) return 0;
  int mx = 0;
  for (int i = 0; i < AIO_RATE_SLOTS; i++) {
    if (!rateSlots[i].active || strcmp(rateSlots[i].apiBase, ep)) continue;
    if (SDL_TICKS_PASSED(agora, rateSlots[i].untilMs)) { rateSlots[i].active = 0; continue; }
    int s = (int)((rateSlots[i].untilMs - agora + 999u) / 1000u);
    if (s > mx) mx = s;
  }
  return mx;
}
static void rateCooldownClear(const char *ep) {
  for (int i = 0; i < AIO_RATE_SLOTS; i++) {
    if (!ep || !*ep || !strcmp(rateSlots[i].apiBase, ep)) rateSlots[i].active = 0;
  }
  proximaConsulta = 0;
  proximaEp[0] = 0;
}
static const char *const gruposNome[]={"Resolução e qualidade","Tamanho e bitrate","Idiomas","Cache e tipos de fonte","Semeadores","Regex e palavras-chave","Ordenação","Formatador","Proxy","Serviços e preferências"};
static int regraPertence(const AioRegra *r) {
  static const int grupos[]={0,1,2,3,3,4,5,6,7,8};
  int seed=strstr(r->nome,"Seeder")!=NULL || strstr(r->nome,"seeder")!=NULL;
  return regraSelecionada>=0 && regraSelecionada<10 && r->grupo==grupos[regraSelecionada] &&
    (r->grupo!=3 || seed==(regraSelecionada==4));
}
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static int conectada(void) { return snap.valida && !soManifesto; }
static const char *configStatus(void) {
  return snap.configurada && snap.configEmbedded ? i18n("Configuração do manifesto") :
    snap.configurada && !soManifesto ? i18n("Configuração conectada") :
    snap.configAccess==AIO_RESTRICTED ? i18n("Configuração restrita; streams disponíveis") : i18n("Somente manifesto");
}
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static float janelaCatalogos(void) { return janela(4,snap.catalogos,5,pagina==CATALOGOS); }
int aioui_detectar(int i) {
  return i >= 0 && (!strncasecmp(addons_nome(i),"AIOStreams",10) ||
    !strncasecmp(addons_id_manifesto(i),"aiostreams",10) ||
    !strncasecmp(addons_id_manifesto(i),AIO_ID_PREFIX,sizeof AIO_ID_PREFIX-1));
}
// A marca do add-on nas linhas dos Ajustes: o quadro e o desenho dela (o PNG
// tem um terco de margem transparente de cada lado).
void aioui_marca(GfxRect r, float a) {
  GLuint logo = tex_obter(arteLogo);
  gfx_cor(r, 12.0f / r.h, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
  if (logo) gfx_rect((GfxRect){ r.x - r.w * 0.17f, r.y - r.h * 0.17f, r.w * 1.34f, r.h * 1.34f }, logo, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, a);
  else gfx_icone((GfxRect){ r.x + r.w * 0.22f, r.y + r.h * 0.22f, r.w * 0.56f, r.h * 0.56f }, "aj_layers", GFX_TOK_RGB(NV_C_GLASS_FG), a);
}
int aioui_instancias(int *indices, int max) {
  int n = addons_n(), found = 0;
  for (int i = 0; i < n; i++) {
    if (!aioui_detectar(i)) continue;
    if (indices && found < max) indices[found] = i;
    found++;
  }
  return found;
}
static int primeiro(void) { for(int i=0;i<addons_n();i++) if(aioui_detectar(i)) return i; return -1; }
int aioui_instancia_ativa(void) {
  if (instanciaSelecionada >= 0 && instanciaSelecionada < addons_n() &&
      aioui_detectar(instanciaSelecionada) && instanciaVersao == addons_versao()) {
    return instanciaSelecionada;
  }
  instanciaSelecionada = primeiro();
  instanciaVersao = addons_versao();
  return instanciaSelecionada;
}
int aioui_selecionar_instancia(int addon) {
  if (addon < 0 || addon >= addons_n() || !aioui_detectar(addon)) return 0;
  instanciaSelecionada = addon;
  instanciaVersao = addons_versao();
  if (aberto) aioui_abrir(addon);
  return 1;
}
int aioui_instancia_rotulo(int addon, char *out, size_t n) {
  if (!out || !n || addon < 0 || addon >= addons_n() || !aioui_detectar(addon)) return 0;
  const char *nome = addons_nome(addon);
  const char *rawBase = addons_base(addon);
  char orig[256] = "";
  AioIdentidade id = {0};
  char mUrl[2048] = "";
  if (rawBase && *rawBase) {
    nv_addon_url(mUrl, sizeof mUrl, rawBase, "/manifest.json");
    aio_url(mUrl, orig, sizeof orig);
    aio_identidade_url(mUrl, &id);
  }
  if (orig[0] && id.variant[0]) snprintf(out, n, "%s · %s (%s)", nome[0]?nome:"AIOStreams", orig, id.variant);
  else if (orig[0]) snprintf(out, n, "%s · %s", nome[0]?nome:"AIOStreams", orig);
  else snprintf(out, n, "%s", nome[0]?nome:"AIOStreams");
  return 1;
}
static void qrAtual(void) {
  const char *ep = apiBase[0] ? apiBase : host;
  snprintf(configure, sizeof configure, "%s/stremio/configure", ep);
}
static int editSchemaSecretPath(const char *path) {
  if (!path || strncmp(path, "presets.", 8)) return 0;
  const char *idxP = path + 8;
  char *end = NULL;
  long idx = strtol(idxP, &end, 10);
  if (!end || strncmp(end, ".options.", 9) != 0 || !end[9]) return 0;
  const char *optId = end + 9;
  const char *src = editState.draftJson ? editState.draftJson : editState.r0Json;
  size_t len = editState.draftJson ? editState.draftLen : editState.r0Len;
  if (!src || !len || !editState.statusCat || !editState.statusCat->loaded) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  char type[64] = "";
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    char pp[64]; snprintf(pp, sizeof pp, "presets.%ld.type", idx);
    aiojson_node_str(aiojson_path(d.root, pp), type, sizeof type);
  }
  aiojson_arena_free(&a);
  if (!type[0]) return 0;
  for (int i = 0; i < editState.statusCat->nPresets; i++) {
    const AioMarketplacePreset *mp = &editState.statusCat->presets[i];
    if (strcmp(mp->type, type)) continue;
    for (int j = 0; j < mp->nOptions; j++) {
      const AioPresetOption *op = &mp->options[j];
      if (!strcmp(op->id, optId)) return op->secret || !strcmp(op->type, "password");
    }
  }
  return 0;
}
#define LEVE_MARCA "Nuvio: rede fraca"
static void leveAbrir(void);
static void leveAposAplicar(Uint32 agora);
/* Instância que esconde a chave devolve vazio, máscara ou {{modelo}}. */
static int leveChaveValida(const char *k) {
  size_t n = strlen(k);
  if (n < 20 || n >= 199) return 0;
  for (; *k; k++) if (!isalnum((unsigned char)*k) && *k != '-' && *k != '_') return 0;
  return 1;
}
/* Filha de outra configuração: com "inherit" (o padrão) o AIOStreams troca as
 * nossas regras pelas da principal. O ajuste do campo vence o do grupo. */
static int leveHerda(const AioJsonNode *root, const char *grupo, const char *campo) {
  const AioJsonNode *p = aiojson_path(root, "parentConfig");
  char v[16] = "inherit", c[112];
  if (!p || p->type != AIOJSON_OBJECT) return 0;
  snprintf(c, sizeof c, "parentConfig.mergeStrategies.%s", grupo);
  const AioJsonNode *m = aiojson_path(root, c);
  if (m) aiojson_node_str(m, v, sizeof v);
  snprintf(c, sizeof c, "parentConfig.mergeStrategies.fieldOverrides.%s", campo);
  m = aiojson_path(root, c);
  if (m) aiojson_node_str(m, v, sizeof v);
  return !strcmp(v, "inherit");
}
static int leveRegra(const AioJsonNode *root, int *idx) {
  const AioJsonNode *a = aiojson_path(root, "excludedStreamExpressions");
  int i = 0, b;
  if (a && a->type == AIOJSON_ARRAY) for (const AioJsonElem *e = a->u.arr.first; e; e = e->next, i++) {
    char x[512];
    const AioJsonNode *o = e->val && e->val->type == AIOJSON_OBJECT ? aiojson_obj_get(e->val, "expression") : e->val;
    if (!aiojson_node_str(o, x, sizeof x) || !strstr(x, LEVE_MARCA)) continue;
    b = 1;
    if (e->val->type == AIOJSON_OBJECT) aiojson_node_bool(aiojson_obj_get(e->val, "enabled"), &b);
    if (idx) *idx = i;
    return b;
  }
  return 0;
}
/* O que está gravado no servidor (r0), nunca o rascunho: regra valendo e chaves. */
static void leveRefreshServidor(const AioJsonDoc *d) {
  editState.cachedLeveServidor = leveRegra(d->root, NULL);
  /* Serviços herdados: a chave que vale é a da principal, não a daqui. */
  const AioJsonNode *a = leveHerda(d->root, "services", "services") ? NULL : aiojson_path(d->root, "services");
  if (a && a->type == AIOJSON_ARRAY) for (const AioJsonElem *e = a->u.arr.first; e; e = e->next) {
    char id[32] = "", k[200] = "";
    int b = 0;
    if (!e->val || e->val->type != AIOJSON_OBJECT) continue;
    aiojson_node_str(aiojson_obj_get(e->val, "id"), id, sizeof id);
    aiojson_node_bool(aiojson_obj_get(e->val, "enabled"), &b);
    int s = !strcasecmp(id, "realdebrid") ? 1 : !strcasecmp(id, "torbox") ? 2 : 0;
    if (!b || !s) continue;
    if (aiojson_node_str(aiojson_path(e->val, "credentials.apiKey"), k, sizeof k) && leveChaveValida(k))
      editState.cachedLeveChaves |= s;
    wipeBuf(k, sizeof k);
  }
}
static void leveRefresh(const AioJsonDoc *d) {
  int64_t g = 0;
  editState.cachedLeveLigada = leveRegra(d->root, &editState.cachedLeveIdx);
  editState.cachedLeveHerda = leveHerda(d->root, "filters", "excludedStreamExpressions");
  if (!leveHerda(d->root, "sorting", "resultLimits") &&
      aiojson_node_int64(d, aiojson_path(d->root, "resultLimits.global"), &g) && g > 0 && g < 100000)
    editState.cachedLimiteGlobal = (int)g;
}
static void editRefreshCache(void) {
  editState.cachedLeveIdx = -1;
  editState.cachedLeveLigada = editState.cachedLeveChaves = editState.cachedLimiteGlobal = 0;
  editState.cachedLeveServidor = editState.cachedLeveHerda = 0;
  editState.cachedPendingCount = 0;
  editState.cachedDiffN = 0;
  editState.cachedExcludeUncached = snap.regraUncached;
  editState.cachedCleanResults = -1;
  memset(&editState.cachedUsenetDiag, 0, sizeof editState.cachedUsenetDiag);
  for (int i = 0; i < AIO_MAX; i++) editState.cachedPresetActive[i] = -1;
  const char *viewSrc = editState.draftJson ? editState.draftJson : editState.r0Json;
  size_t viewLen = editState.draftJson ? editState.draftLen : editState.r0Len;
  if (!viewSrc || !viewLen) {
    if (snap.configurada) editState.cachedUsenetDiag = snap.usenet;
    return;
  }
  aio_diagnose_usenet(viewSrc, &editState.cachedUsenetDiag);
  if (!editState.arenaReady && !aiojson_arena_init(&editState.arena, AIOJSON_DEFAULT_ARENA_CAP)) return;
  editState.arenaReady = 1;
  aiojson_arena_reset(&editState.arena);
  AioJsonDoc dV;
  if (aiojson_parse(&editState.arena, viewSrc, viewLen, &dV) == AIOJSON_OK && dV.root) {
    int b = 0;
    if (aiojson_node_bool(aiojson_path(dV.root, "excludeUncached"), &b)) editState.cachedExcludeUncached = b;
    if (aiojson_node_bool(aiojson_path(dV.root, "cleanResults"), &b)) editState.cachedCleanResults = b;
    leveRefresh(&dV);
    if (!editState.draftJson) leveRefreshServidor(&dV);
    for (int i = 0; i < snap.addons && i < AIO_MAX; i++) {
      if (snap.addon[i].legenda) continue;
      char pPath[48]; snprintf(pPath, sizeof pPath, "presets.%d.enabled", i);
      if (aiojson_node_bool(aiojson_path(dV.root, pPath), &b)) editState.cachedPresetActive[i] = b;
    }
  }
  if (editState.r0Json && editState.draftJson) {
    AioJsonDoc dS;
    aiojson_arena_reset(&editState.arena);
    if (aiojson_parse(&editState.arena, editState.r0Json, editState.r0Len, &dS) == AIOJSON_OK && dS.root) leveRefreshServidor(&dS);
  }
  if (editState.r0Json && editState.draftJson && editState.nTouched > 0) {
    aiojson_arena_reset(&editState.arena);
    AioJsonDoc d0, dD;
    if (aiojson_parse(&editState.arena, editState.r0Json, editState.r0Len, &d0) == AIOJSON_OK &&
        aiojson_parse(&editState.arena, editState.draftJson, editState.draftLen, &dD) == AIOJSON_OK) {
      const char *ptrs[AIO_EDIT_MAX_PATHS];
      for (int i = 0; i < editState.nTouched; i++) ptrs[i] = editState.touchedPaths[i];
      editState.cachedDiffN = aiojson_diff_paths(&editState.arena, &d0, &dD, ptrs, (size_t)editState.nTouched,
                                                 editState.cachedDiffs, AIO_EDIT_MAX_PATHS);
      for (int i = 0; i < editState.cachedDiffN; i++) {
        if (editSchemaSecretPath(editState.cachedDiffs[i].path)) {
          snprintf(editState.cachedDiffs[i].before, sizeof editState.cachedDiffs[i].before, "***");
          snprintf(editState.cachedDiffs[i].after, sizeof editState.cachedDiffs[i].after, "***");
        }
      }
      editState.cachedPendingCount = editState.cachedDiffN;
    }
  }
}
static void freeStatusCat(void) {
  free(editState.statusCat);
  editState.statusCat = NULL;
}
static void editWipe(void) {
  AioStatusCatalog *keptStatus = editState.statusCat;
  if (editState.r0Json) { wipeBuf(editState.r0Json, editState.r0Len); free(editState.r0Json); }
  if (editState.draftJson) { wipeBuf(editState.draftJson, editState.draftLen); free(editState.draftJson); }
  if (editState.r1ConflictJson) { wipeBuf(editState.r1ConflictJson, editState.r1ConflictLen); free(editState.r1ConflictJson); }
  if (editState.undoR0Json) { wipeBuf(editState.undoR0Json, editState.undoR0Len); free(editState.undoR0Json); }
  if (editState.undoAppliedJson) { wipeBuf(editState.undoAppliedJson, editState.undoAppliedLen); free(editState.undoAppliedJson); }
  free(editState.remoteCats);
  free(editState.healthResult);
  free(editState.syncResult);
  free(editState.variantsResult);
  free(editState.communityList);
  if (editState.arenaReady) aiojson_arena_free(&editState.arena);
  memset(&editState, 0, sizeof editState);
  editState.statusCat = keptStatus;
  editState.cachedExcludeUncached = -1;
  editState.cachedCleanResults = -1;
  for (int i = 0; i < AIO_MAX; i++) editState.cachedPresetActive[i] = -1;
  subModo = SUB_NENHUM; subConfirmDel = 0;
}
static void clearAuthorization(void) {
  if (sessScope[0]) rede_aio_sessao_limpar(sessScope);
  wipeBuf(configAuth, sizeof configAuth);
  wipeBuf(configUuid, sizeof configUuid);
  configOrigin[0] = 0;
  configApiBase[0] = 0;
  authMode = AIO_AUTH_NONE;
  pendingSessionUpgrade = 0;
  searchNeedsAuth = 0;
  editWipe();
  aiopair_close();
}
static void instanceHost(const char *originOrBase) {
  char parsedOrig[256] = "", parsedBase[1024] = "";
  if (aio_url(originOrBase, parsedOrig, sizeof parsedOrig) &&
      aio_api_base(originOrBase, parsedBase, sizeof parsedBase)) {
    if (strcasecmp(host, parsedOrig) || strcmp(apiBase, parsedBase)) {
      freeStatusCat();
      clearAuthorization();
    }
    snprintf(host, sizeof host, "%s", parsedOrig);
    snprintf(apiBase, sizeof apiBase, "%s", parsedBase);
    updateScope();
  }
}
static void loadHistory(void) {
  AddonAioRequest *buf = calloc(40, sizeof *buf);
  if (!buf) return;
  AddonAioRequest *m = buf, *se = buf + 10, *merged = buf + 20;
  int nm = indice >= 0 ? addons_aio_history(indice, "movie", m, 10) : 0;
  int ns = indice >= 0 ? addons_aio_history(indice, "series", se, 10) : 0;
  int tot = 0, ord[20];
  for (int i = 0; i < nm && tot < 20; i++) { merged[tot] = m[i]; ord[tot] = tot; tot++; }
  for (int i = 0; i < ns && tot < 20; i++) { merged[tot] = se[i]; ord[tot] = tot; tot++; }
  for (int i = 0; i < tot; i++) {
    for (int j = i + 1; j < tot; j++) {
      if (merged[ord[j]].completed > merged[ord[i]].completed) {
        int t = ord[i]; ord[i] = ord[j]; ord[j] = t;
      }
    }
  }
  histCount = !histGarantir() ? 0 : tot > 10 ? 10 : tot;
  for (int i = 0; i < histCount; i++) histCache[i] = merged[ord[i]];
  if (histSel >= histCount) histSel = histCount - 1;
  free(buf);
}
static void buscarComScope(AioSnapshot *s, const char *u, const char *auth, const char *scope,
                           int k, char **corpo, char **hdrOut) {
  RedeResposta r = {0};
  char scopeHdr[144] = "";
  if (scope && *scope) snprintf(scopeHdr, sizeof scopeHdr, "X-Nuvio-Aio-Scope: %s", scope);
  const char *h[6]; int hn = 0;
  h[hn++] = "User-Agent: AIO-NuvioLegacy";
  h[hn++] = "Cache-Control: no-cache, no-store";
  if (auth && *auth) h[hn++] = auth;
  if (scopeHdr[0]) h[hn++] = scopeHdr;
  h[hn] = NULL;
  RedePedido p = {.url = u, .cabecalhos = h, .prazo_ms = 12000, .max_bytes = 1024 * 1024, .seguir = 0};
  rede_pedir(&p, &r);
  if (s) {
    s->http[k] = r.status; s->ms[k] = (int)r.ms;
    s->retry[k] = r.status == 429 && r.retry_after_s <= 0 ? 60 : r.retry_after_s;
    AioCapability *cap = k == 0 ? &s->manifestAccess : k == 2 ? &s->configAccess : k == 5 ? &s->searchAccess : NULL;
    if (cap) aio_capability(cap, r.status);
  }
  const char *kind[] = {"manifest", "status", "config", "stream", "subtitles", "search"};
  printf("[aio] request=%s identity=%s url=REDACTED status=%d bytes=%zu transport=%d shape=%s\n",
    kind[k], (auth && *auth) ? "basic" : (scope && *scope) ? "session" : "manifest",
    r.status, r.corpo ? strlen(r.corpo) : 0, r.erro,
    r.corpo && *r.corpo == '{' ? "object" : r.corpo && *r.corpo == '[' ? "array" : "other");
  fflush(stdout);
  if (hdrOut && r.cabecalhos) { *hdrOut = r.cabecalhos; r.cabecalhos = NULL; }
  if (corpo && r.erro == REDE_OK && r.status >= 200 && r.status < 300) { *corpo = r.corpo; r.corpo = NULL; }
  rede_resposta_limpar(&r);
}
static void pedirJson(const char *metodo, const char *u, const char *auth, const char *scope,
                      const char *bodyIn, size_t bodyLen, int *statusOut, int *retryOut,
                      char **bodyOut, char **hdrOut) {
  RedeResposta r = {0};
  char scopeHdr[144] = "";
  if (scope && *scope) snprintf(scopeHdr, sizeof scopeHdr, "X-Nuvio-Aio-Scope: %s", scope);
  const char *h[7]; int hn = 0;
  h[hn++] = "User-Agent: AIO-NuvioLegacy";
  h[hn++] = "Cache-Control: no-cache, no-store";
  if (bodyIn) h[hn++] = "Content-Type: application/json";
  if (auth && *auth) h[hn++] = auth;
  if (scopeHdr[0]) h[hn++] = scopeHdr;
  h[hn] = NULL;
  RedePedido p = {.url = u, .metodo = metodo, .cabecalhos = h, .corpo = bodyIn,
                  .n_corpo = bodyIn ? bodyLen : 0, .prazo_ms = 12000, .max_bytes = 1024 * 1024, .seguir = 0};
  rede_pedir(&p, &r);
  if (statusOut) *statusOut = r.status;
  if (retryOut) *retryOut = r.status == 429 && r.retry_after_s <= 0 ? 60 : r.retry_after_s;
  if (hdrOut && r.cabecalhos) { *hdrOut = r.cabecalhos; r.cabecalhos = NULL; }
  if (bodyOut && r.erro == REDE_OK && r.status >= 200 && r.status < 300 && r.corpo) { *bodyOut = r.corpo; r.corpo = NULL; }
  rede_resposta_limpar(&r);
}
/* O servidor le o Authorization antes do cookie e responde 401 sem olhar a
 * sessao: o manifesto traz a senha cifrada, que /user recusa. Com login pelo
 * celular vai so a sessao, como na leitura. */
static void credencialSessao(const char *url, const char *scope, const char **auth) {
  char cookie[512] = "";
  if (scope && *scope && rede_aio_sessao_cabecalho(scope, url, cookie, sizeof cookie)) *auth = NULL;
  wipeBuf(cookie, sizeof cookie);
}
static int manifestConfig(AioSnapshot *s, const char *manifest) {
  char *expanded = nv_longa_expandir(manifest);
  const char *u = expanded ? expanded : manifest, *path = strstr(u, "://");
  int ok = 0;
  if (path) {
    path = strchr(path + 3, '/');
    if (path) {
      const char *last = strstr(path, "/manifest.json");
      const char *begin = last;
      if (begin) { while (begin > path && begin[-1] != '/') begin--; }
      size_t len = begin && last ? (size_t)(last - begin) : 0;
      if (len && len <= 1024 * 1024) {
        char *raw = calloc(1, len + 1); size_t n = 0; unsigned bits = 0; int count = 0, valid = 1;
        if (raw) {
          const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
          for (size_t i = 0; i < len; i++) {
            unsigned char c = begin[i];
            if (c == '%' && i + 2 < len && isxdigit((unsigned char)begin[i + 1]) && isxdigit((unsigned char)begin[i + 2])) {
              char hex[3] = {begin[i + 1], begin[i + 2], 0}; c = (unsigned char)strtoul(hex, NULL, 16); i += 2;
            }
            if (c == '=') break;
            if (c == '-') c = '+'; else if (c == '_') c = '/';
            const char *v = c ? strchr(alphabet, c) : NULL;
            if (!v) { valid = 0; break; }
            bits = (bits << 6) | (unsigned)(v - alphabet); count += 6;
            if (count >= 8) { count -= 8; raw[n++] = (char)(bits >> count); }
          }
          const char *trimmed = raw;
          while (*trimmed && isspace((unsigned char)*trimmed)) trimmed++;
          if (valid && n && aio_json_valid(raw) && *trimmed == '{') {
            aio_configuracao(s, trimmed); ok = s->configurada;
            if (ok) { s->configAccess = AIO_UNKNOWN; s->configEmbedded = 1; }
          }
          wipeBuf(raw, len + 1); free(raw);
        }
      }
    }
  }
  if (expanded) { wipeBuf(expanded, strlen(expanded)); free(expanded); }
  return ok;
}
static int extractRawUserData(const char *body, size_t bodyLen, char **outJson, size_t *outLen,
                              int *hasParent, int *hasVariants, char *varSum, size_t nSum) {
  AioJsonArena a;
  if (!aiojson_arena_init(&a, AIOJSON_DEFAULT_ARENA_CAP)) return 0;
  AioJsonDoc d;
  int ok = 0;
  if (aiojson_parse_user_raw(&a, body, bodyLen, &d, hasParent, hasVariants, varSum, nSum) == AIOJSON_OK && d.src && d.len) {
    char *copy = malloc(d.len + 1);
    if (copy) {
      memcpy(copy, d.src, d.len); copy[d.len] = 0;
      *outJson = copy; *outLen = d.len; ok = 1;
    }
  }
  aiojson_arena_free(&a);
  return ok;
}
static void *worker(void *arg) {
  Pedido *p = arg;
  AioSnapshot *s = calloc(1, sizeof *s);
  char *body = NULL, *hdrs = NULL;
  char url[3072], auth[4096] = "", wCreatedAuth[2048] = "";
  const char *ep = p->apiBase[0] ? p->apiBase : p->host;
  char *rawCopy = NULL, *afterCopy = NULL, *r1Copy = NULL;
  size_t rawLen = 0, afterLen = 0, r1Len = 0;
  int wConflict = 0, wOk = 0, wMode = p->authMode, wSearchAuth = 0, wDiscard = 0;
  int wParent = 0, wVariants = 0, wTouched = 0;
  char wConflictPath[128] = "", wUuid[128] = "", wVarSum[64] = "";
  char wPaths[AIO_EDIT_MAX_PATHS][128];
  memset(wPaths, 0, sizeof wPaths);
  AioStatusCatalog *wStatusCat = NULL;
  AioRemoteCatalogList *wRemoteCats = NULL;
  AioFormatPreview wFmtPreview = {0};
  int wHasFmtPreview = 0, wOpHttp = 0, wOpRetry = 0;
  AioHealthResult *wHealthRes = NULL;
  AioSyncResolveResult *wSyncRes = NULL;
  AioVariantsEvalResult *wVariantsRes = NULL;
  AioCommunityList *wCommunity = NULL;

  if (s) {
    s->estatisticas = s->erros = s->filtrados = -1;
    snprintf(s->host, sizeof s->host, "%s", p->host);
    snprintf(s->apiBase, sizeof s->apiBase, "%s", ep);

    if (p->op == AIO_OP_LOGOUT_SESSION) {
      if (!strncmp(ep, "https://", 8) && aio_transporte_permite_edicao()) {
        snprintf(url, sizeof url, "%s/api/v1/user/session", ep);
        int st = 0;
        pedirJson("DELETE", url, NULL, p->scope, NULL, 0, &st, NULL, &body, NULL);
        free(body); body = NULL;
      }
      if (p->scope[0]) rede_aio_sessao_limpar(p->scope);
    } else if (p->op == AIO_OP_CREATE_USER) {
      if (!strncmp(ep, "https://", 8) && aio_transporte_permite_edicao()) {
        char *cBody = NULL; size_t cLen = 0;
        if (aio_user_create_body("{}", p->createPassword, &cBody, &cLen)) {
          snprintf(url, sizeof url, "%s/api/v1/user", ep);
          int st = 0, rt = 0;
          pedirJson("POST", url, NULL, p->scope, cBody, cLen, &st, &rt, &body, &hdrs);
          s->http[2] = st; s->retry[2] = rt;
          if (body && aio_user_created_info(body, wUuid, sizeof wUuid)) {
            char newScope[96] = "", cookieVal[256] = "";
            buildScope(p->scopeUser, p->scopePerfil, ep, wUuid, newScope, sizeof newScope);
            int hasSess = 0;
            if (hdrs && aio_extrair_cookie_sessao(hdrs, strlen(hdrs), cookieVal, sizeof cookieVal)) {
              rede_aio_sessao_definir(newScope, url, cookieVal, -1);
              wipeBuf(cookieVal, sizeof cookieVal);
              hasSess = 1;
            }
            free(body); body = NULL; free(hdrs); hdrs = NULL;
            char creds[1024] = "";
            snprintf(creds, sizeof creds, "%s:%s", wUuid, p->createPassword);
            if (aio_basic(creds, auth, sizeof auth)) {
              if (!hasSess) {
                snprintf(url, sizeof url, "%s/api/v1/user/session", ep);
                static const char sessJson[] = "{\"remember\":false}";
                int sst = 0;
                pedirJson("POST", url, auth, newScope, sessJson, sizeof sessJson - 1, &sst, NULL, &body, &hdrs);
                if (sst >= 200 && sst < 300 && aio_session_response_valid(body)) {
                  if (hdrs && aio_extrair_cookie_sessao(hdrs, strlen(hdrs), cookieVal, sizeof cookieVal)) {
                    rede_aio_sessao_definir(newScope, url, cookieVal, -1);
                    wipeBuf(cookieVal, sizeof cookieVal);
                  }
                  hasSess = 1;
                }
                free(body); body = NULL; free(hdrs); hdrs = NULL;
              }
              snprintf(url, sizeof url, "%s/api/v1/user?raw=true", ep);
              if (hasSess) {
                buscarComScope(s, url, NULL, newScope[0] ? newScope : NULL, 2, &body, NULL);
                if (!body && newScope[0]) rede_aio_sessao_limpar(newScope);
              }
              if (!body) {
                hasSess = 0;
                buscarComScope(s, url, auth, NULL, 2, &body, NULL);
              }
              if (body) {
                aio_configuracao(s, body);
                extractRawUserData(body, strlen(body), &rawCopy, &rawLen, &wParent, &wVariants, wVarSum, sizeof wVarSum);
                wipeBuf(body, strlen(body)); free(body); body = NULL;
                if (hasSess) { wMode = AIO_AUTH_SESSION; wDiscard = 1; }
                else if (s->configAccess == AIO_AVAILABLE && strlen(auth) < sizeof wCreatedAuth) {
                  wMode = AIO_AUTH_BASIC; wDiscard = 0;
                  memcpy(wCreatedAuth, auth, strlen(auth) + 1);
                }
              }
              snprintf(url, sizeof url, "%s/api/v1/status", ep);
              buscarComScope(s, url, NULL, NULL, 1, &body, NULL);
              if (body) {
                aio_status(s, body);
                if (!wStatusCat) wStatusCat = calloc(1, sizeof *wStatusCat);
                if (wStatusCat) aio_status_catalog(body, wStatusCat);
                free(body); body = NULL;
              }
              if (s->http[1] >= 200 && s->http[1] < 300) s->valida = 1;
              if (s->valida && s->configAccess == AIO_AVAILABLE) s->configurada = 1;
            }
            wipeBuf(creds, sizeof creds); wipeBuf(auth, sizeof auth);
          }
          free(body); body = NULL; free(hdrs); hdrs = NULL;
          wipeBuf(cBody, cLen); free(cBody);
        }
      }
      wipeBuf(p->createPassword, sizeof p->createPassword);
    } else if ((p->op == AIO_OP_APPLY_DRAFT || p->op == AIO_OP_UNDO_SAVE) && p->r0Json && p->payloadJson) {
      const char *reqApi = p->authApiBase[0] ? p->authApiBase : ep;
      int sameApi = mesmoApiBase(ep, reqApi);
      const char *authUse = (p->auth[0] && sameApi && !strncmp(ep, "https://", 8)) ? p->auth : NULL;
      const char *scopeUse = (p->scope[0] && !strncmp(ep, "https://", 8)) ? p->scope : NULL;
      snprintf(url, sizeof url, "%s/api/v1/user?raw=true", ep);
      int st = 0, rt = 0;
      const char *authBasic = authUse;
      credencialSessao(url, scopeUse, &authUse);
      pedirJson("GET", url, authUse, scopeUse, NULL, 0, &st, &rt, &body, NULL);
      /* 400/401 é sessão recusada; 403 ou 5xx passa sozinho e não a apaga. */
      if (authBasic && !authUse && (st == 400 || st == 401)) {
        authUse = authBasic; scopeUse = NULL;
        pedirJson("GET", url, authUse, NULL, NULL, 0, &st, &rt, &body, NULL);
        if (body) { rede_aio_sessao_limpar(p->scope); wMode = AIO_AUTH_BASIC; }
      }
      s->http[2] = st; s->retry[2] = rt;
      char *r1Data = NULL; size_t r1DataLen = 0;
      if (body && extractRawUserData(body, strlen(body), &r1Data, &r1DataLen, &wParent, &wVariants, wVarSum, sizeof wVarSum)) {
        AioJsonArena ra;
        if (aiojson_arena_init(&ra, AIOJSON_DEFAULT_ARENA_CAP)) {
          const char *ptrs[AIO_EDIT_MAX_PATHS];
          for (int i = 0; i < p->nTouched && i < AIO_EDIT_MAX_PATHS; i++) ptrs[i] = p->touchedPaths[i];
          char *merged = NULL; size_t mergedLen = 0;
          AioJsonReconcileStatus rs = aiojson_reconcile(
            &ra, p->r0Json, p->r0Len, p->payloadJson, p->payloadLen,
            r1Data, r1DataLen, ptrs, (size_t)p->nTouched, p->forceOverwrite,
            wConflictPath, sizeof wConflictPath, &merged, &mergedLen);
          if (rs == AIOJSON_RECONCILE_CONFLICT && !p->forceOverwrite) {
            wConflict = 1;
            r1Copy = r1Data; r1Len = r1DataLen; r1Data = NULL;
          } else {

            char *putBody = NULL; size_t putLen = 0;
            if (merged && aiojson_build_put_body(&ra, merged, mergedLen, &putBody, &putLen)) {
              char *afterBody = NULL;
              if (!r1Copy && r1Data) { r1Copy = r1Data; r1Len = r1DataLen; r1Data = NULL; }
              free(body); body = NULL;
              snprintf(url, sizeof url, "%s/api/v1/user", ep);
              pedirJson("PUT", url, authUse, scopeUse, putBody, putLen, &st, &rt, &body, NULL);
              s->http[2] = st; s->retry[2] = rt;
              if (st >= 200 && st < 300) {
                free(body); body = NULL;
                snprintf(url, sizeof url, "%s/api/v1/user?raw=true", ep);
                pedirJson("GET", url, authUse, scopeUse, NULL, 0, &st, &rt, &body, NULL);
                s->http[2] = st; s->retry[2] = rt;
                if (body && extractRawUserData(body, strlen(body), &afterBody, &afterLen, &wParent, &wVariants, wVarSum, sizeof wVarSum)) {
                  aio_configuracao(s, body);
                  rawCopy = malloc(afterLen + 1);
                  if (rawCopy) { memcpy(rawCopy, afterBody, afterLen); rawCopy[afterLen] = 0; rawLen = afterLen; }
                  afterCopy = afterBody; afterBody = NULL;
                  wTouched = p->nTouched > AIO_EDIT_MAX_PATHS ? AIO_EDIT_MAX_PATHS : p->nTouched;
                  for (int i = 0; i < wTouched; i++) snprintf(wPaths[i], sizeof wPaths[0], "%s", p->touchedPaths[i]);
                  wOk = 1;
                }
              }
              if (putBody) wipeBuf(putBody, putLen);
            }
          }
          aiojson_arena_free(&ra);
        }
        if (r1Data) { wipeBuf(r1Data, r1DataLen); free(r1Data); }
      }
      if (body) { wipeBuf(body, strlen(body)); free(body); body = NULL; }
    } else if (p->op == AIO_OP_FETCH_CATALOGS || p->op == AIO_OP_PREVIEW_FORMAT || p->op == AIO_OP_HEALTH_TEST ||
               p->op == AIO_OP_SYNC_RESOLVE || p->op == AIO_OP_VARIANTS_EVAL || p->op == AIO_OP_COMMUNITY_LIST) {
      int isHttps = !strncmp(ep, "https://", 8);
      int isLoopHttp = !strncmp(ep, "http://127.0.0.1:", 17) || !strncmp(ep, "http://localhost:", 17);
      if ((isHttps || isLoopHttp) && aio_transporte_permite_edicao()) {
        const char *reqApi = p->authApiBase[0] ? p->authApiBase : ep;
        int sameApi = mesmoApiBase(ep, reqApi);
        const char *authUse = (p->auth[0] && sameApi && isHttps) ? p->auth : NULL;
        const char *scopeUse = (p->scope[0] && isHttps) ? p->scope : NULL;
        if (p->op == AIO_OP_COMMUNITY_LIST) {
          char kind[32] = "templates";
          if (p->id[0]) {
            size_t j = 0;
            for (size_t k = 0; p->id[k] && j < sizeof kind - 1; k++) {
              if (isalnum((unsigned char)p->id[k]) || p->id[k] == '-' || p->id[k] == '_') kind[j++] = p->id[k];
            }
            if (j) kind[j] = 0;
          }
          snprintf(url, sizeof url, "%s/api/v1/community/%s", ep, kind);
          pedirJson("GET", url, NULL, NULL, NULL, 0, &wOpHttp, &wOpRetry, &body, NULL);
          if (body) {
            wCommunity = calloc(1, sizeof *wCommunity);
            if (wCommunity && !aio_parse_community_list(body, wCommunity)) { free(wCommunity); wCommunity = NULL; }
            wipeBuf(body, strlen(body)); free(body); body = NULL;
          }
        } else {
          const char *ud = p->payloadJson ? p->payloadJson : "{}";
          size_t udLen = p->payloadJson ? p->payloadLen : 2;
          AioJsonArena qa;
          if (aiojson_arena_init(&qa, AIOJSON_DEFAULT_ARENA_CAP)) {
            char *reqBody = NULL; size_t reqLen = 0;
            int built = 0;
            if (p->op == AIO_OP_PREVIEW_FORMAT) {
              static const char sampleFmtStream[] =
                "{\"name\":\"4K DV Remux\",\"parsedFile\":{\"resolution\":\"2160p\",\"quality\":\"BluRay REMUX\","
                "\"encode\":\"HEVC\",\"visualTags\":[\"DV\",\"HDR10+\"],\"audioTags\":[\"Atmos\",\"TrueHD\"],"
                "\"audioChannels\":[\"7.1\"],\"languages\":[\"Portuguese\",\"English\"],\"releaseGroup\":\"NUVIO\"},"
                "\"size\":12884901888,\"seeders\":42,\"torrent\":{\"seeders\":42},\"id\":\"sample\",\"type\":\"debrid\",\"addon\":{\"preset\":{\"id\":\"torrentio\",\"type\":\"torrentio\",\"options\":{}},\"manifestUrl\":\"https://example.invalid/manifest.json\",\"enabled\":true,\"name\":\"Torrentio\",\"timeout\":15000},\"service\":{\"id\":\"torbox\",\"cached\":true}}";
              snprintf(url, sizeof url, "%s/api/v1/format", ep);
              built = aiojson_build_format_body(&qa, ud, udLen, sampleFmtStream, sizeof sampleFmtStream - 1, &reqBody, &reqLen);
            } else {
              const char *route = p->op == AIO_OP_FETCH_CATALOGS ? "catalogs"
                : p->op == AIO_OP_HEALTH_TEST ? "health-checks/test"
                : p->op == AIO_OP_SYNC_RESOLVE ? "sync/resolve" : "variants/evaluate";
              snprintf(url, sizeof url, "%s/api/v1/%s%s", ep,
                     (p->op == AIO_OP_HEALTH_TEST || p->op == AIO_OP_VARIANTS_EVAL) ? "user/" : "", route);
              if (p->op == AIO_OP_SYNC_RESOLVE)
                built = aiojson_build_sync_resolve_body(&qa, ud, udLen, &reqBody, &reqLen);
              else if (p->op == AIO_OP_VARIANTS_EVAL)
                built = aiojson_build_variants_eval_body(&qa, ud, udLen, &reqBody, &reqLen);
              else if (p->op == AIO_OP_HEALTH_TEST)
                built = aiojson_build_health_test_body(&qa, ud, udLen, &reqBody, &reqLen);
              else
                built = aiojson_build_user_data_body(&qa, ud, udLen, &reqBody, &reqLen);
            }
            if (built && reqBody) {
              credencialSessao(url, scopeUse, &authUse);
              pedirJson("POST", url, authUse, scopeUse, reqBody, reqLen, &wOpHttp, &wOpRetry, &body, NULL);
              if (body) {
                if (p->op == AIO_OP_FETCH_CATALOGS) {
                  wRemoteCats = calloc(1, sizeof *wRemoteCats);
                  if (wRemoteCats && !aio_parse_catalogs(body, wRemoteCats)) { free(wRemoteCats); wRemoteCats = NULL; }
                } else if (p->op == AIO_OP_PREVIEW_FORMAT) {
                  wHasFmtPreview = aio_parse_format_preview(body, &wFmtPreview);
                } else if (p->op == AIO_OP_HEALTH_TEST) {
                  wHealthRes = calloc(1, sizeof *wHealthRes);
                  if (wHealthRes && !aio_parse_health_test(body, wHealthRes)) { free(wHealthRes); wHealthRes = NULL; }
                  if (wHealthRes) {
                    if (p->hasUserData) aio_health_append_usenet(wHealthRes, ud);
                    else aio_health_append_usenet_diag(wHealthRes, &p->fallbackUsenet);
                  }
                } else if (p->op == AIO_OP_SYNC_RESOLVE) {
                  wSyncRes = calloc(1, sizeof *wSyncRes);
                  if (wSyncRes && !aio_parse_sync_resolve(body, wSyncRes)) { free(wSyncRes); wSyncRes = NULL; }
                } else if (p->op == AIO_OP_VARIANTS_EVAL) {
                  wVariantsRes = calloc(1, sizeof *wVariantsRes);
                  if (wVariantsRes && !aio_parse_variants_eval(body, wVariantsRes)) { free(wVariantsRes); wVariantsRes = NULL; }
                }
                wipeBuf(body, strlen(body)); free(body); body = NULL;
              }
            } else if (p->op == AIO_OP_HEALTH_TEST) {
              AioUsenetDiag udiag = {0};
              int hasDiag = p->hasUserData
                ? (aio_diagnose_usenet(ud, &udiag) && udiag.status != AIO_USENET_NONE)
                : (p->fallbackUsenet.status != AIO_USENET_NONE && (udiag = p->fallbackUsenet, 1));
              if (hasDiag) {
                wHealthRes = calloc(1, sizeof *wHealthRes);
                if (wHealthRes) {
                  wHealthRes->ok = 1;
                  aio_health_append_usenet_diag(wHealthRes, &udiag);
                }
              }
            }
            aiojson_arena_free(&qa);
          }
        }
      }
    } else {
      /* Na primeira instalacao o manifesto so existe depois do GET autenticado.
       * Nunca consultar a base vazia ou aproveitar o manifesto de outra conta. */
      if (p->base[0]) {
        buscarComScope(s, p->base, NULL, NULL, 0, &body, NULL);
        if (body) { aio_manifesto(s, body); free(body); body = NULL; }
      }
      int embedded = s->valida && manifestConfig(s, p->base);
      snprintf(url, sizeof url, "%s/api/v1/status", ep);
      buscarComScope(s, url, NULL, NULL, 1, &body, NULL);
      if (body) {
        aio_status(s, body);
        if (!wStatusCat) wStatusCat = calloc(1, sizeof *wStatusCat);
        if (wStatusCat) aio_status_catalog(body, wStatusCat);
        free(body); body = NULL;
      }

      char manifestOrigin[256] = "";
      int authorized = 0;
      int authFromManifest = 0;
      if (p->auth[0] && aio_url_mesma_origem(p->host, p->authOrigin) && mesmoApiBase(ep, p->authApiBase))
        authorized = !!snprintf(auth, sizeof auth, "%s", p->auth);
      else if (aio_url(p->base, manifestOrigin, sizeof manifestOrigin) && aio_url_mesma_origem(p->host, manifestOrigin)) {
        authorized = aio_autorizacao(p->base, auth, sizeof auth);
        authFromManifest = authorized;
      }

      // Credenciais vindas do manifesto valem apenas para o api_base do
      // manifesto: sob prefixo de proxy a configuracao nao fica na raiz, e
      // credenciais de outra subpath na mesma origem nao sao enviadas.
      const char *reqEp = ep;
      char manifestApi[1024] = "";
      if (authFromManifest) {
        if (aio_api_base(p->base, manifestApi, sizeof manifestApi) && mesmoApiBase(ep, manifestApi)) reqEp = manifestApi;
        else { authorized = 0; auth[0] = 0; }
      }

      int hasSessionCookie = 0;
      if (p->pendingSessionUpgrade && authorized && p->scope[0]) {
        /* Um cookie anterior nao pode autenticar as credenciais recem-digitadas. */
        rede_aio_sessao_limpar(p->scope);
        wMode = AIO_AUTH_NONE;
      } else if (s->valida && !strncmp(ep, "https://", 8) && p->scope[0]) {
        char probeCookie[512] = "";
        snprintf(url, sizeof url, "%s/api/v1/user", ep);
        hasSessionCookie = rede_aio_sessao_cabecalho(p->scope, url, probeCookie, sizeof probeCookie);
        wipeBuf(probeCookie, sizeof probeCookie);
      }

      int podeEntrar = (s->valida || p->instalarUuid[0]) && !strncmp(ep, "https://", 8);
      if (podeEntrar && p->pendingSessionUpgrade && authorized && aio_transporte_permite_edicao()) {
        snprintf(url, sizeof url, "%s/api/v1/user/session", ep);
        static const char sessJson[] = "{\"remember\":false}";
        int sst = 0, retry = 0;
        pedirJson("POST", url, auth, p->scope, sessJson, sizeof sessJson - 1, &sst, &retry, &body, &hdrs);
        if (sst == 429) {
          s->http[2] = sst; s->retry[2] = retry;
          aio_capability(&s->configAccess, sst);
          podeEntrar = 0;
        } else if (sst >= 200 && sst < 300 && aio_session_response_valid(body)) {
          char cookieVal[256] = "";
          if (hdrs && aio_extrair_cookie_sessao(hdrs, strlen(hdrs), cookieVal, sizeof cookieVal)) {
            hasSessionCookie = rede_aio_sessao_definir(p->scope, url, cookieVal, -1);
            wipeBuf(cookieVal, sizeof cookieVal);
          }
        }
        free(body); body = NULL; free(hdrs); hdrs = NULL;
      }

      if (podeEntrar && (authorized || hasSessionCookie)) {
        snprintf(url, sizeof url, "%s/api/v1/user?raw=true", reqEp);
        const char *hdrAuth = hasSessionCookie ? NULL : auth;
        buscarComScope(s, url, hdrAuth, p->scope[0] ? p->scope : NULL, 2, &body, NULL);
        if (!body && hasSessionCookie && authorized && (s->http[2] == 400 || s->http[2] == 401)) {
          buscarComScope(s, url, auth, NULL, 2, &body, NULL);
          if (body) { hasSessionCookie = 0; if (p->scope[0]) rede_aio_sessao_limpar(p->scope); }
        }
        if (body) {
          aio_configuracao(s, body);
          extractRawUserData(body, strlen(body), &rawCopy, &rawLen, &wParent, &wVariants, wVarSum, sizeof wVarSum);
          if (s->configurada && rawCopy && p->instalarUuid[0])
            aio_manifesto_usuario(ep, p->instalarUuid, body, p->base, sizeof p->base);
          if (s->configurada && hasSessionCookie) { wMode = AIO_AUTH_SESSION; wDiscard = 1; }
          else if (s->configurada && authorized) { wMode = AIO_AUTH_BASIC; }
          if (!s->configurada && embedded) { manifestConfig(s, p->base); s->configAccess = AIO_FAILED; }
          wipeBuf(body, strlen(body)); free(body); body = NULL;
        }
        if (p->instalarUuid[0] && p->base[0]) {
          buscarComScope(s, p->base, NULL, NULL, 0, &body, NULL);
          if (body) { aio_manifesto(s, body); wipeBuf(body, strlen(body)); free(body); body = NULL; }
        }
        if (p->diagnostic && p->id[0] && s->searchAtiva) {
          char encoded[512];
          if (nv_addon_id(encoded, sizeof encoded, p->id)) {
            snprintf(url, sizeof url, "%s/api/v1/search?type=%s&id=%s&format=true", ep, p->tipo, encoded);
            const char *searchAuth = authorized ? auth : NULL;
            buscarComScope(s, url, searchAuth, p->scope[0] ? p->scope : NULL, 5, &body, NULL);
            if (s->http[5] == 401) wSearchAuth = 1;
            if (body) {
              aio_search(s, body);
              wipeBuf(body, strlen(body)); free(body); body = NULL;
            }
          }
        }
      }
      wipeBuf(auth, sizeof auth);

      if (s->valida && p->id[0]) {
        char b[2048], encoded[512]; nv_addon_base(p->base, b, sizeof b);
        if (nv_addon_id(encoded, sizeof encoded, p->id) && NV_COUBE(nv_addon_url(url, sizeof url, b, "/stream/%s/%s.json", p->tipo, encoded), url)) {
          buscarComScope(s, url, NULL, NULL, 3, &body, NULL);
          if (body) { aio_resultados(s, body); wipeBuf(body, strlen(body)); free(body); body = NULL; }
        }
        if ((s->recursos & AIO_LEGENDA) && nv_addon_id(encoded, sizeof encoded, p->id) &&
            NV_COUBE(nv_addon_url(url, sizeof url, b, "/subtitles/%s/%s.json", p->tipo, encoded), url)) {
          buscarComScope(s, url, NULL, NULL, 4, &body, NULL);
          if (body) { aio_legendas(s, body); wipeBuf(body, strlen(body)); free(body); body = NULL; }
        }
      }
    }
  }
  if (s && p->op == AIO_OP_INSPECT) {
    printf("[aio] sections manifest=%d config=%d embedded=%d addons=%d services=%d filters=%d catalogs=%d statistics=%d errors=%d\n",
      s->valida, s->configurada, s->configurada && s->configAccess != AIO_AVAILABLE, s->addons, s->servicos, s->detalhes, s->catalogos, s->estatisticas, s->erros);
    fflush(stdout);
  }
  pthread_mutex_lock(&trava);
  free(entregaMem); entregaMem = s; s = NULL;
  entregaGeracao = p->geracao; entregaInstalar = p->instalar; entregaOp = p->op;
  snprintf(entregaBase, sizeof entregaBase, "%s", p->base);
  entregaWriteConflict = wConflict; entregaWriteOk = wOk;
  entregaAuthMode = wMode; entregaSearchNeedsAuth = wSearchAuth; entregaDiscardPass = wDiscard;
  entregaHasParent = wParent; entregaHasVariants = wVariants;
  snprintf(entregaVariantSummary, sizeof entregaVariantSummary, "%s", wVarSum);
  snprintf(entregaConflictPath, sizeof entregaConflictPath, "%s", wConflictPath);
  snprintf(entregaCreatedUuid, sizeof entregaCreatedUuid, "%s", wUuid);
  snprintf(entregaCreatedAuth, sizeof entregaCreatedAuth, "%s", wCreatedAuth);
  wipeBuf(wCreatedAuth, sizeof wCreatedAuth);
  entregaNTouched = wTouched;
  memcpy(entregaTouchedPaths, wPaths, sizeof entregaTouchedPaths);
  if (entregaRawJson) { wipeBuf(entregaRawJson, entregaRawLen); free(entregaRawJson); }
  if (entregaAfterJson) { wipeBuf(entregaAfterJson, entregaAfterLen); free(entregaAfterJson); }
  if (entregaR1Json) { wipeBuf(entregaR1Json, entregaR1Len); free(entregaR1Json); }
  free(entregaStatusCat); entregaStatusCat = wStatusCat; wStatusCat = NULL;
  free(entregaRemoteCats); entregaRemoteCats = wRemoteCats; wRemoteCats = NULL;
  free(entregaHealthRes); entregaHealthRes = wHealthRes; wHealthRes = NULL;
  free(entregaSyncRes); entregaSyncRes = wSyncRes; wSyncRes = NULL;
  free(entregaVariantsRes); entregaVariantsRes = wVariantsRes; wVariantsRes = NULL;
  free(entregaCommunity); entregaCommunity = wCommunity; wCommunity = NULL;
  entregaFmtPreview = wFmtPreview;
  entregaHasFmtPreview = wHasFmtPreview;
  entregaOpHttp = wOpHttp;
  entregaOpRetry = wOpRetry;
  entregaRawJson = rawCopy; entregaRawLen = rawLen;
  entregaAfterJson = afterCopy; entregaAfterLen = afterLen;
  entregaR1Json = r1Copy; entregaR1Len = r1Len;
  entregue = 1; ocupado = 0;
  pthread_mutex_unlock(&trava);
  free(s);
  if (p->r0Json) { wipeBuf(p->r0Json, p->r0Len); free(p->r0Json); }
  if (p->payloadJson) { wipeBuf(p->payloadJson, p->payloadLen); free(p->payloadJson); }
  wipeBuf(p, sizeof *p); free(p);
  return NULL;
}
#ifndef AIOUI_PTHREAD_CREATE
#define AIOUI_PTHREAD_CREATE pthread_create
#endif
static int dispatchPedido(Pedido *p) {
  if (!p) {
    ocupado = 0;
    return 0;
  }
  pthread_t t;
  ocupado = 1; entregue = 0;
  if (AIOUI_PTHREAD_CREATE(&t, NULL, worker, p)) {
    ocupado = 0;
    if (p->r0Json) { wipeBuf(p->r0Json, p->r0Len); free(p->r0Json); }
    if (p->payloadJson) { wipeBuf(p->payloadJson, p->payloadLen); free(p->payloadJson); }
    wipeBuf(p, sizeof *p); free(p);
    return 0;
  }
  pthread_detach(t);
  return 1;
}
static void trace(void) {
  int ranks[AIO_MAX], count = stream_n();
  if (count > AIO_MAX) count = AIO_MAX;
  int current = alvo[0] && stream_lista_do_alvo(alvo);
  if (current) stream_inspecao_ordem(ranks, count);
  for (int i = 0; i < snap.resultados; i++) {
    AioResultado *r = &snap.resultado[i]; r->rank = 0; r->decisao = r->destino[0] ? 1 : 0;
    if (!current || !r->identidade || r->decisao) continue;
    for (int j = 0; j < count; j++) {
      const Stream *v = stream_item(j);
      if (v && r->identidade == aio_identidade(v->url[0] ? v->url : v->infoHash)) {
        r->rank = ranks[j]; r->decisao = !r->rank ? 2 : (v->foraCache || v->naoVideo) ? 3 : 4; break;
      }
    }
  }
}
static void atualizarRede(int install) { pendente = install + 1; }
static void iniciarRede(void) {
  int install = pendente - 1;
  const char *ep = apiBase[0] ? apiBase : host;
  if (!pendente) return;
  if (rateMaxActive(ep, SDL_GetTicks()) > 0 ||
      (proximaConsulta && (!proximaEp[0] || !strcmp(ep, proximaEp)) && !SDL_TICKS_PASSED(SDL_GetTicks(), proximaConsulta))) return;
  pthread_mutex_lock(&trava);
  if (ocupado) { pthread_mutex_unlock(&trava); return; }
  Pedido *p = calloc(1, sizeof *p);
  if (!p) { pthread_mutex_unlock(&trava); return; }
  int loginCelular = celEstado == 1 && celGeracao == geracao;
  p->op = AIO_OP_INSPECT; p->geracao = ++geracao; p->instalar = install;
  if (loginCelular) celGeracao = p->geracao;
  p->diagnostic = pagina == TITULO || pagina == TITULO_BUSCA || pagina == SAUDE; pendente = 0;
  int prevUpgrade = pendingSessionUpgrade;
  p->authMode = authMode; p->pendingSessionUpgrade = prevUpgrade;
  pendingSessionUpgrade = 0;
  snprintf(p->base, sizeof p->base, "%s", base);
  if (install && prevUpgrade && !base[0])
    snprintf(p->instalarUuid, sizeof p->instalarUuid, "%s", identidade.config_id);
  snprintf(p->host, sizeof p->host, "%s", host);
  snprintf(p->apiBase, sizeof p->apiBase, "%s", ep);
  snprintf(p->id, sizeof p->id, "%s", alvo);
  snprintf(p->tipo, sizeof p->tipo, "%s", tipo);
  snprintf(p->auth, sizeof p->auth, "%s", configAuth);
  snprintf(p->authOrigin, sizeof p->authOrigin, "%s", configOrigin);
  snprintf(p->authApiBase, sizeof p->authApiBase, "%s", configApiBase);
  snprintf(p->scope, sizeof p->scope, "%s", sessScope);
  if (!dispatchPedido(p)) {
    pendingSessionUpgrade = prevUpgrade;
    if (loginCelular) celEstado = 0;
  }
  pthread_mutex_unlock(&trava);
}
static void liberarEnvio(AioEnvio *envio) {
  if (envio->payload) { wipeBuf(envio->payload, strlen(envio->payload)); free(envio->payload); }
  wipeBuf(envio, sizeof *envio);
  free(envio);
}

static void *nuvioSyncThread(void *arg) {
  AioEnvio *envio = arg;
  int st = 0;
  for (int tentativa = 0; tentativa < 2; tentativa++) {
    char *resp = nuvem_post("/rest/v1/addons", envio->payload, envio->token, &st);
    if (resp) { wipeBuf(resp, strlen(resp)); free(resp); }
    if (st != 401 || tentativa) break;
    // Somente uma recusa explicita permite repetir o POST. Nao repetir
    // timeouts, que podem ja ter gravado a linha, nem trocar a identidade.
    sessao_token_recusado(envio->token);
    char atual[sizeof envio->usuario];
    if (!sessao_identidade_local_copiar(atual, sizeof atual, envio->token, sizeof envio->token) ||
        strcmp(atual, envio->usuario)) break;
  }
  pthread_mutex_lock(&trava);
  if (envio->pedido == nuvioSyncPedido) {
    nuvioSyncGeracao = envio->geracao;
    nuvioSyncState = st >= 200 && st < 300 ? CEL_AIO_CONTA : envio->local;
  }
  atomic_fetch_sub_explicit(&nuvioSyncBusy, 1, memory_order_seq_cst);
  pthread_mutex_unlock(&trava);
  liberarEnvio(envio);
  return NULL;
}

/* Salvar a lista aplicada no mesmo perfil que sync.c restaura. O envio leva
 * somente a instalacao nova e a sessao capturada antes da troca de perfil. */
static int guardarInstalacao(void) {
  if (indice < 0 || indice >= addons_n() || perfil != perfis_ativo() ||
      strcmp(usuario, sessao_usuario())) return CEL_AIO_NAO_SALVO;
  int perfilAddons = perfis_ativo_addons();
  const char *dono = perfis_dono();
  int local = sync_guardar_addon_instalado(indice) ? CEL_AIO_LOCAL : CEL_AIO_NAO_SALVO;

  AioEnvio *envio = NULL;
  if (sessao_logada() && nuvem_pronta() && dono && *dono) {
    envio = calloc(1, sizeof *envio);
    if (envio && sessao_identidade_local_copiar(envio->usuario, sizeof envio->usuario, envio->token, sizeof envio->token) &&
        !strcmp(envio->usuario, usuario)) {
      // A lista local exporta bases sem /manifest.json. Os demais clientes
      // recebem o link de instalacao inteiro que acabou de ser validado.
      const char *longa = nv_longa_bruto(addons_base(indice));
      const char *nome = addons_nome(indice);
      Jsw nw; jsw_iniciar(&nw); jsw_obj_ini(&nw);
      jsw_cs(&nw, "user_id", dono);
      jsw_ci(&nw, "profile_id", perfilAddons);
      jsw_cs(&nw, "name", *nome ? nome : "AIOStreams");
      jsw_cs(&nw, "url", longa ? longa : base);
      jsw_cb(&nw, "enabled", addons_ativo(indice));
      jsw_ci(&nw, "sort_order", indice);
      jsw_obj_fim(&nw);
      const char *nb = jsw_texto_final(&nw);
      if (nb) envio->payload = strdup(nb);
      jsw_livre(&nw);
    }
  }
  if (!envio) return local;
  if (!envio->payload) { liberarEnvio(envio); return local; }
  envio->geracao = geracao;
  envio->local = local;
  pthread_mutex_lock(&trava);
  envio->pedido = ++nuvioSyncPedido;
  nuvioSyncState = 0;
  pthread_mutex_unlock(&trava);
  atomic_fetch_add_explicit(&nuvioSyncBusy, 1, memory_order_seq_cst);
  pthread_t nt;
  if (pthread_create(&nt, NULL, nuvioSyncThread, envio)) {
    atomic_fetch_sub_explicit(&nuvioSyncBusy, 1, memory_order_seq_cst);
    liberarEnvio(envio);
    return local;
  }
  pthread_detach(nt);
  return CEL_AIO_SINCRONIZANDO;
}
static void secLiberar(void);
static void subEditReset(void);
static void mudar(int p);
static void editDiscard(void);
static int editPendingCount(void);
static void fechar(void) {
  saindo = 1; geracao++; pendente = 0; celular_fechar(); aiopair_close();
  hubPerguntaOpen = 0; hubPerguntaAnim = 0.0f; toastTexto[0] = toastUltimoMsg[0] = 0;
  railOriginPage = -1; railOriginFoco = 0;
  hub2MpFechar();
  hub2ResFechar();
  hub3ResetTransientState();
  hub4PerguntaReset();
  hub4ToastReset();
  hub4TmplReset();
  hub4RevisarReset();
  hub4PairCancelar();
  hubSkeletonFechar(&hubDashSkel);
  hubWizardAnimReset(&hubWizAnim, SEM);
  hubRepeatReset(&hubRepeat);
  wipeBuf(importarDraftLink, sizeof importarDraftLink);
  pairReturnActive = 0;
}
static void hubSaidaRascunhoCb(int acaoId, void *ctx) {
  (void)ctx;
  if (acaoId == 1) {
    mudar(REVISAR);
  } else if (acaoId == 2) {
    if (hub4RevisarEnvioEmVoo()) { hub4ToastMostrar(i18n("Enviando…"), 0, SDL_GetTicks()); return; }
    editDiscard();
    fechar();
  }
}
static void tentarFechar(void) {
  /* Gravação já pedida: descartar aqui mentiria. A resposta chega em segundos. */
  if (hub4RevisarEnvioEmVoo()) { hub4ToastMostrar(i18n("Enviando…"), 0, SDL_GetTicks()); return; }
  if (editPendingCount() > 0 && !hubReadOnlyWgt()) {
    hub4PerguntaAbrirSaidaRascunho(editPendingCount(), hubSaidaRascunhoCb, NULL);
    return;
  }
  fechar();
}
static void encerrar(void) {
  aberto = 0;
  freeStatusCat();
  subEditReset();
  clearAuthorization();
  hubResetTransientState();
  secLiberar();
  free(navigationRects); navigationRects = NULL;
  free(navigationTargets); navigationTargets = NULL;
  navigationCount = navigationCap = 0;
  memset(&snap, 0, sizeof snap); memset(base, 0, sizeof base); alvo[0] = mensagem[0] = 0;
}

static int editEnsureDraft(void) {
  if (!editState.r0Json || hubReadOnlyWgt()) return 0;
  if (!editState.arenaReady && !aiojson_arena_init(&editState.arena, AIOJSON_DEFAULT_ARENA_CAP)) return 0;
  editState.arenaReady = 1;
  if (!editState.draftJson) {
    editState.draftJson = malloc(editState.r0Len + 1);
    if (!editState.draftJson) return 0;
    memcpy(editState.draftJson, editState.r0Json, editState.r0Len);
    editState.draftJson[editState.r0Len] = 0;
    editState.draftLen = editState.r0Len;
  }
  return 1;
}
static int editRecordPath(const char *path) {
  for (int i = 0; i < editState.nTouched; i++) {
    if (!strcmp(editState.touchedPaths[i], path)) return 1;
  }
  if (editState.nTouched >= AIO_EDIT_MAX_PATHS) return 0;
  snprintf(editState.touchedPaths[editState.nTouched++], sizeof editState.touchedPaths[0], "%s", path);
  return 1;
}
static int editReadBool(const char *path, int fallback) {
  const char *src = editState.draftJson ? editState.draftJson : editState.r0Json;
  size_t len = editState.draftJson ? editState.draftLen : editState.r0Len;
  int res = fallback;
  AioJsonArena a;
  AioJsonDoc d;
  if (!src || !len || !aiojson_arena_init(&a, 256 * 1024)) return fallback;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *n = aiojson_path(d.root, path);
    int b = 0;
    if (aiojson_node_bool(n, &b)) res = b;
  }
  aiojson_arena_free(&a);
  return res;
}
// Indice do preset na ordem do rascunho (que pode ter sido reordenado).
static int editDraftPresetIdx(const char *name) {
  const char *src = editState.draftJson ? editState.draftJson : editState.r0Json;
  size_t len = editState.draftJson ? editState.draftLen : editState.r0Len;
  AioJsonArena a; AioJsonDoc d; int idx = -1, i = 0;
  if (!src || !len || !aiojson_arena_init(&a, 256 * 1024)) return -1;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "presets");
    if (arr && arr->type == AIOJSON_ARRAY)
      for (const AioJsonElem *el = arr->u.arr.first; el; el = el->next, i++) {
        char nm[64] = "";
        if (el->val && el->val->type == AIOJSON_OBJECT) {
          const AioJsonNode *opts = aiojson_obj_get(el->val, "options");
          if (opts) aiojson_node_str(aiojson_obj_get(opts, "name"), nm, sizeof nm);
        }
        if (nm[0] && !strcmp(nm, name)) { idx = i; break; }
      }
  }
  aiojson_arena_free(&a);
  return idx;
}
static int editToggleBoolDef(const char *dotPath, int fallback);
static int editToggleBool(const char *dotPath) {
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!editEnsureDraft() || !editRecordPath(dotPath)) return 0;
  int fallback = (!strncmp(dotPath, "presets.", 8) && !strstr(dotPath, ".options.")) ? 1 : 0;
  return editToggleBoolDef(dotPath, fallback);
}
static int editToggleBoolDef(const char *dotPath, int fallback) {
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!editEnsureDraft() || !editRecordPath(dotPath)) return 0;
  int cur = editReadBool(dotPath, fallback);
  char *nextText = NULL; size_t nextLen = 0;
  aiojson_arena_reset(&editState.arena);
  if (aiojson_set_path_raw(&editState.arena, editState.draftJson, editState.draftLen,
                           dotPath, cur ? "false" : "true", &nextText, &nextLen) != AIOJSON_OK) {
    return 0;
  }
  char *heapCopy = malloc(nextLen + 1);
  if (!heapCopy) return 0;
  memcpy(heapCopy, nextText, nextLen); heapCopy[nextLen] = 0;
  wipeBuf(editState.draftJson, editState.draftLen); free(editState.draftJson);
  editState.draftJson = heapCopy; editState.draftLen = nextLen;
  editRefreshCache();
  return 1;
}
static void editDiscard(void) {
  if (editState.draftJson) { wipeBuf(editState.draftJson, editState.draftLen); free(editState.draftJson); editState.draftJson = NULL; editState.draftLen = 0; }
  if (editState.r1ConflictJson) { wipeBuf(editState.r1ConflictJson, editState.r1ConflictLen); free(editState.r1ConflictJson); editState.r1ConflictJson = NULL; editState.r1ConflictLen = 0; }
  editState.nTouched = 0; editState.hasConflict = 0; editState.conflictPath[0] = 0;
  editRefreshCache();
}
static int editPendingCount(void) {
  if (!editState.r0Json || !editState.draftJson || !editState.nTouched) return 0;
  return editState.cachedPendingCount;
}
static int editUndoAvailable(Uint32 agora) {
  if (!editState.hasUndo) return 0;
  if (SDL_TICKS_PASSED(agora, editState.undoExpiresMs)) {
    if (editState.undoR0Json) { wipeBuf(editState.undoR0Json, editState.undoR0Len); free(editState.undoR0Json); editState.undoR0Json = NULL; }
    if (editState.undoAppliedJson) { wipeBuf(editState.undoAppliedJson, editState.undoAppliedLen); free(editState.undoAppliedJson); editState.undoAppliedJson = NULL; }
    editState.hasUndo = 0; editState.nUndoPaths = 0;
    return 0;
  }
  return 1;
}
static int startMutationPedido(int op, int forceOverwrite) {
  const char *ep = apiBase[0] ? apiBase : host;
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (rateCooldownRemaining(ep, 2, SDL_GetTicks()) > 0) return 0;
  pthread_mutex_lock(&trava);
  if (ocupado) { pthread_mutex_unlock(&trava); return 0; }
  Pedido *p = calloc(1, sizeof *p);
  if (!p) { pthread_mutex_unlock(&trava); return 0; }
  p->op = op; p->geracao = ++geracao; p->forceOverwrite = forceOverwrite;
  p->authMode = authMode;
  snprintf(p->base, sizeof p->base, "%s", base);
  snprintf(p->host, sizeof p->host, "%s", host);
  snprintf(p->apiBase, sizeof p->apiBase, "%s", ep);
  snprintf(p->auth, sizeof p->auth, "%s", configAuth);
  snprintf(p->authOrigin, sizeof p->authOrigin, "%s", configOrigin);
  snprintf(p->authApiBase, sizeof p->authApiBase, "%s", configApiBase);
  snprintf(p->scope, sizeof p->scope, "%s", sessScope);
  // Mesma derivacao do INSPECT: credenciais do manifesto valem tambem para
  // salvar, restritas ao api_base do manifesto.
  if (!p->auth[0]) {
    char mo[256], ma[1024];
    if (aio_url(p->base, mo, sizeof mo) && aio_url_mesma_origem(p->host, mo) &&
        aio_autorizacao(p->base, p->auth, sizeof p->auth)) {
      snprintf(p->authOrigin, sizeof p->authOrigin, "%s", p->host);
      if (aio_api_base(p->base, ma, sizeof ma) && mesmoApiBase(ep, ma))
        snprintf(p->authApiBase, sizeof p->authApiBase, "%s", ma);
      else {
        wipeBuf(p->auth, sizeof p->auth);
        p->authOrigin[0] = 0;
        p->authApiBase[0] = 0;
      }
    }
  }
  if (op == AIO_OP_APPLY_DRAFT && editState.draftJson && editState.r0Json) {
    p->r0Json = malloc(editState.r0Len + 1);
    p->payloadJson = malloc(editState.draftLen + 1);
    if (!p->r0Json || !p->payloadJson) {
      free(p->r0Json); free(p->payloadJson);
      wipeBuf(p->auth, sizeof p->auth); free(p);
      pthread_mutex_unlock(&trava);
      return 0;
    }
    memcpy(p->r0Json, editState.r0Json, editState.r0Len); p->r0Json[editState.r0Len] = 0; p->r0Len = editState.r0Len;
    memcpy(p->payloadJson, editState.draftJson, editState.draftLen); p->payloadJson[editState.draftLen] = 0; p->payloadLen = editState.draftLen;
    p->nTouched = editState.nTouched;
    memcpy(p->touchedPaths, editState.touchedPaths, sizeof p->touchedPaths);
  } else if (op == AIO_OP_UNDO_SAVE && editState.undoR0Json && editState.undoAppliedJson) {
    p->r0Json = malloc(editState.undoAppliedLen + 1);
    p->payloadJson = malloc(editState.undoR0Len + 1);
    if (!p->r0Json || !p->payloadJson) {
      free(p->r0Json); free(p->payloadJson);
      wipeBuf(p->auth, sizeof p->auth); free(p);
      pthread_mutex_unlock(&trava);
      return 0;
    }
    memcpy(p->r0Json, editState.undoAppliedJson, editState.undoAppliedLen); p->r0Json[editState.undoAppliedLen] = 0; p->r0Len = editState.undoAppliedLen;
    memcpy(p->payloadJson, editState.undoR0Json, editState.undoR0Len); p->payloadJson[editState.undoR0Len] = 0; p->payloadLen = editState.undoR0Len;
    p->nTouched = editState.nUndoPaths;
    memcpy(p->touchedPaths, editState.undoPaths, sizeof p->touchedPaths);
  }
  int dispatched = dispatchPedido(p);
  pthread_mutex_unlock(&trava);
  return dispatched;
}
static void startCreateAccount(const char *password) {
  const char *ep = apiBase[0] ? apiBase : host;
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return;
  }
  pthread_mutex_lock(&trava);
  if (ocupado) { pthread_mutex_unlock(&trava); return; }
  Pedido *p = calloc(1, sizeof *p);
  if (!p) { pthread_mutex_unlock(&trava); return; }
  p->op = AIO_OP_CREATE_USER; p->geracao = ++geracao;
  snprintf(p->host, sizeof p->host, "%s", host);
  snprintf(p->apiBase, sizeof p->apiBase, "%s", ep);
  snprintf(p->scope, sizeof p->scope, "%s", sessScope);
  snprintf(p->scopeUser, sizeof p->scopeUser, "%s", usuario);
  p->scopePerfil = perfil;
  snprintf(p->createPassword, sizeof p->createPassword, "%s", password);
  if (dispatchPedido(p)) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Criando configuração…"));
  }
  pthread_mutex_unlock(&trava);
}
static void startLogoutSession(void) {
  char savedApi[1024], savedHost[256], savedScope[96];
  snprintf(savedApi, sizeof savedApi, "%s", apiBase[0] ? apiBase : host);
  snprintf(savedHost, sizeof savedHost, "%s", host);
  snprintf(savedScope, sizeof savedScope, "%s", sessScope);
  pthread_mutex_lock(&trava);
  if (!ocupado && savedScope[0]) {
    Pedido *p = calloc(1, sizeof *p);
    if (p) {
      p->op = AIO_OP_LOGOUT_SESSION; p->geracao = ++geracao;
      snprintf(p->host, sizeof p->host, "%s", savedHost);
      snprintf(p->apiBase, sizeof p->apiBase, "%s", savedApi);
      snprintf(p->scope, sizeof p->scope, "%s", savedScope);
      (void)dispatchPedido(p);
    }
  }
  pthread_mutex_unlock(&trava);
  clearAuthorization();
  snap.configAccess = AIO_RESTRICTED;
  if (!snap.configEmbedded) snap.configurada = 0;
  editRefreshCache();
  snprintf(mensagem, sizeof mensagem, "%s", i18n("Sessão encerrada neste aparelho."));
}

static int isExplicitTitleId(const char *s) {
  if (!s || !*s) return 0;
  if (!strncmp(s, "tt", 2) && isdigit((unsigned char)s[2])) return 1;
  if (!strncmp(s, "kitsu:", 6) || !strncmp(s, "tmdb:", 5)) return 1;
  return 0;
}
typedef struct { char titulo[160], imdb[64], tipo[16], meta[96]; } AioTitleHit;
static void addTitleHit(AioTitleHit *out, int *n, int max, const CatItem *it) {
  if (!it || !it->imdb[0] || !it->titulo[0] || *n >= max) return;
  for (int k = 0; k < *n; k++) if (!strcmp(out[k].imdb, it->imdb)) return;
  snprintf(out[*n].titulo, sizeof out[*n].titulo, "%s", it->titulo);
  snprintf(out[*n].imdb, sizeof out[*n].imdb, "%s", it->imdb);
  snprintf(out[*n].tipo, sizeof out[*n].tipo, "%s", it->tipo[0] ? it->tipo : "movie");
  snprintf(out[*n].meta, sizeof out[*n].meta, "%s", it->meta);
  (*n)++;
}
static int collectTitleHits(AioTitleHit *out, int max) {
  int n = 0;
  if (!buscaTermo[0] || !out || max <= 0) return 0;
  int nAlvos = desc_busca_n_alvos();
  for (int a = 0; a < nAlvos && n < max; a++) {
    int dn = desc_busca_alvo_n(a, buscaTermo);
    for (int i = 0; i < dn && n < max; i++) {
      CatItem item;
      if (desc_busca_alvo_item(a, i, &item)) addTitleHit(out, &n, max, &item);
    }
  }
  char qLow[128], qNorm[128]; size_t ql = 0, qnl = 0;
  for (; buscaTermo[ql] && ql < sizeof qLow - 1; ql++) {
    unsigned char ch = (unsigned char)buscaTermo[ql];
    qLow[ql] = (char)tolower(ch);
    if (isalnum(ch) && qnl < sizeof qNorm - 1) qNorm[qnl++] = (char)tolower(ch);
  }
  qLow[ql] = 0; qNorm[qnl] = 0;
  int cn = cat_n();
  for (int i = 0; i < cn && n < max; i++) {
    const CatItem *it = cat_item(i);
    if (!it || !it->imdb[0] || !it->titulo[0]) continue;
    char tLow[160], tNorm[160]; size_t tl = 0, tnl = 0;
    for (; it->titulo[tl] && tl < sizeof tLow - 1; tl++) {
      unsigned char ch = (unsigned char)it->titulo[tl];
      tLow[tl] = (char)tolower(ch);
      if (isalnum(ch) && tnl < sizeof tNorm - 1) tNorm[tnl++] = (char)tolower(ch);
    }
    tLow[tl] = 0; tNorm[tnl] = 0;
    if (strstr(tLow, qLow) || (qnl >= 2 && strstr(tNorm, qNorm))) addTitleHit(out, &n, max, it);
  }
  return n;
}

void aioui_abrir(int i) {
  hubResetTransientState();
  abertura=0; saindo=0; paginaAnterior=-1; historyCount=0; navigationCount=0;
  sidebarOpen=0; dashboardReturn=dashboardFoco=0;
  freeStatusCat();
  subEditReset();
  clearAuthorization();
  aberto=1; geracao++; foco=0; lateral=0; entrada=pendente=0; indice=i;
  if (i >= 0) { instanciaSelecionada = i; instanciaVersao = addons_versao(); }
  alvo[0]=0; proximaConsulta=0; proximaEp[0]=0; buscaTermo[0]=0; histCount=0; histSel=-1;
  celEstado = celDireto = celSalvo = 0;
  regraSelecionada=linkSelecionado=-1; linkInstQr=0; evidenciaSelecionada=0; soManifesto=0; ultimaAtualizacao=0;
  memset(dashboardLinha,0,sizeof dashboardLinha);
  memset(dashboardScroll,0,sizeof dashboardScroll); memset(dashboardVel,0,sizeof dashboardVel);
  memset(&snap,0,sizeof snap); snap.estatisticas=snap.erros=snap.filtrados=-1; mensagem[0]=0;
  perfil=perfis_ativo(); versao=addons_versao(); snprintf(usuario,sizeof usuario,"%s",sessao_usuario());
  snprintf(host,sizeof host,"%s",hosts[hostIdx]); snprintf(apiBase,sizeof apiBase,"%s",host);
  base[0]=0; memset(&identidade,0,sizeof identidade);
  if(i>=0) {
    nv_addon_url(base,sizeof base,addons_base(i),"/manifest.json");
    if (!aio_identidade_url(base, &identidade)) memset(&identidade, 0, sizeof identidade);
    if (!aio_url(base, host, sizeof host)) host[0] = 0;
    if (!aio_api_base(base, apiBase, sizeof apiBase)) snprintf(apiBase, sizeof apiBase, "%s", host);
    updateScope();
    pagina=PAINEL;
    hubSkeletonIniciar(SDL_GetTicks());
    atualizarRede(0);
    loadHistory();
  } else {
    updateScope();
    pagina=SEM;
    hubWizardAnimReset(&hubWizAnim, SEM);
  }
  qrAtual();
}
void aioui_inspecionar_em(int addon, const char *id, const char *t) {
  if (addon < 0) addon = aioui_instancia_ativa();
  aioui_abrir(addon);
  if(indice>=0) {
    snprintf(alvo,sizeof alvo,"%s",id?id:""); snprintf(tipo,sizeof tipo,"%s",t?t:"movie");
    pagina=TITULO;
    atualizarRede(0);
  }
}
void aioui_inspecionar(const char *id,const char *t) {
  aioui_inspecionar_em(aioui_instancia_ativa(), id, t);
}
int aioui_aberto(void) { return aberto; }
int aioui_opaco(void) { return aberto && abertura>=1 && !saindo; }
static void mudar(int p) {
  int prevPage = pagina;
  if (prevPage < PAINEL && p < PAINEL && p != prevPage) {
    hubWizardAnimTrocar(&hubWizAnim, p, p > prevPage ? 1 : -1);
  }
  if (prevPage == PAINEL && p != PAINEL) {
    hubSkeletonFechar(&hubDashSkel);
  }
  if (prevPage == CONTA && p != CONTA && hub4PairAtivo()) {
    hub4PairCancelar();
  }
  if (p != pagina && historyCount < 64) {
    history[historyCount].page=pagina; history[historyCount].focus=foco;
    history[historyCount++].side=lateral;
  }
  pagina=p; foco=0; lateral=0; navigationCount=0; mensagem[0]=0;
  subEditReset();
  regraSelecionada=-1; linkSelecionado=-1; linkInstQr=0; evidenciaSelecionada=0; tituloPointOff=0; celular_fechar();
  if (p == REVISAR) {
    hub4RevisarAbrir();
  }
}
static void campo(int qual) {
  entrada=qual;
  const char *titulo = qual==1 ? i18n("URL da instância")
    : qual==2 ? i18n("Buscar título")
    : qual==7 ? i18n("Senha para a nova configuração")
    : i18n("Link de instalação");
  const char *dica = qual==2 ? i18n("Digite o nome do filme ou série")
    : qual==7 ? i18n("Credenciais ocultas")
    : i18n("Cole pelo celular. O link pessoal permanece oculto.");
  const char *alfa = qual==2 ? AIO_ALFA_BUSCA
    : qual==7 ? AIO_ALFA_SENHA
    : "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/?&=._-%+@!~#";
  int lim = (qual==3 || qual==7) ? (qual==7 ? 768 : TECLADO_LONGO) : TECLADO_MAX;
  const char *inicial = (qual == 3 && importarDraftLink[0]) ? importarDraftLink : NULL;
  teclado_contexto("AIOStreams");
  teclado_abrir_com(titulo, dica, lim, alfa, inicial);
  int secreto = (qual==3 || qual==7);
  teclado_mascarar(secreto);
  if (secreto) teclado_tipo(TECLADO_TIPO_SENHA);
}
static int nLegendas(void) {
  int n=0; for(int i=0;i<snap.addons;i++) if(snap.addon[i].legenda) n++;
  return n;
}
static int hubFontesServicosVisiveis(void) {
  int n = 0;
  for (int i = 0; i < snap.servicos; i++) {
    if (!strcasecmp(snap.servico[i].nome, "Usenet")) continue;
    n++;
  }
  return n;
}
static int hubFontesAddonRealIdx(int visIdx) {
  int k = 0;
  for (int i = 0; i < snap.addons; i++) {
    if (snap.addon[i].legenda) continue;
    if (k++ == visIdx) return i;
  }
  return -1;
}
static const char *serviceAtivo(void) {
  for(int i=0;i<snap.servicos;i++) if(snap.servico[i].ativo) return snap.servico[i].nome;
  return NULL;
}
static int subNConteudo(void);
static void subAcao(void);
static int subEvento(SDL_Keycode k);
static int subVoltar(void);
static void subReceber(const char *texto);
static void subSecoes(void);
static void openSub(int modo, int idx, int retFoco);
static void startCustomAddonInput(void);
static int editArrCount(const char *arrPath);
static int editReadStr(const char *dotPath, char *dst, size_t n, const char *fallback);
static int editCycleTriBool(const char *dotPath);
static void openRegraEditor(int regraIdx, int retFoco);
static void startQueryPedido(int op);
static void startQueryPedidoArg(int op, const char *arg);
static int linkVisivel(int i) {
  return i >= 0 && i < snap.resultados
    && strcmp(snap.resultado[i].tipo, "HTTP")
    && strcmp(snap.resultado[i].tipo, "P2P")
    && strcmp(snap.resultado[i].tipo, "Desconhecido");
}
static int nLinksVisiveis(void) {
  int n = 0;
  for (int i = 0; i < snap.resultados; i++) if (linkVisivel(i)) n++;
  return n;
}
static int hubLinkRealIdx(int visIdx) {
  int k = 0;
  for (int i = 0; i < snap.resultados; i++) if (linkVisivel(i)) {
    if (k++ == visIdx) return i;
  }
  return -1;
}
static int hubFontesFechada(void) {
  return snap.valida && !snap.configurada && (snap.addons - nLegendas()) <= 0 && !snap.servicos;
}
static int nConteudo(void) {
  if (subModo != SUB_NENHUM) return subNConteudo();
  if(pagina==SEM) return 3;
  if(pagina==INSTANCIA) return 11;
  if(pagina==SERVICOS) return 5;
  if(pagina==IMPORTAR) return 3;
  if(pagina==PRONTO) return 2;
  if(pagina==PAINEL) return 11;
  if(pagina==CONTA) { int inst[64]; int ni = aioui_instancias(inst, 64); return (ni > 1 ? ni : 0) + 9; }
  if(pagina==CATALOGOS) return snap.catalogos+5;
  if(pagina==FONTES) return hubFontesFechada() ? 1 : (snap.addons-nLegendas()+hubFontesServicosVisiveis()+9);
  if(pagina==LEGENDAS) return snap.legendas;
  if(pagina==LINKS) return nLinksVisiveis()+1;
  if(pagina==FILTROS) {
    if(regraSelecionada>=0) { int n=2; for(int i=0;i<snap.detalhes;i++) if(regraPertence(&snap.detalhe[i])) n++; return n; }
    return 12;
  }
  if(pagina==SAUDE) return 4 + (histCount > 0 ? histCount : 0);
  if(pagina==AVANCADO) return 14;
  if(pagina==REVISAR) return editState.hasConflict ? 3 : 2;
  if(pagina==TITULO_BUSCA) { AioTitleHit hits[16]; int n = collectTitleHits(hits, 16); return searchNeedsAuth ? 2 : (n + 1); }
  if(pagina==TITULO) return (evidenciaSelecionada?snap.evidencias:snap.resultados)+3;
  return 2;
}
static int temBotoesFatos(void) {
  return subModo == SUB_NENHUM && pagina == CONTA;
}
static int nLinhas(void) {
  return nConteudo()+(temBotoesFatos()?2:0);
}
static int fileira(int c) {
  char chave[512];
  if(c<0 || c>=snap.catalogos || indice<0) return -1;
  snprintf(chave,sizeof chave,"%s_%s_%s",addons_id_manifesto(indice),snap.catalogo[c].tipo,snap.catalogo[c].id);
  for(int i=0;i<fil_n();i++) if(!strcmp(fil_chave(i),chave)) return i;
  return -1;
}
static void previa(int i);
static void hubPairAutorizadoCb(const char *origem, const char *apiBaseUrl, void *ctx) {
  (void)origem;
  (void)apiBaseUrl;
  (void)ctx;
  if (!pairReturnActive) return;
  int targetPage = pairReturnPage;
  int savedAddon = pairReturnAddon;
  char savedQ[128], savedAlvo[128], savedTipo[32];
  snprintf(savedQ, sizeof savedQ, "%s", pairReturnQuery);
  snprintf(savedAlvo, sizeof savedAlvo, "%s", pairReturnAlvo);
  snprintf(savedTipo, sizeof savedTipo, "%s", pairReturnTipo);
  pairReturnActive = 0;
  pairReturnPage = PAINEL;
  pairReturnAddon = -1;
  pairReturnQuery[0] = pairReturnAlvo[0] = pairReturnTipo[0] = 0;

  if (savedAddon >= 0) indice = savedAddon;
  if (savedQ[0]) snprintf(buscaTermo, sizeof buscaTermo, "%s", savedQ);
  if (savedAlvo[0]) snprintf(alvo, sizeof alvo, "%s", savedAlvo);
  if (savedTipo[0]) snprintf(tipo, sizeof tipo, "%s", savedTipo);
  searchNeedsAuth = 0;
  if (targetPage != CONTA) {
    hub4PairCancelar();
    mudar(targetPage);
    if (targetPage == TITULO_BUSCA && buscaTermo[0]) {
      desc_buscar(buscaTermo);
    }
    geracao++;
    atualizarRede(0);
  }
}
static void hubAbrirPareamento(int salvarRetorno) {
  if (salvarRetorno) {
    pairReturnActive = 1;
    pairReturnPage = pagina;
    pairReturnAddon = indice;
    snprintf(pairReturnQuery, sizeof pairReturnQuery, "%s", buscaTermo);
    snprintf(pairReturnAlvo, sizeof pairReturnAlvo, "%s", alvo);
    snprintf(pairReturnTipo, sizeof pairReturnTipo, "%s", tipo);
  } else {
    pairReturnActive = 0;
  }
  if (pagina != CONTA) {
    mudar(CONTA);
  } else {
    lateral = 0;
    navigationCount = 0;
    mensagem[0] = 0;
    celular_fechar();
  }
  hub4PairDefinirCallbackAutorizado(hubPairAutorizadoCb, NULL);
  (void)hub4PairIniciar(host, apiBase);
}
static int faltaLinkCompanion(void) {
  return celGeracao == geracao && celEstado == 4;
}
static int semManifestoCompanion(void) {
  return celTentativa && celGeracao == geracao && !base[0] && !snap.valida;
}
static void tentarNovamente(void) {
  if (!snap.valida && rateMaxActive(apiBase[0] ? apiBase : host, SDL_GetTicks()) > 0) return;
  if (semManifestoCompanion()) { hubAbrirPareamento(0); return; }
  geracao++;
  hubSkeletonIniciar(SDL_GetTicks());
  atualizarRede(indice < 0 && base[0] && !snap.valida);
}
static void acao(void) {
  if (entrada == 30) return;
  if(lateral) {
    if(PAINEL+foco!=pagina) previa(foco);
    lateral=0;
    foco=(pagina==PAINEL) ? dashboardFoco
       : (pagina==railOriginPage && railOriginFoco>=0 && railOriginFoco<nLinhas()) ? railOriginFoco : 0;
    railOriginPage=-1; navigationCount=0;
    return;
  }
  if(temBotoesFatos() && foco>=nLinhas()-2) {
    if(foco==nLinhas()-1) { geracao++; atualizarRede(0); }
    else { hubAbrirPareamento(0); }
    return;
  }
  if (subModo != SUB_NENHUM) { subAcao(); return; }
  if(pagina==SEM) { int f=foco; mudar(f==2?IMPORTAR:INSTANCIA); if(f==1) campo(1); }
  else if(pagina==INSTANCIA) {
    if(foco<7) { hostIdx=foco; instanceHost(hosts[hostIdx]); qrAtual(); }
    else if(foco==7) campo(1); else if(foco==8) mudar(IMPORTAR);
    else if(foco==10) { maisHosts=!maisHosts; foco=maisHosts?4:0; }
    else mudar(SERVICOS);
  } else if(pagina==SERVICOS) {
    if(foco<4) snprintf(mensagem,sizeof mensagem,"%s",i18n("Abra a configuração oficial, salve e copie o link de instalação. Envie pelo pareamento já usado pelo Nuvio."));
    else if(foco==4) mudar(IMPORTAR);
    else if(snap.valida && indice>=0) mudar(PRONTO);
    else snprintf(mensagem,sizeof mensagem,"%s",i18n("Manifesto indisponível, inválido ou ainda exige configuração."));
  }
  else if(pagina==IMPORTAR) {
    if(foco==0) {
      if(celular_disponivel() && celular_abrir(i18n("Link de instalação"))) entrada=3;
      else campo(3);
    } else if(foco==1) {
      int prevPage = pagina;
      celular_fechar(); entrada=0; mensagem[0]=0;
      if(historyCount) {
        historyCount--; pagina=history[historyCount].page;
        foco=history[historyCount].focus; lateral=history[historyCount].side;
        navigationCount=0;
        if (prevPage < PAINEL && pagina < PAINEL && pagina != prevPage) {
          hubWizardAnimTrocar(&hubWizAnim, pagina, -1);
        }
        if(pagina==PAINEL) dashboardReturn=0;
      } else if (faltaLinkCompanion()) {
        tentarFechar();
      } else {
        hubWizardAnimTrocar(&hubWizAnim, SERVICOS, -1);
        mudar(SERVICOS);
      }
    } else campo(3);
  } else if(pagina==PRONTO) mudar(snap.valida?(foco?CATALOGOS:PAINEL):(foco?SERVICOS:IMPORTAR));
  else if(pagina==PAINEL) {
    if(foco<6) {
      static const int pages[]={FONTES, FILTROS, CATALOGOS, SAUDE, CONTA, AVANCADO};
      if(!snap.valida && foco!=4 && foco!=3) {
        tentarNovamente();
      } else if(!snap.configurada && (foco==0 || foco==1 || foco==5)) {
        hubAbrirPareamento(0);
      } else {
        mudar(pages[foco]);
      }
    }
    else if(foco==6) campo(2);
    else if(foco==7) tentarNovamente();
    else if(foco==8) tentarFechar();
    else if(foco==9) { hubAbrirPareamento(0); }
    else {
      if (rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks()) > 0) {
        tentarFechar();
        return;
      }
      tentarNovamente();
    }
  } else if(pagina==CONTA) {
    int inst[64], ni = aioui_instancias(inst, 64);
    int multi = ni > 1 ? (ni > 64 ? 64 : ni) : 0;
    if (foco < multi) { aioui_selecionar_instancia(inst[foco]); }
    else {
      int btn = foco - multi;
      if (btn == 0) { hubAbrirPareamento(0); }
      else if (btn == 1) campo(7); // Create new config via POST /api/v1/user
      else if (btn == 2) startLogoutSession();
      else if (btn == 3 && editPendingCount() > 0) mudar(REVISAR);
      else if (btn == 4 && editUndoAvailable(SDL_GetTicks())) startMutationPedido(AIO_OP_UNDO_SAVE, 0);
      else if (btn == 5 && hub4RevisarEnvioEmVoo()) hub4ToastMostrar(i18n("Enviando…"), 0, SDL_GetTicks());
      else if (btn == 5) { editDiscard(); snprintf(mensagem, sizeof mensagem, "%s", i18n("Rascunho")); }
      else if (btn == 6) campo(1);
      else if (btn == 7) openSub(SUB_CONTA_STATUS, 0, foco);
      else openSub(SUB_CONTA_EXPORT, 0, foco);
    }
  } else if(pagina==CATALOGOS) {
    if(foco<snap.catalogos) {
      catalogoSelecionado=foco;
      int f=fileira(foco);
      if(f>=0) { fil_alternar(f); desc_remontar_fileiras(); }
      else snprintf(mensagem,sizeof mensagem,"%s",i18n("Atualize os catálogos para escolher na Home."));
    } else if(foco==snap.catalogos) {
      if (editToggleBool("cleanResults")) snprintf(mensagem, sizeof mensagem, "%s", i18n("Rascunho"));
    } else if(foco==snap.catalogos+1) {
      startQueryPedido(AIO_OP_FETCH_CATALOGS);
      openSub(SUB_CATALOGOS_REMOTOS, 0, foco);
    } else if(foco==snap.catalogos+2) {
      openSub(SUB_CATALOGOS_MODS, 0, foco);
    } else if(foco==snap.catalogos+3) {
      openSub(SUB_CATALOGOS_FORMATTER, 0, foco);
    } else {
      mudar(editPendingCount() > 0 ? REVISAR : SERVICOS);
    }
  } else if(pagina==FONTES) {
    if (hubFontesFechada() && foco == 0) { hubAbrirPareamento(1); return; }
    int nonLeg = 0;
    for (int i = 0; i < snap.addons; i++) if (!snap.addon[i].legenda) nonLeg++;
    int n=nonLeg+hubFontesServicosVisiveis();
    if (foco < nonLeg) {
      int presetIdx = -1, k = 0;
      for (int i = 0; i < snap.addons; i++) {
        if (snap.addon[i].legenda) continue;
        if (k++ == foco) { presetIdx = i; break; }
      }
      if (presetIdx >= 0) {
        char pPath[96];
        int dIdx = editDraftPresetIdx(snap.addon[presetIdx].nome);
        snprintf(pPath, sizeof pPath, "presets.%d.enabled", dIdx >= 0 ? dIdx : presetIdx);
        editToggleBool(pPath);
      }
    }
    else if(foco==n) ajustes_definir_p2p_ligado(!ajustes_p2p_ligado());
    else if(foco==n+1) {
      if (editState.cachedUsenetDiag.status != AIO_USENET_NONE && editState.cachedUsenetDiag.summary[0])
        snprintf(mensagem, sizeof mensagem, "%s", editState.cachedUsenetDiag.summary);
      else
        snprintf(mensagem,sizeof mensagem,"%s",i18n("O AIOStreams suporta Usenet por provedores compatíveis. Reproduzir NZB direto exige integração."));
    }
    else if(foco==n+2) openSub(SUB_FONTES_SERVICOS, 0, foco);
    else if(foco==n+3) openSub(SUB_FONTES_POSTERS, 0, foco);
    else if(foco==n+4) openSub(SUB_FONTES_PRESETS, 0, foco);
    else if(foco==n+5) openSub(SUB_FONTES_MARKETPLACE, 0, foco);
    else if(foco==n+6) startCustomAddonInput();
    else if(foco==n+7) campo(2);
    else mudar(editPendingCount() > 0 ? REVISAR : SERVICOS);
  } else if(pagina==FILTROS) {
    if(regraSelecionada<0 && foco==0) {
      if (editCycleTriBool("excludeUncached")) snprintf(mensagem, sizeof mensagem, "%s", i18n("Rascunho"));
    } else if(regraSelecionada<0 && foco>=1 && foco<=10) { regraSelecionada=foco-1; foco=0; }
    else if(regraSelecionada<0 && foco==11) leveAbrir();
    else if(regraSelecionada>=0 && foco==nConteudo()-2) openRegraEditor(regraSelecionada, foco);
    else if(foco==nConteudo()-1) mudar(editPendingCount() > 0 ? REVISAR : SERVICOS);
  } else if(pagina==AVANCADO) {
    if (foco == 0) openSub(SUB_AV_PROXY, 0, foco);
    else if (foco == 1) { startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, "templates"); openSub(SUB_AV_COMMUNITY, 0, foco); }
    else if (foco == 2) openSub(SUB_AV_SEL_SYNC, 0, foco);
    else if (foco == 3) openSub(SUB_AV_VARIANTS, 0, foco);
    else if (foco == 4) openSub(SUB_AV_PROFILES_CLIENTS, 0, foco);
    else if (foco == 5) mudar(REVISAR);
    else if (foco == 6 && editUndoAvailable(SDL_GetTicks())) startMutationPedido(AIO_OP_UNDO_SAVE, 0);
    else if (foco == 7) mudar(LEGENDAS);
    else if (foco == 8) mudar(LINKS);
    else if (foco == 9) openSub(SUB_AV_GROUPS, 0, foco);
    else if (foco == 10) openSub(SUB_AV_PLAYBACK, 0, foco);
    else if (foco == 11) openSub(SUB_AV_ANALYTICS, 0, foco);
    else if (foco == 12) openSub(SUB_AV_WATCHSTATE, 0, foco);
    else if (foco == 13) mudar(SERVICOS);
  } else if(pagina==REVISAR) {
    if (editState.hasConflict) {
      hub4RevisarAbrirModalConflito();
    } else if (editPendingCount() > 0) {
      hub4RevisarAbrirModalAplicar();
    } else {
      Uint32 agora = SDL_GetTicks();
      if (editUndoAvailable(agora)) hub4RevisarDispararEnvioUnico(AIO_OP_UNDO_SAVE, 0);
      else hub4ToastMostrar(i18n("Prazo de 15 min para desfazer expirado."), 0, agora);
    }
  } else if(pagina==LINKS) {
    if(foco<nLinksVisiveis()) {
      int i = hubLinkRealIdx(foco);
      if(i >= 0) {
        if(linkSelecionado == i) {
          celular_fechar(); linkSelecionado = -1; linkInstQr = 0;
        } else {
          linkSelecionado = -1; linkInstQr = 0; celular_fechar();
          if(celular_abrir_link(i18n("Abrir no celular"), snap.resultado[i].destino)) linkSelecionado = i;
        }
      }
    } else {
      if(linkInstQr) {
        celular_fechar(); linkInstQr = 0;
      } else {
        linkSelecionado = -1; celular_fechar();
        if(base[0] && celular_abrir_link(i18n("Link de instalação"), base)) linkInstQr = 1;
      }
    }
  } else if(pagina==LEGENDAS) {
    if(foco>=0 && foco<snap.legendas && snap.legenda[foco].idioma[0]) {
      if((foco==0 || foco==1) && snap.legendas>1) {
        AioLegenda t = snap.legenda[0]; snap.legenda[0] = snap.legenda[1]; snap.legenda[1] = t;
        if(snap.legenda[0].idioma[0]) ling_local_legenda(snap.legenda[0].idioma);
        if(snap.legenda[1].idioma[0]) ling_local_legenda2(snap.legenda[1].idioma);
      } else if(foco>1) {
        AioLegenda t = snap.legenda[1]; snap.legenda[1] = snap.legenda[foco]; snap.legenda[foco] = t;
        if(snap.legenda[1].idioma[0]) ling_local_legenda2(snap.legenda[1].idioma);
      } else {
        const char *cod = snap.legenda[0].idioma;
        const char *p1 = ling_legenda();
        if(p1[0] && strcmp(p1, cod)) ling_local_legenda2(p1);
        ling_local_legenda(cod);
      }
    }
  } else if(pagina==TITULO_BUSCA) {
    if (searchNeedsAuth) { if (foco == 0) { hubAbrirPareamento(1); } else campo(2); return; }
    AioTitleHit hits[16]; int nh = collectTitleHits(hits, 16);
    if (foco < nh) {
      snprintf(alvo, sizeof alvo, "%s", hits[foco].imdb);
      snprintf(tipo, sizeof tipo, "%s", hits[foco].tipo);
      mudar(TITULO); geracao++; atualizarRede(0);
    } else if (foco == nh) campo(2);
    else mudar(SAUDE);
  }
  else if(pagina==TITULO) {
    if(foco==nLinhas()-1) { evidenciaSelecionada=!evidenciaSelecionada; tituloPointOff=0; foco=2; }
    else if(evidenciaSelecionada && foco>=2) {
      int idx = foco - 2;
      if (idx < snap.evidencias && snap.evidencia[idx].points > 6) {
        tituloPointOff = (tituloPointOff + 6 >= snap.evidencia[idx].points) ? 0 : tituloPointOff + 6;
      }
      return;
    }
    else if(foco==0) { evidenciaSelecionada=0; tituloPointOff=0; } else if(foco==1) campo(2);
    else if(foco>=2 && foco-2<snap.resultados && snap.resultado[foco-2].destino[0]) {
      if(celular_abrir_link(i18n("Abrir no celular"),snap.resultado[foco-2].destino)) linkSelecionado=foco-2;
    }
  } else if(pagina==SAUDE) {
    if(foco==0) {
      if (rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks()) > 0) {
        rateCooldownClear(apiBase[0]?apiBase:host);
        snprintf(mensagem, sizeof mensagem, "%s", i18n("Espera cancelada."));
      } else { geracao++; atualizarRede(0); }
    } else if (foco == 1) {
      openSub(SUB_SAUDE_TESTE, 0, foco);
    } else if (foco == 2) campo(2);
    else if (foco == 3) mudar(TITULO);
    else if (foco - 4 >= 0 && foco - 4 < histCount) {
      histSel = foco - 4;
      snap.http[3] = histCache[histSel].http; snap.ms[3] = (int)histCache[histSel].clientMs;
      snap.estatisticas = histCache[histSel].statistics; snap.erros = histCache[histSel].errors;
      snap.playable = histCache[histSel].playable;
      snap.evidencias = histCache[histSel].evidenceCount; snap.evidenceOmitted = histCache[histSel].omitted;
      memcpy(snap.evidencia, histCache[histSel].evidence, sizeof snap.evidencia);
      evidenciaSelecionada = 1; mudar(TITULO); evidenciaSelecionada = 1; foco = 2;
    } else mudar(SERVICOS);
  }
  else mudar(SERVICOS);
}
static void manualConnect(void) {
  hub4PairCancelar(); aiopair_close(); entrada=4;
  teclado_abrir_com(i18n("UUID do AIOStreams"),i18n("Acesso somente leitura à configuração"),128,
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_",NULL);
  teclado_mascarar(1);
}
static void irRail(void) {
  if (pagina == PAINEL) dashboardFoco = foco;
  railOriginPage = pagina;
  railOriginFoco = foco;
  lateral = 1;
  foco = (pagina >= PAINEL && pagina <= AVANCADO) ? pagina - PAINEL
       : (pagina == LINKS || pagina == REVISAR) ? 1
       : (pagina == LEGENDAS) ? 4
       : (pagina == TITULO || pagina == TITULO_BUSCA) ? 5 : 0;
  navigationCount = 0;
}
// Rail preview: swap the section without stacking history; Back from any section returns to the overview.
static void previa(int i) {
  int target=PAINEL+i;
  if(target==pagina) return;
  if (pagina == CONTA && hub4PairAtivo()) hub4PairCancelar();
  if (pagina == PAINEL) hubSkeletonFechar(&hubDashSkel);
  historyCount=0;
  if(target!=PAINEL) { history[0].page=PAINEL; history[0].focus=dashboardFoco; history[0].side=0; historyCount=1; }
  pagina=target; dashboardReturn=0; mensagem[0]=0;
  subEditReset();
  regraSelecionada=-1; linkSelecionado=-1; linkInstQr=0; evidenciaSelecionada=0; tituloPointOff=0; celular_fechar();
}
static int dashboardCompleto(void);
static int cabecalhoIds(int *ids);
static int dashboardCta(void);
static int dashboardVis[6]={4,4,4,4,4,4};   // refeito no desenho: o cartao mais alto mostra mais
// D-pad follows the 3x2 card grid: header actions, banner CTA (when limited), then 3x2 cards.
static void dashboardTecla(SDL_Keycode k) {
  int ids[3],n=cabecalhoIds(ids),hi=-1,cta=dashboardCta(),completo=dashboardCompleto();
  for(int i=0;i<n;i++) if(ids[i]==foco) hi=i;
  int up=k==SDLK_UP, down=k==SDLK_DOWN, left=k==SDLK_LEFT, right=k==SDLK_RIGHT;
  if(hi>=0) {
    if(left) { if(hi) foco=ids[hi-1]; else irRail(); }
    else if(right) { if(hi<n-1) foco=ids[hi+1]; }
    else if(down) foco=completo?(hi==0?1:2):cta;
    return;
  }
  if(foco==cta) {
    if(up) foco=ids[n-1]; else if(down) foco=0; else if(left) irRail();
    return;
  }
  if(foco>=6) { foco=completo?0:cta; return; }
  int rolavel=completo;
  int total=dashboardTotal(foco), vis=dashboardVis[foco], step=down-up;
  if(rolavel && step && dashboardLinha[foco]+step>=0 && dashboardLinha[foco]+step<=total-vis) { dashboardLinha[foco]+=step; return; }
  if(up) foco=foco>=3?foco-3:(completo?ids[foco<n?foco:n-1]:cta);
  else if(down) { if(foco<3) foco+=3; }
  else if(left) { if(foco%3) foco--; else irRail(); }
  else if(right && foco%3<2) foco++;
}
/* A cena do Hub: tudo que troca o corpo inteiro. */
static unsigned hubCena(void) {
  unsigned c = (unsigned)pagina;
  c = c * 31u + (unsigned)subModo;
  c = c * 31u + (unsigned)(subModo != SUB_NENHUM ? subIdx + 1 : 0);
  c = c * 31u + (unsigned)(regraSelecionada + 1);
  c = c * 31u + (unsigned)evidenciaSelecionada;
  c = c * 2u + (hub2MpAtivo() ? 1u : 0u);
  c = c * 2u + (hub2ResAtivo() ? 1u : 0u);
  c = c * 2u + (hub3PickerAberto() ? 1u : 0u);
  c = c * 2u + (hub3NntpAberto() ? 1u : 0u);
  return c * 2u + (hub4PairAtivo() ? 1u : 0u);
}
static int hubCopiar(GfxMini *m) {
  float esc = gfx_px_por_unidade(), grupo = gfx_opacidade_grupo;
  memset(m, 0, sizeof *m);
  if (pagina < PAINEL || abertura < 1.0f || saindo || gfx_mini_ativo() || gfx_snap_ativo()) return 0;
  if (!gfx_mini_alvo(m, (int)(NV_TELA_W * esc + 0.5f), (int)(NV_TELA_H * esc + 0.5f))) return 0;
  gfx_mini_comecar(m, 0.0f, 0.0f, esc);
  gfx_opacidade_grupo = 1.0f;
  aioui_desenhar(SDL_GetTicks());
  gfx_opacidade_grupo = grupo;
  if (gfx_mini_ativo()) { gfx_mini_terminar(); return 1; }
  gfx_mini_liberar(m);
  return 0;
}
/* Depois da acao: a copia so fica se a cena mudou (o assistente tem a troca dele). */
static void hubTrocaAssumir(GfxMini *m, unsigned antes) {
  if (!aberto || saindo || pagina < PAINEL || hubCena() == antes) { gfx_mini_liberar(m); return; }
  hubTrocaSoltar();
  hubTroca.m = *m;
  hubTroca.t = 0.0f;
  hubTroca.ativa = 1;
  hubCenaAssentar();
}
static void eventoHub(const SDL_Event *e);
void aioui_evento(const SDL_Event *e) {
  GfxMini m;
  const unsigned antes = aberto ? hubCena() : 0u;
  const int troca = aberto && e->type == SDL_KEYDOWN && !e->key.repeat && !teclado_aberto() &&
                    (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER || nv_tecla_voltar(e)) &&
                    hubCopiar(&m);
  eventoHub(e);
  if (troca) hubTrocaAssumir(&m, antes);
}
static void eventoHub(const SDL_Event *e) {
  if(!aberto) return;
  if(saindo) return;
  if(teclado_aberto()) { teclado_evento(e); return; }
  Uint32 agoraEv = SDL_GetTicks();
  if (e->type == SDL_KEYUP) {
    hubRepeatReset(&hubRepeat);
    lastRepeatMs = 0;
    if (hub4PerguntaAberta()) (void)hub4PerguntaEvento(e);
    return;
  }
  /* Prioridade de consumo: contexto superior antes da lista e do trilho. */
  if (hub4PerguntaAberta()) {
    (void)hub4PerguntaEvento(e);
    return;
  }
  if (hubPerguntaOpen) {
    if (e->type != SDL_KEYDOWN) return;
    SDL_Keycode k = e->key.keysym.sym;
    if (nv_tecla_voltar(e)) { hubPerguntaFechar(); return; }
    if (k == SDLK_LEFT || k == SDLK_UP) { hubPerguntaFocus = 0; return; }
    if (k == SDLK_RIGHT || k == SDLK_DOWN) { hubPerguntaFocus = 1; return; }
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
      int act = hubPerguntaAction;
      int foc = hubPerguntaFocus;
      hubPerguntaFechar();
      if (foc == 0) {
        if (act == 1) startMutationPedido(AIO_OP_APPLY_DRAFT, 0);
        else if (act == 2) { editDiscard(); snprintf(mensagem, sizeof mensagem, "%s", i18n("Rascunho descartado.")); }
      }
      return;
    }
    return;
  }
  if (hub3PickerAberto()) {
    if (e->type == SDL_KEYDOWN) (void)hub3PickerEvento(e);
    return;
  }
  if (hub3NntpAberto()) {
    if (e->type == SDL_KEYDOWN) (void)hub3NntpEvento(e);
    return;
  }
  if (hub2ResAtivo()) {
    if (e->type == SDL_KEYDOWN) (void)hub2ResEvento(e, agoraEv);
    return;
  }
  if (subModo == SUB_FONTES_MARKETPLACE && hub2MpAtivo()) {
    if (hub2MpEvento(e, agoraEv)) {
      int mpDet = hub2MpConsumirDetalheIdx();
      if (mpDet >= 0) {
        hub2MpFechar();
        subModo = SUB_FONTES_PRESETS;
        openSub(SUB_FONTES_PRESET_DET, mpDet, mpDet);
      } else if (!hub2MpAtivo()) {
        subVoltar();
      }
      return;
    }
    return;
  }
  if(e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
  if (subModo == SUB_AV_COMMUNITY) {
    if (hub4TmplEvento(e)) return;
  }
  if (pagina == REVISAR) {
    if (hub4RevisarEvento(e)) return;
  }
  if (hub4PairAtivo()) {
    if (hub4PairEvento(e)) return;
  }
  if (subModo == SUB_AV_PROXY) {
    if (hub3ProxyEvento(e)) return;
  }
  if (subModo == SUB_SAUDE_TESTE) {
    if (hub3HealthEvento(e, agoraEv)) return;
  }
  if (entrada == 30) {
    if (nv_tecla_voltar(e)) {
      celb_fechar_dono(CELB_TECLADO);
      entrada = subInputKind = 0;
      mensagem[0] = 0;
    }
    return;
  }
  /* MV-01: HubRepeatThrottle (125 ms) nas 4 direções com reset em !repeat. */
  {
    HubDir evDir = k == SDLK_UP ? HUB_DIR_UP
                 : k == SDLK_DOWN ? HUB_DIR_DOWN
                 : k == SDLK_LEFT ? HUB_DIR_LEFT
                 : k == SDLK_RIGHT ? HUB_DIR_RIGHT : HUB_DIR_NONE;
    if (evDir != HUB_DIR_NONE) {
      Uint32 repTs = e->key.timestamp ? e->key.timestamp : agoraEv;
      if (e->key.repeat && lastRepeatMs && !hubRepeat.ativo) {
        hubRepeat.ativo = 1;
        hubRepeat.ultimaDir = evDir;
        hubRepeat.ultimoMs = lastRepeatMs;
      }
      if (!hubRepeatPermitir(&hubRepeat, evDir, repTs, e->key.repeat)) return;
      lastRepeatMs = repTs;
    } else if (!e->key.repeat) {
      hubRepeatReset(&hubRepeat);
      lastRepeatMs = 0;
    }
  }
  if(dashboardReturn && k==SDLK_RIGHT) {
    pagina=PAINEL; lateral=0; foco=dashboardFoco; dashboardReturn=0;
    if(historyCount && history[historyCount-1].page==PAINEL) historyCount--;
    navigationCount=0; return;
  }
  if(nv_tecla_voltar(e)) {
    if (subModo != SUB_NENHUM && subVoltar()) return;
    if(entrada==3 || linkSelecionado>=0 || linkInstQr) { celular_fechar(); entrada=0; linkSelecionado=-1; linkInstQr=0; return; }
    if(pagina==FILTROS && regraSelecionada>=0) { foco=regraSelecionada+1; lateral=0; regraSelecionada=-1; railOriginPage=-1; return; }
    if(lateral && railOriginPage>=0) {
      pagina=railOriginPage; lateral=0; foco=pagina==PAINEL?dashboardFoco:railOriginFoco;
      railOriginPage=-1; navigationCount=0; return;
    }
    if(pagina==PAINEL && lateral) { lateral=0; foco=dashboardFoco; railOriginPage=-1; navigationCount=0; return; }
    if(dashboardReturn) {
      pagina=PAINEL; lateral=0; foco=dashboardFoco; dashboardReturn=0;
      if(historyCount && history[historyCount-1].page==PAINEL) historyCount--;
      navigationCount=0; return;
    }
    if(pagina==SAUDE && histSel>=0) { histSel=-1; return; }
    if(pagina==TITULO && evidenciaSelecionada) { evidenciaSelecionada=0; foco=2; return; }
    if(historyCount) {
      int prevPage = pagina;
      historyCount--; pagina=history[historyCount].page;
      foco=history[historyCount].focus; lateral=history[historyCount].side;
      navigationCount=0; celular_fechar(); mensagem[0]=0;
      if (prevPage < PAINEL && pagina < PAINEL && pagina != prevPage) {
        hubWizardAnimTrocar(&hubWizAnim, pagina, -1);
      }
      if(pagina==PAINEL) dashboardReturn=0;
    } else tentarFechar();
    return;
  }
  if (pagina == PAINEL && !lateral && hubSkeletonAtivo(agoraEv)) {
    return;
  }
  if(pagina==PAINEL && !lateral && (k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT || k==SDLK_RIGHT)) {
    dashboardTecla(k); return;
  }
  // Moving along the rail previews each section at once, so the rail visibly opens pages.
  if(lateral && pagina>=PAINEL && pagina!=REVISAR && (k==SDLK_UP || k==SDLK_DOWN)) {
    int next=foco+(k==SDLK_DOWN?1:-1);
    if(next>=0 && next<7) { foco=next; previa(next); }
    return;
  }
  if(lateral && pagina>=PAINEL && pagina!=REVISAR && k==SDLK_RIGHT) {
    lateral=0;
    foco=(pagina==PAINEL) ? dashboardFoco
       : (pagina==railOriginPage && railOriginFoco>=0 && railOriginFoco<nLinhas()) ? railOriginFoco
       : (pagina==TITULO && nLinhas()>2 ? 2 : 0);
    railOriginPage=-1; navigationCount=0; return;
  }
  if (subModo != SUB_NENHUM && (k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT || k==SDLK_RIGHT || k==SDLK_PAGEUP || k==SDLK_PAGEDOWN) && subEvento(k)) return;
  if(k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT || k==SDLK_RIGHT) {
    int first=0,total=0,step=(k==SDLK_DOWN)-(k==SDLK_UP);
    if(subModo != SUB_NENHUM) total=subNConteudo();
    else if(pagina==CATALOGOS) total=snap.catalogos+1;
    else if(pagina==TITULO) { first=2;total=evidenciaSelecionada?snap.evidencias:snap.resultados; }
    else if(pagina==FONTES) total=hubFontesFechada()?1:(snap.addons-nLegendas()+hubFontesServicosVisiveis()+7);
    else if(pagina==LINKS) total=nConteudo();
    else if(pagina==FILTROS) total=regraSelecionada>=0?nConteudo()-1:12;
    else if(pagina==LEGENDAS) total=nConteudo();
    else if(pagina==SAUDE) total=nConteudo();
    else if(pagina==AVANCADO) total=nConteudo();
    else if(pagina==TITULO_BUSCA && !searchNeedsAuth) total=nConteudo();
    int adjacent=foco+step,visible=0;
    for(int i=0;i<navigationCount;i++) if(navigationTargets[i].foco==adjacent && navigationTargets[i].lateral==0) visible=1;
    // Reveal an adjacent hidden row before geometry can select a footer.
    if(!lateral && step && foco>=first && foco<first+total && adjacent>=first && adjacent<first+total && !visible) { foco=adjacent;return; }
    int current=-1;
    for(int i=0;i<navigationCount;i++) if(navigationTargets[i].foco==foco && navigationTargets[i].lateral==lateral) current=i;
    int next=focus_rect_nearest(navigationRects,navigationCount,current,
      (k==SDLK_RIGHT)-(k==SDLK_LEFT),(k==SDLK_DOWN)-(k==SDLK_UP));
    if(next>=0) {
      if(next==current && k==SDLK_LEFT && !lateral && pagina>=PAINEL && pagina!=REVISAR && subModo==SUB_NENHUM) {
        irRail(); return;
      }
      if(!lateral && navigationTargets[next].lateral) {
        if(pagina==PAINEL) dashboardFoco=foco;
        railOriginPage=pagina; railOriginFoco=foco;
      }
      foco=navigationTargets[next].foco; lateral=navigationTargets[next].lateral; return;
    }
  }
  if(pagina==CATALOGOS && !lateral && foco<snap.catalogos && (k==SDLK_PAGEUP || k==SDLK_PAGEDOWN)) {
    int f=fileira(foco);
    if(f>=0) { fil_mover(f,k==SDLK_PAGEUP?-1:1); desc_remontar_fileiras(); }
    return;
  }
  if(pagina==INSTANCIA && (k==SDLK_PAGEUP || k==SDLK_PAGEDOWN)) {
    maisHosts = !maisHosts; foco = maisHosts ? 4 : 0; return;
  }
  if(pagina==INSTANCIA && (k==SDLK_UP || k==SDLK_DOWN)) {
    if (foco == 8 || foco == 9) {
      if (k == SDLK_UP) foco = 10;
      return;
    }
    const int ordem[]={0,1,2,3,10,7}, outras[]={4,5,6,10,7};
    const int *v=maisHosts?outras:ordem; int n=maisHosts?5:6;
    for(int i=0;i<n;i++) if(v[i]==foco) {
      int j=i+(k==SDLK_UP?-1:1); if(j>=0 && j<n) foco=v[j]; return;
    }
  }
  if(pagina==INSTANCIA && (k==SDLK_LEFT || k==SDLK_RIGHT) && (foco>=7 && foco<=9)) {
    int next = foco + (k==SDLK_RIGHT?1:-1);
    if (next>=7 && next<=9) { foco=next; return; }
  }
  if(k==SDLK_LEFT && !lateral && pagina>=PAINEL && pagina!=REVISAR && subModo==SUB_NENHUM) { irRail(); }
  else if(k==SDLK_RIGHT && lateral) { lateral=0; foco=0; }
  else if(k==SDLK_UP && foco>0) foco--;
  else if(k==SDLK_DOWN && foco<(lateral?7:nLinhas())-1) foco++;
  else if((k==SDLK_RETURN || k==SDLK_KP_ENTER) && !e->key.repeat) acao();
}
static int uuidValido(const char *uuid) {
  return uuid && uuid[0] && strlen(uuid) < sizeof configUuid &&
    strspn(uuid, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") == strlen(uuid);
}

/* O Companion ja entregou os dois campos. Abrir o teclado pareado aqui
 * roubaria a tela do celular no meio da confirmacao. */
static int entrarUsuario(const char *uuid, const char *senha) {
  char cred[1024];
  if (!uuidValido(uuid) || !senha || !*senha || strlen(senha) >= 768 || strncmp(host, "https://", 8)) return 0;
  int n = snprintf(cred, sizeof cred, "%s:%s", uuid, senha);
  int ok = n > 0 && (size_t)n < sizeof cred && aio_basic(cred, configAuth, sizeof configAuth);
  wipeBuf(cred, sizeof cred);
  if (!ok) return 0;
  snprintf(configOrigin, sizeof configOrigin, "%s", host);
  snprintf(configApiBase, sizeof configApiBase, "%s", apiBase[0] ? apiBase : host);
  if (!base[0]) {
    snprintf(identidade.config_id, sizeof identidade.config_id, "%s", uuid);
    updateScope();
  }
  pendingSessionUpgrade = 1;
  geracao++;
  atualizarRede(!base[0]);
  return 1;
}

static void receber(const char *texto) {
  if (entrada >= 20) { subReceber(texto); entrada = subInputKind = 0; return; }
  char origem[256] = "", api[1024] = "";
  if(entrada==4) {
    if (!uuidValido(texto)) return;
    snprintf(configUuid,sizeof configUuid,"%s",texto);
    entrada=5;
    teclado_contexto("AIOStreams");
    teclado_abrir_com(i18n("Senha do AIOStreams"),i18n("Credenciais ocultas"),768, AIO_ALFA_SENHA, NULL);
    teclado_mascarar(1); teclado_tipo(TECLADO_TIPO_SENHA); return;
  } else if(entrada==5) {
    if (!entrarUsuario(configUuid, texto))
      snprintf(mensagem, sizeof mensagem, "%s", i18n("Acesso recusado. Confira UUID e senha."));
    wipeBuf(configUuid,sizeof configUuid);
  } else if(entrada==7) {
    if (!texto[0] || strlen(texto) >= 768) snprintf(mensagem, sizeof mensagem, "%s", i18n("Mínimo de caracteres inválido para senha."));
    else startCreateAccount(texto);
  } else if(entrada==1) {
    if(aio_api_base(texto, api, sizeof api) && aio_url(api, origem, sizeof origem) &&
       !strchr(texto,'?') && !strchr(texto,'#')) {
      instanceHost(api); qrAtual(); mudar(SERVICOS);
    } else snprintf(mensagem,sizeof mensagem,"%s",i18n("URL inválida. Use apenas a origem HTTP ou HTTPS, sem credenciais."));
  } else if(entrada==2) {
    if(!texto[0] || strlen(texto) >= sizeof buscaTermo) {
      snprintf(mensagem,sizeof mensagem,"%s",i18n("ID do título inválido."));
    } else if(isExplicitTitleId(texto)) {
      snprintf(alvo,sizeof alvo,"%s",texto); strcpy(tipo,strchr(texto,':')?"series":"movie");
      mudar(TITULO); geracao++; atualizarRede(0);
    } else {
      snprintf(buscaTermo, sizeof buscaTermo, "%s", texto);
      desc_buscar(buscaTermo);
      mudar(TITULO_BUSCA);
    }
  } else if(aio_url(texto,origem,sizeof origem) && aio_api_base(texto, api, sizeof api) && !strchr(texto,'#') &&
      strstr(texto,"/manifest.json") &&
      (strstr(texto,"/manifest.json")[14]==0 || strstr(texto,"/manifest.json")[14]=='?') && strlen(texto)<sizeof base) {
    if(strcmp(base,texto)) clearAuthorization();
    wipeBuf(importarDraftLink, sizeof importarDraftLink);
    snprintf(base,sizeof base,"%s",texto);
    if (!aio_identidade_url(base, &identidade)) memset(&identidade, 0, sizeof identidade);
    instanceHost(api); qrAtual(); geracao++; atualizarRede(1);
  } else {
    snprintf(importarDraftLink, sizeof importarDraftLink, "%s", texto ? texto : "");
    snprintf(mensagem,sizeof mensagem,"%s",i18n("Link inválido. Copie o manifesto em Salvar e instalar no AIOStreams."));
  }
  entrada=0;
}
void aioui_atualizar(float dt,Uint32 agora) {
  if(!aberto) return;
  movimento(dt);
  if(saindo) { if(abertura<=0) encerrar(); return; }
  if(perfil!=perfis_ativo() || strcmp(usuario,sessao_usuario()) || (indice>=0 && versao!=addons_versao())) { fechar(); return; }
  if(teclado_aberto()) teclado_atualizar(dt,agora);
  if (entrada == 30 && !celb_embutido(CELB_TECLADO)) {
    entrada = subInputKind = 0;
    mensagem[0] = 0;
  }
  if(entrada && entrada != 30) {
    int r=teclado_resultado();
    if(r==TECLADO_PRONTO) { receber(teclado_texto()); teclado_esquecer(); }
    else if(r==TECLADO_CANCELOU) { entrada=0; wipeBuf(configUuid,sizeof configUuid); }
  }
  hub2MpAtualizar(dt, agora);
  if (hub2MpAtivo()) {
    int mpDet = hub2MpConsumirDetalheIdx();
    if (mpDet >= 0) {
      hub2MpFechar();
      subModo = SUB_FONTES_PRESETS;
      openSub(SUB_FONTES_PRESET_DET, mpDet, mpDet);
    }
  }
  hub2ResAtualizar(dt, agora);
  if (hub3PickerAberto()) hub3PickerAtualizar(dt, agora);
  if (hub3NntpAberto()) hub3NntpAtualizar(dt, agora);
  if (subModo == SUB_AV_PROXY) hub3ProxyAtualizar(dt, agora);
  if (subModo == SUB_SAUDE_TESTE) hub3HealthAtualizar(dt, agora);
  if (subModo == SUB_AV_COMMUNITY) hub4TmplAtualizar(dt, agora);
  hub4PairAtualizar(dt, agora);
  if (hubDashSkel.carregando && !pendente && !ocupado && snap.valida) {
    (void)hubSkeletonAceitar(&hubDashSkel, hubDashSkelGen);
  }
  hubSkeletonAtualizar(&hubDashSkel, dt, agora, hubReduzido());
  if(entrada==3 || entrada==30) {
    char texto[2048];
    int chegou = entrada == 30 ? celb_pegar(CELB_TECLADO, texto, sizeof texto) : celular_pegar(texto, sizeof texto);
    if(chegou) {
      int phoneSubInput = entrada == 30;
      if (phoneSubInput) mensagem[0] = 0;
      receber(texto);
      wipeBuf(texto,sizeof texto);
      if(!phoneSubInput) celular_fechar();
    }
  }
  int syncPendente = 0, pedirLink = 0;
  pthread_mutex_lock(&trava);
  if(entregue && !entregaMem) entregaMem=calloc(1,sizeof *entregaMem);   // fio sem memoria: retrato vazio
  if(entregue && entregaMem) {
    if(entregaGeracao==geracao) {
      const char *ep = apiBase[0] ? apiBase : host;
      if (entregaStatusCat) {
        // Resposta sem add-ons (erro, corpo vazio) nao apaga o catalogo que ja esta na tela.
        if (entregaStatusCat->nPresets > 0 || !editState.statusCat || !editState.statusCat->nPresets) {
          freeStatusCat(); editState.statusCat = entregaStatusCat;
        } else free(entregaStatusCat);
        entregaStatusCat = NULL;
      }
      if (entregaOp == AIO_OP_FETCH_CATALOGS || entregaOp == AIO_OP_PREVIEW_FORMAT || entregaOp == AIO_OP_HEALTH_TEST ||
          entregaOp == AIO_OP_SYNC_RESOLVE || entregaOp == AIO_OP_VARIANTS_EVAL || entregaOp == AIO_OP_COMMUNITY_LIST) {
        if (entregaOpHttp == 429) {
          int w = entregaOpRetry > 0 ? entregaOpRetry : 60;
          rateCooldownSet(ep, 1, w, agora); pendente = 0;
        }
        if (entregaOp == AIO_OP_FETCH_CATALOGS) {
          free(editState.remoteCats);
          editState.remoteCats = entregaRemoteCats; entregaRemoteCats = NULL;
          if (!editState.remoteCats || entregaOpHttp >= 400)
            snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entregaOpHttp);
          else
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Catálogos remotos carregados."));
        } else if (entregaOp == AIO_OP_PREVIEW_FORMAT) {
          if (entregaHasFmtPreview) {
            editState.formatPreview = entregaFmtPreview;
            editState.hasFormatPreview = 1;
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Prévia do formatador atualizada."));
          } else {
            snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entregaOpHttp);
          }
        } else if (entregaOp == AIO_OP_HEALTH_TEST) {
          free(editState.healthResult);
          editState.healthResult = entregaHealthRes; entregaHealthRes = NULL;
          if (!editState.healthResult || entregaOpHttp >= 400)
            snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entregaOpHttp);
          else
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Teste de saúde concluído."));
          hub3HealthNotificarResultado(entregaOpHttp, entregaOpRetry, agora);
        } else if (entregaOp == AIO_OP_SYNC_RESOLVE) {
          free(editState.syncResult);
          editState.syncResult = entregaSyncRes; entregaSyncRes = NULL;
          if (!editState.syncResult || entregaOpHttp >= 400)
            snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entregaOpHttp);
          else
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Regras sincronizadas resolvidas."));
        } else if (entregaOp == AIO_OP_VARIANTS_EVAL) {
          free(editState.variantsResult);
          editState.variantsResult = entregaVariantsRes; entregaVariantsRes = NULL;
          if (!editState.variantsResult || entregaOpHttp >= 400)
            snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entregaOpHttp);
          else
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Variantes avaliadas."));
        } else {
          free(editState.communityList);
          editState.communityList = entregaCommunity; entregaCommunity = NULL;
          if (!editState.communityList || entregaOpHttp >= 400)
            snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entregaOpHttp);
          else
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Templates da comunidade carregados."));
        }
      } else if (entregaOp == AIO_OP_APPLY_DRAFT || entregaOp == AIO_OP_UNDO_SAVE) {
        if (entrega.http[2] == 429) {
          int w = entrega.retry[2] > 0 ? entrega.retry[2] : 60;
          rateCooldownSet(ep, 2, w, agora); pendente = 0;
        }
        if (entregaWriteConflict) {
          editState.hasConflict = 1;
          editState.conflictOp = entregaOp;
          snprintf(editState.conflictPath, sizeof editState.conflictPath, "%s", entregaConflictPath);
          if (editState.r1ConflictJson) { wipeBuf(editState.r1ConflictJson, editState.r1ConflictLen); free(editState.r1ConflictJson); }
          editState.r1ConflictJson = entregaR1Json; editState.r1ConflictLen = entregaR1Len; entregaR1Json = NULL;
          snprintf(mensagem, sizeof mensagem, "%s", i18n("Conflito detectado: configuração mudou no servidor."));
          hub4RevisarNotificarConflito(agora);
        } else if (entregaWriteOk) {
          // Escrita confirmada: limpa o conflito — senao a proxima revisao
          // continua roteando para a tela de conflito (desfazer antigo).
          editState.hasConflict = 0; editState.conflictPath[0] = 0;
          if (entregaOp == AIO_OP_APPLY_DRAFT) {
            if (editState.undoR0Json) { wipeBuf(editState.undoR0Json, editState.undoR0Len); free(editState.undoR0Json); }
            if (editState.undoAppliedJson) { wipeBuf(editState.undoAppliedJson, editState.undoAppliedLen); free(editState.undoAppliedJson); }
            if (entregaR1Json) {
              // Desfazer parte da revisao do servidor imediatamente anterior ao
              // PUT — inclusive se ela mudou depois do conflito mostrado na TV.
              editState.undoR0Json = entregaR1Json; editState.undoR0Len = entregaR1Len; entregaR1Json = NULL;
              if (editState.r1ConflictJson) { wipeBuf(editState.r1ConflictJson, editState.r1ConflictLen); free(editState.r1ConflictJson); editState.r1ConflictJson = NULL; editState.r1ConflictLen = 0; }
              wipeBuf(editState.r0Json, editState.r0Len); free(editState.r0Json);
              editState.r0Json = NULL; editState.r0Len = 0;
            } else {
              editState.undoR0Json = editState.r0Json; editState.undoR0Len = editState.r0Len;
              editState.r0Json = NULL; editState.r0Len = 0;
            }
            editState.undoAppliedJson = entregaAfterJson; editState.undoAppliedLen = entregaAfterLen; entregaAfterJson = NULL;
            editState.nUndoPaths = entregaNTouched;
            memcpy(editState.undoPaths, entregaTouchedPaths, sizeof editState.undoPaths);
            editState.hasUndo = (editState.undoR0Json && editState.undoAppliedJson);
            editState.undoExpiresMs = agora + 15u * 60u * 1000u;
            editDiscard();
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Salvo e verificado · Desfazer disponível por 15 min"));
          } else {
            if (editState.undoR0Json) { wipeBuf(editState.undoR0Json, editState.undoR0Len); free(editState.undoR0Json); editState.undoR0Json = NULL; }
            if (editState.undoAppliedJson) { wipeBuf(editState.undoAppliedJson, editState.undoAppliedLen); free(editState.undoAppliedJson); editState.undoAppliedJson = NULL; }
            editState.hasUndo = 0; editState.nUndoPaths = 0;
            snprintf(mensagem, sizeof mensagem, "%s", i18n("Desfeito e verificado."));
          }
          if (entregaRawJson) {
            if (editState.r0Json) { wipeBuf(editState.r0Json, editState.r0Len); free(editState.r0Json); }
            editState.r0Json = entregaRawJson; editState.r0Len = entregaRawLen; entregaRawJson = NULL;
          }
          snap.addons = entrega.addons; memcpy(snap.addon, entrega.addon, sizeof snap.addon);
          snap.servicos = entrega.servicos; memcpy(snap.servico, entrega.servico, sizeof snap.servico);
          snap.detalhes = entrega.detalhes; snap.detalhesOmitidos = entrega.detalhesOmitidos;
          memcpy(snap.detalhe, entrega.detalhe, sizeof snap.detalhe);
          memcpy(snap.regras, entrega.regras, sizeof snap.regras);
          memcpy(snap.resumo, entrega.resumo, sizeof snap.resumo);
          snap.usenet = entrega.usenet;
          editRefreshCache();
          authMode = entregaAuthMode;
          desc_repetir(); desc_remontar_fileiras();
          if (entregaOp == AIO_OP_APPLY_DRAFT) { hub4RevisarNotificarAplicado(agora); leveAposAplicar(agora); }
          else hub4RevisarNotificarDesfeito(agora);
        } else {
          hub4RevisarNotificarErroEnvio();
          authMode = entregaAuthMode;
          snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entrega.http[2]);
        }
      } else if (entregaOp != AIO_OP_LOGOUT_SESSION) {
        char focusedStableId[96] = "";
        int focusedStableKind = 0;
        if (pagina == FONTES && !lateral && subModo == SUB_NENHUM && foco >= 0) {
          int ai = hubFontesAddonRealIdx(foco);
          if (ai >= 0 && ai < snap.addons) {
            snprintf(focusedStableId, sizeof focusedStableId, "%s", snap.addon[ai].nome);
            focusedStableKind = 1;
          }
        } else if (pagina == CATALOGOS && !lateral && subModo == SUB_NENHUM && foco >= 0 && foco < snap.catalogos) {
          snprintf(focusedStableId, sizeof focusedStableId, "%s", snap.catalogo[foco].id);
          focusedStableKind = 2;
        }
        AioSnapshot *prevSnap = NULL;
        int prevValid = snap.valida;
        if (entregaOp == AIO_OP_CREATE_USER && prevValid && !entrega.catalogos) {
          prevSnap = malloc(sizeof *prevSnap);
          if (prevSnap) *prevSnap = snap;
        }
        snap=entrega; ultimaAtualizacao=time(NULL); trace();
        if (focusedStableKind == 1) {
          const char *ids[AIO_MAX]; int nIds = 0;
          for (int ai = 0; ai < snap.addons && nIds < AIO_MAX; ai++) {
            if (!snap.addon[ai].legenda) ids[nIds++] = snap.addon[ai].nome;
          }
          int nf = hubRestaurarFocoPorId(ids, nIds, focusedStableId, foco);
          foco = nf >= 0 ? nf : 0;
        } else if (focusedStableKind == 2) {
          const char *ids[AIO_MAX]; int nIds = 0;
          for (int ci = 0; ci < snap.catalogos && nIds < AIO_MAX; ci++) ids[nIds++] = snap.catalogo[ci].id;
          int nf = hubRestaurarFocoPorId(ids, nIds, focusedStableId, foco);
          foco = nf >= 0 ? nf : 0;
        }
        if (entregaOp == AIO_OP_CREATE_USER) {
          if (prevSnap) {
            snap.manifestAccess = prevSnap->manifestAccess;
            snap.catalogos = prevSnap->catalogos;
            memcpy(snap.catalogo, prevSnap->catalogo, sizeof snap.catalogo);
            snap.catalogTotal = prevSnap->catalogTotal;
            snap.catalogOmitted = prevSnap->catalogOmitted;
            snap.recursos = prevSnap->recursos;
            snprintf(snap.nome, sizeof snap.nome, "%s", prevSnap->nome);
            snprintf(snap.versao, sizeof snap.versao, "%s", prevSnap->versao);
            free(prevSnap);
          }
          snap.valida = entrega.valida || prevValid;
          if (snap.valida && snap.configAccess == AIO_AVAILABLE) snap.configurada = 1;
        }
        authMode = entregaAuthMode;
        searchNeedsAuth = entregaSearchNeedsAuth;
        int peloCelular = entregaOp == AIO_OP_INSPECT && celEstado == 1 && celGeracao == entregaGeracao;
        if (peloCelular) {
          /* A sessao apaga o Basic. A resposta validada confirma a entrada. */
          int autenticada = snap.configAccess == AIO_AVAILABLE && snap.configurada && authMode != AIO_AUTH_NONE;
          if (!celDireto && snap.configAccess == AIO_RESTRICTED) celEstado = 3;
          else if (!celDireto && autenticada && entregaInstalar && !snap.valida && snap.http[0] != 429) {
            celEstado = 4;
            pedirLink = 1;
          }
          else celEstado = snap.valida && (celDireto || autenticada) ? 2 : 0;
        }
        if (entregaDiscardPass) { wipeBuf(configAuth, sizeof configAuth); }
        else if (entregaCreatedAuth[0]) { snprintf(configAuth, sizeof configAuth, "%s", entregaCreatedAuth); }
        wipeBuf(entregaCreatedAuth, sizeof entregaCreatedAuth);
        if (entregaCreatedUuid[0]) {
          // A nova instalacao comeca vazia: descartar baseline/rascunho/undo da
          // configuracao anterior antes de instalar o raw recem-criado abaixo.
          editDiscard();
          if (editState.r0Json) { wipeBuf(editState.r0Json, editState.r0Len); free(editState.r0Json); editState.r0Json = NULL; editState.r0Len = 0; }
          if (editState.undoR0Json) { wipeBuf(editState.undoR0Json, editState.undoR0Len); free(editState.undoR0Json); editState.undoR0Json = NULL; editState.undoR0Len = 0; }
          if (editState.undoAppliedJson) { wipeBuf(editState.undoAppliedJson, editState.undoAppliedLen); free(editState.undoAppliedJson); editState.undoAppliedJson = NULL; editState.undoAppliedLen = 0; }
          editState.hasUndo = 0; editState.nUndoPaths = 0;
          snprintf(identidade.config_id, sizeof identidade.config_id, "%s", entregaCreatedUuid);
          snprintf(configOrigin, sizeof configOrigin, "%s", host);
          snprintf(configApiBase, sizeof configApiBase, "%s", apiBase[0] ? apiBase : host);
          updateScope();
          snprintf(mensagem, sizeof mensagem, "%s", i18n("Nova configuração criada no AIOStreams."));
        } else if (entregaOp == AIO_OP_CREATE_USER) {
          snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entrega.http[2]);
        }
        if (entregaRawJson && editState.draftJson && editState.nTouched > 0) {
          if (hub4RevisarAguardandoRecarga()) {
            /* HT-05: aplica nova baseline do servidor preservando draftJson + touchedPaths locais. */
            (void)hub4RevisarAplicarNovaBaseline(entregaRawJson, entregaRawLen);
          }
          wipeBuf(entregaRawJson, entregaRawLen); free(entregaRawJson); entregaRawJson = NULL;
        }
        if (entregaRawJson) {
          if (editState.r0Json) { wipeBuf(editState.r0Json, editState.r0Len); free(editState.r0Json); }
          editState.r0Json = entregaRawJson; editState.r0Len = entregaRawLen; entregaRawJson = NULL;
          editState.hasParentConfig = entregaHasParent;
          editState.hasVariants = entregaHasVariants;
          snprintf(editState.variantSummary, sizeof editState.variantSummary, "%s", entregaVariantSummary);
        }
        editRefreshCache();
        (void)hubSkeletonAceitar(&hubDashSkel, hubDashSkelGen);
        if (hub2MpAtivo()) {
          int okSt = (editState.statusCat && editState.statusCat->loaded && editState.statusCat->nPresets > 0);
          hub2MpNotificarStatus(hub2MpPedidoGen(), okSt, snap.http[1] ? snap.http[1] : (okSt ? 200 : 503), agora);
        }
        if(!alvo[0] && indice>=0) {
          loadHistory();
          if(histCount > 0) {
            AddonAioRequest *last = &histCache[0];
            snap.http[3]=last->http; snap.ms[3]=(int)last->clientMs;
            snap.estatisticas=last->statistics; snap.erros=last->errors; snap.playable=last->playable;
            snap.evidencias=last->evidenceCount; snap.evidenceOmitted=last->omitted;
            memcpy(snap.evidencia,last->evidence,sizeof snap.evidencia);
            printf("[aio] history present=1 status=%d statistics=%d errors=%d evidence=%d\n",last->http,last->statistics,last->errors,last->evidenceCount); fflush(stdout);
          }
        }
        for(int k=0;k<6;k++) if(snap.retry[k]>0) {
          unsigned wait=(unsigned)(snap.retry[k]>3600?3600:snap.retry[k]);
          proximaConsulta=agora+wait*1000u;
          snprintf(proximaEp, sizeof proximaEp, "%s", ep);
          rateCooldownSet(ep, k, (int)wait, agora);
          pendente = 0; // Stop spinner immediately on HTTP 429!
        }
        if (snap.http[2] == 403 && editState.r0Json) {
          /* Acesso que já abriu a configuração: 403 pode passar sozinho. Fica o login, o rascunho e o desfazer. */
          snap.configAccess = AIO_FAILED;
          snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), 403);
        } else if((configAuth[0] || authMode != AIO_AUTH_NONE) && snap.configAccess==AIO_RESTRICTED) {
          snap.accessRefused = 1;
          clearAuthorization();
          editRefreshCache();
          snprintf(mensagem,sizeof mensagem,"%s",i18n("Acesso recusado. Confira UUID e senha."));
        }
        if (!snap.valida && !pedirLink && entregaOp != AIO_OP_CREATE_USER &&
            snap.configAccess != AIO_RESTRICTED && snap.http[2] != 429 && snap.http[0] != 429)
          snprintf(mensagem,sizeof mensagem,"%s",i18n("Manifesto indisponível, inválido ou ainda exige configuração."));
        if (entregaInstalar && snap.valida && (!peloCelular || celEstado == 2)) {
          snprintf(base, sizeof base, "%s", entregaBase);
          syncPendente = 1;
        }
      }
    }
    if (entregaRawJson) { wipeBuf(entregaRawJson, entregaRawLen); free(entregaRawJson); entregaRawJson = NULL; entregaRawLen = 0; }
    if (entregaAfterJson) { wipeBuf(entregaAfterJson, entregaAfterLen); free(entregaAfterJson); entregaAfterJson = NULL; entregaAfterLen = 0; }
    if (entregaR1Json) { wipeBuf(entregaR1Json, entregaR1Len); free(entregaR1Json); entregaR1Json = NULL; entregaR1Len = 0; }
    free(entregaStatusCat); entregaStatusCat = NULL;
    free(entregaRemoteCats); entregaRemoteCats = NULL;
    free(entregaHealthRes); entregaHealthRes = NULL;
    free(entregaSyncRes); entregaSyncRes = NULL;
    free(entregaVariantsRes); entregaVariantsRes = NULL;
    free(entregaCommunity); entregaCommunity = NULL;
    memset(&entregaFmtPreview, 0, sizeof entregaFmtPreview);
    entregaHasFmtPreview = entregaOpHttp = entregaOpRetry = 0;
    memset(&entrega,0,sizeof entrega); free(entregaMem); entregaMem=NULL; memset(entregaBase,0,sizeof entregaBase); entregue=0;
  }
  if (nuvioSyncState) {
    if (nuvioSyncGeracao == geracao) {
      if (celGeracao == geracao) celSalvo = nuvioSyncState;
      const char *aviso = nuvioSyncState == CEL_AIO_CONTA ? i18n("Sincronizado na conta Nuvio.") :
                          nuvioSyncState == CEL_AIO_LOCAL ? i18n("Salvo localmente; não foi possível sincronizar na conta Nuvio.") :
                          i18n("Não foi possível salvar");
      snprintf(mensagem, sizeof mensagem, "%s", aviso);
    }
    nuvioSyncState = 0;
  }
  pthread_mutex_unlock(&trava);
  if (pedirLink) {
    /* Login confirmado. Sem um manifesto validado, os dois aparelhos pedem o
     * link e Voltar sai da configuracao em vez de revelar um painel vazio. */
    mudar(IMPORTAR);
    historyCount = 0;
    foco = 2;
    hubWizardAnimReset(&hubWizAnim, IMPORTAR);
  }
  // As operacoes de add-on tomam addonTrava e precisam ficar fora de trava.
  if (syncPendente) {
    int peloCelular = celGeracao == geracao && celEstado == 2;
    if (addons_adicionar("AIOStreams", base)) {
      indice = addons_n()-1; instanciaSelecionada = indice; versao = addons_versao(); instanciaVersao = versao;
      aio_identidade_url(base, &identidade);
      updateScope();
      int salvo = guardarInstalacao();
      if (peloCelular) celSalvo = salvo;
      desc_repetir();
      if (!peloCelular) mudar(PRONTO);
    } else {
      if (peloCelular) celEstado = 0;
      snprintf(mensagem,sizeof mensagem,"%s",i18n("AIOStreams já instalado ou lista cheia."));
    }
  }
  iniciarRede();
}

// Rendering is fixed-cost per visible page: no network, JSON, regex or allocation.
static const float aioOk[3]    = { GFX_TOK_RGB(NV_C_PRESSURE_OK) };
static const float aioErr[3]   = { GFX_TOK_RGB(NV_C_PRESSURE_CRIT) };
static const float aioWarn[3]  = { GFX_TOK_RGB(NV_C_PRESSURE_WARN) };

static unsigned hubFocusTok(void) { return hubVidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS; }
static unsigned hubChipTok(void) { return hubVidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP; }
static unsigned hubKeyTok(void) { return hubVidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY; }
static unsigned hubSegOnTok(void) { return hubVidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON; }
static unsigned hubCardTok(void) { return hubVidro() ? NV_C_CARD_SOFT : NV_C_SOLID_INFO; }

static void hubFormatMs(int ms, char *out, size_t n) {
  if (ms >= 1000) {
    int s = ms / 1000;
    int d = (ms % 1000) / 100;
    snprintf(out, n, "%d,%d s", s, d);
  } else {
    snprintf(out, n, "%d ms", ms);
  }
}
static void hubHostCurto(const char *src, char *dst, size_t n) {
  if (!src || !src[0]) { snprintf(dst, n, "%s", "AIOStreams"); return; }
  const char *p = src;
  if (!strncmp(p, "https://", 8)) p += 8;
  else if (!strncmp(p, "http://", 7)) p += 7;
  size_t i = 0;
  while (p[i] && p[i] != '/' && i < n - 1) { dst[i] = p[i]; i++; }
  dst[i] = 0;
  if (!dst[0]) snprintf(dst, n, "%s", "AIOStreams");
}
static float hubTxtDraw(TxtEstilo e, const char *s, float x, float y, float w, unsigned tok, float a, int direita, int raw) {
  float scale = hubTxtK();
  float alpha = hubA(tok) * anim_clamp(a, 0.0f, 1.0f);
  if (alpha <= 0.002f || !s || !s[0]) return 0.0f;
  int r = (int)((tok >> 24) & 0xFFu), g = (int)((tok >> 16) & 0xFFu), b = (int)((tok >> 8) & 0xFFu);
  TXT_INI();
  TxtLinha l = raw ? txt_linha_corta_bruta(e, s, r, g, b, 255, w / scale)
                   : txt_linha_corta(e, s, r, g, b, 255, w / scale);
  float lw = l.w * scale;
  txt_desenhar_alpha(l, (direita ? x - lw : x) / scale, y / scale, alpha);
  TXT_FIM();
  return lw;
}
static float hubTxt(TxtEstilo e, const char *s, float x, float y, float w, unsigned tok, float a, int direita) {
  return hubTxtDraw(e, s, x, y, w, tok, a, direita, 0);
}
static float hubTxtBruta(TxtEstilo e, const char *s, float x, float y, float w, unsigned tok, float a, int direita) {
  return hubTxtDraw(e, s, x, y, w, tok, a, direita, 1);
}
// Linha branca com a cor no desenho: para tinta que anda com o foco.
static float hubTxtVivo(TxtEstilo e, const char *s, float x, float y, float w, unsigned tok, float a) {
  float scale = hubTxtK(), alpha = hubA(tok) * anim_clamp(a, 0.0f, 1.0f);
  if (alpha <= 0.002f || !s || !s[0]) return 0.0f;
  TXT_INI();
  TxtLinha l = txt_linha_corta_bruta(e, s, 255, 255, 255, 255, w / scale);
  txt_desenhar_tom(l, x / scale, y / scale, GFX_TOK_RGB(tok), alpha);
  TXT_FIM();
  return l.w * scale;
}
static float largura(TxtEstilo e, const char *s) {
  if (!s || !s[0]) return 0.0f;
  float scale = hubTxtK();
  TXT_INI();
  TxtLinha l = txt_linha_corta_bruta(e, s, 255, 255, 255, 255, 4000);
  TXT_FIM();
  return (float)l.w * scale;
}
static void hubTxtCenter(TxtEstilo e, const char *s, float cx, float y, float maxW, unsigned tok, float a) {
  float w = fminf(largura(e, s), maxW);
  hubTxtBruta(e, s, cx - w * 0.5f, y, maxW, tok, a, 0);
}
static void hubBlocoCenter(TxtEstilo e, const char *s, float cx, float y, float maxW, float leading, int maxLines, unsigned tok, float a) {
  if (!s || !s[0] || maxLines <= 0) return;
  char line[256] = "", word[256] = "";
  const char *p = s;
  int ln = 0;
  while (*p && ln < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    size_t wi = 0;
    while (p[wi] && p[wi] != ' ' && wi < sizeof word - 1) wi++;
    memcpy(word, p, wi); word[wi] = 0;
    p += wi;
    char cand[520];
    if (line[0]) snprintf(cand, sizeof cand, "%s %s", line, word);
    else snprintf(cand, sizeof cand, "%s", word);
    if (line[0] && largura(e, cand) > maxW && ln + 1 < maxLines) {
      hubTxtCenter(e, line, cx, y + ln * leading, maxW, tok, a);
      ln++;
      snprintf(line, sizeof line, "%s", word);
    } else {
      size_t clen = strlen(cand);
      if (clen >= sizeof line) clen = sizeof line - 1;
      memcpy(line, cand, clen);
      line[clen] = 0;
    }
  }
  if (line[0] && ln < maxLines) hubTxtCenter(e, line, cx, y + ln * leading, maxW, tok, a);
}
static float blocoEstilo(TxtEstilo estilo, const char *s, float x, float y, float w, float leading, int linhas) {
  float scale = hubTxtK();
  TXT_INI();
  float h = txt_bloco_corta(estilo, s, GFX_TOK_BYTES(NV_C_GLASS_FG), x / scale, y / scale, w / scale, leading, 1, linhas) * scale;
  TXT_FIM();
  return h;
}
static void hubAvatarInicial(const char *src, char *dst, size_t n) {
  if (!dst || n == 0) return;
  if (!src || !src[0]) { snprintf(dst, n, "M"); return; }
  const unsigned char *u = (const unsigned char *)src;
  while (*u == ' ' || *u == '\t') u++;
  if (!*u) { snprintf(dst, n, "M"); return; }
  if (*u < 0x80u) {
    dst[0] = (char)(isalpha(*u) ? toupper(*u) : *u);
    if (n > 1) dst[1] = 0;
    return;
  }
  size_t len = 1;
  if ((*u & 0xE0u) == 0xC0u) len = 2;
  else if ((*u & 0xF0u) == 0xE0u) len = 3;
  else if ((*u & 0xF8u) == 0xF0u) len = 4;
  for (size_t i = 1; i < len; i++) {
    if ((u[i] & 0xC0u) != 0x80u) { len = 1; break; }
  }
  if (len >= n) len = n - 1;
  memcpy(dst, u, len);
  dst[len] = 0;
}
static void hubClockAvatarGet(char *hhmm, size_t hn, char *init, size_t in) {
  time_t now = time(NULL); struct tm clk; localtime_r(&now, &clk);
  strftime(hhmm, hn, "%H:%M", &clk);
  const ContaPerfil *prof = perfis_item_ativo();
  hubAvatarInicial(prof && prof->nome[0] ? prof->nome : NULL, init, in);
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.clockText && hubShotCfg.clockText[0]) snprintf(hhmm, hn, "%s", hubShotCfg.clockText);
  if (hubShotId && hubShotCfg.avatarInitial && hubShotCfg.avatarInitial[0]) hubAvatarInicial(hubShotCfg.avatarInitial, init, in);
#endif
}
static void bloco(const char *s, float x, float y, float w, int linhas) {
  float alpha = gfx_opacidade_grupo;
  gfx_opacidade_grupo = alpha * .72f;
  blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), s, x, y, w, 28, linhas);
  gfx_opacidade_grupo = alpha;
}
static void pointer(int i, int b) {
  if (pagina == PAINEL && b && !lateral) dashboardFoco = foco;
  lateral = b; foco = i;
}
static void click(int i, int b) {
  GfxMini m;
  const unsigned antes = hubCena();
  const int troca = hubCopiar(&m);
  pointer(i, b);
  acao();
  if (troca) hubTrocaAssumir(&m, antes);
}
static void voltarClick(int a, int b) {
  (void)a; (void)b;
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE;
  aioui_evento(&e);
}
static float entradaDe(int coluna, int fila) {
  if (hubReduzido()) return anim_clamp(corpo, 0.0f, 1.0f);
  int f = fila < 0 ? 0 : (fila > 8 ? 8 : fila);
  (void)coluna;
  float t = anim_clamp((entradaTempo - f * 0.024f) / HUB_MV02_IN_S, 0.0f, 1.0f);
  return hubExpoOut(t);
}
static float itemInicio(int coluna, int fila, float *y) {
  float alpha = gfx_opacidade_grupo, entry = entradaDe(coluna, fila);
  gfx_opacidade_grupo = alpha * entry;
  if (!hubReduzido()) *y += (1.0f - entry) * 16.0f;
  return alpha;
}
static void hubFocusSurface(GfxRect r, float raioPx, float f, float alpha, int ringOk) {
  // Quem perde o foco apaga antes de o novo acender: nunca duas linhas meio acesas.
  f = anim_clamp((f - 0.5f) / 0.4f, 0.0f, 1.0f);
  f = f * f * (3.0f - 2.0f * f);
  if (f <= 0.002f) return;
  // Com pergunta aberta ou foco no trilho, a linha so guarda o caminho.
  if (!ringOk) hubCor(r, raioPx, hubSegOnTok(), f * alpha);
  else if (ajustes_player_foco) gfx_foco_pintar(r, hubRaio(r.h, raioPx), f, alpha);
  else {
    hubCor(r, raioPx, hubFocusTok(), f * alpha);
    hubAnel(r, raioPx, 2.0f, NV_C_TEXT_PRIMARY, 0.95f * f * alpha);
  }
}
static void hubCardSurface(GfxRect r, float raioPx, float alpha) {
  hubCor(r, raioPx, hubCardTok(), alpha);
}
static float hubSelo(float x, float y, const char *s, unsigned dotTok, int hasDot, unsigned txtTok, unsigned bgTok, float alpha, int direita, int raw) {
  float h = 30.0f;
  TxtEstilo est = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
  float tw = largura(est, s);
  float w = tw + (hasDot ? 42.0f : 28.0f);
  if (direita) x -= w;
  hubCor((GfxRect){x, y, w, h}, NV_R_PILL, bgTok, alpha);
  if (hasDot) hubCor((GfxRect){x + 12.0f, y + h * 0.5f - 4.0f, 8.0f, 8.0f}, NV_R_PILL, dotTok, alpha);
  hubTxtDraw(est, s, x + (hasDot ? 27.0f : 14.0f), y + 5.0f, tw + 4.0f, txtTok, alpha, 0, raw);
  return w;
}
static void monograma(const char *nome, float x, float y, float d) {
  char m[3] = {0}; int n = 0, novo = 1;
  for (const unsigned char *p = (const unsigned char *)nome; *p && n < 2; p++) {
    if (isalnum(*p)) { if (novo || isupper(*p)) m[n++] = (char)toupper(*p); novo = 0; } else novo = 1;
  }
  if (n < 2) {
    int seen = 0;
    for (const unsigned char *p = (const unsigned char *)nome; *p && n < 2; p++) {
      if (isalnum(*p) && seen++) m[n++] = (char)toupper(*p);
    }
  }
  hubCor((GfxRect){x, y, d, d}, NV_R_COMPACT, hubKeyTok(), 1.0f);
  TxtEstilo est = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
  hubTxtBruta(est, m, x + (d - largura(est, m)) * 0.5f, y + (d - 20.0f) * 0.5f, d, NV_C_GLASS_FG, 1.0f, 0);
}
/* Icone de linha, sem quadro por tras: o quadro e da marca de add-on. O texto vem em HUB_LINHA_TX. */
#define HUB_LINHA_TX 62.0f
static void disco(const char *icone, float x, float y, float d) {
  gfx_icone((GfxRect){x + 4.0f, y + (d - 24.0f) * 0.5f, 24.0f, 24.0f}, icone, GFX_TOK_RGB(NV_C_GLASS_FG), .9f);
}
static float hubPillButton(int id, const char *nome, const char *ic, float x, float y, float h, int accent, float focusVal, float alpha, int clickable) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float tw = largura(est, nome);
  float w = tw + (ic ? 76.0f : 52.0f);
  GfxRect r = {x, y, w, h};
  if (accent) {
    // Primario so se distingue quando ninguem tem o foco dele: chapa mais clara.
    hubCor(r, NV_R_PILL, hubSegOnTok(), alpha);
  } else hubCor(r, NV_R_PILL, hubChipTok(), alpha);
  hubFocusSurface(r, NV_R_PILL, focusVal, alpha, !hubPerguntaOpen);
  float ix = x + 22.0f;
  if (ic) {
    gfx_icone((GfxRect){ix, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, ic, 1, 1, 1, alpha);
    ix += 32.0f;
  }
  hubTxtBruta(est, nome, ix, y + (h - 26.0f) * 0.5f, tw + 8.0f, NV_C_TEXT_PRIMARY, alpha, 0);
  if (clickable && id >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, pointer, click, id, 0);
  return w;
}
static float hubTabButton(int id, const char *nome, const char *ic, float x, float y, float h, int selected, float focusVal, float alpha, int clickable) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float tw = largura(est, nome);
  float w = tw + (ic ? 76.0f : 52.0f);
  GfxRect r = {x, y, w, h};
  hubCor(r, NV_R_PILL, selected ? hubSegOnTok() : hubChipTok(), alpha);
  hubFocusSurface(r, NV_R_PILL, focusVal, alpha, !hubPerguntaOpen);
  float ix = x + 22.0f;
  if (ic) {
    gfx_icone((GfxRect){ix, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, ic, GFX_TOK_RGB(NV_C_GLASS_FG), alpha);
    ix += 32.0f;
  }
  hubTxtBruta(est, nome, ix, y + (h - 26.0f) * 0.5f, tw + 8.0f, NV_C_TEXT_PRIMARY, alpha, 0);
  if (clickable && id >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, pointer, click, id, 0);
  return w;
}
// Acao secundaria: chapa discreta em repouso, o foco dos Ajustes por cima.
static float hubGhostButtonMedido(int id, const char *nome, const char *ic, float x, float y, float h, float tw, float focusVal, float alpha, int clickable) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float w = tw + (ic ? 72.0f : 44.0f);
  GfxRect r = {x, y, w, h};
  hubCor(r, NV_R_PILL, hubChipTok(), alpha);
  hubFocusSurface(r, NV_R_PILL, focusVal, alpha, !hubPerguntaOpen);
  float ix = x + 20.0f;
  if (ic) {
    gfx_icone((GfxRect){ix, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, ic, GFX_TOK_RGB(NV_C_GLASS_FG), alpha * (0.82f + 0.18f * focusVal));
    ix += 30.0f;
  }
  hubTxtBruta(est, nome, ix, y + (h - 26.0f) * 0.5f, tw + 8.0f, NV_C_TEXT_PRIMARY, alpha * (0.86f + 0.14f * focusVal), 0);
  if (clickable && id >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, pointer, click, id, 0);
  return w;
}
static float hubGhostButton(int id, const char *nome, const char *ic, float x, float y, float h, float focusVal, float alpha, int clickable) {
  float tw = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), nome);
  return hubGhostButtonMedido(id, nome, ic, x, y, h, tw, focusVal, alpha, clickable);
}
static unsigned hubMeio(unsigned repouso, unsigned foco, float f) {
  unsigned r = 0;
  for (int k = 0; k < 32; k += 8)
    r |= (unsigned)lroundf(anim_mistura((float)((repouso >> k) & 255u), (float)((foco >> k) & 255u), f)) << k;
  return r;
}
// Rotulo de botao de Pergunta nos dois pesos: um cede ao outro no lugar, centrados.
static void hubRotuloVivo(GfxRect r, const char *nome, float maxW, unsigned repouso, float alphaRep, unsigned foco,
                          float f, float alpha) {
  const int tam[] = {NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_SIZE}, peso[] = {NV_TXT_BODY_L_WEIGHT, NV_TXT_LABEL_WEIGHT};
  unsigned tok = hubMeio(repouso, foco, f);
  for (int i = 0; i < 2; i++) {
    float a = i ? f : 1.0f - f;
    if (a <= 0.004f) continue;
    TxtEstilo est = hubPapel(tam[i], peso[i]);
    float tw = fminf(largura(est, nome), maxW);
    hubTxtVivo(est, nome, r.x + (r.w - tw) * 0.5f, r.y + (r.h - 26.0f) * 0.5f, maxW, tok,
               a * alpha * anim_mistura(alphaRep, 1.0f, f));
  }
}
/* A chapa do botao de Pergunta, conforme "Estilo do foco"; devolve a tinta do rotulo em foco. */
static unsigned hubModalChapa(GfxRect r, float f, float alpha) {
  const int discreto = ajustes_player_foco == 2;
  hubCor(r, NV_R_PILL, hubChipTok(), alpha * (discreto ? 1.0f : 1.0f - f));
  hubCor(r, NV_R_PILL, NV_C_GLASS_FG, f * alpha * (discreto ? 0.17f : 1.0f));
  return discreto ? NV_C_TEXT_PRIMARY : NV_C_GLASS_BG;
}
static void hubModalButton(int id, GfxRect r, const char *nome, int focused, float alpha) {
  static char dono;
  if (alpha <= 0.002f) return;
  const float f = foco_vivo(&dono, id, focused);
  hubRotuloVivo(r, nome, r.w - 32.0f, NV_C_TEXT_PRIMARY, 0.84f, hubModalChapa(r, f, alpha), f, alpha);
}
static void qrDesenhar(const char *url, float x, float y, float size) {
  float scale = size / celb_qr_lado();
  gfx_transformar(0, 0, scale, x, y);
  celb_qr_desenhar(url, 0, 0, 1);
  gfx_sem_transformar();
  if (deslocamento) gfx_transformar(0, 0, 1, 0, deslocamento);
}
static void hubQrCard(const char *url, float x, float y, float boxSize) {
#ifdef NV_SHOT_HOOKS
  if ((!url || !url[0]) && hubShotId) url = "https://aiostreams.elfhosted.com/stremio/demo/manifest.json";
#endif
  hubCor((GfxRect){x, y, boxSize, boxSize}, NV_R_COMPACT, NV_C_QR_PAPER, 1.0f);
  float inner = boxSize - 24.0f;
  qrDesenhar(url, x + 12.0f, y + 12.0f, inner);
}

#ifdef NV_SHOT_HOOKS
static const int hubShotInstOrder[7] = {2, 3, 1, 4, 5, 6, 0};
static const char *const hubShotInstNames[7] = {"ElfHosted", "Viren070", "Midnight", "Stremio Fan", "Kuu’s", "ATBP Hosting", "Omni’s"};
static const char *const hubShotInstUrls[7] = {"https://aiostreams.elfhosted.com", "https://aiostreams.viren070.me", "https://aio.midnightignite.me", "https://aiostreams.stremio.fan", "https://aiostreams.stremio.ru", "https://aio.atbphosting.com", "https://aiostreams.12312023.xyz"};
#endif
static void hubFormatInvalidLinkDisplay(const char *raw, char *dst, size_t n) {
  if (!dst || !n) return;
  dst[0] = 0;
  if (!raw || !raw[0]) return;
  char tmp[512];
  snprintf(tmp, sizeof tmp, "%.511s", raw);
  char *q = strchr(tmp, '?');
  if (q) *q = 0;
  char *h = strchr(tmp, '#');
  if (h) *h = 0;
  char *schemeEnd = strstr(tmp, "://");
  if (schemeEnd) {
    char *at = strchr(schemeEnd + 3, '@');
    char *slash = strchr(schemeEnd + 3, '/');
    if (at && (!slash || at < slash)) {
      memmove(schemeEnd + 3, at + 1, strlen(at + 1) + 1);
    }
  }
  char *stremio = strstr(tmp, "/stremio/");
  if (stremio && stremio[9]) {
    size_t prefixLen = (size_t)(stremio - tmp) + 9u;
    snprintf(dst, n, "%.*s...", (int)prefixLen, tmp);
    return;
  }
  snprintf(dst, n, "%.*s", (int)(n - 1u), tmp);
}
static void setupActionCol(int passo, float dx, float colAlpha, int interactive) {
  if (colAlpha <= 0.002f) return;
  float prevA = gfx_opacidade_grupo;
  gfx_opacidade_grupo = prevA * colAlpha;
  float rx = HUB_WIZ_X + HUB_INSP_PAD + dx, rw = HUB_WIZ_W - 2.0f * HUB_INSP_PAD;
  const char *rTitle = passo == SEM ? i18n("Como você quer começar?")
    : passo == INSTANCIA ? i18n("Instâncias")
    : passo == SERVICOS ? i18n("Configurar no celular")
    : passo == IMPORTAR ? i18n("Link de instalação")
    : i18n("AIOStreams adicionado");
  hubTxtBruta(HUB_TITULO, rTitle, rx, 148.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);

  if (passo == SEM) {
    const char *ic0[] = {"aj_globe", "aj_server", "aj_download"};
    const char *nm0[] = {i18n("Usar uma instância pública"), i18n("Conectar meu servidor"), i18n("Importar configuração existente")};
    const char *sb0[] = {i18n("Mais rápido: escolha um servidor da comunidade"), i18n("Você hospeda o AIOStreams"), i18n("Cole o link de instalação que você já usa")};
    for (int i = 0; i < 3; i++) {
      float ry = 216.0f + i * 220.0f, alpha = itemInicio(0, i, &ry);
      GfxRect row = {rx - 12.0f, ry, rw + 24.0f, 208.0f};
      hubCor(row, NV_R_CARD, hubCardTok(), 1.0f);
      hubFocusSurface(row, NV_R_CARD, focoPasso(i, interactive), 1.0f, !hubPerguntaOpen);
      gfx_icone((GfxRect){rx + 16.0f, ry + 28.0f, 38.0f, 38.0f}, ic0[i], GFX_TOK_RGB(NV_C_GLASS_FG), 1.0f);
      gfx_icone((GfxRect){rx + rw - 40.0f, ry + 32.0f, 24.0f, 24.0f}, "aj_arrow-right", GFX_TOK_RGB(NV_C_GLASS_FG), 0.6f);
      hubTxtBruta((TxtEstilo)TXT_VOD_26S, nm0[i], rx + 16.0f, ry + 118.0f, rw - 32.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), sb0[i], rx + 16.0f, ry + 156.0f, rw - 32.0f, NV_C_GLASS_MUT, 1.0f, 0);
      if (interactive) ponteiro_alvo(row.x, row.y, row.w, row.h, pointer, click, i, 0);
      gfx_opacidade_grupo = alpha;
    }
    hubTxt(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), i18n("Debrid é opcional. Dá para começar sem e ligar depois."), rx, 912.0f + HUB_PE, rw, NV_C_GLASS_MUT, 1.0f, 0);
    if (interactive && !hubPerguntaOpen) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Escolher", "Gerenciar add-ons"};
      hubDicas(k, l, 2, rx, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else if (passo == INSTANCIA) {
    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("7 conhecidas · 4 por página"), rx, 194.0f, rw, NV_C_GLASS_MUT, 1.0f, 0);
    int start = maisHosts ? 4 : 0;
    for (int slot = 0; slot < 4 && start + slot < 7; slot++) {
      int idx = start + slot;
#ifdef NV_SHOT_HOOKS
      const char *nm = hubShotId ? hubShotInstNames[idx] : nomes[idx];
      char hostDom[128];
      if (hubShotId) hubHostCurto(hubShotInstUrls[idx], hostDom, sizeof hostDom);
      else hubHostCurto(hosts[idx], hostDom, sizeof hostDom);
      int realIdx = hubShotId ? hubShotInstOrder[idx] : idx;
      int isSel = (idx == hostIdx);
      int isNightly = !isSel && (realIdx == 3);
      int isRestricted = !isSel && (hubShotId ? (idx == 3) : (realIdx == 2));
#else
      const char *nm = nomes[idx];
      char hostDom[128]; hubHostCurto(hosts[idx], hostDom, sizeof hostDom);
      int isSel = (idx == hostIdx);
      int isNightly = !isSel && (idx == 3);
      int isRestricted = !isSel && (idx == 2);
#endif
      float ry = 236.0f + slot * 84.0f, alpha = itemInicio(0, slot, &ry);
      GfxRect row = {rx - 12.0f, ry, rw + 24.0f, 78.0f};
      hubFocusSurface(row, NV_R_CARD, focoPasso(idx, interactive), 1.0f, !hubPerguntaOpen);
      monograma(nm, rx, ry + 15.0f, 48.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), nm, rx + 66.0f, ry + 13.0f, rw - 280.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), hostDom, rx + 66.0f, ry + 43.0f, rw - 280.0f, NV_C_GLASS_MUT, 1.0f, 0);
      if (isSel) gfx_icone((GfxRect){rx + rw - 28.0f, ry + 27.0f, 24.0f, 24.0f}, "aj_check", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 1.0f);
      else if (isNightly || isRestricted)
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n(isNightly ? "Nightly" : "Restrita"), rx + rw - 4.0f, ry + 26.0f, 190.0f, isNightly ? NV_C_GLASS_MUT : NV_C_PRESSURE_WARN, 1.0f, 1);
      if (interactive) ponteiro_alvo(row.x, row.y, row.w, row.h, pointer, click, idx, 0);
      gfx_opacidade_grupo = alpha;
    }
    float dcx = rx + rw * 0.5f - 14.0f;
    hubCor((GfxRect){dcx, 588.0f, 10.0f, 10.0f}, NV_R_PILL, !maisHosts ? NV_C_TEXT_PRIMARY : NV_C_GLASS_SEG_ON, 1.0f);
    hubCor((GfxRect){dcx + 18.0f, 588.0f, 10.0f, 10.0f}, NV_R_PILL, maisHosts ? NV_C_TEXT_PRIMARY : NV_C_GLASS_SEG_ON, 1.0f);
    {
      GfxRect docR = {rx - 12.0f, 616.0f, rw + 24.0f, 76.0f};
      hubFocusSurface(docR, NV_R_CARD, focoPasso(10, interactive), 1.0f, !hubPerguntaOpen);
      disco("aj_book-open", rx + 8.0f, 630.0f, 48.0f);
      hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n(maisHosts ? "Voltar às instâncias principais" : "Também na documentação"), rx + 66.0f, 629.0f, rw - 140.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), "Kuu’s, ATBP Hosting, Omni’s", rx + 66.0f, 659.0f, rw - 140.0f, NV_C_GLASS_MUT, 1.0f, 0);
      gfx_icone((GfxRect){rx + rw - 26.0f, 643.0f, 22.0f, 22.0f}, "aj_chevron-right", 1, 1, 1, 0.65f);
      if (interactive) ponteiro_alvo(docR.x, docR.y, docR.w, docR.h, pointer, click, 10, 0);
    }
    float bx = rx;
    bx += hubGhostButton(7, i18n("Meu servidor"), "aj_server", bx, 868.0f + HUB_PE, 52.0f, focoPasso(7, interactive), 1.0f, interactive) + 12.0f;
    bx += hubGhostButton(8, i18n("Já tenho o link"), "aj_link", bx, 868.0f + HUB_PE, 52.0f, focoPasso(8, interactive), 1.0f, interactive) + 12.0f;
    hubGhostButton(9, i18n("Continuar"), "aj_arrow-right", bx, 868.0f + HUB_PE, 52.0f, focoPasso(9, interactive), 1.0f, interactive);
    if (interactive && !hubPerguntaOpen) {
      const char *k[] = {"OK", "CH+ CH−", "Voltar"}, *l[] = {"Escolher", "Próxima página", "Como começar"};
      hubDicas(k, l, 3, rx, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else if (passo == SERVICOS) {
    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Quatro passos na página oficial do AIOStreams"), rx, 194.0f, rw, NV_C_GLASS_MUT, 1.0f, 0);
    const char *steps4[] = {i18n("Serviços"), i18n("Add-ons"), i18n("Filtros e ordenação"), i18n("Formatador")};
    for (int i = 0; i < 4; i++) {
      float sy = 572.0f + i * 62.0f, alpha = itemInicio(0, i, &sy);
      GfxRect sr = {rx - 12.0f, sy, rw + 24.0f, 56.0f};
      hubFocusSurface(sr, NV_R_CARD, focoPasso(i, interactive), 1.0f, !hubPerguntaOpen);
      hubCor((GfxRect){rx, sy + 12.0f, 32.0f, 32.0f}, NV_R_PILL, hubKeyTok(), 1.0f);
      char ns[16]; snprintf(ns, sizeof ns, "%d", i + 1);
      TxtEstilo ne = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
      hubTxtBruta(ne, ns, rx + 16.0f - largura(ne, ns) * 0.5f, sy + 17.0f, 20.0f, NV_C_TEXT_DIM, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), steps4[i], rx + 48.0f, sy + 14.0f, rw - 80.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      if (interactive) ponteiro_alvo(sr.x, sr.y, sr.w, sr.h, pointer, click, i, 0);
      gfx_opacidade_grupo = alpha;
    }
    hubCor((GfxRect){rx, 236.0f, rw, 312.0f}, NV_R_CARD, hubCardTok(), 1.0f);
    hubQrCard(configure, rx + 28.0f, 264.0f, 256.0f);
    float tx = rx + 312.0f, tw = rw - 336.0f, ty = 336.0f;
    ty += blocoEstilo(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Aponte a câmera e termine no celular."), tx, ty, tw, 30.0f, 3) + 12.0f;
    char dom[160]; hubHostCurto(host[0] ? host : hosts[hostIdx], dom, sizeof dom);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), dom, tx, ty, tw, NV_C_GLASS_MUT, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), "/stremio/configure", tx, ty + 26.0f, tw, NV_C_GLASS_MUT, 1.0f, 0);
    (void)hubPillButton(4, i18n("Já tenho o link"), "aj_link", rx, 866.0f + HUB_PE, 56.0f, 1, focoPasso(4, interactive), 1.0f, interactive);
    if (interactive && !hubPerguntaOpen) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Colar link", "Instância"};
      hubDicas(k, l, 2, rx, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else if (passo == IMPORTAR) {
    GfxRect inRow = {rx - 12.0f, 212.0f, rw + 24.0f, 84.0f};
    hubCardSurface(inRow, NV_R_CARD, 1.0f);
    hubFocusSurface(inRow, NV_R_CARD, focoPasso(2, interactive), 1.0f, !hubPerguntaOpen);
    disco("aj_link", rx + 4.0f, 230.0f, 48.0f);
    hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Link de instalação"), rx + 50.0f, 227.0f, rw - 100.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    if (mensagem[0]) {
      char cfgUrl[256];
      if (importarDraftLink[0]) {
        hubFormatInvalidLinkDisplay(importarDraftLink, cfgUrl, sizeof cfgUrl);
      } else {
        const char *rawH = host[0] ? host : hosts[hostIdx];
        const char *sch = !strncmp(rawH, "http://", 7) ? "http://" : "https://";
        char dom[160]; hubHostCurto(rawH, dom, sizeof dom);
        snprintf(cfgUrl, sizeof cfgUrl, "%s%s/stremio/configure", sch, dom);
      }
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), cfgUrl, rx + 50.0f, 259.0f, rw - 100.0f, NV_C_PRESSURE_CRIT, 1.0f, 0);
      gfx_icone((GfxRect){rx + rw - 32.0f, 242.0f, 24.0f, 24.0f}, "aj_circle-alert", hubR(NV_C_PRESSURE_CRIT), hubG(NV_C_PRESSURE_CRIT), hubB(NV_C_PRESSURE_CRIT), 1.0f);
      gfx_icone((GfxRect){rx, 318.0f, 24.0f, 24.0f}, "aj_circle-alert", hubR(NV_C_PRESSURE_WARN), hubG(NV_C_PRESSURE_WARN), hubB(NV_C_PRESSURE_WARN), 1.0f);
      blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), mensagem, rx + 38.0f, 316.0f, rw - 38.0f, 28.0f, 3);
      /* O endereco lado a lado com o certo: a diferenca esta no fim dele. */
      hubCor((GfxRect){rx, 400.0f, rw, 304.0f}, NV_R_CARD, hubCardTok(), 1.0f);
      hubCor((GfxRect){rx + 28.0f, 552.0f, rw - 56.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
      for (int k = 0; k < 2; k++) {
        float by = 424.0f + k * 152.0f;
        char ini[256];
        snprintf(ini, sizeof ini, "%s", k ? "https://…/stremio/<uuid>/<chave>/manifest.json" : cfgUrl);
        char *f = strrchr(ini, '/'), ult[96];
        snprintf(ult, sizeof ult, "%.95s", f && f[1] ? f + 1 : f ? "" : ini);
        if (f) f[1] = 0; else ini[0] = 0;
        unsigned tk = k ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
        gfx_icone((GfxRect){rx + 28.0f, by, 20.0f, 20.0f}, k ? "aj_check" : "aj_x", hubR(tk), hubG(tk), hubB(tk), 1.0f);
        hubTxt(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT), i18n(k ? "O certo termina assim" : "Você colou"), rx + 58.0f, by - 2.0f, rw - 90.0f, tk, 1.0f, 0);
        hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), ini, rx + 28.0f, by + 34.0f, rw - 56.0f, NV_C_GLASS_MUT, 1.0f, 0);
        hubTxtBruta((TxtEstilo)TXT_VOD_26S, ult, rx + 28.0f, by + 70.0f, rw - 56.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      }
    } else {
      hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Cole o endereço terminado em /manifest.json"), rx + 50.0f, 259.0f, rw - 100.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    if (interactive) ponteiro_alvo(inRow.x, inRow.y, inRow.w, inRow.h, pointer, click, 2, 0);
    if (!mensagem[0]) hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Exemplo: https://.../stremio/<uuid>/<chave>/manifest.json"), rx, 316.0f, rw, NV_C_TEXT_DIM, 1.0f, 0);
    float bw = hubGhostButton(0, i18n("Enviar pelo celular"), "aj_smartphone", rx, 868.0f + HUB_PE, 52.0f, focoPasso(0, interactive), 1.0f, interactive);
    hubGhostButton(1, i18n("Voltar"), "aj_arrow-left", rx + bw + 12.0f, 868.0f + HUB_PE, 52.0f, focoPasso(1, interactive), 1.0f, interactive);
    if (interactive && !hubPerguntaOpen) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Digitar de novo", "Configurar no celular"};
      hubDicas(k, l, 2, rx, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else {
    char msBuf[64];
    if (snap.ms[0] > 0) snprintf(msBuf, sizeof msBuf, "OK · %d ms", snap.ms[0]);
    else snprintf(msBuf, sizeof msBuf, "%s", snap.valida ? "OK" : i18n("Não informado"));
    const char *t3[] = {i18n("Manifesto"), i18n("Configuração"), i18n("Credenciais ocultas")};
    const char *s3[] = {msBuf, i18n(snap.configurada ? "Aberta para editar" : "Somente leitura"), i18n("Nada sensível na tela")};
    for (int i = 0; i < 3; i++) {
      float ry = 372.0f + i * 74.0f;
      gfx_icone((GfxRect){rx, ry + 16.0f, 26.0f, 26.0f}, "aj_circle-check", hubR(NV_C_PRESSURE_OK), hubG(NV_C_PRESSURE_OK), hubB(NV_C_PRESSURE_OK), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), t3[i], rx + 46.0f, ry + 6.0f, rw - 100.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), s3[i], rx + 46.0f, ry + 36.0f, rw - 100.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    int counts[] = {snap.catalogos, snap.addons - nLegendas() + snap.servicos, nLegendas()};
    const char *clab[] = {i18n("Catálogos"), i18n("Fontes e serviços"), i18n("Legendas")};
    for (int i = 0; i < 3; i++) {
      float cw = (rw - 24.0f) / 3.0f, cx = rx + i * (cw + 12.0f);
      GfxRect card = {cx, 212.0f, cw, 128.0f};
      hubCor(card, NV_R_CARD, hubCardTok(), 1.0f);
      char cnt[16]; snprintf(cnt, sizeof cnt, "%d", counts[i] < 0 ? 0 : counts[i]);
      hubTxtBruta(hubPapel(NV_TXT_STAT_SIZE, NV_TXT_STAT_WEIGHT), cnt, cx + 24.0f, 230.0f, cw - 40.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), clab[i], cx + 24.0f, 292.0f, cw - 40.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    float bw = hubPillButton(0, i18n("Abrir painel"), "aj_layout-dashboard", rx, 866.0f + HUB_PE, 56.0f, 1, focoPasso(0, interactive), 1.0f, interactive);
    hubGhostButton(1, i18n("Escolher catálogos"), "aj_library", rx + bw + 12.0f, 866.0f + HUB_PE, 56.0f, focoPasso(1, interactive), 1.0f, interactive);
    if (interactive && !hubPerguntaOpen) {
      const char *k[] = {"OK"}, *l[] = {"Abrir painel"};
      hubDicas(k, l, 1, rx, 952.0f + HUB_PE, 0, 1.0f);
    }
  }
  gfx_opacidade_grupo = prevA;
}

static int setupEtapa(int p) { return p == PRONTO ? 2 : (p == IMPORTAR || p == SERVICOS) ? 1 : 0; }
static int setupEstado(int p, int i) { return p == PRONTO || i < setupEtapa(p) ? 2 : i == setupEtapa(p); }   // 0 falta, 1 agora, 2 feito
static const char *setupHero(int p) {
  return p == SEM ? "De onde vêm as suas fontes?"
    : p == INSTANCIA ? "Escolha uma instância pública."
    : p == SERVICOS ? "Configure no celular. Termine aqui."
    : p == IMPORTAR ? (mensagem[0] ? "Quase lá. Falta o link certo." : "Cole seu link de instalação.")
    : "Pronto. Suas fontes já aparecem nos títulos.";
}
static const char *setupApoio(int p) {
  if (p == SEM) return "O AIOStreams junta tudo em um só add-on.";
  if (p == INSTANCIA) return "É o servidor onde o seu AIOStreams vai morar.";
  if (p == SERVICOS) return "Quando terminar, traga o link de instalação para cá.";
  if (p == PRONTO) return "Aperte Assistir em qualquer filme ou série.";
  if (p == IMPORTAR && !mensagem[0] && faltaLinkCompanion()) return "Sessão iniciada nesta TV";
  if (p == IMPORTAR && mensagem[0] && (!importarDraftLink[0] || strstr(importarDraftLink, "/configure"))) return "Este abre a página de configuração, não o add-on.";
  return NULL;
}
static void setupTitulo(int p, float alpha) {
  float prevA = gfx_opacidade_grupo;
  gfx_opacidade_grupo = prevA * alpha;
  float h = blocoEstilo(hubPapel(NV_TXT_HERO_SIZE, NV_TXT_HERO_WEIGHT), i18n(setupHero(p)), HUB_RAIL_X, 142.0f, 960.0f, 62.0f, 3);
  if (setupApoio(p)) hubTxt(hubPapel(NV_TXT_NUM_SIZE, NV_TXT_BODY_WEIGHT), i18n(setupApoio(p)), HUB_RAIL_X, 142.0f + h + 10.0f, 960.0f, NV_C_GLASS_MUT, 1.0f, 0);
  gfx_opacidade_grupo = prevA;
}
/* Os tres passos: uma barra cada, cheia no que passou e pela metade no de agora. */
static void setupMarca(int p, int i, float alpha) {
  const char *steps[] = {i18n("Escolha sua instância"), i18n("Conecte e configure"), i18n("Valide nesta TV")};
  int estado = setupEstado(p, i);
  float x = HUB_RAIL_X + i * (324.0f + HUB_SOBRA / 3.0f), w = 312.0f + HUB_SOBRA / 3.0f, prevA = gfx_opacidade_grupo;
  gfx_opacidade_grupo = prevA * alpha;
  hubCor((GfxRect){x, 938.0f, w, 5.0f}, NV_R_PILL, NV_C_TEXT_PRIMARY, 0.16f);
  if (estado) hubCor((GfxRect){x, 938.0f, estado == 2 ? w : w * 0.5f, 5.0f}, NV_R_PILL, NV_C_TEXT_PRIMARY, 1.0f);
  if (estado == 2) gfx_icone((GfxRect){x, 961.0f, 20.0f, 20.0f}, "aj_check", hubR(NV_C_PRESSURE_OK), hubG(NV_C_PRESSURE_OK), hubB(NV_C_PRESSURE_OK), 1.0f);
  hubTxtBruta((estado == 1 ? (TxtEstilo)TXT_VOD_21S : hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT)), steps[i], x + (estado == 2 ? 28.0f : 0.0f), 957.0f,
              w - (estado == 2 ? 40.0f : 12.0f), estado ? NV_C_TEXT_PRIMARY : NV_C_TEXT_DIM, 1.0f, 0);
  gfx_opacidade_grupo = prevA;
}
/* A cena que se completa: as fontes entram no AIOStreams e saem nesta TV. Cada passo muda so o
 * que e dele, e a cena velha cede a nova no lugar. */
static void setupCena(void) {
  static HubPeca atual, velha;
  static Uint32 passo, legenda, visto;
  GfxRect r = {HUB_RAIL_X + 16.0f + HUB_SOBRA * 0.5f, 372.0f + HUB_PE * 0.5f, HP_AS_W, HP_AS_H};
  Uint32 t = SDL_GetTicks();
  HubPeca *p = hubPeca(HP_ASSISTENTE);
  p->foco = pagina == SEM ? 0 : pagina == INSTANCIA ? 1 : pagina == SERVICOS ? 2 : pagina == IMPORTAR ? 3 : 4;
  p->est = pagina == IMPORTAR && mensagem[0];
  if (pagina == SEM) snprintf(p->t1, sizeof p->t1, "%s", i18n(foco == 1 ? "No seu próprio servidor" : foco == 2 ? "Com o link que você já tem" : "Num servidor da comunidade"));
  else if (p->est) snprintf(p->t1, sizeof p->t1, "%s", i18n("Falta o endereço do manifesto"));
  else {
    int h = pagina == INSTANCIA && foco >= 0 && foco < 7 ? foco : hostIdx;
    const char *u = pagina == INSTANCIA || !host[0] ? hosts[h] : host;
#ifdef NV_SHOT_HOOKS
    if (hubShotId && (pagina == INSTANCIA || !host[0])) u = hubShotInstUrls[h];
#endif
    hubHostCurto(u, p->t1, sizeof p->t1);
  }
  if (!visto || t - visto > 500u) memset(&atual, 0, sizeof atual);   // tela aberta agora
  visto = t;
  if (atual.foco != p->foco || atual.est != p->est || !atual.tipo) { velha = atual; passo = legenda = t; }
  else if (strcmp(atual.t1, p->t1)) legenda = t;
  atual = *p;
  float dt = (float)(t - passo) / 1000.0f, dl = (float)(t - legenda) / 1000.0f;
#ifdef NV_SHOT_HOOKS
  if (hubShotId) {   /* parada; HUB_CENA_T=segundos fotografa o meio da troca */
    const char *e = getenv("HUB_CENA_T");
    dt = dl = e ? (float)atof(e) : 99.0f;
    if (e && !strcmp(e, "0")) dt = dl = 0.0f;
    velha = atual; velha.foco = atual.foco ? atual.foco - 1 : 0; velha.est = 0;
    if (!atual.foco) velha.tipo = HP_NADA;
  }
#endif
  HUB_CENA_INI(r); hubpeca_assistente(&velha, &atual, r, dt, dl, dl, hubReduzido(), 1.0f); HUB_CENA_FIM();
}

// Onboarding Wizard (HW-01..HW-05): cena solta a esquerda, painel de 768 em x1104.
static void setup(void) {
  /* So o que muda de um passo ao outro se funde; o resto fica parado. */
  int red = hubReduzido(), antes = hubWizAnim.ativo && hubWizAnim.passoAnterior < PAINEL ? hubWizAnim.passoAnterior : pagina;
  float entra = antes == pagina ? 1.0f : hubWizardEntraAlfa(&hubWizAnim, red);
  int muda = strcmp(setupHero(antes), setupHero(pagina)) != 0;
  float sai = hubWizardSaiAlfa(&hubWizAnim, red);
  setupCena();
  if (muda && sai > 0.0f) setupTitulo(antes, sai);
  setupTitulo(pagina, muda ? entra : 1.0f);
  for (int i = 0; i < 3; i++) {
    int igual = setupEstado(antes, i) == setupEstado(pagina, i);
    if (!igual && sai > 0.0f) setupMarca(antes, i, sai);
    setupMarca(pagina, i, igual ? 1.0f : entra);
  }
  hubIlha((GfxRect){HUB_WIZ_X, HUB_ISLAND_Y, HUB_WIZ_W, HUB_ISLAND_H});

  /* MV-10: so o painel desliza, recortado nele. */
  GfxRecorteAnt clip = gfx_recorte_dentro(HUB_WIZ_X, HUB_ISLAND_Y, HUB_WIZ_W, HUB_ISLAND_H);
  if (hubWizAnim.ativo) {
    float saiDx = hubWizardSaiDx(&hubWizAnim, red);
    if (sai > 0.002f && hubWizAnim.passoAnterior != pagina && hubWizAnim.passoAnterior < PAINEL) {
      setupActionCol(hubWizAnim.passoAnterior, saiDx, sai, 0);
    }
    setupActionCol(pagina, hubWizardEntraDx(&hubWizAnim, red), hubWizardEntraAlfa(&hubWizAnim, red), 1);
  } else {
    setupActionCol(pagina, 0.0f, 1.0f, 1);
  }
  gfx_recorte_voltar(clip);
}

static const char *valorRegra(const char *value) {
  // Translate complete values only: splitting regexes/keywords on commas changes their meaning.
  if(!strcmp(value,"true")) return i18n("Sim");
  if(!strcmp(value,"false")) return i18n("Não");
  if(!strcmp(value,"Portuguese")) return i18n("Português");
  if(!strcmp(value,"English")) return i18n("Inglês");
  if(!strcmp(value,"cached")) return i18n("Em cache");
  if(!strcmp(value,"uncached")) return i18n("Fora do cache");
  if(!strcmp(value,"resolution")) return i18n("Resolução");
  if(!strcmp(value,"size")) return i18n("Tamanho");
  if(!strcmp(value,"language")) return i18n("Idiomas");
  return value;
}
static const char *regraNome(const AioRegra *r) {
  static char name[192]; const char *s=r->nome, *mode="";
  const char *prefix[]={"required","included","excluded","preferred"};
  const char *labels[]={"Obrigatório","Incluído","Excluído","Preferido"};
  for(int i=0;i<4;i++) if(!strncmp(s,prefix[i],strlen(prefix[i]))) { mode=i18n(labels[i]); s+=strlen(prefix[i]); break; }
  const char *label=strstr(s,"resultLimits")?i18n("Resultados"):strstr(s,"Encodes")?i18n("Codec · HDR"):strstr(s,"AudioChannels")?i18n("Áudio"):strstr(s,"ReleaseGroups")?i18n("Grupo"):strstr(s,"Resolutions")?i18n("Resolução e qualidade"):strstr(s,"Languages")||strstr(s,"Subtitles")?i18n("Idiomas"):strstr(s,"Qualities")||strstr(s,"Tags")?i18n("Qualidade"):strstr(s,"StreamTypes")?i18n("Cache e tipos de fonte"):strstr(s,"Seeder")||strstr(s,"seeder")?i18n("Semeadores"):strstr(s,"size")?i18n("Tamanho"):strstr(s,"bitrate")?i18n("Bitrate"):strstr(s,"sortCriteria.")?i18n("Ordenação"):strstr(s,"proxy.")?i18n("Proxy"):strstr(s,"template.")?i18n("Modelo"):strstr(s,"formatter.")?i18n("Formatador"):r->grupo==4?i18n("Regex e palavras-chave"):r->grupo==2?i18n("Idiomas"):r->grupo==8?i18n("Serviços e preferências"):i18n("Cache e tipos de fonte");
  const char *media=strstr(s,"movies")?i18n("Filmes"):strstr(s,"series")?i18n("Séries"):strstr(s,"anime")?"Anime":"";
  const char *scope=strstr(s,".cached")?i18n("Em cache"):strstr(s,".uncached")?i18n("Fora do cache"):strstr(s,".version")?i18n("Versão"):strstr(s,".enabled")?i18n("Ativado"):strstr(s,".custom")?i18n("Modelo próprio"):strstr(s,".proxiedServices")?i18n("Serviços"):strstr(s,".proxiedAddons")?i18n("Addons"):"";
  snprintf(name,sizeof name,"%s%s%s%s%s%s%s",label,mode[0]?" · ":"",mode,media[0]?" · ":"",media,scope[0]?" · ":"",scope);
  return name;
}
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static const char *decisao(const AioResultado *r) {
  return r->decisao==1?i18n("Destino externo: fora do player da TV."):r->decisao==2?i18n("Oculto pelos filtros locais"):r->decisao==3?i18n("Fora do cache: escolha manual."):r->decisao==4?i18n("Mantido na lista da TV"):i18n("Resultado recebido. Compatibilidade ainda não verificada.");
}
// Mock-style why: playback clause, video facts, then the decision tail. Every
// clause comes from data the snapshot really carries; no rank means no claim.
static const char *motivo(const AioResultado *r) {
  static char b[512];
  if(r->decisao==1) return i18n("Destino externo: o Nuvio entrega ao celular; nada é reproduzido na TV.");
  if(r->decisao==2) return i18n("Os filtros locais do Nuvio ocultam esta fonte da lista automática.");
  const char *modo=r->cache==1?i18n("Reprodução em cache no debrid."):r->cache==0?i18n("Reprodução sem cache no debrid."):i18n("HTTP direto, cache não se aplica.");
  char video[128];
  if(r->altura>0&&strstr(r->nome,"MP4")) snprintf(video,sizeof video,i18n("%dp conhecido; MP4 compatível com o player desta TV."),r->altura);
  else if(r->altura>0) snprintf(video,sizeof video,i18n("%dp conhecido."),r->altura);
  else snprintf(video,sizeof video,"%s",i18n("Resolução desconhecida"));
  const char *fim=r->decisao==3?i18n("Fora da escolha automática; fica para escolha manual."):r->decisao==4?i18n("Mantida na lista com a posição calculada pelo Nuvio."):i18n("Sem lista de reprodução carregada, a posição não é calculada.");
  snprintf(b,sizeof b,i18n("%s %s %s"),modo,video,fim);
  return b;
}
static const char *evidenciaStatusTxt(int st) {
  if (st == 1) return i18n("Sucesso");
  if (st == 2) return i18n("Parcial");
  if (st == 3) return i18n("Falha");
  return i18n("Não informado");
}

static float hubTamanhoGb(const char *s);
static const HubPeca *hubCenaFontes(const char *addon, int temCache, int temFora);
static const HubPeca *hubCenaEvidencia(int sel);
static void tituloDesenhar(void) {
  hubInspY = 152.0f;
  hubIlha((GfxRect){HUB_LIST_X, HUB_ISLAND_Y, HUB_LIST_W, HUB_ISLAND_H});
  hubIlha((GfxRect){HUB_INSP_X, HUB_ISLAND_Y, HUB_INSP_W, HUB_ISLAND_H});

  float lx = HUB_LIST_X + 36.0f, lw = HUB_LIST_W - 72.0f;
  float rx = HUB_INSP_X + HUB_INSP_PAD, rw = HUB_INSP_W - 2.0f * HUB_INSP_PAD;

  const char *headTitle = alvo[0] ? alvo : i18n("Inspecionar título");
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.titleLabel && hubShotCfg.titleLabel[0]) headTitle = hubShotCfg.titleLabel;
#endif
  hubTxtBruta(HUB_TITULO, headTitle, lx, 152.0f, lw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  char subHead[160];
  snprintf(subHead, sizeof subHead, i18n("%d fontes recebidas · %d na TV"),
           snap.estatisticas > 0 ? snap.estatisticas : snap.resultados,
           snap.playable > 0 ? snap.playable : snap.resultados);
  hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), subHead, lx, 198.0f, lw, NV_C_GLASS_MUT, 1.0f, 0);

  float px = lx;
  px += hubTabButton(0, i18n("Consulta de fontes"), "aj_list", px, 238.0f, 44.0f, !evidenciaSelecionada, focoDe(0, 0), 1.0f, 1) + 10.0f;
  px += hubTabButton(nLinhas() - 1, i18n("Estatísticas"), "aj_circle-alert", px, 238.0f, 44.0f, evidenciaSelecionada, focoDe(nLinhas() - 1, 0), 1.0f, 1) + 10.0f;
  hubTabButton(1, i18n("Escolher título"), "aj_search", px, 238.0f, 44.0f, 0, focoDe(1, 0), 1.0f, 1);

  if (evidenciaSelecionada) {
    hubTxt(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("ESTATÍSTICAS E EVIDÊNCIAS")), lx, 304.0f, lw, NV_C_TEXT_DIM, 1.0f, 0);
    const int vis = 6 + (int)(HUB_PE / 86.0f);
    listaPos = janela(2, snap.evidencias, vis, 1);
    int first = (int)listaPos;
    GfxRecorteAnt clip = gfx_recorte_dentro(HUB_LIST_X, 330.0f, HUB_LIST_W, 646.0f + HUB_PE);
    for (int i = first; i < snap.evidencias && i < first + vis + 1; i++) {
      AioEvidencia *e = &snap.evidencia[i];
      float y = 336.0f + (i - listaPos) * 86.0f, alpha = itemInicio(0, i - first, &y);
      GfxRect rr = {HUB_LIST_X + 16.0f, y, HUB_LIST_W - 32.0f, 76.0f};
      hubFocusSurface(rr, NV_R_CARD, focoDe(i + 2, 0), 1.0f, !hubPerguntaOpen);
      char nstr[16]; snprintf(nstr, sizeof nstr, "%d", i + 1);
      hubCor((GfxRect){rr.x + 16.0f, y + 14.0f, 48.0f, 48.0f}, NV_R_COMPACT, hubKeyTok(), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), nstr, rr.x + 34.0f, y + 28.0f, 24.0f, NV_C_TEXT_DIM, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->titulo, rr.x + 80.0f, y + 13.0f, rr.w - 180.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->descricao, rr.x + 80.0f, y + 43.0f, rr.w - 180.0f, NV_C_GLASS_MUT, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), evidenciaStatusTxt(e->status), rr.x + rr.w - 16.0f, y + 26.0f, 140.0f, e->erro ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_OK, 1.0f, 1);
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, pointer, click, i + 2, 0);
      gfx_opacidade_grupo = alpha;
    }
    gfx_recorte_voltar(clip);

    int sel = (foco >= 2 && foco - 2 < snap.evidencias) ? foco - 2 : 0;
    if (snap.evidencias > 0) hubCenaDesenhar(hubCenaEvidencia(sel), 1.0f);
    hubTxt(HUB_TITULO, i18n("Estatísticas"), rx, hubInspY, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    if (snap.evidencias > 0) {
      AioEvidencia *se = &snap.evidencia[sel];
      float ey = hubInspY + 48.0f;
      ey += blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), se->descricao, rx, ey, rw, 28.0f, 2) + 20.0f;
      char mline[128];
      snprintf(mline, sizeof mline, "%.0f ms", se->elapsedMs >= 0 ? se->elapsedMs : (double)snap.ms[3]);
      hubTxt(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), i18n("Provedor"), rx, ey + 2.0f, 166.0f, NV_C_TEXT_MUTED, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), se->provider[0] ? se->provider : "AIOStreams", rx + 172.0f, ey, rw - 190.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxt(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), i18n("Tempo total"), rx, ey + 40.0f, 166.0f, NV_C_TEXT_MUTED, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), mline, rx + 172.0f, ey + 38.0f, rw - 190.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      float py = ey + 84.0f;
      int pStart = (tituloPointOff >= 0 && tituloPointOff < se->points) ? tituloPointOff : 0;
      for (int p = pStart; p < se->points && p < pStart + 6 && py < 880.0f + HUB_PE; p++) {
        AioPoint *pt = &se->point[p];
        char ptxt[320];
        if (pt->unclassified >= 0) {
          snprintf(ptxt, sizeof ptxt, "%s · %.0f ms · %d · %s %d · %s %d · %s %d · %s %d",
                   pt->label, pt->ms >= 0 ? pt->ms : 0.0, pt->count >= 0 ? pt->count : 0,
                   i18n("Em cache"), pt->cached >= 0 ? pt->cached : 0,
                   i18n("Fora de cache"), pt->uncached >= 0 ? pt->uncached : 0,
                   i18n("Removidos"), pt->unclassified,
                   i18n("Erros"), pt->error >= 0 ? pt->error : 0);
        } else {
          snprintf(ptxt, sizeof ptxt, "%s · %.0f ms · %d · %s %d · %s %d · %s %d",
                   pt->label, pt->ms >= 0 ? pt->ms : 0.0, pt->count >= 0 ? pt->count : 0,
                   i18n("Em cache"), pt->cached >= 0 ? pt->cached : 0,
                   i18n("Fora de cache"), pt->uncached >= 0 ? pt->uncached : 0,
                   i18n("Erros"), pt->error >= 0 ? pt->error : 0);
        }
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), ptxt, rx, py, rw,
                    pt->error > 0 ? NV_C_PRESSURE_CRIT : NV_C_GLASS_MUT, 1.0f, 0);
        py += 28.0f;
      }
      if (se->pointsOmitted > 0) {
        snprintf(mline, sizeof mline, i18n("Ocultos · %d"), se->pointsOmitted);
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), mline, rx, py, rw, NV_C_TEXT_DIM, 1.0f, 0);
      } else if (se->points > 6) {
        snprintf(mline, sizeof mline, "%d-%d/%d", pStart + 1,
                 pStart + 6 < se->points ? pStart + 6 : se->points, se->points);
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), mline, rx, py, rw, NV_C_TEXT_DIM, 1.0f, 0);
      }
    }
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "◀ ▶", "Voltar"}, *l[] = {"Detalhes", "Modo", "Diagnóstico"};
      hubDicas(k, l, 3, rx, 952.0f + HUB_PE, 0, 1.0f);
    }
    return;
  }

  hubTxt(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("AIO # · FONTE RECEBIDA")), lx, 304.0f, 420.0f, NV_C_TEXT_DIM, 1.0f, 0);
  hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("posição na TV · decisão"), lx + lw, 302.0f, 280.0f, NV_C_TEXT_DIM, 1.0f, 1);

  const int vis = 7 + (int)(HUB_PE / 82.0f);
  listaPos = janela(2, snap.resultados, vis, 1);
  int first = (int)listaPos;
  GfxRecorteAnt clip = gfx_recorte_dentro(HUB_LIST_X, 330.0f, HUB_LIST_W, 646.0f + HUB_PE);
  for (int i = first; i < snap.resultados && i < first + vis + 1; i++) {
    float y = 336.0f + (i - listaPos) * 82.0f, alpha = itemInicio(0, i - first, &y);
    AioResultado *r = &snap.resultado[i];
    GfxRect rr = {HUB_LIST_X + 16.0f, y, HUB_LIST_W - 32.0f, 74.0f};
    hubFocusSurface(rr, NV_R_CARD, focoDe(i + 2, 0), 1.0f, !hubPerguntaOpen);
    char num[12]; snprintf(num, sizeof num, "%d", i + 1);
    hubCor((GfxRect){rr.x + 16.0f, y + 13.0f, 48.0f, 48.0f}, NV_R_COMPACT, hubKeyTok(), 1.0f);
    TxtEstilo ns = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
    hubTxtBruta(ns, num, rr.x + 40.0f - largura(ns, num) * 0.5f, y + 27.0f, 24.0f, NV_C_TEXT_DIM, 1.0f, 0);

    const char *statTxt = NULL;
    unsigned statTok = NV_C_TEXT_MUTED;
    char statBuf[64];
    if (r->decisao == 2 || r->decisao == 3) {
      statTok = NV_C_PRESSURE_WARN;
      snprintf(statBuf, sizeof statBuf, "%s", r->provedor[0] && strstr(r->provedor, "qual") ? i18n("Oculta · qualidade") : i18n("Oculta · tamanho"));
      statTxt = statBuf;
    } else if (r->decisao == 5 || (r->cache == -2)) {
      statTok = NV_C_PRESSURE_CRIT;
      statTxt = i18n("Falhou");
    } else if (r->rank > 0) {
      snprintf(statBuf, sizeof statBuf, i18n("TV %d · Mostrada"), r->rank);
      statTxt = statBuf;
    } else {
      statTxt = i18n("TV · Mostrada");
    }
    float stw = hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), statTxt, rr.x + rr.w - 18.0f, y + 25.0f, 210.0f, statTok, 1.0f, 1);
    float titleMax = rr.w - 96.0f - stw - 16.0f;
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), r->nome[0] ? r->nome : i18n("Fonte sem nome"), rr.x + 80.0f, y + 13.0f, titleMax, NV_C_TEXT_PRIMARY, 1.0f, 0);
    char sub[192];
    if (r->provedor[0] && r->decisao == 4) snprintf(sub, sizeof sub, "%s · %s", r->cache == 1 ? i18n("em cache") : r->cache == 0 ? i18n("sem cache") : r->tipo, r->provedor);
    else snprintf(sub, sizeof sub, "%s", r->cache == 1 ? i18n("em cache") : r->cache == 0 ? i18n("sem cache") : r->tipo[0] ? r->tipo : i18n("sem resposta"));
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), sub, rr.x + 80.0f, y + 43.0f, titleMax, NV_C_GLASS_MUT, 1.0f, 0);
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, pointer, click, i + 2, 0);
    gfx_opacidade_grupo = alpha;
  }
  gfx_recorte_voltar(clip);

  if (!snap.resultados) {
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), searchNeedsAuth ? i18n("Busca /api/v1/search exige autorização; entre novamente para diagnóstico completo.") : i18n("Escolha um ID de título para consultar as fontes."), lx, 400.0f, lw, NV_C_GLASS_MUT, 1.0f, 0);
  }

  int selected = (foco >= 2 && foco - 2 < snap.resultados) ? foco - 2 : 0;
  if (selected < snap.resultados) {
    AioResultado *r = &snap.resultado[selected];
    const char *inspH = r->decisao == 2 ? i18n("Oculta pelo filtro de tamanho")
      : r->decisao == 3 ? i18n("Oculta pelo filtro de qualidade")
      : r->decisao == 4 ? i18n("Mostrada na TV")
      : i18n("Decisão Nuvio");
    FonteFiltroConfig ff = {0};
    fontefalha_filtro(&ff);
    int maxGb = ff.maxGB > 0 ? (int)ff.maxGB : ajustes_tamanho_max_gb();
    float gb = hubTamanhoGb(r->nome);
    if (maxGb > 0 && gb > 0.0f) {
      HubPeca *p = hubPeca(HP_TAMANHO);
      p->frac = (float)maxGb;
      snprintf(p->t1, sizeof p->t1, i18n("Tamanho máximo · %d GB"), maxGb);
      hubPecaItem(p, r->nome, NULL, gb, 0);
      for (int i = 0; i < snap.resultados && p->n < 4; i++) {
        float v = i == selected ? 0.0f : hubTamanhoGb(snap.resultado[i].nome);
        if (v > 0.0f) hubPecaItem(p, snap.resultado[i].nome, NULL, v, 0);
      }
      hubCenaDesenhar(p, 1.0f);
    } else {
      int em = 0, fora = 0;
      for (int i = 0; i < snap.resultados; i++) { em += snap.resultado[i].cache == 1; fora += snap.resultado[i].cache == 0; }
      hubCenaDesenhar(hubCenaFontes(r->provedor, em, fora), 1.0f);
    }
    hubTxtBruta(HUB_TITULO, inspH, rx, hubInspY, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    float corpoY = hubInspY + 48.0f;
    corpoY += blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), motivo(r), rx, corpoY, rw, 28.0f, 4) + 20.0f;
    char posBuf[48];
    snprintf(posBuf, sizeof posBuf, i18n("%d de %d"), selected + 1, snap.estatisticas > 0 ? snap.estatisticas : snap.resultados);
    char regraBuf[96];
    if (r->decisao == 2 && maxGb > 0) snprintf(regraBuf, sizeof regraBuf, i18n("Tamanho máximo · %d GB"), maxGb);
    else if (r->decisao == 2) snprintf(regraBuf, sizeof regraBuf, "%s", i18n("Filtro de tamanho"));
    else if (r->decisao == 3) snprintf(regraBuf, sizeof regraBuf, "%s", i18n("Filtro de qualidade"));
    else snprintf(regraBuf, sizeof regraBuf, "%s", i18n("Regra local"));
    const char *chaves[] = {i18n("Regra"), i18n("Origem"), i18n("Posição AIO")};
    const char *valores[] = {
      regraBuf,
      i18n(r->decisao == 2 || r->decisao == 3 ? "Filtro local do Nuvio" : "AIOStreams"),
      posBuf
    };
    for (int i = 0; i < 3; i++) {
      float fy = corpoY + i * 38.0f;
      hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), chaves[i], rx, fy + 2.0f, 166.0f, NV_C_TEXT_MUTED, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), valores[i], rx + 172.0f, fy, rw - 172.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }
    if (linkSelecionado >= 0) hubQrCard(celular_url(), rx + rw - 198.0f, corpoY, 198.0f);
    else hubGhostButton(-1, i18n("Ver no celular"), "aj_smartphone", rx, 868.0f + HUB_PE, 52.0f, 0.0f, 1.0f, 0);
  }
  if (!hubPerguntaOpen) {
    const char *k[] = {"OK", "◀ ▶", "Voltar"}, *l[] = {"QR com detalhes", "Modo", "Diagnóstico"};
    hubDicas(k, l, 3, rx, 952.0f + HUB_PE, 0, 1.0f);
  }
}

static int dashboardDetail(int card,int index) {
  for(int i=0;i<snap.detalhes;i++) {
    int g=snap.detalhe[i].grupo;
    if((card==1 && g<=5) || (card==2 && g==6)) if(!index--) return i;
  }
  return -1;
}
static int dashboardTotal(int card) {
  if(card==4) return 4;
  if(card==0) {
    int n=0;
    for(int i=0;i<snap.addons;i++) if(!snap.addon[i].legenda) n++;
    return n+snap.servicos;
  }
  if(card==1 || card==2) {
    int n=card==2?snap.catalogos:0;
    for(int i=0;i<snap.detalhes;i++) {
      int g=snap.detalhe[i].grupo;
      n+=(card==1 && g<=5) || (card==2 && g==6);
    }
    return n;
  }
  if(card==5) return 4 + (editState.hasParentConfig ? 1 : 0);
  return 4+snap.evidencias;
}
static const char *valorRegra(const char *value);
static void dashboardLabel(const char *key,char *out,size_t n) {
  const char *prefix[]={"excluded","required","included","preferred"};
  const char *verb[]={"Excluído","Exigir","Incluir","Preferir"};
  const char *suffix[]={"Resolutions","Qualities","VisualTags","AudioTags","Languages","Subtitles","StreamTypes","Encodes","AudioChannels","ReleaseGroups","RegexPatterns","Keywords","StreamExpressions"};
  const char *label[]={"resolução","qualidade","vídeo","áudio","idiomas","legendas","tipo de fonte","codec","canais de áudio","grupo de lançamento","regex","palavras-chave","expressão"};
  for(int i=0;i<4;i++) for(int j=0;j<13;j++) {
    char field[96]; snprintf(field,sizeof field,"%s%s",prefix[i],suffix[j]);
    if(!strncmp(key,field,strlen(field))) { snprintf(out,n,"%s · %s",i18n(verb[i]),i18n(label[j])); return; }
  }
  if(!strncmp(key,"sortCriteria.",13)) snprintf(out,n,"%s · %s",i18n("Ordenação"),key+13);
  else if(!strncmp(key,"formatter.",10)) snprintf(out,n,"%s · %s",i18n("Formatador"),key+10);
  else if(!strncmp(key,"proxy.",6)) snprintf(out,n,"%s · %s",i18n("Proxy"),key+6);
  else if(!strncmp(key,"template.",9)) snprintf(out,n,"%s · %s",i18n("Modelo"),key+9);
  else if(!strncmp(key,"resultLimits",12)) snprintf(out,n,"%s · %s",i18n("Limites"),key+12);
  else snprintf(out,n,"%s",key);
}
static void dashboardRow(int card,int row,char *title,size_t nt,char *value,size_t nv) {
  title[0]=value[0]=0;
  if(card==4) {
    if(row==0) {
      char dom[128];
      const char *rawHost = host[0] ? host : snap.host;
#ifdef NV_SHOT_HOOKS
      if (hubShotId && hubShotCfg.hostOverride && hubShotCfg.hostOverride[0]) rawHost = hubShotCfg.hostOverride;
#endif
      hubHostCurto(rawHost, dom, sizeof dom);
      snprintf(title,nt,"%s",i18n("Instância"));
      snprintf(value,nv,"%s",rawHost[0] ? dom : i18n("Não informado"));
    } else if(row==1) {
      snprintf(title,nt,"%s",i18n("UUID e senha"));
      snprintf(value,nv,"%.380s",identidade.has_subpath?apiBase:(identidade.config_id[0]||snap.configurada)?i18n("Conectada"):i18n("Somente leitura"));
    } else if(row==2) {
      snprintf(title,nt,"%s",i18n("Sessão"));
      snprintf(value,nv,"%s",authMode==AIO_AUTH_SESSION?i18n("Cookie em RAM"):authMode==AIO_AUTH_BASIC?i18n("Basic em RAM"):snap.configEmbedded?i18n("No manifesto"):snap.configurada?i18n("Conectada"):i18n("Somente leitura"));
    } else {
      snprintf(title,nt,"%s",i18n("Rascunho"));
      if(hubReadOnlyWgt()) snprintf(value,nv,"%s",i18n("Somente leitura (.wgt)"));
      else if(editState.cachedPendingCount>0) snprintf(value,nv,i18n("%d alterações propostas"),editState.cachedPendingCount);
      else snprintf(value,nv,"%s",i18n("Nenhuma alteração pendente"));
    }
  } else if(card==0) {
    int k=0;
    for(int i=0;i<snap.addons;i++) {
      if(snap.addon[i].legenda) continue;
      if(k++==row) {
        int act=i<AIO_MAX && editState.cachedPresetActive[i]>=0 ? editState.cachedPresetActive[i] : snap.addon[i].ativo;
        snprintf(title,nt,"%s",snap.addon[i].nome);
        snprintf(value,nv,"%s",i18n(act?"Ativado":"Desligado"));
        return;
      }
    }
    int si=row-k;
    if(si>=0 && si<snap.servicos) {
      snprintf(title,nt,"%s",snap.servico[si].nome);
      snprintf(value,nv,"%s",i18n(snap.servico[si].ativo?"Ativado":"Desligado"));
    }
  } else if(card==1) {
    int i=dashboardDetail(card,row); if(i<0) return;
    dashboardLabel(snap.detalhe[i].nome,title,nt);
    snprintf(value,nv,"%s",!strcmp(snap.detalhe[i].valor,"true")?i18n("Ativado"):!strcmp(snap.detalhe[i].valor,"false")?i18n("Desligado"):valorRegra(snap.detalhe[i].valor));
  } else if(card==2) {
    if(row<snap.catalogos) {
      snprintf(title,nt,"%s",snap.catalogo[row].nome);
      snprintf(value,nv,"%s",!strcmp(snap.catalogo[row].tipo,"movie")?i18n("Filmes"):!strcmp(snap.catalogo[row].tipo,"series")?i18n("Séries"):!strcmp(snap.catalogo[row].tipo,"anime")?i18n("Anime"):snap.catalogo[row].tipo);
    } else {
      int i=dashboardDetail(card,row-snap.catalogos); if(i<0) return;
      dashboardLabel(snap.detalhe[i].nome,title,nt);
      snprintf(value,nv,"%s",!strcmp(snap.detalhe[i].valor,"true")?i18n("Ativado"):!strcmp(snap.detalhe[i].valor,"false")?i18n("Desligado"):valorRegra(snap.detalhe[i].valor));
    }
  } else if(card==5) {
    if(row==0) { snprintf(title,nt,"%s",i18n("Proxy")); snprintf(value,nv,"%s",snap.proxyEnabled?i18n("Ativado"):i18n("Desligado")); }
    else if(row==1) { snprintf(title,nt,"%s",i18n("Templates")); snprintf(value,nv,"%d",editState.communityList?editState.communityList->count:snap.statusPresetCount); }
    else if(row==2) { snprintf(title,nt,"%s",i18n("Regras avançadas")); snprintf(value,nv,"%d",snap.detalhes); }
    else if(row==3 && editState.hasParentConfig) { snprintf(title,nt,"parentConfig"); snprintf(value,nv,"%s",i18n("Ativa")); }
    else { snprintf(title,nt,"%s",i18n("Variantes")); snprintf(value,nv,"%s",editState.variantSummary[0]?editState.variantSummary:"1"); }
  } else if(row==0) {
    snprintf(title,nt,"%s",i18n("Manifesto"));
    if(snap.http[0]) snprintf(value,nv,"%d ms",snap.ms[0]);
    else snprintf(value,nv,"%s",i18n("Não informado"));
  } else if(row==1) {
    snprintf(title,nt,"%s",i18n("Status da instância"));
    if(snap.http[1]) snprintf(value,nv,"%d ms",snap.ms[1]);
    else snprintf(value,nv,"%s",i18n("Não informado"));
  } else if(row==2) {
    snprintf(title,nt,"%s",i18n("Consulta de fontes"));
    if(snap.http[3]) snprintf(value,nv,"%d ms",snap.ms[3]);
    else snprintf(value,nv,"%s",i18n("Não informado"));
  } else if(row==3) {
    snprintf(title,nt,"%s",i18n("Inspeção do título"));
    if(snap.http[5]) snprintf(value,nv,"%d ms",snap.ms[5]);
    else snprintf(value,nv,"%s",i18n("Não informado"));
  } else {
    AioEvidencia *e=&snap.evidencia[row-4];
    snprintf(title,nt,"%s",e->titulo); snprintf(value,nv,"%s",e->descricao);
  }
}

static int dashboardCompleto(void) { return snap.valida && snap.configurada; }
static int cabecalhoIds(int *ids) {
  int n = 0;
  ids[n++] = 7;
  if (snap.valida) ids[n++] = 6;
  if (dashboardCompleto()) ids[n++] = 9;
  return n;
}
static int dashboardCta(void) { return dashboardCompleto() ? -1 : snap.valida ? 9 : semManifestoCompanion() ? 8 : 10; }
static const char *botaoNome(int id) {
  if (id == 6) return i18n("Inspecionar título");
  if (id == 8) return i18n("Voltar");
  if (id == 9 || (id == 7 && semManifestoCompanion())) return i18n("Conectar pelo celular");
  if (id == 10) return i18n(rateMaxActive(apiBase[0] ? apiBase : host, SDL_GetTicks()) > 0 ? "Voltar ao Gerenciar add-ons" : "Tentar de novo");
  return i18n(!snap.valida ? "Tentar de novo" : "Atualizar");
}
static const char *botaoIcone(int id) {
  if (id == 6) return "aj_search";
  if (id == 8) return "aj_arrow-left";
  if (id == 9 || (id == 7 && semManifestoCompanion())) return "aj_smartphone";
  if (id == 10) return rateMaxActive(apiBase[0] ? apiBase : host, SDL_GetTicks()) > 0 ? "aj_arrow-left" : "aj_rotate-cw";
  return "aj_rotate-cw";
}
static float botaoPrimario(int i, float xd, float y) {
  const char *nome = botaoNome(i), *ic = botaoIcone(i);
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float w = largura(est, nome) + 76.0f;
  hubPillButton(i, nome, ic, xd - w, y, 56.0f, 1, focoDe(i, 0), 1.0f, 1);
  return xd - w;
}
static void dashboardLinhaDesenhar(int c, int row, float x, float y, float w, int inv) {
  char t[192], v[384];
  dashboardRow(c, row, t, sizeof t, v, sizeof v);
  if (!t[0]) return;
  float xl = x + 22.0f, xr = x + w - 22.0f, room = w - 44.0f;
  TxtEstilo lt = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  TxtEstilo lv = hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT);
  unsigned txtTok = inv ? NV_C_OSK_FOCUS_INK : NV_C_TEXT_PRIMARY;
  unsigned mutTok = inv ? NV_C_SOLID_SEG_ON : NV_C_GLASS_MUT;
  if (c == 3) {
    int k = row == 2 ? 3 : row == 3 ? 5 : row;
    int code = snap.http[k], ms = snap.ms[k];
    unsigned dot = !code ? (inv ? NV_C_V3_FG3 : NV_C_TEXT_DIM)
                 : (code >= 400 || ms >= 2000) ? (inv ? NV_C_FOCO_CLARO_VERMELHO : NV_C_PRESSURE_CRIT)
                 : ms >= 500 ? (inv ? NV_C_FOCO_CLARO_AMBAR : NV_C_PRESSURE_WARN)
                 : (inv ? NV_C_FOCO_CLARO_VERDE : NV_C_PRESSURE_OK);
    hubCor((GfxRect){xl, y + 9.0f, 9.0f, 9.0f}, NV_R_PILL, dot, 1.0f);
    char msBuf[32];
    if (code) hubFormatMs(ms, msBuf, sizeof msBuf);
    else snprintf(msBuf, sizeof msBuf, "%s", "—");
    float vw = hubTxtBruta(lv, msBuf, xr, y + 3.0f, 110.0f, mutTok, 1.0f, 1);
    hubTxtBruta(lt, t, xl + 20.0f, y, room - 32.0f - vw, txtTok, 1.0f, 0);
  } else if (c == 0) {
    int ativo = !strcmp(v, i18n("Ativado"));
    unsigned dot = ativo ? (inv ? NV_C_FOCO_CLARO_VERDE : NV_C_PRESSURE_OK) : (inv ? NV_C_V3_FG3 : NV_C_TEXT_DIM);
    hubCor((GfxRect){xl, y + 9.0f, 9.0f, 9.0f}, NV_R_PILL, dot, 1.0f);
    unsigned vTok = inv ? NV_C_SOLID_SEG_ON : (ativo ? NV_C_PRESSURE_OK : NV_C_GLASS_MUT);
    float vw = hubTxtBruta(lv, v, xr, y + 3.0f, room * 0.45f, vTok, 1.0f, 1);
    hubTxtBruta(lt, t, xl + 20.0f, y, room - 32.0f - vw, txtTok, 1.0f, 0);
  } else {
    unsigned vTok = mutTok;
    if (!inv) {
      if (!strcmp(v, i18n("Ativado")) || !strcmp(v, i18n("Conectada"))) vTok = NV_C_PRESSURE_OK;
      else if (strstr(v, "falha")) vTok = NV_C_PRESSURE_CRIT;
      else if (!strcmp(v, i18n("Ativo"))) vTok = NV_C_PRESSURE_WARN;
    }
    float vw = hubTxtBruta(lv, v, xr, y + 3.0f, room * 0.50f, vTok, 1.0f, 1);
    hubTxtBruta(lt, t, xl, y, room - 16.0f - vw, txtTok, 1.0f, 0);
  }
}
// Seis cartoes em tres colunas; a altura que sobra se divide entre as duas fileiras.
#define DASH_X   (HUB_LIST_X + 36.0f)
#define DASH_W   ((HUB_WIDE_W - 104.0f) / 3.0f)       /* 536 a 100% */
#define DASH_H   (300.0f + HUB_PE * 0.5f)
#define DASH_VIS (4 + (int)(HUB_PE * 0.5f / 46.0f))
static void dashboardCartao(int c, GfxRect r, int compacto) {
  float f = focoDe(c, 0), y = r.y, alpha = itemInicio(c % 3, c / 3, &y);
  r.y = y;
  float rad = compacto ? NV_R_TILE : NV_R_CONTAINER;
  hubCardSurface(r, rad, 1.0f);
  const int discreto = ajustes_player_foco == 2;   /* "Estilo do foco": sem papel branco nem letra escura */
  int inv = (f > 0.5f && !hubPerguntaOpen && !discreto);
  if (f > 0.002f && !hubPerguntaOpen && !discreto) {
    /* HV-01 (At3oc / DQxTd): cartão focado invertido claro na Visão geral. */
    hubCor(r, rad, NV_C_OSK_FOCUS_PAPER, f);
  } else if (f > 0.002f) {
    hubFocusSurface(r, rad, f, 1.0f, !hubPerguntaOpen);
  }
  const char *ico[] = {"aj_puzzle", "aj_sliders-horizontal", "aj_library", "aj_activity", "aj_user", "aj_settings-2"};
  const char *titles[] = {"Add-ons e serviços", "Filtros e ordenação", "Catálogos e formato", "Diagnóstico", "Conta e instância", "Avançado"};
  int total = dashboardTotal(c);
  int travado = (!snap.valida && c != 4 && c != 3) || (snap.valida && !snap.configurada && (c == 0 || c == 1 || c == 5));
  float hdrAlpha = travado ? 0.55f : 1.0f;
  unsigned hTxtTok = inv ? NV_C_OSK_FOCUS_INK : NV_C_TEXT_PRIMARY;
  unsigned hMutTok = inv ? NV_C_SOLID_SEG_ON : NV_C_GLASS_MUT;
  unsigned divTok  = inv ? NV_C_V3_FG3 : NV_C_GLASS_DIVIDER;
  float divA = inv ? 0.22f : 1.0f;
  if (inv) {
    hubCor((GfxRect){r.x + 22.0f, r.y + 19.0f, 36.0f, 36.0f}, NV_R_COMPACT, NV_C_SOLID_INFO, 1.0f);
    gfx_icone((GfxRect){r.x + 29.0f, r.y + 26.0f, 22.0f, 22.0f}, ico[c], 1, 1, 1, 0.96f);
  } else {
    gfx_icone((GfxRect){r.x + 24.0f, r.y + 24.0f, 26.0f, 26.0f}, ico[c], 1, 1, 1, hdrAlpha);
  }
  if (compacto) {
    if (travado) {
      float lk = inv ? 0.1f : 1.0f;   /* papel claro em foco: cadeado escuro, senao some */
      gfx_icone((GfxRect){r.x + r.w - 44.0f, r.y + 25.0f, 20.0f, 20.0f}, "aj_lock", lk, lk, lk, inv ? 0.72f : 0.48f);
      hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(titles[c]), r.x + 68.0f, r.y + 20.0f, r.w - 122.0f, inv ? NV_C_SOLID_SEG_ON : NV_C_TEXT_DIM, 1.0f, 0);
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n(!snap.valida ? "Instância indisponível" : "Acesso à configuração necessário"), r.x + 24.0f, r.y + 82.0f, r.w - 48.0f, hMutTok, 1.0f, 0);
    } else {
      char metric[16];
      if (c == 2) snprintf(metric, sizeof metric, "%d", snap.catalogos);
      else if (c == 3) snprintf(metric, sizeof metric, "%s", snap.valida ? "OK" : i18n("Falha"));
      else snprintf(metric, sizeof metric, "—");
      float mw = hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), metric, r.x + r.w - 24.0f, r.y + 20.0f, 90.0f, (!snap.valida && c == 3) ? NV_C_PRESSURE_CRIT : hTxtTok, 1.0f, 1);
      hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(titles[c]), r.x + 68.0f, r.y + 20.0f, r.w - 100.0f - mw, hTxtTok, 1.0f, 0);
      hubCor((GfxRect){r.x + 24.0f, r.y + 68.0f, r.w - 48.0f, 1.0f}, 0, divTok, divA);
      if (c == 2) {
        char num[16]; snprintf(num, sizeof num, "%d", snap.catalogos);
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Publicados pelo manifesto"), r.x + 24.0f, r.y + 92.0f, r.w - 110.0f, hTxtTok, 1.0f, 0);
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), num, r.x + r.w - 24.0f, r.y + 95.0f, 70.0f, hMutTok, 1.0f, 1);
      } else if (c == 3) {
        hubCor((GfxRect){r.x + 24.0f, r.y + 100.0f, 9.0f, 9.0f}, NV_R_PILL, snap.valida ? NV_C_PRESSURE_OK : NV_C_PRESSURE_CRIT, 1.0f);
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Manifesto"), r.x + 44.0f, r.y + 92.0f, r.w - 140.0f, hTxtTok, 1.0f, 0);
        char msBuf[32];
        if (!snap.valida && !snap.http[0]) snprintf(msBuf, sizeof msBuf, "—");
        else if (!snap.valida) snprintf(msBuf, sizeof msBuf, "HTTP %d", snap.http[0]);
        else if (snap.ms[0] > 0) hubFormatMs(snap.ms[0], msBuf, sizeof msBuf);
        else snprintf(msBuf, sizeof msBuf, "%s", "OK");
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), msBuf, r.x + r.w - 24.0f, r.y + 95.0f, 100.0f, hMutTok, 1.0f, 1);
      } else {
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Sessão"), r.x + 24.0f, r.y + 92.0f, 180.0f, hTxtTok, 1.0f, 0);
        hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Somente leitura"), r.x + r.w - 24.0f, r.y + 95.0f, 200.0f, hMutTok, 1.0f, 1);
      }
    }
  } else {
    char metric[48];
    if (travado) snprintf(metric, sizeof metric, "—");
    else if (c == 3) snprintf(metric, sizeof metric, "%s", "OK");
    else if (c == 4) snprintf(metric, sizeof metric, "%s", snap.configurada ? "OK" : "—");
    else if (c == 5) snprintf(metric, sizeof metric, "%s", snap.versaoInstancia[0] ? snap.versaoInstancia : (snap.versao[0] ? snap.versao : "—"));
    else snprintf(metric, sizeof metric, "%d", total);
    float mw = hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), metric, r.x + r.w - 24.0f, r.y + 20.0f, 120.0f, hTxtTok, hdrAlpha, 1);
    hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(titles[c]), r.x + 68.0f, r.y + 20.0f, r.w - 104.0f - mw, hTxtTok, hdrAlpha, 0);
    hubCor((GfxRect){r.x + 24.0f, r.y + 72.0f, r.w - 48.0f, 1.0f}, 0, divTok, divA);
    int vis = DASH_VIS; dashboardVis[c] = vis;
    if (travado) {
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n(!snap.valida ? "Instância indisponível" : "Acesso à configuração necessário"), r.x + 24.0f, r.y + 92.0f, r.w - 48.0f, hMutTok, 1.0f, 0);
    } else if (!total) {
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Nenhum item declarado nesta seção."), r.x + 24.0f, r.y + 92.0f, r.w - 48.0f, hMutTok, 1.0f, 0);
    } else {
      dashboardLinha[c] = (int)anim_clamp(dashboardLinha[c], 0, fmaxf(0, total - vis));
      /* A lista do cartao rola; a fileira da borda entra e sai apagando. */
      float topo = anim_clamp(dashboardScroll[c], 0.0f, fmaxf(0.0f, (float)(total - vis))), grupo = gfx_opacidade_grupo;
      if (fabsf(topo - roundf(topo)) < 0.004f) topo = roundf(topo);
      for (int row = (int)topo; row < total && (float)row < topo + (float)vis; row++) {
        gfx_opacidade_grupo = grupo * rolaAlfa((float)row - topo, vis);
        dashboardLinhaDesenhar(c, row, r.x, r.y + 94.0f + ((float)row - topo) * 46.0f, r.w, inv);
      }
      gfx_opacidade_grupo = grupo;
    }
  }
  if (!lateral) ponteiro_alvo(r.x, r.y, r.w, r.h, pointer, click, c, 0);
  gfx_opacidade_grupo = alpha;
}
static int hubSkeletonAtivo(Uint32 agora) {
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.skeleton) return 1;
#endif
  if (!agora) agora = SDL_GetTicks();
  /* A fila esvazia quando o worker parte, antes de a tela receber o resultado. */
  return hubDashSkel.carregando && (pendente || (celEstado == 1 && celGeracao == geracao));
}
static void dashboardSkeleton(float colXs[3], float rowYs[2]) {
  for (int c = 0; c < 6; c++) {
    GfxRect r = {colXs[c % 3], rowYs[c / 3], DASH_W, DASH_H};
    hubCardSurface(r, NV_R_CONTAINER, 1.0f);
    hubCor((GfxRect){r.x + 24.0f, r.y + 26.0f, 220.0f, 24.0f}, NV_R_PILL, hubSegOnTok(), 0.70f);
    hubCor((GfxRect){r.x + r.w - 64.0f, r.y + 26.0f, 40.0f, 24.0f}, NV_R_PILL, hubSegOnTok(), 0.55f);
    hubCor((GfxRect){r.x + 24.0f, r.y + 72.0f, r.w - 48.0f, 1.0f}, 0, NV_C_GLASS_DIVIDER, 1.0f);
    for (int j = 0; j < DASH_VIS; j++) {
      float ry = r.y + 98.0f + j * 46.0f;
      float w1 = 170.0f + (float)((j * 37) % 85);
      hubCor((GfxRect){r.x + 24.0f, ry, w1, 16.0f}, NV_R_PILL, hubChipTok(), 0.85f);
      hubCor((GfxRect){r.x + r.w - 94.0f, ry, 70.0f, 16.0f}, NV_R_PILL, hubChipTok(), 0.65f);
    }
  }
}
static void dashboard(void) {
  GfxRect island = {HUB_LIST_X, HUB_ISLAND_Y, HUB_WIDE_W, HUB_ISLAND_H};
  hubIlha(island);

  Uint32 agora = SDL_GetTicks();
  int skel = hubSkeletonAtivo(agora);
  int completo = dashboardCompleto();
  int http = snap.http[0] ? snap.http[0] : snap.http[2];
  int recusado = !snap.valida && snap.configAccess == AIO_RESTRICTED;
  int cool = !snap.valida ? rateMaxActive(apiBase[0] ? apiBase : host, agora) : 0;

  hubCor((GfxRect){DASH_X, 152.0f, 68.0f, 68.0f}, NV_R_CARD, hubKeyTok(), 1.0f);
  GLuint logo = tex_obter(arteLogo);
  if (logo) gfx_rect((GfxRect){DASH_X - 16.0f, 136.0f, 100.0f, 100.0f}, logo, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, 1);
  else gfx_icone((GfxRect){DASH_X + 16.0f, 168.0f, 36.0f, 36.0f}, "aj_sparkles", 1, 1, 1, 0.92f);

  char dom[192];
  const char *rawHost = host[0] ? host : snap.nome;
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.hostOverride && hubShotCfg.hostOverride[0]) rawHost = hubShotCfg.hostOverride;
#endif
  hubHostCurto(rawHost, dom, sizeof dom);
  unsigned stDot = skel ? NV_C_TEXT_DIM : !snap.valida ? NV_C_PRESSURE_CRIT : snap.configurada ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
  const char *stLabel = skel ? i18n("Sincronizando…") : recusado ? i18n("Acesso recusado") :
    cool > 0 ? i18n("Aguarde…") : !snap.valida ? i18n("Indisponível") : snap.configurada ? i18n("Conectado") : i18n("Só streams");
  float tx = DASH_X + 84.0f, bx = island.x + island.w - 36.0f;
  float seloW = largura(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), stLabel) + 42.0f;
  if (!skel) {
    int ids[3], n = cabecalhoIds(ids);
    /* Reserve espaco para dominio e selo. Rotulos longos dividem o restante. */
    float tw[3], total = 0.0f;
    for (int i = 0; i < n; i++) {
      tw[i] = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), botaoNome(ids[i]));
      total += tw[i];
    }
    float livre = bx - tx - 180.0f - 16.0f - seloW - n * (72.0f + 12.0f);
    float k = total > 0.0f ? anim_clamp(livre / total, 0.0f, 1.0f) : 1.0f;
    for (int i = n - 1; i >= 0; i--) {
      bx -= tw[i] * k + 72.0f;
      float bAlpha = (cool > 0 && ids[i] == 7) ? 0.42f : 1.0f;
      hubGhostButtonMedido(ids[i], botaoNome(ids[i]), botaoIcone(ids[i]), bx, 164.0f, 44.0f, tw[i] * k, focoDe(ids[i], 0), bAlpha, 1);
      bx -= 12.0f;
    }
  }
  float hw = hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), dom, tx, 152.0f, fminf(680.0f, bx - tx - seloW - 16.0f), NV_C_TEXT_PRIMARY, 1.0f, 0);
  hubSelo(tx + hw + 16.0f, 154.0f, stLabel, stDot, 1, NV_C_TEXT_PRIMARY, hubChipTok(), 1.0f, 0, 0);

  char sub[256];
  const char *ver = snap.versaoInstancia[0] ? snap.versaoInstancia : (snap.versao[0] ? snap.versao : "");
  if (skel) snprintf(sub, sizeof sub, "%s", i18n("Consultando manifesto, catálogos e saúde…"));
  else if (!snap.valida) {
    char hhmm[16], init[8];
    hubClockAvatarGet(hhmm, sizeof hhmm, init, sizeof init);
    if (ultimaAtualizacao > 0
#ifdef NV_SHOT_HOOKS
        && !(hubShotId && hubShotCfg.clockText && hubShotCfg.clockText[0])
#endif
    ) {
      struct tm lt; localtime_r(&ultimaAtualizacao, &lt);
      strftime(hhmm, sizeof hhmm, "%H:%M", &lt);
    }
    if (http) snprintf(sub, sizeof sub, "HTTP %d · %s %s", http, i18n("última resposta às"), hhmm);
    else snprintf(sub, sizeof sub, "%s", i18n("Sem resposta"));
  } else if (snap.configurada && snap.configEmbedded) {
    if (ver[0]) snprintf(sub, sizeof sub, "%s · %s", ver, configStatus());
    else snprintf(sub, sizeof sub, "%s", configStatus());
  } else if (snap.configurada) {
    if (ver[0]) snprintf(sub, sizeof sub, "%s · %s", ver, i18n("manifesto e configuração lidos"));
    else snprintf(sub, sizeof sub, "%s", i18n("manifesto e configuração lidos"));
  } else {
    if (ver[0]) snprintf(sub, sizeof sub, "%s · %s", ver, i18n("manifesto lido · configuração fechada"));
    else snprintf(sub, sizeof sub, "%s", i18n("manifesto lido · configuração fechada"));
  }
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), sub, tx, 194.0f, fminf(800.0f, bx - tx), NV_C_GLASS_MUT, 1.0f, 0);

  float colXs[3] = {DASH_X, DASH_X + DASH_W + 16.0f, DASH_X + 2.0f * (DASH_W + 16.0f)};
  float skelA = hubSkeletonAlfaEsqueleto(&hubDashSkel);
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.skeleton) skelA = 1.0f;
#endif
  float contA = skel ? 0.0f : hubSkeletonAlfaConteudo(&hubDashSkel);
  if (skelA > 0.002f) {
    float rowYs[2] = {240.0f, 556.0f + HUB_PE * 0.5f};
    float savedA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = savedA * skelA;
    dashboardSkeleton(colXs, rowYs);
    gfx_opacidade_grupo = savedA;
  }
  if (contA <= 0.002f) {   // os primeiros 200 ms ficam sem esqueleto: resposta rapida nao pisca
    if (!hubPerguntaOpen) {
      const char *k[] = {"Voltar"}, *l[] = {"Gerenciar add-ons"};
      hubDicas(k, l, 1, DASH_X, 952.0f + HUB_PE, 0, 1.0f);
    }
    return;
  }

  float savedContA = gfx_opacidade_grupo;
  gfx_opacidade_grupo = savedContA * contA;
  if (completo) {
    float rowYs[2] = {240.0f, 556.0f + HUB_PE * 0.5f};
    for (int c = 0; c < 6; c++) dashboardCartao(c, (GfxRect){colXs[c % 3], rowYs[c / 3], DASH_W, DASH_H}, 0);
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "◀", "Voltar"}, *l[] = {"Abrir seção", "Trilho", "Gerenciar add-ons"};
      hubDicas(k, l, 3, DASH_X, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else {
    GfxRect ban = {DASH_X, 240.0f, HUB_WIDE_W - 72.0f, 104.0f};
    hubCardSurface(ban, NV_R_TILE, 1.0f);
    hubCor((GfxRect){ban.x + 22.0f, 268.0f, 48.0f, 48.0f}, NV_R_COMPACT, hubKeyTok(), 1.0f);
    gfx_icone((GfxRect){ban.x + 34.0f, 280.0f, 24.0f, 24.0f}, snap.valida ? "aj_key" : "aj_server-off",
              snap.valida ? GFX_TOK_R(NV_C_GLASS_FG) : hubR(NV_C_PRESSURE_CRIT),
              snap.valida ? GFX_TOK_G(NV_C_GLASS_FG) : hubG(NV_C_PRESSURE_CRIT),
              snap.valida ? GFX_TOK_B(NV_C_GLASS_FG) : hubB(NV_C_PRESSURE_CRIT), 1.0f);
    int cta = dashboardCta();
    float inicio = botaoPrimario(cta, ban.x + ban.w - 22.0f, 264.0f);
    float textoW = inicio - (ban.x + 92.0f) - 22.0f;
    const char *titulo = snap.valida ? i18n("Veja sua configuração completa") :
      recusado ? i18n("Acesso recusado") : cool > 0 ? i18n("Aguarde antes de tentar de novo") :
      http ? i18n("Não foi possível conectar") : i18n("A instância não respondeu");
    hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), titulo, ban.x + 92.0f, 258.0f, textoW, NV_C_TEXT_PRIMARY, 1.0f, 0);
    char bsub[256];
    if (snap.valida) snprintf(bsub, sizeof bsub, "%s", i18n("Add-ons, serviços e regras aparecem depois de entrar pelo celular com UUID e senha."));
    else if (recusado) snprintf(bsub, sizeof bsub, "%s", i18n("Acesso recusado. Confira UUID e senha."));
    else if (cool > 0 && indice < 0) snprintf(bsub, sizeof bsub, i18n("Aguarde antes de tentar de novo (%d s)."), cool);
    else if (cool > 0) snprintf(bsub, sizeof bsub, i18n("Aguarde antes de tentar de novo (%d s). Suas fontes salvas continuam tocando."), cool);
    else if (http >= 400 && indice >= 0) snprintf(bsub, sizeof bsub, i18n("O servidor devolveu HTTP %d. Suas fontes salvas continuam tocando."), http);
    else snprintf(bsub, sizeof bsub, "%s", i18n("Manifesto indisponível, inválido ou ainda exige configuração."));
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), bsub, ban.x + 92.0f, 298.0f, textoW, NV_C_GLASS_MUT, 1.0f, 0);

    float rowYs[2] = {370.0f, 536.0f};
    for (int c = 0; c < 6; c++) dashboardCartao(c, (GfxRect){colXs[c % 3], rowYs[c / 3], DASH_W, 150.0f}, 1);
    if (!hubPerguntaOpen) {
      if (snap.valida) {
        const char *k[] = {"OK", "▼", "Voltar"}, *l[] = {"Conectar pelo celular", "Cartões", "Gerenciar add-ons"};
        hubDicas(k, l, 3, DASH_X, 952.0f + HUB_PE, 0, 1.0f);
      } else {
        const char *k[] = {"OK", "Voltar"}, *l[] = {cta == 8 ? "Voltar" : cool > 0 ? "Voltar ao Gerenciar add-ons" : "Tentar de novo", "Gerenciar add-ons"};
        hubDicas(k, l, 2, DASH_X, 952.0f + HUB_PE, 0, 1.0f);
      }
    }
  }
  gfx_opacidade_grupo = savedContA;
}

// Trilho fixo {48, 120, 88, 880} a 100%.
#undef ponteiro_alvo
static void sidebar(void) {
  float savedAlpha = gfx_opacidade_grupo;
  gfx_opacidade_grupo = hubShellAlpha;
  GfxRect rail = {HUB_RAIL_X, HUB_ISLAND_Y, HUB_RAIL_W, HUB_ISLAND_H};
  if (!hubBasePronta) plrui_material(rail, NV_R_ISLAND, 0, 1.0f);

  gfx_icone((GfxRect){HUB_RAIL_X + 32.0f, 176.0f, 24.0f, 24.0f}, "aj_arrow-left", GFX_TOK_RGB(NV_C_GLASS_FG), 0.85f);
  ponteiro_alvo(HUB_RAIL_X + 16.0f, 160.0f, 56.0f, 56.0f, NULL, voltarClick, 0, 0);

  int pg = hubDestinoPagina >= 0 ? hubDestinoPagina : pagina;
  int activeSlot = pg <= AVANCADO ? pg - PAINEL
    : (pg == LINKS || pg == REVISAR) ? 1
    : (pg == LEGENDAS) ? 4
    : (pg == TITULO || pg == TITULO_BUSCA) ? 5 : 0;
  static const float railY[7] = {240.0f, 320.0f, 376.0f, 432.0f, 488.0f, 568.0f, 624.0f};
  for (int i = 0; i < 7; i++) {
    GfxRect slot = {HUB_RAIL_X + 12.0f, railY[i], 64.0f, 54.0f};
    int ativa = (i == activeSlot);
    float f = focoDe(i, 1);
    if (ativa) hubCor(slot, NV_R_CARD, hubSegOnTok(), 1.0f);
    hubFocusSurface(slot, NV_R_CARD, f, 1.0f, !hubPerguntaOpen);
    gfx_icone((GfxRect){HUB_RAIL_X + 30.0f, railY[i] + 13.0f, 28.0f, 28.0f}, icons[i], GFX_TOK_RGB(NV_C_GLASS_FG), ativa || f > 0.2f ? 1.0f : 0.62f);
    if (lateral) navigationTarget(slot.x, slot.y, slot.w, slot.h, pointer, click, i, 1);
    else ponteiro_alvo(slot.x, slot.y, slot.w, slot.h, pointer, click, i, 1);
  }
  gfx_opacidade_grupo = savedAlpha;
}
#define ponteiro_alvo navigationTarget

enum { SV_NADA, SV_TEXTO, SV_SELO, SV_BARRA, SV_SETA, SV_AVISO };
typedef struct SecLinha {
  int id, tipo, on, ponto, arg;
  float y, frac, h;
  const char *grupo, *grupoR, *ic, *mono;
  unsigned valTok;
  char nome[160], sub[224], val[64];
  void (*preenche)(struct SecLinha *);
} SecLinha;
static SecLinha *secItem;
static int secN, secCap;
static float secL, secLW, secFX, secFY, secFW;
static void secLiberar(void) {
  free(secItem); secItem = NULL; secN = secCap = 0;
}
static SecLinha *secAdd(int id, const char *grupo, const char *ic, const char *mono, const char *nome, const char *sub) {
  static SecLinha sobra;
  if (secN >= secCap) {
    int next = secCap ? secCap * 2 : 64;
    SecLinha *nb = realloc(secItem, (size_t)next * sizeof *nb);
    if (!nb) return &sobra;
    secItem = nb; secCap = next;
  }
  SecLinha *s = &secItem[secN++];
  memset(s, 0, sizeof *s);
  s->id = id; s->tipo = SV_NADA; s->grupo = grupo; s->ic = ic; s->mono = mono;
  snprintf(s->nome, sizeof s->nome, "%s", nome ? nome : "");
  snprintf(s->sub, sizeof s->sub, "%s", sub ? sub : "");
  return s;
}
static void secMoldura(void) {
  secL = HUB_LIST_X; secLW = HUB_LIST_W; secFX = HUB_INSP_X; secFY = hubInspY = 152.0f; secFW = HUB_INSP_W; secN = 0;
  hubIlha((GfxRect){secL, HUB_ISLAND_Y, secLW, HUB_ISLAND_H});
  hubIlha((GfxRect){secFX, HUB_ISLAND_Y, secFW, HUB_ISLAND_H});
}
static void secCena(const HubPeca *p) {
  hubCenaDesenhar(p, 1.0f);
  secFY = hubInspY;
}
/* O QR ocupa o lugar da cena: cartao no alto, titulo e explicacao embaixo. */
static float secCenaQr(const char *url, float lado) {
  GfxRect r = {secFX + HUB_INSP_PAD, HUB_CENA_Y, secFW - 2.0f * HUB_INSP_PAD, lado + 64.0f};
  hubCor(r, NV_R_CARD, hubCardTok(), 1.0f);
  if (url) hubQrCard(url, r.x + 32.0f, r.y + 32.0f, lado);
  secFY = hubInspY = r.y + r.h + 24.0f;
  return r.x + 32.0f + lado + 32.0f;
}
static float secTexto(const char *s, float y, int linhas) {
  float a = gfx_opacidade_grupo; gfx_opacidade_grupo = a * .72f * detalheA();
  float h = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), s, secFX + HUB_INSP_PAD, y, secFW - 2.0f * HUB_INSP_PAD, 28.0f, linhas);
  gfx_opacidade_grupo = a; return h;
}
static const HubPeca *hubCenaSubmenu(void);
static void secTopo(const char *kicker, const char *grande, const float *cor, int numero, const char *txt) {
  (void)numero;
  if (secFY == 152.0f && entrada != 30) {   /* pagina que nao trouxe cena propria */
    const HubPeca *p = hubCenaSubmenu();
    if (p) secCena(p);
  }
  const char *heading = (grande && !numero && strcmp(grande, "OK") && !isdigit((unsigned char)grande[0])) ? grande : kicker;
  if (!heading || !heading[0]) heading = kicker;
  unsigned hTok = NV_C_TEXT_PRIMARY;
  if (cor == aioOk) hTok = NV_C_PRESSURE_OK;
  else if (cor == aioWarn) hTok = NV_C_PRESSURE_WARN;
  else if (cor == aioErr) hTok = NV_C_PRESSURE_CRIT;
  { unsigned h = 2166136261u;
    for (const char *p = heading; p && *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    if (h != detalheDe) { detalheDe = h; detalheT = hubTroca.ativa || corpo < 1.0f || hubReduzido() ? 1.0f : 0.0f; } }
  hubTxtBruta(HUB_TITULO, heading, secFX + HUB_INSP_PAD, secFY, secFW - 2.0f * HUB_INSP_PAD, hTok, detalheA(), 0);
  secFY += 48.0f;
  if (txt && *txt) secFY += secTexto(txt, secFY, 4);
  secFY += 20.0f;
}
static void secFato(const char *a, const char *b, const float *cor) {
  unsigned vTok = cor == aioOk ? NV_C_PRESSURE_OK : cor == aioWarn ? NV_C_PRESSURE_WARN : cor == aioErr ? NV_C_PRESSURE_CRIT : NV_C_TEXT_PRIMARY;
  hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), a, secFX + HUB_INSP_PAD, secFY + 2.0f, 166.0f, NV_C_TEXT_MUTED, detalheA(), 0);
  hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), b, secFX + 200.0f, secFY, secFW - 228.0f, vTok, detalheA(), 0);
  secFY += 38.0f;
}
/* Acoes no pe do inspetor, lado a lado; o que nao cabe sobe uma fila. */
static void secAcoes(const int *ids, const char *const *nomes, const char *const *ics, int n) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float x0 = secFX + HUB_INSP_PAD, xmax = secFX + secFW - HUB_INSP_PAD, x = x0;
  int filas = 1;
  for (int i = 0; i < n; i++) {
    float w = largura(est, nomes[i]) + 72.0f;
    if (x > x0 && x + w > xmax) { filas++; x = x0; }
    x += w + 12.0f;
  }
  float y = 920.0f + HUB_PE - (float)filas * 52.0f - (float)(filas - 1) * 12.0f;
  x = x0;
  for (int i = 0; i < n; i++) {
    float w = largura(est, nomes[i]) + 72.0f;
    if (x > x0 && x + w > xmax) { x = x0; y += 64.0f; }
    x += hubGhostButton(ids[i], nomes[i], ics[i], x, y, 52.0f, focoDe(ids[i], 0), 1.0f, 1) + 12.0f;
  }
}
static void secBotoesFatos(int config, int atualizar) {
  const int ids[] = {config, atualizar};
  const char *nm[] = {i18n("Configuração no celular"), i18n("Atualizar")}, *ic[] = {"aj_smartphone", "aj_rotate-cw"};
  secAcoes(ids, nm, ic, 2);
}
static float secBotoes(const int *ids, const char *const *nomes, int n) {
  float x0 = secL + 20.0f, xmax = secL + secLW - 20.0f, x = x0;
  int linhas = 1;
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  for (int i = 0; i < n; i++) {
    float bw = largura(est, nomes[i]) + 44.0f;
    if (x > x0 && x + bw > xmax) { linhas++; x = x0; }
    x += bw + 12.0f;
  }
  float ch = 48.0f, bottom = HUB_ISLAND_Y + HUB_ISLAND_H;
  float y = bottom - 20.0f - linhas * ch - (linhas - 1) * 10.0f, topo = y;
  x = x0;
  for (int i = 0; i < n; i++) {
    float bw = largura(est, nomes[i]) + 44.0f;
    if (x > x0 && x + bw > xmax) { x = x0; y += ch + 10.0f; }
    hubGhostButton(ids[i], nomes[i], NULL, x, y, ch, focoDe(ids[i], 0), 1.0f, 1);
    x += bw + 12.0f;
  }
  return topo - 12.0f;
}
static void secLista(float fim) {
  float maxFim = HUB_ISLAND_Y + HUB_ISLAND_H - 20.0f;
  if (fim > maxFim) fim = maxFim;
  float top = (pagina == LEGENDAS) ? 286.0f : 252.0f;
  float x = secL + 16.0f, w = secLW - 32.0f, y = 0.0f, viewH = fim - top;
  float rowGap = (subModo == SUB_NENHUM && pagina == FONTES) ? 6.0f : 8.0f;
  float grpGap = (subModo == SUB_NENHUM && pagina == FONTES) ? 12.0f : 18.0f;
  float hdrH   = (subModo == SUB_NENHUM && pagina == FONTES) ? 30.0f : 34.0f;
  const char *grupo = NULL;
  for (int k = 0; k < secN; k++) {
    SecLinha *e = &secItem[k];
    float defH = (subModo == SUB_NENHUM && pagina == FONTES)
      ? (e->sub[0] ? 62.0f : 56.0f)
      : (e->tipo == SV_BARRA ? 42.0f : e->sub[0] ? 78.0f : 68.0f);
    float rh = e->h > 0.0f ? e->h : defH;
    e->h = rh;
    if (e->grupo && (!grupo || strcmp(grupo, e->grupo))) y += (k ? grpGap : 0.0f) + hdrH;
    grupo = e->grupo; e->y = y; y += rh + rowGap;
  }
  float total = y > 0.0f ? y - 8.0f : 0.0f, ys = 0.0f;
  int exact = -1;
  for (int k = 0; k < secN; k++) if (secItem[k].id >= 0 && secItem[k].id == foco) { exact = k; break; }
  if (exact >= 0 && fabsf(scrollFoco - (float)foco) < 0.05f) {
    ys = secItem[exact].y;
  } else {
    int prev = -1;
    for (int k = 0; k < secN; k++) if (secItem[k].id >= 0 && secItem[k].id <= scrollFoco) prev = k;
    if (prev >= 0) {
      int next = -1;
      for (int k = prev + 1; k < secN && next < 0; k++) if (secItem[k].id > secItem[prev].id) next = k;
      float t = scrollFoco - secItem[prev].id;
      ys = next < 0 ? secItem[prev].y + t * 84.0f
                    : secItem[prev].y + (secItem[next].y - secItem[prev].y) * anim_clamp(t / (secItem[next].id - secItem[prev].id), 0, 1);
    }
  }
  float listFim = (total > viewH + 2.0f && fim - top > 120.0f) ? (fim - 24.0f) : fim;
  float listViewH = listFim - top;
  float off = anim_clamp(ys - fminf(176.0f, fmaxf(0.0f, listViewH - 96.0f)), 0.0f, fmaxf(0.0f, total - listViewH));
  GfxRecorteAnt clip = gfx_recorte_dentro(secL, top - 12.0f, secLW, listFim - (top - 12.0f));
  grupo = NULL;
  int belowCount = 0;
  for (int k = 0; k < secN; k++) {
    SecLinha *e = &secItem[k];
    float yy = top + e->y - off, rh = e->h;
    int cabeca = e->grupo && (!grupo || strcmp(grupo, e->grupo));
    grupo = e->grupo;
    if (yy + rh < top - 12.0f) continue;
    if (yy > listFim || (yy + rh > listFim + 2.0f && (e->id < 0 || e->id != foco))) {
      if (e->id >= 0) belowCount++;
      continue;
    }
    float alpha = gfx_opacidade_grupo, edge = anim_clamp(fminf(yy + rh - (top - 12.0f), listFim - yy) / rh, 0, 1);
    edge *= edge;
    float entry = entradaDe(0, k < 8 ? k : 8);
    gfx_opacidade_grupo = alpha * edge * entry;
    if (!hubReduzido()) yy += (1.0f - entry) * 16.0f;
    if (cabeca) {
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(e->grupo), x + 20.0f, yy - (hdrH - 8.0f), w - 120.0f, NV_C_TEXT_DIM, 1.0f, 0);
      if (e->grupoR && e->grupoR[0]) hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->grupoR, x + w - 16.0f, yy - (hdrH - 8.0f), 120.0f, NV_C_TEXT_DIM, 1.0f, 1);
    }
    if (e->preenche) e->preenche(e);
    GfxRect rr = {x, yy, w, rh};
    if (e->tipo == SV_AVISO) {
      gfx_icone((GfxRect){x + 18.0f, yy + (rh - 24.0f) * 0.5f, 24.0f, 24.0f}, e->ic ? e->ic : "aj_triangle-alert", hubR(NV_C_PRESSURE_WARN), hubG(NV_C_PRESSURE_WARN), hubB(NV_C_PRESSURE_WARN), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->nome, x + 58.0f, yy + 10.0f, w - 76.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->sub, x + 58.0f, yy + 38.0f, w - 76.0f, NV_C_GLASS_MUT, 1.0f, 0);
      gfx_opacidade_grupo = alpha;
      continue;
    }
    if (e->tipo == SV_BARRA) {
      unsigned dot = e->ponto == 1 ? NV_C_PRESSURE_OK : e->ponto == 2 ? NV_C_PRESSURE_CRIT : e->ponto == 4 ? NV_C_PRESSURE_WARN : NV_C_TEXT_DIM;
      hubCor((GfxRect){x + 16.0f, yy + 15.0f, 10.0f, 10.0f}, NV_R_PILL, dot, 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), e->nome, x + 38.0f, yy + 8.0f, 260.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      float bw = 160.0f, bx = x + w - 120.0f - bw;
      hubCor((GfxRect){bx, yy + 18.0f, bw, 6.0f}, NV_R_PILL, hubChipTok(), 1.0f);
      if (e->frac > 0.0f) hubCor((GfxRect){bx, yy + 18.0f, fmaxf(8.0f, bw * e->frac), 6.0f}, NV_R_PILL, dot, 1.0f);
      if (e->val[0]) hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->val, x + w - 16.0f, yy + 10.0f, 100.0f, NV_C_GLASS_MUT, 1.0f, 1);
      gfx_opacidade_grupo = alpha;
      continue;
    }
    if (e->id >= 0) hubFocusSurface(rr, NV_R_CARD, focoDe(e->id, 0), 1.0f, !hubPerguntaOpen);
    float iconD = rh >= 70.0f ? 48.0f : 40.0f;
    if (e->ponto) {
      disco(e->ic ? e->ic : "aj_shield-check", x + 16.0f, yy + (rh - iconD) * 0.5f, iconD);
    } else if (e->mono) {
      monograma(e->mono, x + 16.0f, yy + (rh - iconD) * 0.5f, iconD);
    } else if (e->ic) {
      disco(e->ic, x + 16.0f, yy + (rh - iconD) * 0.5f, iconD);
    }
    float dir = x + w - 20.0f, tx = x + (e->mono ? 80.0f : e->ic ? HUB_LINHA_TX : 20.0f);
    if (e->tipo == SV_TEXTO && e->val[0]) {
      dir -= hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), e->val, dir, yy + (rh - 24.0f) * 0.5f, 260.0f, e->valTok ? e->valTok : NV_C_TEXT_PRIMARY, 1.0f, 1) + 16.0f;
    } else if (e->tipo == SV_SELO) {
      dir -= hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), e->val, dir, yy + (rh - 26.0f) * 0.5f, 220.0f, NV_C_GLASS_MUT, 1.0f, 1) + 14.0f;
      if (e->on) { hubCor((GfxRect){dir - 10.0f, yy + (rh - 10.0f) * 0.5f, 10.0f, 10.0f}, NV_R_PILL, NV_C_PRESSURE_OK, 1.0f); dir -= 22.0f; }
    } else if (e->tipo == SV_SETA) {
      gfx_icone((GfxRect){dir - 18.0f, yy + (rh - 20.0f) * 0.5f, 20.0f, 20.0f}, "aj_chevron-right", 1, 1, 1, 0.55f);
      dir -= 30.0f;
      if (e->ponto) {
        unsigned dot = e->ponto == 1 ? NV_C_PRESSURE_OK : e->ponto == 2 ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN;
        hubCor((GfxRect){dir - 12.0f, yy + (rh - 10.0f) * 0.5f, 10.0f, 10.0f}, NV_R_PILL, dot, 1.0f);
        dir -= 22.0f;
      }
      if (e->val[0]) {
        dir -= hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), e->val, dir, yy + (rh - 24.0f) * 0.5f, 260.0f, e->valTok ? e->valTok : NV_C_GLASS_MUT, 1.0f, 1) + 12.0f;
      }
    }
    if (e->sub[0]) {
      float ty = rh >= 70.0f ? yy + 14.0f : yy + 8.0f;
      float sy = rh >= 70.0f ? yy + 44.0f : yy + 35.0f;
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->nome, tx, ty, dir - tx - 6.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->sub, tx, sy, dir - tx - 6.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->nome, tx, yy + (rh - 26.0f) * 0.5f, dir - tx - 6.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }
    if (e->id >= 0 && yy >= top - 13.0f && yy + rh <= listFim + 2.0f) ponteiro_alvo(x, yy, w, rh, pointer, click, e->id, 0);
    gfx_opacidade_grupo = alpha;
  }
  gfx_recorte_voltar(clip);
  if (belowCount > 0) {
    char maisBuf[64];
    snprintf(maisBuf, sizeof maisBuf, i18n("Mais %d abaixo"), belowCount);
    TxtEstilo me = hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT);
    float mw = largura(me, maisBuf);
    float mx = secL + (secLW - (mw + 20.0f)) * 0.5f;
    gfx_icone((GfxRect){mx, listFim + 5.0f, 14.0f, 14.0f}, "aj_chevron-down", 1, 1, 1, 0.55f);
    hubTxtBruta(me, maisBuf, mx + 20.0f, listFim + 2.0f, mw + 8.0f, NV_C_TEXT_DIM, 1.0f, 0);
  }
}
// Upstream wrapper attribution: a catalog id carries the wrapper addon when it
// embeds its name. Match is on normalized tokens; without a derivable match the
// row shows the wrapping addon itself, as the approved mock does.
static const char *origemCatalogo(int c) {
  static char out[192];
  char id[128]; size_t j=0;
  for(size_t i=0;j<sizeof id-1 && snap.catalogo[c].id[i];i++) {
    char ch=(char)tolower((unsigned char)snap.catalogo[c].id[i]);
    id[j++]=(ch=='-'||ch=='_'||ch=='.')?' ':ch;
  }
  id[j]=0;
  for(int a=0;a<snap.addons;a++) {
    char nome[96]; size_t k=0;
    for(size_t i=0;k<sizeof nome-1 && snap.addon[a].nome[i];i++) {
      char ch=(char)tolower((unsigned char)snap.addon[a].nome[i]);
      nome[k++]=(ch=='-'||ch=='_'||ch=='.')?' ':ch;
    }
    nome[k]=0;
    if(k>2 && strstr(id,nome)) { snprintf(out,sizeof out,"%s",snap.addon[a].nome); return out; }
  }
  static const char *const kProvPat[] = {"cinemeta", "tmdb", "kitsu", "mediafusion", "trakt", "cyberflix", "mdblist", "imdb"};
  static const char *const kProvDisp[] = {"Cinemeta", "TMDB", "Kitsu", "MediaFusion", "Trakt", "Cyberflix", "MDBList", "IMDb"};
  for (int p = 0; p < (int)(sizeof kProvPat / sizeof kProvPat[0]); p++) {
    if (strstr(id, kProvPat[p])) { snprintf(out, sizeof out, "%s", kProvDisp[p]); return out; }
  }
  snprintf(out,sizeof out,"AIOStreams");
  return out;
}
static int hubCatalogoVisivel(int i) {
  int f = fileira(i);
  if (f >= 0) return !fil_linha_oculta(f);
#ifdef NV_SHOT_HOOKS
  if (hubShotId == AIO_HUB1_SHOT_HX04) return i != 2;
#endif
  return 0;
}
static void catalogoPreenche(SecLinha *e) {
  int i = e->arg;
  const char *tipo = !strcmp(snap.catalogo[i].tipo, "anime") ? i18n("Anime")
                   : (!strcmp(snap.catalogo[i].tipo, "series") ? i18n("Série") : i18n("Filme"));
  e->on = hubCatalogoVisivel(i); e->tipo = SV_SELO;
  snprintf(e->val, sizeof e->val, "%s", i18n(e->on ? "Na Home" : "Oculto"));
  snprintf(e->sub, sizeof e->sub, "%s · %s", tipo, origemCatalogo(i));
}

#include "aiostreamsui_edit.inc"
#include "aiostreamsui_hub2.inc"
#include "aiostreamsui_hub3.inc"
#include "aiostreamsui_hub4.inc"
#include "aiostreamsui_leve.inc"
/* Tamanho escrito no nome da fonte ("58 GB", "940 MB"). 0 = nao diz. */
static float hubTamanhoGb(const char *s) {
  for (const char *p = s; p && *p; p++) {
    if (!isdigit((unsigned char)*p) || (p > s && (isalnum((unsigned char)p[-1]) || p[-1] == '.'))) continue;
    char *f;
    double v = strtod(p, &f);
    while (*f == ' ') f++;
    if (!strncasecmp(f, "GB", 2)) return (float)v;
    if (!strncasecmp(f, "MB", 2)) return (float)(v / 1024.0);
    while (isdigit((unsigned char)p[1])) p++;
  }
  return 0.0f;
}
static void hubCenaAddon(HubPeca *p, const char *tipo, const char *categoria) {
  AioMarketplacePreset m;
  memset(&m, 0, sizeof m);
  snprintf(m.type, sizeof m.type, "%s", tipo ? tipo : "");
  snprintf(m.category, sizeof m.category, "%s", categoria ? categoria : "");
  const char *ic = hub2PresetIcone(&m);
  p->cor = hub2AddonCorTok(m.type);
  snprintf(p->icone, sizeof p->icone, "%s", ic ? ic + 3 : "puzzle");
}
/* Em cache contra fora do cache; sem consulta feita, o add-on e os servicos ligados. */
static const HubPeca *hubCenaFontes(const char *addon, int temCache, int temFora) {
  HubPeca *p;
  if (temCache + temFora > 0) { p = hubPeca(HP_CACHE); p->num = (float)temCache; p->num2 = (float)temFora; return p; }
  p = hubPeca(HP_ADDON);
  hubCenaAddon(p, addon ? addon : "aiostreams", NULL);
  for (int i = 0; i < snap.servicos && p->n < 3; i++) if (snap.servico[i].ativo) hubPecaItem(p, snap.servico[i].nome, NULL, 0, 1);
  return p;
}
static const HubPeca *hubCenaFiltro(int ligado) {
  HubPeca *p = hubPeca(HP_FILTRO);
  p->est = ligado;
  for (int i = 0; i < snap.resultados && p->n < 5; i++)
    if (snap.resultado[i].cache >= 0) hubPecaItem(p, snap.resultado[i].nome[0] ? snap.resultado[i].nome : snap.resultado[i].provedor, NULL, 0, snap.resultado[i].cache == 1);
  if (!p->n) { hubPecaItem(p, i18n("Em cache"), NULL, 0, 1); hubPecaItem(p, i18n("Fora do cache"), NULL, 0, 0); }
  return p;
}
static const HubPeca *hubCenaFailover(int64_t ms) {
  HubPeca *p = hubPeca(HP_FAILOVER);
  if (ms <= 0) ms = 15000;
  p->num = (float)ms / 1000.0f;
  p->frac = anim_clamp((float)(ms - 1000) / 59000.0f, 0.0f, 1.0f);
  return p;
}
static const HubPeca *hubCenaRascunho(int n, int aplicado) {
  HubPeca *p = hubPeca(HP_RASCUNHO);
  p->num = (float)n; p->est = aplicado;
  return p;
}
static const HubPeca *hubCenaFechado(const char *atras, int busca) {
  HubPeca *p = hubPeca(HP_FECHADO);
  snprintf(p->t1, sizeof p->t1, "%s", atras); p->est = busca;
  return p;
}
// Sem a senha a configuracao responde 400 ou 401: falta entrar, a instancia nao
// falhou. Com uma senha recusada a falha e real e continua em vermelho.
static int saudeSemAcesso(int i) { return i == 2 && !snap.configurada && !snap.accessRefused && (snap.http[2] == 400 || snap.http[2] == 401 || snap.http[2] == 403); }
static const HubPeca *hubCenaTempos(void) {
  const char *nm[] = {i18n("Manifesto"), i18n("Status da instância"), i18n("Configuração"), i18n("Consulta de fontes"), i18n("Legendas"), i18n("Inspeção do título")};
  HubPeca *p = hubPeca(HP_SAUDE);
  int tem = 0;
  snprintf(p->t1, sizeof p->t1, "%s · ms", hubFrase(i18n("TEMPO DE RESPOSTA")));
  for (int i = 0; i < 6; i++) {
    tem += snap.http[i] != 0;
    int vazio = !snap.http[i] || saudeSemAcesso(i);
    hubPecaItem(p, nm[i], NULL, vazio ? 0.0f : (float)snap.ms[i], vazio ? 3 : snap.http[i] >= 400 ? 2 : snap.ms[i] >= 2000 ? 1 : 0);
  }
  return tem ? p : NULL;
}
static const HubPeca *hubCenaHistorico(void) {
  if (histCount < 2) return hubCenaTempos();
  HubPeca *p = hubPeca(HP_HISTORICO);
  for (int k = (histCount < 10 ? histCount : 10) - 1; k >= 0; k--) hubPecaItem(p, NULL, NULL, (float)histCache[k].http, 1);
  snprintf(p->t1, sizeof p->t1, "%s · %lu ms", i18n("Agora"), histCache[0].clientMs);
  return p;
}
/* As fileiras vizinhas da Home, ate dar quatro. */
static void hubCenaCompletar(HubPeca *p) {
  for (int i = 0; i < snap.catalogos && p->n < 4; i++) {
    int ja = 0;
    for (int k = 0; k < p->n; k++) ja |= !strcmp(p->item[k].a, snap.catalogo[i].nome);
    if (!ja) hubPecaItem(p, snap.catalogo[i].nome, NULL, (float)(p->n + 1), 1);
  }
}
/* Quatro linhas da lista em volta do foco, com o estado de cada uma. */
static const HubPeca *hubCenaLinhas(void) {
  int ix[64], n = 0, sel = -1;
  for (int k = 0; k < secN && n < 64; k++) if (secItem[k].id >= 0 && (secItem[k].tipo == SV_SELO || subModo == SUB_CATALOGOS_REMOTOS)) {
    if (secItem[k].id == foco) sel = n;
    ix[n++] = k;
  }
  HubPeca *p = hubPeca(HP_CATALOGOS);
  if (!n) {
    for (int i = 0; i < snap.catalogos && i < 4; i++) hubPecaItem(p, snap.catalogo[i].nome, NULL, (float)(i + 1), hubCatalogoVisivel(i));
    return p->n ? p : NULL;
  }
  int de = sel - 2;
  if (de > n - 4) de = n - 4;
  if (de < 0) de = 0;
  for (int i = de; i < n && i < de + 4; i++) {
    const SecLinha *e = &secItem[ix[i]];
    hubPecaItem(p, e->nome, NULL, (float)(i + 1), e->tipo == SV_SELO ? e->on : strstr(e->sub, i18n("Ativado")) != NULL);
  }
  p->foco = sel < 0 ? -1 : sel - de;
  hubCenaCompletar(p);
  return p;
}
/* Os submenus do editor. Tudo sai das linhas ja montadas e do retrato lido: nada e relido aqui. */
static const HubPeca *hubCenaSubmenu(void) {
  if (pagina == FILTROS && subModo == SUB_NENHUM) return hubCenaFiltro(editState.cachedExcludeUncached == 1 || (editState.cachedExcludeUncached < 0 && snap.regraUncached == 1));
  if (subModo == SUB_NENHUM || !secN) return NULL;
  const SecLinha *l0 = &secItem[0], *lf = l0;
  for (int k = 0; k < secN; k++) if (secItem[k].id == foco && foco >= 0) lf = &secItem[k];
  HubPeca *p;
  switch (subModo) {
    case SUB_CONTA_STATUS: return hubCenaTempos();
    case SUB_CONTA_EXPORT: return hubCenaFechado(i18n("Credenciais ocultas"), 0);
    case SUB_FONTES_SERVICOS: case SUB_FONTES_SERVICO_ADD: case SUB_FONTES_SERVICO_DET: {
      char nome[64];
      p = hubPeca(HP_ADDON);
      hubCenaAddon(p, "aiostreams", "debrid");
      if (subModo == SUB_FONTES_SERVICO_DET) {
        p->est = !l0->on;
        hubNomeServicoExibicao(l0->grupo ? l0->grupo : "", nome, sizeof nome);
        hubPecaItem(p, nome, NULL, 0, 1);
        return p;
      }
      for (int k = 0; k < secN && p->n < 3; k++) {
        const SecLinha *e = k ? &secItem[k - (&secItem[k] <= lf)] : lf;   /* a em foco primeiro, depois a ordem da lista */
        if (e->id < 0 || (e->tipo == SV_SELO && !e->on)) continue;
        hubNomeServicoExibicao(e->nome, nome, sizeof nome);
        hubPecaItem(p, nome[0] ? nome : e->nome, NULL, 0, 1);
      }
      if (!p->n) hubPecaItem(p, i18n("Esta TV"), NULL, 0, 1);
      return p;
    }
    case SUB_FONTES_PRESETS: case SUB_FONTES_PRESET_DET: {
      const char *nm = subModo == SUB_FONTES_PRESETS ? lf->nome : l0->grupo ? l0->grupo : l0->nome;
      int on = subModo == SUB_FONTES_PRESETS ? lf->tipo != SV_SELO || lf->on : l0->on;
      p = hubPeca(HP_ADDON);
      hubCenaAddon(p, nm, NULL);
      p->est = !on;
      for (int i = 0; i < snap.servicos && p->n < 3; i++) if (snap.servico[i].ativo) hubPecaItem(p, snap.servico[i].nome, NULL, 0, 1);
      if (!p->n) hubPecaItem(p, i18n("Esta TV"), NULL, 0, 1);
      return p;
    }
    case SUB_FONTES_MARKETPLACE:
      return !editState.statusCat || !editState.statusCat->loaded ? hubPeca(HP_FALHA) : NULL;
    case SUB_FILTROS_BUCKET: {
      int falas = 0;
      p = hubPeca(HP_IDIOMAS);
      for (int k = 0; k < secN; k++) if (hubpeca_fala(secItem[k].nome)) {
        falas++;
        if (secItem[k].on && p->n < 5) hubPecaItem(p, secItem[k].nome, i18n(valorRegra(secItem[k].nome)), 0, 1);
      }
      if (falas >= 3) return p;
      return hubCenaFiltro(subBucket == 0 || subBucket == 2);
    }
    case SUB_FILTROS_LISTAS: case SUB_FILTROS_LIMITES: case SUB_FILTROS_REGRAS_BOOL: case SUB_FILTROS_ORDEM: case SUB_FILTROS_ORDEM_ADD:
    case SUB_AV_SEL_SYNC:
      return hubCenaFiltro(editState.cachedExcludeUncached == 1);
    case SUB_AV_SYNC_LIST:
      if (subGrupo < 100) return hubCenaFiltro(editState.cachedExcludeUncached == 1);
      /* fallthrough */
    case SUB_FILTROS_PROXY:
      p = hubPeca(HP_PROXY);
      snprintf(p->t1, sizeof p->t1, "%.*s", (int)sizeof p->t1 - 1, subModo == SUB_FILTROS_PROXY && secN > 1 ? secItem[1].sub : "Proxy");
      p->est = l0->ic && !strcmp(l0->ic, "aj_lock");
      for (int i = 0; i < snap.servicos && p->n < 3; i++) if (snap.servico[i].ativo) hubPecaItem(p, snap.servico[i].nome, NULL, 0, 1);
      if (!p->n) hubPecaItem(p, i18n("Todos"), NULL, 0, 1);
      return p;
    case SUB_FONTES_POSTERS: case SUB_CATALOGOS_REMOTOS: case SUB_CATALOGOS_MODS: case SUB_CATALOGOS_MERGED:
      if (subModo != SUB_FONTES_POSTERS) return hubCenaLinhas();
      p = hubPeca(HP_CATALOGOS);
      hubCenaCompletar(p);
      return p->n ? p : NULL;
    case SUB_CATALOGOS_MOD_DET: case SUB_CATALOGOS_MERGED_DET:
      p = hubPeca(HP_CATALOGOS);
      hubPecaItem(p, l0->grupo ? l0->grupo : l0->nome, NULL, 1.0f, l0->on);
      p->foco = 0;
      hubCenaCompletar(p);
      return p;
    case SUB_CATALOGOS_FORMATTER: return hubCenaFiltro(0);
    case SUB_AV_GROUPS: case SUB_AV_GROUP_DET: return hubCenaFontes(NULL, 0, 0);
    case SUB_AV_PLAYBACK: { int64_t ms = 0; editReadInt64("failover.timeout", &ms, 0); return hubCenaFailover(ms); }
    case SUB_AV_VARIANTS: case SUB_AV_VARIANT_DET: case SUB_AV_PROFILES_CLIENTS: case SUB_AV_WATCHSTATE:
      return hubCenaRascunho(editState.cachedPendingCount, !editState.cachedPendingCount && snap.valida);
    case SUB_AV_ANALYTICS: return hubCenaHistorico();
    default: return NULL;
  }
}
/* Estatisticas: o tempo de cada etapa da evidencia em foco ou, sem etapas, o de cada fonte. */
static const HubPeca *hubCenaEvidencia(int sel) {
  HubPeca *p = hubPeca(HP_SAUDE);
  const AioEvidencia *e = &snap.evidencia[sel];
  int tem = 0;
  snprintf(p->t1, sizeof p->t1, "%s · ms", hubFrase(i18n("TEMPO DE RESPOSTA")));
  if (e->points > 1) for (int i = 0; i < e->points && p->n < 8; i++) {
    tem += e->point[i].ms > 0;
    hubPecaItem(p, e->point[i].label, NULL, e->point[i].ms > 0 ? (float)e->point[i].ms : 0.0f, e->point[i].error > 0 ? 2 : e->point[i].ms < 0 ? 3 : 0);
  }
  if (tem) return p;
  p->n = 0; memset(p->item, 0, sizeof p->item);
  int de = sel > 7 ? sel - 7 : 0;
  for (int i = de; i < snap.evidencias && p->n < 8; i++) {
    const AioEvidencia *v = &snap.evidencia[i];
    tem += v->elapsedMs > 0;
    hubPecaItem(p, v->titulo, NULL, v->elapsedMs > 0 ? (float)v->elapsedMs : 0.0f, v->erro || v->status == 3 ? 2 : v->status == 2 ? 1 : v->elapsedMs > 0 ? 0 : 3);
  }
  if (!tem) {   /* a instancia nao mediu: valem os tempos desta TV */
    HubPeca guarda = *p;
    const HubPeca *q = hubCenaTempos();
    if (q) return q;
    hubPz = guarda;
    p = &hubPz;
  }
  p->foco = sel - de;
  return p;
}
static void secoes(void) {
  Uint32 agora = SDL_GetTicks();
  if (hub2ResAtivo()) {
    hub2ResDesenhar(agora);
    return;
  }
  if (subModo == SUB_FONTES_MARKETPLACE && hub2MpAtivo()) {
    hub2MpDesenhar(agora);
    return;
  }
  secMoldura();
  if (hub3PickerAberto()) {
    hub3PickerDesenhar(agora);
    return;
  }
  if (hub3NntpAberto()) {
    hub3NntpDesenhar(agora);
    return;
  }
  char tmp[256];
  if (subModo != SUB_NENHUM) {
    subSecoes();
    if (entrada == 30) {
      float qx = secFX + NV_SP_FLOW00_INSET;
      float qw = secFW - 2 * NV_SP_FLOW00_INSET;
      celb_desenhar_em(CELB_TECLADO, (GfxRect){ qx, secFY + NV_SP_ITEMS, qw, INFINITY }, 1);
    }
    return;
  }
  if (pagina == CONTA) {
    int inst[64], ni = aioui_instancias(inst, 64);
    int multi = ni > 1 ? (ni > 64 ? 64 : ni) : 0;
    for (int k = 0; k < multi; k++) {
      char rotulo[128] = "";
      aioui_instancia_rotulo(inst[k], rotulo, sizeof rotulo);
      SecLinha *e = secAdd(k, i18n("INSTÂNCIAS INSTALADAS"), "aj_server", NULL,
                           rotulo[0] ? rotulo : "AIOStreams",
                           inst[k] == indice ? i18n("Selecionada") : i18n("Abrir painel"));
      e->tipo = SV_SELO; e->on = (inst[k] == indice);
      snprintf(e->val, sizeof e->val, "%s", i18n(e->on ? "Ativado" : "Desligado"));
    }
    int baseId = multi;
    secAdd(baseId+0, i18n("CONTA E INSTÂNCIA"), "aj_smartphone", NULL,
           i18n("Entrar ou criar conta"), identidade.origin[0] ? identidade.origin : host)->tipo = SV_SETA;
    secAdd(baseId+1, i18n("CONTA E INSTÂNCIA"), "aj_plus", NULL,
           i18n("Criar nova configuração"),
           !hubReadOnlyWgt() ? i18n("Senha para a nova configuração") : i18n("Somente leitura no navegador da TV"))->tipo = SV_SETA;
    secAdd(baseId+2, i18n("CONTA E INSTÂNCIA"), "aj_log-out", NULL,
           i18n("Sair deste aparelho"),
           authMode != AIO_AUTH_NONE ? i18n("Credenciais em RAM") : i18n("Somente leitura"))->tipo = SV_SETA;
    char pendTxt[64]; snprintf(pendTxt, sizeof pendTxt, "%d", editState.cachedPendingCount);
    SecLinha *e3 = secAdd(baseId+3, i18n("RASCUNHO"), "aj_check", NULL, i18n("Revisar e aplicar"), i18n("Rascunho"));
    e3->tipo = SV_TEXTO; snprintf(e3->val, sizeof e3->val, "%s", pendTxt);
    int undoLeftMin = editUndoAvailable(agora) ? (int)((editState.undoExpiresMs - agora) / 60000u) + 1 : 0;
    char undoSub[96];
    if (undoLeftMin > 0) snprintf(undoSub, sizeof undoSub, "%d min", undoLeftMin);
    else snprintf(undoSub, sizeof undoSub, "%s", i18n("Indisponível"));
    secAdd(baseId+4, i18n("RASCUNHO"), "aj_rotate-cw", NULL, i18n("Desfazer última gravação"), undoSub)->tipo = SV_SETA;
    secAdd(baseId+5, i18n("RASCUNHO"), "aj_trash-2", NULL, i18n("Descartar rascunho"), i18n("Rascunho"))->tipo = SV_SETA;
    secAdd(baseId+6, i18n("IDENTIDADE"), "aj_link", NULL, i18n("URL da instância"), identidade.has_subpath ? apiBase : host)->tipo = SV_SETA;
    char stSub[128];
    if (editState.statusCat && editState.statusCat->loaded)
      snprintf(stSub, sizeof stSub, "%s · %d %s · %d %s",
               editState.statusCat->version[0] ? editState.statusCat->version : "OK",
               editState.statusCat->nPresets, i18n("Add-ons"),
               editState.statusCat->nServices, i18n("Serviços"));
    else snprintf(stSub, sizeof stSub, "%s", i18n("Manifesto · Status da instância"));
    secAdd(baseId+7, i18n("IDENTIDADE"), "aj_server", NULL, i18n("Status e capacidades"), stSub)->tipo = SV_SETA;
    secAdd(baseId+8, i18n("IDENTIDADE"), "aj_lock", NULL, i18n("Resumo mascarado e parentConfig"),
           editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)") : i18n("Credenciais ocultas"))->tipo = SV_SETA;
    {
      int savedPerg = hubPerguntaOpen;
      if (hub4PairAtivo()) hubPerguntaOpen = 1;
      secLista(976.0f + HUB_PE);
      hubPerguntaOpen = savedPerg;
    }
    if (hub4PairAtivo()) {
      hub4PairDesenharInspetor(secFX, HUB_ISLAND_Y, secFW, HUB_ISLAND_H, agora);
    } else {
      const char *st = !snap.valida ? i18n("Indisponível") : snap.configurada ? i18n("Conectado") : i18n("Só streams");
      const float *cor = !snap.valida ? aioErr : snap.configurada ? aioOk : aioWarn;
      secCena(hubCenaRascunho(editState.cachedPendingCount, !editState.cachedPendingCount && snap.valida));
      secTopo(i18n("Conta e instância"), st, cor, 0,
              hubReadOnlyWgt()
                ? i18n("Edição autenticada indisponível neste transporte (.wgt).")
                : i18n("Credenciais ficam apenas em RAM."));
      secFato(i18n("Instância"), host[0] ? host : "—", NULL);
      if (identidade.has_subpath) secFato(i18n("Subpath"), apiBase, NULL);
      if (identidade.variant[0]) secFato(i18n("Variante"), identidade.variant, NULL);
      secFato(i18n("Sessão"),
              authMode == AIO_AUTH_SESSION ? i18n("Cookie em RAM")
              : authMode == AIO_AUTH_BASIC ? i18n("Basic em RAM")
              : i18n("Somente leitura"), NULL);
      secBotoesFatos(nLinhas()-2, nLinhas()-1);
    }
  } else if (pagina == CATALOGOS) {
    int filmes = 0;
    for (int i = 0; i < snap.catalogos; i++) {
      int serie = !strcmp(snap.catalogo[i].tipo, "series");
      filmes += !strcmp(snap.catalogo[i].tipo, "movie");
      SecLinha *e = secAdd(i, i18n("NA HOME"), serie ? "aj_tv" : (strstr(snap.catalogo[i].id, "kitsu") || strstr(snap.catalogo[i].tipo, "anime")) ? "aj_sparkles" : "aj_film", NULL, snap.catalogo[i].nome, NULL);
      if (i == 0) e->grupoR = i18n("ordem");
      e->arg = i; e->preenche = catalogoPreenche;
    }
    int cleanOn = editState.cachedCleanResults >= 0 ? editState.cachedCleanResults : 0;
    SecLinha *ec = secAdd(snap.catalogos, i18n("FORMATO"), "aj_file-text", NULL,
                          i18n("Formato compacto de resultados"), NULL);
    ec->tipo = SV_SELO; ec->on = cleanOn;
    snprintf(ec->val, sizeof ec->val, "%s", i18n(cleanOn ? "Ativado" : "Desligado"));
    secLista(976.0f + HUB_PE);
    const char *focusTitle = (foco >= 0 && foco < snap.catalogos) ? snap.catalogo[foco].nome : i18n("Catálogos");
    int shown = (foco >= 0 && foco < snap.catalogos) ? hubCatalogoVisivel(foco) : 0;
    if (snap.catalogos > 0) {
      HubPeca *p = hubPeca(HP_CATALOGOS);
      int sel = foco >= 0 && foco < snap.catalogos ? foco : -1, de = sel - 2;
      if (de > snap.catalogos - 4) de = snap.catalogos - 4;
      if (de < 0) de = 0;
      for (int i = de; i < snap.catalogos && i < de + 4; i++) hubPecaItem(p, snap.catalogo[i].nome, NULL, (float)(i + 1), hubCatalogoVisivel(i));
      p->foco = sel < 0 ? -1 : sel - de;
      secCena(p);
    }
    secTopo(focusTitle, NULL, NULL, 0,
            i18n(shown ? "Visível na Home desta configuração. CH+ e CH− mudam a ordem." : "Oculto na Home desta configuração. CH+ e CH− mudam a ordem."));
    char n[32];
    snprintf(n, sizeof n, "%d", snap.catalogTotal ? snap.catalogTotal : snap.catalogos); secFato(i18n("Publicados"), n, NULL);
    snprintf(n, sizeof n, "%d", snap.catalogOmitted); secFato(i18n("Indisponíveis"), n, NULL);
    snprintf(n, sizeof n, "%d", filmes); secFato(i18n("Filmes"), n, NULL);
    snprintf(n, sizeof n, "%d", snap.catalogos - filmes); secFato(i18n("Séries"), n, NULL);
    const int ids[] = {snap.catalogos+1, snap.catalogos+2, snap.catalogos+3, snap.catalogos+4};
    const char *icAct[] = {"aj_globe", "aj_folders", "aj_type", editState.cachedPendingCount > 0 ? "aj_check" : "aj_smartphone"};
    const char *nomes[] = {i18n("Catálogos remotos"), i18n("Modificações e mesclados"), i18n("Formatador e prévia"), i18n(editState.cachedPendingCount>0 ? "Revisar e aplicar" : "Gerenciar no celular")};
    secAcoes(ids, nomes, icAct, 4);
  } else if (pagina == FONTES) {
    if (hubFontesFechada()) {
      float cx = secL + secLW * 0.5f;
      gfx_icone((GfxRect){cx - 22.0f, 344.0f, 44.0f, 44.0f}, "aj_search", 1, 1, 1, 0.55f);
      hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n("Configuração fechada"), cx, 412.0f, secLW - 120.0f, NV_C_TEXT_PRIMARY, 1.0f);
      hubTxtCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Conecte pelo celular para ver add-ons e serviços."), cx, 454.0f, secLW - 120.0f, NV_C_GLASS_MUT, 1.0f);
      TxtEstilo bpEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
      float btnW = largura(bpEst, i18n("Conectar pelo celular")) + 76.0f;
      hubPillButton(0, i18n("Conectar pelo celular"), "aj_smartphone", cx - btnW * 0.5f, 512.0f, 56.0f, 1, focoDe(0, 0), 1.0f, 1);
      secCena(hubCenaFechado(i18n("Add-ons e serviços"), 0));
      secTopo(i18n("Add-ons e serviços"), NULL, NULL, 0, i18n("Sem UUID e senha, o Hub só lê o manifesto público."));
      char mVal[64];
      if (snap.ms[0] > 0) {
        char msB[32]; hubFormatMs(snap.ms[0], msB, sizeof msB);
        snprintf(mVal, sizeof mVal, "OK · %s", msB);
      } else {
        snprintf(mVal, sizeof mVal, "OK");
      }
      secFato(i18n("Manifesto"), mVal, NULL);
      secFato(i18n("Configuração"), i18n("Fechada"), NULL);
      return;
    }
    int row = 0, emCache = 0, semCache = 0, httpDireto = 0;
    const char *serv = serviceAtivo();
    for (int i = 0; i < snap.resultados; i++) {
      emCache += snap.resultado[i].cache == 1; semCache += snap.resultado[i].cache == 0;
      httpDireto += !strcmp(snap.resultado[i].tipo, "HTTP") && snap.resultado[i].cache < 0;
    }
    int nonLeg = 0; for (int i = 0; i < snap.addons; i++) if (!snap.addon[i].legenda) nonLeg++;
    int visSvc = hubFontesServicosVisiveis();
    char addGrp[24], svcGrp[24];
    snprintf(addGrp, sizeof addGrp, "%d", nonLeg);
    snprintf(svcGrp, sizeof svcGrp, "%d", visSvc + 2);
    int firstAddon = 1, firstSvc = 1;
    for (int i = 0; i < snap.addons + snap.servicos; i++) {
      int addon = i < snap.addons;
      AioItem *item = addon ? &snap.addon[i] : &snap.servico[i - snap.addons];
      if (addon && item->legenda) continue;
      if (!addon && !strcasecmp(item->nome, "Usenet")) continue;
      int act = (addon && i < AIO_MAX && editState.cachedPresetActive[i] >= 0) ? editState.cachedPresetActive[i] : item->ativo;
      int total = 0, cached = 0, uncached = 0;
      for (int k = 0; k < snap.resultados; k++) if (!strcmp(snap.resultado[k].provedor, item->nome)) {
        total++; cached += snap.resultado[k].cache == 1; uncached += snap.resultado[k].cache == 0;
      }
      if (total && serv && cached) snprintf(tmp, sizeof tmp, uncached ? i18n("stream · %d em cache / %d sem cache") : i18n("stream · %d em cache"), cached, uncached);
      else if (total) snprintf(tmp, sizeof tmp, "%s", i18n("HTTP direto · Cache não se aplica"));
      else snprintf(tmp, sizeof tmp, "%s", addon ? i18n(act ? "Ativado" : "Desativado") : i18n("Cota e assinatura não informadas"));
      SecLinha *e = secAdd(row++, i18n(addon ? "ADD-ONS" : "SERVIÇOS"), NULL, item->nome, item->nome, tmp);
      if (addon && firstAddon) { e->grupoR = addGrp; firstAddon = 0; }
      if (!addon && firstSvc) { e->grupoR = svcGrp; firstSvc = 0; }
      e->tipo = SV_SELO; e->on = act; snprintf(e->val, sizeof e->val, "%s", i18n(act ? "Ativado" : "Desligado"));
    }
    int p2p = ajustes_p2p_ligado();
    SecLinha *e = secAdd(row, i18n("SERVIÇOS"), "aj_layers", NULL, i18n("P2P / torrents"), i18n(p2p ? "Política local Nuvio: ligado" : "Política local Nuvio: desligado"));
    if (firstSvc) { e->grupoR = svcGrp; firstSvc = 0; }
    e->tipo = SV_SELO; e->on = p2p; snprintf(e->val, sizeof e->val, "%s", i18n(p2p ? "Ligado" : "Desligado"));
    e = secAdd(row+1, i18n("SERVIÇOS"), "aj_book-open", NULL, i18n("Usenet"),
             (editState.cachedUsenetDiag.status != AIO_USENET_NONE && editState.cachedUsenetDiag.summary[0])
               ? editState.cachedUsenetDiag.summary : i18n("Compatível · Não configurado"));
    e->tipo = SV_SETA;
    if (editState.cachedUsenetDiag.status == AIO_USENET_BRIDGE_OK) { e->ponto = 1; snprintf(e->val, sizeof e->val, "OK"); }
    else if (editState.cachedUsenetDiag.status == AIO_USENET_UNCERTAIN) { e->ponto = 4; snprintf(e->val, sizeof e->val, "%s", i18n("Aviso")); }
    else if (editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE) { e->ponto = 2; snprintf(e->val, sizeof e->val, "%s", i18n("Falha")); }
    char svcSub[96], postSub[96], preSub[96], mpSub[96];
    snprintf(svcSub, sizeof svcSub, "%d %s · %s", editArrCount("services"), i18n("Serviços"), i18n("Credenciais ocultas"));
    secAdd(row+2, i18n("EDITOR NATIVO"), "aj_database", NULL, i18n("Serviços e credenciais"), svcSub)->tipo = SV_SETA;
    editReadStr("posterService", postSub, sizeof postSub, "none");
    secAdd(row+3, i18n("EDITOR NATIVO"), "aj_film", NULL, i18n("Pôsteres (RPDB / Top Poster)"), postSub)->tipo = SV_SETA;
    snprintf(preSub, sizeof preSub, "%d %s", editArrCount("presets"), i18n("Add-ons"));
    secAdd(row+4, i18n("EDITOR NATIVO"), "aj_puzzle", NULL, i18n("Configurar add-ons"), preSub)->tipo = SV_SETA;
    int mpN = editState.statusCat ? editState.statusCat->nPresets : 0;
    snprintf(mpSub, sizeof mpSub, "%d %s", mpN, i18n("disponíveis"));
    secAdd(row+5, i18n("EDITOR NATIVO"), "aj_plus", NULL, i18n("Adicionar do Marketplace"), mpSub)->tipo = SV_SETA;
    secAdd(row+6, i18n("EDITOR NATIVO"), "aj_link", NULL, i18n("Add-on personalizado (URL)"), i18n("Cole pelo celular. O link pessoal permanece oculto."))->tipo = SV_SETA;
    secLista(976.0f + HUB_PE);
    if (entrada == 30) {
      celb_desenhar_em(CELB_TECLADO, (GfxRect){secFX + NV_SP_FLOW00_INSET, secFY, secFW - 2 * NV_SP_FLOW00_INSET, INFINITY}, 1);
    } else {
      int selAddonIdx = (foco >= 0 && foco < nonLeg) ? hubFontesAddonRealIdx(foco) : -1;
      const char *focName = selAddonIdx >= 0 ? snap.addon[selAddonIdx].nome : (serv ? serv : i18n("Add-ons e serviços"));
      const char *focDesc = selAddonIdx >= 0
        ? i18n("Ligar ou desligar vale só para esta configuração. A mudança entra no rascunho.")
        : i18n("Debrid por torrent usa HTTPS. A regra local não altera restrições da instância.");
      if (selAddonIdx >= 0) {   /* a cena conta o add-on em foco, e nao a consulta inteira */
        emCache = semCache = httpDireto = 0;
        for (int i = 0; i < snap.resultados; i++) if (!strcmp(snap.resultado[i].provedor, focName)) {
          emCache += snap.resultado[i].cache == 1; semCache += snap.resultado[i].cache == 0;
          httpDireto += !strcmp(snap.resultado[i].tipo, "HTTP") && snap.resultado[i].cache < 0;
        }
      }
      secCena(hubCenaFontes(selAddonIdx >= 0 ? focName : NULL, emCache, semCache));
      secTopo(focName, NULL, NULL, 0, focDesc);
      char n[32];
      snprintf(n, sizeof n, "%d", httpDireto); secFato(i18n("HTTP direto"), n, NULL);
      if (selAddonIdx >= 0) {
        snprintf(n, sizeof n, i18n("%d de %d"), foco + 1, nonLeg);
        secFato(i18n("Posição"), n, NULL);
      }
      const int ids[] = {row+7, row+8};
      const char *nm[] = {i18n("Inspecionar título"), i18n(editState.cachedPendingCount>0 ? "Revisar e aplicar" : "Serviços no celular")};
      const char *ic[] = {"aj_search", editState.cachedPendingCount > 0 ? "aj_check" : "aj_smartphone"};
      secAcoes(ids, nm, ic, 2);
    }
  } else if (pagina == LINKS) {
    int row = 0;
    for (int i = 0; i < snap.resultados; i++) if (linkVisivel(i)) {
      SecLinha *e = secAdd(row++, NULL, "aj_smartphone", NULL, snap.resultado[i].nome[0]?snap.resultado[i].nome:i18n(snap.resultado[i].tipo), NULL);
      if (linkSelecionado == i) {
        e->tipo = SV_TEXTO; snprintf(e->val, sizeof e->val, "%s", i18n("QR aberto"));
      } else {
        e->tipo = SV_SETA; snprintf(e->val, sizeof e->val, "%s", i18n("Abrir no celular"));
      }
    }
    SecLinha *e = secAdd(row, NULL, "aj_link", NULL, i18n("Link de instalação"), NULL);
    if (linkInstQr) {
      e->tipo = SV_TEXTO; snprintf(e->val, sizeof e->val, "%s", i18n("QR aberto"));
    } else {
      e->tipo = SV_SETA; snprintf(e->val, sizeof e->val, "%s", i18n("Abrir no celular"));
    }
    secLista(976.0f + HUB_PE);
    if (linkInstQr) {
      float qx = secCenaQr(celular_url(), 198.0f), qw = secFX + secFW - HUB_INSP_PAD - 24.0f - qx;
      gfx_icone((GfxRect){qx, 254.0f, 20.0f, 20.0f}, "aj_lock", 1, 1, 1, 0.72f);
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Credenciais ocultas"), qx + 30.0f, 250.0f, qw - 30.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      char dom[128], redUrl[224]; hubHostCurto(host[0] ? host : hosts[hostIdx], dom, sizeof dom);
      snprintf(redUrl, sizeof redUrl, "%s/stremio/.../manifest.json", dom);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), redUrl, qx, 288.0f, qw, NV_C_GLASS_MUT, 1.0f, 0);
      secTopo(i18n("Link de instalação"), NULL, NULL, 0, i18n("Abra no celular para instalar esta configuração em outro app. As credenciais ficam ocultas na tela."));
    } else if (linkSelecionado >= 0 && linkSelecionado < snap.resultados) {
      const AioResultado *lr = &snap.resultado[linkSelecionado];
      const char *lt = lr->nome[0] ? lr->nome : i18n(lr->tipo);
      float qx = secCenaQr(celular_url(), 198.0f), qw = secFX + secFW - HUB_INSP_PAD - 24.0f - qx;
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Abrir no celular"), qx, 250.0f, qw, NV_C_TEXT_PRIMARY, 1.0f, 0);
      if (lr->tipo[0]) hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), i18n(lr->tipo), qx, 288.0f, qw, NV_C_GLASS_MUT, 1.0f, 0);
      secTopo(lt, NULL, NULL, 0, i18n("Links externos, YouTube e NZB não são vídeos HTTP reproduzíveis. Abra e gerencie pelo celular."));
    } else {
      secTopo(i18n("No celular"), NULL, NULL, 0, i18n("Links externos, YouTube e NZB não são vídeos HTTP reproduzíveis. Abra e gerencie pelo celular."));
    }
  } else if (pagina == LEGENDAS) {
    float px = secL + 36.0f;
    for (int i = 0; i < snap.addons && px < secL + secLW - 120.0f; i++) {
      if (!snap.addon[i].legenda) continue;
      px += hubSelo(px, 240.0f, snap.addon[i].nome, NV_C_PRESSURE_OK, snap.addon[i].ativo, snap.addon[i].ativo ? NV_C_TEXT_PRIMARY : NV_C_TEXT_MUTED, hubChipTok(), 1.0f, 0, 1) + 8.0f;
    }
    for (int i = 0; i < snap.legendas; i++) {
      snprintf(tmp, sizeof tmp, "%s: %s · SDH: %s", i18n("Forçada"), snap.legenda[i].forcada<0?i18n("não"):snap.legenda[i].forcada?i18n("sim"):i18n("não"), snap.legenda[i].sdh<0?i18n("não"):snap.legenda[i].sdh?i18n("sim"):i18n("não"));
      SecLinha *el = secAdd(i, i18n("FAIXAS"), "aj_captions", NULL, i18n(ling_nome(snap.legenda[i].idioma)), tmp);
      el->tipo = SV_TEXTO;
      snprintf(el->val, sizeof el->val, "%s", i == 0 ? i18n("Principal") : i == 1 ? i18n("Secundária") : "—");
    }
    secLista(976.0f + HUB_PE);
    if (!snap.legendas) bloco(i18n("Não informado"), secL + 36.0f, 310.0f, secLW - 72.0f, 2);
    int legSel = foco;
    const char *focLeg = (legSel >= 0 && legSel < snap.legendas) ? i18n(ling_nome(snap.legenda[legSel].idioma)) : i18n("Legendas");
    {
      const char *cod[2] = {ling_legenda(), ling_legenda2()};
      HubPeca *p = hubPeca(HP_LEGENDA);
      for (int i = 0; i < 2; i++) if (cod[i] && cod[i][0]) hubPecaItem(p, cod[i], i18n(ling_nome(cod[i])), 0, 1);
      if (p->n) secCena(p);
    }
    secTopo(focLeg, NULL, NULL, 0, i18n("Primeira faixa procurada. Se faltar, o Nuvio tenta a secundária."));
    secFato(i18n("Principal"), ling_legenda()[0]?i18n(ling_nome(ling_legenda())):i18n("Não informado"), NULL);
    secFato(i18n("Secundária"), ling_legenda2()[0]?i18n(ling_nome(ling_legenda2())):i18n("Não informado"), NULL);
  } else if (pagina == FILTROS && regraSelecionada >= 0) {
    int row = 0;
    for (int i = 0; i < snap.detalhes; i++) if (regraPertence(&snap.detalhe[i])) {
      const AioRegra *r = &snap.detalhe[i];
      SecLinha *er = secAdd(row++, i18n(gruposNome[regraSelecionada]), NULL, NULL, regraNome(r), !strcmp(r->valor, "hidden") ? i18n("Oculto") : valorRegra(r->valor));
      er->tipo = SV_SETA;
    }
    int ids[] = {row, row + 1}; const char *nomes[] = {i18n("Editar nativamente"), i18n(editState.cachedPendingCount>0 ? "Revisar e aplicar" : "Restaurar padrão do grupo")};
    float fim = secBotoes(ids, nomes, 2);
    secLista(fim);
    if (!row) bloco(i18n("Não informado"), secL+40, 300, secLW-80, 2);
    snprintf(tmp, sizeof tmp, "%d", row);
    secTopo(i18n(gruposNome[regraSelecionada]), tmp, NULL, 1, i18n("Toque em Editar nativamente para configurar neste aparelho."));
    if (fontefalha_filtro_ativo()) secFato(i18n("Filtro local Nuvio"), i18n("Ativo (sobrepõe)"), aioWarn);
    if (snap.detalhesOmitidos) { snprintf(tmp, sizeof tmp, i18n("Ocultos · %d"), snap.detalhesOmitidos); secTexto(tmp, secFY, 1); }
  } else if (pagina == FILTROS) {
    if (fontefalha_filtro_ativo()) {
      SecLinha *av = secAdd(-1, NULL, "aj_triangle-alert", NULL, i18n("Filtro local do Nuvio ativo"),
                            i18n("Os filtros VOD desta TV também se aplicam"));
      av->tipo = SV_AVISO; av->h = 68.0f;
    }
    int exUncKnown = editState.cachedExcludeUncached >= 0 ? editState.cachedExcludeUncached : snap.regraUncached;
    int exUnc = exUncKnown == 1;
    SecLinha *eu = secAdd(0, NULL, "aj_sliders-horizontal", NULL,
                          i18n("Excluir resultados fora de cache"), i18n("Ativado · Desativado · Não informado"));
    eu->tipo = SV_TEXTO; eu->h = 76.0f;
    snprintf(eu->val, sizeof eu->val, "%s",
             exUncKnown < 0 ? i18n("Não informado") : i18n(exUnc ? "Ativado" : "Desligado"));
    static const char *const ic[] = {"aj_monitor","aj_gauge","aj_languages","aj_database","aj_users","aj_type","aj_list-ordered","aj_file-text","aj_network","aj_settings-2"};
    for (int i = 0; i < 10; i++) {
      int saved = regraSelecionada, count = 0; regraSelecionada = i;
      for (int k = 0; k < snap.detalhes; k++) if (regraPertence(&snap.detalhe[k])) count++;
      regraSelecionada = saved;
      snprintf(tmp, sizeof tmp, i18n("%d campos informados · somente leitura"), count);
      SecLinha *e = secAdd(i + 1, i18n("REGRAS"), ic[i], NULL, i18n(gruposNome[i]), snap.configurada && !soManifesto ? tmp : i18n("Conecte a configuração para ver esta regra"));
      if (i == 0) e->grupoR = i18n("10 grupos");
      e->tipo = SV_SETA;
    }
    SecLinha *lv = secAdd(11, i18n("REDE"), "aj_gauge", NULL, i18n("Preparar para rede fraca"),
                          i18n("Mantém fontes leves com som 5.1 na lista"));
    lv->tipo = SV_TEXTO; lv->h = 76.0f;
    snprintf(lv->val, sizeof lv->val, "%s", leveEstado());
    secLista(976.0f + HUB_PE);
    secCena(hubCenaFiltro(exUnc));
    if (foco == 11)
      secTopo(i18n("Preparar para rede fraca"), NULL, NULL, 0,
              i18n("Guarda fontes leves para quando a rede cair e copia a chave do debrid para esta TV. Você vê o que muda antes."));
    else
      secTopo(foco >= 1 && foco <= 10 ? i18n(gruposNome[foco - 1]) : i18n("Excluir fora de cache"), NULL, NULL, 0,
              foco >= 1 && foco <= 10 ? i18n("Toque em Editar nativamente para configurar neste aparelho.") :
              i18n("Ativado: só aparecem fontes já em cache no debrid. Não informado: vale o padrão da instância."));
    char n[16], rp[32];
    snprintf(n, sizeof n, "%d", snap.detalhes); secFato(i18n("Filtros"), n, NULL);
    snprintf(rp, sizeof rp, "%d", editState.cachedPendingCount);
    secFato(i18n("Rascunho"), editState.cachedPendingCount > 0 ? rp : i18n("Nada pendente"), NULL);
    snprintf(n, sizeof n, "%d", snap.detalhesOmitidos); secFato(i18n("Ocultos"), n, NULL);
  } else if (pagina == SAUDE) {
    int cooldown = rateMaxActive(apiBase[0]?apiBase:host, agora);
    if (cooldown > 0) {
      SecLinha *c0 = secAdd(0, NULL, "aj_clock", NULL, i18n("Aguarde antes de tentar de novo"), i18n("Cancelar espera"));
      c0->tipo = SV_TEXTO; snprintf(c0->val, sizeof c0->val, "%d s", cooldown);
    } else {
      SecLinha *c0 = secAdd(0, NULL, "aj_rotate-cw", NULL, i18n("Atualizar"), NULL);
      c0->tipo = SV_SETA;
    }
    SecLinha *cht_top = secAdd(1, NULL, "aj_shield-check", NULL, i18n("Saúde do Usenet"),
                               (editState.healthResult && editState.healthResult->failed > 0)
                                 ? i18n("1 falha no último teste")
                                 : i18n("Verificar disponibilidade sob demanda"));
    cht_top->tipo = SV_SETA;
    cht_top->ponto = editState.healthResult ? (editState.healthResult->failed > 0 ? 2 : 1) : 0;
    const char *names[] = {i18n("Manifesto"), i18n("Status da instância"), i18n("Configuração"), i18n("Consulta de fontes"), i18n("Legendas"), i18n("Inspeção do título")};
    int mx = 1, falhas = 0, lento = 0;
    for (int i = 0; i < 6; i++) {
      if (saudeSemAcesso(i)) continue;
      if (snap.ms[i] > mx) mx = snap.ms[i];
      falhas += snap.http[i] >= 400;
      lento += snap.ms[i] >= 2000;
    }
    for (int i = 0; i < 6; i++) {
      SecLinha *e = secAdd(-1, i18n("TEMPO DE RESPOSTA"), NULL, NULL, names[i], NULL);
      int ok = snap.http[i] >= 200 && snap.http[i] < 400;
      int vazio = !snap.http[i] || saudeSemAcesso(i);
      e->ponto = vazio ? 3 : (!ok || snap.ms[i] >= 2000) ? 2 : snap.ms[i] >= 500 ? 4 : 1;
      e->tipo = SV_BARRA; e->on = ok;
      e->frac = !vazio ? anim_clamp((float)snap.ms[i] / mx, 0, 1) : 0;
      if (!vazio) hubFormatMs(snap.ms[i], e->val, sizeof e->val);
    }
    secAdd(2, i18n("INSPEÇÃO DO TÍTULO"), "aj_search", NULL, i18n("Buscar título"), buscaTermo[0] ? buscaTermo : i18n("Digite o nome do filme ou série"))->tipo = SV_SETA;
    secAdd(3, i18n("INSPEÇÃO DO TÍTULO"), "aj_funnel", NULL, i18n("Inspecionar título"), alvo[0] ? alvo : i18n("Escolha um título para consultar as fontes"))->tipo = SV_SETA;
    for (int k = 0; k < histCount && k < 10; k++) {
      AddonAioRequest *h = &histCache[k];
      char hTitle[128], hSub[160];
      snprintf(hTitle, sizeof hTitle, "#%d · HTTP %d · %lu ms", k + 1, h->http, h->clientMs);
      snprintf(hSub, sizeof hSub, "%d %s · %d %s · %d %s", h->statistics, i18n("Estatísticas"), h->errors, i18n("Erros"), h->playable, i18n("Fontes"));
      secAdd(4 + k, i18n("HISTÓRICO"), "aj_activity", NULL, hTitle, hSub)->tipo = SV_SETA;
    }
    secLista(976.0f + HUB_PE);
    int usenetWarn = (editState.healthResult && editState.healthResult->failed > 0) ||
                     editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE ||
                     editState.cachedUsenetDiag.status == AIO_USENET_UNCERTAIN;
    int estado = !snap.valida ? 2 : (falhas || cooldown > 0 || lento > 0 || usenetWarn) ? 1 : 0;
    const float *cor = estado == 2 ? aioErr : estado == 1 ? aioWarn : aioOk;
    { const HubPeca *p = hubCenaHistorico(); if (p) secCena(p); }
    secTopo(i18n("Diagnóstico"), cooldown > 0 ? "HTTP 429" : i18n(estado == 2 ? "Indisponível" : estado == 1 ? "Atenção" : "Saudável"), NULL, 0,
            i18n(estado == 1 ? "A instância responde, mas um endpoint passou de 2 s ou houve falha." : "Cota restante não informada. Nenhuma sondagem de reprodução."));
    secFato(i18n("Estado"), i18n(estado == 2 ? "Indisponível" : estado == 1 ? "Atenção" : "Saudável"), cor);
    const char *verS = snap.versaoInstancia[0] ? snap.versaoInstancia : snap.versao;
    snprintf(tmp, sizeof tmp, "%s%s%s", verS[0] ? verS : "—", snap.canal[0] ? " · " : "", snap.canal[0] ? snap.canal : "");
    secFato(i18n("Versão"), tmp, NULL);
    char n[48];
    if (snap.erros > 0) snprintf(n, sizeof n, "%d · HTTP 429", snap.erros);
    else snprintf(n, sizeof n, "%d", snap.erros < 0 ? 0 : snap.erros);
    secFato(i18n("Erros (24 h)"), n, snap.erros > 0 ? aioErr : NULL);
    if (histCount > 0) { snprintf(n, sizeof n, "#1 HTTP %d · %lu ms", histCache[0].http, histCache[0].clientMs); secFato(i18n("Histórico"), n, NULL); }
    if (searchNeedsAuth) secFato(i18n("Consulta de fontes"), i18n("Exige autorização (HTTP 401)"), aioWarn);
  } else if (pagina == AVANCADO) {
    if (hubReadOnlyWgt()) {
      SecLinha *ro = secAdd(-1, NULL, "aj_lock", NULL, i18n("Modo somente leitura (.wgt)"),
                            i18n("Esta TV não envia edições autenticadas"));
      ro->tipo = SV_AVISO; ro->h = 68.0f;
    }
    char revN[32]; snprintf(revN, sizeof revN, "%d", editState.cachedPendingCount);
    int64_t foMs = 0; editReadInt64("failover.timeout", &foMs, 0);
    int foOn = editReadBool("failover.enabled", 0) || snap.proxyEnabled;
    SecLinha *r0 = secAdd(0, i18n("ALTERAÇÕES E SAÍDA"), "aj_shuffle", NULL, i18n("Failover e proxy"), NULL);
    r0->tipo = SV_SETA;
    if (foMs > 0) snprintf(r0->val, sizeof r0->val, "%lld ms", (long long)foMs);
    else snprintf(r0->val, sizeof r0->val, "%s", i18n(foOn ? "Ativado" : "Desligado"));
    SecLinha *r1 = secAdd(1, i18n("ALTERAÇÕES E SAÍDA"), "aj_layers", NULL, i18n("Templates da comunidade"), NULL);
    r1->tipo = SV_SETA;
    int tmplN = editState.communityList ? editState.communityList->count : snap.statusPresetCount;
    if (tmplN > 0) snprintf(r1->val, sizeof r1->val, "%d", tmplN);
    else snprintf(r1->val, sizeof r1->val, "%s", "—");
    int selCnt = 0;
    for (int i = 0; i < NUM_SEL_SYNC_SPECS; i++) selCnt += editArrCount(kSelSyncSpecs[i].path);
    SecLinha *r2 = secAdd(2, i18n("REGRAS AVANÇADAS"), "aj_sparkles", NULL, i18n("SEL, regex e sincronizadas"), NULL);
    r2->tipo = SV_SETA;
    if (selCnt == 1) snprintf(r2->val, sizeof r2->val, "%s", i18n("1 lista"));
    else snprintf(r2->val, sizeof r2->val, i18n("%d listas"), selCnt);
    int varN = editArrCount("variants") + (editState.hasParentConfig ? 1 : 0);
    SecLinha *r3 = secAdd(3, i18n("REGRAS AVANÇADAS"), "aj_git-branch", NULL, i18n("Variantes e parentConfig"), NULL);
    r3->tipo = SV_SETA;
    if (editState.variantSummary[0]) snprintf(r3->val, sizeof r3->val, "%s", editState.variantSummary);
    else if (varN > 0) snprintf(r3->val, sizeof r3->val, "%d", varN);
    else snprintf(r3->val, sizeof r3->val, "%s", "—");
    int agCnt = editArrCount("clientAgents");
    SecLinha *r4 = secAdd(4, i18n("ECOSSISTEMA"), "aj_users", NULL, i18n("Perfis e clientes"), NULL);
    r4->tipo = SV_SETA;
    if (agCnt == 1) snprintf(r4->val, sizeof r4->val, "%s", i18n("1 agente"));
    else if (agCnt > 1) snprintf(r4->val, sizeof r4->val, i18n("%d agentes"), agCnt);
    else snprintf(r4->val, sizeof r4->val, "%s", "—");
    secAdd(5, i18n("ALTERAÇÕES"), "aj_check", NULL, i18n("Revisar e aplicar"), revN)->tipo = SV_SETA;
    secAdd(6, i18n("ALTERAÇÕES"), "aj_rotate-ccw", NULL, i18n("Desfazer última gravação"), editUndoAvailable(agora) ? i18n("Disponível") : i18n("Indisponível"))->tipo = SV_SETA;
    secAdd(7, i18n("ATALHOS"), "aj_captions", NULL, i18n("Legendas"), NULL)->tipo = SV_SETA;
    secAdd(8, i18n("ATALHOS"), "aj_link", NULL, i18n("Links e QR"), NULL)->tipo = SV_SETA;
    secAdd(9, i18n("ECOSSISTEMA"), "aj_folders", NULL, i18n("Grupos"), NULL)->tipo = SV_SETA;
    secAdd(10, i18n("ECOSSISTEMA"), "aj_play", NULL, i18n("Reprodução"), NULL)->tipo = SV_SETA;
    secAdd(11, i18n("ECOSSISTEMA"), "aj_activity", NULL, i18n("Analytics e métricas"), NULL)->tipo = SV_SETA;
    secAdd(12, i18n("ECOSSISTEMA"), "aj_server", NULL, i18n("Watch-State e conciliação"), NULL)->tipo = SV_SETA;
    secAdd(13, i18n("ECOSSISTEMA"), "aj_smartphone", NULL, i18n("No celular"), NULL)->tipo = SV_SETA;
    secLista(976.0f + HUB_PE);
    if (hubReadOnlyWgt()) {
      HubPeca *p = hubPeca(HP_LEITURA);
      const int prox = editReadBool("proxy.enabled", 0) || snap.proxyEnabled, pre = editReadBool("precacheNextEpisode", 0);
      hubPecaItem(p, "Failover", foMs > 0 ? r0->val : i18n(foOn ? "Ligado" : "Desligado"), 0, foOn);
      hubPecaItem(p, "Proxy", i18n(prox ? "Ligado" : "Desligado"), 0, prox);
      hubPecaItem(p, i18n("Pré-carregar próximo episódio"), i18n(pre ? "Ligado" : "Desligado"), 0, pre);
      secCena(p);
    } else if (foco == 0) secCena(hubCenaFailover(foMs));
    else secCena(hubCenaRascunho(editState.cachedPendingCount, !editState.cachedPendingCount && snap.valida));
    secTopo(foco == 0 ? i18n("Failover e proxy") : i18n("Avançado"), NULL, NULL, 0,
            hubReadOnlyWgt() ? i18n("Neste aparelho você vê os valores, mas edita pelo celular.") : i18n("SEL, grupos, proxy, variantes, comunidade e desfazer."));
    if (hubReadOnlyWgt()) {
      secFato(i18n("Transporte"), i18n(".wgt · somente leitura"), NULL);
      secFato(i18n("Editar em"), i18n("Celular ou Android TV"), NULL);
    } else {
      secFato(i18n("Legendas"), snap.legendas > 0 ? "OK" : "0", NULL);
      secFato(i18n("Links"), snap.links > 0 ? "OK" : "0", NULL);
    }
  } else if (pagina == REVISAR) {
    hub4RevisarDesenhar(agora);
  } else if (pagina == TITULO_BUSCA) {
    if (searchNeedsAuth) {
      float cx = secL + secLW * 0.5f;
      gfx_icone((GfxRect){cx - 22.0f, 316.0f, 44.0f, 44.0f}, "aj_triangle-alert", hubR(NV_C_PRESSURE_WARN), hubG(NV_C_PRESSURE_WARN), hubB(NV_C_PRESSURE_WARN), 1.0f);
      hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n("A busca exige autorização"), cx, 382.0f, secLW - 100.0f, NV_C_TEXT_PRIMARY, 1.0f);
      hubBlocoCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("A busca na instância pede UUID e senha. Conecte pelo celular ou digite um ID."), cx, 424.0f, secLW - 160.0f, 28.0f, 3, NV_C_GLASS_MUT, 1.0f);
      float btnW = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Conectar pelo celular")) + 76.0f;
      hubPillButton(0, i18n("Conectar pelo celular"), "aj_smartphone", cx - btnW * 0.5f, 514.0f, 56.0f, 1, focoDe(0, 0), 1.0f, 1);
      secCena(hubCenaFechado(i18n("Buscar título"), 1));
      secTopo(i18n("Busca bloqueada"), NULL, NULL, 0, i18n("Sem autorização ainda dá para inspecionar por ID do IMDb (tt...)."));
      secFato(i18n("Resposta"), "HTTP 401", NULL);
      const int id1 = 1; const char *nm1 = i18n("Digitar ID do título"), *ic1 = "aj_keyboard";
      secAcoes(&id1, &nm1, &ic1, 1);
      return;
    }
    AioTitleHit hits[16]; int nh = collectTitleHits(hits, 16);
    for (int i = 0; i < nh; i++) {
      char hSub[128];
      snprintf(hSub, sizeof hSub, "%.24s%s%.48s · %.32s", i18n(!strcmp(hits[i].tipo, "series") ? "Série" : "Filme"), hits[i].meta[0]?" · ":"", hits[i].meta, hits[i].imdb);
      SecLinha *he = secAdd(i, NULL, !strcmp(hits[i].tipo, "series") ? "aj_tv" : "aj_film", NULL, hits[i].titulo, hSub);
      he->tipo = SV_SETA;
    }
    SecLinha *again = secAdd(nh, NULL, "aj_search", NULL, i18n("Buscar outro título"), NULL);
    again->h = 64.0f;
    secLista(976.0f + HUB_PE);
    int sel = (foco >= 0 && foco < nh) ? foco : 0;
    if (nh > 0) {
      HubPeca *p = hubPeca(HP_TITULO);
      snprintf(p->t1, sizeof p->t1, "%s", hits[sel].titulo);
      p->num = !strcmp(hits[sel].tipo, "series") ? 3 : 0;
      secCena(p);
      secTopo(hits[sel].titulo, NULL, NULL, 0, i18n("Escolha um episódio para ver como cada fonte foi tratada."));
      secFato("IMDb", hits[sel].imdb[0] ? hits[sel].imdb : "—", NULL);
      secFato(i18n("Resultados"), i18n("até 16"), NULL);
    } else {
      secTopo(i18n("Buscar título"), NULL, NULL, 0, i18n("Digite o nome do filme ou série"));
    }
  }
}

static void workspace(void) {
  if (pagina == PAINEL) {
    dashboard();
    if (lateral) navigationCount = 0;
    sidebar();
    return;
  }
  if (pagina == TITULO) {
    tituloDesenhar();
    if (lateral) navigationCount = 0;
    sidebar();
    return;
  }
  secoes();
  int ownHeader = hub2MpAtivo() || hub2ResAtivo() || hub3PickerAberto() ||
                  hub3NntpAberto() || subModo == SUB_AV_PROXY || subModo == SUB_SAUDE_TESTE;
  if (!ownHeader) {
    float lx = secL + 36.0f, lw = secLW - 72.0f;
    const char *hdrTitle = (subModo == SUB_AV_COMMUNITY) ? i18n("Templates da comunidade") : i18n(titulos[pagina]);
    hubTxt(HUB_TITULO, hdrTitle, lx, 152.0f, lw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    const char *subTxt = NULL;
    char dynaSub[160] = "";
    if (subModo == SUB_AV_COMMUNITY) {
      subTxt = i18n("Blocos prontos de filtros, ordenação e formato. Você vê a prévia antes de aplicar.");
    } else if (pagina == FONTES && hubFontesFechada()) {
      subTxt = NULL;
    } else if (pagina == FONTES) {
      int nAdd = snap.addons - nLegendas();
      snprintf(dynaSub, sizeof dynaSub, i18n("%d add-ons · %d serviços · OK liga ou desliga"), nAdd < 0 ? 0 : nAdd, snap.servicos);
      subTxt = dynaSub;
    } else if (pagina == FILTROS) {
      snprintf(dynaSub, sizeof dynaSub, i18n("%d regras · ordenação global em cache primeiro"), snap.detalhes);
      subTxt = dynaSub;
    } else if (pagina == CATALOGOS) {
      int pub = snap.catalogTotal ? snap.catalogTotal : snap.catalogos;
      if (snap.catalogOmitted == 1) snprintf(dynaSub, sizeof dynaSub, i18n("%d publicados · 1 indisponível"), pub);
      else snprintf(dynaSub, sizeof dynaSub, i18n("%d publicados · %d indisponíveis"), pub, snap.catalogOmitted);
      subTxt = dynaSub;
    } else if (pagina == LINKS) {
      subTxt = i18n("Abrem no celular; nada sai pela TV.");
    } else if (pagina == LEGENDAS) {
      snprintf(dynaSub, sizeof dynaSub, i18n("%d add-ons de legenda"), nLegendas());
      subTxt = dynaSub;
    } else if (pagina == SAUDE) {
      int falhas = 0, lento = 0, cooldown = rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks());
      for (int i = 0; i < 6; i++) { if (saudeSemAcesso(i)) continue; falhas += snap.http[i] >= 400; lento += snap.ms[i] >= 2000; }
      int usenetWarn = (editState.healthResult && editState.healthResult->failed > 0) ||
                       editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE ||
                       editState.cachedUsenetDiag.status == AIO_USENET_UNCERTAIN;
      int estado = !snap.valida ? 2 : (falhas || cooldown > 0 || lento > 0 || usenetWarn) ? 1 : 0;
      const char *verS = snap.versaoInstancia[0] ? snap.versaoInstancia : snap.versao;
      if (verS[0]) snprintf(dynaSub, sizeof dynaSub, "%s · %s", i18n(estado == 2 ? "Indisponível" : estado == 1 ? "Atenção" : "Saudável"), verS);
      else snprintf(dynaSub, sizeof dynaSub, "%s", i18n(estado == 2 ? "Indisponível" : estado == 1 ? "Atenção" : "Saudável"));
      subTxt = dynaSub;
    } else if (pagina == AVANCADO) {
      snprintf(dynaSub, sizeof dynaSub, i18n("%d ajustes em 3 grupos"), 14);
      subTxt = dynaSub;
    } else if (pagina == TITULO_BUSCA) {
      if (searchNeedsAuth) {
        subTxt = i18n("HTTP 401 · autorização necessária");
      } else if (buscaTermo[0]) {
        AioTitleHit hits[16]; int nh = collectTitleHits(hits, 16);
        if (nh == 1) snprintf(dynaSub, sizeof dynaSub, i18n("«%s» · 1 resultado"), buscaTermo);
        else snprintf(dynaSub, sizeof dynaSub, i18n("«%s» · %d resultados"), buscaTermo, nh);
        subTxt = dynaSub;
      } else {
        subTxt = i18n("Digite o nome do filme ou série");
      }
    } else if (pagina == REVISAR) {
      int pend = editPendingCount();
      if (pend <= 0 && !editState.hasConflict) {
        if (gHub4Rev.aplicadoHora[0]) {
          snprintf(dynaSub, sizeof dynaSub, i18n("Nada pendente · aplicado às %s"), gHub4Rev.aplicadoHora);
          subTxt = dynaSub;
        } else {
          subTxt = i18n("Salvo e verificado · Desfazer disponível por 15 min");
        }
      } else {
        if (pend == 1) snprintf(dynaSub, sizeof dynaSub, "%s", i18n("1 mudança no rascunho · base compartilhada"));
        else snprintf(dynaSub, sizeof dynaSub, i18n("%d mudanças no rascunho · base compartilhada"), pend);
        subTxt = dynaSub;
      }
    } else {
      subTxt = i18n("Conta, instâncias, sessão e desfazer");
    }
    if (subTxt && subTxt[0]) hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), subTxt, lx, 198.0f, lw, NV_C_GLASS_MUT, 1.0f, 0);
  }
  sidebar();
  if (!hubPerguntaOpen && !lateral && subModo == SUB_NENHUM &&
      !hub4PairAtivo() && pagina != REVISAR && !hub2ResAtivo() &&
      !hub3PickerAberto() && !hub3NntpAberto()) {
    if (pagina == CATALOGOS) {
      const char *k[] = {"OK", "CH+ CH−", "Voltar"}, *l[] = {"Mostrar na Home", "Mudar ordem", "Visão geral"};
      hubDicas(k, l, 3, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == LINKS) {
      int qrAtivo = (foco == nLinksVisiveis()) ? linkInstQr : (linkSelecionado >= 0 && linkSelecionado == hubLinkRealIdx(foco));
      const char *k[] = {"OK", "Voltar"}, *l[] = {qrAtivo ? "Fechar QR" : "Abrir no celular", "Conta e instância"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == LEGENDAS) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Trocar papel", "Catálogos e formato"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == FONTES && hubFontesFechada()) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Conectar pelo celular", "Visão geral"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == FONTES) {
      const char *k[] = {"OK", "▶", "Voltar"}, *l[] = {"Ligar ou desligar", "Detalhes", "Visão geral"};
      hubDicas(k, l, 3, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == FILTROS && regraSelecionada < 0) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {foco == 0 ? "Trocar valor" : foco == 11 ? "Preparar" : "Abrir grupo", "Visão geral"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == SAUDE) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Atualizar", "Visão geral"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == TITULO_BUSCA && searchNeedsAuth) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Conectar", "Diagnóstico"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else if (pagina == TITULO_BUSCA) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Inspecionar", "Diagnóstico"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    } else {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Abrir", "Visão geral"};
      hubDicas(k, l, 2, secFX + HUB_INSP_PAD, 952.0f + HUB_PE, 0, 1.0f);
    }
  }
}

static void hubPerguntaDesenhar(void) {
  float a = hubPerguntaAnim;
  if (a <= 0.002f) return;
  float ease = hubReduzido() ? a : hubExpoOut(a);
  float veilAlpha = hubReduzido() ? a : anim_clamp(a * 1.4f, 0.0f, 1.0f);
  int vid = hubVidro();
  GLuint blurFonte = vid ? gfx_modal_blur_obter() : 0;
  hubCor((GfxRect){0.0f, 0.0f, 1920.0f + HUB_DW, 1080.0f + HUB_DH}, 0.0f, vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, veilAlpha);
  if (vid) gfx_vidro_cobrir();

  float dy = hubReduzido() ? 0.0f : (1.0f - ease) * 24.0f;
  GfxRect sheet = {540.0f + HUB_DW * 0.5f, 318.0f + HUB_DH * 0.5f + dy, 840.0f, 396.0f};
  if (vid) {
    int camAnt = gfx_vidro_camada;
    GLuint ant = blurFonte ? gfx_vidro_fonte_fixa(blurFonte) : 0;
    gfx_vidro_camada = 1;
    plrui_material(sheet, NV_R_ISLAND_MODAL, 1, ease);
    if (blurFonte) gfx_vidro_fonte_fixa(ant);
    gfx_vidro_camada = camAnt;
    hubCor(sheet, NV_R_ISLAND_MODAL, NV_C_GLASS_MODAL, ease);
  } else {
    plrui_material(sheet, NV_R_ISLAND_MODAL, 1, ease);
    hubCor(sheet, NV_R_ISLAND_MODAL, NV_C_SOLID_INFO, ease);
  }

  float pad = 48.0f;
  hubCor((GfxRect){sheet.x + pad, sheet.y + 42.0f, 44.0f, 44.0f}, NV_R_COMPACT, hubKeyTok(), ease);
  gfx_icone((GfxRect){sheet.x + pad + 11.0f, sheet.y + 53.0f, 22.0f, 22.0f}, "aj_puzzle", GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f * ease);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), hubPerguntaOrigem, sheet.x + pad + 58.0f, sheet.y + 53.0f, sheet.w - 2 * pad - 58.0f, NV_C_GLASS_MUT, ease, 0);

  hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), hubPerguntaTitulo, sheet.x + pad, sheet.y + 114.0f, sheet.w - 2 * pad, NV_C_TEXT_PRIMARY, ease, 0);
  {
    float prevAlpha = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevAlpha * 0.72f * ease;
    blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), hubPerguntaSub, sheet.x + pad, sheet.y + 162.0f, sheet.w - 2 * pad, 28.0f, 4);
    gfx_opacidade_grupo = prevAlpha;
  }

  // W1WJJ d7abee629c220861bb5311e9bde63db6: 72 px action slot, 12 px top gap, 60 px U2RMx pill buttons (12+60=72).
  float slotY = sheet.y + sheet.h - pad - HUB_W1WJJ_ACT_SLOT_H;
  float btnY = slotY + HUB_W1WJJ_ACT_TOP_GAP;
  float bw = (sheet.w - 2 * pad - 12.0f) * 0.5f;
  GfxRect rb0 = {sheet.x + pad, btnY, bw, HUB_W1WJJ_BTN_H};
  GfxRect rb1 = {rb0.x + bw + 12.0f, btnY, bw, HUB_W1WJJ_BTN_H};
  hubModalButton(0, rb0, hubPerguntaCta, hubPerguntaFocus == 0, ease);
  hubModalButton(1, rb1, i18n("Agora não"), hubPerguntaFocus == 1, ease);

  const char *k[] = {"◀ ▶", "OK", "Voltar"};
  const char *l[] = {"Botões", hubPerguntaFocus == 0 ? "Confirmar" : "Agora não", "Cancelar"};
  float dw = hubDicas(k, l, 3, -1.0f, 0.0f, 0, 1.0f);
  hubDicas(k, l, 3, dw > 0.0f ? (960.0f + HUB_DW * 0.5f - dw * 0.5f) : (sheet.x + 190.0f), sheet.y + sheet.h + 28.0f, 0, ease);
}

static void hubTopChrome(Uint32 agora, int busy, float entry, float trilha) {
  float x = HUB_LIST_X, y = 54.0f + HUB_TOPO;
  HubToastVisual aviso = hub4ToastAvaliar(agora);
  TxtEstilo est = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  TxtEstilo leafEst = hubPapel(NV_TXT_BODY_L_STRONG_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT);
  if (pagina == PAINEL) {
    x += hubTxtBruta(est, i18n("Gerenciar add-ons"), x, y, 300.0f, NV_C_GLASS_FG_3, trilha, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * trilha);
    x += 24.0f;
    x += hubTxtBruta(est, i18n("Hub AIOStreams"), x, y, 300.0f, NV_C_GLASS_FG_3, trilha, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * trilha);
    x += 24.0f;
    hubTxtBruta(leafEst, i18n("Visão geral"), x, y - 1.0f, 400.0f, NV_C_TEXT_PRIMARY, trilha, 0);
  } else if (pagina < PAINEL) {
    x = HUB_RAIL_X;   /* sem trilho: a trilha alinha com o titulo */
    x += hubTxtBruta(est, i18n("Gerenciar add-ons"), x, y, 300.0f, NV_C_GLASS_FG_3, trilha, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * trilha);
    x += 24.0f;
    x += hubTxtBruta(est, i18n("Conectar ou importar"), x, y, 320.0f, NV_C_GLASS_FG_3, trilha, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * trilha);
    x += 24.0f;
    hubTxtBruta(leafEst, "AIOStreams", x, y - 1.0f, 300.0f, NV_C_TEXT_PRIMARY, trilha, 0);
  } else {
    const char *segs[5];
    int nSeg = 0;
    segs[nSeg++] = i18n("Hub AIOStreams");
    const char *parent = pagina == LINKS ? i18n("Conta e instância")
      : pagina == LEGENDAS ? i18n("Catálogos e formato")
      : (pagina == TITULO || pagina == TITULO_BUSCA) ? i18n("Diagnóstico")
      : pagina == REVISAR ? i18n("Conta e instância") : NULL;
    if (parent) segs[nSeg++] = parent;
    const char *secTitle = (pagina == TITULO_BUSCA) ? titulos[TITULO] : titulos[pagina];
    segs[nSeg++] = i18n(secTitle);
    if (hub2MpAtivo()) {
      segs[nSeg++] = i18n("Marketplace");
    } else if (hub2ResAtivo()) {
      segs[nSeg++] = i18n("Configurar add-ons");
      if (hub2Res.presetName[0]) segs[nSeg++] = hub2Res.presetName;
    } else if (hub3PickerAberto()) {
      segs[nSeg++] = i18n("Configurar add-ons");
      if (hub3Pick.contexto[0]) segs[nSeg++] = hub3Pick.contexto;
    } else if (hub3NntpAberto()) {
      segs[nSeg++] = i18n("Servidores NNTP");
    } else if (subModo == SUB_AV_PROXY) {
      segs[nSeg++] = i18n("Failover e proxy");
    } else if (subModo == SUB_SAUDE_TESTE) {
      segs[nSeg++] = i18n("Saúde do Usenet");
    } else if (subModo == SUB_AV_COMMUNITY) {
      segs[nSeg++] = i18n("Templates da comunidade");
    } else if (pagina == CONTA && hub4PairAtivo()) {
      segs[nSeg++] = i18n("Conectar pelo celular");
    }
    for (int i = 0; i < nSeg; i++) {
      int isLeaf = (i + 1 == nSeg);
      if (i > 0) {
        gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * trilha);
        x += 24.0f;
      }
      x += hubTxtBruta(isLeaf ? leafEst : est, segs[i], x, isLeaf ? (y - 1.0f) : y,
                       isLeaf ? 420.0f : 320.0f,
                       isLeaf ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_3, trilha, 0) + 12.0f;
    }
  }

  if ((pendente || busy) && !aviso.visivel) {
    plrui_anel(1516.0f + HUB_DIR, 64.0f + HUB_TOPO, 24.0f, 1, agora, entry);
    hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Conferindo…"), 1540.0f + HUB_DIR, 54.0f + HUB_TOPO, 128.0f, NV_C_GLASS_MUT, entry, 0);
  }

  char hhmm[16], init[8];
  hubClockAvatarGet(hhmm, sizeof hhmm, init, sizeof init);
  float pw = rel_largura(hhmm);
  // A Ilha cresce para a esquerda com o aviso; a hora nao sai do lugar.
  const float cresce = aviso.visivel ? aviso.alfa * hub4ToastLargura(&aviso) : 0.0f;
  GfxRect pill = {NV_TELA_W + HUB_DW - HUB_ANC(REL_MARGEM_D) - pw - cresce, REL_TOPO + HUB_TOPO, pw + cresce, REL_H};
  if (hubVidro()) plrui_material(pill, REL_H / 2, 0, entry);
  else {
    hubCor(pill, REL_H / 2, NV_C_SOLID_CHIP, entry);
  }
  rel_desenhar(pill.x + pill.w - REL_PAD, REL_YC + HUB_TOPO, hhmm, entry);
  hub4ToastDesenhar(&aviso, pill, cresce, entry);
}

static void desenhar(Uint32 agora);
void aioui_desenhar(Uint32 agora) {
  navigationCount = 0;
  int semAro = gfx_vidro_sem_aro; gfx_vidro_sem_aro=1;
  // "Estilo do foco" dos Ajustes: a superficie troca sozinha a tinta do que fica em cima (gfx.h).
  const int focoAnt = ajustes_player_foco, sombraAnt = gfx_foco_sem_sombra;
  ajustes_player_foco = layout_tv_ativo() ? 1 + ajustes_foco_estilo() : 0;
  gfx_foco_sem_sombra = 1;
  gfx_foco_area_limpar();
  desenhar(agora);
  gfx_vidro_sem_aro = semAro;
  ajustes_player_foco = focoAnt; gfx_foco_sem_sombra = sombraAnt;
  gfx_foco_area_limpar();
}
/* Parada, a pagina comeca numa copia do fundo com as ilhas. A chave tem tudo o que muda a pintura delas. */
static void hubBaseDesenhar(int parada) {
  const int pg = paginaAnterior < 0 ? pagina : paginaAnterior;
  struct { int forma, vidro, fosco, acento; float cor[6], fator; } k;
  unsigned h = 2166136261u;
  if (!parada) { ajustes_ui_fundo(); return; }
  memset(&k, 0, sizeof k);
  k.forma = pg < PAINEL ? 1 : pg == PAINEL ? 2 : 3;
  k.fator = hubFator();
  k.vidro = ajustes_vidro(); k.fosco = ajustes_vidro_fosco(); k.acento = ajustes_fundo_acento();
  ajustes_acento(&k.cor[0], &k.cor[1], &k.cor[2]);
  ajustes_acento_luz(&k.cor[3], &k.cor[4], &k.cor[5]);
  for (size_t i = 0; i < sizeof k; i++) h = (h ^ ((const unsigned char *)&k)[i]) * 16777619u;
  if (!hubpeca_base_usar(h)) {
    ajustes_ui_fundo();
    HUB_INI();
    if (k.forma == 1) hubIlha((GfxRect){HUB_WIZ_X, HUB_ISLAND_Y, HUB_WIZ_W, HUB_ISLAND_H});
    else {
      hubIlha((GfxRect){HUB_RAIL_X, HUB_ISLAND_Y, HUB_RAIL_W, HUB_ISLAND_H});
      if (k.forma == 2) hubIlha((GfxRect){HUB_LIST_X, HUB_ISLAND_Y, HUB_WIDE_W, HUB_ISLAND_H});
      else {
        hubIlha((GfxRect){HUB_LIST_X, HUB_ISLAND_Y, HUB_LIST_W, HUB_ISLAND_H});
        hubIlha((GfxRect){HUB_INSP_X, HUB_ISLAND_Y, HUB_INSP_W, HUB_ISLAND_H});
      }
    }
    HUB_FIM();
    hubpeca_base_guardar(h);
  }
  hubBasePronta = 1;
}
static void desenhar(Uint32 agora) {
  if (!aberto) return;
  if (pagina != IMPORTAR && mensagem[0] && strcmp(mensagem, toastUltimoMsg)) {
    hubToastMostrar(mensagem, 0, agora ? agora : SDL_GetTicks());
  } else if (!mensagem[0] || pagina == IMPORTAR) {
    toastUltimoMsg[0] = 0;
  }
  float alpha = gfx_opacidade_grupo;
  float entry = anim_suave(abertura);
  hubShellAlpha = alpha * entry;
  hubDestinoPagina = pagina;
  gfx_opacidade_grupo = alpha * entry;
  /* Na TV, o mesmo fundo de Gerenciar add-ons: entrar no Hub nao troca a cor da tela. */
  hubBasePronta = 0;
  if (layout_tv_ativo()) hubBaseDesenhar(alpha >= 0.999f && entry >= 0.999f && corpo >= 0.999f && !hubTroca.ativa);
  else hubCor((GfxRect){0, 0, 1920, 1080}, 0, hubVidro() ? NV_C_GLASS_BG : NV_C_BG_NEUTRAL, 1.0f);
  if (!layout_tv_ativo() && hubVidro()) {
    GLuint fundo = tex_obter_hero(arteFundo);
    if (fundo) gfx_textura((GfxRect){0, 0, 1920, 1080}, fundo);
    else {
      gfx_luz_canto((GfxRect){0, 0, 1920, 1080}, 0, 1680.0f, -120.0f, 1200.0f, hubR(NV_C_ACCENT), hubG(NV_C_ACCENT), hubB(NV_C_ACCENT), 0.14f);
      gfx_luz_canto((GfxRect){0, 0, 1920, 1080}, 0, 220.0f, 1100.0f, 1100.0f, hubR(NV_C_AVATAR_VIOLET), hubG(NV_C_AVATAR_VIOLET), hubB(NV_C_AVATAR_VIOLET), 0.12f);
    }
  }
  pthread_mutex_lock(&trava); int busy = ocupado; pthread_mutex_unlock(&trava);
  // O fundo sai na tela real (a copia dele tambem); daqui ate a troca, na virtual.
  HUB_INI();
  hubTopChrome(agora, busy, entry, hubTroca.ativa ? entry * corpo : entry);

  /* MV-02: corpo já tem curva aplicada em movimento() — não duplicar anim_suave(corpo). */
  gfx_opacidade_grupo = alpha * entry * corpo;
  deslocamento = (1.0f - entry) * NV_ENTRA_DY;
  if (deslocamento) gfx_transformar(0, 0, 1, 0, deslocamento);
  int destino = pagina, regra = regraSelecionada, evidencia = evidenciaSelecionada;
  int savedPergOpen = hubPerguntaOpen;
  if (hub4PerguntaBloqueiaFundo()) hubPerguntaOpen = 1;
  pagina = paginaAnterior < 0 ? pagina : paginaAnterior;
  regraSelecionada = regraVisivel; evidenciaSelecionada = evidenciaVisivel;
  if (pagina < PAINEL) setup(); else workspace();
  pagina = destino; regraSelecionada = regra; evidenciaSelecionada = evidencia;
  hubPerguntaOpen = savedPergOpen;
  if (deslocamento) gfx_sem_transformar();
  deslocamento = 0;

  hubDestinoPagina = -1;
  gfx_opacidade_grupo = alpha * entry;
  Uint32 nowDraw = agora ? agora : SDL_GetTicks();
  hubPerguntaDesenhar();
  hub4PerguntaDesenhar(nowDraw);
  HUB_FIM();
  if (hubTroca.ativa) {
    int red = hubReduzido();   // 120 ms: a mesma rampa em 8 quadros daria um tranco
    float falta = fmaxf(0.0f, 1.0f - hubTroca.t / (red ? 0.85f : 0.6f));
    gfx_mini_desenhar(&hubTroca.m, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, red ? falta : falta * sqrtf(falta));
  }
  gfx_opacidade_grupo = alpha;
  if (teclado_aberto()) teclado_desenhar(agora);
  hubBasePronta = 0;
}
#ifdef NV_SHOT_HOOKS
void aioui_shot_submenu(int k) {   // k = posicao em SUB_*; 0 = aba Estatisticas da inspecao
  if (!k) { pagina = paginaAnterior = TITULO; evidenciaSelecionada = evidenciaVisivel = 1; foco = 2; lateral = 0; memset(focoAnim, 0, sizeof focoAnim); focoAnim[0][2] = 1; scrollFoco = 2; return; }
  pagina = k <= SUB_CONTA_EXPORT ? CONTA : k <= SUB_FONTES_MARKETPLACE ? FONTES : k <= SUB_FILTROS_PROXY ? FILTROS : k <= SUB_CATALOGOS_FORMATTER ? CATALOGOS : k == SUB_SAUDE_TESTE ? SAUDE : AVANCADO;
  paginaAnterior = pagina; subModo = k; subIdx = 0; subBucket = 0; subGrupo = 0; foco = 0; lateral = 0;
  memset(focoAnim, 0, sizeof focoAnim); focoAnim[0][0] = 1; scrollFoco = 0;
}
void aioui_shot_connect(int state) {
  pagina = CONTA;
  paginaAnterior = CONTA;
  lateral = 0;
  foco = 0;
  hub4ShotPairDefinir(state, state == AIOPAIR_STARTING ? 1 : 0,
                      state == AIOPAIR_WAITING ? 270 : 0,
                      state == AIOPAIR_UNAVAILABLE ? 3 : 0,
                      0, host[0] ? host : hosts[0], 0.5f);
}
void aioui_shot(int p, const AioSnapshot *s) {
  hubShotId = 0; memset(&hubShotCfg, 0, sizeof hubShotCfg);
  clearAuthorization();
  hubResetTransientState();
  abertura = 0; saindo = 0; paginaAnterior = -1; historyCount = 0; navigationCount = 0;
  sidebarOpen = 0; dashboardReturn = 0;
  perfil = perfis_ativo(); snprintf(usuario, sizeof usuario, "%s", sessao_usuario());
  indice = -1; pendente = 0;
  memset(dashboardLinha, 0, sizeof dashboardLinha); memset(dashboardScroll, 0, sizeof dashboardScroll); memset(dashboardVel, 0, sizeof dashboardVel);
  ultimaAtualizacao = time(NULL);
  aberto = 1; pagina = p; snap = *s; foco = p == TITULO ? 2 : 0; lateral = 0; regraSelecionada = linkSelecionado = -1; linkInstQr = 0; evidenciaSelecionada = 0;
  editRefreshCache();
  snprintf(host, sizeof host, "%s", hosts[0]); snprintf(apiBase, sizeof apiBase, "%s", hosts[0]); qrAtual();
}
void aioui_shot_hub1(int specId, const AioHub1ShotCfg *cfg) {
  static const AioSnapshot emptySnap = {0};
  AioHub1ShotCfg local = {0};
  if (cfg) local = *cfg;
  const AioSnapshot *s = local.snap ? local.snap : &emptySnap;
  aioui_shot(PAINEL, s);
  hubShotId = specId;
  hubShotCfg = local;
  if (local.userDataJson && local.userDataJson[0]) {
    size_t ulen = strlen(local.userDataJson);
    editState.r0Json = malloc(ulen + 1);
    if (editState.r0Json) {
      memcpy(editState.r0Json, local.userDataJson, ulen + 1);
      editState.r0Len = ulen;
      editRefreshCache();
    }
  }
  abertura = 1.0f; corpo = 1.0f; corpoIn = 1.0f; entradaTempo = 10.0f;
  mensagem[0] = 0; toastTexto[0] = toastUltimoMsg[0] = 0;
  lateral = local.lateral;
  maisHosts = local.wizardPage ? 1 : 0;
  if (local.hostOverride && local.hostOverride[0]) {
    snprintf(host, sizeof host, "https://%s", local.hostOverride);
    snprintf(apiBase, sizeof apiBase, "%s", host);
  }
  rateCooldownClear(NULL);
  histCount = 0;
  switch (specId) {
    case AIO_HUB1_SHOT_HV01: case AIO_HUB1_SHOT_HV04:
      pagina = PAINEL; foco = local.foco; break;
    case AIO_HUB1_SHOT_HV02:
      pagina = PAINEL; foco = local.foco ? local.foco : 9; break;
    case AIO_HUB1_SHOT_HV03:
      pagina = PAINEL; foco = local.foco ? local.foco : 10;
      rateCooldownSet(apiBase[0] ? apiBase : host, 0, 42, SDL_GetTicks());
      break;
    case AIO_HUB1_SHOT_HX01: case AIO_HUB1_SHOT_HX02:
      pagina = FONTES; foco = local.foco; break;
    case AIO_HUB1_SHOT_HX03:
      pagina = FILTROS; regraSelecionada = -1; foco = local.foco; break;
    case AIO_HUB1_SHOT_HX04:
      pagina = CATALOGOS;
      foco = local.foco ? local.foco : 2;
      editState.cachedCleanResults = 1;
      break;
    case AIO_HUB1_SHOT_HX05:
      pagina = SAUDE; foco = local.foco;
      histCount = 2;
      memset(histCache, 0, sizeof histCache);
      histCache[0] = (AddonAioRequest){ .http = 200, .clientMs = 312, .statistics = 24, .errors = 0, .playable = 18 };
      histCache[1] = (AddonAioRequest){ .http = 200, .clientMs = 184, .statistics = 24, .errors = 0, .playable = 18 };
      break;
    case AIO_HUB1_SHOT_HX06:
    case AIO_HUB1_SHOT_MV08_MID:
    case AIO_HUB1_SHOT_MV08_IN:
      pagina = AVANCADO; foco = local.foco; break;
    case AIO_HUB1_SHOT_HX07:
      pagina = LINKS; foco = local.foco ? local.foco : nLinksVisiveis();
      if (local.qrOpen) linkInstQr = 1;
      break;
    case AIO_HUB1_SHOT_HX08:
      pagina = LEGENDAS; foco = local.foco; break;
    case AIO_HUB1_SHOT_HI01:
      pagina = TITULO; foco = local.foco ? local.foco : 4; break;
    case AIO_HUB1_SHOT_HI02: case AIO_HUB1_SHOT_HI03:
      pagina = TITULO_BUSCA; foco = local.foco;
      snprintf(buscaTermo, sizeof buscaTermo, "%s", "mobland");
      searchNeedsAuth = (specId == AIO_HUB1_SHOT_HI03);
      break;
    case AIO_HUB1_SHOT_HW01:
      pagina = SEM; foco = local.foco; break;
    case AIO_HUB1_SHOT_HW02:
      pagina = INSTANCIA; hostIdx = 0; foco = local.foco ? local.foco : 1; break;
    case AIO_HUB1_SHOT_HW03:
      pagina = SERVICOS; foco = local.foco ? local.foco : 4; break;
    case AIO_HUB1_SHOT_HW04:
      pagina = PRONTO; foco = local.foco; break;
    case AIO_HUB1_SHOT_HW05:
      pagina = IMPORTAR; foco = local.foco ? local.foco : 2;
      snprintf(mensagem, sizeof mensagem, "%s", i18n("Link inválido. Copie o manifesto em Salvar e instalar no AIOStreams."));
      break;
    case AIO_HUB1_SHOT_W1WJJ_REST:
    case AIO_HUB1_SHOT_W1WJJ_GHOST_FOCUS:
      pagina = FONTES; foco = local.foco;
      hubPerguntaAbrir("Debrid · cache primeiro · v3.2", i18n("Aplicar «Debrid · cache primeiro»?"),
                       i18n("Substitui a ordenação atual do rascunho. Nada é enviado para a instância até você revisar."),
                       i18n("Aplicar ao rascunho"), 1);
      hubPerguntaFocus = (specId == AIO_HUB1_SHOT_W1WJJ_GHOST_FOCUS) ? 1 : 0;
      hubPerguntaAnim = 1.0f;
      break;
    case AIO_HUB1_SHOT_MV01_MID:
      pagina = FONTES; foco = 1;
      memset(focoAnim, 0, sizeof focoAnim);      focoAnim[0][0] = 0.50f; focoAnim[0][1] = 0.50f;
      break;
    case AIO_HUB1_SHOT_MV02_OUT: case AIO_HUB1_SHOT_MV02_IN: break;
    default: break;
  }
  if (specId == AIO_HUB1_SHOT_MV02_OUT) {
    paginaAnterior = FONTES; pagina = FILTROS; corpo = 0.45f; corpoIn = 0.0f; foco = 0; lateral = 0;
  } else if (specId == AIO_HUB1_SHOT_MV02_IN) {
    paginaAnterior = FILTROS; pagina = FILTROS; corpoIn = 0.50f; corpo = hubExpoOut(0.50f); entradaTempo = 0.110f; foco = 0; lateral = 0;
  } else if (specId != AIO_HUB1_SHOT_MV01_MID) {
    paginaAnterior = pagina;
    scrollFoco = (float)(lateral ? 0 : foco);
    scrollVel = 0.0f;
    focoAnim[lateral != 0][foco] = 1.0f;
  }
  if (local.toast && local.toast[0]) {
    if (local.animOverride > 0.0f) {
      hub4ShotToastOverride(local.toast, 0, local.animOverride);
    } else {
      hubToastMostrar(local.toast, 0, SDL_GetTicks());
    }
    snprintf(toastUltimoMsg, sizeof toastUltimoMsg, "%s", local.toast);
  }
}

static void hubShotCarregarCatalogoDemo(void) {
  freeStatusCat();
  editState.statusCat = calloc(1, sizeof *editState.statusCat);
  if (!editState.statusCat) return;
  const char *stJson =
    "{\"version\":\"v2.26.0\",\"presets\":["
    "{\"type\":\"torrentio\",\"name\":\"Torrentio\",\"category\":\"Debrid & Torrent\",\"builtin\":true,"
    "\"description\":\"Streams debrid e torrent rápidos para filmes e séries.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\",\"anime\"],"
    "\"supportedServices\":[\"realdebrid\",\"torbox\",\"alldebrid\",\"premiumize\",\"debridlink\"]},"
    "{\"type\":\"mediafusion\",\"name\":\"MediaFusion\",\"category\":\"Debrid & Torrent\","
    "\"description\":\"Catálogos, metadados e streams universais com suporte a esportes.\","
    "\"supportedResources\":[\"stream\",\"meta\",\"catalog\"],\"supportedTypes\":[\"movie\",\"series\",\"anime\"],"
    "\"supportedServices\":[\"realdebrid\",\"torbox\",\"alldebrid\"]},"
    "{\"type\":\"comet\",\"name\":\"Comet\",\"category\":\"Debrid & Torrent\","
    "\"description\":\"Indexador rápido otimizado para cache debrid.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\"],"
    "\"supportedServices\":[\"realdebrid\",\"torbox\"]},"
    "{\"type\":\"aiometadata\",\"name\":\"AIOMetadata\",\"category\":\"Metadata\",\"builtin\":true,"
    "\"description\":\"Metadados completos, pôsteres e catálogos TMDB/TVDB.\","
    "\"supportedResources\":[\"meta\",\"catalog\"],\"supportedTypes\":[\"movie\",\"series\"]},"
    "{\"type\":\"opensubtitles\",\"name\":\"OpenSubtitles\",\"category\":\"Subtitles\","
    "\"description\":\"Legendas em vários idiomas para filmes e séries.\","
    "\"supportedResources\":[\"subtitles\"],\"supportedTypes\":[\"movie\",\"series\"]},"
    "{\"type\":\"easynews\",\"name\":\"Easynews++\",\"category\":\"Usenet\","
    "\"description\":\"Conta Easynews com busca direta em Usenet.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\"],"
    "\"supportedServices\":[\"easynews\"]},"
    "{\"type\":\"newznab\",\"name\":\"Newznab\",\"category\":\"Usenet\","
    "\"description\":\"Indexador Usenet por URL e chave de API.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\"]},"
    "{\"type\":\"nzbhydra2\",\"name\":\"NZBHydra2\",\"category\":\"Usenet\","
    "\"description\":\"Agregador de indexadores Usenet.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\"]},"
    "{\"type\":\"sabnzbd\",\"name\":\"SABnzbd Bridge\",\"category\":\"Usenet\","
    "\"description\":\"Ponte Usenet que baixa e transmite sob demanda.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\"]},"
    "{\"type\":\"altmount\",\"name\":\"AltMount\",\"category\":\"Usenet\","
    "\"description\":\"Montagem NNTP direta para Usenet.\","
    "\"supportedResources\":[\"stream\"],\"supportedTypes\":[\"movie\",\"series\"],"
    "\"supportedServices\":[\"altmount\"]},"
    "{\"type\":\"stremthru\",\"name\":\"StremThru Store\",\"category\":\"Debrid & Torrent\",\"builtin\":true,"
    "\"description\":\"Acesso direto à biblioteca debrid na nuvem.\","
    "\"supportedResources\":[\"stream\",\"catalog\"],\"supportedTypes\":[\"movie\",\"series\"]},"
    "{\"type\":\"jackettio\",\"name\":\"Jackettio\",\"category\":\"Debrid & Torrent\","
    "\"description\":\"Desativado nesta instância pública.\",\"disabled\":true,"
    "\"disabledReason\":\"Desativado pela instância pública para evitar sobrecarga.\"}"
    "]}";
  (void)aio_status_catalog(stJson, editState.statusCat);
  editState.statusCat->loaded = 1;
}

static void hubShotInstalarUserData(const char *json) {
  if (!json || !json[0]) return;
  editDiscard();
  if (editState.r0Json) { wipeBuf(editState.r0Json, editState.r0Len); free(editState.r0Json); }
  size_t len = strlen(json);
  editState.r0Json = malloc(len + 1u);
  if (editState.r0Json) {
    memcpy(editState.r0Json, json, len + 1u);
    editState.r0Len = len;
    editRefreshCache();
  }
}

static void hubShotPrepararCommunityDemo(void) {
  free(editState.communityList);
  editState.communityList = calloc(1, sizeof *editState.communityList);
  if (!editState.communityList) return;
  snprintf(editState.communityList->kind, sizeof editState.communityList->kind, "templates");
  editState.communityList->count = 2;

  AioCommunityItem *it0 = &editState.communityList->items[0];
  snprintf(it0->id, sizeof it0->id, "debrid-cache-first");
  snprintf(it0->name, sizeof it0->name, "Debrid · cache primeiro");
  snprintf(it0->version, sizeof it0->version, "v3.2");
  snprintf(it0->category, sizeof it0->category, "Comunidade");
  snprintf(it0->description, sizeof it0->description, "Cached-first 4K/1080p preset");
  it0->hasConfig = 1;
  snprintf(it0->configJson, sizeof it0->configJson,
           "{\"excludeUncached\":true,\"preferredLanguages\":[\"Portuguese\",\"English\"],"
           "\"resultLimits\":{\"maxResults\":12},\"formatter\":{\"id\":\"gdrive\"}}");

  AioCommunityItem *it1 = &editState.communityList->items[1];
  snprintf(it1->id, sizeof it1->id, "cinema-4k-hdr");
  snprintf(it1->name, sizeof it1->name, "Cinema 4K HDR");
  snprintf(it1->version, sizeof it1->version, "v2.4");
  snprintf(it1->category, sizeof it1->category, "Comunidade");
  snprintf(it1->description, sizeof it1->description, "Dolby Vision & HDR10 defaults");
  it1->hasConfig = 1;
  snprintf(it1->configJson, sizeof it1->configJson,
           "{\"includedResolutions\":[\"2160p\",\"1080p\"],\"preferredLanguages\":[\"Portuguese\"]}");
}

void aioui_shot_hub(int specId, const AioHub1ShotCfg *cfg) {
  static const AioSnapshot emptySnap = {0};
  AioHub1ShotCfg local = {0};
  if (cfg) local = *cfg;
  const AioSnapshot *s = local.snap ? local.snap : &emptySnap;
  Uint32 now = SDL_GetTicks();

  if (specId == AIO_HUB_SHOT_HV01) {
    aioui_shot_hub1(AIO_HUB1_SHOT_HV01, &local);
    return;
  }
  if (specId == AIO_HUB_SHOT_HW01) {
    aioui_shot_hub1(AIO_HUB1_SHOT_HW01, &local);
    return;
  }

  aioui_shot(PAINEL, s);
  hubShotId = specId;
  hubShotCfg = local;
  abertura = 1.0f; corpo = 1.0f; corpoIn = 1.0f; entradaTempo = 10.0f;
  mensagem[0] = 0; toastTexto[0] = toastUltimoMsg[0] = 0;
  lateral = 0;
  if (local.hostOverride && local.hostOverride[0]) {
    snprintf(host, sizeof host, "https://%s", local.hostOverride);
    snprintf(apiBase, sizeof apiBase, "%s", host);
  } else {
    snprintf(host, sizeof host, "https://aiostreams.elfhosted.com");
    snprintf(apiBase, sizeof apiBase, "%s", host);
  }
  rateCooldownClear(NULL);

  const char *baseUd =
    (local.userDataJson && local.userDataJson[0])
      ? local.userDataJson
      : "{\"excludeUncached\":false,\"preferredLanguages\":[\"English\"],"
        "\"failover\":{\"enabled\":true,\"timeout\":8000},\"precacheNextEpisode\":true,"
        "\"proxy\":{\"enabled\":true,\"id\":\"stremthru\",\"proxiedServices\":[\"realdebrid\",\"torbox\"]},"
        "\"presets\":["
        "{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"name\":\"Torrentio\",\"resources\":[\"stream\"],\"mediaTypes\":[\"movie\",\"series\"]}},"
        "{\"type\":\"mediafusion\",\"enabled\":true,\"options\":{\"name\":\"MediaFusion\",\"resources\":[\"stream\",\"catalog\"],\"mediaTypes\":[\"movie\",\"series\"]}}"
        "]}";
  hubShotInstalarUserData(baseUd);
  hubShotCarregarCatalogoDemo();

  switch (specId) {
    case AIO_HUB_SHOT_HM01:
    case AIO_HUB_SHOT_HM03:
    case AIO_HUB_SHOT_HM07:
      pagina = FONTES;
      openSub(SUB_FONTES_MARKETPLACE, 0, 0);
      if (specId == AIO_HUB_SHOT_HM03) {
        hub2MpDefinirBuscaTexto("xyz", now);
        hub2MpAtualizar(0.05f, now + 200u);
        for (int s = 0; s < 16; s++) hub2MpAtualizar(0.05f, now + 250u + (Uint32)(s * 50));
        hub2Mp.chipAnim.listaSaindo = 0;
        hub2Mp.chipAnim.listaAlfa = 1.0f;
        hub2Mp.focoArea = HUB2_MP_AREA_BUSCA;
      } else if (specId == AIO_HUB_SHOT_HM07) {
        /* HM-07 (KjnTb / tUOpJ): filtro Usenet ativo com foco no chip nflOs (pílula magenta). */
        int usenetChip = 1;
        for (int ci = 1; ci < hub2Mp.filtro.nCategorias; ci++) {
          if (hubStrEqCi(hub2Mp.filtro.categorias[ci].nome, "Usenet")) {
            usenetChip = ci;
            break;
          }
        }
        hub2Mp.focoArea = HUB2_MP_AREA_CHIPS;
        hub2Mp.filtro.chipFocado = usenetChip;
        hubMpAplicarChipFocado(&hub2Mp.filtro, editState.statusCat);
        hub2MpSincronizarFocoEstavel();
        hub2MpAtualizarAlvoFaixaChips();
        hub2Mp.chipAnim.origemX = hub2Mp.chipAnim.atualX = hub2Mp.chipAnim.alvoX;
        hub2Mp.chipAnim.prog = 1.0f;
        hub2Mp.chipAnim.listaSaindo = 0;
        hub2Mp.chipAnim.listaAlfa = 1.0f;
      }
      break;

    case AIO_HUB_SHOT_HR01:
    case AIO_HUB_SHOT_HR02:
      pagina = FONTES;
      openSub(SUB_FONTES_PRESET_DET, 1, 0);
      hub2ResAbrir(1, 6, now);
      if (specId == AIO_HUB_SHOT_HR01) {
        hub2Res.check.suporteConfirmado = 1;
        hub2Res.check.suporteMask = (1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG) | (1u << HUB_RES_SUBTITLES);
        hub2Res.check.ativosMask = (1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG);
        hub2ResSincronizarToggles();
      } else {
        hub2Res.check.suporteConfirmado = 1;
        hub2Res.check.suporteMask = (1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG);
        hub2Res.check.ativosMask = 1u << HUB_RES_STREAM;
        hub2ResSincronizarToggles();
        hub2Res.focoLinha = 1;
        hub2Res.focoTipo = 0;
        hub2Res.avisoTrava = 1;
      }
      break;

    case AIO_HUB_SHOT_HS01:
      pagina = FONTES;
      openSub(SUB_FONTES_PRESET_DET, 1, 0);
      hub3ShotPicker(1, 2, -1);
      break;

    case AIO_HUB_SHOT_HS02:
      pagina = FONTES;
      openSub(SUB_FONTES_PRESET_DET, 1, 0);
      hub3ShotPicker(2, 7, -1);
      break;

    case AIO_HUB_SHOT_HS05:
      pagina = FONTES;
      openSub(SUB_FONTES_SERVICO_DET, 0, 0);
      hub3ShotNntp(5);
      break;

    case AIO_HUB_SHOT_HF01:
      pagina = AVANCADO;
      openSub(SUB_AV_PROXY, 0, 0);
      hub3ShotProxy(1);
      break;

    case AIO_HUB_SHOT_HF02:
      pagina = AVANCADO;
      /* HF-02 (QTHpB): proxy.forced trava 4 campos (Proxy, Provedor, Endereço, Serviços);
       * Credenciais permanece livre (••••••••) e sem cadeado. */
      (void)editSetStrPath("proxy.credentials", "fixture-hidden-proxy-cred");
      (void)editSetRawPath("proxy.proxiedServices", "[]");
      if (editState.statusCat) {
        editState.statusCat->proxyForced = 1;
        editState.statusCat->proxyForcedFields =
          AIO_PROXY_FIELD_ENABLED | AIO_PROXY_FIELD_ID | AIO_PROXY_FIELD_URL | AIO_PROXY_FIELD_PROXIED_SERVICES;
        snprintf(editState.statusCat->forcedProxyId, sizeof editState.statusCat->forcedProxyId, "stremthru");
      }
      openSub(SUB_AV_PROXY, 0, 0);
      hub3ShotProxy(2);
      break;

    case AIO_HUB_SHOT_LEVE_LINHA:
    case AIO_HUB_SHOT_LEVE_PERGUNTA:
      pagina = FILTROS; regraSelecionada = -1; foco = 11;
      editState.cachedLeveChaves = 3; editState.cachedLimiteGlobal = 20;   /* o texto mais longo */
      if (specId == AIO_HUB_SHOT_LEVE_PERGUNTA) { leveAbrir(); hub4ShotPerguntaOverride(1.0f, 1, 0); }
      break;

    case AIO_HUB_SHOT_HF03:
    case AIO_HUB_SHOT_HF06: {
      pagina = SAUDE;
      free(editState.healthResult);
      editState.healthResult = calloc(1, sizeof *editState.healthResult);
      if (editState.healthResult) {
        AioHealthResult *hr = editState.healthResult;
        hr->ok = 1;
        hr->count = 5;
        hr->passed = 3;
        hr->failed = 2;
        hr->totalMs = 842.0;
        hr->usenet.status = AIO_USENET_UNCERTAIN;
        hr->usenet.indexerCount = 2;
        hr->usenet.bridgeCount = 1;
        hr->usenet.uncertainBridgeCount = 1;
        hr->usenet.unconfiguredBridgeCount = 0;
        hr->usenet.directNntpCount = 2;
        snprintf(hr->items[0].name, sizeof hr->items[0].name, "NZBGeek");
        snprintf(hr->items[0].status, sizeof hr->items[0].status, "ok");
        hr->items[0].ok = 1; hr->items[0].elapsedMs = 148.0;
        snprintf(hr->items[1].name, sizeof hr->items[1].name, "Easynews++");
        snprintf(hr->items[1].status, sizeof hr->items[1].status, "ok");
        hr->items[1].ok = 1; hr->items[1].elapsedMs = 212.0;
        snprintf(hr->items[2].name, sizeof hr->items[2].name, "AltMount");
        snprintf(hr->items[2].status, sizeof hr->items[2].status, "ok");
        hr->items[2].ok = 1; hr->items[2].elapsedMs = 184.0;
        snprintf(hr->items[3].name, sizeof hr->items[3].name, "TorBox Usenet");
        snprintf(hr->items[3].status, sizeof hr->items[3].status, "uncertain");
        snprintf(hr->items[3].message, sizeof hr->items[3].message, "Ponte · resposta incerta");
        hr->items[3].ok = 0; hr->items[3].elapsedMs = 298.0;
        snprintf(hr->items[4].name, sizeof hr->items[4].name, "news.eweka.nl");
        snprintf(hr->items[4].status, sizeof hr->items[4].status, "error");
        snprintf(hr->items[4].message, sizeof hr->items[4].message, "NNTP 481 · senha recusada");
        hr->items[4].ok = 0; hr->items[4].elapsedMs = 410.0;
        editState.cachedUsenetDiag = hr->usenet;
      }
      openSub(SUB_SAUDE_TESTE, 0, 1);
      hub3ShotHealth(specId == AIO_HUB_SHOT_HF06 ? 6 : 3, now);
      break;
    }

    case AIO_HUB_SHOT_HT01:
    case AIO_HUB_SHOT_HT02:
      pagina = AVANCADO;
      hubShotPrepararCommunityDemo();
      openSub(SUB_AV_COMMUNITY, 0, 1);
      foco = 1;
      if (editState.communityList && editState.communityList->count > 0) {
        const char *ant = (specId == AIO_HUB_SHOT_HT02)
          ? "{\"excludeUncached\":false,\"preferredLanguages\":[\"French\"]}"
          : NULL;
        (void)hub4ShotTmplPrevia(&editState.communityList->items[0],
                                 baseUd, ant,
                                 specId == AIO_HUB_SHOT_HT02 ? 1 : 0, 0);
      }
      break;

    case AIO_HUB_SHOT_HT04:
      pagina = REVISAR;
      (void)editToggleBool("excludeUncached");
      (void)editSetIntPath("failover.timeout", 12000);
      (void)editSetStrPath("services.1.credentials.apiKey", "fixture-hidden-rd-key");
      hub4ShotRevisarEstado(0, "21:33", "21:48", 15, 0);
      break;

    case AIO_HUB_SHOT_SEM_LOGIN:
      pagina = PAINEL;
      snap.configurada = 0;
      snap.configAccess = AIO_RESTRICTED;
      break;

    case AIO_HUB_SHOT_ENVIO_FALHOU: {
      char m[256];
      pagina = REVISAR;
      (void)editArrInsertRaw("excludedStreamExpressions", 0, "{\"expression\":\"" LEVE_EXPR "\",\"enabled\":true}");
      hub4ShotRevisarEstado(0, "21:33", "21:48", 15, 0);
      snprintf(m, sizeof m, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), 500);
      hub4ShotToastOverride(m, 0, 1.0f);
      break;
    }

    case AIO_HUB_SHOT_HT06:
      pagina = REVISAR;
      editState.hasUndo = 1;
      editState.undoExpiresMs = now + 15u * 60u * 1000u;
      hub4ShotRevisarEstado(2, "21:33", "21:48", 15, 0);
      break;

    case AIO_HUB_SHOT_HP02:
      pagina = CONTA;
      hub4ShotPairDefinir(AIOPAIR_WAITING, 0, 272, 0, 0, host, 0.25f);
      break;

    case AIO_HUB_SHOT_HP06:
      pagina = CONTA;
      hub4ShotPairDefinir(AIOPAIR_EXPIRED, 0, 0, 0, 0, host, 1.0f);
      break;

    case AIO_HUB_SHOT_MV_REDUZIDO:
      hubShotCfg.reducedMotion = 1;
      pagina = FONTES;
      openSub(SUB_FONTES_PRESET_DET, 1, 0);
      hub2ResAbrir(1, 6, now);
      hub2Res.check.suporteConfirmado = 1;
      hub2Res.check.suporteMask = (1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG);
      hub2Res.check.ativosMask = (1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG);
      hub2ResSincronizarToggles();
      hub2Res.focoLinha = 2;
      hub2Res.focoTipo = 0;
      break;

    default:
      pagina = PAINEL;
      break;
  }

  paginaAnterior = pagina;
  scrollFoco = (float)(lateral ? 0 : foco);
  scrollVel = 0.0f;
  focoAnim[lateral != 0][foco] = 1.0f;
}
#endif

/* A ordem dos add-ons pertence ao perfil. O par versao/indice impede que
 * um toque atrasado abra uma instancia que ocupou o lugar de outra. */
static int listaDoPerfil(void) {
  int dono = addons_perfil_da_lista();
  return !dono || dono == perfis_ativo();
}
int aioui_celular_abrir(int addon, unsigned revisao, int perfilAtual) {
  if (!listaDoPerfil() || perfilAtual != perfis_ativo() || revisao != addons_versao() ||
      addon < 0 || addon >= addons_n() || !aioui_detectar(addon)) return 0;
  if (aberto && !saindo && indice == addon && versao == revisao &&
      perfil == perfilAtual && !strcmp(usuario, sessao_usuario())) return 1;
  if (aberto && editPendingCount()) return 0;
  if (teclado_aberto()) teclado_fechar_imediato();
  aioui_abrir(addon);
  return 1;
}

static int instalada(const char *api, const char *uuid, const char *link) {
  char chave[128] = "";
  if (link) nv_addon_chave(link, chave, sizeof chave);
  for (int i = 0; i < addons_n(); i++) {
    if (!aioui_detectar(i)) continue;
    const char *b = addons_base(i);
    if (!b || !*b) continue;
    if (link) {
      char outra[128];
      nv_addon_chave(b, outra, sizeof outra);
      if (*chave && !strcmp(chave, outra)) return i;
    } else {
      AioIdentidade id;
      if (aio_identidade_url(b, &id) && mesmoApiBase(api, id.api_base) &&
          !strcmp(uuid, id.config_id)) return i;
    }
  }
  return -1;
}

int aioui_celular_conectar(const char *origem, const char *uuid, const char *senha) {
  char api[1024] = "";
  if (!uuid || !*uuid || !listaDoPerfil() || (aberto && editPendingCount())) return 0;
  const char *mf = strstr(uuid, "/manifest.json");
  if (mf) {
    if (strlen(uuid) >= sizeof base || (mf[14] && mf[14] != '?') || strchr(uuid, '#') ||
        (strchr(uuid, '?') && strchr(uuid, '?') < mf) || !aio_api_base(uuid, api, sizeof api)) return 0;
  } else {
    if (!uuidValido(uuid) || !senha || !*senha || strlen(senha) >= 768) return 0;
    if (origem && *origem) {
      if (strpbrk(origem, "?#") || !aio_api_base(origem, api, sizeof api)) return 0;
    } else {
      // Nunca enviar a senha de uma configuracao nova ao ultimo servidor
      // selecionado. Aceitar uma origem instalada so se o UUID for univoco.
      for (int i = 0; i < addons_n(); i++) {
        AioIdentidade id;
        if (!aioui_detectar(i) || !aio_identidade_url(addons_base(i), &id) ||
            strcmp(uuid, id.config_id)) continue;
        if (*api && !mesmoApiBase(api, id.api_base)) return 0;
        snprintf(api, sizeof api, "%s", id.api_base);
      }
      if (!*api) snprintf(api, sizeof api, "%s", hosts[0]);
    }
  }
  if (strncmp(api, "https://", 8)) return 0;
  int idx = instalada(api, uuid, mf ? uuid : NULL);
  if (teclado_aberto()) teclado_fechar_imediato();
  aioui_abrir(idx);
  if (idx < 0) {
    instanceHost(api);
    qrAtual();
    pagina = PAINEL;
    hubSkeletonIniciar(SDL_GetTicks());
  }
  celDireto = mf != NULL;
  celSalvo = idx >= 0 ? CEL_AIO_INSTALADO : CEL_AIO_TEMPORARIO;
  if (mf) {
    if (idx < 0) {
      snprintf(base, sizeof base, "%s", uuid);
      aio_identidade_url(base, &identidade);
      updateScope();
      atualizarRede(1);
    }
  } else if (!entrarUsuario(uuid, senha)) return 0;
  celGeracao = geracao;
  celTentativa++;
  celEstado = 1;
  return 1;
}
int aioui_celular_estado(void) {
  if (!aberto || saindo || celGeracao != geracao || perfil != perfis_ativo() ||
      strcmp(usuario, sessao_usuario())) return 0;
  return celSalvo == CEL_AIO_SINCRONIZANDO ? 1 : celEstado;
}

/* Resposta exclusiva do cofre. Nao usar o rotulo da TV aqui: pode incluir
 * origem, nome personalizado ou variante. A ordem e a da lista nos Ajustes. */
int aioui_celular_resumo(char *dst, size_t n, int listar) {
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (listar && !listaDoPerfil()) return 0;
  int atual = aberto && !saindo && perfil == perfis_ativo() && !strcmp(usuario, sessao_usuario());
  int tentativa = atual && celGeracao == geracao;
  int http = tentativa ? (snap.http[2] >= 400 ? snap.http[2] : snap.http[0]) : 0;
  unsigned rev = addons_versao();
  Jsw w;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "e", aioui_celular_estado());
  jsw_ci(&w, "tentativa", celTentativa);
  jsw_ci(&w, "salvo", tentativa ? celSalvo : 0);
  jsw_ci(&w, "http", http);
  if (listar) {
    jsw_ci(&w, "v", rev);
    jsw_ci(&w, "perfil", perfis_ativo());
    jsw_ci(&w, "aberta", atual && rev == versao ? indice : -1);
    jsw_chave(&w, "l");
    jsw_arr_ini(&w);
    for (int i = 0; i < addons_n(); i++) {
      if (!aioui_detectar(i)) continue;
      jsw_obj_ini(&w);
      jsw_ci(&w, "i", i);
      jsw_ci(&w, "a", !!addons_ativo(i));
      jsw_obj_fim(&w);
    }
    jsw_arr_fim(&w);
  }
  jsw_obj_fim(&w);
  const char *json = jsw_texto_final(&w);
  int ok = json && w.n > 2 && w.n <= n && (!listar || rev == addons_versao());
  if (ok) {
    // O cofre ja escreve o objeto de resposta. Acrescentar so os campos.
    dst[0] = ',';
    memcpy(dst + 1, json + 1, w.n - 2);
    dst[w.n - 1] = 0;
  }
  jsw_livre(&w);
  return ok;
}
