// 2.1 — CRIAR, EDITAR E REMOVER PERFIS DA CONTA, sem SDL e sem rede.
//
// O contrato e o do app oficial (ProfileRepository.kt, lido no app mobile, que
// e quem ja cria e edita perfis):
//
//   criar/editar: RPC sync_push_profiles, corpo
//     { "p_client_max_profiles": <teto do cliente>,
//       "p_profiles": [ { "profile_index", "name", "avatar_color_hex",
//                         "uses_primary_addons", "uses_primary_plugins",
//                         "avatar_id", "avatar_url" } ] }
//     — a lista e INTEIRA: os que ja existem viajam junto com o novo.
//   remover: RPC sync_delete_profile_data, corpo { "p_profile_id": N }.
//
// O que este teste prova:
//   1. perfis_indice_livre: o menor buraco 1..8 e preenchido antes de crescer
//      (a mesma conta do app oficial); lista cheia devolve 0.
//   2. perfis_push_corpo: o corpo sai como o servidor espera — p_client_max_
//      profiles, a lista inteira, avatar_id null e a URL ja resolvida.
//   3. perfis_push_lista / perfis_remover: 1 quando o servidor aceita, -1 sem
//      rede (e o aviso da tela, nao um crash).
//
//   bash tests/perfis21.sh
#define AJUSTES_TESTE 1
#include "perfis.h"
#include "../src/perfisedit.c"
#include "perfilregras.h"
#include <sched.h>
#include <time.h>
#include <unistd.h>

int ajustes_animacoes_reduzidas(void) { return 1; }
int teclado_aberto(void) { return 0; }
int teclado_foco_campo(void) { return 0; }
int teclado_fluxo00_ativo(void) { return 0; }
void teclado_fechar_imediato(void) {}
void teclado_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
int teclado_resultado(void) { return 0; }
const char *teclado_texto(void) { return ""; }
void teclado_perfis_abrir(const char *nome, int max, int criando) { (void)nome; (void)max; (void)criando; }
void teclado_evento(const SDL_Event *e) { (void)e; }
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nvtmp.h"
void servidores_perfil_trocou(void) {}
void plugins_perfil_mudou(void) {}
void trava_invalidar_autorizacoes(void) {}
void audiomem_definir_perfil(int p) { (void)p; }
void senseregras_apagar_perfil(int p) { (void)p; }
static int permissoes[CONTA_PERFIL_MAX + 1];
void farolconsent_esquecer_perfil(int p) {
  assert(p > 0 && p <= CONTA_PERFIL_MAX);
  permissoes[p] = 0;
}
void sensesofa_reavaliar(void) {}

// --- pasta de dados de mentira (o mesmo molde do tests/perfilsel.c) ----------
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
static int falharGravacaoInfantil, falharGravacaoRegras;
int dados_gravar(const char *nome, const char *conteudo) {
  char c[512]; FILE *f;
  if (falharGravacaoRegras && !strcmp(nome, "parental-rules.txt")) {
    falharGravacaoRegras = 0;
    return 0;
  }
  if (falharGravacaoInfantil && !strcmp(nome, "perfil-infantil.txt")) {
    falharGravacaoInfantil = 0;
    return 0;
  }
  caminho(c, sizeof c, nome);
  f = fopen(c, "wb");
  if (!f) return 0;
  fputs(conteudo, f); fclose(f); return 1;
}
int dados_apagar(const char *nome) {
  char c[512]; caminho(c, sizeof c, nome); return remove(c) == 0;
}
const char *dados_dir(void) { return pasta(); }
// A limpeza por perfil filtra so a vaga (-pN-) no nome do arquivo de serie.
static unsigned long long contaAtiva = 0xabc;
unsigned long long farolconsent_identidade(int *viaTrakt, unsigned long long *geracao) {
  (void)viaTrakt; (void)geracao;
  return contaAtiva;
}
void fil_definir_perfil(int p) { (void)p; }
void cf_definir_perfil(int p) { (void)p; }
void ov_definir_perfil(int p) { (void)p; }
void fontepref_definir_perfil(int p) { (void)p; }
void legmem_definir_perfil(int p) { (void)p; }
void arteesc_definir_perfil(int p) { (void)p; }
static int addonsDoPrincipal = 1;
int ajustes_addons_do_principal(void) { return addonsDoPrincipal; }

static pthread_mutex_t stubTrava = PTHREAD_MUTEX_INITIALIZER;
static const char * _Atomic usuarioPtr;
static char tokenAtual[128] = "test-token";
static char ultimoPushToken[128];
static char pushAtualizado[2048];
static int recusarModo = -1; // -1 proibido, 0 renova mesma conta, 1 troca conta, 2 falha renovacao
static int forcar401Primeiro, pushTentativas, recusas;

const char *sessao_usuario(void) {
  const char *u = atomic_load(&usuarioPtr);
  return u ? u : "usuario-de-teste";
}
int sessao_identidade_local_copiar(char *usuario, size_t nUsuario, char *jwt, size_t nJwt) {
  pthread_mutex_lock(&stubTrava);
  snprintf(usuario, nUsuario, "%s", sessao_usuario());
  snprintf(jwt, nJwt, "%s", tokenAtual);
  pthread_mutex_unlock(&stubTrava);
  return 1;
}
void sessao_token_recusado(const char *tok) {
  (void)tok;
  pthread_mutex_lock(&stubTrava);
  recusas++;
  if (recusarModo == 0) {
    perfis_invalidar_token();
    snprintf(tokenAtual, sizeof tokenAtual, "test-token-2");
  } else if (recusarModo == 1) {
    perfis_invalidar_sessao();
    atomic_store(&usuarioPtr, "outra-conta");
    snprintf(tokenAtual, sizeof tokenAtual, "other-token");
  } else if (recusarModo == 2) {
    perfis_invalidar_token();
  } else {
    pthread_mutex_unlock(&stubTrava);
    assert(0);
    return;
  }
  pthread_mutex_unlock(&stubTrava);
}
char *sessao_rpc(const char *funcao, const char *corpoJson, int *status);
const char *nuvem_url(void) { return "https://exemplo.invalido"; }
char *nuvem_rpc_com(const char *f, const char *c, const char *b, int *s) {
  if (!b) { if (s) *s = 0; return NULL; }
  pthread_mutex_lock(&stubTrava);
  int push = !strcmp(f, "sync_push_profiles");
  if (push) {
    pushTentativas++;
    snprintf(ultimoPushToken, sizeof ultimoPushToken, "%s", b);
    if (forcar401Primeiro) {
      forcar401Primeiro = 0;
      pthread_mutex_unlock(&stubTrava);
      if (s) *s = 401;
      return strdup("{\"message\":\"JWT expired\"}");
    }
  }
  assert(!strcmp(b, tokenAtual));
  pthread_mutex_unlock(&stubTrava);
  return sessao_rpc(f, c, s);
}

// O "servidor" da vez. pushCorpo guarda o corpo de sync_push_profiles e
// removerCorpo o de sync_delete_profile_data, para o teste ler o que o app
// escreveu — corpo malformado (aspa sem escape, campo faltando) falha aqui.
static char pushCorpo[8192];
static char removerCorpo[256];
// A lista que o "servidor" tem AGORA: o push anterior valeu.
static char pushResposta[2048];
static char locksResposta[2048];
static int redeCaida, perderRespostaPush;
static int pullTentativas, falharProximoPull, reterProximoPull, pullRetido;
static pthread_cond_t sinalPull = PTHREAD_COND_INITIALIZER;

static void montarLocksResposta(void) {
  const char *p = pushResposta;
  size_t usados = 1;
  int primeiro = 1;
  locksResposta[0] = '[';
  while ((p = strstr(p, "\"profile_index\":")) != NULL) {
    int indice = atoi(p + 16);
    int n = snprintf(locksResposta + usados, sizeof locksResposta - usados,
                     "%s{\"profile_index\":%d,\"pin_enabled\":%s}",
                     primeiro ? "" : ",", indice, indice == 1 ? "true" : "false");
    if (n < 0 || (size_t)n >= sizeof locksResposta - usados) {
      locksResposta[0] = 0;
      return;
    }
    usados += (size_t)n;
    primeiro = 0;
    p += 16;
  }
  if (usados + 1 >= sizeof locksResposta) { locksResposta[0] = 0; return; }
  locksResposta[usados++] = ']';
  locksResposta[usados] = 0;
}

char *sessao_rpc(const char *funcao, const char *corpoJson, int *status) {
  const char *r = NULL;
  if (status) *status = 200;
  if (redeCaida) { if (status) *status = 0; return NULL; }
  if (!strcmp(funcao, "get_sync_owner"))
    r = "\"441bf572-0000-4000-8000-000000000000\"";
  else if (!strcmp(funcao, "sync_pull_profiles")) {
    pthread_mutex_lock(&stubTrava);
    pullTentativas++;
    if (falharProximoPull) {
      falharProximoPull = 0;
      pthread_mutex_unlock(&stubTrava);
      if (status) *status = 503;
      return strdup("{\"message\":\"indisponivel\"}");
    }
    // Capture a resposta antes de liberar o servidor para a leitura de controle.
    char *resposta = strdup(pushResposta);
    if (reterProximoPull) {
      reterProximoPull = 0;
      pullRetido = 1;
      pthread_cond_signal(&sinalPull);
      while (pullRetido) pthread_cond_wait(&sinalPull, &stubTrava);
    }
    pthread_mutex_unlock(&stubTrava);
    return resposta;
  } else if (!strcmp(funcao, "sync_push_profiles")) {
    snprintf(pushCorpo, sizeof pushCorpo, "%s", corpoJson ? corpoJson : "");
    pthread_mutex_lock(&stubTrava);
    if (pushAtualizado[0]) {
      snprintf(pushResposta, sizeof pushResposta, "%s", pushAtualizado);
      pushAtualizado[0] = 0;
    }
    pthread_mutex_unlock(&stubTrava);
    if (perderRespostaPush) {
      perderRespostaPush = 0;
      if (status) *status = 0;
      return NULL;
    }
    r = "[]";
  } else if (!strcmp(funcao, "sync_delete_profile_data")) {
    snprintf(removerCorpo, sizeof removerCorpo, "%s", corpoJson ? corpoJson : "");
    r = "[]";
  } else if (!strcmp(funcao, "sync_pull_profile_locks")) {
    montarLocksResposta();
    r = locksResposta;
  }
  return r ? strdup(r) : NULL;
}

static void aguardarEditor(void) {
  struct timespec inicio, agora;
  clock_gettime(CLOCK_MONOTONIC, &inicio);
  while (atomic_load(&pexFiosEmVoo)) {
    clock_gettime(CLOCK_MONOTONIC, &agora);
    assert(agora.tv_sec - inicio.tv_sec < 5);
    sched_yield();
  }
  perfisedit_atualizar(0.016f, 0);
}

static void prepararCriacaoInfantil(void) {
  assert(perfil_infantil_definir(2, 0));
  snprintf(pushResposta, sizeof pushResposta, "[{\"profile_index\":1,\"name\":\"Casa\"}]");
  assert(perfis_puxar() == 1 && perfis_indice_livre() == 2);
  perfisedit_abrir(1);
  assert(aberto && est == PEX_NOVO);
  aplicarNome(TECLADO_PRONTO, "Lia");
  ativarNovo(PEX_NV_KIDS, 0);
  assert(novoInfantil && !perfil_infantil(2));
  pushTentativas = pullTentativas = 0;
  pushCorpo[0] = 0;
  snprintf(pushAtualizado, sizeof pushAtualizado,
    "[{\"profile_index\":1,\"name\":\"Casa\"},"
    "{\"profile_index\":2,\"name\":\"Lia\",\"avatar_color_hex\":\"#%06X\"}]", CORES[corNova] >> 8);
}

static void criarComFalhaDeLeitura(void) {
  prepararCriacaoInfantil();
  falharProximoPull = 1;
  ativarNovo(PEX_NV_ADD, 0);
  assert(est == PEX_SALVANDO);
  aguardarEditor();
  assert(aberto && est == PEX_ERRO);
  assert(pushTentativas == 1 && pullTentativas == 1 && !pushAtualizado[0]);
  assert(strstr(pushCorpo, "\"profile_index\":2") && strstr(pushCorpo, "\"name\":\"Lia\""));
  assert(perfis_n() == 1 && perfil_infantil(2));
}

static void conferirCriacaoInfantil(void) {
  assert(!aberto && pushTentativas == 1 && pullTentativas == 2);
  assert(perfis_n() == 2 && perfis_item(1)->indice == 2);
  assert(!strcmp(perfis_item(1)->nome, "Lia") && perfil_infantil(2));
  char *marca = dados_ler("perfil-infantil.txt");
  assert(marca && !strcmp(marca, "2\n"));
  free(marca);
}

static void conferirControle(void) {
  assert(perfis_n() == 1 && perfis_item(0)->indice == 1);
  assert(!strcmp(perfis_item(0)->nome, "Controle"));
  assert(perfis_pin_snapshot_confirmado() && perfis_trava_confirmada(1));
  assert(perfis_item(0)->temPin && perfis_acao(0) == PERFIL_ACAO_PIN);
}

static void testarCriacaoInfantil(void) {
  SDL_Event ok = { .type = SDL_KEYDOWN };
  SDL_Event back = { .type = SDL_KEYDOWN };
  ok.key.keysym.sym = SDLK_RETURN;
  back.key.keysym.sym = SDLK_ESCAPE;

  // Uma falha local precisa interromper a criação antes de enviar a lista.
  prepararCriacaoInfantil();
  falharGravacaoInfantil = 1;
  ativarNovo(PEX_NV_ADD, 0);
  aguardarEditor();
  assert(aberto && est == PEX_ERRO && !falharGravacaoInfantil);
  assert(!perfil_infantil(2) && !pushTentativas && !pullTentativas && !pushCorpo[0]);
  perfisedit_fechar();

  // O servidor aplicou o push, mas a resposta se perdeu. OK só reconcilia.
  prepararCriacaoInfantil();
  perderRespostaPush = 1;
  ativarNovo(PEX_NV_ADD, 0);
  aguardarEditor();
  assert(aberto && est == PEX_ERRO && !perderRespostaPush && !pushAtualizado[0]);
  assert(pushTentativas == 1 && !pullTentativas && perfis_n() == 1 && perfil_infantil(2));
  perfisedit_evento(&ok);
  aguardarEditor();
  assert(!aberto && pushTentativas == 1 && pullTentativas == 1);
  assert(perfis_n() == 2 && !strcmp(perfis_item(1)->nome, "Lia") && perfil_infantil(2));

  // Push aceito, pull 503. OK repete só o pull e conclui a criação direta.
  criarComFalhaDeLeitura();
  perfisedit_evento(&ok);
  assert(est == PEX_SALVANDO);
  aguardarEditor();
  conferirCriacaoInfantil();

  // O editor fecha com a releitura em voo. Uma publicação na mesma sessão vence.
  criarComFalhaDeLeitura();
  uint64_t sessao = perfis_sessao_geracao();
  reterProximoPull = 1;
  perfisedit_evento(&ok);
  assert(est == PEX_SALVANDO);
  struct timespec limite;
  clock_gettime(CLOCK_REALTIME, &limite);
  limite.tv_sec += 5;
  pthread_mutex_lock(&stubTrava);
  while (!pullRetido) {
    int erro = pthread_cond_timedwait(&sinalPull, &stubTrava, &limite);
    assert(erro == 0);
  }
  assert(pullTentativas == 2 && pushTentativas == 1);
  pthread_mutex_unlock(&stubTrava);
  perfisedit_fechar();
  assert(!aberto);
  snprintf(pushResposta, sizeof pushResposta, "[{\"profile_index\":1,\"name\":\"Controle\"}]");
  pthread_mutex_lock(&stubTrava);
  pullRetido = 0;
  pthread_cond_signal(&sinalPull);
  pthread_mutex_unlock(&stubTrava);
  assert(perfis_puxar() == 1);
  conferirControle();
  char *cache = dados_ler("perfis.txt");
  assert(cache && strstr(cache, "Controle"));
  aguardarEditor();
  assert(perfis_sessao_atual(sessao) && !aberto);
  assert(pushTentativas == 1 && pullTentativas == 3);
  conferirControle();
  char *depois = dados_ler("perfis.txt");
  assert(depois && !strcmp(cache, depois));
  free(depois);
  free(cache);

  // Voltar dispensa o erro. O próximo sync encontra o perfil já protegido.
  criarComFalhaDeLeitura();
  perfisedit_evento(&back);
  assert(!aberto && perfil_infantil(2) && pullTentativas == 1);
  assert(perfis_puxar() == 2);
  conferirCriacaoInfantil();
}

static void prepararVagaDeCrianca(void) {
  snprintf(pushResposta, sizeof pushResposta,
    "[{\"profile_index\":1,\"name\":\"Casa\"},{\"profile_index\":2,\"name\":\"Lia\"}]");
  assert(perfis_puxar() == 2);
  assert(perfil_infantil_definir(2, 1));
  assert(perfil_regra_definir(1, PR_TEMPO, 90) && perfil_regra_definir(1, PR_IDADE, 16));
  assert(perfil_regra_definir(2, PR_TEMPO, 30) && perfil_regra_definir(2, PR_IDADE, 6));
  assert(perfil_regra_definir(2, PR_BUSCA_LIVRE, 1) && perfil_regra_definir(2, PR_COMPRAS, 0));
  assert(perfil_regra_definir(2, PR_FILMES, 7));
  perfis_definir_ativo(2);
  int limite = 0;
  for (int i = 0; i < 400 && !limite; i++) limite = perfil_regra_tempo(9.0f);
  assert(limite);
  permissoes[1] = permissoes[2] = 1;
  // A criança é removida no servidor e a vaga 2 volta a ser a menor livre.
  snprintf(pushResposta, sizeof pushResposta, "[{\"profile_index\":1,\"name\":\"Casa\"}]");
  assert(perfis_puxar() == 1);
  assert(permissoes[1] == 1 && permissoes[2] == 0);
  perfis_definir_ativo(1);
  assert(perfis_indice_livre() == 2);
}

static void abrirCriancaNaVaga(const char *nome) {
  perfisedit_abrir(1);
  assert(aberto && est == PEX_NOVO);
  aplicarNome(TECLADO_PRONTO, nome);
  ativarNovo(PEX_NV_KIDS, 0);
  assert(novoInfantil);
  pushTentativas = pullTentativas = 0;
  snprintf(pushAtualizado, sizeof pushAtualizado,
    "[{\"profile_index\":1,\"name\":\"Casa\"},"
    "{\"profile_index\":2,\"name\":\"%s\",\"avatar_color_hex\":\"#%06X\"}]", nome, CORES[corNova] >> 8);
}

static void conferirRegrasDeFabrica(int profile) {
  assert(perfil_regra(profile, PR_TEMPO) == 0 && perfil_regra(profile, PR_IDADE) == 10);
  assert(perfil_regra(profile, PR_BUSCA_LIVRE) == 0 && perfil_regra(profile, PR_COMPRAS) == 1);
  assert(perfil_regra(profile, PR_FILMES) == 18);
}

static int vagaRemovida, vagaOcupada;
void perfil_vaga_removida(int indice) { vagaRemovida = indice; }
void perfil_vaga_ocupada(int indice) { vagaOcupada = indice; }

static void testarVagaReutilizada(void) {
  SDL_Event ok = { .type = SDL_KEYDOWN };
  ok.key.keysym.sym = SDLK_RETURN;

  // Criança que gastou 30/30 min sai; a nova criança na mesma vaga começa limpa.
  prepararVagaDeCrianca();
  vagaOcupada = 0;
  abrirCriancaNaVaga("Teo");
  ativarNovo(PEX_NV_ADD, 0);
  aguardarEditor();
  assert(!aberto && pushTentativas == 1 && perfis_n() == 2 && perfis_item(1)->indice == 2);
  assert(!strcmp(perfis_item(1)->nome, "Teo") && perfil_infantil(2));
  assert(vagaOcupada == 2);   // Diario e demais arquivos da pessoa anterior saem
  conferirRegrasDeFabrica(2);
  assert(perfil_regra(1, PR_TEMPO) == 90 && perfil_regra(1, PR_IDADE) == 16);
  char *arquivo = dados_ler("parental-rules.txt");
  assert(arquivo && strstr(arquivo, "\n2 0 10 0 1 0 0 18\n") && strstr(arquivo, "1 90 16 "));
  free(arquivo);
  perfis_definir_ativo(2);
  assert(perfil_regra_definir(2, PR_TEMPO, 30));
  assert(!perfil_regra_tempo(0.0f));
  perfis_definir_ativo(1);

  // Falha ao gravar as regras: a criação não é enviada e as regras antigas ficam.
  prepararVagaDeCrianca();
  abrirCriancaNaVaga("Teo");
  falharGravacaoRegras = 1;
  ativarNovo(PEX_NV_ADD, 0);
  aguardarEditor();
  assert(aberto && est == PEX_ERRO && !falharGravacaoRegras && !pushTentativas && !pullTentativas);
  assert(perfil_regra(2, PR_TEMPO) == 30 && perfil_regra(2, PR_IDADE) == 6);
  perfisedit_fechar();

  // A resposta do push se perdeu: OK só reconcilia e nunca zera regras já existentes.
  prepararVagaDeCrianca();
  abrirCriancaNaVaga("Teo");
  perderRespostaPush = 1;
  vagaOcupada = 0;
  ativarNovo(PEX_NV_ADD, 0);
  aguardarEditor();
  assert(aberto && est == PEX_ERRO && pexCriacaoPendente && pushTentativas == 1 && !pullTentativas);
  assert(!vagaOcupada);       // sem confirmacao da conta nada e apagado
  conferirRegrasDeFabrica(2);
  assert(perfil_regra_definir(2, PR_TEMPO, 45) && perfil_regra_definir(1, PR_TEMPO, 91));
  perfisedit_evento(&ok);
  aguardarEditor();
  assert(!aberto && pushTentativas == 1 && pullTentativas == 1 && perfis_n() == 2);
  assert(perfil_regra(2, PR_TEMPO) == 45 && perfil_regra(1, PR_TEMPO) == 91 && perfil_regra(1, PR_IDADE) == 16);

  // Falha de leitura seguida de OK: mesma regra, a releitura não reinicia nada.
  perfil_regra_definir(1, PR_TEMPO, 90);
  prepararVagaDeCrianca();
  abrirCriancaNaVaga("Teo");
  falharProximoPull = 1;
  ativarNovo(PEX_NV_ADD, 0);
  aguardarEditor();
  assert(aberto && est == PEX_ERRO && pexCriacaoPendente);
  conferirRegrasDeFabrica(2);
  assert(perfil_regra_definir(2, PR_TEMPO, 50));
  perfisedit_evento(&ok);
  aguardarEditor();
  assert(!aberto && perfis_n() == 2 && perfil_regra(2, PR_TEMPO) == 50 && perfil_regra(1, PR_TEMPO) == 90);

  // Remover: a vaga so e limpa quando a conta aceitou.
  perfisedit_abrir(0);
  alvo = 2; est = PEX_CONFIRMA; vagaRemovida = 0;
  salvar(NULL, NULL, 1);
  aguardarEditor();
  assert(est == PEX_LISTA && vagaRemovida == 2);
  perfisedit_fechar();
}

int main(int argc, char **argv) {
  int pinOnly = argc > 1 && !strcmp(argv[1], "pin");
  PerfisPush l[CONTA_PERFIL_MAX];
  int n, i;

  // 1) O MENOR BURACO, nao o proximo numero. Conta com 1, 2 e 4 ganha o 3 —
  //    a mesma conta do app oficial, e o que impede uma conta de chegar no
  //    teto com buracos no meio.
  snprintf(pushResposta, sizeof pushResposta,
    "[{\"profile_index\":1,\"name\":\"Henrique\",\"avatar_color_hex\":\"#1E88E5\","
    "\"avatar_url\":\"https://exemplo.invalido/av1.png\",\"uses_primary_addons\":true,\"uses_primary_plugins\":false},"
    "{\"profile_index\":2,\"name\":\"Álvaro\",\"avatar_color_hex\":\"#E53935\","
    "\"uses_primary_addons\":false,\"uses_primary_plugins\":true},"
    "{\"profile_index\":4,\"name\":\"Infantil\",\"avatar_color_hex\":\"#43A047\","
    "\"uses_primary_addons\":false}]");
  assert(perfis_puxar() == 3);
  assert(perfis_indice_livre() == 3);

  // 3) O CORPO DO PUSH: p_client_max_profiles, a lista inteira, avatar_id
  //    null (a TV so conhece a URL ja resolvida) e os campos com o nome do
  //    servidor.
  n = perfis_push_atuais(l, CONTA_PERFIL_MAX);
  assert(n == 3);
  assert(!strcmp(l[0].nome, "Henrique") && l[0].usaAddons == 1);
  assert(!strcmp(l[0].avatarUrl, "https://exemplo.invalido/av1.png"));
  // Renomear o 4 e o resultado tem de sair no corpo.
  snprintf(l[2].nome, sizeof l[2].nome, "%s", "Kids");
  assert(perfis_push_lista(l, n) == 1);
  assert(strstr(pushCorpo, "\"p_client_max_profiles\":8"));
  assert(strstr(pushCorpo, "\"profile_index\":4"));
  assert(strstr(pushCorpo, "\"name\":\"Kids\""));
  assert(strstr(pushCorpo, "\"avatar_color_hex\":\"#1E88E5\""));
  assert(strstr(pushCorpo, "\"avatar_id\":null"));
  assert(strstr(pushCorpo, "\"avatar_url\":\"https://exemplo.invalido/av1.png\""));
  assert(strstr(pushCorpo, "\"uses_primary_addons\":true"));
  if (!pinOnly) {
    assert(strstr(pushCorpo, "\"uses_primary_addons\":true,\"uses_primary_plugins\":false"));
    assert(strstr(pushCorpo, "\"uses_primary_addons\":false,\"uses_primary_plugins\":true"));
  }
  // Disk cache must retain the independent values too.
  perfis_carregar_ativo();
  assert(!perfis_pin_snapshot_confirmado());
  assert(perfis_push_atuais(l, CONTA_PERFIL_MAX) == 3);
  assert(l[0].usaAddons == 1 && l[0].usaPlugins == 0);
  assert(l[1].usaAddons == 0 && l[1].usaPlugins == 1);
  assert(perfis_acao(1) == PERFIL_ACAO_BLOQUEADA);
  assert(perfis_acesso_protegido(perfis_item(1)));

  // A lista inteira viaja: 1, 2 e 4.
  { int ha[9] = {0}; const char *p = pushCorpo;
    while ((p = strstr(p, "\"profile_index\":")) != NULL) {
      ha[atoi(p + 16)] = 1; p++;
    }
    assert(ha[1] && ha[2] && ha[4] && !ha[3]); }

  // 2) A LISTA CHEIA nao tem buraco: 0, e a tela nao oferece mais o +.
  { const char *oito[8] = { "1", "2", "3", "4", "5", "6", "7", "8" };
    char cheia[2048] = "[";
    for (i = 0; i < 8; i++) {
      char linha[160];
      snprintf(linha, sizeof linha,
               "{\"profile_index\":%s,\"name\":\"P%s\",\"avatar_color_hex\":\"#1E88E5\"}%s",
               oito[i], oito[i], i < 7 ? "," : "]");
      strcat(cheia, linha);
    }
    snprintf(pushResposta, sizeof pushResposta, "%s", cheia);
    assert(perfis_puxar() == 8);
    assert(perfis_indice_livre() == 0);
    // E o push dos 8 leva os 8 — nenhum fica de fora.
    n = perfis_push_atuais(l, CONTA_PERFIL_MAX);
    assert(n == 8);
    assert(perfis_push_lista(l, n) == 1);
    { int ha[9] = {0}; const char *p = pushCorpo;
      while ((p = strstr(p, "\"profile_index\":")) != NULL) {
        ha[atoi(p + 16)] = 1; p++;
      }
      for (i = 1; i <= 8; i++) assert(ha[i]); } }

  // 4) O AVATAR VAZIO vira null, nao a string "" — o servidor espera null.
  { PerfisPush um[1];
    memset(um, 0, sizeof um);
    um[0].indice = 5; snprintf(um[0].nome, sizeof um[0].nome, "Novo");
    snprintf(um[0].corHex, sizeof um[0].corHex, "#FB8C00");
    assert(perfis_push_lista(um, 1) == 1);
    assert(strstr(pushCorpo, "\"avatar_url\":null")); }

  // 5) REMOVER: o corpo leva p_profile_id com o INDICE do perfil.
  char slot[32];
  for (int i = 0; i < 12; i++) {
    snprintf(slot, sizeof slot, "ialeg-%02d.bin", i);
    assert(dados_gravar(slot, "fala"));
  }
  permissoes[4] = 1;
  // Escolhas de traducao por serie: as do perfil 4 saem com ele; as dos
  // outros perfis e de outra conta ficam.
  assert(dados_gravar("ialeg-serie-0000000000000abc-p4-0000000000000001.txt", "1"));
  assert(dados_gravar("ialeg-serie-0000000000000abc-p2-0000000000000001.txt", "1"));
  assert(dados_gravar("ialeg-serie-0000000000000def-p4-0000000000000001.txt", "1"));
  assert(dados_gravar("ialeg-serie-0000000000000abc-p4-0000000000000002.txt.tmp", "1"));
  // O perfil 4 ja teve outra conta Trakt ligada (0xdef) e a remocao acontece
  // com uma terceira identidade ativa: a vaga e do aparelho, nao da conta.
  contaAtiva = 0x999;
  assert(perfis_remover(4) == 1);
  contaAtiva = 0xabc;
  for (int i = 0; i < 12; i++) {
    snprintf(slot, sizeof slot, "ialeg-%02d.bin", i);
    assert(!dados_ler(slot));
  }
  assert(!dados_ler("ialeg-serie-0000000000000abc-p4-0000000000000001.txt"));
  assert(!dados_ler("ialeg-serie-0000000000000abc-p4-0000000000000002.txt.tmp"));
  assert(dados_ler("ialeg-serie-0000000000000abc-p2-0000000000000001.txt"));
  assert(!dados_ler("ialeg-serie-0000000000000def-p4-0000000000000001.txt"));
  assert(permissoes[4] == 0);
  assert(strstr(removerCorpo, "\"p_profile_id\":4"));
  assert(!strstr(removerCorpo, "p_profiles"));

  // Async editor completion must invalidate the deleted profile's admission.
  perfis_definir_ativo(2);
  snprintf(pushResposta, sizeof pushResposta,
    "[{\"profile_index\":1,\"name\":\"Locked\"}]");
  assert(perfis_puxar() == 1);
  assert(perfis_item(0)->temPin);
  aberto = 1;
  est = PEX_SALVANDO;
  atomic_store(&pexResultado, 1);
  perfisedit_atualizar(0.016f, 0);
  assert(!perfis_pode_dispensar());
  assert(perfis_precisa_escolher());
  assert(perfis_acao(0) == PERFIL_ACAO_PIN);
  assert(perfis_ativo() == 2);
  assert(dados_ler("perfil.txt") == NULL);

  // An unlocked replacement retains the existing automatic selection.
  snprintf(pushResposta, sizeof pushResposta,
    "[{\"profile_index\":3,\"name\":\"Open\"}]");
  assert(perfis_puxar() == 1);
  est = PEX_SALVANDO;
  atomic_store(&pexResultado, 1);
  perfisedit_atualizar(0.016f, 0);
  assert(perfis_ativo() == 3 && perfis_pode_dispensar());

  // 6) SEM REDE: -1, nao crash, nao 0. A tela mostra "Sem conexão".
  redeCaida = 1;
  assert(perfis_push_lista(l, n) == -1);
  permissoes[2] = 1;
  assert(perfis_remover(2) == -1);
  assert(permissoes[2] == 1);

  // 7) BUG_0001: 401 token renewal keeps edit alive and exits PEX_SALVANDO;
  //    identity switch or renewal failure also never leaves the modal stuck.
  redeCaida = 0;
  {
    SDL_Event back = { .type = SDL_KEYDOWN };
    back.key.keysym.sym = SDLK_ESCAPE;

    // A) 401 -> same-account token refresh retries and returns to list.
    pthread_mutex_lock(&stubTrava);
    atomic_store(&usuarioPtr, "usuario-de-teste");
    snprintf(tokenAtual, sizeof tokenAtual, "test-token");
    ultimoPushToken[0] = 0;
    recusarModo = 0;
    forcar401Primeiro = 1;
    pushTentativas = recusas = 0;
    snprintf(pushResposta, sizeof pushResposta,
      "[{\"profile_index\":1,\"name\":\"Henrique\",\"avatar_color_hex\":\"#1E88E5\"}]");
    snprintf(pushAtualizado, sizeof pushAtualizado,
      "[{\"profile_index\":1,\"name\":\"Ana Maria\",\"avatar_color_hex\":\"#1E88E5\"}]");
    pthread_mutex_unlock(&stubTrava);
    assert(perfis_puxar() == 1);
    uint64_t sessAntes = perfis_sessao_geracao();
    uint64_t idAntes = perfis_identidade_geracao();
    aberto = 1; est = PEX_ACAO; alvo = 1; focoLista = 0;
    salvar("Ana Maria", NULL, 0);
    assert(est == PEX_SALVANDO);
    perfisedit_evento(&back);
    assert(aberto && est == PEX_SALVANDO);
    for (int k = 0; k < 2000 && (est == PEX_SALVANDO || atomic_load(&pexFiosEmVoo)); k++) {
      perfisedit_atualizar(0.016f, 0);
      usleep(1000);
    }
    perfisedit_atualizar(0.016f, 0);
    assert(atomic_load(&pexFiosEmVoo) == 0);
    assert(perfis_sessao_geracao() > sessAntes && perfis_identidade_atual(idAntes));
    // As fontes pedidas antes da renovacao continuam do mesmo dono.
    uint64_t baseAntes = perfis_fonte_base();
    assert(!perfis_sessao_atual(sessAntes) && perfis_fonte_atual(sessAntes));
    assert(perfis_fonte_atual(perfis_sessao_geracao()) && baseAntes <= sessAntes);
    assert(!perfis_fonte_atual(baseAntes - 1) && !perfis_fonte_atual(perfis_sessao_geracao() + 1));
    assert(perfis_fonte_travar(sessAntes)); perfis_sessao_destravar();
    assert(recusas == 1 && pushTentativas == 2 && !strcmp(ultimoPushToken, "test-token-2"));
    assert(aberto && est == PEX_LISTA && !strcmp(perfis_item(0)->nome, "Ana Maria"));
    perfisedit_evento(&back);
    assert(!aberto);

    // B) 401 -> account identity change closes modal without retrying as new account.
    pthread_mutex_lock(&stubTrava);
    snprintf(tokenAtual, sizeof tokenAtual, "test-token");
    ultimoPushToken[0] = 0;
    pushAtualizado[0] = 0;
    recusarModo = 1;
    forcar401Primeiro = 1;
    pushTentativas = recusas = 0;
    pthread_mutex_unlock(&stubTrava);
    idAntes = perfis_identidade_geracao();
    aberto = 1; est = PEX_ACAO; alvo = 1; focoLista = 0;
    salvar("Vazado", NULL, 0);
    for (int k = 0; k < 2000 && (aberto || atomic_load(&pexFiosEmVoo)); k++) {
      perfisedit_atualizar(0.016f, 0);
      usleep(1000);
    }
    perfisedit_atualizar(0.016f, 0);
    assert(atomic_load(&pexFiosEmVoo) == 0);
    assert(recusas == 1 && pushTentativas == 1 && strcmp(ultimoPushToken, "other-token") != 0);
    assert(!perfis_identidade_atual(idAntes) && !aberto);
    // Outro dono: nenhuma sessao anterior serve, nem a ja renovada.
    assert(perfis_fonte_base() > baseAntes && !perfis_fonte_atual(sessAntes));
    assert(!perfis_fonte_atual(perfis_fonte_base() - 1) && !perfis_fonte_travar(sessAntes));
    assert(perfis_fonte_atual(perfis_sessao_geracao()));

    // C) 401 -> failed renewal (token unchanged) moves modal to PEX_ERRO, Back recovers.
    pthread_mutex_lock(&stubTrava);
    atomic_store(&usuarioPtr, "usuario-de-teste");
    snprintf(tokenAtual, sizeof tokenAtual, "test-token");
    ultimoPushToken[0] = 0;
    recusarModo = 2;
    forcar401Primeiro = 1;
    pushTentativas = recusas = 0;
    pthread_mutex_unlock(&stubTrava);
    assert(perfis_puxar() == 1);
    aberto = 1; est = PEX_ACAO; alvo = 1; focoLista = 0;
    salvar("Sem Rede", NULL, 0);
    for (int k = 0; k < 2000 && (est == PEX_SALVANDO || atomic_load(&pexFiosEmVoo)); k++) {
      perfisedit_atualizar(0.016f, 0);
      usleep(1000);
    }
    perfisedit_atualizar(0.016f, 0);
    assert(atomic_load(&pexFiosEmVoo) == 0);
    assert(recusas == 1 && pushTentativas == 1 && aberto && est == PEX_ERRO);
    perfisedit_evento(&back);
    assert(aberto && est == PEX_LISTA);
    perfisedit_evento(&back);
    assert(!aberto);

    // D) Deferred UI-thread session invalidation leaves PEX_SALVANDO promptly.
    pexAdiarTeste = 1;
    aberto = 1; est = PEX_ACAO; alvo = 1; focoLista = 0;
    salvar("Adiado", NULL, 0);
    assert(aberto && est == PEX_SALVANDO && pexIdentidade != 0);
    perfis_invalidar_sessao();
    perfisedit_atualizar(0.016f, 0);
    assert(!aberto);
    pexAdiarTeste = 0;
  }

  testarCriacaoInfantil();
  testarVagaReutilizada();
  printf("perfis21: tudo ok\n");
  return 0;
}

// Escala da tela (gfx.c): neste teste a interface fica em 100%.
float gfx_escala(void) { return 1.0f; }
void gfx_escala_sair(float anterior) { (void)anterior; }
