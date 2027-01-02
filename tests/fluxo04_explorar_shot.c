// CAPTURAS DO EXPLORAR DA TV nas pranchas F-04 a F-51 (fluxo04.pen, L5BhqP), com
// o catalogo do prototipo Explorar-interativo.html. As artes vem de fora do
// repositorio (<artes>/<chave>-poster.jpg, -cena.jpg, -logo.png).
//
//   <bin> <pasta> <artes> [filtro ...]
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "ilha.h"
#include "logoapp.h"
#include "mapa.h"
#include "paraagora.h"
#include "salvos.h"

extern void ajustes_teste_tema(int tema, int vidro);
enum { P_CLIMAS, P_CLIMA, P_TRILHA, P_RESULTADOS, P_MIX, P_AGORA, P_SALVOS, P_RESPOSTA, P_FICHA };
enum { R_NADA, R_BARRA, R_TIPO, R_ACAO, R_GRADE };

// `arte`: 1 capa, 2 cena, 4 logo.
static const struct { const char *arq, *nome, *gen, *nada; int ano, min; const char *dir, *sin; int arte, visto, serie; } O[] = {
  { "andor", "Andor", "Ficção científica · Aventura · Ação", "", 0, 40, "", "", 3, 0, 1 },
  { "severance", "Ruptura", "Suspense · Mistério · Drama · Ficção científica", "", 0, 50, "", "", 3, 0, 1 },
  { "the-bear", "O Urso", "Comédia · Drama · Família", "", 0, 32, "", "", 3, 0, 1 },
  { "arrival", "A Chegada", "Ficção científica · Drama · Mistério", "", 2016, 116, "Denis Villeneuve", "Quando doze naves surgem na Terra, uma linguista tenta decifrar uma língua que muda sua percepção do tempo.", 7, 0, 0 },
  { "interstellar", "Interestelar", "Ficção científica · Aventura · Drama", "", 2014, 169, "Christopher Nolan", "Um piloto deixa a família para buscar um novo lar para a humanidade. Longe da Terra, cada hora pode custar anos.", 7, 0, 0 },
  { "dune-part-two", "Duna: Parte Dois", "Ficção científica · Aventura", "", 2024, 166, "Denis Villeneuve", "Entre os Fremen, Paul precisa escolher entre a vida que deseja com Chani e o futuro que viu nas areias de Arrakis.", 7, 1, 0 },
  { "blade-runner-2049", "Blade Runner 2049", "Ficção científica · Mistério · Drama", "", 2017, 164, "Denis Villeneuve", "Um segredo enterrado leva o agente K a procurar um antigo caçador de replicantes desaparecido há décadas.", 7, 1, 0 },
  { "nope", "Não! Não Olhe!", "Terror · Mistério · Ficção científica", "", 2022, 130, "Jordan Peele", "Dois irmãos tentam filmar o fenômeno que ronda o céu sobre o rancho da família na Califórnia.", 7, 0, 0 },
  { "oppenheimer", "Oppenheimer", "Drama · História", "", 2023, 180, "Christopher Nolan", "Um físico vê sua trajetória científica e suas escolhas pessoais voltarem à tona em uma audiência decisiva.", 7, 0, 0 },
  { "past-lives", "Vidas Passadas", "Drama · Romance", "", 2023, 106, "Celine Song", "Dois amigos de infância se reencontram em Nova York e imaginam a vida que teriam levado juntos.", 7, 1, 0 },
  { "everything-everywhere-all-at-once", "Tudo em Todo o Lugar ao Mesmo Tempo", "Ficção científica · Comédia · Ação · Família", "", 2022, 139, "Daniel Kwan e Daniel Scheinert", "Uma dona de lavanderia descobre outras versões de si mesma e tenta salvar a relação com a filha.", 7, 0, 0 },
  { "the-batman", "Batman", "Crime · Mistério", "", 2022, 176, "Matt Reeves", "Uma série de enigmas leva o detetive de Gotham a investigar a história de sua própria família.", 7, 0, 0 },
  { "talk-to-me", "Fale Comigo", "Terror", "", 2022, 95, "Danny e Michael Philippou", "Uma brincadeira entre amigos abre uma passagem para o mundo dos espíritos. Mia resolve ficar um pouco mais.", 7, 0, 0 },
  { "barbarian", "Noites Brutais", "Terror · Mistério", "", 2022, 102, "Zach Cregger", "Tess descobre que a casa que alugou em Detroit já está ocupada. O porão esconde algo ainda mais estranho.", 7, 0, 0 },
  { "reservoir-dogs", "Cães de Aluguel", "Crime · Suspense", "", 1992, 99, "Quentin Tarantino", "Após um assalto fracassado, os sobreviventes tentam descobrir quem entregou o grupo.", 7, 0, 0 },
  { "barbie", "Barbie", "Comédia", "", 0, 114, "", "", 1, 1, 0 },
  { "superbad", "Superbad", "Comédia", "", 0, 113, "", "", 1, 0, 0 },
  { "booksmart", "Fora de Série", "Comédia", "", 0, 102, "", "", 1, 0, 0 },
  { "game-night", "A Noite do Jogo", "Comédia · Crime · Suspense", "", 0, 100, "", "", 1, 0, 0 },
  { "palm-springs", "Palm Springs", "Comédia · Romance · Fantasia", "", 0, 90, "", "", 1, 0, 0 },
  { "hot-fuzz", "Chumbo Grosso", "Comédia", "", 0, 121, "", "", 1, 1, 0 },
  { "bridesmaids", "Missão Madrinha de Casamento", "Comédia", "", 0, 125, "", "", 1, 0, 0 },
  { "free-guy", "Free Guy", "Comédia", "", 0, 115, "", "", 1, 0, 0 },
  { "jojo-rabbit", "Jojo Rabbit", "Comédia", "", 0, 108, "", "", 1, 0, 0 },
  { "zombieland", "Zumbilândia", "Comédia · Terror · Ação", "", 0, 88, "", "", 1, 0, 0 },
  { "shaun-of-the-dead", "Todo Mundo Quase Morto", "Comédia", "", 0, 99, "", "", 1, 0, 0 },
  { "the-nice-guys", "Dois Caras Legais", "Comédia · Crime", "", 0, 116, "", "", 1, 0, 0 },
  { "ferris-bueller", "Curtindo a Vida Adoidado", "Comédia", "", 0, 103, "", "", 1, 0, 0 },
  { "knives-out", "Entre Facas e Segredos", "Suspense · Mistério · Crime · Comédia", "", 0, 130, "", "", 1, 0, 0 },
  { "spider-man-no-way-home", "Homem-Aranha: Sem Volta para Casa", "Aventura · Ação · Fantasia", "", 0, 148, "", "", 3, 0, 0 },
  { "smile", "Sorria", "Terror · Suspense", "", 0, 115, "", "", 3, 1, 0 },
};
enum { NO = sizeof O / sizeof *O };
static Fluxo00Shot shot;
static const char *saida; static char **filtro; static int nFiltro;

static int quer(const char *id) {
  if (!nFiltro) return 1;
  for (int i = 0; i < nFiltro; i++) if (strstr(id, filtro[i])) return 1;
  return 0;
}
static void quadros(int n, int ms) {
  while (n-- > 0) {
    Uint32 t = SDL_GetTicks();
    fluxo00_shot_quadro(shot, t);
    paraagora_atualizar((float)ms / 1000.0f, t);
    paraagora_desenhar(t);
    ilha_posicionar(ILHA_POS_PERFIL);
    ilha_relogio_visivel(1);
    ilha_desenhar(t);
  }
}
static void gravar(const char *id) {
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/%s.png", saida, id);
  fluxo00_shot_png(shot, caminho);
  printf("[shot] %s\n", id); fflush(stdout);
}
static void foto(const char *id) { for (int i = 0; i < 60; i++) { quadros(1, 33); SDL_Delay(6); } gravar(id); }
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  paraagora_evento(&e);
}
static const char *id(const char *arq) {
  static char b[4][24]; static int v;
  for (int i = 0; i < NO; i++) if (!strcmp(O[i].arq, arq)) { v = (v + 1) % 4; snprintf(b[v], sizeof b[v], "tt%07d", 1000 + i); return b[v]; }
  assert(!"arte"); return "";
}
static void semear(const char *fix) {
  static CatItem it[NO];
  for (int i = 0; i < NO; i++) {
    CatItem *c = &it[i];
    snprintf(c->imdb, sizeof c->imdb, "tt%07d", 1000 + i);
    snprintf(c->tipo, sizeof c->tipo, O[i].serie ? "series" : "movie");
    snprintf(c->titulo, sizeof c->titulo, "%s", O[i].nome);
    snprintf(c->direcao, sizeof c->direcao, "%s", O[i].dir);
    snprintf(c->genero, sizeof c->genero, "%s · %s", O[i].serie ? "Programa de TV" : "Filme", O[i].gen);
    if (O[i].ano) snprintf(c->meta, sizeof c->meta, "%d · %d min", O[i].ano, O[i].min);
    else snprintf(c->meta, sizeof c->meta, "%d min", O[i].min);
    snprintf(c->sinopse, sizeof c->sinopse, "%s", O[i].sin);
    snprintf(c->poster, sizeof c->poster, "%s/%s-poster.jpg", fix, O[i].arq);
    if (O[i].arte & 2) snprintf(c->backdrop, sizeof c->backdrop, "%s/%s-cena.jpg", fix, O[i].arq);
    if (O[i].arte & 4) snprintf(c->logo, sizeof c->logo, "%s/%s-logo.png", fix, O[i].arq);
    c->progresso = O[i].visto ? 100 : 0;
  }
  cat_definir_tudo(it, NO, NULL, 0);
}
static void salvar(const char *arq, int s) {
  int i = cat_indice_por_imdb(id(arq));
  salvos_definir(cat_item(i), s); cat_definir_na_lista(i, s);
}
static void em(int pag, int reg, int pos) {
  int p, r, o, n;
  paraagora_shot_onde(&p, &r, &o, &n);
  if (p != pag || r != reg || (pos >= 0 && o != pos)) { printf("esperado pag %d reg %d pos %d; veio %d %d %d\n", pag, reg, pos, p, r, o); assert(!"foco"); }
}
static void percursos(void) {
  int t, e, idx, p, r, o, n; MapaObra ob;
  // Barra: sete acoes; Voltar repoe a aba.
  paraagora_shot(P_CLIMAS, -1, NULL, R_GRADE, 0);
  tecla(SDLK_UP); em(P_CLIMAS, R_BARRA, 0);
  tecla(SDLK_UP); assert(paraagora_pediu_relogio());
  for (int i = 0; i < 9; i++) tecla(SDLK_RIGHT);
  em(P_CLIMAS, R_BARRA, 6);
  tecla(SDLK_LEFT); tecla(SDLK_RETURN); em(P_AGORA, R_GRADE, 0);
  tecla(SDLK_RIGHT); tecla(SDLK_UP); em(P_AGORA, R_ACAO, 0); tecla(SDLK_RIGHT); em(P_AGORA, R_ACAO, 1);
  tecla(SDLK_DOWN); em(P_AGORA, R_GRADE, 1);           // Baixo volta a mesma capa
  tecla(SDLK_RETURN); em(P_FICHA, R_ACAO, 0);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); quadros(30, 33); em(P_TRILHA, R_ACAO, 0);
  tecla(SDLK_RIGHT); em(P_TRILHA, R_GRADE, 0); tecla(SDLK_LEFT); em(P_TRILHA, R_ACAO, 0);
  tecla(SDLK_RETURN); em(P_FICHA, R_ACAO, 1);          // Ver ficha volta a ficha de onde veio
  tecla(SDLK_ESCAPE); em(P_AGORA, R_GRADE, 1);
  tecla(SDLK_ESCAPE); em(P_CLIMAS, R_BARRA, 5);
  tecla(SDLK_ESCAPE); assert(paraagora_quer_sair());
  // Resultados: Esquerda leva a acao; o limite tem volta.
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_RETURN); em(P_RESULTADOS, R_GRADE, 0);
  tecla(SDLK_DOWN); em(P_RESULTADOS, R_GRADE, 6); tecla(SDLK_LEFT); em(P_RESULTADOS, R_ACAO, 0);
  tecla(SDLK_RIGHT); em(P_RESULTADOS, R_GRADE, 0); tecla(SDLK_LEFT);
  tecla(SDLK_RETURN); em(P_RESULTADOS, R_ACAO, 0); paraagora_shot_onde(&p, &r, &o, &n); assert(n == 0);
  tecla(SDLK_RETURN); paraagora_shot_onde(&p, &r, &o, &n); assert(n == 12);
  // Mix: trocar o tipo conserva o foco nele.
  paraagora_abrir_aba(4, 0); em(P_MIX, R_ACAO, 0);
  tecla(SDLK_UP); em(P_MIX, R_TIPO, 0); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); em(P_MIX, R_TIPO, 2);
  paraagora_shot_onde(&p, &r, &o, &n); assert(n == 3);
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_RETURN);
  // Pela pagina do titulo: Ver conexoes em foco; Voltar pede a pagina.
  assert(mapa_obra_do_catalogo(cat_indice_por_imdb(id("arrival")), &ob));
  assert(paraagora_abrir_obra(&ob, NULL, 0, 0)); em(P_FICHA, R_ACAO, 1);
  tecla(SDLK_ESCAPE); assert(paraagora_pediu_abrir(&idx, &t, &e) && idx == cat_indice_por_imdb(id("arrival")) && !t && !e);
  assert(paraagora_abrir_obra(&ob, "Mist\xc3\xa9rio", 1, 9648)); quadros(10, 33); em(P_TRILHA, R_ACAO, 0);
  tecla(SDLK_ESCAPE); assert(paraagora_pediu_abrir(&idx, &t, &e));
  // Teclas ao acaso: o foco nunca se perde e a pilha nunca estoura.
  { static const SDL_Keycode K[6] = { SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN, SDLK_RETURN, SDLK_ESCAPE };
    unsigned s = 11;
    paraagora_iniciar();
    for (int i = 0; i < 20000; i++) {
      s = s * 1664525u + 1013904223u;
      tecla(K[(s >> 12) % 12 < 10 ? (s >> 12) % 5 : 5]);
      paraagora_atualizar(0.033f, SDL_GetTicks());
      paraagora_quer_sair(); paraagora_pediu_relogio(); paraagora_pediu_abrir(&idx, NULL, NULL); paraagora_pediu_salvar(&idx);
      paraagora_shot_onde(&p, &r, &o, &n);
      assert(r != R_NADA);
      if (r == R_GRADE && p != P_CLIMAS) assert(o >= 0 && o < n);
    } }
  puts("PASS: percursos do Explorar");
}
#define CENA(n) if (quer(n))
#define VER(n, ...) CENA(n) { paraagora_shot(__VA_ARGS__); foto(n); }

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(argc > 2 && dir && *dir);
  saida = argv[1]; filtro = argv + 3; nFiltro = argc - 3;
  dados_iniciar(dir);
  assert(dados_gravar("ajustes.txt", "idioma 0\nlayout 2\n"));
  ajustes_dir(dir);
  shot = fluxo00_shot_iniciar("fluxo04-explorar");
  gfx_icones_dir("deploy/app/art"); logoapp_iniciar("deploy/app/art");
  ajustes_teste_tema(0, 1);
  salvos_iniciar();
  CENA("F-07") { paraagora_iniciar(); paraagora_shot(P_CLIMAS, -1, NULL, 0, 0); foto("F-07"); }
  semear(argv[2]);
  paraagora_iniciar();
  CENA("percursos") percursos();
  VER("F-06", P_CLIMAS, -1, NULL, R_GRADE, 2)
  { static const char *N[7] = { "F-22", "F-38", "F-04", "F-39", "F-05", "F-40", "F-41" };
    for (int i = 0; i < 7; i++) VER(N[i], P_CLIMAS, -1, NULL, R_BARRA, i) }
  for (int i = 0; i < MAPA_CLIMA_N; i++) { char n[24]; snprintf(n, sizeof n, "F-08-%02d", i); VER(n, P_CLIMA, i, NULL, 0, 0) }
  VER("F-10", P_TRILHA, -1, id("arrival"), 0, 0)
  VER("F-31", P_TRILHA, -1, id("arrival"), R_GRADE, 1)
  { static const char *N[3] = { "F-12", "F-50", "F-51" };
    for (int i = 0; i < 3; i++) CENA(N[i]) { paraagora_shot(P_TRILHA, -1, id("arrival"), 0, 0); paraagora_shot_trilha(i + 1); foto(N[i]); } }
  VER("F-13", P_TRILHA, -1, id("spider-man-no-way-home"), 0, 0)
  CENA("F-11") { paraagora_shot(P_TRILHA, -1, id("arrival"), R_GRADE, 0); quadros(4, 33); tecla(SDLK_RETURN); quadros(20, 33);
    tecla(SDLK_RIGHT); tecla(SDLK_RETURN); quadros(20, 33); tecla(SDLK_RIGHT); foto("F-11"); }
  VER("F-14", P_RESULTADOS, 1, NULL, 0, 0)
  VER("F-16", P_RESULTADOS, 2, NULL, 0, 0)
  VER("F-15", P_RESULTADOS, 3, NULL, 0, 0)
  CENA("F-17") { paraagora_shot(P_RESULTADOS, 1, NULL, R_ACAO, 0); tecla(SDLK_RETURN); foto("F-17"); }
  VER("F-18", P_MIX, 4, NULL, 0, 0)
  CENA("F-19") { paraagora_shot(P_MIX, 4, NULL, R_ACAO, 0); tecla(SDLK_RETURN); foto("F-19"); }
  CENA("F-20") { paraagora_shot(P_MIX, 4, NULL, R_ACAO, 1); tecla(SDLK_RETURN); foto("F-20");
    tecla(SDLK_RETURN); foto("F-45"); assert(paraagora_ilha_desfazer()); quadros(4, 33); tecla(SDLK_RETURN); }
  VER("F-21", P_MIX, 4, NULL, R_GRADE, 4)
  VER("F-30", P_AGORA, 5, NULL, R_GRADE, 2)
  VER("F-48", P_AGORA, 5, NULL, R_GRADE, 9)
  VER("F-33", P_SALVOS, 6, NULL, 0, 0)
  salvar("past-lives", 1); SDL_Delay(1100); salvar("blade-runner-2049", 1); SDL_Delay(1100); salvar("arrival", 1);
  VER("F-32", P_SALVOS, 6, NULL, 0, 0)
  VER("F-35", P_FICHA, -1, id("arrival"), R_ACAO, 2)
  salvar("arrival", 0);
  VER("F-34", P_FICHA, -1, id("arrival"), 0, 0)
  VER("F-43", P_FICHA, -1, id("andor"), 0, 0)
  CENA("mov") {   // a capa vira ficha e volta: um quadro a cada 60 ms
    char n[32];
    paraagora_shot(P_RESULTADOS, 2, NULL, R_GRADE, 3); quadros(60, 33);
    tecla(SDLK_RETURN);
    for (int i = 0; i < 9; i++) { quadros(1, 60); snprintf(n, sizeof n, "mov-ida-%d", i); gravar(n); }
    quadros(20, 33); tecla(SDLK_ESCAPE);
    for (int i = 0; i < 7; i++) { quadros(1, 60); snprintf(n, sizeof n, "mov-volta-%d", i); gravar(n); }
  }
  puts("[shot] fim");
  fluxo00_shot_fechar(shot);
  return 0;
}
