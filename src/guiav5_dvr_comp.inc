/* DVR e Editor Remoto / Companion (D-01..D-04d, D-08@DEMJa, VM12).
 * Incluido por src/guiav5ui.c apos guiav5_doca.inc (acesso a gd_folha_* e f05_mov.h). */

#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
#include <sys/statvfs.h>
#endif

/* --- Editor remoto / Companion (D-04a..d, D-08@DEMJa, VM12) ---------------- */
enum{GV_ED_QR=0,GV_ED_QR_AVISO=1,GV_ED_ENVIADO=2,GV_ED_REVISAR=3,GV_ED_SEM_REDE=4};
#define GV_ED_ENVIO_MS 20000u
#define GV_ED_ID_QR 2944
#define GV_ED_MOTIVO "chamar_editor"
static int gv_ed_modo;
static Uint32 gv_ed_envio_ms;
static unsigned gv_ed_seq;          /* uma folha aberta = uma sessao do editor */
static unsigned gv_ed_renov_seq;    /* contador de renovacoes efetivas (D-04d) */
static char gv_ed_nome[64];
static char gv_ed_convite_cel[COMP_ID_MAX];
static int gv_ed_convite_ativo;
static unsigned gv_ed_convite_seq;
static int gv_ed_perfil=-1;
static char gv_ed_conta[96];
static int gv_ed_venc_prev;
static Uint32 gv_ed_venc_ms;

/* --- DVR (D-01, D-02, D-03 e confirmacao explicita de exclusao) ------------ */
#define GV_DVR_MAX_AG 8
#define GV_DVR_MAX_GR 8
#define GV_DVR_ID_CONF_CANCEL 2928
#define GV_DVR_ID_CONF_APAGAR 2929
#define GV_DVR_ID_VOLTAR 2930
#define GV_DVR_D1_W 760
#define GV_DVR_D1_H 744
#define GV_DVR_D2_W 640
static int dvr_conf_ativo;
static int dvr_conf_enviado;
static int dvr_conf_idx=-1;
static char dvr_conf_id[96];
static char dvr_conf_titulo[160];
static long dvr_conf_dur_s;
static int dvr_sess_perfil=-1;
static char dvr_sess_conta[96];
static int dvr_aberto;
static float dvr_scroll,dvr_scroll_v,dvr_fim_y;
static float dvr_item_y[32],dvr_item_h[32];
static F05Ilha dvr_ilha;
static Uint32 dvr_ilha_ms;
static int dvr_ilha_ativo;

static int gd_ed_sem_rede(void);
static int gd_ed_vencido(void);
static int gd_ed_tipo(void);

static void gv_ed_cancelar_convite(void){
  if(gv_ed_convite_ativo){
    if(gv_ed_convite_cel[0])companion_chamar_celular(gv_ed_convite_cel,"cancelado");
    gv_ed_convite_ativo=0;
    gv_ed_convite_seq=0;
    gv_ed_convite_cel[0]=0;
  }
}

static void gv_ed_invalidar_sessao(void){
  gv_ed_cancelar_convite();
  gv_ed_seq++;
  gv_ed_perfil=profile;
  snprintf(gv_ed_conta,sizeof gv_ed_conta,"%s",account);
}

static void gv_edremoto_sessao(int novo){
  char code[16]="";time_t exp=0;int usado=0;
  if(novo||!edremoto_codigo_atual(code,sizeof code,&exp,&usado)||!code[0])
    edremoto_gerar_codigo(code,sizeof code,&exp);
  static char ch_json[10240], base_json[10240];
  size_t jw=0,bw=0;ch_json[jw++]='[';base_json[bw++]='[';
  int added=0;
  for(int i=0;added<48&&guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    const char *id,*nome;
    if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL)||!id||!id[0])continue;
    EdremotoCanalEdicao ed,base_ed;
    int has_base=edremoto_obter_edicao(id,&base_ed);
    int has_ed=edremoto_obter_pendencia(id,&ed);
    if(!has_ed&&has_base){ed=base_ed;has_ed=1;}
    const char *cur=(has_ed&&ed.nome[0])?ed.nome:nome;
    const char *base_cur=(has_base&&base_ed.nome[0])?base_ed.nome:nome;
    char eid[256],enome[320],base_nome[320];
    gv_json_esc(eid,sizeof eid,id);
    gv_json_esc(enome,sizeof enome,cur);
    gv_json_esc(base_nome,sizeof base_nome,base_cur);
    if(jw+strlen(eid)+strlen(enome)+48>=sizeof ch_json)break;
    if(bw+strlen(eid)+strlen(base_nome)+48>=sizeof base_json)break;
    int n=snprintf(ch_json+jw,sizeof ch_json-jw,"%s{\"id\":\"%s\",\"n\":\"%s\",\"h\":%d}",
      added?",":"",eid,enome,(has_ed&&ed.oculto)?1:0);
    if(n>0)jw+=(size_t)n;
    n=snprintf(base_json+bw,sizeof base_json-bw,"%s{\"id\":\"%s\",\"n\":\"%s\",\"h\":%d}",
      added?",":"",eid,base_nome,(has_base&&base_ed.oculto)?1:0);
    if(n>0)bw+=(size_t)n;
    added++;
  }
  if(jw+2<=sizeof ch_json){ch_json[jw++]=']';ch_json[jw]=0;}
  if(bw+2<=sizeof base_json){base_json[bw++]=']';base_json[bw]=0;}
  static char ed_html[24576];
  float acr, acg, acb;
  char acento_hex[8];
  ajustes_acento(&acr, &acg, &acb);
  snprintf(acento_hex, sizeof acento_hex, "#%02x%02x%02x",
           (int)(acr * 255.0f + 0.5f), (int)(acg * 255.0f + 0.5f), (int)(acb * 255.0f + 0.5f));
  snprintf(ed_html,sizeof ed_html,
    "<!doctype html><html lang='pt-BR'><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'><title>%s</title>"
    "<style>*{box-sizing:border-box}body{margin:0;background:rgb(13,14,17);color:rgb(243,242,239);font:15px system-ui}"
    "main{max-width:520px;margin:auto;padding:18px 18px 28px}h1{font-size:22px;margin:6px 0 8px}"
    "p,.s{color:rgb(168,171,178);font-size:13px;line-height:1.4}.card{background:rgb(23,25,30);border-radius:14px;padding:12px;margin:10px 0}"
    "input[type=text]{font:inherit;width:100%%;background:rgb(34,37,43);color:rgb(243,242,239);border:1px solid rgb(60,64,72);border-radius:10px;padding:9px 11px;margin-top:4px}"
    ".row{display:flex;gap:8px;align-items:center;margin-top:8px}.row input[type=text]{flex:1;margin:0}"
    "button{font:inherit;border:0;border-radius:20px;padding:10px 14px;background:rgb(37,40,48);color:rgb(243,242,239);font-weight:600}"
    "button.pri{background:rgb(229,233,230);color:rgb(21,23,27);width:100%%;padding:13px;margin-top:12px}"
    "button.on{background:%s;color:rgb(21,23,27)}label.ck{display:flex;gap:8px;align-items:center;margin-top:10px;font-size:14px}"
    "</style><main><h1>%s</h1><p>%s</p>"
    "<div class=card><div class=s>%s</div><input id=cod type=text value='%s' maxlength=12>"
    "<label class=ck><input id=ac type=checkbox checked> %s</label>"
    "<div class=row><button type=button id=mb>%s</button><button type=button class=pri id=send style='margin:0;flex:1'>%s</button></div>"
    "<div id=msg class=s style='margin-top:8px'></div></div><div id=lst></div>"
    "<script>const $=id=>document.getElementById(id);"
    "let ch=%s,base=%s,resetSeq=%u,mb=0,orig=ch.map(c=>({...c}));"
    "function mv(i,d){const j=i+d;if(j<0||j>=ch.length)return;const t=ch[i];ch[i]=ch[j];ch[j]=t;draw();}"
    "function draw(){const el=$('lst');el.replaceChildren();ch.forEach((c,i)=>{const d=document.createElement('div');d.className='card';"
    "const r1=document.createElement('div');r1.className='row';"
    "const inp=document.createElement('input');inp.type='text';inp.value=c.n;inp.oninput=e=>{c.n=e.target.value;};"
    "const hd=document.createElement('button');hd.type='button';hd.textContent=c.h?'%s':'%s';if(c.h)hd.className='on';hd.onclick=()=>{c.h=c.h?0:1;draw();};"
    "const up=document.createElement('button');up.type='button';up.textContent='^';up.onclick=()=>mv(i,-1);"
    "const dn=document.createElement('button');dn.type='button';dn.textContent='v';dn.onclick=()=>mv(i,1);"
    "r1.append(inp,up,dn,hd);d.append(r1);el.append(d);});}"
    "$('mb').onclick=()=>{mb=mb?0:1;$('mb').className=mb?'on':'';};"
    "function resetedits(){ch=base.map(c=>({...c}));orig=ch.map(c=>({...c}));mb=0;$('mb').className='';draw();$('msg').textContent='%s';}"
    "async function sync(){try{const r=await fetch(location.pathname+'/s');if(r.ok){const s=await r.json();if(typeof s.n==='number'&&s.n!==resetSeq){resetSeq=s.n;resetedits();return 1}}}catch(e){}return 0};setInterval(sync,1000);"
    "$('send').onclick=async()=>{if(await sync())return;const reorder=ch.some((c,idx)=>!orig[idx]||orig[idx].id!==c.id);"
    "const edits=ch.map((c,idx)=>{const o=orig.find(x=>x.id===c.id)||{},e={id:c.id};if(c.n!==o.n)e.nome=c.n;if(!!c.h!==!!o.h)e.oculto=c.h;if(reorder)e.ordem=idx;return e;}).filter(e=>Object.keys(e).length>1);"
    "const payload={code:$('cod').value,auto_commit:$('ac').checked?1:0,make_beautiful:mb,reset_seq:resetSeq,edits};"
    "try{const r=await fetch(location.pathname,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({t:JSON.stringify(payload)})});"
    "if(r.ok){orig=ch.map(c=>({...c}));$('msg').textContent='%s';}else $('msg').textContent='%s';}catch(e){$('msg').textContent='%s';}};draw();</script></main></html>",
    i18n("Editor no celular"),acento_hex,i18n("Editor de canais"),
    i18n("Renomeie, oculte ou reordene canais desta TV."),
    i18n("Código válido por 48h"),code,
    i18n("Aplicar automaticamente na TV"),
    i18n("Embelezar nomes"),i18n("Enviar para a TV"),
    ch_json,base_json,gv_edremoto_reset_seq,i18n("Oculto"),i18n("Visível"),i18n("Alterações descartadas"),
    i18n("Enviado; confirme o resultado na TV."),i18n("Falha na conexão"),i18n("Falha na conexão"));
  celular_fechar();
  celular_sessao_opcoes(48*3600,0);
  celular_abrir_sessao("Editor remoto",ed_html);
}

/* Roteamento D-04a..d / D-08 (dvr.md):
 * (1) Revisao pendente -> D-08 (foco 2940, sem QR);
 * (2) Conectividade -> GV_ED_SEM_REDE (foco 2942);
 * (3) Companion pareado -> D-04a GV_ED_ENVIADO (foco 2944, prazo 20 s, convite);
 * (4) Sem par -> D-04c GV_ED_QR (foco 2942). */
static void gv_edremoto_abrir(void){
  gv_ed_invalidar_sessao();
  gv_ed_nome[0]=0;
  gv_ed_venc_prev=0;gv_ed_venc_ms=0;
  gv_edremoto_sessao(0);
  gv_ed_envio_ms=SDL_GetTicks();
  if(edremoto_pendentes()>0){
    gv_ed_modo=GV_ED_REVISAR;
    gv_go("edremoto-tv");
    focus=2940;
    return;
  }
  if(gd_ed_sem_rede()){
    gv_ed_modo=GV_ED_SEM_REDE;
    gv_go("edremoto-tv");
    focus=2942;
    return;
  }
  CompDispositivo ds[COMP_MAX_DISPOSITIVOS];int n=companion_dispositivos(ds,COMP_MAX_DISPOSITIVOS);
  int best=-1;
  for(int i=0;i<n;i++)if(ds[i].online&&ds[i].celId[0]){best=i;break;}
  if(best<0){for(int i=0;i<n;i++)if(ds[i].celId[0]||ds[i].nome[0]){best=i;break;}}
  if(best>=0){
    snprintf(gv_ed_nome,sizeof gv_ed_nome,"%s",ds[best].nome);
    snprintf(gv_ed_convite_cel,sizeof gv_ed_convite_cel,"%s",ds[best].celId);
    if(gv_ed_convite_cel[0])companion_chamar_celular(gv_ed_convite_cel,GV_ED_MOTIVO);
    gv_ed_convite_ativo=1;
    gv_ed_convite_seq=gv_ed_seq;
    gv_ed_modo=GV_ED_ENVIADO;
    gv_go("edremoto-tv");
    focus=GV_ED_ID_QR;
    return;
  }
  gv_ed_modo=gd_ed_vencido()?GV_ED_QR_AVISO:GV_ED_QR;
  gv_go("edremoto-tv");
  focus=2942;
}

/* «Novo codigo» / «Tentar de novo»: gera 1 novo codigo e 1 nova sessao LAN. */
static void gv_edremoto_novo(void){
  gv_ed_cancelar_convite();
  gv_edremoto_sessao(1);
  gv_ed_renov_seq++;
  gv_ed_venc_prev=0;gv_ed_venc_ms=0;
  gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR;
  focus=2942;
}

/* --- Helpers DVR (D-01, D-02, D-03, confirmacao) --------------------------- */
static int dvr_ag_elegivel(const DvrAgendamento *a){
  return a&&(a->estado==DVR_AG_PENDENTE||a->estado==DVR_AG_GRAVANDO);
}
static int dvr_primeiro_ag_elegivel(const DvrAgendamento *ag,int nag){
  int n=nag>GV_DVR_MAX_AG?GV_DVR_MAX_AG:nag;
  for(int i=0;i<n;i++)if(dvr_ag_elegivel(&ag[i]))return i;
  return -1;
}
static int dvr_ultimo_ag_elegivel(const DvrAgendamento *ag,int nag){
  int n=nag>GV_DVR_MAX_AG?GV_DVR_MAX_AG:nag;
  for(int i=n-1;i>=0;i--)if(dvr_ag_elegivel(&ag[i]))return i;
  return -1;
}
static int dvr_foco_chegada(const DvrAgendamento *ag,int nag,int ng){
  if(!dvr_suportado(NULL,0))return GV_DVR_ID_VOLTAR;
  if(nag<=0&&ng<=0)return GV_DVR_ID_VOLTAR;
  int p=dvr_primeiro_ag_elegivel(ag,nag);
  if(p>=0)return 2900+p;
  if(ng>0)return 2910;
  return GV_DVR_ID_VOLTAR;
}
static int dvr_foco_valido(int f,const DvrAgendamento *ag,int nag,int ng){
  if(!dvr_suportado(NULL,0))return f==GV_DVR_ID_VOLTAR;
  if(dvr_conf_ativo)return f==GV_DVR_ID_CONF_CANCEL||f==GV_DVR_ID_CONF_APAGAR;
  if(nag<=0&&ng<=0)return f==GV_DVR_ID_VOLTAR;
  int na=nag>GV_DVR_MAX_AG?GV_DVR_MAX_AG:nag;
  int ngr=ng>GV_DVR_MAX_GR?GV_DVR_MAX_GR:ng;
  if(f>=2900&&f<2900+na)return dvr_ag_elegivel(&ag[f-2900]);
  if(f>=2910&&f<2910+ngr)return 1;
  if(f>=2920&&f<2920+ngr)return 1;
  if(f==GV_DVR_ID_VOLTAR)return dvr_primeiro_ag_elegivel(ag,na)<0&&ngr<=0;
  return 0;
}
static void dvr_conf_reset(void){
  dvr_conf_ativo=0;
  dvr_conf_enviado=0;
  dvr_conf_idx=-1;
  dvr_conf_id[0]=0;
  dvr_conf_titulo[0]=0;
  dvr_conf_dur_s=0;
}
static void dvr_conf_abrir(const DvrGravacao *g,int idx){
  if(!g)return;
  dvr_conf_ativo=1;
  dvr_conf_enviado=0;
  dvr_conf_idx=idx;
  snprintf(dvr_conf_id,sizeof dvr_conf_id,"%s",g->id);
  snprintf(dvr_conf_titulo,sizeof dvr_conf_titulo,"%s",g->titulo[0]?g->titulo:g->canalNome);
  dvr_conf_dur_s=(g->fim>g->ini)?(long)(g->fim-g->ini):0;
  focus=GV_DVR_ID_CONF_CANCEL;   /* foco seguro inicial em Cancelar */
}
static void dvr_conf_cancelar(void){
  DvrAgendamento ag[GV_DVR_MAX_AG];
  DvrGravacao grav[GV_DVR_MAX_GR];
  int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
  int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
  int found=-1;
  for(int i=0;i<ng;i++)if(dvr_conf_id[0]&&!strcmp(grav[i].id,dvr_conf_id)){found=i;break;}
  int prev_idx=dvr_conf_idx;
  dvr_conf_reset();
  if(found>=0)focus=2920+found;
  else if(ng>0)focus=2920+(prev_idx>=0&&prev_idx<ng?prev_idx:ng-1);
  else focus=dvr_foco_chegada(ag,nag,ng);
}
static void dvr_conf_confirmar(void){
  if(!dvr_conf_ativo||dvr_conf_enviado)return;
  dvr_conf_enviado=1;
  DvrGravacao grav[GV_DVR_MAX_GR];
  int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
  int found=-1;
  for(int i=0;i<ng;i++)if(dvr_conf_id[0]&&!strcmp(grav[i].id,dvr_conf_id)){found=i;break;}
  if(found<0){
    int prev_idx=dvr_conf_idx;
    dvr_conf_reset();
    glem_aviso_curto(i18n("Arquivo de gravação indisponível"));
    if(ng>0)focus=2920+(prev_idx>=0&&prev_idx<ng?prev_idx:ng-1);
    else{DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);focus=dvr_foco_chegada(ag,nag,ng);}
    return;
  }
  char alvo_id[96];snprintf(alvo_id,sizeof alvo_id,"%s",dvr_conf_id);
  int ok=dvr_apagar_gravacao(alvo_id);
  dvr_conf_reset();
  if(!ok){
    glem_aviso_curto(i18n("Não foi possível apagar"));
    focus=2920+found;
    return;
  }
  glem_aviso_curto(i18n("Gravação apagada"));
  int ng2=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
  if(ng2>0){
    focus=2920+(found<ng2?found:ng2-1);
  }else{
    DvrAgendamento ag[GV_DVR_MAX_AG];
    int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
    focus=dvr_foco_chegada(ag,nag,ng2);
  }
}
static void dvr_fmt_bytes(unsigned long long bytes,char *out,size_t cap){
  const double gb=1024.0*1024.0*1024.0,mb=1024.0*1024.0;
  if((double)bytes>=gb)snprintf(out,cap,"%.1f GB",(double)bytes/gb);
  else if((double)bytes>=10.0*mb)snprintf(out,cap,"%.0f MB",(double)bytes/mb);
  else snprintf(out,cap,"%.1f MB",(double)bytes/mb);
  plrui_decimal(out);
}
/* «32 GB» e «5,1 GB»: a casa decimal some quando e zero (JyyG9). */
static void dvr_fmt_gb(double gb,char *out,size_t cap){
  double d=floor(gb*10.0+.5)/10.0;
  snprintf(out,cap,d==floor(d)?"%.0f GB":"%.1f GB",d);
}
static void dvr_fmt_espaco_par(unsigned long long livre,unsigned long long total,char *out,size_t cap){
  const double gb=1024.0*1024.0*1024.0,mb=1024.0*1024.0;
  char sl[32],st[32];
  if((double)total>=gb){
    dvr_fmt_gb((double)livre/gb,sl,sizeof sl);
    dvr_fmt_gb((double)total/gb,st,sizeof st);
  }else{
    snprintf(sl,sizeof sl,"%.0f MB",(double)livre/mb);
    snprintf(st,sizeof st,"%.0f MB",(double)total/mb);
  }
  plrui_decimal(sl);
  plrui_decimal(st);
  snprintf(out,cap,i18n("%s livres de %s"),sl,st);
}
/* Espaco em disco real da pasta DVR; 0 se volume ausente (nunca inferir). */
static int dvr_espaco_disco(unsigned long long *livre,unsigned long long *total){
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
  const char *pasta=dvr_pasta();
  if(!pasta||!pasta[0])return 0;
  struct statvfs sv;
  if(statvfs(pasta,&sv)!=0||sv.f_blocks==0||sv.f_frsize==0)return 0;
  *livre=(unsigned long long)sv.f_bavail*(unsigned long long)sv.f_frsize;
  *total=(unsigned long long)sv.f_blocks*(unsigned long long)sv.f_frsize;
  return 1;
#else
  (void)livre;(void)total;
  return 0;
#endif
}
/* Cores soltas das pranchas D-01..D-04 no token existente mais proximo; as
 * tintas claras de estado saem do proprio token de estado misturado ao branco. */
#define DVR_C_APOIO NV_C_TEXT_SECONDARY       /* #C9CFD9 / #C7CDD9 */
#define DVR_C_GRUPO NV_C_HOME21_C_F5F8FF      /* #F8F9FF */
#define DVR_C_ICONE NV_C_HOME21_C_DBDDE0      /* #DFE3F0 */
#define DVR_R_LINHA 18.0f
#define DVR_TOPO 97.0f                        /* folha y31 + topo 66 */
static TxtEstilo dvr_f(int corpo,int peso){return txt_papel_vod(corpo,peso);}
/* Linha centrada na caixa de texto da prancha (line-height 1,21 da Inter);
 * gd_tx so conhece as caixas dos papeis da Doca. */
static float dvr_caixa(int corpo){return roundf((float)corpo*1.21f);}
static void dvr_tx(int corpo,int peso,const char *s,unsigned cor,float x,float y,float maxw){
  if(!s||!*s||maxw<8)return;
  TxtLinha l=txt_linha_corta_bruta(dvr_f(corpo,peso),s,GFX_TOK_BYTES(cor),255,maxw);
  txt_desenhar_alpha(l,x,y+(dvr_caixa(corpo)-(float)l.h)*.5f,GFX_TOK_A(cor));
}
static unsigned dvr_clara(unsigned tok,float t){
  unsigned o=0;
  for(int i=24;i>=8;i-=8){float c=(float)((tok>>i)&255u);o|=(unsigned)(c+(255.0f-c)*t+.5f)<<i;}
  return o|(tok&255u);
}
static unsigned dvr_escura(unsigned tok,float t){
  unsigned o=0;
  for(int i=24;i>=8;i-=8)o|=(unsigned)((float)((tok>>i)&255u)*(1.0f-t)+.5f)<<i;
  return o|(tok&255u);
}
/* #B72F48: Apagar em foco. */
static unsigned dvr_perigo(void){return dvr_escura(NV_C_AV_ACCENT_2,.11f);}
static unsigned dvr_alfa(unsigned tok,float a){return (tok&~255u)|(unsigned)(a*255.0f+.5f);}
static float dvr_pilula_perigo(int id,const char *icon,const char *txt,float x,float y){
  float h=56.0f,pad=24.0f;
  float w=(icon?pad+20.0f+8.0f:pad)+gd_larg(GD_BODYL,txt)+pad;
  GfxRect r={x,y,w,h};
  int f=id&&gv_btn_foc(id);
  int sol=!ajustes_vidro();
  if(f)gd_cor(r,h*0.5f,dvr_perigo(),1);
  else gd_cor(r,h*0.5f,sol?NV_C_SOLID_KEY:NV_C_GLASS_KEY,1);
  unsigned ink=NV_C_TEXT_PRIMARY;
  float tx=x+pad;
  if(icon){gd_icone(icon,tx,y+(h-20.0f)*0.5f,20.0f,ink);tx+=28.0f;}
  gd_tx(GD_BODYL,txt,ink,tx,y+(h-gd_caixa(GD_BODYL))*0.5f,w-(tx-x)-pad+6.0f);
  if(id)gd_alvo(id,x,y,w,h);
  return w;
}
/* Relogio das folhas D-01..D-03: fio, hora em Title/700 e avatar cheio de 38 a
 * 24 da borda (iMdRh). */
static void dvr_relogio_folha(float dir){
  time_t now=time(NULL);char hh[16];hora_tela_t(hh,sizeof hh,now);
  float ax=dir-24.0f-38.0f,w=gd_larg(GD_TITLE,hh),hx=ax-14.0f-w;
  gd_cor((GfxRect){hx-15.0f,54.0f,1,20},0,NV_C_GLASS_DIVIDER,1);
  gd_tx(GD_TITLE,hh,NV_C_GLASS_FG,hx,47.0f,w+4.0f);
  const ContaPerfil *p=perfis_item_ativo();
  if(p&&p->avatarUrl[0]){menu_avatar_d21(ax,45.0f,38.0f,1);return;}
  unsigned cor=NV_C_AVATAR_VIOLET,v=0;
  if(p&&p->corHex[0]&&sscanf(p->corHex[0]=='#'?p->corHex+1:p->corHex,"%6x",&v)==1)cor=(v<<8)|255u;
  gd_cor((GfxRect){ax,45.0f,38,38},19.0f,cor,1);
  char ini[8];gv_iniciais(p&&p->nome[0]?p->nome:"?",ini,sizeof ini);
  TxtEstilo e=dvr_f(NV_TXT_CAPTION_SIZE,NV_TXT_TITLE_WEIGHT);
  dvr_tx(NV_TXT_CAPTION_SIZE,NV_TXT_TITLE_WEIGHT,ini,NV_C_ACCENT_INK,ax+(38.0f-gd_larg(e,ini))*.5f,45.0f+(38.0f-dvr_caixa(NV_TXT_CAPTION_SIZE))*.5f,38.0f);
}
/* Folhas D-01..D-04d: a forma e a morph T5 da folha comum, com o corpo em
 * degrade neutro, sem traco. `editor` = familia D-04a..d (raio 36, fio sob o
 * titulo e o relogio compacto da capsula). */
static GfxRect dvr_folha_corpo(int w,int h,const char *tit,int editor){
  float fw=fminf((float)w,NV_TELA_W-96.0f),fh=fminf((float)h,GD_FUNDO-GD_ILHA_Y);
  int red=gv_reduzir_movimento();
  if(!gd_folha_so_conteudo&&gv_reg){
    if(gd_folha_morph_ativo==2){
      double w0=gd_folha_h_ok?(double)gd_folha_w_vis:(double)fw,h0=gd_folha_h_ok?(double)gd_folha_h_vis:(double)fh;
      f05_trecho_iniciar(&gd_folha_w_tr,w0,(double)fw,red?0.0:F05_DUR_ILHA_ABRIR_MS);
      f05_trecho_iniciar(&gd_folha_h_tr,h0,(double)fh,red?0.0:F05_DUR_ILHA_ABRIR_MS);
      if(!red&&gv_dt>0.0f){
        f05_trecho_avancar(&gd_folha_w_tr,(double)gv_dt*1000.0,0);
        f05_trecho_avancar(&gd_folha_h_tr,(double)gv_dt*1000.0,0);
      }
      gd_folha_morph_ativo=1;
    }else if(gd_folha_morph_ativo==1&&(fabs(gd_folha_h_tr.alvo-(double)fh)>0.5||fabs(gd_folha_w_tr.alvo-(double)fw)>0.5)){
      f05_trecho_retarget_expo(&gd_folha_w_tr,(double)fw,red?0.0:F05_DUR_ILHA_ABRIR_MS);
      f05_trecho_retarget_expo(&gd_folha_h_tr,(double)fh,red?0.0:F05_DUR_ILHA_ABRIR_MS);
    }
  }
  float efw=gd_folha_morph_ativo==1?(float)f05_trecho_valor_expo(&gd_folha_w_tr):fw;
  float efh=gd_folha_morph_ativo==1?(float)f05_trecho_valor_expo(&gd_folha_h_tr):fh;
  if(!gd_folha_so_conteudo&&gv_reg){gd_folha_w_vis=efw;gd_folha_h_vis=efh;gd_folha_h_ok=1;}
  float fx=GD_ILHA_R-efw;
  GfxRect alvo={fx,GD_ILHA_Y,efw,efh},r=gd_ilha_rect(alvo);
  float raio=(float)f05_mix(GD_CAPS_H*.5,editor?NV_R_ISLAND:NV_R_PANEL_LG,gd_ilha_k),fa=gd_ilha_forma_a;
  if(!gd_folha_so_conteudo){
    int vidro=ajustes_vidro();
    gd_sombra(r,raio,fa);
    gd_material(r,raio,GFX_VIDRO_DENS_MODAL,fa);
    const float p[2]={0,1};
    const unsigned c[2]={dvr_alfa(editor?NV_C_HOME21_C_1B2029:NV_C_HOME21_C_212636,(vidro?.96f:1)*fa),
                         dvr_alfa(editor?NV_C_GLASS_TINTA:NV_C_HOME21_C_14171D,(vidro?.97f:1)*fa)};
    gfx_degrade(r,raio,0,2,p,c);
    if(editor)gd_relogio(r.x+r.w,1);else dvr_relogio_folha(r.x+r.w);
  }
  gd_folha_og=gfx_opacidade_grupo;gfx_opacidade_grupo=gd_folha_og*gd_ilha_a;
  gd_folha_clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);gd_folha_recorta=1;
  gd_tx(GD_TITLE,tit,NV_C_GLASS_FG,fx+GD_PAD,47,efw>220.0f?efw-220.0f:120.0f);
  if(editor)gd_cor((GfxRect){fx,95,efw,1},0,NV_C_GLASS_DIVIDER,1);
  return alvo;
}
/* Corpo de D-02 / D-03: icone 30, titulo 26/600, apoio 22/400 (lh 1,35) e a
 * acao 24 abaixo. Devolve a altura da folha; desenha = 0 so mede. */
static float dvr_estado(const char *ic,unsigned ci,const char *tit,const char *txt,float x,float w,int desenha,float *by){
  float y=DVR_TOPO+22.0f,lh=22.0f*1.35f;
  if(desenha){
    gd_icone(ic,x,y+1.0f,30.0f,ci);
    dvr_tx(26,600,tit,NV_C_TEXT_PRIMARY,x+42.0f,y,w-42.0f);
  }
  y+=31.0f+10.0f;
  float bh=txt_bloco(dvr_f(22,400),txt,GFX_TOK_BYTES(DVR_C_APOIO),x,y+(lh-dvr_caixa(22))*.5f,w,lh,desenha?GFX_TOK_A(DVR_C_APOIO):0,3);
  y+=fmaxf(bh,lh)+24.0f;
  *by=y;
  return y+56.0f+30.0f-GD_ILHA_Y;
}
/* Dia da linha: hoje, ontem, amanha, o dia da semana ate 6 dias, ou a data. */
static void dvr_dia(time_t t,char *dst,size_t n){
  static const char *sem[7]={"domingo","segunda","terça","quarta","quinta","sexta","sábado"};
  struct tm a,b;time_t ag=time(NULL);
  localtime_r(&ag,&a);localtime_r(&t,&b);
  struct tm ma=a,mb=b;ma.tm_hour=mb.tm_hour=12;ma.tm_min=mb.tm_min=ma.tm_sec=mb.tm_sec=0;ma.tm_isdst=mb.tm_isdst=-1;
  int d=(int)lround(difftime(mktime(&mb),mktime(&ma))/86400.0);
  if(d==0)snprintf(dst,n,"%s",i18n("hoje"));
  else if(d==-1)snprintf(dst,n,"%s",i18n("ontem"));
  else if(d==1)snprintf(dst,n,"%s",i18n("amanhã"));
  else if(d>-7&&d<7)snprintf(dst,n,"%s",i18n(sem[b.tm_wday]));
  else snprintf(dst,n,"%02d/%02d",b.tm_mday,b.tm_mon+1);
}
static int dvr_idx_scroll(int id){
  if(id>=2900&&id<2900+GV_DVR_MAX_AG)return id-2900;
  if(id>=2910&&id<2910+GV_DVR_MAX_GR)return 8+(id-2910);
  if(id>=2920&&id<2920+GV_DVR_MAX_GR)return 8+(id-2920);
  if(id==GV_DVR_ID_VOLTAR)return 16;
  return -1;
}
static void dvr_marca_scroll(int idx,float y,float h){
  if(idx>=0&&idx<32){dvr_item_y[idx]=y+dvr_scroll;dvr_item_h[idx]=h;}
}

static void gv_dvr_sheet(void){
  /* Cancela escala legada de gv_folha_em e usa Ilha T5 (gd_folha_corpo_w). */
  gfx_sem_transformar();
  Uint32 agora=SDL_GetTicks();
  int red=gv_reduzir_movimento();
  int abrindo=gv_reg!=0;
  if(abrindo){
    if(!dvr_ilha_ativo||!dvr_ilha.abrindo){f05_ilha_iniciar_abrir(&dvr_ilha,red);dvr_ilha_ms=agora;dvr_ilha_ativo=1;}
  }else if(dvr_ilha_ativo&&dvr_ilha.abrindo){
    f05_ilha_iniciar_fechar(&dvr_ilha,red);dvr_ilha_ms=agora;
  }
  if(dvr_ilha_ativo){
    double dt_ms=agora>dvr_ilha_ms?(double)(agora-dvr_ilha_ms):0.0;
    dvr_ilha_ms=agora;
    f05_ilha_avancar(&dvr_ilha,dt_ms);
    if(!dvr_ilha.ativa)dvr_ilha_ativo=0;
  }
  float k_ant=gd_ilha_k,a_ant=gd_ilha_a,f_ant=gd_ilha_forma_a;
  gd_ilha_k=dvr_ilha_ativo?(float)f05_ilha_caixa_frac(&dvr_ilha):(abrindo?1.0f:0.0f);
  gd_ilha_a=dvr_ilha_ativo?(float)f05_ilha_conteudo_alfa_atual(&dvr_ilha):(abrindo?1.0f:0.0f);
  gd_ilha_forma_a=dvr_ilha_ativo?(float)f05_ilha_forma_alfa(&dvr_ilha):(abrindo?1.0f:0.0f);
  if(gv_folha_t>=1.0f&&abrindo){gd_ilha_k=1.0f;gd_ilha_a=1.0f;gd_ilha_forma_a=1.0f;}

  char motivo[192]="";
  int sup=dvr_suportado(motivo,sizeof motivo);
  gd_texto_inter=1;
  /* D-03 (pft92): DVR indisponivel nesta TV, folha 640 px. */
  if(!sup){
    if(gv_reg&&focus!=GV_DVR_ID_VOLTAR)focus=GV_DVR_ID_VOLTAR;
    const char *tit=i18n("Gravação indisponível nesta TV"),*txt=motivo[0]?motivo:i18n("Gravação em segundo plano indisponível neste sistema.");
    float by,fh=dvr_estado("aj_tv",DVR_C_ICONE,tit,txt,0,GV_DVR_D2_W-2.0f*GD_PAD,0,&by);
    GfxRect box=dvr_folha_corpo(GV_DVR_D2_W,(int)(fh+.5f),i18n("Gravações e DVR"),0);
    float x=box.x+GD_PAD;
    dvr_estado("aj_tv",DVR_C_ICONE,tit,txt,x,GV_DVR_D2_W-2.0f*GD_PAD,1,&by);
    gd_pilula(GV_DVR_ID_VOLTAR,"aj_arrow-left",i18n("Voltar"),x,by,56.0f,0);
    gd_folha_fim();gd_texto_inter=0;
    gd_ilha_k=k_ant;gd_ilha_a=a_ant;gd_ilha_forma_a=f_ant;
    return;
  }

  /* Confirmacao explicita em etapa separada antes de apagar (decisao de
   * produto), na mesma composicao de D-02 / D-03. */
  if(dvr_conf_ativo){
    if(gv_reg&&focus!=GV_DVR_ID_CONF_CANCEL&&focus!=GV_DVR_ID_CONF_APAGAR)focus=GV_DVR_ID_CONF_CANCEL;
    char det[220];
    if(dvr_conf_dur_s>=3600){
      int h=(int)(dvr_conf_dur_s/3600),m=(int)((dvr_conf_dur_s%3600)/60);
      char dm[32];snprintf(dm,sizeof dm,i18n("%dh %02dm"),h,m);
      snprintf(det,sizeof det,"%s · %s",dvr_conf_titulo,dm);
    }else if(dvr_conf_dur_s>=60){
      char dm[32];snprintf(dm,sizeof dm,i18n("%d min"),(int)((dvr_conf_dur_s+30)/60));
      snprintf(det,sizeof det,"%s · %s",dvr_conf_titulo,dm);
    }else snprintf(det,sizeof det,"%s",dvr_conf_titulo);
    const char *tit=i18n("Apagar esta gravação?");
    float by,fh=dvr_estado("aj_triangle-alert",NV_C_STATUS_RED,tit,det,0,GV_DVR_D2_W-2.0f*GD_PAD,0,&by);
    GfxRect box=dvr_folha_corpo(GV_DVR_D2_W,(int)(fh+.5f),i18n("Gravações e DVR"),0);
    float bx=box.x+GD_PAD;
    dvr_estado("aj_triangle-alert",NV_C_STATUS_RED,tit,det,bx,GV_DVR_D2_W-2.0f*GD_PAD,1,&by);
    bx+=gd_pilula(GV_DVR_ID_CONF_CANCEL,"aj_x",i18n("Cancelar"),bx,by,56.0f,0)+12.0f;
    dvr_pilula_perigo(GV_DVR_ID_CONF_APAGAR,"aj_trash-2",i18n("Apagar"),bx,by);
    gd_folha_fim();gd_texto_inter=0;
    gd_ilha_k=k_ant;gd_ilha_a=a_ant;gd_ilha_forma_a=f_ant;
    return;
  }

  DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
  DvrGravacao grav[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
  if(gv_reg&&(!dvr_aberto||!dvr_foco_valido(focus,ag,nag,ng))){
    dvr_aberto=1;
    focus=dvr_foco_chegada(ag,nag,ng);
  }

  /* D-02 (GKUMP): estado vazio (somente quando ambas as listas estiverem vazias). */
  if(nag==0&&ng==0){
    const char *tit=i18n("Nenhuma gravação ainda"),*txt=i18n("Para agendar uma gravação, escolha um programa no guia e selecione Gravar.");
    float by,fh=dvr_estado("aj_calendar-plus",DVR_C_ICONE,tit,txt,0,GV_DVR_D2_W-2.0f*GD_PAD,0,&by);
    GfxRect box=dvr_folha_corpo(GV_DVR_D2_W,(int)(fh+.5f),i18n("Gravações e DVR"),0);
    float x=box.x+GD_PAD;
    dvr_estado("aj_calendar-plus",DVR_C_ICONE,tit,txt,x,GV_DVR_D2_W-2.0f*GD_PAD,1,&by);
    gd_pilula(GV_DVR_ID_VOLTAR,"aj_arrow-left",i18n("Voltar ao guia"),x,by,56.0f,0);
    gd_folha_fim();gd_texto_inter=0;
    gd_ilha_k=k_ant;gd_ilha_a=a_ant;gd_ilha_forma_a=f_ant;
    return;
  }

  /* D-01 (JyyG9): folha 760 x 744 em (1112, 31), corpo com padding 18/28 e vao
   * 16, com rolagem preservando linha <-> acao. */
  GfxRect box=dvr_folha_corpo(GV_DVR_D1_W,GV_DVR_D1_H,i18n("Gravações e DVR"),0);
  float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD;
  float top=DVR_TOPO,bot=box.y+box.h;
  float limite=fmaxf(0.0f,dvr_fim_y+28.0f-bot);
  {
    float alvo=dvr_scroll;
    int si=dvr_idx_scroll(focus);
    if(si>=0&&dvr_item_h[si]>0.0f){
      float fy=dvr_item_y[si],fh=dvr_item_h[si];
      if(fy+fh-alvo>bot-28.0f)alvo=fy+fh-(bot-28.0f);
      if(fy-alvo<top+18.0f)alvo=fy-(top+18.0f);
    }
    /* A linha de chegada leva o titulo do grupo, desde que caiba com a rolagem
     * no topo: agendamentos encerrados acima dela podem empurra-la para fora. */
    if(si>=0&&si==dvr_idx_scroll(dvr_foco_chegada(ag,nag,ng))&&dvr_item_y[si]+dvr_item_h[si]<=bot-28.0f)alvo=0.0f;
    if(alvo<0.0f)alvo=0.0f;
    if(alvo>limite)alvo=limite;
    dvr_scroll=red?alvo:anim_mola2(&dvr_scroll_v,dvr_scroll,alvo,gv_dt,T21_SCROLL);
  }
  GfxRecorteAnt clip=gfx_recorte_dentro(box.x,top,box.w,bot-top);
  gd_vis_y0=top;gd_vis_y1=bot;
  float y=top+18.0f-dvr_scroll;
  int tem_ag_eleg=0,vidro=ajustes_vidro();
  const TxtEstilo t_apoio=dvr_f(18,500);
  const unsigned c_linha=vidro?NV_C_GLASS_KEY:NV_C_SOLID_ROW_FOCUS;

  if(nag>0){
    dvr_tx(24,700,i18n("Agendamentos"),DVR_C_GRUPO,x,y,w);y+=29.0f+16.0f;
    for(int i=0;i<nag;i++){
      int eleg=dvr_ag_elegivel(&ag[i]),grava=ag[i].estado==DVR_AG_GRAVANDO;
      if(eleg)tem_ag_eleg=1;
      char hi[12],hf[12],dia[48],sub[260];
      gv_hora(ag[i].ini,hi,sizeof hi);gv_hora(ag[i].fim,hf,sizeof hf);dvr_dia(ag[i].ini,dia,sizeof dia);
      snprintf(sub,sizeof sub,"%s · %s %s – %s",ag[i].canalNome,dia,hi,hf);
      const char *st=grava?"Gravando":ag[i].estado==DVR_AG_CONCLUIDO?"Concluído":
                     ag[i].estado==DVR_AG_CANCELADO?"Cancelado":ag[i].estado==DVR_AG_ERRO?"Erro":"Agendado";
      unsigned st_cor=grava?dvr_clara(NV_C_STATUS_RED,.45f):ag[i].estado==DVR_AG_CONCLUIDO?dvr_clara(NV_C_MINT,.5f):
                      ag[i].estado==DVR_AG_ERRO?NV_C_PRESSURE_CRIT:DVR_C_APOIO;
      const char *ic=grava?"aj_circle-dot":"aj_calendar-clock";
      const TxtEstilo t_st=dvr_f(18,grava?600:500);
      float rh=72.0f;
      dvr_marca_scroll(i,y,rh);
      if(eleg&&gv_btn_foc(2900+i))gd_cor((GfxRect){x,y,w,rh},DVR_R_LINHA,c_linha,1);
      float bw=eleg?gd_pilula_w("aj_x",i18n("Cancelar"),56.0f):0.0f;
      float stw=gd_larg(t_st,i18n(st)),stx=x+w-20.0f-(eleg?bw+16.0f:0.0f)-stw;
      gd_icone(ic,x+20.0f,y+24.0f,24.0f,NV_C_GLASS_FG);
      float tw=stx-(x+60.0f)-16.0f;
      dvr_tx(22,600,ag[i].titulo[0]?ag[i].titulo:ag[i].canalNome,NV_C_GLASS_FG,x+60.0f,y+11.0f,tw);
      dvr_tx(18,500,sub,DVR_C_APOIO,x+60.0f,y+40.0f,tw);
      dvr_tx(18,grava?600:500,i18n(st),st_cor,stx,y+(rh-dvr_caixa(18))*0.5f,stw+4.0f);
      if(eleg)gd_pilula(2900+i,"aj_x",i18n("Cancelar"),x+w-20.0f-bw,y+8.0f,56.0f,0);
      y+=rh+16.0f;
    }
  }

  if(ng>0){
    dvr_tx(24,700,i18n("Gravações salvas"),DVR_C_GRUPO,x,y,w);y+=29.0f+16.0f;
    float bw=24.0f+20.0f+8.0f+gd_larg(GD_BODYL,i18n("Apagar"))+24.0f;
    for(int i=0;i<ng;i++){
      char tam[32],dia[48],sub[260];
      dvr_fmt_bytes(grav[i].bytes,tam,sizeof tam);
      if(grav[i].ini>0){dvr_dia(grav[i].ini,dia,sizeof dia);snprintf(sub,sizeof sub,"%s · %s · %s",grav[i].canalNome,dia,tam);}
      else snprintf(sub,sizeof sub,"%s · %s",grav[i].canalNome,tam);
      const char *smbs=grav[i].smbEstado==DVR_SMB_ENVIADO?"Enviado ao SMB":
                       grav[i].smbEstado==DVR_SMB_PENDENTE?"SMB pendente":
                       grav[i].smbEstado==DVR_SMB_ERRO?"Erro SMB":"Só nesta TV";
      unsigned smb_cor=grav[i].smbEstado==DVR_SMB_ENVIADO?dvr_clara(NV_C_MINT,.5f):
                       grav[i].smbEstado==DVR_SMB_PENDENTE?dvr_clara(NV_C_HOME21_C_F3C27A,.2f):
                       grav[i].smbEstado==DVR_SMB_ERRO?NV_C_PRESSURE_CRIT:DVR_C_APOIO;
      float rh=67.0f;
      dvr_marca_scroll(8+i,y,rh);
      int foc_play=gv_btn_foc(2910+i),foc_del=gv_btn_foc(2920+i);
      if(foc_play||foc_del)gd_cor((GfxRect){x,y,w,rh},DVR_R_LINHA,c_linha,1);
      float play_w=w-bw-12.0f,ics=foc_play||foc_del?32.0f:24.0f;
      GfxRect play_r={x,y,play_w,rh};
      if(foc_play)gv_linha_foco(gv_foco_folha(play_r),NV_R_TILE,1);
      gd_icone("aj_play",x+20.0f,y+(rh-ics)*0.5f,ics,NV_C_GLASS_FG);
      float tx=x+20.0f+ics+16.0f,stw=gd_larg(t_apoio,i18n(smbs)),stx=x+play_w-20.0f-stw,tw=stx-tx-16.0f;
      dvr_tx(22,600,grav[i].titulo[0]?grav[i].titulo:grav[i].canalNome,NV_C_GLASS_FG,tx,y+8.0f,tw);
      dvr_tx(18,500,sub,DVR_C_APOIO,tx,y+37.0f,tw);
      dvr_tx(18,500,i18n(smbs),smb_cor,stx,y+(rh-dvr_caixa(18))*0.5f,stw+4.0f);
      gd_alvo(2910+i,play_r.x,play_r.y,play_r.w,play_r.h);
      dvr_pilula_perigo(2920+i,"aj_trash-2",i18n("Apagar"),x+w-bw,y+6.0f);
      y+=rh+16.0f;
    }
  }

  {
    unsigned long long livre=0,total_d=0;
    if(dvr_espaco_disco(&livre,&total_d)){
      char esp[96];
      dvr_fmt_espaco_par(livre,total_d,esp,sizeof esp);
      dvr_tx(24,700,i18n("Armazenamento"),DVR_C_GRUPO,x,y,w);y+=29.0f+16.0f;
      gd_icone("aj_usb",x+20.0f,y+23.0f,24.0f,NV_C_GLASS_FG);
      dvr_tx(22,600,i18n("Armazenamento interno"),NV_C_GLASS_FG,x+60.0f,y+8.0f,w-80.0f);
      dvr_tx(20,500,esp,DVR_C_APOIO,x+60.0f,y+37.0f,w-80.0f);
      y+=69.0f+16.0f;
      float frac=total_d>0?(float)f05_sat(1.0-(double)livre/(double)total_d):0.0f;
      gd_cor((GfxRect){x,y,w,8.0f},4.0f,vidro?NV_C_GLASS_SEG_ON:NV_C_SOLID_SEG_ON,1);
      gd_cor((GfxRect){x,y,fmaxf(8.0f,w*frac),8.0f},4.0f,NV_C_HOME21_C_CCD9F2,1);
      y+=8.0f;
    }
  }

  if(!tem_ag_eleg&&ng==0){
    y+=16.0f;
    dvr_marca_scroll(16,y,56.0f);
    gd_pilula(GV_DVR_ID_VOLTAR,"aj_arrow-left",i18n("Voltar"),x,y,56.0f,0);
    y+=56.0f;
  }
  dvr_fim_y=y+dvr_scroll;
  gd_vis_y0=-1e9f;gd_vis_y1=1e9f;
  gfx_recorte_voltar(clip);
  gd_folha_fim();gd_texto_inter=0;
  gd_ilha_k=k_ant;gd_ilha_a=a_ant;gd_ilha_forma_a=f_ant;
}

/* D-04a..d e D-08@DEMJa · Editar canais pelo celular (VM12). Folha 640 em (1232,31):
 * explicacao Body $glass-fg-88 e o bloco eTpej (enviado, QR com aviso, QR sem
 * aviso, QR vencido); com alteracoes pendentes, Revisar alteracoes (DEMJa).
 * Alturas da prancha: enviado 329, QR com aviso 555, QR 515, revisar 290.
 * Troca de bloco: crossfade 160 ms linear + altura 240 ms expo (1-2^(-10u)),
 * topo fixo em y31; no Reduzido, troca no quadro. */
#define GD_ED_CRUZA_MS 160.0f
#define GD_ED_ALTURA_MS 240.0f
#define GD_ED_QR 264.0f
static int gd_ed_mostrado=-1,gd_ed_ant=-1;
static Uint32 gd_ed_troca_ms;
static unsigned gd_ed_sessao;
static float gd_ed_h,gd_ed_h0;
static int gd_ed_vencido(void){
  int st=celular_estado();
  return st==CEL_EXPIROU||st==CEL_FALHOU||!edremoto_ativo();
}
static int gd_ed_sem_rede(void){const char *u=celular_url();return !u||!u[0];}
static int gd_ed_tipo(void){
  if(edremoto_pendentes()>0)return GV_ED_REVISAR;
  if(gd_ed_sem_rede())return GV_ED_SEM_REDE;
  if(gv_ed_modo==GV_ED_ENVIADO&&!gv_ed_convite_ativo)return GV_ED_QR_AVISO;
  if(gv_ed_modo==GV_ED_QR&&gd_ed_vencido())return GV_ED_QR_AVISO;
  return gv_ed_modo;
}
static float gd_ed_altura(int tipo){
  return tipo==GV_ED_ENVIADO?329.0f:tipo==GV_ED_QR_AVISO?555.0f:tipo==GV_ED_REVISAR?290.0f:515.0f;
}
/* Primeiro caractere UTF-8 do nome, em maiuscula se for ASCII. */
static void gd_ed_inicial(const char *nome,char *dst,size_t n){
  size_t k=0;
  if(nome&&nome[0]){k=1;while(k<n-1&&((unsigned char)nome[k]&0xC0)==0x80)k++;memcpy(dst,nome,k);}
  dst[k]=0;
  if(k==1)dst[0]=(char)toupper((unsigned char)dst[0]);
}
static const char *gd_ed_endereco(void){
  const char *u=celular_url();
  if(!strncmp(u,"https://",8))return u+8;
  if(!strncmp(u,"http://",7))return u+7;
  return u;
}
static void gd_ed_enviado(float x,float w,float y){
  int sol=!ajustes_vidro(),aberto=celular_conectado()&&gv_ed_convite_ativo;
  char ini[8],tit[160];
  gd_ed_inicial(gv_ed_nome,ini,sizeof ini);
  GfxRect disco={x,y,56,56};
  gd_cor(disco,28,NV_C_PROFILE_1,1);
  gd_cor(disco,28,(NV_C_GLASS_ISLAND&~255u)|148u,1);
  if(ini[0])gd_tx(GD_BODYL,ini,NV_C_GLASS_FG,x+(56-gd_larg(GD_BODYL,ini))*.5f,y+(56-gd_caixa(GD_BODYL))*.5f,48);
  if(gv_ed_nome[0])snprintf(tit,sizeof tit,i18n(aberto?"Aberto no celular de %s":"Enviado para o celular de %s"),gv_ed_nome);
  else snprintf(tit,sizeof tit,"%s",i18n("Pelo celular"));
  float tx=x+72,tw=w-72;
  if(aberto)gd_tx(GD_BODYL,tit,NV_C_GLASS_FG,tx,y+(56-gd_caixa(GD_BODYL))*.5f,tw);
  else{
    float ty=y+(56-(gd_caixa(GD_BODYL)+4+gd_caixa(GD_CAP)))*.5f;
    gd_tx(GD_BODYL,tit,NV_C_GLASS_FG,tx,ty,tw);
    gd_tx(GD_CAP,i18n("Abra a notificação no celular para continuar."),NV_C_GLASS_FG_66,tx,ty+gd_caixa(GD_BODYL)+4,tw);
  }
  y+=56+20;
  if(!aberto){
    Uint32 el=SDL_GetTicks()-gv_ed_envio_ms;
    float resta=1-anim_clamp((float)el/(float)GV_ED_ENVIO_MS,0,1);
    float fw=w;
    if(gv_reduzir_movimento()){
      /* Sem animar a largura: o fio fica cheio e o tempo restante vai em texto. */
      char seg[16];snprintf(seg,sizeof seg,i18n("%d s"),(int)ceilf(resta*GV_ED_ENVIO_MS/1000.0f));
      float sw=gd_larg(GD_CAP,seg);fw=w-sw-12;
      gd_tx(GD_CAP,seg,NV_C_GLASS_FG_66,x+w-sw,y+1-gd_caixa(GD_CAP)*.5f,sw+4);
      resta=1;
    }
    gd_cor((GfxRect){x,y,fw,2},1,sol?NV_C_SOLID_SEG_ON:NV_C_GLASS_SEG_ON,1);
    gd_cor((GfxRect){x,y,fw*resta,2},1,NV_C_GLASS_FG_66,1);
  }
  y+=2+20;
  gd_pilula(GV_ED_ID_QR,"aj_qr-code",i18n("Usar QR"),x,y,56,0);
}
static void gd_ed_qr(int tipo,float x,float w,float y){
  int venc=gd_ed_vencido(),aviso=tipo==GV_ED_QR_AVISO;
  Uint32 agora=SDL_GetTicks();
  if(venc&&!gv_ed_venc_prev){gv_ed_venc_prev=1;gv_ed_venc_ms=agora;}
  else if(!venc){gv_ed_venc_prev=0;gv_ed_venc_ms=0;}
  float qr_a=1.0f;
  if(venc){
    if(gv_reduzir_movimento())qr_a=0.24f;
    else{
      float u=anim_clamp((float)(agora-gv_ed_venc_ms)/GD_ED_CRUZA_MS,0.0f,1.0f);
      qr_a=(float)f05_mix(1.0,0.24,u);
    }
  }
  if(aviso){
    char av[200];
    if(venc)snprintf(av,sizeof av,"%s",i18n("O código venceu. Gere um novo."));
    else if(gv_ed_nome[0])snprintf(av,sizeof av,i18n("O celular de %s não abriu a página. Leia o QR."),gv_ed_nome);
    else snprintf(av,sizeof av,"%s",i18n("O celular não abriu a página. Leia o QR."));
    gd_icone("aj_triangle-alert",x,y,20,NV_C_PRESSURE_WARN);
    gd_tx(GD_CAP,av,NV_C_GLASS_FG,x+30,y+(20-gd_caixa(GD_CAP))*.5f,w-30);
    y+=20+20;
  }
  const char *u=celular_url();
  GfxRect qr={x,y,GD_ED_QR,GD_ED_QR};
  /* Vencido (IWbMr): o papel fica branco e so os modulos esmaecem. */
  gd_cor(qr,NV_R_BADGE,NV_C_QR_PAPER,1);
  if(u&&u[0]){
    celb_qr_desenhar_placa(u,qr.x,qr.y,qr.w,NV_R_BADGE,1);
    if(qr_a<1.0f)gd_cor(qr,NV_R_BADGE,NV_C_QR_PAPER,1.0f-qr_a);
  }
  float tx=x+GD_ED_QR+24,tw=w-GD_ED_QR-24;
  const char *end=aviso&&u&&u[0]?gd_ed_endereco():NULL;
  float th=gd_caixa(GD_BODYL)+(end?6+gd_caixa(GD_CAP16):0),ty=y+(GD_ED_QR-th)*.5f;
  gd_tx(GD_BODYL,i18n("Aponte a câmera do celular"),NV_C_GLASS_FG,tx,ty,tw);
  if(end){
    float og=gfx_opacidade_grupo;if(venc)gfx_opacidade_grupo=og*qr_a;
    gd_tx(GD_CAP16,end,NV_C_GLASS_FG_66,tx,ty+gd_caixa(GD_BODYL)+6,tw);
    gfx_opacidade_grupo=og;
  }
  y+=GD_ED_QR+20;
  gd_pilula(2942,"aj_refresh-cw",i18n("Novo código"),x,y,56,0);
}
/* Sem endereco LAN (nenhuma interface de rede): no lugar do papel do QR, o
 * mesmo quadro com o icone de rede, o aviso e «Tentar de novo» (2942). */
static void gd_ed_sem_rede_bloco(float x,float w,float y){
  int sol=!ajustes_vidro();
  GfxRect q={x,y,GD_ED_QR,GD_ED_QR};
  gd_cor(q,NV_R_BADGE,sol?NV_C_SOLID_SEG_ON:NV_C_GLASS_SEG_ON,1);
  gd_icone("aj_wifi-off",x+(GD_ED_QR-88)*.5f,y+(GD_ED_QR-88)*.5f,88,NV_C_GLASS_FG_66);
  float tx=x+GD_ED_QR+24,tw=w-GD_ED_QR-24;
  const char *av=i18n("Servidor LAN aguardando interface de rede.");
  float th=txt_bloco(GD_BODYL,av,GFX_TOK_BYTES(NV_C_GLASS_FG),tx,0,tw,28,0,3);
  if(th<=0)th=28;
  txt_bloco(GD_BODYL,av,GFX_TOK_BYTES(NV_C_GLASS_FG),tx,y+(GD_ED_QR-th)*.5f,tw,28,1,3);
  y+=GD_ED_QR+20;
  gd_pilula(2942,"aj_rotate-ccw",i18n("Tentar de novo"),x,y,56,0);
}
static void gd_ed_revisar(float x,float w,float y){
  int ren=0,ocu=0,ord=0;
  char nome1[128]="",resumo[220]="",pend[96];
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    const char *id,*nome;EdremotoCanalEdicao pe,base;
    if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL)||!id||!id[0]||!edremoto_obter_pendencia(id,&pe))continue;
    int tem=edremoto_obter_edicao(id,&base);
    const char *bn=tem&&base.nome[0]?base.nome:nome?nome:"";
    if(pe.nome[0]&&strcmp(pe.nome,bn)){char nt[128];if(!ren++)snprintf(nome1,sizeof nome1,"%s",guia_nome_tela(bn,nt,sizeof nt));}
    if(pe.oculto&&!(tem&&base.oculto))ocu++;
    if(tem&&pe.ordem!=base.ordem)ord=1;
  }
  size_t k=0;
  #define GD_ED_JUNTA(...) do{if(k&&k<sizeof resumo)k+=(size_t)snprintf(resumo+k,sizeof resumo-k," · ");if(k<sizeof resumo)k+=(size_t)snprintf(resumo+k,sizeof resumo-k,__VA_ARGS__);}while(0)
  if(ren==1&&nome1[0])GD_ED_JUNTA(i18n("%s renomeado"),nome1);
  else if(ren>1)GD_ED_JUNTA(i18n("%d canais renomeados"),ren);
  if(ocu==1)GD_ED_JUNTA("%s",i18n("1 canal oculto"));
  else if(ocu>1)GD_ED_JUNTA(i18n("%d canais ocultos"),ocu);
  if(ord)GD_ED_JUNTA("%s",i18n("Ordem alterada"));
  #undef GD_ED_JUNTA
  int np=edremoto_pendentes();
  snprintf(pend,sizeof pend,i18n("%d alterações pendentes"),np);
  float lh=txt_bloco(GD_BODY,i18n("Confira as mudanças feitas pelo celular antes de aplicar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y-2,w,25,1,2);
  y+=(lh>40?50:25)+12;
  /* Linha i2X3z: informativa (sem foco), apoio em $glass-fg-88. */
  gd_icone("aj_list-checks",x+20,y+20,24,NV_C_GLASS_FG);
  gd_tx(GD_BODYL,pend,NV_C_GLASS_FG,x+60,y+(resumo[0]?7:18),w-80);
  if(resumo[0])gd_tx(GD_CAP,resumo,NV_C_GLASS_FG_88,x+60,y+37,w-80);
  y+=64+12+8;
  float bx=x;
  bx+=gd_pilula(2940,"aj_check",i18n("Aplicar alterações"),bx,y,56,0)+12;
  gd_pilula(2941,"aj_x",i18n("Descartar"),bx,y,56,0);
}
static void gd_ed_bloco(int tipo,float x,float w,float y){
  if(tipo==GV_ED_ENVIADO)gd_ed_enviado(x,w,y);
  else if(tipo==GV_ED_SEM_REDE)gd_ed_sem_rede_bloco(x,w,y);
  else gd_ed_qr(tipo,x,w,y);
}
static void gd_edremoto_folha(void){
  int tipo=gd_ed_tipo();
  Uint32 agora=SDL_GetTicks();
  /* Fio de 20 s sem a pagina abrir no celular: o QR com aviso (D-04b). */
  if(gv_reg&&gv_ed_modo==GV_ED_ENVIADO&&gv_ed_convite_ativo&&!celular_conectado()&&
     agora-gv_ed_envio_ms>=GV_ED_ENVIO_MS){
    gv_ed_cancelar_convite();
    gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR_AVISO;
    if(focus==GV_ED_ID_QR)focus=2942;
    tipo=gd_ed_tipo();
  }
  if(gd_ed_mostrado<0||gd_ed_sessao!=gv_ed_seq){gd_ed_sessao=gv_ed_seq;gd_ed_mostrado=tipo;gd_ed_ant=-1;gd_ed_h=gd_ed_altura(tipo);}
  else if(gv_reg&&tipo!=gd_ed_mostrado){gd_ed_ant=gd_ed_mostrado;gd_ed_mostrado=tipo;gd_ed_troca_ms=agora;gd_ed_h0=gd_ed_h;}
  int red=gv_reduzir_movimento();
  float el=gd_ed_ant>=0?(float)(agora-gd_ed_troca_ms):1e9f;
  float p=red?1:anim_clamp(el/GD_ED_CRUZA_MS,0,1);
  float hk=red||el>=GD_ED_ALTURA_MS?1:(float)f05_expo_pow2((double)el/(double)GD_ED_ALTURA_MS);
  float h1=gd_ed_altura(tipo);
  if(gv_reg)gd_ed_h=gd_ed_ant>=0?anim_mistura(gd_ed_h0,h1,hk):h1;
  if(p>=1&&hk>=1)gd_ed_ant=-1;
  gd_texto_inter=1;
  GfxRect box=dvr_folha_corpo(640,(int)(gd_ed_h+0.5f),i18n(tipo==GV_ED_REVISAR?"Revisar alterações":"Editar canais pelo celular"),1);
  float x=box.x+GD_PAD,w=box.w-2*GD_PAD,y=118;
  float pad=gd_pad_pilula;gd_pad_pilula=16.0f;   /* pilula i6mpH3 da lib: padding 16 */
  float og=gfx_opacidade_grupo;
  int ant=gd_ed_ant;
  if(tipo==GV_ED_REVISAR||ant==GV_ED_REVISAR){
    if(ant>=0){
      int reg_ant=gv_reg;gv_reg=0;
      gfx_opacidade_grupo=og*(1-p);
      if(ant==GV_ED_REVISAR)gd_ed_revisar(x,w,y);
      else{txt_bloco(GD_BODY,i18n("Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y-2,w,25,1,2);gd_ed_bloco(ant,x,w,y+48+12);}
      gv_reg=reg_ant;
    }
    gfx_opacidade_grupo=og*(ant>=0?p:1);
    if(tipo==GV_ED_REVISAR)gd_ed_revisar(x,w,y);
    else{txt_bloco(GD_BODY,i18n("Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y-2,w,25,1,2);gd_ed_bloco(tipo,x,w,y+48+12);}
  }else{
    /* A explicacao e comum aos blocos de envio: fica parada no crossfade. */
    txt_bloco(GD_BODY,i18n("Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y-2,w,25,1,2);
    y+=48+12;
    if(ant>=0){
      int reg_ant=gv_reg;gv_reg=0;
      gfx_opacidade_grupo=og*(1-p);gd_ed_bloco(ant,x,w,y);
      gv_reg=reg_ant;
    }
    gfx_opacidade_grupo=og*(ant>=0?p:1);
    gd_ed_bloco(tipo,x,w,y);
  }
  gfx_opacidade_grupo=og;
  gd_pad_pilula=pad;
  gd_folha_fim();
  gd_texto_inter=0;
}

static int gv_dvr_comp_activate(void){
  if(!strcmp(screen,"dvr-lista")){
    if(dvr_conf_ativo){
      if(focus==GV_DVR_ID_CONF_APAGAR)dvr_conf_confirmar();
      else dvr_conf_cancelar();
      return 1;
    }
    if(!dvr_suportado(NULL,0)){dvr_aberto=0;dvr_conf_reset();gv_voltar();return 1;}
    if(focus>=2900&&focus<2900+GV_DVR_MAX_AG){
      DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG),idx=focus-2900;
      if(idx<nag&&dvr_ag_elegivel(&ag[idx])){
        int ok=dvr_cancelar(ag[idx].canalId,ag[idx].ini);
        glem_aviso_curto(i18n(ok?"Gravação cancelada":"Não foi possível cancelar"));
        int nag2=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
        int ng2=dvr_listar_gravacoes(NULL,0);
        if(!dvr_foco_valido(focus,ag,nag2,ng2)){
          int prox=-1;
          for(int i=idx;i<nag2;i++)if(dvr_ag_elegivel(&ag[i])){prox=2900+i;break;}
          if(prox<0)for(int i=idx-1;i>=0;i--)if(dvr_ag_elegivel(&ag[i])){prox=2900+i;break;}
          focus=prox>=0?prox:dvr_foco_chegada(ag,nag2,ng2);
        }
      }
    }else if(focus>=2910&&focus<2910+GV_DVR_MAX_GR){
      DvrGravacao grav[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR),idx=focus-2910;
      if(idx<ng&&grav[idx].arquivoLocal[0]&&access(grav[idx].arquivoLocal,R_OK)==0){
        snprintf(dvr_play_id,sizeof dvr_play_id,"%s",grav[idx].id);
        snprintf(dvr_play_title,sizeof dvr_play_title,"%s",grav[idx].titulo[0]?grav[idx].titulo:grav[idx].canalNome);
        snprintf(dvr_play_path,sizeof dvr_play_path,"%s",grav[idx].arquivoLocal);
        dvr_play_pending=1;guia_fechar();g5ui_close();
      }else glem_aviso_curto(i18n("Arquivo de gravação indisponível"));
    }else if(focus>=2920&&focus<2920+GV_DVR_MAX_GR){
      /* Decisao obrigatoria de produto: nunca apagar direto; abrir confirmacao 1 passo. */
      DvrGravacao grav[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR),idx=focus-2920;
      if(idx<ng)dvr_conf_abrir(&grav[idx],idx);
    }else{dvr_aberto=0;dvr_conf_reset();gv_voltar();}
    return 1;
  }
  if(!strcmp(screen,"edremoto-tv")){
    if(focus==2940){
      int ok=edremoto_commit();
      if(ok){
        gv_snap_force=1;
        glem_aviso_curto(i18n("Alterações aplicadas"));
        gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR;
        focus=2942;
      }else{
        int pend=edremoto_pendentes();
        glem_aviso_curto(i18n(pend>0?"Não foi possível salvar a lista":"Sem alterações pendentes"));
        if(pend>0){gv_ed_modo=GV_ED_REVISAR;focus=2940;}
        else{gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR;focus=2942;}
      }
    }else if(focus==2941){
      char st[64];
      edremoto_descartar();
      snprintf(st,sizeof st,"{\"s\":\"reset\",\"n\":%u}",++gv_edremoto_reset_seq);
      celular_status(st);
      glem_aviso_curto(i18n("Alterações descartadas"));
      gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR;
      focus=2942;
    }else if(focus==2942){
      gv_edremoto_novo();
    }else if(focus==GV_ED_ID_QR){
      gv_ed_cancelar_convite();
      gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR;
      focus=2942;
    }else{
      gv_ed_cancelar_convite();
      gv_voltar();
    }
    return 1;
  }
  return 0;
}

static int gv_dvr_comp_event(SDL_Keycode k,int repeat){
  int ok=(k==SDLK_RETURN||k==SDLK_KP_ENTER);
  int back=(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE);

  if(!strcmp(screen,"dvr-lista")){
    /* Prioridade maxima: confirmacao de exclusao captura todos os eventos. */
    if(dvr_conf_ativo){
      if(repeat)return 1;
      if(back){dvr_conf_cancelar();return 1;}
      if(k==SDLK_LEFT){focus=GV_DVR_ID_CONF_CANCEL;return 1;}
      if(k==SDLK_RIGHT){focus=GV_DVR_ID_CONF_APAGAR;return 1;}
      if(ok){
        if(focus==GV_DVR_ID_CONF_APAGAR)dvr_conf_confirmar();
        else dvr_conf_cancelar();
        return 1;
      }
      return 1;
    }
    if(repeat&&(ok||back))return 1;
    if(back){dvr_aberto=0;dvr_conf_reset();return 0;}
    DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
    DvrGravacao grav[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
    if(!dvr_aberto||!dvr_foco_valido(focus,ag,nag,ng)){
      dvr_aberto=1;
      focus=dvr_foco_chegada(ag,nag,ng);
    }
    if(!gv_arrow(k))return 0;
    if(!dvr_suportado(NULL,0)||(nag==0&&ng==0)){focus=GV_DVR_ID_VOLTAR;return 1;}
    /* Colunas D-01 (dvr.md): ↑/↓ mantem coluna e pulam lacunas (Concluido/Cancelado/Erro);
     * ← vai de Apagar (2920+i) a gravacao (2910+i); → volta a Apagar (2920+i). */
    if(focus>=2900&&focus<2900+nag){
      int cur=focus-2900;
      if(k==SDLK_DOWN){
        for(int i=cur+1;i<nag;i++)if(dvr_ag_elegivel(&ag[i])){focus=2900+i;return 1;}
        if(ng>0)focus=2920;
      }else if(k==SDLK_UP){
        for(int i=cur-1;i>=0;i--)if(dvr_ag_elegivel(&ag[i])){focus=2900+i;return 1;}
      }
      return 1;
    }
    if(focus>=2920&&focus<2920+ng){
      int cur=focus-2920;
      if(k==SDLK_DOWN&&cur+1<ng)focus=2920+cur+1;
      else if(k==SDLK_UP){
        if(cur>0)focus=2920+cur-1;
        else{int u=dvr_ultimo_ag_elegivel(ag,nag);if(u>=0)focus=2900+u;}
      }else if(k==SDLK_LEFT)focus=2910+cur;
      return 1;
    }
    if(focus>=2910&&focus<2910+ng){
      int cur=focus-2910;
      if(k==SDLK_DOWN&&cur+1<ng)focus=2910+cur+1;
      else if(k==SDLK_UP){
        if(cur>0)focus=2910+cur-1;
        else{int u=dvr_ultimo_ag_elegivel(ag,nag);if(u>=0)focus=2900+u;}
      }else if(k==SDLK_RIGHT)focus=2920+cur;
      return 1;
    }
    return 1;
  }

  if(!strcmp(screen,"edremoto-tv")){
    if(repeat&&(ok||back))return 1;   /* D-04d: bloqueia renovacao multipla / confirmacao em OK mantido */
    if(back){
      /* Voltar cancela convite pendente mas preserva edicoes em revisao (D-08). */
      gv_ed_cancelar_convite();
      gv_ed_seq++;
      return 0;
    }
    if(gv_arrow(k)){
      int tipo=gd_ed_tipo();
      if(tipo==GV_ED_REVISAR){
        if(k==SDLK_RIGHT)focus=2941;
        else if(k==SDLK_LEFT)focus=2940;
      }else if(tipo==GV_ED_ENVIADO){
        focus=GV_ED_ID_QR;
      }else{
        focus=2942;
      }
      return 1;
    }
  }
  return 0;
}

static void gv_dvr_comp_tick(void){
  /* Troca de perfil ou sessao: invalida confirmacao DVR e convite/respostas antigas. */
  if(dvr_sess_perfil<0){
    dvr_sess_perfil=profile;
    snprintf(dvr_sess_conta,sizeof dvr_sess_conta,"%s",account);
  }else if(dvr_sess_perfil!=profile||strcmp(dvr_sess_conta,account)!=0){
    dvr_conf_reset();
    dvr_aberto=0;
    dvr_ilha_ativo=0;
    dvr_sess_perfil=profile;
    snprintf(dvr_sess_conta,sizeof dvr_sess_conta,"%s",account);
  }
  if(gv_ed_perfil<0){
    gv_ed_perfil=profile;
    snprintf(gv_ed_conta,sizeof gv_ed_conta,"%s",account);
  }else if(gv_ed_perfil!=profile||strcmp(gv_ed_conta,account)!=0){
    gv_ed_invalidar_sessao();
    char descarte[CEL_CORPO_MAX+1];
    while(celular_pegar(descarte,sizeof descarte)){}
    celular_fechar();
    edremoto_encerrar();
    if(!strcmp(screen,"edremoto-tv")){
      gv_edremoto_sessao(1);
      if(edremoto_pendentes()>0){gv_ed_modo=GV_ED_REVISAR;focus=2940;}
      else{gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR;focus=2942;}
    }
  }
  if(strcmp(screen,"dvr-lista")!=0){
    dvr_conf_reset();
    dvr_aberto=0;
    dvr_ilha_ativo=0;
  }else{
    DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
    DvrGravacao grav[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
    if(!dvr_aberto||!dvr_foco_valido(focus,ag,nag,ng)){
      if(!dvr_aberto){dvr_aberto=1;dvr_scroll=dvr_scroll_v=0.0f;}
      focus=dvr_foco_chegada(ag,nag,ng);
    }
  }
  if(strcmp(screen,"edremoto-tv")!=0){
    if(gv_ed_convite_ativo){gv_ed_cancelar_convite();gv_ed_seq++;}
    return;
  }
  Uint32 agora=SDL_GetTicks();
  /* Prazo real de 20 s do convite Companion (D-04a -> D-04b): ao vencer,
   * cancela espera e impede que resposta tardia reabra GV_ED_ENVIADO. */
  if(gv_ed_modo==GV_ED_ENVIADO&&gv_ed_convite_ativo&&!celular_conectado()&&
     agora-gv_ed_envio_ms>=GV_ED_ENVIO_MS){
    gv_ed_cancelar_convite();
    gv_ed_modo=gd_ed_sem_rede()?GV_ED_SEM_REDE:GV_ED_QR_AVISO;
    if(focus==GV_ED_ID_QR)focus=2942;
  }
  /* Fronteira de 48 h (D-04d): retira QR valido ao vencer. */
  if((gv_ed_modo==GV_ED_QR||gv_ed_modo==GV_ED_QR_AVISO)&&gd_ed_vencido()){
    gv_ed_modo=GV_ED_QR_AVISO;
    if(edremoto_pendentes()==0&&focus!=2942)focus=2942;
  }
  char data[CEL_CORPO_MAX+1];
  if(celular_pegar(data,sizeof data)){
    int valido=(gv_ed_perfil==profile&&!strcmp(gv_ed_conta,account)&&!gd_ed_vencido());
    int auto_c=(int)js_num(data,NULL,"auto_commit",0)!=0;
    int ok=valido&&(long)js_num(data,NULL,"reset_seq",-1)==(long)gv_edremoto_reset_seq&&edremoto_aplicar_lote(data,auto_c);
    if(ok){
      gv_ed_cancelar_convite();
      gv_snap_force=1;
      if(!auto_c&&edremoto_pendentes()>0){gv_ed_modo=GV_ED_REVISAR;focus=2940;}
    }
    {char st[64];snprintf(st,sizeof st,"{\"s\":\"%s\",\"n\":%u}",ok?"ok":"err",gv_edremoto_reset_seq);celular_status(st);}
    glem_aviso_curto(i18n(ok?(auto_c?"Alterações aplicadas":"Edições recebidas na fila"):"Código inválido ou sem alterações"));
  }
}
