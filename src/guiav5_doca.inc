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
#define GD_ID_VER_TODOS (GD_ID_TODAS+1)
#define GD_ID_CATEGORIA 500000
#define GD_COL_CATEGORIAS 5
#define GD_LIN_CATEGORIAS 9
#define GD_PASSO_CATEGORIAS 76.0f  /* azulejo 64 + vao 12 (G-17) */
#define GD_TOPO_BAIXA 451.0f
#define GD_TOPO_FAIXA 456.0f
#define GD_TOPO_ALTA 147.0f
#define GD_TOPO_CARTOES 568.0f
#define GD_FUNDO 1032.0f
#define GD_PAD 28.0f
#define GD_RAIO ((float)NV_R_PANEL_LG)   /* canto da dock: 32 */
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
#define GD_REL_PAD REL_PAD                /* a capsula do relogio e a do app inteiro (relogiocap.h) */
#define GD_IRCANAL_W 540.0f
#define GD_IRCANAL_H 80.0f
#define GD_T4_MS 500.0f
#define GD_T5_ABRE_MS 320.0f
#define GD_T5_FECHA_MS 180.0f
#define GD_REDUZ_MS 120.0f
#define GD_IRCANAL_MS 2000u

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
/* Largura da pilula: em foco o rotulo passa a 700 e a peca acompanha. */
static float gd_pilula_wf(int id,const char *icone,const char *txt,float h){
  float pad=h>=56?gd_pad_pilula:16.0f;
  return (icone?pad+20+8:pad)+gd_larg_f(txt,id>=0?gv_ff(id):0)+pad;
}
static float gd_pilula_w(const char *icone,const char *txt,float h){return gd_pilula_wf(-1,icone,txt,h);}
static void gd_pilula_caixa(int id,const char *icone,const char *txt,float x,float y,float w,float h,int sel,int centrar){
  float f=id>=0?gv_ff(id):0,ax=x,ay=y;
  TxtEstilo et=f>.5f?GD_BODYL_SEL:GD_BODYL;
  float pad=h>=56?gd_pad_pilula:16.0f;
  GfxRect r=gv_ff_ceder((GfxRect){x,y,w,h},f);x=r.x;y=r.y;
  /* Teclas do PIN (20..31) sao uma grade: crescem no lugar. As outras sao botoes soltos. */
  int tecla=id>=20&&id<32;GfxTransforma pose=gfx_transforma_ler();gv_chute=0;
  if(id>=0){if(tecla)gv_ff_ini(gv_ff_dono(id),id,gv_btn_foc(id),r,MOVF_BOTAO);
    else gv_solto_ini(gv_ff_dono(id),id,gv_btn_foc(id),r,MOVF_BOTAO);}
  if(f<1)gd_cor(r,h*.5f,sel?ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON:ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP,1);
  plrui_pilula_foco(r,f);
  unsigned ink=gd_mistura(NV_C_EO_TEXT,gd_tinta_foco(),gv_ff_tinta(f));
  float tw=gd_larg_f(txt,f);
  float cw=(icone?28.0f:0.0f)+tw;
  float tx=centrar&&cw<w-2*pad?x+(w-cw)*.5f:x+pad;
  if(icone){gv_solto_icone((GfxRect){tx,y+(h-20)*.5f,20,20},icone,GFX_TOK_RGB(ink),GFX_TOK_A(ink));tx+=28;}
  gd_tx(et,txt,ink,tx,y+(h-27)*.5f+(27-gd_caixa(et))*.5f,w-(tx-x)-pad+4+gd_larg(et,txt)-tw);
  gfx_transforma_por(pose);
  if(id>=0)gd_alvo(id,ax,ay,w,h);
}
static float gd_pilula(int id,const char *icone,const char *txt,float x,float y,float h,int sel){
  float w=gd_pilula_wf(id,icone,txt,h);
  gd_pilula_caixa(id,icone,txt,x,y,w,h,sel,0);
  return w;
}
/* Linha de folha: 584 x 67 com apoio 18/500 $text-secondary (G-05, G-08,
 * G-14) ou 43 sem apoio; nas folhas do lote 6 (G-04, D-08) 64, com o apoio em
 * Caption $glass-fg-66 e o estado em Caption $glass-fg-88. */
#define GD_LINHA_H (gd_texto_inter?64.0f:67.0f)
#define GD_LINHA_PASSO 83.0f
/* Estado gd_seta: a linha abre outra tela e mostra o chevron (spec jI4gr). */
static const char gd_seta[]="";
static void gd_linha(int id,const char *icone,const char *rot,const char *apoio,const char *estado,float x,float y,float w){
  float h=apoio&&apoio[0]?GD_LINHA_H:43.0f;
  TxtEstilo ea=gd_texto_inter?GD_CAP:GD_APOIO;
  float f=id?gv_ff(id):0,v=gv_ff_tinta(f),ax=x,ay=y;
  GfxRect r=gv_ff_ceder((GfxRect){x,y,w,h},f);x=r.x;y=r.y;
  GfxTransforma pose=id?gv_ff_afunda(id,r):gfx_transforma_ler();
  gd_papel_foco(r,NV_R_TILE,f);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
  unsigned sub_ink=gd_mistura(gd_texto_inter?NV_C_GLASS_FG_66:NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v);
  unsigned st_ink=gd_mistura(gd_texto_inter?NV_C_GLASS_FG_88:NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v);
  if(icone)gd_icone(icone,x+20,y+(h-24)*.5f,24,ink);
  float ew=estado==gd_seta?46.0f:estado&&estado[0]?gd_larg(ea,estado)+28:0;
  float tw=w-60-20-ew;
  if(h>50){gd_tx(GD_BODYL,rot,ink,x+60,y+8,tw);gd_tx(ea,apoio,sub_ink,x+60,y+37,tw);}
  else gd_tx(GD_BODYL,rot,ink,x+60,y+8,tw);
  if(estado==gd_seta)gd_icone("aj_chevron-right",x+w-20-18,y+(h-18)*.5f,18,st_ink);
  else if(ew>0)gd_tx(ea,estado,st_ink,x+w-20-(ew-28),y+(h-gd_caixa(ea))*.5f,ew);
  gfx_transforma_por(pose);
  if(id)gd_alvo(id,ax,ay,w,h);
}
static void gd_grupo(const char *t,float x,float y){
  if(gd_texto_inter)gd_tx(GD_CAP,t,NV_C_GLASS_FG_66,x,y,560);
  else gd_tx(GD_APOIO,t,NV_C_TEXT_SECONDARY,x,y,560);
}

/* --- relogio e avatar: a mesma linha na capsula, nas folhas e no Ir para canal --- */
/* O relogio do app inteiro (relogiocap.h) a partir da borda direita `dir` da
 * superficie: a hora e o avatar nao saem do lugar quando a capsula vira folha. */
#define GD_REL_YC REL_YC
static const char *gd_rel_hora(void){static char hh[16];hora_tela_t(hh,sizeof hh,time(NULL));return hh;}
static float gd_rel_w(void){return rel_vaga(rel_hora_w(gd_rel_hora()))+REL_COLA;}
static void gd_relogio(float dir,float a){rel_desenhar(dir-REL_PAD,GD_REL_YC,gd_rel_hora(),a);}
static void gd_relogio_cresce(float dir,float k,int fio_depois){(void)k;(void)fio_depois;gd_relogio(dir,1);}
/* Capsula de repouso (lib RPskZ/inTkf): com «Prévia ao vivo · » quando o
 * video toca (previa: sim), so relogio e avatar no VOD e sem video. */
static int gd_vivo_fixture;
static int gd_status_vivo(void){return gv_is(screen)&&!gv_sports()&&gv_total_n>0&&(guia_preview_no_ar()||gd_vivo_fixture);}
#define GD_CAP16 txt_papel_vod(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT)
/* A previa pedida que ainda nao tem imagem: a capsula diz o canal e
 * «Sintonizando…», como a ilha do player na tela cheia. */
static int gd_sintonizando(void){return gv_is(screen)&&!gv_sports()&&gv_total_n>0&&!gd_vivo_fixture&&player_mini_no_guia_ativo()&&!guia_preview_no_ar();}
/* O texto do segmento: o atual e o que sai na troca (fusao no lugar, a largura
 * vai da antiga para a nova). `teto` deixa a fileira de abas em paz. */
typedef struct{char nome[96];int sint;}GDCapsTxt;
static GDCapsTxt gd_caps_txt,gd_caps_ant;static float gd_caps_w0,gd_caps_teto=420;static Uint32 gd_caps_tt;static int gd_caps_troca;
static float gd_caps_nome_w(const GDCapsTxt *t){
  if(!t->nome[0])return 0;
  return fminf(gd_larg(GD_CAP16,t->nome),fmaxf(80,gd_caps_teto-gd_larg(GD_CAP16,"·")-16-gd_larg(GD_CAP16,i18n("Sintonizando…"))));
}
static float gd_caps_tw(const GDCapsTxt *t){
  if(!t->sint)return gd_larg(GD_CAP16,i18n("Prévia ao vivo"));
  float n=gd_caps_nome_w(t);
  return (n>0?n+16+gd_larg(GD_CAP16,"·"):0)+gd_larg(GD_CAP16,i18n("Sintonizando…"));
}
static float gd_caps_seg_w(float tw){return 8+8+tw+12+gd_larg(GD_CAP16,"·")+12;}
static float gd_caps_tk(double ms){return !gd_caps_troca||gv_reduzir_movimento()?1:(float)f05_sat((double)(SDL_GetTicks()-gd_caps_tt)/ms);}
static float gd_vivo_w(void){
  float w=gd_caps_seg_w(gd_caps_tw(&gd_caps_txt)),k=gd_caps_tk(200);
  return k<1?(float)f05_mix(gd_caps_w0,w,f05_bez_y(k,0.22,1.0,0.36,1.0)):w;
}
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
  Uint32 agora=SDL_GetTicks();int sint=gd_sintonizando(),alvo=gd_status_vivo()||sint;
  if(alvo){   /* de saida ele guarda o texto que tinha */
    GDCapsTxt t={.sint=sint};
    if(sint)snprintf(t.nome,sizeof t.nome,"%s",player_titulo_canal());
    if(t.sint!=gd_caps_txt.sint||strcmp(t.nome,gd_caps_txt.nome)){
      float w0=gd_vivo_w();
      gd_caps_troca=gd_caps.ok&&gd_caps_p_em(agora)>.01f;
      gd_caps_w0=w0;gd_caps_tt=agora;gd_caps_ant=gd_caps_txt;gd_caps_txt=t;
    }
  }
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
  float w=GD_REL_PAD+gd_rel_w()+GD_REL_PAD+gd_vivo_w()*gd_caps_p();
  return (GfxRect){GD_CAPS_R-w,GD_CAPS_Y,w,GD_CAPS_H};
}
/* Um texto do segmento na pose final dele: `fim` e a borda esquerda do «·». */
static void gd_caps_texto(const GDCapsTxt *t,float fim,float cy,float a){
  if(a<=.002f)return;
  float x=fim-12-gd_caps_tw(t),y=cy-gd_caixa(GD_CAP16)*.5f,og=gfx_opacidade_grupo;
  gfx_opacidade_grupo=og*a;
  if(t->sint)plrui_respira(x-12,cy,8,SDL_GetTicks(),1);
  else gd_cor((GfxRect){x-16,cy-4,8,8},4,NV_C_STATUS_RED,gd_caps_pulso());
  if(t->sint&&t->nome[0]){
    float n=gd_caps_nome_w(t);
    gd_tx(GD_CAP16,t->nome,NV_C_GLASS_FG,x,y,n+1);x+=n+8;
    x+=gd_tx(GD_CAP16,"·",NV_C_GLASS_FG_45,x,y,20)+8;
  }
  gd_tx(GD_CAP16,i18n(t->sint?"Sintonizando…":"Prévia ao vivo"),NV_C_GLASS_FG_88,x,y,400);
  gfx_opacidade_grupo=og;
}
static int gd_ilha_aberta(void);
static int mv_ilha_aberta(void);
static void gd_capsula_desenhar(void){
  /* Uma so capsula visivel: com aviso ou atividade na ilha global (que pinta
   * no mesmo canto) a de repouso sai, senao o aviso passava por cima do
   * relogio (dono, 17/12/2026). */
  if(gd_ilha_aberta()||(ilha_ocupada()&&!g5ui_cobre_ilha()))return;
  GfxRect r=gd_capsula();float raio=r.h*.5f;
  /* Sombra (0, 6, 18) e superficie D21 do player (plrilha), sem traco (pranchas de 22/12). */
  gfx_sombra_sob((GfxRect){r.x-12,r.y-2,r.w+24,r.h+24},1,0,.5f,GFX_TOK_RGB(NV_C_FLOW00_SHADOW),.42f,r,raio,1);
  {int s=gfx_vidro_sem_aro;gfx_vidro_sem_aro=1;plrui_material_s(r,raio,0,1,1);gfx_vidro_sem_aro=s;}
  float seg=gd_caps_a_em(SDL_GetTicks());
  if(seg>.002f){
    /* O segmento fica na pose final (a partir do relogio) e a borda esquerda
     * da capsula o recorta enquanto ela cresce. */
    float cy=GD_REL_YC,ch=gd_caixa(GD_CAP16),fim=GD_CAPS_R-GD_REL_PAD-gd_rel_w()-12-gd_larg(GD_CAP16,"·"),k=gd_caps_tk(GD_CAPS_SEG_MS);
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*seg;
    GfxRecorteAnt clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);
    if(k<1)gd_caps_texto(&gd_caps_ant,fim,cy,1-k);
    gd_caps_texto(&gd_caps_txt,fim,cy,k);
    gd_tx(GD_CAP16,"·",NV_C_GLASS_FG_45,fim,cy-ch*.5f,20);
    gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
  }
  gd_relogio(r.x+r.w,1);
}

/* --- fundo: o video em tela cheia e o veu que da leitura ao herói ----------- */
/* Harness: a arte declarada no lugar do plano de video (o host nao decodifica). */
static GLuint gd_video_fixture;static float gd_video_fixture_asp=16.0f/9.0f;
/* So pintura: a cena parada (gfx_cena_parada) chama isto todo quadro, sem pintar. */
static void gd_video_pintar(void){
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  int vivo=guia_preview_no_ar();
  /* Esportes e Match Center ficam sobre $glass-bg liso: o video aparece so no
   * quadro da propria pagina, que abre o furo dele por cima. */
  if(!strncmp(gv_overlay()?gv_pagina:screen,"esportes-",9)){gd_cor(tela,0,NV_C_GLASS_BG,1);return;}
#ifdef NV_WEBOS
  if(vivo&&gv_total_n&&gfx_furo_veu_guia(GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95)))return;
  g5_fundo();
#endif
  if(vivo)gfx_furo_raio(tela,0);
  else if(gd_video_fixture&&gv_total_n)gfx_arte_cover(tela,gd_video_fixture,gd_video_fixture_asp,0,0,1);
  else{
    /* Sem video no fundo os dois veus escurecem um preto liso: a mistura fica a
     * no maximo 5 niveis da cor da base, entao uma camada basta. */
    gd_cor(tela,0,NV_C_GLASS_BG,1);return;
  }
  if(!gv_total_n)return;
  /* $flow00-hero-scrim: escuro embaixo e a esquerda, o video livre no alto direito. */
  gfx_rect(tela,0,GFX_VEU_CSS,0,0,1.0f,0,GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_95),GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95));
  gfx_rect(tela,0,GFX_VEU_CSS,0,2,.76f,0,GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_95),1.0f);
}

/* A dock parada sai de uma copia: o vidro e o degrade dela sao os mesmos pixels ate ela
 * andar. Com video, junto com o furo e os veus; sem ele o fundo e so um clear, e a copia
 * e do tamanho da dock. Quem pinta e a cena; o gd_pagina deste quadro (gv_screen) pula o
 * painel, e so ele: a Grade que sai para outra tela redesenha a dock inteira. */
static int gd_doca_na_cena;
static void gd_painel(GfxRect r,float raioPx,int folha,float a);
static void gd_cena_fundo(void *u){(void)u;gd_video_pintar();}
static void gd_cena_doca(void *d){gd_painel(*(GfxRect*)d,GD_RAIO,0,1);}
static void gd_cena_tudo(void *d){gd_video_pintar();gd_cena_doca(d);}
/* O gd_video_pintar e um clear so (cor chapada, ou o furo com o Guia vazio). */
static int gd_fundo_liso(void){return !gv_total_n||(!guia_preview_no_ar()&&!gd_video_fixture);}
static void gd_video(const GfxRect *doca){
  player_mini_guia_preencher(1);
  if(player_mini_no_guia_ativo())player_mini_no_guia(0,0,NV_TELA_W,NV_TELA_H);
  gd_doca_na_cena=doca!=NULL;
  if(doca&&gd_fundo_liso())gfx_cena_parada(GFX_CENA_DOCA,gd_cena_fundo,gd_cena_doca,(void*)doca);
  else if(doca)gfx_cena_parada(GFX_CENA_DOCA,NULL,gd_cena_tudo,(void*)doca);
  else if(guia_preview_no_ar()&&gv_total_n&&strncmp(gv_overlay()?gv_pagina:screen,"esportes-",9))
    gfx_cena_parada(GFX_CENA_FUNDO,NULL,gd_cena_fundo,NULL);
  else gd_video_pintar();
}

/* --- cabecalho: Guia TV + abas + capsula ----------------------------------- */
/* Recuo extra das duas pontas: o VOD (Fluxo 05 V-01) alinha a navegacao na
 * margem 64 da prancha; a Grade fica na 56. */
static float gd_cab_m;
/* gd_cab_fundo declarado em guiav5ui.c: navegacao atras de modal/folha, sem alvos nem capsula. */
/* A capsula anda o que falta da margem 48 da ilha ate a margem do VOD. */
#define GD_CAB_DIR (gd_cab_m>0?gd_cab_m+56.0f-(NV_TELA_W-GD_ILHA_R):0.0f)
/* VM1/Cabecalho: cada aba acende e apaga no lugar (MOVIMENTO.md, regra 1). O
 * foco marca o candidato sem acionar a pagina; a pagina ativa fica com a
 * superficie propria e, com outra aba em foco, so com o traco embaixo. */
static float gd_aba_ativa(int i,int ativa){
  static char dono;return gv_ff_de(&dono,i,i==ativa);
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
  /* Esportes e Match Center (E-01..E-08, C-01..C-08): a mesma fileira 8 px mais
   * a esquerda e 4 px mais alta, abas a cada 12 px. */
  int esp=gv_sports();
  float cy=esp?-4.0f:0.0f,vao=esp?12.0f:18.0f,mg=gd_cab_m;
  if(esp)gd_cab_m=-8.0f;
  gd_tx(GD_TITLE,i18n("Guia de TV"),NV_C_EO_TEXT,56+gd_cab_m,47+cy,180);
  const char *nomes[]={"Grade","Cartões","Esportes","Filmes e séries (guia)"};
  const char *icones[]={"aj_layout-grid","aj_layout-dashboard","aj_activity","aj_film"};
  int ativa=gd_cab_pagina_ativa();
  int candidato=gd_cab_candidato();
  static char tem;float topo=gv_ff_de(&tem,0,candidato>=0),fa[4],fo[4];
  for(int i=0;i<4;i++){fa[i]=gd_aba_ativa(i,ativa);fo[i]=gv_ff_de(gv_ff_dono(1100+i),1100+i,i==candidato);}
  float x=56+gd_cab_m+gd_larg(GD_TITLE,i18n("Guia de TV"))+vao;
  /* Tela estreita (retrato): as abas sem foco nem selecao ficam so no icone
   * para nao invadir a capsula do relogio. Na TV a fileira inteira cabe. */
  float total=x;for(int i=0;i<4;i++)total+=46+gd_larg(GD_BODYL,gd_ctx(nomes[i]))+16+vao;
  gd_caps_teto=fmaxf(80,fminf(420,GD_CAPS_R-GD_REL_PAD-gd_rel_w()-GD_REL_PAD-gd_caps_seg_w(0)-GD_CAB_DIR-16-total));
  int compacta=total>gd_capsula().x-GD_CAB_DIR-16;
  GfxRect abas[4];
  {float ax=x;for(int i=0;i<4;i++){
     float k=fmaxf(fa[i],fo[i]),w=46+gd_larg_f(gd_ctx(nomes[i]),k)+16;
     if(compacta)w=anim_mistura(52,w,k);
     abas[i]=(GfxRect){ax,39+cy,w,51};ax+=w+vao;}}
  int pode_alvo=!gd_cab_fundo&&!sem_foco&&!gd_sem_ponteiro&&!(g&&gv_overlay());
  for(int i=0;i<4;i++){
    const char *t=gd_ctx(nomes[i]);
    float f=fo[i],on=fa[i],k=fmaxf(on,f),ex=gv_edge_x*f,ey=gv_edge_y*f;
    GfxRect r=abas[i];float w=r.w;
    GfxRect s=gv_ff_ceder(r,f);
    GfxTransforma pose=gv_ff_ini(gv_ff_dono(1100+i),1100+i,i==candidato,s,MOVF_BOTAO);
    gd_cor(s,25.5f,ajustes_vidro()?NV_C_GLASS_SEG_ON:gd_cab_m>0?NV_C_SOLID_ROW_FOCUS:NV_C_SOLID_SEG_ON,on*(1-topo));
    plrui_pilula_foco(s,f);
    gd_cor((GfxRect){r.x+16,r.y+r.h-3,fmaxf(12,r.w-32),2},1,NV_C_GLASS_FG_45,on*topo*(1-f));
    unsigned ink=gd_mistura(gd_mistura(NV_C_EO_TEXT_MUTED,NV_C_EO_TEXT,on),gd_tinta_foco(),gv_ff_tinta(f));
    gd_icone(icones[i],x+16+ex,54+cy+ey,20,ink);
    if(!compacta||k>0){
      TxtEstilo e=k>.5f?GD_BODYL_SEL:GD_BODYL;float og=gfx_opacidade_grupo;
      if(compacta)gfx_opacidade_grupo=og*k;
      gd_tx(e,t,ink,x+46+ex,51+cy+ey,compacta?w-56:w-56+gd_larg(e,t)-gd_larg_f(t,k));
      gfx_opacidade_grupo=og;
    }
    gfx_transforma_por(pose);
    if(pode_alvo){
      ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,1100+i,0);
      gv_registra(1100+i,r.x,r.y,r.w,r.h);
    }
    x+=w+vao;
  }
  if(esp)gd_cab_m=mg;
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
/* B(p) arranca rapido e assenta devagar. Lida de tras para a frente a caixa
 * custava a sair e batia no fim: quem chegou a 1 volta pela mesma curva, so que
 * a partir de la. Invertida no meio, refaz o caminho por onde veio. A curva e a mola das
 * folhas e passa meio por cento da ponta: vale para a caixa, a alfa prende em 0..1. */
static double gd_folha_mola(double p){return p>=1?1:f05_ilha_abrir(p*F05_DUR_MORF_MS);}
static double gd_ida_volta(double p,int *volta){
  if(p>=1)*volta=1;else if(p<=0)*volta=0;
  return *volta?1-gd_folha_mola(1-p):gd_folha_mola(p);
}
static double gd_doca_b(void){static int volta;return gd_ida_volta((double)gd_doca_p,&volta);}
static F05Trecho gd_heroi_red_tr={1.0,1.0,F05_DUR_REDUZIDO_MS,F05_DUR_REDUZIDO_MS};
static float gd_lado_alfa,gd_lado_dx;
static float gd_lado_red_t;
/* VM6 A698H: a folha Opcoes encobre apenas a dock. */
static struct {
  float alfa, vel, tempo;   /* tempo: ms desde a ultima troca de sentido */
  int ocultar, reduzido, linha_alta;
} gd_doca_opcoes={.alfa=1,.tempo=1};

static int gd_doca_opcoes_oculta(void){
  if(!layout_tv_ativo()||!strncmp(gv_pagina,"esportes-",9))return 0;
  /* D-04/D-08: a dock e o mudo saem com a folha do editor remoto (nota 8). */
  if(!strcmp(screen,"opcoes")||!strcmp(screen,"edremoto-tv"))return 1;
  for(int i=0;i<gv_npilha;i++)if(!strcmp(gv_pilha[i].nome,"opcoes"))return 1;
  return 0;
}
static int gd_folha_ajuste(const char *s);
static int gd_doca_folha_t5_esconde(const char *s){
  return !strcmp(s,"busca-tv")||!strcmp(s,"canal-opcoes")||!strcmp(s,"vincular-epg")
    ||!strcmp(s,"epg-saude")||gd_folha_ajuste(s);
}
static int gd_doca_t5_oculta_visual(void){
  if(!layout_tv_ativo()||!strncmp(gv_pagina,"esportes-",9))return 0;
  if(gd_doca_folha_t5_esconde(screen))return 1;
  for(int i=0;i<gv_npilha;i++)if(gd_doca_folha_t5_esconde(gv_pilha[i].nome))return 1;
  return 0;
}

static void gd_doca_opcoes_passo(float dt){
  int ocultar=gd_doca_opcoes_oculta(),reduzido=gv_reduzir_movimento();
  if(ocultar&&!gd_doca_opcoes.ocultar&&gd_doca_opcoes.alfa>=1)
    gd_doca_opcoes.linha_alta=gv_zone==0||gv_zone==7||gv_side_open;
  if(ocultar!=gd_doca_opcoes.ocultar||reduzido!=gd_doca_opcoes.reduzido){
    /* Inverter no meio parte da pose e da velocidade de agora. */
    gd_doca_opcoes.tempo=0;gd_doca_opcoes.ocultar=ocultar;gd_doca_opcoes.reduzido=reduzido;
    if(reduzido)gd_doca_opcoes.vel=0;
  }
  gd_doca_opcoes.tempo+=dt*1000;
  float a=gd_doca_opcoes.alfa;
  if(reduzido){   /* sai em 80 ms; volta depois da folha */
    if(ocultar||gd_doca_opcoes.tempo>40)a=anim_clamp(a+(ocultar?-dt:dt)*1000/80,0,1);
  }else{
    a=plrChegaSai(&gd_doca_opcoes.vel,a,!ocultar,dt);
    /* A cauda que ninguem ve nao segura o vidro da dock recalculando. */
    if(!ocultar&&a>.985f)a=1;else if(ocultar&&a<.015f)a=0;
    if(a==0||a==1)gd_doca_opcoes.vel=0;
  }
  gd_doca_opcoes.alfa=a;
}

static int gd_doca_opcoes_movendo(void){
  return gd_doca_opcoes.ocultar||gd_doca_opcoes.alfa<1;
}

static int gd_doca_opcoes_sem_input(void){
  return gd_doca_opcoes.ocultar||gd_doca_opcoes.alfa<PLR_CURVA_PRONTO;
}

static int gd_faixa_i;           /* zona 7: botao focado da faixa */
static int gd_doca_alvo(void){return gd_doca_alta||gv_side_open;}
static void gd_cat_passo(float dt);
static void gd_cart_passo(float dt);static float gd_cart_geo;
static void gd_faixa_passo(float dt);
static void gd_doca_passo(float dt){
  gd_cat_passo(dt);gd_cart_passo(dt);gd_faixa_passo(dt);
  int alvo=gd_doca_alvo();
  int red=gv_reduzir_movimento();
  gd_doca_rampa.p=f05_sat((double)gd_doca_p);
  gd_doca_rampa.dur_ms=F05_DUR_MORF_MS;
  f05_rampa_alvo(&gd_doca_rampa,alvo);
  gd_doca_fade=1.0f;
  if(red){
    double heroi_alvo=alvo&&!gv_cartoes()?0.0:1.0;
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
  {double ha=f05_t4_heroi_alfa(gd_doca_b());
   f05_trecho_iniciar(&gd_heroi_red_tr,ha,ha,0.0);}
}
static float gd_heroi_alfa(void){
  if(gv_reduzir_movimento())return (float)f05_trecho_valor_linear(&gd_heroi_red_tr);
  return anim_mistura((float)f05_t4_heroi_alfa(gd_doca_b()),1,anim_clamp(gd_cart_geo,0,1));
}
/* Faixa dentro da dock: 2 = erro de fonte (grade salva), 1 = Smart Pin. */
static int gv_fonte_falha(GuiaFonteSaude *f);
static GVCh *gd_canal_heroi(void);
/* Smart Pin: o primeiro canal da janela que voce abre sempre e nao fixou. */
static GVCh *gd_sugerido(void){
  for(int i=0;i<gv_n;i++)if(guia_sugerir_fixar(gv_ch[i].id))return &gv_ch[i];
  return NULL;
}
/* Durante o desenho a resposta vale o quadro todo (LT-18): a geometria da dock
 * pergunta dezenas de vezes e a sugestao varre a janela de canais. */
static int gd_faixa_calc(void){
  GuiaFonteSaude f;
  if(gv_cartoes()||gv_sports())return 0;
  if(gv_fonte_falha(&f))return 2;
  return gd_sugerido()?1:0;
}
static int gd_faixa(void){
  if(!gd_faixa_quadro)return gd_faixa_calc();
  if(gd_faixa_quadro<2)gd_faixa_quadro=2+gd_faixa_calc();
  return gd_faixa_quadro-2;
}
/* A faixa chega e sai com a grade aberta: as linhas abrem o vao e o conteudo
 * dela acende no fim; ao sair ele apaga antes de o vao fechar. No reduzido o
 * vao assenta e so o conteudo cruza. Fora do desenho vale a pose final. */
static float gd_faixa_p,gd_faixa_v;static int gd_faixa_tipo;
static void gd_faixa_passo(float dt){
  int f=gd_faixa(),liga=f&&(!gd_faixa_tipo||f==gd_faixa_tipo);
  if(!gv_pag_ult[0]||dt<=0){gd_faixa_p=f?1:0;gd_faixa_v=0;gd_faixa_tipo=f;return;}
  if(liga)gd_faixa_tipo=f;
  if(gv_reduzir_movimento()){
    float passo=dt*1000/(float)F05_DUR_REDUZIDO_MS;
    gd_faixa_p=anim_clamp(gd_faixa_p+(liga?passo:-passo),0,1);gd_faixa_v=0;
  }else gd_faixa_p=plrChegaSai(&gd_faixa_v,gd_faixa_p,liga,dt);
  if(!liga&&gd_faixa_p<=0)gd_faixa_tipo=0;
}
static float gd_faixa_vao(void){
  if(!gd_faixa_quadro||gv_reduzir_movimento())return gd_faixa()?1:0;
  return gd_faixa_p;
}
static float gd_faixa_alfa(void){return gv_reduzir_movimento()?gd_faixa_p:anim_clamp((gd_faixa_p-.65f)/.35f,0,1);}
static int gd_vazio(void){return !gv_total_n&&!gv_sports();}
static float gd_vazio_topo(void){return GD_FUNDO-289.0f;}
/* Altura extra da linha em foco (0 com todas em 68, 1 com a de 106): a dock
 * baixa assenta no conteudo, entao a base sobe 38 px quando o foco sai da
 * grade (G-16) e volta com a mola da propria linha. */
static float gd_linha_k=1;
/* A seta rola a lista antes de o foco chegar na borda: a vizinha ja aparece.
 * Entrar na grade ou baixar a dock nao mexe na lista. */
static int gd_margem;
/* Seta presa: sentido (-1, 1) enquanto as repeticoes chegam. */
static int gd_seg_dir,gd_seg_eixo;static Uint32 gd_seg_ms;
static void gd_segurar(int eixo,int dir){gd_seg_eixo=eixo;gd_seg_dir=dir;gd_seg_ms=SDL_GetTicks();}
static int gd_segura(int eixo){return gd_seg_dir&&gd_seg_eixo==eixo&&SDL_GetTicks()-gd_seg_ms<220?gd_seg_dir:0;}
/* Primeira linha visivel para o foco em `lin`: perto da borda so no fim da
 * lista; com a tecla presa o foco vai para o lado de onde a lista vem. */
static int gd_topo(int topo,int lin,int vis,int n,int margem){
  int lo=lin-vis+1,hi=lin,seg=gd_segura(1);
  if(margem&&vis>=3){lo++;hi--;if(seg>0)lo=hi;else if(seg<0)hi=lo;}
  if(topo<lo)topo=lo;if(topo>hi)topo=hi;
  if(topo>n-vis)topo=n-vis;
  return topo<0?0:topo;
}
/* Mola da lista em linhas. Um passo tem a cadencia de sempre; com a tecla
 * presa a distancia cresce e a mola acompanha, sem a lista ficar para tras. */
static float gd_rolar(float *v,float x,float alvo){
  if(fabsf(alvo-x)>4){x=alvo+(x<alvo?-4:4);}
  return anim_mola2(v,x,alvo,gv_dt,T21_SCROLL+12.0f*fmaxf(0,fabsf(alvo-x)-1));
}
/* Troca de conteudo no mesmo lugar: o antigo sai em 80 ms sobre o novo, que
 * chega na mola do texto. Trocas em sequencia rapida mostram o novo na hora. */
typedef struct{float ms;Uint32 ult;int tem;}GDTroca;
static void gd_troca_bater(GDTroca *t){
  Uint32 a=SDL_GetTicks();
  if(!t->ult||a-t->ult>220){t->ms=0;t->tem=1;}else{t->ms=fmaxf(t->ms,80);t->tem=0;}
  t->ult=a?a:1;
}
static float gd_troca_sai(const GDTroca *t){return t->tem?anim_clamp(1-t->ms/80,0,1):0;}
/* A mola arranca devagar: quando o antigo esta a meio tom o novo mal apareceu. */
static float gd_troca_entra(const GDTroca *t){
  if(!t->ult)return 1;
  return gv_reduzir_movimento()?anim_clamp(t->ms/GD_REDUZ_MS,0,1):anim_curva_mola(t->ms*.001f,(float)NV_MOTION_TEXT_W);
}
/* G-17: «Todas as categorias» cresce da pose atual ate a dock cheia com a
 * mesma rampa da T4. gd_cat_geo leva a caixa, gd_cat_mix cruza o conteudo;
 * no reduzido a caixa assenta e so o conteudo cruza em 120 ms. */
static F05Rampa gd_cat_rampa={0.0,F05_DUR_MORF_MS,0};
static float gd_cat_geo,gd_cat_mix;
static void gd_cat_passo(float dt){
  int alvo=gv_zone==9&&!gv_sports(),red=gv_reduzir_movimento();
  gd_cat_rampa.dur_ms=red?F05_DUR_REDUZIDO_MS:F05_DUR_MORF_MS;
  f05_rampa_alvo(&gd_cat_rampa,alvo);
  f05_rampa_avancar(&gd_cat_rampa,(double)dt*1000.0,0);
  static int volta;double b=gd_ida_volta(gd_cat_rampa.p,&volta);
  gd_cat_mix=(float)(red?gd_cat_rampa.p:f05_sat(b));
  gd_cat_geo=red?(float)alvo:(float)b;
}
/* Grade <-> Cartoes: a dock e uma so, com heroi e controles parados; ela muda de
 * altura (gd_cart_geo, 0 grade, 1 cartoes) e so o corpo cruza. */
static float gd_cart_t,gd_cart_geo;static int gd_cart_visto;static GDTroca gd_troca_cart;
static void gd_cart_passo(float dt){
  int c=gv_cartoes();
  if(!gv_pag_ult[0]){gd_cart_t=gd_cart_geo=(float)c;gd_cart_visto=c;gd_troca_cart=(GDTroca){0};return;}
  if(c!=gd_cart_visto){gd_cart_visto=c;gd_troca_bater(&gd_troca_cart);}
  gd_troca_cart.ms+=dt*1000;
  gd_cart_t=gv_reduzir_movimento()?(float)c:gv_ramp_ms(gd_cart_t,dt,c,(float)F05_DUR_MORF_MS);
  static int volta;gd_cart_geo=(float)gd_ida_volta((double)gd_cart_t,&volta);
}
static GfxRect gd_doca_em(float cart){
  float x=GV_X+GD_LADO_DX*gv_side,w=GV_W-GD_LADO_DX*gv_side;
  float top;
  if(gd_vazio())top=gd_vazio_topo();
  else{
    double b=gd_doca_b();
    top=anim_mistura((float)f05_t4_dock_y(b),(float)f05_mix((double)GD_TOPO_FAIXA,(double)GD_TOPO_ALTA,b),gd_faixa_vao());
    top=anim_mistura(top,GD_TOPO_CARTOES,cart);
  }
  float base=GD_FUNDO;
  if(!gd_vazio()&&!gv_sports())
    base-=(GV_ROW_H_FOC-GV_ROW_H)*(1-gd_linha_k)*(1-(float)gd_doca_b())*(1-cart);
  if(!gd_vazio()&&!gv_sports()&&gd_cat_geo>0){
    top=(float)f05_mix((double)top,(double)GD_TOPO_ALTA,(double)gd_cat_geo);
    base=(float)f05_mix((double)base,(double)GD_FUNDO,(double)gd_cat_geo);
  }
  return (GfxRect){x,top,w,base-top};
}
static GfxRect gd_doca(void){return gd_doca_em(gd_cart_geo);}
/* Contas de quantas linhas cabem valem a dock assentada. */
static GfxRect gd_doca_parada(GfxRect d){return gd_cart_geo==(float)gv_cartoes()?d:gd_doca_em((float)gv_cartoes());}
/* Geometria da grade a partir da dock. */
static float gd_lin_y(GfxRect d){return d.y+172.0f+80.0f*gd_faixa_vao();}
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
  d=gd_doca_parada(d);
  float av=gd_lin_fim(d)-(d.y+172.0f+(gd_faixa()?80.0f:0.0f));
  /* A conta vale a dock assentada, nao a altura do meio da mola. */
  if(gd_linha_alta())av+=(GV_ROW_H_FOC-GV_ROW_H)*(1-gd_linha_k)*(1-(float)gd_doca_b());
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
    gd_margem=0;gv_janela();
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
/* Titulo do heroi: 60/700 com o entreletra da prancha; so o que nao cabe em
 * uma linha cai na linha cortada. */
static void gd_heroi_titulo(const char *t){
  float w=gd_larg(GD_HERO,t);
  if(w>850){gd_tx(GD_HERO,t,NV_C_EO_TEXT,56,280,850);return;}
  float k=gfx_escala_txt();TXT_INI();
  TxtLinha l=(txt_linha_bruta)(GD_HERO,"H",255,255,255,255);
  txt_tracking(GD_HERO,t,GFX_TOK_BYTES(NV_C_EO_TEXT),56/k,(280+(gd_caixa(GD_HERO)-(float)l.h*k)*.5f)/k,1,GD_HERO_TRACO);
  TXT_FIM();
}
/* O que o heroi escreve, ja em texto: a troca desenha o programa anterior
 * saindo por baixo do novo sem consultar o canal de novo. */
typedef struct{
  char logo[600],base[160],nome[160],antes[260],titulo[256],tempo[260],depois[400],quali[16];
  float barra;int estado;   /* -1 sem canal em foco (filtro vazio), 0 sem programa, 1 fora do ar, 2 no ar */
  unsigned chave;
}GDHeroi;
static void gd_heroi_montar(GDHeroi *h,GVCh *c){
  memset(h,0,sizeof *h);
  if(!c){h->estado=-1;return;}
  EpgProg *p=gv_prog(c);time_t now=time(NULL);char hi[16],hf[16];
  {const char *n=gv_nome_disp(c,h->nome,sizeof h->nome);if(n!=h->nome)snprintf(h->nome,sizeof h->nome,"%s",n);}
  snprintf(h->logo,sizeof h->logo,"%s",c->logo);snprintf(h->base,sizeof h->base,"%s",c->nome);
  snprintf(h->quali,sizeof h->quali,"%s",gv_quali(c->nome));
  h->chave=gv_ff_hash(c->id)^(p?(unsigned)p->ini*2654435761u:0);
  if(!p){
    int carregando=!c->np&&guia_canal_epg_estado(c->id)==-1;
    snprintf(h->titulo,sizeof h->titulo,"%s",i18n(carregando?"Carregando a programação…":"Sem programação"));
    snprintf(h->tempo,sizeof h->tempo,i18n("%s · Canal %d"),h->nome,c->num);
    return;
  }
  snprintf(h->titulo,sizeof h->titulo,"%s",p->titulo?p->titulo:"");
  if(p->ini>now||(gv_past()&&p->fim<=now)){
    int futuro=p->ini>now;h->estado=1;
    gd_hora(p->ini,hi,sizeof hi);gd_hora(p->fim,hf,sizeof hf);
    if(futuro)snprintf(h->antes,sizeof h->antes,i18n("A seguir na %s"),h->nome);
    else snprintf(h->antes,sizeof h->antes,i18n("Rever · %s"),hi);
    if(futuro)snprintf(h->tempo,sizeof h->tempo,i18n("%s – %s · começa em %ld min"),hi,hf,(long)((p->ini-now+59)/60));
    else snprintf(h->tempo,sizeof h->tempo,"%s – %s",hi,hf);
    int pi=(int)(p-c->p);EpgProg *nx=pi+1<c->np?&c->p[pi+1]:NULL;
    if(nx){gd_hora(nx->ini,hi,sizeof hi);snprintf(h->depois,sizeof h->depois,i18n("Depois · %s · %s"),hi,nx->titulo);}
    return;
  }
  h->estado=2;h->barra=gv_progresso(p);
  snprintf(h->tempo,sizeof h->tempo,i18n("faltam %ld min"),(long)((p->fim-now+59)/60));
  EpgProg next;
  if(gv_proximo_apos(c->id,p,&next)){gd_hora(next.ini,hi,sizeof hi);
    snprintf(h->depois,sizeof h->depois,i18n("A seguir · %s · %s"),hi,next.titulo);}
}
/* `sobe`: o texto novo chega subindo; a logo fica no lugar. */
static void gd_heroi_pintar(const GDHeroi *h,float a,float marca,float sobe){
  if(a<=.01f||h->estado<0)return;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*marca;
  /* Logo do canal solta sobre a cena, sem disco (capsula ZqI3x transparente). */
  if(h->logo[0])guia_logo_desenhar(h->logo,h->base,(GfxRect){67,114,56,56},56,56,1,1);
  else gd_tx(GD_BODYL,h->nome,NV_C_GLASS_FG_88,56,129,850);
  gfx_opacidade_grupo=og*a;
  GfxTransforma pose=gfx_transforma_ler();if(sobe!=0)gfx_transformar_sobre(0,0,1,0,sobe);
  if(!h->estado){
    gd_tx(GD_HERO_VAZIO,h->titulo,NV_C_EO_TEXT,56,280,850);
    gd_tx(GD_BODY,h->tempo,NV_C_EO_TEXT_MUTED,56,360,850);
    gfx_transforma_por(pose);gfx_opacidade_grupo=og;return;
  }
  gd_heroi_titulo(h->titulo);
  float x=56;
  if(h->estado==1)gd_tx(GD_BODYL,h->antes,NV_C_GLASS_FG_88,56,237,850);
  else{
    GfxRect bar={56,373,209,4};x=292;
    gd_cor(bar,2,NV_C_GLASS_SEG_ON,1);
    gd_cor((GfxRect){bar.x,bar.y,bar.w*h->barra,4},2,NV_C_EO_TEXT,1);
  }
  float w=gd_tx(GD_BODY,h->tempo,NV_C_EO_TEXT_MUTED,x,360,x>56?300:700);
  /* Marca da resolucao: a partir de x 444 ou depois do texto. */
  int mr=marca_resolucao(h->quali);
  if(mr>=0)marca_formato((FormatoMarca)mr,fmaxf(444,x+w+16),361,24,1,1,1,1);
  gd_tx(GD_BODYL,h->depois,NV_C_GLASS_FG_88,56,397,850);
  gfx_transforma_por(pose);gfx_opacidade_grupo=og;
}
static void gd_heroi(float a){
  if(a<=.01f)return;
  GVCh *c=gd_canal_heroi();
  static GDHeroi cena[2];static int k;static GDTroca troca;static unsigned visto;
  GDHeroi nova;gd_heroi_montar(&nova,c);
  /* So troca com fusao quem ja estava na tela. */
  int fresco=g5_quadro_seq-visto>2;visto=g5_quadro_seq;
  if(fresco||gv_dt<=0)troca=(GDTroca){0};
  else if(nova.chave!=cena[k].chave){k=!k;gd_troca_bater(&troca);}
  cena[k]=nova;troca.ms+=gv_dt*1000;
  float og=gfx_opacidade_grupo,sai=gd_troca_sai(&troca),entra=gd_troca_entra(&troca);
  gfx_opacidade_grupo=og*a;
  /* A mesma emissora em outro horario: a logo nao pisca. */
  int mesma=!strcmp(cena[0].base,cena[1].base);
  if(sai>0)gd_heroi_pintar(&cena[!k],sai,mesma?0:sai,0);
  gd_heroi_pintar(&cena[k],entra,mesma?1:entra,plrTrocaDy(entra));
  /* Som da previa: o disco so aparece com o video tocando. */
  /* O mudo some junto com a dock quando uma folha abre (VM6, spec nota 8). */
  if(c&&(guia_preview_no_ar()||gd_vivo_fixture)&&gd_doca_opcoes.alfa>.002f){
    GfxRect m={1802+GD_DX,353,54,54};
    float om=gfx_opacidade_grupo;gfx_opacidade_grupo=om*gd_doca_opcoes.alfa;
    gfx_cor(m,.5f,0,0,0,.4f);
    gd_icone(ajustes_guia_previa_sem_som()?"aj_volume-x":"aj_volume-2",1819+GD_DX,370,20,NV_C_GLASS_FG_88);
    gfx_opacidade_grupo=om;
    if(!gv_overlay()&&gd_doca_opcoes.alfa>=PLR_CURVA_PRONTO)ponteiro_alvo(m.x,m.y,m.w,m.h,point_focus,point_activate,1415,0);
  }
  gfx_opacidade_grupo=og;
}

/* --- controles da dock: Hoje + Buscar/Opcoes/Multiview/Minha noite ---------- */
static void gd_controles(GfxRect d){
  /* Sem fonte (G-09) a linha de controles desce 3 px. */
  float y0=d.y+(gd_vazio()?3:0),y=y0+12,x=d.x+d.w-GD_PAD;
  gd_icone("aj_clock",d.x+GD_PAD,y0+29,24,NV_C_EO_TEXT_MUTED);
  {char hoje[48];
   if(gv_tdesl>=24*60){time_t t=gv_t0();struct tm m;localtime_r(&t,&m);strftime(hoje,sizeof hoje,"%d/%m",&m);}
   else snprintf(hoje,sizeof hoje,"%s",gv_past()?gd_ctx("Rever (guia)"):i18n("Hoje"));
   gd_tx(GD_BODYL,hoje,NV_C_EO_TEXT,d.x+GD_PAD+34,y0+27,300);}
  struct{int id;const char *t,*i;}b[]={{1107,"Minha noite","aj_tv-minimal-play"},{1106,"Multiview","aj_layout-dashboard"},
    {1105,"Opções","aj_sliders-horizontal"},{1104,"Buscar","aj_search"}};
  int n=gd_vazio()?2:4;
  gd_pad_pilula=16.0f;
  for(int k=4-n;k<4;k++){
    float w=gd_pilula_wf(b[k].id,b[k].i,i18n(b[k].t),56);
    x-=w;gd_pilula(b[k].id,b[k].i,i18n(b[k].t),x,y,56,0);x-=20;
  }
  gd_pad_pilula=24.0f;
}
/* Filtros da grade e favoritos. A linha segue G-01: os filtros ficam visíveis
 * antes da régua, enquanto os canais fixados continuam acessíveis à direita. */
static const char *gd_grupo_filtro(int i){
  return i==0?"":i==1?GV_FAV:i==2?GV_RECENT:gv_cat[i-3];
}
static const char *gd_nome_filtro(int i,int *total){
  *total=i==0?gv_total_n:i==1?gv_favs:i==2?gv_recent_n:gv_cat_n[i-3];
  return i==0?i18n("Todos"):i==1?i18n("Favoritos"):i==2?i18n("Recentes"):gv_cat[i-3];
}
/* Total de categorias, o mesmo da grade de «Todas as categorias» (G-17). */
static int gd_categorias_fixture;   /* harness: o total da prancha */
static int gd_categorias_n(void){return gd_categorias_fixture>0?gd_categorias_fixture:2+gv_cats;}
/* Ate tres letras de canal sobrepostas, a ultima encostada em `fim` (G-17):
 * anel escuro de 34 e disco de 30, passo 22. Devolve a borda esquerda. */
static float gd_amostra_categoria(int indice,float fim,float yc,float v){
  char ini[3][8];int n=0;
  for(int j=0;j<3;j++){
    const char *nome=NULL;
    if(indice==1){
      if(j>=gv_npins)break;
      nome=gv_pins[j].nome;
    }else{
      if(j>=gv_cat_n[indice-2])break;
      int canal=(int)gv_cat_amostra[indice-2][j]-1;
      if(canal<0||!guia_canal_campos(canal,NULL,&nome,NULL,NULL,NULL))continue;
    }
    if(nome&&*nome)gv_iniciais(nome,ini[n++],sizeof ini[0]);
  }
  float x=fim-34-22*(float)(n-1);
  for(int j=0;j<n;j++){
    GfxRect anel={x+22*(float)j,yc-17,34,34};
    gd_cor(anel,17,gd_mistura(NV_C_GLASS_SOLID,GD_PAPEL_COR,v),1);
    GfxRect disco={anel.x+2,anel.y+2,30,30};
    gd_cor(disco,15,gd_mistura(NV_C_GLASS_SEG_ON,NV_C_GLASS_SOLID,v),1);
    gd_tx(GD_CAP,ini[j],NV_C_GLASS_FG,disco.x+(30-gd_larg(GD_CAP,ini[j]))*.5f,yc-gd_caixa(GD_CAP)*.5f,30);
  }
  return n?x:fim;
}
/* Estrela e canais fixados, discos de 48 alinhados a direita (passo 62).
 * Devolve a borda esquerda do grupo. */
static int gd_fixados_so_medida;
static float gd_fixados(GfxRect d){
  float y=d.y+74,cx=d.x+d.w-GD_PAD-48-62*(float)(gv_npins-1);
  if(gv_npins<1)return d.x+d.w-GD_PAD;
  float esq=cx-34;
  if(gd_fixados_so_medida)return esq;
  gd_icone("aj_star",esq,d.y+88,20,NV_C_TEXT_SECONDARY);
  for(int i=0;i<gv_npins;i++,cx+=62){
    GVCh *c=&gv_pins[i];char disp[160];const char *nd=gv_nome_disp(c,disp,sizeof disp);
    static char dono;
    int foc=gv_zone==1&&gv_pin==i&&!gv_overlay()&&!gd_doca_opcoes_sem_input();
    float f=gv_ff_de(&dono,i,foc);
    GfxRect r=gv_ff_ceder((GfxRect){cx,y,48,48},f);
    GfxTransforma pose=gv_solto_ini(&dono,i,foc,r,MOVF_CIRCULO);
    if(f<1)gd_cor(r,24,NV_C_EO_TEXT,1);
    plrui_pilula_foco(r,f);
    if(c->logo[0])guia_logo_desenhar(c->logo,c->nome,(GfxRect){r.x+6,r.y+6,36,36},36,36,f>.5f?1:0,1);
    else{char ini[8];gv_iniciais(nd,ini,sizeof ini);gd_tx(GD_BODYL,ini,gd_mistura(NV_C_GLASS_TINTA,gd_tinta_foco(),gv_ff_tinta(f)),r.x+(48-gd_larg(GD_BODYL,ini))*.5f,r.y+10,40);}
    gfx_transforma_por(pose);
    ponteiro_alvo(cx,y,r.w,r.h,point_focus,point_activate,1400+i,0);
  }
  return esq;
}
static float gd_cat_rol,gd_cat_rol_v;   /* linhas roladas em «Todas as categorias» */
static void gd_categorias(GfxRect d){
  /* Recentes é um filtro da faixa, não uma categoria da grade expandida. */
  int n=2+gv_cats,cols=GD_COL_CATEGORIAS;
  if(gv_zone==9&&!gv_overlay()&&(focus<GD_ID_CATEGORIA||focus>=GD_ID_CATEGORIA+n))focus=GD_ID_CATEGORIA;
  int foco_ok=focus>=GD_ID_CATEGORIA&&focus<GD_ID_CATEGORIA+n;
  int linhas=(n+cols-1)/cols,max=linhas>GD_LIN_CATEGORIAS?linhas-GD_LIN_CATEGORIAS:0;
  static int topo;static unsigned visto;static char dono;
  if(foco_ok)topo=gd_topo(topo,(focus-GD_ID_CATEGORIA)/cols,GD_LIN_CATEGORIAS,linhas,1);
  if(topo>max)topo=max;if(topo<0)topo=0;
  if(gv_reduzir_movimento()||g5_quadro_seq-visto>2){gd_cat_rol=(float)topo;gd_cat_rol_v=0;}
  else gd_cat_rol=gd_rolar(&gd_cat_rol_v,gd_cat_rol,(float)topo);
  visto=g5_quadro_seq;
  float w=(d.w-2*GD_PAD-12*(cols-1))/cols,x=d.x+GD_PAD+4;
  float esq=gd_fixados(d);
  char rot[32];snprintf(rot,sizeof rot,"%d",n);
  x+=gd_tx(GD_BODYL,i18n("Todas as categorias"),NV_C_EO_TEXT,x,d.y+85,esq-x-16)+13;
  x+=gd_tx(GD_BODY,rot,NV_C_TEXT_SECONDARY,x,d.y+86,80)+13;
  if(x+120<esq)gd_tx(GD_BODY,i18n("OK escolhe · Voltar fecha"),NV_C_TEXT_SECONDARY,x,d.y+86,esq-x-16);
  float y0=d.y+146,y1=y0+GD_LIN_CATEGORIAS*GD_PASSO_CATEGORIAS-12;
  if(topo<max)gd_icone("aj_chevron-down",d.x+d.w*.5f-11,d.y+d.h-59,22,NV_C_TEXT_SECONDARY);
  GfxRecorteAnt clip=gfx_recorte_dentro(d.x,y0-10,d.w,y1-y0+20);
  float va=gd_vis_y0,vb=gd_vis_y1;gd_vis_y0=y0;gd_vis_y1=y1;
  int l0=(int)floorf(gd_cat_rol);if(l0<0)l0=0;
  for(int i=l0*cols;i<n&&i<(l0+GD_LIN_CATEGORIAS+1)*cols;i++){
    int id=GD_ID_CATEGORIA+i;
    GfxRect r={d.x+GD_PAD+(i%cols)*(w+12),y0+((float)(i/cols)-gd_cat_rol)*GD_PASSO_CATEGORIAS,w,64};
    if(r.y>y1-1||r.y+r.h<y0+1)continue;
    float f=gv_ff_de(&dono,i,focus==id&&!gv_overlay()),v=gv_ff_tinta(f);
    int sel=!strcmp(gv_grupo,gd_grupo_filtro(i<2?i:i+1));
    GfxTransforma pose=gv_ff_ini(&dono,i,focus==id&&!gv_overlay(),r,1);
    if(f<1)gd_cor(r,NV_R_TILE,ajustes_vidro()?(sel?NV_C_GLASS_ROW_FOCUS:NV_C_GLASS_INFO):(sel?NV_C_SOLID_ROW_FOCUS:NV_C_SOLID_INFO),1);
    gd_papel_foco(r,NV_R_TILE,f);
    int total;const char *nome=gd_nome_filtro(i<2?i:i+1,&total);
    snprintf(rot,sizeof rot,"%s",gd_int(total));
    float yc=r.y+32,direita=r.x+w-18-gd_larg(GD_BODY,rot);
    gd_tx(GD_BODY,rot,gd_mistura(NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v),direita,yc-12.5f,w-32);
    if(i&&direita-r.x>200)direita=gd_amostra_categoria(i,direita-14,yc,v);
    gd_tx(GD_BODYL,nome,gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v),r.x+18,yc-13.5f,direita-r.x-30);
    gfx_transforma_por(pose);
    gd_alvo(id,r.x,r.y,w,r.h);
  }
  gd_vis_y0=va;gd_vis_y1=vb;
  gfx_recorte_voltar(clip);
}
/* Um chip da faixa: nome 22/500 e contagem 21/400, sem fundo em repouso; o
 * aplicado fica em $glass-row-focus e o foco no acento (G-16). */
static float gd_chip_w(const char *nome,const char *conta){return 17.0f+gd_larg(GD_BODYL,nome)+8+gd_larg(GD_BODY,conta)+16;}
static void gd_chip(int id,const char *nome,const char *conta,float x,float y,float w,int sel){
  static char dono;
  float f=gv_ff(id),v=gv_ff_tinta(f),s=gv_ff_de(&dono,id,sel);
  GfxRect r=gv_ff_ceder((GfxRect){x,y,w,44},f);
  GfxTransforma pose=gv_ff_ini(gv_ff_dono(id),id,gv_btn_foc(id),r,fminf(MOVF_BOTAO,1+12/w));   /* a faixa rolada recorta a 6 px do chip */
  gd_cor(r,22,ajustes_vidro()?NV_C_GLASS_ROW_FOCUS:NV_C_SOLID_ROW_FOCUS,s*(1-f));
  plrui_pilula_foco(r,f);
  unsigned t=gd_tinta_foco();
  float nw=gd_tx(GD_BODYL,nome,gd_mistura(NV_C_GLASS_FG_88,t,v),r.x+16,r.y+9,w);
  gd_tx(GD_BODY,conta,gd_mistura(NV_C_GLASS_FG_66,GD_COM_ALFA(t,153),v),r.x+16+nw+8,r.y+10,w);
  gfx_transforma_por(pose);
  gd_alvo(id,x,y,w,44);
}
/* Indice da faixa (0 Todos, 1 Favoritos, 2 Recentes, 3+ categorias) do filtro
 * aplicado. O nome e a verdade: a fonte pode mudar de ordem. */
static int gd_filtro_ativo(void){
  static int i;
  if(!gv_grupo[0])return 0;
  if(!strcmp(gv_grupo,GV_FAV))return 1;
  if(!strcmp(gv_grupo,GV_RECENT))return 2;
  if(i>=3&&i<3+gv_cats&&!strcmp(gv_grupo,gv_cat[i-3]))return i;
  for(i=3;i<3+gv_cats;i++)if(!strcmp(gv_grupo,gv_cat[i-3]))return i;
  i=0;return 0;
}
/* Filtro em foco na faixa, ou -1. */
static int gd_filtro_foco(void){
  int i=focus-GD_ID_FILTRO;
  return gv_zone==8&&i>=0&&i<3+gv_cats?i:-1;
}
static void gd_filtros_entrar(void){gv_zone=8;focus=GD_ID_FILTRO+gd_filtro_ativo();}
/* Segurar a seta so anda na faixa; os canais trocam quando a tecla solta. */
static struct{int pende,n;Uint32 ms;}gd_faixa_seg;
static void gv_filtrar(const char *grupo,const char *pagina);
static void gd_filtro_aplicar(int i){
  char g[64];snprintf(g,sizeof g,"%s",gd_grupo_filtro(i));
  gd_faixa_seg.pende=0;
  gv_filtrar(g,gv_cartoes()?"cartoes":"grade");
  gd_filtros_entrar();
}
static void gd_filtro_soltar(void){
  gd_faixa_seg.n=0;
  if(!gd_faixa_seg.pende)return;
  gd_faixa_seg.pende=0;
  int i=gd_filtro_foco();
  if(i>=0&&i!=gd_filtro_ativo())gd_filtro_aplicar(i);
}
/* Esquerda e direita na faixa (G-16): a grade muda na hora. */
static void gd_filtro_andar(int dir,int repeat){
  int i=gd_filtro_foco(),n=3+gv_cats;
  if(i<0)i=gd_filtro_ativo();
  int passo=1;
  if(repeat){int r=++gd_faixa_seg.n;passo=r<6?1:r<14?2:4;}else gd_faixa_seg.n=0;
  int j=i+dir*passo;
  if(j<0)j=0;if(j>=n)j=n-1;
  if(j==i){
    /* Fim da faixa: os canais fixados ficam logo a direita. */
    if(dir>0&&!repeat&&gv_npins){gd_filtro_soltar();gv_zone=1;gv_pin=0;focus=-1;}
    return;
  }
  focus=GD_ID_FILTRO+j;
  if(repeat){gd_faixa_seg.pende=1;gd_faixa_seg.ms=SDL_GetTicks();}
  else gd_filtro_aplicar(j);
}
/* A faixa desenha so o que aparece: parte do chip de referencia (o foco ou o
 * filtro aplicado), parado em GD_FAIXA_ANCORA depois dos primeiros, e anda para
 * os dois lados. O que a faixa desliza fica no residuo `off`, que a mola zera. */
#define GD_FAIXA_ANCORA 604.0f   /* centro do chip parado (G-16, «Esportes») */
static struct{int ref;float x,off,v;}gd_faixa_mola={.ref=-1};
static float gd_faixa_w(int i,char *conta,size_t n){
  int total;const char *nome=gd_nome_filtro(i,&total);
  snprintf(conta,n,"%s",gd_int(total));
  return gd_chip_w(nome,conta);
}
static void gd_favoritos(GfxRect d){
  float y=d.y+76,x0=d.x+GD_PAD,lim=gd_fixados(d)-16;
  int n=3+gv_cats,foco=gv_overlay()?-1:gd_filtro_foco(),ativo=gd_filtro_ativo(),ref=foco>=0?foco:ativo;
  char todas[64],conta[32];
  snprintf(todas,sizeof todas,i18n("Todas %d"),gd_categorias_n());
  float tw=14+gd_larg(GD_BODYL,todas)+6+18+14,x1=lim-tw-4;
  float wr=gd_faixa_w(ref,conta,sizeof conta),ancora=GD_FAIXA_ANCORA-wr*.5f,esq=0;
  int k=ref-1;
  for(;k>=0&&x0+esq<=ancora;k--)esq+=gd_faixa_w(k,conta,sizeof conta)+4;
  float xr=k<0&&x0+esq<=ancora?x0+esq:ancora;
  /* Fim da lista: encosta o ultimo chip na borda, sem passar do primeiro. */
  float fim=xr+wr;int u=ref+1;
  for(;u<n&&fim<=x1;u++)fim+=4+gd_faixa_w(u,conta,sizeof conta);
  if(u>=n&&fim<x1){
    float falta=x1-fim,p=xr-esq;
    for(;k>=0&&p>x0-falta;k--)p-=gd_faixa_w(k,conta,sizeof conta)+4;
    if(k<0)falta=fminf(falta,fmaxf(0,x0-p));
    xr+=falta;fim+=falta;
  }
  /* Residuo do deslizamento, medido no chip que estava parado. */
  if(ref!=gd_faixa_mola.ref){
    float xo=xr;int a=gd_faixa_mola.ref,perto=a>=0&&a<n&&abs(a-ref)<=8;
    for(int q=ref;perto&&q>a;q--)xo-=gd_faixa_w(q-1,conta,sizeof conta)+4;
    for(int q=ref;perto&&q<a;q++)xo+=gd_faixa_w(q,conta,sizeof conta)+4;
    gd_faixa_mola.off=perto?gd_faixa_mola.x+gd_faixa_mola.off-xo:a<0||a>=n?0:ref>a?560:-560;   /* longe: so o fim do caminho */
    gd_faixa_mola.ref=ref;
  }
  gd_faixa_mola.x=xr;
  if(gv_reduzir_movimento()||gv_dt<=0){gd_faixa_mola.off=gd_faixa_mola.v=0;}
  else{
    gd_faixa_mola.off=140*gd_rolar(&gd_faixa_mola.v,gd_faixa_mola.off/140,0);
    /* Tecla segurada: a faixa atrasa, mas o chip em foco nunca sai da vista. */
    if(foco>=0)gd_faixa_mola.off=anim_clamp(gd_faixa_mola.off,fminf(0,x0-xr),fmaxf(0,x1-wr-xr));
  }
  float off=gd_faixa_mola.off,xt=fminf(fim+4,x1+4);
  int a=ref;float xa=xr+off;
  while(a>0&&xa>x0){a--;xa-=gd_faixa_w(a,conta,sizeof conta)+4;}
  GfxRecorteAnt clip=gfx_recorte_dentro(x0-(xa<x0-1?6:28),y-28,xt-x0+(xa<x0-1?6:28),100);
  float og=gfx_opacidade_grupo;
  for(int i=a;i<n&&xa<x1;i++){
    int total;const char *nome=gd_nome_filtro(i,&total);
    float w=gd_faixa_w(i,conta,sizeof conta);
    /* Chip cortado por uma ponta some aos poucos, na conta do que sobra. */
    float dentro=(fminf(xa+w,x1)-fmaxf(xa,x0))/w;
    if(dentro>.02f){
      gfx_opacidade_grupo=og*(dentro>=1?1:dentro*dentro);
      gd_chip(GD_ID_FILTRO+i,nome,conta,xa,y,w,i==ativo&&i!=foco);
    }
    xa+=w+4;
  }
  gfx_opacidade_grupo=og;gfx_recorte_voltar(clip);
  static char dono;
  float na=gv_ff_de(&dono,0,foco>=0);
  static int ult;if(foco>=0)ult=foco;
  gfx_opacidade_grupo=og*anim_clamp(na*2-1,0,1);
  if(na>.5f){
    /* Posicao na lista: «4 de 52» e a barra de 76 px. */
    int t=gd_categorias_n(),foco=ult;
    char pos[48];snprintf(pos,sizeof pos,i18n("%d de %d"),foco<t?foco+1:t,t);
    float pw=gd_tx(GD_BODYL,pos,NV_C_GLASS_FG_66,xt+14,y+6,160);
    float cheio=fmaxf(10,fminf(76,76.0f*(float)(foco+1)/(float)t));
    gd_cor((GfxRect){xt+14,y+36,76,3},1.5f,NV_C_GLASS_SEG_ON,1);
    gd_cor((GfxRect){xt+14,y+36,cheio,3},1.5f,NV_C_TEXT_PRIMARY,1);
    if(ult==gd_filtro_foco())gd_alvo(GD_ID_TODAS,xt,y,14+fmaxf(pw,76)+14,44);
  }
  gfx_opacidade_grupo=og*anim_clamp(1-na*2,0,1);
  if(na<.5f){
    gd_tx(GD_BODYL,todas,NV_C_GLASS_FG_66,xt+14,y+9,tw);
    gd_icone("aj_chevron-right",xt+tw-14-18,y+13,18,NV_C_GLASS_FG_66);
  }
  gfx_opacidade_grupo=og;
  if(foco<0)gd_alvo(GD_ID_TODAS,xt,y,tw,44);
}
/* Favoritos ou Recentes ainda sem canal: o foco fica na faixa e a dock diz o
 * proximo passo no lugar da grade. */
static int gd_vazio_fav;
static void gd_filtro_vazio(GfxRect d,int saindo){
  float x=d.x+GD_PAD,y=gv_cartoes()?d.y+154:gd_lin_y(d)+20,w=gv_cartoes()?880:1400;
  if(!saindo)gd_vazio_fav=!strcmp(gv_grupo,GV_FAV);
  gd_tx(GD_TITLE,i18n("Nenhum canal ainda."),NV_C_GLASS_FG,x,y,w);
  if(gd_vazio_fav)gd_tx(GD_BODY,i18n("Segure OK num canal · opções do canal"),NV_C_GLASS_FG_88,x,y+46,w);
  gd_pilula(GD_ID_VER_TODOS,"aj_tv",i18n("Todos os canais"),x,y+91,56,0);
}
/* Subtitulo da faixa de erro. A hora sozinha so vale para hoje: «as 17:04»
 * lido as 15:58 e de ontem, entao o dia entra na frente dela. */
static void gd_grade_salva(char *dst,size_t n,time_t quando,time_t agora){
  static const char *const DIA[7]={"dom","seg","ter","qua","qui","sex","sáb"};
  char hh[16],dia[24];struct tm q,a;
  if(quando<=0||!localtime_r(&quando,&q)||!localtime_r(&agora,&a)){snprintf(dst,n,"%s",i18n("Exibindo a grade salva"));return;}
  hora_tela_t(hh,sizeof hh,quando);
  struct tm dq=q,da=a;dq.tm_hour=da.tm_hour=12;dq.tm_min=dq.tm_sec=da.tm_min=da.tm_sec=0;dq.tm_isdst=da.tm_isdst=-1;
  long dias=lround(difftime(mktime(&da),mktime(&dq))/86400.0);
  if(dias<=0){snprintf(dst,n,i18n("Exibindo a grade salva às %s"),hh);return;}
  if(dias==1)snprintf(dia,sizeof dia,"%s",i18n("ontem"));
  else if(dias<7)snprintf(dia,sizeof dia,"%s",i18n(DIA[q.tm_wday]));
  else snprintf(dia,sizeof dia,"%02d/%02d",q.tm_mday,q.tm_mon+1);
  snprintf(dst,n,"%s · %s %s",i18n("Exibindo a grade salva"),dia,hh);
}
/* Faixa dentro da dock (Smart Pin ou erro de fonte), 72 px, raio 20. */
static void gd_faixa_desenhar(GfxRect d){
  int tipo=gd_faixa_tipo,viva=gd_faixa()==tipo;float og=gfx_opacidade_grupo,a=gd_faixa_alfa();
  if(!tipo||(!viva&&a<=0))return;   /* a que chega ja tem os alvos do foco */
  GfxRect r={d.x+GD_PAD,d.y+134,d.w-2*GD_PAD,72};
  static char t[200],s[200];   /* de saida ela guarda o texto que tinha */
  gfx_opacidade_grupo=og*a;
  const char *icone,*b1,*i1,*b2,*i2;int id1,id2;
  if(tipo==2){
    GuiaFonteSaude f;viva=viva&&gv_fonte_falha(&f);
    gd_cor(r,NV_R_TILE,NV_C_STATUS_RED_TINT,1);
    icone="aj_wifi-off";
    if(viva)snprintf(t,sizeof t,i18n("%s não respondeu"),f.nome);
    if(!viva){}
    else gd_grade_salva(s,sizeof s,(time_t)f.atualizada,time(NULL));
    b1=i18n("Tentar novamente");i1="aj_rotate-ccw";id1=1710;b2=i18n("Diagnóstico");i2="aj_activity";id2=1711;
  }else{
    GVCh *c=gd_sugerido();
    char disp[160];
    gd_cor(r,NV_R_TILE,NV_C_GLASS_INFO,1);
    icone="aj_pin";
    viva=viva&&c;
    if(viva){
      snprintf(t,sizeof t,i18n("Fixar %s no guia?"),gv_nome_disp(c,disp,sizeof disp));
      snprintf(s,sizeof s,i18n("Você assistiu a esse canal %d vezes nesta semana."),guia_canal_reproducoes(c->id));
    }
    b1=i18n("Fixar");i1="aj_pin";id1=1410;b2=i18n("Agora não");i2=NULL;id2=1411;
  }
  if(!viva)id1=id2=-1;   /* ja sem alvo */
  gd_icone(icone,r.x+20,r.y+24,24,tipo==2?NV_C_STATUS_RED:NV_C_GLASS_FG);
  float w2=gd_pilula_wf(id2,i2,b2,56),w1=gd_pilula_wf(id1,i1,b1,56);
  float x2=r.x+r.w-8-w2,x1=x2-16-w1;
  gd_tx(GD_BODYL,t,NV_C_GLASS_FG,r.x+60,r.y+11,x1-r.x-76);
  gd_tx(tipo==2?GD_APOIO:GD_CAP,s,NV_C_TEXT_SECONDARY,r.x+60,r.y+40,x1-r.x-76);
  gd_pilula(id1,i1,b1,x1,r.y+8,56,0);
  gd_pilula(id2,i2,b2,x2,r.y+8,56,0);
  gfx_opacidade_grupo=og;
}

/* --- grade: regua, canais e programas --------------------------------------- */
/* Regua de 3 h a partir da hora cheia (G-01: 21:00 em x386, 486 px/h). */
static time_t gd_t_base(void){time_t b=gv_tbase();return b-b%3600;}
static float gd_px(GfxRect d,time_t t){
  /* Diferenca em inteiro: a epoca em float so tem passo de 128 s. */
  float min=(float)(t-gd_t_base())/60.0f-gv_tmin;
  return gd_grade_x(d)+min*((gd_grade_fim(d)-gd_grade_x(d))/(float)GD_JANELA);
}
static void gd_regua(GfxRect d,float ry){
  float gx=gd_grade_x(d),ge=gd_grade_fim(d);
  gd_tx(GD_CAP,i18n("Canais"),NV_C_EO_TEXT_MUTED,gd_col_x(d),ry+6,GD_COL);
  time_t now=time(NULL);char hh[16],agora[48];gd_hora(now,hh,sizeof hh);
  snprintf(agora,sizeof agora,i18n("Agora %s"),hh);
  /* O texto comeca no instante; o ponto fica 16 px antes dele. */
  float nx=gd_px(d,now)-16,nw=gd_larg(GD_BODY_SEL,agora)+16;
  /* Horas e «Agora» entram e saem pelas pontas aos poucos, junto com a rolagem. */
  float na=gv_past()?0:fminf(anim_clamp((nx-gx+41)/24,0,1),anim_clamp((ge-nw-nx)/24,0,1));
  float og=gfx_opacidade_grupo;
  GfxRecorteAnt ant=gfx_recorte_dentro(gx-17,ry,ge-gx+17,30);
  time_t t0=gd_t_base()+(time_t)floorf(gv_tmin)*60;t0-=t0%3600;
  for(time_t t=t0;gd_px(d,t)<ge;t+=3600){
    float x=gd_px(d,t);char h[16];gd_hora(t,h,sizeof h);
    float w=gd_larg(GD_BODYL,h),a=fminf(anim_clamp(1-(gx-1-x)/(w*.6f),0,1),anim_clamp(1-(x+w-ge)/(w*.4f),0,1));
    if(na>0)a=fminf(a,1-na*anim_clamp(fminf(x+w-nx+8,nx+nw+8-x)/16,0,1));
    if(a<=0)continue;
    gfx_opacidade_grupo=og*a;gd_tx(GD_BODYL,h,NV_C_EO_TEXT_MUTED,x,ry+2,w+4);
  }
  if(na>0){
    gfx_opacidade_grupo=og*na;
    gd_cor((GfxRect){nx,ry+9,9,9},4.5f,NV_C_STATUS_RED,1);
    gd_tx(GD_BODY_SEL,agora,NV_C_GLASS_FG,nx+16,ry,nw-12);
  }
  gfx_opacidade_grupo=og;
  gfx_recorte_voltar(ant);
}
/* Azulejo do canal na grade: 44 x 44, canto 12, $glass-seg-on, com a letra em
 * Title ou a logo (menor, dentro da mesma peca). */
static int gd_letra_fixture;     /* harness: a prancha mostra sempre a letra */
static void gd_disco_canal(const GVCh *c,const char *nd,GfxRect r,float raio,float a){
  gd_cor(r,raio,ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,a);
  if(c->logo[0]&&!gd_letra_fixture){guia_logo_desenhar(c->logo,c->nome,r,r.w-10,r.h-10,1,a);return;}
  char ini[8];gv_iniciais(nd,ini,sizeof ini);
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  gd_tx(GD_TITLE,ini,NV_C_GLASS_FG,r.x+(r.w-gd_larg(GD_TITLE,ini))*.5f,r.y+(r.h-gd_caixa(GD_TITLE))*.5f,r.w);
  gfx_opacidade_grupo=og;
}
static const char *gd_tier(const GVCh *c){
  char fn[64];int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  return tier==EPG_TIER_PROVEDOR?"Provedor":tier==EPG_TIER_PUBLICO?"Público (guia)":tier==EPG_TIER_MANUAL?"Manual":"";
}
/* O foco de uma linha da grade: `lin` abre a linha (68 -> 106), `foco` e o
 * canal da linha, `faixa` o papel na linha inteira (canal sem programa) e
 * `alta` diz quanto a grade esta com uma linha aberta. */
typedef struct{float lin,foco,faixa,alta;EpgProg *pf;}GDLinhaFoco;
static void gd_canal(GfxRect d,float y,float h,GVCh *c,const GDLinhaFoco *k){
  char disp[160],meta[200];const char *nd=gv_nome_disp(c,disp,sizeof disp);
  float x=gd_col_x(d);
  /* So com uma linha aberta as outras recuam; com o foco na faixa ou nas
   * pilulas todos os canais ficam cheios (G-16). */
  float aceso=1-(1-k->foco)*k->alta;
  gd_disco_canal(c,nd,(GfxRect){x+16,y+(h-44)*.5f,44,44},NV_R_COMPACT,anim_mistura(.55f,1,aceso));
  const char *q=gv_quali(c->nome),*t=gd_tier(c);
  int n=snprintf(meta,sizeof meta,i18n("Canal %d"),c->num);
  if(q[0]&&n>0&&n<(int)sizeof meta)n+=snprintf(meta+n,sizeof meta-n," · %s",q);
  if(t[0]&&n>0&&n<(int)sizeof meta)snprintf(meta+n,sizeof meta-n," · %s",gd_ctx(t));
  float ty=y+(h-48)*.5f;
  gd_tx(GD_BODYL,nd,gd_mistura(NV_C_GLASS_FG_66,NV_C_GLASS_FG,aceso),x+74,ty,216);
  gd_tx(GD_CAP,meta,NV_C_GLASS_FG_66,x+74,ty+29,226);
}
/* Parte visivel do programa quando a rolagem horizontal assenta: o corte do
 * texto sai dela, para nao mudar de reticencias a cada quadro. */
static float gd_cel_vista(GfxRect d,const EpgProg *p){
  float dx=(gv_tmin-(float)gv_tdesl)*((gd_grade_fim(d)-gd_grade_x(d))/(float)GD_JANELA);
  float a=gd_px(d,p->ini)+dx,b=gd_px(d,p->fim)+dx,gx=gd_grade_x(d),ge=gd_grade_fim(d);
  float vista=fminf(b,ge+10)-10-fmaxf(a,gx);
  return vista>=60||fabsf(gv_tmin-(float)gv_tdesl)<=.05f?vista:fminf(b-a-10,ge-gx-10);
}
static void gd_celulas(GfxRect d,float y,float h,GVCh *c,const GDLinhaFoco *k,int linha){
  static char donoCel,donoGuarda;
  float gx=gd_grade_x(d),ge=gd_grade_fim(d);time_t now=time(NULL);
  int carregando=!c->np&&guia_canal_epg_estado(c->id)==-1;
  float faixa=gv_ff_tinta(k->faixa);
  gd_papel_foco(gv_ff_ceder((GfxRect){gx,y,ge-gx-10,h},k->faixa),17,k->faixa);
  if(!c->np){
    if(carregando){
      /* Esqueleto (G-10): tres blocos na proporcao da prancha; imoveis no reduzido. */
      const float frac[4]={0,65.0f/180,120.0f/180,1};
      for(int b=0;b<3;b++){
        float l=gx+(ge-gx)*frac[b],r=gx+(ge-gx)*frac[b+1]-10;
        float ch=b?GV_ROW_H:h,cy=y+(h-ch)*.5f;
        float pulse=gv_reduzir_movimento()?1:.75f+.25f*sinf((float)SDL_GetTicks()/320.0f-(float)linha*.6f);
        gd_cor((GfxRect){l,cy,r-l,ch},b?14:anim_mistura(14,NV_R_CARD,k->foco),NV_C_GLASS_SEG,pulse);
      }
    }else gd_tx(GD_BODYL,i18n("Sem programação"),gd_mistura(gd_mistura(NV_C_GLASS_FG_66,NV_C_GLASS_FG,k->foco),GD_PAPEL_TINTA,faixa),gx+20,y+(h-27)*.5f,ge-gx-40);
    return;
  }
  unsigned canal=gv_ff_hash(c->id);
  int rolando=fabsf(gv_tmin-(float)gv_tdesl)>.05f;
  float abre=(h-GV_ROW_H)/(GV_ROW_H_FOC-GV_ROW_H);
  for(int j=0;j<c->np;j++){
    EpgProg *p=&c->p[j];
    float l=fmaxf(gd_px(d,p->ini),gx),r=fminf(gd_px(d,p->fim),ge+10)-10;
    if(r-l<=8||l>=ge)continue;
    int id=(int)(canal^(unsigned)p->ini*2654435761u);
    float f=gv_ff_de(&donoCel,id,k->pf==p),v=fmaxf(gv_ff_tinta(f),faixa),vista=gd_cel_vista(d,p);
    GfxTransforma pose=f>0?gv_ff_ini(&donoCel,id,k->pf==p,(GfxRect){l,y,r-l,h},1):gfx_transforma_ler();
    gd_papel_foco(gv_ff_ceder((GfxRect){l,y,r-l,h},f),17,f);
    float x=l+gv_edge_x*f,by=y+gv_edge_y*f;
    unsigned tc=gd_mistura(NV_C_EO_TEXT,GD_PAPEL_TINTA,v),sc=gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v);
    GfxRecorteAnt corte={0};
    if(rolando)corte=gfx_recorte_dentro(l,y-8,r-l,h+16);
    if(vista<60){
      /* Em retrato um programa curto pode nao caber no formato titulo+hora.
       * Ainda assim o slot precisa aparecer: titulo compacto, cortado pela
       * largura real, em vez de uma lacuna na grade. */
      gd_tx(GD_BODYL,p->titulo,tc,x+4,by+(h-gd_caixa(GD_BODYL))*.5f,vista-8);
      if(rolando)gfx_recorte_voltar(corte);
      gfx_transforma_por(pose);
      continue;
    }
    float bell=guia_lembrete_achar(c->id,p->ini,p->titulo)>=0&&vista>90?30:0;
    char hi[16],hf[16],q[96];gd_hora(p->ini,hi,sizeof hi);gd_hora(p->fim,hf,sizeof hf);
    int vivo=p->ini<=now&&now<p->fim;long falta=(long)((p->fim-now+59)/60);
    /* Digitando um numero (G-07), a celula de origem guarda o lugar do foco
     * com a mesma forma, em claro translucido. */
    float guarda=vivo?gv_ff_de(&donoGuarda,id,k->foco>.5f&&k->lin>.5f&&k->pf!=p&&!strcmp(screen,"numero")):0;
    if(guarda>0){
      float gpos[2]={0,1};unsigned gcor[2]={GD_COM_ALFA(GD_PAPEL_COR,51*guarda),GD_COM_ALFA(GD_PAPEL_COR,28*guarda)};
      gfx_degrade((GfxRect){l,y,r-l,h},17,0,2,gpos,gcor);
    }
    /* Fora do foco o texto fica centrado na altura da linha, e a celula ao
     * vivo de uma linha aberta ganha «Ao vivo · faltam N min» (G-03). Em foco
     * (G-01, G-03) o titulo cresce para 27/700 e a linha de tempo para 20/500. */
    int futuro=p->ini>now;
    TxtEstilo et=GD_PAPEL(27,NV_TXT_TITLE_WEIGHT),es=futuro?GD_CAP:GD_PAPEL(20,NV_TXT_CAPTION_WEIGHT);
    float tres=vivo?abre*(1-f):0,ct=gd_caixa(et),cs=gd_caixa(es);
    float ty=by+(h-anim_mistura(50,79,tres))*.5f,fy=by+(h-(ct+5+cs))*.5f;
    float maxw=vista-40,og=gfx_opacidade_grupo;
    gd_tx_cresce(GD_BODYL,et,fmaxf(f,guarda),p->titulo,tc,x+20,anim_mistura(ty-3*guarda,fy,f),maxw-bell);
    float my=anim_mistura(ty+anim_mistura(31,33,tres),fy+ct+5,f),fora=anim_clamp((.48f-f)/.15f,0,1),em=anim_clamp((f-.42f)/.25f,0,1);
    if(fora>0){
      snprintf(q,sizeof q,"%s – %s",hi,hf);
      gfx_opacidade_grupo=og*fora;gd_tx(GD_CAP,q,sc,x+20,my,maxw);
      if(tres>.6f){gfx_opacidade_grupo=og*fora*(tres-.6f)*2.5f;
        snprintf(q,sizeof q,i18n("Ao vivo · faltam %ld min"),falta);gd_tx(GD_CAP,q,NV_C_GLASS_FG_66,x+20,ty+59,maxw);}
    }
    if(em>0){
      if(vivo)snprintf(q,sizeof q,i18n("Até %s · faltam %ld min"),hf,falta);
      else if(futuro)snprintf(q,sizeof q,i18n("%s – %s · começa em %ld min"),hi,hf,(long)((p->ini-now+59)/60));
      else snprintf(q,sizeof q,"%s – %s",hi,hf);
      gfx_opacidade_grupo=og*em;gd_tx(es,q,sc,x+20,my,maxw);
    }
    gfx_opacidade_grupo=og;
    /* OK na celula em foco cria ou desfaz o lembrete ali mesmo: o sino acende e apaga. */
    float sino=bell>0;
    if(f>.5f&&gv_reg){
      static unsigned de;static float t;unsigned eu=gv_ff_hash(c->id)^(unsigned)p->ini;
      t=eu==de?anim_clamp(t+(bell>0?gv_dt:-gv_dt)*1000/120,0,1):sino;de=eu;sino=anim_suave(t);
    }
    if(sino>0){
      gfx_opacidade_grupo=og*sino;
      gd_icone("aj_bell",r-38,by+anim_mistura((h-GV_ROW_H)*.5f,0,f)+14,22,gd_mistura(NV_C_GLASS_FG_88,GD_PAPEL_TINTA,v));
      gfx_opacidade_grupo=og;
    }
    if(rolando)gfx_recorte_voltar(corte);
    gfx_transforma_por(pose);
  }
}
static GfxRect gd_cel_rect(GfxRect d,const EpgProg *p,float y,float h){
  float gx=gd_grade_x(d),ge=gd_grade_fim(d);
  float l=fmaxf(gd_px(d,p->ini),gx),r=fminf(gd_px(d,p->fim),ge+10)-10;
  return (GfxRect){l,y,r-l,h};
}
/* Linhas que estavam na tela quando o filtro mudou: saem sob as novas. */
#define GD_SAI_N 12
static GVCh *gd_sai_ch;static int gd_sai_n,gd_sai_vazio;static float gd_sai_dy;static GDTroca gd_troca_grade;
static void gd_grade_guardar(void){
  int i0=(int)gv_rol-gv_off,n=0;
  /* Escolhida em «Todas as categorias», a grade velha nem estava a vista. */
  if(gv_cartoes()||gd_cat_mix>.5f){gd_troca_grade=(GDTroca){0};return;}
  if(!gd_sai_ch)gd_sai_ch=calloc(GD_SAI_N,sizeof *gd_sai_ch);
  for(int i=i0;gd_sai_ch&&i>=0&&i<gv_n&&n<GD_SAI_N;i++,n++){
    GVCh *s=&gd_sai_ch[n];*s=gv_ch[i];
    for(int k=0;k<s->np;k++){s->p[k].titulo=s->titulo[k];s->p[k].desc=s->descr[k];}
  }
  gd_sai_n=n;gd_sai_vazio=gv_match<1;gd_sai_dy=gv_rol-floorf(gv_rol);
  gd_troca_bater(&gd_troca_grade);
}
/* Desenha o que sai e devolve a opacidade do que entra (outra lista ou o aviso
 * de filtro vazio). */
static float gd_grade_trocar(GfxRect d,float y0,float bottom){
  gd_troca_grade.ms+=gv_dt*1000;
  float sai=gd_troca_sai(&gd_troca_grade);
  if(sai>0){
    const float passo=GV_ROW_H+GD_LIN_VAO;
    int ptr=gd_sem_ponteiro,reg=gv_reg;float og=gfx_opacidade_grupo;
    gd_sem_ponteiro=1;gv_reg=0;gfx_opacidade_grupo=og*sai;
    GDLinhaFoco k={0};float cy=y0-gd_sai_dy*passo;
    if(gd_sai_vazio)gd_filtro_vazio(d,1);else if(gv_match<1&&!gv_cartoes())gd_regua(d,y0-38);
    for(int i=0;i<gd_sai_n&&cy+GV_ROW_H<=bottom+2;i++,cy+=passo){gd_canal(d,cy,GV_ROW_H,&gd_sai_ch[i],&k);gd_celulas(d,cy,GV_ROW_H,&gd_sai_ch[i],&k,i);}
    gd_sem_ponteiro=ptr;gv_reg=reg;gfx_opacidade_grupo=og;
  }
  return gd_troca_entra(&gd_troca_grade);
}
static GfxRect gd_foco_grade;   /* area do foco da grade no ultimo desenho (w 0 = nenhum) */
static void gd_grade(GfxRect d){
  static char donoLin,donoFoco,donoFaixa,donoAlta,donoSeta;
  float y0=gd_lin_y(d),bottom=gd_lin_fim(d);
  float or=gfx_opacidade_grupo;
  if(gd_sai_vazio)gfx_opacidade_grupo=or*gd_troca_entra(&gd_troca_grade);
  gd_regua(d,y0-38);gfx_opacidade_grupo=or;
  int vis=gd_vis(d);
  /* T4: no meio da viagem as linhas aparecem pela borda da dock, cortadas por
   * ela, e nao em saltos de linha inteira. Nas pontas vale o arranjo parado. */
  float ponta=gd_doca_p<.5f?gd_doca_p:1-gd_doca_p,viaja=ponta<=.001f?0:fminf(ponta/.03f,1);
  float assenta=bottom;
  if(viaja>0)bottom+=(d.y+d.h-2-bottom)*viaja;
  gv_top=gd_topo(gv_top,gv_lin,vis,gv_match,gd_margem);
  gv_rol=gd_rolar(&gv_rol_v,gv_rol,(float)gv_top);
  {/* a mesma mola em blocos de meia hora */
   float x=gd_rolar(&gv_tmin_v,gv_tmin/30.0f,(float)gv_tdesl/30.0f)*30.0f;
   gv_tmin=fabsf(x-(float)gv_tdesl)<.05f?(float)gv_tdesl:x;}
  GfxRecorteAnt ant=gfx_recorte_dentro(d.x,y0-2,d.w,bottom-y0+4);
  float og=gfx_opacidade_grupo,alta=gv_ff_de(&donoAlta,0,gd_linha_alta());
  const float passo=GV_ROW_H+GD_LIN_VAO;
  float entra=gd_grade_trocar(d,y0,bottom);
  /* A linha que nao cabe inteira parada fica escondida; na rolagem ela entra
   * aos poucos, na conta do que ja passou da borda. */
  float sobra=assenta+2-(y0+(float)vis*passo+(gd_linha_alta()?GV_ROW_H_FOC-GV_ROW_H:0));
  float frac0=viaja>0?0:anim_clamp(sobra/GV_ROW_H,0,.9f);
  int i0=(int)floorf(gv_rol);
  float cur=y0,fr=gv_rol-(float)i0;
  int foco_grade=gv_zone==0&&!gv_overlay()&&!gv_side_open&&!gd_doca_opcoes_sem_input();
  gd_foco_grade=(GfxRect){0};
  for(int i=i0;i<gv_off+gv_n&&cur<bottom+2;i++){
    if(i<gv_off)continue;
    GVCh *c=&gv_ch[i-gv_off];
    int foc=i==gv_lin,id=(int)gv_ff_hash(c->id);
    int row_carregando=!c->np&&guia_canal_epg_estado(c->id)==-1;
    GDLinhaFoco k={gv_ff_de(&donoLin,id,foc&&gd_linha_alta()),gv_ff_de(&donoFoco,id,foc),0,alta,NULL};
    float h=anim_mistura(GV_ROW_H,GV_ROW_H_FOC,k.lin);
    if(i==i0)cur-=fr*(h+GD_LIN_VAO);
    /* So a celula com foco de verdade usa o texto «Ate … · faltam»; fora
     * do foco a celula ao vivo alta mostra «Ao vivo · faltam N min». */
    EpgProg *pf=foc&&foco_grade&&!row_carregando?gv_prog(c):NULL;
    if(pf&&pf->ini>time(NULL)&&!gv_tfoc)pf=NULL;
    if(pf&&gd_cel_vista(d,pf)>8)k.pf=pf;
    /* Sem programa no ar visivel (canal sem EPG, intervalo ou grade
     * atrasada): o foco cobre a faixa inteira da linha. */
    int inteira=foc&&foco_grade&&!row_carregando&&!k.pf;
    k.faixa=gv_ff_de(&donoFaixa,id,inteira);
    if(inteira)gd_foco_grade=(GfxRect){gd_grade_x(d),cur,gd_grade_fim(d)-gd_grade_x(d)-10,h};
    else if(k.pf)gd_foco_grade=gd_cel_rect(d,k.pf,cur,h);
    float dentro=anim_clamp((bottom+2-cur)/h,0,1),a=dentro>=1?1:anim_clamp((dentro-frac0)/(1-frac0),0,1);
    if(a>.004f){
      gfx_opacidade_grupo=og*entra*a;
      gd_canal(d,cur,h,c,&k);
      gd_celulas(d,cur,h,c,&k,i);
      /* G-10: esqueleto de carregamento nao registra ponteiro_alvo nem foco. */
      if(!row_carregando&&cur+h<=bottom+2)ponteiro_alvo(d.x,cur,d.w,h,point_focus,point_activate,GD_ID_LINHA+i,0);
      gfx_opacidade_grupo=og;
      gd_cor((GfxRect){gd_col_x(d),cur+h+8,d.w-2*GD_PAD,1},0,NV_C_GLASS_DIVIDER,a*anim_clamp((bottom-cur-h-8)/6,0,1));
    }
    cur+=h+GD_LIN_VAO;
  }
  gfx_recorte_voltar(ant);
  gd_linha_k=alta;
  float seta=gv_ff_de(&donoSeta,0,gd_chevron()&&gv_top+vis<gv_match)*(1-viaja);
  if(seta>0){
    gfx_opacidade_grupo=og*seta;
    gd_icone("aj_chevron-down",gd_col_x(d),d.y+d.h-37,22,NV_C_EO_TEXT_MUTED);
    gfx_opacidade_grupo=og;
  }
}

/* --- Cartoes (G-13): canais agora e categorias dentro da dock -------------- */
typedef struct{const char *icone;char nome[64];int n;const char *grupo;}GdTile;
#define GD_CART_PASSO 78.0f     /* linha 77 + divisor 1 */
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
  d=gd_doca_parada(d);
  int rows=(int)((d.h-134-18+12)/162.0f);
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
  int s=gd_cart_scroll_limitado(nc,rows);
  gv_card_scroll=(float)gd_topo(s,gv_card/nc,rows,(nt+nc-1)/nc,1);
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
  GfxRect lista={lx,d.y+134,lw,4*GD_CART_PASSO-1};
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
      int passos=(int)(gd_cart_wheel/GD_CART_PASSO);
      if(!passos)return 1;
      gd_cart_wheel-=passos*GD_CART_PASSO;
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
/* Rolagem dos Cartoes: a lista e as categorias andam com a mola da grade
 * (T21_SCROLL). A janela copiada comeca na primeira linha visivel, entao o que
 * sai por cima usa os textos guardados do ultimo desenho. */
typedef struct{int i;char nome[160],titulo[256],meta[300],logo[600],base[160];}GdCartLinha;
static GdCartLinha gd_cart_guardada[16];
static float gd_cart_rol_l,gd_cart_rol_lv,gd_cart_rol_t,gd_cart_rol_tv;
static char gd_cart_rol_chave[128];
static unsigned gd_cart_rol_quadro;
/* A lista do filtro anterior, que sai em fusao embaixo da nova. */
static GdCartLinha gd_cart_sai[5];
static float gd_cart_sai_dy;
static GDTroca gd_troca_lista;
static void gd_cart_lista_guardar(void){
  int i0=(int)floorf(gd_cart_rol_l);gd_cart_sai_dy=gd_cart_rol_l-(float)i0;
  for(int k=0;k<5;k++){const GdCartLinha *g=&gd_cart_guardada[(i0+k)&15];if(g->i==i0+k&&k-gd_cart_sai_dy<4)gd_cart_sai[k]=*g;else gd_cart_sai[k].i=-1;}
  gd_troca_bater(&gd_troca_lista);
}
/* Seta presa: a mola atrasa, mas a linha em foco nunca some da janela. */
static float gd_cart_alcanca(float rol,int lin,int vis){
  return gd_segura(1)?anim_clamp(rol,(float)(lin-vis)+.5f,(float)lin+.5f):rol;
}
static void gd_cart_rol_passo(int topo_l,int topo_t){
  char chave[128];snprintf(chave,sizeof chave,"%s|%s",gv_grupo,gv_fonte);
  /* Entrar na pagina ou trocar de filtro assenta na hora: mola so para rolar. */
  int novo=strcmp(chave,gd_cart_rol_chave)||g5_quadro_seq-gd_cart_rol_quadro>1;
  if(g5_quadro_seq-gd_cart_rol_quadro>1)gd_troca_lista=(GDTroca){0};
  else if(novo)gd_cart_lista_guardar();
  if(novo){snprintf(gd_cart_rol_chave,sizeof gd_cart_rol_chave,"%s",chave);for(int k=0;k<16;k++)gd_cart_guardada[k].i=-1;}
  int primeiro=g5_quadro_seq!=gd_cart_rol_quadro;gd_cart_rol_quadro=g5_quadro_seq;
  if(novo||gv_reduzir_movimento()){
    gd_cart_rol_l=(float)topo_l;gd_cart_rol_t=(float)topo_t;gd_cart_rol_lv=gd_cart_rol_tv=0;return;
  }
  if(!primeiro)return;
  gd_cart_rol_l=gd_rolar(&gd_cart_rol_lv,gd_cart_rol_l,(float)topo_l);
  gd_cart_rol_t=gd_rolar(&gd_cart_rol_tv,gd_cart_rol_t,(float)topo_t);
  if(gv_zone==6){
    if(gd_cart_lado)gd_cart_rol_l=gd_cart_alcanca(gd_cart_rol_l,gd_cart_lin,4);
    else{GfxRect d=gd_doca();gd_cart_rol_t=gd_cart_alcanca(gd_cart_rol_t,gv_card/gd_cart_cols(d),gd_cart_rows(d));}
  }
  if(fabsf(gd_cart_rol_l-topo_l)<.002f&&fabsf(gd_cart_rol_lv)<.01f){gd_cart_rol_l=(float)topo_l;gd_cart_rol_lv=0;}
  if(fabsf(gd_cart_rol_t-topo_t)<.002f&&fabsf(gd_cart_rol_tv)<.01f){gd_cart_rol_t=(float)topo_t;gd_cart_rol_tv=0;}
}
static void gd_cart_linha(const GdCartLinha *g,GfxRect base,float f){
  GfxRect r=gv_ff_ceder(base,f);float v=gv_ff_tinta(f),lw=base.w;
  gd_papel_foco(r,NV_R_TILE,f);
  /* Quadro 112 x 63 da prancha: o guia nao recebe foto do programa, entao
   * leva a logo do canal (ou a letra) na mesma peca. */
  {GfxRect q={r.x+8,r.y+7,112,63};
   gd_cor(q,10,gd_mistura(ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,NV_C_GLASS_SOLID,v),1);
   if(g->logo[0])guia_logo_desenhar(g->logo,g->base,q,84,43,1,1);
   else{char ini[8];gv_iniciais(g->nome,ini,sizeof ini);gd_tx(GD_TITLE,ini,NV_C_GLASS_FG,q.x+(q.w-gd_larg(GD_TITLE,ini))*.5f,q.y+(q.h-gd_caixa(GD_TITLE))*.5f,q.w);}}
  gd_tx(GD_PAPEL(25,NV_TXT_TITLE_WEIGHT),g->titulo,gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v),r.x+140,r.y+11,lw-156);
  gd_tx(GD_PAPEL(19,NV_TXT_CAPTION_WEIGHT),g->meta,gd_mistura(NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v),r.x+140,r.y+43,lw-156);
  gd_cor((GfxRect){base.x,base.y+77,lw,1},0,NV_C_GLASS_DIVIDER,1);
}
static void gd_cartoes(GfxRect d){
  if(!gd_doca_opcoes_sem_input())ponteiro_rolagem(gd_cart_rolar);
  int nc=gd_cart_cols(d);
  float y=d.y+134,lx=d.x+GD_PAD,lw=d.w-2*GD_PAD-24-(nc*277.0f-12);
  int foco=gv_zone==6&&!gv_overlay()&&!gv_side_open&&!gd_doca_opcoes_sem_input();
  int rows=gd_cart_rows(d),nt=gd_tile_count(),scroll=gd_cart_scroll_limitado(nc,rows);
  gd_cart_rol_passo(gv_off,scroll);
  int anda=gd_cart_rol_l!=(float)gv_off,i0=(int)floorf(gd_cart_rol_l),i1=(int)ceilf(gd_cart_rol_l)+4;
  if(i0<0)i0=0;
  static char donoLinha,donoTile;
  GfxRecorteAnt clip={0};
  float og=gfx_opacidade_grupo,sai=gd_troca_sai(&gd_troca_lista);
  gd_troca_lista.ms+=gv_dt*1000;
  if(sai>0){
    gfx_opacidade_grupo=og*sai;clip=gfx_recorte_dentro(lx-12,y-6,lw+24,4*GD_CART_PASSO+6);
    for(int k=0;k<5;k++)if(gd_cart_sai[k].i>=0)gd_cart_linha(&gd_cart_sai[k],(GfxRect){lx,y+((float)k-gd_cart_sai_dy)*GD_CART_PASSO,lw,77},0);
    gfx_recorte_voltar(clip);
  }
  gfx_opacidade_grupo=og*gd_troca_entra(&gd_troca_lista);
  if(anda)clip=gfx_recorte_dentro(lx-12,y-6,lw+24,4*GD_CART_PASSO+6);
  for(int i=i0;i<i1;i++){
    int k=i-gv_off,vis=k>=0&&k<4;
    if(i>=gv_match||k>=gv_n)continue;
    GdCartLinha *g=&gd_cart_guardada[i&15];
    float f=gv_ff_de(&donoLinha,i,foco&&gd_cart_lado&&i==gd_cart_lin);
    if(k>=0){
      GVCh *c=&gv_ch[k];char hi[16];
      g->i=i;{const char *n=gv_nome_disp(c,g->nome,sizeof g->nome);if(n!=g->nome)snprintf(g->nome,sizeof g->nome,"%s",n);}
      snprintf(g->logo,sizeof g->logo,"%s",c->logo);snprintf(g->base,sizeof g->base,"%s",c->nome);
      EpgProg *p=gv_prog(c),nx;
      snprintf(g->titulo,sizeof g->titulo,"%s",p?p->titulo:g->nome);
      if(p&&gv_proximo_apos(c->id,p,&nx)){gd_hora(nx.ini,hi,sizeof hi);
        snprintf(g->meta,sizeof g->meta,"%s · %s · %s",g->nome,hi,nx.titulo);}
      else{int m=snprintf(g->meta,sizeof g->meta,"%s · ",g->nome);
        if(m>0&&m<(int)sizeof g->meta)snprintf(g->meta+m,sizeof g->meta-m,i18n("Canal %d"),c->num);}
    }else if(g->i!=i)continue;
    GfxRect base={lx,y+((float)i-gd_cart_rol_l)*GD_CART_PASSO,lw,77};
    GfxTransforma pose=gv_ff_ini(&donoLinha,i,foco&&gd_cart_lado&&i==gd_cart_lin,base,1);
    gd_cart_linha(g,base,f);
    gfx_transforma_por(pose);
    if(vis)ponteiro_alvo(base.x,y+(float)k*GD_CART_PASSO,base.w,base.h,point_focus,point_activate,GD_ID_CARTAO+i,0);
  }
  if(anda)gfx_recorte_voltar(clip);
  gfx_opacidade_grupo=og;
  float tx0=lx+lw+24;
  int anda_t=gd_cart_rol_t!=(float)scroll,l0=(int)floorf(gd_cart_rol_t),l1=(int)ceilf(gd_cart_rol_t)+rows;
  if(l0<0)l0=0;
  if(anda_t)clip=gfx_recorte_dentro(tx0-12,y-6,nc*277.0f+12,rows*162.0f);
  for(int k=l0*nc;k<l1*nc&&k<nt;k++){
    GdTile t;if(!gd_tile_get(k,&t))continue;
    int lin=k/nc;
    float f=gv_ff_de(&donoTile,k,foco&&!gd_cart_lado&&k==gv_card),v=gv_ff_tinta(f),px=tx0+(k%nc)*277.0f;
    GfxRect r=gv_ff_ceder((GfxRect){px,y+((float)lin-gd_cart_rol_t)*162.0f,265,150},f);
    GfxTransforma pose=gv_ff_ini(&donoTile,k,foco&&!gd_cart_lado&&k==gv_card,r,1);
    if(f<1)gd_cor(r,18,ajustes_vidro()?NV_C_GLASS_INFO:NV_C_SOLID_INFO,1);
    gd_papel_foco(r,18,f);
    unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
    gd_icone(t.icone,r.x+18,r.y+14,28,ink);
    gd_tx(GD_BODYL_SEL,t.nome,ink,r.x+18,r.y+83,r.w-36);
    char sub[48];snprintf(sub,sizeof sub,i18n(t.n==1?"%s canal":"%s canais"),gd_int(t.n));
    gd_tx(GD_APOIO,sub,gd_mistura(NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v),r.x+18,r.y+114,r.w-36);
    gfx_transforma_por(pose);
    if(lin>=scroll&&lin<scroll+rows)ponteiro_alvo(px,y+(float)(lin-scroll)*162.0f,265,150,point_focus,point_activate,GD_ID_TILE+k,0);
  }
  if(anda_t)gfx_recorte_voltar(clip);
}

/* --- vazio sem fonte (G-09): a dock assenta no conteudo -------------------- */
static void gd_vazio_desenhar(GfxRect d){
  float y=d.y+106;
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
    gd_tx(GD_BODY,i18n("Use uma lista M3U, uma conta Xtream ou um arquivo XMLTV para montar a grade."),NV_C_GLASS_FG_88,d.x+GD_PAD,y+50,1400);
    struct{int id;const char *t,*i;}b[]={{1700,"Lista M3U","aj_list"},{1701,"Conta Xtream","aj_key-round"},{1702,"XMLTV","aj_calendar"},{1703,"Digitar no celular","aj_smartphone"}};
    float x=d.x+GD_PAD;
    if(focus<1100&&gv_zone!=5&&gv_reg)focus=1700;
    for(int k=0;k<4;k++)x+=gd_pilula(b[k].id,b[k].i,i18n(b[k].t),x,y+91,56,0)+12;
  }
  gv_reg=reg;
}

/* --- biblioteca lateral (G-12 / T10-lat) ----------------------------------- */
static void gd_lado_linha(int idx,const char *icone,const char *nome,const char *conta,float y){
  static char dono;int foc=gv_side_open&&!gv_overlay()&&idx==gv_sb_foc();
  float f=gv_ff_de(&dono,idx,foc),v=gv_ff_tinta(f);
  GfxRect r=gv_ff_ceder((GfxRect){GV_X+24,y,312,43},f);
  GfxTransforma pose=gv_ff_ini(&dono,idx,foc,r,1);
  gd_papel_foco(r,NV_R_TILE,f);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
  unsigned c_ink=gd_mistura(NV_C_GLASS_FG_88,GD_PAPEL_TINTA,v);
  gd_icone(icone,r.x+20,r.y+10,24,ink);
  float cw=conta&&conta[0]?gd_larg(GD_CAP,conta):0;
  gd_tx(GD_BODYL,nome,ink,r.x+60,r.y+8,r.w-80-cw-8);
  if(cw>0)gd_tx(GD_CAP,conta,c_ink,r.x+r.w-20-cw,r.y+12,cw+4);
  gfx_transforma_por(pose);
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
  gd_sombra(p,GD_RAIO,alfa);
  gd_painel(p,GD_RAIO,1,1);
  if(!gv_total_n){
    gd_grupo(i18n("Biblioteca"),GV_X+24,171);
    txt_bloco(GD_BODY,i18n("Categorias e pastas aparecem ao adicionar uma lista."),GFX_TOK_BYTES(NV_C_GLASS_FG_66),GV_X+24,210,312,30,1,3);
    gfx_sem_transformar();gfx_opacidade_grupo=og;return;
  }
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
static void gd_corpo(GfxRect d){
  if(gv_match<1){
    gd_faixa_desenhar(d);
    float og=gfx_opacidade_grupo,entra=gd_grade_trocar(d,gd_lin_y(d),gd_lin_fim(d));
    gfx_opacidade_grupo=og*entra;gd_filtro_vazio(d,0);gfx_opacidade_grupo=og;
    if(gv_cartoes())gd_cartoes(d);
  }
  else if(gv_cartoes())gd_cartoes(d);
  else{gd_faixa_desenhar(d);gd_grade(d);}
}
/* Troca Grade <-> Cartoes: o corpo velho sai embaixo do novo, na mesma dock. */
static void gd_corpo_trocar(GfxRect d){
  float og=gfx_opacidade_grupo,sai=gd_troca_sai(&gd_troca_cart);
  if(sai>0){
    float dt=gv_dt;int reg=gv_reg,ptr=gd_sem_ponteiro,sf=sem_foco,pa=gv_ff_parado;
    char pg[sizeof gv_pagina];snprintf(pg,sizeof pg,"%s",gv_pagina);
    snprintf(gv_pagina,sizeof gv_pagina,"%s",gv_cartoes()?"grade":"cartoes");
    gv_dt=0;gv_reg=0;gd_sem_ponteiro=1;sem_foco=1;gv_ff_parado=1;gfx_opacidade_grupo=og*sai;
    gd_corpo(d);
    snprintf(gv_pagina,sizeof gv_pagina,"%s",pg);
    gv_dt=dt;gv_reg=reg;gd_sem_ponteiro=ptr;sem_foco=sf;gv_ff_parado=pa;
  }
  gfx_opacidade_grupo=og*gd_troca_entra(&gd_troca_cart);
  gd_corpo(d);gfx_opacidade_grupo=og;
}
/* A dock pode ser pintada junto do fundo, ANTES do heroi: parada, opaca, sem troca de
 * pagina no meio e sem o heroi por baixo dela. No material solido sobre fundo liso ela ja
 * e uma camada so: a copia nao tiraria nada. */
static int gd_doca_parada_na_cena(int vm5,GfxRect *d){
  if(!gfx_cena_ligada||vm5||gfx_opacidade_grupo!=1||gv_pag_t<1||gv_pag_ms<80||g5_sai_ms<80
     ||gv_pag_copia_ms<80||strcmp(gv_pag_ult,gv_overlay()?gv_pagina:screen)
     ||!strncmp(gv_pag_ult,"esportes-",9)||gd_doca_opcoes.alfa!=1||gd_doca_opcoes_movendo()
     ||gd_doca_t5_oculta_visual()||(!ajustes_vidro()&&gd_fundo_liso()))return 0;
  *d=gd_doca();
  return d->y>=GD_TOPO_BAIXA||gd_vazio()||gd_cat_mix>=1||gd_heroi_alfa()<=.01f;
}
static void gd_pagina(int folha_fechando){
  /* T4: heroi usa f05_t4_heroi_alfa(mola) no normal e fade 120 ms no reduzido;
   * a dock permanece em opacidade 1.0 no movimento reduzido (G-02). */
  if(!gd_vazio()&&gd_cat_mix<1)gd_heroi(gd_heroi_alfa()*(gd_cat_mix>0?(float)f05_t4_heroi_alfa((double)gd_cat_mix):1));
  float alfa=gd_doca_opcoes.alfa;
  if(gd_doca_t5_oculta_visual()){
    float k=(float)f05_ilha_caixa_frac(&gd_ilha_est);
    if(k<=0.0f)k=gv_folha_t;
    alfa*=fmaxf(0.0f,1.0f-k);
  }
  if(alfa<=0.002f)return;
  GfxRect d=gd_doca();
  int movendo=gd_doca_opcoes_movendo();
  if(movendo&&!gd_doca_opcoes.reduzido)d.y+=(float)NV_MOTION_ENTER_DY*(1-alfa);   /* o mesmo curso nos dois sentidos: inverter nao salta */
  float og=gfx_opacidade_grupo;
  gfx_opacidade_grupo=og*alfa;
  if(movendo&&ajustes_vidro()){
    int aro=gfx_vidro_sem_aro;gfx_vidro_sem_aro=1;
    gfx_material_tv_regional(d,GD_RAIO/d.h,GFX_MAT_ILHA,1,gd_doca_opcoes.ocultar||folha_fechando);
    gfx_vidro_sem_aro=aro;
    gd_painel_cor(d,GD_RAIO,0,1);
  }else if(!gd_doca_na_cena)gd_painel(d,GD_RAIO,0,1);
  int ponteiro=gd_sem_ponteiro;
  int sem_input=gd_doca_opcoes_sem_input();
  gd_sem_ponteiro=ponteiro||sem_input;
  int reg=gv_reg;gv_reg=gv_lista()&&!gv_overlay()&&!sem_input;
  gd_controles(d);
  gv_reg=reg;
  if(gd_vazio())gd_vazio_desenhar(d);
  else{
    /* G-17: a grade de categorias entra enquanto a dock cresce; a pagina de
     * baixo sai na primeira metade. Os fixados ficam parados nas duas. */
    float m=gd_cat_mix,oc=gfx_opacidade_grupo;int reg9=gv_reg,cat=gv_zone==9;
    if(m>0){gd_fixados(d);gd_fixados_so_medida=1;}
    if(m<.5f){
      gfx_opacidade_grupo=oc*(1-2*m);
      if(cat){gv_reg=0;gd_sem_ponteiro=1;}
      gd_favoritos(d);
      gd_corpo_trocar(d);
    }
    gv_reg=reg9;gd_sem_ponteiro=ponteiro||sem_input;
    if(m>0){
      gfx_opacidade_grupo=oc*anim_clamp((m-.3f)/.7f,0,1);
      if(!cat){gv_reg=0;gd_sem_ponteiro=1;}
      gd_categorias(d);
      gv_reg=reg9;
    }
    gd_fixados_so_medida=0;gfx_opacidade_grupo=oc;
  }
  gd_sem_ponteiro=ponteiro;
  gfx_opacidade_grupo=og;
}

/* --- Ilha crescida: folhas (T5), Ir para canal (G-07) e PIN (V-05) ---------- */
/* Ajustes da grade, pastas e estados de fonte: na TV sao a mesma Ilha das
 * outras folhas do guia; desktop e celular seguem com a folha larga. */
static int gd_folha_ajuste(const char *s){
  return layout_tv_ativo()&&(!strcmp(s,"ajustes")||!strcmp(s,"pastas")||!strcmp(s,"erros")
    ||(!strncmp(s,"epg-",4)&&strcmp(s,"epg-saude")));
}
static int gd_folha_ilha(const char *s){
  return gd_folha_ajuste(s)||!strcmp(s,"opcoes")||!strcmp(s,"canal-opcoes")||!strcmp(s,"vincular-epg")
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
    ||gs_ilha_aberta()||mv_ilha_aberta()
    ||(gv_sai_t>0&&gv_sai[0]&&(gd_folha_ilha(gv_sai)||!strcmp(gv_sai,"numero")));
}
/* Com uma Ilha do guia aberta, ou no Multiview (que tem botoes nesse canto), o
 * aviso global espera embaixo, sem vencer, e volta quando o canto livra. */
int g5ui_cobre_ilha(void){
  return layout_tv_ativo()&&g5ui_active()&&(gd_ilha_aberta()||!strncmp(screen,"multiview-",10));
}
static void gd_ilha_sync_est(void){
  gd_ilha_k=(float)f05_ilha_caixa_frac(&gd_ilha_est);
  gd_ilha_forma_a=(float)f05_ilha_forma_alfa(&gd_ilha_est);
  gd_ilha_a=(float)f05_ilha_conteudo_alfa_atual(&gd_ilha_est);
  /* Reduzido: a folha assenta no lugar, entao o texto dela espera a dock sair. */
  if(gd_ilha_est.reduzido)gd_ilha_a=fmaxf(0,1.5f*gd_ilha_a-.5f);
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
      f05_trecho_iniciar(&gd_folha_w_tr,w0,(double)fw,red?0.0:F05_DUR_ILHA_MOLA_MS);
      f05_trecho_iniciar(&gd_folha_h_tr,h0,(double)fh,red?0.0:F05_DUR_ILHA_MOLA_MS);
      if(!red&&gv_dt>0.0f){
        f05_trecho_avancar(&gd_folha_w_tr,(double)gv_dt*1000.0,0);
        f05_trecho_avancar(&gd_folha_h_tr,(double)gv_dt*1000.0,0);
      }
      gd_folha_morph_ativo=1;
    }else if(gd_folha_morph_ativo==1&&(fabs(gd_folha_h_tr.alvo-(double)fh)>0.5||fabs(gd_folha_w_tr.alvo-(double)fw)>0.5)){
      f05_trecho_retarget_folha(&gd_folha_w_tr,(double)fw,gv_reduzir_movimento()?0.0:F05_DUR_ILHA_MOLA_MS);
      f05_trecho_retarget_folha(&gd_folha_h_tr,(double)fh,gv_reduzir_movimento()?0.0:F05_DUR_ILHA_MOLA_MS);
    }
  }
  float efw=gd_folha_morph_ativo==1?(float)f05_trecho_valor_folha(&gd_folha_w_tr):fw;
  float efh=gd_folha_morph_ativo==1?(float)f05_trecho_valor_folha(&gd_folha_h_tr):fh;
  if(!gd_folha_so_conteudo&&gv_reg){gd_folha_w_vis=efw;gd_folha_h_vis=efh;gd_folha_h_ok=1;}
  float fx=GD_ILHA_R-efw;
  GfxRect alvo={fx,GD_ILHA_Y,efw,efh};
  GfxRect r=gd_ilha_rect(alvo);
  float raio=(float)f05_mix(GD_CAPS_H*.5,NV_R_ISLAND,gd_ilha_k);
  if(!gd_folha_so_conteudo){
    gd_sombra(r,raio,gd_ilha_forma_a);
    if(ajustes_vidro()&&layout_tv_ativo()&&!gv_reg&&!strcmp(screen,"opcoes")&&gd_doca_opcoes_movendo()){
      if(!gfx_vidro_fosco_efetivo())gd_cor(r,raio,NV_C_FLOW00_HERO_SCRIM_90,gd_ilha_forma_a);
      {int aro=gfx_vidro_sem_aro;gfx_vidro_sem_aro=1;
       gfx_material_tv_regional(r,raio/r.h,GFX_MAT_MODAL,gd_ilha_forma_a,0);
       gfx_vidro_sem_aro=aro;}
      gd_painel_cor(r,raio,1,gd_ilha_forma_a);
    }else gd_painel(r,raio,1,gd_ilha_forma_a);
    /* A hora cresce de D21 para Title junto com a forma; nas folhas do lote 6
     * fica em D21. Uma unica linha de relogio, sem fade no reduzido. */
    if(gd_texto_inter)gd_relogio(r.x+r.w,1);
    else gd_relogio_cresce(r.x+r.w,gd_ilha_k,0);
  }
  gd_folha_og=gfx_opacidade_grupo;gfx_opacidade_grupo=gd_folha_og*gd_ilha_a;
  /* O conteudo fica dentro da forma enquanto ela cresce ou encolhe (T5). */
  gd_folha_clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);gd_folha_recorta=1;
  gd_tx(GD_TITLE,tit,NV_C_GLASS_FG,fx+GD_PAD,47,efw>220.0f?efw-210.0f:120.0f);
  gd_cor((GfxRect){fx,gd_texto_inter?95.0f:97.0f,efw,1},0,NV_C_GLASS_DIVIDER,1);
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
  float H=862;
  gd_texto_inter=1;gd_pad_pilula=16.0f;
  gd_folha_corpo(H,i18n("Opções do Guia"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  float top=96,bot=GD_ILHA_Y+H-24;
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
  float y=116-gd_aj_rolar;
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
  gd_linha(5110,"aj_layers",i18n("Altura do guia"),i18n("Baixa exibe o programa. Alta exibe mais canais."),i18n(gd_doca_alta?"Alta":"Baixa"),x,y+31,w);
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
  gd_op_marca(5133,y,64);gd_linha(5133,"aj_smartphone",i18n("Editar no celular"),i18n("Renomeie, oculte e reordene canais"),gd_seta,x,y,w);y+=76;
  gd_op_marca(5134,y,64);gd_linha(5134,"aj_sliders-horizontal",i18n("Mais opções da grade"),i18n("Prévia, vidro, controle parental e diagnóstico"),gd_seta,x,y,w);
  gd_op_fim=y+64+gd_aj_rolar;
  gd_vis_y0=-1e9f;gd_vis_y1=1e9f;
  gfx_recorte_voltar(clip);
  gd_folha_fim();
  gd_texto_inter=0;gd_pad_pilula=24.0f;
}
/* G-14 · Opcoes do canal (OK longo): 7 acoes da prancha R5FjPw; Vincular EPG abre G-05. */
static void gd_canal_folha(void){
  GVCh *c=gv_canal_focado_ou_primeiro();
  char disp[160],tt[200],sub[200],fn[80];
  const char *nd=c?gv_nome_disp(c,disp,sizeof disp):"";
  if(c)snprintf(tt,sizeof tt,"%d %s",c->num,nd);else tt[0]=0;
  gd_folha_corpo_w(640,625,tt);
  if(!c){gd_folha_fim();return;}
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  const char *trot=tier==EPG_TIER_PROVEDOR?"Provedor":tier==EPG_TIER_PUBLICO?"EPG público":tier==EPG_TIER_MANUAL?"Manual":"Sem grade";
  if(fn[0]&&strcmp(fn,i18n(trot)))snprintf(sub,sizeof sub,"%s · %s · %s",i18n("EPG"),i18n(trot),fn);
  else snprintf(sub,sizeof sub,"%s · %s",i18n("EPG"),i18n(trot));
  gd_tx(GD_BODY,sub,NV_C_GLASS_FG_88,x,118,w);
  gd_linha(1920,"aj_star",i18n(c->fav?"Remover dos favoritos":"Adicionar aos favoritos"),NULL,NULL,x,159,w);
  gd_linha(1921,"aj_pencil",i18n("Editar nome do canal"),NULL,NULL,x,218,w);
  snprintf(sub,sizeof sub,i18n("%s · alterar fonte da grade"),i18n(trot));
  gd_linha(1923,"aj_calendar",i18n("Vincular canal ao EPG"),sub,NULL,x,277,w);
  gd_linha(1924,"aj_search",i18n("Buscar logo do canal"),NULL,NULL,x,360,w);
  gd_linha(1925,"aj_folders",i18n("Adicionar à pasta"),NULL,NULL,x,419,w);
  /* O mesmo programa que o OK marca (gv_activate): o focado se ainda nao
   * comecou, senao o proximo do canal. */
  time_t now=time(NULL);EpgProg *p=gv_prog(c),nx;char hi[16];
  if(!p||p->ini<=now)p=guia_programa_proximo(c->id,now,0,&nx)&&nx.ini>now?&nx:NULL;
  if(p){gd_hora(p->ini,hi,sizeof hi);snprintf(sub,sizeof sub,"%s · %s",p->titulo,hi);}else snprintf(sub,sizeof sub,"%s",i18n("Sem programação"));
  gd_linha(1926,"aj_bell",i18n("Criar lembrete"),sub,NULL,x,478,w);
  {EpgProg *g=gv_prog(c);
   int ok=dvr_suportado(NULL,0),grav=ok&&g&&dvr_agendado(c->id,g->ini);
   if(!ok)snprintf(sub,sizeof sub,"%s",i18n("Indisponível nesta TV"));
   else if(g){gd_hora(g->fim,hi,sizeof hi);snprintf(sub,sizeof sub,i18n("%s · até %s"),g->titulo,hi);}
   else snprintf(sub,sizeof sub,"%s",i18n("Gravar 1h agora"));
   gd_linha(1916,"aj_circle-dot",i18n(grav?"Cancelar gravação":"Gravar programa"),sub,NULL,x,561,w);}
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
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  const char *nd=c?gv_nome_disp(c,disp,sizeof disp):"";
  if(c)snprintf(buf,sizeof buf,i18n("Escolha a fonte da programação da %s (canal %d)."),nd,c->num);else buf[0]=0;
  /* Nome comprido quebra em duas linhas e empurra o resto da folha. */
  float mais=c&&gd_larg(GD_BODY,buf)>w?27.0f:0.0f;
  float ylista=318+mais,ymais=ylista+(gv_epg_nsug?gv_epg_nsug*GD_LINHA_PASSO:29+59+59);
  gd_folha_corpo_w(640,(int)(c?ymais+38+GD_LINHA_PASSO+GD_LINHA_H+28-GD_ILHA_Y:300),i18n("Vincular canal ao EPG"));
  if(!c){gd_folha_fim();return;}
  if(mais>0)txt_bloco(GD_BODY,buf,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,118,w,27,GFX_TOK_A(NV_C_GLASS_FG_88),2);
  else gd_tx(GD_BODY,buf,NV_C_GLASS_FG_88,x,118,w+4);
  gd_grupo(i18n("Fonte atual"),x,159+mais);
  int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  const char *trot=tier==EPG_TIER_PROVEDOR?"Provedor":tier==EPG_TIER_PUBLICO?"EPG público":tier==EPG_TIER_MANUAL?"Manual":"Sem grade";
  {EpgProg pa;char hi[16];
   if(guia_programa_agora(c->id,time(NULL),&pa)&&pa.titulo){gd_hora(pa.ini,hi,sizeof hi);snprintf(buf,sizeof buf,"%s · %s %s",fn[0]?fn:i18n(trot),hi,pa.titulo);}
   else snprintf(buf,sizeof buf,"%s",fn[0]?fn:i18n(trot));
   gd_linha(0,"aj_radio-tower",i18n(trot),buf,i18n("Em uso"),x,197+mais,w);}
  gd_grupo(i18n("Escolha manual"),x,280+mais);
  if(gv_epg_nsug>0){
    for(int i=0;i<gv_epg_nsug&&i<3;i++){
      int ep=gv_epg_sug[i];const char *ef=epg_canal_fonte(ep);int prov=ef&&ef[0];
      const char *nm=epg_canal_nome(ep)[0]?epg_canal_nome(ep):epg_canal_id(ep);
      char rot[200];snprintf(rot,sizeof rot,"%s (%s)",nm,prov?i18n("Provedor"):gd_ctx("Público (guia)"));
      snprintf(buf,sizeof buf,i18n("%s · %d%% de correspondência"),prov?ef:i18n("Open EPG"),gd_epg_pct[i]);
      gd_linha(5141+i,prov?"aj_radio-tower":"aj_globe",rot,buf,NULL,x,ylista+i*GD_LINHA_PASSO,w);
    }
  }else{
    gd_tx(GD_APOIO,i18n("Nenhuma sugestão na grade carregada"),NV_C_TEXT_SECONDARY,x+20,ylista,w-40);
    gd_linha(5140,"aj_search",i18n("Buscar canal"),NULL,NULL,x,ylista+29,w);
    gd_linha(5146,"pl_chevron-left",i18n("Voltar"),NULL,NULL,x,ylista+88,w);
  }
  gd_grupo(i18n("Mais"),x,ymais);
  gd_linha(5144,"aj_rotate-ccw",i18n("Voltar à seleção automática"),i18n("Usar a grade do provedor"),NULL,x,ymais+38,w);
  gd_linha(5145,"aj_eye-off",i18n("Desativar programação"),i18n("O canal ficará sem grade"),NULL,x,ymais+38+GD_LINHA_PASSO,w);
  gd_folha_fim();
}

/* G-15 · Saude do EPG: fontes ativas paginadas em 1970..1974 (sem colidir com 1975). */
#define GD_SAUDE_PAG 5
#define GD_SAUDE_MAX 64
typedef struct{int tipo,fonte_idx,falha_ou_cache;char tit[128],sub[200];}GdSaudeItem;
static GdSaudeItem gd_saude_itens[GD_SAUDE_MAX];
static int gd_saude_total,gd_saude_pag;
/* «1.392 de 1.419», com o milhar do idioma. */
static const char *gd_de(int a,int b){
  static char t[64];snprintf(t,sizeof t,i18n("%s de %s"),gd_int(a),gd_int(b));return t;
}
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
    const char *st=f.saude==LTV_SAUDE_CARREGANDO?"Carregando…":f.saude==LTV_SAUDE_FORA?"Falha na conexão":f.deCache?"Lista salva":"Guia atualizado";
    int c_com=(n_prov<=1&&pv>0)?pv:f.comGuia;
    int c_tot=(n_prov<=1&&tot>0)?tot:f.canais;
    snprintf(it->sub,sizeof it->sub,"%s · %s",gd_de(c_com,c_tot),i18n(st));
    if(n_prov==0)break;
  }
  if(gd_saude_total==0){
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=0;it->fonte_idx=-1;
    snprintf(it->tit,sizeof it->tit,"%s",i18n("Provedor"));
    snprintf(it->sub,sizeof it->sub,"%s · %s",gd_de(pv,tot),i18n("Guia atualizado"));
  }
  if(gd_saude_total<GD_SAUDE_MAX){
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=1;it->fonte_idx=-1;
    const char *st_pub=guia_epg_carregando()?"Carregando…":"Atualizado";
    snprintf(it->tit,sizeof it->tit,"%s",i18n("EPG público (iptv-org)"));
    snprintf(it->sub,sizeof it->sub,i18n("%s de %s com guia · %s"),gd_int(pu),gd_int(tot),i18n(st_pub));
  }
  if(gd_saude_total<GD_SAUDE_MAX){
    GdSaudeItem *it=&gd_saude_itens[gd_saude_total++];
    memset(it,0,sizeof *it);it->tipo=2;it->fonte_idx=-1;
    snprintf(it->tit,sizeof it->tit,"%s",i18n("Manual"));
    snprintf(it->sub,sizeof it->sub,i18n(ma==1?"%s canal vinculado · Lista salva":"%s canais vinculados · Lista salva"),gd_int(ma));
  }
  int pag_max=gd_saude_total>0?(gd_saude_total-1)/GD_SAUDE_PAG:0;
  if(gd_saude_pag<0)gd_saude_pag=0;
  if(gd_saude_pag>pag_max)gd_saude_pag=pag_max;
}
static void gd_saude_folha(void){
  gd_saude_montar();
  int ini=gd_saude_pag*GD_SAUDE_PAG;
  int vis=gd_saude_total-ini;if(vis>GD_SAUDE_PAG)vis=GD_SAUDE_PAG;if(vis<1)vis=1;
  float H=159+(float)vis*105.0f+72+19+28-GD_ILHA_Y;
  gd_folha_corpo_w(640,(int)(H+0.5f),i18n("Saúde do EPG"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD,y=159;
  gd_tx(GD_BODY,i18n("Provedor · Público · Manual"),NV_C_GLASS_FG_88,x,118,w);
  float bw=gd_pilula_w("aj_rotate-cw",i18n("Recarregar EPG"),56);
  for(int k=0;k<vis&&ini+k<gd_saude_total;k++){
    const GdSaudeItem *it=&gd_saude_itens[ini+k];
    float pw=gd_pilula_wf(1970+k,"aj_rotate-cw",i18n("Recarregar EPG"),56);
    gd_tx(GD_BODYL,it->tit,NV_C_GLASS_FG,x+20,y+10,w-bw-40);
    gd_tx(GD_APOIO,it->sub,NV_C_TEXT_SECONDARY,x+20,y+39,w-bw-28);
    gd_pilula(1970+k,"aj_rotate-cw",i18n("Recarregar EPG"),x+w-8-pw,y+8,56,0);
    gd_cor((GfxRect){x,y+88,w,1},0,NV_C_GLASS_DIVIDER,1);
    y+=105;
  }
  float bx=x;
  bx+=gd_pilula(1975,"aj_plus",i18n("Adicionar XMLTV"),bx,y,56,0)+12;
  if(gd_saude_pag>0)bx+=gd_pilula(1976,"aj_arrow-left",i18n("Anterior"),bx,y,56,0)+12;
  if(ini+vis<gd_saude_total)gd_pilula(1977,"aj_chevron-right",i18n("Próximo"),bx,y,56,0);
  gd_tx(GD_CAP,i18n("Se a atualização falhar, a grade atual será mantida."),NV_C_GLASS_FG_66,x,y+72,w);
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
        if(guia_programa_agora(id,now,&pa)&&pa.titulo)snprintf(a->sub,sizeof a->sub,i18n("Canal %d · %s · agora · %s"),a->num,qq[0]?qq:"TV",pa.titulo);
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
  float H=198+(gd_nach_canais?38.0f:0)+(n>gd_nach_canais?38.0f:0)+n*GD_LINHA_PASSO+(!n&&query[0]?38.0f:0)+(sem_res?72.0f:0)+56+28-GD_ILHA_Y;
  gd_folha_corpo_w(640,(int)(H+0.5f),i18n("Buscar"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  GfxRect campo={x,118,w,64};
  float f=gv_ff(5150),v=gv_ff_tinta(f);
  GfxTransforma pose=gv_ff_afunda(5150,campo);
  if(f<1)gd_cor(campo,NV_R_TILE,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
  gd_papel_foco(campo,NV_R_TILE,f);
  unsigned c_ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
  unsigned c_ph=gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v);
  gd_icone("aj_search",x+20,138,24,c_ink);
  float tw=gd_tx(GD_BODYL,query[0]?query:gd_ctx("Canais e programas (guia)"),query[0]?c_ink:c_ph,x+56,137,w-80);
  if(f>.5f&&query[0]){float pisca=gv_reduzir_movimento()?1:.55f+.45f*sinf(SDL_GetTicks()/180.0f);gd_cor((GfxRect){x+56+tw+12,136,2,28},0,c_ink,pisca);}
  gfx_transforma_por(pose);
  gd_alvo(5150,campo.x,campo.y,campo.w,campo.h);
  float y=198;
  if(gd_nach_canais){gd_grupo(i18n("Canais"),x,y);y+=38;}
  for(int i=0;i<n;i++){
    if(i==gd_nach_canais&&i<n){gd_grupo(i18n("Programas"),x,y);y+=38;}
    GdAchado *a=&gd_achados[i];
    const char *ic=a->tipo==SPOT_TV_CANAL?"aj_tv":a->ini<=time(NULL)?"aj_radio":"aj_calendar";
    gd_linha(5151+i,ic,a->nome,a->sub,NULL,x,y,w);y+=GD_LINHA_PASSO;
  }
  if(!n&&query[0]){gd_tx(GD_APOIO,i18n(gd_busca_completa?"Nada encontrado":"Carregando…"),NV_C_TEXT_SECONDARY,x,y,w);y+=38;}
  if(sem_res){gd_pilula(5158,"aj_x",i18n("Limpar busca"),x,y,56,0);y+=72;}
  float bx=x;
  bx+=gd_pilula(5156,"aj_mic",i18n("Voz"),bx,y,56,0)+12;
  gd_pilula(5157,"aj_smartphone",i18n("Usar celular"),bx,y,56,0);
  gd_folha_fim();
}

/* D-04a..d e D-08 extraidos para src/guiav5_dvr_comp.inc. */
static void gd_edremoto_folha(void);

/* G-07 · Ir para canal: 540 x 80 numa linha, sem traco, fio de 2 px em 2 s. */
static void gd_ircanal(void){
  GfxRect alvo={GD_ILHA_R-GD_IRCANAL_W,GD_ILHA_Y,GD_IRCANAL_W,GD_IRCANAL_H};
  GfxRect r=gd_ilha_rect(alvo);
  float raio=(float)f05_mix(GD_CAPS_H*.5,40.0,gd_ilha_k);
  gd_sombra(r,raio,gd_ilha_forma_a);
  gd_painel(r,raio,1,gd_ilha_forma_a);
  gd_relogio_cresce(r.x+r.w,gd_ilha_k,1);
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
  float dw=0;
  if(gv_numero[0]){
    /* Digitos em Display com o entreletra da prancha (-0,8). */
    float k=gfx_escala_txt();TXT_INI();
    TxtLinha l=(txt_linha_bruta)(GD_DISPLAY,"0",255,255,255,255);
    dw=k*txt_tracking(GD_DISPLAY,gv_numero,GFX_TOK_BYTES(NV_C_GLASS_FG),x/k,(40+(gd_caixa(GD_DISPLAY)-(float)l.h*k)*.5f)/k,1,-0.8f);
    TXT_FIM();
  }
  if(alvoi>=0&&nome){char nb[140];const char *nn=guia_nome_tela(nome,nb,sizeof nb);
    gd_cor((GfxRect){x+dw+12,62,4,4},2,NV_C_GLASS_FG_45,1);
    gd_tx(GD_BODYL,nn,NV_C_GLASS_FG_88,x+dw+28,51,1670+GD_DX-14-(x+dw+28));}
  else if(gv_numero[0]){
    gd_tx(GD_APOIO,i18n("Nenhum canal com esse número"),NV_C_TEXT_SECONDARY,x+dw+16,53,1670+GD_DX-14-(x+dw+16));
  }
  gd_cor((GfxRect){1670+GD_DX,50,1,28},0,NV_C_GLASS_DIVIDER,1);
  /* Fio: 460 px a partir de x+40, esvazia em 2 s desde o ultimo digito. */
  float resta=1;
  if(gv_numero_desde){Uint32 agora=SDL_GetTicks(),el=agora>gv_numero_desde?agora-gv_numero_desde:0;resta=(float)(1.0-f05_sat((double)el/(double)GD_IRCANAL_MS));}
  GfxRect fio={alvo.x+40,alvo.y+70,alvo.w-80,2};
  gd_cor(fio,1,NV_C_GLASS_SEG,1);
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
  anim_borda_passo(&gd_pin_erro,gv_dt,0);slots_x+=gd_pin_erro.x;   /* PIN errado: as casas tremem */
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

/* Linha com ou sem apoio na mesma coluna: devolve o passo ate a proxima. */
static float gd_linha_passo(int id,const char *icone,const char *rot,const char *apoio,const char *estado,float x,float y,float w){
  gd_linha(id,icone,rot,apoio,estado,x,y,w);
  return apoio&&apoio[0]?76.0f:59.0f;
}
/* «Mais opcoes da grade» (de Opcoes, G-04) e as duas listas de escolha dela. */
static void gd_ajustes_folha(void){
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD,y=116;
  const char *lig=i18n("Ligado"),*des=i18n("Desligado");
  int sub=gv_aj_sub,sel=sub?gv_aj_selected(sub):0;
  gd_texto_inter=1;
  if(sub==1944||sub==1947){
    int n=sub==1944?2:3;
    static const int ids[2][3]={{1943,1944,0},{1946,1947,1958}};
    const char *rot[2][3]={{"Ao destacar","Ao selecionar",NULL},{"Um dia","Três dias","7 dias"}};
    const char *nota=i18n(sub==1944?"Escolha quando um vídeo começa.":epg_memoria_baixa()?"Menos dias usam menos memória. Em Automático com pouca RAM, o guia mostra só as próximas 24 horas.":"Menos dias usam menos memória.");
    int alto=gd_larg(GD_BODY,nota)>w?54:27;
    gd_folha_corpo_w(640,(int)(118+alto+16+n*59-16+28-GD_ILHA_Y),gv_aj_title(sub));
    txt_bloco(GD_BODY,nota,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,118,w,27,GFX_TOK_A(NV_C_GLASS_FG_88),2);
    y=118+alto+16;
    for(int i=0;i<n;i++){int id=ids[sub==1947][i];y+=gd_linha_passo(id,id==sel?"aj_check":NULL,i18n(rot[sub==1947][i]),NULL,NULL,x,y,w);}
    gd_folha_fim();gd_texto_inter=0;return;
  }
  gd_folha_corpo_w(640,821,i18n("Mais opções da grade"));
  gd_grupo(i18n("Prévia"),x,y);y+=31;
  y+=gd_linha_passo(1940,"aj_tv-minimal-play",i18n("Prévia ao vivo no guia"),NULL,guia_preview_ligado()?lig:des,x,y,w);
  y+=gd_linha_passo(1944,"aj_play",i18n("Quando iniciar a prévia"),NULL,i18n(ajustes_guia_previa_destacar()?"Ao destacar":"Ao selecionar"),x,y,w);
  y+=gd_linha_passo(1945,"aj_volume-2",i18n("Prévia sem som"),NULL,ajustes_guia_previa_sem_som()?lig:des,x,y,w)+12;
  gd_grupo(i18n("Aparência"),x,y);y+=31;
  y+=gd_linha_passo(1947,"aj_calendar-days",i18n("Alcance do guia"),i18n("Menos dias usam menos memória."),i18n(ajustes_guia_dias()==7?"7 dias":ajustes_guia_dias()==3?"Três dias":"Um dia"),x,y,w);
  y+=gd_linha_passo(1948,"aj_palette",i18n("Interface de vidro"),NULL,ajustes_vidro()?lig:des,x,y,w)+12;
  gd_grupo(i18n("Guia"),x,y);y+=31;
  y+=gd_linha_passo(1949,"aj_calendar",i18n("Saúde do EPG"),NULL,gd_seta,x,y,w);
  y+=gd_linha_passo(1937,"aj_settings-2",i18n("Gerenciar fontes"),NULL,gd_seta,x,y,w);
  y+=gd_linha_passo(1938,"aj_shield-check",i18n("Controle parental"),NULL,gd_seta,x,y,w);
  y+=gd_linha_passo(1939,"aj_layout-dashboard",i18n("Multiview"),NULL,gd_seta,x,y,w);
  gd_linha(1959,"aj_activity",i18n("Diagnóstico da Live TV"),NULL,gd_seta,x,y,w);
  gd_folha_fim();gd_texto_inter=0;
}
static void gd_pastas_folha(void){
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  gd_texto_inter=1;
  gd_folha_corpo_w(640,118+81+16+54+20+43+28-31,i18n("Suas pastas"));
  txt_bloco(GD_BODY,i18n("Pastas agrupam categorias de várias fontes. Os canais ficam nas categorias originais."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,118,w,27,GFX_TOK_A(NV_C_GLASS_FG_88),3);
  txt_bloco(GD_BODY,i18n("Sem pastas ainda. Crie uma para reunir as categorias que você mais abre."),GFX_TOK_BYTES(NV_C_GLASS_FG_66),x,215,w,27,GFX_TOK_A(NV_C_GLASS_FG_66),2);
  gd_linha(1950,"aj_folders",i18n("Nova pasta"),NULL,NULL,x,289,w);
  gd_folha_fim();gd_texto_inter=0;
}
/* Verificacao de uma fonte XMLTV: endereco, estado e a acao que resta. */
static void gd_xmltv_folha(const char *s){
  int falha=!strcmp(s,"epg-falha"),pronta=!strcmp(s,"epg-adicionado");
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  gd_folha_corpo_w(640,356+56+28-31,i18n("Adicionar fonte XMLTV"));
  gd_tx(GD_BODY,i18n("O guia é verificado antes de salvar."),NV_C_GLASS_FG_88,x,118,w);
  gd_texto_inter=1;
  gd_linha(0,"aj_globe",i18n("URL do XMLTV"),draft.xmltv[0]?draft.xmltv:"https://example.com/guia.xml",NULL,x,165,w);
  char t[120];
  if(pronta){GuiaFonteSaude f;int com=0,tot=0;for(int i=0;guia_fonte_saude(i,&f);i++){com+=f.comGuia;tot+=f.canais;}
    snprintf(t,sizeof t,i18n("%d de %d canais com guia"),com,tot);}
  else snprintf(t,sizeof t,"%s",i18n(falha?"Verifique a URL e tente novamente. O guia atual será mantido.":"Lendo XMLTV e conferindo os identificadores."));
  gd_linha(0,falha?"aj_triangle-alert":pronta?"aj_check":"aj_activity",i18n(falha?"Falha na verificação":pronta?"Fonte adicionada e carregada":"Verificando fonte EPG…"),t,NULL,x,245,w);
  gd_texto_inter=0;
  float bx=x+gd_pilula(1960,falha?"aj_pencil":pronta?"aj_check":"aj_x",i18n(falha?"Verificar URL":pronta?"Concluir":"Cancelar"),x,356,56,0)+12;
  if(falha)gd_pilula(1961,"aj_rotate-cw",i18n("Tentar novamente"),bx,356,56,0);
  gd_folha_fim();
}
static void gd_erros_folha(void){
  static const char *const ts[]={"Lista inacessível","Nenhum canal na lista","Vídeo expirado ou acesso negado","Formato de vídeo incompatível","Transmissão atrasada"};
  static const char *const ds[]={"Não foi possível ler a lista. Os últimos canais ficam.","Confira a URL ou peça uma lista de canais ao provedor.","O provedor recusou o acesso. Confira suas credenciais.","Escolha um vídeo compatível do seu provedor.","Voltar para a transmissão atual."};
  static const char *const ic[]={"aj_wifi-off","aj_list-video","aj_key","aj_triangle-alert","aj_rotate-ccw-clock"};
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD;
  gd_folha_corpo_w(640,118+54+16+5*76-12+28-31,i18n("Recuperação do guia"));
  txt_bloco(GD_BODY,i18n("O retorno das fontes e dos vídeos aparece no guia, sem perder o canal escolhido."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,118,w,27,GFX_TOK_A(NV_C_GLASS_FG_88),2);
  gd_texto_inter=1;
  for(int i=0;i<5;i++)gd_linha(1980+i,ic[i],i18n(ts[i]),i18n(ds[i]),NULL,x,188+i*76.0f,w);
  gd_texto_inter=0;gd_folha_fim();
}

/* Progresso da ilha via f05_mov.h: abre na mola das folhas, conteudo 40-200 ms;
 * recolhe na mola de sair, texto em 80 ms; reduzido: caixa no lugar e fade 120 ms. */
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
    gd_ilha_k=(float)f05_ilha_abrir(u*F05_DUR_ILHA_MOLA_MS);
    gd_ilha_a=(float)f05_ilha_conteudo_alfa(u*F05_DUR_ILHA_MOLA_MS);
  }else{
    gd_ilha_k=(float)f05_ilha_recolher((1.0-u)*F05_DUR_ILHA_SAIR_MS,1.0,0.0);
    gd_ilha_a=(float)f05_ilha_t6_fechar_conteudo_alfa(1.0,(1.0-u)*F05_DUR_ILHA_SAIR_MS);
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
  else if(!strcmp(s,"ajustes"))gd_ajustes_folha();
  else if(!strcmp(s,"pastas"))gd_pastas_folha();
  else if(!strcmp(s,"erros"))gd_erros_folha();
  else if(gd_folha_ajuste(s))gd_xmltv_folha(s);
}
