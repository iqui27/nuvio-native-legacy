/* Fluxo 05 · Lote 6 · VOD «palco aberto» (V-01..V-21; movimento VM1–VM16).
 *
 * Pranchas: fluxo05.pen KxNf8 (V-01, Vidro) e kiGo9 (V-01S, Solido). O VOD
 * nao tem dock: a cena do titulo focado ocupa o alto da tela, o heroi
 * editorial fica a esquerda, o horizonte (genero da fileira ativa + capsula
 * de controles) separa o heroi das fileiras, e os posteres sangram pela
 * direita. Incluido depois de guiav5_doca.inc: usa gd_material, gd_tx etc.
 *
 * Movimento: VM1 (mola de foco por cartao), VM2 (mola2 na fileira e entre
 * fileiras), VM3 (cena troca com o foco parado 300 ms, crossfade linear de
 * 200 ms, teto de 1.200 ms para o metadado). Reduzido: tudo no quadro. */

#define V21_M 64.0f              /* margem da prancha (1920 - 2 x 64 = 1792) */
#define V21_CENA_H 760.0f
#define V21_HEROI_Y 138.0f       /* V-01 (KxNf8): heroi x64 y138 w760 */
#define V21_HEROI_Y_2L 114.0f    /* titulo em 2 linhas (N7WE0R) */
/* Cores soltas das pranchas de 22/12 no token existente mais proximo. */
#define V21_C_FICHA NV_C_TEXT_SECONDARY       /* #CBD0DB: ficha, contagem, escopo e origem */
#define V21_C_ROTULO NV_C_HOME21_C_DBDDE0     /* #E1E4EB: titulo do cartao em repouso */
#define V21_C_PAPEL NV_C_HOME21_C_F4F5F7FF    /* #F4F5F8: superficie clara do foco */
#define V21_C_TINTA NV_C_HOME21_C_14171D      /* #141821 / #161821: tinta sobre o papel */
#define V21_C_CONTEXTO NV_C_P8_NAME_REST      /* #C6C6CE: apoio dos estados sem titulo */
#define V21_C_CAMPO NV_C_HOME21_C_24252B      /* #25252A: campo de busca de V-17 */
#define V21_HEROI_W 760.0f
#define V21_HORIZ_Y 461.0f       /* V-01 (KxNf8): horizonte x64 y461 w1792 h56 */
#define V21_HORIZ_H 56.0f
#define V21_FILA_Y 534.0f        /* topo da moldura da fileira ativa */
#define V21_FILA_PASSO 435.0f    /* topo do poster da fileira 1 (549) ao da 2 (984) */
#define V21_MOLDURA_H 351.0f
#define V21_CARTAO_W 214.0f
#define V21_CARTAO_H 321.0f
#define V21_FOCO_DW 20.0f        /* 214 -> 234 */
#define V21_FOCO_DH 30.0f        /* 321 -> 351 */
#define V21_VAO 28.0f
#define V21_PASSO (V21_CARTAO_W+V21_VAO)
#define V21_VISIVEIS 6           /* coluna a partir da qual a fileira rola */
#define V21_RECORTE_Y 520.0f
#define V21_ESPERA_MS 300u
#define V21_CRUZA_MS 200.0f
#define V21_TETO_MS 1200u
#define V21_PALCO_X 436.0f       /* borda do palco com a lateral aberta (iDjFj) */
#define V21_LADO_X 48.0f
#define V21_LADO_Y 147.0f
#define V21_LADO_W 360.0f
#define V21_LADO_H 885.0f
#define V21_LADO_FORA -312.0f    /* VM4: x da lateral fechada */
#define V21_LADO_REDUZ_MS ((float)F05_DUR_REDUZIDO_MS) /* VM4 Reduzido: 120 ms */
/* 650 na prancha; o avanco da Inter no app e 1,6% mais curto, e 638 quebra as
 * linhas no mesmo ponto (V-03, V-06). */
#define V21_SINOPSE_W 638.0f
#define V21_CENA_BLUR 22.0f      /* R1fmX: cena desfocada com o palco aberto */
#define V21_CAMPO_Y 190.0f       /* V-17 (kkPRY): campo 804 (64,190,852,88,r44) */
#define V21_CAMPO_W 852.0f
#define V21_CAMPO_H 88.0f
#define V21_CAMPO_R 44.0f
#define V21_CTX_Y 168.0f         /* V-12, V-15, V-18: contexto x64 y168, apoio 82 abaixo */
#define V21_ID_CW_RETOMAR 890
#define V21_ID_CW_RECOMECAR 891
static float v21_x0=V21_M;       /* borda esquerda do palco no quadro (VM4) */
static float v21_lado_a;         /* alfa da lateral */
static float v21_dock_dy;        /* VM7: deslocamento de quem entra na dock */
static int v21_sem_alvo;         /* desenho sem foco nem ponteiro (o que sai) */
/* Decisao A: origem registrada uma unica vez ao entrar no VOD (1 = Grade/Cartoes). */
static int v21_origem_guia,v21_origem_set;
/* Busca (V-17): estado anterior do catalogo para Voltar no campo 804. */
static char v21_busca_origem[48],v21_busca_grupo[64],v21_v17_q[140];
static int v21_busca_foco;
/* Identidade estavel do poster focado para restaurar apos reindexacao. */
static struct{int ok,kind,col;unsigned rev;char source[24],id[80],grupo[64];}v21_foco_id;
/* Escolha Retomar / Recomecar (V-10): aberta no OK do cartao de retomada. */
static struct{
  int ativo,foco,pos,kind,t,e,prof;
  unsigned ger;Uint32 aberto_ms;
  char chave[48],id[80],source[24],nome[160],faltam[64];
}v21_cw_menu;
/* Fila pendente de troca de temporada (Caso 07: 1 -> 2 -> 1 com pedido em voo). */
static int v21_serie_pend_ativo,v21_serie_pend_season;
/* Carimbo do contexto para invalidar origem/timers em troca de perfil/fonte/geracao. */
static int v21_ctx_prof=-1;
static char v21_ctx_acc[96],v21_ctx_src[65];
static unsigned v21_ctx_catgen;
static void v21_entrar_conteudo(void);
static int v21_acao_estado(void);
static int v21_tem_titulo(void);
static int v21_ep_num(int i);
static G5Item *v21_serie_item(void);
static int v21_registro(const G5Item *s,int temporada,int ep,ProgRegistro *r);
static int v21_concluido(const ProgRegistro *r);
static int v21_pil_de(int temporada);
static void v21_esq_zerar(void);
static void v21_cena_reset(void);
static unsigned v21k_acento(float a);
static unsigned v21_acento_claro(void);
static void v21_ctx_checar(void);
/* «  ·  » da prancha: o texto junta espacos duplos, o NBSP segura a largura. */
#define V21_SEP " \xc2\xa0" "·" "\xc2\xa0 "

/* Caixa de linha do Pencil para a Inter (line-height normal = 1,21). */
static float v21_caixa(int corpo){return roundf((float)corpo*1.21f);}
/* Cor do token com outro alfa (sem literal: o gate --strict-hex). */
static unsigned v21_alfa(unsigned tok,float a){
  if(a<0)a=0;if(a>1)a=1;
  return (tok>>8<<8)|(unsigned)(a*255.0f+.5f);
}
static float v21_tx(int corpo,int peso,const char *s,unsigned cor,float x,float y,float maxw){
  if(!s||!*s||maxw<8)return 0;
  TxtLinha l=txt_linha_corta_bruta(txt_papel_vod(corpo,peso),s,255,255,255,255,maxw);
  txt_desenhar_tom(l,x,y+(v21_caixa(corpo)-(float)l.h)*.5f,GFX_TOK_RGB(cor),GFX_TOK_A(cor));
  return (float)l.w;
}
/* Texto que muda de corpo e de peso com o foco `f`: uma linha so em cada
 * instante, escalada, para o tamanho nao saltar quando a fonte troca. */
static float v21_tx_cresce(int c0,int p0,int c1,int p1,float f,const char *s,unsigned cor,float x,float y,float maxw){
  if(!s||!*s||maxw<8)return 0;
  int c=f>.5f?c1:c0;float corpo=(float)c0+(float)(c1-c0)*f,k=corpo/(float)c;
  TxtLinha l=txt_linha_corta_bruta(txt_papel_vod(c,f>.5f?p1:p0),s,255,255,255,255,maxw/k);
  float w=(float)l.w*k,h=(float)l.h*k;y+=(corpo*1.21f-h)*.5f;
  if(k==1)txt_desenhar_tom(l,x,y,GFX_TOK_RGB(cor),GFX_TOK_A(cor));
  else txt_desenhar_rect(l,(GfxRect){x,y,w,h},GFX_TOK_RGB(cor),GFX_TOK_A(cor));
  return w;
}
/* Deixa a linha pronta no cache sem desenhar: a legenda do cartao muda de peso
 * e de tinta com o foco, e sem isto a superficie clara podia aparecer vazia no
 * primeiro quadro, quando o texto do heroi ja gastou o orcamento. */
static void v21_tx_aquece(int corpo,int peso,const char *s,unsigned cor,float maxw){
  (void)cor;if(s&&*s&&maxw>=8)txt_linha_corta_bruta(txt_papel_vod(corpo,peso),s,255,255,255,255,maxw);
}
static float v21_foco_de(int id);
static float v21_forma_de(int id);
/* 1: vizinho do cartao em foco (vai ganhar foco); 2: o proprio (vai perder).
 * So com o foco assentado, para nao disputar quadro com a transicao. */
static int v21_aquecer(int id){
  if(nav>=0||vod_sidebar||v21_sem_alvo||v21_foco_de(focus)<.998f)return 0;
  return id==focus?2:id==focus-1||id==focus+1;
}
static float v21_larg(int corpo,int peso,const char *s){
  if(!s||!*s)return 0;
  return (float)txt_linha_bruta(txt_papel_vod(corpo,peso),s,255,255,255,255).w;
}
/* Texto com tracking da prancha; `caixa` e a altura da linha (lh do Pencil). */
static float v21_trk(int corpo,int peso,const char *s,unsigned cor,float x,float y,float caixa,float trk,int desenha){
  if(!s||!*s)return 0;
  TxtEstilo e=txt_papel_vod(corpo,peso);
  TxtLinha l=txt_linha_bruta(e,s,255,255,255,255);
  return txt_tracking(e,s,GFX_TOK_BYTES(cor),desenha?x:-1.0f,y+(caixa-(float)l.h)*.5f,GFX_TOK_A(cor),trk);
}
static void v21_cor(GfxRect r,float raioPx,unsigned cor,float a){gd_cor(r,raioPx,cor,a);}
static void v21_borda(GfxRect r,float raioPx,float esp,unsigned cor,float a){
  if(r.w<=0||r.h<=0||a<=.002f)return;
  gfx_anel(r,raioPx/r.h,esp,GFX_TOK_RGB(cor),GFX_TOK_A(cor)*a);
}
static int v21_reduzido(void){return gv_reduzir_movimento();}
/* Rotulo de grupo (dJvN0): Caption $glass-fg-66. */
static void v21_grupo(const char *t,float x,float y){v21_tx(16,500,t,NV_C_GLASS_FG_66,x,y,560);}

/* --- VM3: a cena do titulo focado ---------------------------------------- */
/* Pilha de ate 4 camadas: a de cima cruza por cima da imagem composta das de
 * baixo, entao um foco novo no meio do crossfade parte do que esta na tela,
 * sem salto de alfa. Quando a de cima assenta, as de baixo saem. */
typedef struct{char path[480];int desfoca;float a,ms;}V21Camada;
static V21Camada v21_cam[4];
static int v21_ncam;
static int v21_heroi_ref=-3;
static Uint32 v21_parado_desde;
static int v21_cena_fechou;      /* VM3: no maximo 1 crossfade por foco (sem 2o apos teto) */
static int v21_cena_espera_canc; /* VM3: Voltar durante a espera cancela a troca pendente */
static int v21_capturar_cena;    /* harness: assenta a cena no quadro */

static void v21_cena_reset(void){v21_ncam=0;v21_heroi_ref=-3;v21_parado_desde=0;v21_cena_fechou=0;v21_cena_espera_canc=0;}
static GLuint v21_cena_tex(const V21Camada *c,float *asp){
  if(!c->path[0])return 0;
  GLuint t=c->desfoca?tex_obter_larg(c->path,320):tex_obter_larg(c->path,1280);
  if(!t)return 0;
  *asp=tex_aspecto(c->path);
  /* Transparencia reduzida (Solido): 0 blur. */
  if(c->desfoca&&ajustes_vidro()){GLuint b=gfx_desfocado(t,c->path);if(b)t=b;}
  return t;
}
static void v21_cena_empilha(const char *path,int desfoca,float a){
  if(v21_ncam==4){memmove(&v21_cam[0],&v21_cam[1],3*sizeof v21_cam[0]);v21_cam[0].a=1;v21_cam[0].ms=V21_CRUZA_MS;v21_ncam=3;}
  V21Camada *c=&v21_cam[v21_ncam++];snprintf(c->path,sizeof c->path,"%s",path);c->desfoca=desfoca;c->a=a;c->ms=a>=1.0f?V21_CRUZA_MS:a*V21_CRUZA_MS;
}
/* ref = indice em vod_order do titulo focado (-1 sem titulo); bloqueado sem arte. */
static void v21_cena_passo(int ref,const G5Item *h,int locked,int meta_ok,float dt){
  Uint32 agora=SDL_GetTicks();
  if(ref!=v21_heroi_ref){v21_heroi_ref=ref;v21_parado_desde=agora;v21_cena_fechou=0;v21_cena_espera_canc=0;}
  Uint32 parado=agora-v21_parado_desde;
  char quer[480]="";int desfoca=0;
  if(!v21_cena_espera_canc&&!v21_cena_fechou){
    int pronto=1,empilhou=0;
    if(h&&!locked){
      if(h->backdrop[0])snprintf(quer,sizeof quer,"%s",h->backdrop);
      else if(h->poster[0]&&(meta_ok||parado>=V21_TETO_MS||v21_capturar_cena)){snprintf(quer,sizeof quer,"%s",h->poster);desfoca=1;}
      else if(h->poster[0])pronto=0;   /* espera o metadado: a cena atual fica */
    }
    if(pronto){
      const V21Camada *topo=v21_ncam?&v21_cam[v21_ncam-1]:NULL;
      int igual=topo&&!strcmp(topo->path,quer)&&topo->desfoca==desfoca;
      if(!igual&&(!v21_ncam||parado>=V21_ESPERA_MS||v21_capturar_cena)){
        float a0=(v21_reduzido()||v21_capturar_cena)?1.0f:0.0f;
        v21_cena_empilha(quer,desfoca,a0);
        v21_cena_fechou=1;empilhou=1;
      }else if(igual&&(parado>=V21_ESPERA_MS||v21_capturar_cena)){
        v21_cena_fechou=1;
      }
    }
    if(empilhou)return;
  }
  if(!v21_ncam)return;
  V21Camada *c=&v21_cam[v21_ncam-1];
  float asp=1;
  /* A camada so anda quando a arte ja esta na GPU: nada de cruzar para o vazio.
   * Usa f05_vm3_arte_cache(300 + ms) para alinhar exatamente a 200 ms lineares. */
  if(c->a<1&&(!c->path[0]||v21_cena_tex(c,&asp))){
    c->ms+=dt*1000.0f;
    c->a=v21_reduzido()?1.0f:(float)f05_vm3_arte_cache(300.0+(double)c->ms);
  }
  if(c->a>=1&&v21_ncam>1){v21_cam[0]=*c;v21_ncam=1;}
}
/* Fundo atmosferico sem arte (x3U03k, V-05): bg-neutral e uma luz radial
 * fria centrada em (0,72; 0,24), elipse de 1,1 x 0,9 da tela. A vinheta
 * do gfx so cresce para fora: a luz e o solid-info a meia forca na elipse,
 * apagado de volta ao bg-neutral do centro para a borda. */
static void v21_atmosfera(float a){
  if(a<=.002f)return;
  GfxRect el={NV_TELA_W*.72f-NV_TELA_W*.55f,NV_TELA_H*.24f-NV_TELA_H*.45f,NV_TELA_W*1.1f,NV_TELA_H*.9f};
  GfxRecorteAnt clip=gfx_recorte_dentro(0,0,NV_TELA_W,NV_TELA_H);
  gd_cor(el,0,NV_C_SOLID_INFO,.5f*a);
  gfx_rect(el,0,GFX_VINHETA,0,0,.85f,0,GFX_TOK_RGB(NV_C_BG_NEUTRAL),a);
  gfx_recorte_voltar(clip);
}
static void v21_cena_pintar(void){
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H},cena={0,0,NV_TELA_W,V21_CENA_H};
  gd_cor(tela,0,NV_C_BG_NEUTRAL,1);
  float arte=0;   /* cobertura das camadas com imagem: o veu so cobre arte */
  for(int i=0;i<v21_ncam;i++){
    V21Camada *c=&v21_cam[i];float asp=16.0f/9.0f;
    if(c->a<=.002f)continue;
    if(!c->path[0]){v21_atmosfera(c->a);arte*=1-c->a;continue;}
    arte=arte*(1-c->a)+c->a;
    GLuint t=v21_cena_tex(c,&asp);
    if(asp<=0)asp=16.0f/9.0f;
    if(t)gfx_arte_cover(cena,t,asp,0,0,c->a);
    /* VM4: com o palco aberto a cena desfoca no Vidro (R1fmX, blur 22); Solido: 0 blur.
     * Kids fica nitida: a prancha pede 3 px (JLyFX) e a copia desfocada, de
     * 96 x 54, nao desce de uns 20 px. */
    if(ajustes_vidro()&&t&&!c->desfoca&&!rules.kids&&gv_side>.002f){
      char k[500];snprintf(k,sizeof k,"%s#palco",c->path);
      GLuint b=gfx_desfocado_tela(t,k,V21_CENA_BLUR);
      if(b)gfx_arte_cover(cena,b,asp,0,0,c->a*gv_side);
    }
  }
  /* Veu cinematografico (t0gEaT): bg-neutral, da esquerda e de baixo. No
   * perfil Kids o veu e o denso de N7WE0R (vrlYJ): a arte infantil e clara. */
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*arte;
#define V21_A(a) v21_alfa(NV_C_BG_NEUTRAL,a)
  if(!rules.kids){
    {const float p[4]={0,.28f,.56f,.84f};const unsigned c[4]={V21_A(.961f),V21_A(.8f),V21_A(.4f),V21_A(0)};
     gfx_degrade(tela,0,1,4,p,c);}
    {const float p[3]={0,.14f/.30f,1};const unsigned c[3]={V21_A(.549f),V21_A(0),V21_A(0)};
     gfx_degrade((GfxRect){0,0,NV_TELA_W,NV_TELA_H*.30f},0,0,3,p,c);}
    {const float p[4]={0,.18f/.70f,.32f/.70f,.40f/.70f};const unsigned c[4]={V21_A(0),V21_A(.741f),V21_A(.961f),V21_A(1)};
     gfx_degrade((GfxRect){0,NV_TELA_H*.30f,NV_TELA_W,NV_TELA_H*.70f},0,0,4,p,c);}
  }else{
    /* 5 paradas na horizontal: duas rampas de ate 4 (corte em 0,66). */
    {const float p[3]={0,.38f/.66f,1};const unsigned c[3]={V21_A(.961f),V21_A(.922f),V21_A(.878f)};
     gfx_degrade((GfxRect){0,0,NV_TELA_W*.66f,NV_TELA_H},0,1,3,p,c);}
    {const float p[3]={0,.16f/.34f,1};const unsigned c[3]={V21_A(.878f),V21_A(.451f),V21_A(.102f)};
     gfx_degrade((GfxRect){NV_TELA_W*.66f,0,NV_TELA_W*.34f,NV_TELA_H},0,1,3,p,c);}
    {const float p[3]={0,.12f/.28f,1};const unsigned c[3]={V21_A(.651f),V21_A(.2f),V21_A(.2f)};
     gfx_degrade((GfxRect){0,0,NV_TELA_W,NV_TELA_H*.28f},0,0,3,p,c);}
    {const float p[4]={0,.17f/.72f,.34f/.72f,.42f/.72f};const unsigned c[4]={V21_A(.2f),V21_A(.8f),V21_A(.961f),V21_A(1)};
     gfx_degrade((GfxRect){0,NV_TELA_H*.28f,NV_TELA_W,NV_TELA_H*.72f},0,0,4,p,c);}
  }
#undef V21_A
  gfx_opacidade_grupo=og;
}

/* --- VM5: troca de aba Grade/Cartoes <-> VOD -------------------------------- */
/* Navegacao, capsula e dock ficam; so o conteudo troca. O conteudo que sai
 * (heroi e dock) apaga em 120 ms e o que entra comeca aos 80, sem subir,
 * para nenhum quadro ficar vazio; a cena cruza em 200 ms linear (na ida,
 * do fundo do Guia para o backdrop; na volta, do backdrop para o video,
 * quando a previa reabre, com teto de 1.200 ms). Reduzido: cena no quadro,
 * heroi e dock saem em 80 ms e entram dos 40 aos 120. Troca no meio inverte dos alfas atuais. */
#define V21_VM5_SAI_MS 120.0f
#define V21_VM5_ENTRA_MS 160.0f
#define V21_VM5_CENA_MS 200.0f
#define V21_VM5_TETO_MS 1200.0f
static float v21_vm5_cena_a=1;   /* alfa da cena do VOD (v21_cena_desenhar) */
static struct{int ativo,ida,baixo_pend;unsigned ger,baixo_ger;Uint32 t0,tc;float c0;char de[48];}v21_vm5;
static int v21_e_catalogo(const char *s);
static int v21_e_ficha(const char *s);
static void v21_cena_desenhar(void){
  if(v21_vm5_cena_a<=.002f)return;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*v21_vm5_cena_a;
  v21_cena_pintar();gfx_opacidade_grupo=og;
}
static int v21_vm5_guia(const char *s){return !strcmp(s,"grade")||!strcmp(s,"cartoes");}
static int v21_vm5_vod(const char *s){return v21_e_catalogo(s)&&strcmp(s,"vod-kids");}
static float v21_vm5_t(void){return (float)(SDL_GetTicks()-v21_vm5.t0);}
static float v21_vm5_sai(void){
  return 1.0f-anim_clamp(v21_vm5_t()/(v21_reduzido()?80.0f:V21_VM5_SAI_MS),0,1);
}
static float v21_vm5_entra(void){
  float t=v21_vm5_t();
  if(v21_reduzido())return anim_clamp((t-40.0f)/80.0f,0,1);
  return anim_suave((t-80.0f)/V21_VM5_ENTRA_MS);   /* a tecla segue presa ate f05_vm5_alfa passar de .5 */
}
/* Progresso da cena do VOD na tela (1 = o backdrop inteiro). */
static float v21_vm5_cena(void){
  Uint32 agora=SDL_GetTicks();
  if(v21_vm5.ida){
    if(v21_reduzido())return 1;
    return v21_vm5.c0+(1-v21_vm5.c0)*(float)f05_sat((double)(agora-v21_vm5.tc)/V21_VM5_CENA_MS);
  }
  if(!v21_vm5.tc&&(guia_preview_no_ar()||!guia_preview_ligado()||(float)(agora-v21_vm5.t0)>=V21_VM5_TETO_MS))
    v21_vm5.tc=agora?agora:1;
  if(!v21_vm5.tc)return v21_vm5.c0;
  if(v21_reduzido())return 0;
  return v21_vm5.c0*(1-(float)f05_sat((double)(agora-v21_vm5.tc)/V21_VM5_CENA_MS));
}
static int v21_vm5_ida(void){return v21_vm5.ativo&&v21_vm5.ida&&v21_vm5_vod(screen);}
static int v21_vm5_volta(void){return v21_vm5.ativo&&!v21_vm5.ida&&v21_vm5_guia(screen);}
/* Decisao C: ↓ da aba entra no 1o cartao ESTRITAMENTE quando alfa > 0,5
 * (f05_vm5_aceita_baixo: 200 ms == 0,5 ainda segura; reduzido 60 ms == 0,5 segura). */
static int v21_vm5_segura_input(void){
  if(!v21_vm5_ida())return 0;
  double t=(double)v21_vm5_t();
  if(v21_reduzido())return f05_reduzido_alfa(t)<=0.5;
  return !f05_vm5_aceita_baixo(t);
}
/* Chamado na troca de tela (desenho): comeca, inverte ou encerra a VM5 e
 * registra a origem do VOD uma unica vez (Decisao A). */
static void v21_vm5_trocou(const char *de,const char *para){
  int veio_guia=v21_vm5_guia(de)&&v21_vm5_guia(gv_saida);
  if(!strncmp(para,"vod-",4)){
    if(!v21_origem_set){v21_origem_guia=v21_vm5_guia(gv_saida)?1:0;v21_origem_set=1;}
  }else if(!strncmp(de,"vod-",4)&&strncmp(para,"parental-",9)){
    v21_origem_guia=0;v21_origem_set=0;v21_cw_menu.ativo=0;
  }
  int ida=veio_guia&&v21_vm5_vod(para),volta=v21_vm5_vod(de)&&v21_vm5_guia(para);
  if(!ida&&!volta){
    /* Dentro do VOD (Filmes <-> Series, busca) a VM5 segue; fora dele, acaba. */
    if(!(v21_vm5.ida&&v21_vm5_vod(de)&&v21_vm5_vod(para))){v21_vm5.ativo=0;v21_vm5.baixo_pend=0;v21_vm5.ger++;}
    return;
  }
  if(ida){nav=3;vod_return_focus=VOD_ITEM;}
  Uint32 agora=SDL_GetTicks();
  float c=v21_vm5.ativo?v21_vm5_cena():ida?0:1,t=v21_vm5.ativo?v21_vm5_t():1e9f;
  Uint32 t0=agora;
  if(v21_vm5.ativo&&v21_vm5.ida!=ida){
    /* Inverte: quem saia vira quem entra, do alfa em que esta (normal e reduzido). */
    if(v21_reduzido()){
      float ent=(float)f05_reduzido_alfa((double)t);
      t0=agora-(Uint32)((1.0f-ent)*F05_DUR_REDUZIDO_MS);
    }else{
      float sai=1.0f-(float)f05_sat((double)t/V21_VM5_SAI_MS),entra=anim_suave((t-80.0f)/V21_VM5_ENTRA_MS);
      float tn=sai>0?80.0f+V21_VM5_ENTRA_MS*(.5f-sinf(asinf(1-2*sai)/3)):V21_VM5_SAI_MS*(1-entra);
      t0=agora-(Uint32)tn;
    }
  }
  v21_vm5.ger++;v21_vm5.baixo_pend=0;
  v21_vm5.ativo=1;v21_vm5.ida=ida;v21_vm5.t0=t0;v21_vm5.c0=c;v21_vm5.tc=ida?agora:0;
  snprintf(v21_vm5.de,sizeof v21_vm5.de,"%s",de);
}
/* Atualiza VM5: consome ↓ pendente da mesma geracao no 1o quadro > 0,5 e encerra ao assentar. */
static void v21_vm5_passo(void){
  if(!v21_vm5.ativo){v21_vm5.baixo_pend=0;return;}
  if(v21_vm5.baixo_pend){
    if(!v21_vm5.ida||!v21_vm5_vod(screen)||v21_vm5.baixo_ger!=v21_vm5.ger||nav!=3||vod_sidebar||v21_cw_menu.ativo)
      v21_vm5.baixo_pend=0;
    else if(!v21_vm5_segura_input()){
      v21_vm5.baixo_pend=0;
      v21_entrar_conteudo();
    }
  }
  float c=v21_vm5_cena();
  float dur=v21_reduzido()?(float)F05_DUR_REDUZIDO_MS:(V21_VM5_SAI_MS+V21_VM5_ENTRA_MS);
  if(v21_vm5_t()>=dur&&(v21_vm5.ida?c>=1:c<=0))v21_vm5.ativo=0;
}
/* O que sai, desenhado sem foco, sem ponteiro e sem registrar hitboxes nem avancar molas. */
static void v21_vm5_fantasma(void (*f)(void),float a){
  if(a<=.002f)return;
  char cur[48];snprintf(cur,sizeof cur,"%s",screen);snprintf(screen,sizeof screen,"%s",v21_vm5.de);
  int reg=gv_reg,sf=sem_foco,sp=gd_sem_ponteiro,sa=v21_sem_alvo,pa=gv_ff_parado;
  gv_ff_parado=1;gv_reg=0;sem_foco=1;gd_sem_ponteiro=1;v21_sem_alvo=1;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  f();
  gfx_opacidade_grupo=og;gv_reg=reg;sem_foco=sf;gd_sem_ponteiro=sp;v21_sem_alvo=sa;gv_ff_parado=pa;
  snprintf(screen,sizeof screen,"%s",cur);
}
static void v21_vm5_guia_conteudo(void){gd_pagina(0);}
static void v21_vm5_guia_video(void){gd_video(NULL);}
/* Leitura para as provas de movimento (sem efeito no desenho). */
static __attribute__((unused)) float v21_vm5_ativo_sai(void){return v21_vm5.ativo?v21_vm5_sai():0;}
static __attribute__((unused)) float v21_vm5_ativo_entra(void){return v21_vm5.ativo?v21_vm5_entra():1;}
static __attribute__((unused)) float v21_vm5_ativo_cena(void){return v21_vm5.ativo?v21_vm5_cena():v21_vm5.ida?1:0;}

/* --- heroi editorial (HrMk9) --------------------------------------------- */
static void v21_selo(float x,float cy,const char *s){
  float w=9+v21_trk(16,700,s,NV_C_GLASS_FG_88,0,0,0,.5f,0)+9;
  GfxRect r={x,cy-13,w,26};
  if(!ajustes_vidro())v21_cor(r,6,NV_C_SOLID_INFO,1);
  v21_trk(16,700,s,NV_C_GLASS_FG_88,x+9,r.y,26,.5f,1);
}
static float v21_selo_w(const char *s){return 18+v21_trk(16,700,s,NV_C_GLASS_FG_88,0,0,0,.5f,0);}
static void v21_duracao(int min,char *d,size_t n){
  d[0]=0;if(min<=0)return;
  if(min<60)snprintf(d,n,i18n("%d min"),min);
  else snprintf(d,n,i18n("%dh %02dm"),min/60,min%60);
}
/* Tecla OK do heroi bloqueado (E5n5V3): 43 x 26, glass-chip, 16/700, sem aro. */
static float v21_tecla_ok(float x,float cy,int desenha){
  float w=9+v21_trk(16,700,"OK",NV_C_TEXT_PRIMARY,0,0,0,.5f,0)+9;
  if(desenha){
    GfxRect r={x,cy-13,w,26};
    v21_cor(r,6,ajustes_vidro()?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
    v21_trk(16,700,"OK",NV_C_TEXT_PRIMARY,x+9,r.y,26,.5f,1);
  }
  return w;
}
/* Heroi do titulo bloqueado (YkOLX): sem arte nem ficha; selo parental,
 * motivo e a acao do PIN. O nome do titulo nao aparece. */
static void v21_heroi_bloqueado(const G5Item *h){
  int vidro=ajustes_vidro();
  float x=v21_x0,y=V21_HEROI_Y,cy=y+14;
  {const char *s=i18n("CONTROLE PARENTAL");
   float tw=v21_trk(18,700,s,NV_C_AMBER,0,0,0,1.4f,0);
   GfxRect r={x,y,11+13+6+tw+11,28};
   v21_cor(r,6,NV_C_AMBER,.102f/GFX_TOK_A(NV_C_AMBER));
   gd_icone("aj_lock",x+11,cy-6.5f,13,NV_C_AMBER);
   v21_trk(18,700,s,NV_C_AMBER,x+11+13+6,y,28,1.4f,1);
   char cat[200];snprintf(cat,sizeof cat,"%s" V21_SEP "%s",i18n(h->kind==G5_SERIES?"Séries":"Filmes"),vod_category(h->group));
   v21_tx(15,500,cat,NV_C_GLASS_FG_55,r.x+r.w+12,cy-v21_caixa(15)*.5f,V21_HEROI_W);}
  y+=28+9;
  v21_trk(58,700,i18n("Conteúdo bloqueado"),NV_C_TEXT_PRIMARY,x,y,58*1.06f,-1.3f,1);
  y+=58*1.06f+9;
  {float lh=20*1.45f;
   y+=txt_bloco_bruto(txt_papel_vod(20,400),i18n("Bloqueado pelo controle parental deste perfil. Abrir o título pede o PIN."),
     GFX_TOK_BYTES(NV_C_GLASS_FG_66),x,y+(lh-v21_caixa(20))*.5f,520,lh,GFX_TOK_A(NV_C_GLASS_FG_66),3)+9;}
  y+=8;cy=y+22;
  {const char *t=i18n("Digitar PIN para abrir");
   float kw=v21_tecla_ok(0,0,0);
   GfxRect r={x,y,10+kw+10+v21_larg(20,600,t)+18,44};
   v21_cor(r,22,vidro?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,1);
   v21_tecla_ok(x+10,cy,1);
   v21_tx(20,600,t,NV_C_TEXT_PRIMARY,x+10+kw+10,cy-v21_caixa(20)*.5f,400);
   x+=r.w+18;}
  {char o[200];const char *q=gv_quali(h->name);
   snprintf(o,sizeof o,"%s%s%s%s",draft.name[0]?draft.name:i18n("Do seu IPTV"),q[0]?V21_SEP:"",q,h->ext[0]?V21_SEP:"");
   size_t n=strlen(o);for(const char *s=h->ext;*s&&n+1<sizeof o;s++)o[n++]=(char)toupper((unsigned char)*s);o[n]=0;
   v21_tx(15,500,o,NV_C_GLASS_FG_45,x,cy-v21_caixa(15)*.5f,600);}
}
static int v21_cw(const VodRow *row);
static int v21_filme_progresso(ProgRegistro *r);
static void v21_heroi_dica(const char **tecla_out,char *texto,size_t cap){
  *tecla_out="OK";
  if(vod_sidebar){*tecla_out="→";snprintf(texto,cap,"%s",i18n(!strcmp(screen,"vod-series")?"Voltar às séries":"Voltar aos filmes"));return;}
  if(!strcmp(screen,"vod-serie-temporadas")){
    if(episodes_mode&&focus>=V21_ID_EP&&focus<V21_ID_EP+count){
      int i=focus-V21_ID_EP,num=v21_ep_num(i);
      G5Item *s=v21_serie_item();ProgRegistro r;
      if(s&&v21_registro(s,selected_season,num,&r)&&!v21_concluido(&r)&&r.posSeg>=r.durSeg*.01){
        snprintf(texto,cap,i18n("Retomar episódio %d"),num);return;
      }
      snprintf(texto,cap,"%s",i18n("Assistir"));return;
    }
    if(v21_serie_estado==1){*tecla_out="↩";snprintf(texto,cap,"%s",i18n("Voltar ao catálogo"));return;}
    if(v21_serie_estado==2){snprintf(texto,cap,"%s",i18n("Tentar novamente"));return;}
    if(v21_serie_estado==0&&!count){*tecla_out="↑ ↓";snprintf(texto,cap,"%s",i18n("Escolher temporada"));return;}
    snprintf(texto,cap,"%s",i18n("Assistir"));return;
  }
  if(!strcmp(screen,"vod-titulo")){snprintf(texto,cap,"%s",i18n(v21_filme_progresso(NULL)?"Retomar":"Assistir"));return;}
  if(vod_rows&&vod_layout&&vod_size>0){
    int p=vod_position(),r=vod_row_at(p);
    if(r>=0&&r<vod_rows&&v21_cw(&vod_layout[r])){
      snprintf(texto,cap,"%s",i18n("Retomar ou recomeçar"));
      return;
    }
  }
  snprintf(texto,cap,"%s",i18n("Ver detalhes"));
}
static float v21_heroi_tit=1,v21_heroi_resto=1;   /* opacidade do titulo e do resto na troca */
static void v21_heroi(const G5Item *h,int locked){
  int vidro=ajustes_vidro(),lang=ajustes_idioma();
  float x=v21_x0,y=V21_HEROI_Y;
  char kick[200],up[256];
  if(locked){v21_heroi_bloqueado(h);return;}
  /* Perfil Kids (N7WE0R): «PERFIL KIDS · <categoria>». */
  if(rules.kids){
    snprintf(kick,sizeof kick,"%s" V21_SEP "%s",i18n("Perfil Kids"),vod_category(h->group));
  }else snprintf(kick,sizeof kick,"%s" V21_SEP "%s",i18n(h->kind==G5_SERIES?"Séries":"Filmes"),vod_category(h->group));
  idioma_maiusc_em(lang,up,sizeof up,kick);
  char nome[160],l1[160];const char *titulo=guia_nome_limpo(h->name,nome,sizeof nome),*l2=NULL;
  /* Titulo em ate 2 linhas (N7WE0R): quebra na ultima palavra que cabe em
   * 760; com 2 linhas o heroi sobe a y114. */
  if(v21_trk(60,700,titulo,NV_C_TEXT_PRIMARY,0,0,0,-1.4f,0)>V21_HEROI_W){
    size_t corte=0;
    for(size_t i=1;titulo[i];i++)if(titulo[i]==' '&&i<sizeof l1){
      memcpy(l1,titulo,i);l1[i]=0;
      if(v21_trk(60,700,l1,NV_C_TEXT_PRIMARY,0,0,0,-1.4f,0)<=V21_HEROI_W)corte=i;else break;
    }
    if(corte){memcpy(l1,titulo,corte);l1[corte]=0;l2=titulo+corte+1;titulo=l1;}
  }
  float vao=9.0f;if(l2)y=V21_HEROI_Y_2L;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*v21_heroi_tit;
  v21_trk(18,600,up,NV_C_GLASS_FG_62,x,y,v21_caixa(18),NV_TRACKING_FLOW00_KICKER,1);
  y+=v21_caixa(18)+vao;
  for(int ln=0;ln<(l2?2:1);ln++){
    const char *s=ln?l2:titulo;
    if(v21_trk(60,700,s,NV_C_TEXT_PRIMARY,0,0,0,-1.4f,0)<=V21_HEROI_W)v21_trk(60,700,s,NV_C_TEXT_PRIMARY,x,y,60*1.04f,-1.4f,1);
    else{TxtLinha l=txt_linha_corta_bruta(txt_papel_vod(60,700),s,GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),255,V21_HEROI_W);txt_desenhar(l,x,y+(60*1.04f-(float)l.h)*.5f);}
    y+=60*1.04f;
  }
  y+=vao;gfx_opacidade_grupo=og*v21_heroi_resto;
  if(!locked){
    /* Linha de metadados (HUfWb): altura 34, itens centrados. */
    float cy=y+17,mx=x;
    if(h->rating[0]&&strcmp(h->rating,"0")&&strcmp(h->rating,"0.0")){
      char nota[16];snprintf(nota,sizeof nota,"%s",h->rating);idioma_decimal_texto(nota,lang);
      float w=11+14+6+v21_larg(19,700,nota)+11;GfxRect r={mx,cy-15,w,30};
      v21_cor(r,NV_R_BADGE,vidro?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
      gd_icone("aj_star",mx+11,cy-7,14,NV_C_GOLD);
      v21_tx(19,700,nota,NV_C_TEXT_PRIMARY,mx+31,cy-v21_caixa(19)*.5f,80);
      mx+=w+12;
    }
    char ficha[200]="",dur[32];v21_duracao(h->duration,dur,sizeof dur);
    /* Pagina de serie (V-06): a ficha conta as temporadas, nao a duracao. */
    if(h->kind==G5_SERIES){dur[0]=0;if(!strcmp(screen,"vod-serie-temporadas")&&v21_nseasons)snprintf(dur,sizeof dur,i18n(v21_nseasons==1?"%d temporada":"%d temporadas"),v21_nseasons);}
    const char *partes[3]={h->year,h->genre,dur};
    for(int i=0;i<3;i++)if(partes[i][0]){size_t n=strlen(ficha);snprintf(ficha+n,sizeof ficha-n,"%s%s",n?V21_SEP:"",partes[i]);}
    if(ficha[0])mx+=v21_tx(21,500,ficha,V21_C_FICHA,mx,cy-v21_caixa(21)*.5f,V21_HEROI_W-(mx-x))+12;
    if(h->age>=0){char idade[16];if(h->age>0)snprintf(idade,sizeof idade,i18n("%d+"),h->age);else snprintf(idade,sizeof idade,"%s",i18n("L"));v21_selo(mx,cy,idade);mx+=v21_selo_w(idade)+12;}
    const char *q=gv_quali(h->name);if(q[0]){v21_selo(mx,cy,q);mx+=v21_selo_w(q)+12;}
    y+=34+vao;
    if(h->plot[0]){
      /* Sinopse em 2 linhas no catalogo e em ate 3 na pagina de serie (J5gnH). */
      int linhas=v21_e_ficha(screen)?3:2;float lh=22*1.44f;
      float used=txt_bloco_bruto(txt_papel_vod(22,400),h->plot,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y+(lh-v21_caixa(22))*.5f,V21_SINOPSE_W,lh,GFX_TOK_A(NV_C_GLASS_FG_88),linhas);
      y+=used+vao;
    }
  }
  /* Rodape: dica de acao acompanha o foco (V-01/V-03/V-06..09/V-10) e origem. */
  y+=6;
  float cy=y+20;
  {const char *tk="OK";char ver[96];v21_heroi_dica(&tk,ver,sizeof ver);
   float kw=8+v21_trk(16,700,tk,NV_C_TEXT_PRIMARY,0,0,0,.4f,0)+8;
   float w=10+kw+10+v21_larg(20,600,ver)+16;GfxRect r={x,y,w,40};
   v21_cor(r,20,vidro?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
   v21_cor((GfxRect){x+10,cy-12,kw,24},6,vidro?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,1);
   v21_trk(16,700,tk,NV_C_TEXT_PRIMARY,x+18,cy-12,24,.4f,1);
   v21_tx(20,600,ver,NV_C_TEXT_PRIMARY,x+10+kw+10,cy-v21_caixa(20)*.5f,360);
   x+=w+18;}
  {char origem[200];snprintf(origem,sizeof origem,"%s%s%s",draft.name[0]?draft.name:i18n("Do seu IPTV"),h->ext[0]&&!locked?V21_SEP:"",locked?"":h->ext);
   char up2[200];size_t n=0;for(const char *s=origem;*s&&n+1<sizeof up2;s++)up2[n++]=*s;up2[n]=0;
   /* Extensao do container em maiusculas (mkv -> MKV), como a prancha. */
   char *ext=strstr(up2,V21_SEP);if(ext)for(char *s=ext;*s;s++)*s=(char)toupper((unsigned char)*s);
   gd_icone("aj_tv",x,cy-7.5f,15,NV_C_GLASS_FG_45);
   v21_tx(18,500,up2,V21_C_FICHA,x+22,cy-v21_caixa(18)*.5f,600);}
  gfx_opacidade_grupo=og;
}
/* O heroi do catalogo troca em fusao com o cartao em foco. Quando so a ficha
 * do mesmo titulo chega do provedor, o nome fica parado e o resto cruza. */
static void v21_heroi_troca(const G5Item *h,int locked){
  static G5Item it[2];static int trava[2],k;static GDTroca troca;static Uint32 ult;
  Uint32 a=SDL_GetTicks();float og=gfx_opacidade_grupo;
  int mesmo=!strcmp(it[k].id,h->id)&&it[k].kind==h->kind&&!strcmp(it[k].name,h->name)&&trava[k]==locked;
  if(!ult||a-ult>250||gv_reduzir_movimento())troca=(GDTroca){0};
  else if(!mesmo||strcmp(it[k].plot,h->plot)||strcmp(it[k].genre,h->genre)||strcmp(it[k].year,h->year)||it[k].duration!=h->duration){k=!k;gd_troca_bater(&troca);}
  ult=a;it[k]=*h;trava[k]=locked;troca.ms+=gv_dt*1000;
  float sai=gd_troca_sai(&troca),entra=gd_troca_entra(&troca);
  mesmo=!strcmp(it[0].id,it[1].id)&&!strcmp(it[0].name,it[1].name)&&trava[0]==trava[1];
  if(sai>0){
    if(trava[!k])gfx_opacidade_grupo=og*sai;else{v21_heroi_tit=mesmo?0:sai;v21_heroi_resto=sai;}
    v21_heroi(&it[!k],trava[!k]);gfx_opacidade_grupo=og;
  }
  if(locked)gfx_opacidade_grupo=og*entra;else{v21_heroi_tit=mesmo?1:entra;v21_heroi_resto=entra;}
  GfxTransforma tr=gfx_transforma_ler();
  if(!mesmo&&entra<1)gfx_transformar_sobre(0,0,1,0,plrTrocaDy(entra));
  v21_heroi(h,locked);gfx_transforma_por(tr);
  gfx_opacidade_grupo=og;v21_heroi_tit=v21_heroi_resto=1;
}

/* --- horizonte: genero da fileira ativa + capsula de controles (SgMvi) ---- */
static int v21_foc(int id){return nav<0&&focus==id&&!vod_sidebar&&!sem_foco&&!v21_cw_menu.ativo;}
/* Foco na capsula (V-12, V-13): superficie clara #F4F5F8 com tinta escura e
 * 19/700, sem acento; repouso 19/500 (KxNf8). */
static void v21_foco_papel(GfxRect r,float f){if(f>0)v21_cor(r,r.h*.5f,V21_C_PAPEL,f);}
/* Foco 0..1 do controle; a cena que sai guarda a pose em que estava. */
static float v21_ff_de(const void *dono,int id,int foc){
  int p=gv_ff_parado;if(v21_sem_alvo)gv_ff_parado=1;
  float f=gv_ff_de(dono,id,foc&&!v21_sem_alvo);
  gv_ff_parado=p;if(foc&&!v21_sem_alvo)foco_visto=1;
  return f;
}
static float v21_ff(int id){return v21_ff_de(gv_ff_dono(id),id,v21_foc(id));}
/* O tamanho do mesmo controle (gv_ff_ini), mais o ceder na ponta da lista. `f` e a luz;
 * `solto` = botao de uma fileira curta, que anda com os vizinhos. */
static GfxTransforma v21_ini(const void *dono,int id,int foc,GfxRect r,float max,float f,int solto){
  GfxTransforma t=gfx_transforma_ler();int p=gv_ff_parado;if(v21_sem_alvo)gv_ff_parado=1;
  if(f>0&&!v21_sem_alvo&&(gv_edge_x!=0||gv_edge_y!=0))gfx_transformar_sobre(0,0,1,gv_edge_x*f,gv_edge_y*f);
  gv_chute=0;foc=foc&&!v21_sem_alvo;
  if(solto)gv_solto_ini(dono,id,foc,r,max);else gv_ff_ini(dono,id,foc,r,max);
  gv_ff_parado=p;return t;
}
static void v21_solto_icone(const char *nome,float x,float y,float lado,unsigned cor){
  gv_solto_icone((GfxRect){x,y,lado,lado},nome,GFX_TOK_RGB(cor),GFX_TOK_A(cor));
}
static const char v21_capsula_foco,v21_capsula_tipo;   /* a capsula e a mesma em todas as telas do VOD */
static float v21_cf(int id){return v21_ff_de(&v21_capsula_foco,id,v21_foc(id));}
static float v21_larg_f(int corpo,int p0,int p1,const char *t,float f){
  return f<=0?v21_larg(corpo,p0,t):f>=1?v21_larg(corpo,p1,t):anim_mistura(v21_larg(corpo,p0,t),v21_larg(corpo,p1,t),f);
}
static float v21_acao_w(const char *t,float icone,float f){return 14+icone+7+v21_larg_f(19,500,NV_TXT_TITLE_WEIGHT,t,f)+14;}
static void v21_alvo(int id,GfxRect r){
  if(v21_sem_alvo||vod_sidebar||v21_cw_menu.ativo)return;
  ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
  reg_focus(id,r.x,r.y,r.w,r.h);
}
static void v21_acao(int id,const char *icone,const char *t,float x,float y,unsigned ci,unsigned ct){
  float f=v21_cf(id),v=gv_ff_tinta(f);
  GfxRect r={x,y,v21_acao_w(t,16,f),40};
  GfxTransforma pose=v21_ini(&v21_capsula_foco,id,v21_foc(id),r,MOVF_BOTAO,f,0);
  v21_foco_papel(r,f);
  ci=gd_mistura(ci,V21_C_TINTA,v);ct=gd_mistura(ct,V21_C_TINTA,v);
  gd_icone(icone,x+14,y+12,16,ci);
  v21_tx(19,f>.5f?NV_TXT_TITLE_WEIGHT:500,t,ct,x+14+16+7,y+(40-v21_caixa(19))*.5f,300);
  gfx_transforma_por(pose);
  v21_alvo(id,r);
}
/* Aba ativa 600 no catalogo (V-01) e 700 na pagina de serie (V-06). */
static int v21_opcao_peso(int on){return !on?500:v21_e_ficha(screen)?NV_TXT_TITLE_WEIGHT:600;}
static float v21_opcao_w(const char *t,float on){return 14+15+7+v21_larg_f(19,500,v21_opcao_peso(1),t,on)+14;}
/* `on` 0..1: o tipo ativo acende no proprio segmento, como o foco. */
static void v21_opcao(int id,const char *icone,const char *t,float on,float x,float y){
  float f=v21_cf(id),v=gv_ff_tinta(f);
  GfxRect r={x,y,v21_opcao_w(t,on),34};
  /* 3 px de folga no trilho: o segmento cresce ate a borda dele, nunca alem. */
  GfxTransforma pose=v21_ini(&v21_capsula_foco,id,v21_foc(id),r,fminf(MOVF_BOTAO,1+6.0f/fmaxf(r.w,1)),f,0);
  if(on>0&&f<1)v21_cor(r,17,ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,on);
  v21_foco_papel(r,f);
  unsigned ci=gd_mistura(gd_mistura(NV_C_GLASS_FG_55,NV_C_TEXT_PRIMARY,on),V21_C_TINTA,v);
  unsigned ct=gd_mistura(gd_mistura(NV_C_GLASS_FG_62,NV_C_TEXT_PRIMARY,on),V21_C_TINTA,v);
  gd_icone(icone,x+14,y+9.5f,15,ci);
  v21_tx(19,f>.5f?NV_TXT_TITLE_WEIGHT:v21_opcao_peso(on>.5f),t,ct,x+14+15+7,y+(34-v21_caixa(19))*.5f,300);
  gfx_transforma_por(pose);
  v21_alvo(id,(GfxRect){r.x,y-3,r.w,40});
}
static void v21_capsula_cheia(void){
  int vidro=ajustes_vidro(),series=!strcmp(screen,"vod-series")||!strcmp(screen,"vod-serie-temporadas");
  int fontes=!rules.kids;   /* Kids (nota 3): sem «Fontes» */
  const char *tf=i18n("Filmes"),*ts=i18n("Séries"),*tb=i18n("Buscar"),*tc=i18n("Categorias"),*tfo=i18n("Fontes");
  float of=v21_ff_de(&v21_capsula_tipo,0,!series),os=v21_ff_de(&v21_capsula_tipo,1,series);
  float wf=v21_opcao_w(tf,of),ws=v21_opcao_w(ts,os),seg=3+wf+2+ws+3;
  float wb=v21_acao_w(tb,16,v21_cf(V21_ID_BUSCAR)),wc=v21_acao_w(tc,16,v21_cf(V21_ID_CATEGORIAS)),wfo=v21_acao_w(tfo,16,v21_cf(V21_ID_FONTES));
  float w=6+seg+6+1+6+wb+6+wc+(fontes?6+1+6+wfo:0)+6;
  GfxRect r={NV_TELA_W-V21_M-w,V21_HORIZ_Y,w,V21_HORIZ_H};
  float raio=V21_HORIZ_H*.5f;
  gfx_sombra_caixa(r,raio,0,10,28,NV_C_FLOW00_SHADOW);
  gd_material(r,raio,GFX_VIDRO_DENS_MODAL,1);
  float x=r.x+6,y=r.y+(r.h-40.0f)*.5f;
  v21_cor((GfxRect){x,y,seg,40},20,vidro?NV_C_GLASS_SEG:NV_C_SOLID_SEG,1);
  v21_opcao(V21_ID_FILMES,"aj_film",tf,of,x+3,y+3);
  v21_opcao(V21_ID_SERIES,"aj_tv",ts,os,x+3+wf+2,y+3);
  x+=seg+6;v21_cor((GfxRect){x,y+10,1,20},0,NV_C_GLASS_DIVIDER,1);x+=1+6;
  v21_acao(V21_ID_BUSCAR,"aj_search",tb,x,y,NV_C_GLASS_FG_66,NV_C_GLASS_FG_88);x+=wb+6;
  v21_acao(V21_ID_CATEGORIAS,"aj_layout-list",tc,x,y,NV_C_GLASS_FG_66,NV_C_GLASS_FG_88);x+=wc+6;
  if(!fontes)return;
  v21_cor((GfxRect){x,y+10,1,20},0,NV_C_GLASS_DIVIDER,1);x+=1+6;
  v21_acao(V21_ID_FONTES,"aj_sliders-horizontal",tfo,x,y,NV_C_GLASS_FG_55,NV_C_GLASS_FG_66);
}
/* Capsula recolhida com o palco aberto (n1yd3): escopo ativo e Fontes. */
static void v21_capsula_recolhida(const VodRow *row){
  char esc[200];
  int fontes=!rules.kids;
  snprintf(esc,sizeof esc,"%s" V21_SEP "%s",i18n(row->kind==G5_SERIES?"Séries":"Filmes"),
           rules.kids?i18n("Perfil Kids"):catalog_group[0]?vod_category(catalog_group):i18n("Todas as categorias"));
  const char *tfo=i18n("Fontes");
  float we=v21_larg(18,500,esc),wfo=15+6+v21_larg(19,500,tfo);
  float w=16+we+(fontes?10+1+10+wfo:0)+16;
  GfxRect r={NV_TELA_W-V21_M-w,V21_HORIZ_Y+(V21_HORIZ_H-44)*.5f,w,44};
  gd_material(r,22,GFX_VIDRO_DENS_MODAL,1);
  float x=r.x+16,cy=r.y+22;
  v21_tx(18,500,esc,NV_C_GLASS_FG_66,x,cy-v21_caixa(18)*.5f,we+4);x+=we+10;
  if(!fontes)return;
  v21_cor((GfxRect){x,cy-8,1,16},0,NV_C_GLASS_DIVIDER,1);x+=1+10;
  gd_icone("aj_sliders-horizontal",x,cy-7.5f,15,NV_C_GLASS_FG_66);
  v21_tx(19,500,tfo,NV_C_GLASS_FG_88,x+15+6,cy-v21_caixa(19)*.5f,wfo);
  if(vod_sidebar&&!v21_sem_alvo&&!v21_cw_menu.ativo)
    ponteiro_alvo(x-6,r.y,wfo+12,r.h,point_focus,point_activate,V21_ID_FONTES,0);
}
/* VM4: a capsula cheia cede a recolhida no mesmo progresso da lateral. */
static void v21_capsula(const VodRow *row){
  float og=gfx_opacidade_grupo;
  if(gv_side<.998f){gfx_opacidade_grupo=og*(1-gv_side);v21_capsula_cheia();}
  if(gv_side>.002f){gfx_opacidade_grupo=og*gv_side;v21_capsula_recolhida(row);}
  gfx_opacidade_grupo=og;
}
/* --- Continuar assistindo (V-10 tJ3Bl / V-10S vPYjk; V-10b R2eFub) -------- */
/* A 1a fileira do VOD sai do progresso local do perfil ativo, mais recente
 * primeiro, pelos limites do Continuar da Home (duracao >= 60 s, entre o piso
 * ajustes_cw_minimo e ajustes_cw_concluido, fora do que a pessoa tirou ou
 * escondeu). Cada titulo entra uma vez (o registro mais recente decide, mesmo
 * quando ja terminou). O cartao le o tempo por prog_por_chave a cada quadro. */
static ProgRegistro v21_regs[PROG_MAX];
static void v21_chave_conteudo(const G5Item *it,char *dst,size_t cap);
static char v21_cw_chave[V21_CW_MAX][48];   /* progress_key do registro de cada cartao */
/* A chave com que o player grava este titulo (g5ui_play_item). */
static void v21_chave_progresso(const G5Item *it,char *dst,size_t cap){
  if(it->source[0]=='a'&&!it->url[0])snprintf(dst,cap,"%s",it->id);else v21_chave_conteudo(it,dst,cap);
}
/* contentId do ref sem decodificar o item (o catalogo Xtream preguicoso). */
static int v21_ref_cid(int ref,char *cid,size_t cap){
  const VodRef *r=&vod_data.refs[ref];char k[160];
  if(r->item>=0){if(r->item>=count)return 0;v21_chave_progresso(&inventory[r->item],k,sizeof k);}
  else{
    int serie=vod_data.rows[r->row].kind==G5_SERIES;char id[80]="";const char *campo=serie?"series_id":"stream_id";
    js_texto(r->json,r->end,campo,id,sizeof id);
    if(!id[0]&&js_num(r->json,r->end,campo,-1)>=0)snprintf(id,sizeof id,"%.0f",js_num(r->json,r->end,campo,-1));
    if(!id[0])return 0;
    snprintf(k,sizeof k,"g5-xtream:%s",id);
  }
  prog_content_id(cid,(unsigned)cap,k,NULL,NULL);return cid[0]!=0;
}
/* Filme e serie com o mesmo id Xtream ("g5-xtream:77") tem o mesmo contentId:
 * o tipo do registro decide (sem tipo = registro antigo, casa com os dois). */
static int v21_ref_serie(int ref){
  const VodRef *r=&vod_data.refs[ref];
  if(r->item>=0&&r->item<count)return inventory[r->item].kind==G5_SERIES||inventory[r->item].kind==G5_EPISODE;
  return vod_data.rows[r->row].kind==G5_SERIES;
}
static int v21_tipo_casa(const char *tipo,int serie){
  if(!strcmp(tipo,"movie"))return !serie;
  if(!strcmp(tipo,"series")||!strcmp(tipo,"show"))return serie;
  return 1;
}
/* "show" (Trakt) e "series" sao o mesmo tipo: o dedupe do Continuar usa a base. */
static const char *v21_tipo_base(const char *tipo){return !strcmp(tipo,"show")?"series":tipo;}
static int v21_cw_valido(const ProgRegistro *r){
  return r->durSeg>=60&&prog_inicio_continuar(r,ajustes_cw_minimo())&&r->posSeg*100.0<r->durSeg*ajustes_cw_concluido()&&
         !prog_removido_vence(r->contentId,r->lastWatchedMs)&&!prog_oculto_vence(r->contentId,r->lastWatchedMs);
}
static int v21_cw_montar(int *out,int cap){
  /* Candidatos (registros validos, um por titulo) e UMA passada pelo
   * catalogo: o Xtream preguicoso pode ter dezenas de milhares de refs. */
  enum{NCAND=V21_CW_MAX*2,NVISTOS=64};
  int n=prog_ler(v21_regs,PROG_MAX),cand[NCAND],achado[NCAND],nc=0,nv=0,k=0;char vistos[NVISTOS][48],vistos_tipo[NVISTOS][8];
  for(int i=0;i<n&&nc<NCAND&&nv<NVISTOS;i++){
    const ProgRegistro *r=&v21_regs[i];int visto=0;
    for(int j=0;j<nv;j++)visto|=!strcmp(vistos[j],r->contentId)&&!strcmp(vistos_tipo[j],v21_tipo_base(r->tipo));
    if(visto)continue;
    snprintf(vistos[nv],sizeof vistos[0],"%s",r->contentId);snprintf(vistos_tipo[nv++],sizeof vistos_tipo[0],"%s",v21_tipo_base(r->tipo));
    if(v21_cw_valido(r)){cand[nc]=i;achado[nc++]=-1;}
  }
  for(int ref=0;nc&&ref<vod_data.count;ref++){
    char cid[64];if(!v21_ref_cid(ref,cid,sizeof cid))continue;
    int serie=v21_ref_serie(ref);
    for(int c=0;c<nc;c++){
      if(achado[c]!=-1||strcmp(cid,v21_regs[cand[c]].contentId)||!v21_tipo_casa(v21_regs[cand[c]].tipo,serie))continue;
      const VodRef *vr=&vod_data.refs[ref];G5Item *it;
      const char *grupo=vod_data.rows[vr->row].name;
      if((vr->json?!ltv_fonte_ligada("xt"):!item_source_on(&inventory[vr->item]))||!group_allowed(grupo)||(rules.hide_adult&&adult_group(grupo))||
         !(it=vod_item(ref))||restricted(it))achado[c]=-2;   /* bloqueado ou de grupo desligado nao vaza no Continuar */
      else achado[c]=ref;
      break;
    }
  }
  for(int c=0;c<nc&&k<cap;c++)if(achado[c]>=0){snprintf(v21_cw_chave[k],sizeof v21_cw_chave[0],"%s",v21_regs[cand[c]].chave);out[k++]=achado[c];}
  return k;
}
/* Muda quando o progresso muda (lido no maximo 1x por segundo). */
static unsigned long long v21_cw_assinatura(void){
  static Uint32 ultimo;static unsigned long long a;static int lido;
  Uint32 t=SDL_GetTicks();if(lido&&t-ultimo<1000u)return a;lido=1;ultimo=t;
  int n=prog_ler(v21_regs,PROG_MAX);a=(unsigned long long)n;
  for(int i=0;i<n;i++)a=a*1099511628211ull^(unsigned long long)v21_regs[i].lastWatchedMs^(unsigned long long)(v21_regs[i].posSeg*10);
  return a;
}
static int v21_cw(const VodRow *row){return row&&!strcmp(row->id,V21_CW_ID);}
/* OK num cartao do Continuar assistindo (V-10) retoma, nao abre a ficha:
 * filme toca do ponto salvo; serie entra na temporada salva e toca o
 * episodio do registro quando a lista chega (v21_cw_serie_tocar). */
static int v21_cw_t,v21_cw_e;
static const char *v21_fileira_nome(const VodRow *row){return v21_cw(row)?i18n("Continuar assistindo"):vod_category(row->name);}
/* «faltam 1h 26 min» / «faltam 18 min» (V-10: sempre faltam). */
static void v21_faltam(const ProgRegistro *r,char *s,size_t n){
  int min=(int)ceil((r->durSeg-r->posSeg)/60.0);if(min<1)min=1;
  if(min>=60&&min%60)snprintf(s,n,i18n("faltam %dh %d min"),min/60,min%60);
  else if(min>=60)snprintf(s,n,i18n("faltam %dh"),min/60);
  else snprintf(s,n,i18n("faltam %d min"),min);
}
#define V21_CW_W 419.0f            /* vCE9X repouso; foco tynC1 453 x 255 (1,08, ancorado no topo) */
#define V21_CW_H 236.0f
#define V21_CW_DW 34.0f
#define V21_CW_DH 19.0f
#define V21_CW_VAO 34.0f
#define V21_CW_DY 20.0f            /* Fp9f4: padding 4 + S4xlS padding-top 16 */
#define V21_CW_VISIVEIS 3
static unsigned v21k_acento(float a);
static void v21_cw_cartao(int p,float x,float topo,float f){
  int id=VOD_ITEM+p,focado=focus==id&&nav<0&&!vod_sidebar&&!sem_foco&&!v21_cw_menu.ativo;
  GfxRect r={x,topo+V21_CW_DY,V21_CW_W+V21_CW_DW*f,V21_CW_H+V21_CW_DH*f};
  G5Item *it=vod_item(vod_order[p]);if(!it)return;
  /* A caixa e o texto crescem com a luz; o que passa do ponto e so um respiro por cima. */
  GfxTransforma pose=v21_ini(vod_forma,id,focado,r,1,f,0);
  {float sobra=(V21_CW_W+V21_CW_DW*v21_forma_de(id))/r.w;
   if(sobra!=1)gfx_transformar_sobre(r.x+r.w*.5f,r.y+r.h*.5f,sobra,0,0);}
  int locked=restricted(it);
  ProgRegistro reg;int tem=!locked&&p<V21_CW_MAX&&prog_por_chave(v21_cw_chave[p],&reg)&&isfinite(reg.posSeg)&&isfinite(reg.durSeg)&&reg.durSeg>=60.0&&reg.posSeg>=0.0;
  if(f>.002f)gfx_sombra_caixa(r,NV_R_CARD,0,20*f,48*f,v21_alfa(NV_C_FLOW00_SHADOW,.722f*f));
  const char *arte=locked?"":(it->backdrop[0]?it->backdrop:it->poster);
  GLuint tex=arte[0]?tex_obter_larg(arte,480):0;
  if(tex)gfx_arte_cover(r,tex,tex_aspecto(arte),NV_R_CARD,0,1);
  else{
    v21_cor(r,NV_R_CARD,NV_C_GLASS_SOLID,1);
    gd_icone(locked?"aj_lock":"aj_image-off",r.x+(r.w-32)*.5f,r.y+r.h*(53.5f/V21_CW_H),32,NV_C_GLASS_FG_45);
  }
  {const float pp[3]={0,.34f,1};const unsigned c[3]={NV_C_FLOW00_VIGNETTE_OPEN,NV_C_FLOW00_VIGNETTE_OPEN,NV_C_FLOW00_TITLE_SCRIM};
   gfx_degrade(r,NV_R_CARD,0,3,pp,c);}
  if(focado)foco_visto=1;
  float tx=r.x+18,tw=r.w-36;
  if(tem){
    char s[64];v21_faltam(&reg,s,sizeof s);
    /* Selo 150 x 32 (16/600) no repouso; no foco 180 x 40 (18/600), quase opaco. */
    float bw=150+30*f,bh=32+8*f;
    GfxRect b={r.x+r.w-18-bw,r.y+18,bw,bh};
    if(f<.998f)v21_cor(b,NV_R_FLOW00_CW_BADGE,NV_C_FLOW00_MEDIA_LABEL_SCRIM,1-f);
    if(f>.002f)v21_cor(b,NV_R_BADGE,V21_C_TINTA,.95f*f);
    float corpo=NV_TXT_CAPTION_STRONG_SIZE+(18-NV_TXT_CAPTION_STRONG_SIZE)*f,sw=v21_larg(NV_TXT_CAPTION_STRONG_SIZE,NV_TXT_CAPTION_STRONG_WEIGHT,s)*corpo/NV_TXT_CAPTION_STRONG_SIZE;
    v21_tx_cresce(NV_TXT_CAPTION_STRONG_SIZE,NV_TXT_CAPTION_STRONG_WEIGHT,18,NV_TXT_CAPTION_STRONG_WEIGHT,f,s,NV_C_GLASS_FG,b.x+fmaxf(8,(b.w-sw)*.5f),b.y+(b.h-corpo*1.21f)*.5f,b.w-16);
  }
  char nome[160];const char *t=locked?i18n("Bloqueado"):guia_nome_limpo(it->name,nome,sizeof nome);
  int tem_ep=tem&&reg.temporada>=0&&reg.episodio>0;
  char sub[112]="";
  if(tem_ep){
    char a[48],b[48];snprintf(a,sizeof a,i18n("Temporada %d"),reg.temporada);snprintf(b,sizeof b,i18n("Episódio %d"),reg.episodio);
    snprintf(sub,sizeof sub,"%s" "\xc2\xa0" "·" "\xc2\xa0" "%s",a,b);
  }
  {
    /* V-10 (tJ3Bl): cartao de retomada focado destaca titulo em pilula clara;
     * o texto vai do repouso para dentro dela com o mesmo foco. */
    float ph=tem_ep?58.0f:43.0f,v=gv_ff_tinta(f),ax=tx+14*f,aw=tw-28*(f>.5f?1:0);
    GfxRect pil={tx,r.y+r.h-33.0f-ph,tw,ph};
    if(f>.002f)v21_cor(pil,NV_R_COMPACT,V21_C_PAPEL,f);
    int pt=f>.5f?NV_TXT_TITLE_WEIGHT:NV_TXT_BODY_L_STRONG_WEIGHT;
    unsigned ct=gd_mistura(tex?NV_C_GLASS_FG:NV_C_GLASS_FG_88,NV_C_OSK_FOCUS_INK,v);
    if(tem_ep){
      v21_tx(NV_TXT_BODY_L_STRONG_SIZE,pt,t,ct,ax,anim_mistura(r.y+r.h-88,pil.y+7,f),aw);
      v21_tx(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,sub,gd_mistura(NV_C_GLASS_FG_88,v21_alfa(NV_C_OSK_FOCUS_INK,.72f),v),ax,anim_mistura(r.y+r.h-56,pil.y+7+v21_caixa(NV_TXT_BODY_L_STRONG_SIZE)+2,f),aw);
    }else v21_tx(NV_TXT_BODY_L_STRONG_SIZE,pt,t,ct,ax,anim_mistura(r.y+r.h-60,pil.y+(ph-v21_caixa(NV_TXT_BODY_L_STRONG_SIZE))*.5f,f),aw);
  }
  {int q=v21_aquecer(id);
   if(q==1){v21_tx_aquece(NV_TXT_BODY_L_STRONG_SIZE,NV_TXT_TITLE_WEIGHT,t,NV_C_OSK_FOCUS_INK,tw-28);v21_tx_aquece(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,sub,NV_C_OSK_FOCUS_INK,tw-28);}
   else if(q==2){v21_tx_aquece(NV_TXT_BODY_L_STRONG_SIZE,NV_TXT_BODY_L_STRONG_WEIGHT,t,tex?NV_C_GLASS_FG:NV_C_GLASS_FG_88,tw);v21_tx_aquece(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,sub,NV_C_GLASS_FG_88,tw);}}
  if(tem){
    float frac=(float)f05_sat(reg.posSeg/reg.durSeg);
    /* V-10: barra neutra 4 px a 18 das bordas e 14 do fundo, sem trilha. */
    GfxRect tr={r.x+18.0f,r.y+r.h-14.0f,r.w-36.0f,4.0f};
    if(frac>0.0f){float pw=fmaxf(4.0f,frac*tr.w);v21_cor((GfxRect){tr.x,tr.y,fminf(tr.w,pw),tr.h},NV_R_FLOW00_MICRO,NV_C_GLASS_FG,1);}
  }
  gfx_transforma_por(pose);
  if(v21_sem_alvo||vod_sidebar||v21_cw_menu.ativo)return;
  ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
  reg_focus(id,r.x,r.y,r.w,r.h);
}
/* V-10b (R2eFub): progresso no poster do filme — inset 10, h 7, r 4,
 * offsets y 301 (repouso) / 330 (foco) relativos ao topo do cartao, trilha
 * clara translucida com sombra 0/1/6 e preenchimento no acento clareado. */
#define V21_PB_INSET 10.0f
#define V21_PB_H 7.0f
#define V21_PB_R 4.0f
#define V21_PB_Y_REPOUSO 301.0f
#define V21_PB_Y_FOCO 330.0f
#define V21_PB_TRILHA v21_alfa(NV_C_TEXT_PRIMARY,.333f)
static void v21_poster_progresso(const G5Item *it,float x,float topo,float w,float f){
  if(it->kind!=G5_MOVIE||restricted(it))return;
  char k[160];ProgRegistro r;v21_chave_progresso(it,k,sizeof k);
  if(!prog_por_chave(k,&r)||!v21_cw_valido(&r)||!isfinite(r.posSeg)||!isfinite(r.durSeg)||r.durSeg<60.0||r.posSeg<=0.0)return;
  float frac=(float)f05_sat(r.posSeg/r.durSeg);
  GfxRect t={x+V21_PB_INSET,topo+V21_PB_Y_REPOUSO+(V21_PB_Y_FOCO-V21_PB_Y_REPOUSO)*f,w-2.0f*V21_PB_INSET,V21_PB_H};
  gfx_sombra_caixa(t,V21_PB_R,0,1,6,v21_alfa(NV_C_FLOW00_SHADOW,.851f));
  v21_cor(t,V21_PB_R,V21_PB_TRILHA,1);
  if(frac>0.0f){
    float fw=fminf(t.w,fmaxf(V21_PB_H,t.w*frac));
    v21_cor((GfxRect){t.x,t.y,fw,t.h},V21_PB_R,v21_acento_claro(),1);
  }
}
static int v21_total_tipo(int kind){
  int n=0;for(int r=0;r<vod_data.nrows;r++){
    VodRow *row=&vod_data.rows[r];if(!group_allowed(row->name)||(rules.hide_adult&&adult_group(row->name)))continue;
    if((row->kind==G5_SERIES)==(kind==G5_SERIES))n+=row->count;
  }return n;
}
/* Horizonte: nome 26/700, contagem 18/500 e escopo 18/500 (some com a
 * lateral aberta). Escopo NULL: o da categoria ativa ou o total do tipo;
 * vazio: sem escopo (V-12, V-13, V-15, V-17 e V-18). */
static void v21_horizonte_txt(const char *nome,const char *conta,const char *escopo,int kind,float a){
  float og0=gfx_opacidade_grupo;gfx_opacidade_grupo=og0*a;
  float cy=V21_HORIZ_Y+V21_HORIZ_H*.5f+v21_dock_dy,x=v21_x0;
  x+=v21_trk(26,700,nome,NV_C_TEXT_PRIMARY,x,cy-v21_caixa(26)*.5f,v21_caixa(26),-.3f,1)+12;
  if(conta&&conta[0])x+=v21_tx(18,500,conta,V21_C_FICHA,x,cy-v21_caixa(18)*.5f,300)+12;
  char t[160];
  if(escopo)snprintf(t,sizeof t,"·" "\xc2\xa0 " "%s",escopo);
  else if(catalog_group[0])snprintf(t,sizeof t,"·" "\xc2\xa0 " "%s",vod_category(catalog_group));
  else{char n[24];idioma_inteiro(ajustes_idioma(),v21_total_tipo(kind),n,sizeof n);char e[96];snprintf(e,sizeof e,i18n("Todas as categorias (%s)"),n);snprintf(t,sizeof t,"·" "\xc2\xa0 " "%s",e);}
  {float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*(1-gv_side);
   if(gv_side<.998f&&!(escopo&&!escopo[0]))v21_tx(18,500,t,V21_C_FICHA,x,cy-v21_caixa(18)*.5f,500);
   gfx_opacidade_grupo=og;}
  gfx_opacidade_grupo=og0;
  VodRow tmp;memset(&tmp,0,sizeof tmp);tmp.kind=kind;
  v21_capsula(&tmp);
}
static void v21_horizonte(const VodRow *row,float a){
  /* V-14 (CcjhF): preserva o genero limpo e indica «Atualizando…» no escopo
   * enquanto ha categoria em voo ou esqueleto; nao duplica o cabecalho. */
  int n=0,falta=0;for(int i=0;i<row->count;i++){if(vod_order[row->start+i]<0)falta=1;else n++;}
  if(strcmp(row->id,V21_CW_ID)&&atomic_load(&busy)&&operation==7&&!strcmp(vod_request_id,row->id))falta=1;
  char t[64]="";if(n)snprintf(t,sizeof t,i18n("%d títulos"),n);
  v21_horizonte_txt(v21_fileira_nome(row),t,falta?i18n("Atualizando…"):NULL,row->kind,a);
}

/* --- fileiras (i4zHKQ, Snz9K) -------------------------------------------- */
static float v21_foco_de(int id){for(int i=0;i<64;i++)if(vod_focus_ids[i]==id)return vod_focus[i];return 0;}
static float v21_foco_passo(int id,int focado){
  int slot=0;while(slot<64&&vod_focus_ids[slot]!=id)slot++;
  if(slot==64){if(!focado)return 0;slot=vod_focus_next++%64;vod_focus_ids[slot]=id;vod_focus[slot]=vod_forma[slot]=vod_forma_v[slot]=0;}
  if(v21_sem_alvo||gd_sem_ponteiro)return vod_focus[slot];
  float alvo=focado?1.0f:0.0f;
  vod_forma[slot]=v21_reduzido()?alvo:anim_foco_forma(&vod_forma_v[slot],vod_forma[slot],focado,gv_dt);
  vod_focus[slot]=v21_reduzido()?alvo:vod_focus[slot]+(alvo-vod_focus[slot])*(float)f05_vm1_foco((double)gv_dt*1000.0);
  return vod_focus[slot];
}
/* O tamanho da arte (pode passar um pouco de 1); os vizinhos andam com a luz. */
static float v21_forma_de(int id){for(int i=0;i<64;i++)if(vod_focus_ids[i]==id)return vod_forma[i];return 0;}
static void v21_esq_cor(GfxRect r,float raio,float a);
static void v21_cartao(int p,float x,float topo,float f,int ativa){
  int id=VOD_ITEM+p,focado=focus==id&&nav<0&&!vod_sidebar&&!sem_foco&&!v21_cw_menu.ativo;
  float w=V21_CARTAO_W+V21_FOCO_DW*f,fo=v21_forma_de(id),pw=V21_CARTAO_W+V21_FOCO_DW*fo,h=V21_CARTAO_H+V21_FOCO_DH*fo;
  GfxRect poster={x+(w-pw)*.5f,topo+(V21_MOLDURA_H-h)*.5f,pw,h};
  GfxTransforma pose=v21_ini(vod_forma,id,focado,poster,1,f,0);
  if(vod_order[p]<0){
    /* VM10: a categoria ainda nao chegou; o cartao e o esqueleto pulsando. */
    v21_esq_cor(poster,NV_R_CARD,1);gfx_transforma_por(pose);
    if(!vod_sidebar&&!v21_sem_alvo&&!v21_cw_menu.ativo)reg_focus(id,x,topo,w,V21_MOLDURA_H+46);
    return;
  }
  G5Item *it=vod_item(vod_order[p]);if(!it){gfx_transforma_por(pose);return;}
  int locked=restricted(it);
  /* VM1: na fileira ativa a sombra vai de 0/8/20 (33%) a 0/20/48 (72%) com o
   * foco (KxNf8); sem anel padrao. */
  if(ativa)gfx_sombra_caixa(poster,NV_R_CARD,0,8+12*f,20+28*f,v21_alfa(NV_C_FLOW00_SHADOW,.333f+.389f*f));
  GLuint tex=!locked&&it->poster[0]?tex_obter_larg(it->poster,240):0;
  if(tex)gfx_arte_cover(poster,tex,tex_aspecto(it->poster),NV_R_CARD,0,1);
  else if(locked){
    /* Poster bloqueado (q0eVP9): solid-info com luz de cima, anel 84 com o
     * disco do cadeado (60) e «PEDE PIN»; a arte do titulo nao aparece. */
    v21_cor(poster,NV_R_CARD,NV_C_SOLID_INFO,1);
    {const float p2[2]={0,1};const unsigned c2[2]={v21_alfa(NV_C_TEXT_PRIMARY,.051f),v21_alfa(NV_C_FLOW00_SHADOW,.2f)};
     gfx_degrade(poster,NV_R_CARD,0,2,p2,c2);}
    const char *pin=i18n("PEDE PIN");
    float bloco=84+16+v21_caixa(12),cx=poster.x+poster.w*.5f,by=poster.y+(poster.h-bloco)*.5f;
    GfxRect anel={cx-42,by,84,84},disco={cx-30,by+12,60,60};
    v21_cor(anel,42,v21_alfa(NV_C_TEXT_PRIMARY,.031f),1);
    v21_cor(disco,30,ajustes_vidro()?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
    gd_icone("aj_lock",cx-12,by+30,24,NV_C_TEXT_PRIMARY);
    float lp=v21_trk(12,700,pin,NV_C_GLASS_FG_62,0,0,0,1.8f,0);
    v21_trk(12,700,pin,NV_C_GLASS_FG_62,cx-lp*.5f,by+84+16,v21_caixa(12),1.8f,1);
  }else{
    v21_cor(poster,NV_R_CARD,ajustes_vidro()?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
    gd_icone(it->kind==G5_SERIES?"aj_tv":"aj_film",poster.x+poster.w*.5f-24,poster.y+poster.h*.5f-24,48,NV_C_GLASS_FG_45);
  }
  /* V-01 (KxNf8): sem gfx_anel nem contorno decorativo; o foco e escala, elevacao e papel (a borda de foco saiu dos Ajustes na 2.1). */
  if(!locked)v21_poster_progresso(it,poster.x,topo,poster.w,f);
  if(focado)foco_visto=1;
  char nome[160];const char *t=locked?i18n("Bloqueado"):guia_nome_limpo(it->name,nome,sizeof nome);
  /* V-01 (KxNf8): repouso 19/500; foco em superficie clara h40 r12 a 6 px da
   * arte com legenda escura 20/700 centralizada. */
  if(f>.002f){
    GfxRect pil={x,topo+V21_MOLDURA_H+6.0f,w,40.0f};
    v21_cor(pil,NV_R_COMPACT,V21_C_PAPEL,f);
  }
  {
    /* Um nome so: escurece e vai para o centro da superficie com o mesmo f.
     * Largura fixa em cada peso: a reticencia nao muda enquanto o cartao cresce. */
    int pe=f>.5f?NV_TXT_TITLE_WEIGHT:500,co=f>.5f?20:19;
    float corpo=19+f,k=corpo/(float)co;
    TxtLinha l=txt_linha_corta_bruta(txt_papel_vod(co,pe),t,255,255,255,255,f>.5f?V21_CARTAO_W+V21_FOCO_DW-16.0f:V21_CARTAO_W);
    unsigned ct=gd_mistura(V21_C_ROTULO,V21_C_TINTA,gv_ff_tinta(f));
    float lw=(float)l.w*k,lh=(float)l.h*k,ly=topo+V21_MOLDURA_H+anim_mistura(11.0f+(v21_caixa(19)-lh)*.5f,6.0f+(40.0f-lh)*.5f,f);
    float lx=x+(w-lw)*.5f*f;
    if(k==1)txt_desenhar_tom(l,lx,ly,GFX_TOK_RGB(ct),GFX_TOK_A(ct));
    else txt_desenhar_rect(l,(GfxRect){lx,ly,lw,lh},GFX_TOK_RGB(ct),GFX_TOK_A(ct));
  }
  gfx_transforma_por(pose);
  {int q=v21_aquecer(id);
   if(q==1)v21_tx_aquece(20,NV_TXT_TITLE_WEIGHT,t,V21_C_TINTA,V21_CARTAO_W+V21_FOCO_DW-16.0f);
   else if(q==2)v21_tx_aquece(19,500,t,V21_C_ROTULO,V21_CARTAO_W);}
  if(v21_sem_alvo||vod_sidebar||v21_cw_menu.ativo)return;
  ponteiro_alvo(x,topo,w,V21_MOLDURA_H+46.0f,point_focus,point_activate,id,0);
  reg_focus(id,x,topo,w,V21_MOLDURA_H+46.0f);
}
static void v21_fileiras(int ativa,int position){
  int animar=!v21_sem_alvo&&!gd_sem_ponteiro&&!vod_sidebar;
  float alvo=ativa*V21_FILA_PASSO;
  if(animar){
    vod_scroll=v21_reduzido()?alvo:gd_rolar(&vod_scroll_v,vod_scroll/V21_FILA_PASSO,alvo/V21_FILA_PASSO)*V21_FILA_PASSO;
    if(v21_reduzido())vod_scroll_v=0;
  }
  float clip_x=(vod_sidebar||gv_side>.002f)?(48.0f+376.0f*gv_side):0.0f;
  GfxRecorteAnt clip=gfx_recorte_dentro(clip_x,V21_RECORTE_Y,NV_TELA_W-clip_x,NV_TELA_H-V21_RECORTE_Y);
  for(int r=0;r<vod_rows;r++){
    VodRow *row=&vod_layout[r];
    float topo=V21_FILA_Y+r*V21_FILA_PASSO-vod_scroll+v21_dock_dy;
    if(topo>NV_TELA_H||topo+V21_MOLDURA_H+60<V21_RECORTE_Y)continue;
    /* Cabecalho das fileiras de baixo (PTRcv); a ativa usa o horizonte. Some
     * enquanto a fileira sobe para o lugar da ativa. */
    float ha=fminf(1,fmaxf(0,(topo-V21_FILA_Y)/V21_FILA_PASSO));
    if(ha>.002f){
      float hy=topo-27,og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*ha;
      float hx=v21_x0+v21_tx(22,700,v21_fileira_nome(row),NV_C_GLASS_FG_88,v21_x0,hy,900)+12;
      char t[64];snprintf(t,sizeof t,i18n("%d títulos"),row->count);
      v21_tx(18,500,t,NV_C_GLASS_FG_45,hx,hy+(v21_caixa(22)-v21_caixa(18))*.5f,300);
      gfx_opacidade_grupo=og;
    }
    int col=r==ativa?position-row->start:0;
    int cw=v21_cw(row);
    float alvo_x=r==ativa?(cw?fmaxf(0,(float)(col-V21_CW_VISIVEIS)*(V21_CW_W+V21_CW_VAO)):fmaxf(0,(float)(col-V21_VISIVEIS)*V21_PASSO)):row->scroll;
    if(r==ativa&&animar){float p=cw?V21_CW_W+V21_CW_VAO:V21_PASSO;row->scroll=v21_reduzido()?alvo_x:gd_rolar(&row->velocity,row->scroll/p,alvo_x/p)*p;if(v21_reduzido())row->velocity=0;}
    float x=v21_x0-row->scroll;
    for(int c=0;c<row->count;c++){
      int p=row->start+c,id=VOD_ITEM+p;
      int focado=focus==id&&nav<0&&!vod_sidebar&&!sem_foco&&!v21_cw_menu.ativo;
      if(cw){
        float f=x>NV_TELA_W||x+V21_CW_W+V21_CW_DW<0?v21_foco_de(id):v21_foco_passo(id,focado);
        float w=V21_CW_W+V21_CW_DW*f;
        if(x>NV_TELA_W)break;
        if(x+w>=0)v21_cw_cartao(p,x,topo,f);
        x+=w+V21_CW_VAO;continue;
      }
      float f=x>NV_TELA_W||x+V21_FOCO_DW+V21_CARTAO_W<0?v21_foco_de(id):v21_foco_passo(id,focado);
      float w=V21_CARTAO_W+V21_FOCO_DW*f;
      if(x>NV_TELA_W)break;
      if(x+w>=0)v21_cartao(p,x,topo,f,r==ativa);
      x+=w+V21_VAO;
    }
  }
  gfx_recorte_voltar(clip);
  /* Vinhetas: sangria suave a direita (j80S6x) e convite a rolagem (gDfVP). */
  {const float p[2]={0,1};const unsigned c[2]={v21_alfa(NV_C_BG_NEUTRAL,0),v21_alfa(NV_C_BG_NEUTRAL,.918f)};
   gfx_degrade((GfxRect){1756,520,164,560},0,1,2,p,c);}
}

/* --- lateral de categorias (DgpOG / e1x0M9; V-03, V-11, V-11S) ------------ */
/* VM4: abre na mola de chegar e fecha na de sair (docs/ui-direto/MOVIMENTO.md);
 * a lateral vai de x -312 / alfa 0 a x 48 e o palco de x 64 a 436 no mesmo
 * progresso. Inversao parte da posicao atual sem salto. Reduzido: geometria no
 * quadro e fade de 120 ms (F05_DUR_REDUZIDO_MS). */
static void v21_lado_passo(float dt){
  int abre=vod_sidebar||gv_side_open;
  if(v21_reduzido()){
    gv_side_t=gv_side=abre?1.0f:0.0f;gv_side_v=0;
    float passo=dt*1000.0f/V21_LADO_REDUZ_MS;
    v21_lado_a=abre?fminf(1.0f,v21_lado_a+passo):fmaxf(0.0f,v21_lado_a-passo);
  }else{
    gv_side=plrChegaSai(&gv_side_v,gv_side,abre,dt);
    gv_side_t=gv_side;v21_lado_a=gv_side;
  }
  v21_x0=V21_M+(V21_PALCO_X-V21_M)*gv_side;
}
static float v21_lado_x(void){return v21_reduzido()?V21_LADO_X:V21_LADO_FORA+(V21_LADO_X-V21_LADO_FORA)*gv_side;}
/* Grupos visiveis na lateral (ate 4): respeita group_allowed e hide_adult/Kids. */
static int v21_lado_grupos(int *out,int cap){
  int n=0;
  for(int g=0;g<group_count&&n<cap;g++){
    if(!group_allowed(groups[g]))continue;
    if((rules.hide_adult||rules.kids)&&adult_group(groups[g]))continue;
    out[n++]=g;
  }
  return n;
}
/* Linha e1x0M9: 312 x 43, icone 24 a 20, rotulo Body L a 60; contagem em
 * Caption $glass-fg-88 e check 16 a direita. Zero hitbox durante saida (!vod_sidebar). */
static void v21_lado_linha(int id,const char *icone,const char *rot,const char *conta,int atual,float y){
  GfxRect r={v21_lado_x()+NV_SP_BLOCKS,y,V21_LADO_W-2*NV_SP_BLOCKS,43};
  int f=vod_sidebar&&focus==id&&!sem_foco&&!v21_sem_alvo&&!v21_cw_menu.ativo;
  float ff=v21_ff_de(gv_ff_dono(id),id,f);
  GfxTransforma pose=v21_ini(gv_ff_dono(id),id,f,r,1,ff,0);
  gv_linha_foco(r,NV_R_TILE,ff);
  gd_icone(icone,r.x+20,r.y+9.5f,24,NV_C_GLASS_FG);
  float pd=atual?8.0f:20.0f-12.0f*ff,dx=r.x+r.w-pd;
  if(atual){gd_icone("aj_check",dx-16,r.y+13.5f,16,NV_C_GLASS_FG);dx-=16+16;}
  if(conta&&conta[0]){float cw=v21_larg(16,500,conta);v21_tx(16,500,conta,NV_C_GLASS_FG_88,dx-cw,r.y+12,cw+4);dx-=cw+16;}
  v21_tx(22,500,rot,NV_C_GLASS_FG,r.x+60,r.y+8,dx-(r.x+60)+8);
  gfx_transforma_por(pose);
  if(vod_sidebar&&!v21_sem_alvo&&!v21_cw_menu.ativo){
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
    reg_focus(id,r.x,r.y,r.w,r.h);
  }
}
static void v21_lado(void){
  if(v21_lado_a<=.002f)return;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*v21_lado_a;
  float x=v21_lado_x();
  GfxRect p={x,V21_LADO_Y,V21_LADO_W,V21_LADO_H};
  gfx_sombra_caixa(p,NV_R_PANEL,0,16,36,NV_C_FLOW00_SHADOW);
  gd_material(p,NV_R_PANEL,GFX_VIDRO_DENS_MODAL,1);
  int series=!strcmp(screen,"vod-series");
  float lx=x+NV_SP_BLOCKS,y=V21_LADO_Y+NV_SP_BLOCKS;
  v21_grupo(i18n("Catálogo"),lx,y);y+=v21_caixa(16)+8;
  v21_lado_linha(800,"aj_film",i18n("Filmes"),NULL,!series,y);y+=51;
  v21_lado_linha(801,"aj_tv-minimal-play",i18n("Séries"),NULL,series,y);y+=51;
  v21_lado_linha(802,"aj_search",i18n("Buscar"),NULL,0,y);y+=43+8;
  v21_grupo(i18n("Categorias"),lx,y);y+=v21_caixa(16)+8;
  v21_lado_linha(805,"aj_folders",i18n("Todas as categorias"),NULL,!catalog_group[0],y);y+=51;
  char n[24];int gidx[4],ng=v21_lado_grupos(gidx,4);
  for(int i=0;i<ng;i++){
    int g=gidx[i],conta=0;
    for(int r=0;r<vod_data.nrows;r++)if(!strcmp(vod_data.rows[r].name,groups[g]))conta+=vod_data.rows[r].count;
    idioma_inteiro(ajustes_idioma(),conta,n,sizeof n);
    v21_lado_linha(820+g,"aj_folder",vod_category(groups[g]),n,!strcmp(catalog_group,groups[g]),y);y+=51;
  }
  /* Kids (nota 3, N7WE0R): sem «Adicionar fonte» e sem a nota adulta. */
  if(!rules.kids){
    float yf=V21_LADO_Y+V21_LADO_H-NV_SP_BLOCKS-43;
    v21_lado_linha(806,"aj_plus",i18n("Adicionar fonte"),NULL,0,yf);
    v21_grupo(i18n("Conteúdo adulto oculto por padrão."),lx,yf-8-v21_caixa(16));
  }
  gfx_opacidade_grupo=og;
}

/* --- pagina de serie (gEhQj V-06, xSDLc V-06S, zr0a4 V-07, sbApo V-08,
 * L1HqcW V-09; movimento VM7, VM8, VM9 e VM10) ------------------------------
 * O heroi da serie e a cena ficam; a dock troca as fileiras pela coluna de
 * temporadas e pela lista de episodios. O que sai e desenhado do retrato da
 * vista (V21Vista), que tambem serve o crossfade da lista (VM8, VM10). */
#define V21_COL_W 340.0f
#define V21_LISTA_DX (V21_COL_W+40.0f)
#define V21_LISTA_W 1120.0f
#define V21_ESTADO_W 1412.0f
#define V21_CORPO_Y 548.0f
#define V21_CORPO_FIM 1032.0f
#define V21_EP_H 159.0f
#define V21_EP_PASSO 167.0f
#define V21_EP_VIS 2             /* linhas inteiras na dock; a de baixo convida a rolar */
#define V21_EP_SNAP 5
#define V21_PIL_H 56.0f
#define V21_PIL_PASSO 68.0f
#define V21_VM7_SAI_MS 120.0f
#define V21_VM7_ENTRA_DE 80.0f
#define V21_VM7_ENTRA_MS 240.0f
#define V21_VM7_MS 320.0f
#define V21_VM7_REDUZ_MS 120.0f
#define V21_LISTA_CRUZA_MS 400.0f   /* a troca inteira: a lista velha sai em 80 ms, a nova entra na mola do texto */
#define V21_ESQUELETO_MS 200u

typedef struct{char num[16],nome[140],dur[96],poster[480];float prog,f;int visto,foco,idx;}V21Ep;
typedef struct{
  int estado;              /* 0 lista, 1 carregando, 2 falha, 3 temporada vazia */
  int temporada,n,primeira,nvis;float rolagem;
  V21Ep ep[V21_EP_SNAP];
}V21Lista;
typedef struct{
  int ok,npil,sel,pil[V21_TEMPORADAS];
  char horiz[96];
  V21Lista lista,ant;float cruza;
}V21Vista;
static V21Vista v21_vista;          /* a ultima vista desenhada ao vivo */
static int v21_serie_primeira;      /* a proxima carga escolhe a temporada pelo progresso */
static int v21_pil_topo;            /* 1a pilula de temporada na tela (coluna rolada) */
static int v21_temporada_lista;      /* a temporada da ultima lista que chegou (o horizonte fica nela enquanto outra carrega ou falha) */
static Uint32 v21_serie_pedido_ms;
static float v21_ep_rol,v21_ep_rol_v,v21_ep_alvo;
static int v21_ep_topo,v21_ep_ult;
static char v21_serie_origem[48];   /* a tela do catalogo de onde a serie abriu */
/* VM7: modo 1 abre a serie (catalogo sai), 0 volta ao catalogo; `dir` -1
 * reverte a transicao em curso do ponto onde esta. */
static int v21_vm7_modo=1,v21_vm7_dir=1;
static float v21_vm7_ms=V21_VM7_MS;

static void v21_chave_conteudo(const G5Item *it,char *dst,size_t cap){snprintf(dst,cap,"g5-%s:%s",it->source,it->id);}
static G5Item *v21_serie_item(void){
  if(episodes_mode&&series_catalog)return parent_series>=0&&parent_series<series_count?&series_catalog[parent_series]:NULL;
  return selected>=0&&selected<count?&inventory[selected]:NULL;
}
static int v21_e_catalogo(const char *s){
  return !strncmp(s,"vod-",4)&&strcmp(s,"vod-titulo")&&strcmp(s,"vod-serie-temporadas");
}
/* Paginas de titulo do VOD: a serie (V-06) e o filme, que usa a mesma pagina. */
static int v21_e_ficha(const char *s){return !strcmp(s,"vod-titulo")||!strcmp(s,"vod-serie-temporadas");}
/* Par catalogo <-> titulo: a VM7 manda e o fade generico da pagina nao entra. */
static int v21_vm7_par(const char *de,const char *para){
  return (v21_e_ficha(para)&&v21_e_catalogo(de))||(v21_e_ficha(de)&&v21_e_catalogo(para));
}
static float v21_vm7_dur(void){return v21_reduzido()?V21_VM7_REDUZ_MS:V21_VM7_MS;}
static int v21_vm7_ativa(void){return v21_vm7_dir>0?v21_vm7_ms<v21_vm7_dur():v21_vm7_ms>0;}
static void v21_vm7_iniciar(int modo){
  if(v21_vm7_ativa()&&v21_vm7_modo!=modo){v21_vm7_dir=-v21_vm7_dir;return;}   /* volta no meio: inverte */
  if(v21_vm7_ativa()&&v21_vm7_dir<0){v21_vm7_dir=1;return;}
  v21_vm7_modo=modo;v21_vm7_dir=1;v21_vm7_ms=0;
}
static void v21_vm7_passo(float dt){
  float d=v21_vm7_dur();
  v21_vm7_ms=fminf(d,fmaxf(0,v21_vm7_ms+(float)v21_vm7_dir*dt*1000.0f));
}
/* Alfa e y de quem sai e de quem entra no tempo atual da VM7 (f05_vm7_alfa). */
static void v21_vm7_curva(float *sai,float *entra,float *dy){
  double t=(double)v21_vm7_ms;
  if(v21_reduzido()){
    *entra=(float)f05_reduzido_alfa(t);
    *sai=1.0f-*entra;*dy=0;return;
  }
  *sai=1.0f-(float)f05_bez_y(f05_sat(t/V21_VM7_SAI_MS),0.4,0.0,1.0,1.0);
  double e=f05_vm7_alfa(t);
  *entra=(float)e;*dy=24.0f*(float)(1.0-e);
}
/* Alfa/y do conteudo da serie e das fileiras do catalogo neste quadro. */
static void v21_vm7_alfas(float *sa,float *sdy,float *ca,float *cdy){
  *sdy=*cdy=0;
  if(!v21_vm7_ativa()){*sa=v21_e_ficha(screen);*ca=1-*sa;return;}
  float sai,entra,dy;v21_vm7_curva(&sai,&entra,&dy);
  if(v21_vm7_modo){*sa=entra;*sdy=dy;*ca=sai;*cdy=0;}else{*ca=entra;*cdy=dy;*sa=sai;*sdy=0;}
}
/* Input na lista nova so com alfa >= 0,5 (VM7 inclusivo, f05_vm7_pronto: >= 104 ms). */
static int v21_vm7_segura_input(void){
  if(!v21_vm7_ativa()||!strcmp(screen,"vod-titulo"))return 0;   /* a linha do filme ja esta pronta ao abrir */
  double t=(double)v21_vm7_ms;
  int em_serie=!strcmp(screen,"vod-serie-temporadas");
  if(v21_reduzido()){
    double a=(v21_vm7_modo==em_serie)?f05_reduzido_alfa(t):(1.0-f05_reduzido_alfa(t));
    return a<0.5;
  }
  if(v21_vm7_modo==em_serie)return !f05_vm7_pronto(t);
  float sa,sdy,ca,cdy;v21_vm7_alfas(&sa,&sdy,&ca,&cdy);
  return (em_serie?sa:ca)<0.5f;
}

/* --- progresso (VM11) e foco de entrada ------------------------------------ */
static int v21_ep_num(int i){return inventory[i].episode>0?inventory[i].episode:i+1;}
static int v21_registro(const G5Item *s,int temporada,int ep,ProgRegistro *r){
  char id[128],k[96];v21_chave_conteudo(s,id,sizeof id);prog_chave(k,sizeof k,id,temporada,ep);
  return prog_por_chave(k,r)&&r->durSeg>1;
}
static int v21_concluido(const ProgRegistro *r){return r->posSeg*100.0>=r->durSeg*ajustes_cw_concluido();}
/* O registro mais recente desta serie (na temporada pedida, ou em qualquer
 * uma com temporada < 0). */
static const ProgRegistro *v21_ultimo(const G5Item *s,int temporada){
  char id[128],cid[64];v21_chave_conteudo(s,id,sizeof id);prog_content_id(cid,sizeof cid,id,NULL,NULL);
  int n=prog_ler(v21_regs,PROG_MAX);
  for(int i=0;i<n;i++)if(!strcmp(v21_regs[i].contentId,cid)&&v21_tipo_casa(v21_regs[i].tipo,1)&&(temporada<0||v21_regs[i].temporada==temporada))return &v21_regs[i];
  return NULL;
}
/* T0 (especiais) vale quando ha episodio: guiav5.c le a temporada 0. */
static int v21_temporada_recente(const G5Item *s){const ProgRegistro *r=v21_ultimo(s,-1);return r&&(r->temporada>0||(r->temporada==0&&r->episodio>0))?r->temporada:1;}
/* Proximo episodio a ver da temporada (Orbita v2, F02): o em andamento; o
 * seguinte ao terminado; temporada toda vista ou sem progresso, E1. */
static int v21_proximo(void){
  G5Item *s=v21_serie_item();if(!s||!count)return 0;
  const ProgRegistro *r=v21_ultimo(s,selected_season);if(!r)return 0;
  for(int i=0;i<count;i++)if(v21_ep_num(i)==r->episodio)return v21_concluido(r)?(i+1<count?i+1:0):i;
  return 0;
}
static void v21_ep_rolar(void){
  int i=focus-V21_ID_EP;if(i<0||i>=count)return;
  if(i<v21_ep_topo)v21_ep_topo=i;
  if(i>v21_ep_topo+V21_EP_VIS-1)v21_ep_topo=i-(V21_EP_VIS-1);
  /* Tecla presa: o foco fica no lado de onde a lista vem. */
  if(gd_segura(1)>0&&count>V21_EP_VIS)v21_ep_topo=i<count-V21_EP_VIS?i:count-V21_EP_VIS;
  if(v21_ep_topo<0)v21_ep_topo=0;
  v21_ep_alvo=v21_ep_topo*V21_EP_PASSO;v21_ep_ult=i;
  if(v21_reduzido()){v21_ep_rol=v21_ep_alvo;v21_ep_rol_v=0;}
}
static int v21_pil_de(int temporada){for(int k=0;k<v21_nseasons;k++)if(v21_seasons[k]==temporada)return k;return 0;}
/* Lista nova (entrada ou troca de temporada): a rolagem volta a 0 no quadro
 * em que ela entra e o foco vai ao proximo episodio, se estava na coluna. */
static void v21_serie_foco_inicial(void){
  v21_ep_topo=0;v21_ep_rol=v21_ep_alvo=v21_ep_rol_v=0;v21_ep_ult=v21_proximo();
  int na_coluna=focus>=V21_ID_TEMPORADA&&focus<V21_ID_TEMPORADA+V21_TEMPORADAS;
  if(nav<0&&(na_coluna||focus<100||focus==V21_ID_DE_NOVO)&&count){
    focus=V21_ID_EP+v21_ep_ult;v21_ep_rolar();v21_ep_rol=v21_ep_alvo;v21_ep_rol_v=0;
  }else if(nav<0&&!count&&!na_coluna)focus=V21_ID_TEMPORADA+v21_pil_de(selected_season);
}
/* Carrega temporada (VM8/Caso 07): incrementa v21_serie_ger, atualiza
 * selected_season e zera a rolagem no mesmo quadro. Se ja houver worker em
 * voo, cancela a resposta tardia e enfileira a temporada mais nova. */
static void v21_serie_carregar(int season){
  v21_serie_ger++;
  selected_season=season;
  v21_ep_topo=0;v21_ep_rol=v21_ep_alvo=v21_ep_rol_v=0;v21_ep_ult=0;
  v21_serie_pedido_ms=SDL_GetTicks();
  if(atomic_load(&busy)){
    worker_cancel=1;
    v21_serie_pend_ativo=1;v21_serie_pend_season=season;
    v21_serie_estado=1;
    return;
  }
  v21_serie_pend_ativo=0;
  if(episodes_mode&&series_catalog){free(inventory);inventory=series_catalog;series_catalog=NULL;count=series_count;selected=parent_series;episodes_mode=0;}
  if(selected<0||selected>=count)return;
  snprintf(action,sizeof action,"get_series_info&series_id=%s",inventory[selected].id);
  v21_serie_estado=start(4)?1:2;
  if(v21_serie_estado==2&&nav<0)focus=V21_ID_DE_NOVO;
}
static void v21_serie_despachar_pendente(void){
  v21_ctx_checar();
  if(!v21_serie_pend_ativo)return;
  if(strcmp(screen,"vod-serie-temporadas")){v21_serie_pend_ativo=0;return;}
  if(atomic_load(&busy))return;
  int s=v21_serie_pend_season;
  v21_serie_pend_ativo=0;
  v21_serie_carregar(s);
}
/* go(): entrar na pagina de serie vindo do catalogo (VM7 abre) e sair dela. */
static void v21_serie_entrar(const char *de){
  v21_serie_primeira=1;v21_serie_estado=0;v21_nseasons=0;v21_vista.ok=0;v21_temporada_lista=0;v21_pil_topo=0;
  v21_serie_pend_ativo=0;v21_ep_topo=0;v21_ep_rol=v21_ep_alvo=v21_ep_rol_v=0;v21_ep_ult=0;
  if(v21_e_catalogo(de)){snprintf(v21_serie_origem,sizeof v21_serie_origem,"%s",de);v21_vm7_iniciar(1);}
  else{v21_serie_origem[0]=0;v21_vm7_modo=1;v21_vm7_dir=1;v21_vm7_ms=v21_vm7_dur();}
}
static void v21_serie_sair(const char *para){
  v21_cw_t=v21_cw_e=0;v21_serie_pend_ativo=0;
  v21_recomecar_pendente=0;v21_recomecar_agora=0;v21_recomecar_chave[0]=0;
  if(v21_e_catalogo(para))v21_vm7_iniciar(0);else{v21_vm7_dir=1;v21_vm7_ms=v21_vm7_dur();}
}
/* go(): o filme abre e fecha pela mesma VM7 da serie. */
static int v21_ficha_filme;   /* a ultima ficha que saiu era de filme */
static void v21_filme_trocou(const char *de,const char *para){
  int antes=!strcmp(de,"vod-titulo"),depois=!strcmp(para,"vod-titulo");
  if(!strcmp(para,"vod-serie-temporadas"))v21_ficha_filme=0;
  if(antes==depois)return;
  if(depois)v21_ficha_filme=1;
  if(depois&&v21_e_catalogo(de)){snprintf(v21_serie_origem,sizeof v21_serie_origem,"%s",de);v21_vm7_iniciar(1);return;}
  if(antes&&v21_e_catalogo(para)){v21_vm7_iniciar(0);return;}
  if(depois){v21_serie_origem[0]=0;v21_vm7_modo=1;}
  v21_vm7_dir=1;v21_vm7_ms=v21_vm7_dur();
}
/* Localiza o item por identidade estavel (source + id + kind) para que a
 * escolha Retomar / Recomecar nunca dispare o titulo errado apos reindexacao. */
static int v21_cw_achar_item(int pos,const char *source,const char *id,int kind){
  if(pos>=0&&pos<vod_size&&vod_order[pos]>=0){
    G5Item *it=vod_item(vod_order[pos]);
    if(it&&it->kind==kind&&!strcmp(it->id,id)&&!strcmp(it->source,source))return vod_slot(pos);
  }
  for(int p=0;p<vod_size;p++){
    if(vod_order[p]<0)continue;
    G5Item *it=vod_item(vod_order[p]);
    if(it&&it->kind==kind&&!strcmp(it->id,id)&&!strcmp(it->source,source))return vod_slot(p);
  }
  for(int i=0;i<count;i++)
    if(inventory[i].kind==kind&&!strcmp(inventory[i].id,id)&&!strcmp(inventory[i].source,source))return i;
  return -1;
}
/* V-10 (tJ3Bl): OK em cartao de Continuar assistindo abre a escolha
 * «Retomar» / «Recomecar» (bloqueados continuam indo direto ao PIN). */
static int v21_cw_ok(int position){
  if(position<0||position>=vod_size||!vod_rows)return 0;
  int r=vod_row_at(position);if(!v21_cw(&vod_layout[r]))return 0;
  int k=position-vod_layout[r].start;ProgRegistro reg;
  if(k<0||k>=V21_CW_MAX||!v21_cw_chave[k][0]||!prog_por_chave(v21_cw_chave[k],&reg))return 0;
  int i=vod_slot(position);if(i<0)return 1;
  if(restricted(&inventory[i])){select_item(i);return 1;}
  memset(&v21_cw_menu,0,sizeof v21_cw_menu);
  v21_cw_menu.ativo=1;v21_cw_menu.foco=0;v21_cw_menu.pos=position;
  v21_cw_menu.kind=inventory[i].kind;
  v21_cw_menu.t=reg.temporada>=0?reg.temporada:1;   /* preserva T0 especiais */
  v21_cw_menu.e=reg.episodio;
  v21_cw_menu.prof=profile;v21_cw_menu.ger=catalog_generation;
  v21_cw_menu.aberto_ms=SDL_GetTicks();
  snprintf(v21_cw_menu.chave,sizeof v21_cw_menu.chave,"%s",v21_cw_chave[k]);
  snprintf(v21_cw_menu.id,sizeof v21_cw_menu.id,"%s",inventory[i].id);
  snprintf(v21_cw_menu.source,sizeof v21_cw_menu.source,"%s",inventory[i].source);
  guia_nome_limpo(inventory[i].name,v21_cw_menu.nome,sizeof v21_cw_menu.nome);
  v21_faltam(&reg,v21_cw_menu.faltam,sizeof v21_cw_menu.faltam);
  vod_return_focus=VOD_ITEM+position;
  focus=V21_ID_CW_RETOMAR;nav=-1;
  return 1;
}
static void v21_cw_menu_fechar(void){
  int pos=v21_cw_menu.pos;
  v21_cw_menu.ativo=0;
  focus=vod_item_focus(VOD_ITEM+pos);nav=-1;
}
static void v21_cw_menu_executar(int recomecar){
  if(!v21_cw_menu.ativo)return;
  int pos=v21_cw_menu.pos,kind=v21_cw_menu.kind,t=v21_cw_menu.t,e=v21_cw_menu.e,prof=v21_cw_menu.prof;
  unsigned ger=v21_cw_menu.ger;
  char chave[48],id[80],source[24];
  snprintf(chave,sizeof chave,"%s",v21_cw_menu.chave);
  snprintf(id,sizeof id,"%s",v21_cw_menu.id);
  snprintf(source,sizeof source,"%s",v21_cw_menu.source);
  v21_cw_menu.ativo=0;
  if(ger!=catalog_generation||prof!=profile){focus=vod_item_focus(vod_return_focus);nav=-1;return;}
  int i=v21_cw_achar_item(pos,source,id,kind);
  if(i<0||i>=count){focus=vod_item_focus(vod_return_focus);nav=-1;return;}
  if(restricted(&inventory[i])){select_item(i);return;}
  if(recomecar&&chave[0]){
    v21_recomecar_pendente=1;v21_recomecar_agora=0;
    snprintf(v21_recomecar_chave,sizeof v21_recomecar_chave,"%s",chave);
  }
  if(inventory[i].kind==G5_SERIES){
    select_item(i);
    if(!strcmp(screen,"vod-serie-temporadas")&&e>0){
      v21_serie_primeira=0;selected_season=t;v21_cw_t=t;v21_cw_e=e;
    }
    return;
  }
  selected=i;locked_item=inventory[i];playing=1;
}
/* Painel modal de escolha Retomar / Recomecar (V-10): zero hitboxes fora do
 * estado ativo (fechamento remove alvos ja no 1o quadro). */
static float v21_cw_menu_p,v21_cw_menu_v;   /* abre na mola das folhas e fecha na de sair, do ponto em que esta */
static void v21_cw_menu_desenhar(void){
  if(v21_reduzido()){
    float passo=gv_dt*1000.0f/(float)F05_DUR_REDUZIDO_MS;
    v21_cw_menu_p=anim_clamp(v21_cw_menu_p+(v21_cw_menu.ativo?passo:-passo),0,1);v21_cw_menu_v=0;
  }else if(v21_cw_menu.ativo)v21_cw_menu_p=mov_mola_assenta(&v21_cw_menu_v,v21_cw_menu_p,1,gv_dt,MOV_FOLHA);
  else{v21_cw_menu_p=mov_mola_assenta(&v21_cw_menu_v,v21_cw_menu_p,0,gv_dt,MOV_SAIR);if(v21_cw_menu_p<=0)v21_cw_menu_p=v21_cw_menu_v=0;}
  if(v21_capturar_cena)v21_cw_menu_p=v21_cw_menu.ativo?1.0f:0.0f;
  if(v21_cw_menu_p<=0&&!v21_cw_menu.ativo)return;
  float a=anim_clamp(v21_cw_menu_p,0,1);
  float og=gfx_opacidade_grupo;
  gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_BG_NEUTRAL,.58f*a);
  gfx_opacidade_grupo=og*a;
  GfxTransforma cena=gfx_transforma_ler();
  if(v21_cw_menu_p!=1)gfx_transformar_sobre(NV_TELA_W*.5f,NV_TELA_H*.5f,g5_folha_escala(v21_cw_menu_p),0,0);
  int vidro=ajustes_vidro();
  int tem_ep=v21_cw_menu.kind==G5_SERIES&&v21_cw_menu.t>=0&&v21_cw_menu.e>0;
  float pw=520.0f,ph=tem_ep?268.0f:240.0f;
  GfxRect p={(NV_TELA_W-pw)*.5f,(NV_TELA_H-ph)*.5f,pw,ph};
  gfx_sombra_caixa(p,NV_R_ISLAND,0,18,40,NV_C_FLOW00_SHADOW);
  gd_material(p,NV_R_ISLAND,GFX_VIDRO_DENS_MODAL,1);
  float x=p.x+28.0f,y=p.y+26.0f,w=pw-56.0f;
  v21_tx(24,700,v21_cw_menu.nome,NV_C_TEXT_PRIMARY,x,y,w);y+=v21_caixa(24)+6.0f;
  if(tem_ep){
    char sa[48],sb[48],sub[160];
    snprintf(sa,sizeof sa,i18n("Temporada %d"),v21_cw_menu.t);
    snprintf(sb,sizeof sb,i18n("Episódio %d"),v21_cw_menu.e);
    snprintf(sub,sizeof sub,"%s · %s%s%s",sa,sb,v21_cw_menu.faltam[0]?" · ":"",v21_cw_menu.faltam);
    v21_tx(18,500,sub,NV_C_GLASS_FG_66,x,y,w);y+=v21_caixa(18)+16.0f;
  }else if(v21_cw_menu.faltam[0]){
    v21_tx(18,500,v21_cw_menu.faltam,NV_C_GLASS_FG_66,x,y,w);y+=v21_caixa(18)+16.0f;
  }else y+=12.0f;
  const char *rot[2]={i18n("Retomar"),i18n("Recomeçar")};
  const char *ic[2]={"aj_play","aj_skip-back"};
  const int ids[2]={V21_ID_CW_RETOMAR,V21_ID_CW_RECOMECAR};
  for(int k=0;k<2;k++){
    static const char dono;
    int foc=focus==ids[k]||(focus!=V21_ID_CW_RETOMAR&&focus!=V21_ID_CW_RECOMECAR&&v21_cw_menu.foco==k),p=gv_ff_parado;
    GfxRect b={x,y+k*64.0f,w,54.0f};
    if(!v21_cw_menu.ativo)gv_ff_parado=1;
    float f=v21_ff_de(&dono,k,foc);
    GfxTransforma pose=v21_ini(&dono,k,foc,b,1,f,0);gv_ff_parado=p;
    unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,V21_C_TINTA,gv_ff_tinta(f));
    if(f<1)v21_cor(b,27.0f,vidro?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
    if(f>0)v21_cor(b,27.0f,V21_C_PAPEL,f);
    gd_icone(ic[k],b.x+20.0f,b.y+17.0f,20.0f,ink);
    v21_tx(21,f>.5f?700:500,rot[k],ink,b.x+50.0f,b.y+(b.h-v21_caixa(21))*.5f,b.w-64.0f);
    gfx_transforma_por(pose);
    if(!v21_sem_alvo&&v21_cw_menu.ativo){
      ponteiro_alvo(b.x,b.y,b.w,b.h,point_focus,point_activate,ids[k],0);
      reg_focus(ids[k],b.x,b.y,b.w,b.h);
    }
  }
  gfx_transforma_por(cena);gfx_opacidade_grupo=og;
}
static void v21_cw_serie_tocar(void){
  int t=v21_cw_t,e=v21_cw_e;v21_cw_t=v21_cw_e=0;
  if(e<=0||!episodes_mode||selected_season!=t)return;
  for(int i=0;i<count;i++)if(v21_ep_num(i)==e){
    selected=i;focus=V21_ID_EP+i;v21_ep_rolar();v21_ep_ult=i;
    if(!restricted(&inventory[i]))playing=1;
    return;
  }
}
/* Setas na pagina de serie: a lista anda linha a linha (as de fora da tela
 * nao se registram), esquerda volta a pilula da temporada, direita entra no
 * ultimo episodio com foco. 0 = segue a navegacao espacial. */
static int v21_serie_tecla(SDL_Keycode k){
  int npil=v21_nseasons?v21_nseasons:1;
  int ep=episodes_mode&&focus>=V21_ID_EP&&focus<V21_ID_EP+count?focus-V21_ID_EP:-1;
  int pil=focus>=V21_ID_TEMPORADA&&focus<V21_ID_TEMPORADA+npil?focus-V21_ID_TEMPORADA:-1;
  if(ep>=0){
    if(k==SDLK_DOWN){if(ep+1<count){focus++;v21_ep_rolar();}return 1;}
    if(k==SDLK_UP){if(ep>0){focus--;v21_ep_rolar();return 1;}return 0;}
    if(k==SDLK_LEFT){focus=V21_ID_TEMPORADA+v21_pil_de(selected_season);return 1;}
    return 1;
  }
  if(pil>=0){
    if(k==SDLK_RIGHT){if(episodes_mode&&count&&v21_serie_estado==0){focus=V21_ID_EP+(v21_ep_ult<count?v21_ep_ult:0);v21_ep_rolar();}
      else if(v21_serie_estado==2)focus=V21_ID_DE_NOVO;return 1;}
    if(k==SDLK_DOWN){if(pil+1<npil)focus++;return 1;}
    if(k==SDLK_UP&&pil>0){focus--;return 1;}
    return k==SDLK_LEFT;
  }
  if(focus==V21_ID_DE_NOVO&&k==SDLK_LEFT){focus=V21_ID_TEMPORADA+v21_pil_de(selected_season);return 1;}
  return 0;
}
/* Voltar no meio da troca de temporada (VM8) ou da rolagem (VM9): o foco
 * sobe para a coluna e a lista termina do ponto onde esta. */
static int v21_serie_voltar_meio(void){
  int na_lista=episodes_mode&&focus>=V21_ID_EP&&focus<V21_ID_EP+count;
  int rolando=fabsf(v21_ep_alvo-v21_ep_rol)>1.0f;
  if(na_lista&&(v21_vista.cruza*V21_LISTA_CRUZA_MS<160||rolando)){focus=V21_ID_TEMPORADA+v21_pil_de(selected_season);return 1;}
  return 0;
}

/* --- vista ----------------------------------------------------------------- */
static void v21_ep_montar(const G5Item *s,int i,V21Ep *v){
  const G5Item *e=&inventory[i];int num=v21_ep_num(i);
  memset(v,0,sizeof *v);v->idx=i;
  snprintf(v->num,sizeof v->num,i18n("E%d"),num);
  snprintf(v->nome,sizeof v->nome,"%s",e->name);
  snprintf(v->poster,sizeof v->poster,"%s",e->poster);
  ProgRegistro r;int tem=v21_registro(s,selected_season,num,&r);
  int min=e->duration>0?e->duration:tem?(int)lround(r.durSeg/60.0):0;
  char d[32];v21_duracao(min,d,sizeof d);
  if(tem&&v21_concluido(&r))v->visto=1;
  else if(tem&&r.posSeg>=r.durSeg*.01){
    v->prog=(float)(r.posSeg/r.durSeg);
    char f[48];snprintf(f,sizeof f,i18n("faltam %d min"),(int)ceil((r.durSeg-r.posSeg)/60.0));
    snprintf(v->dur,sizeof v->dur,d[0]?"%s · %s":"%s%s",d,f);
  }
  if(!v->dur[0])snprintf(v->dur,sizeof v->dur,"%s",d);
  v->foco=focus==V21_ID_EP+i&&nav<0&&!sem_foco;
  v->f=v21_ff_de(gv_ff_dono(0),V21_ID_EP+i,v->foco);
}
static void v21_lista_montar(V21Lista *L){
  memset(L,0,sizeof *L);L->temporada=selected_season;L->rolagem=v21_ep_rol;
  if(v21_serie_estado==2){L->estado=2;return;}
  if(v21_serie_estado==1||!episodes_mode){L->estado=1;return;}
  if(!count){L->estado=3;return;}
  G5Item *s=v21_serie_item();if(!s){L->estado=1;return;}
  L->n=count;L->primeira=(int)floorf(v21_ep_rol/V21_EP_PASSO);if(L->primeira<0)L->primeira=0;
  for(int k=0;k<V21_EP_SNAP&&L->primeira+k<count;k++){v21_ep_montar(s,L->primeira+k,&L->ep[k]);L->nvis++;}
}
static int v21_lista_chave(const V21Lista *L){return L->estado*1000+L->temporada;}
static void v21_vista_montar(V21Vista *v){
  float dt=gv_dt;
  v->npil=v21_nseasons?v21_nseasons:1;
  for(int k=0;k<v->npil;k++)v->pil[k]=v21_nseasons?v21_seasons[k]:selected_season;
  v->sel=v21_nseasons?v21_pil_de(selected_season):0;

  V21Lista L;v21_lista_montar(&L);
  if(L.estado==0||L.estado==3)v21_temporada_lista=L.temporada;
  /* V-06..09 / VM8: temporada confirmada atualiza o cabecalho imediatamente. */
  snprintf(v->horiz,sizeof v->horiz,i18n("Temporada %d · Episódios"),selected_season);
  /* VM10: o estado neutro so entra se a resposta demorar mais de 200 ms
   * (empate <= 200 ms favorece o conteudo anterior). */
  int segura=L.estado==1&&v->ok&&SDL_GetTicks()-v21_serie_pedido_ms<=V21_ESQUELETO_MS&&!v21_capturar_cena;
  if(segura){V21Lista h=v->lista;for(int k=0;k<h.nvis;k++){h.ep[k].foco=0;h.ep[k].f=v21_ff_de(gv_ff_dono(0),V21_ID_EP+h.ep[k].idx,0);}L=h;}
  else if(v->ok&&v21_lista_chave(&L)!=v21_lista_chave(&v->lista)){
    v->ant=v->lista;for(int k=0;k<v->ant.nvis;k++)v->ant.ep[k].foco=0;
    v->cruza=v21_reduzido()||v21_capturar_cena?1.0f:0.0f;
  }
  if(!v->ok)v->cruza=1;
  v->lista=L;v->ok=1;
  v->cruza=fminf(1,v->cruza+dt*1000.0f/V21_LISTA_CRUZA_MS);
}

/* --- desenho ---------------------------------------------------------------- */
/* Pilula primaria do acento, chapada: sem halo nas pranchas V-07..V-18. */
static float v21_pilula_w(const char *t,float f){return 16+19+8+v21_larg_f(22,500,600,t,f)+16;}
static void v21_pilula(int id,const char *icone,const char *t,int sel,float x,float y){
  static const char ativa;
  int vidro=ajustes_vidro();float f=v21_ff(id);
  GfxRect r={x,y,v21_pilula_w(t,f),V21_PIL_H};
  GfxTransforma pose=v21_ini(gv_ff_dono(id),id,v21_foc(id),r,MOVF_BOTAO,f,0);
  float s=v21_ff_de(&ativa,id,sel);
  unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,gd_tinta_foco(),gv_ff_tinta(f));
  if(f<1)v21_cor(r,V21_PIL_H*.5f,gd_mistura(vidro?NV_C_GLASS_INFO:NV_C_SOLID_KEY,vidro?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,s),1);
  if(f>0)v21_cor(r,V21_PIL_H*.5f,v21k_acento(1),f);
  gd_icone(icone,x+16,y+(V21_PIL_H-19)*.5f,19,ink);
  v21_tx(22,f>.5f?600:500,t,ink,x+16+19+8,y+(V21_PIL_H-v21_caixa(22))*.5f,600);
  gfx_transforma_por(pose);
  if(!v21_sem_alvo)v21_alvo(id,r);
}
/* Coluna de temporadas maior que o corpo (8a temporada em diante): a coluna
 * anda com o foco, que nunca cai numa pilula sem alvo na tela. */
static void v21_temporadas(const V21Vista *v,float dy){
  float x=v21_x0,y=V21_CORPO_Y+dy;
  v21_grupo(i18n("Temporadas"),x,y);y+=v21_caixa(16)+12;
  int vis=0;for(float yy=y;yy<V21_CORPO_FIM;yy+=V21_PIL_PASSO)vis++;
  if(vis<1)vis=1;
  int fp=focus>=V21_ID_TEMPORADA&&focus<V21_ID_TEMPORADA+v->npil?focus-V21_ID_TEMPORADA:-1;
  static float rol,rol_v;static unsigned visto;
  if(fp>=0)v21_pil_topo=gd_topo(v21_pil_topo,fp,vis,v->npil,1);
  if(v21_pil_topo>v->npil-vis)v21_pil_topo=v->npil-vis;
  if(v21_pil_topo<0)v21_pil_topo=0;
  if(!v21_sem_alvo){
    if(v21_reduzido()||g5_quadro_seq-visto>2){rol=(float)v21_pil_topo;rol_v=0;}
    else rol=gd_rolar(&rol_v,rol,(float)v21_pil_topo);
    visto=g5_quadro_seq;
  }
  int anda=fabsf(rol-(float)v21_pil_topo)>.002f;float y0=y;
  GfxRecorteAnt clip={0};if(anda)clip=gfx_recorte_dentro(0,y0-6,x+V21_COL_W,NV_TELA_H-y0+6);
  for(int k=(int)rol;k<v->npil;k++){
    y=y0+((float)k-rol)*V21_PIL_PASSO;if(y>=V21_CORPO_FIM)break;
    char t[48];snprintf(t,sizeof t,i18n("Temporada %d"),v->pil[k]);
    v21_pilula(V21_ID_TEMPORADA+k,k==v->sel?"aj_check":"aj_tv-minimal-play",t,k==v->sel,x,y);
  }
  if(anda)gfx_recorte_voltar(clip);
}
static float v21_pulso(void){
  if(v21_reduzido())return .6f;
  if(v21_capturar_cena)return .75f;   /* a captura e o pico do pulso, como a prancha */
  return .6f-.15f*cosf((float)(SDL_GetTicks()%1200u)/1200.0f*6.2831853f);
}
/* Tinta do esqueleto (zIzax, I9tF4): $seg-on no pico do pulso (0,75); no
 * vale (0,45) fica perto do $chip da variante de repouso. */
static void v21_esq_cor(GfxRect r,float raio,float a){
  v21_cor(r,raio,ajustes_vidro()?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,a*v21_pulso()/.75f);
}
static void v21_ep_linha(const V21Ep *v,float x,float y){
  float f=v->f,tv=gv_ff_tinta(f);
  GfxRect r={x,y,V21_LISTA_W,V21_EP_H},m={x+12,y+12,240,135};
  GfxTransforma pose=v21_ini(gv_ff_dono(0),V21_ID_EP+v->idx,v->foco,r,1,f,0);
  if(f>0){
    gfx_sombra_caixa(r,NV_R_TILE,0,8,24,v21_alfa(NV_C_FLOW00_SHADOW,.322f*f));
    v21_cor(r,NV_R_TILE,V21_C_PAPEL,f);
  }
  v21_cor(m,NV_R_COMPACT,NV_C_GLASS_TINTA,1);
  GLuint t=v->poster[0]?tex_obter_larg(v->poster,240):0;
  if(t)gfx_arte_cover(m,t,tex_aspecto(v->poster),NV_R_COMPACT,0,1);
  else if(v->poster[0])v21_esq_cor(m,NV_R_COMPACT,1);   /* VM10: arte a caminho */
  else gd_icone("aj_film",m.x+104,m.y+52,32,NV_C_GLASS_FG_32);
  if(v->prog>0){
    /* V-06: progresso neutro (branco) no pe da miniatura. */
    v21_cor((GfxRect){m.x,m.y+131,240,4},NV_R_FLOW00_MICRO,NV_C_GLASS_SEG_ON,1);
    v21_cor((GfxRect){m.x,m.y+131,roundf(240*fminf(1,v->prog)),4},NV_R_FLOW00_MICRO,NV_C_TEXT_PRIMARY,1);
  }
  float tx=x+12+240+24,ty=y+(V21_EP_H-(v21_caixa(22)+6+v21_caixa(16)))*.5f;
  float fim=x+V21_LISTA_W-24-(v->visto?24+24:0);
  unsigned cnum=gd_mistura(NV_C_GLASS_FG_66,V21_C_TINTA,tv),ctit=gd_mistura(NV_C_GLASS_FG,V21_C_TINTA,tv),cdur=cnum;
  float nx=tx+(v->num[0]?v21_tx(22,600,v->num,cnum,tx,ty,200)+12:0);
  v21_tx(22,f>.5f?NV_TXT_TITLE_WEIGHT:500,v->nome,ctit,nx,ty,fim-nx);
  v21_tx(16,500,v->dur,cdur,tx,ty+v21_caixa(22)+6,fim-tx);
  if(v->visto)gd_icone("aj_check",x+V21_LISTA_W-24-24,y+(V21_EP_H-24)*.5f,24,cdur);
  gfx_transforma_por(pose);
  if(!v21_sem_alvo){
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,V21_ID_EP+v->idx,0);
    if(y+V21_EP_H>V21_CORPO_Y&&y<V21_CORPO_FIM)reg_focus(V21_ID_EP+v->idx,r.x,r.y,r.w,r.h);
  }
}
/* Estado (qV5KP): 640 de largura, padding 24, vao 12; a acao vem num slot
 * com 12 no topo. Centrado em cx entre topo e fundo (o fundo da area tem
 * padding 40). O icone de carregar gira (nao no Reduzido). */
typedef struct{const char *ic,*tit,*apoio,*aic,*atx;unsigned ci;int acao,gira;}V21Estado;
static void v21_estado_bloco(const V21Estado *e,float cx,float topo,float fundo){
  float h=24+40+12+v21_caixa(28)+12+v21_caixa(21)+(e->acao?12+12+V21_PIL_H:0)+24;
  float y=topo+(fundo-40-topo-h)*.5f+24;
  if(e->gira&&!v21_reduzido()){gfx_girar((float)(SDL_GetTicks()%1000u)/1000.0f*6.2831853f,cx,y+20);gd_icone(e->ic,cx-20,y,40,e->ci);gfx_sem_girar();}
  else gd_icone(e->ic,cx-20,y,40,e->ci);
  y+=40+12;
  {float w=fminf(640,v21_larg(28,700,e->tit));v21_tx(28,700,e->tit,NV_C_GLASS_FG,cx-w*.5f,y,640);}y+=v21_caixa(28)+12;
  {float w=fminf(640,v21_larg(21,400,e->apoio));v21_tx(21,400,e->apoio,NV_C_GLASS_FG_66,cx-w*.5f,y,640);}y+=v21_caixa(21)+12;
  if(e->acao){y+=12;float w=v21_pilula_w(e->atx,v21_ff(e->acao));v21_pilula(e->acao,e->aic,e->atx,0,cx-w*.5f,y);}
}
/* V-09: texto de apoio para temporada vazia; cita temporada alternativa
 * apenas quando existe mais de uma temporada (v21_nseasons > 1). */
static void v21_vazio_apoio_temporada(char *dst,size_t cap){
  if(v21_nseasons>1){
    int alt=v21_seasons[0];
    for(int k=0;k<v21_nseasons;k++)if(v21_seasons[k]!=selected_season){alt=v21_seasons[k];break;}
    snprintf(dst,cap,i18n("Escolha a temporada %d para ver os episódios disponíveis."),alt);
  }else snprintf(dst,cap,"%s",i18n("Seu provedor define o conteúdo disponível."));
}
/* Estado da lista de episodios: centrado na area da lista. */
static void v21_lista_estado(const V21Lista *L,float dy){
  V21Estado e={.ci=NV_C_GLASS_FG_66};
  char apoio_vazio[200];e.apoio=apoio_vazio;
  if(L->estado==1){e.ic="aj_loader-circle";e.gira=1;e.tit=i18n("Carregando episódios…");snprintf(apoio_vazio,sizeof apoio_vazio,i18n("Buscando a temporada %d no seu provedor."),L->temporada);}
  else if(L->estado==2){e.ic="aj_wifi-off";e.ci=NV_C_V3_ERRO;e.tit=i18n("Não foi possível carregar os episódios");snprintf(apoio_vazio,sizeof apoio_vazio,i18n("Verifique a conexão e tente carregar a temporada %d de novo."),L->temporada);
    e.acao=V21_ID_DE_NOVO;e.aic="aj_rotate-ccw";e.atx=i18n("Tentar novamente");}
  else{e.ic="aj_search-x";e.tit=i18n("Esta temporada ainda não tem episódios");v21_vazio_apoio_temporada(apoio_vazio,sizeof apoio_vazio);}
  v21_estado_bloco(&e,v21_x0+V21_LISTA_DX+V21_ESTADO_W*.5f,V21_CORPO_Y+dy,V21_CORPO_FIM+2+dy);
}
static void v21_lista_desenhar(const V21Lista *L,float a,float dy){
  if(a<=.002f&&v21_sem_alvo)return;   /* a vista que entra registra o foco ja no 1o quadro (VM7) */
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  if(L->estado)v21_lista_estado(L,dy);
  else{
    float lx=v21_x0+V21_LISTA_DX;
    GfxRecorteAnt clip=gfx_recorte_dentro(0,V21_FILA_Y,NV_TELA_W,V21_CORPO_FIM-V21_FILA_Y);
    for(int k=0;k<L->nvis;k++){
      float y=V21_CORPO_Y+L->ep[k].idx*V21_EP_PASSO-L->rolagem+dy;
      if(y>=V21_CORPO_FIM)break;
      v21_ep_linha(&L->ep[k],lx,y);
    }
    gfx_recorte_voltar(clip);
  }
  gfx_opacidade_grupo=og;
}
static void v21_horizonte_serie(const V21Vista *v,float dy){
  float cy=V21_HORIZ_Y+V21_HORIZ_H*.5f+dy,x=v21_x0;
  v21_trk(26,700,v->horiz,NV_C_TEXT_PRIMARY,x,cy-v21_caixa(26)*.5f,v21_caixa(26),-.3f,1);
}
/* O conteudo da serie na dock: horizonte, coluna e lista (com o crossfade). */
static void v21_serie_corpo(const V21Vista *v,float a,float dy){
  if(!v->ok||(a<=.002f&&v21_sem_alvo))return;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  v21_horizonte_serie(v,dy);
  v21_temporadas(v,dy);
  gfx_opacidade_grupo=og;
  /* A lista velha sai em 80 ms; a nova sobe na mola do texto. */
  float ms=v->cruza*V21_LISTA_CRUZA_MS,entra=v->cruza>=1?1:v21_reduzido()?anim_clamp(ms/V21_LADO_REDUZ_MS,0,1):anim_curva_mola(ms*.001f,(float)NV_MOTION_TEXT_W);
  if(ms<80){int s=v21_sem_alvo;v21_sem_alvo=1;v21_lista_desenhar(&v->ant,a*(1-ms/80),dy);v21_sem_alvo=s;}
  v21_lista_desenhar(&v->lista,a*entra,dy+plrTrocaDy(entra));
}
static void v21_vinheta_baixo(void){
  const float p[2]={0,1};const unsigned c[2]={v21_alfa(NV_C_BG_NEUTRAL,0),v21_alfa(NV_C_BG_NEUTRAL,.902f)};
  float vx=56+(V21_PALCO_X-12-56)*gv_side;gfx_degrade((GfxRect){vx,1012,NV_TELA_W-vx,68},0,0,2,p,c);
}
/* VM7: as fileiras do catalogo de origem saindo (sem foco nem ponteiro, com
 * o poster de origem ainda focado). */
static void v21_catalogo_saindo(float a){
  if(a<=.002f||!v21_serie_origem[0])return;
  if(episodes_mode&&!vod_data.json[1])return;   /* M3U: as refs apontam o inventario, que agora e de episodios */
  char cur[48];snprintf(cur,sizeof cur,"%s",screen);
  int f=focus,n=nav;
  snprintf(screen,sizeof screen,"%s",v21_serie_origem);
  vod_filter();
  if(vod_size>0){
    focus=vod_item_focus(vod_return_focus);nav=-1;v21_sem_alvo=1;
    int position=vod_position(),ativa=vod_row_at(position);
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
    {VodRow *row=&vod_layout[ativa];float cy=V21_HORIZ_Y+V21_HORIZ_H*.5f,x=v21_x0;
     x+=v21_trk(26,700,v21_fileira_nome(row),NV_C_TEXT_PRIMARY,x,cy-v21_caixa(26)*.5f,v21_caixa(26),-.3f,1)+12;
     char t[64];snprintf(t,sizeof t,i18n("%d títulos"),row->count);v21_tx(18,500,t,V21_C_FICHA,x,cy-v21_caixa(18)*.5f,300);}
    v21_fileiras(ativa,position);
    gfx_opacidade_grupo=og;v21_sem_alvo=0;
  }
  snprintf(screen,sizeof screen,"%s",cur);focus=f;nav=n;
}
static int v21_heroi_atual(G5Item *heroi);
/* --- pagina do filme ------------------------------------------------------
 * Sem prancha propria: segue V-06 (gEhQj). O mesmo heroi com 3 linhas de
 * sinopse, o horizonte com a capsula e o filme numa linha de episodio, que
 * em foco e o papel claro com a barra de progresso. OK toca. */
static struct{int ok;V21Ep ep;}v21_filme_vista;
static G5Item *v21_filme_item(void){return selected>=0&&selected<count?&inventory[selected]:NULL;}
/* Ja comecou e ainda nao terminou: OK retoma de onde parou. */
static int v21_filme_progresso(ProgRegistro *r){
  G5Item *it=v21_filme_item();char k[160];ProgRegistro tmp;if(!r)r=&tmp;
  if(!it)return 0;
  v21_chave_progresso(it,k,sizeof k);
  return prog_por_chave(k,r)&&v21_cw_valido(r)&&isfinite(r->posSeg)&&isfinite(r->durSeg)&&r->durSeg>=60.0&&r->posSeg>0.0;
}
/* O filme com o metadado de get_vod_info que o catalogo ja trouxe. */
static void v21_filme_atual(G5Item *h){
  *h=*v21_filme_item();
  if(vod_size<=0||vod_hero<0||vod_hero>=vod_size||vod_order[vod_hero]<0)return;
  G5Item meta;v21_heroi_atual(&meta);
  if(!strcmp(meta.id,h->id)&&!strcmp(meta.source,h->source))*h=meta;
}
static void v21_filme_montar(const G5Item *h){
  V21Ep *v=&v21_filme_vista.ep;ProgRegistro r;
  memset(v,0,sizeof *v);v21_filme_vista.ok=1;
  v->idx=-V21_ID_EP;   /* o alvo da linha e a acao 0 desta tela */
  {char limpo[160];snprintf(v->nome,sizeof v->nome,"%s",guia_nome_limpo(h->name,limpo,sizeof limpo));}
  snprintf(v->poster,sizeof v->poster,"%s",h->backdrop[0]?h->backdrop:h->poster);
  char d[32];v21_duracao(h->duration,d,sizeof d);
  if(v21_filme_progresso(&r)){
    char f[48];v21_faltam(&r,f,sizeof f);   /* a mesma escrita do selo de V-10 */
    v->prog=(float)f05_sat(r.posSeg/r.durSeg);
    snprintf(v->dur,sizeof v->dur,d[0]?"%s · %s":"%s%s",d,f);
  }else snprintf(v->dur,sizeof v->dur,"%s",d);
  v->foco=focus==0&&nav<0&&!sem_foco;
  v->f=v21_ff_de(gv_ff_dono(0),V21_ID_EP+v->idx,v->foco);
}
static void v21_filme_corpo(float a,float dy){
  if(!v21_filme_vista.ok||(a<=.002f&&v21_sem_alvo))return;
  float og=gfx_opacidade_grupo,cy=V21_HORIZ_Y+V21_HORIZ_H*.5f+dy;gfx_opacidade_grupo=og*a;
  v21_trk(26,700,i18n("Filme"),NV_C_TEXT_PRIMARY,v21_x0,cy-v21_caixa(26)*.5f,v21_caixa(26),-.3f,1);
  v21_ep_linha(&v21_filme_vista.ep,v21_x0,V21_CORPO_Y+dy);
  gfx_opacidade_grupo=og;
}
/* O retrato da ficha que sai na volta ao catalogo (VM7). */
static void v21_ficha_saindo(float a){
  if(v21_ficha_filme){v21_filme_vista.ep.foco=0;v21_filme_corpo(a,0);}
  else v21_serie_corpo(&v21_vista,a,0);
}
static void v21_filme_pagina(void){
  v21_ctx_checar();
  if(!v21_filme_item())return;
  G5Item h;v21_filme_atual(&h);
  v21_heroi(&h,0);
  float sa,sdy,ca,cdy;v21_vm7_alfas(&sa,&sdy,&ca,&cdy);
  if(v21_vm7_modo)v21_catalogo_saindo(ca);
  {VodRow tmp;memset(&tmp,0,sizeof tmp);tmp.kind=G5_MOVIE;v21_capsula(&tmp);}
  v21_filme_montar(&h);
  v21_filme_corpo(sa,sdy);
  v21_vinheta_baixo();
  control_count=1;
}
static void v21_serie_pagina(void){
  v21_ctx_checar();
  v21_serie_despachar_pendente();
  G5Item *s=v21_serie_item();if(!s)return;
  if(!episodes_mode&&v21_serie_estado==0&&!atomic_load(&busy)){
    if(v21_serie_primeira){selected_season=v21_temporada_recente(s);v21_serie_primeira=0;}
    v21_serie_carregar(selected_season);
  }
  if(!v21_reduzido())v21_ep_rol=gd_rolar(&v21_ep_rol_v,v21_ep_rol/V21_EP_PASSO,v21_ep_alvo/V21_EP_PASSO)*V21_EP_PASSO;
  else{v21_ep_rol=v21_ep_alvo;v21_ep_rol_v=0;}
  if(episodes_mode&&focus>=V21_ID_EP&&focus<V21_ID_EP+count)v21_ep_ult=focus-V21_ID_EP;
  G5Item h=*s;
  v21_heroi(&h,0);
  float sa,sdy,ca,cdy;v21_vm7_alfas(&sa,&sdy,&ca,&cdy);
  if(v21_vm7_modo)v21_catalogo_saindo(ca);
  {VodRow tmp;memset(&tmp,0,sizeof tmp);tmp.kind=G5_SERIES;v21_capsula(&tmp);}
  v21_vista_montar(&v21_vista);
  v21_serie_corpo(&v21_vista,sa,sdy);
  v21_vinheta_baixo();
  control_count=count;
}

/* --- pagina ---------------------------------------------------------------- */
static void v21_cabecalho(void){gd_cab_m=V21_M-56.0f;gd_cabecalho();gd_cab_m=0;}
static int v21_tela_catalogo(void){
  return !strncmp(screen,"vod-",4)&&strcmp(screen,"vod-titulo")&&strcmp(screen,"vod-serie-temporadas")
    &&strcmp(screen,"vod-busca")&&strcmp(screen,"vod-carregando")&&strcmp(screen,"vod-sem-catalogo")&&strcmp(screen,"vod-vazio");
}
/* Ha titulo de verdade (o esqueleto -1 de uma categoria a caminho nao conta). */
static int v21_tem_titulo(void){for(int p=0;p<vod_size;p++)if(vod_order[p]>=0)return 1;return 0;}
/* Catalogo a caminho sem nenhum titulo na tela (V-13 eVFHV): a carga
 * completa, a lista, a categoria ou o cache em voo, ou a categoria ainda
 * por pedir (vod_tick). Uma recarga com titulos na tela nao entra aqui:
 * o conteudo fica (V-14, V-16). */
static int v21_carregando(void){
  if(strcmp(screen,"vod-carregando")&&!v21_tela_catalogo())return 0;
  vod_filter();
  if(vod_failed||v21_tem_titulo())return 0;
  int voo=atomic_load(&busy)&&(operation==2||operation==6||operation==7||operation==8);
  return voo||!strcmp(screen,"vod-carregando")||(vod_lazy&&vod_size>0);
}
static int v21_com_titulos(void){
  if(!v21_tela_catalogo())return 0;
  vod_filter();
  return v21_tem_titulo();
}
/* VM10: o esqueleto so entra se a resposta nao chegou em 200 ms; a chegada
 * do conteudo ou do erro e um crossfade de 160 ms linear (Reduzido: no
 * quadro). v21_esq e a opacidade do esqueleto. */
#define V21_ESQ_CRUZA_MS 160.0f
static Uint32 v21_carga_ms;
static int v21_carga_on;
static float v21_esq;
static void v21_esq_zerar(void){v21_carga_on=0;v21_esq=0;}
static float v21_esq_passo(int carregando){
  Uint32 agora=SDL_GetTicks();
  if(carregando){
    if(!v21_carga_on){v21_carga_on=1;v21_carga_ms=agora;}
    if(agora-v21_carga_ms>V21_ESQUELETO_MS||v21_capturar_cena)v21_esq=1;
  }else{
    v21_carga_on=0;
    v21_esq=v21_reduzido()?0:fmaxf(0,v21_esq-gv_dt*1000.0f/V21_ESQ_CRUZA_MS);
  }
  return v21_esq;
}
/* Esqueleto (VM10; V-13 eVFHV): heroi em y146 e posteres 186x270 (nome
 * 149x20 a 14 abaixo), passo 220, nas fileiras y554 e y962. */
#define V21_ESQ_HEROI_Y 146.0f
#define V21_ESQ_POSTER_W 186.0f
#define V21_ESQ_POSTER_H 270.0f
#define V21_ESQ_PASSO 220.0f
static void v21_esqueleto(float a){
  if(a<=.002f)return;
  float x=v21_x0,y=V21_ESQ_HEROI_Y;
  static const float heroi[6][3]={{16,180,16},{42,520,55},{109,340,22},{156,780,20},{184,600,20},{225,220,19}};
  for(int i=0;i<6;i++)v21_esq_cor((GfxRect){x,y+heroi[i][0],heroi[i][1],heroi[i][2]},NV_R_BADGE,a);
  static const float filas[2]={554.0f,962.0f};
  for(int f=0;f<2;f++)for(float px=x;px+V21_ESQ_POSTER_W<=NV_TELA_W-V21_M;px+=V21_ESQ_PASSO){
    v21_esq_cor((GfxRect){px,filas[f],V21_ESQ_POSTER_W,V21_ESQ_POSTER_H},NV_R_CARD,a);
    v21_esq_cor((GfxRect){px,filas[f]+V21_ESQ_POSTER_H+14.0f,149.0f,20.0f},NV_R_BADGE,a);
  }
}
/* Aviso compacto de recarga (DUQuI, V-16 kirNR): a recarga falhou com o
 * catalogo na tela; a ilha fica sob o rodape do heroi e acima do horizonte
 * (E5fxqW: 600 x 64 em y414) com a pilula «Tentar novamente» (810). */
#define V21_AVISO_Y 414.0f
#define V21_AVISO_H 64.0f
static int v21_aviso_recarga(void){return vod_failed&&v21_com_titulos();}
static void v21_aviso(float a){
  if(a<=.002f)return;
  const char *msg=i18n("Não foi possível atualizar o catálogo."),*bt=i18n("Tentar novamente");
  float f=v21_ff(810);
  float mw=v21_larg(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,msg),pw=v21_pilula_w(bt,f);
  GfxRect r={v21_x0,V21_AVISO_Y,22+18+12+mw+12+pw+4,V21_AVISO_H};
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  gd_material(r,r.h*.5f,GFX_VIDRO_DENS,1);
  float cy=r.y+r.h*.5f,x=r.x+22;
  gd_icone("aj_wifi-off",x,cy-9,18,NV_C_V3_ERRO);x+=18+12;
  v21_tx(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,msg,NV_C_GLASS_FG,x,cy-v21_caixa(NV_TXT_CAPTION_SIZE)*.5f,mw+1);x+=mw+12;
  v21_pilula(810,"aj_refresh-cw",bt,0,x,cy-V21_PIL_H*.5f);
  gfx_opacidade_grupo=og;
}
/* Nome real da fonte ativa (V-15/V-18) e confirmacao de canais ao vivo (V-18). */
static const char *v21_fonte_nome_real(char *dst,size_t cap){
  if(draft.name[0]){snprintf(dst,cap,"%s",draft.name);return dst;}
  GuiaFonteSaude f;
  for(int i=0;guia_fonte_saude(i,&f);i++)
    if(guia_fonte_ligada(i)&&f.nome[0]){snprintf(dst,cap,"%s",f.nome);return dst;}
  snprintf(dst,cap,"%s",i18n("Do seu IPTV"));
  return dst;
}
static int v21_tem_canais_vivo(void){
  if(guia_canal_regra_campos(0,NULL,NULL,NULL,NULL,NULL))return 1;
  if(gv_total_n>0)return 1;
  for(int i=0;i<count;i++)if(inventory[i].kind==G5_LIVE&&item_source_on(&inventory[i]))return 1;
  return 0;
}
/* V-17 (kkPRY): campo de busca 804 (64, 190, 852, 88, raio 44). Preserva a
 * consulta apos resultado vazio; OK abre o teclado; Voltar sai ao catalogo. */
static void v21_campo_busca(void){
  float f=v21_ff(804),v=gv_ff_tinta(f);
  GfxRect r={v21_x0,V21_CAMPO_Y,V21_CAMPO_W,V21_CAMPO_H};
  GfxTransforma pose=v21_ini(gv_ff_dono(804),804,v21_foc(804),r,1,f,0);
  if(f<1)v21_cor(r,V21_CAMPO_R,V21_C_CAMPO,1);
  if(f>0)v21_cor(r,V21_CAMPO_R,V21_C_PAPEL,f);
  unsigned cic=gd_mistura(NV_C_TEXT_PRIMARY,V21_C_TINTA,v);
  unsigned ctx=gd_mistura(query[0]?NV_C_TEXT_PRIMARY:NV_C_GLASS_FG_55,V21_C_TINTA,v);
  unsigned cdica=gd_mistura(V21_C_ROTULO,V21_C_TINTA,v);
  char dica[96];snprintf(dica,sizeof dica,"↑\xc2\xa0\xc2\xa0%s",i18n("Editar busca"));
  float dw=v21_larg(22,500,dica);
  gd_icone("aj_search",r.x+32.0f,r.y+(r.h-34.0f)*.5f,34.0f,cic);
  v21_tx(34,600,query[0]?query:i18n("Buscar canais, filmes e séries"),ctx,r.x+86.0f,r.y+(r.h-v21_caixa(34))*.5f,r.w-86.0f-dw-52.0f);
  v21_tx(22,500,dica,cdica,r.x+r.w-32.0f-dw,r.y+(r.h-v21_caixa(22))*.5f,dw+4.0f);
  gfx_transforma_por(pose);
  v21_alvo(804,r);
}
static void v21_busca_sair(void){
  char orig[48],grp[64];int rf=v21_busca_foco;
  snprintf(orig,sizeof orig,"%s",v21_busca_origem);
  snprintf(grp,sizeof grp,"%s",v21_busca_grupo);
  v21_busca_origem[0]=0;v21_busca_grupo[0]=0;v21_busca_foco=0;v21_v17_q[0]=0;
  query[0]=0;
  if(orig[0]){
    snprintf(catalog_group,sizeof catalog_group,"%s",grp);
    go(orig);
    if(v21_e_catalogo(screen)){focus=rf>=VOD_ITEM?vod_item_focus(rf):VOD_ITEM;vod_return_focus=focus;nav=-1;}
  }else if(pg_n)pg_voltar();
  else{go(rules.kids?"vod-kids":"vod-filmes");focus=VOD_ITEM;nav=-1;}
}
/* Invalidacao de contexto: limpa timers, pendentes, origem, escolha e foco
 * salvo quando o perfil, a conta, a fonte ou a geracao do catalogo mudam. */
static void v21_invalidar_contexto(void){
  v21_vm5.baixo_pend=0;v21_vm5.ger++;
  v21_origem_guia=0;v21_origem_set=0;
  v21_cw_menu.ativo=0;
  v21_serie_ger++;v21_serie_pend_ativo=0;
  v21_foco_id.ok=0;v21_v17_q[0]=0;
  v21_cena_reset();v21_esq_zerar();
}
static void v21_ctx_checar(void){
  if(v21_ctx_prof<0){
    v21_ctx_prof=profile;
    snprintf(v21_ctx_acc,sizeof v21_ctx_acc,"%s",account);
    snprintf(v21_ctx_src,sizeof v21_ctx_src,"%s",vod_cache_key);
    v21_ctx_catgen=catalog_generation;
    return;
  }
  if(v21_ctx_prof!=profile||strcmp(v21_ctx_acc,account)||strcmp(v21_ctx_src,vod_cache_key)||v21_ctx_catgen!=catalog_generation){
    v21_ctx_prof=profile;
    snprintf(v21_ctx_acc,sizeof v21_ctx_acc,"%s",account);
    snprintf(v21_ctx_src,sizeof v21_ctx_src,"%s",vod_cache_key);
    v21_ctx_catgen=catalog_generation;
    v21_invalidar_contexto();
  }
}
/* Guarda e restaura foco por identidade estavel (source + id + kind) apos
 * reindexacao ou desaparecimento de categoria, nunca focando item bloqueado
 * no perfil Kids. */
static void v21_foco_salvar(int pos){
  if(pos<0||pos>=vod_size||vod_order[pos]<0)return;
  G5Item *it=vod_item(vod_order[pos]);if(!it)return;
  int r=vod_row_at(pos);
  v21_foco_id.ok=1;v21_foco_id.kind=it->kind;v21_foco_id.rev=vod_revision;
  v21_foco_id.col=r<vod_rows?pos-vod_layout[r].start:0;
  snprintf(v21_foco_id.source,sizeof v21_foco_id.source,"%s",it->source);
  snprintf(v21_foco_id.id,sizeof v21_foco_id.id,"%s",it->id);
  snprintf(v21_foco_id.grupo,sizeof v21_foco_id.grupo,"%s",r<vod_rows?vod_layout[r].name:"");
}
static void v21_foco_restaurar(void){
  if(!v21_foco_id.ok||v21_foco_id.rev==vod_revision)return;
  v21_foco_id.rev=vod_revision;
  if(nav>=0||vod_sidebar||v21_cw_menu.ativo||focus<VOD_ITEM||!vod_size||!vod_rows)return;
  int achou=-1;
  for(int p=0;p<vod_size;p++){
    if(vod_order[p]<0)continue;
    G5Item *it=vod_item(vod_order[p]);
    if(!it||(rules.kids&&restricted(it)))continue;
    if(it->kind==v21_foco_id.kind&&!strcmp(it->id,v21_foco_id.id)&&!strcmp(it->source,v21_foco_id.source)){achou=p;break;}
  }
  if(achou<0&&v21_foco_id.grupo[0]){
    for(int r=0;r<vod_rows;r++){
      if(strcmp(vod_layout[r].name,v21_foco_id.grupo))continue;
      int c=v21_foco_id.col<vod_layout[r].count?v21_foco_id.col:vod_layout[r].count-1;
      for(int k=c;k>=0&&achou<0;k--){
        int p=vod_layout[r].start+k;
        if(vod_order[p]>=0){G5Item *it=vod_item(vod_order[p]);if(it&&!(rules.kids&&restricted(it)))achou=p;}
      }
      break;
    }
  }
  if(achou<0){
    for(int p=0;p<vod_size;p++){
      if(vod_order[p]<0)continue;
      G5Item *it=vod_item(vod_order[p]);
      if(it&&!(rules.kids&&restricted(it))){achou=p;break;}
    }
  }
  if(achou>=0){focus=vod_return_focus=VOD_ITEM+achou;vod_hero=achou;}
}
static void v21_entrar_conteudo(void){
  nav=-1;
  if(!strcmp(screen,"vod-titulo")){focus=0;return;}
  vod_filter();
  int acao=v21_acao_estado();
  if(!strcmp(screen,"vod-busca")){
    focus=v21_tem_titulo()?vod_item_focus(vod_return_focus):(acao>0?acao:804);
  }else if(v21_tem_titulo()){
    focus=vod_item_focus(vod_return_focus);
  }else if(acao>0){
    focus=acao;
  }else{
    focus=V21_ID_BUSCAR;
  }
}
/* --- estados do catalogo sem titulos (qV5KP; V-12 x5L0u5, V-15 n7qvL3,
 * V-17 kkPRY, V-18 CTm1e). Sem titulos, a cena residual e limpa (palco neutro). */
#define V21_ESTADO_Y 534.0f
#define V21_ESTADO_FIM 1034.0f
typedef struct{V21Estado e;const char *hz,*conta,*escopo;}V21EstadoCat;
static int v21_tela_estado(void){
  return v21_tela_catalogo()||!strcmp(screen,"vod-sem-catalogo")||!strcmp(screen,"vod-vazio")||!strcmp(screen,"vod-busca");
}
static int v21_estado_catalogo(V21EstadoCat *s){
  static char hz_fonte[128];
  memset(s,0,sizeof *s);s->e.ci=NV_C_GLASS_FG_66;s->escopo="";
  if(!v21_tela_estado())return 0;
  vod_filter();
  if(v21_tem_titulo()||v21_carregando())return 0;
  if(vod_failed){
    /* V-15 (n7qvL3): nome real da fonte, «Sem conexão» e nova tentativa. */
    s->e.ic="aj_wifi-off";s->e.ci=NV_C_V3_ERRO;s->e.tit=i18n("Falha na conexão");s->e.apoio=i18n("Verifique a conexão da TV e tente novamente.");
    s->e.acao=810;s->e.aic="aj_rotate-ccw";s->e.atx=i18n("Tentar novamente");
    s->hz=v21_fonte_nome_real(hz_fonte,sizeof hz_fonte);s->conta=i18n("Sem conexão");
  }else if(query[0]){
    /* V-17 (kkPRY): «Limpar busca» (815), campo 804 acima com o termo preservado. */
    s->e.ic="aj_search-x";s->e.tit=i18n("Nenhum resultado");s->e.apoio=i18n("Confira a grafia ou tente outro título.");
    s->e.acao=V21_ID_LIMPAR;s->e.aic="aj_x";s->e.atx=i18n("Limpar busca");
    s->hz=i18n("Resultados da busca");s->conta=i18n("0 títulos");
  }else if(rules.kids){
    /* V-12 (x5L0u5): nada liberado; sem acao, o foco fica em Buscar. */
    s->e.ic="aj_search-x";s->e.tit=i18n("Nada liberado para este perfil");s->e.apoio=i18n("Peça a um responsável para liberar títulos no Controle parental.");
    s->hz=i18n("Perfil Kids");s->conta=i18n("0 títulos");
  }else{
    /* V-18 (CTm1e): fonte real; «Sem filmes ou séries» com canais confirmados. */
    int tem_vivo=v21_tem_canais_vivo();
    s->e.ic="aj_triangle-alert";s->e.ci=NV_C_PRESSURE_WARN;s->e.tit=i18n("Esta fonte não tem catálogo VOD");s->e.apoio=i18n("Adicione outra fonte para assistir a filmes e séries.");
    s->e.acao=V21_ID_ADD_FONTE;s->e.aic="aj_plus";s->e.atx=i18n("Adicionar fonte");
    s->hz=v21_fonte_nome_real(hz_fonte,sizeof hz_fonte);s->conta=i18n(tem_vivo?"Sem filmes ou séries":"Indisponível");
  }
  return 1;
}
static void v21_catalogo_estado(const V21EstadoCat *s,float esq){
  /* Foco: a acao do estado; sem acao, Buscar. Campo 804 e capsula guardam o seu
   * (mas nova consulta vazia em V-17 entrega o foco inicial a «Limpar busca» 815). */
  int em_busca=!strcmp(screen,"vod-busca");
  int na_capsula=focus==V21_ID_FILMES||focus==V21_ID_SERIES||focus==V21_ID_BUSCAR||focus==V21_ID_CATEGORIAS||focus==V21_ID_FONTES;
  int novo_v17=em_busca&&s->e.acao==V21_ID_LIMPAR&&strcmp(v21_v17_q,query)!=0;
  if(novo_v17)snprintf(v21_v17_q,sizeof v21_v17_q,"%s",query);
  else if(!em_busca||!query[0])v21_v17_q[0]=0;
  if(nav<0&&!vod_sidebar&&!na_capsula&&(novo_v17||(focus!=s->e.acao&&!(em_busca&&focus==804))))
    focus=s->e.acao?s->e.acao:V21_ID_BUSCAR;
  if(em_busca)v21_campo_busca();
  else if(!query[0]){
    const char *titulo=NULL,*apoio=NULL;
    if(vod_failed){
      titulo=i18n("Seu catálogo está offline");
      apoio=i18n("Os filmes e as séries aparecem aqui quando a conexão voltar.");
    }else if(rules.kids){
      titulo=i18n("Filmes e séries para crianças");
      apoio=i18n("A busca mostra apenas títulos liberados para este perfil.");
    }else if(v21_tem_canais_vivo()){
      titulo=i18n("Só TV ao vivo nesta fonte");
      apoio=i18n("Volte à Grade para assistir aos canais ou adicione outra fonte.");
    }
    if(titulo){
      float largura=NV_TELA_W-V21_M-v21_x0;
      v21_tx(56,700,titulo,V21_C_PAPEL,v21_x0,V21_CTX_Y,largura);
      v21_tx(26,400,apoio,V21_C_CONTEXTO,v21_x0,V21_CTX_Y+82,largura);
    }
  }
  int series=!strcmp(screen,"vod-series");
  v21_horizonte_txt(s->hz,s->conta,s->escopo,series?G5_SERIES:G5_MOVIE,1);
  {float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*(1-esq);
   v21_estado_bloco(&s->e,v21_x0+(NV_TELA_W-V21_M-v21_x0)*.5f,V21_ESTADO_Y,V21_ESTADO_FIM);
   gfx_opacidade_grupo=og;}
  v21_esqueleto(esq);
  v21_vinheta_baixo();
  v21_lado();
  control_count=0;
}
/* V-13 (eVFHV): catalogo a caminho sem titulos; foco em Buscar. */
static void v21_catalogo_carregando(float esq){
  int na_capsula=focus==V21_ID_FILMES||focus==V21_ID_SERIES||focus==V21_ID_BUSCAR||focus==V21_ID_CATEGORIAS||focus==V21_ID_FONTES;
  if(nav<0&&!vod_sidebar&&!na_capsula)focus=V21_ID_BUSCAR;
  int series=!strcmp(screen,"vod-series");
  v21_horizonte_txt(i18n("Carregando catálogo…"),"","",series?G5_SERIES:G5_MOVIE,1);
  v21_esqueleto(esq);
  v21_vinheta_baixo();
  v21_lado();
  control_count=0;
}
/* Acao do estado na tela, para as setas: 0 sem estado; -1 estado sem acao
 * (carregando, Kids sem nada liberado). */
static int v21_acao_estado(void){
  if(v21_carregando())return -1;
  V21EstadoCat s;if(!v21_estado_catalogo(&s))return 0;
  return s.e.acao?s.e.acao:-1;
}
/* O titulo do heroi com o metadado de get_vod_info, quando ja chegou. */
static int v21_heroi_atual(G5Item *heroi){
  if(focus>=VOD_ITEM&&focus<VOD_ITEM+vod_size)vod_hero=vod_position();
  if(vod_hero>=vod_size)vod_hero=0;
  *heroi=*vod_item(vod_order[vod_hero]);
  int meta_ok=vod_info_revision==vod_revision&&vod_info_ref==vod_order[vod_hero];
  if(meta_ok){
    if(vod_info.backdrop[0])snprintf(heroi->backdrop,sizeof heroi->backdrop,"%s",vod_info.backdrop);
    if(vod_info.year[0])snprintf(heroi->year,sizeof heroi->year,"%s",vod_info.year);
    if(vod_info.rating[0])snprintf(heroi->rating,sizeof heroi->rating,"%s",vod_info.rating);
    if(vod_info.genre[0])snprintf(heroi->genre,sizeof heroi->genre,"%s",vod_info.genre);
    if(vod_info.plot[0])snprintf(heroi->plot,sizeof heroi->plot,"%s",vod_info.plot);
    if(vod_info.duration>0)heroi->duration=vod_info.duration;
  }
  return meta_ok;
}
/* De quem e a cena da ficha: do titulo em foco no catalogo, quando a ficha e a
 * dele (a cena ja certa nao recomeca), ou do proprio titulo, quando ela abriu
 * por outro caminho (toque noutro poster, Kids, busca). Com a lista de
 * episodios no lugar do inventario, o catalogo esta em series_catalog. */
static int v21_ficha_ref(const G5Item *it){
  int ref=vod_hero>=0&&vod_hero<vod_size?vod_order[vod_hero]:-1;
  if(ref>=0&&ref<vod_data.count){
    int k=vod_data.refs[ref].item,eps=episodes_mode&&series_catalog;
    const G5Item *h=k<0?vod_item(ref):k<(eps?series_count:count)?&(eps?series_catalog:inventory)[k]:NULL;
    if(h&&!strcmp(h->id,it->id)&&!strcmp(h->source,it->source))return ref;
  }
  unsigned s=5381;
  for(const char *p=it->id;*p;p++)s=s*33+(unsigned char)*p;
  for(const char *p=it->source;*p;p++)s=s*33+(unsigned char)*p;
  return -10-(int)(s&0x3fffffffu);
}
/* Topo do VOD (chamado por top(), fora da subida da pagina): a cena do titulo
 * e o veu, sob o cabecalho do Guia. A cena nao sobe com a pagina (VM5). Sem
 * titulos (V-12, V-13, V-15, V-17, V-18), limpa qualquer arte residual. */
static void v21_topo(void){
  v21_ctx_checar();
  if(!v21_origem_set){v21_origem_guia=v21_vm5_guia(gv_saida)?1:0;v21_origem_set=1;}
  v21_vm7_passo(gv_dt);
  if(!strcmp(screen,"vod-serie-temporadas")){
    /* A cena e a do poster de origem e nao troca (VM7). */
    G5Item *s=v21_serie_item();
    if(s){v21_cena_passo(v21_ficha_ref(s),s,0,1,gv_dt);v21_cena_desenhar();}
  }else if(!strcmp(screen,"vod-titulo")&&v21_filme_item()&&!episodes_mode){
    G5Item h;v21_filme_atual(&h);
    v21_cena_passo(v21_ficha_ref(&h),&h,restricted(&h),1,gv_dt);v21_cena_desenhar();
  }else if(v21_com_titulos()||(!strcmp(screen,"vod-busca")&&(vod_filter(),v21_tem_titulo()))){
    G5Item heroi;int meta_ok=v21_heroi_atual(&heroi);
    v21_cena_passo(vod_order[vod_hero],&heroi,restricted(&heroi),meta_ok||!heroi.poster[0],gv_dt);
    v21_cena_desenhar();
  }else{
    v21_cena_reset();
    if(!v21_tela_estado()&&!v21_carregando())v21_esq_zerar();
    v21_cena_desenhar();
  }
  v21_cabecalho();
}
/* O catalogo (V-01/V-01S), a busca (V-17), a carga sem titulos (V-13) e os
 * estados sem titulos. Uma carga ou recarga com titulos na tela mantem o
 * catalogo (V-14, V-16). */
static int v21_catalogo(int search,int empty,int loading){
  (void)empty;(void)loading;
  v21_ctx_checar();
  /* Recupera caso a categoria filtrada tenha desaparecido apos recarga. */
  if(catalog_group[0]){
    int existe=0;
    for(int r=0;r<vod_data.nrows&&!existe;r++)
      if(!strcmp(vod_data.rows[r].name,catalog_group)&&group_allowed(catalog_group)&&!((rules.hide_adult||rules.kids)&&adult_group(catalog_group)))existe=1;
    if(!existe){catalog_group[0]=0;vod_filter();}
  }
  int carregando=v21_carregando();
  float esq=v21_esq_passo(carregando);
  if(carregando){v21_catalogo_carregando(esq);return 1;}
  {V21EstadoCat s;if(v21_estado_catalogo(&s)){v21_catalogo_estado(&s,esq);return 1;}}
  if((!search&&!v21_tela_catalogo())||!v21_tem_titulo())return 0;
  v21_foco_restaurar();
  float og0=gfx_opacidade_grupo;gfx_opacidade_grupo=og0*(1-esq);
  G5Item heroi;v21_heroi_atual(&heroi);
  int position=vod_position(),ativa=vod_row_at(position);
  if(search)v21_campo_busca();
  else v21_heroi_troca(&heroi,restricted(&heroi));
  /* VM7 na volta da serie: as fileiras entram e o retrato da serie sai. */
  float sa,sdy,ca,cdy;v21_vm7_alfas(&sa,&sdy,&ca,&cdy);
  if(!search&&!v21_vm7_modo&&sa>.002f){int s=v21_sem_alvo;v21_sem_alvo=1;v21_ficha_saindo(sa);v21_sem_alvo=s;}
  v21_dock_dy=cdy;
  v21_horizonte(&vod_layout[ativa],ca);
  {float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*ca;v21_fileiras(ativa,position);gfx_opacidade_grupo=og;}
  v21_dock_dy=0;
  gfx_opacidade_grupo=og0;
  v21_esqueleto(esq);
  if(!search&&v21_aviso_recarga())v21_aviso(1-esq);
  v21_vinheta_baixo();
  v21_lado();
  v21_cw_menu_desenhar();
  if(!vod_sidebar&&!v21_cw_menu.ativo&&focus>=VOD_ITEM&&focus<VOD_ITEM+vod_size){
    v21_foco_salvar(position);
    int seen=0;for(int i=0;i<num_focus;i++)seen|=next_focus[i]==focus;
    if(!seen)reg_focus(focus,v21_x0,V21_FILA_Y,V21_CARTAO_W,V21_MOLDURA_H);
  }
  control_count=vod_size;
  return 1;
}

/* --- V-19/V-19S (RLIVo/emibU): o VOD atras da Folha Fontes ---------------
 * A folha e a de streams.c (stream_folha_vod: BUAiF 760 px, VM13). A guia
 * pinta por baixo dela a cena do episodio em tela cheia (j8yxy), o veu de
 * foco (mRh9S), a navegacao a 0,45 sem alvos (tsLfg) e o contexto a 0,55
 * (u1RiAe). VM13: veu e contexto entram em 180 ms ease-out e cruzam com a
 * pagina de origem; no Reduzido, em 120 ms lineares. */
typedef struct{int kind;char kick[96],nome[160],linha[240],sinopse[600],cena[480];int cena_desfoca;}V21Fontes;
static V21Fontes v21_fv;
static float v21_fv_e,v21_fv_de;
static int v21_fv_alvo=-1;
static Uint32 v21_fv_desde;
void g5ui_fontes_vod(const G5Item *titulo,const G5Item *ep){
  if(!titulo)return;
  V21Fontes *f=&v21_fv;memset(f,0,sizeof *f);
  int lang=ajustes_idioma(),serie=titulo->kind==G5_SERIES&&ep;
  f->kind=titulo->kind;
  char kick[96];snprintf(kick,sizeof kick,"%s" V21_SEP "%s",i18n(titulo->kind==G5_SERIES?"Séries":"Filmes"),i18n("Escolher fonte"));
  idioma_maiusc_em(lang,f->kick,sizeof f->kick,kick);
  guia_nome_limpo(titulo->name,f->nome,sizeof f->nome);
  char ctx[320],te[32]="";
  if(serie){
    char t[48],e[48];snprintf(t,sizeof t,i18n("Temporada %d"),ep->season);snprintf(e,sizeof e,i18n("Episódio %d"),ep->episode);
    snprintf(te,sizeof te,i18n("T%d:E%d"),ep->season,ep->episode);
    snprintf(f->linha,sizeof f->linha,"%s · %s%s%s%s%s",t,e,ep->name[0]?" · ":"",ep->name,titulo->year[0]?" · ":"",titulo->year);
    snprintf(ctx,sizeof ctx,"%s · %s%s%s",f->nome,te,ep->name[0]?" · ":"",ep->name);
  }else{
    char dur[32];v21_duracao(titulo->duration,dur,sizeof dur);
    const char *partes[3]={titulo->year,titulo->genre,dur};
    for(int i=0;i<3;i++)if(partes[i][0]){size_t n=strlen(f->linha);snprintf(f->linha+n,sizeof f->linha-n,"%s%s",n?" · ":"",partes[i]);}
    snprintf(ctx,sizeof ctx,"%s%s%s",f->nome,titulo->year[0]?" · ":"",titulo->year);
  }
  snprintf(f->sinopse,sizeof f->sinopse,"%s",serie&&ep->plot[0]?ep->plot:titulo->plot);
  if(titulo->backdrop[0])snprintf(f->cena,sizeof f->cena,"%s",titulo->backdrop);
  else if(titulo->poster[0]){snprintf(f->cena,sizeof f->cena,"%s",titulo->poster);f->cena_desfoca=1;}
  /* «termina às»: do ponto de retomada (prog_por_chave) ou, sem registro, a
   * duracao do provedor (episodio, senao o titulo). Sem duracao, nada. */
  char compl[64]="";double resto=0;ProgRegistro r;
  if(v21_registro(titulo,serie?ep->season:0,serie?ep->episode:0,&r)&&!v21_concluido(&r)&&r.posSeg>0)resto=r.durSeg-r.posSeg;
  else{int min=serie&&ep->duration>0?ep->duration:titulo->duration;resto=min*60.0;}
  if(resto>=60){char h[24];hora_tela_t(h,sizeof h,time(NULL)+(time_t)resto);snprintf(compl,sizeof compl,i18n("termina às %s"),h);}
  stream_folha_nome(f->nome);
  stream_folha_contexto(ctx);
  stream_folha_vod(1,compl);
  stream_folha_abrir();
}
/* Escolha manual de fonte (Ajustes) num titulo que o Guia mandou tocar: a
 * folha do player abre no modo VOD com o contexto do titulo. 0 = nao era. */
int g5ui_fontes_vod_atual(void){
  if(!v21_toca_ok||restricted(&v21_toca_tit)||(v21_toca_tem_ep&&restricted(&v21_toca_ep)))return 0;
  g5ui_fontes_vod(&v21_toca_tit,v21_toca_tem_ep?&v21_toca_ep:NULL);
  return 1;
}
static float v21_fv_passo(void){
  int alvo=stream_folha_vod_ativa()&&stream_folha_aberta();
  Uint32 agora=SDL_GetTicks();
  if(alvo!=v21_fv_alvo){v21_fv_de=v21_fv_e;v21_fv_alvo=alvo;v21_fv_desde=agora;}
  int red=v21_reduzido();
  double dt_ms=(double)(agora-v21_fv_desde);
  float k=red?(float)f05_reduzido_alfa(dt_ms):(float)f05_bez_y(f05_sat(dt_ms/180.0),0.0,0.0,0.58,1.0);
  v21_fv_e=v21_fv_de+((float)alvo-v21_fv_de)*k;
  if(!alvo&&v21_fv_e<=.002f)v21_fv_e=0;
  return v21_fv_e;
}
static void v21_fontes_fundo(void){
  float e=v21_fv_passo();
  if(e<=.002f)return;
  const V21Fontes *f=&v21_fv;
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  float og=gfx_opacidade_grupo;
  gd_cor(tela,0,NV_C_BG_NEUTRAL,e);
  if(f->cena[0]){
    GLuint t=f->cena_desfoca?tex_obter_larg(f->cena,320):tex_obter_larg(f->cena,1280);
    if(t&&f->cena_desfoca&&ajustes_vidro()){GLuint b=gfx_desfocado(t,f->cena);if(b)t=b;}
    float asp=tex_aspecto(f->cena);if(asp<=0)asp=16.0f/9.0f;
    if(t)gfx_arte_cover(tela,t,asp,0,0,e);
  }
  gfx_opacidade_grupo=og*e;
  {const float p[3]={0,.55f,1};
   const unsigned c[3]={v21_alfa(NV_C_BG_NEUTRAL,.922f),v21_alfa(NV_C_BG_NEUTRAL,.702f),v21_alfa(NV_C_BG_NEUTRAL,.851f)};
   gfx_degrade(tela,0,1,3,p,c);}
  gfx_opacidade_grupo=og*e*.45f;
  gd_cab_fundo=1;v21_cabecalho();gd_cab_fundo=0;
  gfx_opacidade_grupo=og*e*.55f;
  {int lang=ajustes_idioma();(void)lang;
   float x=V21_M,y=164;
   v21_trk(NV_TXT_MIN_SIZE,NV_TXT_MIN_WEIGHT,f->kick,NV_C_GLASS_FG_62,x,y,v21_caixa(NV_TXT_MIN_SIZE),0,1);
   y+=v21_caixa(NV_TXT_MIN_SIZE)+14;
   v21_tx(NV_TXT_DISPLAY_SIZE,NV_TXT_DISPLAY_WEIGHT,f->nome,NV_C_TEXT_PRIMARY,x,y,920);
   y+=v21_caixa(NV_TXT_DISPLAY_SIZE)+14;
   if(f->linha[0]){v21_tx(NV_TXT_BODY_L_SIZE,NV_TXT_BODY_L_WEIGHT,f->linha,NV_C_GLASS_FG_88,x,y,920);y+=v21_caixa(NV_TXT_BODY_L_SIZE)+14;}
   if(f->sinopse[0]){
     float lh=NV_TXT_BODY_SIZE*1.4f;
     txt_bloco_bruto(txt_papel_vod(NV_TXT_BODY_SIZE,NV_TXT_BODY_WEIGHT),f->sinopse,GFX_TOK_BYTES(NV_C_GLASS_FG_66),x,y+(lh-v21_caixa(NV_TXT_BODY_SIZE))*.5f,760,lh,GFX_TOK_A(NV_C_GLASS_FG_66),3);
   }}
  gfx_opacidade_grupo=og;
}
void g5ui_fontes_vod_fundo(void){v21_fontes_fundo();}

/* --- V-21/V-21S (rUESx/oHP3Y): Biblioteca Kids dedicada (jHPjx, item 40) --
 * O perfil Kids entra no VOD por esta tela (g5ui_open). Barra superior com
 * Voltar (i6mpH3), seletor Filmes | Series (QCYVt) e a capsula D21 (inTkf,
 * previa: nao); cabecalho Kids; painel de detalhe 452 x 846 a esquerda e a
 * grade de 5 colunas (234 x 351, vao 32, fileiras a 28) a direita. Sem
 * Fontes, PIN nem nota adulta; «Categorias» abre o catalogo com a lateral
 * (V-11). VM15 (d9VN1): entrada na mola de chegar, painel -20 -> 0 e grade
 * 0 -> 1; foco 1,00 -> 1,08 na mola do foco com $flow00-shadow e sem
 * contorno; no detalhe a arte cruza em 160 ms e a letra troca; rajada cancela o
 * crossfade, poe 1,08 direto e o fundo espera 120 ms. Reduzido: sem
 * deslocamento nem interpolacao de escala; detalhe (e fundo) em 100 ms. */
#define V21K_MAX 512
#define V21K_VOLTAR 880
#define V21K_FILMES 881
#define V21K_SERIES 882
#define V21K_BUSCAR 883
#define V21K_CATEG 884
#define V21K_ASSISTIR 885
#define V21K_TOPO_Y 35.0f        /* pilulas de 56 na barra y31 h64 */
#define V21K_CAB_CY 142.0f       /* cabecalho y118 h48 */
#define V21K_PAINEL_X 48.0f
#define V21K_PAINEL_Y 186.0f
#define V21K_PAINEL_W 452.0f
#define V21K_PAINEL_H 846.0f
#define V21K_GRADE_X 540.0f      /* 48 + 452 + 28 + padding 12 */
#define V21K_GRADE_Y 202.0f      /* 186 + padding 16 */
#define V21K_COLS 5
#define V21K_CW 234.0f
#define V21K_CH 351.0f
#define V21K_CVAO 32.0f
#define V21K_FVAO 28.0f
#define V21K_ESCALA .08f
#define V21K_ENTRA_MS 480.0f   /* onde a mola de chegar ja assentou */
#define V21K_CRUZA_MS 160.0f
#define V21K_DET_MS 400.0f     /* a troca inteira do detalhe */
#define V21K_REDUZ_MS 100.0f
#define V21K_RAJADA_MS 120u
static int v21k_lista[V21K_MAX],v21k_n;     /* posicoes de vod_order na grade */
static unsigned long long v21k_assin;
static float v21k_f[V21K_MAX];              /* luz do foco por cartao (0..1) */
static float v21k_forma[V21K_MAX],v21k_forma_v[V21K_MAX];   /* e o tamanho */
static int v21k_ativo,v21k_heroi;
static Uint32 v21k_desde,v21k_ult_tecla;
static int v21k_rajada;
static float v21k_rol,v21k_rol_v;
static int v21k_det_de=-1,v21k_det_para=-1;static float v21k_det_t=1;
static int v21k_bg_de=-1,v21k_bg_para=-1,v21k_bg_alvo=-1;static float v21k_bg_t=1;static Uint32 v21k_bg_ms;
static float v21k_fila_passo(void){return V21K_CH+24+v21_caixa(NV_TXT_BODY_SIZE)+V21K_FVAO;}
static unsigned v21k_acento(float a){
  float r,g,b;ajustes_acento(&r,&g,&b);
  return ((unsigned)(r*255.0f+.5f)<<24)|((unsigned)(g*255.0f+.5f)<<16)|((unsigned)(b*255.0f+.5f)<<8)|(unsigned)(a*255.0f+.5f);
}
/* O acento do perfil a 45% do branco (#F790D6 para o rosa padrao): progresso
 * sobre a arte (V-10b). */
static unsigned v21_acento_claro(void){
  float r,g,b;ajustes_acento(&r,&g,&b);
  r+=(1-r)*.45f;g+=(1-g)*.45f;b+=(1-b)*.45f;
  return ((unsigned)(r*255.0f+.5f)<<24)|((unsigned)(g*255.0f+.5f)<<16)|((unsigned)(b*255.0f+.5f)<<8)|255u;
}
static void v21k_montar(void){
  vod_filter();
  unsigned long long s=(unsigned long long)vod_size*1000003ull+vod_revision*31ull+(unsigned)v21k_series*7ull+(unsigned)count;
  for(int p=0;p<vod_size&&p<64;p++)s=s*33+(unsigned)(vod_order[p]+1);
  if(s==v21k_assin)return;
  v21k_assin=s;
  int antes=v21k_n>0&&v21k_heroi<v21k_n?v21k_lista[v21k_heroi]:-1;
  v21k_n=0;
  for(int p=0;p<vod_size&&v21k_n<V21K_MAX;p++){
    if(vod_order[p]<0)continue;
    G5Item *it=vod_item(vod_order[p]);if(!it||it->kind!=(v21k_series?G5_SERIES:G5_MOVIE))continue;
    int dup=0;
    for(int i=0;i<v21k_n&&!dup;i++){G5Item *o=vod_item(vod_order[v21k_lista[i]]);dup=o&&!strcmp(o->id,it->id)&&!strcmp(o->source,it->source);}
    if(!dup){v21k_f[v21k_n]=v21k_forma[v21k_n]=v21k_forma_v[v21k_n]=0;v21k_lista[v21k_n++]=p;}
  }
  v21k_heroi=0;
  for(int i=0;i<v21k_n;i++)if(v21k_lista[i]==antes)v21k_heroi=i;
}
static int v21k_idx(int id){
  if(id<VOD_ITEM)return -1;
  for(int i=0;i<v21k_n;i++)if(VOD_ITEM+v21k_lista[i]==id)return i;
  return -1;
}
static G5Item *v21k_item(int i){return i>=0&&i<v21k_n?vod_item(vod_order[v21k_lista[i]]):NULL;}
static int v21k_foc(int id){return nav<0&&focus==id&&!sem_foco;}
static float v21k_ff(int id){return v21_ff_de(gv_ff_dono(id),id,v21k_foc(id));}
/* Nome do cartao: o titulo limpo; se nao cabe, o trecho antes dos dois
 * pontos (prancha: «Academia Unicornio»). */
static const char *v21k_nome_cartao(const G5Item *it,char *dst,size_t cap,int corpo,int peso){
  const char *t=guia_nome_limpo(it->name,dst,cap);
  if(v21_larg(corpo,peso,t)<=V21K_CW)return t;
  char *dp=strstr(dst,": ");if(dp&&dp>dst)*dp=0;
  return dst;
}
/* Pilula i6mpH3 (56, padding 16, icone 19, vao 8). */
static float v21k_pilula_w(const char *icone,const char *t,float f){
  return 16+(icone?19+8:0)+v21_larg_f(NV_TXT_BODY_L_SIZE,NV_TXT_BODY_L_WEIGHT,NV_TXT_TITLE_WEIGHT,t,f)+16;
}
static float v21k_pilula(int id,const char *icone,const char *t,float x,float y){
  int vidro=ajustes_vidro();float f=v21k_ff(id);
  float w=v21k_pilula_w(icone,t,f);GfxRect r={x,y,w,56};
  GfxTransforma pose=v21_ini(gv_ff_dono(id),id,v21k_foc(id),r,MOVF_BOTAO,f,1);
  unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,gd_tinta_foco(),gv_ff_tinta(f));
  if(f<1)v21_cor(r,28,vidro?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
  plrui_pilula_foco(r,f);
  float tx=x+16;
  if(icone){v21_solto_icone(icone,tx,y+(56-19)*.5f,19,ink);tx+=19+8;}
  v21_tx(NV_TXT_BODY_L_SIZE,f>.5f?NV_TXT_TITLE_WEIGHT:NV_TXT_BODY_L_WEIGHT,t,ink,tx,y+(56-v21_caixa(NV_TXT_BODY_L_SIZE))*.5f,w);
  gfx_transforma_por(pose);
  v21_alvo(id,r);
  return w;
}
/* Seletor segmentado QCYVt: trilho 56 (padding 4, vao 4), segmento 48
 * (padding 18, icone 18, vao 8); o ativo em seg-on e peso 700. */
static float v21k_seg_w(const char *t,float on,float f){return 18+18+8+v21_larg_f(NV_TXT_BODY_L_SIZE,NV_TXT_BODY_WEIGHT,NV_TXT_TITLE_WEIGHT,t,fmaxf(on,f))+18;}
static float v21k_seletor(float x,float y){
  static const char tipo;
  int vidro=ajustes_vidro();
  const char *t[2]={i18n("Filmes"),i18n("Séries")};const char *ic[2]={"aj_film","aj_tv-minimal-play"};int ids[2]={V21K_FILMES,V21K_SERIES};
  float ws[2],on[2],fo[2];for(int i=0;i<2;i++){on[i]=v21_ff_de(&tipo,i,v21k_series==i);fo[i]=v21k_ff(ids[i]);ws[i]=v21k_seg_w(t[i],on[i],fo[i]);}
  float w=4+ws[0]+4+ws[1]+4;
  v21_cor((GfxRect){x,y,w,56},28,vidro?NV_C_GLASS_SEG:NV_C_SOLID_SEG,1);
  float sx=x+4;
  for(int i=0;i<2;i++){
    float f=fo[i],v=gv_ff_tinta(f);GfxRect r={sx,y+4,ws[i],48};
    /* 4 px de folga no trilho: o segmento cresce ate a borda dele. */
    GfxTransforma pose=v21_ini(gv_ff_dono(ids[i]),ids[i],v21k_foc(ids[i]),r,fminf(MOVF_BOTAO,1+8.0f/fmaxf(ws[i],1)),f,0);
    unsigned ci=gd_mistura(gd_mistura(NV_C_GLASS_FG_55,NV_C_TEXT_PRIMARY,on[i]),gd_tinta_foco(),v);
    unsigned ct=gd_mistura(gd_mistura(NV_C_GLASS_FG_66,NV_C_TEXT_PRIMARY,on[i]),gd_tinta_foco(),v);
    if(on[i]>0&&f<1)v21_cor(r,24,vidro?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,on[i]);
    plrui_pilula_foco(r,f);
    gd_icone(ic[i],sx+18,r.y+15,18,ci);
    v21_tx(NV_TXT_BODY_L_SIZE,fmaxf(on[i],f)>.5f?NV_TXT_TITLE_WEIGHT:NV_TXT_BODY_WEIGHT,t[i],ct,sx+18+18+8,r.y+(48-v21_caixa(NV_TXT_BODY_L_SIZE))*.5f,ws[i]);
    gfx_transforma_por(pose);
    v21_alvo(ids[i],r);
    sx+=ws[i]+4;
  }
  return w;
}
/* Arte de cena de um titulo: o backdrop, senao o poster desfocado. */
static GLuint v21k_cena(const G5Item *it,float larg,float *asp){
  if(!it)return 0;
  const char *p=it->backdrop[0]?it->backdrop:it->poster;
  if(!p[0])return 0;
  GLuint t=tex_obter_larg(p,it->backdrop[0]?larg:320);
  if(t&&!it->backdrop[0]&&ajustes_vidro()){GLuint b=gfx_desfocado(t,p);if(b)t=b;}
  *asp=tex_aspecto(p);if(*asp<=0)*asp=16.0f/9.0f;
  return t;
}
static float v21k_ms(void){return v21_reduzido()?V21K_REDUZ_MS:V21K_CRUZA_MS;}
/* Fundo ambiente (JPvGm + yxacf): a cena do titulo focado a 0,24 em
 * 1920 x 760 e o veu vertical 50% -> 80% (0,45) -> 100% (0,78). A troca
 * espera 120 ms de foco parado e cruza no tempo do detalhe. */
static void v21k_topo(void){
  v21_ctx_checar();
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  if(!v21k_ativo){
    v21k_ativo=1;v21k_desde=SDL_GetTicks();vod_sidebar=0;gv_side=0;
    v21k_assin=0;v21k_n=0;v21k_rol=v21k_rol_v=0;v21k_det_de=v21k_det_para=-1;v21k_det_t=1;
    v21k_bg_de=v21k_bg_para=v21k_bg_alvo=-1;v21k_bg_t=1;
  }
  v21k_montar();
  Uint32 agora=SDL_GetTicks();
  int alvo=v21k_n?v21k_lista[v21k_heroi]:-1;
  if(alvo!=v21k_bg_alvo){v21k_bg_alvo=alvo;v21k_bg_ms=agora;}
  if(v21k_bg_alvo!=v21k_bg_para&&(v21k_bg_para<0||agora-v21k_bg_ms>=V21K_RAJADA_MS||v21_capturar_cena)){
    v21k_bg_de=v21k_bg_t>=.5f?v21k_bg_para:v21k_bg_de;v21k_bg_para=v21k_bg_alvo;v21k_bg_t=v21k_bg_de<0?1:0;
  }
  v21k_bg_t=fminf(1,v21k_bg_t+gv_dt*1000.0f/v21k_ms());
  gd_cor(tela,0,NV_C_BG_NEUTRAL,1);
  GfxRect amb={0,0,NV_TELA_W,760};
  int camadas[2]={v21k_bg_de,v21k_bg_para};float alfas[2]={1-v21k_bg_t,v21k_bg_t};
  for(int c=0;c<2;c++){
    if(camadas[c]<0||camadas[c]>=vod_size||alfas[c]<=.002f||vod_order[camadas[c]]<0)continue;
    float asp;GLuint t=v21k_cena(vod_item(vod_order[camadas[c]]),1280,&asp);
    if(t)gfx_arte_cover(amb,t,asp,0,0,.24f*alfas[c]);
  }
  {const float p[3]={0,.45f,.78f};
   const unsigned c[3]={v21_alfa(NV_C_BG_NEUTRAL,.5f),v21_alfa(NV_C_BG_NEUTRAL,.8f),v21_alfa(NV_C_BG_NEUTRAL,1)};
   gfx_degrade(tela,0,0,3,p,c);}
}
/* Painel de detalhe (BDEyt): cena 404 x 227, sobretitulo, titulo em ate 2
 * linhas, metadados, sinopse e a origem do catalogo; o botao fica de fora
 * do crossfade. */
/* `arte` cruza sem vazio; `a` e a letra, que sobe `dy` ao chegar. */
static void v21k_detalhe(const G5Item *h,float px,float arte,float a,float dy){
  if(!h||(a<=.002f&&arte<=.002f))return;
  int vidro=ajustes_vidro(),lang=ajustes_idioma();
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*arte;
  float x=px+24,y=V21K_PAINEL_Y+24,w=V21K_PAINEL_W-48;
  {GfxRect r={x,y,w,227};float asp;GLuint t=v21k_cena(h,640,&asp);
   if(t)gfx_arte_cover(r,t,asp,NV_R_CARD,0,1);else v21_cor(r,NV_R_CARD,vidro?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
   v21_borda(r,NV_R_CARD,1,NV_C_STROKE_SOFT,1);}
  y+=227+16;
  gfx_opacidade_grupo=og*a;
  GfxTransforma tr=gfx_transforma_ler();if(dy!=0)gfx_transformar_sobre(0,0,1,0,dy);
  {char kick[200],up[256];
   const char *gen=h->genre[0]?h->genre:vod_category(h->group);
   char g1[64];snprintf(g1,sizeof g1,"%s",gen);{char *v=strpbrk(g1,",/");if(v)*v=0;}
   snprintf(kick,sizeof kick,"%s%s%s",i18n(h->kind==G5_SERIES?"Séries":"Filmes"),g1[0]?V21_SEP:"",g1);
   idioma_maiusc_em(lang,up,sizeof up,kick);
   v21_tx(NV_TXT_MIN_SIZE,NV_TXT_MIN_WEIGHT,up,NV_C_GLASS_FG_62,x,y,w);
   y+=v21_caixa(NV_TXT_MIN_SIZE)+16;}
  {char nome[160];const char *t=guia_nome_limpo(h->name,nome,sizeof nome);
   float lh=NV_TXT_TITLE_SIZE*1.2f;
   y+=txt_bloco_bruto(txt_papel_vod(NV_TXT_TITLE_SIZE,NV_TXT_TITLE_WEIGHT),t,GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),x,y+(lh-v21_caixa(NV_TXT_TITLE_SIZE))*.5f,w,lh,GFX_TOK_A(NV_C_TEXT_PRIMARY),2)+16;}
  {float cy=y+15,mx=x;
   if(h->rating[0]&&strcmp(h->rating,"0")&&strcmp(h->rating,"0.0")){
     char nota[16];snprintf(nota,sizeof nota,"%s",h->rating);idioma_decimal_texto(nota,lang);
     float bw=10+14+6+v21_larg(NV_TXT_CAPTION_SIZE,NV_TXT_MIN_WEIGHT,nota)+10;GfxRect r={mx,cy-15,bw,30};
     v21_cor(r,NV_R_BADGE,vidro?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
     v21_borda(r,NV_R_BADGE,1,NV_C_STROKE_SOFT,1);
     gd_icone("aj_star",mx+10,cy-7,14,NV_C_GOLD);
     v21_tx(NV_TXT_CAPTION_SIZE,NV_TXT_MIN_WEIGHT,nota,NV_C_TEXT_PRIMARY,mx+30,cy-v21_caixa(NV_TXT_CAPTION_SIZE)*.5f,80);
     mx+=bw+10;
   }
   char ficha[96]="",dur[32];v21_duracao(h->duration,dur,sizeof dur);
   if(h->kind==G5_SERIES)dur[0]=0;
   const char *partes[2]={h->year,dur};
   for(int i=0;i<2;i++)if(partes[i][0]){size_t n=strlen(ficha);snprintf(ficha+n,sizeof ficha-n,"%s%s",n?V21_SEP:"",partes[i]);}
   if(ficha[0])mx+=v21_tx(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,ficha,NV_C_GLASS_FG_88,mx,cy-v21_caixa(NV_TXT_CAPTION_SIZE)*.5f,w-(mx-x))+10;
   char idade[16]="";if(h->age>0)snprintf(idade,sizeof idade,i18n("%d+"),h->age);else if(h->age==0)snprintf(idade,sizeof idade,"%s",i18n("L"));
   const char *tags[2]={idade,gv_quali(h->name)};
   for(int i=0;i<2;i++)if(tags[i][0]){
     float tw=8+v21_larg(NV_TXT_MIN_SIZE,NV_TXT_MIN_WEIGHT,tags[i])+8;GfxRect r={mx,cy-13,tw,26};
     v21_cor(r,NV_R_BADGE,vidro?NV_C_GLASS_INFO:NV_C_SOLID_INFO,1);
     v21_borda(r,NV_R_BADGE,1,NV_C_STROKE_SOFT,1);
     v21_tx(NV_TXT_MIN_SIZE,NV_TXT_MIN_WEIGHT,tags[i],NV_C_GLASS_FG_88,mx+8,cy-v21_caixa(NV_TXT_MIN_SIZE)*.5f,tw);
     mx+=tw+10;
   }
   y+=30+16;}
  float bt=V21K_PAINEL_Y+V21K_PAINEL_H-24-54,oy=bt-16-v21_caixa(NV_TXT_CAPTION_SIZE);
  if(h->plot[0]){
    float lh=NV_TXT_BODY_SIZE*1.4f;int linhas=(int)((oy-16-y)/lh);if(linhas>8)linhas=8;
    if(linhas>0)txt_bloco_bruto(txt_papel_vod(NV_TXT_BODY_SIZE,NV_TXT_BODY_WEIGHT),h->plot,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y+(lh-v21_caixa(NV_TXT_BODY_SIZE))*.5f,w,lh,GFX_TOK_A(NV_C_GLASS_FG_88),linhas);
  }
  {char o[200];snprintf(o,sizeof o,"%s",draft.name[0]?draft.name:i18n("Do seu IPTV"));
   if(h->ext[0]){size_t n=strlen(o);snprintf(o+n,sizeof o-n,"%s",V21_SEP);n=strlen(o);for(const char *s=h->ext;*s&&n+1<sizeof o;s++)o[n++]=(char)toupper((unsigned char)*s);o[n]=0;}
   float cy=oy+v21_caixa(NV_TXT_CAPTION_SIZE)*.5f;
   gd_icone("aj_tv",x,cy-8,16,NV_C_GLASS_FG_45);
   v21_tx(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,o,NV_C_GLASS_FG_55,x+16+8,oy,w-24);}
  gfx_transforma_por(tr);gfx_opacidade_grupo=og;
}
static void v21k_painel(float dx){
  int vidro=ajustes_vidro();
  float px=V21K_PAINEL_X+dx;
  GfxRect r={px,V21K_PAINEL_Y,V21K_PAINEL_W,V21K_PAINEL_H};
  gfx_sombra_caixa(r,NV_R_ISLAND,0,12,32,NV_C_FLOW00_SHADOW);
  gd_material(r,NV_R_ISLAND,GFX_VIDRO_DENS_MODAL,1);
  v21_borda(r,NV_R_ISLAND,1,NV_C_STROKE_SOFT,1);
  /* Detalhe: a arte cruza em 160 ms, a letra velha sai em 80 e a nova sobe na mola do
   * texto (Reduzido: 100 ms). */
  int alvo=v21k_n?v21k_heroi:-1;
  if(alvo!=v21k_det_para){
    v21k_det_de=(v21k_rajada||v21k_det_t*V21K_DET_MS>=80)?v21k_det_para:v21k_det_de;
    v21k_det_para=alvo;v21k_det_t=v21k_det_de<0||v21_capturar_cena?1:0;
  }
  v21k_det_t=fminf(1,v21k_det_t+gv_dt*1000.0f/V21K_DET_MS);
  float dms=v21k_det_de==v21k_det_para||v21k_det_t>=1?1e3f:v21k_det_t*V21K_DET_MS,cruza=fminf(1,dms/v21k_ms());
  float entra=dms>=V21K_DET_MS?1:v21_reduzido()?cruza:anim_curva_mola(dms*.001f,(float)NV_MOTION_TEXT_W);
  if(cruza<1)v21k_detalhe(v21k_item(v21k_det_de),px,1-cruza,1-fminf(1,dms/80),0);
  v21k_detalhe(v21k_item(v21k_det_para),px,cruza,entra,plrTrocaDy(entra));
  if(!v21k_n)return;
  /* Assistir agora (yzclW): 404 x 54, chip em pilula, play 18 + Body L. */
  const char *t=i18n("Assistir agora");
  float f=v21k_ff(V21K_ASSISTIR);
  GfxRect b={px+24,V21K_PAINEL_Y+V21K_PAINEL_H-24-54,V21K_PAINEL_W-48,54};
  unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,gd_tinta_foco(),gv_ff_tinta(f));
  GfxTransforma pose=v21_ini(gv_ff_dono(V21K_ASSISTIR),V21K_ASSISTIR,v21k_foc(V21K_ASSISTIR),b,MOVF_BOTAO,f,1);
  if(f<1){v21_cor(b,27,vidro?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);v21_borda(b,27,1,NV_C_STROKE_SOFT,1);}
  plrui_pilula_foco(b,f);
  int peso=f>.5f?NV_TXT_TITLE_WEIGHT:NV_TXT_BODY_L_WEIGHT;
  float tw=18+10+v21_larg_f(NV_TXT_BODY_L_SIZE,NV_TXT_BODY_L_WEIGHT,NV_TXT_TITLE_WEIGHT,t,f),tx=b.x+(b.w-tw)*.5f;
  v21_solto_icone("aj_play",tx,b.y+18,18,ink);
  v21_tx(NV_TXT_BODY_L_SIZE,peso,t,ink,tx+28,b.y+(54-v21_caixa(NV_TXT_BODY_L_SIZE))*.5f,b.w);
  gfx_transforma_por(pose);
  v21_alvo(V21K_ASSISTIR,b);
}
/* Cartao da grade: repouso 234 x 351 com $stroke-soft e sombra (0,6,16);
 * foco em escala 1,08 a partir do centro, sombra (0,14,32), sem contorno,
 * nome em Body/700 $text-primary 24 abaixo (repouso: Caption $glass-fg-66 a 10). */
static void v21k_cartao(int i,float x,float topo){
  G5Item *it=v21k_item(i);if(!it)return;
  int id=VOD_ITEM+v21k_lista[i],alvo=v21k_foc(id);
  if(v21_reduzido()||(alvo&&v21k_rajada)||v21_capturar_cena){v21k_f[i]=v21k_forma[i]=(float)alvo;v21k_forma_v[i]=0;}
  else{
    v21k_f[i]=anim_mola(v21k_f[i],(float)alvo,gv_dt,(float)NV_MOTION_FOCUS_K);
    v21k_forma[i]=anim_foco_forma(&v21k_forma_v[i],v21k_forma[i],alvo,gv_dt);
  }
  float e=v21k_f[i];if(fabsf((float)alvo-e)<.004f)e=v21k_f[i]=(float)alvo;
  float s=1+V21K_ESCALA*v21k_forma[i],w=V21K_CW*s,h=V21K_CH*s;
  GfxRect r={x+(V21K_CW-w)*.5f,topo+(V21K_CH-h)*.5f,w,h};
  GfxTransforma pose=v21_ini(v21k_forma,id,alvo,r,1,e,0);
  gfx_sombra_caixa(r,NV_R_CARD,0,6+8*e,16+16*e,NV_C_FLOW00_SHADOW);
  GLuint tex=it->poster[0]?tex_obter_larg(it->poster,256):0;
  if(tex)gfx_arte_cover(r,tex,tex_aspecto(it->poster),NV_R_CARD,0,1);
  else{v21_cor(r,NV_R_CARD,ajustes_vidro()?NV_C_GLASS_CHIP:NV_C_SOLID_CHIP,1);
       gd_icone(it->kind==G5_SERIES?"aj_tv":"aj_film",r.x+r.w*.5f-24,r.y+r.h*.5f-24,48,NV_C_GLASS_FG_45);}
  v21_borda(r,NV_R_CARD,1,NV_C_STROKE_SOFT,1-e);
  if(alvo)foco_visto=1;
  char nome[160];
  {int s1=e>.5f;const char *n=v21k_nome_cartao(it,nome,sizeof nome,s1?NV_TXT_BODY_SIZE:NV_TXT_CAPTION_SIZE,s1?NV_TXT_TITLE_WEIGHT:NV_TXT_CAPTION_WEIGHT);
   v21_tx_cresce(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,NV_TXT_BODY_SIZE,NV_TXT_TITLE_WEIGHT,e,n,gd_mistura(NV_C_GLASS_FG_66,NV_C_TEXT_PRIMARY,e),x,topo+V21K_CH+10+14*e,V21K_CW);}
  gfx_transforma_por(pose);
  ponteiro_alvo(x,topo,V21K_CW,V21K_CH+40,point_focus,point_activate,id,0);
  reg_focus(id,x,topo,V21K_CW,V21K_CH);
}
static void v21k_grade(float a){
  int fi=v21k_idx(focus),fila=(fi>=0?fi:v21k_heroi)/V21K_COLS;
  float passo=v21k_fila_passo(),alvo=fmaxf(0,(float)(fila-1))*passo;
  if(v21_reduzido()||v21_capturar_cena){v21k_rol=alvo;v21k_rol_v=0;}
  else v21k_rol=gd_rolar(&v21k_rol_v,v21k_rol/passo,alvo/passo)*passo;
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*a;
  GfxRecorteAnt clip=gfx_recorte_dentro(V21K_PAINEL_X+V21K_PAINEL_W,172,NV_TELA_W-V21K_PAINEL_X-V21K_PAINEL_W,NV_TELA_H-172);
  /* O focado por ultimo: a escala 1,08 e a sombra passam por cima dos vizinhos. */
  for(int pass=0;pass<2;pass++)for(int i=0;i<v21k_n;i++){
    int foc=i==fi;if(foc!=pass)continue;
    float y=V21K_GRADE_Y+(float)(i/V21K_COLS)*passo-v21k_rol;
    if(y>NV_TELA_H||y+passo<172)continue;
    v21k_cartao(i,V21K_GRADE_X+(float)(i%V21K_COLS)*(V21K_CW+V21K_CVAO),y);
  }
  gfx_recorte_voltar(clip);
  gfx_opacidade_grupo=og;
}
/* Titulos liberados do outro tipo, pelos mesmos filtros da grade (g5ui_vod). */
static int v21k_liberados(int serie){
  for(int i=0;i<vod_data.count;i++){
    const VodRef *ref=&vod_data.refs[i];const VodRow *row=&vod_data.rows[ref->row];
    if((row->kind==G5_SERIES)!=serie||row->kind==G5_EPISODE||!group_allowed(row->name)||(rules.hide_adult&&adult_group(row->name)))continue;
    if(ref->json?!ltv_fonte_ligada("xt"):!item_source_on(&inventory[ref->item]))continue;
    G5Item *it=vod_item(i);if(it&&!restricted(it))return 1;
  }
  return 0;
}
/* Categoria do outro tipo que o vod_tick ainda vai pedir. */
static int v21k_pendente(int serie){
  if(!vod_lazy||vod_failed||(serie?!draft.series:!draft.movies))return 0;
  for(int r=0;r<vod_data.nrows;r++){
    const VodRow *row=&vod_data.rows[r];
    if((row->kind==G5_SERIES)!=serie||!group_allowed(row->name)||(rules.hide_adult&&adult_group(row->name)))continue;
    if(strspn(row->id,"0123456789")!=strlen(row->id)||!row->id[0])continue;
    int done=0;for(int i=0;i<vod_done_count[serie];i++)done|=!strcmp(vod_done[serie][i],row->id);
    if(!done)return 1;
  }
  return 0;
}
/* Corpo da pagina (page_draw). */
static void v21k_tela(void){
  int vidro=ajustes_vidro();(void)vidro;
  v21k_montar();
  /* Aba vazia com a outra liberada (ou ainda carregando): fica na Biblioteca
   * com o seletor e o estado vazio da aba. Nada liberado no todo: V-12. */
  if(!v21k_n&&!v21_carregando()&&!atomic_load(&busy)&&!v21k_liberados(!v21k_series)&&!v21k_pendente(!v21k_series)){go("vod-filmes");return;}
  int fi=v21k_idx(focus);
  int fixo=focus==V21K_VOLTAR||focus==V21K_FILMES||focus==V21K_SERIES||focus==V21K_BUSCAR||focus==V21K_CATEG||(focus==V21K_ASSISTIR&&v21k_n);
  if(nav<0&&fi<0&&!fixo)focus=v21k_n?VOD_ITEM+v21k_lista[v21k_heroi]:V21K_BUSCAR;
  fi=v21k_idx(focus);if(fi>=0)v21k_heroi=fi;
  /* VM15: entrada da tela. */
  float t=anim_clamp((float)(SDL_GetTicks()-v21k_desde)/(v21_reduzido()?V21K_REDUZ_MS:V21K_ENTRA_MS),0,1);
  if(v21_capturar_cena)t=1;
  float e=v21_reduzido()||t>=1?t:anim_chegar(t*V21K_ENTRA_MS*.001f);
  float dx=v21_reduzido()?0:-20*(1-e);
  /* Barra superior (xWAnE). */
  float x=48;
  x+=v21k_pilula(V21K_VOLTAR,"aj_arrow-left",i18n("Voltar"),x,V21K_TOPO_Y)+16;
  v21k_seletor(x,V21K_TOPO_Y);
  gd_capsula_desenhar();
  /* Cabecalho (p2HMsh): selo, Kids, contagem, escopo; Buscar e Categorias. */
  {float cy=V21K_CAB_CY;GfxRect s={48,cy-18,36,36};
   if(ajustes_vidro())v21_cor(s,18,v21k_acento(GFX_TOK_A(NV_C_ACCENT_BLOOM)),1);else v21_cor(s,18,NV_C_SOLID_CHIP,1);
   gd_icone("aj_sparkles",57,cy-9,18,v21k_acento(1));
   float hx=48+36+12;
   hx+=v21_tx(NV_TXT_TITLE_SIZE,NV_TXT_TITLE_WEIGHT,i18n("Kids"),NV_C_TEXT_PRIMARY,hx,cy-v21_caixa(NV_TXT_TITLE_SIZE)*.5f,400)+12;
   char conta[64];
   if(v21k_n)snprintf(conta,sizeof conta,i18n(v21k_n==1?"%d título":"%d títulos"),v21k_n);
   else snprintf(conta,sizeof conta,"%s",i18n(v21_carregando()||atomic_load(&busy)?"Carregando catálogo…":"Nenhum resultado"));
   hx+=v21_tx(NV_TXT_BODY_SIZE,NV_TXT_BODY_WEIGHT,conta,NV_C_GLASS_FG_55,hx,cy-v21_caixa(NV_TXT_BODY_SIZE)*.5f,500)+12;
   if(v21k_n){
     int idade=0;for(int i=0;i<v21k_n;i++){G5Item *it=v21k_item(i);if(it&&it->age>idade)idade=it->age;}
     char cl[16],esc[48];if(idade>0)snprintf(cl,sizeof cl,i18n("%d+"),idade);else snprintf(cl,sizeof cl,"%s",i18n("Livre"));
     snprintf(esc,sizeof esc,"·\xc2\xa0 %s",cl);
     v21_tx(NV_TXT_CAPTION_SIZE,NV_TXT_CAPTION_WEIGHT,esc,NV_C_GLASS_FG_45,hx,cy-v21_caixa(NV_TXT_CAPTION_SIZE)*.5f,300);
   }
   const char *tb=i18n("Buscar"),*tc=i18n("Categorias");
   float wc=v21k_pilula_w("aj_sliders-horizontal",tc,v21k_ff(V21K_CATEG)),wb=v21k_pilula_w("aj_search",tb,v21k_ff(V21K_BUSCAR));
   float rx=NV_TELA_W-48-wc;
   v21k_pilula(V21K_CATEG,"aj_sliders-horizontal",tc,rx,cy-28);
   v21k_pilula(V21K_BUSCAR,"aj_search",tb,rx-12-wb,cy-28);}
  if(v21k_n)v21k_painel(dx);
  v21k_grade(e);
  control_count=v21k_n;
}
/* Setas: ←/→ na fileira; ← na 1a coluna vai ao «Assistir agora»; ↑ da 1a
 * fileira sobe ao cabecalho e dali a barra; Voltar sai da Biblioteca. */
static void v21k_sair(void){v21k_ativo=0;gv_saida[0]=0;gv_voltar();}
static void v21k_ativar(int id){
  int i=v21k_idx(id);
  if(id==V21K_VOLTAR){v21k_sair();return;}
  if(id==V21K_FILMES||id==V21K_SERIES){v21k_series=id==V21K_SERIES;v21k_assin=0;focus=id;return;}
  if(id==V21K_BUSCAR){v21k_ativo=0;vod_return_focus=VOD_ITEM;go("vod-busca");input(5,"Buscar",query,0);return;}
  if(id==V21K_CATEG){v21k_ativo=0;catalog_group[0]=0;go(v21k_series?"vod-series":"vod-filmes");vod_return_focus=VOD_ITEM;vod_sidebar=1;focus=800;return;}
  if(id==V21K_ASSISTIR){
    if(!v21k_n)return;
    v21k_ativo=0;vod_select(v21k_lista[v21k_heroi]);
    if(!strcmp(screen,"vod-titulo")&&selected<count&&!restricted(&inventory[selected]))playing=1;
    return;
  }
  if(i>=0){v21k_ativo=0;vod_return_focus=id;vod_select(v21k_lista[i]);}
}
static int v21k_tecla(SDL_Keycode k,int repeat){
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){if(!repeat)v21k_sair();return 1;}
  if(k==SDLK_RETURN||k==SDLK_KP_ENTER){if(!repeat)v21k_ativar(focus);return 1;}
  if(k==SDLK_TAB)return 1;   /* sem a navegacao do Guia nesta tela */
  if(k!=SDLK_UP&&k!=SDLK_DOWN&&k!=SDLK_LEFT&&k!=SDLK_RIGHT)return 0;
  Uint32 agora=SDL_GetTicks();
  v21k_rajada=repeat||agora-v21k_ult_tecla<V21K_RAJADA_MS;v21k_ult_tecla=agora;
  int i=v21k_idx(focus),ult=v21k_n?VOD_ITEM+v21k_lista[v21k_heroi]:V21K_BUSCAR;
  if(i>=0){
    int col=i%V21K_COLS;
    if(k==SDLK_LEFT){if(col>0)focus=VOD_ITEM+v21k_lista[i-1];else focus=V21K_ASSISTIR;}
    else if(k==SDLK_RIGHT){if(col<V21K_COLS-1&&i+1<v21k_n)focus=VOD_ITEM+v21k_lista[i+1];}
    else if(k==SDLK_UP){if(i>=V21K_COLS)focus=VOD_ITEM+v21k_lista[i-V21K_COLS];else focus=V21K_BUSCAR;}
    else{int n=i+V21K_COLS;if(n>=v21k_n&&(i/V21K_COLS)<(v21k_n-1)/V21K_COLS)n=v21k_n-1;if(n<v21k_n)focus=VOD_ITEM+v21k_lista[n];}
    i=v21k_idx(focus);if(i>=0)v21k_heroi=i;
    return 1;
  }
  switch(focus){
    case V21K_ASSISTIR:if(k==SDLK_RIGHT)focus=ult;else if(k==SDLK_UP)focus=V21K_VOLTAR;break;
    case V21K_BUSCAR:if(k==SDLK_RIGHT)focus=V21K_CATEG;else if(k==SDLK_DOWN)focus=ult;else if(k==SDLK_UP)focus=v21k_series?V21K_SERIES:V21K_FILMES;break;
    case V21K_CATEG:if(k==SDLK_LEFT)focus=V21K_BUSCAR;else if(k==SDLK_DOWN)focus=ult;else if(k==SDLK_UP)focus=v21k_series?V21K_SERIES:V21K_FILMES;break;
    case V21K_VOLTAR:if(k==SDLK_RIGHT)focus=V21K_FILMES;else if(k==SDLK_DOWN)focus=V21K_BUSCAR;break;
    case V21K_FILMES:if(k==SDLK_LEFT)focus=V21K_VOLTAR;else if(k==SDLK_RIGHT)focus=V21K_SERIES;else if(k==SDLK_DOWN)focus=V21K_BUSCAR;break;
    case V21K_SERIES:if(k==SDLK_LEFT)focus=V21K_FILMES;else if(k==SDLK_DOWN)focus=V21K_BUSCAR;break;
    default:focus=ult;break;
  }
  return 1;
}

/* --- Despacho VOD extraido mecanicamente de src/guiav5ui.c --- */
static void vod_navigate(SDL_Keycode k){
  /* Estados do catalogo (V-15, V-17, V-18) e campo de busca (804): tratados
   * antes de indexar vod_layout (guarda contra catalogo vazio). */
  int acao=v21_acao_estado(),cap0=!strcmp(screen,"vod-series")?812:811;
  if(focus==804){
    if(k==SDLK_UP)nav=3;
    else if(k==SDLK_DOWN){
      if(v21_tem_titulo())focus=vod_item_focus(vod_return_focus);
      else if(acao>0)focus=acao;
      else focus=cap0;
    }
    return;
  }
  if(acao>0&&focus==acao){
    if(k==SDLK_UP)focus=(acao==V21_ID_LIMPAR&&!strcmp(screen,"vod-busca"))?804:cap0;
    return;
  }
  /* Aviso de recarga (V-16): acima da capsula. */
  /* V-16: ↑ do poster vai direto a «Tentar novamente»; ↓ (ou Voltar) volta ao poster. */
  /* ←/→ do aviso entram na capsula (Filmes/Series ... Fontes): com o aviso o
   * cartao e a barra superior nao passam por ela, e sem esta rota o teclado e
   * o controle remoto ficavam sem «Fontes» do catalogo. */
  if(focus==810){if(k==SDLK_DOWN)focus=vod_item_focus(vod_return_focus);else if(k==SDLK_UP)nav=3;else if((k==SDLK_LEFT||k==SDLK_RIGHT)&&v21_aviso_recarga())focus=cap0;return;}
  /* Capsula de controles do horizonte (Fluxo 05 V-01): Filmes, Series, Buscar,
   * Categorias, Fontes. ← no inicio (811) abre a lateral. Kids: sem Fontes (803). */
  {static const int caps[5]={811,812,813,814,803};int nc=rules.kids?4:5,ci=-1;for(int i=0;i<nc;i++)if(caps[i]==focus)ci=i;
   if(ci>=0){
     if(k==SDLK_LEFT){
       if(ci==0){vod_return_focus=vod_item_focus(vod_return_focus);vod_sidebar=1;focus=800;nav=-1;}
       else focus=caps[ci-1];
     }else if(k==SDLK_RIGHT&&ci<nc-1)focus=caps[ci+1];
     else if(k==SDLK_DOWN){if(acao>0)focus=acao;else if(!acao&&vod_size>0)focus=vod_item_focus(vod_return_focus);}
     else if(k==SDLK_UP){if(v21_aviso_recarga())focus=810;else nav=3;}
     return;}}
  if(vod_rows<=0||vod_size<=0||!vod_layout){
    if(k==SDLK_UP)nav=3;
    else if(k==SDLK_DOWN&&acao>0)focus=acao;
    return;
  }
  int p=vod_position(),r=vod_row_at(p),col=p-vod_layout[r].start;
  if(focus<VOD_ITEM){if(k==SDLK_DOWN)focus=VOD_ITEM;else if(k==SDLK_UP)nav=3;return;}
  if(k==SDLK_UP&&r==0){vod_return_focus=focus;if(!strcmp(screen,"vod-busca"))focus=804;else if(v21_aviso_recarga())focus=810;else focus=!strcmp(screen,"vod-series")?812:811;return;}
  if(k==SDLK_UP||k==SDLK_DOWN){int next=r+(k==SDLK_DOWN?1:-1);if(next>=0&&next<vod_rows)focus=VOD_ITEM+vod_layout[next].start+(col<vod_layout[next].count?col:vod_layout[next].count-1);}
  else if(k==SDLK_RIGHT&&col+1<vod_layout[r].count)focus++;
  else if(k==SDLK_LEFT&&col>0)focus--;
  vod_return_focus=focus;vod_hero=vod_position();
}
static int v21_activate(int id){
  if(v21_cw_menu.ativo&&(id==V21_ID_CW_RETOMAR||id==V21_ID_CW_RECOMECAR)){
    v21_cw_menu_executar(id==V21_ID_CW_RECOMECAR);return 1;
  }
  if(rules.kids&&(id==803||id==806||id==V21_ID_ADD_FONTE))return 1;
  if(!strcmp(screen,"vod-titulo")){
    if(id==0&&selected<count&&!restricted(&inventory[selected]))playing=1;else if(id==2){if(pg_n)pg_voltar();else go(rules.kids?"vod-kids":"vod-filmes");}
    else if(id==V21_ID_CATEGORIAS){go("vod-filmes");vod_return_focus=VOD_ITEM;vod_sidebar=1;focus=800;}
    if(id!=V21_ID_FILMES&&id!=V21_ID_SERIES&&id!=V21_ID_BUSCAR&&id!=V21_ID_FONTES)return 1;
  }
  if(!strcmp(screen,"vod-serie-temporadas")){
    /* Pagina de serie (V-06..V-09): episodio toca; a pilula troca a temporada
     * e o foco fica nela enquanto carrega (V-07); 869 tenta de novo (V-08). */
    if(id>=V21_ID_EP&&id<V21_ID_EP+count&&episodes_mode){selected=id-V21_ID_EP;if(!restricted(&inventory[selected]))playing=1;return 1;}
    if(id>=V21_ID_TEMPORADA&&id<V21_ID_TEMPORADA+v21_nseasons){v21_serie_carregar(v21_seasons[id-V21_ID_TEMPORADA]);return 1;}
    if(id==V21_ID_DE_NOVO){v21_serie_carregar(selected_season);return 1;}
    if(id==2){int volta=vod_return_focus;if(pg_n)pg_voltar();else go("vod-series");
      if(v21_e_catalogo(screen)){focus=volta>=VOD_ITEM?volta:VOD_ITEM;nav=-1;}return 1;}
    if(id==V21_ID_CATEGORIAS){go("vod-series");vod_return_focus=VOD_ITEM;vod_sidebar=1;focus=800;return 1;}
    if(id!=V21_ID_FILMES&&id!=V21_ID_SERIES&&id!=V21_ID_BUSCAR&&id!=V21_ID_FONTES)return 1;
  }
  if(!strncmp(screen,"vod-",4)){
    if(id==810){guia_recarregar(0);vod_lazy=1;vod_failed=0;memset(vod_done_count,0,sizeof vod_done_count);source_loaded=0;
      if(draft.type==0)vod_begin();else{vod_refresh_stamp=catsnap_refresh_stamp(profile);action[0]=0;start(2);}return 1;}
    /* Capsula do horizonte (V-01 / Decisao D): aplica tipo sem empilhar
     * copias em pg_pilha e mantem o foco no botao da capsula. */
    if(id==811||id==812){
      const char *alvo=id==811?"vod-filmes":"vod-series";
      v21_restaurar_catalogo();catalog_group[0]=0;
      vod_return_focus=VOD_ITEM;vod_hero=0;vod_scroll=vod_scroll_v=0;v21_foco_id.ok=0;
      if(!strcmp(screen,"vod-filmes")||!strcmp(screen,"vod-series"))snprintf(screen,sizeof screen,"%s",alvo);
      else go(alvo);
      focus=id;nav=-1;return 1;
    }
    if(id==813||id==802){
      if(strcmp(screen,"vod-busca")){
        snprintf(v21_busca_origem,sizeof v21_busca_origem,"%s",v21_e_catalogo(screen)?screen:(rules.kids?"vod-kids":"vod-filmes"));
        snprintf(v21_busca_grupo,sizeof v21_busca_grupo,"%s",catalog_group);
        v21_busca_foco=vod_item_focus(vod_return_focus);
      }
      vod_sidebar=0;vod_return_focus=vod_item_focus(vod_return_focus);
      go("vod-busca");focus=804;nav=-1;input(5,"Buscar",query,0);return 1;
    }
    if(id==814){vod_return_focus=vod_item_focus(vod_return_focus);vod_sidebar=1;focus=800;nav=-1;return 1;}
    if(id==804){input(5,"Buscar",query,0);return 1;}
    /* V-17: Limpar busca apaga o termo e foca o campo 804 SEM abrir teclado. */
    if(id==V21_ID_LIMPAR){query[0]=0;v21_v17_q[0]=0;focus=804;nav=-1;return 1;}
    if(id==800){v21_restaurar_catalogo();catalog_group[0]=0;go("vod-filmes");}
    else if(id==801){v21_restaurar_catalogo();catalog_group[0]=0;go("vod-series");}
    else if(id==803)go("fontes-gerenciar");
    else if(id==805){catalog_group[0]=0;focus=VOD_ITEM;}
    else if(id==806||id==V21_ID_ADD_FONTE)go("setup-tipo");
    else if(id>=820&&id<820+group_count){snprintf(catalog_group,sizeof catalog_group,"%s",groups[id-820]);focus=VOD_ITEM;}
    else if(id>=VOD_ITEM&&id<VOD_ITEM+vod_size)vod_select(id-VOD_ITEM);
    else if(query[0]){query[0]=0;focus=804;nav=-1;}
    else go("setup-tipo");
    if(id==800||id==801||id==805||(id>=820&&id<820+group_count)){
      vod_sidebar=0;focus=vod_return_focus=VOD_ITEM;vod_hero=0;vod_scroll=vod_scroll_v=0;v21_foco_id.ok=0;nav=-1;
    }
    return 1;
  }
  return 0;
}
static int v21_event(SDL_Keycode k,int repeat){
  if(strncmp(screen,"vod-",4))return 0;
  v21_ctx_checar();
  /* 1. Modal de escolha Retomar / Recomecar (V-10): camada mais alta. */
  if(v21_cw_menu.ativo){
    if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){if(!repeat)v21_cw_menu_fechar();return 1;}
    if(k==SDLK_UP||k==SDLK_LEFT){v21_cw_menu.foco=0;focus=V21_ID_CW_RETOMAR;return 1;}
    if(k==SDLK_DOWN||k==SDLK_RIGHT){v21_cw_menu.foco=1;focus=V21_ID_CW_RECOMECAR;return 1;}
    if((k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!repeat){v21_cw_menu_executar(v21_cw_menu.foco);return 1;}
    return 1;
  }
  /* 2. Biblioteca Kids dedicada (V-21). */
  if(!strcmp(screen,"vod-kids")&&nav<0&&v21k_tecla(k,repeat))return 1;
  int vod=strcmp(screen,"vod-titulo")&&strcmp(screen,"vod-serie-temporadas");
  /* 3. Lateral de categorias (V-03, V-11, VM4). */
  if(vod&&vod_sidebar&&(k==SDLK_RIGHT||k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE)){
    if(!repeat||k==SDLK_RIGHT){
      vod_sidebar=0;
      if(v21_tem_titulo())focus=vod_item_focus(vod_return_focus);
      else{int acao=v21_acao_estado();focus=acao>0?acao:V21_ID_BUSCAR;}
    }
    return 1;
  }
  if(vod&&vod_sidebar&&gv_arrow(k)){
    if(k==SDLK_UP||k==SDLK_DOWN){
      int ids[9],n=0,gidx[4],ng=v21_lado_grupos(gidx,4);
      ids[n++]=800;ids[n++]=801;ids[n++]=802;ids[n++]=805;
      for(int i=0;i<ng;i++)ids[n++]=820+gidx[i];
      if(!rules.kids)ids[n++]=806;
      for(int i=0;i<n;i++)if(ids[i]==focus){
        int next=i+(k==SDLK_UP?-1:1);
        if(next>=0&&next<n)focus=ids[next];
        else if(next<0){vod_sidebar=0;nav=3;}
        break;
      }
    }return 1;
  }
  if(vod)vod_filter();
  /* 4. ← no 1o cartao da fileira abre a lateral (guardado para catalogo vazio). */
  if(vod&&k==SDLK_LEFT&&!vod_sidebar&&nav<0&&vod_rows>0&&vod_size>0&&vod_layout&&
     focus>=VOD_ITEM&&focus<VOD_ITEM+vod_size&&vod_position()==vod_layout[vod_row_at(vod_position())].start){
    vod_return_focus=vod_item_focus(focus);vod_sidebar=1;focus=800;nav=-1;return 1;
  }
  /* 5. Voltar: ignora repeat, cancela espera pendente de VM3 e segue Decisao A. */
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){
    if(repeat)return 1;
    v21_cena_espera_canc=1;
    if(vod&&nav<0&&focus==810&&v21_aviso_recarga()){focus=vod_item_focus(vod_return_focus);return 1;}
    if(!strcmp(screen,"vod-busca")&&nav<0){
      if(focus==V21_ID_LIMPAR||focus>=VOD_ITEM){focus=804;return 1;}
      if(focus==804){v21_busca_sair();return 1;}
    }
    if(vod&&nav<0){
      if(focus>=VOD_ITEM&&focus<VOD_ITEM+vod_size)vod_return_focus=focus;
      nav=3;return 1;
    }
    if(vod&&nav>=0){
      /* Decisao A: veio da Grade/Cartoes -> volta a Grade (VM5); entrada direta -> sai do Guia. */
      v21_vm5.baixo_pend=0;
      int origem_guia=v21_origem_set?v21_origem_guia:v21_vm5_guia(gv_saida);
      v21_origem_guia=0;v21_origem_set=0;
      if(origem_guia){
        gv_saida[0]=0;snprintf(gv_pagina,sizeof gv_pagina,"grade");
        gv_voltar();gv_zone=5;focus=1100;
      }else{
        gv_saida[0]=0;guia_fechar();g5ui_close();
      }
      return 1;
    }
    if(!strcmp(screen,"vod-serie-temporadas")&&nav<0&&v21_serie_voltar_meio())return 1;
    if(episodes_mode&&series_catalog&&strcmp(screen,"vod-serie-temporadas"))leave_episodes();
    else if(!(pg_n&&pg_nivel(screen))&&(!strcmp(screen,"vod-titulo")||!strcmp(screen,"vod-serie-temporadas")))activate(2);
    else pg_tras();
    return 1;
  }
  /* 6. VM7: a lista nova so aceita input com alfa >= 0,5 (Voltar inverte, acima). */
  if(nav<0&&v21_vm7_segura_input()&&(gv_arrow(k)||k==SDLK_RETURN||k==SDLK_KP_ENTER))return 1;
  /* 7. Caso 07: troca de temporada / tentar de novo na serie nao e bloqueada
   * por worker anterior em voo — incrementa geracao e cancela resposta tardia. */
  if(!strcmp(screen,"vod-serie-temporadas")&&nav<0&&(k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!repeat){
    if(focus>=V21_ID_TEMPORADA&&focus<V21_ID_TEMPORADA+v21_nseasons){
      v21_serie_carregar(v21_seasons[focus-V21_ID_TEMPORADA]);return 1;
    }
    if(focus==V21_ID_DE_NOVO){v21_serie_carregar(selected_season);return 1;}
  }
  if(!strcmp(screen,"vod-serie-temporadas")&&nav<0&&gv_arrow(k)&&v21_serie_tecla(k))return 1;
  int md=modal_tela(screen);
  if(k==SDLK_TAB){if(!md)nav=nav<0?3:-1;return 1;}
  /* 8. Abas do Guia (nav >= 0): Decisao C + Caso 02. */
  if(nav>=0){
    if(k==SDLK_LEFT){v21_vm5.baixo_pend=0;if(nav>0)nav--;}
    else if(k==SDLK_RIGHT){v21_vm5.baixo_pend=0;if(nav<3)nav++;}
    else if(k==SDLK_DOWN){
      if(v21_vm5_segura_input()){nav=3;v21_vm5.baixo_pend=1;v21_vm5.baixo_ger=v21_vm5.ger;}
      else v21_entrar_conteudo();
    }else if((k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!repeat){
      /* Caso 02: OK na aba VOD ja ativa nao reabre o catalogo nem abre filme. */
      if(nav==3&&vod)return 1;
      v21_vm5.baixo_pend=0;
      activate(1100+nav);
    }
    return 1;
  }
  /* 9. Setas e OK no conteudo (inclui estados vazios onde vod_size == 0). */
  if(k==SDLK_UP||k==SDLK_DOWN||k==SDLK_LEFT||k==SDLK_RIGHT){
    if(vod&&!vod_sidebar){vod_navigate(k);return 1;}
    if(!nav_spatial(k)&&k==SDLK_UP&&!md)nav=3;
    return 1;
  }
  if((k==SDLK_RETURN||k==SDLK_KP_ENTER)&&!repeat&&focus>=0)activate(focus);
  return 1;
}
