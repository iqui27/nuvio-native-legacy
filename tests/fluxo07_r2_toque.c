// PR #1102 R2: PIN do perfil e editor de perfis precisam de saída por toque
// (iOS esconde o Voltar nativo no seletor) sem mudar nada no seletor da TV.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "dados.h"
#include "idioma.h"
#include "layout.h"
#include "login.h"
#include "logoapp.h"
#include "modal21.h"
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

// Android TV compartilha o binario do Android Mobile (-DNV_ANDROID
// -DNV_TOUCH_UI): ponteiro_tem_toque() vale 1 nos dois e so o modo de layout
// separa a TV (0) do celular/iOS (1).
static void modo(int mobile, int toque) {
  layout_modo_definir(mobile);
  layout_tela_definir(1920, 1080);
  ponteiro_teste_toque(toque);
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
static const PonteiroAlvo *desenharEAcharVoltar(void) {
  const PonteiroAlvo *alvos;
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

static const PonteiroAlvo *achar(void) {
  passo(16);
  return desenharEAcharVoltar();
}

// Uma textura em cache pode ter vindo do PIN. Conferir no proprio quadro
// se ha tracos claros no miolo do botao, longe da borda e do texto.
static int iconeVisivel(int cx, int cy) {
  enum { LADO = 24 };
  unsigned char pixels[LADO * LADO][4];
  int fundo = 255, claros = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
  glReadPixels(cx - LADO / 2, SHOT_H - cy - LADO / 2, LADO, LADO,
               GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (int i = 0; i < LADO * LADO; i++)
    if (pixels[i][0] < fundo) fundo = pixels[i][0];
  for (int i = 0; i < LADO * LADO; i++)
    if (pixels[i][0] > fundo + 64) claros++;
  return claros >= 16;
}

static const PonteiroAlvo *foto(const char *nome) {
  char caminho[1024];
  const PonteiroAlvo *voltar = NULL;
  int completos = 0;
  // O primeiro desenho pede os icones de Voltar e Apagar. Drenar a fila
  // sem avancar o relogio nem guardar um alvo de um quadro anterior.
  passo(16);
  for (int i = 0; i < 120 && completos < 2; i++) {
    if (i) fluxo00_shot_quadro(shot, agora);
    int antes = txt_pendentes, pendentes = 0;
    voltar = desenharEAcharVoltar();
    assert(voltar);
    tex_estatisticas(NULL, &pendentes, NULL, NULL, NULL);
    completos = !pendentes && txt_pendentes == antes ? completos + 1 : 0;
    if (pendentes) SDL_Delay(5);
  }
  assert(completos == 2);
  char icone[4096];
  assert(realpath("deploy/app/art/icones/aj_arrow-left.png", icone) && tex_aspecto(icone) > 0);
  assert(iconeVisivel((int)(voltar->x + MODAL21_BOTAO_PAD_X + MODAL21_BOTAO_ICONE / 2),
                       (int)(voltar->y + voltar->h / 2)));
  if (!strcmp(nome, "pin-toque.png")) {
    assert(realpath("deploy/app/art/icones/aj_delete.png", icone) && tex_aspecto(icone) > 0);
    // Centro da tecla inferior direita do PIN em 1920 x 1080.
    assert(iconeVisivel(1074, 930));
  }
  assert(snprintf(caminho, sizeof caminho, "%s/%s", saida, nome) < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  return voltar;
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

static void cancelarPinPorTecla(void) {
  int slot, camada, digitos;
  tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  foco(&slot, &camada, &digitos);
  assert(camada == 0 && digitos == 0);
}

static void testarPin(void) {
  int slot, camada, digitos;
  lista();
  abrirPin();
  modo(0, 0);
  assert(!achar());
  modo(1, 0);
  assert(!achar());
  modo(0, 1);
  tecla(SDLK_1);
  tecla(SDLK_2);
  assert(!achar());
  cancelarPinPorTecla();
  assert(!achar());
  abrirPin();
  assert(!achar());
  cancelarPinPorTecla();
  modo(1, 1);
  abrirPin();
  tecla(SDLK_1);
  tecla(SDLK_2);
  foco(&slot, &camada, &digitos);
  assert(camada == 2 && digitos == 2);
  const PonteiroAlvo *voltar = foto("pin-toque.png");
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  foco(&slot, &camada, &digitos);
  assert(camada == 0 && digitos == 0 && !perfilsel_concluido());
  assert(!achar());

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
  modo(0, 0);
}

enum { LISTA, ACOES, COR, CONFIRMA, SALVANDO, ERRO, NOVO };

static void editorAberto(int camada) {
  assert(perfisedit_aberto() && perfisedit_teste_camada() == camada);
}

static void fecharEditor(void) {
  perfisedit_teste_adiar(0);
  perfisedit_fechar();
  assentar();
  assert(!perfisedit_aberto());
}

// Abre o editor e leva-o a `camada` sem tocar nada: so teclado e ganchos.
static void irParaCamada(int camada) {
  perfisedit_teste_adiar(camada == SALVANDO || camada == ERRO);
  if (camada == NOVO) { perfisedit_abrir(1); assentar(); editorAberto(NOVO); return; }
  perfisedit_abrir(0);
  assentar();
  editorAberto(LISTA);
  if (camada == LISTA) return;
  tecla(SDLK_RETURN);
  assentar();
  editorAberto(ACOES);
  if (camada == ACOES) return;
  if (camada == COR) {
    tecla(SDLK_DOWN);
    tecla(SDLK_DOWN);
    tecla(SDLK_RETURN);
    assentar();
    editorAberto(COR);
    return;
  }
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assentar();
  editorAberto(CONFIRMA);
  if (camada == CONFIRMA) return;
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assentar();
  editorAberto(SALVANDO);
  if (camada == SALVANDO) return;
  perfisedit_teste_resultado(-1);
  passo(16);
  assentar();
  editorAberto(ERRO);
}

// Android TV (toque ligado, layout de TV): nenhuma camada desenha ou registra a
// pilula, nem no PIN. Nada muda na TV 1920x1080.
static void testarEditorTV(void) {
  lista();
  assentar();
  modo(0, 1);
  for (int camada = LISTA; camada <= NOVO; camada++) {
    irParaCamada(camada);
    assert(!achar());
    fecharEditor();
  }
  modo(1, 0);
  for (int camada = LISTA; camada <= NOVO; camada++) {
    irParaCamada(camada);
    assert(!achar());
    fecharEditor();
  }
  modo(0, 0);
}

// iPhone retrato sob o inset superior (camera): a pilula nao pode encostar no
// painel de «Adicionar perfil». No layout de TV e no mobile sem inset o painel
// nao se mexe um pixel.
static float topoFocaveis(void) {
  const PonteiroAlvo *alvos;
  passo(16);
  perfilsel_desenhar(agora);
  ponteiro_desenhar();
  int n = ponteiro_teste_lista(&alvos);
  float topo = 1e9f;
  for (int i = 0; i < n; i++)
    if (alvos[i].focar && alvos[i].y < topo) topo = alvos[i].y;
  assert(topo < 1e9f);
  return topo;
}

static void testarRetrato(void) {
  const float painelY = 200.0f, insetTopo = 162.0f;
  lista();
  assentar();
  modo(0, 1);
  irParaCamada(NOVO);
  float referencia = topoFocaveis();
  fecharEditor();
  modo(1, 1);
  irParaCamada(NOVO);
  assert(topoFocaveis() == referencia);
  fecharEditor();
  layout_tela_definir(1080, 2341);
  layout_insets_definir(0, insetTopo / 2341.0f, 0, 0);
  assert(nv_inset_t > 100.0f);
  irParaCamada(NOVO);
  const PonteiroAlvo *voltar = achar();
  assert(voltar);
  float topoPainel = topoFocaveis() - (referencia - painelY);
  assert(voltar->y + voltar->h <= topoPainel);
  assert(topoPainel >= painelY);
  fecharEditor();
  layout_insets_definir(0, 0, 0, 0);
  modo(0, 0);
}

static void testarEditor(void) {
  lista();
  assentar();
  modo(0, 0);
  perfisedit_abrir(1);
  assentar();
  editorAberto(NOVO);
  assert(!achar());
  modo(1, 1);
  const PonteiroAlvo *voltar = foto("editor-novo-toque.png");
  voltar->ativar(voltar->a, voltar->b);
  passo(16);
  assert(!perfisedit_aberto());
  int slot, camada, digitos;
  foco(&slot, &camada, &digitos);
  assert(camada == 0 || camada == 1);

  // Cada camada de iOS/Android Mobile tem a saida por toque; SALVANDO nao.
  static const int destino[] = { [LISTA] = -1, [ACOES] = LISTA, [COR] = ACOES,
                                 [CONFIRMA] = ACOES, [ERRO] = LISTA, [NOVO] = -1 };
  for (int fase = LISTA; fase <= NOVO; fase++) {
    irParaCamada(fase);
    voltar = achar();
    if (fase == SALVANDO) {
      assert(!voltar);
    } else {
      assert(voltar);
      voltar->ativar(voltar->a, voltar->b);
      passo(16);
      if (destino[fase] < 0) assert(!perfisedit_aberto());
      else editorAberto(destino[fase]);
    }
    fecharEditor();
  }
  modo(0, 0);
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
  testarEditorTV();
  testarEditor();
  testarRetrato();
  fluxo00_shot_fechar(shot);
  puts("fluxo07_r2_toque: ok");
  return 0;
}
