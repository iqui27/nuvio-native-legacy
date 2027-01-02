#include "stub_perfisessao.h"
#include "../src/addons.c"
#include "../src/servidoresaddons.c"
#include <assert.h>

Uint32 SDL_GetTicks(void) { return 0; }
void addonstats_registrar(const char *nome, unsigned ms, int respondeu) {
  (void)nome; (void)ms; (void)respondeu;
}
void farol_ev(FarolMod m, int e, int s, int32_t a, int32_t b, const char *t) {
  (void)m; (void)e; (void)s; (void)a; (void)b; (void)t;
}
void stream_preparar_dica_p2p(const Stream *lista, int n) { (void)lista; (void)n; }
static int answer = 1, notices;
static int fakeServer(const char *id, const char *tipo, Stream **out) {
  assert(!strcmp(id, "tt1:1:2") && !strcmp(tipo, "series"));
  *out = answer > 0 ? calloc(1, sizeof **out) : NULL;
  if (*out) {
    strcpy((*out)->url, "http://127.0.0.1/episode.mp4");
    strcpy((*out)->provedor, "Fixture");
  }
  return answer;
}
int servidores_consultar(const char *id, const char *tipo, int (*cancel)(void *), void *ctx, Stream **out) {
  assert(!cancel || !cancel(ctx));
  return fakeServer(id, tipo, out);
}
int servidores_casamento_ativo(void) { return 1; }
struct SrvPreparo { int ok; };
SrvPreparo *servidores_preparo_capturar(void) {
  SrvPreparo *p = calloc(1, sizeof *p);
  if (p) p->ok = 1;
  return p;
}
int servidores_preparo_atual(const SrvPreparo *p) { return p != NULL && p->ok; }
void servidores_preparo_liberar(SrvPreparo *p) { free(p); }
int servidores_preparo_consultar(const SrvPreparo *p, const char *id, const char *tipo,
                                 int (*cancel)(void *), void *ctx, Stream **out) {
  assert(p && (!cancel || !cancel(ctx)));
  return fakeServer(id, tipo, out);
}
void servidores_marcar_visto(const char *id, const char *t, const VistoPar *p, int n, int v) {
  (void)id; (void)t; (void)p; (void)n; (void)v;
}
const char *i18n(const char *s) { return s; }
int srvidx_host_local(const char *url) { (void)url; return 1; }
uint64_t badges_detectar(const char *s) { (void)s; return 0; }
void debrid_contexto_capturar(DebridContexto *c) { memset(c, 0, sizeof *c); }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
char *rede_baixar(const char *url, int segundos) { (void)url; (void)segundos; assert(0); return NULL; }
int stream_extrair(const char *json, const char *nome, Stream **out) {
  (void)json; (void)nome; (void)out; assert(0); return 0;
}
const char *idcanal_longo(const char *id, char *out, size_t tam) { (void)out; (void)tam; return id; }
void fontefalha_addon_chave(const char *base, char *out, unsigned tam) { snprintf(out, tam, "%s", base); }
int jellyfin_legendas(const char *u, Legenda *o, int m, char *id, size_t t) { (void)u;(void)o;(void)m; if(id&&t)id[0]=0; return -1; }
int emby_legendas(const char *u, Legenda *o, int m, char *id, size_t t) { (void)u;(void)o;(void)m; if(id&&t)id[0]=0; return -1; }
int jellyfin_eh_sessao_url(const char *u) { (void)u; return 0; }
int emby_eh_sessao_url(const char *u) { (void)u; return 0; }
static int silentZero(const char *id, const char *t, int (*c)(void *), void *ctx, OrigemAviso a, void *u, void *out) {
  (void)id;(void)t;(void)c;(void)ctx;(void)a;(void)u; *(Stream **)out = NULL; return 0;
}

static void notice(void *u, int k, const char *nome, const char *id, int state,
                  const void *streams, int n) {
  (void)u;
  assert(k == ORIGEM_SERVIDOR && !strcmp(nome, "") && !strcmp(id, ""));
  ++notices;
  assert(state == (notices == 1 ? 1 : (answer < 0 ? 3 : 2)));
  if (notices == 1) assert(!streams && n == 0);
  else assert(n == answer && (answer <= 0 || streams));
}
int main(void) {
  servidores_ligar_aos_addons();
  AddonsConsulta *snapshot = addons_consulta_capturar();
  assert(snapshot && snapshot->nExtras == 1 && snapshot->extras[0].ops.consultar);
  Stream *out = NULL;
  int n;
  // Exercise fioUmaOrigem directly: answer == 0 with callbacks is complete (no server copy),
  // answer < 0 marks incomplete (P0 VOD cache/prefetch), and answer == 0 without callbacks
  // stays incomplete (R3 silent origin failure).
  for (answer = 1; answer >= -1; answer--) {
    PedidoExtra request = {.id = "tt1:1:2", .tipo = "series", .sessao = nv_perfil_sessao_ler()};
    UmaOrigem origin = {.pai = &request, .f = origensExtra[0]};
    out = NULL;
    fioUmaOrigem(&origin);
    assert(origin.n == answer && origin.avisos == 2);
    assert(atomic_load(&request.pendentes) == 0);
    assert(atomic_load(&request.incompleta) == (answer < 0 ? 1 : 0));
    free(origin.l);
  }
  { PedidoExtra req = {.id = "tt1:1:2", .tipo = "series", .sessao = nv_perfil_sessao_ler()};
    UmaOrigem org = {.pai = &req, .f = silentZero};
    fioUmaOrigem(&org);
    assert(org.n == 0 && org.avisos == 0 && atomic_load(&req.incompleta) == 1); }
  for (answer = 1; answer >= -1; answer--) {
    notices = 0;
    n = snapshot->extras[0].ops.consultar(snapshot->extras[0].dados,
        "tt1:1:2", "series", NULL, NULL, notice, NULL, &out);
    assert(n == answer && notices == 2);
    free(out);
  }
  addons_consulta_liberar(snapshot);
  puts("servidores_origem: PASS");
  return 0;
}
