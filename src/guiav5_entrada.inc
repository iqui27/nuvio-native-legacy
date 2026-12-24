/* PORTA DE ENTRADA DA TV AO VIVO (Fluxo 05, S-01..S-14, G-09, G-20, G-21).
 *
 * Adicionar fonte na TV: a folha de 640 das outras telas do Guia a direita e,
 * a esquerda, o que esta acontecendo com a fonte. O Guia sem canais e uma foto
 * do proprio app, uma frase e ate quatro saidas em cartoes, nunca um vazio.
 *
 * So desenha: ids, ordem dos passos e o que o OK faz continuam em wizard(),
 * phone_screen() e activate(). Celular e computador seguem com o desenho antigo. */
#define EN_X 96.0f
#define EN_VY 150.0f
#define EN_VW 1040.0f
#define EN_VH 585.0f
#define EN_FX 1232.0f
#define EN_FW 640.0f
#define EN_IX (EN_FX+28)
#define EN_IW (EN_FW-56)
#define EN_LINHA 64.0f
#define EN_PASSO 72.0f

#include "guiav5_mov.inc"
static void en_velho(void);
static void en_reg(int id,GfxRect r){
  if(id>=control_count&&id<900)control_count=id+1;
  if(sem_foco||gd_sem_ponteiro)return;
  ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
  reg_focus(id,r.x,r.y,r.w,r.h);
}
static unsigned en_chapa(void){return ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP;}
/* DEGRADE SEM MISTURA. A pagina, a vitrine e a folha paradas eram tres camadas
 * com mistura somando 1,5 tela por quadro, so para tingir cor lisa. Cada uma sai
 * pintada numa tabela com o mesmo pontilhado do shader e vira copia opaca, como
 * g5p_painel_parado. So os cantos ficam no degrade. */
enum{EN_T_FUNDO,EN_T_VITRINE,EN_T_FOLHA,EN_T_N};
static struct{GLuint tex;unsigned ctx,c0,c1;int h,y,leve;float amp;}en_tab[EN_T_N];
static GLuint en_tabela(int q,int y0,int h,unsigned c0,unsigned c1){
  float amp=ajustes_suavizar_degrades();int leve=gfx_efeitos_leves();
  if(en_tab[q].tex&&en_tab[q].ctx==gfx_ctx_geracao()&&en_tab[q].h==h&&en_tab[q].y==y0&&en_tab[q].c0==c0&&en_tab[q].c1==c1&&en_tab[q].leve==leve&&en_tab[q].amp==amp)return en_tab[q].tex;
  unsigned char *px=malloc((size_t)h*G5P_TAB_W*4),*p=px;if(!px)return 0;
  for(int y=0;y<h;y++){
    float t=(y+.5f)/h;int gy=NV_TELA_H-1-y0-y;
    for(int x=0;x<G5P_TAB_W;x++,p+=4){
      float n;
      if(leve){int a=x&1,b=gy&1;n=.5f*a+.75f*b-a*b+.125f;}
      else{float f=(x+.5f)*.06711056f+(gy+.5f)*.00583715f;f=52.9829189f*(f-floorf(f));n=f-floorf(f);}
      for(int k=0;k<3;k++){float a=c0>>(24-8*k)&255u,b=c1>>(24-8*k)&255u;p[k]=(unsigned char)(anim_clamp(a+(b-a)*t+(n-.5f)*amp,0,255)+.5f);}
      p[3]=255;
    }
  }
  if(en_tab[q].tex&&en_tab[q].ctx==gfx_ctx_geracao())gfx_tex_rgba_destruir(en_tab[q].tex);
  en_tab[q].tex=gfx_tex_rgba_criar(G5P_TAB_W,h,px);free(px);
  en_tab[q].ctx=gfx_ctx_geracao();en_tab[q].h=h;en_tab[q].y=y0;en_tab[q].c0=c0;en_tab[q].c1=c1;en_tab[q].leve=leve;en_tab[q].amp=amp;
  return en_tab[q].tex;
}
static void en_degrade(int q,GfxRect r,float raio,unsigned c0,unsigned c1){
  float pos[2]={0,1};unsigned cor[2]={c0,c1};int h=(int)r.h;
  GLuint t=g5p_tab_desligada||gfx_opacidade_grupo<.999f||gfx_transformado()||gfx_snap_ativo()||gfx_mini_ativo()||(q==EN_T_FOLHA&&mn_h.x!=mn_h.alvo)||h!=r.h||(raio>0&&h<4*raio)?0:en_tabela(q,(int)r.y,h,c0,c1);
  if(!t){gfx_degrade(r,raio,0,2,pos,cor);return;}
  for(int i=0;raio>0&&i<2;i++){   /* so a faixa do canto: pintar a peca inteira custava mais que a camada que ela troca */
    float y=i?r.y+r.h-2*raio:r.y,k0=(y-r.y)/r.h,k1=(y+2*raio-r.y)/r.h;
    unsigned c[2]={gd_mistura(c0,c1,k0),gd_mistura(c0,c1,k1)};
    GfxRecorteAnt a=gfx_recorte_dentro(r.x,i?r.y+r.h-raio:r.y,r.w,raio);
    gfx_degrade((GfxRect){r.x,y,r.w,2*raio},raio,0,2,pos,c);gfx_recorte_voltar(a);
  }
  GfxRecorteAnt a=gfx_recorte_dentro(r.x,r.y+raio,r.w,r.h-2*raio);
  for(int x=(int)r.x/G5P_TAB_W*G5P_TAB_W;x<r.x+r.w;x+=G5P_TAB_W)gfx_rect((GfxRect){x,r.y,G5P_TAB_W,r.h},t,GFX_SNAP,0,0,0,0,1,1,1,1);
  gfx_recorte_voltar(a);
}
static void en_fundo(void){en_degrade(EN_T_FUNDO,(GfxRect){0,0,1920,1080},0,NV_C_HOME21_C_1B2029,NV_C_HOME21_C_0B0D10);}
/* A folha nasce do relogio e, entre um passo e outro, so muda de altura (T35). */
static GfxRecorteAnt en_clip;static int en_recorta;
static void en_titulo(const char *t,float dy){gd_tx(GD_TITLE,t,NV_C_GLASS_FG,EN_IX,47+dy,EN_FW-250);}
static void en_folha(float h,const char *titulo){
  static MnTexto tt;
  if(mn_saindo)return;
  h=floorf(h);
  if(!mn_ilha_ok){GfxRect c=gd_capsula();mn_w=nv_mola(c.w,NV_MV_ILHA_L);mn_h=nv_mola(c.h,NV_MV_ILHA_A);mn_ilha_ok=1;}
  nv_mola_vai(&mn_w,EN_FW,NV_MV_ILHA_L);nv_mola_vai(&mn_h,h,NV_MV_ILHA_A);
  nv_mola_anda(&mn_w,gv_dt,mn_red());nv_mola_anda(&mn_h,gv_dt,mn_red());
  GfxRect r={EN_FX+EN_FW-mn_w.x,31,mn_w.x,mn_h.x};float raio=fminf(NV_R_ISLAND,r.h*.5f);
  gd_sombra(r,raio,1);en_degrade(EN_T_FOLHA,r,raio,NV_C_HOME21_C_1B2029,NV_C_HOME21_C_0B0D10);
  en_recorta=mn_w.x!=mn_w.alvo||mn_h.x!=mn_h.alvo||mn_sai_ms<250;
  if(en_recorta)en_clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);
  mn_texto(&tt,titulo,en_titulo);
  gd_cor((GfxRect){EN_FX,95,EN_FW,1},0,NV_C_GLASS_DIVIDER,1);
  gd_relogio(EN_FX+EN_FW,1);
  en_velho();mn_i=0;
}
static GfxRect en_vitrine(void){
  GfxRect r={EN_X,EN_VY,EN_VW,EN_VH};
  if(mn_saindo){mn_ini(r,1,0,0);return r;}
  float c=mn_ilha_ok&&mn_velha[0]?1:mn_chega(mn_ms,0),og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*c;
  gd_sombra(r,28,1);en_degrade(EN_T_VITRINE,r,28,NV_C_HOME21_C_171B23,NV_C_HOME21_C_171B23);
  gfx_anel(r,28/r.h,1,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),.10f);gfx_opacidade_grupo=og;
  mn_i=0;mn_ini(r,1,0,0);   /* o conteudo da imagem, ate en_legenda */
  return r;
}
/* Foto do pacote cobrindo o retangulo. 0 enquanto carrega. */
static int en_foto(const char *rel,GfxRect r,float raio){
  char cam[700];gfx_arte_caminho(rel,cam,sizeof cam);
  GLuint t=tex_obter_larg(cam,r.w);if(!t)return 0;
  gfx_tex_aspect_atual=tex_aspecto(cam);
  gfx_rect(r,t,GFX_ARTE,0,0,0,raio/r.h,1,1,1,1);gfx_tex_aspect_atual=0;
  return 1;
}
static void en_leg_tit(const char *t,float dy){gd_tx(TXT_VOD_40B,t,NV_C_TEXT_PRIMARY,EN_X,773+dy,EN_VW);}
static void en_leg_ap(const char *t,float dy){
  if(*t)txt_bloco(GD_BODYL,t,(int)(NV_C_GLASS_FG_88>>24),(int)(NV_C_GLASS_FG_88>>16&255u),(int)(NV_C_GLASS_FG_88>>8&255u),EN_X,832+dy,EN_VW,32,(NV_C_GLASS_FG_88&255u)/255.0f*gfx_opacidade_grupo,2);
}
static void en_passos(float x,float y,int passo,int n){
  static NvMola w[7];static int pn;static unsigned q;
  int novo=gfx_quadro_n-q>12u||pn!=n;q=gfx_quadro_n;pn=n;
  for(int i=0;i<n&&i<7;i++){
    float alvo=i+1==passo?64:36;
    if(novo)w[i]=nv_mola(alvo,NV_MV_ILHA_L);
    nv_mola_vai(&w[i],alvo,NV_MV_ILHA_L);nv_mola_anda(&w[i],gv_dt,mn_red());
    gd_cor((GfxRect){x,y,w[i].x,6},3,NV_C_TEXT_PRIMARY,i<passo?1:.18f);x+=w[i].x+8;
  }
  char t[64];snprintf(t,sizeof t,i18n("Passo %d de %d"),passo,n);
  gd_tx(GD_APOIO,t,NV_C_GLASS_FG_88,x+10,y-8,300);
}
static void en_legenda(const char *titulo,const char *apoio,int passo,int n){
  static MnTexto a,b;
  mn_fim();   /* fecha o conteudo da imagem */
  if(mn_saindo)return;
  mn_texto(&a,titulo,en_leg_tit);mn_texto(&b,apoio?apoio:"",en_leg_ap);
  en_passos(EN_X,962,passo,n);
}
static void en_simbolo(const char *ic,float x,float y,float lado,float v){
  gd_cor((GfxRect){x,y,lado,lado},lado*.28f,gd_mistura(en_chapa(),GD_PAPEL_TINTA,v),1);
  gd_icone(ic,x+lado*.25f,y+lado*.25f,lado*.5f,NV_C_GLASS_FG);
}
/* Linha da folha. fim: 0 nada, 1 abre outra tela, 2 pronto, 3 desligado, 4 ligado.
 * id<0 so informa: nao recebe foco nem leva seta. */
static void en_linha(int id,const char *ic,const char *t,const char *s,int fim,float y){
  /* A linha acende e chega 9 px, sem crescer: a folha tem 28 px de margem. */
  GfxRect a={EN_IX,y,EN_IW,EN_LINHA},r=a;
  float f=mn_objeto(id,a,1,0),v=gv_ff_tinta(f);if(f>0)r=gv_ff_ceder(a,f);
  gd_papel_foco(r,NV_R_TILE,f);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v),sub=gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v);
  en_simbolo(ic,r.x+12,r.y+10,44,v);
  float tw=r.w-72-(fim>2?96:fim?56:16);
  if(s&&*s){gd_tx(GD_BODYL,t,ink,r.x+72,r.y+7,tw);gd_tx(GD_CAP,s,sub,r.x+72,r.y+37,tw);}
  else gd_tx(GD_BODYL,t,ink,r.x+72,r.y+(r.h-gd_caixa(GD_BODYL))*.5f,tw);
  if(fim==1)gd_icone("aj_chevron-right",r.x+r.w-38,r.y+23,18,ink);
  else if(fim==2)gd_icone("aj_check",r.x+r.w-42,r.y+20,24,ink);
  else if(fim>2){
    static char dono;float on=gv_ff_de(&dono,id,fim==4);
    GfxRect p={r.x+r.w-80,r.y+15,60,34};
    gd_cor(p,17,gd_mistura(NV_C_GLASS_SEG_ON,GD_COM_ALFA(GD_PAPEL_TINTA,110),v),1-on);gd_cor(p,17,gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v),on);
    gd_cor((GfxRect){p.x+4+26*on,p.y+4,26,26},13,gd_mistura(NV_C_TEXT_PRIMARY,gd_mistura(GD_PAPEL_TINTA,NV_C_TEXT_PRIMARY,v),on),1);
  }
  mn_fim();
  if(id>=0)en_reg(id,a);
}
/* Botoes no fim da folha; passam para a linha de baixo quando o idioma nao cabe. */
typedef struct{int id;const char *t,*ic;}EnBt;
static int en_botoes(const EnBt *b,int n,float y,int desenhar){
  float x=EN_IX;int linhas=1;
  for(int i=0;i<n;i++){
    float w=fminf(EN_IW,gd_larg(GD_BODYL_SEL,b[i].t)+28+44);
    if(x>EN_IX&&x+w>EN_IX+EN_IW+.5f){x=EN_IX;y+=68;linhas++;}
    if(desenhar){
      GfxRect a={x,y,w,56};float viz=0;
      for(int k=0;k<n;k++)if(k!=i)viz+=(i>k?NV_MV_VIZINHO_PX:-NV_MV_VIZINHO_PX)*mn_luz(b[k].id);
      if(i==0&&viz<0)viz=0;   /* a primeira ja esta na margem da folha */
      float f=mn_objeto(b[i].id,a,NV_MV_FOCO_BOTAO,viz);
      g5p_botao(b[i].id,b[i].t,b[i].ic,gv_ff_ceder(a,f),0,f,0);mn_fim();
      en_reg(b[i].id,a);
    }
    x+=w+12;
  }
  return linhas;
}
#define EN_BT(b,y,d) en_botoes(b,(int)(sizeof b/sizeof *b),y,d)
#define EN_BT_H(b) (56.0f+68.0f*(EN_BT(b,0,0)-1))

/* --- vitrines ------------------------------------------------------------------ */
static void en_centro(TxtEstilo e,const char *t,unsigned c,float cx,float y,float w){
  float l=fminf(gd_larg(e,t),w);gd_tx(e,t,c,cx-l*.5f,y,w);
}
static void en_aparelho(const char *ic,const char *nome,const char *sub,float x,float y,int claro){
  GfxRect r={x,y,300,174};
  gd_cor(r,20,claro?NV_C_TEXT_PRIMARY:en_chapa(),1);
  gd_icone(ic,x+114,y+51,72,claro?GD_PAPEL_TINTA:NV_C_TEXT_PRIMARY);
  en_centro(GD_BODYL_SEL,nome,NV_C_TEXT_PRIMARY,x+150,y+190,330);
  if(sub&&*sub)en_centro(GD_APOIO,sub,NV_C_GLASS_FG_88,x+150,y+222,330);
}
/* Dois aparelhos e a ligacao entre eles: -1 falhou, 0 esperando, 1 ok, 2 so o caminho. */
static void en_ligacao(const char *ic,const char *n1,const char *s1,const char *ic2,const char *n2,const char *s2,int estado){
  GfxRect v=en_vitrine();float y=v.y+150,cx=v.x+v.w*.5f,cy=y+87;
  en_aparelho(ic,n1,s1,v.x+90,y,1);en_aparelho(ic2,n2,s2,v.x+650,y,0);
  unsigned c=estado>1?NV_C_TEXT_PRIMARY:estado>0?NV_C_STATUS_GREEN:estado<0?NV_C_STATUS_YELLOW:NV_C_BLUE;
  gd_cor((GfxRect){cx-110,cy-2,58,4},2,c,1);
  gd_cor((GfxRect){cx+52,cy-2,58,4},2,c,estado<0?.25f:1);
  /* Confirmar: o selo entra com a mola e solta uma onda, uma vez. */
  static NvMola selo,onda;static int ult=9;
  if(!mn_saindo){
    if(estado==1&&ult!=1){selo=nv_mola(0,NV_MV_SELO);nv_mola_vai(&selo,1,NV_MV_SELO);onda=nv_mola(0,(NvCurva){5,1});nv_mola_vai(&onda,1,(NvCurva){5,1});}
    ult=estado;nv_mola_anda(&selo,gv_dt,mn_red());nv_mola_anda(&onda,gv_dt,mn_red());
  }
  float k=estado==1?fmaxf(.01f,selo.x):1;
  if(estado==1&&onda.x<.99f){float l=68*(1+.55f*onda.x);gfx_anel((GfxRect){cx-l*.5f,cy-l*.5f,l,l},.5f,3,GFX_TOK_RGB(c),(1-onda.x)*.8f);}
  gd_cor((GfxRect){cx-34*k,cy-34*k,68*k,68*k},34*k,c,1);
  if(estado)gd_icone(estado>1?"aj_chevron-right":estado>0?"aj_check":"aj_x",cx-17*k,cy-17*k,34*k,GD_PAPEL_TINTA);
  else gfx_arco((GfxRect){cx-17,cy-17,34,34},4,gv_reduzir_movimento()?0:(SDL_GetTicks()%1600)/1600.0f,.7f,GFX_TOK_RGB(GD_PAPEL_TINTA),1);
}
static void en_dados(const char *const *ic,const char *const *t,const char *const *ex,int n){
  GfxRect v=en_vitrine();float h=132,y=v.y+(v.h-n*h-(n-1)*20)*.5f;
  for(int i=0;i<n;i++,y+=h+20){
    gd_cor((GfxRect){v.x+48,y,v.w-96,h},24,en_chapa(),1);
    en_simbolo(ic[i],v.x+76,y+30,72,0);
    gd_tx(GD_APOIO,t[i],NV_C_GLASS_FG_66,v.x+174,y+30,740);
    gd_tx(txt_papel_vod(34,700),ex[i],NV_C_TEXT_PRIMARY,v.x+174,y+58,740);
  }
}
/* O guia sendo montado: nomes reais quando ja existem, barras no lugar do que falta. */
static void en_guia(float y,int programas){
  GfxRect g={EN_X+32,y,976,294};gd_cor(g,24,en_chapa(),1);
  int k=0;static const float w[3]={300,230,238};
  for(int l=0;l<4;l++){
    while(k<count&&(inventory[k].kind!=G5_LIVE||!inventory[k].name[0]))k++;
    float ly=g.y+16+l*68,x=g.x+16;
    if(k<count)gd_tx(GD_APOIO,inventory[k++].name,NV_C_TEXT_PRIMARY,x+12,ly+17,148);
    else gd_cor((GfxRect){x+12,ly+23,96,12},6,NV_C_TEXT_PRIMARY,.12f);
    x+=168;
    for(int c=0;c<3;c++){
      gd_cor((GfxRect){x,ly,w[c],58},12,en_chapa(),1);
      gd_cor((GfxRect){x+16,ly+23,w[c]*(.3f+((l+c)%3)*.12f),12},6,NV_C_TEXT_PRIMARY,programas>l?.5f:.12f);
      x+=w[c]+8;
    }
  }
}
static void en_tipos(int alvo){
  static const char *n[]={"Canais ao vivo","Filmes","Séries"},*ic[]={"aj_tv","aj_film","aj_clapperboard"};
  int on[]={draft.live,draft.movies,draft.series};GfxRect v=en_vitrine();
  for(int i=0;i<3;i++){
    GfxRect r={v.x+32+i*332,v.y+32,312,521};
    gd_cor(r,22,en_chapa(),1);
    if(i==0)en_foto("esportes/soccer-high.jpg",r,22);
    float pos[2]={.35f,1};unsigned c[2]={GD_COM_ALFA(NV_C_HOME21_C_0B0D10,0),GD_COM_ALFA(NV_C_HOME21_C_0B0D10,230)};
    gfx_degrade(r,22,0,2,pos,c);
    if(!on[i])gd_cor(r,22,NV_C_HOME21_C_0B0D10,.6f);
    if(i)gd_icone(ic[i],r.x+108,r.y+170,96,GD_COM_ALFA(NV_C_TEXT_PRIMARY,on[i]?255:110));
    gd_tx(txt_papel_vod(28,700),i18n(n[i]),GD_COM_ALFA(NV_C_TEXT_PRIMARY,on[i]?255:130),r.x+26,r.y+450,260);
    if(i==alvo)gfx_anel(r,22/r.h,4,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),1);
  }
}
/* Cada categoria e uma etiqueta: acesa entra na TV, apagada fica de fora. */
static void en_categorias(void){
  GfxRect v=en_vitrine();float x=v.x+32,y=v.y+32;int foc=focus-2,ini=0;
  if(foc>=0&&foc<group_count)ini=foc/24*24;
  GfxRecorteAnt c=gfx_recorte_dentro(v.x,v.y,v.w,v.h-16);
  for(int i=ini;i<group_count&&y+56<v.y+v.h-8;i++){
    const char *t=group_label(groups[i]);float w=fminf(gd_larg(GD_BODYL,t)+48,420);
    if(x+w>v.x+v.w-32){x=v.x+32;y+=68;if(y+56>v.y+v.h-8)break;}
    GfxRect r={x,y,w,56};
    gd_cor(r,28,group_on[i]?NV_C_GLASS_SEG_ON:en_chapa(),group_on[i]?1:.5f);
    if(i==foc)gfx_anel(r,.5f,3,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),1);
    gd_tx(GD_BODYL,t,group_on[i]?NV_C_TEXT_PRIMARY:NV_C_GLASS_FG_66,x+24,y+(56-gd_caixa(GD_BODYL))*.5f,w-44);
    x+=w+12;
  }
  gfx_recorte_voltar(c);
}
static const char *en_host(char *out,size_t n){
  const char *u=draft.type==0?draft.server:draft.playlist,*p=strstr(u,"://");p=p?p+3:u;
  const char *a=strchr(p,'@'),*b=strchr(p,'/');if(a&&(!b||a<b))p=a+1;   /* nunca o usuario do link */
  size_t k=strcspn(p,":/?");snprintf(out,n,"%.*s",(int)k,p);
  if(!out[0])snprintf(out,n,"%s",i18n("Servidor"));
  return out;
}
static int en_quantos(int kind){int n=0;for(int i=0;i<count;i++)n+=inventory[i].kind==kind;return n;}

/* --- os sete passos -------------------------------------------------------------- */
/* O que cada tipo pede. Na troca, o de antes sai por baixo do que chega. */
static void en_tipo_vit(int g,float ms,int ant){
  float og=gfx_opacidade_grupo,s=mn_sai(ms),m=mn_ms;
  if(ant>=0&&ant!=g&&s>0){gfx_opacidade_grupo=og*s;int sa=mn_saindo;mn_saindo=2;float q=mn_sai_ms;mn_sai_ms=ms;en_tipo_vit(ant,1e4f,-1);mn_fim();mn_saindo=sa;mn_sai_ms=q;gfx_opacidade_grupo=og;}
  if(ms<1e3f)mn_ms=ms;
  if(g==0){
    const char *di[]={"aj_globe","aj_user","aj_key-round"},*dt[]={i18n("Servidor"),i18n("Usuário"),i18n("Senha")};
    const char *dx[]={"http://tv.example.com:8080","marina","\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2"};
    en_dados(di,dt,dx,3);
  }else if(g==1){
    const char *di[]={"aj_link"},*dt[]={i18n("URL da lista M3U")},*dx[]={"https://example.com/tv.m3u"};
    en_dados(di,dt,dx,1);
  }else en_ligacao("aj_smartphone",i18n("Celular"),"","aj_tv",i18n("Esta TV"),"",2);
  mn_ms=m;
}
static void en_tipo(void){
  static const char *n[]={"Conta Xtream","Lista M3U","Arquivo M3U","Configurar pelo celular"};
  static const char *s[]={"Servidor, usuário e senha.","Cole o link da lista do provedor.","Envie uma lista pelo celular.","Leia o QR e continue no celular."};
  static const char *ic[]={"aj_key-round","aj_link","aj_file-text","aj_smartphone"};
  static int ult,ant=-1;static float ms=1e4f;
  if(!mn_saindo){if(focus>=0&&focus<4&&focus!=ult){ant=ult;ult=focus;ms=0;}else ms+=gv_dt*1000;}
  EnBt b[]={{4,i18n("Voltar ao Guia"),"pl_chevron-left"}};
  int grupo=ult>1?2:ult,ga=ant>1?2:ant;
  en_tipo_vit(grupo,mn_saindo||ga==grupo?1e4f:ms,ga);
  en_legenda(i18n(n[ult]),i18n("Use os dados enviados pelo seu provedor."),1,7);
  en_folha(80+4*EN_PASSO+8+EN_BT_H(b)+28,i18n("Adicionar fonte"));
  for(int i=0;i<4;i++)en_linha(i,ic[i],i18n(n[i]),i18n(s[i]),1,31+80+i*EN_PASSO);
  EN_BT(b,31+80+4*EN_PASSO+8,1);
}
static void en_arquivo(void){
  en_ligacao("aj_smartphone",i18n("Celular"),"","aj_tv",i18n("Esta TV"),"",2);
  en_legenda(i18n("Arquivo M3U"),i18n("Envie uma lista pelo celular."),2,7);
  en_folha(80+2*EN_PASSO+20,i18n("Arquivo M3U"));
  en_linha(0,"aj_smartphone",i18n("Enviar arquivo pelo celular"),i18n("Leia o QR e continue no celular."),1,111);
  en_linha(1,"aj_link",i18n("M3U por URL"),i18n("Arquivo muito grande. Use uma URL."),1,111+EN_PASSO);
}
/* O TECLADO DA TV AO VIVO (S-02, S-02S, S-02F): um so, fora da ilha, com o que se
 * escreve grande em cima dele. Letras em QWERTY e, com #+=, simbolos e acentos.
 * 100..139 escrevem; 140 maiusculas, 141 troca, 142 http://, 143 .com, 144 espaco,
 * 145 apaga, 146 vai ao proximo campo. */
static int en_erro,en_ult_tecla=EN_TECLA_INI;
static const char *const en_teclas[2][40]={
  {"1","2","3","4","5","6","7","8","9","0","q","w","e","r","t","y","u","i","o","p","a","s","d","f","g","h","j","k","l","@","z","x","c","v","b","n","m",".",":","/"},
  {"1","2","3","4","5","6","7","8","9","0","-","_","?","=","&","%","#","+","~","*","á","â","ã","à","é","ê","í","ó","ô","õ","ú","ü","ç","ñ","!","$",",",";","(",")"}};
static const char *en_letra(int i,char *b){
  snprintf(b,5,"%s",en_teclas[en_simbolos][i]);
  if(cred_maiuscula()){
    if(b[0]>='a'&&b[0]<='z')b[0]-=32;
    else if((unsigned char)b[0]==0xC3&&(unsigned char)b[1]>=0xA0)b[1]-=32;
  }
  return b;
}
static char *en_alvo(size_t *max){
  int f=credential_field;
  *max=(size_t)input_max(draft.type&&f==0?3:f);
  return f==6?draft.name:f==1?draft.user:f==2?draft.password:draft.type?draft.playlist:draft.server;
}
/* Escreve no campo, da folha ou de um teclado fisico. Para numa letra inteira. */
static void en_inserir(const char *t){
  size_t max;char *v=en_alvo(&max);size_t n=strlen(v);
  for(;*t;){
    unsigned char c=(unsigned char)*t;size_t k=c<0x80?1:c<0xE0?2:c<0xF0?3:4;
    if(strnlen(t,k)<k||n+k>max)break;
    if(c>=0x20&&c!=0x7F){memcpy(v+n,t,k);n+=k;}
    t+=k;
  }
  v[n]=0;use_saved=0;en_erro=0;
}
static int en_digitando(void){return en_ativo()&&!strcmp(screen,"setup-credenciais");}
/* Apagar do teclado fisico: 1 enquanto ha o que apagar; vazio, volta uma tela. */
static int en_apagar(void){
  size_t max;char *v=en_alvo(&max);int fim=-1;
  if(!v[0])return 0;
  busca_apagar_antes(v,strlen(v),&fim);use_saved=0;en_erro=0;return 1;
}
static void en_tecla(int id){
  char b[8];
  if(id==140){credential_caixa=!credential_caixa;return;}
  if(id==141){en_simbolos=!en_simbolos;return;}
  if(id==145){en_apagar();return;}
  if(id==146){   /* Proximo: Nome, Servidor, Usuario, Senha, Testar conexao */
    int f=credential_field;credential_caixa=en_simbolos=0;
    if(f==6)credential_field=0;else if(draft.type==0&&f<2)credential_field=f+1;else{focus=3;return;}
    focus=EN_TECLA_INI;return;
  }
  en_inserir(id==142?"http://":id==143?".com":id==144?" ":en_letra(id-100,b));
}
static int en_url(void){return credential_field==0;}
static GfxRect en_tecla_pos(int id){
  static const float lu[7]={100,132,150,120,228,100,206},lt[7]={100,132,0,0,522,100,206};
  int i=id-100;if(i<40)return (GfxRect){56+i%10*112.0f,360+i/10*100.0f,100,88};
  const float *l=en_url()?lu:lt;float x=56;
  for(int k=0;k<i-40;k++)if(l[k]>0)x+=l[k]+12;
  return (GfxRect){x,760,l[i-40],88};
}
/* As setas: teclado e ilha sao duas areas vizinhas, e nada pula de uma para a
 * outra por acaso. 0 = fim, a peca em foco cede. */
static int en_nav(SDL_Keycode k){
  static const int xt[]={6,0,1,2,4},m3[]={6,0,4};
  const int *l=draft.type==0?xt:m3;int n=draft.type==0?5:3;
  if(focus>=100){
    int i=focus-100,lin=i<40?i/10:4;
    if(k==SDLK_LEFT||k==SDLK_RIGHT){
      int d=k==SDLK_RIGHT?1:-1,t=focus+d;
      while(lin==4&&t>=140&&t<=146&&en_tecla_pos(t).w<=0)t+=d;
      if(lin<4?t-100>=lin*10&&t-100<lin*10+10:t>=140&&t<=146){focus=en_ult_tecla=t;return 1;}
      if(d<0)return 0;
      en_ult_tecla=focus;focus=credential_field;return 1;
    }
    int nl=lin+(k==SDLK_DOWN?1:-1);if(nl<0||nl>4)return 0;
    GfxRect a=en_tecla_pos(focus);float cx=a.x+a.w*.5f,m=1e9f;int t=-1;
    for(int q=nl<4?nl*10:40;q<(nl<4?nl*10+10:47);q++){
      GfxRect b=en_tecla_pos(100+q);if(b.w<=0)continue;
      float f=cx<b.x?b.x-cx:cx>b.x+b.w?cx-b.x-b.w:0;f+=fabsf(b.x+b.w*.5f-cx)*.01f;
      if(f<m){m=f;t=100+q;}
    }
    focus=en_ult_tecla=t;return 1;
  }
  if(k==SDLK_LEFT){if(focus==3){focus=4;return 1;}focus=en_ult_tecla;if(en_tecla_pos(focus).w<=0)focus=EN_TECLA_INI;return 1;}
  if(k==SDLK_RIGHT){if(focus!=4)return 0;focus=3;return 1;}
  int p=focus==3?n-1:0;for(int i=0;i<n;i++)if(l[i]==focus)p=i;
  int t=p+(k==SDLK_DOWN?1:-1);if(t<0||t>=n)return 0;
  focus=l[t];return 1;
}
/* Entrar no passo: as letras ja estao prontas no primeiro campo que falta. */
static void en_entrar(void){
  credential_field=draft.type?0:!draft.server[0]?0:!draft.user[0]?1:!draft.password[0]?2:0;
  focus=en_ult_tecla=EN_TECLA_INI;credential_caixa=en_simbolos=en_erro=0;
}
static int en_completo(const char *u){
  const char *h=!strncmp(u,"http://",7)?u+7:!strncmp(u,"https://",8)?u+8:NULL;if(!h)return 0;
  const char *a=strchr(h,'@'),*b=strchr(h,'/');if(a&&(!b||a<b))h=a+1;
  size_t n=strcspn(h,":/?");const char *p=memchr(h,'.',n);return p&&p>h&&(size_t)(p-h)+1<n&&g5_http_url(u);
}
/* Testar: 1 pode ir. Senao, leva ao que falta (S-22). */
static int en_pode_testar(void){
  const char *u=draft.type?draft.playlist:draft.server;
  en_erro=1;credential_caixa=en_simbolos=0;
  if(!g5_http_url(u)){credential_field=0;focus=en_ult_tecla=!strncmp(u,"http",4)?EN_TECLA_INI:142;return 0;}
  if(draft.type==0&&!draft.user[0]){credential_field=1;focus=EN_TECLA_INI;return 0;}
  if(draft.type==0&&!draft.password[0]){credential_field=2;focus=EN_TECLA_INI;return 0;}
  en_erro=0;return 1;
}
static void en_rot(const char *t,float dy){gd_tx(txt_papel_vod(28,700),t,NV_C_GLASS_FG_66,56,150+dy,1100);}
static void en_escrita(void){
  static MnTexto tr;int f=credential_field;char b[1100];
  const char *rot=i18n(f==6?"Nome":f==1?"Usuário":f==2?"Senha":draft.type==0?"Servidor":"URL da lista M3U");
  size_t max;const char *val=en_alvo(&max);
  mn_texto(&tr,rot,en_rot);
  if(f==2){size_t n=strlen(val),k=0;for(size_t i=0;i<n&&i<28;i++){memcpy(b+k,"\xE2\x80\xA2",3);k+=3;}b[k]=0;}   /* a senha nunca aparece */
  else snprintf(b,sizeof b,"%s",val);
  TxtEstilo e=gd_larg(TXT_VOD_60B,b)<=1090?TXT_VOD_60B:TXT_VOD_40B;
  const char *p=b;size_t tam=strlen(b);   /* um link comprido mostra o FIM */
  if(e==TXT_VOD_40B&&gd_larg(e,b)>1090){p=b+(tam>44?tam-44:0);while(((unsigned char)*p&0xC0)==0x80)p++;}
  float ty=194+(84-gd_caixa(e))*.5f,w=b[0]?gd_tx(e,p,NV_C_TEXT_PRIMARY,56,ty,1100):0;
  if(!b[0])gd_tx(TXT_VOD_60B,i18n(f==6?"Sua fonte":"Falta preencher"),GD_COM_ALFA(NV_C_TEXT_PRIMARY,90),66,194+(84-gd_caixa(TXT_VOD_60B))*.5f,1090);
  if(focus>=100&&!mn_saindo){float ar,ag,ab,ch=gd_caixa(e)-8;ajustes_acento(&ar,&ag,&ab);gfx_cor((GfxRect){58+w,ty+4,4,ch},2/ch,ar,ag,ab,1);}
  if(f==0&&(b[0]||en_erro)){
    int ok=en_completo(val),ruim=en_erro&&!g5_http_url(val);
    gd_icone(ruim?"aj_triangle-alert":ok?"aj_check":"aj_loader",56,292,24,ruim?NV_C_STATUS_RED:ok?NV_C_STATUS_GREEN:NV_C_BLUE);
    gd_tx(GD_BODYL,i18n(ruim?"Comece com http:// ou https://":ok?"Endereço completo":"Falta terminar o endereço"),NV_C_GLASS_FG_88,92,290,1060);
  }
}
static void en_teclado(void){
  static const char *const ic[]={"aj_arrow-big-up",NULL,NULL,NULL,NULL,"aj_delete",NULL};
  static NvMola a;static unsigned q;
  float alvo=focus>=100?1:.4f;   /* com o foco na ilha as teclas recuam */
  if(gfx_quadro_n-q>12u)a=nv_mola(alvo,NV_MV_TEXTO);
  q=gfx_quadro_n;if(!mn_saindo){nv_mola_vai(&a,alvo,NV_MV_TEXTO);nv_mola_anda(&a,gv_dt,mn_red());}
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a.x;int base=mn_i;
  for(int i=0;i<47;i++){
    int id=100+i,ac=i-40;char b[8];GfxRect p=en_tecla_pos(id);if(p.w<=0)continue;
    mn_i=base+(ac<0?i/10:4);   /* cada fileira entra junta */
    float f=mn_objeto(id,p,NV_MV_FOCO_BOTAO,0),v=gv_ff_tinta(f);GfxRect r=gv_ff_ceder(p,f);
    const char *t=ac<0?en_letra(i,b):ac==1?en_simbolos?"abc":"#+=":ac==2?"http://":ac==3?".com":ac==6?i18n("Próximo"):NULL;
    unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v);TxtEstilo e=ac<0?txt_papel_vod(34,600):f>.5f?GD_BODYL_SEL:GD_BODYL;
    if(f>0)gd_sombra(r,22,f);
    gd_cor(r,22,(!ac&&cred_maiuscula())||(ac==1&&en_simbolos)?NV_C_GLASS_SEG_ON:en_chapa(),1);gd_papel_foco(r,22,f);
    if(t)en_centro(e,t,ink,r.x+r.w*.5f,r.y+(r.h-gd_caixa(e))*.5f,p.w-16);
    else if(ac==4){   /* a barra de espaco do Lucide, que nao esta no pacote de icones */
      float x=r.x+r.w*.5f-14,by=r.y+50;
      gd_cor((GfxRect){x,by,28,3},1.5f,ink,1);gd_cor((GfxRect){x,by-6,3,8},1.5f,ink,1);gd_cor((GfxRect){x+25,by-6,3,8},1.5f,ink,1);
    }else gd_icone(ic[ac],r.x+(r.w-32)*.5f,r.y+28,32,ink);
    mn_fim();en_reg(id,p);
  }
  gfx_opacidade_grupo=og;mn_i=0;
}
/* Linha quieta de 64; a que esta em edicao ou em foco cresce para 108 e mostra o valor. */
static float en_campo(int k,int id,const char *rot,const char *val,int falta,float y){
  static NvMola h[4];static unsigned q[4];
  int foc=nav<0&&focus==id&&!sem_foco,at=credential_field==id;
  float alvo=at?108:64;
  if(gfx_quadro_n-q[k]>12u)h[k]=nv_mola(alvo,NV_MV_ILHA_A);
  q[k]=gfx_quadro_n;if(!mn_saindo){nv_mola_vai(&h[k],alvo,NV_MV_ILHA_A);nv_mola_anda(&h[k],gv_dt,mn_red());}
  GfxRect p={EN_IX,y,EN_IW,h[k].x};float t,dx,f=anim_clamp(mn_foco(id,foc,&t,&dx),0,1),v=gv_ff_tinta(f),g=anim_clamp((h[k].x-64)/44,0,1),og;
  mn_ini(p,t,dx,0);GfxRect r=gv_ff_ceder(p,f);
  gd_cor(r,24,NV_C_GLASS_SEG_ON,g);gd_papel_foco(r,24,f);
  unsigned forte=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v),fraca=gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v);
  if(falta&&en_erro)fraca=gd_mistura(NV_C_STATUS_RED,GD_PAPEL_TINTA,v);
  og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*(1-anim_clamp(g*2,0,1));
  {float lw=fminf(gd_larg(GD_APOIO,val),r.w-230);
   gd_tx(GD_BODYL,rot,falta?fraca:forte,r.x+22,r.y+(r.h-gd_caixa(GD_BODYL))*.5f,r.w-lw-60);
   gd_tx(GD_APOIO,val,fraca,r.x+r.w-22-lw,r.y+(r.h-gd_caixa(GD_APOIO))*.5f,lw+4);}
  gfx_opacidade_grupo=og*anim_clamp(g*2-1,0,1);
  gd_tx(GD_APOIO,rot,gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v),r.x+22,r.y+18,r.w-44);
  gd_tx(txt_papel_vod(28,700),val,falta?fraca:gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v),r.x+22,r.y+50,r.w-44);
  gfx_opacidade_grupo=og;mn_fim();en_reg(id,p);
  return y+h[k].x+20;
}
static void en_credenciais(void){
  int xt=draft.type==0;static const char pontos[]="••••••••";
  if(!mn_saindo&&(focus==6||(focus>=0&&focus<(xt?3:1))))credential_field=focus;
  const char *fp=i18n("Falta preencher"),*u=xt?draft.server:draft.playlist;
  EnBt b[]={{4,i18n("Digitar no celular"),"aj_smartphone"},{3,i18n("Testar conexão"),"aj_chevron-right"}};
  mn_i=0;mn_ini((GfxRect){56,150,1108,170},1,0,0);en_escrita();mn_fim();
  en_teclado();
  if(!mn_saindo)en_passos(56,986,2,7);
  en_folha(120-31+(xt?4:2)*84.0f+44+12+EN_BT_H(b)+28,i18n("Dados do provedor"));
  float y=120;
  y=en_campo(0,6,i18n("Nome"),draft.name[0]?draft.name:i18n("Sua fonte"),0,y);
  y=en_campo(1,0,i18n(xt?"Servidor":"URL da lista M3U"),u[0]?u:fp,!u[0],y);
  if(xt){
    y=en_campo(2,1,i18n("Usuário"),draft.user[0]?draft.user:fp,!draft.user[0],y);
    y=en_campo(3,2,i18n("Senha"),draft.password[0]?pontos:fp,!draft.password[0],y);
  }
  EN_BT(b,y+12,1);
}
static void en_teste(void){
  int ocup=atomic_load(&busy)!=0;char h[200],v[160],d[40]="";
  en_host(h,sizeof h);
  en_ligacao("aj_tv",i18n("Esta TV"),"","aj_server",h,i18n(ocup?"Testando conexão…":test_ok?"Conectado":"Falha na conexão"),ocup?0:test_ok?1:-1);
  en_legenda(i18n(ocup?"Testando conexão…":test_ok?"Conexão estabelecida":"Falha na conexão"),i18n("Use os dados enviados pelo seu provedor."),3,7);
  int conta=test_ok&&draft.type==0&&!ocup,n=1;
  if(conta){n=3;
    snprintf(v,sizeof v,i18n("%d de %d"),tested.conexoes,tested.maxConexoes);
    if(tested.expira){time_t t=(time_t)tested.expira;struct tm tm;localtime_r(&t,&tm);strftime(d,sizeof d,"%d/%m/%Y",&tm);n=4;}
  }
  EnBt b[]={{0,i18n(ocup?"Testando conexão…":test_ok?"Continuar":"Tentar novamente"),ocup?"aj_loader":test_ok?"aj_chevron-right":"aj_rotate-cw"},{1,i18n("Editar"),"aj_pencil"}};
  en_folha(80+n*EN_PASSO+8+EN_BT_H(b)+28,i18n("Teste de conexão"));
  float y=111;
  en_linha(-1,"aj_globe",i18n(draft.type==0?"Servidor":"URL da lista M3U"),h,test_ok&&!ocup?2:0,y);y+=EN_PASSO;
  if(conta){
    en_linha(-1,"aj_monitor",i18n("Conexões"),v,0,y);y+=EN_PASSO;
    if(d[0]){en_linha(-1,"aj_calendar",i18n("Validade"),d,0,y);y+=EN_PASSO;}
    en_linha(-1,"aj_radio",i18n("Canais ao vivo"),tested.temM3u8?"HLS · MPEG-TS":"MPEG-TS",0,y);y+=EN_PASSO;
  }
  EN_BT(b,y+8,1);
}
static void en_importar(void){
  static const char *n[]={"Canais ao vivo","Filmes","Séries","Guia de programação"},*ic[]={"aj_tv","aj_film","aj_clapperboard","aj_calendar"};
  int on[]={draft.live,draft.movies,draft.series,draft.epg};static int ult;if(focus>=0&&focus<4)ult=focus;
  if(ult<3)en_tipos(ult);else{en_vitrine();en_guia(EN_VY+146,4);}
  en_legenda(i18n(n[ult]),i18n("Escolha o que importar"),4,7);
  EnBt b[]={{4,i18n("Continuar"),"aj_chevron-right"}};
  en_folha(80+4*EN_PASSO+8+EN_BT_H(b)+28,i18n("Importar"));
  for(int i=0;i<4;i++)en_linha(i,ic[i],i18n(n[i]),NULL,on[i]?4:3,111+i*EN_PASSO);
  EN_BT(b,111+4*EN_PASSO+8,1);
}
#define EN_CATS 8
static void en_grupos(void){
  int vis[G5_GROUPS],nv=cat_vis(vis),p=-1,ligadas=0;static int ini;
  for(int j=0;j<nv;j++)if(focus==2+vis[j])p=j;
  if(p>=0)ini=p/EN_CATS*EN_CATS;
  if(ini>=nv)ini=0;
  for(int i=0;i<group_count;i++)ligadas+=group_on[i]!=0;
  en_categorias();
  char t[96];snprintf(t,sizeof t,i18n("%d de %d"),ligadas,group_count);
  if(p>=0)en_legenda(group_label(groups[vis[p]]),t,5,7);else en_legenda(i18n("Categorias"),t,5,7);
  int n=nv-ini<EN_CATS?nv-ini:EN_CATS;if(n<1)n=1;
  EnBt topo[]={{0,i18n("Buscar"),"aj_search"},{1,i18n("Selecionar tudo"),"aj_check"}};
  EnBt fim[]={{3+group_count,i18n("Continuar"),"aj_chevron-right"}};
  float ht=EN_BT_H(topo),y=111;
  en_folha(80+ht+12+n*EN_PASSO+EN_PASSO+20+EN_BT_H(fim)+28,i18n("Categorias"));
  EN_BT(topo,y,1);y+=ht+12;
  if(!nv)gd_tx(GD_BODYL,i18n(atomic_load(&busy)?"Carregando…":"Nenhuma categoria"),NV_C_GLASS_FG_88,EN_IX,y+16,EN_IW);
  for(int j=ini;j<nv&&j<ini+EN_CATS;j++)en_linha(2+vis[j],"aj_folder",group_label(groups[vis[j]]),NULL,group_on[vis[j]]?4:3,y+(j-ini)*EN_PASSO);
  y+=n*EN_PASSO;
  gd_cor((GfxRect){EN_IX,y+1,EN_IW,1},0,NV_C_GLASS_DIVIDER,1);y+=10;
  en_linha(2+group_count,"aj_lock",i18n("Ocultar conteúdo adulto"),NULL,rules.hide_adult?4:3,y);y+=EN_PASSO;
  EN_BT(fim,y+6,1);
}
static void en_epg(void){
  en_vitrine();en_guia(EN_VY+146,draft.epg||draft.xmltv[0]?4:0);
  en_legenda(i18n("Guia de programação"),i18n("Canais, horários e prévia na mesma tela. Navegue sem perder o que está passando."),6,7);
  EnBt b[]={{2,i18n("Importar"),"aj_check"}};
  en_folha(80+2*EN_PASSO+8+EN_BT_H(b)+28,i18n("Guia de programação"));
  en_linha(0,"aj_calendar",i18n("Usar guia do provedor"),NULL,draft.epg?4:3,111);
  en_linha(1,"aj_link",i18n("URL XMLTV"),i18n(draft.xmltv[0]?"Configurado":"Opcional"),1,111+EN_PASSO);
  EN_BT(b,111+2*EN_PASSO+8,1);
}
static void en_pronto(void){
  GfxRect v=en_vitrine();
  if(en_foto("esportes/soccer-high.jpg",v,28)){
    float pos[2]={0,1};unsigned c[2]={GD_COM_ALFA(NV_C_HOME21_C_0B0D10,90),GD_COM_ALFA(NV_C_HOME21_C_0B0D10,235)};
    gfx_degrade(v,28,0,2,pos,c);
  }
  gd_tx(TXT_VOD_40B,draft.name[0]?draft.name:i18n("Sua fonte"),NV_C_TEXT_PRIMARY,v.x+40,v.y+150,v.w-80);
  en_guia(v.y+227,4);
  en_legenda(i18n("Fonte adicionada ao perfil"),i18n("Conteúdo adulto oculto por padrão."),7,7);
  static const char *n[]={"Canais ao vivo","Filmes","Séries"},*ic[]={"aj_tv","aj_film","aj_clapperboard"};
  int q[]={en_quantos(G5_LIVE),en_quantos(G5_MOVIE),en_quantos(G5_SERIES)},m=0;
  for(int i=0;i<3;i++)m+=q[i]>0;
  EnBt b[]={{0,i18n("Abrir o Guia de TV"),"aj_tv"},{1,i18n("Filmes e séries"),"aj_film"},{2,i18n("Gerenciar fontes"),"aj_settings-2"}};
  en_folha(80+m*EN_PASSO+8+EN_BT_H(b)+28,i18n("Pronto"));
  float y=111;for(int i=0;i<3;i++)if(q[i]){en_linha(-1,ic[i],i18n(n[i]),gd_int(q[i]),2,y);y+=EN_PASSO;}
  EN_BT(b,y+8,1);
}
static void en_celular(void){
  int passo=phone_step(),venceu=celular_estado()==CEL_EXPIROU||celular_estado()==CEL_FALHOU||celular_estado()==CEL_PARADO;
  if(passo==4){en_pronto();return;}
  EnBt b[]={{4,i18n("Continuar na TV"),"aj_tv"},{5,i18n("Novo QR"),"aj_rotate-cw"}};
  if(passo==0||venceu){
    GfxRect v=en_vitrine(),q={v.x+300,v.y+72,440,440};
    int url=!venceu&&celular_url()[0];
    gd_cor(q,32,NV_C_TEXT_PRIMARY,url?1:.16f);
    if(url)celb_qr_desenhar_lado(celular_url(),q.x+32,q.y+32,376,1);
    else gd_icone("aj_wifi-off",q.x+160,q.y+160,120,NV_C_TEXT_PRIMARY);
    en_legenda(i18n(venceu?"Este código expirou":"Aponte a câmera para o código"),i18n(venceu?"Leia o QR e continue no celular.":"Celular e TV na mesma rede Wi-Fi."),1,4);
    en_folha(80+(url?166:0)+8+EN_BT_H(b)+28,i18n("Configurar pelo celular"));
    float y=111;
    if(url){
      const char *t=strrchr(celular_url(),'/');char c[32];snprintf(c,sizeof c,"%.4s  %.4s",t?t+1:"",t&&strlen(t)>5?t+5:"");
      gd_tx(GD_CAP,celular_url(),NV_C_GLASS_FG_66,EN_IX,y,EN_IW);
      gd_tx(TXT_VOD_58B,c,NV_C_TEXT_PRIMARY,EN_IX,y+34,EN_IW);
      gd_tx(GD_APOIO,i18n("Não compartilhe este código."),NV_C_GLASS_FG_88,EN_IX,y+118,EN_IW);y+=166;
    }
    if(venceu){EnBt v2[]={b[1],b[0]};EN_BT(v2,y+8,1);}else EN_BT(b,y+8,1);
    return;
  }
  static const char *n[]={"Conectado à TV","Dados do provedor","Importar","Categorias"},*ic[]={"aj_smartphone","aj_key-round","aj_download","aj_folder"};
  en_vitrine();en_guia(EN_VY+146,0);
  en_legenda(i18n(phone_stage==4?"Importando…":phone_stage==1?"Testando conexão…":"Conectado à TV"),i18n(passo>=3?"Conectado. Escolha o conteúdo e os grupos antes de importar.":"Use os dados enviados pelo seu provedor."),passo+1>4?4:passo+1,4);
  en_folha(80+4*EN_PASSO+8+EN_BT_H(b)+28,i18n("Configurar pelo celular"));
  for(int i=0;i<4;i++)en_linha(-1,ic[i],i18n(n[i]),i18n(i<passo?"Pronto":i==passo?"Em andamento":"A seguir"),i<passo?2:0,111+i*EN_PASSO);
  EN_BT(b,111+4*EN_PASSO+8,1);
}
static int en_ativo(void){return g5p_ativo()&&!strncmp(screen,"setup-",6);}
static void en_passo_tela(void){
  if(!strcmp(screen,"setup-celular-tv")||(!strcmp(screen,"setup-pronto")&&phone_stage==3))en_celular();
  else if(!strcmp(screen,"setup-tipo"))en_tipo();
  else if(!strcmp(screen,"setup-arquivo"))en_arquivo();
  else if(!strcmp(screen,"setup-credenciais"))en_credenciais();
  else if(!strcmp(screen,"setup-teste"))en_teste();
  else if(!strcmp(screen,"setup-importar"))en_importar();
  else if(!strcmp(screen,"setup-categorias"))en_grupos();
  else if(!strcmp(screen,"setup-epg"))en_epg();
  else en_pronto();
  if(message[0]&&!mn_saindo)gd_tx(GD_BODYL,message,NV_C_TEXT_PRIMARY,EN_X,1004,EN_VW);
}

/* O passo que sai: so o conteudo, por baixo do que chega. A folha e uma so. */
static void en_velho(void){
  float a=mn_sai(mn_sai_ms);
  if(mn_saindo||!mn_velha[0]||a<=0)return;
  float og=gfx_opacidade_grupo,dt=gv_dt;int sf=sem_foco,sp=gd_sem_ponteiro,pa=gv_ff_parado;
  gfx_opacidade_grupo=og*a;gv_dt=0;sem_foco=1;gd_sem_ponteiro=1;gv_ff_parado=1;mn_saindo=1;
  gv_como(mn_velha,en_passo_tela);
  mn_saindo=0;gv_dt=dt;sem_foco=sf;gd_sem_ponteiro=sp;gv_ff_parado=pa;gfx_opacidade_grupo=og;
}
static void en_tela(void){
  if(mn_q!=gfx_quadro_n){
    int seguida=gfx_quadro_n-mn_q<=12u;mn_q=gfx_quadro_n;
    mn_ms+=gv_dt*1000;mn_sai_ms+=gv_dt*1000;
    if(!seguida){mn_ilha_ok=0;mn_tela[0]=0;}
    if(strcmp(mn_tela,screen)){
      snprintf(mn_velha,sizeof mn_velha,"%s",mn_tela);snprintf(mn_tela,sizeof mn_tela,"%s",screen);
      mn_ms=0;mn_sai_ms=mn_velha[0]?0:1e4f;
    }
  }
  mn_i=0;en_recorta=0;
  en_passo_tela();
  if(en_recorta){gfx_recorte_voltar(en_clip);en_recorta=0;}
}

/* --- Guia sem canais: G-09, G-20 e G-21 -------------------------------------------- */
static int en_cart[4];   /* os cartoes deste quadro, para os vizinhos abrirem espaco */
static void en_cartao(int id,const char *ic,const char *t,const char *s,int i){
  GfxRect a={48+i*461.0f,660,441,300};float viz=0;
  for(int k=0;k<4;k++)if(k!=i&&en_cart[k]>0)viz+=(i>k?NV_MV_VIZINHO_PX:-NV_MV_VIZINHO_PX)*mn_luz(en_cart[k]);
  mn_i=i;
  float f=mn_objeto(id,a,NV_MV_FOCO_BOTAO,viz),v=gv_ff_tinta(f);GfxRect r=gv_ff_ceder(a,f);en_cart[i]=id;
  if(f>0)gd_sombra(r,30,f);
  gd_cor(r,30,NV_C_HOME21_C_1B2029,.92f);gd_papel_foco(r,30,f);
  en_simbolo(ic,r.x+30,r.y+30,76,v);
  gd_tx(txt_papel_vod(28,700),t,gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v),r.x+30,r.y+196,r.w-60);
  gd_tx(GD_APOIO,s,gd_mistura(NV_C_GLASS_FG_88,GD_PAPEL_TINTA,v),r.x+30,r.y+238,r.w-60);
  mn_fim();
  if(id>=0)gd_alvo(id,a.x,a.y,a.w,a.h);
}
static void en_vazio_foto(GLuint t,float asp,int var){
  (void)var;GfxRect tela={0,0,1920,1080};float p[4]={0,.28f,.62f,1};
  unsigned c[4]={GD_COM_ALFA(NV_C_HOME21_C_0B0D10,180),GD_COM_ALFA(NV_C_HOME21_C_0B0D10,90),GD_COM_ALFA(NV_C_HOME21_C_0B0D10,220),NV_C_HOME21_C_0B0D10};
  gfx_tex_aspect_atual=asp;gfx_rect(tela,t,GFX_ARTE,0,0,0,0,1,1,1,1);gfx_tex_aspect_atual=0;
  gfx_degrade(tela,0,0,4,p,c);
}
static void en_vazio_tit(const char *t,float dy){gd_tx(TXT_VOD_60B,t,NV_C_TEXT_PRIMARY,56,470+dy,1500);}
static void en_vazio_ap(const char *t,float dy){gd_tx(GD_TITLE,t,NV_C_GLASS_FG_88,56,556+dy,1700);}
static void en_vazio(void){
  GuiaFonteSaude src;char cam[700];
  gfx_arte_caminho("esportes/soccer-high.jpg",cam,sizeof cam);
  GLuint ft=tex_obter_larg(cam,1920);float fa=tex_aspecto(cam);
  /* Parada, a foto com o veu vira uma copia so (gfx_fundo_fixo). */
  if(!ft)en_fundo();else if(!gfx_fundo_fixo(ft,fa,509,en_vazio_foto))en_vazio_foto(ft,fa,509);
  int carrega=guia_busca_carregando(),tem=guia_fonte_saude(0,&src),on=0,total=0;
  for(int i=0;guia_fonte_saude(i,&src);i++){total++;on+=guia_fonte_ligada(i)!=0;}
  const char *t=carrega?"Carregando canais…":!tem?"Sua TV ao vivo começa aqui":on?"Suas fontes estão indisponíveis":"Suas fontes estão desligadas";
  const char *s=carrega?"":!tem?"Escolha como trazer seus canais."
    :on?"Tente atualizar suas fontes ou gerencie sua configuração.":"Ligue uma fonte para voltar a assistir aos seus canais.";
  static unsigned vq;static int vch=-1;static MnTexto ta,tb;
  int ch=carrega?3:!tem?0:on?2:1;
  if(gfx_quadro_n-vq>12u||vch!=ch){mn_ms=0;vch=ch;memset(en_cart,0,sizeof en_cart);}
  else if(vq!=gfx_quadro_n)mn_ms+=gv_dt*1000;
  vq=gfx_quadro_n;
  mn_texto(&ta,i18n(t),en_vazio_tit);mn_texto(&tb,*s?i18n(s):"",en_vazio_ap);
  if(carrega){
    float a=gv_reduzir_movimento()?1:.75f+.25f*sinf((float)SDL_GetTicks()/320.0f);
    for(int i=0;i<4;i++)gd_cor((GfxRect){48+i*461.0f,660,441,300},30,NV_C_HOME21_C_1B2029,.8f*a);
    return;
  }
  int reg=gv_reg;gv_reg=!gv_overlay()&&!gd_doca_opcoes_sem_input();
  int arma=focus<1100&&gv_zone!=5&&gv_reg;
  if(!tem){
    if(arma)focus=1703;
    en_cartao(1703,"aj_smartphone",i18n("Digitar no celular"),i18n("Aponte a câmera e termine no celular."),0);
    en_cartao(1701,"aj_key-round",i18n("Conta Xtream"),i18n("Servidor, usuário e senha."),1);
    en_cartao(1700,"aj_link",i18n("Lista M3U"),i18n("Cole o link da lista do provedor."),2);
    en_cartao(1704,"aj_file-text",i18n("Arquivo M3U"),i18n("Envie uma lista pelo celular."),3);
  }else{
    int k=0;
    if(on){if(arma)focus=1710;en_cartao(1710,"aj_rotate-cw",i18n("Tentar novamente"),i18n("Atualizar canais e programação"),k++);}
    for(int i=0;guia_fonte_saude(i,&src)&&k<3;i++){
      if(guia_fonte_ligada(i))continue;
      if(!k&&arma)focus=4000+i;
      char c[64];snprintf(c,sizeof c,i18n("%s canais"),gd_int(src.canais));
      en_cartao(4000+i,"aj_power",src.nome,src.canais>0?c:i18n("Desligada"),k++);
    }
    if(!k&&arma)focus=1799;
    char q[64];snprintf(q,sizeof q,i18n(total==1?"%d fonte":"%d fontes"),total);
    en_cartao(1799,"aj_settings-2",i18n("Gerenciar fontes"),q,k);
  }
  gv_reg=reg;
}
