// Read-only AIOStreams inventory. No configuration writes or playback probes.
#ifndef NV_AIOSTREAMS_H
#define NV_AIOSTREAMS_H
#include <stddef.h>
#include "aiojson.h"
#define AIO_MAX 128
#define AIO_CATALOG_MAX 512 // Independent of Home request limits.
#define AIO_DETAIL_MAX 2048
#define AIO_GROUPS 9
#define AIO_ID_PREFIX "com.aiostreams."
#define AIO_CATALOGO 1
#define AIO_STREAM 2
#define AIO_LEGENDA 4
#define AIO_META 8
#define AIO_ADDONS 16
typedef enum { AIO_UNKNOWN, AIO_AVAILABLE, AIO_RESTRICTED, AIO_DISABLED, AIO_FAILED } AioCapability;
typedef struct { char nome[128], id[128], tipo[32]; } AioCatalogo;
typedef struct { char nome[96]; int ativo, legenda; } AioItem;
typedef struct { char nome[192], tipo[24], destino[2048], provedor[96]; int cache, altura, mp4, rank, decisao; unsigned long long identidade; } AioResultado;
typedef struct { char idioma[48], nome[128]; int forcada, sdh; } AioLegenda;
typedef struct { int grupo; char nome[96], valor[256]; } AioRegra;
// Negative values mean unreported; zero is measured. Text is allowlisted.
#define AIO_EVIDENCE_MAX 64
#define AIO_POINTS_MAX 32
typedef enum { AIO_NOTICE_UNKNOWN, AIO_SCRAPE, AIO_REMOVAL, AIO_INCLUDED, AIO_PIPELINE, AIO_FILTER, AIO_PRECOMPUTE, AIO_SERVICE_WRAP, AIO_VARIANTS, AIO_DIGITAL, AIO_SOURCE_ERROR } AioEvidenceKind;
typedef struct { char label[40]; double ms; int count, cached, uncached, unclassified, error, approximate; } AioPoint;
typedef struct {
  char titulo[128], descricao[384], provider[32], service[16];
  int erro, status, streams, approximate, points, pointsOmitted, timeout;
  double elapsedMs;
  AioEvidenceKind kind;
  AioPoint point[AIO_POINTS_MAX];
} AioEvidencia;
typedef enum {
  AIO_USENET_NONE = 0,
  AIO_USENET_BRIDGE_OK = 1,
  AIO_USENET_NO_BRIDGE = 2,
  AIO_USENET_UNCERTAIN = 3
} AioUsenetStatus;

typedef struct {
  int status;
  int indexerCount;
  int bridgeCount;
  int uncertainBridgeCount;
  int unconfiguredBridgeCount;
  int directNntpCount;
  char indexers[128];
  char bridges[96];
  char summary[192];
} AioUsenetDiag;

typedef struct {
  AioCapability manifestAccess, searchAccess, configAccess, analyticsAccess;
  int accessRefused;   // a configuracao recusou a credencial enviada (HTTP 401/403)
  int valida, requerida, configurada, recursos, catalogos, servicos, addons;
  int resultados, links, p2p, playable, regras[8], http[6], ms[6], retry[6];
  int legendas, detalhes, detalhesOmitidos, search, estatisticas, erros, filtrados, searchAtiva, p2pInstancia;
  int proxyEnabled, proxyForced, statusPresetCount, statusServiceCount;
  char limitsResumo[160];
  char versaoInstancia[40], canal[24];
  int evidencias, evidenceOmitted, responseValid;
  int searchEvidencias, searchStats, searchErros, searchEvidenceOmitted;
  AioEvidencia evidencia[AIO_EVIDENCE_MAX];
  AioLegenda legenda[AIO_MAX];
  AioRegra detalhe[AIO_DETAIL_MAX];
  char nome[96], versao[40], host[256], apiBase[1024], configId[256], variant[256], resumo[8][256];
  int parentConfigPresent, variantsPresent;
  char variantSummary[64];
  int regraCache, regraUncached;
  char resolucaoObrigatoria[128], resolucaoExcluida[128], idiomaPreferido[128];
  int catalogTotal, catalogOmitted;
  AioCatalogo catalogo[AIO_CATALOG_MAX];
  AioItem servico[32], addon[AIO_MAX];
  AioResultado resultado[AIO_MAX];
  int configEmbedded;
  AioUsenetDiag usenet;
} AioSnapshot;

#define AIO_MARKETPLACE_MAX 128
#define AIO_PRESET_OPT_MAX 64      // por add-on, ja com os subcampos
#define AIO_PRESET_CHOICES_MAX 256 // por campo; TMDB publica 200 idiomas
#define AIO_CHOICE_VAL 96
#define AIO_CHOICE_ROT 64
// Reservas da instancia inteira. As maiores de hoje tem 90 add-ons, cerca de
// 800 campos e 2.900 escolhas. O que nao couber conta em `omitidas`.
#define AIO_OPT_POOL 2048
#define AIO_CHOICE_POOL 8192
#define AIO_OAUTH_MAX 4
#define AIO_PRESET_SERVICES_MAX 24
#define AIO_PRESET_RESOURCES_MAX 8
#define AIO_PRESET_TYPES_MAX 8
#define AIO_STATUS_SERVICES_MAX 48
#define AIO_SERVICE_CREDENTIALS_MAX 8
#define AIO_REMOTE_CAT_MAX 128
#define AIO_HEALTH_MAX 48

enum {
  AIO_MTYPE_MOVIE  = 1u << 0,
  AIO_MTYPE_SERIES = 1u << 1,
  AIO_MTYPE_ANIME  = 1u << 2
};

typedef struct {
  // `id` de subcampo vem com o caminho ("api.url"), igual ao que se grava.
  char id[96], name[64], description[144], type[24], defaultVal[AIO_CHOICE_VAL];
  char grupo[48]; // nome da secao que contem o subcampo
  char defaultJson[512];
  int secret, required, hasMin, hasMax;
  int hasDefault;
  double minVal, maxVal;
  int custom;           // select-with-custom: aceita valor digitado
  int vazioApaga;       // emptyIsUndefined: lista vazia apaga a chave
  int oauth;            // 1 + indice em AioStatusCatalog.oauthUrl
  int nChoices, choicesOmitidas;
  // Apontam para a reserva do catalogo: valem enquanto ele existir.
  char (*choices)[AIO_CHOICE_VAL];
  char (*choiceLabels)[AIO_CHOICE_ROT];
} AioPresetOption;

typedef struct {
  char type[48], name[64], description[192], category[32];
  char supportedServices[AIO_PRESET_SERVICES_MAX][32];
  int nServices;
  char supportedResources[AIO_PRESET_RESOURCES_MAX][24];
  int nResources;
  int hasSupportedResources;
  char supportedTypes[AIO_PRESET_TYPES_MAX][24];
  int nTypes;
  int hasSupportedTypes;
  unsigned supportedTypesMask;
  AioPresetOption *options; // trecho seguido de AioStatusCatalog.optPool
  int nOptions, optionsOmitidas;
  int builtin, disabled;
  char disabledReason[160];
} AioMarketplacePreset;

enum {
  AIO_PROXY_FIELD_ENABLED = 1u << 0,
  AIO_PROXY_FIELD_ID = 1u << 1,
  AIO_PROXY_FIELD_URL = 1u << 2,
  AIO_PROXY_FIELD_PUBLIC_URL = 1u << 3,
  AIO_PROXY_FIELD_CREDENTIALS = 1u << 4,
  AIO_PROXY_FIELD_PUBLIC_IP = 1u << 5,
  AIO_PROXY_FIELD_PROXIED_SERVICES = 1u << 6,
  AIO_PROXY_FIELD_PROXIED_ADDONS = 1u << 7
};
#define AIO_PROXY_FIELDS_ALL ((1u << 8) - 1u)

typedef struct {
  char id[32], name[48];
  int credCount;
  char credKeys[AIO_SERVICE_CREDENTIALS_MAX][32], credLabels[AIO_SERVICE_CREDENTIALS_MAX][48];
  int credSecret[AIO_SERVICE_CREDENTIALS_MAX];
} AioStatusService;

// Allocate on the heap. Presets are accessed in place through pointers, and
// options/choices point back into this struct: never copy it by value.
typedef struct {
  int loaded;
  char version[40], channel[24];
  int searchApiDisabled, allowP2P, proxyEnabled, proxyForced, defaultProxyEnabled;
  unsigned int proxyForcedFields;
  char forcedProxyId[48], defaultProxyId[48], limitsText[192];
  int maxAddons, maxSizeBytes, maxFilters, maxCatalogs, maxMergedCatalogs, maxMergedCatalogSources;
  AioMarketplacePreset presets[AIO_MARKETPLACE_MAX];
  int nPresets, presetsOmitted;
  AioStatusService services[AIO_STATUS_SERVICES_MAX];
  int nServices;
  int nOpt, nChoice, nOauth;
  char oauthUrl[AIO_OAUTH_MAX][768];
  AioPresetOption optPool[AIO_OPT_POOL];
  char choicePool[AIO_CHOICE_POOL][AIO_CHOICE_VAL];
  char choiceLabelPool[AIO_CHOICE_POOL][AIO_CHOICE_ROT];
} AioStatusCatalog;

typedef struct {
  char id[128], type[32], name[128], addonName[64], originalId[128];
  int enabled, hideable;
} AioRemoteCatalog;

typedef struct {
  int ok, count, omitted;
  AioRemoteCatalog items[AIO_REMOTE_CAT_MAX];
} AioRemoteCatalogList;

typedef struct {
  int ok;
  char name[512], description[1536];
} AioFormatPreview;

typedef struct {
  char name[96], status[24], message[192];
  int ok;
  double elapsedMs;
} AioHealthItem;

typedef struct {
  int ok, passed, failed, count;
  double totalMs;
  AioHealthItem items[AIO_HEALTH_MAX];
  AioUsenetDiag usenet;
} AioHealthResult;

#define AIO_SYNC_RES_MAX 24
#define AIO_VARIANT_RES_MAX 16
#define AIO_COMMUNITY_MAX 24

typedef struct {
  int ok, resolved, count;
  char summary[160];
  char items[AIO_SYNC_RES_MAX][128];
  int nItems;
} AioSyncResolveResult;

typedef struct {
  char name[64], reason[128];
  int matched, enabled;
} AioVariantEvalItem;

typedef struct {
  int ok, count;
  char matchedName[64], summary[160];
  AioVariantEvalItem items[AIO_VARIANT_RES_MAX];
} AioVariantsEvalResult;

typedef struct {
  char id[64], name[96], description[192], version[24], category[32];
  char configJson[2048];
  int hasConfig;
} AioCommunityItem;

typedef struct {
  int ok, count;
  char kind[32];
  AioCommunityItem items[AIO_COMMUNITY_MAX];
} AioCommunityList;

int aio_url(const char *url, char *origem, size_t n);
int aio_autorizacao(const char *manifesto, char *dst, size_t n);
int aio_basic(const char *credentials, char *dst, size_t n);
// Constroi o manifesto instalavel com a credencial opaca devolvida pela instancia.
int aio_manifesto_usuario(const char *api, const char *uuid, const char *json, char *dst, size_t n);
int aio_manifesto(AioSnapshot *s, const char *json);
void aio_configuracao(AioSnapshot *s, const char *json);
void aio_resultados(AioSnapshot *s, const char *json);
void aio_status(AioSnapshot *s, const char *json);
int aio_status_catalog(const char *json, AioStatusCatalog *out);
int aio_parse_catalogs(const char *json, AioRemoteCatalogList *out);
int aio_parse_format_preview(const char *json, AioFormatPreview *out);
int aio_parse_health_test(const char *json, AioHealthResult *out);
int aio_diagnose_usenet(const char *json, AioUsenetDiag *out);
void aio_health_append_usenet(AioHealthResult *out, const char *userDataJson);
void aio_health_append_usenet_diag(AioHealthResult *out, const AioUsenetDiag *diag);
int aio_parse_sync_resolve(const char *json, AioSyncResolveResult *out);
int aio_parse_variants_eval(const char *json, AioVariantsEvalResult *out);
int aio_parse_community_list(const char *json, AioCommunityList *out);
void aio_legendas(AioSnapshot *s, const char *json);
void aio_search(AioSnapshot *s, const char *json);
void aio_capability(AioCapability *capability, int http);
unsigned long long aio_identidade(const char *s);
void aio_evidence(AioSnapshot *s, const char *entry, const char *end, int error, int search);
typedef struct {
  char origin[256];
  char api_base[1024];
  char config_id[256];
  char variant[256];
  int is_alias;
  int is_embedded;
  int has_subpath;
} AioIdentidade;

int aio_api_base(const char *url, char *base, size_t n);
int aio_identidade_url(const char *url, AioIdentidade *out);
int aio_url_mesma_origem(const char *a, const char *b);
int aio_extrair_cookie_sessao(const char *headers, size_t headersLen, char *valueOut, size_t n);
int aio_transporte_permite_edicao(void);
int aio_user_create_body(const char *configJson, const char *password, char **outBody, size_t *outLen);
int aio_session_response_valid(const char *json);
int aio_user_created_info(const char *json, char *uuidOut, size_t nUuid);

typedef struct {
  size_t adicionados, atualizados;
  size_t preservados; // Mesmo valor, ou o template anterior ja tinha esse valor.
  size_t conflitos;   // Mudanca concorrente, remocao local ou tipo incompativel.
  size_t bloqueados;  // Campo/subarvore protegida pela politica de importacao.
} AioTemplateMergeReport;

// Recebe objetos userData e templates JA resolvidos, sem envelopes. anterior
// deve ser a versao confiavel aplicada antes (NULL/0 na primeira aplicacao).
// Preserva os campos fora do template. Percorre objetos existentes e conta
// cada adicao inteira, substituicao inteira ou decisao num campo terminal uma
// vez. Arrays sao atomicos. Substitui apenas valores de mesmo tipo que ainda
// sejam identicos byte a byte ao anterior. Credenciais, servicos, overrides,
// metadados de conta/template e presets existentes ficam sob controle local.
// Em config filha (parentConfig), campos ausentes podem ser herdados e ficam
// protegidos contra adicoes.
// Conflitos devolvem um candidato com as mudancas seguras e os valores locais.
// out pode aliasar atual. O JSON de saida inclui os segredos originais: use
// somente como config. Em erro, out fica intacto e os resultados opcionais
// outLen/report ficam zerados. O temporario usa AIOJSON_DEFAULT_ARENA_CAP.
AioJsonErr aio_template_merge(const char *atual, size_t atualLen,
                              const char *anterior, size_t anteriorLen,
                              const char *templ, size_t templLen,
                              char *out, size_t cap, size_t *outLen,
                              AioTemplateMergeReport *report);

#ifdef NV_SHOT_HOOKS
void aio_shot(const AioSnapshot *s);
#endif
#endif
