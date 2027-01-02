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
#include "perfilinfantil.h"
#include "perfilsel.h"
#include "perfilcont.h"
#include "perfis.h"
#include "perfisedit.h"
#include "progresso.h"
#include "psestilos.h"
#include "sessao.h"
#include "sync.h"
#include "teclado.h"
#include "tpkteclas.h"

extern void perfis_teste_definir(const char *const *, const int *, int, int);
extern int perfisedit_teste_tecla(void);
extern void ajustes_teste_tema(int tema, int vidro);

static Fluxo00Shot shot;
static const char *saida;
static Uint32 agora = 1000;
static char arteMartian[300], fotoHenrique[300];

enum { LISTA, ACOES, CORES, CONFIRMA, SALVANDO, ERRO, NOVO };
enum { SEM_FOCO = -1, FILEIRA, RODAPE, PIN, CARGA };

static void quadro(unsigned ms) {
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  perfilsel_atualizar(ms / 1000.0f, agora);
  perfilsel_desenhar(agora);
  // No máximo um fundo reduzido a 480×270, em duas passadas, por quadro.
  assert(gfx_modal_blur_capturas <= 1 && gfx_modal_blur_passadas <= 2);
  if (gfx_modal_blur_capturas) {
    assert(ajustes_vidro() && gfx_modal_blur_w <= 480 && gfx_modal_blur_h <= 270);
  }
}

static void assentar(void) {
  // A abertura completa em 8/8 dura mais que a cascata da fileira com +.
  int quadros = perfilsel_teste_p8_ativo() ? 212 : 65;
  for (int i = 0; i < quadros; i++) { quadro(16); SDL_Delay(3); }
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
  const char *nomes[] = { "Henrique", "Jose", "Profile 3", "Profile 4",
                          "Profile 5", "Profile 6", "Profile 7", "Profile 8" };
  const int pins[CONTA_PERFIL_MAX] = { 0, 1 };
  int n = cheio ? CONTA_PERFIL_MAX : 2;
  char perfis[1024];
  size_t usado = 0;
  static CatItem martian;
  for (int i = 0; i < n; i++) {
    int len = snprintf(perfis + usado, sizeof perfis - usado, "%d\t%d\t%d\t0\t#%06X\t%s\t%s\t\t0\n",
                       i + 1, pins[i], i == 0, NV_C_PROFILE_PICKER_1 >> 8, nomes[i], foto && i == 0 ? fotoHenrique : "");
    assert(len > 0 && (size_t)len < sizeof perfis - usado);
    usado += (size_t)len;
  }
  perfis_esquecer();
  perfilcont_esquecer();
  prog_invalidar();
  dados_apagar("progresso.txt");
  assert(dados_gravar("perfis.txt", perfis) && dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  assert(perfis_n() == (cheio ? 8 : 2));
  // O cache não autoriza prévias até a confirmação das travas da conta.
  assert(!perfis_pin_snapshot_confirmado() && perfis_acao(0) == PERFIL_ACAO_BLOQUEADA);
  perfis_teste_definir(nomes, pins, n, 1);
  for (int i = 0; i < perfis_n(); i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    snprintf(p->corHex, sizeof p->corHex, "#%06X", NV_C_PROFILE_PICKER_1 >> 8);
    if (foto && i == 0) snprintf(p->avatarUrl, sizeof p->avatarUrl, "%s", fotoHenrique);
  }
  assert(perfis_pin_snapshot_confirmado() && perfis_acao(0) == PERFIL_ACAO_ENTRAR);
  assert(perfis_acao(1) == PERFIL_ACAO_PIN && !perfis_entrada_autorizada(1, 0));
  if (continuar) {
    snprintf(martian.imdb, sizeof martian.imdb, "%s", "tt3659388");
    snprintf(martian.tipo, sizeof martian.tipo, "%s", "movie");
    snprintf(martian.titulo, sizeof martian.titulo, "%s", "The Martian");
    snprintf(martian.poster, sizeof martian.poster, "%s", arteMartian);
    snprintf(martian.backdrop, sizeof martian.backdrop, "%s", arteMartian);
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
  assert(sd == digitos);
  if (camada == PIN) assert(st == tecla);
  if (previa >= -1) assert(sp == previa);
}

static void conferirCinema(int esperado) {
  int previa;
  float op;
  perfilsel_teste_p8_estado(NULL, NULL, &previa, &op, NULL, NULL, NULL);
  assert(previa == esperado && (esperado < 0 ? op == 0.0f : op > 0.99f));
}

static void seletor(void) {
  semear(0, 1, 1);
  quadro(179);
  conferirCinema(-1);
  seletorFoco(0, FILEIRA, 0, -1, 0);
  quadro(1);
  seletorFoco(0, FILEIRA, 0, 0, 0);
  tecla(SDLK_LEFT);
  seletorFoco(0, FILEIRA, 0, 0, 0);
  salvar("perfis-foco-perfil", "perfil Henrique");
  conferirCinema(0);
  mover(SDLK_RIGHT, 2);
  seletorFoco(2, FILEIRA, 0, 0, 0);
  salvar("perfis-foco-add", "Add profile");
  conferirCinema(-1);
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
  seletorFoco(0, CARGA, 0, -1, 0);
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

// Verifica o miolo dos quatro discos no FBO já estabilizado. Um glifo no
// lugar de um ponto cheio não cobre toda a amostra com a tinta do PIN.
static void mascaraPin(int preenchidos) {
  const unsigned char tinta[] = { GFX_TOK_BYTES(NV_C_GLASS_FG) };
  for (int i = 0; i < 4; i++) {
    unsigned char pixels[11 * 11][4];
    glReadPixels(909 + 34 * i - 5, SHOT_H - 1 - 430 - 5, 11, 11, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    assert(glGetError() == GL_NO_ERROR);
    for (int j = 0; j < 11 * 11; j++) {
      int distancia = 0;
      for (int c = 0; c < 3; c++) distancia += abs((int)pixels[j][c] - tinta[c]);
      if (i < preenchidos) assert(distancia <= 3);
      else assert(distancia > 30);
    }
  }
}

static void alvosPin(int verificando) {
  const PonteiroAlvo *alvos;
  ponteiro_desenhar();
  int n = ponteiro_teste_lista(&alvos);
  // Anteparo mais dez dígitos e Apagar. Durante a verificação só o anteparo.
  assert(n == (verificando ? 1 : 12));
  assert(!alvos[0].focar && !alvos[0].ativar);
  for (int i = 1; i < n; i++) {
    int tecla = i <= 9 ? i - 1 : i;
    assert(alvos[i].focar && alvos[i].a == tecla && alvos[i].b == 1);
    assert(alvos[i].w == 96 && alvos[i].h == 82);
    assert(alvos[i].y == 463 + (tecla / 3) * 94);
  }
}

static void testarPin(void) {
  semear(0, 0, 0);
  tecla(SDLK_RIGHT);
  ponteiro_teste_toque(1);
  teclaTpk("Return", 1, 5);
  alvosPin(0);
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
  mascaraPin(0);
  mover(SDLK_RETURN, 2);
  seletorFoco(1, PIN, 4, -1, 2);
  salvar("pin-2-digitos", "tecla 5 do PIN");
  mascaraPin(2);
  tecla(SDLK_ESCAPE);
  teclaTipo(SDLK_ESCAPE, 1);
  seletorFoco(1, PIN, 4, -1, 1);
  mover(SDLK_RETURN, 3);
  seletorFoco(1, PIN, -1, -1, 4);
  perfilsel_lote4_teste_pin(-1);
  quadro(16);
  seletorFoco(1, PIN, 4, -1, 0);
  salvar("pin-errado", "tecla 5 do PIN");
  mascaraPin(0);
  mover(SDLK_RETURN, 4);
  seletorFoco(1, PIN, -1, -1, 4);
  tecla(SDLK_LEFT);
  tecla(SDLK_7);
  tecla(SDLK_RETURN);
  seletorFoco(1, PIN, -1, -1, 4);
  salvar("pin-verificando", "nenhum (entrada bloqueada)");
  mascaraPin(4);
  alvosPin(1);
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
  mascaraPin(0);
  alvosPin(0);
  ponteiro_teste_toque(0);
  tecla(SDLK_ESCAPE);
  seletorFoco(1, FILEIRA, 0, -1, 0);
  assert(!perfilsel_concluido() && perfis_ativo() == 1);
  tecla(SDLK_RETURN);
  mover(SDLK_RETURN, 4);
  seletorFoco(1, PIN, -1, -1, 4);
  perfilsel_lote4_teste_pin(1);
  quadro(16);
  assert(perfilsel_concluido() && perfis_ativo() == 2);
  seletorFoco(1, FILEIRA, 0, -1, 0);
}

static void editorFoco(int camada, int foco) {
  assert(perfisedit_aberto() && perfisedit_teste_camada() == camada);
  assert(perfisedit_foco() == foco);
}

static void tecladoNome(const char *nome) {
  assert(teclado_aberto() && perfisedit_teste_tecla() == 0);
  assert(!strcmp(teclado_texto(), nome));
}

static void tecladoNomeTV(const char *nome) {
  assert(teclado_aberto() && perfisedit_teste_tecla() == -1);
  assert(teclado_teste_colunas() == 6 && teclado_teste_glifo() == 'a');
  assert(!strcmp(teclado_texto(), nome));
}

static void fimTecladoTV(void) {
  for (int ms = 0; teclado_aberto() && ms < NV_MOTION_EXIT_MS; ms += 16) quadro(16);
  assert(!teclado_aberto());
}

static void concluirNome(void) {
  assert(perfisedit_teste_tecla() == 0);
  mover(SDLK_DOWN, 3);
  assert(perfisedit_teste_tecla() == 30); // Espaço
  mover(SDLK_RIGHT, 3);
  assert(perfisedit_teste_tecla() == 33); // Pronto
  tecla(SDLK_RETURN);
  assert(!teclado_aberto());
  editorFoco(NOVO, 0);
}

static void gerenciar(void) {
  semear(0, 0, 0);
  teclado_teste_modos(0, 0, 1);
  perfisedit_teste_adiar(1);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
  editorFoco(NOVO, 1); // gYQ2X: o teclado do nome abre por cima do passo da cor.
  tecladoNomeTV("");
  salvar("perfil-criar-vazio", "tecla a do teclado");
  tecla(SDLK_ESCAPE); // Sem nome nao ha passo da cor: volta direto a fileira.
  fimTecladoTV();
  assert(!perfisedit_aberto() && !perfilsel_quer_sair());
  seletorFoco(2, FILEIRA, 0, -1, 0);
  tecla(SDLK_RETURN);
  tecladoNomeTV("");
  tecla(SDLK_RETURN);
  tecladoNomeTV("a");
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; i++) tecla(SDLK_DOWN);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
  fimTecladoTV();
  editorFoco(NOVO, 1); // P2Lp8: a primeira cor.
  tecla(SDLK_RIGHT);
  editorFoco(NOVO, 2);
  salvar("gerenciar-add-cor", "cor 2 (elevada, sem aro)");
  tecla(SDLK_ESCAPE); // Volta ao nome, com o rascunho.
  tecladoNomeTV("a");
  tecla(SDLK_ESCAPE);
  teclaTipo(SDLK_ESCAPE, 1);
  fimTecladoTV();
  assert(!perfisedit_aberto() && !perfilsel_quer_sair());
  seletorFoco(2, FILEIRA, 0, -1, 0);

  // BUG_0002: maiúsculas e espaço pelo controle, hífen e número via IME.
  // O editor do Fluxo07 mantém o teclado compacto em dez colunas.
  perfisedit_abrir(PERFISEDIT_ADICIONAR);
  editorFoco(NOVO, 0);
  tecla(SDLK_RETURN);
  tecladoNome("");
  mover(SDLK_DOWN, 3);
  mover(SDLK_RIGHT, 2);
  assert(perfisedit_teste_tecla() == 32);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 3);
  mover(SDLK_LEFT, 6);
  tecla(SDLK_RETURN);
  tecladoNome("A");
  tecla(SDLK_DOWN);
  mover(SDLK_RIGHT, 3);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "An"));
  mover(SDLK_LEFT, 3);
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  tecladoNome("Ana");
  mover(SDLK_DOWN, 3);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "Ana "));
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 2);
  mover(SDLK_LEFT, 4);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "Ana M"));
  mover(SDLK_LEFT, 2);
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  tecladoNome("Ana Ma");
  SDL_Event texto = { .type = SDL_TEXTINPUT };
  snprintf(texto.text.text, sizeof texto.text.text, "%s", "-2");
  app_evento(&texto);
  tecladoNome("Ana Ma-2");
  concluirNome();
  tecla(SDLK_RETURN);
  tecladoNome("Ana Ma-2");
  teclaTpk("XF86Back", 1, 5);
  assert(!teclado_aberto());
  editorFoco(NOVO, 0);
  teclaTpk("XF86Back", 0, 1);
  mover(SDLK_DOWN, 2);
  editorFoco(NOVO, 12);
  tecla(SDLK_DOWN);
  editorFoco(NOVO, 17); // Perfil infantil
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  editorFoco(NOVO, 18); // Adicionar
  // Sem sessão na fixture, a falha ocorre antes do envio. Back recupera o rascunho.
  assert(!sessao_logada() && !perfil_infantil(3));
  perfisedit_teste_adiar(0);
  tecla(SDLK_RETURN);
  editorFoco(ERRO, 18);
  assert(!perfil_infantil(3));
  tecla(SDLK_ESCAPE);
  editorFoco(NOVO, 18);
  mover(SDLK_UP, 4);
  editorFoco(NOVO, 0);
  tecla(SDLK_RETURN);
  tecladoNome("Ana Ma-2");
  tecla(SDLK_ESCAPE);
  editorFoco(NOVO, 0);

  // Depois do envio sem resposta, Back fecha e mantém a proteção até a sincronização.
  perfisedit_teste_adiar(1);
  mover(SDLK_DOWN, 4);
  editorFoco(NOVO, 18);
  tecla(SDLK_RETURN);
  editorFoco(SALVANDO, 18);
  perfisedit_teste_resultado(-1);
  quadro(16);
  editorFoco(ERRO, 18);
  tecla(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && !perfilsel_quer_sair());
  assert(perfil_infantil(3));
  seletorFoco(2, FILEIRA, 0, -1, 0);

  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editorFoco(LISTA, 0);
  salvar("gerenciar-lista", "linha Henrique");
  tecla(SDLK_DOWN);
  editorFoco(LISTA, 1);
  mover(SDLK_DOWN, 2);
  editorFoco(LISTA, 2);
  tecla(SDLK_RETURN);
  editorFoco(NOVO, 1);
  tecladoNomeTV("");
  tecla(SDLK_ESCAPE);
  fimTecladoTV();
  editorFoco(LISTA, 2);
  tecla(SDLK_UP);
  editorFoco(LISTA, 1);
  tecla(SDLK_RETURN);
  editorFoco(ACOES, 0);
  teclaTpk("XF86Back", 1, 5);
  editorFoco(LISTA, 1);
  teclaTpk("XF86Back", 0, 1);
  tecla(SDLK_RETURN);
  editorFoco(ACOES, 0);
  salvar("gerenciar-acoes", "linha Rename");
  tecla(SDLK_RETURN);
  tecladoNomeTV("Jose");
  salvar("perfil-editar", "tecla a do teclado");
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
  fimTecladoTV();
  editorFoco(ACOES, 0);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editorFoco(CORES, 0);
  mover(SDLK_RIGHT, 4);
  editorFoco(CORES, 4);
  salvar("gerenciar-cor", "cor 5 (elevada, sem aro)");
  mover(SDLK_DOWN, 2);
  editorFoco(CORES, 12);
  mover(SDLK_RIGHT, 5);
  editorFoco(CORES, 15);
  tecla(SDLK_UP);
  editorFoco(CORES, 7);
  tecla(SDLK_UP);
  editorFoco(CORES, 7);
  tecla(SDLK_ESCAPE);
  editorFoco(ACOES, 2);
  tecla(SDLK_DOWN);
  teclaTpk("KP_Enter", 1, 2);
  editorFoco(CONFIRMA, 0);
  teclaTpk("KP_Enter", 0, 1);
  assert(!strcmp(i18n("Cancelar"), "Cancel"));
  salvar("gerenciar-remover-confirmar", "Cancel"); // Chave do mapa de capturas do Fluxo 00.
  teclaTipo(SDLK_RETURN, 1);
  editorFoco(CONFIRMA, 0);
  teclaTpk("Return", 1, 2);
  editorFoco(ACOES, 3);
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
  perfisedit_abrir(PERFISEDIT_FLUXO00);
  assentar();
  assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
  perfisedit_fechar();
  perfisedit_abrir(0);
  editorFoco(LISTA, 0);
  tecla(SDLK_RETURN); // A grade é aberta. O painel sólido aparece nas ações.
  editorFoco(ACOES, 0);
  assentar();
  unsigned char pixel[4];
  const unsigned char esperado[] = { GFX_TOK_BYTES(NV_C_GLASS_SOLID) };
  glReadPixels(960, SHOT_H - 1 - 325, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  for (int i = 0; i < 3; i++) assert(abs((int)pixel[i] - esperado[i]) <= 1);
  // Também testa a grade e a paleta do Fluxo07.
  tecla(SDLK_ESCAPE);
  tecla(SDLK_DOWN);
  editorFoco(LISTA, 0);
  mover(SDLK_RIGHT, 2); // Só os dois perfis existentes estão na grade.
  editorFoco(LISTA, 1);
  tecla(SDLK_RETURN);
  mover(SDLK_DOWN, 2);
  tecla(SDLK_RETURN);
  editorFoco(CORES, 0);
  tecla(SDLK_DOWN);
  editorFoco(CORES, 4);
  mover(SDLK_DOWN, 2);
  editorFoco(CORES, 12);
  mover(SDLK_RIGHT, 5);
  editorFoco(CORES, 15);
  tecla(SDLK_UP);
  editorFoco(CORES, 11);
  perfisedit_fechar();
}

// NBC2F, G9dsK e ovTXN compartilham o mesmo glifo de 40 x 45 dentro do
// quadro 64 x 64. Uma tolerancia de um pixel cobre a filtragem da textura.
static void conferirMarcaTV(void) {
  unsigned char rgba[64 * 64 * 4];
  glReadPixels(64, SHOT_H - 52 - 64, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  assert(glGetError() == GL_NO_ERROR);
  int x0 = 64, y0 = 64, x1 = -1, y1 = -1;
  for (int i = 0; i < 64 * 64; i++) {
    const unsigned char *p = rgba + 4 * i;
    if (p[2] <= 170 || p[2] <= p[1] + 35 || p[2] <= p[0] + 55) continue;
    int x = i % 64, y = 63 - i / 64;
    if (x < x0) x0 = x;
    if (y < y0) y0 = y;
    if (x > x1) x1 = x;
    if (y > y1) y1 = y;
  }
  assert(abs(x0 - 13) <= 1 && abs(x1 - 52) <= 1);
  assert(abs(y0 - 10) <= 1 && abs(y1 - 53) <= 1);
}

// Mudar o fundo nao pode trocar a fila da TV nem expor a previa de um PIN.
// A faixa acima dos avatares nao inclui texto, logotipo ou relogio.
static void testarFundosTV(const char *dados) {
  enum { LARG = 1024, LINHAS = 4 };
  static unsigned char faixa[PS_FUNDO_PROJETOR + 1][LARG * LINHAS * 4];
  for (int cheio = 0; cheio <= 1; ++cheio) {
    for (int modo = PS_FUNDO_FILMES; modo <= PS_FUNDO_PROJETOR; ++modo) {
      char config[384];
      snprintf(config, sizeof config, "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"
               "vidroLocal 0\nvidroFoscoLocal 1\nperfilFundoLocal %d\npsContinuarLocal 0\npsTamanhoLocal 1\n", modo);
      assert(dados_gravar("ajustes.txt", config));
      ajustes_dir(dados);
      ajustes_teste_tema(-1, 1);
      assert(ajustes_ps_fundo() == modo);
      semear(cheio, 1, 1);
      assert(perfilsel_teste_p8_ativo() == cheio);
      assentar();
      conferirCinema(0);
      if (modo == PS_FUNDO_LISTRAS) conferirMarcaTV();
      glReadPixels((SHOT_W - LARG) / 2, SHOT_H - 280, LARG, LINHAS, GL_RGBA, GL_UNSIGNED_BYTE, faixa[modo]);
      assert(glGetError() == GL_NO_ERROR);
      for (int ant = PS_FUNDO_FILMES; ant < modo; ++ant)
        assert(memcmp(faixa[ant], faixa[modo], sizeof faixa[modo]) != 0);
      tecla(SDLK_RIGHT);
      for (int i = 0; i < 30; ++i) quadro(16);
      seletorFoco(1, FILEIRA, 0, -1, 0);
      conferirCinema(-1);
      tecla(SDLK_RETURN);
      for (int i = 0; i < 40; ++i) quadro(16);
      seletorFoco(1, PIN, 4, -1, 0);
      if (modo == PS_FUNDO_FILMES)
        assert(!gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
      tecla(SDLK_ESCAPE);
      seletorFoco(1, FILEIRA, 0, -1, 0);
    }
  }
  puts("fundos TV: cinco estilos distintos nas filas com Adicionar e 8/8, previa e PIN preservados");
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
  ajustes_dir(dados);
  assert(ajustes_ps_fundo() == 1);
  assert(dados_gravar("ajustes.txt", "perfilFundoLocal 4\n"));
  ajustes_dir(dados);
  assert(ajustes_ps_fundo() == 4);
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
  testarFundosTV(dados);
  puts("fluxo00_lote4_shot: ok (seletor, PIN, gerenciamento e Back por camada)");
  login_soltar();
  fluxo00_shot_encerrar(shot);
  return 0;
}
