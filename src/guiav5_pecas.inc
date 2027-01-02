/* Fluxo 05 · pecas comuns do Guia, Esportes, Match Center e Multiview:
 * papeis de texto na Inter de texto, superficies e foco das pranchas de 22/12.
 * Incluido por guiav5ui.c antes das telas. */

/* Pranchas de 22/12: o Guia inteiro na Inter de TEXTO ($font-ui); a Display
 * do resto do app e 3-9% mais estreita e quebrava as linhas noutro lugar. */
#define GD_PAPEL(c,p) txt_papel_vod(c,p)
#define GD_HERO GD_PAPEL(60,NV_TXT_HERO_WEIGHT)               /* titulo do programa, 60/700 */
#define GD_HERO_VAZIO TXT_VOD_52B                            /* Inter de texto, sem o corte Display */
#define GD_HERO_TRACO -1.4f
#define GD_DISPLAY GD_PAPEL(NV_TXT_DISPLAY_SIZE,NV_TXT_DISPLAY_WEIGHT)
/* Folhas do lote 6 (G-04, D-04, D-08): relogio D21 pequeno e apoio em
 * Caption 16; as outras folhas usam a hora em Title e o apoio em 18/500. */
static int gd_texto_inter;
#define GD_TITLE GD_PAPEL(NV_TXT_TITLE_SIZE,NV_TXT_TITLE_WEIGHT)
#define GD_BODYL GD_PAPEL(NV_TXT_BODY_L_SIZE,NV_TXT_BODY_L_WEIGHT)
#define GD_BODYL_SEL GD_PAPEL(NV_TXT_BODY_L_SIZE,NV_TXT_TITLE_WEIGHT)
#define GD_BODY GD_PAPEL(NV_TXT_BODY_SIZE,NV_TXT_BODY_WEIGHT)
#define GD_BODY_SEL GD_PAPEL(NV_TXT_BODY_SIZE,NV_TXT_TITLE_WEIGHT)
#define GD_CAP GD_PAPEL(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT)
#define GD_APOIO GD_PAPEL(18,NV_TXT_CAPTION_WEIGHT)
#define GD_MIN GD_PAPEL(NV_TXT_MIN_SIZE,NV_TXT_MIN_WEIGHT)
/* Caixa de linha de cada papel na prancha (Inter, line-height do Pencil). */
static float gd_caixa(TxtEstilo e){int corpo=0;txt_estilo_medidas(e,&corpo,NULL);return roundf((float)corpo*1.21f);}

/* Superficie de foco clara e a tinta dela ($glass-fg-88/66 ficam para o repouso). */
#define GD_PAPEL_COR NV_C_HOME21_C_F4F5F7FF
#define GD_PAPEL_TINTA NV_C_HOME21_C_171B23
/* Token com o alfa da prancha (0..255). */
#define GD_COM_ALFA(c,al) (((c)&~255u)|(unsigned)(al))

/* Chave com contexto: «Rever (guia)» traduz para o texto da prancha
 * («Catch-up») sem mudar outra tela que usa «Rever»; sem traducao (pt) o
 * sufixo sai e fica «Rever». */
static const char *gd_ctx(const char *k){
  const char *t=i18n(k);if(t!=k)return t;
  const char *p=strstr(k," (guia)");if(!p)return t;
  static char b[8][96];static int i;i=(i+1)&7;
  snprintf(b[i],sizeof b[i],"%.*s",(int)(p-k),k);return b[i];
}
/* Contagem com o separador de milhar do idioma («1.419», «1,419»). */
static const char *gd_int(int v){
  static char b[8][24];static int i;i=(i+1)&7;
  idioma_inteiro(ajustes_idioma(),v,b[i],sizeof b[i]);return b[i];
}

/* --- pecas ---------------------------------------------------------------- */
static void gd_cor(GfxRect r,float raioPx,unsigned cor,float a){
  if(r.w<=0||r.h<=0||a<=.002f)return;
  gfx_cor(r,raioPx/r.h,GFX_TOK_RGB(cor),GFX_TOK_A(cor)*a);
}
/* O rasterizador assenta a linha de base 1 px abaixo da prancha em todo corpo
 * do 17 para cima (medido contra os PNG do Fluxo 05). */
static float gd_tx_y(TxtEstilo e,const TxtLinha *l,float y){
  int corpo=0;txt_estilo_medidas(e,&corpo,NULL);
  return y+(gd_caixa(e)-(float)l->h)*.5f-(corpo<=16?0.0f:1.0f);
}
/* Texto de um papel com o topo da caixa da prancha em y. Devolve a largura. */
static float gd_tx(TxtEstilo e,const char *s,unsigned cor,float x,float y,float maxw){
  if(!s||!*s||maxw<8)return 0;
  /* Linha branca pintada no desenho: a tinta anda com o foco sem textura nova. */
  TxtLinha l=txt_linha_corta_bruta(e,s,255,255,255,255,maxw);
  txt_desenhar_tom(l,x,gd_tx_y(e,&l,y),GFX_TOK_RGB(cor),GFX_TOK_A(cor));
  return (float)l.w;
}
static float gd_larg(TxtEstilo e,const char *s){
  if(!s||!*s)return 0;
  TxtLinha l=txt_linha_bruta(e,s,255,255,255,255);return (float)l.w;
}
/* Largura de um rotulo que passa de 500 a 700 no foco, no meio do caminho. */
static float gd_larg_f(const char *s,float f){
  if(f<=0)return gd_larg(GD_BODYL,s);
  float b=gd_larg(GD_BODYL_SEL,s);
  return f>=1?b:anim_mistura(gd_larg(GD_BODYL,s),b,f);
}
/* Titulo que cresce do papel e0 ao e1: uma linha so, escalada; o peso troca no
 * meio e a largura desenhada continua a mesma dos dois lados da troca. Quando so
 * o papel maior corta (a celula perde o foco e a janela anda), vai o titulo
 * inteiro nos dois, o maior encolhido ate caber: esticar o cortado ate a largura
 * media deforma a letra. */
static float gd_tx_cresce(TxtEstilo e0,TxtEstilo e1,float f,const char *s,unsigned cor,float x,float y,float maxw){
  if(f<=0||f>=1)return gd_tx(f>=1?e1:e0,s,cor,x,y,maxw);
  if(!s||!*s||maxw<8)return 0;
  int inteiro=gd_larg(e0,s)<=maxw&&gd_larg(e1,s)>maxw;
  TxtLinha a=txt_linha_corta_bruta(e0,s,255,255,255,255,maxw);
  TxtLinha b=inteiro?txt_linha_bruta(e1,s,255,255,255,255):txt_linha_corta_bruta(e1,s,255,255,255,255,maxw);
  float k=inteiro&&b.w>0?maxw/(float)b.w:1;
  float w=anim_mistura(a.w,(float)b.w*k,f),h=anim_mistura(a.h,(float)b.h*k,f);
  float ty=anim_mistura(gd_tx_y(e0,&a,0),gd_tx_y(e1,&b,0),f);
  txt_desenhar_rect(f>.5f?b:a,(GfxRect){x,y+ty,w,h},GFX_TOK_RGB(cor),GFX_TOK_A(cor));
  return w;
}
static void gd_icone(const char *nome,float x,float y,float lado,unsigned cor){
  gfx_icone((GfxRect){x,y,lado,lado},nome,GFX_TOK_RGB(cor),GFX_TOK_A(cor));
}
/* Superficie de vidro (densidade da ilha ou do modal) ou solida, mesma forma. */
static void gd_material(GfxRect r,float raioPx,float dens,float a){
  if(r.w<=0||r.h<=0||a<=.002f)return;
  if(ajustes_vidro()){
    /* Vidro primeiro (desfoca o fundo real) e o corpo da prancha por cima:
     * $glass-island na dock, $glass-modal nas folhas. */
    int modal=dens>=GFX_VIDRO_DENS_MODAL;
    /* Vidro chapado (sem desfoque): o texto da dock passaria nitido pela
     * folha. Um veu escuro so sob a folha faz o papel do blur 32 da prancha. */
    if(modal&&!gfx_vidro_fosco_efetivo())gd_cor(r,raioPx,NV_C_FLOW00_HERO_SCRIM_90,a);
    gfx_vidro_material(r,raioPx/r.h,dens,a);
    gd_cor(r,raioPx,modal?NV_C_GLASS_MODAL:NV_C_GLASS_ISLAND,a);
  }else gd_cor(r,raioPx,NV_C_GLASS_SOLID,a);
}
/* Dock e folhas da ilha: degrade vertical da prancha sobre o desfoque, sem
 * traco. Dock 85% -> 95%, folha 95% -> 97%. Solido: a mesma forma chapada. */
static void gd_painel_cor(GfxRect r,float raioPx,int folha,float a){
  float pos[2]={0,1};
  unsigned cor[2]={GD_COM_ALFA(folha?NV_C_HOME21_C_1B2029:NV_C_HOME21_C_171B23,(folha?242:217)*a),
                   GD_COM_ALFA(NV_C_HOME21_C_0B0D10,(folha?247:242)*a)};
  gfx_degrade(r,raioPx,0,2,pos,cor);
}
static void gd_painel(GfxRect r,float raioPx,int folha,float a){
  if(r.w<=0||r.h<=0||a<=.002f)return;
  if(!ajustes_vidro()){gd_cor(r,raioPx,NV_C_GLASS_SOLID,a);return;}
  if(folha&&!gfx_vidro_fosco_efetivo())gd_cor(r,raioPx,NV_C_FLOW00_HERO_SCRIM_90,a);
  {int aro=gfx_vidro_sem_aro;gfx_vidro_sem_aro=1;
   gfx_vidro_material(r,raioPx/r.h,folha?GFX_VIDRO_DENS_MODAL:GFX_VIDRO_DENS,a);
   gfx_vidro_sem_aro=aro;}
  gd_painel_cor(r,raioPx,folha,a);
}
static void gd_sombra(GfxRect r,float raioPx,float a){
  gfx_sombra_sob((GfxRect){r.x-16,r.y-4,r.w+32,r.h+30},1,0,.5f,0,0,0,GFX_TOK_A(NV_C_FLOW00_SHADOW)*a,r,raioPx,a);
}
static unsigned gd_tinta_foco(void){unsigned t=(unsigned)ajustes_tinta_foco()&255u;return (t<<24)|(t<<16)|(t<<8)|255u;}

/* Superficie de foco clara da prancha (G-01..03, G-05, G-08, G-12..14):
 * contraste > 17:1 em escala de cinza com tinta escura, sem duplicar anel
 * decorativo; contorno acessivel entra apenas quando explicitamente ligado. */
static void gd_papel_foco(GfxRect r,float raioPx,float a){
  if(r.w<=0||r.h<=0||a<=.002f)return;
  gd_sombra(r,raioPx,a*.65f);
  gd_cor(r,raioPx,GD_PAPEL_COR,a);
  if(ajustes_vidro_contorno()&&r.h>0)
    gfx_anel(r,raioPx/r.h,(float)NV_BORDER_FLOW00_FIELD,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),GFX_TOK_A(NV_C_TEXT_PRIMARY)*a);
}
