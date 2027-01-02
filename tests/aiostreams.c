// Offline contract: private paths never become display text; root fields only.
#include "aiostreams.h"
#include "streams.h"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void assertNoDiagSecret(const AioUsenetDiag *d, const char *needle) {
  assert(d && needle && *needle);
  assert(!strstr(d->indexers, needle));
  assert(!strstr(d->bridges, needle));
  assert(!strstr(d->summary, needle));
}

int main(void) {
  static AioSnapshot s;
  char out[4096], auth[4096];
  const char *servidor = "https://example.invalid/sub";
  const char *instalacao = "{\"success\":true,\"data\":{\"userData\":{\"encryptedPassword\":\"ignorar\"},\"encryptedPassword\":\"abc.123-_=\"}}";
  assert(aio_manifesto_usuario(servidor, "um-uuid", instalacao, out, sizeof out));
  assert(!strcmp(out, "https://example.invalid/sub/stremio/um-uuid/abc.123-_=/manifest.json"));
  assert(!aio_manifesto_usuario(servidor, "um-uuid", instalacao, out, 12) && !out[0]);
  assert(!aio_manifesto_usuario(servidor, "../", instalacao, out, sizeof out));
  assert(!aio_manifesto_usuario("http://example.invalid", "um-uuid", instalacao, out, sizeof out));
  assert(!aio_manifesto_usuario(servidor, "um-uuid", NULL, out, sizeof out));
  assert(!aio_manifesto_usuario(servidor, "um-uuid", "{\"success\":true,\"data\":{\"userData\":{\"encryptedPassword\":\"ignorar\"}}}", out, sizeof out));
  assert(!aio_manifesto_usuario(servidor, "um-uuid", "{\"success\":true,\"data\":{\"userData\":{},\"encryptedPassword\":\"..\"}}", out, sizeof out));
  assert(!aio_manifesto_usuario(servidor, "um-uuid", "{\"success\":true,\"data\":{\"userData\":{},\"encryptedPassword\":\"x/y\"}}", out, sizeof out));
  assert(!aio_manifesto_usuario(servidor, "um-uuid", "{\"success\":false,\"data\":{\"userData\":{},\"encryptedPassword\":\"abc\"}}", out, sizeof out));
  assert(aio_url("https://host.test/stremio/uuid/token/manifest.json?secret=yes", out, sizeof out));
  assert(!strcmp(out, "https://host.test"));
  assert(!aio_url("https://user:password@host.test/manifest.json", out, sizeof out));
  assert(!aio_url("file:///tmp/manifest.json", out, sizeof out));
  assert(!aio_url("https://host.test/\nsecret", out, sizeof out));
  assert(aio_autorizacao("https://host.test/stremio/uuid/token/manifest.json", auth, sizeof auth));
  assert(!strcmp(auth, "Authorization: Basic dXVpZDp0b2tlbg=="));
  assert(!aio_autorizacao("https://host.test/stremio/alias/manifest.json", auth, sizeof auth));
  assert(aio_manifesto(&s, "{\"catalogs\":[{\"extra\":[{\"name\":\"search\"}],\"id\":\"popular\",\"type\":\"movie\",\"name\":\"Cinema\"}],\"id\":\"aiostreams.test\",\"name\":\"AIOStreams\",\"resources\":[\"catalog\",{\"name\":\"stream\"},\"subtitles\"],\"behaviorHints\":{\"configurationRequired\":false}}"));
  assert(s.catalogos == 1 && !strcmp(s.catalogo[0].nome, "Cinema"));
  assert(s.recursos == (AIO_CATALOGO | AIO_STREAM | AIO_LEGENDA));
  assert(aio_manifesto(&s, "{\"id\":\"com.aiostreams.viren070.user\",\"name\":\"My custom name\",\"resources\":[]}"));
  assert(!aio_manifesto(&s, "{\"id\":\"not-aiostreams\",\"name\":\"Other\"}"));
  assert(!aio_manifesto(&s, "{\"id\":\"aiostreams\",\"behaviorHints\":{\"configurationRequired\":true}}"));
  assert(!aio_manifesto(&s, "not json"));
  assert(!aio_manifesto(&s, "{\"id\":\"aiostreams\""));
  assert(!aio_manifesto(&s, "{\"id\":\"aiostreams\"} trailing"));
  aio_configuracao(&s, "{\"data\":{\"userData\":{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"apiKey\":\"SECRET\"}],\"presets\":[{\"type\":\"torrentio\",\"options\":{\"name\":\"SECRET\"},\"name\":\"Torrentio\",\"enabled\":true}],\"excludedResolutions\":[\"2160p\"],\"sortCriteria\":{\"global\":[{\"key\":\"cached\"}]},\"unknownFuture\":{\"apiKey\":\"SECRET\"}}}}" );
  assert(s.configurada && s.servicos == 1 && s.addons == 1);
  assert(!strcmp(s.servico[0].nome, "torbox"));
  assert(!strcmp(s.addon[0].nome, "torrentio"));
  assert(s.regras[0] == 1);
  assert(!strcmp(s.resumo[0], "2160p"));
  assert(!strcmp(s.resumo[5], "cached"));
  assert(!strstr((char *)&s, "SECRET"));
  aio_resultados(&s, "{\"streams\":[{\"name\":\"Video\",\"url\":\"https://media.test/secret\"},{\"name\":\"External\",\"externalUrl\":\"https://external.test/private\"},{\"infoHash\":\"abcdef\"},{\"nzbUrl\":\"https://nzb.test/file\"}]}" );
  assert(s.resultados == 4 && s.links == 2 && s.p2p == 1);
  assert(!strcmp(s.resultado[0].tipo, "HTTP"));
  assert(!strcmp(s.resultado[1].tipo, "Externo"));
  assert(!strcmp(s.resultado[2].tipo, "P2P"));
  assert(s.resultado[0].cache == -1);
  assert(!strstr(s.resultado[0].nome, "secret"));
  aio_resultados(&s,"{\"streams\":[{\"name\":\"Mixed\",\"url\":\"https://media.test/v\",\"externalUrl\":\"https://outside.test/private\"}]}");
  assert(s.links==1 && !strcmp(s.resultado[0].tipo,"Externo"));
  assert(!strcmp(s.resultado[0].destino,"https://outside.test/private"));
  aio_resultados(&s,"{\"streams\":[{\"url\":\"https://media.test/v\",\"streamData\":{\"service\":{\"cached\":false},\"parsedFile\":{\"resolution\":\"2160p\"}}}]}");
  assert(s.resultado[0].cache==0 && s.resultado[0].altura==2160);
  aio_status(&s,"{\"data\":{\"version\":\"2.36.0\",\"channel\":\"stable\",\"settings\":{\"searchApiDisabled\":false}}}");
  assert(s.searchAtiva && !strcmp(s.versaoInstancia,"2.36.0"));
  aio_search(&s,"{\"success\":true,\"data\":{\"statistics\":[{},{}],\"errors\":[{}],\"filtered\":3}}");
  assert(s.search && s.estatisticas==2 && s.erros==1 && s.filtrados==3);
  aio_search(&s,"{\"success\":true,\"data\":{\"statistics\":[{\"title\":\"Addon timing\",\"description\":\"https://private.test/token\"}],\"errors\":[{\"title\":\"Timeout\",\"description\":\"12 s\"}]}}");
  assert(s.evidencias==2 && !strcmp(s.evidencia[0].titulo,"Unrecognized evidence") && !s.evidencia[0].descricao[0] && s.evidencia[1].erro);
  aio_legendas(&s,"{\"subtitles\":[{\"lang\":\"por\",\"forced\":true,\"sdh\":false},{\"lang\":\"eng\"}]}");
  assert(s.legendas==2 && s.legenda[0].forcada==1 && s.legenda[0].sdh==0 && s.legenda[1].forcada==-1);
  aio_configuracao(&s,"{\"data\":{\"userData\":{\"requiredResolutions\":[\"1080p\"],\"includedResolutions\":[\"2160p\"],\"excludedResolutions\":[\"720p\"],\"bitrate\":{\"global\":{\"series\":[0,20]}},\"proxy\":{\"enabled\":true,\"credentials\":\"SECRET\",\"url\":\"https://private.test/SECRET\"},\"appliedTemplates\":[{\"id\":\"cinema\",\"version\":\"1\"}]}}}");
  assert(s.detalhes>=7);
  for(int i=0;i<s.detalhes;i++) assert(!strstr(s.detalhe[i].valor,"SECRET"));
  aio_configuracao(&s,"{\"data\":{\"userData\":null}}");
  assert(!s.configurada && !s.detalhes);
  aio_resultados(&s,"{\"streams\":[{\"url\":\"https://media.test/v\",\"streamData\":{\"cached\":true,\"service\":{\"cached\":false}}}]}");
  assert(s.resultado[0].cache==1);
  aio_legendas(&s,"{\"subtitles\":[{\"lang\":\"por\",\"label\":\"Portuguese SDH\",\"hearingImpaired\":true}]}");
  assert(s.legenda[0].sdh==1 && !strcmp(s.legenda[0].nome,"Portuguese SDH"));
  aio_configuracao(&s,"{\"data\":{\"userData\":{\"requiredEncodes\":[\"HEVC\"],\"resultLimits\":{\"global\":20,\"addon\":5},\"sortCriteria\":{\"global\":[{\"key\":\"size\",\"direction\":\"desc\"}]},\"formatter\":{\"id\":\"custom\",\"definitions\":{\"custom\":{\"name\":\"SECRET\"}}}}}}");
  assert(s.detalhes>=6 && strstr(s.resumo[5],"desc"));
  for(int i=0;i<s.detalhes;i++) assert(!strstr(s.detalhe[i].valor,"SECRET"));
  // Full public API envelope, synthetic values only. Exercise fields beyond the old 128-row cutoff.
  FILE *fixture=fopen("tests/fixtures/aiostreams-full.json","rb"); assert(fixture);
  char full[65536]; size_t bytes=fread(full,1,sizeof full-1,fixture); fclose(fixture); full[bytes]=0;
  aio_configuracao(&s,full);
  const char *sections[]={"requiredResolutions","includedQualities","excludedVisualTags","preferredAudioTags",
    "preferredLanguages","requiredSubtitles","size.resolution.576p.movies","size.resolution.Unknown.series",
    "bitrate.useMetadataRuntime","requiredSeederRange","excludeAgeRange","excludeCachedFromServices",
    "preferredRegexPatterns","requiredKeywords","rankedStreamExpressions","sortCriteria.cachedAnime",
    "services","presets","formatter.definitions.saved","resultLimits.mode","proxy.proxiedServices",
    "appliedTemplates","digitalReleaseFilter","titleMatching","deduplicator","catalogModifications",
    "autoPlay","failover","precacheSelector","linkedAccounts"};
  for(size_t k=0;k<sizeof sections/sizeof *sections;k++) {
    int found=0;
    for(int i=0;i<s.detalhes;i++) if(!strncmp(s.detalhe[i].nome,sections[k],strlen(sections[k]))) found=1;
    if(!found) fprintf(stderr,"missing section: %s\n",sections[k]);
    assert(found);
  }
  assert(s.detalhes>128 && s.servicos==2 && s.addons==4);
  int lastLanguage=0,regex=0,direction=0;
  for(int i=0;i<s.detalhes;i++) {
    if(strstr(s.detalhe[i].nome,"preferredLanguages") && strstr(s.detalhe[i].valor,"Czech")) lastLanguage=1;
    if(strstr(s.detalhe[i].nome,"RegexPatterns") && strstr(s.detalhe[i].valor,"(?i)")) regex=1;
    if(strstr(s.detalhe[i].nome,"sortCriteria") && strstr(s.detalhe[i].valor,"asc")) direction=1;
  }
  assert(lastLanguage && regex && direction && !s.detalhesOmitidos);
  aio_configuracao(&s,"{\"success\":true,\"data\":{\"userData\":{\"uuid\":\"PRIVATE\",\"encryptedPassword\":\"PRIVATE\",\"services\":[{\"id\":\"torbox\",\"credentials\":{\"apiKey\":\"PRIVATE\"}}],\"presets\":[{\"type\":\"custom\",\"enabled\":true,\"options\":{\"arbitraryKey\":\"PRIVATE\",\"url\":\"PRIVATE\"}}],\"proxy\":{\"credentials\":\"PRIVATE\",\"publicUrl\":\"PRIVATE\"}}}}");
  for(int i=0;i<s.detalhes;i++) assert(!strstr(s.detalhe[i].valor,"PRIVATE"));
  // Jellyfin locks can contain PINs or password hashes, including persona locks.
  aio_configuracao(&s,"{\"data\":{\"userData\":{\"jellyfin\":{\"primary\":{\"lock\":\"7391\"},\"personas\":[{\"lock\":\"$2b$12$synthetic-hash\"}]}}}}");
  int locks=0;
  for(int i=0;i<s.detalhes;i++) {
    assert(!strstr(s.detalhe[i].valor,"7391") && !strstr(s.detalhe[i].valor,"synthetic-hash"));
    if(strstr(s.detalhe[i].nome,".lock")) { assert(!strcmp(s.detalhe[i].valor,"hidden")); locks++; }
  }
  assert(locks==2);
  // Variant scripts are opaque payloads and can embed credentials in arbitrary code.
  aio_configuracao(&s,"{\"data\":{\"userData\":{\"variants\":[{\"name\":\"Cinema\",\"enabled\":true,\"script\":\"set jellyfin.primary.lock = \\\"7391\\\"\"}]}}}");
  int scripts=0;
  for(int i=0;i<s.detalhes;i++) {
    assert(!strstr(s.detalhe[i].valor,"7391") && !strstr(s.detalhe[i].valor,"set jellyfin"));
    if(!strcmp(s.detalhe[i].nome,"variants[1].script")) {
      assert(!strcmp(s.detalhe[i].valor,"hidden")); scripts++;
    }
  }
  assert(scripts==1 && s.detalhes==3);
  aio_configuracao(&s,"{\"success\":false,\"data\":{\"userData\":{\"preferredLanguages\":[\"stale\"]}}}");
  assert(!s.configurada && !s.detalhes && !s.resumo[2][0]);
  // Capacity ceiling must be explicit, never silently lose late fields.
  char many[65536]="{\"data\":{\"userData\":{\"requiredKeywords\":[";
  for(int i=0;i<2200;i++) strcat(many,i?",\"sample\"":"\"sample\"");
  strcat(many,"]}}}"); aio_configuracao(&s,many);
  assert(s.detalhes==AIO_DETAIL_MAX && s.detalhesOmitidos==2200-AIO_DETAIL_MAX);
  Stream *playable=NULL;
  assert(stream_extrair("{\"streams\":[{\"externalUrl\":\"https://external.test/page\"},{\"url\":\"https://media.test/video.mp4\"}]}","AIOStreams",&playable)==1);
  free(playable);
  // Reverse-proxy subpath & variant manifest auth + search/stream evidence preservation.
  assert(aio_autorizacao("https://host.test/proxy/sub/stremio/uuid/token/v/fast/manifest.json", auth, sizeof auth));
  assert(!strcmp(auth, "Authorization: Basic dXVpZDp0b2tlbg=="));
  AioIdentidade id={0};
  assert(aio_identidade_url("https://host.test/proxy/sub/stremio/uuid/token/v/fast/manifest.json", &id));
  assert(id.has_subpath && !strcmp(id.origin, "https://host.test") && !strcmp(id.api_base, "https://host.test/proxy/sub"));
  assert(!strcmp(id.config_id, "uuid") && !strcmp(id.variant, "fast"));
  memset(&s, 0, sizeof s);
  aio_search(&s, "{\"success\":true,\"data\":{\"statistics\":[{\"title\":\"Torrentio\",\"description\":\"5 filtered\"}],\"errors\":[{\"title\":\"Comet\",\"description\":\"timeout\"}],\"filtered\":2}}");
  assert(s.search && s.searchEvidencias == 2 && s.evidencias == 2);
  aio_resultados(&s, "{\"streams\":[{\"name\":\"4K\",\"url\":\"https://media.test/v\"}]}");
  assert(s.resultados == 1 && s.search && s.evidencias >= 2 && s.searchEvidencias == 2 && s.estatisticas == 1 && s.erros == 1);
  // Wave 4 parsers: status marketplace presets/limits/proxy, POST /catalogs, POST /format, POST /health-checks/test.
  const char *stJson =
    "{\"success\":true,\"data\":{\"version\":\"2.38.1\",\"channel\":\"stable\","
    "\"settings\":{\"searchApiDisabled\":false,\"allowP2P\":true,\"proxy\":{\"enabled\":true,\"forced\":true,\"id\":\"mediaflow\"}},"
    "\"limits\":{\"maxAddons\":15,\"maxCatalogs\":50,\"maxFilters\":25},"
    "\"presets\":[{\"type\":\"torrentio\",\"name\":\"Torrentio\",\"description\":\"Streams from Torrentio\","
    "\"supportedServices\":[\"torbox\",\"realdebrid\"],\"supportedResources\":[\"stream\",\"catalog\"],"
    "\"options\":[{\"id\":\"timeout\",\"name\":\"Timeout\",\"type\":\"number\",\"default\":10000,\"constraints\":{\"min\":1000,\"max\":30000}},"
    "{\"id\":\"apiKey\",\"name\":\"Key\",\"type\":\"password\",\"default\":\"NEVER_SHOW\",\"secret\":true},"
    "{\"id\":\"sort\",\"name\":\"Sort\",\"type\":\"select\",\"options\":[{\"value\":\"quality\"},\"seeders\"]}]}],"
    "\"services\":[{\"id\":\"torbox\",\"name\":\"TorBox\",\"credentials\":[{\"id\":\"apiKey\",\"name\":\"API Key\",\"type\":\"password\",\"secret\":true}]}]}}";
  aio_status(&s, stJson);
  assert(s.proxyEnabled == 1 && s.proxyForced == 1 && s.statusPresetCount == 1 && s.statusServiceCount == 1);
  AioStatusCatalog *sc = calloc(1, sizeof *sc); assert(sc);
  assert(aio_status_catalog(stJson, sc) && sc->loaded && sc->nPresets == 1 && sc->nServices == 1);
  assert(!strcmp(sc->presets[0].type, "torrentio") && sc->presets[0].nOptions == 3);
  assert(sc->presets[0].options[1].secret && !sc->presets[0].options[1].defaultVal[0]);
  assert(sc->presets[0].options[2].nChoices == 2 && !strcmp(sc->presets[0].options[2].choices[0], "quality"));
  assert(sc->maxAddons == 15 && sc->proxyForced == 1 && !strcmp(sc->forcedProxyId, "mediaflow"));
  free(sc);
  const char *nntpStatus =
    "{\"success\":true,\"data\":{\"services\":{\"stremio_nntp\":{\"id\":\"stremio_nntp\",\"name\":\"Stremio NNTP\","
    "\"credentials\":[{\"id\":\"note\",\"name\":\"\",\"type\":\"alert\"},"
    "{\"id\":\"servers\",\"name\":\"NNTP Servers\",\"type\":\"custom-nntp-servers\",\"required\":true}]}}}}";
  AioStatusCatalog *nntpCatalog = calloc(1, sizeof *nntpCatalog); assert(nntpCatalog);
  assert(aio_status_catalog(nntpStatus, nntpCatalog) && nntpCatalog->loaded);
  assert(nntpCatalog->nServices == 1 && !strcmp(nntpCatalog->services[0].id, "stremio_nntp"));
  assert(nntpCatalog->services[0].credCount == 2 && !strcmp(nntpCatalog->services[0].credKeys[1], "servers"));
  free(nntpCatalog);
  const char *keyOnlyStatus = "{\"success\":true,\"data\":{\"services\":{\"stremio_nntp\":{}}}}";
  AioStatusCatalog *keyOnlyCatalog = calloc(1, sizeof *keyOnlyCatalog); assert(keyOnlyCatalog);
  assert(aio_status_catalog(keyOnlyStatus, keyOnlyCatalog) && keyOnlyCatalog->nServices == 1);
  assert(!strcmp(keyOnlyCatalog->services[0].id, "stremio_nntp"));
  free(keyOnlyCatalog);
  const char *truncatedIdsStatus =
    "{\"success\":true,\"data\":{\"services\":{"
    "\"stremio_nntp_catalog_key_that_is_too_long\":{},"
    "\"torbox\":{\"id\":\"torbox_identifier_that_is_too_long_for_service_id\"}}}}";
  AioStatusCatalog *truncatedIdsCatalog = calloc(1, sizeof *truncatedIdsCatalog); assert(truncatedIdsCatalog);
  assert(aio_status_catalog(truncatedIdsStatus, truncatedIdsCatalog) && truncatedIdsCatalog->nServices == 0);
  free(truncatedIdsCatalog);
  // v2.38.1 puts the catalog under data.settings; the root services list is an inert account-data decoy.
  const char *statusV2381 =
    "{\"success\":true,\"data\":{\"version\":\"2.38.1\",\"tag\":\"v2.38.1\",\"channel\":\"stable\","
    "\"commit\":\"synthetic\",\"buildTime\":\"2026-12-05T00:00:00Z\",\"commitTime\":\"2026-12-04T00:00:00Z\",\"users\":null,"
    "\"services\":[{\"id\":\"account-only\",\"enabled\":true,\"credentials\":{\"apiKey\":\"INERT_ACCOUNT_CREDENTIAL\"}}],"
    "\"settings\":{\"addonName\":\"Synthetic\",\"alternateDesign\":false,\"protected\":false,"
    "\"community\":{\"formatters\":\"off\",\"templates\":\"off\",\"minAccountAge\":0},"
    "\"oidc\":{\"enabled\":false,\"buttonLabel\":\"Synthetic\",\"autoRedirect\":false,\"localLoginEnabled\":true},"
    "\"regexAccess\":{\"level\":\"none\",\"patterns\":[],\"urls\":[]},\"selSyncAccess\":{\"level\":\"all\",\"trustedUrls\":[]},"
    "\"variants\":{\"access\":\"none\",\"max\":0,\"maxWork\":0},"
    "\"healthChecks\":{\"access\":\"none\",\"max\":0,\"minTtl\":0,\"maxTimeout\":0,\"maxBytes\":0},"
    "\"loggingSensitiveInfo\":false,\"searchApiDisabled\":false,\"nabApiDisabled\":false,\"seanimeExtensionVersion\":null,"
    "\"metadata\":{\"tmdb\":{\"accessToken\":false,\"apiKey\":false},\"tvdb\":{\"apiKey\":false}},"
    "\"remuxdb\":{\"enabled\":false},\"analyticsEnabled\":false,\"userAnalyticsEnabled\":false,\"configSessionsEnabled\":false,"
    "\"forced\":{\"proxy\":{\"enabled\":true,\"id\":\"inert-forced\",\"url\":\"INERT_ENCRYPTED_URL\",\"publicUrl\":null,\"publicIp\":null,"
    "\"credentials\":\"INERT_ENCRYPTED_CREDENTIALS\",\"disableProxiedAddons\":false,\"proxiedServices\":[\"stremio_nntp\"]}},"
    "\"defaults\":{\"proxy\":{\"enabled\":false,\"id\":\"inert-default\",\"url\":null,\"publicUrl\":null,\"publicIp\":null,\"credentials\":null,\"proxiedServices\":null},\"timeout\":null},"
    "\"presets\":[{\"ID\":\"preset-inert\",\"NAME\":\"Synthetic preset\",\"DESCRIPTION\":\"Inert preset metadata\","
    "\"DISABLED\":{\"reason\":\"Inert fixture\",\"disabled\":true,\"removed\":false},"
    "\"SUPPORTED_RESOURCES\":[\"stream\"],\"SUPPORTED_STREAM_TYPES\":[],\"SUPPORTED_SERVICES\":[\"stremio_nntp\"],"
    "\"OPTIONS\":[{\"id\":\"example\",\"name\":\"Example\",\"description\":\"Inert option\",\"type\":\"string\",\"default\":\"inert-default\"}],"
    "\"BUILTIN\":true,\"CATEGORY\":\"streams\"}],"
    "\"services\":{\"stremio_nntp\":{\"id\":\"stremio_nntp\",\"name\":\"Stremio NNTP\",\"shortName\":\"SN\",\"knownNames\":[],\"signUpText\":\"\","
    "\"credentials\":[{\"id\":\"note\",\"name\":\"Note\",\"description\":\"Inert note\",\"type\":\"alert\"},"
    "{\"id\":\"servers\",\"name\":\"NNTP Servers\",\"description\":\"Inert server schema\",\"type\":\"custom-nntp-servers\",\"required\":true}]}},"
    "\"limits\":{\"maxMergedCatalogSources\":7,\"maxStreamExpressions\":8,\"maxStreamExpressionsTotalCharacters\":1024,"
    "\"maxAddons\":12,\"maxFailoverAttempts\":2,\"maxParallelAttempts\":3,\"maxBackgroundPings\":4,\"maxLinkedAccounts\":5}}}}";
  memset(&s, 0, sizeof s);
  aio_status(&s, statusV2381);
  assert(s.statusPresetCount == 1 && s.statusServiceCount == 1 && s.proxyEnabled == 1 && s.proxyForced == 1);
  AioStatusCatalog *baseline = calloc(1, sizeof *baseline); assert(baseline);
  assert(aio_status_catalog(statusV2381, baseline) && baseline->loaded);
  assert(!strcmp(baseline->version, "2.38.1") && !strcmp(baseline->channel, "stable"));
  assert(baseline->nPresets == 1 && baseline->nServices == 1 && !strcmp(baseline->services[0].id, "stremio_nntp"));
  assert(!strcmp(baseline->presets[0].type, "preset-inert") && !strcmp(baseline->presets[0].name, "Synthetic preset"));
  assert(!strcmp(baseline->presets[0].category, "streams") && baseline->presets[0].builtin && baseline->presets[0].disabled);
  assert(baseline->presets[0].nServices == 1 && !strcmp(baseline->presets[0].supportedServices[0], "stremio_nntp"));
  assert(baseline->presets[0].nResources == 1 && !strcmp(baseline->presets[0].supportedResources[0], "stream"));
  assert(baseline->presets[0].nOptions == 1 && !strcmp(baseline->presets[0].options[0].id, "example"));
  assert(!strcmp(baseline->presets[0].options[0].defaultVal, "inert-default"));
  assert(baseline->maxAddons == 12 && baseline->maxMergedCatalogSources == 7);
  assert(baseline->proxyForced == 1 && baseline->proxyEnabled == 1 && baseline->defaultProxyEnabled == 0);
  assert(!strcmp(baseline->forcedProxyId, "inert-forced") && !strcmp(baseline->defaultProxyId, "inert-default"));
  assert(baseline->proxyForcedFields == (AIO_PROXY_FIELD_ENABLED | AIO_PROXY_FIELD_ID | AIO_PROXY_FIELD_URL |
    AIO_PROXY_FIELD_CREDENTIALS | AIO_PROXY_FIELD_PROXIED_SERVICES));
  assert(!strcmp(baseline->services[0].credKeys[1], "servers"));
  free(baseline);
  const char *proxyAllNull =
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"enabled\":null,\"id\":null,\"url\":null,"
    "\"publicUrl\":null,\"publicIp\":null,\"credentials\":null,\"disableProxiedAddons\":false,\"proxiedServices\":null}},"
    "\"defaults\":{\"proxy\":{\"enabled\":null,\"id\":null,\"url\":null,\"publicUrl\":null,"
    "\"publicIp\":null,\"credentials\":null,\"proxiedServices\":null}}}}}";
  AioStatusCatalog *proxyCatalog = calloc(1, sizeof *proxyCatalog); assert(proxyCatalog);
  assert(aio_status_catalog(proxyAllNull, proxyCatalog) && proxyCatalog->loaded);
  assert(proxyCatalog->proxyEnabled == -1 && proxyCatalog->proxyForced == -1 && proxyCatalog->proxyForcedFields == 0);
  free(proxyCatalog);
  const char *proxyEmptyServices =
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"enabled\":null,\"id\":null,\"url\":null,"
    "\"publicUrl\":null,\"publicIp\":null,\"credentials\":null,\"disableProxiedAddons\":false,\"proxiedServices\":[]}}}}}";
  proxyCatalog = calloc(1, sizeof *proxyCatalog); assert(proxyCatalog);
  assert(aio_status_catalog(proxyEmptyServices, proxyCatalog) && proxyCatalog->loaded);
  assert(proxyCatalog->proxyForcedFields == AIO_PROXY_FIELD_PROXIED_SERVICES);
  free(proxyCatalog);
  const char *proxyOverrides =
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"enabled\":false,\"url\":\"INERT_FORCED_URL\","
    "\"id\":null,\"publicUrl\":null,\"publicIp\":null,\"credentials\":null,\"disableProxiedAddons\":false,\"proxiedServices\":null}},"
    "\"defaults\":{\"proxy\":{\"enabled\":true,\"id\":\"inert-default\"}}}}}";
  proxyCatalog = calloc(1, sizeof *proxyCatalog); assert(proxyCatalog);
  assert(aio_status_catalog(proxyOverrides, proxyCatalog) && proxyCatalog->loaded);
  assert(proxyCatalog->proxyEnabled == 0 && proxyCatalog->proxyForced == 0 && proxyCatalog->defaultProxyEnabled == 1);
  assert(proxyCatalog->proxyForcedFields == (AIO_PROXY_FIELD_ENABLED | AIO_PROXY_FIELD_URL));
  assert(!proxyCatalog->forcedProxyId[0] && !strcmp(proxyCatalog->defaultProxyId, "inert-default"));
  free(proxyCatalog);
  const char *proxyUrlOnly =
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"enabled\":null,\"id\":null,\"url\":\"INERT_FORCED_URL\","
    "\"publicUrl\":null,\"publicIp\":null,\"credentials\":null,\"disableProxiedAddons\":false,\"proxiedServices\":null}},"
    "\"defaults\":{\"proxy\":{\"enabled\":true}}}}}";
  proxyCatalog = calloc(1, sizeof *proxyCatalog); assert(proxyCatalog);
  assert(aio_status_catalog(proxyUrlOnly, proxyCatalog) && proxyCatalog->loaded);
  assert(proxyCatalog->proxyEnabled == 1 && proxyCatalog->proxyForcedFields == AIO_PROXY_FIELD_URL);
  assert(!proxyCatalog->forcedProxyId[0] && !proxyCatalog->defaultProxyId[0]);
  free(proxyCatalog);
  const char *proxyAddonsDisabled =
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"disableProxiedAddons\":true}}}}}";
  proxyCatalog = calloc(1, sizeof *proxyCatalog); assert(proxyCatalog);
  assert(aio_status_catalog(proxyAddonsDisabled, proxyCatalog) && proxyCatalog->loaded);
  assert(proxyCatalog->proxyForcedFields == AIO_PROXY_FIELD_PROXIED_ADDONS);
  free(proxyCatalog);
  const char *proxyAddonsAllowed =
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"disableProxiedAddons\":false}}}}}";
  proxyCatalog = calloc(1, sizeof *proxyCatalog); assert(proxyCatalog);
  assert(aio_status_catalog(proxyAddonsAllowed, proxyCatalog) && proxyCatalog->loaded);
  assert(proxyCatalog->proxyForcedFields == 0);
  free(proxyCatalog);
  // The status contract keeps large catalogs on the heap while honoring every
  // parser ceiling used by production.
  const size_t statusCap = 65536;
  char *largeStatus = calloc(1, statusCap); assert(largeStatus);
  size_t at = 0;
  at += (size_t)snprintf(largeStatus + at, statusCap - at, "{\"data\":{\"presets\":[");
  for (int i = 0; i < 140; i++) {
    if (i) {
      at += (size_t)snprintf(largeStatus + at, statusCap - at, ",{\"type\":\"preset-%d\"}", i);
      continue;
    }
    at += (size_t)snprintf(largeStatus + at, statusCap - at,
      "{\"type\":\"preset-0\",\"supportedServices\":[\"s0\",\"s1\",\"s2\",\"s3\",\"s4\",\"s5\",\"s6\",\"s7\",\"s8\",\"s9\",\"s10\",\"s11\",\"s12\",\"s13\",\"s14\",\"s15\",\"s16\",\"s17\",\"s18\",\"s19\",\"s20\",\"s21\",\"s22\",\"s23\"],"
      "\"supportedResources\":[\"stream\",\"catalog\",\"meta\",\"subtitles\",\"addon_catalog\",\"r5\",\"r6\",\"r7\"],\"options\":[");
    for (int j = 0; j < 28; j++) {
      if (j) largeStatus[at++] = ',';
      at += (size_t)snprintf(largeStatus + at, statusCap - at,
        "{\"id\":\"o%d\",\"type\":\"select\",\"options\":[\"c0\",\"c1\",\"c2\",\"c3\",\"c4\",\"c5\",\"c6\",\"c7\",\"c8\",\"c9\",\"c10\",\"c11\",\"c12\",\"c13\",\"c14\",\"c15\",\"c16\",\"c17\",\"c18\",\"c19\",\"c20\",\"c21\",\"c22\",\"c23\",\"c24\",\"c25\",\"c26\",\"c27\",\"c28\",\"c29\",\"c30\",\"c31\",\"c32\"]}",
        j);
    }
    at += (size_t)snprintf(largeStatus + at, statusCap - at, "]}");
  }
  at += (size_t)snprintf(largeStatus + at, statusCap - at, "],\"services\":[");
  for (int i = 0; i < 52; i++) {
    if (i) largeStatus[at++] = ',';
    at += (size_t)snprintf(largeStatus + at, statusCap - at, "{\"id\":\"svc%d\",\"credentials\":[", i);
    for (int j = 0; j < 10; j++) {
      if (j) largeStatus[at++] = ',';
      at += (size_t)snprintf(largeStatus + at, statusCap - at, "{\"id\":\"key%d\",\"name\":\"Key %d\",\"secret\":true}", j, j);
    }
    at += (size_t)snprintf(largeStatus + at, statusCap - at, "]}");
  }
  snprintf(largeStatus + at, statusCap - at, "]}}");
  AioStatusCatalog *large = calloc(1, sizeof *large); assert(large);
  assert(aio_status_catalog(largeStatus, large) && large->loaded);
  assert(large->nPresets == 128 && large->presetsOmitted == 12 && !strcmp(large->presets[127].type, "preset-127"));
  assert(large->presets[0].nServices == 24 && large->presets[0].nResources == 8);
  assert(large->presets[0].nOptions == 28 && !strcmp(large->presets[0].options[27].id, "o27"));
  assert(large->presets[0].options[0].nChoices == 33 && !strcmp(large->presets[0].options[0].choices[32], "c32"));
  assert(large->nServices == 48 && large->services[0].credCount == 8);
  assert(!strcmp(large->services[47].id, "svc47") && !strcmp(large->services[0].credKeys[7], "key7") &&
         !strcmp(large->services[0].credLabels[7], "Key 7") && large->services[0].credSecret[7]);
  free(large);
  free(largeStatus);
  AioRemoteCatalogList *rc = calloc(1, sizeof *rc); assert(rc);
  assert(aio_parse_catalogs("{\"success\":true,\"data\":[{\"id\":\"top.movies\",\"type\":\"movie\",\"name\":\"Top Movies\",\"addonName\":\"Cinemeta\",\"enabled\":true,\"hideable\":true}]}", rc));
  assert(rc->ok && rc->count == 1 && !strcmp(rc->items[0].id, "top.movies") && !strcmp(rc->items[0].addonName, "Cinemeta"));
  free(rc);
  AioFormatPreview fp;
  assert(aio_parse_format_preview("{\"success\":true,\"data\":{\"name\":\"4K DV\\nTorrentio\",\"description\":\"12 GB\\nhttps://leak.invalid/tok\"}}", &fp));
  assert(fp.ok && strstr(fp.name, "4K DV\nTorrentio") && !strstr(fp.description, "leak.invalid"));
  AioVariantsEvalResult ve;
  assert(aio_parse_variants_eval("{\"success\":true,\"data\":{\"variants\":[{\"name\":\"Living Room TV\",\"matched\":true},{\"name\":\"TV\",\"matched\":true},{\"name\":\"TV\",\"matched\":true}]}}", &ve));
  assert(ve.ok && ve.count == 3 && !strcmp(ve.matchedName, "Living Room TV, TV"));
  AioHealthResult *hr = calloc(1, sizeof *hr); assert(hr);
  assert(aio_parse_health_test("{\"success\":true,\"data\":{\"results\":[{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":38,\"ok\":true},{\"name\":\"Comet\",\"status\":\"error\",\"message\":\"Timeout\",\"ok\":false}]}}", hr));
  assert(hr->ok && hr->count == 2 && hr->passed == 1 && hr->failed == 1 && !hr->items[1].ok);

  /* Usenet diagnostics and health-check merging */
  AioUsenetDiag ud;
  assert(!aio_diagnose_usenet(NULL, &ud));
  assert(!aio_diagnose_usenet("{broken", &ud));
  assert(!aio_diagnose_usenet("[1,2]", &ud));

  /* 2. TorBox-only torrent users (even Pro w/ creds) -> NONE, health result unchanged */
  const char *torboxOnly = "{\"services\":[{\"id\":\"torbox\",\"enabled\":true}],\"presets\":[{\"type\":\"torrentio\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(torboxOnly, &ud) && ud.status == AIO_USENET_NONE && ud.bridgeCount == 0);
  const char *torboxProTorrentOnly =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"plan\":\"pro\",\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],"
    "\"presets\":[{\"type\":\"torrentio\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(torboxProTorrentOnly, &ud) && ud.status == AIO_USENET_NONE && ud.bridgeCount == 0);
  aio_health_append_usenet(hr, torboxOnly);
  assert(hr->usenet.status == AIO_USENET_NONE && hr->count == 2 && hr->passed == 1 && hr->failed == 1);

  /* 3. newznab without bridge -> NO_BRIDGE + appended failing check */
  const char *newznabNoBridge = "{\"services\":[{\"id\":\"realdebrid\",\"enabled\":true}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabNoBridge, &ud) && ud.status == AIO_USENET_NO_BRIDGE &&
         ud.indexerCount == 1 && ud.bridgeCount == 0 && !strncmp(ud.summary, "!bridge", 7));
  aio_health_append_usenet(hr, newznabNoBridge);
  assert(hr->usenet.status == AIO_USENET_NO_BRIDGE && hr->count == 3 && hr->passed == 1 && hr->failed == 2 &&
         !strcmp(hr->items[2].name, "Usenet (TV)") && hr->items[2].ok == 0 && hr->items[2].elapsedMs < 0);

  /* 4. newznab + disabled torbox -> still NO_BRIDGE */
  const char *newznabDisabledTb = "{\"services\":[{\"id\":\"torbox\",\"enabled\":false,\"plan\":\"pro\",\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabDisabledTb, &ud) && ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assertNoDiagSecret(&ud, "TB_SYNTH_SECRET");

  /* 5. Finding #1: TorBox must prove credentials + Usenet/Pro capability (otherwise UNCERTAIN or NO_BRIDGE) */
  /* 5a. TorBox enabled with NO credentials + newznab -> NO_BRIDGE (never "TorBox Pro") */
  const char *newznabTbNoCreds = "{\"services\":[{\"id\":\"torbox\",\"enabled\":true}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbNoCreds, &ud) && ud.status == AIO_USENET_NO_BRIDGE &&
         ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1 && !strstr(ud.bridges, "Pro") && !strstr(ud.summary, "TorBox Pro"));

  /* 5b. TorBox enabled with credentials, NO Pro/Usenet proof + newznab -> UNCERTAIN */
  const char *newznabTbUncertain =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbUncertain, &ud) && ud.status == AIO_USENET_UNCERTAIN &&
         ud.bridgeCount == 0 && ud.uncertainBridgeCount == 1 && !strcmp(ud.bridges, "TorBox") &&
         !strstr(ud.summary, "Pro") && !strncmp(ud.summary, "?bridge", 7));
  assertNoDiagSecret(&ud, "TB_SYNTH_SECRET");
  AioHealthResult *hrUnc = calloc(1, sizeof *hrUnc); assert(hrUnc);
  assert(aio_parse_health_test("{\"success\":true,\"data\":{\"results\":[{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":15,\"ok\":true}]}}", hrUnc));
  aio_health_append_usenet(hrUnc, newznabTbUncertain);
  assert(hrUnc->usenet.status == AIO_USENET_UNCERTAIN && hrUnc->count == 2 && hrUnc->passed == 1 && hrUnc->failed == 1 &&
         !strcmp(hrUnc->items[1].name, "Usenet (TV)") && hrUnc->items[1].ok == 0 && !strcmp(hrUnc->items[1].status, "uncertain"));
  assert(!strstr(hrUnc->items[1].message, "TB_SYNTH_SECRET") && !strstr(hrUnc->items[1].message, "Pro"));
  free(hrUnc);

  /* 5c. TorBox explicitly on non-Usenet plan (essential/standard/usenet:false) -> NO_BRIDGE */
  const char *newznabTbEssential =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"plan\":\"essential\",\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbEssential, &ud) && ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.uncertainBridgeCount == 0);
  assertNoDiagSecret(&ud, "TB_SYNTH_SECRET");
  const char *newznabTbDisabledUsenet =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"usenet\":false,\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbDisabledUsenet, &ud) && ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);

  /* 5d. TorBox with non-empty credentials + explicit Pro/Usenet proof -> BRIDGE_OK ("TorBox Pro") */
  AioHealthResult *hr2 = calloc(1, sizeof *hr2); assert(hr2);
  assert(aio_parse_health_test("{\"success\":true,\"data\":{\"results\":[{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":25,\"ok\":true},{\"name\":\"Comet\",\"status\":\"error\",\"message\":\"Timeout\",\"ok\":false}]}}", hr2));
  const char *newznabTbPro =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"plan\":\"pro\",\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbPro, &ud) && ud.status == AIO_USENET_BRIDGE_OK &&
         ud.bridgeCount == 1 && strstr(ud.bridges, "TorBox Pro"));
  assertNoDiagSecret(&ud, "TB_SYNTH_SECRET");
  aio_health_append_usenet(hr2, newznabTbPro);
  assert(hr2->usenet.status == AIO_USENET_BRIDGE_OK && hr2->passed == 2 && hr2->failed == 1 && hr2->count == 3);
  free(hr2);
  const char *newznabTbCap =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"capabilities\":[\"torrent\",\"usenet\"],\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbCap, &ud) && ud.status == AIO_USENET_BRIDGE_OK && strstr(ud.bridges, "TorBox Pro"));

  /* 5e. TorBox plan:pro but whitespace-only apiKey -> NO_BRIDGE */
  const char *newznabTbWsCred =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"plan\":\"pro\",\"credentials\":{\"apiKey\":\" \\u00A0 \"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbWsCred, &ud) && ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);

  /* 5f. Unconfirmed TorBox alongside confirmed NzbDAV does not falsely label TorBox Pro */
  const char *newznabTbAndDav =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}},"
    "{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://u:DAV_PASS@dav.secret.invalid\",\"apiKey\":\"DAV_KEY_1\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
  assert(aio_diagnose_usenet(newznabTbAndDav, &ud) && ud.status == AIO_USENET_BRIDGE_OK &&
         !strcmp(ud.bridges, "NzbDAV") && !strstr(ud.bridges, "TorBox"));
  assertNoDiagSecret(&ud, "TB_SYNTH_SECRET");
  assertNoDiagSecret(&ud, "DAV_PASS");
  assertNoDiagSecret(&ud, "DAV_KEY_1");
  assertNoDiagSecret(&ud, "dav.secret.invalid");

  /* 6. Finding #2: Bridges require real config; empty/whitespace counts as unconfigured, endpoint-only as UNCERTAIN */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\" \xC2\xA0 \",\"apiKey\":\"\\u2000\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://dav.secret.invalid\",\"apiKey\":\"\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"apiKey\":\"DAV_KEY_ONLY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assertNoDiagSecret(&ud, "DAV_KEY_ONLY");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"stremthru_newz\",\"enabled\":true,\"options\":{}},{\"type\":\"nzbgeek\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"addons\":[{\"name\":\"NzbDAV\"}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);

  /* Partial / endpoint-only bridges (no auth declared) -> UNCERTAIN without leaking URLs */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://dav.secret.invalid/webdav\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_UNCERTAIN && ud.bridgeCount == 0 && ud.uncertainBridgeCount == 1 && !strcmp(ud.bridges, "NzbDAV"));
  assertNoDiagSecret(&ud, "dav.secret.invalid");
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"stremthru_newz\",\"enabled\":true,\"options\":{\"manifestUrl\":\"https://st.secret.invalid/m.json\"}},{\"type\":\"nzbgeek\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_UNCERTAIN && ud.bridgeCount == 0 && ud.uncertainBridgeCount == 1);
  assertNoDiagSecret(&ud, "st.secret.invalid");
  assert(aio_diagnose_usenet("{\"addons\":[{\"name\":\"NzbDAV\",\"manifestUrl\":\"https://dav.secret.invalid/manifest.json\"}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_UNCERTAIN && ud.bridgeCount == 0 && ud.uncertainBridgeCount == 1);
  assertNoDiagSecret(&ud, "dav.secret.invalid");

  /* Configured bridges -> BRIDGE_OK with zero secret exposure */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://dav.secret.invalid\",\"apiKey\":\"DAV_SECRET_KEY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1 && strstr(ud.bridges, "NzbDAV"));
  assertNoDiagSecret(&ud, "dav.secret.invalid");
  assertNoDiagSecret(&ud, "DAV_SECRET_KEY");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"credential\":{\"url\":\"https://am.secret.invalid\",\"username\":\"amuser\",\"password\":\"AM_PASS\"}}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1 && strstr(ud.bridges, "AltMount"));
  assertNoDiagSecret(&ud, "am.secret.invalid");
  assertNoDiagSecret(&ud, "AM_PASS");
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"stremthru_newz\",\"enabled\":true,\"options\":{\"url\":\"https://st.secret.invalid\",\"authToken\":\"ST_SECRET_TOK\"}},{\"type\":\"nzbgeek\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1 && strstr(ud.bridges, "StremThru Newz"));
  assertNoDiagSecret(&ud, "st.secret.invalid");
  assertNoDiagSecret(&ud, "ST_SECRET_TOK");

  /* Review regressions: invalid IPv4 is not DNS, absolute DNS trailing dot is valid, valid IPv4 stays accepted */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"http://192.168.1.256:3000\",\"apiKey\":\"DAV_SECRET_KEY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assertNoDiagSecret(&ud, "192.168.1.256");
  assertNoDiagSecret(&ud, "DAV_SECRET_KEY");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://dav.example.net./webdav\",\"apiKey\":\"DAV_SECRET_KEY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1 && strstr(ud.bridges, "NzbDAV"));
  assertNoDiagSecret(&ud, "dav.example.net");
  assertNoDiagSecret(&ud, "DAV_SECRET_KEY");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"http://192.168.1.25:3000\",\"apiKey\":\"DAV_SECRET_KEY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1 && strstr(ud.bridges, "NzbDAV"));
  assertNoDiagSecret(&ud, "192.168.1.25");
  assertNoDiagSecret(&ud, "DAV_SECRET_KEY");

  /* 7. stremio_nntp without bridge -> NO_BRIDGE */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"stremio_nntp\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.directNntpCount == 1);

  /* 8. easynews requires real credentials: empty -> NO_BRIDGE, manifestUrl only -> UNCERTAIN, creds -> BRIDGE_OK; newznab + easynews -> NO_BRIDGE */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"credentials\":{\"username\":\"u_only\"}}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assertNoDiagSecret(&ud, "u_only");
  assert(aio_diagnose_usenet("{\"addons\":[{\"name\":\"Easynews\",\"manifestUrl\":\"https://ez.secret.invalid/m.json\"}]}", &ud) &&
         ud.status == AIO_USENET_UNCERTAIN && ud.bridgeCount == 0 && ud.uncertainBridgeCount == 1);
  assertNoDiagSecret(&ud, "ez.secret.invalid");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"credentials\":{\"username\":\"ezuser\",\"password\":\"EZ_SECRET_PASS\"}}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1 && strstr(ud.bridges, "Easynews"));
  assertNoDiagSecret(&ud, "EZ_SECRET_PASS");
  assertNoDiagSecret(&ud, "ezuser");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"credentials\":{\"username\":\"ezuser\",\"password\":\"EZ_SECRET_PASS\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE);
  assertNoDiagSecret(&ud, "EZ_SECRET_PASS");

  /* 15. aio_configuracao populates snapshot.usenet cleanly for embedded/raw payloads without leaking secrets */
  aio_configuracao(&s, "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"TB_SYNTH_SECRET\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true,\"options\":{\"newznabUrl\":\"https://user:NZB_TOK@nzb.secret.invalid/api\"}}]}");
  assert(s.configurada && s.usenet.status == AIO_USENET_UNCERTAIN && !strcmp(s.usenet.bridges, "TorBox") && !strstr(s.usenet.summary, "Pro"));
  assertNoDiagSecret(&s.usenet, "TB_SYNTH_SECRET");
  assertNoDiagSecret(&s.usenet, "NZB_TOK");
  assertNoDiagSecret(&s.usenet, "nzb.secret.invalid");
  for (int i = 0; i < s.detalhes; i++) {
    assert(!strstr(s.detalhe[i].valor, "TB_SYNTH_SECRET"));
    assert(!strstr(s.detalhe[i].valor, "NZB_TOK"));
    assert(!strstr(s.detalhe[i].valor, "nzb.secret.invalid"));
  }
  aio_configuracao(&s, "{\"addons\":[{\"name\":\"NzbDAV\",\"url\":\"https://dav.secret.invalid\",\"apiKey\":\"DAV_ADDON_SECRET\"}]}");
  assert(s.configurada && s.usenet.status == AIO_USENET_BRIDGE_OK && !strcmp(s.usenet.bridges, "NzbDAV"));
  assertNoDiagSecret(&s.usenet, "DAV_ADDON_SECRET");
  assertNoDiagSecret(&s.usenet, "dav.secret.invalid");
  for (int i = 0; i < s.detalhes; i++) {
    assert(!strstr(s.detalhe[i].valor, "DAV_ADDON_SECRET"));
    assert(!strstr(s.detalhe[i].valor, "dav.secret.invalid"));
  }

  /* 9. Hybrid preset with secret newznabUrl -> NO_BRIDGE and zero secret/URL leakage */
  const char *hybridSecret = "{\"presets\":[{\"type\":\"prowlarr\",\"enabled\":true,\"options\":{\"newznabUrl\":\"https://user:SECRET_KEY@nzb.example.com/api?apikey=TOPSECRET\"}}]}";
  assert(aio_diagnose_usenet(hybridSecret, &ud) && ud.status == AIO_USENET_NO_BRIDGE &&
         !strstr(ud.summary, "SECRET") && !strstr(ud.summary, "://") && !strstr(ud.indexers, "SECRET"));

  /* 10. Wrapped data.userData */
  const char *wrapped = "{\"success\":true,\"data\":{\"userData\":{\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}}}";
  assert(aio_diagnose_usenet(wrapped, &ud) && ud.status == AIO_USENET_NO_BRIDGE && ud.indexerCount == 1);

  /* 11. Disabled Usenet preset -> NONE */
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"newznab\",\"enabled\":false}]}", &ud) &&
         ud.status == AIO_USENET_NONE);

  /* 12. Full AIO_HEALTH_MAX buffer with NO_BRIDGE preserves invariant and alert */
  AioHealthResult *hrFull = calloc(1, sizeof *hrFull); assert(hrFull);
  hrFull->ok = 1; hrFull->count = AIO_HEALTH_MAX; hrFull->passed = AIO_HEALTH_MAX;
  for (int i = 0; i < AIO_HEALTH_MAX; i++) {
    snprintf(hrFull->items[i].name, sizeof hrFull->items[i].name, "Addon%d", i);
    hrFull->items[i].ok = 1;
  }
  aio_health_append_usenet(hrFull, newznabNoBridge);
  assert(hrFull->count == AIO_HEALTH_MAX && hrFull->passed + hrFull->failed == AIO_HEALTH_MAX &&
         hrFull->failed == 1 && !strcmp(hrFull->items[AIO_HEALTH_MAX - 1].name, "Usenet (TV)"));
  free(hrFull);

  /* 13. Codex P1 regression: remote addon/preset names containing secrets/schemeless URLs never leak */
  assert(aio_diagnose_usenet("{\"addons\":[{\"name\":\"Usenet apikey=SECRETTOKEN\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && !strcmp(ud.indexers, "Usenet") &&
         !strstr(ud.summary, "SECRETTOKEN") && !strstr(ud.summary, "apikey"));
  assert(aio_diagnose_usenet("{\"addons\":[{\"name\":\"newznab internal.local/tok?k=SECRETTOKEN\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && !strcmp(ud.indexers, "Newznab") &&
         !strstr(ud.summary, "internal.local") && !strstr(ud.summary, "SECRETTOKEN"));
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"custom_token=SECRETTOKEN\",\"enabled\":true,\"options\":{\"newznabUrl\":\"https://nzb.invalid/api\"}}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && !strcmp(ud.indexers, "Usenet") &&
         !strstr(ud.summary, "SECRETTOKEN"));

  /* 14. Codex P2 regression: escaped whitespace only strings do NOT trigger false positive */
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\\t\\n\"}}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.indexerCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\\u0020\"}}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.indexerCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\" \\t\\u0020\\u3000\\r\\n \"}}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.indexerCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\\u0020https://nzb.invalid/api\"}}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.indexerCount == 1);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\xC2\xA0\"}}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.indexerCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\xE2\x80\x80\xE3\x80\x80\"}}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.indexerCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\xEF\xBB\xBF\"}}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.indexerCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true,\"options\":{\"newznabUrl\":\"\xC2\xA0https://nzb.invalid/api\"}}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.indexerCount == 1);

  /* 16. Codex P1 regression: root-level auth/credential/endpoint keys never enter details or Usenet diag */
  aio_configuracao(&s,
    "{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"url\":\"https://example.invalid\","
    "\"aiostreamsAuth\":\"SYNTH_AUTH_987\",\"username\":\"SYNTH_USER_654\","
    "\"endpoint\":\"https://ep.secret.invalid\",\"email\":\"priv@example.invalid\","
    "\"clientId\":\"SYNTH_CID_321\"}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}");
  assert(s.configurada && s.usenet.status == AIO_USENET_BRIDGE_OK && !strcmp(s.usenet.bridges, "NzbDAV"));
  assertNoDiagSecret(&s.usenet, "SYNTH_AUTH_987");
  assertNoDiagSecret(&s.usenet, "SYNTH_USER_654");
  assertNoDiagSecret(&s.usenet, "ep.secret.invalid");
  assertNoDiagSecret(&s.usenet, "priv@example.invalid");
  assertNoDiagSecret(&s.usenet, "SYNTH_CID_321");
  for (int i = 0; i < s.detalhes; i++) {
    assert(!strstr(s.detalhe[i].valor, "SYNTH_AUTH_987"));
    assert(!strstr(s.detalhe[i].valor, "SYNTH_USER_654"));
    assert(!strstr(s.detalhe[i].valor, "ep.secret.invalid"));
    assert(!strstr(s.detalhe[i].valor, "priv@example.invalid"));
    assert(!strstr(s.detalhe[i].valor, "SYNTH_CID_321"));
  }

  /* 17. Codex P2 #2 regression: invalid bridge endpoint URLs, malformed IPv6, and escaped control/NUL chars rejected */
  static const char *const kBadUrls[] = {
    "not a URL", "ftp://dav.invalid", "https://", "https://host:99999",
    "https://bad host/a", "https://-bad.invalid", "https://a..b.invalid", "https://dav.invalid/\xC2\xA0",
    "https://[:]/webdav", "https://[::::]/webdav", "https://[1:2]/webdav", "https://[12345::1]/webdav",
    "https://[::1::2]/webdav", "https://[1:2:3:4:5:6:7:8:9]/webdav", "https://[::1:]/webdav",
    "https://[::ffff:256.0.0.1]/webdav",
    "https://dav.invalid\\u0000:99999", "https://dav.invalid\\b", "https://dav.invalid\\f",
    "https://dav.invalid\\u0008", "https://dav.invalid\\u001f"
  };
  for (size_t i = 0; i < sizeof kBadUrls / sizeof *kBadUrls; i++) {
    char badCfg[512];
    snprintf(badCfg, sizeof badCfg,
      "{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"%s\",\"apiKey\":\"DAV_KEY\"}}],"
      "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", kBadUrls[i]);
    assert(aio_diagnose_usenet(badCfg, &ud) && ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
    assertNoDiagSecret(&ud, "DAV_KEY");
  }
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"credentials\":{\"url\":\"not a URL\",\"apiKey\":\"AM_KEY\"}}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"endpoint\":\"https://[:]/webdav\",\"apiKey\":\"AM_KEY\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"endpoint\":\"https://dav.invalid\\u0000:99999\",\"apiKey\":\"AM_KEY\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"stremthru_newz\",\"enabled\":true,\"options\":{\"url\":\"https://host:0\",\"authToken\":\"ST_KEY\"}},{\"type\":\"nzbgeek\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"stremthru_newz\",\"enabled\":true,\"options\":{\"url\":\"https://[::1::2]/webdav\",\"authToken\":\"ST_KEY\"}},{\"type\":\"nzbgeek\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assert(aio_diagnose_usenet("{\"presets\":[{\"type\":\"stremthru_newz\",\"enabled\":true,\"options\":{\"url\":\"https://dav.invalid\\f\",\"authToken\":\"ST_KEY\"}},{\"type\":\"nzbgeek\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.bridgeCount == 0);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"http://nzbdav:3000\",\"apiKey\":\"DAV_KEY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"credentials\":{\"url\":\"https://[::1]:8443/webdav\",\"apiKey\":\"AM_KEY\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"credentials\":{\"url\":\"http://[2001:db8::1]/webdav\",\"apiKey\":\"AM_KEY\"}}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://[2001:db8:85a3:0:0:8a2e:370:7334]:8443\",\"apiKey\":\"DAV_KEY\"}}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"stremthru_newz\",\"enabled\":true,\"credentials\":{\"url\":\"http://[::ffff:127.0.0.1]:3000\",\"authToken\":\"ST_KEY\"}}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https:\\/\\/dav.secret.invalid\\/webdav\",\"apiKey\":\"DAV_KEY\"}}]}", &ud) &&
         ud.status == AIO_USENET_BRIDGE_OK && ud.bridgeCount == 1);
  assertNoDiagSecret(&ud, "dav.secret.invalid");

  /* 18. Codex P2 #3 regression: TorBox Pro with empty apiKey and torrent-only preset -> NONE (never failure) */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"plan\":\"pro\",\"credentials\":{\"apiKey\":\"\"}}],\"presets\":[{\"type\":\"torrentio\",\"enabled\":true}]}", &ud) &&
         ud.status == AIO_USENET_NONE && ud.bridgeCount == 0 && ud.unconfiguredBridgeCount == 0);

  /* 19. Codex P2 #4 regression: Easynews endpoint-only in services[] -> UNCERTAIN; invalid URL / malformed IPv6 / control escape -> NO_BRIDGE */
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"url\":\"https://ez.secret.invalid/manifest.json\"}]}", &ud) &&
         ud.status == AIO_USENET_UNCERTAIN && ud.uncertainBridgeCount == 1 && !strcmp(ud.bridges, "Easynews"));
  assertNoDiagSecret(&ud, "ez.secret.invalid");
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"url\":\"not a URL\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.uncertainBridgeCount == 0);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"url\":\"https://[:]/webdav\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.uncertainBridgeCount == 0);
  assert(aio_diagnose_usenet("{\"services\":[{\"id\":\"easynews\",\"enabled\":true,\"url\":\"https://dav.invalid\\u0000:99999\"}]}", &ud) &&
         ud.status == AIO_USENET_NO_BRIDGE && ud.uncertainBridgeCount == 0);

  /* 20. Codex P2 #5 regression: leading whitespace in aio_configuracao payload preserves embedded config + diag */
  aio_configuracao(&s,
    " \n{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://dav.secret.invalid\",\"apiKey\":\"DAV_SECRET_KEY\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}");
  assert(s.configurada == 1 && s.usenet.status == AIO_USENET_BRIDGE_OK && !strcmp(s.usenet.bridges, "NzbDAV"));
  assertNoDiagSecret(&s.usenet, "DAV_SECRET_KEY");
  assertNoDiagSecret(&s.usenet, "dav.secret.invalid");

  free(hr);
  puts("aiostreams: URL, authentication, manifest, config, subpath/variant and search inventory passed");
  return 0;
}
