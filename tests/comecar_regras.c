// Começar: regras por evento de tecla pelo despacho de producao (app_evento),
// layout dentro da tela fora da prancha de TV e contagens da importacao. O
// que era de tests/comecar_shot.c (af636bb2) e continua valendo vive aqui;
// o Back retido de 700 ms saiu (parecer UX do Lote 3). As 21 pranchas ficam
// em tests/fluxo00_lote3_shot.c. Com -DNV_TOUCH_UI (comecar_shot.sh roda as
// duas) confere canvas retrato e desktop estreito.
#include "addons.h"
#include "ajustes.h"
#include "app.h"
#include "catalogo.h"
#include "celbotao.h"
#include "comecar.h"
#include "comecarregra.h"
#include "dados.h"
#include "escala.h"
#include "gfx.h"
#include "gl_compat.h"
#include "idioma.h"
#include "importarfluxo.h"
#include "layout.h"
#include "login.h"
#include "novidades20.h"
#include "logoapp.h"
#include "perfilinfantil.h"
#include "ponteiro.h"
#include "salvos.h"
#include "sistexto.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { I_NOME = 0, I_COR0 = 1, I_INFANTIL = 7, I_IDIOMA = 8, I_STREMIO = 0, I_AIO = 1, I_NUVIO = 2,
       I_TRAKT = 0, I_TV = 2, I_CH_CW = 3, I_CH_HIST = 5,
       B_VOLTAR = 100, B_PRINC = 101, B_SEC = 102, B_PULAR = 103 };
static GLuint fbo;
static Uint32 relogio = 1000;
static const char *dir;
void teclado_teste_sistema(const char *t);   // teclado.c (uso de teste)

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
static void sobe(SDL_Keycode k) { evento(k, SDL_KEYUP, 0); quadro(); }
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
  apagar();
  quadros(40);
}

static void layout(void) {
  static const float ESCALAS[] = { .8f, .85f, .9f, 1, 1.1f, 1.2f, 1.3f };
  char onde[96];
#ifdef NV_TOUCH_UI
  static const struct { int w, h, desktop; const char *nome; } TELAS[] = {
    { 1080, 1920, 0, "retrato 1080x1920" }, { 1920, 1080, 0, "paisagem 1920x1080" },
#ifdef NV_DESKTOP_UI
    { 900, 800, 1, "desktop estreito 900x800" }, { 1280, 1024, 1, "desktop 1280x1024" },
    { 1600, 900, 1, "desktop 1600x900" },
#endif
  };
  for (unsigned t = 0; t < sizeof TELAS / sizeof *TELAS; t++) {
    if (TELAS[t].desktop) layout_janela_definir(TELAS[t].w, TELAS[t].h);
    else { layout_modo_definir(1); layout_tela_definir(TELAS[t].w, TELAS[t].h); }
    for (unsigned i = 0; i < sizeof ESCALAS / sizeof *ESCALAS; i++) {
      gfx_escala_txt_definir(ESCALAS[i]);
      snprintf(onde, sizeof onde, "%s %.0f%% (%.0fx%.0f)", TELAS[t].nome, ESCALAS[i] * 100,
               (double)NV_LAYOUT_REAL_W, (double)NV_LAYOUT_REAL_H);
      layout_passos(onde, NV_LAYOUT_REAL_W == 1920.0f && NV_LAYOUT_REAL_H == 1080.0f && ESCALAS[i] == 1);
    }
  }
  gfx_escala_txt_definir(1);
  puts("layout: retrato e desktop estreito dentro da tela");
#else
  for (unsigned i = 0; i < sizeof ESCALAS / sizeof *ESCALAS; i++) {
    gfx_escala_txt_definir(ESCALAS[i]);
    snprintf(onde, sizeof onde, "TV %.0f%%", ESCALAS[i] * 100);
    layout_passos(onde, ESCALAS[i] == 1);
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
  quadro();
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
  tecla(SDLK_RETURN); assert(comecar_passo() == 1 && comecar_foco() == I_STREMIO);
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
  apagar(); quadros(40);
  puts("regras: chips mudam ajustes reais");
}

// AIOManager: OK abre o celb real; o Back pelo despacho fecha o cartao,
// cancela a espera e fica no passo; OK reabre; Pular tudo encerra.
static void regras_aio(void) {
  previa("estado=nenhum\nnome=so\n");
  tecla(SDLK_RETURN); assert(comecar_passo() == 1);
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
#endif

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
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
  SDL_Window *janela = SDL_CreateWindow("comecar-regras", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
  regras_perfil();
  regras_fim();
  regras_instalacao();
  regras_ajustes();
  regras_aio();
  regras_contagens();
#endif
  puts("comecar_regras: ok");
  SDL_GL_DeleteContext(contexto);
  SDL_DestroyWindow(janela);
  return 0;
}
