// #371 (atualizado Perfil 2.1): na borda esquerda da pagina (aba Visao geral,
// Ritmo do mes, Parceiros/Horarios em Sobre voce ou estado vazio), Esquerda
// pede a barra SEM fechar `aberto`; Voltar fecha.
#include "../src/perfil.c"
#include "dados.h"
#include "socialvis.h"
#include <assert.h>

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  perfil_evento(&e);
}

static void abrir_com_dados(int nDias, int nDestaques) {
  PerfilDados d;
  memset(&d, 0, sizeof d);
  snprintf(d.nome, sizeof d.nome, "Test");
  d.plays = 5; d.nDias = nDias; d.nDestaques = nDestaques;
  for (int i = 0; i < nDestaques; i++) snprintf(d.destaques[i].titulo, sizeof d.destaques[i].titulo, "T%d", i);
  perfil_abrir();                         // opens first, as the router does; data arrives after
  perfil_definir_dados(&d);
}

static void com_amigos(int n) {
  SvEvento v[3];
  memset(v, 0, sizeof v);
  for (int i = 0; i < n; i++) {
    snprintf(v[i].pessoaId, sizeof v[i].pessoaId, "nuvio:a%d", i);
    snprintf(v[i].pessoaNome, sizeof v[i].pessoaNome, "Amigo%d", i);
    v[i].acao = SV_FIM; v[i].reacao = SV_REAC_NADA; v[i].pct = -1; v[i].restanteMin = -1;
    snprintf(v[i].imdb, sizeof v[i].imdb, "tt%d", i);
    snprintf(v[i].titulo, sizeof v[i].titulo, "Titulo%d", i);
    v[i].quando = (long long)time(NULL) - 3600;
  }
  socialvis_definir_feed(v, n);
}

int main(void) {
  dados_iniciar("deploy/app/art");
  ajustes_dir(dados_dir());

  // 1. Abertura cai no seletor de mes (Z1_MES); Down cai no Ritmo do mes (parada unica)
  //    e Left pede a barra mantendo `perfil_aberto()`.
  abrir_com_dados(30, 3);
  assert(focoZ1 == Z1_MES);
  tecla(SDLK_DOWN);
  assert(focoZ1 == Z1_RITMO);
  tecla(SDLK_LEFT);
  assert(perfil_quer_sair());
  assert(perfil_aberto());

  // 2. Direita no Ritmo do mes pula direto para Destaques (nao prende em 31 celulas);
  //    Esquerda volta ao Ritmo do mes e de novo pede a barra.
  abrir_com_dados(30, 3);
  tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT);
  assert(focoZ1 == Z1_DEST);
  tecla(SDLK_LEFT);
  assert(focoZ1 == Z1_RITMO && !perfil_quer_sair());
  tecla(SDLK_LEFT);
  assert(perfil_quer_sair() && perfil_aberto());

  // 3. Sem destaques, Direita no Ritmo vai para Amigos; Esquerda volta e pede a barra.
  com_amigos(2);
  abrir_com_dados(30, 0);
  assert(rostosCabem() == 2);
  tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT);
  assert(focoZ1 == Z1_AMIGO);
  tecla(SDLK_DOWN);                       // segundo amigo
  tecla(SDLK_UP);                         // volta ao primeiro amigo: continua na tela
  assert(!perfil_quer_sair() && amigo == 0);
  tecla(SDLK_LEFT);                       // volta para Ritmo do mes
  assert(focoZ1 == Z1_RITMO && !perfil_quer_sair());
  tecla(SDLK_LEFT);
  assert(perfil_quer_sair() && perfil_aberto());

  // 4. Borda esquerda na aba Visao geral do switch tambem pede a barra.
  com_amigos(0);
  abrir_com_dados(0, 0);
  tecla(SDLK_UP);                         // Z1_SEG ("Visao geral")
  assert(focoZ1 == Z1_SEG && segIdx == 0);
  tecla(SDLK_LEFT);
  assert(perfil_quer_sair() && perfil_aberto());

  // 5. Back fecha de verdade.
  abrir_com_dados(30, 3);
  tecla(SDLK_AC_BACK);
  assert(perfil_quer_sair());
  assert(!perfil_aberto());

  puts("PASS: perfil_esquerda_barra");
  return 0;
}
