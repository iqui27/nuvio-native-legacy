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
#define GD_LIN_CATEGORIAS (9+(int)((885.0f/gfx_escala_txt()-885.0f)/GD_PASSO_CATEGORIAS))
#define GD_PASSO_CATEGORIAS 76.0f  /* azulejo 64 + vao 12 (G-17) */
#define GD_TOPO_BAIXA ANC(451.0f)
#define GD_TOPO_FAIXA ANC(456.0f)
#define GD_TOPO_ALTA ANC(147.0f)
#define GD_TOPO_CARTOES ANC(568.0f)
#define GD_FUNDO ANC(1032.0f)
#define GD_PAD 28.0f
#define GD_RAIO ((float)NV_R_PANEL_LG)   /* canto da dock: 32 */
#define GD_COL 300.0f            /* coluna de canais */
#define GD_COL_VAO 10.0f
#define GD_JANELA 180            /* minutos visiveis na regua */
#define GD_LIN_VAO 8.0f          /* blocos de 77, passo de 85 (G-01, 29/12) */
#define GD_LADO_W 360.0f
#define GD_LADO_DX 376.0f        /* dock depois da biblioteca lateral */
#define GD_ILHA_Y 31.0f
/* A ilha ancora na borda direita REAL do layout: x1872 na TV, a tela toda em
 * retrato (layout movel de 1080 de largura). GD_DX desloca as medidas da
 * prancha, que sao da TV. */
#define GD_ILHA_R (NV_TELA_W-ANC(48.0f))
#define GD_DX (GD_ILHA_R-1872.0f)
#define GD_FOLHA_W fminf(640.0f,NV_TELA_W-96.0f)
#define GD_FOLHA_X (GD_ILHA_R-GD_FOLHA_W)
#define GD_CAPS_R GD_ILHA_R               /* a capsula do relogio e a do app inteiro (relogiocap.h) */
#define GD_CAPS_Y ANC((float)REL_TOPO)
#define GD_CAPS_H REL_H
#define GD_REL_PAD REL_PAD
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
  if(f<1)gd_cor(r,h*.5f,sel?ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON:ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_CHIP,1);
  plrui_pilula_foco(r,f);
  unsigned ink=gd_mistura(NV_C_EO_TEXT,gd_tinta_foco(),gv_ff_tinta(f));
  float tw=gd_larg_f(txt,f);
  float cw=(icone?28.0f:0.0f)+tw;
  float tx=centrar&&cw<w-2*pad?x+(w-cw)*.5f:x+pad;
  if(icone){gd_icone(icone,tx,y+(h-20)*.5f,20,ink);tx+=28;}
  gd_tx(et,txt,ink,tx,y+(h-27)*.5f+(27-gd_caixa(et))*.5f,w-(tx-x)-pad+4+gd_larg(et,txt)-tw);
  if(id>=0)gd_alvo(id,ax,ay,w,h);
}
static float gd_pilula(int id,const char *icone,const char *txt,float x,float y,float h,int sel){
  float w=gd_pilula_wf(id,icone,txt,h);
  gd_pilula_caixa(id,icone,txt,x,y,w,h,sel,0);
  return w;
}
/* Linha de folha: a peca nova vive em guiav5_folhas.inc. */
static const char gd_seta[]="",gd_liga[3]=" ",gd_desliga[3]="  ";
static void gf_linha(int id,const char *icone,const char *rot,const char *apoio,const char *valor,int fim,float x,float y,float w);
static void gd_linha(int id,const char *icone,const char *rot,const char *apoio,const char *estado,float x,float y,float w){
  int fim=estado==gd_seta?1:estado==gd_liga?3:estado==gd_desliga?4:0;   /* GF_* de guiav5_folhas.inc */
  gf_linha(id,icone,rot,apoio,fim?NULL:estado,fim,x,y,w);
}
static void gd_grupo(const char *t,float x,float y){gd_tx(GD_PAPEL(16,600),t,NV_C_GLASS_FG_66,x,y,560);}

/* --- relogio e avatar: a mesma linha na capsula, nas folhas e no Ir para canal --- */
/* O relogio do app inteiro (relogiocap.h) a partir da borda direita `dir` da
 * superficie: a hora e o avatar nao saem do lugar quando a capsula vira folha. */
/* Em repouso a linha segue a capsula, presa ao topo real; na folha aberta, a do titulo. */
static float gd_ilha_k;static int gd_ilha_aberta(void);
#define GD_REL_YC anim_mistura(GD_CAPS_Y+GD_CAPS_H*.5f,REL_YC,gd_ilha_aberta()?gd_ilha_k:0)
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
static void gd_caps_texto(const GDCapsTxt *t,float fim,float cy,float a,float borda){
  if(a<=.002f)return;
  float x=fim-12-gd_caps_tw(t),y=cy-gd_caixa(GD_CAP16)*.5f,og=gfx_opacidade_grupo;
  /* Cada peca acende quando a capsula ja a cobre: crescendo ou encolhendo, a
   * borda nao corta mais a palavra («nizando…», «orTV»). */
#define GD_COBRE(xe) (gfx_opacidade_grupo=og*a*anim_clamp(((xe)-borda+4)/20,0,1))
  GD_COBRE(x-16);
  if(t->sint)plrui_respira(x-12,cy,8,SDL_GetTicks(),1);
  else gd_cor((GfxRect){x-16,cy-4,8,8},4,NV_C_PRESSURE_CRIT,gd_caps_pulso());
  if(t->sint&&t->nome[0]){
    float n=gd_caps_nome_w(t);
    GD_COBRE(x);
    gd_tx(GD_CAP16,t->nome,NV_C_GLASS_FG,x,y,n+1);x+=n+8;
    /* O ponto acende com o nome: sozinho antes de «Sintonizando…» ele sobrava. */
    x+=gd_tx(GD_CAP16,"·",NV_C_GLASS_FG_45,x,y,20)+8;
  }
  GD_COBRE(x);
  gd_tx(GD_CAP16,i18n(t->sint?"Sintonizando…":"Prévia ao vivo"),NV_C_GLASS_FG_88,x,y,400);
#undef GD_COBRE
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
    float cy=GD_REL_YC,ch=gd_caixa(GD_CAP16),fim=GD_CAPS_R-GD_REL_PAD-gd_rel_w()-12-gd_larg(GD_CAP16,"·");
    /* O texto antigo sai em 80 ms antes de o novo entrar (MOVIMENTO 5): os
     * dois cruzados a meio tom se liam como um borrao. */
    float ms=gd_caps_troca&&!gv_reduzir_movimento()?(float)(SDL_GetTicks()-gd_caps_tt):1000.0f;
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*seg;
    GfxRecorteAnt clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);
    gd_caps_texto(&gd_caps_ant,fim,cy,anim_clamp(1-ms/80,0,1),r.x);
    gd_caps_texto(&gd_caps_txt,fim,cy,anim_suave((ms-40)/110),r.x);
    gd_tx(GD_CAP16,"·",NV_C_GLASS_FG_45,fim,cy-ch*.5f,20);
    gfx_recorte_voltar(clip);gfx_opacidade_grupo=og;
  }
  gd_relogio(r.x+r.w,1);
}

/* --- fundo: o video em tela cheia e o veu que da leitura ao herói ----------- */
/* Harness: a arte declarada no lugar do plano de video (o host nao decodifica). */
static GLuint gd_video_fixture;static float gd_video_fixture_asp=16.0f/9.0f;
/* So pintura: a cena parada (gfx_cena_parada) chama isto todo quadro, sem pintar. */
static float gd_vit_k,gd_vit_v;static GfxRect gd_vit_quadro(void);
/* O quadro da vitrine em px reais: o video e o furo dele saem no fator 1. */
static GfxRect gd_vit_real(void){
  TXT_INI();GfxRect q=gd_vit_quadro();float e=gfx_escala();TXT_FIM();
  return (GfxRect){q.x*e,q.y*e,q.w*e,q.h*e};
}
/* O video da previa chega numa fusao sobre o fundo liso, como a capa do cartao
 * nos Cartoes. gd_video marca a chegada; a pintura so le (roda ate 2x). */
static Uint32 gd_vivo_desde;
static void gd_video_fusao(GfxRect tela){
  if(!gd_vivo_desde)return;
  float t=(float)(SDL_GetTicks()-gd_vivo_desde)/(gv_reduzir_movimento()?120.0f:320.0f);
  if(t<1)gd_cor(tela,0,NV_C_GLASS_BG,1-t);
}
static void gd_video_pintar(void){
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  int vivo=guia_preview_no_ar();
  /* Esportes e Match Center ficam sobre $glass-bg liso: o video aparece so no
   * quadro da propria pagina, que abre o furo dele por cima. */
  if(!strncmp(gv_overlay()?gv_pagina:screen,"esportes-",9)){gd_cor(tela,0,NV_C_GLASS_BG,1);return;}
  /* Vitrine das folhas: o video encolhe para o quadro dela (guiav5_folhas.inc). */
  if(gd_vit_v>0&&gv_total_n){
    GfxRect q=gd_vit_real();float k=anim_suave(gd_vit_v);
    gd_cor(tela,0,NV_C_GLASS_BG,1);
    if(vivo)gfx_furo_raio(q,28*k/q.h);
    else if(gd_video_fixture)gfx_arte_cover(q,gd_video_fixture,gd_video_fixture_asp,28*k,0,1);
    if((vivo||gd_video_fixture)&&k<1){
      gfx_rect(tela,0,GFX_VEU_CSS,0,0,1.0f,0,GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_95),GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95)*(1-k));
      gfx_rect(tela,0,GFX_VEU_CSS,0,2,.76f,0,GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_95),1-k);
    }
    return;
  }
#ifdef NV_WEBOS
  if(vivo&&gv_total_n&&gfx_furo_veu_guia(GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95))){gd_video_fusao(tela);return;}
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
  if(vivo)gd_video_fusao(tela);
}

/* A dock parada sai de uma copia: o vidro e o degrade dela sao os mesmos pixels ate ela
 * andar. Com video, junto com o furo e os veus; sem ele o fundo e so um clear, e a copia
 * e do tamanho da dock. Quem pinta e a cena; o gd_pagina deste quadro (gv_screen) pula o
 * painel, e so ele: a Grade que sai para outra tela redesenha a dock inteira. */
static int gd_doca_na_cena;
static void gd_painel(GfxRect r,float raioPx,int folha,float a);
static void gd_cena_fundo(void *u){(void)u;gd_video_pintar();}
/* Na TV o Guia nao flutua (dono, 25/12/2026): a superficie vai de borda a borda e
 * segue para fora da tela embaixo; os programas saem pela direita e a proxima
 * linha aparece cortada, dizendo que ha mais. Com a Biblioteca aberta ela comeca
 * depois do painel lateral. */
static int gd_sangra(void);
static GfxRect gd_doca_fundo(GfxRect d){
  if(!gd_sangra())return d;
  float x=anim_mistura(0,d.x,gv_side);
  return (GfxRect){x,d.y,NV_TELA_W-x+GD_RAIO*gv_side,NV_TELA_H-d.y+GD_RAIO+4};
}
static void gd_cena_doca(void *d){TXT_INI();gd_painel(gd_doca_fundo(*(GfxRect*)d),GD_RAIO,0,1);TXT_FIM();}
static void gd_cena_tudo(void *d){gd_video_pintar();gd_cena_doca(d);}
/* O gd_video_pintar e um clear so (cor chapada, ou o furo com o Guia vazio). */
static int gd_fundo_liso(void){return !gv_total_n||(!guia_preview_no_ar()&&!gd_video_fixture);}
static int gk_pagina(void);static GfxRect gk_quadro;
static void gd_video(const GfxRect *doca){
  player_mini_guia_preencher(1);
  /* Cartoes: a previa mora no cartao em foco, sobre o fundo liso. */
  if(gk_pagina()&&gd_vit_v<=0){
    gd_doca_na_cena=0;
    if(player_mini_no_guia_ativo())player_mini_no_guia(gk_quadro.x,gk_quadro.y,gk_quadro.w,gk_quadro.h);
    gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_GLASS_BG,1);return;
  }
  if(player_mini_no_guia_ativo()){GfxRect q=gd_vit_v>0?gd_vit_real():(GfxRect){0,0,NV_TELA_W,NV_TELA_H};player_mini_no_guia(q.x,q.y,q.w,q.h);}
  if(gd_vit_v>0){gd_doca_na_cena=0;gd_video_pintar();return;}
  /* So funde quando o quadro anterior desta tela era o preto: voltando do player
   * com o video ja no ar, ele aparece direto. */
  { static Uint32 preto;Uint32 agora=SDL_GetTicks();
    if(!guia_preview_no_ar()){preto=agora?agora:1;gd_vivo_desde=0;}
    else if(preto){if(agora-preto<250)gd_vivo_desde=agora?agora:1;preto=0;} }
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
#define GD_CAB_DIR (gd_cab_m>0?ANC(gd_cab_m+56.0f)-(NV_TELA_W-GD_ILHA_R):0.0f)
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
static void gd_cabecalho_txt(void){
  int g=gv_is(screen);
  /* Esportes e Match Center (E-01..E-08, C-01..C-08): a mesma fileira 8 px mais
   * a esquerda e 4 px mais alta, abas a cada 12 px. */
  int esp=gv_sports()||gd_cab_m<=0;
  float cy=gv_sports()?-4.0f:0.0f,vao=esp?12.0f:18.0f,mg=gd_cab_m;
  if(esp)gd_cab_m=-8.0f;
  cy+=GD_CAPS_Y-(float)REL_TOPO;   /* a fileira anda junto da capsula */
  gd_tx(GD_TITLE,i18n("Guia de TV"),NV_C_EO_TEXT,ANC(56+gd_cab_m),47+cy,gd_larg(GD_TITLE,i18n("Guia de TV"))+1);
  const char *nomes[]={"Grade","Cartões","Esportes","Filmes e séries (guia)"};
  const char *icones[]={"aj_layout-grid","aj_layout-dashboard","aj_activity","aj_film"};
  int ativa=gd_cab_pagina_ativa();
  int candidato=gd_cab_candidato();
  static char tem;float topo=gv_ff_de(&tem,0,candidato>=0),fa[4],fo[4];
  for(int i=0;i<4;i++){fa[i]=gd_aba_ativa(i,ativa);fo[i]=gv_ff_de(gv_ff_dono(1100+i),1100+i,i==candidato);}
  float x=ANC(56+gd_cab_m)+gd_larg(GD_TITLE,i18n("Guia de TV"))+(esp?26:vao);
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
/* Sempre no fator do texto, venha de que pagina vier: as abas nao mudam de lugar. */
static void gd_cabecalho(void){TXT_INI();gd_cabecalho_txt();TXT_FIM();}

/* --- estado da dock ------------------------------------------------------- */
static float gd_doca_p;          /* T4: 0 baixa, 1 alta */
static int gd_doca_alta;         /* escolha do usuario (t / Opcoes) */
static float gd_doca_fade=1;     /* compatibilidade: doca fica 1.0 no reduzido */
static F05Rampa gd_doca_rampa={0.0,F05_DUR_MORF_MS,0};
/* B(p) arranca rapido e assenta devagar. Lida de tras para a frente a caixa
 * custava a sair e batia no fim: quem chegou a 1 volta pela mesma curva, so que
 * a partir de la. Invertida no meio, refaz o caminho por onde veio. */
static double gd_ida_volta(double p,int *volta){
  if(p>=1)*volta=1;else if(p<=0)*volta=0;
  return *volta?1-f05_B(1-p):f05_B(p);
}
static double gd_doca_b(void){static int volta;return gd_ida_volta((double)gd_doca_p,&volta);}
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

static float gd_doca_opcoes_curva(float t,int ocultar,int reduzido){
  if(t>=1)return ocultar?0:1;
  if(reduzido)return anim_clamp(ocultar?1-1.5f*t:1.5f*t-.5f,0,1);   /* sai em 80 ms; volta depois da folha */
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
  return anim_mistura((float)f05_t4_heroi_alfa(gd_doca_b()),1,gd_cart_geo);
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
static float gd_faixa_p;static int gd_faixa_tipo;
static void gd_faixa_passo(float dt){
  int f=gd_faixa(),liga=f&&(!gd_faixa_tipo||f==gd_faixa_tipo);
  if(!gv_pag_ult[0]||dt<=0){gd_faixa_p=f?1:0;gd_faixa_tipo=f;return;}
  if(liga)gd_faixa_tipo=f;
  float passo=dt*1000/(gv_reduzir_movimento()?(float)F05_DUR_REDUZIDO_MS:200.0f);
  gd_faixa_p=anim_clamp(gd_faixa_p+(liga?passo:-passo),0,1);
  if(!liga&&gd_faixa_p<=0)gd_faixa_tipo=0;
}
static float gd_faixa_vao(void){
  if(!gd_faixa_quadro||gv_reduzir_movimento())return gd_faixa()?1:0;
  return anim_suave(gd_faixa_p);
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
 * entra em 160. Trocas em sequencia rapida mostram o novo na hora. */
typedef struct{float ms;Uint32 ult;int tem;}GDTroca;
static void gd_troca_bater(GDTroca *t){
  Uint32 a=SDL_GetTicks();
  if(!t->ult||a-t->ult>220){t->ms=0;t->tem=1;}else{t->ms=fmaxf(t->ms,80);t->tem=0;}
  t->ult=a?a:1;
}
static float gd_troca_sai(const GDTroca *t){return t->tem?anim_clamp(1-t->ms/80,0,1):0;}
/* Entra 40 ms depois: dois textos no mesmo lugar nunca ficam ambos a meio tom. */
static float gd_troca_entra(const GDTroca *t){return t->ult?anim_suave((t->ms-40)/110):1;}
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
  gd_cat_mix=(float)(red?gd_cat_rampa.p:b);
  gd_cat_geo=red?(float)alvo:gd_cat_mix;
}
/* Grade <-> Cartoes: a dock e uma so, com heroi e controles parados; ela muda de
 * altura (gd_cart_geo, 0 grade, 1 cartoes) e so o corpo cruza. */
static float gd_cart_t,gd_cart_geo;static int gd_cart_visto;static GDTroca gd_troca_cart;
static int gk_tem(void);
static void gd_cart_passo(float dt){
  int c=gv_cartoes();
  if(gk_tem()){   /* pagina propria: a dock nao muda de forma, so cruza com ela */
    gd_cart_t=!gv_pag_ult[0]?(float)c:gv_ramp_ms(gd_cart_t,dt,c,160);gd_cart_geo=0;gd_cart_visto=c;gd_troca_cart.ms=1e6f;return;
  }
  if(!gv_pag_ult[0]){gd_cart_t=gd_cart_geo=(float)c;gd_cart_visto=c;gd_troca_cart=(GDTroca){0};return;}
  if(c!=gd_cart_visto){gd_cart_visto=c;gd_troca_bater(&gd_troca_cart);}
  gd_troca_cart.ms+=dt*1000;
  gd_cart_t=gv_reduzir_movimento()?(float)c:gv_ramp_ms(gd_cart_t,dt,c,(float)F05_DUR_MORF_MS);
  static int volta;gd_cart_geo=(float)gd_ida_volta((double)gd_cart_t,&volta);
}
#define GD_LIN_SEGURA ANC(1044.0f)   /* ate aqui uma linha conta como inteira a vista */
static int gd_sangra(void){return layout_tv_ativo()&&!gd_vazio()&&!gv_sports();}
static GfxRect gd_doca_em_txt(float cart){
  float x=GV_X+GD_LADO_DX*gv_side,w=GV_W-GD_LADO_DX*gv_side;
  float top;
  if(gd_vazio())top=gd_vazio_topo();
  else{
    double b=gd_doca_b();
    top=anim_mistura(ANC((float)f05_t4_dock_y(b)),(float)f05_mix((double)GD_TOPO_FAIXA,(double)GD_TOPO_ALTA,b),gd_faixa_vao());
    top=anim_mistura(top,GD_TOPO_CARTOES,cart);
  }
  float base=GD_FUNDO;
  if(!gd_vazio()&&!gv_sports())
    base-=(GV_ROW_H_FOC-GV_ROW_H)*(1-gd_linha_k)*(1-(float)gd_doca_b())*(1-cart);
  if(!gd_vazio()&&!gv_sports()&&gd_cat_geo>0){
    top=(float)f05_mix((double)top,(double)GD_TOPO_ALTA,(double)gd_cat_geo);
    base=(float)f05_mix((double)base,(double)GD_FUNDO,(double)gd_cat_geo);
  }
  if(gd_sangra())base=NV_TELA_H;
  return (GfxRect){x,top,w,base-top};
}
/* As contas da dock valem no fator dela tambem quando a tecla pergunta, fora do desenho. */
static GfxRect gd_doca_em(float cart){TXT_INI();GfxRect d=gd_doca_em_txt(cart);TXT_FIM();return d;}
static GfxRect gd_doca(void){return gd_doca_em(gd_cart_geo);}
/* Contas de quantas linhas cabem valem a dock assentada. */
static GfxRect gd_doca_parada(GfxRect d){if(gk_tem())return d;return gd_cart_geo==(float)gv_cartoes()?d:gd_doca_em((float)gv_cartoes());}
/* Geometria da grade a partir da dock. */
static float gd_lin_y(GfxRect d){return d.y+172.0f+80.0f*gd_faixa_vao();}
static float gd_col_x(GfxRect d){return d.x+GD_PAD;}
static float gd_grade_x(GfxRect d){return d.x+GD_PAD+GD_COL+GD_COL_VAO;}
/* A escala do tempo e a da faixa de 3 h da prancha; o que passa dela segue ate
 * sair da tela, e o texto para na margem segura. */
static float gd_grade_reg(GfxRect d){return d.x+d.w-GD_PAD;}
static float gd_grade_fim(GfxRect d){return gd_sangra()?NV_TELA_W+24.0f:gd_grade_reg(d);}
static float gd_texto_fim(GfxRect d){return gd_sangra()?NV_TELA_W-ANC(40.0f):gd_grade_reg(d);}
static float gd_grade_ppm(GfxRect d);
static int gd_chevron(void){return gd_doca_p<.5f&&!gv_side_open;}
static float gd_lin_fim(GfxRect d){if(gd_sangra())return GD_LIN_SEGURA;return d.y+d.h-12.0f-(gd_chevron()?36.0f:0.0f);}
/* A linha da grade em foco fica alta (muXrC) tambem com o foco na faixa da
 * dock, na lateral ou sob folha, como nas pranchas G-04/G-06/G-11/G-12. */
static int gd_linha_alta(void){
  if(gd_doca_opcoes_movendo())return gd_doca_opcoes.linha_alta;
  return gv_zone==0||gv_zone==7||gv_side_open||gv_overlay();
}
static int gd_vis(GfxRect d){
  d=gd_doca_parada(d);
  TXT_INI();float av=gd_lin_fim(d)-(d.y+172.0f+(gd_faixa()?80.0f:0.0f));TXT_FIM();
  /* A conta vale a dock assentada, nao a altura do meio da mola. */
  if(gd_linha_alta()&&!gd_sangra())av+=(GV_ROW_H_FOC-GV_ROW_H)*(1-gd_linha_k)*(1-(float)gd_doca_b());
  int n=gd_linha_alta()?1+(int)floorf((av-GV_ROW_H_FOC)/(GV_ROW_H+GD_LIN_VAO))
                       :(int)floorf((av+GD_LIN_VAO)/(GV_ROW_H+GD_LIN_VAO));
  return n<1?1:n;
}
/* G-02 / T4: ao baixar a dock, se a celula focada ficar fora do recorte da
 * dock baixa, recoloca o foco na linha 4 (ultima linha visivel) preservando a
 * mesma coluna temporal (gv_tfoc / gv_tdesl). */
static void gd_doca_ajustar_recorte_baixo(void){
  if(gd_doca_alta||gv_side_open||gv_cartoes()||gv_sports()||gv_zone!=0||gv_match<1)return;
  TXT_INI();
  float top=gd_faixa()?GD_TOPO_FAIXA:GD_TOPO_BAIXA;
  GfxRect db={GV_X,top,GV_W,GD_FUNDO-top};
  float av=(gd_sangra()?GD_LIN_SEGURA:db.y+db.h-12.0f-36.0f)-gd_lin_y(db);
  TXT_FIM();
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
/* O heroi guarda a distancia da dock baixa e a margem da tela. */
#define GD_HX ANC(48.0f)
#define GD_HY (GD_TOPO_BAIXA-451.0f)
/* Titulo do heroi: 60/700 com o entreletra da prancha. O que passa de 850
 * quebra pela palavra em duas linhas (a de cima sobe 66; a segunda corta com
 * reticencias), em vez de virar «Brasileirão: Flamengo × Pal…». */
static void gd_heroi_linha(const char *t,float y){
  float w=gd_larg(GD_HERO,t);
  if(w>850){gd_tx(GD_HERO,t,NV_C_EO_TEXT,GD_HX,y,850);return;}
  float k=g5_k(),hx=GD_HX,hy=y;TXT_INI();
  TxtLinha l=(txt_linha_bruta)(GD_HERO,"H",255,255,255,255);
  txt_tracking(GD_HERO,t,GFX_TOK_BYTES(NV_C_EO_TEXT),hx/k,(hy+(gd_caixa(GD_HERO)-(float)l.h*k)*.5f)/k,1,GD_HERO_TRACO);
  TXT_FIM();
}
/* Sinal solto («×», «vs», «-») nao fica pendurado no fim da primeira linha. */
static int gd_heroi_ligacao(const char *t,size_t i){
  size_t j=i;while(j&&t[j-1]!=' ')j--;
  size_t n=i-j;const char *w=t+j;
  return (n==1&&strchr("-&+|x",w[0]))||(n==2&&(!memcmp(w,"\xc3\x97",2)||!memcmp(w,"vs",2)))
    ||(n==3&&(!memcmp(w,"\xe2\x80\x93",3)||!memcmp(w,"\xe2\x80\x94",3)||!memcmp(w,"vs.",3)));
}
/* Onde quebrar o titulo (byte do espaco), 0 se cabe numa linha ou se a
 * primeira palavra ja nao cabe. Mede sem rasterizar (medida em cache), e o
 * titulo e dado do guia: nunca passa pela traducao. */
static int gd_medir(TxtEstilo e,const char *s){return txt_largura_familia(e,s,txt_fonte_interface());}
static size_t gd_quebra(TxtEstilo e,const char *t,float max){
  if(!t||gd_medir(e,t)<=max)return 0;
  char l[256];size_t n=strlen(t),bom=0;
  for(size_t i=1;i<n&&i<sizeof l;i++){
    if(t[i]!=' ')continue;
    memcpy(l,t,i);l[i]=0;
    if(gd_medir(e,l)>max)break;
    if(!gd_heroi_ligacao(t,i))bom=i;
  }
  return bom;
}
static size_t gd_heroi_quebra(const char *t){return gd_quebra(GD_HERO,t,850);}
static void gd_heroi_titulo(const char *t,size_t quebra){
  if(!quebra){gd_heroi_linha(t,280+GD_HY);return;}
  char l[256];memcpy(l,t,quebra);l[quebra]=0;
  gd_heroi_linha(l,214+GD_HY);
  const char *resto=t+quebra;while(*resto==' ')resto++;
  gd_heroi_linha(resto,280+GD_HY);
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
    long m=(long)((p->ini-now+59)/60);
    if(futuro&&m<60)snprintf(h->tempo,sizeof h->tempo,i18n("%s – %s · começa em %ld min"),hi,hf,m);
    /* De uma hora para cima em horas, como o bloco em foco: «118 min» no
     * destaque e «1 h 58 min» no bloco pareciam duas coisas. */
    else if(futuro){char q[96];snprintf(q,sizeof q,i18n("Começa em %d h %d min"),(int)(m/60),(int)(m%60));snprintf(h->tempo,sizeof h->tempo,"%s – %s · %s",hi,hf,q);}
    else snprintf(h->tempo,sizeof h->tempo,"%s – %s · %s",hi,hf,i18n(guia_canal_arquivo_tem(c->id,p->ini)?"OK assiste do arquivo":"O canal não guardou"));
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
static void gd_heroi_pintar(const GDHeroi *h,float a,float marca){
  if(a<=.01f||h->estado<0)return;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*marca;
  /* Logo do canal solta sobre a cena, sem disco (capsula ZqI3x transparente). */
  GfxRect lr={GD_HX,114+GD_HY,190,56};
  if(h->logo[0]&&guia_logo_solta(h->logo,lr,1));
  else if(h->logo[0]&&tex_obter_larg(h->logo,90))guia_logo_placa(h->logo,h->base,(GfxRect){GD_HX,110+GD_HY,64,64},16,0,0,1);
  else gd_tx(GD_BODYL,h->nome,NV_C_GLASS_FG_88,GD_HX,129+GD_HY,850);
  gfx_opacidade_grupo=og*a;
  if(!h->estado){
    gd_tx(GD_HERO_VAZIO,h->titulo,NV_C_EO_TEXT,GD_HX,280+GD_HY,850);
    gd_tx(GD_BODY,h->tempo,NV_C_EO_TEXT_MUTED,GD_HX,360+GD_HY,850);
    gfx_opacidade_grupo=og;return;
  }
  size_t quebra=gd_heroi_quebra(h->titulo);
  gd_heroi_titulo(h->titulo,quebra);
  float x=GD_HX;
  if(h->estado==1)gd_tx(GD_BODYL,h->antes,NV_C_GLASS_FG_88,GD_HX,(quebra?180:237)+GD_HY,850);
  else{
    GfxRect bar={GD_HX,373+GD_HY,209,4};x=GD_HX+236;
    gd_cor(bar,2,NV_C_GLASS_SEG_ON,1);
    gd_cor((GfxRect){bar.x,bar.y,bar.w*h->barra,4},2,NV_C_EO_TEXT,1);
  }
  float w=gd_tx(GD_BODY,h->tempo,NV_C_EO_TEXT_MUTED,x,360+GD_HY,x>GD_HX?300:700);
  /* Marca da resolucao: a partir de x 444 ou depois do texto. */
  int mr=marca_resolucao(h->quali);
  if(mr>=0){float cx=fmaxf(GD_HX+388,x+w+16),qw=gd_larg(GD_PAPEL(16,700),h->quali);
    gd_cor((GfxRect){cx,360+GD_HY,qw+18,26},6,NV_C_GLASS_SEG_ON,1);gd_tx(GD_PAPEL(16,700),h->quali,NV_C_GLASS_FG,cx+9,364+GD_HY,qw+4);}
  gd_tx(GD_BODYL,h->depois,NV_C_GLASS_FG_88,GD_HX,397+GD_HY,850);
  gfx_opacidade_grupo=og;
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
  if(sai>0)gd_heroi_pintar(&cena[!k],sai,mesma?0:sai);
  gd_heroi_pintar(&cena[k],entra,mesma?1:entra);
  /* Som da previa: o disco so aparece com o video tocando. */
  /* O mudo some junto com a dock quando uma folha abre (VM6, spec nota 8). */
  if(c&&(guia_preview_no_ar()||gd_vivo_fixture)&&gd_doca_opcoes.alfa>.002f){
    GfxRect m={1802+GD_DX,353+GD_HY,54,54};
    float om=gfx_opacidade_grupo;gfx_opacidade_grupo=om*gd_doca_opcoes.alfa;
    gfx_cor(m,.5f,0,0,0,.4f);
    gd_icone(ajustes_guia_previa_sem_som()?"aj_volume-x":"aj_volume-2",1819+GD_DX,370+GD_HY,20,NV_C_GLASS_FG_88);
    gfx_opacidade_grupo=om;
    if(!gv_overlay()&&gd_doca_opcoes.alfa>=.5f)ponteiro_alvo(m.x,m.y,m.w,m.h,point_focus,point_activate,1415,0);
  }
  gfx_opacidade_grupo=og;
}

static int gd_grade_tem_horas(void){for(int i=0;i<gv_n;i++)if(gv_ch[i].np)return 1;return 0;}
/* --- controles da dock: Hoje + Buscar/Opcoes/Multiview/Minha noite ---------- */
/* A janela da grade em miniatura (3 h), com as horas cheias e o ponto do agora
 * (G-01). Segue o mesmo comeco da grade, que pode cair numa meia hora. */
static time_t gd_t_base(void);
static void gd_horas_mini(GfxRect d,float y0,float x){
  const float w=420;
  if(gd_vazio()||gv_past()||d.w<1700||!gd_grade_tem_horas())return;
  time_t t0=gd_t_base()+(time_t)gv_tdesl*60;
  time_t now=time(NULL);char h[16];
  gd_cor((GfxRect){x,y0+55,w,2},0,NV_C_GLASS_SEG_ON,1);
  for(int i=0;i<=12;i++){time_t ti=t0+i*900;int g=ti%3600==0;float cx=x+(w-2)*i/12.0f;
    gd_cor((GfxRect){cx,y0+(g?50:53),g?2:1,g?12:6},0,g?NV_C_EO_TEXT_MUTED:NV_C_GLASS_FG_45,1);
    if(!g)continue;
    /* A primeira hora nao comeca antes da regua; a ultima pode passar dela, no vao antes dos botoes. */
    gd_hora(ti,h,sizeof h);float tw=gd_larg(GD_BODYL,h),tx=anim_clamp(cx+1-tw*.5f,x,x+w);
    gd_tx(GD_BODYL,h,NV_C_EO_TEXT_MUTED,tx,y0+18,tw+4);}
  float p=(float)(now-t0)/10800.0f;
  if(p>=0&&p<=1)gd_cor((GfxRect){x+w*p-6,y0+50,12,12},6,NV_C_EO_TEXT,1);
}
static void gd_controles(GfxRect d){
  /* Sem fonte (G-09) a linha de controles desce 3 px. */
  float y0=d.y+(gd_vazio()?3:0),y=y0+12,x=d.x+d.w-GD_PAD;
  gd_icone("aj_clock",d.x+GD_PAD,y0+29,24,NV_C_EO_TEXT_MUTED);
  {char hoje[48];
   if(gv_tdesl>=24*60){time_t t=gv_t0();struct tm m;localtime_r(&t,&m);strftime(hoje,sizeof hoje,"%d/%m",&m);}
   else snprintf(hoje,sizeof hoje,"%s",gv_past()?gd_ctx("Rever (guia)"):i18n("Hoje"));
   float hw=gd_tx(GD_BODYL,hoje,NV_C_EO_TEXT,d.x+GD_PAD+34,y0+27,300);
   gd_horas_mini(d,y0,d.x+GD_PAD+34+hw+20);}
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
    float f=gv_ff_de(&dono,i,gv_zone==1&&gv_pin==i&&!gv_overlay()&&!gd_doca_opcoes_sem_input());
    GfxRect r=gv_ff_ceder((GfxRect){cx,y,48,48},f);
    if(f>0)plrui_pilula_foco((GfxRect){r.x-4,r.y-4,56,56},f);
    if(c->logo[0]&&tex_obter_larg(c->logo,60))guia_logo_placa(c->logo,c->nome,r,24,.66f,f,1);
    else{/* Sem logo: o azulejo da coluna de canais. Branco e a cor do foco. */
      if(f<1)gd_cor(r,24,ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,1-f);char ini[8];gv_iniciais(nd,ini,sizeof ini);gd_tx(GD_BODYL,ini,gd_mistura(NV_C_GLASS_FG,gd_tinta_foco(),gv_ff_tinta(f)),r.x+(48-gd_larg(GD_BODYL,ini))*.5f,r.y+10,40);}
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
    if(f<1)gd_cor(r,NV_R_TILE,ajustes_vidro()?(sel?NV_C_GLASS_ROW_FOCUS:NV_C_GLASS_INFO):(sel?NV_C_SOLID_ROW_FOCUS:NV_C_SOLID_INFO),1);
    gd_papel_foco(r,NV_R_TILE,f);
    int total;const char *nome=gd_nome_filtro(i<2?i:i+1,&total);
    snprintf(rot,sizeof rot,"%s",gd_int(total));
    float yc=r.y+32,direita=r.x+w-18-gd_larg(GD_BODY,rot);
    gd_tx(GD_BODY,rot,gd_mistura(NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v),direita,yc-12.5f,w-32);
    if(i&&direita-r.x>200)direita=gd_amostra_categoria(i,direita-14,yc,v);
    gd_tx(GD_BODYL,nome,gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v),r.x+18,yc-13.5f,direita-r.x-30);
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
  gd_cor(r,22,ajustes_vidro()?NV_C_GLASS_ROW_FOCUS:NV_C_SOLID_ROW_FOCUS,s*(1-f));
  plrui_pilula_foco(r,f);
  unsigned t=gd_tinta_foco();
  float nw=gd_tx(GD_BODYL,nome,gd_mistura(NV_C_GLASS_FG_88,t,v),r.x+16,r.y+9,w);
  gd_tx(GD_BODY,conta,gd_mistura(NV_C_GLASS_FG_66,GD_COM_ALFA(t,153),v),r.x+16+nw+8,r.y+10,w);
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
  gd_icone(icone,r.x+20,r.y+24,24,tipo==2?NV_C_PRESSURE_CRIT:NV_C_GLASS_FG);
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
/* Na TV a janela comeca numa meia hora com pelo menos 20 min de passado: quem
 * esta no ar tem bloco legivel a vista, e abrir o guia logo depois da hora cheia
 * nao deixa o foco numa sobra. No Rever, no celular e no desktop (colunas mais
 * estreitas), a hora cheia da prancha. */
static time_t gd_t_base(void){
  time_t b=gv_tbase();
  if(gv_past()||!layout_tv_ativo())return b-b%3600;
  return time(NULL)-b<20*60?b-30*60:b;
}
static float gd_px(GfxRect d,time_t t){
  /* Diferenca em inteiro: a epoca em float so tem passo de 128 s. */
  float min=(float)(t-gd_t_base())/60.0f-gv_tmin;
  return gd_grade_x(d)+min*gd_grade_ppm(d);
}
static float gd_grade_ppm(GfxRect d){return (gd_grade_reg(d)-gd_grade_x(d))/(float)GD_JANELA;}
static void gd_regua(GfxRect d,float ry){
  float gx=gd_grade_x(d),ge=gd_texto_fim(d);
  if(gd_sangra()&&gv_match>0){   /* a posicao na lista mora no cabecalho da coluna */
    char q[120];int vis=gd_vis(d),ate=gv_top+vis>gv_match?gv_match:gv_top+vis;
    if(gv_match>vis)snprintf(q,sizeof q,i18n("Canais · %s–%s de %s"),gd_int(gv_top+1),gd_int(ate),gd_int(gv_match));
    else snprintf(q,sizeof q,"%s · %s",i18n("Canais"),gd_int(gv_match));
    gd_tx(GD_CAP,q,NV_C_EO_TEXT_MUTED,gd_col_x(d),ry+6,GD_COL);
  }else gd_tx(GD_CAP,i18n("Canais"),NV_C_EO_TEXT_MUTED,gd_col_x(d),ry+6,GD_COL);
  time_t now=time(NULL);char hh[16],agora[48];gd_hora(now,hh,sizeof hh);
  snprintf(agora,sizeof agora,i18n("Agora %s"),hh);
  /* O texto comeca no instante; o ponto fica 16 px antes dele. */
  float nx=gd_px(d,now)-16,nw=gd_larg(GD_BODY_SEL,agora)+16;
  /* Horas e «Agora» entram e saem pelas pontas aos poucos, junto com a rolagem.
   * «Agora» so vale com o instante dentro da janela, e nunca divide o lugar com
   * uma hora: a hora apaga no primeiro terco e o «Agora» acende depois. */
  float na=gv_past()?0:fminf(anim_clamp((nx+16-gx+20)/20,0,1),anim_clamp((ge-nw-nx)/24,0,1));
  {/* Parado com o instante antes da janela, o rotulo sai inteiro: nada fica a meio tom. */
    static float dentro=-1;static unsigned visto;
    float alvo=nx+16>=gx-1;
    if(dentro<0||g5_quadro_seq-visto>2)dentro=alvo;
    else if(g5_quadro_seq!=visto)dentro=anim_rampa(dentro,alvo,gv_dt,120);   /* a regua que sai desenha no mesmo quadro */
    visto=g5_quadro_seq;
    na=fminf(na,dentro);
  }
  float og=gfx_opacidade_grupo;
  GfxRecorteAnt ant=gfx_recorte_dentro(gx-17,ry,ge-gx+17,30);
  time_t t0=gd_t_base()+(time_t)floorf(gv_tmin)*60;t0-=t0%1800;
  float meia=30*gd_grade_ppm(d);
  /* Meia hora so quando e o comeco da janela (de onde a rolagem saiu e onde
   * ela para): as outras passam sem rotulo, senao piscam por um quadro. */
  static time_t ini_de,ini_para;
  time_t ini=gd_t_base()+(time_t)gv_tdesl*60;
  if(ini!=ini_para){ini_de=ini_para;ini_para=ini;}
  static char donoHora[16];
  for(time_t t=t0;gd_px(d,t)<ge;t+=1800){
    float x=gd_px(d,t);char h[16];gd_hora(t,h,sizeof h);
    /* Apaga antes de a borda cortar o texto. */
    float w=gd_larg(GD_BODYL,h),a=fminf(anim_clamp(1-(gx-1-x)/16,0,1),anim_clamp((ge+4-x-w)/20,0,1));
    if(t%3600)a*=t==ini_de||t==ini_para?anim_clamp(1-(x-gx)/(meia*.5f),0,1):0;
    /* Junto do «Agora» a hora apaga inteira (proporcional ficava a meio tom,
     * parada). A distancia entre os dois nao muda com a rolagem, so com o
     * relogio: a decisao nasce pronta, um dono por hora, e quem acende e apaga
     * na rolagem e o `na`. */
    float junto=gv_ff_de(&donoHora[(t/1800)&15],(int)(t/1800),fminf(x+w-nx+24,nx+nw+16-x)>8);
    a=fminf(a,1-anim_clamp(na*3,0,1)*junto);
    if(a<=0)continue;
    gfx_opacidade_grupo=og*a;gd_tx(GD_BODYL,h,NV_C_EO_TEXT_MUTED,x,ry+2,w+4);
  }
  if(na>1.0f/3){
    gfx_opacidade_grupo=og*anim_clamp(na*1.5f-.5f,0,1);
    gd_cor((GfxRect){nx,ry+9,9,9},4.5f,NV_C_PRESSURE_CRIT,1);
    gd_tx(GD_BODY_SEL,agora,NV_C_GLASS_FG,nx+16,ry,nw-12);
  }
  gfx_opacidade_grupo=og;
  gfx_recorte_voltar(ant);
}
/* Azulejo do canal na grade: 44 x 44, canto 12, $glass-seg-on, com a letra em
 * Title ou a logo (menor, dentro da mesma peca). */
static int gd_letra_fixture;     /* harness: a prancha mostra sempre a letra */
static void gd_disco_canal(const GVCh *c,const char *nd,GfxRect r,float raio,float a){
  if(c->logo[0]&&!gd_letra_fixture&&tex_obter_larg(c->logo,r.w*1.6f)){guia_logo_placa(c->logo,c->nome,r,raio,0,0,a);return;}
  gd_cor(r,raio,ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,a);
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
static int gd_tmin_ant,gd_tmin_alvo;
static float gd_cel_em(GfxRect d,const EpgProg *p,int minutos){
  float ppm=gd_grade_ppm(d),gx=gd_grade_x(d),ge=gd_texto_fim(d);
  time_t t0=gd_t_base()+(time_t)minutos*60;
  float a=gx+(float)(p->ini-t0)/60.0f*ppm,b=gx+(float)(p->fim-t0)/60.0f*ppm;
  return fminf(b,ge+10)-10-fmaxf(a,gx);
}
static float gd_cel_parada(GfxRect d,const EpgProg *p){return gd_cel_em(d,p,gv_tdesl);}
static float gd_cel_vista(GfxRect d,const EpgProg *p){
  float vista=gd_cel_parada(d,p);
  /* Quem termina curto demais para ter texto usa a largura inteira enquanto
   * rola (o recorte e a opacidade cuidam da saida), em vez de apagar de uma vez. */
  if(vista>=104||fabsf(gv_tmin-(float)gv_tdesl)<=.05f)return vista;
  float dx=(gv_tmin-(float)gv_tdesl)*gd_grade_ppm(d);
  float a=gd_px(d,p->ini)+dx,b=gd_px(d,p->fim)+dx;
  return fminf(b-a-10,gd_texto_fim(d)-gd_grade_x(d)-10);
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
  /* Buraco de mais de 5 min: um bloco apagado diz que nao ha dado (como no guia
   * rapido), em vez de a linha comecar no vazio. Depois do ultimo programa so
   * quando a lista da linha nao foi cortada em GV_PROGS. O bloco so existe com
   * largura para o rotulo inteiro (caixa vazia parece defeito): vale a largura
   * de quando a rolagem horizontal assenta, e ele acende ou apaga no lugar. Um
   * dono por canal, para a linha que entra na rolagem ja nascer pronta. */
  static char donoVao[64];
  const char *sp=i18n("Sem programação");
  float spw=gd_larg(GD_CAP,sp),desl=(gv_tmin-(float)gv_tdesl)*gd_grade_ppm(d);
  for(int j=0;j<=c->np;j++){
    if(j==c->np&&c->np>=GV_PROGS)break;
    float de=j?gd_px(d,c->p[j-1].fim):gx,ate=j<c->np?gd_px(d,c->p[j].ini):ge+10;
    float l=fmaxf(de,gx),r=fminf(ate,ge+10)-10,mw=fminf(r,gd_texto_fim(d))-l-40;
    if(l>=ge||(j&&j<c->np&&c->p[j].ini-c->p[j-1].fim<=5*60))continue;
    /* Largura que sobra quando a rolagem horizontal assenta. */
    float pl=j?fmaxf(de+desl,gx):gx,pw=fminf(fminf(j<c->np?ate+desl:ate,ge+10)-10,gd_texto_fim(d))-pl-40;
    int id=(int)(canal^(unsigned)(j<c->np?c->p[j].ini:c->p[j-1].fim)*2654435761u^1u);
    float cabe=gv_ff_de(&donoVao[canal&63],id,pw>=spw)*anim_clamp((mw-(spw-24))/24,0,1);
    if(cabe<=0)continue;
    GfxRect g={l,y+(h-GV_ROW_H)*.5f,r-l,GV_ROW_H};
    gd_cor(g,14,ajustes_vidro()?NV_C_CARD_SOFT:NV_C_SOLID_KEY,.45f*(1-faixa)*cabe);
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*cabe;
    gd_tx(GD_CAP,sp,gd_mistura(NV_C_GLASS_FG_45,GD_PAPEL_TINTA,faixa),l+20,g.y+(g.h-gd_caixa(GD_CAP))*.5f,mw);
    gfx_opacidade_grupo=og;
  }
  for(int j=0;j<c->np;j++){
    EpgProg *p=&c->p[j];
    float l=fmaxf(gd_px(d,p->ini),gx),r=fminf(gd_px(d,p->fim),ge+10)-10;
    if(r-l<=8||l>=ge)continue;
    int id=(int)(canal^(unsigned)p->ini*2654435761u);
    float f=gv_ff_de(&donoCel,id,k->pf==p),v=fmaxf(gv_ff_tinta(f),faixa),vista=gd_cel_vista(d,p);
    /* Bloco por programa; so o em foco cresce, os outros ficam com 77 no meio da linha. */
    float hb=anim_mistura(GV_ROW_H,h,f);
    /* O que ja acabou recua a caixa, nao so o texto. A caixa fica mesmo sem
     * largura para o titulo: sumindo, a linha ficava com um buraco. So a sobra
     * de poucos pixels de programa cortado pela borda some aos poucos. */
    float resto=1;
    /* So onde o texto curto tambem some (TV): no retrato e no desktop a caixa
     * fica, senao sobra o texto solto. */
    int some=d.w>1200&&gd_sangra();
    if(!gv_past()&&p->fim<=now)resto=.55f*(some?anim_clamp((r-l-12)/36,0,1):1);
    else if(some&&gd_px(d,p->ini)<gx)resto=anim_clamp((r-l-12)/36,0,1);
    /* Fora da TV, a sobra de um programa que a janela cortou nao vira lasca com
     * um ponto solto; programa curto de verdade continua aparecendo. */
    float lasca=1;
    if(!some&&f<=0&&gd_cel_parada(d,p)<24&&(gd_px(d,p->ini)<gx||gd_px(d,p->fim)>ge))lasca=anim_clamp((r-l-24)/24,0,1);
    if(lasca<=0)continue;
    resto*=lasca;
    /* Fora da TV, um programa cortado pela borda e estreito demais para umas
     * tres letras fica so com a caixa: o titulo virava «J…». Some com o corte. */
    float sobra=1;
    if(!some&&f<=0){
      float fora=fmaxf(0,gx-gd_px(d,p->ini))+fmaxf(0,gd_px(d,p->fim)-ge-10);
      sobra=1-anim_clamp(fora/16,0,1);
      if(sobra<1){
        float cabe=r-l-40,minimo=fminf(gd_larg(GD_BODYL,p->titulo),56.0f);
        sobra=fmaxf(sobra,anim_clamp((cabe-minimo)/8,0,1));
      }
    }
    gd_cor((GfxRect){l,y+(h-hb)*.5f,r-l,hb},14,ajustes_vidro()?NV_C_CARD_SOFT:NV_C_SOLID_KEY,(1-f)*(1-faixa)*resto);
    gd_papel_foco(gv_ff_ceder((GfxRect){l,y+(h-hb)*.5f,r-l,hb},f),16,f);
    float x=l+gv_edge_x*f,by=y+gv_edge_y*f;
    /* O que ja acabou recua: o olho vai direto para o que esta no ar. */
    int passou=!gv_past()&&p->fim<=now;
    unsigned tc=gd_mistura(passou?NV_C_GLASS_FG_66:NV_C_EO_TEXT,GD_PAPEL_TINTA,v),sc=gd_mistura(passou?NV_C_GLASS_FG_45:NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v);
    GfxRecorteAnt corte={0};
    if(rolando)corte=gfx_recorte_dentro(l,y-8,r-l,h+16);
    if(vista<104&&d.w>1200&&gd_sangra()){   /* bloco curto: sem reticencias soltas; em foco o heroi diz o nome */
      if(rolando)gfx_recorte_voltar(corte);
      continue;
    }
    /* Rolando, o bloco que sai pela borda apaga o texto antes de cortar letra:
     * quem termina parado sem texto (< 104) zera antes; os outros, no fim. */
    float og0=gfx_opacidade_grupo;
    if(d.w>1200&&gd_sangra()){
      /* Encerrado, cortado pela esquerda e sem largura para o titulo nem para
       * meia duzia de letras dele: fica so a caixa («Estú…» nao diz nada). */
      float parada=gd_cel_parada(d,p),limite=parada>=104?64.0f:104.0f;
      if(passou&&f<=0&&parada>=104&&parada<160&&p->ini<gd_t_base()+(time_t)gv_tdesl*60&&gd_larg(GD_BODYL,p->titulo)>parada-40)limite=parada;
      gfx_opacidade_grupo=og0*anim_clamp((r-l-limite)/40.0f,0,1);
    }
    else gfx_opacidade_grupo=og0*lasca*sobra;
    if(vista<60){
      /* Em retrato um programa curto pode nao caber no formato titulo+hora.
       * Ainda assim o slot precisa aparecer: titulo compacto, cortado pela
       * largura real, em vez de uma lacuna na grade. */
      gd_tx(GD_BODYL,p->titulo,tc,x+4,by+(h-gd_caixa(GD_BODYL))*.5f,vista-8);
      gfx_opacidade_grupo=og0;
      if(rolando)gfx_recorte_voltar(corte);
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
    TxtEstilo et=GD_PAPEL(24,700),es=GD_PAPEL(18,500);
    float tres=0;(void)abre;float ct=gd_caixa(et),cs=gd_caixa(es);
    float ty=by+(h-anim_mistura(50,79,tres))*.5f,fy=by+13;
    float maxw=vista-40,og=gfx_opacidade_grupo;
    float ff=fmaxf(f,guarda),yt=anim_mistura(ty-3*guarda,fy,f),ant=0,anterior=0;
    if(rolando){
      anterior=gd_cel_em(d,p,gd_tmin_ant)-40-bell;
      if(anterior>=64&&fabsf(anterior-(maxw-bell))>=1){
        float agora=fminf(r,gd_texto_fim(d))-l-40-bell;
        TxtLinha longa=txt_linha_corta_bruta(ff>.5f?et:GD_BODYL,p->titulo,255,255,255,255,fmaxf(anterior,maxw-bell));
        ant=(float)f05_titulo_anterior(anterior,agora,maxw-bell,longa.w);
      }
    }
    if(ant>0){gfx_opacidade_grupo=og*ant;gd_tx_cresce(GD_BODYL,et,ff,p->titulo,tc,x+20,yt,anterior);}
    if(ant<1){gfx_opacidade_grupo=og*(1-ant);gd_tx_cresce(GD_BODYL,et,ff,p->titulo,tc,x+20,yt,maxw-bell);}
    gfx_opacidade_grupo=og;
    float my=anim_mistura(ty+31,fy+ct+4,f),fora=anim_clamp((.48f-f)/.15f,0,1),em=anim_clamp((f-.42f)/.25f,0,1);
    if(fora>0){
      snprintf(q,sizeof q,"%s – %s",hi,hf);
      /* Bloco estreito: so o comeco, em vez de «18:47 –…». */
      if(gd_larg(GD_CAP,q)>maxw)snprintf(q,sizeof q,"%s",hi);
      gfx_opacidade_grupo=og*fora;gd_tx(GD_CAP,q,sc,x+20,my,maxw);
      if(tres>.6f){gfx_opacidade_grupo=og*fora*(tres-.6f)*2.5f;
        }
    }
    if(em>0){
      unsigned sf=gd_mistura(NV_C_GLASS_FG_66,NV_C_HOME21_C_393D47,v);
      float ay=by+13+ct+4+cs+4;
      gfx_opacidade_grupo=og*em;
      snprintf(q,sizeof q,"%s – %s",hi,hf);if(gd_larg(es,q)>maxw)snprintf(q,sizeof q,"%s",hi);gd_tx(es,q,sf,x+20,my,maxw);
      /* A terceira linha so entra quando a caixa ja a cobre. */
      gfx_opacidade_grupo=og*em*anim_clamp((h-94)/10,0,1);
      if(vivo){
        snprintf(q,sizeof q,i18n("Ao vivo · faltam %ld min"),falta);
        /* Bloco estreito: a forma curta, em vez de cortar o numero. */
        if(gd_larg(es,q)>maxw)snprintf(q,sizeof q,i18n("Faltam %d min"),(int)falta);
      }else if(futuro){long m=(long)((p->ini-now+59)/60);
        if(m<60)snprintf(q,sizeof q,i18n("Começa em %d min"),(int)m);else snprintf(q,sizeof q,i18n("Começa em %d h %d min"),(int)(m/60),(int)(m%60));}
      else snprintf(q,sizeof q,"%s",i18n(guia_canal_arquivo_tem(c->id,p->ini)?"Do arquivo":"Já passou"));
      const char *ac=i18n(vivo?"Assistir":futuro?(bell>0?"Cancelar lembrete":"Lembrar"):"Rever (guia)");ac=vivo||futuro?ac:guia_canal_arquivo_tem(c->id,p->ini)?gd_ctx("Rever (guia)"):i18n("Ao vivo");
      float aw=gd_larg(GD_PAPEL(18,600),ac),ow=gd_larg(GD_PAPEL(18,700),"OK"),sw=gd_larg(es,q);
      int cabe=maxw>sw+aw+ow+40;
      gd_tx(es,q,sf,x+20,ay,cabe?maxw-aw-ow-24:maxw);
      if(cabe){
        /* A dica acompanha a borda atual da caixa: pela largura final ela
         * saltava centenas de pixels no primeiro quadro da rolagem. Com a
         * caixa ainda estreita, so entra quando ha vao depois do apoio. */
        float dir=fminf(r,gd_texto_fim(d))+gv_edge_x*f-20;
        gfx_opacidade_grupo*=anim_clamp((dir-aw-8-ow-(x+20+sw+8))/24,0,1);
        gd_tx(GD_PAPEL(18,600),ac,tc,dir-aw,ay,aw+4);gd_tx(GD_PAPEL(18,700),"OK",tc,dir-aw-8-ow,ay,ow+4);
      }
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
      gd_icone("aj_bell",fminf(r,gd_texto_fim(d)+10)-38,by+anim_mistura((h-GV_ROW_H)*.5f,0,f)+14,22,gd_mistura(NV_C_GLASS_FG_88,GD_PAPEL_TINTA,v));
      gfx_opacidade_grupo=og;
    }
    gfx_opacidade_grupo=og0;
    if(rolando)gfx_recorte_voltar(corte);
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
static unsigned gd_sai_fica;   /* bit j: a linha j da tela continua com o mesmo canal */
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
 * de filtro vazio). Canal que continua na mesma linha nao apaga e reacende. */
static float gd_grade_trocar(GfxRect d,float y0,float bottom){
  gd_troca_grade.ms+=gv_dt*1000;
  float sai=gd_troca_sai(&gd_troca_grade),entra=gd_troca_entra(&gd_troca_grade);
  gd_sai_fica=0;
  if(entra<1&&!gd_sai_vazio&&gv_match>0&&!gd_linha_alta()&&fabsf(gd_sai_dy-(gv_rol-floorf(gv_rol)))<.01f){
    int i0=(int)floorf(gv_rol)-gv_off;
    for(int j=0;j<gd_sai_n&&i0+j>=0&&i0+j<gv_n;j++)if(!strcmp(gd_sai_ch[j].id,gv_ch[i0+j].id))gd_sai_fica|=1u<<j;
  }
  if(sai>0){
    const float passo=GV_ROW_H+GD_LIN_VAO;
    int ptr=gd_sem_ponteiro,reg=gv_reg;float og=gfx_opacidade_grupo;
    gd_sem_ponteiro=1;gv_reg=0;gfx_opacidade_grupo=og*sai;
    GDLinhaFoco k={0};float cy=y0-gd_sai_dy*passo;
    if(gd_sai_vazio)gd_filtro_vazio(d,1);else if(gv_match<1&&!gv_cartoes())gd_regua(d,y0-38);
    for(int i=0;i<gd_sai_n&&cy+GV_ROW_H<=bottom+2;i++,cy+=passo){
      if(gd_sai_fica&(1u<<i))continue;
      gd_canal(d,cy,GV_ROW_H,&gd_sai_ch[i],&k);gd_celulas(d,cy,GV_ROW_H,&gd_sai_ch[i],&k,i);
    }
    gd_sem_ponteiro=ptr;gv_reg=reg;gfx_opacidade_grupo=og;
  }
  return entra;
}
static GfxRect gd_foco_grade;   /* area do foco da grade no ultimo desenho (w 0 = nenhum) */
/* Altura da linha que abre (foco_mola). Com a seta presa acelera na mesma conta
 * do gd_rolar; a cena congelada da troca de pagina so le o valor. */
static float gd_abre(const void *dono,int id,int aberta){
  float w=FOCO_MOLA_W+12.0f*fmaxf(0,fabsf(gv_rol-(float)gv_top)-1);
  return gv_ff_parado?foco_mola_ver(dono,id):foco_mola(dono,id,aberta,w);
}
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
  int sangra=gd_sangra();
  if(sangra)bottom=NV_TELA_H;
  else if(viaja>0)bottom+=(d.y+d.h-2-bottom)*viaja;
  gv_top=gd_topo(gv_top,gv_lin,vis,gv_match,gd_margem);
  gv_rol=gd_rolar(&gv_rol_v,gv_rol,(float)gv_top);
  {/* a mesma mola em blocos de meia hora */
   if(gd_tmin_alvo!=gv_tdesl){gd_tmin_ant=gd_tmin_alvo;gd_tmin_alvo=gv_tdesl;}
   float x=gd_rolar(&gv_tmin_v,gv_tmin/30.0f,(float)gv_tdesl/30.0f)*30.0f;
   gv_tmin=fabsf(x-(float)gv_tdesl)<.05f?(float)gv_tdesl:x;}
  GfxRecorteAnt ant=gfx_recorte_dentro(d.x,y0-2,sangra?NV_TELA_W-d.x:d.w,bottom-y0+4);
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
    GDLinhaFoco k={gd_abre(&donoLin,id,foc&&gd_linha_alta()),gv_ff_de(&donoFoco,id,foc),0,alta,NULL};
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
    float dentro=anim_clamp((bottom+2-cur)/h,0,1),a=sangra||dentro>=1?1:anim_clamp((dentro-frac0)/(1-frac0),0,1);
    /* A que sai por cima apaga enquanto sobe, em vez de ser fatiada sob a regua. */
    if(cur<y0)a*=anim_clamp(1-(y0-cur)/(GV_ROW_H*.75f),0,1);
    if(a>.004f){
      gfx_opacidade_grupo=og*(i-i0<GD_SAI_N&&gd_sai_fica&(1u<<(i-i0))?1:entra)*a;
      gd_canal(d,cur,h,c,&k);
      gd_celulas(d,cur,h,c,&k,i);
      /* G-10: esqueleto de carregamento nao registra ponteiro_alvo nem foco. */
      if(!row_carregando&&cur+h<=bottom+2)ponteiro_alvo(d.x,cur,d.w,h,point_focus,point_activate,GD_ID_LINHA+i,0);
      gfx_opacidade_grupo=og;
    }
    cur+=h+GD_LIN_VAO;
  }
  if(sangra){   /* a linha cortada escurece para a borda */
    float p[2]={0,1};unsigned v[2]={GD_COM_ALFA(NV_C_GLASS_TINTA,0),GD_COM_ALFA(NV_C_GLASS_TINTA,170)};
    gfx_opacidade_grupo=og*entra;gfx_degrade((GfxRect){0,ANC(990.0f),NV_TELA_W,ANC(90.0f)},0,0,2,p,v);gfx_opacidade_grupo=og;
  }
  gfx_recorte_voltar(ant);
  gd_linha_k=alta;
  float seta=gv_ff_de(&donoSeta,0,!sangra&&gd_chevron()&&gv_top+vis<gv_match)*(1-viaja);
  if(seta>0){
    gfx_opacidade_grupo=og*seta;
    gd_icone("aj_chevron-down",gd_col_x(d),d.y+d.h-37,22,NV_C_EO_TEXT_MUTED);
    {char q[120];snprintf(q,sizeof q,i18n("%s–%s de %s canais · para baixo mostra mais"),gd_int(gv_top+1),gd_int(gv_top+vis),gd_int(gv_match));
     gd_tx(GD_PAPEL(21,400),q,NV_C_EO_TEXT_MUTED,gd_col_x(d)+34,d.y+d.h-38,900);}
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
  if(gk_tem())return 2;
  float av=d.w-2*GD_PAD;int c=3;
  while(c>1&&av-24-(c*277.0f-12)<560.0f)c--;
  return c;
}
static int gd_cart_rows(GfxRect d){
  if(gk_tem())return 3;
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
        gv_off=ns;gv_snapshot_mover();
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
   if(g->logo[0]&&tex_obter_larg(g->logo,180))guia_logo_placa(g->logo,g->base,q,10,0,f,1);
   else{gd_cor(q,10,gd_mistura(ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,NV_C_GLASS_SOLID,v),1);char ini[8];gv_iniciais(g->nome,ini,sizeof ini);gd_tx(GD_TITLE,ini,NV_C_GLASS_FG,q.x+(q.w-gd_larg(GD_TITLE,ini))*.5f,q.y+(q.h-gd_caixa(GD_TITLE))*.5f,q.w);}}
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
    gd_cart_linha(g,base,f);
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
    if(f<1)gd_cor(r,18,ajustes_vidro()?NV_C_GLASS_INFO:NV_C_SOLID_INFO,1);
    gd_papel_foco(r,18,f);
    unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
    gd_icone(t.icone,r.x+18,r.y+14,28,ink);
    gd_tx(GD_BODYL_SEL,t.nome,ink,r.x+18,r.y+83,r.w-36);
    char sub[48];snprintf(sub,sizeof sub,i18n(t.n==1?"%s canal":"%s canais"),gd_int(t.n));
    gd_tx(GD_APOIO,sub,gd_mistura(NV_C_TEXT_SECONDARY,GD_PAPEL_TINTA,v),r.x+18,r.y+114,r.w-36);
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
  static char dono;
  float f=gv_ff_de(&dono,idx,gv_side_open&&!gv_overlay()&&idx==gv_sb_foc()),v=gv_ff_tinta(f);
  GfxRect r=gv_ff_ceder((GfxRect){GV_X+24,y,312,43},f);
  gd_papel_foco(r,NV_R_TILE,f);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
  unsigned c_ink=gd_mistura(NV_C_GLASS_FG_88,GD_PAPEL_TINTA,v);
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
static void gd_lado_txt(void){
  float alfa=gd_lado_alfa,dy=GD_TOPO_ALTA-147.0f;
  if(alfa<.001f&&!gv_side_open)return;
  if(alfa<.001f&&gv_side_open&&!gv_reduzir_movimento())alfa=gv_side;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*alfa;
  gfx_transformar(0,0,1,gd_lado_dx,0);
  GfxRect p={GV_X,GD_TOPO_ALTA,GD_LADO_W,GD_FUNDO-GD_TOPO_ALTA};
  gd_sombra(p,GD_RAIO,alfa);
  gd_painel(p,GD_RAIO,1,1);
  if(!gv_total_n){
    gd_grupo(i18n("Biblioteca"),GV_X+24,171+dy);
    txt_bloco(GD_BODY,i18n("Categorias e pastas aparecem ao adicionar uma lista."),GFX_TOK_BYTES(NV_C_GLASS_FG_66),GV_X+24,210+dy,312,30,1,3);
    gfx_sem_transformar();gfx_opacidade_grupo=og;return;
  }
  char nb[32];
  gd_grupo(i18n("Biblioteca"),GV_X+24,171+dy);
  snprintf(nb,sizeof nb,"%s",gd_int(gv_total_n));gd_lado_linha(2,"aj_tv",i18n("Todos os canais"),nb,198+dy);
  snprintf(nb,sizeof nb,"%s",gd_int(gv_favs));gd_lado_linha(3,"aj_star",i18n("Favoritos"),nb,249+dy);
  snprintf(nb,sizeof nb,"%s",gd_int(gv_recent_n));gd_lado_linha(4,"aj_clock",i18n("Recentes"),nb,300+dy);
  gd_lado_linha(5,"aj_history",gd_ctx("Rever (guia)"),i18n("2 horas antes"),351+dy);
  gd_grupo(i18n("Categorias"),GV_X+24,402+dy);
  gv_cat_scroll();
  int shown=gv_cats-gv_cat_off;if(shown>GV_CAT_WIN)shown=GV_CAT_WIN;
  for(int i=0;i<shown;i++){
    int c=i+gv_cat_off;snprintf(nb,sizeof nb,"%s",gd_int(gv_cat_n[c]));
    gd_lado_linha(6+c,gv_cat_icone(gv_cat[c]),gv_cat[c],nb,429+dy+i*51.0f);
  }
  if(gv_cat_off>0)gd_icone("aj_chevron-up",GV_X+GD_LADO_W-48,398+dy,22,NV_C_EO_TEXT_MUTED);
  if(gv_cat_off+GV_CAT_WIN<gv_cats)gd_icone("aj_chevron-down",GV_X+GD_LADO_W-48,429+dy+GV_CAT_WIN*51.0f,22,NV_C_EO_TEXT_MUTED);
  gfx_sem_transformar();gfx_opacidade_grupo=og;
}
static void gd_lado(void){TXT_INI();gd_lado_txt();TXT_FIM();}

#include "guiav5_cartoes.inc"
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
  if(gk_tem()){gd_corpo(d);return;}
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
  if(gk_tem()&&gd_cart_t>0)return 0;
  if(!gfx_cena_ligada||vm5||gfx_opacidade_grupo!=1||gv_pag_t<1||gv_pag_ms<80||g5_sai_ms<80
     ||gv_pag_copia_ms<80||strcmp(gv_pag_ult,gv_overlay()?gv_pagina:screen)
     ||!strncmp(gv_pag_ult,"esportes-",9)||gd_doca_opcoes.alfa!=1||gd_doca_opcoes_movendo()
     ||gd_doca_t5_oculta_visual()||(!ajustes_vidro()&&gd_fundo_liso()))return 0;
  if(gd_vazio()&&layout_tv_ativo())return 0;
  *d=gd_doca();
  return d->y>=GD_TOPO_BAIXA||gd_vazio()||gd_cat_mix>=1||gd_heroi_alfa()<=.01f;
}
static void en_vazio(void);
static void gd_pagina(int folha_fechando);
static void gd_pagina_txt(int folha_fechando){
  if(gd_vazio()&&layout_tv_ativo()){en_vazio();return;}   /* G-09, G-20, G-21 */
  if(gk_tem()&&gd_cart_t>0){
    static int dentro;
    float t=gd_cart_t,oa=gfx_opacidade_grupo;int cart=gv_cartoes();
    char pg[sizeof gv_pagina];snprintf(pg,sizeof pg,"%s",gv_pagina);
    int reg=gv_reg,ptr=gd_sem_ponteiro,sf=sem_foco;
    /* Fusao sem meio-termo (MOVIMENTO 5): o que sai apaga em 80 dos 160 ms e o
     * que entra comeca aos 40. */
    float p=cart?t:1-t,vai=anim_clamp(1-2*p,0,1),vem=anim_suave((p*160-40)/110);
    float a_grade=cart?vai:vem,a_cart=cart?vem:vai;
    if(t<1&&!dentro&&(a_grade>0||!cart)){   /* a Grade cruza com a pagina, parada quando e ela que sai */
      snprintf(gv_pagina,sizeof gv_pagina,"grade");
      if(cart){gv_reg=0;gd_sem_ponteiro=1;sem_foco=1;}
      gfx_opacidade_grupo=oa*a_grade;dentro=1;gd_cart_t=0;gd_pagina(folha_fechando);gd_cart_t=t;dentro=0;
      snprintf(gv_pagina,sizeof gv_pagina,"%s",pg);gv_reg=reg;gd_sem_ponteiro=ptr;sem_foco=sf;gfx_opacidade_grupo=oa;
    }
    if(!cart){snprintf(gv_pagina,sizeof gv_pagina,"cartoes");gv_reg=0;gd_sem_ponteiro=1;sem_foco=1;}
    gk_desenhar(a_cart);
    if(!cart){snprintf(gv_pagina,sizeof gv_pagina,"%s",pg);gv_reg=reg;gd_sem_ponteiro=ptr;sem_foco=sf;}
    return;
  }
  /* T4: heroi usa f05_t4_heroi_alfa(B(p)) no normal e fade 120 ms no reduzido;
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
  if(movendo&&!gd_doca_opcoes.reduzido)d.y+=24*(1-alfa);
  float og=gfx_opacidade_grupo;
  gfx_opacidade_grupo=og*alfa;
  if(movendo&&ajustes_vidro()){
    int aro=gfx_vidro_sem_aro;gfx_vidro_sem_aro=1;
    GfxRect df=gd_doca_fundo(d);
    gfx_material_tv_regional(df,GD_RAIO/df.h,GFX_MAT_ILHA,1,gd_doca_opcoes.ocultar||folha_fechando);
    gfx_vidro_sem_aro=aro;
    gd_painel_cor(df,GD_RAIO,0,1);
  }else if(!gd_doca_na_cena)gd_painel(gd_doca_fundo(d),GD_RAIO,0,1);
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
static void gd_pagina(int folha_fechando){TXT_INI();gd_pagina_txt(folha_fechando);TXT_FIM();}

/* --- Ilha crescida: folhas (T5), Ir para canal (G-07) e PIN (V-05) ---------- */
/* Ajustes da grade, pastas e estados de fonte: na TV sao a mesma Ilha das
 * outras folhas do guia; desktop e celular seguem com a folha larga. */
static int gd_folha_ajuste(const char *s){
  return layout_tv_ativo()&&(!strcmp(s,"ajustes")||!strcmp(s,"pastas")||!strcmp(s,"erros")
    ||(!strncmp(s,"epg-",4)&&strcmp(s,"epg-saude")));
}
static int gd_folha_ilha(const char *s){
  return !strcmp(s,"dvr-lista")||!strcmp(s,"dvr-gravar")||!strcmp(s,"dvr-regras")||!strcmp(s,"arquivo")||gd_folha_ajuste(s)||!strcmp(s,"opcoes")||!strcmp(s,"canal-opcoes")||!strcmp(s,"vincular-epg")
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
  /* Fechando, o conteudo encolhe com a caixa e apaga ao longo do recolhimento:
   * a caixa nao anda vazia, e ele some quando ela passa de um quarto. */
  if(gd_ilha_est.ativa&&!gd_ilha_est.abrindo&&!gd_ilha_est.reduzido){
    float resta=(float)f05_ilha_fechar_restante(gd_ilha_est.t_ms,gd_ilha_est.dur_ms);
    gd_ilha_a=(float)gd_ilha_est.origem_conteudo*anim_clamp((resta-.25f)/.7f,0,1);
  }
  /* Reduzido: a folha assenta no lugar, entao o texto dela espera a dock sair. */
  if(gd_ilha_est.reduzido)gd_ilha_a=fmaxf(0,1.5f*gd_ilha_a-.5f);
}
/* Aberta no meio de uma saida, a Ilha segue da pose em que estava em vez de
 * voltar a capsula (MOVIMENTO 6); o corpo so continua aceso quando e a mesma
 * folha que volta. Parada, abre do zero. */
static int gd_ilha_voltando(void){return gd_ilha_est.ativa&&gd_ilha_est.abrindo&&gd_ilha_est.origem_veu>0.0&&gd_ilha_est.t_ms<gd_ilha_est.dur_ms;}
static void gd_ilha_abrir(const char *nome){
  int pin=!strcmp(nome,"parental-pin"),red=gv_reduzir_movimento();
  /* So ha pose para continuar se a saida ainda esta na tela. */
  if(pin?strcmp(modal_sai,"parental-pin")!=0:!gv_sai[0]||!gv_ilha_nome(gv_sai))f05_ilha_iniciar_abrir(&gd_ilha_est,red);
  else{
    double corpo=!pin&&strcmp(gv_sai,nome)?0.0:gd_ilha_est.reduzido?f05_ilha_conteudo_alfa_atual(&gd_ilha_est):gd_ilha_a;
    f05_ilha_reabrir(&gd_ilha_est,corpo,red);
  }
  gd_ilha_sync_est();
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
static GfxRecorteAnt gd_folha_clip;static int gd_folha_recorta,gd_folha_encolhe;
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
  /* Ele cresce junto com a forma, preso a direita: desenhado no lugar final, o
   * comeco de cada linha saia cortado pela esquerda («pcoes do Guia»). */
  if(r.w<efw-1&&!gfx_transformado()){
    gfx_transformar(fx+efw,GD_ILHA_Y,r.w/efw,r.x+r.w-(fx+efw),r.y-GD_ILHA_Y);gd_folha_encolhe=1;
  }
  gd_tx(GD_TITLE,tit,NV_C_GLASS_FG,fx+GD_PAD,47,efw>220.0f?efw-210.0f:120.0f);
  gd_cor((GfxRect){fx,gd_texto_inter?95.0f:97.0f,efw,1},0,NV_C_GLASS_DIVIDER,1);
  return alvo;
}
static GfxRect gd_folha_corpo(float h,const char *titulo){
  return gd_folha_corpo_w(640,(int)(h+0.5f),titulo);
}
static void gd_folha_fim(void){
  if(gd_folha_encolhe){gfx_sem_transformar();gd_folha_encolhe=0;}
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
  /* O conteudo e desenhado no lugar final e cresce junto com a forma, preso a
   * direita: assim o nome nunca sai cortado nem vira «Spor…» no meio. */
  int encolhe=r.w<alvo.w-1&&!gfx_transformado();
  if(encolhe)gfx_transformar(alvo.x+alvo.w,alvo.y+alvo.h*.5f,r.w/alvo.w,
                             r.x+r.w-(alvo.x+alvo.w),r.y+r.h*.5f-(alvo.y+alvo.h*.5f));
  const char *id=NULL,*nome=NULL;int alvoi=gv_numero_alvo(&id,&nome);
  float x=alvo.x+16;
  gd_cor((GfxRect){x,40,48,48},24,alvoi>=0?NV_C_EO_TEXT:NV_C_GLASS_SEG,1);
  if(alvoi>=0){const char *logo=NULL;guia_canal_campos(alvoi,NULL,NULL,&logo,NULL,NULL);
    if(logo&&logo[0]&&tex_obter_larg(logo,77))guia_logo_placa(logo,nome,(GfxRect){x,40,48,48},24,.66f,0,1);
    else{char ini[8],nn[140];gv_iniciais(guia_nome_tela(nome,nn,sizeof nn),ini,sizeof ini);
      gd_tx(GD_BODYL,ini,NV_C_GLASS_TINTA,x+(48-gd_larg(GD_BODYL,ini))*.5f,50,40);}}
  else gd_icone("aj_tv",x+12,52,24,NV_C_GLASS_FG_66);
  x+=62;
  float dw=0;
  if(gv_numero[0]){
    /* Digitos em Display com o entreletra da prancha (-0,8). */
    float k=g5_k();TXT_INI();
    /* Na camada do texto as coordenadas vem divididas por k: a transformacao tambem. */
    GfxTransforma tr=gfx_transforma_ler();
    if(encolhe&&k!=1.0f){GfxTransforma tk=tr;tk.ox/=k;tk.oy/=k;tk.dx/=k;tk.dy/=k;gfx_transforma_por(tk);}
    TxtLinha l=(txt_linha_bruta)(GD_DISPLAY,"0",255,255,255,255);
    dw=k*txt_tracking(GD_DISPLAY,gv_numero,GFX_TOK_BYTES(NV_C_GLASS_FG),x/k,(40+(gd_caixa(GD_DISPLAY)-(float)l.h*k)*.5f)/k,1,-0.8f);
    gfx_transforma_por(tr);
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
  if(encolhe)gfx_sem_transformar();
  gfx_recorte_voltar(clip);
  gfx_opacidade_grupo=og;
}

/* Linha com ou sem apoio na mesma coluna: devolve o passo ate a proxima. */
static float gd_linha_passo(int id,const char *icone,const char *rot,const char *apoio,const char *estado,float x,float y,float w){
  gd_linha(id,icone,rot,apoio,estado,x,y,w);
  return apoio&&apoio[0]?76.0f:59.0f;
}
#include "guiav5_folhas.inc"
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
/* Progresso da ilha via f05_mov.h: abre 320 ms expo, conteudo 40-200 ms;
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
static void aq_folha(void);
static void gv_dvr_sheet(void),gr_folha(void),gr_regras_folha(void);
static void gd_ilha_desenhar(const char *s){
  if(!strcmp(s,"dvr-lista")){gv_dvr_sheet();return;}
  if(!strcmp(s,"dvr-gravar")){gr_folha();return;}
  if(!strcmp(s,"dvr-regras")){gr_regras_folha();return;}
  if(!strcmp(s,"arquivo")){aq_folha();return;}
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
