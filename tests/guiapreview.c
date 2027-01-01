/* Offline production guide focus/layout gate and PNG evidence. */
#define xtream_consultar guide_test_consultar
#define main original_guide_shots
#include "guiav5_principal_shot.c"
#undef main
#undef xtream_consultar
static int movie_requests,series_requests,movie_categories,series_categories;
char *guide_test_consultar(const char *server,const char *user,const char *password,const char *action,int seconds,int *status){
  (void)server;(void)user;(void)password;(void)seconds;*status=200;
  if(!strcmp(action,"get_vod_categories")){movie_categories++;return strdup("[{\"category_id\":\"1\",\"category_name\":\"Provider movies\"}]");}
  if(!strcmp(action,"get_series_categories")){series_categories++;return strdup("[{\"category_id\":\"2\",\"category_name\":\"Provider shows\"}]");}
  if(strstr(action,"get_vod_streams")){movie_requests++;return strdup("[{\"stream_id\":1,\"name\":\"Provider movie\"}]");}
  if(strstr(action,"get_series")){series_requests++;return strdup("[{\"series_id\":2,\"name\":\"Provider series\"}]");}
  return strdup("[]");
}
static int failures;
#define CHECK(c, s) do { if(!(c)){fprintf(stderr,"FAIL: %s\n",s);failures++;}else puts("PASS: " s); } while(0)
static void key(SDL_Keycode k){SDL_Event e={.type=SDL_KEYDOWN};e.key.keysym.sym=k;g5ui_event(&e);quadro();}
int main(int argc,char **argv){
  const char *out=argc>1?argv[1]:"/Volumes/ExternalSSD/tmp/rev/guialib";mkdir(out,0755);
  assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER));IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  SDL_Window *w=SDL_CreateWindow("Guide focus proof",0,0,1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);assert(w&&SDL_GL_CreateContext(w));
  glViewport(0,0,1920,1080);gfx_tamanho_alvo(1920,1080);assert(gfx_iniciar());assert(txt_iniciar("deploy/app",1));tex_iniciar(64);gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  const char *source_labels[]={"Adicionar fonte","Add source","Adăugați sursă","Додати джерело","Добавить источник","Ajouter une source","Quelle hinzufügen","Agregar fuente","Aggiungi fonte","Bron toevoegen","Dodaj źródło","Kaynak ekle","Adicionar fonte","Lägg till källa","Tilføj kilde","Legg til kilde","Přidat zdroj","Pridať zdroj","Dodaj vir","Forrás hozzáadása","Pridėti šaltinį","Dodaj izvor","Dodaj izvor","Добавяне на източник","Προσθήκη πηγής","Tambahkan sumber","Thêm nguồn","ソースを追加","添加源","新增來源","إضافة مصدر","Afegeix una font"};
  _Static_assert(sizeof source_labels/sizeof *source_labels==IDIOMA_N,"one label per language");
  for(int language=0;language<IDIOMA_N;language++){
    char path[1024];snprintf(path,sizeof path,"%s/ajustes.txt",getenv("NUVIO_DADOS"));
    FILE *settings=fopen(path,"w");assert(settings);fprintf(settings,"idioma %d\n",language);fclose(settings);
    ajustes_dir(getenv("NUVIO_DADOS"));ajustes_iniciar();
    CHECK(!strcmp(i18n("Adicionar fonte"),source_labels[language]),"Add source names a provider in every language");
  }
  dados_gravar("ajustes.txt","idioma 1\n");ajustes_dir(getenv("NUVIO_DADOS"));ajustes_iniciar();
  ajustes_definir_vidro(0);context();semear();
  nLtvF=1;ltvF[0].tipo=LTV_M3U;ltvF[0].base="";strcpy(ltvF[0].chave,"fixture");
  for(int i=0;i<nCanais;i++)canais[i].base="";
  /* A mixed entry must neither suppress nor disappear after native loading. */
  mixedVod=calloc(1,sizeof *mixedVod);assert(mixedVod);nMixedVod=1;
  mixedVod[0].kind=G5_MOVIE;mixedVod[0].age=-1;
  strcpy(mixedVod[0].source,"fixture");strcpy(mixedVod[0].id,"mixed-movie");strcpy(mixedVod[0].name,"Mixed movie");
  xtream_definir_servidor("https://provider.invalid");xtream_definir_usuario("fixture");xtream_definir_senha("fixture");
  draft.live=0;g5ui_open("vod-filmes");
  CHECK(atomic_load(&busy)&&!source_loaded,"mixed VOD does not mark provider inventory loaded");
  Uint32 wait_started=SDL_GetTicks();
  while((atomic_load(&busy)||movie_categories+series_categories<2)&&SDL_GetTicks()-wait_started<4000){g5ui_update();SDL_Delay(1);}
  /* The provider answers categories first; titles load when a category opens. */
  CHECK(movie_categories==1&&series_categories==1,"mixed VOD still requests provider movie and series categories");
  int mixed=0;for(int i=0;i<count;i++)mixed+=!strcmp(inventory[i].id,"mixed-movie");
  CHECK(mixed==1,"provider completion keeps the mixed movie once");
  {int before=count,m=movie_requests,t=series_requests;g5ui_open("vod-filmes");
   CHECK(count==before&&movie_categories==1&&series_categories==1&&movie_requests==m&&series_requests==t,"reopening VOD neither duplicates entries nor reloads provider");}
  free(mixedVod);mixedVod=NULL;nMixedVod=0;clear_catalog();xtream_esquecer();
  source_loaded=1;epg_so_provedores(1);
  g5ui_open("grade");capture(w,out,"sidebar-hidden");
  unsigned char pixel[4];
  int helper_pixels=0;
  for(int y=156;y<166;y++)for(int x=48;x<1100;x++){
    glReadPixels(x,1079-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    helper_pixels+=pixel[0]>70||pixel[1]>70||pixel[2]>70;
  }
  CHECK(helper_pixels==0,"guide has no helper text below tabs");
  /* The live picture is the page background now. Without one the background is
   * the flat page colour: no veil, no light, no picture box. */
  glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);gd_video(NULL);
  const int corners[][2]={{8,8},{1900,8},{960,540},{8,1070},{1900,1070}};
  for(unsigned i=0;i<sizeof corners/sizeof *corners;i++){
    glReadPixels(corners[i][0],1079-corners[i][1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    CHECK(pixel[0]<20&&pixel[1]<20&&pixel[2]<20&&abs(pixel[0]-pixel[2])<=4,"idle guide background is flat, dark and neutral");
  }
g5ui_open("grade");quadro();
  CHECK(GV_MX<60&&GV_MW>1800,"hidden sidebar gives content full width");
  CHECK(gd_vis(gd_doca())>=4,"grid uses space freed by hero and footer");
  /* G-16/G-17: Left from "now" and Back both land on the category row, never
   * on the retired side library. */
  key(SDLK_LEFT);CHECK(gv_zone==8&&!gv_side_open,"grid Left reaches the category row");
  capture(w,out,"category-row");
  CHECK(GV_MX<60,"category row keeps the full content width");
  key(SDLK_DOWN);CHECK(gv_zone==0&&gv_lin==0,"category row Down restores grid item");
  key(SDLK_ESCAPE);CHECK(g5ui_active()&&gv_zone==8&&!gv_side_open,"Back reaches the category row before leaving");
  key(SDLK_ESCAPE);CHECK(!g5ui_active(),"next Back exits guide");
  g5ui_open("grade");
  inventory=calloc(G5_CAP,sizeof *inventory);count=G5_CAP;
  for(int i=0;i<count;i++){inventory[i].kind=G5_MOVIE;sprintf(inventory[i].name,"Movie %d",i);}
  /* Use registered item targets: both pointer and remote activate these IDs. */
  const int positions[]={0,799,800,801,802,803,804,805,806,807,808,820,823,915,1100,1101,1102,1103,1104,1105,4095};
  for(unsigned i=0;i<sizeof positions/sizeof *positions;i++){
    g5ui_open("grade");g5ui_open("vod-filmes");filter(G5_MOVIE);
    int item_base=focus;focus=item_base+positions[i];quadro();
    int target=-1;for(int j=0;j<num_focus;j++)if(next_focus[j]==focus)target=next_focus[j];
    CHECK(target>=0,"large catalog item has a visible registered target");
    if(target>=0){if(i%2)key(SDLK_RETURN);else point_activate(target,0);CHECK(!strcmp(screen,"vod-titulo")&&selected==positions[i],"large catalog title opens without activating navigation");}
  }
  count=12;
  g5ui_open("grade");g5ui_open("vod-filmes");int item_base=focus;quadro();key(SDLK_LEFT);
  CHECK(focus==800&&nav<0,"VOD first-column Left reaches sidebar");
  key(SDLK_RIGHT);CHECK(focus==item_base,"VOD sidebar Right restores exact item");
  focus=item_base;key(SDLK_UP);CHECK(focus==V21_ID_FILMES&&nav<0,"VOD Up reaches hero actions");
  key(SDLK_RIGHT);CHECK(focus==V21_ID_SERIES,"VOD hero Right reaches TV Shows");
  key(SDLK_UP);CHECK(nav==3,"VOD hero Up reaches active tab");
  key(SDLK_DOWN);CHECK(nav<0&&focus==item_base,"VOD tab Down restores content");
  focus=item_base+11;key(SDLK_RIGHT);CHECK(focus==item_base+11&&!vod_sidebar,"VOD right edge never opens hidden controls");
  focus=item_base;key(SDLK_LEFT);key(SDLK_DOWN);CHECK(vod_sidebar&&focus==801,"VOD sidebar stays in visible controls");
  key(SDLK_RIGHT);CHECK(!vod_sidebar&&focus==item_base,"VOD sidebar preserves item after navigation");
  CHECK(canalPorId(canais[0].id)!=NULL,"enabled source resolves channel");
  ltv_pref("fixture",1)->desligada=1;
  CHECK(canalPorId(canais[0].id)==NULL,"disabled source cannot resolve channel fallback");
  ltv_pref("fixture",1)->desligada=0;
  char addon_key[LTV_CHAVE];ltv_chave_fonte(LTV_ADDON,"https://disabled.test",addon_key,sizeof addon_key);
  ltv_pref(addon_key,1)->desligada=1;CHECK(!guia_fonte_playback_permitida("https://disabled.test"),"disabled addon excluded from playback fallback");
  ltv_pref(addon_key,1)->desligada=0;
  const char *views[]={"grade","cartoes","esportes-ligas"};
  for(unsigned i=0;i<sizeof views/sizeof *views;i++){
    g5ui_open(views[i]);quadro();
    if(!strcmp(views[i],"esportes-ligas"))focus=2070;
    if(!strcmp(views[i],"ajustes"))focus=1949;
    int zone=gv_zone;
    if(!strcmp(views[i],"grade"))gv_tfoc=0;
    if(!strcmp(views[i],"cartoes"))gd_cart_lado=1;
    key(SDLK_LEFT);    CHECK(!gv_side_open,"view Left never opens the retired sidebar");
    if(!strcmp(views[i],"grade")){CHECK(gv_zone==8,"view Left reaches the category row");
      key(SDLK_DOWN);CHECK(gv_zone==zone,"category row Down restores the view");}
    /* 4b4a1f60b redesenhou a aba Cartoes como o proprio navegador de
     * categorias (sanfona + grade 2x3): nao existe mais fileira de categorias
     * (zona 8) nem fileira de favoritos separada nela, entao a esquerda na
     * borda permanece no conteudo. */
    if(!strcmp(views[i],"cartoes"))CHECK(gv_zone==6,"cards Left at the edge stays in the content");
    {if(!strcmp(views[i],"grade"))gv_lin=0;if(!strcmp(views[i],"cartoes")){gd_cart_lin=0;gd_cart_lado=1;}
      if(!strcmp(views[i],"esportes-ligas")){
        /* Modalities, agenda, featured game, page actions, tabs. */
        for(int up=0;up<6&&focus>1105;up++)key(SDLK_UP);
        CHECK(focus==1102,"sports Up reaches top tabs");
        key(SDLK_DOWN);CHECK(focus>=2000,"tabs Down returns to view");
      }else if(!strcmp(views[i],"grade")){
        /* Vertical chain of G-01: tabs, actions, category row, channels. */
        key(SDLK_UP);        CHECK(gv_zone==1||gv_zone==8,"view Up reaches the favourites and category row");
        key(SDLK_UP);CHECK(gv_zone==5&&focus>=1104,"category row Up reaches the page actions");
        key(SDLK_UP);CHECK(gv_zone==5&&focus>=1100&&focus<1104,"page actions Up reaches the top tabs");
        key(SDLK_DOWN);CHECK(gv_zone==5&&focus>=1104,"top tabs Down returns to the page actions");
        key(SDLK_DOWN);CHECK(gv_zone==1||gv_zone==8,"page actions Down returns to the favourites and category row");
        key(SDLK_DOWN);CHECK(gv_zone==zone,"category row Down returns to view");
      }else{
        /* Cadeia vertical da aba Cartoes no desenho de 4b4a1f60b: o conteudo e
         * o proprio navegador de categorias, sem fileiras intermediarias, e a
         * cadeia vai conteudo <-> acoes da pagina <-> abas. As acoes
         * (1104-1107) precisam ser alcancaveis por D-pad — 4b4a1f60b as pulou
         * no gk_seta e o conserto do app vem nesta PR. */
        key(SDLK_UP);CHECK(gv_zone==5&&focus>=1104,"cards content Up reaches the page actions");
        key(SDLK_UP);CHECK(gv_zone==5&&focus>=1100&&focus<1104,"cards page actions Up reaches the top tabs");
        key(SDLK_DOWN);CHECK(gv_zone==5&&focus>=1104,"cards top tabs Down returns to the page actions");
        key(SDLK_DOWN);CHECK(gv_zone==6,"cards page actions Down returns to the content");
      }}
  }
  /* b14840706 redesenhou Gerenciar fontes como pagina cheia: acima da primeira
   * fonte so ha o titulo; «Adicionar fonte» e a organizacao ficam ABAIXO da
   * lista. UP parado na primeira linha e o desenho novo; a conectividade do
   * controle e para baixo, ate «Adicionar fonte». */
  g5ui_open("fontes-gerenciar");quadro();focus=100;key(SDLK_UP);
  CHECK(focus==100,"Sources Up on the first row stays (nothing above in the new design)");
  {int chegou=0;for(int s=0;s<12&&!chegou;s++){key(SDLK_DOWN);chegou=focus==0;}
   CHECK(chegou,"Sources Down reaches Adicionar fonte below the list");}
  g5ui_open("grade");g5ui_open("vod-filmes");quadro();key(SDLK_LEFT);key(SDLK_ESCAPE);
  CHECK(!strcmp(screen,"vod-filmes")&&!vod_sidebar,"VOD Back closes sidebar only");
  key(SDLK_ESCAPE);CHECK(!strcmp(screen,"vod-filmes")&&nav==3,"VOD Back reaches tab bar");
  key(SDLK_ESCAPE);CHECK(!strcmp(screen,"grade"),"VOD tab Back returns one view level");
  gv_zone=0;key(SDLK_ESCAPE);CHECK(gv_zone==8&&g5ui_active(),"guide Back reaches the category row");
  key(SDLK_ESCAPE);CHECK(!g5ui_active(),"guide Back exits from the category row");
  g5ui_open("cartoes");gv_card=gv_lin=0;gd_cart_lado=1;gd_cart_lin=0;
  key(SDLK_PAGEDOWN);CHECK(gd_cart_lin==4,"Cards page key jumps four channels");
  key(SDLK_LEFT);CHECK(!gv_side_open,"Cards first column never opens the retired sidebar");
  gv_card=gv_lin=0;capture(w,out,"cards-large-logos");
  g5ui_open("vod-filmes");capture(w,out,"vod-hidden");
  focus=item_base+6;key(SDLK_LEFT);capture(w,out,"vod-open");
  g5ui_close();return failures?1:0;
}
