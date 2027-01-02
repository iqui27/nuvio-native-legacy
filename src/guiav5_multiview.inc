/* Multiview (M-01..M-06, T8) — layout 16:9 exato, audio unico, limites claros
 * de TV e fonte, transicao T8 (F05Trecho 320 ms B(p) / 120 ms reduzido) e
 * folha de acoes M-06 em Ilha T5 640 px (1232,31).
 * Incluido por src/guiav5ui.c apos guiav5_doca.inc (acesso a gd_folha_corpo_w e f05_mov.h). */

#define MV_CTRL_Y 35.0f
#define MV_AREA_Y 128.0f
#define MV_AREA_H 904.0f
#define MV_SLOT_R 18.0f
#define MV_BORN_MS 260.0f

typedef struct {
  F05Trecho x, y, w, h;
  int ok;
} MvBoxAnim;

static MvBoxAnim mv_box[4];
static GfxRect mv_frame_rect[4];
static Uint32 mv_box_ms;
static int mv_box_mode;
static int mv_m2_last_child = 1; /* M-02: empate ao sair de A lembra o ultimo filho (padrao B=1) */
static int mv_main_prev = -1;    /* audio anterior para restaurar indicador em falha */
static F05Ilha mv_slot_ilha;
static Uint32 mv_slot_ilha_ms;
static int mv_slot_ilha_ativo;

/* As caixas dos quadros ficam em px REAIS: sao as mesmas do video e dos
 * decodificadores extras. So o desenho passa pela camada (mv_camada). */
#define MV_VAO (24.0f*gfx_escala_txt())
static GfxRect mv_camada(GfxRect r){return (GfxRect){ANC(r.x),ANC(r.y),ANC(r.w),ANC(r.h)};}
static GfxRect mv_rect(int i){
  G5MvRect rs[4];
  g5_mv_layout(mode,48.0f,MV_AREA_Y,1824.0f,MV_AREA_H,MV_VAO,rs);
  return i>=0&&i<4?(GfxRect){rs[i].x,rs[i].y,rs[i].w,rs[i].h}:(GfxRect){0,0,0,0};
}

/* Lista unica de caixas por quadro (T8: F05Trecho 320 ms B(p); reduzido: snap).
 * Consumida igualmente pelo video principal, decodificadores extras, recortes,
 * overlays e hitboxes. */
static void mv_boxes_step(Uint32 agora){
  G5MvRect target[4];
  int m=g5_mv_layout(mode,48.0f,MV_AREA_Y,1824.0f,MV_AREA_H,MV_VAO,target);
  int red=gv_reduzir_movimento();
  double dt_ms=0.0;
  if(mv_box_ms&&agora>mv_box_ms)dt_ms=(double)(agora-mv_box_ms);
  mv_box_ms=agora;
  if(mv_box_mode!=m){
    for(int i=m;i<4;i++){mv_box[i].ok=0;mv_ok[i]=0;}
    mv_box_mode=m;
  }
  for(int i=0;i<m;i++){
    if(!mv_ok[i]||!mv_box[i].ok){
      GfxRect r0=mv_rect(i);
      if(i==0)mv_m2_last_child=1;
      GfxRect de=r0;double dur=0.0;
      /* T8, 2 para 1 + 2: o terceiro quadro nasce sob o segundo, na coluna
       * dele, e os dois encolhem juntos ate a pose final. */
      if(!red&&m==3&&i==2&&mv_box[1].ok&&fabs(f05_trecho_valor_B(&mv_box[1].w)-mv_box[1].w.alvo)>0.5){
        de=(GfxRect){(float)f05_trecho_valor_B(&mv_box[1].x),
                     (float)(f05_trecho_valor_B(&mv_box[1].y)+f05_trecho_valor_B(&mv_box[1].h))-MV_VAO,
                     (float)f05_trecho_valor_B(&mv_box[1].w),(float)f05_trecho_valor_B(&mv_box[1].h)};
        dur=F05_DUR_MULTIVIEW_MS;
      }
      f05_trecho_iniciar(&mv_box[i].x,de.x,r0.x,dur);
      f05_trecho_iniciar(&mv_box[i].y,de.y,r0.y,dur);
      f05_trecho_iniciar(&mv_box[i].w,de.w,r0.w,dur);
      f05_trecho_iniciar(&mv_box[i].h,de.h,r0.h,dur);
      mv_box[i].ok=1;mv_ok[i]=1;
    }else{
      if(fabs(mv_box[i].x.alvo-(double)target[i].x)>0.01||
         fabs(mv_box[i].y.alvo-(double)target[i].y)>0.01||
         fabs(mv_box[i].w.alvo-(double)target[i].w)>0.01||
         fabs(mv_box[i].h.alvo-(double)target[i].h)>0.01){
        double dur=red?0.0:F05_DUR_MULTIVIEW_MS;
        f05_trecho_retarget_B(&mv_box[i].x,target[i].x,dur);
        f05_trecho_retarget_B(&mv_box[i].y,target[i].y,dur);
        f05_trecho_retarget_B(&mv_box[i].w,target[i].w,dur);
        f05_trecho_retarget_B(&mv_box[i].h,target[i].h,dur);
      }
      f05_trecho_avancar(&mv_box[i].x,dt_ms,red);
      f05_trecho_avancar(&mv_box[i].y,dt_ms,red);
      f05_trecho_avancar(&mv_box[i].w,dt_ms,red);
      f05_trecho_avancar(&mv_box[i].h,dt_ms,red);
    }
    mv_frame_rect[i]=(GfxRect){
      (float)f05_trecho_valor_B(&mv_box[i].x),
      (float)f05_trecho_valor_B(&mv_box[i].y),
      (float)f05_trecho_valor_B(&mv_box[i].w),
      (float)f05_trecho_valor_B(&mv_box[i].h)
    };
  }
}

static GfxRect mv_rect_anim(int i){
  mv_boxes_step(SDL_GetTicks());
  return i>=0&&i<4?mv_frame_rect[i]:(GfxRect){0,0,0,0};
}

void g5ui_multiview_rect(float *x,float *y,float *w,float *h){
  if(gv_is(screen)){
    GfxRect r=gv_preview_rect();*x=r.x;*y=r.y;*w=r.w;*h=r.h;return;
  }
  GfxRect r=mv_rect_anim(mv_main);
  *x=r.x;*y=r.y;*w=r.w;*h=r.h;
}

static void mv_txt_decoders(int n,char *buf,size_t cap){
  if(n<=1)snprintf(buf,cap,"%s",i18n("Esta TV reproduz um canal por vez"));
  else snprintf(buf,cap,i18n("Esta TV reproduz %d canais por vez"),n);
}

static void mv_txt_fonte_cap(int cap,char *buf,size_t n){
  if(cap==1)snprintf(buf,n,"%s",i18n("Esta fonte permite 1 tela"));
  else if(cap>1)snprintf(buf,n,i18n("Esta fonte permite %d telas"),cap);
  else snprintf(buf,n,"%s",i18n("Sem limite"));
}

/* Account snapshot of one source key: "xt" the main Xtream account,
 * "xta<id>" an added one (its own max_connections, never another's). */
static int mv_conta(const char *key,XtreamConta *c){
  unsigned id=0;char sobra;
  memset(c,0,sizeof *c);
  if(key&&!strcmp(key,"xt"))return xtream_fonte_conta(0,c);
  if(key&&!strncmp(key,"xta",3)&&strlen(key)==11&&sscanf(key+3,"%8x%c",&id,&sobra)==1)return xtream_fonte_conta(id,c);
  return 0;
}
static int mv_cap(const char *key){
  XtreamConta c;int max=mv_conta(key,&c)?c.maxConexoes:-1;
  return g5_mv_source_cap(key,max);
}
static int mv_xtream_max(void){return mv_cap("xt");}
/* Slots of one source already filled (skip = the slot being replaced). */
static int mv_uso(const char *key,int skip){
  int u=0;if(!key||!key[0])return 0;
  for(int i=0;i<mode;i++)if(i!=skip&&mv_items[i].id[0]&&!strcmp(mv_fonte[i],key))u++;
  return u;
}
static const char *mv_fonte_nome(const char *key,char *buf,size_t n){
  for(int i=0;;i++){GuiaFonteSaude s;if(!guia_fonte_saude(i,&s))break;
    if(s.chave&&key&&!strcmp(s.chave,key)){snprintf(buf,n,"%s",s.nome);return buf;}}
  if(key&&!strcmp(key,"xt"))snprintf(buf,n,"%s",draft.name[0]?draft.name:"Xtream");
  else if(key&&!strcmp(key,"g5m3u"))snprintf(buf,n,"%s",draft.name[0]?draft.name:"M3U");
  else snprintf(buf,n,"%s",key&&key[0]?key:i18n("TV ao vivo"));
  return buf;
}
static int mv_canal_num(const char *cid){
  if(!cid||!cid[0])return 0;
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    const char *id=NULL;
    if(guia_canal_campos(i,&id,NULL,NULL,NULL,NULL)&&id&&!strcmp(id,cid))return gv_num_de(i);
  }
  return 0;
}
/* Direct URL for the extra decoders: Xtream live, a guide M3U channel (with
 * its User-Agent/Referer) or the list's own URL. Never logged.
 * Addon/Stalker channels need the resolver/session of the main player. */
static int mv_url(const G5Item *it,char *url,size_t n,char *cab,size_t nc){
  cab[0]=0;
  if(it->url[0]){snprintf(url,n,"%s",it->url);return 1;}
  {char ua[256],ref[256];
   if(guia_m3u_canal(it->id,url,n,ua,sizeof ua,ref,sizeof ref)){
     size_t u=0;
     if(ua[0])u+=(size_t)snprintf(cab,nc,"User-Agent: %s\n",ua);
     if(ref[0]&&u<nc)snprintf(cab+u,nc-u,"Referer: %s\n",ref);
     return 1;
   }}
  if(!strcmp(it->source,"xtream")||!strncmp(it->id,"xtream:",7)){
    char id[96];
    if(!strncmp(it->id,"xtream:",7))snprintf(id,sizeof id,"%s",it->id);
    else snprintf(id,sizeof id,"xtream:%s",it->id);
    return xtream_url(id,url,(unsigned)n);
  }
  return 0;
}
static float mv_pill_w(const char *icon,const char *txt){
  return (icon?24.0f+20.0f+8.0f:24.0f)+gd_larg(GD_BODYL,txt)+24.0f;
}
static float mv_pill(int id,const char *icon,const char *txt,float x,float y,int sel){
  float h=56.0f,w=mv_pill_w(icon,txt);
  GfxRect r={x,y,w,h};
  static char dono,donoSel;
  float f=gv_ff_de(&dono,id,nav<0&&focus==id&&!sem_foco),s=gv_ff_de(&donoSel,id,sel),ax=x,ay=y;
  int sol=!ajustes_vidro();
  r=gv_ff_ceder(r,f);x=r.x;y=r.y;
  if(f<1)gd_cor(r,h*0.5f,gd_mistura(sol?NV_C_SOLID_KEY:NV_C_GLASS_KEY,sol?NV_C_SOLID_SEG_ON:NV_C_GLASS_SEG_ON,s),1);
  plrui_pilula_foco(r,f);
  unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,gd_tinta_foco(),gv_ff_tinta(f));
  float tx=x+24.0f;
  if(icon&&icon[0]){gd_icone(icon,tx,y+(h-20.0f)*0.5f,20.0f,ink);tx+=28.0f;}
  gd_tx(GD_BODYL,txt,ink,tx,y+(h-gd_caixa(GD_BODYL))*0.5f,w-(tx-x)-20.0f);
  if(!sem_foco){ponteiro_alvo(ax,ay,r.w,r.h,point_focus,point_activate,id,0);reg_focus(id,ax,ay,r.w,r.h);}
  return w;
}
/* O jogo de cada quadro (M-11), preso ao canal: trocar o canal tira o placar. */
static EspEvento mv_jogo[4];static char mv_jogo_canal[4][96];
static const EspEvento *mv_jogo_de(int i){return mv_items[i].id[0]&&mv_jogo_canal[i][0]&&!strcmp(mv_jogo_canal[i],mv_items[i].id)?&mv_jogo[i]:NULL;}
static int mv_tem_jogo(void){for(int i=0;i<mode;i++)if(mv_jogo_de(i))return 1;return 0;}
static void mv_jogo_ver(const EspEvento *e){if(e)for(int i=0;i<4;i++)if(!strcmp(e->id,mv_jogo[i].id)&&e->obtido>mv_jogo[i].obtido)mv_jogo[i]=*e;}
/* Placar novo: a agenda guarda cada liga por 60 s e refaz a que for pedida. */
static void mv_jogo_passo(unsigned agora){
  static unsigned rev,em;
  if(!mv_tem_jogo())return;
  esportes_passo();
  if(agora-em>5000u){em=agora;
    if(esportes_catalogo_n()<1)esportes_catalogo_iniciar(-1,0);
    for(int k=0;k<4;k++)if(mv_jogo_de(k))for(int i=0;i<esportes_catalogo_n();i++){const EspLiga *l=esportes_catalogo_liga(i);if(l&&!strcmp(l->id,mv_jogo[k].ligaId)){esportes_catalogo_pedir(i);break;}}}
  if(rev==esportes_revisao())return;
  rev=esportes_revisao();
  for(int i=0;i<esportes_favoritos_n();i++)mv_jogo_ver(esportes_favoritos_evento(i));
  for(int i=0;i<esportes_eventos_n();i++)mv_jogo_ver(esportes_evento(i));
  for(int i=0;i<esportes_catalogo_n();i++)for(int k=0;k<esportes_catalogo_eventos_n(i);k++)mv_jogo_ver(esportes_catalogo_evento(i,k));
}
/* Placar do quadro: escudo, resultado, escudo, minuto e canal numa pilula de 60. */
static void mv_slot_placar(const EspEvento *e,G5Item *it,GfxRect r,float f){
  char p[80],m[200],nb[160];const EspParticipante *A=&e->participantes[0],*B=&e->participantes[1];
  if(ajustes_esportes_sem_spoiler()||e->estado==0)snprintf(p,sizeof p,"\xc3\x97");
  else snprintf(p,sizeof p,"%s \xe2\x80\x93 %s",A->pontos[0]?A->pontos:"0",B->pontos[0]?B->pontos:"0");
  snprintf(m,sizeof m,"%s%s%s",e->detalhe,e->detalhe[0]?", ":"",guia_nome_tela(it->name,nb,sizeof nb));
  TxtEstilo ep=GD_PAPEL(24,700),em=GD_PAPEL(20,600);
  float pw=gd_larg(ep,p),mw=fminf(gd_larg(em,m),r.w-40.0f-176.0f-pw),v=gv_ff_tinta(f);
  GfxRect c={r.x+20.0f,r.y+r.h-80.0f,16.0f+36.0f+12.0f+pw+12.0f+36.0f+14.0f+mw+24.0f,60.0f};
  if(f>0)gd_sombra(c,30,.65f*f);
  gd_cor(c,30,GD_COM_ALFA(NV_C_HOME21_C_0B0D10,190),1-f);gd_cor(c,30,GD_PAPEL_COR,f);
  unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v);
  float x=c.x+16.0f;
  for(int k=0;k<2;k++){const EspParticipante *q=k?B:A;GLuint t=q->logo[0]?tex_obter_larg(q->logo,36):0;
    if(t)gfx_logo((GfxRect){x,c.y+12,36,36},t,1);else gd_tx(GD_PAPEL(17,600),q->sigla,ink,x,c.y+20,40);
    x+=48.0f;if(!k){gd_tx(ep,p,ink,x,c.y+(60-gd_caixa(ep))*.5f,pw+4);x+=pw+12.0f;}}
  gd_tx(em,m,gd_mistura(NV_C_GLASS_FG_88,GD_PAPEL_TINTA,v),x+2.0f,c.y+(60-gd_caixa(em))*.5f,mw+4);
}
/* Control row (M-01..M-05): Multiview + layout pills (2, 1+2, 2x2) + Limits + Back. */
static void mv_topo(void){
  float y=ANC(MV_CTRL_Y),x=ANC(48.0f);
  x+=gd_tx(GD_TITLE,i18n(mv_tem_jogo()?"Jogos ao vivo":"Multiview"),NV_C_GLASS_FG,x,y+(56.0f-gd_caixa(GD_TITLE))*0.5f,220.0f)+40.0f;
  static const char *const m_ico[3]={"aj_columns-2","aj_layout-panel-left","aj_layout-grid"};
  static const char *const m_lbl[3]={"2","1 + 2","2 × 2"};
  for(int i=0;i<3;i++){
    int m=i==0?2:i==1?3:4;
    x+=mv_pill(800+i,m_ico[i],m_lbl[i],x,y,mode==m)+12.0f;
  }
  const char *l1=i18n("Limites da TV"),*l2=i18n("Voltar ao guia");
  float w2=mv_pill_w("aj_arrow-left",l2),w1=mv_pill_w("aj_info",l1);
  GfxRect cap=gd_capsula();
  float dir=cap.x-12.0f;
  mv_pill(806,"aj_arrow-left",l2,dir-w2,y,0);
  mv_pill(805,"aj_info",l1,dir-w2-w1-12.0f,y,0);
  gd_cor(cap,cap.h*0.5f,NV_C_GLASS_MODAL,1);
  gd_relogio(cap.x+cap.w,1);
}
static void mv_canal_player_id(const G5Item *it, char *dst, size_t cap){
  if(!dst||!cap)return;
  if(!it){dst[0]=0;return;}
  snprintf(dst,cap,it->url[0]?"g5live:%s":!strcmp(it->source,"xtream")&&!strchr(it->id,':')?"xtream:%s":"%s",it->id);
}
static int mv_quick_audio_slot(int slot){
  if(slot<0||slot>=mode||!mv_items[slot].id[0]||restricted(&mv_items[slot]))return 0;
  if(slot!=mv_main)mv_main_prev=mv_main;
  mv_main=slot;
  char disp[160],msg[220];
  snprintf(msg,sizeof msg,i18n("Áudio principal: %s"),guia_nome_tela(mv_items[slot].name,disp,sizeof disp));
  glem_aviso_curto(msg);
  return 1;
}
/* Legenda do quadro (M-01..M-06): nome 24/700 e canal 19/500, a 24 px das
 * bordas. Com foco vira o cartao claro de canto 16 com folga 10/18, a unica
 * marca de foco do quadro. O dono do audio leva so o disco no alto a direita. */
#define MV_LEG_H 55.0f
static void mv_slot_overlay(int i,G5Item *it,GfxRect r,float f,int pausado){
  char fonte[96],disp[160],sub[160];
  if(!pausado&&!restricted(it)&&mv_jogo_de(i)){mv_slot_placar(mv_jogo_de(i),it,r,f);return;}
  mv_fonte_nome(mv_fonte[i],fonte,sizeof fonte);
  int cnum=mv_canal_num(it->id);
  if(cnum>0)snprintf(sub,sizeof sub,i18n("Canal %d"),cnum);
  else snprintf(sub,sizeof sub,"%s",fonte);
  if(pausado){size_t u=strlen(sub);snprintf(sub+u,sizeof sub-u," · %s",i18n(pausado==G5_MV_SEM_FONTE?"pausado (limite da fonte)":"pausado (limite da TV)"));}
  const char *ndisp=restricted(it)?i18n("Conteúdo bloqueado"):guia_nome_tela(it->name,disp,sizeof disp);
  TxtEstilo et=GD_PAPEL(24,NV_TXT_TITLE_WEIGHT),es=GD_PAPEL(19,NV_TXT_CAPTION_WEIGHT);
  float maxtw=r.w-76.0f,x=r.x+24.0f,y=r.y+r.h-82.0f;
  float sh=fminf(128.0f,r.h*0.45f),pos[2]={0,1};
  unsigned veu[2]={GD_COM_ALFA(NV_C_P8_CINEMA_SCRIM_B,0),NV_C_P8_CINEMA_SCRIM_B};
  gfx_degrade((GfxRect){r.x,r.y+r.h-sh,r.w,sh},MV_SLOT_R,0,2,pos,veu);
  float v=gv_ff_tinta(f);
  if(f>0){
    float tw=fminf(maxtw,fmaxf(gd_larg(et,ndisp),gd_larg(es,sub)));
    GfxRect cr={r.x+20.0f,r.y+r.h-96.0f,tw+36.0f,MV_LEG_H+20.0f};
    gd_sombra(cr,NV_R_CARD,.65f*f);
    gd_cor(cr,NV_R_CARD,GD_PAPEL_COR,f);
    x=anim_mistura(x,cr.x+18.0f,f);y=anim_mistura(y,cr.y+10.0f,f);
  }
  gd_tx(et,ndisp,gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v),x,y,maxtw);
  gd_tx(es,sub,gd_mistura(NV_C_TEXT_SECONDARY,GD_COM_ALFA(GD_PAPEL_TINTA,205),v),x,y+31.0f,maxtw);
}
static void mv_slot_audio(GfxRect r){
  GfxRect b={r.x+r.w-76.0f,r.y+20.0f,56.0f,56.0f};
  gd_cor(b,28.0f,NV_C_GLASS_MODAL,1);
  gd_icone("aj_volume-2",b.x+16.0f,b.y+16.0f,24.0f,NV_C_GLASS_FG);
}
/* Programa no ar e o seguinte, abaixo do quadro (M-01, M-02 e M-04): do
 * principal em 2 e 1 + 2, do segundo so em 2; entra e sai em fusao. */
static float mv_leg[2]={1,1};
static void mv_leg_passo(void){
  for(int i=0;i<2;i++){int on=mode<4-i;mv_leg[i]=gv_ramp_ms(mv_leg[i],gv_dt,on,on?160.0f:80.0f);}
}
static void mv_slot_ext_legenda(int i,G5Item *it,GfxRect r){
  if(!it||restricted(it))return;
  float leg=mv_leg[i>0];
  if(leg<=0||i>1)return;
  EpgProg pa,pn;
  time_t now=time(NULL);
  char disp[160],hi[16],prox[240];
  float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*leg;
  int tem_pa=guia_programa_agora(it->id,now,&pa)&&pa.titulo&&pa.titulo[0];
  const char *tit=tem_pa?pa.titulo:guia_nome_tela(it->name,disp,sizeof disp);
  gd_tx(GD_PAPEL(34,NV_TXT_TITLE_WEIGHT),tit,NV_C_TEXT_PRIMARY,r.x,r.y+r.h+30.0f,r.w);
  if(guia_programa_proximo(it->id,now,0,&pn)&&pn.titulo&&pn.titulo[0]){
    gd_hora(pn.ini,hi,sizeof hi);
    snprintf(prox,sizeof prox,"%s   %s    %s",i18n("A seguir"),hi,pn.titulo);
    gd_tx(GD_BODYL,prox,NV_C_HOME21_C_BCC5D3FF,r.x,r.y+r.h+84.0f,r.w);
  }
  gfx_opacidade_grupo=og;
}
static int mv_fixture_arte;   /* capturas sem video: a arte ocupa o quadro */
/* Imagem do quadro sem video: a arte 16:9 cobre; a logo do canal fica no meio. */
static void mv_slot_arte(G5Item *it,GfxRect r,float a){
  if(!it->poster[0]||restricted(it))return;
  GLuint tx=tex_obter_larg(it->poster,r.w);
  float ap=tex_aspecto(it->poster);
  if(!tx)return;
  if(ap>1.5f&&ap<2.0f)gfx_rect(r,tx,GFX_CARD,0,0,0,MV_SLOT_R/r.h,1,1,1,a);
  else guia_logo_placa(it->poster,it->name,r,MV_SLOT_R,.4f,2,a);
}
static void mv_slot_vazio(GfxRect r,float f){
  /* M-05: vaga vazia com o cartao claro em foco; nenhum decodificador aberto. */
  const char *add=i18n("Adicionar canal");
  char cap_txt[128];int dec=video_mv_max()+1;
  if(dec>1)snprintf(cap_txt,sizeof cap_txt,i18n("Até %d canais nesta TV"),dec);
  else mv_txt_decoders(dec,cap_txt,sizeof cap_txt);
  /* O cartao cresce com a frase (a letra arredonda para cima a 90%), dentro do quadro. */
  float aw=gd_larg(GD_BODYL,add),sw=gd_larg(GD_APOIO,cap_txt);
  float w=fmaxf(360.0f,fminf(r.w-24.0f,fmaxf(aw,sw)+34.0f)),util=w-32.0f;
  GfxRect card={r.x+(r.w-w)*0.5f,r.y+(r.h-180.0f)*0.5f,w,180.0f};
  if(f>0)gd_sombra(card,NV_R_CONTAINER,.65f*f);
  if(f<1)gd_cor(card,NV_R_CONTAINER,NV_C_GLASS_KEY,1);
  gd_cor(card,NV_R_CONTAINER,GD_PAPEL_COR,f);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,gv_ff_tinta(f));
  gd_icone("aj_plus",card.x+(w-48.0f)*0.5f,card.y+30.0f,48.0f,ink);
  gd_tx(GD_BODYL,add,ink,card.x+(w-fminf(util,aw))*0.5f,card.y+90.0f,util);
  gd_tx(GD_APOIO,cap_txt,gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,gv_ff_tinta(f)),card.x+(w-fminf(util,sw))*0.5f,card.y+129.0f,util);
}
/* Pose parada de um quadro que esta saindo: nao toca em video nem decodificador. */
static void mv_slot_saindo(int i,GfxRect r){
  gd_cor(r,MV_SLOT_R,gs_mix_tok(NV_C_HOME21_C_212636,NV_C_SOLID_CHIP,.5f,1),1);
  if(mv_items[i].id[0]){mv_slot_arte(&mv_items[i],r,1);mv_slot_overlay(i,&mv_items[i],r,0,0);}
  else mv_slot_vazio(r,0);
}
/* M-10: abrindo, com erro ou bloqueado, no meio do quadro. So o aviso que pede
 * uma acao (com apoio) vira o cartao claro no foco. */
static void mv_slot_aviso(GfxRect r,const char *icone,const char *tit,const char *apoio,float f){
  float h=apoio?152.0f:121.0f,w=fminf(440.0f,r.w-48.0f),v=apoio?gv_ff_tinta(f):0;
  GfxRect c={r.x+(r.w-w)*0.5f,r.y+(r.h-h)*0.5f-(apoio?0:40.0f),w,h};
  if(apoio&&f>0){gd_sombra(c,18.0f,.65f*f);gd_cor(c,18.0f,GD_PAPEL_COR,f);}
  unsigned ink=gd_mistura(NV_C_TEXT_PRIMARY,GD_PAPEL_TINTA,v);
  float cx=c.x+w*0.5f;
  if(icone)gd_icone(icone,cx-18.0f,c.y+24.0f,36.0f,ink);
  else plrui_anel_solto(cx,c.y+42.0f,18.0f,SDL_GetTicks(),.9f);
  TxtEstilo et=GD_PAPEL(24,700),ea=GD_PAPEL(19,500);
  gd_tx(et,tit,ink,cx-fminf(gd_larg(et,tit),w-32.0f)*0.5f,c.y+68.0f,w-32.0f);
  if(apoio)gd_tx(ea,apoio,gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v),cx-fminf(gd_larg(ea,apoio),w-32.0f)*0.5f,c.y+105.0f,w-32.0f);
}
static void mv_slot(int i){
  GfxRect r=mv_camada(mv_rect_anim(i));
  G5Item *it=mv_items[i].id[0]?&mv_items[i]:NULL;
  static char dono,donoAudio;
  float f=gv_ff_de(&dono,i,nav<0&&focus==i&&!sem_foco),v=gv_ff_tinta(f),audio=gv_ff_de(&donoAudio,i,i==mv_main);
  int red=gv_reduzir_movimento();
  float t=1.0f,surge=1.0f;   /* surge: opacidade em reta, como na pose de 60 ms do T8 */
  if(mv_born[i]){
    Uint32 el=SDL_GetTicks()-mv_born[i];
    double dur=red?F05_DUR_REDUZIDO_MS:(double)MV_BORN_MS;
    double u=f05_sat((double)el/dur);
    t=red?(float)u:(float)f05_B(u);surge=(float)u;
    if(u>=1.0)mv_born[i]=0;
  }
  float og=gfx_opacidade_grupo;
  if(surge<1.0f){
    /* Quadro que ja viaja com a coluna (T8) so aparece; os outros crescem. */
    if(!red&&!f05_trecho_ativo(&mv_box[i].w))gfx_transformar(r.x+r.w*0.5f,r.y+r.h*0.5f,(float)f05_mix(0.94,1.0,t),0,0);
    gfx_opacidade_grupo=og*surge;
  }
  int principal=(i==mv_main);
  int live=it&&principal&&player_mini_no_guia_ativo()&&video_pronto();
  /* Plano HW unico (video_mv_max()==0): nunca compor segundo furo de video; arte na 2a caixa. */
  int extra_live=it&&!principal&&video_mv_max()>0&&mv_extra_on[i]&&video_mv_estado(mv_decoder(i))==2;
  int disp=it?(principal?(video_falhou()?G5_MV_ERRO:live||mvctl.slot[i].estado==G5_MV_TOCANDO?G5_MV_TOCANDO:G5_MV_ABRINDO):mv_disp[i]):G5_MV_VAZIO;
  int preso=it&&restricted(it),erro=it&&!preso&&disp==G5_MV_ERRO;
  int blocked=it&&!preso&&(disp==G5_MV_SEM_FONTE||disp==G5_MV_SEM_DECODER);
  /* Limite da TV ou da fonte: o cartao explica quando o quadro tem o foco
   * (M-04); fora dele o quadro mostra a arte e a legenda diz «pausado» (M-06). */
  int limite=it&&(disp==G5_MV_SEM_FONTE||disp==G5_MV_SEM_DECODER);
  float cartao=!blocked?0:limite?f:1;
  if(f>0)gfx_sombra_sob((GfxRect){r.x-24,r.y-6,r.w+48,r.h+44},1,0,.5f,0,0,0,GFX_TOK_A(NV_C_FLOW00_SHADOW)*f,r,MV_SLOT_R,f);
  gd_cor(r,MV_SLOT_R,gs_mix_tok(NV_C_HOME21_C_212636,NV_C_SOLID_CHIP,.5f,1),1);   /* #222631 */
  if(live||extra_live)gfx_furo_raio(r,MV_SLOT_R/r.h);
  else if(it&&cartao<1&&!erro&&!preso&&(disp!=G5_MV_ABRINDO||mv_fixture_arte))mv_slot_arte(it,r,1-cartao);
  if(!it){
    mv_slot_vazio(r,f);
  }else{
    float os=gfx_opacidade_grupo;
    if(cartao>0){
      gfx_opacidade_grupo=os*cartao;
      const char *icon=disp==G5_MV_SEM_FONTE?"aj_lock":"aj_monitor-x";
      char reason[160],sub_msg[160];
      if(disp==G5_MV_SEM_FONTE){
        int cap=mv_cap(mv_fonte[i]);
        if(cap>0)mv_txt_fonte_cap(cap,reason,sizeof reason);
        else snprintf(reason,sizeof reason,"%s",i18n("Só toca no quadro principal"));
        snprintf(sub_msg,sizeof sub_msg,"%s",i18n("Só o quadro principal exibe vídeo."));
      }else{
        int dec=video_mv_max()+1;
        mv_txt_decoders(dec,reason,sizeof reason);
        snprintf(sub_msg,sizeof sub_msg,"%s",i18n(dec<=1?"Só o quadro principal exibe vídeo.":"Só toca no quadro principal"));
      }
      float cw=fminf(r.w-96.0f,804.0f),ch=143.0f;
      GfxRect card={r.x+(r.w-cw)*0.5f,r.y+floorf((r.h-ch)*0.5f)+5.0f,cw,ch};
      if(f>0)gd_sombra(card,NV_R_CARD,.65f*f);
      if(f<1&&!limite)gd_cor(card,NV_R_CARD,NV_C_SOLID_SEG_ON,1);
      gd_cor(card,NV_R_CARD,GD_PAPEL_COR,limite?1:f);
      unsigned ink=limite?GD_PAPEL_TINTA:gd_mistura(NV_C_GLASS_FG,GD_PAPEL_TINTA,v);
      gd_icone(icon,card.x+18.0f,card.y+10.0f,40.0f,ink);
      gd_tx(GD_TITLE,reason,ink,card.x+18.0f,card.y+62.0f,cw-36.0f);
      gd_tx(GD_BODY,sub_msg,limite?GD_PAPEL_TINTA:gd_mistura(NV_C_GLASS_FG_66,GD_PAPEL_TINTA,v),card.x+18.0f,card.y+108.0f,cw-36.0f);
      gfx_opacidade_grupo=os;
    }else if(preso)mv_slot_aviso(r,"aj_lock",i18n("Canal bloqueado"),i18n("OK pede o PIN deste perfil"),f);
    else if(erro||(disp==G5_MV_ABRINDO&&!live&&!extra_live)){
      char nb[160],av[220];
      snprintf(av,sizeof av,i18n(erro?"%s não abriu":"Abrindo %s"),guia_nome_tela(it->name,nb,sizeof nb));
      mv_slot_aviso(r,erro?"aj_triangle-alert":NULL,av,erro?i18n("OK tenta de novo"):NULL,f);
    }
    gfx_opacidade_grupo=os*(1-cartao);
    if(cartao<1)mv_slot_overlay(i,it,r,limite?0:f,limite?disp:0);
    gfx_opacidade_grupo=os*audio;
    if(audio>0)mv_slot_audio(r);
    gfx_opacidade_grupo=os;
  }
  if(live&&!player_janela_animando(NULL,NULL,NULL,NULL)){GfxRect v=mv_frame_rect[i];player_mini_no_guia(v.x,v.y,v.w,v.h);}
  if(f>0&&ajustes_vidro_contorno()&&r.h>0)gfx_anel_fora(r,MV_SLOT_R/r.h,4,2.5f,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),0.9f*f);
  if(!sem_foco){
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,i,0);
    reg_focus(i,r.x,r.y,r.w,r.h);
  }
  if(surge<1.0f){if(!red)gfx_sem_transformar();gfx_opacidade_grupo=og;}
  if(it&&!blocked)mv_slot_ext_legenda(i,it,r);
}
static void multiview_screen(void){
  mv_boxes_step(SDL_GetTicks());
  /* Cobre gv_topbar() legado com o canvas proprio do Multiview (M-01..M-05). */
  {float pos[2]={0,1};unsigned cor[2]={NV_C_HOME21_C_171B23,NV_C_BG_NEUTRAL};
   gfx_degrade((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,2,pos,cor);}
  if(!sem_foco)ponteiro_camada();
  mv_topo();mv_leg_passo();
  /* De 2 x 2 para menos quadros: os que sobram somem em 80 ms onde estao. */
  static int n;static float sai;
  if(n>mode)sai=gv_reduzir_movimento()?0:1;
  if(sai>0){
    static int de;if(n>mode)de=n;
    float og=gfx_opacidade_grupo;gfx_opacidade_grupo=og*sai;
    for(int i=mode;i<de;i++)mv_slot_saindo(i,mv_camada(mv_frame_rect[i]));
    gfx_opacidade_grupo=og;sai-=gv_dt*1000/80;
  }
  n=mode;
  for(int i=0;i<mode;i++)mv_slot(i);
}
/* O Multiview que sai: a mesma pose, sem tocar em video nem em decodificador. */
static void mv_fantasma(void){
  TXT_INI();
  float pos[2]={0,1};unsigned cor[2]={NV_C_HOME21_C_171B23,NV_C_BG_NEUTRAL};
  gfx_degrade((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,2,pos,cor);
  mv_topo();
  for(int i=0;i<mode;i++)mv_slot_saindo(i,mv_camada(mv_rect(i)));
  TXT_FIM();
}
/* Channel name without case and quality tags, so "Globo HD" and "globo"
 * from two sources are the same channel for Change-source. */
static void mv_norm(const char *s,char *d,size_t n){nv_nome_base(s,d,n);}
static void mv_pick_fill(MvPick *p,int guia_idx,const G5Item *inv){
  memset(p,0,sizeof *p);
  if(guia_idx>=0){
    const char *id,*title,*logo,*group,*base;
    guia_canal_campos(guia_idx,&id,&title,&logo,&group,&base);
    p->it.kind=G5_LIVE;p->it.age=-1;
    snprintf(p->it.id,sizeof p->it.id,"%s",id);snprintf(p->it.name,sizeof p->it.name,"%s",title);
    snprintf(p->it.poster,sizeof p->it.poster,"%s",logo);snprintf(p->it.group,sizeof p->it.group,"%s",group);
    snprintf(p->it.source,sizeof p->it.source,"%s",base);
    const char *k=guia_canal_fonte(guia_idx);snprintf(p->fonte_key,sizeof p->fonte_key,"%s",k?k:"");
    p->fav=guia_e_favorito(id);
  }else if(inv){
    p->it=*inv;
    snprintf(p->fonte_key,sizeof p->fonte_key,"%s",!strcmp(inv->source,"xtream")?"xt":"g5m3u");
  }
  mv_fonte_nome(p->fonte_key,p->fonte_nome,sizeof p->fonte_nome);
  p->cap=mv_cap(p->fonte_key);
  p->uso=mv_uso(p->fonte_key,mv_target);
  p->disabled=p->cap>0&&p->uso>=p->cap;
}
/* Picker rows: one section per configured Live TV source (order of the
 * guide's sources), favourites first inside each, query-filtered. */
static void mv_picker_build(void){
  npicks=0;
  if(!picks&&!(picks=malloc(MV_PICKS*sizeof *picks)))return;
  MvPick *raw NV_TEMP=malloc(MV_PICKS*sizeof *raw);int nr=0;
  if(!raw)return;
  static int skipped[192];int nsk=0;
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL)&&nr<160;i++){
    const char *id,*title,*logo,*group,*base;
    if(!guia_canal_campos(i,&id,&title,&logo,&group,&base))continue;
    if(!g5ui_channel_allowed(id,title,group,base)||!match_query(title))continue;
    if(!query[0]){
      const char *fk=guia_canal_fonte(i);int same=0;
      for(int j=0;j<nr;j++)if(!strcmp(raw[j].fonte_key,fk?fk:""))same++;
      if(same>=48){if(nsk<192)skipped[nsk++]=i;continue;}
    }
    mv_pick_fill(&raw[nr++],i,NULL);
  }
  for(int s=0;s<nsk&&nr<160;s++)mv_pick_fill(&raw[nr++],skipped[s],NULL);
  for(int i=0;i<count&&nr<192;i++)
    if(inventory[i].kind==G5_LIVE&&!restricted(&inventory[i])&&group_allowed(inventory[i].group)&&match_query(inventory[i].name)){
      int dup=0;for(int j=0;j<nr;j++)if(!strcmp(raw[j].it.id,inventory[i].id)){dup=1;break;}
      if(!dup)mv_pick_fill(&raw[nr++],-1,&inventory[i]);
    }
  unsigned char done[192]={0};
  for(;;){
    int first=-1;for(int i=0;i<nr;i++)if(!done[i]){first=i;break;}
    if(first<0||npicks>=190)break;
    MvPick *h=&picks[npicks++];memset(h,0,sizeof *h);h->header=1;
    snprintf(h->fonte_key,sizeof h->fonte_key,"%s",raw[first].fonte_key);
    snprintf(h->fonte_nome,sizeof h->fonte_nome,"%s",raw[first].fonte_nome);
    h->cap=raw[first].cap;
    for(int pass=0;pass<2;pass++)
      for(int i=0;i<nr&&npicks<192;i++)
        if(!done[i]&&!strcmp(raw[i].fonte_key,h->fonte_key)&&(pass||raw[i].fav)){
          done[i]=1;picks[npicks]=raw[i];npicks++;
        }
  }
}
/* Sources carrying the same channel as mv_target, for Change source. */
static void mv_alts_build(void){
  mv_nalt=0;
  if(mv_target<0||mv_target>3||!mv_items[mv_target].id[0])return;
  char want[160];mv_norm(mv_items[mv_target].name,want,sizeof want);
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL)&&mv_nalt<32;i++){
    const char *id,*title,*logo,*group,*base;
    if(!guia_canal_campos(i,&id,&title,&logo,&group,&base))continue;
    if(!g5ui_channel_allowed(id,title,group,base))continue;
    char n[160];mv_norm(title,n,sizeof n);
    if(strcmp(n,want))continue;
    const char *k=guia_canal_fonte(i);
    if(!strcmp(k?k:"",mv_fonte[mv_target]))continue;
    mv_pick_fill(&mv_alts[mv_nalt],i,NULL);
    int dup=0;for(int j=0;j<mv_nalt;j++)if(!strcmp(mv_alts[j].fonte_key,mv_alts[mv_nalt].fonte_key))dup=1;
    if(!dup)mv_nalt++;
  }
  for(int i=0;i<count&&mv_nalt<32;i++)
    if(inventory[i].kind==G5_LIVE&&!restricted(&inventory[i])){
      char n[160];mv_norm(inventory[i].name,n,sizeof n);if(strcmp(n,want))continue;
      const char *k=!strcmp(inventory[i].source,"xtream")?"xt":"g5m3u";
      if(!strcmp(k,mv_fonte[mv_target]))continue;
      int dup=0;for(int j=0;j<mv_nalt;j++)if(!strcmp(mv_alts[j].fonte_key,k))dup=1;
      if(dup)continue;
      mv_pick_fill(&mv_alts[mv_nalt],-1,&inventory[i]);mv_nalt++;
    }
}
/* Playback per slot: the main slot runs on the app player (its watchdog owns
 * the retries); the others ask the platform for an extra decoder. Opens are
 * edge-triggered by the controller; periodic refreshes never re-open. */
static void mv_tick(void){
  unsigned agora=SDL_GetTicks();
  int extras=video_mv_max();
  static int main_ant=-1;
  mv_boxes_step(agora);mv_jogo_passo(agora);
  if(!modal_tela(screen)&&focus>=mode&&focus<4)focus=mode-1;
  /* Se a promocao de audio bateu no limite da conta/falhou e existe anterior
   * valido, restaura o indicador para o audio realmente disponivel. */
  if(!strcmp(screen,"multiview-limite")&&mv_main_prev>=0&&mv_main_prev<mode&&
     mv_main_prev!=mv_main&&mv_items[mv_main_prev].id[0]&&!restricted(&mv_items[mv_main_prev])){
    mv_main=mv_main_prev;
    mv_main_prev=-1;
  }
  if(main_ant!=mv_main){   /* moving main changes the extra-decoder mapping */
    video_mv_parar_todos();memset(mv_extra_on,0,sizeof mv_extra_on);
    for(int i=0;i<4;i++)g5_mv_ctl_set(&mvctl,i,"",NULL,agora);
    main_ant=mv_main;
  }
  for(int i=0;i<4;i++){
    int ativo=i<mode&&mv_items[i].id[0];
    g5_mv_ctl_set(&mvctl,i,ativo?mv_items[i].id:"",ativo?mv_fonte[i]:"",agora);
    if(!ativo){if(mv_extra_on[i]){mv_extra_on[i]=0;video_mv_parar(mv_decoder(i));}mv_disp[i]=G5_MV_VAZIO;continue;}
    if(i==mv_main){
      if(g5_mv_ctl_abrir(&mvctl,i,agora))mv_main_req=1;
      if(player_mini_no_guia_ativo()&&video_pronto()){
        char pedido[64];mv_canal_player_id(&mv_items[i],pedido,sizeof pedido);
        if(!strcmp(player_id_canal(),pedido)){
          g5_mv_ctl_pronto(&mvctl,i);
          mv_main_prev=-1;
        }
      }
      if(player_mini_no_guia_ativo()&&!player_janela_animando(NULL,NULL,NULL,NULL)){
        GfxRect r=mv_frame_rect[i];
        player_mini_no_guia(r.x,r.y,r.w,r.h);
      }
      continue;
    }
    int ord=mv_decoder(i);
    char url[2100],cab[600];
    int cap=mv_cap(mv_fonte[i]);
    int bloq=ord>=extras?G5_MV_SEM_DECODER:!mv_url(&mv_items[i],url,sizeof url,cab,sizeof cab)?G5_MV_SEM_FONTE:
             cap>0&&mv_uso(mv_fonte[i],i)>=cap?G5_MV_SEM_FONTE:0;
    if(bloq){
      if(mv_extra_on[i]){mv_extra_on[i]=0;video_mv_parar(ord);}
      /* stopped: reopen once the block lifts (cap freed, slot swapped) */
      if(mvctl.slot[i].pediu){mvctl.slot[i].pediu=0;mvctl.slot[i].estado=G5_MV_ABRINDO;}
      if(mv_disp[i]!=bloq)printf("[mv] slot %d parado: %s\n",i,bloq==G5_MV_SEM_DECODER?"limite de decodificadores da TV":"limite de conexoes da fonte"),fflush(stdout);
      mv_disp[i]=bloq;continue;
    }
    mv_disp[i]=mvctl.slot[i].estado;
    if(g5_mv_ctl_abrir(&mvctl,i,agora)){
      if(!video_mv_abrir(ord,url,cab)){mv_extra_on[i]=1;printf("[mv] slot %d: decodificador extra ativo (%d de %d)\n",i,ord+1,extras);fflush(stdout);}
      else{mv_disp[i]=G5_MV_SEM_DECODER;printf("[mv] slot %d: decodificador extra indisponivel\n",i);fflush(stdout);}
    }
    if(mv_extra_on[i]){
      int st=video_mv_estado(ord);
      if(st==2)g5_mv_ctl_pronto(&mvctl,i);
      else if(st<0&&mvctl.slot[i].estado!=G5_MV_ERRO){
        g5_mv_ctl_erro(&mvctl,i,agora);mv_extra_on[i]=0;video_mv_parar(ord);
        printf("[mv] slot %d: erro na transmissao (tentativa %d de 4)\n",i,mvctl.slot[i].tentativas);fflush(stdout);
      }
      GfxRect r=mv_frame_rect[i];
      video_mv_janela(ord,(int)r.x,(int)r.y,(int)r.w,(int)r.h);
    }
  }
}

/* Linha da folha M-06 (Ilha T5 640 px): 67 com apoio, 43 sem, canto 20 e
 * folga 8/20; foco no cartao claro. Nao registra alvo com sem_foco==1. */
static int mv_linha_apagada;   /* fonte no limite: a linha continua, em tinta apagada */
static float mv_ilha_linha(int id,const char *icon,const char *rot,const char *apoio,const char *valor,int fim,float x,float y,float w){
  int reg=gv_reg;float og=gfx_opacidade_grupo;
  gv_reg=!sem_foco;
  if(mv_linha_apagada&&focus!=id)gfx_opacidade_grupo=og*.55f;
  gf_linha(id,icon,rot,apoio,valor,fim,x,y,w);
  gfx_opacidade_grupo=og;gv_reg=reg;
  return 72.0f;
}
static float mv_ilha_grupo(const char *t,float x,float y,float w){gd_tx(GD_PAPEL(16,600),t,NV_C_GLASS_FG_66,x,y,w);return 27.0f;}

/* As folhas do Multiview (quadro, canal, fonte e limites) dividem a mesma Ilha
 * de 640 em (1232, 31): abre e recolhe pela T5 e, de uma folha para outra, so a
 * altura anda e o conteudo novo entra. */
static struct{char tela[32];float h,h_vis,veu;F05Trecho tr;double t_ms;int troca;float k,a,forma;int ptr;}mv_folha;
/* Sair do Multiview com a folha aberta (Tela cheia) nao desenha o fechamento: a
 * Ilha termina aqui, senao o relogio do guia e os avisos sumiam ate reabrir. */
static int mv_ilha_aberta(void){
  if(mv_slot_ilha_ativo&&strncmp(screen,"multiview-",10))mv_slot_ilha_ativo=0;
  return mv_slot_ilha_ativo;
}
static int mv_folha_abrir(const char *s){
  Uint32 agora=SDL_GetTicks();
  int red=gv_reduzir_movimento(),abrindo=!sem_foco;
  if(abrindo){
    if(!mv_slot_ilha_ativo||!mv_slot_ilha.abrindo){
      f05_ilha_iniciar_abrir(&mv_slot_ilha,red);
      mv_slot_ilha_ms=agora;
      mv_slot_ilha_ativo=1;
      snprintf(mv_folha.tela,sizeof mv_folha.tela,"%s",s);mv_folha.troca=0;mv_folha.h=0;
    }else if(strcmp(mv_folha.tela,s)){
      snprintf(mv_folha.tela,sizeof mv_folha.tela,"%s",s);mv_folha.troca=1;mv_folha.t_ms=0;
    }
  }else if(mv_slot_ilha_ativo&&mv_slot_ilha.abrindo){
    f05_ilha_iniciar_fechar(&mv_slot_ilha,red);
    mv_slot_ilha_ms=agora;mv_folha.troca=0;
  }
  if(!mv_slot_ilha_ativo)return 0;
  double dt_ms=agora>mv_slot_ilha_ms?(double)(agora-mv_slot_ilha_ms):0.0;
  mv_slot_ilha_ms=agora;
  f05_ilha_avancar(&mv_slot_ilha,dt_ms);
  if(!mv_slot_ilha.ativa){mv_slot_ilha_ativo=0;return 0;}
  if(mv_folha.troca){
    mv_folha.t_ms+=dt_ms;f05_trecho_avancar(&mv_folha.tr,dt_ms,red);
    if(mv_folha.t_ms>=F05_DUR_ILHA_ABRIR_MS&&!f05_trecho_ativo(&mv_folha.tr))mv_folha.troca=0;
  }
  mv_folha.k=gd_ilha_k;mv_folha.a=gd_ilha_a;mv_folha.forma=gd_ilha_forma_a;mv_folha.ptr=gd_sem_ponteiro;
  gd_ilha_k=(float)f05_ilha_caixa_frac(&mv_slot_ilha);
  gd_ilha_a=(float)f05_ilha_conteudo_alfa_atual(&mv_slot_ilha);
  gd_ilha_forma_a=(float)f05_ilha_forma_alfa(&mv_slot_ilha);
  if(mv_folha.troca)gd_ilha_a*=(float)(red?f05_reduzido_alfa(mv_folha.t_ms):f05_ilha_conteudo_alfa(mv_folha.t_ms));
  if(sem_foco)gd_sem_ponteiro=1;
  else ponteiro_camada();
  gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_FLOW00_HERO_SCRIM_65,(float)f05_ilha_veu_alfa_atual(&mv_slot_ilha));
  return 1;
}
static GfxRect mv_folha_corpo(float h,const char *tit){
  h=fminf(h,GD_FUNDO-GD_ILHA_Y);
  if(!sem_foco&&fabsf(h-mv_folha.h)>.5f){
    /* Outra folha, ou a lista mudou de tamanho: a altura parte da que se ve. */
    if(mv_folha.h>0){
      f05_trecho_iniciar(&mv_folha.tr,(double)mv_folha.h_vis,(double)h,gv_reduzir_movimento()?0.0:F05_DUR_ILHA_ABRIR_MS);
      if(!mv_folha.troca){mv_folha.troca=1;mv_folha.t_ms=F05_DUR_ILHA_ABRIR_MS;}
    }
    mv_folha.h=h;
  }
  mv_folha.h_vis=mv_folha.troca&&f05_trecho_ativo(&mv_folha.tr)?(float)f05_trecho_valor_expo(&mv_folha.tr):h;
  return gd_folha_corpo_w(640,(int)(mv_folha.h_vis+.5f),tit);
}
static void mv_folha_fechar(void){
  gd_folha_fim();
  gd_ilha_k=mv_folha.k;gd_ilha_a=mv_folha.a;gd_ilha_forma_a=mv_folha.forma;gd_sem_ponteiro=mv_folha.ptr;
}
/* «2 de 2 telas em uso», «Sem limite de telas» ou o limite batido. */
static void mv_txt_uso(const MvPick *p,char *buf,size_t n){
  if(p->cap<=0)snprintf(buf,n,"%s",i18n("Sem limite de telas"));
  else if(p->cap==1)snprintf(buf,n,"%s",i18n(p->uso?"1 de 1 tela em uso":"0 de 1 tela em uso"));
  else snprintf(buf,n,i18n("%d de %d telas em uso"),p->uso,p->cap);
}
#define MV_ESC_GRUPO 27.0f
#define MV_ESC_LINHA 72.0f
#define MV_ESC_AREA (gfx_escala_txt()<1?486.0f:414.0f)
static void mv_escolher_folha(void){
  /* M-07: busca em cima e os canais agrupados por fonte. Uma fonte no limite de
   * conexoes mantem as linhas: OK troca o quadro que ja usa essa fonte. */
  static char ultima[140];if(strcmp(ultima,query)){snprintf(ultima,sizeof ultima,"%s",query);mv_picker_build();}
  static float rol,rol_v;
  static int troca;   /* fechando, o titulo e o de quando estava aberta */
  if(!gv_ff_parado)troca=mv_target>=0&&mv_target<mode&&mv_items[mv_target].id[0];
  float total=0,fy=-1;
  for(int i=0;i<npicks;i++){if(focus==900+i)fy=total;total+=picks[i].header?MV_ESC_GRUPO:MV_ESC_LINHA;}
  float topo=192,area=npicks?fminf(total,MV_ESC_AREA):40.0f;
  GfxRect box=mv_folha_corpo(topo+area+(npicks?22:0)+28-GD_ILHA_Y,i18n(troca?"Trocar canal":"Adicionar canal"));
  float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD;
  mv_ilha_linha(899,"aj_search",query[0]?query:i18n("Buscar canal"),NULL,NULL,0,x,120,w);
  float alvo=rol,lim=fmaxf(0,total-area);
  if(fy>=0){if(fy+MV_ESC_LINHA-alvo>area)alvo=fy+MV_ESC_LINHA-area;if(fy-alvo<MV_ESC_GRUPO)alvo=fy-MV_ESC_GRUPO;}
  else if(focus==899)alvo=0;
  alvo=fmaxf(0,fminf(alvo,lim));
  if(gv_reduzir_movimento()||mv_slot_ilha.t_ms<=0||gv_dt<=0){rol=alvo;rol_v=0;}
  else rol=gd_rolar(&rol_v,rol/MV_ESC_LINHA,alvo/MV_ESC_LINHA)*MV_ESC_LINHA;
  /* Segurando a seta a mola fica para tras: a linha em foco nunca sai do
   * recorte (fora dele ela nao e registrada e o foco voltava para a busca). */
  if(fy>=0)rol=fmaxf(fy+64-area,fminf(rol,fy));
  GfxRecorteAnt clip=gfx_recorte_dentro(box.x,topo-4,box.w,area);
  float y=topo-rol;int pri=0,ult=0,k=0,tot=0;
  time_t now=time(NULL);
  for(int i=0;i<npicks;i++){
    MvPick *p=&picks[i];
    float h=p->header?MV_ESC_GRUPO:MV_ESC_LINHA;
    if(!p->header)tot=++k;
    if(y+h<topo-4||y>topo+area){y+=h;continue;}
    if(p->header){
      char t[200],lim_t[80];int uso=mv_uso(p->fonte_key,mv_target);
      if(p->cap<=0)snprintf(lim_t,sizeof lim_t,"%s",i18n("sem limite de telas"));
      else if(uso>=p->cap)snprintf(lim_t,sizeof lim_t,i18n(uso==1?"%d tela em uso, limite atingido":"%d telas em uso, limite atingido"),uso);
      else snprintf(lim_t,sizeof lim_t,i18n("%d de %d telas em uso"),uso,p->cap);
      snprintf(t,sizeof t,"%s · %s",p->fonte_nome,lim_t);
      mv_ilha_grupo(t,x,y,w);y+=h;continue;
    }
    /* So a linha inteira recebe o ponteiro; a cortada continua desenhada. */
    int cortada=y<topo-5||y+60>topo+area,sf=sem_foco,foc=focus==900+i;
    if(!cortada){if(!pri)pri=k;ult=k;}
    char nb[160],sub[220]="";EpgProg pr;
    if(p->disabled)snprintf(sub,sizeof sub,"%s",i18n("Fonte no limite: troca o quadro atual"));
    else if(guia_programa_agora(p->it.id,now,&pr)&&pr.titulo&&pr.titulo[0])snprintf(sub,sizeof sub,i18n("Agora: %s"),pr.titulo);
    if(cortada&&!foc)sem_foco=1;
    float og=gfx_opacidade_grupo;   /* a linha cortada some na borda em vez de encostar na contagem */
    gfx_opacidade_grupo=og*anim_clamp(1-fmaxf(y+64-(topo+area),topo-y)/20.0f,0,1);
    mv_ilha_linha(900+i,p->fav?"aj_star":"aj_tv",guia_nome_tela(p->it.name,nb,sizeof nb),sub,NULL,GF_SETA,x,y,w);
    gfx_opacidade_grupo=og;sem_foco=sf;y+=h;
  }
  gfx_recorte_voltar(clip);
  if(npicks){
    char c[96];if(!query[0]&&gv_total_n>tot)tot=gv_total_n;
    snprintf(c,sizeof c,i18n("%d–%d de %d canais"),pri,ult,tot);
    gd_tx(GD_PAPEL(18,500),c,NV_C_GLASS_FG_66,x,topo+area,w);
  }else gd_tx(GD_BODY,i18n("Nenhum canal na lista"),NV_C_GLASS_FG_66,x,topo+8,w);
}
static void mv_fonte_folha(void){
  /* M-08: o mesmo canal por outra fonte; a que esta em uso vem marcada, sem foco. */
  static int off;static float rol,rol_v;static unsigned visto;
  int max=gfx_escala_txt()<1?7:6,vis=mv_nalt>max?max:(mv_nalt>0?mv_nalt:1);
  if(focus>=860&&focus<860+mv_nalt)off=gd_topo(off,focus-860,vis,mv_nalt,1);
  else if(focus<860)off=0;
  if(off>mv_nalt-vis)off=mv_nalt>vis?mv_nalt-vis:0;
  const char *nota=i18n(mv_nalt?"O canal é o mesmo. Muda só de onde o vídeo vem.":"Nenhuma outra fonte tem este canal.");
  G5Item *it=mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]?&mv_items[mv_target]:NULL;
  GfxRect box=mv_folha_corpo(147+72+(mv_nalt?(float)vis*72.0f:0)+52-GD_ILHA_Y,i18n("Trocar fonte"));
  float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD,y0=219,y;
  char t[220],nb[160],cap[96];
  if(it){
    MvPick at;memset(&at,0,sizeof at);
    snprintf(t,sizeof t,i18n("%s em outras fontes"),guia_nome_tela(it->name,nb,sizeof nb));
    mv_ilha_grupo(t,x,120,w);
    at.cap=mv_cap(mv_fonte[mv_target]);at.uso=mv_uso(mv_fonte[mv_target],-1);
    mv_txt_uso(&at,cap,sizeof cap);
    mv_ilha_linha(0,at.cap>0?"aj_radio-tower":"aj_list-video",mv_fonte_nome(mv_fonte[mv_target],nb,sizeof nb),cap,NULL,GF_MARCA,x,147,w);
  }
  if(g5_quadro_seq-visto>2||gv_reduzir_movimento()){rol=(float)off;rol_v=0;}
  else rol=gd_rolar(&rol_v,rol,(float)off);
  visto=g5_quadro_seq;
  int anda=fabsf(rol-(float)off)>.002f,sf=sem_foco;
  GfxRecorteAnt clip={0};if(anda)clip=gfx_recorte_dentro(box.x,y0-4,box.w,(float)vis*72.0f);
  for(int i=(int)rol;i<mv_nalt&&i<(int)ceilf(rol)+vis;i++){
    y=y0+((float)i-rol)*72.0f;
    if(i<off||i>=off+vis)sem_foco=1;
    MvPick *p=&mv_alts[i];
    if(p->disabled)snprintf(cap,sizeof cap,"%s",i18n("Fonte no limite"));
    else mv_txt_uso(p,cap,sizeof cap);
    mv_linha_apagada=p->disabled;
    mv_ilha_linha(860+i,p->cap>0?"aj_radio-tower":"aj_list-video",p->fonte_nome,cap,NULL,0,x,y,w);
    mv_linha_apagada=0;sem_foco=sf;
  }
  if(anda)gfx_recorte_voltar(clip);
  gd_tx(GD_PAPEL(20,400),nota,NV_C_GLASS_FG_66,x,y0+(mv_nalt?(float)vis*72.0f:0),w);
}
static void mv_limite_folha(void){
  /* M-09: o que a TV toca, o limite de cada conta e o que nao tem limite. */
  int dec=video_mv_max()+1,nf=0;
  struct{char nome[96];int cap;}ft[3];
  for(int i=0;nf<3;i++){
    GuiaFonteSaude f;if(!guia_fonte_saude(i,&f))break;
    int c=mv_cap(f.chave);if(c<=0)continue;
    snprintf(ft[nf].nome,sizeof ft[nf].nome,"%s",f.nome);ft[nf++].cap=c;
  }
  const char *nota=i18n("Misture fontes diferentes para não passar do limite da conta.");
  int duas=gd_larg(GD_PAPEL(20,400),nota)>584;
  float y=120,yb=120+80.0f*(float)(nf+2)+44+(duas?26:0);
  GfxRect box=mv_folha_corpo(yb+56+28-GD_ILHA_Y,i18n("Limites desta TV"));
  float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD;char t[200];
  if(dec>1)snprintf(t,sizeof t,i18n("Até %d canais ao mesmo tempo"),dec);
  else snprintf(t,sizeof t,"%s",i18n("Um canal por vez"));
  mv_ilha_linha(0,"aj_tv",t,i18n("É o que esta TV consegue mostrar"),NULL,0,x,y,w);y+=80;
  for(int i=0;i<nf;i++,y+=80){
    if(ft[i].cap==1)snprintf(t,sizeof t,i18n("%s: 1 tela"),ft[i].nome);
    else snprintf(t,sizeof t,i18n("%s: %d telas"),ft[i].nome,ft[i].cap);
    mv_ilha_linha(0,"aj_key-round",t,i18n("Limite da sua conta no provedor"),NULL,0,x,y,w);
  }
  mv_ilha_linha(0,"aj_list-video",i18n("Listas M3U e addons"),i18n("Sem limite de conta"),NULL,0,x,y,w);y+=80;
  txt_bloco(GD_PAPEL(20,400),nota,GFX_TOK_BYTES(NV_C_GLASS_FG_66),x,y,w,26,GFX_TOK_A(NV_C_GLASS_FG_66),2);
  {int reg=gv_reg;gv_reg=!sem_foco;gf_pilula(810,"aj_check",i18n("Entendi"),x,yb);gv_reg=reg;}
}
static void mv_modal_draw(const char *s){
  if(!strcmp(s,"multiview-escolher")){if(mv_folha_abrir(s)){mv_escolher_folha();mv_folha_fechar();}}
  if(!strcmp(s,"multiview-fonte")){if(mv_folha_abrir(s)){mv_fonte_folha();mv_folha_fechar();}}
  if(!strcmp(s,"multiview-limite")){if(mv_folha_abrir(s)){mv_limite_folha();mv_folha_fechar();}}
  if(!strcmp(s,"multiview-slot")){
    /* M-06: Ilha T5 a direita, largura 640 em (1232, 31). */
    if(!mv_folha_abrir(s))return;
    G5Item *it=mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]?&mv_items[mv_target]:NULL;
    int disp=it?(mv_target==mv_main?G5_MV_TOCANDO:mv_disp[mv_target]):G5_MV_VAZIO;
    int tem_aviso=disp==G5_MV_SEM_DECODER||disp==G5_MV_SEM_FONTE;
    int tem_main=it&&mv_target!=mv_main;
    int tem_full=it!=NULL;
    int tem_alt=it&&mv_nalt>0;
    int tem_rem=it!=NULL;
    int nl=tem_main+tem_full+1+tem_alt+tem_rem;
    char disp_nome[160],tit[200];
    if(it)snprintf(tit,sizeof tit,"%s",guia_nome_tela(it->name,disp_nome,sizeof disp_nome));
    else snprintf(tit,sizeof tit,"%s",i18n("Multiview"));
    GfxRect box=mv_folha_corpo(120.0f+(tem_aviso?27.0f:0.0f)+72.0f*(float)nl-8.0f+28.0f-GD_ILHA_Y,tit);
    float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD,y=120.0f;
    if(tem_aviso){
      char av[160];int dec=video_mv_max()+1,cap=mv_cap(mv_fonte[mv_target]);
      if(disp==G5_MV_SEM_DECODER){
        if(dec<=1)snprintf(av,sizeof av,"%s",i18n("Esta TV toca um canal por vez"));
        else snprintf(av,sizeof av,i18n("Esta TV toca %d canais por vez"),dec);
      }else if(cap>0)mv_txt_fonte_cap(cap,av,sizeof av);
      else snprintf(av,sizeof av,"%s",i18n("Só toca no quadro principal"));
      y+=mv_ilha_grupo(av,x,y,w);
    }
    if(tem_main){
      /* A consequencia muda com a TV: com um decodificador, o principal atual para. */
      char efeito[260],nb[160];
      if(disp==G5_MV_SEM_DECODER&&mv_main>=0&&mv_main<4&&mv_items[mv_main].id[0])
        snprintf(efeito,sizeof efeito,i18n("Toca este canal e pausa %s"),guia_nome_tela(mv_items[mv_main].name,nb,sizeof nb));
      else snprintf(efeito,sizeof efeito,"%s",i18n("O som passa para este quadro"));
      y+=mv_ilha_linha(852,"aj_arrow-left-right",i18n("Tornar principal"),efeito,NULL,0,x,y,w);
    }
    if(tem_full)y+=mv_ilha_linha(854,"aj_maximize",i18n("Tela cheia"),NULL,NULL,0,x,y,w);
    y+=mv_ilha_linha(850,"aj_tv",i18n("Trocar canal"),NULL,NULL,GF_SETA,x,y,w);
    if(tem_alt){
      char alt[220];
      snprintf(alt,sizeof alt,i18n("Também em %s"),mv_alts[0].fonte_nome);
      y+=mv_ilha_linha(851,"aj_repeat",i18n("Trocar fonte"),alt,NULL,GF_SETA,x,y,w);
    }
    if(tem_rem)mv_ilha_linha(853,"aj_x",i18n("Remover canal"),i18n("Deixa este quadro vazio"),NULL,0,x,y,w);
    mv_folha_fechar();
  }
}
static const char *mv_tela_modo(int m){
  return m==4?"multiview-4":m==3?"multiview-3":"multiview-2";
}
static int mv_activate(int id){
  if(strncmp(screen,"multiview-",10))return 0;
  unsigned agora=SDL_GetTicks();
  if(!strcmp(screen,"multiview-slot")){
    if(id==854&&mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]){
      char cid[128];snprintf(cid,sizeof cid,"%s",mv_items[mv_target].id);
      video_mv_parar_todos();mv_slot_ilha_ativo=0;
      gv_voltar();guia_pedir_canal_id(cid);return 1;
    }
    if(id==850){int t=mv_target;g5ui_open("multiview-escolher");mv_target=t;return 1;}
    if(id==851&&mv_nalt){go("multiview-fonte");focus=860;return 1;}
    if(id==852&&!mv_ok_held&&mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]&&mv_target!=mv_main){
      mv_quick_audio_slot(mv_target);   /* mv_tick reopens the two slots on the right decoders */
      pg_tras();focus=mv_target;return 1;
    }
    if(id==853&&mv_target>=0&&mv_target<4){
      memset(&mv_items[mv_target],0,sizeof mv_items[0]);mv_fonte[mv_target][0]=0;
      g5_mv_ctl_set(&mvctl,mv_target,"",NULL,agora);
      if(mv_target==mv_main){mv_main=0;for(int s=0;s<mode;s++)if(mv_items[s].id[0]){mv_main=s;break;}}
      int any=0;for(int s=0;s<mode;s++)if(mv_items[s].id[0]){any=1;break;}
      if(!any&&player_mini_no_guia_ativo())player_fechar_mini();
      pg_tras();focus=mv_target;return 1;
    }
    return 1;
  }
  if(!strcmp(screen,"multiview-fonte")){
    if(id>=860&&id<860+mv_nalt){
      MvPick *p=&mv_alts[id-860];
      if(p->disabled){snprintf(message,sizeof message,"%s",i18n("Fonte no limite"));return 1;}
      mv_items[mv_target]=p->it;snprintf(mv_fonte[mv_target],sizeof mv_fonte[0],"%s",p->fonte_key);
      g5_mv_ctl_set(&mvctl,mv_target,p->it.id,p->fonte_key,agora);mv_born[mv_target]=agora;
      printf("[mv] slot %d: mesma programacao por outra fonte\n",mv_target);fflush(stdout);
      go(mv_tela_modo(mode));focus=mv_target;return 1;
    }
    return 1;
  }
  if(!strcmp(screen,"multiview-escolher")){
    if(id==899){input(5,"Buscar canal",query,0);return 1;}
    if(id>=900&&id<900+npicks){
      MvPick *p=&picks[id-900];
      if(p->header||mv_target<0||mv_target>=mode)return 1;
      if(restricted(&p->it))return 1;
      if(p->disabled){
        /* M-05: ao atingir limite da fonte, substituir o quadro elegivel dessa
         * fonte (preferindo secundario para nao interromper audio) e foca-lo. */
        int j=-1;
        for(int s=0;s<mode;s++)if(s!=mv_main&&mv_items[s].id[0]&&!strcmp(mv_fonte[s],p->fonte_key)){j=s;break;}
        if(j<0&&mv_main>=0&&mv_main<mode&&mv_items[mv_main].id[0]&&!strcmp(mv_fonte[mv_main],p->fonte_key))j=mv_main;
        if(j<0){snprintf(message,sizeof message,"%s",i18n("Fonte no limite"));return 1;}
        mv_items[j]=p->it;g5_mv_ctl_set(&mvctl,j,p->it.id,p->fonte_key,agora);mv_born[j]=agora;
        glem_aviso_curto(i18n("Canal trocado no quadro dessa fonte"));
        go(mv_tela_modo(mode));focus=j;return 1;
      }
      mv_items[mv_target]=p->it;
      snprintf(mv_fonte[mv_target],sizeof mv_fonte[0],"%s",p->fonte_key);
      if(mv_target>=mv_count)mv_count=mv_target+1;
      g5_mv_ctl_set(&mvctl,mv_target,p->it.id,p->fonte_key,agora);mv_born[mv_target]=agora;
      if(!mv_items[mv_main].id[0])mv_main=mv_target;
      go(mv_tela_modo(mode));focus=mv_target;return 1;
    }
    return 1;
  }
  if(!strcmp(screen,"multiview-limite")){if(id==810)pg_tras();return 1;}
  if(id==800||id==801||id==802){
    int ant=mode;
    mv_boxes_step(agora);   /* congela a pose exata antes do retarget T8 */
    mode=id==800?2:id==801?3:4;
    if(mode==3)mv_m2_last_child=1;
    for(int i=ant;i<mode;i++)mv_born[i]=agora;   /* novos quadros entram com fade/escala */
    if(mv_main>=mode){mv_main=0;for(int s=0;s<mode;s++)if(mv_items[s].id[0]){mv_main=s;break;}}
    mv_boxes_step(agora);   /* inicia T8 (t=0) com origem congelada nas caixas visiveis */
    go(mv_tela_modo(mode));focus=id;
    if(player_mini_no_guia_ativo()){float x,y,w,h;g5ui_multiview_rect(&x,&y,&w,&h);player_mini_no_guia(x,y,w,h);}
    return 1;
  }
  if(id==805){go("multiview-limite");return 1;}
  if(id==806){video_mv_parar_todos();gv_snap_force=1;gv_voltar();return 1;}
  if(id==807){
    if(!mv_ok_held){
      int nxt=-1;
      for(int k=1;k<=mode;k++){int s=(mv_main+k)%mode;if(mv_items[s].id[0]&&!restricted(&mv_items[s])){nxt=s;break;}}
      if(nxt>=0)mv_quick_audio_slot(nxt);
    }
    return 1;
  }
  if(id>=0&&id<mode){
    mv_target=id;
    if(mv_items[id].id[0]&&restricted(&mv_items[id])){snprintf(previous,sizeof previous,"%s",screen);locked_item=mv_items[id];locked_item.kind=G5_LIVE;go("parental-canal-bloqueado");return 1;}
    if(mv_items[id].id[0]&&(id==mv_main?video_falhou():mv_disp[id]==G5_MV_ERRO)){
      /* M-10: OK tenta de novo na hora, com as quatro tentativas inteiras. */
      g5_mv_ctl_set(&mvctl,id,"",NULL,agora);mv_disp[id]=G5_MV_ABRINDO;
      return 1;
    }
    if(mv_items[id].id[0]){
      mv_alts_build();
      mv_slot_ilha_ativo=0;
      go("multiview-slot");
      focus=(id!=mv_main)?852:854;   /* M-06: abre em Tornar principal (852) quando aplicavel */
    }else{
      g5ui_open("multiview-escolher");
    }
    return 1;
  }
  return 1;
}
static int mv_event_keyup(SDL_Keycode k){
  if(!strncmp(screen,"multiview-",10)&&(k==SDLK_RETURN||k==SDLK_KP_ENTER)){
    mv_ok_held=0;return 1;
  }
  return 0;
}
static int mv_event_keydown(SDL_Keycode k,int repeat){
  if(strncmp(screen,"multiview-",10))return 0;
  if(k==SDLK_RETURN||k==SDLK_KP_ENTER){
    if(repeat||mv_ok_held){mv_ok_held=1;return 1;}
  }else mv_ok_held=0;
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE){
    if(repeat)return 1;
    if(!modal_tela(screen)){
      video_mv_parar_todos();
      gv_snap_force=1;
    }
    return 0;
  }
  if(k==SDLK_TAB)return 1;   /* Multiview tem barra propria, sem nav legado */
  if((!strcmp(screen,"multiview-2")||!strcmp(screen,"multiview-3")||!strcmp(screen,"multiview-4"))&&
     (k==SDLK_a||k==SDLK_SPACE||k==SDLK_AUDIOPLAY||k==SDLK_m)){
    if(!repeat&&!mv_ok_held&&focus>=0&&focus<mode)mv_quick_audio_slot(focus);
    return 1;
  }
  return 0;
}
static int mv_event_arrow(SDL_Keycode k){
  if(strncmp(screen,"multiview-",10))return 0;
  if(!strcmp(screen,"multiview-slot")){
    if(k==SDLK_UP||k==SDLK_DOWN){
      int ids[5],n=0;
      G5Item *it=mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]?&mv_items[mv_target]:NULL;
      if(it&&mv_target!=mv_main)ids[n++]=852;
      if(it)ids[n++]=854;
      ids[n++]=850;
      if(it&&mv_nalt>0)ids[n++]=851;
      if(it)ids[n++]=853;
      int pos=-1;for(int i=0;i<n;i++)if(ids[i]==focus){pos=i;break;}
      if(pos<0&&n>0)focus=ids[0];
      else if(k==SDLK_DOWN&&pos+1<n)focus=ids[pos+1];
      else if(k==SDLK_UP&&pos>0)focus=ids[pos-1];
    }
    return 1;
  }
  if(!strcmp(screen,"multiview-fonte")&&(k==SDLK_UP||k==SDLK_DOWN)&&mv_nalt>0){
    if(focus<860||focus>=860+mv_nalt)focus=860;
    else focus=860+(focus-860+(k==SDLK_DOWN?1:-1)+mv_nalt)%mv_nalt;
    return 1;
  }
  if(!strcmp(screen,"multiview-escolher")&&(k==SDLK_UP||k==SDLK_DOWN)&&focus>=900&&focus<900+npicks){
    int t=focus-900+(k==SDLK_DOWN?1:-1);
    while(t>=0&&t<npicks&&picks[t].header)t+=(k==SDLK_DOWN?1:-1);
    if(t>=0&&t<npicks){focus=900+t;return 1;}
    if(k==SDLK_UP){focus=899;return 1;}
  }
  if(!modal_tela(screen)&&focus>=0&&focus<mode){
    if(mode==2){
      if(k==SDLK_RIGHT&&focus==0){focus=1;return 1;}
      if(k==SDLK_LEFT&&focus==1){focus=0;return 1;}
      if(k==SDLK_UP){focus=focus==0?800:805;return 1;}
      return 1;
    }
    if(mode==3){
      if(focus==0){
        if(k==SDLK_RIGHT){focus=(mv_m2_last_child==2)?2:1;return 1;}
        if(k==SDLK_UP){focus=801;return 1;}
        return 1;
      }
      if(focus==1){
        mv_m2_last_child=1;
        if(k==SDLK_DOWN){mv_m2_last_child=2;focus=2;return 1;}
        if(k==SDLK_LEFT){mv_m2_last_child=1;focus=0;return 1;}
        if(k==SDLK_UP){focus=805;return 1;}
        return 1;
      }
      if(focus==2){
        mv_m2_last_child=2;
        if(k==SDLK_UP){mv_m2_last_child=1;focus=1;return 1;}
        if(k==SDLK_LEFT){mv_m2_last_child=2;focus=0;return 1;}
        return 1;
      }
    }
    if(mode==4){
      if(k==SDLK_RIGHT&&(focus%2)==0){focus+=1;return 1;}
      if(k==SDLK_LEFT&&(focus%2)==1){focus-=1;return 1;}
      if(k==SDLK_DOWN&&focus<2){focus+=2;return 1;}
      if(k==SDLK_UP&&focus>=2){focus-=2;return 1;}
      if(k==SDLK_UP&&focus<2){focus=focus==0?802:805;return 1;}
      return 1;
    }
  }
  if(!modal_tela(screen)&&(focus==800||focus==801||focus==802||focus==805||focus==806)){
    static const int bar[5]={800,801,802,805,806};
    int pos=-1;for(int i=0;i<5;i++)if(bar[i]==focus){pos=i;break;}
    if(k==SDLK_RIGHT&&pos>=0&&pos<4){focus=bar[pos+1];return 1;}
    if(k==SDLK_LEFT&&pos>0){focus=bar[pos-1];return 1;}
    if(k==SDLK_DOWN){focus=(focus==805||focus==806)&&mode>=2?1:0;return 1;}
    return 1;
  }
  nav_spatial(k);
  return 1;
}
void g5ui_multiview_jogos(const struct CanalListaJuntos *j){
  int m=j->n>3?4:j->n>2?3:2;
  memset(mv_jogo,0,sizeof mv_jogo);memset(mv_jogo_canal,0,sizeof mv_jogo_canal);
  g5ui_open(mv_tela_modo(m));   /* poe no quadro 0 o canal do ar */
  mv_target=-1;
  for(int i=0;i<j->n&&i<4;i++){
    if(i||strcmp(mv_items[0].id,j->id[0])){
      const char *id;int g=-1;MvPick p;
      for(int k=0;guia_canal_regra_campos(k,NULL,NULL,NULL,NULL,NULL);k++)if(guia_canal_campos(k,&id,NULL,NULL,NULL,NULL)&&!strcmp(id,j->id[i])){g=k;break;}
      if(g<0)continue;
      mv_pick_fill(&p,g,NULL);mv_items[i]=p.it;snprintf(mv_fonte[i],sizeof mv_fonte[0],"%s",p.fonte_key);
      if(i)mv_born[i]=SDL_GetTicks();
      if(i>=mv_count)mv_count=i+1;
    }
    mv_jogo[i]=j->ev[i];snprintf(mv_jogo_canal[i],sizeof mv_jogo_canal[0],"%s",mv_items[i].id);
  }
  mv_target=0;focus=0;
}
