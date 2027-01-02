/* F11 P3: remote control, pointer and cast fallback, no GL context. */
#include <assert.h>
#include "../src/pausao.c"

/* TV sem janela, sem perfil e com a escala padrão. */
int layout_modo_mobile(void) { return 0; }
float gfx_escala_ui(void) { return 1.0f; }
int ajustes_animacoes_reduzidas(void) { return 0; }

static int pressionar(SDL_Keycode k, int repetir) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.repeat = repetir;
  return pausao_evento(&e);
}

static void abrir(void) {
  PausaoCena cena = {.temPerdi = 1, .temMarcar = 1, .nCenas = 2};
  pausao_fechar();
  visivel = temSense = 1;
  ptvAcoes(&cena, 1);
  assert(nAcoes == 5 && acaoIdx == 0 && ptv.ac[PAC_RETOMAR] == 1.0f);
  assert(!elIdx && !nEl && !ptv.se && !ptv.co);
}

static void testarAcoes(void) {
  const int pedido[] = {PAUSAO_RETOMAR, PAUSAO_PERDI, PAUSAO_MARCAR_CENA, PAUSAO_CENAS};
  abrir();
  assert(pressionar(SDLK_LEFT, 0) == PAUSAO_INTERNO && acaoIdx == 0);
  for (int i = 1; i <= 3; i++) {
    assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && acaoIdx == i);
    assert(pressionar(SDLK_RETURN, 0) == pedido[i]);
    assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && visivel);
    assert(!pausao_consumir_acao() && pausao_foco_acao_idx() == i);
  }
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && acaoIdx == 4);
  assert(pressionar(SDLK_RIGHT, 1) == PAUSAO_INTERNO && acaoIdx == 4);
  /* Quando Cenas aparece ou sai, o foco fica em Ambiente. */
  PausaoCena cena = {.temPerdi = 1, .temMarcar = 1};
  ptvAcoes(&cena, 1);
  assert(acaoIdx == 3 && acaoLista[acaoIdx] == PAC_AMBIENTE);
  cena.nCenas = 1;
  ptvAcoes(&cena, 1);
  assert(acaoIdx == 4 && acaoLista[acaoIdx] == PAC_AMBIENTE);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_CONSUMIU && !pausao_visivel());
  assert(pausao_focar_barra_consumir() && !pausao_focar_barra_consumir());
  assert(!pausao_consumir_acao());
  abrir();
  assert(pressionar(SDLK_KP_ENTER, 1) == PAUSAO_INTERNO && visivel);
  assert(pressionar(SDLK_KP_ENTER, 0) == PAUSAO_RETOMAR && !visivel);
}

static void testarElenco(void) {
  abrir();
  nEl = 3; ultimoNCom = 3;
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && acaoIdx == 1);
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_ELENCO);
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && elIdx == 1);
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_NESTE && visivel);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && !pausao_consumir_acao());
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_COM);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && elFoco && elIdx == 1);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_ACOES);
  assert(acaoIdx == 1);
  ptvElAtivar(-1, 0); ptvElAtivar(nEl, 0);
  assert(!elFoco && !pausao_consumir_acao());
  ptvElAtivar(2, 0);
  assert(elFoco && pausao_consumir_acao() == PAUSAO_NESTE && !pausao_consumir_acao());
  ponteiroComPasso(1, 0);
  assert(comFoco && !elFoco && !senseFoco);
  ponteiroAcaoAtivar(2, 0);
  assert(!comFoco && !elFoco && !senseFoco && acaoIdx == 2);
  assert(pausao_consumir_acao() == PAUSAO_MARCAR_CENA && !pausao_consumir_acao());
  /* Filme: mesmo com fotos, nenhum ator deve entrar na navegacao. */
  nEl = 0;
  ptvElAtivar(0, 0);
  assert(!elFoco && !pausao_consumir_acao());
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco);
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && comFoco);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !elFoco && !comFoco && acaoIdx == 2);
}

static void testarAmbiente(void) {
  abrir();
  acaoIdx = 4;
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_INTERNO && ambOverride > 0);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && !ptvEmAmbiente());
  /* Sem textura, a primeira seta ainda move o foco. */
  assert(!pausao_voltar());
  assert(pressionar(SDLK_LEFT, 0) == PAUSAO_INTERNO && acaoIdx == 3);
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && acaoIdx == 4);
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_INTERNO && ambOverride > 0);
  anim = 1.0f; ambAlfa = 0.8f;
  assert(ptvEmAmbiente() && pausao_voltar() && !pausao_voltar() && visivel && acaoIdx == 4);
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_INTERNO && ptvEmAmbiente());
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_INTERNO && !ptvEmAmbiente());
  assert(fabsf(pausao_alfa_barra() - 0.2f) < 0.001f && acaoIdx == 4);
  assert(pressionar(SDLK_LEFT, 0) == PAUSAO_INTERNO && acaoIdx == 3);
  ambOverride = 0; /* Entrada automática. */
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !ptvEmAmbiente());
  assert(visivel && !pausao_focar_barra_consumir());
}

int main(void) {
  char ini[9];
  pausao_iniciais("  Yul  Vazquez  ", ini, sizeof ini); assert(!strcmp(ini, "YV"));
  pausao_iniciais("Érica de Sá", ini, sizeof ini); assert(!strcmp(ini, "ÉS"));
  pausao_iniciais("李", ini, sizeof ini); assert(!strcmp(ini, "李"));
  pausao_iniciais(" ", ini, sizeof ini); assert(!ini[0]);
  pausao_fechar();
  visivel = temSense = 1;
  assert(ptvAtivo());
  assert(pressionar(SDLK_SPACE, 1) == PAUSAO_INTERNO && visivel);
  assert(pressionar(SDLK_KP_ENTER, 1) == PAUSAO_INTERNO && visivel);
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && !pausao_sense_consumir());
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_SENSE && visivel);
  assert(pausao_sense_consumir() && !pausao_sense_consumir());
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !senseFoco);
  ultimoNCom = 3;
  /* Sem elenco, a direita de Sense leva ao comentário. */
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco && !comFoco);
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && !senseFoco && comFoco);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !comFoco);
  /* A ação da direita sobe direto ao comentário. */
  acaoIdx = 3;
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && comFoco);
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && comFoco && !senseFoco);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && comManual == 0);
  assert(pressionar(SDLK_RIGHT, 1) == PAUSAO_INTERNO && comManual == 1);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !comFoco && pausao_com_indice() == 1);
  ativarSense(0, 0);
  assert(pausao_consumir_acao() == PAUSAO_SENSE && !pausao_consumir_acao());
  pausao_dispensar();
  /* O foco visual persiste durante a saída, mas não recebe mais ações. */
  assert(senseFoco && !visivel && pressionar(SDLK_RETURN, 0) == PAUSAO_LIVRE);
  assert(!pausao_consumir_acao() && !pausao_sense_consumir());
  pausao_fechar();
  assert(!senseFoco && !comFoco && !visivel);
  testarAcoes();
  testarElenco();
  testarAmbiente();
  pausao_fechar();
  puts("F11 P3 TV: focus, pointer, actions, cast, Ambiente, Back and held OK passed");
  return 0;
}
