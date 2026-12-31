/* Hub AIOStreams na TV — Onda 1B (HUB-3):
 *   1. Picker Rádio (>10 opções) & Multi-select (HS-01..04)
 *   2. Servidores NNTP: lista ordenável, editor, vazio, remoção 2 passos (HS-05..08)
 *   3. Failover & Proxy unificados com bloqueio proxy.forced (HF-01..02)
 *   4. Saúde do Usenet com animação MV-06 e espera real HTTP 429 (HF-03..06)
 *
 * Incluído por src/aiostreamsui.c (Onda 2) logo após aiostreamsui_hub2.inc.
 *
 * ============================================================================
 * RESUMO DAS ASSINATURAS (para integração limpa na Onda 2 e NV_SHOT_HOOKS)
 * ============================================================================
 *   Geral:
 *     static void hub3ResetTransientState(void);
 *
 *   Picker (HS-01..04):
 *     static int  hub3PickerAbrir(const char *dotPath, const char *contexto,
 *                                 const AioPresetOption *opt, int multi,
 *                                 const char *const *selecionados, int nSelecionados);
 *     static void hub3PickerFechar(void);
 *     static int  hub3PickerAberto(void);
 *     static int  hub3PickerEvento(const SDL_Event *e);
 *     static void hub3PickerAtualizar(float dt, Uint32 agora);
 *     static void hub3PickerDesenhar(Uint32 agora);
 *
 *   Servidores NNTP (HS-05..08):
 *     static int  hub3NntpAbrir(int svcIdx, const char *serversPath);
 *     static void hub3NntpFechar(void);
 *     static int  hub3NntpAberto(void);
 *     static int  hub3NntpEvento(const SDL_Event *e);
 *     static void hub3NntpAtualizar(float dt, Uint32 agora);
 *     static void hub3NntpDesenhar(Uint32 agora);
 *     static int  hub3NntpDesfazerRemocao(void);
 *
 *   Failover & Proxy (HF-01..02):
 *     static void hub3ProxyAbrir(void);
 *     static void hub3ProxyFechar(void);
 *     static int  hub3ProxyEvento(const SDL_Event *e);
 *     static void hub3ProxyAtualizar(float dt, Uint32 agora);
 *     static void hub3ProxyDesenhar(Uint32 agora);
 *
 *   Saúde do Usenet (HF-03..06, MV-06):
 *     static void hub3HealthAbrir(Uint32 agora);
 *     static void hub3HealthFechar(void);
 *     static int  hub3HealthEvento(const SDL_Event *e, Uint32 agora);
 *     static void hub3HealthAtualizar(float dt, Uint32 agora);
 *     static void hub3HealthDesenhar(Uint32 agora);
 *     static void hub3HealthNotificarResultado(int httpStatus, int retryAfterS, Uint32 agora);
 *
 *   Hooks de captura (#ifdef NV_SHOT_HOOKS):
 *     static void hub3ShotPicker(int spec, int focoRow, int focoAcao); // 1..4 = HS-01..04
 *     static void hub3ShotNntp(int spec);                              // 5..8 = HS-05..08
 *     static void hub3ShotProxy(int spec);                             // 1..2 = HF-01..02
 *     static void hub3ShotHealth(int spec, Uint32 agora);              // 3..6 = HF-03..06
 *
 * Nota de integração (Onda 2):
 *   - Os desenhos assumem secMoldura() já chamado por secoes() (com guarda defensiva).
 *   - Quando hub3PickerAberto(), hub3NntpAberto(), SUB_AV_PROXY ou SUB_SAUDE_TESTE
 *     estiver ativo, workspace() não deve sobrepor o título genérico da página pai
 *     em y=152/202, pois cada tela HUB-3 desenha seu cabeçalho próprio.
 */

#include "aiohub_mov.h"
#include "aiohub_regras.h"

#if defined(__GNUC__) || defined(__clang__)
#define HUB3_API static __attribute__((unused))
#else
#define HUB3_API static
#endif

/* Declarações antecipadas das entradas públicas de HUB-3 */
HUB3_API void hub3ResetTransientState(void);

HUB3_API int  hub3PickerAbrir(const char *dotPath, const char *contexto,
                              const AioPresetOption *opt, int multi,
                              const char *const *selecionados, int nSelecionados);
HUB3_API void hub3PickerFechar(void);
HUB3_API int  hub3PickerAberto(void);
HUB3_API int  hub3PickerEvento(const SDL_Event *e);
HUB3_API void hub3PickerAtualizar(float dt, Uint32 agora);
HUB3_API void hub3PickerDesenhar(Uint32 agora);

HUB3_API int  hub3NntpAbrir(int svcIdx, const char *serversPath);
HUB3_API void hub3NntpFechar(void);
HUB3_API int  hub3NntpAberto(void);
HUB3_API int  hub3NntpEvento(const SDL_Event *e);
HUB3_API void hub3NntpAtualizar(float dt, Uint32 agora);
HUB3_API void hub3NntpDesenhar(Uint32 agora);
HUB3_API int  hub3NntpDesfazerRemocao(void);

HUB3_API void hub3ProxyAbrir(void);
HUB3_API void hub3ProxyFechar(void);
HUB3_API int  hub3ProxyEvento(const SDL_Event *e);
HUB3_API void hub3ProxyAtualizar(float dt, Uint32 agora);
HUB3_API void hub3ProxyDesenhar(Uint32 agora);

HUB3_API void hub3HealthAbrir(Uint32 agora);
HUB3_API void hub3HealthFechar(void);
HUB3_API int  hub3HealthEvento(const SDL_Event *e, Uint32 agora);
HUB3_API void hub3HealthAtualizar(float dt, Uint32 agora);
HUB3_API void hub3HealthDesenhar(Uint32 agora);
HUB3_API void hub3HealthNotificarResultado(int httpStatus, int retryAfterS, Uint32 agora);

#ifdef NV_SHOT_HOOKS
HUB3_API void hub3ShotPicker(int spec, int focoRow, int focoAcao);
HUB3_API void hub3ShotNntp(int spec);
HUB3_API void hub3ShotProxy(int spec);
HUB3_API void hub3ShotHealth(int spec, Uint32 agora);
#endif

/* ============================================================================
 * 0. Helpers internos compartilhados (tokens NV_*, zero conflito com hub2/hub4)
 * ============================================================================ */

static const char HUB3_ALFA_NUM[] = "0123456789";

static int hub3IsOkKey(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER;
}

static HubDir hub3KeyToDir(SDL_Keycode k) {
  if (k == SDLK_UP) return HUB_DIR_UP;
  if (k == SDLK_DOWN) return HUB_DIR_DOWN;
  if (k == SDLK_LEFT) return HUB_DIR_LEFT;
  if (k == SDLK_RIGHT) return HUB_DIR_RIGHT;
  return HUB_DIR_NONE;
}

static void hub3EnsureFrame(void) {
  if (secLW <= 0.0f || secFW <= 0.0f) {
    secL = HUB_LIST_X;
    secLW = HUB_LIST_W;
    secFX = HUB_INSP_X;
    secFY = hubInspY = 152.0f;
    secFW = HUB_INSP_W;
  }
}

static void hub3ScrollKeepMargin(int focoIdx, int count, int vis, int *topTarget) {
  if (!topTarget) return;
  if (count <= vis || vis <= 0 || focoIdx < 0) {
    *topTarget = 0;
    return;
  }
  int t = *topTarget;
  if (focoIdx < t + 2) t = focoIdx - 2;
  if (focoIdx > t + vis - 3) t = focoIdx - (vis - 3);
  int maxTop = count - vis;
  if (t < 0) t = 0;
  if (t > maxTop) t = maxTop;
  *topTarget = t;
}

static void hub3AnimFocusArray(float *arr, int n, int activeIdx, float dt, int red) {
  if (!arr || n <= 0) return;
  for (int i = 0; i < n; i++) {
    float alvo = (i == activeIdx) ? 1.0f : 0.0f;
    if (red) arr[i] = alvo;
    else arr[i] = hubRampa(arr[i], alvo, dt, HUB_MOV_FOCUS_MS, 0);
  }
}

static float hub3FocusEase(float p, int red) {
  if (red) return hubMovClamp(p, 0.0f, 1.0f);
  return hubMovCubicFocus(p);
}

static void hub3FormatMsSpaced(int64_t ms, char *out, size_t cap) {
  if (!out || !cap) return;
  if (ms < 0) ms = 0;
  if (ms >= 1000) {
    snprintf(out, cap, "%lld %03lld ms", (long long)(ms / 1000), (long long)(ms % 1000));
  } else {
    snprintf(out, cap, "%lld ms", (long long)ms);
  }
}

static void hub3FormatHoraAtual(char *out, size_t cap) {
  if (!out || !cap) return;
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.clockText && hubShotCfg.clockText[0]) {
    snprintf(out, cap, "%s", hubShotCfg.clockText);
    return;
  }
#endif
  time_t now = time(NULL);
  struct tm clk;
  localtime_r(&now, &clk);
  strftime(out, cap, "%H:%M", &clk);
}

static void hub3FormatHoraFuturo(int deltaS, char *out, size_t cap) {
  if (!out || !cap) return;
  if (deltaS < 0) deltaS = 0;
#ifdef NV_SHOT_HOOKS
  if (hubShotId && hubShotCfg.clockText && hubShotCfg.clockText[0]) {
    int hh = 21, mm = 20;
    if (sscanf(hubShotCfg.clockText, "%d:%d", &hh, &mm) == 2) {
      int totalS = hh * 3600 + mm * 60 + deltaS;
      int h = (totalS / 3600) % 24;
      int m = (totalS / 60) % 60;
      int s = totalS % 60;
      snprintf(out, cap, "%02d:%02d:%02d", h, m, s);
      return;
    }
  }
#endif
  time_t fut = time(NULL) + (time_t)deltaS;
  struct tm clk;
  localtime_r(&fut, &clk);
  strftime(out, cap, "%H:%M:%S", &clk);
}

/* Neutral F09 rTBUI toggle (64x36 px, knob travels 26 px in 180 ms cubic / 120 ms reduced). */
static void hub3ToggleDesenhar(HubToggleAnim *anim, uint32_t id,
                               float x, float y, int ligado, int travado, float alpha) {
  int red = hubReduzido();
  if (anim) hubToggleSync(anim, id, ligado);
  float val = anim ? hubToggleValor(anim, id, ligado, red) : (ligado ? 1.0f : 0.0f);
  float knobDx = anim ? hubToggleKnobDx(anim, id, ligado, red)
                      : (ligado ? HUB_MOV_TOGGLE_TRAVEL_PX : 0.0f);
  float shakePx = anim ? hubToggleShakePx(anim, id, red) : 0.0f;

  float a = alpha * (travado ? 0.48f : 1.0f);
  float tx = x + shakePx;
  GfxRect track = { tx, y, 64.0f, 36.0f };
  hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n(ligado ? "Ligado" : "Desligado"),
              x - 16.0f, y + 5.0f, 150.0f, NV_C_GLASS_MUT, alpha, 1);
  hubCor(track, NV_R_PILL, hubKeyTok(), a);
  if (val > 0.002f) hubCor(track, NV_R_PILL, NV_C_TEXT_PRIMARY, val * a);
  hubToggleBotao(tx, y, red && anim ? val : -1.0f, knobDx, val, a);
}

typedef struct {
  const char *rotulo;
  const char *valor;
  unsigned valTok;
} Hub3FatoLinha;

static float hub3DesenharCaixaFatos(float x, float y, float w,
                                    const Hub3FatoLinha *linhas, int n, float alpha) {
  if (!linhas || n <= 0) return y;
  const float rowH = 38.0f;
  TxtEstilo lblEst = hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), valEst = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  for (int i = 0; i < n; i++) {
    float ry = y + (float)i * rowH;
    hubTxtBruta(lblEst, linhas[i].rotulo, x, ry + 2.0f, 166.0f, NV_C_TEXT_MUTED, alpha, 0);
    hubTxtBruta(valEst, linhas[i].valor, x + 172.0f, ry, w - 172.0f, linhas[i].valTok ? linhas[i].valTok : NV_C_TEXT_PRIMARY, alpha, 0);
  }
  return y + (float)n * rowH;
}

static float hub3DesenharAlerta(float x, float y, float w, const char *ic,
                                unsigned icTok, const char *texto, float alpha) {
  float h = 54.0f;
  GfxRect r = { x, y, w, h };
  hubCardSurface(r, NV_R_CARD, alpha);
  if (ic && ic[0]) {
    gfx_icone((GfxRect){ x + 18.0f, y + 16.0f, 22.0f, 22.0f }, ic,
              hubR(icTok), hubG(icTok), hubB(icTok), alpha);
  }
  hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), texto,
              x + 52.0f, y + 14.0f, w - 70.0f, NV_C_TEXT_PRIMARY, alpha, 0);
  return y + h;
}

static float hub3BotaoAcao(float x, float y, float h, const char *nome, const char *ic,
                           int primAccent, int focused, int disabled, float alpha,
                           PonteiroFn fnFoco, PonteiroFn fnClick, int a, int b) {
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float tw = largura(est, nome);
  float w = tw + (ic ? 72.0f : 44.0f);
  GfxRect r = { x, y, w, h };
  float effA = disabled ? (0.36f * alpha) : alpha;
  int ringOk = !hubPerguntaOpen && !lateral;

  /* Um dono so: as acoes de cada pagina do hub tem o par (alvo, indice) proprio. */
  static char dono;
  const float f = foco_vivo(&dono, (int)((uintptr_t)fnFoco * 31u) ^ (a * 64 + b), !disabled && focused);
  (void)primAccent;
  hubCor(r, NV_R_PILL, hubChipTok(), effA);
  hubFocusSurface(r, NV_R_PILL, f, effA, ringOk);

  float ix = x + 20.0f;
  if (ic && ic[0]) {
    gfx_icone((GfxRect){ ix, y + (h - 20.0f) * 0.5f, 20.0f, 20.0f }, ic,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), effA * (0.84f + 0.16f * f));
    ix += 30.0f;
  }
  hubTxtBruta(est, nome, ix, y + (h - 26.0f) * 0.5f, tw + 8.0f,
              NV_C_TEXT_PRIMARY, effA * (0.88f + 0.12f * f), 0);
  if (!disabled && fnFoco && fnClick) {
    ponteiro_alvo(r.x, r.y, r.w, r.h, fnFoco, fnClick, a, b);
  }
  return w;
}

static void hub3CabecalhoEsquerdo(const char *titulo, const char *sub, float alpha) {
  float lx = secL + 36.0f;
  float lw = secLW - 72.0f;
  hubTxtBruta(HUB_TITULO,
              titulo ? titulo : "", lx, 152.0f, lw, NV_C_TEXT_PRIMARY, alpha, 0);
  if (sub && sub[0]) {
    hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT),
                sub, lx, 198.0f, lw, NV_C_GLASS_MUT, alpha, 0);
  }
}

static float hub3CabecalhoInspetor(const char *titulo, const char *ajuda, float alpha) {
  float ix = secFX + HUB_INSP_PAD;
  float iw = secFW - 2.0f * HUB_INSP_PAD;
  float y = hubInspY;
  hubTxtBruta(HUB_TITULO,
              titulo ? titulo : "", ix, y, iw, NV_C_TEXT_PRIMARY, alpha, 0);
  y += 48.0f;
  if (ajuda && ajuda[0]) {
    float saved = gfx_opacidade_grupo;
    gfx_opacidade_grupo = saved * 0.78f * alpha;
    float bh = blocoEstilo(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                           ajuda, ix, y, iw, 28.0f, 3);
    gfx_opacidade_grupo = saved;
    y += (bh > 0.0f ? bh : 28.0f) + 20.0f;
  } else {
    y += 14.0f;
  }
  return y;
}

/* ============================================================================
 * 1. Picker Rádio (>10 opções) & Multi-select (HS-01..04)
 * ============================================================================ */

enum {
  HUB3_PICK_AVISO_NENHUM = 0,
  HUB3_PICK_AVISO_LIMITE = 1,
  HUB3_PICK_AVISO_OBRIGATORIO = 2,
  HUB3_PICK_AVISO_MINIMO = 3,
  HUB3_PICK_AVISO_LEITURA = 4
};

#define HUB3_PICK_VIS_ROWS (9 + (int)(HUB_PE / 62.0f))   /* 9 a 100% */
#define HUB3_NNTP_VIS_ROWS (7 + (int)(HUB_PE / 82.0f))   /* 7 a 100% */

typedef struct {
  int aberto;
  HubPickerEstado estado;
  char dotPath[192];
  char contexto[96];
  char titulo[96];
  char descricao[256];
  char padraoLabel[AIO_CHOICE_VAL];
  int idxPersonalizado; /* -1 = a instancia so aceita o que lista */
  int vazioApaga, limpou;
  int focoPainel; /* 0 = lista esquerda, 1 = ações do inspetor */
  int focoAcao;   /* 0 = Concluir, 1 = Limpar seleção */
  int avisoTipo;
  int scrollAlvo;
  float scrollAtual;
  float focoAnim[AIO_PRESET_CHOICES_MAX];
  HubRepeatThrottle repeat;
} Hub3PickerUi;

static Hub3PickerUi hub3Pick;

static int hub3PickerPrimeiro(const HubMask *m) {
  for (int i = 0; i < hub3Pick.estado.nOpcoes; i++) if (hubMaskTem(m, i)) return i;
  return -1;
}

static int hub3PickerIndice(const AioJsonNode *n) {
  char v[AIO_CHOICE_VAL + 1];
  if (!n || n->type != AIOJSON_STRING || !aiojson_node_str(n, v, sizeof v) || strlen(v) >= AIO_CHOICE_VAL) return -1;
  for (int i = 0; i < hub3Pick.estado.nOpcoes; i++)
    if (!strcmp(hub3Pick.estado.valores[i], v)) return i;
  return -1;
}

/* Mantem a ordem salva e o que a instancia nao lista; o novo entra no fim. */
static void hub3PickerGravarLista(void) {
  const HubPickerEstado *p = &hub3Pick.estado;
  size_t len = 0;
  const char *src = editViewSrc(&len);
  AioJsonArena a; AioJsonDoc d;
  if (!src || !aiojson_arena_init(&a, 256 * 1024)) return;
  HubMask feito; memset(&feito, 0, sizeof feito);
  Jsw w; jsw_iniciar(&w); jsw_arr_ini(&w);
  int n = 0, ok = aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root;
  const AioJsonNode *arr = ok ? aiojson_path(d.root, hub3Pick.dotPath) : NULL;
  if (arr && arr->type == AIOJSON_ARRAY) {
    for (const AioJsonElem *el = arr->u.arr.first; el; el = el->next) {
      int k = hub3PickerIndice(el->val);
      if (k >= 0 ? (!hubMaskTem(&p->originalMask, k) || hubMaskTem(&feito, k)) : !p->extras) continue;
      const char *raw = NULL; size_t rl = 0;
      char *txt = aiojson_node_raw(&d, el->val, &raw, &rl) ? (char *)malloc(rl + 1u) : NULL;
      if (!txt) { ok = 0; break; } /* sem memoria: nao grava lista incompleta */
      memcpy(txt, raw, rl); txt[rl] = 0;
      jsw_bruto(&w, txt); free(txt);
      if (k >= 0) hubMaskPor(&feito, k, 1);
      n++;
    }
  }
  for (int i = 0; ok && i < p->nOpcoes; i++)
    if (hubMaskTem(&p->originalMask, i) && !hubMaskTem(&feito, i)) { jsw_str(&w, p->valores[i]); n++; }
  jsw_arr_fim(&w);
  const char *raw = ok ? jsw_texto_final(&w) : NULL;
  if (raw) {
    editPrepararOpcao(hub3Pick.dotPath);
    if (!n && hub3Pick.vazioApaga) (void)editDeletePath(hub3Pick.dotPath);
    else (void)editSetRawPath(hub3Pick.dotPath, raw);
  }
  jsw_livre(&w);
  aiojson_arena_free(&a);
}

static int hub3PickerConfirmar(void) {
  if (!hub3Pick.aberto) return 0;
  const int sujo = hubPickerSujo(&hub3Pick.estado) || hub3Pick.limpou;
  if (hub3Pick.idxPersonalizado >= 0 && !hubReadOnlyWgt() &&
      hubMaskTem(&hub3Pick.estado.rascunhoMask, hub3Pick.idxPersonalizado)) {
    hub3Pick.aberto = 0;
    snprintf(subInputStrVal, sizeof subInputStrVal, "string");
    startSubPhoneInput(26, hub3Pick.dotPath, hub3Pick.titulo, i18n("Credenciais ocultas"), 256, 1, NULL);
    return 1;
  }
  if (hubReadOnlyWgt()) {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_LEITURA;
    snprintf(mensagem, sizeof mensagem, "%s",
             i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  HubPickerRes r = hubPickerConfirmar(&hub3Pick.estado, 0);
  if (r == HUB_PICK_OBRIGATORIO) {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_OBRIGATORIO;
    return 0;
  }
  if (r == HUB_PICK_MINIMO) {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_MINIMO;
    return 0;
  }
  if (r == HUB_PICK_LIMITE_MAX) {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_LIMITE;
    return 0;
  }
  if (r != HUB_PICK_OK) return 0;

  if (sujo && hub3Pick.dotPath[0] && editViewSrc(NULL) != NULL) {
    int k = hub3PickerPrimeiro(&hub3Pick.estado.originalMask);
    if (hub3Pick.estado.multi) hub3PickerGravarLista();
    else if (k >= 0) (void)editSetOpcaoStr(hub3Pick.dotPath, hub3Pick.estado.valores[k]);
  }
  hub3Pick.aberto = 0;
  hub3Pick.avisoTipo = HUB3_PICK_AVISO_NENHUM;
  return 1;
}

static void hub3PickerAtualizarAviso(void) {
  if (!hub3Pick.estado.multi) {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_NENHUM;
    return;
  }
  HubPickerRes v = hubPickerPodeConcluir(&hub3Pick.estado);
  if (v == HUB_PICK_OBRIGATORIO) hub3Pick.avisoTipo = HUB3_PICK_AVISO_OBRIGATORIO;
  else if (v == HUB_PICK_MINIMO) hub3Pick.avisoTipo = HUB3_PICK_AVISO_MINIMO;
  else if (hub3Pick.estado.hasMax && hub3Pick.estado.maxSel > 0 &&
           hubPickerSelecionadosRascunho(&hub3Pick.estado) >= hub3Pick.estado.maxSel) {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_LIMITE;
  } else {
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_NENHUM;
  }
}

static void hub3PickerPtrFoco(int a, int b) {
  if (!hub3Pick.aberto) return;
  if (b == 0) {
    if (a >= 0 && a < hub3Pick.estado.nOpcoes) {
      hub3Pick.focoPainel = 0;
      hub3Pick.estado.foco = a;
      snprintf(hub3Pick.estado.focoId, sizeof hub3Pick.estado.focoId, "%s",
               hub3Pick.estado.valores[a]);
      hub3ScrollKeepMargin(a, hub3Pick.estado.nOpcoes, HUB3_PICK_VIS_ROWS, &hub3Pick.scrollAlvo);
    }
  } else {
    hub3Pick.focoPainel = 1;
    hub3Pick.focoAcao = a;
  }
}

static void hub3PickerPtrClick(int a, int b) {
  hub3PickerPtrFoco(a, b);
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  (void)hub3PickerEvento(&ev);
}

/* Marca o que esta salvo e conta o que a instancia nao lista. Sem nada salvo,
 * vale o padrao publicado, que e o que a instancia usa. */
static void hub3PickerLerSalvos(const AioPresetOption *opt, int marcar) {
  HubPickerEstado *p = &hub3Pick.estado;
  size_t len = 0;
  const char *src = editViewSrc(&len);
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return;
  const AioJsonNode *arr = NULL;
  int salvo = 0;
  if (src && aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    arr = aiojson_path(d.root, hub3Pick.dotPath);
    salvo = arr && arr->type == AIOJSON_ARRAY;
  }
  if (!salvo) {
    arr = NULL;
    if (marcar && opt->defaultJson[0] == '[') {
      aiojson_arena_reset(&a);
      if (aiojson_parse(&a, opt->defaultJson, strlen(opt->defaultJson), &d) == AIOJSON_OK) arr = d.root;
    }
  }
  int primeiro = -1;
  if (arr && arr->type == AIOJSON_ARRAY) {
    for (const AioJsonElem *el = arr->u.arr.first; el; el = el->next) {
      int k = hub3PickerIndice(el->val);
      if (k < 0) { if (salvo) p->extras++; continue; }
      if (primeiro < 0) primeiro = k;
      if (marcar) hubMaskPor(&p->originalMask, k, 1);
    }
  }
  aiojson_arena_free(&a);
  if (!marcar) return;
  p->rascunhoMask = p->originalMask;
  if (primeiro >= 0) {
    p->foco = primeiro;
    snprintf(p->focoId, sizeof p->focoId, "%s", p->valores[primeiro]);
  }
}

HUB3_API int hub3PickerAbrir(const char *dotPath, const char *contexto,
                             const AioPresetOption *opt, int multi,
                             const char *const *selecionados, int nSelecionados) {
  memset(&hub3Pick, 0, sizeof hub3Pick);
  if (!opt || opt->nChoices <= 0) return 0;

  snprintf(hub3Pick.dotPath, sizeof hub3Pick.dotPath, "%s", dotPath ? dotPath : "");
  snprintf(hub3Pick.contexto, sizeof hub3Pick.contexto, "%s",
           (contexto && contexto[0]) ? contexto : "AIOStreams");
  snprintf(hub3Pick.titulo, sizeof hub3Pick.titulo, "%s",
           opt->name[0] ? opt->name : (opt->id[0] ? opt->id : i18n("Opções")));
  snprintf(hub3Pick.descricao, sizeof hub3Pick.descricao, "%s", opt->description);

  const char *autoPtrs[AIO_PRESET_CHOICES_MAX];
  char autoSingle[AIO_CHOICE_VAL + 1] = "";
  int autoN = 0;
  hub3Pick.idxPersonalizado = -1;
  hub3Pick.vazioApaga = opt->vazioApaga;
  if (!selecionados && dotPath && dotPath[0]) {
    if (!multi) {
      if (editReadStr(dotPath, autoSingle, sizeof autoSingle, opt->defaultVal) && autoSingle[0]) {
        autoPtrs[0] = autoSingle;
        autoN = 1;
      } else if (opt->defaultVal[0]) {
        autoPtrs[0] = opt->defaultVal;
        autoN = 1;
      }
    }
    selecionados = autoN > 0 ? autoPtrs : NULL;
    nSelecionados = autoN;
  }

  hubPickerIniciar(&hub3Pick.estado, opt, multi, selecionados, nSelecionados);
  if (multi && dotPath && dotPath[0]) hub3PickerLerSalvos(opt, !selecionados);
  if (!multi && opt->custom && hub3Pick.estado.nOpcoes < AIO_PRESET_CHOICES_MAX) {
    HubPickerEstado *p = &hub3Pick.estado;
    int k = hub3Pick.idxPersonalizado = p->nOpcoes++;
    p->valores[k][0] = 0;
    snprintf(p->rotulos[k], sizeof p->rotulos[0], "%s", i18n("Personalizado"));
    if (selecionados && nSelecionados > 0 && selecionados[0][0] && hub3PickerPrimeiro(&p->originalMask) < 0) {
      hubMaskPor(&p->originalMask, k, 1);
      p->rascunhoMask = p->originalMask;
      p->foco = k;
      p->focoId[0] = 0;
    }
  }

  /* Resolve default label for HS-01 inspector facts box. */
  hub3Pick.padraoLabel[0] = '\0';
  if (opt->defaultVal[0]) {
    snprintf(hub3Pick.padraoLabel, sizeof hub3Pick.padraoLabel, "%s", opt->defaultVal);
    for (int i = 0; i < hub3Pick.estado.nOpcoes; i++) {
      if (!strcmp(hub3Pick.estado.valores[i], opt->defaultVal)) {
        snprintf(hub3Pick.padraoLabel, sizeof hub3Pick.padraoLabel, "%s",
                 hub3Pick.estado.rotulos[i]);
        break;
      }
    }
  }

  hub3Pick.aberto = 1;
  hub3Pick.focoPainel = 0;
  hub3Pick.focoAcao = 0;
  hub3ScrollKeepMargin(hub3Pick.estado.foco, hub3Pick.estado.nOpcoes,
                       HUB3_PICK_VIS_ROWS, &hub3Pick.scrollAlvo);
  hub3Pick.scrollAtual = (float)hub3Pick.scrollAlvo;
  if (hub3Pick.estado.foco >= 0 && hub3Pick.estado.foco < AIO_PRESET_CHOICES_MAX) {
    hub3Pick.focoAnim[hub3Pick.estado.foco] = 1.0f;
  }
  hubRepeatReset(&hub3Pick.repeat);
  hub3PickerAtualizarAviso();
  return 1;
}

HUB3_API void hub3PickerFechar(void) {
  hubPickerCancelar(&hub3Pick.estado);
  hub3Pick.aberto = 0;
  hub3Pick.focoPainel = 0;
  hub3Pick.avisoTipo = HUB3_PICK_AVISO_NENHUM;
  hubRepeatReset(&hub3Pick.repeat);
}

HUB3_API int hub3PickerAberto(void) {
  return hub3Pick.aberto;
}

HUB3_API int hub3PickerEvento(const SDL_Event *e) {
  if (!hub3Pick.aberto || !e || e->type != SDL_KEYDOWN) return 0;

  /* Rule G6: Voltar always exits without changing (discards local copy intact). */
  if (nv_tecla_voltar(e)) {
    hubPickerCancelar(&hub3Pick.estado);
    hub3Pick.aberto = 0;
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_NENHUM;
    return 1;
  }

  SDL_Keycode k = e->key.keysym.sym;
  HubDir dir = hub3KeyToDir(k);
  if (dir != HUB_DIR_NONE) {
    Uint32 agora = e->key.timestamp ? e->key.timestamp : SDL_GetTicks();
    if (!hubRepeatPermitir(&hub3Pick.repeat, dir, agora, e->key.repeat)) return 1;
  }

  int n = hub3Pick.estado.nOpcoes;
  if (hub3Pick.focoPainel == 0) {
    if (k == SDLK_UP && n > 0) {
      if (hub3Pick.estado.foco > 0) {
        hub3Pick.estado.foco--;
        snprintf(hub3Pick.estado.focoId, sizeof hub3Pick.estado.focoId, "%s",
                 hub3Pick.estado.valores[hub3Pick.estado.foco]);
        hub3ScrollKeepMargin(hub3Pick.estado.foco, n, HUB3_PICK_VIS_ROWS, &hub3Pick.scrollAlvo);
      }
      return 1;
    }
    if (k == SDLK_DOWN && n > 0) {
      if (hub3Pick.estado.foco + 1 < n) {
        hub3Pick.estado.foco++;
        snprintf(hub3Pick.estado.focoId, sizeof hub3Pick.estado.focoId, "%s",
                 hub3Pick.estado.valores[hub3Pick.estado.foco]);
        hub3ScrollKeepMargin(hub3Pick.estado.foco, n, HUB3_PICK_VIS_ROWS, &hub3Pick.scrollAlvo);
      }
      return 1;
    }
    if ((k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) && n > 0) {
      int alvo = hub3Pick.estado.foco + (k == SDLK_PAGEUP ? -HUB3_PICK_VIS_ROWS : HUB3_PICK_VIS_ROWS);
      hub3Pick.estado.foco = alvo < 0 ? 0 : alvo >= n ? n - 1 : alvo;
      snprintf(hub3Pick.estado.focoId, sizeof hub3Pick.estado.focoId, "%s",
               hub3Pick.estado.valores[hub3Pick.estado.foco]);
      hub3ScrollKeepMargin(hub3Pick.estado.foco, n, HUB3_PICK_VIS_ROWS, &hub3Pick.scrollAlvo);
      return 1;
    }
    if (k == SDLK_RIGHT && hub3Pick.estado.multi) {
      int canDone = (hubPickerPodeConcluir(&hub3Pick.estado) == HUB_PICK_OK);
      int nSel = hubPickerSelecionadosRascunho(&hub3Pick.estado);
      if (canDone) {
        hub3Pick.focoPainel = 1;
        hub3Pick.focoAcao = 0;
      } else if (nSel > 0) {
        hub3Pick.focoPainel = 1;
        hub3Pick.focoAcao = 1;
      } else {
        /* HS-04: Concluir blocked when required && count == 0; explain cause and keep focus in list. */
        hub3PickerAtualizarAviso();
      }
      return 1;
    }
    if (hub3IsOkKey(k) && !e->key.repeat && n > 0) {
      int idx = hub3Pick.estado.foco;
      if (idx < 0 || idx >= n) return 1;
      if (hubReadOnlyWgt()) {
        hub3Pick.avisoTipo = HUB3_PICK_AVISO_LEITURA;
        snprintf(mensagem, sizeof mensagem, "%s",
                 i18n("Edição autenticada indisponível neste transporte (.wgt)."));
        return 1;
      }
      HubPickerRes res = hubPickerAlternar(&hub3Pick.estado, idx, 0);
      if (!hub3Pick.estado.multi) {
        if (res == HUB_PICK_OK) (void)hub3PickerConfirmar();
      } else if (res == HUB_PICK_LIMITE_MAX) {
        hub3Pick.avisoTipo = HUB3_PICK_AVISO_LIMITE;
      } else {
        hub3PickerAtualizarAviso();
      }
      return 1;
    }
    return 1;
  }

  /* Inspector actions panel (multi-select: 0=Concluir, 1=Limpar seleção). */
  int canDone = (hubPickerPodeConcluir(&hub3Pick.estado) == HUB_PICK_OK);
  int canClear = (hubPickerSelecionadosRascunho(&hub3Pick.estado) > 0);
  if (k == SDLK_LEFT) {
    if (hub3Pick.focoAcao == 1 && canDone) {
      hub3Pick.focoAcao = 0;
    } else {
      hub3Pick.focoPainel = 0;
    }
    return 1;
  }
  if (k == SDLK_RIGHT) {
    if (hub3Pick.focoAcao == 0 && canClear) hub3Pick.focoAcao = 1;
    return 1;
  }
  if (hub3IsOkKey(k) && !e->key.repeat) {
    if (hub3Pick.focoAcao == 0) {
      (void)hub3PickerConfirmar();
    } else if (hub3Pick.focoAcao == 1) {
      if (hubReadOnlyWgt()) {
        hub3Pick.avisoTipo = HUB3_PICK_AVISO_LEITURA;
        snprintf(mensagem, sizeof mensagem, "%s",
                 i18n("Edição autenticada indisponível neste transporte (.wgt)."));
      } else {
        hub3Pick.limpou = hub3Pick.estado.extras > 0 || hub3Pick.limpou;
        (void)hubPickerLimpar(&hub3Pick.estado, 0);
        hub3PickerAtualizarAviso();
        hub3Pick.focoPainel = 0;
      }
    }
    return 1;
  }
  return 1;
}

HUB3_API void hub3PickerAtualizar(float dt, Uint32 agora) {
  (void)agora;
  if (!hub3Pick.aberto) return;
  int red = hubReduzido();
  dt = hubDtSanitizar(dt);
  int activeRow = (hub3Pick.focoPainel == 0) ? hub3Pick.estado.foco : -1;
  hub3AnimFocusArray(hub3Pick.focoAnim, hub3Pick.estado.nOpcoes, activeRow, dt, red);
  if (red) {
    hub3Pick.scrollAtual = (float)hub3Pick.scrollAlvo;
  } else {
    float diff = (float)hub3Pick.scrollAlvo - hub3Pick.scrollAtual;
    if (fabsf(diff) < 0.005f) hub3Pick.scrollAtual = (float)hub3Pick.scrollAlvo;
    else hub3Pick.scrollAtual += diff * anim_fracao60(dt, 14.0f);
  }
}

HUB3_API void hub3PickerDesenhar(Uint32 agora) {
  (void)agora;
  if (!hub3Pick.aberto) return;
  hub3EnsureFrame();

  const HubPickerEstado *p = &hub3Pick.estado;
  int n = p->nOpcoes;
  int nSel = hubPickerSelecionadosRascunho(p);
  int red = hubReduzido();
  int ringOk = !hubPerguntaOpen && !lateral;
  int atMax = (p->multi && p->hasMax && p->maxSel > 0 && nSel >= p->maxSel);
  HubPickerRes concluivel = hubPickerPodeConcluir(p);

  /* Left island header */
  char sub[160] = "";
  if (!p->multi) {
    snprintf(sub, sizeof sub, i18n("%s · uma opção"), hub3Pick.contexto);
  } else if (concluivel == HUB_PICK_OBRIGATORIO || (p->required && !p->hasMax)) {
    snprintf(sub, sizeof sub, i18n("%s · obrigatório"), hub3Pick.contexto);
  } else if (p->hasMax && p->maxSel > 0) {
    snprintf(sub, sizeof sub, i18n("%s · até %d"), hub3Pick.contexto, p->maxSel);
  } else {
    snprintf(sub, sizeof sub, i18n(nSel == 1 ? "%d de %d selecionado" : "%d de %d selecionados"),
             nSel, n);
  }
  hub3CabecalhoEsquerdo(hub3Pick.titulo, sub, 1.0f);

  /* Group header row (e.g. "14 OPÇÕES" left, counter right) */
  float lx = secL + 36.0f;
  float lw = secLW - 72.0f;
  char grpL[64], grpR[96];
  snprintf(grpL, sizeof grpL, i18n("%d OPÇÕES"), n);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(grpL),
              lx, 250.0f, 280.0f, NV_C_TEXT_DIM, 1.0f, 0);

  if (!p->multi) {
    int firstVis = hub3Pick.scrollAlvo + 1;
    int lastVis = hub3Pick.scrollAlvo + HUB3_PICK_VIS_ROWS;
    if (lastVis > n) lastVis = n;
    if (firstVis > n) firstVis = n;
    snprintf(grpR, sizeof grpR, "%d–%d / %d", firstVis, lastVis, n);
  } else if (p->hasMax && p->maxSel > 0) {
    snprintf(grpR, sizeof grpR,
             i18n(nSel == 1 ? "%d selecionado · máx. %d" : "%d selecionados · máx. %d"),
             nSel, p->maxSel);
  } else if (p->required || (p->hasMin && p->minSel > 0)) {
    int minReq = (p->hasMin && p->minSel > 0) ? p->minSel : 1;
    snprintf(grpR, sizeof grpR,
             i18n(nSel == 1 ? "%d selecionado · mín. %d" : "%d selecionados · mín. %d"),
             nSel, minReq);
  } else {
    snprintf(grpR, sizeof grpR,
             i18n(nSel == 1 ? "%d de %d selecionado" : "%d de %d selecionados"),
             nSel, n);
  }
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), grpR,
              lx + lw, 248.0f, 360.0f, NV_C_TEXT_DIM, 1.0f, 1);

  /* Options list (9 visible rows, 60 px height + 4 px gap = 64 px stride). */
  float listTop = 282.0f;
  float rowH = 58.0f;
  float stride = 62.0f;
  float viewH = (float)HUB3_PICK_VIS_ROWS * stride;
  float rx = secL + 16.0f;
  float rw = secLW - 32.0f;

  GfxRecorteAnt clip = gfx_recorte_dentro(secL, listTop - 6.0f, secLW, viewH + 10.0f);
  for (int i = 0; i < n; i++) {
    float yy = listTop + ((float)i - hub3Pick.scrollAtual) * stride;
    if (yy + rowH < listTop - 8.0f || yy > listTop + viewH + 8.0f) continue;

    int checked = hubMaskTem(&p->rascunhoMask, i);
    int isOriginal = hubMaskTem(&p->originalMask, i);
    float f = hub3FocusEase(hub3Pick.focoAnim[i], red);
    int dimmed = (atMax && !checked);
    float rowAlpha = dimmed ? 0.48f : 1.0f;

    /* Rule G5: ONLY the single focused row receives focus surface + 2 px ring.
     * Checked non-focused rows receive NO surface and NO ring! */
    GfxRect rr = { rx, yy, rw, rowH };
    if (f > 0.002f) {
      hubFocusSurface(rr, NV_R_CARD, f, 1.0f, ringOk);
    }

    /* Escolhido leva o sinal de certo a direita; nao ha radio nem caixa. */
    float cx = rx - 18.0f;
    float rightLim = rx + rw - 20.0f;
    if (checked) {
      gfx_icone((GfxRect){ rightLim - 24.0f, yy + (rowH - 24.0f) * 0.5f, 24.0f, 24.0f }, "aj_check",
                GFX_TOK_RGB(NV_C_TEXT_PRIMARY), rowAlpha);
    }
    rightLim -= 40.0f;
    if (!p->multi && isOriginal) {
      rightLim -= hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                              i18n("Atual"), rightLim, yy + (rowH - 20.0f) * 0.5f,
                              120.0f, NV_C_GLASS_MUT, 1.0f, 1) + 16.0f;
    }

    /* Os dois pesos cedem um ao outro no lugar, com o mesmo f da superficie. */
    const float forte = checked ? 1.0f : f;
    if (forte < 1.0f)
      hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), p->rotulos[i], cx + 38.0f,
                  yy + (rowH - 26.0f) * 0.5f, rightLim - (cx + 38.0f), NV_C_TEXT_PRIMARY, rowAlpha * (1.0f - forte), 0);
    if (forte > 0.004f)
      hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT), p->rotulos[i], cx + 38.0f,
                  yy + (rowH - 26.0f) * 0.5f, rightLim - (cx + 38.0f), NV_C_TEXT_PRIMARY, rowAlpha * forte, 0);

    if (yy >= listTop - 4.0f && yy + rowH <= listTop + viewH + 4.0f) {
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3PickerPtrFoco, hub3PickerPtrClick, i, 0);
    }
  }
  gfx_recorte_voltar(clip);

  /* Overflow scroll indicator ("Mais N abaixo") */
  int rest = n - (hub3Pick.scrollAlvo + HUB3_PICK_VIS_ROWS);
  if (rest > 0) {
    float my = listTop + viewH + 10.0f;
    gfx_icone((GfxRect){ lx, my + 2.0f, 16.0f, 16.0f }, "aj_chevron-down",
              GFX_TOK_RGB(NV_C_TEXT_DIM), 0.9f);
    char moreBuf[64];
    snprintf(moreBuf, sizeof moreBuf, i18n("Mais %d abaixo"), rest);
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), moreBuf,
                lx + 24.0f, my, 240.0f, NV_C_TEXT_DIM, 1.0f, 0);
  }

  /* Right inspector */
  float ix = secFX + HUB_INSP_PAD;
  float iw = secFW - 2.0f * HUB_INSP_PAD;
  const char *inspTit = hub3Pick.titulo;
  char inspAjuda[256];
  snprintf(inspAjuda, sizeof inspAjuda, "%s",
           hub3Pick.descricao[0] ? hub3Pick.descricao
                                 : i18n("Entra no rascunho. Nada muda na instância até você revisar e aplicar."));

  if (p->multi && hub3Pick.avisoTipo == HUB3_PICK_AVISO_LIMITE) {
    inspTit = i18n("Limite atingido");
    snprintf(inspAjuda, sizeof inspAjuda, "%s", i18n("Desmarque uma opção antes de escolher outra."));
  } else if (p->multi && (hub3Pick.avisoTipo == HUB3_PICK_AVISO_OBRIGATORIO ||
                          hub3Pick.avisoTipo == HUB3_PICK_AVISO_MINIMO)) {
    inspTit = i18n("Escolha ao menos um");
    if (!hub3Pick.descricao[0]) {
      snprintf(inspAjuda, sizeof inspAjuda, "%s", i18n("Campo obrigatório."));
    }
  }

  /* So a lista de idiomas tem cena: a mesma fala em cada um, na ordem escolhida. */
  int falas = 0;
  for (int i = 0; i < n && i < 8; i++) falas += hubpeca_fala(p->valores[i]);
  if (falas >= 3) {
    HubPeca *pz = hubPeca(HP_IDIOMAS);
    pz->est = !p->multi;
    if (p->multi) { for (int i = 0; i < n && pz->n < 5; i++) if (hubMaskTem(&p->rascunhoMask, i)) hubPecaItem(pz, p->valores[i], p->rotulos[i], 0, 1); }
    else if (p->foco >= 0 && p->foco < n) {
      hubPecaItem(pz, p->valores[p->foco], p->rotulos[p->foco], 0, 1);
      for (int i = 0; i < n; i++) if (i != p->foco && !strcmp(p->rotulos[i], hub3Pick.padraoLabel)) hubPecaItem(pz, p->valores[i], p->rotulos[i], 0, 1);
    }
    hubCenaDesenhar(pz, 1.0f);
  }
  float iy = hub3CabecalhoInspetor(inspTit, inspAjuda, 1.0f);

  if (!p->multi) {
    /* HS-01 facts box: Atual, Padrão, Opções */
    char curLbl[64] = "";
    for (int i = 0; i < n; i++) {
      if (hubMaskTem(&p->originalMask, i)) {
        snprintf(curLbl, sizeof curLbl, "%s", p->rotulos[i]);
        break;
      }
    }
    if (!curLbl[0]) snprintf(curLbl, sizeof curLbl, "%s", i18n("Não informado"));
    char nStr[24];
    snprintf(nStr, sizeof nStr, "%d", n);
    Hub3FatoLinha fatos[3] = {
      { i18n("Atual"), curLbl, NV_C_TEXT_PRIMARY },
      { i18n("Padrão"), hub3Pick.padraoLabel[0] ? hub3Pick.padraoLabel : i18n("Não informado"), NV_C_TEXT_PRIMARY },
      { i18n("Opções"), nStr, NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 3, 1.0f);
  } else {
    /* Inline warning banner for HS-03 / HS-04 / read-only */
    if (hub3Pick.avisoTipo == HUB3_PICK_AVISO_LIMITE && p->maxSel > 0) {
      char limMsg[96];
      snprintf(limMsg, sizeof limMsg, i18n("Máximo de %d opções."), p->maxSel);
      iy = hub3DesenharAlerta(ix, iy, iw, "aj_triangle-alert", NV_C_PRESSURE_WARN, limMsg, 1.0f) + 24.0f;
    } else if (hub3Pick.avisoTipo == HUB3_PICK_AVISO_OBRIGATORIO ||
               hub3Pick.avisoTipo == HUB3_PICK_AVISO_MINIMO) {
      iy = hub3DesenharAlerta(ix, iy, iw, "aj_circle-alert", NV_C_PRESSURE_CRIT,
                              i18n("Campo obrigatório."), 1.0f) + 24.0f;
    } else if (hub3Pick.avisoTipo == HUB3_PICK_AVISO_LEITURA) {
      iy = hub3DesenharAlerta(ix, iy, iw, "aj_lock", NV_C_PRESSURE_WARN,
                              i18n("Edição autenticada indisponível neste transporte (.wgt)."), 1.0f) + 24.0f;
    }

    /* Selected counter + pills (HS-02 / HS-03) */
    if (nSel > 0) {
      int denom = (p->hasMax && p->maxSel > 0) ? p->maxSel : n;
      char selKick[96];
      snprintf(selKick, sizeof selKick, i18n("SELECIONADOS · %d DE %d"), nSel, denom);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(selKick),
                  ix, iy, iw, NV_C_TEXT_DIM, 1.0f, 0);
      iy += 30.0f;

      float px = ix;
      float py = iy;
      int rowCnt = 0;
      TxtEstilo chipEst = hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
      for (int i = 0; i < n; i++) {
        if (!hubMaskTem(&p->rascunhoMask, i)) continue;
        float tw = largura(chipEst, p->rotulos[i]);
        float cw = tw + 28.0f;
        if (px > ix && px + cw > ix + iw) {
          rowCnt++;
          if (rowCnt >= 4) break;
          px = ix;
          py += 40.0f;
        }
        hubCor((GfxRect){ px, py, cw, 32.0f }, NV_R_PILL, hubChipTok(), 1.0f);
        hubTxtBruta(chipEst, p->rotulos[i], px + 14.0f, py + 6.0f, tw + 4.0f,
                    NV_C_TEXT_PRIMARY, 1.0f, 0);
        px += cw + 10.0f;
      }
    }

    /* Inspector action buttons at bottom: Concluir + Limpar seleção */
    float by = 868.0f + HUB_PE;
    int canDone = (concluivel == HUB_PICK_OK) && !hubReadOnlyWgt();
    float bx = ix;
    bx += hub3BotaoAcao(bx, by, 52.0f, i18n("Concluir"), "aj_check", 0,
                        hub3Pick.focoPainel == 1 && hub3Pick.focoAcao == 0,
                        !canDone, 1.0f, hub3PickerPtrFoco, hub3PickerPtrClick, 0, 1) + 16.0f;
    if (nSel > 0 && !atMax) {
      hub3BotaoAcao(bx, by, 52.0f, i18n("Limpar seleção"), "aj_x", 0,
                    hub3Pick.focoPainel == 1 && hub3Pick.focoAcao == 1,
                    hubReadOnlyWgt(), 1.0f, hub3PickerPtrFoco, hub3PickerPtrClick, 1, 1);
    }
  }

  /* Key hints (Rule G6: Voltar always "Sair sem trocar") */
  if (ringOk) {
    if (!p->multi) {
      const char *k[] = { "OK", n > HUB3_PICK_VIS_ROWS ? "CH+ CH−" : "▲ ▼", "Voltar" };
      const char *l[] = { "Escolher e voltar", n > HUB3_PICK_VIS_ROWS ? "Próxima página" : "Opções", "Sair sem trocar" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    } else if (concluivel != HUB_PICK_OK) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Marcar", "Sair sem trocar" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    } else if (hub3Pick.focoPainel == 1) {
      const char *k[] = { "OK", "◀", "Voltar" };
      const char *l[] = { hub3Pick.focoAcao == 0 ? "Concluir" : "Limpar seleção", "Opções", "Sair sem trocar" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    } else {
      const char *k[] = { "OK", "▶", "Voltar" };
      const char *l[] = { "Marcar ou desmarcar", "Concluir", "Sair sem trocar" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  }
}

/* ============================================================================
 * 2. Servidores NNTP (HS-05..08)
 * ============================================================================ */

enum {
  HUB3_NNTP_MODO_LISTA = 0,
  HUB3_NNTP_MODO_EDIT = 1
};

enum {
  HUB3_NNTP_CAMPO_HOST = 0,
  HUB3_NNTP_CAMPO_PORTA = 1,
  HUB3_NNTP_CAMPO_SSL = 2,
  HUB3_NNTP_CAMPO_USUARIO = 3,
  HUB3_NNTP_CAMPO_SENHA = 4,
  HUB3_NNTP_CAMPO_CONEXOES = 5,
  HUB3_NNTP_CAMPO_PRIORIDADE = 6,
  HUB3_NNTP_CAMPO_FINAL = 7 /* Remover servidor (edit) ou Adicionar servidor (novo) */
};

typedef struct {
  int aberto;
  int modo;
  int svcIdx;
  char serversPath[128];
  int formatoUri;
  HubNntpLista lista;
  int focoLista;
  int focoPainel; /* 0 = esquerda, 1 = inspetor */
  int focoAcao;
  int editIdx;    /* -1 = novo servidor, >=0 = índice em lista */
  HubNntpServidor editBuf;
  int editCampo;
  HubNntpErr editErr;
  int kbdCampo;   /* -1 = teclado fechado */
  int qrAtivo;    /* 1 = QR de senha/celular aberto */
  Uint32 qrIniMs;
  int qrDemoRemS; /* >0 só em captura/fixture */
  int lastLatencyMs[HUB_NNTP_MAX];
  char usedByAddons[128];
  HubToggleAnim toggleAnim;
  HubRepeatThrottle repeat;
  int scrollAlvo;
  float scrollAtual;
  float focoAnim[HUB_NNTP_MAX + 8];
  char **origemRaw;
  size_t *origemLen;
  unsigned char *origemConhecida;
  size_t origemCount;
} Hub3NntpUi;

static Hub3NntpUi hub3Nntp = { .editIdx = -1, .kbdCampo = -1 };

static void hub3NntpLimparOrigemJson(void) {
  if (hub3Nntp.origemRaw) {
    for (size_t i = 0; i < hub3Nntp.origemCount; i++) {
      if (hub3Nntp.origemRaw[i]) {
        size_t n = hub3Nntp.origemLen ? hub3Nntp.origemLen[i] : strlen(hub3Nntp.origemRaw[i]);
        hubWipeMem(hub3Nntp.origemRaw[i], n + 1u);
        free(hub3Nntp.origemRaw[i]);
      }
    }
    free(hub3Nntp.origemRaw);
  }
  free(hub3Nntp.origemLen);
  free(hub3Nntp.origemConhecida);
  hub3Nntp.origemRaw = NULL;
  hub3Nntp.origemLen = NULL;
  hub3Nntp.origemConhecida = NULL;
  hub3Nntp.origemCount = 0u;
}

static int hub3NntpGuardarOrigemJson(const AioJsonDoc *doc, const AioJsonNode *node) {
  hub3NntpLimparOrigemJson();
  if (!doc || !node || node->type != AIOJSON_ARRAY) return 0;
  size_t count = node->u.arr.count;
  if (!count) return 1;
  hub3Nntp.origemRaw = (char **)calloc(count, sizeof(char *));
  hub3Nntp.origemLen = (size_t *)calloc(count, sizeof(size_t));
  hub3Nntp.origemConhecida = (unsigned char *)calloc(count, sizeof(unsigned char));
  if (!hub3Nntp.origemRaw || !hub3Nntp.origemLen || !hub3Nntp.origemConhecida) {
    hub3NntpLimparOrigemJson();
    return 0;
  }
  hub3Nntp.origemCount = count;
  size_t idx = 0u;
  for (const AioJsonElem *el = node->u.arr.first; el && idx < count; el = el->next, idx++) {
    const char *raw = NULL;
    size_t rawLen = 0u;
    if (!el->val || !aiojson_node_raw(doc, el->val, &raw, &rawLen)) continue;
    hub3Nntp.origemRaw[idx] = (char *)malloc(rawLen + 1u);
    if (!hub3Nntp.origemRaw[idx]) continue;
    memcpy(hub3Nntp.origemRaw[idx], raw, rawLen);
    hub3Nntp.origemRaw[idx][rawLen] = '\0';
    hub3Nntp.origemLen[idx] = rawLen;
  }
  return 1;
}

static void hub3NntpFecharQr(void) {
  if (hub3Nntp.qrAtivo) {
    celular_fechar();
    hub3Nntp.qrAtivo = 0;
    hub3Nntp.qrIniMs = 0;
  }
}

static void hub3NntpDetectarAddonsUsenet(char *dst, size_t cap) {
  if (!dst || !cap) return;
  dst[0] = '\0';
  if (editState.cachedUsenetDiag.indexers[0]) {
    snprintf(dst, cap, "%s", editState.cachedUsenetDiag.indexers);
  }
  if (editState.cachedUsenetDiag.bridges[0]) {
    size_t cur = strlen(dst);
    snprintf(dst + cur, cap - cur, "%s%s", cur ? " · " : "", editState.cachedUsenetDiag.bridges);
  }
  if (!dst[0] && snap.usenet.indexers[0]) {
    snprintf(dst, cap, "%s", snap.usenet.indexers);
  }
}

static void hub3NntpCarregarJson(const char *serversPath) {
  hubNntpListaLimpar(&hub3Nntp.lista);
  hub3NntpLimparOrigemJson();
  hub3Nntp.formatoUri = 1;
  memset(hub3Nntp.lastLatencyMs, 0, sizeof hub3Nntp.lastLatencyMs);

  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !serversPath || !serversPath[0]) return;

  AioJsonArena a;
  AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *node = aiojson_path(d.root, serversPath);
    if (node && node->type == AIOJSON_ARRAY) {
      (void)hub3NntpGuardarOrigemJson(&d, node);
      size_t arrIdx = 0u;
      for (const AioJsonElem *el = node->u.arr.first; el && hub3Nntp.lista.count < HUB_NNTP_MAX; el = el->next, arrIdx++) {
        HubNntpServidor srv;
        hubNntpPadrao(&srv);
        if (el->val && el->val->type == AIOJSON_STRING) {
          char uri[512] = "";
          if (aiojson_node_str(el->val, uri, sizeof uri) && hubNntpParseUri(uri, &srv)) {
            srv.origemIdx = (int)arrIdx;
            srv.isBackup = (hub3Nntp.lista.count > 0) ? 1 : 0;
            if (hubNntpListaAdicionar(&hub3Nntp.lista, &srv, 0) == HUB_NNTP_OK &&
                arrIdx < hub3Nntp.origemCount) {
              hub3Nntp.origemConhecida[arrIdx] = 1u;
            }
          }
          hubWipeMem(uri, sizeof uri);
        } else if (el->val && el->val->type == AIOJSON_OBJECT) {
          aiojson_node_str(aiojson_obj_get(el->val, "host"), srv.host, sizeof srv.host);
          int64_t iv = 0;
          if (aiojson_node_int64(&d, aiojson_obj_get(el->val, "port"), &iv)) srv.port = (int)iv;
          int bv = 1;
          if (aiojson_node_bool(aiojson_obj_get(el->val, "ssl"), &bv)) srv.ssl = bv;
          else if (aiojson_node_bool(aiojson_obj_get(el->val, "tls"), &bv)) srv.ssl = bv;
          aiojson_node_str(aiojson_obj_get(el->val, "username"), srv.username, sizeof srv.username);
          if (!srv.username[0]) {
            aiojson_node_str(aiojson_obj_get(el->val, "user"), srv.username, sizeof srv.username);
          }
          aiojson_node_str(aiojson_obj_get(el->val, "password"), srv.password, sizeof srv.password);
          if (!srv.password[0]) {
            aiojson_node_str(aiojson_obj_get(el->val, "pass"), srv.password, sizeof srv.password);
          }
          if (aiojson_node_int64(&d, aiojson_obj_get(el->val, "maxConnections"), &iv)) {
            srv.maxConnections = (int)iv;
          } else if (aiojson_node_int64(&d, aiojson_obj_get(el->val, "connections"), &iv)) {
            srv.maxConnections = (int)iv;
          }
          bv = 0;
          if (aiojson_node_bool(aiojson_obj_get(el->val, "isBackup"), &bv)) srv.isBackup = bv;
          else if (aiojson_node_bool(aiojson_obj_get(el->val, "backup"), &bv)) srv.isBackup = bv;
          if (!hubNntpValidarPorta(srv.port)) srv.port = srv.ssl ? 563 : 119;
          if (!hubNntpValidarConexoes(srv.maxConnections)) srv.maxConnections = 10;
          if (hubNntpValidarHost(srv.host)) {
            hub3Nntp.formatoUri = 0;
            srv.origemIdx = (int)arrIdx;
            if (hubNntpListaAdicionar(&hub3Nntp.lista, &srv, 0) == HUB_NNTP_OK &&
                arrIdx < hub3Nntp.origemCount) {
              hub3Nntp.origemConhecida[arrIdx] = 1u;
            }
          }
        }
        hubNntpLimparServidor(&srv);
      }
    } else if (node && node->type == AIOJSON_STRING) {
      char uri[512] = "";
      HubNntpServidor srv;
      if (aiojson_node_str(node, uri, sizeof uri) && hubNntpParseUri(uri, &srv)) {
        hub3Nntp.formatoUri = 1;
        (void)hubNntpListaAdicionar(&hub3Nntp.lista, &srv, 0);
      }
      hubNntpLimparServidor(&srv);
      hubWipeMem(uri, sizeof uri);
    }
  }
  if (a.buf && a.used) hubWipeMem(a.buf, a.used);
  aiojson_arena_free(&a);
  if (hub3Nntp.lista.count > 0) hub3Nntp.lista.foco = 0;
}

static char *hub3NntpDupRaw(const char *src, size_t len) {
  char *out = (char *)malloc(len + 1u);
  if (!out) return NULL;
  memcpy(out, src, len);
  out[len] = '\0';
  return out;
}

static char *hub3NntpObjetoCanonico(const HubNntpServidor *s) {
  Jsw w;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "host", s->host);
  jsw_ci(&w, "port", s->port);
  jsw_cb(&w, "ssl", s->ssl != 0);
  jsw_cs(&w, "username", s->username);
  jsw_cs(&w, "password", s->password);
  jsw_ci(&w, "maxConnections", s->maxConnections);
  jsw_cb(&w, "isBackup", s->isBackup != 0);
  jsw_obj_fim(&w);
  const char *raw = jsw_texto_final(&w);
  char *out = raw ? hub3NntpDupRaw(raw, strlen(raw)) : NULL;
  if (w.p && w.n) hubWipeMem(w.p, w.n);
  jsw_livre(&w);
  return out;
}

static const char *hub3NntpChaveExistente(const AioJsonNode *obj,
                                          const char *canonical,
                                          const char *alias) {
  if (aiojson_obj_get(obj, canonical)) return canonical;
  if (alias && aiojson_obj_get(obj, alias)) return alias;
  return canonical;
}

static int hub3NntpPatchChave(const AioJsonDoc *doc, const AioJsonNode *obj,
                              const char *canonical, const char *alias,
                              const char *rawValue, AioJsonPatchList *patches) {
  return aiojson_patch_set_key(doc, obj, hub3NntpChaveExistente(obj, canonical, alias),
                               rawValue, patches);
}


static int hub3NntpCmpSplice(const void *pa, const void *pb) {
  const AioJsonSplice *a = (const AioJsonSplice *)pa;
  const AioJsonSplice *b = (const AioJsonSplice *)pb;
  if (a->start < b->start) return -1;
  if (a->start > b->start) return 1;
  if (a->end < b->end) return -1;
  if (a->end > b->end) return 1;
  return 0;
}

static char *hub3NntpAplicarPatchesLocal(const AioJsonDoc *doc, const AioJsonPatchList *patches) {
  if (!doc || !doc->src || !patches || !patches->count) return NULL;
  AioJsonSplice *sorted = (AioJsonSplice *)malloc(patches->count * sizeof *sorted);
  if (!sorted) return NULL;
  memcpy(sorted, patches->items, patches->count * sizeof *sorted);
  qsort(sorted, patches->count, sizeof *sorted, hub3NntpCmpSplice);

  size_t total = doc->len;
  for (size_t i = 0; i < patches->count; i++) {
    if (sorted[i].end > doc->len || sorted[i].start > sorted[i].end ||
        (i && sorted[i].start < sorted[i - 1].end)) {
      free(sorted);
      return NULL;
    }
    total -= sorted[i].end - sorted[i].start;
    total += sorted[i].replLen;
  }

  char *out = (char *)malloc(total + 1u);
  if (!out) {
    free(sorted);
    return NULL;
  }
  size_t cursor = 0u, wpos = 0u;
  for (size_t i = 0; i < patches->count; i++) {
    size_t keep = sorted[i].start - cursor;
    if (keep) memcpy(out + wpos, doc->src + cursor, keep);
    wpos += keep;
    if (sorted[i].replLen) memcpy(out + wpos, sorted[i].repl, sorted[i].replLen);
    wpos += sorted[i].replLen;
    cursor = sorted[i].end;
  }
  if (doc->len > cursor) {
    memcpy(out + wpos, doc->src + cursor, doc->len - cursor);
    wpos += doc->len - cursor;
  }
  out[wpos] = '\0';
  free(sorted);
  return out;
}

static char *hub3NntpObjetoMesclado(const char *raw, size_t rawLen, const HubNntpServidor *s) {
  if (!raw || !rawLen) return hub3NntpObjetoCanonico(s);
  AioJsonArena a;
  AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return NULL;
  if (aiojson_parse(&a, raw, rawLen, &d) != AIOJSON_OK || !d.root || d.root->type != AIOJSON_OBJECT) {
    if (a.buf && a.used) hubWipeMem(a.buf, a.used);
    aiojson_arena_free(&a);
    return NULL;
  }

  AioJsonPatchList patches;
  aiojson_patch_init(&patches);
  char *hostLit = NULL, *userLit = NULL, *passLit = NULL;
  char portBuf[32], connBuf[32];
  int ok = aiojson_encode_string(&a, s->host, &hostLit) &&
           aiojson_encode_string(&a, s->username, &userLit) &&
           aiojson_encode_string(&a, s->password, &passLit);
  if (ok) ok = aiojson_patch_set_key(&d, d.root, "host", hostLit, &patches);
  snprintf(portBuf, sizeof portBuf, "%d", s->port);
  if (ok) ok = aiojson_patch_set_key(&d, d.root, "port", portBuf, &patches);
  if (ok) ok = hub3NntpPatchChave(&d, d.root, "ssl", "tls", s->ssl ? "true" : "false", &patches);
  if (ok) ok = hub3NntpPatchChave(&d, d.root, "username", "user", userLit, &patches);
  if (ok) ok = hub3NntpPatchChave(&d, d.root, "password", "pass", passLit, &patches);
  snprintf(connBuf, sizeof connBuf, "%d", s->maxConnections);
  if (ok) ok = hub3NntpPatchChave(&d, d.root, "maxConnections", "connections", connBuf, &patches);
  if (ok) ok = hub3NntpPatchChave(&d, d.root, "isBackup", "backup", s->isBackup ? "true" : "false", &patches);

  char *out = NULL;
  if (ok) {
    out = hub3NntpAplicarPatchesLocal(&d, &patches);
    if (out) {
      AioJsonDoc check;
      if (aiojson_parse(&a, out, strlen(out), &check) != AIOJSON_OK) {
        free(out);
        out = NULL;
      }
    }
  }
  aiojson_patch_free(&patches);
  if (a.buf && a.used) hubWipeMem(a.buf, a.used);
  aiojson_arena_free(&a);
  return out;
}

static char hub3NntpPrimeiroChar(const char *raw, size_t len) {
  if (!raw) return '\0';
  for (size_t i = 0; i < len; i++) {
    if (raw[i] != ' ' && raw[i] != '\t' && raw[i] != '\r' && raw[i] != '\n') return raw[i];
  }
  return '\0';
}

static int hub3NntpReindexarOrigemJson(const char *json, size_t len,
                                          const int *positions, int visibleCount) {
  AioJsonArena a;
  AioJsonDoc d;
  int ok = 0;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  if (aiojson_parse(&a, json, len, &d) == AIOJSON_OK && d.root && d.root->type == AIOJSON_ARRAY) {
    ok = hub3NntpGuardarOrigemJson(&d, d.root);
    if (ok) {
      for (int i = 0; i < hub3Nntp.lista.count; i++) {
        int pos = (positions && i < visibleCount) ? positions[i] : i;
        hub3Nntp.lista.itens[i].origemIdx = pos;
        if (pos >= 0 && (size_t)pos < hub3Nntp.origemCount) hub3Nntp.origemConhecida[pos] = 1u;
      }
      if (hub3Nntp.lista.temBackupRem) hub3Nntp.lista.backupRem.origemIdx = -1;
    }
  }
  if (a.buf && a.used) hubWipeMem(a.buf, a.used);
  aiojson_arena_free(&a);
  return ok;
}

static int hub3NntpEscreverServidor(Jsw *w, const HubNntpServidor *s) {
  const char *origRaw = NULL;
  size_t origLen = 0u;
  if (s->origemIdx >= 0 && (size_t)s->origemIdx < hub3Nntp.origemCount &&
      hub3Nntp.origemRaw && hub3Nntp.origemRaw[s->origemIdx]) {
    origRaw = hub3Nntp.origemRaw[s->origemIdx];
    origLen = hub3Nntp.origemLen[s->origemIdx];
  }
  char first = hub3NntpPrimeiroChar(origRaw, origLen);
  if (s->formatoUri || first == '"') {
    char uri[512];
    int ok = hubNntpFormatarUri(s, uri, sizeof uri);
    if (ok) jsw_str(w, uri);
    hubWipeMem(uri, sizeof uri);
    return ok;
  }

  char *objRaw = (origRaw && first == '{') ? hub3NntpObjetoMesclado(origRaw, origLen, s)
                                           : hub3NntpObjetoCanonico(s);
  if (!objRaw) return 0;
  jsw_bruto(w, objRaw);
  hubWipeMem(objRaw, strlen(objRaw) + 1u);
  free(objRaw);
  return 1;
}

static int hub3NntpSequenciaEstavel(void) {
  int last = -1;
  int seen = 0;
  for (int i = 0; i < hub3Nntp.lista.count; i++) {
    int idx = hub3Nntp.lista.itens[i].origemIdx;
    if (idx < 0) continue;
    if (seen && idx <= last) return 0;
    last = idx;
    seen = 1;
  }
  return 1;
}

static int hub3NntpSalvarJson(void) {
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s",
             i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!hub3Nntp.serversPath[0] || !editViewSrc(NULL)) return 1;

  int visibleCount = hub3Nntp.lista.count;
  int *positions = visibleCount ? (int *)calloc((size_t)visibleCount, sizeof(int)) : NULL;
  unsigned char *emitted = visibleCount ? (unsigned char *)calloc((size_t)visibleCount, 1u) : NULL;
  unsigned char *referenced = hub3Nntp.origemCount ? (unsigned char *)calloc(hub3Nntp.origemCount, 1u) : NULL;
  if ((visibleCount && (!positions || !emitted)) || (hub3Nntp.origemCount && !referenced)) {
    free(positions);
    free(emitted);
    free(referenced);
    return 0;
  }
  for (int i = 0; i < visibleCount; i++) positions[i] = -1;
  for (int i = 0; i < visibleCount; i++) {
    int idx = hub3Nntp.lista.itens[i].origemIdx;
    if (idx >= 0 && (size_t)idx < hub3Nntp.origemCount) referenced[idx] = 1u;
  }
  if (hub3Nntp.lista.temBackupRem) {
    int idx = hub3Nntp.lista.backupRem.origemIdx;
    if (idx >= 0 && (size_t)idx < hub3Nntp.origemCount) referenced[idx] = 1u;
  }

  Jsw w;
  jsw_iniciar(&w);
  jsw_arr_ini(&w);
  int ok = 1;
  int outPos = 0;
  int stable = hub3NntpSequenciaEstavel();

  if (stable && hub3Nntp.origemRaw && hub3Nntp.origemCount) {
    for (size_t idx = 0; ok && idx < hub3Nntp.origemCount; idx++) {
      int vis = -1;
      for (int i = 0; i < visibleCount; i++) {
        if (!emitted[i] && hub3Nntp.lista.itens[i].origemIdx == (int)idx) {
          vis = i;
          break;
        }
      }
      if (vis >= 0) {
        ok = hub3NntpEscreverServidor(&w, &hub3Nntp.lista.itens[vis]);
        positions[vis] = outPos++;
        emitted[vis] = 1u;
      } else if (hub3Nntp.origemConhecida && hub3Nntp.origemConhecida[idx]) {
        /* removido: não reemite */
      } else if (hub3Nntp.origemRaw[idx] && !(referenced && referenced[idx])) {
        jsw_bruto(&w, hub3Nntp.origemRaw[idx]);
        outPos++;
      } else if (referenced && referenced[idx]) {
        /* backup da remoção em andamento: omitido do JSON salvo */
      } else if (hub3Nntp.origemRaw[idx]) {
        jsw_bruto(&w, hub3Nntp.origemRaw[idx]);
        outPos++;
      }
    }
    for (int i = 0; ok && i < visibleCount; i++) {
      if (emitted[i]) continue;
      ok = hub3NntpEscreverServidor(&w, &hub3Nntp.lista.itens[i]);
      positions[i] = outPos++;
      emitted[i] = 1u;
    }
  } else {
    for (int i = 0; ok && i < visibleCount; i++) {
      ok = hub3NntpEscreverServidor(&w, &hub3Nntp.lista.itens[i]);
      positions[i] = outPos++;
      emitted[i] = 1u;
    }
    if (ok && hub3Nntp.origemRaw) {
      for (size_t idx = 0; idx < hub3Nntp.origemCount; idx++) {
        if (!hub3Nntp.origemRaw[idx]) continue;
        if ((referenced && referenced[idx]) ||
            (hub3Nntp.origemConhecida && hub3Nntp.origemConhecida[idx])) continue;
        jsw_bruto(&w, hub3Nntp.origemRaw[idx]);
        outPos++;
      }
    }
  }
  jsw_arr_fim(&w);

  const char *raw = jsw_texto_final(&w);
  if (!ok || !raw) {
    if (w.p && w.n) hubWipeMem(w.p, w.n);
    jsw_livre(&w);
    free(positions);
    free(emitted);
    free(referenced);
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Não foi possível atualizar. Tente novamente."));
    return 0;
  }

  char *rawCopy = hub3NntpDupRaw(raw, strlen(raw));
  if (!rawCopy) {
    if (w.p && w.n) hubWipeMem(w.p, w.n);
    jsw_livre(&w);
    free(positions);
    free(emitted);
    free(referenced);
    return 0;
  }
  ok = editSetRawPath(hub3Nntp.serversPath, rawCopy);
  size_t rawCopyLen = strlen(rawCopy);
  if (ok) (void)hub3NntpReindexarOrigemJson(rawCopy, rawCopyLen, positions, visibleCount);
  hubWipeMem(rawCopy, rawCopyLen + 1u);
  free(rawCopy);
  if (w.p && w.n) hubWipeMem(w.p, w.n);
  jsw_livre(&w);
  free(positions);
  free(emitted);
  free(referenced);
  return ok;
}

static void hub3NntpAbrirEditor(int idx) {
  hub3NntpFecharQr();
  hubNntpCancelarRemocao(&hub3Nntp.lista);
  hub3Nntp.modo = HUB3_NNTP_MODO_EDIT;
  hub3Nntp.editIdx = idx;
  hub3Nntp.editErr = HUB_NNTP_OK;
  hub3Nntp.focoPainel = 0;
  hub3Nntp.focoAcao = 0;
  hub3Nntp.editCampo = 0;
  hub3Nntp.kbdCampo = -1;
  hubToggleAnimReset(&hub3Nntp.toggleAnim);
  if (idx >= 0 && idx < hub3Nntp.lista.count) {
    hub3Nntp.editBuf = hub3Nntp.lista.itens[idx];
  } else {
    hubNntpPadrao(&hub3Nntp.editBuf);
    hub3Nntp.editBuf.formatoUri = hub3Nntp.formatoUri;
    hub3Nntp.editBuf.isBackup = (hub3Nntp.lista.count > 0) ? 1 : 0;
  }
  hubToggleSync(&hub3Nntp.toggleAnim, 1u, hub3Nntp.editBuf.ssl);
}

static void hub3NntpAbrirQrSenhaSePossivel(Uint32 agora) {
  if (hub3Nntp.qrAtivo || hubReadOnlyWgt() || !celular_disponivel()) return;
  celular_fechar();
  if (celular_abrir(i18n("Senha")) && celular_estado() == CEL_ESPERANDO) {
    hub3Nntp.qrAtivo = 1;
    hub3Nntp.qrIniMs = agora ? agora : 1u;
  }
}

static int hub3NntpReordenarFocado(int delta) {
  int cnt = hub3Nntp.lista.count;
  if (cnt <= 1 || hub3Nntp.focoLista < 0 || hub3Nntp.focoLista >= cnt) return 0;
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s",
             i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  int oldIdx = hub3Nntp.focoLista;
  int latMov = hub3Nntp.lastLatencyMs[oldIdx];
  int newIdx = hubNntpListaReordenar(&hub3Nntp.lista, oldIdx, delta, 0);
  if (newIdx >= 0 && newIdx != oldIdx) {
    hub3Nntp.lastLatencyMs[oldIdx] = hub3Nntp.lastLatencyMs[newIdx];
    hub3Nntp.lastLatencyMs[newIdx] = latMov;
    if (hub3Nntp.formatoUri) {
      for (int i = 0; i < hub3Nntp.lista.count; i++) {
        hub3Nntp.lista.itens[i].isBackup = (i > 0) ? 1 : 0;
      }
    }
    hub3Nntp.focoLista = newIdx;
    hub3ScrollKeepMargin(hub3Nntp.focoLista, cnt + 2, HUB3_NNTP_VIS_ROWS, &hub3Nntp.scrollAlvo);
    (void)hub3NntpSalvarJson();
    return 1;
  }
  return 0;
}

static void hub3NntpAbrirTecladoCampo(int campoIdx) {
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s",
             i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return;
  }
  hub3Nntp.kbdCampo = campoIdx;
  if (campoIdx == HUB3_NNTP_CAMPO_HOST) {
    teclado_abrir_com(i18n("Endereço"), "news.provider.example", 120,
                      AIO_ALFA_TEXTO, hub3Nntp.editBuf.host);
    teclado_mascarar(0);
  } else if (campoIdx == HUB3_NNTP_CAMPO_PORTA) {
    char pbuf[16];
    snprintf(pbuf, sizeof pbuf, "%d", hub3Nntp.editBuf.port);
    teclado_abrir_com(i18n("Porta"), "1..65535", 5, HUB3_ALFA_NUM, pbuf);
    teclado_mascarar(0);
  } else if (campoIdx == HUB3_NNTP_CAMPO_USUARIO) {
    teclado_abrir_com(i18n("Usuário"), i18n("Usuário"), 90,
                      AIO_ALFA_TEXTO, hub3Nntp.editBuf.username);
    teclado_mascarar(0);
  } else if (campoIdx == HUB3_NNTP_CAMPO_SENHA) {
    hub3NntpFecharQr();
    teclado_abrir_com(i18n("Senha"), i18n("Credenciais ocultas"), 190,
                      AIO_ALFA_SENHA, NULL);
    teclado_mascarar(1);
    teclado_tipo(TECLADO_TIPO_SENHA);
    teclado_segredo(1);
  } else if (campoIdx == HUB3_NNTP_CAMPO_CONEXOES) {
    char cbuf[16];
    snprintf(cbuf, sizeof cbuf, "%d", hub3Nntp.editBuf.maxConnections);
    teclado_abrir_com(i18n("Conexões"), i18n("De 1 a 50"), 2, HUB3_ALFA_NUM, cbuf);
    teclado_mascarar(0);
  } else {
    hub3Nntp.kbdCampo = -1;
  }
}

static void hub3NntpAplicarTextoCampo(int campoIdx, const char *txt) {
  if (!txt) return;
  hub3Nntp.editErr = HUB_NNTP_OK;
  if (campoIdx == HUB3_NNTP_CAMPO_HOST) {
    if (!hubNntpValidarHost(txt)) {
      hub3Nntp.editErr = HUB_NNTP_ERR_HOST;
      snprintf(mensagem, sizeof mensagem, "%s", i18n("endereço inválido"));
      return;
    }
    snprintf(hub3Nntp.editBuf.host, sizeof hub3Nntp.editBuf.host, "%s", txt);
  } else if (campoIdx == HUB3_NNTP_CAMPO_PORTA) {
    char *end = NULL;
    long v = strtol(txt, &end, 10);
    if (!end || end == txt || *end != '\0' || !hubNntpValidarPorta((int)v)) {
      hub3Nntp.editErr = HUB_NNTP_ERR_PORTA;
      snprintf(mensagem, sizeof mensagem, "%s",
               i18n("Porta inválida. Use um valor entre 1 e 65535."));
      return;
    }
    hub3Nntp.editBuf.port = (int)v;
  } else if (campoIdx == HUB3_NNTP_CAMPO_USUARIO) {
    snprintf(hub3Nntp.editBuf.username, sizeof hub3Nntp.editBuf.username, "%s", txt);
  } else if (campoIdx == HUB3_NNTP_CAMPO_SENHA) {
    snprintf(hub3Nntp.editBuf.password, sizeof hub3Nntp.editBuf.password, "%s", txt);
  } else if (campoIdx == HUB3_NNTP_CAMPO_CONEXOES) {
    char *end = NULL;
    long v = strtol(txt, &end, 10);
    if (!end || end == txt || *end != '\0' || !hubNntpValidarConexoes((int)v)) {
      hub3Nntp.editErr = HUB_NNTP_ERR_CONEXOES;
      snprintf(mensagem, sizeof mensagem, "%s",
               i18n("Conexões inválidas. Use um valor entre 1 e 50."));
      return;
    }
    hub3Nntp.editBuf.maxConnections = (int)v;
  }

  if (hub3Nntp.editIdx >= 0 && hub3Nntp.editIdx < hub3Nntp.lista.count) {
    HubNntpErr e = hubNntpListaAtualizar(&hub3Nntp.lista, hub3Nntp.editIdx,
                                         &hub3Nntp.editBuf, hubReadOnlyWgt());
    if (e == HUB_NNTP_OK) (void)hub3NntpSalvarJson();
    else hub3Nntp.editErr = e;
  }
}

static void hub3NntpPtrFoco(int a, int b) {
  if (!hub3Nntp.aberto) return;
  if (hub3Nntp.modo == HUB3_NNTP_MODO_LISTA) {
    if (b == 0) {
      hub3Nntp.focoPainel = 0;
      hub3Nntp.focoLista = a;
    } else {
      hub3Nntp.focoPainel = 1;
      hub3Nntp.focoAcao = a;
    }
  } else {
    if (b == 0) {
      hub3Nntp.focoPainel = 0;
      if (hub3Nntp.editCampo != a) hubNntpCancelarRemocao(&hub3Nntp.lista);
      hub3Nntp.editCampo = a;
    } else {
      hub3Nntp.focoPainel = 1;
      hub3Nntp.focoAcao = a;
    }
  }
}

static void hub3NntpPtrClick(int a, int b) {
  hub3NntpPtrFoco(a, b);
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  (void)hub3NntpEvento(&ev);
}

HUB3_API int hub3NntpAbrir(int svcIdx, const char *serversPath) {
  hub3NntpFecharQr();
  hubNntpLimparServidor(&hub3Nntp.editBuf);
  hubNntpListaLimpar(&hub3Nntp.lista);
  memset(&hub3Nntp, 0, sizeof hub3Nntp);
  hub3Nntp.aberto = 1;
  hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
  hub3Nntp.svcIdx = svcIdx;
  hub3Nntp.editIdx = -1;
  hub3Nntp.kbdCampo = -1;
  if (serversPath && serversPath[0]) {
    snprintf(hub3Nntp.serversPath, sizeof hub3Nntp.serversPath, "%s", serversPath);
  } else if (svcIdx >= 0) {
    snprintf(hub3Nntp.serversPath, sizeof hub3Nntp.serversPath,
             "services.%d.credentials.servers", svcIdx);
  }
  hubToggleAnimReset(&hub3Nntp.toggleAnim);
  hubRepeatReset(&hub3Nntp.repeat);
  hub3NntpCarregarJson(hub3Nntp.serversPath);
  hub3NntpDetectarAddonsUsenet(hub3Nntp.usedByAddons, sizeof hub3Nntp.usedByAddons);
  hub3Nntp.focoLista = 0;
  hub3Nntp.focoPainel = 0;
  hub3Nntp.focoAnim[0] = 1.0f;
  return 1;
}

HUB3_API void hub3NntpFechar(void) {
  hub3NntpFecharQr();
  hubNntpLimparServidor(&hub3Nntp.editBuf);
  hubNntpListaLimpar(&hub3Nntp.lista);
  hub3NntpLimparOrigemJson();
  hub3Nntp.aberto = 0;
  hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
  hub3Nntp.editIdx = -1;
  hub3Nntp.kbdCampo = -1;
  hubRepeatReset(&hub3Nntp.repeat);
}

HUB3_API int hub3NntpAberto(void) {
  return hub3Nntp.aberto;
}

HUB3_API int hub3NntpDesfazerRemocao(void) {
  if (!hub3Nntp.aberto || hubReadOnlyWgt()) return 0;
  if (!hubNntpDesfazerRemocao(&hub3Nntp.lista, 0)) return 0;
  hub3Nntp.focoLista = hub3Nntp.lista.foco >= 0 ? hub3Nntp.lista.foco : 0;
  (void)hub3NntpSalvarJson();
  return 1;
}

HUB3_API int hub3NntpEvento(const SDL_Event *e) {
  if (!hub3Nntp.aberto || !e || e->type != SDL_KEYDOWN) return 0;

  if (teclado_aberto()) {
    teclado_evento(e);
    return 1;
  }

  Uint32 agora = e->key.timestamp ? e->key.timestamp : SDL_GetTicks();
  SDL_Keycode k = e->key.keysym.sym;

  /* Back key handling */
  if (nv_tecla_voltar(e)) {
    if (hub3Nntp.modo == HUB3_NNTP_MODO_EDIT) {
      /* HS-08: Back while armed cancels pending removal without mutating list! */
      if (hub3Nntp.lista.confirmarRemId != 0u) {
        hubNntpCancelarRemocao(&hub3Nntp.lista);
        return 1;
      }
      hub3NntpFecharQr();
      hubNntpLimparServidor(&hub3Nntp.editBuf);
      hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
      hub3Nntp.editIdx = -1;
      hub3Nntp.editErr = HUB_NNTP_OK;
      hub3Nntp.focoPainel = 0;
      if (hub3Nntp.lista.count <= 0) hub3Nntp.focoLista = 0;
      else if (hub3Nntp.focoLista >= hub3Nntp.lista.count) {
        hub3Nntp.focoLista = hub3Nntp.lista.count - 1;
      }
      return 1;
    }
    hub3NntpFechar();
    return 1;
  }

  HubDir dir = hub3KeyToDir(k);
  if (dir != HUB_DIR_NONE) {
    if (!hubRepeatPermitir(&hub3Nntp.repeat, dir, agora, e->key.repeat)) return 1;
  }

  /* ---- LISTA MODE (HS-05 & HS-07) ---- */
  if (hub3Nntp.modo == HUB3_NNTP_MODO_LISTA) {
    int cnt = hub3Nntp.lista.count;
    if (cnt == 0) {
      /* HS-07 empty state: 0 = CTA Adicionar servidor (left), 1 = Editar no celular (inspector) */
      if (k == SDLK_RIGHT) {
        hub3Nntp.focoPainel = 1;
        hub3Nntp.focoAcao = 0;
        return 1;
      }
      if (k == SDLK_LEFT) {
        hub3Nntp.focoPainel = 0;
        return 1;
      }
      if (hub3IsOkKey(k) && !e->key.repeat) {
        if (hubReadOnlyWgt()) {
          snprintf(mensagem, sizeof mensagem, "%s",
                   i18n("Edição autenticada indisponível neste transporte (.wgt)."));
          return 1;
        }
        if (hub3Nntp.focoPainel == 0) {
          hub3NntpAbrirEditor(-1);
        } else {
          hub3NntpAbrirQrSenhaSePossivel(agora);
        }
      }
      return 1;
    }

    int totalRows = cnt + 2; /* servers + Adicionar servidor + Editar no celular */
    if (hub3Nntp.focoPainel == 0) {
      if (k == SDLK_UP) {
        if (hub3Nntp.focoLista > 0) {
          hub3Nntp.focoLista--;
          hub3ScrollKeepMargin(hub3Nntp.focoLista, totalRows, HUB3_NNTP_VIS_ROWS, &hub3Nntp.scrollAlvo);
        }
        return 1;
      }
      if (k == SDLK_DOWN) {
        if (hub3Nntp.focoLista + 1 < totalRows) {
          hub3Nntp.focoLista++;
          hub3ScrollKeepMargin(hub3Nntp.focoLista, totalRows, HUB3_NNTP_VIS_ROWS, &hub3Nntp.scrollAlvo);
        }
        return 1;
      }
      if (k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) {
        (void)hub3NntpReordenarFocado(k == SDLK_PAGEUP ? -1 : +1);
        return 1;
      }
      if (k == SDLK_RIGHT && hub3Nntp.focoLista < cnt) {
        hub3Nntp.focoPainel = 1;
        hub3Nntp.focoAcao = (cnt > 1) ? 0 : 1;
        return 1;
      }
      if (hub3IsOkKey(k) && !e->key.repeat) {
        if (hub3Nntp.focoLista < cnt) {
          hub3NntpAbrirEditor(hub3Nntp.focoLista);
        } else if (hub3Nntp.focoLista == cnt) {
          if (hubReadOnlyWgt()) {
            snprintf(mensagem, sizeof mensagem, "%s",
                     i18n("Edição autenticada indisponível neste transporte (.wgt)."));
          } else {
            hub3NntpAbrirEditor(-1);
          }
        } else {
          if (!hubReadOnlyWgt()) hub3NntpAbrirQrSenhaSePossivel(agora);
          else snprintf(mensagem, sizeof mensagem, "%s",
                        i18n("Edição autenticada indisponível neste transporte (.wgt)."));
        }
      }
      return 1;
    }

    /* Inspector actions for selected server (0 = Subir/Descer na ordem, 1 = Testar servidor) */
    if (k == SDLK_LEFT) {
      if (hub3Nntp.focoAcao == 1 && cnt > 1) hub3Nntp.focoAcao = 0;
      else hub3Nntp.focoPainel = 0;
      return 1;
    }
    if (k == SDLK_RIGHT) {
      if (hub3Nntp.focoAcao == 0) hub3Nntp.focoAcao = 1;
      return 1;
    }
    if (hub3IsOkKey(k) && !e->key.repeat) {
      if (hub3Nntp.focoAcao == 0 && cnt > 1) {
        int delta = (hub3Nntp.focoLista > 0) ? -1 : +1;
        (void)hub3NntpReordenarFocado(delta);
      } else if (hub3Nntp.focoAcao == 1) {
        startQueryPedido(AIO_OP_HEALTH_TEST);
        hubToastMostrar(i18n("Testando o Usenet"), 0, agora);
      }
      return 1;
    }
    return 1;
  }

  /* ---- EDIT MODE (HS-06 & HS-08) ---- */
  if (hub3Nntp.focoPainel == 1) {
    if (k == SDLK_LEFT) {
      hub3Nntp.focoPainel = 0;
      return 1;
    }
    if (hub3IsOkKey(k) && !e->key.repeat) {
      if (hub3Nntp.editCampo == HUB3_NNTP_CAMPO_SENHA) {
        hub3NntpAbrirTecladoCampo(HUB3_NNTP_CAMPO_SENHA);
      }
      return 1;
    }
    return 1;
  }

  if (k == SDLK_UP) {
    if (hub3Nntp.lista.confirmarRemId != 0u) hubNntpCancelarRemocao(&hub3Nntp.lista);
    if (hub3Nntp.editCampo > 0) {
      hub3Nntp.editCampo--;
      if (hub3Nntp.editCampo == HUB3_NNTP_CAMPO_SENHA) hub3NntpAbrirQrSenhaSePossivel(agora);
      else hub3NntpFecharQr();
    }
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (hub3Nntp.lista.confirmarRemId != 0u) hubNntpCancelarRemocao(&hub3Nntp.lista);
    if (hub3Nntp.editCampo < HUB3_NNTP_CAMPO_FINAL) {
      hub3Nntp.editCampo++;
      if (hub3Nntp.editCampo == HUB3_NNTP_CAMPO_SENHA) hub3NntpAbrirQrSenhaSePossivel(agora);
      else hub3NntpFecharQr();
    }
    return 1;
  }
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && hub3Nntp.editCampo == HUB3_NNTP_CAMPO_CONEXOES) {
    if (hubReadOnlyWgt()) {
      snprintf(mensagem, sizeof mensagem, "%s",
               i18n("Edição autenticada indisponível neste transporte (.wgt)."));
      return 1;
    }
    int next = hub3Nntp.editBuf.maxConnections + (k == SDLK_RIGHT ? 1 : -1);
    if (next < HUB_NNTP_CONN_MIN) next = HUB_NNTP_CONN_MIN;
    if (next > HUB_NNTP_CONN_MAX) next = HUB_NNTP_CONN_MAX;
    hub3Nntp.editBuf.maxConnections = next;
    hub3Nntp.editErr = HUB_NNTP_OK;
    if (hub3Nntp.editIdx >= 0) {
      if (hubNntpListaAtualizar(&hub3Nntp.lista, hub3Nntp.editIdx, &hub3Nntp.editBuf, 0) == HUB_NNTP_OK) {
        (void)hub3NntpSalvarJson();
      }
    }
    return 1;
  }
  if (k == SDLK_RIGHT && hub3Nntp.editCampo == HUB3_NNTP_CAMPO_SENHA) {
    hub3Nntp.focoPainel = 1;
    hub3Nntp.focoAcao = 0;
    return 1;
  }

  if (hub3IsOkKey(k) && !e->key.repeat) {
    if (hubReadOnlyWgt()) {
      snprintf(mensagem, sizeof mensagem, "%s",
               i18n("Edição autenticada indisponível neste transporte (.wgt)."));
      return 1;
    }
    int c = hub3Nntp.editCampo;
    if (c == HUB3_NNTP_CAMPO_HOST || c == HUB3_NNTP_CAMPO_PORTA ||
        c == HUB3_NNTP_CAMPO_USUARIO || c == HUB3_NNTP_CAMPO_SENHA ||
        c == HUB3_NNTP_CAMPO_CONEXOES) {
      hub3NntpAbrirTecladoCampo(c);
    } else if (c == HUB3_NNTP_CAMPO_SSL) {
      hub3Nntp.editBuf.ssl = !hub3Nntp.editBuf.ssl;
      hubToggleDefinir(&hub3Nntp.toggleAnim, 1u, hub3Nntp.editBuf.ssl);
      if (hub3Nntp.editIdx >= 0 &&
          hubNntpListaAtualizar(&hub3Nntp.lista, hub3Nntp.editIdx, &hub3Nntp.editBuf, 0) == HUB_NNTP_OK) {
        (void)hub3NntpSalvarJson();
      }
    } else if (c == HUB3_NNTP_CAMPO_PRIORIDADE) {
      /* Pure URI format (nntp(s)://.../<connections>) encodes priority strictly by list order. */
      if (hub3Nntp.editBuf.formatoUri || hub3Nntp.formatoUri) {
        snprintf(mensagem, sizeof mensagem, "%s",
                 i18n("Usados em ordem: se o primeiro falhar, o próximo assume."));
        return 1;
      }
      hub3Nntp.editBuf.isBackup = !hub3Nntp.editBuf.isBackup;
      if (hub3Nntp.editIdx >= 0 &&
          hubNntpListaAtualizar(&hub3Nntp.lista, hub3Nntp.editIdx, &hub3Nntp.editBuf, 0) == HUB_NNTP_OK) {
        (void)hub3NntpSalvarJson();
      }
    } else if (c == HUB3_NNTP_CAMPO_FINAL) {
      if (hub3Nntp.editIdx >= 0) {
        /* HS-08: 2-step deletion confirmation */
        int rem = hubNntpConfirmarRemocao(&hub3Nntp.lista, hub3Nntp.editIdx, 0);
        if (rem == 1) {
          /* Shift cached latencies to match removed slot */
          for (int i = hub3Nntp.editIdx; i + 1 < HUB_NNTP_MAX; i++) {
            hub3Nntp.lastLatencyMs[i] = hub3Nntp.lastLatencyMs[i + 1];
          }
          hub3Nntp.lastLatencyMs[HUB_NNTP_MAX - 1] = 0;
          (void)hub3NntpSalvarJson();
          hub3NntpFecharQr();
          hubNntpLimparServidor(&hub3Nntp.editBuf);
          hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
          hub3Nntp.editIdx = -1;
          hub3Nntp.focoLista = hub3Nntp.lista.foco >= 0 ? hub3Nntp.lista.foco : 0;
          hubToastMostrar(i18n("Servidor removido"), 1, agora);
        }
      } else {
        /* Adding new server: validate host/port/connections before inserting */
        HubNntpErr err = hubNntpListaAdicionar(&hub3Nntp.lista, &hub3Nntp.editBuf, 0);
        hub3Nntp.editErr = err;
        if (err == HUB_NNTP_OK) {
          (void)hub3NntpSalvarJson();
          hub3NntpFecharQr();
          hubNntpLimparServidor(&hub3Nntp.editBuf);
          hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
          hub3Nntp.editIdx = -1;
          hub3Nntp.focoLista = hub3Nntp.lista.foco >= 0 ? hub3Nntp.lista.foco : 0;
          hubToastMostrar(i18n("Adicionado ao rascunho"), 0, agora);
        } else if (err == HUB_NNTP_ERR_PORTA) {
          snprintf(mensagem, sizeof mensagem, "%s",
                   i18n("Porta inválida. Use um valor entre 1 e 65535."));
        } else if (err == HUB_NNTP_ERR_CONEXOES) {
          snprintf(mensagem, sizeof mensagem, "%s",
                   i18n("Conexões inválidas. Use um valor entre 1 e 50."));
        } else if (err == HUB_NNTP_ERR_HOST) {
          snprintf(mensagem, sizeof mensagem, "%s", i18n("endereço inválido"));
        }
      }
    }
    return 1;
  }
  return 1;
}

HUB3_API void hub3NntpAtualizar(float dt, Uint32 agora) {
  if (!hub3Nntp.aberto) return;
  int red = hubReduzido();
  dt = hubDtSanitizar(dt);

  if (hub3Nntp.kbdCampo >= 0) {
    int r = teclado_resultado();
    if (r == TECLADO_PRONTO) {
      int camp = hub3Nntp.kbdCampo;
      hub3Nntp.kbdCampo = -1;
      char valBuf[256];
      snprintf(valBuf, sizeof valBuf, "%s", teclado_texto());
      teclado_esquecer();
      hub3NntpAplicarTextoCampo(camp, valBuf);
      hubWipeMem(valBuf, sizeof valBuf);
    } else if (r == TECLADO_CANCELOU) {
      hub3Nntp.kbdCampo = -1;
      teclado_esquecer();
    }
  }

  /* Receive NNTP password/URI sent from phone QR without ever logging plaintext. */
  if (hub3Nntp.qrAtivo) {
    char secretBuf[512];
    if (celular_pegar(secretBuf, sizeof secretBuf)) {
      if (hub3Nntp.modo == HUB3_NNTP_MODO_EDIT) {
        hub3NntpAplicarTextoCampo(HUB3_NNTP_CAMPO_SENHA, secretBuf);
        hubToastMostrar(i18n("Credencial oculta"), 0, agora);
      } else {
        HubNntpServidor parsed;
        if (hubNntpParseUri(secretBuf, &parsed)) {
          if (hubNntpListaAdicionar(&hub3Nntp.lista, &parsed, hubReadOnlyWgt()) == HUB_NNTP_OK) {
            (void)hub3NntpSalvarJson();
            hub3Nntp.focoLista = hub3Nntp.lista.foco >= 0 ? hub3Nntp.lista.foco : 0;
            hubToastMostrar(i18n("Adicionado ao rascunho"), 0, agora);
          }
          hubNntpLimparServidor(&parsed);
        }
      }
      hubWipeMem(secretBuf, sizeof secretBuf);
      hub3NntpFecharQr();
    } else if (celular_estado() == CEL_EXPIROU || celular_estado() == CEL_FALHOU) {
      hub3NntpFecharQr();
    }
  }

  hubToggleAtualizar(&hub3Nntp.toggleAnim, dt, red);
  int active = -1;
  if (hub3Nntp.focoPainel == 0) {
    active = (hub3Nntp.modo == HUB3_NNTP_MODO_LISTA) ? hub3Nntp.focoLista : hub3Nntp.editCampo;
  }
  hub3AnimFocusArray(hub3Nntp.focoAnim, HUB_NNTP_MAX + 8, active, dt, red);
  if (red) {
    hub3Nntp.scrollAtual = (float)hub3Nntp.scrollAlvo;
  } else {
    float diff = (float)hub3Nntp.scrollAlvo - hub3Nntp.scrollAtual;
    if (fabsf(diff) < 0.005f) hub3Nntp.scrollAtual = (float)hub3Nntp.scrollAlvo;
    else hub3Nntp.scrollAtual += diff * anim_fracao60(dt, 14.0f);
  }
}

static void hub3NntpCena(int foco, int remover) {
  HubPeca *p = hubPeca(HP_NNTP);
  int n = hub3Nntp.lista.count;
  for (int i = 0; i < n && i < HP_ITENS; i++) {
    const HubNntpServidor *s = &hub3Nntp.lista.itens[i];
    int ms = hub3Nntp.lastLatencyMs[i];
    HubPecaItem *it = hubPecaItem(p, s->host, i18n(!i && !s->isBackup ? "Principal" : "Reserva"), 0, 1);
    if (ms > 0) snprintf(it->c, sizeof it->c, "%d ms", ms); else snprintf(it->c, sizeof it->c, "%s", s->ssl ? "SSL" : i18n("sem SSL"));
    it->cor = s->ssl ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
  }
  p->foco = foco < p->n ? foco : -1; p->est = remover;
  hubCenaDesenhar(p, 1.0f);
}
static void hub3NntpDesenharLista(Uint32 agora) {
  int cnt = hub3Nntp.lista.count;
  int red = hubReduzido();
  int ringOk = !hubPerguntaOpen && !lateral;
  float lx = secL + 36.0f;
  float lw = secLW - 72.0f;
  float ix = secFX + HUB_INSP_PAD;
  float iw = secFW - 2.0f * HUB_INSP_PAD;

  hub3CabecalhoEsquerdo(i18n("Servidores NNTP"),
                        i18n("Usados em ordem: se o primeiro falhar, o próximo assume."), 1.0f);

  /* ---- HS-07: Empty state ---- */
  if (cnt == 0) {
    float cx = secL + secLW * 0.5f;
    gfx_icone((GfxRect){ cx - 22.0f, 344.0f, 44.0f, 44.0f }, "aj_server-off",
              GFX_TOK_RGB(NV_C_TEXT_MUTED), 0.9f);
    hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT),
                 i18n("Nenhum servidor NNTP"), cx, 404.0f, secLW - 80.0f,
                 NV_C_TEXT_PRIMARY, 1.0f);
    hubBlocoCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                   i18n("Adicione seu provedor Usenet para baixar direto por NNTP."),
                   cx, 446.0f, secLW - 120.0f, 28.0f, 2, NV_C_GLASS_MUT, 1.0f);

    /* Gate R1 G3: primary CTA in focused magenta accent pill with "+" icon */
    const char *ctaLbl = i18n("Adicionar servidor");
    float ctaW = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), ctaLbl) + 72.0f;
    hub3BotaoAcao(cx - ctaW * 0.5f, 514.0f, 56.0f, ctaLbl, "aj_plus", 1,
                  hub3Nntp.focoPainel == 0, hubReadOnlyWgt(), 1.0f,
                  hub3NntpPtrFoco, hub3NntpPtrClick, 0, 0);

    /* Inspector for HS-07 */
    hub3NntpCena(-1, 0);
    float iy = hub3CabecalhoInspetor(i18n("Servidores NNTP"),
                                     i18n("Peça os dados ao seu provedor Usenet: endereço, porta, usuário e senha."), 1.0f);
    Hub3FatoLinha f0[1] = {
      { i18n("Add-ons que usam"),
        hub3Nntp.usedByAddons[0] ? hub3Nntp.usedByAddons : i18n("Não informado"),
        NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, f0, 1, 1.0f);

    hub3BotaoAcao(ix, 868.0f + HUB_PE, 52.0f, i18n("Editar no celular"), "aj_smartphone", 0,
                  hub3Nntp.focoPainel == 1, hubReadOnlyWgt(), 1.0f,
                  hub3NntpPtrFoco, hub3NntpPtrClick, 0, 1);
    if (ringOk) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Adicionar servidor", "Serviços e credenciais" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
    (void)agora;
    return;
  }

  /* ---- HS-05: Populated server list ---- */
  char capR[64];
  snprintf(capR, sizeof capR, i18n("%d · até %d"), cnt, HUB_NNTP_MAX);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("SERVIDORES")),
              lx, 250.0f, 260.0f, NV_C_TEXT_DIM, 1.0f, 0);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), capR,
              lx + lw, 248.0f, 220.0f, NV_C_TEXT_DIM, 1.0f, 1);

  float listTop = 282.0f;
  float rowH = 74.0f;
  float stride = 82.0f;
  float rx = secL + 16.0f;
  float rw = secLW - 32.0f;
  float viewH = 680.0f + HUB_PE;
  int totalRows = cnt + 2;

  GfxRecorteAnt clip = gfx_recorte_dentro(secL, listTop - 6.0f, secLW, viewH);
  for (int i = 0; i < totalRows; i++) {
    float yy = listTop + ((float)i - hub3Nntp.scrollAtual) * stride;
    if (yy + rowH < listTop - 8.0f || yy > listTop + viewH + 8.0f) continue;

    float f = hub3FocusEase(hub3Nntp.focoAnim[i], red);
    GfxRect rr = { rx, yy, rw, rowH };
    if (f > 0.002f) hubFocusSurface(rr, NV_R_CARD, f, 1.0f, ringOk);

    if (i < cnt) {
      const HubNntpServidor *s = &hub3Nntp.lista.itens[i];
      disco("aj_server", rx + 16.0f, yy + 13.0f, 48.0f);
      char subLine[160], connBuf[48];
      snprintf(connBuf, sizeof connBuf, i18n("%d conexões"), s->maxConnections);
      snprintf(subLine, sizeof subLine, "%d · %s · %s", s->port,
               s->ssl ? "SSL" : i18n("sem SSL"), connBuf);

      float dir = rx + rw - 18.0f;
      gfx_icone((GfxRect){ dir - 18.0f, yy + 27.0f, 20.0f, 20.0f }, "aj_chevron-right",
                GFX_TOK_RGB(NV_C_GLASS_FG), 0.55f);
      dir -= 28.0f;
      int isPrim = (i == 0 && !s->isBackup);
      const char *roleLbl = i18n(isPrim ? "Principal" : "Reserva");
      dir -= hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT), roleLbl,
                         dir, yy + 27.0f, 140.0f, NV_C_GLASS_MUT, 1.0f, 1) + 10.0f;
      unsigned dotTok = s->ssl ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
      hubCor((GfxRect){ dir - 10.0f, yy + 32.0f, 10.0f, 10.0f }, NV_R_PILL, dotTok, 1.0f);
      dir -= 20.0f;

      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), s->host,
                  rx + HUB_LINHA_TX, yy + 13.0f, dir - (rx + 84.0f), NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), subLine,
                  rx + HUB_LINHA_TX, yy + 43.0f, dir - (rx + 84.0f), NV_C_GLASS_MUT, 1.0f, 0);
    } else if (i == cnt) {
      disco("aj_plus", rx + 16.0f, yy + 13.0f, 48.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Adicionar servidor"),
                  rx + HUB_LINHA_TX, yy + 13.0f, rw - 110.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                  i18n("Endereço, porta, usuário e senha"),
                  rx + HUB_LINHA_TX, yy + 43.0f, rw - 110.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      disco("aj_smartphone", rx + 16.0f, yy + 13.0f, 48.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Editar no celular"),
                  rx + HUB_LINHA_TX, yy + 13.0f, rw - 110.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                  i18n("Mais rápido para digitar senhas"),
                  rx + HUB_LINHA_TX, yy + 43.0f, rw - 110.0f, NV_C_GLASS_MUT, 1.0f, 0);
    }
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3NntpPtrFoco, hub3NntpPtrClick, i, 0);
  }
  gfx_recorte_voltar(clip);

  /* Right inspector */
  if (!(hub3Nntp.qrAtivo && celular_url()[0])) hub3NntpCena(hub3Nntp.focoLista, 0);
  if (hub3Nntp.focoLista >= 0 && hub3Nntp.focoLista < cnt) {
    int idx = hub3Nntp.focoLista;
    const HubNntpServidor *s = &hub3Nntp.lista.itens[idx];
    int isPrim = (idx == 0 && !s->isBackup);
    float iy = hub3CabecalhoInspetor(s->host,
      i18n(isPrim ? "Servidor principal. Usado primeiro nas buscas Usenet."
                  : "Servidor reserva. Entra quando o principal não responde ou fica sem conexões."),
      1.0f);

    char portaStr[48], connStr[24], testStr[64];
    snprintf(portaStr, sizeof portaStr, "%d · %s", s->port, s->ssl ? "SSL" : i18n("sem SSL"));
    snprintf(connStr, sizeof connStr, "%d", s->maxConnections);
    if (hub3Nntp.lastLatencyMs[idx] > 0) {
      snprintf(testStr, sizeof testStr, i18n("Conectou em %d ms"), hub3Nntp.lastLatencyMs[idx]);
    } else {
      snprintf(testStr, sizeof testStr, "%s", i18n("Ainda sem teste"));
    }

    Hub3FatoLinha fatos[5] = {
      { i18n("Porta"), portaStr, NV_C_TEXT_PRIMARY },
      { i18n("Conexões"), connStr, NV_C_TEXT_PRIMARY },
      { i18n("Usuário"), s->username[0] ? s->username : i18n("Não informado"), NV_C_TEXT_PRIMARY },
      { i18n("Senha"), s->password[0] ? i18n("•••••••• (oculta)") : i18n("Não informado"), NV_C_TEXT_PRIMARY },
      { i18n("Último teste"), testStr, NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 5, 1.0f);

    float bx = ix;
    float by = 868.0f + HUB_PE;
    if (cnt > 1) {
      int subir = (idx > 0);
      bx += hub3BotaoAcao(bx, by, 52.0f, i18n(subir ? "Subir na ordem" : "Descer na ordem"),
                          subir ? "aj_arrow-up" : "aj_arrow-down", 0,
                          hub3Nntp.focoPainel == 1 && hub3Nntp.focoAcao == 0,
                          hubReadOnlyWgt(), 1.0f, hub3NntpPtrFoco, hub3NntpPtrClick, 0, 1) + 16.0f;
    }
    hub3BotaoAcao(bx, by, 52.0f, i18n("Testar servidor"), "aj_zap", 0,
                  hub3Nntp.focoPainel == 1 && hub3Nntp.focoAcao == 1,
                  hubReadOnlyWgt(), 1.0f, hub3NntpPtrFoco, hub3NntpPtrClick, 1, 1);

    if (ringOk) {
      const char *k[] = { "OK", "CH+ CH−", "Voltar" };
      const char *l[] = { "Editar", "Mudar ordem", "Serviços e credenciais" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else {
    float iy = hub3CabecalhoInspetor(
      i18n(hub3Nntp.focoLista == cnt ? "Adicionar servidor" : "Editar no celular"),
      i18n("Peça os dados ao seu provedor Usenet: endereço, porta, usuário e senha."), 1.0f);
    if (hub3Nntp.qrAtivo && celular_url()[0]) hubQrCard(celular_url(), ix, iy, 198.0f);
    if (ringOk) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Adicionar servidor", "Serviços e credenciais" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  }
}

static void hub3NntpDesenharEditor(Uint32 agora) {
  const HubNntpServidor *s = &hub3Nntp.editBuf;
  int red = hubReduzido();
  int ringOk = !hubPerguntaOpen && !lateral;
  int isEdit = (hub3Nntp.editIdx >= 0);
  int armed = (isEdit && hub3Nntp.lista.confirmarRemId != 0u &&
               hub3Nntp.lista.confirmarRemId == s->id);
  float rx = secL + 16.0f;
  float rw = secLW - 32.0f;
  float ix = secFX + HUB_INSP_PAD;
  float iw = secFW - 2.0f * HUB_INSP_PAD;

  char sub[128];
  if (isEdit) {
    int isPrim = (hub3Nntp.editIdx == 0 && !s->isBackup);
    snprintf(sub, sizeof sub, i18n("Servidor %d de %d · %s"),
             hub3Nntp.editIdx + 1, hub3Nntp.lista.count,
             i18n(isPrim ? "Principal" : "Reserva"));
  } else {
    snprintf(sub, sizeof sub, "%s", i18n("Endereço, porta, usuário e senha"));
  }
  hub3CabecalhoEsquerdo(s->host[0] ? s->host : i18n("Adicionar servidor"), sub, 1.0f);

  static const char *const kFieldIcs[7] = {
    "aj_globe", "aj_sliders-horizontal", "aj_lock", "aj_user",
    "aj_key", "aj_plug", "aj_list-ordered"
  };
  const char *fieldLabels[7] = {
    i18n("Endereço"), i18n("Porta"), "SSL", i18n("Usuário"),
    i18n("Senha"), i18n("Conexões"), i18n("Prioridade")
  };

  float yy = 250.0f;
  for (int i = 0; i < 7; i++) {
    float rh = (i == HUB3_NNTP_CAMPO_CONEXOES) ? 72.0f : 64.0f;
    float f = hub3FocusEase(hub3Nntp.focoAnim[i], red);
    GfxRect rr = { rx, yy, rw, rh };
    if (f > 0.002f) hubFocusSurface(rr, NV_R_CARD, f, 1.0f, ringOk);

    disco(kFieldIcs[i], rx + 16.0f, yy + (rh - 42.0f) * 0.5f, 42.0f);

    if (i == HUB3_NNTP_CAMPO_SSL) {
      hub3ToggleDesenhar(&hub3Nntp.toggleAnim, 1u, rx + rw - 84.0f,
                         yy + (rh - 36.0f) * 0.5f, s->ssl, hubReadOnlyWgt(), 1.0f);
    } else {
      char val[160] = "";
      if (i == HUB3_NNTP_CAMPO_HOST) {
        snprintf(val, sizeof val, "%s", s->host[0] ? s->host : i18n("Não informado"));
      } else if (i == HUB3_NNTP_CAMPO_PORTA) {
        snprintf(val, sizeof val, "%d", s->port);
      } else if (i == HUB3_NNTP_CAMPO_USUARIO) {
        snprintf(val, sizeof val, "%s", s->username[0] ? s->username : i18n("Não informado"));
      } else if (i == HUB3_NNTP_CAMPO_SENHA) {
        /* Password is ALWAYS masked on TV — never plaintext. */
        snprintf(val, sizeof val, "%s", s->password[0] ? HUB_NNTP_MASK : i18n("Não informado"));
      } else if (i == HUB3_NNTP_CAMPO_CONEXOES) {
        snprintf(val, sizeof val, "%d", s->maxConnections);
      } else {
        snprintf(val, sizeof val, "%s", i18n(s->isBackup ? "Reserva" : "Principal"));
      }
      int prioLocked = (i == HUB3_NNTP_CAMPO_PRIORIDADE && (s->formatoUri || hub3Nntp.formatoUri));
      float vw = hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), val,
                             rx + rw - 20.0f, yy + (rh - 24.0f) * 0.5f, 340.0f,
                             prioLocked ? NV_C_GLASS_FG_3 : NV_C_GLASS_FG_2, 1.0f, 1);
      if (prioLocked) {
        gfx_icone((GfxRect){ rx + rw - 20.0f - vw - 26.0f, yy + (rh - 18.0f) * 0.5f, 18.0f, 18.0f },
                  "aj_lock", GFX_TOK_RGB(NV_C_TEXT_MUTED), 0.85f);
      }
    }

    if (i == HUB3_NNTP_CAMPO_CONEXOES) {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), fieldLabels[i],
                  rx + HUB_LINHA_TX, yy + 11.0f, 320.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("De 1 a 50"),
                  rx + HUB_LINHA_TX, yy + 41.0f, 320.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), fieldLabels[i],
                  rx + HUB_LINHA_TX, yy + (rh - 26.0f) * 0.5f, 320.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3NntpPtrFoco, hub3NntpPtrClick, i, 0);
    yy += rh + 6.0f;
  }

  /* Group SERVIDOR + Remover servidor / Adicionar servidor */
  yy += 14.0f;
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("SERVIDOR")),
              secL + 36.0f, yy, 260.0f, NV_C_TEXT_DIM, 1.0f, 0);
  yy += 30.0f;
  {
    float rh = armed ? 74.0f : 64.0f;
    float f = hub3FocusEase(hub3Nntp.focoAnim[HUB3_NNTP_CAMPO_FINAL], red);
    GfxRect rr = { rx, yy, rw, rh };
    if (f > 0.002f) hubFocusSurface(rr, NV_R_CARD, f, 1.0f, ringOk);

    if (isEdit) {
      hubCor((GfxRect){ rx + 16.0f, yy + (rh - 42.0f) * 0.5f, 42.0f, 42.0f },
             NV_R_COMPACT, hubKeyTok(), 1.0f);
      gfx_icone((GfxRect){ rx + 26.0f, yy + (rh - 22.0f) * 0.5f, 22.0f, 22.0f },
                "aj_trash-2", GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.95f);
      if (armed) {
        hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Remover servidor"),
                    rx + HUB_LINHA_TX, yy + 12.0f, rw - 96.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                    i18n("OK de novo para confirmar"),
                    rx + HUB_LINHA_TX, yy + 42.0f, rw - 96.0f, NV_C_PRESSURE_CRIT, 1.0f, 0);
      } else {
        hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Remover servidor"),
                    rx + HUB_LINHA_TX, yy + (rh - 26.0f) * 0.5f, rw - 96.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      }
    } else {
      disco("aj_plus", rx + 16.0f, yy + (rh - 42.0f) * 0.5f, 42.0f);
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Adicionar servidor"),
                  rx + HUB_LINHA_TX, yy + (rh - 26.0f) * 0.5f, rw - 96.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    }
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3NntpPtrFoco, hub3NntpPtrClick,
                  HUB3_NNTP_CAMPO_FINAL, 0);
  }

  /* ---- Right inspector for Editor (HS-06 & HS-08) ---- */
  if (armed || hub3Nntp.editCampo != HUB3_NNTP_CAMPO_SENHA) hub3NntpCena(isEdit ? hub3Nntp.editIdx : -1, armed);
  if (armed) {
    /* HS-08 removal confirmation inspector */
    char remTitle[160];
    snprintf(remTitle, sizeof remTitle, i18n("Remover %s?"), s->host);
    float iy = hub3CabecalhoInspetor(remTitle,
      i18n("Sai do rascunho. Os outros servidores continuam na mesma ordem."), 1.0f);

    int afterCnt = hub3Nntp.lista.count > 0 ? hub3Nntp.lista.count - 1 : 0;
    char depStr[48];
    if (afterCnt == 1) snprintf(depStr, sizeof depStr, "%s", i18n("1 servidor"));
    else snprintf(depStr, sizeof depStr, i18n("%d servidores"), afterCnt);

    Hub3FatoLinha fatos[2] = {
      { i18n("Depois"), depStr, NV_C_TEXT_PRIMARY },
      { i18n("Desfazer"), i18n("Desfazer"), NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 2, 1.0f);

    if (ringOk) {
      const char *k[] = { "OK", "▲", "Voltar" };
      const char *l[] = { "Remover", "Cancelar", "Cancelar" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else if (hub3Nntp.editCampo == HUB3_NNTP_CAMPO_SENHA) {
    /* HS-06 password QR + Digitar na TV */
    float iy = hub3CabecalhoInspetor(i18n("Senha"),
      i18n("Envie pelo celular: a senha não aparece na TV e não fica no histórico do teclado."), 1.0f);
    const char *qrUrl = hub3Nntp.qrAtivo ? celular_url() : NULL;
    hubQrCard(qrUrl, ix, iy, 198.0f);

    float sx = ix + 228.0f;
    float sw = iw - 228.0f;
    TxtEstilo stEst = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
    hubTxtBruta(stEst, i18n("1. Aponte a câmera para o código"), sx, iy + 22.0f, sw, NV_C_GLASS_FG_2, 1.0f, 0);
    hubTxtBruta(stEst, i18n("2. Digite a senha no celular"), sx, iy + 58.0f, sw, NV_C_GLASS_FG_2, 1.0f, 0);
    hubTxtBruta(stEst, i18n("3. A TV recebe sozinha"), sx, iy + 94.0f, sw, NV_C_GLASS_FG_2, 1.0f, 0);

    int remS = CEL_VALIDADE_S;
    if (hub3Nntp.qrDemoRemS > 0) {
      remS = hub3Nntp.qrDemoRemS;
    } else if (hub3Nntp.qrAtivo && hub3Nntp.qrIniMs) {
      uint32_t elS = hubTickElapsed(agora, hub3Nntp.qrIniMs) / 1000u;
      remS = (int)elS < CEL_VALIDADE_S ? (CEL_VALIDADE_S - (int)elS) : 0;
    }
    char expBuf[64];
    snprintf(expBuf, sizeof expBuf, i18n("Vence em %d:%02d"), remS / 60, remS % 60);
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), expBuf,
                sx, iy + 132.0f, sw, NV_C_TEXT_DIM, 1.0f, 0);

    hub3BotaoAcao(ix, 868.0f + HUB_PE, 52.0f, i18n("Digitar na TV"), "aj_keyboard", 0,
                  hub3Nntp.focoPainel == 1, hubReadOnlyWgt(), 1.0f,
                  hub3NntpPtrFoco, hub3NntpPtrClick, 0, 1);
    if (ringOk) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Digitar na TV", "Servidores NNTP" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else {
    int prioUriLocked = (hub3Nntp.editCampo == HUB3_NNTP_CAMPO_PRIORIDADE &&
                         (s->formatoUri || hub3Nntp.formatoUri));
    float iy = hub3CabecalhoInspetor(fieldLabels[hub3Nntp.editCampo < 7 ? hub3Nntp.editCampo : 0],
      prioUriLocked
        ? i18n("Usados em ordem: se o primeiro falhar, o próximo assume.")
        : i18n("Peça os dados ao seu provedor Usenet: endereço, porta, usuário e senha."), 1.0f);
    if (hub3Nntp.editErr == HUB_NNTP_ERR_PORTA) {
      iy = hub3DesenharAlerta(ix, iy, iw, "aj_circle-alert", NV_C_PRESSURE_CRIT,
                              i18n("Porta inválida. Use um valor entre 1 e 65535."), 1.0f) + 20.0f;
    } else if (hub3Nntp.editErr == HUB_NNTP_ERR_CONEXOES) {
      iy = hub3DesenharAlerta(ix, iy, iw, "aj_circle-alert", NV_C_PRESSURE_CRIT,
                              i18n("Conexões inválidas. Use um valor entre 1 e 50."), 1.0f) + 20.0f;
    } else if (hub3Nntp.editErr == HUB_NNTP_ERR_HOST) {
      iy = hub3DesenharAlerta(ix, iy, iw, "aj_circle-alert", NV_C_PRESSURE_CRIT,
                              i18n("endereço inválido"), 1.0f) + 20.0f;
    }
    char pStr[48], cStr[24];
    snprintf(pStr, sizeof pStr, "%d · %s", s->port, s->ssl ? "SSL" : i18n("sem SSL"));
    snprintf(cStr, sizeof cStr, "%d", s->maxConnections);
    Hub3FatoLinha fatos[3] = {
      { i18n("Porta"), pStr, NV_C_TEXT_PRIMARY },
      { i18n("Conexões"), cStr, NV_C_TEXT_PRIMARY },
      { i18n("Senha"), s->password[0] ? i18n("•••••••• (oculta)") : i18n("Não informado"), NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 3, 1.0f);
    if (ringOk) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Editar", "Servidores NNTP" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  }
}

HUB3_API void hub3NntpDesenhar(Uint32 agora) {
  if (!hub3Nntp.aberto) return;
  hub3EnsureFrame();
  if (hub3Nntp.modo == HUB3_NNTP_MODO_LISTA) hub3NntpDesenharLista(agora);
  else hub3NntpDesenharEditor(agora);
}

/* ============================================================================
 * 3. Failover & Proxy Unificados (HF-01..02)
 * ============================================================================ */

enum {
  HUB3_PX_FAILOVER_EN = 0,
  HUB3_PX_FAILOVER_TIMEOUT = 1,
  HUB3_PX_PRECACHE_NEXT = 2,
  HUB3_PX_ENABLED = 3,
  HUB3_PX_ID = 4,
  HUB3_PX_URL = 5,
  HUB3_PX_CREDENTIALS = 6,
  HUB3_PX_SERVICES = 7,
  HUB3_PX_ROW_COUNT = 8
};

#define HUB3_FAILOVER_MIN_MS  1000
#define HUB3_FAILOVER_MAX_MS  60000
#define HUB3_FAILOVER_STEP_MS 1000
#define HUB3_FAILOVER_DEF_MS  15000

typedef struct {
  int foco;
  int kbdTimeout;
  char forcedHostHint[128]; /* optional non-secret host label for forced proxy fixture */
  HubToggleAnim toggleAnim;
  HubRepeatThrottle repeat;
  float focoAnim[HUB3_PX_ROW_COUNT];
} Hub3ProxyUi;

static Hub3ProxyUi hub3Px;

static const char *hub3ProxyRowPath(int row) {
  if (row == HUB3_PX_ENABLED) return "proxy.enabled";
  if (row == HUB3_PX_ID) return "proxy.id";
  if (row == HUB3_PX_URL) return "proxy.url";
  if (row == HUB3_PX_CREDENTIALS) return "proxy.credentials";
  if (row == HUB3_PX_SERVICES) return "proxy.proxiedServices";
  return NULL;
}

static const char *hub3ProxyFriendlyId(const char *raw) {
  if (!raw || !raw[0]) return "MediaFlow";
  if (!strcasecmp(raw, "mediaflow")) return "MediaFlow";
  if (!strcasecmp(raw, "stremthru")) return "StremThru";
  if (!strcasecmp(raw, "builtin")) return "Built-in";
  if (!strcasecmp(raw, "custom")) return "Custom";
  return raw;
}

static int hub3ProxyCountForced(void) {
  static const char *const kVisibleProxyPaths[5] = {
    "proxy.enabled", "proxy.id", "proxy.url", "proxy.credentials", "proxy.proxiedServices"
  };
  int c = 0;
  for (int i = 0; i < 5; i++) {
    if (isProxyFieldForced(kVisibleProxyPaths[i])) c++;
  }
  return c;
}

static void hub3ProxyUnlockedSummary(char *dst, size_t cap) {
  if (!dst || !cap) return;
  dst[0] = '\0';
  static const struct { const char *path; const char *lbl; } kFields[5] = {
    { "proxy.enabled", "Proxy" },
    { "proxy.id", "Provedor" },
    { "proxy.url", "Endereço" },
    { "proxy.credentials", "Credenciais" },
    { "proxy.proxiedServices", "Serviços pelo proxy" }
  };
  for (int i = 0; i < 5; i++) {
    if (isProxyFieldForced(kFields[i].path)) continue;
    size_t cur = strlen(dst);
    snprintf(dst + cur, cap - cur, "%s%s", cur ? " · " : "", i18n(kFields[i].lbl));
  }
  if (!dst[0]) snprintf(dst, cap, "%s", i18n("Bloqueado pela instância"));
}

static void hub3ProxyPtrFoco(int a, int b) {
  (void)b;
  if (a >= 0 && a < HUB3_PX_ROW_COUNT) hub3Px.foco = a;
}

static void hub3ProxyPtrClick(int a, int b) {
  hub3ProxyPtrFoco(a, b);
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  (void)hub3ProxyEvento(&ev);
}

HUB3_API void hub3ProxyAbrir(void) {
  memset(&hub3Px, 0, sizeof hub3Px);
  hubToggleAnimReset(&hub3Px.toggleAnim);
  hubRepeatReset(&hub3Px.repeat);
  hubToggleSync(&hub3Px.toggleAnim, 1u, editReadBool("failover.enabled", 0));
  hubToggleSync(&hub3Px.toggleAnim, 2u, editReadBool("precacheNextEpisode", 0));
  hubToggleSync(&hub3Px.toggleAnim, 3u, editReadBool("proxy.enabled", 0));
  hub3Px.foco = 0;
  hub3Px.focoAnim[0] = 1.0f;
}

HUB3_API void hub3ProxyFechar(void) {
  hub3Px.kbdTimeout = 0;
  hub3Px.forcedHostHint[0] = '\0';
  hubRepeatReset(&hub3Px.repeat);
}

HUB3_API int hub3ProxyEvento(const SDL_Event *e) {
  if (!e || e->type != SDL_KEYDOWN) return 0;
  if (teclado_aberto()) {
    teclado_evento(e);
    return 1;
  }
  if (nv_tecla_voltar(e)) {
    hub3ProxyFechar();
    return 0; /* let parent subVoltar() step out cleanly */
  }

  SDL_Keycode k = e->key.keysym.sym;
  Uint32 agora = e->key.timestamp ? e->key.timestamp : SDL_GetTicks();
  HubDir dir = hub3KeyToDir(k);
  if (dir != HUB_DIR_NONE) {
    if (!hubRepeatPermitir(&hub3Px.repeat, dir, agora, e->key.repeat)) return 1;
  }

  if (k == SDLK_UP) {
    if (hub3Px.foco > 0) hub3Px.foco--;
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (hub3Px.foco + 1 < HUB3_PX_ROW_COUNT) hub3Px.foco++;
    return 1;
  }

  /* HF-01: Tempo limite de failover +/- 1 000 ms (1 000..60 000 ms) */
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && hub3Px.foco == HUB3_PX_FAILOVER_TIMEOUT) {
    if (hubReadOnlyWgt()) {
      snprintf(mensagem, sizeof mensagem, "%s",
               i18n("Edição autenticada indisponível neste transporte (.wgt)."));
      return 1;
    }
    int64_t cur = HUB3_FAILOVER_DEF_MS;
    editReadInt64("failover.timeout", &cur, HUB3_FAILOVER_DEF_MS);
    int64_t next = cur + (k == SDLK_RIGHT ? HUB3_FAILOVER_STEP_MS : -HUB3_FAILOVER_STEP_MS);
    if (next < HUB3_FAILOVER_MIN_MS) next = HUB3_FAILOVER_MIN_MS;
    if (next > HUB3_FAILOVER_MAX_MS) next = HUB3_FAILOVER_MAX_MS;
    if (next != cur) (void)editSetIntPath("failover.timeout", next);
    return 1;
  }

  if (hub3IsOkKey(k) && !e->key.repeat) {
    if (hubReadOnlyWgt()) {
      snprintf(mensagem, sizeof mensagem, "%s",
               i18n("Edição autenticada indisponível neste transporte (.wgt)."));
      return 1;
    }

    int row = hub3Px.foco;
    /* HF-02: Enforce proxy.forced / AIO_PROXY_FIELD_* strictly before any mutation */
    const char *pxPath = hub3ProxyRowPath(row);
    if (pxPath && !guardProxyWritable(pxPath)) {
      if (row == HUB3_PX_ENABLED) {
        hubToggleTremer(&hub3Px.toggleAnim, 3u, hubReduzido());
      }
      return 1;
    }

    if (row == HUB3_PX_FAILOVER_EN) {
      if (editToggleBool("failover.enabled")) {
        hubToggleDefinir(&hub3Px.toggleAnim, 1u, editReadBool("failover.enabled", 0));
      }
    } else if (row == HUB3_PX_FAILOVER_TIMEOUT) {
      int64_t cur = HUB3_FAILOVER_DEF_MS;
      editReadInt64("failover.timeout", &cur, HUB3_FAILOVER_DEF_MS);
      char num[24];
      snprintf(num, sizeof num, "%lld", (long long)cur);
      hub3Px.kbdTimeout = 1;
      teclado_abrir_com(i18n("Tempo limite de failover"), i18n("1 000 a 60 000 ms"),
                        5, HUB3_ALFA_NUM, num);
      teclado_mascarar(0);
    } else if (row == HUB3_PX_PRECACHE_NEXT) {
      if (editToggleBool("precacheNextEpisode")) {
        hubToggleDefinir(&hub3Px.toggleAnim, 2u, editReadBool("precacheNextEpisode", 0));
      }
    } else if (row == HUB3_PX_ENABLED) {
      if (editToggleBool("proxy.enabled")) {
        hubToggleDefinir(&hub3Px.toggleAnim, 3u, editReadBool("proxy.enabled", 0));
      }
    } else if (row == HUB3_PX_ID) {
      static const char *const kPIds[] = { "mediaflow", "stremthru", "builtin", "custom" };
      (void)editCycleStr("proxy.id", kPIds, 4, "mediaflow");
    } else if (row == HUB3_PX_URL) {
      startSubPhoneInput(21, "proxy.url", i18n("Endereço"), i18n("Credenciais ocultas"), 256, 1, NULL);
    } else if (row == HUB3_PX_CREDENTIALS) {
      startSubPhoneInput(21, "proxy.credentials", i18n("Credenciais"),
                         i18n("Credenciais ocultas"), 256, 1, NULL);
    } else if (row == HUB3_PX_SERVICES) {
      subGrupo = 100;
      openSub(SUB_AV_SYNC_LIST, 0, row);
    }
    return 1;
  }
  return 0;
}

HUB3_API void hub3ProxyAtualizar(float dt, Uint32 agora) {
  (void)agora;
  int red = hubReduzido();
  dt = hubDtSanitizar(dt);

  if (hub3Px.kbdTimeout) {
    int r = teclado_resultado();
    if (r == TECLADO_PRONTO) {
      hub3Px.kbdTimeout = 0;
      const char *txt = teclado_texto();
      char *end = NULL;
      long long v = strtoll(txt, &end, 10);
      teclado_esquecer();
      if (end && end != txt && *end == '\0' &&
          v >= HUB3_FAILOVER_MIN_MS && v <= HUB3_FAILOVER_MAX_MS) {
        (void)editSetIntPath("failover.timeout", (int64_t)v);
      } else {
        snprintf(mensagem, sizeof mensagem, "%s", i18n("Valor numérico inválido."));
      }
    } else if (r == TECLADO_CANCELOU) {
      hub3Px.kbdTimeout = 0;
      teclado_esquecer();
    }
  }

  hubToggleAtualizar(&hub3Px.toggleAnim, dt, red);
  hub3AnimFocusArray(hub3Px.focoAnim, HUB3_PX_ROW_COUNT, hub3Px.foco, dt, red);
}

HUB3_API void hub3ProxyDesenhar(Uint32 agora) {
  (void)agora;
  hub3EnsureFrame();

  int red = hubReduzido();
  int ringOk = !hubPerguntaOpen && !lateral;
  int readOnly = hubReadOnlyWgt();
  float lx = secL + 36.0f;
  float lw = secLW - 72.0f;
  float rx = secL + 16.0f;
  float rw = secLW - 32.0f;
  float ix = secFX + HUB_INSP_PAD;
  float iw = secFW - 2.0f * HUB_INSP_PAD;

  int foEn = editReadBool("failover.enabled", 0);
  int64_t foMs = HUB3_FAILOVER_DEF_MS;
  editReadInt64("failover.timeout", &foMs, HUB3_FAILOVER_DEF_MS);
  if (foMs < HUB3_FAILOVER_MIN_MS) foMs = HUB3_FAILOVER_MIN_MS;
  if (foMs > HUB3_FAILOVER_MAX_MS) foMs = HUB3_FAILOVER_MAX_MS;
  int preNext = editReadBool("precacheNextEpisode", 0);

  int pxEn = editReadBool("proxy.enabled", 0);
  char pxIdRaw[48] = "";
  editReadStr("proxy.id", pxIdRaw, sizeof pxIdRaw, "mediaflow");
  if (isProxyFieldForced("proxy.id") && editState.statusCat && editState.statusCat->forcedProxyId[0]) {
    snprintf(pxIdRaw, sizeof pxIdRaw, "%s", editState.statusCat->forcedProxyId);
  }
  const char *pxProv = hub3ProxyFriendlyId(pxIdRaw);

  int nForced = hub3ProxyCountForced();
  int anyForced = (nForced > 0);
  int fEn = isProxyFieldForced("proxy.enabled");
  int fId = isProxyFieldForced("proxy.id");
  int fUrl = isProxyFieldForced("proxy.url");
  int fCred = isProxyFieldForced("proxy.credentials");
  int fSvc = isProxyFieldForced("proxy.proxiedServices");

  /* Left island header */
  hub3CabecalhoEsquerdo(i18n("Failover e proxy"),
                        i18n("Vale para todos os add-ons desta configuração."), 1.0f);

  /* Group 1: FAILOVER */
  float yy = 248.0f;
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("FAILOVER")),
              lx, yy, 260.0f, NV_C_TEXT_DIM, 1.0f, 0);
  yy += 30.0f;

  char foStr[32];
  hub3FormatMsSpaced(foMs, foStr, sizeof foStr);

  for (int i = 0; i < 3; i++) {
    float rh = (i == HUB3_PX_FAILOVER_TIMEOUT) ? 74.0f : 64.0f;
    float f = hub3FocusEase(hub3Px.focoAnim[i], red);
    GfxRect rr = { rx, yy, rw, rh };
    if (f > 0.002f) hubFocusSurface(rr, NV_R_CARD, f, 1.0f, ringOk);

    const char *ic = (i == 0) ? "aj_shuffle" : (i == 1) ? "aj_timer" : "aj_skip-forward";
    disco(ic, rx + 16.0f, yy + (rh - 42.0f) * 0.5f, 42.0f);

    if (i == HUB3_PX_FAILOVER_EN) {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Failover automático"),
                  rx + HUB_LINHA_TX, yy + (rh - 26.0f) * 0.5f, rw - 170.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hub3ToggleDesenhar(&hub3Px.toggleAnim, 1u, rx + rw - 84.0f,
                         yy + (rh - 36.0f) * 0.5f, foEn, readOnly, 1.0f);
    } else if (i == HUB3_PX_FAILOVER_TIMEOUT) {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Tempo limite de failover"),
                  rx + HUB_LINHA_TX, yy + 12.0f, rw - 230.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                  i18n("Espera antes de tentar a próxima fonte"),
                  rx + HUB_LINHA_TX, yy + 42.0f, rw - 230.0f, NV_C_GLASS_MUT, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), foStr,
                  rx + rw - 20.0f, yy + (rh - 24.0f) * 0.5f, 160.0f, NV_C_TEXT_PRIMARY, 1.0f, 1);
    } else {
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
                  i18n("Pré-carregar próximo episódio"),
                  rx + HUB_LINHA_TX, yy + (rh - 26.0f) * 0.5f, rw - 170.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hub3ToggleDesenhar(&hub3Px.toggleAnim, 2u, rx + rw - 84.0f,
                         yy + (rh - 36.0f) * 0.5f, preNext, readOnly, 1.0f);
    }
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3ProxyPtrFoco, hub3ProxyPtrClick, i, 0);
    yy += rh + 6.0f;
  }

  /* Group 2: PROXY (kicker "Obrigatório pela instância" when any field forced) */
  yy += 16.0f;
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("PROXY")),
              lx, yy, 240.0f, NV_C_TEXT_DIM, 1.0f, 0);
  if (anyForced) {
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                i18n("Obrigatório pela instância"),
                lx + lw, yy - 1.0f, 360.0f, NV_C_GLASS_MUT, 1.0f, 1);
  }
  yy += 30.0f;

  char svcItems[8][96];
  int nSvcs = readStrArrItems("proxy.proxiedServices", svcItems, 8);
  char svcVal[128] = "";
  if (nSvcs <= 0) {
    snprintf(svcVal, sizeof svcVal, "%s", i18n("Todos"));
  } else {
    for (int k = 0; k < nSvcs && k < 3; k++) {
      char disp[64];
      hubNomeServicoExibicao(svcItems[k], disp, sizeof disp);
      size_t cur = strlen(svcVal);
      snprintf(svcVal + cur, sizeof svcVal - cur, "%s%.32s",
               cur ? " · " : "", disp[0] ? disp : svcItems[k]);
    }
    if (nSvcs > 3) {
      size_t cur = strlen(svcVal);
      snprintf(svcVal + cur, sizeof svcVal - cur, " +%d", nSvcs - 3);
    }
  }

  for (int i = HUB3_PX_ENABLED; i < HUB3_PX_ROW_COUNT; i++) {
    float rh = 64.0f;
    float f = hub3FocusEase(hub3Px.focoAnim[i], red);
    GfxRect rr = { rx, yy, rw, rh };
    if (f > 0.002f) hubFocusSurface(rr, NV_R_CARD, f, 1.0f, ringOk);

    int rowForced = (i == HUB3_PX_ENABLED) ? fEn
                  : (i == HUB3_PX_ID) ? fId
                  : (i == HUB3_PX_URL) ? fUrl
                  : (i == HUB3_PX_CREDENTIALS) ? fCred : fSvc;
    const char *ic = (i == HUB3_PX_ENABLED) ? "aj_shield"
                   : (i == HUB3_PX_ID) ? "aj_network"
                   : (i == HUB3_PX_URL) ? "aj_globe"
                   : (i == HUB3_PX_CREDENTIALS) ? "aj_key" : "aj_sliders-horizontal";
    const char *lbl = (i == HUB3_PX_ENABLED) ? i18n("Proxy")
                    : (i == HUB3_PX_ID) ? i18n("Provedor")
                    : (i == HUB3_PX_URL) ? i18n("Endereço")
                    : (i == HUB3_PX_CREDENTIALS) ? i18n("Credenciais")
                    : i18n("Serviços pelo proxy");

    disco(ic, rx + 16.0f, yy + 11.0f, 42.0f);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), lbl,
                rx + HUB_LINHA_TX, yy + 19.0f, 280.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);

    if (i == HUB3_PX_ENABLED) {
      if (rowForced) {
        gfx_icone((GfxRect){ rx + rw - 114.0f, yy + 22.0f, 18.0f, 18.0f }, "aj_lock",
                  GFX_TOK_RGB(NV_C_TEXT_MUTED), 0.85f);
      }
      hub3ToggleDesenhar(&hub3Px.toggleAnim, 3u, rx + rw - 84.0f, yy + 14.0f,
                         pxEn || fEn, rowForced || readOnly, 1.0f);
    } else {
      char val[128] = "";
      if (i == HUB3_PX_ID) {
        snprintf(val, sizeof val, "%s", pxProv);
      } else if (i == HUB3_PX_URL) {
        if (fUrl && hub3Px.forcedHostHint[0]) {
          snprintf(val, sizeof val, "%s", hub3Px.forcedHostHint);
        } else if (editHasNonEmptyPath("proxy.url")) {
          /* Always mask user proxy.url so credentials/private URLs never leak on screen. */
          snprintf(val, sizeof val, "%s", HUB_NNTP_MASK);
        } else {
          snprintf(val, sizeof val, "%s", i18n(fUrl ? "Obrigatório pela instância" : "Não informado"));
        }
      } else if (i == HUB3_PX_CREDENTIALS) {
        snprintf(val, sizeof val, "%s",
                 editHasNonEmptyPath("proxy.credentials") ? HUB_NNTP_MASK : i18n("Não informado"));
      } else {
        snprintf(val, sizeof val, "%s", svcVal);
      }
      float vw = hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), val,
                             rx + rw - 20.0f, yy + 20.0f, 340.0f,
                             rowForced ? NV_C_GLASS_FG_3 : NV_C_GLASS_FG_2, 1.0f, 1);
      if (rowForced) {
        gfx_icone((GfxRect){ rx + rw - 20.0f - vw - 26.0f, yy + 22.0f, 18.0f, 18.0f }, "aj_lock",
                  GFX_TOK_RGB(NV_C_TEXT_MUTED), 0.85f);
      }
    }
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3ProxyPtrFoco, hub3ProxyPtrClick, i, 0);
    yy += rh + 6.0f;
  }

  /* ---- Right Inspector (HF-01 & HF-02) ---- */
  const char *focusedPxPath = hub3ProxyRowPath(hub3Px.foco);
  int focusedForced = focusedPxPath && isProxyFieldForced(focusedPxPath);
  if (!focusedForced && hub3Px.foco <= HUB3_PX_PRECACHE_NEXT) hubCenaDesenhar(hubCenaFailover(foMs), 1.0f);
  else {
    HubPeca *p = hubPeca(HP_PROXY);
    snprintf(p->t1, sizeof p->t1, "%s", pxProv);
    p->est = anyForced;
    for (int k = 0; k < nSvcs && k < 3; k++) {
      char disp[64];
      hubNomeServicoExibicao(svcItems[k], disp, sizeof disp);
      hubPecaItem(p, disp[0] ? disp : svcItems[k], NULL, 0, 1);
    }
    if (!p->n) hubPecaItem(p, svcVal, NULL, 0, 1);   /* "Todos" */
    hubCenaDesenhar(p, 1.0f);
  }

  if (focusedForced) {
    /* HF-02: Bloqueado pela instância — never contradict actual locked/free fields. */
    char provForced[96], freeFields[160], help[256];
    snprintf(provForced, sizeof provForced, i18n("%s (forçado)"), pxProv);
    hub3ProxyUnlockedSummary(freeFields, sizeof freeFields);
    if (!fCred) {
      snprintf(help, sizeof help,
               i18n("O dono desta instância obriga o proxy %s. Você ainda pode trocar as credenciais."),
               pxProv);
    } else if (nForced < 5) {
      snprintf(help, sizeof help, "%s · %s: %s.",
               i18n("Obrigatório pela instância"), i18n("Livre"), freeFields);
    } else {
      snprintf(help, sizeof help, "%s.", i18n("Obrigatório pela instância"));
    }
    float iy = hub3CabecalhoInspetor(i18n("Bloqueado pela instância"), help, 1.0f);

    char forcedBanner[96];
    if (nForced == 1) snprintf(forcedBanner, sizeof forcedBanner, "%s", i18n("proxy.forced · 1 campo travado"));
    else snprintf(forcedBanner, sizeof forcedBanner, i18n("proxy.forced · %d campos travados"), nForced);
    iy = hub3DesenharAlerta(ix, iy, iw, "aj_lock", NV_C_PRESSURE_WARN, forcedBanner, 1.0f) + 22.0f;

    Hub3FatoLinha fatos[2] = {
      { i18n("Provedor"), provForced, NV_C_TEXT_PRIMARY },
      { i18n("Livre"), freeFields, NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 2, 1.0f);

    if (ringOk) {
      const char *k[] = { "▲ ▼", "Voltar" };
      const char *l[] = { "Campos", "Avançado" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else if (hub3Px.foco == HUB3_PX_FAILOVER_TIMEOUT) {
    /* HF-01: Tempo limite de failover with visual Fonte 1 -> Fonte 2 flow + facts */
    float iy = hub3CabecalhoInspetor(i18n("Tempo limite de failover"),
      i18n("Se uma fonte não começa a tocar neste tempo, o Nuvio passa para a próxima da lista."), 1.0f);

    char defStr[32];
    hub3FormatMsSpaced(HUB3_FAILOVER_DEF_MS, defStr, sizeof defStr);
    Hub3FatoLinha fatos[3] = {
      { i18n("Atual"), foStr, NV_C_TEXT_PRIMARY },
      { i18n("Padrão"), defStr, NV_C_TEXT_PRIMARY },
      { i18n("Faixa"), i18n("1 000 a 60 000 ms"), NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 3, 1.0f);

    if (ringOk) {
      const char *k[] = { "OK", "◀ ▶", "Voltar" };
      const char *l[] = { "Digitar valor", "−/+ 1 000 ms", "Avançado" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  } else {
    const char *inspTit = (hub3Px.foco == HUB3_PX_FAILOVER_EN) ? i18n("Failover automático")
                        : (hub3Px.foco == HUB3_PX_PRECACHE_NEXT) ? i18n("Pré-carregar próximo episódio")
                        : (hub3Px.foco == HUB3_PX_ENABLED) ? i18n("Proxy")
                        : (hub3Px.foco == HUB3_PX_ID) ? i18n("Provedor")
                        : (hub3Px.foco == HUB3_PX_URL) ? i18n("Endereço")
                        : (hub3Px.foco == HUB3_PX_CREDENTIALS) ? i18n("Credenciais")
                        : i18n("Serviços pelo proxy");
    float iy = hub3CabecalhoInspetor(inspTit,
      i18n("Vale para todos os add-ons desta configuração."), 1.0f);
    Hub3FatoLinha fatos[3] = {
      { i18n("Provedor"), pxProv, NV_C_TEXT_PRIMARY },
      { i18n("Credenciais"), editHasNonEmptyPath("proxy.credentials") ? i18n("•••••••• (oculta)") : i18n("Não informado"), NV_C_TEXT_PRIMARY },
      { i18n("Serviços pelo proxy"), svcVal, NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 3, 1.0f);

    if (ringOk) {
      const char *k[] = { "OK", "▲ ▼", "Voltar" };
      const char *l[] = { "Editar", "Campos", "Avançado" };
      hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
  }
}

/* ============================================================================
 * 4. Saúde do Usenet (HF-03..06, MV-06)
 * ============================================================================ */

#define HUB3_HEALTH_VIS_ROWS (8 + (int)(HUB_PE / 74.0f))   /* 8 a 100% */

typedef struct {
  int aberto;
  int testando;
  unsigned pedidoGeracao;
  int focoLista;
  int focoPainel; /* 0 = lista/CTA esquerda, 1 = ações do inspetor */
  int focoAcao;   /* 0 = Corrigir credenciais / Cancelar teste, 1 = Testar novamente */
  int progressoConcluidos; /* >=0 ONLY when real incremental progress exists; -1 = indeterminate */
  int progressoTotal;
  char ultimoTesteHora[16];
  int ultimoRetryAfterS;
  const AioHealthResult *ultimoResultadoVisto;
  HubHealthAnim anim;
  HubRepeatThrottle repeat;
  int scrollAlvo;
  float scrollAtual;
  float focoAnim[AIO_HEALTH_MAX + 2];
} Hub3HealthUi;

static Hub3HealthUi hub3Hlth = { .progressoConcluidos = -1 };

static int hub3HealthCooldownS(Uint32 agora) {
  const char *ep = apiBase[0] ? apiBase : host;
  if (!ep || !ep[0]) return 0;
  return rateCooldownRemaining(ep, 1, agora);
}

static const AioUsenetDiag *hub3HealthDiagAtual(void) {
  if (editState.healthResult && editState.healthResult->usenet.status != AIO_USENET_NONE) {
    return &editState.healthResult->usenet;
  }
  if (editState.cachedUsenetDiag.status != AIO_USENET_NONE) {
    return &editState.cachedUsenetDiag;
  }
  return &snap.usenet;
}

static void hub3HealthIniciarTeste(Uint32 agora) {
  if (hub3Hlth.testando) return;
  if (hubReadOnlyWgt()) {
    snprintf(mensagem, sizeof mensagem, "%s",
             i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return;
  }
  /* HF-06: strictly refuse starting a new test during server 429 cooldown! */
  if (hub3HealthCooldownS(agora) > 0) return;

  hub3Hlth.testando = 1;
  hub3Hlth.progressoConcluidos = -1; /* Never simulate fake incremental progress */
  hub3Hlth.progressoTotal = 0;
  hub3Hlth.focoPainel = 1;
  hub3Hlth.focoAcao = 0; /* Focus rests on "Cancelar teste" (Gate R1 G11) */
  hubHealthAnimIniciar(&hub3Hlth.anim);
  startQueryPedido(AIO_OP_HEALTH_TEST);
  hub3Hlth.pedidoGeracao = geracao;
}

static void hub3HealthCancelarTeste(Uint32 agora) {
  if (!hub3Hlth.testando) return;
  geracao++; /* Invalidate in-flight response so stale result is discarded */
  hub3Hlth.pedidoGeracao = 0;
  hub3Hlth.testando = 0;
  hub3Hlth.progressoConcluidos = -1;
  hub3Hlth.progressoTotal = 0;
  hubHealthAnimCancelar(&hub3Hlth.anim);
  hub3Hlth.focoPainel = 0;
  hubToastMostrar(i18n("Teste cancelado"), 0, agora);
}

static void hub3HealthPtrFoco(int a, int b) {
  if (b == 0) {
    hub3Hlth.focoPainel = 0;
    hub3Hlth.focoLista = a;
  } else {
    hub3Hlth.focoPainel = 1;
    hub3Hlth.focoAcao = a;
  }
}

static void hub3HealthPtrClick(int a, int b) {
  hub3HealthPtrFoco(a, b);
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  (void)hub3HealthEvento(&ev, SDL_GetTicks());
}

/* CRITICAL CONTRACT: NEVER auto-start health test on open! (HF-05) */
HUB3_API void hub3HealthAbrir(Uint32 agora) {
  (void)agora;
  memset(&hub3Hlth, 0, sizeof hub3Hlth);
  hub3Hlth.aberto = 1;
  hub3Hlth.testando = 0;
  hub3Hlth.progressoConcluidos = -1;
  hubHealthAnimReset(&hub3Hlth.anim);
  hubRepeatReset(&hub3Hlth.repeat);
  hub3Hlth.ultimoResultadoVisto = editState.healthResult;
  if (editState.healthResult) {
    float frac = editState.healthResult->count > 0
                 ? (float)editState.healthResult->passed / (float)editState.healthResult->count
                 : 1.0f;
    hubHealthAnimConcluir(&hub3Hlth.anim, frac, 1);
    hub3Hlth.anim.dotProg = 1.0f;
    hub3Hlth.anim.countProg = 1.0f;
    hub3Hlth.anim.barProg = 1.0f;
    hub3Hlth.anim.barAtual = frac;
    hub3FormatHoraAtual(hub3Hlth.ultimoTesteHora, sizeof hub3Hlth.ultimoTesteHora);
  }
  hub3Hlth.focoLista = 0;
  hub3Hlth.focoPainel = 0;
  hub3Hlth.focoAnim[0] = 1.0f;
}

HUB3_API void hub3HealthFechar(void) {
  hub3Hlth.aberto = 0;
  hubRepeatReset(&hub3Hlth.repeat);
}

HUB3_API void hub3HealthNotificarResultado(int httpStatus, int retryAfterS, Uint32 agora) {
  if (httpStatus == 429) {
    const char *ep = apiBase[0] ? apiBase : host;
    int waitS = retryAfterS > 0 ? retryAfterS : 60;
    hub3Hlth.ultimoRetryAfterS = waitS;
    if (ep && ep[0]) rateCooldownSet(ep, 1, waitS, agora);
    hub3Hlth.testando = 0;
    hubHealthAnimCancelar(&hub3Hlth.anim);
    hub3Hlth.focoPainel = 0;
    return;
  }
  hub3Hlth.testando = 0;
  hub3Hlth.progressoConcluidos = -1;
  hub3Hlth.progressoTotal = 0;
  hub3Hlth.ultimoResultadoVisto = editState.healthResult;
  if (editState.healthResult) {
    const AioHealthResult *hr = editState.healthResult;
    float frac = hr->count > 0 ? (float)hr->passed / (float)hr->count : 1.0f;
    hubHealthAnimConcluir(&hub3Hlth.anim, frac, hubReduzido());
    hub3FormatHoraAtual(hub3Hlth.ultimoTesteHora, sizeof hub3Hlth.ultimoTesteHora);
    hub3Hlth.focoPainel = 0;
    if (hub3Hlth.focoLista >= hr->count) hub3Hlth.focoLista = hr->count > 0 ? hr->count - 1 : 0;
  } else {
    hubHealthAnimCancelar(&hub3Hlth.anim);
  }
}

HUB3_API int hub3HealthEvento(const SDL_Event *e, Uint32 agora) {
  if (!e || e->type != SDL_KEYDOWN) return 0;

  /* Voltar is ALWAYS free — even during testing (HF-04) and HTTP 429 cooldown (HF-06)! */
  if (nv_tecla_voltar(e)) {
    hub3HealthFechar();
    return 0; /* let parent subVoltar() step out cleanly */
  }

  SDL_Keycode k = e->key.keysym.sym;
  HubDir dir = hub3KeyToDir(k);
  if (dir != HUB_DIR_NONE) {
    if (!hubRepeatPermitir(&hub3Hlth.repeat, dir, agora, e->key.repeat)) return 1;
  }

  /* HF-04: Testing in progress — focus stays on "Cancelar teste" */
  if (hub3Hlth.testando) {
    if (hub3IsOkKey(k) && !e->key.repeat) {
      hub3HealthCancelarTeste(agora);
    }
    return 1;
  }

  /* HF-06: HTTP 429 Cooldown — lock retry strictly until server cooldown expires! */
  if (hub3HealthCooldownS(agora) > 0) {
    return 1;
  }

  const AioHealthResult *hr = editState.healthResult;
  /* HF-05: Initial untested state */
  if (!hr) {
    if (hub3IsOkKey(k) && !e->key.repeat) {
      hub3HealthIniciarTeste(agora);
    }
    return 1;
  }

  /* HF-03: Results list + inspector actions (0=Corrigir credenciais, 1=Testar novamente) */
  if (hub3Hlth.focoPainel == 0) {
    if (k == SDLK_UP && hr->count > 0) {
      if (hub3Hlth.focoLista > 0) {
        hub3Hlth.focoLista--;
        hub3ScrollKeepMargin(hub3Hlth.focoLista, hr->count, HUB3_HEALTH_VIS_ROWS, &hub3Hlth.scrollAlvo);
      }
      return 1;
    }
    if (k == SDLK_DOWN && hr->count > 0) {
      if (hub3Hlth.focoLista + 1 < hr->count) {
        hub3Hlth.focoLista++;
        hub3ScrollKeepMargin(hub3Hlth.focoLista, hr->count, HUB3_HEALTH_VIS_ROWS, &hub3Hlth.scrollAlvo);
      }
      return 1;
    }
    if (k == SDLK_RIGHT) {
      hub3Hlth.focoPainel = 1;
      hub3Hlth.focoAcao = 0;
      return 1;
    }
    if (hub3IsOkKey(k) && !e->key.repeat) {
      if (hub3Hlth.focoLista >= 0 && hub3Hlth.focoLista < hr->count && !hr->items[hub3Hlth.focoLista].ok) {
        openSub(SUB_FONTES_SERVICOS, 0, hub3Hlth.focoLista);
      } else {
        hub3HealthIniciarTeste(agora);
      }
      return 1;
    }
    return 1;
  }

  if (k == SDLK_LEFT) {
    if (hub3Hlth.focoAcao == 1) hub3Hlth.focoAcao = 0;
    else hub3Hlth.focoPainel = 0;
    return 1;
  }
  if (k == SDLK_RIGHT) {
    if (hub3Hlth.focoAcao == 0) hub3Hlth.focoAcao = 1;
    return 1;
  }
  if (hub3IsOkKey(k) && !e->key.repeat) {
    if (hub3Hlth.focoAcao == 0) {
      openSub(SUB_FONTES_SERVICOS, 0, hub3Hlth.focoLista);
    } else {
      hub3HealthIniciarTeste(agora);
    }
    return 1;
  }
  return 1;
}

HUB3_API void hub3HealthAtualizar(float dt, Uint32 agora) {
  int red = hubReduzido();
  dt = hubDtSanitizar(dt);

  /* Detect completion automatically even if caller didn't call hub3HealthNotificarResultado */
  if (hub3Hlth.testando) {
    int coolS = hub3HealthCooldownS(agora);
    if (coolS > 0) {
      hub3Hlth.testando = 0;
      hubHealthAnimCancelar(&hub3Hlth.anim);
      hub3Hlth.focoPainel = 0;
    } else if (editState.healthResult != hub3Hlth.ultimoResultadoVisto) {
      hub3HealthNotificarResultado(200, 0, agora);
    } else {
      pthread_mutex_lock(&trava);
      int busyNow = ocupado;
      pthread_mutex_unlock(&trava);
      if (!busyNow && hub3Hlth.pedidoGeracao != 0u && hub3Hlth.pedidoGeracao == geracao) {
        /* Worker finished without a new result (e.g. network error) */
        hub3Hlth.testando = 0;
        hubHealthAnimCancelar(&hub3Hlth.anim);
        hub3Hlth.focoPainel = 0;
      }
    }
  }

  hubHealthAnimAtualizar(&hub3Hlth.anim, dt, red);
  int active = (hub3Hlth.focoPainel == 0 && !hub3Hlth.testando) ? hub3Hlth.focoLista : -1;
  hub3AnimFocusArray(hub3Hlth.focoAnim, AIO_HEALTH_MAX + 2, active, dt, red);

  if (red) {
    hub3Hlth.scrollAtual = (float)hub3Hlth.scrollAlvo;
  } else {
    float diff = (float)hub3Hlth.scrollAlvo - hub3Hlth.scrollAtual;
    if (fabsf(diff) < 0.005f) hub3Hlth.scrollAtual = (float)hub3Hlth.scrollAlvo;
    else hub3Hlth.scrollAtual += diff * anim_fracao60(dt, 14.0f);
  }
}

static void hub3HealthDesenharKpis(float ix, float iy, float iw, const AioUsenetDiag *u,
                                   int parcial, float countAlfa) {
  float gap = 12.0f;
  float cw = (iw - 4.0f * gap) / 5.0f;
  float ch = 104.0f;

  int vals[5] = {
    u ? u->indexerCount : 0,
    u ? u->bridgeCount : 0,
    u ? u->uncertainBridgeCount : 0,
    u ? u->unconfiguredBridgeCount : 0,
    u ? u->directNntpCount : 0
  };
  const char *lbls[5] = {
    i18n("Indexadores"), i18n("Pontes"), i18n("Incertas"),
    i18n("Sem configurar"), i18n("NNTP direto")
  };

  for (int i = 0; i < 5; i++) {
    float cx = ix + (float)i * (cw + gap);
    hubCardSurface((GfxRect){ cx, iy, cw, ch }, NV_R_CARD, 1.0f);

    char num[24];
    int dash = (parcial && (i == 2 || i == 3) && vals[i] == 0);
    if (dash) snprintf(num, sizeof num, "—");
    else snprintf(num, sizeof num, "%d", vals[i]);

    unsigned vTok = NV_C_TEXT_PRIMARY;
    if (dash) vTok = NV_C_TEXT_DIM;
    else if (i == 2 && vals[i] > 0) vTok = NV_C_PRESSURE_WARN;
    else if (i == 3 && vals[i] > 0) vTok = NV_C_PRESSURE_CRIT;

    hubTxtBruta(hubPapel(NV_TXT_STAT_SIZE, NV_TXT_STAT_WEIGHT), num,
                cx + 16.0f, iy + 14.0f, cw - 32.0f, vTok, countAlfa, 0);
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), lbls[i],
                cx + 16.0f, iy + 68.0f, cw - 24.0f, NV_C_GLASS_MUT, 1.0f, 0);
  }
}

static void hub3HealthDesenharItemRow(float rx, float yy, float rw, float rh,
                                      const AioHealthItem *it, float f, int ringOk,
                                      float dotScale, float dotAlfa, float rowAlpha,
                                      int idx, int clickable) {
  GfxRect rr = { rx, yy, rw, rh };
  if (f > 0.002f) hubFocusSurface(rr, NV_R_CARD, f, rowAlpha, ringOk);

  /* MV-06: o ponto de estado, a esquerda do nome */
  int isWarn = (!it->ok && !strcmp(it->status, "uncertain"));
  unsigned dotTok = it->ok ? NV_C_PRESSURE_OK : isWarn ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_CRIT;
  float dSize = 12.0f * (dotScale > 0.0f ? dotScale : 1.0f);
  float dCx = rx + 26.0f;
  float dCy = yy + rh * 0.5f;
  hubCor((GfxRect){ dCx - dSize * 0.5f, dCy - dSize * 0.5f, dSize, dSize },
         NV_R_PILL, dotTok, dotAlfa * rowAlpha);

  /* Right status label */
  const char *stTxt = it->ok ? "OK" : isWarn ? i18n("Aviso") : i18n("Falha");
  unsigned stTok = it->ok ? NV_C_GLASS_FG_2 : isWarn ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_CRIT;
  float rwTxt = hubTxtBruta(hubPapel(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT),
                            stTxt, rx + rw - 20.0f, yy + (rh - 20.0f) * 0.5f,
                            120.0f, stTok, rowAlpha, 1);

  float maxNameW = rw - 110.0f - rwTxt;
  hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), it->name,
              rx + 50.0f, yy + 10.0f, maxNameW, NV_C_TEXT_PRIMARY, rowAlpha, 0);

  char sub[224] = "";
  if (it->message[0] && it->elapsedMs > 0.0) {
    snprintf(sub, sizeof sub, "%.160s · %.0f ms", it->message, it->elapsedMs);
  } else if (it->message[0]) {
    snprintf(sub, sizeof sub, "%.180s", it->message);
  } else if (it->elapsedMs > 0.0) {
    snprintf(sub, sizeof sub, "%.0f ms", it->elapsedMs);
  }
  if (sub[0]) {
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), sub,
                rx + 50.0f, yy + 39.0f, maxNameW, NV_C_GLASS_MUT, rowAlpha, 0);
  }
  if (clickable) {
    ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, hub3HealthPtrFoco, hub3HealthPtrClick, idx, 0);
  }
}

static void hub3HealthCena(const AioHealthResult *hr, int foco) {
  if (!hr || hr->count <= 0) return;
  HubPeca *p = hubPeca(HP_SAUDE);
  int de = foco >= HP_ITENS ? foco - HP_ITENS + 1 : 0;
  snprintf(p->t1, sizeof p->t1, "%s · ms", hubFrase(i18n("TEMPO DE RESPOSTA")));
  for (int i = de; i < hr->count && p->n < HP_ITENS; i++) {
    const AioHealthItem *it = &hr->items[i];
    hubPecaItem(p, it->name, NULL, it->ok && it->elapsedMs > 0 ? (float)it->elapsedMs : 0.0f, it->ok ? 0 : !strcmp(it->status, "uncertain") ? 1 : 2);
  }
  p->foco = foco < 0 ? -1 : foco - de;
  hubCenaDesenhar(p, 1.0f);
}
HUB3_API void hub3HealthDesenhar(Uint32 agora) {
  hub3EnsureFrame();

  int red = hubReduzido();
  int ringOk = !hubPerguntaOpen && !lateral;
  const AioHealthResult *hr = editState.healthResult;
  const AioUsenetDiag *u = hub3HealthDiagAtual();
  int coolS = hub3HealthCooldownS(agora);

  float lx = secL + 36.0f;
  float lw = secLW - 72.0f;
  float rx = secL + 16.0f;
  float rw = secLW - 32.0f;
  float ix = secFX + HUB_INSP_PAD;
  float iw = secFW - 2.0f * HUB_INSP_PAD;

  /* ---- HF-04: Testing in progress (MV-06 spinner 900 ms/rev, no fake progress!) ---- */
  if (hub3Hlth.testando) {
    char sub[96];
    int hasRealProg = (hub3Hlth.progressoTotal > 0 && hub3Hlth.progressoConcluidos >= 0);
    if (hasRealProg) {
      snprintf(sub, sizeof sub, i18n("Testando · %d de %d"),
               hub3Hlth.progressoConcluidos, hub3Hlth.progressoTotal);
    } else {
      snprintf(sub, sizeof sub, "%s", i18n("Testando…"));
    }
    hub3CabecalhoEsquerdo(i18n("Saúde do Usenet"), sub, 1.0f);

    /* Progress bar: real progress ONLY if API supplied incremental counts; else subtle track */
    GfxRect barBg = { lx, 236.0f, lw, 4.0f };
    hubCor(barBg, NV_R_PILL, hubChipTok(), 1.0f);
    if (hasRealProg) {
      float frac = hubMovClamp((float)hub3Hlth.progressoConcluidos / (float)hub3Hlth.progressoTotal,
                               0.0f, 1.0f);
      if (frac > 0.0f) hubCor((GfxRect){ lx, 236.0f, lw * frac, 4.0f }, NV_R_PILL, NV_C_TEXT_PRIMARY, 0.92f);
    }

    hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("RESULTADO PARCIAL")),
                lx, 260.0f, 320.0f, NV_C_TEXT_DIM, 1.0f, 0);

    /* Spinner row (900 ms/rev via hubHealthSpinRad; stationary in reduced motion!) */
    float yy = 294.0f;
    float rh = 68.0f;
    float spinRad = hubHealthSpinRad(&hub3Hlth.anim, red);
    if (hr && hr->count > 0 && hasRealProg) {
      int shown = hr->count < 6 ? hr->count : 6;
      for (int i = 0; i < shown; i++) {
        if (i < hub3Hlth.progressoConcluidos) {
          hub3HealthDesenharItemRow(rx, yy, rw, rh, &hr->items[i], 0.0f, 0,
                                    1.0f, 1.0f, 1.0f, i, 0);
        } else if (i == hub3Hlth.progressoConcluidos) {
          float tx = rx + 16.0f, ty = yy + 13.0f;
          hubCor((GfxRect){ tx, ty, 42.0f, 42.0f }, NV_R_COMPACT, hubKeyTok(), 1.0f);
          if (!red) gfx_girar(spinRad, tx + 21.0f, ty + 21.0f);
          gfx_icone((GfxRect){ tx + 10.0f, ty + 10.0f, 22.0f, 22.0f }, "aj_loader-circle",
                    GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f);
          if (!red) gfx_sem_girar();
          hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), hr->items[i].name,
                      rx + 74.0f, yy + 11.0f, rw - 220.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
          hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Testando…"),
                      rx + rw - 20.0f, yy + 24.0f, 140.0f, NV_C_GLASS_FG_2, 1.0f, 1);
        } else {
          float tx = rx + 16.0f, ty = yy + 13.0f;
          hubCor((GfxRect){ tx, ty, 42.0f, 42.0f }, NV_R_COMPACT, hubKeyTok(), 0.72f);
          hubCor((GfxRect){ tx + 16.0f, ty + 16.0f, 10.0f, 10.0f }, NV_R_PILL, NV_C_TEXT_DIM, 0.72f);
          hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), hr->items[i].name,
                      rx + 74.0f, yy + 11.0f, rw - 220.0f, NV_C_TEXT_PRIMARY, 0.78f, 0);
          hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Na fila"),
                      rx + rw - 20.0f, yy + 24.0f, 140.0f, NV_C_TEXT_DIM, 0.82f, 1);
        }
        yy += rh + 8.0f;
      }
    } else {
      /* Real single-shot API request: honest spinner row without fake counts! */
      float tx = rx + 16.0f, ty = yy + 13.0f;
      hubCor((GfxRect){ tx, ty, 42.0f, 42.0f }, NV_R_COMPACT, hubKeyTok(), 1.0f);
      if (!red) gfx_girar(spinRad, tx + 21.0f, ty + 21.0f);
      gfx_icone((GfxRect){ tx + 10.0f, ty + 10.0f, 22.0f, 22.0f }, "aj_loader-circle",
                GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f);
      if (!red) gfx_sem_girar();
      hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Testando o Usenet"),
                  rx + 74.0f, yy + 11.0f, rw - 220.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                  i18n("Confira indexadores, pontes e servidores NNTP."),
                  rx + 74.0f, yy + 40.0f, rw - 220.0f, NV_C_GLASS_MUT, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), i18n("Testando…"),
                  rx + rw - 20.0f, yy + 24.0f, 140.0f, NV_C_GLASS_FG_2, 1.0f, 1);
    }

    hub3HealthCena(hr, -1);
    float iy = hub3CabecalhoInspetor(i18n("Testando o Usenet"),
      i18n("Cada item recebe uma consulta curta. Você pode sair: o teste continua e o resultado fica aqui."), 1.0f);
    hub3HealthDesenharKpis(ix, iy, iw, u, 1, 1.0f);

    /* Gate R1 G11: focus rests cleanly on "Cancelar teste" */
    hub3BotaoAcao(ix, 868.0f + HUB_PE, 52.0f, i18n("Cancelar teste"), "aj_x", 0, 1, 0, 1.0f,
                  hub3HealthPtrFoco, hub3HealthPtrClick, 0, 1);
    if (ringOk) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Cancelar teste", "Diagnóstico · teste segue" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
    return;
  }

  /* ---- HF-06: HTTP 429 Cooldown ---- */
  if (coolS > 0) {
    char sub[64] = "";
    if (hub3Hlth.ultimoTesteHora[0]) {
      snprintf(sub, sizeof sub, i18n("Último teste %s"), hub3Hlth.ultimoTesteHora);
    }
    hub3CabecalhoEsquerdo(i18n("Saúde do Usenet"), sub, 1.0f);

    /* Focused cooldown card */
    GfxRect coolCard = { rx, 246.0f, rw, 82.0f };
    hubFocusSurface(coolCard, NV_R_CARD, 1.0f, 1.0f, ringOk);
    gfx_icone((GfxRect){ rx + 20.0f, 275.0f, 24.0f, 24.0f }, "aj_hourglass",
              GFX_TOK_RGB(NV_C_PRESSURE_WARN), 1.0f);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
                i18n("Aguarde antes de testar de novo"),
                rx + HUB_LINHA_TX, 259.0f, rw - 176.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                i18n("A instância pediu uma pausa (HTTP 429)"),
                rx + HUB_LINHA_TX, 290.0f, rw - 176.0f, NV_C_GLASS_MUT, 1.0f, 0);
    char secTxt[24];
    snprintf(secTxt, sizeof secTxt, "%d s", coolS);
    hubTxtBruta(hubPapel(NV_TXT_BODY_L_STRONG_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT), secTxt,
                rx + rw - 20.0f, 275.0f, 90.0f, NV_C_TEXT_PRIMARY, 1.0f, 1);

    if (hr && hr->count > 0) {
      int nOk = 0, nWarn = 0, nFail = 0;
      for (int i = 0; i < hr->count; i++) {
        if (hr->items[i].ok) nOk++;
        else if (!strcmp(hr->items[i].status, "uncertain")) nWarn++;
        else nFail++;
      }
      char grpR[96];
      snprintf(grpR, sizeof grpR,
               i18n((nWarn == 1 && nFail == 1) ? "%d OK · %d aviso · %d falha"
                                               : "%d OK · %d avisos · %d falhas"),
               nOk, nWarn, nFail);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("ÚLTIMO RESULTADO")),
                  lx, 354.0f, 320.0f, NV_C_TEXT_DIM, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), grpR,
                  lx + lw, 352.0f, 360.0f, NV_C_GLASS_MUT, 1.0f, 1);
      float yy = 384.0f;
      int maxPrev = hr->count < 5 ? hr->count : 5;
      for (int i = 0; i < maxPrev; i++) {
        hub3HealthDesenharItemRow(rx, yy, rw, 66.0f, &hr->items[i], 0.0f, 0,
                                  1.0f, 1.0f, 0.78f, i, 0);
        yy += 74.0f;
      }
    }

    {
      HubPeca *p = hubPeca(HP_ESPERA);
      p->num = (float)coolS;
      snprintf(p->t1, sizeof p->t1, "%s", i18n("Liberado às"));
      hub3FormatHoraFuturo(coolS, p->t2, sizeof p->t2);
      hubCenaDesenhar(p, 1.0f);
    }
    float iy = hub3CabecalhoInspetor(i18n("Muitas consultas"),
      i18n("A instância limita testes seguidos. O botão volta sozinho quando a espera acaba."), 1.0f);
    char freeAt[24], reqBy[48];
    hub3FormatHoraFuturo(coolS, freeAt, sizeof freeAt);
    snprintf(reqBy, sizeof reqBy, "HTTP 429 · %d s",
             hub3Hlth.ultimoRetryAfterS > 0 ? hub3Hlth.ultimoRetryAfterS : coolS);
    Hub3FatoLinha fatos[2] = {
      { i18n("Liberado às"), freeAt, NV_C_TEXT_PRIMARY },
      { i18n("Pedido por"), reqBy, NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 2, 1.0f);

    /* Disabled retry button until cooldown expires */
    hub3BotaoAcao(ix, 868.0f + HUB_PE, 52.0f, i18n("Testar novamente"), "aj_rotate-cw", 0, 0, 1, 1.0f,
                  NULL, NULL, 0, 0);
    if (ringOk) {
      const char *k[] = { "Voltar" };
      const char *l[] = { "Diagnóstico" };
      hubDicas(k, l, 1, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
    return;
  }

  /* ---- HF-05: Initial untested state ---- */
  if (!hr) {
    hub3CabecalhoEsquerdo(i18n("Saúde do Usenet"), NULL, 1.0f);

    float cx = secL + secLW * 0.5f;
    gfx_icone((GfxRect){ cx - 22.0f, 344.0f, 44.0f, 44.0f }, "aj_stethoscope",
              GFX_TOK_RGB(NV_C_TEXT_MUTED), 0.9f);
    hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT),
                 i18n("Ainda sem teste"), cx, 404.0f, secLW - 80.0f, NV_C_TEXT_PRIMARY, 1.0f);
    hubBlocoCenter(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                   i18n("Confira indexadores, pontes e servidores NNTP."),
                   cx, 446.0f, secLW - 120.0f, 28.0f, 2, NV_C_GLASS_MUT, 1.0f);

    /* Gate R1 G3: focused magenta primary CTA with aj_rotate-cw icon */
    const char *cta = i18n("Testar agora");
    float ctaW = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), cta) + 72.0f;
    hub3BotaoAcao(cx - ctaW * 0.5f, 514.0f, 56.0f, cta, "aj_rotate-cw", 1,
                  1, hubReadOnlyWgt(), 1.0f, hub3HealthPtrFoco, hub3HealthPtrClick, 0, 0);

    /* Right inspector (Gate R1 G23: clean user language without raw /api/v1 path) */
    float iy = hub3CabecalhoInspetor(i18n("Saúde do Usenet"),
      i18n("O teste consulta os serviços configurados e leva alguns segundos."), 1.0f);
    hub3HealthDesenharKpis(ix, iy, iw, u, 1, 1.0f);

    if (ringOk) {
      const char *k[] = { "OK", "Voltar" };
      const char *l[] = { "Testar agora", "Diagnóstico" };
      hubDicas(k, l, 2, ix, 952.0f + HUB_PE, 0, 1.0f);
    }
    return;
  }

  /* ---- HF-03: Completed health results (MV-06 dot 0.5->1, KPIs 120ms) ---- */
  char durStr[32], sub[128];
  hubFormatMs((int)(hr->totalMs > 0.0 ? hr->totalMs : 0.0), durStr, sizeof durStr);
  snprintf(sub, sizeof sub, i18n("Teste de %s · %d itens · %s"),
           hub3Hlth.ultimoTesteHora[0] ? hub3Hlth.ultimoTesteHora : "—", hr->count, durStr);
  hub3CabecalhoEsquerdo(i18n("Saúde do Usenet"), sub, 1.0f);

  /* Summary counts: count warns vs hard fails without double counting */
  int nOk = 0, nWarn = 0, nFail = 0;
  for (int i = 0; i < hr->count; i++) {
    if (hr->items[i].ok) nOk++;
    else if (!strcmp(hr->items[i].status, "uncertain")) nWarn++;
    else nFail++;
  }
  char grpR[96];
  snprintf(grpR, sizeof grpR,
           i18n((nWarn == 1 && nFail == 1) ? "%d OK · %d aviso · %d falha"
                                           : "%d OK · %d avisos · %d falhas"),
           nOk, nWarn, nFail);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), hubFrase(i18n("RESULTADO")),
              lx, 244.0f, 240.0f, NV_C_TEXT_DIM, 1.0f, 0);
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), grpR,
              lx + lw, 242.0f, 360.0f, NV_C_GLASS_MUT, 1.0f, 1);

  float listTop = 276.0f;
  float rowH = 66.0f;
  float stride = 74.0f;
  float viewH = (float)HUB3_HEALTH_VIS_ROWS * stride;
  float dotScale = hubHealthDotEscala(&hub3Hlth.anim, red);
  float dotAlfa = hubHealthDotAlfa(&hub3Hlth.anim);

  GfxRecorteAnt clip = gfx_recorte_dentro(secL, listTop - 6.0f, secLW, viewH + 8.0f);
  for (int i = 0; i < hr->count; i++) {
    float yy = listTop + ((float)i - hub3Hlth.scrollAtual) * stride;
    if (yy + rowH < listTop - 8.0f || yy > listTop + viewH + 8.0f) continue;
    float f = hub3FocusEase(hub3Hlth.focoAnim[i], red);
    hub3HealthDesenharItemRow(rx, yy, rw, rowH, &hr->items[i], f, ringOk,
                              dotScale, dotAlfa, 1.0f, i, 1);
  }
  gfx_recorte_voltar(clip);

  /* Right inspector for focused result item */
  int sel = (hub3Hlth.focoLista >= 0 && hub3Hlth.focoLista < hr->count) ? hub3Hlth.focoLista : 0;
  const AioHealthItem *cur = (hr->count > 0) ? &hr->items[sel] : NULL;
  const char *inspTit = cur ? cur->name : i18n("Saúde do Usenet");
  const char *inspHelp = (cur && cur->message[0]) ? cur->message
                       : i18n("Confira indexadores, pontes e servidores NNTP.");

  hub3HealthCena(hr, sel);
  float iy = hub3CabecalhoInspetor(inspTit, inspHelp, 1.0f);
  float countAlfa = hubHealthCountAlfa(&hub3Hlth.anim);
  hub3HealthDesenharKpis(ix, iy, iw, u, 0, countAlfa);
  iy += 126.0f;

  if (cur) {
    char errVal[224];
    if (cur->ok) {
      snprintf(errVal, sizeof errVal, "OK · %.0f ms", cur->elapsedMs >= 0.0 ? cur->elapsedMs : 0.0);
    } else if (cur->message[0]) {
      const char *stLbl = !strcmp(cur->status, "uncertain") ? i18n("Aviso") : i18n("Falha");
      snprintf(errVal, sizeof errVal, "%s · %.140s", stLbl, cur->message);
    } else {
      snprintf(errVal, sizeof errVal, "%s",
               !strcmp(cur->status, "uncertain") ? i18n("Aviso") : i18n("Falha"));
    }
    Hub3FatoLinha fatos[2] = {
      { cur->ok ? i18n("Último status") : i18n("Erro"), errVal,
        cur->ok ? NV_C_PRESSURE_OK : (!strcmp(cur->status, "uncertain") ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_CRIT) },
      { i18n("Desde"), hub3Hlth.ultimoTesteHora[0] ? hub3Hlth.ultimoTesteHora : "—", NV_C_TEXT_PRIMARY }
    };
    (void)hub3DesenharCaixaFatos(ix, iy, iw, fatos, 2, 1.0f);
  }

  float bx = ix;
  float by = 868.0f + HUB_PE;
  bx += hub3BotaoAcao(bx, by, 52.0f, i18n("Corrigir credenciais"), "aj_key", 0,
                      hub3Hlth.focoPainel == 1 && hub3Hlth.focoAcao == 0,
                      hubReadOnlyWgt(), 1.0f, hub3HealthPtrFoco, hub3HealthPtrClick, 0, 1) + 16.0f;
  hub3BotaoAcao(bx, by, 52.0f, i18n("Testar novamente"), "aj_rotate-cw", 0,
                hub3Hlth.focoPainel == 1 && hub3Hlth.focoAcao == 1,
                hubReadOnlyWgt(), 1.0f, hub3HealthPtrFoco, hub3HealthPtrClick, 1, 1);

  if (ringOk) {
    const char *k[] = { "OK", "▲ ▼", "Voltar" };
    const char *l[] = { (cur && !cur->ok) ? "Corrigir" : "Testar novamente", "Itens", "Diagnóstico" };
    hubDicas(k, l, 3, ix, 952.0f + HUB_PE, 0, 1.0f);
  }
}

/* ============================================================================
 * 5. Limpeza transitória & Hooks de captura (#ifdef NV_SHOT_HOOKS)
 * ============================================================================ */

HUB3_API void hub3ResetTransientState(void) {
  hub3PickerFechar();
  hub3NntpFechar();
  hub3ProxyFechar();
  hub3HealthFechar();
}

#ifdef NV_SHOT_HOOKS
HUB3_API void hub3ShotPicker(int spec, int focoRow, int focoAcao) {
  static const char *const kLangVals[14] = {
    "pt-BR", "en", "es", "pt-PT", "fr", "it", "de",
    "ja", "ko", "zh", "ru", "ar", "nl", "pl"
  };
  static const char *const kLangLbls[14] = {
    "Português (Brasil)", "Inglês", "Espanhol", "Português (Portugal)",
    "Francês", "Italiano", "Alemão", "Japonês", "Coreano",
    "Chinês", "Russo", "Árabe", "Holandês", "Polonês"
  };
  static char vals[14][AIO_CHOICE_VAL], lbls[14][AIO_CHOICE_ROT];
  AioPresetOption opt;
  memset(&opt, 0, sizeof opt);
  opt.choices = vals; opt.choiceLabels = lbls;
  snprintf(opt.id, sizeof opt.id, "%s", spec == 1 ? "searchLanguage" : "preferredLanguages");
  snprintf(opt.name, sizeof opt.name, "%s",
           spec == 1 ? i18n("Idioma") : i18n("Idiomas preferidos"));
  snprintf(opt.defaultVal, sizeof opt.defaultVal, "en");
  opt.nChoices = 14;
  for (int i = 0; i < 14; i++) {
    snprintf(opt.choices[i], sizeof opt.choices[0], "%s", kLangVals[i]);
    snprintf(opt.choiceLabels[i], sizeof opt.choiceLabels[0], "%s", kLangLbls[i]);
  }

  if (spec == 1) {
    const char *sel[] = { "pt-BR" };
    (void)hub3PickerAbrir("", "MediaFusion", &opt, 0, sel, 1);
    hub3Pick.estado.foco = (focoRow >= 0 && focoRow < 14) ? focoRow : 2;
  } else if (spec == 2) {
    opt.hasMax = 1; opt.maxVal = 5.0;
    const char *sel[] = { "pt-BR", "en", "es" };
    (void)hub3PickerAbrir("", "MediaFusion", &opt, 1, sel, 3);
    hub3Pick.estado.foco = (focoRow >= 0 && focoRow < 14) ? focoRow : 7;
  } else if (spec == 3) {
    opt.hasMax = 1; opt.maxVal = 5.0;
    const char *sel[] = { "pt-BR", "en", "es", "fr", "ja" };
    (void)hub3PickerAbrir("", "MediaFusion", &opt, 1, sel, 5);
    hub3Pick.estado.foco = (focoRow >= 0 && focoRow < 14) ? focoRow : 5;
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_LIMITE;
  } else {
    opt.required = 1; opt.hasMin = 1; opt.minVal = 1.0;
    (void)hub3PickerAbrir("", "MediaFusion", &opt, 1, NULL, 0);
    hub3Pick.estado.foco = (focoRow >= 0 && focoRow < 14) ? focoRow : 0;
    hub3Pick.avisoTipo = HUB3_PICK_AVISO_OBRIGATORIO;
  }
  hub3Pick.focoPainel = (focoAcao >= 0) ? 1 : 0;
  hub3Pick.focoAcao = (focoAcao >= 0) ? focoAcao : 0;
  memset(hub3Pick.focoAnim, 0, sizeof hub3Pick.focoAnim);
  if (hub3Pick.focoPainel == 0 && hub3Pick.estado.foco >= 0 && hub3Pick.estado.foco < 14) {
    hub3Pick.focoAnim[hub3Pick.estado.foco] = 1.0f;
  }
  hub3ScrollKeepMargin(hub3Pick.estado.foco, 14, HUB3_PICK_VIS_ROWS, &hub3Pick.scrollAlvo);
  hub3Pick.scrollAtual = (float)hub3Pick.scrollAlvo;
}

HUB3_API void hub3ShotNntp(int spec) {
  (void)hub3NntpAbrir(0, "");
  snprintf(hub3Nntp.usedByAddons, sizeof hub3Nntp.usedByAddons, "Easynews++ · AltMount");
  if (spec == 7) {
    hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
    hub3Nntp.focoLista = 0;
    hub3Nntp.focoPainel = 0;
    return;
  }
  HubNntpServidor s[3];
  hubNntpPadrao(&s[0]);
  snprintf(s[0].host, sizeof s[0].host, "news.eweka.nl");
  s[0].port = 563; s[0].ssl = 1; s[0].maxConnections = 40; s[0].isBackup = 0;
  snprintf(s[0].username, sizeof s[0].username, "usuario.demo");
  snprintf(s[0].password, sizeof s[0].password, "fixture-hidden-1");

  hubNntpPadrao(&s[1]);
  snprintf(s[1].host, sizeof s[1].host, "reader.usenetserver.net");
  s[1].port = 443; s[1].ssl = 1; s[1].maxConnections = 20; s[1].isBackup = 1;
  snprintf(s[1].username, sizeof s[1].username, "usuario.demo");
  snprintf(s[1].password, sizeof s[1].password, "fixture-hidden-2");

  hubNntpPadrao(&s[2]);
  snprintf(s[2].host, sizeof s[2].host, "news.newsdemon.net");
  s[2].port = 119; s[2].ssl = 0; s[2].maxConnections = 10; s[2].isBackup = 1;
  snprintf(s[2].username, sizeof s[2].username, "usuario.demo");
  snprintf(s[2].password, sizeof s[2].password, "fixture-hidden-3");

  for (int i = 0; i < 3; i++) {
    (void)hubNntpListaAdicionar(&hub3Nntp.lista, &s[i], 0);
    hubNntpLimparServidor(&s[i]);
  }
  hub3Nntp.lastLatencyMs[1] = 132;

  if (spec == 5) {
    hub3Nntp.modo = HUB3_NNTP_MODO_LISTA;
    hub3Nntp.focoLista = 1;
    memset(hub3Nntp.focoAnim, 0, sizeof hub3Nntp.focoAnim);
    hub3Nntp.focoAnim[1] = 1.0f;
  } else if (spec == 6) {
    hub3NntpAbrirEditor(1);
    hub3Nntp.editCampo = HUB3_NNTP_CAMPO_SENHA;
    hub3Nntp.qrDemoRemS = 292;
    memset(hub3Nntp.focoAnim, 0, sizeof hub3Nntp.focoAnim);
    hub3Nntp.focoAnim[HUB3_NNTP_CAMPO_SENHA] = 1.0f;
  } else {
    hub3NntpAbrirEditor(2);
    hub3Nntp.editCampo = HUB3_NNTP_CAMPO_FINAL;
    (void)hubNntpConfirmarRemocao(&hub3Nntp.lista, 2, 0);
    memset(hub3Nntp.focoAnim, 0, sizeof hub3Nntp.focoAnim);
    hub3Nntp.focoAnim[HUB3_NNTP_CAMPO_FINAL] = 1.0f;
  }
}

HUB3_API void hub3ShotProxy(int spec) {
  hub3ProxyAbrir();
  if (spec == 2) {
    hub3Px.foco = HUB3_PX_ID;
    snprintf(hub3Px.forcedHostHint, sizeof hub3Px.forcedHostHint, "stremthru.elfhosted.net");
  } else {
    hub3Px.foco = HUB3_PX_FAILOVER_TIMEOUT;
    hub3Px.forcedHostHint[0] = '\0';
  }
  memset(hub3Px.focoAnim, 0, sizeof hub3Px.focoAnim);
  hub3Px.focoAnim[hub3Px.foco] = 1.0f;
}

HUB3_API void hub3ShotHealth(int spec, Uint32 agora) {
  hub3HealthAbrir(agora);
  snprintf(hub3Hlth.ultimoTesteHora, sizeof hub3Hlth.ultimoTesteHora, "21:32");
  if (spec == 5) {
    hub3Hlth.testando = 0;
  } else if (spec == 4) {
    hub3Hlth.testando = 1;
    hub3Hlth.progressoConcluidos = 3;
    hub3Hlth.progressoTotal = 8;
    hubHealthAnimIniciar(&hub3Hlth.anim);
    hub3Hlth.anim.spinDeg = 120.0f;
  } else if (spec == 6) {
    hub3Hlth.testando = 0;
    hub3Hlth.ultimoRetryAfterS = 38;
    rateCooldownSet(apiBase[0] ? apiBase : host, 1, 38, agora);
  } else {
    hub3Hlth.testando = 0;
    hubHealthAnimConcluir(&hub3Hlth.anim, 0.75f, 1);
    hub3Hlth.anim.dotProg = 1.0f;
    hub3Hlth.anim.countProg = 1.0f;
    hub3Hlth.anim.barProg = 1.0f;
    hub3Hlth.anim.barAtual = 0.75f;
    int failIdx = 0;
    if (editState.healthResult) {
      for (int i = 0; i < editState.healthResult->count; i++) {
        if (!editState.healthResult->items[i].ok &&
            strcmp(editState.healthResult->items[i].status, "uncertain") != 0) {
          failIdx = i;
          break;
        }
      }
    }
    hub3Hlth.focoLista = failIdx;
    memset(hub3Hlth.focoAnim, 0, sizeof hub3Hlth.focoAnim);
    hub3Hlth.focoAnim[failIdx] = 1.0f;
  }
}
#endif
