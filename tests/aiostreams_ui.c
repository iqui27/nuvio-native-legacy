// Exercise real setup transitions, keyboard result consumption, lossless write/undo and account exit.
#include "../src/aiostreamsui.c"
#include <assert.h>
static int keyboardResult, keyboardMasked, keyboardType, p2p, activeProfile=1, mockLocalFilterActive;
static int phoneAvailable, phoneServer, phoneEmbedded, phoneDraws;
static const char *phoneText;
int fontefalha_filtro_ativo(void) { return mockLocalFilterActive; }
void fontefalha_filtro(FonteFiltroConfig *saida) { if (saida) memset(saida, 0, sizeof *saida); }
int ajustes_tamanho_max_gb(void) { return 0; }
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada = 0;
GLuint gfx_modal_blur_obter(void) { return 0; }
void gfx_vidro_cobrir(void) {}
GLuint gfx_vidro_fonte_fixa(GLuint tex) { return tex; }
static int sidebarDrawn, sidebarHighlight, sidebarOpaque, glassEnabled;
static int pairStarts, pairStatus=AIOPAIR_UNAVAILABLE;
static int dashboardDrawing, summarySurfaces, dashboardLogo, cardFocus, accentHeaders, manifestLabel;
static int catalogResets, descRepeats, nuvioPosts;
static char lastNuvioPost[4096], mockCookie[256];
static int mockServerUserPut, mockServerUserDelete, mockServerSessionCreate, mockServerCreateUser, mockHealthTests, mockHealthStatus = 200;
static int mockForce429, mockConflictMode;
static char mockServerRaw[4096];
int anim_politica_reduzida;
int aiopair_start(const char *s) { assert(!strcmp(s,host)); pairStarts++; return 1; }
int aiopair_start_escopo(const char *s,const char *b) { (void)b; return aiopair_start(s); }
void aiopair_close(void) { }
int aiopair_state(char *s,size_t n) { if(n)s[0]=0;return pairStatus; }
int aiopair_expected_origin(char *o,size_t n) { snprintf(o,n,"%s",host); return o[0]!=0; }
int aiopair_take(char *a,size_t n,char *o,size_t no) { return 0; }
void ajustes_acento(float *r,float *g,float *b) { *r=*g=*b=.9f; }
float ajustes_acento_tinta(float *r,float *g,float *b) { ajustes_acento(r,g,b); return .071f; }
void plrui_material(GfxRect r,float radius,int modal,float a) {
  if(dashboardDrawing && r.x==HUB_LIST_X && r.y==HUB_ISLAND_Y && r.w==HUB_WIDE_W && r.h==HUB_ISLAND_H) summarySurfaces++;
  if(r.x==HUB_RAIL_X && r.y==HUB_ISLAND_Y && r.w==HUB_RAIL_W && r.h==HUB_ISLAND_H) { sidebarDrawn++; sidebarOpaque=1; }
}
GfxRecorteAnt gfx_recorte_dentro(float x,float y,float w,float h) { return (GfxRecorteAnt){0}; }
void gfx_recorte_voltar(GfxRecorteAnt r) { }
float gfx_opacidade_grupo=1;
float gfx_escala_txt(void) { return 1; }
float gfx_escala_txt_entrar(void) { return 1; }
void gfx_escala_sair(float s) { (void)s; }
int ajustes_vidro(void) { return glassEnabled; }
float gfx_vidro_opacidade(void) { return 1; }
GLuint tex_obter(const char *p) { (void)p; return 1; }
void gfx_rect(GfxRect r,GLuint t,GfxModo m,float a,float b,float c,float d,float e,float f,float g,float h) {
  if(dashboardDrawing && t && m==GFX_MARCA && r.w>=56 && r.h>=56 && r.y<248) dashboardLogo++;
}
void gfx_sombra_sob(GfxRect r,float a,float b,float c,float d,float e,float f,float g,GfxRect s,float h,float i) { }
void gfx_vidro(GfxRect r,float a,int b,float c,float d,float e) { }
void gfx_luz_canto(GfxRect r,float a,float b,float c,float d,float e,float f,float g,float h) { }
void gfx_cor(GfxRect r,float a,float b,float c,float d,float e) {
  if(dashboardDrawing && r.x==212 && r.y==152 && r.w==68 && r.h==68) dashboardLogo++;
  if(r.x==238 && r.y==268) return;
  if(dashboardDrawing && r.w==48 && r.h==48 && e>.9f) accentHeaders++;
  // The open rail: its own lighter surface, then the focused item filled in the accent.
  if(r.x==72 && r.w==320 && e>0) {
    sidebarDrawn++;
    if(r.y==148 && r.h==884 && e==.06f && b==1 && c==1 && d==1) sidebarOpaque++;
  }
  if(r.x==84 && r.y==248 && e>.9f) sidebarHighlight++;
}
void gfx_icone(GfxRect r,const char *s,float a,float b,float c,float d) { }
void plrui_linha_foco(GfxRect r,float radius,float alpha) {
  if(dashboardDrawing && r.w>300 && r.h>100 && alpha>.9f) cardFocus++;
  if(r.x==86 && r.y==265 && alpha>.9f) sidebarHighlight++;
}
static char capturedText[4096];
static void captureText(const char *s) {
  if(!s || !*s) return;
  size_t cur=strlen(capturedText), sl=strlen(s);
  if(cur+sl+2<sizeof capturedText) {
    if(cur) capturedText[cur++]='\n';
    memcpy(capturedText+cur,s,sl); capturedText[cur+sl]=0;
  }
}
TxtLinha txt_linha_corta(TxtEstilo e,const char *s,int r,int g,int b,int a,float w) {
  captureText(s);
  if(dashboardDrawing && strstr(s,"Configuração do manifesto")) manifestLabel++;
  return (TxtLinha){0};
}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca; if(dashboardDrawing && r.w>300 && r.h>=150 && ca>.8f) cardFocus++; if(r.x==72 && r.y==240 && r.w==56 && r.h==56 && ca>.8f) sidebarHighlight++; }
TxtEstilo txt_papel(int corpo, int peso) { (void)peso; return corpo >= 28 ? TXT_ILHA_TITULO : TXT_ILHA_SUB; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; (void)r; (void)g; (void)b; (void)a; captureText(s); return (TxtLinha){0}; }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; (void)alpha; }
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc, int alinhaDir, float a) { (void)x; (void)yc; (void)alinhaDir; (void)a; for (int i = 0; i < n; i++) { if (teclas) captureText(teclas[i]); if (rotulos) captureText(rotulos[i]); } return 0; }
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) { (void)cx; (void)cy; (void)d; (void)cinza; (void)agora; (void)a; }
void gfx_textura(GfxRect r, GLuint t) { (void)r; (void)t; }
GLuint tex_obter_hero(const char *p) { (void)p; return 0; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
void txt_desenhar(TxtLinha l,float x,float y) { }
float txt_bloco_corta(TxtEstilo e,const char *s,int r,int g,int b,float x,float y,float w,float leading,float alpha,int lines) { captureText(s); return leading; }
float botao_largura(const char *s,const char *icon,int primary) { return 200; }
void botao_pilula(GfxRect r,const char *s,const char *icon,float f,int primary,int align,float alpha) { }
#undef ponteiro_alvo
typedef struct { float x, y, w, h; PonteiroFn focar, ativar; int a, b; } TargetRec;
static TargetRec pointerTargets[512];
static int pointerTargetCount;
void ponteiro_alvo(float x,float y,float w,float h,PonteiroFn f,PonteiroFn a,int i,int b) {
  if (pointerTargetCount < 512) pointerTargets[pointerTargetCount++] = (TargetRec){x, y, w, h, f, a, i, b};
}
static PonteiroRolagemFn pointerScroll;
void ponteiro_rolagem(PonteiroRolagemFn fn) { pointerScroll = fn; }
static int pointerTapAt(float px, float py) {
  for (int i = pointerTargetCount - 1; i >= 0; i--) {
    const TargetRec *t = &pointerTargets[i];
    if (px < t->x || px > t->x + t->w || py < t->y || py > t->y + t->h || !t->ativar) continue;
    t->ativar(t->a, t->b);
    return 1;
  }
  return 0;
}
static const char *keyboardText="";
static char lastKeyboardTitle[128];
static Stream traceStream;
int stream_n(void) { return 1; }
int stream_lista_do_alvo(const char *id) { return !strcmp(id,"tt1"); }
const Stream *stream_item(int i) { (void)i; return &traceStream; }
void stream_inspecao_ordem(int *r,int n) { for(int i=0;i<n;i++) r[i]=i+1; }
static int mockLinkFail, phoneLinkCalls, phoneCloseCalls;
static char lastLinkTitle[128], lastLinkDest[2048];
int celular_abrir_link(const char *t,const char *d) {
  phoneLinkCalls++;
  snprintf(lastLinkTitle, sizeof lastLinkTitle, "%s", t ? t : "");
  snprintf(lastLinkDest, sizeof lastLinkDest, "%s", d ? d : "");
  return !mockLinkFail && d && d[0]!=0;
}
static AddonRemoto mockAddons[4];
static int mockAddonsN = 0;
int addons_n(void) { return mockAddonsN; }
int addons_aio_history(int i,const char *type,AddonAioRequest *out,int max) {
  if(i>=0 && !strcmp(type,"movie") && max>0 && mockAddonsN>0) {
    memset(&out[0], 0, sizeof out[0]);
    out[0].http=200; out[0].clientMs=111; out[0].statistics=2; out[0].errors=0; out[0].playable=4; out[0].evidenceCount=1;
    out[0].evidence[0].erro=0; snprintf(out[0].evidence[0].provider,32,"Torrentio"); out[0].evidence[0].elapsedMs=42; out[0].evidence[0].status=200; out[0].evidence[0].streams=4;
    out[0].evidence[0].points=1; snprintf(out[0].evidence[0].point[0].label,40,"cached"); out[0].evidence[0].point[0].ms=12; out[0].evidence[0].point[0].count=4;
    return 1;
  }
  return 0;
}
int addons_exportar(AddonRemoto *v,int n) {
  int k = mockAddonsN < n ? mockAddonsN : n;
  for(int i=0;i<k;i++) v[i]=mockAddons[i];
  return k;
}
int perfis_ativo_addons(void) { return activeProfile; }
const char *perfis_dono(void) { return "user-sync-1"; }
int contacache_gravar(const char *s,int p,const char *u,const char *c) { (void)s;(void)p;(void)u;(void)c;return 1; }
unsigned addons_versao(void) { return 1; }
const char *addons_nome(int i) { return (i>=0&&i<mockAddonsN)?mockAddons[i].nome:""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
const char *addons_base(int i) { return (i>=0&&i<mockAddonsN)?mockAddons[i].url:""; }
int addons_adicionar(const char *n,const char *u) {
  if(mockAddonsN>=4) return 0;
  snprintf(mockAddons[mockAddonsN].nome,sizeof mockAddons[0].nome,"%s",n);
  snprintf(mockAddons[mockAddonsN].url,sizeof mockAddons[0].url,"%s",u);
  mockAddons[mockAddonsN].ativo=1; mockAddonsN++;
  return 1;
}
int perfis_ativo(void) { return activeProfile; }
const char *sessao_usuario(void) { return "offline-user"; }
int sessao_logada(void) { return 1; }
int sessao_token_copiar(char *dst,size_t n) { snprintf(dst,n,"test-token"); return 1; }
void sessao_token_recusado(const char *tok) { (void)tok; }
int nuvem_pronta(void) { return 1; }
char *nuvem_post(const char *caminho,const char *corpoJson,const char *bearer,int *status) {
  (void)caminho;(void)bearer; nuvioPosts++;
  snprintf(lastNuvioPost,sizeof lastNuvioPost,"%s",corpoJson?corpoJson:"");
  if(status) *status=201;
  return strdup("[]");
}
const char *i18n(const char *s) { return s; }
void teclado_abrir_com(const char *t,const char *d,int m,const char *a,const char *i) { snprintf(lastKeyboardTitle, sizeof lastKeyboardTitle, "%s", t?t:""); (void)d;(void)m;(void)a;(void)i; }
void teclado_mascarar(int v) { keyboardMasked=v; }
void teclado_tipo(int tipo) { keyboardType=tipo; }
int teclado_aberto(void) { return 0; }
void teclado_evento(const SDL_Event *e) { (void)e; }
void teclado_atualizar(float d,Uint32 a) { (void)d;(void)a; }
int teclado_resultado(void) { int r=keyboardResult; keyboardResult=0; return r; }
const char *teclado_texto(void) { return keyboardText; }
void teclado_esquecer(void) { keyboardText=""; }
int celular_disponivel(void) { return phoneAvailable; }
int celular_abrir(const char *t) { (void)t; return phoneServer = phoneAvailable; }
void celular_fechar(void) { phoneServer = 0; phoneCloseCalls++; lastLinkDest[0] = 0; }
int celular_estado(void) { return phoneServer ? CEL_ESPERANDO : CEL_PARADO; }
int celular_pegar(char *d,size_t n) {
  if (!phoneServer || !phoneText) return 0;
  snprintf(d, n, "%s", phoneText);
  phoneText = NULL;
  return 1;
}
const char *celular_url(void) { return lastLinkDest[0] ? lastLinkDest : ""; }
float celb_qr_lado(void) { return 64; }
void celb_qr_desenhar(const char *u,float x,float y,float a) { (void)u;(void)x;(void)y;(void)a; }
int celb_abrir_embutido(int d, const char *t) { assert(d == CELB_TECLADO); return phoneEmbedded = celular_abrir(t); }
int celb_embutido(int d) { return d == CELB_TECLADO && phoneEmbedded; }
void celb_desenhar_em(int d, GfxRect r, float a) { (void)r; (void)a; if (celb_embutido(d)) phoneDraws++; }
void celb_fechar_dono(int d) { if (celb_embutido(d)) { phoneEmbedded = 0; celular_fechar(); } }
int celb_pegar(int d, char *dst, size_t n) {
  if (!celb_embutido(d) || !celular_pegar(dst, n)) return 0;
  celb_fechar_dono(d);
  return 1;
}
void gfx_transformar(float ox,float oy,float s,float dx,float dy) { (void)ox;(void)oy;(void)s;(void)dx;(void)dy; }
void gfx_sem_transformar(void) { }
float plrui_kicker(const char *s,float x,float y,int r,int g,int b,float a) { captureText(s);(void)x;(void)y;(void)r;(void)g;(void)b;(void)a;return 20; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_p2p_ligado(void) { return p2p; }
int ajustes_animacoes_reduzidas_usuario(void) { return 0; }
void ajustes_definir_p2p_ligado(int v) { p2p=v; }
int fil_n(void) { return 0; }
int fil_linha_oculta(int i) { (void)i;return 0; }
const char *fil_chave(int i) { (void)i;return ""; }
void fil_alternar(int i) { (void)i; }
int fil_mover(int i,int d) { (void)i;(void)d;return 0; }
const char *ling_nome(const char *c) { return c?c:""; }
static char testMockLeg1[16] = "pt", testMockLeg2[16] = "en";
const char *ling_legenda(void) { return testMockLeg1; }
const char *ling_legenda2(void) { return testMockLeg2; }
void ling_local_legenda(const char *v) { snprintf(testMockLeg1, sizeof testMockLeg1, "%s", v ? v : ""); }
void ling_local_legenda2(const char *v) { snprintf(testMockLeg2, sizeof testMockLeg2, "%s", v ? v : ""); }
void desc_remontar_fileiras(void) { catalogResets++; }
void desc_repetir(void) { descRepeats++; }
void desc_buscar(const char *termo) { (void)termo; }
int desc_busca_n_alvos(void) { return 1; }
int desc_busca_alvo_n(int a,const char *termo) { (void)a; return (termo && !strcasecmp(termo,"Matrix"))?1:0; }
int desc_busca_alvo_item(int a,int i,CatItem *dst) {
  (void)a;
  if(i!=0 || !dst) return 0;
  memset(dst,0,sizeof *dst);
  snprintf(dst->titulo,sizeof dst->titulo,"The Matrix");
  snprintf(dst->imdb,sizeof dst->imdb,"tt0133093");
  snprintf(dst->tipo,sizeof dst->tipo,"movie");
  snprintf(dst->meta,sizeof dst->meta,"1999");
  return 1;
}
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int rede_aio_sessao_definir(const char *escopo,const char *url,const char *valor,int maxAgeSeg) {
  (void)escopo;(void)url;
  if(maxAgeSeg == 0 || !valor || !*valor) { mockCookie[0]=0; return 1; }
  snprintf(mockCookie,sizeof mockCookie,"%s",valor);
  return 1;
}
int rede_aio_sessao_cabecalho(const char *escopo,const char *url,char *dst,size_t n) {
  (void)escopo;(void)url;
  if(!mockCookie[0]) return 0;
  snprintf(dst,n,"Cookie: aiostreams.config-session=%s",mockCookie);
  return 1;
}
void rede_aio_sessao_limpar(const char *escopo) { (void)escopo; mockCookie[0]=0; }
static int configFetches, noCache, configDenied, authorizationHeaders;
static void refreshSaved(void) {
  proximaConsulta=0; iniciarRede();
  for(;;) {
    pthread_mutex_lock(&trava); int done=!ocupado; pthread_mutex_unlock(&trava);
    if(done) break;
    SDL_Delay(1);
  }
  entregue=0;
}
static void waitWorker(void) {
  for(;;) {
    pthread_mutex_lock(&trava); int done=!ocupado && !nuvioSyncBusy; pthread_mutex_unlock(&trava);
    if(done) break;
    SDL_Delay(1);
  }
}
static int mockDisableSessions, mockSearchDenied, sessionScopeHeaders;
int rede_pedir(const RedePedido *p,RedeResposta *r) {
  memset(r,0,sizeof *r); r->status=200; r->erro=REDE_OK;
  for(int i=0;p->cabecalhos && p->cabecalhos[i];i++) {
    if(strstr(p->cabecalhos[i],"no-cache")) noCache++;
    if(!strncmp(p->cabecalhos[i],"Authorization:",14)) authorizationHeaders++;
    if(!strncmp(p->cabecalhos[i],"X-Nuvio-Aio-Scope:",18)) sessionScopeHeaders++;
  }
  const char *met = p->metodo ? p->metodo : "GET";
  if(mockForce429 && strstr(p->url,"/api/v1/user")) {
    r->status=429; r->retry_after_s=12; r->corpo=strdup("{}"); return 0;
  }
  if(strstr(p->url,"/api/v1/user/session")) {
    if(!strcmp(met,"DELETE")) {
      mockServerUserDelete++; mockCookie[0]=0; r->corpo=strdup("{\"success\":true}"); return 0;
    }
    int hasBasic=0;
    for(int i=0;p->cabecalhos && p->cabecalhos[i];i++) if(!strncmp(p->cabecalhos[i],"Authorization: Basic ",21)) hasBasic=1;
    assert(hasBasic && p->corpo && strstr((const char *)p->corpo,"\"remember\":false"));
    if(mockDisableSessions) {
      r->status=404; r->corpo=strdup("{\"success\":false}"); return 0;
    }
    mockServerSessionCreate++;
    snprintf(mockCookie,sizeof mockCookie,"mock-sess-tok");
    r->cabecalhos=strdup("Set-Cookie: aiostreams.config-session=mock-sess-tok; Path=/; HttpOnly\r\n");
    r->corpo=strdup("{\"success\":true}");
    return 0;
  }
  if(strstr(p->url,"/api/v1/user/health-checks/test") || strstr(p->url,"/api/v1/health-checks/test")) {
    mockHealthTests++;
    r->status = mockHealthStatus;
    if (mockHealthStatus >= 400) r->corpo = strdup("{\"success\":false}");
    else r->corpo=strdup("{\"success\":true,\"data\":{\"passed\":1,\"failed\":0,\"totalMs\":19,\"results\":[{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":19,\"message\":\"200\"}]}}");
    return 0;
  }
  if(strstr(p->url,"/api/v1/user")) {
    if(!strcmp(met,"POST")) {
      mockServerCreateUser++;
      r->corpo=strdup("{\"success\":true,\"data\":{\"uuid\":\"new-uuid-42\"}}");
      return 0;
    }
    if(!strcmp(met,"PUT")) {
      mockServerUserPut++;
      if(p->corpo && p->n_corpo > 11) {
        const char *c = (const char *)p->corpo;
        const char *cfg = strstr(c, "\"config\":");
        if(cfg) {
          cfg += 9;
          size_t rem = p->n_corpo - (size_t)(cfg - c);
          while(rem > 0 && cfg[rem-1] != '}') rem--;
          if(rem > 0) rem--;
          snprintf(mockServerRaw,sizeof mockServerRaw,"{\"success\":true,\"data\":{\"userData\":%.*s}}",(int)rem,cfg);
        }
      }
      r->corpo=strdup("{\"success\":true}");
      return 0;
    }
    configFetches++;
    if(configDenied) { r->status=401; return 0; }
    if(mockServerRaw[0]) {
      if(mockConflictMode==1) {
        mockConflictMode=2;
        snprintf(mockServerRaw,sizeof mockServerRaw,
          "{\"success\":true,\"data\":{\"userData\":{\"excludeUncached\":null,\"otherIndependent\":99,\"proxy\":{\"credentials\":\"TOP_SECRET\"},\"customNested\":{\"big\":9007199254740993}}}}");
      }
      r->corpo=strdup(mockServerRaw);
      return 0;
    }
    r->corpo=strdup(configFetches==1?
      "{\"success\":true,\"data\":{\"userData\":{\"requiredKeywords\":[\"first\"]}}}":
      "{\"success\":true,\"data\":{\"userData\":{\"preferredLanguages\":[\"Portuguese\"]}}}");
  } else if(strstr(p->url,"manifest.json")) r->corpo=strdup("{\"id\":\"aiostreams.test\",\"resources\":[\"stream\"]}");
  else if(strstr(p->url,"/status")) r->corpo=strdup("{\"data\":{\"settings\":{\"searchApiDisabled\":false}}}");
  else if(strstr(p->url,"/search?")) {
    if(mockSearchDenied) { r->status=401; return 0; }
    r->corpo=strdup("{\"success\":true,\"data\":{\"results\":[],\"statistics\":[{\"title\":\"Torrentio\",\"description\":\"ok\",\"elapsedMs\":42}],\"filtered\":1}}");
  } else r->corpo=strdup("{}");
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); }

static void assertDraftString(const char *path, const char *expected) {
  char value[256];
  assert(editReadStr(path, value, sizeof value, NULL) && !strcmp(value, expected));
}

static void submitPhoneText(int kind, const char *text) {
  assert(entrada == 30 && subInputKind == kind && phoneEmbedded);
  phoneText = text;
  aioui_atualizar(0, SDL_GetTicks());
  assert(!entrada && !subInputKind && !phoneEmbedded && !phoneText);
}

static void testHubMarketplaceAndResources(void) {
  aioui_abrir(-1);
  mudar(FONTES);
  editState.r0Json = strdup("{\"presets\":[{\"type\":\"comet\",\"options\":{\"resources\":[\"stream\",\"meta\"]}}]}");
  assert(editState.r0Json);
  editState.r0Len = strlen(editState.r0Json);
  editState.statusCat = calloc(1, sizeof *editState.statusCat);
  assert(editState.statusCat);
  assert(aio_status_catalog("{\"data\":{\"settings\":{\"presets\":["
    "{\"type\":\"comet\",\"name\":\"Comet\",\"category\":\"Fontes\",\"builtin\":true,"
    "\"supportedResources\":[\"stream\",\"meta\",\"catalog\",\"subtitles\"],\"supportedServices\":[\"TorBox\"],"
    "\"options\":[{\"id\":\"mediaTypes\",\"options\":[\"movie\",\"series\"]}]},"
    "{\"type\":\"peerflix\",\"name\":\"Peerflix\",\"description\":\"Torrents\",\"category\":\"fontes\",\"disabled\":true},"
    "{\"type\":\"news\",\"name\":\"Newznab\",\"category\":\"Usenet\"}]}}}", editState.statusCat));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  assert(market.groups == 2 && market.counts[0] == 3 && market.counts[1] == 2 && market.counts[2] == 1);
  capturedText[0] = 0;
  workspace();
  assert(strstr(capturedText, "Nativo") && strstr(capturedText, "No rascunho"));
  assert(strstr(capturedText, "TorBox") && strstr(capturedText, "Filme · Série"));
  assert(strstr(capturedText, "Desativado pela instância"));
  assert(subEvento(SDLK_UP) && foco == MARKET_CHIPS);
  assert(subEvento(SDLK_LEFT) && foco == MARKET_SEARCH);
  acao();
  assert(entrada == MARKET_INPUT);
  keyboardText = "to";
  marketUpdate(100);
  keyboardText = "ToRr";
  marketUpdate(240);
  marketUpdate(389);
  assert(market.visible.count == 3);
  marketUpdate(390);
  assert(market.visible.count == 1 && market.visible.rows[0] == 1);
  receber(keyboardText);
  assert(!market.pending && foco == 0);
  acao();
  assert(subModo == SUB_FONTES_MARKETPLACE && !editPendingCount() && editArrCount("presets") == 1);
  assert(subVoltar() && !market.input[0]);
  marketInput("xyz", 1000);
  marketUpdate(1150);
  assert(!market.visible.count && foco == MARKET_SEARCH);
  capturedText[0] = 0; workspace();
  assert(strstr(capturedText, "Nada com «xyz»"));
  assert(subEvento(SDLK_DOWN)); acao();
  assert(!market.query[0] && market.visible.count == 3);
  marketSelect(2, 1400);
  assert(market.visible.count == 1 && market.visible.rows[0] == 2 && market.previous.count == 3);
  assert(market.start == 1400 && market.transition);
  for (int red = 0; red < 2; red++) {
    anim_politica_reduzida = red;
    for (int step = 0; step < 3; step++) {
      capturedText[0] = 0;
      marketDraw(1400 + step * (red ? 60 : 120));
      if (step == 0) assert(strstr(capturedText, "Peerflix"));
      if (step == 2) assert(!strstr(capturedText, "Peerflix") && strstr(capturedText, "Newznab"));
    }
  }
  anim_politica_reduzida = 0;
  assert(subEvento(SDLK_DOWN)); acao();
  assert(subModo == SUB_FONTES_PRESET_DET && subIdx == 1);
  assertDraftString("presets.1.type", "news");
  subEditReset();
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES && resourceView.supported == 15 && resourceView.active == 3);
  capturedText[0] = 0; workspace();
  assert(strstr(capturedText, "Stream") && strstr(capturedText, "Meta") && strstr(capturedText, "Catalog"));
  assert(strstr(capturedText, "Subtitles") && strstr(capturedText, "Addon Catalog") && strstr(capturedText, "Não suportado"));
  foco = 5; acao();
  assert(resourceView.active == 3 && !resourceView.moving);
  foco = 2; togglePresetResources(1500);
  assert(resourceView.active == 1 && resourceView.moving == 2);
  foco = 1; togglePresetResources(1600);
  assert(resourceView.locked && resourceView.active == 1);
  assertDraftString("presets.0.options.resources.0", "stream");
  capturedText[0] = 0; workspace();
  assert(strstr(capturedText, "Pelo menos um recurso fica ligado."));
  assert(resourceShake(20, 0) > 3.99f && resourceShake(240, 0) == 0 && resourceShake(20, 1) == 0);
  foco = 3; togglePresetResources(1700);
  assert(resourceView.active == 5 && !resourceView.locked);
  assert(resourceProgress(0, 0) == 0 && resourceProgress(90, 0) > .5f && resourceProgress(180, 0) == 1);
  assert(resourceProgress(0, 1) == 0 && resourceProgress(60, 1) == .5f && resourceProgress(120, 1) == 1);
  freeStatusCat();
  snap.http[1] = 503;
  capturedText[0] = 0; workspace();
  assert(!resourceView.known && !resourceView.declared && resourceView.supported == 31 && strstr(capturedText, "suporte não confirmado"));
  foco = 5; acao();
  assertDraftString("presets.0.options.resources.2", "addon_catalog");
  assert(subVoltar() && subModo == SUB_FONTES_PRESET_DET && foco == 6);
  subEditReset(); openSub(SUB_FONTES_MARKETPLACE, 0, 0);
  capturedText[0] = 0; workspace();
  assert(strstr(capturedText, "Marketplace indisponível") && strstr(capturedText, "HTTP 503"));
  acao();
  assert(pendente && marketLoading());
  capturedText[0] = 0; workspace();
  assert(strstr(capturedText, "CARREGANDO"));
  pendente = 0;
  encerrar();
  puts("HUB-2 Marketplace HM-01..07, Recursos HR-01..04, MV-03/04 normal + reduced PASS");
}

static void r2Open(const char *draft, const char *status) {
  aioui_abrir(-1);
  mudar(FONTES);
  editState.r0Json = strdup(draft);
  assert(editState.r0Json);
  editState.r0Len = strlen(editState.r0Json);
  editState.statusCat = calloc(1, sizeof *editState.statusCat);
  assert(editState.statusCat && aio_status_catalog(status, editState.statusCat));
  phoneAvailable = 0;
  anim_politica_reduzida = 0;
  entrada = 0;
}
static void r2Close(void) {
  pendente = 0;
  encerrar();
}
static int r2Tap(PonteiroFn fn, int arg) {
  for (int i = pointerTargetCount - 1; i >= 0; i--) {
    if (pointerTargets[i].ativar != fn || pointerTargets[i].a != arg) continue;
    pointerTargets[i].ativar(arg, pointerTargets[i].b);
    return 1;
  }
  return 0;
}
static void r2Draw(void) {
  market.transition = 0;
  pointerTargetCount = 0;
  pointerScroll = NULL;
  capturedText[0] = 0;
  workspace();
}
#define R2_STATUS(list) "{\"data\":{\"settings\":{\"presets\":[" list "]}}}"
#define R2_COMET "{\"type\":\"comet\",\"name\":\"Comet\",\"category\":\"Fontes\"}"

// Devin r4908562402: a listed preset without supportedResources must not lock the resource switches.
static void testR2ResourcesWithoutMetadata(void) {
  r2Open("{\"presets\":[{\"type\":\"comet\",\"options\":{\"resources\":[\"stream\"]}},"
         "{\"type\":\"torz\",\"options\":{\"resources\":[\"stream\"]}}]}",
         R2_STATUS(R2_COMET ",{\"type\":\"torz\",\"name\":\"Torz\",\"category\":\"Fontes\",\"supportedResources\":[\"stream\",\"meta\"]}"));
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES && resourceView.supported == 31 && resourceView.known && !resourceView.declared);
  assert(resourceView.active == 1);
  foco = 2; togglePresetResources(1000);
  assert(resourceView.active == 3 && resourceView.moving == 2);
  assertDraftString("presets.0.options.resources.1", "meta");
  foco = 1; togglePresetResources(1100);
  assert(resourceView.active == 2 && !resourceView.locked);
  assertDraftString("presets.0.options.resources.0", "meta");
  subEditReset();
  openSub(SUB_FONTES_PRESET_DET, 1, 1);
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES && resourceView.known && resourceView.declared && resourceView.supported == 3);
  foco = 3; togglePresetResources(1200);
  assert(resourceView.active == 1 && !resourceView.moving);
  foco = 2; togglePresetResources(1300);
  assert(resourceView.active == 3);
  r2Close();
}

// Devin r4908562579: the manual URL action stays reachable when the loaded catalog has no custom preset.
static void testR2MarketplaceCustomUrl(void) {
  r2Open("{\"presets\":[]}", R2_STATUS(R2_COMET));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  r2Draw();
  assert(strstr(capturedText, "Comet") && strstr(capturedText, "Add-on personalizado (URL)"));
  assert(subEvento(SDLK_DOWN));
  int custom = foco;
  assert(custom != 0);
  r2Draw();
  assert(strstr(capturedText, "Cole pelo celular"));
  entrada = 0;
  assert(subEvento(SDLK_DOWN) && foco == custom);
  assert(subEvento(SDLK_UP) && foco == 0);
  assert(subEvento(SDLK_DOWN) && foco == custom);
  acao();
  assert(entrada == 25 && subModo == SUB_FONTES_MARKETPLACE);
  entrada = 0;
  r2Draw();
  assert(r2Tap(click, custom));
  assert(entrada == 25);
  r2Close();

  r2Open("{\"presets\":[]}", R2_STATUS(R2_COMET));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  marketInput("zzz", 1000);
  marketUpdate(1150);
  assert(!market.visible.count && foco == MARKET_SEARCH);
  r2Draw();
  assert(strstr(capturedText, "Add-on personalizado (URL)"));
  assert(subEvento(SDLK_DOWN) && foco == 0);
  assert(subEvento(SDLK_DOWN));
  acao();
  assert(entrada == 25 && !strcmp(market.input, "zzz"));
  r2Close();

  r2Open("{\"presets\":[]}", R2_STATUS(R2_COMET ",{\"type\":\"custom\",\"name\":\"Custom\",\"category\":\"Fontes\",\"disabled\":true}"));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  r2Draw();
  assert(strstr(capturedText, "Comet") && !strstr(capturedText, "Add-on personalizado (URL)"));
  assert(subEvento(SDLK_DOWN) && foco == 1);
  assert(subEvento(SDLK_DOWN) && foco == 1);
  r2Close();
}

// Devin r4908562687: resetting Media Types to All ([]) must keep all three media types ticked.
static void testR2MediaResetToAll(void) {
  r2Open("{\"presets\":[{\"type\":\"comet\",\"options\":{\"mediaTypes\":[\"anime\"],\"resources\":[\"stream\"]}}]}",
         R2_STATUS("{\"type\":\"comet\",\"name\":\"Comet\",\"category\":\"Fontes\",\"supportedResources\":[\"stream\",\"meta\"]}"));
  assert(editSetRawPath("presets.0.options.mediaTypes", "[]"));
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES && resourceView.media == 7);
  foco = 8; togglePresetResources(1000);
  assert(editArrCount("presets.0.options.mediaTypes") == 2);
  assertDraftString("presets.0.options.mediaTypes.0", "movie");
  assertDraftString("presets.0.options.mediaTypes.1", "series");
  subEditReset();
  assert(editSetRawPath("presets.0.options.mediaTypes", "[\"future\"]"));
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES && resourceView.media == 0);
  subEditReset();
  assert(editSetRawPath("presets.0.options.mediaTypes", "[\"movie\"]"));
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  foco = 6; acao();
  assert(resourceView.media == 1);
  r2Close();
}

// Devin r4908562745: the overflow arrows of the category dock are pointer targets.
static void testR2MarketplaceChipPointer(void) {
  r2Open("{\"presets\":[]}", R2_STATUS(R2_COMET ",{\"type\":\"torbox\",\"name\":\"TorBox\",\"category\":\"Debrid\"},"
                                       "{\"type\":\"news\",\"name\":\"Newznab\",\"category\":\"Usenet\"}"));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  assert(market.groups == 3 && market.selected == 0);
  r2Draw();
  assert(pointerTapAt(913, 298));
  assert(market.selected == 3);
  r2Draw();
  assert(strstr(capturedText, "Newznab"));
  assert(pointerTapAt(223, 298));
  assert(market.selected == 1);
  r2Draw();
  assert(r2Tap(marketChipClick, 0) && market.selected == 0);
  r2Draw();
  assert(pointerTapAt(913, 298) && market.selected == 3);
  r2Draw();
  assert(pointerTapAt(223, 298) && market.selected == 1);
  r2Draw();
  assert(r2Tap(marketChipClick, 2) && market.selected == 2);
  r2Draw();
  assert(r2Tap(marketChipClick, MARKET_SEARCH));
  assert(entrada == MARKET_INPUT);
  entrada = 0;
  market.editing = 0;
  foco = MARKET_CHIPS;
  market.selected = 0;
  assert(subEvento(SDLK_RIGHT) && market.selected == 1 && foco == MARKET_CHIPS);
  assert(subEvento(SDLK_RIGHT) && subEvento(SDLK_RIGHT) && market.selected == 3);
  assert(subEvento(SDLK_LEFT) && market.selected == 2);
  r2Close();
}


static void r3Wheel(float delta) {
  assert(pointerScroll);
  PonteiroRolagem start = {PONT_ROL_INICIO, 1, 0, 0, 500, 500};
  PonteiroRolagem move = {PONT_ROL_MOVER, 1, delta, 0, 500, 500};
  PonteiroRolagem release = {PONT_ROL_SOLTAR, 1, 0, 0, 500, 500};
  PonteiroRolagem end = {PONT_ROL_FIM, 1, 0, 0, 500, 500};
  if (!pointerScroll(&start)) return;
  pointerScroll(&move);
  pointerScroll(&release);
  pointerScroll(&end);
}
#define R3_PRESETS R2_COMET ",{\"type\":\"p2\",\"name\":\"Preset2\",\"category\":\"Fontes\"}," \
  "{\"type\":\"p3\",\"name\":\"Preset3\",\"category\":\"Fontes\"},{\"type\":\"p4\",\"name\":\"Preset4\",\"category\":\"Fontes\"}," \
  "{\"type\":\"p5\",\"name\":\"Preset5\",\"category\":\"Fontes\"},{\"type\":\"p6\",\"name\":\"Preset6\",\"category\":\"Fontes\"}," \
  "{\"type\":\"p7\",\"name\":\"Preset7\",\"category\":\"Fontes\"},{\"type\":\"p8\",\"name\":\"Preset8\",\"category\":\"Fontes\"}"

// Devin r4910832611: pointer wheel must reach the manual URL action below a full first window.
static void testR3MarketplaceWheelCustomUrl(void) {
  r2Open("{\"presets\":[]}", R2_STATUS(R3_PRESETS));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  assert(market.visible.count == 8);
  r2Draw();
  assert(strstr(capturedText, "Comet") && !strstr(capturedText, "Add-on personalizado (URL)"));
  assert(pointerScroll);
  for (int i = 0; i < 40 && foco != MARKET_CUSTOM; i++) { r3Wheel(-60); r2Draw(); }
  assert(foco == MARKET_CUSTOM);
  assert(strstr(capturedText, "Add-on personalizado (URL)") && strstr(capturedText, "Preset8"));
  assert(r2Tap(click, MARKET_CUSTOM));
  assert(entrada == 25 && subModo == SUB_FONTES_MARKETPLACE);
  entrada = 0;
  r3Wheel(-60); r2Draw();
  assert(foco == MARKET_CUSTOM);
  for (int i = 0; i < 40 && foco != 0; i++) { r3Wheel(60); r2Draw(); }
  assert(foco == 0 && market.first == 0);
  r3Wheel(60); r2Draw();
  assert(foco == 0 && market.first == 0 && strstr(capturedText, "Comet") && !strstr(capturedText, "Add-on personalizado (URL)"));
  r2Close();
}

// Devin r4910832886: a listed preset without supportedResources keeps the draft review reachable.
static void r3OpenListedWithoutMetadata(void) {
  r2Open("{\"presets\":[{\"type\":\"comet\",\"options\":{\"resources\":[\"stream\"]}}]}", R2_STATUS(R2_COMET));
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES && resourceView.supported == 31);
  foco = 2; togglePresetResources(1000);
  assert(resourceView.active == 3 && editPendingCount() == 1);
  capturedText[0] = 0; pointerTargetCount = 0; workspace();
}
static void testR3ResourcesDraftReview(void) {
  r3OpenListedWithoutMetadata();
  unsigned before = geracao;
  assert(strstr(capturedText, "suporte não confirmado") && strstr(capturedText, "Revisar e aplicar"));
  assert(!strstr(capturedText, "Tentar novamente") && !strstr(capturedText, "Suporte aos recursos não confirmado"));
  assert(r2Tap(resourceReview, 0) && pagina == REVISAR && geracao == before);
  r2Close();
  r3OpenListedWithoutMetadata();
  before = geracao;
  assert(subEvento(SDLK_RIGHT));
  assert(pagina == REVISAR && geracao == before);
  r2Close();
}

static int r2Selected(int index) {
  const char *only = getenv("HUB2_R2_CASE");
  return !only || atoi(only) == index;
}

// Gemini 4 Neon P1-1: replays src/ponteiro.c wheel delivery (INICIO per notch, then 16 ms inertia frames).
typedef struct { float velocity; int active; } R4Inertia;
static void r4Notch(R4Inertia *inertia, float units, int direction) {
  PonteiroRolagem start = {PONT_ROL_INICIO, 1, 0, 0, 500, 500};
  assert(pointerScroll);
  inertia->active = 0;
  if (!pointerScroll(&start)) return;
  inertia->velocity = direction * 36 * units / 100;
  inertia->active = 1;
}
static void r4Inertia(R4Inertia *inertia, int ms) {
  for (int elapsed = 0; elapsed < ms && inertia->active; elapsed += 16) {
    float delta = inertia->velocity * 16;
    inertia->velocity *= expf(-16 / 100.0f);
    PonteiroRolagem frame = {PONT_ROL_INERCIA, 1, delta, inertia->velocity, 500, 500};
    if (!pointerScroll(&frame) || fabsf(inertia->velocity) < 0.06f) inertia->active = 0;
  }
}
static void r4PixelWheel(float units, int direction) {
  PonteiroRolagem start = {PONT_ROL_INICIO, 1, 0, 0, 500, 500};
  PonteiroRolagem move = {PONT_ROL_MOVER, 1, direction * 12 * units, 0, 500, 500};
  PonteiroRolagem release = {PONT_ROL_SOLTAR, 1, 0, 0, 500, 500};
  PonteiroRolagem end = {PONT_ROL_FIM, 1, 0, 0, 500, 500};
  assert(pointerScroll);
  if (!pointerScroll(&start)) return;
  pointerScroll(&move);
  pointerScroll(&release);
  pointerScroll(&end);
}
static void r4OpenMarket(void) {
  r2Open("{\"presets\":[]}", R2_STATUS(R3_PRESETS));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  assert(market.visible.count == 8);
  r2Draw();
}
static void r4WheelRound(float units, int notches, int gapMs) {
  R4Inertia inertia = {0, 0};
  r4OpenMarket();
  for (int i = 0; i < notches && foco != MARKET_CUSTOM; i++) {
    r4Notch(&inertia, units, -1);
    r4Inertia(&inertia, gapMs);
    r2Draw();
    if (i == 1) assert(foco >= 1);
  }
  assert(foco == MARKET_CUSTOM);
  assert(strstr(capturedText, "Add-on personalizado (URL)") && strstr(capturedText, "Preset8"));
  for (int i = 0; i < notches && foco != 0; i++) {
    r4Notch(&inertia, units, 1);
    r4Inertia(&inertia, gapMs);
    r2Draw();
  }
  assert(foco == 0 && market.first == 0);
  r4Notch(&inertia, units, 1);
  r4Inertia(&inertia, 400);
  r2Draw();
  assert(foco == 0 && market.first == 0 && !strstr(capturedText, "Add-on personalizado (URL)"));
  r2Close();
}
// Gemini 4 Neon P1-1: one real mouse notch at 1920x1080, 2560x1440 and 1280x800 (slow and fast) must move the list.
static void testR4MarketplaceRealWheel(void) {
  r4WheelRound(1.0f, 20, 400);
  r4WheelRound(0.75f, 20, 400);
  r4WheelRound(1.5f, 20, 400);
  r4WheelRound(1.5f, 20, 80);
  r4WheelRound(1.0f, 20, 80);
}
// Gemini 4 Neon P1-1: unphased pixel wheel events of -12 px accumulate across INICIO.
static void testR4MarketplacePixelWheel(void) {
  R4Inertia inertia = {0, 0};
  r4OpenMarket();
  r4PixelWheel(1.0f, -1); r4PixelWheel(1.0f, -1);
  r2Draw();
  assert(foco == 1);
  for (int i = 0; i < 50 && foco != MARKET_CUSTOM; i++) { r4PixelWheel(1.0f, -1); r2Draw(); }
  assert(foco == MARKET_CUSTOM);
  r4PixelWheel(1.0f, 1); r4PixelWheel(1.0f, 1);
  r2Draw();
  assert(foco == 7);
  for (int i = 0; i < 100 && foco != 0; i++) { r4PixelWheel(1.0f, 1); r2Draw(); }
  assert(foco == 0 && market.first == 0);
  r4PixelWheel(1.0f, 1); r4PixelWheel(1.0f, 1);
  r2Draw();
  assert(foco == 0 && market.first == 0);
  r4Notch(&inertia, 1.0f, -1);
  r4Inertia(&inertia, 400);
  r4Notch(&inertia, 1.0f, 1);
  r4Inertia(&inertia, 400);
  r2Draw();
  assert(foco == 0);
  r2Close();
}
// Gemini 4 Neon P2-1: the category counter never exceeds the row total while the manual URL is focused.
static void testR4MarketplaceCounter(void) {
  r4OpenMarket();
  assert(r2Tap(marketChipClick, 1) && market.selected == 1 && market.visible.count == 8);
  r2Draw();
  assert(strstr(capturedText, "6 de 8"));
  foco = 6; r2Draw();
  assert(strstr(capturedText, "7 de 8"));
  foco = MARKET_CUSTOM; r2Draw();
  assert(strstr(capturedText, "8 de 8") && !strstr(capturedText, "9 de 8"));
  r2Close();
  r2Open("{\"presets\":[]}", R2_STATUS(R2_COMET ",{\"type\":\"p2\",\"name\":\"Preset2\",\"category\":\"Fontes\"},"
    "{\"type\":\"p3\",\"name\":\"Preset3\",\"category\":\"Fontes\"},{\"type\":\"p4\",\"name\":\"Preset4\",\"category\":\"Fontes\"},"
    "{\"type\":\"p5\",\"name\":\"Preset5\",\"category\":\"Fontes\"},{\"type\":\"p6\",\"name\":\"Preset6\",\"category\":\"Fontes\"},"
    "{\"type\":\"p7\",\"name\":\"Preset7\",\"category\":\"Fontes\"}"));
  openSub(SUB_FONTES_MARKETPLACE, 0, 4);
  assert(market.visible.count == 7);
  r2Draw();
  assert(r2Tap(marketChipClick, 1) && market.selected == 1);
  r2Draw();
  assert(strstr(capturedText, "6 de 7"));
  foco = MARKET_CUSTOM; r2Draw();
  assert(strstr(capturedText, "7 de 7") && !strstr(capturedText, "8 de 7"));
  r2Close();
}

static void testHubR2Review(void) {
  if (r2Selected(1)) testR2ResourcesWithoutMetadata();
  if (r2Selected(2)) testR2MarketplaceCustomUrl();
  if (r2Selected(3)) testR2MediaResetToAll();
  if (r2Selected(4)) testR2MarketplaceChipPointer();
  if (r2Selected(5)) testR3MarketplaceWheelCustomUrl();
  if (r2Selected(6)) testR3ResourcesDraftReview();
  if (r2Selected(7)) testR4MarketplaceRealWheel();
  if (r2Selected(8)) testR4MarketplacePixelWheel();
  if (r2Selected(9)) testR4MarketplaceCounter();
  puts("HUB-2 R2/R3 review fixes (recursos sem metadado, URL manual, midia All, setas de categoria, roda do mouse, revisao de rascunho) PASS");
}

static void testHubStatusAndPhoneEditors(void) {
  {
    AioStatusCatalog *legacyLimits = calloc(1, sizeof *legacyLimits);
    AioStatusCatalog *settingsLimits = calloc(1, sizeof *settingsLimits);
    char limitText[192] = "";
    assert(legacyLimits && settingsLimits);
    legacyLimits->maxAddons = 25;
    legacyLimits->maxCatalogs = 40;
    legacyLimits->maxFilters = 120;
    legacyLimits->maxMergedCatalogSources = -1;
    aioStatusLimitsText(legacyLimits, limitText, sizeof limitText);
    assert(strstr(limitText, "add-ons:25"));

    settingsLimits->maxAddons = 25;
    settingsLimits->maxMergedCatalogSources = 7;
    settingsLimits->maxCatalogs = settingsLimits->maxFilters = -1;
    limitText[0] = 0;
    aioStatusLimitsText(settingsLimits, limitText, sizeof limitText);
    assert(strstr(limitText, "Add-ons:25") && strstr(limitText, "Fontes mescladas:7"));
    free(legacyLimits);
    free(settingsLimits);
  }
  static const char *const ids[] = {
    "realdebrid", "alldebrid", "torbox", "premiumize", "debridlink", "easynews", "pikpak", "offcloud",
    "easydebrid", "putio", "seedr", "debrider", "nzbdav", "altmount", "stremthru_newz", "stremio_nntp"
  };
  static const char *const firstCred[] = {
    "apiKey", "apiKey", "apiKey", "apiKey", "apiKey", "username", "email", "apiKey",
    "apiKey", "clientId", "encodedToken", "apiKey", "url", "url", "url", "servers"
  };
  aioui_abrir(-1);
  mudar(FONTES);
  editState.r0Json = strdup("{}");
  assert(editState.r0Json);
  editState.r0Len = strlen(editState.r0Json);
  assert(serviceAddCount() == 16);
  for (int i = 0; i < serviceAddCount(); i++) {
    subEditReset();
    openSub(SUB_FONTES_SERVICO_ADD, 0, 0);
    foco = i; acao();
    assert(subModo == SUB_FONTES_SERVICO_DET && subIdx == i);
    char path[96];
    snprintf(path, sizeof path, "services.%d.id", i);
    assertDraftString(path, ids[i]);
    foco = 4; acao();
    snprintf(path, sizeof path, "services.%d.credentials.%s", i, firstCred[i]);
    if (i == 15) {
      assert(!entrada && mensagem[0]);
      assert(!editPathExists(path));
    } else {
      assert(entrada == 20 && keyboardMasked && keyboardType == TECLADO_TIPO_SENHA);
      keyboardText = "synthetic-tv-value"; keyboardResult = TECLADO_PRONTO;
      aioui_atualizar(0, SDL_GetTicks());
      assertDraftString(path, "synthetic-tv-value");
    }
  }
  phoneAvailable = 1;
  foco = 4; acao();
  assert(!entrada && mensagem[0]);
  snprintf(subInputPath, sizeof subInputPath, "services.15.credentials.servers");
  entrada = 30; subInputKind = 20;
  subReceber("synthetic-nntp-value");
  assert(!editPathExists("services.15.credentials.servers"));
  subEditReset();

  subEditReset();
  openSub(SUB_FONTES_POSTERS, 0, 0);
  foco = 1; acao(); submitPhoneText(21, "synthetic-rpdb");
  foco = 2; acao(); submitPhoneText(21, "synthetic-top-poster");
  assertDraftString("rpdbApiKey", "synthetic-rpdb");
  assertDraftString("topPosterApiKey", "synthetic-top-poster");
  subEditReset();
  openSub(SUB_FILTROS_PROXY, 0, 0);
  foco = 2; acao(); submitPhoneText(21, "https://proxy.invalid/private");
  foco = 3; acao(); submitPhoneText(21, "synthetic-proxy");
  subEditReset();
  openSub(SUB_AV_PROXY, 0, 0);
  foco = 3; acao(); submitPhoneText(21, "https://public-proxy.invalid/private");
  assertDraftString("proxy.url", "https://proxy.invalid/private");
  assertDraftString("proxy.credentials", "synthetic-proxy");
  assertDraftString("proxy.publicUrl", "https://public-proxy.invalid/private");

  subEditReset();
  openSub(SUB_FONTES_MARKETPLACE, 0, 0);
  assert(nConteudo() == 3);
  foco = 1; acao(); submitPhoneText(25, "https://custom.invalid/manifest.json?token=synthetic");
  assertDraftString("presets.0.type", "custom");
  assertDraftString("presets.0.options.url", "https://custom.invalid/manifest.json?token=synthetic");
  assertDraftString("presets.0.options.manifestUrl", "https://custom.invalid/manifest.json?token=synthetic");
  assert(!editPathExists("presets.0.options.resources"));

  subEditReset();
  foco = 6; acao();
  assert(entrada == 30);
  phoneDraws = 0; secoes(); assert(phoneDraws == 1);
  submitPhoneText(25, "https://shortcut.invalid/manifest.json");
  assertDraftString("presets.1.options.url", "https://shortcut.invalid/manifest.json");
  assert(!editPathExists("presets.1.options.resources"));
  {
    AioMarketplacePreset emptyCustom = {0};
    snprintf(emptyCustom.type, sizeof emptyCustom.type, "custom");
    char customJson[512];
    assert(buildPresetAddJson(&emptyCustom, "custom", "Custom", "https://empty.invalid/manifest.json", customJson, sizeof customJson));
    assert(strstr(customJson, "\"manifestUrl\":\"https://empty.invalid/manifest.json\""));
    assert(!strstr(customJson, "\"resources\""));
  }

  editState.statusCat = calloc(1, sizeof *editState.statusCat);
  assert(editState.statusCat);
  const char *presetCatalogStatus =
    "{\"presets\":[{\"type\":\"aiometadata\",\"supportedResources\":[\"catalog\",\"meta\",\"subtitles\",\"addon_catalog\"],"
    "\"options\":[{\"id\":\"server\",\"type\":\"url\"},{\"id\":\"apiKey\",\"type\":\"string\"},"
    "{\"id\":\"pin\",\"type\":\"password\"},{\"id\":\"private\",\"type\":\"string\",\"secret\":true},"
    "{\"id\":\"mode\",\"type\":\"select\",\"options\":[\"c0\",\"c1\",\"c2\",\"c3\",\"c4\",\"c5\",\"c6\",\"c7\","
    "\"c8\",\"c9\",\"c10\",\"c11\",\"c12\",\"c13\",\"c14\",\"c15\",\"c16\",\"c17\",\"c18\",\"c19\","
    "\"c20\",\"c21\",\"c22\",\"c23\",\"c24\",\"c25\",\"c26\",\"c27\",\"c28\",\"c29\",\"c30\",\"c31\"]},"
    "{\"id\":\"resources\",\"type\":\"multi-select\",\"options\":[\"catalog\",\"meta\",\"subtitles\",\"addon_catalog\"]},"
    "{\"id\":\"mediaTypes\",\"type\":\"multi-select\",\"options\":[\"movie\",\"series\",\"anime\"]},"
    "{\"id\":\"tags\",\"type\":\"multi-select\",\"options\":[\"alpha\",\"beta\"]},"
    "{\"id\":\"catalogs\",\"name\":\"Streaming Catalogs\",\"type\":\"multi-select\","
    "\"default\":[\"movie\",\"series\"],\"options\":[\"movie\",\"series\"]}]},"
    "{\"type\":\"custom\",\"supportedResources\":[\"subtitles\"]}]}";
  assert(aio_status_catalog(presetCatalogStatus, editState.statusCat));
  int catalogsOption = -1;
  for (int i = 0; i < editState.statusCat->presets[0].nOptions; i++)
    if (!strcmp(editState.statusCat->presets[0].options[i].id, "catalogs")) catalogsOption = i;
  assert(catalogsOption >= 0 && editState.statusCat->presets[0].options[catalogsOption].hasDefault);
  assert(!strcmp(editState.statusCat->presets[0].options[catalogsOption].defaultJson, "[\"movie\",\"series\"]"));
  char presetDefaults[2048];
  assert(buildPresetAddJson(&editState.statusCat->presets[0], "aiometadata", "AIOMetadata", NULL,
                            presetDefaults, sizeof presetDefaults));
  assert(strstr(presetDefaults, "\"catalogs\":[\"movie\",\"series\"]"));
  editState.statusCat->proxyForcedFields = AIO_PROXY_FIELD_ENABLED;
  editState.statusCat->proxyForced = 0;
  assert(!guardProxyWritable("proxy.enabled") && guardProxyWritable("proxy.url"));
  editState.statusCat->proxyForcedFields = AIO_PROXY_FIELD_URL;
  assert(guardProxyWritable("proxy.enabled") && !guardProxyWritable("proxy.url"));
  editState.statusCat->proxyForcedFields = 0;
  assert(aio_status_catalog(
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"enabled\":null,\"id\":null,\"url\":null,"
    "\"publicUrl\":null,\"publicIp\":null,\"credentials\":null,\"disableProxiedAddons\":false,\"proxiedServices\":null}}}}}",
    editState.statusCat));
  assert(editState.statusCat->proxyForcedFields == 0 && guardProxyWritable("proxy.enabled") && guardProxyWritable("proxy.url"));
  openSub(SUB_AV_PROXY, 0, 0);
  foco = 2; acao(); submitPhoneText(21, "https://null-status-proxy.invalid");
  assertDraftString("proxy.url", "https://null-status-proxy.invalid");
  subEditReset();
  assert(aio_status_catalog(
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"disableProxiedAddons\":true}}}}}",
    editState.statusCat));
  assert(editState.statusCat->proxyForcedFields == AIO_PROXY_FIELD_PROXIED_ADDONS);
  openSub(SUB_AV_PROXY, 0, 0);
  foco = 7; acao();
  assert(subModo == SUB_AV_PROXY);
  subEditReset();
  assert(aio_status_catalog(
    "{\"data\":{\"settings\":{\"forced\":{\"proxy\":{\"disableProxiedAddons\":false}}}}}",
    editState.statusCat));
  assert(editState.statusCat->proxyForcedFields == 0);
  openSub(SUB_AV_PROXY, 0, 0);
  foco = 7; acao();
  assert(subModo == SUB_AV_SYNC_LIST && subGrupo == 101);
  subEditReset();
  assert(aio_status_catalog(presetCatalogStatus, editState.statusCat));
  openSub(SUB_FONTES_MARKETPLACE, 0, 0);
  assert(nConteudo() == 4);
  foco = 1; acao(); submitPhoneText(25, "https://listed.invalid/manifest.json");
  assertDraftString("presets.2.options.resources.0", "subtitles");
  foco = 0; acao();
  assert(subModo == SUB_FONTES_PRESET_DET && subIdx == 3);
  assertDraftString("presets.3.options.resources.0", "catalog");
  assertDraftString("presets.3.options.resources.1", "meta");
  assertDraftString("presets.3.options.resources.2", "subtitles");
  assertDraftString("presets.3.options.resources.3", "addon_catalog");
  assert(editSetRawPath("presets.3.options.resources",
    "[\"meta\",\"future,resource-with-a-name-over-thirty-two-characters\",{\"future\":true}]"));
  foco = 6; acao();
  assert(subModo == SUB_PRESET_RESOURCES);
  foco = 3; acao();
  assert(subVoltar() && foco == 6 && subIdx == 3);
  assertDraftString("presets.3.options.resources.0", "meta");
  assertDraftString("presets.3.options.resources.1", "catalog");
  assertDraftString("presets.3.options.resources.2", "future,resource-with-a-name-over-thirty-two-characters");
  assert(editReadBool("presets.3.options.resources.3.future", 0));
  foco = 8; acao();
  assert(!strcmp(subInputStrVal, "string"));
  submitPhoneText(26, "https://preset.invalid/synthetic-url");
  assert(!subInputStrVal[0]);
  foco = 9; acao(); submitPhoneText(26, "synthetic-api-key");
  foco = 10; acao(); submitPhoneText(26, "synthetic-pin");
  foco = 11; acao(); submitPhoneText(26, "synthetic-secret");
  assertDraftString("presets.3.options.server", "https://preset.invalid/synthetic-url");
  assertDraftString("presets.3.options.apiKey", "synthetic-api-key");
  assertDraftString("presets.3.options.pin", "synthetic-pin");
  assertDraftString("presets.3.options.private", "synthetic-secret");
  assert(editSetStrPath("presets.3.options.mode", "c30"));
  foco = 12; acao();
  assertDraftString("presets.3.options.mode", "c31");
  foco = 13; acao();
  assert(subModo == SUB_PRESET_RESOURCES);
  foco = 4; acao();
  foco = 3; acao();
  foco = 2; acao();
  assert(subVoltar() && foco == 13 && subIdx == 3);
  assertDraftString("presets.3.options.resources.0", "subtitles");
  assertDraftString("presets.3.options.resources.1", "future,resource-with-a-name-over-thirty-two-characters");
  assert(editReadBool("presets.3.options.resources.2.future", 0));
  foco = 14; acao();
  assertDraftString("presets.3.options.mediaTypes.0", "movie");
  assert(editSetRawPath("presets.3.options.tags", "[\"alpha\",\"futureTag\"]"));
  mensagem[0] = 0;
  foco = 15; acao();
  assert(mensagem[0] != 0);
  assertDraftString("presets.3.options.tags.0", "alpha");
  assertDraftString("presets.3.options.tags.1", "futureTag");
  capturedText[0] = 0; secoes();
  assert(!strstr(capturedText, "synthetic"));
  scrollFoco = foco;
  capturedText[0] = 0; secoes();
  assert(!strstr(capturedText, "synthetic"));
  assert(strstr(capturedText, "alpha,futureTag"));
  foco = 11; acao();
  celb_fechar_dono(CELB_TECLADO);
  aioui_atualizar(0, SDL_GetTicks());
  assert(!entrada && !subInputKind && subModo == SUB_FONTES_PRESET_DET);
  int customIndex = findStatusPreset("custom");
  assert(customIndex >= 0);
  editState.statusCat->presets[customIndex].disabled = 1;
  assert(!buildPresetAddJson(&editState.statusCat->presets[customIndex], "custom", "Custom",
                             "https://disabled.invalid/manifest.json", presetDefaults, sizeof presetDefaults));
  int presetCountBeforeDisabled = editArrCount("presets");
  subEditReset(); openSub(SUB_FONTES_MARKETPLACE, 0, 0);
  foco = customIndex; acao();
  assert(!entrada && mensagem[0]);
  foco = editState.statusCat->nPresets; acao();
  assert(!entrada && mensagem[0]);
  snprintf(subInputPath, sizeof subInputPath, "presets");
  entrada = 30; subInputKind = 25;
  subReceber("https://disabled.invalid/manifest.json");
  assert(editArrCount("presets") == presetCountBeforeDisabled);
  subEditReset();
  phoneAvailable = 0;
  encerrar();
  puts("aiostreams UI: fallback services, Marketplace resources and phone input kinds 20/21/25/26 passed");
}

static void assertNoUsenetTestSecrets(const char *s) {
  if (!s) return;
  static const char *const kSecrets[] = {
    "SECRETTOKEN", "nzb.secret.internal", "RD_SECRET_KEY_99",
    "TB_SECRET_API_KEY", "NZBDAV_SECRET_99", "dav.secret.invalid",
    "EMB_NZB_SECRET", "EMB_TB_SECRET", "EMB_AM_SECRET", "emb-nzbdav.secret.invalid",
    "SYNTH_AUTH_987", "SYNTH_USER_654", "ep.secret.invalid"
  };
  for (size_t i = 0; i < sizeof kSecrets / sizeof *kSecrets; i++) {
    assert(!strstr(s, kSecrets[i]));
  }
}

static void assertNoUsenetDiagSecrets(const AioUsenetDiag *d) {
  assert(d);
  assertNoUsenetTestSecrets(d->indexers);
  assertNoUsenetTestSecrets(d->bridges);
  assertNoUsenetTestSecrets(d->summary);
}

static void assertNoSnapshotUsenetSecrets(void) {
  assertNoUsenetDiagSecrets(&snap.usenet);
  assertNoUsenetDiagSecrets(&editState.cachedUsenetDiag);
  for (int i = 0; i < snap.detalhes; i++) assertNoUsenetTestSecrets(snap.detalhe[i].valor);
  for (int i = 0; i < secN; i++) {
    assertNoUsenetTestSecrets(secItem[i].nome);
    assertNoUsenetTestSecrets(secItem[i].val);
    assertNoUsenetTestSecrets(secItem[i].sub);
  }
  assertNoUsenetTestSecrets(capturedText);
  assertNoUsenetTestSecrets(mensagem);
  if (editState.healthResult) {
    assertNoUsenetDiagSecrets(&editState.healthResult->usenet);
    for (int i = 0; i < editState.healthResult->count; i++) {
      assertNoUsenetTestSecrets(editState.healthResult->items[i].name);
      assertNoUsenetTestSecrets(editState.healthResult->items[i].message);
    }
  }
}

static void encodeBase64Url(const char *rawStr, char *encoded, size_t cap) {
  const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  const unsigned char *raw = (const unsigned char *)rawStr;
  size_t len = strlen(rawStr), at = 0;
  assert(cap > ((len + 2) / 3) * 4);
  for (size_t i = 0; i < len; i += 3) {
    unsigned a = raw[i], b = i + 1 < len ? raw[i + 1] : 0, c = i + 2 < len ? raw[i + 2] : 0;
    encoded[at++] = alphabet[a >> 2];
    encoded[at++] = alphabet[((a & 3) << 4) | (b >> 4)];
    if (i + 1 < len) encoded[at++] = alphabet[((b & 15) << 2) | (c >> 6)];
    if (i + 2 < len) encoded[at++] = alphabet[c & 63];
  }
  encoded[at] = 0;
}

static void testUsenetHealthCheck(void) {
  activeProfile = 1;
  mockForce429 = 0;
  mockConflictMode = 0;
  configDenied = 0;
  mockDisableSessions = 0;
  mockSearchDenied = 0;
  mockCookie[0] = 0;
  mockAddonsN = 0;
  assert(addons_adicionar("AIO Usenet", "https://usenet.example.invalid/stremio/u-usenet/c2FtcGxl"));

  /* Case A: Usenet newznab with secret URL, NO bridge, healthChecks present */
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"healthChecks\":{\"enabled\":true,\"interval\":300,\"threshold\":3},"
    "\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"RD_SECRET_KEY_99\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"instanceId\":\"n1\",\"enabled\":true,"
    "\"options\":{\"name\":\"Indexer\",\"newznabUrl\":\"https://user:SECRETTOKEN@nzb.secret.internal/api?apikey=SECRETTOKEN\"}}"
    "]}}}");
  int htBefore = mockHealthTests;
  aioui_abrir(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE);

  mudar(FONTES);
  capturedText[0] = 0; secoes();
  int usenetRowId = -1;
  for (int i = 0; i < secN; i++) {
    assertNoUsenetTestSecrets(secItem[i].nome);
    assertNoUsenetTestSecrets(secItem[i].sub);
    if (!strcmp(secItem[i].nome, i18n("Usenet"))) {
      assert(secItem[i].ponto == 2);
      assert(!strcmp(secItem[i].val, i18n("Falha")));
      assert(strstr(secItem[i].sub, "!bridge") != NULL);
      usenetRowId = secItem[i].id;
    }
  }
  assert(usenetRowId >= 0);
  assertNoUsenetTestSecrets(capturedText);
  foco = usenetRowId; acao();
  assert(strstr(mensagem, "!bridge") != NULL);
  assertNoUsenetTestSecrets(mensagem);

  mudar(AVANCADO);
  foco = 3; acao(); assert(subModo == SUB_AV_VARIANTS);
  foco = 7; acao();
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(subModo == SUB_SAUDE_TESTE && mockHealthTests == htBefore + 1);
  assert(editState.healthResult && editState.healthResult->usenet.status == AIO_USENET_NO_BRIDGE);
  assert(editState.healthResult->count == 2 && editState.healthResult->passed == 1 && editState.healthResult->failed == 1);
  capturedText[0] = 0; secoes();
  int foundUsenetItem = 0;
  for (int i = 0; i < secN; i++) {
    assertNoUsenetTestSecrets(secItem[i].nome);
    assertNoUsenetTestSecrets(secItem[i].sub);
    assert(!strstr(secItem[i].sub, "-1 ms"));
    if (!strcmp(secItem[i].nome, "Usenet (TV)")) {
      foundUsenetItem = 1;
      assert(secItem[i].ponto == 2 && strstr(secItem[i].sub, "!bridge") != NULL);
    }
  }
  assert(foundUsenetItem);
  assertNoUsenetTestSecrets(capturedText);
  assert(strstr(capturedText, "!bridge") != NULL);

  /* Case B: Fallback when healthChecks is absent in userData, newznab without bridge */
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"RD_SECRET_KEY_99\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"instanceId\":\"n2\",\"enabled\":true,"
    "\"options\":{\"newznabUrl\":\"https://user:SECRETTOKEN@nzb.secret.internal/api\"}}"
    "]}}}");
  htBefore = mockHealthTests;
  aioui_abrir(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE);
  mudar(AVANCADO);
  foco = 3; acao(); assert(subModo == SUB_AV_VARIANTS);
  foco = 7; acao();
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(subModo == SUB_SAUDE_TESTE && mockHealthTests == htBefore);
  assert(editState.healthResult && editState.healthResult->ok == 1);
  assert(editState.healthResult->count == 1 && editState.healthResult->failed == 1);
  assert(editState.healthResult->usenet.status == AIO_USENET_NO_BRIDGE);
  assert(!strstr(mensagem, "HTTP"));
  capturedText[0] = 0; secoes();
  foundUsenetItem = 0;
  for (int i = 0; i < secN; i++) {
    assertNoUsenetTestSecrets(secItem[i].nome);
    assertNoUsenetTestSecrets(secItem[i].sub);
    assert(!strstr(secItem[i].sub, "-1 ms"));
    if (!strcmp(secItem[i].nome, "Usenet (TV)") && secItem[i].ponto == 2) foundUsenetItem = 1;
  }
  assert(foundUsenetItem);
  assertNoUsenetTestSecrets(capturedText);

  /* Case C1: Finding #1 - TorBox enabled with apiKey, NO Pro proof -> UNCERTAIN (not TorBox Pro) */
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"healthChecks\":{\"enabled\":true,\"interval\":300,\"threshold\":3},"
    "\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"TB_SECRET_API_KEY\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"instanceId\":\"n3\",\"enabled\":true}]"
    "}}}");
  htBefore = mockHealthTests;
  aioui_abrir(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.cachedUsenetDiag.status == AIO_USENET_UNCERTAIN);
  mudar(FONTES);
  capturedText[0] = 0; secoes();
  int uncRowFound = 0;
  for (int i = 0; i < secN; i++) {
    if (!strcmp(secItem[i].nome, i18n("Usenet"))) {
      uncRowFound = 1;
      assert(secItem[i].ponto == 4);
      assert(!strcmp(secItem[i].val, i18n("Aviso")));
      assert(strstr(secItem[i].sub, "?bridge") != NULL);
      assert(!strstr(secItem[i].sub, "TorBox Pro"));
    }
  }
  assert(uncRowFound);
  assertNoSnapshotUsenetSecrets();
  mudar(AVANCADO);
  foco = 3; acao(); assert(subModo == SUB_AV_VARIANTS);
  foco = 7; acao();
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(subModo == SUB_SAUDE_TESTE && mockHealthTests == htBefore + 1);
  assert(editState.healthResult && editState.healthResult->usenet.status == AIO_USENET_UNCERTAIN);
  assert(editState.healthResult->count == 2 && editState.healthResult->passed == 1 && editState.healthResult->failed == 1);
  assert(!editState.healthResult->items[1].ok && !strcmp(editState.healthResult->items[1].status, "uncertain"));
  capturedText[0] = 0; secoes();
  int uncHealthRow = 0;
  for (int i = 0; i < secN; i++) {
    if (!strcmp(secItem[i].nome, "Usenet (TV)")) {
      uncHealthRow = 1;
      assert(secItem[i].ponto == 4 && !strstr(secItem[i].sub, "TorBox Pro"));
    }
  }
  assert(uncHealthRow);
  assertNoSnapshotUsenetSecrets();

  /* Case C2: Finding #1 - TorBox enabled with apiKey + explicit Pro plan -> BRIDGE_OK (TorBox Pro) */
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"healthChecks\":{\"enabled\":true,\"interval\":300,\"threshold\":3},"
    "\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"plan\":\"pro\",\"credentials\":{\"apiKey\":\"TB_SECRET_API_KEY\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"instanceId\":\"n3\",\"enabled\":true}]"
    "}}}");
  htBefore = mockHealthTests;
  aioui_abrir(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.cachedUsenetDiag.status == AIO_USENET_BRIDGE_OK);
  mudar(FONTES);
  capturedText[0] = 0; secoes();
  int bridgeRowFound = 0;
  for (int i = 0; i < secN; i++) {
    if (!strcmp(secItem[i].nome, i18n("Usenet"))) {
      bridgeRowFound = 1;
      assert(secItem[i].ponto == 1);
      assert(!strcmp(secItem[i].val, "OK"));
      assert(strstr(secItem[i].sub, "TorBox Pro") != NULL);
    }
  }
  assert(bridgeRowFound);
  assertNoSnapshotUsenetSecrets();
  mudar(AVANCADO);
  foco = 3; acao(); assert(subModo == SUB_AV_VARIANTS);
  foco = 7; acao();
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(subModo == SUB_SAUDE_TESTE && mockHealthTests == htBefore + 1);
  assert(editState.healthResult && editState.healthResult->usenet.status == AIO_USENET_BRIDGE_OK);
  assert(editState.healthResult->count == 2 && editState.healthResult->passed == 2 && editState.healthResult->failed == 0);
  capturedText[0] = 0; secoes();
  assertNoSnapshotUsenetSecrets();

  /* Case D: HTTP 500 when healthChecks IS present surfaces error instead of local Usenet synth */
  mockHealthStatus = 500;
  htBefore = mockHealthTests;
  { SDL_Event esc = {0}; esc.type = SDL_KEYDOWN; esc.key.keysym.sym = SDLK_ESCAPE; aioui_evento(&esc); }
  assert(subModo == SUB_AV_VARIANTS);
  foco = 7; acao();
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockHealthTests == htBefore + 1 && !editState.healthResult && strstr(mensagem, "HTTP 500"));
  mockHealthStatus = 200;

  /* Case C3: Finding #2 - Enabled bridge with empty config -> NO_BRIDGE vs configured bridge -> BRIDGE_OK */
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]"
    "}}}");
  aioui_abrir(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.cachedUsenetDiag.status == AIO_USENET_NO_BRIDGE && editState.cachedUsenetDiag.bridgeCount == 0);

  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://dav.secret.invalid\",\"apiKey\":\"NZBDAV_SECRET_99\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]"
    "}}}");
  aioui_abrir(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.cachedUsenetDiag.status == AIO_USENET_BRIDGE_OK && editState.cachedUsenetDiag.bridgeCount == 1);
  mudar(FONTES); capturedText[0] = 0; secoes();
  assertNoSnapshotUsenetSecrets();

  /* Case E: Finding #3 - Read-only embedded base64url manifest (no r0Json/draftJson) */
  mockServerRaw[0] = 0;
  static const struct {
    const char *json;
    int expectedStatus;
    int expectedDot;
    const char *expectedVal;
    const char *expectedSubFrag;
    const char *forbiddenFrag;
  } kEmbCases[] = {
    {
      "{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"credentials\":{\"url\":\"https://emb-nzbdav.secret.invalid\",\"apiKey\":\"EMB_NZB_SECRET\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}",
      AIO_USENET_BRIDGE_OK, 1, "OK", "NzbDAV", NULL
    },
    {
      "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"EMB_TB_SECRET\"}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}",
      AIO_USENET_UNCERTAIN, 4, "Aviso", "?bridge", "TorBox Pro"
    },
    {
      "{\"services\":[{\"id\":\"altmount\",\"enabled\":true,\"credentials\":{}}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}",
      AIO_USENET_NO_BRIDGE, 2, "Falha", "!bridge", NULL
    }
  };
  for (size_t k = 0; k < sizeof kEmbCases / sizeof *kEmbCases; k++) {
    char b64[2048], embManifest[2500], embAlias[2048];
    encodeBase64Url(kEmbCases[k].json, b64, sizeof b64);
    snprintf(embManifest, sizeof embManifest, "https://emb.example.invalid/%s/manifest.json", b64);
    assert(nv_addon_url_guardar("AIO Embedded", embManifest, embAlias, sizeof embAlias));
    mockAddonsN = 0;
    assert(addons_adicionar("AIO Embedded", embAlias));
    aioui_abrir(0);
    aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
    assert(snap.configEmbedded == 1 && snap.configurada == 1);
    assert(!editState.r0Json && !editState.draftJson);
    assert(editState.cachedUsenetDiag.status == kEmbCases[k].expectedStatus);

    mudar(FONTES);
    capturedText[0] = 0; secoes();
    int foundRow = 0;
    for (int i = 0; i < secN; i++) {
      if (!strcmp(secItem[i].nome, i18n("Usenet"))) {
        foundRow = 1;
        assert(secItem[i].ponto == kEmbCases[k].expectedDot);
        assert(!strcmp(secItem[i].val, i18n(kEmbCases[k].expectedVal)));
        assert(strstr(secItem[i].sub, kEmbCases[k].expectedSubFrag) != NULL);
        if (kEmbCases[k].forbiddenFrag) assert(!strstr(secItem[i].sub, kEmbCases[k].forbiddenFrag));
      }
    }
    assert(foundRow);
    assertNoSnapshotUsenetSecrets();

    /* Health Check from SUB_AV_VARIANTS preserves read-only embedded diagnosis without r0Json */
    mudar(AVANCADO);
    foco = 3; acao(); assert(subModo == SUB_AV_VARIANTS);
    foco = 7; acao();
    aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
    assert(subModo == SUB_SAUDE_TESTE);
    assert(editState.healthResult && editState.healthResult->usenet.status == kEmbCases[k].expectedStatus);
    assert(editState.healthResult->count == 1);
    if (kEmbCases[k].expectedStatus == AIO_USENET_BRIDGE_OK) {
      assert(editState.healthResult->passed == 1 && editState.healthResult->failed == 0 && editState.healthResult->items[0].ok == 1);
    } else {
      assert(editState.healthResult->passed == 0 && editState.healthResult->failed == 1 && editState.healthResult->items[0].ok == 0);
    }
    capturedText[0] = 0; secoes();
    int foundHealthItem = 0;
    for (int i = 0; i < secN; i++) {
      if (!strcmp(secItem[i].nome, "Usenet (TV)")) {
        foundHealthItem = 1;
        assert(secItem[i].ponto == kEmbCases[k].expectedDot);
      }
    }
    assert(foundHealthItem);
    assertNoSnapshotUsenetSecrets();

    if (k == 1) {
      /* Logout preserves read-only embedded Usenet diagnosis and reveals no secret */
      startLogoutSession();
      waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
      assert(snap.configEmbedded == 1 && snap.configurada == 1);
      assert(editState.cachedUsenetDiag.status == AIO_USENET_UNCERTAIN);
      assertNoSnapshotUsenetSecrets();
    }
  }

  /* Case E5: Codex P1 + P2 #5 - Embedded manifest with leading whitespace and root credentials */
  {
    static const char *const kWhEmbJson =
      " \n{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,\"url\":\"https://emb-nzbdav.secret.invalid\","
      "\"aiostreamsAuth\":\"SYNTH_AUTH_987\",\"username\":\"SYNTH_USER_654\","
      "\"endpoint\":\"https://ep.secret.invalid\"}],\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}";
    char b64[2048], embManifest[2500], embAlias[2048];
    encodeBase64Url(kWhEmbJson, b64, sizeof b64);
    snprintf(embManifest, sizeof embManifest, "https://emb.example.invalid/%s/manifest.json", b64);
    assert(nv_addon_url_guardar("AIO Embedded WS", embManifest, embAlias, sizeof embAlias));
    mockAddonsN = 0;
    assert(addons_adicionar("AIO Embedded WS", embAlias));
    aioui_abrir(0);
    aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
    assert(snap.configurada == 1 && snap.configEmbedded == 1 && !editState.r0Json && !editState.draftJson);
    assert(editState.cachedUsenetDiag.status == AIO_USENET_BRIDGE_OK);

    mudar(FONTES);
    capturedText[0] = 0; secoes();
    assertNoSnapshotUsenetSecrets();

    /* Check snapshot details mask root-level secrets and render FILTROS -> Serviços e preferências */
    int detMaskAuth = 0, detMaskUser = 0, detMaskEp = 0;
    for (int i = 0; i < snap.detalhes; i++) {
      if (strstr(snap.detalhe[i].nome, "aiostreamsAuth")) {
        assert(!strcmp(snap.detalhe[i].valor, "hidden"));
        detMaskAuth = 1;
      }
      if (strstr(snap.detalhe[i].nome, "username")) {
        assert(!strcmp(snap.detalhe[i].valor, "hidden"));
        detMaskUser = 1;
      }
      if (strstr(snap.detalhe[i].nome, "endpoint")) {
        assert(!strcmp(snap.detalhe[i].valor, "hidden"));
        detMaskEp = 1;
      }
    }
    assert(detMaskAuth && detMaskUser && detMaskEp);

    mudar(FILTROS);
    regraSelecionada = 9;
    capturedText[0] = 0; secoes();
    int hiddenRows = 0;
    for (int i = 0; i < secN; i++) {
      if (!strcmp(secItem[i].sub, i18n("Oculto"))) hiddenRows++;
    }
    assert(hiddenRows >= 4 && strstr(capturedText, i18n("Oculto")) != NULL);
    assertNoSnapshotUsenetSecrets();
    regraSelecionada = -1;
  }

  encerrar();
  mockServerRaw[0] = 0;
  puts("aiostreams UI: Usenet health check bridge detection and redaction passed");
}

int main(void) {
  aioui_abrir(-1); assert(pagina==SEM);
  foco=1; acao(); assert(pagina==INSTANCIA && entrada==1);
  keyboardText="https://self.test"; keyboardResult=TECLADO_PRONTO;
  aioui_atualizar(0,100); assert(pagina==SERVICOS && !strcmp(host,"https://self.test"));
  foco=5; acao(); assert(pagina==PRONTO && !snap.valida && !pendente);
  foco=1; acao(); assert(pagina==SERVICOS);
  foco=4; acao(); assert(pagina==IMPORTAR);
  foco=1; acao(); assert(pagina==SERVICOS);
  foco=4; acao(); assert(pagina==IMPORTAR);
  foco=2; acao(); assert(entrada==3 && keyboardMasked && keyboardType==TECLADO_TIPO_SENHA);
  keyboardText="https://self.test/manifest.json/evil"; keyboardResult=TECLADO_PRONTO;
  aioui_atualizar(0,100); assert(!pendente && mensagem[0]);
  pagina=FONTES; foco=0; acao(); assert(p2p);
  lateral=1; foco=3; acao(); assert(pagina==FILTROS);
  strcpy(alvo,"tt1"); strcpy(traceStream.url,"https://media.test/v");
  aio_resultados(&snap,"{\"streams\":[{\"url\":\"https://media.test/v\"},{\"externalUrl\":\"https://outside.test/private\"}]}");
  trace(); assert(snap.resultado[0].rank==1 && snap.resultado[0].decisao==4);
  traceStream.foraCache=1; trace(); assert(snap.resultado[0].decisao==3);
  pagina=LINKS; lateral=0; foco=0; acao(); assert(linkSelecionado==1);
  pagina=FILTROS; regraSelecionada=-1; foco=3; acao(); assert(regraSelecionada==2);
  AioRegra seed={.grupo=3,.nome="requiredSeederRange"}, cache={.grupo=3,.nome="excludeUncached"};
  regraSelecionada=4; assert(regraPertence(&seed) && !regraPertence(&cache));
  regraSelecionada=3; assert(!regraPertence(&seed) && regraPertence(&cache));
  regraSelecionada=6; AioRegra order={.grupo=5}; assert(regraPertence(&order));
  regraSelecionada=7; AioRegra format={.grupo=6}; assert(regraPertence(&format));
  regraSelecionada=-1;
  // Every section is reachable, including formerly display-only sort/formatter.
  linkSelecionado=-1; entrada=0;
  SDL_Event down={0}; down.type=SDL_KEYDOWN; down.key.keysym.sym=SDLK_DOWN;
  for(int i=0;i<10;i++) {
    pagina=FILTROS; lateral=0; regraSelecionada=-1; foco=i+1; acao();
    assert(regraSelecionada==i);
    down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down);
    assert(regraSelecionada==-1 && foco==i+1);
  }
  // Back from a detail entered from the sidebar must restore content focus.
  for(int i=9;i>=0;i--) {
    mudar(FILTROS); foco=i+1; acao();
    down.key.keysym.sym=SDLK_LEFT; aioui_evento(&down); assert(lateral);
    down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down);
    assert(pagina==FILTROS && regraSelecionada==-1 && foco==i+1 && !lateral);
    down.key.keysym.sym=SDLK_RETURN; aioui_evento(&down);
    assert(pagina==FILTROS && regraSelecionada==i);
  }
  mudar(FILTROS);
  pagina=FILTROS; foco=6; down.key.keysym.sym=SDLK_DOWN;
  aioui_evento(&down); assert(foco==7); acao(); assert(regraSelecionada==6);
  regraSelecionada=-1; foco=9; aioui_evento(&down); assert(foco==10);
  mudar(CONTA); foco=nLinhas()-1; pendente=0; acao(); assert(pendente==1);
  mudar(FILTROS); foco=9;
  down.key.keysym.sym=SDLK_DOWN; aioui_evento(&down); assert(foco==10);
  down.key.keysym.sym=SDLK_UP; aioui_evento(&down); assert(foco==9);
  pendente=0;
  pagina=CATALOGOS; pendente=0; foco=snap.catalogos+4; acao(); assert(pagina==SERVICOS);
  mudar(LEGENDAS); for(int i=0;i<40;i++) movimento(.01f);
  snap.addons=2; snap.addon[0].legenda=1; snap.addon[1].legenda=1;
  snap.legendas=2; assert(nLinhas()==2);
  strcpy(snap.legenda[0].idioma, "pt"); strcpy(snap.legenda[0].nome, "Português");
  capturedText[0]=0; aioui_desenhar(SDL_GetTicks());
  assert(strstr(capturedText, "FAIXAS")!=NULL && strstr(capturedText, "Principal")!=NULL);
  pagina=TITULO; evidenciaSelecionada=0; foco=nLinhas()-1; acao(); assert(evidenciaSelecionada);
  foco=nLinhas()-1; acao(); assert(!evidenciaSelecionada);
  // Content swaps retain the old page until its text has faded.
  pagina=PAINEL; paginaAnterior=-1;
  for(int i=0;i<20;i++)movimento(.01f);
  mudar(CATALOGOS); movimento(.02f);
  assert(paginaAnterior==PAINEL && corpo>0 && corpo<1);
  for(int i=0;i<35;i++)movimento(.01f);
  assert(paginaAnterior==CATALOGOS && corpo==1);
  foco=3; movimento(.02f);
  assert(focoDe(3,0)>0 && focoDe(3,0)<1);
  float old=scrollFoco;
  foco=1; movimento(.01f);
  assert(scrollFoco>old && scrollVel>0);
  // Footer focus keeps the scrolled viewport instead of resetting it.
  pagina=CATALOGOS; snap.catalogos=8; scrollFoco=11;
  assert(janelaCatalogos()==3);
  snap.catalogos=500; foco=499; scrollFoco=499;
  assert(nConteudo()==505 && janelaCatalogos()==495);
  down.key.keysym.sym=SDLK_UP; aioui_evento(&down); assert(foco==498);
  foco=499; down.key.keysym.sym=SDLK_RETURN; aioui_evento(&down);
  assert(foco==499);
  scrollFoco=3.5f; float w=janela(2,8,3,1);
  assert(w>1.4f && w<1.6f && (int)w==1);
  assert(rolaAlfa(-.5f,3)>.45f && rolaAlfa(-.5f,3)<.55f && rolaAlfa(1,3)==1 && rolaAlfa(3,3)==0 && rolaAlfa(-1,3)==0);
  // Real worker path, executed synchronously: each refresh fetches a new envelope.
  for(int i=0;i<2;i++) {
    Pedido *request=calloc(1,sizeof *request); assert(request);
    strcpy(request->host,"https://example.invalid");
    strcpy(request->base,"https://example.invalid/stremio/sample/sample/manifest.json");
    worker(request);
    assert(entrega.configurada && entrega.detalhes==1);
    assert(strstr(entrega.detalhe[0].nome,i?"preferredLanguages":"requiredKeywords"));
    entregue=0;
  }
  assert(configFetches==2 && noCache==6);
  // Sanitized manifest-only shape: embedded base64url JSON, no API identity.
  FILE *fixture=fopen("tests/fixtures/aiostreams-manifest-only.json","rb"); assert(fixture);
  unsigned char raw[4096]; size_t len=fread(raw,1,sizeof raw,fixture); fclose(fixture);
  char encoded[6000]; size_t at=0;
  const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  for(size_t i=0;i<len;i+=3) {
    unsigned a=raw[i],b=i+1<len?raw[i+1]:0,c=i+2<len?raw[i+2]:0;
    encoded[at++]=alphabet[a>>2]; encoded[at++]=alphabet[((a&3)<<4)|(b>>4)];
    if(i+1<len) encoded[at++]=alphabet[((b&15)<<2)|(c>>6)];
    if(i+2<len) encoded[at++]=alphabet[c&63];
  }
  encoded[at]=0;
  char manifest[6500],alias[2048];
  snprintf(manifest,sizeof manifest,"https://example.invalid/%s/manifest.json",encoded);
  assert(nv_addon_url_guardar("AIOStreams",manifest,alias,sizeof alias));
  Pedido *embedded=calloc(1,sizeof *embedded); assert(embedded);
  strcpy(embedded->host,"https://example.invalid");
  nv_addon_url(embedded->base,sizeof embedded->base,alias,"/manifest.json");
  worker(embedded);
  assert(entrega.configurada && entrega.addons==2 && entrega.servicos==1);
  assert(entrega.detalhes>15 && entrega.regraUncached==1 && configFetches==2 && entrega.configEmbedded);
  snap=entrega; pagina=PAINEL; lateral=0; foco=1; memset(dashboardLinha,0,sizeof dashboardLinha);
  navigationCount=0; down.key.keysym.sym=SDLK_DOWN;
  aioui_evento(&down); assert(foco==1 && dashboardLinha[1]==1);
  down.key.keysym.sym=SDLK_LEFT; aioui_evento(&down); assert(foco==0);
  down.key.keysym.sym=SDLK_DOWN; aioui_evento(&down); assert(foco==3);
  strcpy(host,"https://example.invalid");
  strcpy(base,"https://example.invalid/manifest.json");
  pairStatus=AIOPAIR_STARTING;
  foco=9; acao(); assert(connectOpen && !entrada && pairStarts==1 && connectState==AIOPAIR_STARTING);
  strcpy(connectUrl,"https://stale.invalid/"); connectState=AIOPAIR_EXPIRED;
  down.key.keysym.sym=SDLK_RETURN; aioui_evento(&down);
  assert(pairStarts==2 && connectState==AIOPAIR_STARTING && !connectUrl[0]);
  down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down); assert(!connectOpen);
  foco=9; acao(); assert(connectOpen && pairStarts==3);
  down.key.keysym.sym=SDLK_RIGHT; aioui_evento(&down);
  down.key.keysym.sym=SDLK_RETURN; aioui_evento(&down); assert(!connectOpen && entrada==4 && keyboardMasked && keyboardType==TECLADO_TIPO_SENHA);
  receber("sample-uuid"); assert(entrada==5 && keyboardMasked && keyboardType==TECLADO_TIPO_SENHA);
  receber("sample-password"); assert(!entrada && configAuth[0] && !configUuid[0]);
  pagina=PAINEL; lateral=0; foco=2; acao();
  assert(pagina==CATALOGOS);
  // Both first-column cards reach the distinct sidebar and restore their card.
  for(glassEnabled=0;glassEnabled<2;glassEnabled++) for(int row=0;row<2;row++) {
    pagina=PAINEL; lateral=0; foco=row*3;
    down.key.keysym.sym=SDLK_LEFT; aioui_evento(&down);
    assert(lateral && foco==0);
    movimento(.5f); sidebarOpen=1; sidebarDrawn=sidebarHighlight=sidebarOpaque=0; navigationCount=0;
    sidebar();
    assert(pagina==PAINEL && sidebarDrawn && sidebarOpaque==1 && sidebarHighlight && navigationCount==7);
    down.key.keysym.sym=SDLK_DOWN; aioui_evento(&down); assert(lateral && foco==1 && pagina==CONTA);
    down.key.keysym.sym=SDLK_RIGHT; aioui_evento(&down); assert(!lateral && foco==0 && pagina==CONTA);
    down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down);
    assert(!lateral && pagina==PAINEL && foco==row*3);
  }
  lateral=0; glassEnabled=0;
  pagina=PAINEL; foco=3; dashboardFoco=3; lateral=1; foco=4; acao();
  assert(pagina==CATALOGOS && !lateral && !dashboardReturn);
  down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down);
  assert(pagina==PAINEL && foco==3 && !lateral);
  lateral=1; foco=3; acao(); assert(pagina==FILTROS && !lateral);
  down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down);
  assert(pagina==PAINEL && foco==3 && !lateral);
  // Same-origin refresh upgrades to session cookie; importing another instance clears it.
  // When instance disables sessions, fallback keeps Basic in RAM and rejects cross-origin/manifest changes.
  int headers=authorizationHeaders, scopes=sessionScopeHeaders;
  refreshSaved(); assert(sessionScopeHeaders>scopes && mockCookie[0]);
  entrada=3; receber("https://other.invalid/manifest.json");
  refreshSaved(); assert(!mockCookie[0] && !configAuth[0]);
  mockDisableSessions=1;
  headers=authorizationHeaders;
  entrada=4; receber("sample-uuid"); receber("sample-password");
  refreshSaved(); assert(authorizationHeaders==headers+2 && !mockCookie[0]);
  entrada=3; receber("https://other.invalid/alternate/manifest.json");
  refreshSaved(); assert(authorizationHeaders==headers+2 && !configAuth[0]);
  const char *origins[]={"https://other.invalid:8443","http://other.invalid"};
  for(int i=0;i<2;i++) {
    instanceHost("https://other.invalid");
    entrada=4; receber("sample-uuid"); receber("sample-password");
    assert(configAuth[0]); entrada=1; receber(origins[i]);
    assert(!configAuth[0]);
  }
  Pedido *mismatch=calloc(1,sizeof *mismatch); assert(mismatch);
  strcpy(mismatch->host,"https://other.invalid");
  strcpy(mismatch->base,"https://example.invalid/stremio/sample/sample/manifest.json");
  strcpy(mismatch->auth,"Authorization: Basic synthetic");
  strcpy(mismatch->authOrigin,"https://example.invalid");
  worker(mismatch); assert(authorizationHeaders==headers+2);
  mockDisableSessions=0;
  char title[192],value[384];
  snap.catalogos=1;
  strcpy(snap.catalogo[0].tipo,"movie");
  dashboardRow(2,0,title,sizeof title,value,sizeof value); assert(!strcmp(value,i18n("Filmes")));
  strcpy(snap.catalogo[0].tipo,"series");
  dashboardRow(2,0,title,sizeof title,value,sizeof value); assert(!strcmp(value,i18n("Séries")));
  pendente=0;
  static AioSnapshot malformed; assert(!manifestConfig(&malformed,"https://example.invalid/not-json/manifest.json"));
  assert(!manifestConfig(&malformed,"https://example.invalid/eyJ0IjoiYWlvRW5jcnlwdCJ9/manifest.json"));
  for(int i=0;i<entrega.detalhes;i++) assert(!strstr(entrega.detalhe[i].valor,"SANITIZED_TEST_KEY"));
  entregue=0;
  configDenied=1;
  Pedido *locked=calloc(1,sizeof *locked);
  strcpy(locked->host,"https://example.invalid");
  strcpy(locked->base,"https://example.invalid/stremio/sample/encrypted/manifest.json");
  strcpy(locked->id,"tt1"); strcpy(locked->tipo,"movie"); locked->diagnostic=1;
  worker(locked); snap=entrega; entregue=0; configDenied=0;
  assert(snap.valida && snap.http[2]==401 && snap.search && !snap.configurada);
  assert(conectada());
  assert(snap.manifestAccess==AIO_AVAILABLE && snap.searchAccess==AIO_AVAILABLE);
  assert(snap.configAccess==AIO_RESTRICTED && snap.analyticsAccess==AIO_UNKNOWN);
  // Dashboard contract with navigationTargets pair struct + !valida card layout.
  pagina=PAINEL; lateral=0; foco=0; sidebarOpen=0; entradaTempo=2;
  snap=(AioSnapshot){.valida=1,.configurada=1};
  memset(focoAnim,0,sizeof focoAnim); focoAnim[0][0]=1;
  for(int state=0;state<4;state++) for(glassEnabled=0;glassEnabled<2;glassEnabled++) {
    snap.valida=state!=3; snap.configurada=state<2; snap.configEmbedded=state==1;
    dashboardDrawing=1; summarySurfaces=dashboardLogo=cardFocus=accentHeaders=manifestLabel=0; navigationCount=0;
    dashboard(); dashboardDrawing=0;
    assert(dashboardLogo==1);
    assert(summarySurfaces==1);
    assert(cardFocus==1 && !accentHeaders);
    assert((manifestLabel>0)==(state==1));
    for(int i=0;i<6;i++) {
      int found=0; for(int j=0;j<navigationCount;j++) found+=(!navigationTargets[j].lateral && navigationTargets[j].foco==i);
      assert(found==1);
    }
    if(!snap.valida) {
      for(int j=0;j<navigationCount;j++) if(!navigationTargets[j].lateral && navigationTargets[j].foco==4) {
        assert(navigationRects[j].w==531 && navigationRects[j].h==150);
      }
      foco=0; dashboardTecla(SDLK_DOWN); assert(foco==3);
      dashboardTecla(SDLK_RIGHT); assert(foco==4);
      dashboardTecla(SDLK_RIGHT); assert(foco==5);
      dashboardTecla(SDLK_UP); assert(foco==2);
    }
  }
  // Wave 3 tests: Multi-instance getters, guardarInstalacao long URL + Nuvio sync,
  // 429 cooldown + cancel, title search, create account, session upgrade + lossless write + conflict + 15m undo + logout.
  mockAddonsN=0;
  addons_adicionar("AIOStreams", "https://example.invalid/stremio/sample/sample");
  char longUrl[5000]; memset(longUrl,'A',sizeof longUrl);
  snprintf(longUrl, sizeof longUrl, "https://two.example.invalid/%04000d", 7);
  char savedAlias[2048];
  assert(nv_addon_url_guardar("AIOStreams Two", longUrl, savedAlias, sizeof savedAlias));
  addons_adicionar("AIOStreams Two", savedAlias);
  int inst[8]; assert(aioui_instancias(inst, 8) == 2);
  aioui_abrir(inst[0]); assert(aioui_instancia_ativa() == inst[0]);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  aioui_selecionar_instancia(inst[1]); assert(aioui_instancia_ativa() == inst[1]);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  // Test guardarInstalacao sync to Nuvio preserving long URL
  indice = inst[1];
  guardarInstalacao();
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(nuvioPosts >= 1 && strstr(lastNuvioPost, "https://two.example.invalid/000"));
  // Test Title Search -> TITULO inspection + history + SDLK_LEFT guard
  mudar(SAUDE); foco=2; acao(); assert(entrada==2);
  keyboardText="Matrix"; keyboardResult=TECLADO_PRONTO;
  aioui_atualizar(0.01f, SDL_GetTicks());
  assert(pagina==TITULO_BUSCA);
  lateral=0; foco=0;
  down.key.keysym.sym=SDLK_LEFT; aioui_evento(&down);
  assert(lateral && foco==5 && railOriginPage==TITULO_BUSCA && railOriginFoco==0);
  down.key.keysym.sym=SDLK_LEFT; aioui_evento(&down);
  assert(lateral && railOriginPage==TITULO_BUSCA && railOriginFoco==0);
  down.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&down);
  assert(!lateral && pagina==TITULO_BUSCA && foco==0 && railOriginPage==-1);
  foco=0; acao(); assert(pagina==TITULO && !strcmp(alvo, "tt0133093"));
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  // Test HTTP 429 stops spinner, scopes proximaEp by endpoint, and Cancel clears cooldown
  aioui_abrir(inst[0]);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  mockForce429=1;
  geracao++; atualizarRede(0);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker();
  Uint32 tNow=SDL_GetTicks();
  aioui_atualizar(0.01f, tNow);
  assert(pendente==0 && rateMaxActive(apiBase[0]?apiBase:host, tNow) > 0 && !strcmp(proximaEp, apiBase[0]?apiBase:host));
  mudar(SAUDE); foco=0; acao();
  assert(rateMaxActive(apiBase[0]?apiBase:host, SDL_GetTicks()) == 0 && !proximaEp[0]);
  mockForce429=0;
  // Test /api/v1/search 401 notice + AioEvidencia status enum + AioPoint Removidos metric
  mockSearchDenied=1;
  strcpy(alvo, "tt0133093"); mudar(TITULO); atualizarRede(0); proximaConsulta=0; iniciarRede(); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(searchNeedsAuth==1);
  capturedText[0]=0; tituloDesenhar(); assert(strstr(capturedText, "exige autorização"));
  mudar(SAUDE); capturedText[0]=0; secoes(); assert(strstr(capturedText, "Exige autorização (HTTP 401)"));
  mockSearchDenied=0; searchNeedsAuth=0;
  snap.evidencias=1;
  snap.evidencia[0]=(AioEvidencia){.titulo="Torrentio",.descricao="ok",.provider="Torrentio",.status=1,.streams=4,.elapsedMs=42,.points=1};
  snap.evidencia[0].point[0]=(AioPoint){.label="cache",.ms=12,.count=4,.cached=3,.uncached=1,.unclassified=2,.error=0};
  mudar(TITULO); evidenciaSelecionada=1; capturedText[0]=0; tituloDesenhar();
  assert(!strstr(capturedText,"HTTP 1") && strstr(capturedText,"Sucesso") && strstr(capturedText,"Provedor") && strstr(capturedText,"Tempo total") && strstr(capturedText,"Removidos"));
  evidenciaSelecionada=0;
  // Test AIO_OP_CREATE_USER: session cookie path (preserves snap catalogs) + Basic fallback when sessions disabled
  aioui_abrir(inst[0]);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  snap.valida=1; snap.catalogos=1; strcpy(snap.catalogo[0].id,"cat-keep");
  mockCookie[0]=0; mockServerCreateUser=0; mockServerSessionCreate=0; mockServerRaw[0]=0;
  startCreateAccount("pw-create-123"); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockServerCreateUser==1 && mockServerSessionCreate>=1 && mockCookie[0]);
  assert(authMode==AIO_AUTH_SESSION && !configAuth[0] && !strcmp(identidade.config_id, "new-uuid-42"));
  assert(snap.valida && snap.catalogos==1 && !strcmp(snap.catalogo[0].id,"cat-keep") && snap.configurada);
  clearAuthorization(); mockCookie[0]=0; mockDisableSessions=1;
  startCreateAccount("pw-basic-456"); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockServerCreateUser==2 && !mockCookie[0] && authMode==AIO_AUTH_BASIC && configAuth[0]);
  assert(!strcmp(identidade.config_id, "new-uuid-42") && !strcmp(configOrigin, host) && snap.configurada);
  mockDisableSessions=0; clearAuthorization();
  // Test FILTROS unreported (-1) rendering + FONTES preset array-path lossless write + REVISAR SDLK_LEFT guard + Conflict + 15m Undo + Logout
  snap.regraUncached=-1; editRefreshCache(); assert(editState.cachedExcludeUncached==-1);
  mudar(FILTROS); regraSelecionada=-1; secoes(); assert(secN>0 && !strcmp(secItem[0].val, i18n("Não informado")));
  snprintf(mockServerRaw, sizeof mockServerRaw,
    "{\"success\":true,\"data\":{\"userData\":{\"presets\":[{\"enabled\":true,\"type\":\"torrentio\"}],\"excludeUncached\":false,\"proxy\":{\"credentials\":\"TOP_SECRET\"},\"customNested\":{\"big\":9007199254740993}}}}");
  mockConflictMode=0;
  aioui_abrir(inst[0]);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.r0Json && strstr(editState.r0Json, "\"TOP_SECRET\"") != NULL);
  snap.addons=1; snap.addon[0].legenda=0;
  mudar(FONTES); foco=0; acao();
  assert(editPendingCount()==1 && editState.cachedDiffN==1);
  mudar(REVISAR); lateral=0; down.key.keysym.sym=SDLK_LEFT; aioui_evento(&down); assert(!lateral);
  foco=0; acao(); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockServerUserPut==1 && !editState.hasConflict && editPendingCount()==0);
  assert(strstr(mockServerRaw,"\"enabled\":false") && strstr(mockServerRaw,"9007199254740993"));
  mudar(FILTROS); regraSelecionada=-1; foco=0; acao();
  assert(editPendingCount()==1 && editState.cachedDiffN==1);
  assert(!strstr(editState.cachedDiffs[0].before, "TOP_SECRET"));
  assert(!strstr(editState.cachedDiffs[0].after, "TOP_SECRET"));
  mockConflictMode=1;
  mudar(REVISAR); foco=0; acao();
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.hasConflict);
  foco=1; acao(); // Confirm overwrite
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockServerUserPut==2 && !editState.hasConflict && editPendingCount()==0);
  assert(editUndoAvailable(SDL_GetTicks()) && strstr(mockServerRaw, "9007199254740993") && strstr(mockServerRaw, "\"excludeUncached\":true"));
  mudar(CONTA); foco=4+2; acao(); // multi(2) + btn 4 = Undo!
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockServerUserPut==3 && !editUndoAvailable(SDL_GetTicks()));
  assert(strstr(mockServerRaw, "\"excludeUncached\":null") && strstr(mockServerRaw, "\"otherIndependent\":99"));
  assert(descRepeats > 0 && catalogResets > 0);
  // Logout clears cookie & triggers DELETE
  mudar(CONTA); foco=2+2; acao();
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(mockServerUserDelete==1 && !mockCookie[0] && authMode==AIO_AUTH_NONE);
  activeProfile=2; aioui_atualizar(0,SDL_GetTicks()+100); assert(aioui_aberto());
  aioui_atualizar(.2f,SDL_GetTicks()+300); assert(!aioui_aberto() && !base[0]);
  testHubStatusAndPhoneEditors();
  testHubMarketplaceAndResources();
  testHubR2Review();
  testUsenetHealthCheck();
  // R2 regressions (N1..N5)
  {
    #define R2_OPEN(pg, sp) do { \
      aioui_abrir(-1); \
      snap = *(sp); \
      abertura = 1.0f; corpo = 1.0f; corpoIn = 1.0f; entradaTempo = 10.0f; \
      pagina = (pg); paginaAnterior = (pg); \
      foco = ((pg) == TITULO) ? 2 : 0; \
      mensagem[0] = 0; toastTexto[0] = toastUltimoMsg[0] = 0; \
    } while (0)
    AioSnapshot s = {0}; s.valida = 1; s.configurada = 1; s.addons = 2; s.resultados = 2;
    snprintf(s.addon[0].nome, sizeof s.addon[0].nome, "Torrentio"); s.addon[0].ativo = 1;
    snprintf(s.resultado[0].nome, sizeof s.resultado[0].nome, "Stream HTTP");
    strcpy(s.resultado[0].tipo, "HTTP");
    snprintf(s.resultado[0].destino, sizeof s.resultado[0].destino, "https://media.example/1");
    snprintf(s.resultado[1].nome, sizeof s.resultado[1].nome, "Link Externo");
    strcpy(s.resultado[1].tipo, "Externo");
    snprintf(s.resultado[1].destino, sizeof s.resultado[1].destino, "https://ext.example/video");

    // N1: auto-toast on workspace/setup pages in production, suppressed ONLY on IMPORTAR
    const int toastPages[] = { PAINEL, SERVICOS, AVANCADO, LINKS };
    for (size_t i = 0; i < sizeof toastPages / sizeof toastPages[0]; i++) {
      R2_OPEN(toastPages[i], &s);
      snprintf(mensagem, sizeof mensagem, "Toast pagina %d", toastPages[i]);
      capturedText[0] = 0; aioui_desenhar(1000u);
      assert(strcmp(toastTexto, mensagem) == 0);
      capturedText[0] = 0; aioui_desenhar(1300u);
      assert(strstr(capturedText, mensagem) != NULL);
    }
    R2_OPEN(IMPORTAR, &s);
    snprintf(mensagem, sizeof mensagem, "%s", "Erro inline importar R2");
    capturedText[0] = 0; aioui_desenhar(1000u);
    assert(toastTexto[0] == 0 && strstr(capturedText, "Erro inline importar R2") != NULL);

    // N4 + N1: Voltar (foco=1) and ESC from IMPORTAR return cleanly and clear mensagem
    R2_OPEN(SERVICOS, &s);
    foco = 4; acao(); assert(pagina == IMPORTAR);
    snprintf(mensagem, sizeof mensagem, "%s", "Erro inline voltar");
    foco = 1; acao(); assert(pagina == SERVICOS && mensagem[0] == 0);
    aioui_desenhar(1400u); assert(toastTexto[0] == 0);
    foco = 4; acao(); assert(pagina == IMPORTAR);
    snprintf(mensagem, sizeof mensagem, "%s", "Erro inline esc");
    SDL_Event kev = {0}; kev.type = SDL_KEYDOWN; kev.key.keysym.sym = SDLK_ESCAPE;
    aioui_evento(&kev);
    assert(pagina == SERVICOS && mensagem[0] == 0);
    aioui_desenhar(1500u); assert(toastTexto[0] == 0);

    // N2: LINKS installation link vs external links QR state & real celular_abrir_link
    R2_OPEN(LINKS, &s);
    snprintf(base, sizeof base, "%s", "https://aiostreams.elfhosted.com/stremio/u1/k1/manifest.json");
    assert(nLinksVisiveis() == 1);
    foco = 1; phoneLinkCalls = 0; phoneCloseCalls = 0; mockLinkFail = 0;
    acao();
    assert(phoneLinkCalls == 1 && !strcmp(lastLinkTitle, "Link de instalação") && !strcmp(lastLinkDest, base));
    assert(linkInstQr == 1 && linkSelecionado == -1 && !strcmp(celular_url(), base));
    capturedText[0] = 0; aioui_desenhar(1600u);
    assert(strstr(capturedText, "Credenciais ocultas") != NULL);
    assert(strstr(capturedText, "/stremio/.../manifest.json") != NULL);
    assert(strstr(capturedText, "Fechar QR") != NULL);
    acao();
    assert(linkInstQr == 0 && linkSelecionado == -1 && phoneCloseCalls >= 1 && celular_url()[0] == 0);
    // Missing base or celular_abrir_link failure must not open blank QR
    char savedBase[2048]; strcpy(savedBase, base); base[0] = 0;
    acao(); assert(linkInstQr == 0);
    strcpy(base, savedBase); mockLinkFail = 1;
    acao(); assert(linkInstQr == 0); mockLinkFail = 0;
    // Collision isolation: opening external link clears linkInstQr and renders external link header
    acao(); assert(linkInstQr == 1);
    foco = 0; acao();
    assert(linkInstQr == 0 && linkSelecionado == 1 && !strcmp(celular_url(), "https://ext.example/video"));
    capturedText[0] = 0; aioui_desenhar(1700u);
    assert(strstr(capturedText, "Link Externo") != NULL && strstr(capturedText, "Credenciais ocultas") == NULL);
    assert(strstr(capturedText, "/stremio/.../manifest.json") == NULL);
    foco = 1; acao();
    assert(linkInstQr == 1 && linkSelecionado == -1 && !strcmp(celular_url(), base));
    kev.key.keysym.sym = SDLK_ESCAPE; aioui_evento(&kev);
    assert(pagina == LINKS && linkInstQr == 0 && linkSelecionado == -1 && celular_url()[0] == 0);

    // N3: TITULO (HI-01) buttons 0 (Consulta de fontes) & 1 (Escolher título)
    R2_OPEN(TITULO, &s);
    evidenciaSelecionada = 1; tituloPointOff = 6; foco = 0; entrada = 0; pendente = 0;
    unsigned gBefore = geracao;
    acao();
    assert(evidenciaSelecionada == 0 && tituloPointOff == 0 && entrada == 0 && geracao == gBefore && pendente == 0);
    foco = 1; entrada = 0; lastKeyboardTitle[0] = 0;
    acao();
    assert(entrada == 2 && !strcmp(lastKeyboardTitle, "Buscar título") && geracao == gBefore && pendente == 0);
    entrada = 0;

    // N4: LEGENDAS (HX-08) action swaps Primary/Secondary and updates linguas
    R2_OPEN(LEGENDAS, &s);
    snap.legendas = 3;
    strcpy(snap.legenda[0].idioma, "por"); strcpy(snap.legenda[1].idioma, "eng"); strcpy(snap.legenda[2].idioma, "spa");
    ling_local_legenda("por"); ling_local_legenda2("eng");
    foco = 0; acao();
    assert(!strcmp(snap.legenda[0].idioma, "eng") && !strcmp(snap.legenda[1].idioma, "por"));
    assert(!strcmp(ling_legenda(), "eng") && !strcmp(ling_legenda2(), "por"));
    foco = 1; acao();
    assert(!strcmp(snap.legenda[0].idioma, "por") && !strcmp(snap.legenda[1].idioma, "eng"));
    assert(!strcmp(ling_legenda(), "por") && !strcmp(ling_legenda2(), "eng"));
    foco = 2; acao();
    assert(!strcmp(snap.legenda[1].idioma, "spa") && !strcmp(ling_legenda2(), "spa"));

    // N5: Full D-pad nPaio rail navigation on TITULO_BUSCA, LINKS, LEGENDAS, TITULO (with & without prior draw)
    const int railPages[] = { LINKS, LEGENDAS, TITULO, TITULO_BUSCA };
    for (int drawn = 0; drawn <= 1; drawn++) {
      for (size_t i = 0; i < sizeof railPages / sizeof railPages[0]; i++) {
        int pg = railPages[i];
        R2_OPEN(pg, &s);
        snap.legendas = 2;
        snprintf(buscaTermo, sizeof buscaTermo, "%s", "Matrix");
        searchNeedsAuth = 0;
        if (drawn && pg == TITULO) {
          foco = 2; lateral = 0;
          abertura = 1.0f; corpo = 1.0f;
          aioui_desenhar(1800u + (Uint32)(i * 10));
          kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
          assert(!lateral && foco == 1);
          kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
          assert(!lateral && foco == nLinhas() - 1);
          kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
          assert(!lateral && foco == 0);
          kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
          assert(lateral == 1 && railOriginPage == TITULO && railOriginFoco == 0);
          kev.key.keysym.sym = SDLK_ESCAPE; aioui_evento(&kev);
          assert(!lateral && pagina == TITULO && foco == 0 && railOriginPage == -1);
        }
        int origFoco = (pg == TITULO) ? (drawn ? 0 : 2) : 0;
        foco = origFoco; lateral = 0;
        if (drawn) {
          abertura = 1.0f; corpo = 1.0f;
          aioui_desenhar(1800u + (Uint32)(i * 10));
        }
        kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
        assert(lateral == 1 && railOriginPage == pg && railOriginFoco == origFoco);
        kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
        assert(lateral == 1 && railOriginPage == pg && railOriginFoco == origFoco);
        kev.key.keysym.sym = SDLK_RIGHT; aioui_evento(&kev);
        assert(lateral == 0 && pagina == pg && foco == origFoco && railOriginPage == -1);
        kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
        assert(lateral == 1 && railOriginPage == pg);
        int moveKey = (foco < 6) ? SDLK_DOWN : SDLK_UP;
        int expectRailFoco = foco + (moveKey == SDLK_DOWN ? 1 : -1);
        kev.key.keysym.sym = moveKey; aioui_evento(&kev);
        assert(lateral == 1 && foco == expectRailFoco && pagina == PAINEL + expectRailFoco);
        kev.key.keysym.sym = SDLK_ESCAPE; aioui_evento(&kev);
        assert(lateral == 0 && pagina == pg && foco == origFoco && railOriginPage == -1);
        kev.key.keysym.sym = SDLK_LEFT; aioui_evento(&kev);
        kev.key.keysym.sym = moveKey; aioui_evento(&kev);
        kev.key.keysym.sym = SDLK_RIGHT; aioui_evento(&kev);
        assert(lateral == 0 && pagina == PAINEL + expectRailFoco && railOriginPage == -1);
      }
    }
    #undef R2_OPEN
  }
  puts("aiostreams UI: setup, masked import, P2P, navigation, 429, search, lossless write/undo and profile isolation passed");
  return 0;
}
