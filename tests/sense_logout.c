#include "dados.h"
#include "farolgosto.h"
#include "nuvem.h"
#include "perfis.h"
#include "sensesofa.h"
#include "sessao.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const char *i18n(const char *s) { return s; }
int nuvem_pronta(void) { return 1; }
const char *nuvem_url(void) { return "https://offline.invalid"; }
const char *nuvem_base_login(void) { return ""; }
const char *nuvem_ultimo_erro(void) { return ""; }
int nuvem_erro_ausente(const char *s) { (void)s; return 0; }
void nuvem_falhou(void) {}
void nuvem_ok(void) {}
char *nuvem_post(const char *path, const char *body, const char *tok, int *st) {
  (void)path; (void)body; (void)tok; (void)st;
  assert(!"transporte inesperado");
  return NULL;
}
char *nuvem_tabela(const char *a, const char *b, const char *tok, int *st) {
  return nuvem_post(a, b, tok, st);
}
char *nuvem_rpc_com(const char *op, const char *body, const char *tok, int *st) {
  (void)body;
  assert(tok && *tok);
  if (st) *st = 200;
  if (!strcmp(op, "get_sync_owner"))
    return strdup("\"00000000-0000-4000-8000-000000000001\"");
  if (!strcmp(op, "sync_pull_profiles"))
    return strdup("[{\"profile_index\":1,\"name\":\"Um\"},{\"profile_index\":2,\"name\":\"Dois\"}]");
  assert(!strcmp(op, "sync_pull_profile_locks"));
  return strdup("[{\"profile_index\":1,\"pin_enabled\":false},{\"profile_index\":2,\"pin_enabled\":false}]");
}

void servidores_perfil_trocou(void) {}
int rede_deve_parar(void) { return 0; }
void trava_invalidar_autorizacoes(void) {}
int perfil_regra_tempo(float seconds) { (void)seconds; return 0; }
void perfil_regras_esquecer(void) {}
void plugins_perfil_mudou(void) {}
void fil_definir_perfil(int p) { (void)p; }
void cf_definir_perfil(int p) { (void)p; }
void ov_definir_perfil(int p) { (void)p; }
void fontepref_definir_perfil(int p) { (void)p; }
void legmem_definir_perfil(int p) { (void)p; }
void audiomem_definir_perfil(int p) { (void)p; }
void arteesc_definir_perfil(int p) { (void)p; }
int ajustes_addons_do_principal(void) { return 1; }
int farolconsent_estado_perfil(int p) { (void)p; return 1; }
void sensebyok_esquecer_tudo(void) {}
void senseregras_apagar_perfil(int p) { (void)p; }
void senseregras_esquecer(void) {}
uint16_t farolsinal_dia_atual(void) { return 0; }

static int fileirasEsquecidas;
void farol_fileiras_usuario_esquecer(void) { fileirasEsquecidas++; }
void farol_gosto_atualizado_fundo(void) {}
void farol_gosto_atualizado(void) {}

int farolsinal_modelo(FarolGosto *g) {
  farolgosto_iniciar(g, 1);
  g->titulos = 1;
  return 1;
}

int main(int argc, char **argv) {
  char usuario[80], token[3000];
  uint64_t sessao;
  SenseSofa sofa;
  SensePoliticaSnap snap;
  assert(argc == 3);
  dados_iniciar(argv[1]);
  assert(!strcmp(dados_dir(), argv[1]));
  assert(dados_gravar("sessao.txt", "fake.eyJzdWIiOiJ1MSIsImV4cCI6NDEwMjQ0NDgwMH0.sig\nrefresh-fake\n0\n"));
  sessao_iniciar();
  assert(sessao_logada() && !strcmp(sessao_usuario(), "u1"));
  fileirasEsquecidas = 0;
  sessao = perfis_sessao_geracao();

  if (!strcmp(argv[2], "sofa-ativo")) {
    char nome[64], conteudo[2048];
    FarolGosto g;
    assert(perfis_puxar() == 2);
    farolgosto_iniciar(&g, 2);
    g.titulos = 1;
    assert(farolgosto_nome(2, nome, sizeof nome) == 0);
    assert(farolgosto_escrever(&g, conteudo, sizeof conteudo) > 0);
    assert(dados_gravar(nome, conteudo));
    assert(sensesofa_definir(sessao, 3, 0));
    for (int i = 0; i < 500 && sensesofa_carregando(); i++)
      nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
    assert(sensesofa_obter(&sofa) && !sensesofa_carregando());
    sensesofa_politica_copiar(&snap);
    assert(snap.pol.nPerfis == 2);
  } else {
    assert(!strcmp(argv[2], "sem-sofa"));
  }
  sessao_sair();

  assert(sessao_estado() == SES_DESLOGADO && !sessao_logada());
  assert(!sessao_usuario()[0] && !perfis_sessao_atual(sessao));
  assert(!sessao_identidade_local_copiar(usuario, sizeof usuario, token, sizeof token));
  assert(!usuario[0] && !token[0] && !dados_ler("sessao.txt"));
  assert(!sessao_token_copiar(token, sizeof token) && !token[0]);
  assert(fileirasEsquecidas == 1);
  assert(!sensesofa_obter(&sofa) && !sensesofa_carregando());
  sensesofa_politica_copiar(&snap);
  assert(!snap.pol.nPerfis && !snap.pol.familia);
  sensesofa_encerrar();
  sessao_iniciar();
  assert(sessao_estado() == SES_DESLOGADO && !sessao_logada());
  printf("sense_logout: %s ok\n", argv[2]);
  return 0;
}
