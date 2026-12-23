// CAPTURAS DO PARA AGORA ABERTO PELA PAGINA DO TITULO (EI-01) e do rodape com
// a tecla Voltar (EI-15), com as seis obras das pranchas explorar-jrbbs-agora.
// As artes vem de NUVIO_PA_FIX (fora do repositorio).
//
//   NUVIO_PA_FIX=dir <bin> <pasta>
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "explorar.h"
#include "logoapp.h"
#include "mapa.h"
#include "paraagora.h"

extern void ajustes_teste_tema(int tema, int vidro);

static Fluxo00Shot shot;
static const char *saida;

static void quadros(int n) {
  while (n-- > 0) {
    Uint32 t = SDL_GetTicks();
    fluxo00_shot_quadro(shot, t);
    explorar_atualizar(0.033f, t);
    explorar_desenhar(t);
    SDL_Delay(20);
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  explorar_evento(&e);
  quadros(2);
}
static void salvar(const char *id) {
  char caminho[1024];
  quadros(90);
  snprintf(caminho, sizeof caminho, "%s/%s.png", saida, id);
  fluxo00_shot_png(shot, caminho);
  printf("captura %s\n", id);
}

static void semear(const char *fix) {
  static const struct { const char *id, *arq, *nome, *dir, *gen, *meta; } O[] = {
    { "tt0816692", "interstellar", "Interestelar", "Christopher Nolan", "Ficção científica", "2014 · 2 h 49 min" },
    { "tt2543164", "arrival", "A Chegada", "Denis Villeneuve", "Ficção científica", "2016 · 1 h 56 min" },
    { "tt15239678", "dune-part-two", "Duna: Parte Dois", "Denis Villeneuve", "Ficção científica", "2024 · 2 h 46 min" },
    { "tt1856101", "blade-runner-2049", "Blade Runner 2049", "Denis Villeneuve", "Ficção científica", "2017 · 2 h 44 min" },
    { "tt6710474", "everything-everywhere-all-at-once", "Tudo em Todo o Lugar ao Mesmo Tempo", "Daniel Kwan", "Ficção científica", "2022 · 2 h 19 min" },
    { "tt15398776", "oppenheimer", "Oppenheimer", "Christopher Nolan", "Drama", "2023 · 3 h 00 min" },
  };
  static CatItem it[6];
  for (int i = 0; i < 6; i++) {
    CatItem *c = &it[i];
    snprintf(c->imdb, sizeof c->imdb, "%s", O[i].id);
    snprintf(c->tipo, sizeof c->tipo, "movie");
    snprintf(c->titulo, sizeof c->titulo, "%s", O[i].nome);
    snprintf(c->direcao, sizeof c->direcao, "%s", O[i].dir);
    snprintf(c->genero, sizeof c->genero, "Filme · %s", O[i].gen);
    snprintf(c->meta, sizeof c->meta, "%s", O[i].meta);
    snprintf(c->poster, sizeof c->poster, "%s/%s-poster.jpg", fix, O[i].arq);
    snprintf(c->backdrop, sizeof c->backdrop, "%s/%s-hero.jpg", fix, O[i].arq);
    snprintf(c->logo, sizeof c->logo, "%s/%s-logo.png", fix, O[i].arq);
  }
  snprintf(it[0].sinopse, sizeof it[0].sinopse,
           "Um piloto deixa a família para buscar um novo lar para a humanidade. "
           "Longe da Terra, cada hora pode custar anos.");
  cat_definir_tudo(it, 6, NULL, 0);
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS"), *fix = getenv("NUVIO_PA_FIX");
  MapaObra o;
  int idx = -1;
  assert(argc > 1 && dir && *dir && fix && *fix);
  saida = argv[1];
  dados_iniciar(dir);
  assert(dados_gravar("ajustes.txt", "idioma 0\nlayout 2\n"));
  ajustes_dir(dir);
  shot = fluxo00_shot_iniciar("paraagora-titulo");
  gfx_icones_dir("deploy/app/art");
  logoapp_iniciar("deploy/app/art");
  ajustes_teste_tema(0, getenv("SOLIDO") && *getenv("SOLIDO") == '1' ? 0 : 1);
  semear(fix);
  memset(&o, 0, sizeof o);
  snprintf(o.imdb, sizeof o.imdb, "tt0816692");
  snprintf(o.tipo, sizeof o.tipo, "movie");
  snprintf(o.titulo, sizeof o.titulo, "Interestelar");

  explorar_iniciar();
  explorar_abrir_titulo(&o);
  assert(paraagora_ativo());
  salvar("EI-01-ficha");
  tecla(SDLK_RETURN);
  salvar("EI-01-conexoes");
  tecla(SDLK_ESCAPE);
  salvar("EI-01-volta-ficha");
  tecla(SDLK_ESCAPE);
  assert(paraagora_pediu_abrir(&idx) && idx == 0);   // Voltar devolve a pagina do titulo

  explorar_iniciar();
  assert(paraagora_ativo());
  salvar("EI-15");
  tecla(SDLK_LEFT);
  assert(explorar_quer_sair());                       // ESQUERDA na borda pede a barra
  puts("PASS: Para agora pela pagina do titulo.");
  fluxo00_shot_fechar(shot);
  return 0;
}
