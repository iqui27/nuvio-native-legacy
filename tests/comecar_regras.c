// Começar: regras por evento de tecla pelo despacho de producao (app_evento),
// layout dentro da tela fora da prancha de TV e contagens da importacao. O
// que era de tests/comecar_shot.c (af636bb2) e continua valendo vive aqui;
// o Back retido de 700 ms saiu (parecer UX do Lote 3). As 21 pranchas ficam
// em tests/fluxo00_lote3_shot.c. Com -DNV_TOUCH_UI (comecar_shot.sh roda as
// duas) confere canvas retrato e desktop estreito.
#include "addons.h"
#include "ajustes.h"
#include "app.h"
#include "biblioteca.h"
#include "catalogo.h"
#include "celbotao.h"
#include "comecar.h"
#include "comecarregra.h"
#include "dados.h"
#include "escala.h"
#include "gfx.h"
#include "gl_compat.h"
#include "idioma.h"
#include "importar.h"
#include "importarfluxo.h"
#include "iptvfontes.h"
#include "perfis.h"
#include "registro.h"
#include "srvsetup.h"
#include "layout.h"
#include "login.h"
#include "novidades20.h"
#include "nv_tokens.h"
#include "logoapp.h"
#include "perfilinfantil.h"
#include "ponteiro.h"
#include "salvos.h"
#include "sistexto.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include "celular.h"
#include "tpkteclas.h"
#include <SDL2/SDL_image.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <sys/socket.h>
#include <unistd.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { I_NOME = 0, I_COR0 = 1, I_INFANTIL = 7, I_IDIOMA = 8, I_STREMIO = 0, I_AIO = 1, I_NUVIO = 2,
       I_ZERO = 3, I_CONTAS = 4, I_SERVIDORES = 5, I_AOVIVO = 6,
       I_TRAKT = 0, I_TV = 2, I_CH_CW = 3, I_CH_HIST = 5,
       B_VOLTAR = 100, B_PRINC = 101, B_SEC = 102, B_PULAR = 103 };
static GLuint fbo;
static Uint32 relogio = 1000;
static const char *dir, *saida;
static SDL_Window *janela;
static int telaW = 1920, telaH = 1080;
void teclado_teste_sistema(const char *t);   // teclado.c (uso de teste)
int biblioteca_teste_servidor_filtro(void);
void srvsetup_teste(const char *estado, int quem);   // srvsetup_teste.inc

// So as regras de TV usam estes; o build com toque so confere o layout.
#define SO_TV __attribute__((unused))
#define FALHA(...) do { fprintf(stderr, "FALHA: " __VA_ARGS__); fputc('\n', stderr); exit(1); } while (0)

// Recarrega os ajustes e devolve a escala de texto a 100% (ajustes_dir aplica a dele).
static void ajustes_com(const char *conteudo) {
  dados_gravar("ajustes.txt", conteudo);
  ajustes_dir(dir);
  gfx_escala_txt_definir(1);
}

static void quadro(void) {
  relogio += 16;
  comecar_atualizar(1.0f / 60.0f, relogio);
  celb_atualizar(1.0f / 60.0f);
  importarfluxo_passo();
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  ponteiro_quadro(relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glClear(GL_COLOR_BUFFER_BIT);
  comecar_desenhar(relogio);
}
static void quadros(int n) { while (n-- > 0) quadro(); }

static void evento(SDL_Keycode k, Uint32 tipo, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.repeat = (Uint8)repeat;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  app_evento(&e);
}
static void desce(SDL_Keycode k) { evento(k, SDL_KEYDOWN, 0); }
// O teclado do Fluxo 00 segue "aberto" enquanto esmaece: espera fechar.
static void sobe(SDL_Keycode k) {
  evento(k, SDL_KEYUP, 0);
  quadro();
  for (int i = 0; i < 40 && teclado_aberto(); i++) quadro();
}
static void tecla(SDL_Keycode k) { desce(k); sobe(k); }

static SO_TV int existe(void) {
  char *s = dados_ler(COMECAR_ARQ);
  int r = s && s[0];
  free(s);
  return r;
}
static SO_TV void contem(const char *agulha, int sim) {
  char *s = dados_ler(COMECAR_ARQ);
  if (!s || !strstr(s, agulha) != !sim) FALHA("comecar.txt %s '%s' (tem: %s)", sim ? "sem" : "com", agulha, s ? s : "(nada)");
  free(s);
}
static void apagar(void) {
  dados_apagar(COMECAR_ARQ);
  comecar_teste_esquecer();
}
static SO_TV void apagar_usuario(void) {
  dados_apagar("sessao.txt");
  dados_apagar("perfis.txt");
  dados_apagar("progresso.txt");
}
static void previa(const char *conteudo) {
  apagar();
  dados_gravar(COMECAR_ARQ, conteudo);
  comecar_teste_esquecer();
  comecar_abrir();
  quadro();
}

// Leva o foco a `id` so com setas (busca em largura sobre o foco geometrico).
static SO_TV void ir_para(int id) {
  static const SDL_Keycode SETAS[4] = { SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN };
  int inicio = comecar_foco(), fila[128], pai[128], via[128], ini = 0, fim = 0, p = comecar_passo();
  for (int i = 0; i < 128; i++) pai[i] = -1;
  fila[fim++] = inicio; pai[inicio] = inicio;
  while (ini < fim && pai[id] < 0) {
    int atual = fila[ini++];
    for (int d = 0; d < 4; d++) {
      comecar_teste_ir(p, atual);
      tecla(SETAS[d]);
      int f = comecar_foco();
      if (pai[f] < 0) { pai[f] = atual; via[f] = d; fila[fim++] = f; }
    }
  }
  if (pai[id] < 0) FALHA("passo %d: %d inalcancavel de %d", p + 1, id, inicio);
  comecar_teste_ir(p, inicio);
  int rota[128], n = 0;
  for (int i = id; i != inicio; i = pai[i]) rota[n++] = via[i];
  while (n) tecla(SETAS[rota[--n]]);
  assert(comecar_foco() == id);
}

static SO_TV void digitar(const char *txt) {
  assert(teclado_aberto());
  teclado_teste_modos(0, 0, 0);
  teclado_teste_sistema(txt);
  assert(!strcmp(teclado_texto(), txt));
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; i++) tecla(SDLK_DOWN);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!teclado_aberto());
  quadro();
}

// ------------------------------------------------------------------ layout
// Todo controle do passo cabe na tela, com largura e altura, sem sobrepor outro.
static void conferir_controles(const char *onde) {
  GfxRect r[32];
  int ids[32];
  float W = NV_LAYOUT_REAL_W, H = NV_LAYOUT_REAL_H;
  int n = comecar_teste_retangulos(r, 32);
  assert(comecar_teste_itens(ids, 32) == n && n > 0);
  for (int i = 0; i < n; i++) {
    if (r[i].w <= 0 || r[i].h <= 0 || r[i].x < -0.01f || r[i].y < -0.01f ||
        r[i].x + r[i].w > W + 0.01f || r[i].y + r[i].h > H + 0.01f)
      FALHA("%s passo %d: id %d fora da tela %.0fx%.0f: %.1f %.1f %.1f %.1f", onde, comecar_passo() + 1,
            ids[i], W, H, r[i].x, r[i].y, r[i].w, r[i].h);
    for (int j = 0; j < i; j++) {
      GfxRect q = r[j];
      if (!(r[i].x >= q.x + q.w - .01f || q.x >= r[i].x + r[i].w - .01f ||
            r[i].y >= q.y + q.h - .01f || q.y >= r[i].y + r[i].h - .01f))
        FALHA("%s passo %d: ids %d e %d sobrepostos", onde, comecar_passo() + 1, ids[i], ids[j]);
    }
  }
}

static void layout_passos(const char *onde, int specEsperada) {
  previa("estado=nenhum\nnome=Marina\n");
  for (int p = 0; p < 4; p++) {
    comecar_teste_ir(p, -1);
    quadros(3);
    if (comecar_teste_spec() != specEsperada) FALHA("%s: prancha de TV %d, esperado %d", onde, comecar_teste_spec(), specEsperada);
    conferir_controles(onde);
  }
  comecar_teste_ir(1, I_STREMIO);   // a subtela "Suas contas"
  quadros(3);
  conferir_controles(onde);
  apagar();
  quadros(40);
}

// PNG do quadro atual (o drawable inteiro), para conferir a composicao.
static int calarPng;   // matriz de todos os idiomas: mede sem gravar imagem
static void salvar_png(const char *nome) {
  char caminho[1024];
  if (!saida || calarPng) return;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, telaW, telaH, 32, SDL_PIXELFORMAT_ABGR8888);
  assert(s);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, telaW, telaH, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
  for (int y = 0; y < telaH / 2; y++) {   // GL le de baixo para cima
    Uint8 *a = (Uint8 *)s->pixels + y * s->pitch, *b = (Uint8 *)s->pixels + (telaH - 1 - y) * s->pitch, t;
    for (int x = 0; x < s->pitch; x++) { t = a[x]; a[x] = b[x]; b[x] = t; }
  }
  snprintf(caminho, sizeof caminho, "%s/%s.png", saida, nome);
  if (IMG_SavePNG(s, caminho)) FALHA("png %s: %s", caminho, IMG_GetError());
  SDL_FreeSurface(s);
  printf("png: %s.png %dx%d\n", nome, telaW, telaH);
}

// O mesmo caminho do main.c ao mudar de tamanho: no desktop a janela real
// (layout_janela_definir) e o drawable dela; no celular a superficie.
static void aplicar_tela(int w, int h, int desktop) {
  int dw = w, dh = h;
#ifdef NV_DESKTOP_UI
  if (desktop) {
    int jw = 0, jh = 0;
    SDL_SetWindowSize(janela, w, h);
    for (int i = 0; i < 50 && (jw != w || jh != h); i++) { SDL_PumpEvents(); SDL_GetWindowSize(janela, &jw, &jh); if (jw != w || jh != h) SDL_Delay(10); }
    SDL_GL_GetDrawableSize(janela, &dw, &dh);
    if (jw != w || jh != h || dw <= 0 || dh <= 0) FALHA("janela %dx%d pedida, %dx%d (drawable %dx%d)", w, h, jw, jh, dw, dh);
    if (dw > 1920 || dh > 1920) FALHA("drawable %dx%d maior que o FBO do teste", dw, dh);
    layout_janela_definir(jw, jh);
    layout_tela_definir(dw, dh);
    // Como o app: abaixo de NV_DESKTOP_BREAKPOINT a janela usa o layout compacto.
    if (layout_desktop_ativo() != (jw >= NV_DESKTOP_BREAKPOINT))
      FALHA("janela %dx%d: layout desktop %d (breakpoint %d)", w, h, layout_desktop_ativo(), NV_DESKTOP_BREAKPOINT);
    if (fabsf(NV_LAYOUT_REAL_W / NV_LAYOUT_REAL_H - (float)dw / (float)dh) > .02f)
      FALHA("layout %.0fx%.0f nao segue o drawable %dx%d", (double)NV_LAYOUT_REAL_W, (double)NV_LAYOUT_REAL_H, dw, dh);
  } else
#endif
  {
    (void)desktop;
    layout_modo_definir(1);
    layout_tela_definir(w, h);
    if ((w < h) != (NV_LAYOUT_REAL_W < NV_LAYOUT_REAL_H) ||
        fabsf(NV_LAYOUT_REAL_W / NV_LAYOUT_REAL_H - (float)w / (float)h) > .02f)
      FALHA("canvas %.0fx%.0f nao segue a superficie %dx%d", (double)NV_LAYOUT_REAL_W, (double)NV_LAYOUT_REAL_H, w, h);
  }
  telaW = dw; telaH = dh;
  glViewport(0, 0, dw, dh);
  gfx_tamanho_alvo(dw, dh);
}

// Passo 2 estreito: as opcoes ganham a largura toda (o nome "AIOManager" nao
// corta) e o painel desce; o Stremio mostra o endereco inteiro; a AIO, so add-ons.
// Painel do Stremio esperando: cada texto inteiro na tela e no painel, sem
// sobrepor outro, e o endereco nunca cortado com reticencias.
static void caixas_stremio(const char *nome) {
  GfxRect r[16];
  const char *n[16];
  int cortes = 0, q = comecar_teste_caixas(r, n, 16, &cortes), temEndereco = 0;
  if (!q && comecar_teste_spec()) { printf("stremio: %s prancha de TV (geometria nav21)\n", nome); return; }
  if (q < 1 || strcmp(n[0], "painel")) { FALHA("%s: painel do Stremio sem medidas", nome); return; }
  if (cortes) FALHA("%s: endereco do Stremio cortado com reticencias", nome);
  for (int i = 1; i < q; i++) {
    GfxRect a = r[i];
    if (!strcmp(n[i], "endereco")) temEndereco = 1;
    if (a.w <= 0 || a.h <= 0 || a.x < -.5f || a.y < -.5f || a.x + a.w > NV_LAYOUT_REAL_W + .5f || a.y + a.h > NV_LAYOUT_REAL_H + .5f)
      FALHA("%s: %s fora da janela (%.0f,%.0f %.0fx%.0f em %.0fx%.0f)", nome, n[i], a.x, a.y, a.w, a.h,
            (double)NV_LAYOUT_REAL_W, (double)NV_LAYOUT_REAL_H);
    if (a.x < r[0].x - .5f || a.y < r[0].y - .5f || a.x + a.w > r[0].x + r[0].w + .5f || a.y + a.h > r[0].y + r[0].h + .5f)
      FALHA("%s: %s fora do painel (%.0f,%.0f %.0fx%.0f; painel %.0f,%.0f %.0fx%.0f)", nome, n[i], a.x, a.y, a.w, a.h,
            r[0].x, r[0].y, r[0].w, r[0].h);
    for (int j = 1; j < i; j++) {
      GfxRect c = r[j];
      if (a.x < c.x + c.w - .5f && c.x < a.x + a.w - .5f && a.y < c.y + c.h - .5f && c.y < a.y + a.h - .5f)
        FALHA("%s: %s sobrepoe %s", nome, n[i], n[j]);
    }
  }
  if (!comecar_teste_spec() && r[0].w < 900.0f * gfx_escala_tela_txt() && !temEndereco) FALHA("%s: painel estreito sem o endereco medido", nome);
  {
    int temCodigo = 0, temQr = 0;
    for (int i = 1; i < q; i++) {
      if (!strcmp(n[i], "codigo")) temCodigo = 1;
      if (!strcmp(n[i], "qr")) {
        temQr = 1;
        // QR menor que 96 nao le; o piso antigo forcava 96 por cima do orcamento.
        if (r[i].w < 96.0f - .5f || fabsf(r[i].w - r[i].h) > .5f) FALHA("%s: QR ilegivel %.1fx%.1f", nome, r[i].w, r[i].h);
      }
    }
    if (!comecar_teste_spec() && !temCodigo) FALHA("%s: painel do Stremio sem o codigo", nome);
    if (!temQr) printf("stremio: %s sem QR (codigo e endereco inteiros)\n", nome);
  }
  printf("stremio: %s %d caixas, painel %.0fx%.0f\n", nome, q, r[0].w, r[0].h);
}

static void passo2_estreito(const char *nome, int retrato) {
  GfxRect r[32];
  int ids[32];
  previa("estado=nenhum\nnome=Marina\n");
  comecar_teste_ir(1, I_AIO);
  quadros(40);
  int n = comecar_teste_retangulos(r, 32);
  assert(comecar_teste_itens(ids, 32) == n);
  for (int i = 0; i < n; i++)
    if (ids[i] == I_AIO && retrato && r[i].w < NV_LAYOUT_REAL_W - 250.0f)   // margem a margem (120 de cada lado)
      FALHA("%s: opcao AIOManager com %.0f de %.0f (devia empilhar)", nome, r[i].w, (double)NV_LAYOUT_REAL_W);
  char b[96];
  importarfluxo_teste(IMPF_STREMIO, IMPF_ESPERA, "K7QX2M", "https://www.stremio.com/link", 0, 0);
  comecar_teste_ir(1, I_STREMIO); comecar_teste_medir(); quadros(20);
  snprintf(b, sizeof b, "%s-stremio", nome); salvar_png(b);
  caixas_stremio(nome);
  // Erro, cancelamento e nova espera sem codigo: o codigo antigo (real, ja
  // desenhado) nao volta, nem o QR nem o "Esperando o celular".
  {
    static const struct { ImpfEstado e; const char *cod, *o; } FORA[] = {
      { IMPF_ERRO, "K7QX2M", "erro" }, { IMPF_PARADO, "K7QX2M", "cancelado" }, { IMPF_ESPERA, "", "espera-sem-codigo" },
    };
    for (unsigned f = 0; f < sizeof FORA / sizeof *FORA; f++) {
      GfxRect rr[16]; const char *nn[16];
      importarfluxo_teste(IMPF_STREMIO, FORA[f].e, FORA[f].cod, FORA[f].e == IMPF_ESPERA ? "" : "https://www.stremio.com/link", 0, 0);
      comecar_teste_medir(); quadros(6);
      if (comecar_teste_caixas(rr, nn, 16, NULL)) FALHA("%s: QR/espera do Stremio desenhados em %s", nome, FORA[f].o);
    }
  }
  importarfluxo_teste(IMPF_AIOM, IMPF_OK, "", "", 3, 0);
  comecar_teste_ir(1, I_AIO); quadros(20);
  snprintf(b, sizeof b, "%s-aio-ok", nome); salvar_png(b);
  importarfluxo_teste(IMPF_AIOM, IMPF_ERRO, "", "", 0, 0);
  comecar_teste_ir(1, B_PRINC); quadros(20);
  snprintf(b, sizeof b, "%s-aio-erro-foco-rodape", nome); salvar_png(b);
  importarfluxo_teste(IMPF_NENHUM, IMPF_PARADO, "", "", 0, 0);
  apagar(); quadros(40);
}

static void layout(void) {
  static const float ESCALAS[] = { .8f, .85f, .9f, 1, 1.1f, 1.2f, 1.3f };
  char onde[96];
#ifdef NV_TOUCH_UI
  static const struct { int w, h, desktop; const char *nome; } TELAS[] = {
#ifdef NV_DESKTOP_UI
    { 900, 800, 1, "desktop-900x800" }, { 1280, 1024, 1, "desktop-1280x1024" }, { 1600, 900, 1, "desktop-1600x900" },
#else
    { 1080, 1920, 0, "retrato-1080x1920" }, { 1920, 1080, 0, "paisagem-1920x1080" },
#endif
  };
  for (unsigned t = 0; t < sizeof TELAS / sizeof *TELAS; t++) {
    aplicar_tela(TELAS[t].w, TELAS[t].h, TELAS[t].desktop);
    for (unsigned i = 0; i < sizeof ESCALAS / sizeof *ESCALAS; i++) {
      gfx_escala_txt_definir(ESCALAS[i]);
      snprintf(onde, sizeof onde, "%s %.0f%% (layout %.0fx%.0f, drawable %dx%d)", TELAS[t].nome, ESCALAS[i] * 100,
               (double)NV_LAYOUT_REAL_W, (double)NV_LAYOUT_REAL_H, telaW, telaH);
      layout_passos(onde, NV_LAYOUT_REAL_W == 1920.0f && NV_LAYOUT_REAL_H == 1080.0f && ESCALAS[i] <= 1);
      if (ESCALAS[i] == 1 || ESCALAS[i] == 1.3f) {
        snprintf(onde, sizeof onde, "%s-%.0f", TELAS[t].nome, ESCALAS[i] * 100);
        passo2_estreito(onde, TELAS[t].w < TELAS[t].h);
        if (ESCALAS[i] == 1.3f) {
          // Traducoes longas no mesmo 130%: o painel apertado recalcula com as
          // linhas efetivas de cada idioma (o frances estourava a espera).
          // Todos os idiomas medem; fr/de/ru/el tambem gravam a imagem.
          for (int l = 0; l < IDIOMA_N; l++) {
            char aj[32];
            snprintf(aj, sizeof aj, "idioma %d\n", l);
            ajustes_com(aj);
            aplicar_tela(TELAS[t].w, TELAS[t].h, TELAS[t].desktop);   // os ajustes recarregados voltam a tela
            gfx_escala_txt_definir(1.3f);
            snprintf(onde, sizeof onde, "%s-130-%s", TELAS[t].nome, idioma_iso(l));
            calarPng = !(l == IDIOMA_FR || l == IDIOMA_DE || l == IDIOMA_RU || l == IDIOMA_EL);
            passo2_estreito(onde, TELAS[t].w < TELAS[t].h);
            calarPng = 0;
          }
          ajustes_com("idioma 0\n");
          aplicar_tela(TELAS[t].w, TELAS[t].h, TELAS[t].desktop);
          gfx_escala_txt_definir(ESCALAS[i]);
        }
      }
    }
    printf("layout: %s (drawable %dx%d, layout %.0fx%.0f) dentro da tela\n", TELAS[t].nome, telaW, telaH,
           (double)NV_LAYOUT_REAL_W, (double)NV_LAYOUT_REAL_H);
  }
#ifdef NV_DESKTOP_UI
  // Janelas fora da matriz de layout (o app nao impoe minimo): o painel do
  // Stremio na escala maxima, em todos os idiomas. 900x900 com grego deixava
  // 73,5 para o QR e o piso de 96 empurrava a espera para fora.
  {
    static const struct { int w, h; const char *nome; } EXTRAS[] = {
      { 900, 900, "desktop-900x900" }, { 800, 600, "desktop-800x600" },
    };
    for (unsigned t = 0; t < sizeof EXTRAS / sizeof *EXTRAS; t++)
      for (int l = 0; l < IDIOMA_N; l++) {
        char aj[32];
        snprintf(aj, sizeof aj, "idioma %d\n", l);
        ajustes_com(aj);
        aplicar_tela(EXTRAS[t].w, EXTRAS[t].h, 1);
        gfx_escala_txt_definir(1.3f);
        snprintf(onde, sizeof onde, "%s-130-%s", EXTRAS[t].nome, idioma_iso(l));
        calarPng = !(l == IDIOMA_FR || l == IDIOMA_EL);
        passo2_estreito(onde, 0);
        calarPng = 0;
      }
    ajustes_com("idioma 0\n");
  }
#endif
  gfx_escala_txt_definir(1);
#else
  for (unsigned i = 0; i < sizeof ESCALAS / sizeof *ESCALAS; i++) {
    gfx_escala_txt_definir(ESCALAS[i]);
    snprintf(onde, sizeof onde, "TV %.0f%%", ESCALAS[i] * 100);
    layout_passos(onde, ESCALAS[i] <= 1);
  }
  gfx_escala_txt_definir(1);
  // Traducoes longas: os chips do passo 3 quebram em vez de cortar.
  static const int LONGAS[] = { IDIOMA_RU, IDIOMA_EL, IDIOMA_UK, IDIOMA_DE };
  for (unsigned i = 0; i < sizeof LONGAS / sizeof *LONGAS; i++) {
    char a[64];
    snprintf(a, sizeof a, "idioma %d\n", LONGAS[i]);
    ajustes_com(a);
    snprintf(onde, sizeof onde, "TV idioma %d", LONGAS[i]);
    layout_passos(onde, 1);
  }
  ajustes_com("idioma 0\n");
  puts("layout: TV em 80..130% e traducoes longas dentro da tela");
#endif
}

// A ponte /tmp/nuvio-key (main.c): so o sym, scancode 0, KEYDOWN e KEYUP.
static void ponte(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; app_evento(&e);
  e.type = SDL_KEYUP; app_evento(&e);
  quadro();
}
// O smoke do Mac: "ok" e "back" pela ponte no teclado do nome (o editor do
// desktop no build desktop, o da TV nos outros), varias vezes seguidas.
static void regras_ponte(void) {
#ifdef NV_DESKTOP_UI
  aplicar_tela(1600, 900, 1);
#elif defined(NV_TOUCH_UI)
  aplicar_tela(1920, 1080, 0);
#endif
  previa("estado=nenhum\nnome=\n");
  comecar_teste_ir(0, I_NOME);
  for (int i = 0; i < 3; i++) {
    ponte(SDLK_RETURN);
    if (!teclado_aberto()) FALHA("ponte %d: ok nao abriu o teclado do nome", i);
    ponte(SDLK_AC_BACK);
    quadros(40);   // o teclado do nome ainda "aberto" enquanto esmaece
    if (teclado_aberto() || !comecar_aberto()) FALHA("ponte %d: back nao fechou so o teclado", i);
  }
#ifdef NV_DESKTOP_UI
  ponte(SDLK_RETURN); assert(teclado_aberto());
  { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_TEXTINPUT; snprintf(e.text.text, sizeof e.text.text, "Ana"); app_evento(&e); }
  ponte(SDLK_RETURN);
  if (teclado_aberto()) FALHA("ponte: ok no editor do desktop nao concluiu o nome");
#endif
  ponte(SDLK_AC_BACK);
  if (comecar_aberto()) FALHA("ponte: back no passo 1 nao fechou o Comecar");
  apagar(); quadros(40);
  puts("ponte: ok/back sem scancode (KEYDOWN+KEYUP) abrem e fecham o teclado e o Comecar");
}

#ifndef NV_TOUCH_UI
// ------------------------------------------------------------------ regras
static void regras_perfil(void) {
  // Passo 1: OK no campo abre o teclado da TV; o nome so vai ao disco no fim.
  apagar(); apagar_usuario(); comecar_abrir(); quadro();
  assert(comecar_passo() == 0 && comecar_foco() == I_NOME && !existe());
  tecla(SDLK_RETURN);
  digitar("so");
  assert(comecar_foco() == B_PRINC && !existe());
  // Cancelar o teclado (Escape e o Back da TV) deixa o nome e nao volta passo.
  ir_para(I_NOME); tecla(SDLK_RETURN); assert(teclado_aberto());
  tecla(SDLK_ESCAPE);
  assert(!teclado_aberto() && comecar_passo() == 0 && comecar_aberto() && !existe());
  ir_para(I_NOME); tecla(SDLK_RETURN); assert(teclado_aberto());
  desce(SDLK_AC_BACK);                       // fecha o teclado
  SDL_Delay(300);
  desce(SDLK_AC_BACK);                       // a mesma tecla retida (TPK: repeat 0)
  quadros(40);
  assert(!teclado_aberto() && comecar_passo() == 0 && comecar_aberto());
  sobe(SDLK_AC_BACK);
  assert(comecar_aberto() && !existe());
  // Ordem do passo: campo, cores, Kids, idioma, rodape.
  ir_para(I_NOME);
  tecla(SDLK_DOWN); assert(comecar_foco() >= I_COR0 && comecar_foco() < I_INFANTIL);
  tecla(SDLK_DOWN); assert(comecar_foco() == I_INFANTIL);
  { int k = perfil_infantil_ativo();       // OK troca a marca real do perfil (sem PIN)
    tecla(SDLK_RETURN); assert(perfil_infantil_ativo() == !k);
    tecla(SDLK_RETURN); assert(perfil_infantil_ativo() == k);
    // Primeiro gesto na TV: KEYDOWNs separados com repeat 0 e nenhum KEYUP.
    desce(SDLK_RETURN); desce(SDLK_RETURN); evento(SDLK_RETURN, SDL_KEYDOWN, 1); quadro();
    assert(perfil_infantil_ativo() == !k);
    // Outro OK fisico no meio e aperto novo e nao solta o Return retido.
    desce(SDLK_KP_ENTER); quadro(); assert(perfil_infantil_ativo() == k);
    sobe(SDLK_KP_ENTER);
    desce(SDLK_RETURN); quadro(); assert(perfil_infantil_ativo() == k);
    sobe(SDLK_RETURN);
    // Perda real de foco solta o gesto: o proximo KEYDOWN e aperto novo.
    desce(SDLK_RETURN); quadro(); assert(perfil_infantil_ativo() == !k);
    { SDL_Event e; memset(&e, 0, sizeof e);
      e.type = SDL_WINDOWEVENT; e.window.event = SDL_WINDOWEVENT_FOCUS_LOST; app_evento(&e); }
    desce(SDLK_RETURN); quadro(); assert(perfil_infantil_ativo() == k);
    sobe(SDLK_RETURN); }
  tecla(SDLK_DOWN); assert(comecar_foco() == I_IDIOMA);
  { char antes[64];
    snprintf(antes, sizeof antes, "%s", ajustes_idioma_nome());
    tecla(SDLK_RETURN); assert(strcmp(antes, ajustes_idioma_nome()));
    ajustes_com("idioma 0\n"); }
  tecla(SDLK_DOWN); assert(comecar_foco() >= B_VOLTAR && !existe());
  // Continuar com nome vazio reabre o teclado em vez de avancar.
  apagar(); comecar_abrir(); quadro();
  ir_para(B_PRINC); tecla(SDLK_RETURN);
  assert(comecar_passo() == 0 && teclado_aberto());
  tecla(SDLK_ESCAPE);
  assert(comecar_passo() == 0 && !teclado_aberto() && comecar_aberto());
  apagar(); quadros(40);
  puts("regras: perfil, teclado e gestos fisicos");
}

static void regras_fim(void) {
  // Ir para a Home grava feito + nome, uma vez so.
  previa("estado=nenhum\nnome=so\n");
  tecla(SDLK_RETURN); assert(comecar_passo() == 1 && comecar_foco() == I_CONTAS);
  ir_para(B_PRINC); tecla(SDLK_RETURN); assert(comecar_passo() == 2);
  ir_para(I_TV); tecla(SDLK_RETURN); assert(comecar_passo() == 3);
  tecla(SDLK_ESCAPE);
  assert(comecar_passo() == 2 && comecar_aberto() && comecar_foco() == I_TV);
  tecla(SDLK_RETURN); assert(comecar_passo() == 3 && comecar_foco() == B_PRINC);
  tecla(SDLK_RETURN);
  assert(!comecar_aberto() && comecar_pedido() == COMECAR_PEDIU_NADA);
  contem("estado=feito", 1); contem("nome=so", 1);
  comecar_decidir(1);                      // feito: nunca mais, nem com login novo
  assert(!comecar_aberto());
  quadros(40);
  // Fazer o tour pede o tour, grava feito e sai com fade.
  previa("estado=nenhum\nnome=so\n");
  tecla(SDLK_RETURN); ir_para(B_PRINC); tecla(SDLK_RETURN);
  ir_para(I_TV); tecla(SDLK_RETURN); assert(comecar_passo() == 3);
  ir_para(B_SEC); tecla(SDLK_RETURN);
  assert(!comecar_aberto() && comecar_visivel());
  assert(novidades20_aberto());            // app_evento consome o pedido e abre o tour
  quadros(60);
  assert(!comecar_visivel());
  for (int i = 0; i < 4 && novidades20_aberto(); i++) {
    tecla(SDLK_ESCAPE);                    // o guia pergunta se quer sair...
    tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);  // ...Fechar o guia...
    tecla(SDLK_RETURN);                    // ...e OK confirma
    for (int f = 0; f < 30; f++) { relogio += 16; novidades20_atualizar(1.0f / 60.0f, relogio); }
  }
  if (novidades20_aberto()) FALHA("tour: Back nao fechou o guia");
  contem("estado=feito", 1);
  // Nome e cor vao juntos, so no fim; fechar o app antes nao deixa rastro.
  apagar(); comecar_abrir(); quadro();
  tecla(SDLK_RETURN); digitar("Lia");
  ir_para(I_COR0 + 2); tecla(SDLK_RETURN);
  ir_para(B_PRINC); tecla(SDLK_RETURN); ir_para(B_PRINC); tecla(SDLK_RETURN);
  ir_para(I_TV); tecla(SDLK_RETURN);
  assert(comecar_passo() == 3 && !existe());
  comecar_teste_esquecer();
  assert(!existe());
  comecar_abrir(); quadro();
  tecla(SDLK_RETURN); digitar("Lia");
  ir_para(I_COR0 + 2); tecla(SDLK_RETURN);
  ir_para(B_PRINC); tecla(SDLK_RETURN); ir_para(B_PRINC); tecla(SDLK_RETURN);
  ir_para(I_TV); tecla(SDLK_RETURN); tecla(SDLK_RETURN);
  assert(!comecar_aberto());
  contem("estado=feito", 1); contem("nome=Lia", 1); contem("cor=2", 1);
  quadros(40);
  // Back no passo 1 fecha sem gravar o que foi digitado.
  apagar(); comecar_abrir(); quadro();
  tecla(SDLK_RETURN); digitar("zz");
  tecla(SDLK_ESCAPE);
  assert(!comecar_aberto() && !existe());
  quadros(40);
  // Reaberto com dados gravados, Back ate fechar deixa tudo como estava.
  previa("estado=feito\nnome=Ana\ncor=3\n");
  tecla(SDLK_RETURN); assert(comecar_passo() == 1);
  tecla(SDLK_AC_BACK); assert(comecar_passo() == 0);
  tecla(SDLK_AC_BACK); assert(!comecar_aberto());
  contem("estado=feito", 1); contem("nome=Ana", 1); contem("cor=3", 1);
  quadros(40);
  // Back da TV retido (KEYDOWNs com repeat 0, sem KEYUP, >250 ms) volta UM passo.
  previa("estado=nenhum\nnome=Ana\n");
  tecla(SDLK_RETURN); ir_para(B_PRINC); tecla(SDLK_RETURN); assert(comecar_passo() == 2);
  desce(SDLK_AC_BACK); quadro(); assert(comecar_passo() == 1);
  for (int i = 0; i < 6; i++) { SDL_Delay(120); desce(SDLK_AC_BACK); quadro(); }
  assert(comecar_passo() == 1 && comecar_aberto());
  sobe(SDLK_AC_BACK);
  tecla(SDLK_AC_BACK); assert(comecar_passo() == 0 && comecar_aberto());
  // O KEYUP do Back que fechou o Comecar nao vaza para a tela de baixo.
  desce(SDLK_AC_BACK); assert(!comecar_aberto());
  desce(SDLK_AC_BACK); sobe(SDLK_AC_BACK);
  assert(!comecar_aberto());
  contem("feito", 0);
  quadros(40);
  // Pular tudo grava feito de qualquer passo.
  for (int p = 0; p < 3; p++) {
    previa("estado=nenhum\nnome=Ana\n");
    for (int i = 0; i < p; i++) { ir_para(B_PRINC); tecla(SDLK_RETURN); }
    assert(comecar_passo() == p);
    ir_para(B_PULAR); tecla(SDLK_RETURN);
    assert(!comecar_aberto());
    contem("estado=feito", 1);
    quadros(40);
  }
  puts("regras: conclusao, tour, gravacao, Back e Pular tudo");
}

static void regras_instalacao(void) {
  static const char *const ARQS[3] = { "sessao.txt", "perfis.txt", "progresso.txt" };
  for (int k = 0; k < 3; k++) {             // upgrade: dados de antes, sem comecar.txt
    apagar(); apagar_usuario();
    dados_gravar(ARQS[k], "x\n");
    comecar_marcar_dados();
    comecar_decidir(0);
    assert(!comecar_aberto() && !existe());
    comecar_teste_esquecer();
    dados_gravar(ARQS[k], "x\n");
    comecar_marcar_dados();
    comecar_decidir(1);
    assert(!comecar_aberto() && !existe());
  }
  apagar(); apagar_usuario();               // instalacao limpa: so login novo abre
  comecar_marcar_dados();
  comecar_decidir(1);
  assert(comecar_aberto() && comecar_passo() == 0);
  apagar(); apagar_usuario();
  comecar_marcar_dados();
  comecar_decidir(0);
  assert(!comecar_aberto());
  quadros(40);
  puts("regras: instalacao limpa x upgrade");
}

static void regras_ajustes(void) {
  // Passo 3: os chips mudam o ajuste real no lugar, nunca o comecar.txt.
  previa("estado=nenhum\nnome=so\n");
  tecla(SDLK_RETURN); ir_para(B_PRINC); tecla(SDLK_RETURN); assert(comecar_passo() == 2);
  ir_para(I_CH_CW);
  { int op = ajustes_rapido_op("cwFonteLocal");
    char v[64];
    snprintf(v, sizeof v, "%s", ajustes_rapido_valor(op));
    tecla(SDLK_RETURN); assert(strcmp(v, ajustes_rapido_valor(op)));
    for (int i = 0; i < 8 && strcmp(v, ajustes_rapido_valor(op)); i++) tecla(SDLK_RETURN);
    assert(!strcmp(v, ajustes_rapido_valor(op))); }
  assert(comecar_passo() == 2);
  contem("estado=nenhum", 1);
  ajustes_com("idioma 0\ncontinueWatchingEnabled 1\n");
  assert(ajustes_rapido_op("cwFonteLocal") < 0);
  const float escalas[] = { 1.0f, 1.3f };
  for (int e = 0; e < 2; e++) {
    int itens[32];
    gfx_escala_txt_definir(escalas[e]);
    int n = comecar_teste_itens(itens, 32);
    for (int i = 0; i < n; i++)
      if (itens[i] == I_CH_CW) FALHA("chip de Continuar inativo aparece a %.0f%%", escalas[e] * 100.0f);
    comecar_teste_ir(2, I_TRAKT);
    ir_para(I_CH_HIST);
  }
  ajustes_com("idioma 0\ntecladoAndroidLocal 0\n");
  apagar(); quadros(40);
  puts("regras: chips mudam ajustes reais; inativos somem nos dois layouts");
}

// AIOManager: OK abre o celb real; o Back pelo despacho fecha o cartao,
// cancela a espera e fica no passo; OK reabre; Pular tudo encerra.
static void regras_aio(void) {
  previa("estado=nenhum\nnome=so\n");
  tecla(SDLK_RETURN); assert(comecar_passo() == 1);
  tecla(SDLK_RETURN); assert(comecar_teste_contas() && comecar_foco() == I_STREMIO);
  ir_para(I_AIO); tecla(SDLK_RETURN); quadros(5);
  if (!celb_embutido(CELB_IMPORTAR)) {
    puts("aio: celb indisponivel neste ambiente; Back da AIO nao exercitado");
    importarfluxo_cancelar(); apagar(); quadros(40);
    return;
  }
  assert(importarfluxo_estado() == IMPF_ESPERA && comecar_passo() == 1);
  desce(SDLK_AC_BACK); quadro();
  assert(!celb_embutido(CELB_IMPORTAR) && importarfluxo_estado() == IMPF_PARADO);
  assert(comecar_aberto() && comecar_passo() == 1 && comecar_foco() == I_AIO);
  SDL_Delay(300); desce(SDLK_AC_BACK); quadro();   // a mesma tecla retida
  assert(comecar_aberto() && comecar_passo() == 1);
  sobe(SDLK_AC_BACK);
  tecla(SDLK_RETURN); quadros(5);
  assert(celb_embutido(CELB_IMPORTAR) && importarfluxo_estado() == IMPF_ESPERA);
  tecla(SDLK_ESCAPE); quadro();
  assert(!celb_embutido(CELB_IMPORTAR) && importarfluxo_estado() == IMPF_PARADO && comecar_passo() == 1);
  tecla(SDLK_RETURN); quadros(5);
  assert(celb_embutido(CELB_IMPORTAR));
  importarfluxo_teste(IMPF_AIOM, IMPF_ESPERA, "", "", 0, 0);
  ir_para(B_PULAR); tecla(SDLK_RETURN); quadro();
  assert(!comecar_aberto() && importarfluxo_estado() == IMPF_PARADO && !celb_embutido(CELB_IMPORTAR));
  quadros(40);
  puts("aio: Back pelo despacho fecha o celb e cancela; OK reabre; Pular tudo encerra");
}

// Contagens: so o que entrou de verdade (duplicatas e falhas fora).
static void contagem(const char *const *urls, int na, const char *const *imdbs, int nt, int ea, int et) {
  importarfluxo_teste_chegou(IMPF_STREMIO, urls, na, imdbs, nt);
  importarfluxo_passo();
  assert(importarfluxo_estado() == IMPF_OK);
  if (importarfluxo_addons() != ea || importarfluxo_titulos() != et)
    FALHA("contagem: %d add-ons/%d titulos, esperado %d/%d", importarfluxo_addons(), importarfluxo_titulos(), ea, et);
}
static void regras_contagens(void) {
  static const char *const A[] = { "https://a.test/manifest.json" };
  static const char *const ABBC[] = { "https://a.test/manifest.json", "https://b.test/manifest.json",
                                      "https://b.test/manifest.json", "https://c.test/manifest.json" };
  static const char *const D[] = { "https://d.test/manifest.json" };
  static const char *const X[] = { "tt0000001" };
  static const char *const XYY[] = { "tt0000001", "tt0000002", "tt0000002" };
  static const char *const Z[] = { "tt0000003" };
  AddonRemoto ad[1] = { { "A", "https://a.test/manifest.json", 1 } };
  assert(addons_definir_lista(ad, 1));
  CatItem x = {0};
  snprintf(x.imdb, sizeof x.imdb, "tt0000001");
  snprintf(x.tipo, sizeof x.tipo, "movie");
  if (!salvos_tem(x.imdb)) salvos_definir(&x, 1);
  contagem(A, 1, X, 1, 0, 0);               // 0: tudo ja estava
  contagem(D, 1, Z, 1, 1, 1);               // 1
  contagem(ABBC, 4, XYY, 3, 2, 1);          // n, com duplicatas na lista e no app
  contagem(NULL, 0, NULL, 0, 0, 0);
  importarfluxo_cancelar();
  puts("regras: contagens 0/1/n e duplicatas");
}

// ------------------------------------------- gestos pelo despacho de producao
// Pela fila real do SDL, como main.c: tpkteclas_evento traduz, SDL_PushEvent
// enfileira e o laco de SDL_PollEvent entrega a app_evento.
static void tpk(const char *nome, int apertou) {
  SDL_Event e, ev;
  if (!tpkteclas_evento(nome, apertou, &e)) FALHA("tpk sem mapa: %s", nome);
  if (SDL_PushEvent(&e) != 1) FALHA("SDL_PushEvent recusou %s", nome);
  while (SDL_PollEvent(&ev))
    if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) app_evento(&ev);
}

// Roda antes de qualquer outra tecla do processo: nenhum KEYUP visto ainda.
static void regras_primeiro_gesto(void) {
  previa("estado=nenhum\nnome=Ana\n");
  comecar_teste_ir(0, B_PRINC);
  // A TV manda o OK retido como KEYDOWNs com repeat 0 e nenhum KEYUP.
  tpk("Return", 1); quadro(); tpk("Return", 1); quadro(); tpk("Return", 1); quadro();
  if (comecar_passo() != 1) FALHA("primeiro gesto: %d passos com um OK retido", comecar_passo());
  // Mesmo sym (SDLK_RETURN), outra tecla fisica (scancode): aperto novo, que
  // nao solta o Return retido.
  comecar_teste_ir(1, B_PRINC);
  tpk("KP_Enter", 1); quadro();
  if (comecar_passo() != 2) FALHA("KP_Enter no meio do Return nao avancou (%d)", comecar_passo());
  tpk("KP_Enter", 0); quadro();
  comecar_teste_ir(2, B_PRINC);
  tpk("Return", 1); quadro();
  if (comecar_passo() != 2) FALHA("KEYUP do KP_Enter soltou o Return retido (%d)", comecar_passo());
  tpk("Select", 1); quadro(); tpk("Select", 1); quadro();
  if (comecar_passo() != 3) FALHA("Select (terceira tecla fisica) devia avancar uma vez (%d)", comecar_passo());
  tpk("Select", 0); tpk("Return", 0); quadro();
  // Back retido pela TV: um passo so, ate o KEYUP; repeat 0 a 300 ms nao atravessa.
  tpk("XF86Back", 1); quadro();
  if (comecar_passo() != 2) FALHA("Back nao voltou um passo (%d)", comecar_passo());
  SDL_Delay(300); tpk("XF86Back", 1); quadro(); SDL_Delay(300); tpk("XF86Back", 1); quadro();
  if (!comecar_aberto() || comecar_passo() != 2) FALHA("Back retido atravessou passos");
  tpk("XF86Back", 0); quadro();
  // XF86Back e Escape: o mesmo Voltar, teclas fisicas diferentes. O Escape
  // no meio do Back retido volta outro passo; o KEYUP dele nao solta o Back,
  // e a rajada do Back (repeat 0) segue engolida, sem fechar o Comecar.
  comecar_teste_ir(2, B_PRINC);
  tpk("XF86Back", 1); quadro();
  if (comecar_passo() != 1) FALHA("XF86Back nao voltou um passo (%d)", comecar_passo());
  tpk("Escape", 1); quadro();
  if (comecar_passo() != 0) FALHA("Escape no meio do XF86Back retido foi engolido (%d)", comecar_passo());
  tpk("Escape", 0); quadro();
  tpk("XF86Back", 1); quadro(); tpk("XF86Back", 1); quadro();
  if (!comecar_aberto() || comecar_passo() != 0) FALHA("KEYUP do Escape soltou o XF86Back retido (aberto %d passo %d)", comecar_aberto(), comecar_passo());
  tpk("XF86Back", 0); quadro();
  importarfluxo_cancelar(); apagar(); quadros(40);
  puts("gestos: primeiro OK retido, scancodes distintos pelo tpkteclas_evento e Back retido");
  puts("gestos: XF86Back retido x Escape (descida e subida) pela fila SDL; rajada repeat 0 engolida");
}

// Backspace no teclado do nome: apaga/fecha o teclado, mas a rajada retida
// (repeat 0) nao fecha o Comecar; so um Backspace novo volta.
static void regras_backspace(void) {
  previa("estado=nenhum\nnome=\n");
  comecar_teste_ir(0, I_NOME);
  tecla(SDLK_RETURN);
  assert(teclado_aberto());
  desce(SDLK_BACKSPACE); quadro();
  for (int i = 0; i < 6; i++) { SDL_Delay(60); desce(SDLK_BACKSPACE); quadro(); }
  quadros(40);   // o esmaecer do teclado
  if (!comecar_aberto() || comecar_passo() != 0) FALHA("Backspace retido pelo teclado fechou o Comecar");
  if (teclado_aberto()) FALHA("Backspace com o campo vazio devia fechar o teclado da TV");
  sobe(SDLK_BACKSPACE);
  assert(comecar_aberto());
  // A mesma tecla com o teclado de novo aberto, soltando entre as descidas.
  tecla(SDLK_RETURN); assert(teclado_aberto());
  tecla(SDLK_BACKSPACE); quadro();
  assert(!teclado_aberto() && comecar_aberto());
  tecla(SDLK_BACKSPACE); quadro();
  if (comecar_aberto()) FALHA("Backspace novo no passo 1 devia fechar o Comecar");
  apagar(); quadros(40);
  puts("gestos: Backspace retido pelo teclado do nome nao fecha o Comecar");
}

// Matrizes nav21 da base: nada pintado fora da tela, mini Home e resumo,
// e os tres trilhos com e sem movimento reduzido.
static void regras_nav21(void) {
  static const float ESC[] = { .8f, .85f, 1, 1.3f };
  GfxRect fora, mini;
  float linhas[8];
  CatItem item = {0};
  CatFileira fil = {0};
  snprintf(item.titulo, sizeof item.titulo, "Fallout");
  snprintf(item.backdrop, sizeof item.backdrop, "design/universo-2026/assets/00.jpg");
  snprintf(fil.chave, sizeof fil.chave, "continue_watching"); fil.n = 1;
  cat_definir_tudo(&item, 1, &fil, 1);
  for (unsigned e = 0; e < sizeof ESC / sizeof *ESC; e++) {
    gfx_escala_txt_definir(ESC[e]);
    for (int p = 0; p < 4; p++) {
      previa("estado=nenhum\nnome=Ana\n");
      comecar_teste_ir(p, -1);
      quadros(60);
      comecar_teste_limites(1); comecar_teste_medir(); quadro(); comecar_teste_limites(0);
      if (comecar_teste_fora(&fora))
        FALHA("pintura fora da tela: passo %d a %.0f%%: %.1f %.1f %.1f %.1f", p + 1, ESC[e] * 100,
              fora.x, fora.y, fora.w, fora.h);
      if (p == 3 && (ESC[e] == .85f || ESC[e] == 1)) {
        int n = comecar_teste_medidas(&mini, linhas, 8);
        float passoEsp = ESC[e] == 1 ? 96.0f : 84.0f;   // prancha (Pencil) x layout da base
        if (fabsf(mini.x - 1040) > 4 || fabsf(mini.y - 210) > 4 || fabsf(mini.w - 760) > 4 || fabsf(mini.h - 428) > 4)
          FALHA("mini Home a %.0f%%: %.1f %.1f %.1f %.1f", ESC[e] * 100, mini.x, mini.y, mini.w, mini.h);
        if (n < 4 || fabsf(linhas[1] - linhas[0] - passoEsp) > 4 || fabsf(linhas[3] - linhas[2] - passoEsp) > 4)
          FALHA("resumo a %.0f%%: %d linhas, passo %.1f (esperado %.0f)", ESC[e] * 100, n, n > 1 ? linhas[1] - linhas[0] : 0, passoEsp);
      }
    }
  }
  gfx_escala_txt_definir(1);
  static const char *const MODOS[] = { "collapseSidebar 1\nmodernSidebar 1\nhomeLayoutLocal 0\n",
                                       "collapseSidebar 0\nmodernSidebar 1\nhomeLayoutLocal 0\n",
                                       "collapseSidebar 1\nmodernSidebar 1\nhomeLayoutLocal 2\n" };
  for (int m = 0; m < 3; m++) for (int red = 0; red < 2; red++) {
    char aj[256], nome[64];
    snprintf(aj, sizeof aj, "idioma 0\nperformanceAutoVersaoLocal 1\nselected_theme 6\nanimacoes %d\n%s", red, MODOS[m]);
    ajustes_com(aj);
    if (ajustes_animacoes_reduzidas() != red) FALHA("trilho %d: movimento reduzido %d nao aplicado", m, red);
    for (int p = 0; p < 4; p++) {
      previa("estado=nenhum\nnome=Ana\ncor=1\n");
      comecar_teste_ir(p, -1);
      if (red) quadro(); else quadros(60);   // reduzido: ja no lugar no primeiro quadro
      comecar_teste_limites(1); quadro(); comecar_teste_limites(0);
      if (comecar_teste_fora(&fora)) FALHA("trilho %d reduzido %d passo %d: pintura fora da tela", m, red, p + 1);
      snprintf(aj, sizeof aj, "trilho %d reduzido %d", m, red);
      conferir_controles(aj);
      if (p == 1) { snprintf(nome, sizeof nome, "nav21-trilho%d-reduzido%d", m, red); salvar_png(nome); }
    }
  }
  ajustes_com("idioma 0\ntecladoAndroidLocal 0\n");
  cat_definir_tudo(NULL, 0, NULL, 0);
  apagar(); quadros(40);
  puts("nav21: pintura dentro da tela, mini Home 1040,210,760x428, resumo e 3 trilhos x movimento reduzido");
}

// AIO: o QR vence (CEL_VALIDADE_S curto neste build) e o OK na opcao gera
// outro no mesmo bloco, pelo despacho; com o foco fora, o aviso nao promete OK.
static void regras_aio_vence(void) {
  previa("estado=nenhum\nnome=so\n");
  comecar_teste_ir(1, I_AIO);
  tecla(SDLK_RETURN); quadros(5);
  if (!celb_embutido(CELB_IMPORTAR)) { puts("aio: celb indisponivel; vencimento nao exercitado"); importarfluxo_cancelar(); apagar(); quadros(40); return; }
  char antes[256];
  snprintf(antes, sizeof antes, "%s", celular_url());
  for (int i = 0; i < 80 && !celb_sem_qr(CELB_IMPORTAR); i++) { SDL_Delay(100); quadro(); }
  if (!celb_sem_qr(CELB_IMPORTAR)) FALHA("aio: o QR nao venceu em %d s", CEL_VALIDADE_S + 5);
  assert(importarfluxo_estado() == IMPF_ESPERA && importarfluxo_fonte() == IMPF_AIOM);
  ir_para(B_PRINC); quadros(3); salvar_png("aio-vencido-foco-rodape");
  ir_para(I_AIO); quadros(3); salvar_png("aio-vencido-foco-aio");
  tecla(SDLK_RETURN); quadros(5);
  if (celb_sem_qr(CELB_IMPORTAR) || !celb_embutido(CELB_IMPORTAR) || importarfluxo_estado() != IMPF_ESPERA)
    FALHA("aio: OK com o QR vencido nao gerou outro (estado %d)", importarfluxo_estado());
  if (!strcmp(antes, celular_url())) puts("aio: o endereco novo reaproveitou a porta e o token");
  // Pular tudo com o QR aberto encerra o celb e a importacao.
  ir_para(B_PULAR); tecla(SDLK_RETURN); quadro();
  if (comecar_aberto() || importarfluxo_estado() != IMPF_PARADO || celb_embutido(CELB_IMPORTAR))
    FALHA("Pular tudo com o QR aberto deixou importacao ou celb");
  quadros(40);
  puts("aio: QR vencido, OK na opcao gera outro; Pular tudo com o QR aberto encerra");
}

// ------------------------------------------------ servidor local (Stremio/AIO)
// A fixture segura cada resposta ate o teste soltar: a ordem da corrida e
// imposta, nao sorteada pelo relogio.
static atomic_int srvColecao, srvDatastore, srvAio, srvAioEnviada, srvSoltaColecao, srvSoltaAio;
static atomic_int srvAioCorridaVelha, srvAioCorridaNova, srvSoltaAioCorridaVelha, srvSoltaAioCorridaNova;
static void srv_segurar(atomic_int *solta) { for (int i = 0; i < 1000 && !*solta; i++) SDL_Delay(10); }
static int srvPorta;
static void *srv_conexao(void *arg) {
  int c = (int)(intptr_t)arg;
  char b[8192], r[1024], aio[256];
  ssize_t n = recv(c, b, sizeof b - 1, 0);
  const char *corpo = "{}";
  if (n > 0) {
    b[n] = 0;
    if (strstr(b, "linkCreate")) corpo = "{\"result\":{\"code\":\"AB12CD\",\"link\":\"https://www.stremio.com/link\"},\"code\":\"AB12CD\",\"link\":\"https://www.stremio.com/link\"}";
    else if (strstr(b, "linkReadData")) corpo = "{\"result\":{\"authKey\":\"k-teste\"},\"authKey\":\"k-teste\"}";
    else if (strstr(b, "addonCollectionGet")) {
      srvColecao = 1;
      srv_segurar(&srvSoltaColecao);   // a resposta velha segue em voo ate o teste soltar
      corpo = "{\"result\":{\"addons\":[{\"transportUrl\":\"http://s1.test/manifest.json\",\"manifest\":{\"name\":\"S1\"}}]}}";
    } else if (strstr(b, "datastoreGet")) {
      corpo = "{\"result\":[{\"_id\":\"tt9000001\",\"type\":\"movie\",\"name\":\"Velho\"}]}";
      srvDatastore = 1;
    } else if (strstr(b, "GET /corrida-aio-velha")) {
      srvAioCorridaVelha = 1;
      srv_segurar(&srvSoltaAioCorridaVelha);
      corpo = "{\"addons\":[\"http://velho.test/manifest.json\"]}";
    } else if (strstr(b, "GET /corrida-aio-nova")) {
      srvAioCorridaNova = 1;
      srv_segurar(&srvSoltaAioCorridaNova);
      corpo = "{\"addons\":[\"http://novo.test/manifest.json\"]}";
    } else if (strstr(b, "GET /aio")) {
      srvAio = 1;
      srv_segurar(&srvSoltaAio);
      // /aio<n>: hosts proprios por caso (o catalogo nao aceita ser esvaziado).
      { char h = strstr(b, "GET /aio")[8]; h = h >= '0' && h <= '9' ? (char)('a' + h - '0') : 'a';
        snprintf(aio, sizeof aio, "{\"addons\":[\"http://%c1.test/manifest.json\",\"http://%c2.test/manifest.json\",\"http://%c1.test/manifest.json\"]}", h, h, h);
        corpo = aio; }
    }
  }
  snprintf(r, sizeof r, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n", strlen(corpo));
  send(c, r, strlen(r), 0);
  send(c, corpo, strlen(corpo), 0);
  close(c);
  if (n > 0 && strstr(b, "GET /aio")) srvAioEnviada = 1;
  return NULL;
}
static void *srv_fio(void *arg) {
  int s = (int)(intptr_t)arg;
  for (;;) {
    int c = accept(s, NULL, NULL);
    pthread_t t;
    if (c < 0) continue;
    if (pthread_create(&t, NULL, srv_conexao, (void *)(intptr_t)c)) close(c);
    else pthread_detach(t);
  }
  return NULL;
}
static void srv_iniciar(void) {
  static int ja;
  struct sockaddr_in a;
  socklen_t l = sizeof a;
  int s, um = 1;
  pthread_t t;
  if (ja++) return;
  s = socket(AF_INET, SOCK_STREAM, 0);
  assert(s >= 0);
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = 0;
  assert(!bind(s, (struct sockaddr *)&a, sizeof a) && !listen(s, 16));
  assert(!getsockname(s, (struct sockaddr *)&a, &l));
  srvPorta = ntohs(a.sin_port);
  assert(!pthread_create(&t, NULL, srv_fio, (void *)(intptr_t)s));
  pthread_detach(t);
}
static void esperar(ImpfEstado e, int ms) {
  for (int i = 0; i < ms / 20 && importarfluxo_estado() != e; i++) { SDL_Delay(20); quadro(); }
}
static int tem_addon(const char *host) {
  for (int i = 0; i < addons_n(); i++) if (strstr(addons_base(i), host)) return 1;
  return 0;
}

static void srv_esperar(atomic_int *flag, const char *o) {
  for (int i = 0; i < 500 && !*flag; i++) SDL_Delay(10);
  if (!*flag) FALHA("servidor local: %s nao chegou", o);
}

static pthread_mutex_t aiomCorridaTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t aiomCorridaCond = PTHREAD_COND_INITIALIZER;
static int aiomCorridaEntraram, aiomCorridaConcluiram;
static void aiom_corrida_barreira(int fase) {
  pthread_mutex_lock(&aiomCorridaTrava);
  if (fase == 0) {
    aiomCorridaEntraram++;
    pthread_cond_broadcast(&aiomCorridaCond);
    while (aiomCorridaEntraram < 2) pthread_cond_wait(&aiomCorridaCond, &aiomCorridaTrava);
  } else {
    aiomCorridaConcluiram++;
    pthread_cond_broadcast(&aiomCorridaCond);
  }
  pthread_mutex_unlock(&aiomCorridaTrava);
}
static void aiom_corrida_esperar(int entraram, int concluiram) {
  for (int i = 0; i < 500; i++) {
    int e, c;
    pthread_mutex_lock(&aiomCorridaTrava);
    e = aiomCorridaEntraram; c = aiomCorridaConcluiram;
    pthread_mutex_unlock(&aiomCorridaTrava);
    if (e >= entraram && c >= concluiram) return;
    SDL_Delay(10);
  }
  FALHA("AIO concorrente: barreira nao alcancou %d/%d", entraram, concluiram);
}

// Stremio -> AIO com a resposta do Stremio ainda em voo. A fixture impoe as
// duas ordens perigosas: (0) o Stremio velho publica antes da resposta da
// AIO; (1) a AIO ja respondeu (worker pronto, resultado nao consumido) e o
// Stremio velho tenta sobrescrever. Nos dois, catalogo e salvos so com a AIO.
static void corrida_uma(int ordem) {
  char url[128];
  int na0;
  srvColecao = srvDatastore = srvAio = srvAioEnviada = srvSoltaColecao = srvSoltaAio = 0;
  snprintf(url, sizeof url, "http://127.0.0.1:%d/", srvPorta);
  importarfluxo_teste_base(url);
  addons_definir_lista(NULL, 0);
  na0 = addons_n();
  previa("estado=nenhum\nnome=so\n");
  comecar_teste_ir(1, I_STREMIO);
  tecla(SDLK_RETURN);
  esperar(IMPF_ESPERA, 5000);
  quadro();   // a copia da UI (codigo/link) entra no passo seguinte
  if (importarfluxo_estado() != IMPF_ESPERA || strcmp(importarfluxo_codigo(), "AB12CD"))
    FALHA("stremio local: estado %d codigo '%s'", importarfluxo_estado(), importarfluxo_codigo());
  for (int i = 0; i < 300 && !srvColecao; i++) { SDL_Delay(20); quadro(); }
  if (!srvColecao) FALHA("stremio local: addonCollectionGet nao chegou");
  assert(importarfluxo_estado() == IMPF_TRABALHA);
  ir_para(I_AIO); tecla(SDLK_RETURN); quadros(5);   // troca com a resposta velha em voo
  if (importarfluxo_fonte() != IMPF_AIOM) FALHA("troca para a AIO nao aconteceu");
  if (!celb_embutido(CELB_IMPORTAR)) importarfluxo_teste(IMPF_AIOM, IMPF_ESPERA, "", "", 0, 0);
  snprintf(url, sizeof url, "http://127.0.0.1:%d/aio%d", srvPorta, ordem);
  importarfluxo_teste_link_aiom(url);
  quadro();   // o link entra e o worker da AIO pede /aio
  srv_esperar(&srvAio, "GET /aio");
  // Daqui ate o consumo, nenhum quadro: so os workers andam.
  if (ordem == 0) {
    srvSoltaColecao = 1; srv_esperar(&srvDatastore, "datastoreGet"); SDL_Delay(300);
    srvSoltaAio = 1; srv_esperar(&srvAioEnviada, "resposta /aio"); SDL_Delay(300);
  } else {
    srvSoltaAio = 1; srv_esperar(&srvAioEnviada, "resposta /aio"); SDL_Delay(300);
    srvSoltaColecao = 1; srv_esperar(&srvDatastore, "datastoreGet"); SDL_Delay(300);
  }
  esperar(IMPF_OK, 5000);
  quadros(10);
  if (importarfluxo_fonte() != IMPF_AIOM || importarfluxo_estado() != IMPF_OK)
    FALHA("ordem %d: resultado velho do Stremio trocou o estado (fonte %d estado %d)", ordem, importarfluxo_fonte(), importarfluxo_estado());
  if (importarfluxo_addons() != 2 || importarfluxo_titulos() != 0)
    FALHA("ordem %d: contagem da AIO %d add-ons/%d titulos, esperado 2/0", ordem, importarfluxo_addons(), importarfluxo_titulos());
  if (tem_addon("s1.test") || salvos_tem("tt9000001")) FALHA("ordem %d: o Stremio cancelado escreveu no catalogo/salvos", ordem);
  char h1[16], h2[16];
  snprintf(h1, sizeof h1, "%c1.test", 'a' + ordem); snprintf(h2, sizeof h2, "%c2.test", 'a' + ordem);
  if (!tem_addon(h1) || !tem_addon(h2) || addons_n() != na0 + 2)
    FALHA("ordem %d: add-ons da AIO %d (antes %d)", ordem, addons_n(), na0);
  importarfluxo_cancelar(); apagar(); quadros(40);
}
static void regras_corrida(void) {
  srv_iniciar();
  corrida_uma(0);
  corrida_uma(1);
  puts("corrida: Stremio velho publicando antes e depois da AIO responder nao escreve; AIO conta 2 (duplicata fora)");
}

// AIO antiga ainda baixa depois do Back; uma sucessora termina primeiro. A
// barreira fixa as duas threads dentro do parser para reproduzir a colisao.
static void regras_aio_cancelar_sucessao(void) {
  char velha[128], nova[128];
  int antes;
  srv_iniciar();
  srvAioCorridaVelha = srvAioCorridaNova = 0;
  srvSoltaAioCorridaVelha = srvSoltaAioCorridaNova = 0;
  pthread_mutex_lock(&aiomCorridaTrava);
  aiomCorridaEntraram = aiomCorridaConcluiram = 0;
  pthread_mutex_unlock(&aiomCorridaTrava);
  addons_definir_lista(NULL, 0);
  antes = addons_n();
  importar_aiom_teste_hook(aiom_corrida_barreira);
  importarfluxo_teste(IMPF_AIOM, IMPF_ESPERA, "", "", 0, 0);
  snprintf(velha, sizeof velha, "http://127.0.0.1:%d/corrida-aio-velha", srvPorta);
  importarfluxo_teste_link_aiom(velha);
  srv_esperar(&srvAioCorridaVelha, "GET AIO cancelada");
  importarfluxo_cancelar();
  importarfluxo_teste(IMPF_AIOM, IMPF_ESPERA, "", "", 0, 0);
  snprintf(nova, sizeof nova, "http://127.0.0.1:%d/corrida-aio-nova", srvPorta);
  importarfluxo_teste_link_aiom(nova);
  srv_esperar(&srvAioCorridaNova, "GET AIO sucessora");
  srvSoltaAioCorridaNova = 1;
  aiom_corrida_esperar(1, 0);
  srvSoltaAioCorridaVelha = 1;
  aiom_corrida_esperar(2, 2);
  esperar(IMPF_OK, 5000);
  if (importarfluxo_estado() != IMPF_OK || importarfluxo_addons() != 1 ||
      !tem_addon("novo.test") || tem_addon("velho.test") || addons_n() != antes + 1)
    FALHA("AIO cancelada contaminou a sucessora (estado %d, add-ons %d)", importarfluxo_estado(), addons_n());
  importar_aiom_teste_hook(NULL);
  importarfluxo_cancelar(); apagar(); quadros(40);
  puts("aio: cancelamento + sucessora simultâneos mantêm somente o add-on novo");
}

// O envio do celular, como o formulario da pagina: POST no endereco do QR.
static atomic_int postStatus, postFeito;
static char postUrl[128], postCorpo[200];
static void *post_fio(void *arg) {
  char host[64], req[512], r[256];
  const char *p = postUrl + 7, *barra = strchr(p, '/'), *dp = strchr(p, ':');
  struct sockaddr_in a;
  int c = socket(AF_INET, SOCK_STREAM, 0);
  ssize_t n;
  (void)arg;
  postStatus = 0;
  if (!barra || !dp || dp > barra || c < 0) { postFeito = 1; return NULL; }
  snprintf(host, sizeof host, "%.*s", (int)(dp - p), p);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET; a.sin_port = htons((uint16_t)atoi(dp + 1));
  inet_pton(AF_INET, host, &a.sin_addr);
  if (!connect(c, (struct sockaddr *)&a, sizeof a)) {
    snprintf(req, sizeof req, "POST %s HTTP/1.1\r\nHost: %.*s\r\nContent-Type: application/x-www-form-urlencoded\r\n"
             "Content-Length: %zu\r\nConnection: close\r\n\r\n%s", barra, (int)(barra - p), p, strlen(postCorpo), postCorpo);
    send(c, req, strlen(req), 0);
    n = recv(c, r, sizeof r - 1, 0);
    if (n > 12) { r[n] = 0; postStatus = atoi(r + 9); }
  }
  close(c);
  postFeito = 1;
  return NULL;
}

// AIO com o QR no ar: o envio do celular ja confirmado (RECEBIDO, url vazia)
// nao e "expirou": o OK nao regera nem apaga o link, que entra pelo passo.
// E o regen insistindo durante o envio nunca troca o endereco no meio dele.
static void regras_aio_recebido(void) {
  pthread_t t;
  int regerou = 0;
  srv_iniciar();
  srvAio = srvAioEnviada = 0; srvSoltaAio = 1;
  addons_definir_lista(NULL, 0);
  previa("estado=nenhum\nnome=so\n");
  comecar_teste_ir(1, I_AIO);
  tecla(SDLK_RETURN); quadros(3);
  if (!celb_embutido(CELB_IMPORTAR) || !celular_url()[0]) { puts("aio: celb indisponivel; recebido nao exercitado"); importarfluxo_cancelar(); apagar(); quadros(40); return; }
  snprintf(postUrl, sizeof postUrl, "%s", celular_url());
  snprintf(postCorpo, sizeof postCorpo, "t=http://127.0.0.1:%d/aio2", srvPorta);
  postFeito = 0;
  assert(!pthread_create(&t, NULL, post_fio, NULL));
  while (!postFeito) regerou += celb_regerar(CELB_IMPORTAR);   // a corrida: o OK insistindo durante o envio
  pthread_join(t, NULL);
  if (regerou) FALHA("aio: regen trocou o endereco %d vezes durante o envio", regerou);
  if (postStatus != 200) FALHA("aio: envio local respondeu %d", postStatus);
  if (celular_estado() != CEL_RECEBIDO) FALHA("aio: estado %d depois do envio, esperado RECEBIDO", celular_estado());
  if (celb_sem_qr(CELB_IMPORTAR)) FALHA("aio: RECEBIDO tratado como QR perdido");
  desce(SDLK_RETURN); evento(SDLK_RETURN, SDL_KEYUP, 0);   // OK antes de qualquer quadro: o link ja confirmado fica
  if (celular_estado() != CEL_RECEBIDO) FALHA("aio: OK com o link recebido regerou o QR (estado %d)", celular_estado());
  esperar(IMPF_OK, 5000);
  if (importarfluxo_estado() != IMPF_OK || importarfluxo_addons() != 2 || !tem_addon("c1.test") || !tem_addon("c2.test"))
    FALHA("aio: link recebido nao entrou (estado %d, add-ons %d)", importarfluxo_estado(), addons_n());
  importarfluxo_cancelar(); apagar(); quadros(40);
  puts("aio: envio confirmado antes do OK entra; regen durante o envio nao troca o endereco");
}

// A inicial do avatar (passo 1): papel proprio 88/700, nao o corpo de texto.
static void regras_inicial(void) {
  TxtEstilo e = txt_papel(NV_TXT_FLOW00_INITIAL_SIZE, NV_TXT_HERO_WEIGHT);
  int corpo = 0, peso = 0;
  txt_estilo_medidas(e, &corpo, &peso);
  if (e == TXT_PAPEL_BODY || corpo != 88) FALHA("inicial do avatar: estilo %d corpo %d peso %d", (int)e, corpo, peso);
  // Peso 700: o mesmo Bold do TXT_TITULO1 (PESO_UI_700), nao o Regular do corpo.
  {
    int c0 = 0, pesoBold = 0, pesoCorpo = 0;
    txt_estilo_medidas(TXT_TITULO1, &c0, &pesoBold);
    txt_estilo_medidas(TXT_BODY, &c0, &pesoCorpo);
    if (NV_TXT_HERO_WEIGHT != 700 || peso != pesoBold || peso == pesoCorpo)
      FALHA("inicial do avatar: peso %d (token %d), Bold %d, corpo %d", peso, NV_TXT_HERO_WEIGHT, pesoBold, pesoCorpo);
  }
  TxtLinha m = txt_linha(e, "M", 255, 255, 255, 255), a = txt_linha(e, "A", 255, 255, 255, 255);
  if (m.w < 60 || m.w > 86 || a.w < 52 || a.w > 76) FALHA("inicial do avatar: M %dx%d, A %dx%d", m.w, m.h, a.w, a.h);
  printf("inicial: %d/%d, M %dx%d, A %dx%d (caixa da linha)\n", corpo, peso, m.w, m.h, a.w, a.h);
}
#endif

// ------------------------------------------------ passo 2 por tarefa (O17)
static SO_TV void quadro_app(void) {   // o quadro com os destinos e o desenho do app
  quadro();
  srvsetup_atualizar(relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  app_desenhar(relogio);
  tex_bombear(12);
  SDL_Delay(2);
}
static SO_TV void quadros_app(int n) { while (n-- > 0) quadro_app(); }
static SO_TV void foto(const char *nome) { quadros_app(90); salvar_png(nome); }
static SO_TV int tem(int id) {
  int ids[32], n = comecar_teste_itens(ids, 32);
  for (int i = 0; i < n; i++) if (ids[i] == id) return 1;
  return 0;
}
static SO_TV void voltar_um(void) { SDL_Delay(300); tecla(SDLK_ESCAPE); quadros_app(40); }
static SO_TV void entrar_passo2(void) {
  previa("estado=nenhum\nnome=Ana\n");
  tecla(SDLK_RETURN);
  assert(comecar_passo() == 1 && !comecar_teste_contas() && comecar_foco() == I_CONTAS);
}
static SO_TV void rodape_e_feito(const char *rotulo, const char *contas, const char *srv, const char *tv) {
  const char *r = comecar_teste_rotulo();
  if (strcmp(r, rotulo)) FALHA("rodape '%s', esperado '%s'", r, rotulo);
  const char *q[3] = { contas, srv, tv };
  static const int ID[3] = { I_CONTAS, I_SERVIDORES, I_AOVIVO };
  for (int i = 0; i < 3; i++)
    if (strcmp(comecar_teste_feito(ID[i]), q[i])) FALHA("linha %d '%s', esperado '%s'", ID[i], comecar_teste_feito(ID[i]), q[i]);
}
static SO_TV void regras_tarefas(float escala) {
  char nome[64];
  const char *suf = escala > 1 ? "-legado" : "";
  int ids[32];
  gfx_escala_txt_definir(escala);
  // As quatro linhas, na ordem, e o foco entre elas.
  entrar_passo2();
  assert(comecar_teste_spec() == (escala <= 1));
  assert(comecar_teste_itens(ids, 32) >= 5 && ids[0] == I_CONTAS && ids[1] == I_SERVIDORES && ids[2] == I_AOVIVO && ids[3] == I_ZERO);
  rodape_e_feito("Pular este passo", "", "", "");
  tecla(SDLK_DOWN); assert(comecar_foco() == I_SERVIDORES);
  snprintf(nome, sizeof nome, "O17-1-escolha%s", suf); foto(nome);
  tecla(SDLK_DOWN); assert(comecar_foco() == I_AOVIVO);
  tecla(SDLK_DOWN); assert(comecar_foco() == I_ZERO);
  tecla(SDLK_DOWN); assert(comecar_foco() == B_PRINC);
  // "Suas contas": um passo adiante no mesmo passo 2; Voltar (tecla e botao)
  // volta as quatro linhas com o foco nela.
  ir_para(I_CONTAS); tecla(SDLK_RETURN);
  assert(comecar_passo() == 1 && comecar_teste_contas() && comecar_foco() == I_STREMIO);
  assert(tem(I_AIO) && tem(I_NUVIO) && !tem(I_ZERO) && !tem(I_SERVIDORES));
  snprintf(nome, sizeof nome, "O17-2-contas%s", suf); foto(nome);
  voltar_um();
  assert(comecar_passo() == 1 && !comecar_teste_contas() && comecar_foco() == I_CONTAS);
  tecla(SDLK_RETURN); ir_para(B_VOLTAR); tecla(SDLK_RETURN);
  assert(comecar_passo() == 1 && !comecar_teste_contas() && comecar_foco() == I_CONTAS);
  // Conta Nuvio segue; Voltar do passo 3 cai na mesma vista e foco.
  tecla(SDLK_RETURN); ir_para(I_NUVIO); tecla(SDLK_RETURN);
  assert(comecar_passo() == 2);
  voltar_um();
  assert(comecar_passo() == 1 && comecar_teste_contas() && comecar_foco() == I_NUVIO);
  voltar_um(); assert(!comecar_teste_contas() && comecar_foco() == I_CONTAS);
  voltar_um(); assert(comecar_passo() == 0);
  // Comecar do zero segue ao passo 3; Pular este passo tambem.
  entrar_passo2(); ir_para(I_ZERO);
  snprintf(nome, sizeof nome, "O17-zero%s", suf); foto(nome);
  tecla(SDLK_RETURN); assert(comecar_passo() == 2);
  entrar_passo2(); ir_para(B_PRINC); tecla(SDLK_RETURN); assert(comecar_passo() == 2);
  // Seus servidores: a tela de servidores por cima; as teclas sao dela; Voltar
  // devolve o mesmo passo e foco, sem conectar nada.
  entrar_passo2(); ir_para(I_SERVIDORES); tecla(SDLK_RETURN);
  quadros_app(40);
  assert(srvsetup_aberto() && comecar_aberto() && comecar_passo() == 1);
  snprintf(nome, sizeof nome, "O17-servidores%s", suf); foto(nome);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  assert(comecar_foco() == I_SERVIDORES && comecar_passo() == 1);
  voltar_um(); quadros_app(60);
  assert(!srvsetup_aberto() && comecar_aberto() && comecar_passo() == 1 && comecar_foco() == I_SERVIDORES);
  tecla(SDLK_DOWN); assert(comecar_foco() == I_AOVIVO);   // as teclas voltaram
  // TV ao vivo: a folha de conta nova; Voltar sem adicionar nao muda nada.
  tecla(SDLK_RETURN); quadros_app(40);
  assert(ajustes_contatv_aberta() && comecar_aberto() && comecar_passo() == 1);
  snprintf(nome, sizeof nome, "O17-tv-tipo%s", suf); foto(nome);
  tecla(SDLK_DOWN); assert(comecar_foco() == I_AOVIVO);
  voltar_um(); quadros_app(60);
  assert(!ajustes_contatv_aberta() && comecar_aberto() && comecar_passo() == 1 && comecar_foco() == I_AOVIVO);
  assert(iptv_contas(NULL, 0) == 0);
  // Perfil infantil: a linha da TV ao vivo some e a folha nao abre.
  assert(perfil_infantil_definir(perfis_ativo(), 1));
  entrar_passo2();
  assert(!tem(I_AOVIVO) && tem(I_SERVIDORES) && tem(I_ZERO) && !ajustes_contatv_abrir());
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); assert(comecar_foco() == I_ZERO);
  snprintf(nome, sizeof nome, "O17-infantil%s", suf); foto(nome);
  assert(perfil_infantil_definir(perfis_ativo(), 0));
  // Na volta com algo conectado (injetado): O17-3.
  { ComecarTeste t; memset(&t, 0, sizeof t); t.servidores = 2;
    comecar_teste_estado(&t);
    entrar_passo2(); ir_para(I_AOVIVO);
    rodape_e_feito("Continuar", "", "Jellyfin conectado", "");
    snprintf(nome, sizeof nome, "O17-3-conectado%s", suf); foto(nome);
    t.servidores = 0; t.tvListas = 2; comecar_teste_estado(&t);
    entrar_passo2();
    rodape_e_feito("Continuar", "", "", "M3U conectado");
    comecar_teste_estado(NULL); }
  apagar(); quadros(40);
  gfx_escala_txt_definir(1);
  puts(escala > 1 ? "tarefas (legado): ok" : "tarefas: ok");
}
// "Pronto" do servidor aberto pelo Começar: o foco nasce em Concluir, o OK
// volta ao passo 2 e a Biblioteca segue sem filtro.
static SO_TV void regras_tarefas_pronto(float escala) {
  gfx_escala_txt_definir(escala);
  biblioteca_servidor_filtrar(-1);
  entrar_passo2(); ir_para(I_SERVIDORES); tecla(SDLK_RETURN); quadros_app(40);
  srvsetup_teste("pronto", 1); quadros_app(40);
  assert(srvsetup_aberto());
  foto(escala > 1 ? "O17-servidor-pronto-legado" : "O17-servidor-pronto");
  SDL_Delay(300); tecla(SDLK_RETURN); quadros_app(90);
  if (srvsetup_aberto() || !comecar_aberto() || comecar_passo() != 1 || comecar_foco() != I_SERVIDORES)
    FALHA("pronto: srv=%d comecar=%d passo=%d foco=%d", srvsetup_aberto(), comecar_aberto(), comecar_passo(), comecar_foco());
  if (biblioteca_teste_servidor_filtro() != -1) FALHA("pronto: a Biblioteca ficou filtrada (%d)", biblioteca_teste_servidor_filtro());
  apagar(); quadros(40);
  gfx_escala_txt_definir(1);
  puts("tarefas: servidor pronto volta ao passo 2 sem filtrar: ok");
}
// Sem vaga de conta de TV o OK avisa na propria linha; a seta desfaz.
static SO_TV void regras_tarefas_sem_vaga(void) {
  int n = 0;
  while (iptv_conta_adicionar(IPTV_M3U)) n++;
  assert(n == IPTV_MAX_CONTAS);
  entrar_passo2(); ir_para(I_AOVIVO); tecla(SDLK_RETURN); quadros_app(10);
  assert(!ajustes_contatv_aberta() && comecar_passo() == 1 && comecar_foco() == I_AOVIVO);
  assert(!*comecar_teste_feito(I_AOVIVO) && !strcmp(comecar_teste_desc(I_AOVIVO), "Não foi possível agora. Tente novamente."));
  foto("O17-tv-sem-vaga");
  tecla(SDLK_UP);
  assert(!strcmp(comecar_teste_desc(I_AOVIVO), "Xtream, M3U ou Stalker") && !strcmp(comecar_teste_feito(I_AOVIVO), "M3U conectado"));
  iptv_contas_esquecer_todas();
  apagar(); quadros(40);
  puts("tarefas: sem vaga de TV avisa na linha: ok");
}
#ifdef NV_TOUCH_UI
// Retrato e janela estreita: a folha de TV ao vivo inteira dentro da tela, ida e volta.
static void folha_dentro(const char *onde) {
  GfxRect r = ajustes_teste_folha();
  if (r.w <= 0 || r.h <= 0 || r.x < -.5f || r.y < -.5f || r.x + r.w > NV_LAYOUT_REAL_W + .5f || r.y + r.h > NV_LAYOUT_REAL_H + .5f)
    FALHA("%s: folha fora da tela %.0fx%.0f: %.0f %.0f %.0fx%.0f", onde, (double)NV_LAYOUT_REAL_W,
          (double)NV_LAYOUT_REAL_H, r.x, r.y, r.w, r.h);
}
static void regras_tarefas_estreito(void) {
#ifdef NV_DESKTOP_UI
  static const struct { int w, h, desktop; const char *nome; } T[] = { { 900, 800, 1, "desktop-900x800" }, { 1600, 900, 1, "desktop-1600x900" } };
#else
  static const struct { int w, h, desktop; const char *nome; } T[] = { { 1080, 1920, 0, "retrato-1080x1920" }, { 1920, 1080, 0, "paisagem-1920x1080" } };
#endif
  static const float E[] = { 1.0f, 1.3f };
  char onde[96];
  for (unsigned i = 0; i < 2; i++)
    for (unsigned e = 0; e < 2; e++) {
      aplicar_tela(T[i].w, T[i].h, T[i].desktop);
      gfx_escala_txt_definir(E[e]);
      entrar_passo2(); ir_para(I_AOVIVO); tecla(SDLK_RETURN); quadros_app(90);
      assert(ajustes_contatv_aberta());
      snprintf(onde, sizeof onde, "O17-tv-tipo-%s-%.0f", T[i].nome, E[e] * 100);
      salvar_png(onde); folha_dentro(onde);
      tecla(SDLK_DOWN); tecla(SDLK_RETURN); quadros_app(90);   // M3U: os dados
      snprintf(onde, sizeof onde, "O17-tv-dados-%s-%.0f", T[i].nome, E[e] * 100);
      salvar_png(onde); folha_dentro(onde);
      voltar_um(); voltar_um(); quadros_app(60);
      assert(!ajustes_contatv_aberta() && comecar_aberto() && comecar_passo() == 1 && comecar_foco() == I_AOVIVO);
      assert(iptv_contas(NULL, 0) == 0);
      apagar(); quadros(40);
    }
  aplicar_tela(T[1].w, T[1].h, T[1].desktop);
  gfx_escala_txt_definir(1);
  puts("tarefas: folha de TV dentro da tela no retrato/janela estreita: ok");
}
#endif
// De ponta a ponta: uma lista M3U gravada pela folha aparece na linha ao voltar.
static SO_TV void regras_tarefas_tv(void) {
  IptvConta c;
  entrar_passo2(); ir_para(I_AOVIVO); tecla(SDLK_RETURN); quadros_app(40);
  assert(ajustes_contatv_aberta());
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); quadros_app(30);   // M3U
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); quadros_app(30);   // URL: abre o teclado
  assert(teclado_aberto());
  foto("O17-tv-teclado");
  teclado_teste_modos(0, 0, 0);
  teclado_teste_sistema("http://127.0.0.1:9/lista.m3u");
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; i++) tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  quadros_app(60);
  assert(!teclado_aberto() && ajustes_contatv_aberta());
  foto("O17-tv-dados");
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);   // Salvar
  quadros_app(60);
  assert(iptv_contas(NULL, 0) == 1 && iptv_conta_selecionada(&c) && c.tipo == IPTV_M3U);
  if (registro_legal_aberto()) {   // o aviso legal da primeira conta: visivel e dispensavel
    foto("O17-tv-aviso-legal");
    SDL_Delay(300); tecla(SDLK_RETURN); quadros_app(60);
    assert(!registro_legal_aberto());
  }
  for (int i = 0; i < 60 && ajustes_contatv_aberta(); i++) quadro_app();
  assert(!ajustes_contatv_aberta() && comecar_aberto() && comecar_passo() == 1 && comecar_foco() == I_AOVIVO);
  foto("O17-3-tv-real");
  iptv_contas_esquecer_todas();
  apagar(); quadros(40);
  puts("tarefas: lista M3U pela folha, de ponta a ponta: ok");
}
// Uma importacao pronta marca "Suas contas", vira "Continuar" e segue marcada.
static SO_TV void regras_tarefas_importou(void) {
  entrar_passo2(); tecla(SDLK_RETURN);
  importarfluxo_teste(IMPF_STREMIO, IMPF_OK, "", "", 6, 12);
  quadros_app(5);
  voltar_um();
  importarfluxo_teste(IMPF_NENHUM, IMPF_PARADO, "", "", 0, 0);
  quadros_app(5);
  assert(!comecar_teste_contas() && comecar_foco() == I_CONTAS);
  rodape_e_feito("Continuar", "Stremio conectado", "", "");
  foto("O17-3-contas");
  apagar(); quadros(40);
  puts("tarefas: importacao marca a linha: ok");
}
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argc > 1 ? argv[1] : NULL;
  dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  dados_iniciar(dir);
  ajustes_com("idioma 0\ntecladoAndroidLocal 0\n");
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
  janela = SDL_CreateWindow("comecar-regras", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
  assert(janela);
  SDL_GLContext contexto = SDL_GL_CreateContext(janela);
  assert(contexto);
  GLuint textura;
  glGenTextures(1, &textura);
  glBindTexture(GL_TEXTURE_2D, textura);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1920, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textura, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_tex_esquecer(0);
  char pastaArte[4096];
  const char *arte = realpath("deploy/app/art", pastaArte) ? pastaArte : "deploy/app/art";
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  login_recursos(arte);
  st_teste_ligar(0);
  for (int vidro = 0; vidro < (getenv("NUVIO_J2_MATRIX") ? 2 : 1); vidro++) {
    ajustes_definir_vidro(vidro);
    layout();
  }
#ifndef NV_TOUCH_UI
  regras_primeiro_gesto();   // antes de qualquer outra tecla
#endif
  regras_ponte();
#ifndef NV_TOUCH_UI
  regras_backspace();
  regras_inicial();
  regras_perfil();
  regras_fim();
  regras_instalacao();
  regras_ajustes();
  regras_aio();
  regras_aio_vence();
  regras_contagens();
  regras_corrida();
  regras_aio_cancelar_sucessao();
  regras_aio_recebido();
  // O passo 2 por tarefa no fim: estas desenham o app inteiro e deixam o
  // teclado e a ilha em outro estado.
  regras_tarefas(1.0f);
  regras_tarefas(1.3f);
  regras_tarefas_tv();
  regras_tarefas_importou();
  regras_tarefas_pronto(1.0f);
  regras_tarefas_pronto(1.3f);
  regras_tarefas_sem_vaga();
  regras_nav21();
#else
  regras_tarefas_estreito();
#endif
  puts("comecar_regras: ok");
  SDL_GL_DeleteContext(contexto);
  SDL_DestroyWindow(janela);
  return 0;
}
