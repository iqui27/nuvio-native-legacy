// PRANCHAS 2212 DA HOME (fluxo01 e F-01..F-03 do fluxo04), 1920x1080, sem rede,
// uma tela por processo: ./shot <saida> <id> [...]. Reaproveita os titulos, as
// artes e os duplos de fluxo01_home_shot.c. So dados sinteticos.
//   NV_AJ="linha\nlinha"  ajustes a mais (ex.: vidro, faixa ligada)
//   NV_SHOT_SOLIDO=0|1    material (padrao 1 = Solido, como as pranchas)
#define main main_fluxo01
#include "fluxo01_home_shot.c"
#undef main
#include "vertudo.h"
#include "biblioteca.h"
#include "descoberta.h"
#include "homevazio.h"
#include "sensefileira.h"
#include "farol.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "diretor.h"
#include "detail.h"
#include "cwordem.h"

// O relogio das pranchas: 21:33 de uma segunda-feira. Anda devagar (1 s a cada
// 20) para a captura demorada nao virar o minuto.
time_t __real_time(time_t *t);
static time_t horaBase, horaIni;
time_t __wrap_time(time_t *t) {
  time_t r = __real_time(NULL);
  if (!horaBase) {
    struct tm a; time_t q = r;
    localtime_r(&q, &a);
    a.tm_hour = 21; a.tm_min = 33; a.tm_sec = 5;
    a.tm_mday += (1 - a.tm_wday - 7) % 7;
    horaBase = mktime(&a); horaIni = r;
  }
  r = horaBase + (r - horaIni) / 20;
  if (t) *t = r;
  return r;
}

// Relogio de quadros: com ticV ligado, 16 ms por quadro desenhado, para as
// animacoes medidas em SDL_GetTicks nao pularem na maquina lenta.
static Uint32 ticV, ticPasso = 16;
Uint32 __real_SDL_GetTicks(void);
Uint32 __wrap_SDL_GetTicks(void) { return ticV ? ticV : __real_SDL_GetTicks(); }

// Dois perfis na TV (a trava de serie so aparece com 2+).
static int perfisFalso;
int __real_perfis_n(void);
int __wrap_perfis_n(void) { return perfisFalso ? perfisFalso : __real_perfis_n(); }
int __real_travaui_disponivel(void);
int __wrap_travaui_disponivel(void) { return perfisFalso ? 1 : __real_travaui_disponivel(); }

// Ver tudo com uma lista sintetica (o catalogo real vem da rede).
static CatItem vtItens[64];
static int vtN, vtFalso;
void __real_desc_vertudo_abrir(const char *, const char *, const char *);
void __wrap_desc_vertudo_abrir(const char *b, const char *t, const char *c) { if (!vtFalso) __real_desc_vertudo_abrir(b, t, c); }
void __real_desc_vertudo_fonte(const ColSource *);
void __wrap_desc_vertudo_fonte(const ColSource *s) { if (!vtFalso) __real_desc_vertudo_fonte(s); }
int __real_desc_vertudo_n(void);
int __wrap_desc_vertudo_n(void) { return vtFalso ? vtN : __real_desc_vertudo_n(); }
int __real_desc_vertudo_n_bruto(void);
int __wrap_desc_vertudo_n_bruto(void) { return vtFalso ? vtN : __real_desc_vertudo_n_bruto(); }
int __real_desc_vertudo_item(int, CatItem *);
int __wrap_desc_vertudo_item(int i, CatItem *d) {
  if (!vtFalso) return __real_desc_vertudo_item(i, d);
  if (i < 0 || i >= vtN) return 0;
  *d = vtItens[i]; return 1;
}
int __real_desc_vertudo_item_bruto(int, CatItem *);
int __wrap_desc_vertudo_item_bruto(int i, CatItem *d) { return vtFalso ? __wrap_desc_vertudo_item(i, d) : __real_desc_vertudo_item_bruto(i, d); }
int __real_desc_vertudo_carregando(void);
int __wrap_desc_vertudo_carregando(void) { return vtFalso ? 0 : __real_desc_vertudo_carregando(); }
int __real_desc_vertudo_fim(void);
int __wrap_desc_vertudo_fim(void) { return vtFalso ? 1 : __real_desc_vertudo_fim(); }
int __real_desc_vertudo_erro(void);
static int vtErroFalso, vtTentou;
int __wrap_desc_vertudo_erro(void) { return vtFalso ? vtErroFalso : __real_desc_vertudo_erro(); }
void __real_desc_vertudo_mais(void);
void __wrap_desc_vertudo_mais(void) { if (vtFalso) vtTentou++; else __real_desc_vertudo_mais(); }

// A Home montando (as fileiras a caminho) e a ficha de um diretor.
static int montandoFalso, diretorFalso;
int __real_desc_montando(void);
int __wrap_desc_montando(void) { return montandoFalso ? 1 : __real_desc_montando(); }
void __real_diretor_pedir(const char *);
void __wrap_diretor_pedir(const char *n) { if (!diretorFalso) __real_diretor_pedir(n); }
int __real_diretor_pronto(const char *);
int __wrap_diretor_pronto(const char *n) { return diretorFalso ? 1 : __real_diretor_pronto(n); }
const char *__real_diretor_meta(const char *);
const char *__wrap_diretor_meta(const char *n) { return diretorFalso ? "Director \xc2\xb7 Born 27 March 1963 \xc2\xb7 Knoxville, Tennessee, USA" : __real_diretor_meta(n); }
const char *__real_diretor_conhecido(const char *);
const char *__wrap_diretor_conhecido(const char *n) { return diretorFalso ? "Pulp Fiction \xc2\xb7 Django Unchained \xc2\xb7 Inglourious Basterds" : __real_diretor_conhecido(n); }
const char *__real_diretor_hero(const char *);
const char *__wrap_diretor_hero(const char *n) {
  static char u[700];
  if (!diretorFalso) return __real_diretor_hero(n);
  snprintf(u, sizeof u, "%s/f01/pulp-fiction-hero.jpg", dirArte);
  return u;
}

const char *__real_diretor_foto(const char *);
const char *__wrap_diretor_foto(const char *n) {
  static char u[700];
  if (!diretorFalso) return __real_diretor_foto(n);
  snprintf(u, sizeof u, "%s/f01/person-quentin-tarantino.jpg", dirArte);
  return u;
}

static const char *saidaP, *idP;
static char pngP[900];
static const char *arqP(const char *suf) {
  snprintf(pngP, sizeof pngP, "%s/%s%s.png", saidaP, idP, suf ? suf : "");
  return pngP;
}

static void quadroP(const char *png) {
  const float dt = 1.0f / 60.0f;
  Uint32 agora = SDL_GetTicks();
  int din = ajustes_home_layout() == HOME_LAYOUT_DINAMICA, vt = vertudo_aberta();
  if (ticV) ticV += ticPasso;
  SDL_PumpEvents(); tex_bombear(12);
  home_atualizar(dt, agora);
  if (!detail_aberto() && !vt && home_pediu_abrir()) {   // como app.c: OK num cartao abre a pagina
    HomeItem it;
    if (home_item_focado(&it)) detail_abrir(&it);
  }
  if (vt) vertudo_atualizar(dt, agora);
  detail_atualizar(dt, agora);
  corviva_quadro(dt, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  menu_pilula_mostrar(din && !vt && !detail_aberto() ? home_topo_fracao() : -1.0f);
  menu_atualizar(dt, agora);
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  if (vt) vertudo_desenhar(agora);
  else {
    if (!detail_cobre_tela()) home_desenhar(agora);
    if (detail_aberto()) detail_desenhar(agora);
    else { if (din || menu_aberto()) menu_desenhar(agora); if (!menu_aberto() && !ctx_aberto()) home_holofote_desenhar(agora); }
  }
  // Como app.c (relogioCabe): com um menu aberto a pilula do relogio sai.
  ilha_relogio_visivel(!ctx_aberto() && !home_sair_modal_aberto()); ilha_posicionar(1);
  if (vt && vertudo_cabecalho_b8()) biblioteca_ancorar_relogio();
  if (detail_aberto()) detail_relogio_ancorar();
  ctx_atualizar(dt, agora);
  if (ctx_aberto()) ilha_desenhar(agora);
  ctx_desenhar(agora);
  if (!ctx_aberto()) ilha_desenhar(agora);
  if (home_sair_modal_aberto()) home_sair_modal_desenhar(agora);
  if (png) gravar(png);
  SDL_GL_SwapWindow(janela);
}
static void quadrosP(int n, const char *png) {
  for (int i = 0; i < n; i++) { quadroP(png && i == n - 1 ? png : NULL); SDL_Delay(2); }
}

static int solidoP(void) { const char *s = getenv("NV_SHOT_SOLIDO"); return !s || atoi(s); }
static void ajustesP(int lay, int social, int estilo, int trakt) {
  ajusta(lay, social, estilo, getenv("NV_RED") != NULL, trakt);
  if (getenv("NV_AJ")) {
    char cam[700]; snprintf(cam, sizeof cam, "%s/ajustes.txt", dirDados);
    FILE *f = fopen(cam, "a"); assert(f);
    for (const char *p = getenv("NV_AJ"); *p; p++) fputc(*p == ';' ? '\n' : *p, f);
    fputc('\n', f); fclose(f);
    ajustes_dir(dirDados);
  }
  ajustes_definir_vidro(!solidoP());
}

static void montaP(const Cena *cn, int colecao) {
  if (!colecao) col_definir_json("{\"collections\":[]}");
  montarCena(cn);
}
static void abreP(const Cena *cn) {
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadrosP(4, NULL);
  for (int k = 0; k < 6 && cn->rows[k].chave; k++)
    if (cn->rows[k].filTipo) {
      fil_previa_estilo(cn->rows[k].chave, cn->rows[k].filTipo, cn->rows[k].filTam, 0);
      fil_previa_estilo(cn->rows[k].chave, cn->rows[k].filTipo, cn->rows[k].filTam, 1);
      fil_definir_tipo(cn->rows[k].chave, cn->rows[k].filTipo);
    }
  quadrosP(40, NULL);
}
static CatItem *acha(const char *titulo) {
  for (int i = 0; i < 400; i++) if (!strcmp(itens[i].titulo, titulo)) return &itens[i];
  return NULL;
}

// Os amigos das pranchas M3-M5: os ids caem nas cores de perfil de cada um.
static void feedP(int est) {
  static const char *ID[][2] = { { "nuvio:leo-1", "Leo" }, { "nuvio:maya-1", "Maya" }, { "nuvio:iris-1", "Iris" }, { "nuvio:theo-3", "Theo" }, { "nuvio:nina-2", "Nina" } };
  // titulo, tipo, amigo, acao, gostou, T, E, ha quantos segundos
  static const struct { const char *slug, *imdb, *tipo; int quem, acao, gostou, t, e; long long s; } D[3][20] = {
    { { "severance", "tt11280740", "series", 1, SV_FIM, 1, 2, 4, 7200 }, { "severance", "tt11280740", "series", 0, SV_FIM, 1, 2, 3, 9000 },
      { "severance", "tt11280740", "series", 2, SV_FIM, 0, 2, 2, 90000 }, { "severance", "tt11280740", "series", 3, SV_FIM, 0, 2, 1, 180000 },
      { "severance", "tt11280740", "series", 4, SV_FIM, 0, 1, 9, 250000 },
      { "past-lives", "tt13238346", "movie", 2, SV_FIM, 1, 0, 0, 10000 }, { "past-lives", "tt13238346", "movie", 3, SV_FIM, 0, 0, 0, 1300000 },
      { "past-lives", "tt13238346", "movie", 4, SV_FIM, 1, 0, 0, 1400000 }, { "past-lives", "tt13238346", "movie", 0, SV_FIM, 0, 0, 0, 1500000 },
      { "the-bear", "tt14452776", "series", 4, SV_FIM, 0, 3, 2, 88000 }, { "the-bear", "tt14452776", "series", 2, SV_FIM, 0, 3, 1, 175000 },
      { "the-bear", "tt14452776", "series", 0, SV_FIM, 0, 2, 10, 260000 },
      { "oppenheimer", "tt15398776", "movie", 0, SV_FIM, 1, 0, 0, 210000 }, { "oppenheimer", "tt15398776", "movie", 1, SV_FIM, 0, 0, 0, 220000 },
      { "oppenheimer", "tt15398776", "movie", 3, SV_FIM, 0, 0, 0, 230000 },
      { "dune-part-two", "tt15239678", "movie", 2, SV_FIM, 1, 0, 0, 265000 }, { "arrival", "tt2543164", "movie", 4, SV_FIM, 1, 0, 0, 270000 } },
    { { "past-lives", "tt13238346", "movie", 0, SV_FIM, 1, 0, 0, 7300 }, { "severance", "tt11280740", "series", 1, SV_INICIO, 0, 2, 1, 18100 },
      { "dune-part-two", "tt15239678", "movie", 2, SV_FIM, 1, 0, 0, 88000 }, { "the-bear", "tt14452776", "series", 3, SV_INICIO, 0, 3, 1, 92000 },
      { "arrival", "tt2543164", "movie", 4, SV_FIM, 1, 0, 0, 345000 }, { "andor", "tt9253284", "series", 0, SV_FIM, 0, 2, 1, 350000 },
      { "nope", "tt10954984", "movie", 2, SV_FIM, 0, 0, 0, 355000 }, { "smile", "tt15474916", "movie", 3, SV_FIM, 0, 0, 0, 430000 },
      { "talk-to-me", "tt10638522", "movie", 1, SV_FIM, 0, 0, 0, 440000 } },
    { { "severance", "tt11280740", "series", 1, SV_INICIO, 0, 2, 1, 18100 }, { "dune-part-two", "tt15239678", "movie", 1, SV_FIM, 0, 0, 0, 190000 },
      { "past-lives", "tt13238346", "movie", 1, SV_FIM, 0, 0, 0, 200000 },
      { "andor", "tt9253284", "series", 0, SV_FIM, 0, 2, 1, 88000 }, { "past-lives", "tt13238346", "movie", 0, SV_FIM, 0, 0, 0, 195000 },
      { "nope", "tt10954984", "movie", 0, SV_FIM, 0, 0, 0, 205000 },
      { "dune-part-two", "tt15239678", "movie", 2, SV_FIM, 1, 0, 0, 345000 }, { "talk-to-me", "tt10638522", "movie", 2, SV_FIM, 0, 0, 0, 350000 },
      { "smile", "tt15474916", "movie", 2, SV_FIM, 0, 0, 0, 355000 },
      { "the-bear", "tt14452776", "series", 3, SV_FIM, 0, 3, 1, 430000 }, { "arrival", "tt2543164", "movie", 4, SV_FIM, 0, 0, 0, 435000 } } };
  static SvEvento ev[20]; int n = 0;
  long long agora = (long long)time(NULL);
  memset(ev, 0, sizeof ev);
  for (int i = 0; i < 20 && D[est][i].slug; i++) {
    SvEvento *e = &ev[n++];
    const Tit *t = tit(D[est][i].slug);
    snprintf(e->pessoaId, sizeof e->pessoaId, "%s", ID[D[est][i].quem][0]);
    snprintf(e->pessoaNome, sizeof e->pessoaNome, "%s", ID[D[est][i].quem][1]);
    e->fonte = SV_FONTE_NUVIO; e->acao = D[est][i].acao; e->reacao = D[est][i].gostou ? SV_REAC_GOSTOU : SV_REAC_NADA;
    snprintf(e->imdb, sizeof e->imdb, "%s", D[est][i].imdb);
    snprintf(e->tipo, sizeof e->tipo, "%s", D[est][i].tipo);
    snprintf(e->titulo, sizeof e->titulo, "%s", t->titulo);
    arte(e->poster, sizeof e->poster, D[est][i].slug, "poster");
    arte(e->arte, sizeof e->arte, D[est][i].slug, "hero");
    e->temporada = D[est][i].t; e->episodio = D[est][i].e;
    e->pct = -1; e->restanteMin = -1; e->quando = agora - D[est][i].s;
  }
  socialvis_definir_feed(ev, n);
}

#define MOVIES "oppenheimer nope interstellar arrival blade-runner-2049 barbarian talk-to-me smile the-batman everything-everywhere-all-at-once dune-part-two pulp-fiction"
#define MENUF  "past-lives everything-everywhere-all-at-once oppenheimer nope interstellar arrival blade-runner-2049 barbarian talk-to-me smile the-batman dune-part-two"
#define MENUS  "past-lives everything-everywhere-all-at-once oppenheimer severance interstellar arrival blade-runner-2049 barbarian talk-to-me smile the-batman dune-part-two"

// Colecoes com placa clara, como as pranchas M7/M8.
static void colecoesP(const char *qual) {
  static char js[24000]; char um[1400];
  const char *src = "\"sources\":[{\"addonBaseUrl\":\"https://addon.invalid/x\",\"type\":\"movie\",\"catalogId\":\"k\"}]";
  const char *dez = "\"sources\":[{\"addonBaseUrl\":\"https://addon.invalid/x\",\"type\":\"movie\",\"catalogId\":\"k0\"}";
  char d10[1600]; snprintf(d10, sizeof d10, "%s", dez);
  for (int i = 1; i < 10; i++) snprintf(d10 + strlen(d10), sizeof d10 - strlen(d10), ",{\"addonBaseUrl\":\"https://addon.invalid/x\",\"type\":\"movie\",\"catalogId\":\"k%d\"}", i);
  snprintf(d10 + strlen(d10), sizeof d10 - strlen(d10), "]");
  snprintf(js, sizeof js, "{\"collections\":[");
  int g = 0;
  if (strstr(qual, "studios")) {
    static const char *SD[] = { "marvel-studios", "dc", "a24", "pixar", "lucasfilm-ltd" };
    static const char *SDN[] = { "Marvel Studios", "DC", "A24", "Pixar", "Lucasfilm Ltd." };
    snprintf(js + strlen(js), sizeof js - strlen(js), "%s{\"id\":\"cd\",\"title\":\"Studios\",\"folders\":[", g++ ? "," : "");
    for (int i = 0; i < 12; i++) {
      int k = i % 5; char nome[64];
      snprintf(nome, sizeof nome, i < 5 ? "%s" : "%s %d", SDN[k], i);
      snprintf(um, sizeof um, "%s{\"id\":\"d%d\",\"title\":\"%s\",\"tileShape\":\"LANDSCAPE\",\"hideTitle\":true,\"titleLogoUrl\":\"%s/f01/studio-%s.png\",\"coverImageUrl\":\"%s/f01/studio-%s.png\",\"heroBackdropUrl\":\"%s/f01/the-batman-hero.jpg\",", i ? "," : "", i, nome, dirArte, SD[k], dirArte, SD[k], dirArte);
      snprintf(js + strlen(js), sizeof js - strlen(js), "%s%s}", um, k == 1 ? d10 : src);
    }
    snprintf(js + strlen(js), sizeof js - strlen(js), "]}");
  }
  if (strstr(qual, "streaming")) {
    static const char *ST[] = { "netflix", "prime-video", "disney", "max", "apple-tv" };
    static const char *STN[] = { "Netflix", "Prime Video", "Disney+", "Max", "Apple TV+" };
    snprintf(js + strlen(js), sizeof js - strlen(js), "%s{\"id\":\"cs\",\"title\":\"Streaming\",\"folders\":[", g++ ? "," : "");
    for (int i = 0; i < 5; i++)
      snprintf(js + strlen(js), sizeof js - strlen(js), "%s{\"id\":\"s%d\",\"title\":\"%s\",\"titleLogoUrl\":\"%s/f01/stream-%s.png\",\"coverImageUrl\":\"%s/f01/stream-%s.png\",%s}",
               i ? "," : "", i, STN[i], dirArte, ST[i], dirArte, ST[i], src);
    snprintf(js + strlen(js), sizeof js - strlen(js), "]}");
  }
  if (strstr(qual, "directors")) {
    static const char *DD[][2] = { { "Quentin Tarantino", "quentin-tarantino" }, { "Christopher Nolan", "christopher-nolan" },
      { "Denis Villeneuve", "denis-villeneuve" }, { "Greta Gerwig", "greta-gerwig" }, { "Jordan Peele", "jordan-peele" }, { "Celine Song", "celine-song" } };
    snprintf(js + strlen(js), sizeof js - strlen(js), "%s{\"id\":\"dr\",\"title\":\"Directors\",\"folders\":[", g++ ? "," : "");
    for (int i = 0; i < 24; i++) {
      char nome[64]; snprintf(nome, sizeof nome, i < 6 ? "%s" : "%s %d", DD[i % 6][0], i);
      snprintf(js + strlen(js), sizeof js - strlen(js), "%s{\"id\":\"p%d\",\"title\":\"%s\",\"tileShape\":\"POSTER\",\"coverImageUrl\":\"%s/f01/person-%s.jpg\",\"heroBackdropUrl\":\"%s/f01/pulp-fiction-hero.jpg\",%s}",
               i ? "," : "", i, nome, dirArte, DD[i % 6][1], dirArte, src);
    }
    snprintf(js + strlen(js), sizeof js - strlen(js), "]}");
  }
  snprintf(js + strlen(js), sizeof js - strlen(js), "]}");
  int n = col_definir_json(js);
  fprintf(stderr, "[p] colecoes=%d\n", n);
  colStreaming[0] = colStudios[0] = 0;
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    if (!f) continue;
    if (!strcmp(f->group, "Streaming") && !colStreaming[0]) col_chave_pasta(f, colStreaming, sizeof colStreaming);
    if (!strcmp(f->group, "Studios") && !colStudios[0]) col_chave_pasta(f, colStudios, sizeof colStudios);
    if (!strcmp(f->group, "Directors") && !colStudios[0]) col_chave_pasta(f, colStudios, sizeof colStudios);
  }
}
static void vtMonta(const char *slugs, int n) {
  Cena c = { "vt", "", HOME_LAYOUT_MODERNA, { { "movies", "Movies", FIL_TIPO_CARTAZ, 1, R_CAT, slugs, n, 0 } }, 0, "movies", 0, 0, 0 };
  static CatItem guarda[400];
  memcpy(guarda, itens, sizeof guarda);
  montarCena(&c);
  memcpy(vtItens, itens, sizeof(CatItem) * (size_t)(n > 64 ? 64 : n));
  vtN = n;
  vtFalso = 1;
  memcpy(itens, guarda, sizeof guarda);
}
static void vtTecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; vertudo_evento(&e);
  e.type = SDL_KEYUP; vertudo_evento(&e);
}

static const Cena C_MENUF = { "menuf", "", HOME_LAYOUT_MODERNA,
  { { "movies", "Movies", FIL_TIPO_CARTAZ, 1, R_CAT, MENUF, 12, 0 }, { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } }, 0, "movies", 3, 0, 0 };
static const Cena C_MENUS = { "menus", "", HOME_LAYOUT_MODERNA,
  { { "trending", "Trending", FIL_TIPO_CARTAZ, 1, R_CAT, MENUS, 12, 0 }, { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } }, 0, "trending", 3, 0, 0 };
static const Cena C_CW = { "cw", "", HOME_LAYOUT_MODERNA,
  { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 }, { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } }, 0, "continue_watching", 0, 0, 0 };
static const Cena C_TOP = { "top", "", HOME_LAYOUT_MODERNA,
  { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 }, { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 } }, 0, "toprated", 1, 0, 0 };

static int eh(const char *q) { return !strncmp(idP, q, strlen(q)) && (idP[strlen(q)] == 0 || idP[strlen(q)] == '-'); }

static int cenaP(void) {
  int trakt = 1;
  // --- EI-04 e a hero ---
  if (eh("szar3") || eh("yBQ1f")) {
    const Cena *c = eh("szar3") ? &C_TOP : &C_CW;
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(c, 0); abreP(c);
    if (!focarCena(c)) return 0;
    quadrosP(140, arqP(NULL)); return 1;
  }
  if (eh("descida")) {            // o quadro a quadro do hero para a fileira
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_TOP, 0); abreP(&C_TOP);
    home_ir_topo(); quadrosP(120, NULL);
    teclaHome(SDLK_DOWN);
    for (int i = 0; i < 24; i++) { char s[16]; snprintf(s, sizeof s, "-%02d", i); quadroP(i % 2 == 0 ? arqP(s) : NULL); SDL_Delay(12); }
    quadrosP(80, arqP("-fim")); return 1;
  }
  // --- amigos ---
  if (eh("z1XtmW") || eh("Ct71c") || eh("CS0gb") || eh("m6uONP") || eh("hSc2e") || eh("KsZMl") ||
      eh("IgzdA") || eh("p3X785") || eh("inQbN")) {
    int lay = eh("Ct71c") || strstr(idP, "-padrao") ? HOME_LAYOUT_PADRAO : eh("CS0gb") ? HOME_LAYOUT_DINAMICA : HOME_LAYOUT_MODERNA;
    int est = eh("hSc2e") ? 1 : eh("KsZMl") ? 2 : 0;
    int vazio = eh("IgzdA") || eh("p3X785"), carrega = eh("inQbN");
    amigosfil_definir_codigo_proprio("MAYA-4821");
    amigosfil_definir_carregando(carrega);
    ajustesP(lay, 1, est, 0);
    col_definir_json("{\"collections\":[]}");
    Cena c = { "soc", "", lay, { { "movies", "Movies", FIL_TIPO_CARTAZ, 1, R_CAT,
        vazio && !eh("p3X785") ? "dune-part-two " MOVIES : MOVIES, 12, 0 },
      { "outros", "Severance and friends", FIL_TIPO_CARTAZ, 1, R_CAT, "severance past-lives the-bear andor", 4, 0 } }, 0, "movies", 0, 0, 0 };
    montarCena(&c);
    if (vazio || carrega) socialvis_definir_feed(NULL, 0);
    else { cat_historico_definir_id("tt13238346", "movie", 1); feedP(est); }
    home_abrir_sessao(); home_teste_carrossel_parado(1);
    quadrosP(15, NULL);
    for (int m = 0; m < 5; m++) homefil_mover("social_activity", -1);
    quadrosP(25, NULL);
    // p3X785 e inQbN: a fileira em repouso (o esqueleto nao recebe foco) — aqui, com
    // o foco na hero. Na Moderna so o topo dela aparece; "-padrao" mostra inteira.
    focarSocial(1, eh("m6uONP") ? 1 : 0);
    if (eh("p3X785") || carrega) home_ir_topo();
    quadrosP(120, arqP(NULL));
    fprintf(stderr, "[p] foco=%s col=%d\n", home_fileira_focada(), home_coluna_focada());
    return 1;
  }
  // --- M1 ---
  if (eh("ed0Wc") || eh("NSCZi")) {
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_CW, 0); abreP(&C_CW);
    home_ir_topo(); quadrosP(20, NULL); teclaHome(SDLK_RIGHT); quadrosP(120, NULL);
    if (eh("ed0Wc")) { teclaHome(SDLK_AC_BACK); quadrosP(20, NULL); assert(home_aviso_saida_ativo() || home_sair_modal_aberto()); }
    quadrosP(2, arqP(NULL)); return 1;
  }
  if (eh("x44Mh")) {              // todas as fileiras escondidas nos Ajustes
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_CW, 0); abreP(&C_CW);
    for (int i = 0; i < fil_n(); i++) if (fil_estado(i) != FIL_FORA) fil_remover(i);
    quadrosP(60, NULL); home_ir_topo(); quadrosP(20, NULL); teclaHome(SDLK_RIGHT); quadrosP(120, arqP(NULL)); return 1;
  }
  if (eh("ZM1Ie")) {
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0);
    cat_definir_tudo(NULL, 0, NULL, 0); addons_esquecer(); home_abrir_sessao();
    quadrosP(90, arqP(NULL)); return 1;
  }
  if (eh("v7dCk") || eh("LcYKo") || eh("E56AGw")) {
    int lay = eh("v7dCk") ? HOME_LAYOUT_MODERNA : eh("LcYKo") ? HOME_LAYOUT_PADRAO : HOME_LAYOUT_DINAMICA;
    ajustesP(lay, 0, 0, 0);
    Cena c = C_TOP; c.layout = lay; c.rows[0].slugs = "arrival " TOPR;
    montaP(&c, 0);
    // Titulo sem arte nenhuma: um IMDb que o pacote nao conhece.
    snprintf(itens[0].imdb, sizeof itens[0].imdb, "tt9999001");
    for (int i = 0; i < 400; i++) { itens[i].backdrop[0] = itens[i].backdropCatalogo[0] = itens[i].logo[0] = itens[i].poster[0] = 0; itens[i].nota = 0; }
    snprintf(itens[0].genero, sizeof itens[0].genero, "Movie · Drama · Sci-Fi");
    snprintf(itens[0].sinopse, sizeof itens[0].sinopse, "A linguist works with the military to communicate with alien lifeforms after twelve mysterious spacecraft appear.");
    cat_definir_tudo(itens, 1, fils, 0);
    montandoFalso = 1;
    home_abrir_sessao(); home_teste_carrossel_parado(1);
    quadrosP(120, arqP(NULL));
    if (strstr(idP, "-luz"))                     // uma volta inteira da luz do esqueleto, 150 ms por quadro
      for (int i = 0; i < 12; i++) { char s[16]; snprintf(s, sizeof s, "-%02d", i); ticV = SDL_GetTicks(); ticPasso = 150; quadroP(arqP(s)); }
    return 1;
  }
  // --- M7/M8 ---
  if (eh("C0fpc") || eh("BpAGi") || eh("U20QTv") || eh("onLTC")) {
    int lay = eh("BpAGi") ? HOME_LAYOUT_PADRAO : eh("U20QTv") ? HOME_LAYOUT_DINAMICA : HOME_LAYOUT_MODERNA;
    ajustesP(lay, 0, 0, 0);
    colecoesP(eh("onLTC") ? "directors" : "studios,streaming");
    diretorFalso = eh("onLTC");
    Cena c = { idP, "", lay, { { "trending", eh("onLTC") ? "Canon & Best-Of" : "Trending", FIL_TIPO_CARTAZ, 1, R_CAT,
      eh("onLTC") ? "pulp-fiction inglourious-basterds django-unchained kill-bill-vol-1 once-upon-a-time-in-hollywood reservoir-dogs interstellar blade-runner-2049"
                  : "dune-part-two oppenheimer past-lives the-bear severance andor nope interstellar", 8, 0 } }, 1, "@studios", 0, 0, 0 };
    montaP(&c, 1); abreP(&c);
    if (!eh("onLTC")) fil_definir_tipo(colStreaming, FIL_TIPO_REDONDA);
    for (int m = 0; m < 4; m++) homefil_mover("trending", 1);
    for (int m = 0; m < 4; m++) homefil_mover(colStudios, -1);
    quadrosP(40, NULL);
    if (!focarCena(&c)) return 0;
    if (!eh("onLTC")) { teclaHome(SDLK_RIGHT); quadrosP(20, NULL); }
    quadrosP(140, arqP(NULL)); return 1;
  }
  // --- M9 e Row style ---
  if (eh("cJ1mj") || eh("FJWi3") || eh("Dl9tO") || eh("sJD27") || eh("YBbhc") || eh("rowstyle") || eh("rowlista") || eh("rowdin") || eh("ordens")) {
    const Cena *c = eh("FJWi3") ? &C_MENUS : eh("sJD27") || eh("YBbhc") ? &C_CW : eh("rowstyle") || eh("rowlista") ? &C_TOP : &C_MENUF;
    Cena d = *c; if (eh("rowdin") || eh("rowlista")) d.layout = HOME_LAYOUT_DINAMICA;
    mockTraktAtivo = 1; mockTraktEstado = 0; mockDiscoverAtivo = 1;
    ajustesP(d.layout, 0, 0, trakt); montaP(&d, 0); abreP(&d);
    if (!focarCena(&d)) return 0;
    quadrosP(90, NULL);
    if (eh("rowstyle") || eh("rowlista") || eh("rowdin")) {
      abrirRowStyleDoMenu(); quadrosP(40, arqP(NULL));
      teclaCtx(SDLK_RIGHT); quadrosP(60, arqP("-dir"));
      teclaCtx(SDLK_DOWN); quadrosP(20, NULL); teclaCtx(SDLK_RIGHT); quadrosP(60, arqP("-baixo-dir"));
      teclaCtx(SDLK_DOWN); quadrosP(20, NULL);
      if (ctx_estilo_t() > 0.5f) { for (int i = 0; i < 5; i++) teclaCtx(SDLK_RIGHT); quadrosP(30, arqP("-mais")); }
      teclaCtx(SDLK_RETURN); quadrosP(30, NULL);
      teclaCtx(SDLK_DOWN); quadrosP(10, NULL); teclaCtx(SDLK_DOWN); quadrosP(60, arqP("-lista"));
      return 1;
    }
    perfisFalso = 2;
    okLongoHome(); assert(ctx_aberto()); quadrosP(60, eh("YBbhc") || eh("Dl9tO") ? NULL : arqP(NULL));
    // Salvar e marcar como assistido gravam primeiro na TV e confirmam no mesmo
    // quadro (a conta segue por uma fila), entao "Salvando..." nao chega a
    // aparecer: a captura e o estado que o OK deixa na linha.
    if (eh("Dl9tO")) { mockTraktEstado = 1; for (int i = 0; i < 3; i++) { teclaCtx(SDLK_DOWN); quadrosP(10, NULL); } teclaCtx(SDLK_RETURN); quadrosP(40, arqP(NULL)); }
    if (eh("YBbhc")) { teclaCtx(SDLK_DOWN); quadrosP(10, NULL); teclaCtx(SDLK_RETURN); for (int i = 0; i < 12; i++) { char s[8]; snprintf(s, sizeof s, "-m%02d", i); quadroP(i % 3 == 1 ? arqP(s) : NULL); SDL_Delay(14); } quadrosP(60, arqP(NULL)); }
    return 1;
  }
  // --- M12: OK num titulo da Dinamica abre o carrossel ---
  if (eh("nj05H")) {
    Cena c = { idP, "", HOME_LAYOUT_DINAMICA, { { "movies", "Movies", FIL_TIPO_CARTAZ, 1, R_CAT,
      "past-lives everything-everywhere-all-at-once arrival nope barbarian interstellar oppenheimer blade-runner-2049 talk-to-me smile the-batman dune-part-two", 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } }, 0, "movies", 3, 0, 0 };
    ajustesP(c.layout, 0, 0, 0); montaP(&c, 0);
    CatItem *n = acha("Nope"); if (n) snprintf(n->sinopse, sizeof n->sinopse, "Residents of a lonely gully in inland California bear witness to an uncanny discovery.");
    cat_definir_tudo(itens, 32, fils, 2);
    abreP(&c);
    if (!focarCena(&c)) return 0;
    quadrosP(60, NULL); teclaHome(SDLK_RETURN);
    quadrosP(200, arqP(NULL)); return 1;
  }
  // --- so captura (EI-02, EI-03, EI-09, EI-10): nada disto muda aqui ---
  if (eh("ZjhOL") || eh("D03BBo") || eh("jjxZk") || eh("AFQSD") || eh("HUC6c")) {
    int lay = eh("D03BBo") ? HOME_LAYOUT_PADRAO : eh("jjxZk") || eh("AFQSD") ? HOME_LAYOUT_DINAMICA : HOME_LAYOUT_MODERNA;
    Cena c = C_TOP; c.layout = lay; c.rows[0].slugs = "oppenheimer " TOPR;
    ajustesP(lay, 0, 0, 0); if (lay == HOME_LAYOUT_DINAMICA) colecoesP("streaming");
    montaP(&c, lay == HOME_LAYOUT_DINAMICA); abreP(&c); home_ir_topo(); quadrosP(80, NULL);
    menu_abrir(); quadrosP(20, NULL);
    if (eh("AFQSD")) for (int i = 0; i < 9; i++) {
      SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN; menu_evento(&e); quadrosP(4, NULL);
    }
    quadrosP(120, arqP(NULL)); return 1;
  }
  if (eh("FnOT8")) {              // EI-02: Dinamica rolada, foco na 2a fileira
    Cena c = { idP, "", HOME_LAYOUT_DINAMICA, { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 }, { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } }, 0, "horror", 0, 0, 0 };
    ajustesP(c.layout, 0, 0, 0); montaP(&c, 0); abreP(&c);
    if (!focarCena(&c)) return 0;
    quadrosP(140, arqP(NULL)); return 1;
  }
  if (eh("GgRmS")) {              // EI-09: Retomar agora (so existe com o relogio desligado)
    setenv("NV_AJ", "relogioTelaLocal 1", 1);
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_CW, 0); abreP(&C_CW);
    home_registrar_retorno(1, 3000, 6000); quadrosP(40, NULL);
    Cena c = C_CW; c.focoChave = "last_session";
    if (!focarCena(&c)) return 0;
    quadrosP(140, arqP(NULL)); return 1;
  }
  if (eh("wsNPX")) {              // EI-10: Proximos episodios (Ordenacao em "Separar futuros")
    static const char *FUT[3];
    setenv("NV_AJ", "continueWatchingSortMode 2", 1);
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_CW, 0);
    int n = 0;
    for (int i = 0; i < 6; i++) if (itens[i].temporada && n < 3) { itens[i].progresso = 0; cwo_marcar_estreia(itens[i].imdb, ((long long)time(NULL) + 86400LL * (3 + n)) * 1000); FUT[n++] = itens[i].imdb; }
    cat_definir_tudo(itens, 26, fils, 2);
    cwo_publicar_futuros(FUT, n); abreP(&C_CW);
    Cena c = C_CW; c.focoChave = "upcoming_section";
    if (!focarCena(&c)) return 0;
    quadrosP(140, arqP(NULL)); return 1;
  }
  // --- EI-18: a fileira do Sense embaralha, a ilha oferece Desfazer ---
  if (eh("UA17h") || eh("RpWOH") || eh("DPaeg")) {
    static FarolUsrItem fi[FAROL_USR_FIL_ITENS]; char chave[192] = "";
    Cena c = C_TOP; c.focoChave = NULL;
    ajustesP(c.layout, 0, 0, 0); montaP(&c, 0); abreP(&c);
    char s[] = "everything-everywhere-all-at-once nope oppenheimer interstellar arrival dune-part-two blade-runner-2049 past-lives";
    int n = 0;
    for (char *p = strtok(s, " "); p && n < 12; p = strtok(NULL, " ")) {
      const Tit *t = tit(p); FarolUsrItem *f = &fi[n];
      if (!t) continue;
      snprintf(f->imdb, sizeof f->imdb, "tt77000%02d", n); snprintf(f->tipo, sizeof f->tipo, "movie");
      snprintf(f->titulo, sizeof f->titulo, "%s", t->titulo);
      arte(f->poster, sizeof f->poster, p, "poster"); arte(f->backdrop, sizeof f->backdrop, p, "hero");
      snprintf(f->meta, sizeof f->meta, "2023"); snprintf(f->genero, sizeof f->genero, "Movie"); n++;
    }
    int rc = farol_fileira_usuario_criar("Sense picks", fi, n, chave, sizeof chave);
    fprintf(stderr, "[p] fileira sense rc=%d %s n=%d\n", rc, chave, n);
    quadrosP(60, NULL);
    for (int m = 0; m < 6; m++) homefil_mover(chave, -1);
    quadrosP(40, NULL);
    c.focoChave = chave; c.focoCol = 0;
    if (!focarCena(&c)) return 0;
    quadrosP(90, arqP("-antes"));
    okLongoHome(); assert(ctx_aberto());
    ticV = __real_SDL_GetTicks();   // daqui em diante a gravacao do PNG nao conta como tempo
    quadrosP(60, arqP("-menu"));
    teclaCtx(SDLK_RETURN);   // "Gerar novamente" e a primeira linha
    fprintf(stderr, "[p] desfazer=%d ctx=%d\n", ilhaacao_tem_desfazer(), ctx_aberto());
    const int filme = eh("UA17h"); if (!filme) ticPasso = 48;
    for (int q = 0; q < (filme ? 128 : 44); q++) { char x[12]; snprintf(x, sizeof x, "-m%03d", q); quadroP(filme && q % 8 == 2 ? arqP(x) : NULL); SDL_Delay(4); }
    ticPasso = 16; quadrosP(30, arqP(NULL));
    if (eh("UA17h")) return 1;
    fprintf(stderr, "[p] aviso na tela=%d\n", ilhaacao_tem_desfazer());
    assert(ilha_aviso_abrir()); quadrosP(60, arqP(eh("RpWOH") ? NULL : "-aviso"));
    if (eh("RpWOH")) return 1;
    ilha_modal_fechar(0); ilhaacao_botao(1);
    quadrosP(20, arqP("-volta")); ticPasso = 48; quadrosP(60, arqP(NULL)); return 1;
  }
  // --- EI-14 ---
  if (eh("GAteU")) {
    Cena c = { idP, "", HOME_LAYOUT_MODERNA, { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 7, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } }, 0, "scifi", -1, 0, 0 };
    ajustesP(c.layout, 0, 0, 0); montaP(&c, 0); abreP(&c);
    if (!focarCena(&c)) return 0;
    quadrosP(140, arqP(NULL)); return 1;
  }
  if (eh("G93hW")) {
    Cena c = { idP, "", HOME_LAYOUT_DINAMICA, { { "cw1", "Trending", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 },
      { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, 1, R_CAT, TOP10, 10, 0 },
      { "canon", "Canon & Best-Of", FIL_TIPO_CARTAZ, 1, R_CAT, CANON, 12, 0 },
      { "e1", "Extra one", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 8, 0 }, { "e2", "Extra two", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 8, 0 } }, 0, "canon", 0, 3, 0 };
    if (getenv("NV_LAY")) c.layout = atoi(getenv("NV_LAY"));
    heroLigado = c.layout != HOME_LAYOUT_DINAMICA;
    ajustesP(c.layout, 0, 0, 0); fil_definir_limite(3); montaP(&c, 0); abreP(&c);
    if (!focarCena(&c)) return 0;
    quadrosP(140, arqP(NULL)); return 1;
  }
  // --- M10..M13 ---
  if (eh("yzBUr") || eh("whY7u")) {
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_TOP, 0); abreP(&C_TOP);
    vtMonta("oppenheimer the-batman everything-everywhere-all-at-once nope interstellar arrival blade-runner-2049 barbarian talk-to-me smile", eh("whY7u") ? 1 : 50);
    if (eh("whY7u")) vtN = 0;
    vertudo_abrir("https://addon.invalid/x", "movie", "top", "Movies");
    quadrosP(120, arqP(NULL)); return 1;
  }
  if (eh("OglJy") || eh("GwHmt") || eh("E17lE")) {
    static ColFolder p; static ColSource f[4];
    ajustesP(HOME_LAYOUT_MODERNA, 0, 0, 0); montaP(&C_TOP, 0); abreP(&C_TOP);
    memset(&p, 0, sizeof p); p.sources = f;
    static const char *GR[] = { "IMDb Top 250 Movies", "IMDb Top 250 Shows", "Letterboxd Top 250", "Criterion Collection" };
    snprintf(p.title, sizeof p.title, "%s", eh("OglJy") ? "Marvel Studios" : eh("GwHmt") ? "Canon & Best-Of" : "Quentin Tarantino");
    snprintf(p.group, sizeof p.group, "%s", eh("OglJy") ? "Studios" : eh("GwHmt") ? "Collections" : "Directors");
    p.nSources = eh("GwHmt") ? 4 : 1;
    for (int i = 0; i < p.nSources; i++) {
      snprintf(f[i].title, sizeof f[i].title, "%s", eh("GwHmt") ? GR[i] : p.title);
      snprintf(f[i].type, sizeof f[i].type, "%s", eh("GwHmt") && i == 1 ? "series" : "movie");
      snprintf(f[i].catId, sizeof f[i].catId, "c%d", i);
      if (!eh("OglJy")) snprintf(f[i].base, sizeof f[i].base, "https://addon.invalid/%d", i);
    }
    if (eh("GwHmt")) vtMonta("pulp-fiction inglourious-basterds django-unchained kill-bill-vol-1 once-upon-a-time-in-hollywood reservoir-dogs interstellar blade-runner-2049 arrival dune-part-two", 40);
    if (eh("E17lE")) {
      diretorFalso = 1;
      vtMonta("reservoir-dogs pulp-fiction kill-bill-vol-1 inglourious-basterds django-unchained once-upon-a-time-in-hollywood", 6);
      cat_historico_definir_id(vtItens[0].imdb, "movie", 1); cat_historico_definir_id(vtItens[1].imdb, "movie", 1); cat_historico_definir_id(vtItens[3].imdb, "movie", 1);
      char cmd[1200];
      snprintf(p.frameDir, sizeof p.frameDir, "%s/dir", dirDados);
      snprintf(cmd, sizeof cmd, "mkdir -p '%s' && cp '%s/f01/person-quentin-tarantino.jpg' '%s/portrait.jpg'", p.frameDir, dirArte, p.frameDir);
      assert(!system(cmd));
    }
    if (eh("OglJy")) { vtN = 0; vtFalso = 0; }
    // -erro: a lista falhou, o OK tenta de novo. -vistos: tudo visto, sem "A seguir".
    if (eh("E17lE") && strstr(idP, "-erro")) { vtN = 0; vtErroFalso = 1; }
    if (eh("E17lE") && strstr(idP, "-vistos")) for (int i = 0; i < 6; i++) cat_historico_definir_id(vtItens[i].imdb, "movie", 1);
    vertudo_colecao(&p);
    quadrosP(140, arqP(NULL));
    if (vtErroFalso) { vtTecla(SDLK_RETURN); fprintf(stderr, "[p] tentou=%d\n", vtTentou); assert(vtTentou == 1); }
    if (eh("E17lE") && strstr(idP, "-anda")) {   // o "A seguir" visto na sessao da lugar ao proximo
      cat_historico_definir_id(vtItens[2].imdb, "movie", 1); SDL_Delay(1600); quadrosP(60, arqP("-depois"));
    }
    return 1;
  }
  fprintf(stderr, "[p] id desconhecido %s\n", idP);
  return 0;
}

int main(int argc, char **argv) {
  char cache[700];
  if (argc < 3) return 2;
  saidaP = argv[1];
  dados_iniciar("deploy/app/art");
  dirDados = dados_dir();
  dirArte = getenv("NV_F01_ARTE");
  if (!dirDados || !strstr(dirDados, "nuvio-f01-shot")) return 1;
  if (dirArte && access(dirArte, R_OK)) dirArte = NULL;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  janela = SDL_CreateWindow("Home", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela);
  assert(SDL_GL_CreateContext(janela));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(256);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  snprintf(cache, sizeof cache, "%s/cache", dirDados);
  tex_cache_dir(cache);
  gfx_icones_dir("deploy/app/art");
  ajusta(HOME_LAYOUT_MODERNA, 0, 0, 0, 0);
  menu_iniciar();
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&addon, 1));
  idP = argv[2];
  int ok = cenaP();
  fprintf(stderr, "[p] %s %s\n", idP, ok ? "ok" : "FALHOU");
  fflush(NULL);
  _exit(ok ? 0 : 1);
}
