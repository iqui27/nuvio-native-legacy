#include "nav21.h"
#include "ponteiro.h"
static void target(float,float,float,float,PonteiroFn,PonteiroFn,int,int);
static Uint32 now;
#define SDL_GetTicks() now
#define ponteiro_alvo target
#define ponteiro_ativo() 1
#include "../src/player.c"
#undef ponteiro_alvo
#undef ponteiro_ativo
static int registered;
static void target(float x,float y,float w,float h,PonteiroFn fn,PonteiroFn activate,int a,int b){
  if(fn==ponteiroBotao){nav21_target(a,(GfxRect){x,y,w,h});registered++;}
  ponteiro_alvo(x,y,w,h,fn,activate,a,b);
}
static void open(void){
  reacao_fechar();pausao_fechar();now+=1000;retido=0;aberto=1;saindo=pediuSair=0;comVideo=0;idx=-1;canalSessao=0;epT=epE=-1;skipFoco=0;
  osdnReiniciar();
  player_shot_estado(now,120,7200,1,PLR_CC,1,0);anim=0;
}
static void pressArrow(SDL_Keycode key){
  SDL_Event e={0};e.type=SDL_KEYDOWN;e.key.keysym.sym=key;player_evento(&e);
}
static void openRow(void){
  open();player_shot_ep(-1,-1,NULL,NULL);
  pressArrow(SDLK_DOWN);
}
static void openSeriesRow(void){
  open();
  player_shot_ep(1,4,"Episódio 4","57 min");
  pressArrow(SDLK_DOWN);
}
static void step(float dt){now+=(Uint32)(dt*1000);player_atualizar(dt,now);}
static void draw(void){nav21_targets_reset();registered=0;player_desenhar(now);plrilha_desenhar(now);}
static int focus(void){return barraFoco?1000:botao;}
static void selectFocus(int id){barraFoco=id==1000;if(!barraFoco)botao=id;}
static int page(void){return aberto;}
static float transition(void){return anim;}
static void checkReveal(const char *layout){
  int reduced = anim_politica_reduzida;
  open();player_shot_ep(1,4,"Episódio 4","57 min");
  for(int j=0;j<90;j++)step(1.f/60);
  draw();
  nav21_expect(layout,"Seek bar: three active shortcuts",registered,3);
  pressArrow(SDLK_DOWN);draw();
  nav21_expect(layout,"Down: subtitles are focused immediately",focus(),PLR_CC);
  // O primeiro desenho inicia a animação. A fileira fica completa em 288 ms.
  for(int j=0;j<18;j++){step(1.f/60);draw();}
  nav21_expect(layout,"Down: six active shortcuts after reveal",registered,6);
  pressArrow(SDLK_UP);draw();
  nav21_expect(layout,"Up: retiring shortcuts no longer clickable",registered,3);
  anim_politica_reduzida=1;
  openSeriesRow();for(int j=0;j<90;j++)step(1.f/60);
  draw();
  nav21_expect(layout,"Reduced motion: six shortcuts on first draw",registered,6);
  anim_politica_reduzida=reduced;
}
void nav21_player(void){
  static const char *layouts[]={"Player/OSD","Player/OSD-left","Player/OSD-above","Player/OSD-left-above"};
  static const char *series[]={"Player/Series","Player/Series-left","Player/Series-above","Player/Series-left-above"};
  Nav21Screen s={layouts[0],openRow,player_evento,step,draw,focus,selectFocus,page,PLR_CC,transition};
  for(int i=3;i>=0;i--){
    ajustes_shot_valor("plrBotoesLadoLocal",i&1);
    ajustes_shot_valor("plrInfoPosLocal",i>>1);
    s.name=series[i];s.open=openSeriesRow;
    nav21_check(s);
    checkReveal(s.name);
    s.name=layouts[i];s.open=openRow;
    nav21_check(s);
  }
  open();for(int i=0;i<90;i++)step(1.f/60);draw();
  nav21_expect(s.name,"Open: transport controls rendered",registered>0,1);
  nav21_expect(s.name,"Open: seek bar",barraFoco,1);
  SDL_Event e={0};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_DOWN;player_evento(&e);
  nav21_expect(s.name,"Seek bar, Down: subtitles",focus(),PLR_CC);
  e.key.keysym.sym=SDLK_RIGHT;player_evento(&e);
  nav21_expect(s.name,"Subtitles, Right: audio",focus(),PLR_AUDIO);
  e.key.keysym.sym=SDLK_UP;player_evento(&e);
  nav21_expect(s.name,"Audio, Up: seek bar",barraFoco,1);
  e.key.keysym.sym=SDLK_DOWN;player_evento(&e);
  nav21_expect(s.name,"Seek bar, Down: default shortcut",focus(),PLR_CC);
  e.key.keysym.sym=SDLK_ESCAPE;player_evento(&e);
  nav21_expect(s.name,"Back: controls hidden",visivel,0);
  nav21_expect(s.name,"Back: player retained",aberto&&!saindo,1);
  for(int i=0;i<90;i++)step(1.f/60);
  e.key.keysym.sym=SDLK_DOWN;player_evento(&e);
  nav21_expect(s.name,"Back, Down: controls restored",visivel,1);
  nav21_expect(s.name,"Back, Down: subtitles restored",focus(),PLR_CC);
  aberto=0;anim=0;
}
