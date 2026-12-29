// O passo de login do assistente de servidores na folha da TV, sem janela e sem
// rede: o que uma senha digitada deixa para o proximo login, e a saida de quem
// usa um servidor que nao lista usuarios.
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int desligado(void) { return 0; }
static int naTv(void) { return 1; }
#define plex_conectado desligado
#define jellyfin_conectado desligado
#define emby_conectado desligado
#define ajustes_tv naTv
#define AJUSTES_TESTE
#include "../src/srvsetup.c"

static void digitar(int passo) {
  change(passo);
  strcpy(username, "ana"); memset(password, 'x', 6);
  selected = SF_MOSTRAR; activate();
  assert(sfMostra && password[0]);
}
static void acionar(int id) { selected = id; activate(); }

static void senhaNaoPassaDeUmLogin(void) {
  // Fechar e abrir de novo.
  srvsetup_abrir(1); digitar(PASSWORD);
  srvsetup_fechar(); srvsetup_abrir(2); change(PASSWORD);
  assert(!sfMostra && !password[0]);
  // Trocar de servidor pelo campo "Servidor".
  digitar(PASSWORD); acionar(SF_SERVIDOR);
  assert(screen == ADDRESS && !sfMostra && !password[0]);
  // Do Emby Connect para o endereco do servidor.
  digitar(CONNECT_PASSWORD); acionar(SF_ENDERECO);
  assert(screen == ADDRESS && !sfMostra && !password[0]);
  // Voltar.
  digitar(PASSWORD); back(); change(PASSWORD);
  assert(!sfMostra && !password[0]);
  // No mesmo passo a escolha vale, e o segundo OK oculta.
  digitar(PASSWORD); srvsetup_atualizar(1000);
  assert(screen == PASSWORD && sfMostra && strlen(password) == 6);
  acionar(SF_MOSTRAR); assert(!sfMostra && password[0]);
  srvsetup_fechar();
}

// A resposta da lista de usuarios, como srvsetup_atualizar a deixa.
static void usuarios(int n) { worker.kind = JOB_USERS; worker.alive = 0; worker.n = nUsers = n; srvsetup_atualizar(1000); }
static void semListaAbreOFormulario(void) {
  srvsetup_abrir(1); change(CODE); acionar(2);   // "Usar usuário e senha" do Quick Connect
  assert(screen == USERS);
  usuarios(2); assert(screen == USERS);
  usuarios(0); assert(screen == PASSWORD && !username[0] && selected == 0);
  back(); assert(screen == CODE);                // Voltar sai do login, sem ricochete
  usuarios(0); assert(screen == CODE);
  // Conexao que nao aceita mais o login: "Usuário e senha".
  change(ERROR_SCREEN); recoveryAuth = 1; acionar(1);
  assert(screen == USERS);
  usuarios(0); assert(screen == PASSWORD);
  // O caminho que ja existia: conectar pelo endereco.
  change(LOGIN); usuarios(0); assert(screen == PASSWORD);
  srvsetup_fechar();
}

static void retomadaPlex(void) {
  opened = 1; provider = 0; change(CODE); code[0] = 0; selected = 1;
  assert(!plexRetomar(100, PX_ERR_REDE, 1, 1));
  assert(!plexRetomar(500, PX_ERR_REDE, 1, 1));
  assert(plexRetomar(501, PX_ERR_REDE, 2, 0));
  assert(!plexRetomar(502, PX_ERR_REDE, 2, 0));
  assert(!plexRetomar(15501, PX_ERR_REDE, 2, 0));
  assert(plexRetomar(15502, PX_ERR_REDE, 2, 0));
  assert(!plexRetomar(15503, PX_ERR_AUTH, 2, 0));
  assert(!plexRetomar(16000, PX_ERR_REDE, 2, 0));
  selected = 2;
  assert(!plexRetomar(22000, PX_ERR_REDE, 4, 0));
  selected = 1; strcpy(code, "TEST");
  assert(!plexRetomar(24000, PX_ERR_REDE, 4, 0));
  code[0] = 0;
  assert(!plexRetomar(25000, PX_ERR_EXPIRADO, 4, 0));
  assert(!plexRetomar(26000, PX_ERR_REDE, 4, 0));
  change(ADDRESS);
  assert(!plexRetry.espera && !plexRetomar(33000, PX_ERR_REDE, 6, 0));
  opened = 0;
}

int main(void) {
  srvTeste = 1;
  senhaNaoPassaDeUmLogin();
  semListaAbreOFormulario();
  retomadaPlex();
  puts("srvsetup_login: PASS");
  return 0;
}
