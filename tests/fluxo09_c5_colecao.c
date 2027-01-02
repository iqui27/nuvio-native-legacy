// SN08–SN12. Dados de arte e de perfil são fixtures, o render e eventos são do app.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "diario.h"
#include "farolachaui.h"
#include "farolcompara.h"
#include "farolescolhaui.h"
#include "farolgostoui.h"
#include "farolsinal.h"
#include "idiomacod.h"
#include "mapa.h"
#include "perfis.h"
#include "perfisessao.h"
#include "senseregras.h"
#include <time.h>

extern void ajustes_teste_tema(int tema, int vidro);

static const time_t relogio = 1797197580;
static const ContaPerfil perfil = {.nome = "A", .corHex = "#7C5CFF"};
static FarolGosto modelo;
static CatItem catalogo[12];
static FarolCompItem comparaveis[3];
static Uint32 agora = 1000;
static int playerAtivo;
static int fixture_player(void) { return playerAtivo; }

time_t __wrap_time(time_t *out) {
  if (out) *out = relogio;
  return relogio;
}
int __wrap_ajustes_idioma(void) { return IDIOMA_PT; }
int __wrap_ajustes_animacoes_reduzidas(void) { return 1; }
const ContaPerfil *__wrap_perfis_item_ativo(void) { return &perfil; }
int __wrap_farolsinal_modelo(FarolGosto *out) { *out = modelo; return 1; }
int __wrap_diario_percorrer(int perfilId, const DiarioFiltro *f, DiarioVisita cb, void *ctx) {
  (void)perfilId;
  (void)f;
  for (int i = 4; i < 7; i++) {
    DiarioEntrada e = {.tipo = DIARIO_FILME, .quando = relogio - i * 3600};
    snprintf(e.id, sizeof e.id, "%s", catalogo[i].imdb);
    if (!cb(&e, ctx)) return i - 3;
  }
  return 3;
}

static void arte(char *out, size_t cap, const char *dir, const char *nome) {
  int n = snprintf(out, cap, "%s/%s", dir, nome);
  assert(n > 0 && n < (int)cap);
}

static void fixture_catalogo(const char *dir) {
  static const struct { const char *titulo, *id, *slug, *genero; int ano, min, nota; } obras[] = {
    {"Palm Springs", "tt9484998", "palm-springs", "Comédia · Ficção científica", 2020, 90, 74},
    {"Reservoir Dogs", "tt0105236", "reservoir-dogs", "Crime · Suspense", 1992, 99, 83},
    {"Past Lives", "tt13238346", "past-lives", "Romance · Drama", 2023, 105, 79},
    {"Nope", "tt10954984", "nope", "Terror · Ficção científica", 2022, 130, 68},
    {"Arrival", "tt2543164", "arrival", "Ficção científica", 2016, 116, 79},
    {"Blade Runner 2049", "tt1856101", "blade-runner-2049", "Ficção científica", 2017, 164, 81},
    {"Oppenheimer", "tt15398776", "oppenheimer", "Drama", 2023, 180, 85},
    {"Interstellar", "tt0816692", "interstellar", "Ficção científica", 2014, 169, 87},
    {"Dune: Part Two", "tt15239678", "dune-part-two", "Ficção científica", 2024, 166, 88},
    {"Obra alternativa", "tt9990001", NULL, "Drama", 2010, 80, 64},
  };
  for (size_t i = 0; i < sizeof obras / sizeof obras[0]; i++) {
    CatItem *c = &catalogo[i];
    snprintf(c->imdb, sizeof c->imdb, "%s", obras[i].id);
    snprintf(c->tipo, sizeof c->tipo, "movie");
    snprintf(c->titulo, sizeof c->titulo, "%s", obras[i].titulo);
    snprintf(c->meta, sizeof c->meta, "%d · %d h %02d min", obras[i].ano, obras[i].min / 60, obras[i].min % 60);
    snprintf(c->genero, sizeof c->genero, "%s", obras[i].genero);
    if (obras[i].slug) {
      char nome[80];
      snprintf(nome, sizeof nome, "%s-poster.jpg", obras[i].slug);
      arte(c->poster, sizeof c->poster, dir, nome);
    }
    snprintf(c->classificacao, sizeof c->classificacao, "L");
    c->nota = obras[i].nota;
  }
  snprintf(catalogo[0].sinopse, sizeof catalogo[0].sinopse,
    "Dois convidados de casamento ficam presos revivendo a mesma tarde no deserto. Ágil, esperto e dentro do seu limite de 1 h 45.");
  snprintf(catalogo[4].elenco[0].nome, sizeof catalogo[4].elenco[0].nome, "Amy Adams");
  catalogo[4].elenco[0].tmdb = 9273;
  catalogo[4].nElenco = 1;
  snprintf(catalogo[4].direcao, sizeof catalogo[4].direcao, "Denis Villeneuve");
}

static void fixture_comparaveis(const char *dir) {
  static const int ids[] = {4, 5, 7}, minutos[] = {116, 164, 169}, afinidade[] = {94, 88, 79};
  static const char *const fundos[] = {"arrival-hero.jpg", "blade-runner-2049-hero.jpg", "interstellar-hero.jpg"};
  static const char *const metas[] = {"2016 · Ficção · 1 h 56 min", "2017 · Ficção · 2 h 44 min", "2014 · Ficção · 2 h 49 min"};
  static const char *const climas[] = {"Contemplativo, emocional", "Atmosférico, neo-noir", "Épico, escala orquestral"};
  static const char *const motivos[] = {"Mais próximo dos seus favoritos de Denis Villeneuve",
    "Mesmo diretor, ritmo mais lento", "Maior espetáculo, mais intensidade"};
  for (int i = 0; i < 3; i++) {
    const CatItem *c = &catalogo[ids[i]];
    FarolCompItem *item = &comparaveis[i];
    snprintf(item->ref, sizeof item->ref, "%s", c->imdb);
    snprintf(item->tipo, sizeof item->tipo, "%s", c->tipo);
    snprintf(item->titulo, sizeof item->titulo, "%s", c->titulo);
    snprintf(item->poster, sizeof item->poster, "%s", c->poster);
    arte(item->backdrop, sizeof item->backdrop, dir, fundos[i]);
    snprintf(item->meta, sizeof item->meta, "%s", metas[i]);
    snprintf(item->clima, sizeof item->clima, "%s", climas[i]);
    snprintf(item->porque, sizeof item->porque, "%s", motivos[i]);
    item->catIndice = ids[i];
    item->minutos = minutos[i];
    item->notaPct = c->nota;
    item->afinidadePct = afinidade[i];
    item->pontos = afinidade[i] * 327;
    item->nFontes = i < 2;
    item->fontes[0] = (FarolInfoFonte){.altura = 1080, .toca = 1};
    if (i == 2) snprintf(item->onde, sizeof item->onde, "AIOStreams");
  }
}

static void fixture_gosto(void) {
  uint16_t dia = farolsinal_dia_atual();
  farolgosto_iniciar(&modelo, (uint16_t)perfis_ativo());
  modelo.diaBase = dia;
  modelo.titulos = 18;
  modelo.genero[0] = (FarolAfin){878, 1200, 8, dia};
  modelo.genero[1] = (FarolAfin){53, 990, 6, dia};
  modelo.genero[2] = (FarolAfin){99, 680, 4, dia};
  const char *const temas[] = {"Espaço", "Tempo", "Cidades pequenas"};
  for (int i = 0; i < 3; i++) {
    int id = 120 + i;
    modelo.tema[i] = (FarolAfin){id, 900 - i * 100, 3, dia};
    farolsinal_registrar_nome(FG_DIM_TEMA, id, temas[i]);
  }
  const char *const pessoas[] = {"Denis Villeneuve", "Amy Adams"};
  for (int i = 0; i < 2; i++) {
    int id = mapa_hash_nome(pessoas[i]);
    modelo.pessoa[i] = (FarolAfin){id, 890 - i * 200, 5, dia};
    farolsinal_registrar_nome(FG_DIM_PESSOA, id, pessoas[i]);
  }
}

static GLuint fundo(const char *dir, const char *nome) {
  char caminho[1024];
  arte(caminho, sizeof caminho, dir, nome);
  SDL_Surface *src = IMG_Load(caminho);
  assert(src);
  SDL_Surface *rgba = SDL_ConvertSurfaceFormat(src, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(src);
  assert(rgba && rgba->w == SHOT_W && rgba->h == SHOT_H);
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rgba->w, rgba->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
  SDL_FreeSurface(rgba);
  gfx_tex_esquecer(0);
  return t;
}

typedef void (*Desenhar)(Uint32);
static void quadro_achados(Uint32 t) {
  farolachaui_atualizar(1.0f / 60.0f, t);
  farolachaui_desenhar(0, 0, 1, t);
}
static void quadro_escolha(Uint32 t) {
  farolescolhaui_atualizar(1.0f / 60.0f, t);
  farolescolhaui_desenhar(0, 0, 1, t);
}
static void quadro_compara(Uint32 t) {
  farolcompara_atualizar(1.0f / 60.0f, t);
  farolcompara_desenhar(t);
}
static void quadro_gosto(Uint32 t) {
  farolgostoui_atualizar(1.0f / 60.0f, t);
  farolgostoui_desenhar(t);
}

static void capturar(Fluxo00Shot s, const char *dir, const char *estado,
                     const char *modo, Desenhar desenhar, GLuint origem, int veuResolver) {
  char caminho[1024];
  int n = snprintf(caminho, sizeof caminho, "%s/%s-%s.png", dir, estado, modo);
  assert(n > 0 && n < (int)sizeof caminho);
  gfx_modal_blur_invalidar();
  for (int i = 0; i < 36; i++) {
    fluxo00_shot_quadro(s, agora += 16);
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, origem, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
    if (veuResolver) gfx_cor((GfxRect){0, 0, SHOT_W, SHOT_H}, 0, 0, 0, 0, ajustes_vidro() ? .45f : .60f);
    desenhar(agora);
    assert(gfx_modal_blur_passadas <= 2);
    if (!ajustes_vidro()) assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
    SDL_Delay(2);
  }
  fluxo00_shot_png(s, caminho);
  printf("%s %s 1920×1080\n", estado, modo);
}

static SDL_Event tecla(SDL_Keycode k) {
  SDL_Event e = {.type = SDL_KEYDOWN};
  e.key.keysym.sym = k;
  return e;
}

static void cmp_tecla(SDL_Keycode k) {
  SDL_Event e = tecla(k);
  farolcompara_evento(&e);
  e.type = SDL_KEYUP;
  farolcompara_evento(&e);
}

static void gosto_tecla(SDL_Keycode k) {
  SDL_Event e = tecla(k);
  farolgostoui_evento(&e);
}

static unsigned semente_achados(void) {
  for (unsigned s = 1; s <= 20000; s++) {
    FarolAchado lista[3];
    if (farolacha_listar_rev(FA_CURTO, 105, lista, 3, s, NULL) == 3 &&
        lista[0].indice == 0 && lista[1].indice == 1 && lista[2].indice == 2) return s;
  }
  assert(!"fixture SN08 deve encontrar os três títulos na ordem da referência");
  return 0;
}

int main(int argc, char **argv) {
  assert(argc == 3);
  dados_iniciar("deploy/app");
  ajustes_iniciar();
  ajustes_teste_escala(100);
  Fluxo00Shot s = fluxo00_shot_iniciar("Fluxo 09 C5 — Coleção");
  assert(gfx_escala_ui() == 1.0f);
  char artRoot[1024];
  assert(realpath("deploy/app/art", artRoot));
  gfx_icones_dir(artRoot);
  fixture_catalogo(argv[2]);
  fixture_comparaveis(argv[2]);
  fixture_gosto();
  GLuint player = fundo(argv[2], "BPG9N-limpo.png");
  GLuint ajustes[2] = {fundo(argv[2], "sense-what-learned-limpo-solido.png"),
                      fundo(argv[2], "sense-what-learned-limpo-vidro.png")};
  farolescolhaui_teste_hora(21);
  farolescolhaui_teste_infantil(0);
  farolescolhaui_teste_modos(0, 0, 0);
  for (int vidro = 0; vidro <= 1; vidro++) {
    const char *modo = vidro ? "vidro" : "solido";
    ajustes_teste_tema(0, vidro);
    assert(ajustes_vidro() == vidro);
    SenseRegras regras = {.flags = SR_F_SEM_TERROR | SR_F_FILME_ATE_105};
    assert(senseregras_gravar(perfis_ativo(), nv_perfil_sessao_ler(), &regras));
    cat_definir(catalogo, 10);
    FarolAfin reserva = modelo.genero[3];
    uint16_t dia = farolsinal_dia_atual();
    modelo.genero[3] = (FarolAfin){mapa_hash_nome("Comédia"), 7600, 12, dia};
    FarolInfoFonte pronta = {.altura = 1080, .toca = 1};
    farolcompara_lembrar_fontes(catalogo[0].imdb, &pronta, 1);
    farolachaui_abrir(FA_CURTO, 106, semente_achados());
    assert(farolachaui_n() == 3 && farolachaui_foco() == 0);
    capturar(s, argv[1], "SN08", modo, quadro_achados, player, 1);
    modelo.genero[3] = reserva;
    SDL_Event e = tecla(SDLK_DOWN);
    assert(farolachaui_evento(&e, NULL, NULL));
    e = tecla(SDLK_RIGHT);
    assert(farolachaui_evento(&e, NULL, NULL));
    assert(farolachaui_foco() == FAROL_ACHA_FOCO_COMPARAR);
    e = tecla(SDLK_RETURN);
    playerAtivo = 1;
    farolcompara_teste_player(fixture_player);
    assert(farolachaui_evento(&e, NULL, NULL) && farolcompara_aberto());
    farolcompara_atualizar(1.0f / 60.0f, agora);
    assert(farolcompara_aberto() && !farolcompara_botao_visivel());
    fluxo00_shot_quadro(s, agora += 16);
    assert(farolcompara_desenhar_achados(1));
    cmp_tecla(SDLK_ESCAPE);
    assert(!farolcompara_aberto() && !farolcompara_desenhar_achados(1) &&
           farolachaui_foco() == FAROL_ACHA_FOCO_COMPARAR);
    playerAtivo = 0;
    e = tecla(SDLK_LEFT);
    assert(farolachaui_evento(&e, NULL, NULL));
    e = tecla(SDLK_RETURN);
    assert(farolachaui_evento(&e, NULL, NULL));
    e = tecla(SDLK_UP);
    assert(farolachaui_evento(&e, NULL, NULL));
    e = tecla(SDLK_RETURN);
    int abriu = 0;
    FarolAchaPedido ped;
    assert(farolachaui_evento(&e, NULL, &abriu) && abriu);
    assert(farolachaui_pediu_abrir(&ped) && strcmp(ped.imdb, catalogo[0].imdb));
    farolachaui_reset();

    static CatItem guiados[9];
    for (int i = 0; i < 9; i++) {
      guiados[i] = catalogo[i];
      snprintf(guiados[i].meta, sizeof guiados[i].meta, "%d · 96 min", i % 2 ? 2020 : 1998);
      snprintf(guiados[i].genero, sizeof guiados[i].genero, "%s", i % 3 == 0 ? "Comédia" : i % 3 == 1 ? "Drama" : "Suspense");
    }
    cat_definir(guiados, 9);
    farolescolhaui_abrir();
    assert(farolescolhaui_modo() == FESCUI_PERGUNTA && farolescolhaui_foco() == 0);
    assert(farolescolha_pergunta(farolescolhaui_motor()) == FESC_HUMOR);
    assert(farolescolha_n_opcoes(farolescolhaui_motor()) == 4);
    assert(farolescolha_de(farolescolhaui_motor()) == 3);
    capturar(s, argv[1], "SN09", modo, quadro_escolha, player, 1);
    int opcoes = farolescolha_n_opcoes(farolescolhaui_motor());
    e = tecla(SDLK_DOWN);
    for (int i = 0; i < opcoes; i++) assert(farolescolhaui_evento(&e, NULL, NULL));
    assert(farolescolhaui_foco() == FESCUI_FOCO_PULAR);
    e = tecla(SDLK_RETURN);
    e.key.repeat = 1;
    assert(farolescolhaui_evento(&e, NULL, NULL) && farolescolhaui_foco() == FESCUI_FOCO_PULAR);
    e.key.repeat = 0;
    assert(farolescolhaui_evento(&e, NULL, NULL));
    farolescolhaui_fechar();
    farolcompara_teste_reset();

    cat_definir(catalogo, 10);
    assert(farolcompara_abrir(comparaveis, 3, 120));
    capturar(s, argv[1], "SN10", modo, quadro_compara, player, 0);
    cmp_tecla(SDLK_DOWN);
    cmp_tecla(SDLK_RETURN);
    assert(farolcompara_aberto() && farolcompara_n_colunas() == 2);
    cmp_tecla(SDLK_ESCAPE);
    assert(farolcompara_aberto() && farolcompara_n_colunas() == 3);
    cmp_tecla(SDLK_ESCAPE);
    assert(!farolcompara_aberto());

    farolgostoui_abrir_aprendeu();
    assert(farolgostoui_modo() == 1 && farolgostoui_foco() == 0);
    capturar(s, argv[1], "SN11", modo, quadro_gosto, ajustes[vidro], 0);
    for (int i = 0; i < 3; i++) gosto_tecla(SDLK_DOWN);
    gosto_tecla(SDLK_RETURN);
    assert(farolgostoui_modo() == 3 && farolgostoui_foco() == 0);
    capturar(s, argv[1], "SN12", modo, quadro_gosto, ajustes[vidro], 0);
    if (!vidro) {
      unsigned char comOrigem[4], origemClara[4];
      glReadPixels(1550, 1080 - 775, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, comOrigem);
      fluxo00_shot_quadro(s, agora += 16);
      gfx_cor((GfxRect){0, 0, SHOT_W, SHOT_H}, 0, 1, 1, 1, 1);
      quadro_gosto(agora);
      glReadPixels(1550, 1080 - 775, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, origemClara);
      assert(memcmp(comOrigem, origemClara, 3) == 0);
    }
    gosto_tecla(SDLK_RETURN);
    assert(senseregras_ler(perfis_ativo(), &regras) && !(regras.flags & SR_F_SEM_TERROR));
    for (int i = 0; i < 6; i++) gosto_tecla(SDLK_DOWN);
    gosto_tecla(SDLK_RIGHT);
    gosto_tecla(SDLK_RETURN);
    assert(senseregras_ler(perfis_ativo(), &regras) && (regras.flags & SR_F_SEM_TERROR));
    gosto_tecla(SDLK_ESCAPE);
    assert(farolgostoui_modo() == 1 && farolgostoui_foco() == 3);
    gosto_tecla(SDLK_DOWN);
    gosto_tecla(SDLK_RIGHT);
    gosto_tecla(SDLK_RETURN);
    assert(farolgostoui_modo() == 2 && farolgostoui_foco() == 1);
    fluxo00_shot_quadro(s, agora += 16);
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, ajustes[vidro], GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
    quadro_gosto(agora);
    if (!vidro) assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
    gosto_tecla(SDLK_RETURN);
    assert(farolgostoui_modo() == 1);
    farolgostoui_fechar();
  }
  glDeleteTextures(2, ajustes);
  glDeleteTextures(1, &player);
  fluxo00_shot_fechar(s);
  IMG_Quit();
  SDL_Quit();
  puts("fluxo09_c5_colecao: ok");
  return 0;
}
