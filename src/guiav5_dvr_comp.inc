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
#define GV_DVR_ID_REGRAS 2931   /* leva a Gravar sempre; so existe com alguma regra */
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
    ch_json,base_json,gv_edremoto_reset_seq,PAGINA_JS(i18n("Oculto")),PAGINA_JS(i18n("Visível")),PAGINA_JS(i18n("Alterações descartadas")),
    PAGINA_JS(i18n("Enviado; confirme o resultado na TV.")),PAGINA_JS(i18n("Falha na conexão")),PAGINA_JS(i18n("Falha na conexão")));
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
/* D-21: chegando do arquivo do canal, e ja da para assistir ao comeco. */
#define GV_DVR_ID_CANCELAR 2950
static int dvr_ag_chega(const DvrAgendamento *a){return a&&a->doArquivo&&a->estado==DVR_AG_GRAVANDO&&a->bytes>8000000ull&&a->arquivo[0];}
/* "1,7 de 3 GB, faltam 2 min": o ritmo e o medido nesta tela. */
static void dvr_fmt_bytes(unsigned long long bytes,char *out,size_t cap);
static void dvr_ag_andamento(const DvrAgendamento *a,char *o,size_t n){
  static time_t de,ini;static int s0;char b[32],t[32],f[64]="";
  if(a->estado!=DVR_AG_GRAVANDO){snprintf(o,n,"%s",i18n(a->fim>time(NULL)?"Depois que o programa terminar":"Na fila do arquivo do canal"));return;}
  dvr_fmt_bytes(a->bytes,b,sizeof b);
  if(a->feitoS<=0||a->durS<=0||!a->bytes){snprintf(o,n,i18n("%s até agora"),b);return;}
  if(ini!=a->ini||a->feitoS<s0){ini=a->ini;de=time(NULL);s0=a->feitoS;}
  dvr_fmt_bytes((unsigned long long)((double)a->bytes*a->durS/a->feitoS),t,sizeof t);
  long dt=(long)(time(NULL)-de);
  if(dt>=5&&a->feitoS>s0){long falta=(long)((double)(a->durS-a->feitoS)*(double)dt/(double)(a->feitoS-s0));snprintf(f,sizeof f,i18n(falta<60?"falta menos de 1 min":"faltam %ld min"),(falta+59)/60);}
  snprintf(o,n,i18n("%s de %s"),b,t);
  if(f[0]&&strlen(o)+strlen(f)+3<n){strcat(o,", ");strcat(o,f);}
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
  if(f>=GV_DVR_ID_CANCELAR&&f<GV_DVR_ID_CANCELAR+na)return dvr_ag_chega(&ag[f-GV_DVR_ID_CANCELAR]);
  if(f>=2910&&f<2910+ngr)return 1;
  if(f>=2920&&f<2920+ngr)return 1;
  if(f==GV_DVR_ID_REGRAS)return dvrregra_n()>0;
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
  float f=id?gv_ff(id):0;
  int sol=!ajustes_vidro();
  if(f<1)gd_cor(r,h*0.5f,sol?NV_C_SOLID_KEY:NV_C_GLASS_KEY,1);
  gd_cor(r,h*0.5f,dvr_perigo(),f);
  unsigned ink=NV_C_TEXT_PRIMARY;
  float tx=x+pad;
  if(icon){gd_icone(icon,tx,y+(h-20.0f)*0.5f,20.0f,ink);tx+=28.0f;}
  gd_tx(GD_BODYL,txt,ink,tx,y+(h-gd_caixa(GD_BODYL))*0.5f,w-(tx-x)-pad+6.0f);
  if(id)gd_alvo(id,x,y,w,h);
  return w;
}
/* Relogio das folhas D-01..D-03: fio, hora em Title/700 e avatar cheio de 38 a
 * 24 da borda (iMdRh). */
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
    gd_relogio(r.x+r.w,1);
  }
  gd_folha_og=gfx_opacidade_grupo;gfx_opacidade_grupo=gd_folha_og*gd_ilha_a;
  gd_folha_clip=gfx_recorte_dentro(r.x,r.y,r.w,r.h);gd_folha_recorta=1;
  /* Como em gd_folha_corpo_w: o conteudo cresce com a forma, preso a direita. */
  if(r.w<efw-1&&!gfx_transformado()){
    gfx_transformar(fx+efw,GD_ILHA_Y,r.w/efw,r.x+r.w-(fx+efw),r.y-GD_ILHA_Y);gd_folha_encolhe=1;
  }
  gd_tx(GD_TITLE,tit,NV_C_GLASS_FG,fx+GD_PAD,47,efw>220.0f?efw-220.0f:120.0f);
  if(editor)gd_cor((GfxRect){fx,95,efw,1},0,NV_C_GLASS_DIVIDER,1);
  return alvo;
}
/* Corpo de D-02 / D-03 e da confirmacao: marca de 72, titulo 28/700, apoio
 * 21/400 e a acao 20 abaixo. Devolve a altura; desenha = 0 so mede. */
static float dvr_estado(const char *ic,unsigned ci,const char *tit,const char *txt,float x,float w,int desenha,float *by){
  if(desenha){
    gd_cor((GfxRect){x,120,72,72},22,ajustes_vidro()?NV_C_GLASS_SEG:NV_C_SOLID_SEG,1);
    gd_icone(ic,x+19,139,34,ci);
    gd_tx(GD_PAPEL(28,700),tit,NV_C_TEXT_PRIMARY,x,212,w);
  }
  float bh=txt_bloco(GD_PAPEL(21,400),txt,GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,254,w,29,desenha?GFX_TOK_A(NV_C_GLASS_FG_88):0,3);
  *by=254+fmaxf(bh,29)+20;
  return *by+56+28-GD_ILHA_Y;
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
  if(id==GV_DVR_ID_REGRAS)return 31;
  if(id>=2900&&id<2900+GV_DVR_MAX_AG)return id-2900;
  if(id>=GV_DVR_ID_CANCELAR&&id<GV_DVR_ID_CANCELAR+GV_DVR_MAX_AG)return id-GV_DVR_ID_CANCELAR;
  if(id>=2910&&id<2910+GV_DVR_MAX_GR)return 8+(id-2910);
  if(id>=2920&&id<2920+GV_DVR_MAX_GR)return 8+(id-2920);
  if(id==GV_DVR_ID_VOLTAR)return 16;
  return -1;
}
static void dvr_marca_scroll(int idx,float y,float h){
  if(idx>=0&&idx<32){dvr_item_y[idx]=y+dvr_scroll;dvr_item_h[idx]=h;}
}

/* Pilula de acao da linha aberta: nao tem foco proprio, o clique vale o da linha. */
static float dvr_acao(int id,const char *ic,const char *t,float x,float y){
  float w=ceilf(gd_larg(GD_BODYL,t))+59;int reg=gv_reg;
  gd_cor((GfxRect){x,y,w,56},28,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
  gd_icone(ic,x+16,y+18.5f,19,NV_C_TEXT_PRIMARY);
  gd_tx(GD_BODYL,t,NV_C_TEXT_PRIMARY,x+43,y+(56-gd_caixa(GD_BODYL))*.5f,w-50);
  if(reg&&!gd_sem_ponteiro)ponteiro_alvo(x,y,w,56,point_focus,point_activate,id,0);
  return x+w+10;
}
static void gv_dvr_sheet(void){
  int red=gv_reduzir_movimento();
  char motivo[192]="";
  int sup=dvr_suportado(motivo,sizeof motivo);
  gd_texto_inter=1;
  /* D-03 (pft92): DVR indisponivel nesta TV, folha 640 px. */
  if(!sup){
    if(gv_reg&&focus!=GV_DVR_ID_VOLTAR)focus=GV_DVR_ID_VOLTAR;
    const char *tit=i18n("Esta TV não grava"),*txt=motivo[0]?motivo:i18n("Gravação em segundo plano indisponível neste sistema.");
    float by,fh=dvr_estado("aj_tv",NV_C_GLASS_FG,tit,txt,0,GV_DVR_D2_W-2.0f*GD_PAD,0,&by);
    GfxRect box=gd_folha_corpo_w(GV_DVR_D2_W,(int)(fh+.5f),i18n("Gravações"));
    float x=box.x+GD_PAD;
    dvr_estado("aj_tv",NV_C_GLASS_FG,tit,txt,x,GV_DVR_D2_W-2.0f*GD_PAD,1,&by);
    gf_pilula(GV_DVR_ID_VOLTAR,"aj_arrow-left",i18n("Voltar"),x,by);
    gd_folha_fim();gd_texto_inter=0;
    return;
  }

  DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
  DvrGravacao grav[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(grav,GV_DVR_MAX_GR);
  /* Apagar pergunta na propria lista (ueanR): so as salvas, com as duas acoes sob
   * a escolhida e o espaco que volta na vitrine. */
  int conf=-1;
  if(dvr_conf_ativo){
    for(int i=0;i<ng;i++)if(!strcmp(grav[i].id,dvr_conf_id))conf=i;
    if(conf<0&&gv_reg)dvr_conf_cancelar();   /* sumiu por fora enquanto se perguntava */
    else if(gv_reg&&focus!=GV_DVR_ID_CONF_CANCEL&&focus!=GV_DVR_ID_CONF_APAGAR)focus=GV_DVR_ID_CONF_CANCEL;
    if(conf>=0)nag=0;
  }
  if(gv_reg&&(!dvr_aberto||!dvr_foco_valido(focus,ag,nag,ng))){
    dvr_aberto=1;
    focus=dvr_foco_chegada(ag,nag,ng);
  }

  /* D-02 (GKUMP): estado vazio (somente quando ambas as listas estiverem vazias). */
  if(nag==0&&ng==0){
    const char *tit=i18n("Nenhuma gravação ainda"),*txt=i18n("Escolha um programa no Guia, segure OK e selecione Gravar.");
    float by,fh=dvr_estado("aj_calendar-plus",NV_C_GLASS_FG,tit,txt,0,GV_DVR_D2_W-2.0f*GD_PAD,0,&by);
    GfxRect box=gd_folha_corpo_w(GV_DVR_D2_W,(int)(fh+.5f),i18n("Gravações"));
    float x=box.x+GD_PAD;
    dvr_estado("aj_calendar-plus",NV_C_GLASS_FG,tit,txt,x,GV_DVR_D2_W-2.0f*GD_PAD,1,&by);
    gf_pilula(GV_DVR_ID_VOLTAR,"aj_arrow-left",i18n("Voltar ao Guia"),x,by);
    gd_folha_fim();gd_texto_inter=0;
    return;
  }

  /* D-01 (JyyG9): linhas de 72. A que tem o foco abre as acoes embaixo: OK faz
   * a primeira; na gravacao, DIREITA vai a Apagar. */
  unsigned long long livre=0,total_d=0;
  int disco=dvr_espaco_disco(&livre,&total_d);
  char host[96]="",share[96]="",user[96]="";int tem_pass=0;
  int rede=dvr_smb_info(host,sizeof host,share,sizeof share,user,sizeof user,&tem_pass)&&host[0];
  static float abre[2][GV_DVR_MAX_GR];   /* 0 fechada, 1 com as acoes a mostra */
  static unsigned visto;
  if(g5_quadro_seq-visto>2)memset(abre,0,sizeof abre);
  int novo=g5_quadro_seq-visto>2||red;visto=g5_quadro_seq;
  float h=120;
  for(int g=0;g<2;g++){
    int n=g?ng:nag;if(n)h+=27;
    for(int i=0;i<n;i++){
      int on=conf>=0?g&&i==conf:g?focus==2910+i||focus==2920+i:focus==2900+i||focus==GV_DVR_ID_CANCELAR+i;
      if(gv_reg)abre[g][i]=novo?(float)on:gv_ramp_ms(abre[g][i],gv_dt,on,160);
      h+=72+74*anim_suave(abre[g][i]);
    }
  }
  int sempre=conf<0&&dvrregra_n()>0;
  h+=(conf>=0?0:72+72*sempre)-8+28;
  GfxRect box=gd_folha_corpo_w(640,(int)(h+.5f)-(int)GD_ILHA_Y,i18n("Gravações"));
  float x=box.x+GD_PAD,w=box.w-2.0f*GD_PAD,top=100,bot=fminf(h,GD_FUNDO);
  {
    float alvo=dvr_scroll,limite=fmaxf(0,h-GD_FUNDO);
    int si=conf>=0?8+conf:dvr_idx_scroll(focus);
    if(si>=0&&dvr_item_h[si]>0){
      float fy=dvr_item_y[si],fh=dvr_item_h[si];
      if(fy+fh-alvo>bot-28)alvo=fy+fh-(bot-28);
      if(fy-alvo<147)alvo=fy-147;   /* leva o titulo do grupo */
    }
    alvo=fmaxf(0,fminf(alvo,limite));
    dvr_scroll=red?alvo:anim_mola2(&dvr_scroll_v,dvr_scroll,alvo,gv_dt,T21_SCROLL);
  }
  GfxRecorteAnt clip=gfx_recorte_dentro(box.x,top,box.w,box.y+box.h-top);
  gd_vis_y0=top;gd_vis_y1=box.y+box.h;
  float y=120-dvr_scroll,og=gfx_opacidade_grupo;
  for(int g=0;g<2;g++){
    int n=g?ng:nag;
    if(!n)continue;
    gd_tx(GD_PAPEL(16,600),i18n(g?"Salvas":"Agendadas"),NV_C_GLASS_FG_66,x,y,w);y+=27;
    for(int i=0;i<n;i++){
      char sub[260],dia[48];const char *tit,*ic,*val;int id,eleg=1;
      if(g){
        char tam[32];
        dvr_fmt_bytes(grav[i].bytes,tam,sizeof tam);
        if(grav[i].ini>0){dvr_dia(grav[i].ini,dia,sizeof dia);snprintf(sub,sizeof sub,"%s · %s · %s",grav[i].canalNome,dia,tam);}
        else snprintf(sub,sizeof sub,"%s · %s",grav[i].canalNome,tam);
        tit=grav[i].titulo[0]?grav[i].titulo:grav[i].canalNome;ic="aj_play";id=2910+i;
        val=grav[i].smbEstado==DVR_SMB_ENVIADO?"Na rede":grav[i].smbEstado==DVR_SMB_PENDENTE?"Envio pendente":
            grav[i].smbEstado==DVR_SMB_ERRO?"Envio falhou":"Só nesta TV";
      }else{
        char hi[12],hf[12];
        gv_hora(ag[i].ini,hi,sizeof hi);gv_hora(ag[i].fim,hf,sizeof hf);dvr_dia(ag[i].ini,dia,sizeof dia);
        snprintf(sub,sizeof sub,"%s · %s, %s – %s",ag[i].canalNome,dia,hi,hf);
        eleg=dvr_ag_elegivel(&ag[i]);
        tit=ag[i].titulo[0]?ag[i].titulo:ag[i].canalNome;id=2900+i;
        ic=ag[i].estado==DVR_AG_GRAVANDO?"aj_circle-dot":"aj_calendar-clock";
        val=ag[i].estado==DVR_AG_GRAVANDO?"Gravando":ag[i].estado==DVR_AG_CONCLUIDO?"Concluída":
            ag[i].estado==DVR_AG_CANCELADO?"Cancelada":ag[i].estado==DVR_AG_ERRO?"Falhou":"Agendada";
        if(ag[i].doArquivo&&eleg){char an[96];ic="aj_download";val=ag[i].estado==DVR_AG_GRAVANDO?"Chegando":"Do arquivo";
          dvr_ag_andamento(&ag[i],an,sizeof an);snprintf(sub,sizeof sub,"%s",an);}
      }
      float a=anim_suave(abre[g][i]);
      dvr_marca_scroll((g?8:0)+i,y,64+74*a);
      if(!eleg)gfx_opacidade_grupo=og*.55f;
      gf_linha(eleg&&conf<0?id:0,ic,tit,sub,conf==i?NULL:i18n(val),eleg&&a<.5f?GF_SETA:0,x,y,w);
      gfx_opacidade_grupo=og;
      if(a>.01f){
        int reg=gv_reg;if(a<.9f)gv_reg=0;
        gfx_opacidade_grupo=og*a;
        float bx=x+12;
        /* A primeira pilula repete o OK da linha: o clique nela vale o mesmo. */
        if(conf>=0){
          if(i==conf){bx+=gf_pilula(GV_DVR_ID_CONF_CANCEL,"aj_x",i18n("Cancelar"),bx,y+74)-2;gf_pilula(GV_DVR_ID_CONF_APAGAR,"aj_trash-2",i18n("Apagar gravação"),bx,y+74);}
        }else if(!g&&dvr_ag_chega(&ag[i])){bx=dvr_acao(id,"aj_play",i18n("Assistir"),bx,y+74);gf_pilula(GV_DVR_ID_CANCELAR+i,"aj_x",i18n("Cancelar"),bx,y+74);}
        else bx=dvr_acao(id,g?"aj_play":"aj_x",i18n(g?"Assistir":"Cancelar gravação"),bx,y+74);
        if(g&&conf<0)gf_pilula(2920+i,"aj_trash-2",i18n("Apagar"),bx,y+74);
        gfx_opacidade_grupo=og;gv_reg=reg;
      }
      y+=72+74*a;
    }
  }
  if(conf<0){
    char d[220];
    if(rede)snprintf(d,sizeof d,share[0]?"%s/%s":"%s",host,share);
    else if(disco)dvr_fmt_espaco_par(livre,total_d,d,sizeof d);
    else snprintf(d,sizeof d,"%s",i18n("Nesta TV"));
    if(sempre){char r[80];if(dvrregra_n()==1)snprintf(r,sizeof r,"%s",dvrregra_item(0)->titulo);else snprintf(r,sizeof r,i18n("%d times, campeonatos e séries"),dvrregra_n());
      dvr_marca_scroll(31,y,64);gf_linha(GV_DVR_ID_REGRAS,"aj_repeat",i18n("Gravar sempre"),r,NULL,GF_SETA,x,y,w);y+=72;}
    gf_linha(0,"aj_hard-drive",i18n("Guardar em"),d,NULL,0,x,y,w);
  }
  if(gv_reg&&nag&&!ng&&dvr_primeiro_ag_elegivel(ag,nag)<0){   /* so encerradas: nada a acionar alem de Voltar */
    if(focus!=GV_DVR_ID_VOLTAR)focus=GV_DVR_ID_VOLTAR;
  }
  gd_vis_y0=-1e9f;gd_vis_y1=1e9f;
  gfx_recorte_voltar(clip);
  gd_folha_fim();gd_texto_inter=0;
}

/* Vitrine de D-01: o disco desta TV e o que o item em foco ocupa nele. */
static void gv_vit_dvr(char *tit,size_t nt,char *exp,size_t ne){
  DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG);
  DvrGravacao gr[GV_DVR_MAX_GR];int ng=dvr_listar_gravacoes(gr,GV_DVR_MAX_GR);
  GfxRect q=GV_VIT;char dia[48],h[16],t[220],b[32];
  int ig=focus>=2920?focus-2920:focus-2910,ia=focus>=GV_DVR_ID_CANCELAR?focus-GV_DVR_ID_CANCELAR:focus-2900,conf=0;
  if(dvr_conf_ativo)for(int i=0;i<ng;i++)if(!strcmp(gr[i].id,dvr_conf_id)){ig=i;ia=99;conf=1;}
  const char *cid=NULL,*nome=NULL;unsigned long long bytes=0;
  if(!conf&&focus>=2900&&ia<nag&&ia<10){
    cid=ag[ia].canalId;nome=ag[ia].canalNome;
    snprintf(tit,nt,"%s",ag[ia].titulo[0]?ag[ia].titulo:nome);
    dvr_dia(ag[ia].ini,dia,sizeof dia);gv_hora(ag[ia].estado==DVR_AG_GRAVANDO?ag[ia].fim:ag[ia].ini,h,sizeof h);
    if(ag[ia].doArquivo){
      if(dvr_ag_chega(&ag[ia]))snprintf(exp,ne,"%s",i18n("Você já pode assistir ao que chegou."));
      else snprintf(exp,ne,i18n("Vem do arquivo de %s, sem perder nada."),nome);
      if(ag[ia].estado==DVR_AG_GRAVANDO&&ag[ia].feitoS>0){   /* no lugar do disco, quanto ja chegou */
        char an[96],logo[512]="";float k=fminf(1,(float)ag[ia].feitoS/(float)(ag[ia].durS>0?ag[ia].durS:1));dvr_ag_andamento(&ag[ia],an,sizeof an);
        gv_cartao(q);guia_canal_logo_url(cid,logo,sizeof logo);guia_logo_placa(logo,nome,(GfxRect){q.x+q.w*.5f-190,q.y+60,380,300},40,.8f,2,1);
        gd_tx(GD_PAPEL(24,700),an,NV_C_TEXT_PRIMARY,128+GV_VX,570+GV_VY,900);
        gd_cor((GfxRect){128+GV_VX,613+GV_VY,976,10},5,NV_C_GLASS_SEG_ON,1);gd_cor((GfxRect){128+GV_VX,613+GV_VY,fmaxf(10,976*k),10},5,NV_C_TEXT_PRIMARY,1);
        return;
      }
    }else if(ag[ia].estado==DVR_AG_GRAVANDO)snprintf(exp,ne,i18n("Gravando agora em %s, até %s."),nome,h);
    else snprintf(exp,ne,i18n("Começa %s às %s em %s."),dia,h,nome);
  }else if(focus>=2910&&ig>=0&&ig<ng){
    cid=gr[ig].canalId;nome=gr[ig].canalNome;bytes=gr[ig].bytes;
    snprintf(tit,nt,"%s",gr[ig].titulo[0]?gr[ig].titulo:nome);
    dvr_dia(gr[ig].ini,dia,sizeof dia);
    snprintf(t,sizeof t,i18n("Gravado %s em %s."),dia,nome);
    snprintf(exp,ne,"%s %s",t,i18n(gr[ig].smbEstado==DVR_SMB_ENVIADO?"Uma cópia já foi enviada para a rede.":
      gr[ig].smbEstado==DVR_SMB_PENDENTE?"A cópia para a rede está na fila.":gr[ig].smbEstado==DVR_SMB_ERRO?"A cópia para a rede falhou.":"O arquivo está só nesta TV."));
  }
  if(conf){
    snprintf(t,sizeof t,"%s",tit);snprintf(tit,nt,i18n("Apagar %s?"),t);
    dvr_fmt_bytes(bytes,b,sizeof b);snprintf(exp,ne,i18n("Libera %s. Não dá para desfazer."),b);
  }
  gv_cartao(q);
  if(cid){char logo[512]="";guia_canal_logo_url(cid,logo,sizeof logo);guia_logo_placa(logo,nome,(GfxRect){q.x+q.w*.5f-190,q.y+60,380,300},40,.8f,2,1);}
  unsigned long long livre=0,total=0;
  if(!dvr_espaco_disco(&livre,&total)||!total)return;
  if(conf){char de[32],para[32];dvr_fmt_bytes(livre,de,sizeof de);dvr_fmt_bytes(livre+bytes,para,sizeof para);snprintf(t,sizeof t,i18n("de %s para %s livres"),de,para);}
  else dvr_fmt_espaco_par(livre,total,t,sizeof t);
  gd_tx(GD_PAPEL(24,700),i18n("Armazenamento interno"),NV_C_TEXT_PRIMARY,128+GV_VX,570+GV_VY,560);
  gd_tx(GD_PAPEL(20,500),t,NV_C_TEXT_PRIMARY,1104+GV_VX-gd_larg(GD_PAPEL(20,500),t),573+GV_VY,420);
  gd_cor((GfxRect){128+GV_VX,613+GV_VY,976,10},5,NV_C_GLASS_SEG_ON,1);
  float us=976*(float)f05_sat(1.0-(double)livre/(double)total),it=fminf(us,fmaxf(bytes?10:0,976*(float)((double)bytes/(double)total)));
  gd_cor((GfxRect){128,613,fmaxf(10,us),10},5,NV_C_GLASS_FG,.55f);
  if(it>0)gd_cor((GfxRect){128+us-it,613,it,10},5,conf?NV_C_PRESSURE_CRIT:NV_C_TEXT_PRIMARY,1);
  if(conf)gd_tx(GD_PAPEL(18,500),i18n("Em vermelho, o espaço que será liberado"),NV_C_GLASS_FG_88,128,637,900);
  else if(bytes){dvr_fmt_bytes(bytes,b,sizeof b);snprintf(t,sizeof t,i18n("Esta gravação ocupa %s"),b);gd_tx(GD_PAPEL(18,500),t,NV_C_GLASS_FG_88,128,637,900);}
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
static float gd_ed_revisar_h(void);
static float gd_ed_altura(int tipo){
  return tipo==GV_ED_ENVIADO?329.0f:tipo==GV_ED_QR_AVISO?555.0f:tipo==GV_ED_REVISAR?gd_ed_revisar_h():515.0f;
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
typedef struct{char t[260],d[260];const char *ic;}GdEdLinha;
/* As mudancas em linhas: ate tres nomes, os ocultos e a ordem. */
static int gd_ed_mudancas(GdEdLinha *l,int cap){
  int ren=0,ocu=0,ord=0,n=0;char ocn[220]="",ordn[128]="";int pos=0;size_t k=0;
  for(int i=0;guia_canal_regra_campos(i,NULL,NULL,NULL,NULL,NULL);i++){
    const char *id,*nome;EdremotoCanalEdicao pe,base;char a[128],c[128];
    if(!guia_canal_campos(i,&id,&nome,NULL,NULL,NULL)||!id||!id[0]||!edremoto_obter_pendencia(id,&pe))continue;
    int tem=edremoto_obter_edicao(id,&base);
    const char *bn=tem&&base.nome[0]?base.nome:nome?nome:"";
    if(pe.nome[0]&&strcmp(pe.nome,bn)&&ren++<2&&n<cap){
      snprintf(l[n].t,sizeof l[n].t,i18n("%s agora é %s"),guia_nome_tela(bn,a,sizeof a),guia_nome_tela(pe.nome,c,sizeof c));
      snprintf(l[n].d,sizeof l[n].d,"%s",i18n("Mudança de nome"));l[n++].ic="aj_pencil";
    }
    if(pe.oculto&&!(tem&&base.oculto)){
      if(ocu++<3&&k<sizeof ocn)k+=(size_t)snprintf(ocn+k,sizeof ocn-k,"%s%s",k?", ":"",guia_nome_tela(bn,a,sizeof a));
    }
    if(tem&&pe.ordem!=base.ordem&&!ord++){snprintf(ordn,sizeof ordn,"%s",guia_nome_tela(bn,a,sizeof a));pos=pe.ordem+1;}
  }
  if(ren>2&&n&&n<=cap){snprintf(l[n-1].t,sizeof l[n-1].t,i18n("Mais %d canais com nome novo"),ren-1);}
  if(ocu&&n<cap){
    if(ocu==1)snprintf(l[n].t,sizeof l[n].t,"%s",i18n("1 canal oculto"));else snprintf(l[n].t,sizeof l[n].t,i18n("%d canais ocultos"),ocu);
    snprintf(l[n].d,sizeof l[n].d,"%s",ocn);l[n++].ic="aj_eye-off";
  }
  if(ord&&n<cap){
    if(ord==1&&pos>0)snprintf(l[n].t,sizeof l[n].t,i18n("%s foi para o %dº lugar"),ordn,pos);
    else snprintf(l[n].t,sizeof l[n].t,i18n("%d canais mudaram de lugar"),ord);
    snprintf(l[n].d,sizeof l[n].d,"%s",i18n("Ordem da lista"));l[n++].ic="aj_arrow-up-down";
  }
  return n;
}
static void gd_ed_revisar(float x,float w,float y){
  GdEdLinha l[4];int n=gd_ed_mudancas(l,4);(void)y;
  gd_tx(GD_PAPEL(21,400),i18n("Confira as mudanças feitas pelo celular antes de aplicar."),NV_C_GLASS_FG_88,x,116,w);
  y=153;
  for(int i=0;i<n;i++,y+=76)gf_linha(0,l[i].ic,l[i].t,l[i].d,NULL,0,x,y,w);
  float bx=gf_pilula(2940,"aj_check",i18n("Aplicar alterações"),x,y+8);
  gf_pilula(2941,"aj_x",i18n("Descartar"),x+bx,y+8);
}
static float gd_ed_revisar_h(void){GdEdLinha l[4];return 153+76.0f*(float)gd_ed_mudancas(l,4)+8+56+28-GD_ILHA_Y;}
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

static void gr_sempre_abrir(void);
static void dvr_tocar(const DvrGravacao *g){
  if(g->arquivoLocal[0]&&access(g->arquivoLocal,R_OK)==0){
    snprintf(dvr_play_id,sizeof dvr_play_id,"%s",g->id);
    snprintf(dvr_play_title,sizeof dvr_play_title,"%s",g->titulo[0]?g->titulo:g->canalNome);
    snprintf(dvr_play_path,sizeof dvr_play_path,"%s",g->arquivoLocal);
    dvr_play_pending=1;   /* o Guia fica por baixo: Voltar traz a lista */
  }else glem_aviso_curto(i18n("Arquivo de gravação indisponível"));
}
static int gv_dvr_comp_activate(void){
  if(!strcmp(screen,"dvr-lista")){
    if(dvr_conf_ativo){
      if(focus==GV_DVR_ID_CONF_APAGAR)dvr_conf_confirmar();
      else dvr_conf_cancelar();
      return 1;
    }
    if(!dvr_suportado(NULL,0)){dvr_aberto=0;dvr_conf_reset();gv_voltar();return 1;}
    if(focus==GV_DVR_ID_REGRAS){gr_sempre_abrir();return 1;}
    int canc=focus>=GV_DVR_ID_CANCELAR&&focus<GV_DVR_ID_CANCELAR+GV_DVR_MAX_AG;
    if(canc||(focus>=2900&&focus<2900+GV_DVR_MAX_AG)){
      DvrAgendamento ag[GV_DVR_MAX_AG];int nag=dvr_listar_agendados(ag,GV_DVR_MAX_AG),idx=canc?focus-GV_DVR_ID_CANCELAR:focus-2900;
      if(!canc&&idx<nag&&dvr_ag_chega(&ag[idx])){
        DvrGravacao g;memset(&g,0,sizeof g);snprintf(g.id,sizeof g.id,"%.60s:%lld",ag[idx].canalId,(long long)ag[idx].ini);
        snprintf(g.titulo,sizeof g.titulo,"%s",ag[idx].titulo);snprintf(g.canalNome,sizeof g.canalNome,"%s",ag[idx].canalNome);snprintf(g.arquivoLocal,sizeof g.arquivoLocal,"%s",ag[idx].arquivo);
        dvr_tocar(&g);return 1;
      }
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
      if(idx<ng)dvr_tocar(&grav[idx]);else glem_aviso_curto(i18n("Arquivo de gravação indisponível"));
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
    /* D-01: CIMA e BAIXO andam pelas linhas e pulam as encerradas; DIREITA vai a
     * Apagar e ESQUERDA volta a linha. */
    if(focus>=GV_DVR_ID_CANCELAR&&focus<GV_DVR_ID_CANCELAR+nag){
      if(k==SDLK_RIGHT)return 1;
      focus=2900+focus-GV_DVR_ID_CANCELAR;if(k==SDLK_LEFT)return 1;
    }
    if(focus>=2900&&focus<2900+nag&&k==SDLK_RIGHT&&dvr_ag_chega(&ag[focus-2900])){focus=GV_DVR_ID_CANCELAR+focus-2900;return 1;}
    if(focus>=2900&&focus<2900+nag){
      int cur=focus-2900;
      if(k==SDLK_DOWN){
        for(int i=cur+1;i<nag;i++)if(dvr_ag_elegivel(&ag[i])){focus=2900+i;return 1;}
        if(ng>0)focus=2910;else if(dvrregra_n())focus=GV_DVR_ID_REGRAS;
      }else if(k==SDLK_UP){
        for(int i=cur-1;i>=0;i--)if(dvr_ag_elegivel(&ag[i])){focus=2900+i;return 1;}
      }
      return 1;
    }
    if(focus==GV_DVR_ID_REGRAS){
      if(k==SDLK_UP){if(ng>0)focus=2910+ng-1;else{int u=dvr_ultimo_ag_elegivel(ag,nag);if(u>=0)focus=2900+u;}}
      return 1;
    }
    if(focus>=2920&&focus<2920+ng){
      int cur=focus-2920;
      if(k==SDLK_DOWN){if(cur+1<ng)focus=2910+cur+1;else if(dvrregra_n())focus=GV_DVR_ID_REGRAS;}
      else if(k==SDLK_UP){
        if(cur>0)focus=2910+cur-1;
        else{int u=dvr_ultimo_ag_elegivel(ag,nag);if(u>=0)focus=2900+u;}
      }else if(k==SDLK_LEFT)focus=2910+cur;
      return 1;
    }
    if(focus>=2910&&focus<2910+ng){
      int cur=focus-2910;
      if(k==SDLK_DOWN){if(cur+1<ng)focus=2910+cur+1;else if(dvrregra_n())focus=GV_DVR_ID_REGRAS;}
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
