/* Campos de texto do Guia v5 fora do desktop. O assistente de fonte abria o
 * teclado do app e ele nao aparecia nem recebia teclas: desenho, eventos e
 * passo so existiam com NV_DESKTOP_UI. Aqui os caminhos reais correm com GL. */
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Uint32 agora_ms = 10000;
static Uint32 test_ticks(void) { return agora_ms; }
#define SDL_GetTicks test_ticks
#include "../src/guia.c"
#ifndef GUIAV5_UNDER_TEST
#define GUIAV5_UNDER_TEST "../src/guiav5ui.c"
#endif
#include GUIAV5_UNDER_TEST

void teste_app_no_guia(void);
int teste_app_tela_do_guia(void);
void app_evento(const SDL_Event *e);
void teclado_teste_cursor(int antes_do_fim);
void teclado_teste_campo(int *x0, int *x1, int *y0, int *y1);
void teclado_teste_sistema(const char *t);   /* o texto que volta do teclado do sistema, da voz ou do celular */

/* text.c sobe as linhas por aqui: a largura da maior textura de texto. */
static int linha_max;
void teste_linha_tex(GLenum alvo, GLint nivel, GLint interno, GLsizei w, GLsizei h, GLint borda, GLenum fmt, GLenum tipo, const void *px) {
  if (w > linha_max) linha_max = w;
  glTexImage2D(alvo, nivel, interno, w, h, borda, fmt, tipo, px);
}

static int falhas;
#define CHECK(ok, nome) do { \
  if (!(ok)) { printf("FALHOU: %s (linha %d)\n", nome, __LINE__); falhas++; } \
  else printf("ok: %s\n", nome); \
} while (0)

static SDL_Window *janela;
static const char *saida;
static unsigned char tela_a[1920 * 1080 * 4], tela_b[1920 * 1080 * 4];

static void quadro(void) {
  agora_ms += 16;
  g5ui_update();
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(16); gfx_novo_quadro();
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  g5ui_draw();
}
static void quadros(int n) { while (n--) { quadro(); if (n) SDL_GL_SwapWindow(janela); } }
static void ler(unsigned char *px) { glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px); }
static void capturar(const char *nome) {
  if (!saida) return;
  char path[600];
  snprintf(path, sizeof path, "%s/%s.png", saida, nome);
  ler(tela_b);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, tela_b + (1079 - y) * 1920 * 4, 1920 * 4);
  IMG_SavePNG(s, path); SDL_FreeSurface(s);
}
static void tecla(SDL_Keycode k, int tipo, int repete) {
  SDL_Event e = {0};
  e.type = tipo; e.key.keysym.sym = k; e.key.keysym.scancode = SDL_GetScancodeFromKey(k); e.key.repeat = repete;
  guia_evento(&e);
}
static void aperta(SDL_Keycode k) { tecla(k, SDL_KEYDOWN, 0); quadros(2); tecla(k, SDL_KEYUP, 0); quadros(2); }
static void digita(const char *t) {
  for (; *t; t++) {
    SDL_Event e = {0};
    e.type = SDL_TEXTINPUT; e.text.text[0] = *t;
    guia_evento(&e);
  }
}
static void concluir(void) {
  for (int i = 0; i < 12; i++) aperta(SDLK_DOWN);
  for (int i = 0; i < 6; i++) aperta(SDLK_RIGHT);
  aperta(SDLK_RETURN); quadros(40);
}
static void credenciais(int tipo) {
  g5ui_open("setup-tipo"); activate(tipo); nav = -1; quadros(40);
  assert(!strcmp(screen, "setup-credenciais"));
}
/* Pixels do retangulo central que mudaram de verdade entre as duas leituras. */
static int mudou(void) {
  int n = 0;
  for (int y = 340; y < 740; y += 4) for (int x = 560; x < 1360; x += 4) {
    const unsigned char *a = tela_a + (y * 1920 + x) * 4, *b = tela_b + (y * 1920 + x) * 4;
    n += abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) > 12;
  }
  return n;
}

static void campo_na_tv(void) {
  const char *url = "https://lista.test/Raw/a_b?u=1&p=%20";
  credenciais(1);
  focus = 0; quadros(20); ler(tela_a); capturar("m3u-vazio");
  aperta(SDLK_RETURN);
  CHECK(teclado_aberto(), "OK no campo da URL abre o teclado");
  CHECK(!teclado_mascarado(), "a URL aparece enquanto e digitada, como em Ajustes");
  quadros(40); ler(tela_b);
  CHECK(mudou() > 4000, "o teclado aparece na tela");
  capturar("m3u-teclado");
  aperta(SDLK_RETURN);
  CHECK(strlen(teclado_texto()) == 1, "OK digita a letra em foco, uma vez");
  aperta(SDLK_BACKSPACE);
  digita(url);
  CHECK(!strcmp(teclado_texto(), url), "o texto do sistema entra no campo");
  /* Voltar segurado: fecha so o teclado. */
  tecla(SDLK_AC_BACK, SDL_KEYDOWN, 0); quadros(2);
  tecla(SDLK_AC_BACK, SDL_KEYDOWN, 1); quadros(2);
  tecla(SDLK_AC_BACK, SDL_KEYUP, 0); quadros(40);
  CHECK(!teclado_aberto() && !strcmp(screen, "setup-credenciais"), "Voltar fecha so o teclado");
  CHECK(!draft.playlist[0], "Voltar nao grava o texto");
  CHECK(!teclado_texto()[0], "o texto sai da memoria");
  ler(tela_b);
  CHECK(!mudou(), "a tela volta a ser a mesma");
  aperta(SDLK_RETURN); digita(url); concluir();
  CHECK(!teclado_aberto() && !strcmp(draft.playlist, url), "Concluir grava a URL");
  CHECK(!strcmp(screen, "setup-credenciais"), "o soltar do OK nao ativa a tela de baixo");
  capturar("m3u-preenchido");

  credenciais(0);
  focus = 2; aperta(SDLK_RETURN);
  CHECK(teclado_aberto() && teclado_mascarado(), "a senha abre mascarada");
  digita("s3nha"); concluir();
  CHECK(!strcmp(draft.password, "s3nha"), "Concluir grava a senha");
  capturar("xtream");
}

/* Todo campo que chama input() fora do assistente. */
static void outros_campos(void) {
  g5ui_open("setup-categorias"); quadros(40); focus = 0; aperta(SDLK_RETURN);
  digita("abc"); concluir();
  CHECK(!strcmp(query, "abc"), "busca de categorias"); query[0] = 0;
  g5ui_open("setup-epg"); quadros(40); focus = 1; aperta(SDLK_RETURN);
  digita("http://a.b/x"); concluir();
  CHECK(!strcmp(draft.xmltv, "http://a.b/x"), "URL XMLTV do assistente"); draft.xmltv[0] = 0;
  g5ui_open("esportes-ligas"); quadros(40);
  gs_picker_open = 1; focus = 3239; gs_picker_activate(); quadros(20);
  digita("copa"); concluir();
  CHECK(!strcmp(gs_picker_query, "copa") && !query[0], "busca de competições filtra as competições");
  gs_picker_open = 0; gs_picker_query[0] = 0;
}

static void sair_fecha(void) {
  credenciais(0); focus = 0; aperta(SDLK_RETURN);
  g5ui_open("grade"); quadros(2);
  CHECK(!teclado_aberto() && edit < 0, "trocar de tela fecha o teclado");
  teclado_fechar_imediato(); edit = -1;
  credenciais(0); focus = 0; aperta(SDLK_RETURN);
  g5ui_close();
  CHECK(!teclado_aberto() && edit < 0, "sair do Guia fecha o teclado");
  teclado_fechar_imediato(); edit = -1;
}

static int utf8_inteiro(const char *s) { return !strchr(s, '?') && SDL_utf8strlen(s) * 2 == strlen(s); }
/* Texto humano volta inteiro do teclado do sistema, e cabe onde e guardado. */
static void texto_do_sistema(void) {
  char longo[2100];
  credenciais(0); snprintf(draft.name, sizeof draft.name, "Televisão"); focus = 6; aperta(SDLK_RETURN);
  teclado_teste_sistema("Televisão"); concluir();
  CHECK(!strcmp(draft.name, "Televisão"), "o nome da fonte volta com acento");
  activate(100 + CRED_APAGA); activate(100 + CRED_APAGA);
  CHECK(!strcmp(draft.name, "Televis"), "apagar tira a letra acentuada inteira");
  draft.name[0] = 0; focus = 6; aperta(SDLK_RETURN);
  for (int i = 0; i < 60; i++) memcpy(longo + i * 2, "é", 3);
  teclado_teste_sistema(longo); concluir();
  CHECK(strlen(draft.name) == 94 && utf8_inteiro(draft.name), "o nome para numa letra inteira");
  draft.name[0] = 0;
  focus = 2; aperta(SDLK_RETURN); teclado_teste_sistema("señha"); concluir();
  CHECK(!strcmp(draft.password, "señha"), "a senha aceita o que o provedor aceita"); draft.password[0] = 0;
  focus = 0; aperta(SDLK_RETURN);
  memset(longo, 'a', 400); longo[400] = 0; teclado_teste_sistema(longo);
  CHECK(strlen(teclado_texto()) == sizeof draft.server - 1, "o servidor para no que cabe");
  aperta(SDLK_AC_BACK);
  g5ui_open("setup-categorias"); quadros(40); focus = 0; aperta(SDLK_RETURN);
  teclado_teste_sistema("Новости"); concluir();
  CHECK(!strcmp(query, "Новости"), "a busca aceita cirilico"); query[0] = 0;
  for (int i = 0; i < 100; i++) memcpy(longo + i * 2, "é", 3);
  focus = 0; aperta(SDLK_RETURN); teclado_teste_sistema(longo); concluir();
  CHECK(strlen(query) == 138 && utf8_inteiro(query), "a busca para numa letra inteira"); query[0] = 0;
  g5ui_open("setup-epg"); quadros(40); focus = 1; aperta(SDLK_RETURN);
  memset(longo, 'a', 2000); longo[2000] = 0; memcpy(longo, "http://a.b/", 11); teclado_teste_sistema(longo);
  CHECK(strlen(teclado_texto()) == sizeof draft.xmltv - 1, "a URL XMLTV para no que cabe");
  aperta(SDLK_AC_BACK); draft.xmltv[0] = 0;
  /* Renomear a fonte, na lista: o teclado e o mesmo. */
  g5ui_open("fontes-gerenciar"); quadros(20);
  snprintf(sources_edit, sizeof sources_edit, "g5m3u"); input(8, "Nome da fonte", "", 0); quadros(2);
  teclado_teste_sistema("Televisão"); concluir();
  LtvPref *pref = ltv_pref("g5m3u", 0);
  CHECK(pref && !strcmp(pref->nome, "Televisão"), "renomear a fonte grava o nome");
}

/* Trocar o tipo da fonte devolve as teclas ao lado para o endereco. */
static void teclas_seguem_a_fonte(void) {
  credenciais(0); draft.password[0] = draft.playlist[0] = 0;
  focus = 2; aperta(SDLK_RETURN); aperta(SDLK_AC_BACK);
  credenciais(1); activate(100); activate(101);
  CHECK(!strcmp(draft.playlist, "ab") && !draft.password[0], "as teclas ao lado escrevem na URL, nao na senha da outra fonte");
  draft.playlist[0] = 0;
}

/* O OK que concluiu a busca nao come o soltar do proximo. */
static void ok_depois_de_concluir(void) {
  g5ui_open("esportes-ligas"); quadros(40);
  focus = 2021; aperta(SDLK_RETURN);
  CHECK(teclado_aberto(), "a busca de esportes abre o teclado");
  digita("copa"); concluir();
  query[0] = 0; gv_zone = 0; focus = 2200;
  tecla(SDLK_RETURN, SDL_KEYDOWN, 0); int contando = gv_ok_desde != 0;
  tecla(SDLK_RETURN, SDL_KEYUP, 0);
  CHECK(contando && !gv_ok_desde, "o proximo OK solta a contagem do segurar");
}

/* As teclas de cor do Guia esperam o teclado fechar (rota real, app_evento). */
static void teclas_de_cor(void) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  teste_app_no_guia();
  for (int acao = AJ_COR_GUIA_ESPORTES; acao <= AJ_COR_GUIA_MULTIVIEW; acao++) {
    ajustes_definir_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AMARELA, acao);
    credenciais(1); focus = 0; aperta(SDLK_RETURN); digita("http://a.b/lista");
    e.key.keysym.sym = SDLK_F3; app_evento(&e);
    e.key.keysym.sym = 0; e.key.keysym.scancode = NV_SCANCODE_YELLOW; app_evento(&e);
    e.key.keysym.scancode = 0; quadros(2);
    CHECK(teste_app_tela_do_guia() && !strcmp(screen, "setup-credenciais") && !strcmp(teclado_texto(), "http://a.b/lista"),
          "a tecla de cor nao joga fora o que se digita");
    aperta(SDLK_AC_BACK);
    e.key.keysym.sym = SDLK_F3; app_evento(&e); quadros(2);
    CHECK(strcmp(screen, "setup-credenciais"), "com o teclado fechado a tecla de cor age");
  }
  ajustes_definir_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AMARELA, AJ_COR_GUIA_NADA);
}

static const char *fotos;   /* NUVIO_TECLADO_FOTOS: tela crua de cada texto */
static int campo_x0, campo_x1, campo_y0, campo_y1;
static void foto(const char *nome, const char *texto, int senha, int recua) {
  teclado_abrir_com("URL da lista M3U", "", TECLADO_LONGO, alphabet, NULL);
  if (senha) { teclado_tipo(TECLADO_TIPO_SENHA); teclado_mascarar(1); }
  teclado_aceitar_utf8(1);
  edit = 3; edit_saida = 0; snprintf(edit_tela, sizeof edit_tela, "%s", screen);
  agora_ms = 1000000; quadros(60);
  teclado_teste_sistema(texto);
  if (recua) teclado_teste_cursor(recua);
  quadros(2); ler(tela_a);
  teclado_teste_campo(&campo_x0, &campo_x1, &campo_y0, &campo_y1);
  if (fotos) {
    char path[600]; snprintf(path, sizeof path, "%s/%s.rgba", fotos, nome);
    FILE *f = fopen(path, "wb"); fwrite(tela_a, 1, sizeof tela_a, f); fclose(f);
  }
  capturar(nome);
  input_fechar(); quadros(2);
}
/* Tinta clara do texto dentro do campo, em colunas de 1 px. */
static int colunas_com_letra(void) {
  int n = 0;
  for (int x = campo_x0; x < campo_x1; x++) {
    int claro = 0;
    for (int y = campo_y0; y < campo_y1; y++) claro |= tela_a[((1079 - y) * 1920 + x) * 4 + 1] > 200;
    n += claro;
  }
  return n;
}
static void url_comprida(void) {
  static const char LETRAS[] = "abcdefghij/klmno=pqrs&tuv_wxyz-0123456789";
  static char t[2100];
  credenciais(1); nav = 0; quadros(30);
  /* As fotos dos textos curtos servem para comparar com outro teclado.c. */
  foto("curto-1", "a", 0, 0); foto("curto-url", "http://a.b/lista.m3u", 0, 0);
  foto("curto-acento", "Televisão", 0, 0); foto("curto-cirilico", "Новости", 0, 0);
  foto("curto-senha", "segredo", 1, 0); foto("curto-cursor", "http://a.b/lista", 0, 6);
  int curto = colunas_com_letra();
  for (int i = 0; i < 2000; i++) t[i] = LETRAS[i % 41];
  t[60] = 0; foto("medio-60", t, 0, 0); t[60] = LETRAS[60 % 41];
  t[100] = 0; foto("medio-100", t, 0, 0); foto("medio-cursor", t, 0, 20); foto("medio-senha", t, 1, 0);
  t[100] = LETRAS[100 % 41];
  linha_max = 0;
  t[210] = 0; foto("longo-210", t, 0, 0); t[210] = LETRAS[210 % 41];
  int cheio = colunas_com_letra();
  t[2000] = 0; foto("longo-2000", t, 0, 0);
  CHECK(colunas_com_letra() > curto && cheio > curto, "a URL comprida aparece no campo");
  foto("longo-cursor", t, 0, 900); CHECK(colunas_com_letra() > curto, "e com o cursor no meio");
  foto("longo-senha", t, 1, 0);
  for (int i = 0; i < 1000; i++) memcpy(t + i * 2, i & 1 ? "ã" : "é", 2);
  t[2000] = 0; foto("longo-utf8", t, 0, 0);
  printf("   maior textura de linha: %d px\n", linha_max);
  CHECK(linha_max > 0 && linha_max < 2048, "nenhuma linha passa do limite de textura de uma TV");
}

static void teclas_ao_lado(void) {
  char feitas[128] = "";
  credenciais(1); draft.playlist[0] = 0; credential_field = 0;
  for (int id = 100; id < 100 + 60; id++) {   /* a tecla de apagar devolve o campo vazio */
    draft.playlist[0] = 0; activate(id);
    if (draft.playlist[0]) strncat(feitas, draft.playlist, 1);
  }
  draft.playlist[0] = 0;
  int faltam = 0;
  for (const char *c = "abcdefghijklmnopqrstuvwxyz0123456789.:/-@_?=&%"; *c; c++) faltam += !strchr(feitas, *c);
  CHECK(!faltam, "as teclas ao lado escrevem uma URL de verdade");
  CHECK(strcmp(screen, "setup-credenciais") == 0, "as teclas ao lado nao saem da tela");
}

static void valor_no_foco(void) {
  g5p_papel[0].r = (GfxRect){0, 0, 100, 100}; g5p_papel[0].f = 1; g5p_papel[0].seq = g5_quadro_seq;
  CHECK(g5p_tinta(50, 50, 1) == GD_PAPEL_TINTA, "o valor da linha em foco usa a tinta do rotulo");
  CHECK(g5p_tinta(500, 500, 1) == NV_C_GLASS_FG_66, "fora do foco o valor continua apagado");
}

#ifndef GUIAV5_SEM_TABELA
static void painel_parado(void) {
  static const char *const telas[] = {"setup-tipo", "setup-credenciais", "fontes-gerenciar"};
  for (int fosco = 0; fosco < 4; fosco++) for (int i = 0; i < 3; i++) {
    int pior = 0, canto = 0, franja = 0, um = 0; float fill[2];
    setenv("NUVIO_SHOT_VIDRO_FOSCO", fosco & 1 ? "1" : "0", 1); ajustes_teste_vidro_env();
    if (fosco & 2) {   /* Imersiva: a luz do destaque tinge o vidro */
      nv_ambiente_forca = 1; nv_luz_viva[0] = .42f; nv_luz_viva[1] = .20f; nv_luz_viva[2] = .10f;
    }
    g5ui_open(telas[i]); nav = 0; quadros(60);
    for (int novo = 0; novo < 2; novo++) {
      g5p_tab_desligada = !novo; quadros(20); ler(novo ? tela_b : tela_a);
      fill[novo] = gfx_fill_modo[GFX_VIDRO] + gfx_fill_modo[GFX_GRAD4];
      printf("   %s fosco=%d %s: fill total %.2f vidro %.2f degrade %.2f copia %.2f\n", telas[i], gfx_vidro_fosco_efetivo(),
             novo ? "tabela" : "camadas", gfx_fill, gfx_fill_modo[GFX_VIDRO], gfx_fill_modo[GFX_GRAD4], gfx_fill_modo[GFX_SNAP]);
      if (saida) { char n[80]; snprintf(n, sizeof n, "%s-f%d-%s", telas[i], fosco, novo ? "novo" : "antes"); capturar(n); if (novo) ler(tela_b); }
    }
    /* A franja de 1 px dos cantos recebe a cobertura uma vez em vez de duas. */
    for (int p = 0; p < 1920 * 1080 * 4; p++) {
      int d = abs(tela_a[p] - tela_b[p]);
      if ((p & 3) == 3 || p / (1920 * 4) >= 1080 - 128) continue;   /* o relogio do topo anda */
      int y = 1079 - p / (1920 * 4), base = i == 2 ? 960 : 976;
      if (y < 160 || (y >= base - 32 && y < base)) { franja += d > 2; if (d > canto) canto = d; }
      else if (d > pior) pior = d;
      um += d == 2;
    }
    printf("   pior diferenca %d niveis (%d canais com 2); cantos: %d, em %d canais\n", pior, um, canto, franja);
    CHECK(pior <= 2 && canto <= 5 && franja <= 400, "o painel parado tem a mesma imagem");
    CHECK(fill[1] < .15f && fill[0] > 1.2f, "sem camadas de tela cheia com mistura");
  }
}
#endif

int main(int argc, char **argv) {
  saida = argc > 1 ? argv[1] : NULL;
  fotos = getenv("NUVIO_TECLADO_FOTOS");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG);
#ifdef __linux__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  janela = SDL_CreateWindow("Guia: teclado", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela && SDL_GL_CreateContext(janela));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  ajustes_definir_vidro(1);
  epg_so_provedores(1);
  context();
  favLido = 1; estado = G_PRONTO; aberta = 1;

  valor_no_foco();
  campo_na_tv();
  sair_fecha();
  outros_campos();
  texto_do_sistema();
  teclas_seguem_a_fonte();
  ok_depois_de_concluir();
  teclas_ao_lado();
  url_comprida();
  teclas_de_cor();
#ifndef GUIAV5_SEM_TABELA
  painel_parado();
#endif
  printf(falhas ? "%d FALHA(S)\n" : "tudo certo\n", falhas);
  return falhas != 0;
}
