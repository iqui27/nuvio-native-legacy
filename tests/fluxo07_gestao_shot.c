// T11 de G-01 a G-08 (t03-v2, R11.1 a R11.4) e T6 sobre o PIN de G-03.
// NV_F07_VIDEO=1 grava os ciclos a 60 Hz com entrada e foco no TSV.
// NV_F07_MARCOS=1 grava também as amostras em torno das trocas de foco.
#include "fluxo07_visual.h"
#include "f07_motion.h"
#include "perfis8.h"
#include <math.h>

#define main fluxo07_lote4_main
#include "fluxo07_lote4_shot.c"
#undef main

extern PerfisGrade perfilsel_teste_fila(void);

static int reduzida, marcos;
static PerfisGrade fila, grade; // repouso de G-01 e de G-08
static P8Rect botao;            // Gerenciar com o foco
static const char *const gerenciar = "perfil:gerenciar", *const ana = "gerenciar:ana";

static float coluna(PerfisGrade g, int i) { return g.x + g.diametro * 0.5f + i * (g.diametro + g.vao); }
static int px(float v) { return (int)lroundf(v); }
static int linhaGl(float y) { return SHOT_H - 1 - px(y); }

// As coordenadas saem do código e são ancoradas uma vez na geometria do
// Fluxo 00: fila de 224 px, Gerenciar à direita e grade de 184 px.
static void geometria(void) {
  P8 cena = {0};
  cena.weight[P8_MANAGE] = 1;
  botao = p8_manage(&cena);
  fila = perfilsel_teste_fila();
  grade = perfisedit_grade(perfis_n());
  assert(fila.diametro == 224 && px(fila.y) == 456 && px(coluna(fila, 0)) == 300 &&
         px(coluna(fila, 2)) == 960 && px(coluna(fila, 4)) == 1620);
  assert(grade.diametro == 184 && px(grade.y) == 468 && px(coluna(grade, 0)) == 546 &&
         px(coluna(grade, 1)) == 822 && px(coluna(grade, 2)) == 1098);
  assert(px(botao.x + botao.w * 0.5f) == 1644 && px(botao.y + botao.h * 0.5f) == 961);
}

static float entre(float a, float b, float p) { return a + (b - a) * p; }
static PerfisGrade pose(float p) {
  return (PerfisGrade){ .x = entre(fila.x, grade.x, p), .diametro = entre(fila.diametro, grade.diametro, p),
                        .vao = entre(fila.vao, grade.vao, p), .y = entre(fila.y, grade.y, p) };
}

static void preparar(void) {
  perfilsel_iniciar();
  for (int i = 0; i < 44; i++) passo(32);
  foco(0, 0, 0, 0);
}

static void avancar(int ms) {
  assert(ms >= 0);
  while (ms > 0) {
    int delta = ms > 17 ? 17 : ms;
    passo(delta);
    ms -= delta;
  }
}

static void comando(SDL_Keycode k) {
  SDL_Event ev = { .type = SDL_KEYDOWN };
  ev.key.keysym.sym = k;
  perfilsel_evento(&ev);
  ev.type = SDL_KEYUP;
  perfilsel_evento(&ev);
  passo(0);
}

static const char *alvo(int aberto) {
  assert(perfisedit_aberto() == aberto);
  if (aberto) editor(0, 0);
  else foco(0, 1, 0, 0);
  return aberto ? ana : gerenciar;
}

static void quadros(int aquecendo, int quantidade) {
  int completos = 0;
  for (int i = 0; i < 200 && completos < quantidade; i++) {
    f07v_begin(shot, agora);
    perfilsel_desenhar(agora);
    int raio = 0;
    int n = perfilsel_lote4_teste_mural(&raio);
    int pronto = f07v_ready("T11/T6") && n == 36 && raio == (vidro ? NV_BLUR_SURFACE / 2 : 0);
    if (!aquecendo) assert(!gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
    completos = pronto ? completos + 1 : 0;
  }
  assert(completos == quantidade && ajustes_vidro() == vidro && ajustes_animacoes_reduzidas() == reduzida);
}

static void desenhar(int aquecendo) { quadros(aquecendo, 2); }

static void origem(int volta) {
  preparar();
  tecla(SDLK_DOWN);
  avancar(500);
  alvo(0);
  desenhar(1);
  if (volta) {
    comando(SDLK_RETURN);
    avancar(400);
    alvo(1);
    desenhar(0);
  }
}

// Mede os limites de cor da Ana na linha do centro. A inicial branca
// divide o disco, mas não altera os dois extremos violeta.
static float centroAna(float progresso) {
  unsigned char linha[700][4];
  PerfisGrade g = pose(progresso);
  glReadPixels(0, linhaGl(g.y), 700, 1, GL_RGBA, GL_UNSIGNED_BYTE, linha);
  assert(glGetError() == GL_NO_ERROR);
  int esq = -1, dir = -1;
  for (int x = 0; x < 700; x++) {
    if (linha[x][2] > linha[x][0] + 35 && linha[x][2] > linha[x][1] + 35) {
      if (esq < 0) esq = x;
      dir = x;
    }
  }
  assert(esq >= 0 && dir - esq > g.diametro - 9);
  return (esq + dir + 1) * 0.5f;
}

static void conferirFoco(float progresso) {
  // Em M não pode haver dois focos nem um aro translúcido.
  unsigned char aro[12][4], fundo[4];
  PerfisGrade g = pose(progresso);
  float raio = g.diametro * (1 + NV_SP_ITEMS / grade.diametro) * 0.5f;
  glReadPixels(px(coluna(g, 0) - raio) - 12, linhaGl(g.y), 12, 1, GL_RGBA, GL_UNSIGNED_BYTE, aro);
  // Entre a borda do botão e o lápis só há o papel do foco.
  glReadPixels(px(botao.x + NV_SP_BLOCKS), linhaGl(botao.y + botao.h * 0.5f), 1, 1,
               GL_RGBA, GL_UNSIGNED_BYTE, fundo);
  assert(glGetError() == GL_NO_ERROR);
  int branco = 0;
  for (int i = 0; i < 12; i++)
    branco |= aro[i][0] > 220 && aro[i][1] > 220 && aro[i][2] > 220;
  int papel = fundo[0] > 220 && fundo[1] > 220 && fundo[2] > 220;
  assert(branco == perfisedit_aberto() && papel == !branco);
}

// O pivô do lápis de Bruno nas poses intermediárias de ida e volta.
static void conferirLapis(float progresso) {
  unsigned char pixels[48][48][4];
  PerfisGrade g = pose(progresso);
  float raio = g.diametro * 0.5f;
  int x = px(coluna(g, 1) + raio * 0.65f - NV_SP_ITEMS), y0 = px(g.y - raio * 0.70f - NV_SP_ITEMS);
  glReadPixels(x - 24, SHOT_H - y0 - 24, 48, 48, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  int n = 0, sx = 0, sy = 0;
  for (int y = 0; y < 48; y++) {
    for (int i = 0; i < 48; i++) {
      if (pixels[y][i][1] > 95 && pixels[y][i][2] > 95) {
        n++;
        sx += i;
        sy += y;
      }
    }
  }
  assert(n > 10 && fabsf((float)sx / n - 23.5f) < 3 && fabsf((float)sy / n - 23.5f) < 3);
}

static void prova(const char *caso, int ms, const char *chave) {
  char nome[128];
  if (!marcos) return;
  snprintf(nome, sizeof nome, "prova-%s-%s-%d.png", caso, reduzida ? "reduzido" : "normal", ms);
  f07v_save(shot, saida, vidro, nome, chave, ms);
}

static void prancha(const char *id, int ms, const char *chave) {
  char nome[80];
  snprintf(nome, sizeof nome, "motion-%s.png", id);
  f07v_save(shot, saida, vidro, nome, chave, ms);
}

static void ciclo(int volta) {
  const int roteiro[] = {0, 17, 30, 43, 60, 77, 90, 120, 140, 220, 280, 320};
  const int fim = reduzida ? 120 : 320;
  int anterior = 0;
  origem(volta);
  const char *caso = volta ? "r11-2" : "r11-1";
  if (!reduzida) {
    prova(caso, -17, alvo(volta));
    avancar(17);
  }
  // O frame ilustrativo c9JKE tem o botão aceso na origem. O KEYDOWN,
  // no mesmo instante, já transfere o foco para a Ana no modo normal.
  if (vidro && !reduzida && !volta) {
    desenhar(0);
    conferirFoco(0);
    assert(fabsf(centroAna(0) - coluna(fila, 0)) <= 2);
    prancha("c9JKE", 0, alvo(0));
  }
  comando(volta ? SDLK_ESCAPE : SDLK_RETURN);
  for (size_t i = 0; i < sizeof roteiro / sizeof roteiro[0] && roteiro[i] <= fim; i++) {
    int ms = roteiro[i];
    avancar(ms - anterior);
    anterior = ms;
    const char *chave = alvo((reduzida && ms < 60) ? volta : !volta);
    PerfilSelTesteMovimento p = perfilsel_teste_movimento();
    assert(p.ativa == (ms < fim) && p.tituloSeletor * p.tituloGrade == 0);
    float progresso = reduzida ? (ms >= 60) : f07_curva_expo(ms / 320.f);
    if (volta) progresso = 1 - progresso;
    assert(fabsf(p.progresso - progresso) < 0.001f);
    if (reduzida) {
      assert(fabsf(p.fileira - fabsf(ms - 60.f) / 60) < 0.001f);
      assert(p.selos == progresso);
    } else {
      float selos = f07_jan(ms, 60, 220);
      assert(fabsf(p.selos - (volta ? 1 - selos : selos)) < 0.001f);
      assert(fabsf(p.extras + p.selos - 1) < 0.001f);
      float sai = volta ? p.tituloGrade : p.tituloSeletor;
      float entra = volta ? p.tituloSeletor : p.tituloGrade;
      assert(fabsf(sai - (1 - f07_curva_saida(f07_jan(ms, 0, 120)))) < 0.001f);
      assert(fabsf(entra - f07_curva_B(f07_jan(ms, 120, 280))) < 0.001f);
    }
    desenhar(0);
    conferirFoco(progresso);
    if (!reduzida && (ms == 140 || (volta && ms == 60))) conferirLapis(progresso);
    if (!reduzida || p.fileira > 0.7f || perfisedit_aberto())
      assert(fabsf(centroAna(progresso) - coluna(pose(progresso), 0)) <= 2);
    if ((reduzida && (ms == 43 || ms == 60 || ms == 77)) || (!reduzida && ms <= 17))
      prova(caso, ms, chave);
    if (!vidro) {
      if (!reduzida && !volta && ms == 140) prancha("A8dJIE", ms, chave);
    } else if (!reduzida) {
      if (ms == 60) prancha(volta ? "QECce" : "crX1T", ms, chave);
      if (ms == 140) prancha(volta ? "ZM8z0" : "dUtYj", ms, chave);
      if (!volta && ms == 320) prancha("X5SqV", ms, chave);
    } else if (!volta) {
      if (ms == 30) prancha("eBIBu", ms, chave);
      if (ms == 60) prancha("vi4TP", ms, chave);
      if (ms == 90) prancha("PRaZ2", ms, chave);
    }
  }
}

static void reverter(void) {
  int ms = reduzida ? 30 : 120;
  origem(0);
  if (!reduzida) {
    prova("r11-3", -17, alvo(0));
    avancar(17);
  }
  comando(SDLK_RETURN);
  desenhar(0);
  prova("r11-3", 0, alvo(!reduzida));
  if (!reduzida) {
    avancar(17);
    desenhar(0);
    prova("r11-3", 17, alvo(1));
    avancar(86);
    desenhar(0);
    prova("r11-3", 103, alvo(1));
    avancar(17);
  } else avancar(ms);
  PerfilSelTesteMovimento antes = perfilsel_teste_movimento();
  comando(SDLK_ESCAPE);
  alvo(0);
  PerfilSelTesteMovimento depois = perfilsel_teste_movimento();
  assert(depois.ativa && fabsf(depois.progresso - antes.progresso) < 0.001f);
  assert(fabsf(depois.fileira - antes.fileira) < 0.001f && fabsf(depois.selos - antes.selos) < 0.001f);
  desenhar(0);
  prova("r11-3", ms, gerenciar);
  avancar(17);
  depois = perfilsel_teste_movimento();
  float p = f07_curva_rev(17.f / ms);
  assert(fabsf(depois.progresso - antes.progresso * (1 - p)) < 0.001f);
  assert(fabsf(depois.fileira - (antes.fileira + (1 - antes.fileira) * p)) < 0.001f);
  desenhar(0);
  prova("r11-3", ms + 17, alvo(0));
  avancar(ms - 17);
  desenhar(0);
  assert(!perfilsel_teste_movimento().ativa);
  prova("r11-3", ms * 2, alvo(0));
  if (!reduzida) return;
  // R11.3 variante. A página a 50% sai em 30 ms após o marco.
  comando(SDLK_RETURN);
  avancar(90);
  alvo(1);
  comando(SDLK_ESCAPE);
  avancar(29);
  alvo(1);
  avancar(1);
  alvo(0);
  assert(perfilsel_teste_movimento().fileira == 0);
  avancar(60);
  assert(!perfilsel_teste_movimento().ativa);
  alvo(0);
}

static void voltarEReabrir(void) {
  origem(1);
  if (!reduzida) {
    prova("r11-4", -17, alvo(1));
    avancar(17);
  }
  comando(SDLK_ESCAPE);
  desenhar(0);
  prova("r11-4", 0, alvo(reduzida));
  int anterior = 0;
  const int roteiro[] = {13, 17, 30, 43, 47, 60, 77, 93, 120, 137, 153, 197, 350};
  for (size_t i = 0; i < sizeof roteiro / sizeof roteiro[0]; i++) {
    int ms = roteiro[i];
    if (reduzida && ms > 197) break;
    avancar(ms - anterior);
    anterior = ms;
    if (ms == 30) {
      PerfilSelTesteMovimento antes = perfilsel_teste_movimento();
      comando(SDLK_RETURN);
      PerfilSelTesteMovimento depois = perfilsel_teste_movimento();
      assert(fabsf(antes.progresso - depois.progresso) < 0.001f);
    }
    PerfilSelTesteMovimento pose = perfilsel_teste_movimento();
    const char *chave = alvo(reduzida ? ms < 60 || ms >= 137 : ms >= 30);
    assert(pose.naFila == (reduzida && ms >= 30 && ms < 77));
    assert(pose.ativa == (ms < (reduzida ? 197 : 350)));
    desenhar(0);
    if (reduzida && vidro && ms == 60) prancha("eIPKD", ms, chave);
    if ((reduzida && ms >= 43 && ms != 47) || (!reduzida && ms <= 47))
      prova("r11-4", ms, chave);
  }
  alvo(1);
}

static void mouse(Uint32 tipo, int x, int y) {
  SDL_Event evento = { .type = tipo };
  if (tipo == SDL_MOUSEMOTION) {
    evento.motion.x = x;
    evento.motion.y = y;
  } else {
    evento.button.button = SDL_BUTTON_LEFT;
    evento.button.x = x;
    evento.button.y = y;
  }
  assert(ponteiro_evento(&evento, perfilsel_evento));
}

static void testarPonteiro(void) {
  const PonteiroAlvo *alvos;
  ponteiro_teste_toque(1);
  // DOWN em Ana ou Adicionar e o OK de Gerenciar no mesmo ciclo. Nem o
  // hover nem o UP ainda associados à fileira podem atravessar a mudança.
  for (int adicionar = 0; adicionar <= 1; adicionar++) {
    origem(0);
    ponteiro_desenhar();
    int x = px(coluna(fila, adicionar ? 4 : 0)), y = px(fila.y);
    int n = ponteiro_teste_lista(&alvos), i = ponteiro_teste_hit(x, y);
    assert(i >= 0 && i < n && alvos[i].ativar && alvos[i].a == (adicionar ? 4 : 0));
    mouse(SDL_MOUSEBUTTONDOWN, x, y);
    comando(SDLK_RETURN);
    mouse(SDL_MOUSEMOTION, x, y);
    mouse(SDL_MOUSEBUTTONUP, x, y);
    assert(!perfilsel_concluido() && perfilsel_teste_movimento().ativa);
    alvo(!reduzida);
    avancar(60);
    alvo(1);
    comando(SDLK_ESCAPE);
    avancar(120);
    alvo(0);
  }
  int yGrade = px(grade.y), xAna = px(coluna(grade, 0)), xBruno = px(coluna(grade, 1));
  int xBotao = px(botao.x + botao.w * 0.5f), yBotao = px(botao.y + botao.h * 0.5f);
  for (int naFila = 0; reduzida && naFila < 2; naFila++) {
    origem(1);
    ponteiro_desenhar();
    int n = ponteiro_teste_lista(&alvos);
    int bruno = ponteiro_teste_hit(xBruno, yGrade);
    assert(bruno >= 0 && bruno < n && alvos[bruno].ativar && alvos[bruno].b == 2);

    // DOWN e UP leem a última lista publicada, mesmo com o Back entre eles.
    mouse(SDL_MOUSEBUTTONDOWN, xBruno, yGrade);
    comando(SDLK_ESCAPE);
    mouse(SDL_MOUSEBUTTONUP, xBruno, yGrade);
    alvo(1);
    const int instantes[] = {0, 30, 59};
    for (size_t i = 0; i < sizeof instantes / sizeof instantes[0]; i++) {
      int ms = instantes[i];
      if (i) avancar(ms - instantes[i - 1]);
      if (naFila && ms == 30) comando(SDLK_RETURN);
      desenhar(0);
      conferirFoco(1);
      ponteiro_desenhar();
      // O aro da Ana continua na tela. Só o anteparo absorve o clique.
      assert(ponteiro_teste_lista(&alvos) == 1 && !alvos[0].focar && !alvos[0].ativar);
      mouse(SDL_MOUSEMOTION, xBruno, yGrade);
      mouse(SDL_MOUSEBUTTONDOWN, xBruno, yGrade);
      mouse(SDL_MOUSEBUTTONUP, xBruno, yGrade);
      alvo(1);
      assert(perfilsel_teste_movimento().naFila == (naFila && ms >= 30));
    }

    avancar(1);
    alvo(0);
    desenhar(0);
    conferirFoco(0);
    ponteiro_desenhar();
    assert(ponteiro_teste_lista(&alvos) == 2 && ponteiro_teste_hit(xBotao, yBotao) == 1);
    assert(alvos[1].ativar && perfilsel_teste_movimento().naFila == naFila);
    if (naFila) avancar(17); // OK em M+1
    else {
      mouse(SDL_MOUSEBUTTONDOWN, xBotao, yBotao);
      mouse(SDL_MOUSEBUTTONUP, xBotao, yBotao);
      passo(0);
    }
    assert(!perfilsel_teste_movimento().naFila);
    avancar(59);
    alvo(0);
    avancar(1);
    alvo(1);
    desenhar(0);
    conferirFoco(1);
    ponteiro_desenhar();
    assert(ponteiro_teste_lista(&alvos) == 2 && ponteiro_teste_hit(xAna, yGrade) == 1);
    mouse(SDL_MOUSEBUTTONDOWN, xAna, yGrade);
    mouse(SDL_MOUSEBUTTONUP, xAna, yGrade);
    editor(1, 0);
  }
  ponteiro_ocultar();
  ponteiro_teste_toque(0);
}

enum { LADO_FOTO = 24, BYTES_FOTO = LADO_FOTO * LADO_FOTO * 4 };
static void amostrarFoto(PerfisGrade g, unsigned char *rgb) {
  glReadPixels(px(coluna(g, 2)) - LADO_FOTO / 2, SHOT_H - px(g.y) - LADO_FOTO / 2, LADO_FOTO, LADO_FOTO,
               GL_RGBA, GL_UNSIGNED_BYTE, rgb);
  assert(glGetError() == GL_NO_ERROR);
}

static void conferirFoto(const unsigned char *origemFoto, const unsigned char *visto) {
  // Um LSB de arredondamento da amostragem pode variar com a origem do quad.
  int pico = 0;
  for (int i = 0; i < BYTES_FOTO; i++) {
    int erro = abs((int)visto[i] - origemFoto[i]);
    if (erro > pico) pico = erro;
  }
  printf("T11 avatar 24x24: maior desvio por canal %d/255\n", pico);
  assert(pico <= 1);
}

// O disco de G-08 tem outro diâmetro e perde a transparência da fila. A
// referência do destino é a própria foto, opaca, no lugar exato da Clara.
static void fotoNaGrade(const char *caminho, unsigned char *rgb) {
  GLuint foto = tex_obter_larg_qualquer(caminho, grade.diametro);
  assert(foto);
  f07v_begin(shot, agora);
  gfx_tex_aspect_atual = tex_aspecto(caminho);
  gfx_card_forcar_cover_atual = 1;
  gfx_rect((GfxRect){ coluna(grade, 2) - grade.diametro * 0.5f, grade.y - grade.diametro * 0.5f,
                      grade.diametro, grade.diametro },
           foto, GFX_CARD, 0, 0, 0, 0.5f, 0, 0, 0, 1);
  gfx_card_forcar_cover_atual = 0;
  gfx_tex_aspect_atual = 0;
  amostrarFoto(grade, rgb);
}

static void testarFoto(void) {
  unsigned char origemFoto[BYTES_FOTO], destinoFoto[BYTES_FOTO], visto[BYTES_FOTO];
  origem(0);
  // Estabilizar inclusive o último subpixel da entrada de G-01 antes de
  // comparar o recorte com T11, que usa a opacidade exata de repouso.
  avancar(1000);
  desenhar(0);
  ContaPerfil *clara = (ContaPerfil *)perfis_item(2);
  assert(clara && !clara->avatarUrl[0]);
  amostrarFoto(fila, visto);
  // Uma imagem sintética local já carregada pelo mural. Nenhuma URL externa.
  const char *caminho = cat_item(0)->poster;
  assert(*caminho == '/' && tex_aspecto(caminho) > 0);
  assert(snprintf(clara->avatarUrl, sizeof clara->avatarUrl, "%s", caminho) < (int)sizeof clara->avatarUrl);
  desenhar(0);
  amostrarFoto(fila, origemFoto);
  assert(memcmp(origemFoto, visto, BYTES_FOTO) != 0);
  comando(SDLK_RETURN);
  if (reduzida) avancar(120);
  else {
    desenhar(0);
    amostrarFoto(fila, visto);
    conferirFoto(origemFoto, visto);
    avancar(320);
  }
  alvo(1);
  fotoNaGrade(caminho, destinoFoto);
  desenhar(0);
  amostrarFoto(grade, visto);
  conferirFoto(destinoFoto, visto);

  // Uma URL ainda sem textura volta à inicial sem iniciar outro pedido.
  assert(snprintf(clara->avatarUrl, sizeof clara->avatarUrl, "%s/ausente.png", saida) < (int)sizeof clara->avatarUrl);
  unsigned faltas = tex_n_falta;
  desenhar(0);
  amostrarFoto(grade, visto);
  assert(tex_n_falta == faltas && memcmp(destinoFoto, visto, BYTES_FOTO) != 0);
  snprintf(clara->avatarUrl, sizeof clara->avatarUrl, "%s", caminho);
  comando(SDLK_ESCAPE);
  avancar(320);
  alvo(0);
  desenhar(0);
  amostrarFoto(fila, visto);
  conferirFoto(origemFoto, visto);
  clara->avatarUrl[0] = 0;
}

static void testarEntrada(void) {
  origem(0);
  comando(SDLK_RETURN);
  SDL_Event evento = { .type = SDL_KEYDOWN };
  evento.key.keysym.sym = SDLK_RETURN;
  evento.key.repeat = 1;
  perfilsel_evento(&evento);
  assert(!perfilsel_teste_movimento().naFila);
  if (reduzida) {
    // Só o comando mais recente é repetido em M+1.
    avancar(20);
    comando(SDLK_RETURN);
    avancar(10);
    comando(SDLK_RIGHT);
    assert(perfilsel_teste_movimento().naFila);
    avancar(30);
    alvo(1);
    avancar(17);
    editor(0, 1);
    assert(!perfilsel_teste_movimento().naFila);
    comando(SDLK_ESCAPE);
    avancar(120);
    alvo(0);

    // O evento desse quadro chega antes do update, como no loop principal.
    comando(SDLK_RETURN);
    avancar(43);
    evento.key.keysym.sym = SDLK_RIGHT;
    evento.key.repeat = 0;
    perfilsel_evento(&evento);
    passo(17);
    editor(0, 1);
    assert(!perfilsel_teste_movimento().naFila);
  } else {
    // Back tardio: o dip de títulos também vale na volta do valor visual.
    avancar(200);
    comando(SDLK_ESCAPE);
    for (int ms = 0; ms <= 200; ms += 10) {
      if (ms) passo(10);
      alvo(0);
      PerfilSelTesteMovimento pose = perfilsel_teste_movimento();
      assert(pose.ativa == (ms < 200) && pose.tituloSeletor * pose.tituloGrade == 0);
    }
    comando(SDLK_RETURN);
    comando(SDLK_RIGHT);
    editor(0, 1);
  }
  comando(SDLK_RETURN);
  editor(1, 0);
  comando(SDLK_ESCAPE);
  editor(0, 1);
}

// Os nomes de Bruno (com PIN), Clara e Kids atravessam T11 sem salto. A Ana
// fica de fora: nela o foco troca de dono no quadro do OK.
enum { FAIXA_TOPO = 330, FAIXA_BASE = 660 };
static void amostrarFileira(int x0, unsigned char *rgb) {
  glReadPixels(x0, SHOT_H - FAIXA_BASE, SHOT_W - x0, FAIXA_BASE - FAIXA_TOPO, GL_RGBA, GL_UNSIGNED_BYTE, rgb);
  assert(glGetError() == GL_NO_ERROR);
}

typedef struct { float esq, dir, topo, base, massa; } Tinta;
static Tinta tintaNome(PerfisGrade g, int i, float larguraMax) {
  static unsigned char faixa[48][400][4];
  int x0 = px(coluna(g, i)) - 200, y0 = px(g.y + g.diametro * 0.5f + NV_SP_FLOW00_INSET);
  glReadPixels(x0, SHOT_H - y0 - 48, 400, 48, GL_RGBA, GL_UNSIGNED_BYTE, faixa);
  assert(glGetError() == GL_NO_ERROR);
  Tinta t = { 1e6f, -1, 1e6f, -1, 0 };
  for (int y = 0; y < 48; y++) {
    for (int x = px(200 - larguraMax * 0.5f); x < 200 + larguraMax * 0.5f; x++) {
      t.massa += fmaxf(0, faixa[47 - y][x][1] - 50);
      if (faixa[47 - y][x][1] < 110) continue;
      t.esq = fminf(t.esq, x0 + x);
      t.dir = fmaxf(t.dir, x0 + x + 1);
      t.topo = fminf(t.topo, y);
      t.base = fmaxf(t.base, y + 1);
    }
  }
  assert(t.dir > t.esq && t.base > t.topo);
  t.massa /= (t.dir - t.esq) * (t.base - t.topo); // cobertura média das letras
  return t;
}

static void testarNomes(void) {
  enum { BRUNO = 1, CLARA };
  static unsigned char repouso[(FAIXA_BASE - FAIXA_TOPO) * SHOT_W * 4], visto[sizeof repouso];
  Tinta fim[2], bruno[2];
  // Primeiro os dois repousos, para saber de onde o nome sai e aonde chega.
  for (int volta = 0; volta <= 1; volta++) {
    origem(volta);
    avancar(1000);
    desenhar(0);
    PerfisGrade g = volta ? grade : fila;
    fim[volta] = tintaNome(g, CLARA, g.diametro);
    bruno[volta] = tintaNome(g, BRUNO, g.diametro);
  }
  float larguraFila = fim[0].dir - fim[0].esq, larguraGrade = fim[1].dir - fim[1].esq;
  assert(larguraFila > larguraGrade * 1.25f);
  for (int volta = 0; volta <= 1; volta++) {
    origem(volta);
    avancar(1000);
    desenhar(0);
    int x0 = px(coluna(volta ? grade : fila, BRUNO) - 116), bytes = (SHOT_W - x0) * (FAIXA_BASE - FAIXA_TOPO) * 4;
    amostrarFileira(x0, repouso);
    comando(volta ? SDLK_ESCAPE : SDLK_RETURN);
    desenhar(0);
    amostrarFileira(x0, visto);
    int pico = 0;
    for (int i = 0; i < bytes; i++) pico = (int)fmaxf(pico, abs((int)visto[i] - repouso[i]));
    printf("T11 primeiro quadro (%s): maior desvio por canal %d/255\n", volta ? "volta" : "ida", pico);
    assert(pico <= 2);
    if (reduzida) continue;
    int anterior = 0;
    const int roteiro[] = {0, 8, 17, 33, 50, 67, 83, 100, 133, 167, 217, 267, 300, 319, 320, 480};
    for (size_t i = 0; i < sizeof roteiro / sizeof roteiro[0]; i++) {
      avancar(roteiro[i] - anterior);
      anterior = roteiro[i];
      desenhar(0);
      float q = perfilsel_teste_movimento().progresso;
      PerfisGrade g = pose(q);
      Tinta t = tintaNome(g, CLARA, g.diametro), b = tintaNome(g, BRUNO, g.diametro);
      float largura = entre(larguraFila, larguraGrade, q);
      printf("T11 nome %s %3d ms: Clara %.0f px (%.1f), centro %+.1f, tinta %.1f; Bruno %+.1f\n", volta ? "volta" : "ida",
             roteiro[i], t.dir - t.esq, largura, (t.esq + t.dir) * 0.5f - coluna(g, CLARA), t.massa, b.esq - coluna(g, BRUNO));
      assert(fabsf(t.dir - t.esq - largura) <= 2.5f && fabsf((t.esq + t.dir) * 0.5f - coluna(g, CLARA)) <= 2);
      assert(fabsf(t.base - entre(fim[0].base, fim[1].base, q)) <= 2);
      // Bruno cede ao mesmo tempo o corpo e o espaço reservado ao selo de PIN.
      float esquerda = entre(bruno[0].esq - coluna(fila, BRUNO), bruno[1].esq - coluna(grade, BRUNO), q);
      assert(fabsf(b.esq - coluna(g, BRUNO) - esquerda) <= 2);
      // O traço não engrossa nem some: um salto de peso também é um salto.
      float tinta = entre(fim[0].massa, fim[1].massa, q);
      assert(fabsf(t.massa - tinta) <= tinta * 0.12f);
      if (marcos) {
        char nome[80];
        snprintf(nome, sizeof nome, "nomes-%s-%03d.png", volta ? "volta" : "ida", roteiro[i]);
        f07v_save(shot, saida, vidro, nome, alvo(!volta), roteiro[i]);
      }
    }
  }
}

// O modal do PIN mostra quatro anéis vermelhos de 18 px, vazios, em y=421.
static void conferirPontos(float x) {
  enum { PONTO = 18, ESPACO = PONTO + NV_SP_ITEMS };
  static unsigned char faixa[PONTO][240][4];
  glReadPixels(840, SHOT_H - 421 - PONTO, 240, PONTO, GL_RGBA, GL_UNSIGNED_BYTE, faixa);
  assert(glGetError() == GL_NO_ERROR);
  int n = 0, soma = 0;
  for (int y = 0; y < PONTO; y++) {
    for (int i = 0; i < 240; i++) {
      assert(faixa[y][i][1] < 150); // Nenhum ponto continua preenchido na resposta.
      if (faixa[y][i][0] > faixa[y][i][1] + 60) { soma += i; n++; }
    }
  }
  const float dentro = PONTO - 2 * NV_BORDER_FLOW00_FIELD;
  float area = 4 * (float)M_PI * 0.25f * (PONTO * PONTO - dentro * dentro);
  printf("T6 pontos: %d px vermelhos de %.0f, desvio %+.2f de %+.2f\n", n, area, (float)soma / n + 0.5f - 120, x);
  assert(n >= area * 0.9f && n <= area * 1.25f);
  assert(fabsf((float)soma / n + 0.5f - 120 - x) < 1.5f);
  for (int i = 0; i < 4; i++) {
    // Os quatro anéis andam juntos, cada um com o miolo vazio.
    int meio = px(120 + x + (i - 1.5f) * ESPACO);
    unsigned char *c = faixa[PONTO / 2][meio];
    assert(c[0] < c[1] + 60);
  }
}

static void pinNegado(void) {
  preparar();
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  avancar(600);
  foco(1, 2, 4, 0);
  for (int i = 0; i < 4; i++) tecla(SDLK_RETURN);
  foco(1, 2, -1, 4);
  desenhar(1);
  perfilsel_lote4_teste_pin(-1);
  passo(0);
  foco(1, 2, 4, 0);
}

static void erroPin(void) {
  pinNegado();
  int anterior = 0;
  const int roteiro[] = {0, 30, 60, 90, 120, 160, 240, 320, 400};
  for (size_t i = 0; i < sizeof roteiro / sizeof roteiro[0]; i++) {
    int ms = roteiro[i];
    avancar(ms - anterior);
    anterior = ms;
    float x = reduzida ? 0 : sinf(ms * .05f) * 18 * (1 - ms / 400.f);
    PerfilSelTesteMovimento pose = perfilsel_teste_movimento();
    assert(pose.primeiroPonto == 0 && fabsf(pose.pinX - x) < .01f);
    assert(fabsf(pose.pinErro - fminf(1, ms / 120.f)) < .001f);
    foco(1, 2, 4, 0);
    desenhar(0);
    conferirPontos(x);
    if (ms <= 120 || ms == 400) prova("t6", ms, "pin:tecla-5");
  }
  for (int i = 0; i < 4; i++) tecla(SDLK_RETURN);
  perfilsel_lote4_teste_pin(-1);
  passo(0);
  avancar(30);
  comando(SDLK_RETURN);
  foco(1, 2, 4, 1);
  PerfilSelTesteMovimento pose = perfilsel_teste_movimento();
  assert(pose.primeiroPonto == 1 && pose.pinX == 0 && pose.pinErro == 0);
}

static void video(void) {
  char slug[96];
  snprintf(slug, sizeof slug, "t11-%s-%s", vidro ? "vidro" : "solido", reduzida ? "reduzido" : "normal");
  origem(0);
  // As quatro sequências do t03-v2. O vídeo amostra em 60 Hz, por isso um
  // evento de 30 ms ocupa 2 quadros e o de 120 ms ocupa 7. Os asserts dos
  // ciclos acima também exercitam esses instantes sem arredondamento.
  int cancelamento = reduzida ? 86 : 91;
  int ultimo = 0;
  for (int q = 0; q <= 192; q++) {
    int ms = (q * 1000 + 30) / 60;
    avancar(ms - ultimo);
    ultimo = ms;
    const char *input = "";
    if (q == 12 || q == 84 || q == 114 || q == 149) {
      comando(SDLK_RETURN);
      input = "OK";
    }
    if (q == 54 || q == cancelamento || q == 147) {
      comando(SDLK_ESCAPE);
      input = "Back";
    }
    quadros(0, 1);
    int aberto = reduzida ? ((q >= 16 && q < 58) || (q >= 118 && q < 151) || q >= 156)
                          : ((q >= 12 && q < 54) || (q >= 84 && q < cancelamento) ||
                             (q >= 114 && q < 147) || q >= 149);
    f07v_video(shot, saida, slug, ms, input, alvo(aberto));
  }
  f07v_video_end();

  snprintf(slug, sizeof slug, "t6-%s-%s", vidro ? "vidro" : "solido", reduzida ? "reduzido" : "normal");
  pinNegado();
  ultimo = 0;
  for (int q = 0; q <= 36; q++) {
    int ms = (q * 1000 + 30) / 60;
    avancar(ms - ultimo);
    ultimo = ms;
    if (q == 30) comando(SDLK_RETURN);
    foco(1, 2, 4, q >= 30);
    quadros(0, 1);
    f07v_video(shot, saida, slug, ms, q == 0 ? "PIN incorreto" : q == 30 ? "OK" : "", "pin:tecla-5");
  }
  f07v_video_end();
}

int main(int argc, char **argv) {
  assert(argc == 2 && argv[1][0] == '/');
  saida = argv[1];
  marcos = getenv("NV_F07_MARCOS") && *getenv("NV_F07_MARCOS");
  shot = f07v_start("fluxo07-gestao");
  char pasta[4096];
  const char *arte = getenv("NV_F07_ARTE");
  assert(arte && snprintf(pasta, sizeof pasta, "%s/f01", arte) < (int)sizeof pasta);
  assert(!setenv("NV_F07_ARTE", pasta, 1));
  catalogo();
  lista();
  geometria();
  fluxo07_aguardar_texturas("mural");
  perfis_definir_ativo(4);
  assert(prog_gravar_local("tt0000003", 3, 4, 120, 600, 1));
  perfis_definir_ativo(1);
  assert(prog_gravar_local("tt0000001", 2, 5, 1320, 2700, 1));
  for (vidro = 1; vidro >= 0; vidro--) {
    for (reduzida = 0; reduzida <= 1; reduzida++) {
      f07v_mode(vidro, "en", reduzida);
      ciclo(0);
      ciclo(1);
      reverter();
      voltarEReabrir();
      testarEntrada();
      testarPonteiro();
      testarFoto();
      testarNomes();
      erroPin();
      printf("T11 R11.1–4 e T6 OK vidro=%d reduzida=%d\n", vidro, reduzida);
    }
  }
  if (getenv("NV_F07_VIDEO") && *getenv("NV_F07_VIDEO")) {
    for (vidro = 1; vidro >= 0; vidro--) {
      for (reduzida = 0; reduzida <= 1; reduzida++) {
        f07v_mode(vidro, "en", reduzida);
        video();
      }
    }
  }
  f07v_end(shot);
  return 0;
}
