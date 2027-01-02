// ?profile=N no deep link (#1659), com o app.c, o seletor de perfil e as regras
// de perfil de verdade. So a conta e de mentira (deeplink_perfil_conta.c).
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include "dados.h"
#include <assert.h>

void teste_conta(int confirmada, int atual);

#define BUSCA(n) "nuvio-legacy://search?q=x&profile=" n

// App ja aberto no perfil `atual`, na Home.
static void aberto(int atual) {
  DeepLink d;
  while (deeplink_pegar(&d)) {}
  teste_conta(1, atual);
  perfilsel_iniciar();
  perfilsel_continuar_ativo();
  tela = TELA_HOME;
}
// Partida a frio: o seletor na tela, travas ainda por confirmar.
static void aFrio(int salvo) {
  DeepLink d;
  while (deeplink_pegar(&d)) {}
  teste_conta(0, salvo);
  perfilsel_iniciar_arranque();
  tela = TELA_ESCOLHA_PERFIL;
}
// O que o despacho do app_atualizar faz quando a Home volta.
static int despachar(void) {
  DeepLink d;
  tela = TELA_HOME;
  if (perfilDoLinkPasso() || !deeplink_pegar(&d)) return 0;
  deeplinkAbrir(&d);
  return 1;
}

int main(void) {
  dados_iniciar("deploy/app/art");
  ajustes_dir(dados_dir());
  sessao_iniciar();
  assert(sessao_logada());

  // Partida a frio: espera as travas, depois entra no perfil pedido sem escolha.
  aFrio(1);
  deeplink_postar(BUSCA("2"));
  assert(perfilDoLinkPasso() == 1);
  assert(perfis_ativo() == 1 && !perfilsel_concluido());
  teste_conta(1, 1);
  assert(perfilDoLinkPasso() == 1);
  assert(perfis_ativo() == 2 && perfilsel_concluido());
  assert(despachar() && tela == TELA_BUSCA);
  puts("ok: a frio, perfil pedido e depois o link");

  // A frio, o perfil pedido ja e o salvo: tambem nao para na escolha.
  aFrio(2);
  deeplink_postar(BUSCA("2"));
  teste_conta(1, 2);
  perfilDoLinkPasso();
  assert(perfilsel_concluido() && perfis_ativo() == 2);
  puts("ok: a frio no perfil salvo");

  // App aberto em outro perfil: troca e abre.
  aberto(1);
  deeplink_postar(BUSCA("2"));
  assert(perfilDoLinkPasso() == 1);
  assert(tela == TELA_ESCOLHA_PERFIL && perfis_ativo() == 2 && perfilsel_concluido());
  assert(perfilDoLinkPasso() == 1);            // Home do perfil novo se montando
  assert(despachar() && tela == TELA_BUSCA);
  puts("ok: app aberto, troca e abre");

  // Ja no perfil pedido: abre direto, sem passar pelo seletor.
  aberto(2);
  deeplink_postar(BUSCA("2"));
  assert(perfilDoLinkPasso() == 0 && tela == TELA_HOME);
  assert(despachar() && tela == TELA_BUSCA);
  puts("ok: ja no perfil");

  // PIN: o seletor pede, o perfil ativo nao muda.
  aberto(1);
  deeplink_postar(BUSCA("3"));
  assert(perfilDoLinkPasso() == 1);
  assert(tela == TELA_ESCOLHA_PERFIL && perfis_ativo() == 1 && !perfilsel_concluido());
  assert(perfilDoLinkPasso() == 1 && !perfilsel_concluido());
  // A pessoa desiste do PIN e volta ao perfil de antes: o link nao abre nele.
  esmaecer_entrada_acao();
  perfilsel_continuar_ativo();
  despachar();
  assert(tela == TELA_HOME && perfis_ativo() == 1);
  { DeepLink d; assert(!deeplink_pegar(&d)); }
  puts("ok: PIN nunca contornado");

  // Numero que nao existe: como antes.
  aberto(1);
  deeplink_postar(BUSCA("7"));
  assert(perfilDoLinkPasso() == 0 && tela == TELA_HOME && perfis_ativo() == 1);
  assert(despachar() && tela == TELA_BUSCA);
  aFrio(1);
  teste_conta(1, 1);
  deeplink_postar(BUSCA("7"));
  assert(perfilDoLinkPasso() == 0 && !perfilsel_concluido() && perfis_ativo() == 1);
  puts("ok: perfil inexistente ignorado");

  // Extra "profile" num lancamento sem link.
  aberto(1);
  deeplink_postar_perfil(NULL, 2);
  assert(perfilDoLinkPasso() == 1 && perfis_ativo() == 2);
  assert(despachar() && tela == TELA_HOME);   // so pedia o perfil
  puts("ok: extra sem link");

  // Quem aperta uma tecla antes da troca manda: nada de trocar depois.
  aFrio(1);
  deeplink_postar(BUSCA("2"));
  assert(perfilDoLinkPasso() == 1);
  esmaecer_entrada_acao();
  teste_conta(1, 1);
  perfilDoLinkPasso();
  assert(perfis_ativo() == 1 && !perfilsel_concluido());
  puts("ok: a pessoa tem a vez");
  return 0;
}
