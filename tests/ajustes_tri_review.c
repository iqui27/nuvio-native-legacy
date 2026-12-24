// Render the three-island states with real fonts; reject missing or clipped guidance.
#include "../src/text.h"
static TxtLinha checked_line(TxtEstilo, const char *, int, int, int, int, float);
static TxtLinha checked_full(TxtEstilo, const char *, int, int, int, int);
static float checked_block(TxtEstilo, const char *, int, int, int, float, float, float, float, float, int);
static TxtLinha checked_raw(TxtEstilo, const char *, int, int, int, int);
static TxtLinha checked_rawcut(TxtEstilo, const char *, int, int, int, int, float);
static float checked_raw_block(TxtEstilo, const char *, int, int, int, float, float, float, float, float, int);
#define txt_bloco_corta_bruto checked_raw_block
#define txt_linha checked_full
#define txt_linha_corta checked_line
#define txt_bloco checked_block
#define txt_linha_bruta checked_raw
#define txt_linha_corta_bruta checked_rawcut
#include "../src/ajustes.c"
#undef txt_linha
#undef txt_linha_corta
#undef txt_bloco
#undef txt_linha_bruta
#undef txt_linha_corta_bruta
#undef txt_bloco_corta_bruto
#include "nvtmp.h"
#include <assert.h>
#include <SDL2/SDL_image.h>

static const char *wanted[4];
static int seen[4], clipped[4], failures;
static void observe(TxtEstilo style, const char *s, float width, int lines) {
  for (int i=0;i<4;i++) if(wanted[i] && strstr(s,wanted[i])) {
    seen[i]++;
    if(txt_largura(style,s)>width*lines) clipped[i]++;
  }
}
static TxtLinha checked_full(TxtEstilo e,const char *s,int r,int g,int b,int a) {
  observe(e,s,1920,1);return txt_linha(e,s,r,g,b,a);
}
static TxtLinha checked_line(TxtEstilo e,const char *s,int r,int g,int b,int a,float w) {
  observe(e,s,w,1); return txt_linha_corta(e,s,r,g,b,a,w);
}
static TxtLinha checked_raw(TxtEstilo e,const char *s,int r,int g,int b,int a) {
  observe(e,s,1920,1);return txt_linha_bruta(e,s,r,g,b,a);
}
static TxtLinha checked_rawcut(TxtEstilo e,const char *s,int r,int g,int b,int a,float w) {
  observe(e,s,w,1); return txt_linha_corta_bruta(e,s,r,g,b,a,w);
}
static float checked_block(TxtEstilo e,const char *s,int r,int g,int b,float x,float y,float w,float lh,float a,int lines) {
  observe(e,s,w,lines); return txt_bloco(e,s,r,g,b,x,y,w,lh,a,lines);
}
static float checked_raw_block(TxtEstilo e,const char *s,int r,int g,int b,float x,float y,float w,float lh,float a,int lines) {
  observe(e,s,w,lines);return txt_bloco_corta_bruto(e,s,r,g,b,x,y,w,lh,a,lines);
}
static void expect(int ok,const char *message) {
  printf("%s: %s\n",ok?"PASS":"FAIL",message); failures+=!ok;
}
static void frame(SDL_Window *win,const char *dir,const char *name) {
  for(int i=0;i<60;i++) {
    SDL_PumpEvents();txt_novo_quadro();gfx_novo_quadro();tex_novo_quadro();tex_bombear(6);
    glClearColor(.025f,.025f,.03f,1);glClear(GL_COLOR_BUFFER_BIT);
    ajustes_atualizar(1.0f/60,SDL_GetTicks());ajustes_desenhar(SDL_GetTicks());
    SDL_GL_SwapWindow(win);SDL_Delay(16);
  }
  if(dir) {
    unsigned char *pixels=malloc(1920*1080*4);
    glReadPixels(0,0,1920,1080,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);
    assert(pixels && s);
    for(int y=0;y<1080;y++) memcpy((char *)s->pixels+y*s->pitch,pixels+(1079-y)*1920*4,1920*4);
    char path[1024];snprintf(path,sizeof path,"%s/%s.png",dir,name);
    assert(IMG_SavePNG(s,path)==0); SDL_FreeSurface(s);free(pixels);
  }
  SDL_GL_SwapWindow(win);
}
static void watch(const char *a,const char *b,const char *c,const char *d) {
  wanted[0]=a;wanted[1]=b;wanted[2]=c;wanted[3]=d;
  pgSujo=1;pgBasePronta=0;pgBaseVista=0;   // the page is baked: draw its text again
  memset(seen,0,sizeof seen);memset(clipped,0,sizeof clipped);
}
static void key(SDL_Keycode k) { SDL_Event e={0};e.type=SDL_KEYDOWN;e.key.keysym.sym=k;ajustes_evento(&e); }
int main(int argc,char **argv) {
  char dir[1024];snprintf(dir,sizeof dir,"%s/nuvio-tri-review-XXXXXX",nvt_dir());
  assert(mkdtemp(dir));assert(setenv("NUVIO_DADOS",dir,1)==0);dados_iniciar(dir);
  snprintf(dirAjustes,sizeof dirAjustes,"%s",dir);
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);IMG_Init(IMG_INIT_PNG);
#if defined(__APPLE__) || defined(_WIN32)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#endif
  SDL_Window *win=SDL_CreateWindow("Settings review",0,0,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));glViewport(0,0,1920,1080);gfx_tamanho_alvo(1920,1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app",1));tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");ajustes_recursos("deploy/app/art");ajustes_iniciar();
  const char *output=argc>1?argv[1]:NULL;
  assert(ajustes_teste_quadro("tri-indice"));
  ajustes_teste_fonte_interface(TXT_FAMILIA_MONTSERRAT);
  // The sections island names every section and the parental route; the chip counts live differences.
  memcpy(valor,valorPadrao,sizeof valor);valor[AJ_IDIOMA]=IDIOMA_PT+1;
  valor[AJ_AVANCADAS]=1;valor[AJ_QUALIDADE]=2;valor[AJ_AUD_LINGUA]=1;valor[AJ_LEG_LINGUA]=2;
  int difs=0;for(int i=0;i<AJ_N_TELA;i++)if(TELA[i].tipo==IT_OPC && ajOpcaoDisponivel(TELA[i].op) && uxDiferente(TELA[i].op) && triMutavel(TELA[i].op))difs++;
  char difference[128];snprintf(difference,sizeof difference,"· %d",difs);
  watch("Reprodução","Controle parental","Diferentes do padrão",difference);
  frame(win,output,"indice");
  expect(seen[0]&&!clipped[0],"sections island shows Playback");
  expect(seen[1]&&!clipped[1],"sections island shows the parental route");
  expect(seen[2]&&!clipped[2]&&seen[3],"header chip shows live difference count");
  valor[AJ_QUALIDADE]=valorPadrao[AJ_QUALIDADE];
  difs=0;for(int i=0;i<AJ_N_TELA;i++)if(TELA[i].tipo==IT_OPC && ajOpcaoDisponivel(TELA[i].op) && uxDiferente(TELA[i].op) && triMutavel(TELA[i].op))difs++;
  snprintf(difference,sizeof difference,"· %d",difs);
  watch(difference,NULL,NULL,NULL);frame(win,NULL,NULL);
  expect(seen[0],"difference count follows saved values");
  // A focused row explains itself in the inspector, with scope and recommended value.
  focarOpcao(AJ_QUALIDADE);
  // Palco (mock claude-c): the stage facts name the factory value "Padrão".
  watch("Qualidade máxima","Vale para",triBladeLayout()?"Agora":"Recomendado",NULL);frame(win,output,"opcao");
  // Palco: the inspector is the stage, which draws the full title; the 464-wide
  // blade row may shorten its own copy of the label next to the value.
  expect(seen[0]&&(triBladeLayout()?seen[0]>clipped[0]:!clipped[0])&&seen[1]&&seen[2],"inspector shows title, scope and recommended value");
  uxCancelar();
  // Dependencies explain themselves on the row and OK enables both.
  valor[AJ_CW_LIGADO]=0;valor[AJ_CW_THUMB]=1;valor[AJ_CW_BLUR_PROX]=1;
  focarOpcao(AJ_CW_BLUR_PROX);
  watch("Precisa ligar \"Miniatura do episódio\"","OK liga as duas",NULL,NULL);
  frame(win,output,"episode-dependency");
  expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1],"episode dependency and OK action fit completely");
  // Visible parent switch dependency: Exit player requires On-screen clock.
  valor[AJ_RELOGIO]=1;valor[AJ_SAIDA_PLAYER]=0;focarOpcao(AJ_SAIDA_PLAYER);
  watch("Precisa ligar \"Relógio na tela\"","OK liga",NULL,NULL);
  frame(win,output,"exit-dependency");
  expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1],"exit dependency and OK action fit completely");
  expect(!lig(AJ_RELOGIO),"rendering leaves prerequisite value unchanged");
  key(SDLK_RETURN);
  expect(lig(AJ_RELOGIO),"OK enables prerequisite");
  // Wave 2: Seekr strip hidden while Seekr is OFF; Search prompt authorizes enabling it.
  valor[AJ_SEEKR_LIGADO]=1;valor[AJ_SEEKR_FITA]=1;
  snprintf(seekrChave,sizeof seekrChave,"offline-test-key");
  ajustes_abrir_opcao(AJ_SEEKR_FITA);ajustes_iniciar();
  watch("Ativar para abrir","Ativar e abrir",NULL,NULL);
  frame(win,output,"strip-auth");
  expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1],"Wave 2 search authorization sheet fits completely");
  expect(!lig(AJ_SEEKR_LIGADO)&&!lig(AJ_SEEKR_FITA),"rendering leaves both dependency values unchanged");
  key(SDLK_RETURN);
  expect(lig(AJ_SEEKR_LIGADO)&&focoOp==AJ_SEEKR_FITA&&!lig(AJ_SEEKR_FITA),"OK authorizes and focuses thumbnail strip");
  key(SDLK_RETURN);
  expect(lig(AJ_SEEKR_LIGADO)&&lig(AJ_SEEKR_FITA),"second OK enables thumbnail strip and prerequisite");
  frame(win,output,"strip-enabled");
  // Subtitle opacity and spacing are hidden with the primary style switch and
  // must use the same prerequisite when opened from Search.
  valor[AJ_LEG_ESTILO_LIGADO]=1;
  expect(uxDepOculta(AJ_LEG1_FUNDO_OPAC) && uxDepOculta(AJ_LEG1_ESPACO) &&
         inativa(AJ_LEG1_FUNDO_OPAC) && inativa(AJ_LEG1_ESPACO) &&
         uxRequisito(AJ_LEG1_FUNDO_OPAC)==AJ_LEG_ESTILO_LIGADO &&
         uxRequisito(AJ_LEG1_ESPACO)==AJ_LEG_ESTILO_LIGADO,
         "subtitle opacity and spacing resolve to the style switch");
  expect(uxLigarRequisitos(AJ_LEG1_FUNDO_OPAC,1)==1 && lig(AJ_LEG_ESTILO_LIGADO),
         "search authorization enables subtitle style for opacity");
  valor[AJ_LEG_ESTILO_LIGADO]=1;
  expect(uxLigarRequisitos(AJ_LEG1_ESPACO,1)==1 && lig(AJ_LEG_ESTILO_LIGADO),
         "search authorization enables subtitle style for spacing");
  valor[AJ_LEG_ESTILO_LIGADO]=valorPadrao[AJ_LEG_ESTILO_LIGADO];
  // Tour links open locally collapsed advanced rows and route hidden dependent
  // settings through the same authorization sheet as the guide.
  { int i, noite=-1, pausa=-1, sec=uxSecaoDe(AJ_MODO_NOITE), mais=-1;
    if(sec>=0&&sec<nSecoes) mais=maisItem[sec];
    for(i=0;i<tourN();i++) {
      if(tourOp(i)==AJ_MODO_NOITE) noite=i;
      if(tourOp(i)==AJ_PAUSA_AMBIENTE) pausa=i;
    }
    valor[AJ_AVANCADAS]=1; maisAberto[sec]=0; tourAberto=1;
    triSubmenu=triPai=-1;
    expect(mais>=0, "playback section has a More options row");
    expect(maisContar(sec,NULL,0)>0, "playback section contains advanced settings");
    expect(mais>=0 && visivel(mais), "More options remains visible when Advanced is off");
    expect(mais>=0 && focavel(mais), "More options remains focusable when Advanced is off");
    tourOnde(noite); tourAtualizar(0);
    expect(noite>=0 && focoOp==AJ_MODO_NOITE && maisAberto[sec] && !lig(AJ_AVANCADAS),
           "tour opens the collapsed advanced playback row");
    valor[AJ_PAUSA_OVERLAY]=1; triBuscaAuthOp=-1; tourAberto=1;
    tourOnde(pausa); tourAtualizar(0);
    expect(pausa>=0 && triBuscaAuthOp==AJ_PAUSA_AMBIENTE,
           "tour routes hidden pause setting through authorization");
    triBuscaAuthOp=-1;
    tourAberto=1; tourLigar(pausa); tourAtualizar(0);
    expect(triBuscaAuthOp==AJ_PAUSA_AMBIENTE && triBuscaAuthSub==TRI_BUSCA_SUB_EDITOR,
           "tour keeps the edit action through pause authorization");
    triBuscaAutorizarExecutar();
    expect(lig(AJ_PAUSA_OVERLAY) && uxEditor==1 && uxOp==AJ_PAUSA_AMBIENTE,
           "pause authorization opens the requested editor");
    uxCancelar();
    valor[AJ_AVANCADAS]=valorPadrao[AJ_AVANCADAS];
    valor[AJ_PAUSA_OVERLAY]=valorPadrao[AJ_PAUSA_OVERLAY];
  }
  // The compact blade choice editor fits unclipped; Wave 3 inline slider shows inline hint;
  // blade number editor (from Dif route, uxIndice=1) shows "salvo:" unclipped.
  focarOpcao(AJ_AUD_LINGUA);uxAbrirEditor(AJ_AUD_LINGUA);
  watch("Idioma do áudio","Restaurar padrão",NULL,NULL);frame(win,output,"editor");
  expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1],"choice editor shows the title and the restore pill unclipped");
  uxCancelar();
  focarOpcao(AJ_LEG1_TAMANHO);key(SDLK_RETURN);
  watch(pgRotulo(AJ_LEG1_TAMANHO),"salvo:","Restaurar padrão",NULL);frame(win,output,"numero-inline");
  expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1]&&seen[2]&&!clipped[2],"number editor shows the title, the saved value and the restore pill unclipped");
  uxCancelar();
  { int salvoInd=uxIndice; uxIndice=1; focarOpcao(AJ_LEG1_TAMANHO); uxIndice=1; uxAbrirEditor(AJ_LEG1_TAMANHO);
    watch("Tamanho","salvo:",NULL,NULL);frame(win,output,"numero");
    expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1],"blade number editor shows the title and the saved value unclipped");
    uxCancelar(); uxIndice=salvoInd; focarOpcao(AJ_AUD_LINGUA); }
  // The batch review names what changes before anything is applied.
  assert(ajustes_teste_quadro("tri-revisao"));
  watch(triBladeLayout()?"Aplicar «":"Prévia da mudança","Aplicar mudanças","Manter como está",NULL);frame(win,output,"revisao");
  expect(seen[0]&&!clipped[0]&&seen[1]&&!clipped[1]&&seen[2]&&!clipped[2],"review names both actions unclipped");
  // Wave 1: Dynamic Parental inspector switches between 4-digit profile PIN and 4-8 digit TV admin PIN.
  triIniciar();triEntrar(nSecoes);pgParGrupo=0;   // "Perfil infantil e PIN"
  triLinha=TRI_P_PIN;watch("Um código de 4 dígitos",NULL,NULL,NULL);frame(win,output,"parental-pin");
  expect(seen[0]&&!clipped[0],"Parental inspector shows 4-digit copy on profile PIN row");
  triLinha=TRI_P_TRAVAR;watch("4–8 dígitos",NULL,NULL,NULL);frame(win,output,"parental-lock");
  expect(seen[0]&&!clipped[0],"Parental inspector shows 4-8 digit TV admin copy on Lock Settings row");
  tex_encerrar();txt_encerrar();SDL_DestroyWindow(win);SDL_Quit();return failures?1:0;
}
