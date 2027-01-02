// ROTEIRO — dirige o app REAL por um arquivo de passos e fotografa a tela.
//
// POR QUE EXISTE: as capturas do harness montam o estado com dados feitos
// para imitar a prancha; o app de verdade (frase real, catalogo real, perfil
// real) caia em combinacoes que ninguem olhava (dono, 15/12/2026). Com o
// roteiro, a foto e do app como ele roda, com as mesmas teclas que a pessoa
// aperta.
//
// Uso: NUVIO_ROTEIRO=passos.txt NUVIO_ROTEIRO_SAIDA=/tmp/fotos <app>
// Uma linha por passo (# comenta):
//   espera 800            ms antes do proximo passo
//   tecla OK|VOLTAR|CIMA|BAIXO|ESQ|DIR|AZUL|s   (aperta e solta)
//   segura OK 1500        (desce, repete a cada 50 ms e solta depois de N ms)
//   texto Crie uma lista  (digita, um caractere por evento de texto)
//   foto d8-05            (salva <saida>/d8-05.png do quadro desenhado)
//   serie d8-05m 12 40    (12 fotos, uma a cada 40 ms: movimento)
//   frio                  (nivel de gosto 0, sem mexer no perfil da conta)
//   lento 25000           (resposta local do Sense fica N ms em Pensando)
//   semrede               (dali em diante nenhum pedido sai; usar com NUVIO_DADOS
//                          numa COPIA dos dados: nada chega a conta)
//   tocar /tmp/video.mp4  (arquivo local no player; so depois de semrede)
//   trocaperfil           (o "Trocar de perfil" do menu; tela e PIN de sempre)
//   falha                 (com lento: o pedido termina em Erro, rede e local falharam)
//   abrir stremio:///detail/series/tt11280740   (o link do sistema: abre o titulo)
//   trfalso 1                                   (trailer falso tocando: prova a previa no Mac; 0 sem imagem, -1 desliga)
//   sair
// Sem NUVIO_ROTEIRO nada disto roda.
#include "roteiro.h"
#include "gl_compat.h"
#if defined(NV_WEBOS) || defined(NV_ALFA_RETO)
#include "alfareto.h"
#endif
#include "sdlcompat.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdlcompat.h"

#define RT_MAX 400
typedef struct { char cmd[12]; char arg[200]; int n, ms; } RtPasso;
static RtPasso passos[RT_MAX];
static int nPassos, atual, ativo, fotoPendente, serieResta, serieIntervalo, serieIdx, querSair;
static Uint32 proximo, serieProx;
static char saida[512] = "/tmp", fotoNome[200];
static SDL_Window *rtJanela;
/* "frio": so o nivel de gosto do perfil vira 0 (sem criar perfil na conta). */
static int rtFrio, rtLento, rtSemRede;
int roteiro_perfil_frio(void) { return rtFrio; }
int roteiro_sense_lento_ms(void) { return rtLento; }
/* "semrede": dali em diante nenhum pedido sai (rede.c falha como sem conexao).
   Para provar estados que escreveriam na conta: so a copia dos dados recebe. */
int roteiro_sem_rede(void) { return rtSemRede; }
/* "trocaperfil": o mesmo pedido do rodape do menu ("Trocar de perfil"); a tela
   de escolha e a de sempre (PIN incluso). Le e zera. */
static int rtTrocaPerfil, rtFalha;
int roteiro_sense_falha(void) { return rtFalha; }
int roteiro_pediu_trocar_perfil(void) { int v = rtTrocaPerfil; rtTrocaPerfil = 0; return v; }
void app_roteiro_tocar(const char *url) __attribute__((weak));
void deeplink_postar(const char *url) __attribute__((weak));
void trailer_teste_falso(int tocando) __attribute__((weak));
void detail_teste_progresso(double posSeg, double durSeg) __attribute__((weak));
/* fila propria: SDL_PushEvent com SDL_TEXTINPUT sintetico derrubava o app no
   macOS (SIGSEGV dentro do SDL); main.c le esta fila antes do SDL_PollEvent */
static SDL_Event fila[256];
static int filaIni, filaFim;
static void enfileirar(const SDL_Event *e) {
  int prox = (filaFim + 1) % 256;
  if (prox == filaIni) return;
  fila[filaFim] = *e; filaFim = prox;
}
int roteiro_evento(SDL_Event *e) {
  if (filaIni == filaFim) return 0;
  *e = fila[filaIni]; filaIni = (filaIni + 1) % 256;
  return 1;
}

void roteiro_iniciar(void) {
  const char *arq = getenv("NUVIO_ROTEIRO");
  FILE *f;
  char linha[256];
  if (!arq || !arq[0] || !(f = fopen(arq, "r"))) return;
  if (getenv("NUVIO_ROTEIRO_SAIDA")) snprintf(saida, sizeof saida, "%s", getenv("NUVIO_ROTEIRO_SAIDA"));
  while (nPassos < RT_MAX && fgets(linha, sizeof linha, f)) {
    RtPasso *p = &passos[nPassos];
    char *c = linha, *e;
    while (*c == ' ' || *c == '\t') c++;
    if (!*c || *c == '#' || *c == '\n') continue;
    e = c + strcspn(c, " \t\n");
    snprintf(p->cmd, sizeof p->cmd, "%.*s", (int)(e - c), c);
    c = e;
    while (*c == ' ' || *c == '\t') c++;
    snprintf(p->arg, sizeof p->arg, "%s", c);
    p->arg[strcspn(p->arg, "\n")] = 0;
    if (!strcmp(p->cmd, "serie")) {
      char nome[200];
      p->n = 10; p->ms = 40;
      if (sscanf(p->arg, "%199s %d %d", nome, &p->n, &p->ms) >= 1) snprintf(p->arg, sizeof p->arg, "%s", nome);
    }
    nPassos++;
  }
  fclose(f);
  ativo = nPassos > 0;
  proximo = SDL_GetTicks() + 1500;   // o primeiro quadro assenta antes
  printf("[roteiro] %d passos de %s -> %s\n", nPassos, arq, saida);
}

static SDL_Keycode tecla(const char *n, SDL_Scancode *sc) {
  *sc = SDL_SCANCODE_UNKNOWN;
  if (!strcmp(n, "OK")) return SDLK_RETURN;
  if (!strcmp(n, "VOLTAR")) return SDLK_ESCAPE;
  if (!strcmp(n, "CIMA")) return SDLK_UP;
  if (!strcmp(n, "BAIXO")) return SDLK_DOWN;
  if (!strcmp(n, "ESQ")) return SDLK_LEFT;
  if (!strcmp(n, "DIR")) return SDLK_RIGHT;
  if (!strcmp(n, "APAGAR")) return SDLK_BACKSPACE;
  if (!strcmp(n, "AZUL")) return SDLK_s;
  return SDL_GetKeyFromName(n);
}

static void teclaEvento(SDL_Keycode k, int tipo, int repete) {
  SDL_Event e;
  SDL_zero(e);
  e.type = (Uint32)tipo; e.key.state = tipo == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
  e.key.repeat = (Uint8)repete; e.key.timestamp = SDL_GetTicks();
  { SDL_Window *w = SDL_GetKeyboardFocus(); if (!w) w = rtJanela; if (w) e.key.windowID = SDL_GetWindowID(w); }
  e.key.keysym.sym = k; e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  if (k == SDLK_s) e.key.keysym.scancode = (SDL_Scancode)489;   /* AZUL = tecla azul do controle (NV_SCANCODE_BLUE) */
  enfileirar(&e);
}
static void apertar(SDL_Keycode k) {
  teclaEvento(k, SDL_KEYDOWN, 0);
  teclaEvento(k, SDL_KEYUP, 0);
}
/* "segura OK 1500": desce agora, repete a cada 50 ms como o controle e solta
   depois de N ms; os passos seguintes (espera, foto) correm com ela descida. */
static SDL_Keycode segK;
static Uint32 segFim, segRep;

void roteiro_quadro(void) {
  Uint32 agora;
  if (!ativo) return;
  agora = SDL_GetTicks();
  if (segK) {
    if ((Sint32)(agora - segFim) >= 0) { teclaEvento(segK, SDL_KEYUP, 0); printf("[roteiro] solta\n"); segK = 0; }
    else if ((Sint32)(agora - segRep) >= 0) { teclaEvento(segK, SDL_KEYDOWN, 1); segRep = agora + 50; }
  }
  if (serieResta > 0) {
    if ((Sint32)(agora - serieProx) >= 0 && !fotoPendente) {
      snprintf(fotoNome, sizeof fotoNome, "%s-%02d", passos[atual - 1].arg, serieIdx++);
      fotoPendente = 1;
      serieResta--;
      serieProx = agora + (Uint32)serieIntervalo;
    }
    return;
  }
  if (fotoPendente || (Sint32)(agora - proximo) < 0 || atual >= nPassos) {
    if (atual >= nPassos && !fotoPendente && !querSair) { ativo = 0; printf("[roteiro] fim\n"); }
    return;
  }
  { RtPasso *p = &passos[atual++];
    proximo = agora + 250;
    if (!strcmp(p->cmd, "espera")) proximo = agora + (Uint32)atoi(p->arg);
    else if (!strcmp(p->cmd, "tecla")) { SDL_Scancode sc; apertar(tecla(p->arg, &sc)); }
    else if (!strcmp(p->cmd, "segura")) {
      char nome[16] = ""; int ms = 1000; SDL_Scancode sc;
      sscanf(p->arg, "%15s %d", nome, &ms);
      if (segK) teclaEvento(segK, SDL_KEYUP, 0);
      segK = tecla(nome, &sc);
      teclaEvento(segK, SDL_KEYDOWN, 0);
      segFim = agora + (Uint32)ms; segRep = agora + 500;   /* 1a repeticao em 500 ms */
    }
    else if (!strcmp(p->cmd, "texto")) {
      for (const char *c = p->arg; *c; ) {
        SDL_Event e; int n = 1;
        unsigned char u = (unsigned char)*c;
        if (u >= 0xF0) n = 4; else if (u >= 0xE0) n = 3; else if (u >= 0xC0) n = 2;
        SDL_zero(e); e.type = SDL_TEXTINPUT;
        e.text.timestamp = SDL_GetTicks();
        { SDL_Window *w = SDL_GetKeyboardFocus(); if (!w) w = rtJanela; if (w) e.text.windowID = SDL_GetWindowID(w); }
        memcpy(e.text.text, c, (size_t)n); e.text.text[n] = 0;
        enfileirar(&e);
        c += n;
      }
    } else if (!strcmp(p->cmd, "foto")) { snprintf(fotoNome, sizeof fotoNome, "%s", p->arg); fotoPendente = 1; }
    else if (!strcmp(p->cmd, "serie")) { serieResta = p->n; serieIntervalo = p->ms; serieIdx = 0; serieProx = agora; }
    else if (!strcmp(p->cmd, "sair")) { querSair = 1; }
    else if (!strcmp(p->cmd, "frio")) { rtFrio = 1; }   /* perfil sem sinal de gosto (D8-01/03) */
    else if (!strcmp(p->cmd, "lento")) { rtLento = atoi(p->arg); }   /* resposta local segura N ms em Pensando (I1/I2) */
    else if (!strcmp(p->cmd, "semrede")) { rtSemRede = 1; }
    else if (!strcmp(p->cmd, "trocaperfil")) { rtTrocaPerfil = 1; }
    else if (!strcmp(p->cmd, "falha")) { rtFalha = 1; }   /* com lento: o pedido acaba em Erro */
    else if (!strcmp(p->cmd, "trfalso")) {
      if (trailer_teste_falso) trailer_teste_falso(atoi(p->arg));
    }
    else if (!strcmp(p->cmd, "progresso")) {   /* "progresso 5520 9840": andamento SO na memoria do titulo aberto */
      double ps = 0, ds = 0;
      if (sscanf(p->arg, "%lf %lf", &ps, &ds) == 2 && detail_teste_progresso) detail_teste_progresso(ps, ds);
    }
    else if (!strcmp(p->cmd, "abrir")) {   /* mesmo caminho do link do sistema (deeplink.c) */
      if (deeplink_postar) deeplink_postar(p->arg);
    }
    else if (!strcmp(p->cmd, "tocar")) {   /* arquivo local no player; exige semrede antes */
      if (rtSemRede && app_roteiro_tocar) app_roteiro_tocar(p->arg);
      else printf("[roteiro] tocar recusado: falta semrede\n");
    }
    printf("[roteiro] %s %s\n", p->cmd, p->arg); }
}

// Chamar logo ANTES do SwapWindow: le o quadro que vai para a tela.
void roteiro_antes_swap(SDL_Window *win) {
  int w, h;
  unsigned char *px;
  SDL_Surface *s;
  char cam[800];
  if (win) rtJanela = win;
  if (!fotoPendente || !win) return;
  fotoPendente = 0;
  SDL_GL_GetDrawableSize(win, &w, &h);
  if (w <= 0 || h <= 0) return;
  px = malloc((size_t)w * (size_t)h * 4u);
  s = nv_superficie(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  if (px && s) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
#ifdef NV_ALFA_RETO
    gpun_alfa_captura(px, (unsigned long)w * h);
#endif
    for (int y = 0; y < h; y++) {
      unsigned char *l = px + (size_t)(h - 1 - y) * (size_t)w * 4u;
      for (int x = 0; x < w; x++) l[x * 4 + 3] = 255;
      memcpy((char *)s->pixels + y * s->pitch, l, (size_t)w * 4u);
    }
    snprintf(cam, sizeof cam, "%s/%s.png", saida, fotoNome);
    if (IMG_SavePNG(s, cam) == 0) printf("[roteiro] foto %s (%dx%d)\n", cam, w, h);
  }
  if (s) SDL_FreeSurface(s);
  free(px);
}

int roteiro_quer_sair(void) { return querSair && !fotoPendente && serieResta == 0 && atual >= nPassos; }
