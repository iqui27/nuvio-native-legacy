// O card com a arte de OUTRO titulo (24/09/2026, C9 do dono): "Resident Evil"
// mostrava o logo de "Searching" e "Hokum" o de "Missing", na fileira e no
// painel de Salvos ao mesmo tempo, com o catalogo e os arquivos do cache de
// disco CERTOS.
//
// O caminho que este teste refaz, com as funcoes reais do tex_cache:
//   1. o fio de rede baixa o logo e deixa os bytes em Item.bruto;
//   2. o painel rolou, o pedido ficou velho, e o fio de decode desiste dele
//      (desistir: VAZIO, caminho zerado) — sem soltar os bytes;
//   3. o slot VAZIO e o primeiro que slotLivre devolve, e o cartaz de outro
//      titulo entra nele;
//   4. o cartaz ja esta no disco: baixarParaItem acha o arquivo e devolve sem
//      tocar em `bruto`;
//   5. o decode prefere `bruto` ao arquivo — e decodifica o LOGO no cartaz. A
//      guarda "o slot ainda e deste pedido?" passa, porque o caminho do item e
//      mesmo o do cartaz. A textura errada fica no cache com o nome certo.
#include "../src/sdlcompat.h"
#include <SDL2/SDL_image.h>
#include <sys/stat.h>
#include <unistd.h>
#define NV_TEX_TESTE_OPACA 1
#include "../src/tex_cache.c"
#include <assert.h>
#include <stdio.h>
#include "nvtmp.h"

#define LOGO   "https://image.tmdb.org/t/p/w780/4AmlH0mEn8gL6HEmSX0QYbdItmA.png"
#define POSTER "https://images.metahub.space/poster/medium/tt35672862/img"
#define POSTERJ "https://images.metahub.space/poster/medium/tt0944947/img"
// Um diretorio POR PROCESSO. Fixo (/tmp/nuvio-texbruto-cache), duas execucoes
// ao mesmo tempo — varios agentes/worktrees na mesma maquina — pisam no cartaz
// e no tmp.png uma da outra e falham ao acaso ("slot nao chegou ao estado",
// fread/assert no PNG). Medido: 4 execucoes simultaneas, ~8 de 12 abortam.
//
// State waits are bounded; request age is changed under mtx, not a sleep.
static char DIR_[128];
#define DIR    DIR_

// PNG com ruido, para passar dos 512 bytes que acertoDisco exige. `r`/`b`
// dizem de que cor ele e: o logo vermelho, o cartaz azul.
static SDL_Surface *imagem(int r, int b) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_ABGR8888);
  unsigned x = 12345;
  int i;
  assert(s);
  for (i = 0; i < 64 * 64; i++) {
    unsigned char *p = (unsigned char *)s->pixels + i * 4;
    x = x * 1103515245u + 12345u;
    p[0] = r ? 200 + (x >> 16) % 50 : (x >> 16) % 20;
    p[1] = (x >> 20) % 20;
    p[2] = b ? 200 + (x >> 24) % 50 : (x >> 24) % 20;
    p[3] = 255;
  }
  return s;
}

static unsigned char *bytesPng(SDL_Surface *s, long *n) {
  char tmp[160]; snprintf(tmp, sizeof tmp, "%s/tmp.png", DIR);
  unsigned char *buf;
  FILE *f;
  assert(IMG_SavePNG(s, tmp) == 0);
  f = fopen(tmp, "rb"); assert(f);
  fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
  buf = malloc((size_t)*n); assert(buf);
  assert(fread(buf, 1, (size_t)*n, f) == (size_t)*n);
  fclose(f); unlink(tmp);
  return buf;
}

static void unidadeOpaca(void) {
  static unsigned char JPEG[32] = { 0xff, 0xd8, 0xff, 0xe0 };
  static unsigned char PNG[32] = { 0x89, 'P', 'N', 'G' };
  static unsigned char WEBP_VP8[32] = { 'R','I','F','F',0x20,0,0,0,'W','E','B','P','V','P','8',' ' };
  static unsigned char WEBP_XSEM[32] = { 'R','I','F','F',0x20,0,0,0,'W','E','B','P','V','P','8','X',10,0,0,0,0 };
  static unsigned char WEBP_XALFA[32] = { 'R','I','F','F',0x20,0,0,0,'W','E','B','P','V','P','8','X',10,0,0,0,0x10 };
  static unsigned char WEBP_LSEM[32] = { 'R','I','F','F',0x20,0,0,0,'W','E','B','P','V','P','8','L',10,0,0,0,0x2f };
  static unsigned char WEBP_LALFA[32] = { 'R','I','F','F',0x20,0,0,0,'W','E','B','P','V','P','8','L',10,0,0,0,0x2f,0,0,0,0x10 };
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 32, 32, 32, SDL_PIXELFORMAT_ABGR8888);
  long antes;
  assert(s);
  assert(formatoSemAlfa(JPEG, 32) && formatoSemAlfa(WEBP_VP8, 32));
  // VP8X/VP8L nao entram no atalho: seus bits de alfa sao avisos do
  // codificador; os pixels decodificados continuam sendo a prova.
  assert(!formatoSemAlfa(WEBP_XSEM, 32) && !formatoSemAlfa(WEBP_LSEM, 32) &&
         !formatoSemAlfa(WEBP_XALFA, 32) && !formatoSemAlfa(WEBP_LALFA, 32) &&
         !formatoSemAlfa(PNG, 32));
  memset(s->pixels, 0xff, (size_t)s->pitch * s->h);
  antes = texOpacaVarreduras;
  assert(arteOpaca(s, JPEG, 32) == 1 && texOpacaVarreduras == antes);
  assert(arteOpaca(s, WEBP_VP8, 32) == 1 && texOpacaVarreduras == antes);
  assert(arteOpaca(s, PNG, 32) == 1 && texOpacaVarreduras == antes + 1);
  ((unsigned char *)s->pixels)[3] = 254;
  assert(arteOpaca(s, PNG, 32) == 0);
  assert(arteOpaca(s, WEBP_XALFA, 32) == 0);
  ((unsigned char *)s->pixels)[3] = 255;
  SDL_FreeSurface(s);

  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_ABGR8888);
  assert(s);
  memset(s->pixels, 0xff, (size_t)s->pitch * s->h);
  { Uint64 t0 = SDL_GetPerformanceCounter();
    assert(arteOpaca(s, PNG, 32) == 1);
    printf("     varredura exata PNG 1920x1080: %.2f ms; JPEG/WebP lossy simples usam o formato e nao varrem\n",
           (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 /
             (double)SDL_GetPerformanceFrequency()); }
  SDL_FreeSurface(s);
  puts("ok  JPEG/WebP lossy simples sao opacos pelo formato; PNG/GIF/WebP com alfa possivel seguem na varredura exata");
}

static int achar(const char *c) {
  int i;
  for (i = 0; i < nMax; i++) if (itens[i].estado != VAZIO && !strcmp(itens[i].caminho, c)) return i;
  return -1;
}

static void esperar(int idx, Estado e) {
  int k;
  for (k = 0; k < 400; k++) {
    int ok;
    SDL_LockMutex(mtx); ok = itens[idx].estado == e && !itens[idx].naFilaDec; SDL_UnlockMutex(mtx);
    if (ok) return;
    SDL_Delay(5);
  }
  fprintf(stderr, "slot %d nao chegou ao estado %d (esta em %d)\n", idx, e, itens[idx].estado);
  assert(0);
}

int main(void) {
  unidadeOpaca();
  SDL_Thread *dec;
  unsigned char *logo;
  long nLogo;
  int a, b;

  snprintf(DIR_, sizeof DIR_, "%s/nuvio-texbruto-cache-%d", nvt_dir(), (int)getpid());
  mkdir(DIR, 0755);
  memset(itens, 0, sizeof itens);
  nMax = 8;
  mtx = SDL_CreateMutex(); cond = SDL_CreateCond();
  condDec = SDL_CreateCond(); condLivre = SDL_CreateCond();
  rodando = 1;
  snprintf(dirCache, sizeof dirCache, "%s", DIR);

  { SDL_Surface *azul = imagem(0, 1), *verm = imagem(1, 0);
    char arq[600];
    nomeDeCache(POSTER, arq, sizeof arq);
    assert(IMG_SavePNG(azul, arq) == 0);   // o cartaz certo, ja no disco
    logo = bytesPng(verm, &nLogo);          // o logo que a rede entregou
    SDL_FreeSurface(azul); SDL_FreeSurface(verm); }

  // Set the frame before the worker starts; request age changes under mtx.
  quadroAtual = 10;
  dec = SDL_CreateThread(threadDecode, "tex-dec", NULL);
  assert(dec);

  // 1. O logo e pedido e o fio de rede entrega os bytes no item.
  assert(tex_obter(LOGO) == 0);
  a = achar(LOGO); assert(a >= 0);
  // The request must have a tick; SDL itself can still return 0 at startup.
  for (int k = 0; k < 400 && !itens[a].ultimoPedido; k++) SDL_Delay(5);
  assert(SDL_GetTicks());
  SDL_LockMutex(mtx);
  assert(tirarFila(fila, &filaIni, filaFim) == a);
  itens[a].bruto = logo; itens[a].nBruto = nLogo;
  // 2. ...e o card saiu da tela: 8 quadros e 200 ms sem ninguem desenha-lo.
  // Backdate under the same mutex the decoder takes before popping.
  itens[a].ultimoQuadro = quadroAtual;
  itens[a].ultimoPedido = SDL_GetTicks() - (NV_TEX_STALE_MS + 20);
  quadroAtual += NV_TEX_STALE_FRAMES + 2;
  assert(pedidoObsoleto(&itens[a]));
  paraDecode(a);
  SDL_UnlockMutex(mtx);
  esperar(a, VAZIO);
  // Quem desiste solta os bytes. Conferido so no fim, depois do sintoma: o
  // que importa mostrar e o cartaz errado, nao o campo.
  { int sobrou = itens[a].bruto != NULL;
    printf("     bytes do logo no slot vago: %s\n", sobrou ? "SIM" : "nao");

  // 3. O cartaz de outro titulo entra no slot que ficou vago.
  SDL_LockMutex(mtx); quadroAtual++; SDL_UnlockMutex(mtx);
  assert(tex_obter(POSTER) == 0);
  b = achar(POSTER); assert(b == a);
  SDL_LockMutex(mtx);
  assert(tirarFila(fila, &filaIni, filaFim) == b);
  SDL_UnlockMutex(mtx);
  // 4. Acerto de disco: o fio de rede nao baixa nada.
  { char local[600]; int foiRede = 1;
    assert(baixarParaItem(b, POSTER, local, sizeof local, &foiRede, NULL) == 1);
    assert(!foiRede); }
  SDL_LockMutex(mtx); paraDecode(b); SDL_UnlockMutex(mtx);
  esperar(b, DECODIFICADO);

  // 5. O que saiu do decode tem de ser o cartaz (azul), nao o logo (vermelho).
  { SDL_Surface *s = itens[b].sup;
    unsigned char *p;
    assert(s && s->format->format == SDL_PIXELFORMAT_ABGR8888);
    p = (unsigned char *)s->pixels + (s->h / 2) * s->pitch + (s->w / 2) * 4;
    printf("     pixel do cartaz: r=%d b=%d\n", p[0], p[2]);
    assert(p[2] > 150 && p[0] < 60);
    SDL_FreeSurface(s); itens[b].sup = NULL; }
  // Retrato opaco a 640, em cache frio: publica a cor sem decode extra.
  { CorvivaPaleta pal;
    assert(!corviva_paleta(POSTER, &pal));
    tex_publicar_paleta(POSTER);
    assert(corviva_paleta(POSTER, &pal) && pal.ok);
    assert(pal.acento[2] > pal.acento[0]);
    assert(itens[b].estado == DECODIFICADO && !itens[b].naFilaDec);
    tex_publicar_paleta(POSTER);
    assert(corviva_paleta(POSTER, &pal)); }
  puts("ok  cartaz que entra no slot vago mostra o cartaz, nao a arte do anterior");
  assert(!sobrou);
  puts("ok  pedido abandonado no decode nao deixa bytes no slot"); }

  // WebP lossy simples em acerto de disco no caminho real: opaco pelo
  // formato, sem a varredura inteira que PNG/GIF/WebP com alfa ainda fazem.
  { char arq[600], local[600];
    FILE *in, *out;
    int c, foiRede = 1;
    long scanAntes;
    nomeDeCache(POSTERJ, arq, sizeof arq);
    in = fopen("tests/fixtures/fileirarepensar/tt0944947-poster.jpg", "rb");
    out = fopen(arq, "wb");
    assert(in && out);
    while ((c = fgetc(in)) != EOF) assert(fputc(c, out) != EOF);
    assert(!fclose(out) && !fclose(in));
    SDL_LockMutex(mtx); quadroAtual++; SDL_UnlockMutex(mtx);
    assert(tex_obter(POSTERJ) == 0);
    c = achar(POSTERJ); assert(c >= 0);
    SDL_LockMutex(mtx);
    assert(tirarFila(fila, &filaIni, filaFim) == c);
    SDL_UnlockMutex(mtx);
    assert(baixarParaItem(c, POSTERJ, local, sizeof local, &foiRede, NULL) == 1 && !foiRede);
    scanAntes = texOpacaVarreduras;
    SDL_LockMutex(mtx); paraDecode(c); SDL_UnlockMutex(mtx);
    esperar(c, DECODIFICADO);
    assert(itens[c].opaca == 1 && texOpacaVarreduras == scanAntes);
    SDL_FreeSurface(itens[c].sup); itens[c].sup = NULL;
    unlink(arq);
    puts("ok  WebP lossy simples em cache publica opaco sem varredura de pixels"); }

  SDL_LockMutex(mtx); rodando = 0; SDL_CondBroadcast(condDec); SDL_UnlockMutex(mtx);
  SDL_WaitThread(dec, NULL);
  { char arq[600]; nomeDeCache(POSTER, arq, sizeof arq); unlink(arq); }
  rmdir(DIR);
  puts("texbruto: tudo ok");
  return 0;
}
