#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "app.h"
#include "dados.h"
#include "catalogo.h"
#include "corviva.h"
#include "idioma.h"
#include "layout.h"
#include "login.h"
#include "logoapp.h"
#include "perfilsel.h"
#include "perfilcont.h"
#include "perfis.h"
#include "perfisedit.h"
#include "progresso.h"
#include "sync.h"
#include "teclado.h"
#include "tpkteclas.h"

extern void ajustes_teste_tema(int tema, int vidro);

static Fluxo00Shot shot;
static const char *saida;
static Uint32 agora = 1000;
static char arteMartian[300], fotoHenrique[300];

enum { LISTA, ACOES, CORES, CONFIRMA, SALVANDO, ERRO };
enum { SEM_FOCO = -1, FILEIRA, RODAPE, PIN };

static void quadro(unsigned ms) {
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  perfilsel_atualizar(ms / 1000.0f, agora);
  perfilsel_desenhar(agora);
}

static void assentar(void) {
  for (int i = 0; i < 65; i++) { quadro(16); SDL_Delay(3); }
}

static void teclaTipo(SDL_Keycode k, int repetida) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  e.key.repeat = repetida;
  app_evento(&e);
  if (!repetida) {
    e.type = SDL_KEYUP;
    app_evento(&e);
  }
  quadro(16);
}

static void tecla(SDL_Keycode k) { teclaTipo(k, 0); }
static void mover(SDL_Keycode k, int n) { while (n-- > 0) tecla(k); }

static void teclaTpk(const char *nome, int apertou, int n) {
  SDL_Event e;
  assert(tpkteclas_evento(nome, apertou, &e));
  while (n-- > 0) {
    app_evento(&e);
    quadro(16);
  }
}

static void salvar(const char *estado, const char *foco) {
  char caminho[1024];
  int n = snprintf(caminho, sizeof caminho, "%s/after-%s.png", saida, estado);
  assert(n > 0 && n < (int)sizeof caminho);
  assentar();
  assert(ajustes_idioma() == 1 && !strcmp(i18n("Gerenciar perfis"), "Manage profiles"));
  fluxo00_shot_png(shot, caminho);
  printf("estado=%s locale=en foco=\"%s\"\n", estado, foco);
}

static void semear(int cheio, int foto, int continuar) {
  char perfis[1024], item[512];
  static CatItem martian;
  snprintf(perfis, sizeof perfis, "1\t0\t1\t0\t#1E88E5\tHenrique\t%s\t\t0\n"
                                    "2\t1\t0\t0\t#1E88E5\tJose\t\t\t0\n",
           foto ? fotoHenrique : "");
  for (int i = 3; cheio && i <= CONTA_PERFIL_MAX; i++) {
    snprintf(item, sizeof item, "%d\t0\t0\t0\t#1E88E5\tProfile %d\t\t\t0\n", i, i);
    strcat(perfis, item);
  }
  perfis_esquecer();
  perfilcont_esquecer();
  prog_invalidar();
  dados_apagar("progresso.txt");
  assert(dados_gravar("perfis.txt", perfis) && dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  assert(perfis_n() == (cheio ? 8 : 2));
  if (continuar) {
    snprintf(martian.imdb, sizeof martian.imdb, "%s", "tt3659388");
    snprintf(martian.tipo, sizeof martian.tipo, "%s", "movie");
    snprintf(martian.titulo, sizeof martian.titulo, "%s", "The Martian");
    snprintf(martian.poster, sizeof martian.poster, "%s", arteMartian);
    cat_definir_tudo(&martian, 1, NULL, 0);
    assert(prog_gravar_local("tt3659388", 0, 0, 3456, 8640, 1));
    PerfilCont previa;
    assert(perfilcont_de(perfis_item(0), &previa));
    assert(!strcmp(previa.titulo, "The Martian") && previa.progresso > 0.39f && previa.progresso < 0.41f);
    assert(previa.restanteMin == 86);
  } else cat_definir_tudo(NULL, 0, NULL, 0);
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  app_teste_escolha_perfil();
  quadro(16);
}

static void seletorFoco(int slot, int camada, int tecla, int previa, int digitos) {
  int sf, sc, st, sp, sd;
  perfilsel_lote4_teste_foco(&sf, &sc, &st, &sp, &sd);
  assert(sf == slot && sc == camada);
  if (camada == PIN) assert(st == tecla && sd == digitos);
  if (previa >= -1) assert(sp == previa);
}

static void seletor(void) {
  semear(0, 1, 1);
  quadro(179);
  seletorFoco(0, FILEIRA, 0, -1, 0);
  quadro(1);
  seletorFoco(0, FILEIRA, 0, 0, 0);
  tecla(SDLK_LEFT);
  seletorFoco(0, FILEIRA, 0, 0, 0);
  salvar("perfis-foco-perfil", "perfil Henrique");
  mover(SDLK_RIGHT, 2);
  seletorFoco(2, FILEIRA, 0, 0, 0);
  salvar("perfis-foco-add", "Add profile");
  seletorFoco(2, FILEIRA, 0, -1, 0);
  tecla(SDLK_DOWN);
  tecla(SDLK_LEFT);
  seletorFoco(2, RODAPE, 0, -1, 0);
  salvar("perfis-foco-manage", "Manage profiles");
  tecla(SDLK_UP);
  seletorFoco(2, FILEIRA, 0, -1, 0);

  perfis_esquecer();
  perfilsel_lote4_teste_rede(SYNC_RODANDO, 1);
  perfilsel_iniciar();
  seletorFoco(0, SEM_FOCO, 0, -1, 0);
  salvar("perfis-carregando", "nenhum (carregando)");
  tecla(SDLK_RETURN);
  assert(!perfilsel_pediu_repetir());
  perfilsel_lote4_teste_rede(SYNC_FALHOU, 1);
  salvar("perfis-falha", "Try again");
  tecla(SDLK_RETURN);
  assert(perfilsel_pediu_repetir());

  semear(0, 0, 0);
  tecla(SDLK_RETURN);
  assert(perfilsel_concluido());
  perfilsel_preparar(1, agora);
  tecla(SDLK_RIGHT);
  seletorFoco(0, SEM_FOCO, 0, -2, 0);
  salvar("perfis-preparando", "nenhum (sem alvos)");
  semear(1, 0, 0);
  seletorFoco(0, FILEIRA, 0, -1, 0);
  salvar("perfis-lista-cheia", "perfil Henrique");
  mover(SDLK_RIGHT, 8);
  seletorFoco(7, FILEIRA, 0, -2, 0);
  tecla(SDLK_DOWN);
  seletorFoco(7, RODAPE, 0, -2, 0);
  tecla(SDLK_UP);
  seletorFoco(7, FILEIRA, 0, -2, 0);
}

static void testarPin(void) {
  semear(0, 0, 0);
  tecla(SDLK_RIGHT);
  teclaTpk("Return", 1, 5);
  seletorFoco(1, PIN, 4, -1, 0);
  teclaTpk("Return", 0, 1);
  teclaTpk("5", 1, 5);
  seletorFoco(1, PIN, 4, -1, 1);
  teclaTpk("5", 0, 1);
  teclaTpk("5", 1, 2);
  seletorFoco(1, PIN, 4, -1, 2);
  teclaTpk("5", 0, 1);
  teclaTpk("XF86Back", 1, 5);
  seletorFoco(1, PIN, 4, -1, 1);
  teclaTpk("XF86Back", 0, 1);
  teclaTpk("KP_0", 1, 3);
  seletorFoco(1, PIN, 4, -1, 2);
  teclaTpk("KP_0", 0, 1);
  SDL_Event backWebos = { .type = SDL_KEYDOWN };
  backWebos.key.keysym.sym = SDLK_AC_BACK;
  backWebos.key.keysym.scancode = NV_SCANCODE_BACK;
  for (int i = 0; i < 5; i++) app_evento(&backWebos);
  seletorFoco(1, PIN, 4, -1, 1);
  backWebos.type = SDL_KEYUP;
  app_evento(&backWebos);
  tecla(SDLK_ESCAPE);
  seletorFoco(1, PIN, 4, -1, 0);
  salvar("pin-vazio", "tecla 5 do PIN");
  mover(SDLK_RETURN, 2);
  seletorFoco(1, PIN, 4, -1, 2);
  salvar("pin-2-digitos", "tecla 5 do PIN");
  tecla(SDLK_ESCAPE);
  teclaTipo(SDLK_ESCAPE, 1);
  seletorFoco(1, PIN, 4, -1, 1);
  mover(SDLK_RETURN, 3);
  seletorFoco(1, PIN, -1, -1, 4);
  perfilsel_lote4_teste_pin(-1);
  quadro(16);
  seletorFoco(1, PIN, 4, -1, 0);
  salvar("pin-errado", "tecla 5 do PIN");
  mover(SDLK_RETURN, 4);
  seletorFoco(1, PIN, -1, -1, 4);
  salvar("pin-verificando", "nenhum (entrada bloqueada)");
  tecla(SDLK_ESCAPE);
  seletorFoco(1, PIN, 4, -1, 0);
  perfilsel_lote4_teste_pin(1);
  quadro(16);
  assert(!perfilsel_concluido());
  mover(SDLK_RETURN, 4);
  perfilsel_lote4_teste_pin(-2);
  quadro(16);
  seletorFoco(1, PIN, 4, -1, 0);
  salvar("pin-sem-rede", "tecla 5 do PIN");
  tecla(SDLK_ESCAPE);
  seletorFoco(1, FILEIRA, 0, -1, 0);
}

static void editorFoco(int camada, int foco) {
  assert(perfisedit_aberto() && perfisedit_teste_camada() == camada);
  assert(perfisedit_foco() == foco);
}

static void tecladoNome(const char *nome) {
  assert(teclado_aberto() && teclado_teste_colunas() == 6 && teclado_teste_glifo() == 'a');
  assert(!strcmp(teclado_texto(), nome));
}

static void concluirNome(void) {
  mover(SDLK_DOWN, 7);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
}

static void gerenciar(void) {
  semear(0, 0, 0);
  teclado_teste_modos(0, 0, 1);
  perfisedit_teste_adiar(1);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
  tecladoNome("");
  salvar("perfil-criar-vazio", "tecla a do teclado");
  tecla(SDLK_RETURN);
  concluirNome();
  editorFoco(CORES, 0);
  mover(SDLK_RIGHT, 4);
  editorFoco(CORES, 4);
  salvar("gerenciar-add-cor", "cor 5 (aro de foco)");
  tecla(SDLK_ESCAPE);
  tecladoNome("a");
  concluirNome();
  editorFoco(CORES, 4);
  tecla(SDLK_ESCAPE);
  tecladoNome("a");
  tecla(SDLK_ESCAPE);
  teclaTipo(SDLK_ESCAPE, 1);
  assert(!perfisedit_aberto() && !perfilsel_quer_sair());
  seletorFoco(2, FILEIRA, 0, -1, 0);

  // Verify BUG_0002 profile-name D-pad + OK entry for uppercase, space and hyphen.
  tecla(SDLK_RETURN);
  tecladoNome("");
  mover(SDLK_DOWN, 6);
  tecla(SDLK_RETURN);
  assert(teclado_caixa() == 1);
  mover(SDLK_UP, 6);
  assert(teclado_teste_glifo() == 'A');
  tecla(SDLK_RETURN);
  assert(teclado_caixa() == 0);
  mover(SDLK_DOWN, 2);
  tecla(SDLK_RIGHT);
  assert(teclado_teste_glifo() == 'n');
  tecla(SDLK_RETURN);
  tecla(SDLK_LEFT);
  mover(SDLK_UP, 2);
  tecla(SDLK_RETURN);
  mover(SDLK_DOWN, 6);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  assert(teclado_caixa() == 1);
  mover(SDLK_UP, 4);
  assert(teclado_teste_glifo() == 'M');
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 2);
  tecla(SDLK_RETURN);
  mover(SDLK_DOWN, 6);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 2);
  assert(teclado_teste_glifo() == '2');
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && teclado_teste_colunas() == 6 && !strcmp(teclado_texto(), "Ana Ma-2"));
  mover(SDLK_DOWN, 3);
  tecla(SDLK_RETURN);
  editorFoco(CORES, 0);
  tecla(SDLK_ESCAPE);
  tecladoNome("Ana Ma-2");
  tecla(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && !perfilsel_quer_sair());
  seletorFoco(2, FILEIRA, 0, -1, 0);

  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editorFoco(LISTA, 0);
  salvar("gerenciar-lista", "linha Henrique");
  mover(SDLK_DOWN, 2);
  editorFoco(LISTA, 2);
  tecla(SDLK_RETURN);
  tecladoNome("");
  tecla(SDLK_RETURN);
  concluirNome();
  editorFoco(CORES, 0);
  mover(SDLK_RIGHT, 4);
  teclaTpk("XF86Back", 1, 5);
  tecladoNome("a");
  teclaTpk("XF86Back", 0, 1);
  concluirNome();
  editorFoco(CORES, 4);
  tecla(SDLK_ESCAPE);
  tecladoNome("a");
  tecla(SDLK_ESCAPE);
  assert(!teclado_aberto());
  editorFoco(LISTA, 2);

  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  editorFoco(ACOES, 0);
  salvar("gerenciar-acoes", "linha Rename");
  tecla(SDLK_RETURN);
  tecladoNome("Jose");
  salvar("perfil-editar", "tecla a do teclado");
  SDL_Event texto = { .type = SDL_TEXTINPUT };
  snprintf(texto.text.text, sizeof texto.text.text, "%s", " Da Silva");
  app_evento(&texto);
  assert(!strcmp(teclado_texto(), "Jose Da Silva"));
  teclaTpk("BackSpace", 1, 2);
  assert(!strcmp(teclado_texto(), "Jose Da Sil"));
  teclaTpk("BackSpace", 0, 1);
  snprintf(texto.text.text, sizeof texto.text.text, "%s", "55");
  app_evento(&texto);
  assert(!strcmp(teclado_texto(), "Jose Da Sil55"));
  tecla(SDLK_ESCAPE);
  editorFoco(ACOES, 0);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editorFoco(CORES, 0);
  mover(SDLK_RIGHT, 4);
  salvar("gerenciar-cor", "cor 5 (aro de foco)");
  tecla(SDLK_DOWN);
  editorFoco(CORES, 12);
  mover(SDLK_RIGHT, 5);
  editorFoco(CORES, 15);
  tecla(SDLK_UP);
  editorFoco(CORES, 7);
  tecla(SDLK_ESCAPE);
  editorFoco(ACOES, 1);
  tecla(SDLK_DOWN);
  teclaTpk("KP_Enter", 1, 2);
  editorFoco(CONFIRMA, 0);
  teclaTpk("KP_Enter", 0, 1);
  salvar("gerenciar-remover-confirmar", "Cancel");
  teclaTipo(SDLK_RETURN, 1);
  editorFoco(CONFIRMA, 0);
  teclaTpk("Return", 1, 2);
  editorFoco(ACOES, 2);
  teclaTpk("Return", 0, 1);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  teclaTipo(SDLK_RETURN, 1);
  editorFoco(CONFIRMA, 1);
  tecla(SDLK_RETURN);
  editorFoco(SALVANDO, 1);
  salvar("gerenciar-salvando", "nenhum (sem alvos)");
  tecla(SDLK_ESCAPE);
  editorFoco(SALVANDO, 1);
  perfisedit_teste_resultado(-1);
  quadro(16);
  editorFoco(ERRO, 1);
  salvar("gerenciar-falha-salvar", "nenhum (OK e Back voltam à lista)");
  tecla(SDLK_RETURN);
  editorFoco(LISTA, 1);
  tecla(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && !perfilsel_quer_sair());
  seletorFoco(2, RODAPE, 0, -1, 0);
}

static void montarFoto(void) {
  const int lado = 224;
  SDL_Surface *bloco = SDL_CreateRGBSurfaceWithFormat(0, lado, lado, 32, SDL_PIXELFORMAT_RGBA32);
  SDL_Surface *icone = IMG_Load("deploy/app/art/icones/aj_user-round.png");
  assert(bloco && icone);
  for (int y = 0; y < lado; y++) {
    SDL_Rect linha = { 0, y, lado, 1 };
    unsigned a = (unsigned)y, b = (unsigned)lado - a;
    unsigned c1 = NV_C_FLOW00_PHOTO_FIXTURE_LIGHT >> 8, c2 = NV_C_FLOW00_PHOTO_FIXTURE_DARK >> 8;
    Uint8 r = (((c1 >> 16) & 255) * b + ((c2 >> 16) & 255) * a) / lado;
    Uint8 g = (((c1 >> 8) & 255) * b + ((c2 >> 8) & 255) * a) / lado;
    Uint8 c = ((c1 & 255) * b + (c2 & 255) * a) / lado;
    SDL_FillRect(bloco, &linha, SDL_MapRGBA(bloco->format, r, g, c, 255));
  }
  SDL_Rect centro = { 52, 52, 120, 120 };
  SDL_SetSurfaceAlphaMod(icone, 165);
  assert(SDL_BlitScaled(icone, NULL, bloco, &centro) == 0);
  assert(IMG_SavePNG(bloco, fotoHenrique) == 0);
  SDL_FreeSurface(icone);
  SDL_FreeSurface(bloco);
}

static void materialSolido(void) {
  ajustes_teste_tema(-1, 0);
  assert(!ajustes_vidro());
  perfisedit_abrir(0);
  assentar();
  unsigned char pixel[4];
  const unsigned char esperado[] = { GFX_TOK_BYTES(NV_C_GLASS_SOLID) };
  glReadPixels(610, SHOT_H - 1 - 325, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  for (int i = 0; i < 3; i++) assert(abs((int)pixel[i] - esperado[i]) <= 1);
  perfisedit_fechar();
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  const char *dados = getenv("NUVIO_DADOS");
  const char *pacote = getenv("FLUXO00_LOTE4_DIR");
  assert(dados && pacote);
  assert(snprintf(arteMartian, sizeof arteMartian, "%s/assets/componentes2.lib-assets-2/cw/martian-hero.jpg", pacote) < (int)sizeof arteMartian);
  assert(snprintf(fotoHenrique, sizeof fotoHenrique, "%s/henrique.png", dados) < (int)sizeof fotoHenrique);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"
                      "vidroLocal 0\nvidroFoscoLocal 1\nperfilFundoLocal 1\npsContinuarLocal 0\npsTamanhoLocal 1\n"));
  ajustes_dir(dados);
  assert(ajustes_ps_fundo() == 1 && ajustes_vidro());
  int anterior = ajustes_acento_entrada(AJ_ACENTO_ENTRADA_CONTRASTE);
  float fundo[3];
  ajustes_acento(&fundo[0], &fundo[1], &fundo[2]);
  unsigned cor = ajustes_tinta_sobre_acento() << 8;
  float tinta[] = { GFX_TOK_RGB(cor) };
  assert(corviva_contraste(fundo, tinta) >= 4.5f);
  float neutro[] = { GFX_TOK_RGB(NV_C_BG_NEUTRAL) };
  assert(corviva_contraste(fundo, neutro) >= 3.0f);
  ajustes_acento_entrada(anterior);
  shot = fluxo00_shot_iniciar("fluxo00-lote4-shot");
  montarFoto();
  char pasta[4096];
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  logoapp_iniciar(pasta);
  login_recursos(pasta);
  seletor();
  testarPin();
  gerenciar();
  materialSolido();
  puts("fluxo00_lote4_shot: ok (seletor, PIN, gerenciamento e Back por camada)");
  fluxo00_shot_fechar(shot);
  return 0;
}
