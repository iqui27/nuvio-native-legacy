// Exercise the public trail entry without GL or network. Reuse the existing
// account/profile storage and clock doubles from achievement regressions.
#define main conquistas_regressao_main
#include "conquistas_regressao.c"
#undef main
#include "conquistas.h"
#include "trilhas.h"
#include "visto.h"

static int marcou;
int ajustes_animacoes_reduzidas(void) { return 1; }
int visto_destinos(void) { return 0; }
int visto_titulo(const char *id, const char *tipo, const int *temps, int n, int visto, int destinos) {
  assert(id && !strcmp(id, "tt0020629") && !strcmp(tipo, "movie"));
  assert(!temps && !n && !destinos && visto);
  marcou++;
  return 1;
}
static void tecla_trilha(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  trilhas_evento(&e);
}
int main(void) {
  prog_definir_relogio(relogio);
  cat_historico_contexto(conta, perfil);
  assert(!conquistas_abrir_trilha(NULL));
  assert(!conquistas_abrir_trilha("trilha:missing"));
  // This assertion fails on the original stub, before any subsequent checks.
  assert(conquistas_abrir_trilha("trilha:oscar-melhor-filme"));
  assert(trilhas_aberta() && trilhas_passos() == 98 && trilhas_vistos() == 0 && trilhas_passo() == 0);
  assert(!cqd_trilhas_de("tt0018578", "series", NULL, 0));
  const CqTrilha *oscar=cqd_trilha_buscar("oscar-melhor-filme");
  for(int i=0;i<oscar->n;i++) { char url[512]; assert(trilhas_poster(&oscar->p[i],url,sizeof url)); assert(strstr(url,oscar->p[i].imdb)); }
  // Os botoes ficam acima da fileira: assistir, visto, proximo, cristal.
  tecla_trilha(SDLK_UP); assert(trilhas_foco()==4);
  tecla_trilha(SDLK_UP); assert(trilhas_foco()==4);
  tecla_trilha(SDLK_RIGHT); assert(trilhas_foco()==5);
  tecla_trilha(SDLK_RIGHT); assert(trilhas_foco()==2);
  tecla_trilha(SDLK_RIGHT); assert(trilhas_foco()==3);
  tecla_trilha(SDLK_RIGHT); assert(trilhas_foco()==3);
  tecla_trilha(SDLK_RETURN);
  char chave[CQ_CHAVE_MAX + 1];
  assert(!trilhas_aberta() && trilhas_pediu_conquistas(chave, sizeof chave));
  assert(!strcmp(chave, "trilha:oscar-melhor-filme"));
  assert(!trilhas_pediu_conquistas(chave, sizeof chave));
  assert(conquistas_abrir_trilha(chave));
  tecla_trilha(SDLK_UP);
  tecla_trilha(SDLK_RIGHT);
  tecla_trilha(SDLK_LEFT); assert(trilhas_foco()==4);
  tecla_trilha(SDLK_LEFT); assert(trilhas_foco()==4);
  tecla_trilha(SDLK_RIGHT); tecla_trilha(SDLK_DOWN); assert(trilhas_foco()==100);
  for(int i=0;i<97;i++) { tecla_trilha(SDLK_RIGHT); assert(trilhas_passo()==i+1); }
  for(int i=97;i>0;i--) tecla_trilha(SDLK_LEFT);
  tecla_trilha(SDLK_DOWN); assert(trilhas_foco()==100);
  tecla_trilha(SDLK_UP); tecla_trilha(SDLK_RIGHT); assert(trilhas_foco()==5);
  tecla_trilha(SDLK_LEFT); tecla_trilha(SDLK_DOWN); assert(trilhas_foco()==100);
  tecla_trilha(SDLK_ESCAPE);
  cqd_concluir_local("tt0018578");
  cat_historico_definir_id("tt0019729", "movie", 1);
  assert(conquistas_abrir_trilha("trilha:oscar-melhor-filme"));
  assert(trilhas_vistos() == 2 && trilhas_passo() == 2);
  tecla_trilha(SDLK_RETURN);
  CqPasso p;
  assert(trilhas_pediu_titulo(&p) && !strcmp(p.imdb, "tt0020629"));
  assert(!trilhas_pediu_titulo(&p));
  trilhas_voltar_do_titulo();
  assert(trilhas_aberta() && trilhas_passo() == 2);
  tecla_trilha(SDLK_UP); tecla_trilha(SDLK_RIGHT); tecla_trilha(SDLK_RETURN);
  assert(marcou == 1 && trilhas_vistos() == 3);
  tecla_trilha(SDLK_ESCAPE);
  assert(trilhas_abrir_titulo("tt30144839", "movie"));
  assert(trilhas_passo() == 97 && trilhas_primeiro_visivel() == 93);
  tecla_trilha(SDLK_RETURN);
  assert(trilhas_pediu_titulo(&p) && !strcmp(p.imdb,"tt30144839"));
  trilhas_voltar_do_titulo();
  tecla_trilha(SDLK_UP); tecla_trilha(SDLK_RIGHT); tecla_trilha(SDLK_RIGHT); tecla_trilha(SDLK_RETURN);
  assert(trilhas_pediu_titulo(&p) && !strcmp(p.imdb,"tt0021746"));
  trilhas_voltar_do_titulo();
  tecla_trilha(SDLK_ESCAPE);
  // International trail uses the same durable completion ledger.
  const CqTrilha *internacional = cqd_trilha_buscar("oscar-filme-internacional");
  assert(internacional && internacional->n == 78);
  cqd_concluir_local(internacional->p[0].imdb);
  assert(conquistas_abrir_trilha(internacional->id));
  assert(trilhas_vistos() >= 1 && trilhas_passo() >= 1);
  tecla_trilha(SDLK_ESCAPE);
  perfil = 2; cat_historico_contexto(conta, perfil);
  assert(conquistas_abrir_trilha("trilha:oscar-melhor-filme"));
  assert(trilhas_vistos() == 0 && trilhas_passo() == 0);
  struct timespec t0,t1;
  clock_gettime(CLOCK_MONOTONIC,&t0);
  for(int i=0;i<100;i++) assert(trilhas_abrir("oscar-melhor-filme"));
  clock_gettime(CLOCK_MONOTONIC,&t1);
  printf("Trail open average: %.3f ms (100 local opens; no network)\n",((t1.tv_sec-t0.tv_sec)*1e9+t1.tv_nsec-t0.tv_nsec)/1e8);
  puts("PASS: trail open/resume, durable history, all steps, contextual title and profile isolation");
  return 0;
}
