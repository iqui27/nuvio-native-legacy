/* Fluxo 05 · Gravar (D-16, D-17, D-18) e Gravar sempre (D-22, D-24). As regras e quem
 * agenda sao de dvrregra.h; aqui so a escolha. Incluido por guiav5ui.c. */
#include "dvrregra.h"
#define GR_ID 5400          /* linhas da folha Gravar */
#define GR_REGRA 5420       /* linhas de Gravar sempre */
static struct{
  int modo,passo;           /* modo 0 = programa do canal, 1 = jogo; passo 1 = como gravar */
  char canal[96],canalNome[128],titulo[160];time_t ini,fim;
  EspEvento ev;int lado;    /* 0 e 1 = time, 2 = campeonato */
  DvrRegra r;
  DvrRegraVez vez[4];int nNovos,nTodos;
}gr;
static int gr_sel=-1,gr_foco0;   /* regra aberta em Gravar sempre; -1 = a lista */

static int aq_choque(const char *canal,const char *nome,const char *titulo,time_t ini,time_t fim);
static const int GR_FOLGA[3][2]={{0,0},{2,10},{5,30}};
static const int GR_GUARDA[4]={3,5,10,0};
static void gr_girar_folga(DvrRegra *r){int i=0;while(i<3&&!(GR_FOLGA[i][0]==r->antes&&GR_FOLGA[i][1]==r->depois))i++;i=(i+1)%3;r->antes=GR_FOLGA[i][0];r->depois=GR_FOLGA[i][1];}
static void gr_girar_guarda(DvrRegra *r){int i=0;while(i<4&&GR_GUARDA[i]!=r->guardar)i++;r->guardar=GR_GUARDA[(i+1)%4];}
static const char *gr_folga(const DvrRegra *r){static char b[60];if(!r->antes&&!r->depois)return i18n("Sem folga");snprintf(b,sizeof b,i18n("%d e %d min"),r->antes,r->depois);return b;}
static const char *gr_guarda(const DvrRegra *r){static char b[60];if(!r->guardar)return i18n("Todas");snprintf(b,sizeof b,i18n("%d gravações"),r->guardar);return b;}
static void gr_quando(time_t t,char *o,size_t n){char d[48],h[16];dvr_dia(t,d,sizeof d);gv_hora(t,h,sizeof h);snprintf(o,n,"%s, %s",d,h);}
static const char *gr_time(int p){const EspParticipante *t=&gr.ev.participantes[p];return t->curto[0]?t->curto:t->nome;}

static void gr_abrir_programa(const char *canal,const char *nome,const char *titulo,time_t ini,time_t fim){
  memset(&gr,0,sizeof gr);gr.ini=ini;gr.fim=fim;
  snprintf(gr.canal,sizeof gr.canal,"%s",canal);snprintf(gr.canalNome,sizeof gr.canalNome,"%s",nome);snprintf(gr.titulo,sizeof gr.titulo,"%s",titulo);
  gr.r.tipo=DVRR_SERIE;gr.r.guardar=5;gr.r.antes=2;gr.r.depois=10;
  snprintf(gr.r.alvo,sizeof gr.r.alvo,"%s",canal);dvrregra_titulo_base(titulo,gr.r.titulo,sizeof gr.r.titulo);
  guia_canal_logo_url(canal,gr.r.logo,sizeof gr.r.logo);
  int i=dvrregra_achar(DVRR_SERIE,canal,titulo);if(i>=0)gr.r=*dvrregra_item(i);
  gr.nTodos=dvrregra_prever_serie(canal,titulo,1,NULL,0);gr.nNovos=dvrregra_prever_serie(canal,titulo,0,gr.vez,4);
  gv_go("dvr-gravar");focus=GR_ID;
}
static void gr_abrir_jogo(const EspEvento *e){
  memset(&gr,0,sizeof gr);gr.modo=1;gr.ev=*e;
  gv_go("dvr-gravar");focus=GR_ID;
}
/* Os jogos que a regra pegaria, do que a agenda ja carregou. */
static int gr_da(const EspEvento *e,int lado){
  if(!e||e->nParticipantes!=2||e->estado>1||strcmp(e->modalidade,gr.ev.modalidade))return 0;
  if(lado==2)return !strcmp(e->ligaId,gr.ev.ligaId);
  const char *id=gr.ev.participantes[lado].id;return !strcmp(e->participantes[0].id,id)||!strcmp(e->participantes[1].id,id);
}
static int gr_jogos(int lado,const EspEvento **out,int max){
  const EspEvento *v[64];int n=0;
  #define GR_POE(E) do{const EspEvento *x=(E);int rep=0;if(gr_da(x,lado)){for(int q=0;q<n&&!rep;q++)rep=!strcmp(v[q]->id,x->id);if(!rep&&n<64)v[n++]=x;}}while(0)
  GR_POE(&gr.ev);
  for(int i=0;i<esportes_favoritos_n();i++)GR_POE(esportes_favoritos_evento(i));
  for(int i=0;i<esportes_eventos_n();i++)GR_POE(esportes_evento(i));
  for(int i=0;i<esportes_catalogo_n();i++)for(int k=0;k<esportes_catalogo_eventos_n(i);k++)GR_POE(esportes_catalogo_evento(i,k));
  #undef GR_POE
  for(int i=1;i<n;i++)for(int j=i;j>0&&v[j]->inicio<v[j-1]->inicio;j--){const EspEvento *t=v[j];v[j]=v[j-1];v[j-1]=t;}
  for(int i=0;out&&i<n&&i<max;i++)out[i]=v[i];
  return n;
}

/* --- folha Gravar --- */
static void gr_folha(void){
  char s[200],h[80];
  if(gr.modo&&gr.passo){                                  /* D-17 */
    unsigned long long livre=0,tot=0;int d=dvr_espaco_disco(&livre,&tot);
    gf_abrir(0,3,72,gr.r.titulo);
    gf(GR_ID,"aj_layers",i18n("Guardar"),i18n(gr.r.guardar?"A mais antiga sai":"Nenhuma sai sozinha"),gr_guarda(&gr.r),GF_SETA);
    gf(GR_ID+1,"aj_timer",i18n("Folga"),i18n("Antes e depois do horário"),gr_folga(&gr.r),GF_SETA);
    if(d){char b[40];dvr_fmt_bytes(livre,b,sizeof b);snprintf(s,sizeof s,i18n("%s livres"),b);}else snprintf(s,sizeof s,"%s",i18n("Sem um lugar para gravar agora"));
    gf(0,"aj_hard-drive",i18n("Guardar em"),s,NULL,GF_NADA);
    float x=GF_X;x+=gf_pilula(GR_ID+2,"aj_circle-dot",i18n("Começar a gravar"),x,gf_y+6);gf_pilula(GR_ID+3,"aj_x",i18n("Cancelar"),x,gf_y+6);
    gf_fechar();return;
  }
  if(gr.modo){                                            /* D-16 */
    int n;
    gf_abrir(1,4,0,i18n("Gravar"));gf_grupo(i18n("O que gravar"));
    gf(GR_ID,"aj_circle-dot",i18n("Só este jogo"),i18n("Até o apito final"),NULL,GF_NADA);
    for(int p=0;p<2;p++){char a[180];int tem;
      dvrregra_alvo_time(&gr.ev,p,a,sizeof a);tem=dvrregra_achar(DVRR_TIME,a,"")>=0;
      n=gr_jogos(p,NULL,0);snprintf(h,sizeof h,i18n("Todos os jogos: %s"),gr_time(p));snprintf(s,sizeof s,i18n("%d na programação"),n);
      gf(GR_ID+1+p,"aj_shield",h,tem?i18n("Já grava sempre"):s,NULL,tem?GF_MARCA:GF_SETA);}
    {char a[180];dvrregra_alvo_liga(&gr.ev,a,sizeof a);int tem=dvrregra_achar(DVRR_LIGA,a,"")>=0;
     n=gr_jogos(2,NULL,0);snprintf(s,sizeof s,i18n("%d jogos, cerca de %d GB"),n,n*8);
     gf(GR_ID+3,"aj_trophy",gr.ev.liga[0]?gr.ev.liga:i18n("Todo o campeonato"),tem?i18n("Já grava sempre"):s,NULL,tem?GF_MARCA:GF_SETA);}
    gf_fechar();return;
  }
  int reg=dvrregra_achar(DVRR_SERIE,gr.canal,gr.titulo),todas=reg>=0?dvrregra_item(reg)->todas:-1;   /* D-18 */
  gf_abrir(2,5,0,i18n("Gravar"));gf_grupo(i18n("O que gravar"));
  {char d[48];dvr_dia(gr.ini,d,sizeof d);gv_hora(gr.fim,h,sizeof h);snprintf(s,sizeof s,i18n("%s, até %s"),d,h);if(s[0]>='a'&&s[0]<='z')s[0]-=32;}
  gf(GR_ID,"aj_circle-dot",i18n("Só este"),s,NULL,GF_NADA);
  {int k=0;while(k<gr.nNovos&&k<4&&gr.vez[k].ini<=gr.ini)k++;
   if(k<gr.nNovos&&k<4){char q[80];gr_quando(gr.vez[k].ini,q,sizeof q);snprintf(s,sizeof s,i18n("Próximo: %s"),q);}else snprintf(s,sizeof s,"%s",i18n("Nenhum outro na programação por enquanto"));}
  gf(GR_ID+1,"aj_list-video",i18n("Episódios novos"),s,NULL,todas==0?GF_MARCA:GF_NADA);
  snprintf(s,sizeof s,i18n("%d na programação"),gr.nTodos);
  gf(GR_ID+2,"aj_layers",i18n("Todos, com reprises"),s,NULL,todas==1?GF_MARCA:GF_NADA);
  gf_grupo(i18n("Como"));
  gf(GR_ID+3,"aj_timer",i18n("Folga"),i18n("Antes e depois do horário"),gr_folga(&gr.r),GF_SETA);
  gf(GR_ID+4,"aj_layers",i18n("Guardar"),i18n(gr.r.guardar?"A mais antiga sai":"Nenhuma sai sozinha"),gr_guarda(&gr.r),GF_SETA);
  gf_fechar();
}
static void gr_escudo(const EspParticipante *p,float x,float y,float l){GLuint t=p->logo[0]?tex_obter_larg(p->logo,l):0;if(t)gfx_logo((GfxRect){x,y,l,l},t,1);else gd_tx(GD_PAPEL(20,600),p->sigla,NV_C_GLASS_FG,x,y+l*.3f,l);}
static void gv_vit_gravar(char *tit,size_t nt,char *exp,size_t ne){
  GfxRect q=GV_VIT;char s[240],w[80];gv_cartao(q);
  if(gr.modo&&gr.passo){                                  /* quantos cabem no disco */
    unsigned long long livre=0,tot=0;int d=dvr_espaco_disco(&livre,&tot),cabe=d?(int)(livre/8000000000ull):0,g=gr.r.guardar;
    const EspParticipante *p=&gr.ev.participantes[gr.lado<2?gr.lado:0];
    if(gr.lado<2)gr_escudo(p,q.x+48,q.y+48,120);else gd_icone("aj_trophy",q.x+68,q.y+68,80,NV_C_GLASS_FG);
    gd_tx(GD_PAPEL(32,700),i18n("Armazenamento interno"),NV_C_TEXT_PRIMARY,q.x+200,q.y+60,780);
    if(d)dvr_fmt_espaco_par(livre,tot,s,sizeof s);else snprintf(s,sizeof s,"%s",i18n("Sem um lugar para gravar agora"));
    gd_tx(GD_PAPEL(22,500),s,NV_C_GLASS_FG_88,q.x+200,q.y+108,780);
    int mostra=cabe>7?7:cabe;
    for(int i=0;i<mostra;i++){int cheio=!g||i<g;GfxRect b={q.x+48+137.0f*(float)i,q.y+220,122,150};unsigned c=cheio?NV_C_HOME21_C_0B0D10:NV_C_GLASS_FG_66;
      gd_cor(b,18,cheio?NV_C_HOME21_C_F4F5F7FF:NV_C_GLASS_KEY,1);gd_icone(cheio?"aj_circle-dot":"aj_plus",b.x+47,b.y+44,28,c);gd_tx(GD_PAPEL(20,600),"8 GB",c,b.x+61-gd_larg(GD_PAPEL(20,600),"8 GB")*.5f,b.y+84,122);}
    gd_tx(GD_PAPEL(21,500),i18n("Estimativa: 8 GB por jogo em HD"),NV_C_GLASS_FG_88,q.x+48,q.y+400,900);
    if(!d)snprintf(tit,nt,"%s",i18n("Sem um lugar para gravar agora"));
    else if(cabe<1)snprintf(tit,nt,"%s",i18n("Não cabe um jogo inteiro"));
    else snprintf(tit,nt,i18n("Cabem uns %d jogos"),cabe);
    if(cabe<1)snprintf(exp,ne,"%s",i18n("Libere espaço ou conecte um pendrive maior antes do jogo."));
    else if(g)snprintf(exp,ne,i18n("Com %d guardadas, a mais antiga sai quando entra uma nova."),g);else snprintf(exp,ne,"%s",i18n("Nada sai sozinho. Quando o espaço acabar, a gravação para."));
    return;
  }
  if(gr.modo){
    int lado=focus==GR_ID+2?1:focus==GR_ID+3?2:0;const EspEvento *v[3];int n;
    if(focus==GR_ID){v[0]=&gr.ev;n=1;}else n=gr_jogos(lado,v,3);
    for(int i=0;i<n&&i<3;i++){const EspEvento *e=v[i];float y=q.y+49+168.0f*(float)i;GfxRect b={q.x+40,y,960,152};
      gd_cor(b,22,NV_C_GLASS_KEY,1);gr_escudo(&e->participantes[0],b.x+28,y+46,60);gr_escudo(&e->participantes[1],b.x+96,y+46,60);
      #define GR_N(p) (e->participantes[p].curto[0]?e->participantes[p].curto:e->participantes[p].nome)
      snprintf(s,sizeof s,"%s \xc3\x97 %s",GR_N(0),GR_N(1));gd_tx(GD_PAPEL(24,700),s,NV_C_TEXT_PRIMARY,b.x+184,y+42,500);
      #undef GR_N
      gr_quando(e->inicio,w,sizeof w);snprintf(s,sizeof s,"%s%s%s",e->estado==1?i18n("Agora"):w,e->nEmissoras?", ":"",e->nEmissoras?e->emissoras[0]:"");gd_tx(GD_PAPEL(21,500),s,NV_C_GLASS_FG_88,b.x+184,y+80,500);
      {const char *k=i18n(e->estado==1?"Grava daqui":e->inicio>time(NULL)+3*86400?"Procura no dia":"Vai procurar o canal");float kw=gd_larg(GD_PAPEL(20,600),k);
       gd_icone(e->estado==1?"aj_circle-dot":"aj_timer",b.x+b.w-kw-60,y+64,24,e->estado==1?NV_C_PRESSURE_CRIT:NV_C_GLASS_FG);gd_tx(GD_PAPEL(20,600),k,NV_C_GLASS_FG,b.x+b.w-kw-28,y+64,kw+8);}}
    if(focus==GR_ID){snprintf(tit,nt,"%s \xc3\x97 %s",gr_time(0),gr_time(1));snprintf(exp,ne,"%s",i18n("Grava só este, no canal que você escolheu."));}
    else{if(lado<2)snprintf(tit,nt,i18n("Todos os jogos: %s"),gr_time(lado));else snprintf(tit,nt,"%s",gr.ev.liga);
      snprintf(exp,ne,"%s",i18n("Cada jogo novo entra sozinho, no canal que transmitir."));}
    return;
  }
  guia_logo_placa(gr.r.logo,gr.canalNome,(GfxRect){q.x+q.w*.5f-190,q.y+50,380,300},40,.8f,2,1);
  if(gr.nNovos)gd_tx(GD_PAPEL(24,700),i18n("Na programação"),NV_C_TEXT_PRIMARY,q.x+40,q.y+420,900);
  for(int i=0;i<gr.nNovos&&i<3;i++){gr_quando(gr.vez[i].ini,w,sizeof w);snprintf(s,sizeof s,"%s \xc2\xb7 %s",w,gr.vez[i].titulo);gd_tx(GD_PAPEL(21,500),s,NV_C_GLASS_FG,q.x+40,q.y+458+34.0f*(float)i,960);}
  snprintf(tit,nt,"%s",gr.r.titulo);
  snprintf(exp,ne,i18n(focus==GR_ID?"Grava só este, em %s.":focus==GR_ID+2?"Grava tudo com este nome em %s, reprises também.":"Grava cada episódio novo em %s."),gr.canalNome);
}

/* --- Gravar sempre (D-22 e D-24) --- */
static const char *gr_icone(const DvrRegra *r){return r->tipo==DVRR_SERIE?"aj_list-video":r->tipo==DVRR_TIME?"aj_shield":"aj_trophy";}
static unsigned long long gr_soma(int i,int *n){DvrGravacao g[24];int k=dvrregra_gravacoes(i,g,24);unsigned long long t=0;for(int j=0;j<k&&j<24;j++)t+=g[j].bytes;*n=k;return t;}
static void gr_regras_folha(void){
  char s[200],b[40];int n=dvrregra_n();
  if(gr_sel>=n)gr_sel=-1;
  if(gr_sel<0){
    int vis=n>9?9:n,top=0,at=focus-GR_REGRA;
    if(n<1){const char *no=i18n("Num programa do Guia, segure OK, escolha Gravar e depois Episódios novos. Num jogo, Gravar jogo.");gf_abrir(1,0,gf_nota_h(no)+8,i18n("Gravar sempre"));gf_grupo(i18n("Nada grava sempre ainda"));gf_nota(no);gf_fechar();return;}
    if(at>=n){at=n-1;if(gv_reg)focus=GR_REGRA+at;}
    if(at<0){at=0;if(gv_reg)focus=GR_REGRA;}
    if(at>=vis)top=at-vis+1;
    gf_abrir(0,vis,0,i18n("Gravar sempre"));
    for(int i=top;i<top+vis;i++){const DvrRegra *r=dvrregra_item(i);int k;unsigned long long t=gr_soma(i,&k);DvrAgendamento a;char q[80];
      dvr_fmt_bytes(t,b,sizeof b);
      if(dvrregra_proximo(i,&a)&&a.estado==DVR_AG_GRAVANDO)snprintf(s,sizeof s,"%s",i18n("Gravando agora"));
      else if(dvrregra_proximo(i,&a)){gr_quando(a.ini,q,sizeof q);snprintf(s,sizeof s,i18n("%d gravadas · próxima: %s"),k,q);}
      else if(k)snprintf(s,sizeof s,i18n("%d gravadas, %s"),k,b);else snprintf(s,sizeof s,"%s",i18n("Esperando a programação"));
      gf(GR_REGRA+i,gr_icone(r),r->titulo,s,NULL,GF_SETA);}
    gf_fechar();return;
  }
  DvrGravacao g[4];const DvrRegra *r=dvrregra_item(gr_sel);int k=dvrregra_gravacoes(gr_sel,g,4),v=k>4?4:k,tot;unsigned long long t=gr_soma(gr_sel,&tot);char grupo[120];
  dvr_fmt_bytes(t,b,sizeof b);
  if(k)snprintf(grupo,sizeof grupo,i18n("%d gravadas, %s"),k,b);else snprintf(grupo,sizeof grupo,"%s",i18n("Nada gravado ainda"));
  gf_abrir(2,v+3,0,r->titulo);gf_grupo(grupo);
  for(int i=0;i<v;i++){gr_quando(g[i].ini,s,sizeof s);gf(GR_REGRA+30+i,"aj_play",g[i].titulo[0]?g[i].titulo:g[i].canalNome,s,NULL,GF_NADA);}
  {DvrAgendamento a;if(dvrregra_proximo(gr_sel,&a)&&a.estado==DVR_AG_GRAVANDO)snprintf(grupo,sizeof grupo,"%s",i18n("Gravando agora"));else if(dvrregra_proximo(gr_sel,&a)){char q[80];gr_quando(a.ini,q,sizeof q);snprintf(grupo,sizeof grupo,i18n("Próxima: %s"),q);}else snprintf(grupo,sizeof grupo,"%s",i18n("Esperando a programação"));}
  gf_grupo(grupo);
  gf(GR_REGRA+34,"aj_layers",i18n("Guardar"),i18n(r->guardar?"A mais antiga sai":"Nenhuma sai sozinha"),gr_guarda(r),GF_SETA);
  gf(GR_REGRA+35,"aj_timer",i18n("Folga"),i18n("Antes e depois do horário"),gr_folga(r),GF_SETA);
  gf(GR_REGRA+36,"aj_square",i18n("Parar de gravar"),i18n("O que já está gravado fica"),NULL,GF_NADA);
  gf_fechar();
}
static void gv_vit_regras(char *tit,size_t nt,char *exp,size_t ne){
  int i=gr_sel>=0?gr_sel:focus-GR_REGRA;const DvrRegra *r=dvrregra_item(i);GfxRect q=GV_VIT;char s[200];gv_cartao(q);
  if(!r){gd_icone("aj_repeat",q.x+q.w*.5f-50,q.y+q.h*.5f-50,100,NV_C_GLASS_FG_45);snprintf(tit,nt,"%s",i18n("Times e séries"));snprintf(exp,ne,"%s",i18n("O que você mandar gravar sempre aparece aqui."));return;}
  if(r->tipo==DVRR_SERIE)guia_logo_placa(r->logo,r->titulo,(GfxRect){q.x+q.w*.5f-190,q.y+40,380,280},40,.8f,2,1);
  else{GLuint t=r->logo[0]?tex_obter_larg(r->logo,240):0;if(t)gfx_logo((GfxRect){q.x+q.w*.5f-120,q.y+50,240,240},t,1);else gd_icone(gr_icone(r),q.x+q.w*.5f-70,q.y+90,140,NV_C_GLASS_FG_45);}
  DvrGravacao g[3];int k=dvrregra_gravacoes(i,g,3);
  for(int j=0;j<k&&j<3;j++){char w[80];gr_quando(g[j].ini,w,sizeof w);snprintf(s,sizeof s,"%s \xc2\xb7 %s",g[j].titulo[0]?g[j].titulo:g[j].canalNome,w);gd_tx(GD_PAPEL(21,500),s,NV_C_GLASS_FG,q.x+40,q.y+450+36.0f*(float)j,960);}
  snprintf(tit,nt,"%s",r->titulo);
  if(focus==GR_REGRA+36)snprintf(exp,ne,"%s",i18n("As próximas não gravam mais. O que já está gravado fica."));
  else if(r->tipo==DVRR_SERIE)snprintf(exp,ne,"%s",i18n(r->todas?"Grava tudo com este nome, reprises também.":"Grava cada episódio novo."));
  else snprintf(exp,ne,"%s",i18n("Cada jogo novo entra sozinho, no canal que transmitir."));
}

/* --- teclas --- */
static int gr_tela(void){return !strcmp(screen,"dvr-gravar")?1:!strcmp(screen,"dvr-regras")?2:0;}
static void gr_sempre_abrir(void){gr_sel=-1;gv_go("dvr-regras");focus=GR_REGRA;}
static void gr_salvar(const DvrRegra *r,const char *aviso){glem_aviso_curto(i18n(dvrregra_salvar(r)?aviso:"Não foi possível salvar"));}
static int gr_ativar(void){
  int t=gr_tela(),k=focus-GR_ID;
  if(!t)return 0;
  if(t==2){
    if(gr_sel<0){if(focus>=GR_REGRA&&focus<GR_REGRA+dvrregra_n()){gr_foco0=focus;gr_sel=focus-GR_REGRA;DvrGravacao g;focus=dvrregra_gravacoes(gr_sel,&g,1)?GR_REGRA+30:GR_REGRA+34;}else if(!dvrregra_n())gv_voltar();return 1;}
    DvrRegra r=*dvrregra_item(gr_sel);
    if(focus>=GR_REGRA+30&&focus<GR_REGRA+34){DvrGravacao g[4];int n=dvrregra_gravacoes(gr_sel,g,4),i=focus-GR_REGRA-30;if(i<n)dvr_tocar(&g[i]);}
    else if(focus==GR_REGRA+34){gr_girar_guarda(&r);dvrregra_salvar(&r);}
    else if(focus==GR_REGRA+35){gr_girar_folga(&r);dvrregra_salvar(&r);}
    else if(focus==GR_REGRA+36){int ok=dvrregra_remover(gr_sel);glem_aviso_curto(i18n(ok?"Não grava mais sempre":"Não foi possível salvar"));if(ok){gr_sel=-1;focus=GR_REGRA;}}
    return 1;
  }
  if(!gr.modo){
    if(k==0&&aq_choque(gr.canal,gr.canalNome,gr.titulo,gr.ini,gr.fim))return 1;
    if(k==0){int ok=dvr_agendar(gr.canal,gr.canalNome,gr.titulo,gr.ini,gr.fim,0);glem_aviso_curto(i18n(ok?"Gravação agendada":"Não foi possível agendar a gravação"));gv_voltar();}
    else if(k==1||k==2){gr.r.todas=k==2;gr_salvar(&gr.r,"Vai gravar sempre");gv_voltar();}
    else if(k==3)gr_girar_folga(&gr.r);else if(k==4)gr_girar_guarda(&gr.r);
    return 1;
  }
  if(gr.passo){
    if(k==0)gr_girar_guarda(&gr.r);else if(k==1)gr_girar_folga(&gr.r);
    else if(k==2){
      if(gr.lado<2)esportes_seguir_time(&gr.ev,gr.lado,1);   /* a agenda do time so chega para quem o segue */
      gr_salvar(&gr.r,"Vai gravar sempre");gv_voltar();
    }else{gr.passo=0;focus=GR_ID+1+gr.lado;}
    return 1;
  }
  if(k==0){gv_voltar();gs_dvr_alternar();return 1;}
  if(k>=1&&k<=3){
    memset(&gr.r,0,sizeof gr.r);gr.lado=k-1;gr.r.guardar=5;gr.r.antes=5;gr.r.depois=30;
    if(gr.lado<2){gr.r.tipo=DVRR_TIME;dvrregra_alvo_time(&gr.ev,gr.lado,gr.r.alvo,sizeof gr.r.alvo);snprintf(gr.r.titulo,sizeof gr.r.titulo,"%s",gr_time(gr.lado));snprintf(gr.r.logo,sizeof gr.r.logo,"%.399s",gr.ev.participantes[gr.lado].logo);}
    else{gr.r.tipo=DVRR_LIGA;dvrregra_alvo_liga(&gr.ev,gr.r.alvo,sizeof gr.r.alvo);snprintf(gr.r.titulo,sizeof gr.r.titulo,"%.159s",gr.ev.liga[0]?gr.ev.liga:gr.ev.ligaId);}
    {int i=dvrregra_achar(gr.r.tipo,gr.r.alvo,"");if(i>=0)gr.r=*dvrregra_item(i);}
    gr.passo=1;focus=GR_ID+2;
  }
  return 1;
}
static int gr_tecla(SDL_Keycode k){
  int t=gr_tela(),ids[14],n=0,i;
  if(!t)return 0;
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){
    if(t==1&&gr.passo){gr.passo=0;focus=GR_ID+1+gr.lado;return 1;}
    if(t==2&&gr_sel>=0){gr_sel=-1;focus=gr_foco0;return 1;}
    return 0;
  }
  if(!gv_arrow(k))return 0;
  if(t==1)for(i=0;i<(gr.modo?4:5);i++)ids[n++]=GR_ID+i;
  else if(gr_sel<0){int d=k==SDLK_DOWN?1:k==SDLK_UP?-1:0,f=focus+d;if(f>=GR_REGRA&&f<GR_REGRA+dvrregra_n())focus=f;return 1;}
  else{DvrGravacao g[4];int v=dvrregra_gravacoes(gr_sel,g,4);for(i=0;i<v&&i<4;i++)ids[n++]=GR_REGRA+30+i;for(i=34;i<37;i++)ids[n++]=GR_REGRA+i;}
  if(t==1&&gr.passo&&(k==SDLK_LEFT||k==SDLK_RIGHT)){if(focus>=GR_ID+2)focus=k==SDLK_RIGHT?GR_ID+3:GR_ID+2;return 1;}
  if(k==SDLK_LEFT||k==SDLK_RIGHT)return 1;
  for(i=0;i<n&&ids[i]!=focus;i++){}
  if(i==n){focus=ids[0];return 1;}
  i+=k==SDLK_DOWN?1:-1;
  if(t==1&&gr.passo&&k==SDLK_UP&&focus==GR_ID+3)i=1;
  if(i>=0&&i<n&&!(t==1&&gr.passo&&ids[i]==GR_ID+3))focus=ids[i];
  return 1;
}
