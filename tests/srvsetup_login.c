// O passo de login do assistente de servidores na folha da TV, sem janela e sem
// rede: o que uma senha digitada deixa para o proximo login.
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

int main(void) {
  srvTeste = 1;
  senhaNaoPassaDeUmLogin();
  puts("srvsetup_login: PASS");
  return 0;
}
