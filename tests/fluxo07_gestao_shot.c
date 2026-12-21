// T11 de G-01 a G-08 (t03-v2, R11.1 a R11.4) e T6 sobre o PIN de G-03.
// NV_F07_VIDEO=1 grava os ciclos a 60 Hz com entrada e foco no TSV.
// NV_F07_MARCOS=1 grava também as amostras em torno das trocas de foco.
#include "fluxo07_visual.h"
#include "f07_motion.h"
#include <math.h>

#define main fluxo07_lote4_main
#include "fluxo07_lote4_shot.c"
#undef main

static int reduzida, marcos;
static const char *const gerenciar = "perfil:gerenciar", *const ana = "gerenciar:ana";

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
static float centroAna(void) {
  unsigned char linha[700][4];
  glReadPixels(0, SHOT_H - 469, 700, 1, GL_RGBA, GL_UNSIGNED_BYTE, linha);
  assert(glGetError() == GL_NO_ERROR);
  int esq = -1, dir = -1;
  for (int x = 0; x < 700; x++) {
    if (linha[x][2] > linha[x][0] + 35 && linha[x][2] > linha[x][1] + 35) {
      if (esq < 0) esq = x;
      dir = x;
    }
  }
  assert(esq >= 0 && dir - esq > 175);
  return (esq + dir + 1) * 0.5f;
}

static void conferirFoco(float progresso) {
  // Em M não pode haver dois focos nem um aro translúcido.
  unsigned char aro[12][4], botao[4];
  int x = (int)lroundf(408 + 138 * progresso);
  glReadPixels(x - 112, SHOT_H - 469, 12, 1, GL_RGBA, GL_UNSIGNED_BYTE, aro);
  glReadPixels(846, SHOT_H - 885, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, botao);
  assert(glGetError() == GL_NO_ERROR);
  int branco = 0;
  for (int i = 0; i < 12; i++)
    branco |= aro[i][0] > 220 && aro[i][1] > 220 && aro[i][2] > 220;
  int acento = botao[0] > 145 && botao[2] > 125;
  assert(branco == perfisedit_aberto() && acento == !branco);
}

// O pivô do lápis de Bruno nas poses intermediárias de ida e volta.
static void conferirLapis(float progresso) {
  unsigned char pixels[48][48][4];
  int x = (int)lroundf(728 + 138 * progresso);
  glReadPixels(x - 24, SHOT_H - 388 - 24, 48, 48, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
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
    assert(fabsf(centroAna() - 408) <= 2);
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
      assert(fabsf(centroAna() - (408 + 138 * progresso)) <= 2);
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
    int x = adicionar ? 1512 : 408;
    int n = ponteiro_teste_lista(&alvos), i = ponteiro_teste_hit(x, 468);
    assert(i >= 0 && i < n && alvos[i].ativar && alvos[i].a == (adicionar ? 4 : 0));
    mouse(SDL_MOUSEBUTTONDOWN, x, 468);
    comando(SDLK_RETURN);
    mouse(SDL_MOUSEMOTION, x, 468);
    mouse(SDL_MOUSEBUTTONUP, x, 468);
    assert(!perfilsel_concluido() && perfilsel_teste_movimento().ativa);
    alvo(!reduzida);
    avancar(60);
    alvo(1);
    comando(SDLK_ESCAPE);
    avancar(120);
    alvo(0);
  }
  for (int fila = 0; reduzida && fila < 2; fila++) {
    origem(1);
    ponteiro_desenhar();
    int n = ponteiro_teste_lista(&alvos);
    int bruno = ponteiro_teste_hit(822, 468);
    assert(bruno >= 0 && bruno < n && alvos[bruno].ativar && alvos[bruno].b == 2);

    // DOWN e UP leem a última lista publicada, mesmo com o Back entre eles.
    mouse(SDL_MOUSEBUTTONDOWN, 822, 468);
    comando(SDLK_ESCAPE);
    mouse(SDL_MOUSEBUTTONUP, 822, 468);
    alvo(1);
    const int instantes[] = {0, 30, 59};
    for (size_t i = 0; i < sizeof instantes / sizeof instantes[0]; i++) {
      int ms = instantes[i];
      if (i) avancar(ms - instantes[i - 1]);
      if (fila && ms == 30) comando(SDLK_RETURN);
      desenhar(0);
      conferirFoco(1);
      ponteiro_desenhar();
      // O aro da Ana continua na tela. Só o anteparo absorve o clique.
      assert(ponteiro_teste_lista(&alvos) == 1 && !alvos[0].focar && !alvos[0].ativar);
      mouse(SDL_MOUSEMOTION, 822, 468);
      mouse(SDL_MOUSEBUTTONDOWN, 822, 468);
      mouse(SDL_MOUSEBUTTONUP, 822, 468);
      alvo(1);
      assert(perfilsel_teste_movimento().naFila == (fila && ms >= 30));
    }

    avancar(1);
    alvo(0);
    desenhar(0);
    conferirFoco(0);
    ponteiro_desenhar();
    assert(ponteiro_teste_lista(&alvos) == 2 && ponteiro_teste_hit(960, 884) == 1);
    assert(alvos[1].ativar && perfilsel_teste_movimento().naFila == fila);
    if (fila) avancar(17); // OK em M+1
    else {
      mouse(SDL_MOUSEBUTTONDOWN, 960, 884);
      mouse(SDL_MOUSEBUTTONUP, 960, 884);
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
    assert(ponteiro_teste_lista(&alvos) == 2 && ponteiro_teste_hit(546, 468) == 1);
    mouse(SDL_MOUSEBUTTONDOWN, 546, 468);
    mouse(SDL_MOUSEBUTTONUP, 546, 468);
    editor(1, 0);
  }
  ponteiro_ocultar();
  ponteiro_teste_toque(0);
}

enum { LADO_FOTO = 24, BYTES_FOTO = LADO_FOTO * LADO_FOTO * 4 };
static void amostrarFoto(int cx, unsigned char *rgb) {
  glReadPixels(cx - LADO_FOTO / 2, SHOT_H - 468 - LADO_FOTO / 2, LADO_FOTO, LADO_FOTO,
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

static void testarFoto(void) {
  unsigned char origemFoto[BYTES_FOTO], visto[BYTES_FOTO];
  origem(0);
  // Estabilizar inclusive o último subpixel da entrada de G-01 antes de
  // comparar o recorte com T11, que usa a opacidade exata de repouso.
  avancar(1000);
  desenhar(0);
  ContaPerfil *clara = (ContaPerfil *)perfis_item(2);
  assert(clara && !clara->avatarUrl[0]);
  amostrarFoto(960, visto);
  // Uma imagem sintética local já carregada pelo mural. Nenhuma URL externa.
  const char *caminho = cat_item(0)->poster;
  assert(*caminho == '/' && tex_aspecto(caminho) > 0);
  assert(snprintf(clara->avatarUrl, sizeof clara->avatarUrl, "%s", caminho) < (int)sizeof clara->avatarUrl);
  desenhar(0);
  amostrarFoto(960, origemFoto);
  assert(memcmp(origemFoto, visto, BYTES_FOTO) != 0);
  comando(SDLK_RETURN);
  if (reduzida) avancar(120);
  else {
    desenhar(0);
    amostrarFoto(960, visto);
    conferirFoto(origemFoto, visto);
    avancar(320);
  }
  alvo(1);
  desenhar(0);
  amostrarFoto(1098, visto);
  conferirFoto(origemFoto, visto);

  // Uma URL ainda sem textura volta à inicial sem iniciar outro pedido.
  assert(snprintf(clara->avatarUrl, sizeof clara->avatarUrl, "%s/ausente.png", saida) < (int)sizeof clara->avatarUrl);
  unsigned faltas = tex_n_falta;
  desenhar(0);
  amostrarFoto(1098, visto);
  assert(tex_n_falta == faltas && memcmp(origemFoto, visto, BYTES_FOTO) != 0);
  snprintf(clara->avatarUrl, sizeof clara->avatarUrl, "%s", caminho);
  comando(SDLK_ESCAPE);
  avancar(320);
  alvo(0);
  desenhar(0);
  amostrarFoto(960, visto);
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

static void conferirPontos(float x) {
  unsigned char centro[240][4], fundo[240][4];
  glReadPixels(840, SHOT_H - 446, 240, 1, GL_RGBA, GL_UNSIGNED_BYTE, centro);
  glReadPixels(840, SHOT_H - 420, 240, 1, GL_RGBA, GL_UNSIGNED_BYTE, fundo);
  assert(glGetError() == GL_NO_ERROR);
  int n = 0, soma = 0;
  for (int i = 0; i < 240; i++) {
    assert(centro[i][1] < 150); // Nenhum ponto continua preenchido na resposta.
    if (centro[i][1] > fundo[i][1] + 22) { soma += i; n++; }
  }
  assert(n >= 80 && n <= 96);
  assert(fabsf((float)soma / n + 0.5f - 120 - x) < 1.5f);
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
