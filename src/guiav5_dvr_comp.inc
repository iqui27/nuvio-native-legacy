/* DVR e Editor Remoto / Companion (D-01..D-04d, D-08, VM12) extraidos
 * mecanicamente de src/guiav5ui.c e src/guiav5_doca.inc.
 * Incluido por src/guiav5ui.c apos guiav5_doca.inc (acesso a gd_folha_corpo_w e f05_mov.h). */

/* D-04/D-08 · Editor remoto pelo celular: a folha abre direto no QR da
 * sessao LAN (o Companion ainda nao tem acao que abra o editor — chamar o
 * celular so mostrava a notificacao generica e travava a folha 20 s). O
 * bloco do envio com o fio de 20 s (VM12, GV_ED_ENVIADO) fica pronto para
 * quando houver essa acao. Sem endereco LAN, o aviso de rede (SEM_REDE). */
enum{GV_ED_QR=0,GV_ED_QR_AVISO=1,GV_ED_ENVIADO=2,GV_ED_REVISAR=3,GV_ED_SEM_REDE=4};
#define GV_ED_ENVIO_MS 20000u
#define GV_ED_ID_QR 2944
#define GV_ED_MOTIVO "chamar_editor"
static int gv_ed_modo;
static Uint32 gv_ed_envio_ms;
static unsigned gv_ed_seq;   /* uma folha aberta = uma sessao do editor */
static char gv_ed_nome[64];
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
    acento_hex,
    i18n("Editor no celular"),i18n("Editor de canais"),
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
static void gv_edremoto_abrir(void){
  gv_edremoto_sessao(0);
  CompDispositivo ds[4];int n=companion_dispositivos(ds,4);
  gv_ed_nome[0]=0;
  for(int i=0;i<n&&!gv_ed_nome[0];i++)if(ds[i].online&&ds[i].nome[0])snprintf(gv_ed_nome,sizeof gv_ed_nome,"%s",ds[i].nome);
  for(int i=0;i<n&&!gv_ed_nome[0];i++)if(ds[i].nome[0])snprintf(gv_ed_nome,sizeof gv_ed_nome,"%s",ds[i].nome);
  gv_ed_modo=GV_ED_QR;gv_ed_envio_ms=SDL_GetTicks();gv_ed_seq++;
  gv_go("edremoto-tv");
  focus=2942;
}
/* «Novo codigo» / «Tentar de novo»: outro codigo e outra sessao LAN; com
 * endereco, a folha volta ao QR (inclusive do aviso de codigo vencido). */
static void gv_edremoto_novo(void){
  gv_edremoto_sessao(1);
  gv_ed_modo=GV_ED_QR;
}
static void gv_dvr_sheet(void){
  gv_dim(0,.42f);
  float x=gv_sheet_base(240,140,1440,800);
  char motivo[192]="";
  int sup=dvr_suportado(motivo,sizeof motivo);
  gv_sheet_head(x,174,i18n("Gravações e DVR"),i18n(sup?"Agendamentos locais e cópias espelhadas em SMB na rede.":"Gerencie gravações agendadas e espelhamento SMB."));
  if(!sup){
    gfx_cor((GfxRect){x,290,1376,200},20.0f/200,GFX_TOK_RGB(NV_C_SOLID_SEG),1);
    gfx_icone((GfxRect){x+28,322,36,36},"aj_triangle-alert",.95f,.6f,.43f,1);
    gv_label(TXT_TITULO2,i18n("Indisponível nesta TV"),x+84,316,1200,0);
    txt_bloco(TXT_ILHA_CORPO,motivo[0]?motivo:i18n("Gravação em segundo plano indisponível neste sistema."),170,173,181,x+84,376,1220,30,1,3);
    gv_button(2930,i18n("Voltar"),"aj_arrow-left",x,524,300,0,0);
    return;
  }
  DvrAgendamento ag[8];int nag=dvr_listar_agendados(ag,8);
  DvrGravacao grav[8];int ng=dvr_listar_gravacoes(grav,8);
  gv_label(TXT_TITULO2,i18n("Agendamentos"),x,286,620,0);
  int na=nag>5?5:nag;
  for(int i=0;i<na;i++){
    char hi[12],hf[12],sub[220];
    gv_hora(ag[i].ini,hi,sizeof hi);gv_hora(ag[i].fim,hf,sizeof hf);
    const char *st=ag[i].estado==DVR_AG_GRAVANDO?"Gravando":ag[i].estado==DVR_AG_CONCLUIDO?"Concluído":ag[i].estado==DVR_AG_CANCELADO?"Cancelado":ag[i].estado==DVR_AG_ERRO?"Erro":"Agendado";
    snprintf(sub,sizeof sub,"%s · %s–%s · %s",ag[i].canalNome,hi,hf,i18n(st));
    gv_opt(2900+i,"aj_circle-dot",ag[i].titulo[0]?ag[i].titulo:ag[i].canalNome,sub,x,340+i*84,640,74);
  }
  if(!na)gv_label(TXT_ILHA_CORPO,i18n("Nenhuma gravação agendada."),x,348,640,1);
  float rx=x+680;
  gv_label(TXT_TITULO2,i18n("Gravações salvas"),rx,286,660,0);
  int ngr=ng>4?4:ng;
  for(int i=0;i<ngr;i++){
    char sub[220];
    double mb=(double)grav[i].bytes/(1024.0*1024.0);
    const char *smbs=grav[i].smbEstado==DVR_SMB_ENVIADO?"SMB enviado":grav[i].smbEstado==DVR_SMB_PENDENTE?"SMB pendente":grav[i].smbEstado==DVR_SMB_ERRO?"Erro SMB":"Local";
    snprintf(sub,sizeof sub,"%.1f MB · %s",mb,i18n(smbs));
    gv_opt(2910+i,"aj_play",grav[i].titulo[0]?grav[i].titulo:grav[i].canalNome,sub,rx,340+i*96,520,84);
    gv_button(2920+i,i18n("Apagar"),"aj_trash-2",rx+536,340+i*96+17,160,0,1);
  }
  if(!ngr)gv_label(TXT_ILHA_CORPO,i18n("Nenhuma gravação salva ainda."),rx,348,660,1);
  gv_button(2930,i18n("Voltar"),"aj_arrow-left",x,852,300,0,0);
}

/* D-04a..d e D-08 · Editar canais pelo celular (VM12). Folha 640 em (1232,31):
 * explicacao Body $glass-fg-88 e o bloco eTpej (enviado, QR com aviso, QR sem
 * aviso, QR vencido); com alteracoes pendentes, Revisar alteracoes (DEMJa).
 * Alturas da prancha: enviado 329, QR com aviso 555, QR 515. Troca de bloco:
 * crossfade de 160 ms linear e altura em 240 ms expo, topo fixo em y31; no
 * Reduzido, no quadro. */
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
  if(gv_ed_modo!=GV_ED_ENVIADO&&gd_ed_sem_rede())return GV_ED_SEM_REDE;
  if(gv_ed_modo==GV_ED_QR&&gd_ed_vencido())return GV_ED_QR_AVISO;
  return gv_ed_modo;
}
static float gd_ed_altura(int tipo){
  return tipo==GV_ED_ENVIADO?329.0f:tipo==GV_ED_QR_AVISO?555.0f:tipo==GV_ED_REVISAR?291.0f:515.0f;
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
  int sol=!ajustes_vidro(),aberto=celular_conectado();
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
  gd_cor(qr,NV_R_BADGE,NV_C_QR_PAPER,1);
  if(u&&u[0])celb_qr_desenhar_placa(u,qr.x,qr.y,qr.w,NV_R_BADGE,venc?.24f:1);
  float tx=x+GD_ED_QR+24,tw=w-GD_ED_QR-24;
  const char *end=aviso&&u&&u[0]?gd_ed_endereco():NULL;
  float th=gd_caixa(GD_BODYL)+(end?6+gd_caixa(GD_CAP16):0),ty=y+(GD_ED_QR-th)*.5f;
  gd_tx(GD_BODYL,i18n("Aponte a câmera do celular"),NV_C_GLASS_FG,tx,ty,tw);
  if(end){
    float og=gfx_opacidade_grupo;if(venc)gfx_opacidade_grupo=og*.24f;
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
  float lh=txt_bloco(GD_BODY,i18n("Confira as mudanças feitas pelo celular antes de aplicar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y,w,24,1,2);
  y+=(lh>0?lh:24)+12;
  gd_linha(0,"aj_list-checks",pend,resumo[0]?resumo:NULL,NULL,x,y,w);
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
  /* Fio de 20 s sem a pagina abrir no celular: o QR com aviso. */
  if(gv_reg&&gv_ed_modo==GV_ED_ENVIADO&&!celular_conectado()&&agora-gv_ed_envio_ms>=GV_ED_ENVIO_MS){
    gv_ed_modo=GV_ED_QR_AVISO;if(focus==GV_ED_ID_QR)focus=2942;tipo=gd_ed_tipo();
  }
  if(gd_ed_mostrado<0||gd_ed_sessao!=gv_ed_seq){gd_ed_sessao=gv_ed_seq;gd_ed_mostrado=tipo;gd_ed_ant=-1;gd_ed_h=gd_ed_altura(tipo);}
  else if(gv_reg&&tipo!=gd_ed_mostrado){gd_ed_ant=gd_ed_mostrado;gd_ed_mostrado=tipo;gd_ed_troca_ms=agora;gd_ed_h0=gd_ed_h;}
  int red=gv_reduzir_movimento();
  float el=gd_ed_ant>=0?(float)(agora-gd_ed_troca_ms):1e9f;
  float p=red?1:anim_clamp(el/GD_ED_CRUZA_MS,0,1);
  float hk=red||el>=GD_ED_ALTURA_MS?1:1-powf(2,-10*el/GD_ED_ALTURA_MS);
  float h1=gd_ed_altura(tipo);
  if(gv_reg)gd_ed_h=gd_ed_ant>=0?anim_mistura(gd_ed_h0,h1,hk):h1;
  if(p>=1&&hk>=1)gd_ed_ant=-1;
  gd_texto_inter=1;
  gd_folha_corpo(gd_ed_h,i18n(tipo==GV_ED_REVISAR?"Revisar alterações":"Editar canais pelo celular"));
  float x=GD_FOLHA_X+GD_PAD,w=GD_FOLHA_W-2*GD_PAD,y=118;
  float pad=gd_pad_pilula;gd_pad_pilula=16.0f;   /* pilula i6mpH3 da lib: padding 16 */
  float og=gfx_opacidade_grupo;
  int ant=gd_ed_ant;
  if(tipo==GV_ED_REVISAR||ant==GV_ED_REVISAR){
    if(ant>=0){gfx_opacidade_grupo=og*(1-p);
      if(ant==GV_ED_REVISAR)gd_ed_revisar(x,w,y);
      else{txt_bloco(GD_BODY,i18n("Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y,w,24,1,2);gd_ed_bloco(ant,x,w,y+48+12);}}
    gfx_opacidade_grupo=og*(ant>=0?p:1);
    if(tipo==GV_ED_REVISAR)gd_ed_revisar(x,w,y);
    else{txt_bloco(GD_BODY,i18n("Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y,w,24,1,2);gd_ed_bloco(tipo,x,w,y+48+12);}
  }else{
    /* A explicacao e comum aos blocos de envio: fica parada no crossfade. */
    txt_bloco(GD_BODY,i18n("Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar."),GFX_TOK_BYTES(NV_C_GLASS_FG_88),x,y,w,24,1,2);
    y+=48+12;
    if(ant>=0){gfx_opacidade_grupo=og*(1-p);gd_ed_bloco(ant,x,w,y);}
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
    if(focus>=2900&&focus<2905){
      DvrAgendamento ag[8];int nag=dvr_listar_agendados(ag,8),idx=focus-2900;
      if(idx<nag&&(ag[idx].estado==DVR_AG_PENDENTE||ag[idx].estado==DVR_AG_GRAVANDO)){
        int ok=dvr_cancelar(ag[idx].canalId,ag[idx].ini);
        glem_aviso_curto(i18n(ok?"Gravação cancelada":"Não foi possível cancelar"));
      }
    }else if(focus>=2910&&focus<2914){
      DvrGravacao grav[8];int ng=dvr_listar_gravacoes(grav,8),idx=focus-2910;
      if(idx<ng&&grav[idx].arquivoLocal[0]&&access(grav[idx].arquivoLocal,R_OK)==0){
        snprintf(dvr_play_id,sizeof dvr_play_id,"%s",grav[idx].id);
        snprintf(dvr_play_title,sizeof dvr_play_title,"%s",grav[idx].titulo[0]?grav[idx].titulo:grav[idx].canalNome);
        snprintf(dvr_play_path,sizeof dvr_play_path,"%s",grav[idx].arquivoLocal);
        dvr_play_pending=1;guia_fechar();g5ui_close();
      }else glem_aviso_curto(i18n("Arquivo de gravação indisponível"));
    }else if(focus>=2920&&focus<2924){
      DvrGravacao grav[8];int ng=dvr_listar_gravacoes(grav,8),idx=focus-2920;
      if(idx<ng){int ok=dvr_apagar_gravacao(grav[idx].id);glem_aviso_curto(i18n(ok?"Gravação apagada":"Não foi possível apagar"));}
    }else gv_voltar();
    return 1;
  }
  if(!strcmp(screen,"edremoto-tv")){
    if(focus==2940){int ok=edremoto_commit();gv_snap_force=1;glem_aviso_curto(i18n(ok?"Alterações aplicadas":"Sem alterações pendentes"));}
    else if(focus==2941){char st[64];edremoto_descartar();snprintf(st,sizeof st,"{\"s\":\"reset\",\"n\":%u}",++gv_edremoto_reset_seq);celular_status(st);glem_aviso_curto(i18n("Alterações descartadas"));}
    else if(focus==2942)gv_edremoto_novo();
    else if(focus==GV_ED_ID_QR){gv_ed_modo=GV_ED_QR;focus=2942;}
    else gv_voltar();
    return 1;
  }
  return 0;
}

static int gv_dvr_comp_event(SDL_Keycode k,int repeat){
  (void)k;(void)repeat;
  return 0;
}

static void gv_dvr_comp_tick(void){
  if(!strcmp(screen,"edremoto-tv")){
    char data[CEL_CORPO_MAX+1];
    if(celular_pegar(data,sizeof data)){
      int auto_c=(int)js_num(data,NULL,"auto_commit",0)!=0;
      int ok=(long)js_num(data,NULL,"reset_seq",-1)==(long)gv_edremoto_reset_seq&&edremoto_aplicar_lote(data,auto_c);
      if(ok)gv_snap_force=1;
      {char st[64];snprintf(st,sizeof st,"{\"s\":\"%s\",\"n\":%u}",ok?"ok":"err",gv_edremoto_reset_seq);celular_status(st);}
      glem_aviso_curto(i18n(ok?(auto_c?"Alterações aplicadas":"Edições recebidas na fila"):"Código inválido ou sem alterações"));
    }
  }
}
