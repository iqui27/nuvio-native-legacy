// Deep native editors for the 5 Hub cards (Wave 4): lossless span patches over editState.draftJson.

enum { SUB_PRESET_RESOURCES = SUB_AV_WATCHSTATE + 1 };
static void marketOpen(void);
static int subRetListFoco;
static int subStack[8], subStackFoco[8], subStackTop;

static const char AIO_ALFA_TEXTO[] =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,:;_-/@+()[]{}!#$%^&*=<>~?";

static const char *editViewSrc(size_t *outLen) {
  if (editState.draftJson) {
    if (outLen) *outLen = editState.draftLen;
    return editState.draftJson;
  }
  if (editState.r0Json) {
    if (outLen) *outLen = editState.r0Len;
    return editState.r0Json;
  }
  if (outLen) *outLen = 0;
  return NULL;
}

static void subEditReset(void) {
  if (entrada == 30) { celb_fechar_dono(CELB_TECLADO); entrada = 0; }
  subModo = SUB_NENHUM;
  subIdx = subGrupo = subBucket = subScopeIdx = subConfirmDel = subRetFoco = subRetListFoco = 0;
  subStackTop = 0;
  subInputKind = subOptIdx = 0;
  subInputPath[0] = 0;
  wipeBuf(subInputStrVal, sizeof subInputStrVal);
}

static void editCompactTouched(const char *parentArr) {
  size_t plen = strlen(parentArr);
  int dst = 0;
  for (int i = 0; i < editState.nTouched; i++) {
    const char *p = editState.touchedPaths[i];
    if (!strncmp(p, parentArr, plen) && (p[plen] == 0 || p[plen] == '.')) continue;
    if (dst != i) memmove(editState.touchedPaths[dst], editState.touchedPaths[i], sizeof editState.touchedPaths[0]);
    dst++;
  }
  editState.nTouched = dst;
  editRecordPath(parentArr);
}

static int editCommitDraft(char *nextText, size_t nextLen) {
  char *heapCopy = malloc(nextLen + 1);
  if (!heapCopy) return 0;
  memcpy(heapCopy, nextText, nextLen);
  heapCopy[nextLen] = 0;
  wipeBuf(editState.draftJson, editState.draftLen);
  free(editState.draftJson);
  editState.draftJson = heapCopy;
  editState.draftLen = nextLen;
  editRefreshCache();
  return 1;
}

static int editSetRawPath(const char *dotPath, const char *rawJson) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!editEnsureDraft() || !editRecordPath(dotPath)) return 0;
  char *nextText = NULL; size_t nextLen = 0;
  aiojson_arena_reset(&editState.arena);
  if (aiojson_set_path_raw(&editState.arena, editState.draftJson, editState.draftLen,
                           dotPath, rawJson, &nextText, &nextLen) != AIOJSON_OK) {
    return 0;
  }
  return editCommitDraft(nextText, nextLen);
}

static int editSetStrPath(const char *dotPath, const char *strVal) {
  Jsw w; jsw_iniciar(&w);
  jsw_str(&w, strVal ? strVal : "");
  const char *encoded = jsw_texto_final(&w);
  int ok = encoded ? editSetRawPath(dotPath, encoded) : 0;
  jsw_livre(&w);
  return ok;
}

static int editSetIntPath(const char *dotPath, int64_t val) {
  char buf[32];
  snprintf(buf, sizeof buf, "%lld", (long long)val);
  return editSetRawPath(dotPath, buf);
}

static int editDeletePath(const char *dotPath) {
  return editSetRawPath(dotPath, NULL);
}

static int editCycleTriBool(const char *dotPath) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  int state = -1;
  if (src && len) {
    AioJsonArena a; AioJsonDoc d;
    if (aiojson_arena_init(&a, 256 * 1024)) {
      if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
        const AioJsonNode *n = aiojson_path(d.root, dotPath);
        int b = 0;
        if (aiojson_node_bool(n, &b)) state = b;
      }
      aiojson_arena_free(&a);
    }
  }
  if (state == 0) return editSetRawPath(dotPath, "true");
  if (state == 1) return editDeletePath(dotPath);
  return editSetRawPath(dotPath, "false");
}

static int editPathExists(const char *dotPath) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;
  AioJsonArena a; AioJsonDoc d;
  int ex = 0;
  if (aiojson_arena_init(&a, 256 * 1024)) {
    if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
      ex = aiojson_path(d.root, dotPath) != NULL;
    }
    aiojson_arena_free(&a);
  }
  return ex;
}

static int editArrCount(const char *arrPath) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;
  AioJsonArena a; AioJsonDoc d;
  int cnt = 0;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *node = aiojson_path(d.root, arrPath);
    if (node && node->type == AIOJSON_ARRAY) cnt = (int)node->u.arr.count;
  }
  aiojson_arena_free(&a);
  return cnt;
}

static int editArrInsertRaw(const char *arrPath, int index, const char *elemRawJson) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!editEnsureDraft()) return 0;
  if (!editPathExists(arrPath)) {
    if (!editSetRawPath(arrPath, "[]")) return 0;
    index = 0;
  }
  editCompactTouched(arrPath);
  char *nextText = NULL; size_t nextLen = 0;
  aiojson_arena_reset(&editState.arena);
  if (aiojson_arr_insert_raw(&editState.arena, editState.draftJson, editState.draftLen,
                             arrPath, (size_t)index, elemRawJson, &nextText, &nextLen) != AIOJSON_OK) {
    return 0;
  }
  return editCommitDraft(nextText, nextLen);
}

static int editArrRemoveIdx(const char *arrPath, int index) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!editEnsureDraft() || index < 0) return 0;
  editCompactTouched(arrPath);
  char *nextText = NULL; size_t nextLen = 0;
  aiojson_arena_reset(&editState.arena);
  if (aiojson_arr_remove_raw(&editState.arena, editState.draftJson, editState.draftLen,
                             arrPath, (size_t)index, &nextText, &nextLen) != AIOJSON_OK) {
    return 0;
  }
  return editCommitDraft(nextText, nextLen);
}

static int editArrMoveIdx(const char *arrPath, int fromIdx, int toIdx) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  int n = editArrCount(arrPath);
  if (!editEnsureDraft() || fromIdx < 0 || toIdx < 0 || fromIdx >= n || toIdx >= n || fromIdx == toIdx) return 0;
  size_t *order = malloc((size_t)n * sizeof *order);
  if (!order) return 0;
  for (int i = 0; i < n; i++) order[i] = (size_t)i;
  size_t moved = order[fromIdx];
  if (fromIdx < toIdx) {
    for (int i = fromIdx; i < toIdx; i++) order[i] = order[i + 1];
  } else {
    for (int i = fromIdx; i > toIdx; i--) order[i] = order[i - 1];
  }
  order[toIdx] = moved;
  editCompactTouched(arrPath);
  char *nextText = NULL; size_t nextLen = 0;
  aiojson_arena_reset(&editState.arena);
  int ok = aiojson_arr_reorder_raw(&editState.arena, editState.draftJson, editState.draftLen,
                                   arrPath, order, (size_t)n, &nextText, &nextLen) == AIOJSON_OK;
  free(order);
  if (!ok) return 0;
  return editCommitDraft(nextText, nextLen);
}

static int editReadStr(const char *dotPath, char *dst, size_t n, const char *fallback) {
  if (!dst || !n) return 0;
  snprintf(dst, n, "%s", fallback ? fallback : "");
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;
  AioJsonArena a; AioJsonDoc d;
  int found = 0;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *node = aiojson_path(d.root, dotPath);
    if (aiojson_node_str(node, dst, n)) found = 1;
  }
  aiojson_arena_free(&a);
  return found;
}

static int editReadInt64(const char *dotPath, int64_t *out, int64_t fallback) {
  if (out) *out = fallback;
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;
  AioJsonArena a; AioJsonDoc d;
  int found = 0;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *node = aiojson_path(d.root, dotPath);
    int64_t v = 0;
    if (aiojson_node_int64(&d, node, &v)) {
      if (out) *out = v;
      found = 1;
    }
  }
  aiojson_arena_free(&a);
  return found;
}

static int editHasNonEmptyPath(const char *dotPath) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return 0;
  AioJsonArena a; AioJsonDoc d;
  int has = 0;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *node = aiojson_path(d.root, dotPath);
    if (node) {
      if (node->type == AIOJSON_STRING) has = node->u.str.len > 0;
      else if (node->type == AIOJSON_OBJECT) has = node->u.obj.count > 0;
      else if (node->type == AIOJSON_ARRAY) has = node->u.arr.count > 0;
      else if (node->type != AIOJSON_NULL) has = 1;
    }
  }
  aiojson_arena_free(&a);
  return has;
}

static int editCycleStr(const char *dotPath, const char *const *vals, int nVals, const char *def) {
  if (!vals || nVals <= 0) return 0;
  char cur[128];
  editReadStr(dotPath, cur, sizeof cur, def ? def : "");
  int idx = -1;
  for (int i = 0; i < nVals; i++) {
    if (!strcmp(cur, vals[i])) { idx = i; break; }
  }
  return editSetStrPath(dotPath, vals[(idx + 1) % nVals]);
}

static int editSetPairElem(const char *arrPath, int elemIdx, int64_t val) {
  if (editArrCount(arrPath) < 2) {
    if (!editSetRawPath(arrPath, "[0,0]")) return 0;
  }
  char elemPath[224];
  snprintf(elemPath, sizeof elemPath, "%s.%d", arrPath, elemIdx == 0 ? 0 : 1);
  return editSetIntPath(elemPath, val);
}

static void openSub(int modo, int idx, int retFoco) {
  if (subModo == SUB_NENHUM) {
    subStackTop = 0;
    subRetFoco = retFoco;
  } else if (subStackTop < 8) {
    subStack[subStackTop] = subModo;
    subStackFoco[subStackTop] = retFoco;
    subStackTop++;
  }
  subRetListFoco = retFoco;
  subModo = modo;
  subIdx = idx;
  subConfirmDel = 0;
  foco = 0;
  lateral = 0;
  navigationCount = 0;
  mensagem[0] = 0;
  if (modo == SUB_FONTES_MARKETPLACE) marketOpen();
}

static void openRegraEditor(int regraIdx, int retFoco) {
  if (regraIdx == 0) { subGrupo = 0; openSub(SUB_FILTROS_LISTAS, 0, retFoco); }
  else if (regraIdx == 1) { openSub(SUB_FILTROS_LIMITES, 0, retFoco); }
  else if (regraIdx == 2) { subGrupo = 6; openSub(SUB_FILTROS_LISTAS, 1, retFoco); }
  else if (regraIdx == 3) { openSub(SUB_FILTROS_REGRAS_BOOL, 0, retFoco); }
  else if (regraIdx == 4) { openSub(SUB_FILTROS_LIMITES, 1, retFoco); }
  else if (regraIdx == 5) { subGrupo = 9; openSub(SUB_FILTROS_LISTAS, 2, retFoco); }
  else if (regraIdx == 6) { subScopeIdx = 0; subBucket = 0; openSub(SUB_FILTROS_ORDEM, 0, retFoco); }
  else if (regraIdx == 7) { openSub(SUB_CATALOGOS_FORMATTER, 0, retFoco); }
  else if (regraIdx == 8) { openSub(SUB_FILTROS_PROXY, 0, retFoco); }
  else { openSub(SUB_FILTROS_REGRAS_BOOL, 1, retFoco); }
}

static void startSubTextKbd(int kind, const char *path, const char *titulo, const char *dica,
                            int maxLen, int secret, const char *inicial) {
  snprintf(subInputPath, sizeof subInputPath, "%s", path ? path : "");
  teclado_abrir_com(titulo, dica, maxLen, AIO_ALFA_TEXTO, secret ? NULL : inicial);
  teclado_mascarar(secret);
  if (secret) teclado_tipo(TECLADO_TIPO_SENHA);
  entrada = kind;
}

static void startSubPhoneInput(int kind, const char *path, const char *titulo, const char *dica,
                               int maxLen, int secret, const char *inicial) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return;
  }
  snprintf(subInputPath, sizeof subInputPath, "%s", path ? path : "");
  if (!teclado_aberto() && celb_abrir_embutido(CELB_TECLADO, titulo)) {
    // O cartao compartilhado normalmente reusa o endereco fixo de digitacao;
    // aqui o destino muda a cada campo, entao a abertura usa um token novo e
    // um formulario antigo nao pode escrever no editor seguinte.
    celular_fechar();
    if (celular_abrir(titulo) && celular_estado() == CEL_ESPERANDO) {
      subInputKind = kind;
      entrada = 30;
      snprintf(mensagem, sizeof mensagem, "%s", i18n("Envie pelo celular usando o QR na tela."));
      return;
    }
    celb_fechar_dono(CELB_TECLADO);
  }
  startSubTextKbd(kind, path, titulo, dica, maxLen, secret, inicial);
}

static int customPresetDisabled(void) {
  const AioStatusCatalog *sc = editState.statusCat;
  if (!sc || !sc->loaded) return 0;
  for (int i = 0; i < sc->nPresets; i++)
    if (!strcasecmp(sc->presets[i].type, "custom")) return sc->presets[i].disabled;
  return 0;
}

static void startCustomAddonInput(void) {
  if (customPresetDisabled()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Desativado pela instância"));
    return;
  }
  startSubPhoneInput(25, "presets", i18n("Add-on personalizado (URL)"),
                    i18n("Cole pelo celular. O link pessoal permanece oculto."), 512, 1, NULL);
}

static void startQueryPedidoArg(int op, const char *arg) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return;
  }
  const char *ep = apiBase[0] ? apiBase : host;
  if (!ep[0]) return;
  if (rateCooldownRemaining(ep, 1, SDL_GetTicks()) > 0) return;
  size_t udLen = 0;
  const char *udSrc = editViewSrc(&udLen);
  int hasUd = (udSrc && udLen > 0);
  if (!hasUd) { udSrc = "{}"; udLen = 2; }
  pthread_mutex_lock(&trava);
  if (ocupado) { pthread_mutex_unlock(&trava); return; }
  Pedido *p = calloc(1, sizeof *p);
  if (!p) { pthread_mutex_unlock(&trava); return; }
  p->op = op;
  p->geracao = ++geracao;
  p->authMode = authMode;
  p->hasUserData = hasUd;
  if (!hasUd && snap.configurada) p->fallbackUsenet = snap.usenet;
  snprintf(p->base, sizeof p->base, "%s", base);
  snprintf(p->host, sizeof p->host, "%s", host);
  snprintf(p->apiBase, sizeof p->apiBase, "%s", ep);
  if (arg && *arg) snprintf(p->id, sizeof p->id, "%s", arg);
  snprintf(p->auth, sizeof p->auth, "%s", configAuth);
  snprintf(p->authOrigin, sizeof p->authOrigin, "%s", configOrigin);
  snprintf(p->authApiBase, sizeof p->authApiBase, "%s", configApiBase);
  snprintf(p->scope, sizeof p->scope, "%s", sessScope);
  p->payloadJson = malloc(udLen + 1);
  if (p->payloadJson) {
    memcpy(p->payloadJson, udSrc, udLen);
    p->payloadJson[udLen] = 0;
    p->payloadLen = udLen;
  }
  dispatchPedido(p);
  pthread_mutex_unlock(&trava);
}

static void startQueryPedido(int op) { startQueryPedidoArg(op, NULL); }

static int nodeContainsAnySecret(const AioJsonNode *n, int depth) {
  if (!n || depth > 8) return 0;
  if (n->type == AIOJSON_OBJECT) {
    for (const AioJsonMember *m = n->u.obj.first; m; m = m->next) {
      if (aiojson_path_is_secret(m->key) || nodeContainsAnySecret(m->val, depth + 1)) return 1;
    }
  } else if (n->type == AIOJSON_ARRAY) {
    for (const AioJsonElem *e = n->u.arr.first; e; e = e->next) {
      if (nodeContainsAnySecret(e->val, depth + 1)) return 1;
    }
  }
  return 0;
}

static void formatRedactedSummary(const AioJsonDoc *doc, const char *key, const AioJsonNode *n, char *dst, size_t cap) {
  if (!dst || !cap) return;
  if (!strcmp(key, "parentConfig") || !strcmp(key, "uuid") || aiojson_path_is_secret(key) || nodeContainsAnySecret(n, 0)) {
    snprintf(dst, cap, "%s", i18n("Credenciais ocultas"));
    return;
  }
  if (!n || n->type == AIOJSON_NULL) snprintf(dst, cap, "null");
  else if (n->type == AIOJSON_BOOL) snprintf(dst, cap, "%s", n->u.boolVal ? "true" : "false");
  else if (n->type == AIOJSON_NUMBER) {
    const char *raw = NULL; size_t rl = 0;
    if (aiojson_node_raw(doc, n, &raw, &rl)) snprintf(dst, cap, "%.*s", (int)(rl < 40 ? rl : 40), raw);
    else snprintf(dst, cap, "0");
  } else if (n->type == AIOJSON_STRING) {
    char s[80] = "";
    aiojson_node_str(n, s, sizeof s);
    snprintf(dst, cap, "%.64s", s);
  } else if (n->type == AIOJSON_ARRAY) {
    snprintf(dst, cap, "[%zu %s]", n->u.arr.count, i18n("itens"));
  } else {
    snprintf(dst, cap, "{%zu %s}", n->u.obj.count, i18n("campos"));
  }
}

static int findStatusService(const char *id) {
  if (!editState.statusCat || !id || !*id) return -1;
  for (int i = 0; i < editState.statusCat->nServices; i++) {
    if (!strcasecmp(editState.statusCat->services[i].id, id)) return i;
  }
  return -1;
}

static int findStatusPreset(const char *type) {
  if (!editState.statusCat || !type || !*type) return -1;
  for (int i = 0; i < editState.statusCat->nPresets; i++) {
    if (!strcasecmp(editState.statusCat->presets[i].type, type)) return i;
  }
  return -1;
}

typedef struct {
  char id[32];
  int enabled;
  int credCount;
  char credKeys[AIO_SERVICE_CREDENTIALS_MAX][32];
  int credHasVal[AIO_SERVICE_CREDENTIALS_MAX];
} EditServiceInfo;

static void addServiceCredential(EditServiceInfo *s, const AioJsonNode *creds, const char *key) {
  if (s->credCount >= AIO_SERVICE_CREDENTIALS_MAX) return;
  for (int i = 0; i < s->credCount; i++) if (!strcmp(s->credKeys[i], key)) return;
  int idx = s->credCount++;
  snprintf(s->credKeys[idx], sizeof s->credKeys[idx], "%s", key);
  const AioJsonNode *value = aiojson_obj_get(creds, key);
  s->credHasVal[idx] = value && value->type == AIOJSON_STRING && value->u.str.len > 0;
}

static int readServiceList(EditServiceInfo *out, int max) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "services");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        EditServiceInfo *s = &out[n];
        memset(s, 0, sizeof *s);
        aiojson_node_str(aiojson_obj_get(el->val, "id"), s->id, sizeof s->id);
        int en = 0;
        aiojson_node_bool(aiojson_obj_get(el->val, "enabled"), &en);
        s->enabled = en;
        const AioJsonNode *creds = aiojson_obj_get(el->val, "credentials");
        int si = findStatusService(s->id);
        if (si >= 0) {
          const AioStatusService *ss = &editState.statusCat->services[si];
          for (int k = 0; k < ss->credCount; k++) addServiceCredential(s, creds, ss->credKeys[k]);
        } else {
          // Credential IDs from AIOStreams for services with nonstandard fields.
          static const char *const webdav[] = {"url", "publicUrl", "apiKey", "username", "password", "aiostreamsAuth"};
          if (!strcasecmp(s->id, "nzbdav") || !strcasecmp(s->id, "altmount")) {
            for (size_t k = 0; k < sizeof webdav / sizeof *webdav; k++) addServiceCredential(s, creds, webdav[k]);
          } else if (!strcasecmp(s->id, "stremio_nntp") || !strcasecmp(s->id, "nntp")) {
            addServiceCredential(s, creds, "servers");
          } else if (!strcasecmp(s->id, "stremthru_newz")) {
            addServiceCredential(s, creds, "url");
            addServiceCredential(s, creds, "authToken");
          } else if (!strcasecmp(s->id, "putio")) {
            addServiceCredential(s, creds, "clientId");
            addServiceCredential(s, creds, "token");
          } else if (!strcasecmp(s->id, "seedr")) {
            addServiceCredential(s, creds, "encodedToken");
          } else if (!strcasecmp(s->id, "easynews")) {
            addServiceCredential(s, creds, "username");
            addServiceCredential(s, creds, "password");
          } else if (!strcasecmp(s->id, "pikpak") || !strcasecmp(s->id, "offcloud")) {
            if (!strcasecmp(s->id, "offcloud")) addServiceCredential(s, creds, "apiKey");
            addServiceCredential(s, creds, "email");
            addServiceCredential(s, creds, "password");
          }
        }
        if (creds && creds->type == AIOJSON_OBJECT) {
          for (const AioJsonMember *m = creds->u.obj.first; m && s->credCount < AIO_SERVICE_CREDENTIALS_MAX; m = m->next)
            addServiceCredential(s, creds, m->key);
        }
        if (s->credCount == 0) addServiceCredential(s, creds, "apiKey");
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

static int isNntpServersCredential(const EditServiceInfo *svc, const char *key) {
  return svc && key && !strcmp(key, "servers") &&
         (!strcmp(svc->id, "stremio_nntp") || !strcmp(svc->id, "nntp"));
}

static int isNntpServersPath(const char *path) {
  if (!path || strncmp(path, "services.", 9)) return 0;
  char *end = NULL;
  long idx = strtol(path + 9, &end, 10);
  if (end == path + 9 || idx < 0 || strcmp(end, ".credentials.servers")) return 0;
  EditServiceInfo svcs[AIO_STATUS_SERVICES_MAX];
  int count = readServiceList(svcs, AIO_STATUS_SERVICES_MAX);
  return idx < count && isNntpServersCredential(&svcs[idx], "servers");
}

typedef struct {
  char type[48], name[64];
  int enabled;
  int64_t timeout;
  char resources[96], mediaTypes[96];
} EditPresetInfo;

static void joinArrStr(const AioJsonNode *arr, char *dst, size_t n) {
  if (!dst || !n) return;
  dst[0] = 0;
  if (!arr || arr->type != AIOJSON_ARRAY) return;
  for (const AioJsonElem *el = arr->u.arr.first; el; el = el->next) {
    char tmp[32] = "";
    if (!aiojson_node_str(el->val, tmp, sizeof tmp) || !tmp[0]) continue;
    size_t cur = strlen(dst);
    if (cur && cur + 2 < n) { dst[cur++] = ','; dst[cur] = 0; }
    snprintf(dst + cur, n - cur, "%s", tmp);
  }
}

static void editReadArrJoin(const char *path, char *dst, size_t n) {
  if (!dst || !n) return;
  dst[0] = 0;
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len) return;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root)
    joinArrStr(aiojson_path(d.root, path), dst, n);
  aiojson_arena_free(&a);
}

static int readPresetList(EditPresetInfo *out, int max) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "presets");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        EditPresetInfo *p = &out[n];
        memset(p, 0, sizeof *p);
        aiojson_node_str(aiojson_obj_get(el->val, "type"), p->type, sizeof p->type);
        int en = 1;
        aiojson_node_bool(aiojson_obj_get(el->val, "enabled"), &en);
        p->enabled = en;
        const AioJsonNode *opts = aiojson_obj_get(el->val, "options");
        if (opts && opts->type == AIOJSON_OBJECT) {
          aiojson_node_str(aiojson_obj_get(opts, "name"), p->name, sizeof p->name);
          p->timeout = 15000;
          aiojson_node_int64(&d, aiojson_obj_get(opts, "timeout"), &p->timeout);
          joinArrStr(aiojson_obj_get(opts, "resources"), p->resources, sizeof p->resources);
          joinArrStr(aiojson_obj_get(opts, "mediaTypes"), p->mediaTypes, sizeof p->mediaTypes);
        }
        if (!p->name[0]) snprintf(p->name, sizeof p->name, "%s", p->type[0] ? p->type : "preset");
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

static int buildPresetAddJson(const AioMarketplacePreset *mp, const char *type, const char *name,
                              const char *customUrl, char *out, size_t n) {
  if (out && n) out[0] = 0;
  if (!type || !*type || !out || !n || (mp && mp->disabled)) return 0;
  Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_cs(&w, "type", type);
  char iid[40];
  snprintf(iid, sizeof iid, "%lld", (long long)(SDL_GetTicks() % 1000000u + 100));
  jsw_cs(&w, "instanceId", iid);
  jsw_cb(&w, "enabled", 1);
  jsw_chave(&w, "options"); jsw_obj_ini(&w);
  jsw_cs(&w, "name", name && *name ? name : type);
  const AioPresetOption *timeoutDefault = NULL;
  if (mp) for (int i = 0; i < mp->nOptions; i++) {
    const AioPresetOption *o = &mp->options[i];
    if (!o->secret && o->hasDefault && !strcmp(o->id, "timeout")) { timeoutDefault = o; break; }
  }
  if (timeoutDefault && timeoutDefault->defaultJson[0]) {
    jsw_chave(&w, "timeout"); jsw_bruto(&w, timeoutDefault->defaultJson);
  } else jsw_ci(&w, "timeout", 15000);
  if (customUrl && *customUrl) {
    // Keep the native URL field and the upstream custom preset's manifest field.
    jsw_cs(&w, "url", customUrl);
    jsw_cs(&w, "manifestUrl", customUrl);
  }
  int resourcesDefault = 0;
  if (mp) for (int i = 0; i < mp->nOptions; i++) {
    const AioPresetOption *o = &mp->options[i];
    if (!o->hasDefault || !o->defaultJson[0] || o->secret || !o->id[0] ||
        !strcmp(o->id, "name") || !strcmp(o->id, "timeout")) continue;
    if (customUrl && *customUrl && (!strcmp(o->id, "url") || !strcmp(o->id, "manifestUrl"))) continue;
    if (!strcmp(o->id, "resources")) resourcesDefault = 1;
    jsw_chave(&w, o->id); jsw_bruto(&w, o->defaultJson);
  }
  if (!resourcesDefault && mp && mp->nResources > 0) {
    jsw_chave(&w, "resources"); jsw_arr_ini(&w);
    for (int i = 0; i < mp->nResources; i++) jsw_str(&w, mp->supportedResources[i]);
    jsw_arr_fim(&w);
  } else if (!resourcesDefault && strcasecmp(type, "custom")) {
    jsw_chave(&w, "resources"); jsw_arr_ini(&w);
    jsw_str(&w, "stream");
    jsw_arr_fim(&w);
  }
  jsw_obj_fim(&w);
  jsw_obj_fim(&w);
  const char *txt = jsw_texto_final(&w);
  int ok = txt && strlen(txt) < n;
  if (ok) snprintf(out, n, "%s", txt);
  if (customUrl) wipeBuf(w.p, w.n);
  jsw_livre(&w);
  return ok;
}

static int presetResourceBit(const AioJsonNode *node, const char *const *resources, int count) {
  if (node->type != AIOJSON_STRING) return 0;
  for (int i = 0; i < count; i++) {
    if (strlen(resources[i]) == node->u.str.len && !memcmp(resources[i], node->u.str.text, node->u.str.len))
      return 1 << i;
  }
  return 0;
}

enum { RESOURCE_COUNT = 5, MEDIA_COUNT = 3, RESOURCE_FIRST = 1, MEDIA_FIRST = 6 };
static const char *const resourceIds[] = {"stream", "meta", "catalog", "subtitles", "addon_catalog"};
static const char *const mediaIds[] = {"movie", "series", "anime"};
static const char *const mediaNames[] = {"Filme", "Série", "Anime"};
static struct {
  int active, media, supported, known, declared, total, valid;
  EditPresetInfo preset;
  const char *source;
  const AioStatusCatalog *status;
  int moving, oldMask, locked;
  Uint32 start;
} resourceView;

static const AioStatusCatalog *hubCatalog(void) {
  const AioStatusCatalog *sc = editState.statusCat;
  return sc && sc->loaded && (!snap.http[1] || snap.http[1] / 100 == 2) ? sc : NULL;
}

static int presetMask(const AioJsonNode *arr, const char *const *ids, int count, int fallback) {
  if (!arr || arr->type != AIOJSON_ARRAY) return fallback;
  int mask = 0;
  for (const AioJsonElem *el = arr->u.arr.first; el; el = el->next)
    mask |= presetResourceBit(el->val, ids, count);
  return mask;
}

static int resourceLoad(void) {
  size_t len;
  const char *src = editViewSrc(&len);
  const AioStatusCatalog *sc = hubCatalog();
  if (resourceView.valid && resourceView.source == src && resourceView.status == sc) return 1;
  resourceView.valid = 0;
  EditPresetInfo presets[AIO_MARKETPLACE_MAX];
  int total = readPresetList(presets, AIO_MARKETPLACE_MAX);
  if (subIdx < 0 || subIdx >= total) return 0;
  resourceView.preset = presets[subIdx];
  resourceView.total = total;
  int idx = sc ? findStatusPreset(resourceView.preset.type) : -1;
  const AioMarketplacePreset *mp = idx >= 0 ? &sc->presets[idx] : NULL;
  int supported = 0;
  int declared = mp && mp->nResources > 0;
  if (declared) {
    for (int i = 0; i < mp->nResources; i++)
      for (int j = 0; j < RESOURCE_COUNT; j++)
        if (!strcmp(mp->supportedResources[i], resourceIds[j])) supported |= 1 << j;
  } else supported = (1 << RESOURCE_COUNT) - 1;
  resourceView.known = mp != NULL;
  resourceView.declared = declared;
  resourceView.supported = supported;
  char path[96];
  snprintf(path, sizeof path, "presets.%d.options", subIdx);
  AioJsonArena arena;
  AioJsonDoc doc;
  if (!aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP)) return 0;
  if (aiojson_parse(&arena, src, len, &doc) == AIOJSON_OK) {
    const AioJsonNode *opts = aiojson_path(doc.root, path);
    int initial = !strcasecmp(resourceView.preset.type, "custom") ? supported : 1;
    resourceView.active = presetMask(aiojson_obj_get(opts, "resources"), resourceIds, RESOURCE_COUNT, initial) & supported;
    const AioJsonNode *mediaNode = aiojson_obj_get(opts, "mediaTypes");
    int allMedia = (1 << MEDIA_COUNT) - 1;
    resourceView.media = mediaNode && mediaNode->type == AIOJSON_ARRAY && !mediaNode->u.arr.first
      ? allMedia : presetMask(mediaNode, mediaIds, MEDIA_COUNT, allMedia);
    resourceView.source = src;
    resourceView.status = sc;
    resourceView.valid = 1;
  }
  aiojson_arena_free(&arena);
  return resourceView.valid;
}

static void resourceOpen(void) {
  memset(&resourceView, 0, sizeof resourceView);
  openSub(SUB_PRESET_RESOURCES, subIdx, foco);
  foco = RESOURCE_FIRST;
  resourceLoad();
}

// Preserve extensions and unsupported values verbatim when editing a known flag.
static int presetWriteMask(const char *path, const char *const *ids, int count, int supported, int next) {
  size_t len;
  const char *src = editViewSrc(&len);
  AioJsonArena arena;
  AioJsonDoc doc;
  if (!src || !aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP)) return 0;
  if (aiojson_parse(&arena, src, len, &doc) != AIOJSON_OK) {
    aiojson_arena_free(&arena);
    return 0;
  }
  const AioJsonNode *arr = aiojson_path(doc.root, path);
  Jsw w;
  jsw_iniciar(&w);
  jsw_arr_ini(&w);
  for (int i = 0; i < count; i++) if (next & (1 << i)) jsw_str(&w, ids[i]);
  const AioJsonElem *first = arr && arr->type == AIOJSON_ARRAY ? arr->u.arr.first : NULL;
  for (const AioJsonElem *el = first; el; el = el->next) {
    if (presetResourceBit(el->val, ids, count) & supported) continue;
    const char *raw;
    size_t rawLen;
    if (!aiojson_node_raw(&doc, el->val, &raw, &rawLen)) { w.erro = 1; break; }
    const char *copy = aiojson_arena_strndup(&arena, raw, rawLen);
    if (!copy) { w.erro = 1; break; }
    jsw_bruto(&w, copy);
  }
  jsw_arr_fim(&w);
  const char *raw = jsw_texto_final(&w);
  int ok = raw && editSetRawPath(path, raw);
  jsw_livre(&w);
  aiojson_arena_free(&arena);
  return ok;
}

static void togglePresetResources(Uint32 now) {
  if (!resourceLoad() || foco < 0 || foco >= MEDIA_FIRST + MEDIA_COUNT) return;
  char path[96];
  if (foco == 0) {
    snprintf(path, sizeof path, "presets.%d.enabled", subIdx);
    editToggleBoolDef(path, 1);
  } else if (foco >= MEDIA_FIRST) {
    int next = resourceView.media ^ (1 << (foco - MEDIA_FIRST));
    snprintf(path, sizeof path, "presets.%d.options.mediaTypes", subIdx);
    if (next) presetWriteMask(path, mediaIds, MEDIA_COUNT, 7, next);
  } else {
    int bit = 1 << (foco - RESOURCE_FIRST);
    if (!(resourceView.supported & bit)) return;
    int next = resourceView.active ^ bit;
    snprintf(path, sizeof path, "presets.%d.options.resources", subIdx);
    if (next && !presetWriteMask(path, resourceIds, RESOURCE_COUNT, resourceView.supported, next)) return;
    resourceView.oldMask = resourceView.active;
    resourceView.moving = bit;
    resourceView.locked = !next;
    resourceView.start = now;
  }
  resourceView.valid = 0;
  resourceLoad();
}

static void cyclePresetMediaTypes(int idx, const char *cur) {
  static const char *const kMediaSets[] = {"[]", "[\"movie\"]", "[\"series\"]", "[\"anime\"]", "[\"movie\",\"series\"]"};
  int next = (!cur || !cur[0]) ? 1 : !strcmp(cur, "movie") ? 2 : !strcmp(cur, "series") ? 3 : !strcmp(cur, "anime") ? 4 : 0;
  char p[160];
  snprintf(p, sizeof p, "presets.%d.options.mediaTypes", idx);
  editSetRawPath(p, kMediaSets[next]);
}

static const char *const kFallbackSvcIds[] = {
  "realdebrid", "alldebrid", "torbox", "premiumize", "debridlink", "easynews", "pikpak", "offcloud",
  "easydebrid", "putio", "seedr", "debrider", "nzbdav", "altmount", "stremthru_newz", "stremio_nntp"
};

static int serviceAddCount(void) {
  if (editState.statusCat && editState.statusCat->nServices > 0) return editState.statusCat->nServices;
  return (int)(sizeof kFallbackSvcIds / sizeof kFallbackSvcIds[0]);
}

static const char *serviceAddId(int idx) {
  if (editState.statusCat && editState.statusCat->nServices > 0)
    return (idx >= 0 && idx < editState.statusCat->nServices) ? editState.statusCat->services[idx].id : "";
  int n = (int)(sizeof kFallbackSvcIds / sizeof kFallbackSvcIds[0]);
  return (idx >= 0 && idx < n) ? kFallbackSvcIds[idx] : "";
}

static const char *serviceAddName(int idx) {
  if (editState.statusCat && editState.statusCat->nServices > 0)
    return (idx >= 0 && idx < editState.statusCat->nServices) ? editState.statusCat->services[idx].name : "";
  return serviceAddId(idx);
}

// Filter categories table shared across SUB_FILTROS_LISTAS & SUB_FILTROS_BUCKET.
static const char *const kResOpts[] = {"2160p","1440p","1080p","720p","576p","480p","360p","240p","144p","Unknown"};
static const char *const kQualOpts[] = {"BluRay REMUX","BluRay","WEB-DL","WEBRip","HDRip","BRRip","DVDRip","HDTV","CAM","TS","Unknown"};
static const char *const kEncOpts[] = {"HEVC","AVC","AV1","VP9","XviD"};
static const char *const kVisOpts[] = {"DV","HDR10+","HDR10","HDR","HLG","SDR","10bit","3D","IMAX","AI"};
static const char *const kAudOpts[] = {"Atmos","TrueHD","DTS-HD MA","DTS-HD","DTS","EAC3","AC3","AAC","FLAC","OPUS"};
static const char *const kChanOpts[] = {"7.1","5.1","2.0","1.0"};
static const char *const kLangOpts[] = {"Portuguese","English","Spanish","French","German","Italian","Japanese","Korean","Chinese","Hindi","Russian","Arabic","Dutch","Polish","Turkish"};
static const char *const kTypeOpts[] = {"debrid","p2p","usenet","http","live","external"};

typedef struct {
  const char *label, *base;
  const char *const *opts;
  int nOpts;
  int objKind; // 0 = strings, 1 = preferredRegexPatterns {name,pattern}, 2 = StreamExpressions {expression,enabled}
} FilterCatSpec;

static const FilterCatSpec kFilterCats[] = {
  {"Resoluções", "Resolutions", kResOpts, 10, 0},
  {"Qualidades", "Qualities", kQualOpts, 11, 0},
  {"Codecs (Encodes)", "Encodes", kEncOpts, 5, 0},
  {"Tags visuais (HDR/DV)", "VisualTags", kVisOpts, 10, 0},
  {"Tags de áudio", "AudioTags", kAudOpts, 10, 0},
  {"Canais de áudio", "AudioChannels", kChanOpts, 4, 0},
  {"Idiomas", "Languages", kLangOpts, 15, 0},
  {"Legendas", "Subtitles", kLangOpts, 15, 0},
  {"Tipos de fonte", "StreamTypes", kTypeOpts, 6, 0},
  {"Palavras-chave", "Keywords", NULL, 0, 0},
  {"Expressões Regex", "RegexPatterns", NULL, 0, 1},
  {"Grupos (ReleaseGroups)", "ReleaseGroups", NULL, 0, 0},
  {"Stream Expressions", "StreamExpressions", NULL, 0, 2}
};
enum { NUM_FILTER_CATS = (int)(sizeof kFilterCats / sizeof kFilterCats[0]) };

static const char *const kBucketPfx[4] = {"required", "included", "excluded", "preferred"};
static const char *const kBucketNames[4] = {"Obrigatórios (required)", "Incluídos (included)", "Excluídos (excluded)", "Preferidos (preferred)"};

static void filterBucketPath(int catIdx, int bucket, char *out, size_t n) {
  if (catIdx < 0 || catIdx >= NUM_FILTER_CATS) catIdx = 0;
  if (bucket < 0 || bucket > 3) bucket = 0;
  snprintf(out, n, "%s%s", kBucketPfx[bucket], kFilterCats[catIdx].base);
}

static int readStrArrItems(const char *arrPath, char out[][96], int max) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, arrPath);
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        out[n][0] = 0;
        if (el->val && el->val->type == AIOJSON_STRING) {
          aiojson_node_str(el->val, out[n], 96);
        } else if (el->val && el->val->type == AIOJSON_OBJECT) {
          char n1[48] = "", n2[48] = "";
          aiojson_node_str(aiojson_obj_get(el->val, "name"), n1, sizeof n1);
          if (!aiojson_node_str(aiojson_obj_get(el->val, "pattern"), n2, sizeof n2))
            aiojson_node_str(aiojson_obj_get(el->val, "expression"), n2, sizeof n2);
          if (n1[0] && n2[0]) snprintf(out[n], 96, "%.40s: %.48s", n1, n2);
          else snprintf(out[n], 96, "%s", n2[0] ? n2 : n1);
        }
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

static int toggleStrArrMember(const char *arrPath, const char *val) {
  char items[64][96];
  int n = readStrArrItems(arrPath, items, 64);
  for (int i = 0; i < n; i++) {
    if (!strcmp(items[i], val)) return editArrRemoveIdx(arrPath, i);
  }
  Jsw w; jsw_iniciar(&w); jsw_str(&w, val);
  const char *enc = jsw_texto_final(&w);
  int ok = enc ? editArrInsertRaw(arrPath, n, enc) : 0;
  jsw_livre(&w);
  return ok;
}

typedef struct { const char *label, *path, *pairPath; int elemIdx; int defVal; } LimitSpec;
static const LimitSpec kLimitSpecs[] = {
  {"Global (máximo de resultados)", "resultLimits.global", NULL, 0, 0},
  {"Por serviço", "resultLimits.service", NULL, 0, 0},
  {"Por add-on", "resultLimits.addon", NULL, 0, 0},
  {"Por resolução", "resultLimits.resolution", NULL, 0, 0},
  {"Por qualidade", "resultLimits.quality", NULL, 0, 0},
  {"Por tipo de stream", "resultLimits.streamType", NULL, 0, 0},
  {"Por indexer", "resultLimits.indexer", NULL, 0, 0},
  {"Por grupo", "resultLimits.releaseGroup", NULL, 0, 0},
  {"Tolerância de ano (yearMatching)", "yearMatching.tolerance", NULL, 0, 0},
  {"Tamanho mínimo Filmes (GB)", NULL, "size.global.movies", 0, 0},
  {"Tamanho máximo Filmes (GB)", NULL, "size.global.movies", 1, 0},
  {"Tamanho mínimo Séries (GB)", NULL, "size.global.series", 0, 0},
  {"Tamanho máximo Séries (GB)", NULL, "size.global.series", 1, 0},
  {"Bitrate mínimo Filmes (Mbps)", NULL, "bitrate.global.movies", 0, 0},
  {"Bitrate máximo Filmes (Mbps)", NULL, "bitrate.global.movies", 1, 0},
  {"Semeadores mínimos (required)", NULL, "requiredSeederRange", 0, 0},
  {"Semeadores máximos (required)", NULL, "requiredSeederRange", 1, 0},
  {"Semeadores mínimos (exclude)", NULL, "excludeSeederRange", 0, 0},
  {"Semeadores máximos (exclude)", NULL, "excludeSeederRange", 1, 0},
  {"Idade mínima horas (required)", NULL, "requiredAgeRange", 0, 0},
  {"Idade máxima horas (required)", NULL, "requiredAgeRange", 1, 0},
  {"Idade mínima horas (exclude)", NULL, "excludeAgeRange", 0, 0},
  {"Idade máxima horas (exclude)", NULL, "excludeAgeRange", 1, 0}
};
enum { NUM_LIMIT_SPECS = (int)(sizeof kLimitSpecs / sizeof kLimitSpecs[0]) };

typedef struct { const char *label, *path; int defVal; } BoolRuleSpec;
static const BoolRuleSpec kBoolRuleSpecs[] = {
  {"Excluir resultados em cache (excludeCached)", "excludeCached", 0},
  {"Excluir pacotes de temporada (excludeSeasonPacks)", "excludeSeasonPacks", 0},
  {"Usar SeaDex (enableSeadex)", "enableSeadex", 0},
  {"Filtro de lançamento digital (digitalReleaseFilter)", "digitalReleaseFilter.enabled", 0},
  {"Correspondência de título (titleMatching)", "titleMatching.enabled", 0},
  {"Correspondência temporada/ep (seasonEpisodeMatching)", "seasonEpisodeMatching.enabled", 0},
  {"Correspondência título do episódio", "episodeTitleMatching.enabled", 0},
  {"Inferência de idioma (languageInference)", "languageInference.enabled", 0},
  {"Deduplicador (deduplicator)", "deduplicator.enabled", 0},
  {"AutoPlay (autoPlay)", "autoPlay.enabled", 0},
  {"Estatísticas (statistics)", "statistics.enabled", 0},
  {"Failover automático (failover)", "failover.enabled", 0},
  {"Ocultar erros de add-ons (hideErrors)", "hideErrors", 0},
  {"Verificar conteúdo próprio (checkOwned)", "checkOwned", 0}
};
enum { NUM_BOOL_RULES = (int)(sizeof kBoolRuleSpecs / sizeof kBoolRuleSpecs[0]) };

static const char *const kSortScopes[] = {
  "global","cached","uncached","movies","series","anime",
  "cachedMovies","uncachedMovies","cachedSeries","uncachedSeries","cachedAnime","uncachedAnime"
};
enum { NUM_SORT_SCOPES = (int)(sizeof kSortScopes / sizeof kSortScopes[0]) };

static const char *const kSortKeys[] = {
  "cached","resolution","size","quality","seeders","age","bitrate",
  "visualTag","audioTag","audioChannel","language","streamType","addon","service","regexPatterns","streamExpressions","seadex"
};
enum { NUM_SORT_KEYS = (int)(sizeof kSortKeys / sizeof kSortKeys[0]) };

typedef struct { char key[48], dir[16]; } EditSortItem;
static int readSortItems(const char *scopePath, EditSortItem *out, int max) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, scopePath);
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        aiojson_node_str(aiojson_obj_get(el->val, "key"), out[n].key, sizeof out[n].key);
        if (!aiojson_node_str(aiojson_obj_get(el->val, "direction"), out[n].dir, sizeof out[n].dir))
          snprintf(out[n].dir, sizeof out[n].dir, "desc");
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

typedef struct {
  char id[128], type[32], name[128];
  int enabled, hideable, usePoster, rpdb, shuffle, onlySearch, onlyDiscover;
} EditCatModInfo;

static int readCatModList(EditCatModInfo *out, int max) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "catalogModifications");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        EditCatModInfo *c = &out[n];
        memset(c, 0, sizeof *c);
        c->enabled = 1;
        aiojson_node_str(aiojson_obj_get(el->val, "id"), c->id, sizeof c->id);
        aiojson_node_str(aiojson_obj_get(el->val, "type"), c->type, sizeof c->type);
        aiojson_node_str(aiojson_obj_get(el->val, "name"), c->name, sizeof c->name);
        aiojson_node_bool(aiojson_obj_get(el->val, "enabled"), &c->enabled);
        aiojson_node_bool(aiojson_obj_get(el->val, "hideable"), &c->hideable);
        aiojson_node_bool(aiojson_obj_get(el->val, "usePosterService"), &c->usePoster);
        aiojson_node_bool(aiojson_obj_get(el->val, "rpdb"), &c->rpdb);
        aiojson_node_bool(aiojson_obj_get(el->val, "shuffle"), &c->shuffle);
        aiojson_node_bool(aiojson_obj_get(el->val, "onlyOnSearch"), &c->onlySearch);
        aiojson_node_bool(aiojson_obj_get(el->val, "onlyOnDiscover"), &c->onlyDiscover);
        if (!c->name[0]) snprintf(c->name, sizeof c->name, "%s", c->id[0] ? c->id : "catalog");
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

typedef struct {
  char id[64], name[64], type[24], mergeMethod[32];
  int enabled, nIds;
} EditMergedInfo;

static int readMergedList(EditMergedInfo *out, int max) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "mergedCatalogs");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        EditMergedInfo *m = &out[n];
        memset(m, 0, sizeof *m);
        m->enabled = 1;
        aiojson_node_str(aiojson_obj_get(el->val, "id"), m->id, sizeof m->id);
        aiojson_node_str(aiojson_obj_get(el->val, "name"), m->name, sizeof m->name);
        aiojson_node_str(aiojson_obj_get(el->val, "type"), m->type, sizeof m->type);
        aiojson_node_str(aiojson_obj_get(el->val, "mergeMethod"), m->mergeMethod, sizeof m->mergeMethod);
        aiojson_node_bool(aiojson_obj_get(el->val, "enabled"), &m->enabled);
        const AioJsonNode *ids = aiojson_obj_get(el->val, "catalogIds");
        if (ids && ids->type == AIOJSON_ARRAY) m->nIds = (int)ids->u.arr.count;
        if (!m->name[0]) snprintf(m->name, sizeof m->name, "%s", m->id[0] ? m->id : "merged");
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

static int countContaExportRows(void) {
  int cnt = 3;
  size_t len = 0; const char *src = editViewSrc(&len);
  if (src && len) {
    AioJsonArena a; AioJsonDoc d;
    if (aiojson_arena_init(&a, 256 * 1024)) {
      if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root && d.root->type == AIOJSON_OBJECT) {
        int objN = (int)d.root->u.obj.count;
        cnt += objN < 24 ? objN : 24;
      }
      aiojson_arena_free(&a);
    }
  }
  return cnt;
}

static unsigned int proxyFieldMask(const char *path) {
  if (!path) return 0;
  if (!strcmp(path, "proxy.enabled")) return AIO_PROXY_FIELD_ENABLED;
  if (!strcmp(path, "proxy.id")) return AIO_PROXY_FIELD_ID;
  if (!strcmp(path, "proxy.url")) return AIO_PROXY_FIELD_URL;
  if (!strcmp(path, "proxy.publicUrl")) return AIO_PROXY_FIELD_PUBLIC_URL;
  if (!strcmp(path, "proxy.credentials")) return AIO_PROXY_FIELD_CREDENTIALS;
  if (!strcmp(path, "proxy.publicIp")) return AIO_PROXY_FIELD_PUBLIC_IP;
  if (!strcmp(path, "proxy.proxiedServices")) return AIO_PROXY_FIELD_PROXIED_SERVICES;
  if (!strcmp(path, "proxy.proxiedAddons")) return AIO_PROXY_FIELD_PROXIED_ADDONS;
  return 0;
}

static int isProxyFieldForced(const char *path) {
  const AioStatusCatalog *sc = editState.statusCat;
  if (!sc || !sc->loaded) return 0;
  unsigned int bit = proxyFieldMask(path);
  if (sc->proxyForcedFields) return bit && (sc->proxyForcedFields & bit) != 0;
  return sc->proxyForced == 1;
}

static int guardProxyWritable(const char *path) {
  if (isProxyFieldForced(path)) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Bloqueado pela instância (proxy.forced)."));
    return 0;
  }
  return 1;
}

typedef struct { const char *label, *path, *placeholder; int kind; } SelSyncSpec;
// kind: 0 = URL/string array, 1 = SEL {expression,enabled}, 2 = Regex {name,pattern}/str, 3 = RankedRegex, 4 = RankedSEL
static const SelSyncSpec kSelSyncSpecs[] = {
  {"SEL obrigatórias (required)", "requiredStreamExpressions", "resolution == '2160p'", 1},
  {"SEL incluídas (included)", "includedStreamExpressions", "cached == true", 1},
  {"SEL excluídas (excluded)", "excludedStreamExpressions", "size > 50000000000", 1},
  {"SEL preferidas (preferred)", "preferredStreamExpressions", "hdr && atmos", 1},
  {"Regex obrigatórias (required)", "requiredRegexPatterns", "(?i)dublado", 2},
  {"Regex incluídas (included)", "includedRegexPatterns", "(?i)web-dl", 2},
  {"Regex excluídas (excluded)", "excludedRegexPatterns", "(?i)camrip", 2},
  {"Regex preferidas (preferred)", "preferredRegexPatterns", "(?i)remux", 2},
  {"Regex ranqueadas (ranked)", "rankedRegexPatterns", "(?i)hdr10", 3},
  {"SEL ranqueadas (ranked)", "rankedStreamExpressions", "cached ? 100 : 0", 4},
  {"Sobrescritas Regex (overrides)", "regexOverrides", "(?i)pt-br", 2},
  {"Sobrescritas SEL (overrides)", "selOverrides", "audioTags contains 'Atmos'", 1},
  {"Sync Regex incluídas (URLs)", "syncedIncludedRegexUrls", "https://...", 0},
  {"Sync Regex excluídas (URLs)", "syncedExcludedRegexUrls", "https://...", 0},
  {"Sync Regex preferidas (URLs)", "syncedPreferredRegexUrls", "https://...", 0},
  {"Sync SEL incluídas (URLs)", "syncedIncludedStreamExpressionUrls", "https://...", 0},
  {"Sync SEL excluídas (URLs)", "syncedExcludedStreamExpressionUrls", "https://...", 0},
  {"Sync SEL preferidas (URLs)", "syncedPreferredStreamExpressionUrls", "https://...", 0}
};
enum { NUM_SEL_SYNC_SPECS = (int)(sizeof kSelSyncSpecs / sizeof kSelSyncSpecs[0]) };

static const char *syncListPath(int g) {
  if (g == 100) return "proxy.proxiedServices";
  if (g == 101) return "proxy.proxiedAddons";
  if (g < 0 || g >= NUM_SEL_SYNC_SPECS) g = 0;
  return kSelSyncSpecs[g].path;
}
static const char *syncListLabel(int g) {
  if (g == 100) return i18n("Proxy · Serviços roteados");
  if (g == 101) return i18n("Proxy · Add-ons roteados");
  if (g < 0 || g >= NUM_SEL_SYNC_SPECS) g = 0;
  return i18n(kSelSyncSpecs[g].label);
}
static int syncListKind(int g) {
  if (g >= 0 && g < NUM_SEL_SYNC_SPECS) return kSelSyncSpecs[g].kind;
  return 0;
}
static const char *syncListHint(int g) {
  if (g == 100) return "realdebrid";
  if (g == 101) return "torrentio";
  if (g >= 0 && g < NUM_SEL_SYNC_SPECS) return kSelSyncSpecs[g].placeholder;
  return "";
}

enum { PB_BOOL = 0, PB_INT, PB_STR };
typedef struct { const char *label, *path, *ic; int kind, defVal; } PlaybackSpec;
static const PlaybackSpec kPlaybackSpecs[] = {
  {"Failover automático (failover.enabled)", "failover.enabled", "aj_rotate-cw", PB_BOOL, 0},
  {"Tempo limite de failover (ms)", "failover.timeout", "aj_clock", PB_INT, 15000},
  {"Cache e reprodução (cacheAndPlay)", "cacheAndPlay.enabled", "aj_database", PB_BOOL, 0},
  {"AutoPlay (autoPlay)", "autoPlay.enabled", "aj_gauge", PB_BOOL, 0},
  {"Pré-carregar streams (preloadStreams)", "preloadStreams.enabled", "aj_layers", PB_BOOL, 0},
  {"Pré-cache próximo episódio (precacheNextEpisode)", "precacheNextEpisode", "aj_tv", PB_BOOL, 0},
  {"Pré-cache de stream único (precacheSingleStream)", "precacheSingleStream", "aj_film", PB_BOOL, 0},
  {"Seletor de pré-cache (precacheSelector)", "precacheSelector", "aj_type", PB_STR, 0},
  {"Aviso Você ainda está aí? (areYouStillThere)", "areYouStillThere.enabled", "aj_clock", PB_BOOL, 0},
  {"Estatísticas (statistics.enabled)", "statistics.enabled", "aj_activity", PB_BOOL, 0},
  {"Ocultar erros de add-ons (hideErrors)", "hideErrors", "aj_info", PB_BOOL, 0}
};
enum { NUM_PLAYBACK_SPECS = (int)(sizeof kPlaybackSpecs / sizeof kPlaybackSpecs[0]) };

typedef struct { char condition[96]; int nAddons; } EditGroupInfo;
static int readGroupList(EditGroupInfo *out, int max) {
  size_t len = 0; const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "groups.groupings");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        memset(&out[n], 0, sizeof out[n]);
        aiojson_node_str(aiojson_obj_get(el->val, "condition"), out[n].condition, sizeof out[n].condition);
        const AioJsonNode *ads = aiojson_obj_get(el->val, "addons");
        if (ads && ads->type == AIOJSON_ARRAY) out[n].nAddons = (int)ads->u.arr.count;
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

typedef struct { char name[64], condition[96]; int enabled; } EditVariantInfo;
static int editVariantIdExists(const char *id) {
  size_t len = 0; const char *src = editViewSrc(&len);
  AioJsonArena a; AioJsonDoc d; int found = 0;
  if (!src || !len || !aiojson_arena_init(&a, 256 * 1024)) return 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "variants");
    if (arr && arr->type == AIOJSON_ARRAY)
      for (const AioJsonElem *el = arr->u.arr.first; el && !found; el = el->next) {
        char cur[40] = "";
        if (el->val && el->val->type == AIOJSON_OBJECT) aiojson_node_str(aiojson_obj_get(el->val, "id"), cur, sizeof cur);
        found = cur[0] && !strcmp(cur, id);
      }
  }
  aiojson_arena_free(&a);
  return found;
}
static int readVariantList(EditVariantInfo *out, int max) {
  size_t len = 0; const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "variants");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val || el->val->type != AIOJSON_OBJECT) continue;
        memset(&out[n], 0, sizeof out[n]);
        out[n].enabled = 1;
        aiojson_node_str(aiojson_obj_get(el->val, "name"), out[n].name, sizeof out[n].name);
        if (!aiojson_node_str(aiojson_obj_get(el->val, "when"), out[n].condition, sizeof out[n].condition))
          aiojson_node_str(aiojson_obj_get(el->val, "condition"), out[n].condition, sizeof out[n].condition);
        aiojson_node_bool(aiojson_obj_get(el->val, "enabled"), &out[n].enabled);
        if (!out[n].name[0]) snprintf(out[n].name, sizeof out[n].name, "variant_%d", n + 1);
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

typedef struct { char id[48], name[64]; int enabled; } EditAgentInfo;
static int readClientAgentList(EditAgentInfo *out, int max) {
  size_t len = 0; const char *src = editViewSrc(&len);
  if (!src || !len || !out || max <= 0) return 0;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int n = 0;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    const AioJsonNode *arr = aiojson_path(d.root, "clientAgents");
    if (arr && arr->type == AIOJSON_ARRAY) {
      for (const AioJsonElem *el = arr->u.arr.first; el && n < max; el = el->next) {
        if (!el->val) continue;
        memset(&out[n], 0, sizeof out[n]);
        out[n].enabled = 1;
        if (el->val->type == AIOJSON_STRING) {
          aiojson_node_str(el->val, out[n].name, sizeof out[n].name);
        } else if (el->val->type == AIOJSON_OBJECT) {
          aiojson_node_str(aiojson_obj_get(el->val, "id"), out[n].id, sizeof out[n].id);
          aiojson_node_str(aiojson_obj_get(el->val, "name"), out[n].name, sizeof out[n].name);
          aiojson_node_bool(aiojson_obj_get(el->val, "enabled"), &out[n].enabled);
        }
        if (!out[n].name[0]) snprintf(out[n].name, sizeof out[n].name, "%s", out[n].id[0] ? out[n].id : "client");
        n++;
      }
    }
  }
  aiojson_arena_free(&a);
  return n;
}

static int editContainsNoCase(const char *haystack, const char *needle) {
  size_t n = strlen(needle);
  if (!n) return 1;
  for (; haystack && *haystack; haystack++) if (!strncasecmp(haystack, needle, n)) return 1;
  return 0;
}

enum { MARKET_SEARCH = -2, MARKET_CHIPS = -1, MARKET_INPUT = 34, MARKET_DELAY = 150, MARKET_CUSTOM = 1000 };
typedef struct {
  int rows[AIO_MARKETPLACE_MAX], count;
} MarketResults;
static struct {
  const AioStatusCatalog *catalog;
  const char *source;
  char category[AIO_MARKETPLACE_MAX + 1][32];
  int counts[AIO_MARKETPLACE_MAX + 1], group[AIO_MARKETPLACE_MAX], draft[AIO_MARKETPLACE_MAX];
  int phone, groups, selected, first, editing, pending, transition, oldSelected, attempts;
  float wheelCarry;
  char input[96], query[96], saved[96];
  Uint32 changed, start;
  MarketResults visible, previous;
} market;

static void marketFilter(void) {
  market.visible.count = 0;
  market.first = 0;
  market.wheelCarry = 0;
  if (!market.catalog) return;
  for (int i = 0; i < market.catalog->nPresets; i++) {
    const AioMarketplacePreset *mp = &market.catalog->presets[i];
    if (market.selected && market.group[i] != market.selected) continue;
    if (!editContainsNoCase(mp->name, market.query) && !editContainsNoCase(mp->type, market.query) &&
        !editContainsNoCase(mp->description, market.query) && !editContainsNoCase(mp->category, market.query)) continue;
    market.visible.rows[market.visible.count++] = i;
  }
}

// Keep the dock order from the TV design. Unknown categories follow in server order.
static void marketCategories(const AioStatusCatalog *sc) {
  const char *priority[] = {"Fontes", "Debrid", "Usenet", "Legendas"};
  for (size_t j = 0; j < sizeof priority / sizeof *priority; j++) {
    for (int i = 0; i < sc->nPresets; i++) {
      if (strcasecmp(priority[j], sc->presets[i].category)) continue;
      market.groups++;
      snprintf(market.category[market.groups], sizeof market.category[0], "%s", sc->presets[i].category);
      break;
    }
  }
}

// The manual manifest URL stays available in a loaded catalog unless the instance disabled the custom preset.
static int marketCustomShown(void) {
  return market.catalog && !customPresetDisabled();
}

static void marketRefresh(void) {
  const AioStatusCatalog *sc = hubCatalog();
  const char *src = editViewSrc(NULL);
  if (sc == market.catalog && src == market.source) return;
  char previous[32] = "";
  if (market.selected) snprintf(previous, sizeof previous, "%s", market.category[market.selected]);
  market.source = src;
  market.catalog = sc;
  market.groups = market.selected = market.transition = 0;
  memset(market.counts, 0, sizeof market.counts);
  memset(market.draft, 0, sizeof market.draft);
  if (sc) {
    EditPresetInfo presets[AIO_MARKETPLACE_MAX];
    int n = readPresetList(presets, AIO_MARKETPLACE_MAX);
    market.counts[0] = sc->nPresets;
    marketCategories(sc);
    for (int i = 0; i < sc->nPresets; i++) {
      const AioMarketplacePreset *mp = &sc->presets[i];
      for (int j = 0; j < n; j++)
        if (!strcasecmp(presets[j].type, mp->type)) { market.draft[i] = 1; break; }
      market.group[i] = 0;
      if (!mp->category[0]) continue;
      int group = 1;
      while (group <= market.groups && strcasecmp(market.category[group], mp->category)) group++;
      if (group > market.groups) {
        market.groups++;
        snprintf(market.category[group], sizeof market.category[group], "%s", mp->category);
      }
      market.group[i] = group;
      market.counts[group]++;
      if (!strcasecmp(previous, mp->category)) market.selected = group;
    }
  }
  marketFilter();
  if (!sc || (foco >= market.visible.count && !(foco == MARKET_CUSTOM && marketCustomShown()))) foco = 0;
  if (sc && !market.visible.count && foco != MARKET_CUSTOM) foco = MARKET_SEARCH;
}

static void marketInput(const char *value, Uint32 now) {
  if (!value || !strcmp(value, market.input)) return;
  snprintf(market.input, sizeof market.input, "%s", value);
  market.pending = 1;
  market.changed = now;
}

static void marketUpdate(Uint32 now) {
  marketRefresh();
  if (market.editing) {
    if (entrada == MARKET_INPUT) marketInput(teclado_texto(), now);
    else { // The keyboard was dismissed without committing the preview.
      market.editing = 0;
      marketInput(market.saved, now - MARKET_DELAY);
    }
  }
  if (market.pending && SDL_TICKS_PASSED(now, market.changed + MARKET_DELAY)) {
    market.pending = market.transition = 0;
    snprintf(market.query, sizeof market.query, "%s", market.input);
    marketFilter();
    foco = market.visible.count && !market.editing ? 0 : MARKET_SEARCH;
  }
}

static void marketSelect(int group, Uint32 now) {
  if (group < 0 || group > market.groups || group == market.selected) return;
  market.previous = market.visible;
  market.oldSelected = market.selected;
  market.selected = group;
  market.transition = 1;
  market.start = now;
  marketFilter();
}

static void marketClear(void) {
  market.pending = market.editing = market.transition = 0;
  market.input[0] = market.query[0] = 0;
  marketFilter();
  foco = MARKET_SEARCH;
}

static int marketLoading(void) {
  pthread_mutex_lock(&trava);
  int busy = ocupado;
  pthread_mutex_unlock(&trava);
  return !market.catalog && (pendente || busy);
}

static void marketNavigate(SDL_Keycode k) {
  marketUpdate(SDL_GetTicks());
  if (marketLoading() || market.pending) return;
  if (k == SDLK_PAGEDOWN && foco >= 0 && foco < market.visible.count && !market.input[0]) {
    market.phone = !market.phone;
    return;
  }
  market.phone = 0;
  int n = market.visible.count;
  if (!market.catalog) {
    foco = k == SDLK_RIGHT || k == SDLK_DOWN;
    return;
  }
  if (k == SDLK_RIGHT && foco == MARKET_SEARCH && !market.input[0]) {
    foco = MARKET_CHIPS;
    return;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    if (market.input[0]) { foco = MARKET_SEARCH; return; }
    int group = market.selected + (k == SDLK_RIGHT ? 1 : -1);
    foco = group < 0 ? MARKET_SEARCH : MARKET_CHIPS;
    marketSelect(group, SDL_GetTicks());
  } else if (k == SDLK_UP) {
    if (foco == MARKET_CUSTOM) foco = n ? n - 1 : market.input[0] ? 0 : MARKET_SEARCH;
    else if (foco > 0) foco--;
    else if (foco == 0 && !market.input[0]) foco = MARKET_CHIPS;
    else foco = MARKET_SEARCH;
  } else if (k == SDLK_DOWN) {
    if (foco == MARKET_CUSTOM) return;
    if (foco == MARKET_SEARCH && market.input[0] && !n) foco = 0;
    else if (foco < 0 && n) foco = 0;
    else if (foco >= 0 && foco + 1 < n) foco++;
    else if (marketCustomShown()) foco = MARKET_CUSTOM;
  } else if (n) {
    int from = foco == MARKET_CUSTOM ? n : foco;
    foco = (int)anim_clamp(from + (k == SDLK_PAGEUP ? -6 : 6), 0, n - 1);
  }
}

// The pointer wheel steps the list like the D-pad, from the first row through the manual URL action.
// The remainder survives each notch so short desktop notches and 12 px wheel events add up; only a reversal drops it.
static int marketWheel(const PonteiroRolagem *e) {
  enum { STEP = 24 };
  float *carry = &market.wheelCarry;
  if (e->fase == PONT_ROL_INICIO)
    return e->eixoY && market.catalog && market.visible.count && !marketLoading() && !market.pending;
  if (e->fase != PONT_ROL_MOVER && e->fase != PONT_ROL_INERCIA) return 1;
  if (e->delta * *carry < 0) *carry = 0;
  *carry += e->delta;
  while (*carry >= STEP || *carry <= -STEP) {
    int up = *carry > 0;
    *carry += up ? -STEP : STEP;
    if (up && foco <= 0) continue;
    marketNavigate(up ? SDLK_UP : SDLK_DOWN);
  }
  return 1;
}

static void marketAction(void) {
  marketUpdate(SDL_GetTicks());
  if (marketLoading() || market.pending) return;
  market.phone = 0;
  int n = market.visible.count;
  if (!market.catalog) {
    if (foco == 0) { market.attempts++; geracao++; atualizarRede(0); }
    else if (foco == 1) startCustomAddonInput();
    else subVoltar();
    return;
  }
  if (foco == MARKET_SEARCH) {
    snprintf(market.saved, sizeof market.saved, "%s", market.input);
    market.editing = 1;
    startSubTextKbd(MARKET_INPUT, "", i18n("Buscar"), i18n("Marketplace"), sizeof market.input - 1, 0, market.input);
    return;
  }
  if (foco == MARKET_CHIPS) { foco = n ? 0 : MARKET_SEARCH; return; }
  if (foco == MARKET_CUSTOM || (n && foco == n)) { startCustomAddonInput(); return; }
  if (!n) { marketClear(); return; }
  if (foco < 0 || foco >= n) { subVoltar(); return; }
  const AioMarketplacePreset *mp = &market.catalog->presets[market.visible.rows[foco]];
  if (mp->disabled) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Desativado pela instância"));
    return;
  }
  if (!strcasecmp(mp->type, "custom")) { startCustomAddonInput(); return; }
  char elem[8192];
  if (buildPresetAddJson(mp, mp->type, mp->name, NULL, elem, sizeof elem)) {
    int pos = editArrCount("presets");
    if (editArrInsertRaw("presets", pos, elem)) {
      if (subStackTop && subStack[subStackTop - 1] == SUB_FONTES_PRESETS) subStackTop--;
      subModo = SUB_FONTES_PRESETS;
      openSub(SUB_FONTES_PRESET_DET, pos, pos);
    }
  }
}

static void marketOpen(void) {
  memset(&market, 0, sizeof market);
  marketRefresh();
}
static void marketPhone(int i, int b) {
  (void)i; (void)b;
  market.phone = !market.phone;
}
static void marketClearClick(int i, int b) {
  (void)i; (void)b;
  marketClear();
}

static int countMatchingPresets(const char *needle) {
  if (!needle || !*needle) return 0;
  int found = 0;
  EditPresetInfo prs[AIO_MARKETPLACE_MAX]; int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
  for (int i = 0; i < pn; i++) {
    if (editContainsNoCase(prs[i].type, needle) || editContainsNoCase(prs[i].name, needle)) found++;
  }
  for (int i = 0; i < snap.addons && i < AIO_MAX; i++) {
    if (editContainsNoCase(snap.addon[i].nome, needle)) found++;
  }
  return found;
}

// Import only allowlisted non-secret fields from community templates into draftJson.
static int isSafeCommunityKey(const char *k) {
  static const char *const kSafe[] = {
    "formatter", "sortCriteria", "preferredLanguages", "excludedKeywords",
    "includedResolutions", "excludedResolutions", "requiredResolutions",
    "resultLimits", "deduplicator", "failover", "autoPlay"
  };
  if (!k || aiojson_path_is_secret(k)) return 0;
  for (size_t i = 0; i < sizeof kSafe / sizeof kSafe[0]; i++) {
    if (!strcmp(k, kSafe[i])) return 1;
  }
  return 0;
}

static int editSafeImportCommunityItem(const AioCommunityItem *it) {
  if (!aio_transporte_permite_edicao()) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Edição autenticada indisponível neste transporte (.wgt)."));
    return 0;
  }
  if (!it || !it->hasConfig || !it->configJson[0]) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Item sem bloco de configuração importável."));
    return 0;
  }
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return 0;
  int applied = 0;
  if (aiojson_parse(&a, it->configJson, strlen(it->configJson), &d) == AIOJSON_OK &&
      d.root && d.root->type == AIOJSON_OBJECT) {
    for (const AioJsonMember *m = d.root->u.obj.first; m; m = m->next) {
      if (!isSafeCommunityKey(m->key) || nodeContainsAnySecret(m->val, 0)) continue;
      const char *raw = NULL; size_t rlen = 0;
      if (!aiojson_node_raw(&d, m->val, &raw, &rlen) || !raw || !rlen) continue;
      char *slice = malloc(rlen + 1);
      if (!slice) continue;
      memcpy(slice, raw, rlen); slice[rlen] = 0;
      if (editSetRawPath(m->key, slice)) applied++;
      free(slice);
    }
  }
  aiojson_arena_free(&a);
  if (applied > 0) {
    Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
    jsw_cs(&w, "id", it->id); jsw_cs(&w, "name", it->name);
    if (it->version[0]) jsw_cs(&w, "version", it->version);
    jsw_obj_fim(&w);
    const char *meta = jsw_texto_final(&w);
    if (meta) editArrInsertRaw("appliedTemplates", editArrCount("appliedTemplates"), meta);
    jsw_livre(&w);
    snprintf(mensagem, sizeof mensagem, i18n("Importados %d blocos seguros para o rascunho. Revise antes de aplicar."), applied);
  } else {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Nenhuma chave segura permitida encontrada neste item."));
  }
  return applied;
}

static int subNConteudo(void) {
  if (subModo == SUB_PRESET_RESOURCES) return MEDIA_FIRST + MEDIA_COUNT;
  if (subModo == SUB_CONTA_STATUS) {
    int rows = (editState.statusCat && editState.statusCat->loaded) ? 7 : 1;
    return rows + 2;
  }
  if (subModo == SUB_CONTA_EXPORT) return countContaExportRows() + (authMode != AIO_AUTH_NONE ? 2 : 1);
  if (subModo == SUB_FONTES_SERVICOS) return editArrCount("services") + 2;
  if (subModo == SUB_FONTES_SERVICO_ADD) return serviceAddCount() + 1;
  if (subModo == SUB_FONTES_SERVICO_DET) {
    EditServiceInfo svcs[AIO_STATUS_SERVICES_MAX]; int sn = readServiceList(svcs, AIO_STATUS_SERVICES_MAX);
    return 4 + ((subIdx >= 0 && subIdx < sn) ? svcs[subIdx].credCount : 0) + 1;
  }
  if (subModo == SUB_FONTES_POSTERS) return 6;
  if (subModo == SUB_FONTES_PRESETS) return editArrCount("presets") + 2;
  if (subModo == SUB_FONTES_PRESET_DET) {
    EditPresetInfo prs[AIO_MARKETPLACE_MAX]; int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
    int mpi = (subIdx >= 0 && subIdx < pn) ? findStatusPreset(prs[subIdx].type) : -1;
    return 8 + (mpi >= 0 ? editState.statusCat->presets[mpi].nOptions : 0) + 1;
  }
  if (subModo == SUB_FONTES_MARKETPLACE) {
    marketUpdate(SDL_GetTicks());
    return market.catalog ? market.visible.count + 2 : 3;
  }
  if (subModo == SUB_FILTROS_LISTAS) return NUM_FILTER_CATS + 1;
  if (subModo == SUB_FILTROS_BUCKET) {
    char bPath[64]; filterBucketPath(subGrupo, subBucket, bPath, sizeof bPath);
    if (kFilterCats[subGrupo].nOpts > 0) return 1 + kFilterCats[subGrupo].nOpts + 2;
    return 1 + editArrCount(bPath) + 2;
  }
  if (subModo == SUB_FILTROS_LIMITES) return 2 + NUM_LIMIT_SPECS + 1;
  if (subModo == SUB_FILTROS_REGRAS_BOOL) return 3 + NUM_BOOL_RULES + 1;
  if (subModo == SUB_FILTROS_ORDEM) {
    char sPath[64]; snprintf(sPath, sizeof sPath, "sortCriteria.%s", kSortScopes[subScopeIdx]);
    return 2 + editArrCount(sPath) + 3;
  }
  if (subModo == SUB_FILTROS_ORDEM_ADD) return NUM_SORT_KEYS + 1;
  if (subModo == SUB_FILTROS_PROXY) return 5;
  if (subModo == SUB_CATALOGOS_REMOTOS) return (editState.remoteCats ? editState.remoteCats->count : 0) + 2;
  if (subModo == SUB_CATALOGOS_MODS) return editArrCount("catalogModifications") + 4;
  if (subModo == SUB_CATALOGOS_MOD_DET) return 12;
  if (subModo == SUB_CATALOGOS_MERGED) return editArrCount("mergedCatalogs") + 2;
  if (subModo == SUB_CATALOGOS_MERGED_DET) {
    char iPath[80]; snprintf(iPath, sizeof iPath, "mergedCatalogs.%d.catalogIds", subIdx);
    return 6 + editArrCount(iPath) + 1;
  }
  if (subModo == SUB_CATALOGOS_FORMATTER) return 5;
  if (subModo == SUB_SAUDE_TESTE) return (editState.healthResult ? editState.healthResult->count : 1) + 2;
  if (subModo == SUB_AV_SEL_SYNC) return NUM_SEL_SYNC_SPECS + 4;
  if (subModo == SUB_AV_SYNC_LIST) return editArrCount(syncListPath(subGrupo)) + (subGrupo < 100 ? 3 : 2);
  if (subModo == SUB_AV_GROUPS) return 3 + editArrCount("groups.groupings") + 2;
  if (subModo == SUB_AV_GROUP_DET) {
    char aPath[80]; snprintf(aPath, sizeof aPath, "groups.groupings.%d.addons", subIdx);
    return 4 + editArrCount(aPath) + 1;
  }
  if (subModo == SUB_AV_PROXY) return 9;
  if (subModo == SUB_AV_PLAYBACK) return NUM_PLAYBACK_SPECS + 1;
  if (subModo == SUB_AV_VARIANTS) return 8 + editArrCount("variants") + 3;
  if (subModo == SUB_AV_VARIANT_DET) return 6;
  if (subModo == SUB_AV_COMMUNITY) return 1 + (editState.communityList ? editState.communityList->count : 0) + 3;
  if (subModo == SUB_AV_PROFILES_CLIENTS) return 6 + editArrCount("clientAgents") + 3;
  if (subModo == SUB_AV_ANALYTICS) return 5;
  if (subModo == SUB_AV_WATCHSTATE) return 6;
  return 1;
}

static int subVoltar(void) {
  if (subModo == SUB_FONTES_MARKETPLACE && entrada != 30) {
    if (market.phone) { market.phone = 0; return 1; }
    if (market.input[0] || market.query[0]) { marketClear(); foco = 0; return 1; }
  }
  if (entrada == 30) { celb_fechar_dono(CELB_TECLADO); entrada = 0; }
  if (subStackTop > 0) {
    subStackTop--;
    subModo = subStack[subStackTop];
    foco = subStackFoco[subStackTop];
    subConfirmDel = 0;
    navigationCount = 0;
    return 1;
  }
  int ret = subRetFoco;
  subEditReset();
  foco = ret;
  navigationCount = 0;
  return 1;
}

static int subEvento(SDL_Keycode k) {
  if (subModo == SUB_FONTES_MARKETPLACE) { marketNavigate(k); return 1; }
  if (subModo == SUB_PRESET_RESOURCES) {
    if (k == SDLK_UP && foco > 0) foco--;
    if (k == SDLK_DOWN && foco < MEDIA_FIRST + MEDIA_COUNT - 1) foco++;
    if (k == SDLK_RIGHT && resourceLoad()) {
      if (!resourceView.known) { geracao++; atualizarRede(0); }
      else if (editPendingCount()) mudar(REVISAR);
    }
    return 1;
  }
  if (k == SDLK_LEFT) return 1; // Keep D-pad inside the sub-editor sheet; Esc/Back steps up cleanly.
  if (k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) {
    int delta = k == SDLK_PAGEUP ? -1 : 1;
    if (subModo == SUB_FONTES_SERVICOS || subModo == SUB_FONTES_PRESETS || subModo == SUB_CATALOGOS_MODS) {
      const char *ap = subModo == SUB_FONTES_SERVICOS ? "services" : subModo == SUB_FONTES_PRESETS ? "presets" : "catalogModifications";
      int cnt = editArrCount(ap);
      if (foco >= 0 && foco < cnt && foco + delta >= 0 && foco + delta < cnt && editArrMoveIdx(ap, foco, foco + delta)) foco += delta;
      return 1;
    }
    if (subModo == SUB_FILTROS_ORDEM) {
      char sPath[64]; snprintf(sPath, sizeof sPath, "sortCriteria.%s", kSortScopes[subScopeIdx]);
      int cnt = editArrCount(sPath), idx = foco - 2;
      if (idx >= 0 && idx < cnt && idx + delta >= 0 && idx + delta < cnt && editArrMoveIdx(sPath, idx, idx + delta)) foco += delta;
      return 1;
    }
    if (subModo == SUB_AV_SYNC_LIST) {
      const char *ap = syncListPath(subGrupo);
      if (subGrupo >= 100 && !guardProxyWritable(ap)) return 1;
      int cnt = editArrCount(ap);
      if (foco >= 0 && foco < cnt && foco + delta >= 0 && foco + delta < cnt && editArrMoveIdx(ap, foco, foco + delta)) foco += delta;
      return 1;
    }
    if (subModo == SUB_AV_GROUPS || subModo == SUB_AV_VARIANTS) {
      const char *ap = subModo == SUB_AV_GROUPS ? "groups.groupings" : "variants";
      int baseRow = subModo == SUB_AV_GROUPS ? 3 : 8;
      int cnt = editArrCount(ap), idx = foco - baseRow;
      if (idx >= 0 && idx < cnt && idx + delta >= 0 && idx + delta < cnt && editArrMoveIdx(ap, idx, idx + delta)) foco += delta;
      return 1;
    }
  }
  return 0;
}

static void subAcaoFontes(void) {
  if (subModo == SUB_FONTES_SERVICOS) {
    int cnt = editArrCount("services");
    if (foco < cnt) openSub(SUB_FONTES_SERVICO_DET, foco, foco);
    else if (foco == cnt) openSub(SUB_FONTES_SERVICO_ADD, 0, foco);
    else subVoltar();
  } else if (subModo == SUB_FONTES_SERVICO_ADD) {
    int n = serviceAddCount();
    if (foco < n) {
      char elem[192] = "";
      Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
      jsw_cs(&w, "id", serviceAddId(foco)); jsw_cb(&w, "enabled", 1);
      jsw_chave(&w, "credentials"); jsw_obj_ini(&w); jsw_obj_fim(&w); jsw_obj_fim(&w);
      const char *txt = jsw_texto_final(&w);
      if (txt && strlen(txt) < sizeof elem) snprintf(elem, sizeof elem, "%s", txt);
      jsw_livre(&w);
      int pos = editArrCount("services");
      if (elem[0] && editArrInsertRaw("services", pos, elem)) openSub(SUB_FONTES_SERVICO_DET, pos, pos);
    } else subVoltar();
  } else if (subModo == SUB_FONTES_SERVICO_DET) {
    EditServiceInfo svcs[AIO_STATUS_SERVICES_MAX]; int sn = readServiceList(svcs, AIO_STATUS_SERVICES_MAX);
    if (subIdx < 0 || subIdx >= sn) { subVoltar(); return; }
    EditServiceInfo *s = &svcs[subIdx];
    char p[128];
    if (foco == 0) { snprintf(p, sizeof p, "services.%d.enabled", subIdx); editToggleBool(p); }
    else if (foco == 1) { if (subIdx > 0 && editArrMoveIdx("services", subIdx, subIdx - 1)) subIdx--; }
    else if (foco == 2) { if (subIdx + 1 < sn && editArrMoveIdx("services", subIdx, subIdx + 1)) subIdx++; }
    else if (foco == 3) {
      if (!subConfirmDel) { subConfirmDel = 1; snprintf(mensagem, sizeof mensagem, "%s", i18n("Toque novamente para confirmar remoção")); }
      else if (editArrRemoveIdx("services", subIdx)) { subConfirmDel = 0; subVoltar(); }
    } else if (foco - 4 < s->credCount) {
      const char *key = s->credKeys[foco - 4];
      if (isNntpServersCredential(s, key)) {
        snprintf(mensagem, sizeof mensagem, "%s", i18n("Configure servidores NNTP no editor web do AIOStreams."));
        return;
      }
      snprintf(p, sizeof p, "services.%d.credentials.%s", subIdx, key);
      startSubPhoneInput(20, p, key, i18n("Credenciais ocultas"), 512, 1, NULL);
    } else subVoltar();
  } else if (subModo == SUB_FONTES_POSTERS) {
    static const char *const kPosterSvcs[] = {"none", "rpdb", "top-poster"};
    if (foco == 0) editCycleStr("posterService", kPosterSvcs, 3, "none");
    else if (foco == 1) startSubPhoneInput(21, "rpdbApiKey", "RPDB API Key", i18n("Credenciais ocultas"), 256, 1, NULL);
    else if (foco == 2) startSubPhoneInput(21, "topPosterApiKey", "Top Poster API Key", i18n("Credenciais ocultas"), 256, 1, NULL);
    else if (foco == 3) editToggleBool("usePosterRedirectApi");
    else if (foco == 4) editToggleBool("usePosterServiceForMeta");
    else subVoltar();
  } else if (subModo == SUB_FONTES_PRESETS) {
    int cnt = editArrCount("presets");
    if (foco < cnt) openSub(SUB_FONTES_PRESET_DET, foco, foco);
    else if (foco == cnt) openSub(SUB_FONTES_MARKETPLACE, 0, foco);
    else subVoltar();
  } else if (subModo == SUB_FONTES_PRESET_DET) {
    EditPresetInfo prs[AIO_MARKETPLACE_MAX]; int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
    if (subIdx < 0 || subIdx >= pn) { subVoltar(); return; }
    EditPresetInfo *pr = &prs[subIdx];
    int mpi = findStatusPreset(pr->type);
    const AioMarketplacePreset *mp = mpi >= 0 ? &editState.statusCat->presets[mpi] : NULL;
    int opts = mp ? mp->nOptions : 0;
    char p[160];
    if (foco == 0) { snprintf(p, sizeof p, "presets.%d.enabled", subIdx); editToggleBool(p); }
    else if (foco == 1) { if (subIdx > 0 && editArrMoveIdx("presets", subIdx, subIdx - 1)) subIdx--; }
    else if (foco == 2) { if (subIdx + 1 < pn && editArrMoveIdx("presets", subIdx, subIdx + 1)) subIdx++; }
    else if (foco == 3) {
      if (!subConfirmDel) { subConfirmDel = 1; snprintf(mensagem, sizeof mensagem, "%s", i18n("Toque novamente para confirmar remoção")); }
      else if (editArrRemoveIdx("presets", subIdx)) { subConfirmDel = 0; subVoltar(); }
    } else if (foco == 4) { snprintf(p, sizeof p, "presets.%d.options.name", subIdx); startSubTextKbd(22, p, i18n("Nome"), pr->type, 64, 0, pr->name); }
    else if (foco == 5) {
      char num[24]; snprintf(num, sizeof num, "%lld", (long long)pr->timeout);
      snprintf(p, sizeof p, "presets.%d.options.timeout", subIdx);
      startSubTextKbd(24, p, "Timeout (ms)", "1000..60000", 12, 0, num);
    } else if (foco == 6) {
      resourceOpen();
    } else if (foco == 7) {
      cyclePresetMediaTypes(subIdx, pr->mediaTypes);
    } else if (mp && foco - 8 < opts) {
      const AioPresetOption *o = &mp->options[foco - 8];
      snprintf(p, sizeof p, "presets.%d.options.%s", subIdx, o->id);
      int secret = o->secret || aiojson_path_is_secret(p);
      if (!strcmp(o->type, "boolean")) editToggleBoolDef(p, !strcmp(o->defaultVal, "true"));
      else if (secret) {
        snprintf(subInputStrVal, sizeof subInputStrVal, "string");
        startSubPhoneInput(26, p, o->name[0] ? o->name : o->id, i18n("Credenciais ocultas"), 256, 1, NULL);
      } else if (!strcasecmp(o->type, "multi-select") || !strcasecmp(o->type, "multiselect")) {
        if (!strcmp(o->id, "resources")) resourceOpen();
        else if (!strcmp(o->id, "mediaTypes")) cyclePresetMediaTypes(subIdx, pr->mediaTypes);
        else snprintf(mensagem, sizeof mensagem, "%s", i18n("Edite pelo celular"));
      } else if (o->nChoices > 0) {
        const char *cPtrs[AIO_PRESET_CHOICES_MAX];
        for (int c = 0; c < o->nChoices; c++) cPtrs[c] = o->choices[c];
        editCycleStr(p, cPtrs, o->nChoices, o->defaultVal);
      } else if (!strcmp(o->type, "number")) {
        int64_t cur = 0; char num[32];
        editReadInt64(p, &cur, o->defaultVal[0] ? strtoll(o->defaultVal, NULL, 10) : 0);
        snprintf(num, sizeof num, "%lld", (long long)cur);
        snprintf(subInputStrVal, sizeof subInputStrVal, "number");
        startSubTextKbd(26, p, o->name[0] ? o->name : o->id, o->description, 24, 0, num);
      } else {
        char cur[128];
        editReadStr(p, cur, sizeof cur, o->defaultVal);
        snprintf(subInputStrVal, sizeof subInputStrVal, "string");
        startSubTextKbd(26, p, o->name[0] ? o->name : o->id, o->description, 256, 0, cur);
      }
    } else subVoltar();
  } else if (subModo == SUB_FONTES_MARKETPLACE) marketAction();
}

static void subAcaoFiltros(void) {
  if (subModo == SUB_FILTROS_LISTAS) {
    if (foco < NUM_FILTER_CATS) { subGrupo = foco; subBucket = 0; openSub(SUB_FILTROS_BUCKET, 0, foco); }
    else subVoltar();
  } else if (subModo == SUB_FILTROS_BUCKET) {
    char bPath[64]; filterBucketPath(subGrupo, subBucket, bPath, sizeof bPath);
    const FilterCatSpec *fc = &kFilterCats[subGrupo];
    if (foco == 0) { subBucket = (subBucket + 1) % 4; subConfirmDel = 0; }
    else if (fc->nOpts > 0) {
      if (foco - 1 < fc->nOpts) toggleStrArrMember(bPath, fc->opts[foco - 1]);
      else if (foco == 1 + fc->nOpts) startSubTextKbd(23, bPath, i18n(fc->label), kBucketNames[subBucket], 96, 0, NULL);
      else subVoltar();
    } else {
      int cnt = editArrCount(bPath);
      if (foco - 1 < cnt) editArrRemoveIdx(bPath, foco - 1);
      else if (foco == 1 + cnt) {
        int kd = (fc->objKind == 2) ? 27 : (fc->objKind == 1 && subBucket == 3) ? 28 : 23;
        startSubTextKbd(kd, bPath, i18n(fc->label), kBucketNames[subBucket], 256, 0, NULL);
      } else subVoltar();
    }
  } else if (subModo == SUB_FILTROS_LIMITES) {
    if (foco == 0) { static const char *const m[] = {"independent", "combined"}; editCycleStr("resultLimits.mode", m, 2, "independent"); }
    else if (foco == 1) editToggleBool("yearMatching.enabled");
    else if (foco - 2 < NUM_LIMIT_SPECS) {
      const LimitSpec *ls = &kLimitSpecs[foco - 2];
      char p[160]; int64_t cur = ls->defVal;
      if (ls->pairPath) {
        snprintf(p, sizeof p, "%s.%d", ls->pairPath, ls->elemIdx);
        editReadInt64(p, &cur, ls->defVal);
        snprintf(subInputStrVal, sizeof subInputStrVal, "pair%d", ls->elemIdx);
        char num[32]; snprintf(num, sizeof num, "%lld", (long long)cur);
        startSubTextKbd(29, ls->pairPath, i18n(ls->label), "0..", 20, 0, num);
      } else {
        editReadInt64(ls->path, &cur, ls->defVal);
        char num[32]; snprintf(num, sizeof num, "%lld", (long long)cur);
        startSubTextKbd(24, ls->path, i18n(ls->label), "0..", 20, 0, num);
      }
    } else subVoltar();
  } else if (subModo == SUB_FILTROS_REGRAS_BOOL) {
    if (foco == 0) editCycleTriBool("excludeUncached");
    else if (foco == 1) { static const char *const um[] = {"or", "and"}; editCycleStr("excludeUncachedMode", um, 2, "or"); }
    else if (foco == 2) { static const char *const dm[] = {"preserve", "aggressive", "conservative"}; editCycleStr("deduplicator.multiGroupBehaviour", dm, 3, "preserve"); }
    else if (foco - 3 < NUM_BOOL_RULES) editToggleBoolDef(kBoolRuleSpecs[foco - 3].path, kBoolRuleSpecs[foco - 3].defVal);
    else subVoltar();
  } else if (subModo == SUB_FILTROS_ORDEM) {
    char sPath[64]; snprintf(sPath, sizeof sPath, "sortCriteria.%s", kSortScopes[subScopeIdx]);
    int cnt = editArrCount(sPath);
    if (foco == 0) subScopeIdx = (subScopeIdx + 1) % NUM_SORT_SCOPES;
    else if (foco == 1) subBucket = (subBucket + 1) % 3;
    else if (foco - 2 < cnt) {
      int idx = foco - 2;
      if (subBucket == 0) {
        char dPath[96], dir[16];
        snprintf(dPath, sizeof dPath, "%s.%d.direction", sPath, idx);
        editReadStr(dPath, dir, sizeof dir, "desc");
        editSetStrPath(dPath, !strcmp(dir, "asc") ? "desc" : "asc");
      } else if (subBucket == 1) {
        if (idx > 0 && editArrMoveIdx(sPath, idx, idx - 1)) foco--;
      } else {
        editArrRemoveIdx(sPath, idx);
      }
    } else if (foco == 2 + cnt) openSub(SUB_FILTROS_ORDEM_ADD, 0, foco);
    else if (foco == 3 + cnt) {
      if (subScopeIdx > 0) editDeletePath(sPath);
      else snprintf(mensagem, sizeof mensagem, "%s", i18n("Escopo global não pode ser herdado."));
    } else subVoltar();
  } else if (subModo == SUB_FILTROS_ORDEM_ADD) {
    if (foco < NUM_SORT_KEYS) {
      char sPath[64], elem[128] = "";
      snprintf(sPath, sizeof sPath, "sortCriteria.%s", kSortScopes[subScopeIdx]);
      Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
      jsw_cs(&w, "key", kSortKeys[foco]); jsw_cs(&w, "direction", "desc");
      jsw_obj_fim(&w);
      const char *t = jsw_texto_final(&w);
      if (t && strlen(t) < sizeof elem) snprintf(elem, sizeof elem, "%s", t);
      jsw_livre(&w);
      if (elem[0] && editArrInsertRaw(sPath, editArrCount(sPath), elem)) subVoltar();
    } else subVoltar();
  } else if (subModo == SUB_FILTROS_PROXY) {
    static const char *const pIds[] = {"mediaflow", "stremthru", "builtin", "custom"};
    if (foco == 4) { subVoltar(); return; }
    const char *path = foco == 0 ? "proxy.enabled" : foco == 1 ? "proxy.id" :
                       foco == 2 ? "proxy.url" : foco == 3 ? "proxy.credentials" : NULL;
    if (path && !guardProxyWritable(path)) return;
    if (foco == 0) editToggleBool("proxy.enabled");
    else if (foco == 1) editCycleStr("proxy.id", pIds, 4, "mediaflow");
    else if (foco == 2) startSubPhoneInput(21, "proxy.url", "Proxy URL", i18n("Credenciais ocultas"), 256, 1, NULL);
    else if (foco == 3) startSubPhoneInput(21, "proxy.credentials", "Proxy Credentials", i18n("Credenciais ocultas"), 256, 1, NULL);
  }
}

static void subAcaoCatalogosSaude(void) {
  if (subModo == SUB_CATALOGOS_REMOTOS) {
    int rcN = editState.remoteCats ? editState.remoteCats->count : 0;
    if (foco < rcN) {
      const AioRemoteCatalog *rc = &editState.remoteCats->items[foco];
      EditCatModInfo mods[64]; int mn = readCatModList(mods, 64), found = -1;
      for (int i = 0; i < mn; i++) {
        if (!strcmp(mods[i].id, rc->id) && !strcmp(mods[i].type, rc->type)) { found = i; break; }
      }
      if (found >= 0) {
        subModo = SUB_CATALOGOS_MODS;
        openSub(SUB_CATALOGOS_MOD_DET, found, found);
      } else {
        char elem[512] = "";
        Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
        jsw_cs(&w, "id", rc->id);
        jsw_cs(&w, "type", rc->type);
        jsw_cs(&w, "name", rc->name);
        jsw_cb(&w, "enabled", rc->enabled);
        jsw_cb(&w, "hideable", rc->hideable);
        jsw_cb(&w, "shuffle", 0);
        jsw_obj_fim(&w);
        const char *t = jsw_texto_final(&w);
        if (t && strlen(t) < sizeof elem) snprintf(elem, sizeof elem, "%s", t);
        jsw_livre(&w);
        int pos = editArrCount("catalogModifications");
        if (elem[0] && editArrInsertRaw("catalogModifications", pos, elem)) {
          subModo = SUB_CATALOGOS_MODS;
          openSub(SUB_CATALOGOS_MOD_DET, pos, pos);
        }
      }
    } else if (foco == rcN) startQueryPedido(AIO_OP_FETCH_CATALOGS);
    else subVoltar();
  } else if (subModo == SUB_CATALOGOS_MODS) {
    int cnt = editArrCount("catalogModifications");
    if (foco < cnt) openSub(SUB_CATALOGOS_MOD_DET, foco, foco);
    else if (foco == cnt) { startQueryPedido(AIO_OP_FETCH_CATALOGS); openSub(SUB_CATALOGOS_REMOTOS, 0, foco); }
    else if (foco == cnt + 1) openSub(SUB_CATALOGOS_MERGED, 0, foco);
    else if (foco == cnt + 2) {
      int pos = editArrCount("catalogModifications");
      char elem[256] = "";
      Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
      jsw_cs(&w, "id", "custom"); jsw_cs(&w, "type", "movie"); jsw_cs(&w, "name", "Catalog");
      jsw_cb(&w, "enabled", 1); jsw_obj_fim(&w);
      const char *t = jsw_texto_final(&w); if (t && strlen(t) < sizeof elem) snprintf(elem, sizeof elem, "%s", t);
      jsw_livre(&w);
      if (elem[0] && editArrInsertRaw("catalogModifications", pos, elem)) openSub(SUB_CATALOGOS_MOD_DET, pos, foco);
    } else subVoltar();
  } else if (subModo == SUB_CATALOGOS_MOD_DET) {
    EditCatModInfo mods[64]; int mn = readCatModList(mods, 64);
    if (subIdx < 0 || subIdx >= mn) { subVoltar(); return; }
    char p[128];
    static const char *const kModBools[] = {"enabled", NULL, NULL, NULL, NULL, "hideable", "usePosterService", "rpdb", "shuffle", "onlyOnSearch", "onlyOnDiscover"};
    if (foco == 1) { if (subIdx > 0 && editArrMoveIdx("catalogModifications", subIdx, subIdx - 1)) subIdx--; }
    else if (foco == 2) { if (subIdx + 1 < mn && editArrMoveIdx("catalogModifications", subIdx, subIdx + 1)) subIdx++; }
    else if (foco == 3) {
      if (!subConfirmDel) { subConfirmDel = 1; snprintf(mensagem, sizeof mensagem, "%s", i18n("Toque novamente para confirmar remoção")); }
      else if (editArrRemoveIdx("catalogModifications", subIdx)) { subConfirmDel = 0; subVoltar(); }
    } else if (foco == 4) {
      snprintf(p, sizeof p, "catalogModifications.%d.name", subIdx);
      startSubTextKbd(22, p, i18n("Nome"), mods[subIdx].id, 96, 0, mods[subIdx].name);
    } else if (foco >= 0 && foco <= 10 && kModBools[foco]) {
      snprintf(p, sizeof p, "catalogModifications.%d.%s", subIdx, kModBools[foco]);
      editToggleBool(p);
    } else subVoltar();
  } else if (subModo == SUB_CATALOGOS_MERGED) {
    int cnt = editArrCount("mergedCatalogs");
    if (foco < cnt) openSub(SUB_CATALOGOS_MERGED_DET, foco, foco);
    else if (foco == cnt) {
      char idBuf[40], elem[256] = "";
      snprintf(idBuf, sizeof idBuf, "merged_%u", (unsigned)(SDL_GetTicks() % 100000u));
      Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
      jsw_cs(&w, "id", idBuf); jsw_cs(&w, "name", i18n("Mesclado")); jsw_cs(&w, "type", "movie");
      jsw_cb(&w, "enabled", 1); jsw_cs(&w, "mergeMethod", "interleave");
      jsw_chave(&w, "catalogIds"); jsw_arr_ini(&w); jsw_arr_fim(&w); jsw_obj_fim(&w);
      const char *t = jsw_texto_final(&w); if (t && strlen(t) < sizeof elem) snprintf(elem, sizeof elem, "%s", t);
      jsw_livre(&w);
      int pos = editArrCount("mergedCatalogs");
      if (elem[0] && editArrInsertRaw("mergedCatalogs", pos, elem)) openSub(SUB_CATALOGOS_MERGED_DET, pos, foco);
    } else subVoltar();
  } else if (subModo == SUB_CATALOGOS_MERGED_DET) {
    EditMergedInfo ms[32]; int mn = readMergedList(ms, 32);
    if (subIdx < 0 || subIdx >= mn) { subVoltar(); return; }
    char p[128], iPath[80]; snprintf(iPath, sizeof iPath, "mergedCatalogs.%d.catalogIds", subIdx);
    int nIds = editArrCount(iPath);
    if (nIds > 32) nIds = 32; // mesmo teto da lista: Voltar nao remove id oculto
    if (foco == 0) { snprintf(p, sizeof p, "mergedCatalogs.%d.enabled", subIdx); editToggleBool(p); }
    else if (foco == 1) {
      if (!subConfirmDel) { subConfirmDel = 1; snprintf(mensagem, sizeof mensagem, "%s", i18n("Toque novamente para confirmar remoção")); }
      else if (editArrRemoveIdx("mergedCatalogs", subIdx)) { subConfirmDel = 0; subVoltar(); }
    } else if (foco == 2) { snprintf(p, sizeof p, "mergedCatalogs.%d.name", subIdx); startSubTextKbd(22, p, i18n("Nome"), ms[subIdx].id, 64, 0, ms[subIdx].name); }
    else if (foco == 3) { static const char *const ts[] = {"movie", "series", "anime"}; snprintf(p, sizeof p, "mergedCatalogs.%d.type", subIdx); editCycleStr(p, ts, 3, "movie"); }
    else if (foco == 4) { static const char *const mm[] = {"interleave", "append", "imdb", "tmdb"}; snprintf(p, sizeof p, "mergedCatalogs.%d.mergeMethod", subIdx); editCycleStr(p, mm, 4, "interleave"); }
    else if (foco == 5) startSubTextKbd(23, iPath, "catalogId", "id", 96, 0, NULL);
    else if (foco - 6 < nIds) editArrRemoveIdx(iPath, foco - 6);
    else subVoltar();
  } else if (subModo == SUB_CATALOGOS_FORMATTER) {
    static const char *const kFmtIds[] = {"gdrive", "minimalistic-gdrive", "prism", "torrentio", "light", "compact", "custom"};
    if (foco == 0) editCycleStr("formatter.id", kFmtIds, 7, "gdrive");
    else if (foco == 1) {
      char cur[128] = ""; editReadStr("formatter.definitions.custom.name", cur, sizeof cur, "");
      startSubTextKbd(22, "formatter.definitions.custom.name", i18n("Modelo nome (custom)"), "{stream.name}", 256, 0, cur);
    } else if (foco == 2) {
      char cur[192] = ""; editReadStr("formatter.definitions.custom.description", cur, sizeof cur, "");
      startSubTextKbd(22, "formatter.definitions.custom.description", i18n("Modelo descrição (custom)"), "{stream.size}", 384, 0, cur);
    } else if (foco == 3) startQueryPedido(AIO_OP_PREVIEW_FORMAT);
    else subVoltar();
  } else if (subModo == SUB_SAUDE_TESTE) {
    int rows = editState.healthResult ? editState.healthResult->count : 1;
    if (foco == rows) startQueryPedido(AIO_OP_HEALTH_TEST);
    else if (foco >= rows + 1) subVoltar();
  }
}

static void subAcaoAvancado(void) {
  char p[160];
  if (subModo == SUB_AV_SEL_SYNC) {
    if (foco < NUM_SEL_SYNC_SPECS) { subGrupo = foco; openSub(SUB_AV_SYNC_LIST, 0, foco); }
    else if (foco == NUM_SEL_SYNC_SPECS) openSub(SUB_CATALOGOS_FORMATTER, 0, foco);
    else if (foco == NUM_SEL_SYNC_SPECS + 1) startSubPhoneInput(27, "preferredStreamExpressions", "Stream Expression", "cached && hdr", 384, 0, NULL);
    else if (foco == NUM_SEL_SYNC_SPECS + 2) startQueryPedido(AIO_OP_SYNC_RESOLVE);
    else subVoltar();
  } else if (subModo == SUB_AV_SYNC_LIST) {
    const char *ap = syncListPath(subGrupo);
    int isPx = subGrupo >= 100;
    int cnt = editArrCount(ap);
    int sk = syncListKind(subGrupo);
    int kk = sk == 1 ? 27 : sk == 2 ? 28 : sk == 3 ? 32 : sk == 4 ? 33 : 23;
    if (foco < cnt) {
      if (!isPx || guardProxyWritable(ap)) editArrRemoveIdx(ap, foco);
    } else if (foco == cnt) {
      if (!isPx || guardProxyWritable(ap))
        startSubTextKbd(kk, ap, syncListLabel(subGrupo), syncListHint(subGrupo), 384, 0, NULL);
    } else if (!isPx && foco == cnt + 1) {
      startSubPhoneInput(kk, ap, syncListLabel(subGrupo), syncListHint(subGrupo), 512, 0, NULL);
    } else subVoltar();
  } else if (subModo == SUB_AV_GROUPS) {
    static const char *const gBeh[] = {"parallel", "sequential"};
    int cnt = editArrCount("groups.groupings");
    if (foco == 0) editToggleBool("groups.enabled");
    else if (foco == 1) editCycleStr("groups.behaviour", gBeh, 2, "parallel");
    else if (foco == 2) editToggleBool("dynamicAddonFetching.enabled");
    else if (foco - 3 < cnt) openSub(SUB_AV_GROUP_DET, foco - 3, foco);
    else if (foco == 3 + cnt) {
      if (editArrInsertRaw("groups.groupings", cnt, "{\"condition\":\"true\",\"addons\":[]}"))
        openSub(SUB_AV_GROUP_DET, cnt, foco);
    } else subVoltar();
  } else if (subModo == SUB_AV_GROUP_DET) {
    EditGroupInfo gs[32]; int gn = readGroupList(gs, 32);
    if (subIdx < 0 || subIdx >= gn) { subVoltar(); return; }
    char aPath[80]; snprintf(aPath, sizeof aPath, "groups.groupings.%d.addons", subIdx);
    int nAdd = editArrCount(aPath);
    if (foco == 0) {
      if (!subConfirmDel) { subConfirmDel = 1; snprintf(mensagem, sizeof mensagem, "%s", i18n("Toque novamente para confirmar remoção")); }
      else if (editArrRemoveIdx("groups.groupings", subIdx)) { subConfirmDel = 0; subVoltar(); }
    } else if (foco == 1) {
      snprintf(p, sizeof p, "groups.groupings.%d.condition", subIdx);
      startSubTextKbd(22, p, i18n("Condição"), "true", 256, 0, gs[subIdx].condition);
    } else if (foco == 2) {
      snprintf(p, sizeof p, "groups.groupings.%d.condition", subIdx);
      startSubPhoneInput(22, p, i18n("Condição"), "true", 256, 0, gs[subIdx].condition);
    } else if (foco == 3) startSubTextKbd(23, aPath, "Add-on", "instanceId", 96, 0, NULL);
    else if (foco - 4 < nAdd) editArrRemoveIdx(aPath, foco - 4);
    else subVoltar();
  } else if (subModo == SUB_AV_PROXY) {
    static const char *const pIds[] = {"mediaflow", "stremthru", "builtin", "custom"};
    if (foco == 8) { subVoltar(); return; }
    if (foco == 6) {
      if (!guardProxyWritable("proxy.proxiedServices")) return;
      subGrupo = 100; openSub(SUB_AV_SYNC_LIST, 0, foco); return;
    }
    if (foco == 7) {
      if (!guardProxyWritable("proxy.proxiedAddons")) return;
      subGrupo = 101; openSub(SUB_AV_SYNC_LIST, 0, foco); return;
    }
    const char *path = foco == 0 ? "proxy.enabled" : foco == 1 ? "proxy.id" :
                       foco == 2 ? "proxy.url" : foco == 3 ? "proxy.publicUrl" :
                       foco == 4 ? "proxy.credentials" : foco == 5 ? "proxy.publicIp" : NULL;
    if (path && !guardProxyWritable(path)) return;
    if (foco == 0) editToggleBool("proxy.enabled");
    else if (foco == 1) editCycleStr("proxy.id", pIds, 4, "mediaflow");
    else if (foco == 2) startSubPhoneInput(21, "proxy.url", "Proxy URL", i18n("Credenciais ocultas"), 256, 1, NULL);
    else if (foco == 3) startSubPhoneInput(21, "proxy.publicUrl", "Proxy Public URL", i18n("Credenciais ocultas"), 256, 1, NULL);
    else if (foco == 4) startSubPhoneInput(21, "proxy.credentials", "Proxy Credentials", i18n("Credenciais ocultas"), 256, 1, NULL);
    else if (foco == 5) {
      char ip[64] = ""; editReadStr("proxy.publicIp", ip, sizeof ip, "");
      startSubTextKbd(22, "proxy.publicIp", "Proxy Public IP", "203.0.113.10", 64, 0, ip);
    }
  } else if (subModo == SUB_AV_PLAYBACK) {
    if (foco >= 0 && foco < NUM_PLAYBACK_SPECS) {
      const PlaybackSpec *sp = &kPlaybackSpecs[foco];
      if (sp->kind == PB_BOOL) editToggleBoolDef(sp->path, sp->defVal);
      else if (sp->kind == PB_INT) {
        int64_t cur = sp->defVal; char num[32];
        editReadInt64(sp->path, &cur, sp->defVal);
        snprintf(num, sizeof num, "%lld", (long long)cur);
        startSubTextKbd(24, sp->path, i18n(sp->label), "0..", 16, 0, num);
      } else {
        char cur[128] = ""; editReadStr(sp->path, cur, sizeof cur, "");
        startSubTextKbd(22, sp->path, i18n(sp->label), "cached", 128, 0, cur);
      }
    } else subVoltar();
  } else if (subModo == SUB_AV_VARIANTS) {
    static const char *const kMerges[] = {"override", "merge", "deepMerge"};
    int vn = editArrCount("variants");
    if (foco == 0) {
      snprintf(mensagem, sizeof mensagem, "%s",
               editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)") : i18n("Nenhuma"));
    } else if (foco == 1) editToggleBool("parentConfigSettings.enabled");
    else if (foco == 2) editCycleStr("parentConfigSettings.mergeStrategy", kMerges, 3, "override");
    else if (foco == 3) editToggleBool("healthChecks.enabled");
    else if (foco == 4) {
      int64_t cur = 300; char num[32]; editReadInt64("healthChecks.interval", &cur, 300);
      snprintf(num, sizeof num, "%lld", (long long)cur);
      startSubTextKbd(24, "healthChecks.interval", "healthChecks.interval", "60..", 16, 0, num);
    } else if (foco == 5) {
      int64_t cur = 3; char num[32]; editReadInt64("healthChecks.threshold", &cur, 3);
      snprintf(num, sizeof num, "%lld", (long long)cur);
      startSubTextKbd(24, "healthChecks.threshold", "healthChecks.threshold", "1..", 12, 0, num);
    } else if (foco == 6) editToggleBool("healthChecks.autoDisable");
    else if (foco == 7) { startQueryPedido(AIO_OP_HEALTH_TEST); openSub(SUB_SAUDE_TESTE, 0, foco); }
    else if (foco - 8 < vn) openSub(SUB_AV_VARIANT_DET, foco - 8, foco);
    else if (foco == 8 + vn) {
      char rawVariant[192];
      int variantNo = vn + 1;
      char variantId[24];
      do { snprintf(variantId, sizeof variantId, "tv-%d", variantNo++); } while (editVariantIdExists(variantId));
      snprintf(rawVariant, sizeof rawVariant, "{\"id\":\"%s\",\"name\":\"TV %d\",\"script\":\"\",\"when\":\"true\",\"enabled\":true}", variantId, variantNo - 1);
      if (editArrInsertRaw("variants", vn, rawVariant))
        openSub(SUB_AV_VARIANT_DET, vn, foco);
    } else if (foco == 9 + vn) startQueryPedido(AIO_OP_VARIANTS_EVAL);
    else subVoltar();
  } else if (subModo == SUB_AV_VARIANT_DET) {
    EditVariantInfo vs[32]; int vn = readVariantList(vs, 32);
    if (subIdx < 0 || subIdx >= vn) { subVoltar(); return; }
    if (foco == 0) { snprintf(p, sizeof p, "variants.%d.enabled", subIdx); editToggleBool(p); }
    else if (foco == 1) {
      if (!subConfirmDel) { subConfirmDel = 1; snprintf(mensagem, sizeof mensagem, "%s", i18n("Toque novamente para confirmar remoção")); }
      else if (editArrRemoveIdx("variants", subIdx)) { subConfirmDel = 0; subVoltar(); }
    } else if (foco == 2) {
      snprintf(p, sizeof p, "variants.%d.name", subIdx);
      startSubTextKbd(22, p, i18n("Nome"), "TV", 64, 0, vs[subIdx].name);
    } else if (foco == 3) {
      snprintf(p, sizeof p, "variants.%d.when", subIdx);
      startSubTextKbd(22, p, i18n("Condição"), "true", 256, 0, vs[subIdx].condition);
    } else if (foco == 4) {
      snprintf(p, sizeof p, "variants.%d.when", subIdx);
      startSubPhoneInput(22, p, i18n("Condição"), "true", 256, 0, vs[subIdx].condition);
    } else subVoltar();
  } else if (subModo == SUB_AV_COMMUNITY) {
    static const char *const kKinds[] = {"templates", "formats", "regex"};
    int cnt = editState.communityList ? editState.communityList->count : 0;
    if (foco == 0) {
      subGrupo = (subGrupo + 1) % 3;
      startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, kKinds[subGrupo % 3]);
    } else if (foco - 1 < cnt) {
      editSafeImportCommunityItem(&editState.communityList->items[foco - 1]);
    } else if (foco == 1 + cnt) {
      startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, kKinds[subGrupo % 3]);
    } else if (foco == 2 + cnt) {
      subEditReset(); mudar(REVISAR);
    } else subVoltar();
  } else if (subModo == SUB_AV_PROFILES_CLIENTS) {
    static const char *const kPush[] = {"merge", "replace", "none"};
    int cnt = editArrCount("clientAgents");
    if (foco == 0) {
      snprintf(mensagem, sizeof mensagem, "%s · #%d", usuario[0] ? usuario : "@local", perfil + 1);
    } else if (foco == 1) editCycleStr("linkedAccounts.pushBehaviour", kPush, 3, "merge");
    else if (foco == 2) {
      char cur[128] = ""; editReadStr("manifestNotice", cur, sizeof cur, "");
      startSubTextKbd(22, "manifestNotice", "manifestNotice", i18n("Aviso opcional"), 192, 0, cur);
    } else if (foco == 3) editToggleBool("externalDownloads");
    else if (foco == 4) editToggleBool("autoRemoveDownloads");
    else if (foco == 5) editToggleBool("checkOwned");
    else if (foco - 6 < cnt) {
      snprintf(p, sizeof p, "clientAgents.%d.enabled", foco - 6);
      editToggleBool(p);
    } else if (foco == 6 + cnt) {
      startSubTextKbd(31, "clientAgents", "clientAgent", "NuvioTV", 64, 0, NULL);
    } else if (foco == 7 + cnt) {
      if (cnt > 0) editArrRemoveIdx("clientAgents", cnt - 1);
    } else subVoltar();
  } else if (subModo == SUB_AV_ANALYTICS) {
    if (foco == 0) editToggleBool("statistics.enabled");
    else if (foco == 3) { subEditReset(); mudar(SAUDE); }
    else if (foco >= 4) subVoltar();
  } else if (subModo == SUB_AV_WATCHSTATE) {
    if (foco == 2) editToggleBool("checkOwned");
    else if (foco == 3) editToggleBool("statistics.enabled");
    else if (foco == 4) { subEditReset(); mudar(editPendingCount() > 0 ? REVISAR : CONTA); }
    else if (foco >= 5) subVoltar();
  }
}

static void subAcao(void) {
  if (subModo == SUB_PRESET_RESOURCES) { togglePresetResources(SDL_GetTicks()); return; }
  if (subModo == SUB_CONTA_STATUS) {
    int rows = (editState.statusCat && editState.statusCat->loaded) ? 7 : 1;
    if (foco == rows) { geracao++; atualizarRede(0); }
    else if (foco >= rows + 1) subVoltar();
  } else if (subModo == SUB_CONTA_EXPORT) {
    int rows = countContaExportRows();
    if (authMode != AIO_AUTH_NONE && foco == rows) { startLogoutSession(); subVoltar(); }
    else if (foco >= rows) subVoltar();
  } else if (subModo >= SUB_FONTES_SERVICOS && subModo <= SUB_FONTES_MARKETPLACE) subAcaoFontes();
  else if (subModo >= SUB_FILTROS_LISTAS && subModo <= SUB_FILTROS_PROXY) subAcaoFiltros();
  else if (subModo >= SUB_AV_SEL_SYNC && subModo <= SUB_AV_WATCHSTATE) subAcaoAvancado();
  else subAcaoCatalogosSaude();
}

static void subReceber(const char *texto) {
  int kind = entrada;
  if (kind == 30) kind = subInputKind;
  if (kind == MARKET_INPUT) {
    market.editing = 0;
    marketInput(texto ? texto : "", SDL_GetTicks());
    if (!market.pending) foco = market.visible.count ? 0 : MARKET_SEARCH;
    return;
  }
  if (!texto || !*texto) { wipeBuf(subInputStrVal, sizeof subInputStrVal); return; }
  if (kind == 20 && isNntpServersPath(subInputPath)) {
    snprintf(mensagem, sizeof mensagem, "%s", i18n("Configure servidores NNTP no editor web do AIOStreams."));
    wipeBuf(subInputStrVal, sizeof subInputStrVal);
    return;
  }
  if (!strncmp(subInputPath, "proxy.", 6) && !guardProxyWritable(subInputPath)) {
    wipeBuf(subInputStrVal, sizeof subInputStrVal);
    return;
  }
  if (kind == 20 || kind == 21 || kind == 22) editSetStrPath(subInputPath, texto);
  else if (kind == 23) {
    Jsw w; jsw_iniciar(&w); jsw_str(&w, texto);
    const char *enc = jsw_texto_final(&w);
    if (enc) editArrInsertRaw(subInputPath, editArrCount(subInputPath), enc);
    jsw_livre(&w);
  } else if (kind == 24 || kind == 29) {
    char *end = NULL;
    long long v = strtoll(texto, &end, 10);
    if (end && end != texto && *end == 0) {
      if (kind == 29) editSetPairElem(subInputPath, !strcmp(subInputStrVal, "pair1") ? 1 : 0, (int64_t)v);
      else editSetIntPath(subInputPath, (int64_t)v);
    } else snprintf(mensagem, sizeof mensagem, "%s", i18n("Valor numérico inválido."));
  } else if (kind == 25) {
    if (customPresetDisabled()) {
      snprintf(mensagem, sizeof mensagem, "%s", i18n("Desativado pela instância"));
      wipeBuf(subInputStrVal, sizeof subInputStrVal);
      return;
    }
    char elem[2 * 2048 + 512];
    int mpi = findStatusPreset("custom");
    const AioMarketplacePreset *mp = mpi >= 0 ? &editState.statusCat->presets[mpi] : NULL;
    size_t scheme = !strncasecmp(texto, "https://", 8) ? 8 : !strncasecmp(texto, "http://", 7) ? 7 : 0;
    if (scheme && strcspn(texto + scheme, "/?#") > 0 && !strpbrk(texto, " \t\r\n\\") &&
        buildPresetAddJson(mp, "custom", "Custom", texto, elem, sizeof elem)) {
      int inserted = editArrInsertRaw(subInputPath, editArrCount(subInputPath), elem);
      wipeBuf(elem, sizeof elem);
      if (inserted) snprintf(mensagem, sizeof mensagem, "%s", i18n("Rascunho"));
    } else snprintf(mensagem, sizeof mensagem, "%s", i18n("URL inválida."));
  } else if (kind == 26) {
    if (!strcmp(subInputStrVal, "number")) {
      char *end = NULL; long long v = strtoll(texto, &end, 10);
      if (end && end != texto && *end == 0) editSetIntPath(subInputPath, (int64_t)v);
      else snprintf(mensagem, sizeof mensagem, "%s", i18n("Valor numérico inválido."));
    } else editSetStrPath(subInputPath, texto);
  } else if (kind == 27 || kind == 28 || kind == 31 || kind == 32 || kind == 33) {
    char elem[640] = "";
    Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
    if (kind == 27) { jsw_cs(&w, "expression", texto); jsw_cb(&w, "enabled", 1); }
    else if (kind == 28) { jsw_cs(&w, "name", texto); jsw_cs(&w, "pattern", texto); }
    else if (kind == 31) { jsw_cs(&w, "id", texto); jsw_cs(&w, "name", texto); jsw_cb(&w, "enabled", 1); }
    else if (kind == 32) { jsw_cs(&w, "name", texto); jsw_cs(&w, "pattern", texto); jsw_ci(&w, "score", 100); }
    else { jsw_cs(&w, "expression", texto); jsw_ci(&w, "score", 100); }
    jsw_obj_fim(&w);
    const char *t = jsw_texto_final(&w);
    if (t && strlen(t) < sizeof elem) snprintf(elem, sizeof elem, "%s", t);
    jsw_livre(&w);
    if (elem[0]) editArrInsertRaw(subInputPath, editArrCount(subInputPath), elem);
  }
  wipeBuf(subInputStrVal, sizeof subInputStrVal);
}

static void aioStatusAppendLimit(char *dst, size_t cap, const char *label, int value) {
  if (!dst || !cap || value < 0) return;
  size_t used = strlen(dst);
  if (used >= cap) return;
  snprintf(dst + used, cap - used, "%s%s:%d", used ? " · " : "", label, value);
}

static void aioStatusLimitsText(const AioStatusCatalog *sc, char *dst, size_t cap) {
  if (!dst || !cap) return;
  dst[0] = 0;
  if (!sc) return;
  if (sc->maxMergedCatalogSources < 0 && sc->maxAddons >= 0 && sc->maxCatalogs >= 0 && sc->maxFilters >= 0) {
    snprintf(dst, cap, i18n("add-ons:%d · catálogos:%d · filtros:%d"),
             sc->maxAddons, sc->maxCatalogs, sc->maxFilters);
    return;
  }
  aioStatusAppendLimit(dst, cap, i18n("Add-ons"), sc->maxAddons);
  aioStatusAppendLimit(dst, cap, i18n("Fontes mescladas"), sc->maxMergedCatalogSources);
  aioStatusAppendLimit(dst, cap, i18n("Catálogos"), sc->maxCatalogs);
  aioStatusAppendLimit(dst, cap, i18n("Filtros"), sc->maxFilters);
}

static void subSecoesConta(void) {
  char tmp[256];
  if (subModo == SUB_CONTA_STATUS) {
    const AioStatusCatalog *sc = editState.statusCat;
    int rows = 1;
    if (sc && sc->loaded) {
      rows = 7;
      secAdd(0, i18n("Instância"), "aj_server", NULL, i18n("Versão"), sc->version[0] ? sc->version : "—");
      secAdd(1, i18n("Instância"), "aj_info", NULL, i18n("Canal"), sc->channel[0] ? sc->channel : "—");
      secAdd(2, i18n("Capacidades"), "aj_search", NULL, "/api/v1/search", i18n(sc->searchApiDisabled == 1 ? "Desativado pela instância" : sc->searchApiDisabled == 0 ? "Disponível" : "Não informado"));
      secAdd(3, i18n("Capacidades"), "aj_layers", NULL, "P2P", i18n(sc->allowP2P < 0 ? "Não informado" : sc->allowP2P ? "Permitido" : "Desativado"));
      const char *proxyState = sc->proxyForced == 1 ? i18n("Obrigatório") : sc->proxyEnabled == 1 ? i18n("Ativado") : sc->proxyEnabled == 0 ? i18n("Desativado") : i18n("Não informado");
      snprintf(tmp, sizeof tmp, "%s%s%s", proxyState,
               sc->forcedProxyId[0] ? " · " : "", sc->forcedProxyId);
      secAdd(4, i18n("Capacidades"), "aj_network", NULL, "Proxy", tmp);
      snprintf(tmp, sizeof tmp, "%d %s · %d %s", sc->nPresets, i18n("Add-ons"), sc->nServices, i18n("Serviços"));
      secAdd(5, i18n("Capacidades"), "aj_puzzle", NULL, "Marketplace", tmp);
      { char limTxt[192] = "";
        aioStatusLimitsText(sc, limTxt, sizeof limTxt);
        secAdd(6, i18n("Limites"), "aj_sliders-horizontal", NULL, i18n("Cotas e limites"), limTxt[0] ? limTxt : i18n("Não informado")); }
    } else secAdd(0, i18n("Instância"), "aj_info", NULL, i18n("Não informado"), i18n("Atualize para carregar /api/v1/status."));
    int ids[] = {rows, rows + 1}; const char *nomes[] = {i18n("Atualizar"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Status e capacidades"), sc && sc->loaded ? sc->version : NULL, NULL, 0, host);
    secFato(i18n("Sessão"), authMode == AIO_AUTH_SESSION ? i18n("Cookie em RAM") : authMode == AIO_AUTH_BASIC ? i18n("Basic em RAM") : i18n("Somente leitura"), NULL);
    if (sc && sc->loaded && (sc->maxAddons >= 0 || sc->maxMergedCatalogSources >= 0 || sc->maxCatalogs >= 0 || sc->maxFilters >= 0)) {
      char limTxt[192];
      aioStatusLimitsText(sc, limTxt, sizeof limTxt);
      secFato(i18n("Limites"), limTxt, NULL);
    }
    return;
  }
  secAdd(0, i18n("Identidade"), "aj_info", NULL, "parentConfig", i18n(editState.hasParentConfig ? "Configuração base herdada (parentConfig ativa)" : "Nenhuma"));
  secAdd(1, i18n("Identidade"), "aj_layers", NULL, i18n("Variantes"), editState.hasVariants ? (editState.variantSummary[0] ? editState.variantSummary : "1") : i18n("Nenhuma"));
  secAdd(2, i18n("Identidade"), "aj_lock", NULL, i18n("Sessão"), authMode == AIO_AUTH_SESSION ? i18n("Cookie em RAM") : authMode == AIO_AUTH_BASIC ? i18n("Basic em RAM") : i18n("Somente leitura"));
  int row = 3;
  size_t len = 0; const char *src = editViewSrc(&len);
  if (src && len) {
    AioJsonArena a; AioJsonDoc d;
    if (aiojson_arena_init(&a, 256 * 1024)) {
      if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root && d.root->type == AIOJSON_OBJECT) {
        int shown = 0;
        for (const AioJsonMember *m = d.root->u.obj.first; m && shown < 24; m = m->next) {
          char val[128]; formatRedactedSummary(&d, m->key, m->val, val, sizeof val);
          secAdd(row++, i18n("Configuração (segredos ocultos)"), NULL, NULL, m->key, val);
          shown++;
        }
      }
      aiojson_arena_free(&a);
    }
  }
  if (authMode != AIO_AUTH_NONE) {
    int ids[] = {row, row + 1}; const char *nomes[] = {i18n("Sair deste aparelho"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
  } else {
    int ids[] = {row}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
  }
  secTopo(i18n("Resumo mascarado"), NULL, NULL, 0, i18n("Credenciais ocultas"));
  secFato(i18n("Origem"), identidade.origin[0] ? identidade.origin : host, NULL);
}

static int presetPanel(void) {
  return pagina == FONTES && (subModo == SUB_FONTES_MARKETPLACE || subModo == SUB_PRESET_RESOURCES);
}

static void presetBreadcrumb(float x, float y, float alpha) {
  int resources = subModo == SUB_PRESET_RESOURCES;
  const char *items[] = {i18n("Gerenciar add-ons"), i18n("Hub AIOStreams"), i18n("Add-ons e serviços"),
                         resources ? i18n("Configurar add-ons") : i18n("Marketplace"), resourceView.preset.name};
  for (int i = resources; i < 4 + resources; i++) {
    int leaf = i == 3 + resources;
    x += hubTxtBruta(hubPapel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), items[i], x, y - 5, 304,
                     leaf ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_3, alpha, 0) + 14;
    if (!leaf) gfx_icone((GfxRect){x, y + 1, 16, 16}, "aj_chevron-right", GFX_TOK_RGB(NV_C_GLASS_FG), .7f * alpha);
    x += 30;
  }
}

static TxtEstilo presetCaption(void) { return hubPapel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT); }
static TxtEstilo presetBody(int bold) {
  return hubPapel(NV_TXT_BODY_L_SIZE, bold ? NV_TXT_BODY_L_STRONG_WEIGHT : NV_TXT_BODY_L_WEIGHT);
}
static void presetHeading(const char *name, const char *sub) {
  hubTxtBruta(hubPapel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), name, 212, 149, 688, NV_C_TEXT_PRIMARY, 1, 0);
  bloco(sub, 212, 201, 620, 2);
}
static void presetFact(const char *label, const char *value) {
  hubTxtBruta(presetCaption(), label, 996, secFY + 4, 192, NV_C_GLASS_FG_3, 1, 0);
  hubTxtBruta(presetBody(0), value, 1200, secFY, 635, NV_C_TEXT_PRIMARY, 1, 0);
  secFY += 41;
}
static void presetKicker(const char *label, float x, float y) {
  plrui_kicker(label, x, y, GFX_TOK_BYTES(NV_C_GLASS_FG), .6f);
}
static void appendPresetValue(char *dst, size_t cap, const char *value) {
  size_t n = strlen(dst);
  if (n + strlen(value) + 5 < cap) snprintf(dst + n, cap - n, "%s%s", n ? " · " : "", value);
}
static int resourceNames(int mask, char *dst, size_t cap) {
  int count = 0;
  dst[0] = 0;
  for (int i = 0; i < RESOURCE_COUNT; i++) if (mask & (1 << i)) {
    count++;
    appendPresetValue(dst, cap, resourceIds[i]);
  }
  return count;
}
static float resourceProgress(Uint32 elapsed, int reduced) {
  return reduced ? anim_clamp(elapsed / 120.f, 0, 1) : hubCubicFocus(elapsed / 180.f);
}
static float resourceShake(Uint32 elapsed, int reduced) {
  if (reduced || elapsed >= 240) return 0;
  return 4 * sinf(elapsed * 6.2831853f / 80);
}
static void presetSwitch(float y, int on, int disabled, int moving, Uint32 elapsed) {
  int red = hubReduzido();
  float progress = moving && !resourceView.locked ? resourceProgress(elapsed, red) : 1;
  float mix = on ? progress : 1 - progress;
  float x = 836 + (moving && resourceView.locked ? resourceShake(elapsed, red) : 0);
  float alpha = disabled ? .4f : 1;
  GfxRect track = {x, y - 18, 64, 36};
  hubCor(track, NV_R_PILL, NV_C_GLASS_FG, (.055f + .08f * mix) * alpha);
  hubAnel(track, NV_R_PILL, 2, NV_C_GLASS_FG, .5f * alpha);
  if (red) {
    hubCor((GfxRect){x + 4, y - 14, 28, 28}, NV_R_PILL, NV_C_GLASS_FG, .55f * (1 - mix) * alpha);
    hubCor((GfxRect){x + 30, y - 14, 28, 28}, NV_R_PILL, NV_C_GLASS_FG, mix * alpha);
  } else hubCor((GfxRect){x + 4 + 26 * mix, y - 14, 28, 28}, NV_R_PILL, NV_C_GLASS_FG, (.55f + .45f * mix) * alpha);
}

static void resourceReview(int i, int b) {
  (void)i; (void)b;
  if (editPendingCount()) mudar(REVISAR);
}
static void presetRetry(int i, int b) {
  (void)i; (void)b;
  geracao++;
  atualizarRede(0);
}
static void resourceDraw(Uint32 now) {
  static const char *const names[] = {"Stream", "Meta", "Catalog", "Subtitles", "Addon Catalog"};
  static const char *const hints[] = {"Fontes de vídeo para tocar", "Ficha do título: pôster, sinopse, elenco",
    "Fileiras de títulos na Home", "Legendas para os vídeos", "Lista de outros add-ons"};
  static const char *const iconsRow[] = {"aj_power", "aj_play", "aj_info", "aj_library", "aj_captions", "aj_puzzle", "aj_film", "aj_tv", "aj_sparkles"};
  if (!resourceLoad()) { presetHeading(i18n("Recursos"), i18n("Não informado")); return; }
  const EditPresetInfo *pr = &resourceView.preset;
  char buf[512], active[128], declared[128];
  int mask = resourceView.active, supported = resourceView.supported;
  int count = resourceNames(mask, active, sizeof active);
  int total = resourceNames(supported, declared, sizeof declared);
  snprintf(buf, sizeof buf, i18n("Add-on do rascunho · posição %d de %d"), subIdx + 1, resourceView.total);
  presetHeading(pr->name, buf);
  presetKicker(i18n("RECURSOS"), 212, 330);
  presetKicker(i18n("TIPOS DE MÍDIA"), 212, 764);
  Uint32 elapsed = now - resourceView.start;
  float mix = resourceView.moving && !resourceView.locked ? anim_clamp(elapsed / 120.f, 0, 1) : 1;
  if (mix < 1) {
    char old[128];
    int before = resourceNames(resourceView.oldMask, old, sizeof old);
    snprintf(buf, sizeof buf, i18n("%d de %d ligados"), before, total);
    hubTxtBruta(presetCaption(), buf, 900, 329, 260, NV_C_GLASS_MUT, 1 - mix, 1);
  }
  snprintf(buf, sizeof buf, i18n("%d de %d ligados"), count, total);
  hubTxtBruta(presetCaption(), buf, 900, 329, 260, NV_C_GLASS_MUT, mix, 1);
  for (int i = 0; i < MEDIA_FIRST + MEDIA_COUNT; i++) {
    int media = i >= MEDIA_FIRST;
    int bit = i && !media ? 1 << (i - 1) : 0;
    int dim = bit && !(supported & bit);
    int on = media ? resourceView.media & (1 << (i - MEDIA_FIRST)) : bit ? mask & bit : pr->enabled;
    float y = media ? 821 + 66 * (i - MEDIA_FIRST) : i ? 394 + 78 * (i - 1) : 277;
    float h = media ? 64 : 76;
    const char *name = media ? i18n(mediaNames[i - MEDIA_FIRST]) : i ? names[i - 1] : i18n("Ativado");
    const char *sub = i && !media ? i18n(hints[i - 1]) : i18n("Usado nas buscas desta configuração");
    if (dim) { snprintf(buf, sizeof buf, i18n("O %s não declara este recurso"), pr->name); sub = buf; }
    else if (bit && !resourceView.declared) { snprintf(buf, sizeof buf, i18n("%s · suporte não confirmado"), sub); sub = buf; }
    GfxRect row = {192, y - h / 2, 728, h};
    if (i == foco && !lateral) hubFocusSurface(row, 16, 1, 1, 1);
    ponteiro_alvo(row.x, row.y, row.w, row.h, pointer, click, i, 0);
    float saved = gfx_opacidade_grupo;
    if (dim) gfx_opacidade_grupo *= .45f;
    disco(iconsRow[i], 212, y - 24, 48);
    hubTxtBruta(presetBody(foco == i), name, 276, y - (media ? 14 : 26), 480, NV_C_GLASS_FG, 1, 0);
    if (!media) hubTxtBruta(presetCaption(), sub, 276, y + 3, dim ? 460 : 550, NV_C_GLASS_FG_3, 1, 0);
    if (dim) hubTxt(presetCaption(), i18n("Não suportado"), 900, y - 10, 158, NV_C_GLASS_FG, 1, 1);
    else presetSwitch(y, on, bit && mask == bit, bit && bit == resourceView.moving, elapsed);
    gfx_opacidade_grupo = saved;
  }
  int bit = foco >= RESOURCE_FIRST && foco < MEDIA_FIRST ? 1 << (foco - 1) : 0;
  int dim = bit && !(supported & bit), last = bit && mask == bit;
  const char *title = i18n("Recursos");
  if (last || dim) title = names[foco - 1];
  if (last) snprintf(buf, sizeof buf, "%s", i18n("É o único recurso ligado. Ligue outro antes de desligar este; um add-on sem recursos não faz nada."));
  else if (dim) snprintf(buf, sizeof buf, i18n("O %s não declara este recurso no manifesto. Ele aparece para você saber que existe, mas não pode ser ligado aqui."), pr->name);
  else if (!resourceView.known) snprintf(buf, sizeof buf, i18n("A instância não respondeu /api/v1/status, então os cinco recursos aparecem. Ligar um que o %s não entrega não quebra nada: ele só fica sem resposta."), pr->name);
  else snprintf(buf, sizeof buf, i18n("Escolha o que o %s entrega ao Nuvio. A lista mostra só o que ele declara; o que não declara fica apagado."), pr->name);
  secTopo(title, NULL, NULL, 0, buf);
  secFY = fmaxf(278, secFY - 8);
  if (last) {
    hubCor((GfxRect){996, secFY, 840, 60}, 16, hubChipTok(), 1);
    gfx_icone((GfxRect){1014, secFY + 18, 24, 24}, "aj_triangle-alert", GFX_TOK_RGB(NV_C_STATUS_YELLOW), 1);
    hubTxt(presetBody(0), i18n("Pelo menos um recurso fica ligado."), 1050, secFY + 16, 770, NV_C_GLASS_FG, 1, 0);
    secFY += 84;
  }
  if (resourceView.declared) presetFact(i18n("Declara"), declared);
  else if (resourceView.known) presetFact(i18n("Declara"), i18n("Não informado"));
  else {
    hubSelo(996, secFY + 12, i18n("Suporte aos recursos não confirmado."), NV_C_STATUS_RED, 1, NV_C_GLASS_FG, hubKeyTok(), 1, 0, 0);
    float width = hubPillButton(-1, i18n("Tentar novamente"), "aj_rotate-cw", 1380, secFY, 56, 0, 0, 1, 0);
    ponteiro_alvo(1380, secFY, width, 56, NULL, presetRetry, 0, 0);
    secFY += 84;
    snprintf(buf, sizeof buf, "HTTP %d", snap.http[1]);
    presetFact(i18n("Último status"), snap.http[1] ? buf : i18n("Não informado"));
  }
  if (dim) presetFact(i18n("Manifesto"), hubCatalog()->version);
  else presetFact(i18n("Ligados"), active[0] ? active : i18n("Nenhum"));
  int pending = editPendingCount();
  if (!last && !dim && resourceView.known) {
    snprintf(buf, sizeof buf, pending == 1 ? i18n("%d alteração não aplicada") : i18n("%d alterações não aplicadas"), pending);
    presetFact(i18n("Rascunho"), buf);
    if (pending) {
      snprintf(buf, sizeof buf, "%s  %d", i18n("Revisar e aplicar"), pending);
      float w = hubGhostButton(-1, buf, "aj_list", 996, secFY + 14, 56, 0, 1, 0);
      ponteiro_alvo(996, secFY + 14, w, 56, NULL, resourceReview, 0, 0);
    }
  }
  const char *keys[] = {"OK", resourceView.known ? "▲ ▼" : "▶", "Voltar"};
  const char *labels[] = {"Ligar ou desligar", resourceView.known ? "Recursos" : "Tentar novamente", "Configurar add-ons"};
  if (last || dim) {
    keys[1] = foco == RESOURCE_COUNT ? "▲" : "▼";
    labels[1] = names[foco == RESOURCE_COUNT ? foco - 2 : foco];
  }
  int skip = last || dim;
  plrui_dicas(keys + skip, labels + skip, 3 - skip, 996, 959, 0, 1);
}
static const char *marketGroup(int group) {
  return group ? market.category[group] : i18n("Todos");
}
static void marketChipClick(int group, int b) {
  (void)b;
  if (group == MARKET_SEARCH) { foco = MARKET_SEARCH; marketAction(); return; }
  foco = MARKET_CHIPS;
  marketSelect(group, SDL_GetTicks());
}
static int marketChipFirst(void) {
  return foco != MARKET_SEARCH && market.selected >= 3 ? market.selected - 1 : -1;
}
// Pointer and touch have no D-pad: the overflow arrows pick the nearest hidden category.
static void marketChipPage(int direction, int b) {
  (void)b;
  int first = marketChipFirst();
  foco = MARKET_CHIPS;
  marketSelect(direction > 0 ? first + (first < 0 ? 4 : 3) : first - 1, SDL_GetTicks());
}
static void marketChips(Uint32 elapsed) {
  int first = marketChipFirst();
  int old = market.oldSelected >= 3 ? market.oldSelected - 1 : -1;
  float shift = hubReduzido() ? 1 : hubExpoOut(elapsed / 240.f);
  float x = first < 0 ? 212 : 245;
  if (first >= 0) {
    gfx_icone((GfxRect){212, 287, 22, 22}, "pl_chevron-left", GFX_TOK_RGB(NV_C_GLASS_FG), .6f);
    ponteiro_alvo(206, 270, 36, 56, NULL, marketChipPage, -1, 0);
  }
  // Keep the selected chip in the viewport even when several categories were skipped.
  if (first != old) x += (first > old ? 162 : -162) * (1 - shift);
  GfxRecorteAnt clip = gfx_recorte_dentro(210, 265, 690, 68);
  int i;
  for (i = first; i <= market.groups && i < first + (first < 0 ? 4 : 3); i++) {
    char buf[128];
    if (i < 0) snprintf(buf, sizeof buf, "%s", i18n("Buscar"));
    else snprintf(buf, sizeof buf, "%s · %d", marketGroup(i), market.counts[i]);
    const char *icon = i < 0 ? "aj_search" : i == 0 ? "aj_layers" : "aj_package";
    if (i > 0) {
      if (!strcasecmp(marketGroup(i), "Fontes")) icon = "aj_play";
      if (!strcasecmp(marketGroup(i), "Debrid")) icon = "aj_zap";
      if (!strcasecmp(marketGroup(i), "Usenet")) icon = "aj_newspaper";
      if (!strcasecmp(marketGroup(i), "Legendas")) icon = "aj_captions";
    }
    int selected = i == market.selected;
    int focused = i < 0 ? foco == MARKET_SEARCH : selected && foco == MARKET_CHIPS;
    TxtEstilo style = presetBody(focused);
    float maxW = first < 0 ? (i < 0 ? 134 : 172) : 205;
    float w = fminf(maxW, largura(style, buf) + 60);
    GfxRect chip = {x, 270, w, 56};
    if (focused) {
      float r, g, b;
      ajustes_acento(&r, &g, &b);
      gfx_cor(chip, .5f, r, g, b, 1);
    } else hubCor(chip, NV_R_PILL, selected ? hubSegOnTok() : hubChipTok(), 1);
    gfx_icone((GfxRect){x + 15, 287, 22, 22}, icon, GFX_TOK_RGB(NV_C_GLASS_FG), 1);
    hubTxtBruta(style, buf, x + 43, 284, w - 49, NV_C_GLASS_FG, 1, 0);
    if (x >= 210 && x + w <= 900) ponteiro_alvo(x, 270, w, 56, NULL, marketChipClick, i < 0 ? MARKET_SEARCH : i, 0);
    x += w + 12;
  }
  gfx_recorte_voltar(clip);
  if (i <= market.groups) {
    gfx_icone((GfxRect){902, 287, 22, 22}, "aj_chevron-right", GFX_TOK_RGB(NV_C_GLASS_FG), .6f);
    ponteiro_alvo(898, 270, 38, 56, NULL, marketChipPage, 1, 0);
  }
}

static float marketCustomButton(float x, float y) {
  return hubGhostButton(MARKET_CUSTOM, i18n("Add-on personalizado (URL)"), "aj_link", x, y, 56, foco == MARKET_CUSTOM, 1, 1);
}

static void marketNames(const AioMarketplacePreset *mp, char *dst, size_t cap) {
  dst[0] = 0;
  for (int j = 0; j < mp->nResources; j++) appendPresetValue(dst, cap, mp->supportedResources[j]);
}
static void marketRows(const MarketResults *results, int first, float alpha, int current) {
  if (alpha <= 0 || !results->count) return;
  float saved = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= alpha;
  float y = market.input[0] ? 354 : 378;
  int previous = -1, j;
  for (j = first; j < results->count && j < first + 6; j++) {
    int idx = results->rows[j];
    const AioMarketplacePreset *mp = &market.catalog->presets[idx];
    int group = market.input[0] ? 0 : market.group[idx];
    if (previous != group) {
      if (previous >= 0) y += 44;
      if (y > 908) break;
      const char *label = market.input[0] ? i18n("RESULTADOS") : group ? marketGroup(group) : i18n("Marketplace");
      presetKicker(label, 212, y - 24);
      previous = group;
    }
    if (y > 908) break;
    int focus = current && j == foco && !lateral;
    if (focus) hubFocusSurface((GfxRect){192, y, 728, 76}, 16, 1, 1, 1);
    if (current) ponteiro_alvo(192, y, 728, 76, pointer, click, j, 0);
    float end = 862;
    if (mp->disabled || mp->builtin) {
      const char *badge = mp->disabled ? i18n("Desativado pela instância") : i18n("Nativo");
      end -= hubSelo(end, y + 23, badge, 0, 0, NV_C_GLASS_FG, hubChipTok(), 1, 1, 0) + 12;
    }
    if (market.draft[idx] && !mp->disabled) {
      end -= hubTxt(presetCaption(), i18n("No rascunho"), end, y + 27, 150, NV_C_GLASS_FG_3, 1, 1) + 28;
      gfx_icone((GfxRect){end, y + 27, 20, 20}, "aj_check", GFX_TOK_RGB(NV_C_STATUS_GREEN), 1);
      end -= 10;
    }
    if (mp->disabled) gfx_opacidade_grupo *= .45f;
    const char *name = mp->name[0] ? mp->name : mp->type;
    monograma(name, 212, y + 14, 48);
    hubTxtBruta(presetBody(focus), name, 276, y + 10, end - 276, NV_C_GLASS_FG, 1, 0);
    char info[480] = "";
    if (mp->category[0]) appendPresetValue(info, sizeof info, mp->category);
    for (int k = 0; k < mp->nResources; k++) appendPresetValue(info, sizeof info, mp->supportedResources[k]);
    if (mp->description[0] && strlen(mp->description) < 48) appendPresetValue(info, sizeof info, mp->description);
    else if (editContainsNoCase(mp->description, "torrent"))
      appendPresetValue(info, sizeof info, editContainsNoCase(mp->description, "serviços debrid") ? i18n("debrid e torrent") : "torrent");
    hubTxtBruta(presetCaption(), mp->disabled ? i18n("Indisponível nesta instância") : info, 276, y + 41, end - 276, NV_C_GLASS_FG_3, 1, 0);
    gfx_icone((GfxRect){878, y + 27, 22, 22}, "aj_chevron-right", GFX_TOK_RGB(NV_C_GLASS_FG), .7f);
    gfx_opacidade_grupo = saved * alpha;
    y += 78;
  }
  if (current && j == results->count && j < first + 6 && y <= 908 && marketCustomShown())
    marketCustomButton(212, y + 10);
  gfx_opacidade_grupo = saved;
}

static void marketInspector(const AioMarketplacePreset *mp) {
  char buf[512];
  secTopo(mp->name[0] ? mp->name : mp->type, NULL, NULL, 0, mp->disabled ?
          i18n("O dono desta instância desligou este add-on. Ele aparece aqui, mas não pode entrar no rascunho.") : mp->description);
  secFY = fmaxf(278, secFY - 8);
  if (mp->disabled) presetFact(i18n("Estado"), i18n("Desativado pela instância"));
  marketNames(mp, buf, sizeof buf);
  presetFact(i18n("Recursos"), buf[0] ? buf : i18n("Não informado"));
  buf[0] = 0;
  for (int i = 0; i < mp->nOptions; i++) {
    const AioPresetOption *op = &mp->options[i];
    if (strcmp(op->id, "mediaTypes")) continue;
    for (int j = 0; j < op->nChoices; j++) {
      const char *value = op->choices[j];
      for (int k = 0; k < MEDIA_COUNT; k++) if (!strcmp(value, mediaIds[k])) value = i18n(mediaNames[k]);
      appendPresetValue(buf, sizeof buf, value);
    }
  }
  presetFact(i18n("Tipos"), buf[0] ? buf : i18n("Não informado"));
  if (!mp->disabled) {
    const char *version = market.catalog->version;
    snprintf(buf, sizeof buf, "%s%s%s", i18n("Marketplace da instância"), *version ? " · " : "", version);
    presetFact(i18n("Origem"), mp->builtin ? i18n("Nativo da instância") : buf);
  }
  if (mp->nServices) {
    presetKicker(i18n("SERVIÇOS COMPATÍVEIS"), 996, secFY + 13);
    float x = 996;
    int j = 0;
    for (; j < mp->nServices && j < 4; j++) {
      const char *name = mp->supportedServices[j];
      if (x + largura(presetCaption(), name) + 100 > 1836) break;
      x += hubSelo(x, secFY + 45, name, 0, 0, NV_C_GLASS_FG, hubChipTok(), 1, 0, 1) + 8;
    }
    if (j < mp->nServices) {
      snprintf(buf, sizeof buf, "+%d", mp->nServices - j);
      hubSelo(x, secFY + 45, buf, 0, 0, NV_C_GLASS_FG, hubChipTok(), 1, 0, 1);
    }
    secFY += 105;
  }
  hubGhostButton(foco, i18n("Adicionar ao rascunho"), "aj_plus", 996, secFY, 56, 0, mp->disabled ? .35f : 1, !mp->disabled);
  if (market.input[0]) {
    float w = hubGhostButton(-1, i18n("Editar busca"), "aj_search", 996, secFY + 64, 56, 0, 1, 0);
    ponteiro_alvo(996, secFY + 64, w, 56, NULL, marketChipClick, MARKET_SEARCH, 0);
  } else {
    float w = hubGhostButton(-1, i18n("Abrir no celular"), "aj_smartphone", 996, secFY + 64, 56, 0, 1, 0);
    hubSelo(996 + w, secFY + 77, "CH−", 0, 0, NV_C_GLASS_FG_3, hubKeyTok(), 1, 0, 1);
    ponteiro_alvo(996, secFY + 64, w, 56, NULL, marketPhone, 0, 0);
    if (market.phone) hubQrCard(configure, 1010, fminf(738, secFY + 130), 198);
  }
}

static void marketDraw(Uint32 now) {
  marketUpdate(now);
  char buf[256];
  int n = market.visible.count;
  const char *keys[] = {"OK", "◀ ▶", "Voltar"}, *labels[] = {"Adicionar", "Categorias", "Add-ons e serviços"};
  if (!market.catalog && !marketLoading()) {
    presetHeading(i18n("Marketplace"), "");
    gfx_icone((GfxRect){536, 334, 40, 40}, "aj_wifi-off", GFX_TOK_RGB(NV_C_STATUS_RED), 1);
    hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), i18n("Marketplace indisponível"), 556, 390, 680, NV_C_GLASS_FG, 1);
    snprintf(buf, sizeof buf, i18n("A instância devolveu HTTP %d em /api/v1/status."), snap.http[1]);
    hubTxtCenter(presetBody(0), snap.http[1] ? buf : i18n("A instância não respondeu."), 556, 435, 686, NV_C_GLASS_FG_3, 1);
    hubPillButton(0, i18n("Atualizar"), "aj_rotate-cw", 478, 487, 56, foco == 0, 0, 1, 1);
    secTopo(i18n("Marketplace"), NULL, NULL, 0, i18n("Sem a lista da instância, só dá para adicionar um add-on pelo link do manifesto."));
    snprintf(buf, sizeof buf, "HTTP %d", snap.http[1]);
    presetFact(i18n("Último erro"), snap.http[1] ? buf : i18n("Não informado"));
    snprintf(buf, sizeof buf, "%d", market.attempts + 1);
    presetFact(i18n("Tentativas"), buf);
    hubGhostButton(1, i18n("Add-on personalizado (URL)"), "aj_link", 996, secFY + 16, 56, foco == 1, 1, 1);
    labels[0] = foco ? "Add-on personalizado (URL)" : "Atualizar";
    keys[1] = "Voltar"; labels[1] = labels[2];
    plrui_dicas(keys, labels, 2, 996, 959, 0, 1);
    return;
  }
  Uint32 elapsed = market.transition ? now - market.start : 1000;
  if (!market.catalog) snprintf(buf, sizeof buf, "%s", i18n("Carregando a lista da sua instância…"));
  else if (market.input[0]) snprintf(buf, sizeof buf, i18n("Buscando em %d add-ons."), market.counts[market.selected]);
  else if (market.selected) snprintf(buf, sizeof buf, i18n("%d add-ons em %s."), n, marketGroup(market.selected));
  else snprintf(buf, sizeof buf, i18n("%d add-ons da sua instância. O que você adicionar entra no rascunho."), n);
  presetHeading(i18n("Marketplace"), buf);
  if (!market.catalog) {
    // The server has not returned counts yet.
    for (int i = 0; i < 4; i++) hubCor((GfxRect){212 + 174 * i, 248, 160, 56}, NV_R_PILL, hubChipTok(), .65f);
    presetKicker(i18n("CARREGANDO"), 212, 330);
    for (int i = 0; i < 6; i++) {
      float y = 365 + i * 78;
      hubCor((GfxRect){212,y,48,48}, 12, hubChipTok(), 1);
      hubCor((GfxRect){276,y,220,20}, 6, hubChipTok(), 1);
      hubCor((GfxRect){276,y + 30,340,14}, 6, hubChipTok(), 1);
    }
    secTopo(i18n("Marketplace"), NULL, NULL, 0, NULL);
    char shortHost[64];
    hubHostCurto(host, shortHost, sizeof shortHost);
    snprintf(buf, sizeof buf, "%s · %s", shortHost, i18n("Lendo /api/v1/status…"));
    hubSelo(996, 210, buf, NV_C_TEXT_MUTED, 1, NV_C_GLASS_FG, hubKeyTok(), 1, 0, 1);
    plrui_dicas(keys + 2, labels + 2, 1, 996, 959, 0, 1);
    return;
  }
  if (market.input[0]) {
    GfxRect field = {212, 244, 688, 64};
    hubCor(field, NV_R_PILL, hubChipTok(), 1);
    if (foco == MARKET_SEARCH) {
      hubFocusSurface(field, NV_R_PILL, 1, 1, 1);
      float caret = 278 + fminf(370, largura(presetBody(0), market.input));
      float r, g, b;
      ajustes_acento(&r, &g, &b);
      gfx_cor((GfxRect){caret, 260, 2, 32}, 0, r, g, b, 1);
    }
    gfx_icone((GfxRect){234, 264, 24, 24}, "aj_search", GFX_TOK_RGB(NV_C_GLASS_FG), 1);
    hubTxtBruta(presetBody(0), market.input, 272, 262, 370, NV_C_GLASS_FG, 1, 0);
    snprintf(buf, sizeof buf, n == 1 ? i18n("%d resultado") : i18n("%d resultados"), n);
    hubTxtBruta(presetCaption(), buf, 836, 265, 180, NV_C_GLASS_FG_3, 1, 1);
    gfx_icone((GfxRect){856, 264, 24, 24}, "aj_x", GFX_TOK_RGB(NV_C_GLASS_FG), .7f);
    ponteiro_alvo(212, 244, 630, 64, NULL, marketChipClick, MARKET_SEARCH, 0);
    ponteiro_alvo(844, 244, 56, 64, NULL, marketClearClick, 0, 0);
    labels[2] = "Limpar busca"; keys[1] = "▲"; labels[1] = "Campo de busca";
  } else marketChips(elapsed);
  if (!n) {
    gfx_icone((GfxRect){536, 398, 40, 40}, "aj_search", GFX_TOK_RGB(NV_C_GLASS_FG), .7f);
    snprintf(buf, sizeof buf, i18n("Nada com «%s»"), market.input);
    hubTxtCenter(hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), market.input[0] ? buf : i18n("Nenhum resultado"), 556, 450, 678, NV_C_GLASS_FG, 1);
    hubTxtCenter(presetBody(0), i18n("Confira a grafia ou procure por categoria."), 556, 493, 680, NV_C_GLASS_FG_3, 1);
    if (market.input[0]) hubPillButton(0, i18n("Limpar busca"), "aj_x", 458, 542, 56, foco == 0, 0, 1, 1);
    if (marketCustomShown()) {
      float width = largura(hubPapel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), i18n("Add-on personalizado (URL)")) + 72;
      marketCustomButton(556 - width / 2, market.input[0] ? 622 : 542);
    }
  } else {
    ponteiro_rolagem(marketWheel);
    int row = foco == MARKET_CUSTOM ? n : foco;
    if (row < market.first) market.first = row < 0 ? 0 : row;
    if (row >= market.first + 6) market.first = row - 5;
    int height = 0;
    for (int j = market.first; j <= row && j <= n; j++) {
      height += 78;
      if (j > market.first && j < n && !market.input[0] &&
          market.group[market.visible.rows[j]] != market.group[market.visible.rows[j - 1]]) height += 44;
    }
    if (height > 606) market.first = row - 4;
    if (market.selected && !market.input[0] && n > 6) {
      int last = market.first + 6 < n ? market.first + 6 : n;
      snprintf(buf, sizeof buf, i18n("%d de %d"), last, n);
      hubTxtBruta(presetCaption(), buf, 900, 350, 210, NV_C_GLASS_MUT, 1, 1);
    }
    if (elapsed < 310) {
      int red = hubReduzido();
      float out = anim_clamp(elapsed / (red ? 120.f : 90.f), 0, 1);
      float in = red ? out : hubExpoOut(((float)elapsed - 90) / 220);
      marketRows(&market.previous, 0, 1 - out, 0);
      marketRows(&market.visible, market.first, in, 1);
    } else marketRows(&market.visible, market.first, 1, 1);
  }
  if (foco == MARKET_CUSTOM) {
    secTopo(i18n("Add-on personalizado (URL)"), NULL, NULL, 0, i18n("Cole pelo celular. O link pessoal permanece oculto."));
    labels[0] = "Add-on personalizado (URL)"; keys[1] = "▲"; labels[1] = n ? "Lista" : market.input[0] ? "Limpar busca" : "Campo de busca";
  } else if (foco == MARKET_CHIPS && n) {
    int drafts = 0;
    for (int j = 0; j < n; j++) drafts += market.draft[market.visible.rows[j]];
    const char *category = marketGroup(market.selected);
    const char *help = !strcasecmp(category, "Usenet") ? i18n("Add-ons que buscam em indexadores Usenet. Pedem servidor NNTP ou conta de provedor.") : i18n("Adiciona ao rascunho.");
    secTopo(category, NULL, NULL, 0, help);
    snprintf(buf, sizeof buf, i18n("%s · %d de %d"), category, n, market.counts[0]);
    presetFact(i18n("Filtro"), buf);
    snprintf(buf, sizeof buf, "%d", drafts);
    presetFact(i18n("No rascunho"), buf);
    keys[0] = "◀ ▶"; labels[0] = "Categorias"; keys[1] = "▼"; labels[1] = "Lista";
  } else if (foco == MARKET_SEARCH || !n) {
    secTopo(i18n("Busca no Marketplace"), NULL, NULL, 0, i18n("A busca olha nome, descrição e categoria. Os filtros continuam valendo."));
    presetFact(i18n("Categoria"), marketGroup(market.selected));
    snprintf(buf, sizeof buf, "%d", market.counts[0]);
    presetFact(i18n("Disponíveis"), buf);
    labels[0] = foco == 0 ? "Limpar busca" : "Digitar"; keys[1] = "▼"; labels[1] = n ? "Lista" : "Limpar busca";
    labels[2] = market.input[0] ? "Sair da busca" : "Add-ons e serviços";
  } else if (foco >= 0 && foco < n) {
    const AioMarketplacePreset *mp = &market.catalog->presets[market.visible.rows[foco]];
    marketInspector(mp);
    if (mp->disabled) {
      keys[1] = "▼"; labels[1] = "Próximo add-on";
      plrui_dicas(keys + 1, labels + 1, 2, 996, 959, 0, 1);
      return;
    }
  }
  plrui_dicas(keys, labels, 3, 996, 959, 0, 1);
}

static void subSecoesFontes(void) {
  char tmp[224];
  if (subModo == SUB_FONTES_SERVICOS) {
    EditServiceInfo svcs[AIO_STATUS_SERVICES_MAX]; int sn = readServiceList(svcs, AIO_STATUS_SERVICES_MAX);
    for (int i = 0; i < sn; i++) {
      int hasCred = 0; for (int k = 0; k < svcs[i].credCount; k++) hasCred += svcs[i].credHasVal[k];
      snprintf(tmp, sizeof tmp, "%s · %d/%d %s", i18n(svcs[i].enabled ? "Ativado" : "Desligado"), hasCred, svcs[i].credCount, i18n("Credenciais ocultas"));
      SecLinha *e = secAdd(i, i18n("Serviços"), "aj_database", NULL, svcs[i].id, tmp);
      e->tipo = SV_SELO; e->on = svcs[i].enabled; snprintf(e->val, sizeof e->val, "%s", i18n(svcs[i].enabled ? "Ativado" : "Desligado"));
    }
    int ids[] = {sn, sn + 1}; const char *nomes[] = {i18n("Adicionar serviço"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Serviços e credenciais"), NULL, NULL, 0, i18n("PageUp/PageDown reordena. Segredos nunca são exibidos."));
  } else if (subModo == SUB_FONTES_SERVICO_ADD) {
    int n = serviceAddCount();
    for (int i = 0; i < n; i++) {
      SecLinha *e = secAdd(i, i18n("Adicionar serviço"), "aj_plus", NULL, serviceAddName(i), serviceAddId(i)); e->tipo = SV_SETA;
    }
    int ids[] = {n}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Adicionar serviço"), NULL, NULL, 0, i18n("Adiciona ao rascunho."));
  } else if (subModo == SUB_FONTES_SERVICO_DET) {
    EditServiceInfo svcs[AIO_STATUS_SERVICES_MAX]; int sn = readServiceList(svcs, AIO_STATUS_SERVICES_MAX);
    const EditServiceInfo *s = (subIdx >= 0 && subIdx < sn) ? &svcs[subIdx] : NULL;
    if (s) {
      SecLinha *e0 = secAdd(0, s->id, "aj_power", NULL, i18n("Ativado"), i18n(s->enabled ? "Ativado" : "Desligado"));
      e0->tipo = SV_SELO; e0->on = s->enabled; snprintf(e0->val, sizeof e0->val, "%s", i18n(s->enabled ? "Ativado" : "Desligado"));
      secAdd(1, s->id, "aj_chevron-up", NULL, i18n("Mover para cima"), NULL)->tipo = SV_SETA;
      secAdd(2, s->id, "aj_chevron-down", NULL, i18n("Mover para baixo"), NULL)->tipo = SV_SETA;
      secAdd(3, s->id, "aj_trash-2", NULL, i18n("Remover serviço"), subConfirmDel ? i18n("Toque novamente para confirmar remoção") : NULL)->tipo = SV_SETA;
      for (int k = 0; k < s->credCount; k++) {
        const char *hint = isNntpServersCredential(s, s->credKeys[k]) ?
          i18n("Configure servidores NNTP no editor web do AIOStreams.") :
          s->credHasVal[k] ? "***" : i18n("Não informado");
        secAdd(4 + k, i18n("Credenciais ocultas"), "aj_lock", NULL, s->credKeys[k], hint)->tipo = SV_SETA;
      }
      int ids[] = {4 + s->credCount}; const char *nomes[] = {i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 1));
      secTopo(s->id, i18n(s->enabled ? "Ativado" : "Desligado"), s->enabled ? aioOk : NULL, 0, i18n("Credenciais ocultas"));
    } else secLista(1008);
  } else if (subModo == SUB_FONTES_POSTERS) {
    char pSvc[48]; editReadStr("posterService", pSvc, sizeof pSvc, "none");
    int hasRpdb = editHasNonEmptyPath("rpdbApiKey"), hasTop = editHasNonEmptyPath("topPosterApiKey");
    int redir = editReadBool("usePosterRedirectApi", 0), meta = editReadBool("usePosterServiceForMeta", 0);
    secAdd(0, i18n("Pôsteres"), "aj_film", NULL, i18n("Provedor"), pSvc)->tipo = SV_SETA;
    secAdd(1, i18n("Pôsteres"), "aj_lock", NULL, "rpdbApiKey", hasRpdb ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(2, i18n("Pôsteres"), "aj_lock", NULL, "topPosterApiKey", hasTop ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    SecLinha *p3 = secAdd(3, i18n("Pôsteres"), "aj_link", NULL, "usePosterRedirectApi", i18n("Rascunho"));
    p3->tipo = SV_SELO; p3->on = redir; snprintf(p3->val, sizeof p3->val, "%s", i18n(redir ? "Ativado" : "Desligado"));
    SecLinha *p4 = secAdd(4, i18n("Pôsteres"), "aj_layers", NULL, "usePosterServiceForMeta", i18n("Rascunho"));
    p4->tipo = SV_SELO; p4->on = meta; snprintf(p4->val, sizeof p4->val, "%s", i18n(meta ? "Ativado" : "Desligado"));
    int ids[] = {5}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Pôsteres"), pSvc, NULL, 0, i18n("Chaves ficam mascaradas."));
  } else if (subModo == SUB_FONTES_PRESETS) {
    EditPresetInfo prs[AIO_MARKETPLACE_MAX]; int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
    for (int i = 0; i < pn; i++) {
      snprintf(tmp, sizeof tmp, "%.48s · %lld ms · %.96s", prs[i].type, (long long)prs[i].timeout,
               prs[i].resources[0] ? prs[i].resources : (!strcasecmp(prs[i].type, "custom") ? i18n("Todos") : "stream"));
      SecLinha *e = secAdd(i, i18n("Add-ons"), "aj_puzzle", NULL, prs[i].name, tmp);
      e->tipo = SV_SELO; e->on = prs[i].enabled; snprintf(e->val, sizeof e->val, "%s", i18n(prs[i].enabled ? "Ativado" : "Desligado"));
    }
    int ids[] = {pn, pn + 1}; const char *nomes[] = {i18n("Adicionar do Marketplace"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Add-ons"), NULL, NULL, 0, i18n("PageUp/PageDown reordena."));
  } else if (subModo == SUB_FONTES_PRESET_DET) {
    EditPresetInfo prs[AIO_MARKETPLACE_MAX]; int pn = readPresetList(prs, AIO_MARKETPLACE_MAX);
    if (subIdx >= 0 && subIdx < pn) {
      EditPresetInfo *pr = &prs[subIdx];
      SecLinha *e0 = secAdd(0, pr->name, "aj_power", NULL, i18n("Ativado"), i18n(pr->enabled ? "Ativado" : "Desligado"));
      e0->tipo = SV_SELO; e0->on = pr->enabled; snprintf(e0->val, sizeof e0->val, "%s", i18n(pr->enabled ? "Ativado" : "Desligado"));
      secAdd(1, pr->name, "aj_chevron-up", NULL, i18n("Mover para cima"), NULL)->tipo = SV_SETA;
      secAdd(2, pr->name, "aj_chevron-down", NULL, i18n("Mover para baixo"), NULL)->tipo = SV_SETA;
      secAdd(3, pr->name, "aj_trash-2", NULL, i18n("Remover add-on"), subConfirmDel ? i18n("Toque novamente para confirmar remoção") : NULL)->tipo = SV_SETA;
      secAdd(4, i18n("Opções"), "aj_type", NULL, i18n("Nome"), pr->name)->tipo = SV_SETA;
      snprintf(tmp, sizeof tmp, "%lld ms", (long long)pr->timeout);
      secAdd(5, i18n("Opções"), "aj_clock", NULL, "Timeout (ms)", tmp)->tipo = SV_SETA;
      secAdd(6, i18n("Opções"), "aj_layers", NULL, i18n("Recursos"),
             pr->resources[0] ? pr->resources : (!strcasecmp(pr->type, "custom") ? i18n("Todos") : "stream"))->tipo = SV_SETA;
      secAdd(7, i18n("Opções"), "aj_film", NULL, i18n("Tipos de mídia"), pr->mediaTypes[0] ? pr->mediaTypes : i18n("Todos"))->tipo = SV_SETA;
      int mpi = findStatusPreset(pr->type);
      const AioMarketplacePreset *mp = mpi >= 0 ? &editState.statusCat->presets[mpi] : NULL;
      int opts = mp ? mp->nOptions : 0;
      for (int o = 0; o < opts; o++) {
        const AioPresetOption *op = &mp->options[o];
        char pPath[160], valStr[96]; snprintf(pPath, sizeof pPath, "presets.%d.options.%s", subIdx, op->id);
        int isSec = op->secret || aiojson_path_is_secret(pPath);
        if (!strcmp(op->type, "boolean")) {
          int b = editReadBool(pPath, !strcmp(op->defaultVal, "true"));
          SecLinha *eo = secAdd(8 + o, i18n("Marketplace"), "aj_sliders-horizontal", NULL, op->name[0] ? op->name : op->id, op->description);
          eo->tipo = SV_SELO; eo->on = b; snprintf(eo->val, sizeof eo->val, "%s", i18n(b ? "Ativado" : "Desligado"));
        } else if (isSec) {
          secAdd(8 + o, i18n("Marketplace"), "aj_lock", NULL, op->name[0] ? op->name : op->id, editHasNonEmptyPath(pPath) ? "***" : i18n("Não informado"))->tipo = SV_SETA;
        } else {
          if (!strcmp(op->type, "number")) {
            int64_t iv = 0; editReadInt64(pPath, &iv, op->defaultVal[0] ? strtoll(op->defaultVal, NULL, 10) : 0);
            snprintf(valStr, sizeof valStr, "%lld", (long long)iv);
          } else if (!strcasecmp(op->type, "multi-select") || !strcasecmp(op->type, "multiselect")) {
            editReadArrJoin(pPath, valStr, sizeof valStr);
          } else editReadStr(pPath, valStr, sizeof valStr, op->defaultVal);
          secAdd(8 + o, i18n("Marketplace"), "aj_settings-2", NULL, op->name[0] ? op->name : op->id, valStr[0] ? valStr : op->description)->tipo = SV_SETA;
        }
      }
      int ids[] = {8 + opts}; const char *nomes[] = {i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 1));
      secTopo(pr->name, pr->type, pr->enabled ? aioOk : NULL, 0, i18n("Rascunho"));
    } else secLista(1008);
  } else if (subModo == SUB_FONTES_MARKETPLACE) marketDraw(SDL_GetTicks());
}

static void readFilterCounts(int counts[NUM_FILTER_CATS][4]) {
  size_t len = 0;
  const char *src = editViewSrc(&len);
  memset(counts, 0, sizeof counts[0][0] * NUM_FILTER_CATS * 4);
  if (!src || !len) return;
  AioJsonArena a; AioJsonDoc d;
  if (!aiojson_arena_init(&a, 256 * 1024)) return;
  if (aiojson_parse(&a, src, len, &d) == AIOJSON_OK && d.root) {
    for (int i = 0; i < NUM_FILTER_CATS; i++) {
      for (int b = 0; b < 4; b++) {
        char path[96]; filterBucketPath(i, b, path, sizeof path);
        const AioJsonNode *node = aiojson_path(d.root, path);
        if (node && node->type == AIOJSON_ARRAY) counts[i][b] = (int)node->u.arr.count;
      }
    }
  }
  aiojson_arena_free(&a);
}

static void subSecoesFiltros(void) {
  char tmp[192], p[64];
  if (subModo == SUB_FILTROS_LISTAS) {
    int counts[NUM_FILTER_CATS][4];
    readFilterCounts(counts);
    for (int i = 0; i < NUM_FILTER_CATS; i++) {
      snprintf(tmp, sizeof tmp, i18n("Req %d · Inc %d · Exc %d · Pref %d"), counts[i][0], counts[i][1], counts[i][2], counts[i][3]);
      secAdd(i, i18n("Listas de filtro"), "aj_sliders-horizontal", NULL, i18n(kFilterCats[i].label), tmp)->tipo = SV_SETA;
    }
    int ids[] = {NUM_FILTER_CATS}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Filtros"), NULL, NULL, 0, i18n("required / included / excluded / preferred"));
  } else if (subModo == SUB_FILTROS_BUCKET) {
    filterBucketPath(subGrupo, subBucket, p, sizeof p);
    const FilterCatSpec *fc = &kFilterCats[subGrupo];
    secAdd(0, i18n(fc->label), "aj_funnel", NULL, i18n("Categoria / Modo"), i18n(kBucketNames[subBucket]))->tipo = SV_SETA;
    char items[64][96]; int nItems = readStrArrItems(p, items, 64);
    if (fc->nOpts > 0) {
      for (int k = 0; k < fc->nOpts; k++) {
        int active = 0; for (int i = 0; i < nItems; i++) if (!strcmp(items[i], fc->opts[k])) { active = 1; break; }
        SecLinha *e = secAdd(1 + k, i18n(kBucketNames[subBucket]), "aj_check", NULL, fc->opts[k], p);
        e->tipo = SV_SELO; e->on = active; snprintf(e->val, sizeof e->val, "%s", i18n(active ? "Ativado" : "Desligado"));
      }
      int ids[] = {1 + fc->nOpts, 2 + fc->nOpts}; const char *nomes[] = {i18n("Adicionar item"), i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 2));
    } else {
      for (int i = 0; i < nItems; i++) {
        secAdd(1 + i, i18n(kBucketNames[subBucket]), "aj_trash-2", NULL, items[i], i18n("Remover"))->tipo = SV_SETA;
      }
      int ids[] = {1 + nItems, 2 + nItems}; const char *nomes[] = {i18n("Adicionar item"), i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 2));
    }
    snprintf(tmp, sizeof tmp, "%d", nItems);
    secTopo(i18n(fc->label), tmp, NULL, 1, p);
  } else if (subModo == SUB_FILTROS_LIMITES) {
    char modeStr[48]; editReadStr("resultLimits.mode", modeStr, sizeof modeStr, "independent");
    secAdd(0, "resultLimits", "aj_sliders-horizontal", NULL, "resultLimits.mode", modeStr)->tipo = SV_SETA;
    int ym = editReadBool("yearMatching.enabled", 0);
    SecLinha *ey = secAdd(1, "yearMatching", "aj_sliders-horizontal", NULL, "yearMatching.enabled", i18n("Rascunho"));
    ey->tipo = SV_SELO; ey->on = ym; snprintf(ey->val, sizeof ey->val, "%s", i18n(ym ? "Ativado" : "Desligado"));
    for (int i = 0; i < NUM_LIMIT_SPECS; i++) {
      const LimitSpec *ls = &kLimitSpecs[i];
      int64_t val = ls->defVal; int has = 0;
      if (ls->pairPath) {
        char fp[160]; snprintf(fp, sizeof fp, "%s.%d", ls->pairPath, ls->elemIdx);
        has = editReadInt64(fp, &val, ls->defVal);
      } else has = editReadInt64(ls->path, &val, ls->defVal);
      if (has) snprintf(tmp, sizeof tmp, "%lld", (long long)val);
      else snprintf(tmp, sizeof tmp, "%s", i18n("Não informado"));
      secAdd(2 + i, i18n("Limites"), "aj_gauge", NULL, i18n(ls->label), tmp)->tipo = SV_SETA;
    }
    int ids[] = {2 + NUM_LIMIT_SPECS}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Limites"), NULL, NULL, 0, i18n("Tamanhos, bitrate, semeadores e cotas."));
  } else if (subModo == SUB_FILTROS_REGRAS_BOOL) {
    if (fontefalha_filtro_ativo())
      secAdd(-1, i18n("Aviso"), "aj_info", NULL, i18n("Filtro local do Nuvio ativo"), i18n("Regras locais de resolução/idioma sobrepõem resultados do AIOStreams."));
    int unc = editState.cachedExcludeUncached;
    SecLinha *eu = secAdd(0, "Cache", "aj_sliders-horizontal", NULL, i18n("Excluir resultados fora de cache"), "excludeUncached");
    eu->tipo = SV_SELO; eu->on = (unc == 1);
    snprintf(eu->val, sizeof eu->val, "%s", unc < 0 ? i18n("Não informado") : i18n(unc ? "Ativado" : "Desligado"));
    char um[32], dm[32]; editReadStr("excludeUncachedMode", um, sizeof um, "or"); editReadStr("deduplicator.multiGroupBehaviour", dm, sizeof dm, "preserve");
    secAdd(1, "Cache", "aj_sliders-horizontal", NULL, "excludeUncachedMode", um)->tipo = SV_SETA;
    secAdd(2, "Deduplicator", "aj_layers", NULL, "deduplicator.multiGroupBehaviour", dm)->tipo = SV_SETA;
    for (int i = 0; i < NUM_BOOL_RULES; i++) {
      int b = editReadBool(kBoolRuleSpecs[i].path, kBoolRuleSpecs[i].defVal);
      SecLinha *eb = secAdd(3 + i, i18n("Regras"), "aj_sliders-horizontal", NULL, i18n(kBoolRuleSpecs[i].label), kBoolRuleSpecs[i].path);
      eb->tipo = SV_SELO; eb->on = b; snprintf(eb->val, sizeof eb->val, "%s", i18n(b ? "Ativado" : "Desligado"));
    }
    int ids[] = {3 + NUM_BOOL_RULES}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Regras"), NULL, NULL, 0, i18n("Rascunho"));
  } else if (subModo == SUB_FILTROS_ORDEM) {
    char sPath[64]; snprintf(sPath, sizeof sPath, "sortCriteria.%s", kSortScopes[subScopeIdx]);
    int inherited = (subScopeIdx > 0 && !editPathExists(sPath));
    snprintf(tmp, sizeof tmp, inherited ? "%s (%s)" : "%s", kSortScopes[subScopeIdx], i18n("Herdado"));
    secAdd(0, i18n("Ordenação"), "aj_list-ordered", NULL, i18n("Escopo"), tmp)->tipo = SV_SETA;
    const char *mLbl = subBucket == 0 ? i18n("Inverter asc/desc") : subBucket == 1 ? i18n("Mover para cima") : i18n("Remover");
    secAdd(1, i18n("Ordenação"), "aj_sliders-horizontal", NULL, i18n("Ação ao clicar"), mLbl)->tipo = SV_SETA;
    EditSortItem items[32]; int n = readSortItems(sPath, items, 32);
    for (int i = 0; i < n; i++) {
      SecLinha *e = secAdd(2 + i, kSortScopes[subScopeIdx], "aj_list-ordered", NULL, items[i].key, sPath);
      e->tipo = SV_TEXTO; snprintf(e->val, sizeof e->val, "%s", items[i].dir);
    }
    int ids[] = {2 + n, 3 + n, 4 + n};
    const char *nomes[] = {i18n("Adicionar critério"), i18n("Herdar global"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 3));
    secTopo(i18n("Ordenação"), kSortScopes[subScopeIdx], NULL, 0, i18n("PageUp/PageDown reordena."));
  } else if (subModo == SUB_FILTROS_ORDEM_ADD) {
    for (int i = 0; i < NUM_SORT_KEYS; i++) secAdd(i, i18n("Critério"), "aj_plus", NULL, kSortKeys[i], kSortScopes[subScopeIdx])->tipo = SV_SETA;
    int ids[] = {NUM_SORT_KEYS}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Adicionar critério"), kSortScopes[subScopeIdx], NULL, 0, i18n("Rascunho"));
  } else if (subModo == SUB_FILTROS_PROXY) {
    int forced = isProxyFieldForced("proxy.enabled");
    int pEn = editReadBool("proxy.enabled", 0); char pId[48]; editReadStr("proxy.id", pId, sizeof pId, "mediaflow");
    SecLinha *e0 = secAdd(0, "Proxy", forced ? "aj_lock" : "aj_power", NULL, "proxy.enabled",
                          forced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("Rascunho"));
    e0->tipo = SV_SELO; e0->on = pEn; snprintf(e0->val, sizeof e0->val, "%s", i18n(pEn ? "Ativado" : "Desligado"));
    secAdd(1, "Proxy", isProxyFieldForced("proxy.id") ? "aj_lock" : "aj_network", NULL, "proxy.id", pId)->tipo = SV_SETA;
    secAdd(2, "Proxy", "aj_lock", NULL, "proxy.url",
           isProxyFieldForced("proxy.url") ? i18n("Bloqueado pela instância (proxy.forced)") :
           editHasNonEmptyPath("proxy.url") ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(3, "Proxy", "aj_lock", NULL, "proxy.credentials",
           isProxyFieldForced("proxy.credentials") ? i18n("Bloqueado pela instância (proxy.forced)") :
           editHasNonEmptyPath("proxy.credentials") ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    int ids[] = {4}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo("Proxy", forced ? i18n("Obrigatório") : pId, forced ? aioWarn : pEn ? aioOk : NULL, 0,
            forced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("Credenciais ocultas"));
  }
}

static void subSecoesCatalogosSaude(void) {
  char tmp[224];
  if (subModo == SUB_CATALOGOS_REMOTOS) {
    const AioRemoteCatalogList *rc = editState.remoteCats;
    int n = rc ? rc->count : 0;
    for (int i = 0; i < n; i++) {
      snprintf(tmp, sizeof tmp, "%s · %s · %s", rc->items[i].type, rc->items[i].addonName, i18n(rc->items[i].enabled ? "Ativado" : "Desligado"));
      secAdd(i, i18n("Catálogos remotos"), !strcmp(rc->items[i].type, "series") ? "aj_tv" : "aj_film", NULL, rc->items[i].name, tmp)->tipo = SV_SETA;
    }
    int ids[] = {n, n + 1}; const char *nomes[] = {i18n("Consultar /api/v1/catalogs"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    snprintf(tmp, sizeof tmp, "%d", n);
    secTopo(i18n("Catálogos remotos"), tmp, NULL, 1, i18n("Toque para editar ou personalizar."));
  } else if (subModo == SUB_CATALOGOS_MODS) {
    EditCatModInfo mods[64]; int mn = readCatModList(mods, 64);
    for (int i = 0; i < mn; i++) {
      snprintf(tmp, sizeof tmp, "%.32s · %s%.96s", mods[i].type, mods[i].shuffle ? "shuffle · " : "", mods[i].id);
      SecLinha *e = secAdd(i, "catalogModifications", "aj_sliders-horizontal", NULL, mods[i].name, tmp);
      e->tipo = SV_SELO; e->on = mods[i].enabled; snprintf(e->val, sizeof e->val, "%s", i18n(mods[i].enabled ? "Ativado" : "Desligado"));
    }
    int ids[] = {mn, mn + 1, mn + 2, mn + 3}; const char *nomes[] = {i18n("Catálogos remotos"), i18n("Catálogos mesclados"), i18n("Novo"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 4));
    secTopo(i18n("Modificações de catálogo"), NULL, NULL, 0, i18n("PageUp/PageDown reordena."));
  } else if (subModo == SUB_CATALOGOS_MOD_DET) {
    EditCatModInfo mods[64]; int mn = readCatModList(mods, 64);
    if (subIdx >= 0 && subIdx < mn) {
      const EditCatModInfo *m = &mods[subIdx];
      static const struct { int id; const char *lbl; } flags[] = {
        {0,"enabled"},{5,"hideable"},{6,"usePosterService"},{7,"rpdb"},{8,"shuffle"},{9,"onlyOnSearch"},{10,"onlyOnDiscover"}
      };
      const int vals[] = {m->enabled, m->hideable, m->usePoster, m->rpdb, m->shuffle, m->onlySearch, m->onlyDiscover};
      SecLinha *e0 = secAdd(0, m->name, "aj_power", NULL, "enabled", NULL);
      e0->tipo = SV_SELO; e0->on = m->enabled; snprintf(e0->val, sizeof e0->val, "%s", i18n(m->enabled ? "Ativado" : "Desligado"));
      secAdd(1, m->name, "aj_chevron-up", NULL, i18n("Mover para cima"), NULL)->tipo = SV_SETA;
      secAdd(2, m->name, "aj_chevron-down", NULL, i18n("Mover para baixo"), NULL)->tipo = SV_SETA;
      secAdd(3, m->name, "aj_trash-2", NULL, i18n("Remover"), subConfirmDel ? i18n("Toque novamente para confirmar remoção") : NULL)->tipo = SV_SETA;
      secAdd(4, m->name, "aj_type", NULL, i18n("Nome"), m->name)->tipo = SV_SETA;
      for (int f = 1; f < 7; f++) {
        SecLinha *ef = secAdd(flags[f].id, m->name, "aj_sliders-horizontal", NULL, flags[f].lbl, NULL);
        ef->tipo = SV_SELO; ef->on = vals[f]; snprintf(ef->val, sizeof ef->val, "%s", i18n(vals[f] ? "Ativado" : "Desligado"));
      }
      int ids[] = {11}; const char *nomes[] = {i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 1));
      secTopo(m->name, m->id, m->enabled ? aioOk : NULL, 0, m->type);
    } else secLista(1008);
  } else if (subModo == SUB_CATALOGOS_MERGED) {
    EditMergedInfo ms[32]; int mn = readMergedList(ms, 32);
    for (int i = 0; i < mn; i++) {
      snprintf(tmp, sizeof tmp, "%s · %s · %d IDs", ms[i].type, ms[i].mergeMethod, ms[i].nIds);
      SecLinha *e = secAdd(i, "mergedCatalogs", "aj_library", NULL, ms[i].name, tmp);
      e->tipo = SV_SELO; e->on = ms[i].enabled; snprintf(e->val, sizeof e->val, "%s", i18n(ms[i].enabled ? "Ativado" : "Desligado"));
    }
    int ids[] = {mn, mn + 1}; const char *nomes[] = {i18n("Adicionar"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Catálogos mesclados"), NULL, NULL, 0, i18n("Rascunho"));
  } else if (subModo == SUB_CATALOGOS_MERGED_DET) {
    EditMergedInfo ms[32]; int mn = readMergedList(ms, 32);
    if (subIdx >= 0 && subIdx < mn) {
      const EditMergedInfo *m = &ms[subIdx];
      SecLinha *e0 = secAdd(0, m->name, "aj_power", NULL, "enabled", NULL);
      e0->tipo = SV_SELO; e0->on = m->enabled; snprintf(e0->val, sizeof e0->val, "%s", i18n(m->enabled ? "Ativado" : "Desligado"));
      secAdd(1, m->name, "aj_trash-2", NULL, i18n("Remover"), subConfirmDel ? i18n("Toque novamente para confirmar remoção") : NULL)->tipo = SV_SETA;
      secAdd(2, m->name, "aj_type", NULL, i18n("Nome"), m->name)->tipo = SV_SETA;
      secAdd(3, m->name, "aj_film", NULL, i18n("Tipo"), m->type)->tipo = SV_SETA;
      secAdd(4, m->name, "aj_layers", NULL, "mergeMethod", m->mergeMethod)->tipo = SV_SETA;
      secAdd(5, "catalogIds", "aj_plus", NULL, i18n("Adicionar catalogId"), NULL)->tipo = SV_SETA;
      char iPath[80], ids[32][96]; snprintf(iPath, sizeof iPath, "mergedCatalogs.%d.catalogIds", subIdx);
      int nIds = readStrArrItems(iPath, ids, 32);
      for (int i = 0; i < nIds; i++) secAdd(6 + i, "catalogIds", "aj_trash-2", NULL, ids[i], i18n("Remover"))->tipo = SV_SETA;
      int bIds[] = {6 + nIds}; const char *nomes[] = {i18n("Voltar")};
      secLista(secBotoes(bIds, nomes, 1));
      secTopo(m->name, m->mergeMethod, m->enabled ? aioOk : NULL, 0, m->type);
    } else secLista(1008);
  } else if (subModo == SUB_CATALOGOS_FORMATTER) {
    char fmtId[48], cname[128], cdesc[192];
    editReadStr("formatter.id", fmtId, sizeof fmtId, "gdrive");
    editReadStr("formatter.definitions.custom.name", cname, sizeof cname, "");
    editReadStr("formatter.definitions.custom.description", cdesc, sizeof cdesc, "");
    secAdd(0, i18n("Formatador"), "aj_type", NULL, "formatter.id", fmtId)->tipo = SV_SETA;
    secAdd(1, "custom", "aj_type", NULL, "definitions.custom.name", cname[0] ? cname : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(2, "custom", "aj_file-text", NULL, "definitions.custom.description", cdesc[0] ? cdesc : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(3, i18n("Prévia ao vivo"), "aj_activity", NULL, i18n("Testar /api/v1/format"), editState.hasFormatPreview ? editState.formatPreview.name : "/api/v1/format")->tipo = SV_SETA;
    int ids[] = {4}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Formatador"), fmtId, NULL, 0, editState.hasFormatPreview ? editState.formatPreview.name : i18n("Selecione um estilo ou edite custom."));
    if (editState.hasFormatPreview && editState.formatPreview.description[0]) {
      secFato(i18n("Prévia"), editState.formatPreview.name, aioOk);
      secTexto(editState.formatPreview.description, secFY, 6);
    }
  } else if (subModo == SUB_SAUDE_TESTE) {
    const AioHealthResult *hr = editState.healthResult;
    int rows = hr ? hr->count : 1;
    if (hr) {
      for (int i = 0; i < hr->count; i++) {
        if (hr->items[i].elapsedMs >= 0)
          snprintf(tmp, sizeof tmp, "%.20s · %.0f ms · %.140s", hr->items[i].status, hr->items[i].elapsedMs, hr->items[i].message);
        else
          snprintf(tmp, sizeof tmp, "%.20s · %.140s", hr->items[i].status, hr->items[i].message);
        SecLinha *e = secAdd(i, i18n("Teste de saúde"), NULL, NULL, hr->items[i].name, tmp);
        e->ponto = hr->items[i].ok ? 1 : !strcmp(hr->items[i].status, "uncertain") ? 4 : 2;
      }
      snprintf(tmp, sizeof tmp, "%d OK · %d %s · %.0f ms", hr->passed, hr->failed, i18n("Falhas"), hr->totalMs);
    } else {
      secAdd(0, i18n("Teste de saúde"), "aj_activity", NULL, i18n("Aguardando"), "/api/v1/health-checks/test");
      snprintf(tmp, sizeof tmp, "%s", i18n("Diagnóstico"));
    }
    int ids[] = {rows, rows + 1}; const char *nomes[] = {i18n("Testar novamente"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Teste de saúde"), hr ? tmp : NULL, hr && hr->failed == 0 ? aioOk : aioWarn, 0, i18n("Verifica conectividade dos add-ons."));
    if (hr) {
      char n[24]; snprintf(n, sizeof n, "%d/%d", hr->passed, hr->count);
      secFato("OK", n, hr->failed == 0 ? aioOk : aioWarn);
      if (hr->usenet.status == AIO_USENET_BRIDGE_OK) {
        secFato("Usenet", hr->usenet.bridges[0] ? hr->usenet.bridges : "OK", aioOk);
      } else if (hr->usenet.status == AIO_USENET_UNCERTAIN) {
        secFato("Usenet", hr->usenet.bridges[0] ? hr->usenet.bridges : i18n("Aviso"), aioWarn);
        if (hr->usenet.summary[0]) secTexto(hr->usenet.summary, secFY, 4);
      } else if (hr->usenet.status == AIO_USENET_NO_BRIDGE) {
        secFato("Usenet", hr->usenet.indexers[0] ? hr->usenet.indexers : "!", aioErr);
        if (hr->usenet.summary[0]) secTexto(hr->usenet.summary, secFY, 4);
      }
    }
  }
}

static void subSecoesAvancado(void) {
  char tmp[256];
  if (subModo == SUB_AV_SEL_SYNC) {
    for (int i = 0; i < NUM_SEL_SYNC_SPECS; i++) {
      int c = editArrCount(kSelSyncSpecs[i].path);
      SecLinha *e = secAdd(i, i18n("SEL, Regex & Sync"), "aj_type", NULL,
                           i18n(kSelSyncSpecs[i].label), kSelSyncSpecs[i].path);
      e->tipo = SV_TEXTO; snprintf(e->val, sizeof e->val, "%d", c);
    }
    char syncRes[200] = "";
    if (editState.syncResult && editState.syncResult->ok)
      snprintf(syncRes, sizeof syncRes, "%s · %d", i18n(editState.syncResult->resolved ? "OK" : "Falha"), editState.syncResult->count);
    char fmtId[48]; editReadStr("formatter.id", fmtId, sizeof fmtId, "gdrive");
    secAdd(NUM_SEL_SYNC_SPECS, i18n("Formatador"), "aj_layers", NULL, "formatter.definitions.custom", fmtId)->tipo = SV_SETA;
    secAdd(NUM_SEL_SYNC_SPECS + 1, i18n("No celular"), "aj_smartphone", NULL,
           i18n("Enviar regex ou SEL pelo celular"), "preferredStreamExpressions")->tipo = SV_SETA;
    secAdd(NUM_SEL_SYNC_SPECS + 2, "Sync", "aj_activity", NULL,
           i18n("Resolver URLs remotas"),
           editState.syncResult && editState.syncResult->ok ? syncRes : "POST /api/v1/sync/resolve")->tipo = SV_SETA;
    int ids[] = {NUM_SEL_SYNC_SPECS + 3}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("SEL, Regex & Sync"), NULL, NULL, 0, i18n("Regras de expressão, regex ranqueada e URLs sincronizadas."));
    if (editState.syncResult && editState.syncResult->ok) {
      secFato("Sync", syncRes, editState.syncResult->resolved ? aioOk : aioWarn);
      if (editState.syncResult->nItems > 0) secTexto(editState.syncResult->items[0], secFY, 3);
    }
  } else if (subModo == SUB_AV_SYNC_LIST) {
    const char *ap = syncListPath(subGrupo);
    int isPx = subGrupo >= 100, forced = isPx && isProxyFieldForced(ap);
    char items[64][96]; int cnt = readStrArrItems(ap, items, 64);
    for (int i = 0; i < cnt; i++) {
      secAdd(i, syncListLabel(subGrupo), forced ? "aj_lock" : "aj_trash-2", NULL, items[i],
             forced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("Remover"))->tipo = SV_SETA;
    }
    if (!isPx) {
      int ids[] = {cnt, cnt + 1, cnt + 2};
      const char *nomes[] = {i18n("Adicionar"), i18n("No celular"), i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 3));
    } else {
      int ids[] = {cnt, cnt + 1};
      const char *nomes[] = {i18n("Adicionar"), i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 2));
    }
    secTopo(syncListLabel(subGrupo), NULL, forced ? aioWarn : NULL, 0,
            forced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("PageUp/PageDown reordena."));
  } else if (subModo == SUB_AV_GROUPS) {
    int gEn = editReadBool("groups.enabled", 0), dEn = editReadBool("dynamicAddonFetching.enabled", 0);
    char gBeh[32]; editReadStr("groups.behaviour", gBeh, sizeof gBeh, "parallel");
    SecLinha *e0 = secAdd(0, i18n("Grupos"), "aj_power", NULL, "groups.enabled", i18n("Rascunho"));
    e0->tipo = SV_SELO; e0->on = gEn; snprintf(e0->val, sizeof e0->val, "%s", i18n(gEn ? "Ativado" : "Desligado"));
    secAdd(1, i18n("Grupos"), "aj_sliders-horizontal", NULL, "groups.behaviour", gBeh)->tipo = SV_SETA;
    SecLinha *e2 = secAdd(2, i18n("Busca dinâmica"), "aj_activity", NULL, "dynamicAddonFetching.enabled", i18n("Rascunho"));
    e2->tipo = SV_SELO; e2->on = dEn; snprintf(e2->val, sizeof e2->val, "%s", i18n(dEn ? "Ativado" : "Desligado"));
    EditGroupInfo gs[32]; int gn = readGroupList(gs, 32);
    for (int i = 0; i < gn; i++) {
      snprintf(tmp, sizeof tmp, "%d %s · %.96s", gs[i].nAddons, i18n("Add-ons"), gs[i].condition[0] ? gs[i].condition : "true");
      char gNome[32]; snprintf(gNome, sizeof gNome, "%s %d", i18n("Grupo"), i + 1);
      secAdd(3 + i, i18n("Grupos"), "aj_layers", NULL, gNome, tmp)->tipo = SV_SETA;
    }
    int ids[] = {3 + gn, 4 + gn}; const char *nomes[] = {i18n("Adicionar grupo"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Grupos & Busca dinâmica"), gBeh, gEn ? aioOk : NULL, 0, i18n("PageUp/PageDown reordena grupos."));
  } else if (subModo == SUB_AV_GROUP_DET) {
    EditGroupInfo gs[32]; int gn = readGroupList(gs, 32);
    if (subIdx >= 0 && subIdx < gn) {
      char gNome[32]; snprintf(gNome, sizeof gNome, "%s %d", i18n("Grupo"), subIdx + 1);
      secAdd(0, gNome, "aj_trash-2", NULL, i18n("Remover"), subConfirmDel ? i18n("Toque novamente para confirmar remoção") : NULL)->tipo = SV_SETA;
      secAdd(1, gNome, "aj_type", NULL, i18n("Condição"), gs[subIdx].condition[0] ? gs[subIdx].condition : "true")->tipo = SV_SETA;
      secAdd(2, gNome, "aj_smartphone", NULL, i18n("Enviar pelo celular"), i18n("Condição"))->tipo = SV_SETA;
      secAdd(3, "addons", "aj_plus", NULL, i18n("Adicionar add-on"), NULL)->tipo = SV_SETA;
      char aPath[80], idsBuf[32][96]; snprintf(aPath, sizeof aPath, "groups.groupings.%d.addons", subIdx);
      int nAdd = readStrArrItems(aPath, idsBuf, 32);
      for (int i = 0; i < nAdd; i++) secAdd(4 + i, "addons", "aj_trash-2", NULL, idsBuf[i], i18n("Remover"))->tipo = SV_SETA;
      int ids[] = {4 + nAdd}; const char *nomes[] = {i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 1));
      secTopo(gNome, NULL, NULL, 0, gs[subIdx].condition);
    } else secLista(1008);
  } else if (subModo == SUB_AV_PROXY) {
    int forced = isProxyFieldForced("proxy.enabled");
    int idForced = isProxyFieldForced("proxy.id");
    int urlForced = isProxyFieldForced("proxy.url");
    int publicUrlForced = isProxyFieldForced("proxy.publicUrl");
    int credentialsForced = isProxyFieldForced("proxy.credentials");
    int publicIpForced = isProxyFieldForced("proxy.publicIp");
    int servicesForced = isProxyFieldForced("proxy.proxiedServices");
    int addonsForced = isProxyFieldForced("proxy.proxiedAddons");
    int pEn = editReadBool("proxy.enabled", 0);
    char pId[48], pIp[64];
    editReadStr("proxy.id", pId, sizeof pId, "mediaflow");
    editReadStr("proxy.publicIp", pIp, sizeof pIp, "");
    SecLinha *e0 = secAdd(0, "Proxy", forced ? "aj_lock" : "aj_power", NULL, "proxy.enabled",
                          forced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("Rascunho"));
    e0->tipo = SV_SELO; e0->on = pEn; snprintf(e0->val, sizeof e0->val, "%s", i18n(pEn ? "Ativado" : "Desligado"));
    secAdd(1, "Proxy", idForced ? "aj_lock" : "aj_network", NULL, "proxy.id", pId)->tipo = SV_SETA;
    secAdd(2, "Proxy", "aj_lock", NULL, "proxy.url",
           urlForced ? i18n("Bloqueado pela instância (proxy.forced)") :
           editHasNonEmptyPath("proxy.url") ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(3, "Proxy", "aj_lock", NULL, "proxy.publicUrl",
           publicUrlForced ? i18n("Bloqueado pela instância (proxy.forced)") :
           editHasNonEmptyPath("proxy.publicUrl") ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(4, "Proxy", "aj_lock", NULL, "proxy.credentials",
           credentialsForced ? i18n("Bloqueado pela instância (proxy.forced)") :
           editHasNonEmptyPath("proxy.credentials") ? "***" : i18n("Não informado"))->tipo = SV_SETA;
    secAdd(5, "Proxy", publicIpForced ? "aj_lock" : "aj_server", NULL, "proxy.publicIp", pIp[0] ? pIp : i18n("Não informado"))->tipo = SV_SETA;
    char sN[32], aN[32];
    snprintf(sN, sizeof sN, "%d %s", editArrCount("proxy.proxiedServices"), i18n("itens"));
    snprintf(aN, sizeof aN, "%d %s", editArrCount("proxy.proxiedAddons"), i18n("itens"));
    secAdd(6, "Proxy", servicesForced ? "aj_lock" : "aj_database", NULL, "proxy.proxiedServices", sN)->tipo = SV_SETA;
    secAdd(7, "Proxy", addonsForced ? "aj_lock" : "aj_puzzle", NULL, "proxy.proxiedAddons", aN)->tipo = SV_SETA;
    int ids[] = {8}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo("Proxy", forced ? i18n("Obrigatório") : pId, forced ? aioWarn : pEn ? aioOk : NULL, 0,
            forced ? i18n("Bloqueado pela instância (proxy.forced)") : i18n("Credenciais ocultas"));
    if (forced && editState.statusCat && editState.statusCat->forcedProxyId[0]) {
      secFato("proxy.id", editState.statusCat->forcedProxyId, aioWarn);
    }
  } else if (subModo == SUB_AV_PLAYBACK) {
    for (int i = 0; i < NUM_PLAYBACK_SPECS; i++) {
      const PlaybackSpec *sp = &kPlaybackSpecs[i];
      if (sp->kind == PB_BOOL) {
        int v = editReadBool(sp->path, sp->defVal);
        SecLinha *e = secAdd(i, i18n("Reprodução"), sp->ic, NULL, i18n(sp->label), NULL);
        e->tipo = SV_SELO; e->on = v; snprintf(e->val, sizeof e->val, "%s", i18n(v ? "Ativado" : "Desligado"));
      } else if (sp->kind == PB_INT) {
        int64_t v = sp->defVal; editReadInt64(sp->path, &v, sp->defVal);
        SecLinha *e = secAdd(i, i18n("Reprodução"), sp->ic, NULL, i18n(sp->label), sp->path);
        e->tipo = SV_TEXTO; snprintf(e->val, sizeof e->val, "%lld", (long long)v);
      } else {
        char cur[96]; editReadStr(sp->path, cur, sizeof cur, "");
        secAdd(i, i18n("Reprodução"), sp->ic, NULL, i18n(sp->label), cur[0] ? cur : i18n("Não informado"))->tipo = SV_SETA;
      }
    }
    int ids[] = {NUM_PLAYBACK_SPECS}; const char *nomes[] = {i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 1));
    secTopo(i18n("Failover, Reprodução & Pré-cache"), NULL, NULL, 0, i18n("Rascunho"));
  } else if (subModo == SUB_AV_VARIANTS) {
    int pEn = editReadBool("parentConfigSettings.enabled", 1);
    int hEn = editReadBool("healthChecks.enabled", 0), hAuto = editReadBool("healthChecks.autoDisable", 0);
    int64_t hInt = 300, hThr = 3;
    editReadInt64("healthChecks.interval", &hInt, 300);
    editReadInt64("healthChecks.threshold", &hThr, 3);
    char merge[32]; editReadStr("parentConfigSettings.mergeStrategy", merge, sizeof merge, "override");
    secAdd(0, "parentConfig", "aj_lock", NULL, "parentConfig",
           editState.hasParentConfig ? i18n("Configuração base herdada (parentConfig ativa)") : i18n("Nenhuma"));
    SecLinha *e1 = secAdd(1, "parentConfig", "aj_power", NULL, "parentConfigSettings.enabled", NULL);
    e1->tipo = SV_SELO; e1->on = pEn; snprintf(e1->val, sizeof e1->val, "%s", i18n(pEn ? "Ativado" : "Desligado"));
    secAdd(2, "parentConfig", "aj_sliders-horizontal", NULL, "parentConfigSettings.mergeStrategy", merge)->tipo = SV_SETA;
    SecLinha *e3 = secAdd(3, "healthChecks", "aj_power", NULL, "healthChecks.enabled", NULL);
    e3->tipo = SV_SELO; e3->on = hEn; snprintf(e3->val, sizeof e3->val, "%s", i18n(hEn ? "Ativado" : "Desligado"));
    SecLinha *e4 = secAdd(4, "healthChecks", "aj_clock", NULL, "healthChecks.interval", NULL);
    e4->tipo = SV_TEXTO; snprintf(e4->val, sizeof e4->val, "%lld", (long long)hInt);
    SecLinha *e5 = secAdd(5, "healthChecks", "aj_gauge", NULL, "healthChecks.threshold", NULL);
    e5->tipo = SV_TEXTO; snprintf(e5->val, sizeof e5->val, "%lld", (long long)hThr);
    SecLinha *e6 = secAdd(6, "healthChecks", "aj_shield-check", NULL, "healthChecks.autoDisable", NULL);
    e6->tipo = SV_SELO; e6->on = hAuto; snprintf(e6->val, sizeof e6->val, "%s", i18n(hAuto ? "Ativado" : "Desligado"));
    secAdd(7, "healthChecks", "aj_activity", NULL, i18n("Testar saúde agora"), "/api/v1/health-checks/test")->tipo = SV_SETA;
    EditVariantInfo vs[32]; int vn = readVariantList(vs, 32);
    for (int i = 0; i < vn; i++) {
      snprintf(tmp, sizeof tmp, "%.24s · %.96s", i18n(vs[i].enabled ? "Ativado" : "Desligado"), vs[i].condition[0] ? vs[i].condition : "true");
      SecLinha *ev = secAdd(8 + i, i18n("Variantes"), "aj_layers", NULL, vs[i].name, tmp);
      ev->tipo = SV_SELO; ev->on = vs[i].enabled; snprintf(ev->val, sizeof ev->val, "%s", i18n(vs[i].enabled ? "Ativado" : "Desligado"));
    }
    int ids[] = {8 + vn, 9 + vn, 10 + vn};
    const char *nomes[] = {i18n("Adicionar variante"), i18n("Avaliar variantes"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 3));
    secTopo(i18n("Variantes, ParentConfig & Health"), NULL, NULL, 0,
            editState.variantsResult && editState.variantsResult->ok ? editState.variantsResult->summary : i18n("PageUp/PageDown reordena variantes."));
    if (editState.variantsResult && editState.variantsResult->ok) {
      secFato(i18n("Variantes"), editState.variantsResult->matchedName[0] ? editState.variantsResult->matchedName : "—", aioOk);
    }
  } else if (subModo == SUB_AV_VARIANT_DET) {
    EditVariantInfo vs[32]; int vn = readVariantList(vs, 32);
    if (subIdx >= 0 && subIdx < vn) {
      SecLinha *e0 = secAdd(0, vs[subIdx].name, "aj_power", NULL, i18n("Ativado"), NULL);
      e0->tipo = SV_SELO; e0->on = vs[subIdx].enabled; snprintf(e0->val, sizeof e0->val, "%s", i18n(vs[subIdx].enabled ? "Ativado" : "Desligado"));
      secAdd(1, vs[subIdx].name, "aj_trash-2", NULL, i18n("Remover"), subConfirmDel ? i18n("Toque novamente para confirmar remoção") : NULL)->tipo = SV_SETA;
      secAdd(2, vs[subIdx].name, "aj_type", NULL, i18n("Nome"), vs[subIdx].name)->tipo = SV_SETA;
      secAdd(3, vs[subIdx].name, "aj_sliders-horizontal", NULL, i18n("Condição"), vs[subIdx].condition[0] ? vs[subIdx].condition : "true")->tipo = SV_SETA;
      secAdd(4, vs[subIdx].name, "aj_smartphone", NULL, i18n("Enviar pelo celular"), i18n("Condição"))->tipo = SV_SETA;
      int ids[] = {5}; const char *nomes[] = {i18n("Voltar")};
      secLista(secBotoes(ids, nomes, 1));
      secTopo(vs[subIdx].name, NULL, vs[subIdx].enabled ? aioOk : NULL, 0, vs[subIdx].condition);
    } else secLista(1008);
  } else if (subModo == SUB_AV_COMMUNITY) {
    static const char *const kKinds[] = {"templates", "formats", "regex"};
    const AioCommunityList *cl = editState.communityList;
    int cnt = cl ? cl->count : 0;
    secAdd(0, i18n("Templates da comunidade"), "aj_sliders-horizontal", NULL, i18n("Categoria"), kKinds[subGrupo % 3])->tipo = SV_SETA;
    for (int i = 0; i < cnt; i++) {
      const AioCommunityItem *it = &cl->items[i];
      snprintf(tmp, sizeof tmp, "%.24s · %.24s · %.100s",
               it->version[0] ? it->version : "v1",
               it->hasConfig ? i18n("Importar (seguro)") : i18n("Somente leitura"),
               it->description);
      secAdd(1 + i, i18n("Templates da comunidade"), "aj_plus", NULL, it->name, tmp)->tipo = SV_SETA;
    }
    int ids[] = {1 + cnt, 2 + cnt, 3 + cnt};
    const char *nomes[] = {i18n("Atualizar"), i18n("Revisar e aplicar"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 3));
    secTopo(i18n("Templates da comunidade"), kKinds[subGrupo % 3], NULL, 0,
            i18n("Importa apenas chaves seguras (sem segredos ou URLs privadas) para revisão."));
  } else if (subModo == SUB_AV_PROFILES_CLIENTS) {
    char pushBeh[32], notice[128];
    editReadStr("linkedAccounts.pushBehaviour", pushBeh, sizeof pushBeh, "merge");
    editReadStr("manifestNotice", notice, sizeof notice, "");
    int extDl = editReadBool("externalDownloads", 0), autoRm = editReadBool("autoRemoveDownloads", 0), chkOwn = editReadBool("checkOwned", 0);
    snprintf(tmp, sizeof tmp, "%.64s · #%d · %s %d", usuario[0] ? usuario : "@local", perfil + 1, i18n("Instância"), indice + 1);
    secAdd(0, i18n("Perfis"), "aj_user", NULL, i18n("Perfil local Nuvio"), tmp);
    secAdd(1, "linkedAccounts", "aj_link", NULL, "linkedAccounts.pushBehaviour", pushBeh)->tipo = SV_SETA;
    secAdd(2, i18n("Manifesto"), "aj_file-text", NULL, "manifestNotice", notice[0] ? notice : i18n("Não informado"))->tipo = SV_SETA;
    SecLinha *e3 = secAdd(3, i18n("Downloads"), "aj_server", NULL, "externalDownloads", NULL);
    e3->tipo = SV_SELO; e3->on = extDl; snprintf(e3->val, sizeof e3->val, "%s", i18n(extDl ? "Ativado" : "Desligado"));
    SecLinha *e4 = secAdd(4, i18n("Downloads"), "aj_trash-2", NULL, "autoRemoveDownloads", NULL);
    e4->tipo = SV_SELO; e4->on = autoRm; snprintf(e4->val, sizeof e4->val, "%s", i18n(autoRm ? "Ativado" : "Desligado"));
    SecLinha *e5 = secAdd(5, "checkOwned", "aj_check", NULL, "checkOwned", NULL);
    e5->tipo = SV_SELO; e5->on = chkOwn; snprintf(e5->val, sizeof e5->val, "%s", i18n(chkOwn ? "Ativado" : "Desligado"));
    EditAgentInfo ags[24]; int an = readClientAgentList(ags, 24);
    for (int i = 0; i < an; i++) {
      SecLinha *ea = secAdd(6 + i, "clientAgents", "aj_tv", NULL, ags[i].name, ags[i].id);
      ea->tipo = SV_SELO; ea->on = ags[i].enabled; snprintf(ea->val, sizeof ea->val, "%s", i18n(ags[i].enabled ? "Ativado" : "Desligado"));
    }
    int ids[] = {6 + an, 7 + an, 8 + an};
    const char *nomes[] = {i18n("Adicionar clientAgent"), i18n("Remover"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 3));
    secTopo(i18n("Perfis, Contas vinculadas & Clientes"), NULL, NULL, 0, i18n("Rascunho"));
  } else if (subModo == SUB_AV_ANALYTICS) {
    int stEn = editReadBool("statistics.enabled", 0);
    SecLinha *e0 = secAdd(0, "Analytics", "aj_activity", NULL, "statistics.enabled", NULL);
    e0->tipo = SV_SELO; e0->on = stEn; snprintf(e0->val, sizeof e0->val, "%s", i18n(stEn ? "Ativado" : "Desligado"));
    unsigned long sumMs = 0; int sumErr = 0, sumPlay = 0;
    for (int i = 0; i < histCount && i < 10; i++) {
      sumMs += histCache[i].clientMs; sumErr += histCache[i].errors; sumPlay += histCache[i].playable;
    }
    snprintf(tmp, sizeof tmp, "%d %s · %lu ms · %d %s", histCount, i18n("consultas"),
             histCount > 0 ? sumMs / (unsigned long)histCount : 0ul, sumPlay, i18n("Fontes"));
    secAdd(1, i18n("Histórico (últimas 10)"), "aj_clock", NULL, i18n("Consultas recentes"), tmp);
    snprintf(tmp, sizeof tmp, "%d %s · %d %s · %d %s", snap.addons, i18n("Add-ons"),
             snap.servicos, i18n("Serviços"), snap.erros >= 0 ? snap.erros : sumErr, i18n("Erros"));
    secAdd(2, i18n("Instância"), "aj_database", NULL, i18n("Métricas consolidadas"), tmp);
    for (int i = 0; i < snap.evidencias && i < 5; i++) {
      const AioEvidencia *ev = &snap.evidencia[i];
      snprintf(tmp, sizeof tmp, "%.24s · %.0f ms · %d %s", ev->provider[0] ? ev->provider : "pipeline",
               ev->elapsedMs, ev->streams, i18n("Fontes"));
      secAdd(-1, i18n("Evidências"), "aj_info", NULL, ev->titulo, tmp);
    }
    int ids[] = {3, 4}; const char *nomes[] = {i18n("Diagnóstico"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Analytics & Métricas"), NULL, stEn ? aioOk : NULL, 0, i18n("Resumo local sem expor URLs privadas."));
  } else if (subModo == SUB_AV_WATCHSTATE) {
    int nTrakt = countMatchingPresets("trakt"), nSimkl = countMatchingPresets("simkl");
    int chkOwn = editReadBool("checkOwned", 0), stEn = editReadBool("statistics.enabled", 0);
    secAdd(0, "Watch-State (#617)", "aj_server", NULL, "watch_state v2",
           i18n("Conciliação monotônica por updatedAt local, sem bloquear a reprodução."));
    snprintf(tmp, sizeof tmp, "Trakt: %d · Simkl: %d · %s: %.32s", nTrakt, nSimkl, i18n("Perfil"),
             usuario[0] ? usuario : "@local");
    secAdd(1, i18n("Provedores"), "aj_puzzle", NULL, i18n("Add-ons de histórico detectados"), tmp);
    SecLinha *e2 = secAdd(2, "checkOwned", "aj_check", NULL, "checkOwned", NULL);
    e2->tipo = SV_SELO; e2->on = chkOwn; snprintf(e2->val, sizeof e2->val, "%s", i18n(chkOwn ? "Ativado" : "Desligado"));
    SecLinha *e3 = secAdd(3, "statistics.enabled", "aj_activity", NULL, "statistics.enabled", NULL);
    e3->tipo = SV_SELO; e3->on = stEn; snprintf(e3->val, sizeof e3->val, "%s", i18n(stEn ? "Ativado" : "Desligado"));
    int ids[] = {4, 5};
    const char *nomes[] = {editPendingCount() > 0 ? i18n("Revisar e aplicar") : i18n("Conta e instância"), i18n("Voltar")};
    secLista(secBotoes(ids, nomes, 2));
    secTopo(i18n("Watch-State (#617) & Conciliação"), "v2", NULL, 0, i18n("Estado por perfil e instância em RAM/conta Nuvio."));
  }
}

static void subSecoes(void) {
  if (subModo == SUB_PRESET_RESOURCES) { resourceDraw(SDL_GetTicks()); return; }
  if (subModo == SUB_CONTA_STATUS || subModo == SUB_CONTA_EXPORT) subSecoesConta();
  else if (subModo >= SUB_FONTES_SERVICOS && subModo <= SUB_FONTES_MARKETPLACE) subSecoesFontes();
  else if (subModo >= SUB_FILTROS_LISTAS && subModo <= SUB_FILTROS_PROXY) subSecoesFiltros();
  else if (subModo >= SUB_AV_SEL_SYNC && subModo <= SUB_AV_WATCHSTATE) subSecoesAvancado();
  else subSecoesCatalogosSaude();
}
