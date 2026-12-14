// PR #1102 R2: PIN do perfil e editor de perfis precisam de saída por toque
// (iOS esconde o Voltar nativo no seletor) sem mudar nada no seletor da TV.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "dados.h"
#include "idioma.h"
#include "login.h"
#include "logoapp.h"
#include "perfilinfantil.h"
#include "perfisedit.h"
#include "perfis.h"
#include "perfilsel.h"
#include "sync.h"
#include "teclado.h"

extern void perfis_teste_definir(const char *const *, const int *, int, int);
static Fluxo00Shot shot;
static Uint32 agora = 1000;
static const char *saida;

static void passo(unsigned ms) {
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  perfilsel_atualizar(ms / 1000.0f, agora);
}

static void tecla(SDL_Keycode codigo) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = codigo;
  perfilsel_evento(&e);
  e.type = SDL_KEYUP;
  perfilsel_evento(&e);
  passo(16);
}

static void assentar(void) { for (int i = 0; i < 24; i++) passo(32); }

static void foco(int *slot, int *camada, int *digitos) {
  int tecla0, previa;
  perfilsel_lote4_teste_foco(slot, camada, &tecla0, &previa, digitos);
}

static void lista(void) {
  const char *nomes[] = {"Ana", "Bruno", "Clara", "Kids"};
  const char *cores[] = {"#7C5CFF", "#EF5350", "#00BFA5", "#FFA726"};
  const int pins[] = {0, 1, 0, 0};
  perfis_teste_definir(nomes, pins, 4, 1);
  for (int i = 0; i < 4; i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    snprintf(p->corHex, sizeof p->corHex, "%s", cores[i]);
  }
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  perfilsel_iniciar();
  passo(16);
}

// O alvo de toque «Voltar»: no canto superior esquerdo, com ativar e sem foco.
static const PonteiroAlvo *achar(void) {
  const PonteiroAlvo *alvos;
  passo(16);
  perfilsel_desenhar(agora);
  ponteiro_desenhar();
  int n = ponteiro_teste_lista(&alvos);
  const PonteiroAlvo *voltar = NULL;
  for (int i = 0; i < n; i++)
    if (alvos[i].ativar && !alvos[i].focar && alvos[i].x < 400 && alvos[i].y < 300 &&
        alvos[i].w < 600 && alvos[i].h < 200) {
      assert(!voltar);
      voltar = &alvos[i];
    }
  return voltar;
}

static void foto(const char *nome) {
  char caminho[1024];
  assert(snprintf(caminho, sizeof caminho, "%s/%s", saida, nome) < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
}

static void abrirPin(void) {
  int slot, camada, digitos;
  foco(&slot, &camada, &digitos);
  assert(camada == 0);
  while (slot < 1) { tecla(SDLK_RIGHT); foco(&slot, &camada, &digitos); }
  while (slot > 1) { tecla(SDLK_LEFT); foco(&slot, &camada, &digitos); }
  tecla(SDLK_RETURN);
  assentar();
  foco(&slot, &camada, &digitos);
  assert(slot == 1 && camada == 2 && digitos == 0);
}

static void testarPin(void) {
  int slot, camada, digitos;
  lista();
  abrirPin();
  ponteiro_teste_toque(0);
  assert(!achar());
  ponteiro_teste_toque(1);
  tecla(SDLK_1);
  tecla(SDLK_2);
  foco(&slot, &camada, &digitos);
  assert(camada == 2 && digitos == 2);
  const PonteiroAlvo *voltar = achar();
  assert(voltar);
  foto("pin-toque.png");
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  foco(&slot, &camada, &digitos);
  assert(camada == 0 && digitos == 0 && !perfilsel_concluido());
  assert(!achar() || camada == 0);

  abrirPin();
  for (int i = 0; i < 4; i++) tecla(SDLK_1);
  foco(&slot, &camada, &digitos);
  assert(camada == 2 && digitos == 4);
  voltar = achar();
  assert(voltar);
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  foco(&slot, &camada, &digitos);
  assert(camada == 0 && digitos == 0);
  perfilsel_lote4_teste_pin(1);
  passo(16);
  passo(16);
  foco(&slot, &camada, &digitos);
  assert(camada == 0 && !perfilsel_concluido());
  ponteiro_teste_toque(0);
}

static void editorAberto(int camada) {
  assert(perfisedit_aberto() && perfisedit_teste_camada() == camada);
}

static void testarEditor(void) {
  enum { LISTA, ACOES, NOVO = 6 };
  lista();
  assentar();
  ponteiro_teste_toque(0);
  perfisedit_abrir(1);
  assentar();
  editorAberto(NOVO);
  assert(!achar());
  ponteiro_teste_toque(1);
  const PonteiroAlvo *voltar = achar();
  assert(voltar);
  foto("editor-novo-toque.png");
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  assert(!perfisedit_aberto());
  int slot, camada, digitos;
  foco(&slot, &camada, &digitos);
  assert(camada == 0 || camada == 1);

  perfisedit_abrir(0);
  assentar();
  editorAberto(LISTA);
  voltar = achar();
  assert(voltar);
  tecla(SDLK_RETURN);
  assentar();
  editorAberto(ACOES);
  voltar = achar();
  assert(voltar);
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  editorAberto(LISTA);
  voltar = achar();
  assert(voltar);
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  assert(!perfisedit_aberto());
  ponteiro_teste_toque(0);
}

int main(int argc, char **argv) {
  saida = argc > 1 ? argv[1] : ".";
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  char conf[512];
  snprintf(conf, sizeof conf, "idioma 1\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\ntamanhoUiLocal 0\nescalaTextoVersaoLocal 2\nescalaTextoLocal 2\n"
           "vidroLocal %d\nvidroFoscoLocal 1\nvidroQualidadeLocal 2\nperfilFundoLocal 0\npsContinuarLocal 0\npsTamanhoLocal 1\n",
           getenv("NV_F07_SOLIDO") != NULL);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", conf));
  ajustes_dir(dados);
  shot = fluxo00_shot_iniciar("fluxo07-r2-toque");
  char pasta[4096];
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  logoapp_iniciar(pasta);
  login_recursos(pasta);
  testarPin();
  testarEditor();
  fluxo00_shot_fechar(shot);
  puts("fluxo07_r2_toque: ok");
  return 0;
}
