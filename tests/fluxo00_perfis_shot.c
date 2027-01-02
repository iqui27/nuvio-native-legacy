// CAPTURAS DO SELETOR, DO PIN E DO MODAL DE GERENCIAR (Fluxo 00, pranchas de
// 22/12): os mesmos dados da prancha (Henrique, Jose com PIN, 8 perfis, The
// Martian a 40%), cada estado alcancado pelas TECLAS. As fotos vem de
// NUVIO_PERFIS_FIX (memojis e arte das pranchas, fora do repositorio).
//
//   NUVIO_PERFIS_FIX=dir SOLIDO=0|1 REDUZIDO=0|1 FUNDO=0..4 <bin> <pasta>
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "app.h"
#include "catalogo.h"
#include "dados.h"
#include "idioma.h"
#include "login.h"
#include "logoapp.h"
#include "perfilcont.h"
#include "perfilsel.h"
#include "perfis.h"
#include "perfisedit.h"
#include "progresso.h"
#include "sync.h"
#include "teclado.h"

extern void perfis_teste_definir(const char *const *, const int *, int, int);
extern void ajustes_teste_tema(int tema, int vidro);

static Fluxo00Shot shot;
static const char *saida, *fix;
static Uint32 agora = 1000;

static void quadro(unsigned ms) {
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  perfilsel_atualizar(ms / 1000.0f, agora);
  perfilsel_desenhar(agora);
}
static void assentar(int n) { while (n-- > 0) { quadro(16); SDL_Delay(3); } }
static void tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  app_evento(&e);
  e.type = SDL_KEYUP;
  app_evento(&e);
  quadro(16);
}
static void mover(SDL_Keycode k, int n) { while (n-- > 0) tecla(k); }
static void png(const char *id) {
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/%s.png", saida, id);
  fluxo00_shot_png(shot, caminho);
  printf("captura %s\n", id);
}
// 3,7 s de cena em passos de 33 ms, o quadro de TV.
static void salvar(const char *id) { for (int i = 0; i < 112; i++) { quadro(33); SDL_Delay(1); } png(id); }

static void semear(int cheio) {
  static const char *nomes[] = { "Henrique", "Jose", "Profile 3", "Profile 4",
                                 "Profile 5", "Profile 6", "Profile 7", "Profile 8" };
  const int pins[CONTA_PERFIL_MAX] = { 0, 1 };
  static CatItem m;
  int n = cheio ? CONTA_PERFIL_MAX : 2;
  char perfis[2048];
  size_t u = 0;
  for (int i = 0; i < n; i++)
    u += (size_t)snprintf(perfis + u, sizeof perfis - u, "%d\t%d\t%d\t0\t#1E88E5\t%s\t\t\t0\n",
                          i + 1, pins[i], i == 0, nomes[i]);
  perfis_esquecer(); perfilcont_esquecer(); prog_invalidar();
  dados_apagar("progresso.txt");
  assert(dados_gravar("perfis.txt", perfis) && dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  perfis_teste_definir(nomes, pins, n, 1);
  for (int i = 0; i < perfis_n(); i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    snprintf(p->corHex, sizeof p->corHex, "%s", i ? "#1E88E5" : "#DE734A");
    if (cheio) snprintf(p->avatarUrl, sizeof p->avatarUrl, "%s/kit%d.png", fix, i);
    else snprintf(p->avatarUrl, sizeof p->avatarUrl, "%s/%s.png", fix, i ? "jose" : "henrique");
  }
  memset(&m, 0, sizeof m);
  snprintf(m.imdb, sizeof m.imdb, "tt3659388");
  snprintf(m.tipo, sizeof m.tipo, "movie");
  snprintf(m.titulo, sizeof m.titulo, "The Martian");
  snprintf(m.poster, sizeof m.poster, "%s/martian-hero.jpg", fix);
  snprintf(m.backdrop, sizeof m.backdrop, "%s/martian-hero.jpg", fix);
  snprintf(m.logo, sizeof m.logo, "%s/martian-logo.png", fix);
  cat_definir_tudo(&m, 1, NULL, 0);
  assert(prog_gravar_local("tt3659388", 0, 0, 3456, 8640, 1));
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  app_teste_escolha_perfil();
  quadro(16);
}

static void fila(void) {
  semear(0);
  salvar("mUd6N");
  tecla(SDLK_RIGHT);
  salvar("extra-foco-jose");
  tecla(SDLK_RIGHT);
  salvar("ylQ7X");
  tecla(SDLK_DOWN);
  salvar("IvWIU");
  semear(1);
  salvar("OPa2d");
  mover(SDLK_RIGHT, 7);
  salvar("extra-8-ultimo");
  perfis_esquecer();
  perfilsel_lote4_teste_rede(SYNC_RODANDO, 1);
  perfilsel_iniciar();
  salvar("vkMo5");
  perfilsel_lote4_teste_rede(SYNC_FALHOU, 1);
  salvar("shCWt");
  tecla(SDLK_RIGHT);
  salvar("extra-falha-login");
  semear(0);
  salvar("extra-antes-preparar");   // a cor do véu assenta antes de escolher
  tecla(SDLK_RETURN);
  perfilsel_preparar(1, agora);
  salvar("m3ENQ");
}

static void pin(void) {
  semear(0);
  assentar(230);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  salvar("s0UuQ");
  mover(SDLK_RETURN, 2);
  salvar("E5d2N");
  mover(SDLK_RETURN, 2);
  perfilsel_lote4_teste_pin(-1);
  salvar("DeagR");
  mover(SDLK_RETURN, 4);
  salvar("z94SKc");
  tecla(SDLK_ESCAPE);
  mover(SDLK_RETURN, 4);
  perfilsel_lote4_teste_pin(-2);
  salvar("X8ylkY");
  tecla(SDLK_ESCAPE);
}

static void digitar(const char *t) {
  SDL_Event e = { .type = SDL_TEXTINPUT };
  snprintf(e.text.text, sizeof e.text.text, "%s", t);
  app_evento(&e);
  quadro(16);
}
static void pronto(void) {
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; i++) tecla(SDLK_DOWN);
  mover(SDLK_RIGHT, 3);
  tecla(SDLK_RETURN);
}

static void gerenciar(void) {
  semear(0);
  assentar(230);
  perfisedit_teste_adiar(1);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  salvar("U6cIa");
  mover(SDLK_DOWN, 2);
  tecla(SDLK_RETURN);
  salvar("gYQ2X");
  digitar("Ana");
  pronto();
  assentar(60);
  mover(SDLK_RIGHT, 4);
  salvar("P2Lp8");
  tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  assentar(60);
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  salvar("JigtT");
  tecla(SDLK_RETURN);
  salvar("NKPqc");
  tecla(SDLK_ESCAPE);
  assentar(40);
  mover(SDLK_DOWN, 1);
  salvar("extra-acoes-avatar");
  mover(SDLK_DOWN, 1);
  tecla(SDLK_RETURN);
  mover(SDLK_RIGHT, 4);
  salvar("o0lLBj");
  tecla(SDLK_ESCAPE);
  tecla(SDLK_DOWN);
  salvar("extra-acoes-remover");
  tecla(SDLK_RETURN);
  salvar("yJnkq");
  tecla(SDLK_RIGHT);
  salvar("extra-remover-foco");
  tecla(SDLK_RETURN);
  salvar("m6ure");
  perfisedit_teste_resultado(-1);
  salvar("Yl6x2");
  tecla(SDLK_RETURN);
  tecla(SDLK_ESCAPE);
  salvar("extra-fechou");
  assert(!perfisedit_aberto());
  // Movimento: abrir e fechar o modal, quadro a quadro.
  tecla(SDLK_RETURN);
  for (int i = 0; i < 6; i++) { char n[32]; snprintf(n, sizeof n, "mov-abre-%d", i); png(n); assentar(3); }
  assentar(40);
  tecla(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) { char n[32]; snprintf(n, sizeof n, "mov-fecha-%d", i); png(n); assentar(3); }
}

// JgbU7 e F8gvx: a entrada dos 8 perfis (mola, titulo, 1 a 8, Gerenciar, Cinema)
// e a troca de foco em 420 ms, em instantes nomeados pelo milissegundo.
static void movimento(void) {
  static const int entrada[] = { 300, 700, 1300, 1800, 2000, 2200, 2500, 3300, 4200 };
  static const int foco[] = { 0, 60, 120, 240, 420 };
  char n[40];
  semear(1);
  // Aquece as texturas sem gastar a entrada: o relogio da cena so anda aqui.
  for (int i = 0; i < 40; i++) { quadro(0); SDL_Delay(20); }
  for (int i = 0, t = 0; i < (int)(sizeof entrada / sizeof *entrada); i++) {
    for (; t + 20 <= entrada[i]; t += 20) quadro(20);
    snprintf(n, sizeof n, "entrada-%04d", entrada[i]); png(n);
  }
  tecla(SDLK_RIGHT);
  for (int i = 0, t = 16; i < (int)(sizeof foco / sizeof *foco); i++) {
    for (; t + 20 <= foco[i]; t += 20) quadro(20);
    snprintf(n, sizeof n, "foco-%03d", foco[i]); png(n);
  }
  // A primeira seta conclui a entrada e ja move o foco.
  semear(1);
  for (int i = 0; i < 20; i++) quadro(20);
  tecla(SDLK_RIGHT);
  png("entrada-seta-0");
  for (int i = 0; i < 25; i++) quadro(20);
  png("entrada-seta-500");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  const char *dados = getenv("NUVIO_DADOS"), *f;
  int solido = (f = getenv("SOLIDO")) && *f == '1', fundo = (f = getenv("FUNDO")) ? atoi(f) : 1;
  int reduz = (f = getenv("REDUZIDO")) && *f == '1';
  fix = getenv("NUVIO_PERFIS_FIX");
  assert(dados && fix);
  dados_iniciar(dados);
  char config[384];
  snprintf(config, sizeof config, "idioma 1\nperformanceAutoVersaoLocal 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\nvidroLocal %d\n"
           "vidroFoscoLocal 1\nperfilFundoLocal %d\npsContinuarLocal 0\npsTamanhoLocal 1\nanimacoes %d\n",
           solido, fundo, reduz);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", config));
  ajustes_dir(dados);
  shot = fluxo00_shot_iniciar("fluxo00-perfis-shot");
  char pasta[4096];
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  logoapp_iniciar(pasta);
  login_recursos(pasta);
  ajustes_teste_tema(-1, !solido);
  printf("vidro=%d fundo=%d reduzidas=%d\n", ajustes_vidro(), ajustes_ps_fundo(), ajustes_animacoes_reduzidas());
  if ((f = getenv("MOVIMENTO")) && *f == '1') movimento();
  else { fila(); pin(); gerenciar(); }
  puts("fluxo00_perfis_shot: ok");
  login_soltar();
  fluxo00_shot_encerrar(shot);
  return 0;
}
