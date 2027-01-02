/* Fluxo 05 · Controle parental (P-03 a P-08): a pagina de regras com a vitrine a
 * direita, a lista de canais, as categorias e o tempo liberado na folha do
 * relogio, o canal bloqueado e o perfil infantil. Incluido por guiav5ui.c. */
#define PR_X ANC(56.0f)
/* O que a tela virtual ganha a 90%: a vitrine segue encostada na margem direita
 * e a sobra vai para as linhas. Tudo zero a 100%. */
#define PR_DX (NV_TELA_W-NV_LAYOUT_REAL_W)
#define PR_DY (GD_CAPS_Y-(float)REL_TOPO)
#define PR_W (728.0f+PR_DX-2*(PR_X-56.0f))
#define PR_VX (824.0f+PR_DX-(PR_X-56.0f))
#define PR_ESQ ANC(48.0f)
#define PR_DIR (1872.0f+PR_DX-(PR_ESQ-48.0f))
#define PR_FX (PR_DIR-640.0f)     /* a folha do relogio */
#define PR_VIT ((GfxRect){PR_VX,232+PR_DY,1040,585})
#define PR_LINHA 40      /* 40..48: linhas a vista das listas */
#define PR_VIS (gfx_escala_txt()<1?9:8)   /* as teclas tambem perguntam, fora do desenho */
#define PR_LIVRE "*"     /* fonte da licenca que libera o perfil inteiro */
#define PR_KIDS_CANAL 700

static int pr_pagina(void){
  if(!g5p_ativo())return 0;
  return !strcmp(screen,"parental-ajustes")?1:!strcmp(screen,"parental-lista")?(rules_mode?2:3):!strcmp(screen,"parental-canal-bloqueado")?4:!strcmp(screen,"parental-perfil-infantil")?5:0;
}
/* Paginas com topo proprio, sem as abas do Guia. */
static int pr_sem_abas(void){int p=pr_pagina();return p&&p!=4;}

/* --- regras ------------------------------------------------------------------ */
static int pr_tem(int canal,const char *k){
  if(!strcmp(canal?rules.blocked_channel:rules.blocked_group,k))return 1;
  int n=canal?rules.channel_count:rules.group_count;
  for(int i=0;i<n;i++)if(!strcmp(canal?rules.blocked_channels[i]:rules.blocked_groups[i],k))return 1;
  return 0;
}
static int pr_quantos(int canal){
  return canal?rules.channel_count+(rules.blocked_channel[0]!=0):rules.group_count+(rules.blocked_group[0]!=0);
}
static void pr_alternar(int canal,const char *k){
  char *legado=canal?rules.blocked_channel:rules.blocked_group;
  char *base=canal?rules.blocked_channels[0]:rules.blocked_groups[0];
  size_t tam=canal?sizeof rules.blocked_channels[0]:sizeof rules.blocked_groups[0];
  int *n=canal?&rules.channel_count:&rules.group_count,tinha=pr_tem(canal,k);
  if(!strcmp(legado,k))legado[0]=0;
  for(int i=0;i<*n;)if(!strcmp(base+tam*(size_t)i,k)){memmove(base+tam*(size_t)i,base+tam*(size_t)(i+1),tam*(size_t)(*n-i-1));(*n)--;}else i++;
  if(!tinha){
    if(*n>=G5_RULES_MAX){char m[120];snprintf(m,sizeof m,i18n("O limite é de %d itens bloqueados."),G5_RULES_MAX);glem_aviso_curto(m);return;}
    snprintf(base+tam*(size_t)(*n)++,tam,"%s",k);
  }
  save_rules();
}
static void pr_idade(int d){
  static const int v[]={0,10,12,14,16,18};int i=0;
  while(i<5&&v[i]<rules.max_age)i++;
  i+=d;if(i<0)i=0;if(i>5)i=d>1?0:5;
  rules.max_age=v[i];save_rules();
}
static void pr_idade_txt(char *b,size_t n){if(rules.max_age>0)snprintf(b,n,i18n("%d anos"),rules.max_age);else snprintf(b,n,"%s",i18n("Livre"));}
static int pr_livre(char *h,size_t n){
  if(strcmp(lease.source,PR_LIVRE)||lease.profile!=profile||lease.expires<=time(NULL))return 0;
  gd_hora((time_t)lease.expires,h,n);return 1;
}

/* --- as listas: os bloqueados primeiro, na ordem em que estavam ao abrir ------ */
typedef struct{char nome[64];int n;}PrGrupo;
static PrGrupo *pr_grupos;static int pr_ng;
static int *pr_ordem,pr_no,pr_sel,pr_top;
static float pr_rol,pr_rol_v;
static void pr_listar(void){
  int tot=0;const char *id,*cat;
  while(guia_canal_regra_campos(tot,NULL,NULL,NULL,NULL,NULL))tot++;
  pr_ng=pr_no=pr_sel=pr_top=0;pr_rol=pr_rol_v=0;
  if(!rules_mode){
    static PrGrupo g[1024];int ult=0;pr_grupos=g;
    for(int i=0;i<tot;i++){
      guia_canal_regra_campos(i,NULL,NULL,NULL,&cat,NULL);
      char k[64];snprintf(k,sizeof k,"%s",cat?cat:"");
      if(ult>=pr_ng||strcmp(g[ult].nome,k)){for(ult=0;ult<pr_ng;ult++)if(!strcmp(g[ult].nome,k))break;}
      if(ult==pr_ng){if(pr_ng>=1024){ult=0;continue;}snprintf(g[pr_ng].nome,64,"%s",k);g[pr_ng++].n=0;}
      g[ult].n++;
    }
    for(int i=0;i<group_count&&pr_ng<1024;i++){   /* filmes e series da mesma conta */
      int j=0;while(j<pr_ng&&strcmp(g[j].nome,groups[i]))j++;
      if(j==pr_ng){snprintf(g[pr_ng].nome,64,"%s",groups[i]);g[pr_ng++].n=0;}
    }
    tot=pr_ng;
  }
  int *o=realloc(pr_ordem,sizeof *o*(size_t)(tot+1));if(!o)return;
  pr_ordem=o;
  for(int v=0;v<2;v++)for(int i=0;i<tot;i++){
    if(rules_mode)guia_canal_regra_campos(i,&id,NULL,NULL,NULL,NULL);else id=pr_grupos[i].nome;
    if(pr_tem(rules_mode,id)==!v)pr_ordem[pr_no++]=i;
  }
}
static void pr_abrir_lista(int canais){rules_mode=canais;go("parental-lista");pr_listar();focus=PR_LINHA;}

/* --- pecas da pagina ----------------------------------------------------------- */
static void pr_topo(const char *tit){
  en_fundo();
  gd_tx(txt_papel_vod(28,600),i18n("Guia de TV"),NV_C_GLASS_FG_88,PR_X,46+PR_DY,900);
  gd_capsula_desenhar();
  gd_tx(GD_PAPEL(56,700),tit,NV_C_TEXT_PRIMARY,PR_X,132+PR_DY,1500);
}
static void pr_legenda(const char *t,const char *e,int folha){
  static char u[2][300];static float a=1;static unsigned visto;
  if(strcmp(u[0],t)||strcmp(u[1],e)){if(strcmp(u[0],t)&&g5_quadro_seq-visto<3)a=0;snprintf(u[0],300,"%s",t);snprintf(u[1],300,"%s",e);}
  visto=g5_quadro_seq;
  if(gv_reduzir_movimento())a=1;else a=gv_ramp_ms(a,gv_dt,1,160);
  float og=gfx_opacidade_grupo,x=folha?96+GV_VX:PR_VX;gfx_opacidade_grupo=og*anim_suave(a);
  if(folha){gd_tx(GD_PAPEL(40,700),t,NV_C_TEXT_PRIMARY,x,773+GV_VY,1040);gd_tx(GD_PAPEL(24,400),e,NV_C_GLASS_FG_88,x,829+GV_VY,1040);}
  else{gd_tx(GD_PAPEL(32,700),t,NV_C_TEXT_PRIMARY,x,841+PR_DY,1040);txt_bloco(GD_PAPEL(24,400),e,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,888+PR_DY,1040,34,.88f,2);}
  gfx_opacidade_grupo=og;
}
static GfxRect pr_cartao(void){
  GfxRect q=PR_VIT;gd_sombra(q,28,1);gd_cor(q,28,NV_C_HOME21_C_131417,1);return q;
}
static void pr_simbolo(GfxRect q,const char *ic){
  gd_cor((GfxRect){q.x+q.w*.5f-88,q.y+q.h*.5f-88,176,176},88,NV_C_GLASS_SEG,1);
  gd_icone(ic,q.x+q.w*.5f-36,q.y+q.h*.5f-36,72,NV_C_TEXT_PRIMARY);
}
/* As placas da classificacao indicativa: as liberadas grandes, as outras com cadeado. */
static void pr_classificacao(void){
  static const int v[6]={0,10,12,14,16,18};
  static const unsigned c[6]={0x0C9447FF,0x0F7DC2FF,0xF8C411FF,0xE67824FF,0xDB2827FF,0x1D1D1BFF};
  static float k[6];static int pronto;
  float x=PR_VX+72;
  for(int i=0;i<6;i++){
    int on=v[i]<=rules.max_age;
    if(!pronto||gv_reduzir_movimento())k[i]=(float)on;else k[i]=gv_ramp_ms(k[i],gv_dt,on,220);
    float e=anim_suave(k[i]),w=128+8*e,h=188+12*e,cx=x+68;
    GfxRect r={cx-w*.5f,524+PR_DY-h*.5f+18*(1-e),w,h};char t[8];
    if(v[i])snprintf(t,sizeof t,"%d",v[i]);else snprintf(t,sizeof t,"L");
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*(.42f+.58f*e);
    gd_cor(r,22,c[i],1);
    if(i==5)gfx_anel(r,22/r.h,1.5f,1,1,1,.16f);
    unsigned ink=i==2?0x141414FF:NV_C_TEXT_PRIMARY;TxtEstilo f=GD_PAPEL(56,700);
    gd_tx(f,t,ink,cx-gd_larg(f,t)*.5f,r.y+r.h*.5f-34-16*(1-e),w);
    if(e<1){gfx_opacidade_grupo=og*(1-e);gd_icone("aj_lock",cx-13,r.y+r.h*.5f+27,26,ink);}
    gfx_opacidade_grupo=og;x+=152;
  }
  pronto=1;
}

/* --- P-03 · Controle parental -------------------------------------------------- */
static void pr_ajustes(void){
  char v[80],h[16],t[200],e[260];int nc=pr_quantos(1),ng=pr_quantos(0);
  pr_topo(i18n("Controle parental"));
  float y=232+PR_DY;
  gd_tx(GD_PAPEL(16,600),i18n("Regras deste perfil"),NV_C_GLASS_FG_66,PR_X,y,PR_W);y+=27;
#define L(id,ic,r,a,val,fim) do{gf_linha(id,ic,i18n(r),a,val,fim,PR_X,y,PR_W);y+=72;}while(0)
  L(GF_ZERO,"aj_eye-off","Ocultar conteúdo adulto",NULL,NULL,rules.hide_adult?GF_LIGA:GF_DESLIGA);
  if(nc==1)snprintf(v,sizeof v,"%s",i18n("1 canal"));else if(nc)snprintf(v,sizeof v,i18n("%d canais"),nc);else snprintf(v,sizeof v,"%s",i18n("Nenhum"));
  L(1,"aj_tv","Canais bloqueados",NULL,v,GF_SETA);
  if(ng==1)snprintf(v,sizeof v,"%s",i18n("1 categoria"));else if(ng)snprintf(v,sizeof v,i18n("%d categorias"),ng);else snprintf(v,sizeof v,"%s",i18n("Nenhuma"));
  L(2,"aj_folder-lock","Categorias bloqueadas",NULL,v,GF_SETA);
  pr_idade_txt(v,sizeof v);
  L(3,"aj_badge-check","Classificação máxima",i18n("Acima disso pede o PIN"),v,GF_SETA);
  L(4,"aj_circle-help","Pedir PIN sem classificação",NULL,NULL,rules.ask_unrated?GF_LIGA:GF_DESLIGA);
  L(5,"aj_eye-closed","Esconder itens bloqueados",i18n("Somem da grade e da busca"),NULL,rules.hide_locked?GF_LIGA:GF_DESLIGA);
  gd_tx(GD_PAPEL(16,600),i18n("Acesso"),NV_C_GLASS_FG_66,PR_X,y,PR_W);y+=27;
  L(6,"aj_baby","Perfil infantil",i18n("Mostra só o que foi liberado"),NULL,rules.kids?GF_LIGA:GF_DESLIGA);
  int livre=pr_livre(h,sizeof h);
  if(livre)snprintf(v,sizeof v,i18n("até %s"),h);else gf_horas(v,sizeof v);
  L(7,"aj_clock-3","Liberar por um tempo",NULL,v,GF_SETA);
#undef L
  GfxRect q=pr_cartao();static int f;   /* com a folha por cima a vitrine nao muda */
  if(focus>=0&&focus<8&&!sem_foco)f=focus;
  const char *ic="aj_lock",*tt="",*te="";
  if(f==3){
    pr_classificacao();
    if(rules.max_age>=18){tt="Tudo liberado";te="Nenhuma idade pede o PIN neste perfil.";}
    else if(!rules.max_age){tt="Só conteúdo livre";te="Qualquer idade acima de Livre pede o PIN do perfil.";}
    else{snprintf(t,sizeof t,i18n("Até %d anos sem PIN"),rules.max_age);pr_legenda(t,i18n("Acima disso, o Guia pede o PIN do perfil."),0);return;}
    pr_legenda(i18n(tt),i18n(te),0);return;
  }
  switch(f){
    case 0:ic="aj_eye-off";tt=rules.hide_adult?"Conteúdo adulto escondido":"Conteúdo adulto à mostra";te=rules.hide_adult?"Categorias e canais adultos não aparecem em lugar nenhum.":"Categorias e canais adultos aparecem na grade e na busca.";break;
    case 1:ic="aj_tv";tt="Canais bloqueados";te="Escolha um por um os canais que pedem o PIN.";break;
    case 2:ic="aj_folder-lock";tt="Categorias bloqueadas";te="Todos os canais e títulos da categoria pedem o PIN.";break;
    case 4:ic="aj_circle-help";tt="Títulos sem classificação";te=rules.ask_unrated?"Filmes e séries sem idade informada pedem o PIN.":"Filmes e séries sem idade informada abrem direto.";break;
    case 5:ic="aj_eye-closed";tt=rules.hide_locked?"O que é bloqueado some":"O que é bloqueado aparece com cadeado";te=rules.hide_locked?"Nada bloqueado aparece na grade nem na busca.":"O nome continua na lista. Imagem e som, só com o PIN.";break;
    case 6:ic="aj_baby";tt="Perfil infantil";te="Abre direto nos canais e filmes liberados, com nomes e imagens grandes.";break;
    default:
      ic="aj_clock-3";tt="Liberar por um tempo";te="Com o PIN, tudo fica liberado até o tempo acabar.";
      if(livre){snprintf(t,sizeof t,i18n("Liberado até %s"),h);snprintf(e,sizeof e,"%s",i18n("Depois disso, o Guia volta a pedir o PIN."));pr_simbolo(q,"aj_lock-open");pr_legenda(t,e,0);return;}
  }
  pr_simbolo(q,ic);pr_legenda(i18n(tt),i18n(te),0);
}

/* --- P-04 e P-07 · canais e categorias ------------------------------------------ */
static void pr_linhas(float x,float w,float y0){
  char c[80],sub[80],nb[160];int canal=rules_mode,nb_=pr_quantos(canal);
  if(nb_==1)snprintf(c,sizeof c,"%s",i18n(canal?"1 bloqueado":"1 bloqueada"));else snprintf(c,sizeof c,i18n(canal?"%d bloqueados":"%d bloqueadas"),nb_);
  gd_tx(GD_PAPEL(16,600),c,NV_C_GLASS_FG_66,x,y0-27,w*.5f);
  if(pr_no){snprintf(c,sizeof c,i18n("%d–%d de %d"),pr_top+1,pr_top+PR_VIS<pr_no?pr_top+PR_VIS:pr_no,pr_no);
    gd_tx(GD_PAPEL(16,600),c,NV_C_GLASS_FG_66,x+w-gd_larg(GD_PAPEL(16,600),c),y0-27,w*.5f);}
  if(gv_reduzir_movimento()){pr_rol=(float)pr_top;pr_rol_v=0;}else pr_rol=gd_rolar(&pr_rol_v,pr_rol,(float)pr_top);
  int anda=fabsf(pr_rol-(float)pr_top)>.002f,reg=gv_reg;
  GfxRecorteAnt clip={0};if(anda)clip=gfx_recorte_dentro(x-16,y0-4,w+32,72*PR_VIS);
  for(int i=(int)floorf(pr_rol);i<pr_no&&i<(int)ceilf(pr_rol)+PR_VIS;i++){
    if(i<0)continue;
    int j=i-pr_top,dentro=j>=0&&j<PR_VIS;float y=y0+((float)i-pr_rol)*72;
    const char *id="",*nome="";
    if(canal){
      if(!guia_canal_regra_campos(pr_ordem[i],&id,&nome,NULL,NULL,NULL))continue;
      int num=gv_num_de(pr_ordem[i]);
      nome=guia_nome_tela(nome,nb,sizeof nb);
      if(num>0)snprintf(sub,sizeof sub,i18n("Canal %d"),num);else sub[0]=0;
    }else{
      PrGrupo *g=&pr_grupos[pr_ordem[i]];id=g->nome;nome=group_label(g->nome);
      if(g->n==1)snprintf(sub,sizeof sub,"%s",i18n("1 canal"));else if(g->n)snprintf(sub,sizeof sub,i18n("%d canais"),g->n);else snprintf(sub,sizeof sub,"%s",i18n("Filmes e séries"));
    }
    int on=pr_tem(canal,id);
    gv_reg=reg&&dentro;
    gf_linha(dentro?PR_LINHA+j:0,on?canal?"aj_lock":"aj_folder-lock":canal?"aj_tv":"aj_folder",nome,sub,NULL,on?GF_LIGA:GF_DESLIGA,x,y,w);
  }
  if(anda)gfx_recorte_voltar(clip);
  gv_reg=reg;
  if(!pr_no)gd_tx(GD_BODYL,i18n(canal?"Nenhum canal na lista":"Nenhuma categoria"),NV_C_GLASS_FG_66,x,y0+16,w);
  else gd_tx(GD_PAPEL(18,500),i18n("Ligado pede o PIN para assistir."),NV_C_GLASS_FG_66,x,y0+72.0f*(float)(pr_no<PR_VIS?pr_no:PR_VIS),w);
}
static void pr_canais(void){
  pr_topo(i18n("Canais bloqueados"));
  pr_linhas(PR_X,PR_W,259+PR_DY);
  const char *id,*nome,*logo;
  if(pr_sel>=pr_no||!guia_canal_regra_campos(pr_ordem[pr_sel],&id,&nome,&logo,NULL,NULL))return;
  char nb[160],t[240],h1[16],h2[16];nome=guia_nome_tela(nome,nb,sizeof nb);
  GfxRect q=PR_VIT;int on=pr_tem(1,id);EpgProg p,n;time_t now=time(NULL);
  gd_sombra(q,28,1);guia_logo_placa(logo,nome,q,28,.4f,2,1);
  gv_sombra_base(q);
  {const char *av=i18n(on?"Pede o PIN":"Sem PIN");float w=gd_larg(GD_PAPEL(18,600),av)+66;
   gd_cor((GfxRect){q.x+1016-w,q.y+24,w,44},22,NV_C_FLOW00_VIGNETTE_EDGE,1);gd_icone(on?"aj_lock":"aj_lock-open",q.x+1034-w,q.y+36,20,NV_C_TEXT_PRIMARY);
   gd_tx(GD_PAPEL(18,600),av,NV_C_TEXT_PRIMARY,q.x+1064-w,q.y+35,w);}
  if(guia_programa_agora(id,now,&p)&&p.titulo){
    gd_tx(GD_PAPEL(40,700),p.titulo,NV_C_TEXT_PRIMARY,q.x+32,q.y+392,960);
    gd_hora(p.ini,h1,sizeof h1);gd_hora(p.fim,h2,sizeof h2);
    float x=q.x+32+gd_tx(GD_PAPEL(18,600),h1,NV_C_TEXT_PRIMARY,q.x+32,q.y+454,120)+12;
    gd_cor((GfxRect){x,q.y+463,420,5},2.5f,NV_C_GLASS_SEG_ON,1);
    if(p.fim>p.ini)gd_cor((GfxRect){x,q.y+463,420*anim_clamp((float)(now-p.ini)/(float)(p.fim-p.ini),0,1),5},2.5f,NV_C_TEXT_PRIMARY,1);
    gd_tx(GD_PAPEL(18,600),h2,NV_C_TEXT_PRIMARY,x+432,q.y+454,120);
    if(guia_programa_proximo(id,now,0,&n)&&n.titulo){gd_hora(n.ini,h1,sizeof h1);snprintf(t,sizeof t,i18n("A seguir às %s · %s"),h1,n.titulo);gd_tx(GD_PAPEL(20,500),t,NV_C_GLASS_FG_88,q.x+32,q.y+490,940);}
  }
  snprintf(t,sizeof t,i18n(on?"%s pede o PIN":"%s está liberado"),nome);
  pr_legenda(t,i18n(on?"Desligue para abrir o canal sem PIN.":"Ligue para pedir o PIN sempre que alguém abrir o canal."),0);
}
/* A folha do relogio desenhada por uma pagina: cresce da capsula ate `h`. */
static GfxRecorteAnt pr_folha(float t,float h,const char *tit,float *og){
  float k=anim_saida(t);GfxRect c=gd_capsula(),r={anim_mistura(c.x,PR_FX,k),anim_mistura(31+PR_DY,31,k),anim_mistura(c.w,640,k),anim_mistura(c.h,h,k)};
  gd_sombra(r,36,1);gd_painel(r,anim_mistura(c.h*.5f,36,k),1,1);
  /* A 90% a capsula fica abaixo da linha do titulo: a hora desce com ela e assenta no cabecalho. */
  rel_desenhar(r.x+r.w-REL_PAD,anim_mistura(GD_CAPS_Y+GD_CAPS_H*.5f,REL_YC,k),gd_rel_hora(),1);
  *og=gfx_opacidade_grupo;gfx_opacidade_grupo=*og*anim_clamp((t-.12f)/.6f,0,1);
  GfxRecorteAnt clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);
  gd_tx(GD_TITLE,tit,NV_C_GLASS_FG,PR_FX+28,46,410);
  gd_cor((GfxRect){PR_FX,95,640,1},0,NV_C_GLASS_DIVIDER,1);
  return clip;
}
static void pr_categorias(void){
  static float t;static unsigned visto;
  if(g5_quadro_seq-visto>2)t=0;visto=g5_quadro_seq;
  t=gv_reduzir_movimento()?1:gv_ramp_ms(t,gv_dt,1,(float)F05_DUR_ILHA_ABRIR_MS);
  float og=gfx_opacidade_grupo;
  gfx_opacidade_grupo=og*anim_clamp((t-.2f)/.8f,0,1);
  GfxRect q=GV_VIT;gv_cartao(q);
  if(pr_sel<pr_no){
    PrGrupo *g=&pr_grupos[pr_ordem[pr_sel]];int on=pr_tem(0,g->nome);char tt[200],e[200];
    /* As marcas da categoria ao fundo; com o cadeado por cima quando bloqueada. */
    int m=0;const char *cat,*logo,*nome;
    for(int i=0;m<8&&guia_canal_regra_campos(i,NULL,&nome,&logo,&cat,NULL);i++){
      if(strncmp(cat?cat:"",g->nome,63)||!logo||!logo[0])continue;
      guia_logo_placa(logo,nome,(GfxRect){q.x+40+244.0f*(float)(m%4),q.y+48+252.0f*(float)(m/4),228,236},22,.6f,2,on?.28f:1);m++;
    }
    if(on||!m)pr_simbolo(q,on?"aj_lock":"aj_folder");
    snprintf(tt,sizeof tt,i18n(on?"%s está bloqueada":"%s está liberada"),group_label(g->nome));
    if(!on)snprintf(e,sizeof e,"%s",i18n("Ligue para pedir o PIN em toda a categoria."));
    else if(g->n>1)snprintf(e,sizeof e,i18n("%d canais pedem o PIN antes de abrir."),g->n);
    else snprintf(e,sizeof e,"%s",i18n("O que está nela pede o PIN antes de abrir."));
    pr_legenda(tt,e,1);
  }
  gfx_opacidade_grupo=og;
  int n=pr_no<PR_VIS?(pr_no?pr_no:1):PR_VIS;
  GfxRecorteAnt clip=pr_folha(t,147+72.0f*(float)n+22+28-31,i18n("Categorias bloqueadas"),&og);
  int reg=gv_reg;if(t<.6f)gv_reg=0;
  pr_linhas(PR_FX+28,584,147);
  gv_reg=reg;gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
}
/* --- P-05 · canal ou titulo bloqueado -------------------------------------------- */
static void pr_bloqueado(void){
  int canal=locked_item.kind==G5_LIVE;
  static const char *const ic[3]={"aj_lock","aj_list","aj_shield-check"};
  const char *t[3]={"Digitar o PIN",canal?"Outro canal":"Voltar","Controle parental"};
  const char *d[3]={"O mesmo que abre o perfil",canal?"Volta para a lista":"Volta para o catálogo","Escolher o que fica bloqueado"};
  float dy=(NV_TELA_H-NV_LAYOUT_REAL_H)*.5f;   /* o bloco segue no mesmo ponto da altura */
  gd_tx(TXT_VOD_68B,i18n(canal?"Este canal precisa do PIN":"Este título precisa do PIN"),NV_C_TEXT_PRIMARY,PR_X,436+dy,1700);
  gd_tx(GD_PAPEL(28,500),i18n("Imagem, som e detalhes ficam ocultos até você liberar."),NV_C_GLASS_FG_88,PR_X,535+dy,1500);
  for(int i=0;i<3;i++){
    float f=gv_ff(i),v=gv_ff_tinta(f);GfxRect a={PR_ESQ+461.0f*(float)i,660+dy,441,300},r=gv_ff_ceder(a,f);
    gd_cor(r,30,NV_C_SOLID_SEG,1-f);gd_papel_foco(r,30,f);
    unsigned c1=gd_mistura(NV_C_TEXT_PRIMARY,NV_C_HOME21_C_0B0D10,v),c2=gd_mistura(NV_C_GLASS_FG_88,NV_C_HOME21_C_393D47,v);
    GfxRect s={r.x+30,r.y+30,76,76};
    gd_cor(s,22,NV_C_GLASS_SEG,1-v);gd_cor(s,22,NV_C_HOME21_C_0B0D10,v);
    gd_icone(ic[i],s.x+20,s.y+20,36,NV_C_GLASS_FG);
    gd_tx(GD_PAPEL(29,700),i18n(t[i]),c1,r.x+30,r.y+201,381);
    gd_tx(GD_PAPEL(22,500),i18n(d[i]),c2,r.x+30,r.y+243,381);
    gd_alvo(i,a.x,a.y,a.w,a.h);
  }
}
/* --- P-06 · liberar por um tempo -------------------------------------------------- */
static void pr_tempo(void){
  static const int s[3]={3600,7200,14400};
  float t=sem_foco?modal_sai_t:modal_t,og=gfx_opacidade_grupo;int reg=gv_reg;
  gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_GLASS_BG,anim_clamp(t*1.6f,0,1));
  gfx_opacidade_grupo=og*anim_clamp((t-.2f)/.8f,0,1);
  GfxRect q=GV_VIT;gv_cartao(q);
  int fs=focus>=12&&focus<=14&&!sem_foco?s[focus-12]:lease_seconds;char v[32],h[16],l[80];
  static float arco;arco+=((float)fs/14400-arco)*(gv_reduzir_movimento()?1:1-expf(-gv_dt*12));
  snprintf(v,sizeof v,"%d h",fs/3600);
  gv_anel(q.x+360,q.y+132,320,arco,v,i18n("de até 4 h"));
  gd_hora(time(NULL)+fs,h,sizeof h);snprintf(l,sizeof l,i18n("Liberado até %s"),h);
  gd_tx(GD_PAPEL(40,700),l,NV_C_TEXT_PRIMARY,q.x,q.y+623,1040);
  gd_tx(GD_PAPEL(24,400),i18n("Depois disso, o Guia volta a pedir o PIN."),NV_C_GLASS_FG_88,q.x,q.y+679,1040);
  gfx_opacidade_grupo=og;
  GfxRecorteAnt clip=pr_folha(t,477,i18n("Liberar por um tempo"),&og);
  gv_reg=!sem_foco;
  static const char *const r[3]={"1 hora","2 horas","4 horas"};
  for(int i=0;i<3;i++)gf_linha(12+i,"aj_clock-3",i18n(r[i]),NULL,NULL,lease_seconds==s[i]?GF_MARCA:GF_NADA,PR_FX+28,120+72.0f*(float)i,584);
  txt_bloco(GD_PAPEL(20,400),i18n("Você digita o PIN em seguida. As regras voltam quando o tempo acabar ou ao trocar de perfil."),GFX_TOK_BYTES(NV_C_GLASS_FG_66),PR_FX+28,348,584,28,GFX_TOK_A(NV_C_GLASS_FG_66),2);
  gf_pilula(11,"aj_lock-open",i18n("Continuar com PIN"),PR_FX+28,424);
  gv_reg=reg;gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
}

/* --- P-08 · perfil infantil --------------------------------------------------------- */
#define PR_KF (gfx_escala_txt()<1?8:7)   /* a 90% cabe mais um cartaz, com o vao de 43 px */
#define PR_KCX (309.2f+(PR_DIR-PR_ESQ-1824.0f)/5)        /* seis canais de margem a margem */
#define PR_KFX (gfx_escala_txt()<1?(PR_DIR-PR_ESQ-216.0f)/7:268.0f)
static int pr_kc[12],pr_knc,pr_kf[8],pr_knf;
static void pr_kids_montar(void){
  static Uint32 em;static unsigned visto;
  int novo=g5_quadro_seq-visto>2;visto=g5_quadro_seq;
  if(!novo&&SDL_GetTicks()-em<2000)return;
  em=SDL_GetTicks();pr_knc=pr_knf=0;
  const char *id,*nome,*cat,*base;
  for(int i=0;pr_knc<6&&guia_canal_regra_campos(i,&id,&nome,NULL,&cat,&base);i++)if(g5ui_channel_allowed(id,nome,cat,base))pr_kc[pr_knc++]=i;
  filter(-1);
  for(int i=0;i<nindices&&pr_knf<PR_KF;i++){G5Item *it=&inventory[indices[i]];if(it->kind!=G5_LIVE&&!restricted(it))pr_kf[pr_knf++]=indices[i];}
}
static void pr_kids(void){
  char b[120];float dy=PR_DY;pr_kids_montar();
  if(!sem_foco&&nav<0&&!focus)focus=pr_knc?PR_KIDS_CANAL:pr_knf?20:801;
  gd_capsula_desenhar();
  gf_pilula(801,"aj_arrow-left",i18n("Voltar"),PR_ESQ,35+dy);
  gd_tx(GD_PAPEL(66,700),i18n("O que vamos ver?"),NV_C_TEXT_PRIMARY,PR_ESQ,138+dy,1400);
  if(pr_knc||pr_knf)snprintf(b,sizeof b,i18n("%d canais e %d filmes liberados neste perfil"),pr_knc,pr_knf);
  else snprintf(b,sizeof b,"%s",i18n("Nada foi liberado ainda. Peça a um responsável."));
  gd_tx(GD_PAPEL(22,500),b,NV_C_GLASS_FG_88,PR_ESQ,223+dy,1400);
  {const char *t=i18n("Controle parental");gf_pilula(800,"aj_lock",t,PR_DIR-gd_larg(GD_BODYL,t)-59,194+dy);}
  if(pr_knc)gd_tx(GD_PAPEL(26,700),i18n("Canais"),NV_C_TEXT_PRIMARY,PR_ESQ,298+dy,600);
  for(int i=0;i<pr_knc;i++){
    const char *id,*nome,*logo;char nb[160];EpgProg p;
    if(!guia_canal_regra_campos(pr_kc[i],&id,&nome,&logo,NULL,NULL))continue;
    float x=PR_ESQ+PR_KCX*(float)i,f=gv_ff(PR_KIDS_CANAL+i),v=gv_ff_tinta(f),g=17*f;GfxRect r={x-g,352+dy-g*.6f,278+2*g,157+g*1.1f};
    if(r.x<PR_ESQ)r.x=PR_ESQ;if(r.x+r.w>PR_DIR)r.x=PR_DIR-r.w;
    guia_logo_placa(logo,nome,r,16,.6f,0,1);
    if(f>0)gd_papel_foco((GfxRect){r.x,524+dy,r.w,64},12,f);
    gd_tx(GD_PAPEL(20,v>.5f?700:600),guia_nome_tela(nome,nb,sizeof nb),gd_mistura(NV_C_TEXT_PRIMARY,NV_C_HOME21_C_0B0D10,v),r.x+14*f,521+dy+11*f,r.w-28);
    if(guia_programa_agora(id,time(NULL),&p)&&p.titulo)gd_tx(GD_PAPEL(18,500),p.titulo,gd_mistura(NV_C_GLASS_FG_66,NV_C_HOME21_C_393D47,v),r.x+14*f,547+dy+11*f,r.w-28);
    gd_alvo(PR_KIDS_CANAL+i,x,352+dy,278,232);
  }
  float y0=(pr_knc?640:298)+dy;
  if(pr_knf)gd_tx(GD_PAPEL(26,700),i18n("Filmes"),NV_C_TEXT_PRIMARY,PR_ESQ,y0,600);
  for(int i=0;i<pr_knf;i++){
    G5Item *it=&inventory[pr_kf[i]];int id=20+i;float f=gv_ff(id);
    GfxRect r={PR_ESQ+PR_KFX*(float)i-6*f,y0+52-9*f,216+12*f,320+18*f};
    float ap=tex_aspecto(it->poster);GLuint t=it->poster[0]?tex_obter_larg(it->poster,r.w):0;
    if(f>0)gd_sombra(r,18,f);
    if(t&&ap>0)gfx_arte_cover(r,t,ap,18,0,1);else{gd_cor(r,18,NV_C_HOME21_C_212636,1);gd_icone("aj_film",r.x+r.w*.5f-28,r.y+r.h*.5f-28,56,NV_C_GLASS_FG_45);}
    if(f>0)gfx_anel_fora(r,18/r.h,4,3,1,1,1,f);
    gd_tx(GD_PAPEL(19,500),it->name,gd_mistura(NV_C_GLASS_FG_88,NV_C_TEXT_PRIMARY,f),PR_ESQ+PR_KFX*(float)i,y0+384,216);
    gd_alvo(id,PR_ESQ+PR_KFX*(float)i,y0+52,216,320);
  }
}

static void pr_tela(void){
  int reg=gv_reg;gv_reg=!sem_foco;
  switch(pr_pagina()){case 1:pr_ajustes();break;case 2:pr_canais();break;case 3:pr_categorias();break;case 4:pr_bloqueado();break;case 5:pr_kids();break;}
  gv_reg=reg;
}
/* OK. 1 quando a pagina e desta familia e ja tratou. */
static int pr_ativar(int id){
  if(!g5p_ativo())return 0;
  if(!strcmp(screen,"parental-desbloqueio")){
    if(id>=12&&id<=14){lease_seconds=id==12?3600:id==13?7200:14400;focus=11;return 1;}
    if(id==11){memset(&locked_item,0,sizeof locked_item);snprintf(locked_item.source,sizeof locked_item.source,PR_LIVRE);locked_item.kind=G5_MOVIE;want_pin(0);return 1;}
    return 1;
  }
  int p=pr_pagina();
  if(p==1){
    if(id==1||id==2){pr_abrir_lista(id==1);return 1;}
    if(id==3){pr_idade(rules.max_age>=18?6:1);return 1;}
    if(id==7){go("parental-desbloqueio");focus=lease_seconds==3600?12:lease_seconds==7200?13:14;return 1;}
    return 0;
  }
  if(p==2||p==3){
    if(id>=PR_LINHA&&id<PR_LINHA+PR_VIS&&pr_top+id-PR_LINHA<pr_no){
      pr_sel=pr_top+id-PR_LINHA;const char *cid;
      if(p==3)pr_alternar(0,pr_grupos[pr_ordem[pr_sel]].nome);
      else if(guia_canal_regra_campos(pr_ordem[pr_sel],&cid,NULL,NULL,NULL,NULL))pr_alternar(1,cid);
    }
    return 1;
  }
  if(p==5){
    const char *cid;
    if(id==801)pg_tras();
    else if(id==800)want_pin(1);
    else if(id>=PR_KIDS_CANAL&&id<PR_KIDS_CANAL+pr_knc){if(guia_canal_regra_campos(pr_kc[id-PR_KIDS_CANAL],&cid,NULL,NULL,NULL,NULL))guia_pedir_canal_id(cid);}
    else if(id>=20&&id<20+pr_knf)select_item(pr_kf[id-20]);
    return 1;
  }
  return 0;
}
static int pr_seta(SDL_Keycode k){
  int p=pr_pagina();
  if(!p||p==4)return 0;
  if(p==1){
    if(focus<0||focus>7)focus=0;
    else if(k==SDLK_UP&&focus>0)focus--;
    else if(k==SDLK_DOWN&&focus<7)focus++;
    else if(focus==3&&(k==SDLK_LEFT||k==SDLK_RIGHT))pr_idade(k==SDLK_LEFT?-1:1);
    return 1;
  }
  if(p==2||p==3){   /* ESQUERDA e DIREITA pulam uma tela inteira da lista */
    int d=k==SDLK_UP?-1:k==SDLK_DOWN?1:k==SDLK_LEFT?-PR_VIS:PR_VIS,t=pr_sel+d;
    if(t<0)t=0;if(t>=pr_no)t=pr_no?pr_no-1:0;
    pr_sel=t;pr_top=gd_topo(pr_top,pr_sel,PR_VIS,pr_no,1);focus=PR_LINHA+pr_sel-pr_top;
    return 1;
  }
  if(focus!=801&&focus!=800&&(focus<20||(focus>=20+pr_knf&&focus<PR_KIDS_CANAL)))focus=pr_knc?PR_KIDS_CANAL:pr_knf?20:800;
  else nav_spatial(k);
  return 1;
}
