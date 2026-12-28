// FAROL #17 — ver farolacao_addon.h.
#include "farolacao_addon.h"
#include "addons.h"
#include "addonstats.h"
#include "farol.h"
#include "faroltexto.h"
#include "idioma.h"
#include "ilha.h"
#include "ilhaacao.h"
extern unsigned addonstats_mediana(const char *nome) __attribute__((weak));
#include <stdio.h>
#include <string.h>

static int aio_bool(const AioJsonNode *obj, const char *key) {
  const AioJsonNode *v = aiojson_obj_get(obj, key);
  int b = 0;
  return v && aiojson_node_bool(v, &b) && b;
}

static int aio_exclusao_cache_global(const AioJsonNode *obj, const char *flag,
                                    const char *const scopes[3]) {
  if (!aio_bool(obj, flag)) return 0;
  for (size_t i = 0; i < 3; i++) {
    const AioJsonNode *v = aiojson_obj_get(obj, scopes[i]);
    if (v && (v->type != AIOJSON_ARRAY || v->u.arr.count)) return 0;
  }
  return 1;
}

static int aio_tipos_sobrepostos(const AioJsonNode *obj) {
  const AioJsonNode *required = aiojson_obj_get(obj, "requiredStreamTypes");
  const AioJsonNode *excluded = aiojson_obj_get(obj, "excludedStreamTypes");
  if (!required || !excluded || required->type != AIOJSON_ARRAY || excluded->type != AIOJSON_ARRAY)
    return 0;
  for (const AioJsonElem *r = required->u.arr.first; r; r = r->next) {
    if (r->val->type != AIOJSON_STRING || !r->val->u.str.len) continue;
    for (const AioJsonElem *e = excluded->u.arr.first; e; e = e->next) {
      if (e->val->type == AIOJSON_STRING && r->val->u.str.len == e->val->u.str.len &&
          !memcmp(r->val->u.str.text, e->val->u.str.text, r->val->u.str.len)) return 1;
    }
  }
  return 0;
}

static int aio_presets_desligados(const AioJsonNode *obj) {
  const AioJsonNode *presets = aiojson_obj_get(obj, "presets");
  if (!presets || presets->type != AIOJSON_ARRAY || !presets->u.arr.count) return 0;
  for (const AioJsonElem *e = presets->u.arr.first; e; e = e->next) {
    const AioJsonNode *enabled = aiojson_obj_get(e->val, "enabled");
    int b;
    if (!enabled || !aiojson_node_bool(enabled, &b) || b) return 0;
  }
  return 1;
}

unsigned int farolacao_addon_aio_diagnosticar(AioJsonErr mergeError,
                                            const AioTemplateMergeReport *report,
                                            const AioJsonNode *userData) {
  if (mergeError != AIOJSON_OK)
    return mergeError == AIOJSON_ERR_LIMIT || mergeError == AIOJSON_ERR_DEPTH ?
           FAAD_AIO_MERGE_LIMITE : FAAD_AIO_MERGE_INVALIDO;
  unsigned int bits = 0;
  if (report) {
    if (report->conflitos) bits |= FAAD_AIO_MERGE_CONFLITO;
    if (report->bloqueados) bits |= FAAD_AIO_MERGE_PROTEGIDO;
  }
  static const char *const scopesCached[] = {
    "excludeCachedFromAddons", "excludeCachedFromServices", "excludeCachedFromStreamTypes"
  };
  static const char *const scopesUncached[] = {
    "excludeUncachedFromAddons", "excludeUncachedFromServices", "excludeUncachedFromStreamTypes"
  };
  if (aio_exclusao_cache_global(userData, "excludeCached", scopesCached) &&
      aio_exclusao_cache_global(userData, "excludeUncached", scopesUncached))
    bits |= FAAD_AIO_CACHE_EXCLUSAO_DUPLA;
  if (aio_tipos_sobrepostos(userData)) bits |= FAAD_AIO_TIPOS_SOBREPOSTOS;
  if (aio_presets_desligados(userData)) bits |= FAAD_AIO_PRESETS_DESLIGADOS;
  return bits;
}

int farolacao_addon_isolar_entre(const char *chave, const char (*fontes)[ADDONSTATS_CHAVE_N], int nFontes) {
  int rc;
  farol_registrar_acao(FAROL_A_ISOLAR_ADDON);
  if (!chave || !*chave) rc = FAAD_INVALIDO;
  else {
    // Teto E ultima fonte conferidos DENTRO da trava de addonstats, junto com a
    // gravacao: dois fios nunca passam do 3 nem deixam zero fontes vivas.
    int r = addonstats_isolar_guarda(chave, FAAD_ISOLA_S, FAAD_TETO_ISOLADOS, fontes, nFontes < 0 ? 0 : nFontes);
    rc = r == 1 ? FAAD_OK : r == -1 ? FAAD_JA_ISOLADO : r == -2 ? FAAD_TETO
       : r == -3 ? FAAD_UNICO : FAAD_INVALIDO;
  }
  if (rc == FAAD_OK) addonstats_isolar_salvar();
  farol_registrar_resultado(FAROL_A_ISOLAR_ADDON, rc == FAAD_OK || rc == FAAD_JA_ISOLADO);
  return rc;
}

_Static_assert(FAAD_FONTES_MAX >= ADDONS_MAX, "cabem todos os add-ons da lista");

int farolacao_addon_isolar(const char *chave) {
  char fontes[FAAD_FONTES_MAX][ADDONSTATS_CHAVE_N];
  int n = addons_fontes_chaves(fontes, FAAD_FONTES_MAX);
  return farolacao_addon_isolar_entre(chave, (const char (*)[ADDONSTATS_CHAVE_N])fontes, n);
}

int farolacao_addon_pode_isolar(void) {
  return addons_lento_isolavel() >= 0 && addons_fontes_vivas_n() > 1 &&
         addonstats_isolados_n() < FAAD_TETO_ISOLADOS;
}

int farolacao_addon_desfazer(const char *chave) {
  int ok = addonstats_desisolar(chave);
  if (ok) addonstats_isolar_salvar();
  return ok;
}

int farolacao_addon_isolado(const char *chave, int *restamS) {
  int s = addonstats_isolado_s(chave);
  if (restamS) *restamS = s;
  return s > 0;
}

int farolacao_addon_isolados_n(void) { return addonstats_isolados_n(); }

int farolacao_addon_pedido(int acaoFarol) {
  int p;
  switch (acaoFarol) {
    case FAROL_A_ABRIR_FONTES:      p = FAAD_PEDIU_FONTES; break;
    case FAROL_A_ABRIR_DEBRID:
    case FAROL_A_RECONECTAR_DEBRID: p = FAAD_PEDIU_DEBRID; break;
    default: return FAAD_PEDIU_NADA;
  }
  farol_registrar_acao(acaoFarol);
  return p;
}

void farolacao_addon_resultado(int acaoFarol, int ok) {
  if (acaoFarol == FAROL_A_ABRIR_FONTES || acaoFarol == FAROL_A_ABRIR_DEBRID ||
      acaoFarol == FAROL_A_RECONECTAR_DEBRID)
    farol_registrar_resultado(acaoFarol, ok);
}

typedef struct { char chave[48]; } CtxDesfazer;

static void ilhaDesfazer(const void *ctx) {
  farolacao_addon_desfazer(((const CtxDesfazer *)ctx)->chave);
}

int farolacao_addon_isolar_lento(void) {
  char chave[32];
  int i = addons_lento_isolavel();
  if (i < 0 || !addons_chave_estatistica(i, chave)) return FAAD_NENHUM;
  int rc = farolacao_addon_isolar(chave);
  if (rc == FAAD_OK) {
    CtxDesfazer c;
    IlhaAcao a;
    memset(&c, 0, sizeof c);
    snprintf(c.chave, sizeof c.chave, "%s", chave);
    memset(&a, 0, sizeof a);
    a.frase = i18n(FT_ADDON_ISOLADO);
    a.titulo = addons_nome(i);
    a.onde = i18n(FT_ADDON_DE_LADO);
    a.tipo = ILHA_OK;
    a.icone = "aj_sparkles"; a.ladrilho = "aj_puzzle";
    a.cab = i18n("Add-on lento ficou de fora");
    unsigned ms = addonstats_mediana ? addonstats_mediana(chave) : 0;
    char demora[96];
    if (ms > 0) {
      snprintf(demora, sizeof demora, i18n("Demorou %u,%u s para responder"), (ms + 50) / 1000, (ms + 50) % 1000 / 100);
      a.linha = demora;
    }
    a.desfazer = ilhaDesfazer;
    a.ctx = &c; a.ctxN = sizeof c;
    ilhaacao_feita(&a);
  }
  return rc;
}
