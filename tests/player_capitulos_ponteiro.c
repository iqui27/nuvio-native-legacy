// feat/mkv-chapters-all-platforms: a fileira de capitulos com PONTEIRO (Magic
// Remote da LG) e DEDO (Android Mobile). Player real, desenho real; o toque e
// injetado por ponteiro_teste_toque e os alvos lidos de ponteiro_teste_lista —
// chamar o `ativar` de um alvo e exatamente o que o clique faz.
// O ajuste "Capitulos" e por TV e nasce desligado: o teste o liga.
static int capitulosLigados(void) { return 1; }
#define ajustes_capitulos capitulosLigados
// Video de mentira (so vale com comVideo = 1): posicao fixa e buscas anotadas.
#define video_pos teste_video_pos
#define video_pronto teste_video_pronto
#define video_pausar teste_video_pausar
#define video_buscar teste_video_buscar
#define video_url_atual teste_video_url
#include "../src/player.c"
#undef ajustes_capitulos
static double videoEm, buscaEm;
static int buscas;
double teste_video_pos(void) { return videoEm; }
int teste_video_pronto(void) { return 1; }
void teste_video_pausar(int p) { (void)p; }
void teste_video_buscar(double s) { buscas++; buscaEm = s; }
const char *teste_video_url(void) { return "http://127.0.0.1/filme"; }   // sem sonda de rede
#include <assert.h>

static int falhas;
static void ok(int c, const char *o) { printf("  %-64s %s\n", o, c ? "ok" : "FALHOU"); if (!c) falhas++; }

static void quadro(Uint32 t) {
  ponteiro_quadro(t);
  desenharOsdCorpo(t, 1, 1, NULL);
  ponteiro_desenhar();
}
static void quadros(Uint32 *t, int n) { while (n-- > 0) { *t += 16; quadro(*t); } }

// Alvos da fileira no ultimo quadro fechado.
typedef struct { int n, nome, cortados; const PonteiroAlvo *chip[MKV_MAX_CAPS]; } Alvos;
static Alvos alvos(void) {
  const PonteiroAlvo *v;
  int n = ponteiro_teste_lista(&v), i;
  Alvos a; memset(&a, 0, sizeof a);
  for (i = 0; i < n; i++) {
    if (v[i].ativar == ponteiroAbrirCapitulos) a.nome++;
    if (v[i].ativar == ponteiroCapitulo && v[i].a >= 0 && v[i].a < MKV_MAX_CAPS) {
      a.chip[v[i].a] = &v[i]; a.n++;
      if (!v[i].b) a.cortados++;
    }
  }
  return a;
}

int main(void) {
  static const MkvCap caps[] = {
    { 0, "Prologue" }, { 85, "Opening Theme Song" }, { 175, "Part A - The Long Road Home" },
    { 420, "Eyecatch" }, { 430, "Part B - Somewhere Beyond the Hills" }, { 700, "Part C - Return" },
    { 1050, "Ending Theme Song" }, { 1140, "Post-Credits Scene" }, { 1200, "Next Episode Preview" },
    { 1260, "Extra - Studio Commentary" }, { 1320, "Extra - Behind the Scenes" },
  };
  MkvCap c[MKV_MAX_CAPS];
  int n, i;
  Uint32 t = 1000;
  Alvos a;

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_Window *w = SDL_CreateWindow("caps", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  gfx_opacidade_grupo = 0;
  assert(txt_iniciar("deploy/app", 1));   // largura real dos nomes: a fileira passa da barra
  ponteiro_iniciar();
  ponteiro_teste_toque(1);   // Android Mobile: alvos existem sem cursor

  aberto = visivel = 1; entrada = anim = cheio = fileira = 1;
  comVideo = 0; canalSessao = 0; duracaoSeg = 1440; duracaoReal = 1; posSeg = 100;
  barraFoco = 1; ultimoInput = t;
  capmkv_aplicar(caps, (int)(sizeof caps / sizeof *caps));
  n = capitulosDoArquivo(c, MKV_MAX_CAPS);
  assert(n == (int)(sizeof caps / sizeof *caps));

  puts("capitulos/ponteiro: fileira fechada");
  quadros(&t, 4);
  a = alvos();
  ok(a.nome == 1, "nome do capitulo acima da barra e um alvo");
  ok(a.n == 0, "fileira fechada: nenhum chip recebe toque");
  { // O nome e registrado depois da barra (ganha na sobreposicao): tocar no
    // trilho debaixo dele tem de continuar buscando, nao abrir a fileira.
    const PonteiroAlvo *v; int nv = ponteiro_teste_lista(&v), j, barra = -1, perdeu = 0;
    for (j = 0; j < nv; j++) if (v[j].ativar == ponteiroBuscar) barra = j;
    assert(barra >= 0);
    for (j = 0; j < nv; j++)
      if (v[j].ativar == ponteiroAbrirCapitulos) {
        float x, yTrilho = v[barra].y + v[barra].h * 0.5f - 3.0f;   // topo do trilho de 6 px
        for (x = v[j].x; x < v[j].x + v[j].w; x += 8.0f) {
          if (x < v[barra].x || x >= v[barra].x + v[barra].w) continue;   // folga alem da ponta da barra
          int k = ponteiro_achar(v, nv, x, yTrilho), k2 = ponteiro_achar(v, nv, x, yTrilho + 5.0f);
          if (k != barra || k2 != barra) perdeu = 1;
        }
      }
    ok(!perdeu, "tocar no trilho debaixo do nome busca (o nome nao cobre a barra)");
  }

  puts("capitulos/ponteiro: tocar no nome abre a fileira");
  ponteiroAbrirCapitulos(0, 0);
  ok(capFoco == 1 && capSel == 1, "abriu no capitulo que toca (Opening em 100 s)");
  ok(capHeldCap == 1 && capPos == 1.0f, "o centro segura o quadro de agora, sem deslizar ao abrir");
  quadros(&t, 60);   // a mola chega
  a = alvos();
  ok(a.nome == 0, "aberta: o nome deixa de ser alvo");
  ok(a.n >= 3 && a.n <= 5, "cartoes visiveis (o centro e ate dois de cada lado) sao alvos");
  ok(a.chip[1] && a.chip[1]->w > 380.0f, "o cartao do centro tem 384 px");
  ok(a.chip[2] && a.chip[2]->w > 300.0f && a.chip[2]->w < 308.0f, "ao lado do centro: 304 px");
  ok(a.chip[3] && a.chip[3]->w > 276.0f && a.chip[3]->w < 284.0f, "o de fora: 280 px");
  for (i = 0; i < n; i++)
    if (a.chip[i]) ok(a.chip[i]->focar != NULL && a.chip[i]->b == 1, "passar por cima foca, clicar busca");

  puts("capitulos/ponteiro: passar por cima foca e a fileira desliza");
  a.chip[2]->focar(2, 1);
  ok(capSel == 2 && posSeg == 100.0f && capFoco == 1, "foco no 2, sem busca");
  quadros(&t, 2);
  ok(capPos > 1.0f && capPos < 2.0f, "capPos a caminho do 2 (desliza)");
  quadros(&t, 60);
  ok(capPos > 1.99f, "assentou no 2");
  ok(capHeldCap == -1, "saiu do capitulo: o quadro segurado e solto");

  puts("capitulos/ponteiro: clicar num cartao busca o comeco e fecha");
  a = alvos();
  assert(a.chip[3]);
  a.chip[3]->ativar(3, 1);
  ok(posSeg == (float)c[3].inicio && capFoco == 0, "busca o capitulo e fecha a fileira");

  puts("capitulos/teclas: OK busca (mesmo caminho), so no OK");
  ponteiroAbrirCapitulos(0, 0);
  { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN;
    for (i = 0; i < 3; i++) { e.key.keysym.sym = SDLK_RIGHT; player_evento(&e); }
    ok(posSeg == (float)c[3].inicio && capSel == 6, "DIREITA so move o foco, nao busca");
    e.key.keysym.sym = SDLK_RETURN; player_evento(&e); }
  ok(posSeg == 1050.0f && capFoco == 0, "OK no Ending: 1050 s");

  puts("capitulos/teclas: CIMA durante a busca abre a fileira; OK confirma o capitulo");
  { static const MkvCap fora[] = { { 0, "A" }, { 604, "B" }, { 754, "C" } };   // fora da grade de 10 s
    // {onde esta o video, DIREITAs na fileira, inicio do capitulo}
    static const struct { double de; int direita; double alvo; } casos[] = {
      { 590.0, 1, 604.0 },   // a grade levaria para 600, no capitulo anterior
      { 752.0, 0, 754.0 },   // perto do cartao de 750: nao buscava nada
    };
    SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN;
    capmkv_zerar(); capmkv_aplicar(fora, 3);
    comVideo = 1;
    for (i = 0; i < 2; i++) {
      int k;
      barraFoco = 1; tocando = 1; videoEm = casos[i].de; posSeg = (float)videoEm; buscas = 0;
      e.key.keysym.sym = SDLK_RIGHT; player_evento(&e);
      ok(scrubbing == 1, "buscando");
      e.key.keysym.sym = SDLK_UP; player_evento(&e);
      ok(capFoco == 1 && scrubbing == 1, "CIMA abre a fileira e a busca fica de pe");
      e.key.keysym.sym = SDLK_RIGHT;
      for (k = 0; k < casos[i].direita; k++) player_evento(&e);
      e.key.keysym.sym = SDLK_RETURN; player_evento(&e);
      ok(capFoco == 0 && scrubbing == 0 && posSeg == (float)casos[i].alvo, "OK: vai para o comeco do capitulo");
      ok(buscas == 1 && buscaEm == casos[i].alvo, "uma unica busca, no inicio exato");
      ok(seguraTile < 0.0, "sem quadro de pouso segurado");
    }
    // O avanco seguinte e um avanco comum: volta a pousar na grade.
    barraFoco = 1; videoEm = 590.0; posSeg = 590.0f; buscas = 0;
    e.key.keysym.sym = SDLK_RIGHT; player_evento(&e);
    e.key.keysym.sym = SDLK_RETURN; player_evento(&e);
    ok(buscas == 1 && fmod(seguraTile, 10.0) == 0.0, "o avanco seguinte usa a grade de novo");
    comVideo = 0; tocando = 0; seguraTile = -1.0; }

  puts("capitulos/ponteiro: arquivo sem capitulos depois de um com");
  capmkv_zerar();
  quadros(&t, 4);
  a = alvos();
  ok(a.nome == 0 && a.n == 0 && capFoco == 0, "nenhum alvo, fileira fechada");

  puts("capitulos/fileira: lista encolhe com a fileira aberta");
  { static const MkvCap tres[] = { { 0, "Intro" }, { 90, "Main" }, { 1300, "Credits" } };
    capmkv_aplicar(caps, (int)(sizeof caps / sizeof *caps));
    quadros(&t, 2);
    ponteiroAbrirCapitulos(0, 0);
    capSel = n - 1;
    quadros(&t, 60);   // a mola chega: cartoes viram alvos
    capmkv_zerar(); capmkv_aplicar(tres, 3);   // outro arquivo, 3 capitulos
    quadros(&t, 2);
    a = alvos();
    ok(capSel >= 0 && capSel < 3, "o indice volta para dentro da lista nova");
    ok(a.n > 0 && a.n <= 3, "so cartoes da lista nova sao alvos"); }

  SDL_Quit();
  printf("%s\n", falhas ? "FALHOU" : "player_capitulos_ponteiro: ok");
  return falhas ? 1 : 0;
}
