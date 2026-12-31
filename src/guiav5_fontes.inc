/* Fluxo 05 · Gerenciar fontes (S-15), Remover (J-07), dados da fonte (J-06),
 * Categorias visiveis (S-21) e Guia XMLTV (S-17 a S-19): linhas a esquerda e, na vitrine, do que a fonte e feita. As acoes
 * sao as de sources_activate (guiasetup.inc). Incluido por guiav5ui.c. */
#define FN_X PR_X
#define FN_W PR_W
#define FN_VIS (gfx_escala_txt()<1?4:3)          /* fontes a vista; as outras rolam */
#define FN_CATS 205       /* linha «Categorias visiveis» */
#define FN_CAT 60         /* 60..68: linhas da folha de categorias */
#define FN_CAT_VIS (gfx_escala_txt()<1?9:8)

static int fn_pagina(void){
  if(!g5p_ativo())return 0;
  return !strcmp(screen,"fontes-gerenciar")?1:!strcmp(screen,"fontes-categorias")?2:!strcmp(screen,"fontes-xmltv")?3:
    !strcmp(screen,"fontes-remover")?4:!strcmp(screen,"fontes-editar")?5:0;
}
static int fn_total(void){GuiaFonteSaude f;int n=0;while(guia_fonte_saude(n,&f))n++;return n;}
/* Fonte da linha em foco (a propria linha ou uma das acoes dela), ou -1. */
static int fn_fonte_foco(void){return focus>=100&&focus<100+4*FN_VIS?sources_offset+(focus-100)/4:-1;}

/* --- a composicao: marcas, maiores categorias e a parte com horarios ------------- */
typedef struct{char chave[LTV_CHAVE];int ok,canais,com;int amostra[6],na;struct{char nome[64];int n;}cat[5];int ncat;}FnComp;
static FnComp *fn_comp(const char *chave){
  static FnComp c;static unsigned rev;static uint64_t ses;static Uint32 em;
  unsigned r=guia_busca_revisao();uint64_t s=perfis_sessao_geracao();
  if(c.ok&&r==rev&&s==ses&&!strcmp(c.chave,chave)&&SDL_GetTicks()-em<4000)return &c;
  rev=r;ses=s;em=SDL_GetTicks();memset(&c,0,sizeof c);c.ok=1;snprintf(c.chave,sizeof c.chave,"%s",chave);
  static struct{char nome[64];int n;}g[1024];int ng=0,ult=0;const char *cat,*logo;
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,&logo,&cat,NULL);i++){
    const char *f=guia_canal_fonte(i);
    if(chave[0]&&strcmp(f?f:"",chave))continue;
    if(c.na<6&&logo&&logo[0]&&!tex_falhou(logo))c.amostra[c.na++]=i;
    char k[64];snprintf(k,sizeof k,"%s",cat?cat:"");
    if(ult>=ng||strcmp(g[ult].nome,k))for(ult=0;ult<ng&&strcmp(g[ult].nome,k);ult++);
    if(ult==ng){if(ng>=1024){ult=0;continue;}snprintf(g[ng].nome,64,"%s",k);g[ng++].n=0;}
    g[ult].n++;
  }
  GuiaFonteSaude f;for(int i=0;guia_fonte_saude(i,&f);i++)if(!chave[0]||!strcmp(f.chave,chave)){c.canais+=f.canais;c.com+=f.comGuia;}
  while(c.ncat<5&&c.ncat<ng){int m=0;for(int i=1;i<ng;i++)if(g[i].n>g[m].n)m=i;if(!g[m].n)break;snprintf(c.cat[c.ncat].nome,64,"%s",g[m].nome);c.cat[c.ncat++].n=g[m].n;g[m].n=0;}
  return &c;
}
static void fn_vitrine(GfxRect q,const char *chave,const char *destaque,float a){
  FnComp *c=fn_comp(chave);float og=gfx_opacidade_grupo;
  gd_sombra(q,28,1);gd_cor(q,28,NV_C_HOME21_C_131417,1);
  gfx_opacidade_grupo=og*a;
  float x=q.x+40,y=q.y+40;const char *nome,*logo;
  for(int i=0;i<c->na;i++)if(guia_canal_regra_campos(c->amostra[i],NULL,&nome,&logo,NULL,NULL)){
    gd_cor((GfxRect){x-4,y-4,84,84},42,NV_C_HOME21_C_131417,1);guia_logo_placa(logo,nome,(GfxRect){x,y,76,76},38,.66f,0,1);x+=66;
  }
  if(c->canais>c->na){char m[24];snprintf(m,sizeof m,"+%s",gd_int(c->canais-c->na));
    gd_cor((GfxRect){x-4,y-4,84,84},42,NV_C_HOME21_C_131417,1);gd_cor((GfxRect){x,y,76,76},38,NV_C_HOME21_C_292B33,1);
    gd_tx(GD_PAPEL(17,600),m,NV_C_TEXT_PRIMARY,x+(76-gd_larg(GD_PAPEL(17,600),m))*.5f,y+28,76);}
  for(int i=0;i<c->ncat;i++){
    float by=q.y+172+74.0f*(float)i;int on=!destaque||!strcmp(destaque,group_label(c->cat[i].nome))||!strcmp(destaque,c->cat[i].nome);
    TxtEstilo e=GD_PAPEL(18,destaque&&on?700:500);const char *n=gd_int(c->cat[i].n);
    gd_tx(e,group_label(c->cat[i].nome),NV_C_GLASS_FG,q.x+40,by,430);gd_tx(e,n,NV_C_GLASS_FG,q.x+560-gd_larg(e,n),by,80);
    gd_cor((GfxRect){q.x+40,by+30,520,8},4,NV_C_GLASS_KEY,1.4f);
    gd_cor((GfxRect){q.x+40,by+30,fmaxf(8,520*(float)c->cat[i].n/(float)c->cat[0].n),8},4,GD_PAPEL_COR,on?1:.5f);
  }
  if(!c->ncat)gd_tx(GD_PAPEL(22,500),i18n(c->canais?"Ligue a fonte para ver os canais dela.":"Nenhum canal carregado"),NV_C_GLASS_FG_66,q.x+40,q.y+172,560);
  /* O anel anda ate o valor novo em vez de saltar. */
  static float frac;float alvo=c->canais>0?(float)c->com/(float)c->canais:0;char p[16];
  frac=gv_reduzir_movimento()?alvo:frac+(alvo-frac)*(1-expf(-gv_dt*9));
  snprintf(p,sizeof p,"%d%%",(int)(alvo*100+.5f));
  gv_anel(q.x+656,q.y+172,320,frac,p,i18n("com horários"));
  gfx_opacidade_grupo=og;
}

/* --- S-15 · Gerenciar fontes -------------------------------------------------------- */
static void fn_quando(long long t,char *b,size_t n){
  char d[48],h[16];if(t<=0){b[0]=0;return;}
  dvr_dia((time_t)t,d,sizeof d);gv_hora((time_t)t,h,sizeof h);snprintf(b,n,"%s, %s",d,h);
}
static int fn_ocultas(int *tot){
  static unsigned rev=~0u;static uint64_t ses;unsigned r=guia_busca_revisao();uint64_t s=perfis_sessao_geracao();
  if(rev!=r||ses!=s||sources_category_revision==~0u){sources_category_count=guia_categorias(sources_categories,30000);sources_category_revision=r;sources_category_session=s;sources_category_language=ajustes_idioma();rev=r;ses=s;}
  int o=0;for(int i=0;i<sources_category_count;i++)o+=sources_categories[i].oculta!=0;
  *tot=sources_category_count;return o;
}
static void fn_gerenciar(void){
  GuiaFonteSaude f;int nf=fn_total();char v[120],t[260],e[300];
  /* A lista pode mudar de ordem por uma publicacao de fundo: o foco segue a fonte. */
  if(focus>=100&&focus<100+4*FN_VIS&&sources_key[0]){
    for(int i=0;guia_fonte_saude(i,&f);i++)if(!strcmp(f.chave,sources_key)){
      int col=(focus-100)%4;sources_offset=gd_topo(sources_offset,i,FN_VIS,nf,0);focus=100+4*(i-sources_offset)+col;break;}
  }
  if(sources_offset>nf-FN_VIS)sources_offset=nf>FN_VIS?nf-FN_VIS:0;
  if(fn_fonte_foco()>=nf)focus=nf?100:0;
  int sel=fn_fonte_foco();
  pr_topo(i18n("Gerenciar fontes"));
  float y=232+PR_DY;static float abre[4];static unsigned visto;int novo=g5_quadro_seq-visto>2||gv_reduzir_movimento();visto=g5_quadro_seq;
  gd_tx(GD_PAPEL(16,600),i18n("Fontes"),NV_C_GLASS_FG_66,FN_X,y,FN_W);
  if(nf>FN_VIS){snprintf(v,sizeof v,i18n("%d–%d de %d"),sources_offset+1,sources_offset+FN_VIS,nf);gd_tx(GD_PAPEL(16,600),v,NV_C_GLASS_FG_66,FN_X+FN_W-gd_larg(GD_PAPEL(16,600),v),y,200);}
  y+=27;
  for(int j=0;j<FN_VIS&&guia_fonte_saude(sources_offset+j,&f);j++){
    int i=sources_offset+j,id=100+4*j,on=guia_fonte_ligada(i),aqui=sel==i;
    if(aqui)snprintf(sources_key,sizeof sources_key,"%s",f.chave);
    if(f.semResposta&&on)snprintf(v,sizeof v,i18n("%s canais · não respondeu"),gd_int(f.canais));
    else if(f.comGuia){char a[24];snprintf(a,sizeof a,"%s",gd_int(f.canais));snprintf(v,sizeof v,i18n("%s canais · %s com horários"),a,gd_int(f.comGuia));}
    else snprintf(v,sizeof v,i18n("%s canais · sem horários"),gd_int(f.canais));
    gf_linha(id,"aj_tv",f.nome,v,NULL,on?GF_LIGA:GF_DESLIGA,FN_X,y,FN_W);
    if(novo)abre[j]=(float)aqui;else abre[j]=gv_ramp_ms(abre[j],gv_dt,aqui,160);
    float a=anim_suave(abre[j]);
    if(a>.01f){
      float og=gfx_opacidade_grupo,x=FN_X+12;int reg=gv_reg;if(!aqui)gv_reg=0;gfx_opacidade_grupo=og*a;
      x+=gf_pilula(id+1,"aj_rotate-cw",i18n("Atualizar"),x,y+74)-2;
      x+=gf_pilula(id+2,"aj_pencil",i18n("Editar"),x,y+74)-2;
      gf_pilula(id+3,"aj_trash-2",i18n("Remover"),x,y+74);
      gfx_opacidade_grupo=og;gv_reg=reg;
    }
    y+=72+74*a;
  }
  gf_linha(GF_ZERO,"aj_plus",i18n("Adicionar fonte"),NULL,NULL,GF_SETA,FN_X,y,FN_W);y+=72;
  gd_tx(GD_PAPEL(16,600),i18n("Organização"),NV_C_GLASS_FG_66,FN_X,y,FN_W);y+=27;
  gf_linha(201,"aj_calendar",i18n("Guia XMLTV"),NULL,draft.xmltv[0]?i18n("Configurado"):NULL,GF_SETA,FN_X,y,FN_W);y+=72;
  gf_linha(202,"aj_layers",i18n("Agrupar versões"),NULL,NULL,ajustes_livetv_agrupar()?GF_LIGA:GF_DESLIGA,FN_X,y,FN_W);y+=72;
  gf_linha(203,"aj_arrow-up-down",i18n("Ordem"),NULL,i18n(ajustes_guia_ordem()?"Conta":"Categoria"),GF_SETA,FN_X,y,FN_W);y+=72;
  int tot,ocu=fn_ocultas(&tot);char a1[24];snprintf(a1,sizeof a1,"%s",gd_int(tot-ocu));
  snprintf(v,sizeof v,i18n("%s de %s"),a1,gd_int(tot));
  gf_linha(FN_CATS,"aj_folder",i18n("Categorias visíveis"),NULL,v,GF_SETA,FN_X,y,FN_W);
  if(message[0])gd_tx(GD_PAPEL(20,500),message,NV_C_STATUS_RED,FN_X,y+76,FN_W);

  static int f0;if(!sem_foco)f0=focus;
  const char *chave="";float claro=1;t[0]=e[0]=0;
  if(sel>=0&&guia_fonte_saude(sel,&f)){
    int on=guia_fonte_ligada(sel);chave=f.chave;claro=on?1:.45f;
    char q[80];fn_quando(f.atualizada,q,sizeof q);snprintf(t,sizeof t,"%s",f.nome);
    if(!on)snprintf(e,sizeof e,"%s",i18n("Desligada. Os canais dela não aparecem no Guia."));
    else if(guia_atualizando_lista())snprintf(e,sizeof e,"%s",i18n("Atualizando os canais"));
    else if(f.semResposta&&q[0])snprintf(e,sizeof e,i18n("Não respondeu. Mostrando a lista salva: %s."),q);
    else if(q[0])snprintf(e,sizeof e,i18n("%s canais. Atualizada %s."),gd_int(f.canais),q);
    else snprintf(e,sizeof e,i18n("%s canais."),gd_int(f.canais));
  }else{
    const char *tt="Adicionar fonte",*te="Conta Xtream, link M3U, arquivo ou pelo celular.";
    if(f0==201){tt="Guia XMLTV";te=draft.xmltv[0]?"Completa os horários dos canais que vieram sem programação.":"Um link com a programação completa os canais sem horários.";}
    else if(f0==202){tt="Agrupar versões";te=ajustes_livetv_agrupar()?"HD, FHD e 4K do mesmo canal viram uma linha só.":"Cada versão do canal aparece em uma linha.";}
    else if(f0==203){tt="Ordem";te=ajustes_guia_ordem()?"Os canais seguem a ordem da sua conta.":"Os canais ficam juntos por categoria.";}
    else if(f0==FN_CATS){tt="Categorias visíveis";te="Esconda da grade o que você não usa. Nada é apagado.";}
    snprintf(t,sizeof t,"%s",i18n(tt));snprintf(e,sizeof e,"%s",i18n(te));
  }
  static float cl=1;cl=gv_reduzir_movimento()?claro:cl+(claro-cl)*(1-expf(-gv_dt*14));
  fn_vitrine(PR_VIT,chave,NULL,cl);
  pr_legenda(t,e,0);
}

/* --- S-21 · Categorias visiveis ----------------------------------------------------- */
static int fc_sel,fc_top;static float fc_rol,fc_rol_v;
static int fc_canais(const GuiaCategoria *c){
  int k=0;while(k<pr_ng&&strcmp(pr_grupos[k].nome,c->nome))k++;
  return k<pr_ng?pr_grupos[k].n:0;
}
static void fn_categorias(void){
  static float t;static unsigned visto;
  if(g5_quadro_seq-visto>2){t=0;rules_mode=0;pr_listar();}   /* a contagem por categoria e a do controle dos pais */
  visto=g5_quadro_seq;
  t=gv_reduzir_movimento()?1:gv_ramp_ms(t,gv_dt,1,(float)F05_DUR_ILHA_ABRIR_MS);
  int tot,ocu=fn_ocultas(&tot),vis=tot<FN_CAT_VIS?tot:FN_CAT_VIS;float og=gfx_opacidade_grupo;char b[160],a1[24];
  if(fc_sel>=tot)fc_sel=tot?tot-1:0;
  if(fc_top>tot-FN_CAT_VIS)fc_top=tot>FN_CAT_VIS?tot-FN_CAT_VIS:0;
  if(!sem_foco&&(focus<FN_CAT||focus>=FN_CAT+FN_CAT_VIS))focus=FN_CAT+fc_sel-fc_top;
  gfx_opacidade_grupo=og*anim_clamp((t-.2f)/.8f,0,1);
  if(tot){
    GuiaCategoria *c=&sources_categories[fc_sel];int n=fc_canais(c);char e[240];
    fn_vitrine(GV_VIT,"",c->nome,1);
    if(c->oculta)snprintf(e,sizeof e,"%s",i18n("Escondida da grade, dos Cartões e da busca."));
    else if(n>1)snprintf(e,sizeof e,i18n("%s canais aparecem na grade, nos Cartões e na busca."),gd_int(n));
    else snprintf(e,sizeof e,"%s",i18n("Aparece na grade, nos Cartões e na busca."));
    pr_legenda(c->nome,e,1);
  }
  gfx_opacidade_grupo=og;
  GfxRecorteAnt clip=pr_folha(t,147+72.0f*(float)(vis?vis:1)-8+28-31,i18n("Categorias visíveis"),&og);
  int reg=gv_reg;if(t<.6f)gv_reg=0;
  snprintf(a1,sizeof a1,"%s",gd_int(tot-ocu));snprintf(b,sizeof b,i18n("%s de %s visíveis"),a1,gd_int(tot));
  gd_tx(GD_PAPEL(16,600),b,NV_C_GLASS_FG_66,PR_FX+28,120,400);
  if(tot>vis){snprintf(b,sizeof b,"%d–%d",fc_top+1,fc_top+vis);gd_tx(GD_PAPEL(16,600),b,NV_C_GLASS_FG_66,PR_DIR-28-gd_larg(GD_PAPEL(16,600),b),120,200);}
  if(gv_reduzir_movimento()){fc_rol=(float)fc_top;fc_rol_v=0;}else fc_rol=gd_rolar(&fc_rol_v,fc_rol,(float)fc_top);
  int anda=fabsf(fc_rol-(float)fc_top)>.002f,rg=gv_reg;GfxRecorteAnt cl={0};
  if(anda)cl=gfx_recorte_dentro(PR_FX+8,143,624,72*FN_CAT_VIS);
  for(int i=(int)floorf(fmaxf(0,fc_rol));i<tot&&i<(int)ceilf(fc_rol)+FN_CAT_VIS;i++){
    GuiaCategoria *c=&sources_categories[i];int j=i-fc_top,dentro=j>=0&&j<FN_CAT_VIS,n=fc_canais(c);
    if(n==1)snprintf(b,sizeof b,"%s",i18n("1 canal"));else if(n)snprintf(b,sizeof b,i18n("%s canais"),gd_int(n));else snprintf(b,sizeof b,"%s",c->conta);
    gv_reg=rg&&dentro;
    gf_linha(dentro?FN_CAT+j:0,"aj_folder",group_label(c->nome),b,NULL,c->oculta?GF_DESLIGA:GF_LIGA,PR_FX+28,147+((float)i-fc_rol)*72,584);
  }
  gv_reg=rg;if(anda)gfx_recorte_voltar(cl);
  if(!tot)gd_tx(GD_BODYL,i18n("Nenhuma categoria"),NV_C_GLASS_FG_66,PR_FX+28,163,584);
  gv_reg=reg;gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
}

/* --- S-17 a S-19 · Guia XMLTV --------------------------------------------------------- */
static struct{int estado,com0;Uint32 em;}fx;   /* 0 parado, 1 verificando, 2 adicionado, 3 falhou */
static void fn_cobertura(int *com,int *tot){GuiaFonteSaude f;*com=*tot=0;for(int i=0;guia_fonte_saude(i,&f);i++)if(guia_fonte_ligada(i)){*com+=f.comGuia;*tot+=f.canais;}}
/* O link acabou de ser salvo (campo 4 do teclado): confere com o guia que chega. */
static void fn_xmltv_verificar(void){
  int tot;fn_cobertura(&fx.com0,&tot);fx.estado=draft.xmltv[0]?1:0;fx.em=SDL_GetTicks();
  if(strcmp(screen,"fontes-xmltv"))go("fontes-xmltv");
  focus=50;
}
static void fn_xmltv_passo(void){
  if(fx.estado!=1)return;
  Uint32 ms=SDL_GetTicks()-fx.em;
  if(ms<1500||(guia_epg_carregando()&&ms<90000))return;
  fx.estado=epg_fim_url(draft.xmltv)>0?2:3;focus=50;gv_snap_force=1;
}
static void fn_xmltv(void){
  float dy=PR_DY;
  fn_xmltv_passo();
  pr_topo(i18n("Adicionar guia XMLTV"));
  int com,tot;fn_cobertura(&com,&tot);char t[200],e[260],c0[24];int est=fx.estado,pct=tot?(int)(100.0f*(float)com/(float)tot+.5f):0;
  gd_tx(GD_PAPEL(18,500),i18n("Link do guia"),NV_C_GLASS_FG_88,FN_X,232+dy,FN_W);
  gd_cor((GfxRect){FN_X,262+dy,FN_W,60},16,NV_C_GLASS_KEY,1);
  {const char *s=draft.xmltv;TxtEstilo es=GD_PAPEL(22,500);   /* link comprido mostra o fim */
   if(s[0])while(*s&&gd_larg(es,s)>FN_W-40){s++;while(((unsigned char)*s&0xC0)==0x80)s++;}
   gd_tx(es,s[0]?s:i18n("Nenhum link ainda"),s[0]?NV_C_GLASS_FG:NV_C_GLASS_FG_66,FN_X+20,279+dy,FN_W-40);}
  const char *ti=est==1?"Verificando o guia…":est==2?"Guia adicionado":est==3?"Não foi possível ler o guia":draft.xmltv[0]?"Guia em uso":"Sem guia extra";
  const char *te=est==1?"Lendo os horários e comparando com seus canais.":est==2?"Ele será atualizado junto com suas fontes.":est==3?"Confira o link e tente de novo.":draft.xmltv[0]?"Atualiza junto com suas fontes.":"Cole o link que o seu provedor enviou.";
  gd_cor((GfxRect){FN_X,342+dy,56,56},17,NV_C_GLASS_SEG,1);
  if(est==1)plrui_anel_solto(FN_X+28,370+dy,13,SDL_GetTicks(),.9f);
  else gd_icone(est==3?"aj_triangle-alert":est==2||draft.xmltv[0]?"aj_check":"aj_calendar",FN_X+14,356+dy,28,est==3?NV_C_HOME21_C_F3C27A:est==2?NV_C_MINT:NV_C_GLASS_FG);
  gd_tx(GD_PAPEL(24,700),i18n(ti),NV_C_TEXT_PRIMARY,FN_X+74,342+dy,FN_W-74);
  gd_tx(GD_PAPEL(20,400),i18n(te),NV_C_GLASS_FG_88,FN_X+74,375+dy,FN_W-74);
  float x=FN_X;
  if(est==1)gf_pilula(50,"aj_x",i18n("Cancelar"),x,423+dy);
  else if(est==2)gf_pilula(50,"aj_check",i18n("Concluir"),x,423+dy);
  else if(est==3){x+=gf_pilula(50,"aj_rotate-cw",i18n("Tentar novamente"),x,423+dy);gf_pilula(51,"aj_pencil",i18n("Editar link"),x,423+dy);}
  else{x+=gf_pilula(50,"aj_pencil",i18n(draft.xmltv[0]?"Editar link":"Colar o link"),x,423+dy);if(draft.xmltv[0])gf_pilula(52,"aj_rotate-cw",i18n("Verificar agora"),x,423+dy);}
  fn_vitrine(PR_VIT,"",NULL,1);
  if(est==1){snprintf(t,sizeof t,"%s",i18n("Procurando seus canais"));snprintf(e,sizeof e,i18n("%d%% já têm horários. O novo guia completa o que falta."),pct);}
  else if(est==2){
    snprintf(c0,sizeof c0,"%s",gd_int(fx.com0));
    if(com>fx.com0){snprintf(t,sizeof t,i18n("Mais %s canais com horários"),gd_int(com-fx.com0));snprintf(e,sizeof e,i18n("De %s para %s canais com programação."),c0,gd_int(com));}
    else{snprintf(t,sizeof t,"%s",i18n("Seus canais já tinham horários"));snprintf(e,sizeof e,"%s",i18n("O guia novo entra quando algum canal ficar sem programação."));}
  }else if(est==3){snprintf(t,sizeof t,"%s",i18n("Nada mudou na sua grade"));snprintf(e,sizeof e,"%s",i18n("Os horários atuais continuam valendo."));}
  else{snprintf(t,sizeof t,i18n("%d%% dos canais têm horários"),pct);snprintf(e,sizeof e,"%s",i18n("Um guia XMLTV completa os que vieram sem programação."));}
  pr_legenda(t,e,0);
}

/* --- J-06 e J-07 · as duas folhas de uma fonte ------------------------------------------ *
 * A fonte e guardada pela chave: a lista pode mudar de ordem com a folha aberta. */
#define FA_ID 70          /* 70..: as linhas da folha */
#define FE_CAMPO 11       /* campos 11..14 de input() */
enum{FE_NOME,FE_ENDERECO,FE_USUARIO,FE_SEGREDO,FE_EPG=FE_USUARIO};
enum{FE_OUTRA,FE_XTREAM,FE_M3U,FE_STALKER,FE_URL,FE_LISTA};
static char fa_chave[LTV_CHAVE];
static struct{int tipo;unsigned conta;char v[4][1100];}fe;
static int fa_fonte(GuiaFonteSaude *f){
  for(int i=0;guia_fonte_saude(i,f);i++)if(!strcmp(f->chave,fa_chave))return i;
  return -1;
}
static void fe_limpar(void){erase(&fe,sizeof fe);}
static int fe_linhas(void){return fe.tipo==FE_XTREAM?5:fe.tipo==FE_M3U||fe.tipo==FE_STALKER?4:fe.tipo==FE_URL||fe.tipo==FE_LISTA?3:2;}
static int fa_linhas(void){return fn_pagina()==4?2:fe_linhas();}
/* Linha da folha -> campo; a ultima e Salvar (-1). */
static int fe_campo(int linha){
  if(linha==fe_linhas()-1)return -1;
  return fe.tipo==FE_STALKER&&linha==2?FE_SEGREDO:linha;
}
static void fn_remover_abrir(int i){
  GuiaFonteSaude f;if(!guia_fonte_saude(i,&f))return;
  snprintf(fa_chave,sizeof fa_chave,"%s",f.chave);snprintf(sources_key,sizeof sources_key,"%s",f.chave);
  go("fontes-remover");focus=FA_ID;   /* o foco nasce em Manter: OK repetido nao apaga */
}
static void fn_editar_abrir(int i){
  GuiaFonteSaude f;IptvConta c;if(!guia_fonte_saude(i,&f))return;
  fe_limpar();snprintf(fa_chave,sizeof fa_chave,"%s",f.chave);snprintf(sources_key,sizeof sources_key,"%s",f.chave);
  snprintf(fe.v[FE_NOME],sizeof fe.v[0],"%s",f.nome);
  if(guia_fonte_conta_ler(i,&c)){
    fe.conta=c.id;
    if(c.tipo==IPTV_XTREAM){fe.tipo=FE_XTREAM;xtream_fonte_dados(c.id,fe.v[FE_ENDERECO],sizeof fe.v[0],fe.v[FE_USUARIO],sizeof fe.v[0]);}
    else if(c.tipo==IPTV_M3U){fe.tipo=FE_M3U;m3u_fonte_urls(c.id,fe.v[FE_ENDERECO],sizeof fe.v[0],fe.v[FE_EPG],sizeof fe.v[0]);}
    else{fe.tipo=FE_STALKER;stalker_fonte_dados(c.id,fe.v[FE_ENDERECO],sizeof fe.v[0]);}
  }else if(guia_fonte_url_ler(i,fe.v[FE_ENDERECO],sizeof fe.v[0]))fe.tipo=FE_URL;
  else if(!strcmp(f.chave,"g5m3u")&&draft.type==1&&strlen(draft.playlist)<sizeof fe.v[0]){fe.tipo=FE_LISTA;snprintf(fe.v[FE_ENDERECO],sizeof fe.v[0],"%s",draft.playlist);}
  go("fontes-editar");focus=FA_ID+(fe.tipo==FE_OUTRA?0:1);
}
/* A lista do Guia TV vive no inventario desta tela: buscar de novo e com ela. */
static void fn_atualizar(int i){
  GuiaFonteSaude f;if(!guia_fonte_saude(i,&f))return;
  if(!strcmp(f.chave,"g5m3u")&&draft.type==1&&draft.playlist[0]&&guia_fonte_ligada(i)){if(!atomic_load(&busy)){action[0]=0;start(2);}}
  else guia_fonte_recarregar(i);
}
static void fe_erro(const char *t,int linha){glem_aviso_curto(i18n(t));focus=FA_ID+linha;}
static void fe_salvar(void){
  GuiaFonteSaude f;int i=fa_fonte(&f),ok=1;const char *u=fe.v[FE_ENDERECO];
  if(i<0){pg_tras();return;}
  if(!fe.v[FE_NOME][0]){fe_erro("Falta preencher",0);return;}
  if(fe.tipo!=FE_OUTRA&&!u[0]){fe_erro("Falta preencher",1);return;}
  if(fe.tipo==FE_XTREAM&&!fe.v[FE_USUARIO][0]){fe_erro("Falta preencher",2);return;}
  if((fe.tipo==FE_M3U||fe.tipo==FE_URL||fe.tipo==FE_LISTA)&&!m3u_url_valida(u)){fe_erro("Endereço inválido",1);return;}
  if(fe.tipo==FE_M3U&&!m3u_url_valida(fe.v[FE_EPG])){fe_erro("Endereço inválido",2);return;}
  if(fe.tipo==FE_LISTA&&atomic_load(&busy)){glem_aviso_curto(i18n("Aguarde…"));return;}
  char chave[LTV_CHAVE];snprintf(chave,sizeof chave,"%s",fa_chave);
  if(fe.tipo==FE_XTREAM)ok=xtream_fonte_definir(fe.conta,u,fe.v[FE_USUARIO],fe.v[FE_SEGREDO]);
  else if(fe.tipo==FE_M3U)ok=m3u_fonte_definir(fe.conta,u,fe.v[FE_EPG]);
  else if(fe.tipo==FE_STALKER)ok=stalker_fonte_definir(fe.conta,u,fe.v[FE_SEGREDO]);
  else if(fe.tipo==FE_URL)ok=guia_fonte_url_trocar(i,u,chave,sizeof chave);
  else if(fe.tipo==FE_LISTA){
    char velha[sizeof draft.playlist];snprintf(velha,sizeof velha,"%s",draft.playlist);
    snprintf(draft.playlist,sizeof draft.playlist,"%s",u);persist();ok=!save_failed;
    if(!ok)snprintf(draft.playlist,sizeof draft.playlist,"%s",velha);
    erase(velha,sizeof velha);
  }
  if(!ok){fe_erro("Não foi possível salvar",fe_linhas()-1);return;}
  if(strcmp(f.nome,fe.v[FE_NOME])||strcmp(chave,fa_chave)){
    LtvPref *p=ltv_pref(chave,1);
    if(p){snprintf(p->nome,sizeof p->nome,"%s",fe.v[FE_NOME]);ltv_pref_gravar();}
  }
  int tipo=fe.tipo;
  snprintf(sources_key,sizeof sources_key,"%s",chave);
  if(tipo!=FE_OUTRA&&(i=fa_fonte(&f))>=0)fn_atualizar(i);
  gv_snap_force=1;glem_aviso_curto(i18n(tipo==FE_OUTRA?"Salvo":"Atualizando os canais"));
  pg_tras();fe_limpar();
}
static void fe_digitado(int campo,const char *t){
  while(*t==' ')t++;
  if(campo<0||campo>3||strpbrk(t,"\t\r\n"))return;
  if(campo==FE_SEGREDO&&!*t)return;   /* sair sem digitar mantem a senha */
  snprintf(fe.v[campo],sizeof fe.v[campo],"%s",t);
  size_t n=strlen(fe.v[campo]);while(n&&fe.v[campo][n-1]==' ')fe.v[campo][--n]=0;
  for(int l=0;l<fe_linhas()-1;l++)if(fe_campo(l)==campo)focus=FA_ID+l+1;   /* segue para o proximo, ou Salvar */
}
/* Um link leva usuario e senha: a linha mostra so de onde ele e. */
static const char *fe_mostra(int campo,char *b,size_t n){
  const char *v=fe.v[campo];
  if(campo==FE_SEGREDO)return v[0]?"••••••••":i18n(fe.tipo==FE_STALKER?"Formato 00:1a:79:xx:xx:xx":"A senha fica oculta.");
  if(!v[0])return i18n(fe.tipo==FE_M3U&&campo==FE_EPG?"Opcional":"Falta preencher");
  if(campo==FE_ENDERECO&&fe.tipo!=FE_XTREAM&&fe.tipo!=FE_STALKER){ltv_url_host(v,b,n);return b;}
  if(campo==FE_EPG&&fe.tipo==FE_M3U){ltv_url_host(v,b,n);return b;}
  return v;
}
static const char *fe_rotulo(int campo){
  if(campo==FE_NOME)return "Nome";
  if(campo==FE_ENDERECO)return fe.tipo==FE_XTREAM?"Servidor":fe.tipo==FE_STALKER?"Endereço":"URL da lista M3U";
  if(campo==FE_SEGREDO)return fe.tipo==FE_STALKER?"MAC do portal":"Senha";
  return fe.tipo==FE_M3U?"URL XMLTV":"Usuário";
}
static void fn_folha_da_fonte(void){
  static float t;static unsigned visto;static int ult;
  int remover=fn_pagina()==4,n=fa_linhas();GuiaFonteSaude f;int i=fa_fonte(&f);char tt[200],e[260],b[200];
  if(g5_quadro_seq-visto>2||ult!=remover)t=0;
  visto=g5_quadro_seq;ult=remover;
  if(i<0&&!sem_foco){pg_tras();return;}   /* a fonte saiu por outro lugar */
  t=gv_reduzir_movimento()?1:gv_ramp_ms(t,gv_dt,1,(float)F05_DUR_ILHA_ABRIR_MS);
  if(!sem_foco&&(focus<FA_ID||focus>=FA_ID+n))focus=FA_ID;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*anim_clamp((t-.2f)/.8f,0,1);
  if(i>=0){
    static float cl=1;float claro=remover&&focus==FA_ID+1?.35f:1;
    cl=gv_reduzir_movimento()?claro:cl+(claro-cl)*(1-expf(-gv_dt*14));
    fn_vitrine(GV_VIT,f.chave,NULL,cl);
    if(remover){
      snprintf(tt,sizeof tt,i18n("Remover %s?"),f.nome);
      snprintf(e,sizeof e,i18n("%s canais saem desta TV. As outras fontes continuam."),gd_int(f.canais));
    }else{
      snprintf(tt,sizeof tt,"%s",f.nome);
      snprintf(e,sizeof e,"%s",i18n(fe.tipo==FE_OUTRA?"O nome muda só nesta TV.":"Use os dados enviados pelo seu provedor."));
    }
    pr_legenda(tt,e,1);
  }
  gfx_opacidade_grupo=og;
  GfxRecorteAnt clip=pr_folha(t,120+72.0f*(float)n-8+28-31,i18n(remover?"Remover":"Editar"),&og);
  int reg=gv_reg;if(t<.6f)gv_reg=0;
  if(remover){
    gf_linha(FA_ID,"aj_undo-2",i18n("Manter a fonte"),NULL,NULL,GF_NADA,PR_FX+28,120,584);
    gf_linha(FA_ID+1,"aj_trash-2",i18n("Remover desta TV"),NULL,NULL,GF_NADA,PR_FX+28,192,584);
  }else for(int l=0;l<n;l++){
    int c=fe_campo(l);float y=120+72.0f*(float)l;
    if(c<0)gf_linha(FA_ID+l,"aj_check",i18n("Salvar"),NULL,NULL,GF_NADA,PR_FX+28,y,584);
    else gf_linha(FA_ID+l,c==FE_NOME?"aj_pencil":c==FE_SEGREDO?"aj_key-round":c==FE_ENDERECO?(fe.tipo==FE_XTREAM||fe.tipo==FE_STALKER?"aj_server":"aj_link"):fe.tipo==FE_M3U?"aj_calendar":"aj_user-round",
      i18n(fe_rotulo(c)),fe_mostra(c,b,sizeof b),NULL,GF_SETA,PR_FX+28,y,584);
  }
  gv_reg=reg;gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
}
static int fa_ativar(int id){
  int l=id-FA_ID;GuiaFonteSaude f;
  if(l<0||l>=fa_linhas())return 1;
  if(fn_pagina()==4){
    if(l==1){
      int i=fa_fonte(&f);
      if(i>=0&&!guia_fonte_remover(i)){glem_aviso_curto(i18n("Não foi possível salvar"));return 1;}
      pg_tras();sources_key[0]=0;sources_offset=0;focus=guia_fonte_saude(0,&f)?100:0;gv_snap_force=1;
    }else pg_tras();
    return 1;
  }
  int c=fe_campo(l);
  if(c<0){fe_salvar();return 1;}
  input(FE_CAMPO+c,fe_rotulo(c),c==FE_SEGREDO?"":fe.v[c],c==FE_SEGREDO&&fe.tipo!=FE_STALKER);
  return 1;
}

static void fn_tela(void){
  int reg=gv_reg;gv_reg=!sem_foco;
  switch(fn_pagina()){case 1:fn_gerenciar();break;case 2:fn_categorias();break;case 3:fn_xmltv();break;case 4:case 5:fn_folha_da_fonte();break;}
  gv_reg=reg;
}
static int fn_ativar(int id){
  int p=fn_pagina();
  if(!p)return 0;
  if(p==1){
    if(id==FN_CATS){fc_sel=fc_top=0;fc_rol=0;go("fontes-categorias");focus=FN_CAT;return 1;}
    if(id==201){fx.estado=0;go("fontes-xmltv");focus=50;return 1;}
    if(id>=100&&id<100+4*FN_VIS&&(id-100)%4==2){fn_editar_abrir(sources_offset+(id-100)/4);return 1;}
    if(id>=100&&id<100+4*FN_VIS&&(id-100)%4==3){fn_remover_abrir(sources_offset+(id-100)/4);return 1;}
    return 0;   /* o resto e de sources_activate */
  }
  if(p>=4)return fa_ativar(id);
  if(p==2){
    int i=fc_top+id-FN_CAT;
    if(id>=FN_CAT&&id<FN_CAT+FN_CAT_VIS&&i<sources_category_count){
      fc_sel=i;
      if(guia_categoria_definir(&sources_categories[i],!sources_categories[i].oculta)){sources_categories[i].oculta=!sources_categories[i].oculta;gv_snap_force=1;}
      else glem_aviso_curto(i18n("Não foi possível salvar"));
    }
    return 1;
  }
  if(id==51||(id==50&&!fx.estado))input(4,"URL XMLTV",draft.xmltv,1);
  else if(id==52||(id==50&&fx.estado==3)){epg_recarregar();fn_xmltv_verificar();}
  else if(id==50){fx.estado=0;pg_tras();}
  return 1;
}
static int fn_seta(SDL_Keycode k){
  int p=fn_pagina();
  if(!p)return 0;
  if(p==2){
    int d=k==SDLK_UP?-1:k==SDLK_DOWN?1:k==SDLK_LEFT?-FN_CAT_VIS:FN_CAT_VIS,t=fc_sel+d,n=sources_category_count;
    if(t>=n)t=n-1;if(t<0)t=0;
    fc_sel=t;fc_top=gd_topo(fc_top,t,FN_CAT_VIS,n,1);focus=FN_CAT+t-fc_top;return 1;
  }
  if(p==3){nav_spatial(k);return 1;}
  if(p>=4){
    int t=focus+(k==SDLK_DOWN?1:k==SDLK_UP?-1:0);
    if(t>=FA_ID&&t<FA_ID+fa_linhas())focus=t;
    return 1;
  }
  static const int resto[5]={0,201,202,203,FN_CATS};
  int nf=fn_total(),s=fn_fonte_foco(),l;
  if(s>=0&&(k==SDLK_LEFT||k==SDLK_RIGHT)){int c=(focus-100)%4+(k==SDLK_RIGHT?1:-1);if(c>=0&&c<4)focus=100+(focus-100)/4*4+c;return 1;}
  if(k!=SDLK_UP&&k!=SDLK_DOWN)return 1;
  if(s>=0)l=s;else{l=nf;for(int i=0;i<5;i++)if(resto[i]==focus)l=nf+i;}
  l+=k==SDLK_DOWN?1:-1;
  if(l<0||l>=nf+5)return 1;
  if(l<nf){sources_offset=gd_topo(sources_offset,l,FN_VIS,nf,1);focus=100+4*(l-sources_offset);GuiaFonteSaude f;if(guia_fonte_saude(l,&f))snprintf(sources_key,sizeof sources_key,"%s",f.chave);}
  else{focus=resto[l-nf];sources_key[0]=0;}
  return 1;
}
