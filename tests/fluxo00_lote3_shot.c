// Fluxo 00, Lote 3: as 21 pranchas do Começar [spec] em 1920x1080, en, pelo
// desenho C de producao (comecar_desenhar) num FBO. A tela e dirigida pelo
// caminho real (comecar_abrir + comecar_evento); o que nao tem servidor aqui
// (importacao, trackers, catalogo, PIN) entra por comecar_teste_estado e
// importarfluxo_teste. Confere tambem as regras do Lote 3: Back no passo 1
// fecha sem gravar, Back cancela a importacao, segurar Back nao pula, foco
// sem volta e OK segurado nao avanca duas vezes.
#include "ajustes.h"
#include "app.h"
#include "celbotao.h"
#include "comecar.h"
#include "comecarregra.h"
#include "avatar_store.h"
#include "perfis.h"
#include "dados.h"
#include "gfx.h"
#include "gl_compat.h"
#include "idioma.h"
#include "importarfluxo.h"
#include "login.h"
#include "logoapp.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "sistexto.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LARGURA = 1920, ALTURA = 1080 };
enum { F_NOME = 0, F_INFANTIL = 7, F_STREMIO = 0, F_AIO = 1, F_CONTAS = 4, F_TRAKT = 0, F_SIMKL = 1,
       F_VOLTAR = 100, F_PRINC = 101, F_PULAR = 103 };
static GLuint fbo;
static Uint32 relogio = 1000;
static const char *saida;
static ComecarTeste estado;
void teclado_teste_sistema(const char *t);   // teclado.c (uso de teste)

static void quadro(void) {
  relogio += 16;
  comecar_atualizar(1.0f / 60.0f, relogio);
  celb_atualizar(1.0f / 60.0f);   // a mola do cartao do celular (app.c a chama todo quadro)
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  ponteiro_quadro(relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, LARGURA, ALTURA);
  glClear(GL_COLOR_BUFFER_BIT);
  comecar_desenhar(relogio);
}

static void eventoTecla(SDL_Keycode codigo, Uint32 tipo, int repeat) {
  SDL_Event evento;
  memset(&evento, 0, sizeof evento);
  evento.type = tipo;
  evento.key.repeat = (Uint8)repeat;
  evento.key.keysym.sym = codigo;
  evento.key.keysym.scancode = SDL_GetScancodeFromKey(codigo);   // a tecla fisica (okgesto.h)
  app_evento(&evento);   // o despacho de producao: gesto, celb, Comecar
}

static void tecla(SDL_Keycode codigo) {
  eventoTecla(codigo, SDL_KEYDOWN, 0);
  eventoTecla(codigo, SDL_KEYUP, 0);
  quadro();
}
static void mover(SDL_Keycode seta, int quantos) { for (int i = 0; i < quantos; i++) tecla(seta); }
// Back sai do debounce de 250 ms antes da proxima descida.
static void voltar(void) { SDL_Delay(300); tecla(SDLK_ESCAPE); }
static void aplicar(void) { comecar_teste_estado(&estado); }

static void salvar(const char *nome, const char *foco) {
  int pendente = 1;
  for (int i = 0; i < 60; i++) { quadro(); SDL_Delay(2); }
  for (int k = 0; pendente && k < 600; k++) {
    quadro();
    SDL_Delay(2);
    tex_bombear(8);
    tex_estatisticas(NULL, &pendente, NULL, NULL, NULL);
  }
  assert(ajustes_idioma() == 1 && !strcmp(i18n("Pular tudo"), "Skip all"));
  char caminho[1024];
  int len = snprintf(caminho, sizeof caminho, "%s/after-%s.png", saida, nome);
  assert(len > 0 && len < (int)sizeof caminho);
  unsigned char *pixels = malloc(LARGURA * ALTURA * 4u);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, LARGURA, ALTURA, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pixels && s);
  glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < ALTURA; y++)
    memcpy((char *)s->pixels + y * s->pitch, pixels + (ALTURA - 1 - y) * LARGURA * 4u, LARGURA * 4u);
  assert(IMG_SavePNG(s, caminho) == 0);
  SDL_FreeSurface(s);
  free(pixels);
  printf("estado=%s locale=en foco=\"%s\"\n", nome, foco);
}

// A superfície focada da TV usa os dois extremos do degradê do Pencil.
// Amostras do lado esquerdo evitam ícones, cursor e texto.
static void campoFocado(int x, int y, int h) {
  const unsigned char topo[] = { GFX_TOK_BYTES(NV_C_FLOW00_FOCUS_A) };
  const unsigned char base[] = { GFX_TOK_BYTES(NV_C_FLOW00_FOCUS_B) };
  unsigned char acima[4], abaixo[4];
  glReadPixels(x, ALTURA - 1 - (y - h / 4), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, acima);
  glReadPixels(x, ALTURA - 1 - (y + h / 4), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, abaixo);
  assert(glGetError() == GL_NO_ERROR);
  for (int i = 0; i < 3; i++) {
    assert(acima[i] > abaixo[i] + 12);
    assert(acima[i] <= topo[i] + 2 && abaixo[i] + 2 >= base[i]);
  }
}

static int gravado(void) {
  char *s = dados_ler(COMECAR_ARQ);
  int r = s && s[0];
  free(s);
  return r;
}

// Teclado da TV aberto pelo Começar: entrega o texto como o celular entrega,
// leva o foco a Pronto so com o D-pad e confirma.
static void digitar(const char *txt) {
  assert(teclado_aberto());
  teclado_teste_modos(0, 0, 0);
  teclado_teste_sistema(txt);
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; i++) tecla(SDLK_DOWN);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  // Pronto confirma o nome no fim do fade, nao no mesmo quadro do OK.
  for (int ms = 0; teclado_aberto() && ms < NV_MOTION_EXIT_MS; ms += 16) quadro();
  assert(!teclado_aberto());
  quadro();
}

static void regras(void) {
  // Back no passo 1 fecha sem gravar nada (nao e o Pular tudo).
  comecar_abrir();
  quadro();
  assert(comecar_passo() == 0 && comecar_foco() == F_NOME);
  tecla(SDLK_ESCAPE);
  assert(!comecar_aberto() && !gravado());
  // Foco sem volta: esquerda no campo e cima no campo nao saem do lugar.
  comecar_abrir();
  quadro();
  tecla(SDLK_UP);
  assert(comecar_foco() == F_NOME);
  tecla(SDLK_DOWN);
  mover(SDLK_LEFT, 8);
  assert(comecar_foco() == 1);   // primeira cor: sem vizinho a esquerda, fica
  tecla(SDLK_UP);
  assert(comecar_foco() == F_NOME);
  // O botao Back do rodape faz o mesmo que a tecla.
  mover(SDLK_DOWN, 4);
  assert(comecar_foco() == F_PRINC || comecar_foco() == F_VOLTAR);
  tecla(SDLK_LEFT);
  assert(comecar_foco() == F_VOLTAR);
  tecla(SDLK_LEFT);
  assert(comecar_foco() == F_VOLTAR);
  tecla(SDLK_RETURN);
  assert(!comecar_aberto() && !gravado());
  // Passo 2: Back com importacao esperando cancela e fica; o seguinte volta.
  comecar_abrir();
  comecar_teste_nome("Alex");
  quadro();
  mover(SDLK_DOWN, 4);
  assert(comecar_foco() == F_PRINC);
  tecla(SDLK_RETURN);
  assert(comecar_passo() == 1 && comecar_foco() == F_CONTAS);
  tecla(SDLK_RETURN);   // "Suas contas": as tres de sempre, um passo adiante
  assert(comecar_foco() == F_STREMIO);
  importarfluxo_teste(IMPF_STREMIO, IMPF_ESPERA, "K7QX2M", "link.stremio.com", 0, 0);
  voltar();
  assert(comecar_passo() == 1 && importarfluxo_estado() == IMPF_PARADO);
  SDL_Delay(300);
  tecla(SDLK_ESCAPE);   // da subtela para as quatro linhas
  assert(comecar_passo() == 1 && comecar_foco() == F_CONTAS);
  // Segurar Back (repeticao, ou a rajada LG sem keyup) volta um passo so.
  SDL_Delay(300);
  eventoTecla(SDLK_ESCAPE, SDL_KEYDOWN, 0);
  for (int i = 0; i < 8; i++) { eventoTecla(SDLK_ESCAPE, SDL_KEYDOWN, 1); SDL_Delay(100); }
  for (int i = 0; i < 4; i++) { eventoTecla(SDLK_ESCAPE, SDL_KEYDOWN, 0); SDL_Delay(100); }
  eventoTecla(SDLK_ESCAPE, SDL_KEYUP, 0);
  quadro();
  assert(comecar_aberto() && comecar_passo() == 0 && !gravado());
  // OK segurado: repeticao e segunda descida sem soltar nao avancam de novo.
  eventoTecla(SDLK_RETURN, SDL_KEYDOWN, 0);
  eventoTecla(SDLK_RETURN, SDL_KEYDOWN, 1);
  eventoTecla(SDLK_RETURN, SDL_KEYDOWN, 0);
  quadro();
  assert(comecar_passo() == 1);
  eventoTecla(SDLK_RETURN, SDL_KEYUP, 0);
  // Pular tudo grava.
  mover(SDLK_DOWN, 4);
  mover(SDLK_RIGHT, 3);
  assert(comecar_foco() == F_PULAR);
  tecla(SDLK_RETURN);
  assert(!comecar_aberto() && gravado());
  dados_gravar(COMECAR_ARQ, "");
  comecar_teste_esquecer();
  puts("regras: ok");
}

// Varredura D-pad por passo: de cada item, cada seta cai num item do passo;
// todo item sai por alguma seta e e alcancado a partir do foco inicial.
static void seta(SDL_Keycode codigo) {
  eventoTecla(codigo, SDL_KEYDOWN, 0);
  eventoTecla(codigo, SDL_KEYUP, 0);
}
static int indice(const int *ids, int n, int id) {
  for (int i = 0; i < n; i++) if (ids[i] == id) return i;
  return -1;
}
static void varredura(void) {
  static const SDL_Keycode setas[] = {SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN};
  static const char *nomes[] = {"", "Alex", "Alex", "Alex", "Alex"};
  static const int passos[] = {0, 0, 1, 2, 3};
  for (int c = 0; c < 5; c++) {
    int ids[32], n, alcancado[32] = {0}, fila[32], ini = 0, fim = 0;
    comecar_abrir();
    comecar_teste_nome(nomes[c]);
    comecar_teste_ir(passos[c], -1);
    quadro();
    n = comecar_teste_itens(ids, 32);
    assert(n > 1 && indice(ids, n, comecar_foco()) >= 0);
    fila[fim++] = indice(ids, n, comecar_foco());
    alcancado[fila[0]] = 1;
    while (ini < fim) {
      int de = fila[ini++], saiu = 0;
      for (int s = 0; s < 4; s++) {
        int para;
        comecar_teste_ir(passos[c], ids[de]);
        seta(setas[s]);
        para = indice(ids, n, comecar_foco());
        assert(comecar_aberto() && comecar_passo() == passos[c] && para >= 0);
        if (para != de) saiu = 1;
        if (!alcancado[para]) { alcancado[para] = 1; fila[fim++] = para; }
      }
      if (!saiu) fprintf(stderr, "varredura: passo %d item %d sem saida\n", passos[c] + 1, ids[de]);
      assert(saiu);
    }
    for (int i = 0; i < n; i++) {
      if (!alcancado[i]) fprintf(stderr, "varredura: passo %d item %d inalcancavel\n", passos[c] + 1, ids[i]);
      assert(alcancado[i]);
    }
    comecar_teste_esquecer();
  }
  puts("varredura: ok");
}

static void passo1(void) {
  comecar_teste_nome("");
  comecar_abrir();
  aplicar();
  quadro();
  assert(comecar_foco() == F_NOME);
  salvar("comecar-1-perfil", "Name field");
  campoFocado(136, 434, 84);

  mover(SDLK_DOWN, 2);
  assert(comecar_foco() == F_INFANTIL);
  tecla(SDLK_RETURN);   // liga o perfil infantil (a copia do estado injetado)
  salvar("comecar-1-kids", "Kids profile");
  campoFocado(136, 672, 104);

  estado.infantil = 0;
  estado.infantilTravado = 1;
  aplicar();
  tecla(SDLK_RETURN);   // travado por PIN: OK nao troca
  salvar("comecar-1-kids-pin", "Kids profile (bloqueado)");
  estado.infantilTravado = 0;
  aplicar();

  mover(SDLK_UP, 2);
  assert(comecar_foco() == F_NOME);
  teclado_teste_modos(1, 1, 1);
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && teclado_teste_glifo() == '0');
  salvar("comecar-1-teclado-nome", "tecla 0 do teclado (campo Name ativo)");
  digitar("Alex");
  assert(comecar_foco() == F_PRINC);
  salvar("comecar-1-nome-preenchido", "Continue");
}

static void passo2(void) {
  tecla(SDLK_RETURN);
  assert(comecar_passo() == 1 && comecar_foco() == F_CONTAS);
  tecla(SDLK_RETURN);
  assert(comecar_foco() == F_STREMIO);
  salvar("comecar-2-trazer", "Stremio account");
  campoFocado(136, 444, 104);

  mover(SDLK_DOWN, 4);
  assert(comecar_foco() == F_PRINC);
  salvar("comecar-2-rodape", "Skip this step");
  mover(SDLK_UP, 4);
  assert(comecar_foco() == F_STREMIO);

  importarfluxo_teste(IMPF_STREMIO, IMPF_ESPERA, "K7QX2M", "link.stremio.com", 0, 0);
  salvar("comecar-2-stremio-aguardando", "Stremio account");
  importarfluxo_teste(IMPF_STREMIO, IMPF_TRABALHA, "", "", 0, 0);
  salvar("comecar-2-stremio-importando", "Stremio account");
  importarfluxo_teste(IMPF_STREMIO, IMPF_OK, "", "", 6, 12);
  salvar("comecar-2-stremio-sucesso", "Stremio account");
  importarfluxo_teste(IMPF_STREMIO, IMPF_ERRO, "", "", 0, 0);
  salvar("comecar-2-stremio-erro", "Stremio account");

  tecla(SDLK_DOWN);
  assert(comecar_foco() == F_AIO);
  // m9mWo pelo caminho real: OK na AIO abre o servidor local do celular e o
  // QR hospedado (celb embutido). Sem rede no ambiente o celb recusa; ai o
  // painel sai pelo gancho e o log registra a limitacao.
  tecla(SDLK_RETURN);
  if (importarfluxo_estado() == IMPF_ESPERA && celb_embutido(CELB_IMPORTAR)) puts("aio: celb real (servidor local do celular)");
  else {
    puts("aio: celb indisponivel neste ambiente; painel pelo gancho, sem QR");
    importarfluxo_teste(IMPF_AIOM, IMPF_ESPERA, "", "", 0, 0);
  }
  salvar("comecar-2-aio-aguardando", "AIOManager");
  importarfluxo_teste(IMPF_AIOM, IMPF_OK, "", "", 6, 0);
  salvar("comecar-2-aio-sucesso", "AIOManager");
  importarfluxo_teste(IMPF_AIOM, IMPF_ERRO, "", "", 0, 0);
  salvar("comecar-2-aio-erro", "AIOManager");
  importarfluxo_teste(IMPF_NENHUM, IMPF_PARADO, "", "", 0, 0);
}

static void passo3(void) {
  mover(SDLK_DOWN, 3);
  assert(comecar_foco() == F_PRINC);
  tecla(SDLK_RETURN);
  assert(comecar_passo() == 2 && comecar_foco() == F_PRINC);
  salvar("comecar-3-acompanhar", "Continue");

  mover(SDLK_UP, 2);
  assert(comecar_foco() == F_TRAKT);
  salvar("comecar-3-trakt-foco", "Tracker Trakt");
  campoFocado(136, 550, 300);
  estado.traEstado = TRA_PEDINDO;
  aplicar();
  salvar("comecar-3-trakt-codigo", "Tracker Trakt");
  estado.traEstado = TRA_AGUARDANDO;
  estado.traCodigo = "K7QX2M";
  estado.traUrl = "https://trakt.tv/activate";
  aplicar();
  salvar("comecar-3-trakt-esperando", "Tracker Trakt");
  // m3fP0w: Trakt ja ligado (check + On, chip "OK importa de novo agora") e
  // o Simkl com erro, os dois acesos.
  estado.traEstado = TRA_PARADO;
  estado.traktLigado = 1;
  estado.smkEstado = SMK_ERRO;
  aplicar();
  tecla(SDLK_RIGHT);
  assert(comecar_foco() == F_SIMKL);
  salvar("comecar-3-simkl-erro", "Tracker Simkl");
  estado.smkEstado = SMK_PARADO;
  estado.traktLigado = 0;
  aplicar();
}

static void passo4(void) {
  mover(SDLK_DOWN, 2);
  assert(comecar_foco() == F_PRINC);
  tecla(SDLK_RETURN);
  assert(comecar_passo() == 3 && comecar_foco() == F_PRINC);
  estado = (ComecarTeste){ .traktLigado = 1, .addons = 6, .colecoes = 3, .salvos = 12, .vistos = 4,
                           .pularAbertura = 1, .miniN = 3,
                           .mini = { { "The Martian", "design/universo-2026/assets/01.jpg", 0, 0, 86 },
                                     { "Interstellar", "design/universo-2026/assets/02.jpg", 0, 0, 40 },
                                     { "Dune", "design/universo-2026/assets/04.jpg", 0, 0, 12 } } };
  aplicar();
  salvar("comecar-4-pronto-dados", "Go to Home");
  // Sem nome (so pelo gancho: Continuar sem nome abre o teclado) e sem dados.
  estado = (ComecarTeste){ .pularAbertura = 1 };
  aplicar();
  comecar_teste_nome("");
  salvar("comecar-4-pronto-vazio", "Go to Home");
  // Back no passo 4 revisa o passo anterior; o foco volta para onde estava.
  voltar();
  assert(comecar_passo() == 2);
  assert(!gravado());
}

static void verificarAvatar(void) {
  const int perfil = perfis_ativo();
  NvLook original = avatar_kit_exemplo(7), salvo;
  avatar_store_definir_conta_teste("fluxo00-comecar");
  assert(avatar_store_salvar(perfil, original) == 0);
  for (int caso = 0; caso < 4; caso++) {
    comecar_teste_esquecer();
    comecar_abrir();
    comecar_teste_ir(0, 3); // terceiro rosto
    for (int i = 0; i < COMECAR_CORES; i++) quadro();
    tecla(SDLK_RETURN);
    if (caso == 0) voltar();
    else {
      comecar_teste_ir(3, caso == 1 ? F_PULAR : F_PRINC);
      if (caso == 2) perfis_invalidar_sessao();
      if (caso == 3) perfis_invalidar_token(); // a mesma conta continua ativa
      tecla(SDLK_RETURN);
    }
    assert(!comecar_aberto());
    assert(avatar_store_carregar_receita(perfil, &salvo));
    NvLook esperado = caso == 3 ? avatar_kit_exemplo(2) : original;
    assert(salvo.skin == esperado.skin && salvo.cut == esperado.cut && salvo.hair == esperado.hair);
    assert(salvo.gear == esperado.gear && salvo.accent == esperado.accent && salvo.face == esperado.face);
  }
  avatar_store_definir_conta_teste(NULL);
  puts("avatar: Back, pular, troca de conta e conclusão com a mesma identidade ok");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  dados_iniciar(dir);
  assert(dados_gravar("ajustes.txt", "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\nvidroLocal 1\ntecladoAndroidLocal 0\n"));
  ajustes_dir(dir);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *janela = SDL_CreateWindow("fluxo00-lote3-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  SDL_GLContext contexto = SDL_GL_CreateContext(janela);
  assert(contexto);
  GLuint textura;
  glGenTextures(1, &textura);
  glBindTexture(GL_TEXTURE_2D, textura);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LARGURA, ALTURA, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textura, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_tex_esquecer(0);
  char pastaArte[4096];
  const char *arte = realpath("deploy/app/art", pastaArte) ? pastaArte : "deploy/app/art";
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  login_recursos(arte);
  avatar_kit_dir(arte);
  st_teste_ligar(0);

  float antes[3], depois[3];
  ajustes_acento(&antes[0], &antes[1], &antes[2]);
  regras();
  varredura();
  passo1();
  passo2();
  passo3();
  passo4();
  verificarAvatar();
  ajustes_acento(&depois[0], &depois[1], &depois[2]);
  assert(!memcmp(antes, depois, sizeof antes));
  assert(ajustes_acento_entrada(0) == 0);
  puts("fluxo00_lote3_shot: ok");
  login_soltar();
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(contexto);
  SDL_DestroyWindow(janela);
  IMG_Quit();
  SDL_Quit();
  return 0;
}
