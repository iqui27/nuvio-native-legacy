/* Hub AIOStreams na TV — Onda 1A (HUB-2):
 *   1) Componente reutilizavel hubToggleDesenhar() (interruptor neutro F09 rTBUI + MV-03)
 *   2) Marketplace completo (HM-01..07, MV-04 chips nflOs + debounce 150 ms, MV-09 esqueleto >=300 ms)
 *   3) Checklist de Recursos & Tipos de Midia (HR-01..04, MV-03 + tremor HR-02 + preservacao lossless)
 *
 * Incluido por src/aiostreamsui.c logo apos src/aiostreamsui_edit.inc (Onda 2).
 *
 * API publica (static) exposta para Onda 1B/Onda 2 e hooks de captura (NV_SHOT_HOOKS):
 *   - Toggle F09 (rTBUI):
 *       #define HUB_TOGGLE_W 64.0f
 *       #define HUB_TOGGLE_H 36.0f
 *       static void  hubToggleDesenhar(const HubToggleAnim *anim, uint32_t id,
 *                                      float x, float y, int ligado,
 *                                      int travado, int desabilitado, float alpha);
 *       static float hubToggleKickerAlfa(const HubToggleAnim *anim);
 *
 *   - Marketplace (HM-01..07):
 *       static HubMpUiEstado hub2Mp;
 *       static void hub2MpAbrir(Uint32 agora, int retornoFoco);
 *       static void hub2MpFechar(void);
 *       static int  hub2MpAtivo(void);
 *       static void hub2MpNotificarStatus(uint32_t pedidoGen, int ok, int httpStatus, Uint32 agora);
 *       static void hub2MpDefinirBuscaTexto(const char *texto, Uint32 agora);
 *       static void hub2MpLimparBusca(Uint32 agora);
 *       static int  hub2MpEvento(const SDL_Event *e, Uint32 agora);
 *       static void hub2MpAtualizar(float dt, Uint32 agora);
 *       static void hub2MpDesenhar(Uint32 agora);
 *
 *   - Checklist de Recursos (HR-01..04):
 *       static HubResUiEstado hub2Res;
 *       static void hub2ResAbrir(int addonIdx, int retornoFoco, Uint32 agora);
 *       static void hub2ResFechar(void);
 *       static int  hub2ResAtivo(void);
 *       static void hub2ResSincronizarPreset(const AioMarketplacePreset *mp);
 *       static int  hub2ResEvento(const SDL_Event *e, Uint32 agora);
 *       static void hub2ResAtualizar(float dt, Uint32 agora);
 *       static void hub2ResDesenhar(Uint32 agora);
 */

#include "aiohub_mov.h"
#include "aiohub_regras.h"

/* ============================================================================
 * 1. Interruptor Neutro F09 (rTBUI) + MV-03 (compartilhado com HUB-3 / Onda 2)
 * ============================================================================ */

#define HUB_TOGGLE_W       64.0f
#define HUB_TOGGLE_H       36.0f
#define HUB_TOGGLE_KNOB_D  28.0f
#define HUB_TOGGLE_PAD_X    5.0f
#define HUB_TOGGLE_PAD_Y    4.0f

static float hubToggleKickerAlfa(const HubToggleAnim *anim) {
  return anim ? hubMovClamp(anim->kickerAlfa, 0.0f, 1.0f) : 1.0f;
}

static void hubToggleDesenhar(const HubToggleAnim *anim, uint32_t id,
                              float x, float y, int ligado,
                              int travado, int desabilitado, float alpha) {
  float a = hubMovClamp(alpha, 0.0f, 1.0f);
  if (a <= 0.002f) return;
  int red = hubReduzido();
  int vid = hubVidro();
  float val = anim ? hubToggleValor(anim, id, ligado, red) : (ligado ? 1.0f : 0.0f);
  float shakePx = anim ? hubToggleShakePx(anim, id, red) : 0.0f;
  float tx = x + shakePx;
  float dim = desabilitado ? 0.38f : 1.0f;
  GfxRect tr = {tx, y, HUB_TOGGLE_W, HUB_TOGGLE_H};

  unsigned tokOff = vid ? NV_C_GLASS_KEY : NV_C_SOLID_KEY;
  unsigned tokOn  = vid ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON;
  unsigned tokRim = vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE;

  hubCor(tr, NV_R_PILL, tokOff, a * dim);
  if (val > 0.002f) {
    hubCor(tr, NV_R_PILL, tokOn, a * dim * val);
  }
  hubAnel(tr, NV_R_PILL, 1.5f, tokRim, a * dim * (0.65f + 0.35f * val));
  if (val > 0.002f) {
    hubAnel(tr, NV_R_PILL, 1.0f, NV_C_GLASS_FG_55, a * dim * 0.45f * val);
  }

  float knobY = y + HUB_TOGGLE_PAD_Y;
  float knobLockMul = travado ? 0.56f : 1.0f;
  if (red && anim && val > 0.002f && val < 0.998f) {
    /* Modo reduzido (MV-03): troca por alfa 120 ms linear, sem deslize horizontal. */
    GfxRect kOff = {tx + HUB_TOGGLE_PAD_X, knobY, HUB_TOGGLE_KNOB_D, HUB_TOGGLE_KNOB_D};
    GfxRect kOn  = {tx + HUB_TOGGLE_PAD_X + HUB_MOV_TOGGLE_TRAVEL_PX, knobY,
                    HUB_TOGGLE_KNOB_D, HUB_TOGGLE_KNOB_D};
    hubCor(kOff, NV_R_PILL, NV_C_GLASS_FG_45, a * dim * knobLockMul * (1.0f - val));
    hubCor(kOn,  NV_R_PILL, NV_C_TEXT_PRIMARY, a * dim * knobLockMul * val);
  } else {
    float dx = anim ? hubToggleKnobDx(anim, id, ligado, red)
                    : (ligado ? HUB_MOV_TOGGLE_TRAVEL_PX : 0.0f);
    GfxRect knob = {tx + HUB_TOGGLE_PAD_X + dx, knobY, HUB_TOGGLE_KNOB_D, HUB_TOGGLE_KNOB_D};
    unsigned knobTok = (val >= 0.5f) ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_45;
    float knobA = a * dim * knobLockMul * (0.62f + 0.38f * val);
    hubCor(knob, NV_R_PILL, knobTok, knobA);
  }
}

/* ============================================================================
 * Helpers internos compartilhados por HUB-2 (cartoes de fatos, texto, cores)
 * ============================================================================ */

static void hub2UpperLabel(const char *src, char *dst, size_t cap) {
  if (!dst || !cap) return;
  dst[0] = '\0';
  if (!src || !src[0]) return;
  size_t i = 0;
  for (; src[i] && i + 1 < cap; i++) {
    unsigned char c = (unsigned char)src[i];
    if (c >= 'a' && c <= 'z') dst[i] = (char)(c - 'a' + 'A');
    else dst[i] = (char)c;
  }
  dst[i] = '\0';
}

static unsigned hub2AddonCorTok(const char *key) {
  static const unsigned palette[8] = {
    NV_C_ADDON_TEAL,
    NV_C_ADDON_PURPLE,
    NV_C_ADDON_TERRACOTA,
    NV_C_ADDON_GREEN,
    NV_C_ADDON_INDIGO,
    NV_C_ADDON_CYAN,
    NV_C_ADDON_OCHRE,
    NV_C_ADDON_SLATE
  };
  if (!key || !key[0]) return palette[0];
  if (hubStrEqCi(key, "torrentio")) return NV_C_ADDON_TEAL;
  if (hubStrEqCi(key, "comet")) return NV_C_ADDON_PURPLE;
  if (hubStrEqCi(key, "mediafusion")) return NV_C_ADDON_TERRACOTA;
  if (hubStrEqCi(key, "jackettio")) return NV_C_ADDON_GREEN;
  if (hubStrEqCi(key, "easynews++") || hubStrEqCi(key, "easynews")) return NV_C_ADDON_INDIGO;
  if (hubStrEqCi(key, "newznab")) return NV_C_ADDON_PURPLE;
  unsigned h = 2166136261u;
  for (const unsigned char *p = (const unsigned char *)key; *p; p++) {
    h ^= (unsigned)hubAsciiLower(*p);
    h *= 16777619u;
  }
  return palette[h % 8u];
}

static const char *hub2PresetIcone(const AioMarketplacePreset *mp) {
  if (!mp) return "aj_puzzle";
  if (hubStrEqCi(mp->type, "torrentio")) return "aj_layers";
  if (hubStrEqCi(mp->type, "comet")) return "aj_aperture";
  if (hubStrEqCi(mp->type, "mediafusion")) return "aj_layout-grid";
  if (hubStrEqCi(mp->type, "jackettio")) return "aj_network";
  if (hubStrContainsCi(mp->type, "easynews")) return "aj_cloud";
  if (hubStrContainsCi(mp->type, "newznab")) return "aj_link";
  if (hubStrContainsCi(mp->type, "torbox")) return "aj_package";
  if (hubStrContainsCi(mp->type, "torrent")) return "aj_play";
  if (hubStrContainsCi(mp->category, "usenet")) return "aj_cloud";
  if (hubStrContainsCi(mp->category, "sub") || hubStrContainsCi(mp->category, "legenda")) return "aj_captions";
  if (hubStrContainsCi(mp->category, "meta") || hubStrContainsCi(mp->category, "cat")) return "aj_library";
  if (hubStrContainsCi(mp->category, "debrid")) return "aj_zap";
  return NULL;
}

static void hub2AddonTileDesenhar(const AioMarketplacePreset *mp, float x, float y,
                                  float d, int desabilitado, float alpha) {
  GfxRect r = {x, y, d, d};
  if (desabilitado) {
    hubCor(r, NV_R_COMPACT, hubKeyTok(), alpha * 0.72f);
    const char *nm = (mp && mp->name[0]) ? mp->name : (mp ? mp->type : "AD");
    char m[3] = {0};
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)nm; *p && n < 2; p++) {
      if (isalnum(*p)) m[n++] = (char)toupper(*p);
    }
    if (!m[0]) { m[0] = 'A'; m[1] = 'D'; }
    TxtEstilo est = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
    hubTxtBruta(est, m, x + (d - largura(est, m)) * 0.5f, y + (d - 20.0f) * 0.5f,
                d, NV_C_TEXT_DIM, alpha * 0.75f, 0);
    return;
  }
  const char *key = (mp && mp->type[0]) ? mp->type : (mp ? mp->name : "");
  unsigned tok = hub2AddonCorTok(key);
  hubCor(r, NV_R_COMPACT, tok, alpha * 0.42f);
  hubAnel(r, NV_R_COMPACT, 1.0f, tok, alpha * 0.55f);
  const char *ic = hub2PresetIcone(mp);
  if (ic) {
    float isz = d * 0.52f;
    gfx_icone((GfxRect){x + (d - isz) * 0.5f, y + (d - isz) * 0.5f, isz, isz},
              ic, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * 0.96f);
  } else {
    const char *nm = (mp && mp->name[0]) ? mp->name : (mp ? mp->type : "AD");
    char m[3] = {0};
    int n = 0, novo = 1;
    for (const unsigned char *p = (const unsigned char *)nm; *p && n < 2; p++) {
      if (isalnum(*p)) {
        if (novo || isupper(*p)) m[n++] = (char)toupper(*p);
        novo = 0;
      } else {
        novo = 1;
      }
    }
    if (n < 2) {
      int seen = 0;
      for (const unsigned char *p = (const unsigned char *)nm; *p && n < 2; p++) {
        if (isalnum(*p) && seen++) m[n++] = (char)toupper(*p);
      }
    }
    TxtEstilo est = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
    hubTxtBruta(est, m, x + (d - largura(est, m)) * 0.5f, y + (d - 20.0f) * 0.5f,
                d, NV_C_TEXT_PRIMARY, alpha, 0);
  }
}

static float hub2FatosCaixaDesenhar(float x, float y, float w,
                                    const char *const *chaves,
                                    const char *const *valores,
                                    const unsigned *valToks,
                                    int nLinhas, float alpha) {
  if (nLinhas <= 0) return 0.0f;
  float rowH = 52.0f;
  float padV = 6.0f;
  float h = padV * 2.0f + (float)nLinhas * rowH;
  hubCardSurface((GfxRect){x, y, w, h}, NV_R_CARD, alpha);
  TxtEstilo kEst = hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT);
  TxtEstilo vEst = hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT);
  for (int i = 0; i < nLinhas; i++) {
    float ry = y + padV + (float)i * rowH;
    if (i > 0) {
      hubCor((GfxRect){x + 22.0f, ry, w - 44.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, alpha);
    }
    hubTxtBruta(kEst, chaves[i] ? chaves[i] : "", x + 22.0f, ry + 16.0f,
                172.0f, NV_C_TEXT_MUTED, alpha, 0);
    unsigned vt = (valToks && valToks[i]) ? valToks[i] : NV_C_TEXT_PRIMARY;
    hubTxtBruta(vEst, valores[i] ? valores[i] : "", x + 206.0f, ry + 12.0f,
                w - 228.0f, vt, alpha, 0);
  }
  return h;
}

static void hub2PopUtf8Char(char *s) {
  if (!s) return;
  size_t len = strlen(s);
  if (len == 0) return;
  size_t i = len - 1;
  while (i > 0 && (((unsigned char)s[i]) & 192u) == 128u) i--;
  s[i] = '\0';
}

static void hub2AppendText(char *dst, size_t cap, const char *add) {
  if (!dst || !cap || !add || !add[0]) return;
  size_t cur = strlen(dst);
  size_t al = strlen(add);
  if (cur + al >= cap) return;
  memcpy(dst + cur, add, al + 1);
}

static void hub2FormatarTiposPreset(const AioMarketplacePreset *mp, char *out, size_t cap) {
  if (!out || !cap) return;
  out[0] = '\0';
  if (!mp) {
    snprintf(out, cap, "%s", i18n("Não informado"));
    return;
  }
  if (mp->hasSupportedTypes && mp->supportedTypesMask) {
    int first = 1;
    const char *lbls[HUB_MTYPE_COUNT] = {i18n("Filme"), i18n("Série"), i18n("Anime")};
    for (unsigned i = 0; i < HUB_MTYPE_COUNT; i++) {
      if (!(mp->supportedTypesMask & (1u << i))) continue;
      size_t cur = strlen(out);
      snprintf(out + cur, cap - cur, "%s%s", first ? "" : " · ", lbls[i]);
      first = 0;
    }
    if (out[0]) return;
  }
  if (mp->nTypes > 0) {
    int first = 1;
    for (int i = 0; i < mp->nTypes; i++) {
      const char *t = mp->supportedTypes[i];
      if (!t[0]) continue;
      const char *lbl = hubStrEqCi(t, "movie") ? i18n("Filme")
                      : hubStrEqCi(t, "series") ? i18n("Série")
                      : hubStrEqCi(t, "anime") ? i18n("Anime") : t;
      size_t cur = strlen(out);
      snprintf(out + cur, cap - cur, "%s%s", first ? "" : " · ", lbl);
      first = 0;
    }
    if (out[0]) return;
  }
  snprintf(out, cap, "%s · %s · %s", i18n("Filme"), i18n("Série"), i18n("Anime"));
}

static void hub2FormatarRecursosPreset(const AioMarketplacePreset *mp, char *out, size_t cap) {
  if (!out || !cap) return;
  out[0] = '\0';
  if (!mp || mp->nResources <= 0) {
    snprintf(out, cap, "%s", "stream");
    return;
  }
  for (int i = 0; i < mp->nResources; i++) {
    if (!mp->supportedResources[i][0]) continue;
    size_t cur = strlen(out);
    snprintf(out + cur, cap - cur, "%s%s", cur ? ", " : "", mp->supportedResources[i]);
  }
  if (!out[0]) snprintf(out, cap, "%s", "stream");
}

static void hub2FormatarMaskRecursos(unsigned mask, char *out, size_t cap) {
  if (!out || !cap) return;
  out[0] = '\0';
  int first = 1;
  for (unsigned i = 0; i < HUB_RES_COUNT; i++) {
    if (!(mask & (1u << i))) continue;
    size_t cur = strlen(out);
    snprintf(out + cur, cap - cur, "%s%s", first ? "" : " · ", hubRecursoNome(i));
    first = 0;
  }
  if (!out[0]) snprintf(out, cap, "%s", i18n("Não informado"));
}

/* ============================================================================
 * 2. Marketplace completo (HM-01..07, MV-04 + MV-09)
 * ============================================================================ */

typedef enum {
  HUB2_MP_AREA_BUSCA = 0,
  HUB2_MP_AREA_CHIPS = 1,
  HUB2_MP_AREA_LISTA = 2,
  HUB2_MP_AREA_INSPETOR = 3
} Hub2MpFocoArea;

typedef struct {
  int ativo;
  int buscaAberta;
  int erroCarga;
  int ultimoHttp;
  int tentativas;
  char erroHora[16];
  HubMpFiltro filtro;
  HubDebounce debounce;
  HubChipStripAnim chipAnim;
  HubSkeletonAnim skelAnim;
  HubRepeatThrottle repeat;
  Hub2MpFocoArea focoArea;
  int focoLinha;
  int inspFoco;
  float scrollY;
  float scrollVel;
  uint32_t pedidoGen;
  int abrirDetalheIdx;
  int retornoFoco;
  char consulta[96];
  char rascunhoTipos[AIO_MARKETPLACE_MAX][48];
  int nRascunhoTipos;
  int tecladoPendente;
  int shotForceLoading;
  int shotForceError;
} HubMpUiEstado;

static HubMpUiEstado hub2Mp;

static void hub2MpSincronizarRascunho(void) {
  EditPresetInfo prs[AIO_MARKETPLACE_MAX];
  int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
  hub2Mp.nRascunhoTipos = 0;
  for (int i = 0; i < pn && hub2Mp.nRascunhoTipos < AIO_MARKETPLACE_MAX; i++) {
    if (!prs[i].type[0]) continue;
    snprintf(hub2Mp.rascunhoTipos[hub2Mp.nRascunhoTipos++],
             sizeof hub2Mp.rascunhoTipos[0], "%.47s", prs[i].type);
  }
}

static int hub2MpTipoNoRascunho(const char *type) {
  if (!type || !type[0] || hub2Mp.nRascunhoTipos <= 0) return 0;
  const char *ptrs[AIO_MARKETPLACE_MAX];
  for (int i = 0; i < hub2Mp.nRascunhoTipos; i++) ptrs[i] = hub2Mp.rascunhoTipos[i];
  return hubMpPresetNoRascunho(type, ptrs, hub2Mp.nRascunhoTipos);
}

static int hub2MpEncontrarNoRascunhoIdx(const char *type) {
  if (!type || !type[0]) return -1;
  EditPresetInfo prs[AIO_MARKETPLACE_MAX];
  int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
  for (int i = 0; i < pn; i++) {
    if (hubStrEqCi(prs[i].type, type)) return i;
  }
  return -1;
}

static const AioMarketplacePreset *hub2MpPresetVisivel(int visIdx) {
  if (!editState.statusCat || !editState.statusCat->loaded) return NULL;
  int realIdx = hubMpIndiceReal(&hub2Mp.filtro, visIdx);
  if (realIdx < 0 || realIdx >= editState.statusCat->nPresets) return NULL;
  return &editState.statusCat->presets[realIdx];
}

static void hub2MpSincronizarFocoEstavel(void) {
  const AioStatusCatalog *cat = editState.statusCat;
  if (!cat || !cat->loaded || hub2Mp.filtro.nFiltrados <= 0) {
    hub2Mp.filtro.focoVisivel = -1;
    hub2Mp.focoLinha = -1;
    return;
  }
  const char *ids[AIO_MARKETPLACE_MAX];
  for (int i = 0; i < hub2Mp.filtro.nFiltrados; i++) {
    int ri = hub2Mp.filtro.indices[i];
    ids[i] = (ri >= 0 && ri < cat->nPresets) ? cat->presets[ri].type : "";
  }
  int fb = hub2Mp.focoLinha >= 0 ? hub2Mp.focoLinha : 0;
  int novo = hubRestaurarFocoPorId(ids, hub2Mp.filtro.nFiltrados, hub2Mp.filtro.focoId, fb);
  hub2Mp.focoLinha = novo;
  if (novo >= 0) {
    hubMpFocarVisivel(&hub2Mp.filtro, cat, novo);
  } else {
    hub2Mp.filtro.focoVisivel = -1;
  }
}

static const char *hub2MpCatIcone(int catIdx, const char *nome) {
  if (catIdx == 0 || !nome || !nome[0]) return "aj_layers";
  if (hubStrContainsCi(nome, "font") || hubStrContainsCi(nome, "stream")) return "aj_play";
  if (hubStrContainsCi(nome, "debrid")) return "aj_zap";
  if (hubStrContainsCi(nome, "usenet")) return "aj_newspaper";
  if (hubStrContainsCi(nome, "legenda") || hubStrContainsCi(nome, "sub")) return "aj_captions";
  if (hubStrContainsCi(nome, "meta") || hubStrContainsCi(nome, "cat")) return "aj_library";
  return "aj_puzzle";
}

static const char *hub2MpCatRotulo(int catIdx) {
  if (catIdx <= 0 || catIdx >= hub2Mp.filtro.nCategorias) return i18n("Todos");
  const char *nm = hub2Mp.filtro.categorias[catIdx].nome;
  return nm[0] ? nm : i18n("Todos");
}

static float hub2MpChipLargura(int catIdx, int comContagem) {
  char txt[64];
  const char *lbl = hub2MpCatRotulo(catIdx);
  if (comContagem && catIdx >= 0 && catIdx < hub2Mp.filtro.nCategorias) {
    snprintf(txt, sizeof txt, "%s · %d", lbl, hub2Mp.filtro.categorias[catIdx].total);
  } else {
    snprintf(txt, sizeof txt, "%s", lbl);
  }
  TxtEstilo est = hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT);
  return largura(est, txt) + 60.0f;
}

static void hub2MpAtualizarAlvoFaixaChips(void) {
  int red = hubReduzido();
  float gap = 10.0f;
  float viewW = HUB_LIST_W - 72.0f - 48.0f; /* espaco entre setas < e > */
  float curX = 0.0f;
  float buscaW = largura(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT), i18n("Buscar")) + 60.0f;
  float chipX[HUB_MP_MAX_CATS];
  float chipW[HUB_MP_MAX_CATS];
  curX = buscaW + gap;
  for (int i = 0; i < hub2Mp.filtro.nCategorias && i < HUB_MP_MAX_CATS; i++) {
    chipX[i] = curX;
    chipW[i] = hub2MpChipLargura(i, 1);
    curX += chipW[i] + gap;
  }
  float totalW = curX > gap ? curX - gap : 0.0f;
  float alvo = hub2Mp.chipAnim.alvoX;
  if (hub2Mp.focoArea == HUB2_MP_AREA_BUSCA) {
    alvo = 0.0f;
  } else if (hub2Mp.filtro.chipFocado >= 0 && hub2Mp.filtro.chipFocado < hub2Mp.filtro.nCategorias) {
    int cf = hub2Mp.filtro.chipFocado;
    float left = chipX[cf];
    float right = chipX[cf] + chipW[cf];
    if (left < alvo) alvo = left;
    if (right > alvo + viewW) alvo = right - viewW;
  }
  float maxScroll = totalW > viewW ? (totalW - viewW) : 0.0f;
  alvo = hubMovClamp(alvo, 0.0f, maxScroll);
  hubChipStripIrPara(&hub2Mp.chipAnim, alvo, red);
}

static void hub2MpAbrir(Uint32 agora, int retornoFoco) {
  memset(&hub2Mp, 0, sizeof hub2Mp);
  hub2Mp.ativo = 1;
  hub2Mp.retornoFoco = retornoFoco;
  hub2Mp.abrirDetalheIdx = -1;
  hub2Mp.focoLinha = -1;
  hubMpFiltroReset(&hub2Mp.filtro);
  hubDebounceReset(&hub2Mp.debounce, HUB_MOV_DEBOUNCE_MS);
  hubChipStripReset(&hub2Mp.chipAnim);
  hubSkeletonReset(&hub2Mp.skelAnim);
  hubRepeatReset(&hub2Mp.repeat);
  hub2MpSincronizarRascunho();

  if (editState.statusCat && editState.statusCat->loaded && editState.statusCat->nPresets > 0) {
    hubMpExtrairCategorias(&hub2Mp.filtro, editState.statusCat);
    hubMpFiltrar(&hub2Mp.filtro, editState.statusCat);
    hub2MpSincronizarFocoEstavel();
    hub2Mp.focoArea = (hub2Mp.filtro.nFiltrados > 0) ? HUB2_MP_AREA_LISTA : HUB2_MP_AREA_CHIPS;
    hub2MpAtualizarAlvoFaixaChips();
  } else {
    hub2Mp.pedidoGen = hubSkeletonAbrir(&hub2Mp.skelAnim, agora);
    hub2Mp.tentativas = 1;
    hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
    if (!pendente && !ocupado
#ifdef NV_SHOT_HOOKS
        && !hubShotId
#endif
    ) {
      geracao++;
      atualizarRede(0);
    }
  }
}

static void hub2MpFechar(void) {
  hubSkeletonFechar(&hub2Mp.skelAnim);
  hubDebounceCancelar(&hub2Mp.debounce);
  hubRepeatReset(&hub2Mp.repeat);
  hub2Mp.ativo = 0;
  hub2Mp.tecladoPendente = 0;
}

static int hub2MpAtivo(void) {
  return hub2Mp.ativo;
}

static int hub2MpConsumirDetalheIdx(void) {
  int idx = hub2Mp.abrirDetalheIdx;
  hub2Mp.abrirDetalheIdx = -1;
  return idx;
}

static uint32_t hub2MpPedidoGen(void) {
  return hub2Mp.pedidoGen;
}

static void hub2MpNotificarStatus(uint32_t pedidoGen, int ok, int httpStatus, Uint32 agora) {
  if (!hub2Mp.ativo) return;
  if (hub2Mp.skelAnim.carregando) {
    if (!hubSkeletonAceitar(&hub2Mp.skelAnim, pedidoGen)) return;
  }
  hub2Mp.ultimoHttp = httpStatus;
  if (ok && editState.statusCat && editState.statusCat->loaded && editState.statusCat->nPresets > 0) {
    hub2Mp.erroCarga = 0;
    hub2MpSincronizarRascunho();
    hubMpExtrairCategorias(&hub2Mp.filtro, editState.statusCat);
    hubMpFiltrar(&hub2Mp.filtro, editState.statusCat);
    hub2MpSincronizarFocoEstavel();
    if (hub2Mp.focoArea == HUB2_MP_AREA_LISTA && hub2Mp.filtro.nFiltrados <= 0) {
      hub2Mp.focoArea = HUB2_MP_AREA_CHIPS;
    }
    hub2MpAtualizarAlvoFaixaChips();
  } else {
    hub2Mp.erroCarga = 1;
    char init[8];
    hubClockAvatarGet(hub2Mp.erroHora, sizeof hub2Mp.erroHora, init, sizeof init);
    hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
    hub2Mp.focoLinha = -1;
    (void)agora;
  }
}

static void hub2MpDefinirBuscaTexto(const char *texto, Uint32 agora) {
  if (!hub2Mp.ativo) return;
  snprintf(hub2Mp.consulta, sizeof hub2Mp.consulta, "%s", texto ? texto : "");
  hub2Mp.buscaAberta = hub2Mp.consulta[0] != '\0';
  hubDebounceDigitar(&hub2Mp.debounce, agora);
}

static void hub2MpLimparBusca(Uint32 agora) {
  (void)agora;
  if (!hub2Mp.ativo) return;
  hub2Mp.consulta[0] = '\0';
  hub2Mp.buscaAberta = 0;
  hubDebounceCancelar(&hub2Mp.debounce);
  /* HM-03: preserva estritamente a categoria ativa e o foco do chip. */
  hubMpLimparBusca(&hub2Mp.filtro, editState.statusCat);
  hubChipStripTrocarLista(&hub2Mp.chipAnim);
  hub2MpSincronizarFocoEstavel();
  hub2Mp.focoArea = (hub2Mp.filtro.nFiltrados > 0) ? HUB2_MP_AREA_LISTA : HUB2_MP_AREA_CHIPS;
  hub2MpAtualizarAlvoFaixaChips();
}

static void hub2MpAbrirTecladoBusca(void) {
  hub2Mp.buscaAberta = 1;
  hub2Mp.focoArea = HUB2_MP_AREA_BUSCA;
  hub2Mp.tecladoPendente = 1;
  teclado_abrir_com(i18n("Busca no Marketplace"),
                    i18n("A busca olha nome, descrição e categoria. Os filtros continuam valendo."),
                    (int)(sizeof hub2Mp.consulta - 1), AIO_ALFA_BUSCA, hub2Mp.consulta);
  teclado_permitir_vazio(1);
}

static void hub2MpTentarRecarregar(Uint32 agora) {
  hub2Mp.erroCarga = 0;
  hub2Mp.tentativas++;
  if (hub2Mp.tentativas > 3) hub2Mp.tentativas = 3;
  hub2Mp.pedidoGen = hubSkeletonAbrir(&hub2Mp.skelAnim, agora);
  hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
  if (!ocupado && !pendente
#ifdef NV_SHOT_HOOKS
      && !hubShotId
#endif
  ) {
    geracao++;
    atualizarRede(0);
  }
}

static int hub2MpAtivarPresetFocado(Uint32 agora) {
  const AioMarketplacePreset *mp = hub2MpPresetVisivel(hub2Mp.focoLinha);
  if (!mp) return 0;
  hub2MpSincronizarRascunho();
  const char *ptrs[AIO_MARKETPLACE_MAX];
  for (int i = 0; i < hub2Mp.nRascunhoTipos; i++) ptrs[i] = hub2Mp.rascunhoTipos[i];
  HubMpAddRes res = hubMpPodeAdicionar(mp, ptrs, hub2Mp.nRascunhoTipos, hubReadOnlyWgt());
  if (res == HUB_MP_ADD_SOMENTE_LEITURA) {
    hubToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, agora);
    return 1;
  }
  if (res == HUB_MP_ADD_DESABILITADO) {
    const char *msg = mp->disabledReason[0] ? mp->disabledReason : i18n("Desativado pela instância");
    hubToastMostrar(msg, 0, agora);
    return 1;
  }
  if (res == HUB_MP_ADD_DUPLICADO) {
    int existing = hub2MpEncontrarNoRascunhoIdx(mp->type);
    hub2Mp.abrirDetalheIdx = existing;
    hubToastMostrar(i18n("No rascunho"), 0, agora);
    return 1;
  }
  if (res != HUB_MP_ADD_OK) return 0;
  if (!strcasecmp(mp->type, "custom")) {
    startCustomAddonInput();
    return 1;
  }
  char elem[1024];
  if (buildPresetAddJson(mp, mp->type, mp->name, NULL, elem, sizeof elem)) {
    int pos = editArrCount("presets");
    if (editArrInsertRaw("presets", pos, elem)) {
      hub2MpSincronizarRascunho();
      hub2Mp.abrirDetalheIdx = pos;
      hubToastMostrar(i18n("Adicionado ao rascunho"), 0, agora);
      return 1;
    }
  }
  return 0;
}

static int hub2MpAcaoInspetorDisponivel(int slot) {
  if (hub2Mp.erroCarga) return slot == 0;
  const AioMarketplacePreset *mp = hub2MpPresetVisivel(hub2Mp.focoLinha);
  if (!mp) return 0;
  if (slot == 0) {
    if (mp->disabled || hubReadOnlyWgt()) return 0;
    return 1;
  }
  if (slot == 1) return 1;
  return 0;
}

static int hub2MpExecutarInspetor(Uint32 agora) {
  if (hub2Mp.erroCarga) {
    if (hubReadOnlyWgt()) {
      hubToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, agora);
      return 1;
    }
    startCustomAddonInput();
    return 1;
  }
  if (hub2Mp.inspFoco == 0) {
    return hub2MpAtivarPresetFocado(agora);
  }
  if (hub2Mp.buscaAberta || hub2Mp.consulta[0]) {
    hub2MpAbrirTecladoBusca();
    return 1;
  }
  if (configure[0]) {
    (void)celular_abrir_link(i18n("Abrir no celular"), configure);
  }
  return 1;
}

static int hub2MpEvento(const SDL_Event *e, Uint32 agora) {
  if (!hub2Mp.ativo || !e) return 0;
  if (teclado_aberto()) return 0;

  if (e->type == SDL_TEXTINPUT) {
    if (hub2Mp.focoArea == HUB2_MP_AREA_BUSCA && !hubSkeletonFocoBloqueado(&hub2Mp.skelAnim) && !hub2Mp.erroCarga) {
      hub2AppendText(hub2Mp.consulta, sizeof hub2Mp.consulta, e->text.text);
      hub2Mp.buscaAberta = 1;
      hubDebounceDigitar(&hub2Mp.debounce, agora);
      return 1;
    }
    return 0;
  }
  if (e->type != SDL_KEYDOWN) return 0;

  SDL_Keycode k = e->key.keysym.sym;
  int repeat = e->key.repeat != 0;

  /* Voltar sempre disponivel (inclusive durante carregamento HM-04 e erro HM-05). */
  if (nv_tecla_voltar(e)) {
    if (hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR) {
      hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
      return 1;
    }
    if (hub2Mp.buscaAberta || hub2Mp.consulta[0]) {
      hub2MpLimparBusca(agora);
      return 1;
    }
    hub2MpFechar();
    return 1;
  }

  /* MV-09: foco travado enquanto o esqueleto esta carregando. */
  if (hubSkeletonFocoBloqueado(&hub2Mp.skelAnim) || hub2Mp.shotForceLoading) {
    return 1;
  }

  HubDir dir = k == SDLK_UP ? HUB_DIR_UP
             : k == SDLK_DOWN ? HUB_DIR_DOWN
             : k == SDLK_LEFT ? HUB_DIR_LEFT
             : k == SDLK_RIGHT ? HUB_DIR_RIGHT
             : HUB_DIR_NONE;
  if (dir != HUB_DIR_NONE) {
    if (!hubRepeatPermitir(&hub2Mp.repeat, dir, agora, repeat)) return 1;
  } else if (!repeat) {
    hubRepeatReset(&hub2Mp.repeat);
  }

  int okKey = (k == SDLK_RETURN || k == SDLK_KP_ENTER);
  if (okKey && repeat) return 1; /* Nunca repetir OK. */

  /* Estado de erro (HM-05): CTA magenta Tentar de novo <-> fallback URL manual. */
  if (hub2Mp.erroCarga || hub2Mp.shotForceError) {
    if (dir == HUB_DIR_RIGHT) {
      hub2Mp.focoArea = HUB2_MP_AREA_INSPETOR;
      hub2Mp.inspFoco = 0;
    } else if (dir == HUB_DIR_LEFT) {
      hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
    } else if (okKey) {
      if (hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR) (void)hub2MpExecutarInspetor(agora);
      else hub2MpTentarRecarregar(agora);
    }
    return 1;
  }

  if (hub2Mp.focoArea == HUB2_MP_AREA_BUSCA) {
    if (k == SDLK_BACKSPACE && hub2Mp.consulta[0]) {
      hub2PopUtf8Char(hub2Mp.consulta);
      hubDebounceDigitar(&hub2Mp.debounce, agora);
      return 1;
    }
    if (dir == HUB_DIR_RIGHT && !hub2Mp.buscaAberta && !hub2Mp.consulta[0] && hub2Mp.filtro.nCategorias > 0) {
      hub2Mp.focoArea = HUB2_MP_AREA_CHIPS;
      hub2Mp.filtro.chipFocado = 0;
      hubMpAtualizarJanelaChips(&hub2Mp.filtro);
      hub2MpAtualizarAlvoFaixaChips();
    } else if (dir == HUB_DIR_DOWN) {
      hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
      if (hub2Mp.filtro.nFiltrados > 0) {
        if (hub2Mp.focoLinha < 0 || hub2Mp.focoLinha >= hub2Mp.filtro.nFiltrados) hub2Mp.focoLinha = 0;
        hubMpFocarVisivel(&hub2Mp.filtro, editState.statusCat, hub2Mp.focoLinha);
      } else {
        hub2Mp.focoLinha = -1;
      }
    } else if (okKey) {
      hub2MpAbrirTecladoBusca();
    }
    return 1;
  }

  if (hub2Mp.focoArea == HUB2_MP_AREA_CHIPS) {
    if (dir == HUB_DIR_LEFT) {
      if (hub2Mp.filtro.chipFocado > 0) {
        hubMpMoverChipFoco(&hub2Mp.filtro, -1);
      } else {
        hub2Mp.focoArea = HUB2_MP_AREA_BUSCA;
      }
      hub2MpAtualizarAlvoFaixaChips();
    } else if (dir == HUB_DIR_RIGHT) {
      hubMpMoverChipFoco(&hub2Mp.filtro, 1);
      hub2MpAtualizarAlvoFaixaChips();
    } else if (dir == HUB_DIR_DOWN) {
      if (hub2Mp.filtro.nFiltrados > 0) {
        hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
        if (hub2Mp.focoLinha < 0 || hub2Mp.focoLinha >= hub2Mp.filtro.nFiltrados) hub2Mp.focoLinha = 0;
        hubMpFocarVisivel(&hub2Mp.filtro, editState.statusCat, hub2Mp.focoLinha);
      }
    } else if (okKey) {
      if (hub2Mp.filtro.chipFocado != hub2Mp.filtro.categoriaAtiva) {
        hubMpAplicarChipFocado(&hub2Mp.filtro, editState.statusCat);
        hubChipStripTrocarLista(&hub2Mp.chipAnim);
        hub2MpSincronizarFocoEstavel();
      }
      hub2MpAtualizarAlvoFaixaChips();
    }
    return 1;
  }

  if (hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR) {
    if (dir == HUB_DIR_LEFT) {
      if (hub2Mp.inspFoco > 0 && hub2MpAcaoInspetorDisponivel(0)) {
        hub2Mp.inspFoco = 0;
      } else {
        hub2Mp.focoArea = HUB2_MP_AREA_LISTA;
      }
    } else if (dir == HUB_DIR_RIGHT) {
      if (hub2Mp.inspFoco == 0 && hub2MpAcaoInspetorDisponivel(1)) hub2Mp.inspFoco = 1;
    } else if (dir == HUB_DIR_UP) {
      if (hub2Mp.inspFoco > 0 && hub2MpAcaoInspetorDisponivel(0)) hub2Mp.inspFoco = 0;
    } else if (dir == HUB_DIR_DOWN) {
      if (hub2Mp.inspFoco == 0 && hub2MpAcaoInspetorDisponivel(1)) hub2Mp.inspFoco = 1;
    } else if (okKey) {
      (void)hub2MpExecutarInspetor(agora);
    }
    return 1;
  }

  /* HUB2_MP_AREA_LISTA */
  if (hub2Mp.filtro.nFiltrados <= 0) {
    if (dir == HUB_DIR_UP) {
      hub2Mp.focoArea = (hub2Mp.buscaAberta || hub2Mp.consulta[0]) ? HUB2_MP_AREA_BUSCA : HUB2_MP_AREA_CHIPS;
    } else if (okKey && hub2Mp.consulta[0]) {
      hub2MpLimparBusca(agora);
    }
    return 1;
  }

  if (dir == HUB_DIR_UP) {
    if (hub2Mp.focoLinha > 0) {
      hub2Mp.focoLinha--;
      hubMpFocarVisivel(&hub2Mp.filtro, editState.statusCat, hub2Mp.focoLinha);
    } else {
      hub2Mp.focoArea = (hub2Mp.buscaAberta || hub2Mp.consulta[0]) ? HUB2_MP_AREA_BUSCA : HUB2_MP_AREA_CHIPS;
      if (hub2Mp.focoArea == HUB2_MP_AREA_CHIPS) {
        hub2Mp.filtro.chipFocado = hub2Mp.filtro.categoriaAtiva;
        hubMpAtualizarJanelaChips(&hub2Mp.filtro);
        hub2MpAtualizarAlvoFaixaChips();
      }
    }
  } else if (dir == HUB_DIR_DOWN) {
    if (hub2Mp.focoLinha + 1 < hub2Mp.filtro.nFiltrados) {
      hub2Mp.focoLinha++;
      hubMpFocarVisivel(&hub2Mp.filtro, editState.statusCat, hub2Mp.focoLinha);
    }
  } else if (dir == HUB_DIR_RIGHT) {
    if (hub2MpAcaoInspetorDisponivel(0)) {
      hub2Mp.focoArea = HUB2_MP_AREA_INSPETOR;
      hub2Mp.inspFoco = 0;
    } else if (hub2MpAcaoInspetorDisponivel(1)) {
      hub2Mp.focoArea = HUB2_MP_AREA_INSPETOR;
      hub2Mp.inspFoco = 1;
    }
  } else if (okKey) {
    (void)hub2MpAtivarPresetFocado(agora);
  }
  return 1;
}

static void hub2MpAtualizar(float dt, Uint32 agora) {
  if (!hub2Mp.ativo) return;
  float sdt = hubDtSanitizar(dt);
  int red = hubReduzido();

  if (hub2Mp.tecladoPendente && !teclado_aberto()) {
    int r = teclado_resultado();
    if (r == TECLADO_PRONTO) {
      hub2MpDefinirBuscaTexto(teclado_texto(), agora);
      teclado_esquecer();
    }
    hub2Mp.tecladoPendente = 0;
  }

  /* Concilia chegada do /api/v1/status quando o worker entrega editState.statusCat. */
  if (hub2Mp.skelAnim.carregando && !hub2Mp.skelAnim.respondeu && !hub2Mp.shotForceLoading) {
    if (editState.statusCat && editState.statusCat->loaded) {
      hub2MpNotificarStatus(hub2Mp.pedidoGen, editState.statusCat->nPresets > 0,
                            snap.http[1] ? snap.http[1] : 200, agora);
    } else if (!pendente && !ocupado && snap.http[1] >= 400) {
      hub2MpNotificarStatus(hub2Mp.pedidoGen, 0, snap.http[1], agora);
    }
  }

  hubSkeletonAtualizar(&hub2Mp.skelAnim, sdt, agora, red);

  /* MV-04: aplica consulta apenas ao vencer o debounce modular de 150 ms. */
  if (hubDebounceFiltrar(&hub2Mp.debounce, agora)) {
    hubMpDefinirBusca(&hub2Mp.filtro, editState.statusCat, hub2Mp.consulta);
    hubChipStripTrocarLista(&hub2Mp.chipAnim);
    hub2MpSincronizarFocoEstavel();
    if (hub2Mp.filtro.nFiltrados <= 0 && hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR) {
      hub2Mp.focoArea = HUB2_MP_AREA_BUSCA;
    }
  }

  hubChipStripAtualizar(&hub2Mp.chipAnim, sdt, red);

  float alvoScroll = 0.0f;
  if (hub2Mp.focoLinha >= 0 && hub2Mp.filtro.nFiltrados > 0) {
    float yAcc = 0.0f;
    float focusTop = 0.0f;
    char lastCat[32] = "";
    int inSearch = (hub2Mp.buscaAberta || hub2Mp.consulta[0]);
    for (int i = 0; i < hub2Mp.filtro.nFiltrados; i++) {
      const AioMarketplacePreset *mp = hub2MpPresetVisivel(i);
      if (!mp) continue;
      int showHdr = 0;
      if (inSearch || hub2Mp.filtro.categoriaAtiva > 0) {
        if (i == 0) showHdr = 1;
      } else {
        const char *catNm = mp->category[0] ? mp->category : i18n("Fontes");
        if (!lastCat[0] || !hubStrEqCi(lastCat, catNm)) {
          snprintf(lastCat, sizeof lastCat, "%s", catNm);
          showHdr = 1;
        }
      }
      if (showHdr) {
        if (i > 0) yAcc += 14.0f;
        yAcc += 30.0f;
      }
      if (i == hub2Mp.focoLinha) focusTop = yAcc;
      yAcc += 84.0f;
    }
    float viewH = (HUB_ISLAND_Y + HUB_ISLAND_H - 22.0f) - 318.0f;
    float maxS = fmaxf(0.0f, yAcc - viewH);
    alvoScroll = hubMovClamp(focusTop - 168.0f, 0.0f, maxS);
  }
  if (red) {
    hub2Mp.scrollY = alvoScroll;
    hub2Mp.scrollVel = 0.0f;
  } else {
    hub2Mp.scrollY = anim_mola2(&hub2Mp.scrollVel, hub2Mp.scrollY, alvoScroll, sdt, NV_MOLA2_SCROLL);
  }
}

static void hub2MpPtrFocus(int area, int idx) {
  if (!hub2Mp.ativo || hubSkeletonFocoBloqueado(&hub2Mp.skelAnim)) return;
  hub2Mp.focoArea = (Hub2MpFocoArea)area;
  if (area == HUB2_MP_AREA_CHIPS) {
    hub2Mp.filtro.chipFocado = idx;
    hubMpAtualizarJanelaChips(&hub2Mp.filtro);
    hub2MpAtualizarAlvoFaixaChips();
  } else if (area == HUB2_MP_AREA_LISTA) {
    hub2Mp.focoLinha = idx;
    hubMpFocarVisivel(&hub2Mp.filtro, editState.statusCat, idx);
  } else if (area == HUB2_MP_AREA_INSPETOR) {
    hub2Mp.inspFoco = idx;
  }
}

static void hub2MpPtrClick(int area, int idx) {
  if (!hub2Mp.ativo || hubSkeletonFocoBloqueado(&hub2Mp.skelAnim)) return;
  Uint32 agora = SDL_GetTicks();
  hub2MpPtrFocus(area, idx);
  if (hub2Mp.erroCarga || hub2Mp.shotForceError) {
    if (area == HUB2_MP_AREA_INSPETOR) (void)hub2MpExecutarInspetor(agora);
    else hub2MpTentarRecarregar(agora);
    return;
  }
  if (area == HUB2_MP_AREA_BUSCA) {
    hub2MpAbrirTecladoBusca();
  } else if (area == HUB2_MP_AREA_CHIPS) {
    hubMpAplicarChipFocado(&hub2Mp.filtro, editState.statusCat);
    hubChipStripTrocarLista(&hub2Mp.chipAnim);
    hub2MpSincronizarFocoEstavel();
  } else if (area == HUB2_MP_AREA_LISTA) {
    if (hub2Mp.filtro.nFiltrados <= 0 && hub2Mp.consulta[0]) hub2MpLimparBusca(agora);
    else (void)hub2MpAtivarPresetFocado(agora);
  } else if (area == HUB2_MP_AREA_INSPETOR) {
    (void)hub2MpExecutarInspetor(agora);
  }
}

/* Os focos do Marketplace: a luz (foco_vivo) e a forma saem do mesmo item. */
static char hub2MpFoco;
enum { HUB2_MP_F_CTA = -1, HUB2_MP_F_MANUAL = -2, HUB2_MP_F_BUSCA = -3, HUB2_MP_F_LIMPAR = -4,
       HUB2_MP_F_ACT0 = -5, HUB2_MP_F_ACT1 = -6, HUB2_MP_F_CHIP = -100 };

static void hub2MpDesenharEsqueleto(float alpha) {
  float lx = HUB_LIST_X + 36.0f;
  float lw = HUB_LIST_W - 72.0f;
  float rx = HUB_INSP_X + 36.0f;
  float rw = HUB_INSP_W - 72.0f;

  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Marketplace"),
         lx, 152.0f, lw, NV_C_TEXT_PRIMARY, alpha, 0);
  hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
         i18n("Carregando a lista da sua instância…"),
         lx, 202.0f, lw, NV_C_GLASS_MUT, alpha, 0);

  /* Gate R1 G19: chips em esqueleto SEM contagens enquanto carrega. */
  static const float chipWidths[4] = {124.0f, 148.0f, 140.0f, 136.0f};
  float cx = lx;
  for (int i = 0; i < 4; i++) {
    hubCor((GfxRect){cx, 248.0f, chipWidths[i], 44.0f}, NV_R_PILL, hubChipTok(), alpha * 0.85f);
    cx += chipWidths[i] + 10.0f;
  }

  hubTxt(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), i18n("CARREGANDO"),
         lx, 318.0f, lw, NV_C_TEXT_DIM, alpha, 0);
  for (int i = 0; i < 6; i++) {
    float ry = 352.0f + (float)i * 84.0f;
    hubCor((GfxRect){lx, ry, 48.0f, 48.0f}, NV_R_COMPACT, hubChipTok(), alpha * 0.85f);
    float w1 = 190.0f + (float)((i * 41) % 110);
    float w2 = 310.0f + (float)((i * 53) % 130);
    hubCor((GfxRect){lx + 66.0f, ry + 6.0f, w1, 16.0f}, NV_R_PILL, hubSegOnTok(), alpha * 0.65f);
    hubCor((GfxRect){lx + 66.0f, ry + 30.0f, w2, 12.0f}, NV_R_PILL, hubChipTok(), alpha * 0.72f);
  }

  /* Inspetor direito (HM-04): titulo + pilula de estado jdivB. */
  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Marketplace"),
         rx, 152.0f, rw, NV_C_TEXT_PRIMARY, alpha, 0);
  char dom[128], statusPill[224];
  hubHostCurto(host[0] ? host : snap.host, dom, sizeof dom);
  snprintf(statusPill, sizeof statusPill, "%s · %s", dom, i18n("Lendo /api/v1/status…"));
  hubSelo(rx, 214.0f, statusPill, NV_C_TEXT_DIM, 1, NV_C_TEXT_SECONDARY, hubChipTok(), alpha, 0, 1);
  if (!hubPerguntaOpen) {
    const char *k[] = {"Voltar"}, *l[] = {"Add-ons e serviços"};
    plrui_dicas(k, l, 1, rx, 952.0f, 0, alpha);
  }
}

static void hub2MpDesenharErro(float alpha) {
  float lx = HUB_LIST_X + 36.0f;
  float lw = HUB_LIST_W - 72.0f;
  float rx = HUB_INSP_X + 36.0f;
  float rw = HUB_INSP_W - 72.0f;
  float cx = HUB_LIST_X + HUB_LIST_W * 0.5f;

  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Marketplace"),
         lx, 152.0f, lw, NV_C_TEXT_PRIMARY, alpha, 0);

  /* Estado hMMUV centrado na Ilha 2 (HM-05) com CTA magenta (Gate R1 G3). */
  gfx_icone((GfxRect){cx - 24.0f, 344.0f, 48.0f, 48.0f}, "aj_wifi-off",
            hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED), alpha);
  hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT),
               i18n("Marketplace indisponível"), cx, 410.0f, lw, NV_C_TEXT_PRIMARY, alpha);
  char errSub[192];
  if (hub2Mp.ultimoHttp > 0) {
    snprintf(errSub, sizeof errSub, i18n("A instância devolveu HTTP %d em /api/v1/status."),
             hub2Mp.ultimoHttp);
  } else {
    snprintf(errSub, sizeof errSub, "%s", i18n("A instância não respondeu."));
  }
  hubBlocoCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), errSub,
                 cx, 456.0f, lw - 48.0f, 28.0f, 2, NV_C_GLASS_MUT, alpha);

  const char *ctaLbl = i18n("Tentar de novo");
  TxtEstilo bEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float bw = largura(bEst, ctaLbl) + 76.0f;
  float bx = cx - bw * 0.5f;
  GfxRect br = {bx, 526.0f, bw, 56.0f};
  int ctaFoc = (hub2Mp.focoArea == HUB2_MP_AREA_LISTA);
  ponteiro_alvo(br.x, br.y, br.w, br.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_LISTA, 0);
  const float ctaF = foco_vivo(&hub2MpFoco, HUB2_MP_F_CTA, ctaFoc);
  GfxTransforma antes = hubItemIni(br, &hub2MpFoco, HUB2_MP_F_CTA, ctaFoc, NV_FOCUS_SCALE);
  if (ctaF < 1.0f) hubCor(br, NV_R_PILL, hubChipTok(), alpha * (1.0f - ctaF));
  if (ctaF > 0.0f) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(br, hubRaio(br.h, NV_R_PILL), ar, ag, ab, alpha * ctaF);
    if (!hubPerguntaOpen && ajustes_vidro_contorno())
      hubAnel(br, NV_R_PILL, 2.0f, NV_C_TEXT_PRIMARY, 0.92f * alpha * ctaF);
  }
  gfx_icone((GfxRect){br.x + 22.0f, br.y + 17.0f, 22.0f, 22.0f}, "aj_rotate-cw",
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha);
  hubTxtBruta(bEst, ctaLbl, br.x + 54.0f, br.y + 15.0f, bw - 68.0f, NV_C_TEXT_PRIMARY, alpha, 0);
  gfx_transforma_por(antes);

  /* Inspetor direito (HM-05). */
  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Marketplace"),
         rx, 152.0f, rw, NV_C_TEXT_PRIMARY, alpha, 0);
  {
    float prevA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevA * 0.78f * alpha;
    blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                i18n("Sem a lista da instância, só dá para adicionar um add-on pelo link do manifesto."),
                rx, 208.0f, rw, 28.0f, 3);
    gfx_opacidade_grupo = prevA;
  }
  char vErr[64], vTent[48];
  if (hub2Mp.ultimoHttp > 0) {
    snprintf(vErr, sizeof vErr, "HTTP %d%s%s", hub2Mp.ultimoHttp,
             hub2Mp.erroHora[0] ? " · " : "", hub2Mp.erroHora);
  } else {
    snprintf(vErr, sizeof vErr, "%s", i18n("A instância não respondeu."));
  }
  snprintf(vTent, sizeof vTent, i18n("%d de %d"), hub2Mp.tentativas > 0 ? hub2Mp.tentativas : 1, 3);
  const char *fChaves[2] = {i18n("Último erro"), i18n("Tentativas")};
  const char *fVals[2] = {vErr, vTent};
  (void)hub2FatosCaixaDesenhar(rx, 294.0f, rw, fChaves, fVals, NULL, 2, alpha);

  /* Acao de fallback: Add-on personalizado (URL). */
  int ro = hubReadOnlyWgt();
  const char *fbLbl = i18n("Add-on personalizado (URL)");
  float fbw = largura(bEst, fbLbl) + 74.0f;
  GfxRect fbr = {rx, 856.0f, fbw, 52.0f};
  int fbFoc = (hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR);
  if (!ro) ponteiro_alvo(fbr.x, fbr.y, fbr.w, fbr.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_INSPETOR, 0);
  antes = hubItemIni(fbr, &hub2MpFoco, HUB2_MP_F_MANUAL, fbFoc, NV_FOCUS_SCALE);
  hubFocusSurface(fbr, NV_R_PILL, foco_vivo(&hub2MpFoco, HUB2_MP_F_MANUAL, fbFoc), alpha, !hubPerguntaOpen);
  gfx_icone((GfxRect){fbr.x + 18.0f, fbr.y + 15.0f, 22.0f, 22.0f}, ro ? "aj_lock" : "aj_link",
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * (ro ? 0.45f : 0.90f));
  hubTxtBruta(bEst, fbLbl, fbr.x + 50.0f, fbr.y + 13.0f, fbw - 62.0f,
              ro ? NV_C_TEXT_DIM : NV_C_TEXT_PRIMARY, alpha * (ro ? 0.55f : 0.92f), 0);
  gfx_transforma_por(antes);

  if (!hubPerguntaOpen) {
    const char *k[] = {"OK", "Voltar"};
    const char *l[] = {fbFoc ? "Add-on personalizado (URL)" : "Tentar de novo", "Add-ons e serviços"};
    plrui_dicas(k, l, 2, rx, 952.0f, 0, alpha);
  }
}

static void hub2MpDesenharBarraTopo(float alpha, int totalPresets) {
  float lx = HUB_LIST_X + 36.0f;
  float lw = HUB_LIST_W - 72.0f;

  if (hub2Mp.buscaAberta || hub2Mp.consulta[0]) {
    /* HM-02 / HM-03: campo de busca em largura cheia. */
    GfxRect sr = {lx, 244.0f, lw, 54.0f};
    hubCor(sr, NV_R_PILL, hubChipTok(), alpha);
    int buscaFoc = (hub2Mp.focoArea == HUB2_MP_AREA_BUSCA);
    /* Campo de largura cheia: acende e so afunda. */
    GfxTransforma antes = hubItemIni(sr, &hub2MpFoco, HUB2_MP_F_BUSCA, buscaFoc, 1.0f);
    hubFocusSurface(sr, NV_R_PILL, foco_vivo(&hub2MpFoco, HUB2_MP_F_BUSCA, buscaFoc), alpha, !hubPerguntaOpen);
    gfx_icone((GfxRect){sr.x + 20.0f, sr.y + 16.0f, 22.0f, 22.0f}, "aj_search",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * 0.85f);
    TxtEstilo qEst = hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT);
    float qx = sr.x + 54.0f;
    char cntTxt[48];
    snprintf(cntTxt, sizeof cntTxt,
             hub2Mp.filtro.nFiltrados == 1 ? i18n("%d resultado") : i18n("%d resultados"),
             hub2Mp.filtro.nFiltrados);
    float cw = hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), cntTxt,
                           sr.x + sr.w - 46.0f, sr.y + 17.0f, 160.0f, NV_C_GLASS_MUT, alpha, 1);
    gfx_icone((GfxRect){sr.x + sr.w - 36.0f, sr.y + 18.0f, 18.0f, 18.0f}, "aj_x",
              GFX_TOK_RGB(NV_C_GLASS_FG), alpha * 0.65f);
    float qMaxW = sr.w - 76.0f - cw - 42.0f;
    float qw = 0.0f;
    if (hub2Mp.consulta[0]) {
      qw = hubTxtBruta(qEst, hub2Mp.consulta, qx, sr.y + 13.0f, qMaxW, NV_C_TEXT_PRIMARY, alpha, 0);
    } else {
      hubTxt(qEst, i18n("Buscar"), qx, sr.y + 13.0f, qMaxW, NV_C_TEXT_DIM, alpha, 0);
    }
    /* Gate R1 G18: cursor acento SOMENTE quando o campo de busca tem foco! */
    if (buscaFoc && !hubPerguntaOpen) {
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      gfx_cor((GfxRect){qx + qw + 6.0f, sr.y + 14.0f, 2.0f, 26.0f}, 0.0f, ar, ag, ab, alpha);
    }
    gfx_transforma_por(antes);
    ponteiro_alvo(sr.x, sr.y, sr.w, sr.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_BUSCA, 0);
    (void)totalPresets;
    return;
  }

  /* HM-01 / HM-07: barra de chips nflOs com rolagem 240 ms expo + setas ha mais. */
  float stripY = 250.0f;
  float chipH = 46.0f;
  float gap = 10.0f;
  int showLeft = (hub2Mp.chipAnim.atualX > 2.0f || hub2Mp.filtro.haAntes);
  float leftPad = showLeft ? 26.0f : 0.0f;
  float rightPad = 26.0f;
  float clipX = lx + leftPad;
  float clipW = lw - leftPad - rightPad;

  TxtEstilo cEst = hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT);
  float curX = clipX - hub2Mp.chipAnim.atualX;

  GfxRecorteAnt clip = gfx_recorte_dentro(clipX - 8.0f, stripY - 4.0f, clipW + 16.0f, chipH + 8.0f);

  /* Chip Buscar (indice virtual antes das categorias). */
  {
    const char *bLbl = i18n("Buscar");
    float bw = largura(cEst, bLbl) + 60.0f;
    GfxRect br = {curX, stripY, bw, chipH};
    int bFoc = (hub2Mp.focoArea == HUB2_MP_AREA_BUSCA);
    const float bF = foco_vivo(&hub2MpFoco, HUB2_MP_F_BUSCA, bFoc);
    GfxTransforma antes = hubItemIni(br, &hub2MpFoco, HUB2_MP_F_BUSCA, bFoc, NV_FOCUS_SCALE);
    hubCor(br, NV_R_PILL, hubChipTok(), alpha);
    hubFocusSurface(br, NV_R_PILL, bF, alpha, !hubPerguntaOpen);
    gfx_icone((GfxRect){br.x + 18.0f, br.y + 13.0f, 20.0f, 20.0f}, "aj_search",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * anim_mistura(0.85f, 1.0f, bF));
    hubTxtBruta(cEst, bLbl, br.x + 46.0f, br.y + 11.0f, bw - 56.0f,
                NV_C_TEXT_PRIMARY, alpha * anim_mistura(0.90f, 1.0f, bF), 0);
    gfx_transforma_por(antes);
    if (br.x + br.w > clipX && br.x < clipX + clipW) {
      ponteiro_alvo(br.x, br.y, br.w, br.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_BUSCA, 0);
    }
    curX += bw + gap;
  }

  /* Chips de categoria nflOs (separa chipFocado de categoriaAtiva). */
  for (int i = 0; i < hub2Mp.filtro.nCategorias; i++) {
    char cTxt[64];
    const char *lbl = hub2MpCatRotulo(i);
    snprintf(cTxt, sizeof cTxt, "%s · %d", lbl, hub2Mp.filtro.categorias[i].total);
    float cw = largura(cEst, cTxt) + 60.0f;
    GfxRect cr = {curX, stripY, cw, chipH};
    int isFoc = (hub2Mp.focoArea == HUB2_MP_AREA_CHIPS && hub2Mp.filtro.chipFocado == i);
    int isAct = (hub2Mp.filtro.categoriaAtiva == i);

    /* Uma camada por estado, cada uma com o proprio valor: chip em repouso, aplicado
     * (seg-on), focado (superficie de foco) e focado aplicado (acento, MV-04 / HM-07). */
    const float cF = foco_vivo(&hub2MpFoco, HUB2_MP_F_CHIP - i, isFoc);
    GfxTransforma antes = hubItemIni(cr, &hub2MpFoco, HUB2_MP_F_CHIP - i, isFoc, NV_FOCUS_SCALE);
    if (isAct) {
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      if (cF < 1.0f) hubCor(cr, NV_R_PILL, hubSegOnTok(), alpha * (1.0f - cF));
      if (cF > 0.0f) gfx_cor(cr, hubRaio(cr.h, NV_R_PILL), ar, ag, ab, alpha * cF);
      if (cF > 0.0f && !hubPerguntaOpen && ajustes_vidro_contorno())
        hubAnel(cr, NV_R_PILL, 2.0f, NV_C_TEXT_PRIMARY, 0.92f * alpha * cF);
    } else {
      hubCor(cr, NV_R_PILL, hubChipTok(), alpha);
      hubFocusSurface(cr, NV_R_PILL, cF, alpha, !hubPerguntaOpen);
    }

    const char *ic = hub2MpCatIcone(i, i > 0 ? hub2Mp.filtro.categorias[i].nome : NULL);
    gfx_icone((GfxRect){cr.x + 18.0f, cr.y + 13.0f, 20.0f, 20.0f}, ic,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * (isAct ? 1.0f : anim_mistura(0.78f, 1.0f, cF)));
    hubTxtBruta(cEst, cTxt, cr.x + 46.0f, cr.y + 11.0f, cw - 56.0f,
                NV_C_TEXT_PRIMARY, alpha * (isAct ? 1.0f : anim_mistura(0.88f, 1.0f, cF)), 0);
    gfx_transforma_por(antes);
    if (cr.x + cr.w > clipX && cr.x < clipX + clipW) {
      ponteiro_alvo(cr.x, cr.y, cr.w, cr.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_CHIPS, i);
    }
    curX += cw + gap;
  }

  gfx_recorte_voltar(clip);

  /* Setas «ha mais» nas extremidades da faixa. */
  TxtEstilo arrEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  if (showLeft) {
    hubTxtBruta(arrEst, "‹", lx + 2.0f, stripY + 9.0f, 18.0f, NV_C_TEXT_DIM, alpha, 0);
  }
  if (hub2Mp.filtro.haDepois || curX > clipX + clipW + 4.0f) {
    hubTxtBruta(arrEst, "›", lx + lw - 14.0f, stripY + 9.0f, 18.0f, NV_C_TEXT_DIM, alpha, 0);
  }
}

static void hub2MpDesenharConteudo(float alpha) {
  float lx = HUB_LIST_X + 36.0f;
  float lw = HUB_LIST_W - 72.0f;
  float rx = HUB_INSP_X + 36.0f;
  float rw = HUB_INSP_W - 72.0f;
  const AioStatusCatalog *cat = editState.statusCat;
  int totalPresets = (cat && cat->loaded) ? cat->nPresets : 0;
  int red = hubReduzido();
  int ro = hubReadOnlyWgt();

  /* Cabecalho Ilha 2. */
  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Marketplace"),
         lx, 152.0f, lw, NV_C_TEXT_PRIMARY, alpha, 0);
  char sub[192];
  if (hub2Mp.buscaAberta || hub2Mp.consulta[0]) {
    snprintf(sub, sizeof sub, i18n("Buscando em %d add-ons."), totalPresets);
  } else if (hub2Mp.filtro.categoriaAtiva > 0 &&
             hub2Mp.filtro.categoriaAtiva < hub2Mp.filtro.nCategorias) {
    int ct = hub2Mp.filtro.categorias[hub2Mp.filtro.categoriaAtiva].total;
    snprintf(sub, sizeof sub,
             ct == 1 ? i18n("%d add-on em %s.") : i18n("%d add-ons em %s."),
             ct, hub2Mp.filtro.categorias[hub2Mp.filtro.categoriaAtiva].nome);
  } else {
    snprintf(sub, sizeof sub,
             i18n("%d add-ons da sua instância. O que você adicionar entra no rascunho."),
             totalPresets);
  }
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), sub,
              lx, 204.0f, lw, NV_C_GLASS_MUT, alpha, 0);

  hub2MpDesenharBarraTopo(alpha, totalPresets);

  float listAlpha = alpha * hubChipStripListaAlfa(&hub2Mp.chipAnim, red);
  int focoBloq = hubSkeletonFocoBloqueado(&hub2Mp.skelAnim) || hubPerguntaOpen;

  /* Lista vazia na busca (HM-03). */
  if (hub2Mp.filtro.nFiltrados <= 0) {
    float cx = HUB_LIST_X + HUB_LIST_W * 0.5f;
    gfx_icone((GfxRect){cx - 24.0f, 396.0f, 48.0f, 48.0f}, "aj_search",
              GFX_TOK_RGB(NV_C_GLASS_FG), listAlpha * 0.85f);
    char emptyT[160];
    if (hub2Mp.consulta[0]) {
      snprintf(emptyT, sizeof emptyT, i18n("Nada com «%s»"), hub2Mp.consulta);
    } else {
      snprintf(emptyT, sizeof emptyT, "%s", i18n("Não informado"));
    }
    hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), emptyT,
                 cx, 464.0f, lw, NV_C_TEXT_PRIMARY, listAlpha);
    hubTxtCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                 i18n("Confira a grafia ou procure por categoria."),
                 cx, 506.0f, lw, NV_C_GLASS_MUT, listAlpha);

    if (hub2Mp.consulta[0]) {
      const char *clrLbl = i18n("Limpar busca");
      TxtEstilo bEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
      float bw = largura(bEst, clrLbl) + 74.0f;
      GfxRect br = {cx - bw * 0.5f, 560.0f, bw, 52.0f};
      int btnFoc = (hub2Mp.focoArea == HUB2_MP_AREA_LISTA);
      ponteiro_alvo(br.x, br.y, br.w, br.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_LISTA, 0);
      GfxTransforma antes = hubItemIni(br, &hub2MpFoco, HUB2_MP_F_LIMPAR, btnFoc, NV_FOCUS_SCALE);
      hubCor(br, NV_R_PILL, hubChipTok(), listAlpha);
      hubAnel(br, NV_R_PILL, 1.0f, hubStrokeTok(), 0.72f * listAlpha);
      hubFocusSurface(br, NV_R_PILL, foco_vivo(&hub2MpFoco, HUB2_MP_F_LIMPAR, btnFoc), listAlpha, !focoBloq);
      gfx_icone((GfxRect){br.x + 20.0f, br.y + 15.0f, 20.0f, 20.0f}, "aj_x",
                GFX_TOK_RGB(NV_C_TEXT_PRIMARY), listAlpha);
      hubTxtBruta(bEst, clrLbl, br.x + 48.0f, br.y + 13.0f, bw - 60.0f, NV_C_TEXT_PRIMARY, listAlpha, 0);
      gfx_transforma_por(antes);
    }

    /* Inspetor direito (HM-03): Busca no Marketplace. */
    hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Busca no Marketplace"),
           rx, 152.0f, rw, NV_C_TEXT_PRIMARY, alpha, 0);
    {
      float prevA = gfx_opacidade_grupo;
      gfx_opacidade_grupo = prevA * 0.78f * alpha;
      blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                  i18n("A busca olha nome, descrição e categoria. Os filtros continuam valendo."),
                  rx, 208.0f, rw, 28.0f, 3);
      gfx_opacidade_grupo = prevA;
    }
    char dispBuf[24];
    snprintf(dispBuf, sizeof dispBuf, "%d", totalPresets);
    const char *fChaves[2] = {i18n("Categoria"), i18n("Disponíveis")};
    const char *fVals[2] = {hub2MpCatRotulo(hub2Mp.filtro.categoriaAtiva), dispBuf};
    (void)hub2FatosCaixaDesenhar(rx, 294.0f, rw, fChaves, fVals, NULL, 2, alpha);
    if (!hubPerguntaOpen) {
      if (hub2Mp.focoArea == HUB2_MP_AREA_LISTA) {
        const char *k[] = {"OK", "Voltar"};
        const char *l[] = {"Limpar busca", "Sair da busca"};
        plrui_dicas(k, l, 2, rx, 952.0f, 0, alpha);
      } else {
        const char *k[] = {"OK", "▼", "Voltar"};
        const char *l[] = {"Digitar", "Limpar busca", "Sair da busca"};
        plrui_dicas(k, l, 3, rx, 952.0f, 0, alpha);
      }
    }
    return;
  }

  /* Ilha 2: lista filtrada com cabecalhos de categoria. */
  float listTop = 318.0f;
  float listFim = HUB_ISLAND_Y + HUB_ISLAND_H - 22.0f;
  if (toastTexto[0]) {
    float tf = HUB_TOAST_BASE_Y - HUB_TOAST_H - 16.0f;
    if (tf < listFim) listFim = tf;
  }
  float rxList = HUB_LIST_X + 18.0f;
  float rwList = HUB_LIST_W - 36.0f;
  float y = 0.0f;
  char lastCat[32] = "";
  int inSearch = (hub2Mp.buscaAberta || hub2Mp.consulta[0]);
  int visibleRows = 0;

  GfxRecorteAnt clip = gfx_recorte_dentro(HUB_LIST_X, listTop - 6.0f, HUB_LIST_W, listFim - listTop + 6.0f);

  for (int i = 0; i < hub2Mp.filtro.nFiltrados; i++) {
    const AioMarketplacePreset *mp = hub2MpPresetVisivel(i);
    if (!mp) continue;

    int showHdr = 0;
    char hdrTxt[48] = "";
    if (inSearch) {
      if (i == 0) {
        showHdr = 1;
        snprintf(hdrTxt, sizeof hdrTxt, "%s", i18n("RESULTADOS"));
      }
    } else if (hub2Mp.filtro.categoriaAtiva > 0) {
      if (i == 0) {
        showHdr = 1;
        hub2UpperLabel(hub2MpCatRotulo(hub2Mp.filtro.categoriaAtiva), hdrTxt, sizeof hdrTxt);
      }
    } else {
      const char *catNm = mp->category[0] ? mp->category : i18n("Fontes");
      if (!lastCat[0] || !hubStrEqCi(lastCat, catNm)) {
        snprintf(lastCat, sizeof lastCat, "%s", catNm);
        showHdr = 1;
        hub2UpperLabel(catNm, hdrTxt, sizeof hdrTxt);
      }
    }

    if (showHdr) {
      if (i > 0) y += 14.0f;
      float hy = listTop + y - hub2Mp.scrollY;
      if (hy >= listTop - 28.0f && hy <= listFim) {
        hubTxtBruta(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), hdrTxt,
                    rxList + 18.0f, hy, rwList - 240.0f, NV_C_TEXT_DIM, listAlpha, 0);
        if (i == 0 && hub2Mp.filtro.nFiltrados > 5) {
          char moreTxt[96], cntPair[32];
          snprintf(cntPair, sizeof cntPair, i18n("%d de %d"), 5, hub2Mp.filtro.nFiltrados);
          snprintf(moreTxt, sizeof moreTxt, "%s · %s", cntPair, i18n("role para ver mais"));
          hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), moreTxt,
                      rxList + rwList - 18.0f, hy - 2.0f, 280.0f, NV_C_TEXT_DIM, listAlpha, 1);
        }
      }
      y += 30.0f;
    }

    float rh = 78.0f;
    float yy = listTop + y - hub2Mp.scrollY;
    y += rh + 6.0f;
    if (yy + rh < listTop - 8.0f || yy > listFim) continue;
    visibleRows++;

    float edge = hubMovClamp(fminf(yy + rh - listTop, listFim - yy) / rh, 0.0f, 1.0f);
    float ra = listAlpha * (edge * edge);
    GfxRect rr = {rxList, yy, rwList, rh};
    int rowFoc = (hub2Mp.focoArea == HUB2_MP_AREA_LISTA && i == hub2Mp.focoLinha);
    GfxTransforma antes = hubItemIni(rr, &hub2MpFoco, i, rowFoc, 1.0f);
    hubFocusSurface(rr, NV_R_CARD, foco_vivo(&hub2MpFoco, i, rowFoc), ra, !focoBloq);

    hub2AddonTileDesenhar(mp, rr.x + 16.0f, rr.y + 15.0f, 48.0f, mp->disabled, ra);

    /* Direita: chevron + badge (reserva largura antes de truncar nome/subtitulo). */
    float dirX = rr.x + rr.w - 18.0f;
    gfx_icone((GfxRect){dirX - 18.0f, rr.y + 29.0f, 20.0f, 20.0f}, "aj_chevron-right",
              GFX_TOK_RGB(NV_C_GLASS_FG), ra * (mp->disabled ? 0.35f : 0.55f));
    dirX -= 28.0f;

    int inDraft = !mp->disabled && hub2MpTipoNoRascunho(mp->type);
    if (mp->disabled) {
      float bw = hubSelo(dirX, rr.y + 24.0f, i18n("Desativado pela instância"),
                         0, 0, NV_C_TEXT_MUTED, hubChipTok(), ra * 0.90f, 1, 1);
      dirX -= bw + 12.0f;
    } else if (inDraft) {
      TxtEstilo dEst = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
      const char *dLbl = i18n("No rascunho");
      float dw = hubTxtBruta(dEst, dLbl, dirX, rr.y + 29.0f, 150.0f, NV_C_GLASS_MUT, ra, 1);
      gfx_icone((GfxRect){dirX - dw - 24.0f, rr.y + 30.0f, 18.0f, 18.0f}, "aj_check",
                hubR(NV_C_STATUS_GREEN), hubG(NV_C_STATUS_GREEN), hubB(NV_C_STATUS_GREEN), ra);
      dirX -= dw + 34.0f;
    } else if (mp->builtin) {
      float bw = hubSelo(dirX, rr.y + 24.0f, i18n("Nativo"),
                         0, 0, NV_C_TEXT_PRIMARY, hubChipTok(), ra, 1, 1);
      dirX -= bw + 12.0f;
    }

    float textX = rr.x + 80.0f;
    float textW = fmaxf(80.0f, dirX - textX - 12.0f);
    unsigned nmTok = mp->disabled ? NV_C_TEXT_DIM : NV_C_TEXT_PRIMARY;
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
                mp->name[0] ? mp->name : mp->type, textX, rr.y + 13.0f, textW, nmTok, ra, 0);

    char rowSub[192];
    if (mp->disabled) {
      snprintf(rowSub, sizeof rowSub, "%s", i18n("Indisponível nesta instância"));
    } else {
      char resBuf[64];
      hub2FormatarRecursosPreset(mp, resBuf, sizeof resBuf);
      const char *catNm = mp->category[0] ? mp->category : i18n("Fontes");
      if (mp->description[0]) {
        snprintf(rowSub, sizeof rowSub, "%.24s · %.32s · %.96s", catNm, resBuf, mp->description);
      } else {
        snprintf(rowSub, sizeof rowSub, "%.24s · %.32s", catNm, resBuf);
      }
    }
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), rowSub,
                textX, rr.y + 44.0f, textW, NV_C_GLASS_MUT, ra * (mp->disabled ? 0.72f : 1.0f), 0);
    gfx_transforma_por(antes);

    if (yy >= listTop - 4.0f && yy + rh <= listFim + 2.0f) {
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_LISTA, i);
    }
  }
  (void)visibleRows;
  gfx_recorte_voltar(clip);

  /* Ilha 3: Inspetor direito. */
  if (hub2Mp.focoArea == HUB2_MP_AREA_CHIPS) {
    /* HM-07: inspetor mostra resumo da categoria focada. */
    int cf = hub2Mp.filtro.chipFocado;
    const char *catNome = hub2MpCatRotulo(cf);
    int catTotal = (cf >= 0 && cf < hub2Mp.filtro.nCategorias) ? hub2Mp.filtro.categorias[cf].total : 0;
    int draftNaCat = 0;
    if (cat && cat->loaded) {
      for (int i = 0; i < cat->nPresets; i++) {
        if (cf > 0 && !hubStrEqCi(cat->presets[i].category, catNome)) continue;
        if (hub2MpTipoNoRascunho(cat->presets[i].type)) draftNaCat++;
      }
    }
    hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), catNome,
                rx, 152.0f, rw, NV_C_TEXT_PRIMARY, alpha, 0);
    {
      char catDesc[192];
      if (cf > 0) {
        snprintf(catDesc, sizeof catDesc,
                 catTotal == 1 ? i18n("%d add-on em %s.") : i18n("%d add-ons em %s."),
                 catTotal, catNome);
      } else {
        snprintf(catDesc, sizeof catDesc,
                 i18n("%d add-ons da sua instância. O que você adicionar entra no rascunho."),
                 totalPresets);
      }
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), catDesc,
                  rx, 208.0f, rw, NV_C_GLASS_MUT, alpha, 0);
    }
    char fltVal[96], pairBuf[32], drfBuf[24];
    snprintf(pairBuf, sizeof pairBuf, i18n("%d de %d"), catTotal, totalPresets);
    snprintf(fltVal, sizeof fltVal, "%s · %s", catNome, pairBuf);
    snprintf(drfBuf, sizeof drfBuf, "%d", draftNaCat);
    const char *fChaves[2] = {i18n("Filtro"), i18n("No rascunho")};
    const char *fVals[2] = {fltVal, drfBuf};
    (void)hub2FatosCaixaDesenhar(rx, 266.0f, rw, fChaves, fVals, NULL, 2, alpha);

    if (!hubPerguntaOpen) {
      if (cf != hub2Mp.filtro.categoriaAtiva) {
        const char *k[] = {"OK", "◀ ▶", "▼", "Voltar"};
        const char *l[] = {"Filtro", "Categorias", "Lista", "Add-ons e serviços"};
        plrui_dicas(k, l, 4, rx, 952.0f, 0, alpha);
      } else {
        const char *k[] = {"◀ ▶", "▼", "Voltar"};
        const char *l[] = {"Categorias", "Lista", "Add-ons e serviços"};
        plrui_dicas(k, l, 3, rx, 952.0f, 0, alpha);
      }
    }
    return;
  }

  /* HM-01 / HM-02 / HM-06: inspetor do preset focado. */
  const AioMarketplacePreset *mp = hub2MpPresetVisivel(hub2Mp.focoLinha);
  if (!mp) return;

  hub2AddonTileDesenhar(mp, rx, 150.0f, 56.0f, mp->disabled, alpha);
  hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT),
              mp->name[0] ? mp->name : mp->type,
              rx + 74.0f, 152.0f, rw - 80.0f, NV_C_TEXT_PRIMARY, alpha, 0);

  const char *descTxt = mp->description;
  if (mp->disabled) {
    descTxt = mp->disabledReason[0]
      ? mp->disabledReason
      : i18n("O dono desta instância desligou este add-on. Ele aparece aqui, mas não pode entrar no rascunho.");
  }
  float descH = 0.0f;
  if (descTxt && descTxt[0]) {
    float prevA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevA * 0.80f * alpha;
    descH = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), descTxt,
                        rx, 224.0f, rw, 28.0f, 3);
    gfx_opacidade_grupo = prevA;
  }

  float factsY = 224.0f + (descH > 0.0f ? descH + 22.0f : 18.0f);
  char resStr[128], typStr[96], origStr[128];
  hub2FormatarRecursosPreset(mp, resStr, sizeof resStr);
  hub2FormatarTiposPreset(mp, typStr, sizeof typStr);

  if (mp->disabled) {
    const char *stStr = mp->disabledReason[0] ? mp->disabledReason : i18n("Desativado pela instância");
    const char *fChaves[3] = {i18n("Estado"), i18n("Recursos"), i18n("Tipos")};
    const char *fVals[3] = {stStr, resStr, typStr};
    unsigned fToks[3] = {NV_C_TEXT_MUTED, NV_C_TEXT_PRIMARY, NV_C_TEXT_PRIMARY};
    factsY += hub2FatosCaixaDesenhar(rx, factsY, rw, fChaves, fVals, fToks, 3, alpha) + 28.0f;
  } else {
    const char *baseOrig = mp->builtin ? i18n("Nativo da instância") : i18n("Marketplace da instância");
    if (!mp->builtin && cat && cat->version[0]) {
      snprintf(origStr, sizeof origStr, "%s · %s", baseOrig, cat->version);
    } else {
      snprintf(origStr, sizeof origStr, "%s", baseOrig);
    }
    const char *fChaves[3] = {i18n("Recursos"), i18n("Tipos"), i18n("Origem")};
    const char *fVals[3] = {resStr, typStr, origStr};
    factsY += hub2FatosCaixaDesenhar(rx, factsY, rw, fChaves, fVals, NULL, 3, alpha) + 28.0f;
  }

  /* Pilulas de servicos compativeis + overflow +N (HM-01, HM-02). */
  if (!mp->disabled && mp->nServices > 0) {
    hubTxt(hubPapel(NV_TXT_BODY_L_STRONG_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT),
           i18n("Serviços compatíveis"), rx, factsY, rw, NV_C_TEXT_PRIMARY, alpha, 0);
    float py = factsY + 38.0f;
    float px = rx;
    int maxShow = mp->nServices > 4 ? 4 : mp->nServices;
    for (int s = 0; s < maxShow; s++) {
      if (!mp->supportedServices[s][0]) continue;
      char svcDisp[64];
      hubNomeServicoExibicao(mp->supportedServices[s], svcDisp, sizeof svcDisp);
      float sw = hubSelo(px, py, svcDisp[0] ? svcDisp : mp->supportedServices[s], 0, 0,
                         NV_C_TEXT_PRIMARY, hubChipTok(), alpha, 0, 1);
      px += sw + 10.0f;
    }
    if (mp->nServices > 4) {
      char ov[16];
      snprintf(ov, sizeof ov, "+%d", mp->nServices - 4);
      hubSelo(px, py, ov, 0, 0, NV_C_GLASS_MUT, hubChipTok(), alpha, 0, 1);
    }
    factsY = py + 52.0f;
  }

  /* Aviso somente leitura (.wgt) quando aplicavel. */
  if (ro) {
    GfxRect rbox = {rx, factsY, rw, 52.0f};
    hubCardSurface(rbox, NV_R_CARD, alpha);
    gfx_icone((GfxRect){rbox.x + 18.0f, rbox.y + 15.0f, 22.0f, 22.0f}, "aj_lock",
              hubR(NV_C_STATUS_YELLOW), hubG(NV_C_STATUS_YELLOW), hubB(NV_C_STATUS_YELLOW), alpha);
    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Modo somente leitura (.wgt)"),
           rbox.x + 52.0f, rbox.y + 13.0f, rw - 72.0f, NV_C_TEXT_PRIMARY, alpha, 0);
  }

  /* Botoes de acao no rodape do inspetor. */
  TxtEstilo bEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float actY = 856.0f;
  float bx = rx;
  int inDraft = hub2MpTipoNoRascunho(mp->type);
  const char *act0Lbl = inDraft ? i18n("No rascunho") : i18n("Adicionar ao rascunho");
  const char *act0Ic = ro ? "aj_lock" : (inDraft ? "aj_check" : "aj_plus");
  int act0Enabled = !mp->disabled && !ro;
  int act0Foc = (hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR && hub2Mp.inspFoco == 0 && act0Enabled);
  float w0 = largura(bEst, act0Lbl) + 76.0f;
  GfxRect r0 = {bx, actY, w0, 54.0f};
  if (act0Enabled)
    ponteiro_alvo(r0.x, r0.y, r0.w, r0.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_INSPETOR, 0);
  GfxTransforma antes = hubItemIni(r0, &hub2MpFoco, HUB2_MP_F_ACT0, act0Foc, NV_FOCUS_SCALE);
  if (act0Enabled) {
    hubCor(r0, NV_R_PILL, hubChipTok(), alpha);
    hubFocusSurface(r0, NV_R_PILL, foco_vivo(&hub2MpFoco, HUB2_MP_F_ACT0, act0Foc), alpha, !focoBloq);
  }
  gfx_icone((GfxRect){r0.x + 20.0f, r0.y + 16.0f, 22.0f, 22.0f}, act0Ic,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * (act0Enabled ? 0.95f : 0.35f));
  hubTxtBruta(bEst, act0Lbl, r0.x + 52.0f, r0.y + 14.0f, w0 - 64.0f,
              act0Enabled ? NV_C_TEXT_PRIMARY : NV_C_TEXT_DIM,
              alpha * (act0Enabled ? 1.0f : 0.42f), 0);
  gfx_transforma_por(antes);
  bx += w0 + 18.0f;

  const char *act1Lbl = inSearch ? i18n("Editar busca") : i18n("Abrir no celular");
  const char *act1Ic = inSearch ? "aj_search" : "aj_smartphone";
  int act1Foc = (hub2Mp.focoArea == HUB2_MP_AREA_INSPETOR && hub2Mp.inspFoco == 1);
  float w1 = largura(bEst, act1Lbl) + 72.0f;
  GfxRect r1 = {bx, actY, w1, 54.0f};
  ponteiro_alvo(r1.x, r1.y, r1.w, r1.h, hub2MpPtrFocus, hub2MpPtrClick, HUB2_MP_AREA_INSPETOR, 1);
  const float act1F = foco_vivo(&hub2MpFoco, HUB2_MP_F_ACT1, act1Foc);
  antes = hubItemIni(r1, &hub2MpFoco, HUB2_MP_F_ACT1, act1Foc, NV_FOCUS_SCALE);
  hubFocusSurface(r1, NV_R_PILL, act1F, alpha, !focoBloq);
  gfx_icone((GfxRect){r1.x + 18.0f, r1.y + 16.0f, 22.0f, 22.0f}, act1Ic,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha * anim_mistura(0.85f, 1.0f, act1F));
  hubTxtBruta(bEst, act1Lbl, r1.x + 48.0f, r1.y + 14.0f, w1 - 58.0f,
              NV_C_TEXT_PRIMARY, alpha * anim_mistura(0.90f, 1.0f, act1F), 0);
  gfx_transforma_por(antes);

  /* Dicas de tecla no rodape do inspetor. */
  if (!hubPerguntaOpen) {
    if (mp->disabled) {
      if (hub2Mp.focoLinha + 1 < hub2Mp.filtro.nFiltrados) {
        const char *k[] = {"▼", "Voltar"};
        const char *l[] = {"Próximo add-on", "Add-ons e serviços"};
        plrui_dicas(k, l, 2, rx, 952.0f, 0, alpha);
      } else {
        const char *k[] = {"▲", "Voltar"};
        const char *l[] = {"Add-ons", "Add-ons e serviços"};
        plrui_dicas(k, l, 2, rx, 952.0f, 0, alpha);
      }
    } else if (inSearch) {
      const char *k[] = {"OK", "▲", "Voltar"};
      const char *l[] = {ro ? "Abrir" : "Adicionar", "Campo de busca", "Limpar busca"};
      plrui_dicas(k, l, 3, rx, 952.0f, 0, alpha);
    } else {
      const char *k[] = {"OK", "◀ ▶", "Voltar"};
      const char *l[] = {(inDraft || ro) ? "Abrir" : "Adicionar", "Categorias", "Add-ons e serviços"};
      plrui_dicas(k, l, 3, rx, 952.0f, 0, alpha);
    }
  }
}

static void hub2MpDesenhar(Uint32 agora) {
  (void)agora;
  if (!hub2Mp.ativo) return;
  secMoldura();

  float skelA = hub2Mp.shotForceLoading ? 1.0f : hubSkeletonAlfaEsqueleto(&hub2Mp.skelAnim);
  float contA = hub2Mp.shotForceLoading ? 0.0f : hubSkeletonAlfaConteudo(&hub2Mp.skelAnim);

  if (skelA > 0.002f) {
    hub2MpDesenharEsqueleto(skelA);
  }
  if (contA > 0.002f) {
    if (hub2Mp.erroCarga || hub2Mp.shotForceError) {
      hub2MpDesenharErro(contA);
    } else {
      hub2MpDesenharConteudo(contA);
    }
  }
}

/* ============================================================================
 * 3. Checklist de Recursos & Tipos de Midia (HR-01..04, MV-03)
 * ============================================================================ */

#define HUB2_RES_TOTAL_ROWS      9
#define HUB2_RES_TOG_ENABLED_ID  100u
#define HUB2_RES_TOG_RES_BASE    1u
#define HUB2_RES_TOG_TYPE_BASE   10u

typedef struct {
  int ativo;
  int addonIdx;
  int totalAddons;
  int presetAtivo;
  char presetType[48];
  char presetName[64];
  char statusVersao[40];
  char statusHora[16];
  int ultimoStatusHttp;
  HubChecklistEstado check;
  HubToggleAnim toggleAnim;
  HubRepeatThrottle repeat;
  int focoLinha;      /* 0=Ativado, 1..5=Recursos (stream..addon_catalog), 6..8=Tipos (movie..anime) */
  int focoTipo;       /* 0=Ativado/Recursos, 1=Tipos de midia, 2=Acao no inspetor */
  int avisoTrava;     /* 1 quando tentou desligar ultimo recurso ligado (HR-02) */
  int avisoTravaTipo; /* 1 quando tentou desligar ultimo tipo de midia ligado */
  int retornoFoco;
  int abrirRevisar;
  unsigned kickerPrevLigados;
  unsigned kickerPrevDisponiveis;
  float scrollY;
  float scrollVel;
} HubResUiEstado;

static HubResUiEstado hub2Res;

static int hub2ResCarregarArraysDraft(int addonIdx, int *hasResArr, int *hasTypesArr) {
  if (hasResArr) *hasResArr = 0;
  if (hasTypesArr) *hasTypesArr = 0;
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;
  AioJsonArena a;
  AioJsonDoc d;
  size_t cap = hubChecklistArenaCap(len);
  if (cap < 256u * 1024u) cap = 256u * 1024u;
  if (!aiojson_arena_init(&a, cap)) return 0;
  int ok = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    char pRes[96], pTyp[96];
    snprintf(pRes, sizeof pRes, "presets.%d.options.resources", addonIdx);
    snprintf(pTyp, sizeof pTyp, "presets.%d.options.mediaTypes", addonIdx);
    const AioJsonNode *nr = aiojson_path(d.root, pRes);
    const AioJsonNode *nt = aiojson_path(d.root, pTyp);
    const char *raw = NULL;
    size_t rawLen = 0;
    if (nr && nr->type == AIOJSON_ARRAY && aiojson_node_raw(&d, nr, &raw, &rawLen)) {
      if (hubChecklistCarregarRecursosJson(&hub2Res.check, raw, rawLen) && hasResArr) *hasResArr = 1;
    }
    if (nt && nt->type == AIOJSON_ARRAY && aiojson_node_raw(&d, nt, &raw, &rawLen)) {
      if (hubChecklistCarregarTiposJson(&hub2Res.check, raw, rawLen) && hasTypesArr) *hasTypesArr = 1;
    }
    ok = 1;
  }
  aiojson_arena_free(&a);
  return ok;
}

static int hub2ResAplicarMaskNoDraft(int addonIdx, int isTipos, unsigned targetMask) {
  if (!editState.r0Json) return 1;
  size_t len = 0u;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;

  AioJsonArena a;
  AioJsonDoc d;
  size_t cap = hubChecklistArenaCap(len);
  if (cap < 256u * 1024u) cap = 256u * 1024u;
  if (!aiojson_arena_init(&a, cap)) return 0;

  char path[96];
  snprintf(path, sizeof path,
           isTipos ? "presets.%d.options.mediaTypes" : "presets.%d.options.resources",
           addonIdx);

  const char *origRaw = NULL;
  size_t origRawLen = 0u;
  int parseOk = (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root != NULL);
  if (!parseOk) {
    aiojson_arena_free(&a);
    return 0;
  }

  const AioJsonNode *node = aiojson_path(d.root, path);
  if (node) {
    /* Refuse mutation if existing JSON node is malformed/non-array (lossless safety). */
    if (node->type != AIOJSON_ARRAY || !aiojson_node_raw(&d, node, &origRaw, &origRawLen)) {
      aiojson_arena_free(&a);
      return 0;
    }
  }

  char *patched = NULL;
  size_t patchedLen = 0u;
  int ok = hubChecklistPatchJsonArray(origRaw, origRawLen, targetMask, isTipos, &patched, &patchedLen);
  aiojson_arena_free(&a);
  if (!ok || !patched || patchedLen == 0u) {
    free(patched);
    return 0;
  }

  int saved = editSetRawPath(path, patched);
  free(patched);
  return saved;
}

static void hub2ResSincronizarToggles(void) {
  /* Reset anim slots so every toggle settles at its exact mask state and kickerAlfa == 1.0f. */
  hubToggleAnimReset(&hub2Res.toggleAnim);
  hubToggleSync(&hub2Res.toggleAnim, HUB2_RES_TOG_ENABLED_ID, hub2Res.presetAtivo);
  for (unsigned i = 0; i < HUB_RES_COUNT; i++) {
    hubToggleSync(&hub2Res.toggleAnim, HUB2_RES_TOG_RES_BASE + i,
                  (hub2Res.check.ativosMask & (1u << i)) != 0u);
  }
  for (unsigned i = 0; i < HUB_MTYPE_COUNT; i++) {
    hubToggleSync(&hub2Res.toggleAnim, HUB2_RES_TOG_TYPE_BASE + i,
                  (hub2Res.check.tiposAtivosMask & (1u << i)) != 0u);
  }
  hub2Res.kickerPrevLigados = hubChecklistContarLigados(&hub2Res.check);
  hub2Res.kickerPrevDisponiveis = hubChecklistContarDisponiveis(&hub2Res.check);
  hubToggleNotificarContagem(&hub2Res.toggleAnim, (int)hub2Res.kickerPrevLigados);
}

static void hub2ResSincronizarPreset(const AioMarketplacePreset *mp) {
  unsigned prevLig = hubChecklistContarLigados(&hub2Res.check);
  unsigned prevDisp = hubChecklistContarDisponiveis(&hub2Res.check);
  /* HR-04: nunca apaga opcoes ja ligadas ao sincronizar suporte. */
  hubChecklistAplicarPreset(&hub2Res.check, mp);
  if (editState.statusCat && editState.statusCat->loaded && editState.statusCat->version[0]) {
    snprintf(hub2Res.statusVersao, sizeof hub2Res.statusVersao, "%s", editState.statusCat->version);
  }
  hub2Res.kickerPrevLigados = prevLig;
  hub2Res.kickerPrevDisponiveis = prevDisp;
  hubToggleNotificarContagem(&hub2Res.toggleAnim, (int)hubChecklistContarLigados(&hub2Res.check));
}

static void hub2ResAbrir(int addonIdx, int retornoFoco, Uint32 agora) {
  (void)agora;
  memset(&hub2Res, 0, sizeof hub2Res);
  hub2Res.ativo = 1;
  hub2Res.addonIdx = addonIdx < 0 ? 0 : addonIdx;
  hub2Res.retornoFoco = retornoFoco;
  hub2Res.focoLinha = 1;
  hub2Res.focoTipo = 0;
  hubChecklistReset(&hub2Res.check);
  hubToggleAnimReset(&hub2Res.toggleAnim);
  hubRepeatReset(&hub2Res.repeat);

  EditPresetInfo prs[AIO_MARKETPLACE_MAX];
  int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
  hub2Res.totalAddons = pn;
  if (pn > 0) {
    if (hub2Res.addonIdx >= pn) hub2Res.addonIdx = pn - 1;
    const EditPresetInfo *pr = &prs[hub2Res.addonIdx];
    hub2Res.presetAtivo = pr->enabled;
    snprintf(hub2Res.presetType, sizeof hub2Res.presetType, "%s", pr->type);
    snprintf(hub2Res.presetName, sizeof hub2Res.presetName, "%s",
             pr->name[0] ? pr->name : (pr->type[0] ? pr->type : "Add-on"));
  } else {
    hub2Res.presetAtivo = 1;
    snprintf(hub2Res.presetName, sizeof hub2Res.presetName, "%s", "Add-on");
  }

  const AioMarketplacePreset *mp = NULL;
  if (hub2Res.presetType[0] && editState.statusCat && editState.statusCat->loaded) {
    int mpi = findStatusPreset(hub2Res.presetType);
    if (mpi >= 0) mp = &editState.statusCat->presets[mpi];
  }
  if (mp && mp->name[0] &&
      (!hub2Res.presetName[0] || !strcmp(hub2Res.presetName, hub2Res.presetType))) {
    snprintf(hub2Res.presetName, sizeof hub2Res.presetName, "%s", mp->name);
  } else if (hub2Res.presetName[0] >= 'a' && hub2Res.presetName[0] <= 'z') {
    hub2Res.presetName[0] = (char)(hub2Res.presetName[0] - 'a' + 'A');
  }
  hubChecklistAplicarPreset(&hub2Res.check, mp);

  int hasResArr = 0, hasTypesArr = 0;
  (void)hub2ResCarregarArraysDraft(hub2Res.addonIdx, &hasResArr, &hasTypesArr);
  if (!hasResArr || (hub2Res.check.ativosMask == 0u && hub2Res.check.nDesconhecidosTotal == 0)) {
    if (hub2Res.check.suporteConfirmado && hub2Res.check.suporteMask != 0u) {
      hub2Res.check.ativosMask = hub2Res.check.suporteMask;
    } else {
      hub2Res.check.ativosMask = 1u << HUB_RES_STREAM;
    }
  }
  if (!hasTypesArr || (hub2Res.check.tiposAtivosMask == 0u && hub2Res.check.nTiposDesconhecidosTotal == 0)) {
    hub2Res.check.tiposAtivosMask = HUB_MTYPE_ALL_MASK;
  }

  hub2Res.ultimoStatusHttp = snap.http[1];
  if (editState.statusCat && editState.statusCat->version[0]) {
    snprintf(hub2Res.statusVersao, sizeof hub2Res.statusVersao, "%s", editState.statusCat->version);
  } else if (snap.versaoInstancia[0]) {
    snprintf(hub2Res.statusVersao, sizeof hub2Res.statusVersao, "%s", snap.versaoInstancia);
  } else if (snap.versao[0]) {
    snprintf(hub2Res.statusVersao, sizeof hub2Res.statusVersao, "%s", snap.versao);
  }
  {
    char init[8];
    hubClockAvatarGet(hub2Res.statusHora, sizeof hub2Res.statusHora, init, sizeof init);
  }
  hub2ResSincronizarToggles();
}

static void hub2ResFechar(void) {
  hubRepeatReset(&hub2Res.repeat);
  hub2Res.ativo = 0;
}

static int hub2ResAtivo(void) {
  return hub2Res.ativo;
}

static void hub2ResFocarTipos(void) {
  if (!hub2Res.ativo) return;
  hub2Res.focoLinha = 1 + HUB_RES_COUNT;
  hub2Res.focoTipo = 1;
}

static int hub2ResTemAcaoInspetor(void) {
  if (!hub2Res.check.suporteConfirmado) return 1; /* HR-04: Tentar novamente */
  if (editPendingCount() > 0 && !hubReadOnlyWgt()) return 1; /* HR-01: Revisar e aplicar */
  return 0;
}

static int hub2ResAlternarLinha(int linha, Uint32 agora) {
  int ro = hubReadOnlyWgt();
  if (linha == 0) {
    if (ro) {
      hubToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, agora);
      return 1;
    }
    char path[96];
    snprintf(path, sizeof path, "presets.%d.enabled", hub2Res.addonIdx);
    if (editState.r0Json) {
      if (editToggleBool(path)) {
        hub2Res.presetAtivo = editReadBool(path, !hub2Res.presetAtivo);
      }
    } else {
      hub2Res.presetAtivo = !hub2Res.presetAtivo;
    }
    hubToggleDefinir(&hub2Res.toggleAnim, HUB2_RES_TOG_ENABLED_ID, hub2Res.presetAtivo);
    hub2Res.avisoTrava = 0;
    hub2Res.avisoTravaTipo = 0;
    return 1;
  }

  if (linha >= 1 && linha <= HUB_RES_COUNT) {
    unsigned idx = (unsigned)(linha - 1);
    unsigned maskAntes = hub2Res.check.ativosMask;
    unsigned prevLig = hubChecklistContarLigados(&hub2Res.check);
    unsigned prevDisp = hubChecklistContarDisponiveis(&hub2Res.check);
    HubChecklistRes r = hubChecklistAlternarRecurso(&hub2Res.check, idx, ro);
    if (r == HUB_CHECK_SOMENTE_LEITURA) {
      hubToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, agora);
      return 1;
    }
    if (r == HUB_CHECK_NAO_SUPORTADO) {
      /* HR-03: bloqueado no handler; inspetor explica incompatibilidade. */
      return 1;
    }
    if (r == HUB_CHECK_ULTIMO) {
      /* HR-02: ultimo recurso ligado travado + tremor +-4 px (0 em reduzido) + aviso. */
      hubToggleTremer(&hub2Res.toggleAnim, HUB2_RES_TOG_RES_BASE + idx, hubReduzido());
      hub2Res.avisoTrava = 1;
      return 1;
    }
    if (r == HUB_CHECK_ALTERADO) {
      if (!hub2ResAplicarMaskNoDraft(hub2Res.addonIdx, 0, hub2Res.check.ativosMask)) {
        hub2Res.check.ativosMask = maskAntes;
        return 1;
      }
      hub2Res.avisoTrava = 0;
      hubToggleDefinir(&hub2Res.toggleAnim, HUB2_RES_TOG_RES_BASE + idx,
                       (hub2Res.check.ativosMask & (1u << idx)) != 0u);
      /* HR-01: reconta ativos no mesmo evento com crossfade 120 ms no kicker. */
      hub2Res.kickerPrevLigados = prevLig;
      hub2Res.kickerPrevDisponiveis = prevDisp;
      hubToggleNotificarContagem(&hub2Res.toggleAnim, (int)hubChecklistContarLigados(&hub2Res.check));
      return 1;
    }
    return 1;
  }

  if (linha >= 1 + HUB_RES_COUNT && linha < HUB2_RES_TOTAL_ROWS) {
    unsigned tidx = (unsigned)(linha - (1 + HUB_RES_COUNT));
    unsigned maskAntes = hub2Res.check.tiposAtivosMask;
    HubChecklistRes r = hubChecklistAlternarTipo(&hub2Res.check, tidx, ro);
    if (r == HUB_CHECK_SOMENTE_LEITURA) {
      hubToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, agora);
      return 1;
    }
    if (r == HUB_CHECK_ULTIMO) {
      hubToggleTremer(&hub2Res.toggleAnim, HUB2_RES_TOG_TYPE_BASE + tidx, hubReduzido());
      hub2Res.avisoTravaTipo = 1;
      return 1;
    }
    if (r == HUB_CHECK_ALTERADO) {
      if (!hub2ResAplicarMaskNoDraft(hub2Res.addonIdx, 1, hub2Res.check.tiposAtivosMask)) {
        hub2Res.check.tiposAtivosMask = maskAntes;
        return 1;
      }
      hub2Res.avisoTravaTipo = 0;
      hubToggleDefinir(&hub2Res.toggleAnim, HUB2_RES_TOG_TYPE_BASE + tidx,
                       (hub2Res.check.tiposAtivosMask & (1u << tidx)) != 0u);
      return 1;
    }
    return 1;
  }
  return 0;
}

static void hub2ResExecutarAcaoInspetor(void) {
  if (!hub2Res.check.suporteConfirmado) {
    /* HR-04: tentar recarregar /api/v1/status sem apagar opcoes. */
    if (!ocupado && !pendente
#ifdef NV_SHOT_HOOKS
        && !hubShotId
#endif
    ) {
      geracao++;
      atualizarRede(0);
    }
    return;
  }
  if (editPendingCount() > 0 && !hubReadOnlyWgt()) {
    hub2Res.abrirRevisar = 1;
    hub2ResFechar();
    mudar(REVISAR);
  }
}

static int hub2ResEvento(const SDL_Event *e, Uint32 agora) {
  if (!hub2Res.ativo || !e) return 0;
  if (teclado_aberto()) return 0;
  if (e->type != SDL_KEYDOWN) return 0;

  SDL_Keycode k = e->key.keysym.sym;
  int repeat = e->key.repeat != 0;

  if (nv_tecla_voltar(e)) {
    if (hub2Res.focoTipo == 2) {
      hub2Res.focoTipo = (hub2Res.focoLinha >= 1 + HUB_RES_COUNT) ? 1 : 0;
      return 1;
    }
    hub2ResFechar();
    return 1;
  }

  HubDir dir = k == SDLK_UP ? HUB_DIR_UP
             : k == SDLK_DOWN ? HUB_DIR_DOWN
             : k == SDLK_LEFT ? HUB_DIR_LEFT
             : k == SDLK_RIGHT ? HUB_DIR_RIGHT
             : HUB_DIR_NONE;
  if (dir != HUB_DIR_NONE) {
    if (!hubRepeatPermitir(&hub2Res.repeat, dir, agora, repeat)) return 1;
  } else if (!repeat) {
    hubRepeatReset(&hub2Res.repeat);
  }

  int okKey = (k == SDLK_RETURN || k == SDLK_KP_ENTER);
  if (okKey && repeat) return 1;

  if (hub2Res.focoTipo == 2) {
    if (dir == HUB_DIR_LEFT) {
      hub2Res.focoTipo = (hub2Res.focoLinha >= 1 + HUB_RES_COUNT) ? 1 : 0;
    } else if (okKey) {
      hub2ResExecutarAcaoInspetor();
    }
    return 1;
  }

  if (dir == HUB_DIR_UP) {
    if (hub2Res.focoLinha > 0) {
      hub2Res.focoLinha--;
      hub2Res.focoTipo = (hub2Res.focoLinha >= 1 + HUB_RES_COUNT) ? 1 : 0;
      hub2Res.avisoTrava = 0;
      hub2Res.avisoTravaTipo = 0;
    }
  } else if (dir == HUB_DIR_DOWN) {
    if (hub2Res.focoLinha + 1 < HUB2_RES_TOTAL_ROWS) {
      hub2Res.focoLinha++;
      hub2Res.focoTipo = (hub2Res.focoLinha >= 1 + HUB_RES_COUNT) ? 1 : 0;
      hub2Res.avisoTrava = 0;
      hub2Res.avisoTravaTipo = 0;
    }
  } else if (dir == HUB_DIR_RIGHT) {
    if (hub2ResTemAcaoInspetor()) {
      hub2Res.focoTipo = 2;
    }
  } else if (okKey) {
    (void)hub2ResAlternarLinha(hub2Res.focoLinha, agora);
  }
  return 1;
}

static void hub2ResAtualizar(float dt, Uint32 agora) {
  (void)agora;
  if (!hub2Res.ativo) return;
  float sdt = hubDtSanitizar(dt);
  int red = hubReduzido();
  hubToggleAtualizar(&hub2Res.toggleAnim, sdt, red);

  /* Se /api/v1/status chegou depois de abrir em HR-04, atualiza suporte sem apagar selecoes. */
  if (!hub2Res.check.suporteConfirmado && hub2Res.presetType[0] &&
      editState.statusCat && editState.statusCat->loaded) {
    int mpi = findStatusPreset(hub2Res.presetType);
    if (mpi >= 0 && editState.statusCat->presets[mpi].hasSupportedResources) {
      hub2ResSincronizarPreset(&editState.statusCat->presets[mpi]);
    }
  }

  if (red) {
    hub2Res.scrollY = 0.0f;
    hub2Res.scrollVel = 0.0f;
  } else {
    hub2Res.scrollY = anim_mola2(&hub2Res.scrollVel, hub2Res.scrollY, 0.0f, sdt, NV_MOLA2_SCROLL);
  }
}

static void hub2ResPtrFocus(int linha, int tipo) {
  if (!hub2Res.ativo) return;
  if (tipo == 2) {
    hub2Res.focoTipo = 2;
    return;
  }
  if (linha >= 0 && linha < HUB2_RES_TOTAL_ROWS) {
    hub2Res.focoLinha = linha;
    hub2Res.focoTipo = (linha >= 1 + HUB_RES_COUNT) ? 1 : 0;
    hub2Res.avisoTrava = 0;
    hub2Res.avisoTravaTipo = 0;
  }
}

static void hub2ResPtrClick(int linha, int tipo) {
  if (!hub2Res.ativo) return;
  hub2ResPtrFocus(linha, tipo);
  if (tipo == 2) {
    hub2ResExecutarAcaoInspetor();
    return;
  }
  (void)hub2ResAlternarLinha(linha, SDL_GetTicks());
}

static const char *hub2ResTituloRecurso(unsigned i) {
  static const char *const kTit[HUB_RES_COUNT] = {
    "Stream", "Meta", "Catalog", "Subtitles", "Addon Catalog"
  };
  return i < HUB_RES_COUNT ? kTit[i] : "";
}

static const char *hub2ResIconeRecurso(unsigned i) {
  static const char *const kIc[HUB_RES_COUNT] = {
    "aj_play", "aj_info", "aj_library", "aj_captions", "aj_puzzle"
  };
  return i < HUB_RES_COUNT ? kIc[i] : "aj_puzzle";
}

static const char *hub2ResDescRecurso(unsigned i) {
  static const char *const kDesc[HUB_RES_COUNT] = {
    "Fontes de vídeo para tocar",
    "Ficha do título: pôster, sinopse, elenco",
    "Fileiras de títulos na Home",
    "Legendas para os vídeos",
    "Lista de outros add-ons"
  };
  return i < HUB_RES_COUNT ? i18n(kDesc[i]) : "";
}

static void hub2ResDesenhar(Uint32 agora) {
  (void)agora;
  if (!hub2Res.ativo) return;
  secMoldura();

  float lx = HUB_LIST_X + 36.0f;
  float lw = HUB_LIST_W - 72.0f;
  float rx = HUB_INSP_X + 36.0f;
  float rw = HUB_INSP_W - 72.0f;
  float rowX = HUB_LIST_X + 18.0f;
  float rowW = HUB_LIST_W - 36.0f;
  int ro = hubReadOnlyWgt();
  int ringOk = !hubPerguntaOpen;

  /* Cabecalho Ilha 2: nome do preset + posicao no rascunho. */
  hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT),
              hub2Res.presetName, lx, 148.0f, lw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  char posSub[128];
  int tot = hub2Res.totalAddons > 0 ? hub2Res.totalAddons : 1;
  snprintf(posSub, sizeof posSub, i18n("Add-on do rascunho · posição %d de %d"),
           hub2Res.addonIdx + 1, tot);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
              posSub, lx, 198.0f, lw, NV_C_GLASS_MUT, 1.0f, 0);

  unsigned ligados = hubChecklistContarLigados(&hub2Res.check);
  unsigned disponiveis = hubChecklistContarDisponiveis(&hub2Res.check);
  unsigned tiposLigados = hubContarBits(hub2Res.check.tiposAtivosMask, HUB_MTYPE_COUNT);

  /* Linha 0: Ativado (rTBUI). */
  float y = 232.0f;
  {
    GfxRect rr = {rowX, y, rowW, 64.0f};
    int foc = (hub2Res.focoTipo != 2 && hub2Res.focoLinha == 0);
    GfxTransforma antes = hubItemIni(rr, &hub2ResFoco, 0, foc, 1.0f);
    hubFocusSurface(rr, NV_R_CARD, foco_vivo(&hub2ResFoco, 0, foc), 1.0f, ringOk);
    disco("aj_power", rr.x + 16.0f, rr.y + 10.0f, 44.0f);
    hubTxt(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Ativado"),
           rr.x + 76.0f, rr.y + 8.0f, rowW - 176.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
           i18n("Usado nas buscas desta configuração"),
           rr.x + 76.0f, rr.y + 36.0f, rowW - 176.0f, NV_C_GLASS_MUT, 1.0f, 0);
    hubToggleDesenhar(&hub2Res.toggleAnim, HUB2_RES_TOG_ENABLED_ID,
                      rr.x + rr.w - HUB_TOGGLE_W - 18.0f, rr.y + (rr.h - HUB_TOGGLE_H) * 0.5f,
                      hub2Res.presetAtivo, ro, 0, 1.0f);
    gfx_transforma_por(antes);
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub2ResPtrFocus, hub2ResPtrClick, 0, 0);
    y += 74.0f;
  }

  /* Grupo RECURSOS + kicker com crossfade 120 ms (MV-03 / HR-01). */
  hubTxt(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), i18n("RECURSOS"),
         rowX + 18.0f, y, rowW - 220.0f, NV_C_TEXT_DIM, 1.0f, 0);
  {
    float kAlfa = hubToggleKickerAlfa(&hub2Res.toggleAnim);
    TxtEstilo kEst = hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT);
    if (kAlfa < 0.998f && hub2Res.kickerPrevDisponiveis > 0u &&
        (hub2Res.kickerPrevLigados != ligados || hub2Res.kickerPrevDisponiveis != disponiveis)) {
      char kPrev[64];
      snprintf(kPrev, sizeof kPrev,
               hub2Res.kickerPrevLigados == 1u ? i18n("%d de %d ligado") : i18n("%d de %d ligados"),
               (int)hub2Res.kickerPrevLigados, (int)hub2Res.kickerPrevDisponiveis);
      hubTxtBruta(kEst, kPrev, rowX + rowW - 18.0f, y - 2.0f, 200.0f,
                  NV_C_TEXT_DIM, 1.0f - kAlfa, 1);
    }
    char kCnt[64];
    snprintf(kCnt, sizeof kCnt,
             ligados == 1u ? i18n("%d de %d ligado") : i18n("%d de %d ligados"),
             (int)ligados, (int)disponiveis);
    hubTxtBruta(kEst, kCnt, rowX + rowW - 18.0f, y - 2.0f, 200.0f,
                NV_C_TEXT_DIM, kAlfa, 1);
  }
  y += 28.0f;

  /* 5 recursos: stream, meta, catalog, subtitles, addon_catalog. */
  for (unsigned i = 0; i < HUB_RES_COUNT; i++) {
    int rowIdx = (int)(1u + i);
    int sup = hubChecklistRecursoSuportado(&hub2Res.check, i);
    int on = (hub2Res.check.ativosMask & (1u << i)) != 0u;
    int isUltimo = on && (ligados <= 1u);
    int foc = (hub2Res.focoTipo != 2 && hub2Res.focoLinha == rowIdx);
    GfxRect rr = {rowX, y, rowW, 62.0f};
    GfxTransforma antes = hubItemIni(rr, &hub2ResFoco, rowIdx, foc, 1.0f);
    hubFocusSurface(rr, NV_R_CARD, foco_vivo(&hub2ResFoco, rowIdx, foc), 1.0f, ringOk);

    float rowA = sup ? 1.0f : 0.45f;
    hubCor((GfxRect){rr.x + 16.0f, rr.y + 9.0f, 44.0f, 44.0f}, NV_R_COMPACT, hubKeyTok(), rowA);
    gfx_icone((GfxRect){rr.x + 27.0f, rr.y + 20.0f, 22.0f, 22.0f}, hub2ResIconeRecurso(i),
              GFX_TOK_RGB(NV_C_GLASS_FG), rowA * 0.90f);

    float rightReserve = sup ? (HUB_TOGGLE_W + 36.0f) : 168.0f;
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), hub2ResTituloRecurso(i),
                rr.x + 76.0f, rr.y + 7.0f, rowW - 84.0f - rightReserve,
                sup ? NV_C_TEXT_PRIMARY : NV_C_TEXT_DIM, rowA, 0);

    char subBuf[160];
    if (!sup) {
      snprintf(subBuf, sizeof subBuf, i18n("O %s não declara este recurso"), hub2Res.presetName);
    } else if (!hub2Res.check.suporteConfirmado) {
      snprintf(subBuf, sizeof subBuf, i18n("%s · suporte não confirmado"), hub2ResDescRecurso(i));
    } else {
      snprintf(subBuf, sizeof subBuf, "%s", hub2ResDescRecurso(i));
    }
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), subBuf,
                rr.x + 76.0f, rr.y + 35.0f, rowW - 84.0f - rightReserve,
                NV_C_GLASS_MUT, rowA, 0);

    if (sup) {
      hubToggleDesenhar(&hub2Res.toggleAnim, HUB2_RES_TOG_RES_BASE + i,
                        rr.x + rr.w - HUB_TOGGLE_W - 18.0f, rr.y + (rr.h - HUB_TOGGLE_H) * 0.5f,
                        on, isUltimo || ro, 0, 1.0f);
    } else {
      hubTxt(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Não suportado"),
             rr.x + rr.w - 18.0f, rr.y + 21.0f, 150.0f, NV_C_TEXT_MUTED, 0.78f, 1);
    }
    gfx_transforma_por(antes);
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub2ResPtrFocus, hub2ResPtrClick, rowIdx, 0);
    y += 66.0f;
  }

  /* Grupo TIPOS DE MIDIA: Filme, Serie, Anime (rTBUI). */
  y += 10.0f;
  hubTxt(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), i18n("TIPOS DE MÍDIA"),
         rowX + 18.0f, y, rowW - 40.0f, NV_C_TEXT_DIM, 1.0f, 0);
  y += 28.0f;

  static const char *const kTypeIc[HUB_MTYPE_COUNT] = {"aj_film", "aj_tv", "aj_sparkles"};
  const char *kTypeLbl[HUB_MTYPE_COUNT] = {i18n("Filme"), i18n("Série"), i18n("Anime")};
  for (unsigned i = 0; i < HUB_MTYPE_COUNT; i++) {
    int rowIdx = (int)(1u + HUB_RES_COUNT + i);
    int on = (hub2Res.check.tiposAtivosMask & (1u << i)) != 0u;
    int isUltimo = on && (tiposLigados <= 1u);
    int foc = (hub2Res.focoTipo != 2 && hub2Res.focoLinha == rowIdx);
    GfxRect rr = {rowX, y, rowW, 56.0f};
    GfxTransforma antes = hubItemIni(rr, &hub2ResFoco, rowIdx, foc, 1.0f);
    hubFocusSurface(rr, NV_R_CARD, foco_vivo(&hub2ResFoco, rowIdx, foc), 1.0f, ringOk);

    disco(kTypeIc[i], rr.x + 16.0f, rr.y + 8.0f, 40.0f);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), kTypeLbl[i],
                rr.x + 72.0f, rr.y + 15.0f, rowW - 172.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubToggleDesenhar(&hub2Res.toggleAnim, HUB2_RES_TOG_TYPE_BASE + i,
                      rr.x + rr.w - HUB_TOGGLE_W - 18.0f, rr.y + (rr.h - HUB_TOGGLE_H) * 0.5f,
                      on, isUltimo || ro, 0, 1.0f);
    gfx_transforma_por(antes);
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub2ResPtrFocus, hub2ResPtrClick, rowIdx, 1);
    y += 60.0f;
  }

  /* ========================================================================
   * Ilha 3: Inspetor direito (HR-01 / HR-02 / HR-03 / HR-04)
   * ======================================================================== */
  int focoResIdx = (hub2Res.focoLinha >= 1 && hub2Res.focoLinha <= HUB_RES_COUNT)
                   ? (hub2Res.focoLinha - 1) : -1;
  int resSup = focoResIdx >= 0 ? hubChecklistRecursoSuportado(&hub2Res.check, (unsigned)focoResIdx) : 1;
  int resOn = focoResIdx >= 0 ? ((hub2Res.check.ativosMask & (1u << (unsigned)focoResIdx)) != 0u) : 0;
  int isHr02 = (focoResIdx >= 0 && resSup && resOn && ligados <= 1u) || hub2Res.avisoTrava;
  int isHr03 = (focoResIdx >= 0 && !resSup);
  int isHr04 = (!hub2Res.check.suporteConfirmado && !isHr03);

  char declStr[128], ligStr[128];
  hub2FormatarMaskRecursos(hub2Res.check.suporteMask, declStr, sizeof declStr);
  hub2FormatarMaskRecursos(hub2Res.check.ativosMask, ligStr, sizeof ligStr);

  if (isHr03) {
    /* HR-03: recurso nao declarado pelo add-on. */
    hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT),
                hub2ResTituloRecurso((unsigned)focoResIdx),
                rx, 152.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    char dBuf[256];
    snprintf(dBuf, sizeof dBuf,
             i18n("O %s não declara este recurso no manifesto. Ele aparece para você saber que existe, mas não pode ser ligado aqui."),
             hub2Res.presetName);
    float prevA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevA * 0.80f;
    float dh = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), dBuf, rx, 208.0f, rw, 28.0f, 4);
    gfx_opacidade_grupo = prevA;

    char manVal[96], lidoBuf[48];
    snprintf(lidoBuf, sizeof lidoBuf, i18n("lido às %s"),
             hub2Res.statusHora[0] ? hub2Res.statusHora : "--:--");
    if (hub2Res.statusVersao[0]) snprintf(manVal, sizeof manVal, "%s · %s", hub2Res.statusVersao, lidoBuf);
    else snprintf(manVal, sizeof manVal, "%s", lidoBuf);

    const char *fChaves[2] = {i18n("Declara"), i18n("Manifesto")};
    const char *fVals[2] = {declStr, manVal};
    (void)hub2FatosCaixaDesenhar(rx, 208.0f + dh + 24.0f, rw, fChaves, fVals, NULL, 2, 1.0f);

    if (!hubPerguntaOpen) {
      const char *k[] = {"▲ ▼", "Voltar"};
      const char *l[] = {"Recursos", "Configurar add-ons"};
      plrui_dicas(k, l, 2, rx, 952.0f, 0, 1.0f);
    }
    return;
  }

  if (isHr02) {
    /* HR-02: ultimo recurso ligado travado + aviso curto K3WVV. */
    const char *tit = focoResIdx >= 0 ? hub2ResTituloRecurso((unsigned)focoResIdx) : i18n("Recursos");
    hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), tit,
                rx, 152.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    float prevA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevA * 0.80f;
    float dh = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                           i18n("É o único recurso ligado. Ligue outro antes de desligar este; um add-on sem recursos não faz nada."),
                           rx, 208.0f, rw, 28.0f, 3);
    gfx_opacidade_grupo = prevA;

    float ay = 208.0f + dh + 22.0f;
    GfxRect warn = {rx, ay, rw, 56.0f};
    hubCardSurface(warn, NV_R_CARD, 1.0f);
    gfx_icone((GfxRect){warn.x + 18.0f, warn.y + 16.0f, 22.0f, 22.0f}, "aj_triangle-alert",
              hubR(NV_C_STATUS_YELLOW), hubG(NV_C_STATUS_YELLOW), hubB(NV_C_STATUS_YELLOW), 1.0f);
    hubTxt(hubPapel(NV_TXT_BODY_L_STRONG_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT),
           i18n("Pelo menos um recurso fica ligado."),
           warn.x + 52.0f, warn.y + 14.0f, rw - 72.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);

    const char *fChaves[2] = {i18n("Declara"), i18n("Ligados")};
    const char *fVals[2] = {hub2Res.check.suporteConfirmado ? declStr : i18n("Suporte aos recursos não confirmado."),
                            ligStr};
    (void)hub2FatosCaixaDesenhar(rx, ay + 74.0f, rw, fChaves, fVals, NULL, 2, 1.0f);

    if (!hubPerguntaOpen) {
      const char *k[] = {"▲ ▼", "Voltar"};
      const char *l[] = {"Recursos", "Configurar add-ons"};
      plrui_dicas(k, l, 2, rx, 952.0f, 0, 1.0f);
    }
    return;
  }

  if (isHr04) {
    /* HR-04: sem /api/v1/status — aviso + Tentar novamente; nunca apaga opcoes. */
    hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), i18n("Recursos"),
           rx, 152.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
    char dBuf[320];
    snprintf(dBuf, sizeof dBuf,
             i18n("A instância não respondeu /api/v1/status, então os cinco recursos aparecem. Ligar um que o %s não entrega não quebra nada: ele só fica sem resposta."),
             hub2Res.presetName);
    float prevA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevA * 0.80f;
    float dh = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), dBuf, rx, 208.0f, rw, 28.0f, 4);
    gfx_opacidade_grupo = prevA;

    float ay = 208.0f + dh + 22.0f;
    GfxRect warn = {rx, ay, rw, 64.0f};
    hubCardSurface(warn, NV_R_CARD, 1.0f);
    gfx_icone((GfxRect){warn.x + 18.0f, warn.y + 21.0f, 22.0f, 22.0f}, "aj_wifi-off",
              hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED), 1.0f);

    const char *retryLbl = i18n("Tentar novamente");
    TxtEstilo bEst = hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT);
    float rbw = largura(bEst, retryLbl) + 64.0f;
    GfxRect rbr = {warn.x + warn.w - rbw - 14.0f, warn.y + 10.0f, rbw, 44.0f};
    int rFoc = (hub2Res.focoTipo == 2);
    const float rf = foco_vivo(&hub2ResFoco, 100, rFoc);
    GfxTransforma antes = hubItemIni(rbr, &hub2ResFoco, 100, rFoc, NV_FOCUS_SCALE);
    hubCor(rbr, NV_R_PILL, hubChipTok(), 1.0f);
    hubFocusSurface(rbr, NV_R_PILL, rf, 1.0f, ringOk);
    gfx_icone((GfxRect){rbr.x + 16.0f, rbr.y + 12.0f, 20.0f, 20.0f}, "aj_rotate-cw",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f);
    hubTxtBruta(bEst, retryLbl, rbr.x + 44.0f, rbr.y + 10.0f, rbw - 52.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    gfx_transforma_por(antes);
    ponteiro_alvo(rbr.x, rbr.y, rbr.w, rbr.h, hub2ResPtrFocus, hub2ResPtrClick, 0, 2);

    hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
           i18n("Suporte aos recursos não confirmado."),
           warn.x + 50.0f, warn.y + 18.0f, warn.w - rbw - 78.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);

    char stVal[64];
    if (hub2Res.ultimoStatusHttp > 0) {
      snprintf(stVal, sizeof stVal, "HTTP %d%s%s", hub2Res.ultimoStatusHttp,
               hub2Res.statusHora[0] ? " · " : "", hub2Res.statusHora);
    } else {
      snprintf(stVal, sizeof stVal, "%s", i18n("A instância não respondeu."));
    }
    const char *fChaves[2] = {i18n("Último status"), i18n("Ligados")};
    const char *fVals[2] = {stVal, ligStr};
    (void)hub2FatosCaixaDesenhar(rx, ay + 82.0f, rw, fChaves, fVals, NULL, 2, 1.0f);

    if (!hubPerguntaOpen) {
      const char *k[] = {"OK", "▶", "Voltar"};
      const char *l[] = {rFoc ? "Tentar novamente" : "Ligar ou desligar",
                         "Tentar novamente", "Configurar add-ons"};
      plrui_dicas(k, l, 3, rx, 952.0f, 0, 1.0f);
    }
    return;
  }

  /* HR-01: inspetor padrao de recursos / tipos de midia. */
  const char *hdrTit = hub2Res.focoTipo == 1 ? i18n("Tipos de mídia")
                     : hub2Res.focoLinha == 0 ? i18n("Ativado")
                     : i18n("Recursos");
  hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), hdrTit,
              rx, 152.0f, rw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  {
    char dBuf[256];
    snprintf(dBuf, sizeof dBuf,
             i18n("Escolha o que o %s entrega ao Nuvio. A lista mostra só o que ele declara; o que não declara fica apagado."),
             hub2Res.presetName);
    float prevA = gfx_opacidade_grupo;
    gfx_opacidade_grupo = prevA * 0.80f;
    float dh = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), dBuf, rx, 208.0f, rw, 28.0f, 3);
    gfx_opacidade_grupo = prevA;

    int pend = editPendingCount();
    char pendVal[64];
    if (pend == 1) snprintf(pendVal, sizeof pendVal, i18n("%d alteração não aplicada"), pend);
    else if (pend > 1) snprintf(pendVal, sizeof pendVal, i18n("%d alterações não aplicadas"), pend);
    else snprintf(pendVal, sizeof pendVal, "%s", i18n("Nada pendente"));

    const char *fChaves[3] = {i18n("Declara"), i18n("Ligados"), i18n("Rascunho")};
    const char *fVals[3] = {declStr, ligStr, pendVal};
    float fy = 208.0f + dh + 24.0f;
    fy += hub2FatosCaixaDesenhar(rx, fy, rw, fChaves, fVals, NULL, 3, 1.0f) + 22.0f;

    if (ro) {
      GfxRect rbox = {rx, fy, rw, 52.0f};
      hubCardSurface(rbox, NV_R_CARD, 1.0f);
      gfx_icone((GfxRect){rbox.x + 18.0f, rbox.y + 15.0f, 22.0f, 22.0f}, "aj_lock",
                hubR(NV_C_STATUS_YELLOW), hubG(NV_C_STATUS_YELLOW), hubB(NV_C_STATUS_YELLOW), 1.0f);
      hubTxt(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Modo somente leitura (.wgt)"),
             rbox.x + 52.0f, rbox.y + 13.0f, rw - 72.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }

    if (pend > 0 && !ro) {
      char revTxt[96];
      snprintf(revTxt, sizeof revTxt, "%s  %d", i18n("Revisar e aplicar"), pend);
      TxtEstilo bEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
      float bw = largura(bEst, revTxt) + 74.0f;
      GfxRect rbr = {rx, 856.0f, bw, 52.0f};
      int rFoc = (hub2Res.focoTipo == 2);
      const float rf = foco_vivo(&hub2ResFoco, 100, rFoc);
      GfxTransforma antes = hubItemIni(rbr, &hub2ResFoco, 100, rFoc, NV_FOCUS_SCALE);
      hubFocusSurface(rbr, NV_R_PILL, rf, 1.0f, ringOk);
      gfx_icone((GfxRect){rbr.x + 18.0f, rbr.y + 15.0f, 22.0f, 22.0f}, "aj_list",
                GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.85f + 0.15f * rf);
      hubTxtBruta(bEst, revTxt, rbr.x + 48.0f, rbr.y + 13.0f, bw - 60.0f,
                  NV_C_TEXT_PRIMARY, 0.90f + 0.10f * rf, 0);
      gfx_transforma_por(antes);
      ponteiro_alvo(rbr.x, rbr.y, rbr.w, rbr.h, hub2ResPtrFocus, hub2ResPtrClick, 0, 2);
    }
  }

  if (!hubPerguntaOpen) {
    const char *k[] = {"OK", "▲ ▼", "Voltar"};
    const char *l[] = {hub2Res.focoTipo == 2 ? "Revisar e aplicar" : "Ligar ou desligar",
                       "Recursos", "Configurar add-ons"};
    plrui_dicas(k, l, 3, rx, 952.0f, 0, 1.0f);
  }
}
