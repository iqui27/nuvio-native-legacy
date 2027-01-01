/* Fluxo 05 · Guia · Cartoes (Z70PHa, Sk6J3 e lKpsx; movimento T9/T10 em
 * interativo/guia-cartoes.html): a sanfona de canais, com a previa ao vivo dentro
 * do cartao em foco, e as categorias em 2 x 3. Pagina inteira, sem dock. Celular e
 * desktop seguem com a lista antiga (gd_cartoes). Incluido por guiav5_doca.inc. */
/* No fator do texto (gd_pagina) margens, topo e base ficam no mesmo pixel real e a
 * largura que sobra (GK_E, zero em 100%) vai para o texto das linhas da lista. */
#define GK_X ANC(48.0f)
#define GK_Y ANC(126.0f)
#define GK_E (NV_TELA_W-NV_LAYOUT_REAL_W-2*(GK_X-48.0f))
#define GK_W (829.0f+GK_E)
#define GK_FIM ANC(972.0f)
#define GK_PASSO 88.0f
#define GK_ABRE 225.0f     /* quanto a linha aberta empurra as de baixo: 313 - 88 */
#define GK_CX (GK_X+944.0f+GK_E)
#define GK_CY (GK_Y+96.0f)
#define GK_RY (ANC(1062.0f)-48.0f)   /* rodape */
static int gk_tem(void){return layout_tv_ativo()&&gv_total_n>0;}
static int gk_pagina(void){return gk_tem()&&gv_cartoes();}
/* Linhas inteiras na lista, com uma aberta: 7 em 100%. A tecla pergunta fora do desenho. */
static int gk_linhas(void){return 7+(int)floorf((846.0f/gfx_escala_txt()-846.0f)/GK_PASSO);}

typedef struct{
  int i;char id[96],nome[160],base[160],logo[600],titulo[256],prox[256];
  int num,tem,temprox;time_t ini,fim,pini,pfim;
}GkLinha;
static GkLinha gk_l[32];
/* Quatro relogios por linha: abertura, texto aberto, previa e texto fechado. */
typedef struct{int i;float a[4],b[4],t[4],d[4],atraso[4];}GkMov;
static GkMov gk_m[32];
static float gk_rol,gk_rol_v,gk_rolt,gk_rolt_v;
static GfxRect gk_quadro={406,126,471,302};   /* onde a previa toca, em px reais */
static char gk_chave[128];static unsigned gk_visto;static int gk_novo;
/* Trocar de filtro: o que a lista mostrava sai em 80 ms embaixo do novo, e o
 * que continua no mesmo lugar nao pisca. */
#define GK_VIS_N 12
typedef struct{int i;float y,h;}GkVis;
static GkVis gk_vis[GK_VIS_N],gk_sai_vis[GK_VIS_N];
static GkLinha gk_sai_l[GK_VIS_N];static GkMov gk_sai_m[GK_VIS_N];
static int gk_vis_n,gk_sai_n,gk_saindo,gk_filtrou,gk_cruzou;
#define GK_BASE 0x24262BFFu
/* Entrada em cascata: a pagina toda ao chegar, so a lista ao trocar de filtro. */
static float gk_ms_pag=1e6f,gk_ms_lis=1e6f;
static float gk_cascata(float ms,int k,float *dy){
  if(gv_reduzir_movimento()){*dy=0;return 1;}
  float p=anim_clamp((ms-28.0f*(float)k)/260.0f,0,1),e=(float)f05_B((double)p);*dy=16*(1-e);
  return anim_clamp(p*1.6f,0,1);
}
/* O OK afunda a peca e ela volta em mola curta; o sinal de ligado cresce junto. */
static int gk_toque_id=-1;static float gk_toque_ms=1e6f;
static float gk_toque(int id){
  if(id!=gk_toque_id||gv_reduzir_movimento()||gk_toque_ms>=300)return 1;
  float p=gk_toque_ms/300;return 1-.035f*sinf(3.14159f*powf(p,.55f));
}
static void gk_tocar(int id){gk_toque_id=id;gk_toque_ms=0;}

static float gk_val(const GkMov *m,int k){
  float p=m->d[k]<=0?1:anim_clamp((m->t[k]-m->atraso[k])/m->d[k],0,1);
  return m->a[k]+(m->b[k]-m->a[k])*(k?p:(float)f05_B((double)p));
}
static void gk_ir(GkMov *m,int k,float alvo,float dur,float atraso){
  if(m->b[k]==alvo)return;
  m->a[k]=gk_val(m,k);m->b[k]=alvo;m->t[k]=0;m->d[k]=dur;m->atraso[k]=atraso;
}
static GkMov *gk_mov(int i,int on){
  GkMov *m=&gk_m[i&31];
  if(m->i!=i||gk_novo||gv_reduzir_movimento()){
    m->i=i;for(int k=0;k<4;k++){m->a[k]=m->b[k]=(float)(k==3?!on:on);m->t[k]=m->d[k]=m->atraso[k]=0;}
    return m;
  }
  for(int k=0;k<4;k++)m->t[k]+=gv_dt*1000;
  /* Seta presa: a sanfona acompanha em passos curtos. */
  int seg=gd_segura(1)!=0;
  gk_ir(m,0,(float)on,seg?180:320,0);
  gk_ir(m,1,(float)on,on?140:50,on?(seg?30:60):0);
  gk_ir(m,2,(float)on,on?160:90,on?40:0);
  gk_ir(m,3,(float)!on,on?50:120,on?0:90);
  return m;
}
static void gk_copiar(GkLinha *l,int i,GVCh *c){
  l->i=i;snprintf(l->id,sizeof l->id,"%s",c->id);
  {char b[160];snprintf(l->nome,sizeof l->nome,"%s",gv_nome_disp(c,b,sizeof b));}
  snprintf(l->base,sizeof l->base,"%s",c->nome);snprintf(l->logo,sizeof l->logo,"%s",c->logo);l->num=c->num;
  EpgProg *p=gv_prog(c),n;time_t now=time(NULL);
  if(p&&p->ini>now)p=NULL;
  l->tem=p!=NULL;l->ini=p?p->ini:0;l->fim=p?p->fim:0;
  snprintf(l->titulo,sizeof l->titulo,"%s",p?p->titulo:l->nome);
  l->temprox=gv_proximo_apos(c->id,p,&n);
  l->pini=l->temprox?n.ini:0;l->pfim=l->temprox?n.fim:0;
  snprintf(l->prox,sizeof l->prox,"%s",l->temprox?n.titulo:"");
}
/* 21:00 |=====----| 22:05. `grossa` 0 e a regua fina do que vem depois. */
static void gk_regua(float x,float y,float w,time_t ini,time_t fim,int grossa){
  char a[16],b[16];TxtEstilo e=GD_PAPEL(16,500);gd_hora(ini,a,sizeof a);gd_hora(fim,b,sizeof b);
  float wa=gd_tx(e,a,NV_C_TEXT_SECONDARY,x,y,80),wb=gd_larg(e,b),x0=x+wa+7,x1=x+w-wb-7;
  gd_tx(e,b,NV_C_TEXT_SECONDARY,x+w-wb,y,80);
  gd_cor((GfxRect){x0,y+5,1,9},0,NV_C_GLASS_FG_66,1);gd_cor((GfxRect){x1-1,y+5,1,9},0,NV_C_GLASS_FG_66,1);
  float bx=x0+8,bw=x1-9-bx;if(bw<8)return;
  if(!grossa){gd_cor((GfxRect){bx,y+9,bw,2},1,NV_C_GLASS_FG,.32f);return;}
  gd_cor((GfxRect){bx,y+8,bw,4},2,NV_C_GLASS_KEY,1.6f);
  if(fim>ini)gd_cor((GfxRect){bx,y+8,fmaxf(4,bw*anim_clamp((float)(time(NULL)-ini)/(float)(fim-ini),0,1)),4},2,NV_C_TEXT_PRIMARY,1);
}
/* Sem video: a marca grande sobre um claro da cor dela, e nao um quadro vazio. */
static void gk_capa(const GkLinha *l,GfxRect q){
  float c[3]={.14f,.15f,.17f};
  gd_cor(q,24,NV_C_HOME21_C_0D0E11,1);
  if(guia_logo_cor(l->logo,c)){float m=fmaxf(c[0],fmaxf(c[1],c[2]));if(m>.01f)for(int k=0;k<3;k++)c[k]=c[k]/m*.30f;}
  float p[2]={0,1};unsigned t=((unsigned)(c[0]*255)<<24)|((unsigned)(c[1]*255)<<16)|((unsigned)(c[2]*255)<<8);
  unsigned g[2]={t|0xD0u,t};
  gfx_degrade(q,24,0,2,p,g);
  if(q.h>200)guia_logo_placa(l->logo,l->base,(GfxRect){q.x+q.w*.5f-105,q.y+q.h*.5f-88,210,140},30,.8f,0,1);
}
static void gk_linha(GkLinha *l,GkMov *m,float y,int foco,float a){
  float e=gk_val(m,0),c=gk_val(m,1),pv=gk_val(m,2),os=gk_val(m,3),z=powf(e,2.5f),h=anim_mistura(78,302,e),x=GK_X,le=GK_E,lm=le*.5f;
  float og=gfx_opacidade_grupo;char b[320],hh[16];
  if(foco){x+=gv_edge_x;y+=gv_edge_y;}
  gfx_opacidade_grupo=og*a;
  /* O texto do cartao aberto so existe com a caixa quase aberta: a regua, que
   * desce de y+45 a y+204, ja passou pelas linhas dele. */
  c*=anim_clamp((e-.86f)/.12f,0,1);
  if(foco)gd_sombra((GfxRect){x,y,GK_W,h},24,.7f*e);
  if(e>.002f)gd_cor((GfxRect){x,y,GK_W,h},24,NV_C_HOME21_C_131417,e);
  if(pv>.002f){
    GfxRect q={x+358+le,y,471,h};
    /* So o canal que esta mesmo no ar abre o furo do video; ate la, a marca dele. */
    int vivo=!gk_saindo&&player_mini_no_guia_ativo()&&guia_preview_no_ar()&&player_id_canal()&&
      !strcmp(guia_canal_grupo_id(l->id),guia_canal_grupo_id(player_id_canal()));
    gfx_opacidade_grupo=og*a*pv;
    static float capa=1;static char dono[96];   /* a marca sobre o video, que chega em fusao */
    if(!gk_saindo&&(foco||e>.99f)){
      if(strcmp(dono,l->id)){snprintf(dono,sizeof dono,"%s",l->id);capa=1;}
      capa=vivo&&pv>.98f?(gv_reduzir_movimento()?0:fmaxf(0,capa-gv_dt/.32f)):1;
    }
    float cobre=!strcmp(dono,l->id)?capa:1;
    if(gd_video_fixture)gfx_arte_cover(q,gd_video_fixture,gd_video_fixture_asp,24,0,1);
    else{
      if(vivo&&pv>.98f)gfx_furo_raio(q,24/q.h);
      if(cobre>.002f){
        gfx_opacidade_grupo=og*a*pv*cobre;
        gk_capa(l,q);
        if(e>.99f&&gd_sintonizando()&&!strcmp(guia_canal_grupo_id(l->id),guia_canal_grupo_id(player_id_canal()))){
          plrui_anel_solto(q.x+q.w-46,q.y+46,14,SDL_GetTicks(),.9f);
          const char *t=i18n("Abrindo…");gd_tx(GD_PAPEL(18,600),t,NV_C_TEXT_PRIMARY,q.x+q.w-74-gd_larg(GD_PAPEL(18,600),t),q.y+35,200);
        }
        gfx_opacidade_grupo=og*a*pv;
      }
    }
    if(h>160){
      float p[2]={0,1};unsigned v[2]={0x08080A00u,0x08080A99u};
      gfx_degrade((GfxRect){q.x,q.y+q.h*.5f,q.w,q.h*.5f},24,0,2,p,v);
    }
    if(foco&&c>.002f){
      const char *t=i18n(vivo||ajustes_guia_previa_destacar()||!guia_preview_ligado()?"Assistir":"Ver prévia");float w=gd_larg(GD_PAPEL(18,600),t)+66;
      gfx_opacidade_grupo=og*a*c;
      gd_cor((GfxRect){x+378+le,y+h-59,w,40},20,GD_PAPEL_COR,1);
      gd_tx(GD_PAPEL(16,700),"OK",NV_C_HOME21_C_0B0D10,x+394+le,y+h-49,40);
      gd_tx(GD_PAPEL(18,600),t,NV_C_HOME21_C_0B0D10,x+428+le,y+h-50,w);
    }
  }
  gfx_opacidade_grupo=og*a;
  /* A marca: disco na linha fechada, ponta da capsula com o nome na aberta. */
  float lx=x+19*z,ly=y+anim_mistura(15,28,e),lh=anim_mistura(48,56,e),nw=gd_larg(GD_PAPEL(22,400),l->nome);
  float cw=fminf(68+nw+24,320+le),w=anim_mistura(48,cw,z);
  /* A capsula e a placa da logo sao uma peca so, na cor de fundo da marca. */
  float cor[3]={.141f,.149f,.169f};guia_logo_cor(l->logo,cor);
  int clara=cor[0]*.299f+cor[1]*.587f+cor[2]*.114f>.62f;
  if(z>.002f)gfx_cor((GfxRect){lx,ly,w,lh},.5f,cor[0],cor[1],cor[2],1);
  guia_logo_placa(l->logo,l->base,(GfxRect){lx,ly,lh,lh},lh*.5f,.68f,0,1);
  if(c>.002f){
    gfx_opacidade_grupo=og*a*c;
    gd_tx(GD_PAPEL(22,500),l->nome,clara?NV_C_HOME21_C_0B0D10:NV_C_TEXT_PRIMARY,lx+68,ly+14,cw-86);
    char num[64]={0};float nm=0;
    if(l->num>0){snprintf(num,sizeof num,i18n("Canal %d"),l->num);nm=gd_larg(GD_PAPEL(18,500),num);}
    int cabe=l->num>0&&19+cw+16+nm<=350+le;   /* ate antes da previa, em qualquer idioma */
    if(cabe)gd_tx(GD_PAPEL(18,500),num,NV_C_TEXT_SECONDARY,x+19+cw+16,y+45,nm+1);
    if(l->tem){int min=(int)((l->fim-time(NULL)+59)/60);if(min<0)min=0;snprintf(b,sizeof b,i18n("faltam %d min"),min);}
    else snprintf(b,sizeof b,"%s",i18n("Horário não informado"));
    if(l->num>0&&!cabe){
      char q[64];snprintf(q,sizeof q,i18n("Canal %d"),l->num);size_t u=strlen(b);snprintf(b+u,sizeof b-u," · %s",q);
      /* Sem horario nao ha regua: o numero que nao cabe desce uma linha. */
      if(!l->tem&&gd_larg(GD_PAPEL(22,400),b)>322+le){b[u]=0;gd_tx(GD_PAPEL(22,400),q,NV_C_TEXT_SECONDARY,x+26,y+192,322+le);}
    }
    gd_tx(GD_PAPEL(22,400),b,NV_C_TEXT_SECONDARY,x+26,y+162,322+le);
    if(l->temprox){gd_hora(l->pini,hh,sizeof hh);snprintf(b,sizeof b,i18n("A seguir às %s"),hh);}
    else snprintf(b,sizeof b,"%s",i18n("A seguir"));
    gd_tx(GD_PAPEL(16,500),b,NV_C_GLASS_FG_66,x+26,y+240,322+le);
    gd_tx(GD_PAPEL(18,600),l->temprox?l->prox:i18n("Sem dados do guia"),NV_C_TEXT_PRIMARY,x+26,y+265,322+le);
  }
  if(os>.002f){
    gfx_opacidade_grupo=og*a*os;
    if(!l->tem){
      if(l->num>0)snprintf(b,sizeof b,i18n("Canal %d · horário não informado"),l->num);else snprintf(b,sizeof b,"%s",i18n("Horário não informado"));
      /* Viaja com a regua: parada, o titulo que desce passava por cima dela. */
      gd_tx(GD_PAPEL(16,500),b,NV_C_GLASS_FG_66,x+anim_mistura(64,26,e),y+anim_mistura(46,204,e),375+lm);
    }
    snprintf(b,sizeof b,i18n("A seguir · %s"),l->temprox?l->prox:i18n("sem dados do guia"));
    gd_tx(GD_PAPEL(19,400),b,NV_C_TEXT_SECONDARY,x+455+lm,y+(l->temprox?15:28),374+lm);
    if(l->temprox)gk_regua(x+455+lm,y+44,374+lm,l->pini,l->pfim,0);
  }
  gfx_opacidade_grupo=og*a;
  /* O titulo cresce no lugar, um so: o corpo troca no meio do caminho, sem duas
   * letras sobrepostas. O que nao cabe numa linha do cartao aberto ganha duas:
   * o resto sai do fim da primeira e ja entra embaixo a um terco da abertura,
   * quando a regua passou dali. Fechando, faz o caminho de volta. */
  {
    int longo=gd_larg(GD_PAPEL(34,700),l->titulo)>320+le;TxtEstilo g=longo?GD_PAPEL(26,700):GD_PAPEL(34,700),pe=GD_PAPEL(22,500);
    float raz=(longo?26.0f:34.0f)/22.0f;
    int meio=e>.001f&&e<.999f,grande=e>=.5f;
    size_t q=longo&&e>.001f?gd_quebra(g,l->titulo,322+le):0;
    float tx=x+anim_mistura(64,26,z),ty=y+anim_mistura(13,q?94:longo?114:108,e),mw=grande?322+le:375+lm;
    const char *t=l->titulo,*r="";char um[256];
    if(q){snprintf(um,sizeof um,"%.*s",(int)q,l->titulo);t=um;r=l->titulo+q;}
    if(meio)gfx_transformar(tx,ty,grande?anim_mistura(1/raz,1,e):anim_mistura(1,raz,e),0,0);
    gd_tx(grande?g:pe,t,NV_C_TEXT_PRIMARY,tx,ty,mw);
    if(q){
      float k1=anim_clamp((.34f-e)/.14f,0,1),k2=anim_clamp((e-.34f)/.14f,0,1);
      if(k1>0){float w=(float)gd_medir(pe,um);gfx_opacidade_grupo=og*a*k1;gd_tx(pe,r,NV_C_TEXT_PRIMARY,tx+w,ty,mw-w);}
      /* Antes da troca de corpo o passo da linha e o mesmo na tela (31/raz antes da escala). */
      if(k2>0){while(*r==' ')r++;gfx_opacidade_grupo=og*a*k2;gd_tx(grande?g:pe,r,NV_C_TEXT_PRIMARY,tx,ty+(grande?31:31/raz),mw);}
      gfx_opacidade_grupo=og*a;
    }
    if(meio)gfx_sem_transformar();
  }
  /* A regua do que esta no ar viaja de uma pose a outra, sem sumir. */
  if(l->tem)gk_regua(x+anim_mistura(64,26,e),y+anim_mistura(45,204,e),anim_mistura(352+lm,308+le,e),l->ini,l->fim,1);
  if(foco)gfx_anel_fora((GfxRect){x,y,GK_W,h},24/h,0,3,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),1);
  gfx_opacidade_grupo=og;
}
/* Guarda o que o ultimo quadro mostrou, antes de a lista nova escrever por cima. */
static void gk_sair(void){
  gk_sai_n=0;
  for(int n=0;n<gk_vis_n;n++){
    int i=gk_vis[n].i;const GkLinha *l=&gk_l[i&31];const GkMov *m=&gk_m[i&31];
    if(l->i!=i||m->i!=i)continue;
    GkMov *q=&gk_sai_m[gk_sai_n];*q=*m;
    for(int k=0;k<4;k++){q->a[k]=q->b[k]=gk_val(m,k);q->t[k]=q->d[k]=q->atraso[k]=0;}
    gk_sai_l[gk_sai_n]=*l;gk_sai_vis[gk_sai_n]=gk_vis[n];gk_sai_n++;
  }
}
static int gk_mesmo(const GkLinha *l,float y,float h,int n){
  return !strcmp(gk_sai_l[n].id,l->id)&&fabsf(gk_sai_vis[n].y-y)<1&&fabsf(gk_sai_vis[n].h-h)<1;
}
static void gk_lista(int foco){
  if(gv_reduzir_movimento()||gk_novo){gk_rol=(float)gv_off;gk_rol_v=0;}
  else gk_rol=gd_rolar(&gk_rol_v,gk_rol,(float)gv_off);
  if(fabsf(gk_rol-(float)gv_off)<.002f)gk_rol=(float)gv_off;
  int i0=(int)floorf(gk_rol);if(i0<0)i0=0;
  float soma=0,og=gfx_opacidade_grupo;
  GfxRecorteAnt clip=gfx_recorte_dentro(GK_X-14,GK_Y-6,GK_W+28,GK_FIM-GK_Y+12);
  float sai=gk_sai_n&&!gv_reduzir_movimento()?anim_clamp(1-gk_ms_lis/80,0,1):0;
  if(!sai&&gk_ms_lis>300)gk_sai_n=0;
  /* As que ficam desenham direto, sem fusao; as outras saem por baixo. */
  for(int n=0;n<gk_sai_n&&sai>0;n++){
    int fica=0;
    for(int j=0,s2=0;j<gv_n&&!fica;j++){
      int i=gv_off+j;float e=i==gd_cart_lin?1:0,y=GK_Y+(float)j*GK_PASSO+(float)s2*GK_ABRE,h=anim_mistura(78,302,e);
      s2+=(int)e;
      fica=!strcmp(gk_sai_l[n].id,gv_ch[j].id)&&fabsf(gk_sai_vis[n].y-y)<1&&fabsf(gk_sai_vis[n].h-h)<1;
    }
    if(fica)continue;
    gk_saindo=1;gk_linha(&gk_sai_l[n],&gk_sai_m[n],gk_sai_vis[n].y,0,sai);gk_saindo=0;
  }
  gk_vis_n=0;
  if(gv_match<1){
    gd_tx(GD_PAPEL(34,700),i18n("Nenhum canal aqui"),NV_C_TEXT_PRIMARY,GK_X,GK_Y+8,GK_W);
    gd_tx(GD_PAPEL(22,400),i18n("Escolha outra categoria, ou Voltar para ver todos os canais."),NV_C_TEXT_SECONDARY,GK_X,GK_Y+62,GK_W);
  }
  for(int i=i0;i<gv_match;i++){
    int k=i-gv_off;GkLinha *l=&gk_l[i&31];
    if(k>=0&&k<gv_n)gk_copiar(l,i,&gv_ch[k]);else if(l->i!=i)continue;
    GkMov *m=gk_mov(i,i==gd_cart_lin);
    float e=gk_val(m,0),y=GK_Y+((float)i-gk_rol)*GK_PASSO+soma*GK_ABRE,h=anim_mistura(78,302,e);
    soma+=e;
    if(y>GK_FIM)break;
    /* A que sai por cima apaga antes de o recorte fatiar o titulo (y+13). */
    float a=anim_clamp(1-(y+h-GK_FIM)/40,0,1);if(y<GK_Y-2)a*=anim_clamp(1-(GK_Y-2-y)/anim_mistura(24,60,e),0,1);
    if(i==gd_cart_lin){float s=gfx_escala();gk_quadro=(GfxRect){(GK_X+358+GK_E)*s,(GK_Y+(float)(i-gv_off)*GK_PASSO)*s,471*s,302*s};}
    float dy=0;int fica=0;
    for(int n=0;n<gk_sai_n&&!fica;n++)fica=gk_mesmo(l,y,h,n);
    /* Chegando a pagina, em cascata; trocando de filtro, fusao (MOVIMENTO 5). */
    if(!gk_filtrou){float al=gk_cascata(gk_ms_lis,i-i0,&dy);if(!gk_cruzou)a*=al;}
    else if(!fica&&!gv_reduzir_movimento())a*=anim_suave((gk_ms_lis-40)/110);
    float es=gk_toque(1000+i);
    if(a>.004f&&gk_vis_n<GK_VIS_N)gk_vis[gk_vis_n++]=(GkVis){i,y,h};
    if(a>.004f){if(es<1)gfx_transformar(GK_X+GK_W*.5f,y+h*.5f,es,0,0);gk_linha(l,m,y+dy,foco&&gd_cart_lado&&i==gd_cart_lin,a);if(es<1)gfx_sem_transformar();
      if(k>=0&&a>.9f)ponteiro_alvo(GK_X,y,GK_W,h,point_focus,point_activate,GD_ID_CARTAO+i,0);}
  }
  gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
}
/* --- categorias ------------------------------------------------------------------ */
static void gk_cat(int k,GfxRect base,float f){
  GdTile t;if(!gd_tile_get(k,&t))return;
  GfxRect r=gv_ff_ceder(base,f);float v=gv_ff_tinta(f);char s[140];
  int ativo=!strcmp(gv_grupo,t.grupo)&&!gv_fonte[0];
  gd_cor(r,20,NV_C_GLASS_SOLID,1);gd_papel_foco(r,20,f);
  unsigned c1=gd_mistura(NV_C_TEXT_PRIMARY,NV_C_HOME21_C_0B0D10,v),c2=gd_mistura(NV_C_TEXT_SECONDARY,NV_C_HOME21_C_393D47,v);
  /* Categoria sem icone proprio mostra a marca do primeiro canal dela, como HBO e Telecine. */
  const char *logo=NULL,*nome=NULL;
  if(k>=2&&!strcmp(t.icone,"aj_tv-minimal-play"))for(int j=0;j<3&&!(logo&&logo[0]);j++){
    int a=gv_cat_amostra[k-2][j];
    if(!a||!guia_canal_campos(a-1,NULL,&nome,&logo,NULL,NULL))logo=NULL;
    if(logo&&logo[0]&&tex_falhou(logo))logo=NULL;
  }
  if(logo&&logo[0]&&tex_obter_larg(logo,150)){
    /* Marca recortada fica solta no cartao, como HBO e Telecine na prancha; no foco
     * claro, e quando traz fundo proprio, ela ganha a placa. */
    if(v>0||!guia_logo_solta(logo,(GfxRect){r.x+24,r.y+22,104,56},1))guia_logo_placa(logo,nome,(GfxRect){r.x+24,r.y+22,92,58},14,0,f,1);
  }
  else gd_icone(!strcmp(t.icone,"aj_baby")?"aj_blocks":t.icone,r.x+24,r.y+24,36,c1);
  if(ativo){
    float p=gk_toque_id==k&&!gv_reduzir_movimento()?anim_clamp(gk_toque_ms/260,0,1):1,s2=36*(.5f+.5f*(float)f05_B((double)p));
    GfxRect b={r.x+r.w-42-s2*.5f,r.y+42-s2*.5f,s2,s2};
    gd_cor(b,s2*.5f,gd_mistura(NV_C_TEXT_PRIMARY,NV_C_HOME21_C_0B0D10,v),p);gd_icone("aj_check",b.x+s2*.22f,b.y+s2*.22f,s2*.56f,gd_mistura(NV_C_HOME21_C_0B0D10,NV_C_TEXT_PRIMARY,v));
  }
  gd_tx(GD_PAPEL(26,600),t.nome,c1,r.x+24,r.y+120,382);
  if(f>.5f&&!ativo)snprintf(s,sizeof s,"%s",i18n(k?"OK mostra só estes canais":"OK mostra todos os canais"));
  else if(f>.5f&&k)snprintf(s,sizeof s,"%s",i18n("OK limpa o filtro"));
  else snprintf(s,sizeof s,i18n(t.n==1?"%s canal":"%s canais"),gd_int(t.n));
  gd_tx(GD_PAPEL(19,400),s,c2,r.x+24,r.y+157,382);
}
static void gk_categorias(int foco){
  static char dono;int nt=gd_tile_count(),linhas=(nt+1)/2,topo=gd_cart_scroll_limitado(2,3);
  gd_tx(GD_PAPEL(34,700),i18n("Categorias"),NV_C_TEXT_PRIMARY,GK_CX,GK_CY-100,600);
  gd_tx(GD_PAPEL(21,400),i18n("Escolha por rede ou pelo que quer assistir."),NV_C_TEXT_SECONDARY,GK_CX,GK_CY-49,880);
  if(gv_reduzir_movimento()||gk_novo){gk_rolt=(float)topo;gk_rolt_v=0;}
  else gk_rolt=gd_rolar(&gk_rolt_v,gk_rolt,(float)topo);
  int anda=fabsf(gk_rolt-(float)topo)>.002f;GfxRecorteAnt clip={0};
  if(anda)clip=gfx_recorte_dentro(GK_CX-20,GK_CY-6,920,684);
  if(!anda)gk_rolt=(float)topo;
  for(int l=(int)floorf(fmaxf(0,gk_rolt));l<linhas&&l<(int)ceilf(gk_rolt)+3;l++)for(int c=0;c<2;c++){
    int k=l*2+c;if(k>=nt)break;
    GfxRect r={GK_CX+450.0f*(float)c,GK_CY+((float)l-gk_rolt)*228,430,204};
    float dy,ca=gk_cascata(gk_ms_pag,(l-topo)*2+c+1,&dy),es=gk_toque(k),oa=gfx_opacidade_grupo;
    gfx_opacidade_grupo=oa*(gk_cruzou?1:ca);if(es<1)gfx_transformar(r.x+215,r.y+102,es,0,0);
    gk_cat(k,(GfxRect){r.x,r.y+dy,r.w,r.h},gv_ff_de(&dono,k,foco&&!gd_cart_lado&&k==gv_card));
    if(es<1)gfx_sem_transformar();
    gfx_opacidade_grupo=oa;
    if(l>=topo&&l<topo+3)ponteiro_alvo(r.x,GK_CY+(float)(l-topo)*228,r.w,r.h,point_focus,point_activate,GD_ID_TILE+k,0);
  }
  if(anda)gfx_recorte_voltar(clip);
  gd_icone("aj_list-filter",GK_CX,GK_RY-94,24,NV_C_TEXT_SECONDARY);
  gd_tx(GD_PAPEL(20,400),i18n("OK filtra a lista. Voltar limpa o filtro."),NV_C_TEXT_SECONDARY,GK_CX+38,GK_RY-95,640);
  if(nt>6){char b[80];int ate=topo*2+6>nt?nt:topo*2+6;snprintf(b,sizeof b,i18n("%d–%d de %d"),topo*2+1,ate,nt);
    gd_tx(GD_PAPEL(20,500),b,NV_C_GLASS_FG_66,GK_X+1824+GK_E-gd_larg(GD_PAPEL(20,500),b),GK_RY-95,200);}
}
/* --- rodape: o filtro em uso, a fonte e a cobertura do guia ------------------------- */
static void gk_rodape(void){
  static struct{char fonte[260];int cob;}r;static Uint32 em;
  if(!em||SDL_GetTicks()-em>3000){
    GuiaFonteSaude f;int n=0,c=0,g=0;long long at=0;char nome[160]="";
    for(int i=0;guia_fonte_saude(i,&f);i++)if(guia_fonte_ligada(i)){if(!n++)snprintf(nome,sizeof nome,"%s",f.nome);c+=f.canais;g+=f.comGuia;if(f.atualizada>at)at=f.atualizada;}
    char q[80]="";long long s=at>0?(long long)time(NULL)-at:-1;
    if(s>=0&&s<120)snprintf(q,sizeof q,"%s",i18n("sincronizado agora"));
    else if(s>=0&&s<7200)snprintf(q,sizeof q,i18n("sincronizado há %d min"),(int)(s/60));
    else if(s>=0&&s<172800)snprintf(q,sizeof q,i18n("sincronizado há %d h"),(int)(s/3600));
    if(n>1)snprintf(nome,sizeof nome,i18n("%d fontes"),n);
    snprintf(r.fonte,sizeof r.fonte,"%s%s%s",nome,q[0]?" · ":"",q);r.cob=c>0?(int)(100.0f*(float)g/(float)c+.5f):-1;em=SDL_GetTicks()|1;
  }
  char b[160];const char *t=gv_grupo[0]?(!strcmp(gv_grupo,GV_FAV)?i18n("Favoritos"):!strcmp(gv_grupo,GV_RECENT)?i18n("Recentes"):gv_grupo):i18n("Todos os canais");
  gd_cor((GfxRect){GK_X,GK_RY,1824+GK_E,48},14,NV_C_GLASS_ISLAND,1);
  float x=GK_X+16;TxtEstilo e=GD_PAPEL(18,600),n=GD_PAPEL(18,500);
  float tw=fminf(gd_larg(e,t),420),nw=gd_larg(e,gd_int(gv_match));
  gd_cor((GfxRect){x,GK_RY+5,tw+nw+86,38},12,NV_C_GLASS_SEG_ON,1);
  gd_icone("aj_tv",x+12,GK_RY+14,20,NV_C_TEXT_PRIMARY);gd_tx(e,t,NV_C_TEXT_PRIMARY,x+42,GK_RY+13,tw+2);
  gd_cor((GfxRect){x+tw+54,GK_RY+11,nw+20,26},8,NV_C_GLASS_SEG,1);gd_tx(e,gd_int(gv_match),NV_C_TEXT_PRIMARY,x+tw+64,GK_RY+13,nw+4);
  x+=tw+nw+86+24;
  /* Tudo preso a faixa: em 90% e 115% GK_RY e GK_E mudam. */
  if(r.fonte[0]){gd_cor((GfxRect){x,GK_RY+20,8,8},4,NV_C_PRESSURE_OK,1);gd_tx(n,r.fonte,NV_C_TEXT_SECONDARY,x+18,GK_RY+13,620);}
  float d=GK_X+1824+GK_E-20;
  if(r.cob>=0){snprintf(b,sizeof b,i18n("Guia · %d%%"),r.cob);d-=gd_larg(n,b);gd_tx(n,b,NV_C_TEXT_SECONDARY,d,GK_RY+13,300);d-=30;gd_icone("aj_shield-check",d,GK_RY+14,20,NV_C_PRESSURE_OK);d-=28;}
  snprintf(b,sizeof b,i18n("Favoritos (%s)"),gd_int(gv_favs));d-=gd_larg(e,b);gd_tx(e,b,NV_C_TEXT_PRIMARY,d,GK_RY+13,300);d-=30;gd_icone("aj_star",d,GK_RY+14,20,NV_C_TEXT_PRIMARY);
}
/* A pagina com alfa `t`, sobre a dock que sai (160 ms); as pecas chegam em cascata. */
static void gk_desenhar(float t){
  if(gv_cartoes()&&!gv_overlay()&&gv_zone!=6&&gv_zone!=5){gv_zone=6;focus=-1;}
  if(gv_match<1&&gv_zone==6)gd_cart_lado=0;
  char ch[128];snprintf(ch,sizeof ch,"%s|%s",gv_grupo,gv_fonte);
  gk_novo=strcmp(ch,gk_chave)||g5_quadro_seq-gk_visto>1;gk_visto=g5_quadro_seq;snprintf(gk_chave,sizeof gk_chave,"%s",ch);
  /* Trocar de filtro refaz so a lista; o resto da pagina fica parado. */
  static char ult[128];static unsigned antes;
  /* Vindo da Grade a fusao e da pagina inteira: a cascata so move as pecas,
   * senao as duas opacidades se somam e a tela fica vazia entre uma e outra. */
  if(g5_quadro_seq-antes>2){gk_ms_pag=gk_ms_lis=0;gk_cruzou=t<1;gk_sai_n=gk_vis_n=gk_filtrou=0;snprintf(ult,sizeof ult,"%s",ch);}
  else if(strcmp(ult,ch)){gk_sair();gk_ms_lis=0;gk_filtrou=1;snprintf(ult,sizeof ult,"%s",ch);}
  antes=g5_quadro_seq;
  float ms=fminf(gv_dt,.034f)*1000;gk_ms_pag+=ms;gk_ms_lis+=ms;gk_toque_ms+=ms;
  guia_logo_base=GK_BASE;
  int foco=gv_zone==6&&!gv_overlay()&&!gv_side_open&&t>=1;float og=gfx_opacidade_grupo;
  gfx_opacidade_grupo=og*t;
  gk_categorias(foco);gk_rodape();
  gk_lista(foco);
  guia_logo_base=0;
  gfx_opacidade_grupo=og;
}
/* As setas dentro da pagina. 1 = tratou. */
static int gk_seta(SDL_Keycode k){
  if(!gk_pagina()||gv_overlay()||gv_side_open||!gv_arrow(k))return 0;
  if(gv_zone==5&&focus>=1100&&focus<=1103&&k==SDLK_DOWN){gv_zone=6;focus=-1;gd_cart_lado=gv_match>0;return 1;}
  if(gv_zone!=6)return 0;
  int nt=gd_tile_count(),sobe=0;
  if(gd_cart_lado){
    if(k==SDLK_UP){if(gd_cart_lin>0){gd_cart_lin--;gd_cart_revelar_linha();}else sobe=1;}
    else if(k==SDLK_DOWN){if(gd_cart_lin+1<gv_match){gd_cart_lin++;gd_cart_revelar_linha();}}
    else if(k==SDLK_RIGHT){gd_cart_lado=0;gd_cart_revelar();}
  }else{
    if(k==SDLK_UP){if(gv_card>=2)gv_card-=2;else sobe=1;}
    else if(k==SDLK_DOWN){if(gv_card+2<nt)gv_card+=2;else if(gv_card/2<(nt-1)/2)gv_card=nt-1;}
    else if(k==SDLK_RIGHT){if(!(gv_card&1)&&gv_card+1<nt)gv_card++;}
    else if(gv_card&1)gv_card--;
    else if(gv_match>0)gd_cart_lado=1;
    if(!sobe)gd_cart_revelar();
  }
  if(sobe){gv_zone=5;focus=1101;gv_return_focus=0;}
  return 1;
}
/* Voltar: limpa o filtro, depois sobe para as abas, depois sai do Guia. */
static int gk_voltar(void){
  if(!gk_pagina()||gv_overlay()||gv_side_open)return 0;
  if(gv_zone==5){guia_fechar();g5ui_close();return 1;}
  if(gv_grupo[0]||gv_fonte[0]){int lado=gd_cart_lado,card=gv_card;gv_fonte[0]=0;gv_filtrar("","cartoes");gv_zone=6;gd_cart_lado=lado;if(!lado){gv_card=card;gd_cart_revelar();}return 1;}
  if(!gd_cart_lado&&gv_match>0){gd_cart_lado=1;return 1;}
  gv_zone=5;focus=1101;gv_return_focus=0;return 1;
}
