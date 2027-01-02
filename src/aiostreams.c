#include "aiostreams.h"
#include "js.h"
#include "aionotice.h"
#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const char *value_end(const char *p) {
  if (*p == '"') {
    for (p++; *p; p++) {
      if (*p == '\\' && p[1]) p++;
      else if (*p == '"') return p+1;
    }
    return NULL;
  }
  if (*p == '{' || *p == '[') return js_fim(p);
  while (*p && !strchr(",}] \t\r\n", *p)) p++;
  return p;
}
// Root-only JSON member lookup. Never confuse nested credential/name fields.
static const char *member(const char *p, const char *key) {
  char k[128];
  if (!p || *p != '{') return NULL;
  p++;
  while (*p) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '"' || !js_cadeia(p, k, sizeof k)) return NULL;
    p++; while (*p && (*p != '"' || p[-1] == '\\')) p++;
    if (!*p++) return NULL;
    while (isspace((unsigned char)*p)) p++;
    if (*p++ != ':') return NULL;
    while (isspace((unsigned char)*p)) p++;
    if (!strcmp(k, key)) return p;
    const char *end = value_end(p);
    if (!end || end <= p) return NULL;
    p = end;
  }
  return NULL;
}
static int boolean(const char *p, const char *key, int fallback) {
  const char *v = member(p, key);
  return !v ? fallback : !strncmp(v, "true", 4) ? 1 : !strncmp(v, "false", 5) ? 0 : fallback;
}
static int has_json_type(const char *obj, const char *key, char type) {
  const char *value = member(obj, key);
  return value && *value == type;
}
static void safe_id(char *s) {
  if (strstr(s, "://") || strstr(s, "Bearer ") || strstr(s, "www.")) s[0] = 0;
  for (char *p = s; *p; p++) if ((unsigned char)*p < 32) *p = '_';
}
static int copy_status_service_id(char *dst, size_t cap, const char *src) {
  if (!dst || !cap || !src) return 0;
  size_t len = strlen(src);
  if (!len || len >= cap) { dst[0] = 0; return 0; }
  memcpy(dst, src, len + 1);
  safe_id(dst);
  return dst[0] != 0;
}
static void safe(char *s) {
  // Remote labels may themselves contain signed links. Never render them.
  if (strstr(s, "://") || strstr(s, "Bearer ") || strstr(s, "apiKey") || strstr(s,"www.")) s[0] = 0;
  for (char *p = s; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
}
static int count_object(const char *obj) {
  if (!obj || *obj != '{') return 0;
  const char *p = obj + 1;
  int count = 0;
  while (*p) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p == '}') break;
    if (*p != '"') break;
    const char *keyEnd = value_end(p); if (!keyEnd || keyEnd <= p) break;
    p = keyEnd;
    while (isspace((unsigned char)*p)) p++;
    if (*p++ != ':') break;
    while (isspace((unsigned char)*p)) p++;
    const char *valueEnd = value_end(p); if (!valueEnd || valueEnd <= p) break;
    count++;
    p = valueEnd;
  }
  return count;
}
static void read_status_proxy(const char *settings, const char *data, int *enabled, int *forced,
                              int *defaultEnabled, unsigned int *forcedFields,
                              char *forcedId, size_t forcedIdCap,
                              char *defaultId, size_t defaultIdCap) {
  if (enabled) *enabled = -1;
  if (forced) *forced = -1;
  if (defaultEnabled) *defaultEnabled = -1;
  if (forcedFields) *forcedFields = 0;
  if (forcedId && forcedIdCap) forcedId[0] = 0;
  if (defaultId && defaultIdCap) defaultId[0] = 0;
  const char *forcedProxy = member(member(settings, "forced"), "proxy");
  const char *defaultProxy = member(member(settings, "defaults"), "proxy");
  if (forcedProxy || defaultProxy) {
    int forcedState = boolean(forcedProxy, "enabled", -1);
    int defaultState = boolean(defaultProxy, "enabled", -1);
    if (enabled) *enabled = forcedState >= 0 ? forcedState : defaultState;
    if (forced) *forced = forcedState;
    if (defaultEnabled) *defaultEnabled = defaultState;
    if (forcedFields && forcedProxy) {
      if (boolean(forcedProxy, "enabled", -1) >= 0) *forcedFields |= AIO_PROXY_FIELD_ENABLED;
      if (has_json_type(forcedProxy, "id", '"')) *forcedFields |= AIO_PROXY_FIELD_ID;
      if (has_json_type(forcedProxy, "url", '"')) *forcedFields |= AIO_PROXY_FIELD_URL;
      if (has_json_type(forcedProxy, "publicUrl", '"')) *forcedFields |= AIO_PROXY_FIELD_PUBLIC_URL;
      if (has_json_type(forcedProxy, "credentials", '"')) *forcedFields |= AIO_PROXY_FIELD_CREDENTIALS;
      if (has_json_type(forcedProxy, "publicIp", '"')) *forcedFields |= AIO_PROXY_FIELD_PUBLIC_IP;
      if (has_json_type(forcedProxy, "proxiedServices", '[')) *forcedFields |= AIO_PROXY_FIELD_PROXIED_SERVICES;
      if (boolean(forcedProxy, "disableProxiedAddons", 0) == 1) *forcedFields |= AIO_PROXY_FIELD_PROXIED_ADDONS;
    }
    if (forcedProxy && forcedId && forcedIdCap) {
      js_texto_raiz_em(forcedProxy, js_fim(forcedProxy), "id", forcedId, forcedIdCap); safe_id(forcedId);
    }
    if (defaultProxy && defaultId && defaultIdCap) {
      js_texto_raiz_em(defaultProxy, js_fim(defaultProxy), "id", defaultId, defaultIdCap); safe_id(defaultId);
    }
    return;
  }
  const char *proxy = member(settings, "proxy");
  if (!proxy) proxy = member(data, "proxy");
  if (enabled) *enabled = boolean(proxy, "enabled", -1);
  int legacyForced = boolean(proxy, "forced", -1);
  if (forced) *forced = legacyForced;
  if (forcedFields && legacyForced == 1) *forcedFields = AIO_PROXY_FIELDS_ALL;
  if (proxy && forcedId && forcedIdCap) {
    js_texto_raiz_em(proxy, js_fim(proxy), "id", forcedId, forcedIdCap); safe_id(forcedId);
  }
}
int aio_url(const char *url, char *origem, size_t n) {
  if (origem && n) origem[0] = 0;
  if (!url) return 0;
  size_t ulen = strlen(url);
  if (ulen >= 16384) return 0;
  size_t prefix = (!strncasecmp(url, "https://", 8)) ? 8 : (!strncasecmp(url, "http://", 7)) ? 7 : 0;
  if (!prefix) return 0;
  for (const unsigned char *p = (const unsigned char *)url; *p; p++)
    if (*p <= 32 || *p == 127 || *p == '\\') return 0;
  const char *end = url + prefix;
  while (*end && !strchr("/?#", *end)) end++;
  if (end == url + prefix || memchr(url + prefix, '@', (size_t)(end - url - prefix)) ||
      memchr(url + prefix, '%', (size_t)(end - url - prefix))) return 0;
  size_t len = (size_t)(end - url);
  if (!origem || n <= len) return 0;
  memcpy(origem, url, len); origem[len] = 0;
  for (size_t i = 0; i < prefix; i++) {
    unsigned char c = (unsigned char)origem[i];
    if (c >= 'A' && c <= 'Z') origem[i] = (char)(c + ('a' - 'A'));
  }
  return 1;
}
int aio_autorizacao(const char *url, char *dst, size_t n) {
  char origin[256], apiBase[1024], credentials[1024];
  const char *p, *slash, *last;
  if (dst && n) dst[0] = 0;
  if (!url || !dst || !n || !aio_url(url, origin, sizeof origin)) return 0;
  if (!aio_api_base(url, apiBase, sizeof apiBase)) return 0;
  p = url + strlen(apiBase);
  if (strncmp(p, "/stremio/", 9)) return 0;
  p += 9; slash = strchr(p, '/');
  if (!slash || slash == p) return 0;
  last = strchr(slash + 1, '/');
  if (!last || last == slash + 1) return 0;
  const char *qmark = strchr(last, '?');
  size_t tailLen = qmark ? (size_t)(qmark - last) : strlen(last);
  if (!(tailLen == 14 && !strncmp(last, "/manifest.json", 14)) &&
      !(tailLen > 17 && !strncmp(last, "/v/", 3) &&
        !strncmp(last + tailLen - 14, "/manifest.json", 14))) return 0;
  // Aliases/variants are preserved for manifest requests; never guess auth.
  if (!strncmp(p, "u/", 2)) return 0;
  for (const char *q = p; q < last; q++)
    if (*q != '/' && !isalnum((unsigned char)*q) && !strchr("-_=+", *q)) return 0;
  const char *vseg = strstr(p, "/v/");
  size_t len = (size_t)((vseg && vseg < last ? vseg : last) - p);
  if (len >= sizeof credentials || n < 22 + ((len + 2) / 3) * 4) return 0;
  memcpy(credentials, p, len); credentials[slash - p] = ':'; credentials[len]=0;
  int ok=aio_basic(credentials,dst,n); memset(credentials,0,sizeof credentials); return ok;
}
int aio_basic(const char *credentials,char *dst,size_t n) {
  size_t len=strlen(credentials);
  if(!strchr(credentials,':') || len>=1024 || n<22+((len+2)/3)*4) return 0;
  static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  strcpy(dst, "Authorization: Basic "); size_t k = strlen(dst);
  for (size_t i = 0; i < len; i += 3) {
    unsigned a = (unsigned char)credentials[i], b = i+1 < len ? (unsigned char)credentials[i+1] : 0;
    unsigned c = i+2 < len ? (unsigned char)credentials[i+2] : 0;
    dst[k++] = alphabet[a >> 2]; dst[k++] = alphabet[((a & 3) << 4) | (b >> 4)];
    dst[k++] = i+1 < len ? alphabet[((b & 15) << 2) | (c >> 6)] : '=';
    dst[k++] = i+2 < len ? alphabet[c & 63] : '=';
  }
  dst[k] = 0; return 1;
}
int aio_manifesto_usuario(const char *api, const char *uuid, const char *json, char *dst, size_t n) {
  if (!dst || !n) return 0;
  dst[0] = 0;
  char normal[1024];
  if (!api || strncmp(api, "https://", 8) || !aio_api_base(api, normal, sizeof normal) ||
      strcmp(api, normal) || !uuid || !*uuid || strlen(uuid) >= 128 ||
      strspn(uuid, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") != strlen(uuid)) return 0;
  const char *data = member(json, "data");
  const char *user = member(data, "userData");
  const char *enc = member(data, "encryptedPassword");
  if (!boolean(json, "success", 0) || !user || *user != '{' || !enc || *enc != '"') return 0;
  /* Ler somente data.encryptedPassword. Nunca usar a senha digitada ou valores
   * internos de userData. Um segmento truncado ou com separador e invalido. */
  const char *end = value_end(enc);
  if (!end || end <= enc + 2) return 0;
  size_t len = (size_t)(end - enc - 2);
  if (len > 1536 || (len <= 2 && strspn(enc + 1, ".") == len)) return 0;
  for (size_t i = 0; i < len; i++) {
    unsigned char c = (unsigned char)enc[i + 1];
    if (!isalnum(c) && !strchr("-_+=.~", c)) return 0;
  }
  int w = snprintf(dst, n, "%s/stremio/%s/%.*s/manifest.json", api, uuid, (int)len, enc + 1);
  if (w < 0 || (size_t)w >= n) { memset(dst, 0, n); return 0; }
  return 1;
}
void aio_capability(AioCapability *capability, int http) {
  *capability = http == 401 || http == 403 ? AIO_RESTRICTED :
    http >= 200 && http < 300 ? AIO_AVAILABLE : AIO_FAILED;
}
int aio_manifesto(AioSnapshot *s, const char *json) {
  char id[128] = "", name[96] = "";
  s->catalogTotal=s->catalogOmitted=0;
  s->manifestAccess = AIO_FAILED;
  s->valida = s->requerida = s->catalogos = s->recursos = 0;
  const char *end=json?js_fim(json):NULL;
  if (!json || *json != '{' || !end || end<=json || end[-1]!='}') return 0;
  for(const char *tail=end;*tail;tail++) if(!isspace((unsigned char)*tail)) return 0;
  js_texto_raiz(json, "id", id, sizeof id);
  js_texto_raiz(json, "name", name, sizeof name);
  if (strncasecmp(id, "aiostreams", 10) && strncasecmp(id,AIO_ID_PREFIX,sizeof AIO_ID_PREFIX-1) && strncasecmp(name, "AIOStreams", 10)) return 0;
  s->requerida = boolean(member(json, "behaviorHints"), "configurationRequired", 0);
  if (s->requerida) return 0;
  snprintf(s->nome, sizeof s->nome, "%s", name[0] ? name : "AIOStreams"); safe(s->nome);
  js_texto_raiz(json, "version", s->versao, sizeof s->versao); safe(s->versao);
  const char *a = member(json, "resources");
  const char *p = a && *a == '[' ? a + 1 : NULL;
  while (p) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p == ']') break;
    char r[32] = "";
    if (*p == '"') js_cadeia(p, r, sizeof r); else js_texto_raiz_em(p, js_fim(p), "name", r, sizeof r);
    if (!strcmp(r,"catalog")) s->recursos |= AIO_CATALOGO;
    if (!strcmp(r,"stream")) s->recursos |= AIO_STREAM;
    if (!strcmp(r,"subtitles")) s->recursos |= AIO_LEGENDA;
    if (!strcmp(r,"meta")) s->recursos |= AIO_META;
    if (!strcmp(r,"addon_catalog")) s->recursos |= AIO_ADDONS;
    const char *end = value_end(p); if (!end || end <= p) break; p = end;
  }
  a = member(json, "catalogs"); p = a && *a == '[' ? a+1 : NULL;
  while (p) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '{') break;
    const char *end = js_fim(p); if (!end) break;
    AioCatalogo c = {0};
    js_texto_raiz_em(p,end,"id",c.id,sizeof c.id);
    js_texto_raiz_em(p,end,"name",c.nome,sizeof c.nome);
    js_texto_raiz_em(p,end,"type",c.tipo,sizeof c.tipo);
    safe(c.id); safe(c.nome); safe(c.tipo);
    if (c.id[0] && c.tipo[0]) {
      s->catalogTotal++;
      if (!c.nome[0]) strcpy(c.nome,c.id);
      if(s->catalogos<AIO_CATALOG_MAX) s->catalogo[s->catalogos++] = c;
      else s->catalogOmitted++;
    }
    p = end;
  }
  s->manifestAccess = AIO_AVAILABLE;
  s->valida = 1; return 1;
}
static int inventory(const char *u, const char *key, AioItem *v, int max) {
  const char *a = member(u,key), *p = a && *a == '[' ? a+1 : NULL; int n = 0;
  while (p && n < max) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '{') break;
    const char *end = js_fim(p); if (!end) break;
    AioItem item = {0}; item.ativo = boolean(p,"enabled",1);
    js_texto_raiz_em(p,end,"id",item.nome,sizeof item.nome);
    if (!item.nome[0]) js_texto_raiz_em(p,end,"type",item.nome,sizeof item.nome);
    safe(item.nome);
    // Attribution only from explicit preset resource restrictions, never names.
    const char *resources=member(member(p,"options"),"resources");
    if(resources) { char declared[160]=""; const char *q=resources+1;
      while(*q && *q!=']') { while(*q==',' || isspace((unsigned char)*q)) q++;
        if(*q=='"' && js_cadeia(q,declared,sizeof declared) && !strcmp(declared,"subtitles")) item.legenda=1;
        const char *next=value_end(q); if(!next || next<=q) break; q=next;
      }
    }
    if (item.nome[0]) v[n++] = item;
    p = end;
  }
  return n;
}
static void summarize(char *dst,size_t n,const char *p) {
  if(!p) return;
  const char *end=value_end(p); if(!end) return;
  if(*p=='[') {
    for(p++;p<end && *p && *p!=']';) {
      while(isspace((unsigned char)*p)||*p==',') p++;
      char text[80]="";
      if(*p=='"') js_cadeia(p,text,sizeof text);
      else if(*p=='{') {
        js_texto_raiz_em(p,js_fim(p),"key",text,sizeof text);
        char direction[16]=""; js_texto_raiz_em(p,js_fim(p),"direction",direction,sizeof direction);
        if(!strcmp(direction,"asc") || !strcmp(direction,"desc")) {
          size_t used=strlen(text); snprintf(text+used,sizeof text-used," (%s)",direction);
        }
      }
      else if(isdigit((unsigned char)*p)) snprintf(text,sizeof text,"%g",strtod(p,NULL));
      safe(text);
      if(text[0]) { size_t used=strlen(dst); snprintf(dst+used,n-used,"%s%s",used?", ":"",text); }
      const char *next=value_end(p); if(!next || next<=p) break; p=next;
    }
  } else if(*p=='"') { js_cadeia(p,dst,n); safe(dst); }
}
// Only known configuration sections enter the snapshot. Nested credential containers
// and address fields never do; URL-valued fields show presence, never their content.
static int private_field(const char *key) {
  const char *words[]={
    "password","credential","apikey","token","secret","uuid","headers",
    "ip","host","url","accesskey","identifier","instanceid",
    "aiostreamsauth","username","endpoint","email","clientid"
  };
  char lower[128]; size_t n=strlen(key); if(n>=sizeof lower) return 1;
  if(!strcmp(key,"addonLogo") || !strcmp(key,"addonBackground")) return 1;
  for(size_t i=0;i<=n;i++) lower[i]=(char)tolower((unsigned char)key[i]);
  if(!strcmp(lower,"lock") || !strcmp(lower,"script") || !strcmp(lower,"auth")) return 1;
  for(size_t i=0;i<sizeof words/sizeof *words;i++)
    if(strstr(lower,words[i]) && (strcmp(words[i],"ip") || !strcmp(lower,"ip") || !strcmp(lower,"publicip"))) return 1;
  return 0;
}

static void detail_text(AioSnapshot *s,int group,const char *name,const char *text) {
  if(s->detalhes>=AIO_DETAIL_MAX) { s->detalhesOmitidos++; return; }
  if(strlen(name)>=sizeof s->detalhe[0].nome) { s->detalhesOmitidos++; return; }
  AioRegra *r=&s->detalhe[s->detalhes++]; memset(r,0,sizeof *r);
  r->grupo=group; snprintf(r->nome,sizeof r->nome,"%s",name);
  snprintf(r->valor,sizeof r->valor,"%s",text);
}
static void config_value(AioSnapshot *s,int group,const char *name,const char *v,int depth) {
  if(!v || depth>12) { if(v) s->detalhesOmitidos++; return; }
  const char *end=value_end(v); if(!end || end<=v) return;
  if(*v=='{' && !strncmp(name,"sortCriteria.",13)) {
    char key[80]="",direction[16]="",value[104];
    js_texto_raiz_em(v,end,"key",key,sizeof key);
    js_texto_raiz_em(v,end,"direction",direction,sizeof direction); safe(key); safe(direction);
    if(key[0]) {
      snprintf(value,sizeof value,"%s (%s)",key,direction);
      detail_text(s,group,name,value); return;
    }
  }
  if(*v=='{' || *v=='[') {
    int object=*v=='{', index=0, fields=0; const char *p=v+1;
    while(p<end-1) {
      while(isspace((unsigned char)*p)||*p==',') p++;
      if(p>=end-1) break;
      char key[128],path[256]; fields++;
      if(object) {
        if(*p!='"' || !js_cadeia(p,key,sizeof key)) break;
        p=value_end(p); if(!p) break;
        while(isspace((unsigned char)*p)) p++;
        if(*p++!=':') break;
        while(isspace((unsigned char)*p)) p++;
        safe(key);
        if(!key[0]) strcpy(key,"hidden");
        snprintf(path,sizeof path,"%s.%s",name,key);
      } else { snprintf(key,sizeof key,"%d",++index); snprintf(path,sizeof path,"%s[%d]",name,index); }
      const char *next=value_end(p); if(!next || next<=p) break;
      int option=strstr(name,".options")!=NULL;
      int safeOption=!strcmp(key,"resources") || !strcmp(key,"mediaTypes") || !strcmp(key,"timeout") ||
        !strcmp(key,"enabled") || !strcmp(key,"formatPassthrough") || !strcmp(key,"resultPassthrough");
      if(object && (private_field(key) || (option && !safeOption) ||
          (strstr(name,"formatter.definitions") && (!strcmp(key,"name") || !strcmp(key,"description"))))) {
        // Keep the configured section visible while discarding its sensitive payload.
        detail_text(s,group,path,"hidden");
      } else config_value(s,group,path,p,depth+1);
      p=next;
    }
    if(!fields) detail_text(s,group,name,object?"{}":"[]");
    return;
  }
  if(*v=='"') {
    // Decode once outside rendering, then split on UTF-8 boundaries into readable rows.
    // ponytail: 2048 rows bound TV memory; overflow is counted and shown with phone access.
    size_t bytes=(size_t)(end-v)+1; char *text=malloc(bytes);
    if(!text) { s->detalhesOmitidos++; return; }
    js_cadeia(v,text,bytes); safe(text);
    if(!text[0]) detail_text(s,group,name,"hidden");
    for(size_t at=0;text[at];) {
      size_t len=strlen(text+at); if(len>28) { len=28; while(len && ((unsigned char)text[at+len]&0xc0)==0x80) len--; }
      char part[29]; memcpy(part,text+at,len); part[len]=0;
      detail_text(s,group,name,part); at+=len;
    }
    memset(text,0,bytes); free(text);
  } else if(!strncmp(v,"true",4)) detail_text(s,group,name,"true");
  else if(!strncmp(v,"false",5)) detail_text(s,group,name,"false");
  else if(!strncmp(v,"null",4)) detail_text(s,group,name,"null");
  else if(isdigit((unsigned char)*v) || *v=='-') {
    char number[64]; snprintf(number,sizeof number,"%g",strtod(v,NULL)); detail_text(s,group,name,number);
  }
}
static void config_details(AioSnapshot *s,const char *u) {
  const char *prefix[]={"required","included","excluded","preferred"};
  const char *suffix[]={"Resolutions","Qualities","VisualTags","AudioTags","Languages","Subtitles","StreamTypes","Encodes","AudioChannels","ReleaseGroups","RegexPatterns","Keywords","StreamExpressions"};
  char key[96];
  for(int a=0;a<13;a++) for(int b=0;b<4;b++) {
    snprintf(key,sizeof key,"%s%s",prefix[b],suffix[a]);
    config_value(s,a==4||a==5?2:a==6?3:a>=9?4:0,key,member(u,key),0);
  }
  static const char *const sections[AIO_GROUPS][32]={
    {"enableSeadex","excludeSeasonPacks","digitalReleaseFilter"},
    {"size","bitrate","resultLimits"},
    {"languageInference"},
    {"excludeCached","excludeUncached","excludeCachedFromAddons","excludeCachedFromServices","excludeCachedFromStreamTypes","excludeCachedMode","excludeUncachedFromAddons","excludeUncachedFromServices","excludeUncachedFromStreamTypes","excludeUncachedMode","excludeSeederRange","includeSeederRange","requiredSeederRange","seederRangeTypes","excludeAgeRange","includeAgeRange","requiredAgeRange","ageRangeTypes"},
    {"rankedRegexPatterns","rankedStreamExpressions","regexOverrides","selOverrides","syncedPreferredRegexUrls","syncedExcludedRegexUrls","syncedIncludedRegexUrls","syncedRequiredRegexUrls","syncedRankedRegexUrls","syncedPreferredStreamExpressionUrls","syncedExcludedStreamExpressionUrls","syncedIncludedStreamExpressionUrls","syncedRequiredStreamExpressionUrls","syncedRankedStreamExpressionUrls"},
    {"sortCriteria"},
    {"formatter","appliedTemplates"},
    {"proxy"},
    {"services","presets","parentConfig","variants","healthChecks","activeVariants","autoVariants","healthResults","variantSelectorLocation","trusted","showChanges","manifestNotice","linkedAccounts","addonName","addonLogo","addonBackground","addonDescription","posterService","usePosterRedirectApi","usePosterServiceForMeta"}
  };
  for(int g=0;g<AIO_GROUPS;g++) for(int i=0;i<32 && sections[g][i];i++) {
    const char *k=sections[g][i], *v=member(u,k);
    if(private_field(k) && v) detail_text(s,g,k,"hidden");
    else config_value(s,g,k,v,0);
  }
  const char *other[]={"hideErrors","hideErrorsForResources","statistics","yearMatching","titleMatching","seasonEpisodeMatching","episodeTitleMatching","deduplicator","autoPlay","areYouStillThere","precacheNextEpisode","alwaysPrecache","precacheCondition","precacheSelector","precacheSingleStream","preloadStreams","dynamicAddonFetching","groups","addonCategoryColors","catalogModifications","newCatalogsDisabled","upstreamCatalogOrder","mergedCatalogs","externalDownloads","cacheAndPlay","autoRemoveDownloads","checkOwned","failover","serviceWrap","jellyfin","remuxDb"};
  for(size_t i=0;i<sizeof other/sizeof *other;i++) config_value(s,8,other[i],member(u,other[i]),0);
}
static int count_array(const char *a);
void aio_configuracao(AioSnapshot *s, const char *json) {
  const char *origJson = json;
  if (json) while (isspace((unsigned char)*json)) json++;
  const char *u = member(member(json,"data"),"userData");
  if(!u) u=member(json,"userData");
  if(!u && (member(json,"presets") || member(json,"services") || member(json,"formatter") || member(json,"addons"))) u=json;
  s->configAccess = AIO_FAILED;
  s->configEmbedded=0;
  s->configurada = s->servicos = s->addons = 0; memset(s->regras,0,sizeof s->regras);
  s->detalhes=s->detalhesOmitidos=0;
  memset(s->detalhe,0,sizeof s->detalhe);
  memset(s->resumo,0,sizeof s->resumo);
  memset(&s->usenet,0,sizeof s->usenet);
  s->regraCache=s->regraUncached=-1;
  s->resolucaoObrigatoria[0]=s->resolucaoExcluida[0]=s->idiomaPreferido[0]=0;
  const char *success=member(json,"success");
  if (success && strncmp(success,"true",4)) return;
  if (!u || *u != '{' || !value_end(u) || value_end(u)[-1]!='}') return;
  s->configAccess = AIO_AVAILABLE;
  s->configurada = 1;
  s->servicos = inventory(u,"services",s->servico,32);
  s->addons = inventory(u,"presets",s->addon,AIO_MAX);
  // Counts summarize known schema fields; never copy custom expressions/keys.
  static const char *const keys[8][5] = {
    {"excludedResolutions","requiredResolutions","includedResolutions","preferredResolutions",NULL},
    {"size","bitrate","resultLimits",NULL},
    {"excludedLanguages","requiredLanguages","includedLanguages","preferredLanguages",NULL},
    {"excludeCached","excludeUncached","excludedStreamTypes","requiredStreamTypes",NULL},
    {"excludedRegexPatterns","requiredRegexPatterns","includedRegexPatterns","preferredRegexPatterns",NULL},
    {"sortCriteria",NULL},{"formatter",NULL},{"proxy",NULL}};
  for (int i=0;i<8;i++) for (int j=0;keys[i][j];j++) if (member(u,keys[i][j])) s->regras[i]++;
  memset(s->resumo,0,sizeof s->resumo);
  s->regraCache=boolean(u,"excludeCached",-1); s->regraUncached=boolean(u,"excludeUncached",-1);
  s->resolucaoObrigatoria[0]=s->resolucaoExcluida[0]=s->idiomaPreferido[0]=0;
  summarize(s->resolucaoObrigatoria,128,member(u,"requiredResolutions"));
  summarize(s->resolucaoExcluida,128,member(u,"excludedResolutions"));
  summarize(s->idiomaPreferido,128,member(u,"preferredLanguages"));
  summarize(s->resumo[0],256,member(u,"requiredResolutions"));
  if(!s->resumo[0][0]) summarize(s->resumo[0],256,member(u,"preferredResolutions"));
  if(!s->resumo[0][0]) summarize(s->resumo[0],256,member(u,"excludedResolutions"));
  summarize(s->resumo[2],256,member(u,"preferredLanguages"));
  summarize(s->resumo[5],256,member(member(u,"sortCriteria"),"global"));
  summarize(s->resumo[6],256,member(member(u,"formatter"),"id"));
  // Numeric ranges only; never render custom expressions or proxy addresses.
  const char *limits=member(member(u,"size"),"global");
  summarize(s->resumo[1],256,member(limits,"movies"));
  config_details(s,u);
  aio_diagnose_usenet(origJson, &s->usenet);
}
static void safe_multiline(char *s) {
  if (strstr(s, "://") || strstr(s, "Bearer ") || strstr(s, "apiKey") || strstr(s, "www.")) s[0] = 0;
  for (char *p = s; *p; p++) if ((unsigned char)*p < 32 && *p != '\n') *p = ' ';
}
static int read_int_field(const char *obj, const char *end, const char *key, int fallback) {
  const char *v = member(obj, key);
  if (!v || (end && v >= end) || (!isdigit((unsigned char)*v) && *v != '-')) return fallback;
  return (int)strtol(v, NULL, 10);
}
static double read_num_field(const char *obj, const char *end, const char *key, int *hasVal) {
  const char *v = member(obj, key);
  if (!v || (end && v >= end) || (!isdigit((unsigned char)*v) && *v != '-')) {
    if (hasVal) *hasVal = 0;
    return 0.0;
  }
  if (hasVal) *hasVal = 1;
  return strtod(v, NULL);
}
static void read_scalar_str(const char *v, char *dst, size_t n) {
  if (!dst || !n) return;
  dst[0] = 0;
  if (!v) return;
  if (*v == '"') js_cadeia(v, dst, (unsigned)n);
  else if (!strncmp(v, "true", 4)) snprintf(dst, n, "true");
  else if (!strncmp(v, "false", 5)) snprintf(dst, n, "false");
  else if (isdigit((unsigned char)*v) || *v == '-') {
    const char *e = value_end(v);
    size_t len = e && e > v ? (size_t)(e - v) : 0;
    if (len >= n) len = n - 1;
    memcpy(dst, v, len); dst[len] = 0;
  }
  safe(dst);
}
void aio_status(AioSnapshot *s, const char *json) {
  const char *u = member(json, "data"); if (!u) u = json;
  const char *uEnd = u ? js_fim(u) : NULL;
  js_texto_raiz_em(u, uEnd, "version", s->versaoInstancia, sizeof s->versaoInstancia); safe(s->versaoInstancia);
  js_texto_raiz_em(u, uEnd, "channel", s->canal, sizeof s->canal); safe(s->canal);
  const char *settings = member(u, "settings");
  int disabled = boolean(settings, "searchApiDisabled", -1);
  s->searchAtiva = disabled == 0;
  if (disabled == 1) s->searchAccess = AIO_DISABLED;
  s->p2pInstancia = boolean(settings, "allowP2P", -1);
  read_status_proxy(settings, u, &s->proxyEnabled, &s->proxyForced, NULL, NULL, NULL, 0, NULL, 0);
  const char *pr = member(settings, "presets"); if (!pr) pr = member(u, "presets");
  s->statusPresetCount = pr && *pr == '[' ? count_array(pr) : 0;
  const char *sv = member(settings, "services"); if (!sv) sv = member(u, "services");
  s->statusServiceCount = sv && *sv == '[' ? count_array(sv) : sv && *sv == '{' ? count_object(sv) : 0;
  const char *lim = member(settings, "limits"); if (!lim) lim = member(u, "limits");
  if (!lim) lim = settings;
  const char *lEnd = lim ? js_fim(lim) : NULL;
  int maxAddons = read_int_field(lim, lEnd, "maxAddons", -1);
  int maxCats = read_int_field(lim, lEnd, "maxCatalogs", -1);
  int maxMergedSources = read_int_field(lim, lEnd, "maxMergedCatalogSources", -1);
  if (maxAddons >= 0 && maxCats >= 0) {
    snprintf(s->limitsResumo, sizeof s->limitsResumo, "maxAddons=%d · maxCatalogs=%d", maxAddons, maxCats);
  } else if (maxAddons >= 0 && maxMergedSources >= 0) {
    snprintf(s->limitsResumo, sizeof s->limitsResumo, "maxAddons=%d · maxMergedCatalogSources=%d", maxAddons, maxMergedSources);
  } else if (maxAddons >= 0) {
    snprintf(s->limitsResumo, sizeof s->limitsResumo, "maxAddons=%d", maxAddons);
  } else if (s->proxyForced == 1) {
    snprintf(s->limitsResumo, sizeof s->limitsResumo, "proxyForced=1");
  } else {
    s->limitsResumo[0] = 0;
  }
}
// Endereco de escolha publicado pela instancia: so host e caminho. Com
// usuario, consulta ou fragmento ele pode levar segredo, entao fica de fora.
static int choice_url_ok(const char *v) {
  size_t esq = !strncmp(v, "https://", 8) ? 8 : !strncmp(v, "http://", 7) ? 7 : 0;
  if (!esq || !v[esq] || v[esq] == '/') return 0;
  for (const char *p = v + esq; *p; p++)
    if ((unsigned char)*p <= 32 || strchr("@?#\\\"<>", *p)) return 0;
  return 1;
}
static void choice_label(char *lbl, const char *val) {
  const char *u = strstr(lbl, "://") ? lbl : (!lbl[0] && strstr(val, "://")) ? val : NULL;
  if (u && choice_url_ok(u)) {
    char curto[AIO_CHOICE_ROT];
    snprintf(curto, sizeof curto, "%.*s", (int)sizeof curto - 1, strstr(u, "://") + 3);
    snprintf(lbl, AIO_CHOICE_ROT, "%s", curto);
  } else if (!lbl[0]) snprintf(lbl, AIO_CHOICE_ROT, "%.*s", AIO_CHOICE_ROT - 1, val);
  safe(lbl);
}
static void parse_preset_choices(AioStatusCatalog *cat, const char *ch, AioPresetOption *opt) {
  const char *cp = ch + 1;
  opt->choices = &cat->choicePool[cat->nChoice];
  opt->choiceLabels = &cat->choiceLabelPool[cat->nChoice];
  for (;;) {
    while (isspace((unsigned char)*cp) || *cp == ',') cp++;
    if (!*cp || *cp == ']') break;
    const char *ce = value_end(cp); if (!ce || ce <= cp) break;
    char cbuf[256] = "", lbuf[AIO_CHOICE_ROT] = "";
    if (*cp == '"') js_cadeia(cp, cbuf, sizeof cbuf);
    else if (*cp == '{') {
      js_texto_raiz_em(cp, ce, "value", cbuf, sizeof cbuf);
      js_texto_raiz_em(cp, ce, "label", lbuf, sizeof lbuf);
      if (!cbuf[0] && lbuf[0]) snprintf(cbuf, sizeof cbuf, "%s", lbuf);
    }
    cp = ce;
    if (!strstr(cbuf, "://") || !choice_url_ok(cbuf)) safe(cbuf);
    if (!cbuf[0]) continue;
    // Valor cortado gravaria outra coisa: fora da lista ele e so preservado.
    if (strlen(cbuf) >= AIO_CHOICE_VAL || opt->nChoices >= AIO_PRESET_CHOICES_MAX ||
        cat->nChoice >= AIO_CHOICE_POOL) { opt->choicesOmitidas++; continue; }
    snprintf(cat->choicePool[cat->nChoice], AIO_CHOICE_VAL, "%.*s", AIO_CHOICE_VAL - 1, cbuf);
    choice_label(lbuf, cbuf);
    snprintf(cat->choiceLabelPool[cat->nChoice], AIO_CHOICE_ROT, "%s", lbuf);
    cat->nChoice++; opt->nChoices++;
  }
}
static void parse_preset_option(AioStatusCatalog *cat, const char *o, const char *oEnd,
                                const char *id, const char *grupo, AioPresetOption *opt) {
  memset(opt, 0, sizeof *opt);
  snprintf(opt->id, sizeof opt->id, "%.*s", (int)sizeof opt->id - 1, id);
  snprintf(opt->grupo, sizeof opt->grupo, "%.*s", (int)sizeof opt->grupo - 1, grupo);
  js_texto_raiz_em(o, oEnd, "name", opt->name, sizeof opt->name); safe(opt->name);
  js_texto_raiz_em(o, oEnd, "description", opt->description, sizeof opt->description); safe(opt->description);
  js_texto_raiz_em(o, oEnd, "type", opt->type, sizeof opt->type); safe(opt->type);
  opt->custom = !strcasecmp(opt->type, "select-with-custom");
  opt->vazioApaga = boolean(o, "emptyIsUndefined", 0) == 1;
  opt->secret = boolean(o, "secret", 0) == 1 || private_field(opt->id) ||
                !strcasecmp(opt->type, "password") || !strcasecmp(opt->type, "url") ||
                !strcasecmp(opt->type, "apiKey") || !strcasecmp(opt->type, "oauth");
  opt->required = boolean(o, "required", 0) == 1;
  const char *def = member(o, "default");
  if (opt->custom) {
    // Padrao publico da instancia; "undefined" quer dizer "sem valor".
    char d[256] = "";
    if (def && def < oEnd && *def == '"') js_cadeia(def, d, sizeof d);
    if (strlen(d) < sizeof opt->defaultVal && (!strstr(d, "://") || choice_url_ok(d)))
      snprintf(opt->defaultVal, sizeof opt->defaultVal, "%.*s", (int)sizeof opt->defaultVal - 1, d);
  } else if (!opt->secret && !strstr(opt->id, "Key"))
    read_scalar_str(def, opt->defaultVal, sizeof opt->defaultVal);
  else def = NULL;
  if (def && def < oEnd && strncmp(def, "null", 4) && *def &&
      (!opt->custom || (opt->defaultVal[0] && strcmp(opt->defaultVal, "undefined")))) {
    const char *defEnd = value_end(def);
    size_t defLen = defEnd && defEnd > def ? (size_t)(defEnd - def) : 0;
    if (defLen && defLen < sizeof opt->defaultJson) {
      memcpy(opt->defaultJson, def, defLen);
      opt->defaultJson[defLen] = 0;
      opt->hasDefault = 1;
    }
  }
  const char *con = member(o, "constraints");
  const char *cEnd = con ? js_fim(con) : oEnd;
  opt->minVal = read_num_field(con ? con : o, cEnd, "min", &opt->hasMin);
  opt->maxVal = read_num_field(con ? con : o, cEnd, "max", &opt->hasMax);
  const char *ch = member(o, "options");
  if (ch && ch < oEnd && *ch == '[') parse_preset_choices(cat, ch, opt);
  const char *oa = !strcasecmp(opt->type, "oauth") ? member(o, "oauth") : NULL;
  const char *oaEnd = oa && oa < oEnd && *oa == '{' ? js_fim(oa) : NULL;
  if (oaEnd && cat->nOauth < AIO_OAUTH_MAX) {
    char u[1024] = "";
    js_texto_raiz_em(oa, oaEnd, "authorisationUrl", u, sizeof u);
    if (!strncmp(u, "https://", 8) && strlen(u) < sizeof cat->oauthUrl[0]) {
      snprintf(cat->oauthUrl[cat->nOauth], sizeof cat->oauthUrl[0], "%.*s",
               (int)sizeof cat->oauthUrl[0] - 1, u);
      opt->oauth = ++cat->nOauth;
    }
  }
}
// Campos em sequencia. Secoes e enderecos (Newznab, Xtream) viram um campo por
// subcampo, com o caminho no id, porque o AIOStreams grava um objeto ali.
static void parse_preset_options(AioStatusCatalog *cat, AioMarketplacePreset *mp, const char *lista,
                                 const char *fim, const char *prefixo, const char *grupo, int nivel) {
  const char *op = lista + 1;
  for (;;) {
    while (isspace((unsigned char)*op) || *op == ',') op++;
    if (*op != '{' || op >= fim) break;
    const char *oe = js_fim(op); if (!oe || oe <= op) break;
    char id[96] = "", tipo[24] = "", caminho[192];
    js_texto_raiz_em(op, oe, "id", id, sizeof id); safe_id(id);
    js_texto_raiz_em(op, oe, "type", tipo, sizeof tipo);
    snprintf(caminho, sizeof caminho, "%s%s", prefixo, id);
    const char *sub = member(op, "subOptions");
    if (!id[0] || !strcasecmp(tipo, "socials")) { op = oe; continue; }
    if (strchr(id, '.') || strlen(caminho) >= sizeof mp->options->id) mp->optionsOmitidas++;
    else if (sub && sub < oe && *sub == '[') {
      char nome[48] = "", dentro[194];
      js_texto_raiz_em(op, oe, "name", nome, sizeof nome); safe(nome);
      snprintf(dentro, sizeof dentro, "%s.", caminho);
      if (nivel < 3) parse_preset_options(cat, mp, sub, oe, dentro, nome[0] ? nome : grupo, nivel + 1);
      else mp->optionsOmitidas++;
    } else if (mp->nOptions >= AIO_PRESET_OPT_MAX || cat->nOpt >= AIO_OPT_POOL) mp->optionsOmitidas++;
    else {
      parse_preset_option(cat, op, oe, caminho, grupo, &cat->optPool[cat->nOpt]);
      cat->nOpt++; mp->nOptions++;
    }
    op = oe;
  }
}
static int parse_status_service(const char *service, const char *end, AioStatusService *sv) {
  memset(sv, 0, sizeof *sv);
  char rawId[128] = "";
  int idState = js_texto_raiz_em(service, end, "id", rawId, sizeof rawId)
    ? (copy_status_service_id(sv->id, sizeof sv->id, rawId) ? 1 : -1) : 0;
  js_texto_raiz_em(service, end, "name", sv->name, sizeof sv->name); safe(sv->name);
  const char *creds = member(service, "credentials");
  if (creds && creds < end && *creds == '[') {
    const char *cp = creds + 1;
    while (sv->credCount < AIO_SERVICE_CREDENTIALS_MAX) {
      while (isspace((unsigned char)*cp) || *cp == ',') cp++;
      if (*cp != '{') break;
      const char *ce = js_fim(cp); if (!ce || ce <= cp || ce > end) break;
      js_texto_raiz_em(cp, ce, "id", sv->credKeys[sv->credCount], sizeof sv->credKeys[0]); safe_id(sv->credKeys[sv->credCount]);
      js_texto_raiz_em(cp, ce, "name", sv->credLabels[sv->credCount], sizeof sv->credLabels[0]); safe(sv->credLabels[sv->credCount]);
      char ctype[24] = ""; js_texto_raiz_em(cp, ce, "type", ctype, sizeof ctype);
      sv->credSecret[sv->credCount] = boolean(cp, "secret", 0) == 1 || !strcasecmp(ctype, "password");
      if (sv->credKeys[sv->credCount][0]) sv->credCount++;
      cp = ce;
    }
  }
  return idState;
}

int aio_status_catalog(const char *json, AioStatusCatalog *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  out->searchApiDisabled = out->allowP2P = out->proxyEnabled = out->proxyForced = -1;
  out->defaultProxyEnabled = -1;
  out->maxAddons = out->maxSizeBytes = out->maxFilters = out->maxCatalogs = out->maxMergedCatalogs = out->maxMergedCatalogSources = -1;
  if (!json || !aio_json_valid(json)) return 0;
  const char *u = member(json, "data"); if (!u) u = json;
  const char *uEnd = u ? js_fim(u) : NULL;
  if (!u || *u != '{' || !uEnd) return 0;
  js_texto_raiz_em(u, uEnd, "version", out->version, sizeof out->version); safe(out->version);
  js_texto_raiz_em(u, uEnd, "channel", out->channel, sizeof out->channel); safe(out->channel);
  const char *settings = member(u, "settings");
  out->searchApiDisabled = boolean(settings, "searchApiDisabled", -1);
  out->allowP2P = boolean(settings, "allowP2P", -1);
  read_status_proxy(settings, u, &out->proxyEnabled, &out->proxyForced, &out->defaultProxyEnabled,
                    &out->proxyForcedFields,
                    out->forcedProxyId, sizeof out->forcedProxyId, out->defaultProxyId, sizeof out->defaultProxyId);
  const char *lim = member(settings, "limits"); if (!lim) lim = member(u, "limits");
  if (!lim) lim = settings;
  const char *lEnd = lim ? js_fim(lim) : NULL;
  out->maxAddons = read_int_field(lim, lEnd, "maxAddons", -1);
  out->maxSizeBytes = read_int_field(lim, lEnd, "maxSize", -1);
  out->maxFilters = read_int_field(lim, lEnd, "maxFilters", -1);
  out->maxCatalogs = read_int_field(lim, lEnd, "maxCatalogs", -1);
  out->maxMergedCatalogs = read_int_field(lim, lEnd, "maxMergedCatalogs", -1);
  out->maxMergedCatalogSources = read_int_field(lim, lEnd, "maxMergedCatalogSources", -1);
  const char *presets = member(settings, "presets"); if (!presets) presets = member(u, "presets");
  const char *pp = presets && *presets == '[' ? presets + 1 : NULL;
  while (pp) {
    while (isspace((unsigned char)*pp) || *pp == ',') pp++;
    if (*pp != '{') break;
    const char *pe = js_fim(pp); if (!pe || pe <= pp) break;
    if (out->nPresets >= AIO_MARKETPLACE_MAX) { out->presetsOmitted++; pp = pe; continue; }
    AioMarketplacePreset *mp = &out->presets[out->nPresets];
    memset(mp, 0, sizeof *mp);
    js_texto_raiz_em(pp, pe, "ID", mp->type, sizeof mp->type); if (!mp->type[0]) js_texto_raiz_em(pp, pe, "type", mp->type, sizeof mp->type); safe(mp->type);
    js_texto_raiz_em(pp, pe, "NAME", mp->name, sizeof mp->name); if (!mp->name[0]) js_texto_raiz_em(pp, pe, "name", mp->name, sizeof mp->name); safe(mp->name);
    js_texto_raiz_em(pp, pe, "DESCRIPTION", mp->description, sizeof mp->description); if (!mp->description[0]) js_texto_raiz_em(pp, pe, "description", mp->description, sizeof mp->description); safe(mp->description);
    js_texto_raiz_em(pp, pe, "CATEGORY", mp->category, sizeof mp->category); if (!mp->category[0]) js_texto_raiz_em(pp, pe, "category", mp->category, sizeof mp->category); safe(mp->category);
    mp->builtin = boolean(pp, "BUILTIN", boolean(pp, "builtin", 0)) == 1;
    const char *disabled = member(pp, "DISABLED"); if (!disabled) disabled = member(pp, "disabled");
    if (disabled && disabled < pe && *disabled == '{') {
      const char *de = js_fim(disabled);
      mp->disabled = boolean(disabled, "disabled", 0) == 1 || boolean(disabled, "removed", 0) == 1;
      if (de && de > disabled) {
        js_texto_raiz_em(disabled, de, "reason", mp->disabledReason, sizeof mp->disabledReason);
        if (!mp->disabledReason[0]) js_texto_raiz_em(disabled, de, "message", mp->disabledReason, sizeof mp->disabledReason);
        safe(mp->disabledReason);
      }
    } else {
      mp->disabled = boolean(pp, "DISABLED", boolean(pp, "disabled", 0)) == 1;
      js_texto_raiz_em(pp, pe, "disabledReason", mp->disabledReason, sizeof mp->disabledReason);
      if (!mp->disabledReason[0]) js_texto_raiz_em(pp, pe, "DISABLED_REASON", mp->disabledReason, sizeof mp->disabledReason);
      safe(mp->disabledReason);
    }
    const char *ss = member(pp, "SUPPORTED_SERVICES"); if (!ss) ss = member(pp, "supportedServices");
    if (ss && ss < pe && *ss == '[') {
      const char *sp = ss + 1;
      while (mp->nServices < AIO_PRESET_SERVICES_MAX) {
        while (isspace((unsigned char)*sp) || *sp == ',') sp++;
        if (*sp != '"') break;
        const char *se = value_end(sp); if (!se || se <= sp) break;
        char sbuf[32] = ""; js_cadeia(sp, sbuf, sizeof sbuf); safe(sbuf);
        if (sbuf[0]) snprintf(mp->supportedServices[mp->nServices++], sizeof mp->supportedServices[0], "%s", sbuf);
        sp = se;
      }
    }
    const char *sr = member(pp, "SUPPORTED_RESOURCES"); if (!sr) sr = member(pp, "supportedResources");
    if (sr && sr < pe && *sr == '[') {
      mp->hasSupportedResources = 1;
      const char *rp = sr + 1;
      while (mp->nResources < AIO_PRESET_RESOURCES_MAX) {
        while (isspace((unsigned char)*rp) || *rp == ',') rp++;
        if (*rp != '"') break;
        const char *re = value_end(rp); if (!re || re <= rp) break;
        char rbuf[24] = ""; js_cadeia(rp, rbuf, sizeof rbuf); safe(rbuf);
        if (rbuf[0]) snprintf(mp->supportedResources[mp->nResources++], sizeof mp->supportedResources[0], "%s", rbuf);
        rp = re;
      }
    }
    const char *st = member(pp, "SUPPORTED_TYPES");
    if (!st) st = member(pp, "supportedTypes");
    if (!st) st = member(pp, "types");
    if (st && st < pe && *st == '[') {
      mp->hasSupportedTypes = 1;
      const char *tp = st + 1;
      while (*tp) {
        while (isspace((unsigned char)*tp) || *tp == ',') tp++;
        if (*tp != '"') break;
        const char *te = value_end(tp); if (!te || te <= tp) break;
        char tbuf[24] = ""; js_cadeia(tp, tbuf, sizeof tbuf); safe(tbuf);
        if (tbuf[0]) {
          if (mp->nTypes < AIO_PRESET_TYPES_MAX) {
            snprintf(mp->supportedTypes[mp->nTypes++], sizeof mp->supportedTypes[0], "%s", tbuf);
          }
          if (!strcasecmp(tbuf, "movie")) mp->supportedTypesMask |= AIO_MTYPE_MOVIE;
          else if (!strcasecmp(tbuf, "series")) mp->supportedTypesMask |= AIO_MTYPE_SERIES;
          else if (!strcasecmp(tbuf, "anime")) mp->supportedTypesMask |= AIO_MTYPE_ANIME;
        }
        tp = te;
      }
    }
    const char *opts = member(pp, "OPTIONS"); if (!opts) opts = member(pp, "options");
    if (opts && opts < pe && *opts == '[') {
      mp->options = &out->optPool[out->nOpt];
      parse_preset_options(out, mp, opts, pe, "", "", 0);
    }
    if (mp->type[0]) out->nPresets++;
    pp = pe;
  }
  const char *svcs = member(settings, "services"); if (!svcs) svcs = member(u, "services");
  if (svcs && svcs < uEnd && *svcs == '[') {
    const char *svp = svcs + 1;
    while (out->nServices < AIO_STATUS_SERVICES_MAX) {
      while (isspace((unsigned char)*svp) || *svp == ',') svp++;
      if (*svp != '{') break;
      const char *sve = js_fim(svp); if (!sve || sve <= svp || sve > uEnd) break;
      AioStatusService *sv = &out->services[out->nServices];
      if (parse_status_service(svp, sve, sv) > 0) out->nServices++;
      svp = sve;
    }
  } else if (svcs && svcs < uEnd && *svcs == '{') {
    const char *svp = svcs + 1;
    while (out->nServices < AIO_STATUS_SERVICES_MAX) {
      while (isspace((unsigned char)*svp) || *svp == ',') svp++;
      if (*svp != '"') break;
      char key[128] = "";
      const char *keyEnd = value_end(svp);
      if (!keyEnd || keyEnd <= svp || !js_cadeia(svp, key, sizeof key)) break;
      svp = keyEnd;
      while (isspace((unsigned char)*svp)) svp++;
      if (*svp++ != ':') break;
      while (isspace((unsigned char)*svp)) svp++;
      if (*svp != '{') {
        const char *ve = value_end(svp);
        if (!ve || ve <= svp) break;
        svp = ve;
        continue;
      }
      const char *sve = js_fim(svp); if (!sve || sve <= svp || sve > uEnd) break;
      AioStatusService *sv = &out->services[out->nServices];
      int idState = parse_status_service(svp, sve, sv);
      if (idState == 0 && copy_status_service_id(sv->id, sizeof sv->id, key)) idState = 1;
      if (idState > 0) out->nServices++;
      svp = sve;
    }
  }
  out->loaded = 1;
  return 1;
}
int aio_parse_catalogs(const char *json, AioRemoteCatalogList *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !aio_json_valid(json) || !boolean(json, "success", 1)) return 0;
  const char *d = member(json, "data"); if (!d) d = json;
  const char *arr = (d && *d == '[') ? d : member(d, "catalogs");
  if (!arr || *arr != '[') return 0;
  const char *p = arr + 1;
  while (p) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '{') break;
    const char *e = js_fim(p); if (!e || e <= p) break;
    if (out->count >= AIO_REMOTE_CAT_MAX) { out->omitted++; p = e; continue; }
    AioRemoteCatalog *c = &out->items[out->count];
    memset(c, 0, sizeof *c);
    js_texto_raiz_em(p, e, "id", c->id, sizeof c->id); safe(c->id);
    js_texto_raiz_em(p, e, "type", c->type, sizeof c->type); safe(c->type);
    js_texto_raiz_em(p, e, "name", c->name, sizeof c->name); safe(c->name);
    js_texto_raiz_em(p, e, "addonName", c->addonName, sizeof c->addonName);
    if (!c->addonName[0]) js_texto_raiz_em(p, e, "addon", c->addonName, sizeof c->addonName);
    safe(c->addonName);
    js_texto_raiz_em(p, e, "originalId", c->originalId, sizeof c->originalId); safe(c->originalId);
    c->enabled = boolean(p, "enabled", 1);
    c->hideable = boolean(p, "hideable", 1);
    if (c->id[0] && c->type[0]) {
      if (!c->name[0]) memcpy(c->name, c->id, strlen(c->id) + 1);
      out->count++;
    }
    p = e;
  }
  out->ok = 1;
  return 1;
}
int aio_parse_format_preview(const char *json, AioFormatPreview *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !aio_json_valid(json) || !boolean(json, "success", 0)) return 0;
  const char *d = member(json, "data"); if (!d || *d != '{') d = json;
  const char *nv = member(d, "name"), *dv = member(d, "description");
  if (!nv && !dv) return 0;
  if (nv) { js_cadeia_linhas(nv, out->name, sizeof out->name); safe_multiline(out->name); }
  if (dv) { js_cadeia_linhas(dv, out->description, sizeof out->description); safe_multiline(out->description); }
  out->ok = 1;
  return 1;
}
int aio_parse_health_test(const char *json, AioHealthResult *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !aio_json_valid(json) || !boolean(json, "success", 0)) return 0;
  const char *d = member(json, "data"); if (!d) d = json;
  if (d && *d == '{' && !member(d, "results") && !member(d, "checks")) {
    AioHealthItem *it = &out->items[0];
    const char *e = js_fim(d);
    if (!e) return 0;
    snprintf(it->name, sizeof it->name, "%s", "#1");
    it->ok = boolean(d, "ok", 0) == 1;
    int hasMs = 0;
    it->elapsedMs = read_num_field(d, e, "latencyMs", &hasMs);
    if (!hasMs) it->elapsedMs = -1;
    js_texto_raiz_em(d, e, "error", it->message, sizeof it->message);
    if (!it->message[0]) { double st = read_num_field(d, e, "status", &hasMs); if (hasMs) snprintf(it->message, sizeof it->message, "%d", (int)st); }
    safe(it->message);
    out->count = 1; out->passed = it->ok; out->failed = !it->ok; if (it->elapsedMs > 0) out->totalMs = it->elapsedMs;
    out->ok = 1;
    return 1;
  }
  const char *arr = (d && *d == '[') ? d : member(d, "results");
  if (!arr) arr = member(d, "checks");
  if (!arr || *arr != '[') return 0;
  const char *p = arr + 1;
  while (p && out->count < AIO_HEALTH_MAX) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '{') break;
    const char *e = js_fim(p); if (!e || e <= p) break;
    AioHealthItem *it = &out->items[out->count];
    memset(it, 0, sizeof *it);
    js_texto_raiz_em(p, e, "name", it->name, sizeof it->name);
    if (!it->name[0]) js_texto_raiz_em(p, e, "addon", it->name, sizeof it->name);
    if (!it->name[0]) js_texto_raiz_em(p, e, "id", it->name, sizeof it->name);
    safe(it->name);
    js_texto_raiz_em(p, e, "status", it->status, sizeof it->status); safe(it->status);
    js_texto_raiz_em(p, e, "message", it->message, sizeof it->message);
    if (!it->message[0]) js_texto_raiz_em(p, e, "error", it->message, sizeof it->message);
    safe(it->message);
    int hasMs = 0;
    it->elapsedMs = read_num_field(p, e, "elapsedMs", &hasMs);
    if (!hasMs) it->elapsedMs = read_num_field(p, e, "latencyMs", &hasMs);
    if (!hasMs) it->elapsedMs = -1;
    int bOk = boolean(p, "ok", -1);
    if (bOk < 0) bOk = boolean(p, "healthy", -1);
    if (bOk < 0) bOk = boolean(p, "success", -1);
    if (bOk < 0 && it->status[0]) {
      bOk = (!strcasecmp(it->status, "ok") || !strcasecmp(it->status, "healthy") || !strcasecmp(it->status, "pass")) ? 1 : 0;
    }
    it->ok = (bOk == 1);
    if (it->name[0]) {
      if (it->ok) out->passed++; else out->failed++;
      if (it->elapsedMs > 0) out->totalMs += it->elapsedMs;
      out->count++;
    }
    p = e;
  }
  out->ok = 1;
  return 1;
}
static int contains_ci(const char *hay, const char *needle) {
  if (!hay || !needle || !*needle) return 0;
  size_t nlen = strlen(needle);
  for (; *hay; hay++) {
    size_t i = 0;
    while (i < nlen && hay[i] &&
           tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) {
      i++;
    }
    if (i == nlen) return 1;
  }
  return 0;
}
static int hex_val(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  return -1;
}
static int is_unicode_ws(unsigned cp) {
  return (cp >= 0x0009 && cp <= 0x000D) || cp == 0x0020 || cp == 0x0085 ||
         cp == 0x00A0 || cp == 0x1680 || (cp >= 0x2000 && cp <= 0x200A) ||
         cp == 0x2028 || cp == 0x2029 || cp == 0x202F || cp == 0x205F ||
         cp == 0x3000 || cp == 0xFEFF;
}
static int is_nonempty_json_str(const char *v) {
  if (!v || *v != '"') return 0;
  for (v++; *v && *v != '"'; ) {
    if (*v == '\\') {
      v++;
      if (!*v) return 0;
      if (*v == 't' || *v == 'n' || *v == 'r' || *v == 'f') { v++; continue; }
      if (*v == 'u') {
        unsigned cp = 0;
        int k, d;
        v++;
        for (k = 0; k < 4; k++) {
          if (!v[k] || (d = hex_val(v[k])) < 0) return 0;
          cp = (cp << 4) | (unsigned)d;
        }
        v += 4;
        if (is_unicode_ws(cp)) continue;
        return 1;
      }
      return 1;
    }
    {
      unsigned char c0 = (unsigned char)*v;
      if (c0 >= 0xC2 && c0 <= 0xDF && ((unsigned char)v[1] & 0xC0) == 0x80) {
        unsigned cp = ((unsigned)(c0 & 0x1F) << 6) | ((unsigned)v[1] & 0x3F);
        v += 2;
        if (is_unicode_ws(cp)) continue;
        return 1;
      }
      if (c0 >= 0xE0 && c0 <= 0xEF &&
          ((unsigned char)v[1] & 0xC0) == 0x80 && ((unsigned char)v[2] & 0xC0) == 0x80 &&
          !(c0 == 0xE0 && (unsigned char)v[1] < 0xA0)) {
        unsigned cp = ((unsigned)(c0 & 0x0F) << 12) |
                      (((unsigned)v[1] & 0x3F) << 6) |
                      ((unsigned)v[2] & 0x3F);
        v += 3;
        if (is_unicode_ws(cp)) continue;
        return 1;
      }
      if (!isspace(c0)) return 1;
      v++;
    }
  }
  return 0;
}
static int has_nonempty_str(const char *obj, const char *key) {
  return is_nonempty_json_str(member(obj, key));
}
static void wipe_local(void *p, size_t n) {
  volatile unsigned char *v = p;
  while (n--) *v++ = 0;
}
static int is_valid_port(const char *p, const char *end) {
  if (!p || !end || p >= end || end - p > 5) return 0;
  unsigned long port = 0;
  for (const char *c = p; c < end; c++) {
    if (!isdigit((unsigned char)*c)) return 0;
    port = port * 10 + (unsigned long)(*c - '0');
  }
  return port >= 1 && port <= 65535;
}
static int is_valid_ipv4(const char *p, const char *end) {
  if (!p || !end || p >= end) return 0;
  for (int seg = 0; seg < 4; seg++) {
    if (p >= end || !isdigit((unsigned char)*p)) return 0;
    const char *start = p;
    unsigned val = 0;
    while (p < end && isdigit((unsigned char)*p)) {
      val = val * 10u + (unsigned)(*p - '0');
      if (val > 255u) return 0;
      p++;
    }
    if ((p - start) > 1 && *start == '0') return 0;
    if (seg < 3) {
      if (p >= end || *p != '.') return 0;
      p++;
    }
  }
  return p == end;
}
static int is_valid_ipv6(const char *p, const char *end) {
  if (!p || !end || p >= end) return 0;
  int groups = 0, compressed = 0;
  while (p < end) {
    if (*p == ':') {
      if (p + 1 >= end || p[1] != ':' || compressed) return 0;
      compressed = 1;
      p += 2;
      if (p == end) break;
      if (*p == ':') return 0;
      continue;
    }
    const char *g = p;
    while (p < end && *p != ':') p++;
    if (memchr(g, '.', (size_t)(p - g)) != NULL) {
      if (p != end || !is_valid_ipv4(g, end)) return 0;
      groups += 2;
      if (groups > 8) return 0;
      break;
    }
    if (p - g < 1 || p - g > 4) return 0;
    for (const char *c = g; c < p; c++) {
      if (!isxdigit((unsigned char)*c)) return 0;
    }
    if (++groups > 8) return 0;
    if (p < end) {
      if (p + 1 >= end) return 0;
      if (p[1] != ':') p++;
    }
  }
  return compressed ? (groups < 8) : (groups == 8);
}
static int decode_strict_url_json_str(const char *v, const char *end, char *buf, size_t cap,
                                      size_t *outLenOut) {
  if (!v || !end || !buf || cap < 2 || *v != '"' || end <= v + 2 || end[-1] != '"') return 0;
  size_t outLen = 0;
  const char *limit = end - 1;
  for (const char *p = v + 1; p < limit; ) {
    unsigned char ch = (unsigned char)*p;
    if (ch == '\\') {
      p++;
      if (p >= limit) return 0;
      if (*p == '/') {
        ch = '/';
        p++;
      } else if (*p == 'u') {
        if (p + 5 > limit) return 0;
        unsigned cp = 0;
        for (int k = 1; k <= 4; k++) {
          int d = hex_val(p[k]);
          if (d < 0) return 0;
          cp = (cp << 4) | (unsigned)d;
        }
        if (cp <= 32u || cp >= 127u || cp == '\\' || cp == '"') return 0;
        ch = (unsigned char)cp;
        p += 5;
      } else {
        return 0;
      }
    } else {
      if (ch <= 32u || ch >= 127u || ch == '\\' || ch == '"') return 0;
      p++;
    }
    if (outLen + 1 >= cap) return 0;
    buf[outLen++] = (char)ch;
  }
  buf[outLen] = 0;
  if (outLenOut) *outLenOut = outLen;
  return outLen > 0;
}
static int is_valid_bridge_endpoint_json_str(const char *v) {
  if (!v || *v != '"') return 0;
  const char *end = value_end(v);
  if (!end || end <= v + 2 || end[-1] != '"') return 0;
  size_t rawLen = (size_t)(end - v);
  if (rawLen > 16384) return 0;

  char stack[1024];
  char *heap = NULL;
  size_t cap = rawLen + 1;
  char *buf = (cap <= sizeof stack) ? stack : (heap = malloc(cap));
  if (!buf) return 0;
  int ok = 0;
  size_t bufLen = 0;
  if (decode_strict_url_json_str(v, end, buf, cap, &bufLen)) {
    size_t prefix = (bufLen > 8 && !strncasecmp(buf, "https://", 8)) ? 8 :
                    (bufLen > 7 && !strncasecmp(buf, "http://", 7)) ? 7 : 0;
    if (prefix) {
      const char *bufEnd = buf + bufLen;
      const char *auth = buf + prefix;
      const char *authEnd = auth;
      while (authEnd < bufEnd && !strchr("/?#", *authEnd)) authEnd++;
      if (authEnd > auth) {
        const char *host = auth;
        const char *at = memchr(auth, '@', (size_t)(authEnd - auth));
        int userOk = 1;
        if (at) {
          if (at == auth || memchr(at + 1, '@', (size_t)(authEnd - (at + 1)))) userOk = 0;
          host = at + 1;
        }
        if (userOk && host < authEnd) {
          if (*host == '[') {
            const char *rb = memchr(host + 1, ']', (size_t)(authEnd - (host + 1)));
            if (rb && is_valid_ipv6(host + 1, rb)) {
              if (rb + 1 == authEnd) ok = 1;
              else if (rb[1] == ':' && is_valid_port(rb + 2, authEnd)) ok = 1;
            }
          } else {
            const char *colon = memchr(host, ':', (size_t)(authEnd - host));
            const char *hostEnd = colon ? colon : authEnd;
            int portOk = !colon || (!memchr(colon + 1, ':', (size_t)(authEnd - (colon + 1))) &&
                                     is_valid_port(colon + 1, authEnd));
            if (hostEnd > host && hostEnd[-1] == '.') hostEnd--;
            if (portOk && hostEnd > host &&
                isalnum((unsigned char)host[0]) && isalnum((unsigned char)hostEnd[-1])) {
              int hOk = 1, dotCount = 0, numericDotted = 1;
              for (const char *c = host; c < hostEnd; c++) {
                if (!(isalnum((unsigned char)*c) || *c == '.' || *c == '-')) { hOk = 0; break; }
                if (*c == '.') {
                  dotCount++;
                  if (c + 1 < hostEnd && c[1] == '.') { hOk = 0; break; }
                } else if (!isdigit((unsigned char)*c)) {
                  numericDotted = 0;
                }
              }
              if (hOk && numericDotted && dotCount == 3 && !is_valid_ipv4(host, hostEnd)) hOk = 0;
              ok = hOk;
            }
          }
        }
      }
    }
  }
  wipe_local(buf, cap);
  free(heap);
  return ok;
}
static int has_any_valid_endpoint(const char *obj, const char *const *keys) {
  if (!obj || *obj != '{' || !keys) return 0;
  for (int i = 0; keys[i]; i++) {
    if (is_valid_bridge_endpoint_json_str(member(obj, keys[i]))) return 1;
  }
  return 0;
}
static int has_any_nonempty_str(const char *obj, const char *const *keys) {
  if (!obj || *obj != '{' || !keys) return 0;
  for (int i = 0; keys[i]; i++) {
    if (has_nonempty_str(obj, keys[i])) return 1;
  }
  return 0;
}
static int has_any_present_key(const char *obj, const char *const *keys) {
  if (!obj || *obj != '{' || !keys) return 0;
  for (int i = 0; keys[i]; i++) {
    if (member(obj, keys[i]) != NULL) return 1;
  }
  return 0;
}
static int str_field_eq_ci(const char *obj, const char *key, const char *want) {
  const char *v = member(obj, key);
  if (!v || *v != '"' || !want) return 0;
  char buf[64] = "";
  if (!js_cadeia(v, buf, sizeof buf)) return 0;
  char *s = buf;
  while (*s && isspace((unsigned char)*s)) s++;
  size_t len = strlen(s);
  while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = 0;
  return !strcasecmp(s, want);
}
static int arr_field_contains_ci(const char *obj, const char *key, const char *want) {
  const char *arr = member(obj, key);
  if (!arr || *arr != '[' || !want) return 0;
  const char *end = js_fim(arr);
  if (!end) return 0;
  for (const char *p = arr + 1; p < end - 1; ) {
    while (p < end - 1 && (isspace((unsigned char)*p) || *p == ',')) p++;
    if (p >= end - 1 || *p == ']') break;
    if (*p == '"') {
      char item[64] = "";
      if (js_cadeia(p, item, sizeof item) && contains_ci(item, want)) return 1;
    }
    const char *next = value_end(p);
    if (!next || next <= p) break;
    p = next;
  }
  return 0;
}
enum { USENET_CFG_MISSING = 0, USENET_CFG_UNCERTAIN = 1, USENET_CFG_CONFIRMED = 2 };
static int torbox_usenet_capability(const char *svc, const char *creds, const char *opts) {
  const char *objs[3] = { svc, creds, opts };
  int confirmed = 0;
  for (int i = 0; i < 3; i++) {
    const char *o = objs[i];
    if (!o || *o != '{') continue;
    if (boolean(o, "usenet", -1) == 0 || boolean(o, "enableUsenet", -1) == 0 ||
        boolean(o, "usenetEnabled", -1) == 0 || boolean(o, "hasUsenet", -1) == 0 ||
        boolean(o, "pro", -1) == 0 || boolean(o, "isPro", -1) == 0) {
      return -1;
    }
    if (str_field_eq_ci(o, "plan", "free") || str_field_eq_ci(o, "plan", "essential") ||
        str_field_eq_ci(o, "plan", "standard") || str_field_eq_ci(o, "plan", "basic") ||
        str_field_eq_ci(o, "tier", "free") || str_field_eq_ci(o, "tier", "essential") ||
        str_field_eq_ci(o, "tier", "standard") || str_field_eq_ci(o, "tier", "basic") ||
        str_field_eq_ci(o, "subscription", "free") || str_field_eq_ci(o, "subscription", "essential") ||
        str_field_eq_ci(o, "subscription", "standard") || str_field_eq_ci(o, "subscription", "basic")) {
      return -1;
    }
    if (boolean(o, "usenet", -1) == 1 || boolean(o, "enableUsenet", -1) == 1 ||
        boolean(o, "usenetEnabled", -1) == 1 || boolean(o, "hasUsenet", -1) == 1 ||
        boolean(o, "pro", -1) == 1 || boolean(o, "isPro", -1) == 1 ||
        str_field_eq_ci(o, "plan", "pro") || str_field_eq_ci(o, "plan", "torbox_pro") ||
        str_field_eq_ci(o, "plan", "torbox-pro") ||
        str_field_eq_ci(o, "tier", "pro") || str_field_eq_ci(o, "tier", "torbox_pro") ||
        str_field_eq_ci(o, "tier", "torbox-pro") ||
        str_field_eq_ci(o, "subscription", "pro") || str_field_eq_ci(o, "subscription", "torbox_pro") ||
        str_field_eq_ci(o, "subscription", "torbox-pro") ||
        arr_field_contains_ci(o, "capabilities", "usenet") || arr_field_contains_ci(o, "capabilities", "nzb") ||
        arr_field_contains_ci(o, "features", "usenet") || arr_field_contains_ci(o, "features", "nzb")) {
      confirmed = 1;
    }
  }
  return confirmed ? 1 : 0;
}
static int classify_bridge_cfg(const char *entry, const char *creds, const char *opts,
                               const char *const *epKeys, const char *const *authKeys,
                               int allowUserPass) {
  int hasEp = has_any_valid_endpoint(creds, epKeys) ||
              has_any_valid_endpoint(opts, epKeys) ||
              has_any_valid_endpoint(entry, epKeys);
  if (!hasEp) return USENET_CFG_MISSING;

  int hasAuth = has_any_nonempty_str(creds, authKeys) ||
                has_any_nonempty_str(opts, authKeys) ||
                has_any_nonempty_str(entry, authKeys);
  const char *rawCred = entry ? member(entry, "credentials") : NULL;
  if (!hasAuth && rawCred && *rawCred == '"' && is_nonempty_json_str(rawCred)) hasAuth = 1;
  if (!hasAuth && allowUserPass) {
    int hasUser = has_nonempty_str(creds, "username") ||
                  has_nonempty_str(opts, "username") ||
                  has_nonempty_str(entry, "username");
    int hasPass = has_nonempty_str(creds, "password") ||
                  has_nonempty_str(opts, "password") ||
                  has_nonempty_str(entry, "password");
    if (hasUser && hasPass) hasAuth = 1;
  }
  if (hasAuth) return USENET_CFG_CONFIRMED;

  static const char *const kUserPassKeys[] = { "username", "password", NULL };
  int explicitBlankAuth = has_any_present_key(creds, authKeys) ||
                          has_any_present_key(opts, authKeys) ||
                          has_any_present_key(entry, authKeys);
  if (allowUserPass && (has_any_present_key(creds, kUserPassKeys) ||
                        has_any_present_key(opts, kUserPassKeys) ||
                        has_any_present_key(entry, kUserPassKeys))) {
    explicitBlankAuth = 1;
  }
  if (rawCred && *rawCred != '{') explicitBlankAuth = 1;
  return explicitBlankAuth ? USENET_CFG_MISSING : USENET_CFG_UNCERTAIN;
}
static int classify_easynews_cfg(const char *entry, const char *creds, const char *opts) {
  static const char *const kTokKeys[] = { "apiKey", "token", "authToken", NULL };
  static const char *const kUserPassKeys[] = { "username", "password", NULL };
  static const char *const kUrlKeys[] = {
    "url", "publicUrl", "baseUrl", "endpoint", "manifestUrl", "transportUrl", NULL
  };
  int hasUser = has_nonempty_str(creds, "username") ||
                has_nonempty_str(opts, "username") ||
                has_nonempty_str(entry, "username");
  int hasPass = has_nonempty_str(creds, "password") ||
                has_nonempty_str(opts, "password") ||
                has_nonempty_str(entry, "password");
  int hasTok = has_any_nonempty_str(creds, kTokKeys) ||
               has_any_nonempty_str(opts, kTokKeys) ||
               has_any_nonempty_str(entry, kTokKeys);
  if ((hasUser && hasPass) || hasTok) return USENET_CFG_CONFIRMED;

  int explicitBlankAuth = has_any_present_key(creds, kTokKeys) ||
                          has_any_present_key(opts, kTokKeys) ||
                          has_any_present_key(entry, kTokKeys) ||
                          has_any_present_key(creds, kUserPassKeys) ||
                          has_any_present_key(opts, kUserPassKeys) ||
                          has_any_present_key(entry, kUserPassKeys);
  const char *rawCred = entry ? member(entry, "credentials") : NULL;
  if (rawCred && *rawCred != '{') explicitBlankAuth = 1;
  if (!explicitBlankAuth &&
      (has_any_valid_endpoint(creds, kUrlKeys) ||
       has_any_valid_endpoint(opts, kUrlKeys) ||
       has_any_valid_endpoint(entry, kUrlKeys))) {
    return USENET_CFG_UNCERTAIN;
  }
  return USENET_CFG_MISSING;
}
static const char *canonical_usenet_label(const char *raw, int isNntp) {
  if (isNntp || contains_ci(raw, "nntp")) return "NNTP";
  if (contains_ci(raw, "nzbhydra")) return "NZBHydra";
  if (contains_ci(raw, "nzbgeek")) return "NZBGeek";
  if (contains_ci(raw, "nzbfinder")) return "NZBFinder";
  if (contains_ci(raw, "drunkenslug")) return "DrunkenSlug";
  if (contains_ci(raw, "sabnzbd")) return "SABnzbd";
  if (contains_ci(raw, "nzbget")) return "NZBGet";
  if (contains_ci(raw, "prowlarr")) return "Prowlarr";
  if (contains_ci(raw, "jackett")) return "Jackett";
  if (contains_ci(raw, "torbox")) return "TorBox Search";
  if (contains_ci(raw, "stremthru")) return "StremThru";
  if (contains_ci(raw, "mediafusion")) return "MediaFusion";
  if (contains_ci(raw, "comet")) return "Comet";
  if (contains_ci(raw, "newznab")) return "Newznab";
  if (contains_ci(raw, "nzb")) return "NZB";
  return "Usenet";
}
static void append_unique_csv(char *dst, size_t cap, const char *label) {
  if (!dst || cap < 2 || !label || !*label) return;
  char tok[64];
  snprintf(tok, sizeof tok, "%s", label);
  safe(tok);
  char *s = tok;
  while (*s && isspace((unsigned char)*s)) s++;
  size_t tlen = strlen(s);
  while (tlen > 0 && isspace((unsigned char)s[tlen - 1])) s[--tlen] = 0;
  if (!tlen) return;
  const char *p = dst;
  while (*p) {
    while (*p == ' ' || *p == ',') p++;
    if (!*p) break;
    const char *e = p;
    while (*e && *e != ',') e++;
    const char *te = e;
    while (te > p && isspace((unsigned char)te[-1])) te--;
    if ((size_t)(te - p) == tlen && !strncasecmp(p, s, tlen)) return;
    p = *e ? e + 1 : e;
  }
  size_t dlen = strlen(dst);
  if (dlen >= cap - 1) return;
  if (dlen > 0) {
    if (cap - dlen <= 3) return;
    snprintf(dst + dlen, cap - dlen, ", %s", s);
  } else {
    snprintf(dst, cap, "%s", s);
  }
}
typedef struct {
  int hasTorboxConfirmed;
  int hasTorboxUncertain;
  int hasTorboxUnconfigured;
  int hasConfirmedDedicatedBridge;
  int hasConfirmedNzbBridge;
  int hasConfirmedEasynews;
  int hasUncertainDedicatedBridge;
  int hasUncertainNzbBridge;
  int hasUncertainEasynews;
  char uncertainBridges[96];
  char unconfiguredBridges[96];
} UsenetDiagAcc;

static void resolve_entry_objs(const char *p, const char **credsOut, const char **optsOut) {
  const char *creds = member(p, "credentials");
  if (!creds || *creds != '{') creds = member(p, "credential");
  if (!creds || *creds != '{') creds = NULL;
  const char *opts = member(p, "options");
  if (!opts || *opts != '{') opts = NULL;
  *credsOut = creds;
  *optsOut = opts;
}

static void record_nzb_bridge_state(UsenetDiagAcc *acc, AioUsenetDiag *out,
                                    const char *label, int st) {
  if (st == USENET_CFG_CONFIRMED) {
    acc->hasConfirmedDedicatedBridge = 1;
    acc->hasConfirmedNzbBridge = 1;
    out->bridgeCount++;
    append_unique_csv(out->bridges, sizeof out->bridges, label);
  } else if (st == USENET_CFG_UNCERTAIN) {
    acc->hasUncertainDedicatedBridge = 1;
    acc->hasUncertainNzbBridge = 1;
    out->uncertainBridgeCount++;
    append_unique_csv(acc->uncertainBridges, sizeof acc->uncertainBridges, label);
  } else {
    out->unconfiguredBridgeCount++;
    append_unique_csv(acc->unconfiguredBridges, sizeof acc->unconfiguredBridges, label);
  }
}

static void record_easynews_state(UsenetDiagAcc *acc, AioUsenetDiag *out, int st) {
  if (st == USENET_CFG_CONFIRMED) {
    acc->hasConfirmedEasynews = 1;
  } else if (st == USENET_CFG_UNCERTAIN) {
    acc->hasUncertainEasynews = 1;
    out->uncertainBridgeCount++;
    append_unique_csv(acc->uncertainBridges, sizeof acc->uncertainBridges, "Easynews");
  } else {
    out->unconfiguredBridgeCount++;
    append_unique_csv(acc->unconfiguredBridges, sizeof acc->unconfiguredBridges, "Easynews");
  }
}

int aio_diagnose_usenet(const char *json, AioUsenetDiag *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !*json || !aio_json_valid(json)) return 0;
  const char *root = json;
  while (isspace((unsigned char)*root)) root++;
  if (*root != '{') return 0;
  const char *ud = member(root, "userData");
  if (!ud || *ud != '{') {
    const char *d = member(root, "data");
    if (d && *d == '{') {
      ud = member(d, "userData");
      if (!ud || *ud != '{') ud = d;
    }
  }
  if (ud && *ud == '{') root = ud;

  static const char *const kWebdavEp[] = {
    "url", "publicUrl", "webdavUrl", "baseUrl", "endpoint",
    "nzbdavUrl", "altmountUrl", "manifestUrl", "transportUrl", NULL
  };
  static const char *const kWebdavAuth[] = {
    "apiKey", "aiostreamsAuth", "authToken", "token", "storeToken", NULL
  };
  static const char *const kStremthruEp[] = {
    "url", "publicUrl", "baseUrl", "endpoint", "stremthruUrl",
    "manifestUrl", "transportUrl", NULL
  };
  static const char *const kStremthruAuth[] = {
    "authToken", "apiKey", "token", "storeToken", "aiostreamsAuth", NULL
  };

  UsenetDiagAcc acc;
  memset(&acc, 0, sizeof acc);

  const char *arr = member(root, "services");
  if (arr && *arr == '[') {
    const char *p = arr + 1;
    while (p && *p) {
      while (isspace((unsigned char)*p) || *p == ',') p++;
      if (*p != '{') break;
      const char *e = js_fim(p); if (!e || e <= p) break;
      if (boolean(p, "enabled", 0) == 1) {
        char sid[48] = "";
        js_texto_raiz_em(p, e, "id", sid, sizeof sid);
        safe_id(sid);
        const char *creds = NULL, *opts = NULL;
        resolve_entry_objs(p, &creds, &opts);

        if (!strcasecmp(sid, "torbox") || !strcasecmp(sid, "torbox_pro") ||
            !strcasecmp(sid, "torbox-pro") || !strcasecmp(sid, "torbox_usenet")) {
          static const char *const kTbCred[] = { "apiKey", "token", "authToken", NULL };
          int hasCred = has_any_nonempty_str(creds, kTbCred) ||
                        has_any_nonempty_str(opts, kTbCred) ||
                        has_any_nonempty_str(p, kTbCred);
          if (!hasCred) {
            const char *rawCred = member(p, "credentials");
            if (rawCred && *rawCred == '"' && is_nonempty_json_str(rawCred)) hasCred = 1;
          }
          int cap = torbox_usenet_capability(p, creds, opts);
          if ((!strcasecmp(sid, "torbox_pro") || !strcasecmp(sid, "torbox-pro") ||
               !strcasecmp(sid, "torbox_usenet")) && cap >= 0) {
            cap = 1;
          }
          if (!hasCred) {
            acc.hasTorboxUnconfigured = 1;
          } else if (cap > 0) {
            acc.hasTorboxConfirmed = 1;
            acc.hasConfirmedNzbBridge = 1;
          } else if (cap == 0) {
            acc.hasTorboxUncertain = 1;
          }
        } else if (!strcasecmp(sid, "nzbdav")) {
          record_nzb_bridge_state(&acc, out, "NzbDAV",
            classify_bridge_cfg(p, creds, opts, kWebdavEp, kWebdavAuth, 1));
        } else if (!strcasecmp(sid, "altmount")) {
          record_nzb_bridge_state(&acc, out, "AltMount",
            classify_bridge_cfg(p, creds, opts, kWebdavEp, kWebdavAuth, 1));
        } else if (!strcasecmp(sid, "stremthru_newz") || !strcasecmp(sid, "stremthru-newz")) {
          record_nzb_bridge_state(&acc, out, "StremThru Newz",
            classify_bridge_cfg(p, creds, opts, kStremthruEp, kStremthruAuth, 1));
        } else if (!strcasecmp(sid, "easynews")) {
          record_easynews_state(&acc, out, classify_easynews_cfg(p, creds, opts));
        } else if (!strcasecmp(sid, "stremio_nntp") || !strcasecmp(sid, "nntp")) {
          out->directNntpCount++;
          append_unique_csv(out->indexers, sizeof out->indexers, "NNTP");
        }
      }
      p = e;
    }
  }

  arr = member(root, "presets");
  if (arr && *arr == '[') {
    const char *p = arr + 1;
    while (p && *p) {
      while (isspace((unsigned char)*p) || *p == ',') p++;
      if (*p != '{') break;
      const char *e = js_fim(p); if (!e || e <= p) break;
      if (boolean(p, "enabled", 1) != 0) {
        char ptype[64] = "";
        js_texto_raiz_em(p, e, "type", ptype, sizeof ptype);
        if (!ptype[0]) js_texto_raiz_em(p, e, "id", ptype, sizeof ptype);
        safe_id(ptype);
        const char *creds = NULL, *opts = NULL;
        resolve_entry_objs(p, &creds, &opts);

        if (!strcasecmp(ptype, "nzbdav")) {
          record_nzb_bridge_state(&acc, out, "NzbDAV",
            classify_bridge_cfg(p, creds, opts, kWebdavEp, kWebdavAuth, 1));
        } else if (!strcasecmp(ptype, "altmount")) {
          record_nzb_bridge_state(&acc, out, "AltMount",
            classify_bridge_cfg(p, creds, opts, kWebdavEp, kWebdavAuth, 1));
        } else if (!strcasecmp(ptype, "stremthru_newz") || !strcasecmp(ptype, "stremthru-newz") ||
                   !strcasecmp(ptype, "stremthrunewz")) {
          record_nzb_bridge_state(&acc, out, "StremThru Newz",
            classify_bridge_cfg(p, creds, opts, kStremthruEp, kStremthruAuth, 1));
        } else if (contains_ci(ptype, "easynews")) {
          record_easynews_state(&acc, out, classify_easynews_cfg(p, creds, opts));
        } else if (contains_ci(ptype, "nntp")) {
          out->directNntpCount++;
          append_unique_csv(out->indexers, sizeof out->indexers, canonical_usenet_label(ptype, 1));
        } else if (contains_ci(ptype, "newznab") || contains_ci(ptype, "nzbhydra") ||
                   contains_ci(ptype, "usenet") || contains_ci(ptype, "nzbgeek") ||
                   contains_ci(ptype, "nzbfinder") || contains_ci(ptype, "drunkenslug") ||
                   contains_ci(ptype, "sabnzbd") || contains_ci(ptype, "nzbget")) {
          out->indexerCount++;
          append_unique_csv(out->indexers, sizeof out->indexers, canonical_usenet_label(ptype, 0));
        } else if (opts) {
          if (has_nonempty_str(opts, "nntpHost") || has_nonempty_str(opts, "nntpUrl") ||
              has_nonempty_str(opts, "nntpServers")) {
            out->directNntpCount++;
            append_unique_csv(out->indexers, sizeof out->indexers, canonical_usenet_label(ptype, 1));
          } else if (boolean(opts, "enableUsenet", 0) == 1 || boolean(opts, "usenet", 0) == 1 ||
                     boolean(opts, "useUsenet", 0) == 1 || has_nonempty_str(opts, "newznabUrl") ||
                     has_nonempty_str(opts, "nzbUrl") || has_nonempty_str(opts, "nzbHydraUrl") ||
                     has_nonempty_str(opts, "usenetUrl")) {
            out->indexerCount++;
            append_unique_csv(out->indexers, sizeof out->indexers, canonical_usenet_label(ptype, 0));
          }
        }
      }
      p = e;
    }
  }

  arr = member(root, "addons");
  if (arr && *arr == '[') {
    const char *p = arr + 1;
    while (p && *p) {
      while (isspace((unsigned char)*p) || *p == ',') p++;
      if (*p != '{') break;
      const char *e = js_fim(p); if (!e || e <= p) break;
      if (boolean(p, "enabled", 1) != 0) {
        char nm[64] = "";
        js_texto_raiz_em(p, e, "name", nm, sizeof nm);
        safe(nm);
        const char *creds = NULL, *opts = NULL;
        resolve_entry_objs(p, &creds, &opts);

        if (contains_ci(nm, "easynews")) {
          record_easynews_state(&acc, out, classify_easynews_cfg(p, creds, opts));
        } else if (contains_ci(nm, "nzbdav")) {
          record_nzb_bridge_state(&acc, out, "NzbDAV",
            classify_bridge_cfg(p, creds, opts, kWebdavEp, kWebdavAuth, 1));
        } else if (contains_ci(nm, "altmount")) {
          record_nzb_bridge_state(&acc, out, "AltMount",
            classify_bridge_cfg(p, creds, opts, kWebdavEp, kWebdavAuth, 1));
        } else if (contains_ci(nm, "stremthru") && contains_ci(nm, "newz")) {
          record_nzb_bridge_state(&acc, out, "StremThru Newz",
            classify_bridge_cfg(p, creds, opts, kStremthruEp, kStremthruAuth, 1));
        } else if (contains_ci(nm, "nntp")) {
          out->directNntpCount++;
          append_unique_csv(out->indexers, sizeof out->indexers, canonical_usenet_label(nm, 1));
        } else if (contains_ci(nm, "usenet") || contains_ci(nm, "newznab") || contains_ci(nm, "nzb")) {
          out->indexerCount++;
          append_unique_csv(out->indexers, sizeof out->indexers, canonical_usenet_label(nm, 0));
        }
      }
      p = e;
    }
  }

  int needsBridge = (out->indexerCount > 0 || out->directNntpCount > 0);
  if (acc.hasTorboxConfirmed && (needsBridge || acc.hasConfirmedDedicatedBridge)) {
    out->bridgeCount++;
    append_unique_csv(out->bridges, sizeof out->bridges, "TorBox Pro");
  }
  if (needsBridge && acc.hasTorboxUncertain && !acc.hasConfirmedNzbBridge) {
    acc.hasUncertainNzbBridge = 1;
    out->uncertainBridgeCount++;
    append_unique_csv(acc.uncertainBridges, sizeof acc.uncertainBridges, "TorBox");
  }
  if (needsBridge && acc.hasTorboxUnconfigured &&
      !acc.hasConfirmedNzbBridge && !acc.hasUncertainNzbBridge) {
    out->unconfiguredBridgeCount++;
    append_unique_csv(acc.unconfiguredBridges, sizeof acc.unconfiguredBridges, "TorBox");
  }

  if (needsBridge && acc.hasConfirmedNzbBridge) {
    out->status = AIO_USENET_BRIDGE_OK;
    snprintf(out->summary, sizeof out->summary, "%.80s -> %.80s",
             out->indexers[0] ? out->indexers : "Usenet", out->bridges);
  } else if (needsBridge && acc.hasUncertainNzbBridge) {
    out->status = AIO_USENET_UNCERTAIN;
    snprintf(out->bridges, sizeof out->bridges, "%s", acc.uncertainBridges);
    snprintf(out->summary, sizeof out->summary, "?bridge [%.70s]: %.70s",
             out->bridges[0] ? out->bridges : "Usenet",
             out->indexers[0] ? out->indexers : "Usenet");
  } else if (needsBridge) {
    out->status = AIO_USENET_NO_BRIDGE;
    if (acc.unconfiguredBridges[0]) {
      snprintf(out->summary, sizeof out->summary, "!bridge (!config: %.48s): %.70s",
               acc.unconfiguredBridges, out->indexers[0] ? out->indexers : "Usenet");
    } else {
      snprintf(out->summary, sizeof out->summary,
               "!bridge [TorBox Pro|NzbDAV|AltMount|StremThru Newz]: %.80s",
               out->indexers[0] ? out->indexers : "Usenet");
    }
  } else if (acc.hasConfirmedDedicatedBridge) {
    out->status = AIO_USENET_BRIDGE_OK;
    snprintf(out->summary, sizeof out->summary, "%.95s", out->bridges);
  } else if (acc.hasConfirmedEasynews) {
    out->status = AIO_USENET_BRIDGE_OK;
    out->bridgeCount++;
    append_unique_csv(out->bridges, sizeof out->bridges, "Easynews");
    snprintf(out->summary, sizeof out->summary, "Easynews (HTTP)");
  } else if (acc.hasUncertainDedicatedBridge || acc.hasUncertainEasynews) {
    out->status = AIO_USENET_UNCERTAIN;
    snprintf(out->bridges, sizeof out->bridges, "%s", acc.uncertainBridges);
    snprintf(out->summary, sizeof out->summary, "?config [%.95s]",
             out->bridges[0] ? out->bridges : "Usenet");
  } else if (out->unconfiguredBridgeCount > 0) {
    out->status = AIO_USENET_NO_BRIDGE;
    snprintf(out->summary, sizeof out->summary, "!config [%.95s]",
             acc.unconfiguredBridges[0] ? acc.unconfiguredBridges : "Usenet");
  } else {
    out->status = AIO_USENET_NONE;
  }
  safe(out->indexers);
  safe(out->bridges);
  safe(out->summary);
  return 1;
}
void aio_health_append_usenet_diag(AioHealthResult *out, const AioUsenetDiag *diag) {
  if (!out) return;
  AioUsenetDiag copy;
  int hasDiag = (diag != NULL && diag->status != AIO_USENET_NONE);
  if (hasDiag) copy = *diag;
  else memset(&copy, 0, sizeof copy);

  int existingIdx = -1;
  for (int i = 0; i < out->count && i < AIO_HEALTH_MAX; i++) {
    if (!strcmp(out->items[i].name, "Usenet (TV)")) {
      existingIdx = i;
      break;
    }
  }

  memset(&out->usenet, 0, sizeof out->usenet);
  if (!hasDiag) {
    if (existingIdx >= 0) {
      if (out->items[existingIdx].ok) {
        if (out->passed > 0) out->passed--;
      } else {
        if (out->failed > 0) out->failed--;
      }
      for (int i = existingIdx; i + 1 < out->count; i++) {
        out->items[i] = out->items[i + 1];
      }
      memset(&out->items[out->count - 1], 0, sizeof out->items[0]);
      out->count--;
    }
    return;
  }

  out->usenet = copy;
  AioHealthItem item;
  memset(&item, 0, sizeof item);
  snprintf(item.name, sizeof item.name, "Usenet (TV)");
  item.ok = (out->usenet.status == AIO_USENET_BRIDGE_OK);
  snprintf(item.status, sizeof item.status, "%s",
           out->usenet.status == AIO_USENET_BRIDGE_OK ? "ok" :
           out->usenet.status == AIO_USENET_UNCERTAIN ? "uncertain" : "warning");
  snprintf(item.message, sizeof item.message, "%s", out->usenet.summary);
  item.elapsedMs = -1;
  if (existingIdx >= 0) {
    if (out->items[existingIdx].ok != item.ok) {
      if (out->items[existingIdx].ok) {
        if (out->passed > 0) out->passed--;
        out->failed++;
      } else {
        if (out->failed > 0) out->failed--;
        out->passed++;
      }
    }
    out->items[existingIdx] = item;
  } else if (out->count < AIO_HEALTH_MAX) {
    out->items[out->count++] = item;
    if (item.ok) out->passed++;
    else out->failed++;
  } else if (!item.ok) {
    int slotIdx = AIO_HEALTH_MAX - 1;
    for (int i = AIO_HEALTH_MAX - 1; i >= 0; i--) {
      if (out->items[i].ok) { slotIdx = i; break; }
    }
    if (out->items[slotIdx].ok) {
      if (out->passed > 0) out->passed--;
    } else {
      if (out->failed > 0) out->failed--;
    }
    out->items[slotIdx] = item;
    out->failed++;
  }
}
void aio_health_append_usenet(AioHealthResult *out, const char *userDataJson) {
  if (!out) return;
  memset(&out->usenet, 0, sizeof out->usenet);
  AioUsenetDiag diag;
  if (!userDataJson || !aio_diagnose_usenet(userDataJson, &diag)) return;
  aio_health_append_usenet_diag(out, &diag);
}
int aio_parse_sync_resolve(const char *json, AioSyncResolveResult *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !aio_json_valid(json) || !boolean(json, "success", 0)) return 0;
  const char *d = member(json, "data"); if (!d || *d != '{') d = json;
  const char *dEnd = js_fim(d); if (!dEnd) return 0;
  out->resolved = boolean(d, "resolved", 1) == 1;
  out->count = 0;
  static const char *const keys[] = {"patterns", "expressions", "items"};
  for (int k = 0; k < 3; k++) {
    const char *arr = member(d, keys[k]);
    if (!arr || arr >= dEnd || *arr != '[') continue;
    const char *p = arr + 1;
    while (out->nItems < AIO_SYNC_RES_MAX) {
      while (isspace((unsigned char)*p) || *p == ',') p++;
      if (!*p || *p == ']') break;
      const char *e = value_end(p); if (!e || e <= p) break;
      char buf[128] = "";
      if (*p == '"') js_cadeia(p, buf, sizeof buf);
      else if (*p == '{') {
        js_texto_raiz_em(p, e, "name", buf, sizeof buf);
        if (!buf[0]) js_texto_raiz_em(p, e, "pattern", buf, sizeof buf);
        if (!buf[0]) js_texto_raiz_em(p, e, "expression", buf, sizeof buf);
      }
      safe(buf);
      if (buf[0]) { snprintf(out->items[out->nItems++], sizeof out->items[0], "%s", buf); out->count++; }
      p = e;
    }
  }
  int nErr = 0;
  const char *errs = member(d, "errors");
  if (errs && errs < dEnd && *errs == '[') {
    const char *p = errs + 1;
    while (nErr < AIO_SYNC_RES_MAX) {
      while (isspace((unsigned char)*p) || *p == ',') p++;
      if (*p != '{') break;
      const char *e = js_fim(p); if (!e || e <= p) break;
      nErr++;
      if (out->nItems < AIO_SYNC_RES_MAX) {
        char url[96] = "", err[96] = "";
        js_texto_raiz_em(p, e, "url", url, sizeof url); safe(url);
        js_texto_raiz_em(p, e, "error", err, sizeof err); safe(err);
        snprintf(out->items[out->nItems++], sizeof out->items[0], "%.80s", err[0] ? err : url);
      }
      p = e;
    }
  }
  if (nErr) out->resolved = 0;
  snprintf(out->summary, sizeof out->summary, "%d", out->count);
  out->ok = 1;
  return 1;
}

int aio_parse_variants_eval(const char *json, AioVariantsEvalResult *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !aio_json_valid(json) || !boolean(json, "success", 0)) return 0;
  const char *d = member(json, "data"); if (!d || *d != '{') d = json;
  const char *dEnd = js_fim(d); if (!dEnd) return 0;
  js_texto_raiz_em(d, dEnd, "matched", out->matchedName, sizeof out->matchedName); safe(out->matchedName);
  const char *arr = member(d, "variants");
  if (!arr || *arr != '[') arr = member(d, "results");
  if (arr && arr < dEnd && *arr == '[') {
    const char *p = arr + 1;
    while (out->count < AIO_VARIANT_RES_MAX) {
      while (isspace((unsigned char)*p) || *p == ',') p++;
      if (*p != '{') break;
      const char *e = js_fim(p); if (!e || e <= p) break;
      AioVariantEvalItem *it = &out->items[out->count];
      memset(it, 0, sizeof *it);
      js_texto_raiz_em(p, e, "name", it->name, sizeof it->name);
      if (!it->name[0]) js_texto_raiz_em(p, e, "id", it->name, sizeof it->name);
      safe(it->name);
      js_texto_raiz_em(p, e, "error", it->reason, sizeof it->reason); safe(it->reason);
      it->matched = boolean(p, "matched", 0) == 1;
      it->enabled = boolean(p, "enabled", 1) == 1;
      if (it->name[0]) {
        if (it->matched) {
          int dup = !strcmp(out->matchedName, it->name);
          for (int prior = 0; prior < out->count && !dup; prior++)
            dup = out->items[prior].matched && !strcmp(out->items[prior].name, it->name);
          if (!dup) {
            size_t used = strlen(out->matchedName);
            if (!used) snprintf(out->matchedName, sizeof out->matchedName, "%s", it->name);
            else if (used + 2 < sizeof out->matchedName) snprintf(out->matchedName + used, sizeof out->matchedName - used, ", %s", it->name);
          }
        }
        out->count++;
      }
      p = e;
    }
  }
  snprintf(out->summary, sizeof out->summary, "%s", out->matchedName[0] ? out->matchedName : "—");
  out->ok = 1;
  return 1;
}
int aio_parse_community_list(const char *json, AioCommunityList *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!json || !aio_json_valid(json) || !boolean(json, "success", 0)) return 0;
  const char *d = member(json, "data"); if (!d) d = json;
  const char *dEnd = js_fim(d);
  if (d && *d == '{' && dEnd) {
    js_texto_raiz_em(d, dEnd, "kind", out->kind, sizeof out->kind); safe(out->kind);
  }
  const char *arr = (d && *d == '[') ? d : member(d, "items");
  if (!arr || *arr != '[') return 0;
  const char *p = arr + 1;
  while (out->count < AIO_COMMUNITY_MAX) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '{') break;
    const char *e = js_fim(p); if (!e || e <= p) break;
    AioCommunityItem *it = &out->items[out->count];
    memset(it, 0, sizeof *it);
    js_texto_raiz_em(p, e, "id", it->id, sizeof it->id); safe_id(it->id);
    js_texto_raiz_em(p, e, "name", it->name, sizeof it->name); safe(it->name);
    js_texto_raiz_em(p, e, "description", it->description, sizeof it->description); safe(it->description);
    js_texto_raiz_em(p, e, "version", it->version, sizeof it->version); safe(it->version);
    js_texto_raiz_em(p, e, "category", it->category, sizeof it->category); safe(it->category);
    const char *cfg = member(p, "userData");
    if (!cfg || cfg >= e || *cfg != '{') cfg = member(p, "config");
    if (cfg && cfg < e && *cfg == '{') {
      const char *ce = js_fim(cfg);
      if (ce && ce > cfg && (size_t)(ce - cfg) < sizeof it->configJson) {
        memcpy(it->configJson, cfg, (size_t)(ce - cfg));
        it->configJson[ce - cfg] = 0;
        if (aio_json_valid(it->configJson)) it->hasConfig = 1;
        else it->configJson[0] = 0;
      }
    }
    if (it->id[0] || it->name[0]) {
      if (!it->name[0]) {
        size_t l = strlen(it->id);
        if (l >= sizeof it->name) l = sizeof it->name - 1;
        memcpy(it->name, it->id, l); it->name[l] = 0;
      }
      if (!it->id[0]) {
        size_t l = strlen(it->name);
        if (l >= sizeof it->id) l = sizeof it->id - 1;
        memcpy(it->id, it->name, l); it->id[l] = 0;
      }
      out->count++;
    }
    p = e;
  }
  out->ok = 1;
  return 1;
}
static void public_provider(char *dst,size_t n,const char *s) {
  static const char *const names[]={"Comet","Torrentio","Debridio","Debridio Scraper","Debridio RD","Debridio AD","MediaFusion","Orion","Jackettio","TorBox"};
  snprintf(dst,n,"Source");
  for(unsigned i=0;i<sizeof names/sizeof *names;i++) if(!strcmp(s,names[i])) { snprintf(dst,n,"%s",s); break; }
}
static int number(const char *s,const char **end) {
  if(!isdigit((unsigned char)*s)) return -1;
  char *tail; double v=strtod(s,&tail);
  for(const char *p=s;p<tail;p++) if(!isdigit((unsigned char)*p)) return -1;
  if(tail==s || !isfinite(v) || v<0 || v>100000000 || floor(v)!=v) return -1;
  if(end) *end=tail;
  return (int)v;
}
static double duration(const char *s,int *approximate) {
  while(*s==' ') s++;
  if(*s=='~') { *approximate=1; s++; }
  if(!isdigit((unsigned char)*s)) return -1;
  char *end; double value=strtod(s,&end);
  for(const char *p=s;p<end;p++) if(!isdigit((unsigned char)*p) && *p!='.') return -1;
  if(!isfinite(value) || value<0) return -1;
  if(!strncmp(end,"ms",2)) end+=2;
  else if(*end=='s') { value*=1000; end++; }
  else return -1;
  while(*end==' ') end++;
  if((*end && *end!='(') || value>3600000) return -1;
  return value;
}
static AioPoint *point(AioEvidencia *e,const char *label) {
  if(e->points>=AIO_POINTS_MAX) { e->pointsOmitted++; return NULL; }
  AioPoint *p=&e->point[e->points++]; memset(p,0,sizeof *p);
  snprintf(p->label,sizeof p->label,"%s",label);
  p->ms=-1; p->count=p->cached=p->uncached=p->unclassified=-1;
  return p;
}
static int known_label(const char *s) {
  static const char *const labels[]={"Total","Fetch","Service Wrap","Media Info","Filter","Dedup","Precompute","Sort","Limit","SEL","Metadata","Expressions","Regex compile","Regex test","Filter pass","Title match","Year match","Season/Ep","Fetcher","Pipeline","Preferred regex","Required regex","Excluded regex","Included regex","Ranked regex","Magnet check","Processing"};
  for(unsigned i=0;i<sizeof labels/sizeof *labels;i++) if(!strcmp(s,labels[i])) return 1;
  return 0;
}
static void reason(AioEvidencia *e,char *line) {
  static const char *const reasons[]={"Excluded Quality","Excluded Visual Tag","Excluded Keywords","Size","Required Quality","Required Keywords","Excluded Resolution","Required Resolution","Excluded Language","Required Language","Excluded Stream Type","Excluded Regex","Included Quality","Included Keywords","Included Visual Tag"};
  for(unsigned i=0;i<sizeof reasons/sizeof *reasons;i++) {
    size_t n=strlen(reasons[i]);
    if(!strncmp(line,reasons[i],n) && line[n]==' ' && line[n+1]=='(') {
      const char *end=NULL; int count=number(line+n+2,&end);
      if(count>=0 && end && !strcmp(end,")")) { AioPoint *p=point(e,reasons[i]); if(p) p->count=count; }
      return;
    }
  }
}
static void service(AioEvidencia *e,char *line) {
  const char *code=!strncmp(line,"AD (",4)?"AD":!strncmp(line,"RD (",4)?"RD":!strncmp(line,"TB (",4)?"TB":NULL;
  if(!code) return;
  AioPoint *p=point(e,code); if(!p) return;
  const char *end=NULL; p->count=number(line+4,&end);
  if(p->count<0 || !end || strncmp(end," torrents",9) || !strchr(end,')') || strchr(end,')')[1]) { p->count=-1; return; }
  if(strstr(end,"❌ Error")) { p->error=1; return; }
  // Only this pinned service grammar omits zero cached/uncached clauses.
  p->cached=p->uncached=0;
  const char *cached=strstr(end,"✅ "), *uncached=strstr(end,"⏳ ");
  if(cached) { const char *tail=NULL; p->cached=number(cached+strlen("✅ "),&tail); if(!tail || strncmp(tail," cached",7)) p->cached=-1; }
  if(uncached) { const char *tail=NULL; p->uncached=number(uncached+strlen("⏳ "),&tail); if(!tail || strncmp(tail," uncached",9)) p->uncached=-1; }
  if(p->cached>=0 && p->uncached>=0 && p->count>=p->cached+p->uncached)
    p->unclassified=p->count-p->cached-p->uncached;
  else p->cached=p->uncached=p->unclassified=-1;
}
void aio_evidence(AioSnapshot *s,const char *entry,const char *end,int error,int search) {
  if(s->evidencias>=AIO_EVIDENCE_MAX) { s->evidenceOmitted++; return; }
  AioEvidencia *e=&s->evidencia[s->evidencias++]; memset(e,0,sizeof *e);
  e->erro=error; e->status=e->streams=-1; e->elapsedMs=-1;
  char name[256]="", text[8192]="";
  js_texto_raiz_em(entry,end,search?"title":"name",name,sizeof name);
  if(!js_cadeia_linhas(aio_member(entry,"description"),text,sizeof text)) text[0]=0;
  aio_text_normalize(name); aio_text_normalize(text);
  char *heading=aio_label(name);
  e->kind=error?AIO_SOURCE_ERROR:(AioEvidenceKind)aio_heading(heading);
  static const char *const titles[]={"Unrecognized evidence","Scrape Summary","Removal Reasons","Included Reasons","Pipeline Timing","Filter Breakdown","Precompute Breakdown","Service Wrap Breakdown","Config Variants","Digital Release Filter","Source error"};
  snprintf(e->titulo,sizeof e->titulo,"%s",titles[e->kind]);
  if(error) {
    const char *sd=aio_member(entry,"streamData"); char provider[128]="";
    js_texto_raiz_em(sd,sd?js_fim(sd):NULL,"addon",provider,sizeof provider);
    public_provider(e->provider,sizeof e->provider,provider);
    e->timeout=-1;
    const char *failure=sd?aio_member(sd,"error"):entry;
    char title[256]=""; js_texto_raiz_em(failure,failure?js_fim(failure):NULL,"title",title,sizeof title);
    if(!strcmp(title,"Timeout") || !strcmp(title,"TIMEOUT")) e->timeout=1;
    return; // Neither error titles nor private descriptions are displayable.
  }
  if(e->kind==AIO_NOTICE_UNKNOWN || e->kind==AIO_VARIANTS || e->kind==AIO_DIGITAL) return;
  if(e->kind==AIO_SCRAPE) {
    char *close=strchr(heading,']'); if(close) *close=0;
    char *provider=heading+1, *suffix=strrchr(provider,' ');
    if(suffix && (!strcmp(suffix+1,"RD") || !strcmp(suffix+1,"AD") || !strcmp(suffix+1,"p2p"))) {
      snprintf(e->service,sizeof e->service,"%s",suffix+1); *suffix=0;
    }
    public_provider(e->provider,sizeof e->provider,provider);
  }
  char *cursor=NULL; int lines=0; AioPoint *currentService=NULL;
  for(char *raw=strtok_r(text,"\n",&cursor);raw && lines++<128;raw=strtok_r(NULL,"\n",&cursor)) {
    char *line=aio_label(raw); size_t length=strlen(line);
    while(length && isspace((unsigned char)line[length-1])) line[--length]=0;
    if(e->kind==AIO_REMOVAL || e->kind==AIO_INCLUDED) { reason(e,line); continue; }
    if(e->kind==AIO_SERVICE_WRAP && (!strncmp(line,"AD (",4)||!strncmp(line,"RD (",4)||!strncmp(line,"TB (",4))) {
      int before=e->points; service(e,line); currentService=e->points>before?&e->point[before]:NULL; continue;
    }
    char *colon=strchr(line,':'); if(!colon) continue;
    *colon=0; length=strlen(line); while(length && line[length-1]==' ') line[--length]=0;
    char *value=colon+1; while(*value==' ') value++;
    if(e->kind==AIO_SCRAPE) {
      if(!strcmp(line,"Status")) e->status=!strcmp(value,"SUCCESS")?1:!strcmp(value,"PARTIAL SUCCESS")?2:!strcmp(value,"FAILURE")?3:-1;
      else if(!strcmp(line,"Streams")) { const char *tail=NULL; int n=number(value,&tail); if(tail && !*tail) e->streams=n; }
      else if(!strcmp(line,"Time")) e->elapsedMs=duration(value,&e->approximate);
      continue;
    }
    if(!known_label(line)) continue;
    int approximate=0; double ms=duration(value,&approximate);
    if(e->kind==AIO_SERVICE_WRAP && currentService) {
      if(!strcmp(line,"Total")) currentService->ms=ms;
      else { char label[40]; snprintf(label,sizeof label,"%.16s %.22s",currentService->label,line); AioPoint *p=point(e,label); if(p) p->ms=ms; }
      continue;
    }
    AioPoint *p=point(e,line); if(p) { p->ms=ms; p->approximate=approximate; }
    if(!strcmp(line,"Total")) { e->elapsedMs=ms; e->approximate=approximate; }
  }
  if(lines>=128) e->pointsOmitted++;
}

static int count_array(const char *a) {
  int n=0; const char *p=a&&*a=='['?a+1:NULL;
  while(p) { while(isspace((unsigned char)*p)||*p==',') p++; if(!*p||*p==']') break;
    const char *end=value_end(p); if(!end||end<=p) break; n++; p=end;
  } return n;
}
void aio_search(AioSnapshot *s,const char *json) {
  const char *u=member(json,"data");
  s->search=aio_json_valid(json) && boolean(json,"success",0) && u;
  s->searchAccess=s->search?AIO_AVAILABLE:AIO_FAILED;
  s->evidencias=s->evidenceOmitted=0;
  s->estatisticas=s->erros=s->filtrados=-1;
  if(!s->search) return;
  for(int kind=0;kind<2;kind++) {
    const char *list=member(u,kind?"errors":"statistics"), *p=list&&*list=='['?list+1:NULL;
    while(p) {
      while(isspace((unsigned char)*p)||*p==',') p++;
      if(*p!='{') break;
      const char *end=value_end(p); if(!end||end<=p) break;
      aio_evidence(s,p,end,kind,1);
      p=end;
    }
  }
  const char *stats=member(u,"statistics"), *errors=member(u,"errors");
  s->estatisticas=stats && *stats=='['?count_array(stats):-1;
  s->erros=errors && *errors=='['?count_array(errors):-1;
  const char *f=member(u,"filtered"); s->filtrados=f?number(f,NULL):-1;
  s->searchEvidencias = s->evidencias;
  s->searchEvidenceOmitted = s->evidenceOmitted;
  s->searchStats = s->estatisticas;
  s->searchErros = s->erros;
}
void aio_legendas(AioSnapshot *s,const char *json) {
  const char *a=member(json,"subtitles"), *p=a&&*a=='['?a+1:NULL;
  s->legendas=0;
  while(p && s->legendas<AIO_MAX) {
    while(isspace((unsigned char)*p)||*p==',') p++;
    if(*p!='{') break;
    const char *end=value_end(p); if(!end||end<=p) break;
    AioLegenda r={0};
    js_texto_raiz_em(p,end,"lang",r.idioma,sizeof r.idioma); safe(r.idioma);
    js_texto_raiz_em(p,end,"name",r.nome,sizeof r.nome);
    if(!r.nome[0]) js_texto_raiz_em(p,end,"label",r.nome,sizeof r.nome);
    safe(r.nome);
    r.forcada=boolean(p,"forced",-1); r.sdh=boolean(p,"hearingImpaired",-1);
    if(r.sdh<0) r.sdh=boolean(p,"sdh",-1);
    s->legenda[s->legendas++]=r; p=end;
  }
}
unsigned long long aio_identidade(const char *s) {
  unsigned long long h=14695981039346656037ULL;
  if(!s || !*s) return 0;
  for(;*s;s++) { h^=(unsigned char)*s; h*=1099511628211ULL; } return h;
}
void aio_resultados(AioSnapshot *s, const char *json) {
  const char *a = member(json,"streams"), *p = a && *a == '[' ? a+1 : NULL;
  s->resultados = s->links = s->p2p = s->playable = 0;
  int keepEv = s->search ? s->searchEvidencias : 0;
  if (keepEv < 0) keepEv = 0;
  if (keepEv > AIO_EVIDENCE_MAX) keepEv = AIO_EVIDENCE_MAX;
  s->evidencias = keepEv;
  s->evidenceOmitted = s->search ? s->searchEvidenceOmitted : 0;
  if (s->search && (s->searchStats >= 0 || s->searchErros >= 0)) {
    s->estatisticas = s->searchStats;
    s->erros = s->searchErros;
  } else {
    s->estatisticas = s->erros = -1;
  }
  const char *documentEnd=json?js_fim(json):NULL;
  s->responseValid=a && *a=='[' && aio_json_valid(json);
  if(!s->responseValid) return;
  for(const char *tail=documentEnd;*tail;tail++) if(!isspace((unsigned char)*tail)) { s->responseValid=0; return; }
  while (p) {
    while (isspace((unsigned char)*p) || *p == ',') p++;
    if (*p != '{') break;
    const char *end = js_fim(p); if (!end) break;
    int notice=aio_notice(p,end);
    if(notice==3) { aio_evidence(s,p,end,0,0); p=end; continue; }
    if(notice) {
      int *count=notice==2?&s->erros:&s->estatisticas;
      if(*count<0) *count=0;
      (*count)++; aio_evidence(s,p,end,notice==2,0); p=end; continue;
    }
    if(s->resultados>=AIO_MAX) { p=end; continue; }
    AioResultado r = {0}; r.cache = -1;
    snprintf(r.nome,sizeof r.nome,"Stream %d",s->resultados+1);
    const char *kind = member(p,"externalUrl") ? "Externo" : member(p,"nzbUrl") ? "NZB" :
      member(p,"ytId") ? "YouTube" : member(p,"url") ? "HTTP" : member(p,"infoHash") ? "P2P" : "Desconhecido";
    char target[2048]="", origin[256];
    js_texto_raiz_em(p,end,!strcmp(kind,"Externo")?"externalUrl":"nzbUrl",target,sizeof target);
    if(!strcmp(kind,"YouTube")) {
      char id[96]=""; js_texto_raiz_em(p,end,"ytId",id,sizeof id);
      if(id[0] && strspn(id,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==strlen(id))
        snprintf(target,sizeof target,"https://www.youtube.com/watch?v=%s",id);
    }
    if(aio_url(target,origin,sizeof origin)) snprintf(r.destino,sizeof r.destino,"%s",target);
    char identity[4096]="";
    js_texto_raiz_em(p,end,!strcmp(kind,"P2P")?"infoHash":"url",identity,sizeof identity);
    r.identidade=aio_identidade(identity); memset(identity,0,sizeof identity);
    snprintf(r.tipo,sizeof r.tipo,"%s",kind);
    char playTarget[4096]="";
    if(js_texto_raiz_em(p,end,"url",playTarget,sizeof playTarget) &&
       (!strncmp(playTarget,"https://",8) || !strncmp(playTarget,"http://",7))) s->playable++;
    else if(!strcmp(kind,"P2P")) s->playable++;
    if (!strcmp(kind,"P2P")) s->p2p++;
    if (!strcmp(kind,"Externo") || !strcmp(kind,"NZB") || !strcmp(kind,"YouTube")) s->links++;
    const char *sd = member(p,"streamData");
    char provider[128]="";
    js_texto_raiz_em(sd,sd?js_fim(sd):NULL,"addon",provider,sizeof provider);
    public_provider(r.provedor,sizeof r.provedor,provider);
    r.cache = boolean(sd,"cached",-1);
    if(r.cache<0) r.cache=boolean(member(sd,"service"),"cached",-1);
    if(r.cache<0) r.cache=boolean(member(p,"clientResolve"),"isCached",-1);
    const char *parsed=member(sd,"parsedFile"), *resolution=member(parsed,"resolution");
    if(resolution && *resolution=='\"') { char value[32]=""; js_cadeia(resolution,value,sizeof value); r.altura=atoi(value); }
    else if(resolution && isdigit((unsigned char)*resolution)) r.altura=(int)strtol(resolution,NULL,10);
    if(r.destino[0]) r.decisao=1;
    s->resultado[s->resultados++] = r; p = end;
  }
}

static int aioIsEmbeddedSeg(const char *seg, size_t len) {
  static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  unsigned bits = 0; int count = 0;
  char decoded[256]; size_t dec = 0;
  if (len < 16) return 0;
  for (size_t i = 0; i < len && dec < sizeof decoded - 1; i++) {
    unsigned char c = (unsigned char)seg[i];
    if (c == '=') break;
    if (c == '-') c = '+'; else if (c == '_') c = '/';
    const char *v = c ? strchr(b64, c) : NULL;
    if (!v) return 0;
    bits = (bits << 6) | (unsigned)(v - b64); count += 6;
    if (count >= 8) { count -= 8; decoded[dec++] = (char)(bits >> count); }
  }
  decoded[dec] = 0;
  return dec > 0 && decoded[0] == '{';
}

static void aioUrlDecodeSeg(const char *src, size_t len, char *dst, size_t cap) {
  size_t w = 0;
  if (!dst || !cap) return;
  for (size_t i = 0; i < len && w + 1 < cap; i++) {
    if (src[i] == '%' && i + 2 < len &&
        isxdigit((unsigned char)src[i + 1]) && isxdigit((unsigned char)src[i + 2])) {
      char h[3] = {src[i + 1], src[i + 2], 0};
      unsigned char v = (unsigned char)strtoul(h, NULL, 16);
      if (v >= 32 && v != 127) dst[w++] = (char)v;
      i += 2;
    } else if (src[i] == '+') {
      dst[w++] = ' ';
    } else {
      dst[w++] = src[i];
    }
  }
  dst[w] = 0;
}

int aio_api_base(const char *url, char *base, size_t n) {
  char origin[256];
  if (base && n) base[0] = 0;
  if (!url || !base || !n || !aio_url(url, origin, sizeof origin)) return 0;
  size_t olen = strlen(origin);
  const char *p = url + olen;
  const char *q = p + strcspn(p, "?#");
  const char *cut = q;
  static const char *const markers[] = { "/stremio/", "/api/v1/", "/u/", "/v/" };
  for (size_t i = 0; i < sizeof markers / sizeof *markers; i++) {
    const char *m = strstr(p, markers[i]);
    if (m && m < cut) cut = m;
  }
  if (cut == q) {
    // Handle /<subpath>/<embeddedBase64>/manifest.json or /<subpath>/manifest.json
    const char *mf = strstr(p, "/manifest.json");
    if (mf && mf <= q) {
      cut = mf;
      const char *segEnd = mf;
      const char *segIni = segEnd;
      while (segIni > p && segIni[-1] != '/') segIni--;
      if (segIni > p && aioIsEmbeddedSeg(segIni, (size_t)(segEnd - segIni))) cut = segIni - 1;
    }
  }
  while (cut > p && cut[-1] == '/') cut--;
  size_t pathLen = (size_t)(cut - p);
  if (olen + pathLen >= n) return 0;
  memcpy(base, origin, olen);
  if (pathLen) memcpy(base + olen, p, pathLen);
  base[olen + pathLen] = 0;
  // Normalize /stremio if someone passed bare /stremio/configure
  return aio_url_mesma_origem(origin, base);
}

int aio_url_mesma_origem(const char *a, const char *b) {
  char oa[256], ob[256];
  if (!aio_url(a, oa, sizeof oa) || !aio_url(b, ob, sizeof ob)) return 0;
  return strcasecmp(oa, ob) == 0;
}

int aio_identidade_url(const char *url, AioIdentidade *out) {
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!url || !aio_url(url, out->origin, sizeof out->origin) ||
      !aio_api_base(url, out->api_base, sizeof out->api_base)) {
    memset(out, 0, sizeof *out);
    return 0;
  }
  out->has_subpath = strcmp(out->origin, out->api_base) != 0;
  const char *rest = url + strlen(out->api_base);
  const char *query = strchr(rest, '?');
  const char *frag = strchr(rest, '#');
  const char *pathEnd = rest + strcspn(rest, "?#");
  (void)frag;
  if (!strncmp(rest, "/stremio/", 9)) rest += 9;
  else if (*rest == '/') rest++;
  if (rest < pathEnd) {
    if (!strncmp(rest, "u/", 2)) {
      rest += 2;
      const char *slash = memchr(rest, '/', (size_t)(pathEnd - rest));
      size_t len = slash ? (size_t)(slash - rest) : (size_t)(pathEnd - rest);
      if (len && !(len == 13 && !strncmp(rest, "manifest.json", 13))) {
        out->is_alias = 1;
        aioUrlDecodeSeg(rest, len, out->config_id, sizeof out->config_id);
      }
      rest = slash ? slash + 1 : pathEnd;
    } else if (strncmp(rest, "configure", 9) && strncmp(rest, "manifest.json", 13) && strncmp(rest, "v/", 2)) {
      const char *slash = memchr(rest, '/', (size_t)(pathEnd - rest));
      size_t len = slash ? (size_t)(slash - rest) : (size_t)(pathEnd - rest);
      if (len) {
        if (aioIsEmbeddedSeg(rest, len)) out->is_embedded = 1;
        else aioUrlDecodeSeg(rest, len, out->config_id, sizeof out->config_id);
      }
      rest = slash ? slash + 1 : pathEnd;
    }
    const char *vseg = strstr(url + strlen(out->api_base), "/v/");
    if (vseg && vseg < pathEnd) {
      vseg += 3;
      const char *vs = memchr(vseg, '/', (size_t)(pathEnd - vseg));
      size_t vlen = vs ? (size_t)(vs - vseg) : (size_t)(pathEnd - vseg);
      if (vlen) aioUrlDecodeSeg(vseg, vlen, out->variant, sizeof out->variant);
    }
  }
  if (!out->variant[0] && query) {
    const char *qEnd = frag ? frag : url + strlen(url);
    for (const char *p = query + 1; p < qEnd;) {
      const char *amp = memchr(p, '&', (size_t)(qEnd - p));
      const char *itemEnd = amp ? amp : qEnd;
      if (!strncmp(p, "v=", 2) && itemEnd > p + 2) {
        aioUrlDecodeSeg(p + 2, (size_t)(itemEnd - (p + 2)), out->variant, sizeof out->variant);
        break;
      }
      if (!strncmp(p, "variant=", 8) && itemEnd > p + 8) {
        aioUrlDecodeSeg(p + 8, (size_t)(itemEnd - (p + 8)), out->variant, sizeof out->variant);
        break;
      }
      p = amp ? amp + 1 : qEnd;
    }
  }
  return 1;
}

int aio_extrair_cookie_sessao(const char *headers, size_t headersLen, char *valueOut, size_t n) {
  size_t pos = 0;
  if (valueOut && n) valueOut[0] = 0;
  if (!headers || !headersLen || !valueOut || n < 2) return 0;
  while (pos < headersLen) {
    size_t fim = pos;
    while (fim < headersLen && headers[fim] != '\r' && headers[fim] != '\n') fim++;
    size_t len = fim - pos;
    if (len > 11 && !strncasecmp(headers + pos, "Set-Cookie:", 11)) {
      const char *p = headers + pos + 11, *lineEnd = headers + fim;
      while (p < lineEnd && (*p == ' ' || *p == '\t')) p++;
      const char *eq = memchr(p, '=', (size_t)(lineEnd - p));
      if (eq && (size_t)(eq - p) == 25 && !strncmp(p, "aiostreams.config-session", 25)) {
        const char *valIni = eq + 1;
        const char *semi = memchr(valIni, ';', (size_t)(lineEnd - valIni));
        const char *valEnd = semi ? semi : lineEnd;
        while (valEnd > valIni && (valEnd[-1] == ' ' || valEnd[-1] == '\t')) valEnd--;
        size_t vlen = (size_t)(valEnd - valIni);
        if (!vlen || vlen >= n) return 0;
        for (size_t k = 0; k < vlen; k++) {
          unsigned char c = (unsigned char)valIni[k];
          if (c <= 32 || c == 127) return 0;
        }
        memcpy(valueOut, valIni, vlen);
        valueOut[vlen] = 0;
        return 1;
      }
    }
    pos = fim;
    while (pos < headersLen && (headers[pos] == '\r' || headers[pos] == '\n')) pos++;
  }
  return 0;
}

int aio_transporte_permite_edicao(void) {
#ifdef __EMSCRIPTEN__
  return 0;
#else
  return 1;
#endif
}

int aio_user_create_body(const char *configJson, const char *password, char **outBody, size_t *outLen) {
  if (!outBody) return 0;
  *outBody = NULL;
  if (outLen) *outLen = 0;
  if (!password || !*password || strlen(password) > 768) return 0;
  for (const unsigned char *p = (const unsigned char *)password; *p; p++)
    if (*p < 32 || *p == 127) return 0;
  const char *cfg = (configJson && *configJson) ? configJson : "{}";
  if (*cfg != '{' || !aio_json_valid(cfg)) return 0;
  size_t cfgLen = strlen(cfg);
  size_t pwCap = strlen(password) * 6 + 32;
  char *out = malloc(cfgLen + pwCap + 48);
  if (!out) return 0;
  size_t w = 0;
  memcpy(out, "{\"config\":", 10); w += 10;
  memcpy(out + w, cfg, cfgLen); w += cfgLen;
  memcpy(out + w, ",\"password\":\"", 13); w += 13;
  for (const unsigned char *p = (const unsigned char *)password; *p; p++) {
    if (*p == '"' || *p == '\\') { out[w++] = '\\'; out[w++] = (char)*p; }
    else out[w++] = (char)*p;
  }
  memcpy(out + w, "\"}", 2); w += 2;
  out[w] = 0;
  *outBody = out;
  if (outLen) *outLen = w;
  return 1;
}

int aio_session_response_valid(const char *json) {
  return json && aio_json_valid(json) && boolean(json, "success", 0);
}

int aio_user_created_info(const char *json, char *uuidOut, size_t nUuid) {
  if (uuidOut && nUuid) uuidOut[0] = 0;
  if (!aio_session_response_valid(json)) return 0;
  const char *d = member(json, "data");
  if (!d || *d != '{') return 0;
  const char *end = js_fim(d);
  if (!end) return 0;
  if (!js_texto_raiz_em(d, end, "uuid", uuidOut, (unsigned)nUuid) || !uuidOut[0]) return 0;
  for (size_t i = 0; uuidOut[i]; i++) {
    unsigned char c = (unsigned char)uuidOut[i];
    if (!isalnum(c) && c != '-' && c != '_') { uuidOut[0] = 0; return 0; }
  }
  return 1;
}

static int template_key_protected(const AioJsonMember *m) {
  static const char *const keys[] = {
    "key", "services", "debrid", "proxy", "parentConfig", "variants",
    "activeVariants", "autoVariants", "linkedAccounts", "appliedTemplates"
  };
  if (strlen(m->key) != m->keyLen || private_field(m->key) || aiojson_path_is_secret(m->key))
    return 1;
  if (contains_ci(m->key, "override")) return 1;
  for (size_t i = 0; i < sizeof keys / sizeof *keys; i++)
    if (!strcasecmp(m->key, keys[i])) return 1;
  return 0;
}

// instanceId is a public identity within a stored preset. It is still a
// private field anywhere else, including in a preset's options.
static int template_has_protected(const AioJsonNode *v, int preset) {
  if (v->type == AIOJSON_OBJECT) {
    for (const AioJsonMember *m = v->u.obj.first; m; m = m->next) {
      if (preset && m->keyLen == sizeof "instanceId" - 1 && !strcmp(m->key, "instanceId") &&
          m->val->type == AIOJSON_STRING) continue;
      if (template_key_protected(m) || !strcasecmp(m->key, "presets") ||
          template_has_protected(m->val, 0)) return 1;
    }
  } else if (v->type == AIOJSON_ARRAY) {
    for (const AioJsonElem *e = v->u.arr.first; e; e = e->next)
      if (template_has_protected(e->val, preset && e->val->type == AIOJSON_OBJECT)) return 1;
  }
  return 0;
}

typedef struct {
  AioJsonArena arena;
  AioJsonDoc atual, anterior, templ;
  AioJsonPatchList patches;
  AioTemplateMergeReport report;
  int inherited;
} TemplateMerge;

static int template_value_unchanged(const TemplateMerge *m, const AioJsonNode *atual,
                                    const AioJsonNode *anterior) {
  size_t len = atual->end - atual->start;
  return anterior && len == anterior->end - anterior->start &&
         !memcmp(m->atual.src + atual->start, m->anterior.src + anterior->start, len);
}

// Ao acrescentar uma subarvore inteira, nao importe campos protegidos
// escondidos sob uma chave aparentemente inofensiva.
static int template_new_member(const AioJsonMember *field, const AioJsonNode *atual,
                                const AioJsonNode *anterior) {
  return !template_key_protected(field) && !aiojson_obj_get(atual, field->key) &&
         !aiojson_obj_get(anterior, field->key) &&
         !template_has_protected(field->val, !strcmp(field->key, "presets") &&
                                 field->val->type == AIOJSON_ARRAY);
}

static int template_merge_object(TemplateMerge *m, const AioJsonNode *atual,
                                 const AioJsonNode *anterior, const AioJsonNode *templ) {
  size_t addedBytes = 0;
  for (const AioJsonMember *field = templ->u.obj.first; field; field = field->next) {
    const AioJsonNode *novo = field->val;
    const AioJsonNode *local = aiojson_obj_get(atual, field->key);
    const AioJsonNode *base = aiojson_obj_get(anterior, field->key);
    if (template_key_protected(field) || (local && !strcasecmp(field->key, "presets"))) {
      m->report.bloqueados++;
    } else if (local && local->type == AIOJSON_OBJECT && novo->type == AIOJSON_OBJECT &&
               (!base || base->type == AIOJSON_OBJECT) && novo->u.obj.count) {
      if (!template_merge_object(m, local, base, novo)) return 0;
    } else if (aiojson_equal(&m->atual, local, &m->templ, novo) ||
               aiojson_equal(&m->anterior, base, &m->templ, novo)) {
      m->report.preservados++;
    } else if (!local && !base) {
      // Raw userData omits inherited values, so absence alone cannot
      // establish that an addition is safe in a child configuration.
      if (m->inherited || !template_new_member(field, atual, anterior)) {
        m->report.bloqueados++;
      } else {
        addedBytes += novo->end - field->keyStart + 1;
        m->report.adicionados++;
      }
    } else if (template_has_protected(novo, 0) || (local && template_has_protected(local, 0))) {
      m->report.bloqueados++;
    } else if (local && local->type == novo->type && local->type != AIOJSON_OBJECT &&
               template_value_unchanged(m, local, base)) {
      if (!aiojson_patch_splice(&m->patches, local->start, local->end,
                                m->templ.src + novo->start, novo->end - novo->start)) return 0;
      m->report.atualizados++;
    } else {
      m->report.conflitos++;
    }
  }
  if (!addedBytes) return 1;

  // Um splice por objeto, porque insercoes distintas no mesmo offset colidem.
  char *added = aiojson_arena_alloc(&m->arena, addedBytes, 1);
  if (!added) return 0;
  const AioJsonMember *last = atual->u.obj.last;
  size_t offset = last ? last->val->end : atual->start + 1;
  size_t n = 0;
  for (const AioJsonMember *field = templ->u.obj.first; field; field = field->next) {
    if (!template_new_member(field, atual, anterior)) continue;
    if (last || n) added[n++] = ',';
    size_t len = field->val->end - field->keyStart;
    memcpy(added + n, m->templ.src + field->keyStart, len);
    n += len;
  }
  return aiojson_patch_splice(&m->patches, offset, offset, added, n);
}

static AioJsonErr template_parse(AioJsonArena *arena, const char *json, size_t len, AioJsonDoc *doc) {
  if (len >= AIOJSON_DEFAULT_ARENA_CAP) return AIOJSON_ERR_LIMIT;
  AioJsonErr err = aiojson_parse(arena, json, len, doc);
  if (err == AIOJSON_OK && doc->root->type != AIOJSON_OBJECT) return AIOJSON_ERR_SHAPE;
  return err;
}

AioJsonErr aio_template_merge(const char *atual, size_t atualLen,
                              const char *anterior, size_t anteriorLen,
                              const char *templ, size_t templLen,
                              char *out, size_t cap, size_t *outLen,
                              AioTemplateMergeReport *report) {
  if (outLen) *outLen = 0;
  if (report) memset(report, 0, sizeof *report);
  if (!atual || !templ || !out || (!anterior && anteriorLen)) return AIOJSON_ERR_ARG;

  TemplateMerge m = {0};
  if (!aiojson_arena_init(&m.arena, AIOJSON_DEFAULT_ARENA_CAP)) return AIOJSON_ERR_LIMIT;
  AioJsonErr err = template_parse(&m.arena, atual, atualLen, &m.atual);
  if (err == AIOJSON_OK && anterior) err = template_parse(&m.arena, anterior, anteriorLen, &m.anterior);
  if (err == AIOJSON_OK) err = template_parse(&m.arena, templ, templLen, &m.templ);

  char *merged = NULL;
  size_t len = atualLen;
  if (err == AIOJSON_OK) {
    const AioJsonNode *parent = aiojson_obj_get(m.atual.root, "parentConfig");
    m.inherited = parent && parent->type != AIOJSON_NULL;
    if (!template_merge_object(&m, m.atual.root, m.anterior.root, m.templ.root))
      err = AIOJSON_ERR_LIMIT;
  }
  if (err == AIOJSON_OK && m.patches.count)
    err = aiojson_apply(&m.arena, &m.atual, &m.patches, &merged, &len);
  if (err == AIOJSON_OK && len >= cap) err = AIOJSON_ERR_LIMIT;
  if (err == AIOJSON_OK) {
    memmove(out, merged ? merged : atual, len);
    out[len] = '\0';
    if (outLen) *outLen = len;
    if (report) *report = m.report;
  }
  aiojson_patch_free(&m.patches);
  if (m.arena.buf && m.arena.used) memset(m.arena.buf, 0, m.arena.used);
  aiojson_arena_free(&m.arena);
  return err;
}
