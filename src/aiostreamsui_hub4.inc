/* ============================================================================
 * Hub AIOStreams — Onda 1C (HUB-4):
 *   1) Modal Pergunta F09 W1WJJ corpo: tabela (MV-05, fora de NV_SHOT_HOOKS)
 *   2) Templates da comunidade, Prévia/Diff/Conflito/Bloqueio (HT-07, HT-01..03)
 *      & Revisar/Aplicar/Conflito Servidor/Pós-aplicação/Desfazer (HT-04..06, MV-08)
 *   3) Pareamento QR no Inspetor de CONTA (HP-01..07, MV-07)
 *
 * Incluído por src/aiostreamsui.c na Onda 2 logo após aiostreamsui_hub3.inc
 * (e após aiostreamsui_edit.inc). Não altera nenhum outro arquivo.
 *
 * ----------------------------------------------------------------------------
 * RESUMO DAS ASSINATURAS PÚBLICAS (static) PARA PLUGAR NA ONDA 2:
 *
 * [Pergunta F09 W1WJJ — MV-05]
 *   void hub4PerguntaReset(void);
 *   void hub4PerguntaAbrir(const Hub4PerguntaCfg *cfg);
 *   void hub4PerguntaAbrirSimples(const char *titulo, const char *sub,
 *                                 const char *cta0, const char *cta1, const char *cta2,
 *                                 int destrutivo1, Hub4PerguntaCb cb, void *ctx);
 *   void hub4PerguntaAbrirSaidaRascunho(int nPendentes,
 *                                       Hub4PerguntaCb cb, void *ctx);
 *   void hub4PerguntaFechar(void);
 *   int  hub4PerguntaAberta(void);
 *   int  hub4PerguntaVisivel(void);
 *   int  hub4PerguntaBloqueiaFundo(void);
 *   int  hub4PerguntaEvento(const SDL_Event *e);
 *   void hub4PerguntaAtualizar(float dt);
 *   void hub4PerguntaDesenhar(Uint32 agora);
 *
 * [Toast MV-08 (base y=1032, 4s / 8s com ação, crossfade)]
 *   void hub4ToastReset(void);
 *   void hub4ToastMostrar(const char *msg, int comAcao, Uint32 agora);
 *   void hub4ToastDesenhar(Uint32 agora);
 *
 * [Templates HT-07, HT-01..03]
 *   void hub4TmplReset(void);
 *   int  hub4TmplAbrirPrevia(const AioCommunityItem *item,
 *                            const char *anteriorJson, size_t anteriorLen);
 *   int  hub4TmplEvento(const SDL_Event *e);
 *   void hub4TmplAtualizar(float dt, Uint32 agora);
 *   void hub4TmplDesenhar(Uint32 agora);
 *
 * [Revisar / Aplicar / Conflito Servidor / Pós-aplicação HT-04..06]
 *   void hub4RevisarReset(void);
 *   void hub4RevisarAbrir(void);
 *   int  hub4RevisarEvento(const SDL_Event *e);
 *   void hub4RevisarDesenhar(Uint32 agora);
 *   int  hub4RecarregarBasePreservandoRascunho(void);
 *   int  hub4RevisarAguardandoRecarga(void);
 *   int  hub4RevisarAplicarNovaBaseline(const char *novaR0Json, size_t novaR0Len);
 *   void hub4RevisarNotificarAplicado(Uint32 agora);
 *   void hub4RevisarNotificarDesfeito(Uint32 agora);
 *   void hub4RevisarNotificarConflito(Uint32 agora);
 *   void hub4RevisarNotificarErroEnvio(void);
 *
 * [Pareamento QR no Inspetor de CONTA HP-01..07 — MV-07]
 *   void hub4PairReset(void);
 *   int  hub4PairIniciar(const char *origem, const char *apiBaseUrl);
 *   void hub4PairDefinirCallbackAutorizado(Hub4PairAuthCb cb, void *ctx);
 *   void hub4PairCancelar(void);
 *   int  hub4PairAtivo(void);
 *   int  hub4PairEvento(const SDL_Event *e);
 *   void hub4PairAtualizar(float dt, Uint32 agora);
 *   void hub4PairDesenharInspetor(float x, float y, float w, float h, Uint32 agora);
 *
 * [Hooks NV_SHOT_HOOKS (apenas quando #ifdef NV_SHOT_HOOKS)]
 *   void hub4ShotPerguntaOverride(float prog, int aberta, int focoBtn);
 *   void hub4ShotToastOverride(const char *msg, int comAcao, float animProg);
 *   int  hub4ShotTmplPrevia(const AioCommunityItem *item,
 *                           const char *atualJson, const char *anteriorJson,
 *                           int abrirConflito, int focoBtn);
 *   void hub4ShotRevisarEstado(int modo, const char *horaAplicado,
 *                              const char *horaDesfazer, int minRestantes, int focoBtn);
 *   void hub4ShotPairDefinir(int pairState, int focoBtn, int restanteS,
 *                            int tentativas, int erroTransporte,
 *                            const char *origem, float animProg);
 * ============================================================================ */

#include "aiohub_mov.h"
#include "aiohub_regras.h"

#if defined(__GNUC__) || defined(__clang__)
#define HUB4_API static __attribute__((unused))
#else
#define HUB4_API static
#endif

/* ============================================================================
 * Helpers compartilhados de desenho (100% tokens NV_* de src/nv_tokens.h)
 * ============================================================================ */

static void hub4FormatHoraAtual(char *out, size_t cap, int offsetMin) {
  if (!out || cap == 0u) return;
  time_t now = time(NULL);
  if (offsetMin != 0) now += (time_t)offsetMin * 60;
  struct tm clk;
  localtime_r(&now, &clk);
  strftime(out, cap, "%H:%M", &clk);
}

static uint64_t hub4Fnv1a64(const char *s) {
  uint64_t h = 14695981039346656037ULL;
  if (!s) return h;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    h ^= (uint64_t)(*p);
    h *= 1099511628211ULL;
  }
  return h;
}

static float hub4BlocoTexto(TxtEstilo est, const char *s, float x, float y,
                            float maxW, float leading, int maxLines,
                            unsigned tok, float alpha) {
  if (!s || !s[0] || maxLines <= 0 || alpha <= 0.002f) return 0.0f;
  char line[256] = "";
  char word[256] = "";
  const char *p = s;
  int ln = 0;
  while (*p && ln < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    size_t wi = 0;
    while (p[wi] && p[wi] != ' ' && p[wi] != '\n' && wi < sizeof word - 1u) wi++;
    memcpy(word, p, wi);
    word[wi] = '\0';
    int hadNl = (p[wi] == '\n');
    p += wi + (hadNl ? 1u : 0u);
    char cand[520];
    if (line[0]) snprintf(cand, sizeof cand, "%s %s", line, word);
    else snprintf(cand, sizeof cand, "%s", word);
    if (line[0] && largura(est, cand) > maxW && ln + 1 < maxLines) {
      hubTxtBruta(est, line, x, y + (float)ln * leading, maxW, tok, alpha, 0);
      ln++;
      snprintf(line, sizeof line, "%s", word);
    } else {
      size_t clen = strlen(cand);
      if (clen >= sizeof line) clen = sizeof line - 1u;
      memcpy(line, cand, clen);
      line[clen] = '\0';
    }
    if (hadNl && ln + 1 < maxLines) {
      hubTxtBruta(est, line, x, y + (float)ln * leading, maxW, tok, alpha, 0);
      ln++;
      line[0] = '\0';
    }
  }
  if (line[0] && ln < maxLines) {
    hubTxtBruta(est, line, x, y + (float)ln * leading, maxW, tok, alpha, 0);
    ln++;
  }
  return (float)ln * leading;
}

static int hub4DiffItemSecreto(const AioJsonDiffItem *d) {
  if (!d) return 0;
  if (aiojson_path_is_secret(d->path) || editSchemaSecretPath(d->path)) return 1;
  if (!strcmp(d->before, "***") || !strcmp(d->after, "***")) return 1;
  if (strstr(d->before, "segredos ocultos") || strstr(d->after, "segredos ocultos")) return 1;
  return 0;
}

static const char *hub4TraduzirTokenValor(const char *tok) {
  if (!tok || !tok[0]) return "";
  if (hubStrEqCi(tok, "Portuguese") || hubStrEqCi(tok, "pt") || hubStrEqCi(tok, "pt-BR")) return i18n("Português");
  if (hubStrEqCi(tok, "English") || hubStrEqCi(tok, "en")) return i18n("Inglês");
  if (hubStrEqCi(tok, "Spanish") || hubStrEqCi(tok, "es")) return i18n("Espanhol");
  if (hubStrEqCi(tok, "French") || hubStrEqCi(tok, "fr")) return i18n("Francês");
  if (hubStrEqCi(tok, "German") || hubStrEqCi(tok, "de")) return i18n("Alemão");
  if (hubStrEqCi(tok, "Japanese") || hubStrEqCi(tok, "ja")) return i18n("Japonês");
  if (hubStrEqCi(tok, "Italian") || hubStrEqCi(tok, "it")) return i18n("Italiano");
  if (hubStrEqCi(tok, "default") || hubStrEqCi(tok, "aiostreams")) return i18n("Padrão");
  if (hubStrEqCi(tok, "compact")) return i18n("Compacto");
  if (hubStrEqCi(tok, "custom")) return i18n("Personalizado");
  if (hubStrEqCi(tok, "gdrive")) return "GDrive";
  if (hubStrEqCi(tok, "prism")) return "Prism";
  if (hubStrEqCi(tok, "torrentio")) return "Torrentio";
  if (hubStrEqCi(tok, "stremthru")) return "StremThru";
  if (hubStrEqCi(tok, "mediaflow")) return "MediaFlow";
  return tok;
}

static void hub4RotuloCampo(const char *path, char *out, size_t cap) {
  if (!out || !cap) return;
  out[0] = '\0';
  if (!path || !path[0]) return;
  if (!strcmp(path, "excludeUncached")) {
    snprintf(out, cap, "%s", i18n("Excluir resultados fora de cache"));
    return;
  }
  if (!strcmp(path, "preferredLanguages")) {
    snprintf(out, cap, "%s", i18n("Idiomas preferidos"));
    return;
  }
  if (!strncmp(path, "resultLimits", 12)) {
    snprintf(out, cap, "%s", i18n("Limites"));
    return;
  }
  if (!strncmp(path, "formatter", 9)) {
    snprintf(out, cap, "%s", i18n("Formatador"));
    return;
  }
  if (!strncmp(path, "sortCriteria", 12)) {
    snprintf(out, cap, "%s", i18n("Ordenação"));
    return;
  }
  if (!strcmp(path, "failover.timeout")) {
    snprintf(out, cap, "%s", i18n("Tempo limite de failover"));
    return;
  }
  if (!strcmp(path, "failover.enabled")) {
    snprintf(out, cap, "%s", i18n("Failover automático"));
    return;
  }
  if (!strcmp(path, "precacheNextEpisode")) {
    snprintf(out, cap, "%s", i18n("Pré-carregar próximo episódio"));
    return;
  }
  if (!strncmp(path, "proxy.credentials", 17)) {
    snprintf(out, cap, "%s · %s", i18n("Proxy"), i18n("Credenciais"));
    return;
  }
  if (!strncmp(path, "services.", 9)) {
    const char *seg = path + 9;
    const char *dot = strchr(seg, '.');
    char svcId[64] = "";
    if (dot && (size_t)(dot - seg) < sizeof svcId) {
      size_t sl = (size_t)(dot - seg);
      memcpy(svcId, seg, sl);
      svcId[sl] = '\0';
      int isNum = 1;
      for (size_t i = 0; i < sl; i++) {
        if (svcId[i] < '0' || svcId[i] > '9') { isNum = 0; break; }
      }
      if (isNum) {
        char idPath[96];
        snprintf(idPath, sizeof idPath, "services.%s.id", svcId);
        char realId[64] = "";
        editReadStr(idPath, realId, sizeof realId, "");
        if (realId[0]) snprintf(svcId, sizeof svcId, "%s", realId);
        else svcId[0] = '\0';
      }
    }
    char svcDisp[64] = "";
    if (svcId[0]) hubNomeServicoExibicao(svcId, svcDisp, sizeof svcDisp);
    if (strstr(path, "credentials") || strstr(path, "apiKey") || strstr(path, "token")) {
      snprintf(out, cap, "%s · %s", svcDisp[0] ? svcDisp : i18n("Serviços"), i18n("Credenciais"));
      return;
    }
    if (svcDisp[0]) {
      snprintf(out, cap, "%s", svcDisp);
      return;
    }
  }
  if (!strncmp(path, "presets.", 8) && strstr(path, ".resources")) {
    snprintf(out, cap, "%s · %s", i18n("Add-ons"), i18n("Recursos"));
    return;
  }
  if (!strncmp(path, "presets.", 8) && strstr(path, ".mediaTypes")) {
    snprintf(out, cap, "%s · %s", i18n("Add-ons"), i18n("Tipos de mídia"));
    return;
  }
  dashboardLabel(path, out, cap);
}

static size_t hub4CopiarUtf8SeguroN(char *dst, size_t cap, const char *src, size_t srcLen) {
  if (!dst || cap == 0u) return 0u;
  if (!src || srcLen == 0u) {
    dst[0] = '\0';
    return 0u;
  }
  size_t maxOut = cap - 1u;
  size_t realLen = 0u;
  while (realLen < srcLen && src[realLen] != '\0') realLen++;
  size_t n = realLen < maxOut ? realLen : maxOut;
  if (n > 0u) memcpy(dst, src, n);
  if (realLen > maxOut && n > 0u) {
    size_t lead = n - 1u;
    while (lead > 0u && (((unsigned char)dst[lead]) & 0xC0u) == 0x80u) {
      lead--;
    }
    unsigned char lb = (unsigned char)dst[lead];
    size_t need = 0u;
    if ((lb & 0x80u) == 0x00u) need = 1u;
    else if ((lb & 0xE0u) == 0xC0u) need = 2u;
    else if ((lb & 0xF0u) == 0xE0u) need = 3u;
    else if ((lb & 0xF8u) == 0xF0u) need = 4u;
    size_t have = n - lead;
    if (need == 0u || have < need) n = lead;
    else if (have > need) n = lead + need;
  }
  dst[n] = '\0';
  return n;
}

static size_t hub4CopiarUtf8Seguro(char *dst, size_t cap, const char *src) {
  return hub4CopiarUtf8SeguroN(dst, cap, src, src ? strlen(src) : 0u);
}

static void hub4AnexarUtf8Seguro(char *dst, size_t cap, size_t *pos, const char *src) {
  if (!dst || !pos || !src || *pos >= cap) return;
  size_t rem = cap - *pos;
  if (rem <= 1u) return;
  *pos += hub4CopiarUtf8Seguro(dst + *pos, rem, src);
}

static void hub4FormatarValorDiff(const char *path, const char *raw, char *out, size_t cap) {
  if (!out || !cap) return;
  out[0] = '\0';
  if (!raw || !raw[0] || !strcmp(raw, "-") || !strcmp(raw, "(ausente)") || !strcmp(raw, "null")) {
    hub4CopiarUtf8Seguro(out, cap, i18n("Não informado"));
    return;
  }
  if (!strcmp(raw, "true")) {
    hub4CopiarUtf8Seguro(out, cap, i18n("Ativado"));
    return;
  }
  if (!strcmp(raw, "false")) {
    hub4CopiarUtf8Seguro(out, cap, i18n("Desligado"));
    return;
  }
  if (raw[0] == '[') {
    size_t rlen = strlen(raw);
    if (rlen >= 3u && raw[rlen - 1u] == ']') {
      /* Check compact count token like "[20]" emitted by hubTmplFormatNode for long arrays. */
      int allDigits = 1;
      for (size_t i = 1u; i + 1u < rlen; i++) {
        if (raw[i] < '0' || raw[i] > '9') { allDigits = 0; break; }
      }
      if (allDigits) {
        long cnt = strtol(raw + 1, NULL, 10);
        char tmp[64];
        snprintf(tmp, sizeof tmp, "%ld %s", cnt, i18n("Itens"));
        hub4CopiarUtf8Seguro(out, cap, tmp);
        return;
      }
      /* Parse JSON array into human-readable comma-separated values. */
      AioJsonArena a;
      if (aiojson_arena_init(&a, 32768u)) {
        AioJsonDoc doc;
        if (aiojson_parse(&a, raw, rlen, &doc) == AIOJSON_OK &&
            doc.root && doc.root->type == AIOJSON_ARRAY) {
          size_t pos = 0u;
          int shown = 0, total = 0;
          for (const AioJsonElem *e = doc.root->u.arr.first; e; e = e->next) {
            if (!e->val) continue;
            total++;
            if (shown >= 3) continue;
            char itemBuf[64] = "";
            if (e->val->type == AIOJSON_STRING) {
              hub4CopiarUtf8SeguroN(itemBuf, sizeof itemBuf,
                                    e->val->u.str.text, e->val->u.str.len);
            } else {
              const char *rp = NULL;
              size_t rl = 0u;
              if (aiojson_node_raw(&doc, e->val, &rp, &rl) && rp && rl > 0u) {
                hub4CopiarUtf8SeguroN(itemBuf, sizeof itemBuf, rp, rl);
              }
            }
            if (!itemBuf[0]) continue;
            const char *disp = hub4TraduzirTokenValor(itemBuf);
            if (shown > 0) {
              size_t savedPos = pos;
              if (pos + 2u < cap) {
                hub4AnexarUtf8Seguro(out, cap, &pos, ", ");
                size_t beforeDisp = pos;
                hub4AnexarUtf8Seguro(out, cap, &pos, disp);
                if (pos == beforeDisp) {
                  pos = savedPos;
                  out[pos] = '\0';
                }
              }
            } else {
              hub4AnexarUtf8Seguro(out, cap, &pos, disp);
            }
            shown++;
          }
          if (total > shown && pos + 8u < cap) {
            snprintf(out + pos, cap - pos, " +%d", total - shown);
          }
          aiojson_arena_free(&a);
          if (out[0]) return;
          hub4CopiarUtf8Seguro(out, cap, i18n("Não informado"));
          return;
        }
        aiojson_arena_free(&a);
      }
    }
  }
  /* Format timeout numeric values cleanly (e.g. 12000 -> 12 000 ms). */
  if (path && strstr(path, "timeout")) {
    char *end = NULL;
    long long v = strtoll(raw, &end, 10);
    if (end && end != raw && *end == '\0' && v >= 1000) {
      long long th = v / 1000;
      long long rm = v % 1000;
      char tmp[64];
      snprintf(tmp, sizeof tmp, "%lld %03lld ms", th, rm);
      hub4CopiarUtf8Seguro(out, cap, tmp);
      return;
    }
  }
  const char *mapped = hub4TraduzirTokenValor(raw);
  hub4CopiarUtf8Seguro(out, cap, mapped);
}

/* ============================================================================
 * 1. MODAL PERGUNTA F09 W1WJJ corpo: tabela (MV-05 — fora de NV_SHOT_HOOKS)
 * ============================================================================ */

#define HUB4_PERG_MAX_BOTOES  3
#define HUB4_PERG_MAX_KPIS    5
#define HUB4_PERG_MAX_LINHAS  5

typedef enum {
  HUB4_PERG_SIMPLES = 0,
  HUB4_PERG_TABELA = 1,
  HUB4_PERG_CONFLITO = 2,
  HUB4_PERG_AVISO = 3
} Hub4PerguntaCorpoTipo;

typedef struct {
  int valor;
  char rotulo[48];
  unsigned valorTok;
} Hub4PerguntaKpi;

typedef struct {
  char path[128];
  char antes[96];
  char depois[96];
  char selo[48];
  unsigned seloTxtTok;
  unsigned seloBgTok;
  int secreto;
} Hub4PerguntaLinha;

typedef struct {
  char rotulo[96];
  int acaoId;
  int destrutivo;
} Hub4PerguntaBotao;

typedef void (*Hub4PerguntaCb)(int acaoId, void *ctx);

typedef struct {
  Hub4PerguntaCorpoTipo corpo;
  char titulo[192];
  char sub[320];
  /* HUB4_PERG_TABELA */
  int nKpis;
  Hub4PerguntaKpi kpis[HUB4_PERG_MAX_KPIS];
  int nLinhas;
  Hub4PerguntaLinha linhas[HUB4_PERG_MAX_LINHAS];
  char rodape[192];
  /* HUB4_PERG_CONFLITO */
  char esqKicker[64];
  char esqValor[96];
  char esqSub[96];
  char dirKicker[64];
  char dirValor[96];
  char dirSub[96];
  char conflitoContagem[64];
  /* HUB4_PERG_AVISO */
  char avisoIcone[48];
  unsigned avisoIconeTok;
  char avisoCaminho[128];
  char avisoTexto[192];
  /* Ações (1..3 botões no slot de 72 px = 12 + 60 px) */
  int nBotoes;
  Hub4PerguntaBotao botoes[HUB4_PERG_MAX_BOTOES];
  int focoInicial;
  int acaoCancelar;
  Hub4PerguntaCb aoConfirmar;
  void *ctx;
} Hub4PerguntaCfg;

typedef struct {
  HubPerguntaAnim anim;
  Hub4PerguntaCfg cfg;
  int foco;
  int confirmado;
  int cancelarEnviado;
#ifdef NV_SHOT_HOOKS
  int shotOverride;
#endif
} Hub4PerguntaEstado;

static Hub4PerguntaEstado gHub4Perg;

HUB4_API void hub4PerguntaReset(void) {
  memset(&gHub4Perg, 0, sizeof gHub4Perg);
  hubPerguntaAnimReset(&gHub4Perg.anim);
}

HUB4_API int hub4PerguntaAberta(void) {
  return gHub4Perg.anim.aberta != 0;
}

HUB4_API int hub4PerguntaVisivel(void) {
  return hubPerguntaVisivel(&gHub4Perg.anim);
}

HUB4_API int hub4PerguntaBloqueiaFundo(void) {
  return gHub4Perg.anim.aberta || gHub4Perg.anim.alfa > 0.002f;
}

HUB4_API void hub4PerguntaAbrir(const Hub4PerguntaCfg *cfg) {
  if (!cfg) return;
  int jaAberta = gHub4Perg.anim.aberta;
  float progAnt = gHub4Perg.anim.prog;
  float alfaAnt = gHub4Perg.anim.alfa;
  float dyAnt = gHub4Perg.anim.dy;
  gHub4Perg.cfg = *cfg;
  if (gHub4Perg.cfg.nBotoes <= 0) {
    gHub4Perg.cfg.nBotoes = 1;
    snprintf(gHub4Perg.cfg.botoes[0].rotulo, sizeof gHub4Perg.cfg.botoes[0].rotulo,
             "%s", i18n("Fechar"));
    gHub4Perg.cfg.botoes[0].acaoId = 0;
    gHub4Perg.cfg.botoes[0].destrutivo = 0;
  }
  if (gHub4Perg.cfg.nBotoes > HUB4_PERG_MAX_BOTOES) {
    gHub4Perg.cfg.nBotoes = HUB4_PERG_MAX_BOTOES;
  }
  if (gHub4Perg.cfg.nKpis > HUB4_PERG_MAX_KPIS) {
    gHub4Perg.cfg.nKpis = HUB4_PERG_MAX_KPIS;
  }
  if (gHub4Perg.cfg.nLinhas > HUB4_PERG_MAX_LINHAS) {
    gHub4Perg.cfg.nLinhas = HUB4_PERG_MAX_LINHAS;
  }
  int fi = gHub4Perg.cfg.focoInicial;
  if (fi < 0 || fi >= gHub4Perg.cfg.nBotoes) fi = 0;
  gHub4Perg.foco = fi;
  gHub4Perg.confirmado = 0;
  gHub4Perg.cancelarEnviado = 0;
#ifdef NV_SHOT_HOOKS
  gHub4Perg.shotOverride = 0;
#endif
  if (jaAberta) {
    gHub4Perg.anim.aberta = 1;
    gHub4Perg.anim.prog = progAnt;
    gHub4Perg.anim.alfa = alfaAnt;
    gHub4Perg.anim.dy = dyAnt;
  } else {
    hubPerguntaAnimReset(&gHub4Perg.anim);
    hubPerguntaAnimAbrir(&gHub4Perg.anim);
  }
}

HUB4_API void hub4PerguntaAbrirSimples(const char *titulo, const char *sub,
                                       const char *cta0, const char *cta1, const char *cta2,
                                       int destrutivo1, Hub4PerguntaCb cb, void *ctx) {
  Hub4PerguntaCfg cfg;
  memset(&cfg, 0, sizeof cfg);
  cfg.corpo = HUB4_PERG_SIMPLES;
  snprintf(cfg.titulo, sizeof cfg.titulo, "%s", titulo ? titulo : "");
  snprintf(cfg.sub, sizeof cfg.sub, "%s", sub ? sub : "");
  cfg.nBotoes = 0;
  if (cta0 && cta0[0]) {
    snprintf(cfg.botoes[cfg.nBotoes].rotulo, sizeof cfg.botoes[0].rotulo, "%s", cta0);
    cfg.botoes[cfg.nBotoes].acaoId = 1;
    cfg.botoes[cfg.nBotoes].destrutivo = 0;
    cfg.nBotoes++;
  }
  if (cta1 && cta1[0]) {
    snprintf(cfg.botoes[cfg.nBotoes].rotulo, sizeof cfg.botoes[0].rotulo, "%s", cta1);
    cfg.botoes[cfg.nBotoes].acaoId = 2;
    cfg.botoes[cfg.nBotoes].destrutivo = destrutivo1 ? 1 : 0;
    cfg.nBotoes++;
  }
  if (cta2 && cta2[0]) {
    snprintf(cfg.botoes[cfg.nBotoes].rotulo, sizeof cfg.botoes[0].rotulo, "%s", cta2);
    cfg.botoes[cfg.nBotoes].acaoId = 0;
    cfg.botoes[cfg.nBotoes].destrutivo = 0;
    cfg.nBotoes++;
  }
  if (cfg.nBotoes == 0) {
    snprintf(cfg.botoes[0].rotulo, sizeof cfg.botoes[0].rotulo, "%s", i18n("Fechar"));
    cfg.botoes[0].acaoId = 0;
    cfg.nBotoes = 1;
  }
  cfg.focoInicial = 0;
  cfg.acaoCancelar = 0;
  cfg.aoConfirmar = cb;
  cfg.ctx = ctx;
  hub4PerguntaAbrir(&cfg);
}

HUB4_API void hub4PerguntaAbrirSaidaRascunho(int nPendentes, Hub4PerguntaCb cb, void *ctx) {
  char sub[256];
  if (nPendentes == 1) {
    snprintf(sub, sizeof sub, "%s",
             i18n("Você tem 1 alteração no rascunho. O que fazer ao sair?"));
  } else {
    snprintf(sub, sizeof sub,
             i18n("Você tem %d alterações no rascunho. O que fazer ao sair?"),
             nPendentes > 0 ? nPendentes : 0);
  }
  hub4PerguntaAbrirSimples(i18n("Alterações pendentes no rascunho"), sub,
                           i18n("Revisar e aplicar"),
                           i18n("Descartar e sair"),
                           i18n("Continuar editando"),
                           1, cb, ctx);
}

HUB4_API void hub4PerguntaFechar(void) {
  hubPerguntaAnimFechar(&gHub4Perg.anim);
  gHub4Perg.confirmado = 0;
}

static void hub4PerguntaAcionarBotao(int idx) {
  if (!gHub4Perg.anim.aberta || gHub4Perg.confirmado) return;
  if (idx < 0 || idx >= gHub4Perg.cfg.nBotoes) return;
  gHub4Perg.confirmado = 1;
  int acaoId = gHub4Perg.cfg.botoes[idx].acaoId;
  Hub4PerguntaCb cb = gHub4Perg.cfg.aoConfirmar;
  void *ctx = gHub4Perg.cfg.ctx;
  hub4PerguntaFechar();
  if (cb) cb(acaoId, ctx);
}

static void hub4PerguntaCancelar(void) {
  if (!gHub4Perg.anim.aberta || gHub4Perg.cancelarEnviado) return;
  gHub4Perg.cancelarEnviado = 1;
  int acaoId = gHub4Perg.cfg.acaoCancelar;
  Hub4PerguntaCb cb = gHub4Perg.cfg.aoConfirmar;
  void *ctx = gHub4Perg.cfg.ctx;
  hub4PerguntaFechar();
  if (cb) cb(acaoId, ctx);
}

static void hub4PerguntaPonteiro(int i, int unused) {
  (void)unused;
  if (!gHub4Perg.anim.aberta) return;
  if (i >= 0 && i < gHub4Perg.cfg.nBotoes) gHub4Perg.foco = i;
}

static void hub4PerguntaClick(int i, int unused) {
  (void)unused;
  if (!gHub4Perg.anim.aberta) return;
  if (i >= 0 && i < gHub4Perg.cfg.nBotoes) {
    gHub4Perg.foco = i;
    hub4PerguntaAcionarBotao(i);
  }
}

HUB4_API int hub4PerguntaEvento(const SDL_Event *e) {
  if (!gHub4Perg.anim.aberta) return 0;
  if (!e) return 1;
  if (e->type == SDL_KEYUP) return 1;
  if (e->type != SDL_KEYDOWN) return 0;

  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    if (!e->key.repeat) hub4PerguntaCancelar();
    return 1;
  }
  if (k == SDLK_LEFT || k == SDLK_UP) {
    if (gHub4Perg.foco > 0) gHub4Perg.foco--;
    return 1;
  }
  if (k == SDLK_RIGHT || k == SDLK_DOWN) {
    if (gHub4Perg.foco + 1 < gHub4Perg.cfg.nBotoes) gHub4Perg.foco++;
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    /* MV-05: ignora OK repetido até soltar; confirma apenas uma vez. */
    if (e->key.repeat) return 1;
    hub4PerguntaAcionarBotao(gHub4Perg.foco);
    return 1;
  }
  /* Confina todo evento de teclado ao modal aberto (bloqueia o fundo). */
  return 1;
}

HUB4_API void hub4PerguntaAtualizar(float dt) {
#ifdef NV_SHOT_HOOKS
  if (gHub4Perg.shotOverride) return;
#endif
  hubPerguntaAnimAtualizar(&gHub4Perg.anim, dt, hubReduzido());
}

static void hub4BotaoModalDesenhar(int id, GfxRect r, const char *nome, int focused,
                                   int destrutivo, float alpha) {
  static char dono;
  if (alpha <= 0.002f) return;
  const float f = foco_vivo(&dono, id, focused);
  GfxTransforma antes = gfx_item_ini(r, foco_vivo_escala(&dono, id, focused, NV_FOCUS_SCALE));
  if (f > 0.0f) {
    gfx_sombra_sob((GfxRect){r.x - 10.0f, r.y - 2.0f, r.w + 20.0f, r.h + 20.0f},
                   1.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.35f * f * alpha,
                   r, hubRaio(r.h, NV_R_PILL) * r.h, f * alpha);
    hubCor(r, NV_R_PILL, NV_C_GLASS_FG, f * alpha);
  }
  hubRotuloVivo(r, nome, r.w > 24.0f ? r.w - 24.0f : r.w, destrutivo ? NV_C_STATUS_RED : NV_C_TEXT_PRIMARY,
                destrutivo ? 1.0f : 0.88f, NV_C_GLASS_BG, f, alpha);
  gfx_transforma_por(antes);
}

/* Botao do pareamento: em repouso e o sem placa, em foco a pilula de acento. O acento
 * acende e apaga no proprio botao, e a medida anda com ele (4 px entre um e outro). */
static float hub4PairBotao(int id, const char *nome, const char *ic, float x, float y, float h,
                           int focado, float alpha) {
  static char dono;
  const float f = foco_vivo(&dono, id, focado);
  TxtEstilo est = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  float tw = largura(est, nome), w = tw + anim_mistura(72.0f, 76.0f, f);
  GfxRect r = {x, y, w, h};
  GfxTransforma antes = hubItemIni(r, &dono, id, focado, NV_FOCUS_SCALE);
  if (f > 0.002f) {
    float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
    gfx_cor(r, hubRaio(h, NV_R_PILL), ar, ag, ab, alpha * f);
  }
  float ix = x + anim_mistura(20.0f, 22.0f, f);
  gfx_icone((GfxRect){ix, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, ic, GFX_TOK_RGB(NV_C_GLASS_FG),
            alpha * anim_mistura(0.82f, 1.0f, f));
  hubTxtBruta(est, nome, ix + anim_mistura(30.0f, 32.0f, f), y + (h - 26.0f) * 0.5f, tw + 8.0f,
              NV_C_TEXT_PRIMARY, alpha * anim_mistura(0.86f, 1.0f, f), 0);
  gfx_transforma_por(antes);
  return w;
}

static float hub4PerguntaCalcularAltura(const Hub4PerguntaCfg *cfg) {
  float pad = (float)NV_SP_FLOW00_PANEL; /* 44 px */
  float h = pad + 44.0f; /* topo + título */
  if (cfg->sub[0]) h += 58.0f;
  h += 14.0f;
  if (cfg->corpo == HUB4_PERG_TABELA) {
    if (cfg->nKpis > 0) h += 84.0f + 16.0f;
    if (cfg->nLinhas > 0) h += (float)cfg->nLinhas * 64.0f + 8.0f;
    if (cfg->rodape[0]) h += 28.0f;
  } else if (cfg->corpo == HUB4_PERG_CONFLITO) {
    h += 126.0f;
    if (cfg->conflitoContagem[0]) h += 30.0f;
  } else if (cfg->corpo == HUB4_PERG_AVISO) {
    h += 88.0f;
  }
  h += 16.0f + HUB_W1WJJ_ACT_SLOT_H + pad;
  if (h < 300.0f) h = 300.0f;
  if (h > 820.0f) h = 820.0f;
  return h;
}

HUB4_API void hub4PerguntaDesenhar(Uint32 agora) {
  (void)agora;
  if (!hubPerguntaVisivel(&gHub4Perg.anim)) return;
  const Hub4PerguntaCfg *cfg = &gHub4Perg.cfg;
  float alfa = hubMovClamp(gHub4Perg.anim.alfa, 0.0f, 1.0f);
  if (alfa <= 0.002f) return;

  int vid = hubVidro();
  /* MV-05: véu 0 -> 0.45 (Vidro) / 0 -> 0.42 (Sólido) usando tokens NV_C_VEU_*. */
  GLuint blurFonte = vid ? gfx_modal_blur_obter() : 0;
  hubCor((GfxRect){0.0f, 0.0f, 1920.0f, 1080.0f}, 0.0f,
         vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, alfa);
  if (vid) gfx_vidro_cobrir();

  float sheetW = 840.0f;
  float sheetH = hub4PerguntaCalcularAltura(cfg);
  float dy = gHub4Perg.anim.dy;
  GfxRect sheet = {
    (1920.0f - sheetW) * 0.5f,
    (1080.0f - sheetH) * 0.5f + dy,
    sheetW,
    sheetH
  };

  if (vid) {
    int camAnt = gfx_vidro_camada;
    GLuint ant = blurFonte ? gfx_vidro_fonte_fixa(blurFonte) : 0;
    gfx_vidro_camada = 1;
    plrui_material(sheet, NV_R_ISLAND_MODAL, 1, alfa);
    if (blurFonte) gfx_vidro_fonte_fixa(ant);
    gfx_vidro_camada = camAnt;
    hubCor(sheet, NV_R_ISLAND_MODAL, NV_C_GLASS_MODAL, alfa);
    hubAnel(sheet, NV_R_ISLAND_MODAL, 1.0f, NV_C_STROKE_SOFT, 0.85f * alfa);
  } else {
    plrui_material(sheet, NV_R_ISLAND_MODAL, 1, alfa);
    hubCor(sheet, NV_R_ISLAND_MODAL, NV_C_ISLAND_SOLID_FILL_MODAL, alfa);
    hubAnel(sheet, NV_R_ISLAND_MODAL, 1.0f, NV_C_ISLAND_SOLID_STROKE, alfa);
  }

  float pad = (float)NV_SP_FLOW00_PANEL; /* 44 px */
  float innerX = sheet.x + pad;
  float innerW = sheet.w - 2.0f * pad;
  float y = sheet.y + pad;

  /* Cabeçalho: título com largura cheia (sem duplicar relógio/avatar do topo — G24). */
  hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), cfg->titulo,
              innerX, y, innerW, NV_C_TEXT_PRIMARY, alfa, 0);
  y += 46.0f;

  if (cfg->sub[0]) {
    float used = hub4BlocoTexto(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                                cfg->sub, innerX, y, innerW, 27.0f, 3,
                                NV_C_GLASS_FG_2, alfa);
    y += fmaxf(used, 30.0f) + 14.0f;
  } else {
    y += 10.0f;
  }

  /* Corpo por modo */
  if (cfg->corpo == HUB4_PERG_TABELA) {
    if (cfg->nKpis > 0) {
      float gap = 12.0f;
      float kw = (innerW - gap * (float)(cfg->nKpis - 1)) / (float)cfg->nKpis;
      float kh = 76.0f;
      for (int i = 0; i < cfg->nKpis; i++) {
        GfxRect kr = {innerX + (float)i * (kw + gap), y, kw, kh};
        hubCardSurface(kr, NV_R_CARD, alfa);
        char num[24];
        snprintf(num, sizeof num, "%d", cfg->kpis[i].valor);
        unsigned nTok = cfg->kpis[i].valorTok ? cfg->kpis[i].valorTok : NV_C_TEXT_PRIMARY;
        hubTxtBruta(hubPapel(NV_TXT_NUM_SIZE, NV_TXT_NUM_WEIGHT), num,
                    kr.x + 14.0f, kr.y + 10.0f, kw - 24.0f, nTok, alfa, 0);
        hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                    cfg->kpis[i].rotulo,
                    kr.x + 14.0f, kr.y + 44.0f, kw - 20.0f, NV_C_GLASS_MUT, alfa, 0);
      }
      y += kh + 16.0f;
    }

    for (int i = 0; i < cfg->nLinhas; i++) {
      const Hub4PerguntaLinha *ln = &cfg->linhas[i];
      float rowH = 62.0f;
      float badgeW = 0.0f;
      if (ln->selo[0]) {
        unsigned bgTok = ln->seloBgTok ? ln->seloBgTok : hubChipTok();
        unsigned fgTok = ln->seloTxtTok ? ln->seloTxtTok : NV_C_TEXT_PRIMARY;
        badgeW = hubSelo(innerX + innerW, y + 14.0f, ln->selo,
                         0, 0, fgTok, bgTok, alfa, 1, 1) + 16.0f;
      }
      float textW = innerW - badgeW;
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT),
                  ln->path, innerX, y + 4.0f, textW, NV_C_TEXT_PRIMARY, alfa, 0);
      const char *bef = ln->secreto ? HUB_NNTP_MASK : (ln->antes[0] ? ln->antes : "—");
      const char *aft = ln->secreto ? HUB_NNTP_MASK : (ln->depois[0] ? ln->depois : "—");
      TxtEstilo ve = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
      float bx = innerX;
      float bw = hubTxtBruta(ve, bef, bx, y + 29.0f, textW * 0.44f, NV_C_GLASS_MUT, alfa, 0);
      bx += bw + 10.0f;
      float aw = hubTxtBruta(ve, "→", bx, y + 29.0f, 24.0f, NV_C_TEXT_DIM, alfa, 0);
      bx += aw + 10.0f;
      float remW = (innerX + textW) - bx;
      if (remW > 20.0f) {
        hubTxtBruta(ve, aft, bx, y + 29.0f, remW, NV_C_TEXT_PRIMARY, alfa, 0);
      }
      if (i + 1 < cfg->nLinhas) {
        hubCor((GfxRect){innerX, y + rowH - 1.0f, innerW, 1.0f}, 0.0f,
               NV_C_GLASS_DIVIDER, alfa);
      }
      y += rowH;
    }

    if (cfg->rodape[0]) {
      y += 6.0f;
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                  cfg->rodape, innerX, y, innerW, NV_C_GLASS_MUT, alfa, 0);
    }
  } else if (cfg->corpo == HUB4_PERG_CONFLITO) {
    float gap = 16.0f;
    float cw = (innerW - gap) * 0.5f;
    float ch = 114.0f;
    GfxRect rL = {innerX, y, cw, ch};
    GfxRect rR = {innerX + cw + gap, y, cw, ch};
    hubCardSurface(rL, NV_R_CARD, alfa);
    hubCardSurface(rR, NV_R_CARD, alfa);

    hubTxtBruta(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), cfg->esqKicker,
                rL.x + 20.0f, rL.y + 16.0f, cw - 40.0f, NV_C_TEXT_DIM, alfa, 0);
    hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), cfg->esqValor,
                rL.x + 20.0f, rL.y + 40.0f, cw - 40.0f, NV_C_TEXT_PRIMARY, alfa, 0);
    if (cfg->esqSub[0]) {
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), cfg->esqSub,
                  rL.x + 20.0f, rL.y + 80.0f, cw - 40.0f, NV_C_GLASS_MUT, alfa, 0);
    }

    hubTxtBruta(hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT), cfg->dirKicker,
                rR.x + 20.0f, rR.y + 16.0f, cw - 40.0f, NV_C_TEXT_DIM, alfa, 0);
    hubTxtBruta(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), cfg->dirValor,
                rR.x + 20.0f, rR.y + 40.0f, cw - 40.0f, NV_C_TEXT_PRIMARY, alfa, 0);
    if (cfg->dirSub[0]) {
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), cfg->dirSub,
                  rR.x + 20.0f, rR.y + 80.0f, cw - 40.0f, NV_C_GLASS_MUT, alfa, 0);
    }

    y += ch + 12.0f;
    if (cfg->conflitoContagem[0]) {
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                  cfg->conflitoContagem, innerX, y, innerW, NV_C_GLASS_MUT, alfa, 0);
    }
  } else if (cfg->corpo == HUB4_PERG_AVISO) {
    GfxRect ab = {innerX, y, innerW, 78.0f};
    hubCardSurface(ab, NV_R_CARD, alfa);
    const char *ic = cfg->avisoIcone[0] ? cfg->avisoIcone : "aj_circle-alert";
    unsigned icTok = cfg->avisoIconeTok ? cfg->avisoIconeTok : NV_C_STATUS_RED;
    gfx_icone((GfxRect){ab.x + 20.0f, ab.y + 27.0f, 24.0f, 24.0f}, ic,
              hubR(icTok), hubG(icTok), hubB(icTok), alfa);
    if (cfg->avisoCaminho[0]) {
      hubTxtBruta(hubPapel(NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT),
                  cfg->avisoCaminho, ab.x + 58.0f, ab.y + 14.0f, ab.w - 76.0f,
                  NV_C_GLASS_MUT, alfa, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT),
                  cfg->avisoTexto, ab.x + 58.0f, ab.y + 40.0f, ab.w - 76.0f,
                  NV_C_TEXT_PRIMARY, alfa, 0);
    } else {
      hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT),
                  cfg->avisoTexto, ab.x + 58.0f, ab.y + 26.0f, ab.w - 76.0f,
                  NV_C_TEXT_PRIMARY, alfa, 0);
    }
  }

  /* Slot de ações W1WJJ: 72 px = 12 px topo + 60 px botões U2RMx.
   * MV-05: anel/superfície de foco só aparece quando hubPerguntaFocoAtivo() (alfa > 0.5). */
  int focoVisivel = hubPerguntaFocoAtivo(&gHub4Perg.anim);
  float slotY = sheet.y + sheet.h - pad - HUB_W1WJJ_ACT_SLOT_H;
  float btnY = slotY + HUB_W1WJJ_ACT_TOP_GAP;
  float bWidths[HUB4_PERG_MAX_BOTOES];
  float totalBtnW = 0.0f;
  float btnGap = 14.0f;
  TxtEstilo bEst = hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT);
  for (int i = 0; i < cfg->nBotoes; i++) {
    float tw = largura(bEst, cfg->botoes[i].rotulo);
    bWidths[i] = fmaxf(128.0f, tw + 56.0f);
    totalBtnW += bWidths[i];
  }
  totalBtnW += btnGap * (float)(cfg->nBotoes - 1);
  if (totalBtnW > innerW && totalBtnW > 1.0f) {
    float scale = (innerW - btnGap * (float)(cfg->nBotoes - 1)) /
                  (totalBtnW - btnGap * (float)(cfg->nBotoes - 1));
    for (int i = 0; i < cfg->nBotoes; i++) bWidths[i] *= scale;
  }

  float bx = innerX;
  for (int i = 0; i < cfg->nBotoes; i++) {
    GfxRect rb = {bx, btnY, bWidths[i], HUB_W1WJJ_BTN_H};
    int foc = focoVisivel && (gHub4Perg.foco == i);
    hub4BotaoModalDesenhar(i, rb, cfg->botoes[i].rotulo, foc,
                           cfg->botoes[i].destrutivo, alfa);
    if (gHub4Perg.anim.aberta) {
      ponteiro_alvo(rb.x, rb.y, rb.w, rb.h, hub4PerguntaPonteiro, hub4PerguntaClick, i, 0);
    }
    bx += bWidths[i] + btnGap;
  }

  /* Dicas de tecla do modal (G2 + Gate R2 N1: 1 botão -> OK Fechar · Voltar Fechar). */
  float hintY = sheet.y + sheet.h + 28.0f;
  if (hintY > 1044.0f) hintY = 1044.0f;
  if (cfg->nBotoes <= 1) {
    const char *lbl = cfg->botoes[0].rotulo[0] ? cfg->botoes[0].rotulo : i18n("Fechar");
    const char *k[] = {"OK", "Voltar"};
    const char *l[] = {lbl, lbl};
    float dw = plrui_dicas(k, l, 2, -1.0f, 0.0f, 0, 1.0f);
    plrui_dicas(k, l, 2, dw > 0.0f ? (960.0f - dw * 0.5f) : (sheet.x + 240.0f),
                hintY, 0, alfa);
  } else {
    int fi = (gHub4Perg.foco >= 0 && gHub4Perg.foco < cfg->nBotoes) ? gHub4Perg.foco : 0;
    const char *lbl = cfg->botoes[fi].rotulo[0] ? cfg->botoes[fi].rotulo : i18n("Confirmar");
    const char *k[] = {"OK", "◀ ▶", "Voltar"};
    const char *l[] = {lbl, "Botões", "Cancelar"};
    float dw = plrui_dicas(k, l, 3, -1.0f, 0.0f, 0, 1.0f);
    plrui_dicas(k, l, 3, dw > 0.0f ? (960.0f - dw * 0.5f) : (sheet.x + 190.0f),
                hintY, 0, alfa);
  }
}

/* ============================================================================
 * 1B. TOAST MV-08 (base y=1032, 4s / 8s com ação, crossfade em substituição)
 * ============================================================================ */

static HubToastAnim gHub4Toast;
#ifdef NV_SHOT_HOOKS
static int gHub4ToastShotOverride;
static float gHub4ToastShotProg;
#endif

HUB4_API void hub4ToastReset(void) {
  hubToastAnimReset(&gHub4Toast);
#ifdef NV_SHOT_HOOKS
  gHub4ToastShotOverride = 0;
  gHub4ToastShotProg = 0.0f;
#endif
}

HUB4_API void hub4ToastMostrar(const char *msg, int comAcao, Uint32 agora) {
  if (!msg || !msg[0]) return;
  Uint32 t = agora ? agora : SDL_GetTicks();
  hubToastAnimMostrar(&gHub4Toast, msg, comAcao ? 1 : 0, (uint32_t)t, hubReduzido());
  snprintf(toastTexto, sizeof toastTexto, "%s", msg);
  snprintf(toastUltimoMsg, sizeof toastUltimoMsg, "%s", msg);
  toastIniMs = t ? t : 1u;
  toastDurMs = comAcao ? HUB_TOAST_TTL_ACT_MS : HUB_TOAST_TTL_MS;
}

static void hub4ToastDesenharTexto(const char *msg, float y, float w, float alfa) {
  if (!msg || !msg[0] || alfa <= 0.002f) return;
  TxtEstilo est = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  int isWarn = strstr(msg, ".wgt") != NULL || strstr(msg, "autor") != NULL ||
               strstr(msg, "Conflito") != NULL;
  const char *ic = isWarn ? "aj_lock" : "aj_circle-check";
  unsigned icTok = isWarn ? NV_C_AMBER : NV_C_STATUS_GREEN;
  gfx_icone((GfxRect){HUB_TOAST_X + 18.0f, y + 13.0f, 22.0f, 22.0f}, ic,
            hubR(icTok), hubG(icTok), hubB(icTok), alfa);
  hubTxtBruta(est, msg, HUB_TOAST_X + 50.0f, y + 11.0f, w - 70.0f,
              NV_C_TEXT_PRIMARY, alfa, 0);
}

HUB4_API void hub4ToastDesenhar(Uint32 agora) {
  if (!gHub4Toast.ativo || !gHub4Toast.texto[0]) return;
  Uint32 t = agora ? agora : SDL_GetTicks();
  int red = hubReduzido();
  HubToastVisual vis;
#ifdef NV_SHOT_HOOKS
  if (gHub4ToastShotOverride) {
    memset(&vis, 0, sizeof vis);
    float p = hubMovClamp(gHub4ToastShotProg, 0.0f, 1.0f);
    float e = red ? p : hubMovExpoOut(p);
    vis.visivel = 1;
    vis.alfa = e;
    vis.dy = red ? 0.0f : HUB_MOV_TOAST_DY_PX * (1.0f - e);
    vis.baseY = HUB_MOV_TOAST_BASE_Y + vis.dy;
  } else
#endif
  {
    vis = hubToastAnimAvaliar(&gHub4Toast, (uint32_t)t, red);
  }
  if (!vis.visivel || vis.alfa <= 0.002f) {
    if (!vis.visivel) toastTexto[0] = 0;
    return;
  }

  TxtEstilo est = hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT);
  float tw = largura(est, gHub4Toast.texto);
  if (vis.substituindo && gHub4Toast.anteriorTexto[0]) {
    float twAnt = largura(est, gHub4Toast.anteriorTexto);
    if (twAnt > tw) tw = twAnt;
  }
  float w = hubMovClamp(tw + 84.0f, 240.0f, 760.0f);
  float y = vis.baseY - HUB_TOAST_H;
  GfxRect pill = {HUB_TOAST_X, y, w, HUB_TOAST_H};
  float pillA = vis.substituindo ? fmaxf(vis.alfa, vis.anteriorAlfa) : vis.alfa;
  hubCor(pill, NV_R_PILL, hubVidro() ? NV_C_GLASS_SOLID : NV_C_SOLID_CHIP, pillA);
  hubAnel(pill, NV_R_PILL, 1.0f, NV_C_STROKE_SOFT, 0.85f * pillA);
  if (vis.substituindo && gHub4Toast.anteriorTexto[0] && vis.anteriorAlfa > 0.002f) {
    hub4ToastDesenharTexto(gHub4Toast.anteriorTexto, y, w, vis.anteriorAlfa);
  }
  hub4ToastDesenharTexto(gHub4Toast.texto, y, w, vis.alfa);
}

/* ============================================================================
 * 2. TEMPLATES DA COMUNIDADE, PRÉVIA/DIFF/CONFLITO/BLOQUEIO (HT-07, HT-01..03)
 * ============================================================================ */

typedef struct {
  int ativo;
  AioCommunityItem item;
  HubTemplatePrevia previa;
  char *atualCopia;
  size_t atualCopiaLen;
  char *anteriorCopia;
  size_t anteriorCopiaLen;
  char *candidato;
  size_t candidatoCap;
  size_t candidatoLen;
  int conflitoCursor;
  char rascunhoHora[16];
  char ultimoAplicadoId[64];
  char *ultimoAplicadoJson;
  size_t ultimoAplicadoLen;
} Hub4TmplEstado;

static Hub4TmplEstado gHub4Tmpl;

enum {
  HUB4_TMPL_ACT_CANCELAR = 0,
  HUB4_TMPL_ACT_APLICAR = 1,
  HUB4_TMPL_ACT_VER_CONFLITO = 2,
  HUB4_TMPL_ACT_MANTER_MEU = 3,
  HUB4_TMPL_ACT_USAR_TEMPLATE = 4,
  HUB4_TMPL_ACT_VOLTAR_PREVIA = 5
};

static void hub4TmplLiberarBuffersSessao(void) {
  if (gHub4Tmpl.atualCopia) {
    wipeBuf(gHub4Tmpl.atualCopia, gHub4Tmpl.atualCopiaLen);
    free(gHub4Tmpl.atualCopia);
    gHub4Tmpl.atualCopia = NULL;
    gHub4Tmpl.atualCopiaLen = 0u;
  }
  if (gHub4Tmpl.anteriorCopia) {
    wipeBuf(gHub4Tmpl.anteriorCopia, gHub4Tmpl.anteriorCopiaLen);
    free(gHub4Tmpl.anteriorCopia);
    gHub4Tmpl.anteriorCopia = NULL;
    gHub4Tmpl.anteriorCopiaLen = 0u;
  }
  if (gHub4Tmpl.candidato) {
    wipeBuf(gHub4Tmpl.candidato, gHub4Tmpl.candidatoCap);
    free(gHub4Tmpl.candidato);
    gHub4Tmpl.candidato = NULL;
    gHub4Tmpl.candidatoCap = 0u;
    gHub4Tmpl.candidatoLen = 0u;
  }
  gHub4Tmpl.ativo = 0;
  gHub4Tmpl.conflitoCursor = 0;
}

HUB4_API void hub4TmplReset(void) {
  hub4TmplLiberarBuffersSessao();
  if (gHub4Tmpl.ultimoAplicadoJson) {
    wipeBuf(gHub4Tmpl.ultimoAplicadoJson, gHub4Tmpl.ultimoAplicadoLen);
    free(gHub4Tmpl.ultimoAplicadoJson);
    gHub4Tmpl.ultimoAplicadoJson = NULL;
    gHub4Tmpl.ultimoAplicadoLen = 0u;
  }
  memset(&gHub4Tmpl, 0, sizeof gHub4Tmpl);
}

static void hub4TmplExtrairBlocosResumo(const char *configJson, char *out, size_t cap) {
  if (!out || cap == 0u) return;
  out[0] = '\0';
  if (!configJson || !configJson[0]) return;
  AioJsonArena a;
  if (!aiojson_arena_init(&a, 65536u)) return;
  AioJsonDoc d;
  if (aiojson_parse(&a, configJson, strlen(configJson), &d) == AIOJSON_OK &&
      d.root && d.root->type == AIOJSON_OBJECT) {
    size_t pos = 0u;
    int shown = 0;
    for (const AioJsonMember *m = d.root->u.obj.first; m && shown < 4; m = m->next) {
      if (!m->key || !m->key[0] || aiojson_path_is_secret(m->key)) continue;
      char lbl[96];
      hub4RotuloCampo(m->key, lbl, sizeof lbl);
      const char *disp = lbl[0] ? lbl : m->key;
      int w = snprintf(out + pos, cap - pos, "%s%s", shown > 0 ? " · " : "", disp);
      if (w <= 0 || (size_t)w >= cap - pos) break;
      pos += (size_t)w;
      shown++;
    }
  }
  aiojson_arena_free(&a);
}

static int hub4TmplEncontrarConflito(const HubTemplatePrevia *p, int ordAlvo, int *outTotal) {
  int tot = 0;
  int found = -1;
  if (p) {
    for (int i = 0; i < p->nItens; i++) {
      if (p->itens[i].tipo != HUB_TMPL_ITEM_CONFLITO) continue;
      if (tot == ordAlvo) found = i;
      tot++;
    }
  }
  if (outTotal) *outTotal = tot;
  return found;
}

static void hub4TmplAbrirModalPrevia(void);
static void hub4TmplAbrirModalConflito(int ordConflito);
static void hub4TmplAbrirModalBloqueado(const char *caminho, int protegido);

static int hub4TmplAplicarCandidatoAoRascunho(void) {
  if (hubReadOnlyWgt()) {
    hub4ToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."),
                     0, SDL_GetTicks());
    return 0;
  }
  if (!gHub4Tmpl.ativo || !gHub4Tmpl.atualCopia || !gHub4Tmpl.candidato ||
      !gHub4Tmpl.item.configJson[0]) {
    return 0;
  }

  /* Reconstrói candidato sobre cópia limpa com todas as resoluções de conflito. */
  size_t candLen = 0u;
  AioJsonErr err = hubTemplateReconstruirCandidato(
    &gHub4Tmpl.previa,
    gHub4Tmpl.atualCopia, gHub4Tmpl.atualCopiaLen,
    gHub4Tmpl.anteriorCopia, gHub4Tmpl.anteriorCopiaLen,
    gHub4Tmpl.item.configJson, strlen(gHub4Tmpl.item.configJson),
    gHub4Tmpl.candidato, gHub4Tmpl.candidatoCap, &candLen);
  if (err != AIOJSON_OK || candLen == 0u) {
    hub4TmplAbrirModalBloqueado(gHub4Tmpl.item.id[0] ? gHub4Tmpl.item.id : gHub4Tmpl.item.name,
                                err == AIOJSON_ERR_PATCH ? 1 : 0);
    return 0;
  }
  gHub4Tmpl.candidatoLen = candLen;

  if (!editEnsureDraft()) return 0;

  /* Registra caminhos alterados em editState.touchedPaths (sem enviar PUT!). */
  for (int i = 0; i < gHub4Tmpl.previa.nItens; i++) {
    const HubTemplateItem *it = &gHub4Tmpl.previa.itens[i];
    int aplicado = (it->tipo == HUB_TMPL_ITEM_ENTRA || it->tipo == HUB_TMPL_ITEM_MUDA ||
                    (it->tipo == HUB_TMPL_ITEM_CONFLITO &&
                     it->resolucao == HUB_TMPL_RES_USAR_TEMPLATE));
    if (!aplicado || !it->path[0]) continue;
    if (!editRecordPath(it->path)) {
      const char *dot = strchr(it->path, '.');
      if (dot && (size_t)(dot - it->path) < 128u) {
        char raiz[128];
        size_t rl = (size_t)(dot - it->path);
        memcpy(raiz, it->path, rl);
        raiz[rl] = '\0';
        (void)editRecordPath(raiz);
      }
    }
  }

  if (!editCommitDraft(gHub4Tmpl.candidato, gHub4Tmpl.candidatoLen)) return 0;

  if (gHub4Tmpl.item.id[0] || gHub4Tmpl.item.name[0]) {
    Jsw w;
    jsw_iniciar(&w);
    jsw_obj_ini(&w);
    jsw_cs(&w, "id", gHub4Tmpl.item.id);
    jsw_cs(&w, "name", gHub4Tmpl.item.name);
    if (gHub4Tmpl.item.version[0]) jsw_cs(&w, "version", gHub4Tmpl.item.version);
    jsw_obj_fim(&w);
    const char *meta = jsw_texto_final(&w);
    if (meta) (void)editArrInsertRaw("appliedTemplates", editArrCount("appliedTemplates"), meta);
    jsw_livre(&w);
  }

  /* Guarda snapshot do template aplicado para futuras comparações 3-way. */
  size_t tlen = strlen(gHub4Tmpl.item.configJson);
  char *tcopy = (char *)malloc(tlen + 1u);
  if (tcopy) {
    memcpy(tcopy, gHub4Tmpl.item.configJson, tlen + 1u);
    if (gHub4Tmpl.ultimoAplicadoJson) {
      wipeBuf(gHub4Tmpl.ultimoAplicadoJson, gHub4Tmpl.ultimoAplicadoLen);
      free(gHub4Tmpl.ultimoAplicadoJson);
    }
    gHub4Tmpl.ultimoAplicadoJson = tcopy;
    gHub4Tmpl.ultimoAplicadoLen = tlen;
    snprintf(gHub4Tmpl.ultimoAplicadoId, sizeof gHub4Tmpl.ultimoAplicadoId,
             "%s", gHub4Tmpl.item.id);
  }

  hub4FormatHoraAtual(gHub4Tmpl.rascunhoHora, sizeof gHub4Tmpl.rascunhoHora, 0);
  hub4TmplLiberarBuffersSessao();
  snprintf(mensagem, sizeof mensagem, "%s", i18n("Adicionado ao rascunho"));
  hub4ToastMostrar(i18n("Adicionado ao rascunho"), 0, SDL_GetTicks());
  return 1;
}

static void hub4TmplModalCb(int acaoId, void *ctx) {
  (void)ctx;
  if (acaoId == HUB4_TMPL_ACT_APLICAR) {
    (void)hub4TmplAplicarCandidatoAoRascunho();
  } else if (acaoId == HUB4_TMPL_ACT_VER_CONFLITO) {
    hub4TmplAbrirModalConflito(0);
  } else if (acaoId == HUB4_TMPL_ACT_MANTER_MEU || acaoId == HUB4_TMPL_ACT_USAR_TEMPLATE) {
    int tot = 0;
    int idx = hub4TmplEncontrarConflito(&gHub4Tmpl.previa, gHub4Tmpl.conflitoCursor, &tot);
    if (idx >= 0) {
      HubTemplateResolucao res = (acaoId == HUB4_TMPL_ACT_USAR_TEMPLATE)
                                 ? HUB_TMPL_RES_USAR_TEMPLATE
                                 : HUB_TMPL_RES_MANTER_MEU;
      (void)hubTemplateDefinirResolucao(&gHub4Tmpl.previa,
                                        gHub4Tmpl.previa.itens[idx].path, res);
      size_t candLen = 0u;
      AioJsonErr err = hubTemplateReconstruirCandidato(
        &gHub4Tmpl.previa,
        gHub4Tmpl.atualCopia, gHub4Tmpl.atualCopiaLen,
        gHub4Tmpl.anteriorCopia, gHub4Tmpl.anteriorCopiaLen,
        gHub4Tmpl.item.configJson, strlen(gHub4Tmpl.item.configJson),
        gHub4Tmpl.candidato, gHub4Tmpl.candidatoCap, &candLen);
      if (err != AIOJSON_OK) {
        hub4TmplAbrirModalBloqueado(gHub4Tmpl.previa.itens[idx].path, 1);
        return;
      }
      gHub4Tmpl.candidatoLen = candLen;
    }
    if (gHub4Tmpl.conflitoCursor + 1 < tot) {
      hub4TmplAbrirModalConflito(gHub4Tmpl.conflitoCursor + 1);
    } else {
      hub4TmplAbrirModalPrevia();
    }
  } else if (acaoId == HUB4_TMPL_ACT_VOLTAR_PREVIA) {
    hub4TmplAbrirModalPrevia();
  } else {
    hub4TmplLiberarBuffersSessao();
  }
}

static void hub4TmplAbrirModalBloqueado(const char *caminho, int protegido) {
  Hub4PerguntaCfg cfg;
  memset(&cfg, 0, sizeof cfg);
  cfg.corpo = HUB4_PERG_AVISO;
  snprintf(cfg.titulo, sizeof cfg.titulo, "%s", i18n("Este template não pode entrar"));
  snprintf(cfg.sub, sizeof cfg.sub, "%s",
           protegido
             ? i18n("Nada foi alterado.")
             : i18n("Ele usa uma regex que a sua instância não permite. Nada foi alterado."));
  snprintf(cfg.avisoIcone, sizeof cfg.avisoIcone, "aj_circle-alert");
  cfg.avisoIconeTok = NV_C_STATUS_RED;
  snprintf(cfg.avisoCaminho, sizeof cfg.avisoCaminho, "%s",
           (caminho && caminho[0]) ? caminho : "template");
  snprintf(cfg.avisoTexto, sizeof cfg.avisoTexto, "%s",
           protegido
             ? i18n("Bloqueado pela instância · PROTEGIDO")
             : i18n("Bloqueado pela instância · MERGE_INVALIDO"));
  cfg.nBotoes = 1;
  snprintf(cfg.botoes[0].rotulo, sizeof cfg.botoes[0].rotulo, "%s", i18n("Fechar"));
  cfg.botoes[0].acaoId = HUB4_TMPL_ACT_CANCELAR;
  cfg.focoInicial = 0;
  cfg.acaoCancelar = HUB4_TMPL_ACT_CANCELAR;
  cfg.aoConfirmar = hub4TmplModalCb;
  hub4PerguntaAbrir(&cfg);
}

static void hub4TmplAbrirModalConflito(int ordConflito) {
  int tot = 0;
  int idx = hub4TmplEncontrarConflito(&gHub4Tmpl.previa, ordConflito, &tot);
  if (idx < 0 || tot <= 0) {
    hub4TmplAbrirModalPrevia();
    return;
  }
  gHub4Tmpl.conflitoCursor = ordConflito;
  const HubTemplateItem *it = &gHub4Tmpl.previa.itens[idx];
  Hub4PerguntaCfg cfg;
  memset(&cfg, 0, sizeof cfg);
  cfg.corpo = HUB4_PERG_CONFLITO;
  char fieldLbl[128];
  hub4RotuloCampo(it->path, fieldLbl, sizeof fieldLbl);
  snprintf(cfg.titulo, sizeof cfg.titulo, i18n("Conflito em %s"),
           fieldLbl[0] ? fieldLbl : it->path);
  snprintf(cfg.sub, sizeof cfg.sub, "%s",
           i18n("Você mudou este campo e o template também. Escolha qual fica."));
  snprintf(cfg.esqKicker, sizeof cfg.esqKicker, "%s", i18n("SEU RASCUNHO"));
  if (it->secreto) {
    snprintf(cfg.esqValor, sizeof cfg.esqValor, "%s", i18n("Credencial oculta"));
  } else {
    hub4FormatarValorDiff(it->path, it->antes, cfg.esqValor, sizeof cfg.esqValor);
  }
  if (gHub4Tmpl.rascunhoHora[0]) {
    snprintf(cfg.esqSub, sizeof cfg.esqSub, i18n("Editado por você às %s"),
             gHub4Tmpl.rascunhoHora);
  } else {
    snprintf(cfg.esqSub, sizeof cfg.esqSub, "%s", i18n("Rascunho"));
  }
  snprintf(cfg.dirKicker, sizeof cfg.dirKicker, "%s", i18n("DO TEMPLATE"));
  if (it->secreto) {
    snprintf(cfg.dirValor, sizeof cfg.dirValor, "%s", i18n("Credencial oculta"));
  } else {
    hub4FormatarValorDiff(it->path, it->depois, cfg.dirValor, sizeof cfg.dirValor);
  }
  snprintf(cfg.dirSub, sizeof cfg.dirSub, "%s",
           gHub4Tmpl.item.version[0] ? gHub4Tmpl.item.version : "v1");
  snprintf(cfg.conflitoContagem, sizeof cfg.conflitoContagem,
           tot == 1 ? i18n("%d de %d conflito") : i18n("%d de %d conflitos"),
           ordConflito + 1, tot);

  cfg.nBotoes = 3;
  snprintf(cfg.botoes[0].rotulo, sizeof cfg.botoes[0].rotulo, "%s", i18n("Manter o meu"));
  cfg.botoes[0].acaoId = HUB4_TMPL_ACT_MANTER_MEU;
  snprintf(cfg.botoes[1].rotulo, sizeof cfg.botoes[1].rotulo, "%s", i18n("Usar do template"));
  cfg.botoes[1].acaoId = HUB4_TMPL_ACT_USAR_TEMPLATE;
  snprintf(cfg.botoes[2].rotulo, sizeof cfg.botoes[2].rotulo, "%s", i18n("Cancelar"));
  cfg.botoes[2].acaoId = HUB4_TMPL_ACT_VOLTAR_PREVIA;
  cfg.focoInicial = (it->resolucao == HUB_TMPL_RES_USAR_TEMPLATE) ? 1 : 0;
  cfg.acaoCancelar = HUB4_TMPL_ACT_VOLTAR_PREVIA;
  cfg.aoConfirmar = hub4TmplModalCb;
  hub4PerguntaAbrir(&cfg);
}

static void hub4TmplAbrirModalPrevia(void) {
  const HubTemplatePrevia *p = &gHub4Tmpl.previa;
  size_t usarTmpl = 0u;
  size_t totConfl = hubTemplateContarConflitos(p, &usarTmpl);
  size_t confRest = totConfl >= usarTmpl ? (totConfl - usarTmpl) : 0u;

  Hub4PerguntaCfg cfg;
  memset(&cfg, 0, sizeof cfg);
  cfg.corpo = HUB4_PERG_TABELA;
  snprintf(cfg.titulo, sizeof cfg.titulo, i18n("Aplicar «%s»?"),
           gHub4Tmpl.item.name[0] ? gHub4Tmpl.item.name : i18n("Templates"));
  snprintf(cfg.sub, sizeof cfg.sub, "%s",
           i18n("Entra no rascunho. Nada muda na instância até você revisar e aplicar."));

  cfg.nKpis = 5;
  cfg.kpis[0].valor = (int)p->report.adicionados;
  snprintf(cfg.kpis[0].rotulo, sizeof cfg.kpis[0].rotulo, "%s", i18n("Entram"));
  cfg.kpis[1].valor = (int)(p->report.atualizados + usarTmpl);
  snprintf(cfg.kpis[1].rotulo, sizeof cfg.kpis[1].rotulo, "%s", i18n("Mudam"));
  cfg.kpis[2].valor = (int)p->report.preservados;
  snprintf(cfg.kpis[2].rotulo, sizeof cfg.kpis[2].rotulo, "%s", i18n("Ficam iguais"));
  cfg.kpis[3].valor = (int)confRest;
  snprintf(cfg.kpis[3].rotulo, sizeof cfg.kpis[3].rotulo, "%s", i18n("Conflito"));
  cfg.kpis[3].valorTok = confRest > 0u ? NV_C_STATUS_YELLOW : NV_C_TEXT_PRIMARY;
  cfg.kpis[4].valor = (int)p->report.bloqueados;
  snprintf(cfg.kpis[4].rotulo, sizeof cfg.kpis[4].rotulo, "%s", i18n("Bloqueados"));

  int visTotal = 0;
  for (int i = 0; i < p->nItens; i++) {
    const HubTemplateItem *it = &p->itens[i];
    if (it->tipo == HUB_TMPL_ITEM_BLOQUEADO) continue;
    visTotal++;
    if (cfg.nLinhas >= 4) continue;
    Hub4PerguntaLinha *ln = &cfg.linhas[cfg.nLinhas++];
    hub4RotuloCampo(it->path, ln->path, sizeof ln->path);
    ln->secreto = it->secreto;
    if (it->secreto) {
      snprintf(ln->antes, sizeof ln->antes, "%s", HUB_NNTP_MASK);
      snprintf(ln->depois, sizeof ln->depois, "%s", HUB_NNTP_MASK);
    } else {
      hub4FormatarValorDiff(it->path, it->antes, ln->antes, sizeof ln->antes);
      hub4FormatarValorDiff(it->path, it->depois, ln->depois, sizeof ln->depois);
    }
    if (it->tipo == HUB_TMPL_ITEM_ENTRA) {
      snprintf(ln->selo, sizeof ln->selo, "%s", i18n("Entra"));
      ln->seloTxtTok = NV_C_TEXT_PRIMARY;
      ln->seloBgTok = hubChipTok();
    } else if (it->tipo == HUB_TMPL_ITEM_MUDA ||
               (it->tipo == HUB_TMPL_ITEM_CONFLITO &&
                it->resolucao == HUB_TMPL_RES_USAR_TEMPLATE)) {
      snprintf(ln->selo, sizeof ln->selo, "%s", i18n("Muda"));
      ln->seloTxtTok = NV_C_TEXT_PRIMARY;
      ln->seloBgTok = hubChipTok();
    } else {
      snprintf(ln->selo, sizeof ln->selo, "%s", i18n("Conflito"));
      ln->seloTxtTok = NV_C_STATUS_YELLOW;
      ln->seloBgTok = hubChipTok();
    }
  }

  int extraDiff = (visTotal + p->itensOmitidos) - cfg.nLinhas;
  if (extraDiff < 0) extraDiff = 0;
  if (extraDiff > 0 || p->report.bloqueados > 0u) {
    snprintf(cfg.rodape, sizeof cfg.rodape,
             i18n("Mais %d diferenças · %d blocos bloqueados ficam de fora"),
             extraDiff, (int)p->report.bloqueados);
  }

  cfg.nBotoes = 0;
  snprintf(cfg.botoes[cfg.nBotoes].rotulo, sizeof cfg.botoes[0].rotulo,
           "%s", i18n("Aplicar ao rascunho"));
  cfg.botoes[cfg.nBotoes].acaoId = HUB4_TMPL_ACT_APLICAR;
  cfg.nBotoes++;
  if (totConfl > 0u) {
    snprintf(cfg.botoes[cfg.nBotoes].rotulo, sizeof cfg.botoes[0].rotulo,
             "%s", i18n("Ver conflito"));
    cfg.botoes[cfg.nBotoes].acaoId = HUB4_TMPL_ACT_VER_CONFLITO;
    cfg.nBotoes++;
  }
  snprintf(cfg.botoes[cfg.nBotoes].rotulo, sizeof cfg.botoes[0].rotulo,
           "%s", i18n("Cancelar"));
  cfg.botoes[cfg.nBotoes].acaoId = HUB4_TMPL_ACT_CANCELAR;
  cfg.nBotoes++;
  cfg.focoInicial = 0;
  cfg.acaoCancelar = HUB4_TMPL_ACT_CANCELAR;
  cfg.aoConfirmar = hub4TmplModalCb;
  hub4PerguntaAbrir(&cfg);
}

HUB4_API int hub4TmplAbrirPrevia(const AioCommunityItem *item,
                                 const char *anteriorJson, size_t anteriorLen) {
  hub4TmplLiberarBuffersSessao();
  if (!item) return 0;
  gHub4Tmpl.item = *item;
  if (!gHub4Tmpl.rascunhoHora[0]) {
    hub4FormatHoraAtual(gHub4Tmpl.rascunhoHora, sizeof gHub4Tmpl.rascunhoHora, 0);
  }

  if (!item->hasConfig || !item->configJson[0]) {
    hub4TmplAbrirModalBloqueado(item->id[0] ? item->id : item->name, 0);
    return 0;
  }

  size_t srcLen = 0u;
  const char *src = editViewSrc(&srcLen);
  if (!src || srcLen == 0u) {
    src = "{}";
    srcLen = 2u;
  }
  const char *antPtr = anteriorJson;
  size_t antLen = anteriorLen;
  if ((!antPtr || antLen == 0u) && gHub4Tmpl.ultimoAplicadoJson &&
      item->id[0] && !strcmp(item->id, gHub4Tmpl.ultimoAplicadoId)) {
    antPtr = gHub4Tmpl.ultimoAplicadoJson;
    antLen = gHub4Tmpl.ultimoAplicadoLen;
  }

  size_t tmplLen = strlen(item->configJson);
  size_t candCap = srcLen + tmplLen + 16384u;
  if (candCap < 65536u) candCap = 65536u;
  if (candCap > 2u * 1024u * 1024u) candCap = 2u * 1024u * 1024u;

  gHub4Tmpl.atualCopia = (char *)malloc(srcLen + 1u);
  gHub4Tmpl.candidato = (char *)malloc(candCap);
  if (!gHub4Tmpl.atualCopia || !gHub4Tmpl.candidato) {
    hub4TmplLiberarBuffersSessao();
    hub4TmplAbrirModalBloqueado(item->id[0] ? item->id : item->name, 0);
    return 0;
  }
  memcpy(gHub4Tmpl.atualCopia, src, srcLen);
  gHub4Tmpl.atualCopia[srcLen] = '\0';
  gHub4Tmpl.atualCopiaLen = srcLen;
  gHub4Tmpl.candidatoCap = candCap;

  if (antPtr && antLen > 0u) {
    gHub4Tmpl.anteriorCopia = (char *)malloc(antLen + 1u);
    if (gHub4Tmpl.anteriorCopia) {
      memcpy(gHub4Tmpl.anteriorCopia, antPtr, antLen);
      gHub4Tmpl.anteriorCopia[antLen] = '\0';
      gHub4Tmpl.anteriorCopiaLen = antLen;
    }
  }

  AioJsonErr err = hubTemplatePreparar(
    gHub4Tmpl.atualCopia, gHub4Tmpl.atualCopiaLen,
    gHub4Tmpl.anteriorCopia, gHub4Tmpl.anteriorCopiaLen,
    item->configJson, tmplLen,
    &gHub4Tmpl.previa,
    gHub4Tmpl.candidato, gHub4Tmpl.candidatoCap, &gHub4Tmpl.candidatoLen);

  if (err != AIOJSON_OK) {
    hub4TmplLiberarBuffersSessao();
    hub4TmplAbrirModalBloqueado(item->id[0] ? item->id : item->name, 0);
    return 0;
  }

  if (gHub4Tmpl.previa.somenteBloqueados) {
    const char *blkPath = item->id[0] ? item->id : item->name;
    for (int i = 0; i < gHub4Tmpl.previa.nItens; i++) {
      if (gHub4Tmpl.previa.itens[i].tipo == HUB_TMPL_ITEM_BLOQUEADO &&
          gHub4Tmpl.previa.itens[i].path[0]) {
        blkPath = gHub4Tmpl.previa.itens[i].path;
        break;
      }
    }
    char pathCopia[128];
    snprintf(pathCopia, sizeof pathCopia, "%s", blkPath);
    hub4TmplLiberarBuffersSessao();
    hub4TmplAbrirModalBloqueado(pathCopia, 1);
    return 0;
  }

  gHub4Tmpl.ativo = 1;
  hub4TmplAbrirModalPrevia();
  return 1;
}

HUB4_API int hub4TmplEvento(const SDL_Event *e) {
  if (hub4PerguntaAberta()) return hub4PerguntaEvento(e);
  if (!e || e->type != SDL_KEYDOWN) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    subModo = SUB_NENHUM;
    foco = subRetFoco;
    lateral = 0;
    navigationCount = 0;
    return 1;
  }
  const AioCommunityList *cl = editState.communityList;
  int cnt = cl ? cl->count : 0;
  int totalRows = 1 + cnt;
  if (k == SDLK_UP) {
    if (foco > 0) foco--;
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (foco + 1 < totalRows) foco++;
    return 1;
  }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
    if (foco == 0) {
      static const char *const kKinds[] = {"templates", "formats", "regex"};
      subGrupo = (subGrupo + 1) % 3;
      startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, kKinds[subGrupo]);
      return 1;
    }
    int idx = foco - 1;
    if (cl && idx >= 0 && idx < cnt) {
      (void)hub4TmplAbrirPrevia(&cl->items[idx], NULL, 0u);
      return 1;
    }
  }
  return 0;
}

HUB4_API void hub4TmplAtualizar(float dt, Uint32 agora) {
  (void)dt;
  (void)agora;
  /* hub4PerguntaAtualizar(dt) já roda exatamente 1x por quadro em movimento(dt). */
}

static void hub4TmplClickPrevia(int idx, int unused) {
  (void)unused;
  if (hub4PerguntaAberta()) return;
  const AioCommunityList *cl = editState.communityList;
  if (cl && idx >= 0 && idx < cl->count) {
    foco = 1 + idx;
    (void)hub4TmplAbrirPrevia(&cl->items[idx], NULL, 0u);
  }
}

HUB4_API void hub4TmplDesenhar(Uint32 agora) {
  (void)agora;
  static const char *const kKindLabels[] = {
    "Templates", "Formatador", "Expressões Regex"
  };
  const AioCommunityList *cl = editState.communityList;
  int cnt = cl ? cl->count : 0;
  int modalAtivo = hub4PerguntaBloqueiaFundo();
  int savedPergOpen = hubPerguntaOpen;
  if (modalAtivo) hubPerguntaOpen = 1;

  /* Lista esquerda (HT-07: VbUIE.webp) */
  SecLinha *catRow = secAdd(0, NULL, "aj_layers", NULL, i18n("Categoria"), NULL);
  catRow->tipo = SV_SETA;
  snprintf(catRow->val, sizeof catRow->val, "%s", i18n(kKindLabels[subGrupo % 3]));

  char grpCount[32];
  snprintf(grpCount, sizeof grpCount, i18n("%d de %d"), cnt, cnt);
  for (int i = 0; i < cnt; i++) {
    const AioCommunityItem *it = &cl->items[i];
    char sub[224];
    snprintf(sub, sizeof sub, "%.24s · %s%s%.96s",
             it->version[0] ? it->version : "v1",
             it->hasConfig ? i18n("Importar (seguro)") : i18n("Somente leitura"),
             it->description[0] ? " · " : "",
             it->description);
    SecLinha *row = secAdd(1 + i, i18n("TEMPLATES"), NULL, it->name, it->name, sub);
    if (i == 0) row->grupoR = grpCount;
    row->tipo = SV_SETA;
    if (!it->hasConfig) row->valTok = NV_C_TEXT_DIM;
  }
  secLista(976.0f);

  /* Inspetor direito (HT-07) */
  int sel = (foco >= 1 && foco <= cnt) ? (foco - 1) : 0;
  if (cl && cnt > 0 && sel >= 0 && sel < cnt) {
    const AioCommunityItem *it = &cl->items[sel];
    secTopo(it->name[0] ? it->name : i18n("Templates da comunidade"),
            NULL, NULL, 0,
            i18n("Prévia mostra o que entra, o que muda e o que fica igual no seu rascunho."));
    GfxRect card = {secFX + 36.0f, secFY, secFW - 72.0f, 136.0f};
    hubCardSurface(card, NV_R_CARD, 1.0f);

    float fy = card.y + 18.0f;
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Autor"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
                it->category[0] ? it->category : i18n(kKindLabels[subGrupo % 3]),
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubCor((GfxRect){card.x + 20.0f, fy + 34.0f, card.w - 40.0f, 1.0f}, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);

    fy += 42.0f;
    char blocos[160];
    hub4TmplExtrairBlocosResumo(it->configJson, blocos, sizeof blocos);
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Blocos"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
                blocos[0] ? blocos : i18n("Não informado"),
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubCor((GfxRect){card.x + 20.0f, fy + 34.0f, card.w - 40.0f, 1.0f}, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);

    fy += 42.0f;
    char baseDom[128];
    hubHostCurto(host, baseDom, sizeof baseDom);
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Base"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
                baseDom, card.x + 184.0f, fy - 1.0f, card.w - 204.0f,
                NV_C_TEXT_PRIMARY, 1.0f, 0);

    /* CTA "Ver prévia" no inspetor (em repouso enquanto o foco está na lista: foco único!). */
    if (!modalAtivo) {
      float ctaY = card.y + card.h + 24.0f;
      float ctaW = hubGhostButton(-1, i18n("Ver prévia"), "aj_eye",
                                  secFX + 36.0f, ctaY, 52.0f, 0.0f,
                                  it->hasConfig ? 1.0f : 0.45f, 0);
      ponteiro_alvo(secFX + 36.0f, ctaY, ctaW, 52.0f, NULL, hub4TmplClickPrevia, sel, 0);
    }
  } else {
    secTopo(i18n("Templates da comunidade"), NULL, NULL, 0,
            i18n("Blocos prontos de filtros, ordenação e formato. Você vê a prévia antes de aplicar."));
  }

  /* G2: esconde dicas do fundo quando o modal está aberto. */
  if (!modalAtivo) {
    const char *k[] = {"OK", "Voltar"};
    const char *l[] = {foco == 0 ? "Categoria" : "Ver prévia", "Avançado"};
    plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
  }

  hubPerguntaOpen = savedPergOpen;
}

/* ============================================================================
 * 3. REVISAR / APLICAR / CONFLITO NO SERVIDOR / PÓS-APLICAÇÃO (HT-04..06)
 * ============================================================================ */

typedef struct {
  int enviando;
  unsigned geracaoEnvio;
  int aplicadoVerificado;
  int recarregarPreservando;
  char aplicadoHora[16];
  char desfazerAteHora[16];
  char servidorConflitoHora[16];
  char rascunhoHora[16];
#ifdef NV_SHOT_HOOKS
  int shotMinRestantes;
#endif
} Hub4RevisarEstado;

static Hub4RevisarEstado gHub4Rev;

enum {
  HUB4_REV_ACT_CANCELAR = 0,
  HUB4_REV_ACT_APLICAR = 1,
  HUB4_REV_ACT_DESCARTAR = 2,
  HUB4_REV_ACT_RECARREGAR_SERVIDOR = 3,
  HUB4_REV_ACT_SOBRESCREVER = 4
};

HUB4_API void hub4RevisarReset(void) {
  memset(&gHub4Rev, 0, sizeof gHub4Rev);
}

static int hub4WorkerOcupado(void) {
  pthread_mutex_lock(&trava);
  int b = ocupado;
  pthread_mutex_unlock(&trava);
  return b;
}

static void hub4RevisarAbrirModalAplicar(void);
static void hub4RevisarAbrirModalConflito(void);

/* HT-05: Recarrega baseline r0 do servidor SEM chamar editDiscard(),
 * preservando draftJson e touchedPaths locais e pedindo nova revisão (HT-04). */
HUB4_API int hub4RevisarAguardandoRecarga(void) {
  return gHub4Rev.recarregarPreservando != 0;
}

static char *hub4ReconciliarRascunhoEfetivo(const char *novaR0Json, size_t novaR0Len,
                                            size_t *outLen) {
  if (outLen) *outLen = 0u;
  if (!editState.r0Json || !editState.draftJson || editState.nTouched <= 0) return NULL;
  if (!editState.arenaReady && !aiojson_arena_init(&editState.arena, AIOJSON_DEFAULT_ARENA_CAP)) return NULL;
  editState.arenaReady = 1;

  const char *paths[AIO_EDIT_MAX_PATHS];
  unsigned char active[AIO_EDIT_MAX_PATHS];
  int nActive = editState.nTouched;
  if (nActive > AIO_EDIT_MAX_PATHS) nActive = AIO_EDIT_MAX_PATHS;
  for (int i = 0; i < nActive; i++) {
    paths[i] = editState.touchedPaths[i];
    active[i] = 1u;
  }

  for (int attempt = 0; attempt <= nActive; attempt++) {
    const char *sel[AIO_EDIT_MAX_PATHS];
    size_t nSel = 0u;
    for (int i = 0; i < nActive; i++) if (active[i]) sel[nSel++] = paths[i];

    aiojson_arena_reset(&editState.arena);
    char *merged = NULL;
    size_t mergedLen = 0u;
    char conflict[128];
    AioJsonReconcileStatus st = aiojson_reconcile(
      &editState.arena, editState.r0Json, editState.r0Len,
      editState.draftJson, editState.draftLen,
      novaR0Json, novaR0Len, sel, nSel, 0,
      conflict, sizeof conflict, &merged, &mergedLen);
    if (st == AIOJSON_RECONCILE_CLEAN || st == AIOJSON_RECONCILE_MERGED) {
      char *heapCopy = (char *)malloc(mergedLen + 1u);
      if (!heapCopy) return NULL;
      memcpy(heapCopy, merged, mergedLen);
      heapCopy[mergedLen] = '\0';
      if (outLen) *outLen = mergedLen;
      return heapCopy;
    }
    if (st != AIOJSON_RECONCILE_CONFLICT) return NULL;

    int found = 0;
    for (int i = 0; i < nActive; i++) {
      if (active[i] && !strcmp(paths[i], conflict)) {
        active[i] = 0u;
        found = 1;
        break;
      }
    }
    if (!found) return NULL;
  }
  return NULL;
}

HUB4_API int hub4RevisarAplicarNovaBaseline(const char *novaR0Json, size_t novaR0Len) {
  if (!novaR0Json || novaR0Len == 0u) return 0;
  size_t reconciledLen = 0u;
  char *reconciledDraft = hub4ReconciliarRascunhoEfetivo(novaR0Json, novaR0Len, &reconciledLen);
  char *novaBase = (char *)malloc(novaR0Len + 1u);
  if (!novaBase) {
    free(reconciledDraft);
    return 0;
  }
  memcpy(novaBase, novaR0Json, novaR0Len);
  novaBase[novaR0Len] = '\0';

  if (editState.r0Json) {
    wipeBuf(editState.r0Json, editState.r0Len);
    free(editState.r0Json);
  }
  editState.r0Json = novaBase;
  editState.r0Len = novaR0Len;

  if (editState.draftJson) {
    wipeBuf(editState.draftJson, editState.draftLen);
    free(editState.draftJson);
    editState.draftJson = NULL;
    editState.draftLen = 0u;
  }
  if (reconciledDraft) {
    if (reconciledLen == novaR0Len && !memcmp(reconciledDraft, novaR0Json, novaR0Len)) {
      free(reconciledDraft);
      editState.nTouched = 0;
    } else {
      editState.draftJson = reconciledDraft;
      editState.draftLen = reconciledLen;
    }
  }

  if (editState.r1ConflictJson) {
    wipeBuf(editState.r1ConflictJson, editState.r1ConflictLen);
    free(editState.r1ConflictJson);
    editState.r1ConflictJson = NULL;
    editState.r1ConflictLen = 0u;
  }
  editState.hasConflict = 0;
  editState.conflictPath[0] = '\0';
  gHub4Rev.enviando = 0;
  gHub4Rev.recarregarPreservando = 0;

  /* Recalcula diffs preservando draftJson + touchedPaths intactos! */
  editRefreshCache();
  if (editPendingCount() > 0) {
    hub4RevisarAbrirModalAplicar();
  } else {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Nada pendente"));
    hub4ToastMostrar(i18n("Nada pendente"), 0, SDL_GetTicks());
  }
  return 1;
}

HUB4_API int hub4RecarregarBasePreservandoRascunho(void) {
  gHub4Rev.enviando = 0;
  if (editState.r1ConflictJson && editState.r1ConflictLen > 0u) {
    return hub4RevisarAplicarNovaBaseline(editState.r1ConflictJson, editState.r1ConflictLen);
  }

  /* Sem r1 em cache: solicita refresh preservando rascunho local (sem editDiscard). */
  editState.hasConflict = 0;
  editState.conflictPath[0] = '\0';
  gHub4Rev.recarregarPreservando = 1;
  geracao++;
  atualizarRede(0);
  return 2;
}

static void hub4RevisarDispararEnvioUnico(int op, int forceOverwrite) {
  if (hubReadOnlyWgt()) {
    hub4ToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."),
                     0, SDL_GetTicks());
    return;
  }
  /* HT-04: envia PUT somente uma vez após confirmação explícita; bloqueia reenvio. */
  if (gHub4Rev.enviando || hub4WorkerOcupado()) return;
  if (op == AIO_OP_APPLY_DRAFT && editPendingCount() <= 0) return;
  if (op == AIO_OP_UNDO_SAVE && !editUndoAvailable(SDL_GetTicks())) {
    hub4ToastMostrar(i18n("Prazo de 15 min para desfazer expirado."), 0, SDL_GetTicks());
    return;
  }
  /* Só marca enviando=1 se startMutationPedido realmente iniciou e despachou o pedido. */
  if (!startMutationPedido(op, forceOverwrite ? 1 : 0)) {
    const char *ep = apiBase[0] ? apiBase : host;
    int rem = rateCooldownRemaining(ep, 2, SDL_GetTicks());
    if (rem > 0) {
      char msg[128];
      snprintf(msg, sizeof msg, i18n("Aguarde antes de tentar de novo (%d s)."), rem);
      snprintf(mensagem, sizeof mensagem, "%s", msg);
      hub4ToastMostrar(msg, 0, SDL_GetTicks());
    }
    return;
  }
  gHub4Rev.enviando = 1;
  gHub4Rev.geracaoEnvio = geracao;
}

static void hub4RevisarModalCb(int acaoId, void *ctx) {
  (void)ctx;
  if (acaoId == HUB4_REV_ACT_APLICAR) {
    hub4RevisarDispararEnvioUnico(AIO_OP_APPLY_DRAFT, 0);
  } else if (acaoId == HUB4_REV_ACT_DESCARTAR) {
    gHub4Rev.enviando = 0;
    gHub4Rev.aplicadoVerificado = 0;
    editDiscard();
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Rascunho descartado."));
    hub4ToastMostrar(i18n("Rascunho descartado."), 0, SDL_GetTicks());
  } else if (acaoId == HUB4_REV_ACT_RECARREGAR_SERVIDOR) {
    (void)hub4RecarregarBasePreservandoRascunho();
  } else if (acaoId == HUB4_REV_ACT_SOBRESCREVER) {
    int op = (editState.conflictOp == AIO_OP_UNDO_SAVE)
             ? AIO_OP_UNDO_SAVE : AIO_OP_APPLY_DRAFT;
    hub4RevisarDispararEnvioUnico(op, 1);
  }
}

static void hub4RevisarAbrirModalAplicar(void) {
  int n = editPendingCount();
  if (n <= 0) return;
  Hub4PerguntaCfg cfg;
  memset(&cfg, 0, sizeof cfg);
  cfg.corpo = HUB4_PERG_TABELA;
  if (n == 1) {
    snprintf(cfg.titulo, sizeof cfg.titulo, "%s", i18n("Aplicar 1 mudança na instância?"));
  } else {
    snprintf(cfg.titulo, sizeof cfg.titulo, i18n("Aplicar %d mudanças na instância?"), n);
  }
  snprintf(cfg.sub, sizeof cfg.sub, "%s",
           i18n("Altera a configuração compartilhada: todos os aparelhos ligados a ela recebem as mudanças."));

  int maxShow = editState.cachedDiffN < 4 ? editState.cachedDiffN : 4;
  for (int i = 0; i < maxShow; i++) {
    const AioJsonDiffItem *d = &editState.cachedDiffs[i];
    Hub4PerguntaLinha *ln = &cfg.linhas[cfg.nLinhas++];
    int sec = hub4DiffItemSecreto(d);
    hub4RotuloCampo(d->path, ln->path, sizeof ln->path);
    ln->secreto = sec;
    if (sec) {
      snprintf(ln->antes, sizeof ln->antes, "%s", HUB_NNTP_MASK);
      snprintf(ln->depois, sizeof ln->depois, "%s", HUB_NNTP_MASK);
      snprintf(ln->selo, sizeof ln->selo, "%s", i18n("Credencial oculta"));
      ln->seloTxtTok = NV_C_GLASS_MUT;
      ln->seloBgTok = hubChipTok();
    } else {
      hub4FormatarValorDiff(d->path, d->before, ln->antes, sizeof ln->antes);
      hub4FormatarValorDiff(d->path, d->after, ln->depois, sizeof ln->depois);
      snprintf(ln->selo, sizeof ln->selo, "%s", i18n("Rascunho"));
      ln->seloTxtTok = NV_C_TEXT_PRIMARY;
      ln->seloBgTok = hubChipTok();
    }
  }

  int extra = n - cfg.nLinhas;
  if (extra > 0) {
    snprintf(cfg.rodape, sizeof cfg.rodape,
             i18n("Mais %d · Desfazer fica disponível por 15 min depois de aplicar"), extra);
  }

  cfg.nBotoes = 3;
  snprintf(cfg.botoes[0].rotulo, sizeof cfg.botoes[0].rotulo, "%s", i18n("Aplicar agora"));
  cfg.botoes[0].acaoId = HUB4_REV_ACT_APLICAR;
  cfg.botoes[0].destrutivo = 0;
  snprintf(cfg.botoes[1].rotulo, sizeof cfg.botoes[1].rotulo, "%s", i18n("Descartar rascunho"));
  cfg.botoes[1].acaoId = HUB4_REV_ACT_DESCARTAR;
  cfg.botoes[1].destrutivo = 1;
  snprintf(cfg.botoes[2].rotulo, sizeof cfg.botoes[2].rotulo, "%s", i18n("Cancelar"));
  cfg.botoes[2].acaoId = HUB4_REV_ACT_CANCELAR;
  cfg.botoes[2].destrutivo = 0;
  cfg.focoInicial = 0;
  cfg.acaoCancelar = HUB4_REV_ACT_CANCELAR;
  cfg.aoConfirmar = hub4RevisarModalCb;
  hub4PerguntaAbrir(&cfg);
}

static void hub4RevisarAbrirModalConflito(void) {
  if (!gHub4Rev.servidorConflitoHora[0]) {
    hub4FormatHoraAtual(gHub4Rev.servidorConflitoHora, sizeof gHub4Rev.servidorConflitoHora, 0);
  }
  if (!gHub4Rev.rascunhoHora[0]) {
    hub4FormatHoraAtual(gHub4Rev.rascunhoHora, sizeof gHub4Rev.rascunhoHora, 0);
  }
  Hub4PerguntaCfg cfg;
  memset(&cfg, 0, sizeof cfg);
  cfg.corpo = HUB4_PERG_AVISO;
  snprintf(cfg.titulo, sizeof cfg.titulo, "%s", i18n("A configuração mudou no servidor"));
  snprintf(cfg.sub, sizeof cfg.sub, "%s",
           i18n("Alguém salvou outra versão desde que você abriu o Hub. Recarregar mantém o servidor; sobrescrever mantém o seu rascunho."));
  snprintf(cfg.avisoIcone, sizeof cfg.avisoIcone, "aj_git-branch");
  cfg.avisoIconeTok = NV_C_STATUS_YELLOW;
  snprintf(cfg.avisoCaminho, sizeof cfg.avisoCaminho, "%s",
           editState.conflictPath[0] ? editState.conflictPath : i18n("Conflito"));
  snprintf(cfg.avisoTexto, sizeof cfg.avisoTexto,
           i18n("Servidor: %s · seu rascunho: %s"),
           gHub4Rev.servidorConflitoHora, gHub4Rev.rascunhoHora);

  cfg.nBotoes = 3;
  snprintf(cfg.botoes[0].rotulo, sizeof cfg.botoes[0].rotulo, "%s",
           i18n("Recarregar do servidor"));
  cfg.botoes[0].acaoId = HUB4_REV_ACT_RECARREGAR_SERVIDOR;
  cfg.botoes[0].destrutivo = 0;
  snprintf(cfg.botoes[1].rotulo, sizeof cfg.botoes[1].rotulo, "%s",
           i18n("Confirmar sobrescrita"));
  cfg.botoes[1].acaoId = HUB4_REV_ACT_SOBRESCREVER;
  cfg.botoes[1].destrutivo = 1;
  snprintf(cfg.botoes[2].rotulo, sizeof cfg.botoes[2].rotulo, "%s", i18n("Cancelar"));
  cfg.botoes[2].acaoId = HUB4_REV_ACT_CANCELAR;
  cfg.botoes[2].destrutivo = 0;
  cfg.focoInicial = 0;
  cfg.acaoCancelar = HUB4_REV_ACT_CANCELAR;
  cfg.aoConfirmar = hub4RevisarModalCb;
  hub4PerguntaAbrir(&cfg);
}

HUB4_API void hub4RevisarAbrir(void) {
  gHub4Rev.enviando = 0;
  if (!gHub4Rev.rascunhoHora[0]) {
    hub4FormatHoraAtual(gHub4Rev.rascunhoHora, sizeof gHub4Rev.rascunhoHora, 0);
  }
  if (editState.hasConflict) {
    hub4RevisarAbrirModalConflito();
  } else if (editPendingCount() > 0) {
    gHub4Rev.aplicadoVerificado = 0;
    hub4RevisarAbrirModalAplicar();
  }
}

HUB4_API void hub4RevisarNotificarAplicado(Uint32 agora) {
  Uint32 t = agora ? agora : SDL_GetTicks();
  gHub4Rev.enviando = 0;
  gHub4Rev.aplicadoVerificado = 1;
  hub4FormatHoraAtual(gHub4Rev.aplicadoHora, sizeof gHub4Rev.aplicadoHora, 0);
  hub4FormatHoraAtual(gHub4Rev.desfazerAteHora, sizeof gHub4Rev.desfazerAteHora, 15);
  hub4PerguntaFechar();
  /* MV-08: toast com ação (comAcao = 1, 8 s, base y = 1032) vinculado a editUndoAvailable(). */
  hub4ToastMostrar(i18n("Salvo e verificado · Desfazer disponível por 15 min"), 1, t);
}

HUB4_API void hub4RevisarNotificarDesfeito(Uint32 agora) {
  Uint32 t = agora ? agora : SDL_GetTicks();
  gHub4Rev.enviando = 0;
  gHub4Rev.aplicadoVerificado = 0;
  hub4PerguntaFechar();
  hub4ToastMostrar(i18n("Desfeito e verificado."), 0, t);
}

HUB4_API void hub4RevisarNotificarConflito(Uint32 agora) {
  (void)agora;
  gHub4Rev.enviando = 0;
  hub4FormatHoraAtual(gHub4Rev.servidorConflitoHora, sizeof gHub4Rev.servidorConflitoHora, 0);
  hub4RevisarAbrirModalConflito();
}

HUB4_API void hub4RevisarNotificarErroEnvio(void) {
  gHub4Rev.enviando = 0;
}

HUB4_API int hub4RevisarEvento(const SDL_Event *e) {
  if (hub4PerguntaAberta()) return hub4PerguntaEvento(e);
  if (!e || e->type != SDL_KEYDOWN) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    mudar(CONTA);
    return 1;
  }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
    if (editState.hasConflict) {
      hub4RevisarAbrirModalConflito();
      return 1;
    }
    if (editPendingCount() > 0) {
      hub4RevisarAbrirModalAplicar();
      return 1;
    }
    /* HT-06: Desfazer vinculado a editUndoAvailable(), independente do alfa do toast! */
    Uint32 agora = SDL_GetTicks();
    if (editUndoAvailable(agora)) {
      hub4RevisarDispararEnvioUnico(AIO_OP_UNDO_SAVE, 0);
    } else {
      hub4ToastMostrar(i18n("Prazo de 15 min para desfazer expirado."), 0, agora);
    }
    return 1;
  }
  return 0;
}

HUB4_API void hub4RevisarDesenhar(Uint32 agora) {
  Uint32 t = agora ? agora : SDL_GetTicks();
  int modalAtivo = hub4PerguntaBloqueiaFundo();
  int savedPergOpen = hubPerguntaOpen;
  if (modalAtivo) hubPerguntaOpen = 1;

  int pend = editPendingCount();
  int undoOk = editUndoAvailable(t);
  char baseDom[128];
  hubHostCurto(host, baseDom, sizeof baseDom);

  if (pend <= 0 && !editState.hasConflict) {
    /* HT-06: tela pós-aplicação ("Verificado na instância", "0 pendentes", Desfazer 15 min). */
    int minRest = 0;
#ifdef NV_SHOT_HOOKS
    if (gHub4Rev.shotMinRestantes > 0) {
      minRest = gHub4Rev.shotMinRestantes;
      undoOk = 1;
    } else
#endif
    if (undoOk) {
      Uint32 leftMs = (Uint32)(editState.undoExpiresMs - t);
      minRest = (int)(leftMs / 60000u) + 1;
      if (minRest > 15) minRest = 15;
    }

    char undoSub[96];
    if (undoOk && minRest > 0) {
      snprintf(undoSub, sizeof undoSub, i18n("Disponível por mais %d min"), minRest);
    } else {
      snprintf(undoSub, sizeof undoSub, "%s", i18n("Indisponível"));
    }
    SecLinha *uRow = secAdd(0, NULL, "aj_rotate-ccw", NULL,
                            i18n("Desfazer última gravação"), undoSub);
    uRow->tipo = SV_TEXTO;
    if (undoOk && minRest > 0) {
      snprintf(uRow->val, sizeof uRow->val, "%d min", minRest);
      uRow->valTok = NV_C_GLASS_MUT;
    } else {
      snprintf(uRow->val, sizeof uRow->val, "%s", i18n("Indisponível"));
      uRow->valTok = NV_C_TEXT_DIM;
    }

    if (gHub4Rev.aplicadoVerificado || undoOk) {
      SecLinha *vRow = secAdd(-1, NULL, "aj_circle-check", NULL,
                              i18n("Verificado na instância"),
                              i18n("Manifesto respondeu com a nova configuração"));
      vRow->ponto = 1;
    }
    secLista(976.0f);

    /* Inspetor direito HT-06 */
    secTopo(i18n("Rascunho"), NULL, NULL, 0,
            i18n("Aplicado e conferido no manifesto. Use Desfazer se algo piorou."));
    GfxRect card = {secFX + 36.0f, secFY, secFW - 72.0f, 136.0f};
    hubCardSurface(card, NV_R_CARD, 1.0f);

    float fy = card.y + 18.0f;
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Mudanças"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("0 pendentes"),
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubCor((GfxRect){card.x + 20.0f, fy + 34.0f, card.w - 40.0f, 1.0f}, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);

    fy += 42.0f;
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Base"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), baseDom,
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubCor((GfxRect){card.x + 20.0f, fy + 34.0f, card.w - 40.0f, 1.0f}, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);

    fy += 42.0f;
    char ateBuf[64];
    if (undoOk && gHub4Rev.desfazerAteHora[0]) {
      snprintf(ateBuf, sizeof ateBuf, i18n("Até %s"), gHub4Rev.desfazerAteHora);
    } else if (undoOk) {
      char hh[16];
      hub4FormatHoraAtual(hh, sizeof hh, minRest > 0 ? minRest : 15);
      snprintf(ateBuf, sizeof ateBuf, i18n("Até %s"), hh);
    } else {
      snprintf(ateBuf, sizeof ateBuf, "%s", i18n("Indisponível"));
    }
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Desfazer"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), ateBuf,
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);

    if (!modalAtivo) {
      if (undoOk) {
        const char *k[] = {"OK", "Voltar"};
        const char *l[] = {"Desfazer", "Conta e instância"};
        plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
      } else {
        const char *k[] = {"Voltar"};
        const char *l[] = {"Conta e instância"};
        plrui_dicas(k, l, 1, secFX + 36.0f, 952.0f, 0, 1.0f);
      }
    }
  } else {
    /* Fundo de Revisar e aplicar (HT-04 / HT-05). */
    SecLinha *av = secAdd(-1, NULL, "aj_triangle-alert", NULL,
                          i18n("Altera a base em todos os aparelhos"), NULL);
    av->tipo = SV_AVISO;
    av->h = 62.0f;

    for (int i = 0; i < editState.cachedDiffN; i++) {
      const AioJsonDiffItem *d = &editState.cachedDiffs[i];
      int sec = hub4DiffItemSecreto(d);
      char dTitle[128], dSub[224];
      hub4RotuloCampo(d->path, dTitle, sizeof dTitle);
      if (sec) {
        snprintf(dSub, sizeof dSub, "%s", i18n("Credenciais ocultas"));
      } else {
        char bef[96], aft[96];
        hub4FormatarValorDiff(d->path, d->before, bef, sizeof bef);
        hub4FormatarValorDiff(d->path, d->after, aft, sizeof aft);
        snprintf(dSub, sizeof dSub, "%.90s → %.90s", bef, aft);
      }
      SecLinha *de = secAdd(-1, i18n("MUDANÇAS"),
                            sec ? "aj_lock" : "aj_file-text",
                            NULL, dTitle[0] ? dTitle : d->path, dSub);
      de->tipo = SV_TEXTO;
      snprintf(de->val, sizeof de->val, "%s", i18n(sec ? "Credenciais ocultas" : "Rascunho"));
      de->h = 72.0f;
    }

    SecLinha *actRow = secAdd(0, NULL, "aj_check", NULL, i18n("Aplicar agora"), NULL);
    actRow->h = 64.0f;
    secLista(976.0f);

    /* Inspetor direito (tabela de fatos com moldura e divisórias, como Y1ImD7.webp). */
    secTopo(i18n("Rascunho"), NULL, NULL, 0,
            i18n("As mudanças só valem quando você aplica. Credenciais aparecem ocultas."));
    GfxRect card = {secFX + 36.0f, secFY, secFW - 72.0f, 136.0f};
    hubCardSurface(card, NV_R_CARD, 1.0f);

    char nBuf[32];
    snprintf(nBuf, sizeof nBuf, "%d", pend);
    float fy = card.y + 18.0f;
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Mudanças"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), nBuf,
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubCor((GfxRect){card.x + 20.0f, fy + 34.0f, card.w - 40.0f, 1.0f}, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);

    fy += 42.0f;
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Base"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), baseDom,
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
    hubCor((GfxRect){card.x + 20.0f, fy + 34.0f, card.w - 40.0f, 1.0f}, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);

    fy += 42.0f;
    hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), i18n("Desfazer"),
                card.x + 20.0f, fy, 152.0f, NV_C_TEXT_MUTED, 1.0f, 0);
    hubTxtBruta(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Disponível"),
                card.x + 184.0f, fy - 1.0f, card.w - 204.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);

    if (!modalAtivo) {
      const char *k[] = {"OK", "Voltar"};
      const char *l[] = {"Aplicar agora", "Conta e instância"};
      plrui_dicas(k, l, 2, secFX + 36.0f, 952.0f, 0, 1.0f);
    }
  }

  hubPerguntaOpen = savedPergOpen;
}

/* ============================================================================
 * 4. PAREAMENTO QR NO INSPETOR DE CONTA (HP-01..07, MV-07)
 * ============================================================================ */

#define HUB4_PAIR_MAX_TENTATIVAS 3

typedef void (*Hub4PairAuthCb)(const char *origem, const char *apiBaseUrl, void *ctx);

typedef struct {
  int ativo;
  int estado;
  int foco; /* 0 = Gerar novo QR / Concluir, 1 = Digitar na TV */
  int tentativas;
  int erroTransporte;
  int consumido;
  int restanteS;
  uint32_t geracaoEsperada;
  char origemEsperada[256];
  char apiBaseEsperada[1024];
  char qrUrl[512];
  uint64_t qrUrlHash;
  Qr qrCache;
  HubPairAnim anim;
  Hub4PairAuthCb aoAutorizar;
  void *aoAutorizarCtx;
#ifdef NV_SHOT_HOOKS
  int shotOverride;
#endif
} Hub4PairEstado;

static Hub4PairEstado gHub4Pair;

static void hub4PairLimparSegredosQr(void) {
  wipeBuf(gHub4Pair.qrUrl, sizeof gHub4Pair.qrUrl);
  gHub4Pair.qrUrlHash = 0u;
}

HUB4_API void hub4PairReset(void) {
  hub4PairLimparSegredosQr();
  wipeBuf(&gHub4Pair.qrCache, sizeof gHub4Pair.qrCache);
  memset(&gHub4Pair, 0, sizeof gHub4Pair);
  gHub4Pair.estado = AIOPAIR_OFF;
  hubPairAnimReset(&gHub4Pair.anim);
}

HUB4_API void hub4PairDefinirCallbackAutorizado(Hub4PairAuthCb cb, void *ctx) {
  gHub4Pair.aoAutorizar = cb;
  gHub4Pair.aoAutorizarCtx = ctx;
}

HUB4_API int hub4PairAtivo(void) {
  return gHub4Pair.ativo != 0;
}

static void hub4PairSincronizarQrCache(const char *url) {
  if (!url || !url[0]) return;
  uint64_t h = hub4Fnv1a64(url);
  if (h == gHub4Pair.qrUrlHash && gHub4Pair.qrCache.lado > 0) return;
  Qr q;
  memset(&q, 0, sizeof q);
  if (qr_gerar(&q, url)) {
    gHub4Pair.qrCache = q;
    gHub4Pair.qrUrlHash = h;
  }
  wipeBuf(&q, sizeof q);
}

static int hub4PairIniciarInterno(const char *origem, const char *apiBaseUrl, int resetTentativas) {
  Hub4PairAuthCb savedCb = gHub4Pair.aoAutorizar;
  void *savedCtx = gHub4Pair.aoAutorizarCtx;
  int tentAnt = resetTentativas ? 0 : gHub4Pair.tentativas;

  hub4PairLimparSegredosQr();
  wipeBuf(&gHub4Pair.qrCache, sizeof gHub4Pair.qrCache);
  memset(&gHub4Pair, 0, sizeof gHub4Pair);
  gHub4Pair.aoAutorizar = savedCb;
  gHub4Pair.aoAutorizarCtx = savedCtx;
  gHub4Pair.tentativas = tentAnt;
  gHub4Pair.ativo = 1;
  gHub4Pair.consumido = 0;
  gHub4Pair.erroTransporte = 0;
  hubPairAnimReset(&gHub4Pair.anim);

  const char *origUse = (origem && origem[0]) ? origem : host;
  const char *apiUse = (apiBaseUrl && apiBaseUrl[0]) ? apiBaseUrl
                       : (apiBase[0] ? apiBase : origUse);

  snprintf(gHub4Pair.origemEsperada, sizeof gHub4Pair.origemEsperada, "%s",
           origUse ? origUse : "");
  snprintf(gHub4Pair.apiBaseEsperada, sizeof gHub4Pair.apiBaseEsperada, "%s",
           apiUse ? apiUse : "");

  int started = aiopair_start_escopo(gHub4Pair.origemEsperada, gHub4Pair.apiBaseEsperada);
  gHub4Pair.geracaoEsperada = aiopair_generation();

  char expOrig[256] = "";
  if (aiopair_expected_origin(expOrig, sizeof expOrig) && expOrig[0]) {
    snprintf(gHub4Pair.origemEsperada, sizeof gHub4Pair.origemEsperada, "%s", expOrig);
  }

  gHub4Pair.estado = aiopair_state(gHub4Pair.qrUrl, sizeof gHub4Pair.qrUrl);
  if (!started || gHub4Pair.estado == AIOPAIR_UNAVAILABLE) {
    gHub4Pair.tentativas++;
    gHub4Pair.estado = AIOPAIR_UNAVAILABLE;
    if (gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS) {
      aiopair_close();
      gHub4Pair.geracaoEsperada = aiopair_generation();
      gHub4Pair.foco = 1; /* Após 3 tentativas: encerra tentativa e foca alternativa "Digitar na TV". */
    } else {
      gHub4Pair.foco = 0; /* Ainda permite tentar novamente com OK em "Gerar novo QR". */
    }
    return 0;
  }

  if (gHub4Pair.estado == AIOPAIR_STARTING) {
    /* Gate R2 G4: em HP-01, "Gerar novo QR" fica desabilitado e foco vai para "Digitar na TV". */
    gHub4Pair.foco = 1;
  } else {
    gHub4Pair.foco = 0;
    if (gHub4Pair.estado == AIOPAIR_WAITING) {
      hub4PairSincronizarQrCache(gHub4Pair.qrUrl);
      hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_WAITING);
    }
  }
  return 1;
}

HUB4_API int hub4PairIniciar(const char *origem, const char *apiBaseUrl) {
  return hub4PairIniciarInterno(origem, apiBaseUrl, 1);
}

HUB4_API void hub4PairCancelar(void) {
  aiopair_close();
  hub4PairLimparSegredosQr();
  wipeBuf(&gHub4Pair.qrCache, sizeof gHub4Pair.qrCache);
  gHub4Pair.ativo = 0;
  gHub4Pair.estado = AIOPAIR_OFF;
  gHub4Pair.consumido = 0;
  gHub4Pair.restanteS = 0;
  gHub4Pair.geracaoEsperada = aiopair_generation();
  hubPairAnimReset(&gHub4Pair.anim);
}

static void hub4PairRenovar(void) {
  if (gHub4Pair.estado == AIOPAIR_STARTING || gHub4Pair.estado == AIOPAIR_CHECKING) {
    /* HP-01 / HP-03: evita disparo duplicado enquanto prepara/valida. */
    return;
  }
  int resetTent = (gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS) ? 1 : 0;
  char origCopia[256], apiCopia[1024];
  snprintf(origCopia, sizeof origCopia, "%s", gHub4Pair.origemEsperada);
  snprintf(apiCopia, sizeof apiCopia, "%s", gHub4Pair.apiBaseEsperada);
  (void)hub4PairIniciarInterno(origCopia, apiCopia, resetTent);
}

static void hub4PairPonteiro(int i, int unused) {
  (void)unused;
  if (!gHub4Pair.ativo) return;
  if (gHub4Pair.estado == AIOPAIR_STARTING && i == 0) return;
  if (gHub4Pair.estado == AIOPAIR_SYNCED && i != 0) return;
  if (i == 0 || i == 1) gHub4Pair.foco = i;
}

static void hub4PairAcionarFoco(void) {
  if (gHub4Pair.estado == AIOPAIR_SYNCED) {
    hub4PairCancelar();
    return;
  }
  if (gHub4Pair.foco == 1) {
    hub4PairCancelar();
    manualConnect();
    return;
  }
  /* foco == 0: Gerar novo QR / Renovar */
  if (gHub4Pair.estado == AIOPAIR_STARTING || gHub4Pair.estado == AIOPAIR_CHECKING) {
    return;
  }
  hub4PairRenovar();
}

static void hub4PairClick(int i, int unused) {
  (void)unused;
  if (!gHub4Pair.ativo) return;
  if (gHub4Pair.estado == AIOPAIR_STARTING && i == 0) return;
  if (gHub4Pair.estado == AIOPAIR_SYNCED && i != 0) return;
  gHub4Pair.foco = i;
  hub4PairAcionarFoco();
}

HUB4_API int hub4PairEvento(const SDL_Event *e) {
  if (!gHub4Pair.ativo) return 0;
  if (!e || e->type != SDL_KEYDOWN) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    if (!e->key.repeat) hub4PairCancelar();
    return 1;
  }
  if (gHub4Pair.estado == AIOPAIR_SYNCED) {
    gHub4Pair.foco = 0;
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
      hub4PairAcionarFoco();
    }
    return 1;
  }
  if (gHub4Pair.estado == AIOPAIR_STARTING) {
    /* HP-01 (G4): somente "Digitar na TV" disponível; "Gerar novo QR" desabilitado. */
    gHub4Pair.foco = 1;
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
      hub4PairAcionarFoco();
    }
    return 1;
  }
  if (k == SDLK_LEFT || k == SDLK_UP) {
    gHub4Pair.foco = 0;
    return 1;
  }
  if (k == SDLK_RIGHT || k == SDLK_DOWN) {
    gHub4Pair.foco = 1;
    return 1;
  }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
    /* HP-03: durante validação, suspende confirmação duplicada no botão primário. */
    if (gHub4Pair.estado == AIOPAIR_CHECKING && gHub4Pair.foco == 0) return 1;
    hub4PairAcionarFoco();
    return 1;
  }
  return 1;
}

HUB4_API void hub4PairAtualizar(float dt, Uint32 agora) {
  if (!gHub4Pair.ativo) return;
  Uint32 t = agora ? agora : SDL_GetTicks();
  int red = hubReduzido();
#ifdef NV_SHOT_HOOKS
  if (gHub4Pair.shotOverride) {
    hubPairAnimAtualizar(&gHub4Pair.anim, dt, red);
    return;
  }
#endif

  uint32_t genAtual = aiopair_generation();
  if (genAtual != gHub4Pair.geracaoEsperada) {
    /* Sessão substituída/antiga: descarta qualquer credencial obsoleta sem aplicar. */
    char staleAuth[2048] = "";
    char staleOrig[256] = "";
    if (aiopair_take(staleAuth, sizeof staleAuth, staleOrig, sizeof staleOrig)) {
      wipeBuf(staleAuth, sizeof staleAuth);
      wipeBuf(staleOrig, sizeof staleOrig);
    }
    hubPairAnimAtualizar(&gHub4Pair.anim, dt, red);
    return;
  }

  /* Se já encerrou por atingir 3 tentativas, mantém tela HP-07 até decisão do usuário. */
  if (gHub4Pair.estado == AIOPAIR_UNAVAILABLE &&
      gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS) {
    hubPairAnimAtualizar(&gHub4Pair.anim, dt, red);
    return;
  }

  int prevEstado = gHub4Pair.estado;
  char urlBuf[512] = "";
  int st = aiopair_state(urlBuf, sizeof urlBuf);
  if (st == AIOPAIR_OFF && prevEstado != AIOPAIR_OFF) {
    wipeBuf(urlBuf, sizeof urlBuf);
    hubPairAnimAtualizar(&gHub4Pair.anim, dt, red);
    return;
  }

  gHub4Pair.estado = st;

  if (st == AIOPAIR_STARTING) {
    gHub4Pair.foco = 1;
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_IDLE);
  } else if (st == AIOPAIR_WAITING) {
    snprintf(gHub4Pair.qrUrl, sizeof gHub4Pair.qrUrl, "%s", urlBuf);
    hub4PairSincronizarQrCache(gHub4Pair.qrUrl);
    gHub4Pair.restanteS = aiopair_remaining_s((uint32_t)t);
    if (prevEstado == AIOPAIR_STARTING) gHub4Pair.foco = 0;
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_WAITING);
  } else if (st == AIOPAIR_CHECKING) {
    if (urlBuf[0]) {
      snprintf(gHub4Pair.qrUrl, sizeof gHub4Pair.qrUrl, "%s", urlBuf);
      hub4PairSincronizarQrCache(gHub4Pair.qrUrl);
    }
    gHub4Pair.restanteS = aiopair_remaining_s((uint32_t)t);
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_CHECKING);
  } else if (st == AIOPAIR_SYNCED) {
    hub4PairLimparSegredosQr();
    gHub4Pair.restanteS = 0;
    if (!gHub4Pair.consumido) {
      char auth[2048] = "";
      char recvOrig[256] = "";
      if (aiopair_take(auth, sizeof auth, recvOrig, sizeof recvOrig)) {
        int genOk = (aiopair_generation() == gHub4Pair.geracaoEsperada);
        int origOk = gHub4Pair.origemEsperada[0] && recvOrig[0] &&
                     hubStrEqCi(recvOrig, gHub4Pair.origemEsperada);
        if (genOk && origOk && auth[0]) {
          gHub4Pair.consumido = 1;
          gHub4Pair.tentativas = 0;
          gHub4Pair.foco = 0;
          snprintf(configAuth, sizeof configAuth, "%s", auth);
          snprintf(configOrigin, sizeof configOrigin, "%s", recvOrig);
          snprintf(configApiBase, sizeof configApiBase, "%s",
                   gHub4Pair.apiBaseEsperada[0] ? gHub4Pair.apiBaseEsperada
                   : (apiBase[0] ? apiBase : recvOrig));
          pendingSessionUpgrade = 1;
          geracao++;
          atualizarRede(0);
          hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_SYNCED);
          if (gHub4Pair.aoAutorizar) {
            gHub4Pair.aoAutorizar(gHub4Pair.origemEsperada,
                                  gHub4Pair.apiBaseEsperada,
                                  gHub4Pair.aoAutorizarCtx);
          }
        } else {
          /* Origem ou geração divergente: recusa estritamente e encerra sessão! */
          gHub4Pair.erroTransporte = 0;
          gHub4Pair.tentativas++;
          gHub4Pair.foco = 0;
          gHub4Pair.estado = (gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS)
                             ? AIOPAIR_UNAVAILABLE : AIOPAIR_ERROR;
          aiopair_close();
          gHub4Pair.geracaoEsperada = aiopair_generation();
          hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_IDLE);
        }
        wipeBuf(auth, sizeof auth);
        wipeBuf(recvOrig, sizeof recvOrig);
      } else {
        /* Sem payload disponível em SYNCED: não aceita sem entrega validada. */
        gHub4Pair.estado = prevEstado;
      }
    } else {
      gHub4Pair.foco = 0;
      hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_SYNCED);
    }
  } else if (st == AIOPAIR_ERROR) {
    if (urlBuf[0]) {
      snprintf(gHub4Pair.qrUrl, sizeof gHub4Pair.qrUrl, "%s", urlBuf);
      hub4PairSincronizarQrCache(gHub4Pair.qrUrl);
      gHub4Pair.erroTransporte = 0; /* Sessão viva: recusa explícita de credenciais */
    } else {
      hub4PairLimparSegredosQr();
      gHub4Pair.erroTransporte = 1; /* Sessão encerrada sem QR: falha de transporte/origem */
    }
    if (prevEstado != AIOPAIR_ERROR) {
      gHub4Pair.tentativas++;
      gHub4Pair.foco = 0;
      if (gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS) {
        gHub4Pair.estado = AIOPAIR_UNAVAILABLE;
        hub4PairLimparSegredosQr();
        aiopair_close();
        gHub4Pair.geracaoEsperada = aiopair_generation();
      }
    }
  } else if (st == AIOPAIR_EXPIRED) {
    /* HP-06: invalida URL ativa e esmaece módulos congelados para 24% em 200 ms linear. */
    hub4PairLimparSegredosQr();
    gHub4Pair.restanteS = 0;
    if (prevEstado != AIOPAIR_EXPIRED) gHub4Pair.foco = 0;
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_EXPIRED);
  } else if (st == AIOPAIR_UNAVAILABLE) {
    hub4PairLimparSegredosQr();
    gHub4Pair.restanteS = 0;
    if (prevEstado != AIOPAIR_UNAVAILABLE) {
      gHub4Pair.tentativas++;
      if (gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS) {
        aiopair_close();
        gHub4Pair.geracaoEsperada = aiopair_generation();
        gHub4Pair.foco = 1;
      } else {
        gHub4Pair.foco = 0;
      }
    }
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_IDLE);
  }

  wipeBuf(urlBuf, sizeof urlBuf);
  hubPairAnimAtualizar(&gHub4Pair.anim, dt, red);
}

/* Desenha matriz Qr usando corridas horizontais com contraste controlável (HP-06: 24%). */
static void hub4PairDesenharQrMatriz(const Qr *q, float x, float y,
                                     float boxSize, float contraste, float alpha) {
  if (!q || q->lado <= 0 || alpha <= 0.002f) return;
  hubCor((GfxRect){x, y, boxSize, boxSize}, NV_R_COMPACT, NV_C_QR_PAPER, alpha);
  float inner = boxSize - 32.0f;
  float mod = inner / (float)q->lado;
  float ox = x + 16.0f;
  float oy = y + 16.0f;
  float inkA = hubMovClamp(contraste, 0.0f, 1.0f) * alpha;
  if (inkA <= 0.002f) return;
  for (int row = 0; row < q->lado; row++) {
    int col = 0;
    while (col < q->lado) {
      if (!qr_modulo(q, col, row)) { col++; continue; }
      int start = col;
      while (col < q->lado && qr_modulo(q, col, row)) col++;
      GfxRect run = {
        ox + (float)start * mod,
        oy + (float)row * mod,
        (float)(col - start) * mod,
        mod
      };
      hubCor(run, 0.0f, NV_C_QR_INK, inkA);
    }
  }
}

static void hub4PairDesenharQrCard(float x, float y, float boxSize, int red) {
  int st = gHub4Pair.estado;
  if (st == AIOPAIR_STARTING || st == AIOPAIR_UNAVAILABLE) {
    GfxRect box = {x, y, boxSize, boxSize};
    hubCardSurface(box, NV_R_TILE, 1.0f);
    const char *ic = (st == AIOPAIR_STARTING) ? "aj_smartphone" : "aj_wifi-off";
    gfx_icone((GfxRect){x + (boxSize - 64.0f) * 0.5f, y + (boxSize - 64.0f) * 0.5f, 64.0f, 64.0f},
              ic, GFX_TOK_RGB(NV_C_GLASS_FG), 0.52f);
    return;
  }

  if (st == AIOPAIR_SYNCED) {
    GfxRect box = {x, y, boxSize, boxSize};
    hubCardSurface(box, NV_R_TILE, 1.0f);
    /* MV-07: QR sai em 140 ms linear enquanto check entra 0.6 -> 1 em 320 ms expo (120 ms red). */
    float qrA = hubPairQrContraste(&gHub4Pair.anim);
    if (qrA > 0.005f && gHub4Pair.qrCache.lado > 0) {
      hub4PairDesenharQrMatriz(&gHub4Pair.qrCache, x, y, boxSize, 1.0f, qrA);
    }
    float ckA = hubPairCheckAlfa(&gHub4Pair.anim, red);
    float ckS = hubPairCheckEscala(&gHub4Pair.anim, red);
    if (ckA > 0.005f) {
      float d = 72.0f * (ckS > 0.01f ? ckS : 1.0f);
      gfx_icone((GfxRect){x + (boxSize - d) * 0.5f, y + (boxSize - d) * 0.5f, d, d},
                "aj_circle-check",
                hubR(NV_C_STATUS_GREEN), hubG(NV_C_STATUS_GREEN), hubB(NV_C_STATUS_GREEN),
                ckA);
    }
    return;
  }

  if (st == AIOPAIR_EXPIRED) {
    /* HP-06: QR congelado esmaece para 24% de contraste em 200 ms linear. */
    float contr = hubPairQrContraste(&gHub4Pair.anim);
    if (gHub4Pair.qrCache.lado > 0) {
      hub4PairDesenharQrMatriz(&gHub4Pair.qrCache, x, y, boxSize, contr, 1.0f);
    } else {
      Qr fallback;
      memset(&fallback, 0, sizeof fallback);
      if (qr_gerar(&fallback, "https://pair.example.invalid/expired")) {
        hub4PairDesenharQrMatriz(&fallback, x, y, boxSize, contr, 1.0f);
      }
      wipeBuf(&fallback, sizeof fallback);
    }
    return;
  }

  /* HP-02 (WAITING), HP-03 (CHECKING), HP-05 (ERROR com QR ativo) */
  if (gHub4Pair.qrUrl[0]) {
    hubQrCard(gHub4Pair.qrUrl, x, y, boxSize);
  } else if (gHub4Pair.qrCache.lado > 0) {
    hub4PairDesenharQrMatriz(&gHub4Pair.qrCache, x, y, boxSize, 1.0f, 1.0f);
  } else {
    GfxRect box = {x, y, boxSize, boxSize};
    hubCardSurface(box, NV_R_TILE, 1.0f);
    gfx_icone((GfxRect){x + (boxSize - 64.0f) * 0.5f, y + (boxSize - 64.0f) * 0.5f, 64.0f, 64.0f},
              "aj_circle-alert",
              hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED), 0.85f);
  }
}

HUB4_API void hub4PairDesenharInspetor(float x, float y, float w, float h, Uint32 agora) {
  Uint32 t = agora ? agora : SDL_GetTicks();
  int red = hubReduzido();
  int st = gHub4Pair.estado;

  float ix = x + 36.0f;
  float iy = y + 32.0f;
  float iw = w - 72.0f;

  /* Cabeçalho do inspetor */
  hubTxt(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT),
         i18n("Conectar pelo celular"), ix, iy, iw, NV_C_TEXT_PRIMARY, 1.0f, 0);
  hub4BlocoTexto(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT),
                 i18n("Use o celular para entrar na sua configuração do AIOStreams. A senha nunca passa pela TV."),
                 ix, iy + 54.0f, iw, 28.0f, 2, NV_C_GLASS_FG_2, 1.0f);

  /* Âncora fixa (Gate R1 G20): QR 264×264 (ou 198 se painel estreito) + 3 passos sem salto. */
  float qrBox = iw >= 640.0f ? 264.0f : 198.0f;
  float contentY = iy + 136.0f;
  hub4PairDesenharQrCard(ix, contentY, qrBox, red);

  float sx = ix + qrBox + 32.0f;
  float sw = iw - qrBox - 32.0f;
  float stepY0 = contentY + 22.0f;
  float stepGap = 44.0f;

  const char *passos[3] = {
    i18n("Aponte a câmera para o código"),
    i18n("Entre com UUID e senha"),
    i18n("A TV sincroniza sozinha")
  };
  int passoAtual = (st == AIOPAIR_SYNCED) ? 3
                 : (st == AIOPAIR_CHECKING || st == AIOPAIR_ERROR) ? 1 : 0;

  for (int i = 0; i < 3; i++) {
    float py = stepY0 + (float)i * stepGap;
    GfxRect cr = {sx, py, 28.0f, 28.0f};
    if (st == AIOPAIR_SYNCED) {
      float pa = hubPairPassoAlfa(&gHub4Pair.anim, i, red);
      hubCor(cr, NV_R_PILL, hubSegOnTok(), 0.45f + 0.55f * pa);
      if (pa > 0.01f) {
        gfx_icone((GfxRect){sx + 6.0f, py + 6.0f, 16.0f, 16.0f}, "aj_check",
                  hubR(NV_C_TEXT_PRIMARY), hubG(NV_C_TEXT_PRIMARY), hubB(NV_C_TEXT_PRIMARY),
                  pa);
      }
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), passos[i],
                  sx + 40.0f, py + 1.0f, sw - 40.0f, NV_C_GLASS_FG_2, 0.72f + 0.28f * pa, 0);
    } else if (i < passoAtual) {
      hubCor(cr, NV_R_PILL, hubSegOnTok(), 1.0f);
      gfx_icone((GfxRect){sx + 6.0f, py + 6.0f, 16.0f, 16.0f}, "aj_check",
                hubR(NV_C_TEXT_PRIMARY), hubG(NV_C_TEXT_PRIMARY), hubB(NV_C_TEXT_PRIMARY),
                0.95f);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), passos[i],
                  sx + 40.0f, py + 1.0f, sw - 40.0f, NV_C_GLASS_MUT, 1.0f, 0);
    } else {
      int ativo = (i == passoAtual);
      hubCor(cr, NV_R_PILL, ativo ? hubSegOnTok() : hubKeyTok(), 1.0f);
      char num[8];
      snprintf(num, sizeof num, "%d", i + 1);
      TxtEstilo ne = hubPapel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT);
      hubTxtBruta(ne, num, sx + 14.0f - largura(ne, num) * 0.5f, py + 5.0f,
                  20.0f, ativo ? NV_C_TEXT_PRIMARY : NV_C_TEXT_DIM, 1.0f, 0);
      hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, ativo ? NV_TXT_LABEL_WEIGHT : NV_TXT_BODY_WEIGHT),
                  passos[i], sx + 40.0f, py + 1.0f, sw - 40.0f,
                  ativo ? NV_C_TEXT_PRIMARY : NV_C_GLASS_MUT, 1.0f, 0);
    }
  }

  /* Linha de estado em âncora vertical fixa (G20). */
  float statusY = stepY0 + 3.0f * stepGap + 14.0f;
  const char *desc = i18n("Aguardando o celular");
  float statusH = 28.0f;

  if (st == AIOPAIR_STARTING) {
    desc = i18n("Preparando conexão segura…");
    if (red) {
      hubCor((GfxRect){sx + 5.0f, statusY + 8.0f, 10.0f, 10.0f}, NV_R_PILL,
             NV_C_TEXT_DIM, 1.0f);
    } else {
      plrui_anel(sx + 10.0f, statusY + 13.0f, 18.0f, 1, t, 1.0f);
    }
    hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                sx + 30.0f, statusY, sw - 30.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
  } else if (st == AIOPAIR_WAITING) {
    desc = i18n("Aguardando o celular");
    /* Gate R2 N4: sinal de estado neutro ($glass-fg pulsando), não acento de ação. */
    float pulso = hubPairPulsoAlfa(&gHub4Pair.anim, red);
    hubCor((GfxRect){sx + 5.0f, statusY + 8.0f, 10.0f, 10.0f}, NV_R_PILL,
           NV_C_GLASS_FG, pulso);
    hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                sx + 30.0f, statusY, sw - 30.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
  } else if (st == AIOPAIR_CHECKING) {
    desc = i18n("Validando sua instância…");
    if (red) {
      hubCor((GfxRect){sx + 5.0f, statusY + 8.0f, 10.0f, 10.0f}, NV_R_PILL,
             NV_C_TEXT_PRIMARY, 1.0f);
    } else {
      plrui_anel(sx + 10.0f, statusY + 13.0f, 18.0f, 1, t, 1.0f);
    }
    hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                sx + 30.0f, statusY, sw - 30.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
  } else if (st == AIOPAIR_SYNCED) {
    desc = i18n("Sincronizado");
    gfx_icone((GfxRect){sx + 1.0f, statusY + 3.0f, 20.0f, 20.0f}, "aj_circle-check",
              hubR(NV_C_STATUS_GREEN), hubG(NV_C_STATUS_GREEN), hubB(NV_C_STATUS_GREEN),
              1.0f);
    hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                sx + 30.0f, statusY, sw - 30.0f, NV_C_TEXT_PRIMARY, 1.0f, 0);
  } else if (st == AIOPAIR_ERROR) {
    desc = gHub4Pair.erroTransporte
           ? i18n("A conexão com o servidor caiu no meio.")
           : i18n("Acesso recusado. Confira UUID e senha.");
    gfx_icone((GfxRect){sx + 1.0f, statusY + 3.0f, 20.0f, 20.0f}, "aj_circle-alert",
              hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED),
              1.0f);
    statusH = hub4BlocoTexto(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                             sx + 30.0f, statusY, sw - 30.0f, 26.0f, 2,
                             NV_C_TEXT_PRIMARY, 1.0f);
  } else if (st == AIOPAIR_EXPIRED) {
    desc = i18n("Pareamento expirado. Gere outro QR.");
    gfx_icone((GfxRect){sx + 1.0f, statusY + 3.0f, 20.0f, 20.0f}, "aj_timer-off",
              hubR(NV_C_STATUS_YELLOW), hubG(NV_C_STATUS_YELLOW), hubB(NV_C_STATUS_YELLOW),
              1.0f);
    statusH = hub4BlocoTexto(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                             sx + 30.0f, statusY, sw - 30.0f, 26.0f, 2,
                             NV_C_TEXT_PRIMARY, 1.0f);
  } else {
    desc = i18n("Pareamento indisponível. Tente novamente ou use a TV.");
    gfx_icone((GfxRect){sx + 1.0f, statusY + 3.0f, 20.0f, 20.0f}, "aj_wifi-off",
              hubR(NV_C_STATUS_RED), hubG(NV_C_STATUS_RED), hubB(NV_C_STATUS_RED),
              1.0f);
    statusH = hub4BlocoTexto(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_LABEL_WEIGHT), desc,
                             sx + 30.0f, statusY, sw - 30.0f, 26.0f, 2,
                             NV_C_TEXT_PRIMARY, 1.0f);
  }

  /* Origem esperada (somente domínio curto — NUNCA URL privada ou token!) + contagem. */
  char origCurta[128];
  hubHostCurto(gHub4Pair.origemEsperada[0] ? gHub4Pair.origemEsperada : host,
               origCurta, sizeof origCurta);
  char origLinha[224];
  if (st == AIOPAIR_WAITING && gHub4Pair.restanteS > 0) {
    snprintf(origLinha, sizeof origLinha,
             i18n("Origem esperada · %s · vence em %d:%02d"),
             origCurta, gHub4Pair.restanteS / 60, gHub4Pair.restanteS % 60);
  } else {
    snprintf(origLinha, sizeof origLinha, i18n("Origem esperada · %s"), origCurta);
  }
  float origY = statusY + fmaxf(statusH, 28.0f) + 12.0f;
  hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), origLinha,
              sx, origY, sw, NV_C_GLASS_MUT, 1.0f, 0);

  if (st == AIOPAIR_UNAVAILABLE && gHub4Pair.tentativas >= HUB4_PAIR_MAX_TENTATIVAS) {
    hubTxtBruta(hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                i18n("Indisponível após 3 tentativas."),
                sx, origY + 24.0f, sw, NV_C_GLASS_MUT, 1.0f, 0);
  }

  /* Botões no rodapé do inspetor (G4: foco coerente com as dicas!) */
  float btnY = y + h - 134.0f;
  float btnH = 56.0f;
  float hintY = y + h - 48.0f;

  if (st == AIOPAIR_SYNCED) {
    float bw = hub4PairBotao(2, i18n("Concluir"), "aj_check", ix, btnY, btnH, 1, 1.0f);
    ponteiro_alvo(ix, btnY, bw, btnH, hub4PairPonteiro, hub4PairClick, 0, 0);
    const char *k[] = {"OK"};
    const char *l[] = {"Concluir"};
    plrui_dicas(k, l, 1, ix, hintY, 0, 1.0f);
  } else if (st == AIOPAIR_STARTING) {
    /* HP-01 (G4): Gerar novo QR desabilitado (0.38 alfa); Digitar na TV focado em acento. */
    float bw0 = hub4PairBotao(0, i18n("Gerar novo QR"), "aj_rotate-cw", ix, btnY, btnH, 0, 0.38f);
    float bx1 = ix + bw0 + 16.0f;
    float bw1 = hub4PairBotao(1, i18n("Digitar na TV"), "aj_keyboard", bx1, btnY, btnH, 1, 1.0f);
    ponteiro_alvo(bx1, btnY, bw1, btnH, hub4PairPonteiro, hub4PairClick, 1, 0);
    const char *k[] = {"OK", "Voltar"};
    const char *l[] = {"Digitar na TV", "Fechar"};
    plrui_dicas(k, l, 2, ix, hintY, 0, 1.0f);
  } else {
    int f0 = (gHub4Pair.foco == 0);
    float bw0, bw1;
    if (f0) {
      bw0 = hub4PairBotao(0, i18n("Gerar novo QR"), "aj_rotate-cw", ix, btnY, btnH, 1, 1.0f);
      float bx1 = ix + bw0 + 16.0f;
      bw1 = hub4PairBotao(1, i18n("Digitar na TV"), "aj_keyboard", bx1, btnY, btnH, 0, 1.0f);
      ponteiro_alvo(ix, btnY, bw0, btnH, hub4PairPonteiro, hub4PairClick, 0, 0);
      ponteiro_alvo(bx1, btnY, bw1, btnH, hub4PairPonteiro, hub4PairClick, 1, 0);
      const char *k[] = {"OK", "▶", "Voltar"};
      const char *l[] = {"Gerar novo QR", "Digitar na TV", "Fechar"};
      plrui_dicas(k, l, 3, ix, hintY, 0, 1.0f);
    } else {
      bw0 = hub4PairBotao(0, i18n("Gerar novo QR"), "aj_rotate-cw", ix, btnY, btnH, 0, 1.0f);
      float bx1 = ix + bw0 + 16.0f;
      bw1 = hub4PairBotao(1, i18n("Digitar na TV"), "aj_keyboard", bx1, btnY, btnH, 1, 1.0f);
      ponteiro_alvo(ix, btnY, bw0, btnH, hub4PairPonteiro, hub4PairClick, 0, 0);
      ponteiro_alvo(bx1, btnY, bw1, btnH, hub4PairPonteiro, hub4PairClick, 1, 0);
      const char *k[] = {"OK", "◀", "Voltar"};
      const char *l[] = {"Digitar na TV", "Gerar novo QR", "Fechar"};
      plrui_dicas(k, l, 3, ix, hintY, 0, 1.0f);
    }
  }
}

/* ============================================================================
 * 5. HOOKS DETERMINÍSTICOS PARA NV_SHOT_HOOKS (HT-01..07, HP-01..07, MV-05/07/08)
 * ============================================================================ */

#ifdef NV_SHOT_HOOKS
HUB4_API void hub4ShotPerguntaOverride(float prog, int aberta, int focoBtn) {
  int red = hubReduzido();
  float p = hubMovClamp(prog, 0.0f, 1.0f);
  gHub4Perg.shotOverride = 1;
  gHub4Perg.anim.aberta = aberta ? 1 : 0;
  gHub4Perg.anim.prog = p;
  if (aberta) {
    gHub4Perg.anim.alfa = red ? p : hubMovExpoOut(p);
    gHub4Perg.anim.dy = red ? 0.0f : HUB_MOV_PERGUNTA_DY_PX * (1.0f - gHub4Perg.anim.alfa);
  } else if (p <= 0.0f) {
    gHub4Perg.anim.alfa = 0.0f;
    gHub4Perg.anim.dy = 0.0f;
  } else if (red) {
    gHub4Perg.anim.alfa = p;
    gHub4Perg.anim.dy = 0.0f;
  } else {
    float u = 1.0f - p;
    float e = hubMovCubicExit(u);
    gHub4Perg.anim.alfa = hubMovClamp(1.0f - e, 0.0f, 1.0f);
    gHub4Perg.anim.dy = HUB_MOV_PERGUNTA_DY_PX * e;
  }
  if (focoBtn >= 0 && focoBtn < gHub4Perg.cfg.nBotoes) {
    gHub4Perg.foco = focoBtn;
  }
}

HUB4_API void hub4ShotToastOverride(const char *msg, int comAcao, float animProg) {
  hubToastAnimReset(&gHub4Toast);
  if (msg && msg[0]) {
    hubToastAnimMostrar(&gHub4Toast, msg, comAcao ? 1 : 0, 1u, hubReduzido());
  }
  gHub4ToastShotOverride = 1;
  gHub4ToastShotProg = hubMovClamp(animProg, 0.0f, 1.0f);
}

HUB4_API int hub4ShotTmplPrevia(const AioCommunityItem *item,
                                const char *atualJson, const char *anteriorJson,
                                int abrirConflito, int focoBtn) {
  hub4TmplLiberarBuffersSessao();
  if (!item) return 0;
  gHub4Tmpl.item = *item;
  snprintf(gHub4Tmpl.rascunhoHora, sizeof gHub4Tmpl.rascunhoHora, "21:12");

  const char *src = (atualJson && atualJson[0]) ? atualJson : "{}";
  size_t srcLen = strlen(src);
  size_t antLen = (anteriorJson && anteriorJson[0]) ? strlen(anteriorJson) : 0u;
  size_t tmplLen = strlen(item->configJson);
  if (!item->hasConfig || tmplLen == 0u) {
    hub4TmplAbrirModalBloqueado(item->id[0] ? item->id : item->name, 0);
    hub4ShotPerguntaOverride(1.0f, 1, focoBtn);
    return 0;
  }

  size_t cap = srcLen + tmplLen + 16384u;
  if (cap < 65536u) cap = 65536u;
  gHub4Tmpl.atualCopia = (char *)malloc(srcLen + 1u);
  gHub4Tmpl.candidato = (char *)malloc(cap);
  if (!gHub4Tmpl.atualCopia || !gHub4Tmpl.candidato) {
    hub4TmplLiberarBuffersSessao();
    return 0;
  }
  memcpy(gHub4Tmpl.atualCopia, src, srcLen + 1u);
  gHub4Tmpl.atualCopiaLen = srcLen;
  gHub4Tmpl.candidatoCap = cap;
  if (antLen > 0u) {
    gHub4Tmpl.anteriorCopia = (char *)malloc(antLen + 1u);
    if (gHub4Tmpl.anteriorCopia) {
      memcpy(gHub4Tmpl.anteriorCopia, anteriorJson, antLen + 1u);
      gHub4Tmpl.anteriorCopiaLen = antLen;
    }
  }

  AioJsonErr err = hubTemplatePreparar(
    gHub4Tmpl.atualCopia, gHub4Tmpl.atualCopiaLen,
    gHub4Tmpl.anteriorCopia, gHub4Tmpl.anteriorCopiaLen,
    item->configJson, tmplLen,
    &gHub4Tmpl.previa,
    gHub4Tmpl.candidato, gHub4Tmpl.candidatoCap, &gHub4Tmpl.candidatoLen);
  if (err != AIOJSON_OK || gHub4Tmpl.previa.somenteBloqueados) {
    const char *p = item->id[0] ? item->id : item->name;
    hub4TmplAbrirModalBloqueado(p, err == AIOJSON_OK ? 1 : 0);
    hub4ShotPerguntaOverride(1.0f, 1, focoBtn);
    return 0;
  }
  gHub4Tmpl.ativo = 1;
  if (abrirConflito) hub4TmplAbrirModalConflito(0);
  else hub4TmplAbrirModalPrevia();
  hub4ShotPerguntaOverride(1.0f, 1, focoBtn);
  return 1;
}

/* modo: 0 = HT-04 (Revisar modal), 1 = HT-05 (Conflito servidor modal), 2 = HT-06 (Aplicado + toast) */
HUB4_API void hub4ShotRevisarEstado(int modo, const char *horaAplicado,
                                    const char *horaDesfazer, int minRestantes, int focoBtn) {
  hub4RevisarReset();
  hub4PerguntaReset();
  snprintf(gHub4Rev.aplicadoHora, sizeof gHub4Rev.aplicadoHora, "%s",
           (horaAplicado && horaAplicado[0]) ? horaAplicado : "21:33");
  snprintf(gHub4Rev.desfazerAteHora, sizeof gHub4Rev.desfazerAteHora, "%s",
           (horaDesfazer && horaDesfazer[0]) ? horaDesfazer : "21:48");
  snprintf(gHub4Rev.servidorConflitoHora, sizeof gHub4Rev.servidorConflitoHora, "21:28");
  snprintf(gHub4Rev.rascunhoHora, sizeof gHub4Rev.rascunhoHora, "21:12");
  gHub4Rev.shotMinRestantes = minRestantes;
  if (modo == 0) {
    hub4RevisarAbrirModalAplicar();
    hub4ShotPerguntaOverride(1.0f, 1, focoBtn);
  } else if (modo == 1) {
    editState.hasConflict = 1;
    hub4RevisarAbrirModalConflito();
    hub4ShotPerguntaOverride(1.0f, 1, focoBtn);
  } else {
    gHub4Rev.aplicadoVerificado = 1;
    hub4ShotToastOverride(i18n("Salvo e verificado · Desfazer disponível por 15 min"), 1, 1.0f);
  }
}

HUB4_API void hub4ShotPairDefinir(int pairState, int focoBtn, int restanteS,
                                  int tentativas, int erroTransporte,
                                  const char *origem, float animProg) {
  hub4PairReset();
  gHub4Pair.ativo = 1;
  gHub4Pair.shotOverride = 1;
  gHub4Pair.estado = pairState;
  gHub4Pair.foco = focoBtn;
  gHub4Pair.restanteS = restanteS;
  gHub4Pair.tentativas = tentativas;
  gHub4Pair.erroTransporte = erroTransporte ? 1 : 0;
  snprintf(gHub4Pair.origemEsperada, sizeof gHub4Pair.origemEsperada, "%s",
           (origem && origem[0]) ? origem : (host[0] ? host : "https://aiostreams.elfhosted.com"));
  snprintf(gHub4Pair.apiBaseEsperada, sizeof gHub4Pair.apiBaseEsperada, "%s",
           gHub4Pair.origemEsperada);

  const char *demoQr = "https://pair.example.invalid/aio/#2222222222224222a222222222222222";
  if (pairState == AIOPAIR_WAITING || pairState == AIOPAIR_CHECKING ||
      (pairState == AIOPAIR_ERROR && !erroTransporte)) {
    snprintf(gHub4Pair.qrUrl, sizeof gHub4Pair.qrUrl, "%s", demoQr);
    hub4PairSincronizarQrCache(demoQr);
  } else if (pairState == AIOPAIR_EXPIRED || pairState == AIOPAIR_SYNCED) {
    hub4PairSincronizarQrCache(demoQr);
  }

  float p = hubMovClamp(animProg, 0.0f, 1.0f);
  if (pairState == AIOPAIR_WAITING || pairState == AIOPAIR_CHECKING) {
    hubPairAnimDefinirFase(&gHub4Pair.anim,
                           pairState == AIOPAIR_WAITING ? HUB_PAIR_ANIM_WAITING : HUB_PAIR_ANIM_CHECKING);
    gHub4Pair.anim.pulsoS = p * (HUB_MOV_PAIR_PULSE_MS / 1000.0f);
  } else if (pairState == AIOPAIR_SYNCED) {
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_SYNCED);
    gHub4Pair.anim.syncTempoS = p * 0.60f;
    gHub4Pair.anim.qrAlfa = hubMovClamp(1.0f - (p * 0.60f) / (HUB_MOV_PAIR_QR_OUT_MS / 1000.0f), 0.0f, 1.0f);
    gHub4Pair.anim.checkProg = hubMovClamp((p * 0.60f) / (HUB_MOV_PAIR_CHECK_IN_MS / 1000.0f), 0.0f, 1.0f);
  } else if (pairState == AIOPAIR_EXPIRED) {
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_EXPIRED);
    gHub4Pair.anim.expProg = p;
  } else {
    hubPairAnimDefinirFase(&gHub4Pair.anim, HUB_PAIR_ANIM_IDLE);
  }
}
#endif
