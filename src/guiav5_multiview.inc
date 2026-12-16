/* Multiview (M-01..M-06, T8) extraido mecanicamente de src/guiav5ui.c.
 * Incluido por src/guiav5ui.c apos guiav5_doca.inc (acesso a gd_folha_corpo_w e f05_mov.h). */

void g5ui_multiview_rect(float *x,float *y,float *w,float *h){
  if(gv_is(screen)){
    GfxRect r=gv_preview_rect();*x=r.x;*y=r.y;*w=r.w;*h=r.h;return;
  }
  GfxRect r=mv_rect(mv_main);*x=r.x;*y=r.y;*w=r.w;*h=r.h;
}
/* Slot area below the multiview control row; the slots are always 16:9 and
 * the leftover is letterbox (g5_mv_layout), never a squashed rectangle. */
#define MV_CTRL_Y (layout_desktop_ativo()?204.0f:156.0f)
#define MV_AREA_Y (MV_CTRL_Y+80.0f)
#define MV_AREA_H (1056.0f-MV_AREA_Y)
static GfxRect mv_rect(int i){
  G5MvRect rs[4];
  g5_mv_layout(mode,48,MV_AREA_Y,1824,MV_AREA_H,24,rs);
  return i>=0&&i<4?(GfxRect){rs[i].x,rs[i].y,rs[i].w,rs[i].h}:(GfxRect){0,0,0,0};
}
/* The slot's drawn rect: springs to the target on layout switch (morph). */
static GfxRect mv_rect_anim(int i){return gv_glide(&mv_glide[i],mv_rect(i));}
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
  TxtLinha l=txt_linha_corta_bruta(st,s,243,242,239,255,maxw);txt_desenhar(l,cx-(float)l.w/2,y);
}
/* Mini diagram of a layout for the switch chips: tiny 16:9 blocks. */
static void mv_diagrama(int m,float x,float y,float w,float h,float alfa){
  G5MvRect rs[4];g5_mv_layout(m,x,y,w,h,2.0f,rs);
  for(int i=0;i<m;i++)gfx_cor((GfxRect){rs[i].x,rs[i].y,rs[i].w,rs[i].h},.3f,1,1,1,alfa);
}
/* Control row: kicker, segmented layout switch with mini diagrams, then the
 * global actions. No footer row — the slots own the vertical space. */
static void mv_topo(void){
  label(TXT_ILHA_SUB,i18n("Multiview"),48,MV_CTRL_Y+18,160,1);
  float y=MV_CTRL_Y,h=56,x=228,w=3*108+8;
  if(ajustes_vidro())gfx_cor((GfxRect){x,y,w,h},.5f,1,1,1,T21_SEG_TRACK);
  else gfx_cor((GfxRect){x,y,w,h},.5f,GFX_TOK_RGB(NV_C_SOLID_SEG),1);
  for(int i=0;i<3;i++){
    int m=i==0?2:i==1?3:4,id=800+i;
    GfxRect r={x+4+i*108,y+4,100,h-8};
    int on=mode==m,f=nav<0&&focus==id&&!sem_foco;
    if(f)plrui_pilula_foco(foco_rect(r),1);
    else if(on){if(ajustes_vidro())gfx_cor(r,.5f,1,1,1,T21_SEG_SELECTED);else gfx_cor(r,.5f,GFX_TOK_RGB(NV_C_SOLID_SEG_ON),1);}
    float c=f?ajustes_tinta_foco()/255.0f:on?.95f:.55f;
    mv_diagrama(m,r.x+10,r.y+(r.h-24)/2,34,24,c*.9f);
    TxtLinha l=txt_linha_bruta(TXT_ILHA_CORPO,i==0?"2":i==1?"1 + 2":"2 × 2",(int)(c*255),(int)(c*255),(int)(c*255),255);
    txt_desenhar(l,r.x+52,r.y+(r.h-(float)l.h)/2);
    if(!sem_foco){ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);reg_focus(id,r.x,r.y,r.w,r.h);}
  }
  {const char *la=i18n("Áudio em foco · A");
   float wa=(float)txt_linha(TXT_ILHA_CORPO,la,243,242,239,255).w+92;
   button(807,la,"aj_volume-2",x+w+16,MV_CTRL_Y,wa,56,0);}
  {const char *l1=i18n("Limites desta TV"),*l2=i18n("Voltar ao guia");
   float w2=(float)txt_linha(TXT_ILHA_CORPO,l2,243,242,239,255).w+92;
   float w1=(float)txt_linha(TXT_ILHA_CORPO,l1,243,242,239,255).w+92;
   button(806,l2,"aj_log-out",1872-w2,MV_CTRL_Y,w2,56,0);
   button(805,l1,"aj_info",1872-w2-w1-12,MV_CTRL_Y,w1,56,0);}
}
static int mv_quick_audio_slot(int slot){
  if(slot<0||slot>=mode||!mv_items[slot].id[0]||restricted(&mv_items[slot]))return 0;
  mv_main=slot;
  char disp[160],msg[220];
  snprintf(msg,sizeof msg,i18n("Áudio principal: %s"),guia_nome_tela(mv_items[slot].name,disp,sizeof disp));
  glem_aviso_curto(msg);
  return 1;
}
/* The overlay of a filled slot: glass chip with channel + source, and the
 * audio badge (accent pill) on the main slot. Never pauses the video. */
static void mv_slot_overlay(int i,G5Item *it,GfxRect r,int live){
  char fonte[96],disp[160];mv_fonte_nome(mv_fonte[i],fonte,sizeof fonte);
  const char *ndisp=restricted(it)?i18n("Conteúdo bloqueado"):guia_nome_tela(it->name,disp,sizeof disp);
  TxtLinha ln=txt_linha_corta_bruta(TXT_ILHA_NOME,ndisp,243,242,239,255,r.w-160);
  TxtLinha lf=txt_linha_corta_bruta(TXT_ILHA_SUB,fonte,154,156,158,255,r.w-160);
  float cw=fminf(r.w-40,fmaxf((float)ln.w,(float)lf.w)+48),chh=74;
  GfxRect cr={r.x+20,r.y+r.h-chh-16,cw,chh};
  plrui_material_video(cr,22,1);
  txt_desenhar(ln,cr.x+24,cr.y+12);
  txt_desenhar(lf,cr.x+24,cr.y+46);
  if(i==mv_main){
    float ar,ag,ab;ajustes_acento(&ar,&ag,&ab);
    TxtLinha la=txt_linha_bruta(TXT_ILHA_CORPO,i18n("Áudio"),(int)(ar*255),(int)(ag*255),(int)(ab*255),255);
    GfxRect b={r.x+r.w-(float)la.w-96,r.y+18,(float)la.w+78,44};
    plrui_material_video(b,22,1);
    gfx_cor(b,.5f,ar,ag,ab,.22f);
    gfx_icone((GfxRect){b.x+16,b.y+10,24,24},"aj_volume-2",ar,ag,ab,1);
    txt_desenhar(la,b.x+50,b.y+(44-(float)la.h)/2);
  }else if(nav<0&&focus==i&&!sem_foco&&!restricted(it)){
    TxtLinha la=txt_linha_bruta(TXT_ILHA_SUB,i18n("Áudio · A"),220,222,226,255);
    GfxRect b={r.x+r.w-(float)la.w-52,r.y+18,(float)la.w+34,38};
    plrui_material_video(b,19,1);
    txt_desenhar(la,b.x+17,b.y+(38-(float)la.h)/2);
  }
  (void)live;
}
static void mv_slot(int i){
  GfxRect r=mv_rect_anim(i),alvo=mv_rect(i);
  G5Item *it=mv_items[i].id[0]?&mv_items[i]:NULL;
  int focused=nav<0&&focus==i&&!sem_foco;
  float t=1;
  if(it&&mv_born[i]){float e=(float)(SDL_GetTicks()-mv_born[i])/260.0f;t=anim_suave(e>1?1:e);}
  float og=gfx_opacidade_grupo;
  if(t<1){gfx_transformar(r.x+r.w/2,r.y+r.h/2,anim_mistura(.94f,1,t),0,0);gfx_opacidade_grupo=og*t;}
  int principal=i==mv_main;
  int live=it&&principal&&player_mini_no_guia_ativo()&&video_pronto();
  int extra_live=it&&!principal&&mv_extra_on[i]&&video_mv_estado(mv_decoder(i))==2;
  panel(r.x,r.y,r.w,r.h);
  if(live||extra_live)gfx_furo_raio(r,22/r.h);
  else if(it&&it->poster[0]&&!restricted(it)){GLuint tx=tex_obter_larg(it->poster,r.w);if(tx)gfx_rect(r,tx,GFX_CARD,0,0,0,22/r.h,1,1,1,1);}
  if(!it){
    /* Empty slot: an inviting Add-channel tile, not a grey box. */
    float cx=r.x+r.w/2,cy=r.y+r.h/2;
    gfx_cor((GfxRect){cx-40,cy-78,80,80},.5f,1,1,1,.08f);
    gfx_icone((GfxRect){cx-19,cy-57,38,38},"aj_plus",.95f,.95f,.95f,.9f);
    mv_label_c(TXT_ILHA_NOME,i18n("Adicionar canal"),cx,cy+18,400);
  }else{
    int disp=principal?(video_falhou()?G5_MV_ERRO:live||mvctl.slot[i].estado==G5_MV_TOCANDO?G5_MV_TOCANDO:G5_MV_ABRINDO):mv_disp[i];
    if(disp==G5_MV_SEM_FONTE||disp==G5_MV_SEM_DECODER||disp==G5_MV_ERRO){
      float cx=r.x+r.w/2,cy=r.y+r.h/2;
      if(it&&it->poster[0]&&!restricted(it))gfx_cor(r,22/r.h,GFX_TOK_RGB(NV_C_GLASS_BG),.72f);
      const char *icon=disp==G5_MV_ERRO?"aj_refresh-cw":disp==G5_MV_SEM_FONTE?"aj_lock":"aj_tv-minimal-play";
      char reason[160];
      if(disp==G5_MV_SEM_FONTE){int cap=mv_cap(mv_fonte[i]);
        if(cap>0)snprintf(reason,sizeof reason,i18n("Esta fonte permite %d tela(s)"),cap);
        else snprintf(reason,sizeof reason,"%s",i18n("Só toca no quadro principal"));}
      else if(disp==G5_MV_SEM_DECODER)snprintf(reason,sizeof reason,i18n("Esta TV decodifica %d canal(is) por vez"),video_mv_max()+1);
      else snprintf(reason,sizeof reason,"%s",i18n(mvctl.slot[i].tentativas<4?"Erro no canal — tentando de novo":"Erro no canal"));
      gfx_icone((GfxRect){cx-19,cy-58,38,38},icon,.75f,.75f,.78f,1);
      mv_label_c(TXT_ILHA_CORPO,reason,cx,cy+6,r.w-160);
    }else if(disp==G5_MV_ABRINDO){
      mv_label_c(TXT_ILHA_SUB,i18n("Abrindo…"),r.x+r.w/2,r.y+r.h/2,300);
    }
    mv_slot_overlay(i,it,r,live||extra_live);
  }
  if(live&&!player_janela_animando(NULL,NULL,NULL,NULL))player_mini_no_guia(alvo.x,alvo.y,alvo.w,alvo.h);
  if(focused){
    float ar,ag,ab;ajustes_acento(&ar,&ag,&ab);
    GfxRect fr=foco_rect(alvo);
    gfx_anel_fora(fr,22/fr.h,4,2.5f,ar,ag,ab,.9f);
  }
  if(!sem_foco){ponteiro_alvo(alvo.x,alvo.y,alvo.w,alvo.h,point_focus,point_activate,i,0);
    reg_focus(i,alvo.x,alvo.y,alvo.w,alvo.h);}
  if(t<1){gfx_sem_transformar();gfx_opacidade_grupo=og;}
}
static void multiview_screen(void){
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
  static MvPick raw[192];int nr=0;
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
      if(player_mini_no_guia_ativo()&&video_pronto())g5_mv_ctl_pronto(&mvctl,i);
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
      GfxRect r=mv_rect(i);video_mv_janela(ord,(int)r.x,(int)r.y,(int)r.w,(int)r.h);
    }
  }
}
static void mv_modal_draw(const char *s){
  if(!strcmp(s,"multiview-escolher")){
    /* Channel picker: sheet over Multiview, search on top, results grouped by
     * source. A source at its connection limit keeps its rows visible but
     * disabled, with the reason; selecting one replaces that source's slot. */
    static char ultima[140];if(strcmp(ultima,query)){snprintf(ultima,sizeof ultima,"%s",query);mv_picker_build();}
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
        GfxRect hr={1094,y+22,734,1};gfx_cor(hr,0,1,1,1,.08f);
        label(TXT_ILHA_SUB,p->fonte_nome,1094,y+32,520,1);
        if(p->cap>0){char c8[48];snprintf(c8,sizeof c8,i18n("%d tela(s)"),p->cap);label(TXT_ILHA_SUB,c8,1640,y+32,188,1);}
        y+=84;continue;
      }
      GfxRect r={1094,y,734,64};
      int focused=nav<0&&focus==900+i&&!sem_foco;
      if(focused)plrui_linha_foco(foco_rect(r),20,1);
      int c=p->disabled?120:240;   /* focused rows keep the label readable */
      if(p->fav)gfx_icone((GfxRect){r.x+22,y+20,24,24},"aj_star",c/255.0f,c/255.0f,c/255.0f,1);
      TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_CORPO,p->it.name,c,c,c,255,p->disabled?300:600);
      txt_desenhar(l,r.x+58,y+(64-(float)l.h)/2);
      if(p->disabled)label(TXT_ILHA_SUB,i18n("Fonte no limite"),r.x+r.w-230,y+22,214,1);
      ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,900+i,0);reg_focus(900+i,r.x,r.y,r.w,r.h);
      y+=72;
    }
    if(!npicks)label(TXT_ILHA_CORPO,i18n("Nenhum canal na lista"),1094,380,700,1);
  }
  if(!strcmp(s,"multiview-slot")){
    /* Per-slot actions, where the footer row used to be. */
    G5Item *it=mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]?&mv_items[mv_target]:NULL;
    int nrows=(it?1:0)+1+(mv_nalt?1:0)+(it&&mv_target!=mv_main?1:0)+1;
    float mh=284.0f+nrows*82.0f,my=(1080.0f-mh)*0.5f;
    modal(630,my,660,mh);
    label(TXT_ILHA_SUB,i18n("Multiview"),678,my+52,560,1);
    {char disp[160];label(TXT_TITULO2,it?guia_nome_tela(it->name,disp,sizeof disp):"",678,my+92,560,0);}
    if(it){char fonte[96];label(TXT_ILHA_CORPO,mv_fonte_nome(mv_fonte[mv_target],fonte,sizeof fonte),678,my+174,560,1);}
    float y=my+244;
    if(it){button(854,i18n("Tela cheia"),"aj_maximize-2",678,y,564,64,1);y+=82;}
    button(850,i18n("Trocar canal"),"aj_list-video",678,y,564,64,1);y+=82;
    if(mv_nalt){button(851,i18n("Trocar fonte"),"aj_refresh-cw",678,y,564,64,1);y+=82;}
    if(it&&mv_target!=mv_main){button(852,i18n("Áudio principal"),"aj_volume-2",678,y,564,64,1);y+=82;}
    button(853,i18n("Remover canal"),"aj_x",678,y,564,64,1);
  }
  if(!strcmp(s,"multiview-fonte")){
    /* Same channel from another configured source, with the capacity left. */
    static int alt_off;
    int vis=mv_nalt>6?6:(mv_nalt>0?mv_nalt:1);
    if(focus>=860&&focus<860+mv_nalt){
      int idx=focus-860;
      if(idx<alt_off)alt_off=idx;
      if(idx>=alt_off+vis)alt_off=idx-vis+1;
    }else if(focus<860)alt_off=0;
    if(alt_off>mv_nalt-vis)alt_off=mv_nalt>vis?mv_nalt-vis:0;
    float mh=300+82*vis,my=(1080-mh)*.5f;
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
      int c=p->disabled?120:240;
      TxtLinha l=txt_linha_corta_bruta(TXT_ILHA_CORPO,p->fonte_nome,c,c,c,255,300);
      txt_desenhar(l,r.x+24,y+(64-(float)l.h)/2);
      char cap[64];
      if(p->cap>0)snprintf(cap,sizeof cap,i18n("%d de %d tela(s) livre(s)"),p->cap-p->uso,p->cap);
      else snprintf(cap,sizeof cap,"%s",i18n("Sem limite"));
      label(TXT_ILHA_SUB,cap,r.x+r.w-260,y+22,244,1);
      ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,860+i,0);reg_focus(860+i,r.x,r.y,r.w,r.h);
      y+=82;
    }
    if(!mv_nalt)label(TXT_ILHA_CORPO,i18n("Nenhuma outra fonte tem este canal."),678,my+260,560,1);
  }
  if(!strcmp(s,"multiview-limite")){
    int xt=xtream_configurado();
    float mh=xt?650:580,my=(1080-mh)*.5f;
    modal(490,my,940,mh);
    label(TXT_ILHA_SUB,i18n("Multiview"),546,my+53,800,1);label(TXT_TITULO2,i18n("Limites desta TV"),546,my+110,820,0);
    char linha[192];
    snprintf(linha,sizeof linha,i18n("Esta TV decodifica até %d canal(is) ao mesmo tempo."),video_mv_max()+1);
    label(TXT_ILHA_CORPO,linha,546,my+225,820,0);
    float ly=my+295;
    if(xt){snprintf(linha,sizeof linha,i18n("Sua conta Xtream permite %d tela(s) por vez."),mv_xtream_max());label(TXT_ILHA_CORPO,linha,546,ly,820,0);ly+=70;}
    label(TXT_ILHA_CORPO,i18n("Listas M3U e addons não têm limite de conta."),546,ly,820,1);
    label(TXT_ILHA_CORPO,i18n("Um quadro por fonte evita bloqueio da conta."),546,ly+60,820,1);
    button(810,i18n("Entendi"),"aj_check",546,ly+135,820,70,0);
  }
}
static int mv_activate(int id){
  if(strncmp(screen,"multiview-",10))return 0;
  unsigned agora=SDL_GetTicks();
  if(!strcmp(screen,"multiview-slot")){
    if(id==854&&mv_target>=0&&mv_target<4&&mv_items[mv_target].id[0]){
      char cid[128];snprintf(cid,sizeof cid,"%s",mv_items[mv_target].id);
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
      if(mv_target==mv_main){mv_main=0;for(int s=0;s<4;s++)if(mv_items[s].id[0]){mv_main=s;break;}}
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
      go(mode==4?"multiview-4":mode==3?"multiview-3":"multiview-2");focus=mv_target;return 1;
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
        /* Source at its connection limit: replace that source's slot. */
        int j=-1;for(int s=0;s<4;s++)if(mv_items[s].id[0]&&!strcmp(mv_fonte[s],p->fonte_key)){j=s;break;}
        if(j<0){snprintf(message,sizeof message,"%s",i18n("Fonte no limite"));return 1;}
        mv_items[j]=p->it;g5_mv_ctl_set(&mvctl,j,p->it.id,p->fonte_key,agora);mv_born[j]=agora;
        glem_aviso_curto(i18n("Canal trocado no quadro dessa fonte"));
        pg_tras();focus=j;return 1;
      }
      mv_items[mv_target]=p->it;
      snprintf(mv_fonte[mv_target],sizeof mv_fonte[0],"%s",p->fonte_key);
      if(mv_target>=mv_count)mv_count=mv_target+1;
      g5_mv_ctl_set(&mvctl,mv_target,p->it.id,p->fonte_key,agora);mv_born[mv_target]=agora;
      if(!mv_items[mv_main].id[0])mv_main=mv_target;
      pg_tras();focus=mv_target;return 1;
    }
    return 1;
  }
  if(!strcmp(screen,"multiview-limite")){if(id==810)pg_tras();return 1;}
  if(id==800||id==801||id==802){
    int ant=mode;
    mode=id==800?2:id==801?3:4;
    for(int i=ant;i<mode;i++)if(!mv_glide[i].ok)mv_born[i]=agora;   /* new slots fade in */
    if(mv_main>=mode){mv_main=0;for(int s=0;s<mode;s++)if(mv_items[s].id[0]){mv_main=s;break;}}
    go(mode==4?"multiview-4":mode==3?"multiview-3":"multiview-2");focus=id;
    if(player_mini_no_guia_ativo()){float x,y,w,h;g5ui_multiview_rect(&x,&y,&w,&h);player_mini_no_guia(x,y,w,h);}
    return 1;
  }
  if(id==805){go("multiview-limite");return 1;}
  if(id==806){gv_voltar();return 1;}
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
    if(mv_items[id].id[0]){mv_alts_build();go("multiview-slot");focus=854;}
    else g5ui_open("multiview-escolher");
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
  if((!strcmp(screen,"multiview-2")||!strcmp(screen,"multiview-3")||!strcmp(screen,"multiview-4"))&&
     (k==SDLK_a||k==SDLK_SPACE||k==SDLK_AUDIOPLAY||k==SDLK_m)){
    if(!repeat&&!mv_ok_held&&focus>=0&&focus<mode)mv_quick_audio_slot(focus);
    return 1;
  }
  return 0;
}
static int mv_event_arrow(SDL_Keycode k){
  if(strncmp(screen,"multiview-",10))return 0;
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
  if(!nav_spatial(k)&&k==SDLK_UP&&!modal_tela(screen))nav=0;
  return 1;
}
