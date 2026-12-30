// As teclas das listas do Cinema B (src/cinemablista.inc), pelo detail_evento de
// verdade e sem desenhar nada.
#define extras_n_relacionados relQuantos
#define extras_relacionado_imdb relId
#define equipe_n eqN
#include "ilhaacao.h"
#include "../src/detail.c"
#undef extras_n_relacionados
#undef extras_relacionado_imdb
#undef equipe_n
#include <assert.h>
#include "localizarfala.h"
#include "dados.h"
static int relTotal = 20;
int relQuantos(void) { return relTotal; }
int eqN(int g) { return g == 1 ? 8 : 0; }
const char *relId(int i) { (void)i; return "fixture-rel"; }

static void tecla(Uint32 tipo, SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = tipo; e.key.keysym.sym = k;
  detail_evento(&e);
}
static void toque(SDL_Keycode k) { tecla(SDL_KEYDOWN, k); tecla(SDL_KEYUP, k); }
static void na(int sec) {   // a pagina ja dentro da secao, com a lista aberta
  aberto = 1; saindo = 0; carro = 0; nivel = 1;
  cbConferirTitulo(); cbMontar();
  cbAt = cbPosSecao(sec); assert(cbAt > 0);
  cbFoAbrir(sec); assert(cbFo == cbFoDe(sec));
}
// Segurar OK revela o episodio escondido; o toque curto toca.
static void segurar(void) {
  const CatEp *ep;
  na(CB_EPI);
  cbEpCol = 1; ep = cbEp(1); assert(ep && epOculto(ep));
  tecla(SDL_KEYDOWN, SDLK_RETURN);
  assert(!pedReproduzir && okDesceEm);              // na descida nada toca
  okDesceEm = SDL_GetTicks() - NV_HOLD_MS - 2;
  tecla(SDL_KEYUP, SDLK_RETURN);
  assert(!epOculto(ep) && !pedReproduzir && cbFo == CB_FO_EPI);
  cbEpCol = 0; assert(epOculto(cbEp(0)));           // so aquele
  toque(SDLK_RETURN);
  assert(pedReproduzir && foco.fileira == SEC_EPISODIOS && foco.coluna == 0);
  pedReproduzir = 0;
  tecla(SDL_KEYUP, SDLK_RETURN); assert(!pedReproduzir);   // a soltura do OK que abriu a lista
  tecla(SDL_KEYDOWN, SDLK_RETURN); tecla(SDL_KEYDOWN, SDLK_DOWN); tecla(SDL_KEYUP, SDLK_RETURN);
  assert(!pedReproduzir && cbEpCol == 1);           // andar com o OK descido cancela
  cbFoFechar();
}
// Voltar de um titulo aberto na lista devolve a lista, no item de onde se saiu.
static void voltar(void) {
  na(CB_REL); assert(cbModo());
  cbRelFoco = 16;
  detail_volta_notar(1); idx = 1; cbConferirTitulo();      // abre o outro titulo
  assert(nVolta == 1 && cbAt == 0 && !cbFo && cbRelFoco == 0);
  nVolta = 0; idx = 0; relTotal = 0;                       // Voltar: os relacionados ainda nao chegaram
  cbPrepararVolta(voltaEstado[0].cbSec, voltaEstado[0].cbItem, voltaEstado[0].cbAba); cbConferirTitulo();
  assert(cbSecao() != CB_REL && !cbFo);
  relTotal = 20; cbMontar();
  assert(cbSecao() == CB_REL && cbFo == CB_FO_REL && cbRelFoco == 16);
  // Fora do modo lista, a fila de cartoes tambem volta no item.
  cbFoFechar(); assert(!cbModo());
  detail_volta_notar(1); idx = 1; cbConferirTitulo();
  nVolta = 0; idx = 0;
  cbPrepararVolta(voltaEstado[0].cbSec, voltaEstado[0].cbItem, voltaEstado[0].cbAba); cbConferirTitulo();
  assert(cbSecao() == CB_REL && !cbFo && cbRelFoco == 16);
}
// A pessoa da equipe volta para a aba dela, e nao para a mesma linha do elenco.
static void voltarEquipe(void) {
  na(CB_ELENCO);
  cbFoAba = 2; cbFoCur = 5; cbElFoco = 1;
  detail_volta_notar(1); idx = 1; cbConferirTitulo();
  assert(nVolta == 1 && voltaEstado[0].cbAba == 2 && voltaEstado[0].cbItem == 5);
  nVolta = 0; idx = 0;
  cbPrepararVolta(voltaEstado[0].cbSec, voltaEstado[0].cbItem, voltaEstado[0].cbAba); cbConferirTitulo();
  assert(cbSecao() == CB_ELENCO && cbFo == CB_FO_ELENCO && cbFoAba == 2 && cbFoCur == 5);
  cbFoFechar();
}
// Temporada sem episodio na lista: a secao fica, o OK nao toca nada e ha volta.
static void temporadaVazia(void) {
  na(CB_EPI); cbFoFechar();
  cbEpTemporadaIr(1); cbMontar();
  assert(temporada == 1 && epVisiveis() == 0 && cbTem(CB_EPI) && cbSecao() == CB_EPI);
  toque(SDLK_RETURN); assert(!pedReproduzir);
  toque(SDLK_LEFT);
  assert(temporada == 0 && epVisiveis() == 3);
}
int main(void) {
  static CatItem t[2];
  static CatEp ep[3];
  char arq[1024];
  FILE *f;
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("deploy/app/art");
  ajustes_iniciar();
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dados_dir());
  f = fopen(arq, "w"); assert(f); fputs("blurUnwatchedEpisodes 0\npaginaEstilo2Local 0\n", f); fclose(f);
  ajustes_dir(dados_dir());
  for (int i = 0; i < 2; i++) {
    snprintf(t[i].tipo, sizeof t[i].tipo, "series"); snprintf(t[i].imdb, sizeof t[i].imdb, "fixture-%d", i);
    t[i].temporadas[0] = 1; t[i].temporadas[1] = 2; t[i].nTemporadas = 2; t[i].nElenco = 3;
  }
  cat_definir_tudo(t, 2, NULL, 0); idx = 0;
  for (int i = 0; i < 3; i++) { ep[i].temporada = 1; ep[i].episodio = i + 1; }
  cat_definir_episodios(0, ep, 3);
  assert(!ajustes_pagina_corrida() && !strcmp(ajustes_pagina_estilo_nome(),"Vitrine"));
  f=fopen(arq,"w"); assert(f); fputs("paginaEstilo2Local 1\n",f); fclose(f);
  ajustes_dir(dados_dir());
  assert(cbAtivo() && ajustes_pagina_corrida() && !strcmp(ajustes_pagina_estilo_nome(),"Fluxo"));
  cbCorZerar();
  cbCorEntrar(CB_SOBRE,1);
  assert(cbCorComposta(CB_SOBRE) && cbZona==CR_UNICA);
  assert(cbCorVertical(CB_SOBRE,SDLK_DOWN) && cbZona==CR_VERFILMO);
  assert(cbCorVertical(CB_SOBRE,SDLK_UP) && cbZona==CR_UNICA);
  ajustes_dir(dados_dir());
  assert(ajustes_pagina_corrida());
  f=fopen(arq,"w"); assert(f); fputs("blurUnwatchedEpisodes 0\npaginaEstilo2Local 0\n",f); fclose(f);
  ajustes_dir(dados_dir());
  assert(!ajustes_pagina_corrida() && !cbCorComposta(CB_SOBRE));
  assert(cbAtivo());
  assert(cbFolhaVitrine(CB_FO_EPI) && !cbFolhaVitrine(CB_FO_MUSICA));
  assert(cbVitGeo(CB_FO_REL).col == 4 && cbVitGeo(CB_FO_ELENCO).col == 4);
  assert(cbVitGeo(CB_FO_EPI).col == 1 && cbVitGeo(CB_FO_RESEN).col == 1 && cbVitGeo(CB_FO_TRAIL).col == 1);
  assert(!cbVitEpGrafico());
  anim_politica_reduzida = 1;
  assert(cbVitCasc(-1) == 1 && cbVitMola(-1, 15, 0.9f) == 1);
  anim_politica_reduzida = 0;
  {
    LegendaCue v[] = {{12,14,"<i>The clock</i>"},{14,16,"is still running."},{30,34,"The clock is still running!"}};
    assert(localizarFala("The clock is still running", v, 2) == 12);
    assert(localizarFala("The clock is still running", v, 3) < 0);
    assert(localizarFala("The clock is still", v+1, 1) < 0);
    v[1].inicio = 24;
    assert(localizarFala("The clock is still running", v, 2) < 0);
    assert(falaSalva("fixture-0","Uma fala",1) == 1);
    falasDono = -1;
    assert(falaSalva("fixture-0","Uma fala",0));
    assert(!falaSalva("fixture-1","Uma fala",0));
    assert(falaSalva("fixture-0","Uma fala",1) == 0);
    falasDono = -1;
    assert(!falaSalva("fixture-0","Uma fala",0));
  }
  na(CB_EPI); cbEpCol = 1;
  toque(SDLK_RIGHT); assert(temporada == 1 && cbFoZona == FO_LINHAS);
  toque(SDLK_LEFT); assert(temporada == 0 && cbFoZona == FO_LINHAS);
  cbFoFechar();
  na(CB_ELENCO); cbFoCur = 2;
  toque(SDLK_RIGHT); assert(cbFoAba == 2 && cbFoCur == 0);
  toque(SDLK_LEFT); assert(cbFoAba == 0);
  cbFoFechar();
  segurar();
  voltar();
  voltarEquipe();
  temporadaVazia();
  puts("cinemab_lista: ok");
  SDL_Quit();
  return 0;
}
