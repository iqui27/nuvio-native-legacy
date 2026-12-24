// T-03, T7 e contratos T1/T2/T3. Telas e eventos reais de Jornadas. A segunda unidade de
// fluxo07_lote2_shot.c (-DF07_CACA) fornece o catálogo sintético offline.
#include <time.h>
time_t f07_busca_time(time_t *destino);
#define time f07_busca_time
#define main f07_lote2_main
#include "fluxo07_lote2_shot.c"
#undef main
#undef time
#include "fluxo07_visual.h"

static const char *saida;
static Fluxo00Shot tela;
static int videos, marcos, total;
static Uint32 agoraJ;
static int capturas, passadas;

static void quadro(const char *cena) {
  int prontos = 0;
  for (int n = 0; n < 150 && prontos < 2; n++) {
    f07v_begin(tela, agoraJ);
    conquistas_desenhar(agoraJ);
    capturas += gfx_modal_blur_capturas;
    passadas += gfx_modal_blur_passadas;
    if (gfx_modal_blur_capturas) {
      assert(ajustes_vidro() && gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
      assert(gfx_modal_blur_capturas == 1 && gfx_modal_blur_passadas == 2);
    }
    prontos = f07v_ready(cena) ? prontos + 1 : 0;
  }
  assert(prontos == 2);
}

// Os tempos do JSON estão em décimos de ms, inclusive M−1 e M+1.
static void avancar(int dt10) {
  assert(dt10 >= 0);
  while (dt10 > 0) {
    int passo = dt10 > 1000 ? 1000 : dt10;
    agoraJ += (passo + 5) / 10;
    conquistas_atualizar(passo / 10000.f, agoraJ);
    dt10 -= passo;
  }
}

static void hub(int vidro, int reduzido) {
  assert(ajustes_vidro() == vidro && ajustes_animacoes_reduzidas() == reduzido);
  cenaJ = 1;
  conquistas_teste_esquecer();
  j_preparar_cacas(cenaJ);
  conquistas_abrir_jornadas(-1);
  assert(nSug == 3 && foco == B_JOR_VER && view == V_HUB && hubSub == HUB_JORNADAS);
  avancar(10000);
  assert(!strcmp(conquistas_foco_chave(), "jornada:saga:119/proximo"));
  CacaInfo info;
  assert(caca_info(jorIdx, &info) && info.alvo == 119 && info.vistos == 1 && info.total == 3);
}

// O perfil de J-06 tem tres filmografias no historico, alem de Denis
// na jornada ativa. Conserva os sete ganhos entre trinta do Hub de origem.
static void historico_t7(void) {
  CqEstado antes, depois = {0};
  cqd_carregar(&antes);
  for (int i = 0; i < antes.n; ++i) {
    const CqEntrada *e = &antes.e[i];
    if (!strcmp(e->chave, "trilha:friends") || !strcmp(e->chave, "trilha:complete") ||
        !strcmp(e->chave, "trilha:lista")) continue;
    depois.e[depois.n++] = *e;
  }
  const struct { long tmdb; const char *nome; int vistos, total; } filmes[] = {
      {J_GRETA, "Greta Gerwig", 2, 4}, {1896368, "Celine Song", 1, 1}, {291263, "Jordan Peele", 1, 3}};
  for (int i = 0; i < J_COUNT(filmes); ++i) {
    char chave[CQ_CHAVE_MAX + 1];
    caca_chave(CACA_DIRECAO, filmes[i].tmdb, NULL, chave, sizeof chave);
    int vistos = filmes[i].vistos, total = filmes[i].total;
    assert(cqregra_registrar(&depois, chave, CQ_FAM_DIRETOR, filmes[i].nome,
                             cqregra_nivel(vistos, total, 0), vistos, total, 1795700000L - i) >= 0);
  }
  cqregra_marcar_avisados(&depois);
  assert(depois.n == 30 && cqd_gravar(&depois));
}

static void conferir_legendas_t7(void) {
  static const char *legendas[] = {"Director · 4 films · 2 watched", "Director · 1 film · 1 watched",
      "Director · 11 films · 6 watched · journey in progress", "Director · 3 films · 1 watched"};
  assert(nPessoas == J_COUNT(legendas) && contar(A_GANHAS) == 7 && st.n == 30);
  char sub[320];
  for (int i = 0; i < nPessoas; ++i)
    assert(!strcmp(legenda_pessoa(&resultados[i], sub, sizeof sub), legendas[i]));
  SpotPessoa outra = {.tmdb = 999998, .conhecido = "Dune"};
  assert(!strcmp(legenda_pessoa(&outra, sub, sizeof sub), outra.conhecido));
}

static void origem_t7(int roteiro, int vidro, int reduzido) {
  hub(vidro, reduzido);
  j_tecla(SDLK_UP);
  j_tecla(SDLK_RIGHT);
  assert(!strcmp(conquistas_foco_chave(), "acao:cacar"));
  if (roteiro == 2) {
    j_tecla(SDLK_RETURN);
    avancar(3200);
    assert(conquistas_editando_pessoa() && !consulta[0]);
    SDL_Event ev = {.type = SDL_TEXTINPUT};
    snprintf(ev.text.text, sizeof ev.text.text, "gre");
    conquistas_evento(&ev);
    avancar(167);
    assert(nPessoas == 4 && !strcmp(consulta, "gre"));
    conferir_legendas_t7();
    for (int i = 0; i < 7; i++) j_tecla(SDLK_RIGHT);
    assert(!strcmp(conquistas_foco_chave(), "pessoa:45400"));
  }
  avancar(6000);
  quadro("origem-t7");
}

static void retorno_pessoa(int vidro, int red) {
  origem_t7(2, vidro, red);
  int n = caca_n();
  j_tecla(SDLK_RETURN);
  assert(view == V_BUSCA && escolhida.tmdb == J_GRETA && foco == B_PAPEL_DIR);
  SDL_Event repetir = {.type = SDL_KEYDOWN};
  repetir.key.keysym.sym = SDLK_RETURN;
  repetir.key.repeat = 1;
  conquistas_evento(&repetir);
  assert(caca_n() == n && escolhida.tmdb == J_GRETA && !cheia);
  j_tecla(SDLK_ESCAPE);
  assert(view == V_BUSCA && !escolhida.tmdb && !strcmp(consulta, "gre") && nPessoas == 4);
  assert(!strcmp(conquistas_foco_chave(), "pessoa:45400"));

  // Confirmado o papel, a jornada ja iniciada abre sem duplicacao.
  origem_t7(2, vidro, red);
  j_tecla(SDLK_DOWN);
  j_tecla(SDLK_DOWN);
  assert(!strcmp(conquistas_foco_chave(), "pessoa:137427"));
  j_tecla(SDLK_RETURN);
  assert(escolhida.tmdb == J_DENIS && foco == B_PAPEL_DIR);
  j_tecla(SDLK_RETURN);
  assert(view == V_JDET && caca_n() == n && jorIdx == 1 && !escolhida.tmdb);
  assert(!strcmp(conquistas_foco_chave(), "jornada:dir:137427/filme:335984"));
  j_tecla(SDLK_ESCAPE);
  assert(view == V_HUB && foco == B_JOR_CACAR && !pediuTitulo);
  j_tecla(SDLK_RETURN);
  avancar(3200);
  assert(view == V_BUSCA && !consulta[0] && !nPessoas && foco == B_TECLA0);
}

// Folha de papel da pessoa: grade 2 x 2, sem dar a volta. NV_F07_PAPEL=1 grava so ela.
static void folha_papel(int vidro) {
  static const struct { int tecla, foco; } passos[] = {
      {SDLK_UP, B_PAPEL_DIR},   {SDLK_LEFT, B_PAPEL_DIR},  {SDLK_RIGHT, B_PAPEL_ATOR}, {SDLK_RIGHT, B_PAPEL_ATOR},
      {SDLK_DOWN, B_PAPEL_FOT}, {SDLK_DOWN, B_PAPEL_FOT},  {SDLK_LEFT, B_PAPEL_MUS},   {SDLK_UP, B_PAPEL_DIR},
      {SDLK_DOWN, B_PAPEL_MUS}};
  origem_t7(2, vidro, 0);
  j_tecla(SDLK_RETURN);
  for (int i = 0; i < J_COUNT(passos); i++) {
    j_tecla(passos[i].tecla);
    assert(foco == passos[i].foco && escolhida.tmdb == J_GRETA);
  }
  avancar(6000);
  quadro("papel");
  f07v_save(tela, saida, vidro, "papel.png", "papel", 0);
}

static const char *pose_t7(int roteiro, int vidro, int reduzido, int t) {
  if (!vidro) return roteiro == 1 && !reduzido && t == 2000 ? "isUEt" : NULL;
  if (roteiro == 2 && !reduzido)
    return t == 600 ? "e4Fpmq" : t == 1200 ? "NpXmu" : t == 2000 ? "dikJE" : NULL;
  if (roteiro != 1) return NULL;
  if (reduzido) return t == 300 ? "CvL8Y" : t == 600 ? "yfFUG" : t == 900 ? "UOfWS" : NULL;
  return t == 0 ? "k4Ccn6" : t == 600 ? "xGwIN" : t == 1200 ? "saKX7"
                         : t == 2000 ? "GdXwH" : t == 3200 ? "T5dDaF" : NULL;
}

// Testa o alvo efetivamente desenhado. Também lê um pixel dentro da cápsula
// ou tecla (longe do glifo) para detectar o foco esmaecido junto com a página.
static void foco_t7(const char *esperada, int lerPixel) {
  int ids[MAX_ITENS], achou = 0;
  GfxRect rs[MAX_ITENS], r = {0};
  assert(conquistas_aberto() && !strcmp(conquistas_foco_chave(), esperada));
  int busca = strcmp(esperada, "acao:cacar") != 0;
  assert(conquistas_vista() == (busca ? V_BUSCA : V_HUB));
  assert(conquistas_editando_pessoa() == busca);
  int n = conquistas_teste_itens(ids, rs, MAX_ITENS);
  for (int i = 0; i < n; i++) {
    if (ids[i] != conquistas_foco()) {
      assert(qf(ids[i]) < .001f);
      continue;
    }
    assert(qf(ids[i]) > .999f);
    r = rs[i];
    achou++;
  }
  assert(achou == 1 && r.w > 0 && r.h > 0 && r.x >= 0 && r.y >= 0);
  assert(r.x + r.w <= SHOT_W && r.y + r.h <= SHOT_H);
  if (foco == B_JOR_CACAR) {
    assert(r.w == 223 && r.h == 56 && r.y == 132);
    assert(fabsf(r.x - (1252 + t7_pose().x)) < .01f);
  } else if (foco == B_TECLA0 || foco == B_TECLA0 + 1) {
    assert(r.w == 78 && r.h == 78 && r.y == 232);
    assert(fabsf(r.x - (96 + 88 * (foco - B_TECLA0) + t7_pose().x)) < .01f);
  }
  if (lerPixel && foco < B_PESSOA0) {
    unsigned char p[4];
    float rgb[3];
    ajustes_acento_tinta(rgb, rgb + 1, rgb + 2);
    glBindFramebuffer(GL_FRAMEBUFFER, tela.fbo);
    glReadPixels((int)r.x + 14, SHOT_H - 1 - (int)(r.y + r.h / 2), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    assert(glGetError() == GL_NO_ERROR);
    for (int i = 0; i < 3; i++) assert(fabsf(p[i] - 255 * rgb[i]) <= 2);
  }
}

static void entrada_t7(int roteiro) {
  if (roteiro == 6) {
    SDL_Event ev = {.type = SDL_KEYDOWN};
    ev.key.keysym.sym = SDLK_RETURN;
    ev.key.repeat = 1;
    conquistas_evento(&ev);
    assert(!t7Fila);
  } else if (roteiro == 5) {
    j_tecla(SDLK_RIGHT);
    assert(t7Fila == SDLK_RIGHT);
  } else {
    T7Pose antes = t7_pose();
    j_tecla(SDLK_ESCAPE);
    assert(fabsf(t7_pose().alfa - antes.alfa) < .001f && fabsf(t7_pose().x - antes.x) < .01f);
    assert(t7Revertendo == (roteiro == 3));
  }
}

static void roteiro_t7(int roteiro, int vidro, int reduzido, int video) {
  const int m = reduzido ? 600 : 1200;
  const int volta = reduzido ? 1200 : 3179;
  const int evento = roteiro == 4 ? (reduzido ? 900 : 2000) : roteiro == 6 ? m * 2 / 3 : m / 2;
  const int fim = roteiro == 3 ? m : (roteiro == 4 ? volta : m) + (reduzido ? 600 : 2000);
  const int provas[] = {0, m / 2, roteiro == 6 ? evento : 0, m - 167, m, m + 167,
                        roteiro == 5 ? m + 334 : 0, roteiro == 5 ? 0 : reduzido ? 900 : 2000,
                        roteiro == 4 ? volta - 167 : 0, roteiro == 4 ? volta : 0,
                        roteiro == 4 ? volta + 167 : 0, fim};
  char slug[96];
  snprintf(slug, sizeof slug, "r7-%d-%s-%s", roteiro, reduzido ? "reduzido" : "normal",
           vidro ? "vidro" : "solido");
  origem_t7(roteiro, vidro, reduzido);
  capturas = passadas = 0;
  j_tecla(roteiro == 2 ? SDLK_ESCAPE : SDLK_RETURN);
  assert(t7Dip.ativo && !t7Dip.passou && t7Dip.m == m / 10);
  int ant = 0;
  for (int i = 0; video || i < J_COUNT(provas); i++) {
    int t = video ? 10 * ((i * 1000 + 30) / 60) : provas[i];
    if (!video && ((i && !t) || t > fim || (i && ant == t))) continue;
    const char *input = i ? "" : roteiro == 2 ? "Back" : "OK";
    if (roteiro >= 3 && ant < evento && evento <= t) {
      avancar(evento - ant);
      entrada_t7(roteiro);
      ant = evento;
      input = roteiro == 6 ? "OK repeat" : roteiro == 5 ? "Right" : "Back";
    }
    avancar(t - ant);
    ant = t;
    const char *alvo = "acao:cacar";
    if (roteiro == 2) {
      if (t < m) alvo = "pessoa:45400";
    } else if (t >= m && roteiro != 3 && (roteiro != 4 || t < volta)) {
      alvo = roteiro == 5 && (video ? i > (m * 60 + 9999) / 10000 : t >= m + 167)
               ? "busca:tecla:b" : "busca:tecla:a";
      assert(!consulta[0] && !nPessoas);
    }
    if (!video) {
      assert(t7Dip.ativo == (t < fim));
      T7Pose pose = t7_pose();
      assert(pose.alfa >= 0 && pose.alfa <= 1 && fabsf(pose.x) <= 24);
      if (reduzido) assert(pose.x == 0);
      if (t == m / 2) assert(fabsf(pose.alfa - (reduzido ? .5f : .6752f)) < .002f);
      if ((t == m && roteiro != 3) || (roteiro == 4 && t == volta)) {
        assert(pose.alfa < .002f);
        assert(fabsf(pose.x - (reduzido ? 0 : view == V_BUSCA ? 24 : -24)) < .1f);
      }
      if (t >= fim) assert(pose.alfa == 1 && pose.x == 0);
      printf("T7\t%s\t%.1f\t%s\t%s\talpha=%.5f\tx=%.3f\n", slug, t / 10., input,
             conquistas_foco_chave(), pose.alfa, pose.x);
    }
    const char *spec = video ? NULL : pose_t7(roteiro, vidro, reduzido, t);
    if (video || marcos || spec) quadro(slug);
    foco_t7(alvo, video || marcos || spec);
    assert(!capturas && !passadas);
    assert(ajustes_vidro() == vidro && ajustes_animacoes_reduzidas() == reduzido);
    if (video) {
      f07v_video(tela, saida, slug, t / 10, input, conquistas_foco_chave());
      if (t >= fim) break;
    } else if (spec || marcos) {
      char arquivo[128];
      if (spec) {
        snprintf(arquivo, sizeof arquivo, "motion-%s.png", spec);
        total++;
      } else {
        snprintf(arquivo, sizeof arquivo, "marco-%s-%.1f.png", slug, t / 10.);
      }
      f07v_save(tela, saida, vidro, arquivo, conquistas_foco_chave(), (t + 5) / 10);
    }
  }
  if (video) f07v_video_end();
  assert(!t7Dip.ativo && jorIdx == 0);
}

enum { FOLHA, SEG, HEROI, CARTAO };
static const struct {
  const char *slug, *origem, *destino;
  int abre, fecha;
} contratos[] = {
  {"t1-nova-trilha", "acao:nova-trilha", "trilha:oscar-filme-internacional", 320, 180},
  {"t2-jornadas", "hub:jornadas", "hub:conquistas", 320, 320},
  {"t3-heroi", "jornada:saga:119/detalhes", "jornada:saga:119/filme:121", 500, 500},
  {"t3-cartao", "conq:emblema:diretores/dir:137427", "conq:emblema:diretores/dir:137427/ir", 500, 500}
};

static void unico(const char *chave) {
  if (strcmp(chave, conquistas_foco_chave()))
    fprintf(stderr, "foco esperado=%s obtido=%s id=%d\n", chave, conquistas_foco_chave(), foco);
  assert(!strcmp(chave, conquistas_foco_chave()) && qf(foco) > .999999f);
  Item itens[MAX_ITENS];
  int n = montar(itens), alvos = 0;
  for (int i = 0; i < n; i++) {
    if (itens[i].id == foco) alvos++;
    else assert(qf(itens[i].id) < .000001f);
  }
  assert(alvos == 1);
}

static void preparar(int c, int vidro, int red) {
  if (c == CARTAO) {
    cenaJ = 7;
    j_abrir();
    assert(topo > 0);
  } else {
    hub(vidro, red);
    if (c != HEROI) j_tecla(SDLK_UP);
    if (c == SEG) {
      assert(foco == T_HUB_CONQ && hubSub == HUB_JORNADAS);
      j_tecla(SDLK_LEFT);
    } else {
      j_tecla(SDLK_RIGHT);
      j_tecla(SDLK_RIGHT);
    }
  }
  avancar(10000);
  unico(contratos[c].origem);
}

static void entrada_detalhe(int c, int vidro, int red) {
  preparar(c, vidro, red);
  j_tecla(SDLK_RETURN);
  j_tecla(SDLK_RETURN);
  avancar(850);
  j_tecla(SDLK_RETURN);
  pt_ativar(foco, versaoAlvos);
  assert(!pediuTitulo && t3_descarta_ok());
  unico(contratos[c].destino);
  j_tecla(SDLK_LEFT);
  j_tecla(SDLK_RIGHT);
  avancar(350);
  assert(red ? !t3.fila : t3.fila == SDLK_RIGHT);
  assert(!strcmp(conquistas_foco_chave(), contratos[c].destino));
  avancar(10);
  assert(!t3.fila);
  if (!red && c == HEROI) {
    assert(!strcmp(conquistas_foco_chave(), "jornada:saga:119/filme:122"));
    SDL_Event repetir = {.type = SDL_KEYDOWN};
    repetir.key.keysym.sym = SDLK_LEFT;
    repetir.key.repeat = 1;
    conquistas_evento(&repetir);
    assert(!strcmp(conquistas_foco_chave(), contratos[c].destino));
  }
  avancar(1780);
  j_tecla(SDLK_RETURN);  // 299 ms
  assert(!pediuTitulo && t3_descarta_ok());
  assert(!strcmp(conquistas_foco_chave(), contratos[c].destino));
  avancar(10);
  assert(!t3_descarta_ok() && !pediuTitulo);
  j_tecla(SDLK_RETURN);  // 300 ms, exatamente uma acao
  if (c == HEROI) {
    CacaFilme filme;
    assert(conquistas_pediu_titulo(NULL, 0, &filme) && filme.tmdb == 121);
    assert(!conquistas_pediu_titulo(NULL, 0, NULL));
  } else
    assert(view == V_JDET && jorIdx == 1 && !pediuTitulo);

  preparar(c, vidro, red);
  j_tecla(SDLK_RETURN);
  avancar(850);
  j_tecla(SDLK_RIGHT);
  j_tecla(SDLK_ESCAPE);
  assert(!t3.fila && t3.movimento.dir == -1 && !pediuTitulo);
  unico(contratos[c].origem);
  j_tecla(SDLK_RETURN);
  avancar(5000);
  assert(!t3.fila && !pediuTitulo);
  unico(contratos[c].destino);
}

static void conferir(int c, int volta, int red, int ms) {
  unico(volta ? contratos[c].origem : contratos[c].destino);
  int dur = red ? 120 : volta ? contratos[c].fecha : contratos[c].abre;
  float p = fminf(1, (float)ms / dur);
  if (c == FOLHA) {
    float v = red ? p : volta ? f07_curva_saida(p) : f07_curva_expo(p);
    assert(modalNova == !volta);
    assert(fabsf(t1Nova.v - (volta ? 1 - v : v)) < .002f);
    assert(fabsf(t1_escala() - (red ? 1 : .96f + .04f * t1Nova.v)) < .0001f);
  } else if (c == SEG) {
    float v = red ? 1 : f07_curva_expo(p);
    assert(hubSub == (volta ? HUB_JORNADAS : HUB_CONQUISTAS));
    assert(fabsf(t2Seg.atual - (volta ? 1 - v : v)) < .002f);
    assert(fabsf(t2_alfa() - (red ? p : f07_jan(ms, 60, 220))) < .002f);
    assert(fabsf(t2_dx(hubSub) - (volta ? -24 : 24) * (1 - v)) < .1f);
  } else {
    int detalhe = c == HEROI ? V_JDET : V_DET;
    assert(view == (volta ? V_HUB : detalhe));
    float v = red ? p : f07_curva_B(p);
    float g = volta ? 1 - v : v;
    assert(fabsf(detP - g) < .002f);
    float u = red ? g : f07_jan(500 * f07_curva_B_inv(g), 120, 280);
    assert(fabsf(f07_morph_conteudo(&t3.movimento) - u) < .002f);
    if (!red && t3.detalhe) {
      GfxRect r = t3_cristal();
      float x = c == HEROI ? 152 : 96, y = c == HEROI ? 284 : 500;
      float w = c == HEROI ? 168 : 112;
      assert(fabsf(r.x - (x + detP * ((c == HEROI ? 96 : 212) - x))) < .01f);
      assert(fabsf(r.y - (y + detP * ((c == HEROI ? 56 : 244) - y))) < .01f);
      assert(fabsf(r.w - (w + detP * ((c == HEROI ? 128 : 324) - w))) < .01f);
      assert(t3.origem.w == (c == HEROI ? 1728 : 438));
      assert(t3.origem.h == (c == HEROI ? 420 : 252));
    }
  }
}

// Ida e volta estaveis, com o mesmo relogio para os marcos e o filme a 60 Hz.
static void contrato(int c, int vidro, int red, int video) {
  const int tempos[] = {0, 60, 120, 160, 180, 200, 220, 280, 320, 500, 600};
  char slug[96], arquivo[128];
  snprintf(slug, sizeof slug, "%s-%s-%s", contratos[c].slug,
           red ? "reduzido" : "normal", vidro ? "vidro" : "solido");
  preparar(c, vidro, red);
  quadro(slug);
  gfx_modal_blur_invalidar(); // origem fria conhecida, depois so o cache durante a cena
  capturas = passadas = 0;
  int ant = 0;
  for (int volta = 0; volta < 2; volta++) {
    int limite = red ? 150 : volta ? contratos[c].fecha : 600;
    for (int i = 0; video || i < J_COUNT(tempos); i++) {
      int ms = video ? (i * 1000 + 30) / 60 : tempos[i];
      if (!video && ms > limite) ms = limite;
      int t = ms + (volta ? (red ? 150 : 600) : 0);
      avancar(10 * (t - ant));
      ant = t;
      const char *input = "";
      if (!i) {
        j_tecla(c == SEG ? (volta ? SDLK_LEFT : SDLK_RIGHT) : (volta ? SDLK_ESCAPE : SDLK_RETURN));
        input = c == SEG ? (volta ? "Left" : "Right") : (volta ? "Back" : "OK");
      }
      conferir(c, volta, red, ms);
      quadro(slug);
      assert(ajustes_vidro() == vidro && ajustes_animacoes_reduzidas() == red);
      int precisaBlur = vidro && (c == FOLHA || (!red && c != SEG));
      assert(capturas == precisaBlur && passadas == 2 * precisaBlur);
      if (video) f07v_video(tela, saida, slug, t, input, conquistas_foco_chave());
      else {
        printf("J\t%s\t%d\t%s\t%s\tcapturas=%d\tpassadas=%d\n", slug, t, input,
               conquistas_foco_chave(), capturas, passadas);
        if (marcos) {
          snprintf(arquivo, sizeof arquivo, "marco-%s-%s-%03d.png", slug, volta ? "back" : "ida", ms);
          f07v_save(tela, saida, vidro, arquivo, conquistas_foco_chave(), t);
        }
      }
      if (ms >= limite || (video && !volta && ms + 17 >= limite)) break;
    }
  }
  if (video) f07v_video_end();
  avancar(167); // limite de um quadro para o repouso, inclusive com dt fracionario
  assert(!modalNova && !t1Nova.dir && !t2Seg.ativo && !t3.detalhe);
}

static void interromper(int c, int vidro, int red) {
  preparar(c, vidro, red);
  j_tecla(c == SEG ? SDLK_RIGHT : SDLK_RETURN);
  avancar(red ? 600 : c == HEROI || c == CARTAO ? 2000 : 1200);
  for (int i = 0; i < 2; i++) {
    float v = t1Nova.v, x = t2Seg.atual, alfa = t2_alfa(), p = detP;
    float u = f07_morph_conteudo(&t3.movimento);
    j_tecla(c == SEG ? (i ? SDLK_RIGHT : SDLK_LEFT) : (i ? SDLK_RETURN : SDLK_ESCAPE));
    unico(i ? contratos[c].destino : contratos[c].origem);
    if (c == FOLHA) assert(t1Nova.v == v && modalNova == i);
    else if (c == SEG) {
      assert(red || t2Seg.atual == x);
      assert(fabsf(t2_alfa() - (1 - alfa)) < .002f);
    } else {
      assert(detP == p && t3.movimento.dir == (i ? 1 : -1));
      assert(f07_morph_conteudo(&t3.movimento) == u);
    }
    avancar(167);
  }
  avancar(6000);
  unico(contratos[c].destino);
  if (c == SEG) {
    j_tecla(SDLK_LEFT);
    j_tecla(SDLK_DOWN);
    assert(t2Descer && foco == T_HUB_JOR);
    avancar(red ? 1190 : 1590);
    assert(foco == T_HUB_JOR);
    avancar(10);
    assert(!t2Descer && foco == B_JOR_VER);
  }
}

int main(int argc, char **argv) {
  if (argc != 2 || argv[1][0] != '/') return 2;
  saida = argv[1];
  videos = getenv("NV_F07_VIDEO") && *getenv("NV_F07_VIDEO");
  marcos = getenv("NV_F07_MARCOS") && *getenv("NV_F07_MARCOS");
  tela = f07v_start("Fluxo 07 - T7");
  char arte[4096];
  assert(realpath("deploy/app/art", arte));
  conquistas_arte_dir(arte);
  // J-01 e J-07 compartilham os mesmos 30 emblemas ate a troca para
  // o historico de pessoas do T7, tambem com sete ganhos entre trinta.
  cenaJ = 1;
  j_emblemas();
  if (getenv("NV_F07_PAPEL")) { // so a folha de papel
    historico_t7();
    for (int vidro = 1; vidro >= 0; vidro--) {
      f07v_mode(vidro, "en", 0);
      folha_papel(vidro);
    }
    f07v_end(tela);
    return 0;
  }
  for (int vidro = 1; vidro >= 0; vidro--) {
    for (int reduzido = 0; reduzido <= 1; reduzido++) {
      f07v_mode(vidro, "en", reduzido);
      for (int c = FOLHA; c <= CARTAO; c++) {
        contrato(c, vidro, reduzido, 0);
        interromper(c, vidro, reduzido);
        if (c == HEROI || c == CARTAO) entrada_detalhe(c, vidro, reduzido);
        if (videos) contrato(c, vidro, reduzido, 1);
      }
    }
  }
  historico_t7();
  for (int vidro = 1; vidro >= 0; vidro--) {
    f07v_mode(vidro, "en", 0);
    folha_papel(vidro);
    for (int reduzido = 0; reduzido <= 1; reduzido++) {
      f07v_mode(vidro, "en", reduzido);
      retorno_pessoa(vidro, reduzido);
      for (int roteiro = 1; roteiro <= 6; roteiro++) {
        roteiro_t7(roteiro, vidro, reduzido, 0);
        if (videos) roteiro_t7(roteiro, vidro, reduzido, 1);
      }
    }
  }
  assert(total == 12);
  f07v_end(tela);
  return 0;
}
