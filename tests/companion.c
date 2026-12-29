/* Nuvio Companion — unit, async integration, UI interaction, and WASM queue cap tests. */

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef TESTE_MOTOR

#include "../src/companion.h"
#include "../src/js.h"

static void testar_limites_perfil_presenca(void) {
  CompMotor m;
  const char msg[] =
      "{\"t\":\"presenca\",\"geracao\":1,\"celulares\":["
      "{\"celId\":\"c1\",\"perfilDono\":4294967296},"
      "{\"celId\":\"c2\",\"perfilDono\":-4294967296}]}";

  comp_motor_iniciar(&m, 1u);
  assert(comp_motor_receber_ws(&m, msg, sizeof msg - 1) == 1);
  assert(m.nDisps == 2);
  assert(m.disps[0].perfilDono == INT_MAX);
  assert(m.disps[1].perfilDono == INT_MIN);
}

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

  const char *pedido = "{\"t\":\"cofre\",\"geracao\":1,\"celId\":\"c1\",\"k\":\"k\",\"n\":\"n\",\"c\":\"c\"}";
  assert(comp_motor_receber_ws(&m, pedido, strlen(pedido)) == 1);
  assert(m.cofreN == 1);

  /* Enter profile choice -> bumps geracao (1 -> 2), clears queues, scrubs consulta/titulo. */
  st.emEscolha = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.estado.perfilNome[0] == '\0');
  assert(m.geracao == 2u);
  assert(m.temBusca == 0);
  assert(m.cmdN == 0);
  assert(m.cofreN == 0);
  assert(m.estado.consulta[0] == '\0');
  assert(comp_motor_pegar_busca(&m, q, sizeof q) == 0);
  assert(comp_motor_pegar_cmd(&m, &cmd) == 0);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"tela\":\"escolha\"") != NULL);
  assert(!strstr(buf, "Henrique"));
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

  /* Voz e compartilhamento usam os mesmos comandos das TVs já instaladas. */
  {
    const char busca[] = "{\"t\":\"cmd\",\"geracao\":1,\"celId\":\"c1\",\"op\":\"abrir_busca\",\"valor\":\"Cidade de Deus\"}";
    const char filme[] = "{\"t\":\"cmd\",\"geracao\":1,\"celId\":\"c1\",\"op\":\"assistir\",\"imdb\":\"tt1160419\"}";
    assert(comp_motor_receber_ws(&m, busca, sizeof busca - 1) == 1);
    assert(comp_motor_pegar_cmd(&m, &cmd) == 1);
    assert(cmd.tipo == COMP_CMD_ABRIR_BUSCA && strcmp(cmd.valor, "Cidade de Deus") == 0);
    assert(comp_motor_receber_ws(&m, filme, sizeof filme - 1) == 1);
    assert(comp_motor_pegar_cmd(&m, &cmd) == 1);
    assert(cmd.tipo == COMP_CMD_ASSISTIR && strcmp(cmd.imdb, "tt1160419") == 0);
  }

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

static void testar_chamado_e_listas(void) {
  CompMotor m;
  CompEstadoTela st;
  static char buf[8192];
  char aviso[COMP_AVISO_MAX];

  comp_motor_iniciar(&m, 7u);
  while (comp_motor_pegar_aviso(&m, aviso, sizeof aviso)) {}
  /* Sem resposta: avisa uma vez, 20 s depois do envio. */
  assert(comp_motor_receber_ws(&m, "{\"t\":\"push_resultado\",\"id\":3,\"suprimido\":0,\"dispararPush\":1,\"celId\":\"\",\"motivo\":\"chamar_busca\"}", 10) == 1);
  comp_motor_tick_pareamento(&m, 1000u);
  comp_motor_tick_pareamento(&m, 20999u);
  assert(!comp_motor_pegar_aviso(&m, aviso, sizeof aviso));
  comp_motor_tick_pareamento(&m, 21000u);
  assert(comp_motor_pegar_aviso(&m, aviso, sizeof aviso) && strstr(aviso, "Sem resposta"));
  comp_motor_tick_pareamento(&m, 50000u);
  assert(!comp_motor_pegar_aviso(&m, aviso, sizeof aviso));
  /* Aberto: diz em qual celular e encerra a espera. */
  assert(comp_motor_receber_ws(&m, "{\"t\":\"push_resultado\",\"id\":4,\"suprimido\":0,\"dispararPush\":1,\"celId\":\"\",\"motivo\":\"chamar_busca\"}", 60) == 1);
  assert(comp_motor_receber_ws(&m, "{\"t\":\"chamado_aberto\",\"id\":4,\"motivo\":\"chamar_busca\",\"celId\":\"c1\",\"nome\":\"Pixel\"}", 61) == 1);
  assert(comp_motor_pegar_aviso(&m, aviso, sizeof aviso) && strstr(aviso, "Pixel"));
  comp_motor_tick_pareamento(&m, 60000u);
  comp_motor_tick_pareamento(&m, 90000u);
  assert(!comp_motor_pegar_aviso(&m, aviso, sizeof aviso));
  /* Servidor antigo (sem id) e resenha nao esperam. */
  assert(comp_motor_receber_ws(&m, "{\"t\":\"push_resultado\",\"dispararPush\":1,\"motivo\":\"chamar_busca\"}", 100) == 1);
  assert(m.chamadoId == 0);
  assert(comp_motor_receber_ws(&m, "{\"t\":\"push_resultado\",\"id\":5,\"dispararPush\":1,\"motivo\":\"chamar_resenha\"}", 101) == 1);
  assert(m.chamadoId == 0);

  /* Listas, salvo e pulo de posicao; perfil infantil nao publica nada disso. */
  memset(&st, 0, sizeof st);
  st.perfil = 1;
  strcpy(st.tela, "player");
  st.tocando = 1; st.pos = 100; st.dur = 5000; st.salvo = 1;
  strcpy(st.legendas[0], "Português"); strcpy(st.audios[0], "English"); strcpy(st.recentes[0], "duna");
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"legendas\":[\"Português\"]") && strstr(buf, "\"audios\":[\"English\"]"));
  assert(strstr(buf, "\"recentes\":[\"duna\"]") && strstr(buf, "\"salvo\":1"));
  st.pos = 101;
  assert(comp_motor_publicar_estado(&m, &st) == 0);
  st.pos = 400;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  st.infantil = 1;
  comp_motor_publicar_estado(&m, &st);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"legendas\":[]") && strstr(buf, "\"recentes\":[]") && !strstr(buf, "duna"));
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

static void testar_acento_do_perfil(void) {
  CompMotor m;
  CompEstadoTela st;
  CompAcento a;
  char buf[4096];

  /* So a cor parada sai; a transicao nao gera mensagem. */
  memset(&a, 0, sizeof a);
  assert(comp_acento_assentar(&a, 1, 0, 0x6468d9u, 1, 1000u) == 0);
  assert(comp_acento_assentar(&a, 1, 0, 0x6468d9u, 1, 1599u) == 0);
  assert(comp_acento_assentar(&a, 1, 0, 0x6468d9u, 1, 1600u) == 1);
  assert(a.rgb == 0x6468d9u);
  assert(comp_acento_assentar(&a, 1, 0, 0x6468d9u, 1, 9000u) == 0);
  assert(comp_acento_assentar(&a, 1, 0, 0x111111u, 1, 9100u) == 0);
  assert(comp_acento_assentar(&a, 1, 0, 0x222222u, 1, 9800u) == 0);
  assert(comp_acento_assentar(&a, 1, 0, 0x222222u, 1, 10400u) == 1);
  /* Dinamico na Home: segura a ultima. Outro perfil: comeca de novo. */
  assert(comp_acento_assentar(&a, 1, 0, 0x333333u, 0, 11000u) == 0);
  assert(comp_acento_assentar(&a, 1, 0, 0x333333u, 0, 12000u) == 0);
  assert(a.rgb == 0x222222u);
  assert(comp_acento_assentar(&a, 2, 1, 0x333333u, 0, 12100u) == 0);
  assert(comp_acento_assentar(&a, 2, 1, 0x333333u, 0, 12700u) == 1);

  comp_motor_iniciar(&m, 0x51505150u);
  comp_motor_marcar_ws_aberto(&m, 1);
  memset(&st, 0, sizeof st);
  snprintf(st.tela, sizeof st.tela, "%s", "home");
  st.perfil = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "acento") == NULL);
  snprintf(st.acento, sizeof st.acento, "%s", "6468d9");
  snprintf(st.acentoTinta, sizeof st.acentoTinta, "%s", "ffffff");
  snprintf(st.acentoMarca, sizeof st.acentoMarca, "%s", "bec6fe");
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"acento\":\"6468d9\"") != NULL);
  assert(strstr(buf, "\"acentoTinta\":\"ffffff\"") != NULL);
  assert(strstr(buf, "\"acentoMarca\":\"bec6fe\"") != NULL);
  assert(comp_motor_publicar_estado(&m, &st) == 0);
  /* PIN: a cor de quem esta atras do PIN nao sai. */
  st.pinAtivo = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "acento") == NULL);
}

static void testar_onda5_espelho_e_privacidade(void) {
  CompMotor m;
  CompEstadoTela st, st2;
  CompCmd cmd;
  char buf[4096];

  comp_motor_iniciar(&m, 0x51505150u);
  comp_motor_marcar_ws_aberto(&m, 1);

  memset(&st, 0, sizeof st);
  snprintf(st.tela, sizeof st.tela, "%s", "home");
  st.perfil = 1;
  snprintf(st.perfilNome, sizeof st.perfilNome, "%s", "Henrique");
  snprintf(st.grupoCod, sizeof st.grupoCod, "%s", "482910");
  snprintf(st.grupoFase, sizeof st.grupoFase, "%s", "votando");
  snprintf(st.grupoVencedor, sizeof st.grupoVencedor, "%s", "Duna: Parte Dois");
  st.grupoMembros = 3;
  st.grupoProntos = 2;
  snprintf(st.resenhaImdb, sizeof st.resenhaImdb, "%s", "tt15239678");
  st.resenhaNota10 = 9;
  st.resenhaSpoiler = 1;
  snprintf(st.resenhaLinkLb, sizeof st.resenhaLinkLb, "%s",
           "https://letterboxd.com/henrique/film/dune-part-two/");
  st.diarioTotal = 42;

  assert(comp_motor_restrito_estado(&st) == 0);
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.estadoSujo == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(m.estadoSujo == 0);
  assert(strstr(buf, "\"grupoCod\":\"482910\"") != NULL);
  assert(strstr(buf, "\"grupoFase\":\"votando\"") != NULL);
  assert(strstr(buf, "\"grupoVencedor\":\"Duna: Parte Dois\"") != NULL);
  assert(strstr(buf, "\"grupoMembros\":3") != NULL);
  assert(strstr(buf, "\"grupoProntos\":2") != NULL);
  assert(strstr(buf, "\"resenhaImdb\":\"tt15239678\"") != NULL);
  assert(strstr(buf, "\"resenhaNota10\":9") != NULL);
  assert(strstr(buf, "\"resenhaSpoiler\":1") != NULL);
  assert(strstr(buf, "\"resenhaLinkLb\":\"https://letterboxd.com/henrique/film/dune-part-two/\"") != NULL);
  assert(strstr(buf, "\"diarioTotal\":42") != NULL);

  /* Dedup: publishing identical Onda 5 state (or only pos tick) must NOT dirty. */
  st.tocando = 1;
  st.pos = 10;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  st.pos = 15;
  assert(comp_motor_publicar_estado(&m, &st) == 0);
  assert(m.estadoSujo == 0);

  /* Discrete changes on each Onda 5 mirror field must emit immediately. */
  st.grupoProntos = 3;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  snprintf(st.grupoFase, sizeof st.grupoFase, "%s", "match");
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  st.resenhaNota10 = 10;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  st.resenhaSpoiler = 0;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  st.diarioTotal = 43;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"grupoFase\":\"match\"") != NULL);
  assert(strstr(buf, "\"grupoProntos\":3") != NULL);
  assert(strstr(buf, "\"resenhaNota10\":10") != NULL);
  assert(strstr(buf, "\"resenhaSpoiler\":0") != NULL);
  assert(strstr(buf, "\"diarioTotal\":43") != NULL);

  /* Bounds clamping when unrestricted. */
  st2 = st;
  st2.grupoMembros = -5;
  st2.grupoProntos = -2;
  st2.resenhaNota10 = 19;
  st2.resenhaSpoiler = 7;
  st2.diarioTotal = -10;
  assert(comp_motor_publicar_estado(&m, &st2) == 1);
  assert(m.estado.grupoMembros == 0);
  assert(m.estado.grupoProntos == 0);
  assert(m.estado.resenhaNota10 == 10);
  assert(m.estado.resenhaSpoiler == 1);
  assert(m.estado.diarioTotal == 0);

  /* Restore rich Onda 5 state before strict privacy transitions. */
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 1u);

  /* Strict privacy: pinAtivo = 1 MUST zero/hide ALL Onda 5 mirror fields! */
  st.pinAtivo = 1;
  assert(comp_motor_restrito_estado(&st) == 1);
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 2u);
  assert(m.estado.grupoCod[0] == '\0' && m.estado.grupoFase[0] == '\0' &&
         m.estado.grupoVencedor[0] == '\0');
  assert(m.estado.grupoMembros == 0 && m.estado.grupoProntos == 0);
  assert(m.estado.resenhaImdb[0] == '\0' && m.estado.resenhaNota10 == 0 &&
         m.estado.resenhaSpoiler == 0 && m.estado.resenhaLinkLb[0] == '\0');
  assert(m.estado.diarioTotal == 0);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"tela\":\"pin\"") != NULL);
  assert(strstr(buf, "\"grupoCod\":\"\"") != NULL);
  assert(strstr(buf, "\"grupoFase\":\"\"") != NULL);
  assert(strstr(buf, "\"grupoVencedor\":\"\"") != NULL);
  assert(strstr(buf, "\"grupoMembros\":0") != NULL);
  assert(strstr(buf, "\"grupoProntos\":0") != NULL);
  assert(strstr(buf, "\"resenhaImdb\":\"\"") != NULL);
  assert(strstr(buf, "\"resenhaNota10\":0") != NULL);
  assert(strstr(buf, "\"resenhaSpoiler\":0") != NULL);
  assert(strstr(buf, "\"resenhaLinkLb\":\"\"") != NULL);
  assert(strstr(buf, "\"diarioTotal\":0") != NULL);
  assert(strstr(buf, "482910") == NULL);
  assert(strstr(buf, "Duna") == NULL);
  assert(strstr(buf, "tt15239678") == NULL);
  assert(strstr(buf, "letterboxd.com") == NULL);

  /* All Onda 5 WS commands MUST be rejected while pinAtivo = 1 (stale or current gen). */
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":2,\"celId\":\"c1\",\"op\":\"grupo_votar\",\"imdb\":\"tt15239678\",\"valor\":\"super\"}",
         103) == 0);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":2,\"celId\":\"c1\",\"op\":\"grupo_abrir_sala\",\"imdb\":\"tt15239678\"}",
         89) == 0);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":2,\"celId\":\"c1\",\"op\":\"resenha_atualizada\",\"imdb\":\"tt15239678\",\"nota10\":8}",
         101) == 0);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":2,\"celId\":\"c1\",\"op\":\"diario_atualizado\",\"diarioTotal\":50}",
         87) == 0);
  assert(comp_motor_pegar_cmd(&m, &cmd) == 0);

  /* Strict privacy: infantil = 1 MUST also zero/hide ALL Onda 5 mirror fields! */
  st.pinAtivo = 0;
  st.infantil = 1;
  assert(comp_motor_restrito_estado(&st) == 1);
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 3u);
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "\"tela\":\"infantil\"") != NULL);
  assert(strstr(buf, "\"grupoCod\":\"\"") != NULL);
  assert(strstr(buf, "\"resenhaImdb\":\"\"") != NULL);
  assert(strstr(buf, "\"diarioTotal\":0") != NULL);
  assert(strstr(buf, "482910") == NULL);
  assert(strstr(buf, "tt15239678") == NULL);
  assert(comp_motor_receber_ws(&m,
         "{\"t\":\"cmd\",\"geracao\":3,\"celId\":\"c1\",\"op\":\"grupo_votar\",\"imdb\":\"tt15239678\",\"valor\":\"topo\"}",
         102) == 0);

  /* Direct comp_motor_gerar_estado_json call scrubs even if m.estado was tampered. */
  snprintf(m.estado.grupoCod, sizeof m.estado.grupoCod, "%s", "999999");
  snprintf(m.estado.resenhaImdb, sizeof m.estado.resenhaImdb, "%s", "tt9999999");
  m.estado.diarioTotal = 77;
  assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf) == 1);
  assert(strstr(buf, "999999") == NULL);
  assert(strstr(buf, "tt9999999") == NULL);
  assert(strstr(buf, "\"diarioTotal\":0") != NULL);
}

static void testar_onda5_comandos_roundtrip(void) {
  CompMotor m;
  CompEstadoTela st;
  CompCmd in, out;
  char json[1024];

  comp_motor_iniciar(&m, 0x2468ace0u);
  comp_motor_marcar_ws_aberto(&m, 1);

  memset(&st, 0, sizeof st);
  snprintf(st.tela, sizeof st.tela, "%s", "home");
  st.perfil = 1;
  assert(comp_motor_publicar_estado(&m, &st) == 1);
  assert(m.geracao == 1u);

  /* 1. Roundtrip COMP_CMD_GRUPO_VOTAR */
  memset(&in, 0, sizeof in);
  in.tipo = COMP_CMD_GRUPO_VOTAR;
  in.delta = 2;
  snprintf(in.valor, sizeof in.valor, "%s", "super");
  snprintf(in.imdb, sizeof in.imdb, "%s", "tt2543164");
  snprintf(in.salaId, sizeof in.salaId, "%s", "482910");
  snprintf(in.celId, sizeof in.celId, "%s", "cel-1");
  snprintf(in.celNome, sizeof in.celNome, "%s", "iPhone");
  assert(comp_motor_gerar_cmd_json(&in, m.geracao, json, sizeof json) == 1);
  assert(strstr(json, "\"op\":\"grupo_votar\"") != NULL);
  assert(comp_motor_receber_ws(&m, json, strlen(json)) == 1);
  assert(comp_motor_pegar_cmd(&m, &out) == 1);
  assert(out.tipo == COMP_CMD_GRUPO_VOTAR);
  assert(out.delta == 2);
  assert(strcmp(out.valor, "super") == 0);
  assert(strcmp(out.imdb, "tt2543164") == 0);
  assert(strcmp(out.salaId, "482910") == 0);
  assert(strcmp(out.celId, "cel-1") == 0);
  assert(strcmp(out.celNome, "iPhone") == 0);

  /* 2. Roundtrip COMP_CMD_GRUPO_ABRIR_SALA */
  memset(&in, 0, sizeof in);
  in.tipo = COMP_CMD_GRUPO_ABRIR_SALA;
  snprintf(in.valor, sizeof in.valor, "%s", "A Chegada");
  snprintf(in.imdb, sizeof in.imdb, "%s", "tt2543164");
  snprintf(in.salaId, sizeof in.salaId, "%s", "SALA88");
  snprintf(in.celId, sizeof in.celId, "%s", "cel-1");
  assert(comp_motor_gerar_cmd_json(&in, m.geracao, json, sizeof json) == 1);
  assert(strstr(json, "\"op\":\"grupo_abrir_sala\"") != NULL);
  assert(comp_motor_receber_ws(&m, json, strlen(json)) == 1);
  assert(comp_motor_pegar_cmd(&m, &out) == 1);
  assert(out.tipo == COMP_CMD_GRUPO_ABRIR_SALA);
  assert(strcmp(out.imdb, "tt2543164") == 0);
  assert(strcmp(out.valor, "A Chegada") == 0);
  assert(strcmp(out.salaId, "SALA88") == 0);

  /* 3. Roundtrip COMP_CMD_RESENHA_ATUALIZADA */
  memset(&in, 0, sizeof in);
  in.tipo = COMP_CMD_RESENHA_ATUALIZADA;
  snprintf(in.imdb, sizeof in.imdb, "%s", "tt1856101");
  in.nota10 = 9;
  in.spoiler = 1;
  snprintf(in.linkLb, sizeof in.linkLb, "%s", "https://boxd.it/4abc");
  snprintf(in.celId, sizeof in.celId, "%s", "cel-2");
  assert(comp_motor_gerar_cmd_json(&in, m.geracao, json, sizeof json) == 1);
  assert(strstr(json, "\"op\":\"resenha_atualizada\"") != NULL);
  assert(comp_motor_receber_ws(&m, json, strlen(json)) == 1);
  assert(comp_motor_pegar_cmd(&m, &out) == 1);
  assert(out.tipo == COMP_CMD_RESENHA_ATUALIZADA);
  assert(strcmp(out.imdb, "tt1856101") == 0);
  assert(out.nota10 == 9 && out.spoiler == 1);
  assert(strcmp(out.linkLb, "https://boxd.it/4abc") == 0);
  assert(strcmp(out.valor, "https://boxd.it/4abc") == 0);

  /* 4. Roundtrip COMP_CMD_DIARIO_ATUALIZADO */
  memset(&in, 0, sizeof in);
  in.tipo = COMP_CMD_DIARIO_ATUALIZADO;
  in.total = 128;
  snprintf(in.valor, sizeof in.valor, "%s", "importar");
  snprintf(in.imdb, sizeof in.imdb, "%s", "tt3397884");
  snprintf(in.celId, sizeof in.celId, "%s", "cel-2");
  assert(comp_motor_gerar_cmd_json(&in, m.geracao, json, sizeof json) == 1);
  assert(strstr(json, "\"op\":\"diario_atualizado\"") != NULL);
  assert(comp_motor_receber_ws(&m, json, strlen(json)) == 1);
  assert(comp_motor_pegar_cmd(&m, &out) == 1);
  assert(out.tipo == COMP_CMD_DIARIO_ATUALIZADO);
  assert(out.total == 128);
  assert(strcmp(out.valor, "importar") == 0);
  assert(strcmp(out.imdb, "tt3397884") == 0);

  /* Raw server-style JSON variants and boundary safety (no UBSan overflow). */
  {
    const char *rawVote =
        "{\"t\":\"cmd\",\"geracao\":1,\"op\":\"grupo_votar\",\"imdb\":\"tt1\",\"voto\":2,\"grupoCod\":\"654321\"}";
    const char *rawDiary =
        "{\"t\":\"cmd\",\"geracao\":1,\"op\":\"diario_atualizado\",\"totalTitulos\":1e12}";
    const char *rawHugeGen =
        "{\"t\":\"cmd\",\"geracao\":1e25,\"op\":\"diario_atualizado\",\"diarioTotal\":5}";
    assert(comp_motor_receber_ws(&m, rawVote, strlen(rawVote)) == 1);
    assert(comp_motor_pegar_cmd(&m, &out) == 1);
    assert(out.tipo == COMP_CMD_GRUPO_VOTAR && out.delta == 2);
    assert(strcmp(out.salaId, "654321") == 0);

    assert(comp_motor_receber_ws(&m, rawDiary, strlen(rawDiary)) == 1);
    assert(comp_motor_pegar_cmd(&m, &out) == 1);
    assert(out.tipo == COMP_CMD_DIARIO_ATUALIZADO && out.total == 1000000);

    assert(comp_motor_receber_ws(&m, rawHugeGen, strlen(rawHugeGen)) == 0);
  }

  /* Notification motifs helper validation. */
  assert(comp_motor_gerar_chamar_json("c1", COMP_MOTIVO_GRUPO, json, sizeof json) == 1);
  assert(strstr(json, "\"motivo\":\"chamar_grupo\"") != NULL);
  assert(comp_motor_gerar_chamar_json("c1", COMP_MOTIVO_RESENHA, json, sizeof json) == 1);
  assert(strstr(json, "\"motivo\":\"chamar_resenha\"") != NULL);
  assert(comp_motor_gerar_chamar_json("c1", "bad motivo!", json, sizeof json) == 1);
  assert(strstr(json, "\"motivo\":\"chamar_busca\"") != NULL);
}

int main(void) {
  testar_limites_perfil_presenca();
  testar_dedup_e_privacidade();
  testar_foco_unico_pareamento_revogar();
  testar_chamado_e_listas();
  testar_backoff_limites();
  testar_acento_do_perfil();
  testar_onda5_espelho_e_privacidade();
  testar_onda5_comandos_roundtrip();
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
  char tx[16][4096];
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

  // Companion-first respeita o perfil ativo, inclusive com um celular online.
  mkPerfilAtivo = 1;
  mk_ws_injetar("{\"t\":\"presenca\",\"geracao\":1,\"celulares\":["
                "{\"celId\":\"cel1\",\"nome\":\"Jo\",\"escopo\":\"perfil\",\"perfilDono\":2,\"on\":1,\"visivel\":1}]}");
  companion_atualizar(4450u);
  assert(!companion_convidar_perfil(COMP_MOTIVO_GRUPO, buf, sizeof buf) && !buf[0]);
  mkPerfilAtivo = 2;
  assert(companion_convidar_perfil(COMP_MOTIVO_GRUPO, buf, sizeof buf) && !strcmp(buf, "Jo"));
  mkInfantil = 1;
  assert(!companion_convidar_perfil(COMP_MOTIVO_BUSCA, buf, sizeof buf) && !buf[0]);
  mkInfantil = mkPerfilAtivo = 0;

  /* 6. Chamar via WS -> push_resultado(dispararPush: 1) -> falls back to POST /push/chamar! */
  assert(companion_chamar_celular("cel1", "chamar_busca") == 1);
  assert(mkHttpPushCnt == 0);
  mk_ws_injetar("{\"t\":\"push_resultado\",\"suprimido\":0,\"enviadosWs\":0,\"dispararPush\":1,\"celId\":\"cel1\",\"motivo\":\"chamar_busca\"}");
  rodar_frames(4500u, 20);
  assert(mkHttpPushCnt == 1);
  assert(strstr(mkUltimoPushBody, "\"motivo\":\"chamar_busca\"") != NULL);

  /* 6b. Um celular viu na tela: push segue para os outros, sem o que já viu. */
  mk_ws_injetar("{\"t\":\"push_resultado\",\"suprimido\":1,\"enviadosWs\":1,\"dispararPush\":0,\"celId\":\"\",\"motivo\":\"chamar_resenha\",\"pushExceto\":\"cel1,cel2\"}");
  rodar_frames(4600u, 20);
  assert(mkHttpPushCnt == 2);
  assert(strstr(mkUltimoPushBody, "\"exceto\":\"cel1,cel2\"") != NULL);
  assert(strstr(mkUltimoPushBody, "\"motivo\":\"chamar_resenha\"") != NULL);

  /* 7. Watch Together bridge sends sala_bilhete on WS. */
  int antesBilhete = mkWsAtual->txN;
  mkPerfilAtivo = 1;
  assert(!companion_enviar_bilhete_sala("SALA99", "771122", "cel1"));
  mkPerfilAtivo = 2;
  assert(!companion_enviar_bilhete_sala("SALA99", "771122", NULL));
  assert(!companion_enviar_bilhete_sala("SALA99", "771122", "outro"));
  mkInfantil = 1;
  assert(!companion_enviar_bilhete_sala("SALA99", "771122", "cel1"));
  mkInfantil = 0;
  assert(mkWsAtual->txN == antesBilhete);
  mk_ws_injetar("{\"t\":\"presenca\",\"geracao\":1,\"celulares\":["
                "{\"celId\":\"cel1\",\"nome\":\"Jo\",\"escopo\":\"perfil\",\"perfilDono\":2,\"on\":0}]}");
  companion_atualizar(4900u);
  assert(!companion_enviar_bilhete_sala("SALA99", "771122", "cel1"));
  mk_ws_injetar("{\"t\":\"presenca\",\"geracao\":1,\"celulares\":["
                "{\"celId\":\"cel1\",\"nome\":\"Jo\",\"escopo\":\"perfil\",\"perfilDono\":2,\"on\":1}]}");
  companion_atualizar(4950u);
  assert(companion_enviar_bilhete_sala("SALA99", "771122", "cel1") == 1);
  mkPerfilAtivo = 0;
  assert(mkWsAtual->txN > 0);
  assert(strstr(mkWsAtual->tx[mkWsAtual->txN - 1], "\"celId\":\"cel1\""));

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

  /* 12. Onda 5 client setters, WS state emission, PIN/infantil privacy, and new WS commands. */
  pthread_mutex_lock(&mkMtx);
  mkParearErroStatus = 0;
  mkHttpRevogarCnt = 0;
  pthread_mutex_unlock(&mkMtx);
  assert(companion_iniciar_pareamento(0) == 1);
  rodar_frames(43000u, 20);
  mk_ws_injetar("{\"t\":\"parear_pendente\",\"celId\":\"cel1\",\"nome\":\"iPhone\",\"escopo\":\"perfil\",\"perfilDono\":0}");
  companion_atualizar(43500u);
  assert(companion_confirmar_pareamento("cel1", 1) == 1);
  rodar_frames(43600u, 10);
  assert(companion_teste_ws_ativo() == 1);

  {
    CompEstadoTela st;
    CompCmd cmd;
    int txIni = mkWsAtual->txN;
    memset(&st, 0, sizeof st);
    snprintf(st.tela, sizeof st.tela, "%s", "home");
    st.perfil = 1;
    snprintf(st.perfilNome, sizeof st.perfilNome, "%s", "Henrique");
    companion_publicar_estado(&st);
    companion_definir_grupo("482910", "votando", "Duna: Parte Dois", 3, 2);
    companion_definir_resenha("tt15239678", 9, 1, "https://boxd.it/5xyz");
    companion_definir_diario(64);
    companion_atualizar(44000u);
    assert(mkWsAtual->txN > txIni);
    {
      const char *sent = mkWsAtual->tx[mkWsAtual->txN - 1];
      assert(strstr(sent, "\"grupoCod\":\"482910\"") != NULL);
      assert(strstr(sent, "\"grupoFase\":\"votando\"") != NULL);
      assert(strstr(sent, "\"grupoVencedor\":\"Duna: Parte Dois\"") != NULL);
      assert(strstr(sent, "\"resenhaImdb\":\"tt15239678\"") != NULL);
      assert(strstr(sent, "\"resenhaNota10\":9") != NULL);
      assert(strstr(sent, "\"resenhaSpoiler\":1") != NULL);
      assert(strstr(sent, "\"resenhaLinkLb\":\"https://boxd.it/5xyz\"") != NULL);
      assert(strstr(sent, "\"diarioTotal\":64") != NULL);
    }

    /* Stack-allocated companion_publicar_estado keeps companion_definir_* values. */
    txIni = mkWsAtual->txN;
    snprintf(st.titulo, sizeof st.titulo, "%s", "Arrival");
    companion_publicar_estado(&st);
    companion_atualizar(44100u);
    assert(mkWsAtual->txN > txIni);
    assert(strstr(mkWsAtual->tx[mkWsAtual->txN - 1], "\"grupoCod\":\"482910\"") != NULL);
    assert(strstr(mkWsAtual->tx[mkWsAtual->txN - 1], "\"diarioTotal\":64") != NULL);

    /* Incoming Onda 5 WS commands arrive cleanly in adult mode. */
    {
      uint32_t gen = companion_teste_motor()->geracao;
      char rxMsg[256];
      snprintf(rxMsg, sizeof rxMsg,
               "{\"t\":\"cmd\",\"geracao\":%u,\"celId\":\"cel1\",\"op\":\"grupo_votar\",\"imdb\":\"tt15239678\",\"valor\":\"topo\"}",
               gen);
      mk_ws_injetar(rxMsg);
      snprintf(rxMsg, sizeof rxMsg,
               "{\"t\":\"cmd\",\"geracao\":%u,\"celId\":\"cel1\",\"op\":\"resenha_atualizada\",\"imdb\":\"tt15239678\",\"nota10\":8,\"spoiler\":0}",
               gen);
      mk_ws_injetar(rxMsg);
      companion_atualizar(44200u);
      assert(companion_pegar_cmd(&cmd) == 1 && cmd.tipo == COMP_CMD_GRUPO_VOTAR);
      assert(companion_pegar_cmd(&cmd) == 1 && cmd.tipo == COMP_CMD_RESENHA_ATUALIZADA && cmd.nota10 == 8);
    }

    /* Entering PIN hides ALL Onda 5 mirror fields on WS immediately. */
    txIni = mkWsAtual->txN;
    st.pinAtivo = 1;
    companion_publicar_estado(&st);
    companion_atualizar(44300u);
    assert(mkWsAtual->txN > txIni);
    {
      const char *sent = mkWsAtual->tx[mkWsAtual->txN - 1];
      assert(strstr(sent, "\"tela\":\"pin\"") != NULL);
      assert(strstr(sent, "\"grupoCod\":\"\"") != NULL);
      assert(strstr(sent, "\"resenhaImdb\":\"\"") != NULL);
      assert(strstr(sent, "\"diarioTotal\":0") != NULL);
      assert(strstr(sent, "482910") == NULL);
      assert(strstr(sent, "tt15239678") == NULL);
      assert(strstr(sent, "5xyz") == NULL);
    }
  }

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

#elif defined(TESTE_BUSCA)

#include "../src/companionui.c"

static FarolVozEstado estadoVoz = FV_QR;
FarolVozEstado farolvozui_estado(void) { return estadoVoz; }

int main(void) {
  strcpy(buscaVoz.nome, "Alex");
  assert(companionui_busca_comando("Arrival"));
  assert(companionui_busca_comando(""));
  assert(!strcmp(companionui_busca_consulta(), "Arrival"));

  /* O nome ainda existe durante a transição de E03a para o QR. */
  buscaVoz.qr = 1;
  assert(!companionui_busca_comando("Duna"));
  buscaVoz.nome[0] = 0;
  assert(!companionui_busca_comando(""));
  assert(!strcmp(buscaVoz.texto, "Arrival"));

  buscaVoz.qr = 0;
  assert(!companionui_busca_comando("Duna"));
  strcpy(buscaVoz.nome, "Alex");
  buscaVoz.saindo = 1;
  assert(!companionui_busca_comando("Duna"));
  buscaVoz.saindo = 0;
  estadoVoz = FV_INATIVO;
  assert(!companionui_busca_comando("Duna"));
  puts("companion_busca: ok");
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
static int uiQrSolto;
void celb_qr_soltar(void) { uiQrSolto++; }
static float uiScrimAlpha = -1.0f;
static int uiClockOverlap = 0;
static int uiCarregando, uiPedidos, uiListagens, uiAlvos;
static int uiBloqueio, uiVerificando;
static int uiConfirmadoAceitar = -1;
static int uiDecisoes, uiRevogacoes, uiChamadas;
static char uiAparelho[COMP_ID_MAX];
typedef struct UiAlvo { PonteiroFn foco, ativar; int a, b; GfxRect r; } UiAlvo;
static UiAlvo uiClique[32];
static int uiCliques, uiFocos;
static float uiAlfaFoco;
static int uiSawGrupo = 0;
static int uiSawResenha = 0;
static int uiSawLetterboxd = 0;
static int uiSawAcessos = 0;
static int uiSawPin = 0;
static char uiUltMotivo[32];

int companion_iniciar(void) { return 1; }
void companion_encerrar(void) {}
void companion_atualizar(uint32_t a) { (void)a; }
int companion_disponivel(void) { return 1; }
void companion_publicar_estado(const CompEstadoTela *st) { (void)st; }
void companion_definir_grupo(const char *c, const char *f, const char *v, int m, int p) {
  (void)c; (void)f; (void)v; (void)m; (void)p;
}
void companion_definir_resenha(const char *i, int n, int s, const char *l) {
  (void)i; (void)n; (void)s; (void)l;
}
void companion_definir_diario(int t) { (void)t; }
int companion_iniciar_pareamento(int escopo) {
  uiPedidos++;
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
  uiDecisoes++;
  uiConfirmadoAceitar = aceitar;
  uiPar.estado = aceitar ? COMP_PAR_CONFIRMADO : COMP_PAR_RECUSADO;
  return 1;
}
void companion_recarregar_dispositivos(void) { uiListagens++; }
int companion_dispositivos(CompDispositivo *out, int max) {
  int i, n = uiNDisps < max ? uiNDisps : max;
  for (i = 0; i < n; i++) out[i] = uiDisps[i];
  return n;
}
int companion_revogar(const char *celId) {
  uiRevogacoes++;
  snprintf(uiAparelho, sizeof uiAparelho, "%s", celId);
  for (int i = 0; i < uiNDisps; i++) {
    if (strcmp(celId, uiDisps[i].celId)) continue;
    memmove(&uiDisps[i], &uiDisps[i+1], (size_t)(--uiNDisps - i) * sizeof *uiDisps);
    return 1;
  }
  return 0;
}
static int uiEscopos;
int companion_definir_escopo(const char *celId, int casa) {
  (void)casa;
  uiEscopos++;
  snprintf(uiAparelho, sizeof uiAparelho, "%s", celId);
  return 1;
}
int companion_chamar_celular(const char *celId, const char *motivo) {
  uiChamadas++;
  snprintf(uiAparelho, sizeof uiAparelho, "%s", celId);
  snprintf(uiUltMotivo, sizeof uiUltMotivo, "%s", motivo ? motivo : "");
  return 1;
}
int companion_enviar_bilhete_sala(const char *s, const char *c, const char *id) { (void)s; (void)c; (void)id; return 1; }
int companion_conectado_n(void) { return uiNDisps; }
int companion_digitando_nome(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_pegar_busca(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_pegar_cmd(CompCmd *out) { (void)out; return 0; }
int companion_pegar_confirmacao(CompConfirmacao *out) { (void)out; return 0; }
int companion_pegar_aviso(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_perfil_atual_nome(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int companion_carregando_dispositivos(void) { return uiCarregando; }

/* UI module stubs */
/* anim_politica_reduzida: o weak de anim.h basta (companionui.h inclui anim.h). */
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float a) { (void)a; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (cr == .25f && cg == .55f && cb == .95f && raio == NV_RAIO_PILL) {
    uiFocos++;
    uiAlfaFoco = ca;
  }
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
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor) {
  (void)r; (void)cx; (void)cy; (void)rx; (void)ry; (void)n; (void)pos; (void)cor;
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_modal_blur_invalidar(void) {}
void gfx_transformar(float x, float y, float s, float dx, float dy) {
  (void)x; (void)y; (void)dx; (void)dy;
  assert(s >= .96f && s <= 1.061f);
}
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){0}; }
float gfx_tex_aspect_atual;
void gfx_girar(float rad, float x, float y) { (void)rad; (void)x; (void)y; }
void gfx_sem_girar(void) {}
void gfx_sombra_caixa(GfxRect card, float raio, float dx, float dy, float blur, unsigned cor) {
  (void)card; (void)raio; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py, float raio,
              float cr, float cg, float cb, float ca) {
  if (tex) assert(tex == 7 && modo == GFX_TELA_ARTE && px == gfx_tex_aspect_atual);
  (void)r; (void)foco; (void)py; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_brilho_topo(GfxRect r, float raio, float alcance, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)alcance; (void)cr; (void)cg; (void)cb; (void)ca;
}
void celb_qr_desenhar_placa(const char *url, float x, float y, float lado, float raio, float a) {
  (void)url; (void)x; (void)y; (void)lado; (void)raio; (void)a;
}
void celb_qr_desenhar_textura(const char *url, float x, float y, float lado, float a) {
  assert(lado == 560.0f - 2 * NV_R_PANEL && a > 0 && a <= 1);
  (void)x; (void)y; (void)lado; (void)a;
  snprintf(uiQrUrl, sizeof uiQrUrl, "%s", url ? url : "");
}
int ajustes_vidro(void) { return 1; }
int ajustes_animacoes_reduzidas_usuario(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return ajustes_animacoes_reduzidas_usuario(); }
int ajustes_foco_branco(void) { return 0; }
/* F07 Trilha B: captura fixa de blur, recorte da lista e veu de folha. */
int gfx_vidro_camada;
int gfx_efeitos_leves(void) { return 0; }
int gfx_efeitos_minimos(void) { return 0; }
GLuint gfx_modal_blur_obter(void) { return 7; }
GLuint gfx_vidro_fonte_fixa(GLuint tex) { (void)tex; return 0; }
void gfx_vidro_cobrir(void) {}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0};
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void gfx_sem_recorte(void) {}
void ajustes_acento(float *r, float *g, float *b) { *r = 0.25f; *g = 0.55f; *b = 0.95f; }
float ajustes_acento_tinta(float *r, float *g, float *b) {
  if (r) *r = 0.2f;
  if (g) *g = 0.6f;
  if (b) *b = 1.0f;
  return 0.0f;
}
int ajustes_foco_acento(void) { return 0; }
void gfx_degrade(GfxRect r, float ra, int h, int n, const float *p, const unsigned *c) {
  (void)r;(void)ra;(void)h;(void)n;(void)p;
  uiFocos++;                              // a placa do foco (pn_foco)
  uiAlfaFoco = (float)(c[0] & 255u) / 255.0f;
}
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return (TxtEstilo)0; }
void ajustes_acento_marca(float *r, float *g, float *b) { *r = 0.45f; *g = 0.72f; *b = 1.0f; }
const char *i18n(const char *s) {
  /* Verify no technical jargon reaches visible UI strings. */
  assert(strstr(s, "Durable") == NULL);
  assert(strstr(s, "RFC") == NULL);
  assert(strstr(s, "hibern") == NULL);
  assert(strstr(s, "geracao #") == NULL);
  assert(strstr(s, "WS ") == NULL);
  assert(strstr(s, "Worker") == NULL);
  assert(strstr(s, "Onda 5") == NULL);
  if (strstr(s, "Disponível apenas em perfis adultos.")) uiBloqueio = 1;
  if (strstr(s, "Verificando celulares...")) uiVerificando = 1;
  if (strstr(s, "grupo")) uiSawGrupo = 1;
  if (strstr(s, "resenhas")) uiSawResenha = 1;
  if (strstr(s, "Letterboxd")) uiSawLetterboxd = 1;
  if (strstr(s, "editar canais e fontes") && strstr(s, "registro da TV")) uiSawAcessos = 1;
  if (strstr(s, "PINs só podem ser digitados na TV")) uiSawPin = 1;
  return s;
}
void ponteiro_camada(void) { uiCliques = uiFocos = 0; uiAlfaFoco = 0; }
void ponteiro_ocultar(void) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int ia, int ib) {
  if (f) uiAlvos++;
  assert(uiCliques < 32);
  uiClique[uiCliques++] = (UiAlvo){f, a, ia, ib, {x, y, w, h}};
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
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) {
  (void)r; (void)g; (void)b;
  txt_desenhar_alpha(l, x, y, alpha);
}
void gfx_sombra_caixa_sob(GfxRect r, float raio, float dx, float dy, float blur, unsigned rgba, float a) {
  (void)r; (void)raio; (void)dx; (void)dy; (void)blur; (void)rgba; (void)a;
}
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 10 : 0; }
float txt_bloco_bruto(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)leading; (void)alpha; (void)maxLinhas;
  i18n(s ? s : "");
  return 48.0f;
}

static void ui_repouso(void) {
  for (int i = 0; i < 24; i++) companionui_atualizar(.016f, 10000u + 16u * i);
}

static SDL_Event ui_pressao(SDL_Keycode tecla) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = tecla;
  return e;
}

static void ui_soltar(SDL_Event e) {
  e.type = SDL_KEYUP;
  assert(!companionui_gesto(&e));
  assert(!companionui_evento(&e));
}

static void ui_tecla(SDL_Keycode tecla) {
  SDL_Event e = ui_pressao(tecla);
  assert(!companionui_gesto(&e));
  assert(companionui_evento(&e));
  ui_soltar(e);
}

static void ui_lista(const char *ids) {
  uiNDisps = (int)strlen(ids);
  assert(uiNDisps <= COMP_MAX_DISPOSITIVOS);
  for (int i = 0; i < uiNDisps; i++) {
    uiDisps[i] = (CompDispositivo){0};
    uiDisps[i].celId[0] = uiDisps[i].nome[0] = ids[i];
  }
}

static void ui_pedido(void) {
  uiPar.estado = COMP_PAR_PENDENTE;
  strcpy(uiPar.celId, "telefone");
  strcpy(uiPar.celNome, "Pixel");
  companionui_atualizar(0, 11000u);
  companionui_desenhar(11000u);
  /* Primeiro quadro de T1. O botão já é opaco e clicável. */
  assert(uiFocos == 1 && uiAlfaFoco == 1 && uiCliques >= 3);
  assert(uiClique[2].ativar && uiClique[2].r.x == 800.0f);
}

static void ui_conectar(void) {
  ui_lista("A");
  companionui_abrir_gerenciar();
  ui_repouso();
  for (int i = 0; i < 3; i++) ui_tecla(SDLK_DOWN); /* Tocar, Quem usa, Desconectar, Conectar */
  ui_tecla(SDLK_RETURN);
  ui_repouso();
  assert(uiPar.estado == COMP_PAR_PRONTO);
}

static void ui_testar_gestos(void) {
  int decisoes = uiDecisoes;
  SDL_Event ok = ui_pressao(SDLK_RETURN);
  ui_conectar();
  /* A tecla de S-18 não aceita a solicitação recebida depois. */
  assert(companionui_evento(&ok));
  ui_pedido();
  assert(companionui_evento(&ok) && uiDecisoes == decisoes);
  ui_soltar(ok);
  assert(companionui_evento(&ok));
  assert(companionui_evento(&ok));
  assert(uiDecisoes == decisoes + 1 && uiConfirmadoAceitar == 1);
  int listas = uiListagens;
  companionui_atualizar(.016f, 11016u);
  assert(companionui_evento(&ok)); /* Sem repeat durante o dip. */
  ui_repouso();
  assert(companionui_evento(&ok)); /* e após S-38. */
  assert(uiListagens == listas && uiPar.estado == COMP_PAR_CONFIRMADO);
  ui_soltar(ok);
  ui_tecla(SDLK_RETURN);
  assert(uiListagens == listas + 1);

  /* Dois controles com a mesma ação e scancodes distintos antes da
   * folha avulsa. Fora da folha os holds continuam sendo da origem. */
  companionui_fechar_imediato();
  SDL_Event outro = ok;
  ok.key.keysym.scancode = 40;
  outro.key.keysym.scancode = 88;
  assert(!companionui_gesto(&ok) && !companionui_gesto(&ok));
  assert(!companionui_gesto(&outro));
  CompConfirmacao cf = {0};
  strcpy(cf.celId, "telefone");
  companionui_abrir_confirmacao(&cf);
  companionui_desenhar(11100u);
  assert(uiFocos == 1 && uiAlfaFoco == 1);
  assert(companionui_gesto(&ok) && companionui_gesto(&outro));
  ui_soltar(ok);
  assert(companionui_gesto(&outro) && uiDecisoes == decisoes + 1);
  assert(!companionui_gesto(&ok) && companionui_evento(&ok));
  assert(uiDecisoes == decisoes + 2 && !companionui_aberta());
  ui_soltar(ok);
  ui_soltar(outro);

  /* Perda real de foco encerra o gesto sem KEYUP e sem consumir o evento. */
  ui_conectar();
  assert(!companionui_gesto(&ok) && companionui_evento(&ok));
  ui_pedido();
  assert(companionui_gesto(&ok));
  SDL_Event perdeu = {0};
  perdeu.type = SDL_WINDOWEVENT;
  perdeu.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  assert(!companionui_gesto(&perdeu));
  assert(!companionui_gesto(&ok) && companionui_evento(&ok));
  assert(uiDecisoes == decisoes + 3 && uiConfirmadoAceitar);
  perdeu.type = SDL_APP_WILLENTERBACKGROUND;
  assert(!companionui_evento(&perdeu));
  assert(!companionui_gesto(&ok));
  ui_soltar(ok);

  /* O clique é independente do OK retido no controle. */
  ui_conectar();
  assert(!companionui_gesto(&ok) && companionui_evento(&ok));
  ui_pedido();
  assert(companionui_gesto(&ok));
  UiAlvo permitir = uiClique[2];
  permitir.ativar(permitir.a, permitir.b);
  assert(uiDecisoes == decisoes + 4 && uiConfirmadoAceitar);
  ui_soltar(ok);
}

static void ui_testar_volta(void) {
  for (int clique = 0; clique <= 1; clique++) {
    int decisoes = uiDecisoes;
    ui_conectar();
    int pedidos = uiPedidos;
    ui_pedido();
    companionui_atualizar(.016f, 11016u);
    companionui_desenhar(11016u);
    UiAlvo permitir = uiClique[2];
    if (clique) uiClique[0].ativar(uiClique[0].a, uiClique[0].b);
    else ui_tecla(SDLK_ESCAPE);
    assert(uiDecisoes == decisoes + 1 && !uiConfirmadoAceitar);
    assert(companionui_aberta() && uiPar.estado == COMP_PAR_NENHUM);
    companionui_desenhar(11016u);
    assert(uiFocos == 1 && uiAlfaFoco == 1);
    permitir.ativar(permitir.a, permitir.b);
    assert(uiDecisoes == decisoes + 1 && uiPedidos == pedidos);
    ui_tecla(SDLK_RETURN);
    assert(uiPedidos == pedidos + 1); /* Só o novo OK aciona Conectar. */
    companionui_fechar_imediato();

    CompConfirmacao cf = {0};
    strcpy(cf.celId, "externo");
    companionui_abrir_confirmacao(&cf);
    ui_repouso();
    companionui_desenhar(11500u);
    if (clique) uiClique[0].ativar(uiClique[0].a, uiClique[0].b);
    else ui_tecla(SDLK_ESCAPE);
    assert(uiDecisoes == decisoes + 2 && !uiConfirmadoAceitar);
    assert(!companionui_aberta() && companionui_folha_fechando());
    ui_repouso();
    assert(!companionui_folha_fechando());
  }
}

static void ui_testar_lista(void) {
  int chamadas = uiChamadas, revogacoes = uiRevogacoes, pedidos = uiPedidos;
  ui_lista("ABC");
  companionui_abrir_gerenciar();
  ui_repouso();
  ui_tecla(SDLK_RIGHT);
  ui_tecla(SDLK_DOWN);
  ui_tecla(SDLK_RETURN); /* B/Quem usa */
  assert(uiEscopos == 1 && !strcmp(uiAparelho, "B") && uiRevogacoes == revogacoes);
  ui_tecla(SDLK_DOWN); /* B/Desconectar */
  companionui_desenhar(12000u);
  UiAlvo antigo = uiClique[6];
  assert(antigo.ativar && antigo.foco);
  ui_lista("BC");
  ui_repouso();
  antigo.foco(antigo.a, antigo.b);
  antigo.ativar(antigo.a, antigo.b);
  assert(uiRevogacoes == revogacoes && uiChamadas == chamadas);
  ui_tecla(SDLK_RETURN);
  assert(uiRevogacoes == revogacoes + 1 && !strcmp(uiAparelho, "B"));

  ui_lista("AB");
  companionui_abrir_gerenciar();
  ui_repouso();
  ui_tecla(SDLK_RIGHT); /* B/Chamar */
  ui_lista("CAB");
  ui_repouso();
  ui_lista("BAC"); /* Reordenação entre o último desenho e o OK. */
  ui_tecla(SDLK_RETURN);
  assert(uiChamadas == chamadas + 1 && !strcmp(uiAparelho, "B"));
  ui_tecla(SDLK_DOWN);
  ui_tecla(SDLK_DOWN);
  ui_lista("AC"); /* B sumiu. Nada de revogar A ou C, nem abrir QR. */
  ui_tecla(SDLK_RETURN);
  assert(uiRevogacoes == revogacoes + 1 && uiPedidos == pedidos);
  companionui_desenhar(12100u);
  ui_lista("DAC");
  ui_repouso();
  ui_tecla(SDLK_RETURN);
  assert(uiPedidos == pedidos + 1 && uiRevogacoes == revogacoes + 1);
  companionui_fechar_imediato();

  ui_lista("AB");
  companionui_abrir_gerenciar();
  ui_repouso();
  companionui_desenhar(12200u);
  antigo = uiClique[3]; /* A/Desconectar */
  ui_lista("CB");
  antigo.ativar(antigo.a, antigo.b); /* Nem um ciclo de render entre os dois. */
  assert(uiRevogacoes == revogacoes + 1 && uiChamadas == chamadas + 1);
}

int main(void) {
  SDL_Event ev;
  CompConfirmacao cf;

  /* 1. Empty manage devices opens cleanly and allows switching to pairing via OK. */
  companionui_abrir_gerenciar();
  assert(companionui_aberta() == 1);
  companionui_atualizar(0.5f, 100u);
  companionui_desenhar(100u);
  assert(uiScrimAlpha == 1.0f); /* A página é opaca; só a folha recebe o véu. */
  assert(uiClockOverlap == 0);
  assert(uiSawResenha && uiSawLetterboxd);

  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  assert(companionui_evento(&ev) == 1);
  ui_soltar(ev);
  uiSawGrupo = uiSawResenha = uiSawLetterboxd = 0;
  uiSawAcessos = uiSawPin = 0;
  companionui_atualizar(0.5f, 200u);
  companionui_desenhar(200u);
  assert(strcmp(uiQrUrl, "https://j.local/c/483921") == 0);
  assert(uiClockOverlap == 0);
  assert(uiSawGrupo && uiSawResenha && uiSawLetterboxd);
  assert(uiSawAcessos && uiSawPin);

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
  companionui_atualizar(0.2f, 260u);   /* T8: passa o marco M = 80 ms */
  companionui_atualizar(0.016f, 270u);
  ev.key.keysym.sym = SDLK_RETURN;
  assert(companionui_evento(&ev) == 1);
  ui_soltar(ev);
  assert(uiConfirmadoAceitar == 1);

  /* Standalone confirmation dialog works cleanly and ESC closes. */
  companionui_fechar();
  companionui_atualizar(2.0f, 500u);
  assert(companionui_aberta() == 0);

  memset(&cf, 0, sizeof cf);
  snprintf(cf.celId, sizeof cf.celId, "%s", "c2");
  snprintf(cf.celNome, sizeof cf.celNome, "%s", "iPhone");
  companionui_abrir_confirmacao(&cf);
  ui_repouso();
  companionui_atualizar(1.0f, 600u);
  assert(!companionui_mostra_relogio());
  companionui_desenhar(600u);
  assert(uiScrimAlpha == 1.0f); /* o pedido ocupa a tela inteira */
  assert(uiClockOverlap == 0);
  ev.key.keysym.sym = SDLK_RIGHT;
  assert(companionui_evento(&ev) == 1);
  ev.key.keysym.sym = SDLK_RETURN;
  assert(companionui_evento(&ev) == 1);
  ui_soltar(ev);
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
  ui_soltar(ev);
  assert(strcmp(uiUltMotivo, COMP_MOTIVO_CENTRAL) == 0);
  ev.key.keysym.sym = SDLK_DOWN;   /* Quem usa, Desconectar */
  assert(companionui_evento(&ev) == 1);
  assert(companionui_evento(&ev) == 1);
  ev.key.keysym.sym = SDLK_RETURN; /* Revogar */
  assert(companionui_evento(&ev) == 1);
  ui_soltar(ev);
  assert(uiNDisps == 0);

  /* Error pairing sub-view renders centered wrapped text cleanly without clock overlap. */
  companionui_abrir_parear();
  uiPar.estado = COMP_PAR_ERRO;
  snprintf(uiPar.erro, sizeof uiPar.erro, "%s",
           "Phone connection isn't available right now because of a long test string.");
  companionui_atualizar(1.0f, 800u);
  companionui_desenhar(800u);
  assert(uiClockOverlap == 0);

  /* S-17: sem alvo até a lista chegar, mesmo se chegar OK. */
  int pedidos = uiPedidos;
  uiCarregando = 1;
  uiAlvos = 0;
  companionui_abrir_gerenciar();
  companionui_atualizar(.5f, 900u);
  assert(companionui_mostra_relogio());
  companionui_desenhar(900u);
  assert(uiVerificando && !uiAlvos);
  assert(companionui_evento(&ev) && pedidos == uiPedidos);
  ui_soltar(ev);
  uiCarregando = 0;
  companionui_atualizar(.016f, 916u);
  companionui_desenhar(916u);
  assert(uiAlvos == 1);

  /* S-21: o bloqueio não solicita lista, não cria QR e devolve o controle. */
  int listagens = uiListagens;
  uiQrUrl[0] = 0;
  uiAlvos = 0;
  companionui_abrir_bloqueio();
  companionui_atualizar(1.0f, 7000u);
  assert(companionui_mostra_relogio());
  companionui_desenhar(7000u);
  assert(uiBloqueio && companionui_bloqueio() && companionui_aberta());
  assert(!uiClockOverlap && uiPedidos == pedidos && uiListagens == listagens && !uiQrUrl[0] && !uiAlvos);
  ev.key.keysym.sym = SDLK_ESCAPE;
  assert(companionui_evento(&ev));
  companionui_atualizar(1.0f, 8000u);
  assert(!companionui_aberta() && !companionui_bloqueio() && !companionui_mostra_relogio());

  /* PIN ou troca de perfil não deixam um único quadro de QR em fade. */
  assert(!ajustes_animacoes_reduzidas_usuario());
  companionui_abrir_parear();
  companionui_atualizar(1.0f, 9000u);
  companionui_desenhar(9000u);
  assert(uiPar.estado == COMP_PAR_PRONTO && uiQrUrl[0] && !uiQrSolto);
  uiQrUrl[0] = 0;
  uiAlvos = 0;
  companionui_fechar_imediato();
  companionui_desenhar(9000u);
  assert(uiQrSolto == 1 && !uiQrUrl[0] && !uiAlvos);
  assert(uiPar.estado == COMP_PAR_NENHUM && !companionui_aberta() && !companionui_mostra_relogio());
  assert(!companionui_evento(&ev));
  companionui_fechar_imediato();
  assert(uiQrSolto == 1);

  ui_testar_gestos();
  ui_testar_volta();
  ui_testar_lista();
  printf("companionui_smoke: ok\n");
  return 0;
}

#endif
