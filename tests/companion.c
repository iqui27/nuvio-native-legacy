/* Nuvio Companion — unit, async integration, UI interaction, and WASM queue cap tests. */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef TESTE_MOTOR

#include "../src/companion.h"
#include "../src/js.h"

static void testar_dedup_e_privacidade(void) {
  CompMotor m;
  CompEstadoTela st;
  CompCmd cmd;
  char buf[1536];
  char q[COMP_CONSULTA_MAX];
  int i, mudou;

  comp_motor_iniciar(&m, 0x12345678u);
  comp_motor_marcar_ws_aberto(&m, 1);

  memset(&st, 0, sizeof st);
  snprintf(st.tela, sizeof st.tela, "%s", "player");
  st.perfil = 1;
  snprintf(st.perfilNome, sizeof st.perfilNome, "%s", "Henrique");
  snprintf(st.titulo, sizeof st.titulo, "%s", "Matrix");
  snprintf(st.ep, sizeof st.ep, "%s", "F1");
  snprintf(st.imdb, sizeof st.imdb, "%s", "tt0133093");
  snprintf(st.poster, sizeof st.poster, "%s", "https://img/p.jpg");
  st.tocando = 1;
  st.pos = 10;
  st.dur = 7200;

  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.estadoSujo == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(m.estadoSujo == 0);
  assert(strstr(buf, "\"t\":\"estado\"") != NULL);
  assert(strstr(buf, "\"titulo\":\"Matrix\"") != NULL);

  /* Continuous playback ticks on `pos` MUST NOT mark state dirty or resend WS. */
  for (i = 11; i <= 300; i++) {
    st.pos = i;
    mudou = comp_motor_publicar_estado(&m, &st);
    assert(mudou == 0);
    assert(m.estadoSujo == 0);
    assert(m.estado.pos == i);
  }

  /* Changing discrete field (pause or subtitle) emits immediately with latest pos. */
  st.tocando = 0;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"tocando\":0") != NULL);
  assert(strstr(buf, "\"pos\":300") != NULL);

  /* Switch to active search and enqueue valid search + cmd at geracao 1. */
  memset(&st, 0, sizeof st);
  snprintf(st.tela, sizeof st.tela, "%s", "busca");
  st.perfil = 1;
  snprintf(st.perfilNome, sizeof st.perfilNome, "%s", "Henrique");
  snprintf(st.consulta, sizeof st.consulta, "%s", "segredo");
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 1u);

  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"matrix\"}",
         80) == 1);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"op\":\"play\"}",
         76) == 1);
  assert(m.temBusca == 1);
  assert(m.cmdN == 1);

  /* Enter profile choice -> bumps geracao (1 -> 2), clears queues, scrubs consulta/titulo. */
  st.emEscolha = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 2u);
  assert(m.temBusca == 0);
  assert(m.cmdN == 0);
  assert(m.estado.consulta[0] == '\0');
  assert(comp_motor_pegar_busca(&m, q, sizeof q) == 0);
  assert(comp_motor_pegar_cmd(&m, &cmd) == 0);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"tela\":\"escolha\"") != NULL);
  assert(strstr(buf, "\"geracao\":2") != NULL);
  assert(strstr(buf, "\"consulta\":\"\"") != NULL);
  assert(strstr(buf, "segredo") == NULL);

  /* Old generation WS message (geracao=1) and restricted generation WS message MUST be ignored. */
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"x\"}",
         76) == 0);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":2,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"y\"}",
         76) == 0);
  assert(comp_motor_pegar_busca(&m, q, sizeof q) == 0);

  /* Toggle to PIN screen -> bumps geracao (2 -> 3) and keeps scrubbed. */
  st.emEscolha = 0;
  st.pinAtivo = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 3u);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"tela\":\"pin\"") != NULL);
  assert(strstr(buf, "\"geracao\":3") != NULL);

  /* Toggle to Kids profile -> bumps geracao (3 -> 4). */
  st.pinAtivo = 0;
  st.infantil = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 4u);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":4,\"celId\":\"c1\",\"op\":\"assistir\",\"imdb\":\"tt1\"}",
         76) == 0);

  /* Return to unlocked adult profile -> bumps geracao (4 -> 5), stale gen 4 rejected, gen 5 works. */
  st.infantil = 0;
  st.perfil = 2;
  snprintf(st.tela, sizeof st.tela, "%s", "busca");
  snprintf(st.consulta, sizeof st.consulta, "%s", "");
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 5u);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":4,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"old\"}",
         77) == 0);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":5,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"dune\"}",
         78) == 1);
  assert(comp_motor_pegar_busca(&m, q, sizeof q) == 1);
  assert(strcmp(q, "dune") == 0);
}

static void testar_foco_unico_pareamento_revogar(void) {
  CompMotor m;
  CompConfirmacao cf;
  CompCmd cmd;
  char q[COMP_CONSULTA_MAX];
  char buf[512];
  int i, emFocoCount;

  comp_motor_iniciar(&m, 0xabcdef01u);

  /* Presence with 2 phones: only c1 holds keyboard focus. */
  const char *p1 =
      "{\"t\":\"presenca\",\"geracao\":1,\"conectados\":2,\"focoCelId\":\"c1\",\"focoNome\":\"iPhone\","
      "\"celulares\":["
      "{\"celId\":\"c1\",\"nome\":\"iPhone\",\"escopo\":\"perfil\",\"perfilDono\":0,\"pendente\":0,\"on\":1,\"visivel\":1},"
      "{\"celId\":\"c2\",\"nome\":\"Pixel\",\"escopo\":\"casa\",\"perfilDono\":0,\"pendente\":0,\"on\":1,\"visivel\":0}"
      "]}";
  assert(comp_motor_receber_ws(&m, p1, strlen(p1)) == 1);
  assert(m.conectados == 2);
  assert(m.nDisps == 2);
  assert(strcmp(m.focoCelId, "c1") == 0);
  emFocoCount = 0;
  for (i = 0; i < m.nDisps; i++) emFocoCount += m.disps[i].emFoco;
  assert(emFocoCount == 1);
  assert(m.disps[0].emFoco == 1 && m.disps[1].emFoco == 0);

  /* Unfocused c2 text is ignored while c1 holds focus. */
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c2\",\"celNome\":\"Pixel\",\"q\":\"nao\"}",
         78) == 0);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"iPhone\",\"q\":\"sim\"}",
         79) == 1);
  assert(comp_motor_pegar_busca(&m, q, sizeof q) == 1);
  assert(strcmp(q, "sim") == 0);

  /* Switch focus to c2 -> c1 loses focus immediately, only c2 has emFoco. */
  const char *p2 =
      "{\"t\":\"presenca\",\"geracao\":1,\"conectados\":2,\"focoCelId\":\"c2\",\"focoNome\":\"Pixel\","
      "\"celulares\":["
      "{\"celId\":\"c1\",\"nome\":\"iPhone\",\"escopo\":\"perfil\",\"perfilDono\":0,\"pendente\":0,\"on\":1,\"visivel\":1},"
      "{\"celId\":\"c2\",\"nome\":\"Pixel\",\"escopo\":\"casa\",\"perfilDono\":0,\"pendente\":0,\"on\":1,\"visivel\":1}"
      "]}";
  assert(comp_motor_receber_ws(&m, p2, strlen(p2)) == 1);
  assert(strcmp(m.focoCelId, "c2") == 0);
  emFocoCount = 0;
  for (i = 0; i < m.nDisps; i++) emFocoCount += m.disps[i].emFoco;
  assert(emFocoCount == 1);
  assert(m.disps[0].emFoco == 0 && m.disps[1].emFoco == 1);

  /* Pairing pending -> accept -> added, refuse -> discarded. */
  m.par.estado = COMP_PAR_PRONTO;
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"parear_pendente\",\"celId\":\"c3\",\"nome\":\"Galaxy\",\"escopo\":\"casa\",\"perfilDono\":0}",
         95) == 1);
  assert(m.par.estado == COMP_PAR_PENDENTE);
  assert(comp_motor_pegar_confirmacao(&m, &cf) == 1);
  assert(strcmp(cf.celId, "c3") == 0 && cf.escopoCasa == 1);
  assert(comp_motor_decidir_pareamento(&m, "c3", 1) == 1);
  assert(m.par.estado == COMP_PAR_CONFIRMADO);
  assert(m.nDisps == 3);
  assert(comp_motor_gerar_decisao_json("c3", 1, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"t\":\"parear_decisao\"") != NULL);

  m.par.estado = COMP_PAR_PRONTO;
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"parear_pendente\",\"celId\":\"c4\",\"nome\":\"Intruso\",\"escopo\":\"perfil\",\"perfilDono\":0}",
         98) == 1);
  assert(comp_motor_decidir_pareamento(&m, "c4", 0) == 1);
  assert(m.par.estado == COMP_PAR_RECUSADO);
  for (i = 0; i < m.nDisps; i++) assert(strcmp(m.disps[i].celId, "c4") != 0);

  /* Revoke focused c2 -> removed and focus cleared. */
  assert(comp_motor_marcar_revogado(&m, "c2") == 1);
  assert(m.focoCelId[0] == '\0');
  for (i = 0; i < m.nDisps; i++) assert(strcmp(m.disps[i].celId, "c2") != 0);

  /* Commands + sala ticket + push result parsing. */
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"iPhone\",\"op\":\"seek_rel\",\"delta\":-10}",
         92) == 1);
  assert(comp_motor_pegar_cmd(&m, &cmd) == 1);
  assert(cmd.tipo == COMP_CMD_SEEK_REL && cmd.delta == -10);

  assert(comp_motor_gerar_sala_bilhete_json("S1", "445566", NULL, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"t\":\"sala_bilhete\"") != NULL && strstr(buf, "445566") != NULL);

  {
    char cId[COMP_ID_MAX], mot[32];
    assert(comp_motor_receber_ws(&m,
           "{\"t\":\"push_resultado\",\"suprimido\":1,\"enviadosWs\":1,\"dispararPush\":0,\"celId\":\"c1\",\"motivo\":\"chamar_busca\"}",
           115) == 1);
    assert(comp_motor_consumir_push(&m, cId, sizeof cId, mot, sizeof mot) == 0);
    assert(comp_motor_receber_ws(&m,
           "{\"t\":\"push_resultado\",\"suprimido\":0,\"enviadosWs\":0,\"dispararPush\":1,\"celId\":\"c1\",\"motivo\":\"chamar_central\"}",
           117) == 1);
    assert(comp_motor_consumir_push(&m, cId, sizeof cId, mot, sizeof mot) == 1);
    assert(strcmp(cId, "c1") == 0 && strcmp(mot, "chamar_central") == 0);
  }
}

static void testar_backoff_limites(void) {
  CompMotor a, b;
  int i, diferenca = 0;

  comp_motor_iniciar(&a, 0x11111111u);
  comp_motor_iniciar(&b, 0x98765432u);

  for (i = 0; i < 20; i++) {
    uint32_t da = comp_motor_agendar_reconexao(&a, 1000u);
    uint32_t db = comp_motor_agendar_reconexao(&b, 1000u);
    assert(da >= COMP_BACKOFF_MIN_MS && da <= COMP_BACKOFF_MAX_MS);
    assert(db >= COMP_BACKOFF_MIN_MS && db <= COMP_BACKOFF_MAX_MS);
    if (i == 0) {
      assert(da >= 1000u && da <= 1350u);
    }
    if (i >= 6) {
      assert(da == COMP_BACKOFF_MAX_MS);
      assert(db == COMP_BACKOFF_MAX_MS);
    }
    if (da != db) diferenca = 1;
  }
  assert(diferenca == 1);

  comp_motor_resetar_backoff(&a);
  {
    uint32_t d = comp_motor_agendar_reconexao(&a, 50000u);
    assert(d >= 1000u && d <= 1350u);
    assert(a.aguardandoRecon == 1 && a.reconectarEmMs == 50000u + d);
  }
}

int main(void) {
  testar_dedup_e_privacidade();
  testar_foco_unico_pareamento_revogar();
  testar_backoff_limites();
  printf("companion_motor: ok\n");
  return 0;
}

#elif defined(TESTE_CLIENTE)

#include <pthread.h>
#include <unistd.h>
#include "../src/companion.h"
#include "../src/dados.h"
#include "../src/discordws.h"
#include "../src/idioma.h"
#include "../src/nvbackend.h"
#include "../src/perfilinfantil.h"
#include "../src/perfis.h"
#include "../src/recomenda.h"
#include "../src/rede.h"
#include "../src/sessao.h"

/* --- Mocks for client integration test ---------------------------------- */
static pthread_mutex_t mkMtx = PTHREAD_MUTEX_INITIALIZER;
static char mkDisk[8][2][512];
static int  mkDiskN = 0;
static int  mkGravacoes = 0;

static char mkRecUrl[256] = "https://rec.local";
static int  mkSessaoLogada = 1;
static int  mkPerfilAtivo = 0;
static int  mkPrecisaEscolher = 0;
static int  mkInfantil = 0;

static int  mkHttpSessaoCnt = 0;
static int  mkHttpParearIniCnt = 0;
static int  mkHttpPushCnt = 0;
static int  mkHttpRevogarCnt = 0;
static int  mkParearErroStatus = 0;
static char mkUltimoPushBody[1024];

struct DiscordWs {
  int  estado;
  int  codigo;
  char rx[16][512];
  int  rxN;
  char tx[16][1024];
  int  txN;
};
static DiscordWs *mkWsAtual = NULL;
static int mkWsAberturas = 0;
static char mkUltimaWsUrl[512];

static void mk_reset_mocks(int limparDisco) {
  pthread_mutex_lock(&mkMtx);
  if (limparDisco) {
    memset(mkDisk, 0, sizeof mkDisk);
    mkDiskN = 0;
  }
  mkGravacoes = 0;
  mkHttpSessaoCnt = 0;
  mkHttpParearIniCnt = 0;
  mkHttpPushCnt = 0;
  mkHttpRevogarCnt = 0;
  mkParearErroStatus = 0;
  mkUltimoPushBody[0] = '\0';
  mkWsAtual = NULL;
  mkWsAberturas = 0;
  mkUltimaWsUrl[0] = '\0';
  pthread_mutex_unlock(&mkMtx);
}

static const char *mk_disk_get(const char *nome) {
  int i;
  for (i = 0; i < mkDiskN; i++) {
    if (strcmp(mkDisk[i][0], nome) == 0) return mkDisk[i][1];
  }
  return NULL;
}

char *dados_ler(const char *nome) {
  const char *v;
  char *out = NULL;
  pthread_mutex_lock(&mkMtx);
  v = mk_disk_get(nome);
  if (v) {
    out = (char *)malloc(strlen(v) + 1);
    if (out) strcpy(out, v);
  }
  pthread_mutex_unlock(&mkMtx);
  return out;
}

int dados_gravar(const char *nome, const char *conteudo) {
  int i;
  pthread_mutex_lock(&mkMtx);
  mkGravacoes++;
  for (i = 0; i < mkDiskN; i++) {
    if (strcmp(mkDisk[i][0], nome) == 0) {
      snprintf(mkDisk[i][1], sizeof mkDisk[i][1], "%s", conteudo ? conteudo : "");
      pthread_mutex_unlock(&mkMtx);
      return 1;
    }
  }
  if (mkDiskN < 8) {
    snprintf(mkDisk[mkDiskN][0], sizeof mkDisk[0][0], "%s", nome);
    snprintf(mkDisk[mkDiskN][1], sizeof mkDisk[0][1], "%s", conteudo ? conteudo : "");
    mkDiskN++;
  }
  pthread_mutex_unlock(&mkMtx);
  return 1;
}

int dados_apagar(const char *nome) {
  int i, w = 0;
  pthread_mutex_lock(&mkMtx);
  for (i = 0; i < mkDiskN; i++) {
    if (strcmp(mkDisk[i][0], nome) != 0) {
      if (w != i) memcpy(mkDisk[w], mkDisk[i], sizeof mkDisk[0]);
      w++;
    }
  }
  mkDiskN = w;
  pthread_mutex_unlock(&mkMtx);
  return 1;
}
void dados_sincronizar_logo(void) {}

size_t nv_rec_url_copiar(char *dst, size_t tam) {
  if (!dst || !tam || !mkRecUrl[0]) { if (dst && tam) dst[0] = '\0'; return 0; }
  snprintf(dst, tam, "%s", mkRecUrl);
  return strlen(dst);
}
int nv_rec_url_ativo(void) { return mkRecUrl[0] != '\0'; }

int sessao_logada(void) { return mkSessaoLogada; }
const char *sessao_usuario(void) { return "user1"; }
int sessao_token_copiar(char *dst, size_t n) {
  if (!mkSessaoLogada || !dst || n == 0) return 0;
  snprintf(dst, n, "%s", "tok-teste-jwt");
  return 1;
}

int recomenda_ativo(void) { return 0; }
const char *recomenda_meu_id(void) { return "u1"; }
int recomenda_cabecalhos(const char **cab, char *aut, size_t na, char *via, size_t nv,
                         char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np;
  return 0;
}

int perfis_ativo(void) { return mkPerfilAtivo; }
int perfis_precisa_escolher(void) { return mkPrecisaEscolher; }
int perfil_infantil_ativo(void) { return mkInfantil; }
const char *i18n(const char *s) { return s; }

DiscordWs *dws_abrir(const char *url) {
  DiscordWs *w = (DiscordWs *)calloc(1, sizeof *w);
  pthread_mutex_lock(&mkMtx);
  mkWsAberturas++;
  snprintf(mkUltimaWsUrl, sizeof mkUltimaWsUrl, "%s", url ? url : "");
  w->estado = DWS_ABERTO;
  mkWsAtual = w;
  pthread_mutex_unlock(&mkMtx);
  return w;
}
int dws_estado(DiscordWs *w) { return w ? w->estado : DWS_CAIU; }
int dws_codigo_fechamento(DiscordWs *w) { return w ? w->codigo : 0; }
int dws_enviar(DiscordWs *w, const char *texto) {
  if (!w || w->estado != DWS_ABERTO || !texto) return -1;
  pthread_mutex_lock(&mkMtx);
  if (w->txN < 16) snprintf(w->tx[w->txN++], sizeof w->tx[0], "%s", texto);
  pthread_mutex_unlock(&mkMtx);
  return 0;
}
char *dws_receber(DiscordWs *w) {
  char *out = NULL;
  pthread_mutex_lock(&mkMtx);
  if (w && w->rxN > 0) {
    out = (char *)malloc(strlen(w->rx[0]) + 1);
    if (out) strcpy(out, w->rx[0]);
    if (w->rxN > 1) memmove(&w->rx[0], &w->rx[1], (size_t)(w->rxN - 1) * sizeof w->rx[0]);
    w->rxN--;
  }
  pthread_mutex_unlock(&mkMtx);
  return out;
}
void dws_fechar(DiscordWs *w) {
  pthread_mutex_lock(&mkMtx);
  if (mkWsAtual == w) mkWsAtual = NULL;
  pthread_mutex_unlock(&mkMtx);
  free(w);
}

static void mk_ws_injetar(const char *msg) {
  pthread_mutex_lock(&mkMtx);
  if (mkWsAtual && mkWsAtual->rxN < 16)
    snprintf(mkWsAtual->rx[mkWsAtual->rxN++], sizeof mkWsAtual->rx[0], "%s", msg);
  pthread_mutex_unlock(&mkMtx);
}

int rede_pedir(const RedePedido *p, RedeResposta *out) {
  const char *resp = "{\"ok\":1}";
  memset(out, 0, sizeof *out);
  pthread_mutex_lock(&mkMtx);
  if (strstr(p->url, "/v1/companion/tv/sessao")) {
    mkHttpSessaoCnt++;
    if (mk_disk_get("companion-ativo.txt") && mk_disk_get("companion-ativo.txt")[0] == '1') {
      resp = "{\"ok\":1,\"ws\":\"wss://j.local/tv/ws\",\"bilhete\":\"bilhete-tv-2\","
             "\"web\":\"https://j.local/c\",\"dispositivos\":[{\"celId\":\"cel1\",\"nome\":\"iPhone\","
             "\"escopo\":\"perfil\",\"perfilDono\":0,\"estado\":\"ativo\",\"pushAtivo\":1,\"vistoEm\":100}]}";
    } else {
      resp = "{\"ok\":1,\"ws\":\"wss://j.local/tv/ws\",\"bilhete\":\"bilhete-tv-1\","
             "\"web\":\"https://j.local/c\",\"dispositivos\":[]}";
    }
  } else if (strstr(p->url, "/v1/companion/parear/iniciar")) {
    mkHttpParearIniCnt++;
    if (mkParearErroStatus == 404) {
      out->status = 404;
      resp = "{\"erro\":\"rota desconhecida\"}";
      out->n_corpo = strlen(resp);
      out->corpo = (char *)malloc(out->n_corpo + 1);
      strcpy(out->corpo, resp);
      pthread_mutex_unlock(&mkMtx);
      return 0;
    }
    if (mkParearErroStatus == 429) {
      out->status = 429;
      resp = "{\"erro\":\"limite\"}";
      out->n_corpo = strlen(resp);
      out->corpo = (char *)malloc(out->n_corpo + 1);
      strcpy(out->corpo, resp);
      pthread_mutex_unlock(&mkMtx);
      return 0;
    }
    resp = "{\"ok\":1,\"codigo\":\"483921\",\"url\":\"https://j.local/c/483921\","
           "\"pagina\":\"https://j.local/c\",\"expira\":300}";
  } else if (strstr(p->url, "/v1/companion/parear/confirmar")) {
    resp = "{\"ok\":1,\"estado\":\"ativo\"}";
  } else if (strstr(p->url, "/v1/companion/dispositivos/revogar")) {
    mkHttpRevogarCnt++;
    resp = "{\"ok\":1}";
  } else if (strstr(p->url, "/v1/companion/dispositivos")) {
    if (mkHttpRevogarCnt > 0) {
      resp = "{\"ok\":1,\"dispositivos\":[]}";
    } else {
      resp = "{\"ok\":1,\"dispositivos\":[{\"celId\":\"cel1\",\"nome\":\"iPhone\","
             "\"escopo\":\"perfil\",\"perfilDono\":0,\"estado\":\"ativo\",\"pushAtivo\":1,\"vistoEm\":100}]}";
    }
  } else if (strstr(p->url, "/v1/companion/push/chamar")) {
    mkHttpPushCnt++;
    if (p->corpo) snprintf(mkUltimoPushBody, sizeof mkUltimoPushBody, "%s", (const char *)p->corpo);
    resp = "{\"ok\":1,\"enviados\":1}";
  }
  out->status = 200;
  out->n_corpo = strlen(resp);
  out->corpo = (char *)malloc(out->n_corpo + 1);
  strcpy(out->corpo, resp);
  pthread_mutex_unlock(&mkMtx);
  return 0;
}

void rede_resposta_limpar(RedeResposta *r) {
  if (!r) return;
  free(r->corpo);
  r->corpo = NULL;
  r->n_corpo = 0;
}

static void rodar_frames(uint32_t agora, int n) {
  int i;
  for (i = 0; i < n; i++) {
    companion_atualizar(agora + (uint32_t)(i * 16));
    usleep(5000);
  }
}

int main(void) {
  CompPareamentoInfo par;
  CompDispositivo disps[4];
  char buf[COMP_CONSULTA_MAX];
  int n;

  /* 1. Boot on TV with zero paired devices -> zero files created, zero HTTP/WS! */
  mk_reset_mocks(1);
  assert(companion_iniciar() == 1);
  assert(companion_disponivel() == 1);
  rodar_frames(1000u, 8);
  assert(mkGravacoes == 0);
  assert(mkHttpSessaoCnt == 0);
  assert(mkWsAberturas == 0);
  assert(companion_teste_ws_ativo() == 0);
  assert(companion_teste_ativo_persistido() == 0);
  companion_recarregar_dispositivos();
  rodar_frames(1200u, 4);
  assert(mkGravacoes == 0);
  assert(companion_dispositivos(disps, 4) == 0);

  /* 2. Kids profile refuses pairing locally without network. */
  mkInfantil = 1;
  assert(companion_iniciar_pareamento(0) == 0);
  assert(companion_estado_pareamento(&par) == 1 && par.estado == COMP_PAR_BLOQUEADO);
  assert(mkHttpParearIniCnt == 0);
  mkInfantil = 0;

  /* 3. Adult pairing generates lazy companion-tv.txt (32 hex), QR, and WS ?b=ticket. */
  assert(companion_iniciar_pareamento(0) == 1);
  rodar_frames(2000u, 20);
  assert(mkHttpParearIniCnt == 1);
  assert(mkWsAberturas == 1);
  assert(strstr(mkUltimaWsUrl, "?b=bilhete-tv-1") != NULL);
  assert(companion_estado_pareamento(&par) == 1 && par.estado == COMP_PAR_PRONTO);
  assert(strcmp(par.codigo, "483921") == 0);
  assert(mk_disk_get("companion-tv.txt") != NULL);
  assert(strlen(mk_disk_get("companion-tv.txt")) == 32);

  /* 4. Frame cap: inject 6 WS search msgs -> 1 frame processes at most 4! */
  mk_ws_injetar("{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"q1\"}");
  mk_ws_injetar("{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"q2\"}");
  mk_ws_injetar("{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"q3\"}");
  mk_ws_injetar("{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"q4\"}");
  mk_ws_injetar("{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"q5\"}");
  mk_ws_injetar("{\"t\":\"busca_texto\",\"geracao\":1,\"celId\":\"c1\",\"celNome\":\"Cel\",\"q\":\"q6\"}");
  companion_atualizar(3000u);
  assert(mkWsAtual->rxN == 2); /* Exactly 4 popped in 1 frame, 2 remain! */
  assert(companion_pegar_busca(buf, sizeof buf) == 1 && strcmp(buf, "q4") == 0);
  companion_atualizar(3016u);
  assert(mkWsAtual->rxN == 0);
  assert(companion_pegar_busca(buf, sizeof buf) == 1 && strcmp(buf, "q6") == 0);

  /* 5. Pending -> confirm -> companion-ativo.txt = "1", reload devices. */
  mk_ws_injetar("{\"t\":\"parear_pendente\",\"celId\":\"cel1\",\"nome\":\"iPhone\",\"escopo\":\"perfil\",\"perfilDono\":0}");
  companion_atualizar(4000u);
  assert(companion_estado_pareamento(&par) == 1 && par.estado == COMP_PAR_PENDENTE);
  assert(companion_confirmar_pareamento("cel1", 1) == 1);
  assert(mk_disk_get("companion-ativo.txt") != NULL);
  assert(strcmp(mk_disk_get("companion-ativo.txt"), "1") == 0);
  rodar_frames(4100u, 20);
  n = companion_dispositivos(disps, 4);
  assert(n == 1 && strcmp(disps[0].celId, "cel1") == 0);

  /* 6. Chamar via WS -> push_resultado(dispararPush: 1) -> falls back to POST /push/chamar! */
  assert(companion_chamar_celular("cel1", "chamar_busca") == 1);
  assert(mkHttpPushCnt == 0);
  mk_ws_injetar("{\"t\":\"push_resultado\",\"suprimido\":0,\"enviadosWs\":0,\"dispararPush\":1,\"celId\":\"cel1\",\"motivo\":\"chamar_busca\"}");
  rodar_frames(4500u, 20);
  assert(mkHttpPushCnt == 1);
  assert(strstr(mkUltimoPushBody, "\"motivo\":\"chamar_busca\"") != NULL);

  /* 7. Watch Together bridge sends sala_bilhete on WS. */
  assert(companion_enviar_bilhete_sala("SALA99", "771122") == 1);

  /* 8. Restart TV with companion-ativo.txt == "1" -> auto-connects WS! */
  companion_encerrar();
  mk_reset_mocks(0); /* Preserve persisted companion-tv.txt & companion-ativo.txt! */
  assert(companion_iniciar() == 1);
  rodar_frames(5000u, 20);
  assert(mkHttpSessaoCnt >= 1);
  assert(mkWsAberturas == 1);
  assert(companion_teste_ws_ativo() == 1);

  /* 9. Drop WS -> exponential backoff waits >= 1000ms before retrying! */
  mkWsAtual->estado = DWS_CAIU;
  mkWsAtual->codigo = 1006;
  companion_atualizar(6000u);
  assert(companion_teste_ws_ativo() == 0);
  assert(companion_teste_proximo_recon_ms() >= 7000u);
  assert(companion_teste_proximo_recon_ms() <= 36000u);
  companion_atualizar(6500u);
  assert(mkWsAberturas == 1); /* Too early, still backing off. */
  rodar_frames(companion_teste_proximo_recon_ms() + 10u, 20);
  assert(mkWsAberturas == 2);

  /* 10. Revoke last device -> companion-ativo.txt becomes "0" and WS closes. */
  assert(companion_revogar("cel1") == 1);
  rodar_frames(40000u, 20);
  assert(strcmp(mk_disk_get("companion-ativo.txt"), "0") == 0);
  assert(companion_teste_ws_ativo() == 0);
  assert(companion_dispositivos(disps, 4) == 0);

  /* 11. Raw backend error codes never leak untranslated "rota desconhecida" / "limite". */
  mkParearErroStatus = 404;
  assert(companion_iniciar_pareamento(0) == 1);
  rodar_frames(41000u, 20);
  assert(companion_estado_pareamento(&par) == 1 && par.estado == COMP_PAR_ERRO);
  assert(strstr(par.erro, "rota desconhecida") == NULL);
  assert(strcmp(par.erro, "O serviço de celular não está disponível agora.") == 0);

  mkParearErroStatus = 429;
  assert(companion_iniciar_pareamento(0) == 1);
  rodar_frames(42000u, 20);
  assert(companion_estado_pareamento(&par) == 1 && par.estado == COMP_PAR_ERRO);
  assert(strstr(par.erro, "limite") == NULL);
  assert(strcmp(par.erro, "Muitas tentativas seguidas. Aguarde um momento e tente novamente.") == 0);

  companion_encerrar();
  printf("companion_cliente: ok\n");
  return 0;
}

#elif defined(TESTE_WASM)

#define __EMSCRIPTEN__ 1
#include "../src/discordws.c"

int main(void) {
  DiscordWs *w;
  EmscriptenWebSocketMessageEvent ev;
  char big[DWS_WASM_MSG_MAX + 32];
  char med[60u * 1024u];
  char smallBuf[64];
  char *out;
  size_t i;

  memset(big, 'A', sizeof big);
  memset(med, 'B', sizeof med);

  w = dws_abrir("wss://j.local/tv/ws");
  assert(w != NULL);
  aoAbrir(0, NULL, w);
  assert(dws_estado(w) == DWS_ABERTO);

  /* Binary frames ignored cleanly. */
  memset(&ev, 0, sizeof ev);
  ev.isText = EM_FALSE;
  ev.data = (uint8_t *)smallBuf;
  ev.numBytes = 5;
  aoMensagem(0, &ev, w);
  assert(w->nMsgs == 0 && w->nBytes == 0);

  /* Single message > DWS_WASM_MSG_MAX (64 KiB) dropped safely without leak. */
  ev.isText = EM_TRUE;
  ev.data = (uint8_t *)big;
  ev.numBytes = (uint32_t)(DWS_WASM_MSG_MAX + 1u);
  aoMensagem(0, &ev, w);
  assert(w->nMsgs == 0 && w->nBytes == 0);

  /* Exact boundary DWS_WASM_MSG_MAX passes and updates counters. */
  ev.numBytes = (uint32_t)DWS_WASM_MSG_MAX;
  aoMensagem(0, &ev, w);
  assert(w->nMsgs == 1 && w->nBytes == DWS_WASM_MSG_MAX);
  out = dws_receber(w);
  assert(out != NULL && strlen(out) == DWS_WASM_MSG_MAX);
  free(out);
  assert(w->nMsgs == 0 && w->nBytes == 0);

  /* Queue count limit: DWS_WASM_MAX_MSGS (64) accepted, 65th dropped. */
  for (i = 0; i < DWS_WASM_MAX_MSGS + 5u; i++) {
    snprintf(smallBuf, sizeof smallBuf, "m-%zu", i);
    ev.data = (uint8_t *)smallBuf;
    ev.numBytes = (uint32_t)strlen(smallBuf);
    aoMensagem(0, &ev, w);
  }
  assert(w->nMsgs == DWS_WASM_MAX_MSGS);
  out = dws_receber(w);
  assert(out != NULL && strcmp(out, "m-0") == 0);
  free(out);
  assert(w->nMsgs == DWS_WASM_MAX_MSGS - 1u);
  while ((out = dws_receber(w)) != NULL) free(out);
  assert(w->nMsgs == 0 && w->nBytes == 0);

  /* Queue byte limit: 4 * 60 KiB = 240 KiB <= 256 KiB accepted; 5th (300 KiB) dropped. */
  ev.data = (uint8_t *)med;
  ev.numBytes = (uint32_t)(60u * 1024u);
  for (i = 0; i < 6u; i++) aoMensagem(0, &ev, w);
  assert(w->nMsgs == 4u && w->nBytes == 4u * 60u * 1024u);

  /* Drain one frees 60 KiB -> one more fits cleanly, then dws_fechar cleans all. */
  out = dws_receber(w);
  assert(out != NULL);
  free(out);
  assert(w->nMsgs == 3u && w->nBytes == 3u * 60u * 1024u);
  aoMensagem(0, &ev, w);
  assert(w->nMsgs == 4u && w->nBytes == 4u * 60u * 1024u);

  dws_fechar(w);
  printf("discordws_wasm_cap: ok\n");
  return 0;
}

#elif defined(TESTE_UI)

#include "../src/companionui.h"
#include "../src/ajustes.h"
#include "../src/celbotao.h"
#include "../src/gfx.h"
#include "../src/idioma.h"
#include "../src/plrui.h"
#include "../src/ponteiro.h"
#include "../src/text.h"

/* Minimal UI & Companion state stubs to exercise companionui_evento/atualizar/desenhar. */
static CompPareamentoInfo uiPar;
static CompDispositivo uiDisps[COMP_MAX_DISPOSITIVOS];
static int uiNDisps = 0;
static char uiQrUrl[COMP_URL_MAX];
static float uiScrimAlpha = -1.0f;
static int uiClockOverlap = 0;
static int uiConfirmadoAceitar = -1;

int companion_iniciar(void) { return 1; }
void companion_encerrar(void) {}
void companion_atualizar(uint32_t a) { (void)a; }
int companion_disponivel(void) { return 1; }
void companion_publicar_estado(const CompEstadoTela *st) { (void)st; }
int companion_iniciar_pareamento(int escopo) {
  memset(&uiPar, 0, sizeof uiPar);
  uiPar.estado = COMP_PAR_PRONTO;
  uiPar.escopoCasa = escopo ? 1 : 0;
  snprintf(uiPar.codigo, sizeof uiPar.codigo, "%s", "483921");
  snprintf(uiPar.url, sizeof uiPar.url, "%s", "https://j.local/c/483921");
  uiPar.restanteS = 299;
  return 1;
}
void companion_cancelar_pareamento(void) { uiPar.estado = COMP_PAR_NENHUM; }
int companion_estado_pareamento(CompPareamentoInfo *out) { *out = uiPar; return out->estado != COMP_PAR_NENHUM; }
int companion_confirmar_pareamento(const char *celId, int aceitar) {
  (void)celId;
  uiConfirmadoAceitar = aceitar;
  uiPar.estado = aceitar ? COMP_PAR_CONFIRMADO : COMP_PAR_RECUSADO;
  return 1;
}
void companion_recarregar_dispositivos(void) {}
int companion_dispositivos(CompDispositivo *out, int max) {
  int i, n = uiNDisps < max ? uiNDisps : max;
  for (i = 0; i < n; i++) out[i] = uiDisps[i];
  return n;
}
int companion_revogar(const char *celId) { (void)celId; uiNDisps = 0; return 1; }
int companion_chamar_celular(const char *celId, const char *motivo) { (void)celId; (void)motivo; return 1; }
int companion_enviar_bilhete_sala(const char *s, const char *c) { (void)s; (void)c; return 1; }
int companion_conectado_n(void) { return uiNDisps; }
int companion_digitando_nome(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_pegar_busca(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_pegar_cmd(CompCmd *out) { (void)out; return 0; }
int companion_pegar_confirmacao(CompConfirmacao *out) { (void)out; return 0; }
int companion_pegar_aviso(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_perfil_atual_nome(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_carregando_dispositivos(void) { return 0; }

/* UI module stubs */
int anim_politica_reduzida = 0;
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float a) { (void)a; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)cr; (void)cg; (void)cb; (void)raio;
  if (r.w >= 1919.0f && r.h >= 1079.0f) uiScrimAlpha = ca;
  else if (r.x >= 1660.0f && r.y < 110.0f) uiClockOverlap = 1;
}
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect painel, float raioPx, float alfaPainel) {
  (void)s; (void)foco; (void)parx; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
  (void)painel; (void)raioPx; (void)alfaPainel;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance; (void)cr; (void)cg; (void)cb; (void)ca;
}
float gfx_vidro_opacidade(void) { return 0.91f; }
void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a) {
  (void)r; (void)raio; (void)tipo; (void)cinza; (void)dens; (void)a;
}
void gfx_contorno(GfxRect r, float raio, float cr, float cg, float cb, float ca, float esp) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; (void)esp;
}
void gfx_vidro_painel(GfxRect r, float raio, float dens, float alpha) { (void)r; (void)raio; (void)dens; (void)alpha; }
void gfx_vidro_painel_sem_aro(GfxRect r, float raio, float dens, float alpha) { (void)r; (void)raio; (void)dens; (void)alpha; }
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
void celb_qr_desenhar_lado(const char *url, float x, float y, float lado, float a) {
  (void)x; (void)y; (void)lado; (void)a;
  snprintf(uiQrUrl, sizeof uiQrUrl, "%s", url ? url : "");
}
int ajustes_vidro(void) { return 1; }
int ajustes_animacoes_reduzidas_usuario(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.25f; *g = 0.55f; *b = 0.95f; }
void ajustes_acento_marca(float *r, float *g, float *b) { *r = 0.45f; *g = 0.72f; *b = 1.0f; }
const char *i18n(const char *s) {
  /* Verify no technical jargon reaches visible UI strings. */
  assert(strstr(s, "Durable") == NULL);
  assert(strstr(s, "RFC") == NULL);
  assert(strstr(s, "hibern") == NULL);
  assert(strstr(s, "geracao #") == NULL);
  assert(strstr(s, "WS ") == NULL);
  return s;
}
void ponteiro_camada(void) {}
void ponteiro_ocultar(void) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int ia, int ib) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)ia; (void)ib;
}
int plrui_tinta(void) { return 255; }
float plrui_botao_largura(const char *rot, const char *ico) { (void)rot; (void)ico; return 180.0f; }
float plrui_botao(float x, float y, const char *rot, const char *ico, float foco, float a) {
  (void)x; (void)y; (void)foco; (void)a;
  assert(!(ico && strcmp(ico, "aj_plus") == 0 && rot && rot[0] == '+'));
  return 180.0f;
}
void plrui_material_plano(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_linha_foco(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
float plrui_seg_ex(const char *const *rot, const int *cnt, int n, int esc, float sel, float ed,
                   float x, float y, float a, int leve) {
  (void)rot; (void)cnt; (void)n; (void)esc; (void)sel; (void)ed; (void)x; (void)y; (void)a; (void)leve;
  return 320.0f;
}
float plrui_dicas(const char *const *k, const char *const *r, int n, float x, float yc, int dir, float a) {
  (void)k; (void)r; (void)n; (void)x; (void)yc; (void)dir; (void)a;
  return 280.0f;
}
void plrui_anel_solto(float cx, float cy, float d, Uint32 agora, float a) {
  (void)cx; (void)cy; (void)d; (void)agora; (void)a;
}
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l = {0};
  const char *txt = s ? s : "";
  (void)e; (void)r; (void)g; (void)b; (void)a;
  i18n(txt);
  l.w = (int)strlen(txt) * 10; l.h = 24;
  return l;
}
size_t txt_token_tam(const char *s) {
  size_t n = 0;
  if (!s) return 0;
  while (s[n] && s[n] != ' ' && s[n] != '\t' && s[n] != '\n') n++;
  return n;
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  (void)maxW;
  return txt_linha_bruta(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  (void)l; (void)x; (void)y; (void)alpha;
}
float txt_bloco_bruto(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)leading; (void)alpha; (void)maxLinhas;
  i18n(s ? s : "");
  return 48.0f;
}

int main(void) {
  SDL_Event ev;
  CompConfirmacao cf;

  /* 1. Empty manage devices opens cleanly and allows switching to pairing via OK. */
  companionui_abrir_gerenciar();
  assert(companionui_aberta() == 1);
  companionui_atualizar(0.5f, 100u);
  companionui_desenhar(100u);
  assert(uiScrimAlpha > 0.65f && uiScrimAlpha <= 0.73f);
  assert(uiClockOverlap == 0);

  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  assert(companionui_evento(&ev) == 1);
  companionui_atualizar(0.5f, 200u);
  companionui_desenhar(200u);
  assert(strcmp(uiQrUrl, "https://j.local/c/483921") == 0);
  assert(uiClockOverlap == 0);

  /* Toggle scope via RIGHT arrow -> escopoCasa = 1. */
  ev.key.keysym.sym = SDLK_RIGHT;
  assert(companionui_evento(&ev) == 1);
  assert(uiPar.escopoCasa == 1);

  /* Phone scanned QR -> transitions smoothly to explicit confirm screen and OK confirms. */
  uiPar.estado = COMP_PAR_PENDENTE;
  snprintf(uiPar.celId, sizeof uiPar.celId, "%s", "c1");
  snprintf(uiPar.celNome, sizeof uiPar.celNome, "%s", "Pixel de Teste");
  companionui_atualizar(0.016f, 250u);
  companionui_desenhar(250u);
  ev.key.keysym.sym = SDLK_RETURN;
  assert(companionui_evento(&ev) == 1);
  assert(uiConfirmadoAceitar == 1);

  /* Standalone confirmation dialog works cleanly and ESC closes. */
  companionui_fechar();
  companionui_atualizar(2.0f, 500u);
  assert(companionui_aberta() == 0);

  memset(&cf, 0, sizeof cf);
  snprintf(cf.celId, sizeof cf.celId, "%s", "c2");
  snprintf(cf.celNome, sizeof cf.celNome, "%s", "iPhone");
  companionui_abrir_confirmacao(&cf);
  companionui_atualizar(1.0f, 600u);
  companionui_desenhar(600u);
  assert(uiClockOverlap == 0);
  ev.key.keysym.sym = SDLK_RIGHT;
  assert(companionui_evento(&ev) == 1);
  ev.key.keysym.sym = SDLK_RETURN;
  assert(companionui_evento(&ev) == 1);
  assert(uiConfirmadoAceitar == 0);

  /* Non-empty manage devices list: Chamar + Revogar + Clock Island safety. */
  memset(&uiDisps[0], 0, sizeof uiDisps[0]);
  snprintf(uiDisps[0].celId, sizeof uiDisps[0].celId, "%s", "cel-a");
  snprintf(uiDisps[0].nome, sizeof uiDisps[0].nome, "%s", "Pixel 9");
  uiDisps[0].online = 1;
  uiNDisps = 1;
  companionui_abrir_gerenciar();
  companionui_atualizar(1.0f, 700u);
  companionui_desenhar(700u);
  assert(uiClockOverlap == 0);
  ev.key.keysym.sym = SDLK_RETURN; /* Chamar */
  assert(companionui_evento(&ev) == 1);
  ev.key.keysym.sym = SDLK_RIGHT;  /* Move to Revogar */
  assert(companionui_evento(&ev) == 1);
  ev.key.keysym.sym = SDLK_RETURN; /* Revogar */
  assert(companionui_evento(&ev) == 1);
  assert(uiNDisps == 0);

  /* Error pairing sub-view renders centered wrapped text cleanly without clock overlap. */
  companionui_abrir_parear();
  uiPar.estado = COMP_PAR_ERRO;
  snprintf(uiPar.erro, sizeof uiPar.erro, "%s",
           "Phone connection isn't available right now because of a long test string.");
  companionui_atualizar(1.0f, 800u);
  companionui_desenhar(800u);
  assert(uiClockOverlap == 0);

  printf("companionui_smoke: ok\n");
  return 0;
}

#endif
