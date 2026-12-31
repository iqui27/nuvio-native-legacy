// O PISO DO PAINEL DA DOCK (spainel_fundo/pisoGuardar): com o painel assentado
// as camadas paradas saem de uma copia da tela. A copia so vale se for a MESMA
// imagem: aqui cada aba, nos dois materiais, e desenhada com o piso e sem ele e
// os pixels sao comparados. Animacoes reduzidas param a seda do Sense, que e
// desenhada por cima do piso e andaria entre os dois quadros. Tambem compara o painel
// sem copia nenhuma mas pintado so em volta do miolo, como nos quadros em que a altura muda.
//
//   bash tests/spainel_piso.sh
#include "ajustes.h"
#include "agenda.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "layout.h"
#include "salvos.h"
#include "salvospainel.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NFIL   6
#define PORFIL 20
#define NCAT   (NFIL * PORFIL)

static SDL_Window *janela;
static CatItem itens[NCAT];
static CatFileira fils[NFIL];
static void homeFundo(void *ctx) { (void)ctx; home_desenhar(SDL_GetTicks()); }


static void desenhar(void) {
  Uint32 agora = SDL_GetTicks();
  gfx_novo_quadro();
  tex_novo_quadro();
  gfx_sem_recorte();
  glClearColor(0.051f, 0.051f, 0.051f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  txt_novo_quadro();
  spainel_fundo(1, cat_revisao(), homeFundo, NULL);
  spainel_desenhar(agora);
  glFinish();
}
static void quadro(void) {
  float dt = 1.0f / 60.0f;
  SDL_PumpEvents();
  tex_bombear(3);
  home_painel_aberto(spainel_aberto() ? 2 : 0);
  home_atualizar(dt, SDL_GetTicks());
  spainel_atualizar(dt, SDL_GetTicks());
  desenhar();
  SDL_GL_SwapWindow(janela);
}
static void rodarMs(Uint32 ms) {
  Uint32 ate = SDL_GetTicks() + ms;
  while (SDL_GetTicks() < ate) { quadro(); SDL_Delay(4); }
}
static int esperarFolha(void) {
  Uint32 ate = SDL_GetTicks() + 20000;
  while (!spainel_folha_valida() && SDL_GetTicks() < ate) { quadro(); SDL_Delay(4); }
  return spainel_folha_valida();
}
static unsigned char com[1920 * 1080 * 4], sem[1920 * 1080 * 4], vaz[1920 * 1080 * 4];
static int falhas;
// A Home do teste pode ter arte que nunca chega, e ai o fundo e repintado de
// tempos em tempos: vale o primeiro quadro em que nada foi repintado.
static int assentar(int piso) {
  int k, n;
  for (k = 0; k < 60; k++) {
    n = spainel_n_fundos();
    desenhar();
    if (spainel_n_fundos() == n && spainel_no_piso() == piso && (piso || k > 2)) return 1;
  }
  return 0;
}
static void comparar(const char *rotulo) {
  int maior = 0, k, x0 = 1920, y0 = 1080, x1 = 0, y1 = 0, n;
  double fCom, fSem;
  long dif = 0;
  if (!assentar(1)) { printf("FALHA %s: o piso nao entrou\n", rotulo); falhas++; }
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, com);
  fCom = gfx_fill;
  { int f = spainel_n_fundos();
    n = spainel_n_pisos();
    desenhar();
    if (spainel_n_fundos() == f && spainel_n_pisos() != n) { printf("FALHA %s: o painel parado copiou de novo\n", rotulo); falhas++; } }
  spainel_piso_teste(0);
  assentar(0);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, sem);
  fSem = gfx_fill;
  spainel_piso_teste(2);
  assentar(0);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, vaz);
  { long dv = 0; int mv = 0;
    for (k = 0; k < 1920 * 1080 * 4; k++) if (k % 4 != 3) {
      int d = abs(vaz[k] - sem[k]);
      if (d) dv++;
      if (d > mv) mv = d;
    }
    printf("%-22s so em volta: canais diferentes=%ld maior=%d\n", rotulo, dv, mv);
    if (mv) { printf("FALHA %s: pintar so em volta do painel mudou a imagem\n", rotulo); falhas++; } }
  spainel_piso_teste(1);
  for (k = 0; k < 1920 * 1080 * 4; k++) if (k % 4 != 3) {
    int d = abs(com[k] - sem[k]), x = k / 4 % 1920, y = 1079 - k / 4 / 1920;
    if (!d) continue;
    dif++;
    if (d > maior) maior = d;
    if (x < x0) x0 = x;
    if (x > x1) x1 = x;
    if (y < y0) y0 = y;
    if (y > y1) y1 = y;
  }
  if (dif) printf("  diferenca em x %d..%d y %d..%d\n", x0, x1, y0, y1);
  printf("%-22s canais diferentes=%ld maior=%d | telas pintadas %.2f -> %.2f\n", rotulo, dif, maior, fSem, fCom);
  if (maior > 0) { printf("FALHA %s: a copia nao e a mesma imagem\n", rotulo); falhas++; }
  if (fCom > fSem - 0.2) { printf("FALHA %s: o piso nao poupou nada\n", rotulo); falhas++; }
  if (getenv("PISO_PPM") && *getenv("PISO_PPM")) {
    char nome[600]; FILE *f; int x, y;
    snprintf(nome, sizeof nome, "%s-%s.ppm", getenv("PISO_PPM"), rotulo);
    if ((f = fopen(nome, "wb"))) {
      fprintf(f, "P6 1920 1080 255\n");
      for (y = 1079; y >= 0; y--) for (x = 0; x < 1920; x++) fwrite(com + (y * 1920 + x) * 4, 1, 3, f);
      fclose(f);
    }
  }
}
// A FOLHA PRONTA da abertura: a imagem que viaja tem de ser a do painel vivo. No meio do
// fade o grupo inteiro cede junto, e nao camada por camada, entao so a chegada e cobrada.
static void comparar_folha(const char *rotulo, int ilha) {
  int q, k, usadas = 0, ultimo = -1, simbolo = -1, copias = spainel_n_folhas();
  if (ilha) spainel_abrir_de(1717, 36, 155, 56); else spainel_abrir();
  for (q = 0; q < 30; q++) {
    int m = 0, onde = 0; long n = 0;
    double fFolha, fVivo, gFolha, gVivo, mFolha, mVivo;
    int rFolha, rVivo, pFolha, pVivo, bFolha, bVivo;
    quadro();
    if (!spainel_na_folha()) { if (usadas) break; continue; }
    usadas++;
    desenhar(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, com);
    fFolha = gfx_fill; gFolha = gfx_fill_gpu; mFolha = gfx_fill_gpu_mist;
    rFolha = gfx_n_rect; pFolha = gfx_n_prog; bFolha = gfx_n_bind;
    spainel_folha_teste(0);
    desenhar(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, sem);
    fVivo = gfx_fill; gVivo = gfx_fill_gpu; mVivo = gfx_fill_gpu_mist;
    rVivo = gfx_n_rect; pVivo = gfx_n_prog; bVivo = gfx_n_bind;
    spainel_folha_teste(1);
    for (k = 0; k < 1920 * 1080 * 4; k++) if (k % 4 != 3) { int d = abs(com[k] - sem[k]); if (d > m) { m = d; onde = k / 4; } n += d > 12; }
    printf("  %s folha quadro %d: maior=%d em x=%d y=%d (%d,%d,%d x %d,%d,%d) acima de 12: %ld | fill %.2f->%.2f gpu %.2f->%.2f mist %.2f->%.2f rects %d->%d prog %d->%d bind %d->%d\n",
           rotulo, usadas, m, onde % 1920, 1079 - onde / 1920,
           com[onde * 4], com[onde * 4 + 1], com[onde * 4 + 2], sem[onde * 4], sem[onde * 4 + 1], sem[onde * 4 + 2], n,
           fVivo, fFolha, gVivo, gFolha, mVivo, mFolha, rVivo, rFolha, pVivo, pFolha, bVivo, bFolha);
    ultimo = (int)n;
    // O simbolo do Sense na faixa (Salvos: 21 x 21 em 1625,89) e desenhado por cima da
    // folha. Sumido ou quadrado ele caberia na tolerancia da tela inteira: conta a parte.
    { int x, y; simbolo = 0;
      for (y = 87; y < 113; y++) for (x = 1623; x < 1649; x++) for (k = 0; k < 3; k++) {
        const int o = ((1079 - y) * 1920 + x) * 4 + k; simbolo += abs(com[o] - sem[o]) > 40; } }
    if (getenv("PISO_PPM") && *getenv("PISO_PPM") && ilha && (usadas == 3 || usadas == 5)) {
      char nome[600]; FILE *f; int x, y, l;
      for (l = 0; l < 2; l++) {
        snprintf(nome, sizeof nome, "%s-folha-%s-%d-%s.ppm", getenv("PISO_PPM"), rotulo, usadas, l ? "vivo" : "folha");
        if (!(f = fopen(nome, "wb"))) continue;
        fprintf(f, "P6 1920 1080 255\n");
        for (y = 1079; y >= 0; y--) for (x = 0; x < 1920; x++) fwrite((l ? sem : com) + (y * 1920 + x) * 4, 1, 3, f);
        fclose(f);
      }
    }
  }
  if (!usadas || spainel_n_folhas() != copias) { printf("FALHA %s: a folha entrou em %d quadros, %d copias novas\n", rotulo, usadas, spainel_n_folhas() - copias); falhas++; }
  if (simbolo) { printf("FALHA %s: na chegada o simbolo do Sense difere do vivo (%d canais)\n", rotulo, simbolo); falhas++; }
  // Tolerado: a borda de letras e selos (menos de um milesimo da tela) acima de 12 niveis.
  if (ultimo > 1920 * 1080 * 3 / 1000) { printf("FALHA %s: na chegada a folha difere do painel vivo (%d canais)\n", rotulo, ultimo); falhas++; }
}
static void povoar(void) {
  int f, i;
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);
  for (f = 0; f < NFIL; f++) {
    snprintf(fils[f].chave, sizeof fils[f].chave, f ? "t_movie_%02d" : "continue_watching", f);
    snprintf(fils[f].titulo, sizeof fils[f].titulo, f ? "Fileira %d" : "Continuar assistindo", f);
    snprintf(fils[f].tipo, sizeof fils[f].tipo, "movie");
    fils[f].ini = f * PORFIL;
    fils[f].n = PORFIL;
    for (i = 0; i < PORFIL; i++) {
      int k = f * PORFIL + i, t = k % 40;
      CatItem *c = &itens[k];
      snprintf(c->imdb, sizeof c->imdb, "tt%07d", 1000000 + k);
      snprintf(c->tipo, sizeof c->tipo, "movie");
      snprintf(c->titulo, sizeof c->titulo, "Titulo %d", k);
      snprintf(c->meta, sizeof c->meta, "%d", 1990 + t);
      snprintf(c->genero, sizeof c->genero, "Filme");
      snprintf(c->poster, sizeof c->poster, "deploy/app/art/%02d.jpg", t);
      snprintf(c->backdrop, sizeof c->backdrop, "deploy/app/art/%02d.jpg", (t + 7) % 40);
      if (f == 0) { c->progresso = 30; c->restanteMin = 20; }
    }
  }
  cat_definir_tudo(itens, NCAT, fils, NFIL);
}

int main(void) {
  static const char *const ABA[] = { "salvos", "agenda", "atividade", "sense", "avisos", "amigos" };
  static const int ABAS_ID[] = { 0, 4, 1, 5, 3, 2 };   // SP_ABA_* de salvospainel.c
  const char *dir = getenv("NUVIO_DADOS");
  SDL_GLContext gl;
  int v, k, n, copV2 = -1;
  if (!dir || !dir[0]) { printf("NUVIO_DADOS ausente; recusando\n"); return 2; }
  dados_iniciar(dir);
  if (strcmp(dados_dir(), dir)) { printf("dados_dir() != NUVIO_DADOS; recusando\n"); return 2; }
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
    f = fopen(caminho, "w"); assert(f);
    fprintf(f, "idioma 0\nperformanceAutoVersaoLocal 1\nvidroLocal 1\nanimacoes 1\n"); fclose(f);
    ajustes_dir(dir); }
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("spainel fundo tempo", 0, 0, 1920, 1080,
                            SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  gl = SDL_GL_CreateContext(janela);
  assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  gfx_snap_iniciar((int)NV_TELA_W, (int)NV_TELA_H);
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(getenv("SLOTS") ? atoi(getenv("SLOTS")) : 64);
  gfx_icones_dir("deploy/app/art");
  assert(home_iniciar("deploy/app/art"));
#ifdef NV_SHOT_HOOKS
  home_teste_carrossel_parado(1);   // Mesma Home nas tres leituras do piso, como em salvospainel_perf.
#endif
  salvos_iniciar();
  for (k = 0; k < 80; k++) gfx_aquecer();   // o programa da folha pronta monta com a tela parada
  povoar();

  if (!ajustes_animacoes_reduzidas()) { printf("FALHA: o teste precisa das animacoes reduzidas\n"); return 2; }
  rodarMs(1500);
  for (v = 2; v >= 0; v--) {   // 2 = Vidro sem desfoque, o dos aparelhos fracos
    ajustes_definir_vidro(v != 0);
    gfx_definir_efeitos_leves(v == 2);
    if (v == 0) {   // Solido: a folha existe e serve — exigida. A 2a abertura ja tem a arte da 1a.
      spainel_abrir(); rodarMs(2500);
      if (!esperarFolha()) { printf("FALHA solido: a folha estavel nao ficou pronta\n"); falhas++; }
      spainel_fechar(); rodarMs(800);
      comparar_folha("solido", 0);
      rodarMs(1500); spainel_fechar(); rodarMs(800);
      comparar_folha("solido-ilha", 1);
    } else if (v == 1) {   // Vidro (decisao do dono: folha so no Solido): zero preparos e zero uso.
      int cop0 = spainel_n_folhas(), uso = 0, qq;
      spainel_abrir(); rodarMs(2500);
      spainel_fechar(); rodarMs(800);
      spainel_abrir();
      for (qq = 0; qq < 30; qq++) { quadro(); if (spainel_na_folha()) uso = 1; }
      if (spainel_n_folhas() != cop0) { printf("FALHA vidro: a folha foi preparada com Vidro ligado\n"); falhas++; }
      if (uso) { printf("FALHA vidro: a folha serviu com Vidro ligado\n"); falhas++; }
      rodarMs(1500); spainel_fechar(); rodarMs(800);
      spainel_abrir_de(1717, 36, 155, 56);
      for (qq = 0; qq < 30; qq++) { quadro(); if (spainel_na_folha()) uso = 1; }
      if (uso) { printf("FALHA vidro-ilha: a folha serviu com Vidro ligado\n"); falhas++; }
    } else { copV2 = spainel_n_folhas(); spainel_abrir(); }
    rodarMs(5500);      // entrada + as tres repinturas da Home
    if (v == 2 && spainel_n_folhas() != copV2) { printf("FALHA vidroleve: a folha foi preparada com Vidro ligado\n"); falhas++; }
    for (k = 0; k < (int)(sizeof ABAS_ID / sizeof *ABAS_ID); k++) {
      char rot[64];
      spainel_ir_aba(ABAS_ID[k]);
      rodarMs(1500);
      snprintf(rot, sizeof rot, "%s-%s", v == 2 ? "vidroleve" : v ? "vidro" : "solido", ABA[k]);
      comparar(rot);
    }
    // Mudou por tras (catalogo republicado): copia nova, e nunca a velha.
    n = spainel_n_pisos();
    cat_trocar_continuar(itens, PORFIL);
    rodarMs(5500);
    if (spainel_n_pisos() == n) { printf("FALHA: a Home mudou e o piso ficou\n"); falhas++; }
    comparar(v == 2 ? "vidroleve-republicado" : v ? "vidro-republicado" : "solido-republicado");
    spainel_fechar();
    rodarMs(1500);
  }
  // Virada de dia na Agenda: a folha gravada "ontem" NAO pode servir "hoje" —
  // o painel vivo vira "Hoje" onde a folha ainda diz "Amanha". A assinatura
  // usa agenda_hoje() (dia civil do aparelho), entao hojeForcado cobre o caso
  // sem esperar meia-noite: trocou o dia, a reabertura tem de preparar copia
  // nova em vez de servir a gravada.
  agenda_definir_hoje("2026-09-16");
  spainel_abrir(); spainel_ir_aba(4);   // SP_ABA_AGENDA
  rodarMs(2500);
  if (!esperarFolha()) { printf("FALHA: a folha da agenda nao ficou pronta\n"); falhas++; }
  spainel_fechar(); rodarMs(800);
  n = spainel_n_folhas();
  agenda_definir_hoje("2026-09-17");
  spainel_abrir(); rodarMs(2500);
  if (spainel_n_folhas() == n) { printf("FALHA: virou o dia e a folha da agenda serviu velha\n"); falhas++; }
  spainel_fechar(); rodarMs(800);
  agenda_definir_hoje(NULL);

  // Tamanho da interface trocado com a folha guardada (100% -> 90%): a copia de
  // 100% nao serve, e a 90% o painel sai sempre do desenho vivo.
  spainel_abrir(); rodarMs(2500);
  if (!esperarFolha()) { printf("FALHA tamanho: a folha a 100%% nao ficou pronta\n"); falhas++; }
  spainel_fechar(); rodarMs(800);
  if (!spainel_folha_valida()) { printf("FALHA tamanho: a folha guardada deixou de valer antes da troca\n"); falhas++; }
  gfx_escala_txt_definir(0.9f);
  if (spainel_folha_valida()) { printf("FALHA tamanho: a folha de 100%% vale a 90%%\n"); falhas++; }
  n = spainel_n_folhas();
  spainel_abrir_de(1717, 36, 155, 56);
  { int qq, uso = 0;
    for (qq = 0; qq < 30; qq++) { quadro(); if (spainel_na_folha()) uso = 1; }
    if (uso) { printf("FALHA tamanho: a abertura a 90%% usou a folha de 100%%\n"); falhas++; } }
  rodarMs(2500);
  if (spainel_n_folhas() != n) { printf("FALHA tamanho: preparou folha a 90%%\n"); falhas++; }
  spainel_fechar(); rodarMs(800);
  gfx_escala_txt_definir(1.0f);

  printf(falhas ? "piso do painel: %d FALHA(S)\n" : "piso do painel: ok\n", falhas);
  SDL_GL_DeleteContext(gl);
  return falhas ? 1 : 0;
}
