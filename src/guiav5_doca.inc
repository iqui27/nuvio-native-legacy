/* Fluxo 05 · Lote 1 · Guia em dock (atlas JVCsq, secao G, contrato q6pa3s;
 * DESIGN.md, «TV ao Vivo e Esportes»). Incluido por guiav5ui.c.
 *
 * O video fica sempre em cena: a previa ocupa a tela inteira e o Guia e uma
 * dock de vidro flutuante com a base em y 1032. `t` (so na Grade) e a linha
 * «Altura do guia» de Opcoes alternam a dock baixa (topo 451) e a alta (topo
 * 147) em 500 ms com B(p) = cubic-bezier(.2,.8,.2,1); invertida no meio, o
 * progresso fica onde esta e so o sentido muda (T4). As folhas e o Ir para
 * canal sao a capsula do relogio crescida: topo y 31, borda direita x 1872,
 * 320 ms expo para abrir e 180 ms ease-in para recolher (T5/T10). Reduzido:
 * a geometria assenta no quadro e so o conteudo entra em 120 ms.
 *
 * Material: Vidro = gfx_vidro_material na densidade da ilha ($glass-island)
 * ou do modal ($glass-modal); Solido = a mesma geometria em $glass-solid. */

/* Alvos de ponteiro das linhas: faixas proprias, longe dos IDs de controle
 * (1100..5199). A Grade chega a G5_CAP canais, entao 1500+i colidia com
 * canais de Cartoes (200000), tiles (300000), a faixa da dock (1710/1711),
 * o vazio (1700..1799)... */
#define GD_ID_LINHA 100000
#define GD_ID_CARTAO 200000
#define GD_ID_TILE 300000
#define GD_ID_FILTRO 400000
#define GD_ID_TODAS (GD_ID_FILTRO+GV_NCAT+3)
#define GD_ID_CATEGORIA 500000
#define GD_COL_CATEGORIAS 5
#define GD_LIN_CATEGORIAS 10
#define GD_TOPO_BAIXA 451.0f
#define GD_TOPO_FAIXA 456.0f
#define GD_TOPO_ALTA 147.0f
#define GD_TOPO_CARTOES 574.0f
#define GD_FUNDO 1032.0f
#define GD_PAD 28.0f
#define GD_COL 300.0f            /* coluna de canais */
#define GD_COL_VAO 10.0f
#define GD_JANELA 180            /* minutos visiveis na regua */
#define GD_LIN_VAO 17.0f         /* 8 + divisor 1 + 8 */
#define GD_LADO_W 360.0f
#define GD_LADO_DX 376.0f        /* dock depois da biblioteca lateral */
#define GD_ILHA_Y 31.0f
/* A ilha ancora na borda direita REAL do layout: x1872 na TV, a tela toda em
 * retrato (layout movel de 1080 de largura). GD_DX desloca as medidas da
 * prancha, que sao da TV. */
#define GD_ILHA_R (NV_TELA_W-48.0f)
#define GD_DX (GD_ILHA_R-1872.0f)
#define GD_FOLHA_W fminf(640.0f,NV_TELA_W-96.0f)
#define GD_FOLHA_X (GD_ILHA_R-GD_FOLHA_W)
#define GD_CAPS_R GD_ILHA_R               /* capsula do relogio D21 (lib inTkf): x1872, y31, h64 */
#define GD_CAPS_Y 31.0f
#define GD_CAPS_H 64.0f
#define GD_REL_PAD 22.0f                  /* Wgw4Y: hora numa vaga de 64, fio, avatar de 36, gaps de 14 */
#define GD_REL_HORA 64.0f
#define GD_REL_GAP 14.0f
#define GD_REL_AV 36.0f
#define GD_REL_W (GD_REL_HORA+GD_REL_GAP+1+GD_REL_GAP+GD_REL_AV)
#define GD_IRCANAL_W 540.0f
#define GD_IRCANAL_H 80.0f
#define GD_T4_MS 500.0f
#define GD_T5_ABRE_MS 320.0f
#define GD_T5_FECHA_MS 180.0f
#define GD_REDUZ_MS 120.0f
#define GD_IRCANAL_MS 2000u

#define GD_HERO txt_papel(NV_TXT_HERO_SIZE,NV_TXT_HERO_WEIGHT)
#define GD_DISPLAY txt_papel(NV_TXT_DISPLAY_SIZE,NV_TXT_DISPLAY_WEIGHT)
/* Folhas do lote 6 (D-04/D-08): os papeis na Inter de texto, a $font-ui da
 * prancha, so enquanto a folha desenha; o resto do Guia segue como esta. */
static int gd_texto_inter;
#define GD_PAPEL(c,p) (gd_texto_inter?txt_papel_vod(c,p):txt_papel(c,p))
#define GD_TITLE GD_PAPEL(NV_TXT_TITLE_SIZE,NV_TXT_TITLE_WEIGHT)
#define GD_BODYL GD_PAPEL(NV_TXT_BODY_L_SIZE,NV_TXT_BODY_L_WEIGHT)
#define GD_BODY GD_PAPEL(NV_TXT_BODY_SIZE,NV_TXT_BODY_WEIGHT)
#define GD_CAP GD_PAPEL(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT)
#define GD_MIN txt_papel(NV_TXT_MIN_SIZE,NV_TXT_MIN_WEIGHT)
/* Caixa de linha de cada papel na prancha (Inter, line-height do Pencil). */
static float gd_caixa(TxtEstilo e){
  if(e==GD_HERO)return 63;if(e==GD_DISPLAY)return 48;if(e==GD_TITLE)return 34;
  if(e==GD_BODYL)return 27;if(e==GD_BODY)return 25;if(e==GD_MIN)return 17;return 19;
}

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
/* Texto de um papel com o topo da caixa da prancha em y. Devolve a largura. */
static float gd_tx(TxtEstilo e,const char *s,unsigned cor,float x,float y,float maxw){
  if(!s||!*s||maxw<8)return 0;
  TxtLinha l=txt_linha_corta_bruta(e,s,GFX_TOK_BYTES(cor),255,maxw);
  txt_desenhar_alpha(l,x,y+(gd_caixa(e)-(float)l.h)*.5f,GFX_TOK_A(cor));
  return (float)l.w;
}
static float gd_larg(TxtEstilo e,const char *s){
  if(!s||!*s)return 0;
  TxtLinha l=txt_linha_bruta(e,s,255,255,255,255);return (float)l.w;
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
  gd_cor(r,raioPx,NV_C_GLASS_FG,a);
  if(ajustes_vidro_contorno()&&r.h>0)
    gfx_anel(r,raioPx/r.h,(float)NV_BORDER_FLOW00_FIELD,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),GFX_TOK_A(NV_C_TEXT_PRIMARY)*a);
}

/* Pilula de acao (Buscar, Opcoes, chips das folhas): repouso $glass-key,
 * foco no acento com a tinta de contraste (DESIGN.md, Material e foco). */
/* Padding lateral: 24 nas folhas, 16 na dock (prancha G-01). */
static float gd_pad_pilula=24.0f;
/* Faixa visivel de uma folha que rola: o alvo do ponteiro so vale na parte
 * desenhada; o registro do D-pad fica inteiro, para a rolagem revelar a linha. */
static float gd_vis_y0=-1e9f,gd_vis_y1=1e9f;
static void gd_alvo(int id,float x,float y,float w,float h){
  float a=fmaxf(y,gd_vis_y0),b=fminf(y+h,gd_vis_y1);
  if(b>a)ponteiro_alvo(x,a,w,b-a,point_focus,point_activate,id,0);
  gv_registra(id,x,y,w,h);
}
static float gd_pilula_w(const char *icone,const char *txt,float h){
  float pad=h>=56?gd_pad_pilula:16.0f;
  return (icone?pad+20+8:pad)+gd_larg(GD_BODYL,txt)+pad;
}
static void gd_pilula_caixa(int id,const char *icone,const char *txt,float x,float y,float w,float h,int sel,int centrar){
  int f=id>=0&&gv_btn_foc(id);
  TxtEstilo et=f&&gd_texto_inter?txt_papel_vod(NV_TXT_BODY_L_SIZE,NV_TXT_TITLE_WEIGHT):GD_BODYL;
  float pad=h>=56?gd_pad_pilula:16.0f;
  GfxRect r={x,y,w,h};
  if(f)plrui_pilula_foco(gv_foco_folha(r),1);
  else if(sel)gd_cor(r,h*.5f,ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,1);
  else gd_cor(r,h*.5f,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP,1);
  unsigned ink=f?gd_tinta_foco():NV_C_EO_TEXT;
  float tw=gd_larg(et,txt);
  float cw=(icone?28.0f:0.0f)+tw;
  float tx=centrar&&cw<w-2*pad?x+(w-cw)*.5f:x+pad;
  if(icone){gd_icone(icone,tx,y+(h-20)*.5f,20,ink);tx+=28;}
  gd_tx(et,txt,ink,tx,y+(h-27)*.5f+(27-gd_caixa(et))*.5f,w-(tx-x)-pad+4);
  if(id>=0)gd_alvo(id,x,y,w,h);
}
static float gd_pilula(int id,const char *icone,const char *txt,float x,float y,float h,int sel){
  int f=id>=0&&gv_btn_foc(id);
  /* i6mpH3 em foco: $txt-body-l-selected-weight (700, ainda sem NV_*; o
   * $txt-title-weight tem o mesmo peso). So nas folhas do lote 6. */
  TxtEstilo et=f&&gd_texto_inter?txt_papel_vod(NV_TXT_BODY_L_SIZE,NV_TXT_TITLE_WEIGHT):GD_BODYL;
  float pad=h>=56?gd_pad_pilula:16.0f;
  float w=(icone?pad+20+8:pad)+gd_larg(et,txt)+pad;
  gd_pilula_caixa(id,icone,txt,x,y,w,h,sel,0);
  return w;
}
/* Linha de folha 584 x 64 (ou 43 sem apoio): icone 24, rotulo Body L, apoio
 * Caption $glass-fg-66 e estado a direita em Caption $glass-fg-88. */
/* Estado gd_seta: a linha abre outra tela e mostra o chevron (spec jI4gr). */
static const char gd_seta[]="";
static void gd_linha(int id,const char *icone,const char *rot,const char *apoio,const char *estado,float x,float y,float w){
  float h=apoio&&apoio[0]?64.0f:43.0f;
  GfxRect r={x,y,w,h};
  int f=id&&gv_btn_foc(id);
  if(f)gd_papel_foco(gv_foco_folha(r),NV_R_TILE,1);
  unsigned ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG;
  unsigned sub_ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_66;
  unsigned st_ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_88;
  if(icone)gd_icone(icone,x+20,y+(h-24)*.5f,24,ink);
  float ew=estado==gd_seta?46.0f:estado&&estado[0]?gd_larg(GD_CAP,estado)+28:0;
  float tw=w-60-20-ew;
  if(h>50){gd_tx(GD_BODYL,rot,ink,x+60,y+8,tw);gd_tx(GD_CAP,apoio,sub_ink,x+60,y+37,tw);}
  else gd_tx(GD_BODYL,rot,ink,x+60,y+8,tw);
  if(estado==gd_seta)gd_icone("aj_chevron-right",x+w-20-18,y+(h-18)*.5f,18,st_ink);
  else if(ew>0)gd_tx(GD_CAP,estado,st_ink,x+w-20-(ew-28),y+(h-19)*.5f,ew);
  if(id)gd_alvo(id,x,y,w,h);
}
static void gd_grupo(const char *t,float x,float y){gd_tx(GD_CAP,t,NV_C_GLASS_FG_66,x,y,560);}

/* --- relogio e avatar: a mesma linha na capsula, nas folhas e no Ir para canal --- */
/* Relogio D21 (lib Wgw4Y, «21/500»): da borda direita `dir` para a esquerda,
 * avatar de 36 a 22 da borda, fio 1 x 20 e a hora em Body/500 centrada numa vaga de 64,
 * centrados na linha da capsula (y 63). */
#define GD_REL_YC (GD_CAPS_Y+GD_CAPS_H*.5f)
#define GD_HORA txt_papel_vod(NV_TXT_BODY_SIZE,NV_TXT_BODY_L_WEIGHT)
static void gd_relogio(float dir,float a){
  time_t now=time(NULL);char hh[16];hora_tela_t(hh,sizeof hh,now);
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  float ax=dir-GD_REL_PAD-GD_REL_AV,fx=ax-GD_REL_GAP-1,hx=fx-GD_REL_GAP-GD_REL_HORA;
  {float w=gd_larg(GD_HORA,hh);gd_tx(GD_HORA,hh,NV_C_GLASS_FG,hx+fmaxf(0,GD_REL_HORA-w)*.5f,GD_REL_YC-gd_caixa(GD_HORA)*.5f,fmaxf(GD_REL_HORA,w)+4);}
  gd_cor((GfxRect){fx,GD_REL_YC-10,1,20},0,NV_C_GLASS_DIVIDER,1);
  menu_avatar_d21(ax,GD_REL_YC-GD_REL_AV*.5f,GD_REL_AV,og*a);
  gfx_opacidade_grupo=og;
}
/* Capsula de repouso (lib RPskZ/inTkf): com «Prévia ao vivo · » quando o
 * video toca (previa: sim), so relogio e avatar no VOD e sem video. */
static int gd_vivo_fixture;
static int gd_status_vivo(void){return gv_is(screen)&&!gv_sports()&&gv_total_n>0&&(guia_preview_no_ar()||gd_vivo_fixture);}
#define GD_CAP16 txt_papel_vod(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT)
static float gd_vivo_w(void){return 8+8+gd_larg(GD_CAP16,i18n("Prévia ao vivo"))+12+gd_larg(GD_CAP16,"·")+12;}
/* VM16 (OJeZm): o segmento «• Prévia ao vivo ·» entra e sai pela esquerda,
 * borda direita travada em x1872. Largura em 200 ms (.22,1,.36,1), a partir
 * da largura atual quando o sentido inverte; o segmento em 120 ms ease-out;
 * o ponto pulsa 0,65 <-> 1,0 em 2,4 s. Reduzido: largura no quadro, ponto fixo. */
#define GD_CAPS_MS 200.0f
#define GD_CAPS_SEG_MS 120.0f
#define GD_CAPS_PULSO_MS 2400.0f
static struct{int alvo,ok;Uint32 t0,pulso0;float p0,a0;}gd_caps;
static double gd_caps_t(Uint32 agora,double ms){return f05_sat((double)(agora-gd_caps.t0)/ms);}
static float gd_caps_p_em(Uint32 agora){
  if(gv_reduzir_movimento())return (float)gd_caps.alvo;
  return (float)f05_mix(gd_caps.p0,(double)gd_caps.alvo,f05_bez_y(gd_caps_t(agora,GD_CAPS_MS),0.22,1.0,0.36,1.0));
}
static float gd_caps_a_em(Uint32 agora){
  if(gv_reduzir_movimento())return (float)gd_caps.alvo;
  return (float)f05_mix(gd_caps.a0,(double)gd_caps.alvo,f05_bez_y(gd_caps_t(agora,GD_CAPS_SEG_MS),0.0,0.0,0.58,1.0));
}
/* Progresso da largura (0 so relogio, 1 com o segmento); troca de alvo
 * retoma da pose atual, sem salto. */
static float gd_caps_p(void){
  Uint32 agora=SDL_GetTicks();int alvo=gd_status_vivo();
  if(!gd_caps.ok){gd_caps.ok=1;gd_caps.alvo=alvo;gd_caps.p0=gd_caps.a0=(float)alvo;gd_caps.t0=gd_caps.pulso0=agora;}
  else if(alvo!=gd_caps.alvo){
    gd_caps.p0=gd_caps_p_em(agora);gd_caps.a0=gd_caps_a_em(agora);
    gd_caps.alvo=alvo;gd_caps.t0=agora;if(alvo)gd_caps.pulso0=agora;
  }
  return gd_caps_p_em(agora);
}
static float gd_caps_pulso(void){
  if(gv_reduzir_movimento())return 1;
  return .825f+.175f*cosf(6.2831853f*(float)(SDL_GetTicks()-gd_caps.pulso0)/GD_CAPS_PULSO_MS);
}
static GfxRect gd_capsula(void){
  float w=GD_REL_PAD+GD_REL_W+GD_REL_PAD+gd_vivo_w()*gd_caps_p();
  return (GfxRect){GD_CAPS_R-w,GD_CAPS_Y,w,GD_CAPS_H};
}
static int gd_ilha_aberta(void);
static void gd_capsula_desenhar(void){
  /* Uma so capsula visivel: com aviso ou atividade na ilha global (que pinta
   * no mesmo canto) a de repouso sai, senao o aviso passava por cima do
   * relogio (dono, 17/12/2026). */
  if(gd_ilha_aberta()||ilha_ocupada())return;
  GfxRect r=gd_capsula();float raio=r.h*.5f;
  /* Sombra (0, 6, 18) e superficie D21 do player (plrilha), com o contorno $stroke-soft. */
  gfx_sombra_sob((GfxRect){r.x-12,r.y-2,r.w+24,r.h+24},1,0,.5f,GFX_TOK_RGB(NV_C_FLOW00_SHADOW),.42f,r,raio,1);
  {int s=gfx_vidro_sem_aro;gfx_vidro_sem_aro=1;plrui_material_s(r,raio,0,1,1);gfx_vidro_sem_aro=s;}
  gfx_anel(r,.5f,1,GFX_TOK_RGB(NV_C_STROKE_SOFT),GFX_TOK_A(NV_C_STROKE_SOFT));
  float seg=gd_caps_a_em(SDL_GetTicks());
  if(seg>.002f){
    /* O segmento fica na pose final (a partir do relogio) e a borda esquerda
     * da capsula o recorta enquanto ela cresce. */
    float x=GD_CAPS_R-(GD_REL_PAD+GD_REL_W+GD_REL_PAD+gd_vivo_w())+GD_REL_PAD,cy=GD_REL_YC,ch=gd_caixa(GD_CAP16);
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*seg;
    GfxRecorteAnt clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);
    gd_cor((GfxRect){x,cy-4,8,8},4,NV_C_STATUS_RED,gd_caps_pulso());x+=16;
    x+=gd_tx(GD_CAP16,i18n("Prévia ao vivo"),NV_C_GLASS_FG_88,x,cy-ch*.5f,200)+12;
    gd_tx(GD_CAP16,"·",NV_C_GLASS_FG_45,x,cy-ch*.5f,20);
    gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
  }
  gd_relogio(r.x+r.w,1);
}

/* --- fundo: o video em tela cheia e o veu que da leitura ao herói ----------- */
/* Harness: a arte declarada no lugar do plano de video (o host nao decodifica). */
static GLuint gd_video_fixture;static float gd_video_fixture_asp=16.0f/9.0f;
static void gd_video(void){
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  int vivo=guia_preview_no_ar();
  player_mini_guia_preencher(1);
  if(player_mini_no_guia_ativo())player_mini_no_guia(tela.x,tela.y,tela.w,tela.h);
#ifdef NV_WEBOS
  if(vivo&&gv_total_n&&gfx_furo_veu_guia(GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95)))return;
  g5_fundo();
#endif
  if(vivo)gfx_furo_raio(tela,0);
  else if(gd_video_fixture&&gv_total_n)gfx_arte_cover(tela,gd_video_fixture,gd_video_fixture_asp,0,0,1);
  else gd_cor(tela,0,NV_C_GLASS_BG,1);
  if(!gv_total_n)return;
  /* $flow00-hero-scrim: escuro embaixo e a esquerda, o video livre no alto direito. */
  gfx_veu_css(tela,0,0,1.0f,GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95));
  gfx_veu_css(tela,2,0,.76f,1.0f);
}

/* --- cabecalho: Guia TV + abas + capsula ----------------------------------- */
/* Recuo extra das duas pontas: o VOD (Fluxo 05 V-01) alinha a navegacao na
 * margem 64 da prancha; a Grade fica na 56. */
static float gd_cab_m;
/* gd_cab_fundo declarado em guiav5ui.c: navegacao atras de modal/folha, sem alvos nem capsula. */
/* A capsula anda o que falta da margem 48 da ilha ate a margem do VOD. */
#define GD_CAB_DIR (gd_cab_m>0?gd_cab_m+56.0f-(NV_TELA_W-GD_ILHA_R):0.0f)
/* VM1/Cabecalho: superficie do indicador usa mola de 1a ordem k=25/s
 * (f05_mola1_passo), atualizada no maximo uma vez por quadro; Reduzido vai
 * direto ao destino. Em repouso destaca a pagina ativa; no topo destaca o
 * candidato sem acionar a pagina nem duplicar chip/anel. */
static struct{double x,w;int ok;Uint32 ms;unsigned quadro;}gd_aba;
static GfxRect gd_aba_passo(GfxRect alvo){
  if(gd_cab_fundo||sem_foco||gd_sem_ponteiro){
    return gd_aba.ok?(GfxRect){(float)gd_aba.x,alvo.y,(float)gd_aba.w,alvo.h}:alvo;
  }
  Uint32 ms=SDL_GetTicks();
  int mesmo_quadro=g5_quadro_seq>0&&gd_aba.quadro==g5_quadro_seq;
  if(!gd_aba.ok||gv_reduzir_movimento()){
    gd_aba.ok=1;gd_aba.x=(double)alvo.x;gd_aba.w=(double)alvo.w;
    gd_aba.ms=ms;gd_aba.quadro=g5_quadro_seq;
  }else if(!mesmo_quadro){
    double dt_s=gd_aba.ms&&ms>gd_aba.ms?fmin((double)(ms-gd_aba.ms)/1000.0,0.05):(double)gv_dt;
    gd_aba.ms=ms;gd_aba.quadro=g5_quadro_seq;
    if(dt_s>0.0){
      gd_aba.x=f05_mola1_passo(gd_aba.x,(double)alvo.x,dt_s,F05_K_FOCO);
      gd_aba.w=f05_mola1_passo(gd_aba.w,(double)alvo.w,dt_s,F05_K_FOCO);
    }
  }
  return (GfxRect){(float)gd_aba.x,alvo.y,(float)gd_aba.w,alvo.h};
}
static int gd_cab_pagina_ativa(void){
  int g=gv_is(screen);
  if(!g)return (!strncmp(screen,"vod-",4)||(!strcmp(screen,"parental-canal-bloqueado")&&locked_item.kind!=G5_LIVE)||(!strcmp(screen,"parental-pin")&&!strncmp(previous,"vod-",4)))?3:-1;
  return gv_sports()?2:!strcmp(gv_pagina,"cartoes")?1:0;
}
static int gd_cab_candidato(void){
  if(gd_cab_fundo||sem_foco)return -1;
  if(gv_is(screen)){
    if(gv_overlay()||gv_side_open||gv_zone!=5)return -1;
    return (focus>=1100&&focus<=1103)?focus-1100:-1;
  }
  return (nav>=0&&nav<=3)?nav:-1;
}
static void gd_cabecalho(void){
  int g=gv_is(screen);
  gd_tx(GD_TITLE,i18n("Guia de TV"),NV_C_EO_TEXT,56+gd_cab_m,47,180);
  const char *nomes[]={"Grade","Cartões","Esportes","Filmes e séries (guia)"};
  const char *icones[]={"aj_layout-grid","aj_layout-dashboard","aj_activity","aj_film"};
  int ativa=gd_cab_pagina_ativa();
  int candidato=gd_cab_candidato();
  float x=56+gd_cab_m+gd_larg(GD_TITLE,i18n("Guia de TV"))+18;
  /* Tela estreita (retrato): as abas sem foco nem selecao ficam so no icone
   * para nao invadir a capsula do relogio. Na TV a fileira inteira cabe. */
  float total=x;for(int i=0;i<4;i++)total+=46+gd_larg(GD_BODYL,gd_ctx(nomes[i]))+16+18;
  int compacta=total>gd_capsula().x-GD_CAB_DIR-16;
  GfxRect abas[4];
  {float ax=x;for(int i=0;i<4;i++){
     int on=i==ativa,f=i==candidato;
     float w=compacta&&!on&&!f?52.0f:46+gd_larg(GD_BODYL,gd_ctx(nomes[i]))+16;
     abas[i]=(GfxRect){ax,39,w,51};ax+=w+18;}}
  int alvo_idx=candidato>=0?candidato:ativa;
  if(alvo_idx>=0){
    GfxRect s=gd_aba_passo(abas[alvo_idx]);
    if(candidato>=0){
      plrui_pilula_foco(s,1);
      /* Distincao discreta da pagina ativa enquanto outro candidato esta focado,
       * sem duplicar pilula ou anel. */
      if(ativa>=0&&ativa!=candidato){
        GfxRect a=abas[ativa];
        gd_cor((GfxRect){a.x+16,a.y+a.h-3,fmaxf(12,a.w-32),2},1,NV_C_GLASS_FG_45,1);
      }
    }else{
      if(ajustes_vidro())gd_cor(s,25.5f,NV_C_GLASS_ROW_FOCUS,1);
      else if(gd_cab_m>0)gd_cor(s,25.5f,NV_C_SOLID_ROW_FOCUS,1);
      else gd_cor(s,25.5f,NV_C_SOLID_SEG_ON,1);
    }
  }else gd_aba.ok=0;
  int pode_alvo=!gd_cab_fundo&&!sem_foco&&!gd_sem_ponteiro&&!(g&&gv_overlay());
  for(int i=0;i<4;i++){
    const char *t=gd_ctx(nomes[i]);
    int on=i==ativa,f=i==candidato;
    int so_icone=compacta&&!on&&!f;
    GfxRect r=abas[i];float w=r.w;
    unsigned ink=f?gd_tinta_foco():on?NV_C_EO_TEXT:NV_C_EO_TEXT_MUTED;
    gd_icone(icones[i],x+16,54,20,ink);
    if(!so_icone)gd_tx(GD_BODYL,t,ink,x+46,51,w-56);
    if(pode_alvo){
      ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,1100+i,0);
      gv_registra(1100+i,r.x,r.y,r.w,r.h);
    }
    x+=w+18;
  }
  if(gd_cab_fundo)return;
  if(gd_cab_m>0)gfx_transformar(0,0,1,-GD_CAB_DIR,0);
  gd_capsula_desenhar();
  if(gd_cab_m>0)gfx_sem_transformar();
}

/* --- estado da dock ------------------------------------------------------- */
static float gd_doca_p;          /* T4: 0 baixa, 1 alta */
static int gd_doca_alta;         /* escolha do usuario (t / Opcoes) */
static float gd_doca_fade=1;     /* compatibilidade: doca fica 1.0 no reduzido */
static F05Rampa gd_doca_rampa={0.0,F05_DUR_MORF_MS,0};
static F05Trecho gd_heroi_red_tr={1.0,1.0,F05_DUR_REDUZIDO_MS,F05_DUR_REDUZIDO_MS};
static float gd_lado_alfa,gd_lado_dx;
static float gd_lado_red_t;
/* VM6 A698H: a folha Opcoes encobre apenas a dock. */
static struct {
  float alfa, tempo;
  int ocultar, reduzido, linha_alta;
} gd_doca_opcoes={.alfa=1,.tempo=1};

static int gd_doca_opcoes_oculta(void){
  if(!layout_tv_ativo()||!strncmp(gv_pagina,"esportes-",9))return 0;
  /* D-04/D-08: a dock e o mudo saem com a folha do editor remoto (nota 8). */
  if(!strcmp(screen,"opcoes")||!strcmp(screen,"edremoto-tv"))return 1;
  for(int i=0;i<gv_npilha;i++)if(!strcmp(gv_pilha[i].nome,"opcoes"))return 1;
  return 0;
}
static int gd_doca_folha_t5_esconde(const char *s){
  return !strcmp(s,"busca-tv")||!strcmp(s,"canal-opcoes")||!strcmp(s,"vincular-epg")
    ||!strcmp(s,"epg-saude");
}
static int gd_doca_t5_oculta_visual(void){
  if(!layout_tv_ativo()||!strncmp(gv_pagina,"esportes-",9))return 0;
  if(gd_doca_folha_t5_esconde(screen))return 1;
  for(int i=0;i<gv_npilha;i++)if(gd_doca_folha_t5_esconde(gv_pilha[i].nome))return 1;
  return 0;
}

static float gd_doca_opcoes_curva(float t,int ocultar,int reduzido){
  if(t>=1)return ocultar?0:1;
  if(reduzido)return ocultar?1-t:t;
  if(ocultar)return 1-gv_bezier_eval(t,.4f,0,1,1);
  return 1-exp2f(-10*t);
}

static void gd_doca_opcoes_passo(float dt){
  int ocultar=gd_doca_opcoes_oculta(),reduzido=gv_reduzir_movimento();
  if(ocultar&&!gd_doca_opcoes.ocultar&&gd_doca_opcoes.alfa>=1)
    gd_doca_opcoes.linha_alta=gv_zone==0||gv_zone==7||gv_side_open;
  if(ocultar!=gd_doca_opcoes.ocultar||reduzido!=gd_doca_opcoes.reduzido){
    /* As curvas têm sentidos distintos. Retoma o tempo na mesma pose. */
    float visivel=gd_doca_opcoes.alfa;
    if(visivel==0||visivel==1)gd_doca_opcoes.tempo=ocultar?1-visivel:visivel;
    else{
      float inicio=0,fim=1;
      for(int i=0;i<18;i++){
        float meio=(inicio+fim)*.5f;
        float alfa=gd_doca_opcoes_curva(meio,ocultar,reduzido);
        if(ocultar?alfa>visivel:alfa<visivel)inicio=meio;
        else fim=meio;
      }
      gd_doca_opcoes.tempo=(inicio+fim)*.5f;
    }
    gd_doca_opcoes.ocultar=ocultar;
    gd_doca_opcoes.reduzido=reduzido;
  }
  float duracao=reduzido?GD_REDUZ_MS:ocultar?180.0f:320.0f;
  gd_doca_opcoes.tempo=fminf(1,gd_doca_opcoes.tempo+dt*1000/duracao);
  gd_doca_opcoes.alfa=gd_doca_opcoes_curva(gd_doca_opcoes.tempo,ocultar,reduzido);
}

static int gd_doca_opcoes_movendo(void){
  return gd_doca_opcoes.ocultar||gd_doca_opcoes.alfa<1;
}

static int gd_doca_opcoes_sem_input(void){
  return gd_doca_opcoes.ocultar||gd_doca_opcoes.alfa<.5f;
}

static int gd_faixa_i;           /* zona 7: botao focado da faixa */
static int gd_doca_alvo(void){return gd_doca_alta||gv_side_open;}
static void gd_doca_passo(float dt){
  int alvo=gd_doca_alvo();
  int red=gv_reduzir_movimento();
  gd_doca_rampa.p=f05_sat((double)gd_doca_p);
  gd_doca_rampa.dur_ms=F05_DUR_MORF_MS;
  f05_rampa_alvo(&gd_doca_rampa,alvo);
  gd_doca_fade=1.0f;
  if(red){
    double heroi_alvo=alvo?0.0:1.0;
    if(gd_doca_p!=(float)alvo||fabs(gd_heroi_red_tr.alvo-heroi_alvo)>1e-6){
      double cur_a=f05_trecho_valor_linear(&gd_heroi_red_tr);
      gd_doca_p=(float)alvo;
      gd_doca_rampa.p=(double)alvo;
      f05_trecho_iniciar(&gd_heroi_red_tr,cur_a,heroi_alvo,F05_DUR_REDUZIDO_MS);
    }
    f05_trecho_avancar(&gd_heroi_red_tr,(double)dt*1000.0,0);
    return;
  }
  f05_rampa_avancar(&gd_doca_rampa,(double)dt*1000.0,0);
  gd_doca_p=(float)gd_doca_rampa.p;
  {double ha=f05_t4_heroi_alfa(f05_rampa_B(&gd_doca_rampa));
   f05_trecho_iniciar(&gd_heroi_red_tr,ha,ha,0.0);}
}
static float gd_heroi_alfa(void){
  if(gv_cartoes())return 1.0f;
  if(gv_reduzir_movimento())return (float)f05_trecho_valor_linear(&gd_heroi_red_tr);
  return (float)f05_t4_heroi_alfa(f05_B((double)gd_doca_p));
}
/* Faixa dentro da dock: 2 = erro de fonte (grade salva), 1 = Smart Pin. */
static int gv_fonte_falha(GuiaFonteSaude *f);
static GVCh *gd_canal_heroi(void);
/* Smart Pin: o primeiro canal da janela que voce abre sempre e nao fixou. */
static GVCh *gd_sugerido(void){
  for(int i=0;i<gv_n;i++)if(guia_sugerir_fixar(gv_ch[i].id))return &gv_ch[i];
  return NULL;
}
static int gd_faixa(void){
  GuiaFonteSaude f;
  if(gv_cartoes()||gv_sports())return 0;
  if(gv_fonte_falha(&f))return 2;
  return gd_sugerido()?1:0;
}
static int gd_vazio(void){return !gv_total_n&&!gv_sports();}
static float gd_vazio_topo(void){return GD_FUNDO-289.0f;}
static GfxRect gd_doca(void){
  float x=GV_X+GD_LADO_DX*gv_side,w=GV_W-GD_LADO_DX*gv_side;
  float top;
  if(gd_vazio())top=gd_vazio_topo();
  else if(gv_zone==9)top=GD_TOPO_ALTA;
  else if(gv_cartoes())top=GD_TOPO_CARTOES;
  else{
    double b=f05_B((double)gd_doca_p);
    top=gd_faixa()?(float)f05_mix((double)GD_TOPO_FAIXA,(double)GD_TOPO_ALTA,b):(float)f05_t4_dock_y(b);
  }
  return (GfxRect){x,top,w,GD_FUNDO-top};
}
/* Geometria da grade a partir da dock. */
static float gd_lin_y(GfxRect d){return d.y+172.0f+(gd_faixa()?80.0f:0.0f);}
static float gd_col_x(GfxRect d){return d.x+GD_PAD;}
static float gd_grade_x(GfxRect d){return d.x+GD_PAD+GD_COL+GD_COL_VAO;}
static float gd_grade_fim(GfxRect d){return d.x+d.w-GD_PAD;}
static int gd_chevron(void){return gd_doca_p<.5f&&!gv_side_open;}
static float gd_lin_fim(GfxRect d){return d.y+d.h-12.0f-(gd_chevron()?36.0f:0.0f);}
/* A linha da grade em foco fica alta (muXrC) tambem com o foco na faixa da
 * dock, na lateral ou sob folha, como nas pranchas G-04/G-06/G-11/G-12. */
static int gd_linha_alta(void){
  if(gd_doca_opcoes_movendo())return gd_doca_opcoes.linha_alta;
  return gv_zone==0||gv_zone==7||gv_side_open||gv_overlay();
}
static int gd_vis(GfxRect d){
  float av=gd_lin_fim(d)-gd_lin_y(d);
  int n=gd_linha_alta()?1+(int)floorf((av-GV_ROW_H_FOC)/(GV_ROW_H+GD_LIN_VAO))
                       :(int)floorf((av+GD_LIN_VAO)/(GV_ROW_H+GD_LIN_VAO));
  return n<1?1:n;
}
/* G-02 / T4: ao baixar a dock, se a celula focada ficar fora do recorte da
 * dock baixa, recoloca o foco na linha 4 (ultima linha visivel) preservando a
 * mesma coluna temporal (gv_tfoc / gv_tdesl). */
static void gd_doca_ajustar_recorte_baixo(void){
  if(gd_doca_alta||gv_side_open||gv_cartoes()||gv_sports()||gv_zone!=0||gv_match<1)return;
  float top=gd_faixa()?GD_TOPO_FAIXA:GD_TOPO_BAIXA;
  GfxRect db={GV_X,top,GV_W,GD_FUNDO-top};
  float av=(db.y+db.h-12.0f-36.0f)-gd_lin_y(db);
  int vis_b=1+(int)floorf((av-GV_ROW_H_FOC)/(GV_ROW_H+GD_LIN_VAO));
  if(vis_b<1)vis_b=1;
  if(gv_lin>=gv_top+vis_b){
    gv_lin=gv_top+vis_b-1;
    if(gv_lin>=gv_match)gv_lin=gv_match-1;
    if(gv_lin<0)gv_lin=0;
    gv_janela();
  }
}
static void gd_doca_alternar_altura(void){
  gd_doca_alta=!gd_doca_alta;
  if(!gd_doca_alta)gd_doca_ajustar_recorte_baixo();
}

/* --- heroi: o programa em foco sobre o video -------------------------------- */
static GVCh *gd_canal_heroi(void){
  if(gv_cartoes()){
    GVCh *c=gd_cart_lado&&gd_cart_lin>=gv_off&&gd_cart_lin<gv_off+gv_n?&gv_ch[gd_cart_lin-gv_off]:NULL;
    return c?c:gv_hero_channel(gv_n?&gv_ch[0]:NULL);
  }
  GVCh *c=gv_focus();
  return c?c:gv_hero_channel(NULL);
}
static void gd_hora(time_t t,char *d,size_t n){gv_hora(t,d,n);}
static void gd_heroi(float a){
  if(a<=.01f)return;
  GVCh *c=gd_canal_heroi();if(!c)return;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  EpgProg *p=gv_prog(c);time_t now=time(NULL);
  char disp[160],buf[260],hi[16],hf[16];const char *nd=gv_nome_disp(c,disp,sizeof disp);
  /* Capsula do canal com a logo (ZqI3x, recolhida no logo). */
  {GfxRect cap={56,104,76,76};
   gd_material(cap,38,GFX_VIDRO_DENS,.9f);
   if(c->logo[0])guia_logo_desenhar(c->logo,c->nome,(GfxRect){68,116,52,44},52,44,1,1);
   else{char ini[8];gv_iniciais(nd,ini,sizeof ini);gd_tx(GD_TITLE,ini,NV_C_EO_TEXT,cap.x+(cap.w-gd_larg(GD_TITLE,ini))*.5f,cap.y+21,60);}}
  int carregando=!c->np&&guia_canal_epg_estado(c->id)==-1;
  if(!p){
    gd_tx(GD_HERO,i18n(carregando?"Carregando programação…":"Sem programação"),NV_C_EO_TEXT,56,280,850);
    snprintf(buf,sizeof buf,i18n("%s · canal %d"),nd,c->num);
    gd_tx(GD_BODY,buf,NV_C_EO_TEXT_MUTED,56,360,850);
  }else if(p->ini>now||(gv_past()&&p->fim<=now)){
    int futuro=p->ini>now;
    gd_hora(p->ini,hi,sizeof hi);gd_hora(p->fim,hf,sizeof hf);
    snprintf(buf,sizeof buf,i18n(futuro?"A seguir · %s":"Rever · %s"),hi);
    gd_tx(GD_BODYL,buf,NV_C_GLASS_FG_88,56,237,850);
    gd_tx(GD_HERO,p->titulo,NV_C_EO_TEXT,56,280,850);
    if(futuro)snprintf(buf,sizeof buf,i18n("%s – %s · começa em %ld min"),hi,hf,(long)((p->ini-now+59)/60));
    else snprintf(buf,sizeof buf,"%s – %s",hi,hf);
    float w=gd_tx(GD_BODY,buf,NV_C_EO_TEXT_MUTED,56,360,700);
    int mr=marca_resolucao(gv_quali(c->nome));
    if(mr>=0)marca_formato((FormatoMarca)mr,56+w+48,369,16,1,1,1,1);
    int pi=(int)(p-c->p);EpgProg *nx=pi+1<c->np?&c->p[pi+1]:NULL;
    if(nx){gd_hora(nx->ini,hi,sizeof hi);snprintf(buf,sizeof buf,i18n("Depois · %s · %s"),hi,nx->titulo);
      gd_tx(GD_BODYL,buf,NV_C_GLASS_FG_88,56,397,850);}
  }else{
    gd_tx(GD_HERO,p->titulo,NV_C_EO_TEXT,56,280,850);
    GfxRect bar={69,373,209,4};
    gd_cor(bar,2,NV_C_EO_GLASS_STROKE,1);
    gd_cor((GfxRect){bar.x,bar.y,bar.w*gv_progresso(p),4},2,NV_C_EO_TEXT,1);
    snprintf(buf,sizeof buf,i18n("faltam %ld min"),(long)((p->fim-now+59)/60));
    float w=gd_tx(GD_BODY,buf,NV_C_EO_TEXT_MUTED,292,360,300);
    int mr=marca_resolucao(gv_quali(c->nome));
    if(mr>=0)marca_formato((FormatoMarca)mr,292+w+47,369,16,1,1,1,1);
    EpgProg next;
    if(gv_proximo_apos(c->id,p,&next)){gd_hora(next.ini,hi,sizeof hi);
      snprintf(buf,sizeof buf,i18n("A seguir · %s · %s"),hi,next.titulo);
      gd_tx(GD_BODYL,buf,NV_C_GLASS_FG_88,56,397,850);}
  }
  /* Som da previa: o disco so aparece com o video tocando. */
  /* O mudo some junto com a dock quando uma folha abre (VM6, spec nota 8). */
  if((guia_preview_no_ar()||gd_vivo_fixture)&&gd_doca_opcoes.alfa>.002f){
    GfxRect m={1802+GD_DX,353,54,54};
    float om=gfx_opacidade_grupo;gfx_opacidade_grupo=om*gd_doca_opcoes.alfa;
    gfx_cor(m,.5f,0,0,0,.4f);
    gd_icone(ajustes_guia_previa_sem_som()?"aj_volume-x":"aj_volume-2",1819+GD_DX,370,20,NV_C_EO_TEXT);
    gfx_opacidade_grupo=om;
    if(!gv_overlay()&&gd_doca_opcoes.alfa>=.5f)ponteiro_alvo(m.x,m.y,m.w,m.h,point_focus,point_activate,1415,0);
  }
  gfx_opacidade_grupo=og;
}

/* --- controles da dock: Hoje + Buscar/Opcoes/Multiview/Minha noite ---------- */
static void gd_controles(GfxRect d){
  float y=d.y+15,x=d.x+d.w-GD_PAD;
  gd_icone("aj_clock",d.x+GD_PAD,d.y+31,24,NV_C_EO_TEXT_MUTED);
  {char hoje[48];
   if(gv_tdesl>=24*60){time_t t=gv_t0();struct tm m;localtime_r(&t,&m);strftime(hoje,sizeof hoje,"%d/%m",&m);}
   else snprintf(hoje,sizeof hoje,"%s",gv_past()?gd_ctx("Rever (guia)"):i18n("Hoje"));
   gd_tx(GD_BODYL,hoje,NV_C_EO_TEXT,d.x+GD_PAD+34,d.y+30,300);}
  struct{int id;const char *t,*i;}b[]={{1107,"Minha noite","aj_tv-minimal-play"},{1106,"Multiview","aj_layout-dashboard"},
    {1105,"Opções","aj_sliders-horizontal"},{1104,"Buscar","aj_search"}};
  int n=gd_vazio()?2:4;
  gd_pad_pilula=16.0f;
  for(int k=4-n;k<4;k++){
    float w=gd_pilula_w(b[k].i,i18n(b[k].t),56);
    x-=w;gd_pilula(b[k].id,b[k].i,i18n(b[k].t),x,y,56,0);x-=20;
  }
  gd_pad_pilula=24.0f;
}
/* Filtros da grade e favoritos. A linha segue G-01: os filtros ficam visíveis
 * antes da régua, enquanto os canais fixados continuam acessíveis à direita. */
static const char *gd_grupo_filtro(int i){
  return i==0?"":i==1?GV_FAV:i==2?GV_RECENT:gv_cat[i-3];
}
static void gd_nome_filtro(int i,char *s,size_t n){
  const char *nome=i==0?i18n("Todos"):i==1?i18n("Favoritos"):i==2?i18n("Recentes"):gv_cat[i-3];
  int total=i==0?gv_total_n:i==1?gv_favs:i==2?gv_recent_n:gv_cat_n[i-3];
  snprintf(s,n,"%s  %d",nome,total);
}
static int gd_filtros_visiveis;
static void gd_amostra_categoria(int indice,float x,float y){
  for(int j=0;j<3;j++){
    const char *nome=NULL,*logo=NULL;
    if(indice==1){
      if(j>=gv_npins)break;
      nome=gv_pins[j].nome;logo=gv_pins[j].logo;
    }else{
      if(j>=gv_cat_n[indice-2])break;
      int canal=(int)gv_cat_amostra[indice-2][j]-1;
      if(canal<0||!guia_canal_campos(canal,NULL,&nome,&logo,NULL,NULL))continue;
    }
    GfxRect disco={x+21*j,y,28,28};
    gd_cor(disco,14,NV_C_GLASS_SOLID,1);
    if(logo&&*logo)guia_logo_desenhar(logo,nome,disco,24,24,1,1);
    else if(nome&&*nome){
      char ini[8];gv_iniciais(nome,ini,sizeof ini);
      gd_tx(GD_CAP,ini,NV_C_GLASS_FG,disco.x+(28-gd_larg(GD_CAP,ini))*.5f,y+(28-gd_caixa(GD_CAP))*.5f,28);
    }
  }
}
static void gd_categorias(GfxRect d){
  /* Recentes é um filtro da faixa, não uma categoria da grade expandida. */
  int n=2+gv_cats,cols=GD_COL_CATEGORIAS;
  if(!gv_overlay()&&(focus<GD_ID_CATEGORIA||focus>=GD_ID_CATEGORIA+n))focus=GD_ID_CATEGORIA;
  int linha=(focus-GD_ID_CATEGORIA)/cols;
  int de=linha<GD_LIN_CATEGORIAS?0:(linha-GD_LIN_CATEGORIAS+1)*cols;
  float w=(d.w-2*GD_PAD-12*(cols-1))/cols;
  char rot[128];snprintf(rot,sizeof rot,"%s  %d",i18n("Todas as categorias"),n);
  gd_tx(GD_BODYL,rot,NV_C_EO_TEXT,d.x+GD_PAD,d.y+82,d.w-2*GD_PAD);
  float dica=gd_larg(GD_BODYL,rot)+20;
  if(dica<d.w-2*GD_PAD)gd_tx(GD_BODY,i18n("OK seleciona  ·  Voltar fecha"),NV_C_GLASS_FG_66,
                             d.x+GD_PAD+dica,d.y+84,d.w-2*GD_PAD-dica);
  if(de+cols*GD_LIN_CATEGORIAS<n)
    gd_icone("aj_chevron-down",d.x+d.w*.5f-10,d.y+d.h-44,20,NV_C_GLASS_FG_88);
  for(int j=0;j<cols*GD_LIN_CATEGORIAS&&j+de<n;j++){
    int i=j+de,id=GD_ID_CATEGORIA+i;
    GfxRect r={d.x+GD_PAD+(j%cols)*(w+12),d.y+142+(j/cols)*68,w,60};
    int f=focus==id&&!gv_overlay();
    if(f)gd_papel_foco(r,NV_R_TILE,1);
    else gd_cor(r,NV_R_TILE,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP,1);
    const char *nome=i==0?i18n("Todos"):i==1?i18n("Favoritos"):gv_cat[i-2];
    int total=i==0?gv_total_n:i==1?gv_favs:gv_cat_n[i-2];
    snprintf(rot,sizeof rot,"%d",total);
    float direita=r.x+w-16-gd_larg(GD_BODY,rot);
    unsigned tinta=f?NV_C_FOCUS_ROW_INK:NV_C_EO_TEXT;
    gd_tx(GD_BODY,rot,tinta,direita,r.y+18,w-32);
    if(i&&direita-r.x>220){direita-=80;gd_amostra_categoria(i,direita,r.y+16);}
    gd_tx(GD_BODYL,nome,tinta,r.x+16,r.y+16,direita-r.x-24);
    gd_alvo(id,r.x,r.y,w,r.h);
  }
}
static void gd_favoritos(GfxRect d){
  float y=d.y+77,x=d.x+GD_PAD;
  char total[48];snprintf(total,sizeof total,"%s %d",i18n("Todas"),gv_total_n);
  float largura=48+gd_larg(GD_BODYL,total);
  float lim=d.x+d.w-GD_PAD-60*gv_npins-largura-16;
  char rot[128];const char *todas=i18n("Todas as categorias");
  float tw=gd_pilula_w(NULL,todas,48);
  gd_filtros_visiveis=0;
  for(int i=0;i<3+gv_cats;i++){
    gd_nome_filtro(i,rot,sizeof rot);
    float w=gd_pilula_w(NULL,rot,48);
    if(x+w+tw+24>lim)break;
    gd_pilula(GD_ID_FILTRO+i,NULL,rot,x,y,48,!strcmp(gv_grupo,gd_grupo_filtro(i)));
    x+=w+12;gd_filtros_visiveis++;
  }
  if(gv_zone==8&&!gv_overlay()&&focus>=GD_ID_FILTRO+gd_filtros_visiveis)focus=GD_ID_TODAS;
  gd_pilula(GD_ID_TODAS,NULL,todas,x,y,48,0);
  float cx=lim;
  for(int i=0;i<gv_npins;i++){
    GVCh *c=&gv_pins[i];char disp[160];const char *nd=gv_nome_disp(c,disp,sizeof disp);
    int f=gv_zone==1&&gv_pin==i&&!gv_overlay()&&!gd_doca_opcoes_sem_input();
    GfxRect r={cx,y,48,48};
    if(f)plrui_pilula_foco(gv_foco_folha(r),1);
    gd_cor(r,24,NV_C_EO_TEXT,f?0.0f:1.0f);
    if(c->logo[0])guia_logo_desenhar(c->logo,c->nome,(GfxRect){cx+6,y+6,36,36},36,36,f?1:0,1);
    else{char ini[8];gv_iniciais(nd,ini,sizeof ini);gd_tx(GD_BODYL,ini,f?gd_tinta_foco():NV_C_GLASS_TINTA,cx+(48-gd_larg(GD_BODYL,ini))*.5f,y+10,40);}
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,1400+i,0);cx+=60;
  }
  /* O ultimo alvo da fileira abre a biblioteca lateral. */
  GfxRect t={cx+16,y+4,largura,40};
  int ft=gv_zone==1&&gv_pin==gv_npins&&!gv_overlay()&&!gd_doca_opcoes_sem_input();
  if(ft)plrui_pilula_foco(gv_foco_folha(t),1);
  unsigned ink=ft?gd_tinta_foco():NV_C_EO_TEXT;
  float txw=gd_tx(GD_BODYL,total,ink,t.x+12,t.y+7,largura-40);
  gd_icone("aj_chevron-right",t.x+12+txw+8,t.y+11,18,ft?ink:NV_C_GLASS_FG_88);
  ponteiro_alvo(t.x,t.y,t.w,t.h,point_focus,point_activate,1406,0);
}
/* Faixa dentro da dock (Smart Pin ou erro de fonte), 72 px, raio 20. */
static void gd_faixa_desenhar(GfxRect d){
  int tipo=gd_faixa();if(!tipo)return;
  GfxRect r={d.x+GD_PAD,d.y+134,d.w-2*GD_PAD,72};
  char t[200],s[200];
  const char *icone,*b1,*i1,*b2,*i2;int id1,id2;
  if(tipo==2){
    GuiaFonteSaude f;gv_fonte_falha(&f);
    gd_cor(r,NV_R_TILE,NV_C_STATUS_RED_TINT,1);
    icone="aj_wifi-off";
    snprintf(t,sizeof t,i18n("%s não respondeu da última vez"),f.nome);
    if(f.atualizada){char hh[16];hora_tela_t(hh,sizeof hh,(time_t)f.atualizada);snprintf(s,sizeof s,i18n("Mostrando a grade salva às %s"),hh);}
    else snprintf(s,sizeof s,"%s",i18n("Mostrando a grade salva"));
    b1=i18n("Tentar novamente");i1="aj_rotate-ccw";id1=1710;b2=i18n("Diagnóstico");i2="aj_activity";id2=1711;
  }else{
    GVCh *c=gd_sugerido();
    char disp[160];
    gd_cor(r,NV_R_TILE,NV_C_GLASS_INFO,1);
    icone="aj_pin";
    snprintf(t,sizeof t,"%s",i18n("Fixar um canal que você sempre assiste?"));
    snprintf(s,sizeof s,i18n("Você abriu %s %d vezes nesta semana"),c?gv_nome_disp(c,disp,sizeof disp):"",c?guia_canal_reproducoes(c->id):0);
    b1=i18n("Fixar");i1="aj_pin";id1=1410;b2=i18n("Agora não");i2=NULL;id2=1411;
  }
  gd_icone(icone,r.x+20,r.y+24,24,tipo==2?NV_C_STATUS_RED:NV_C_GLASS_FG);
  float w2=gd_pilula_w(i2,b2,56),w1=gd_pilula_w(i1,b1,56);
  float x2=r.x+r.w-8-w2,x1=x2-16-w1;
  gd_tx(GD_BODYL,t,NV_C_GLASS_FG,r.x+60,r.y+12,x1-r.x-76);
  gd_tx(GD_CAP,s,NV_C_GLASS_FG_66,r.x+60,r.y+41,x1-r.x-76);
  gd_pilula(id1,i1,b1,x1,r.y+8,56,0);
  gd_pilula(id2,i2,b2,x2,r.y+8,56,0);
}

/* --- grade: regua, canais e programas --------------------------------------- */
/* Regua de 3 h a partir da hora cheia (G-01: 21:00 em x386, 486 px/h). */
static time_t gd_t_base(void){time_t b=gv_tbase();return b-b%3600;}
static float gd_px(GfxRect d,time_t t){
  float t0=(float)gd_t_base()+gv_tmin*60.0f;
  return gd_grade_x(d)+((float)t-t0)/60.0f*((gd_grade_fim(d)-gd_grade_x(d))/(float)GD_JANELA);
}
static void gd_regua(GfxRect d,float ry){
  float gx=gd_grade_x(d),ge=gd_grade_fim(d);
  gd_tx(GD_CAP,i18n("Canais"),NV_C_EO_TEXT_MUTED,gd_col_x(d),ry+6,GD_COL);
  time_t now=time(NULL);char hh[16],agora[48];gd_hora(now,hh,sizeof hh);
  snprintf(agora,sizeof agora,i18n("Agora %s"),hh);
  float nx=gd_px(d,now),nw=gd_larg(GD_BODYL,agora)+16;
  int nv=!gv_past()&&nx>=gx-1&&nx<ge-nw;
  GfxRecorteAnt ant=gfx_recorte_dentro(gx,ry,ge-gx,30);
  time_t t0=gd_t_base()+(time_t)floorf(gv_tmin)*60;t0-=t0%3600;
  for(time_t t=t0;gd_px(d,t)<ge;t+=3600){
    float x=gd_px(d,t);char h[16];gd_hora(t,h,sizeof h);
    float w=gd_larg(GD_BODYL,h);
    if(nv&&x+w>nx-8&&x<nx+nw+8)continue;
    if(x>=gx-1&&x+w<=ge)gd_tx(GD_BODYL,h,NV_C_EO_TEXT_MUTED,x,ry+2,w+4);
  }
  if(nv){
    gd_cor((GfxRect){nx,ry+9,8,8},4,NV_C_STATUS_RED,1);
    gd_tx(GD_BODYL,agora,NV_C_GLASS_FG,nx+16,ry,nw-12);
  }
  gfx_recorte_voltar(ant);
}
/* Disco de letra de um canal sem logo (o disco dos Cartoes, $glass-seg-on). */
static void gd_disco_canal(const GVCh *c,const char *nd,GfxRect r,float raio,float a){
  if(c->logo[0]){guia_logo_desenhar(c->logo,c->nome,r,r.w,r.h,a,1);return;}
  gd_cor(r,raio,NV_C_GLASS_SEG_ON,a);
  char ini[8];gv_iniciais(nd,ini,sizeof ini);
  TxtEstilo e=r.h>=44?GD_TITLE:GD_BODYL;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  gd_tx(e,ini,NV_C_GLASS_FG,r.x+(r.w-gd_larg(e,ini))*.5f,r.y+(r.h-gd_caixa(e))*.5f,r.w);
  gfx_opacidade_grupo=og;
}
static const char *gd_tier(const GVCh *c){
  char fn[64];int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  return tier==EPG_TIER_PROVEDOR?"Provedor":tier==EPG_TIER_PUBLICO?"Público (guia)":tier==EPG_TIER_MANUAL?"Manual":"";
}
static void gd_canal(GfxRect d,float y,float h,GVCh *c,int foc){
  char disp[160],meta[200];const char *nd=gv_nome_disp(c,disp,sizeof disp);
  float x=gd_col_x(d);
  gd_disco_canal(c,nd,(GfxRect){x+16,y+(h-44)*.5f,44,44},NV_R_COMPACT,foc?1:.55f);
  const char *q=gv_quali(c->nome),*t=gd_tier(c);
  int n=snprintf(meta,sizeof meta,i18n("Canal %d"),c->num);
  if(q[0]&&n>0&&n<(int)sizeof meta)n+=snprintf(meta+n,sizeof meta-n," · %s",q);
  if(t[0]&&n>0&&n<(int)sizeof meta)snprintf(meta+n,sizeof meta-n," · %s",gd_ctx(t));
  float ty=y+(h-47)*.5f;
  gd_tx(GD_BODYL,nd,foc?NV_C_GLASS_FG:NV_C_GLASS_FG_66,x+74,ty,210);
  gd_tx(GD_CAP,meta,NV_C_GLASS_FG_66,x+74,ty+28,214);
}
static void gd_celulas(GfxRect d,float y,float h,GVCh *c,int foc,EpgProg *pf,int linha){
  float gx=gd_grade_x(d),ge=gd_grade_fim(d);time_t now=time(NULL);
  int carregando=!c->np&&guia_canal_epg_estado(c->id)==-1;
  int foco_linha=foc&&!pf&&!carregando&&gv_zone==0&&!gv_overlay()&&!gv_side_open&&!gd_doca_opcoes_sem_input();
  if(!c->np){
    if(carregando){
      /* Esqueleto (G-10): tres blocos na proporcao da prancha; imoveis no reduzido. */
      const float frac[4]={0,65.0f/180,120.0f/180,1};
      for(int k=0;k<3;k++){
        float l=gx+(ge-gx)*frac[k],r=gx+(ge-gx)*frac[k+1]-10;
        float ch=foc&&!k?h:GV_ROW_H,cy=y+(h-ch)*.5f;
        float pulse=gv_reduzir_movimento()?1:.75f+.25f*sinf((float)SDL_GetTicks()/320.0f-(float)linha*.6f);
        gd_cor((GfxRect){l,cy,r-l,ch},foc&&!k?NV_R_CARD:14,NV_C_GLASS_SEG,pulse);
      }
    }else gd_tx(GD_BODYL,i18n("Sem programação"),foco_linha?NV_C_GLASS_TINTA:foc?NV_C_GLASS_FG:NV_C_GLASS_FG_66,gx+20,y+(h-27)*.5f,ge-gx-40);
    return;
  }
  for(int j=0;j<c->np;j++){
    EpgProg *p=&c->p[j];
    float l=fmaxf(gd_px(d,p->ini),gx),r=fminf(gd_px(d,p->fim),ge+10)-10;
    if(r-l<=8||l>=ge)continue;
    int f=pf==p;
    float ch=f?h:GV_ROW_H,cy=y+(h-ch)*.5f;
    int past=p->fim<=now&&!gv_past();
    unsigned tc=f?NV_C_GLASS_TINTA:(past?NV_C_GLASS_FG_45:NV_C_EO_TEXT);
    unsigned sc=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_66;
    if(r-l<60){
      /* Em retrato um programa curto pode nao caber no formato titulo+hora.
       * Ainda assim o slot precisa aparecer: titulo compacto, cortado pela
       * largura real, em vez de uma lacuna na grade. */
      gd_tx(GD_BODYL,p->titulo,tc,l+4,y+(h-gd_caixa(GD_BODYL))*.5f,r-l-8);
      continue;
    }
    float bell=guia_lembrete_achar(c->id,p->ini,p->titulo)>=0&&r-l>90?30:0;
    char hi[16],hf[16],q[96];gd_hora(p->ini,hi,sizeof hi);gd_hora(p->fim,hf,sizeof hf);
    int vivo=p->ini<=now&&now<p->fim;long falta=(long)((p->fim-now+59)/60);
    if(f&&vivo)snprintf(q,sizeof q,i18n("Até %s · faltam %ld min"),hf,falta);
    else snprintf(q,sizeof q,"%s – %s",hi,hf);
    /* Texto centrado na altura real da celula; a celula ao vivo fora do foco
     * numa linha alta ganha a terceira linha «Ao vivo · faltam N min» (G-03). */
    int tres=vivo&&!f&&h>84.0f;
    float bloco=tres?71.0f:50.0f,ty=y+(h-bloco)*.5f;
    gd_tx(GD_BODYL,p->titulo,tc,l+20,ty,r-l-40-bell);
    gd_tx(GD_CAP,q,sc,l+20,ty+31,r-l-40);
    if(tres){char lv[96];snprintf(lv,sizeof lv,i18n("Ao vivo · faltam %ld min"),falta);gd_tx(GD_CAP,lv,NV_C_GLASS_FG_66,l+20,ty+52,r-l-40);}
    if(bell)gd_icone("aj_bell",r-38,cy+14,22,f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_88);
  }
}
static GfxRect gd_cel_rect(GfxRect d,const EpgProg *p,float y,float h){
  float gx=gd_grade_x(d),ge=gd_grade_fim(d);
  float l=fmaxf(gd_px(d,p->ini),gx),r=fminf(gd_px(d,p->fim),ge+10)-10;
  return (GfxRect){l,y,r-l,h};
}
static void gd_grade(GfxRect d){
  static int linha_foco=-1;
  float y0=gd_lin_y(d),bottom=gd_lin_fim(d);
  gd_regua(d,y0-38);
  int vis=gd_vis(d);
  if(gv_lin<gv_top)gv_top=gv_lin;
  if(gv_lin>=gv_top+vis)gv_top=gv_lin-vis+1;
  if(gv_top>gv_match-vis)gv_top=gv_match-vis;
  if(gv_top<0)gv_top=0;
  gv_rol=anim_mola2(&gv_rol_v,gv_rol,(float)gv_top,gv_dt,T21_SCROLL);
  gv_tmin=anim_mola2(&gv_tmin_v,gv_tmin,(float)gv_tdesl,gv_dt,T21_SCROLL);
  GfxRecorteAnt ant=gfx_recorte_dentro(d.x,y0-2,d.w,bottom-y0+4);
  int i0=(int)floorf(gv_rol);
  float cur=y0-(gv_rol-(float)i0)*(GV_ROW_H+GD_LIN_VAO);
  int foco_grade=gv_zone==0&&!gv_overlay()&&!gv_side_open&&!gd_doca_opcoes_sem_input();
  for(int i=i0;i<gv_off+gv_n&&cur<bottom+2;i++){
    if(i<gv_off)continue;
    GVCh *c=&gv_ch[i-gv_off];
    int foc=i==gv_lin;
    int row_carregando=!c->np&&guia_canal_epg_estado(c->id)==-1;
    float h=gv_mux_state(c->id,foc&&gd_linha_alta(),NULL,NULL,NULL);
    if(cur+h>bottom+2&&fabsf(gv_rol-(float)gv_top)<.02f)break;
    /* So a celula com foco de verdade usa o texto «Ate … · faltam»; fora
     * do foco a celula ao vivo alta mostra «Ao vivo · faltam N min». */
    EpgProg *pf=foc&&foco_grade&&!row_carregando?gv_prog(c):NULL;
    if(pf&&pf->ini>time(NULL)&&!gv_tfoc)pf=NULL;
    GfxRect fr={0};
    if(foc&&pf)fr=gd_cel_rect(d,pf,cur,h);
    if(foc&&foco_grade&&!row_carregando){
      if(pf&&fr.w>8){
        fr.x+=gv_edge_x;fr.y+=gv_edge_y;
        /* Ao trocar de canal, alinhe as duas bordas ao novo programa.
         * A mola horizontal continua entre programas da mesma linha. */
        if(linha_foco!=i){
          gv_gfoco.x=fr.x;gv_gfoco.vx=0;
          gv_gfoco.w=fr.w;gv_gfoco.vw=0;
        }else if(gv_gfoco.w>fr.w){gv_gfoco.w=fr.w;gv_gfoco.vw=0;}
        gd_papel_foco(gv_glide(&gv_gfoco,fr),NV_R_CARD,1);
      }else{
        /* Sem programa no ar visivel (canal sem EPG, intervalo ou grade
         * atrasada): o foco cobre a faixa inteira da linha. */
        float gx=gd_grade_x(d),ge=gd_grade_fim(d);
        GfxRect linha={gx+gv_edge_x,cur+gv_edge_y,ge-gx-10,h};
        gd_papel_foco(gv_glide(&gv_gfoco,linha),NV_R_CARD,1);
      }
      linha_foco=i;
    }else if(foc)gv_gfoco.ok=0;
    gd_canal(d,cur,h,c,foc);
    gd_celulas(d,cur,h,c,foc,pf,i);
    /* G-10: esqueleto de carregamento nao registra ponteiro_alvo nem foco. */
    if(!row_carregando)ponteiro_alvo(d.x,cur,d.w,h,point_focus,point_activate,GD_ID_LINHA+i,0);
    if(cur+h+8<bottom)gd_cor((GfxRect){gd_col_x(d),cur+h+8,d.w-2*GD_PAD,1},0,NV_C_GLASS_DIVIDER,1);
    cur+=h+GD_LIN_VAO;
  }
  gfx_recorte_voltar(ant);
  if(gd_chevron()&&gv_top+vis<gv_match)gd_icone("aj_chevron-down",gd_col_x(d),d.y+d.h-37,22,NV_C_EO_TEXT_MUTED);
}

/* --- Cartoes (G-13): canais agora e categorias dentro da dock -------------- */
typedef struct{const char *icone;char nome[64];int n;const char *grupo;}GdTile;
static int gd_tile_count(void){return 2+gv_cats;}
static int gd_tile_get(int k,GdTile *t){
  if(!t||k<0||k>=gd_tile_count())return 0;
  if(k==0){*t=(GdTile){"aj_tv",{0},gv_total_n,""};snprintf(t->nome,64,"%s",i18n("Todos os canais"));}
  else if(k==1){*t=(GdTile){"aj_star",{0},gv_favs,GV_FAV};snprintf(t->nome,64,"%s",i18n("Favoritos"));}
  else{int c=k-2;*t=(GdTile){gv_cat_icone(gv_cat[c]),{0},gv_cat_n[c],gv_cat[c]};snprintf(t->nome,64,"%s",gv_cat[c]);}
  return 1;
}
/* Colunas e linhas de categorias que cabem ao lado da lista. Desenho e
 * navegacao usam a mesma conta; gv_card_scroll rola as linhas excedentes. */
static int gd_cart_cols(GfxRect d){
  float av=d.w-2*GD_PAD;int c=3;
  while(c>1&&av-24-(c*277.0f-12)<560.0f)c--;
  return c;
}
static int gd_cart_rows(GfxRect d){
  int rows=(int)((d.h-134-12+12)/162.0f);
  return rows<1?1:rows;
}
static int gd_cart_scroll_limitado(int nc,int rows){
  int nt=gd_tile_count(),total_rows=(nt+nc-1)/nc,max=total_rows-rows;
  if(max<0)max=0;
  int s=(int)gv_card_scroll;
  if(s<0)s=0;if(s>max)s=max;
  gv_card_scroll=(float)s;
  return s;
}
static void gd_cart_revelar(void){
  GfxRect d=gd_doca();int nc=gd_cart_cols(d),rows=gd_cart_rows(d),nt=gd_tile_count();
  if(nt<1){gv_card=0;gv_card_scroll=0;return;}
  if(gv_card<0)gv_card=0;if(gv_card>=nt)gv_card=nt-1;
  int s=gd_cart_scroll_limitado(nc,rows),row=gv_card/nc;
  if(row<s)gv_card_scroll=(float)row;
  else if(row>=s+rows)gv_card_scroll=(float)(row-rows+1);
}
/* Trackpad/desktop: rola as linhas de categorias em passos de uma linha. O
 * acumulado guarda os pixels menores que uma linha entre os eventos. */
static float gd_cart_wheel;
static int gd_cart_wheel_lista;
static int gd_cart_rolar(const PonteiroRolagem *e){
  if(!gv_cartoes()||gv_overlay()||gv_side_open||gd_doca_opcoes_sem_input()||!e||!e->eixoY)return 0;
  GfxRect d=gd_doca();int nc=gd_cart_cols(d),rows=gd_cart_rows(d),nt=gd_tile_count();
  int total_rows=(nt+nc-1)/nc,max=total_rows-rows;if(max<0)max=0;
  float lx=d.x+GD_PAD,lw=d.w-2*GD_PAD-24-(nc*277.0f-12),tx0=lx+lw+24;
  GfxRect lista={lx,d.y+134,lw,4*69.0f-1};
  GfxRect area={tx0,d.y+134,d.x+d.w-GD_PAD-tx0,rows*162.0f-12};
  if(e->fase==PONT_ROL_INICIO){
    /* O saldo fracionado continua valido entre sequencias: passos discretos
     * da roda chegam separados e nao podem zerar uns aos outros. */
    gd_cart_wheel_lista=e->x>=lista.x&&e->x<lista.x+lista.w&&e->y>=lista.y&&e->y<lista.y+lista.h;
    if(gd_cart_wheel_lista)return gv_match>4;
    return max>0&&e->x>=area.x&&e->x<area.x+area.w&&e->y>=area.y&&e->y<area.y+area.h;
  }
  if(e->fase==PONT_ROL_MOVER||e->fase==PONT_ROL_INERCIA){
    if(gd_cart_wheel_lista){
      gd_cart_wheel+=e->delta;
      int passos=(int)(gd_cart_wheel/69.0f);
      if(!passos)return 1;
      gd_cart_wheel-=passos*69.0f;
      if(gv_zone==6&&gd_cart_lado){
        int ns=gd_cart_lin-passos;
        if(ns<0)ns=0;else if(ns>=gv_match)ns=gv_match>0?gv_match-1:0;
        if(ns==gd_cart_lin){gd_cart_wheel=0;return 1;}
        gd_cart_lin=ns;gd_cart_revelar_linha();
      }else{
        int maxoff=gv_match>4?gv_match-4:0,ns=gv_off-passos;
        if(ns<0)ns=0;else if(ns>maxoff)ns=maxoff;
        if(ns==gv_off){gd_cart_wheel=0;return 1;}
        gv_off=ns;gv_snap_force=1;gv_snapshot();
      }
      return 1;
    }
    gd_cart_wheel+=e->delta;
    int passos=(int)(gd_cart_wheel/162.0f);
    if(!passos)return 1;
    gd_cart_wheel-=passos*162.0f;
    int s=(int)gv_card_scroll,ns=s-passos;
    if(ns<0)ns=0;else if(ns>max)ns=max;
    if(ns==s){gd_cart_wheel=0;return 1;}
    gv_card_scroll=(float)ns;
    if(gv_zone==6&&!gd_cart_lado){
      int row=gv_card/nc,col=gv_card%nc;
      if(row<ns)row=ns;
      else if(row>=ns+rows)row=ns+rows-1;
      int card=row*nc+col;
      if(card>=nt)card=nt-1;
      if(card>=0)gv_card=card;
    }
    return 1;
  }
  return e->fase==PONT_ROL_SOLTAR||e->fase==PONT_ROL_FIM||e->fase==PONT_ROL_CANCELAR;
}
static void gd_cartoes(GfxRect d){
  if(!gd_doca_opcoes_sem_input())ponteiro_rolagem(gd_cart_rolar);
  int nc=gd_cart_cols(d);
  float y=d.y+134,lx=d.x+GD_PAD,lw=d.w-2*GD_PAD-24-(nc*277.0f-12);
  int foco=gv_zone==6&&!gv_overlay()&&!gv_side_open&&!gd_doca_opcoes_sem_input();
  for(int k=0;k<4&&k<gv_n;k++){
    int i=gv_off+k;GVCh *c=&gv_ch[k];
    float ry=y+k*69.0f;
    char disp[160],meta[300],hi[16];const char *nd=gv_nome_disp(c,disp,sizeof disp);
    GfxRect r={lx,ry,lw,68};
    int fc=foco&&gd_cart_lado&&gd_cart_lin==i;
    if(fc)gd_papel_foco(gv_foco_folha(r),NV_R_TILE,1);
    gd_disco_canal(c,nd,(GfxRect){lx+12,ry+12,44,44},22,1);
    EpgProg *p=gv_prog(c);
    gd_tx(GD_BODYL,p?p->titulo:nd,fc?NV_C_GLASS_TINTA:NV_C_GLASS_FG,lx+72,ry+10,lw-90);
    int m=snprintf(meta,sizeof meta,"%s · ",nd);
    if(m>0&&m<(int)sizeof meta)m+=snprintf(meta+m,sizeof meta-m,i18n("Canal %d"),c->num);
    EpgProg nx;
    if(p&&gv_proximo_apos(c->id,p,&nx)&&m>0&&m<(int)sizeof meta){gd_hora(nx.ini,hi,sizeof hi);
      snprintf(meta+m,sizeof meta-m,i18n(" · A seguir · %s · %s"),hi,nx.titulo);}
    gd_tx(GD_CAP,meta,fc?NV_C_GLASS_TINTA:NV_C_GLASS_FG_66,lx+72,ry+39,lw-90);
    gd_cor((GfxRect){lx,ry+68,lw,1},0,NV_C_GLASS_DIVIDER,1);
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,GD_ID_CARTAO+i,0);
  }
  int rows=gd_cart_rows(d),nt=gd_tile_count(),scroll=gd_cart_scroll_limitado(nc,rows);
  float tx0=lx+lw+24;
  for(int pos=0;pos<rows*nc;pos++){
    int k=scroll*nc+pos;if(k>=nt)break;
    GdTile t;if(!gd_tile_get(k,&t))continue;
    GfxRect r={tx0+(pos%nc)*277.0f,y+(pos/nc)*162.0f,265,150};
    int f=foco&&!gd_cart_lado&&gv_card==k;
    if(f)gd_papel_foco(gv_foco_folha(r),NV_R_TILE,1);
    else gd_cor(r,NV_R_TILE,ajustes_vidro()?NV_C_GLASS_INFO:NV_C_SOLID_INFO,1);
    unsigned ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG;
    unsigned sub_ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_66;
    gd_icone(t.icone,r.x+16,r.y+16,28,ink);
    gd_tx(GD_BODYL,t.nome,ink,r.x+16,r.y+80,r.w-32);
    char sub[48];snprintf(sub,sizeof sub,i18n(t.n==1?"%s canal":"%s canais"),gd_int(t.n));
    gd_tx(GD_CAP,sub,sub_ink,r.x+16,r.y+115,r.w-32);
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,GD_ID_TILE+k,0);
  }
}

/* --- vazio sem fonte (G-09): a dock assenta no conteudo -------------------- */
static void gd_vazio_desenhar(GfxRect d){
  float y=d.y+GD_PAD+66+24;
  GuiaFonteSaude source;
  /* Lista ainda baixando (primeira carga): esqueleto, nunca o convite para a
   * primeira fonte, que so vale sem fonte configurada. */
  if(guia_busca_carregando()){
    gd_tx(GD_TITLE,i18n("Carregando canais…"),NV_C_GLASS_FG,d.x+GD_PAD,y,1200);
    float pulse=gv_reduzir_movimento()?1:.75f+.25f*sinf((float)SDL_GetTicks()/320.0f);
    for(int k=0;k<3;k++)gd_cor((GfxRect){d.x+GD_PAD+k*240.0f,y+91,220,56},28,NV_C_GLASS_SEG,pulse);
    return;
  }
  int reg=gv_reg;gv_reg=!gv_overlay()&&!gd_doca_opcoes_sem_input();
  if(guia_fonte_saude(0,&source)){
    int on=0;for(int i=0;guia_fonte_saude(i,&source);i++)if(guia_fonte_ligada(i))on++;
    gd_tx(GD_TITLE,i18n(on?"Suas fontes estão indisponíveis":"Suas fontes estão desligadas"),NV_C_GLASS_FG,d.x+GD_PAD,y,1200);
    gd_tx(GD_BODY,i18n(on?"Tente atualizar suas fontes ou gerencie sua configuração.":"Ligue uma fonte para voltar a assistir aos seus canais."),NV_C_GLASS_FG_88,d.x+GD_PAD,y+50,1400);
    float x=d.x+GD_PAD,by=y+91;int k=0;
    for(int i=0;guia_fonte_saude(i,&source)&&k<3;i++){
      if(guia_fonte_ligada(i))continue;
      char b[160];snprintf(b,sizeof b,i18n("Ligar %s"),source.nome);
      if(!k&&focus<1100&&gv_zone!=5&&gv_reg)focus=4000+i;
      x+=gd_pilula(4000+i,"aj_power",b,x,by,56,0)+12;k++;
    }
    if(on)x+=gd_pilula(1710,"aj_rotate-cw",i18n("Tentar novamente"),x,by,56,0)+12;
    gd_pilula(1799,"aj_sliders-horizontal",i18n("Gerenciar fontes"),x,by,56,0);
    if(!k&&focus<1100&&gv_zone!=5&&gv_reg)focus=on?1710:1799;
  }else{
    gd_tx(GD_TITLE,i18n("Adicione sua primeira fonte"),NV_C_GLASS_FG,d.x+GD_PAD,y,1200);
    gd_tx(GD_BODY,i18n("O Guia monta a grade a partir de uma lista M3U, de uma conta Xtream ou de um XMLTV."),NV_C_GLASS_FG_88,d.x+GD_PAD,y+50,1400);
    struct{int id;const char *t,*i;}b[]={{1700,"Lista M3U","aj_list"},{1701,"Conta Xtream","aj_key-round"},{1702,"XMLTV","aj_calendar"},{1703,"Digitar no celular","aj_smartphone"}};
    float x=d.x+GD_PAD;
    if(focus<1100&&gv_zone!=5&&gv_reg)focus=1700;
    for(int k=0;k<4;k++)x+=gd_pilula(b[k].id,b[k].i,i18n(b[k].t),x,y+91,56,0)+12;
  }
  gv_reg=reg;
}

/* --- biblioteca lateral (G-12 / T10-lat) ----------------------------------- */
static void gd_lado_linha(int idx,const char *icone,const char *nome,const char *conta,float y){
  GfxRect r={GV_X+24,y,312,43};
  int f=gv_side_open&&!gv_overlay()&&idx==gv_sb_foc();
  if(f){r.x+=gv_edge_x;r.y+=gv_edge_y;gd_papel_foco(gv_glide(&gv_gside,r),NV_R_TILE,1);r.x-=gv_edge_x;r.y-=gv_edge_y;}
  unsigned ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG;
  unsigned c_ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_88;
  gd_icone(icone,r.x+20,r.y+10,24,ink);
  float cw=conta&&conta[0]?gd_larg(GD_CAP,conta):0;
  gd_tx(GD_BODYL,nome,ink,r.x+60,r.y+8,r.w-80-cw-8);
  if(cw>0)gd_tx(GD_CAP,conta,c_ink,r.x+r.w-20-cw,r.y+12,cw+4);
  int id=idx<6?1300+idx:1320+idx-6;
  if(gv_side_open&&!gv_overlay()){
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
    gv_registra(id,r.x,r.y,r.w,r.h);
  }
}
static void gd_lado(void){
  float alfa=gd_lado_alfa;
  if(alfa<.001f&&!gv_side_open)return;
  if(alfa<.001f&&gv_side_open&&!gv_reduzir_movimento())alfa=gv_side;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*alfa;
  gfx_transformar(0,0,1,gd_lado_dx,0);
  GfxRect p={GV_X,GD_TOPO_ALTA,GD_LADO_W,GD_FUNDO-GD_TOPO_ALTA};
  gd_sombra(p,NV_R_PANEL,alfa);
  gd_material(p,NV_R_PANEL,GFX_VIDRO_DENS_MODAL,1);
  if(!gv_total_n){
    gd_grupo(i18n("Biblioteca"),GV_X+24,171);
    txt_bloco(GD_BODY,i18n("Categorias e pastas aparecem ao adicionar uma lista."),GFX_TOK_BYTES(NV_C_GLASS_FG_66),GV_X+24,210,312,30,1,3);
    gfx_sem_transformar();gfx_opacidade_grupo=og;return;
  }
  if(gv_sb_foc()<0)gv_gside.ok=0;
  char nb[32];
  gd_grupo(i18n("Biblioteca"),GV_X+24,171);
  snprintf(nb,sizeof nb,"%s",gd_int(gv_total_n));gd_lado_linha(2,"aj_tv",i18n("Todos os canais"),nb,198);
  snprintf(nb,sizeof nb,"%s",gd_int(gv_favs));gd_lado_linha(3,"aj_star",i18n("Favoritos"),nb,249);
  snprintf(nb,sizeof nb,"%s",gd_int(gv_recent_n));gd_lado_linha(4,"aj_clock",i18n("Recentes"),nb,300);
  gd_lado_linha(5,"aj_history",gd_ctx("Rever (guia)"),i18n("2 horas antes"),351);
  gd_grupo(i18n("Categorias"),GV_X+24,402);
  gv_cat_scroll();
  int shown=gv_cats-gv_cat_off;if(shown>GV_CAT_WIN)shown=GV_CAT_WIN;
  for(int i=0;i<shown;i++){
    int c=i+gv_cat_off;snprintf(nb,sizeof nb,"%s",gd_int(gv_cat_n[c]));
    gd_lado_linha(6+c,gv_cat_icone(gv_cat[c]),gv_cat[c],nb,429+i*51.0f);
  }
  if(gv_cat_off>0)gd_icone("aj_chevron-up",GV_X+GD_LADO_W-48,398,22,NV_C_EO_TEXT_MUTED);
  if(gv_cat_off+GV_CAT_WIN<gv_cats)gd_icone("aj_chevron-down",GV_X+GD_LADO_W-48,429+GV_CAT_WIN*51.0f,22,NV_C_EO_TEXT_MUTED);
  gfx_sem_transformar();gfx_opacidade_grupo=og;
}

/* --- a pagina inteira ------------------------------------------------------ */
static void gd_pagina(int folha_fechando){
  /* T4: heroi usa f05_t4_heroi_alfa(B(p)) no normal e fade 120 ms no reduzido;
   * a dock permanece em opacidade 1.0 no movimento reduzido (G-02). */
  if(!gd_vazio()&&gv_zone!=9)gd_heroi(gd_heroi_alfa());
  float alfa=gd_doca_opcoes.alfa;
  if(gd_doca_t5_oculta_visual()){
    float k=(float)f05_ilha_caixa_frac(&gd_ilha_est);
    if(k<=0.0f)k=gv_folha_t;
    alfa*=fmaxf(0.0f,1.0f-k);
  }
  if(alfa<=0.002f)return;
  GfxRect d=gd_doca();
  int movendo=gd_doca_opcoes_movendo();
  if(movendo&&!gd_doca_opcoes.reduzido)d.y+=24*(1-alfa);
  float og=gfx_opacidade_grupo;
  gfx_opacidade_grupo=og*alfa;
  if(movendo&&ajustes_vidro()){
    gfx_material_tv_regional(d,NV_R_PANEL/d.h,GFX_MAT_ILHA,1,gd_doca_opcoes.ocultar||folha_fechando);
    gd_cor(d,NV_R_PANEL,NV_C_GLASS_ISLAND,1);
  }else gd_material(d,NV_R_PANEL,GFX_VIDRO_DENS,1);
  int ponteiro=gd_sem_ponteiro;
  int sem_input=gd_doca_opcoes_sem_input();
  gd_sem_ponteiro=ponteiro||sem_input;
  int reg=gv_reg;gv_reg=gv_lista()&&!gv_overlay()&&!sem_input;
  gd_controles(d);
  gv_reg=reg;
  if(gd_vazio())gd_vazio_desenhar(d);
  else if(gv_zone==9)gd_categorias(d);
  else{
    gd_favoritos(d);
    if(gv_cartoes())gd_cartoes(d);
    else{gd_faixa_desenhar(d);gd_grade(d);}
  }
  gd_sem_ponteiro=ponteiro;
  gfx_opacidade_grupo=og;
}

/* --- Ilha crescida: folhas (T5), Ir para canal (G-07) e PIN (V-05) ---------- */
static int gd_folha_ilha(const char *s){
  return !strcmp(s,"opcoes")||!strcmp(s,"canal-opcoes")||!strcmp(s,"vincular-epg")
    ||!strcmp(s,"epg-saude")||!strcmp(s,"busca-tv")||!strcmp(s,"edremoto-tv")
    ||!strcmp(s,"parental-pin");
}
/* gd_ilha_est declarado em guiav5ui.c. */
static float gd_ilha_k;          /* progresso da forma (0 capsula, 1 aberta) */
static float gd_ilha_a;          /* alfa do conteudo */
static float gd_ilha_forma_a=1;  /* alfa da caixa (1 normal, fade 120 ms reduzido) */
static F05Trecho gd_folha_h_tr,gd_folha_w_tr;
static int gd_folha_morph_ativo,gd_folha_h_ok,gd_folha_so_conteudo;
static float gd_folha_h_vis,gd_folha_w_vis;
static char gd_folha_ant[48];
static double gd_folha_troca_ms;
static int gd_ilha_aberta(void){
  return gd_ilha_est.ativa||gd_folha_ilha(screen)||!strcmp(screen,"numero")
    ||gs_ilha_aberta()
    ||(gv_sai_t>0&&gv_sai[0]&&(gd_folha_ilha(gv_sai)||!strcmp(gv_sai,"numero")));
}
static void gd_ilha_sync_est(void){
  gd_ilha_k=(float)f05_ilha_caixa_frac(&gd_ilha_est);
  gd_ilha_forma_a=(float)f05_ilha_forma_alfa(&gd_ilha_est);
  gd_ilha_a=(float)f05_ilha_conteudo_alfa_atual(&gd_ilha_est);
}
static void gd_folha_troca_iniciar(const char *ant){
  if(ant&&ant[0])snprintf(gd_folha_ant,sizeof gd_folha_ant,"%s",ant);
  else gd_folha_ant[0]=0;
  gd_folha_troca_ms=0.0;
  gd_folha_morph_ativo=2; /* arma trecho na 1a medida da folha nova */
}
static void gd_folha_troca_reset(void){
  gd_folha_ant[0]=0;gd_folha_troca_ms=0.0;
  gd_folha_morph_ativo=0;gd_folha_h_ok=0;
}
static void gd_folha_troca_avancar(float dt){
  if(!gd_folha_morph_ativo&&!gd_folha_ant[0])return;
  double dt_ms=(double)dt*1000.0;
  int red=gv_reduzir_movimento();
  gd_folha_troca_ms+=dt_ms;
  if(gd_folha_morph_ativo==1){
    f05_trecho_avancar(&gd_folha_h_tr,dt_ms,red);
    f05_trecho_avancar(&gd_folha_w_tr,dt_ms,red);
    if(!f05_trecho_ativo(&gd_folha_h_tr)&&!f05_trecho_ativo(&gd_folha_w_tr))
      gd_folha_morph_ativo=0;
  }
  if(gd_folha_ant[0]&&gd_folha_troca_ms>=F05_DUR_REDUZIDO_MS)gd_folha_ant[0]=0;
}
/* Forma da ilha entre a capsula de repouso e o alvo. */
static GfxRect gd_ilha_rect(GfxRect alvo){
  GfxRect c=gd_capsula();
  return (GfxRect){(float)f05_mix(c.x,alvo.x,gd_ilha_k),(float)f05_mix(c.y,alvo.y,gd_ilha_k),
                   (float)f05_mix(c.w,alvo.w,gd_ilha_k),(float)f05_mix(c.h,alvo.h,gd_ilha_k)};
}
static float gd_folha_og=1;
static GfxRecorteAnt gd_folha_clip;static int gd_folha_recorta;
static GfxRect gd_folha_corpo_w(int w,int h,const char *tit){
  float fw=fminf((float)w,NV_TELA_W-96.0f);
  float fh=fminf((float)h,GD_FUNDO-GD_ILHA_Y);
  if(!gd_folha_so_conteudo&&gv_reg){
    if(gd_folha_morph_ativo==2){
      double w0=gd_folha_h_ok?(double)gd_folha_w_vis:(double)fw;
      double h0=gd_folha_h_ok?(double)gd_folha_h_vis:(double)fh;
      int red=gv_reduzir_movimento();
      f05_trecho_iniciar(&gd_folha_w_tr,w0,(double)fw,red?0.0:F05_DUR_ILHA_ABRIR_MS);
      f05_trecho_iniciar(&gd_folha_h_tr,h0,(double)fh,red?0.0:F05_DUR_ILHA_ABRIR_MS);
      if(!red&&gv_dt>0.0f){
        f05_trecho_avancar(&gd_folha_w_tr,(double)gv_dt*1000.0,0);
        f05_trecho_avancar(&gd_folha_h_tr,(double)gv_dt*1000.0,0);
      }
      gd_folha_morph_ativo=1;
    }else if(gd_folha_morph_ativo==1&&(fabs(gd_folha_h_tr.alvo-(double)fh)>0.5||fabs(gd_folha_w_tr.alvo-(double)fw)>0.5)){
      f05_trecho_retarget_expo(&gd_folha_w_tr,(double)fw,gv_reduzir_movimento()?0.0:F05_DUR_ILHA_ABRIR_MS);
      f05_trecho_retarget_expo(&gd_folha_h_tr,(double)fh,gv_reduzir_movimento()?0.0:F05_DUR_ILHA_ABRIR_MS);
    }
  }
  float efw=gd_folha_morph_ativo==1?(float)f05_trecho_valor_expo(&gd_folha_w_tr):fw;
  float efh=gd_folha_morph_ativo==1?(float)f05_trecho_valor_expo(&gd_folha_h_tr):fh;
  if(!gd_folha_so_conteudo&&gv_reg){gd_folha_w_vis=efw;gd_folha_h_vis=efh;gd_folha_h_ok=1;}
  float fx=GD_ILHA_R-efw;
  GfxRect alvo={fx,GD_ILHA_Y,efw,efh};
  GfxRect r=gd_ilha_rect(alvo);
  float raio=(float)f05_mix(GD_CAPS_H*.5,NV_R_ISLAND,gd_ilha_k);
  if(!gd_folha_so_conteudo){
    gd_sombra(r,raio,gd_ilha_forma_a);
    if(ajustes_vidro()&&layout_tv_ativo()&&!gv_reg&&!strcmp(screen,"opcoes")&&gd_doca_opcoes_movendo()){
      if(!gfx_vidro_fosco_efetivo())gd_cor(r,raio,NV_C_FLOW00_HERO_SCRIM_90,gd_ilha_forma_a);
      gfx_material_tv_regional(r,raio/r.h,GFX_MAT_MODAL,gd_ilha_forma_a,0);
      gd_cor(r,raio,NV_C_GLASS_MODAL,gd_ilha_forma_a);
    }else gd_material(r,raio,GFX_VIDRO_DENS_MODAL,gd_ilha_forma_a);
    /* Traco $stroke-soft da folha (jI4gr, XJX0A, DEMJa). */
    if(r.h>0)gfx_anel(r,raio/r.h,1,GFX_TOK_RGB(NV_C_STROKE_SOFT),GFX_TOK_A(NV_C_STROKE_SOFT)*gd_ilha_forma_a);
    /* Relogio e avatar sempre visiveis UMA unica vez, sem fade no reduzido. */
    gd_relogio(r.x+r.w,1);
  }
  gd_folha_og=gfx_opacidade_grupo;gfx_opacidade_grupo=gd_folha_og*gd_ilha_a;
  /* O conteudo fica dentro da forma enquanto ela cresce ou encolhe (T5). */
  gd_folha_clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);gd_folha_recorta=1;
  gd_tx(GD_TITLE,tit,NV_C_GLASS_FG,fx+GD_PAD,47,efw>220.0f?efw-220.0f:120.0f);
  gd_cor((GfxRect){fx,97,efw,1},0,NV_C_GLASS_DIVIDER,1);
  return alvo;
}
static GfxRect gd_folha_corpo(float h,const char *titulo){
  return gd_folha_corpo_w(640,(int)(h+0.5f),titulo);
}
static void gd_folha_fim(void){
  if(gd_folha_recorta){gfx_recorte_voltar(gd_folha_clip);gd_folha_recorta=0;}
  gfx_opacidade_grupo=gd_folha_og;
}

/* G-04 · Opcoes do Guia: filtros (os chips do antigo rodape), grade e fontes. */
static int gd_filtro_cat(const char *chave){
  for(int i=0;i<gv_cats;i++){const char *ic=gv_cat_icone(gv_cat[i]);
    if(!strcmp(chave,"sport")&&!strcmp(ic,"aj_trophy"))return i;
    if(!strcmp(chave,"film")&&!strcmp(ic,"aj_film"))return i;}
  return -1;
}
static float gd_aj_rolar,gd_aj_rolar_v;
/* Posicao (sem rolagem) e altura de cada controle de Opcoes, do quadro
 * anterior: a rolagem revela o foco a partir da altura REAL do conteudo
 * (o numero de fontes muda a lista). */
static float gd_op_y[40+GD_OP_FONTE_MAX],gd_op_h[40+GD_OP_FONTE_MAX],gd_op_fim;
#ifdef NV_TOUCH_UI
static ToqueRolagem gd_op_touch;
static int gd_op_rolar_toque(const PonteiroRolagem *e){return !strcmp(screen,"opcoes")&&toquerol_evento(&gd_op_touch,e);}
#endif
static int gd_op_indice(int id){
  if(id>=5100&&id<5140)return id-5100;
  if(id>=GD_OP_FONTE_ID&&id<GD_OP_FONTE_ID+GD_OP_FONTE_MAX)return 40+id-GD_OP_FONTE_ID;
  return -1;
}
static void gd_op_marca(int id,float y,float h){int i=gd_op_indice(id);if(i>=0){gd_op_y[i]=y+gd_aj_rolar;gd_op_h[i]=h;}}
/* Contagens de cobertura EPG por origem (G-04 e G-15), com cache curto. */
static void gd_epg_resumo(int *com_out,int *tot_out,int *pv_out,int *pu_out,int *ma_out){
  GuiaFonteSaude f;int com=0,tot=0;
  for(int i=0;guia_fonte_saude(i,&f);i++){com+=f.comGuia;tot+=f.canais;}
  static unsigned rev_c;static int tot_c,carr_c,pv_c,pu_c,ma_c,ok_c;
  static Uint32 t_c;static char tela_c[48];
  unsigned rev=epg_revisao();int carr=guia_epg_carregando();Uint32 agora=SDL_GetTicks();
  if(!ok_c||rev!=rev_c||tot!=tot_c||carr!=carr_c||agora-t_c>=500||strcmp(tela_c,screen)){
    int pv=0,pu=0,ma=0;
    if(!carr){
      const char *id;
      for(int i=0;guia_canal_campos(i,&id,NULL,NULL,NULL,NULL);i++){
        int t=guia_canal_epg_tier(id,NULL,0);
        if(t==EPG_TIER_PROVEDOR)pv++;else if(t==EPG_TIER_PUBLICO)pu++;else if(t==EPG_TIER_MANUAL)ma++;
      }
    }else{
      for(int i=0;i<gv_n;i++){
        int t=guia_canal_epg_tier(gv_ch[i].id,NULL,0);
        if(t==EPG_TIER_PROVEDOR)pv++;else if(t==EPG_TIER_PUBLICO)pu++;else if(t==EPG_TIER_MANUAL)ma++;
      }
    }
    rev_c=rev;tot_c=tot;carr_c=carr;pv_c=pv;pu_c=pu;ma_c=ma;ok_c=1;t_c=agora;
    snprintf(tela_c,sizeof tela_c,"%s",screen);
  }
  if(com_out)*com_out=com;if(tot_out)*tot_out=tot;
  if(pv_out)*pv_out=pv_c;if(pu_out)*pu_out=pu_c;if(ma_out)*ma_out=ma_c;
}
typedef struct{int id;const char *t,*i;int sel;}GdChip;
static void gd_opcoes_folha(void){
  float H=864;
  gd_folha_corpo(H,i18n("Opções do Guia"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  float top=98,bot=GD_ILHA_Y+H-24;
  GfxRecorteAnt clip=gfx_recorte_dentro(GD_FOLHA_X,top,GD_FOLHA_W,bot-top);
  float limite=fmaxf(0,gd_op_fim+24-bot);
  int revela=1;
#ifdef NV_TOUCH_UI
  toquerol_vincular(&gd_op_touch,(GfxRect){GD_FOLHA_X,top,GD_FOLHA_W,bot-top},1,0,limite,1,&gd_aj_rolar);
  revela=!toquerol_livre(&gd_op_touch);
  if(gv_reg)ponteiro_rolagem(gd_op_rolar_toque);
#endif
  if(revela){
    /* Revela o controle focado inteiro dentro do recorte. */
    float alvo=gd_aj_rolar;
    int fi=gd_op_indice(focus);
    if(fi>=0&&gd_op_h[fi]>0){
      float fy=gd_op_y[fi],fh=gd_op_h[fi];
      if(fy+fh-alvo>bot-12)alvo=fy+fh-(bot-12);
      if(fy-alvo<top+20)alvo=fy-(top+20);
    }
    if(alvo<0)alvo=0;if(alvo>limite)alvo=limite;
    gd_aj_rolar=gv_reduzir_movimento()?alvo:anim_mola2(&gd_aj_rolar_v,gd_aj_rolar,alvo,gv_dt,T21_SCROLL);
  }
  gd_vis_y0=top;gd_vis_y1=bot;
  float y=118-gd_aj_rolar;
  gd_grupo(i18n("Filtros"),x,y);
  int sport=gd_filtro_cat("sport"),film=gd_filtro_cat("film");
  GdChip ch[6]={
    {5100,"Ao vivo","aj_check",!gv_grupo[0]&&!gv_fonte[0]&&!gv_past()},
    {5101,"Favoritos","aj_star",!strcmp(gv_grupo,GV_FAV)},
    {5102,"Rever (guia)","aj_history",gv_past()},
    {5103,"Recentes","aj_clock",!strcmp(gv_grupo,GV_RECENT)},
    {5104,"Esportes","aj_trophy",sport>=0&&!strcmp(gv_grupo,gv_cat[sport])},
    {5105,"Filmes","aj_film",film>=0&&!strcmp(gv_grupo,gv_cat[film])}};
  for(int r=0;r<2;r++){float cx=x;
    for(int k=r*3;k<r*3+3;k++){
      const char *ic=ch[k].sel?"aj_check":ch[k].i;
      gd_op_marca(ch[k].id,y+31+r*68,56);
      cx+=gd_pilula(ch[k].id,ic,gd_ctx(ch[k].t),cx,y+31+r*68,56,ch[k].sel)+12;
    }}
  y+=167;
  gd_grupo(i18n("Grade"),x,y);
  gd_op_marca(5110,y+31,64);gd_op_marca(5111,y+107,64);
  gd_linha(5110,"aj_layers",i18n("Altura da dock"),i18n("Baixa mostra o programa; alta, mais canais"),i18n(gd_doca_alta?"Alta":"Baixa"),x,y+31,w);
  gd_linha(5111,"aj_calendar-days",i18n("Período"),i18n("Programação exibida"),i18n(ajustes_guia_dias()==7?"7 dias":ajustes_guia_dias()==3?"3 dias":"1 dia"),x,y+107,w);
  y+=183;
  gd_grupo(i18n("Fontes"),x,y);y+=31;
  GuiaFonteSaude f;
  for(int i=0;i<GD_OP_FONTE_MAX&&guia_fonte_saude(i,&f);i++){
    if(!guia_fonte_ligada(i))continue;
    char sub[160];long min=f.atualizada?(long)((time(NULL)-(time_t)f.atualizada)/60):-1;
    if(min>=0)snprintf(sub,sizeof sub,i18n("%s canais · sincronizado há %ld min"),gd_int(f.canais),min);
    else snprintf(sub,sizeof sub,i18n(f.canais==1?"%s canal":"%s canais"),gd_int(f.canais));
    const char *st=f.saude==LTV_SAUDE_FORA?i18n("Falha"):f.deCache?i18n("Salva"):i18n("Sincronizada");
    gd_op_marca(GD_OP_FONTE_ID+i,y,64);gd_linha(GD_OP_FONTE_ID+i,"aj_radio-tower",f.nome,sub,st,x,y,w);y+=76;
  }
  {int com=0,tot=0,pv=0,pu=0,ma=0;
   gd_epg_resumo(&com,&tot,&pv,&pu,&ma);
   int sum=pv+pu+ma;char sub[160];
   if(sum)snprintf(sub,sizeof sub,i18n("Provedor %d%% · Público %d%% · Manual %d%%"),pv*100/sum,pu*100/sum,ma*100/sum);
   else snprintf(sub,sizeof sub,i18n("%d de %d canais com guia"),com,tot);
   gd_op_marca(5130,y,64);gd_linha(5130,"aj_activity",i18n("Saúde do EPG"),sub,i18n(tot&&com*2>=tot?"Saudável":"Parcial"),x,y,w);y+=76;}
  gd_op_marca(5131,y,64);gd_linha(5131,"aj_settings-2",i18n("Gerenciar fontes"),i18n("M3U, Xtream e XMLTV"),gd_seta,x,y,w);y+=76;
  {char sub[96];snprintf(sub,sizeof sub,i18n("%d agendadas · %d salvas"),dvr_listar_agendados(NULL,0),dvr_listar_gravacoes(NULL,0));
   gd_op_marca(5132,y,64);gd_linha(5132,"aj_circle-dot",i18n("Gravações"),sub,gd_seta,x,y,w);y+=76;}
  gd_op_marca(5133,y,64);gd_linha(5133,"aj_smartphone",i18n("Editar canais pelo celular"),i18n("Renomeie, oculte e reordene canais"),gd_seta,x,y,w);y+=76;
  gd_op_marca(5134,y,64);gd_linha(5134,"aj_sliders-horizontal",i18n("Mais opções da grade"),i18n("Prévia, vidro, controle parental e diagnóstico"),gd_seta,x,y,w);
  gd_op_fim=y+64+gd_aj_rolar;
  gd_vis_y0=-1e9f;gd_vis_y1=1e9f;
  gfx_recorte_voltar(clip);
  gd_folha_fim();
}
/* G-14 · Opcoes do canal (OK longo): 7 acoes da prancha R5FjPw; Vincular EPG abre G-05. */
static void gd_canal_folha(void){
  GVCh *c=gv_canal_focado_ou_primeiro();
  char disp[160],tt[200],sub[200],fn[80];
  const char *nd=c?gv_nome_disp(c,disp,sizeof disp):"";
  if(c)snprintf(tt,sizeof tt,"%d %s",c->num,nd);else tt[0]=0;
  gd_folha_corpo_w(640,560,tt);
  if(!c){gd_folha_fim();return;}
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  const char *trot=tier==EPG_TIER_PROVEDOR?"Provedor":tier==EPG_TIER_PUBLICO?"EPG público":tier==EPG_TIER_MANUAL?"Manual":"Sem grade";
  if(fn[0]&&strcmp(fn,i18n(trot)))snprintf(sub,sizeof sub,"%s · %s · %s",i18n("EPG"),i18n(trot),fn);
  else snprintf(sub,sizeof sub,"%s · %s",i18n("EPG"),i18n(trot));
  gd_tx(GD_BODY,sub,NV_C_GLASS_FG_88,x,118,w);
  gd_linha(1920,"aj_star",i18n(c->fav?"Remover dos favoritos":"Adicionar aos favoritos"),NULL,NULL,x,155,w);
  gd_linha(1921,"aj_pencil",i18n("Editar nome do canal"),NULL,NULL,x,206,w);
  snprintf(sub,sizeof sub,i18n("%s · trocar a fonte da programação"),i18n(trot));
  gd_linha(1923,"aj_calendar",i18n("Vincular canal EPG"),sub,NULL,x,257,w);
  gd_linha(1924,"aj_search",i18n("Buscar logo do canal"),NULL,NULL,x,329,w);
  gd_linha(1925,"aj_folders",i18n("Adicionar à pasta"),NULL,NULL,x,380,w);
  /* O mesmo programa que o OK marca (gv_activate): o focado se ainda nao
   * comecou, senao o proximo do canal. */
  time_t now=time(NULL);EpgProg *p=gv_prog(c),nx;char hi[16];
  if(!p||p->ini<=now)p=guia_programa_proximo(c->id,now,0,&nx)&&nx.ini>now?&nx:NULL;
  if(p){gd_hora(p->ini,hi,sizeof hi);snprintf(sub,sizeof sub,"%s · %s",p->titulo,hi);}else snprintf(sub,sizeof sub,"%s",i18n("Sem programação"));
  gd_linha(1926,"aj_bell",i18n("Criar lembrete"),sub,NULL,x,431,w);
  {EpgProg *g=gv_prog(c);
   int ok=dvr_suportado(NULL,0),grav=ok&&g&&dvr_agendado(c->id,g->ini);
   if(!ok)snprintf(sub,sizeof sub,"%s",i18n("Indisponível nesta TV"));
   else if(g){gd_hora(g->fim,hi,sizeof hi);snprintf(sub,sizeof sub,i18n("%s · até %s"),g->titulo,hi);}
   else snprintf(sub,sizeof sub,"%s",i18n("Gravar 1h agora"));
   gd_linha(1916,"aj_circle-dot",i18n(grav?"Cancelar gravação":"Gravar programa"),sub,NULL,x,503,w);}
  gd_folha_fim();
}

/* G-05 · Vincular canal EPG: fonte atual, escolha manual (ou busca/voltar) e mais. */
static int gd_epg_pct[3];
static void gd_vincular_folha(void){
  GVCh *c=gv_canal_focado_ou_primeiro();
  char disp[160],limpo[160],fn[80],buf[260];
  if(c){guia_nome_limpo(c->nome,limpo,sizeof limpo);
    gv_epg_nsug=epg_sugerir_pct(limpo[0]?limpo:c->nome,gv_epg_sug,gd_epg_pct,3);
    if(!gv_epg_nsug)gv_epg_nsug=epg_sugerir_pct(c->nome,gv_epg_sug,gd_epg_pct,3);}
  /* Altura do conteudo: sugestoes ou fallback (busca manual + retorno) e 24 px. */
  float ymais=334+(gv_epg_nsug?gv_epg_nsug*80.0f:134.0f);
  gd_folha_corpo_w(640,(int)(c?ymais+35+144+24-GD_ILHA_Y:300),i18n("Vincular canal EPG"));
  if(!c){gd_folha_fim();return;}
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  const char *nd=gv_nome_disp(c,disp,sizeof disp);
  snprintf(buf,sizeof buf,i18n("%s · canal %d. Escolha de onde vem a programação deste canal."),nd,c->num);
  txt_bloco(GD_BODY,buf,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,118,w,25,1,2);
  gd_grupo(i18n("Fonte atual"),x,184);
  int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  const char *trot=tier==EPG_TIER_PROVEDOR?"Provedor":tier==EPG_TIER_PUBLICO?"EPG público":tier==EPG_TIER_MANUAL?"Manual":"Sem grade";
  {EpgProg pa;char hi[16];
   if(guia_programa_agora(c->id,time(NULL),&pa)&&pa.titulo){gd_hora(pa.ini,hi,sizeof hi);snprintf(buf,sizeof buf,"%s · %s %s",fn[0]?fn:i18n(trot),hi,pa.titulo);}
   else snprintf(buf,sizeof buf,"%s",fn[0]?fn:i18n(trot));
   gd_linha(0,"aj_radio-tower",i18n(trot),buf,i18n("Em uso"),x,219,w);}
  gd_grupo(i18n("Escolha manual"),x,299);
  if(gv_epg_nsug>0){
    for(int i=0;i<gv_epg_nsug&&i<3;i++){
      int ep=gv_epg_sug[i];const char *ef=epg_canal_fonte(ep);int prov=ef&&ef[0];
      const char *nm=epg_canal_nome(ep)[0]?epg_canal_nome(ep):epg_canal_id(ep);
      char rot[200];snprintf(rot,sizeof rot,"%s (%s)",nm,prov?i18n("Provedor"):gd_ctx("Público (guia)"));
      snprintf(buf,sizeof buf,i18n("%s · %d%% de correspondência"),prov?ef:i18n("EPG aberto"),gd_epg_pct[i]);
      gd_linha(5141+i,prov?"aj_radio-tower":"aj_globe",rot,buf,NULL,x,334+i*80.0f,w);
    }
  }else{
    gd_tx(GD_CAP,i18n("Nenhuma sugestão na grade carregada"),NV_C_GLASS_FG_66,x+20,334,w-40);
    gd_linha(5140,"aj_search",i18n("Buscar canal"),NULL,NULL,x,362,w);
    gd_linha(5146,"pl_chevron-left",i18n("Voltar"),NULL,NULL,x,413,w);
  }
  gd_grupo(i18n("Mais"),x,ymais);
  gd_linha(5144,"aj_rotate-ccw",i18n("Restaurar automático"),i18n("Volta para o Provedor"),NULL,x,ymais+35,w);
  gd_linha(5145,"aj_eye-off",i18n("Desativar grade"),i18n("O canal fica sem programação"),NULL,x,ymais+115,w);
  gd_folha_fim();
}

/* G-15 · Saude do EPG: fontes ativas paginadas em 1970..1974 (sem colidir com 1975). */
#define GD_SAUDE_PAG 5
#define GD_SAUDE_MAX 64
typedef struct{int tipo,fonte_idx,falha_ou_cache;char tit[128],sub[200];}GdSaudeItem;
static GdSaudeItem gd_saude_itens[GD_SAUDE_MAX];
static int gd_saude_total,gd_saude_pag;
static void gd_saude_montar(void){
  int tot=0,pv=0,pu=0,ma=0;
  gd_epg_resumo(NULL,&tot,&pv,&pu,&ma);
  gd_saude_total=0;
  int n_prov=0;GuiaFonteSaude f={0};
  for(int i=0;guia_fonte_saude(i,&f);i++){
    if(!guia_fonte_ligada(i))continue;
    char norm[128]="";
    if(f.nome&&f.nome[0])busca_normalizar(f.nome,norm,sizeof norm);
    if(strstr(norm,"iptv-org")||strstr(norm,"epg publico")||!strcmp(norm,"manual"))continue;
    n_prov++;
  }
  for(int i=0;guia_fonte_saude(i,&f)&&gd_saude_total<GD_SAUDE_MAX-2;i++){
    if(n_prov>0&&!guia_fonte_ligada(i))continue;
    char norm[128]="";
    if(f.nome&&f.nome[0])busca_normalizar(f.nome,norm,sizeof norm);
    if(strstr(norm,"iptv-org")||strstr(norm,"epg publico")||!strcmp(norm,"manual"))continue;
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=0;it->fonte_idx=i;
    it->falha_ou_cache=(f.saude==LTV_SAUDE_FORA||f.deCache);
    snprintf(it->tit,sizeof it->tit,"%s",(f.nome&&f.nome[0])?f.nome:i18n("Provedor"));
    const char *st=f.saude==LTV_SAUDE_CARREGANDO?"Carregando…":f.saude==LTV_SAUDE_FORA?"Falha na conexão":f.deCache?"lista guardada":"Atualizado";
    int c_com=(n_prov<=1&&pv>0)?pv:f.comGuia;
    int c_tot=(n_prov<=1&&tot>0)?tot:f.canais;
    snprintf(it->sub,sizeof it->sub,i18n("%s de %s com guia · %s"),gd_int(c_com),gd_int(c_tot),i18n(st));
    if(n_prov==0)break;
  }
  if(gd_saude_total==0){
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=0;it->fonte_idx=-1;
    snprintf(it->tit,sizeof it->tit,"%s",i18n("Provedor"));
    snprintf(it->sub,sizeof it->sub,i18n("%s de %s com guia · %s"),gd_int(pv),gd_int(tot),i18n("Atualizado"));
  }
  if(gd_saude_total<GD_SAUDE_MAX){
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=1;it->fonte_idx=-1;
    const char *st_pub=guia_epg_carregando()?"Carregando…":"Atualizado";
    snprintf(it->tit,sizeof it->tit,"%s",i18n("EPG público (iptv-org)"));
    snprintf(it->sub,sizeof it->sub,i18n("%s de %s canais com guia · %s"),gd_int(pu),gd_int(tot),i18n(st_pub));
  }
  if(gd_saude_total<GD_SAUDE_MAX){
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=2;it->fonte_idx=-1;
    snprintf(it->tit,sizeof it->tit,"%s",i18n("Manual"));
    snprintf(it->sub,sizeof it->sub,i18n(ma==1?"%s canal vinculado · lista salva":"%s canais vinculados · lista salva"),gd_int(ma));
  }
  int pag_max=gd_saude_total>0?(gd_saude_total-1)/GD_SAUDE_PAG:0;
  if(gd_saude_pag<0)gd_saude_pag=0;
  if(gd_saude_pag>pag_max)gd_saude_pag=pag_max;
}
static void gd_saude_folha(void){
  gd_saude_montar();
  int ini=gd_saude_pag*GD_SAUDE_PAG;
  int vis=gd_saude_total-ini;if(vis>GD_SAUDE_PAG)vis=GD_SAUDE_PAG;if(vis<1)vis=1;
  float H=159+(float)vis*105.0f+72+19+24-GD_ILHA_Y;
  gd_folha_corpo_w(640,(int)(H+0.5f),i18n("Saúde do EPG"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD,y=159;
  gd_tx(GD_BODY,i18n("Provedor · Público · Manual"),NV_C_GLASS_FG_88,x,118,w);
  float bw=gd_pilula_w("aj_rotate-cw",i18n("Recarregar EPG"),56);
  for(int k=0;k<vis&&ini+k<gd_saude_total;k++){
    const GdSaudeItem *it=&gd_saude_itens[ini+k];
    gd_tx(GD_BODYL,it->tit,NV_C_GLASS_FG,x+20,y+12,w-bw-40);
    gd_tx(GD_CAP,it->sub,NV_C_GLASS_FG_66,x+20,y+41,w-bw-40);
    gd_pilula(1970+k,"aj_rotate-cw",i18n("Recarregar EPG"),x+w-8-bw,y+8,56,0);
    gd_cor((GfxRect){x,y+88,w,1},0,NV_C_GLASS_DIVIDER,1);
    y+=105;
  }
  float bx=x;
  bx+=gd_pilula(1975,"aj_plus",i18n("Adicionar XMLTV"),bx,y,56,0)+12;
  if(gd_saude_pag>0)bx+=gd_pilula(1976,"aj_arrow-left",i18n("Anterior"),bx,y,56,0)+12;
  if(ini+vis<gd_saude_total)gd_pilula(1977,"aj_chevron-right",i18n("Próximo"),bx,y,56,0);
  gd_tx(GD_CAP,i18n("O guia atual continua se a verificação falhar"),NV_C_GLASS_FG_66,x,y+72,w);
  gd_folha_fim();
}

/* G-08 · Buscar: campo, resultados com geracao anti-resposta-tardia, Limpar busca, Voz e Celular. */
typedef struct{int tipo;char id[96],nome[140],sub[200];time_t ini;int num;unsigned gen;}GdAchado;
static GdAchado gd_achados[5];static int gd_nachados,gd_nach_canais;static char gd_achou_q[140];
static int gd_busca_fase,gd_busca_pos,gd_busca_completa=1;
static unsigned gd_busca_canais_rev,gd_busca_epg_rev,gd_busca_gen;static time_t gd_busca_minuto,gd_busca_agora;
static void gd_busca_invalidar(void){
  gd_busca_gen++;
  gd_nachados=gd_nach_canais=gd_busca_fase=gd_busca_pos=0;
  gd_achou_q[0]=0;
  gd_busca_completa=!query[0];
}
/* A busca percorre todo o inventario em fatias por quadro, como o indice do
 * Spotlight: canais em lotes maiores, programas em lotes de 32 para nao
 * congelar a navegacao em listas grandes. Resultados parciais aparecem logo;
 * "Nada encontrado" so vale quando a varredura termina. */
static void gd_buscar(void){
  time_t agora=time(NULL),minuto=agora/60;
  unsigned cr=guia_busca_revisao(),er=epg_revisao();
  if(strcmp(gd_achou_q,query)||cr!=gd_busca_canais_rev||er!=gd_busca_epg_rev||
     (gd_busca_completa&&minuto!=gd_busca_minuto)){
    gd_busca_gen++;
    snprintf(gd_achou_q,sizeof gd_achou_q,"%s",query);
    gd_nachados=gd_nach_canais=gd_busca_fase=gd_busca_pos=0;
    gd_busca_completa=!query[0];gd_busca_canais_rev=cr;gd_busca_epg_rev=er;
    gd_busca_minuto=minuto;gd_busca_agora=agora;
  }
  if(gd_busca_completa)return;
  unsigned gen_lote=gd_busca_gen;
  char q[160];busca_normalizar(query,q,sizeof q);
  const char *id,*nome;time_t now=gd_busca_agora;
  Uint32 inicio=SDL_GetTicks();
  /* Sem relogio confiavel nos testes, o limite de quatro lotes mantem cada
   * chamada finita. Na TV o teto de 2 ms costuma cortar antes. */
  for(int lote=0;lote<4&&!gd_busca_completa&&gen_lote==gd_busca_gen;lote++){
    if(!gd_busca_fase){
      int fim=gd_busca_pos+256;
      for(;gd_busca_pos<fim&&gd_nach_canais<2&&guia_canal_regra_campos(gd_busca_pos,NULL,NULL,NULL,NULL,NULL);gd_busca_pos++){
        int i=gd_busca_pos;
        if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL))continue;
        char rot[192],n[192];snprintf(rot,sizeof rot,"%d %s",gv_num_de(i),nome);busca_normalizar(rot,n,sizeof n);
        if(!strstr(n,q))continue;
        GdAchado *a=&gd_achados[gd_nachados++];memset(a,0,sizeof *a);a->tipo=SPOT_TV_CANAL;a->num=gv_num_de(i);a->gen=gen_lote;
        {char nn[140];snprintf(a->id,sizeof a->id,"%s",id);snprintf(a->nome,sizeof a->nome,"%s",guia_nome_tela(nome,nn,sizeof nn));}
        EpgProg pa;
        const char *qq=gv_quali(nome);
        if(guia_programa_agora(id,now,&pa)&&pa.titulo)snprintf(a->sub,sizeof a->sub,i18n("Canal %d · %s · agora: %s"),a->num,qq[0]?qq:"TV",pa.titulo);
        else snprintf(a->sub,sizeof a->sub,i18n("Canal %d"),a->num);
        gd_nach_canais++;
      }
      if(gd_nach_canais>=2||!guia_canal_regra_campos(gd_busca_pos,NULL,NULL,NULL,NULL,NULL)){gd_busca_fase=1;gd_busca_pos=0;}
    }else{
      int fim=gd_busca_pos+32;
      for(;gd_busca_pos<fim&&gd_nachados<5&&guia_canal_regra_campos(gd_busca_pos,NULL,NULL,NULL,NULL,NULL);gd_busca_pos++){
        int i=gd_busca_pos;
        if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL))continue;
        EpgProg ps[2];int np=0;
        if(guia_programa_agora(id,now,&ps[np])&&ps[np].titulo)np++;
        if(guia_programa_proximo(id,now,0,&ps[np])&&ps[np].titulo)np++;
        for(int k=0;k<np&&gd_nachados<5;k++){
          char t[260];busca_normalizar(ps[k].titulo,t,sizeof t);
          if(!strstr(t,q))continue;
          GdAchado *a=&gd_achados[gd_nachados++];memset(a,0,sizeof *a);a->tipo=SPOT_TV_PROGRAMA;a->ini=ps[k].ini;a->gen=gen_lote;
          snprintf(a->id,sizeof a->id,"%s",id);snprintf(a->nome,sizeof a->nome,"%s",ps[k].titulo);
          char nb[140],nn[140],hi[16],hf[16];snprintf(nn,sizeof nn,"%s",guia_nome_tela(nome,nb,sizeof nb));gd_hora(ps[k].ini,hi,sizeof hi);gd_hora(ps[k].fim,hf,sizeof hf);
          if(ps[k].ini<=now)snprintf(a->sub,sizeof a->sub,i18n("%s · %s – %s · ao vivo"),nn,hi,hf);
          else snprintf(a->sub,sizeof a->sub,"%s · %s – %s",nn,hi,hf);
        }
      }
      if(gd_nachados>=5||!guia_canal_regra_campos(gd_busca_pos,NULL,NULL,NULL,NULL,NULL))gd_busca_completa=1;
    }
    if(SDL_GetTicks()-inicio>=2)break;
  }
}
static void gd_busca_folha(void){
  gd_buscar();
  int n=gd_nachados;
  int sem_res=!n&&query[0]&&gd_busca_completa;
  /* Altura do conteudo: campo, grupos, linhas, Limpar busca (se vazio), Voz/Celular e 24 px. */
  float H=198+(gd_nach_canais?35.0f:0)+(n>gd_nach_canais?35.0f:0)+n*80.0f+(!n&&query[0]?35.0f:0)+(sem_res?68.0f:0)+56+24-GD_ILHA_Y;
  gd_folha_corpo_w(640,(int)(H+0.5f),i18n("Buscar"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  GfxRect campo={x,118,w,64};
  int f=gv_btn_foc(5150);
  if(f)gd_papel_foco(gv_foco_folha(campo),NV_R_TILE,1);
  else gd_cor(campo,NV_R_TILE,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
  unsigned c_ink=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG;
  unsigned c_ph=f?NV_C_GLASS_TINTA:NV_C_GLASS_FG_66;
  gd_icone("aj_search",x+20,138,24,c_ink);
  float tw=gd_tx(GD_BODYL,query[0]?query:gd_ctx("Canais e programas (guia)"),query[0]?c_ink:c_ph,x+56,137,w-80);
  if(f&&query[0]){float pisca=gv_reduzir_movimento()?1:.55f+.45f*sinf(SDL_GetTicks()/180.0f);gd_cor((GfxRect){x+56+tw+12,136,2,28},0,c_ink,pisca);}
  gd_alvo(5150,campo.x,campo.y,campo.w,campo.h);
  float y=198;
  if(gd_nach_canais){gd_grupo(i18n("Canais"),x,y);y+=35;}
  for(int i=0;i<n;i++){
    if(i==gd_nach_canais&&i<n){gd_grupo(i18n("Programas"),x,y);y+=35;}
    GdAchado *a=&gd_achados[i];
    const char *ic=a->tipo==SPOT_TV_CANAL?"aj_tv":a->ini<=time(NULL)?"aj_radio":"aj_calendar";
    gd_linha(5151+i,ic,a->nome,a->sub,NULL,x,y,w);y+=80;
  }
  if(!n&&query[0]){gd_tx(GD_CAP,i18n(gd_busca_completa?"Nada encontrado":"Carregando…"),NV_C_GLASS_FG_66,x,y,w);y+=35;}
  if(sem_res){gd_pilula(5158,"aj_x",i18n("Limpar busca"),x,y,56,0);y+=68;}
  float bx=x;
  bx+=gd_pilula(5156,"aj_mic",i18n("Voz"),bx,y,56,0)+12;
  gd_pilula(5157,"aj_smartphone",i18n("Usar o celular"),bx,y,56,0);
  gd_folha_fim();
}

/* D-04a..d e D-08 extraidos para src/guiav5_dvr_comp.inc. */
static void gd_edremoto_folha(void);

/* G-07 · Ir para canal: 540 x 80 numa linha, borda $stroke-soft, fio 2 px de 2 s. */
static void gd_ircanal(void){
  GfxRect alvo={GD_ILHA_R-GD_IRCANAL_W,GD_ILHA_Y,GD_IRCANAL_W,GD_IRCANAL_H};
  GfxRect r=gd_ilha_rect(alvo);
  float raio=(float)f05_mix(GD_CAPS_H*.5,40.0,gd_ilha_k);
  gd_sombra(r,raio,gd_ilha_forma_a);
  gd_material(r,raio,GFX_VIDRO_DENS_MODAL,gd_ilha_forma_a);
  if(r.h>0)gfx_anel(r,raio/r.h,1.0f,GFX_TOK_RGB(NV_C_STROKE_SOFT),GFX_TOK_A(NV_C_STROKE_SOFT)*gd_ilha_forma_a);
  gd_relogio(r.x+r.w,1);
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*gd_ilha_a;
  GfxRecorteAnt clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);
  const char *id=NULL,*nome=NULL;int alvoi=gv_numero_alvo(&id,&nome);
  float x=alvo.x+16;
  gd_cor((GfxRect){x,40,48,48},24,alvoi>=0?NV_C_EO_TEXT:NV_C_GLASS_SEG,1);
  if(alvoi>=0){const char *logo=NULL;guia_canal_campos(alvoi,NULL,NULL,&logo,NULL,NULL);
    if(logo&&logo[0])guia_logo_desenhar(logo,nome,(GfxRect){x+7,47,34,34},34,34,0,1);
    else{char ini[8],nn[140];gv_iniciais(guia_nome_tela(nome,nn,sizeof nn),ini,sizeof ini);
      gd_tx(GD_BODYL,ini,NV_C_GLASS_TINTA,x+(48-gd_larg(GD_BODYL,ini))*.5f,50,40);}}
  else gd_icone("aj_tv",x+12,52,24,NV_C_GLASS_FG_66);
  x+=62;
  float dw=gd_tx(GD_DISPLAY,gv_numero[0]?gv_numero:"",NV_C_GLASS_FG,x,40,160);
  if(alvoi>=0&&nome){char nb[140];const char *nn=guia_nome_tela(nome,nb,sizeof nb);
    gd_cor((GfxRect){x+dw+12,62,4,4},2,NV_C_GLASS_FG_45,1);
    gd_tx(GD_BODYL,nn,NV_C_GLASS_FG_88,x+dw+28,51,1670+GD_DX-14-(x+dw+28));}
  else if(gv_numero[0]){
    gd_tx(GD_CAP,i18n("Nenhum canal com esse número"),NV_C_GLASS_FG_66,x+dw+16,54,1670+GD_DX-14-(x+dw+16));
  }
  gd_cor((GfxRect){1670+GD_DX,50,1,28},0,NV_C_GLASS_DIVIDER,1);
  /* Fio: 460 px a partir de x+40, esvazia em 2 s desde o ultimo digito. */
  float resta=1;
  if(gv_numero_desde){Uint32 agora=SDL_GetTicks(),el=agora>gv_numero_desde?agora-gv_numero_desde:0;resta=(float)(1.0-f05_sat((double)el/(double)GD_IRCANAL_MS));}
  GfxRect fio={alvo.x+40,alvo.y+70,alvo.w-80,2};
  gd_cor(fio,1,NV_C_EO_GLASS,1);
  gd_cor((GfxRect){fio.x,fio.y,fio.w*resta,2},1,NV_C_GLASS_FG_88,1);
  gfx_recorte_voltar(clip);
  gfx_opacidade_grupo=og;
}

/* V-05 · PIN parental na Ilha 640 px em (1232, 31) pela curva T5. */
static void gd_pin_folha(void){
  GfxRect alvo=gd_folha_corpo_w(640,700,i18n("PIN do perfil"));
  float x=alvo.x+GD_PAD,w=alvo.w-2*GD_PAD;
  int reg_ant=gv_reg;
  gv_reg=!sem_foco;
  gd_icone("aj_lock",x,116,24,NV_C_GLASS_FG);
  gd_tx(GD_BODYL,i18n("Digitar PIN do perfil"),NV_C_GLASS_FG,x+34,114,w-34);
  gd_tx(GD_CAP,i18n("Use o mesmo PIN do perfil."),NV_C_GLASS_FG_66,x,148,w);
  /* Quatro casas do PIN centradas; contraste por preenchimento e borda sem hex literal. */
  size_t plen=strlen(pin_value);
  float slot_w=76.0f,slot_g=16.0f,slots_x=x+(w-(4*slot_w+3*slot_g))*.5f;
  for(int i=0;i<4;i++){
    GfxRect s={slots_x+(float)i*(slot_w+slot_g),178,slot_w,68};
    gd_cor(s,NV_R_CARD,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
    if((size_t)i==plen&&!sem_foco)
      gfx_anel(s,(float)NV_R_CARD/s.h,(float)NV_BORDER_FLOW00_FIELD,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),GFX_TOK_A(NV_C_TEXT_PRIMARY));
    else gfx_anel(s,(float)NV_R_CARD/s.h,1.0f,GFX_TOK_RGB(NV_C_STROKE_SOFT),GFX_TOK_A(NV_C_STROKE_SOFT));
    const char *ch=(size_t)i<plen?"•":"_";
    float cw=gd_larg(GD_TITLE,ch);
    gd_tx(GD_TITLE,ch,NV_C_GLASS_FG,s.x+(s.w-cw)*.5f,s.y+(s.h-gd_caixa(GD_TITLE))*.5f,s.w);
  }
  if(message[0])gd_tx(GD_CAP,message,NV_C_STATUS_RED,x,250,w);
  gd_tx(GD_BODYL,i18n("Desbloqueio temporário"),NV_C_GLASS_FG,x,282,w-190);
  char dur[80];snprintf(dur,sizeof dur,i18n("%d horas"),lease_seconds/3600);
  gd_pilula_caixa(3,NULL,dur,x+w-176,270,176,52,0,1);
  const char *keys[]={"1","2","3","4","5","6","7","8","9","Limpar","0","Excluir"};
  float kw=(w-32.0f)/3.0f;
  for(int i=0;i<12;i++){
    float kx=x+(float)(i%3)*(kw+16.0f),ky=342.0f+(float)(i/3)*64.0f;
    gd_pilula_caixa(20+i,NULL,i18n(keys[i]),kx,ky,kw,52,0,1);
  }
  float aw=(w-16.0f)*.5f;
  gd_pilula_caixa(0,"aj_shield-check",i18n("Confirmar"),x,620,aw,56,0,1);
  gd_pilula_caixa(1,"pl_chevron-left",i18n("Cancelar"),x+aw+16.0f,620,aw,56,0,1);
  gv_reg=reg_ant;
  gd_folha_fim();
}

/* Progresso da ilha via f05_mov.h: abre 320 ms expo, conteudo 120-280 ms;
 * recolhe 180 ms ease-in; reduzido: caixa no lugar e fade 120 ms. */
static void gd_ilha_passo(float t,int abrindo){
  double u=f05_sat((double)t);
  if(gv_reduzir_movimento()){
    gd_ilha_k=1.0f;
    gd_ilha_forma_a=(float)u;
    gd_ilha_a=(float)u;
    return;
  }
  gd_ilha_forma_a=1.0f;
  if(abrindo){
    gd_ilha_k=(float)f05_expo(u);
    gd_ilha_a=(float)f05_ilha_conteudo_alfa(u*F05_DUR_ILHA_ABRIR_MS);
  }else{
    gd_ilha_k=(float)(1.0-f05_ease_in(1.0-u));
    gd_ilha_a=gd_ilha_k;
  }
}
static void gd_ilha_desenhar(const char *s){
  if(!strcmp(s,"numero"))gd_ircanal();
  else if(!strcmp(s,"opcoes"))gd_opcoes_folha();
  else if(!strcmp(s,"canal-opcoes"))gd_canal_folha();
  else if(!strcmp(s,"vincular-epg"))gd_vincular_folha();
  else if(!strcmp(s,"epg-saude"))gd_saude_folha();
  else if(!strcmp(s,"busca-tv"))gd_busca_folha();
  else if(!strcmp(s,"edremoto-tv"))gd_edremoto_folha();
  else if(!strcmp(s,"parental-pin"))gd_pin_folha();
}
