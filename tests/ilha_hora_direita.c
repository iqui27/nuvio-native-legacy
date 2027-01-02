// NA TV A HORA E O ROSTO FECHAM A ILHA A DIREITA, e a informacao vem antes (dono,
// 31/12/2026). No app inteiro com GL: os cartoes, o medidor dentro e fora do
// player e o topo das folhas. A prova: os pixels da hora e do rosto sao os da
// capsula em repouso, no mesmo lugar.
//   bash tests/ilha_hora_direita.sh [pasta das capturas]
#define main fluxo01_main
#include "fluxo01_ilha_shot.c"
#undef main
#include "desempenho.h"
#include "idioma.h"

// Da vaga da hora ao fim do rosto (relogiocap.h), sem a borda de cima e de baixo.
#define ZX 1736
#define ZW 120
#define ZH 40
static unsigned char base[ZW * ZH * 4], agoraPx[ZW * ZH * 4];
static void ler(unsigned char *d) { glReadPixels(ZX, SHOT_H - (int)REL_YC - ZH / 2, ZW, ZH, GL_RGBA, GL_UNSIGNED_BYTE, d); }
static int claro(const unsigned char *p) { return p[0] + p[1] + p[2] > 540; }
static void conferir(const char *nome) {
  int tinta = 0, fora = 0;
  ler(agoraPx);
  for (int i = 0; i < ZW * ZH; i++) {
    int b = claro(base + i * 4), n = claro(agoraPx + i * 4);
    tinta += b; fora += b != n;
  }
  printf("%s: %d de %d fora do lugar\n", nome, fora, tinta);
  assert(tinta > 150 && fora * 10 < tinta);
}
static void amostrar(void) { for (int i = 0; i < 12; i++) desempenho_amostra(59.f, 18.f, 0, 42, 90.f, 0, 0, 0, 312.f); }

static int comRelogio;
static const PlrIlhaPedido *ped;
static void passoPlr(void) {
  agora += 16;
  glClearColor(.04f, .04f, .04f, 1.f);
  fluxo00_shot_quadro(shot, agora);
  { GLuint t = tex_obter(fundo);
    gfx_tex_aspect_atual = tex_aspecto(fundo);
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, 1);
    gfx_tex_aspect_atual = 0; }
  if (comRelogio) plrilha_relogio(1.f, 3600.0);
  if (ped) plrilha_pedir(ped);
  plrilha_desenhar(agora);
}
static void player(int forma, int vel, const PlrIlhaPedido *p, const char *png) {
  plrilha_shot_reset(); desempenho_teste_forma(forma); plrilha_velocidade(vel);
  comRelogio = 1; ped = p;
  for (int i = 0; i < 200; i++) passoPlr();
  capturar(png, "Player");
}
static void corpoVazio(GfxRect r, float a, void *u) { (void)r; (void)a; (void)u; }

int main(int argc, char **argv) {
  assert(argc == 2);
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argv[1]; motion = stderr;
  artes_iniciar();
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", "idioma 0\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\ncollapseSidebar 1\n"));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n2\t1\t0\t0\t#1E88E5\tJake\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo(); ajustes_dir(dados); layout_modo_definir(0);
  assert(layout_tv_ativo() && ajustes_idioma() == IDIOMA_PT);
  app_shot_sessao_pronta(); layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Hora a direita");
  gfx_escala_ui_definir(1.f); gfx_escala_txt_definir(1.f);
  gfx_icones_dir("deploy/app/art");
  assert(gfx_snap_iniciar(SHOT_W, SHOT_H)); assert(menu_iniciar());
  carregarArte(azul); carregarArte(clara);
  amostrar(); desempenho_teste_forma(DS_DESLIGADO);

  cena(azul); assentar(); ler(base); capturar("hora-0-repouso", "Ilha");

  static const char *const CART[ILHA_N_CARTOES] = {
    [ILHA_VIVO] = "hora-1-continuar", [ILHA_ESTREIA] = "hora-2-estreia", [ILHA_JUNTOS] = "hora-3-juntos"};
  for (int i = 0; i < ILHA_N_CARTOES; i++) if (CART[i]) {
    cena(azul); assentar();
    IlhaCartao c = cartao(i, 0);
    ilha_cartao(i, &c); assentar();
    capturar(CART[i], "Ilha"); conferir(CART[i]);
    if (i == ILHA_VIVO) {
      desempenho_teste_forma(DS_MINIMO); assentar();
      capturar("hora-4-continuar-medidor", "Ilha"); conferir("hora-4-continuar-medidor");
      desempenho_teste_forma(DS_DESLIGADO);
    }
    ilha_cartao(i, NULL);
  }
  static const char *const DS[] = {"", "hora-5-medidor-minimo", "hora-6-medidor-menor", "hora-7-medidor-grande"};
  for (int f = DS_MINIMO; f <= DS_GRANDE; f++) {
    cena(azul); assentar(); desempenho_teste_forma(f); assentar();
    capturar(DS[f], "Ilha"); conferir(DS[f]);
  }

  // A interface lenta: a palavra e as leituras mudam, a hora nao sai do lugar.
  static const char *const LENTA[] = {"", "medidor-lenta-minimo", "medidor-lenta-menor", "medidor-lenta-grande"};
  static const float PIOR[36] = {17,18,17,19,17,17,21,18,17,17,18,20,17,17,18,17,24,18,17,22,19,28,41,30,24,36,22,19,29,46,38,27,35,52,44,62};
  desempenho_amostra(38.f, 62.f, 7, 47, 96.f, 18, 12, 3, 184.f);
  desempenho_teste_serie(PIOR, 36);
  for (int f = DS_MINIMO; f <= DS_GRANDE; f++) {
    cena(azul); assentar(); desempenho_teste_forma(f); assentar();
    capturar(LENTA[f], "Ilha"); conferir(LENTA[f]);
  }
  cena(clara); assentar(); capturar("medidor-lenta-grande-clara", "Ilha");

  plrilha_shot_hora(__wrap_time(NULL)); fundo = azul;
  comRelogio = 1;
  player(DS_DESLIGADO, 150, NULL, "hora-8-player-repouso"); ler(base);
  player(DS_MINIMO, 150, NULL, "hora-9-player-minimo"); conferir("hora-9-player-minimo");
  player(DS_MENOR, 100, NULL, "hora-10-player-menor");
  player(DS_GRANDE, 100, NULL, "hora-11-player-grande");
  const PlrIlhaPedido audio = {.folha = 1, .semDivisor = 1, .semFim = 1, .direita = "Áudio", .cabFontes = 1, .w = 640, .h = 360, .corpo = corpoVazio};
  player(DS_DESLIGADO, 150, &audio, "hora-12-folha-velocidade");
  const PlrIlhaPedido sala = {.texto = "Assistir Juntos", .w = 800, .h = 360, .corpo = corpoVazio, .video = 1};
  player(DS_DESLIGADO, 150, &sala, "hora-13-folha-termina");
  fluxo00_shot_fechar(shot);
  puts("ilha_hora_direita: ok");
  return 0;
}
