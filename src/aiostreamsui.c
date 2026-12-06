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
  "Conectar", "Escolha uma instância", "Importar configuração", "Serviços e preferências", "Pronto",
  "Tudo que o AIOStreams traz", "Conta e instância", "Add-ons e serviços", "Filtros e ordenação",
  "Catálogos e formato", "Diagnóstico", "Avançado", "Links", "Legendas",
  "Inspeção do título", "Buscar título", "Alterações propostas (segredos ocultos)"
};
static const char *const icons[] = {"aj_layout-dashboard","aj_user","aj_layers","aj_sliders-horizontal","aj_library","aj_activity","aj_settings-2"};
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
static float abertura, corpo=1, entradaTempo, scrollFoco, scrollVel;
static float focoAnim[2][AIO_DETAIL_MAX+40];
static float listaPos, deslocamento;
static float janela(int manter,int total,int visiveis,int ativo) {
  float pos=ativo ? anim_clamp(scrollFoco-manter,0,fmaxf(0,total-visiveis)) : 0;
  // The spring can settle just below an integer; truncation would hide the focused last row.
  return fabsf(pos-roundf(pos))<.001f ? roundf(pos) : pos;
}
// Row at r slots from the window top fades in/out across one slot, so a fractional offset never pops.
static float rolaAlfa(float r,int vis) { return anim_clamp(r+1,0,1)*anim_clamp(vis-r,0,1); }
static float focoDe(int i,int nav) {
  return i>=0 && i<AIO_DETAIL_MAX+40 ? focoAnim[nav!=0][i] : 0;
}
static int regraSelecionada=-1, evidenciaSelecionada;
static void dashboardMovimento(float dt);
static void movimento(float dt) {
  abertura=t21_entrada(abertura,dt,!saindo);
  dashboardMovimento(dt);
  sidebarOpen=anim_mola(sidebarOpen,lateral?1:0,dt,NV_MOLA_FOCO);
  if(paginaAnterior<0) {
    paginaAnterior=pagina; regraVisivel=regraSelecionada; evidenciaVisivel=evidenciaSelecionada;
    corpo=0; entradaTempo=0;
  }
  int mesma=paginaAnterior==pagina && regraVisivel==regraSelecionada && evidenciaVisivel==evidenciaSelecionada;
  corpo=anim_rampa(corpo,mesma,dt,90);
  if(!mesma && corpo<=0) {
    paginaAnterior=pagina; regraVisivel=regraSelecionada; evidenciaVisivel=evidenciaSelecionada;
    entradaTempo=0; scrollFoco=0; scrollVel=0;
    memset(focoAnim,0,sizeof focoAnim);
  }
  entradaTempo+=dt;
  scrollFoco=anim_mola2(&scrollVel,scrollFoco,lateral?0:foco,dt,NV_MOLA2_SCROLL);
  {
    float decayFoco = (dt <= 0 || anim_politica_reduzida) ? 1.0f : 1.0f - expf(-NV_MOLA_FOCO * dt);
    float decayDesfoco = (dt <= 0 || anim_politica_reduzida) ? 1.0f : 1.0f - expf(-NV_MOLA_DESFOCO * dt);
    for (int nav = 0; nav < 2; nav++) {
      for (int i = 0; i < AIO_DETAIL_MAX + 40; i++) {
        float cur = focoAnim[nav][i];
        float target = (!saindo && lateral == nav && foco == i) ? 1.0f : 0.0f;
        if (cur == target) continue;
        float alpha = target > cur ? decayFoco : decayDesfoco;
        float nxt = cur + (target - cur) * alpha;
        focoAnim[nav][i] = fabsf(nxt - target) < 0.0005f ? target : nxt;
      }
    }
  }
}

static unsigned versao, geracao;
static int catalogoSelecionado, linkSelecionado=-1, maisHosts;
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
static int conectada(void) { return snap.valida && !soManifesto; }
static const char *configStatus(void) {
  return snap.configurada && snap.configEmbedded ? i18n("Configuração do manifesto") :
    snap.configurada && !soManifesto ? i18n("Configuração conectada") :
    snap.configAccess==AIO_RESTRICTED ? i18n("Configuração restrita; streams disponíveis") : i18n("Somente manifesto");
}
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
}
static void encerrar(void) {
  aberto = 0;
  freeStatusCat();
  subEditReset();
  clearAuthorization();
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
  char qLow[128]; size_t ql = 0;
  for (; buscaTermo[ql] && ql < sizeof qLow - 1; ql++) qLow[ql] = (char)tolower((unsigned char)buscaTermo[ql]);
  qLow[ql] = 0;
  int cn = cat_n();
  for (int i = 0; i < cn && n < max; i++) {
    const CatItem *it = cat_item(i);
    if (!it || !it->imdb[0] || !it->titulo[0]) continue;
    char tLow[160]; size_t tl = 0;
    for (; it->titulo[tl] && tl < sizeof tLow - 1; tl++) tLow[tl] = (char)tolower((unsigned char)it->titulo[tl]);
    tLow[tl] = 0;
    if (strstr(tLow, qLow)) addTitleHit(out, &n, max, it);
  }
  return n;
}

void aioui_abrir(int i) {
  abertura=0; saindo=0; paginaAnterior=-1; historyCount=0; navigationCount=0;
  sidebarOpen=0; dashboardReturn=connectOpen=dashboardFoco=0;
  freeStatusCat();
  subEditReset();
  clearAuthorization();
  aberto=1; geracao++; foco=0; lateral=0; entrada=pendente=0; indice=i;
  if (i >= 0) { instanciaSelecionada = i; instanciaVersao = addons_versao(); }
  alvo[0]=0; proximaConsulta=0; proximaEp[0]=0; buscaTermo[0]=0; histCount=0; histSel=-1; nuvioSyncState=0;
  regraSelecionada=linkSelecionado=-1; evidenciaSelecionada=0; soManifesto=0; ultimaAtualizacao=0;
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
  regraSelecionada=-1; linkSelecionado=-1; evidenciaSelecionada=0; tituloPointOff=0; celular_fechar();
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
static int nConteudo(void) {
  if (subModo != SUB_NENHUM) return subNConteudo();
  if(pagina==SEM) return 3;
  if(pagina==INSTANCIA) return 11;
  if(pagina==SERVICOS) return 6;
  if(pagina==IMPORTAR) return 2;
  if(pagina==PRONTO) return 2;
  if(pagina==PAINEL) return 11;
  if(pagina==CONTA) { int inst[64]; int ni = aioui_instancias(inst, 64); return (ni > 1 ? ni : 0) + 9; }
  if(pagina==CATALOGOS) return snap.catalogos+5;
  if(pagina==FONTES) return snap.addons-nLegendas()+snap.servicos+9;
  if(pagina==LEGENDAS) return nLegendas()+snap.legendas+2;
  if(pagina==LINKS) return snap.links+3;
  if(pagina==FILTROS) {
    if(regraSelecionada>=0) { int n=2; for(int i=0;i<snap.detalhes;i++) if(regraPertence(&snap.detalhe[i])) n++; return n; }
    return 11;
  }
  if(pagina==SAUDE) return 4 + (histCount > 0 ? histCount : 0);
  if(pagina==AVANCADO) return 14;
  if(pagina==REVISAR) return editState.hasConflict ? 3 : 2;
  if(pagina==TITULO_BUSCA) { AioTitleHit hits[16]; int n = collectTitleHits(hits, 16); return n + 2; }
  if(pagina==TITULO) return (evidenciaSelecionada?snap.evidencias:snap.resultados)+3;
  return 2;
}
static int temBotoesFatos(void) {
  if (subModo != SUB_NENHUM) return 0;
  return (pagina >= CONTA && pagina <= AVANCADO) || pagina == LINKS || pagina == LEGENDAS;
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
    lateral=0; foco=pagina==PAINEL?dashboardFoco:0; navigationCount=0;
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
    } else campo(3);
  } else if(pagina==PRONTO) mudar(snap.valida?(foco?CATALOGOS:PAINEL):(foco?SERVICOS:IMPORTAR));
  else if(pagina==PAINEL) {
    if(foco<6 && !snap.valida && foco!=0 && foco!=4) { geracao++; atualizarRede(0); }
    else if(foco<6 && !snap.configurada && (foco==1 || foco==2)) { foco=9; acao(); }
    else if(foco<6) {
      const int pages[]={CONTA, FONTES, FILTROS, CATALOGOS, SAUDE, AVANCADO};
      mudar(pages[foco]);
    }
    else if(foco==6) campo(2);
    else if(foco==7) mudar(FONTES);
    else if(foco==8) fechar();   // back to Complementos, where this screen opens from
    else if(foco==9) {
      connectOpen=1; connectFocus=0; connectStart();
    }
    else { geracao++; atualizarRede(0); }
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
    int nonLeg = 0;
    for (int i = 0; i < snap.addons; i++) if (!snap.addon[i].legenda) nonLeg++;
    int n=nonLeg+snap.servicos;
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
    if (foco == 0) mudar(REVISAR);
    else if (foco == 1 && editUndoAvailable(SDL_GetTicks())) startMutationPedido(AIO_OP_UNDO_SAVE, 0);
    else if (foco == 2) mudar(LEGENDAS);
    else if (foco == 3) mudar(LINKS);
    else if (foco == 4) openSub(SUB_AV_SEL_SYNC, 0, foco);
    else if (foco == 5) openSub(SUB_AV_GROUPS, 0, foco);
    else if (foco == 6) openSub(SUB_AV_PROXY, 0, foco);
    else if (foco == 7) openSub(SUB_AV_PLAYBACK, 0, foco);
    else if (foco == 8) openSub(SUB_AV_VARIANTS, 0, foco);
    else if (foco == 9) { startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, "templates"); openSub(SUB_AV_COMMUNITY, 0, foco); }
    else if (foco == 10) openSub(SUB_AV_PROFILES_CLIENTS, 0, foco);
    else if (foco == 11) openSub(SUB_AV_ANALYTICS, 0, foco);
    else if (foco == 12) openSub(SUB_AV_WATCHSTATE, 0, foco);
    else mudar(SERVICOS);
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
    if(foco<snap.links) {
      int k=0;
      for(int i=0;i<snap.resultados;i++) if(strcmp(snap.resultado[i].tipo,"HTTP") && strcmp(snap.resultado[i].tipo,"P2P") && strcmp(snap.resultado[i].tipo,"Desconhecido")) {
        if(k++==foco) { if(celular_abrir_link(i18n("Abrir no celular"),snap.resultado[i].destino)) linkSelecionado=i; break; }
      }
    } else if(foco==snap.links) campo(2);
    else mudar(foco==snap.links+1?IMPORTAR:FONTES);
  } else if(pagina==LEGENDAS) {
    if(foco==0) campo(2);
    else if(foco<=nLegendas() || foco==nConteudo()-1) mudar(SERVICOS);
  } else if(pagina==TITULO_BUSCA) {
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
    else if(foco==0) campo(2); else if(foco==1) { geracao++; atualizarRede(0); }
    else if(foco>=2 && foco-2<snap.resultados && snap.resultado[foco-2].destino[0]) {
      if(celular_abrir_link(i18n("Abrir no celular"),snap.resultado[foco-2].destino)) linkSelecionado=foco-2;
    }
  } else if(pagina==SAUDE) {
    if(foco==0) {
      if (rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks()) > 0) {
        rateCooldownClear(apiBase[0]?apiBase:host);
        snprintf(mensagem, sizeof mensagem, "%s", i18n("Espera cancelada."));
      } else { geracao++; atualizarRede(0); }
    } else if (foco == 1) campo(2);
    else if (foco == 2) mudar(TITULO);
    else if (foco - 3 >= 0 && foco - 3 < histCount) {
      histSel = foco - 3;
      snap.http[3] = histCache[histSel].http; snap.ms[3] = (int)histCache[histSel].clientMs;
      snap.estatisticas = histCache[histSel].statistics; snap.erros = histCache[histSel].errors;
      snap.playable = histCache[histSel].playable;
      snap.evidencias = histCache[histSel].evidenceCount; snap.evidenceOmitted = histCache[histSel].omitted;
      memcpy(snap.evidencia, histCache[histSel].evidence, sizeof snap.evidencia);
      evidenciaSelecionada = 1; mudar(TITULO); evidenciaSelecionada = 1; foco = 2;
    } else if (foco == 3 + histCount) {
      startQueryPedido(AIO_OP_HEALTH_TEST);
      openSub(SUB_SAUDE_TESTE, 0, foco);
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
static void irRail(void) { dashboardFoco=foco; lateral=1; foco=0; navigationCount=0; }
// Rail preview: swap the section without stacking history; Back from any section returns to the overview.
static void previa(int i) {
  int target=PAINEL+i;
  if(target==pagina) return;
  historyCount=0;
  if(target!=PAINEL) { history[0].page=PAINEL; history[0].focus=dashboardFoco; history[0].side=0; historyCount=1; }
  pagina=target; dashboardReturn=0; mensagem[0]=0;
  subEditReset();
  regraSelecionada=-1; linkSelecionado=-1; evidenciaSelecionada=0; tituloPointOff=0; celular_fechar();
}
static int dashboardCompleto(void);
static int cabecalhoIds(int *ids);
static int dashboardCta(void);
static int dashboardVis[6]={3,3,3,3,3,3};
// D-pad follows the drawn grid: header actions, then the banner or the stat row, then cards.
static void dashboardTecla(SDL_Keycode k) {
  int ids[3],n=cabecalhoIds(ids),hi=-1,cta=dashboardCta(),completo=dashboardCompleto();
  for(int i=0;i<n;i++) if(ids[i]==foco) hi=i;
  int up=k==SDLK_UP, down=k==SDLK_DOWN, left=k==SDLK_LEFT, right=k==SDLK_RIGHT;
  if(hi>=0) {
    if(left) { if(hi) foco=ids[hi-1]; else irRail(); }
    else if(right) { if(hi<n-1) foco=ids[hi+1]; }
    else if(down) foco=completo?(hi<2?hi:2):cta;
    return;
  }
  if(foco==cta) {
    if(up) foco=ids[n-1]; else if(down) foco=0; else if(left) irRail();
    return;
  }
  if(foco>=6) { foco=completo?0:cta; return; }
  int rolavel=completo || (foco>=4 && (snap.valida || foco==5));
  int total=dashboardTotal(foco), vis=dashboardVis[foco], step=down-up;
  if(rolavel && step && dashboardLinha[foco]+step>=0 && dashboardLinha[foco]+step<=total-vis) { dashboardLinha[foco]+=step; return; }
  if(completo) {
    if(up) foco=foco>=3?foco-3:ids[foco<n?foco:n-1];
    else if(down) { if(foco<3) foco+=3; }
    else if(left) { if(foco%3) foco--; else irRail(); }
    else if(right && foco%3<2) foco++;
  } else if(foco<4) {
    if(left) { if(foco) foco--; else irRail(); }
    else if(right) { if(foco<3) foco++; }
    else if(up) foco=cta;
    else if(down) foco=!snap.valida?4:foco<2?4:5;
  } else if(!snap.valida) {
    // Unavailable catalogs collapse to a row above the full-width diagnostics.
    if(left) irRail();
    else if(up) foco=foco==5?4:0;
    else if(down && foco==4) foco=5;
  } else {
    if(left) { if(foco==5) foco=4; else irRail(); }
    else if(right) foco=5;
    else if(up) foco=foco==4?0:2;
  }
}
void aioui_evento(const SDL_Event *e) {
  if(!aberto) return;
  if(saindo) return;
  if(teclado_aberto()) { teclado_evento(e); return; }
  if(e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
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
    if(pagina==PAINEL && lateral) { lateral=0; foco=dashboardFoco; navigationCount=0; return; }
    if(dashboardReturn) {
      pagina=PAINEL; lateral=0; foco=dashboardFoco; dashboardReturn=0;
      if(historyCount && history[historyCount-1].page==PAINEL) historyCount--;
      navigationCount=0; return;
    }
    if(entrada==3 || linkSelecionado>=0) { celular_fechar(); entrada=0; linkSelecionado=-1; return; }
    if (subModo != SUB_NENHUM && subVoltar()) return;
    if(pagina==FILTROS && regraSelecionada>=0) { foco=regraSelecionada+1; lateral=0; regraSelecionada=-1; return; }
    if(historyCount) {
      historyCount--; pagina=history[historyCount].page;
      foco=history[historyCount].focus; lateral=history[historyCount].side;
      navigationCount=0; celular_fechar();
      if(pagina==PAINEL) dashboardReturn=0;
    } else fechar();
    return;
  }
  if(pagina==PAINEL && !lateral && (k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT || k==SDLK_RIGHT)) {
    dashboardTecla(k); return;
  }
  // Moving along the rail previews each section at once, so the rail visibly opens pages.
  if(lateral && pagina>=PAINEL && pagina<=AVANCADO && (k==SDLK_UP || k==SDLK_DOWN)) {
    int next=foco+(k==SDLK_DOWN?1:-1);
    if(next>=0 && next<7) { foco=next; previa(next); }
    return;
  }
  if(lateral && pagina>=PAINEL && pagina<=AVANCADO && k==SDLK_RIGHT) {
    lateral=0; foco=pagina==PAINEL?dashboardFoco:0; navigationCount=0; return;
  }
  if(pagina==PAINEL && lateral && k==SDLK_RIGHT) { lateral=0; foco=dashboardFoco; navigationCount=0; return; }
  if (subModo != SUB_NENHUM && (k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT || k==SDLK_RIGHT || k==SDLK_PAGEUP || k==SDLK_PAGEDOWN) && subEvento(k)) return;
  if(k==SDLK_UP || k==SDLK_DOWN || k==SDLK_LEFT || k==SDLK_RIGHT) {
    int first=0,total=0,step=(k==SDLK_DOWN)-(k==SDLK_UP);
    if(subModo != SUB_NENHUM) total=subNConteudo();
    else if(pagina==CATALOGOS) total=snap.catalogos;
    else if(pagina==TITULO) { first=2;total=evidenciaSelecionada?snap.evidencias:snap.resultados; }
    else if(pagina==FONTES) total=snap.addons-nLegendas()+snap.servicos+7;
    else if(pagina==LINKS) total=snap.links;
    else if(pagina==FILTROS) total=regraSelecionada>=0?nConteudo()-1:11;
    else if(pagina==LEGENDAS) total=nConteudo()-2;
    else if(pagina==SAUDE) total=nConteudo();
    int adjacent=foco+step,visible=0;
    for(int i=0;i<navigationCount;i++) if(navigationTargets[i].foco==adjacent && navigationTargets[i].lateral==0) visible=1;
    // Reveal an adjacent hidden row before geometry can select a footer.
    if(!lateral && step && foco>=first && foco<first+total && adjacent>=first && adjacent<first+total && !visible) { foco=adjacent;return; }
    int current=-1;
    for(int i=0;i<navigationCount;i++) if(navigationTargets[i].foco==foco && navigationTargets[i].lateral==lateral) current=i;
    int next=focus_rect_nearest(navigationRects,navigationCount,current,
      (k==SDLK_RIGHT)-(k==SDLK_LEFT),(k==SDLK_DOWN)-(k==SDLK_UP));
    if(next>=0) { foco=navigationTargets[next].foco; lateral=navigationTargets[next].lateral; return; }
  }
  if(pagina==CATALOGOS && !lateral && foco<snap.catalogos && (k==SDLK_PAGEUP || k==SDLK_PAGEDOWN)) {
    int f=fileira(foco);
    if(f>=0) { fil_mover(f,k==SDLK_PAGEUP?-1:1); desc_remontar_fileiras(); }
    return;
  }
  if(pagina==INSTANCIA && (k==SDLK_UP || k==SDLK_DOWN)) {
    const int ordem[]={0,1,2,3,10,7,8,9}, outras[]={4,5,6,10,7,8,9};
    const int *v=maisHosts?outras:ordem; int n=maisHosts?7:8;
    for(int i=0;i<n;i++) if(v[i]==foco) {
      int j=i+(k==SDLK_UP?-1:1); if(j>=0 && j<n) foco=v[j]; return;
    }
  }
  if(k==SDLK_LEFT && pagina>=PAINEL && pagina!=REVISAR && pagina!=TITULO_BUSCA && subModo==SUB_NENHUM) { lateral=1; foco=pagina<=AVANCADO?pagina-PAINEL:0; }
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
static void texto(TxtEstilo e,const char *s,float x,float y,float w,int cor) {
  float escala=gfx_escala_txt();
  if(e==TXT_ILHA_SUB)e=TXT_ILHA_SUB_L;
  TXT_INI();
  TxtLinha t=txt_linha_corta(e,s,cor,cor,cor,255,w/escala);
  txt_desenhar(t,x/escala,y/escala);
  TXT_FIM();
}
static float blocoEstilo(TxtEstilo estilo,const char *s,float x,float y,float w,float leading,int linhas) {
  float scale=gfx_escala_txt();
  TXT_INI();
  float h=txt_bloco_corta(estilo,s,238,238,238,x/scale,y/scale,w/scale,leading,1,linhas)*scale;
  TXT_FIM();
  return h;
}
static void bloco(const char *s,float x,float y,float w,int linhas) {
  float alpha=gfx_opacidade_grupo; gfx_opacidade_grupo=alpha*.72f;
  blocoEstilo(TXT_ILHA_SUB,s,x,y,w,28,linhas);
  gfx_opacidade_grupo=alpha;
}
static void painel(float x,float y,float w,float h) {
  GfxRect r={x,y,w,h};
  t21_ilha_folha(r,T21_R_MODAL,1);
}
static void pointer(int i,int b) {
  if(pagina==PAINEL && b && !lateral) dashboardFoco=foco;
  lateral=b; foco=i;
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
  snprintf(out,sizeof out,"AIOStreams");
  return out;
}
static void click(int i,int b) { pointer(i,b); acao(); }
static void voltarClick(int a,int b) {
  (void)a; (void)b; SDL_Event e={0}; e.type=SDL_KEYDOWN; e.key.keysym.sym=SDLK_ESCAPE;
  aioui_evento(&e);
}
static float entradaDe(int coluna,int fila) {
  return ajustes_animacoes_reduzidas_usuario()?1:revela_entra(1,revela_onda_atraso(coluna,fila),1+(Uint32)(entradaTempo*1000));
}
static float itemInicio(int coluna,int fila,float *y) {
  float alpha=gfx_opacidade_grupo, entry=entradaDe(coluna,fila);
  gfx_opacidade_grupo=alpha*entry;
  *y+=(1-entry)*NV_ENTRA_DY;
  return alpha;
}
static void linha(int i,const char *icon,const char *nome,const char *sub,float x,float y,float w) {
  float h=pagina==SEM?145:94, ty=pagina==SEM?38:17;
  if(y+h<260 || y>920) return;
  float alpha=gfx_opacidade_grupo;
  float edge=anim_clamp(fminf((y+h-260)/24,(920-y)/24),0,1);
  float entry=entradaDe(pagina==PAINEL?i%2:0,pagina==PAINEL?i/2:(int)((y-263)/94));
  gfx_opacidade_grupo=alpha*edge*entry;
  y+=(1-entry)*NV_ENTRA_DY;
  plrui_linha_foco((GfxRect){x,y,w,h},22,focoDe(i,0));
  plrui_material((GfxRect){x+20,y+(h-52)/2,52,52},16,0,.45f);
  gfx_icone((GfxRect){x+32,y+(h-28)/2,28,28},icon,.85f,.88f,.89f,1);
  texto(pagina==SEM?TXT_ILHA_NOME_L:TXT_ILHA_NOME,nome,x+94,y+ty,w-152,241);
  texto(TXT_ILHA_SUB,sub,x+94,y+ty+36,w-152,174);
  gfx_icone((GfxRect){x+w-44,y+(h-22)/2,22,22},"aj_chevron-right",.68f,.73f,.76f,1);
  ponteiro_alvo(x,y,w,h,pointer,click,i,0);
  gfx_opacidade_grupo=alpha;
}
static void botaoIc(int i,const char *nome,const char *ic,float x,float y,float w) {
  float scale=gfx_escala_txt();
  GfxRect r={x/scale,y/scale,fmaxf(w/scale,botao_largura(nome,ic,0)),T21_CTRL_H};
  TXT_INI();
  botao_pilula(r,nome,ic,focoDe(i,0),0,0,1);
  TXT_FIM();
  ponteiro_alvo(x,y,r.w*scale,r.h*scale,pointer,click,i,0);
}
static void botao(int i,const char *nome,float x,float y,float w) { botaoIc(i,nome,NULL,x,y,w); }
static float botaoW(int i,const char *nome,const char *ic,float x,float y) {
  botaoIc(i,nome,ic,x,y,0); return botao_largura(nome,ic,0)*gfx_escala_txt();
}
static void qrDesenhar(const char *url,float x,float y,float size) {
  // Shared QR texture: one draw instead of hundreds of modules each frame.
  float scale=size/celb_qr_lado();
  gfx_transformar(0,0,scale,x,y);
  celb_qr_desenhar(url,0,0,1);
  gfx_sem_transformar();
  if(deslocamento) gfx_transformar(0,0,1,0,deslocamento);
}
static void setup(void) {
  painel(72,148,1776,824);
  GLuint logo=tex_obter(arteLogo);
  if(logo) gfx_rect((GfxRect){124,216,48,48},logo,GFX_MARCA,0,0,0,0,1,1,1,1);
  texto(TXT_V2_GRUPO,"AIOStreams",199,206,440,242);
  texto(TXT_ILHA_SUB,i18n("Um addon, todas as suas fontes"),199,248,440,174);
  gfx_cor((GfxRect){661,156,1,815},0,.8f,.84f,.88f,.08f);
  static const char *const story[]={"Um lugar.\nTodas as fontes.","Escolha onde\nele roda.","Sua configuração.\nNesta TV.","Configure uma vez.\nAssista do seu jeito.","Conectado.\nPronto para explorar."};
  int step=pagina==PRONTO?2:pagina==IMPORTAR||pagina==SERVICOS?1:0;
  char kicker[128]; snprintf(kicker,sizeof kicker,"%s · %d / 3",i18n(titulos[pagina]),step+1);
  texto(TXT_ILHA_HORA,kicker,124,312,490,174);
  float storyHeight=blocoEstilo(TXT_V2_A3TIT,i18n(story[pagina]),124,345,490,56,4);
  bloco(i18n("Reúna addons, catálogos e legendas. Configure os detalhes no celular e acompanhe tudo nesta TV."),124,345+storyHeight+34,485,5);
  const char *steps[]={i18n("Escolha sua instância"),i18n("Conecte e configure"),i18n("Valide nesta TV")};
  for(int i=0;i<3;i++) {
    int done=i<step;
    gfx_cor((GfxRect){124,800+i*49,30,30},.5f,.35f,.45f,.47f,i==step?.6f:.22f);
    if(done) gfx_icone((GfxRect){129,805+i*49,20,20},"aj_check",.7f,.76f,.79f,1);
    else { char number[8]; snprintf(number,sizeof number,"%d",i+1); texto(TXT_ILHA_NUM,number,134,806+i*49,20,200); }
    texto(TXT_ILHA_SUB,steps[i],169,800+i*49,450,195);
  }
  if(pagina!=PRONTO) texto(TXT_ILHA_PERGUNTA,pagina==SEM?i18n("Como deseja conectar?"):pagina==SERVICOS?i18n("Etapas da configuração"):i18n(titulos[pagina]),716,204,pagina==SERVICOS?810:1080,240);
  if(pagina==SEM) {
    linha(0,"aj_globe",i18n("Usar uma instância pública"),i18n("Escolha um servidor listado na documentação."),716,263,1078);
    linha(1,"aj_server",i18n("Conectar meu servidor"),i18n("Informe a origem do seu AIOStreams."),716,421,1078);
    linha(2,"aj_smartphone",i18n("Importar configuração existente"),i18n("Traga seu link de instalação."),716,579,1078);
    gfx_cor((GfxRect){716,745,1078,1},0,1,1,1,.08f);
    bloco(i18n("Debrid é opcional. HTTP, P2P e canais dependem da instância e desta TV."),716,774,1040,4);
  } else if(pagina==INSTANCIA) {
    botao(7,i18n("Meu servidor"),716,263,320); botao(8,i18n("Já tenho o link"),1056,263,350);
    for(int i=0;i<3;i++) gfx_cor((GfxRect){1678+i*42,214,34,4},.5f,.65f,.84f,.86f,i==0?1:.18f);
    int start=maisHosts?4:0;
    for(int i=start;i<7 && i<start+4;i++) {
      float y=345+(i-start)*94;
      linha(i,i==3?"aj_server":"aj_globe",nomes[i],i==2?i18n("Pública · Sem P2P, HTTP ou ao vivo"):i==3?i18n("Nightly · Instância de desenvolvedor"):i18n("Estável · Hospedagem comunitária"),716,y,1078);
      const char *badge=i==hostIdx?i18n("Selecionada"):i==2?i18n("Restrita"):i==3?i18n("Nightly"):NULL;
      if(badge) {
        gfx_cor((GfxRect){1620,y+29,126,32},.2f,i==2?.36f:.25f,i==2?.29f:.32f,i==2?.18f:.34f,.65f);
        texto(TXT_ILHA_NUM,badge,1630,y+38,106,216);
      }
    }
    plrui_linha_foco((GfxRect){716,727,1078,60},20,focoDe(10,0));
    texto(TXT_ILHA_SUB,i18n(maisHosts?"Voltar às instâncias principais":"Também na documentação: Kuu’s, ATBP Hosting, Omni’s"),738,745,986,174);
    gfx_icone((GfxRect){1750,745,22,22},"aj_chevron-right",.68f,.73f,.76f,1);
    ponteiro_alvo(716,727,1078,60,pointer,click,10,0);
    bloco(i18n("Cada instância define limites e trata os dados de acesso nela informados. A lista não indica testes realizados."),738,803,1040,2);
    botao(9,i18n("Continuar"),716,877,360);
  } else if(pagina==SERVICOS) {
    const char *check[]={i18n("Serviços"),i18n("Addons"),i18n("Filtros e ordenação"),i18n("Formatador")};
    const char *sub[]={i18n("1. Serviços: debrid ou Usenet, opcionais"),i18n("2. Addons: escolha suas fontes e catálogos"),i18n("3. Filtros e ordenação: revise suas regras"),i18n("4. Formatador: nomes e descrições das fontes")};
    const char *ico[]={"aj_cloud","aj_puzzle","aj_sliders-horizontal","aj_file-text"};
    plrui_material((GfxRect){1668,205,126,34},12,0,.45f);
    gfx_icone((GfxRect){1678,213,18,18},"aj_smartphone",.8f,.85f,.87f,1);
    texto(TXT_ILHA_HORA,i18n("No celular"),1702,214,84,195);
    for(int i=0;i<4;i++) {
      float y=263+i*88, alpha=itemInicio(0,i,&y);
      plrui_linha_foco((GfxRect){716,y,1078,84},22,focoDe(i,0));
      plrui_material((GfxRect){738,y+16,52,52},16,0,.45f);
      gfx_icone((GfxRect){750,y+28,28,28},ico[i],.8f,.85f,.87f,1);
      char numero[160];snprintf(numero,sizeof numero,"%d. %s",i+1,check[i]);
      texto(TXT_ILHA_NOME,numero,810,y+13,920,238);
      const char *descricao=strchr(sub[i],':');
      texto(TXT_ILHA_SUB,descricao?descricao+2:sub[i],810,y+49,920,174);
      gfx_icone((GfxRect){1750,y+31,22,22},"aj_chevron-right",.68f,.73f,.76f,1);
      ponteiro_alvo(716,y,1078,84,pointer,click,i,0);
      gfx_opacidade_grupo=alpha;
    }
    qrDesenhar(configure,716,640,141);
    texto(TXT_ILHA_NOME,i18n("Salvar e instalar no AIOStreams"),882,660,900,238);
    bloco(i18n("Conclua a instalação no celular e volte com o link do manifesto."),882,700,620,2);
    float x=716+botaoW(4,i18n("Tenho meu link de instalação"),"aj_arrow-right",716,808)+16;
    botaoW(5,i18n("Ver exemplo de conclusão"),"aj_check",x,808);
  } else if(pagina==IMPORTAR) {
    if(entrada!=3) qrDesenhar(configure,716,287,206);
    bloco(i18n("Abra a configuração oficial, salve e copie o link de instalação. Envie pelo pareamento já usado pelo Nuvio."),970,314,790,5);
    texto(TXT_ILHA_SUB,i18n("1. Serviços: debrid ou Usenet, opcionais"),716,530,1040,210);
    texto(TXT_ILHA_SUB,i18n("2. Addons: escolha suas fontes e catálogos"),716,571,1040,210);
    plrui_material((GfxRect){716,655,1078,66},20,0,.7f);
    plrui_linha_foco((GfxRect){716,655,1078,66},20,focoDe(1,0));
    texto(TXT_ILHA_ITEM,i18n("Link de instalação"),738,676,1034,220);
    bloco(i18n("Links pessoais permanecem ocultos. Exporte ou importe arquivos JSON pelo celular."),716,745,1040,2);
    if(entrada==3) qrDesenhar(celular_url(),716,305,210);
    ponteiro_alvo(716,655,1078,66,pointer,click,2,0);
    botao(0,i18n("Enviar pelo celular"),716,842,380); botao(1,i18n("Colar link"),1116,842,350);
  } else {
    if(!snap.valida) {
      texto(TXT_ILHA_PERGUNTA,i18n("Ver exemplo de conclusão"),716,307,1040,240);
      texto(TXT_ILHA_SUB,i18n("Exemplo"),716,365,1040,174);
      bloco(i18n("Abra a configuração oficial, salve e copie o link de instalação. Envie pelo pareamento já usado pelo Nuvio."),716,420,1040,3);
      bloco(i18n("Manifesto reconhecido. A validação não garante a reprodução de cada fonte."),716,555,1040,2);
      botao(0,i18n("Tenho meu link de instalação"),716,728,550);
      botao(1,i18n("Voltar"),1286,728,300);
      return;
    }
    gfx_cor((GfxRect){716,195,84,84},.5f,.25f,.32f,.34f,.55f);
    gfx_icone((GfxRect){736,215,44,44},"aj_check",.65f,.84f,.83f,1);
    texto(TXT_ILHA_PERGUNTA,i18n("AIOStreams adicionado"),716,307,1040,240);
    texto(TXT_ILHA_SUB,snap.nome[0]?snap.nome:"AIOStreams",716,361,1040,174);
    const char *checks[]={i18n("Manifesto"),configStatus(),i18n("Credenciais ocultas")};
    for(int i=0;i<3;i++) {
      gfx_icone((GfxRect){716,411+i*43,24,24},"aj_check",.65f,.84f,.83f,1);
      texto(TXT_ILHA_SUB,checks[i],756,411+i*43,1000,220);
    }
    const char *labels[]={i18n("Catálogos"),i18n("Fontes e serviços"),i18n("Legendas")};
    int counts[]={snap.catalogos,snap.addons-nLegendas(),nLegendas()};
    gfx_cor((GfxRect){716,548,1078,1},0,1,1,1,.08f);
    for(int i=0;i<3;i++) { char count[24]; snprintf(count,sizeof count,"%d",counts[i]);
      texto(TXT_V2_GRUPO,count,716+i*180,576,170,240); texto(TXT_ILHA_SUB,labels[i],716+i*180,618,170,174);
    }
    gfx_cor((GfxRect){716,655,1078,1},0,1,1,1,.08f);
    bloco(i18n("Manifesto reconhecido. A validação não garante a reprodução de cada fonte."),716,679,1040,2);
    botao(0,i18n("Abrir painel"),716,728,370); botao(1,i18n("Escolher catálogos"),1106,728,410);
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
  painel(72,148,1362,824); painel(1458,148,390,824);
  texto(TXT_ILHA_TITULO,i18n("Inspeção do título"),108,184,1080,242);
  char subHead[256];
  if (histCount > 0) snprintf(subHead, sizeof subHead, "%s · %s: %d", alvo[0]?alvo:"—", i18n("Histórico (últimas 10)"), histCount);
  else snprintf(subHead, sizeof subHead, "%s", alvo[0]?alvo:"—");
  texto(TXT_ILHA_SUB,subHead,108,245,1040,174);
  botao(0,i18n("Escolher título"),108,283,340); botao(1,i18n("Atualizar"),470,283,240);
  botao(nLinhas()-1,i18n(evidenciaSelecionada?"Consulta de fontes":"Estatísticas"),730,283,360);
  if(evidenciaSelecionada) {
    listaPos=janela(6,snap.evidencias,5,1); int first=(int)listaPos;
    for(int i=first;i<snap.evidencias && i<first+5;i++) {
      AioEvidencia *e=&snap.evidencia[i]; float y=380+(i-listaPos)*98, alpha=itemInicio(0,i-first,&y);
      plrui_linha_foco((GfxRect){108,y,1290,90},22,focoDe(i+2,0));
      gfx_icone((GfxRect){125,y+18,24,24},e->erro?"aj_info":"aj_activity",.7f,.8f,.82f,1);
      char rowTitle[224];
      if (e->provider[0] || e->elapsedMs >= 0) {
        snprintf(rowTitle, sizeof rowTitle, "%s%s%s%s%.0f ms", e->titulo, e->provider[0]?" · ":"", e->provider,
                 e->elapsedMs >= 0 ? " · " : "", e->elapsedMs >= 0 ? e->elapsedMs : 0.0);
      } else snprintf(rowTitle, sizeof rowTitle, "%s", e->titulo);
      texto(TXT_ILHA_NOME,rowTitle,168,y+12,1200,239);
      char rowSub[512];
      if (e->status >= 0 || e->streams >= 0 || e->points > 0) {
        snprintf(rowSub, sizeof rowSub, "%s%s%s · %d streams · %d pts", e->descricao, e->descricao[0]?" · ":"",
                 evidenciaStatusTxt(e->status), e->streams >= 0 ? e->streams : 0, e->points);
      } else snprintf(rowSub, sizeof rowSub, "%s", e->descricao);
      texto(TXT_ILHA_SUB,rowSub,168,y+48,1200,174);
      ponteiro_alvo(108,y,1290,90,pointer,click,i+2,0);
      gfx_opacidade_grupo=alpha;
    }
    if(!snap.evidencias) bloco(searchNeedsAuth?i18n("Busca /api/v1/search exige autorização; entre novamente para diagnóstico completo."):i18n("Não informado"),125,390,1100,3);
    texto(TXT_ILHA_SECAO,i18n("Estatísticas"),1490,184,326,238);
    int sel = (foco >= 2 && foco - 2 < snap.evidencias) ? foco - 2 : 0;
    if (snap.evidencias > 0) {
      AioEvidencia *se = &snap.evidencia[sel];
      float py = 240;
      char mline[256];
      double totMs = se->elapsedMs >= 0 ? se->elapsedMs : (snap.ms[3] >= 0 ? (double)snap.ms[3] : 0.0);
      snprintf(mline, sizeof mline, "%s: %s · %s · %s: %.0f ms · %d streams",
               i18n("Provedor"), se->provider[0]?se->provider:"AIOStreams",
               evidenciaStatusTxt(se->status),
               i18n("Tempo total"), totMs,
               se->streams>=0?se->streams:0);
      texto(TXT_ILHA_SUB, mline, 1490, py, 326, 222); py += 34;
      int pStart = (tituloPointOff >= 0 && tituloPointOff < se->points) ? tituloPointOff : 0;
      for (int p = pStart; p < se->points && p < pStart + 6 && py < 710; p++) {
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
        texto(TXT_ILHA_NUM, ptxt, 1490, py, 326, pt->error > 0 ? 230 : 184);
        py += 28;
      }
      if (se->pointsOmitted > 0) {
        snprintf(mline, sizeof mline, i18n("Ocultos · %d"), se->pointsOmitted);
        texto(TXT_ILHA_NUM, mline, 1490, py, 326, 150);
      } else if (se->points > 6) {
        snprintf(mline, sizeof mline, "%d-%d/%d", pStart + 1,
                 pStart + 6 < se->points ? pStart + 6 : se->points, se->points);
        texto(TXT_ILHA_NUM, mline, 1490, py, 326, 150);
      }
    }
    char evStats[224];
    snprintf(evStats, sizeof evStats, i18n("%d estatísticas · %d erros · %d sem campos obrigatórios"),
             snap.estatisticas >= 0 ? snap.estatisticas : 0,
             snap.erros >= 0 ? snap.erros : 0,
             snap.filtrados >= 0 ? snap.filtrados : 0);
    bloco(evStats, 1490, 740, 326, 3);
    bloco(i18n("Ordem recebida; rejeições anteriores não são fornecidas pelo manifesto."),1490,840,326,4);
    return;
  }
  texto(TXT_ILHA_HORA,i18n("AIO # / Fonte recebida"),125,363,800,148);
  texto(TXT_ILHA_HORA,i18n("Posição na TV"),1025,363,150,148);
  texto(TXT_ILHA_HORA,i18n("Decisão Nuvio"),1175,363,220,148);
  listaPos=janela(9,snap.resultados,8,1); int first=(int)listaPos;
  for(int i=first;i<snap.resultados && i<first+8;i++) {
    float y=389+(i-listaPos)*60, alpha=itemInicio(0,i-first,&y); AioResultado *r=&snap.resultado[i];
    plrui_linha_foco((GfxRect){108,y,1290,59},22,focoDe(i+2,0));
    char num[24]; snprintf(num,sizeof num,"%d",i+1); texto(TXT_ILHA_SUB,num,125,y+20,50,150);
    texto(TXT_ILHA_SECAO,r->nome[0]?r->nome:i18n("Fonte sem nome"),193,y+7,810,238);
    char sub[256]; snprintf(sub,sizeof sub,"%s · %s",i18n(r->tipo),r->cache<0?i18n("Cache desconhecido"):r->cache?i18n("Em cache"):i18n("Fora do cache"));
    texto(TXT_ILHA_NUM,sub,193,y+35,810,174);
    snprintf(num,sizeof num,r->rank?"%d":"—",r->rank); texto(TXT_ILHA_SUB,num,1034,y+20,120,222);
    texto(TXT_ILHA_NUM,decisao(r),1160,y+22,230,184);
    ponteiro_alvo(108,y,1290,60,pointer,click,i+2,0);
    gfx_opacidade_grupo=alpha;
  }
  texto(TXT_ILHA_NUM,i18n("Ordem recebida; rejeições anteriores não são fornecidas pelo manifesto."),124,890,1270,150);
  int selected=foco>=2?foco-2:0;
  texto(TXT_ILHA_HORA,i18n("Decisão Nuvio"),1490,184,326,174);
  if(selected<snap.resultados) {
    AioResultado *r=&snap.resultado[selected];
    blocoEstilo(TXT_ILHA_NOME,r->nome,1490,217,326,34,3);
    static const char *const regras[]={"Equilíbrio","Qualidade máxima","Começar rápido"};
    int prio=ajustes_fonte_prioridade(); if(prio<0||prio>2) prio=0;
    char posicao[24]; snprintf(posicao,sizeof posicao,r->rank?"%d":"—",r->rank);
    const char *chaves[]={i18n("AIOStreams"),i18n("Posição Nuvio"),i18n("Regra automática")};
    const char *valores[]={i18n("Recebido"),posicao,i18n(regras[prio])};
    for(int i=0;i<3;i++) {
      texto(TXT_ILHA_SUB,chaves[i],1490,290+i*34,180,220);
      texto(TXT_ILHA_SUB,valores[i],1672,290+i*34,114,236);
    }
    texto(TXT_ILHA_HORA,i18n("Motivo da decisão"),1490,412,326,174);
    bloco(motivo(r),1490,436,326,6);
  }
  char stats[192]; snprintf(stats,sizeof stats,i18n("%d estatísticas · %d erros · %d sem campos obrigatórios"),snap.estatisticas,snap.erros,snap.filtrados);
  bloco(snap.search?stats:(searchNeedsAuth?i18n("Busca /api/v1/search exige autorização; entre novamente para diagnóstico completo."):i18n("Não informado")),1490,706,326,3);
  bloco(i18n("Ordem e regras dependem desta TV. A inspeção não abre links para verificar reprodução."),1490,780,326,5);
  if(linkSelecionado>=0) qrDesenhar(celular_url(),1490,580,176);
  if(!snap.resultados) bloco(searchNeedsAuth?i18n("Busca /api/v1/search exige autorização; entre novamente para diagnóstico completo."):i18n("Escolha um ID de título para consultar as fontes. Nenhum link de reprodução será aberto."),124,420,1100,4);
}
static int dashboardDetail(int card,int index) {
  for(int i=0;i<snap.detalhes;i++) {
    int g=snap.detalhe[i].grupo;
    if((card==2 && g<=5) || (card==3 && g==6)) if(!index--) return i;
  }
  return -1;
}
static int dashboardTotal(int card) {
  if(card==0) return 4;
  if(card==1) return snap.addons+snap.servicos;
  if(card==3) {
    int n=snap.catalogos;
    if (snap.configurada) for(int i=0;i<snap.detalhes;i++) if(snap.detalhe[i].grupo==6) n++;
    return n;
  }
  if(card==4) return 4+snap.evidencias;
  if(card==5) return 3+(editState.hasParentConfig?1:0)+(editState.hasVariants?1:0);
  int n=0; for(int i=0;i<snap.detalhes;i++) if(snap.detalhe[i].grupo<=5) n++;
  return n;
}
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
  else if(!strncmp(key,"resultLimits",12)) snprintf(out,n,"%s · %s",i18n("Limites"),key+12);
  else snprintf(out,n,"%s",key);
}
static void dashboardRow(int card,int row,char *title,size_t nt,char *value,size_t nv) {
  title[0]=value[0]=0;
  if(card==0) {
    if(row==0) { snprintf(title,nt,"%s",i18n("Instância")); snprintf(value,nv,"%s",host[0]?host:i18n("Não informado")); }
    else if(row==1) {
      snprintf(title,nt,"%s",i18n("Conta e instância"));
      snprintf(value,nv,"%.380s",identidade.has_subpath?apiBase:identidade.config_id[0]?i18n("Conectado"):i18n("Configuração no manifesto"));
    } else if(row==2) {
      snprintf(title,nt,"%s",i18n("Sessão"));
      snprintf(value,nv,"%s",authMode==AIO_AUTH_SESSION?i18n("Cookie em RAM"):authMode==AIO_AUTH_BASIC?i18n("Basic em RAM"):i18n("Somente leitura"));
    } else {
      snprintf(title,nt,"%s",i18n("Rascunho"));
      if(!aio_transporte_permite_edicao()) snprintf(value,nv,"%s",i18n("Somente leitura no navegador da TV"));
      else if(editState.cachedPendingCount>0) snprintf(value,nv,i18n("%d alterações propostas"),editState.cachedPendingCount);
      else snprintf(value,nv,"%s",i18n("Nenhuma alteração pendente"));
    }
  } else if(card==1) {
    AioItem *item=row<snap.addons?&snap.addon[row]:&snap.servico[row-snap.addons];
    int act=row<snap.addons && editState.cachedPresetActive[row]>=0 ? editState.cachedPresetActive[row] : item->ativo;
    snprintf(title,nt,"%s",item->nome);
    snprintf(value,nv,"%s",i18n(act?"Ativado":"Desligado"));
  } else if(card==2) {
    int i=dashboardDetail(card,row); if(i<0) return;
    dashboardLabel(snap.detalhe[i].nome,title,nt);
    snprintf(value,nv,"%s",!strcmp(snap.detalhe[i].valor,"true")?i18n("Ativado"):!strcmp(snap.detalhe[i].valor,"false")?i18n("Desligado"):snap.detalhe[i].valor);
  } else if(card==3) {
    if(row<snap.catalogos) {
      snprintf(title,nt,"%s",snap.catalogo[row].nome);
      snprintf(value,nv,"%s",!strcmp(snap.catalogo[row].tipo,"movie")?i18n("Filmes"):!strcmp(snap.catalogo[row].tipo,"series")?i18n("Séries"):snap.catalogo[row].tipo);
    } else {
      int i=dashboardDetail(card,row-snap.catalogos); if(i<0) return;
      dashboardLabel(snap.detalhe[i].nome,title,nt);
      snprintf(value,nv,"%s",!strcmp(snap.detalhe[i].valor,"true")?i18n("Ativado"):!strcmp(snap.detalhe[i].valor,"false")?i18n("Desligado"):snap.detalhe[i].valor);
    }
  } else if(card==5) {
    if(row==0) { snprintf(title,nt,"%s",i18n("Legendas")); snprintf(value,nv,"%d",snap.legendas+nLegendas()); }
    else if(row==1) { snprintf(title,nt,"%s",i18n("Links")); snprintf(value,nv,"%d",snap.links); }
    else if(row==2) { snprintf(title,nt,"%s",i18n("Rascunho")); snprintf(value,nv,editState.cachedPendingCount>0?"%d":"0",editState.cachedPendingCount); }
    else if(row==3 && editState.hasParentConfig) { snprintf(title,nt,"parentConfig"); snprintf(value,nv,"%s",i18n("Configuração base herdada (parentConfig ativa)")); }
    else { snprintf(title,nt,"%s",i18n("Variantes")); snprintf(value,nv,"%s",editState.variantSummary[0]?editState.variantSummary:"1"); }
  } else if(row==0) {
    snprintf(title,nt,"%s",i18n("Manifesto"));
    snprintf(value,nv,"HTTP %d · %d ms",snap.http[0],snap.ms[0]);
  } else if(row==1) {
    snprintf(title,nt,"%s",i18n("Status da instância"));
    snprintf(value,nv,"HTTP %d · %d ms",snap.http[1],snap.ms[1]);
  } else if(row==2) {
    snprintf(title,nt,"%s",i18n("Última consulta de fontes"));
    if(snap.http[3]) snprintf(value,nv,"HTTP %d · %d ms",snap.http[3],snap.ms[3]);
    else snprintf(value,nv,"%s",i18n("Ainda não medida · Inspecionar título"));
  } else if(row==3) {
    snprintf(title,nt,"%s",i18n("Estatísticas e erros"));
    if(snap.estatisticas>=0 && snap.erros>=0) snprintf(value,nv,"%d / %d",snap.estatisticas,snap.erros);
    else snprintf(value,nv,"%s",i18n("Não informados pela última consulta"));
  } else {
    AioEvidencia *e=&snap.evidencia[row-4];
    snprintf(title,nt,"%s",e->titulo); snprintf(value,nv,"%s",e->descricao);
  }
}
// Dashboard palette (DESIGN.md §3): values primary, labels a step down; the
// accent marks state and the key action; green/amber/red only say healthy,
// partial or failed. Measured on the solid card: 14.9:1 and 7.5:1.
static const float aioTexto[3]={243/255.f,242/255.f,239/255.f};
static const float aioOk[3]={.373f,.827f,.553f}, aioErr[3]={1,.482f,.447f}, aioWarn[3]={.949f,.757f,.306f};
static float txtCor(TxtEstilo e,const char *s,float x,float y,float w,const float *c,float a,int direita) {
  float scale=gfx_escala_txt(); TXT_INI();
  TxtLinha l=txt_linha_corta(e,s,(int)(c[0]*255),(int)(c[1]*255),(int)(c[2]*255),(int)(255*a),w/scale);
  float lw=l.w*scale;
  txt_desenhar(l,(direita?x-lw:x)/scale,y/scale); TXT_FIM();
  return lw;
}
static float largura(TxtEstilo e,const char *s) { return t21_texto_linha(e,s,255,255,255,255,4000).w; }
// One surface per card, never a panel behind them; focus lifts it a step lighter, no ring.
static void superficie(GfxRect r,float raio,float claro,float foco) {
  float g=6*foco; r=(GfxRect){r.x-g,r.y-g,r.w+2*g,r.h+2*g};
  plrui_material(r,raio,0,1);
  gfx_cor(r,raio/r.h,1,1,1,claro+.075f*foco);
}
// State pill: tinted fill, dot and label in the state colour; off is plain grey.
static float selo(float x,float y,const char *s,const float *c,int ligado,int direita) {
  float e=gfx_escala_txt(), h=32*fmaxf(1,e), tw=largura(TXT_AJ_CHIP,s), w=tw+(ligado?40:28);
  if(direita) x-=w;
  y-=(h-32)/2;
  gfx_cor((GfxRect){x,y,w,h},.5f,c[0],c[1],c[2],ligado?.16f:.08f);
  if(ligado) gfx_cor((GfxRect){x+14,y+h/2-4.5f,9,9},.5f,c[0],c[1],c[2],1);
  txtCor(TXT_AJ_CHIP,s,x+(ligado?29:14),y+6*fmaxf(1,e),tw+4,c,ligado?1:.72f,0);
  return w;
}
static void monograma(const char *nome,float x,float y,float d) {
  char m[3]={0}; int n=0, novo=1;
  for(const unsigned char *p=(const unsigned char *)nome;*p && n<2;p++) {
    if(isalnum(*p)) { if(novo || isupper(*p)) m[n++]=(char)toupper(*p); novo=0; } else novo=1;
  }
  gfx_cor((GfxRect){x,y,d,d},.5f,1,1,1,.09f);
  txtCor(TXT_G16B,m,x+(d-largura(TXT_G16B,m))/2,y+d/2-10,d,aioTexto,1,0);
}
static void disco(const char *icone,float x,float y,float d) {
  gfx_cor((GfxRect){x,y,d,d},.5f,1,1,1,.09f);
  gfx_icone((GfxRect){x+d*.25f,y+d*.25f,d*.5f,d*.5f},icone,.953f,.949f,.937f,.9f);
}
static int dashboardCompleto(void) { return snap.valida && snap.configurada; }
static int cabecalhoIds(int *ids) {
  int n=0; if(snap.valida) ids[n++]=10;
  ids[n++]=6; if(dashboardCompleto()) ids[n++]=9;
  return n;
}
static int dashboardCta(void) { return dashboardCompleto()?-1:snap.valida?9:10; }
static const char *botaoNome(int id) {
  return i18n(id==6?"Inspecionar título":id==9?(snap.configAccess==AIO_AVAILABLE?"Reconectar":"Conectar pelo celular"):!snap.valida?"Tentar de novo":"Atualizar");
}
static const char *botaoIcone(int id) { return id==6?"aj_funnel":id==9?"aj_smartphone":"aj_rotate-cw"; }
static void botaoPrimario(int i,float xd,float y) {
  const char *nome=botaoNome(i), *ic=botaoIcone(i);
  float scale=gfx_escala_txt(), w=botao_largura(nome,ic,1);
  GfxRect r={xd/scale-w,y/scale,w,T21_CTRL_H};
  // At rest the key action keeps an accent tint, so it reads as the way forward before focus.
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
  gfx_cor((GfxRect){r.x*scale,r.y*scale,r.w*scale,r.h*scale},.5f,ar,ag,ab,.24f*(1-focoDe(i,0)));
  TXT_INI(); botao_pilula(r,nome,ic,focoDe(i,0),1,0,1); TXT_FIM();
  ponteiro_alvo(r.x*scale,r.y*scale,r.w*scale,r.h*scale,pointer,click,i,0);
}
static void dashboardLinhaDesenhar(int c,int row,float x,float y,float w) {
  char t[192],v[384]; dashboardRow(c,row,t,sizeof t,v,sizeof v);
  float xl=x+22, xr=x+w-22, cy=y+36, room=w-44;
  if(c==1) {
    AioItem *it=row<snap.addons?&snap.addon[row]:&snap.servico[row-snap.addons];
    int act=row<snap.addons && editState.cachedPresetActive[row]>=0 ? editState.cachedPresetActive[row] : it->ativo;
    monograma(it->nome,xl,cy-21,42);
    float sw=selo(xr,cy-16,i18n(act?"Ativado":"Desligado"),act?aioOk:aioTexto,act,1);
    txtCor(TXT_G22M,it->nome,xl+56,cy-14,room-70-sw,aioTexto,1,0);
  } else if(c==0 || c==5) {
    float vw=txtCor(TXT_G18R,v,xr,cy-11,room*.55f,aioTexto,.68f,1);
    txtCor(TXT_G20M,t,xl,cy-13,room-16-vw,aioTexto,1,0);
  } else if(c==2) {
    float tw=fminf(largura(TXT_AJ_CHIP,v),room*.55f)+28;
    gfx_cor((GfxRect){xr-tw,cy-16,tw,32},.5f,1,1,1,.1f);
    txtCor(TXT_AJ_CHIP,v,xr-tw+14,cy-10,tw-20,aioTexto,1,0);
    txtCor(TXT_G20M,t,xl,cy-13,room-tw-16,aioTexto,.68f,0);
  } else if(c==3 && row<snap.catalogos) {
    disco(!strcmp(snap.catalogo[row].tipo,"series")?"aj_tv":"aj_film",xl,cy-21,42);
    float vw=txtCor(TXT_G18R,v,xr,cy-11,room*.4f,aioTexto,.68f,1);
    txtCor(TXT_G22M,t,xl+56,cy-14,room-70-vw,aioTexto,1,0);
  } else if(c==3) {
    int i=dashboardDetail(3,row-snap.catalogos); char n[16]; const char *rumo=v;
    snprintf(n,sizeof n,"%d",row+1);
    gfx_cor((GfxRect){xl,cy-21,42,42},.5f,1,1,1,.09f);
    txtCor(TXT_G16B,n,xl+(42-largura(TXT_G16B,n))/2,cy-10,42,aioTexto,1,0);
    (void)i;
    float vw=txtCor(TXT_G18R,rumo,xr,cy-11,room*.45f,aioTexto,.68f,1);
    txtCor(TXT_G22M,t,xl+56,cy-14,room-70-vw,aioTexto,1,0);
  } else if(row<3) {
    int k=row==2?3:row, code=snap.http[k], ok=code>=200 && code<300;
    const float *cor=!code?aioTexto:ok?aioOk:aioErr;
    gfx_cor((GfxRect){xl+4,cy-5,10,10},.5f,cor[0],cor[1],cor[2],code?1:.4f);
    float vw;
    if(ok) {
      char ms[24],http[24]; snprintf(ms,sizeof ms,"%d ms",snap.ms[k]); snprintf(http,sizeof http,"HTTP %d",code);
      vw=txtCor(TXT_G20B,ms,xr,cy-12,140,aioTexto,1,1);
      vw+=14+txtCor(TXT_G18R,http,xr-vw-14,cy-11,140,aioTexto,.68f,1);
    } else if(code) {
      char http[24]; snprintf(http,sizeof http,"HTTP %d",code);
      vw=txtCor(TXT_G20B,http,xr,cy-12,160,aioErr,1,1);
    } else vw=txtCor(TXT_G18R,v,xr,cy-11,room*.5f,aioTexto,.68f,1);
    txtCor(TXT_G22M,t,xl+30,cy-14,room-44-vw,aioTexto,1,0);
  } else {
    float vw=txtCor(TXT_G18R,v,xr,cy-11,room*.5f,aioTexto,.68f,1);
    txtCor(TXT_G22M,t,xl,cy-14,room-14-vw,aioTexto,1,0);
  }
}
static void dashboardCartao(int c,GfxRect r,int compacto) {
  float f=focoDe(c,0), y=r.y, alpha=itemInicio(c%3,c/3,&y); r.y=y;
  superficie(r,26,0,0);
  plrui_linha_foco(r,26,f);
  const char *ico[]={"aj_user","aj_puzzle","aj_sliders-horizontal","aj_library","aj_activity","aj_settings-2"};
  const char *titles[]={"Conta e instância","Add-ons e serviços","Filtros e ordenação","Catálogos e formato","Diagnóstico","Avançado"};
  gfx_icone((GfxRect){r.x+24,r.y+29,26,26},ico[c],aioTexto[0],aioTexto[1],aioTexto[2],.72f+.28f*f);
  int total=dashboardTotal(c);
  int travado=(!snap.configurada && (c==1 || c==2 || c==5)) || (!snap.valida && c==3);
  if(compacto) {
    texto(TXT_ILHA_NOME,i18n(titles[c]),r.x+66,r.y+28,r.w-88,243);
    if(c==0) {
      gfx_icone((GfxRect){r.x+24,r.y+76,22,22},"aj_user",.953f,.949f,.937f,.68f);
      txtCor(TXT_ILHA_SUB_L,host[0]?host:i18n("Conectar pelo celular"),r.x+58,r.y+74,r.w-80,aioTexto,.68f,0);
    } else if(c==3 && snap.valida) {
      char catSub[64]; snprintf(catSub,sizeof catSub,"%d %s",snap.catalogos,i18n("Catálogos"));
      gfx_icone((GfxRect){r.x+24,r.y+76,22,22},"aj_library",.953f,.949f,.937f,.68f);
      txtCor(TXT_ILHA_SUB_L,catSub,r.x+58,r.y+74,r.w-80,aioTexto,.68f,0);
    } else {
      gfx_icone((GfxRect){r.x+24,r.y+76,22,22},"aj_lock",.953f,.949f,.937f,.68f);
      txtCor(TXT_ILHA_SUB_L,i18n(snap.valida?"Acesso à configuração necessário":"Instância indisponível"),r.x+58,r.y+74,r.w-80,aioTexto,.68f,0);
    }
  } else {
    char count[16]; if(travado) strcpy(count,"—"); else snprintf(count,sizeof count,"%d",c==0?(identidade.config_id[0]?1:0):total);
    float cw=largura(TXT_AJ_CHIP,count)+26;
    gfx_cor((GfxRect){r.x+r.w-20-cw,r.y+28,cw,30},.5f,1,1,1,.07f);
    txtCor(TXT_AJ_CHIP,count,r.x+r.w-20-cw+13,r.y+33,cw,aioTexto,.72f,0);
    texto(TXT_ILHA_NOME,i18n(titles[c]),r.x+66,r.y+28,r.w-108-cw,243);
    gfx_cor((GfxRect){r.x+24,r.y+76,r.w-48,1},0,1,1,1,.08f);
    int vis=(int)((r.h-88)/72); dashboardVis[c]=vis<1?1:vis;
    if(travado) {
      int semConfig=(c!=3)&&snap.valida;
      gfx_icone((GfxRect){r.x+24,r.y+92,24,24},semConfig?"aj_lock":"aj_server-crash",.953f,.949f,.937f,.68f);
      txtCor(TXT_ILHA_SUB_L,i18n(semConfig?"Acesso à configuração necessário":"Manifesto indisponível. Atualize para tentar novamente."),r.x+60,r.y+91,r.w-84,aioTexto,.68f,0);
    } else if(!total) {
      bloco(i18n(c==3?"Nenhum catálogo publicado pelo manifesto.":c==1?"Nenhum preset declarado nesta configuração.":"Sem regras personalizadas nesta seção."),r.x+24,r.y+92,r.w-48,3);
    } else {
      vis=dashboardVis[c];
      dashboardLinha[c]=(int)anim_clamp(dashboardLinha[c],0,fmaxf(0,total-vis));
      GfxRecorteAnt clip=gfx_recorte_dentro(r.x,r.y+76,r.w,r.h-84);
      float scroll=anim_clamp(dashboardScroll[c],0,fmaxf(0,total-vis));
      for(int row=(int)scroll;row<total && row<=(int)scroll+vis;row++)
        dashboardLinhaDesenhar(c,row,r.x,r.y+80+(row-scroll)*72,r.w);
      gfx_recorte_voltar(clip);
      if(total>vis) {
        float th=r.h-104, h=fmaxf(24,th*vis/total), sy=r.y+86+(th-h)*scroll/(total-vis);
        gfx_cor((GfxRect){r.x+r.w-11,r.y+86,4,th},.5f,1,1,1,.07f*f);
        gfx_cor((GfxRect){r.x+r.w-11,sy,4,h},.5f,aioTexto[0],aioTexto[1],aioTexto[2],.72f*f);
      }
    }
  }
  if(!lateral) ponteiro_alvo(r.x,r.y,r.w,r.h,pointer,click,c,0);
  gfx_opacidade_grupo=alpha;
}
static void dashboard(void) {
  float L=72+88+28+232*anim_clamp(sidebarOpen,0,1), W=1848-L;
  int completo=dashboardCompleto();
  int ids[3],n=cabecalhoIds(ids); float bx=1848, scale=gfx_escala_txt();
  for(int i=n-1;i>=0;i--) {
    bx-=botao_largura(botaoNome(ids[i]),botaoIcone(ids[i]),0)*scale;
    botaoIc(ids[i],botaoNome(ids[i]),botaoIcone(ids[i]),bx,160,0); bx-=16;
  }
  // Keep the official product mark visible even while the navigation rail is collapsed.
  GLuint logo=tex_obter(arteLogo);
  if(logo) gfx_rect((GfxRect){L,148,64,64},logo,GFX_MARCA,0,0,0,0,1,1,1,1);
  float hx=logo?L+82:L;
  texto(TXT_ILHA_TITULO,snap.nome[0]?snap.nome:"AIOStreams",hx,146,bx-hx-24,243);
  char updated[32]="", status[320];
  if(ultimaAtualizacao) { struct tm t; localtime_r(&ultimaAtualizacao,&t); strftime(updated,sizeof updated,"%H:%M:%S",&t); }
  const float *cor=!snap.valida?aioErr:snap.configurada?aioOk:aioWarn;
  const char *estado=snap.valida && snap.configurada && snap.configEmbedded?configStatus():
    i18n(!snap.valida?"Indisponível":snap.configurada?"Conectado":"Só streams");
  float pw=selo(hx,202,estado,cor,1,0);
  if(snap.valida) snprintf(status,sizeof status,"%s%s%s · %s %s%s%s",snap.versaoInstancia[0]?snap.versaoInstancia:snap.versao[0]?snap.versao:i18n("Não informado"),
    snap.canal[0]?" · ":"",snap.canal,i18n("Atualizado"),updated[0]?updated:i18n("Ainda não"),snap.detalhesOmitidos?" · ":"",snap.detalhesOmitidos?i18n("Configuração no celular"):"");
  else snprintf(status,sizeof status,"HTTP %d · %s %s",snap.http[0],i18n("Atualizado"),updated[0]?updated:i18n("Ainda não"));
  txtCor(TXT_ILHA_SUB_L,status,hx+pw+14,205,1848-hx-pw-14,aioTexto,.68f,0);
  if(completo) {
    const char *labels[]={"Add-ons","Serviços","Regras e preferências","Catálogos"};
    const char *tileIc[]={"aj_puzzle","aj_shield-check","aj_sliders-horizontal","aj_library"};
    int on[2]={0,0}, filmes=0;
    for(int i=0;i<snap.addons;i++) on[0]+=snap.addon[i].ativo;
    for(int i=0;i<snap.servicos;i++) on[1]+=snap.servico[i].ativo;
    for(int i=0;i<snap.catalogos;i++) filmes+=!strcmp(snap.catalogo[i].tipo,"movie");
    int numbers[]={snap.addons,snap.servicos,snap.detalhes,snap.catalogos};
    // One quiet summary island; the six actionable sections carry the hierarchy.
    superficie((GfxRect){L,248,W,132},24,.02f,0);
    float tw=W/4;
    for(int i=0;i<4;i++) {
      float x=L+i*tw, y=248, alpha=itemInicio(i,0,&y);
      if(i) gfx_cor((GfxRect){x,y+24,1,84},0,1,1,1,.08f);
      gfx_icone((GfxRect){x+tw-54,y+22,30,30},tileIc[i],.953f,.949f,.937f,.42f);
      char num[16], sub[96]; snprintf(num,sizeof num,"%d",numbers[i]);
      if(i<2) snprintf(sub,sizeof sub,i18n("%d de %d ativos"),on[i],numbers[i]);
      else if(i==2) snprintf(sub,sizeof sub,i18n("%d filtros · %d ordenação"),dashboardTotal(2),dashboardTotal(3));
      else snprintf(sub,sizeof sub,i18n("%d filmes · %d séries"),filmes,snap.catalogos-filmes);
      texto(TXT_AJ_NUM58,num,x+24,y+12,tw-90,243);
      txtCor(TXT_G20B,i18n(labels[i]),x+24,y+76,tw-48,aioTexto,1,0);
      txtCor(TXT_ILHA_GENERO,sub,x+24,y+101,tw-48,aioTexto,.68f,0);
      gfx_opacidade_grupo=alpha;
    }
    float cw=(W-40)/3;
    for(int c=0;c<6;c++) dashboardCartao(c,(GfxRect){L+c%3*(cw+20),400+c/3*326,cw,306},0);
  } else {
    float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
    float bc[3]={snap.valida?ar:aioErr[0],snap.valida?ag:aioErr[1],snap.valida?ab:aioErr[2]};
    superficie((GfxRect){L,248,W,132},26,.075f,0);
    gfx_cor((GfxRect){L+30,278,72,72},22/72.f,bc[0],bc[1],bc[2],.2f);
    gfx_icone((GfxRect){L+47,295,38,38},snap.valida?"aj_smartphone":"aj_server-crash",bc[0]*.6f+.4f,bc[1]*.6f+.4f,bc[2]*.6f+.4f,1);
    int cta=dashboardCta();
    float cw=botao_largura(botaoNome(cta),botaoIcone(cta),1)*scale, tx=L+W-30-cw;
    botaoPrimario(cta,L+W-30,286);
    if(snap.valida) {
      char num[16]; snprintf(num,sizeof num,"%d",snap.catalogos);
      txtCor(TXT_LOG_N44,num,tx-30,270,200,aioTexto,1,1);
      float lw=largura(TXT_ILHA_GENERO,i18n("Catálogos"));
      txtCor(TXT_ILHA_GENERO,i18n("Catálogos"),tx-30-lw,324,lw+4,aioTexto,.68f,0);
      tx-=40+fmaxf(lw,60);
    }
    char sub[256];
    if(snap.valida) snprintf(sub,sizeof sub,"%s",i18n("Add-ons, serviços e regras aparecem depois de entrar pelo celular. Os streams já funcionam."));
    else {
      int cool=rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks());
      if(cool>0) snprintf(sub,sizeof sub,i18n("Aguarde antes de tentar de novo (%d s)."),cool);
      else snprintf(sub,sizeof sub,i18n("O servidor devolveu HTTP %d. Em HTTP 429, aguarde antes de tentar de novo."),snap.http[0]);
    }
    txtCor(TXT_G30B,i18n(snap.valida?"Veja sua configuração completa":"A instância não respondeu"),L+128,278,tx-L-150,aioTexto,1,0);
    txtCor(TXT_ILHA_TEXTO,sub,L+128,322,tx-L-150,aioTexto,.68f,0);
    float tw=(W-60)/4, gw=(W-20)/2;
    for(int c=0;c<4;c++) dashboardCartao(c,(GfxRect){L+c*(tw+20),400,tw,110},1);
    if(snap.valida) {
      for(int c=4;c<6;c++) dashboardCartao(c,(GfxRect){L+(c-4)*(gw+20),530,gw,502},0);
    } else {
      dashboardCartao(4,(GfxRect){L,530,W,384},0);
      dashboardCartao(5,(GfxRect){L,934,W,98},1);
    }
  }
}
// The rail is its own island: lighter than the cards and tinted toward the
// accent, so it never reads as page. Focus opens it and pushes the page.
static void sidebar(void) {
  float open=anim_clamp(sidebarOpen,0,1), w=88+232*open, h=884, raio=44-12*open;
  GfxRect r={72,148,w,h};
  float ar,ag,ab, ink=ajustes_acento_tinta(&ar,&ag,&ab);
  plrui_material(r,raio,1,1);
  gfx_cor(r,raio/h,1,1,1,.06f); gfx_cor(r,raio/h,ar,ag,ab,.09f);
  GfxRecorteAnt clip=gfx_recorte_dentro(72,148,w,h);
  float base=gfx_opacidade_grupo, rot=open*open;
  gfx_cor((GfxRect){86,164,60,60},.5f,1,1,1,.08f);
  GLuint logo=tex_obter(arteLogo); if(logo) gfx_rect((GfxRect){100,178,32,32},logo,GFX_MARCA,0,0,0,0,1,1,1,1);
  gfx_opacidade_grupo=base*rot;
  texto(TXT_ILHA_NOME,"AIOStreams",164,170,200,243);
  texto(TXT_ILHA_NUM,i18n("Seu addon conectado"),164,204,200,174);
  gfx_opacidade_grupo=base;
  const char *nav[]={i18n("Visão geral"),i18n("Conta e instância"),i18n("Add-ons e serviços"),i18n("Filtros e ordenação"),i18n("Catálogos e formato"),i18n("Diagnóstico"),i18n("Avançado")};
  for(int i=0;i<7;i++) {
    GfxRect it={84,248+i*76,w-24,64};
    int ativa=pagina==PAINEL+i; float f=focoDe(i,1);
    if(ativa) gfx_cor(it,.5f,ar,ag,ab,.24f*(1-f));
    if(f>.002f) gfx_cor(it,.5f,ar,ag,ab,f);
    float c[3]; for(int k=0;k<3;k++) { float b=ativa?(k==0?ar:k==1?ag:ab)*.6f+.4f:.953f; c[k]=b*(1-f)+ink*f; }
    gfx_icone((GfxRect){it.x+19,it.y+19,26,26},icons[i],c[0],c[1],c[2],ativa||f>.5f?1:.72f);
    gfx_opacidade_grupo=base*rot;
    txtCor(TXT_ILHA_ITEM,nav[i],it.x+64,it.y+20,it.w-80,c,1,0);
    gfx_opacidade_grupo=base;
    ponteiro_alvo(it.x,it.y,it.w,it.h,pointer,click,i,1);
  }
  float by=148+h-66;
  gfx_cor((GfxRect){94,by,44,44},.5f,1,1,1,.1f);
  gfx_icone((GfxRect){105,by+11,22,22},open>.5f?"pl_chevron-left":"aj_chevron-right",.953f,.949f,.937f,1);
  const float *cor=!snap.valida?aioErr:snap.configurada?aioOk:aioWarn;
  gfx_opacidade_grupo=base*rot;
  gfx_cor((GfxRect){156,by+17,10,10},.5f,cor[0],cor[1],cor[2],1);
  txtCor(TXT_ILHA_SUB_L,i18n(!snap.valida?"Indisponível":snap.configurada?"Conectado":"Só streams"),176,by+10,w-120,aioTexto,.72f,0);
  gfx_opacidade_grupo=base;
  gfx_recorte_voltar(clip);
}
// Section pages: a list island and a facts island that reflow with the rail.
// Virtualized dynamic buffer so arbitrary-length catalogs/rules/presets never truncate at 560 items.
enum { SV_NADA, SV_TEXTO, SV_SELO, SV_BARRA, SV_SETA };
typedef struct SecLinha {
  int id,tipo,on,ponto,arg; float y,frac;
  const char *grupo,*ic,*mono;
  char nome[160],sub[224],val[64];
  void (*preenche)(struct SecLinha *);
} SecLinha;
static SecLinha *secItem;
static int secN, secCap;
static float secL,secLW,secFX,secFY,secFW;
static void secLiberar(void) {
  free(secItem); secItem = NULL; secN = secCap = 0;
}
static SecLinha *secAdd(int id,const char *grupo,const char *ic,const char *mono,const char *nome,const char *sub) {
  static SecLinha sobra;
  if (secN >= secCap) {
    int next = secCap ? secCap * 2 : 64;
    SecLinha *nb = realloc(secItem, (size_t)next * sizeof *nb);
    if (!nb) return &sobra;
    secItem = nb; secCap = next;
  }
  SecLinha *s=&secItem[secN++];
  s->id=id; s->tipo=SV_NADA; s->on=s->ponto=s->arg=0; s->frac=0; s->preenche=NULL;
  s->grupo=grupo; s->ic=ic; s->mono=mono; s->val[0]=0;
  snprintf(s->nome,sizeof s->nome,"%s",nome); snprintf(s->sub,sizeof s->sub,"%s",sub?sub:"");
  return s;
}
static void secMoldura(void) {
  secL=72+88+28+232*anim_clamp(sidebarOpen,0,1); secLW=1848-secL-460; secFX=1408; secFY=276; secFW=440; secN=0;
  plrui_material((GfxRect){secL,248,secLW,784},28,0,1);
  superficie((GfxRect){secFX,248,secFW,784},28,.035f,0);
}
static float secTexto(const char *s,float y,int linhas) {
  float a=gfx_opacidade_grupo; gfx_opacidade_grupo=a*.72f;
  float h=blocoEstilo(TXT_ILHA_SUB,s,secFX+28,y,384,28,linhas);
  gfx_opacidade_grupo=a; return h;
}
static void secTopo(const char *kicker,const char *grande,const float *cor,int numero,const char *txt) {
  float s=gfx_escala_txt();
  plrui_kicker(kicker,secFX+28,secFY,243,242,239,.55f);
  secFY+=28;
  if(grande) { txtCor(numero?TXT_AJ_NUM58:TXT_ILHA_TITULO,grande,secFX+28,secFY,384,cor?cor:aioTexto,1,0); secFY+=(numero?70:58)*s; }
  if(txt && *txt) secFY+=12+secTexto(txt,secFY+12,4);
  secFY+=26;
}
static void secFato(const char *a,const char *b,const float *cor) {
  float s=gfx_escala_txt();
  gfx_cor((GfxRect){secFX+28,secFY,384,1},0,1,1,1,.08f);
  float bw=txtCor(TXT_G20B,b,secFX+412,secFY+15,250,cor?cor:aioTexto,1,1);
  txtCor(TXT_G20M,a,secFX+28,secFY+15,384-bw-16,aioTexto,.68f,0);
  secFY+=26*s+30;
}
// Facts island footer: phone setup and refresh, stacked full width.
static void secBotoesFatos(int config,int atualizar) {
  float s=gfx_escala_txt(), ch=T21_CTRL_H*s, y=1032-28-ch;
  botaoIc(atualizar,i18n("Atualizar"),"aj_rotate-cw",secFX+28,y,384);
  // Large text scales: the short label keeps the pill inside the island.
  const char *nome=i18n("Configuração no celular");
  if(botao_largura(nome,"aj_smartphone",0)*s>384) nome=i18n("No celular");
  botaoIc(config,nome,"aj_smartphone",secFX+28,y-12-ch,384);
}
// List island footer; wraps to a second line before it leaves the island.
static float secBotoes(const int *ids,const char *const *nomes,int n) {
  float s=gfx_escala_txt(), ch=T21_CTRL_H*s, x0=secL+24, xmax=secL+secLW-24, x=x0;
  int linhas=1;
  for(int i=0;i<n;i++) { float bw=botao_largura(nomes[i],NULL,0)*s; if(x>x0 && x+bw>xmax) { linhas++; x=x0; } x+=bw+14; }
  float y=1032-24-linhas*ch-(linhas-1)*12, topo=y; x=x0;
  for(int i=0;i<n;i++) {
    float bw=botao_largura(nomes[i],NULL,0)*s;
    if(x>x0 && x+bw>xmax) { x=x0; y+=ch+12; }
    botaoIc(ids[i],nomes[i],NULL,x,y,0); x+=bw+14;
  }
  return topo-16;
}
static void secLista(float fim) {
  float top=266, x=secL+16, w=secLW-32, y=0, viewH=fim-top;
  const char *grupo=NULL;
  for(int k=0;k<secN;k++) {
    SecLinha *e=&secItem[k];
    if(e->grupo && (!grupo || strcmp(grupo,e->grupo))) y+=(k?20:0)+36;
    grupo=e->grupo; e->y=y; y+=100;
  }
  float total=y-8, ys=0; int prev=-1;
  // Follow the focus spring between rows so scrolling glides like the other lists.
  for(int k=0;k<secN;k++) if(secItem[k].id>=0 && secItem[k].id<=scrollFoco) prev=k;
  if(prev>=0) {
    int next=-1; for(int k=prev+1;k<secN && next<0;k++) if(secItem[k].id>secItem[prev].id) next=k;
    float t=scrollFoco-secItem[prev].id;
    ys=next<0?secItem[prev].y+t*100:secItem[prev].y+(secItem[next].y-secItem[prev].y)*anim_clamp(t/(secItem[next].id-secItem[prev].id),0,1);
  }
  float off=anim_clamp(ys-fminf(218,fmaxf(0,viewH-100)),0,fmaxf(0,total-viewH));
  GfxRecorteAnt clip=gfx_recorte_dentro(secL,248,secLW,fim-248);
  grupo=NULL;
  for(int k=0;k<secN;k++) {
    SecLinha *e=&secItem[k];
    float yy=top+e->y-off;
    int cabeca=e->grupo && (!grupo || strcmp(grupo,e->grupo)); grupo=e->grupo;
    if(yy+92<248 || yy-36>fim) continue;
    // Rows cut by the island edge fade by how much of them is still visible.
    float alpha=gfx_opacidade_grupo, edge=anim_clamp(fminf(yy+92-248,fim-yy)/92,0,1); edge*=edge;
    float entry=entradaDe(0,k<8?k:8);
    gfx_opacidade_grupo=alpha*edge*entry; yy+=(1-entry)*NV_ENTRA_DY;
    if(cabeca) plrui_kicker(e->grupo,x+22,yy-30,243,242,239,.55f);
    if(e->preenche) e->preenche(e);
    if(e->id>=0) plrui_linha_foco((GfxRect){x,yy,w,92},22,focoDe(e->id,0));
    if(e->ponto) {
      const float *c=e->ponto==1?aioOk:e->ponto==2?aioErr:e->ponto==4?aioWarn:aioTexto;
      gfx_cor((GfxRect){x+22,yy+20,52,52},.5f,1,1,1,.09f);
      gfx_cor((GfxRect){x+41,yy+39,14,14},.5f,c[0],c[1],c[2],e->ponto==3?.4f:1);
    } else if(e->mono) monograma(e->mono,x+22,yy+20,52);
    else if(e->ic) disco(e->ic,x+22,yy+20,52);
    float dir=x+w-24;
    if(e->tipo==SV_TEXTO && e->val[0]) dir-=txtCor(TXT_G20B,e->val,dir,yy+31,300,aioTexto,1,1)+20;
    else if(e->tipo==SV_SELO) dir-=selo(dir,yy+30,e->val,e->on?aioOk:aioTexto,e->on,1)+20;
    else if(e->tipo==SV_SETA) { gfx_icone((GfxRect){dir-22,yy+35,22,22},"aj_chevron-right",.953f,.949f,.937f,.6f); dir-=46; }
    else if(e->tipo==SV_BARRA) {
      if(e->val[0]) txtCor(TXT_G20B,e->val,dir,yy+31,110,aioTexto,1,1);
      float bw=fminf(240,w*.24f), bx=dir-130-bw;
      gfx_cor((GfxRect){bx,yy+41,bw,10},.5f,1,1,1,.08f);
      const float *c=e->on?aioOk:aioErr;
      if(e->frac>0) gfx_cor((GfxRect){bx,yy+41,fmaxf(10,bw*e->frac),10},.5f,c[0],c[1],c[2],1);
      dir=bx-24;
    }
    txtCor(TXT_ILHA_NOME,e->nome,x+94,yy+16,dir-x-94,aioTexto,1,0);
    txtCor(TXT_ILHA_SUB,e->sub,x+94,yy+50,dir-x-94,aioTexto,.68f,0);
    if(e->id>=0 && yy>=247 && yy+92<=fim+1) ponteiro_alvo(x,yy,w,92,pointer,click,e->id,0);
    gfx_opacidade_grupo=alpha;
  }
  gfx_recorte_voltar(clip);
}
static void catalogoPreenche(SecLinha *e) {
  int i=e->arg, f=fileira(i);
  e->on=f>=0 && !fil_linha_oculta(f); e->tipo=SV_SELO;
  snprintf(e->val,sizeof e->val,"%s",i18n(e->on?"Na Home":"Oculto"));
  snprintf(e->sub,sizeof e->sub,"%s · %s",origemCatalogo(i),!strcmp(snap.catalogo[i].tipo,"movie")?i18n("Filmes"):!strcmp(snap.catalogo[i].tipo,"series")?i18n("Séries"):snap.catalogo[i].tipo);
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
  if(pagina==CONTA) {
    int inst[64], ni = aioui_instancias(inst, 64);
    int multi = ni > 1 ? (ni > 64 ? 64 : ni) : 0;
    for (int k = 0; k < multi; k++) {
      char rotulo[128] = "";
      aioui_instancia_rotulo(inst[k], rotulo, sizeof rotulo);
      SecLinha *e = secAdd(k, i18n("Instâncias instaladas"), "aj_server", NULL,
                           rotulo[0] ? rotulo : "AIOStreams",
                           inst[k] == indice ? i18n("Selecionada") : i18n("Abrir painel"));
      e->tipo = SV_SELO; e->on = (inst[k] == indice);
      snprintf(e->val, sizeof e->val, "%s", i18n(e->on ? "Ativado" : "Desligado"));
    }
    int baseId = multi;
    SecLinha *e0 = secAdd(baseId+0, i18n("Conta e instância"), "aj_smartphone", NULL,
                          i18n("Entrar ou criar conta"), identidade.origin[0]?identidade.origin:host);
    e0->tipo = SV_SETA;
    SecLinha *e1 = secAdd(baseId+1, i18n("Conta e instância"), "aj_plus", NULL,
                          i18n("Criar nova configuração"),
                          aio_transporte_permite_edicao() ? i18n("Senha para a nova configuração")
                                                          : i18n("Somente leitura no navegador da TV"));
    e1->tipo = SV_SETA;
    SecLinha *e2 = secAdd(baseId+2, i18n("Conta e instância"), "aj_log-out", NULL,
                          i18n("Sair deste aparelho"),
                          authMode != AIO_AUTH_NONE ? i18n("Credenciais em RAM") : i18n("Somente leitura"));
    e2->tipo = SV_SETA;
    char pendTxt[64]; snprintf(pendTxt, sizeof pendTxt, "%d", editState.cachedPendingCount);
    SecLinha *e3 = secAdd(baseId+3, i18n("Alterações propostas (segredos ocultos)"), "aj_check", NULL,
                          i18n("Revisar e aplicar"), i18n("Rascunho"));
    e3->tipo = SV_TEXTO; snprintf(e3->val, sizeof e3->val, "%s", pendTxt);
    int undoLeftMin = 0;
    if (editUndoAvailable(agora)) undoLeftMin = (int)((editState.undoExpiresMs - agora) / 60000u) + 1;
    char undoSub[96];
    if (undoLeftMin > 0) snprintf(undoSub, sizeof undoSub, "%d min", undoLeftMin);
    else snprintf(undoSub, sizeof undoSub, "%s", i18n("Indisponível"));
    SecLinha *e4 = secAdd(baseId+4, i18n("Alterações propostas (segredos ocultos)"), "aj_rotate-cw", NULL,
                          i18n("Desfazer última gravação"), undoSub);
    e4->tipo = SV_SETA;
    SecLinha *e5 = secAdd(baseId+5, i18n("Alterações propostas (segredos ocultos)"), "aj_trash-2", NULL,
                          i18n("Descartar rascunho"), i18n("Rascunho"));
    e5->tipo = SV_SETA;
    SecLinha *e6 = secAdd(baseId+6, i18n("Identidade"), "aj_link", NULL,
                          i18n("URL da instância"), identidade.has_subpath ? apiBase : host);
    e6->tipo = SV_SETA;
    char stSub[128];
    if (editState.statusCat && editState.statusCat->loaded)
      snprintf(stSub, sizeof stSub, "%s · %d %s · %d %s",
               editState.statusCat->version[0] ? editState.statusCat->version : "OK",
               editState.statusCat->nPresets, i18n("Add-ons"),
               editState.statusCat->nServices, i18n("Serviços"));
    else snprintf(stSub, sizeof stSub, "%s", i18n("Manifesto · Status da instância"));
    SecLinha *e7 = secAdd(baseId+7, i18n("Identidade"), "aj_server", NULL,
                          i18n("Status e capacidades"), stSub);
    e7->tipo = SV_SETA;
    SecLinha *e8 = secAdd(baseId+8, i18n("Identidade"), "aj_lock", NULL,
                          i18n("Resumo mascarado e parentConfig"),
                          editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)")
                                                    : i18n("Credenciais ocultas"));
    e8->tipo = SV_SETA;
    secLista(1008);
    const char *st = !snap.valida ? i18n("Indisponível") : snap.configurada ? i18n("Conectado") : i18n("Só streams");
    const float *cor = !snap.valida ? aioErr : snap.configurada ? aioOk : aioWarn;
    secTopo(i18n("Conta e instância"), st, cor, 0,
            !aio_transporte_permite_edicao()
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
  } else if(pagina==CATALOGOS) {
    int filmes=0;
    for(int i=0;i<snap.catalogos;i++) {
      int serie=!strcmp(snap.catalogo[i].tipo,"series"); filmes+=!strcmp(snap.catalogo[i].tipo,"movie");
      SecLinha *e=secAdd(i,NULL,serie?"aj_tv":"aj_film",NULL,snap.catalogo[i].nome,NULL);
      e->arg=i; e->preenche=catalogoPreenche;
    }
    int cleanOn = editState.cachedCleanResults >= 0 ? editState.cachedCleanResults : 0;
    SecLinha *ec = secAdd(snap.catalogos, i18n("Formatador"), "aj_layers", NULL,
                          i18n("Formato compacto de resultados"), i18n("Rascunho"));
    ec->tipo = SV_SELO; ec->on = cleanOn;
    snprintf(ec->val, sizeof ec->val, "%s", i18n(cleanOn ? "Ativado" : "Desligado"));
    int ids[]={snap.catalogos+1,snap.catalogos+2,snap.catalogos+3,snap.catalogos+4};
    const char *nomes[]={i18n("Catálogos remotos"),i18n("Modificações e mesclados"),i18n("Formatador e prévia"),i18n(editState.cachedPendingCount>0?"Revisar e aplicar":"Gerenciar no celular")};
    secLista(secBotoes(ids,nomes,4));
    snprintf(tmp,sizeof tmp,"%d",snap.catalogos);
    char inv[128]; snprintf(inv,sizeof inv,i18n("%d publicados · %d indisponíveis"),snap.catalogTotal,snap.catalogOmitted);
    secTopo(i18n("Catálogos"),tmp,NULL,1,inv);
    char n[16]; snprintf(n,sizeof n,"%d",filmes); secFato(i18n("Filmes"),n,NULL);
    snprintf(n,sizeof n,"%d",snap.catalogos-filmes); secFato(i18n("Séries"),n,NULL);
    secFY+=10; secTexto(i18n("CH+ / CH-: mover na Home"),secFY,2);
    secBotoesFatos(nLinhas()-2,nLinhas()-1);
  } else if(pagina==FONTES) {
    int row=0, emCache=0, semCache=0, httpDireto=0;
    const char *serv=serviceAtivo();
    for(int i=0;i<snap.resultados;i++) {
      emCache+=snap.resultado[i].cache==1; semCache+=snap.resultado[i].cache==0;
      httpDireto+=!strcmp(snap.resultado[i].tipo,"HTTP") && snap.resultado[i].cache<0;
    }
    for(int i=0;i<snap.addons+snap.servicos;i++) {
      int addon=i<snap.addons;
      AioItem *item=addon?&snap.addon[i]:&snap.servico[i-snap.addons];
      if(addon && item->legenda) continue;
      int act = (addon && i < AIO_MAX && editState.cachedPresetActive[i] >= 0) ? editState.cachedPresetActive[i] : item->ativo;
      int total=0,cached=0,uncached=0;
      for(int k=0;k<snap.resultados;k++) if(!strcmp(snap.resultado[k].provedor,item->nome)) {
        total++; cached+=snap.resultado[k].cache==1; uncached+=snap.resultado[k].cache==0;
      }
      if(total&&serv&&cached) snprintf(tmp,sizeof tmp,uncached?i18n("%s · %d em cache / %d sem cache"):i18n("%s · %d em cache"),serv,cached,uncached);
      else if(total) snprintf(tmp,sizeof tmp,"%s",i18n("HTTP direto · Cache não se aplica"));
      else snprintf(tmp,sizeof tmp,"%s",addon?i18n(act?"Ativado":"Desativado"):i18n("Cota e assinatura não informadas"));
      SecLinha *e=secAdd(row++,i18n(addon?"Add-ons":"Serviços"),NULL,item->nome,item->nome,tmp);
      if(addon) { e->tipo=SV_SELO; e->on=act; snprintf(e->val,sizeof e->val,"%s",i18n(act?"Ativado":"Desligado")); }
      else { e->tipo=SV_SELO; e->on=act; snprintf(e->val,sizeof e->val,"%s",i18n(act?"Ativado":"Desligado")); }
    }
    int p2p=ajustes_p2p_ligado();
    SecLinha *e=secAdd(row,i18n("Serviços"),"aj_layers",NULL,i18n("P2P / torrents"),i18n(p2p?"Política local Nuvio: ligado":"Política local Nuvio: desligado"));
    e->tipo=SV_SELO; e->on=p2p; snprintf(e->val,sizeof e->val,"%s",i18n(p2p?"Ligado":"Desligado"));
    e=secAdd(row+1,i18n("Serviços"),"aj_info",NULL,i18n("Usenet"),
             (editState.cachedUsenetDiag.status!=AIO_USENET_NONE && editState.cachedUsenetDiag.summary[0])
               ? editState.cachedUsenetDiag.summary : i18n("Compatível · Não configurado"));
    e->tipo=SV_SETA;
    if (editState.cachedUsenetDiag.status == AIO_USENET_BRIDGE_OK) {
      e->ponto = 1;
      snprintf(e->val, sizeof e->val, "OK");
    } else if (editState.cachedUsenetDiag.status == AIO_USENET_UNCERTAIN) {
      e->ponto = 4;
      snprintf(e->val, sizeof e->val, "%s", i18n("Aviso"));
    } else if (editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE) {
      e->ponto = 2;
      snprintf(e->val, sizeof e->val, "%s", i18n("Falha"));
    }
    char svcSub[96], postSub[96], preSub[96], mpSub[96];
    snprintf(svcSub, sizeof svcSub, "%d %s · %s", editArrCount("services"), i18n("Serviços"), i18n("Credenciais ocultas"));
    SecLinha *eSvc = secAdd(row+2, i18n("Editor nativo"), "aj_database", NULL, i18n("Serviços e credenciais"), svcSub);
    eSvc->tipo = SV_SETA;
    editReadStr("posterService", postSub, sizeof postSub, "none");
    SecLinha *ePost = secAdd(row+3, i18n("Editor nativo"), "aj_film", NULL, i18n("Pôsteres (RPDB / Top Poster)"), postSub);
    ePost->tipo = SV_SETA;
    snprintf(preSub, sizeof preSub, "%d %s", editArrCount("presets"), i18n("Add-ons"));
    SecLinha *ePre = secAdd(row+4, i18n("Editor nativo"), "aj_puzzle", NULL, i18n("Configurar add-ons"), preSub);
    ePre->tipo = SV_SETA;
    int mpN = editState.statusCat ? editState.statusCat->nPresets : 0;
    snprintf(mpSub, sizeof mpSub, "%d %s", mpN, i18n("Disponíveis"));
    SecLinha *eMp = secAdd(row+5, i18n("Editor nativo"), "aj_plus", NULL, i18n("Adicionar do Marketplace"), mpSub);
    eMp->tipo = SV_SETA;
    SecLinha *eCust = secAdd(row+6, i18n("Editor nativo"), "aj_link", NULL, i18n("Add-on personalizado (URL)"), i18n("Cole pelo celular. O link pessoal permanece oculto."));
    eCust->tipo = SV_SETA;
    int ids[]={row+7,row+8}; const char *nomes[]={i18n("Inspecionar título"),i18n(editState.cachedPendingCount>0?"Revisar e aplicar":"Serviços no celular")};
    float fim=secBotoes(ids,nomes,2);
    secLista(fim);
    if(!snap.addons) bloco(i18n("Conecte a configuração para ver addons e serviços. O manifesto não revela suas chaves."),secL+40,fim-130,secLW-80,3);
    if (entrada == 30) {
      celb_desenhar_em(CELB_TECLADO, (GfxRect){secFX + NV_SP_FLOW00_INSET, secFY,
                       secFW - 2 * NV_SP_FLOW00_INSET, INFINITY}, 1);
    } else {
      secTopo(serv?serv:i18n("Serviços"),i18n(serv?"Conectado":"Não configurado"),serv?aioOk:NULL,0,i18n("Debrid por torrent usa HTTPS. A regra local não altera restrições da instância."));
      char n[16];
      snprintf(n,sizeof n,"%d",emCache); secFato(i18n("Em cache"),n,NULL);
      snprintf(n,sizeof n,"%d",semCache); secFato(i18n("Sem cache"),n,NULL);
      snprintf(n,sizeof n,"%d",httpDireto); secFato(i18n("HTTP direto"),n,NULL);
      secBotoesFatos(nLinhas()-2,nLinhas()-1);
    }
  } else if(pagina==LINKS) {
    int row=0;
    for(int i=0;i<snap.resultados;i++) if(strcmp(snap.resultado[i].tipo,"HTTP") && strcmp(snap.resultado[i].tipo,"P2P") && strcmp(snap.resultado[i].tipo,"Desconhecido")) {
      SecLinha *e=secAdd(row++,NULL,"aj_smartphone",NULL,snap.resultado[i].nome[0]?snap.resultado[i].nome:i18n(snap.resultado[i].tipo),i18n("Abrir no celular"));
      e->tipo=SV_SETA;
    }
    SecLinha *e=secAdd(snap.links+1,NULL,"aj_link",NULL,i18n("Link de instalação"),i18n("Links pessoais permanecem ocultos. Exporte ou importe arquivos JSON pelo celular."));
    e->tipo=SV_TEXTO; snprintf(e->val,sizeof e->val,"%s",i18n("Reconectar"));
    int ids[]={snap.links,snap.links+2}; const char *nomes[]={i18n("Inspecionar título"),i18n("Fontes e serviços")};
    secLista(secBotoes(ids,nomes,2));
    secTopo(i18n("No celular"),NULL,NULL,0,i18n("Links externos, YouTube e NZB não são vídeos HTTP reproduzíveis. Abra e gerencie pelo celular."));
    if(linkSelecionado>=0) {
      qrDesenhar(celular_url(),secFX+28,secFY,176);
      texto(TXT_ILHA_HORA,i18n("Credenciais ocultas"),secFX+28,secFY+190,384,142);
    }
    secBotoesFatos(nLinhas()-2,nLinhas()-1);
  } else if(pagina==LEGENDAS) {
    int row=0;
    for(int i=0;i<snap.addons;i++) if(snap.addon[i].legenda) {
      SecLinha *e=secAdd(++row,i18n("Addons"),NULL,snap.addon[i].nome,snap.addon[i].nome,i18n("Legendas"));
      e->tipo=SV_SELO; e->on=snap.addon[i].ativo; snprintf(e->val,sizeof e->val,"%s",i18n(e->on?"Ativado":"Desligado"));
    }
    for(int i=0;i<snap.legendas;i++) {
      snprintf(tmp,sizeof tmp,"%s · %s: %s · SDH: %s",snap.legenda[i].idioma,i18n("Forçada"),snap.legenda[i].forcada<0?i18n("Não informado"):snap.legenda[i].forcada?i18n("Sim"):i18n("Não"),snap.legenda[i].sdh<0?i18n("Não informado"):snap.legenda[i].sdh?i18n("Sim"):i18n("Não"));
      secAdd(nLegendas()+i+1,i18n("Legendas"),"aj_languages",NULL,i18n(ling_nome(snap.legenda[i].idioma)),tmp);
    }
    int ids[]={0,nConteudo()-1}; const char *nomes[]={i18n("Inspecionar título"),i18n("Gerenciar no celular")};
    secLista(secBotoes(ids,nomes,2));
    secTopo(i18n("Legendas"),NULL,NULL,0,i18n("Addons de legenda e faixas embutidas são diferentes. Resultados variam por título, arquivo e hash do vídeo."));
    secFato(i18n("Principal"),ling_legenda()[0]?i18n(ling_nome(ling_legenda())):i18n("Não informado"),NULL);
    secFato(i18n("Secundária"),ling_legenda2()[0]?i18n(ling_nome(ling_legenda2())):i18n("Não informado"),NULL);
    secBotoesFatos(nLinhas()-2,nLinhas()-1);
  } else if(pagina==FILTROS && regraSelecionada>=0) {
    int row=0;
    for(int i=0;i<snap.detalhes;i++) if(regraPertence(&snap.detalhe[i])) {
      const AioRegra *r=&snap.detalhe[i];
      secAdd(row++,i18n(gruposNome[regraSelecionada]),NULL,NULL,regraNome(r),!strcmp(r->valor,"hidden")?i18n("Oculto"):valorRegra(r->valor));
    }
    int ids[]={row, row + 1}; const char *nomes[]={i18n("Editar nativamente"), i18n(editState.cachedPendingCount>0?"Revisar e aplicar":"Editar no celular")};
    float fim=secBotoes(ids,nomes,2);
    secLista(fim);
    if(!row) bloco(i18n("Não informado"),secL+40,300,secLW-80,2);
    snprintf(tmp,sizeof tmp,"%d",row);
    secTopo(i18n(gruposNome[regraSelecionada]),tmp,NULL,1,i18n("Toque em Editar nativamente para configurar neste aparelho."));
    if(fontefalha_filtro_ativo()) secFato(i18n("Filtro local Nuvio"),i18n("Ativo (sobrepõe)"),aioWarn);
    if(snap.detalhesOmitidos) { snprintf(tmp,sizeof tmp,i18n("Ocultos · %d"),snap.detalhesOmitidos); secTexto(tmp,secFY,1); }
    secBotoesFatos(nLinhas()-2,nLinhas()-1);
  } else if(pagina==FILTROS) {
    if (fontefalha_filtro_ativo()) {
      secAdd(-1, i18n("Aviso"), "aj_info", NULL, i18n("Filtro local do Nuvio ativo"),
             i18n("Regras locais de resolução/idioma sobrepõem resultados do AIOStreams."));
    }
    int exUncKnown = editState.cachedExcludeUncached >= 0 ? editState.cachedExcludeUncached : snap.regraUncached;
    int exUnc = exUncKnown == 1;
    SecLinha *eu = secAdd(0, i18n("Cache e tipos de fonte"), "aj_sliders-horizontal", NULL,
                          i18n("Excluir resultados fora de cache"), "excludeUncached");
    eu->tipo = SV_SELO; eu->on = exUnc;
    snprintf(eu->val, sizeof eu->val, "%s",
             exUncKnown < 0 ? i18n("Não informado") : i18n(exUnc ? "Ativado" : "Desligado"));
    static const char *const ic[]={"aj_monitor","aj_gauge","aj_languages","aj_database","aj_users","aj_type","aj_list-ordered","aj_file-text","aj_network","aj_settings-2"};
    for(int i=0;i<10;i++) {
      int saved=regraSelecionada,count=0; regraSelecionada=i;
      for(int k=0;k<snap.detalhes;k++) if(regraPertence(&snap.detalhe[k])) count++;
      regraSelecionada=saved;
      snprintf(tmp,sizeof tmp,i18n("%d campos informados · Somente leitura"),count);
      SecLinha *e=secAdd(i+1,i18n("Filtros"),ic[i],NULL,i18n(gruposNome[i]),snap.configurada && !soManifesto?tmp:i18n("Conecte a configuração para ver esta regra"));
      e->tipo=SV_SETA;
    }
    secLista(1008);
    snprintf(tmp,sizeof tmp,"%d",snap.detalhes);
    secTopo(i18n("Regras"),tmp,NULL,1,i18n("Regras avançadas ficam no AIOStreams. Salve lá e atualize esta TV."));
    char n[16];
    snprintf(n,sizeof n,"%d",dashboardTotal(2)); secFato(i18n("Filtros"),n,NULL);
    snprintf(n,sizeof n,"%d",editState.cachedPendingCount); secFato(i18n("Rascunho"),n,NULL);
    if(snap.detalhesOmitidos) { snprintf(tmp,sizeof tmp,i18n("Ocultos · %d"),snap.detalhesOmitidos); secTexto(tmp,secFY+10,1); }
    secBotoesFatos(11,12);
  } else if(pagina==SAUDE) {
    int cooldown = rateMaxActive(apiBase[0]?apiBase:host, agora);
    if (cooldown > 0) {
      SecLinha *c0 = secAdd(0, i18n("Diagnóstico"), "aj_clock", NULL,
                            i18n("Aguarde antes de tentar de novo"), i18n("Cancelar espera"));
      c0->tipo = SV_TEXTO; snprintf(c0->val, sizeof c0->val, "%d s", cooldown);
    } else {
      SecLinha *c0 = secAdd(0, i18n("Diagnóstico"), "aj_rotate-cw", NULL,
                            i18n("Atualizar"), i18n("Manifesto · Status da instância"));
      c0->tipo = SV_SETA;
    }
    SecLinha *c1 = secAdd(1, i18n("Inspeção do título"), "aj_search", NULL,
                          i18n("Buscar título"), buscaTermo[0] ? buscaTermo : i18n("Digite o nome do filme ou série"));
    c1->tipo = SV_SETA;
    SecLinha *c2 = secAdd(2, i18n("Inspeção do título"), "aj_funnel", NULL,
                          i18n("Inspecionar título"), alvo[0] ? alvo : i18n("Escolha um título para consultar as fontes"));
    c2->tipo = SV_SETA;
    for (int k = 0; k < histCount && k < 10; k++) {
      AddonAioRequest *h = &histCache[k];
      char hTitle[128], hSub[160];
      snprintf(hTitle, sizeof hTitle, "#%d · HTTP %d · %lu ms", k + 1, h->http, h->clientMs);
      snprintf(hSub, sizeof hSub, "%d %s · %d %s · %d %s", h->statistics, i18n("Estatísticas"), h->errors, i18n("Erros"), h->playable, i18n("Fontes"));
      SecLinha *he = secAdd(3 + k, i18n("Histórico (últimas 10)"), "aj_activity", NULL, hTitle, hSub);
      he->tipo = SV_SETA;
    }
    SecLinha *cht = secAdd(3 + histCount, i18n("Diagnóstico"), "aj_activity", NULL,
                           i18n("Testar saúde (add-ons)"),
                           editState.healthResult ? i18n("Teste de saúde concluído.") : "/api/v1/health-checks/test");
    cht->tipo = SV_SETA;
    const char *names[]={i18n("Manifesto"),i18n("Status da instância"),i18n("Configuração"),i18n("Consulta de fontes"),i18n("Legendas"),i18n("Inspeção do título")};
    int mx=1, falhas=0;
    for(int i=0;i<6;i++) { if(snap.ms[i]>mx) mx=snap.ms[i]; falhas+=snap.http[i]>=400; }
    for(int i=0;i<6;i++) {
      if(snap.http[i]) snprintf(tmp,sizeof tmp,"HTTP %d",snap.http[i]); else snprintf(tmp,sizeof tmp,"%s",i18n("Não informado"));
      SecLinha *e=secAdd(-1,i18n("Instância"),NULL,NULL,names[i],tmp);
      int ok=snap.http[i]>=200 && snap.http[i]<400;
      e->ponto=!snap.http[i]?3:ok?1:2; e->tipo=SV_BARRA; e->on=ok;
      e->frac=snap.http[i]?anim_clamp((float)snap.ms[i]/mx,0,1):0;
      if(snap.http[i]) snprintf(e->val,sizeof e->val,"%d ms",snap.ms[i]);
    }
    secLista(1008);
    int estado=!snap.valida?2:falhas||cooldown>0?1:0;
    const float *cor=estado==2?aioErr:estado==1?aioWarn:aioOk;
    secTopo(i18n("Instância"),i18n(cooldown>0?"HTTP 429":estado==2?"Indisponível":estado==1?"Com falhas":"Saudável"),cor,0,i18n("Cota restante não informada. Nenhuma sondagem de reprodução. Em HTTP 429, aguarde antes de atualizar."));
    snprintf(tmp,sizeof tmp,"%s%s%s",snap.versaoInstancia[0]?snap.versaoInstancia:i18n("Não informado"),snap.canal[0]?" · ":"",snap.canal);
    secFato(i18n("Versão"),tmp,NULL);
    char n[16];
    if(snap.estatisticas<0) snprintf(n,sizeof n,"—"); else snprintf(n,sizeof n,"%d",snap.estatisticas);
    secFato(i18n("Estatísticas"),n,NULL);
    if(snap.erros<0) snprintf(n,sizeof n,"—"); else snprintf(n,sizeof n,"%d",snap.erros);
    secFato(i18n("Erros"),n,snap.erros>0?aioErr:NULL);
    if (searchNeedsAuth) secFato(i18n("Consulta de fontes"), i18n("Exige autorização (HTTP 401)"), aioWarn);
    secBotoesFatos(nLinhas()-2,nLinhas()-1);
  } else if(pagina==AVANCADO) {
    if (!aio_transporte_permite_edicao()) {
      secAdd(-1, i18n("Transporte"), "aj_lock", NULL, i18n("Modo somente leitura (.wgt)"),
             i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    }
    char pSub[64]; snprintf(pSub, sizeof pSub, "%d", editState.cachedPendingCount);
    secAdd(0, i18n("Alterações e saída"), "aj_check", NULL, i18n("Revisar e aplicar"), pSub)->tipo = SV_SETA;
    secAdd(1, i18n("Alterações e saída"), "aj_rotate-cw", NULL, i18n("Desfazer última gravação"),
           editUndoAvailable(agora) ? i18n("Salvo e verificado · Desfazer disponível por 15 min") : i18n("Indisponível"))->tipo = SV_SETA;
    secAdd(2, i18n("Alterações e saída"), "aj_languages", NULL, i18n("Legendas"), i18n("Separadas das faixas dentro do vídeo"))->tipo = SV_SETA;
    secAdd(3, i18n("Alterações e saída"), "aj_link", NULL, i18n("Links"), i18n("Destinos externos e instalação"))->tipo = SV_SETA;
    secAdd(4, i18n("Regras avançadas"), "aj_type", NULL, i18n("SEL, Regex, Sync & Formatador"), "StreamExpressions · /api/v1/sync/resolve")->tipo = SV_SETA;
    secAdd(5, i18n("Regras avançadas"), "aj_layers", NULL, i18n("Grupos & Busca dinâmica"), "groups · dynamicAddonFetching")->tipo = SV_SETA;
    int pxForced = (editState.statusCat && editState.statusCat->loaded && editState.statusCat->proxyForced == 1);
    secAdd(6, i18n("Regras avançadas"), pxForced ? "aj_lock" : "aj_network", NULL, "Proxy (MediaFlow / StremThru)",
           pxForced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("Credenciais ocultas"))->tipo = SV_SETA;
    secAdd(7, i18n("Regras avançadas"), "aj_gauge", NULL, i18n("Failover, Reprodução & Pré-cache"), "failover · cacheAndPlay · precache")->tipo = SV_SETA;
    secAdd(8, i18n("Regras avançadas"), "aj_sliders-horizontal", NULL, i18n("Variantes, ParentConfig & Health"),
           editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)") : "variants · healthChecks")->tipo = SV_SETA;
    secAdd(9, i18n("Ecossistema"), "aj_plus", NULL, i18n("Templates da comunidade"), "/api/v1/community/*")->tipo = SV_SETA;
    secAdd(10, i18n("Ecossistema"), "aj_user", NULL, i18n("Perfis, Contas vinculadas & Clientes"), "linkedAccounts · clientAgents")->tipo = SV_SETA;
    secAdd(11, i18n("Ecossistema"), "aj_activity", NULL, i18n("Analytics & Métricas"), "statistics · history")->tipo = SV_SETA;
    secAdd(12, i18n("Ecossistema"), "aj_server", NULL, i18n("Watch-State (#617) & Conciliação"), "Trakt · Simkl · watch_state v2")->tipo = SV_SETA;
    secAdd(13, i18n("Ecossistema"), "aj_smartphone", NULL, i18n("No celular"), i18n("Serviços e preferências"))->tipo = SV_SETA;
    if (editState.hasParentConfig) {
      secAdd(-1, i18n("Identidade"), "aj_info", NULL, "parentConfig", i18n("Configuração base herdada (parentConfig ativa)"));
    }
    if (editState.hasVariants) {
      secAdd(-1, i18n("Identidade"), "aj_layers", NULL, i18n("Variantes"), editState.variantSummary[0]?editState.variantSummary:"1");
    }
    secLista(1008);
    secTopo(i18n("Avançado"), NULL, NULL, 0, i18n("SEL, grupos, proxy, variantes, comunidade e desfazer."));
    secFato(i18n("Legendas"), snap.legendas>0?"OK":"0", NULL);
    secFato(i18n("Links"), snap.links>0?"OK":"0", NULL);
    secBotoesFatos(14, 15);
  } else if(pagina==REVISAR) {
    secAdd(-1, i18n("Alterações propostas (segredos ocultos)"), "aj_info", NULL,
           i18n("Aviso: altera a base compartilhada em todos os aparelhos"),
           editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)") : host);
    for (int i = 0; i < editState.cachedDiffN; i++) {
      char dSub[224];
      snprintf(dSub, sizeof dSub, "%.96s -> %.96s", editState.cachedDiffs[i].before, editState.cachedDiffs[i].after);
      int isSec = aiojson_path_is_secret(editState.cachedDiffs[i].path) ||
                  !strcmp(editState.cachedDiffs[i].before, "***") ||
                  !strcmp(editState.cachedDiffs[i].after, "***") ||
                  strstr(editState.cachedDiffs[i].before, "segredos ocultos") != NULL ||
                  strstr(editState.cachedDiffs[i].after, "segredos ocultos") != NULL;
      SecLinha *de = secAdd(-1, i18n("Alterações propostas (segredos ocultos)"), isSec ? "aj_lock" : "aj_check", NULL,
                            editState.cachedDiffs[i].path, dSub);
      de->tipo = SV_TEXTO; snprintf(de->val, sizeof de->val, "%s", i18n(isSec ? "Credenciais ocultas" : "Rascunho"));
    }
    if (editState.hasConflict) {
      secAdd(-1, i18n("Conflito"), "aj_info", NULL,
             i18n("Conflito detectado: configuração mudou no servidor."),
             editState.conflictPath);
      int ids[] = {0, 1, 2};
      const char *nomes[] = {i18n("Recarregar do servidor"), i18n("Confirmar sobrescrita"), i18n("Descartar rascunho")};
      secLista(secBotoes(ids, nomes, 3));
    } else {
      int ids[] = {0, 1};
      const char *nomes[] = {i18n("Aplicar agora"), i18n("Descartar rascunho")};
      secLista(secBotoes(ids, nomes, 2));
    }
    char dn[16]; snprintf(dn, sizeof dn, "%d", editState.cachedDiffN);
    secTopo(i18n("Revisar e aplicar"), dn, NULL, 1,
            i18n("Aviso: altera a base compartilhada em todos os aparelhos"));
    secFato(i18n("Instância"), host[0] ? host : "—", NULL);
  } else if(pagina==TITULO_BUSCA) {
    AioTitleHit hits[16]; int nh = collectTitleHits(hits, 16);
    for (int i = 0; i < nh; i++) {
      char hSub[128];
      snprintf(hSub, sizeof hSub, "%.24s%s%.48s · %.32s", hits[i].tipo, hits[i].meta[0]?" · ":"", hits[i].meta, hits[i].imdb);
      SecLinha *he = secAdd(i, i18n("Buscar título"), !strcmp(hits[i].tipo, "series") ? "aj_tv" : "aj_film",
                            NULL, hits[i].titulo, hSub);
      he->tipo = SV_SETA;
    }
    int ids[] = {nh, nh + 1};
    const char *nomes[] = {i18n("Buscar título"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    char hn[16]; snprintf(hn, sizeof hn, "%d", nh);
    secTopo(i18n("Buscar título"), hn, NULL, 1,
            buscaTermo[0] ? buscaTermo : i18n("Digite o nome do filme ou série"));
    secFato(i18n("Instância"), host[0] ? host : "—", NULL);
  }
}
static void workspace(void) {
  if(pagina==PAINEL) {
    dashboard();
    if(lateral) navigationCount=0;
    sidebar();
    return;
  }
  if(pagina==TITULO) { tituloDesenhar(); return; }
  secoes();
  float L=secL;
  texto(TXT_ILHA_TITULO,i18n(titulos[pagina]),L,146,1848-L,243);
  const char *intro=pagina==CONTA?"Conta, instâncias, sessão e desfazer"
    :pagina==CATALOGOS?"Catálogos publicados pelo manifesto"
    :pagina==FONTES?"Addons, serviços, cache e P2P"
    :pagina==LINKS?"Destinos externos e instalação"
    :pagina==LEGENDAS?"Separadas das faixas dentro do vídeo"
    :pagina==FILTROS?"Resumo somente leitura · Edite pelo celular"
    :pagina==AVANCADO?"Links, legendas e alterações propostas"
    :pagina==REVISAR?"Aviso: altera a base compartilhada em todos os aparelhos"
    :pagina==TITULO_BUSCA?"Digite o nome do filme ou série"
    :"Instância, latência e erros observados";
  txtCor(TXT_ILHA_SUB_L,i18n(intro),L,204,1848-L,aioTexto,.68f,0);
  if (pagina != REVISAR && pagina != TITULO_BUSCA) sidebar();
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
  plrui_kicker("AIOStreams",382,196,243,242,239,.55f);
  texto(TXT_ILHA_TITULO,i18n("Conectar pelo celular"),382,226,1150,243);
  int synced=connectState==AIOPAIR_SYNCED;
  int showQr=connectUrl[0] && (connectState==AIOPAIR_WAITING || connectState==AIOPAIR_CHECKING || connectState==AIOPAIR_ERROR);
  if(showQr) qrDesenhar(connectUrl,382,326,400);
  else {
    gfx_cor((GfxRect){382,326,400,400},26/400.f,1,1,1,.06f);
    gfx_icone((GfxRect){542,486,80,80},synced?"aj_check":"aj_smartphone",.953f,.949f,.937f,.9f);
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
      float c[3]={i==atual?ink:.953f,i==atual?ink:.949f,i==atual?ink:.937f};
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
static void desenhar(Uint32 agora);
void aioui_desenhar(Uint32 agora) {
  navigationCount=0;
  int semAro=gfx_vidro_sem_aro; gfx_vidro_sem_aro=1;
  desenhar(agora);
  gfx_vidro_sem_aro=semAro;
}
static void desenhar(Uint32 agora) {
  if(!aberto) return;
  float alpha=gfx_opacidade_grupo;
  float entry=anim_suave(abertura);
  gfx_opacidade_grupo=alpha*entry;
  gfx_cor((GfxRect){0,0,1920,1080},0,.035f,.065f,.077f,1);
  GLuint fundo=tex_obter_hero(arteFundo);
  if(fundo) gfx_textura((GfxRect){0,0,1920,1080},fundo);
  texto(TXT_ILHA_SUB,i18n("Ajustes / Addons / AIOStreams"),150,65,1400,196);
  time_t now=time(NULL); struct tm clock; localtime_r(&now,&clock); char hhmm[16]; strftime(hhmm,sizeof hhmm,"%H:%M",&clock);
  painel(1710,46,138,56); texto(TXT_ILHA_NOME,hhmm,1734,61,100,235);
  pthread_mutex_lock(&trava); int busy=ocupado; pthread_mutex_unlock(&trava);
  if(pendente || busy) {
    plrui_anel(1564,74,28,1,agora,1);
    texto(TXT_ILHA_SUB,i18n("Conferindo…"),1590,65,120,180);
  }
  painel(72,46,56,56);
  gfx_icone((GfxRect){87,62,24,24},"pl_chevron-left",.85f,.88f,.9f,1);
  ponteiro_alvo(72,46,56,56,NULL,voltarClick,0,0);
  gfx_opacidade_grupo=alpha*entry*anim_suave(corpo);
  deslocamento=(1-entry)*NV_ENTRA_DY;
  if(deslocamento) gfx_transformar(0,0,1,0,deslocamento);
  int destino=pagina, regra=regraSelecionada, evidencia=evidenciaSelecionada;
  pagina=paginaAnterior<0?pagina:paginaAnterior;
  regraSelecionada=regraVisivel; evidenciaSelecionada=evidenciaVisivel;
  if(pagina<PAINEL) setup(); else workspace();
  pagina=destino; regraSelecionada=regra; evidenciaSelecionada=evidencia;
  if(deslocamento) gfx_sem_transformar();
  deslocamento=0;
  gfx_opacidade_grupo=alpha*entry;

  if(mensagem[0]) texto(TXT_ILHA_SUB,mensagem,453,934,1340,215);
  gfx_opacidade_grupo=alpha;
  if(connectOpen) { navigationCount=0; connectDraw(agora); }
  if(teclado_aberto()) teclado_desenhar(agora);
}
#ifdef NV_SHOT_HOOKS
void aioui_shot_connect(int state) {
  connectOpen=connectShot=1; connectState=state; connectFocus=0;
  snprintf(connectUrl,sizeof connectUrl,"https://pair.example.invalid/aio/#2222222222224222a222222222222222");
}
void aioui_shot(int p,const AioSnapshot *s) {
  abertura=0; saindo=0; paginaAnterior=-1; historyCount=0; navigationCount=0;
  sidebarOpen=0; dashboardReturn=connectOpen=connectShot=0;
  perfil=perfis_ativo(); snprintf(usuario,sizeof usuario,"%s",sessao_usuario());
  indice=-1; pendente=0;
  memset(dashboardLinha,0,sizeof dashboardLinha); memset(dashboardScroll,0,sizeof dashboardScroll); memset(dashboardVel,0,sizeof dashboardVel);
  ultimaAtualizacao=time(NULL);
  aberto=1; pagina=p; snap=*s; foco=p==TITULO?2:0; lateral=0; regraSelecionada=linkSelecionado=-1; evidenciaSelecionada=0;
  editRefreshCache();
  snprintf(host,sizeof host,"%s",hosts[0]); snprintf(apiBase,sizeof apiBase,"%s",hosts[0]); qrAtual();
}
#endif
