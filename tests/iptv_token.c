// Stalker, Xtream e M3U com a sessao mudando no meio de um pedido, em cada
// requisicao. Token renovado (mesma conta e perfil): o pedido termina igual.
// Outra conta, outro perfil ou sair: termina sem nada e sem reuso.
#include "xtream.h"
#include "m3u.h"
#include "stalker.h"
#include "dados.h"
#include "rede.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXIGE(c) do { if (!(c)) { fprintf(stderr, "FALHOU %s:%d [%s, pedido %d] %s\n", \
  __FILE__, __LINE__, nomes[evento], quando, #c); exit(1); } } while (0)

enum { NADA, RENOVA, CONTA, PERFIL, SAI, EVENTOS };
static const char *nomes[] = { "sem troca", "token renovado", "outra conta", "outro perfil", "sair" };
static int evento, quando, pedidos, handshakes, paginas, listasXt, cancelou, recusa;
static char ultimaUrl[2048], ultimoAuth[200], ultimoMac[200];

// --- dono (a mesma regra de perfis.c) -----------------------------------------
static int perfil = 1;
static uint64_t sessao = 1, base = 1;
int perfis_ativo(void) { return perfil; }
uint64_t perfis_sessao_geracao(void) { return sessao; }
int perfis_sessao_atual(uint64_t g) { return g == sessao; }
int perfis_sessao_travar(uint64_t g) { return g == sessao; }
int perfis_sessao_tentar(uint64_t g) { return g == sessao; }
void perfis_sessao_destravar(void) {}
uint64_t perfis_fonte_base(void) { return base; }
int perfis_fonte_atual(uint64_t g) { return g >= base && g <= sessao; }
int perfis_fonte_travar(uint64_t g) { return perfis_fonte_atual(g); }
int ajustes_livetv_formato(void) { return 0; }

// --- disco -------------------------------------------------------------------
static struct { char nome[128], *corpo; } disco[32];
static int acha(const char *nome) {
  for (int i = 0; i < 32; i++) if (disco[i].corpo && !strcmp(disco[i].nome, nome)) return i;
  return -1;
}
char *dados_ler(const char *nome) { int i = acha(nome); return i < 0 ? NULL : strdup(disco[i].corpo); }
int dados_apagar(const char *nome) {
  int i = acha(nome);
  if (i < 0) return 0;
  free(disco[i].corpo); disco[i].corpo = NULL; return 1;
}
int dados_gravar(const char *nome, const char *corpo) {
  dados_apagar(nome);
  for (int i = 0; i < 32; i++) if (!disco[i].corpo) {
    snprintf(disco[i].nome, sizeof disco[i].nome, "%s", nome); disco[i].corpo = strdup(corpo); return 1;
  }
  abort();
}
int dados_gravar_leve(const char *nome, const char *corpo) { return dados_gravar(nome, corpo); }
char *dados_caminho(char *out, unsigned n, const char *nome) { (void)out; (void)n; (void)nome; return NULL; }
static void limparDisco(void) {
  for (int i = 0; i < 32; i++) { free(disco[i].corpo); disco[i].corpo = NULL; }
}
static void invalidar(void) { stalker_fontes_invalidar(); xtream_fontes_invalidar(); m3u_fontes_invalidar(); }

// --- rede --------------------------------------------------------------------
static void passaPedido(const char *url) {
  snprintf(ultimaUrl, sizeof ultimaUrl, "%s", url);
  if (++pedidos != quando || evento == NADA) return;
  sessao++;
  if (evento != RENOVA) base = sessao;
  if (evento == PERFIL) perfil = 2;
  if (evento == SAI) { limparDisco(); invalidar(); }
  // Outro fio (Ajustes, guia) le o cadastro logo depois da troca.
  stalker_configurado(); xtream_configurado(); m3u_configurado();
}
char *rede_baixar_com(const char *url, int s, const char *const *cab) {
  (void)s;
  ultimoAuth[0] = 0;
  for (int i = 0; cab && cab[i]; i++) {
    if (!strncmp(cab[i], "Authorization:", 14)) snprintf(ultimoAuth, sizeof ultimoAuth, "%s", cab[i]);
    if (!strncmp(cab[i], "Cookie:", 7)) snprintf(ultimoMac, sizeof ultimoMac, "%s", cab[i]);
  }
  passaPedido(url);
  if (recusa && strstr(url, "action=")) return NULL;   // portal que nao responde em rota nenhuma
  if (strstr(url, "action=handshake")) {
    char r[80]; snprintf(r, sizeof r, "{\"js\":{\"token\":\"T%d\"}}", ++handshakes); return strdup(r);
  }
  if (strstr(url, "action=get_profile")) return strdup("{\"js\":{}}");
  if (strstr(url, "action=get_genres")) return strdup("{\"js\":[{\"id\":\"1\",\"title\":\"News\"}]}");
  if (strstr(url, "action=get_ordered_list")) {
    paginas++;
    if (strstr(url, "&p=1")) return strdup("{\"js\":{\"data\":[{\"id\":\"6\",\"name\":\"Six\",\"cmd\":\"ffmpeg http://x/6\"}]}}");
    if (strstr(url, "&p=2")) return strdup("{\"js\":{\"data\":[{\"id\":\"7\",\"name\":\"Seven\",\"cmd\":\"ffmpeg http://x/7\"}]}}");
    return strdup("{\"js\":{\"data\":[]}}");
  }
  if (strstr(url, "action=create_link")) return strdup("{\"js\":{\"cmd\":\"ffmpeg https://portal.invalid/play\"}}");
  return NULL;
}
char *rede_baixar_st_retry(const char *url, int s, const char *const *cab, int *st, int *retry) {
  (void)s; (void)cab;
  *st = 200; *retry = 0;
  passaPedido(url);
  if (strstr(url, "get_live_categories")) return strdup("[{\"category_id\":1,\"category_name\":\"News\"}]");
  if (strstr(url, "get_live_streams")) { listasXt++; return strdup("[{\"stream_id\":7,\"name\":\"News\",\"category_id\":1}]"); }
  if (strstr(url, "get_vod_info")) return strdup("{\"info\":{}}");
  return strdup("{\"user_info\":{\"auth\":1,\"status\":\"Active\",\"max_connections\":\"1\"}}");
}
char *rede_baixar_bin_medido_controle(const char *url, int s, const char *const *cab, const RedeControle *ctl,
                                      long *n, RedeMedida *med) {
  static const char corpo[] = "#EXTM3U\n#EXTINF:-1 tvg-id=\"one\",One\nhttps://cdn.invalid/one.ts\n";
  (void)s; (void)cab;
  passaPedido(url);
  if (ctl->cancelado && *ctl->cancelado) { cancelou++; return NULL; }
  med->status = 200; *n = (long)strlen(corpo);
  return strdup(corpo);
}

// --- casos -------------------------------------------------------------------
static void comecar(int ev, int q) {
  evento = NADA; quando = 0;
  limparDisco(); perfil = 1; base = ++sessao; invalidar();
  EXIGE(stalker_conta_definir("portal.invalid", "00:1a:79:00:00:01"));
  EXIGE(xtream_conta_definir("http://painel.invalid", "ana", "x"));
  EXIGE(m3u_conta_definir("https://lista.invalid/a.m3u", ""));
  pedidos = handshakes = paginas = listasXt = cancelou = 0;
  evento = ev; quando = q;
}
static int nada(const StalkerCanal *c, void *u) { (void)c; ++*(int *)u; return 1; }
static int nadaXt(const XtreamItem *c, void *u) { (void)c; ++*(int *)u; return 1; }

// Quantos pedidos o caso faz sem troca nenhuma: a troca passa por todos.
static int stalkerResolve(int ev, int q, int comTabela) {
  char url[1024] = "sujo";
  comecar(NADA, 0);
  if (comTabela) { StalkerCanal c[4]; EXIGE(stalker_canais(c, 4) == 2); pedidos = 0; }
  evento = ev; quando = q;
  int ok = stalker_resolver_sessao("stalker:7", url, sizeof url, sessao);
  if (ev <= RENOVA) {
    EXIGE(ok && !strcmp(url, "https://portal.invalid/play"));
    EXIGE(handshakes == 1);                       // o token do portal continua o mesmo
    EXIGE(!strcmp(ultimoAuth, "Authorization: Bearer T1"));
  } else {
    EXIGE(!ok && (!url[0] || !strcmp(url, "sujo")));
    EXIGE(pedidos == q);                          // nada sai depois da troca
    int feitos = handshakes;
    if (ev == CONTA) {
      // Mesmo numero de perfil, outro dono: token e tabela nao passam adiante.
      evento = NADA;
      EXIGE(stalker_conta_definir("outro.invalid", "00:1a:79:00:00:02"));
      EXIGE(stalker_resolver_sessao("stalker:7", url, sizeof url, sessao));
      EXIGE(handshakes == feitos + 1 && strstr(ultimaUrl, "outro.invalid") && strstr(ultimoMac, "00:02"));
    } else EXIGE(!stalker_configurado() && !stalker_resolver_sessao("stalker:7", url, sizeof url, sessao));
  }
  return pedidos;
}
static void stalkerCasos(void) {
  for (int tabela = 0; tabela < 2; tabela++) {
    int n = stalkerResolve(NADA, 0, tabela);
    EXIGE(n == (tabela ? 1 : 6));
    for (int ev = RENOVA; ev < EVENTOS; ev++)
      for (int q = 1; q <= n; q++) stalkerResolve(ev, q, tabela);
  }
  // Renovado entre dois canais: token do portal, tabela e cadastro seguem.
  char url[1024];
  stalkerResolve(NADA, 0, 1);
  pedidos = 0; sessao++;
  EXIGE(stalker_resolver_sessao("stalker:7", url, sizeof url, sessao) && pedidos == 1 && handshakes == 1);
  EXIGE(stalker_conta_definir("novo.invalid", "00:1a:79:00:00:03"));
  EXIGE(!strcmp(stalker_portal_curto(), "novo.invalid"));
  // Outra conta com o mesmo cadastro no disco: handshake de novo.
  stalkerResolve(NADA, 0, 1);
  base = ++sessao;
  EXIGE(stalker_resolver_sessao("stalker:7", url, sizeof url, sessao) && handshakes == 2);
  // A varredura do guia para na renovacao: a carga nova espera esta sair.
  int vistos = 0;
  comecar(RENOVA, 4);                             // handshake, perfil, generos, pagina 1
  EXIGE(!stalker_canais_cb_sessao(nada, &vistos, sessao) && paginas == 1);
  // Renovado no meio da procura da rota: nenhuma outra rota e tentada pela
  // varredura vencida. Quem resolve um canal continua procurando.
  for (int q = 1; q <= 3; q++) {
    comecar(RENOVA, q); recusa = 1;
    EXIGE(!stalker_canais_cb_sessao(nada, &vistos, sessao) && pedidos == q);
    comecar(RENOVA, q);
    EXIGE(!stalker_resolver_sessao("stalker:7", url, sizeof url, sessao) && pedidos > 3);
    recusa = 0;
  }
  // Renovado durante o handshake aceito: o token fica guardado, os generos nao saem.
  comecar(RENOVA, 1);
  EXIGE(!stalker_canais_cb_sessao(nada, &vistos, sessao) && pedidos == 2);
  EXIGE(stalker_resolver_sessao("stalker:7", url, sizeof url, sessao) && handshakes == 1);
}

static void xtreamCasos(void) {
  XtreamConta c;
  int st;
  char *r;
  for (int ev = NADA; ev < EVENTOS; ev++) {
    comecar(ev, 1);
    r = xtream_consultar_salvo("get_vod_info&vod_id=3", 5, &st);
    EXIGE(ev <= RENOVA ? r && st == 200 : !r); free(r);
    comecar(ev, 1);
    r = xtream_consultar("http://painel.invalid", "ana", "x", "get_vod_info&vod_id=3", 5, &st);
    EXIGE(ev <= RENOVA ? r && st == 200 : !r); free(r);
    comecar(ev, 1);
    r = xtream_consultar_metadata("http://painel.invalid", "ana", "x", "get_vod_info&vod_id=3", 5, &st);
    EXIGE(ev <= RENOVA ? r && st == 200 : !r); free(r);
    comecar(ev, 1);
    int ok = xtream_conta_ler(&c);
    if (ev <= RENOVA) {
      EXIGE(ok && c.valido && xtream_conta(&c) && c.maxConexoes == 1);
      sessao++; EXIGE(xtream_conta(&c) && xtream_conexoes_limitadas());
      EXIGE(xtream_conta_definir("http://novo.invalid", "bia", "y") && !xtream_conta(&c));
    } else {
      EXIGE(!ok && !xtream_conta(&c) && !xtream_conexoes_limitadas());
      if (ev != CONTA) EXIGE(!xtream_configurado());
    }
  }
  for (int q = 1; q <= 2; q++) {                  // conta, categorias: nao baixa a lista
    int vistos = 0;
    comecar(RENOVA, q);
    EXIGE(!xtream_canais_cb_sessao(NULL, nadaXt, &vistos, NULL, sessao) && !vistos && !listasXt && pedidos == q);
  }
}

static void m3uCasos(void) {
  M3uCanal c[4];
  char id[80], url[1024];
  comecar(NADA, 0);
  EXIGE(m3u_canais_sessao(c, 4, sessao) == 1);
  snprintf(id, sizeof id, "%s", c[0].id);
  for (int ev = NADA; ev < EVENTOS; ev++) for (int renovar = 0; renovar < 2; renovar++) {
    comecar(ev, 1);
    int ok = m3u_resolver_sessao(id, url, sizeof url, sessao, renovar);
    if (ev <= RENOVA) {
      EXIGE(ok && !cancelou && !strcmp(url, "https://cdn.invalid/one.ts"));
      sessao++;                                   // renovado depois: a lista fica em memoria
      EXIGE(m3u_resolver_sessao(id, url, sizeof url, sessao, 0) && pedidos == 1);
      EXIGE(m3u_definir_lista("https://lista.invalid/b.m3u"));
      m3u_esquecer(); EXIGE(!m3u_configurado());
    } else {
      EXIGE(!ok && !url[0]);
      if (ev == CONTA) {                          // a lista do dono anterior nao fica em memoria
        evento = NADA; pedidos = 0;
        EXIGE(m3u_resolver_sessao(id, url, sizeof url, sessao, 0) && pedidos == 1);
      } else EXIGE(!m3u_configurado() && !m3u_resolver_sessao(id, url, sizeof url, sessao, 0));
    }
  }
}

int main(int argc, char **argv) {
  const char *so = argc > 1 ? argv[1] : "";
  if (!*so || !strcmp(so, "stalker")) stalkerCasos();
  if (!*so || !strcmp(so, "xtream")) xtreamCasos();
  if (!*so || !strcmp(so, "m3u")) m3uCasos();
  limparDisco();
  puts("iptv_token: ok");
  return 0;
}
