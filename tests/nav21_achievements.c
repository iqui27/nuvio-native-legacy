#include "nav21.h"
#include "../src/conquistas.c"
static int scene;
static void openFixture(void) {
  conquistas_teste_esquecer();conquistas_abrir();
  if(scene==1){foco=B_FAMS;ok();}
  if(scene==2){foco=C_CARD0;ok();}
}
static void stepFixture(float dt){conquistas_atualizar(dt,SDL_GetTicks());}
static void drawFixture(void){
  conquistas_desenhar(SDL_GetTicks());
  Item items[MAX_ITENS];int n=montar(items);for(int i=0;i<n;i++)nav21_target(items[i].id,items[i].r);
  // Include off-screen cards in the reachability graph, just as in Filmography.
  if(view==V_HUB && hubSub==HUB_CONQUISTAS) {
    for(int i=0;i<nvis;i++) {
      int row=i/colunas;
      if(row<topo || row>=topo+linhasVis) nav21_target(C_CARD0+i,r_card(i));
    }
  }
}
static void selectFixture(int i){foco=i;garantir_visivel();guardar_foco();}
// Horizontal navigation stays in its row, even when a diagonal target is closer.
static int ownsArrow(SDL_Keycode key) {
  return view == V_HUB && hubSub == HUB_CONQUISTAS && (key == SDLK_LEFT || key == SDLK_RIGHT);
}

static void checkRow(const int *ids, int count) {
  for (int i = 0; i < count; ++i) {
    for (int step = -1; step <= 1; step += 2) {
      openFixture();
      selectFixture(ids[i]);
      SDL_Event event = {.type = SDL_KEYDOWN};
      event.key.keysym.sym = step < 0 ? SDLK_LEFT : SDLK_RIGHT;
      conquistas_evento(&event);
      int next = i + step;
      int expected = next < 0 || next >= count ? ids[i] : ids[next];
      char path[80];
      snprintf(path, sizeof path, "From %d, %s", ids[i], step < 0 ? "Left" : "Right");
      nav21_expect("Achievements/grid", path, foco, expected);
      if (ids[i] == T_HUB_CONQ && step < 0)
        nav21_expect("Achievements/tabs", "Achievements, Left: Journeys", hubSub, HUB_JORNADAS);
    }
  }
}

static void checkGridRows(void) {
  scene = 0;
  const int header[] = {T_HUB_JOR, T_HUB_CONQ, B_FAMS};
  const int filters[] = {T_ABA0, T_ABA0 + 1, T_ABA0 + 2, T_ABA0 + 3, T_ABA0 + 4, B_ORDEM};
  const int cards[] = {C_CARD0, C_CARD0 + 1, C_CARD0 + 2, C_CARD0 + 3,
                       C_CARD0 + 4, C_CARD0 + 5, C_CARD0 + 6, C_CARD0 + 7,
                       C_CARD0 + 8, C_CARD0 + 9};
  checkRow(header, 3);
  checkRow(filters, 6);
  checkRow(cards, 4);
  checkRow(cards + 4, 4);
  checkRow(cards + 8, 2);
}
static float transitionFixture(void){return scene ? detP : entrada;}
static int pageFixture(void){return aberto?view:-1;}
static float detailTransition(void){return detP;}
static void internalNext(void){ok();}
static void internalBack(void){SDL_Event e={0};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_ESCAPE;conquistas_evento(&e);}
void nav21_achievements(void){
  CqEstado state={0};for(int i=0;i<10;i++){char id[40];snprintf(id,sizeof id,"dir:fixture%d",i);cqregra_registrar(&state,id,CQ_FAM_DIRETOR,"Fixture",2,7,12,1700000000L);}cqregra_marcar_avisados(&state);cqd_gravar(&state);
  const char *names[]={"Achievements/grid","Achievements/families","Achievements/detail"};
  for(scene=0;scene<3;scene++){Nav21Screen s={names[scene],openFixture,conquistas_evento,stepFixture,drawFixture,conquistas_foco,selectFixture,pageFixture,scene==0?C_CARD0:scene==1?F_CARD0:B_FECHAR,transitionFixture,ownsArrow};nav21_check(s);}
  checkGridRows();
  scene=0;openFixture();for(int i=0;i<90;i++)stepFixture(1.f/60);foco=C_CARD0+2;Nav21Screen s={"Achievements/internal-detail",openFixture,conquistas_evento,stepFixture,drawFixture,conquistas_foco,selectFixture,pageFixture,0,detailTransition};nav21_motion(s,internalNext,"Grid, card, OK: detail transition >=150ms");nav21_motion(s,internalBack,"Detail, Back: transition >=150ms");
  nav21_expect("Achievements/back","Grid, card 2, OK, Back: previous grid",view,V_HUB);nav21_expect("Achievements/back","Grid, card 2, OK, Back: previous focus",foco,C_CARD0+2);
}
