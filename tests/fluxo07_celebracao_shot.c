#ifdef F07_FILMODADOS
// R10 e R11: resultado de sincronizacao ja resolvido no perfil temporario.
// Nao chamamos fd_sobre, nem enfileiramos trabalho de rede.
#include <assert.h>
#include "../src/filmodados.c"
void a_filmografia(int sincronizar) {
  assert(pessoa_ler(137427, "{\"name\":\"Denis Villeneuve\",\"known_for_department\":\"Directing\"}",
                    "2026-12-04"));
  fd_abrir();
  assert(!vivo && ficha.pronto);
  // Os tres titulos com arte do lote J e oito creditos da filmografia
  // sintetica. Todos entram no denominador, sem consultar o TMDB.
  static const struct { const char *titulo; int ano; } historico[] = {
      {"August 32nd on Earth", 1998}, {"Maelström", 2000}, {"Polytechnique", 2009},
      {"Incendies", 2010}, {"Enemy", 2013}, {"Prisoners", 2013},
      {"Sicario", 2015}, {"Dune", 2021}};
  ficha.n = 3 + (int)(sizeof historico / sizeof *historico);
  assert(ficha.n == 11);
  for (int i = 0; i < ficha.n; i++) {
    FmCredito *c = &ficha.c[i];
    c->papeis = FM_DIR;
    if (i < 3) {
      static const int anos[] = {2016, 2017, 2024};
      const CatItem *f = cat_item(3 + i);
      assert(f && f->imdb[0]);
      snprintf(c->titulo, sizeof c->titulo, "%s", f->titulo);
      snprintf(c->imdb, sizeof c->imdb, "%s", f->imdb);
      snprintf(c->poster, sizeof c->poster, "%s", f->poster);
      snprintf(c->fundo, sizeof c->fundo, "%s", f->backdrop);
      c->ano = anos[i];
    } else {
      c->tmdb = -i;  // id local sem colisao com o catalogo sintetico de J
      c->ano = historico[i - 3].ano;
      snprintf(c->titulo, sizeof c->titulo, "%s", historico[i - 3].titulo);
    }
    // R10 parte do filme pendente. Em R11 a sincronizacao resolve um
    // titulo intermediario, para que apenas DIR mude de nivel.
    marcas[i].como = i == (sincronizar ? 1 : 2) ? 0 : FM_COMO_QUIZ;
  }
  estadosValidos = 0;
  fd_atualizar();
  if (sincronizar) {
    contar(0);
    assert(!conquistas_aviso_aberto());
    marcas[1].como = FM_COMO_QUIZ;
    remota = ficha;
    resultadoGeracao = cat_historico_geracao();
    resultado = 1;
    operacao = 2;
    fd_atualizar();
    assert(conquistas_aviso_aberto());
    CqEstado cqd;
    cqd_carregar(&cqd);
    const CqEntrada *dir = cqregra_buscar(&cqd, "dir:137427");
    assert(dir && dir->nivel == 4 && dir->vistos == 11 && dir->total == 11);
    assert(cqregra_pendentes(&cqd) == 1);
  }
}
#else
// Fluxo 07, Adendo A · capture-map/fixtures/celebracao-v3.json.
// O perfil descartavel e a filmografia local sao os do lote J. O cqd e a
// entrada do overlay sao reais; somente a raridade do servidor e injetada.
#include <time.h>
#include "conquistasdados.h"
static int raridadeA;
static int a_raridade(const char *chave) {
  (void)chave;
  return raridadeA;
}
#include "gfx.h"

// Mede a geometria enviada pelo desenho real, sem trocar o material da Ilha.
static GfxRect t5Cartao;
static int t5Ilhas, t5Capturas, t5Passadas;
static void t5_material(GfxRect r, float raio, int papel, float a) {
  int capturas = gfx_vidro_capturas, passadas = gfx_vidro_passadas;
  gfx_material_tv(r, raio, papel, a);
  if (papel == GFX_MAT_ILHA) {
    t5Cartao = r;
    t5Ilhas++;
    t5Capturas = gfx_vidro_capturas - capturas;
    t5Passadas = gfx_vidro_passadas - passadas;
  }
}
#define gfx_material_tv t5_material
#define cqd_raridade a_raridade
#define main main_lote2
static time_t hora_lote2(time_t *destino);
#define time hora_lote2
#define conquistas_aviso_desenhar a_aviso_desenhar
#include "fluxo07_lote2_shot.c"
#undef conquistas_aviso_desenhar
#undef time
#undef main
#undef cqd_raridade
#undef gfx_material_tv
#include "fluxo07_visual.h"
#include "filmo.h"
#include "player.h"
#include "plrilha.h"

// O app compoe o aviso uma unica vez, depois da pagina. Intercepte o
// simbolo global tambem para as chamadas vindas da unidade filmo.c.
static int desenhosAviso;
void conquistas_aviso_desenhar(void) {
  desenhosAviso++;
  a_aviso_desenhar();
}

typedef struct {
  const char *file;
  int nivel, permil, ms, reduzido;
} PlanoA;

static const PlanoA planosA[] = {
    {"after-a-01-s2nffa.png", CEL_COMUM, 400, 320, 0},
    {"after-a-02-e1v0o.png", CEL_ALTO, 400, 600, 0},
    {"after-a-03-XBGnW.png", CEL_PLATINA, 120, 300, 0},
    {"after-a-04-CEs81.png", CEL_PLATINA, 120, 1000, 0},
    {"after-a-05-i49yJ.png", CEL_PLATINA, 120, 1700, 0},
    {"after-a-06-V0hrVw.png", CEL_PLATINA, 120, 3200, 0},
    {"after-a-07-e30sT.png", CEL_ALTO, 400, 600, 0},
    {"after-a-08-NpBn0.png", CEL_ALTO, 120, 600, 0},
    {"after-a-09-FKDIk.png", CEL_ALTO, 30, 600, 0},
    {"after-a-10-Pkoj5.png", CEL_COMUM, 120, 320, 0},
    {"after-a-11-zS5fR.png", CEL_COMUM, 30, 320, 0},
    {"after-a-12-TrUz3.png", CEL_ALTO, 30, 600, 1}};

// Como em J-07, "dir:de-ponta-a-ponta" usa a chave do diretor. "exp:"
// e um slug do atlas; o armazenamento aceita "trilha:", nao "exp:".
static const char *const chavesA[] = {"trilha:decadas", "dir:137427", "trilha:do-silencio"};

static void a_semente(int platina) {
  CqEstado s = {0};
  long t = hora_lote2(NULL) - 1;
  assert(cqregra_registrar(&s, chavesA[0], CQ_FAM_EXPLORADOR, "Décadas", platina ? 5 : 1,
                            platina ? 8 : 3, 8, t) > 0);
  assert(cqregra_registrar(&s, chavesA[1], CQ_FAM_DIRETOR, "De ponta a ponta", 3, 10, 11, t) == 3);
  assert(cqregra_registrar(&s, chavesA[2], CQ_FAM_EXPLORADOR, "Do silêncio", 4, 3, 3, t) == 4);
  assert(cqregra_registrar(&s, "trilha:mundo", CQ_FAM_EXPLORADOR, "Volta ao mundo", 5, 10, 10, t) == 5);
  assert(cqregra_registrar(&s, "trilha:first-step", CQ_FAM_TRILHA, "Primeiro passo", 1, 1, 3, t) == 1);
  assert(cqregra_registrar(&s, "trilha:friends", CQ_FAM_COMUNIDADE, "Amigos na trilha", 1, 1, 1, t) == 1);
  assert(cqregra_registrar(&s, "trilha:lista", CQ_FAM_TRILHA, "Lista concluída", 4, 10, 10, t) == 4);
  assert(s.n == 7 && cqregra_pendentes(&s) == 7);
  cqregra_marcar_avisados(&s);
  assert(cqd_gravar(&s));
}

static void a_ganhar(int nivel, int permil, int semVideo) {
  CqEstado s;
  cqd_carregar(&s);
  const CqEntrada *e = cqregra_buscar(&s, chavesA[nivel]);
  assert(e && e->nivel == e->avisado);
  int nv = e->nivel + 1;
  assert(cqregra_registrar(&s, e->chave, e->familia, NULL, nv, nivel == CEL_COMUM ? 4 : e->total,
                           e->total, hora_lote2(NULL)) == nv);
  assert(cqd_gravar(&s));
  raridadeA = permil;
  if (semVideo) conquistas_aviso_armar();
  else conquistas_aviso_armar_pronto();
  assert(conquistas_aviso_aberto());
  // Relogio de creditos do fixture tambem fornece a semente da fisica.
  avArmadoMs = 5000;
}

static void a_preparar(int vidro, int reduzido, int minimos) {
  conquistas_aviso_fechar();
  conquistas_teste_esquecer();
  f07v_mode(vidro, "en", reduzido);
  f07v_time(22, 41);
  cenaJ = 12;  // horario dos avisos no perfil compartilhado com o lote J
  char hhmm[16];
  plrilha_hora_atual(hhmm, sizeof hhmm);
  assert(!strcmp(hhmm, "22:41"));
  gfx_definir_efeitos_minimos(minimos);
  assert(ajustes_conquistas() && ajustes_conquistas_aviso());
  assert(ajustes_vidro() == vidro && ajustes_animacoes_reduzidas() == reduzido);
  assert(gfx_efeitos_minimos() == minimos);
}

// O relógio da prova avança até 880 ms em menos tempo que a abertura
// real da saída. Espere o driver dummy sem adiantar o relógio da cena.
static void a_som_pronto(void) {
  if (!cel.at.ativa || cel.at.nivel != CEL_PLATINA || cel.at.ms > 100.f ||
      cel.at.somCortado || cel.at.skip || cel.at.saindo || celOculta) return;
  int espera = 0;
  while (!player_som_platina_pronto() && ++espera < 4000) {
    assert(!cel.at.somFalhou);
    SDL_Delay(1);
    if (!cel.at.somPreparado) celPassoSom(&cel.at);
  }
  assert(player_som_platina_pronto());
  assert(!strcmp(SDL_GetCurrentAudioDriver(), "dummy"));
}

static void a_avancar(int de, int ate) {
  // Instantes absolutos, sem deriva e sem consumir o tempo do decoder.
  do {
    int proximo = de + 16 < ate ? de + 16 : ate;
    conquistas_atualizar((proximo - de) / 1000.f, 5000 + proximo);
    a_som_pronto();
    de = proximo;
  } while (de < ate);
}

static int a_input(SDL_Keycode key, int repetir) {
  SDL_Event e = {.type = SDL_KEYDOWN};
  e.key.keysym.sym = key;
  e.key.repeat = repetir;
  int consumiu = conquistas_aviso_evento(&e);
  e.type = SDL_KEYUP;
  assert(!conquistas_aviso_evento(&e));
  return consumiu;
}

static void a_foco(void) {
  const char *chave = conquistas_foco_chave();
  assert(!conquistas_aberto() && (!chave || !*chave));
}

static void a_ilha_passiva(Fluxo00Shot s) {
  plrilha_shot_reset();
  GfxRect r, anterior;
  PlrIlhaPedido aviso = {.texto = "Teste", .semFim = 1};
  for (int quadro = 0; quadro < 42; ++quadro) {
    Uint32 agora = 1000 + 17 * quadro;
    f07v_begin(s, agora);
    plrilha_relogio_p0(1.f);
    if (quadro == 38 || quadro >= 40) plrilha_ceder_relogio();
    if (quadro == 40) plrilha_pedir(&aviso);
    if (quadro == 41) plrilha_relogio(1.f, 3600.0);
    plrilha_desenhar(agora);
    if (quadro == 37) assert(plrilha_rect(&anterior));
    if (quadro == 38) assert(!plrilha_rect(NULL));
    if (quadro == 39) {
      assert(plrilha_rect(&r));
      assert(fabsf(r.w - anterior.w) < 1.f && fabsf(r.x - anterior.x) < 1.f);
    }
    if (quadro >= 40) assert(plrilha_rect(NULL));
  }
  plrilha_shot_reset();
}

static int a_quadro(Fluxo00Shot s, int ms, const char *nome, int filmografia) {
  int completos = 0, draws = 0;
  int alvo = !strncmp(nome, "a13-", 4) && ms ? 1 : 2;
  for (int tentativa = 0; completos < alvo; tentativa++) {
    assert(tentativa < 120);
    f07v_begin(s, 5000 + ms);
    int antes = gfx_n_rect;
    // Quadro fixo e trilho do player descritos na fixture, sem rede.
    GLuint fundo = filmografia ? 0 : tex_obter_hero(fundoJ);
    if (fundo) {
      gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, fundo, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
      gfx_veu_css((GfxRect){0, 600, SHOT_W, 480}, 0, 1, 1, .70f);
      plrui_trilho((GfxRect){96, 1000, 1728, 4}, 1310.f / 1728, 1, 1, 1, .83f);
    }
    if (!filmografia && conquistas_aviso_aberto()) {
      plrilha_relogio_p0(1.f);
      plrilha_ceder_relogio();
      plrilha_desenhar(5000 + ms);
      assert(!plrilha_rect(NULL));
    }
    desenhosAviso = 0;
    if (filmografia) filmo_desenhar(1);
    assert(!desenhosAviso);
    conquistas_aviso_desenhar();  // mesma ordem de app_desenhar
    assert(desenhosAviso == 1);
    if (f07v_ready(nome)) {
      assert(filmografia || fundo);
      completos++;
      draws = gfx_n_rect - antes;
    } else completos = 0;
  }
  return draws;
}

static void a_capturar(Fluxo00Shot s, const char *out, const PlanoA *p, int vidro) {
  a_preparar(vidro, p->reduzido, 0);
  a_semente(p->nivel == CEL_PLATINA);
  a_ganhar(p->nivel, p->permil, 0);
  a_avancar(0, 0);
  assert(!celApiceGravado);
  a_avancar(0, p->ms);
  assert(cel.at.ativa && !cel.at.semVideo && cel.at.nivel == p->nivel);
  assert(cel.at.faixa == cel_faixa(p->permil, cel.at.it.familia));
  assert(cel.at.reduzido == p->reduzido && !cel.at.minimos && fabsf(cel.at.ms - p->ms) < .01f);
  assert(!strcmp(cel.at.it.chave, chavesA[p->nivel]));
  CqEstado dados;
  cqd_carregar(&dados);
  int pecas = p->nivel == CEL_PLATINA && p->ms == 300;
  assert(cqregra_pendentes(&dados) == pecas && celApiceGravado == !pecas);
  assert(fabsf(cel.at.cam.dim - (pecas ? .525f : cel_dim_max(p->nivel))) < .001f);
  int nPart = p->reduzido ? 0 : p->nivel == CEL_ALTO ?
              (p->permil == 30 ? 48 : p->permil == 120 ? 24 : 0) : p->ms == 1700 ? 96 : 0;
  assert(cel.at.nPart == nPart);
  if (p->ms == 1000) assert(fabsf(cel.at.cam.clarao - .35f) < .001f);
  a_foco();
  assert(!a_input(SDLK_RIGHT, 1) && !a_input(SDLK_ESCAPE, 1));
  a_quadro(s, p->ms, p->file, 0);
  f07v_save(s, out, vidro, p->file, "sem alvo", p->ms);
  printf("[A] chave=%s nivel=%d faixa=%d permil=%d reduzido=%d dim=%.3f particulas=%d ganho=%.1f\n",
         cel.at.it.chave, p->nivel, cel.at.faixa, p->permil, p->reduzido, cel.at.cam.dim,
         cel.at.nPart, celDuckEnviado);
  assert(a_input(SDLK_RETURN, 0) == (p->nivel == CEL_PLATINA));
  assert(!a_input(SDLK_ESCAPE, 0));
  a_avancar(p->ms, p->ms + 850);
  assert(!conquistas_aviso_aberto() && !celDuckEnviado);
}

// A-13 · relogio da cena em ms, perfil de teste isolado por roteiro.
// O disparo e o do overlay apos o cqd. Nao se falsifica a regra de visto
// (120 s minimos do player), que excluiria os 30 s do video sintetico.
void a_filmografia(int sincronizar);

static void a_fila(int roteiro, const char *modo) {
  if (roteiro == 7) {
    a_ganhar(CEL_COMUM, 400, 0);
    a_ganhar(CEL_ALTO, 400, 0);
    a_ganhar(CEL_PLATINA, 120, 0);
    assert(!cel.at.ativa && cel.n == 3 && cel.q[0].nivel == CEL_COMUM);
    return;
  }
  if (roteiro == 9) a_ganhar(CEL_COMUM, 400, 0);
  for (int i = 0; i < (roteiro == 9 ? 5 : 6); i++) {
    CqEstado s;
    char dir[32];
    snprintf(dir, sizeof dir, "dir:alto-%d", i);
    cqd_carregar(&s);
    assert(cqregra_registrar(&s, dir, CQ_FAM_DIRETOR, "De ponta a ponta", 4, 11, 11, hora_lote2(NULL)) == 4);
    assert(cqd_gravar(&s));
    raridadeA = 400;
    conquistas_aviso_armar_pronto();
  }
  assert(!cel.at.ativa && cel.n == 6);
  a_ganhar(CEL_PLATINA, 120, 0);
  assert(!cel.at.ativa && cel.n == 6);
  // R08/R09 nao iniciam o overlay. Inspecione a ordem de selecao
  // no quadro seguinte, consumindo uma copia da fila.
  CqEstado s;
  cqd_carregar(&s);
  assert(cqregra_pendentes(&s) == 7);
  CelEstado fila = cel;
  for (int i = 0; i < CEL_FILA; i++) {
    int j = cel_fila_proximo(&fila);
    assert(j >= 0);
    const CelItem *it = &fila.q[j];
    assert(it->nivel == (!i ? CEL_PLATINA : roteiro == 9 && i == 5 ? CEL_COMUM : CEL_ALTO));
    assert(it->n == (i == 1 ? 2 : 1) && it->nE == it->n);
    if (i == 1) {
      assert(!strcmp(it->e[0].chave, "dir:alto-0"));
      assert(!strcmp(it->e[1].chave, "dir:alto-1"));
    }
    printf("A-13 R%02d modo=%s quadro=1 ordem=%d nivel=%d grupo=%d", roteiro, modo, i, it->nivel, it->n);
    for (int k = 0; k < it->nE; k++) {
      const CqEntrada *e = cqregra_buscar(&s, it->e[k].chave);
      assert(e && e->nivel > e->avisado);
      printf(" chave=%s", e->chave);
    }
    puts("");
    cel_fila_remover(&fila, j);
  }
}

static void a_gatilho_player(void) {
  // Sem marcador, a saida ja pode considerar o filme visto antes do
  // limiar do aviso. Com marcador, ele prevalece dos dois lados de 95%.
  assert(player_regra_concluiu(540, 600, 0));
  assert(!player_regra_celebracao(0, 540, 540, 600, 0));
  assert(!player_regra_celebracao(0, 569.99, 569.99, 600, 0));
  assert(player_regra_celebracao(0, 570, 570, 600, 0));
  assert(!player_regra_celebracao(0, 539.99, 539.99, 600, 540));
  assert(player_regra_celebracao(0, 540, 540, 600, 540));
  assert(!player_regra_celebracao(0, 570, 570, 600, 590));
  assert(player_regra_celebracao(0, 590, 590, 600, 590));
  assert(player_regra_celebracao(520, 70, 590, 600, 590));
  assert(!player_regra_celebracao(0, 120, 590, 600, 590));
  assert(!player_regra_celebracao(0, 120, 120, 0, 0));
  assert(!player_regra_celebracao(0, 120, 120, NAN, 0));
  assert(!player_regra_celebracao(0, 5, 5, 30, 5));
  puts("A-13 gatilho: marcador antes/depois de 95%, filme sem marcador, retomada, seek, sem duracao");
}

// Envelope independente do estado interno, no relogio de cada roteiro.
static float a_ganho_esperado(int r, int ms) {
  if (r != 1 && r != 3 && r != 4 && r != 6 && r != 7) return 0;
  if (r == 6) ms -= 200;
  if (ms < 880) return 0;
  if (r == 3 && ms >= 950) return -7.f * fmaxf(0, (1250 - ms) / 300.f);
  if (r == 4 && ms >= 1300) return -12.f * fmaxf(0, (1600 - ms) / 300.f);
  if (ms < 1000) return -12.f * (ms - 880) / 120.f;
  if (ms <= 1900) return -12.f;
  return -12.f * fmaxf(0, (2500 - ms) / 600.f);
}

static void a_roteiro(Fluxo00Shot s, const char *out, FILE *ganhos, int r, int modo, int video) {
  static const int fim[] = {0, 9500, 1500, 2000, 2500, 1500, 9500, 20000, 100, 100, 9500, 6000, 10000, 10000};
  static const char *const modos[] = {"normal", "reduzido", "minimos"};
  char slug[64];
  snprintf(slug, sizeof slug, "a13-r%02d-%s", r, modos[modo]);
  const char *amostra = getenv("NV_F07_A_AMOSTRA");
  if (amostra && !strcmp(amostra, slug)) video = 1;
  a_preparar(1, modo == 1, modo == 2);
  a_semente(r != 7 && r != 9);
  if (r == 10 || r == 11) {
    raridadeA = 400;
    a_filmografia(r == 11);
    for (int i = 0; i < 90; i++) filmo_atualizar(1.f / 60);
    if (r == 10) a_ganhar(CEL_PLATINA, 120, 1);
  } else if (r >= 7 && r <= 9) {
    a_fila(r, modos[modo]);
    if (r != 7) return;
  } else if (r == 12) {
    int chegou = -1;
    assert(!player_regra_visto(0, 0, 30 * .98, 1, &chegou) && !chegou);
    assert(!player_regra_celebracao(0, 0, 30 * .98, 30, 5));
    assert(!conquistas_aviso_aberto());
  } else if (r == 6) {
    a_ganhar(CEL_ALTO, 400, 0);
  } else {
    a_ganhar(CEL_PLATINA, 120, 0);
    if (r == 13) {
      a_avancar(0, 0);
      a_avancar(0, 1300);
      assert(celApiceGravado && celDuckEnviado < -11.f);
      conquistas_aviso_player_saiu();
      assert(!celDuckEnviado);
      conquistas_aviso_armar_pronto();
      assert(!cel.n);
    }
  }
  int anterior = 0, eventos = 0, pico = 0, som = r == 13, toques = 0, fimVisual = -1;
  float ganhoMin = 0, anteriorDim = 0;
  int corteAnterior = 0, claro = 0, pulsos = 0;
  for (int frame = 0; frame <= 60 * fim[r] / 1000; frame++) {
    int ms = (frame * 1000 + 30) / 60;
    const char *input = "";
    int ativa = cel.at.ativa;
    // A cada quadro ocorre uma unica selecao da fila.
    conquistas_atualizar((ms - anterior) / 1000.f, 5000 + ms);
    a_som_pronto();
    if (!ativa && cel.at.ativa) {
      eventos++;
      if (r == 7) assert(!frame || anterior == fimVisual);
      assert(cel.at.nivel == (r == 7 ? 3 - eventos : r == 6 || r == 11 ? CEL_ALTO : CEL_PLATINA));
      assert(cel.at.reduzido == (modo == 1) && cel.at.minimos == (modo == 2));
      input = r == 10 ? "Back (saida do player)" : r == 11 ? "fd_atualizar op=2" : "inicio";
    }
    if (ativa && !cel.at.ativa) fimVisual = ms;
    if ((r == 2 || r == 5) && ms == 300) {
      assert(fabsf(cel.at.cam.dim - (modo == 1 ? .70f : .525f)) < .001f);
      assert(a_input(SDLK_ESCAPE, 0) && cel.at.skip);
      input = "Back";
    } else if (r == 3 && ms == 950) {
      assert(fabsf(celDuckEnviado + 7) < .01f && a_input(SDLK_ESCAPE, 0));
      input = "Back";
    } else if (r == 4 && ms == 1300) {
      assert(a_input(SDLK_RETURN, 0) && cel.at.somCortado);
      input = "OK";
    } else if (r == 5 && ms == 500) {
      assert(!a_input(SDLK_ESCAPE, 0) && cel.at.saindo);
      input = "2o Back (player)";
    } else if (r == 6 && ms == 200) {
      float antes = cel.at.cam.dim;
      a_ganhar(CEL_PLATINA, 120, 0);
      assert(!cel.n && cel.at.ativa && cel.at.retarget && cel.at.cam.dim == antes);
      input = "Alto para Platina";
    } else if (r == 12 && !frame) input = "seek 98%";
    else if (r == 13 && !frame) input = "auto-next";
    if (r == 12 || r == 13) assert(!celDuckEnviado && !cel.n);
    if (r == 2 && ms == 700) assert(fabsf(cel.at.cam.dim - .7f) < .001f);
    if ((r == 3 && ms >= 1250) || (r == 4 && ms >= 1600)) assert(fabsf(celDuckEnviado) < .01f);
    if (r == 10 || r == 11) assert(!celDuckEnviado && (!cel.at.ativa || cel.at.semVideo));
    if (r == 1 && ms >= 1000 && ms <= 1900) assert(fabsf(celDuckEnviado + 12) < .01f);
    if (r == 1 && ms >= 2500) assert(fabsf(celDuckEnviado) < .01f);
    int disparo = cel.at.ativa && cel.at.somTocado && !som;
    if (disparo) toques++;
    int corte = cel.at.ativa && cel.at.somCortado && !corteAnterior;
    corteAnterior = cel.at.ativa && cel.at.somCortado;
    if (cel.at.ativa && cel.at.cam.clarao > 0 && !claro) pulsos++;
    claro = cel.at.ativa && cel.at.cam.clarao > 0;
    som = cel.at.ativa && cel.at.somTocado;
    float dim = cel.at.ativa && !cel.at.semVideo ? cel.at.cam.dim * cel.at.x : 0;
    if (r == 5 && ms > 500) assert(dim <= anteriorDim + .0001f);
    anteriorDim = dim;
    ganhoMin = fminf(ganhoMin, celDuckEnviado);
    if (cel.at.nPart > pico) pico = cel.at.nPart;
    assert(cel.at.nPart <= cel.at.spawnTotal);
    if (r == 1 && ms >= 2600) assert(cel.at.nPart == 0);
    if (modo == 1) assert(!cel.at.nPart && !cel.at.cam.clarao);
    a_foco();
    int draws = -1;
    if (video || (r == 10 && ms == 1000) || (r == 11 && ms == 600)) {
      draws = a_quadro(s, ms, slug, r == 10 || r == 11);
      assert(draws > 0);
      if (video) f07v_video(s, out, slug, ms, input, "sem alvo");
    }
    if (draws > 0 || *input || ms == fim[r]) {
      printf("A-13 %s ms=%d entrada=%s nivel=%d particulas=%d dim=%.4f ganho_db=%.3f som=%d corte=%d draws=%d\n",
             slug, ms, input, cel.at.ativa ? cel.at.nivel : -1, cel.at.nPart, dim, celDuckEnviado,
             som && !cel.at.somCortado && cel.at.ms < 1900, cel.at.somCortado, draws);
    }
    // Ganho solicitado ao player, sem alegar leitura PCM do dispositivo.
    // O tom de 440 Hz a -20 dBFS pertence ao video e inexiste no fallback.
    assert(fabsf(celDuckEnviado - a_ganho_esperado(r, ms)) < .01f);
    assert(fprintf(ganhos, "R%02d\t%s\t%d\t%.5f\t%.8f\t", r, modos[modo], ms,
                   celDuckEnviado, pow(10.0, celDuckEnviado / 20.0)) > 0);
    if (r != 10 && r != 11) assert(fprintf(ganhos, "%.5f", -20.0 + celDuckEnviado) > 0);
    assert(fprintf(ganhos, "\t%d\t%d\t%.5f\t%d\t%d\t%s\n", disparo, corte, dim, cel.at.nPart,
                   draws, input) > 0);
    anterior = ms;
  }
  if (video) f07v_video_end();
  assert(!fflush(ganhos));
  if (r == 1 || r == 6 || r == 7 || r == 10) assert(pulsos == (modo != 1));
  assert(!conquistas_aviso_aberto() && !celDuckEnviado && !anteriorDim);
  assert(eventos == (r == 7 ? 3 : r >= 12 ? 0 : 1));
  if (r == 1) assert(fimVisual == 8000 && pico == (modo == 1 ? 0 : modo == 2 ? 48 : 96));
  if (r == 2) assert(fimVisual <= 1100 && ganhoMin == 0);
  if (r == 3) assert(fimVisual <= 1750 && fabsf(ganhoMin + 7) < .01f);
  if (r == 4) assert(fimVisual <= 2100 && fabsf(ganhoMin + 12) < .01f);
  if (r == 5) assert(fimVisual <= 900 && ganhoMin == 0);
  if (r == 13) assert(fimVisual <= 200);
  assert(toques == (r == 1 || r == 4 || r == 6 || r == 7 || r == 10));
  printf("A-13 %s eventos=%d fim=%d pico=%d som=%d ganho_min=%.2f\n", slug, eventos, fimVisual, pico,
         toques, ganhoMin);
}

// T-02/T5. J-12 e J-17 usam a Ilha de 700 px sem video. Em A-13 os
// seis segundos correspondem ao aviso Comum com raridade Lendaria.
static void t5_quadro(Fluxo00Shot s, int ms, const char *slug) {
  unsigned cristais;
  for (int tentativa = 0;; tentativa++) {
    assert(tentativa < 150);
    int antes = txt_pendentes;
    t5Ilhas = t5Capturas = t5Passadas = 0;
    cristais = crLruTick;
    j_quadro(s, 5000 + ms);
    if (!fluxo07_aguardar_texturas_ate(slug, 90u) && antes == txt_pendentes) break;
  }
  assert(tex_obter_hero(fundoJ));
  const CelAtiva *c = &cel.at;
  float alfa = c->ativa ? c->cam.pres * (c->reduzido ? c->x : f07_c01(4 * c->x)) : 0;
  int visivel = alfa > .002f;
  assert(t5Ilhas == visivel);
  // Uma textura por emblema e apenas o desfoque do material da Ilha.
  assert(crLruTick - cristais == (alfa * c->cam.seloA >= .002f ? (unsigned)c->it.nE : 0u));
  assert(!gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
  assert(gfx_vidro_capturas == t5Capturas && gfx_vidro_passadas == t5Passadas);
  if (!ajustes_vidro()) assert(!t5Capturas && !t5Passadas);
  if (visivel) {
    float p = c->reduzido ? 1 : c->cam.ilha * c->x;
    assert(fabsf(t5Cartao.w - (155 + 545 * p)) < .01f);
    assert(fabsf(t5Cartao.h - (56 + 144 * p)) < .01f);
    assert(fabsf(t5Cartao.x + t5Cartao.w - 1872) < .01f);
    assert(fabsf(t5Cartao.y - (35 - 4 * p)) < .01f && t5Cartao.y + t5Cartao.h <= 231);
  }
}

static const char *t5_tecla(SDL_Keycode k, int saida) {
  SDL_Event e = {.type = SDL_KEYDOWN};
  e.key.keysym.sym = k;
  assert(!player_quer_sair() && !player_pausado() && !player_controles_visiveis());
  assert(!conquistas_aviso_ok_retido(&e) && !conquistas_aviso_evento(&e));
  assert(cel.at.saindo && !cel.at.saiMs && cel.at.saiDur == saida && cel.at.x == 1);
  player_evento(&e);
  e.type = SDL_KEYUP;
  assert(!conquistas_aviso_ok_retido(&e) && !conquistas_aviso_evento(&e));
  player_evento(&e);
  if (k == SDLK_ESCAPE) {
    assert(player_quer_sair());
    conquistas_aviso_player_saiu();
    return "Back -> player pede saida";
  }
  assert(k == SDLK_RETURN && !player_quer_sair() && player_pausado() && player_controles_visiveis());
  return "OK -> player pausa e mostra controles";
}

static void t5_roteiro(Fluxo00Shot s, const char *out, int vidro, int reduzido, int video) {
  char slug[40];
  snprintf(slug, sizeof slug, "t5-%s-%s", vidro ? "vidro" : "solido", reduzido ? "reduzido" : "normal");
  const char *amostra = getenv("NV_F07_A_AMOSTRA");
  if (amostra && (!strcmp(amostra, "t5") || !strcmp(amostra, slug))) video = 1;
  a_preparar(vidro, reduzido, 0);
  raridadeA = 30;
  j_emblemas();
  int apice = reduzido ? 120 : 320, saida = reduzido ? 120 : 180;
  int anterior = 0;
  float fio = 1;
  CqEstado estado;
  assert(NV_SP_FLOW00_HAIRLINE == 2);
  for (int frame = 0; frame <= 480; frame++) {
    int ms = (frame * 1000 + 30) / 60;
    const char *input = "";
    if (ms == 6200) {
      cqd_carregar(&estado);
      assert(!cqregra_pendentes(&estado));
      long hora = hora_lote2(NULL);
      assert(cqregra_registrar(&estado, "dir:137427", CQ_FAM_DIRETOR, NULL, 3, 9, 11, hora) == 3);
      assert(cqregra_registrar(&estado, "trilha:decadas", CQ_FAM_EXPLORADOR, NULL, 2, 6, 11, hora) == 2);
      assert(cqregra_registrar(&estado, "trilha:horror-october", CQ_FAM_TEMPORADA, NULL, 1, 1, 8, hora) == 1);
      assert(cqd_gravar(&estado));
    }
    if (ms == 6200 || ms == 7000) {
      // Creditos sinteticos, sem URL, sem decoder e com os controles ocultos.
      player_abrir(0, NULL);
      player_shot_estado(5000 + ms, 980, 1000, 1, 0, 0, 0);
      player_shot_esconder();
      assert(player_aberto() && !player_tem_video());
      cqd_carregar(&estado);
      assert(cqregra_pendentes(&estado) == 3);
      cenaJ = 17;
    }
    if (ms == 0 || ms == 6200 || ms == 7000) {
      if (ms == 7000) conquistas_aviso_recuperar();
      else conquistas_aviso_armar();
      conquistas_aviso_recuperar();
      assert(cel.n == 1 && !cel.at.ativa);
      fio = 1;
    }
    conquistas_atualizar((ms - anterior) / 1000.f, 5000 + ms);
    if (ms == 6300 || ms == 7400)
      input = t5_tecla(ms == 6300 ? SDLK_ESCAPE : SDLK_RETURN, saida);
    const CelAtiva *c = &cel.at;
    int inicio = ms >= 7000 ? 7000 : ms >= 6200 ? 6200 : 0;
    int fim = !inicio ? 6000 : inicio == 6200 ? 6300 + saida : 7400 + saida;
    assert(c->ativa == (ms < fim) && !cel.n && !celDuckEnviado);
    assert(!c->somPreparado && !c->somTocado && !c->nPart && !c->cam.dim);
    a_foco();
    if (c->ativa) {
      assert(c->nivel == CEL_COMUM && c->faixa == CEL_FX_LENDARIA && c->prazo == 6000);
      assert(c->semVideo && c->reduzido == reduzido && c->it.n == (inicio ? 3 : 1) && c->it.nE == c->it.n);
      int t = (ms < fim - saida ? ms : fim - saida) - inicio;
      assert(celApiceGravado == (t >= apice));
      float entrada = f07_jan(t, 0, apice), sai = f07_jan(ms, fim - saida, fim);
      assert(fabsf(c->cam.ilha - (reduzido ? 1 : f07_curva_expo(entrada))) < .001f);
      assert(fabsf(c->cam.pres - (reduzido ? entrada : 1)) < .001f);
      assert(fabsf(c->cam.seloEsc - (reduzido ? 1 : .8f + .2f * f07_jan(t, 120, 320))) < .001f);
      assert(fabsf(c->x - (1 - (reduzido ? sai : f07_curva_saida(sai)))) < .001f);
      assert(c->cam.fio <= fio && c->cam.fio >= 0);
      fio = c->cam.fio;
      if (t <= apice) assert(fio == 1);
      if (!inicio && ms >= fim - saida) assert(!fio);
    }
    if (video || ms == 500 || ms == 6300 || ms == 7400) t5_quadro(s, ms, slug);
    if (video) f07v_video(s, out, slug, ms, input, "sem alvo");
    if (ms == 6800 || ms == 7800) player_encerrar();
    anterior = ms;
  }
  if (video) f07v_video_end();
  cqd_carregar(&estado);
  assert(!cqregra_pendentes(&estado) && !conquistas_aviso_aberto());
  printf("T5 %s fim=6000 Back=6300 OK=7400 saida=%d quadros=481\n", slug, saida);
}

int main(int argc, char **argv) {
  if (argc != 2 || argv[1][0] != '/') return 2;
  Fluxo00Shot s = f07v_start("Fluxo 07 · Celebração");
  j_arte(fundoJ, sizeof fundoJ, "dune-part-two", "-hero");
  assert(fundoJ[0]);
  conquistas_arte_dir("deploy/app/art");
  j_preparar_cacas(12);
  a_gatilho_player();
  a_ilha_passiva(s);
  const char *gravar = getenv("NV_F07_VIDEO");
  char caminho[4096];
  int n = snprintf(caminho, sizeof caminho, "%s/ganho-comando.tsv", argv[1]);
  assert(n > 0 && (size_t)n < sizeof caminho);
  FILE *ganhos = fopen(caminho, "wx");
  assert(ganhos);
  fputs("roteiro\tmodo\tcena_ms\tganho_comando_db\tamplitude_relativa\ttom_440_dbfs_teorico\t"
        "disparo\tcorte\tdim_efetivo\tparticulas\tdraws\tentrada\n", ganhos);
  for (int modo = 0; modo < 3; modo++)
    for (int r = 1; r <= 13; r++) a_roteiro(s, argv[1], ganhos, r, modo, gravar && *gravar);
  assert(!fclose(ganhos));
  for (int vidro = 1; vidro >= 0; vidro--)
    for (int i = 0; i < J_COUNT(planosA); i++) a_capturar(s, argv[1], &planosA[i], vidro);
  // O player de teste recebe apenas o quadro local, sem metadados remotos.
  CatItem filme = {.tipo = "movie", .titulo = "Dune: Part Two"};
  snprintf(filme.backdrop, sizeof filme.backdrop, "%s", fundoJ);
  cat_definir(&filme, 1);
  for (int vidro = 1; vidro >= 0; vidro--)
    for (int reduzido = 0; reduzido < 2; reduzido++)
      t5_roteiro(s, argv[1], vidro, reduzido, gravar && *gravar);
  player_som_platina_encerrar();
  f07v_end(s);
  return 0;
}
#endif
