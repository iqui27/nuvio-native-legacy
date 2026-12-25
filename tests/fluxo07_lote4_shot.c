// Fluxo 07 · G-01 a G-13. Apenas fixtures locais, com o seletor de produção.
#include "fluxo00_shot_common.h"
#include "fluxo07_shot_texturas.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "idioma.h"
#include "login.h"
#include "logoapp.h"
#ifdef NV_SHOT_HOOKS
#include "juntosui.h"
#endif
#include "nv_tokens.h"
#include "perfilcont.h"
#include "perfilinfantil.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "progresso.h"
#include "sync.h"
#include "teclado.h"

extern void perfis_teste_definir(const char *const *, const int *, int, int);
extern int perfisedit_teste_tecla(void);
extern int perfilsel_lote4_teste_mural(int *raio);
static Fluxo00Shot shot;
static Uint32 agora = 1000;
static const char *saida;
static int vidro;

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

static void foco(int slot, int camada, int teclaPin, int digitos) {
  int pos, nivel, key, previa, n;
  perfilsel_lote4_teste_foco(&pos, &nivel, &key, &previa, &n);
  assert(pos == slot && nivel == camada && n == digitos);
  if (camada == 2) assert(key == teclaPin);
}

static void capturar(const char *nome, const char *chave) {
  char caminho[1024];
  enum { QUADROS = 44 };
  Uint32 inicio = agora;
  int raio = 0, prontas = 0, muralPronto = 0, completos = 0;
  // As 36 capas não garantem os ícones de erro do PIN e de cor salva.
  // Depois da animação, repetir só o desenho para preservar a pose.
  for (int i = 0; i < 200; i++) {
    if (i < QUADROS) passo(32);
    else fluxo00_shot_quadro(shot, agora);
    if (i >= QUADROS - 10) {
      int antes = txt_pendentes;
      perfilsel_desenhar(agora);
      prontas = perfilsel_lote4_teste_mural(&raio);
      muralPronto = i + 1 >= QUADROS && prontas == 36 && raio == (vidro ? NV_BLUR_SURFACE / 2 : 0);
      int pendentes = fluxo07_aguardar_texturas(nome);
      completos = !pendentes && txt_pendentes == antes ? completos + 1 : 0;
      if (muralPronto && completos >= 2) break;
    }
    SDL_Delay(4);
  }
  assert(agora - inicio == QUADROS * 32u);
  assert(muralPronto && completos >= 2);
  assert(!gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
  assert(ajustes_idioma() == 1 && ajustes_vidro() == vidro);
  char *ajustes = dados_ler("ajustes.txt");
  assert(ajustes && strstr(ajustes, "tamanhoUiLocal 0\n") && ajustes_tamanho_ui() == 1.0f);
  assert(strstr(ajustes, "escalaTextoLocal 2\n") && ajustes_escala_texto() == 1.0f);
  assert(strstr(ajustes, vidro ? "vidroLocal 0\n" : "vidroLocal 1\n"));
  assert(snprintf(caminho, sizeof caminho, "%s/ajustes-seletor.txt", saida) < (int)sizeof caminho);
  FILE *arquivo = fopen(caminho, "w");
  assert(arquivo && fputs(ajustes, arquivo) >= 0 && fclose(arquivo) == 0);
  free(ajustes);
  assert(snprintf(caminho, sizeof caminho, "%s/after-g-%s.png", saida, nome) < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  printf("G-%s locale=en foco=%s material=%s tamanhoUiLocal=0 UI=%.0f%% escalaTextoLocal=2 Texto=%.0f%% "
         "effectsLevel=%s blur=%dx%d raioAdicionalPx=%d capas=%d capturasModal=%d passadasModal=%d\n",
         nome, chave, vidro ? "vidro" : "solido", 100 * ajustes_tamanho_ui(), 100 * ajustes_escala_texto(),
         gfx_efeitos_minimos() ? "minimos" : gfx_efeitos_leves() ? "leves" : "completos",
         gfx_modal_blur_w, gfx_modal_blur_h, raio, prontas, gfx_modal_blur_capturas, gfx_modal_blur_passadas);
}

static void catalogo(void) {
  const char *dir = getenv("NV_F07_ARTE");
  assert(dir);
  static const char *const posters[] = {
    "severance", "dune-part-two", "the-bear", "oppenheimer", "interstellar", "arrival",
    "blade-runner-2049", "everything-everywhere-all-at-once", "past-lives", "andor", "the-batman",
    "pulp-fiction", "knives-out", "nope", "inglourious-basterds", "django-unchained",
    "once-upon-a-time-in-hollywood", "kill-bill-vol-1", "reservoir-dogs", "grand-budapest-hotel",
    "jojo-rabbit", "the-nice-guys", "barbie", "hot-fuzz", "shaun-of-the-dead", "palm-springs",
    "barbarian", "talk-to-me", "smile", "ferris-bueller", "free-guy", "game-night", "booksmart",
    "bridesmaids", "superbad", "zombieland"
  };
  static CatItem itens[36];
  for (int i = 0; i < 36; i++) {
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt%07d", i + 1);
    snprintf(itens[i].tipo, sizeof itens[i].tipo, "%s", i == 0 || i == 2 ? "series" : "movie");
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "%s", posters[i]);
    snprintf(itens[i].poster, sizeof itens[i].poster, "%s/%s-poster.jpg", dir, posters[i]);
    FILE *f = fopen(itens[i].poster, "rb");
    assert(f && fclose(f) == 0);
  }
  cat_definir_tudo(itens, 36, NULL, 0);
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
  assert(perfil_infantil_definir(4, 1));
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  perfilsel_iniciar();
  passo(16);
}

static void testarChaves(void) {
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  foco(1, 2, 4, 0);
  ContaPerfil *bruno = (ContaPerfil *)perfis_item(1);
  ContaPerfil *clara = (ContaPerfil *)perfis_item(2);
  ContaPerfil copia = *bruno;
  *bruno = *clara;
  *clara = copia;
  passo(16);
  foco(2, 2, 4, 0);
  tecla(SDLK_LEFT);
  for (int i = 0; i < 4; i++) tecla(SDLK_RETURN);
  perfilsel_lote4_teste_pin(-1);
  passo(16);
  foco(2, 2, 3, 0);
  for (int i = 0; i < 4; i++) tecla(SDLK_RETURN);
  tecla(SDLK_ESCAPE);
  perfilsel_lote4_teste_pin(1);
  passo(16);
  assert(!perfilsel_concluido());
  foco(2, 2, 3, 0);
  const char *restantes[] = {"Ana", "Clara", "Kids"};
  perfis_teste_definir(restantes, NULL, 3, 1);
  ((ContaPerfil *)perfis_item(1))->indice = 3;
  ((ContaPerfil *)perfis_item(2))->indice = 4;
  tecla(SDLK_RETURN);
  assert(!perfilsel_concluido());
  foco(2, 0, 0, 0);
  tecla(SDLK_RIGHT);
  foco(3, 0, 0, 0);
  perfis_teste_definir(restantes, NULL, 2, 1);
  passo(16);
  foco(2, 0, 0, 0);
  perfilsel_lote4_teste_rede(SYNC_PARADO, 1);
  tecla(SDLK_ESCAPE);
  assert(perfilsel_quer_sair() > 0);
  lista();
}

static void testarPin(void) {
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  foco(1, 2, 4, 0);
  tecla(SDLK_RETURN);
  perfis_invalidar_token();
  passo(16);
  foco(1, 2, 4, 1);
  tecla(SDLK_ESCAPE);
  foco(1, 2, 4, 0);
  for (int erro = 1; erro <= 2; erro++) {
    for (int i = 0; i < 4; i++) tecla(SDLK_RETURN);
    foco(1, 2, -1, 4);
    perfilsel_lote4_teste_pin(-erro);
    passo(16);
    foco(1, 2, 4, 0);
    capturar(erro == 1 ? "03-aHf0F" : "06-ss6S8", "pin:tecla-5");
  }
  tecla(SDLK_ESCAPE);
  foco(1, 0, 0, 0);
  perfilsel_preparar(1, agora);
  tecla(SDLK_RIGHT);
  foco(1, -1, 0, 0);
  capturar("07-pAerr", "sem alvo (preparando)");
}

static void editor(int camada, int posicao) {
  assert(perfisedit_aberto() && perfisedit_teste_camada() == camada);
  assert(perfisedit_foco() == posicao);
}

static void testarEditor(void) {
  enum { LISTA, ACOES, COR, CONFIRMAR, SALVANDO, NOVO = 6 };
  lista();
  teclado_teste_modos(0, 0, 1);
  perfisedit_teste_adiar(1);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editor(LISTA, 0);
  capturar("08-v9HrA", "gerenciar:ana");
  tecla(SDLK_RETURN);
  editor(ACOES, 0);
  capturar("09-aNhNb", "gerenciar:ana/renomear");
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && perfisedit_teste_tecla() == 0);
  assert(!strcmp(teclado_texto(), "Ana"));
  SDL_Event texto = { .type = SDL_TEXTINPUT };
  snprintf(texto.text.text, sizeof texto.text.text, "%s", " Clara");
  perfilsel_evento(&texto);
  assert(!strcmp(teclado_texto(), "Ana Clara"));
  capturar("10-PJc1u", "gerenciar:ana/nome:tecla-a");
  tecla(SDLK_RIGHT);
  assert(perfisedit_teste_tecla() == 1);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "Ana Clarab"));
  tecla(SDLK_BACKSPACE);
  assert(!strcmp(teclado_texto(), "Ana Clara"));
  for (int i = 0; i < 3; i++) tecla(SDLK_DOWN);
  assert(perfisedit_teste_tecla() == 30);
  tecla(SDLK_UP);
  assert(perfisedit_teste_tecla() == 21);
  tecla(SDLK_ESCAPE);
  for (int i = 0; i < 20; i++) passo(32);
  assert(!teclado_aberto());
  editor(ACOES, 0);
  // O campo dá acesso ao teclado completo e aos modos de entrada da TV.
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && perfisedit_teste_tecla() == 0);
  tecla(SDLK_UP);
  assert(teclado_aberto() && perfisedit_teste_tecla() == -1);
  assert(!strcmp(teclado_texto(), "Ana"));
  tecla(SDLK_ESCAPE);
  for (int i = 0; i < 20; i++) passo(32);
  assert(!teclado_aberto());
  editor(ACOES, 0);
  // G-11 tem a primeira cor salva e o foco sobre a quinta.
  ContaPerfil *ana = (ContaPerfil *)perfis_item(0);
  snprintf(ana->corHex, sizeof ana->corHex, "#%06X", NV_C_PROFILE_PICKER_1 >> 8);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  editor(COR, 4);
  capturar("11-oG9yD", "gerenciar:ana/cor:5");
  tecla(SDLK_ESCAPE);
  editor(ACOES, 2);
  snprintf(ana->corHex, sizeof ana->corHex, "%s", "#7C5CFF");
  tecla(SDLK_ESCAPE);
  editor(LISTA, 0);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editor(CONFIRMAR, 0);
  capturar("12-ELGEF", "gerenciar:clara/manter");
  tecla(SDLK_RETURN);
  editor(ACOES, 3);
  tecla(SDLK_ESCAPE);
  editor(LISTA, 2);
  tecla(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && perfis_n() == 4);
  foco(0, 1, 0, 0);
  tecla(SDLK_UP);
  for (int i = 0; i < 4; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  editor(NOVO, 0);
  capturar("13-rJiVv", "gerenciar:novo/nome");
  tecla(SDLK_ESCAPE);
  assert(!perfisedit_aberto());
  foco(4, 0, 0, 0);

  // Uma remoção confirmada leva a seleção ao próximo vizinho da mesma fileira.
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  editor(CONFIRMAR, 0);
  tecla(SDLK_RIGHT);
  editor(CONFIRMAR, 1);
  tecla(SDLK_RETURN);
  assert(perfisedit_teste_camada() == SALVANDO);
  const char *restantes[] = {"Ana", "Bruno", "Kids"};
  const int pins[] = {0, 1, 0};
  perfis_teste_definir(restantes, pins, 3, 1);
  ((ContaPerfil *)perfis_item(2))->indice = 4;
  perfisedit_teste_resultado(1);
  passo(16);
  editor(LISTA, 2);
  assert(perfis_item(perfisedit_foco())->indice == 4);
  tecla(SDLK_ESCAPE);
  foco(3, 1, 0, 0);
}

static void testarListaDoEditor(void) {
  lista();
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  editor(0, 1);
  for (int i = 0; i < 20; i++) passo(32);
  ContaPerfil *bruno = (ContaPerfil *)perfis_item(1);
  ContaPerfil *clara = (ContaPerfil *)perfis_item(2);
  ContaPerfil copia = *bruno;
  *bruno = *clara;
  *clara = copia;
  // A lista mudou entre a atualização e o desenho. OK ainda pertence ao Bruno.
  perfilsel_desenhar(agora);
  editor(0, 2);
  tecla(SDLK_RETURN);
  editor(1, 0);
  tecla(SDLK_ESCAPE);
  passo(16);
  editor(0, 2);
  assert(perfis_item(perfisedit_foco())->indice == 2);
  // O OK ainda é do Bruno. A publicação removeu Bruno desde o último quadro.
  const char *restantes[] = {"Ana", "Clara", "Kids"};
  perfis_teste_definir(restantes, NULL, 3, 1);
  ((ContaPerfil *)perfis_item(1))->indice = 3;
  ((ContaPerfil *)perfis_item(2))->indice = 4;
  tecla(SDLK_RETURN);
  editor(0, 2);
  tecla(SDLK_ESCAPE);
}

static void testarCriacao(int infantil) {
  enum { NOVO = 6, SALVANDO = 4, INFANTIL = 17, ADICIONAR = 18 };
  lista();
  assert(perfil_infantil_definir(5, !infantil));
  for (int i = 0; i < 4; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  editor(NOVO, 0);
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && perfisedit_teste_tecla() == 0);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "a"));
  for (int i = 0; i < 3; i++) tecla(SDLK_DOWN);
  for (int i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  assert(perfisedit_teste_tecla() == 33);
  tecla(SDLK_RETURN);
  editor(NOVO, 0);
  assert(!teclado_aberto());
  for (int i = 0; i < 3; i++) tecla(SDLK_DOWN);
  editor(NOVO, INFANTIL);
  if (infantil) tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  editor(NOVO, ADICIONAR);
  tecla(SDLK_RETURN);
  assert(perfisedit_teste_camada() == SALVANDO);
  const char *nomes[] = {"Ana", "Bruno", "Clara", "Kids", "a"};
  const int pins[] = {0, 1, 0, 0, 0};
  perfis_teste_definir(nomes, pins, 5, 1);
  ContaPerfil *novo = (ContaPerfil *)perfis_item(4);
  snprintf(novo->corHex, sizeof novo->corHex, "#%06X", NV_C_PROFILE_PICKER_4 >> 8);
  perfisedit_teste_resultado(1);
  passo(16);
  assert(!perfisedit_aberto() && perfil_infantil(5) == infantil);
}

static void tocarAcaoCarga(int login, int total) {
  const PonteiroAlvo *alvos;
  ponteiro_teste_toque(1);
  passo(16);
  perfilsel_desenhar(agora);
  ponteiro_desenhar();
  assert(ponteiro_teste_lista(&alvos) == total + 1);
  const PonteiroAlvo *acao = &alvos[total == 1 ? 1 : 1 + login];
  assert(acao->a == login && acao->focar && acao->ativar);
  acao->focar(acao->a, acao->b);
  foco(login, 3, 0, 0);
  acao->ativar(acao->a, acao->b);
  ponteiro_teste_toque(0);
}

static void testarCarga(void) {
  enum { ACOES_DA_CARGA = 3, TENTAR = 0, LOGIN = 1 };
  perfis_esquecer();
  perfilsel_lote4_teste_rede(SYNC_RODANDO, 1);
  perfilsel_iniciar();
  passo(16);
  passo(7999);
  foco(0, -1, 0, 0);
  SDL_Event voltar = { .type = SDL_KEYDOWN };
  voltar.key.keysym.sym = SDLK_ESCAPE;
  perfilsel_evento(&voltar);
  assert(!perfilsel_quer_sair());
  passo(1);
  foco(TENTAR, ACOES_DA_CARGA, 0, 0);
  perfilsel_evento(&voltar);
  assert(!perfilsel_quer_sair());
  foco(LOGIN, ACOES_DA_CARGA, 0, 0);
  perfilsel_evento(&voltar);
  assert(!perfilsel_quer_sair());
  tecla(SDLK_RETURN);
  assert(perfilsel_quer_sair() < 0);
  perfilsel_iniciar();
  passo(16);
  tecla(SDLK_RETURN);
  assert(!perfilsel_pediu_repetir());
  passo(8000);
  foco(TENTAR, ACOES_DA_CARGA, 0, 0);
  capturar("02-rwNIJ", "perfil:tentar");
  tecla(SDLK_RIGHT);
  foco(LOGIN, ACOES_DA_CARGA, 0, 0);
  tecla(SDLK_RETURN);
  assert(perfilsel_quer_sair() < 0);
  perfilsel_lote4_teste_rede(SYNC_FALHOU, 1);
  perfilsel_iniciar();
  foco(TENTAR, ACOES_DA_CARGA, 0, 0);
  capturar("04-SW5Vx", "perfil:tentar");
  tecla(SDLK_ESCAPE);
  assert(!perfilsel_quer_sair());
  foco(LOGIN, ACOES_DA_CARGA, 0, 0);
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  assert(perfilsel_pediu_repetir());
  perfilsel_lote4_teste_rede(SYNC_PARADO, 1);
  perfilsel_iniciar();
  tecla(SDLK_LEFT);
  foco(LOGIN, ACOES_DA_CARGA, 0, 0);
  capturar("05-in3FN", "perfil:login");
  tecla(SDLK_ESCAPE);
  assert(perfilsel_quer_sair() < 0 && !perfilsel_concluido());
  tecla(SDLK_RETURN);
  perfis_invalidar_sessao();
  assert(!perfilsel_quer_sair());
  tocarAcaoCarga(LOGIN, 1);
  assert(perfilsel_quer_sair() < 0);
  perfilsel_lote4_teste_rede(SYNC_FALHOU, 1);
  perfilsel_iniciar();
  tocarAcaoCarga(TENTAR, 2);
  assert(perfilsel_pediu_repetir() && !perfilsel_quer_sair());
  tocarAcaoCarga(LOGIN, 2);
  assert(perfilsel_quer_sair() < 0 && !perfilsel_pediu_repetir());
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  vidro = getenv("NV_F07_SOLIDO") == NULL;
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  char conf[512];
  snprintf(conf, sizeof conf, "idioma 1\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\ntamanhoUiLocal 0\nescalaTextoVersaoLocal 2\nescalaTextoLocal 2\n"
           "vidroLocal %d\nvidroFoscoLocal 1\nvidroQualidadeLocal 2\nperfilFundoLocal 0\npsContinuarLocal 0\npsTamanhoLocal 1\n", !vidro);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", conf));
  ajustes_dir(dados);
  shot = fluxo00_shot_iniciar("fluxo07-lote4");
  char pasta[4096];
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  logoapp_iniciar(pasta);
  login_recursos(pasta);
#ifdef NV_SHOT_HOOKS
  juntosui_shot_hora("20:14");
#endif
  catalogo();
  lista();
  // A primeira lista pede as 36 capas. Cada captura deve durar 44 quadros,
  // pois o ponto aceso de G-07 depende do relógio acumulado desde G-01.
  fluxo07_aguardar_texturas("mural");
  perfis_definir_ativo(4);
  assert(prog_gravar_local("tt0000003", 3, 4, 120, 600, 1));
  perfis_definir_ativo(1);
  assert(prog_gravar_local("tt0000001", 2, 5, 1320, 2700, 1));
  perfilsel_iniciar();
  foco(0, 0, 0, 0);
  capturar("01-mGU20", "perfil:ana");
  testarChaves();
  testarPin();
  testarCarga();
  testarEditor();
  testarListaDoEditor();
  testarCriacao(1);
  testarCriacao(0);
  fluxo00_shot_fechar(shot);
  return 0;
}
