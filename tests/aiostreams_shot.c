// Native, offline screenshots of approved AIOStreams routes. No credentials.
#include "aiostreamsui.h"
#include "aiopair.h"
#include "addonsui.h"
#include "addons.h"
#include "ajustes.h"
#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include "streams.h"
#include "catalogo.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static GLuint fbo, color;
static unsigned char pixels[1920*1080*4];
static void save(const char *dir,const char *name) {
  glFinish(); glPixelStorei(GL_PACK_ALIGNMENT,1);
  glReadPixels(0,0,1920,1080,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32); assert(s);
  for(int y=0;y<1080;y++) memcpy((char *)s->pixels+y*s->pitch,pixels+(1079-y)*1920*4,1920*4);
  char path[4096]; snprintf(path,sizeof path,"%s/aio-%s.png",dir,name); assert(!IMG_SavePNG(s,path)); SDL_FreeSurface(s);
  printf("PNG %s\n",path);
}
static Uint32 clockMs=100000;
static void frame(int ms) {
  for(int t=0;t<ms;t+=10) { aioui_atualizar(.01f,clockMs); clockMs+=10; }
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo); glViewport(0,0,1920,1080);
  glClearColor(.05f,.05f,.05f,1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_novo_quadro(); aioui_desenhar(clockMs);
}
int main(int argc,char **argv) {
  assert(argc==2);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP","1"); assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#endif
  SDL_Window *w=SDL_CreateWindow("AIOStreams",0,0,64,64,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN); assert(w); assert(SDL_GL_CreateContext(w));
  glGenTextures(1,&color); glBindTexture(GL_TEXTURE_2D,color); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1920,1080,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
  glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo); glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  glViewport(0,0,1920,1080); gfx_tamanho_alvo(1920,1080); assert(gfx_iniciar()); assert(txt_iniciar("deploy/app",1)); assert(tex_iniciar(32)); char arte[4096];assert(realpath("deploy/app/art",arte)); gfx_icones_dir(arte); aioui_arte(arte);
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar(); setenv("NUVIO_SHOT_VIDRO_FOSCO","1",1); ajustes_teste_vidro_env(); assert(ajustes_vidro_fosco());
  static AioSnapshot s;
  aio_manifesto(&s,"{\"id\":\"aiostreams.test\",\"name\":\"AIOStreams\",\"version\":\"2.36.0\",\"resources\":[\"stream\",\"catalog\",\"subtitles\",\"meta\"],\"catalogs\":[{\"id\":\"trending\",\"name\":\"Filmes em alta\",\"type\":\"movie\"},{\"id\":\"popular\",\"name\":\"Séries populares\",\"type\":\"series\"},{\"id\":\"netflix\",\"name\":\"Filmes Netflix\",\"type\":\"movie\"},{\"id\":\"disney\",\"name\":\"Séries Disney+\",\"type\":\"series\"}]}");
  aio_configuracao(&s,"{\"data\":{\"userData\":{\"services\":[{\"id\":\"TorBox\",\"enabled\":true}],\"presets\":[{\"type\":\"Torrentio\",\"enabled\":true},{\"type\":\"Comet\",\"enabled\":true},{\"type\":\"MediaFusion\",\"enabled\":true},{\"type\":\"WebStreamr\",\"enabled\":true}],\"requiredResolutions\":[\"2160p\",\"1080p\"],\"excludedResolutions\":[\"720p\"],\"requiredSeederRange\":[10,10000],\"preferredLanguages\":[\"Portuguese\",\"English\"],\"excludeCached\":false,\"excludeUncached\":false,\"sortCriteria\":{\"global\":[{\"key\":\"cached\"},{\"key\":\"resolution\"}]},\"formatter\":{\"id\":\"aiostreams\"}}}}");
  FILE *fixture=fopen("tests/fixtures/aiostreams-full.json","rb"); assert(fixture);
  char full[65536]; size_t fullSize=fread(full,1,sizeof full-1,fixture); fclose(fixture); full[fullSize]=0;
  aio_configuracao(&s,full);
  aio_status(&s,"{\"success\":true,\"data\":{\"version\":\"2.36.0\",\"channel\":\"stable\",\"settings\":{\"searchApiDisabled\":false}}}");
  aio_search(&s,"{\"success\":true,\"data\":{\"statistics\":[{\"title\":\"Torrentio\",\"description\":\"4 resultados\"},{\"title\":\"Comet\",\"description\":\"2 resultados\"}],\"errors\":[{\"title\":\"WebStreamr\",\"description\":\"tempo esgotado\"}],\"filtered\":3}}");
  aio_resultados(&s,"{\"streams\":[{\"name\":\"4K · Dolby Vision · MP4\",\"url\":\"https://example.invalid/video\",\"streamData\":{\"cached\":true,\"addon\":\"Torrentio\",\"parsedFile\":{\"resolution\":\"2160p\"}}},{\"name\":\"4K · HDR10 · REMUX\",\"url\":\"https://example.invalid/video\",\"streamData\":{\"cached\":true,\"addon\":\"Comet\"}},{\"name\":\"1080p · Dolby Vision · MP4\",\"url\":\"https://example.invalid/video\",\"streamData\":{\"cached\":true,\"addon\":\"MediaFusion\"}},{\"name\":\"1080p · Blu-ray · SDR\",\"url\":\"https://example.invalid/video\",\"streamData\":{\"cached\":true,\"addon\":\"Torrentio\"}},{\"name\":\"720p · WEB-DL · SDR\",\"url\":\"https://example.invalid/video\",\"streamData\":{\"cached\":true,\"addon\":\"Torrentio\"}},{\"name\":\"1080p · HTTP\",\"url\":\"https://example.invalid/video\",\"streamData\":{\"addon\":\"WebStreamr\"}},{\"name\":\"Resolução desconhecida · MKV\",\"externalUrl\":\"https://example.invalid/external\",\"streamData\":{\"cached\":true,\"addon\":\"Comet\"}},{\"name\":\"4K · HDR10 · MKV\",\"infoHash\":\"abcdef\",\"streamData\":{\"addon\":\"Torrentio\"}}]}");
  aio_legendas(&s,"{\"subtitles\":[{\"lang\":\"por\",\"name\":\"Português\",\"forced\":false,\"sdh\":false},{\"lang\":\"eng\",\"name\":\"English\",\"forced\":true,\"sdh\":true}]}");
  for(int i=0;i<6;i++) { s.http[i]=200; s.ms[i]=184+i*60; }
  s.addon[s.addons++]=(AioItem){.nome="OpenSubtitles v3 Plus",.ativo=1,.legenda=1};
  s.addon[s.addons++]=(AioItem){.nome="SubDL",.ativo=1,.legenda=1};
  if(getenv("AIO_SHOT_STATES")) {
    static AioSnapshot states[4]; states[0]=s; states[0].configAccess=AIO_AVAILABLE;
    states[1]=s; states[1].configurada=0; states[1].servicos=states[1].addons=states[1].detalhes=0;
    memset(states[1].regras,0,sizeof states[1].regras);
    memset(states[1].resumo,0,sizeof states[1].resumo);
    // Apply exactly the embedded fixture through the same configuration parser.
    FILE *f=fopen("tests/fixtures/aiostreams-manifest-only.json","rb"); assert(f);
    char raw[8192], envelope[8256]; size_t n=fread(raw,1,sizeof raw-1,f); fclose(f); raw[n]=0;
    snprintf(envelope,sizeof envelope,"{\"data\":{\"userData\":%s}}",raw);
    aio_configuracao(&states[1],envelope);
    states[1].configAccess=AIO_UNKNOWN; states[1].configEmbedded=1;
    states[1].estatisticas=states[1].erros=states[1].filtrados=-1;
    states[1].evidencias=states[1].resultados=0;
    memset(states[1].http,0,sizeof states[1].http); states[1].http[0]=states[1].http[1]=200;
    states[2].estatisticas=states[2].erros=states[2].filtrados=-1;
    states[2].http[0]=503; states[2].http[1]=503;
    states[3]=s; states[3].configurada=0; states[3].addons=states[3].servicos=states[3].detalhes=0;
    states[3].configAccess=AIO_RESTRICTED;
    const char *stateNames[]={"full-config","manifest-only","error","locked"};
    for(int i=0;i<4;i++) for(int g=0;g<2;g++) {
      char name[160]; snprintf(name,sizeof name,"%s-%s",stateNames[i],g?"glass":"solid");
      ajustes_definir_vidro(g); aioui_shot(5,&states[i]);
      for(int tick=0;tick<120;tick++) { frame(10); SDL_Delay(2); }
      save(argv[1],name);
      if(i==3 && !getenv("AIO_SHOT_STATES_ONLY")) {
        SDL_Event key={0}; key.type=SDL_KEYDOWN; key.key.keysym.sym=SDLK_LEFT; aioui_evento(&key); frame(400);
        snprintf(name,sizeof name,"sidebar-%s",g?"glass":"solid"); save(argv[1],name);
      }
    }
    return 0;
  }
  if(getenv("AIO_SHOT_CONNECT")) {
    // Connect sheet on the dashboard, both materials. Key path only: DOWN DOWN
    // LEFT lands on the connect action, RETURN opens what the user sees.
    for(int g=0;g<2;g++) {
      ajustes_definir_vidro(g); aioui_shot(5,&s);
      for(int f=0;f<80;f++) frame(10);
      SDL_Event key={0}; key.type=SDL_KEYDOWN;
      aioui_shot_connect(AIOPAIR_WAITING);
      for(int f=0;f<60;f++) frame(10);
      save(argv[1],g?"connect-glass":"connect-solid");
      key.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&key); aioui_evento(&key); frame(200);
    }
    return 0;
  }
  const char *names[]={"sem-config","setup-instancia","setup-importar","setup-servicos","setup-pronto","painel","conta","fontes","filtros","catalogos","saude","avancado","links","legendas","titulo-debug"};
  const int scales[]={100,85,90,110,120,130};
  int de=0,ate=11;if(getenv("AIO_SHOT_PASSES"))sscanf(getenv("AIO_SHOT_PASSES"),"%d-%d",&de,&ate);
  int primeira=0,ultima=14;if(getenv("AIO_SHOT_ROUTES"))sscanf(getenv("AIO_SHOT_ROUTES"),"%d-%d",&primeira,&ultima);
  for(int scale=0;scale<6;scale++) for(int glass=0;glass<2;glass++) {
    if(scale*2+glass<de||scale*2+glass>ate)continue;
    gfx_escala_txt_definir(scales[scale]/100.f); ajustes_definir_vidro(glass);
    for(int p=0;p<15;p++) {
      if(p<primeira||p>ultima)continue;
      if(getenv("AIO_SHOT_DASHBOARD") && p!=5 && p!=8) continue;
      aioui_shot(p,&s);
      for(int f=0;f<=80;f++) {
        frame(f?10:0); SDL_Delay(2);
        if(!getenv("AIO_SHOT_STILLS") && scale<2 && (f==0||f==5||f==8||f==10||f==15||f==16||f==25||f==32||f==40)) {
          char name[160]; snprintf(name,sizeof name,"%s-%d-%s-entry-%03d",names[p],scales[scale],glass?"glass":"solid",f*10);save(argv[1],name);
        }
      }
      char name[160]; snprintf(name,sizeof name,"%s-%d-%s",names[p],scales[scale],glass?"glass":"solid");
      save(argv[1],name);
      if(getenv("AIO_SHOT_DASHBOARD") && p==5) {
        SDL_Event key={0}; key.type=SDL_KEYDOWN; key.key.keysym.sym=SDLK_LEFT;
        aioui_evento(&key); frame(800);
        snprintf(name,sizeof name,"sidebar-focus-%d-%s",scales[scale],glass?"glass":"solid");
        save(argv[1],name);
        key.key.keysym.sym=SDLK_RIGHT; aioui_evento(&key); frame(800);
      }
      if(getenv("AIO_SHOT_DASHBOARD") && p==8 && getenv("AIO_SHOT_DETAILS")) {
        const int groups[]={3,7,8};
        const char *details[]={"languages-end","sort","formatter"};
        for(int d=0;d<3;d++) {
          aioui_shot(8,&s); frame(800);
          SDL_Event key={0}; key.type=SDL_KEYDOWN; key.key.keysym.sym=SDLK_DOWN;
          for(int i=0;i<groups[d]/2;i++) aioui_evento(&key);
          if(groups[d]%2) { key.key.keysym.sym=SDLK_RIGHT; aioui_evento(&key); }
          key.key.keysym.sym=SDLK_RETURN; aioui_evento(&key); frame(800);
          if(d==0) { key.key.keysym.sym=SDLK_DOWN; for(int i=0;i<81;i++) aioui_evento(&key); }
          frame(800);
          snprintf(name,sizeof name,"%s-%d-%s",details[d],scales[scale],glass?"glass":"solid"); save(argv[1],name);
        }
      }
      if(!getenv("AIO_SHOT_STILLS") && scale<2) {
        SDL_Event e={0};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_DOWN;aioui_evento(&e);
        for(int f=0;f<=40;f++) {
          frame(f?10:0);
          if(f==0||f==5||f==8||f==10||f==15||f==16||f==25||f==32||f==40) {
            snprintf(name,sizeof name,"%s-%d-%s-focus-%03d",names[p],scales[scale],glass?"glass":"solid",f*10);save(argv[1],name);
          }
        }
        e.key.keysym.sym=SDLK_ESCAPE; aioui_evento(&e);
        for(int f=0;f<=40;f++) {
          frame(f?10:0);
          if(f==0||f==5||f==8||f==10||f==15||f==16||f==25||f==32||f==40) {
            snprintf(name,sizeof name,"%s-%d-%s-back-%03d",names[p],scales[scale],glass?"glass":"solid",f*10);save(argv[1],name);
          }
        }
      }
    }
  }
  if(getenv("AIO_SHOT_STILLS")) return 0;
  // Back reverses from the current progress without destroying the origin.
  aioui_shot(0,&s); frame(160);
  SDL_Event reverse={0}; reverse.type=SDL_KEYDOWN; reverse.key.keysym.sym=SDLK_ESCAPE;
  aioui_evento(&reverse); frame(50); assert(aioui_aberto()&&!aioui_opaco());
  aioui_evento(&reverse); frame(400); assert(aioui_opaco());
  // Interrupt a moving grid row, return, and keep the sheet alive.
  aioui_shot(5,&s); frame(800);
  reverse.key.keysym.sym=SDLK_RIGHT; aioui_evento(&reverse); frame(50);
  reverse.key.keysym.sym=SDLK_DOWN; aioui_evento(&reverse); frame(50);
  reverse.key.keysym.sym=SDLK_UP; aioui_evento(&reverse); frame(400); assert(aioui_aberto());
  gfx_escala_txt_definir(1); ajustes_definir_vidro(1);
  const int times[]={0,80,160,320};
  for(int kind=0;kind<3;kind++) {
    aioui_shot(0,&s);
    if(kind) for(int f=0;f<80;f++) frame(10);
    SDL_Event e={0}; e.type=SDL_KEYDOWN; e.key.keysym.sym=kind==1?SDLK_DOWN:SDLK_ESCAPE;
    if(kind) aioui_evento(&e);
    for(int t=0;t<4;t++) {
      frame(t?times[t]-times[t-1]:0);
      char name[80]; snprintf(name,sizeof name,"%s-%03d",kind==0?"entry":kind==1?"focus":"exit",times[t]); save(argv[1],name);
    }
  }
  aioui_shot(0,&s);
  for(int f=0;f<80;f++) frame(10);
  SDL_Event back={0}; back.type=SDL_KEYDOWN; back.key.keysym.sym=SDLK_ESCAPE;
  aioui_evento(&back);
  assert(aioui_aberto() && "Back must retain the sheet through exit");
  for(int i=0;i<30;i++) aioui_atualizar(.01f,100000+i*10);
  assert(!aioui_aberto());
  AddonRemoto add={.nome="AIOStreams",.url="https://example.invalid/stremio/sample/sample/manifest.json",.ativo=1}; addons_definir_lista(&add,1);
  // Drawing only: opening the list starts manifest network probes.

  for(int frame=0;frame<30;frame++) {
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8); glBindFramebuffer(GL_FRAMEBUFFER,fbo); gfx_novo_quadro(); addonsui_desenhar(100000);
  }
  save(argv[1],"integracao-addons");
  CatItem movie={0}; strcpy(movie.titulo,"Batman: O Cavaleiro das Trevas");
  strcpy(movie.backdrop,"/Volumes/ExternalSSD/tmp/aiostreams-mock/assets/backdrop.png");
  cat_definir(&movie,1); stream_folha_item(0);
  Stream streams[2]={0}; strcpy(streams[0].provedor,"AIOStreams"); strcpy(streams[0].rotulo,"4K · Dolby Vision · MP4"); strcpy(streams[0].arquivo,"Torrentio · TorBox"); strcpy(streams[0].url,"https://example.invalid/video"); streams[0].altura=2160; streams[0].mp4=1; streams[0].tamanhoMB=10035;
  streams[1]=streams[0]; streams[1].altura=1080; streams[1].tamanhoMB=3277; strcpy(streams[1].rotulo,"1080p · Blu-ray · SDR"); strcpy(streams[1].arquivo,"Comet · TorBox");
  stream_definir_alvo("tt0468569"); stream_definir_lista(streams,2); stream_folha_nome("Batman: O Cavaleiro das Trevas"); stream_folha_abrir();
  aioui_shot(5,&s);
  for(int f=0;f<80;f++) frame(10);
  for(int frame=0;frame<40;frame++) {
    aioui_desenhar(100000);
    SDL_Delay(8); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8); stream_folha_atualizar(1.f/60,100000+frame*16); glBindFramebuffer(GL_FRAMEBUFFER,fbo); gfx_novo_quadro(); stream_folha_desenhar(100000+frame*16);
  }
  save(argv[1],"integracao-fontes");
  return 0;
}
