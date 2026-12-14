#include "aiostreamsui.h"
#include "aiojson.h"
#include "aiopair.h"
#include "addons.h"
#include "addonstats.h"
#include "aionotice.h"
#include "ajustes.h"
#include "anim.h"
#include "catalogo.h"
#include "celular.h"
#include "celbotao.h"
#include "descoberta.h"
#include "fileiras.h"
#include "fontefalha.h"
#include "gfx.h"
#include "idioma.h"
#include "js.h"
#include "layout.h"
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
#include "contacache.h"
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
static int dashboardReturn, connectOpen, connectFocus;
#ifdef NV_SHOT_HOOKS
static int connectShot;
#endif
static char connectUrl[512];
static int connectState;
static void manualConnect(void);
// HUB-1 layout, typography, surface tokens, motion (MV-01/MV-02/MV-08) & W1WJJ Pergunta.
#define HUB_RAIL_X           ((float)NV_SP_TV_SAFE)
#define HUB_RAIL_W           104.0f
#define HUB_ISLAND_Y         120.0f
#define HUB_ISLAND_H         880.0f
#define HUB_LIST_X           176.0f
#define HUB_LIST_W           760.0f
#define HUB_INSP_X           960.0f
#define HUB_INSP_W           912.0f
#define HUB_WIDE_W           1696.0f
#define HUB_WIZ_W            1824.0f
#define HUB_W1WJJ_ACT_SLOT_H 72.0f
#define HUB_W1WJJ_ACT_TOP_GAP 12.0f
#define HUB_W1WJJ_BTN_H      60.0f
#define HUB_TOAST_X          176.0f
#define HUB_TOAST_BASE_Y     1032.0f
#define HUB_TOAST_H          48.0f
#define HUB_TOAST_RISE_DY    ((float)NV_MOTION_ENTER_DY)
#define HUB_TOAST_ENTER_MS   240u
#define HUB_TOAST_EXIT_MS    ((unsigned)NV_MOTION_EXIT_MS)
#define HUB_TOAST_TTL_MS     4000u
#define HUB_TOAST_TTL_ACT_MS 8000u
#define HUB_MV01_FOCUS_S     0.160f
#define HUB_MV01_REPEAT_MS   125u
#define HUB_MV02_OUT_S       0.090f
#define HUB_MV02_IN_S        0.220f
#define HUB_MV02_RED_S       0.120f
#define HUB_SKELETON_MIN_MS  300u

static float abertura, corpo=1, corpoIn=1, entradaTempo, scrollFoco, scrollVel;
static float hubShellAlpha = 1.0f;
static int hubDestinoPagina = -1;
static float focoAnim[2][AIO_DETAIL_MAX+40];
static float focoProg[2][AIO_DETAIL_MAX+40];
static float listaPos, deslocamento;
static Uint32 skeletonAteMs, lastRepeatMs;
static char toastTexto[256], toastUltimoMsg[256];
static Uint32 toastIniMs, toastDurMs;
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
static float hubCubicFocus(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  float lo = 0.0f, hi = 1.0f, u = t;
  for (int i = 0; i < 12; i++) {
    u = 0.5f * (lo + hi);
    float iu = 1.0f - u;
    float x = 0.6f * iu * iu * u + u * u * u;
    if (x < t) lo = u; else hi = u;
  }
  float iu = 1.0f - u;
  return 3.0f * iu * u * u + u * u * u;
}
static float hubExpoOut(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return 1.0f - powf(2.0f, -10.0f * t);
}
static void hubToastMostrar(const char *msg, int comAcao, Uint32 agora) {
  if (!msg || !msg[0]) return;
  snprintf(toastTexto, sizeof toastTexto, "%s", msg);
  snprintf(toastUltimoMsg, sizeof toastUltimoMsg, "%s", msg);
  toastIniMs = agora ? agora : 1u;
  toastDurMs = comAcao ? HUB_TOAST_TTL_ACT_MS : HUB_TOAST_TTL_MS;
}
static void hubSkeletonIniciar(Uint32 agora) {
  skeletonAteMs = (agora ? agora : 1u) + HUB_SKELETON_MIN_MS;
}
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
  toastIniMs = 0;
  toastDurMs = 0;
  skeletonAteMs = 0;
  lastRepeatMs = 0;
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
  linkSelecionado = -1;
  linkInstQr = 0;
  memset(focoAnim, 0, sizeof focoAnim);
  memset(focoProg, 0, sizeof focoProg);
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
static int regraSelecionada=-1, evidenciaSelecionada;
static void dashboardMovimento(float dt);
static void movimento(float dt) {
  int red = hubReduzido();
  abertura=t21_entrada(abertura,dt,!saindo);
  dashboardMovimento(dt);
  sidebarOpen=anim_mola(sidebarOpen,lateral?1:0,dt,NV_MOLA_FOCO);
  if (hubPerguntaOpen) {
    hubPerguntaAnim = red ? 1.0f : anim_clamp(hubPerguntaAnim + dt / 0.320f, 0.0f, 1.0f);
  } else if (hubPerguntaAnim > 0.0f) {
    hubPerguntaAnim = red ? 0.0f : anim_clamp(hubPerguntaAnim - dt / 0.140f, 0.0f, 1.0f);
  }
  if(paginaAnterior<0) {
    paginaAnterior=pagina; regraVisivel=regraSelecionada; evidenciaVisivel=evidenciaSelecionada;
    corpo=1; corpoIn=1; entradaTempo=10.0f;
  }
  int mesma=paginaAnterior==pagina && regraVisivel==regraSelecionada && evidenciaVisivel==evidenciaSelecionada;
  if (!mesma) {
    float outDur = red ? (HUB_MV02_RED_S * 0.5f) : HUB_MV02_OUT_S;
    corpo = anim_clamp(corpo - (outDur > 0.0f ? dt / outDur : 1.0f), 0.0f, 1.0f);
    if (corpo <= 0.0f) {
      paginaAnterior=pagina; regraVisivel=regraSelecionada; evidenciaVisivel=evidenciaSelecionada;
      entradaTempo=0; corpoIn=0; scrollFoco=0; scrollVel=0;
      memset(focoAnim,0,sizeof focoAnim);
      memset(focoProg,0,sizeof focoProg);
    }
  } else if (corpoIn < 1.0f) {
    float inDur = red ? (HUB_MV02_RED_S * 0.5f) : HUB_MV02_IN_S;
    corpoIn = anim_clamp(corpoIn + (inDur > 0.0f ? dt / inDur : 1.0f), 0.0f, 1.0f);
    corpo = red ? corpoIn : hubExpoOut(corpoIn);
  } else {
    corpo = 1.0f;
  }
  entradaTempo+=dt;
  if (red) { scrollFoco = (float)(lateral ? 0 : foco); scrollVel = 0.0f; }
  else scrollFoco=anim_mola2(&scrollVel,scrollFoco,lateral?0:foco,dt,NV_MOLA2_SCROLL);
  {
    float step = (dt <= 0.0f || red) ? 1.0f : dt / HUB_MV01_FOCUS_S;
    for (int nav = 0; nav < 2; nav++) {
      for (int i = 0; i < AIO_DETAIL_MAX + 40; i++) {
        float target = (!saindo && lateral == nav && foco == i) ? 1.0f : 0.0f;
        float curP = focoProg[nav][i];
        if (curP == target && focoAnim[nav][i] == target) continue;
        if (target > curP) curP = anim_clamp(curP + step, 0.0f, 1.0f);
        else curP = anim_clamp(curP - step, 0.0f, 1.0f);
        focoProg[nav][i] = curP;
        focoAnim[nav][i] = red ? target : (target > 0.5f ? hubCubicFocus(curP) : 1.0f - hubCubicFocus(1.0f - curP));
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
static char buscaTermo[128];
static AddonAioRequest histCache[10];
static int histCount, histSel = -1;
static int nuvioSyncState;
static atomic_int nuvioSyncBusy;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int ocupado, entregue, entregaInstalar, entregaOp;
static unsigned entregaGeracao;
static AioSnapshot entrega;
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
static void editRefreshCache(void) {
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
    for (int i = 0; i < snap.addons && i < AIO_MAX; i++) {
      if (snap.addon[i].legenda) continue;
      char pPath[48]; snprintf(pPath, sizeof pPath, "presets.%d.enabled", i);
      if (aiojson_node_bool(aiojson_path(dV.root, pPath), &b)) editState.cachedPresetActive[i] = b;
    }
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
  histCount = tot > 10 ? 10 : tot;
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
      pedirJson("GET", url, authUse, scopeUse, NULL, 0, &st, &rt, &body, NULL);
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
      buscarComScope(s, p->base, NULL, NULL, 0, &body, NULL);
      if (body) { aio_manifesto(s, body); free(body); body = NULL; }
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
      if (p->auth[0] && aio_url_mesma_origem(p->host, p->authOrigin))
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
      if (s->valida && !strncmp(ep, "https://", 8) && p->scope[0]) {
        char probeCookie[512] = "";
        snprintf(url, sizeof url, "%s/api/v1/user", ep);
        hasSessionCookie = rede_aio_sessao_cabecalho(p->scope, url, probeCookie, sizeof probeCookie);
        wipeBuf(probeCookie, sizeof probeCookie);
      }

      if (s->valida && p->pendingSessionUpgrade && authorized && !strncmp(ep, "https://", 8) && aio_transporte_permite_edicao()) {
        snprintf(url, sizeof url, "%s/api/v1/user/session", ep);
        static const char sessJson[] = "{\"remember\":false}";
        int sst = 0;
        pedirJson("POST", url, auth, p->scope, sessJson, sizeof sessJson - 1, &sst, NULL, &body, &hdrs);
        if (sst >= 200 && sst < 300 && aio_session_response_valid(body)) {
          char cookieVal[256] = "";
          if (hdrs && aio_extrair_cookie_sessao(hdrs, strlen(hdrs), cookieVal, sizeof cookieVal)) {
            rede_aio_sessao_definir(p->scope, url, cookieVal, -1);
            wipeBuf(cookieVal, sizeof cookieVal);
          }
          hasSessionCookie = 1;
        }
        free(body); body = NULL; free(hdrs); hdrs = NULL;
      }

      if (s->valida && (authorized || hasSessionCookie) && !strncmp(ep, "https://", 8)) {
        snprintf(url, sizeof url, "%s/api/v1/user?raw=true", reqEp);
        const char *hdrAuth = hasSessionCookie ? NULL : auth;
        buscarComScope(s, url, hdrAuth, p->scope[0] ? p->scope : NULL, 2, &body, NULL);
        if (!body && hasSessionCookie && authorized) {
          hasSessionCookie = 0;
          if (p->scope[0]) rede_aio_sessao_limpar(p->scope);
          buscarComScope(s, url, auth, NULL, 2, &body, NULL);
        }
        if (body) {
          aio_configuracao(s, body);
          extractRawUserData(body, strlen(body), &rawCopy, &rawLen, &wParent, &wVariants, wVarSum, sizeof wVarSum);
          if (s->configurada && hasSessionCookie) { wMode = AIO_AUTH_SESSION; wDiscard = 1; }
          else if (s->configurada && authorized) { wMode = AIO_AUTH_BASIC; }
          if (!s->configurada && embedded) { manifestConfig(s, p->base); s->configAccess = AIO_FAILED; }
          wipeBuf(body, strlen(body)); free(body); body = NULL;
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
  if (s) entrega = *s; else memset(&entrega, 0, sizeof entrega);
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
static void dispatchPedido(Pedido *p) {
  pthread_t t;
  ocupado = 1; entregue = 0;
  if (pthread_create(&t, NULL, worker, p)) {
    ocupado = 0;
    if (p->r0Json) { wipeBuf(p->r0Json, p->r0Len); free(p->r0Json); }
    if (p->payloadJson) { wipeBuf(p->payloadJson, p->payloadLen); free(p->payloadJson); }
    wipeBuf(p, sizeof *p); free(p);
  } else pthread_detach(t);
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
  p->op = AIO_OP_INSPECT; p->geracao = ++geracao; p->instalar = install;
  p->diagnostic = pagina == TITULO || pagina == SAUDE; pendente = 0;
  p->authMode = authMode; p->pendingSessionUpgrade = pendingSessionUpgrade;
  pendingSessionUpgrade = 0;
  snprintf(p->base, sizeof p->base, "%s", base);
  snprintf(p->host, sizeof p->host, "%s", host);
  snprintf(p->apiBase, sizeof p->apiBase, "%s", ep);
  snprintf(p->id, sizeof p->id, "%s", alvo);
  snprintf(p->tipo, sizeof p->tipo, "%s", tipo);
  snprintf(p->auth, sizeof p->auth, "%s", configAuth);
  snprintf(p->authOrigin, sizeof p->authOrigin, "%s", configOrigin);
  snprintf(p->authApiBase, sizeof p->authApiBase, "%s", configApiBase);
  snprintf(p->scope, sizeof p->scope, "%s", sessScope);
  dispatchPedido(p);
  pthread_mutex_unlock(&trava);
}
static void *nuvioSyncThread(void *arg) {
  char *payload = arg;
  char token[1024];
  int ok = 0;
  if (payload && sessao_logada() && nuvem_pronta() && sessao_token_copiar(token, sizeof token)) {
    int st = 0;
    char *resp = nuvem_post("/rest/v1/addons", payload, token, &st);
    if (st >= 200 && st < 300) ok = 1;
    else if (st == 401) sessao_token_recusado(token);
    free(resp);
    wipeBuf(token, sizeof token);
  }
  pthread_mutex_lock(&trava);
  nuvioSyncState = ok ? 1 : 2;
  atomic_fetch_sub_explicit(&nuvioSyncBusy, 1, memory_order_seq_cst);
  pthread_mutex_unlock(&trava);
  free(payload);
  return NULL;
}
static void guardarInstalacao(void) {
  static AddonRemoto lista[128];
  int n = addons_exportar(lista, 128);
  Jsw w; jsw_iniciar(&w); jsw_arr_ini(&w);
  for (int i = 0; i < n; i++) {
    const char *longa = nv_longa_bruto(lista[i].url);
    jsw_obj_ini(&w);
    jsw_cs(&w, "url", longa ? longa : lista[i].url);
    jsw_cs(&w, "name", lista[i].nome);
    jsw_cb(&w, "enabled", lista[i].ativo);
    jsw_obj_fim(&w);
  }
  jsw_arr_fim(&w);
  const char *body = jsw_texto_final(&w);
  if (body) contacache_gravar(CC_ADDONS_APLICADOS, perfis_ativo_addons(), sessao_usuario()[0] ? sessao_usuario() : "@local", body);
  jsw_livre(&w); memset(lista, 0, sizeof lista);

  if (indice >= 0 && sessao_logada() && nuvem_pronta()) {
    const char *rawUrl = addons_base(indice);
    const char *longa = nv_longa_bruto(rawUrl);
    const char *dono = perfis_dono();
    Jsw nw; jsw_iniciar(&nw); jsw_obj_ini(&nw);
    if (dono && *dono) jsw_cs(&nw, "user_id", dono);
    jsw_ci(&nw, "profile_id", perfis_ativo_addons());
    jsw_cs(&nw, "name", addons_nome(indice)[0] ? addons_nome(indice) : "AIOStreams");
    jsw_cs(&nw, "url", longa ? longa : rawUrl);
    jsw_cb(&nw, "enabled", 1);
    jsw_ci(&nw, "sort_order", indice);
    jsw_obj_fim(&nw);
    const char *nb = jsw_texto_final(&nw);
    char *copy = nb ? strdup(nb) : NULL;
    jsw_livre(&nw);
    if (copy) {
      atomic_fetch_add_explicit(&nuvioSyncBusy, 1, memory_order_seq_cst);
      pthread_t nt;
      if (pthread_create(&nt, NULL, nuvioSyncThread, copy)) {
        atomic_fetch_sub_explicit(&nuvioSyncBusy, 1, memory_order_seq_cst);
        free(copy);
      } else pthread_detach(nt);
    }
  }
}
static void secLiberar(void);
static void subEditReset(void);
static void fechar(void) {
  saindo = 1; geracao++; pendente = 0; celular_fechar(); aiopair_close(); connectOpen = 0;
  hubPerguntaOpen = 0; hubPerguntaAnim = 0.0f; toastTexto[0] = toastUltimoMsg[0] = 0;
  skeletonAteMs = 0; railOriginPage = -1; railOriginFoco = 0;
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
  if (!editState.r0Json || !aio_transporte_permite_edicao()) return 0;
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
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!editEnsureDraft() || !editRecordPath(dotPath)) return 0;
  int fallback = (!strncmp(dotPath, "presets.", 8) && !strstr(dotPath, ".options.")) ? 1 : 0;
  return editToggleBoolDef(dotPath, fallback);
}
static int editToggleBoolDef(const char *dotPath, int fallback) {
  if (!aio_transporte_permite_edicao()) {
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
static void startMutationPedido(int op, int forceOverwrite) {
  const char *ep = apiBase[0] ? apiBase : host;
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return;
  }
  if (rateCooldownRemaining(ep, 2, SDL_GetTicks()) > 0) return;
  pthread_mutex_lock(&trava);
  if (ocupado) { pthread_mutex_unlock(&trava); return; }
  Pedido *p = calloc(1, sizeof *p);
  if (!p) { pthread_mutex_unlock(&trava); return; }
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
    if (p->r0Json && p->payloadJson) {
      memcpy(p->r0Json, editState.r0Json, editState.r0Len); p->r0Json[editState.r0Len] = 0; p->r0Len = editState.r0Len;
      memcpy(p->payloadJson, editState.draftJson, editState.draftLen); p->payloadJson[editState.draftLen] = 0; p->payloadLen = editState.draftLen;
    }
    p->nTouched = editState.nTouched;
    memcpy(p->touchedPaths, editState.touchedPaths, sizeof p->touchedPaths);
  } else if (op == AIO_OP_UNDO_SAVE && editState.undoR0Json && editState.undoAppliedJson) {
    p->r0Json = malloc(editState.undoAppliedLen + 1);
    p->payloadJson = malloc(editState.undoR0Len + 1);
    if (p->r0Json && p->payloadJson) {
      memcpy(p->r0Json, editState.undoAppliedJson, editState.undoAppliedLen); p->r0Json[editState.undoAppliedLen] = 0; p->r0Len = editState.undoAppliedLen;
      memcpy(p->payloadJson, editState.undoR0Json, editState.undoR0Len); p->payloadJson[editState.undoR0Len] = 0; p->payloadLen = editState.undoR0Len;
    }
    p->nTouched = editState.nUndoPaths;
    memcpy(p->touchedPaths, editState.undoPaths, sizeof p->touchedPaths);
  }
  dispatchPedido(p);
  pthread_mutex_unlock(&trava);
}
static void startCreateAccount(const char *password) {
  const char *ep = apiBase[0] ? apiBase : host;
  if (!aio_transporte_permite_edicao()) {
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
  snprintf(mensagem, sizeof mensagem, "%s", i18n("Criando configuração…"));
  dispatchPedido(p);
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
      dispatchPedido(p);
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
  sidebarOpen=0; dashboardReturn=connectOpen=dashboardFoco=0;
  freeStatusCat();
  subEditReset();
  clearAuthorization();
  aberto=1; geracao++; foco=0; lateral=0; entrada=pendente=0; indice=i;
  if (i >= 0) { instanciaSelecionada = i; instanciaVersao = addons_versao(); }
  alvo[0]=0; proximaConsulta=0; proximaEp[0]=0; buscaTermo[0]=0; histCount=0; histSel=-1; nuvioSyncState=0;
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
    pagina=PAINEL; atualizarRede(0);
    loadHistory();
  } else {
    updateScope();
    pagina=SEM;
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
  if (p != pagina && historyCount < 64) {
    history[historyCount].page=pagina; history[historyCount].focus=foco;
    history[historyCount++].side=lateral;
  }
  pagina=p; foco=0; lateral=0; navigationCount=0; mensagem[0]=0;
  subEditReset();
  regraSelecionada=-1; linkSelecionado=-1; linkInstQr=0; evidenciaSelecionada=0; tituloPointOff=0; celular_fechar();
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
  teclado_abrir_com(titulo, dica, lim, alfa, NULL);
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
  if(pagina==SERVICOS) return 6;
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
    return 11;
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
static void connectStart(void) {
  connectUrl[0]=0;
  aiopair_start_escopo(host, apiBase);
  connectState=aiopair_state(connectUrl,sizeof connectUrl);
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
    else { connectOpen=1; connectFocus=0; connectStart(); }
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
    else mudar(foco==4?IMPORTAR:PRONTO);
  }
  else if(pagina==IMPORTAR) {
    if(foco==0) {
      if(celular_disponivel() && celular_abrir(i18n("Link de instalação"))) entrada=3;
      else campo(3);
    } else if(foco==1) {
      celular_fechar(); entrada=0; mensagem[0]=0;
      if(historyCount) {
        historyCount--; pagina=history[historyCount].page;
        foco=history[historyCount].focus; lateral=history[historyCount].side;
        navigationCount=0;
        if(pagina==PAINEL) dashboardReturn=0;
      } else mudar(SERVICOS);
    } else campo(3);
  } else if(pagina==PRONTO) mudar(snap.valida?(foco?CATALOGOS:PAINEL):(foco?SERVICOS:IMPORTAR));
  else if(pagina==PAINEL) {
    if(foco<6) {
      static const int pages[]={FONTES, FILTROS, CATALOGOS, SAUDE, CONTA, AVANCADO};
      if(!snap.valida && foco!=4) {
        int cool = rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks());
        if (cool > 0) {
          rateCooldownClear(apiBase[0]?apiBase:host);
          snprintf(mensagem, sizeof mensagem, "%s", i18n("Espera cancelada."));
        }
        geracao++; hubSkeletonIniciar(SDL_GetTicks()); atualizarRede(0);
      } else if(!snap.configurada && (foco==0 || foco==1 || foco==5)) {
        foco=9; acao();
      } else {
        mudar(pages[foco]);
      }
    }
    else if(foco==6) campo(2);
    else if(foco==7) { geracao++; hubSkeletonIniciar(SDL_GetTicks()); atualizarRede(0); }
    else if(foco==8) fechar();   // back to Complementos, where this screen opens from
    else if(foco==9) { connectOpen=1; connectFocus=0; connectStart(); }
    else {
      if (rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks()) > 0) {
        rateCooldownClear(apiBase[0]?apiBase:host);
        snprintf(mensagem, sizeof mensagem, "%s", i18n("Espera cancelada."));
      }
      geracao++; hubSkeletonIniciar(SDL_GetTicks()); atualizarRede(0);
    }
  } else if(pagina==CONTA) {
    int inst[64], ni = aioui_instancias(inst, 64);
    int multi = ni > 1 ? (ni > 64 ? 64 : ni) : 0;
    if (foco < multi) { aioui_selecionar_instancia(inst[foco]); }
    else {
      int btn = foco - multi;
      if (btn == 0) { connectOpen=1; connectFocus=0; connectStart(); }
      else if (btn == 1) campo(7); // Create new config via POST /api/v1/user
      else if (btn == 2) startLogoutSession();
      else if (btn == 3 && editPendingCount() > 0) mudar(REVISAR);
      else if (btn == 4 && editUndoAvailable(SDL_GetTicks())) startMutationPedido(AIO_OP_UNDO_SAVE, 0);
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
    if (hubFontesFechada() && foco == 0) { connectOpen=1; connectFocus=0; connectStart(); return; }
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
      if (foco == 0) { geracao++; atualizarRede(0); editDiscard(); mudar(CONTA); }
      else if (foco == 1) startMutationPedido(editState.conflictOp == AIO_OP_UNDO_SAVE ? AIO_OP_UNDO_SAVE : AIO_OP_APPLY_DRAFT, 1);
      else { editDiscard(); mudar(CONTA); }
    } else {
      if (foco == 0) startMutationPedido(AIO_OP_APPLY_DRAFT, 0);
      else { editDiscard(); mudar(CONTA); }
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
    if (searchNeedsAuth) { if (foco == 0) { connectOpen=1; connectFocus=0; connectStart(); } else campo(2); return; }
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
      startQueryPedido(AIO_OP_HEALTH_TEST);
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
  aiopair_close(); connectOpen=0; entrada=4;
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
  historyCount=0;
  if(target!=PAINEL) { history[0].page=PAINEL; history[0].focus=dashboardFoco; history[0].side=0; historyCount=1; }
  pagina=target; dashboardReturn=0; mensagem[0]=0;
  subEditReset();
  regraSelecionada=-1; linkSelecionado=-1; linkInstQr=0; evidenciaSelecionada=0; tituloPointOff=0; celular_fechar();
}
static int dashboardCompleto(void);
static int cabecalhoIds(int *ids);
static int dashboardCta(void);
static int dashboardVis[6]={4,4,4,4,4,4};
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
void aioui_evento(const SDL_Event *e) {
  if(!aberto) return;
  if(saindo) return;
  if(teclado_aberto()) { teclado_evento(e); return; }
  if(e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
  if (e->key.repeat && (k == SDLK_UP || k == SDLK_DOWN)) {
    Uint32 agora = SDL_GetTicks();
    if (agora - lastRepeatMs < HUB_MV01_REPEAT_MS) return;
    lastRepeatMs = agora;
  }
  if (hubPerguntaOpen) {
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
  if (entrada == 30) {
    if (nv_tecla_voltar(e)) {
      celb_fechar_dono(CELB_TECLADO);
      entrada = subInputKind = 0;
      mensagem[0] = 0;
    }
    return;
  }
  if(connectOpen) {
    if(nv_tecla_voltar(e)) { aiopair_close(); connectOpen=0; }
    else if(k==SDLK_LEFT || k==SDLK_UP) connectFocus=0;
    else if(k==SDLK_RIGHT || k==SDLK_DOWN) connectFocus=1;
    else if((k==SDLK_RETURN || k==SDLK_KP_ENTER) && !e->key.repeat) {
      if(connectFocus) manualConnect();
      else if(connectState==AIOPAIR_SYNCED) { connectOpen=0; aiopair_close(); }
      else connectStart();
    }
    return;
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
      historyCount--; pagina=history[historyCount].page;
      foco=history[historyCount].focus; lateral=history[historyCount].side;
      navigationCount=0; celular_fechar(); mensagem[0]=0;
      if(pagina==PAINEL) dashboardReturn=0;
    } else fechar();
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
    else if(pagina==FILTROS) total=regraSelecionada>=0?nConteudo()-1:11;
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
static void receber(const char *texto) {
  if (entrada >= 20) { subReceber(texto); entrada = subInputKind = 0; return; }
  char origem[256] = "", api[1024] = "";
  if(entrada==4) {
    if(!texto[0] || strlen(texto)>=sizeof configUuid || strspn(texto,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=strlen(texto)) return;
    snprintf(configUuid,sizeof configUuid,"%s",texto);
    entrada=5;
    teclado_abrir_com(i18n("Senha do AIOStreams"),i18n("Credenciais ocultas"),768, AIO_ALFA_SENHA, NULL);
    teclado_mascarar(1); teclado_tipo(TECLADO_TIPO_SENHA); return;
  } else if(entrada==5) {
    char credentials[1024];
    snprintf(credentials,sizeof credentials,"%s:%s",configUuid,texto);
    if(texto[0] && !strncmp(host,"https://",8) && aio_basic(credentials,configAuth,sizeof configAuth)) {
      snprintf(configOrigin,sizeof configOrigin,"%s",host);
      snprintf(configApiBase,sizeof configApiBase,"%s",apiBase[0]?apiBase:host);
      pendingSessionUpgrade = 1;
      geracao++; atualizarRede(0);
    }
    wipeBuf(credentials,sizeof credentials); wipeBuf(configUuid,sizeof configUuid);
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
    snprintf(base,sizeof base,"%s",texto);
    if (!aio_identidade_url(base, &identidade)) memset(&identidade, 0, sizeof identidade);
    instanceHost(api); qrAtual(); geracao++; atualizarRede(1);
  } else snprintf(mensagem,sizeof mensagem,"%s",i18n("Link inválido. Copie o manifesto em Salvar e instalar no AIOStreams."));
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
  if(connectOpen) {
#ifdef NV_SHOT_HOOKS
    if(!connectShot)
#endif
    connectState=aiopair_state(connectUrl,sizeof connectUrl);
    char auth[2048],origin[256];
    if(aiopair_take(auth,sizeof auth,origin,sizeof origin)) {
      if(!strcasecmp(host,origin)) {
        snprintf(configAuth,sizeof configAuth,"%s",auth);
        snprintf(configOrigin,sizeof configOrigin,"%s",origin);
        snprintf(configApiBase,sizeof configApiBase,"%s",apiBase[0]?apiBase:host);
        pendingSessionUpgrade = 1;
        geracao++; atualizarRede(0);
      }
      wipeBuf(auth,sizeof auth); wipeBuf(origin,sizeof origin);
    }
  }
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
  int syncPendente = 0;
  pthread_mutex_lock(&trava);
  if(entregue) {
    if(entregaGeracao==geracao) {
      const char *ep = apiBase[0] ? apiBase : host;
      if (entregaStatusCat) { freeStatusCat(); editState.statusCat = entregaStatusCat; entregaStatusCat = NULL; }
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
          desc_repetir(); desc_remontar_fileiras();
          if (pagina == REVISAR) mudar(CONTA);
        } else {
          snprintf(mensagem, sizeof mensagem, i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."), entrega.http[2]);
        }
      } else if (entregaOp != AIO_OP_LOGOUT_SESSION) {
        AioSnapshot *prevSnap = NULL;
        int prevValid = snap.valida;
        if (entregaOp == AIO_OP_CREATE_USER && prevValid && !entrega.catalogos) {
          prevSnap = malloc(sizeof *prevSnap);
          if (prevSnap) *prevSnap = snap;
        }
        snap=entrega; ultimaAtualizacao=time(NULL); trace();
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
          // Rascunho em edicao: manter a baseline original preserva a deteccao
          // de conflito no Apply; o refresh entra apos salvar ou descartar.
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
        if((configAuth[0] || authMode != AIO_AUTH_NONE) && snap.configAccess==AIO_RESTRICTED) {
          clearAuthorization();
          editRefreshCache();
          snprintf(mensagem,sizeof mensagem,"%s",i18n("Acesso recusado. Confira UUID e senha."));
        }
        if(!snap.valida && entregaOp != AIO_OP_CREATE_USER) snprintf(mensagem,sizeof mensagem,"%s",i18n("Manifesto indisponível, inválido ou ainda exige configuração."));
        else if(entregaInstalar) {
          if(addons_adicionar("AIOStreams",entregaBase)) {
            indice=addons_n()-1; instanciaSelecionada = indice; versao=addons_versao(); instanciaVersao = versao;
            syncPendente = 1; desc_repetir(); mudar(PRONTO);
          } else snprintf(mensagem,sizeof mensagem,"%s",i18n("AIOStreams já instalado ou lista cheia."));
        }
      }
      if (nuvioSyncState == 1) { nuvioSyncState = 0; snprintf(mensagem, sizeof mensagem, "%s", i18n("Sincronizado na conta Nuvio.")); }
      else if (nuvioSyncState == 2) { nuvioSyncState = 0; snprintf(mensagem, sizeof mensagem, "%s", i18n("Salvo localmente; não foi possível sincronizar na conta Nuvio.")); }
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
    memset(&entrega,0,sizeof entrega); memset(entregaBase,0,sizeof entregaBase); entregue=0;
  } else {
    if (nuvioSyncState == 1) { nuvioSyncState = 0; snprintf(mensagem, sizeof mensagem, "%s", i18n("Sincronizado na conta Nuvio.")); }
    else if (nuvioSyncState == 2) { nuvioSyncState = 0; snprintf(mensagem, sizeof mensagem, "%s", i18n("Salvo localmente; não foi possível sincronizar na conta Nuvio.")); }
  }
  pthread_mutex_unlock(&trava);
  // guardarInstalacao toma addonTrava: chamar FORA de `trava` para nao
  // deadlock com addonsui/addons_tentar_de_novo (ordem inversa de travas).
  if (syncPendente) guardarInstalacao();
  iniciarRede();
}

// Rendering is fixed-cost per visible page: no network, JSON, regex or allocation.
static const float aioTexto[3] = { GFX_TOK_RGB(NV_C_GLASS_FG) };
static const float aioOk[3]    = { GFX_TOK_RGB(NV_C_STATUS_GREEN) };
static const float aioErr[3]   = { GFX_TOK_RGB(NV_C_STATUS_RED) };
static const float aioWarn[3]  = { GFX_TOK_RGB(NV_C_STATUS_YELLOW) };

static unsigned hubFocusTok(void) { return hubVidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS; }
static unsigned hubChipTok(void) { return hubVidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP; }
static unsigned hubKeyTok(void) { return hubVidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY; }
static unsigned hubSegOnTok(void) { return hubVidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON; }
static unsigned hubCardTok(void) { return hubVidro() ? NV_C_CARD_SOFT : NV_C_SOLID_INFO; }
static unsigned hubStrokeTok(void) { return hubVidro() ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE; }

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
  float scale = gfx_escala_txt();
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
static float largura(TxtEstilo e, const char *s) {
  if (!s || !s[0]) return 0.0f;
  float scale = gfx_escala_txt();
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
static void texto(TxtEstilo e, const char *s, float x, float y, float w, int cor) {
  if (e == TXT_ILHA_SUB) e = TXT_ILHA_SUB_L;
  float a = (float)cor / 255.0f;
  hubTxtBruta(e, s, x, y, w, NV_C_GLASS_FG, a > 0.85f ? 1.0f : a, 0);
}
static float txtCor(TxtEstilo e, const char *s, float x, float y, float w, const float *c, float a, int direita) {
  float alpha = anim_clamp(a, 0.0f, 1.0f);
  if (alpha <= 0.002f || !s || !s[0]) return 0.0f;
  float scale = gfx_escala_txt();
  TXT_INI();
  TxtLinha l = txt_linha_corta_bruta(e, s, (int)(c[0]*255), (int)(c[1]*255), (int)(c[2]*255), 255, w / scale);
  float lw = l.w * scale;
  txt_desenhar_alpha(l, (direita ? x - lw : x) / scale, y / scale, alpha);
  TXT_FIM();
  return lw;
}
static float blocoEstilo(TxtEstilo estilo, const char *s, float x, float y, float w, float leading, int linhas) {
  float scale = gfx_escala_txt();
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
static void click(int i, int b) { pointer(i, b); acao(); }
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
  if (f <= 0.002f) return;
  hubCor(r, raioPx, hubFocusTok(), f * alpha);
  if (ringOk) hubAnel(r, raioPx, 2.0f, NV_C_TEXT_PRIMARY, 0.95f * f * alpha);
}
static void hubCardSurface(GfxRect r, float raioPx, float alpha) {
  hubCor(r, raioPx, hubCardTok(), alpha);
  hubAnel(r, raioPx, 1.0f, hubStrokeTok(), 0.45f * alpha);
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
static void disco(const char *icone, float x, float y, float d) {
  hubCor((GfxRect){x, y, d, d}, NV_R_COMPACT, hubKeyTok(), 1.0f);
  gfx_icone((GfxRect){x + d * 0.25f, y + d * 0.25f, d * 0.5f, d * 0.5f}, icone, GFX_TOK_RGB(NV_C_GLASS_FG), .9f);
}
static float hubPillButton(int id, const char *nome, const char *ic, float x, float y, float h, int accent, float focusVal, float alpha, int clickable) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float tw = largura(est, nome);
  float w = tw + (ic ? 76.0f : 52.0f);
  GfxRect r = {x, y, w, h};
  if (accent) {
    float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
    gfx_cor(r, hubRaio(h, NV_R_PILL), ar, ag, ab, alpha);
  } else {
    hubCor(r, NV_R_PILL, hubChipTok(), alpha);
    hubFocusSurface(r, NV_R_PILL, focusVal, alpha, !hubPerguntaOpen);
  }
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
// P2 TV parity: Ghost / secondary actions have zero resting surface box, and visible row-focus + 2px ring when focused.
static float hubGhostButton(int id, const char *nome, const char *ic, float x, float y, float h, float focusVal, float alpha, int clickable) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float tw = largura(est, nome);
  float w = tw + (ic ? 72.0f : 44.0f);
  GfxRect r = {x, y, w, h};
  if (focusVal > 0.002f) {
    hubCor(r, NV_R_PILL, hubFocusTok(), focusVal * alpha);
    hubAnel(r, NV_R_PILL, 2.0f, NV_C_TEXT_PRIMARY, 0.95f * focusVal * alpha);
  }
  float ix = x + 20.0f;
  if (ic) {
    gfx_icone((GfxRect){ix, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, ic, GFX_TOK_RGB(NV_C_GLASS_FG), alpha * (0.82f + 0.18f * focusVal));
    ix += 30.0f;
  }
  hubTxtBruta(est, nome, ix, y + (h - 26.0f) * 0.5f, tw + 8.0f, NV_C_TEXT_PRIMARY, alpha * (0.86f + 0.14f * focusVal), 0);
  if (clickable && id >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, pointer, click, id, 0);
  return w;
}
static void hubModalButton(GfxRect r, const char *nome, int focused, float alpha) {
  if (alpha <= 0.002f) return;
  if (focused) {
    gfx_sombra_sob((GfxRect){r.x - 10.0f, r.y - 2.0f, r.w + 20.0f, r.h + 20.0f}, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.35f * alpha, r, hubRaio(r.h, NV_R_PILL) * r.h, alpha);
    hubCor(r, NV_R_PILL, NV_C_GLASS_FG, alpha);
  }
  TxtEstilo est = hubPapel(focused ? NV_TXT_LABEL_SIZE : NV_TXT_BODY_L_SIZE,
                           focused ? NV_TXT_LABEL_WEIGHT : NV_TXT_BODY_L_WEIGHT);
  float tw = fminf(largura(est, nome), r.w - 32.0f);
  hubTxtBruta(est, nome, r.x + (r.w - tw) * 0.5f, r.y + (r.h - 26.0f) * 0.5f, r.w - 32.0f,
              focused ? NV_C_GLASS_BG : NV_C_TEXT_PRIMARY, focused ? alpha : (0.84f * alpha), 0);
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
// Onboarding Wizard (HW-01..HW-05): single 1824x880 island at {48, 120}.
static void setup(void) {
  GfxRect island = {HUB_RAIL_X, HUB_ISLAND_Y, HUB_WIZ_W, HUB_ISLAND_H};
  plrui_material(island, NV_R_ISLAND, 0, 1.0f);
  hubCor((GfxRect){704.0f, 168.0f, 1.0f, 784.0f}, 0, NV_C_GLASS_DIVIDER, 1.0f);

  hubCor((GfxRect){112.0f, 168.0f, 60.0f, 60.0f}, NV_R_CARD, hubKeyTok(), 1.0f);
  GLuint logo = tex_obter(arteLogo);
  if (logo) gfx_rect((GfxRect){120.0f, 176.0f, 44.0f, 44.0f}, logo, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, 1);
  else gfx_icone((GfxRect){126.0f, 182.0f, 32.0f, 32.0f}, "aj_sparkles", 1, 1, 1, 0.92f);
  hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), "AIOStreams", 188.0f, 166.0f, 460.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
  hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Um addon, todas as suas fontes"), 188.0f, 206.0f, 460.0f, NV_C_GLASS_MUT, 1.0f, 0);

  int step = pagina == PRONTO ? 2 : (pagina == IMPORTAR || pagina == SERVICOS) ? 1 : 0;
  char kicker[96];
  snprintf(kicker, sizeof kicker, "%s · %d / 3", i18n("CONFIGURAR"), step + 1);
  hubTxtBruta(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), kicker, 112.0f, 266.0f, 520.0f, NV_C_TEXT_DIM, 1.0f, 0);

  const char *heroKey = pagina == SEM ? "Escolha como conectar"
    : pagina == INSTANCIA ? "Escolha uma instância pública."
    : pagina == SERVICOS ? "Configure no celular. A TV acompanha."
    : pagina == IMPORTAR ? (mensagem[0] ? "Quase lá. Falta o link certo." : "Cole seu link de instalação.")
    : "Pronto. Suas fontes já aparecem nos títulos.";
  blocoEstilo(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n(heroKey), 112.0f, 304.0f, 540.0f, 48.0f, 4);

  const char *steps[] = {i18n("Escolha sua instância"), i18n("Conecte e configure"), i18n("Valide nesta TV")};
  for (int i = 0; i < 3; i++) {
    float sy = 812.0f + i * 48.0f;
    int done = (pagina == PRONTO) ? 1 : (i < step);
    int active = (pagina == PRONTO) ? 0 : (i == step);
    GfxRect cr = {112.0f, sy, 28.0f, 28.0f};
    if (done) {
      hubCor(cr, NV_R_PILL, hubSegOnTok(), 1.0f);
      gfx_icone((GfxRect){118.0f, sy + 6.0f, 16.0f, 16.0f}, "aj_check", hubR(NV_C_TEXT_PRIMARY), hubG(NV_C_TEXT_PRIMARY), hubB(NV_C_TEXT_PRIMARY), 0.95f);
    } else if (active) {
      hubAnel(cr, NV_R_PILL, 2.0f, NV_C_TEXT_PRIMARY, 0.95f);
      char nstr[16]; snprintf(nstr, sizeof nstr, "%d", i + 1);
      TxtEstilo ns = hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT);
      hubTxtBruta(ns, nstr, 126.0f - largura(ns, nstr) * 0.5f, sy + 5.0f, 20.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    } else {
      hubCor(cr, NV_R_PILL, hubKeyTok(), 1.0f);
      char nstr[16]; snprintf(nstr, sizeof nstr, "%d", i + 1);
      TxtEstilo ns = hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT);
      hubTxtBruta(ns, nstr, 126.0f - largura(ns, nstr) * 0.5f, sy + 5.0f, 20.0f, NV_C_TEXT_DIM, 1.0f, 0);
    }
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, active ? NV_TXT_LABEL_WEIGHT : NV_TXT_BODY_WEIGHT), steps[i], 154.0f, sy + 1.0f, 500.0f, active ? NV_C_TEXT_PRIMARY : NV_C_TEXT_DIM, 1.0f, 0);
  }

  float rx = 752.0f, rw = 1056.0f;
  const char *rTitle = pagina == SEM ? i18n("Como você quer começar?")
    : pagina == INSTANCIA ? i18n("Instâncias")
    : pagina == SERVICOS ? i18n("Configurar no celular")
    : pagina == IMPORTAR ? i18n("Link de instalação")
    : i18n("AIOStreams adicionado");
  hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), rTitle, rx, 168.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);

  if (pagina == SEM) {
    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("O celular faz o ajuste fino; a TV só valida e aplica."), rx, 218.0f, rw, NV_C_GLASS_MUT, 1.0f, 0);
    const char *ic0[] = {"aj_globe", "aj_server"};
    const char *nm0[] = {i18n("Instância pública"), i18n("Meu servidor")};
    const char *sb0[] = {i18n("Escolher um servidor pronto · recomendado"), i18n("Digitar URL própria · com HTTPS")};
    for (int i = 0; i < 2; i++) {
      float ry = 268.0f + i * 96.0f, alpha = itemInicio(0, i, &ry);
      GfxRect row = {rx, ry, rw, 84.0f};
      hubFocusSurface(row, NV_R_CARD, focoDe(i, 0), 1.0f, 1);
      disco(ic0[i], rx + 18.0f, ry + 18.0f, 48.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), nm0[i], rx + 84.0f, ry + 15.0f, rw - 160.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), sb0[i], rx + 84.0f, ry + 47.0f, rw - 160.0f, NV_C_GLASS_MUT, 1.0f, 0);
      gfx_icone((GfxRect){rx + rw - 42.0f, ry + 31.0f, 22.0f, 22.0f}, "aj_chevron-right", 1, 1, 1, 0.65f);
      ponteiro_alvo(row.x, row.y, row.w, row.h, pointer, click, i, 0);
      gfx_opacidade_grupo = alpha;
    }
    {
      float ry = 460.0f, alpha = itemInicio(0, 2, &ry);
      GfxRect row = {rx, ry, rw, 84.0f};
      hubFocusSurface(row, NV_R_CARD, focoDe(2, 0), 1.0f, 1);
      disco("aj_link", rx + 18.0f, ry + 18.0f, 48.0f);
      hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Já tenho o link"), rx + 84.0f, ry + 15.0f, rw - 160.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Colar manifesto em Salvar e instalar"), rx + 84.0f, ry + 47.0f, rw - 160.0f, NV_C_GLASS_MUT, 1.0f, 0);
      gfx_icone((GfxRect){rx + rw - 42.0f, ry + 31.0f, 22.0f, 22.0f}, "aj_chevron-right", 1, 1, 1, 0.65f);
      ponteiro_alvo(row.x, row.y, row.w, row.h, pointer, click, 2, 0);
      gfx_opacidade_grupo = alpha;
    }
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Escolher", "Gerenciar add-ons"};
      plrui_dicas(k, l, 2, rx, 944.0f, 0, 1.0f);
    }
  } else if (pagina == INSTANCIA) {
    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("7 conhecidas · 4 por página"), rx, 218.0f, rw, NV_C_GLASS_MUT, 1.0f, 0);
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
      float ry = 264.0f + slot * 92.0f, alpha = itemInicio(0, slot, &ry);
      GfxRect row = {rx, ry, rw, 80.0f};
      hubFocusSurface(row, NV_R_CARD, focoDe(idx, 0), 1.0f, 1);
      monograma(nm, rx + 16.0f, ry + 16.0f, 48.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), nm, rx + 82.0f, ry + 15.0f, rw - 280.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), hostDom, rx + 82.0f, ry + 45.0f, rw - 280.0f, NV_C_GLASS_MUT, 1.0f, 0);
      if (isSel) hubSelo(rx + rw - 16.0f, ry + 25.0f, i18n("Selecionada"), 0, 0, NV_C_TEXT_PRIMARY, hubSegOnTok(), 1.0f, 1, 0);
      else if (isNightly) hubSelo(rx + rw - 16.0f, ry + 25.0f, i18n("Nightly"), 0, 0, NV_C_TEXT_PRIMARY, hubChipTok(), 1.0f, 1, 0);
      else if (isRestricted) hubSelo(rx + rw - 16.0f, ry + 25.0f, i18n("Restrita"), 0, 0, NV_C_STATUS_YELLOW, hubChipTok(), 1.0f, 1, 0);
      ponteiro_alvo(row.x, row.y, row.w, row.h, pointer, click, idx, 0);
      gfx_opacidade_grupo = alpha;
    }
    float dcx = rx + rw * 0.5f - 14.0f;
    hubCor((GfxRect){dcx, 650.0f, 10.0f, 10.0f}, NV_R_PILL, !maisHosts ? NV_C_TEXT_PRIMARY : NV_C_GLASS_SEG_ON, 1.0f);
    hubCor((GfxRect){dcx + 18.0f, 650.0f, 10.0f, 10.0f}, NV_R_PILL, maisHosts ? NV_C_TEXT_PRIMARY : NV_C_GLASS_SEG_ON, 1.0f);
    {
      GfxRect docR = {rx, 684.0f, rw, 76.0f};
      hubFocusSurface(docR, NV_R_CARD, focoDe(10, 0), 1.0f, 1);
      disco("aj_book-open", rx + 16.0f, 698.0f, 48.0f);
      hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n(maisHosts ? "Voltar às instâncias principais" : "Também na documentação"), rx + 82.0f, 697.0f, rw - 140.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), "Kuu’s, ATBP Hosting, Omni’s", rx + 82.0f, 727.0f, rw - 140.0f, NV_C_GLASS_MUT, 1.0f, 0);
      gfx_icone((GfxRect){rx + rw - 42.0f, 711.0f, 22.0f, 22.0f}, "aj_chevron-right", 1, 1, 1, 0.65f);
      ponteiro_alvo(docR.x, docR.y, docR.w, docR.h, pointer, click, 10, 0);
    }
    float bx = rx;
    bx += hubGhostButton(7, i18n("Meu servidor"), "aj_server", bx, 856.0f, 52.0f, focoDe(7, 0), 1.0f, 1) + 12.0f;
    bx += hubGhostButton(8, i18n("Já tenho o link"), "aj_link", bx, 856.0f, 52.0f, focoDe(8, 0), 1.0f, 1) + 12.0f;
    hubGhostButton(9, i18n("Continuar"), "aj_arrow-right", bx, 856.0f, 52.0f, focoDe(9, 0), 1.0f, 1);
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "▼", "Voltar"}, *l[] = {"Escolher", "Próxima página", "Como começar"};
      plrui_dicas(k, l, 3, rx, 944.0f, 0, 1.0f);
    }
  } else if (pagina == SERVICOS) {
    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Quatro passos na página oficial do AIOStreams"), rx, 218.0f, rw, NV_C_GLASS_MUT, 1.0f, 0);
    const char *steps4[] = {i18n("Serviços"), i18n("Add-ons"), i18n("Filtros e ordenação"), i18n("Formatador")};
    for (int i = 0; i < 4; i++) {
      float sy = 276.0f + i * 74.0f, alpha = itemInicio(0, i, &sy);
      GfxRect sr = {rx, sy, rw, 58.0f};
      hubFocusSurface(sr, NV_R_CARD, focoDe(i, 0), 1.0f, 1);
      hubCor((GfxRect){rx + 12.0f, sy + 13.0f, 32.0f, 32.0f}, NV_R_PILL, hubKeyTok(), 1.0f);
      char ns[16]; snprintf(ns, sizeof ns, "%d", i + 1);
      TxtEstilo ne = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
      hubTxtBruta(ne, ns, rx + 28.0f - largura(ne, ns) * 0.5f, sy + 18.0f, 20.0f, NV_C_TEXT_DIM, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), steps4[i], rx + 62.0f, sy + 15.0f, rw - 80.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      ponteiro_alvo(sr.x, sr.y, sr.w, sr.h, pointer, click, i, 0);
      gfx_opacidade_grupo = alpha;
    }
    hubQrCard(configure, rx, 598.0f, 198.0f);
    hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Aponte a câmera e termine no celular."), rx + 230.0f, 668.0f, rw - 240.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    char dom[160]; hubHostCurto(host[0] ? host : hosts[hostIdx], dom, sizeof dom);
    char cfgUrl[224]; snprintf(cfgUrl, sizeof cfgUrl, "%s/stremio/configure", dom);
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), cfgUrl, rx + 230.0f, 704.0f, rw - 240.0f, NV_C_GLASS_MUT, 1.0f, 0);
    float bw = hubPillButton(4, i18n("Tenho meu link de instalação"), "aj_link", rx, 856.0f, 56.0f, 1, focoDe(4, 0), 1.0f, 1);
    hubGhostButton(5, i18n("Ver exemplo de conclusão"), "aj_eye", rx + bw + 16.0f, 856.0f, 56.0f, focoDe(5, 0), 1.0f, 1);
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Colar link", "Instância"};
      plrui_dicas(k, l, 2, rx, 944.0f, 0, 1.0f);
    }
  } else if (pagina == IMPORTAR) {
    GfxRect inRow = {rx, 264.0f, rw, 84.0f};
    hubCardSurface(inRow, NV_R_CARD, 1.0f);
    hubFocusSurface(inRow, NV_R_CARD, focoDe(2, 0), 1.0f, 1);
    disco("aj_link", rx + 16.0f, 282.0f, 48.0f);
    hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Link de instalação"), rx + 82.0f, 279.0f, rw - 160.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    if (mensagem[0]) {
      const char *rawH = host[0] ? host : hosts[hostIdx];
      const char *sch = !strncmp(rawH, "http://", 7) ? "http://" : "https://";
      char dom[160]; hubHostCurto(rawH, dom, sizeof dom);
      char cfgUrl[224]; snprintf(cfgUrl, sizeof cfgUrl, "%s%s/stremio/configure", sch, dom);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), cfgUrl, rx + 82.0f, 311.0f, rw - 160.0f, NV_C_STATUS_RED, 1.0f, 0);
      gfx_icone((GfxRect){rx + rw - 44.0f, 294.0f, 24.0f, 24.0f}, "aj_circle-alert", hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED), 1.0f);
      GfxRect errBox = {rx, 360.0f, rw, 56.0f};
      hubCor(errBox, NV_R_CARD, hubChipTok(), 1.0f);
      gfx_icone((GfxRect){rx + 18.0f, 376.0f, 22.0f, 22.0f}, "aj_circle-alert", hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), mensagem, rx + 54.0f, 375.0f, rw - 72.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    } else {
      hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Cole o endereço terminado em /manifest.json"), rx + 82.0f, 311.0f, rw - 160.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    ponteiro_alvo(inRow.x, inRow.y, inRow.w, inRow.h, pointer, click, 2, 0);
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Exemplo: https://.../stremio/<uuid>/<chave>/manifest.json"), rx, 434.0f, rw, NV_C_TEXT_DIM, 1.0f, 0);
    float bw = hubGhostButton(0, i18n("Enviar pelo celular"), "aj_smartphone", rx, 856.0f, 52.0f, focoDe(0, 0), 1.0f, 1);
    hubGhostButton(1, i18n("Voltar"), "aj_arrow-left", rx + bw + 20.0f, 856.0f, 52.0f, focoDe(1, 0), 1.0f, 1);
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Digitar de novo", "Serviços"};
      plrui_dicas(k, l, 2, rx, 944.0f, 0, 1.0f);
    }
  } else {
    char msBuf[64];
    if (snap.ms[0] > 0) snprintf(msBuf, sizeof msBuf, "OK · %d ms", snap.ms[0]);
    else snprintf(msBuf, sizeof msBuf, "%s", snap.valida ? "OK" : i18n("Não informado"));
    const char *t3[] = {i18n("Manifesto"), i18n("Configuração"), i18n("Credenciais ocultas")};
    const char *s3[] = {msBuf, i18n(snap.configurada ? "Aberta para editar" : "Somente leitura"), i18n("Nada sensível na tela")};
    for (int i = 0; i < 3; i++) {
      float ry = 258.0f + i * 70.0f;
      hubCor((GfxRect){rx + 4.0f, ry + 8.0f, 44.0f, 44.0f}, NV_R_PILL, hubKeyTok(), 1.0f);
      gfx_icone((GfxRect){rx + 15.0f, ry + 19.0f, 22.0f, 22.0f}, "aj_check", hubR(NV_C_STATUS_GREEN), hubG(NV_C_STATUS_GREEN), hubB(NV_C_STATUS_GREEN), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), t3[i], rx + 68.0f, ry + 6.0f, rw - 100.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), s3[i], rx + 68.0f, ry + 36.0f, rw - 100.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    int counts[] = {snap.catalogos, snap.addons - nLegendas() + snap.servicos, nLegendas()};
    const char *clab[] = {i18n("Catálogos"), i18n("Fontes e serviços"), i18n("Legendas")};
    for (int i = 0; i < 3; i++) {
      float cx = rx + i * 340.0f;
      GfxRect card = {cx, 480.0f, 322.0f, 114.0f};
      hubCor(card, NV_R_CARD, hubChipTok(), 1.0f);
      char cnt[16]; snprintf(cnt, sizeof cnt, "%d", counts[i] < 0 ? 0 : counts[i]);
      hubTxtBruta(hubPapel(NV_TXT_STAT_SIZE, NV_TXT_STAT_WEIGHT), cnt, cx + 24.0f, 496.0f, 260.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), clab[i], cx + 24.0f, 550.0f, 260.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    float bw = hubPillButton(0, i18n("Abrir painel"), "aj_layout-dashboard", rx, 856.0f, 56.0f, 1, focoDe(0, 0), 1.0f, 1);
    hubGhostButton(1, i18n("Escolher catálogos"), "aj_library", rx + bw + 16.0f, 856.0f, 56.0f, focoDe(1, 0), 1.0f, 1);
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK"}, *l[] = {"Abrir painel"};
      plrui_dicas(k, l, 1, rx, 944.0f, 0, 1.0f);
    }
  }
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

static void tituloDesenhar(void) {
  plrui_material((GfxRect){HUB_LIST_X, HUB_ISLAND_Y, HUB_LIST_W, HUB_ISLAND_H}, NV_R_ISLAND, 0, 1.0f);
  plrui_material((GfxRect){HUB_INSP_X, HUB_ISLAND_Y, HUB_INSP_W, HUB_ISLAND_H}, NV_R_ISLAND, 0, 1.0f);

  float lx = HUB_LIST_X + 36.0f, lw = HUB_LIST_W - 72.0f;
  float rx = HUB_INSP_X + 36.0f, rw = HUB_INSP_W - 72.0f;

  const char *headTitle = alvo[0] ? alvo : i18n("Inspecionar título");
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.titleLabel && hubShotCfg.titleLabel[0]) headTitle = hubShotCfg.titleLabel;
#endif
  hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), headTitle, lx, 152.0f, lw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  char subHead[160];
  snprintf(subHead, sizeof subHead, i18n("%d fontes recebidas · %d na TV"),
           snap.estatisticas > 0 ? snap.estatisticas : snap.resultados,
           snap.playable > 0 ? snap.playable : snap.resultados);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), subHead, lx, 202.0f, lw, NV_C_GLASS_MUT, 1.0f, 0);

  float px = lx;
  px += hubTabButton(0, i18n("Consulta de fontes"), "aj_list", px, 238.0f, 44.0f, !evidenciaSelecionada, focoDe(0, 0), 1.0f, 1) + 10.0f;
  px += hubTabButton(nLinhas() - 1, i18n("Estatísticas"), "aj_circle-alert", px, 238.0f, 44.0f, evidenciaSelecionada, focoDe(nLinhas() - 1, 0), 1.0f, 1) + 10.0f;
  hubTabButton(1, i18n("Escolher título"), "aj_search", px, 238.0f, 44.0f, 0, focoDe(1, 0), 1.0f, 1);

  if (evidenciaSelecionada) {
    hubTxt(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), i18n("ESTATÍSTICAS E EVIDÊNCIAS"), lx, 304.0f, lw, NV_C_TEXT_DIM, 1.0f, 0);
    listaPos = janela(2, snap.evidencias, 6, 1);
    int first = (int)listaPos;
    GfxRecorteAnt clip = gfx_recorte_dentro(HUB_LIST_X, 330.0f, HUB_LIST_W, 646.0f);
    for (int i = first; i < snap.evidencias && i < first + 7; i++) {
      AioEvidencia *e = &snap.evidencia[i];
      float y = 336.0f + (i - listaPos) * 86.0f, alpha = itemInicio(0, i - first, &y);
      GfxRect rr = {HUB_LIST_X + 16.0f, y, HUB_LIST_W - 32.0f, 76.0f};
      hubFocusSurface(rr, NV_R_CARD, focoDe(i + 2, 0), 1.0f, !hubPerguntaOpen);
      char nstr[16]; snprintf(nstr, sizeof nstr, "%d", i + 1);
      hubCor((GfxRect){rr.x + 16.0f, y + 14.0f, 48.0f, 48.0f}, NV_R_COMPACT, hubKeyTok(), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), nstr, rr.x + 34.0f, y + 28.0f, 24.0f, NV_C_TEXT_DIM, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->titulo, rr.x + 80.0f, y + 13.0f, rr.w - 180.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->descricao, rr.x + 80.0f, y + 43.0f, rr.w - 180.0f, NV_C_GLASS_MUT, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), evidenciaStatusTxt(e->status), rr.x + rr.w - 16.0f, y + 26.0f, 140.0f, e->erro ? NV_C_STATUS_RED : NV_C_STATUS_GREEN, 1.0f, 1);
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, pointer, click, i + 2, 0);
      gfx_opacidade_grupo = alpha;
    }
    gfx_recorte_voltar(clip);

    int sel = (foco >= 2 && foco - 2 < snap.evidencias) ? foco - 2 : 0;
    hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n("Estatísticas"), rx, 152.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    if (snap.evidencias > 0) {
      AioEvidencia *se = &snap.evidencia[sel];
      blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), se->descricao, rx, 200.0f, rw, 28.0f, 3);
      char mline[128];
      snprintf(mline, sizeof mline, "%.0f ms", se->elapsedMs >= 0 ? se->elapsedMs : (double)snap.ms[3]);
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Provedor"), rx, 290.0f, 180.0f, NV_C_TEXT_MUTED, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), se->provider[0] ? se->provider : "AIOStreams", rx + 180.0f, 289.0f, rw - 190.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Tempo total"), rx, 330.0f, 180.0f, NV_C_TEXT_MUTED, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), mline, rx + 180.0f, 329.0f, rw - 190.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      float py = 374.0f;
      int pStart = (tituloPointOff >= 0 && tituloPointOff < se->points) ? tituloPointOff : 0;
      for (int p = pStart; p < se->points && p < pStart + 6 && py < 880.0f; p++) {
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
                    pt->error > 0 ? NV_C_STATUS_RED : NV_C_GLASS_MUT, 1.0f, 0);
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
      plrui_dicas(k, l, 3, rx, 952.0f, 0, 1.0f);
    }
    return;
  }

  hubTxt(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), i18n("AIO # · FONTE RECEBIDA"), lx, 304.0f, 420.0f, NV_C_TEXT_DIM, 1.0f, 0);
  hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("posição na TV · decisão"), lx + lw, 302.0f, 280.0f, NV_C_TEXT_DIM, 1.0f, 1);

  listaPos = janela(2, snap.resultados, 7, 1);
  int first = (int)listaPos;
  GfxRecorteAnt clip = gfx_recorte_dentro(HUB_LIST_X, 330.0f, HUB_LIST_W, 646.0f);
  for (int i = first; i < snap.resultados && i < first + 8; i++) {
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
      statTok = NV_C_STATUS_YELLOW;
      snprintf(statBuf, sizeof statBuf, "%s", r->provedor[0] && strstr(r->provedor, "qual") ? i18n("Oculta · qualidade") : i18n("Oculta · tamanho"));
      statTxt = statBuf;
    } else if (r->decisao == 5 || (r->cache == -2)) {
      statTok = NV_C_STATUS_RED;
      statTxt = i18n("Falhou");
    } else if (r->rank > 0) {
      snprintf(statBuf, sizeof statBuf, i18n("TV %d · Mostrada"), r->rank);
      statTxt = statBuf;
    } else {
      statTxt = i18n("TV · Mostrada");
    }
    float stw = hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), statTxt, rr.x + rr.w - 18.0f, y + 26.0f, 210.0f, statTok, 1.0f, 1);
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
    hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), inspH, rx, 152.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), motivo(r), rx, 200.0f, rw, 28.0f, 4);
    char posBuf[48];
    snprintf(posBuf, sizeof posBuf, i18n("%d de %d"), selected + 1, snap.estatisticas > 0 ? snap.estatisticas : snap.resultados);
    FonteFiltroConfig ff = {0};
    fontefalha_filtro(&ff);
    int maxGb = ff.maxGB > 0 ? (int)ff.maxGB : ajustes_tamanho_max_gb();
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
      float fy = 296.0f + i * 38.0f;
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), chaves[i], rx, fy, 170.0f, NV_C_TEXT_MUTED, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), valores[i], rx + 180.0f, fy - 1.0f, rw - 190.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }
    gfx_icone((GfxRect){rx + 4.0f, 434.0f, 20.0f, 20.0f}, "aj_smartphone", 1, 1, 1, 0.85f);
    hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Ver no celular"), rx + 34.0f, 431.0f, rw - 60.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    if (linkSelecionado >= 0) hubQrCard(celular_url(), rx, 488.0f, 198.0f);
  }
  if (!hubPerguntaOpen) {
    const char *k[] = {"OK", "◀ ▶", "Voltar"}, *l[] = {"QR com detalhes", "Modo", "Diagnóstico"};
    plrui_dicas(k, l, 3, rx, 952.0f, 0, 1.0f);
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
  const char *verb[]={"Excluir","Exigir","Incluir","Preferir"};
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
  if (dashboardCompleto()) ids[n++] = 9;
  ids[n++] = 7;
  if (snap.valida) ids[n++] = 6;
  return n;
}
static int dashboardCta(void) { return dashboardCompleto() ? -1 : snap.valida ? 9 : 10; }
static const char *botaoNome(int id) {
  if (id == 6) return i18n("Inspecionar título");
  if (id == 9) return i18n("Conectar pelo celular");
  if (id == 10) return i18n(rateMaxActive(apiBase[0] ? apiBase : host, SDL_GetTicks()) > 0 || !snap.valida ? "Cancelar espera" : "Tentar de novo");
  return i18n(!snap.valida ? "Tentar de novo" : "Atualizar");
}
static const char *botaoIcone(int id) { return id == 6 ? "aj_search" : id == 9 ? "aj_smartphone" : id == 10 ? "aj_x" : "aj_rotate-cw"; }
static void botaoPrimario(int i, float xd, float y) {
  const char *nome = botaoNome(i), *ic = botaoIcone(i);
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float w = largura(est, nome) + 76.0f;
  hubPillButton(i, nome, ic, xd - w, y, 56.0f, 1, focoDe(i, 0), 1.0f, 1);
}
static void dashboardLinhaDesenhar(int c, int row, float x, float y, float w) {
  char t[192], v[384];
  dashboardRow(c, row, t, sizeof t, v, sizeof v);
  if (!t[0]) return;
  float xl = x + 22.0f, xr = x + w - 22.0f, room = w - 44.0f;
  TxtEstilo lt = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  TxtEstilo lv = hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT);
  if (c == 3) {
    int k = row == 2 ? 3 : row == 3 ? 5 : row;
    int code = snap.http[k], ms = snap.ms[k];
    unsigned dot = !code ? NV_C_TEXT_DIM : (code >= 400 || ms >= 2000) ? NV_C_STATUS_RED : ms >= 500 ? NV_C_STATUS_YELLOW : NV_C_STATUS_GREEN;
    hubCor((GfxRect){xl, y + 9.0f, 9.0f, 9.0f}, NV_R_PILL, dot, 1.0f);
    char msBuf[32];
    if (code) hubFormatMs(ms, msBuf, sizeof msBuf);
    else snprintf(msBuf, sizeof msBuf, "%s", "—");
    float vw = hubTxtBruta(lv, msBuf, xr, y + 3.0f, 110.0f, NV_C_GLASS_MUT, 1.0f, 1);
    hubTxtBruta(lt, t, xl + 20.0f, y, room - 32.0f - vw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  } else {
    unsigned vTok = NV_C_GLASS_MUT;
    if (!strcmp(v, i18n("Ativado")) || !strcmp(v, i18n("Conectada"))) vTok = NV_C_STATUS_GREEN;
    else if (strstr(v, "falha")) vTok = NV_C_STATUS_RED;
    else if (!strcmp(v, i18n("Ativo"))) vTok = NV_C_STATUS_YELLOW;
    float vw = hubTxtBruta(lv, v, xr, y + 3.0f, room * 0.50f, vTok, 1.0f, 1);
    hubTxtBruta(lt, t, xl, y, room - 16.0f - vw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  }
}
static void dashboardCartao(int c, GfxRect r, int compacto) {
  float f = focoDe(c, 0), y = r.y, alpha = itemInicio(c % 3, c / 3, &y);
  r.y = y;
  hubCardSurface(r, compacto ? NV_R_TILE : NV_R_CONTAINER, 1.0f);
  hubFocusSurface(r, compacto ? NV_R_TILE : NV_R_CONTAINER, f, 1.0f, !hubPerguntaOpen);
  const char *ico[] = {"aj_puzzle", "aj_sliders-horizontal", "aj_library", "aj_activity", "aj_user", "aj_settings-2"};
  const char *titles[] = {"Add-ons e serviços", "Filtros e ordenação", "Catálogos e formato", "Diagnóstico", "Conta e instância", "Avançado"};
  int total = dashboardTotal(c);
  int travado = (!snap.valida && c != 4) || (snap.valida && !snap.configurada && (c == 0 || c == 1 || c == 5));
  float hdrAlpha = travado ? 0.55f : 1.0f;
  gfx_icone((GfxRect){r.x + 24.0f, r.y + 24.0f, 26.0f, 26.0f}, ico[c], 1, 1, 1, hdrAlpha);
  if (compacto) {
    if (travado) {
      gfx_icone((GfxRect){r.x + r.w - 44.0f, r.y + 25.0f, 20.0f, 20.0f}, "aj_lock", 1, 1, 1, 0.48f);
      hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(titles[c]), r.x + 62.0f, r.y + 20.0f, r.w - 116.0f, NV_C_TEXT_DIM, 1.0f, 0);
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n(!snap.valida ? "Instância indisponível" : "Acesso à configuração necessário"), r.x + 24.0f, r.y + 82.0f, r.w - 48.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      char metric[16];
      if (c == 2) snprintf(metric, sizeof metric, "%d", snap.catalogos);
      else if (c == 3) snprintf(metric, sizeof metric, "OK");
      else snprintf(metric, sizeof metric, "—");
      float mw = hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), metric, r.x + r.w - 24.0f, r.y + 20.0f, 90.0f, NV_C_TEXT_PRIMARY, 1.0f, 1);
      hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(titles[c]), r.x + 62.0f, r.y + 20.0f, r.w - 94.0f - mw, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubCor((GfxRect){r.x + 24.0f, r.y + 68.0f, r.w - 48.0f, 1.0f}, 0, NV_C_GLASS_DIVIDER, 1.0f);
      if (c == 2) {
        char num[16]; snprintf(num, sizeof num, "%d", snap.catalogos);
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Publicados pelo manifesto"), r.x + 24.0f, r.y + 92.0f, r.w - 110.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), num, r.x + r.w - 24.0f, r.y + 95.0f, 70.0f, NV_C_GLASS_MUT, 1.0f, 1);
      } else if (c == 3) {
        hubCor((GfxRect){r.x + 24.0f, r.y + 100.0f, 9.0f, 9.0f}, NV_R_PILL, NV_C_STATUS_GREEN, 1.0f);
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Manifesto"), r.x + 44.0f, r.y + 92.0f, r.w - 140.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
        char msBuf[32];
        if (snap.ms[0] > 0) hubFormatMs(snap.ms[0], msBuf, sizeof msBuf);
        else snprintf(msBuf, sizeof msBuf, "%s", "OK");
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), msBuf, r.x + r.w - 24.0f, r.y + 95.0f, 90.0f, NV_C_GLASS_MUT, 1.0f, 1);
      } else {
        hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Sessão"), r.x + 24.0f, r.y + 92.0f, 180.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
        hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Somente leitura"), r.x + r.w - 24.0f, r.y + 95.0f, 200.0f, NV_C_GLASS_MUT, 1.0f, 1);
      }
    }
  } else {
    char metric[48];
    if (travado) snprintf(metric, sizeof metric, "—");
    else if (c == 3) snprintf(metric, sizeof metric, "%s", "OK");
    else if (c == 4) snprintf(metric, sizeof metric, "%s", snap.configurada ? "OK" : "—");
    else if (c == 5) snprintf(metric, sizeof metric, "%s", snap.versaoInstancia[0] ? snap.versaoInstancia : (snap.versao[0] ? snap.versao : "—"));
    else snprintf(metric, sizeof metric, "%d", total);
    float mw = hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), metric, r.x + r.w - 24.0f, r.y + 20.0f, 120.0f, NV_C_TEXT_PRIMARY, hdrAlpha, 1);
    hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(titles[c]), r.x + 62.0f, r.y + 20.0f, r.w - 98.0f - mw, NV_C_TEXT_PRIMARY, hdrAlpha, 0);
    hubCor((GfxRect){r.x + 24.0f, r.y + 72.0f, r.w - 48.0f, 1.0f}, 0, NV_C_GLASS_DIVIDER, 1.0f);
    int vis = 4; dashboardVis[c] = vis;
    if (travado) {
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n(!snap.valida ? "Instância indisponível" : "Acesso à configuração necessário"), r.x + 24.0f, r.y + 92.0f, r.w - 48.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else if (!total) {
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Nenhum item declarado nesta seção."), r.x + 24.0f, r.y + 92.0f, r.w - 48.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      dashboardLinha[c] = (int)anim_clamp(dashboardLinha[c], 0, fmaxf(0, total - vis));
      int start = dashboardLinha[c];
      for (int row = start; row < total && row < start + vis; row++) {
        dashboardLinhaDesenhar(c, row, r.x, r.y + 94.0f + (row - start) * 46.0f, r.w);
      }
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
  return skeletonAteMs > agora && (pendente || !snap.valida);
}
static void dashboardSkeleton(float colXs[3], float rowYs[2]) {
  for (int c = 0; c < 6; c++) {
    GfxRect r = {colXs[c % 3], rowYs[c / 3], 531.0f, 300.0f};
    hubCardSurface(r, NV_R_CONTAINER, 1.0f);
    hubCor((GfxRect){r.x + 24.0f, r.y + 26.0f, 220.0f, 24.0f}, NV_R_PILL, hubSegOnTok(), 0.70f);
    hubCor((GfxRect){r.x + r.w - 64.0f, r.y + 26.0f, 40.0f, 24.0f}, NV_R_PILL, hubSegOnTok(), 0.55f);
    hubCor((GfxRect){r.x + 24.0f, r.y + 72.0f, r.w - 48.0f, 1.0f}, 0, NV_C_GLASS_DIVIDER, 1.0f);
    for (int j = 0; j < 4; j++) {
      float ry = r.y + 98.0f + j * 46.0f;
      float w1 = 170.0f + (float)((j * 37) % 85);
      hubCor((GfxRect){r.x + 24.0f, ry, w1, 16.0f}, NV_R_PILL, hubChipTok(), 0.85f);
      hubCor((GfxRect){r.x + r.w - 94.0f, ry, 70.0f, 16.0f}, NV_R_PILL, hubChipTok(), 0.65f);
    }
  }
}
static void dashboard(void) {
  GfxRect island = {HUB_LIST_X, HUB_ISLAND_Y, HUB_WIDE_W, HUB_ISLAND_H};
  plrui_material(island, NV_R_ISLAND, 0, 1.0f);

  Uint32 agora = SDL_GetTicks();
  int skel = hubSkeletonAtivo(agora);
  int completo = dashboardCompleto();

  hubCor((GfxRect){212.0f, 152.0f, 68.0f, 68.0f}, NV_R_CARD, hubKeyTok(), 1.0f);
  GLuint logo = tex_obter(arteLogo);
  if (logo) gfx_rect((GfxRect){222.0f, 162.0f, 48.0f, 48.0f}, logo, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, 1);
  else gfx_icone((GfxRect){228.0f, 168.0f, 36.0f, 36.0f}, "aj_sparkles", 1, 1, 1, 0.92f);

  char dom[192];
  const char *rawHost = host[0] ? host : snap.nome;
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.hostOverride && hubShotCfg.hostOverride[0]) rawHost = hubShotCfg.hostOverride;
#endif
  hubHostCurto(rawHost, dom, sizeof dom);
  float hw = hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), dom, 296.0f, 152.0f, 680.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);

  unsigned stDot = skel ? NV_C_TEXT_DIM : !snap.valida ? NV_C_STATUS_RED : snap.configurada ? NV_C_STATUS_GREEN : NV_C_STATUS_YELLOW;
  const char *stLabel = skel ? i18n("Sincronizando…") : !snap.valida ? i18n("Indisponível") : snap.configurada ? i18n("Conectado") : i18n("Só streams");
  hubSelo(296.0f + hw + 16.0f, 154.0f, stLabel, stDot, 1, NV_C_TEXT_PRIMARY, hubChipTok(), 1.0f, 0, 0);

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
    snprintf(sub, sizeof sub, "HTTP %d · %s %s", snap.http[0] ? snap.http[0] : 503, i18n("última resposta às"), hhmm);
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
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), sub, 296.0f, 194.0f, 800.0f, NV_C_GLASS_MUT, 1.0f, 0);

  if (!skel) {
    int ids[3], n = cabecalhoIds(ids);
    int inCool = !snap.valida && rateMaxActive(apiBase[0] ? apiBase : host, agora) > 0;
    float bx = 1836.0f;
    for (int i = n - 1; i >= 0; i--) {
      const char *nm = botaoNome(ids[i]), *ic = botaoIcone(ids[i]);
      float bw = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), nm) + 72.0f;
      bx -= bw;
      float bAlpha = (inCool && ids[i] == 7) ? 0.42f : 1.0f;
      hubGhostButton(ids[i], nm, ic, bx, 164.0f, 44.0f, focoDe(ids[i], 0), bAlpha, 1);
      bx -= 12.0f;
    }
  }

  float colXs[3] = {212.0f, 759.0f, 1306.0f};
  if (skel) {
    float rowYs[2] = {240.0f, 556.0f};
    dashboardSkeleton(colXs, rowYs);
    if (!hubPerguntaOpen) {
      const char *k[] = {"Voltar"}, *l[] = {"Gerenciar add-ons"};
      plrui_dicas(k, l, 1, 212.0f, 952.0f, 0, 1.0f);
    }
    return;
  }

  if (completo) {
    float rowYs[2] = {240.0f, 556.0f};
    for (int c = 0; c < 6; c++) dashboardCartao(c, (GfxRect){colXs[c % 3], rowYs[c / 3], 531.0f, 300.0f}, 0);
    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "◀", "Voltar"}, *l[] = {"Abrir seção", "Trilho", "Gerenciar add-ons"};
      plrui_dicas(k, l, 3, 212.0f, 952.0f, 0, 1.0f);
    }
  } else {
    GfxRect ban = {212.0f, 240.0f, 1624.0f, 104.0f};
    hubCardSurface(ban, NV_R_TILE, 1.0f);
    hubCor((GfxRect){238.0f, 268.0f, 48.0f, 48.0f}, NV_R_COMPACT, hubKeyTok(), 1.0f);
    gfx_icone((GfxRect){250.0f, 280.0f, 24.0f, 24.0f}, snap.valida ? "aj_key" : "aj_server-off",
              snap.valida ? GFX_TOK_R(NV_C_GLASS_FG) : hubR(NV_C_STATUS_RED),
              snap.valida ? GFX_TOK_G(NV_C_GLASS_FG) : hubG(NV_C_STATUS_RED),
              snap.valida ? GFX_TOK_B(NV_C_GLASS_FG) : hubB(NV_C_STATUS_RED), 1.0f);
    int cta = dashboardCta();
    botaoPrimario(cta, 1810.0f, 264.0f);
    hubTxt(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n(snap.valida ? "Veja sua configuração completa" : "A instância não respondeu"), 304.0f, 258.0f, 1120.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    char bsub[256];
    if (snap.valida) snprintf(bsub, sizeof bsub, "%s", i18n("Add-ons, serviços e regras aparecem depois de entrar pelo celular com UUID e senha."));
    else {
      int cool = rateMaxActive(apiBase[0] ? apiBase : host, agora);
      if (cool > 0) snprintf(bsub, sizeof bsub, i18n("Aguarde antes de tentar de novo (%d s). Suas fontes salvas continuam tocando."), cool);
      else snprintf(bsub, sizeof bsub, i18n("O servidor devolveu HTTP %d. Suas fontes salvas continuam tocando."), snap.http[0] ? snap.http[0] : 503);
    }
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), bsub, 304.0f, 298.0f, 1180.0f, NV_C_GLASS_MUT, 1.0f, 0);

    float rowYs[2] = {370.0f, 536.0f};
    for (int c = 0; c < 6; c++) dashboardCartao(c, (GfxRect){colXs[c % 3], rowYs[c / 3], 531.0f, 150.0f}, 1);
    if (!hubPerguntaOpen) {
      if (snap.valida) {
        const char *k[] = {"OK", "▼", "Voltar"}, *l[] = {"Conectar pelo celular", "Cartões", "Gerenciar add-ons"};
        plrui_dicas(k, l, 3, 212.0f, 952.0f, 0, 1.0f);
      } else {
        const char *k[] = {"OK", "Voltar"}, *l[] = {"Cancelar espera", "Gerenciar add-ons"};
        plrui_dicas(k, l, 2, 212.0f, 952.0f, 0, 1.0f);
      }
    }
  }
}

// Fixed 104px nPaio left rail {48, 120, 104, 880}.
#undef ponteiro_alvo
static void sidebar(void) {
  float savedAlpha = gfx_opacidade_grupo;
  gfx_opacidade_grupo = hubShellAlpha;
  GfxRect rail = {HUB_RAIL_X, HUB_ISLAND_Y, HUB_RAIL_W, HUB_ISLAND_H};
  plrui_material(rail, NV_R_ISLAND, 0, 1.0f);

  gfx_icone((GfxRect){88.0f, 176.0f, 24.0f, 24.0f}, "aj_arrow-left", GFX_TOK_RGB(NV_C_GLASS_FG), 0.85f);
  ponteiro_alvo(72.0f, 160.0f, 56.0f, 56.0f, NULL, voltarClick, 0, 0);

  int pg = hubDestinoPagina >= 0 ? hubDestinoPagina : pagina;
  int activeSlot = pg <= AVANCADO ? pg - PAINEL
    : (pg == LINKS || pg == REVISAR) ? 1
    : (pg == LEGENDAS) ? 4
    : (pg == TITULO || pg == TITULO_BUSCA) ? 5 : 0;
  static const float railY[7] = {240.0f, 320.0f, 376.0f, 432.0f, 488.0f, 568.0f, 624.0f};
  for (int i = 0; i < 7; i++) {
    GfxRect slot = {72.0f, railY[i], 56.0f, 56.0f};
    int ativa = (i == activeSlot);
    float f = focoDe(i, 1);
    if (ativa) hubCor(slot, NV_R_PILL, hubSegOnTok(), 1.0f);
    hubFocusSurface(slot, NV_R_PILL, f, 1.0f, !hubPerguntaOpen);
    gfx_icone((GfxRect){86.0f, railY[i] + 14.0f, 28.0f, 28.0f}, icons[i], GFX_TOK_RGB(NV_C_GLASS_FG), ativa || f > 0.2f ? 1.0f : 0.62f);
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
  secL = HUB_LIST_X; secLW = HUB_LIST_W; secFX = HUB_INSP_X; secFY = 152.0f; secFW = HUB_INSP_W; secN = 0;
  plrui_material((GfxRect){secL, HUB_ISLAND_Y, secLW, HUB_ISLAND_H}, NV_R_ISLAND, 0, 1.0f);
  plrui_material((GfxRect){secFX, HUB_ISLAND_Y, secFW, HUB_ISLAND_H}, NV_R_ISLAND, 0, 1.0f);
}
static float secTexto(const char *s, float y, int linhas) {
  float a = gfx_opacidade_grupo; gfx_opacidade_grupo = a * .72f;
  float h = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), s, secFX + 36.0f, y, secFW - 72.0f, 28.0f, linhas);
  gfx_opacidade_grupo = a; return h;
}
static void secTopo(const char *kicker, const char *grande, const float *cor, int numero, const char *txt) {
  (void)numero;
  const char *heading = (grande && !numero && strcmp(grande, "OK") && !isdigit((unsigned char)grande[0])) ? grande : kicker;
  if (!heading || !heading[0]) heading = kicker;
  unsigned hTok = NV_C_TEXT_PRIMARY;
  if (cor == aioOk) hTok = NV_C_STATUS_GREEN;
  else if (cor == aioWarn) hTok = NV_C_STATUS_YELLOW;
  else if (cor == aioErr) hTok = NV_C_STATUS_RED;
  hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), heading, secFX + 36.0f, secFY, secFW - 72.0f, hTok, 1.0f, 0);
  secFY += 46.0f;
  if (txt && *txt) secFY += 12.0f + secTexto(txt, secFY, 4);
  secFY += 22.0f;
}
static void secFato(const char *a, const char *b, const float *cor) {
  unsigned vTok = cor == aioOk ? NV_C_STATUS_GREEN : cor == aioWarn ? NV_C_STATUS_YELLOW : cor == aioErr ? NV_C_STATUS_RED : NV_C_TEXT_PRIMARY;
  hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), a, secFX + 36.0f, secFY, 172.0f, NV_C_TEXT_MUTED, 1.0f, 0);
  hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), b, secFX + 216.0f, secFY - 1.0f, secFW - 252.0f, vTok, 1.0f, 0);
  secFY += 38.0f;
}
static void secBotoesFatos(int config, int atualizar) {
  float fy = secFY + 18.0f;
  hubGhostButton(config, i18n("Configuração no celular"), "aj_smartphone", secFX + 16.0f, fy, 46.0f, focoDe(config, 0), 1.0f, 1);
  hubGhostButton(atualizar, i18n("Atualizar"), "aj_rotate-cw", secFX + 16.0f, fy + 50.0f, 46.0f, focoDe(atualizar, 0), 1.0f, 1);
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
  if (toastTexto[0]) {
    float toastFim = HUB_TOAST_BASE_Y - HUB_TOAST_H - 16.0f;
    if (toastFim < maxFim) maxFim = toastFim;
  }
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
  float off = anim_clamp(ys - fminf(176.0f, fmaxf(0.0f, viewH - 96.0f)), 0.0f, fmaxf(0.0f, total - viewH));
  GfxRecorteAnt clip = gfx_recorte_dentro(secL, top - 12.0f, secLW, fim - (top - 12.0f));
  grupo = NULL;
  for (int k = 0; k < secN; k++) {
    SecLinha *e = &secItem[k];
    float yy = top + e->y - off, rh = e->h;
    int cabeca = e->grupo && (!grupo || strcmp(grupo, e->grupo));
    grupo = e->grupo;
    if (yy + rh < top - 12.0f || yy > fim) continue;
    if (yy + rh > fim + 2.0f && (e->id < 0 || e->id != foco)) continue;
    float alpha = gfx_opacidade_grupo, edge = anim_clamp(fminf(yy + rh - (top - 12.0f), fim - yy) / rh, 0, 1);
    edge *= edge;
    float entry = entradaDe(0, k < 8 ? k : 8);
    gfx_opacidade_grupo = alpha * edge * entry;
    if (!hubReduzido()) yy += (1.0f - entry) * 16.0f;
    if (cabeca) {
      hubTxtBruta(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), e->grupo, x + 16.0f, yy - (hdrH - 10.0f), w - 120.0f, NV_C_TEXT_DIM, 1.0f, 0);
      if (e->grupoR && e->grupoR[0]) hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->grupoR, x + w - 16.0f, yy - (hdrH - 8.0f), 120.0f, NV_C_TEXT_DIM, 1.0f, 1);
    }
    if (e->preenche) e->preenche(e);
    GfxRect rr = {x, yy, w, rh};
    if (e->tipo == SV_AVISO) {
      gfx_icone((GfxRect){x + 18.0f, yy + (rh - 24.0f) * 0.5f, 24.0f, 24.0f}, e->ic ? e->ic : "aj_triangle-alert", hubR(NV_C_STATUS_YELLOW), hubG(NV_C_STATUS_YELLOW), hubB(NV_C_STATUS_YELLOW), 1.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->nome, x + 58.0f, yy + 10.0f, w - 76.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->sub, x + 58.0f, yy + 38.0f, w - 76.0f, NV_C_GLASS_MUT, 1.0f, 0);
      gfx_opacidade_grupo = alpha;
      continue;
    }
    if (e->tipo == SV_BARRA) {
      unsigned dot = e->ponto == 1 ? NV_C_STATUS_GREEN : e->ponto == 2 ? NV_C_STATUS_RED : e->ponto == 4 ? NV_C_STATUS_YELLOW : NV_C_TEXT_DIM;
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
    float dir = x + w - 18.0f;
    if (e->tipo == SV_TEXTO && e->val[0]) {
      dir -= hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), e->val, dir, yy + (rh - 24.0f) * 0.5f, 260.0f, e->valTok ? e->valTok : NV_C_TEXT_PRIMARY, 1.0f, 1) + 16.0f;
    } else if (e->tipo == SV_SELO) {
      dir -= hubSelo(dir, yy + (rh - 30.0f) * 0.5f, e->val, e->on ? NV_C_STATUS_GREEN : NV_C_TEXT_MUTED, e->on, e->on ? NV_C_TEXT_PRIMARY : NV_C_TEXT_MUTED, hubChipTok(), 1.0f, 1, 1) + 16.0f;
    } else if (e->tipo == SV_SETA) {
      gfx_icone((GfxRect){dir - 18.0f, yy + (rh - 20.0f) * 0.5f, 20.0f, 20.0f}, "aj_chevron-right", 1, 1, 1, 0.55f);
      dir -= 30.0f;
      if (e->ponto) {
        unsigned dot = e->ponto == 1 ? NV_C_STATUS_GREEN : e->ponto == 2 ? NV_C_STATUS_RED : NV_C_STATUS_YELLOW;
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
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->nome, x + 80.0f, ty, dir - x - 86.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), e->sub, x + 80.0f, sy, dir - x - 86.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), e->nome, x + 80.0f, yy + (rh - 26.0f) * 0.5f, dir - x - 86.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }
    if (e->id >= 0 && yy >= top - 13.0f && yy + rh <= fim + 2.0f) ponteiro_alvo(x, yy, w, rh, pointer, click, e->id, 0);
    gfx_opacidade_grupo = alpha;
  }
  gfx_recorte_voltar(clip);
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
static void secoes(void) {
  secMoldura();
  char tmp[256];
  Uint32 agora = SDL_GetTicks();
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
    secLista(976.0f);
    const char *st = !snap.valida ? i18n("Indisponível") : snap.configurada ? i18n("Conectado") : i18n("Só streams");
    const float *cor = !snap.valida ? aioErr : snap.configurada ? aioOk : aioWarn;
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
    SecLinha *ec = secAdd(snap.catalogos, NULL, "aj_circle-alert", NULL,
                          i18n("Formato compacto de resultados"), NULL);
    ec->tipo = SV_SELO; ec->on = cleanOn;
    snprintf(ec->val, sizeof ec->val, "%s", i18n(cleanOn ? "Ativado" : "Desligado"));
    secLista(976.0f);
    const char *focusTitle = (foco >= 0 && foco < snap.catalogos) ? snap.catalogo[foco].nome : i18n("Catálogos");
    int shown = (foco >= 0 && foco < snap.catalogos) ? hubCatalogoVisivel(foco) : 0;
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
    float fy = secFY + 18.0f;
    for (int i = 0; i < 4; i++) {
      hubGhostButton(ids[i], nomes[i], icAct[i], secFX + 16.0f, fy + i * 50.0f, 46.0f, focoDe(ids[i], 0), 1.0f, 1);
    }
  } else if (pagina == FONTES) {
    if (hubFontesFechada()) {
      float cx = secL + secLW * 0.5f;
      gfx_icone((GfxRect){cx - 22.0f, 344.0f, 44.0f, 44.0f}, "aj_search", 1, 1, 1, 0.55f);
      hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n("Configuração fechada"), cx, 412.0f, secLW - 120.0f, NV_C_TEXT_PRIMARY, 1.0f);
      hubTxtCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Conecte pelo celular para ver add-ons e serviços."), cx, 454.0f, secLW - 120.0f, NV_C_GLASS_MUT, 1.0f);
      TxtEstilo bpEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
      float btnW = largura(bpEst, i18n("Conectar pelo celular")) + 76.0f;
      hubPillButton(0, i18n("Conectar pelo celular"), "aj_smartphone", cx - btnW * 0.5f, 512.0f, 56.0f, 1, focoDe(0, 0), 1.0f, 1);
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
    secLista(976.0f);
    if (entrada == 30) {
      celb_desenhar_em(CELB_TECLADO, (GfxRect){secFX + NV_SP_FLOW00_INSET, secFY, secFW - 2 * NV_SP_FLOW00_INSET, INFINITY}, 1);
    } else {
      int selAddonIdx = (foco >= 0 && foco < nonLeg) ? hubFontesAddonRealIdx(foco) : -1;
      const char *focName = selAddonIdx >= 0 ? snap.addon[selAddonIdx].nome : (serv ? serv : i18n("Add-ons e serviços"));
      const char *focDesc = selAddonIdx >= 0
        ? i18n("Ligar ou desligar vale só para esta configuração. A mudança entra no rascunho.")
        : i18n("Debrid por torrent usa HTTPS. A regra local não altera restrições da instância.");
      secTopo(focName, NULL, NULL, 0, focDesc);
      char n[32];
      snprintf(n, sizeof n, "%d", emCache); secFato(i18n("Em cache"), n, NULL);
      snprintf(n, sizeof n, "%d", semCache); secFato(i18n("Sem cache"), n, NULL);
      snprintf(n, sizeof n, "%d", httpDireto); secFato(i18n("HTTP direto"), n, NULL);
      if (selAddonIdx >= 0) {
        snprintf(n, sizeof n, i18n("%d de %d"), foco + 1, nonLeg);
        secFato(i18n("Posição"), n, NULL);
      }
      float fy = secFY + 18.0f;
      hubGhostButton(row+7, i18n("Inspecionar título"), "aj_search", secFX + 16.0f, fy, 46.0f, focoDe(row+7, 0), 1.0f, 1);
      hubGhostButton(row+8, i18n(editState.cachedPendingCount>0 ? "Revisar e aplicar" : "Serviços no celular"),
                     editState.cachedPendingCount > 0 ? "aj_check" : "aj_smartphone",
                     secFX + 16.0f, fy + 50.0f, 46.0f, focoDe(row+8, 0), 1.0f, 1);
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
    secLista(976.0f);
    if (linkInstQr) {
      secTopo(i18n("Link de instalação"), NULL, NULL, 0, i18n("Abra no celular para instalar esta configuração em outro app. As credenciais ficam ocultas na tela."));
      hubQrCard(celular_url(), secFX + 36.0f, secFY + 6.0f, 198.0f);
      gfx_icone((GfxRect){secFX + 258.0f, secFY + 82.0f, 18.0f, 18.0f}, "aj_lock", 1, 1, 1, 0.72f);
      hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Credenciais ocultas"), secFX + 284.0f, secFY + 81.0f, 400.0f, NV_C_GLASS_MUT, 1.0f, 0);
      char dom[128], redUrl[224]; hubHostCurto(host[0] ? host : hosts[hostIdx], dom, sizeof dom);
      snprintf(redUrl, sizeof redUrl, "%s/stremio/.../manifest.json", dom);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), redUrl, secFX + 258.0f, secFY + 112.0f, secFW - 300.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else if (linkSelecionado >= 0 && linkSelecionado < snap.resultados) {
      const AioResultado *lr = &snap.resultado[linkSelecionado];
      const char *lt = lr->nome[0] ? lr->nome : i18n(lr->tipo);
      secTopo(lt, NULL, NULL, 0, i18n("Links externos, YouTube e NZB não são vídeos HTTP reproduzíveis. Abra e gerencie pelo celular."));
      hubQrCard(celular_url(), secFX + 36.0f, secFY + 6.0f, 198.0f);
      hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Abrir no celular"), secFX + 258.0f, secFY + 81.0f, secFW - 294.0f, NV_C_GLASS_MUT, 1.0f, 0);
      if (lr->tipo[0]) {
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n(lr->tipo), secFX + 258.0f, secFY + 112.0f, secFW - 294.0f, NV_C_GLASS_MUT, 1.0f, 0);
      }
    } else {
      secTopo(i18n("No celular"), NULL, NULL, 0, i18n("Links externos, YouTube e NZB não são vídeos HTTP reproduzíveis. Abra e gerencie pelo celular."));
    }
  } else if (pagina == LEGENDAS) {
    float px = secL + 36.0f;
    for (int i = 0; i < snap.addons && px < secL + secLW - 120.0f; i++) {
      if (!snap.addon[i].legenda) continue;
      px += hubSelo(px, 240.0f, snap.addon[i].nome, NV_C_STATUS_GREEN, snap.addon[i].ativo, snap.addon[i].ativo ? NV_C_TEXT_PRIMARY : NV_C_TEXT_MUTED, hubChipTok(), 1.0f, 0, 1) + 8.0f;
    }
    for (int i = 0; i < snap.legendas; i++) {
      snprintf(tmp, sizeof tmp, "%s: %s · SDH: %s", i18n("Forçada"), snap.legenda[i].forcada<0?i18n("não"):snap.legenda[i].forcada?i18n("sim"):i18n("não"), snap.legenda[i].sdh<0?i18n("não"):snap.legenda[i].sdh?i18n("sim"):i18n("não"));
      SecLinha *el = secAdd(i, i18n("FAIXAS"), "aj_captions", NULL, i18n(ling_nome(snap.legenda[i].idioma)), tmp);
      el->tipo = SV_TEXTO;
      snprintf(el->val, sizeof el->val, "%s", i == 0 ? i18n("Principal") : i == 1 ? i18n("Secundária") : "—");
    }
    secLista(976.0f);
    if (!snap.legendas) bloco(i18n("Não informado"), secL + 36.0f, 310.0f, secLW - 72.0f, 2);
    int legSel = foco;
    const char *focLeg = (legSel >= 0 && legSel < snap.legendas) ? i18n(ling_nome(snap.legenda[legSel].idioma)) : i18n("Legendas");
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
    secLista(976.0f);
    secTopo(foco >= 1 && foco <= 10 ? i18n(gruposNome[foco - 1]) : i18n("Excluir fora de cache"), NULL, NULL, 0,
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
      if (snap.ms[i] > mx) mx = snap.ms[i];
      falhas += snap.http[i] >= 400;
      lento += snap.ms[i] >= 2000;
    }
    for (int i = 0; i < 6; i++) {
      SecLinha *e = secAdd(-1, i18n("TEMPO DE RESPOSTA"), NULL, NULL, names[i], NULL);
      int ok = snap.http[i] >= 200 && snap.http[i] < 400;
      e->ponto = !snap.http[i] ? 3 : (!ok || snap.ms[i] >= 2000) ? 2 : snap.ms[i] >= 500 ? 4 : 1;
      e->tipo = SV_BARRA; e->on = ok;
      e->frac = snap.http[i] ? anim_clamp((float)snap.ms[i] / mx, 0, 1) : 0;
      if (snap.http[i]) hubFormatMs(snap.ms[i], e->val, sizeof e->val);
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
    secLista(976.0f);
    int estado = !snap.valida ? 2 : (falhas || cooldown > 0 || lento > 0) ? 1 : 0;
    const float *cor = estado == 2 ? aioErr : estado == 1 ? aioWarn : aioOk;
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
    secLista(976.0f);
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
    secAdd(-1, i18n("ALTERAÇÕES PROPOSTAS"), "aj_info", NULL, i18n("Aviso: altera a base compartilhada em todos os aparelhos"),
           editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)") : host);
    for (int i = 0; i < editState.cachedDiffN; i++) {
      char dSub[224];
      snprintf(dSub, sizeof dSub, "%.96s -> %.96s", editState.cachedDiffs[i].before, editState.cachedDiffs[i].after);
      int isSec = aiojson_path_is_secret(editState.cachedDiffs[i].path) ||
                  !strcmp(editState.cachedDiffs[i].before, "***") ||
                  !strcmp(editState.cachedDiffs[i].after, "***") ||
                  strstr(editState.cachedDiffs[i].before, "segredos ocultos") != NULL ||
                  strstr(editState.cachedDiffs[i].after, "segredos ocultos") != NULL;
      SecLinha *de = secAdd(-1, i18n("DIFF"), isSec ? "aj_lock" : "aj_check", NULL, editState.cachedDiffs[i].path, dSub);
      de->tipo = SV_TEXTO; snprintf(de->val, sizeof de->val, "%s", i18n(isSec ? "Credenciais ocultas" : "Rascunho"));
    }
    if (editState.hasConflict) {
      secAdd(-1, i18n("Conflito"), "aj_info", NULL, i18n("Conflito detectado: configuração mudou no servidor."), editState.conflictPath);
      int ids[] = {0, 1, 2}; const char *nomes[] = {i18n("Recarregar do servidor"), i18n("Confirmar sobrescrita"), i18n("Descartar rascunho")};
      secLista(secBotoes(ids, nomes, 3));
    } else {
      int ids[] = {0, 1}; const char *nomes[] = {i18n("Aplicar agora"), i18n("Descartar rascunho")};
      secLista(secBotoes(ids, nomes, 2));
    }
    secTopo(i18n("Revisar e aplicar"), NULL, NULL, 0, i18n("Aviso: altera a base compartilhada em todos os aparelhos"));
    secFato(i18n("Instância"), host[0] ? host : "—", NULL);
  } else if (pagina == TITULO_BUSCA) {
    if (searchNeedsAuth) {
      float cx = secL + secLW * 0.5f;
      gfx_icone((GfxRect){cx - 22.0f, 316.0f, 44.0f, 44.0f}, "aj_triangle-alert", hubR(NV_C_STATUS_YELLOW), hubG(NV_C_STATUS_YELLOW), hubB(NV_C_STATUS_YELLOW), 1.0f);
      hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n("A busca exige autorização"), cx, 382.0f, secLW - 100.0f, NV_C_TEXT_PRIMARY, 1.0f);
      hubBlocoCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("/api/v1/search pede UUID e senha. Conecte pelo celular ou digite um ID."), cx, 424.0f, secLW - 160.0f, 28.0f, 3, NV_C_GLASS_MUT, 1.0f);
      float btnW = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Conectar pelo celular")) + 76.0f;
      hubPillButton(0, i18n("Conectar pelo celular"), "aj_smartphone", cx - btnW * 0.5f, 514.0f, 56.0f, 1, focoDe(0, 0), 1.0f, 1);
      secTopo(i18n("Busca bloqueada"), NULL, NULL, 0, i18n("Sem autorização ainda dá para inspecionar por ID do IMDb (tt...)."));
      secFato(i18n("Resposta"), "HTTP 401", NULL);
      hubGhostButton(1, i18n("Digitar ID do título"), "aj_keyboard", secFX + 16.0f, secFY + 12.0f, 46.0f, focoDe(1, 0), 1.0f, 1);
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
    secLista(976.0f);
    int sel = (foco >= 0 && foco < nh) ? foco : 0;
    if (nh > 0) {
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
  if (presetPanel()) { sidebar(); return; }
  float lx = secL + 36.0f, lw = secLW - 72.0f;
  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n(titulos[pagina]), lx, 152.0f, lw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  const char *subTxt = NULL;
  char dynaSub[160] = "";
  if (pagina == FONTES && hubFontesFechada()) {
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
    for (int i = 0; i < 6; i++) { falhas += snap.http[i] >= 400; lento += snap.ms[i] >= 2000; }
    int estado = !snap.valida ? 2 : (falhas || cooldown > 0 || lento > 0) ? 1 : 0;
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
    subTxt = i18n("Aviso: altera a base compartilhada em todos os aparelhos");
  } else {
    subTxt = i18n("Conta, instâncias, sessão e desfazer");
  }
  if (subTxt && subTxt[0]) hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), subTxt, lx, 202.0f, lw, NV_C_GLASS_MUT, 1.0f, 0);
  if (pagina != REVISAR) sidebar();
  if (!hubPerguntaOpen && !lateral && subModo == SUB_NENHUM) {
    if (pagina == CATALOGOS) {
      const char *k[] = {"OK", "CH+ CH−", "Voltar"}, *l[] = {"Mostrar na Home", "Mudar ordem", "Visão geral"};
      plrui_dicas(k, l, 3, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == LINKS) {
      int qrAtivo = (foco == nLinksVisiveis()) ? linkInstQr : (linkSelecionado >= 0 && linkSelecionado == hubLinkRealIdx(foco));
      const char *k[] = {"OK", "Voltar"}, *l[] = {qrAtivo ? "Fechar QR" : "Abrir no celular", "Conta e instância"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == LEGENDAS) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Trocar papel", "Catálogos e formato"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == FONTES && hubFontesFechada()) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Conectar pelo celular", "Visão geral"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == FONTES) {
      const char *k[] = {"OK", "▶", "Voltar"}, *l[] = {"Ligar ou desligar", "Detalhes", "Visão geral"};
      plrui_dicas(k, l, 3, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == FILTROS && regraSelecionada < 0) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {foco == 0 ? "Trocar valor" : "Abrir grupo", "Visão geral"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == SAUDE) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Atualizar", "Visão geral"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == TITULO_BUSCA && searchNeedsAuth) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Conectar", "Diagnóstico"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else if (pagina == TITULO_BUSCA) {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Inspecionar", "Diagnóstico"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    } else {
      const char *k[] = {"OK", "Voltar"}, *l[] = {"Abrir", "Visão geral"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    }
  }
}
static void connectClick(int i,int unused) {
  (void)unused; connectFocus=i;
  SDL_Event e={0}; e.type=SDL_KEYDOWN; e.key.keysym.sym=SDLK_RETURN; aioui_evento(&e);
}
static void connectPointer(int i,int unused) { (void)unused; connectFocus=i; }
static void connectDraw(Uint32 agora) {
  gfx_cor((GfxRect){0,0,1920,1080},0,0,0,0,T21_VEIL);
  GfxRect folha={330,150,1260,780};
  plrui_material(folha,34,1,1);
  gfx_cor(folha,34/780.f,1,1,1,.035f);
  plrui_kicker("AIOStreams",382,196,GFX_TOK_BYTES(NV_C_GLASS_FG),.55f);
  texto(TXT_ILHA_TITULO,i18n("Conectar pelo celular"),382,226,1150,243);
  int synced=connectState==AIOPAIR_SYNCED;
  int showQr=connectUrl[0] && (connectState==AIOPAIR_WAITING || connectState==AIOPAIR_CHECKING || connectState==AIOPAIR_ERROR);
  if(showQr) qrDesenhar(connectUrl,382,326,400);
  else {
    gfx_cor((GfxRect){382,326,400,400},26/400.f,1,1,1,.06f);
    gfx_icone((GfxRect){542,486,80,80},synced?"aj_check":"aj_smartphone",GFX_TOK_RGB(NV_C_GLASS_FG),.9f);
  }
  // Steps follow the real pairing states: scan, validate on the instance, deliver once.
  const char *titulos3[]={"Aponte a câmera para o código","Entre com UUID e senha","A TV sincroniza sozinha"};
  const char *subs3[]={"O celular abre a página de conexão, em HTTPS.","O celular confere direto na sua instância.","Entrega única, em caixa temporária de 5 minutos."};
  int atual=synced?3:connectState==AIOPAIR_CHECKING?1:0;
  float ar,ag,ab, ink=ajustes_acento_tinta(&ar,&ag,&ab);
  for(int i=0;i<3;i++) {
    float y=330+i*86;
    if(i<atual) {
      gfx_cor((GfxRect){840,y,44,44},.5f,aioOk[0],aioOk[1],aioOk[2],.22f);
      gfx_icone((GfxRect){851,y+11,22,22},"aj_check",aioOk[0],aioOk[1],aioOk[2],1);
    } else {
      float c[3]={i==atual?ink:GFX_TOK_R(NV_C_GLASS_FG),i==atual?ink:GFX_TOK_G(NV_C_GLASS_FG),i==atual?ink:GFX_TOK_B(NV_C_GLASS_FG)};
      if(i==atual) gfx_cor((GfxRect){840,y,44,44},.5f,ar,ag,ab,1);
      else gfx_cor((GfxRect){840,y,44,44},.5f,1,1,1,.1f);
      char n[4]; snprintf(n,sizeof n,"%d",i+1);
      txtCor(TXT_G20B,n,862-largura(TXT_G20B,n)/2,y+10,30,c,1,0);
    }
    txtCor(TXT_G23B,i18n(titulos3[i]),904,y-2,640,aioTexto,1,0);
    txtCor(TXT_ILHA_SUB_L,i18n(subs3[i]),904,y+30,640,aioTexto,.68f,0);
  }
  const char *description=synced?"Sincronizado":
    connectState==AIOPAIR_CHECKING?"Validando sua instância…":
    connectState==AIOPAIR_ERROR?"Acesso recusado. Confira UUID e senha.":
    connectState==AIOPAIR_EXPIRED?"Pareamento expirado. Gere outro QR.":
    connectState==AIOPAIR_UNAVAILABLE?"Pareamento indisponível. Tente novamente ou use a TV.":
    connectState==AIOPAIR_STARTING?"Preparando conexão segura…":"Aguardando o celular";
  int falhou=connectState==AIOPAIR_ERROR || connectState==AIOPAIR_EXPIRED || connectState==AIOPAIR_UNAVAILABLE;
  const float *cor=falhou?aioErr:synced?aioOk:NULL;
  float pulso=.55f+.45f*sinf(agora/260.f);
  if(connectState==AIOPAIR_STARTING || connectState==AIOPAIR_CHECKING) plrui_anel(851,602,22,1,agora,1);
  else gfx_cor((GfxRect){845,596,12,12},.5f,cor?cor[0]:ar,cor?cor[1]:ag,cor?cor[2]:ab,falhou||synced?1:pulso);
  txtCor(TXT_G20M,i18n(description),872,588,660,cor?cor:aioTexto,1,0);
  {
    char expectedOrigin[256] = "";
    if (!aiopair_expected_origin(expectedOrigin, sizeof expectedOrigin) || !expectedOrigin[0]) {
      snprintf(expectedOrigin, sizeof expectedOrigin, "%s", host);
    }
    txtCor(TXT_ILHA_HORA_L,i18n("Origem esperada"),840,648,700,aioTexto,.6f,0);
    txtCor(TXT_ILHA_SUB_L,expectedOrigin,840,676,700,aioTexto,.92f,0);
  }
  const char *labels[]={i18n(synced?"Concluir":"Gerar novo QR"),i18n("Digitar na TV")};
  const char *ic[]={synced?"aj_check":"aj_rotate-cw","aj_keyboard"};
  float x=382, scale=gfx_escala_txt();
  for(int i=0;i<2;i++) {
    float w=botao_largura(labels[i],ic[i],0);
    GfxRect rect={x/scale,830/scale,w,T21_CTRL_H};
    TXT_INI(); botao_pilula(rect,labels[i],ic[i],connectFocus==i,0,0,1); TXT_FIM();
    ponteiro_alvo(x,830,w*scale,T21_CTRL_H*scale,connectPointer,connectClick,i,0);
    x+=w*scale+16;
  }
}

static void hubToastDesenhar(Uint32 agora) {
  if (!toastTexto[0]) return;
  float alpha = 1.0f, dy = 0.0f;
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.toast && hubShotCfg.toast[0] && hubShotCfg.animOverride > 0.0f && hubShotCfg.animOverride < 1.0f) {
    float p = anim_clamp(hubShotCfg.animOverride, 0.0f, 1.0f);
    alpha = p;
    dy = hubReduzido() ? 0.0f : (1.0f - p) * HUB_TOAST_RISE_DY;
  } else if (hubShotId && hubShotCfg.toast && hubShotCfg.toast[0] && hubShotCfg.animOverride >= 1.0f) {
    alpha = 1.0f; dy = 0.0f;
  } else
#endif
  {
    Uint32 elapsed = agora >= toastIniMs ? agora - toastIniMs : 0u;
    if (elapsed >= toastDurMs + HUB_TOAST_EXIT_MS) { toastTexto[0] = 0; return; }
    if (elapsed >= toastDurMs) {
      float outDur = (float)(hubReduzido() ? NV_MOTION_FADE_REDUCED_MS : HUB_TOAST_EXIT_MS);
      float p = anim_clamp((float)(elapsed - toastDurMs) / outDur, 0.0f, 1.0f);
      alpha = 1.0f - p;
      if (alpha <= 0.002f) { toastTexto[0] = 0; return; }
    } else if (elapsed < (hubReduzido() ? NV_MOTION_FADE_REDUCED_MS : HUB_TOAST_ENTER_MS)) {
      float inDur = (float)(hubReduzido() ? NV_MOTION_FADE_REDUCED_MS : HUB_TOAST_ENTER_MS);
      float p = anim_clamp((float)elapsed / inDur, 0.0f, 1.0f);
      alpha = anim_clamp(p, 0.0f, 1.0f);
      dy = hubReduzido() ? 0.0f : (1.0f - hubExpoOut(p)) * HUB_TOAST_RISE_DY;
    }
  }
  TxtEstilo est = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  float tw = largura(est, toastTexto);
  float w = anim_clamp(tw + 84.0f, 220.0f, 760.0f);
  float y = HUB_TOAST_BASE_Y - HUB_TOAST_H + dy;
  GfxRect pill = {HUB_TOAST_X, y, w, HUB_TOAST_H};
  hubCor(pill, NV_R_PILL, hubVidro() ? NV_C_GLASS_SOLID : NV_C_SOLID_CHIP, alpha);
  hubAnel(pill, NV_R_PILL, 1.0f, NV_C_STROKE_SOFT, 0.85f * alpha);
  int isWarn = strstr(toastTexto, ".wgt") != NULL || strstr(toastTexto, "autor") != NULL;
  const char *ic = isWarn ? "aj_lock" : "aj_check";
  unsigned icTok = isWarn ? NV_C_AMBER : NV_C_STATUS_GREEN;
  gfx_icone((GfxRect){pill.x + 18.0f, pill.y + 13.0f, 22.0f, 22.0f}, ic, hubR(icTok), hubG(icTok), hubB(icTok), alpha);
  hubTxtBruta(est, toastTexto, pill.x + 50.0f, pill.y + 11.0f, w - 70.0f, NV_C_TEXT_PRIMARY, alpha, 0);
}

static void hubPerguntaDesenhar(void) {
  float a = hubPerguntaAnim;
  if (a <= 0.002f) return;
  float ease = hubReduzido() ? a : hubExpoOut(a);
  float veilAlpha = hubReduzido() ? a : anim_clamp(a * 1.4f, 0.0f, 1.0f);
  int vid = hubVidro();
  GLuint blurFonte = vid ? gfx_modal_blur_obter() : 0;
  hubCor((GfxRect){0.0f, 0.0f, 1920.0f, 1080.0f}, 0.0f, vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, veilAlpha);
  if (vid) gfx_vidro_cobrir();

  float dy = hubReduzido() ? 0.0f : (1.0f - ease) * 24.0f;
  GfxRect sheet = {540.0f, 318.0f + dy, 840.0f, 396.0f};
  if (vid) {
    int camAnt = gfx_vidro_camada;
    GLuint ant = blurFonte ? gfx_vidro_fonte_fixa(blurFonte) : 0;
    gfx_vidro_camada = 1;
    plrui_material(sheet, NV_R_ISLAND_MODAL, 1, ease);
    if (blurFonte) gfx_vidro_fonte_fixa(ant);
    gfx_vidro_camada = camAnt;
    hubCor(sheet, NV_R_ISLAND_MODAL, NV_C_GLASS_MODAL, ease);
    hubAnel(sheet, NV_R_ISLAND_MODAL, 1.0f, NV_C_STROKE_SOFT, 0.85f * ease);
  } else {
    plrui_material(sheet, NV_R_ISLAND_MODAL, 1, ease);
    hubCor(sheet, NV_R_ISLAND_MODAL, NV_C_SOLID_INFO, ease);
    hubAnel(sheet, NV_R_ISLAND_MODAL, 1.0f, NV_C_ISLAND_SOLID_STROKE, ease);
  }

  float pad = 48.0f;
  hubCor((GfxRect){sheet.x + pad, sheet.y + 42.0f, 44.0f, 44.0f}, NV_R_COMPACT, hubKeyTok(), ease);
  gfx_icone((GfxRect){sheet.x + pad + 11.0f, sheet.y + 53.0f, 22.0f, 22.0f}, "aj_puzzle", GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f * ease);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), hubPerguntaOrigem, sheet.x + pad + 58.0f, sheet.y + 53.0f, 460.0f, NV_C_GLASS_MUT, ease, 0);

  {
    char hhmm[16], init[8];
    hubClockAvatarGet(hhmm, sizeof hhmm, init, sizeof init);
    float cpw = 152.0f, cph = 48.0f, cpx = sheet.x + sheet.w - pad - cpw, cpy = sheet.y + 40.0f;
    hubCor((GfxRect){cpx, cpy, cpw, cph}, NV_R_PILL, hubChipTok(), ease);
    hubAnel((GfxRect){cpx, cpy, cpw, cph}, NV_R_PILL, 1.0f, hubStrokeTok(), 0.70f * ease);
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_LABEL_WEIGHT), hhmm, cpx + 18.0f, cpy + 11.0f, 64.0f, NV_C_TEXT_PRIMARY, ease, 0);
    hubCor((GfxRect){cpx + 94.0f, cpy + 12.0f, 1.0f, 24.0f}, 0.0f, NV_C_GLASS_DIVIDER, ease);
    hubCor((GfxRect){cpx + 108.0f, cpy + 8.0f, 32.0f, 32.0f}, NV_R_PILL, NV_C_AVATAR_VIOLET, ease);
    TxtEstilo ie = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
    hubTxtBruta(ie, init, cpx + 124.0f - largura(ie, init) * 0.5f, cpy + 14.0f, 28.0f, NV_C_TEXT_PRIMARY, ease, 0);
  }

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
  hubModalButton(rb0, hubPerguntaCta, hubPerguntaFocus == 0, ease);
  hubModalButton(rb1, i18n("Agora não"), hubPerguntaFocus == 1, ease);

  const char *k[] = {"◀ ▶", "OK", "Voltar"};
  const char *l[] = {"Botões", hubPerguntaFocus == 0 ? "Confirmar" : "Agora não", "Cancelar"};
  float dw = plrui_dicas(k, l, 3, -1.0f, 0.0f, 0, 1.0f);
  plrui_dicas(k, l, 3, dw > 0.0f ? (960.0f - dw * 0.5f) : (sheet.x + 190.0f), sheet.y + sheet.h + 28.0f, 0, ease);
}

static void hubTopChrome(Uint32 agora, int busy, float entry) {
  float x = 212.0f, y = 54.0f;
  TxtEstilo est = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  TxtEstilo leafEst = hubPapel(NV_TXT_BODY_L_STRONG_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT);
  if (presetPanel()) {
    presetBreadcrumb(x, y, entry);
  } else if (pagina == PAINEL) {
    x += hubTxtBruta(est, i18n("Gerenciar add-ons"), x, y, 300.0f, NV_C_GLASS_FG_3, entry, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * entry);
    x += 24.0f;
    x += hubTxtBruta(est, i18n("Hub AIOStreams"), x, y, 300.0f, NV_C_GLASS_FG_3, entry, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * entry);
    x += 24.0f;
    hubTxtBruta(leafEst, i18n("Visão geral"), x, y - 1.0f, 400.0f, NV_C_TEXT_PRIMARY, entry, 0);
  } else if (pagina < PAINEL) {
    x += hubTxtBruta(est, i18n("Gerenciar add-ons"), x, y, 300.0f, NV_C_GLASS_FG_3, entry, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * entry);
    x += 24.0f;
    x += hubTxtBruta(est, i18n("Conectar ou importar"), x, y, 320.0f, NV_C_GLASS_FG_3, entry, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * entry);
    x += 24.0f;
    hubTxtBruta(leafEst, "AIOStreams", x, y - 1.0f, 300.0f, NV_C_TEXT_PRIMARY, entry, 0);
  } else {
    const char *parent = pagina == LINKS ? i18n("Conta e instância")
      : pagina == LEGENDAS ? i18n("Catálogos e formato")
      : (pagina == TITULO || pagina == TITULO_BUSCA) ? i18n("Diagnóstico")
      : pagina == REVISAR ? i18n("Conta e instância") : NULL;
    x += hubTxtBruta(est, i18n("Hub AIOStreams"), x, y, 300.0f, NV_C_GLASS_FG_3, entry, 0) + 12.0f;
    gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * entry);
    x += 24.0f;
    if (parent) {
      x += hubTxtBruta(est, parent, x, y, 320.0f, NV_C_GLASS_FG_3, entry, 0) + 12.0f;
      gfx_icone((GfxRect){x, y + 6.0f, 14.0f, 14.0f}, "aj_chevron-right", 1, 1, 1, 0.45f * entry);
      x += 24.0f;
    }
    const char *leafTitle = (pagina == TITULO_BUSCA) ? titulos[TITULO] : titulos[pagina];
    hubTxtBruta(leafEst, i18n(leafTitle), x, y - 1.0f, 480.0f, NV_C_TEXT_PRIMARY, entry, 0);
  }

  if (pendente || busy) {
    plrui_anel(1540.0f, 64.0f, 24.0f, 1, agora, entry);
    hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Conferindo…"), 1564.0f, 54.0f, 128.0f, NV_C_GLASS_MUT, entry, 0);
  }

  GfxRect pill = {1700.0f, 32.0f, 172.0f, 64.0f};
  if (hubVidro()) plrui_material(pill, 32.0f, 0, entry);
  else {
    hubCor(pill, 32.0f, NV_C_SOLID_CHIP, entry);
    hubAnel(pill, 32.0f, 1.0f, NV_C_ISLAND_SOLID_STROKE, entry);
  }
  char hhmm[16], init[8];
  hubClockAvatarGet(hhmm, sizeof hhmm, init, sizeof init);
  hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), hhmm, 1726.0f, 49.0f, 70.0f, NV_C_TEXT_PRIMARY, entry, 0);
  hubCor((GfxRect){1801.0f, 46.0f, 1.0f, 36.0f}, 0.0f, NV_C_GLASS_DIVIDER, entry);
  hubCor((GfxRect){1813.0f, 45.0f, 38.0f, 38.0f}, NV_R_PILL, NV_C_AVATAR_VIOLET, entry);
  TxtEstilo ie = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
  hubTxtBruta(ie, init, 1832.0f - largura(ie, init) * 0.5f, 54.0f, 30.0f, NV_C_TEXT_PRIMARY, entry, 0);
}

static void desenhar(Uint32 agora);
void aioui_desenhar(Uint32 agora) {
  navigationCount = 0;
  int semAro = gfx_vidro_sem_aro; gfx_vidro_sem_aro=1;
  desenhar(agora);
  gfx_vidro_sem_aro = semAro;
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
  hubCor((GfxRect){0, 0, 1920, 1080}, 0, hubVidro() ? NV_C_GLASS_BG : NV_C_BG_NEUTRAL, 1.0f);
  if (hubVidro()) {
    GLuint fundo = tex_obter_hero(arteFundo);
    if (fundo) gfx_textura((GfxRect){0, 0, 1920, 1080}, fundo);
    else {
      gfx_luz_canto((GfxRect){0, 0, 1920, 1080}, 0, 1680.0f, -120.0f, 1200.0f, hubR(NV_C_ACCENT), hubG(NV_C_ACCENT), hubB(NV_C_ACCENT), 0.14f);
      gfx_luz_canto((GfxRect){0, 0, 1920, 1080}, 0, 220.0f, 1100.0f, 1100.0f, hubR(NV_C_AVATAR_VIOLET), hubG(NV_C_AVATAR_VIOLET), hubB(NV_C_AVATAR_VIOLET), 0.12f);
    }
  }
  pthread_mutex_lock(&trava); int busy = ocupado; pthread_mutex_unlock(&trava);
  hubTopChrome(agora, busy, entry);

  gfx_opacidade_grupo = alpha * entry * anim_suave(corpo);
  deslocamento = (1.0f - entry) * NV_ENTRA_DY;
  if (deslocamento) gfx_transformar(0, 0, 1, 0, deslocamento);
  int destino = pagina, regra = regraSelecionada, evidencia = evidenciaSelecionada;
  pagina = paginaAnterior < 0 ? pagina : paginaAnterior;
  regraSelecionada = regraVisivel; evidenciaSelecionada = evidenciaVisivel;
  if (pagina < PAINEL) setup(); else workspace();
  pagina = destino; regraSelecionada = regra; evidenciaSelecionada = evidencia;
  if (deslocamento) gfx_sem_transformar();
  deslocamento = 0;

  hubDestinoPagina = -1;
  gfx_opacidade_grupo = alpha * entry;
  hubToastDesenhar(agora ? agora : SDL_GetTicks());
  hubPerguntaDesenhar();
  gfx_opacidade_grupo = alpha;
  if (connectOpen) { navigationCount = 0; connectDraw(agora); }
  if (teclado_aberto()) teclado_desenhar(agora);
}
#ifdef NV_SHOT_HOOKS
void aioui_shot_connect(int state) {
  connectOpen = connectShot = 1; connectState = state; connectFocus = 0;
  snprintf(connectUrl, sizeof connectUrl, "https://pair.example.invalid/aio/#2222222222224222a222222222222222");
}
void aioui_shot(int p, const AioSnapshot *s) {
  hubShotId = 0; memset(&hubShotCfg, 0, sizeof hubShotCfg);
  clearAuthorization();
  hubResetTransientState();
  abertura = 0; saindo = 0; paginaAnterior = -1; historyCount = 0; navigationCount = 0;
  sidebarOpen = 0; dashboardReturn = connectOpen = connectShot = 0;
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
      memset(focoAnim, 0, sizeof focoAnim); memset(focoProg, 0, sizeof focoProg);
      focoAnim[0][0] = 0.50f; focoAnim[0][1] = 0.50f;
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
    focoProg[lateral != 0][foco] = 1.0f;
  }
  if (local.toast && local.toast[0]) {
    hubToastMostrar(local.toast, 0, SDL_GetTicks());
    snprintf(toastUltimoMsg, sizeof toastUltimoMsg, "%s", local.toast);
  }
}
#endif
