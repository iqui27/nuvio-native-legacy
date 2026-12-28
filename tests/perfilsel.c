// A REGRA DA TELA DE ESCOLHA DE PERFIL, sem SDL e sem rede.
//
// O que este teste prova, e por que cada coisa importa:
//
//   1. QUANDO A TELA APARECE. Zero perfis e um perfil destravado nao perguntam
//      nada; um perfil TRAVADO pergunta (senao o PIN estaria desligado); dois
//      ou mais perguntam UMA VEZ POR SESSAO.
//   2. QUE ELA VOLTA NO SEGUNDO ARRANQUE. Era o defeito: perfil.txt ligava a
//      bandeira de "ja escolheu" e a tela nunca mais aparecia — numa TV de sala
//      isso faz o app gravar o progresso no perfil de quem desligou ontem.
//   3. QUE ELA TEM O QUE DESENHAR NO PRIMEIRO QUADRO. A lista vem de um cache
//      em disco; sem ele a tela so poderia abrir depois da rede responder, ou
//      seja POR CIMA de uma home ja visivel.
//   4. QUAL PERFIL NASCE FOCADO. O ativo, nao o primeiro.
//   5. O QUE O PIN ERRADO FAZ: nada. O perfil ativo nao se mexe.
//
// Duas ETAPAS, em dois processos, porque "o segundo arranque" nao e um estado
// que se possa fabricar dentro do primeiro: a memoria do modulo tem de morrer
// junto com o processo, e so o disco atravessar.
//
//   tests/perfilsel.sh
#include "perfis.h"
#include "admin.h"
#include "ilha.h"
#include "ilhaacao.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "nvtmp.h"
static int servidoresTrocas, sessoesEncerradas, desfazerChamadas;
static void encerrarSessao(void) { sessoesEncerradas++; ilhaacao_abrir_sessao(); }
static void desfazerFake(const void *ctx) { (void)ctx; desfazerChamadas++; }
static void postarAcaoComDesfazer(void) {
  static int ctx;
  IlhaAcao a;
  memset(&a, 0, sizeof a);
  a.frase = "Salvo";
  a.desfazer = desfazerFake;
  a.ctx = &ctx;
  a.ctxN = sizeof ctx;
  ilhaacao_feita(&a);
}
// ilhaacao.c entra aqui sem SDL nem textura: so a disponibilidade do Desfazer.
int layout_modo_mobile(void) { return 0; }
const char *i18n(const char *s) { return s; }
int tex_falhou(const char *caminho) { (void)caminho; return 0; }
unsigned int tex_obter_larg(const char *caminho, float largura) { (void)caminho; (void)largura; return 0; }
void ilha_acao(const char *icone, const char *texto, int tipo, const char *poster,
               const GfxRect *de, const IlhaModal *modal) {
  (void)icone; (void)texto; (void)tipo; (void)poster; (void)de; (void)modal;
}
void servidores_perfil_trocou(void) { servidoresTrocas++; } // not linked here
void trava_invalidar_autorizacoes(void) {} // playback lock is outside this profile gate
int perfil_regra_tempo(float seconds) { (void)seconds; return 0; }
void plugins_perfil_mudou(void) {}     // plugins.c is not linked here
// Recommendation/social modules are outside this profile-gate fixture. The
// consent answer only needs to be non-zero so it does not veto eligibility.
int perfil_infantil(int idx) { (void)idx; return 0; }
int farolconsent_estado_perfil(int perfil) { (void)perfil; return 1; }
void sensesofa_reavaliar(void) {}
void senseregras_apagar_perfil(int perfil) { (void)perfil; }
void senseregras_esquecer(void) {}
void sensebyok_esquecer_tudo(void) {}
static int avatarApagados[CONTA_PERFIL_MAX], avatarApagadosN;
static unsigned vagasEncerradas, permissoesEncerradas;
void farolconsent_esquecer_perfil(int perfil) {
  assert(perfil >= 1 && perfil <= CONTA_PERFIL_MAX);
  permissoesEncerradas |= 1u << (perfil - 1);
}
void estreia21_esquecer_vaga(int perfil, const char *conta) {
  assert(perfil >= 1 && perfil <= CONTA_PERFIL_MAX && conta && !strcmp(conta, "usuario-de-teste"));
  vagasEncerradas |= 1u << (perfil - 1);
}
void avatar_store_apagar_perfil(int perfil) {
  if (avatarApagadosN < CONTA_PERFIL_MAX) avatarApagados[avatarApagadosN++] = perfil;
}

// --- pasta de dados de mentira ----------------------------------------------
static const char *pasta(void) {
  const char *p = getenv("NUVIO_TESTE_DIR");
  return p ? p : nvt_dir();
}
static void caminho(char *dst, size_t tam, const char *nome) {
  snprintf(dst, tam, "%s/%s", pasta(), nome);
}
char *dados_ler(const char *nome) {
  char c[512]; long z; char *b; FILE *f;
  caminho(c, sizeof c, nome);
  f = fopen(c, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); z = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)z + 1);
  if (!b) { fclose(f); return NULL; }
  if (fread(b, 1, (size_t)z, f) != (size_t)z) { free(b); fclose(f); return NULL; }
  b[z] = 0; fclose(f); return b;
}
int dados_gravar(const char *nome, const char *conteudo) {
  char c[512]; FILE *f;
  caminho(c, sizeof c, nome);
  f = fopen(c, "wb");
  if (!f) return 0;
  fputs(conteudo, f); fclose(f); return 1;
}
// fileiras.c nao entra neste teste; o perfil so avisa a troca.
void fil_definir_perfil(int p) { (void)p; }
void cf_definir_perfil(int p) { (void)p; }
void ov_definir_perfil(int p) { (void)p; }
// fontepref.c idem: a fonte lembrada tambem e por perfil, e perfis.c so avisa.
void fontepref_definir_perfil(int p) { (void)p; }
void legmem_definir_perfil(int p) { (void)p; }
void audiomem_definir_perfil(int p) { (void)p; }
// arteescolha.c idem (#142): a arte escolhida a mao e por perfil.
void arteesc_definir_perfil(int p) { (void)p; }
// O ajuste "Usar os addons do perfil principal" (ajustes.c): o teste escolhe.
static int addonsDoPrincipal = 1;
int ajustes_addons_do_principal(void) { return addonsDoPrincipal; }
int dados_apagar(const char *nome) {
  char c[512]; caminho(c, sizeof c, nome); return remove(c) == 0;
}

// --- servidor de mentira ------------------------------------------------------
//
// As respostas sao as do contrato (PLANO-CONTA-SYNC secao 1.5, mapProfileRow) e
// nao inventadas: e por isso que este teste pega quando um campo novo deixa de
// ser lido. `sync_pull_profile_locks` devolve UMA LINHA POR PERFIL, com
// pin_enabled false onde nao ha PIN — que foi a armadilha que ja trancou todos
// os perfis de uma conta de uma vez.
static const char *PERFIS_JSON =
  "[{\"profile_index\":1,\"name\":\"Henrique\",\"avatar_color_hex\":\"#1E88E5\","
  "\"avatar_id\":\"avatar_lalo\",\"avatar_url\":null,"
  "\"profile_background_id\":\"bg_1\","
  "\"profile_background_url\":\"https://exemplo.invalido/fundo1.jpg\","
  "\"uses_primary_addons\":true,\"uses_primary_plugins\":false,\"is_primary\":true},"
  "{\"profile_index\":2,\"name\":\"Álvaro\",\"avatar_color_hex\":\"#E53935\","
  "\"avatar_url\":\"https://exemplo.invalido/av2.png\","
  "\"profile_background_url\":null,"
  "\"uses_primary_plugins\":true,\"is_primary\":false},"
  "{\"profile_index\":3,\"name\":\"Infantil\",\"avatar_color_hex\":\"#43A047\","
  "\"avatar_url\":null,\"profile_background_url\":null,"
  "\"uses_primary_plugins\":false,\"is_primary\":false}]";

static const char *LOCKS_JSON =
  "[{\"profile_id\":1,\"pin_enabled\":false},"
  "{\"profile_id\":2,\"pin_enabled\":false},"
  "{\"profile_id\":3,\"pin_enabled\":true}]";

static const char *SEM_ALVARO_JSON =
  "[{\"profile_index\":1,\"name\":\"Henrique\",\"avatar_color_hex\":\"#1E88E5\",\"is_primary\":true},"
  "{\"profile_index\":3,\"name\":\"Infantil\",\"avatar_color_hex\":\"#43A047\",\"is_primary\":false}]";
static const char *SEM_ALVARO_LOCKS =
  "[{\"profile_id\":1,\"pin_enabled\":false},"
  "{\"profile_id\":3,\"pin_enabled\":true}]";

static const char *COM_QUARTO_JSON =
  "[{\"profile_index\":1,\"name\":\"Henrique\",\"avatar_color_hex\":\"#1E88E5\",\"is_primary\":true},"
  "{\"profile_index\":2,\"name\":\"Álvaro\",\"avatar_color_hex\":\"#E53935\"},"
  "{\"profile_index\":3,\"name\":\"Infantil\",\"avatar_color_hex\":\"#43A047\"},"
  "{\"profile_index\":4,\"name\":\"Novo\",\"avatar_color_hex\":\"#26A69A\"}]";
static const char *COM_QUARTO_LOCKS =
  "[{\"profile_id\":1,\"pin_enabled\":false},"
  "{\"profile_id\":2,\"pin_enabled\":false},"
  "{\"profile_id\":3,\"pin_enabled\":true},"
  "{\"profile_id\":4,\"pin_enabled\":false}]";

static const char *UM_PERFIL_JSON =
  "[{\"profile_index\":1,\"name\":\"Sozinho\",\"avatar_color_hex\":\"#1E88E5\"}]";
static const char *UM_LOCK_LIVRE = "[{\"profile_id\":1,\"pin_enabled\":false}]";
static const char *UM_LOCK_TRAVADO = "[{\"profile_id\":1,\"pin_enabled\":true}]";

// O que o servidor de mentira devolve nesta rodada.
static const char *respPerfis = NULL, *respLocks = NULL;
// O PIN que o "servidor" aceita. Guardado aqui, no teste, e nunca no app.
static const char *pinBom = "4271";
static int pinsPedidos, relendoEdicao;
// 1 = o servidor nao responde (TV sem rede). Existe para provar que "nao deu
// para perguntar" nao se confunde com "voce errou o PIN".
static int redeCaida;

// Corrida determinística da sincronização atrasada: o fio 1 trava na segunda
// RPC até a edição local publicar a lista nova.
static int corridaAtiva, corridaTravado, corridaLiberar, corridaResultado = -1;
static int corridaNovoLocks;
static atomic_int corridaNovoResultado;
static pthread_mutex_t corridaTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t corridaSinal = PTHREAD_COND_INITIALIZER;
static __thread int corridaPapel;

const char *sessao_usuario(void) { return "usuario-de-teste"; }
int sessao_identidade_local_copiar(char *usuario, size_t nUsuario, char *jwt, size_t nJwt) {
  snprintf(usuario, nUsuario, "%s", sessao_usuario());
  snprintf(jwt, nJwt, "test-token");
  return 1;
}
void sessao_token_recusado(const char *tok) { (void)tok; assert(0); }
char *sessao_rpc(const char *funcao, const char *corpoJson, int *status);

// O catalogo de avatares oficiais e uma RPC ANONIMA (get_avatar_catalog). Aqui
// ele devolve vazio de proposito: a regra que este teste guarda e QUANDO a tela
// aparece e em que perfil o cursor nasce, e nada disso depende de haver foto.
// Devolver NULL exercita o caminho de "sem catalogo", que e o de quem esta sem
// rede — e ai o avatar continua sendo a inicial no circulo colorido.
const char *nuvem_url(void) { return "https://exemplo.invalido"; }
char *nuvem_rpc_com(const char *funcao, const char *corpoJson,
                    const char *bearer, int *status) {
  if (bearer) {
    assert(!strcmp(bearer, "test-token"));
    return sessao_rpc(funcao, corpoJson, status);
  }
  if (status) *status = 0;
  return NULL;
}

char *sessao_rpc(const char *funcao, const char *corpoJson, int *status) {
  const char *r = NULL;
  if (status) *status = 200;
  if (!strcmp(funcao, "get_sync_owner")) r = "\"441bf572-0000-4000-8000-000000000000\"";
  else if (!strcmp(funcao, "sync_push_profiles")) {
    // A consulta atrasada continua retida mesmo depois do push. Assim a
    // regressão exercita a ordem originalmente ruim: releitura da edição
    // primeiro, resposta velha do sync só depois.
    r = "[]";
  }
  else if (!strcmp(funcao, "sync_pull_profiles")) {
    if (relendoEdicao) {
      // Quadro da estreia enquanto o servidor ainda não respondeu ao editor.
      assert(!perfis_precisa_escolher());
      relendoEdicao = 0;
    }
    if (corridaAtiva && corridaPapel == 3) r = COM_QUARTO_JSON;
    else if (corridaAtiva && corridaPapel == 4) {
      pthread_mutex_lock(&corridaTrava);
      corridaNovoLocks = 1;
      pthread_cond_broadcast(&corridaSinal);
      pthread_mutex_unlock(&corridaTrava);
      if (status) *status = 503;
      return strdup("{\"message\":\"indisponivel\"}");
    }
    else r = corridaAtiva && corridaPapel == 1 ? PERFIS_JSON : respPerfis;
  }
  else if (!strcmp(funcao, "sync_pull_profile_locks")) {
    if (corridaAtiva && corridaPapel == 3) {
      pthread_mutex_lock(&corridaTrava);
      corridaTravado = 1;
      pthread_cond_broadcast(&corridaSinal);
      while (!corridaLiberar) pthread_cond_wait(&corridaSinal, &corridaTrava);
      pthread_mutex_unlock(&corridaTrava);
      r = COM_QUARTO_LOCKS;
    } else if (corridaAtiva && corridaPapel == 4) {
      pthread_mutex_lock(&corridaTrava);
      corridaNovoLocks = 1;
      pthread_cond_broadcast(&corridaSinal);
      pthread_mutex_unlock(&corridaTrava);
      r = LOCKS_JSON;
    } else if (corridaAtiva && corridaPapel == 1) {
      pthread_mutex_lock(&corridaTrava);
      corridaTravado = 1;
      pthread_cond_broadcast(&corridaSinal);
      while (!corridaLiberar) pthread_cond_wait(&corridaSinal, &corridaTrava);
      pthread_mutex_unlock(&corridaTrava);
      r = LOCKS_JSON;
    } else {
      if (corridaAtiva && corridaPapel == 2) {
        pthread_mutex_lock(&corridaTrava);
        corridaNovoLocks = 1;
        pthread_cond_broadcast(&corridaSinal);
        pthread_mutex_unlock(&corridaTrava);
      }
      r = respLocks;
    }
  }
  else if (!strcmp(funcao, "verify_profile_pin")) {
    pinsPedidos++;
    // Sem rede o transporte devolve NULL e status 0, que e o que sessao_rpc faz
    // quando a requisicao nem sai.
    if (redeCaida) { if (status) *status = 0; return NULL; }
    // O PIN VIAJA NO CORPO, e o app tem de monta-lo com o escritor de JSON.
    // Aqui basta procurar o valor certo: se o corpo estivesse malformado (uma
    // aspa nao escapada, por exemplo), a busca falharia e o teste acusaria.
    r = strstr(corpoJson ? corpoJson : "", pinBom) ? "true" : "false";
  }
  return r ? strdup(r) : NULL;
}

static void *fioSyncAtrasado(void *arg) {
  (void)arg;
  corridaPapel = 1;
  corridaResultado = perfis_puxar();
  return NULL;
}

static void corridaEsperarTravado(void) {
  for (int i = 0; i < 2000; i++) {
    pthread_mutex_lock(&corridaTrava);
    int pronto = corridaTravado;
    pthread_mutex_unlock(&corridaTrava);
    if (pronto) return;
    usleep(1000);
  }
  assert(0 && "sync atrasado nao chegou a consulta de PINs");
}

static void *fioSyncNovo(void *arg) {
  (void)arg;
  corridaPapel = 2;
  atomic_store(&corridaNovoResultado, perfis_puxar());
  return NULL;
}

static void regressaoSyncAtrasadoNaoApagaAvatar(void) {
  PerfisPush push[CONTA_PERFIL_MAX];
  pthread_t fio;
  avatarApagadosN = 0;
  corridaAtiva = 1;
  corridaTravado = corridaLiberar = 0;
  corridaResultado = -1;
  assert(pthread_create(&fio, NULL, fioSyncAtrasado, NULL) == 0);
  corridaEsperarTravado();

  respPerfis = COM_QUARTO_JSON;
  respLocks = COM_QUARTO_LOCKS;
  int nPush = perfis_push_atuais(push, CONTA_PERFIL_MAX - 1);
  assert(nPush == 3);
  push[nPush] = (PerfisPush){ .indice = 4, .nome = "Novo", .corHex = "#26A69A",
                              .avatarUrl = "", .usaAddons = 1, .usaPlugins = 1 };
  assert(perfis_editar_sessao(perfis_identidade_geracao(), sessao_usuario(), "test-token",
                              push, nPush + 1, 0, NULL, 0, NULL) == 1);
  assert(perfis_n() == 4);

  pthread_mutex_lock(&corridaTrava);
  corridaLiberar = 1;
  pthread_cond_broadcast(&corridaSinal);
  pthread_mutex_unlock(&corridaTrava);
  assert(pthread_join(fio, NULL) == 0);
  corridaAtiva = 0;

  assert(corridaResultado == 0);
  assert(perfis_n() == 4);
  for (int i = 0; i < avatarApagadosN; i++) assert(avatarApagados[i] != 4);
  puts("sync atrasado pos-criacao: avatar do perfil novo preservado");
}

static void *fioReleituraEditor(void *arg) {
  (void)arg;
  corridaPapel = 3;
  atomic_store(&corridaNovoResultado, perfis_puxar());
  return NULL;
}

static void *fioSyncFalha(void *arg) {
  (void)arg;
  corridaPapel = 4;
  corridaResultado = perfis_puxar();
  return NULL;
}

static void regressaoPublicacaoSegueOrdem(void) {
  pthread_t velho, novo;
  respPerfis = PERFIS_JSON;
  respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  corridaAtiva = 1;
  corridaTravado = corridaLiberar = 0;
  corridaNovoLocks = 0;
  corridaResultado = -1;
  atomic_store(&corridaNovoResultado, -1);
  assert(pthread_create(&velho, NULL, fioSyncAtrasado, NULL) == 0);
  corridaEsperarTravado();

  respPerfis = COM_QUARTO_JSON;
  respLocks = COM_QUARTO_LOCKS;
  assert(pthread_create(&novo, NULL, fioSyncNovo, NULL) == 0);
  for (int i = 0; i < 2000; i++) {
    pthread_mutex_lock(&corridaTrava);
    int pronto = corridaNovoLocks;
    pthread_mutex_unlock(&corridaTrava);
    if (pronto) break;
    usleep(1000);
    assert(i + 1 < 2000);
  }
  // O segundo pull já terminou a rede, mas não pode publicar antes do primeiro.
  usleep(20000);
  assert(atomic_load(&corridaNovoResultado) == -1);
  assert(perfis_n() == 3);

  pthread_mutex_lock(&corridaTrava);
  corridaLiberar = 1;
  pthread_cond_broadcast(&corridaSinal);
  pthread_mutex_unlock(&corridaTrava);
  assert(pthread_join(velho, NULL) == 0);
  assert(pthread_join(novo, NULL) == 0);
  corridaAtiva = 0;

  assert(corridaResultado == 3);
  assert(atomic_load(&corridaNovoResultado) == 4);
  assert(perfis_n() == 4);
  puts("sync concorrente: publicacao segue a ordem de inicio");
}

static void regressaoFalhaNaoRepublicaListaVelha(void) {
  pthread_t editor, sync;
  respPerfis = PERFIS_JSON;
  respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  avatarApagadosN = 0;
  corridaAtiva = 1;
  corridaTravado = corridaLiberar = 0;
  corridaNovoLocks = 0;
  corridaResultado = -1;
  atomic_store(&corridaNovoResultado, -1);
  assert(pthread_create(&editor, NULL, fioReleituraEditor, NULL) == 0);
  corridaEsperarTravado();

  assert(pthread_create(&sync, NULL, fioSyncFalha, NULL) == 0);
  for (int i = 0; i < 2000; i++) {
    pthread_mutex_lock(&corridaTrava);
    int pronto = corridaNovoLocks;
    pthread_mutex_unlock(&corridaTrava);
    if (pronto) break;
    usleep(1000);
    assert(i + 1 < 2000);
  }
  // O sync sem lista válida já terminou a rede, mas continua atrás da
  // releitura do editor. Liberada primeiro, a releitura publica os 4 perfis.
  usleep(20000);
  assert(atomic_load(&corridaNovoResultado) == -1);
  assert(perfis_n() == 3);

  pthread_mutex_lock(&corridaTrava);
  corridaLiberar = 1;
  pthread_cond_broadcast(&corridaSinal);
  pthread_mutex_unlock(&corridaTrava);
  assert(pthread_join(editor, NULL) == 0);
  assert(pthread_join(sync, NULL) == 0);
  corridaAtiva = 0;

  assert(atomic_load(&corridaNovoResultado) == 4);
  assert(corridaResultado == 4);
  assert(perfis_n() == 4);
  char *cache = dados_ler("perfis.txt");
  assert(cache && strstr(cache, "Novo"));
  free(cache);
  for (int i = 0; i < avatarApagadosN; i++) assert(avatarApagados[i] != 4);
  puts("sync com falha apos edicao: lista anterior nao republicada");
}

// -----------------------------------------------------------------------------
static void etapaUm(void) {
  const ContaPerfil *p;

  // A) Nada puxado ainda: sem snapshot dos PINs, nem um perfil vazio e confiavel.
  assert(perfis_n() == 0);
  assert(perfis_sem_escolha() == 0);
  assert(perfis_precisa_escolher() == 1);
  assert(perfis_pode_dispensar() == 0);
  assert(perfis_acao(0) == PERFIL_ACAO_NADA);
  assert(!perfis_entrada_autorizada(0, 0));

  // Uma resposta vazia confirmada e diferente de nenhum sync ainda.
  respPerfis = "[]"; respLocks = "[]";
  assert(perfis_puxar() == 0);
  assert(perfis_sem_escolha() == 1);
  assert(perfis_precisa_escolher() == 0);

  // B) Um perfil so, destravado e confirmado: continua sem pergunta. Uma tela com uma
  //    resposta possivel e um clique cobrado a toa a cada abertura.
  respPerfis = UM_PERFIL_JSON; respLocks = UM_LOCK_LIVRE;
  assert(perfis_puxar() == 1);
  assert(perfis_sem_escolha() == 1);
  assert(perfis_precisa_escolher() == 0);
  assert(perfis_acao(0) == PERFIL_ACAO_ENTRAR);
  assert(perfis_entrada_autorizada(0, 0));

  // A releitura de uma edição autorizada não é uma nova entrada. Um PIN
  // efetivamente descoberto, porém, tem prioridade sobre o editor.
  {
    PerfisPush p;
    atomic_uint edicao = 1;
    pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
    for (int proteger = 0; proteger < 2; proteger++) {
      assert(perfis_push_atuais(&p,1) == 1);
      snprintf(p.nome,sizeof p.nome,"Ana");
      snprintf(p.corHex,sizeof p.corHex,"#26A69A");
      respPerfis = "[{\"profile_index\":1,\"name\":\"Ana\",\"avatar_color_hex\":\"#26A69A\"}]";
      respLocks = proteger ? UM_LOCK_TRAVADO : UM_LOCK_LIVRE;
      relendoEdicao = 1;
      assert(perfis_editar_sessao(perfis_identidade_geracao(),sessao_usuario(),"test-token",
                                  &p,1,0,&edicao,1,&trava) == 1);
      assert(!relendoEdicao && perfis_precisa_escolher() == proteger);
      assert(!strcmp(perfis_item(0)->nome,"Ana") && !strcmp(perfis_item(0)->corHex,"#26A69A"));
    }
    pthread_mutex_destroy(&trava);
    respPerfis = UM_PERFIL_JSON; respLocks = UM_LOCK_LIVRE;
    assert(perfis_puxar() == 1 && !perfis_precisa_escolher());
  }

  // Uma falha ou resposta incompleta no endpoint de PIN não transforma ausência
  // de confirmação em perfil livre.
  respLocks = NULL;
  assert(perfis_puxar() == 1);
  assert(perfis_acao(0) == PERFIL_ACAO_BLOQUEADA);
  assert(!perfis_sem_escolha() && perfis_precisa_escolher());
  assert(!perfis_pode_dispensar() && !perfis_entrada_autorizada(0, 0));
  assert(perfis_entrada_autorizada(0, 1));
  respLocks = "[]";
  assert(perfis_puxar() == 1);
  assert(perfis_acao(0) == PERFIL_ACAO_BLOQUEADA);
  respLocks = "[{\"profile_index\":1,\"pin_enabled\":false},"
              "{\"profile_index\":1,\"pin_enabled\":true}]";
  assert(perfis_puxar() == 1);
  assert(perfis_acao(0) != PERFIL_ACAO_ENTRAR);
  assert(!perfis_entrada_autorizada(0, 0));
  respLocks = UM_LOCK_LIVRE;
  assert(perfis_puxar() == 1);
  assert(perfis_acao(0) == PERFIL_ACAO_ENTRAR);

  // C) O MESMO perfil, agora com PIN: a pergunta volta. Pular aqui seria o
  //    mesmo que desligar a trava.
  respLocks = UM_LOCK_TRAVADO;
  assert(perfis_puxar() == 1);
  assert(perfis_item(0)->temPin == 1);
  assert(perfis_sem_escolha() == 0);
  assert(perfis_precisa_escolher() == 1);
  assert(perfis_acao(0) == PERFIL_ACAO_PIN);
  assert(!perfis_entrada_autorizada(0, 0));
  assert(perfis_entrada_autorizada(0, 1));
  // E o Voltar nao pode servir de chave: sem escolha gravada, nao dispensa.
  assert(perfis_pode_dispensar() == 0);

  // D) A conta de verdade: tres perfis, o terceiro travado.
  respPerfis = PERFIS_JSON; respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  p = perfis_item(0);
  assert(!strcmp(p->nome, "Henrique") && !strcmp(p->corHex, "#1E88E5"));
  assert(p->primario == 1 && p->temPin == 0);
  // profile_background_url e o campo novo: e dele que sai a arte por tras da
  // tela. Sem esta linha o campo pode parar de ser lido sem ninguem notar.
  assert(!strcmp(p->fundoUrl, "https://exemplo.invalido/fundo1.jpg"));
  p = perfis_item(1);
  assert(!strcmp(p->nome, "Álvaro"));
  assert(!strcmp(p->avatarUrl, "https://exemplo.invalido/av2.png"));
  assert(p->fundoUrl[0] == 0 && p->usaAddonsDoPrimario == 1);
  p = perfis_item(2);
  assert(!strcmp(p->nome, "Infantil") && p->temPin == 1);

  assert(perfis_sem_escolha() == 0);
  assert(perfis_precisa_escolher() == 1);
  assert(perfis_acao(0) == PERFIL_ACAO_ENTRAR);
  assert(perfis_acao(2) == PERFIL_ACAO_PIN);
  assert(perfis_acao(3) == PERFIL_ACAO_NADA);
  assert(!perfis_entrada_autorizada(2, 0));
  assert(perfis_entrada_autorizada(2, 1));

  // E) Sem nada gravado, o cursor nasce no primeiro.
  assert(perfis_ativo() == 1 && perfis_indice_sugerido() == 0);

  // F) PIN ERRADO NAO ENTRA. Nem muda o perfil ativo: e a diferenca entre uma
  //    trava e um aviso.
  assert(perfis_verificar_pin(3, "0000") == 0);
  assert(perfis_ativo() == 1);
  assert(perfis_verificar_pin(3, pinBom) == 1);
  assert(pinsPedidos == 2);

  //    E O DEFEITO QUE ISTO GUARDA: sem rede, o resultado tem de ser -1 e NAO
  //    0. Com os dois juntos, a TV desconectada dizia "PIN incorreto" a quem
  //    digitou o PIN certo — a tela ate tinha o aviso "Sem conexao", so que
  //    nenhum caminho chegava nele.
  redeCaida = 1;
  assert(perfis_verificar_pin(3, pinBom) == -1);
  assert(pinsPedidos == 3);
  redeCaida = 0;
  assert(perfis_verificar_pin(3, pinBom) == 1);
  // O PIN so vale depois que a tela grava o perfil — e isso e explicito.
  assert(perfis_ativo() == 1);

  // G) Escolher encerra a pergunta DESTA sessao, e so dela.
  perfis_ao_abrir_sessao(encerrarSessao);
  // Troca de perfil: o Desfazer pendente sai da interface antes da identidade
  // nova. So estado — a operacao que originou o aviso nao entra neste teste.
  postarAcaoComDesfazer();
  assert(ilhaacao_tem_desfazer());
  perfis_definir_ativo(2);
  assert(!ilhaacao_tem_desfazer());
  assert(perfis_ativo() == 2);
  assert(perfis_precisa_escolher() == 0);
  assert(perfis_sem_escolha() == 0);      // a lista nao mudou
  assert(perfis_pode_dispensar() == 1);
  assert(perfis_indice_sugerido() == 1);
  // Reopening the same profile intentionally starts a fresh session, including
  // player teardown and personal-server reload; old publications are rejected.
  { uint64_t anterior = perfis_sessao_geracao();
    int encerradas = sessoesEncerradas, trocas = servidoresTrocas;
    perfis_definir_ativo(2);
    assert(perfis_ativo() == 2 && !perfis_sessao_atual(anterior));
    assert(!perfis_sessao_travar(anterior));
    assert(sessoesEncerradas == encerradas + 1 && servidoresTrocas == trocas + 1); }

  // G2) ADDONS DO PRINCIPAL. O perfil 2 tem a marca da conta: le os do 1 com o
  //     ajuste local ligado ou desligado. O perfil 3 NAO tem a marca: so o
  //     ajuste local (padrao ligado) o manda para o 1; desligado, e o dele.
  addonsDoPrincipal = 0;
  assert(perfis_ativo_addons() == 1);
  perfis_definir_ativo(3);
  assert(perfis_ativo_addons() == 3);
  addonsDoPrincipal = 1;
  assert(perfis_ativo_addons() == 1);
  perfis_definir_ativo(1);
  assert(perfis_ativo_addons() == 1);
  perfis_definir_ativo(2);

  // H) O cache nao pode guardar segredo. Ele existe para desenhar a tela, e o
  //    PIN nunca chega a este modulo em texto — muito menos ao disco.
  { char *c = dados_ler("perfis.txt");
    assert(c && strstr(c, "Henrique") && strstr(c, "Infantil"));
    assert(!strstr(c, pinBom));
    free(c); }

  puts("etapa 1 (a conta chega pela rede): OK");
}

static void etapaDois(void) {
  const ContaPerfil *p;
  perfis_ao_abrir_sessao(encerrarSessao);

  // Processo NOVO: nada em memoria, servidor mudo (avioes no ar, TV religada).
  respPerfis = NULL; respLocks = NULL;
  assert(perfis_n() == 0);

  perfis_carregar_ativo();

  // 1. A LISTA VEIO DO DISCO. E isto que deixa a tela abrir no primeiro quadro
  //    em vez de aparecer por cima de uma home ja montada.
  assert(perfis_n() == 3);
  p = perfis_item(0);
  assert(!strcmp(p->nome, "Henrique"));
  assert(!strcmp(p->corHex, "#1E88E5"));
  assert(!strcmp(p->fundoUrl, "https://exemplo.invalido/fundo1.jpg"));
  assert(!strcmp(perfis_item(1)->nome, "Álvaro"));
  assert(perfis_item(1)->usaAddonsDoPrimario == 1);
  // A TRAVA sobrevive ao cache. Se ela nao sobrevivesse, o perfil travado
  // abriria sem PIN sempre que o app arrancasse sem rede — que e justamente
  // quando ninguem consegue verificar nada.
  assert(perfis_item(2)->temPin == 1);
  assert(perfis_acao(0) == PERFIL_ACAO_BLOQUEADA);
  assert(perfis_acao(2) == PERFIL_ACAO_PIN);

  // Lista vazia não apaga o cache, mas também não pode descartar a confirmação
  // válida dos PINs dessa cópia: o perfil livre continua acessível.
  respPerfis = "[]";
  respLocks = "[{\"profile_id\":1,\"pin_enabled\":false},"
              "{\"profile_id\":2,\"pin_enabled\":true},"
              "{\"profile_id\":3,\"pin_enabled\":true}]";
  assert(perfis_puxar() == 3);
  assert(perfis_acao(0) == PERFIL_ACAO_ENTRAR);
  respPerfis = NULL;
  respLocks = NULL;

  // 2. A PERGUNTA VOLTA. Este e o defeito consertado: antes, perfil.txt ligava
  //    a bandeira de "ja escolheu" e a tela nunca mais aparecia.
  assert(perfis_ativo() == 2);
  assert(perfis_precisa_escolher() == 1);

  // Remember last profile is opt-in; it never confirms a PIN or an absent
  // profile, and it does not change the explicit chooser's list policy.
  perfis_lembrar_ultimo_configurar(1);
  assert(perfis_precisa_escolher() == 1 && perfis_ativo() == 2);
  assert(!perfis_arranque_automatico_pronto()); // O cache do PIN não prova nada.
  assert(perfis_sem_escolha() == 0); // Switch profile still stays open.
  perfis_lembrar_ultimo_configurar(0);
  assert(perfis_precisa_escolher() == 1);
  perfis_lembrar_ultimo_configurar(1);
  respPerfis = PERFIS_JSON;
  respLocks = "[{\"profile_id\":1,\"pin_enabled\":false},"
              "{\"profile_id\":2,\"pin_enabled\":true},"
              "{\"profile_id\":3,\"pin_enabled\":true}]";
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 1 && !perfis_pode_dispensar());
  assert(!perfis_arranque_automatico_pronto()); // Perfil gravado com PIN não abre sozinho.
  respPerfis = UM_PERFIL_JSON; respLocks = UM_LOCK_LIVRE;
  assert(perfis_puxar() == 1);
  assert(perfis_ativo() == 2 && perfis_item_ativo() == NULL);
  assert(perfis_precisa_escolher() == 1 && !perfis_sem_escolha());
  assert(!perfis_arranque_automatico_pronto()); // Perfil gravado removido não abre sozinho.
  respPerfis = PERFIS_JSON; respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 0 && perfis_ativo() == 2);
  assert(perfis_arranque_automatico_pronto() && !perfis_sem_escolha());

  // A dispensa automática atravessa só a janela sem snapshot confirmado. Quando
  // a lista completa volta com PIN no perfil lembrado, a pergunta reaparece; e
  // o estado não fica preso depois dessa invalidação.
  perfis_arranque_automatico_manter();
  perfis_carregar_ativo();
  assert(!perfis_pin_snapshot_confirmado());
  assert(perfis_precisa_escolher() == 0);
  respLocks = "[{\"profile_id\":1,\"pin_enabled\":false},"
              "{\"profile_id\":2,\"pin_enabled\":true},"
              "{\"profile_id\":3,\"pin_enabled\":true}]";
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 1);
  perfis_carregar_ativo();
  assert(perfis_precisa_escolher() == 1);

  // O mesmo vale para remoção: a janela de revalidação não transforma o perfil
  // lembrado em escolha explícita nem mantém um ID que a conta confirmou fora.
  respPerfis = PERFIS_JSON; respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  assert(perfis_arranque_automatico_pronto());
  perfis_arranque_automatico_manter();
  perfis_carregar_ativo();
  assert(perfis_precisa_escolher() == 0);
  respPerfis = UM_PERFIL_JSON; respLocks = UM_LOCK_LIVRE;
  assert(perfis_puxar() == 1);
  assert(perfis_precisa_escolher() == 1);
  perfis_carregar_ativo();
  assert(perfis_precisa_escolher() == 1);

  respPerfis = PERFIS_JSON; respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 0 && perfis_ativo() == 2);
  assert(perfis_arranque_automatico_pronto());

  // Desligar "lembrar" depois da dispensa automática não interrompe a sessão
  // em curso: a próxima revalidação confirma o perfil e promove a dispensa a
  // escolha desta sessão. A preferência volta a valer no próximo arranque.
  perfis_arranque_automatico_manter();
  perfis_lembrar_ultimo_configurar(0);
  assert(perfis_precisa_escolher() == 0);
  perfis_carregar_ativo();
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 0);

  // A escolha automática confirmada não é uma escolha manual. Se o titular
  // cria um PIN local para esse mesmo perfil durante a sessão, o Voltar não
  // pode virar a chave da fechadura: a pergunta volta e a dispensa é recusada.
  assert(admin_perfil_pin_definir(2, "1234"));
  assert(perfis_precisa_escolher() == 1);
  assert(!perfis_pode_dispensar());
  admin_perfil_pin_remover(2);
  assert(perfis_precisa_escolher() == 0);
  perfis_lembrar_ultimo_configurar(1);

  // A promoção não transforma a dispensa em escolha manual: se uma lista
  // completa posterior confirma que o perfil lembrado saiu da conta, o sync
  // volta a parar na escolha em vez de continuar usando o ID excluído.
  avatarApagadosN = 0;
  vagasEncerradas = permissoesEncerradas = 0;
  respPerfis = SEM_ALVARO_JSON; respLocks = SEM_ALVARO_LOCKS;
  assert(perfis_puxar() == 2);
  assert(perfis_ativo() == 2 && perfis_item_ativo() == NULL);
  assert(perfis_precisa_escolher() == 1);
  assert(avatarApagadosN == 1 && avatarApagados[0] == 2);
  assert(vagasEncerradas == (1u << 1) && permissoesEncerradas == vagasEncerradas);

  // A mesma revalidação não depende da preferência continuar ligada: mesmo
  // quando resta apenas um perfil livre, um ID salvo que a conta confirmou
  // fora não pode seguir sendo usado como se fosse o sobrevivente.
  perfis_lembrar_ultimo_configurar(0);
  respPerfis = UM_PERFIL_JSON; respLocks = UM_LOCK_LIVRE;
  assert(perfis_puxar() == 1);
  assert(perfis_ativo() == 2 && perfis_item_ativo() == NULL);
  assert(perfis_precisa_escolher() == 1);
  assert(!perfis_sem_escolha());
  perfis_lembrar_ultimo_configurar(1);
  respPerfis = PERFIS_JSON; respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 0);

  regressaoSyncAtrasadoNaoApagaAvatar();
  regressaoPublicacaoSegueOrdem();
  regressaoFalhaNaoRepublicaListaVelha();
  respPerfis = PERFIS_JSON; respLocks = LOCKS_JSON;
  assert(perfis_puxar() == 3);

  // 3. E ela abre com o cursor em quem estava, nao no primeiro da fila.
  assert(perfis_indice_sugerido() == 1);

  // 4. O Voltar dispensa: ha resposta de ontem e ela nao esta atras de um PIN.
  assert(perfis_pode_dispensar() == 1);
  perfis_manter_ativo();
  assert(perfis_precisa_escolher() == 0);
  perfis_invalidar_sessao();              // janela real: novo sync zera o snapshot de PIN
  assert(perfis_precisa_escolher() == 0); // a escolha manual confirmada não reabre a pergunta
  assert(perfis_ativo() == 2);            // manter nao troca ninguem

  // 5. Sair da conta leva a lista embora. Deixar o cache no aparelho faria a
  //    proxima conta abrir mostrando os nomes da familia anterior.
  perfis_esquecer();
  assert(perfis_n() == 0 && perfis_ativo() == 1);
  assert(dados_ler("perfis.txt") == NULL);
  assert(dados_ler("perfil.txt") == NULL);

  perfis_lembrar_ultimo_configurar(1);
  assert(perfis_puxar() == 3);
  assert(perfis_precisa_escolher() == 1); // No saved choice after logout.

  // Mudanca de conta: a acao de interface da conta anterior morre antes da
  // identidade nova. So estado — este teste nao executa a fila nem o desfazer.
  postarAcaoComDesfazer();
  assert(ilhaacao_tem_desfazer());
  { int encerradas = sessoesEncerradas;
    perfis_esquecer();
    assert(sessoesEncerradas == encerradas + 1); }
  assert(!ilhaacao_tem_desfazer());
  ilhaacao_botao(1);
  assert(desfazerChamadas == 0);

  puts("etapa 2 (o segundo arranque, sem rede): OK");
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "dois")) { etapaDois(); return 0; }
  etapaUm();
  return 0;
}
