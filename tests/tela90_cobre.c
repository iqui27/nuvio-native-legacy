// AS CAMADAS QUE COBREM A TELA, NO TAMANHO MENOR DA INTERFACE. Um modulo que liga a camada
// de texto e desenha o veu com 1920 x 1080 deixa sem veu uma faixa a direita e embaixo
// quando a escala e 0,9. Aqui cada tela e desenhada sobre branco puro, com a escala em 1 e
// em 0,9, e nenhuma borda pode continuar branca. Tambem cobra o centro das folhas centradas.
//
//   bash tests/tela90_cobre.sh        TELA90_PNG=/tmp/pasta guarda as telas
#include "ajustes.h"
#include "amigostitulo_ui.h"
#include "catalogo.h"
#include "companionui.h"
#include "dados.h"
#include "dicascontrole.h"
#include "faroldica.h"
#include "farolconsentui.h"
#include "farolenvioui.h"
#include "farolfio.h"
#include "gfx.h"
#include "homem6.h"
#include "homevazio.h"
#include "layout.h"
#include "musicaui.h"
#include "perfil.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "pessoas.h"
#include "pipintro.h"
#include "player.h"
#include "rewatchui.h"
#include "sensecard.h"
#include "sensefio.h"
#include "serieaud.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include "trocaarte.h"
#include "video.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static SDL_Window *janela;
static CatItem item;
static unsigned char px[1920 * 1080 * 4];
static int falhas;

static void d_troca(void) { trocaarte_atualizar(1.0f / 60.0f); trocaarte_desenhar(""); }
static void d_amigos(void) { amtui_desenhar(SDL_GetTicks()); }
static void d_card(void) { sensecard_desenhar(0); }
static void d_consent(void) { farolconsentui_atualizar(1.0f / 60.0f); farolconsentui_desenhar_tela(1.0f); }
static void d_rever(void) { rewatchui_desenhar(); }
static void d_teclado(void) { teclado_atualizar(1.0f / 60.0f, SDL_GetTicks()); teclado_desenhar(SDL_GetTicks()); }
static void d_pessoas(void) { pessoas_atualizar(1.0f / 60.0f, SDL_GetTicks()); pessoas_desenhar(SDL_GetTicks()); }
static void d_comp(void) { companionui_atualizar(1.0f / 60.0f, SDL_GetTicks()); companionui_desenhar(SDL_GetTicks()); }
static void d_dicas(void) { dicascontrole_atualizar(1.0f / 60.0f, SDL_GetTicks()); dicascontrole_desenhar(SDL_GetTicks()); }
static void d_vazio(void) { gfx_cor((GfxRect){ 0, 0, 2400, 1400 }, 0, 0.05f, 0.05f, 0.06f, 1); homevazio_desenhar(1.0f); }
static void d_aviso(void) { gfx_cor((GfxRect){ 0, 0, 2400, 1400 }, 0, 0.05f, 0.05f, 0.06f, 1); m6_aviso_fim(400.0f, "Primeira linha", "Segunda linha", 1.0f); }
static void d_confirma(void) { rewatchui_confirmar_desenhar(1.0f); }
// Os cartoes dos numeros da temporada, na coluna da rolagem (ROL_X = 120 dos dois lados).
static void d_numeros(void) { static NotasSecao n; SaBloco b = { .temporada = 1, .tempIdx = -1, .aberto = -1, .notas = &n };
  gfx_cor((GfxRect){ 0, 0, 2400, 1400 }, 0, 0.05f, 0.05f, 0.06f, 1); serieaud_bloco(120.0f, 100.0f, &b, 1.0f); }
static void d_fundo(void) { gfx_cor((GfxRect){ 0, 0, 2400, 1400 }, 0, 0.05f, 0.05f, 0.06f, 1); }
static void d_musica(void) { musicaui_atualizar(SDL_GetTicks()); musicaui_desenhar(SDL_GetTicks()); }
static void d_pip(void) { pipintro_atualizar(1.0f / 60.0f, SDL_GetTicks()); pipintro_desenhar(SDL_GetTicks()); }
static void d_kids(void) { d_fundo(); perfil_atualizar(1.0f / 60.0f, SDL_GetTicks()); perfil_desenhar(SDL_GetTicks()); }
static void d_mini(void) { d_fundo(); player_atualizar(1.0f / 60.0f, SDL_GetTicks()); player_mini_desenhar(SDL_GetTicks()); }
// A folha dos enviados numa grade centrada: tela de celular 20:9 (100%) e Resolver a 90%.
static void d_envio(void) { const float e = gfx_escala(); { int o[5]; farolenvioui_passo(1.0f / 60.0f, o, o + 1, o + 2, o + 3, o + 4); }
  farolenvioui_desenhar(e < 1.0f ? (1920.0f / e - 1920.0f) * 0.5f : 240.0f, 0.0f, 1.0f); }
static void d_fio(void) { sensefio_passo(1.0f / 60.0f); sensefio_desenhar((GfxRect){ 900, 620, 260, 390 }, 200.0f); }

// Quem desenha estas e a Home ou a pagina do titulo, ja dentro da camada de texto delas.
static int camadaDeQuemChama;
static void quadro(void (*des)(void)) {
  SDL_PumpEvents(); tex_bombear(3);
  gfx_novo_quadro(); tex_novo_quadro(); gfx_sem_recorte();
  glClearColor(1, 1, 1, 1); glClear(GL_COLOR_BUFFER_BIT);
  txt_novo_quadro();
  { const float antes = gfx_escala();
    if (camadaDeQuemChama) gfx_escala_sair(gfx_escala_txt());
    des(); gfx_escala_sair(antes); }
  glFinish();
}
static int branco(int x, int y) { const unsigned char *p = px + ((1079 - y) * 1920 + x) * 4; return p[0] > 251 && p[1] > 251 && p[2] > 251; }
// lados: 1 = direita, 2 = embaixo; 4 = direita so na metade de baixo (gaveta), 8 = so no
// terco de cima (veu que some antes da fileira). `centro` = a tinta clara fica no meio da tela.
static void cena(const char *nome, void (*des)(void), int lados, int centro) {
  const Uint32 ate = SDL_GetTicks() + 2200;
  int x, y, dir = 0, baixo = 0; const char *pasta = getenv("TELA90_PNG");
  while (SDL_GetTicks() < ate) { quadro(des); SDL_Delay(4); }
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (y = lados & 4 ? 640 : 0; y < (lados & 8 ? 360 : 1080); y++) dir += branco(1918, y) || branco(1850, y);
  for (x = 0; x < 1920; x++) baixo += branco(x, 1078) || branco(x, 1010);
  if ((lados & 13) && dir > 4) { printf("FALHA %s: a faixa da direita ficou descoberta (%d linhas)\n", nome, dir); falhas++; }
  if ((lados & 6) && baixo > 4) { printf("FALHA %s: a faixa de baixo ficou descoberta (%d colunas)\n", nome, baixo); falhas++; }
  if (centro) {
    int x0 = 1920, x1 = -1;
    for (y = 0; y < 1080; y++) for (x = 0; x < 1920; x++) { const unsigned char *p = px + ((1079 - y) * 1920 + x) * 4; if (p[0] + p[1] + p[2] > 300) { if (x < x0) x0 = x; if (x > x1) x1 = x; } }
    printf("  %s: tinta de %d a %d, meio %.0f\n", nome, x0, x1, (x0 + x1) * 0.5f);
    if (x1 < 0 || abs(x0 + x1 - 1920) > 24) { printf("FALHA %s: fora do centro\n", nome); falhas++; }
  }
  printf("%-18s direita=%d embaixo=%d\n", nome, dir, baixo); fflush(stdout);
  if (pasta && *pasta) {
    char arq[600]; SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_ABGR8888);
    for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, px + (1079 - y) * 1920 * 4, 1920 * 4);
    snprintf(arq, sizeof arq, "%s/%s-%.0f.png", pasta, nome, gfx_escala_txt() * 100.0f); IMG_SavePNG(s, arq); SDL_FreeSurface(s);
  }
}

// A caixa do que foi pintado por cima do fundo liso (a cor do canto), em px da tela.
static void caixa(const char *nome, int limiar, int c[4]) {
  const unsigned char *f = px + (1079 * 1920) * 4; int x, y;
  c[0] = 1920; c[1] = 1080; c[2] = c[3] = -1;
  for (y = 0; y < 1080; y++) for (x = 0; x < 1920; x++) { const unsigned char *p = px + ((1079 - y) * 1920 + x) * 4;
    if (abs(p[0] - f[0]) + abs(p[1] - f[1]) + abs(p[2] - f[2]) <= limiar) continue;
    if (x < c[0]) c[0] = x;
    if (x > c[2]) c[2] = x;
    if (y < c[1]) c[1] = y;
    if (y > c[3]) c[3] = y; }
  printf("  %s: caixa x %d..%d y %d..%d\n", nome, c[0], c[2], c[1], c[3]);
}
static void esperar(const char *nome, const char *que, int valor, float certo) {
  if (fabsf(valor - certo) <= 8.0f) return;
  printf("FALHA %s: %s em %d, esperado %.0f\n", nome, que, valor, certo); falhas++;
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS"); SDL_GLContext gl;
  if (!dir || !dir[0]) { printf("NUVIO_DADOS ausente; recusando\n"); return 2; }
  dados_iniciar(dir);
  { char c[700]; FILE *f; snprintf(c, sizeof c, "%s/ajustes.txt", dir); f = fopen(c, "w"); assert(f);
    fprintf(f, "idioma 0\nperformanceAutoVersaoLocal 1\nvidroLocal 0\nanimacoes 1\n"); fclose(f); ajustes_dir(dir); }
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("tela90", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(janela);
  gl = SDL_GL_CreateContext(janela); assert(gl);
  SDL_GL_SetSwapInterval(0); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); gfx_snap_iniciar(1920, 1080);
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  printf("escala %.2f\n", gfx_escala_txt());

  snprintf(item.imdb, sizeof item.imdb, "tt1000001"); snprintf(item.tipo, sizeof item.tipo, "series");
  snprintf(item.titulo, sizeof item.titulo, "Titulo de teste"); snprintf(item.meta, sizeof item.meta, "2024");
  snprintf(item.poster, sizeof item.poster, "deploy/app/art/03.jpg"); snprintf(item.backdrop, sizeof item.backdrop, "deploy/app/art/08.jpg");

  camadaDeQuemChama = 1;
  { static AmigosTitulo t; snprintf(t.imdb, sizeof t.imdb, "tt1000001"); t.n = t.total = 2; t.nGostou = 1; t.nViu = 1; t.nOpiniao = 1;
    snprintf(t.a[0].nome, sizeof t.a[0].nome, "Ana"); t.a[0].viu = 1; t.a[0].nota = 90; t.a[0].terminou = 1; t.a[0].gosto = 80;
    snprintf(t.a[1].nome, sizeof t.a[1].nome, "Beto"); t.a[1].viu = 1; t.a[1].terminou = 1; t.a[1].gosto = -1;
    amtui_abrir(&t, 0, 0, "Titulo de teste"); cena("amigos", d_amigos, 3, 0); amtui_fechar(); }
  camadaDeQuemChama = 0;
  { static FarolDica d; static SenseCardFil f; d.ativa = 1;
    snprintf(f.titulo, sizeof f.titulo, "Fileira"); snprintf(f.cena[0], sizeof f.cena[0], "deploy/app/art/08.jpg");
    { const float k = gfx_escala(), h = 380.0f / k; sensecard_abrir(&d, &f, (GfxRect){ 200 / k, 500 / k, sensecard_largura(0, h), h }, 0.05f); }
    cena("sensecard", d_card, 3, 0); sensecard_fechar(); }
  camadaDeQuemChama = 1;
  { static FarolFio f; f.nEv = 1; f.liga = FFIO_PESSOA; snprintf(f.quem, sizeof f.quem, "Fulana de Tal");
    snprintf(f.ev[0].titulo, sizeof f.ev[0].titulo, "Outro titulo"); snprintf(f.ev[0].poster, sizeof f.ev[0].poster, "deploy/app/art/05.jpg"); f.ev[0].nota10 = 9;
    sensefio_mostrar(&f, "Uma frase curta", &item); cena("sensefio", d_fio, 8, 0); sensefio_apagar(); }
  { const float e = gfx_escala_txt(); int c[4];
    cena("home-vazia", d_vazio, 0, 0); caixa("home-vazia", 6, c); esperar("home-vazia", "o meio", (c[0] + c[2]) / 2, 960.0f);
    cena("numeros", d_numeros, 0, 0); caixa("numeros", 6, c);
    esperar("numeros", "a esquerda", c[0], 120.0f * e); esperar("numeros", "a direita", c[2], 1920.0f - 120.0f * e);
    rewatchui_confirmar_abrir("tt1000001", "Titulo de teste", 20, 1, 1); cena("confirmar", d_confirma, 3, 0); caixa("confirmar", 60, c);
    esperar("confirmar", "o meio", (c[0] + c[2]) / 2, 960.0f); esperar("confirmar", "o topo", c[1], 540.0f - 210.0f * e);
    rewatchui_confirmar_fechar();
    farolenvioui_abrir_lista(0); cena("envio-folha", d_envio, 0, 0); caixa("envio-folha", 60, c);
    if (e < 1.0f) esperar("envio-folha", "a direita", c[2], 1872.0f); else esperar("envio-folha", "a esquerda", c[0], 240.0f + 1232.0f);
    farolenvioui_fechar(); }
  cena("aviso-fim", d_aviso, 0, 1);
  trocaarte_abrir(&item); cena("trocar-arte", d_troca, 4, 0); trocaarte_fechar();
  camadaDeQuemChama = 0;
  farolconsentui_abrir(); cena("consentimento", d_consent, 3, 0); farolconsentui_fechar();
  rewatchui_abrir(&item, 0, 1, 1); cena("reassistir", d_rever, 3, 0);
  teclado_perfis_abrir("Ana", 20, 0); cena("teclado-perfil", d_teclado, 3, 0);
  teclado_abrir_com("Titulo", "Dica", 40, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", ""); cena("teclado", d_teclado, 3, 0);
  if (pessoas_abrir()) cena("pessoas", d_pessoas, 3, 0);
  pessoas_fechar_imediato();
  companionui_abrir_gerenciar(); cena("companion", d_comp, 3, 0); companionui_fechar_imediato();
  dicascontrole_abrir(); cena("dicas", d_dicas, 3, 0);
  { static MusAlbum a; snprintf(a.titulo, sizeof a.titulo, "Trilha de teste"); snprintf(a.artista, sizeof a.artista, "Artista");
    snprintf(a.capa, sizeof a.capa, "deploy/app/art/05.jpg"); a.n = 14; a.ano = 2024;
    for (int i = 0; i < a.n; i++) { a.faixa[i].n = i + 1; a.faixa[i].dur = 180 + i; snprintf(a.faixa[i].titulo, sizeof a.faixa[i].titulo, "Faixa %d", i + 1); }
    // O voo sai do cartao da pagina, medido em px reais.
    { char c[700]; FILE *f; snprintf(c, sizeof c, "%s/ajustes.txt", dir); f = fopen(c, "w"); assert(f);   // com movimento
      fprintf(f, "idioma 0\nperformanceAutoVersaoLocal 1\nvidroLocal 0\nanimacoes 0\n"); fclose(f); ajustes_dir(dir); }
    printf("  movimento reduzido=%d\n", ajustes_animacoes_reduzidas());
    { const GfxRect o = { 120, 620, 900, 300 }; GfxRect p; const float e = gfx_escala_txt();
      musicaui_origem(o); musicaui_abrir(&a, "tt1000001", "Titulo de teste", 2024, 0); p = musicaui_painel();
      printf("  musica-voo: sai de %.0f,%.0f %.0fx%.0f\n", p.x * e, p.y * e, p.w * e, p.h * e);
      esperar("musica-voo", "a esquerda", (int)(p.x * e), o.x); esperar("musica-voo", "o topo", (int)(p.y * e), o.y);
      esperar("musica-voo", "a largura", (int)(p.w * e), o.w); }
    cena("musica", d_musica, 3, 0); musicaui_fechar(); }
  pipintro_abrir(); cena("pip-aviso", d_pip, 3, 0);
  { int ok = perfil_infantil_definir(perfis_ativo(), 1); printf("  kids: ligou=%d ativo=%d\n", ok, perfil_infantil_ativo());
    perfil_iniciar(); perfil_abrir(); perfil_definir_dados(NULL); cena("kids", d_kids, 0, 0); perfil_fechar(); }
  { static const VideoSimulacao sim = { .aceita = 1, .pronto = 1, .tocando = 1 }; int c[4];
    cat_definir(&item, 1); player_abrir(0, NULL); player_marcar_canal(&item); video_simular(&sim);
    player_definir_fonte("https://example.invalid/live.m3u8"); player_minimizar();
    printf("  mini: ativo=%d\n", player_mini_ativo()); cena("mini", d_mini, 0, 0); caixa("mini", 6, c); }
  printf("%s\n", falhas ? "FALHOU" : "ok: nenhuma borda descoberta");
  fflush(stdout); _exit(falhas ? 1 : 0);
}
