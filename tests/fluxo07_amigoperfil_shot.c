// S-13/S-14 e plano de fundo de S-04. Feed, catálogo, vistos e perfis
// sintéticos. A composição e os alvos continuam sendo os da tela de produção.
#include "fluxo07_visual.h"
#include "conquistasdados.h"
#include "ilha.h"
#include "../src/amigoperfil.c"

enum { A07_COLS = 13, A07_TIT = A07_COLS * 2, A07_FIM = 3000 };
static const struct { const char *slug, *titulo, *imdb; int serie; } a07Tit[A07_TIT] = {
  {"severance", "Severance", "tt11280740", 1},
  {"dune-part-two", "Dune: Part Two", "tt15239678", 0},
  {"the-bear", "The Bear", "tt14452776", 1},
  {"oppenheimer", "Oppenheimer", "tt15398776", 0},
  {"interstellar", "Interstellar", "tt0816692", 0},
  {"arrival", "Arrival", "tt2543164", 0},
  {"blade-runner-2049", "Blade Runner 2049", "tt1856101", 0},
  {"everything-everywhere-all-at-once", "Everything Everywhere All at Once", "tt6710474", 0},
  {"past-lives", "Past Lives", "tt13238346", 0},
  {"andor", "Andor", "tt9253284", 1},
  {"the-batman", "The Batman", "tt1877830", 0},
  {"pulp-fiction", "Pulp Fiction", "tt0110912", 0},
  {"knives-out", "Knives Out", "tt8946378", 0},
  {"nope", "Nope", "tt10954984", 0},
  {"inglourious-basterds", "Inglourious Basterds", "tt0361748", 0},
  {"django-unchained", "Django Unchained", "tt1853728", 0},
  {"once-upon-a-time-in-hollywood", "Once Upon a Time in Hollywood", "tt7131622", 0},
  {"kill-bill-vol-1", "Kill Bill Vol. 1", "tt0266697", 0},
  {"reservoir-dogs", "Reservoir Dogs", "tt0105236", 0},
  {"grand-budapest-hotel", "The Grand Budapest Hotel", "tt2278388", 0},
  {"jojo-rabbit", "Jojo Rabbit", "tt2584384", 0},
  {"the-nice-guys", "The Nice Guys", "tt3799694", 0},
  {"barbie", "Barbie", "tt1517268", 0},
  {"hot-fuzz", "Hot Fuzz", "tt0425112", 0},
  {"shaun-of-the-dead", "Shaun of the Dead", "tt0365748", 0},
  {"palm-springs", "Palm Springs", "tt9484998", 0}
};

static void a07Popular(void) {
  static const char *const ids[] = {"nuvio:bruno", "nuvio:caio", "nuvio:duda", "nuvio:eva"};
  static const char *const nomes[] = {"Bruno", "Caio", "Duda", "Eva"};
  static const char *const selos[] = {"Creator", "Cinephile", "Explorer"};
  static const struct { int titulo, nota, dia; const char *texto; } reviews[] = {
    {1, 9, 27, "The second half begs for a big screen. The desert sound is the best of the year."},
    {8, 10, 12, "Silences that say everything. I left thinking about who I was at 12."},
    {2, 7, 2, "Slower than the others, but the empty-restaurant episode is worth it all."}
  };
  const char *arte = getenv("NV_F07_ARTE");
  const long long agora = (long long)time(NULL);
  static CatItem catalogo[A07_TIT];
  static SvEvento eventos[A07_TIT + 4];
  static SvPerfil bruno;
  CqEstado local = {0};
  assert(arte && *arte && !recomenda_ativo());
  memset(catalogo, 0, sizeof catalogo);
  memset(eventos, 0, sizeof eventos);
  memset(&bruno, 0, sizeof bruno);
  for (int i = 0; i < A07_TIT; ++i) {
    CatItem *ci = &catalogo[i];
    SvEvento *e = &eventos[i];
    snprintf(ci->titulo, sizeof ci->titulo, "%s", a07Tit[i].titulo);
    snprintf(ci->tipo, sizeof ci->tipo, "%s", a07Tit[i].serie ? "series" : "movie");
    snprintf(ci->imdb, sizeof ci->imdb, "%s", a07Tit[i].imdb);
    int n = snprintf(ci->poster, sizeof ci->poster, "%s/f01/%s-poster.jpg", arte, a07Tit[i].slug);
    assert(n > 0 && (size_t)n < sizeof ci->poster);
    FILE *poster = fopen(ci->poster, "rb");
    assert(poster);
    fclose(poster);
    snprintf(e->pessoaId, sizeof e->pessoaId, "%s", ids[0]);
    snprintf(e->pessoaNome, sizeof e->pessoaNome, "%s", nomes[0]);
    snprintf(e->imdb, sizeof e->imdb, "%s", ci->imdb);
    snprintf(e->tipo, sizeof e->tipo, "%s", ci->tipo);
    snprintf(e->titulo, sizeof e->titulo, "%s", ci->titulo);
    snprintf(e->poster, sizeof e->poster, "%s", ci->poster);
    e->fonte = SV_FONTE_NUVIO;
    e->acao = SV_FIM;
    e->reacao = SV_REAC_NADA;
    e->quando = agora - 3600 * (i + 1);
    e->temporada = i == 2 ? 3 : a07Tit[i].serie;
  }
  cat_definir(catalogo, A07_TIT);
  for (int i = 0; i < A07_TIT; ++i) {
    cat_historico_definir_id(catalogo[i].imdb, catalogo[i].tipo, i < A07_COLS);
    assert(socialvis_meu_estado(catalogo[i].imdb, NULL, NULL, NULL) == (i < A07_COLS ? 2 : 0));
  }
  for (int i = 0; i < 4; ++i) {
    SvEvento *e = &eventos[A07_TIT+i];
    *e = eventos[2];
    snprintf(e->pessoaId, sizeof e->pessoaId, "%s", ids[i]);
    snprintf(e->pessoaNome, sizeof e->pessoaNome, "%s", nomes[i]);
    e->quando = agora - i * 60;
    if (i == 0) e->acao = SV_AGORA;
  }
  socialvis_definir_feed(eventos, A07_TIT + 4);
  assert(socialvis_n_amigos() == 4);
  bruno.estado = SV_PERFIL_OK;
  bruno.compartilha = 1;
  bruno.desde = agora - 740LL * 86400;
  socialvis_perfil_origem(&bruno, "codigo");
  assert(bruno.viaCodigo && bruno.porOnde == SV_FONTE_NUVIO);
  socialvis_perfil_origem(&bruno, "sugestao");
  assert(!bruno.viaCodigo && bruno.porOnde == SV_FONTE_NUVIO);
  socialvis_perfil_origem(&bruno, "pedido");
  assert(!bruno.viaCodigo && bruno.porOnde == SV_FONTE_NUVIO);
  socialvis_perfil_origem(&bruno, "trakt");
  assert(!bruno.viaCodigo && bruno.porOnde == SV_FONTE_TRAKT);
  socialvis_perfil_origem(&bruno, "");
  assert(!bruno.viaCodigo);
  socialvis_perfil_origem(&bruno, "codigo");
  bruno.gostoTotal = 34;
  bruno.gostoPct = 82;
  bruno.emComum = 34;
  bruno.cmp[SV_CMP_MATCH] = (SvCmp){ .estado = SV_CMPE_OK, .pct = 82, .iguais = 28, .total = 34 };
  bruno.cmp[SV_CMP_COMUM] = (SvCmp){ .estado = SV_CMPE_OK, .filmes = 30, .series = 4 };
  snprintf(bruno.generosComum, sizeof bruno.generosComum, "thrillers and animation");
  for (int i = 0; i < 3; ++i) {
    SvConquista *cq = &bruno.conquistas[bruno.nConquistas++];
    snprintf(cq->chave, sizeof cq->chave, "trilha:f07-%d", i);
    snprintf(cq->nome, sizeof cq->nome, "%s", selos[i]);
    cq->nivel = 1;
    assert(cqregra_registrar(&local, cq->chave, CQ_FAM_TRILHA, selos[i], 1, 1, 4, (long)agora) == 1);
    SvResenha *rv = &bruno.resenhas[bruno.nResenhas++];
    const CatItem *ci = &catalogo[reviews[i].titulo];
    snprintf(rv->pessoaId, sizeof rv->pessoaId, "%s", ids[0]);
    snprintf(rv->imdb, sizeof rv->imdb, "%s", ci->imdb);
    snprintf(rv->midia, sizeof rv->midia, "%s", ci->tipo);
    snprintf(rv->texto, sizeof rv->texto, "%s", reviews[i].texto);
    rv->nota10 = reviews[i].nota;
    struct tm data = { .tm_year = 126, .tm_mon = 10, .tm_mday = reviews[i].dia, .tm_hour = 12 };
    rv->atualizado = (long long)mktime(&data);
  }
  cqregra_marcar_avisados(&local);
  assert(cqd_gravar(&local));
  socialvis_definir_perfil_extra(ids[0], &bruno);
  amigoperfil_abrir(ids[0]);
  assert(temPerfil && perf.viaCodigo && perf.a.agora && perf.nResenhas == 3 && !strcmp(pessoa, ids[0]));
  assert(apNComum == A07_COLS && apNPrat == A07_COLS && apSelosComuns == 3);
  for (int i = 0; i < A07_COLS; ++i) {
    assert(!strcmp(apComum[i].imdb, a07Tit[i].imdb));
    assert(!strcmp(apPrat[i].imdb, a07Tit[i + A07_COLS].imdb));
  }
}

static void a07Tecla(SDL_Keycode key) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = key;
  amigoperfil_evento(&e);
  e.type = SDL_KEYUP;
  amigoperfil_evento(&e);
}

// No TPK Return e Select podem chegar com o mesmo sym, scancodes
// diferentes e repeat=0 em todo KEYDOWN até a liberação física.
static void a07Gesto(void) {
  SDL_Event e = {.type = SDL_KEYDOWN};
  e.key.keysym.sym = SDLK_RETURN;
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  assert(!apVisao && fila == AP_F_LINK && !okgesto_algum_preso(&apOk));
  const char *id = perf.resenhas[0].imdb;
  int salvo = salvos_tem(id);
  assert(!amigoperfil_gesto(&e));
  amigoperfil_evento(&e);
  assert(apVisao && fila == AP_R_ACOES && !col && !apRevSel);
  for (int repeat = 0; repeat <= 1; ++repeat) {
    e.key.repeat = (Uint8)repeat;
    assert(amigoperfil_gesto(&e));
    amigoperfil_evento(&e);
    assert(salvos_tem(id) == salvo && !apTemPedidoJuntos);
  }
  e.key.repeat = 0;
  e.type = SDL_KEYUP;
  e.key.keysym.scancode = SDL_SCANCODE_KP_ENTER;
  assert(!amigoperfil_gesto(&e) && okgesto_algum_preso(&apOk));
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  assert(!amigoperfil_gesto(&e) && !okgesto_algum_preso(&apOk));
  // A mesma tecla depois de soltar pode ativar outra ação normalmente.
  a07Tecla(SDLK_RIGHT);
  e.type = SDL_KEYDOWN;
  amigoperfil_evento(&e);
  char pid[96];
  assert(amigoperfil_pediu_juntos(pid, sizeof pid) && !strcmp(pid, "nuvio:bruno"));
  amigoperfil_evento(&e);
  assert(!amigoperfil_pediu_juntos(pid, sizeof pid));
  SDL_Event perda = {.type = SDL_WINDOWEVENT};
  perda.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  assert(!amigoperfil_gesto(&perda) && !okgesto_algum_preso(&apOk));
  amigoperfil_evento(&e);
  assert(amigoperfil_pediu_juntos(pid, sizeof pid));
  e.type = SDL_KEYUP;
  amigoperfil_evento(&e);
  assert(!okgesto_algum_preso(&apOk) && salvos_tem(id) == salvo);
  a07Tecla(SDLK_ESCAPE);
  assert(!apVisao && fila == AP_F_LINK && !sair);
}

static void a07Avancar(void) {
  for (int i = 1; i <= 60; ++i) amigoperfil_atualizar(.025f, A07_FIM - 1500 + i * 25);
  assert(entrada > .999f);
}

// O teste de S-04 liga esta unidade com main renomeado. O mesmo OK que
// encaminha o id de Bruno no app deve suspender a origem sem perder a chave.
static void a07OrigemTrava(int suspensa) {
  int c = -1;
  assert(amigoperfil_teste_foco(&c) == AP_F_HERO && c == 1);
  assert(!strcmp(pessoa, "nuvio:bruno") && !apVisao && !sair);
  assert(apSuspenso == suspensa && !apFocoHero[0]);
  assert(apFocoHero[1] == (suspensa ? 0.f : 1.f));
}

void f07v_amigo_preparar(void) {
  char id[96];
  a07Popular();
  a07Avancar();
  assert(fila == AP_F_HERO && col == 0 && apFocoHero[0] > .999f);
  a07Tecla(SDLK_RIGHT);
  a07Avancar();
  assert(fila == AP_F_HERO && col == 1 && apFocoHero[1] > .999f);
  a07Tecla(SDLK_RETURN);
  a07OrigemTrava(1);
  assert(amigoperfil_pediu_trava(id, sizeof id) && !strcmp(id, "nuvio:bruno"));
  assert(!amigoperfil_pediu_trava(id, sizeof id));
}

void f07v_amigo_verificar_trava(void) {
  assert(travaui_aberta());
  amigoperfil_atualizar(0.f, A07_FIM);
  // Nem uma seta nem callbacks de alvos do quadro anterior podem vazar.
  a07Tecla(SDLK_LEFT);
  ponteiroFocar(AP_F_LINK, 0);
  ponteiroAtivar(AP_F_HERO, 0);
  assert(!apTemPedidoJuntos && !apTemPedidoTrava);
  a07OrigemTrava(1);
}

void f07v_amigo_desenhar(Uint32 agora) {
  amigoperfil_desenhar(agora);
  a07OrigemTrava(travaui_aberta());
}

void f07v_amigo_retomar(void) {
  assert(!travaui_aberta());
  amigoperfil_atualizar(0.f, A07_FIM);
  a07OrigemTrava(0);
}

static void a07Capturar(Fluxo00Shot s, const char *out, int vidro, int reviews) {
  const char *file = reviews ? "after-s-14-hq0PJ.png" : "after-s-13-oOn5F.png";
  const char *focus = reviews ? "amigo:bruno/review:duna" : "amigo:bruno/juntos";
  int completos = 0;
  a07Avancar();
  for (int i = 0; i < 120 && completos < 2; ++i) {
    f07v_begin(s, A07_FIM);
    amigoperfil_desenhar(A07_FIM);
    ilha_relogio_visivel(1);
    ilha_posicionar(ILHA_POS_PERFIL);
    ilha_coberta(0);
    ilha_desenhar(A07_FIM);
    completos = f07v_ready(file) ? completos + 1 : 0;
  }
  assert(completos == 2 && ajustes_vidro() == vidro && !sair && apVisao == reviews);
  int c = -1, f = amigoperfil_teste_foco(&c);
  assert(c == 0 && !strcmp(pessoa, "nuvio:bruno"));
  if (reviews) {
    assert(f == AP_R_ACOES && !apRevSel && apFocoRev[f][c] > .999f);
    assert(!strcmp(perf.resenhas[apRevSel].imdb, a07Tit[1].imdb));
  } else {
    assert(f == AP_F_HERO && apFocoHero[c] > .999f);
  }
  f07v_save(s, out, vidro, file, focus, A07_FIM);
}

int main(int argc, char **argv) {
  assert(argc == 2 && argv[1][0] == '/');
  Fluxo00Shot s = f07v_start("Fluxo 07 - Perfil do amigo");
  for (int vidro = 1; vidro >= 0; --vidro) {
    f07v_mode(vidro, "en", 0);
    a07Popular();
    assert(fila == AP_F_HERO && col == 0);
    a07Capturar(s, argv[1], vidro, 0);
    a07Tecla(SDLK_DOWN);
    assert(fila == AP_F_LINK);
    a07Tecla(SDLK_RIGHT);
    assert(apVisao && fila == AP_R_VOLTAR && apAbas.ativo);
    for (int i = 1; i <= 5; ++i) amigoperfil_atualizar(.025f, A07_FIM + i * 25);
    float alpha = apAlphaReviews(), pos = apAbas.atual;
    assert(alpha > 0 && alpha < 1 && pos > 0 && pos < 1);
    a07Tecla(SDLK_LEFT);
    assert(!apVisao && fila == AP_F_LINK && apAbas.atual == pos && apAlphaReviews() == alpha);
    a07Tecla(SDLK_RIGHT);
    assert(apVisao && fila == AP_R_VOLTAR && apAbas.atual == pos && apAlphaReviews() == alpha);
    a07Tecla(SDLK_DOWN);
    assert(apDescer && fila == AP_R_VOLTAR);
    for (int i = 1; i <= 7; ++i) {
      amigoperfil_atualizar(.025f, A07_FIM + 125 + i * 25);
      if (i < 7) assert(apDescer && fila == AP_R_VOLTAR);
    }
    assert(!apDescer && fila == AP_R_ACOES);
    a07Capturar(s, argv[1], vidro, 1);
    a07Tecla(SDLK_DOWN); a07Tecla(SDLK_DOWN);
    assert(apRevSel == 2 && fila == AP_R_ACOES);
    ApItem selecionado;
    apDestaqueIndicacao(&selecionado, apRevSel);
    assert(!strcmp(selecionado.imdb, a07Tit[2].imdb));
    a07Tecla(SDLK_UP); assert(apRevSel == 1);
    a07Tecla(SDLK_ESCAPE);
    assert(!apVisao && fila == AP_F_LINK && !amigoperfil_quer_sair());
    a07Gesto();
    a07Tecla(SDLK_ESCAPE);
    assert(amigoperfil_quer_sair());
  }
  f07v_end(s);
  return 0;
}
