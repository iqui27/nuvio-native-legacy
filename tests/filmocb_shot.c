// Ficha da pessoa no Cinema B (CF-06..CF-11 / CS-01..CS-06): a mesma pessoa
// ficticia de filmografia_shot, mas com filmo.c no caminho do Cinema B
// (detail_cinema_b() = 1 so neste binario). Grava um PNG por aba.
// Uso: bash tests/filmocb_shot.sh <dir de saida>
#define detail_cinema_b shot_cinema_b
#include "../src/filmo.c"
#undef detail_cinema_b
int shot_cinema_b(void) { return 1; }
#include "filmodados.h"
#include "pessoa.h"
#include "dados.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "ilha.h"
#include "js.h"
#include "idioma.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <OpenGL/gl.h>
#include "j4_proof.h"
static FdFicha fixture;
void fd_abrir(void) {}
void fd_atualizar(void) {}
const FdFicha *fd_ficha(void) { return &fixture; }
void fd_enriquecer(int i) { (void)i; }
int fd_preparado(int i) { return i >= 0 && i < fixture.n; }
int fd_quiz(int i,FmQuiz *q) { (void)i;(void)q;return 0; }
int fd_tentativas(int i) { (void)i;return 2; }
void fd_falhou(int i) { (void)i; }
int fd_marcar(int i,int como,int release,int remover) { (void)i;(void)como;(void)release;(void)remover;return 0; }
void fd_seguir(void) { fixture.seguindo=!fixture.seguindo; }
void fd_sobre(void) {}
const char *fd_aviso(void) { return ""; }
static Uint32 proof_now;
static void load_fixture(void) {
  FILE *f=fopen(getenv("FILMO_FIXTURE"),"rb");assert(f);
  assert(!fseek(f,0,SEEK_END));long n=ftell(f);rewind(f);
  char *json=calloc(1,(size_t)n+1);assert(json);assert(fread(json,1,(size_t)n,f)==(size_t)n);fclose(f);
  assert(pessoa_ler(1204418,json,"2026-10-13"));
  fixture.pessoa=pessoa_id();fixture.n=pessoa_n_creditos();fixture.pronto=1;
  memcpy(fixture.c,pessoa_creditos(),fixture.n*sizeof *fixture.c);
  const char *p=js_array(json,NULL,"entries");
  while(p){const char *end=js_fim(p);int id=(int)js_num(p,end,"id",0),i=0;
    while(i<fixture.n&&fixture.c[i].tmdb!=id)i++;assert(i<fixture.n);
    FmCredito *c=fixture.c+i;FmEstado *s=fixture.st+i;
    c->ruido=(int)js_num(p,end,"noise",0);c->eps=(int)js_num(p,end,"eps",0);c->epsTotal=(int)js_num(p,end,"epsTotal",0);
    char state[24]="";js_texto(p,end,"state",state,sizeof state);
    s->estado=c->proximo?FM_EM_BREVE:!strcmp(state,"seen")?FM_VISTO:!strcmp(state,"progress")?FM_ANDA:FM_NAO;
    s->pct=s->estado==FM_VISTO?100:(int)js_num(p,end,"pct",0);s->epsVistos=c->eps*s->pct/100;
    p=js_prox(end);
  }
  p=js_array(json,NULL,"awards");
  while(p&&fixture.np<FD_LINHAS){const char *end=js_fim(p);FdLinha *a=fixture.premios+fixture.np++;
    js_texto(p,end,"name",a->nome,sizeof a->nome);a->ano=(int)js_num(p,end,"year",0);snprintf(a->rel,sizeof a->rel,"%s",strstr(a->nome,"indicação")?"Indicação":"Prêmio");p=js_prox(end);}
  FmResumo sum;fm_resumo(fixture.c,fixture.st,fixture.n,&sum);assert(sum.visto==13&&sum.andamento==1&&sum.total==41);
  free(json);
}
static void fixture_art(void) {
  FmCredito *c=(FmCredito *)pessoa_creditos();
  for(int i=0;i<pessoa_n_creditos();i++) {
    snprintf(c[i].poster,sizeof c[i].poster,"deploy/app/art/poster/%02d.jpg",i%40);
    snprintf(fixture.c[i].poster,sizeof fixture.c[i].poster,"%s",c[i].poster);
    tex_obter(c[i].poster);
  }
  // This fictional person has no portrait: hero uses the selected rose accent.
  int ready=0;
  for(int attempt=0;attempt<20&&!ready;attempt++){
    j4_art_ready();ready=1;
    for(int i=0;i<fixture.n;i++)ready&=tex_obter(fixture.c[i].poster)!=0;
  }
  assert(ready);
}
static Uint32 agora;
static void key(SDL_Keycode k) { SDL_Event e = { 0 }; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; filmo_evento(&e); }
static void passo(float dt) { agora += (Uint32)(dt * 1000); filmo_atualizar(dt); }
static void desenho(void) { ilha_relogio_visivel(1); ilha_posicionar(1); filmo_desenhar(1); ilha_desenhar(agora); }
static void shot(const char *dir, const char *nome) {
  for (int i = 0; i < 160; i++) j4_frame(.01f, passo, desenho);
  j4_art_ready(); txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); glClear(GL_COLOR_BUFFER_BIT); desenho();
  unsigned char *px = malloc(1920 * 1080 * 4); assert(px);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32); assert(s);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, px + (1079 - y) * 1920 * 4, 1920 * 4);
  char p[700]; snprintf(p, sizeof p, "%s/%s.png", dir, nome); assert(!IMG_SavePNG(s, p)); puts(p);
  SDL_FreeSurface(s); free(px);
}
int main(int argc, char **argv) {
  assert(argc == 2);
  dados_iniciar(NULL);
  { char aj[80]; snprintf(aj, sizeof aj, "idioma %d\n", IDIOMA_PT); assert(dados_gravar("ajustes.txt", aj)); }
  ajustes_dir(dados_dir());
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1"); assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_Window *win = SDL_CreateWindow("filmocb", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(win && SDL_GL_CreateContext(win));
  GLuint tex, fbo; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(256);
  { char *art = realpath("deploy/app/art", NULL); assert(art); gfx_icones_dir(art); free(art); }
  assert(!strcmp(idioma_iso(ajustes_idioma()), "pt"));
  load_fixture(); fixture_art(); filmo_abrir();
  shot(argv[1], "historia");
  key(SDLK_UP);
  for (int i = 0; i < 3; i++) key(SDLK_RIGHT);
  assert(filmo_aba() == 3);
  // Abas ↓ fila (zona 7, no proximo a ver) ← cartaz visto ↓ Continuar → Ja vi.
  key(SDLK_DOWN);
  assert(fcZona == 7 && fcCqCol >= 0);
  { int c0 = fcCqCol; key(SDLK_LEFT); assert(fcCqCol == c0 - 1 || c0 == 0); }
  shot(argv[1], "conquistas-fila");
  key(SDLK_DOWN); assert(fcZona == 1 && fcAcao == 0);
  shot(argv[1], "conquistas");
  key(SDLK_RIGHT); shot(argv[1], "conquistas-javi");
  key(SDLK_UP); assert(fcZona == 7); key(SDLK_UP); assert(fcZona == 0);
  key(SDLK_DOWN); key(SDLK_DOWN); key(SDLK_RIGHT);
  // Filmografia (Todas) e Sobre, pela prancha inteira (CS-02, CS-05).
  key(SDLK_UP); fcTrocarAba(1); fcZona = 2; fcCol = 0; filtro.papel = FM_P_TODOS; shot(argv[1], "filmografia");
  fcTrocarAba(2); fcZona = 1; shot(argv[1], "sobre");
  // Filmografia por papel (CF-07/08/09).
  fcTrocarAba(1); fcZona = 1; fcCol = 2;
  for (int p = FM_P_ATUA; p < FM_P_N; p++) printf("papel %d: %d\n", p, fcPapelN(&fixture, p));
  filtro.papel = FM_P_ATUA; shot(argv[1], "papel-atuacao");
  key(SDLK_DOWN); for (int i = 0; i < 12; i++) key(SDLK_DOWN);
  assert(fcZona == 6); shot(argv[1], "papel-outros");
  // A pessoa da amostra tem 2 roteiros: tira um para ver o resultado unico (CF-08).
  for (int i = 0, k = 0; i < fixture.n; i++)
    if (!fixture.c[i].ruido && !fixture.c[i].proximo && (fixture.c[i].papeis & FM_ROT) && k++ == 0) fixture.c[i].papeis &= ~FM_ROT;
  for (int p = FM_P_DIR; p < FM_P_N; p++) if (fcPapelN(&fixture, p) == 1) {
    filtro.papel = p; fcZona = 1; fcCol = 2; key(SDLK_DOWN);
    shot(argv[1], "papel-unico"); key(SDLK_RETURN); assert(pedido >= 0); break; }
  puts("PASS filmocb_shot");
  return 0;
}
