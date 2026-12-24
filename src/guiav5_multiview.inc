/* Multiview (M-01..M-06, T8) — layout 16:9 exato, audio unico, limites claros
 * de TV e fonte, transicao T8 (F05Trecho 320 ms B(p) / 120 ms reduzido) e
 * folha de acoes M-06 em Ilha T5 640 px (1232,31).
 * Incluido por src/guiav5ui.c apos guiav5_doca.inc (acesso a gd_folha_corpo_w e f05_mov.h). */

#define MV_CTRL_Y 40.0f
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

static GfxRect mv_rect(int i){
  G5MvRect rs[4];
  g5_mv_layout(mode,48.0f,MV_AREA_Y,1824.0f,MV_AREA_H,24.0f,rs);
  return i>=0&&i<4?(GfxRect){rs[i].x,rs[i].y,rs[i].w,rs[i].h}:(GfxRect){0,0,0,0};
}

/* Lista unica de caixas por quadro (T8: F05Trecho 320 ms B(p); reduzido: snap).
 * Consumida igualmente pelo video principal, decodificadores extras, recortes,
 * overlays e hitboxes. */
static void mv_boxes_step(Uint32 agora){
  G5MvRect target[4];
  int m=g5_mv_layout(mode,48.0f,MV_AREA_Y,1824.0f,MV_AREA_H,24.0f,target);
  int red=gv_reduzir_movimento();
  double dt_ms=0.0;
  if(mv_box_ms&&agora>mv_box_ms)dt_ms=(double)(agora-mv_box_ms);
  mv_box_ms=agora;
  if(mv_box_mode!=m){
    for(int i=m;i<4;i++){mv_box[i].ok=0;mv_glide[i].ok=0;}
    mv_box_mode=m;
  }
  for(int i=0;i<m;i++){
    if(!mv_glide[i].ok||!mv_box[i].ok){
      GfxRect r0=mv_rect(i);
      if(i==0)mv_m2_last_child=1;
      f05_trecho_iniciar(&mv_box[i].x,r0.x,r0.x,0.0);
      f05_trecho_iniciar(&mv_box[i].y,r0.y,r0.y,0.0);
      f05_trecho_iniciar(&mv_box[i].w,r0.w,r0.w,0.0);
      f05_trecho_iniciar(&mv_box[i].h,r0.h,r0.h,0.0);
      mv_box[i].ok=1;
      mv_glide[i].ok=1;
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
  if(n<=1)snprintf(buf,cap,"%s",i18n("Esta TV decodifica 1 canal por vez"));
  else snprintf(buf,cap,i18n("Esta TV decodifica %d canais por vez"),n);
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
static void mv_label_c(TxtEstilo st,const char *s,float cx,float y,float maxw){
  TxtLinha l=txt_linha_corta_bruta(st,s,GFX_TOK_BYTES(NV_C_GLASS_FG),255,maxw);
  txt_desenhar(l,cx-(float)l.w/2.0f,y);
}
static float mv_pill_w(const char *icon,const char *txt){
  return (icon?24.0f+20.0f+8.0f:24.0f)+gd_larg(GD_BODYL,txt)+24.0f;
}
static float mv_pill(int id,const char *icon,const char *txt,float x,float y,int sel){
  float h=56.0f,w=mv_pill_w(icon,txt);
  GfxRect r={x,y,w,h};
  int f=nav<0&&focus==id&&!sem_foco;
  int sol=!ajustes_vidro();
  if(f)plrui_pilula_foco(foco_rect(r),1);
  else if(sel)gd_cor(r,h*0.5f,sol?NV_C_SOLID_SEG_ON:NV_C_GLASS_SEG_ON,1);
  else gd_cor(r,h*0.5f,sol?NV_C_SOLID_KEY:NV_C_GLASS_KEY,1);
  unsigned ink=f?gd_tinta_foco():NV_C_TEXT_PRIMARY;
  float tx=x+24.0f;
  if(icon&&icon[0]){gd_icone(icon,tx,y+(h-20.0f)*0.5f,20.0f,ink);tx+=28.0f;}
  gd_tx(GD_BODYL,txt,ink,tx,y+(h-gd_caixa(GD_BODYL))*0.5f,w-(tx-x)-20.0f);
  if(!sem_foco){ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);reg_focus(id,r.x,r.y,r.w,r.h);}
  return w;
}
/* Control row (M-01..M-05): Multiview + layout pills (2, 1+2, 2x2) + Limits + Back. */
static void mv_topo(void){
  float y=MV_CTRL_Y,x=48.0f;
  x+=gd_tx(GD_TITLE,i18n("Multiview"),NV_C_GLASS_FG,x,y+(56.0f-gd_caixa(GD_TITLE))*0.5f,220.0f)+28.0f;
  static const char *const m_ico[3]={"aj_columns-2","aj_layout-panel-left","aj_layout-grid"};
  static const char *const m_lbl[3]={"2","1 + 2","2 × 2"};
  for(int i=0;i<3;i++){
    int m=i==0?2:i==1?3:4;
    x+=mv_pill(800+i,m_ico[i],m_lbl[i],x,y,mode==m)+12.0f;
  }
  const char *l1=i18n("Limites desta TV"),*l2=i18n("Voltar ao guia");
  float w2=mv_pill_w("aj_arrow-left",l2),w1=mv_pill_w("aj_info",l1);
  mv_pill(806,"aj_arrow-left",l2,1872.0f-w2,y,0);
  mv_pill(805,"aj_info",l1,1872.0f-w2-w1-12.0f,y,0);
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
/* Overlay of a filled slot (M-01..M-05):
 * - Focus is indicated by the light bottom-left caption pill (never a gray focus box over video).
 * - Audio owner shows ONLY a single circular speaker icon at top-right (never duplicated, no text). */
static void mv_slot_overlay(int i,G5Item *it,GfxRect r,int focused,int blocked){
  char fonte[96],disp[160],sub[128];
  mv_fonte_nome(mv_fonte[i],fonte,sizeof fonte);
  int cnum=mv_canal_num(it->id);
  if(cnum>0)snprintf(sub,sizeof sub,i18n("Canal %d"),cnum);
  else snprintf(sub,sizeof sub,"%s",fonte);
  const char *ndisp=restricted(it)?i18n("Conteúdo bloqueado"):guia_nome_tela(it->name,disp,sizeof disp);
  if(!blocked){
    float sh=fminf(128.0f,r.h*0.45f);
    gfx_veu_css((GfxRect){r.x,r.y+r.h-sh,r.w,sh},0,0,1.0f,GFX_TOK_A(NV_C_FLOW00_MEDIA_LABEL_SCRIM));
    TxtEstilo et=txt_papel(NV_TXT_BODY_L_SIZE,NV_TXT_TITLE_WEIGHT);
    float maxtw=r.w-64.0f;
    unsigned nink=focused?NV_C_OSK_FOCUS_INK:NV_C_TEXT_PRIMARY;
    unsigned sink=focused?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG_66;
    TxtLinha ln=txt_linha_corta_bruta(et,ndisp,GFX_TOK_BYTES(nink),255,maxtw);
    float sw=fminf(maxtw,gd_larg(GD_CAP,sub));
    float tw=fmaxf((float)ln.w,sw);
    if(focused){
      float pw=fminf(r.w-40.0f,tw+36.0f),ph=68.0f;
      GfxRect cr={r.x+20.0f,r.y+r.h-ph-20.0f,pw,ph};
      gd_cor(cr,NV_R_CARD,NV_C_OSK_FOCUS_PAPER,1);
      txt_desenhar(ln,cr.x+18.0f,cr.y+10.0f);
      gd_tx(GD_CAP,sub,sink,cr.x+18.0f,cr.y+40.0f,pw-36.0f);
    }else{
      txt_desenhar(ln,r.x+24.0f,r.y+r.h-74.0f);
      gd_tx(GD_CAP,sub,sink,r.x+24.0f,r.y+r.h-44.0f,maxtw);
    }
  }
  if(i==mv_main){
    GfxRect b={r.x+r.w-20.0f-56.0f,r.y+20.0f,56.0f,56.0f};
    gd_cor(b,28.0f,NV_C_FLOW00_MINI_HOME_SCRIM,1);
    gd_icone("aj_volume-2",b.x+16.0f,b.y+16.0f,24.0f,NV_C_GLASS_FG);
  }
}
static void mv_slot_ext_legenda(int i,G5Item *it,GfxRect r){
  if(!it||restricted(it))return;
  if(mode==4)return;
  if(mode==3&&i!=0)return;
  EpgProg pa,pn;
  time_t now=time(NULL);
  char disp[160],hi[16],prox[240];
  int tem_pa=guia_programa_agora(it->id,now,&pa)&&pa.titulo&&pa.titulo[0];
  const char *tit=tem_pa?pa.titulo:guia_nome_tela(it->name,disp,sizeof disp);
  gd_tx(GD_TITLE,tit,NV_C_TEXT_PRIMARY,r.x,r.y+r.h+30.0f,r.w);
  if(guia_programa_proximo(it->id,now,0,&pn)&&pn.titulo&&pn.titulo[0]){
    gv_hora(pn.ini,hi,sizeof hi);
    snprintf(prox,sizeof prox,i18n("A seguir · %s · %s"),hi,pn.titulo);
    gd_tx(GD_BODYL,prox,NV_C_GLASS_FG_66,r.x,r.y+r.h+82.0f,r.w);
  }
}
static void mv_slot(int i){
  GfxRect r=mv_rect_anim(i);
  G5Item *it=mv_items[i].id[0]?&mv_items[i]:NULL;
  int focused=nav<0&&focus==i&&!sem_foco;
  int red=gv_reduzir_movimento();
  float t=1.0f;
  if(it&&mv_born[i]){
    Uint32 el=SDL_GetTicks()-mv_born[i];
    double dur=red?F05_DUR_REDUZIDO_MS:(double)MV_BORN_MS;
    double u=f05_sat((double)el/dur);
    t=red?(float)u:(float)f05_B(u);
    if(u>=1.0)mv_born[i]=0;
  }
  float og=gfx_opacidade_grupo;
  if(t<1.0f){
    if(!red)gfx_transformar(r.x+r.w*0.5f,r.y+r.h*0.5f,(float)f05_mix(0.94,1.0,t),0,0);
    gfx_opacidade_grupo=og*t;
  }
  int principal=(i==mv_main);
  int live=it&&principal&&player_mini_no_guia_ativo()&&video_pronto();
  /* Plano HW unico (video_mv_max()==0): nunca compor segundo furo de video; arte na 2a caixa. */
  int extra_live=it&&!principal&&video_mv_max()>0&&mv_extra_on[i]&&video_mv_estado(mv_decoder(i))==2;
  int disp=it?(principal?(video_falhou()?G5_MV_ERRO:live||mvctl.slot[i].estado==G5_MV_TOCANDO?G5_MV_TOCANDO:G5_MV_ABRINDO):mv_disp[i]):G5_MV_VAZIO;
  int blocked=it&&(disp==G5_MV_SEM_FONTE||disp==G5_MV_SEM_DECODER||disp==G5_MV_ERRO);
  gd_cor(r,MV_SLOT_R,NV_C_SOLID_CHIP,1);
  if(live||extra_live)gfx_furo_raio(r,MV_SLOT_R/r.h);
  else if(it&&it->poster[0]&&!restricted(it)){
    GLuint tx=tex_obter_larg(it->poster,r.w);
    if(tx)gfx_rect(r,tx,GFX_CARD,0,0,0,MV_SLOT_R/r.h,1,1,1,1);
  }
  if(!it){
    /* M-05: vaga vazia com cartao claro quando em foco; nenhum decodificador instanciado. */
    float cw=fminf(r.w-64.0f,360.0f),ch=fminf(r.h-48.0f,180.0f);
    GfxRect card={r.x+(r.w-cw)*0.5f,r.y+(r.h-ch)*0.5f,cw,ch};
    gd_cor(card,NV_R_CONTAINER,focused?NV_C_OSK_FOCUS_PAPER:NV_C_GLASS_KEY,1);
    unsigned ink=focused?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG;
    unsigned subink=focused?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG_66;
    gd_icone("aj_plus",card.x+(card.w-44.0f)*0.5f,card.y+26.0f,44.0f,ink);
    const char *add=i18n("Adicionar canal");
    float aw=fminf(cw-32.0f,gd_larg(GD_BODYL,add));
    gd_tx(GD_BODYL,add,ink,card.x+(card.w-aw)*0.5f,card.y+88.0f,cw-32.0f);
    char cap_txt[128];mv_txt_decoders(video_mv_max()+1,cap_txt,sizeof cap_txt);
    float sw=fminf(cw-32.0f,gd_larg(GD_CAP,cap_txt));
    gd_tx(GD_CAP,cap_txt,subink,card.x+(card.w-sw)*0.5f,card.y+122.0f,cw-32.0f);
  }else{
    if(blocked){
      if(it->poster[0]&&!restricted(it))gd_cor(r,MV_SLOT_R,NV_C_GLASS_BG,0.72f);
      const char *icon=disp==G5_MV_ERRO?"aj_refresh-cw":disp==G5_MV_SEM_FONTE?"aj_lock":"aj_monitor-x";
      char reason[160],sub_msg[160];
      if(disp==G5_MV_SEM_FONTE){
        int cap=mv_cap(mv_fonte[i]);
        if(cap>0)mv_txt_fonte_cap(cap,reason,sizeof reason);
        else snprintf(reason,sizeof reason,"%s",i18n("Só toca no quadro principal"));
        snprintf(sub_msg,sizeof sub_msg,"%s",i18n("Só toca no quadro principal"));
      }else if(disp==G5_MV_SEM_DECODER){
        mv_txt_decoders(video_mv_max()+1,reason,sizeof reason);
        snprintf(sub_msg,sizeof sub_msg,"%s",i18n("Só toca no quadro principal"));
      }else{
        snprintf(reason,sizeof reason,"%s",i18n(mvctl.slot[i].tentativas<4?"Erro no canal — tentando de novo":"Erro no canal"));
        mv_fonte_nome(mv_fonte[i],sub_msg,sizeof sub_msg);
      }
      float cw=fminf(r.w-64.0f,804.0f),ch=fminf(r.h-48.0f,148.0f);
      GfxRect card={r.x+(r.w-cw)*0.5f,r.y+(r.h-ch)*0.5f,cw,ch};
      gd_cor(card,NV_R_CARD,focused?NV_C_OSK_FOCUS_PAPER:NV_C_SOLID_SEG_ON,1);
      unsigned ink=focused?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG;
      unsigned subink=focused?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG_66;
      gd_icone(icon,card.x+24.0f,card.y+20.0f,36.0f,ink);
      gd_tx(GD_TITLE,reason,ink,card.x+24.0f,card.y+64.0f,cw-48.0f);
      gd_tx(GD_BODY,sub_msg,subink,card.x+24.0f,card.y+106.0f,cw-48.0f);
    }else if(disp==G5_MV_ABRINDO){
      mv_label_c(TXT_ILHA_SUB,i18n("Abrindo…"),r.x+r.w*0.5f,r.y+r.h*0.5f,300.0f);
    }
    mv_slot_overlay(i,it,r,focused,blocked);
  }
  if(live&&!player_janela_animando(NULL,NULL,NULL,NULL))player_mini_no_guia(r.x,r.y,r.w,r.h);
  if(focused&&ajustes_vidro_contorno()&&r.h>0){
    GfxRect fr=foco_rect(r);
    gfx_anel_fora(fr,MV_SLOT_R/fr.h,4,2.5f,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),0.9f);
  }
  if(!sem_foco){
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,i,0);
    reg_focus(i,r.x,r.y,r.w,r.h);
  }
  if(t<1.0f){if(!red)gfx_sem_transformar();gfx_opacidade_grupo=og;}
  if(it&&!blocked)mv_slot_ext_legenda(i,it,r);
}
static void multiview_screen(void){
  mv_boxes_step(SDL_GetTicks());
  /* Cobre gv_topbar() legado com o canvas proprio do Multiview (M-01..M-05). */
  gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_GLASS_BG,1);
  if(!sem_foco)ponteiro_camada();
  mv_topo();
  for(int i=0;i<mode;i++)mv_slot(i);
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
  mv_boxes_step(agora);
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

/* Linha interativa da folha M-06 (Ilha T5 640 px): foco claro de alto contraste,
 * sem depender de gv_is(screen) e sem registrar hitboxes quando sem_foco==1. */
static float mv_ilha_linha(int id,const char *icon,const char *rot,const char *apoio,float x,float y,float w){
  float h=apoio&&apoio[0]?68.0f:54.0f;
  GfxRect r={x,y,w,h};
  int f=nav<0&&focus==id&&!sem_foco;
  if(f)gd_cor(r,NV_R_TILE,NV_C_OSK_FOCUS_PAPER,1);
  unsigned ink=f?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG;
  unsigned subink=f?NV_C_OSK_FOCUS_INK:NV_C_GLASS_FG_66;
  if(icon&&icon[0])gd_icone(icon,x+20.0f,y+(h-24.0f)*0.5f,24.0f,ink);
  float tw=w-80.0f;
  if(apoio&&apoio[0]){
    gd_tx(GD_BODYL,rot,ink,x+60.0f,y+10.0f,tw);
    gd_tx(GD_CAP,apoio,subink,x+60.0f,y+39.0f,tw);
  }else{
    gd_tx(GD_BODYL,rot,ink,x+60.0f,y+(h-gd_caixa(GD_BODYL))*0.5f,tw);
  }
  if(!sem_foco){
    ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
    reg_focus(id,r.x,r.y,r.w,r.h);
  }
  return h;
}

static void mv_modal_draw(const char *s){
  if(!strcmp(s,"multiview-escolher")){
    /* Channel picker: sheet over Multiview, search on top, results grouped by
     * source. A source at its connection limit keeps its rows visible but
     * disabled, with the reason; selecting one replaces that source's slot. */
    static char ultima[140];if(strcmp(ultima,query)){snprintf(ultima,sizeof ultima,"%s",query);mv_picker_build();}
    if(!sem_foco)ponteiro_camada();
    modal(1050,128,822,848);
    label(TXT_ILHA_SUB,i18n("Multiview"),1094,174,600,1);
    label(TXT_TITULO2,i18n(mv_target>=0&&mv_target<mode&&mv_items[mv_target].id[0]?"Trocar canal":"Adicionar canal"),1094,214,700,0);
    button(899,query[0]?query:i18n("Buscar canal"),"aj_search",1094,284,734,64,0);
    static int start;
    if(focus==899||start>=npicks)start=0;
    if(focus>=900&&focus<900+npicks){
      int target=focus-900,height=0;
      if(start>target)start=target;
      for(int i=start;i<=target;i++)height+=picks[i].header?84:72;
      while(height>900-364&&start<target)height-=picks[start++].header?84:72;
    }
    float y=364;
    for(int i=start;i<npicks&&y+(picks[i].header?84:64)<=900;i++){
      MvPick *p=&picks[i];
      if(p->header){
        GfxRect hr={1094,y+22,734,1};gd_cor(hr,0,NV_C_GLASS_DIVIDER,1);
        label(TXT_ILHA_SUB,p->fonte_nome,1094,y+32,420,1);
        if(p->cap>0){char c8[96];mv_txt_fonte_cap(p->cap,c8,sizeof c8);label(TXT_ILHA_SUB,c8,1530,y+32,298,1);}
        y+=84;continue;
      }
      GfxRect r={1094,y,734,64};
      int focused=nav<0&&focus==900+i&&!sem_foco;
      if(focused)plrui_linha_foco(foco_rect(r),20,1);
      unsigned ink=p->disabled?NV_C_GLASS_FG_45:NV_C_GLASS_FG;
      if(p->fav)gd_icone("aj_star",r.x+22,y+20,24,ink);
      TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_CORPO,p->it.name,GFX_TOK_BYTES(ink),255,p->disabled?300:600);
      txt_desenhar(l,r.x+58,y+(64-(float)l.h)/2);
      if(p->disabled)label(TXT_ILHA_SUB,i18n("Fonte no limite"),r.x+r.w-230,y+22,214,1);
      if(!sem_foco){ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,900+i,0);reg_focus(900+i,r.x,r.y,r.w,r.h);}
      y+=72;
    }
    if(!npicks)label(TXT_ILHA_CORPO,i18n("Nenhum canal na lista"),1094,380,700,1);
  }
  if(!strcmp(s,"multiview-slot")){
    /* M-06: Ilha T5 a direita, largura 640 em (1232, 31). */
    Uint32 agora=SDL_GetTicks();
    int red=gv_reduzir_movimento();
    int abrindo=!sem_foco;
    if(abrindo){
      if(!mv_slot_ilha_ativo||!mv_slot_ilha.abrindo){
        f05_ilha_iniciar_abrir(&mv_slot_ilha,red);
        mv_slot_ilha_ms=agora;
        mv_slot_ilha_ativo=1;
      }
    }else if(mv_slot_ilha_ativo&&mv_slot_ilha.abrindo){
      f05_ilha_iniciar_fechar(&mv_slot_ilha,red);
      mv_slot_ilha_ms=agora;
    }
    if(mv_slot_ilha_ativo){
      double dt_ms=agora>mv_slot_ilha_ms?(double)(agora-mv_slot_ilha_ms):0.0;
      mv_slot_ilha_ms=agora;
      f05_ilha_avancar(&mv_slot_ilha,dt_ms);
      if(!mv_slot_ilha.ativa)mv_slot_ilha_ativo=0;
    }
    float k_ant=gd_ilha_k,a_ant=gd_ilha_a;
    int sem_pont_ant=gd_sem_ponteiro;
    float veu_a=mv_slot_ilha_ativo?(float)f05_ilha_veu_alfa_atual(&mv_slot_ilha):(abrindo?1.0f:0.0f);
    gd_ilha_k=mv_slot_ilha_ativo?(float)f05_ilha_caixa_frac(&mv_slot_ilha):(abrindo?1.0f:0.0f);
    gd_ilha_a=mv_slot_ilha_ativo?(float)f05_ilha_conteudo_alfa_atual(&mv_slot_ilha):(abrindo?1.0f:0.0f);
    if(sem_foco)gd_sem_ponteiro=1;
    else ponteiro_camada();
    gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_FLOW00_HERO_SCRIM_65,veu_a);
    G5Item *it=mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]?&mv_items[mv_target]:NULL;
    int disp=it?(mv_target==mv_main?G5_MV_TOCANDO:mv_disp[mv_target]):G5_MV_VAZIO;
    int tem_aviso=disp==G5_MV_SEM_DECODER||disp==G5_MV_SEM_FONTE;
    int tem_main=it&&mv_target!=mv_main;
    int tem_full=it!=NULL;
    int tem_alt=it&&mv_nalt>0;
    int tem_rem=it!=NULL;
    float mh=118.0f+(tem_aviso?38.0f:0.0f)+(tem_main?80.0f:0.0f)+(tem_full?66.0f:0.0f)+66.0f+(tem_alt?80.0f:0.0f)+(tem_rem?66.0f:0.0f)+24.0f-GD_ILHA_Y;
    char disp_nome[160],tit[200];
    if(it)snprintf(tit,sizeof tit,"%s",guia_nome_tela(it->name,disp_nome,sizeof disp_nome));
    else snprintf(tit,sizeof tit,"%s",i18n("Multiview"));
    GfxRect box=gd_folha_corpo_w(640,(int)(mh+0.5f),tit);
    float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD,y=118.0f;
    if(tem_aviso){
      char av[160];
      if(disp==G5_MV_SEM_DECODER)mv_txt_decoders(video_mv_max()+1,av,sizeof av);
      else{int cap=mv_cap(mv_fonte[mv_target]);if(cap>0)mv_txt_fonte_cap(cap,av,sizeof av);else snprintf(av,sizeof av,"%s",i18n("Só toca no quadro principal"));}
      gd_tx(GD_BODY,av,NV_C_GLASS_FG_88,x,y,w);
      y+=38.0f;
    }
    if(tem_main){
      char fonte[96];mv_fonte_nome(mv_fonte[mv_target],fonte,sizeof fonte);
      y+=mv_ilha_linha(852,"aj_arrow-left-right",i18n("Tornar principal"),fonte,x,y,w)+12.0f;
    }
    if(tem_full)y+=mv_ilha_linha(854,"aj_maximize-2",i18n("Tela cheia"),NULL,x,y,w)+12.0f;
    y+=mv_ilha_linha(850,"aj_tv",i18n("Trocar canal"),NULL,x,y,w)+12.0f;
    if(tem_alt)y+=mv_ilha_linha(851,"aj_refresh-cw",i18n("Trocar fonte"),mv_alts[0].fonte_nome,x,y,w)+12.0f;
    if(tem_rem)mv_ilha_linha(853,"aj_x",i18n("Remover canal"),NULL,x,y,w);
    gd_folha_fim();
    gd_ilha_k=k_ant;gd_ilha_a=a_ant;gd_sem_ponteiro=sem_pont_ant;
  }
  if(!strcmp(s,"multiview-fonte")){
    /* Same channel from another configured source, with the capacity left. */
    static int alt_off;
    if(!sem_foco)ponteiro_camada();
    int vis=mv_nalt>6?6:(mv_nalt>0?mv_nalt:1);
    if(focus>=860&&focus<860+mv_nalt){
      int idx=focus-860;
      if(idx<alt_off)alt_off=idx;
      if(idx>=alt_off+vis)alt_off=idx-vis+1;
    }else if(focus<860)alt_off=0;
    if(alt_off>mv_nalt-vis)alt_off=mv_nalt>vis?mv_nalt-vis:0;
    float mh=300+82*vis,my=(1080-mh)*0.5f;
    modal(630,my,660,mh);
    label(TXT_ILHA_SUB,i18n("Multiview"),678,my+52,560,1);
    label(TXT_TITULO2,i18n("Trocar fonte"),678,my+92,560,0);
    label(TXT_ILHA_CORPO,i18n("O mesmo canal por outra fonte configurada."),678,my+174,560,1);
    float y=my+246;
    for(int i=alt_off;i<mv_nalt&&i<alt_off+vis;i++){
      MvPick *p=&mv_alts[i];
      GfxRect r={678,y,564,64};
      int focused=nav<0&&focus==860+i&&!sem_foco;
      if(focused)plrui_linha_foco(foco_rect(r),20,1);
      unsigned ink=p->disabled?NV_C_GLASS_FG_45:NV_C_GLASS_FG;
      TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_CORPO,p->fonte_nome,GFX_TOK_BYTES(ink),255,280);
      txt_desenhar(l,r.x+24,y+(64-(float)l.h)/2);
      char cap[96];
      if(p->disabled)snprintf(cap,sizeof cap,"%s",i18n("Fonte no limite"));
      else mv_txt_fonte_cap(p->cap,cap,sizeof cap);
      label(TXT_ILHA_SUB,cap,r.x+r.w-260,y+22,244,1);
      if(!sem_foco){ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,860+i,0);reg_focus(860+i,r.x,r.y,r.w,r.h);}
      y+=82;
    }
    if(!mv_nalt)label(TXT_ILHA_CORPO,i18n("Nenhuma outra fonte tem este canal."),678,my+260,560,1);
  }
  if(!strcmp(s,"multiview-limite")){
    if(!sem_foco)ponteiro_camada();
    int xt=xtream_configurado();
    float mh=xt?650:580,my=(1080-mh)*0.5f;
    modal(490,my,940,mh);
    label(TXT_ILHA_SUB,i18n("Multiview"),546,my+53,800,1);label(TXT_TITULO2,i18n("Limites desta TV"),546,my+110,820,0);
    char linha[192];
    mv_txt_decoders(video_mv_max()+1,linha,sizeof linha);
    label(TXT_ILHA_CORPO,linha,546,my+225,820,0);
    float ly=my+295;
    if(xt){mv_txt_fonte_cap(mv_xtream_max(),linha,sizeof linha);label(TXT_ILHA_CORPO,linha,546,ly,820,0);ly+=70;}
    label(TXT_ILHA_CORPO,i18n("Listas M3U e addons não têm limite de conta."),546,ly,820,1);
    label(TXT_ILHA_CORPO,i18n("Um quadro por fonte evita bloqueio da conta."),546,ly+60,820,1);
    button(810,i18n("Entendi"),"aj_check",546,ly+135,820,70,0);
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
      video_mv_parar_todos();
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
