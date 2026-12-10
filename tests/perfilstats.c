// Real rendering and key-handler regression coverage for Perfil 2.1, with isolated app data.
#ifdef PF_BASELINE_FILE
#include PF_BASELINE_FILE
// 00fd00ba predates these Perfil 2.1 hooks referenced by current src/app.c.
void perfil_abrir_aba(int aba) { (void)aba; }
int perfil_pediu_diario(void) { return 0; }
int perfil_pediu_retomar_sono(char *id, size_t tam, int *t, int *e, int *seg, int *dur) {
  (void)id; (void)tam; (void)t; (void)e; (void)seg; (void)dur;
  return 0;
}
#else
#include "../src/perfil.c"
#endif
#define main legacy_shot_main
#include "perfil_shot.c"
#undef main

static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type=SDL_KEYDOWN; e.key.keysym.sym=k; perfil_evento(&e);
}
#ifndef PF_BASELINE_FILE
static void navigation(PerfilDados *d) {
  PerfilDestaque sel;
  char amigoId[96];

  // 1. Default opening focus is Month selector (Z1_MES); Down goes to single-stop Ritmo do mes.
  perfil_abrir(); perfil_definir_dados(d);
  assert(pagAtual == 0 && !emTravas && !maisAberto && !diasFolhaAberta);
  assert(focoZ1 == Z1_MES);
  key(SDLK_DOWN);
  assert(focoZ1 == Z1_RITMO && "Down from month selector must land on Ritmo do mes single stop");

  // 2. OK on Ritmo do mes opens Dias ativos sheet; Escape closes it cleanly.
  key(SDLK_RETURN);
  assert(diasFolhaAberta && focoZ1 == Z1_RITMO);
  key(SDLK_ESCAPE);
  assert(!diasFolhaAberta && focoZ1 == Z1_RITMO);

  // 3. Right on Ritmo do mes jumps straight to Destaques (never trapped in 31 cells).
  key(SDLK_RIGHT);
  assert(focoZ1 == Z1_DEST && item == 0);
  key(SDLK_DOWN);
  assert(focoZ1 == Z1_DEST && item == 1);
  key(SDLK_RETURN);
  assert(perfil_item_selecionado(&sel));
  assert(!strcmp(sel.id, d->destaques[1].id));

  // 4. Right on Destaques goes to Amigos 1-click rows; Return asks for friend without Duel.
  key(SDLK_RIGHT);
  assert(focoZ1 == Z1_AMIGO && amigo == 1);
  key(SDLK_RETURN);
  assert(perfil_pediu_amigo(amigoId, sizeof amigoId));
  perfil_voltar_ao_duelo();
  assert(modo == PF_RESUMO);

  // 5. Down from last friend reaches Comparar com %s CTA; Return asks for friend profile,
  //    and perfil_voltar_ao_duelo() restores focus to Z1_COMP.
  while (focoZ1 == Z1_AMIGO) key(SDLK_DOWN);
  assert(focoZ1 == Z1_COMP);
  key(SDLK_RETURN);
  assert(modo == PF_RESUMO && perfil_pediu_amigo(amigoId, sizeof amigoId));
  focoZ1 = Z1_MES;
  perfil_voltar_ao_duelo();
  assert(modo == PF_RESUMO && focoZ1 == Z1_COMP);

  // 6. Mais do perfil sheet: 4 unified rows (Diario, Jornadas & Conquistas, Travas, Celulares)!
  while (focoZ1 != Z1_MAIS) key(SDLK_UP);
  assert(focoZ1 == Z1_MAIS);
  key(SDLK_RETURN);
  assert(maisAberto && maisSel == 0);
  key(SDLK_RETURN);
  assert(!maisAberto && perfil_pediu_diario());

  key(SDLK_RETURN);
  assert(maisAberto);
  key(SDLK_DOWN);
  assert(maisSel == 1 && perfil_foco_conquistas());
  key(SDLK_RETURN);
  assert(!maisAberto && perfil_pediu_conquistas());

  key(SDLK_RETURN);
  key(SDLK_DOWN); key(SDLK_DOWN);
  assert(maisSel == 2);
  key(SDLK_RETURN);
  assert(!maisAberto && emTravas && pagAtual == 0);
  key(SDLK_ESCAPE);
  assert(!emTravas && pagAtual == 0);

  key(SDLK_RETURN);
  key(SDLK_DOWN); key(SDLK_DOWN); key(SDLK_DOWN);
  assert(maisSel == 3);
  key(SDLK_DOWN);
  assert(maisSel == 0);
  key(SDLK_ESCAPE);
  assert(!maisAberto && pagAtual == 0);

  // 7. Page 2 (Sobre voce): segmented switch -> 2x2 grid navigation & back to Visao geral.
  key(SDLK_LEFT); // Z1_MES
  key(SDLK_UP);   // Z1_SEG (segIdx == 0)
  key(SDLK_RIGHT);
  assert(focoZ1 == Z1_SEG && segIdx == 1);
  key(SDLK_RETURN);
  assert(pagAtual == 1 && focoZ2 == Z2_SEG && !emTravas);
  key(SDLK_DOWN);
  assert(focoZ2 == Z2_HORA && horaModo == 0);
  key(SDLK_RETURN);
  assert(horaModo == 1);
  key(SDLK_RIGHT);
  assert(horaModo == 2);
  key(SDLK_RIGHT);
  assert(focoZ2 == Z2_CORES);
  key(SDLK_DOWN);
  assert(focoZ2 == Z2_SONO);
  key(SDLK_LEFT);
  assert(focoZ2 == Z2_PARC);

  printf("PASS: Perfil 2.1 navigation, sheets, travas separation and Sobre voce verified\n");
}
#endif
static void shot(const char *path,int w,int h) {
  SDL_SetWindowSize(win,w,h); SDL_PumpEvents();
  layout_modo_definir(h>w); layout_tela_definir(w,h);
  glViewport(0,0,w,h); gfx_tamanho_alvo(w,h);
  for(int i=0;i<100;i++) {
    txt_novo_quadro();tex_novo_quadro();tex_bombear(6);gfx_novo_quadro();
    perfil_atualizar(1.0f/60,SDL_GetTicks());
    glClearColor(.051f,.051f,.051f,1); glClear(GL_COLOR_BUFFER_BIT);
    perfil_desenhar(SDL_GetTicks());
    if(i==99) {
      unsigned char *pixels=malloc(w*h*4); assert(pixels);
      glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
      SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32); assert(surface);
      for(int y=0;y<h;y++) memcpy((char*)surface->pixels+y*surface->pitch,pixels+(h-1-y)*w*4,w*4);
      assert(IMG_SavePNG(surface,path)==0); SDL_FreeSurface(surface);free(pixels);
    }
    SDL_GL_SwapWindow(win);SDL_Delay(2);
  }
  printf("PNG %s\n",path);
}
int main(int argc,char **argv) {
  assert(argc==2 && getenv("NUVIO_DADOS"));
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0); IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  win=SDL_CreateWindow("Profile verification",0,0,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);assert(win);
  SDL_GLContext gl=SDL_GL_CreateContext(win);assert(gl);SDL_GL_SetSwapInterval(0);
  gfx_tamanho_alvo(1920,1080);assert(gfx_iniciar());assert(txt_iniciar("deploy/app",1));tex_iniciar(64);gfx_icones_dir("deploy/app/art");
  dados_iniciar(NULL); ajustes_dir(dados_dir()); ajustes_definir_vidro(0);
  PerfilDados d;montar(&d);d.diaHoje=29;
  strcpy(d.avatar,"deploy/app/art/elenco/00_0.jpg");
  strcpy(d.periodo,"SEPTEMBER 2026");
  const char *titles[]={"Fallout","Widow’s Bay","The Prestige","One Battle After Another"};
  for(int i=0;i<4;i++) {
    snprintf(d.destaques[i].poster,sizeof d.destaques[i].poster,"deploy/app/art/poster/%02d.jpg",i);
    snprintf(d.destaques[i].titulo,sizeof d.destaques[i].titulo,"%s",titles[i]);
  }
  socialvis_demo(4); perfil_iniciar();perfil_abrir();perfil_definir_dados(&d);
#ifndef PF_BASELINE_FILE
  navigation(&d);
  for(int offset=0;offset<7;offset++) {
    d.primeiroDiaSemana=offset;d.nDias=28+offset%4;navigation(&d);
  }
  d.primeiroDiaSemana=2;d.nDias=30;
#endif
  char path[1024];
  perfil_abrir();perfil_definir_dados(&d);
  snprintf(path,sizeof path,"%s-tv.png",argv[1]);shot(path,1920,1080);
  snprintf(path,sizeof path,"%s-phone.png",argv[1]);shot(path,540,960);
#ifndef PF_BASELINE_FILE
  navigation(&d);
  focoZ1=Z1_COMP;pfScroll=0;
  snprintf(path,sizeof path,"%s-phone-friends.png",argv[1]);shot(path,540,960);
  layout_modo_definir(0);layout_tela_definir(1920,1080);
  ajustes_definir_vidro(1);perfil_abrir();perfil_definir_dados(&d);
  snprintf(path,sizeof path,"%s-tv-glass.png",argv[1]);shot(path,1920,1080);
  maisAberto=1;maisSel=1;
  snprintf(path,sizeof path,"%s-tv-actions.png",argv[1]);shot(path,1920,1080);
  maisAberto=0;pagAtual=1;focoZ2=Z2_HORA;
  snprintf(path,sizeof path,"%s-tv-sobre.png",argv[1]);shot(path,1920,1080);
#endif
  tex_encerrar();txt_encerrar();gfx_encerrar();SDL_GL_DeleteContext(gl);SDL_DestroyWindow(win);SDL_Quit();
  return 0;
}
