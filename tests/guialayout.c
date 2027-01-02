/* Grade navigation contract, exercised through the real guide handlers. */
#include "plrui.h"
#define plrui_linha_foco(...) ((void)0)
#define gfx_recorte_dentro(...) ((GfxRecorteAnt){0})
#define gfx_recorte_voltar(...) ((void)0)
#define main guiav5_existing_main
#include "guiav5_bugs.c"
#undef main

static void key(SDL_Keycode code){
  SDL_Event e={.type=SDL_KEYDOWN};e.key.keysym.sym=code;
  guia_evento(&e);e.type=SDL_KEYUP;guia_evento(&e);
}

int main(void){
  epg_so_provedores(1);
  assert(SDL_Init(SDL_INIT_TIMER)==0);dados_iniciar(getenv("NUVIO_DADOS"));context();
  stagingZerar();sTeto=30000;
  for(int i=0;i<2;i++){
    int f=sFonte(LTV_M3U,i?"second":"first",i?"Second list":"First list","");
    GCru c={0};c.id=i?"b":"a";c.nome=i?"Channel B":"Channel A";
    c.grupo="News";c.logo=c.desc=c.epgId=c.tvgNome=c.url=c.ua=c.ref="";
    sGrupoInfo(f,c.grupo,1);sCanalAdd(f,&c);sLtvF[f].total++;
    if(!i)for(int j=0;j<10;j++){
      char id[16],name[32];snprintf(id,sizeof id,"extra-%d",j);c.id=id;
      snprintf(name,sizeof name,"Extra channel %d",j);c.nome=name;
      sCanalAdd(f,&c);sLtvF[f].total++;
    }
  }
  favLido=1;adotarStaging();estado=G_PRONTO;aberta=1;
  g5ui_open("grade");gv_snap_force=1;gv_snapshot();gv_npins=1;gv_lin=0;gv_zone=0;
  gd_doca_alta=0;gd_doca_p=0;
  GfxRect dock=gd_doca();
  int vis=gd_vis(dock);
  CHECK(vis>=4,"1080p Grade retains at least four complete channel rows");
  CHECK(GD_FUNDO>=gd_lin_y(dock)+GV_ROW_H_FOC+3*(GV_ROW_H+GD_LIN_VAO),
        "dock bottom margin accommodates four complete rows");
  /* D-pad traverses every channel; only list endpoints leave the grid. */
  gv_top=5;gv_lin=5;gv_rol=5;gv_rol_v=0;gv_dt=1.0f/60;
  key(SDLK_UP);CHECK(gv_zone==0&&gv_lin==4,"visible grid top Up reaches previous channel");
  gd_grade(gd_doca());
  CHECK(gv_top==3&&gv_rol>3&&gv_rol<5,"Up scrolls smoothly and keeps the previous channel in view");
  for(int row=3;row>=0;row--){
    key(SDLK_UP);CHECK(gv_zone==0&&gv_lin==row,"Up reaches every earlier channel");gd_grade(gd_doca());
  }
  key(SDLK_UP);CHECK(gv_zone==1&&gv_lin==0,"channel one Up reaches pinned row");
  key(SDLK_UP);CHECK(gv_zone==5&&focus==1104,"pinned Up reaches button row");
  key(SDLK_UP);CHECK(gv_zone==5&&focus==1100,"button row Up reaches top tabs");
  key(SDLK_DOWN);CHECK(gv_zone==5&&focus==1104,"top tabs Down reaches button row");
  key(SDLK_DOWN);CHECK(gv_zone==1,"button row Down reaches pinned row");
  key(SDLK_DOWN);CHECK(gv_zone==0&&gv_lin==0,"pinned Down reaches channel one");
  gv_top=0;gv_lin=vis-1;gv_rol=0;gv_rol_v=0;
  key(SDLK_DOWN);CHECK(gv_zone==0&&gv_lin==vis,"visible grid bottom Down reaches next channel");
  gd_grade(gd_doca());
  CHECK(gv_top==2&&gv_rol>0&&gv_rol<2,"Down scrolls smoothly and keeps the next channel in view");
  for(int row=gv_lin+1;row<gv_match;row++){
    key(SDLK_DOWN);CHECK(gv_zone==0&&gv_lin==row,"Down reaches every later channel");gd_grade(gd_doca());
  }
  key(SDLK_DOWN);CHECK(gv_zone==0&&gv_lin==gv_match-1,"last channel Down stops at list end");
  for(int action=1104;action<=1107;action++){
    gv_zone=5;focus=action;
    key(SDLK_UP);CHECK(gv_zone==5&&focus==1100,"each action Up reaches tabs");
    key(SDLK_DOWN);CHECK(gv_zone==5&&focus==1104,"tabs Down stays in button row");
    focus=action;key(SDLK_DOWN);CHECK(gv_zone==1,"each action Down reaches pins");
  }
  gv_top=gv_lin=0;gv_snap_force=1;gv_snapshot();gv_npins=1;gv_zone=0;
  const int up[]={1,5,5},up_focus[]={-1,1104,1100};
  for(int i=0;i<3;i++){key(SDLK_UP);CHECK(gv_zone==up[i]&&(up_focus[i]<0||focus==up_focus[i]),"Grade Up: grid, pins, actions, tabs");}
  key(SDLK_DOWN);CHECK(gv_zone==5&&focus==1104,"tabs Down reaches Search");
  key(SDLK_RIGHT);CHECK(focus==1105,"actions Right reaches Options");
  key(SDLK_RIGHT);CHECK(focus==1106,"actions Right reaches Multiview");
  key(SDLK_RIGHT);CHECK(focus==1107,"actions Right reaches My night");
  key(SDLK_RIGHT);CHECK(focus==1107,"action row does not wrap into tabs");
  key(SDLK_DOWN);CHECK(gv_zone==1,"actions Down reaches pins");
  key(SDLK_DOWN);CHECK(gv_zone==0&&gv_lin==0,"pins Down reaches grid");
  gv_zone=5;focus=1100;
  key(SDLK_ESCAPE);CHECK(gv_zone==5&&focus==1104,"tabs Back retraces actions");
  key(SDLK_ESCAPE);CHECK(gv_zone==1,"actions Back retraces pins");
  key(SDLK_ESCAPE);CHECK(gv_zone==0,"pins Back retraces grid");
  /* Header candidate vs active page (1100..1103): arrows move candidate only, Down cancels, OK confirms. */
  gv_zone=5;focus=1100;
  key(SDLK_RIGHT);CHECK(!strcmp(screen,"grade")&&focus==1101&&gd_cab_pagina_ativa()==0&&gd_cab_candidato()==1,
        "header Right moves candidate without changing active page");
  key(SDLK_RIGHT);key(SDLK_RIGHT);key(SDLK_RIGHT);
  CHECK(focus==1103&&gd_cab_candidato()==3&&!strcmp(screen,"grade"),"header tabs clamp at 1103");
  key(SDLK_DOWN);CHECK(!strcmp(screen,"grade")&&focus==1104&&gd_cab_candidato()==-1,
        "header Down cancels candidacy and enters current page");
  /* Dock height toggle (T4): low dock (451, >=4 rows) <-> high dock (147, >=7 rows) + 65 ms curve & row clamp. */
  gv_zone=0;gv_top=0;gv_lin=0;gd_doca_alta=0;gd_doca_p=0;
  f05_rampa_iniciar(&gd_doca_rampa,0.0,0,F05_DUR_MORF_MS);
  key(SDLK_t);gd_doca_passo(0.065f);
  CHECK(gd_doca_alta==1&&fabsf(gd_doca().y-299.0674f)<0.05f,"T4 65 ms ramp matches f05_t4_dock_y(B(p))");
  gd_doca_p=1.0f;
  CHECK(gd_doca_alta==1&&gd_doca().y==GD_TOPO_ALTA&&gd_vis(gd_doca())>=7,"high dock geometry expands grid");
  gv_lin=6;key(SDLK_t);gd_doca_p=0.0f;
  CHECK(gd_doca_alta==0&&gd_doca().y==GD_TOPO_BAIXA&&gv_lin==3,"low dock geometry restores and clamps row outside clip");
  gv_lin=0;
  /* Source filtering and EPG health via Options sheet. */
  gv_zone=5;focus=1105;gv_activate();
  CHECK(!strcmp(screen,"opcoes")&&focus==5120,"Options pill opens Options sheet");
  focus=GD_OP_FONTE_ID+0;gv_activate();
  CHECK(!strcmp(screen,"grade")&&gv_match==11&&!strcmp(gv_focus()->id,"a"),"first source filters channels");
  gv_zone=5;focus=1105;gv_activate();
  focus=GD_OP_FONTE_ID+1;gv_activate();
  CHECK(!strcmp(screen,"grade")&&gv_match==1&&!strcmp(gv_focus()->id,"b"),"second source filters by stable key");
  gv_zone=5;focus=1105;gv_activate();
  focus=5100;gv_activate();
  CHECK(!gv_fonte[0]&&gv_match==12,"All live restores both sources");
  gv_zone=5;focus=1105;gv_activate();
  focus=5110;gv_activate();CHECK(!strcmp(screen,"opcoes")&&gd_op_sub==5110&&focus==5128,"height choice opens inside Options on the current value");
  focus=5129;gv_activate();CHECK(gd_doca_alta&&!gd_op_sub&&focus==5110,"choosing applies at once and returns to the row");
  gv_activate();focus=5128;gv_activate();CHECK(!gd_doca_alta,"height goes back to low");
  focus=5121;gv_activate();gv_voltar();CHECK(!strcmp(screen,"opcoes")&&!gd_op_sub&&focus==5121,"Back closes the choice, not Options");
  gv_voltar();CHECK(!strcmp(screen,"grade"),"Back from Options restores Grade");
  GfxRect pv=gv_preview_rect();
  CHECK(pv.x==0&&pv.y==0&&pv.w==NV_TELA_W&&pv.h==NV_TELA_H,"dock preview covers full 1080p frame");
  snprintf(gv_pagina,sizeof gv_pagina,"cartoes");
  point_focus(GD_ID_TILE+1,0);
  CHECK(gv_zone==6&&!gd_cart_lado&&gv_card==1,"Cards tile pointer IDs remain distinct from grid IDs");
  point_focus(GD_ID_CARTAO+1,0);
  CHECK(gv_zone==6&&gd_cart_lado&&gd_cart_lin==1,"Cards channel pointer IDs remain distinct from tile/grid IDs");
  snprintf(gv_pagina,sizeof gv_pagina,"grade");
  CHECK(failures==0,"layout contract complete");
  gv_fonte[0]=0;gv_grupo[0]=0;gd_doca_alta=0;gd_doca_p=0;
  gv_edge_x=0;gv_edge_y=0;gv_top=0;gv_lin=0;gv_rol=0;gv_rol_v=0;gd_foco_grade.w=0;
  failures+=guiav5_existing_main();
  return failures?1:0;
}
