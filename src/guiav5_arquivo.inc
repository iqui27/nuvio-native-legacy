/* Fluxo 05 · Do arquivo do canal: gravar o que ja passou (D-20), dois programas na mesma
 * hora (D-19) e entrar num jogo que ja comecou (E-26). Quem monta o endereco e
 * canalarquivo.h; quem baixa, dvr.h. Incluido por guiav5ui.c. */
#define AQ_ID 5440
enum{AQ_PASSOU,AQ_CHOQUE,AQ_JOGO};
static struct{
  int modo;
  char canal[96],nome[128],titulo[160];time_t ini,fim;
  int dias,tem;                          /* dias guardados; 1 = este trecho ainda esta la */
  DvrRegraVez prox;int nprox;
  DvrAgendamento outro;int guardar,podeNovo,podeOutro,teto;   /* D-19 */
  EspEvento ev;
}aq;

/* 8 Mbps, o mesmo chute de Gravar sempre. */
static unsigned long long aq_tamanho(time_t ini,time_t fim){return (unsigned long long)(fim>ini?fim-ini:0)*1000000ull;}
static int aq_passou(const char *canal,const EpgProg *p){return p&&p->fim>p->ini&&p->fim<=time(NULL)&&guia_canal_arquivo_tem(canal,p->ini);}
/* Assistir do arquivo: um video com comeco e fim, fora do que se esta vendo. */
static void aq_tocar(const char *canal,const char *tit,time_t ini,time_t fim){
  char titulo[160];snprintf(titulo,sizeof titulo,"%s",tit);
  snprintf(dvr_play_id,sizeof dvr_play_id,"%s",canal);snprintf(dvr_play_title,sizeof dvr_play_title,"%s",titulo);
  dvr_play_ini=ini;dvr_play_fim=fim;dvr_play_path[0]=0;
  if(gv_overlay())gv_voltar();
  dvr_play_pending=2;   /* o Guia fica por baixo: Voltar traz o mesmo lugar */
}
static void aq_abrir_passou(const char *canal,const char *nome,const EpgProg *p){
  memset(&aq,0,sizeof aq);aq.modo=AQ_PASSOU;aq.ini=p->ini;aq.fim=p->fim;
  snprintf(aq.canal,sizeof aq.canal,"%s",canal);snprintf(aq.nome,sizeof aq.nome,"%s",nome);snprintf(aq.titulo,sizeof aq.titulo,"%s",p->titulo&&p->titulo[0]?p->titulo:nome);
  aq.dias=guia_canal_arquivo_dias(canal);aq.tem=1;
  aq.nprox=dvrregra_prever_serie(canal,aq.titulo,0,&aq.prox,1);
  gv_go("arquivo");focus=AQ_ID;
}
/* 1 = abriu a pergunta: a conta nao aguenta mais uma gravacao nesta hora. */
static int aq_choque(const char *canal,const char *nome,const char *titulo,time_t ini,time_t fim){
  DvrAgendamento o;
  if(!layout_tv_ativo()||!dvrregra_choque(canal,ini,fim,&o))return 0;
  memset(&aq,0,sizeof aq);aq.modo=AQ_CHOQUE;aq.outro=o;aq.ini=ini;aq.fim=fim;
  snprintf(aq.canal,sizeof aq.canal,"%s",canal);snprintf(aq.nome,sizeof aq.nome,"%s",nome);snprintf(aq.titulo,sizeof aq.titulo,"%s",titulo);
  aq.podeNovo=guia_canal_arquivo_dias(canal);aq.podeOutro=guia_canal_arquivo_dias(o.canalId);
  aq.guardar=1;aq.teto=dvrregra_conexoes(canal);
  gv_go("arquivo");focus=AQ_ID;return 1;
}
/* O jogo ja comecou e o canal guarda o comeco: pergunta de onde entrar. */
static int aq_jogo(const EspEvento *e,const char *canal,const char *nome){
  time_t t=time(NULL);
  if(!layout_tv_ativo()||!e||e->estado!=1||e->nParticipantes!=2||t-e->inicio<300||!guia_canal_arquivo_tem(canal,e->inicio))return 0;
  memset(&aq,0,sizeof aq);aq.modo=AQ_JOGO;aq.ev=*e;aq.ini=e->inicio;aq.fim=t;
  snprintf(aq.canal,sizeof aq.canal,"%s",canal);snprintf(aq.nome,sizeof aq.nome,"%s",nome);
  #define AQ_N(p) (e->participantes[p].curto[0]?e->participantes[p].curto:e->participantes[p].nome)
  snprintf(aq.titulo,sizeof aq.titulo,"%.70s \xc3\x97 %.70s",AQ_N(0),AQ_N(1));
  #undef AQ_N
  gv_go("arquivo");focus=AQ_ID;return 1;
}
static const char *aq_titulo_outro(void){return aq.outro.titulo[0]?aq.outro.titulo:aq.outro.canalNome;}
/* O canal do lado que NAO foi escolhido tem arquivo? O foco diz quem fica ao vivo. */
static int aq_pode(void){return focus==AQ_ID?aq.podeNovo:focus==AQ_ID+1?aq.podeOutro:aq.podeNovo&&aq.podeOutro;}
static void aq_folha(void){
  char s[220],h[16],b[40];
  if(aq.modo==AQ_JOGO){
    gf_abrir(0,2,0,aq.titulo);
    gv_hora(aq.ini,h,sizeof h);snprintf(s,sizeof s,i18n("Do arquivo do canal, desde as %s"),h);
    gf(AQ_ID,"aj_history",i18n("Do começo"),s,NULL,GF_NADA);
    gf(AQ_ID+1,"aj_radio",i18n("Ao vivo"),i18n(ajustes_esportes_sem_spoiler()?"Mostra o placar":"No que está passando agora"),NULL,GF_NADA);
    gf_fechar();return;
  }
  if(aq.modo==AQ_CHOQUE){
    gf_abrir(2,3,0,i18n("Não dá para gravar os dois"));gf_grupo(i18n("Gravar ao vivo"));
    gv_hora(aq.outro.ini,h,sizeof h);snprintf(s,sizeof s,"%s, %s",aq.outro.estado==DVR_AG_GRAVANDO?i18n("Gravando agora"):h,aq.outro.canalNome);
    gf(AQ_ID,"aj_circle-dot",aq_titulo_outro(),s,NULL,focus!=AQ_ID+1?GF_MARCA:GF_NADA);
    gv_hora(aq.ini,h,sizeof h);snprintf(s,sizeof s,"%s, %s",h,aq.nome);
    gf(AQ_ID+1,"aj_circle-dot",aq.titulo,s,NULL,focus==AQ_ID+1?GF_MARCA:GF_NADA);
    gf_grupo(i18n("O outro"));
    if(aq.podeNovo||aq.podeOutro){
      int d=focus==AQ_ID+1?aq.podeOutro:aq.podeNovo;
      if(d)snprintf(s,sizeof s,i18n(d==1?"%s guarda %d dia":"%s guarda %d dias"),focus==AQ_ID+1?aq.outro.canalNome:aq.nome,d);
      else snprintf(s,sizeof s,i18n("%s não guarda o que já passou"),focus==AQ_ID+1?aq.outro.canalNome:aq.nome);
      gf(AQ_ID+2,"aj_history",i18n("Pegar do arquivo depois"),s,NULL,aq.guardar&&d?GF_LIGA:GF_DESLIGA);
    }else gf(0,"aj_history",i18n("Fica sem gravar"),i18n("Estes canais não guardam o que já passou"),NULL,GF_NADA);
    gf_fechar();return;
  }
  int grava=dvr_suportado(NULL,0),ja=grava&&dvr_agendado(aq.canal,aq.ini),reg=dvrregra_achar(DVRR_SERIE,aq.canal,aq.titulo)>=0;
  gf_abrir(0,grava?3:1,0,aq.titulo);
  snprintf(s,sizeof s,i18n("%d min"),(int)((aq.fim-aq.ini)/60));
  gf(AQ_ID,"aj_play",i18n("Assistir desde o início"),s,NULL,GF_NADA);
  if(grava){
    dvr_fmt_bytes(aq_tamanho(aq.ini,aq.fim),b,sizeof b);snprintf(s,sizeof s,i18n("Cerca de %s"),b);
    gf(AQ_ID+1,"aj_download",i18n(ja?"Guardando este programa":"Guardar este programa"),ja?i18n("Acompanhe em Gravações"):s,NULL,ja?GF_MARCA:GF_NADA);
    if(aq.nprox){char q[80];gr_quando(aq.prox.ini,q,sizeof q);snprintf(s,sizeof s,i18n("Próximo: %s"),q);}else snprintf(s,sizeof s,"%s",i18n("Nenhum outro na programação por enquanto"));
    gf(AQ_ID+2,"aj_list-video",i18n("Guardar os próximos também"),reg?i18n("Já grava sempre"):s,NULL,reg?GF_MARCA:GF_NADA);
  }
  gf_fechar();
}
/* Os dois programas na mesma linha do tempo; o que fica ao vivo em claro. */
static void aq_vit_choque(void){
  GfxRect q=GV_VIT;char s[120],h[16];time_t a=aq.outro.ini<aq.ini?aq.outro.ini:aq.ini,z=aq.outro.fim>aq.fim?aq.outro.fim:aq.fim;
  float x0=q.x+48,w=944,y0=q.y+186;
  a-=a%3600;z+=(3600-z%3600)%3600;if(z<=a)return;
  dvr_dia(aq.ini,s,sizeof s);if(s[0]>='a'&&s[0]<='z')s[0]-=32;
  gd_tx(GD_PAPEL(32,700),s,NV_C_TEXT_PRIMARY,x0,q.y+90,900);
  int horas=(int)((z-a)/3600),passo=horas>8?(horas+5)/6:1;
  for(int i=0;i<=horas;i+=passo){float x=x0+w*(float)i/(float)horas;time_t t=a+(time_t)i*3600;gv_hora(t,h,sizeof h);
    gd_cor((GfxRect){x,y0,1,300},0,NV_C_GLASS_FG,.14f);float hw=gd_larg(GD_PAPEL(20,500),h);
    gd_tx(GD_PAPEL(20,500),h,NV_C_GLASS_FG_88,i==0?x:x+hw*.5f>x0+w?x0+w-hw:x-hw*.5f,y0-34,120);}
  for(int k=0;k<2;k++){
    time_t i=k?aq.ini:aq.outro.ini,f=k?aq.fim:aq.outro.fim;int viva=(focus==AQ_ID+1)==k;char logo[512]="";const char *cid=k?aq.canal:aq.outro.canalId,*nome=k?aq.nome:aq.outro.canalNome;
    GfxRect b={x0+w*(float)(i-a)/(float)(z-a),y0+14+150.0f*(float)k,fmaxf(96,w*(float)(f-i)/(float)(z-a)),120};
    if(b.x+b.w>x0+w)b.x=x0+w-b.w;
    gd_cor(b,22,viva?NV_C_HOME21_C_F4F5F7FF:NV_C_HOME21_C_292B33,1);
    guia_canal_logo_url(cid,logo,sizeof logo);guia_logo_placa(logo,nome,(GfxRect){b.x+18,b.y+28,64,64},32,.66f,0,1);
    if(b.w>240)gd_tx(GD_PAPEL(24,700),k?aq.titulo:aq_titulo_outro(),viva?NV_C_HOME21_C_0B0D10:NV_C_GLASS_FG,b.x+100,b.y+45,b.w-116);
  }
}
static void gv_vit_arquivo(char *tit,size_t nt,char *exp,size_t ne){
  GfxRect q=GV_VIT;char d[48],h[16],h2[16],b[32],s[260];gv_cartao(q);
  if(aq.modo==AQ_JOGO){
    for(int p=0;p<2;p++){const EspParticipante *t=&aq.ev.participantes[p];float cx=q.x+q.w*(p?.73f:.27f);const char *n=t->curto[0]?t->curto:t->nome;
      gr_escudo(t,cx-85,q.y+160,170);gd_tx(GD_PAPEL(32,700),n,NV_C_TEXT_PRIMARY,cx-fminf(gd_larg(GD_PAPEL(32,700),n),380)*.5f,q.y+360,380);}
    gd_tx(GD_HERO,"\xc3\x97",NV_C_GLASS_FG_66,q.x+q.w*.5f-gd_larg(GD_HERO,"\xc3\x97")*.5f,q.y+208,80);
    if(aq.ev.detalhe[0])snprintf(tit,nt,i18n("O jogo está em %s"),aq.ev.detalhe);else snprintf(tit,nt,"%s",i18n("O jogo já começou"));
    snprintf(exp,ne,"%s",i18n(ajustes_esportes_sem_spoiler()?"O placar continua oculto até você escolher.":"Do começo, você vê tudo sem perder nada."));
    return;
  }
  if(aq.modo==AQ_CHOQUE){
    int n=aq.teto;aq_vit_choque();
    if(n==1)snprintf(tit,nt,"%s",i18n("Sua conta permite uma transmissão"));else snprintf(tit,nt,i18n("Sua conta permite %d transmissões"),n);
    snprintf(exp,ne,"%s",i18n(aq_pode()&&aq.guardar?"O outro pode ser gravado do arquivo do canal, depois que terminar.":"O outro fica sem gravar."));
    return;
  }
  {char logo[512]="";guia_canal_logo_url(aq.canal,logo,sizeof logo);guia_logo_placa(logo,aq.nome,(GfxRect){q.x+q.w*.5f-190,q.y+60,380,300},40,.8f,2,1);}
  gv_hora(aq.ini,h,sizeof h);gv_hora(aq.fim,h2,sizeof h2);dvr_fmt_bytes(aq_tamanho(aq.ini,aq.fim),b,sizeof b);
  gd_tx(GD_PAPEL(32,700),aq.titulo,NV_C_TEXT_PRIMARY,q.x+32,q.y+452,976);
  snprintf(s,sizeof s,i18n("%s, %s a %s, cerca de %s"),aq.nome,h,h2,b);gd_tx(GD_PAPEL(22,500),s,NV_C_GLASS_FG_88,q.x+32,q.y+500,976);
  dvr_dia(aq.ini,d,sizeof d);snprintf(tit,nt,i18n("Passou %s, às %s"),d,h);
  {long falta=(long)(aq.ini+(time_t)aq.dias*86400-time(NULL));int dd=(int)(falta/86400);
   if(dd>=2)snprintf(exp,ne,i18n("O canal guarda por mais %d dias. Salvo aqui, fica até você apagar."),dd);
   else snprintf(exp,ne,"%s",i18n("O canal apaga em breve. Salvo aqui, fica até você apagar."));}
}
static int aq_ativar(void){
  if(strcmp(screen,"arquivo"))return 0;
  int k=focus-AQ_ID;
  if(aq.modo==AQ_JOGO){
    char c[96];snprintf(c,sizeof c,"%s",aq.canal);
    if(k==0)aq_tocar(c,aq.titulo,aq.ini,time(NULL));
    else{gv_voltar();guia_pedir_canal_id(c);}
    return 1;
  }
  if(aq.modo==AQ_CHOQUE){
    if(k==2){aq.guardar=!aq.guardar;return 1;}
    if(k==0){int ok=!(aq.guardar&&aq.podeNovo)||dvr_guardar_arquivo(aq.canal,aq.nome,aq.titulo,aq.ini,aq.fim);
      glem_aviso_curto(i18n(!ok?"Não foi possível agendar a gravação":aq.guardar&&aq.podeNovo?"O outro vem do arquivo, depois que terminar":"Fica como estava"));}
    else{
      DvrAgendamento o=aq.outro;dvr_cancelar(o.canalId,o.ini);
      int ok=dvr_agendar(aq.canal,aq.nome,aq.titulo,aq.ini,aq.fim,0);
      if(aq.guardar&&aq.podeOutro)dvr_guardar_arquivo(o.canalId,o.canalNome,o.titulo,o.ini,o.fim);
      glem_aviso_curto(i18n(ok?"Gravação agendada":"Não foi possível agendar a gravação"));
    }
    gv_voltar();if(!strcmp(screen,"dvr-gravar"))gv_voltar();return 1;
  }
  if(k==0)aq_tocar(aq.canal,aq.titulo,aq.ini,aq.fim);
  else if(k==1){if(!dvr_agendado(aq.canal,aq.ini)&&!dvr_guardar_arquivo(aq.canal,aq.nome,aq.titulo,aq.ini,aq.fim))glem_aviso_curto(i18n("Não foi possível agendar a gravação"));}
  else if(k==2){
    int i=dvrregra_achar(DVRR_SERIE,aq.canal,aq.titulo);
    if(i<0){DvrRegra r;memset(&r,0,sizeof r);r.tipo=DVRR_SERIE;r.guardar=5;r.antes=2;r.depois=10;
      snprintf(r.alvo,sizeof r.alvo,"%s",aq.canal);dvrregra_titulo_base(aq.titulo,r.titulo,sizeof r.titulo);guia_canal_logo_url(aq.canal,r.logo,sizeof r.logo);
      if(!dvr_agendado(aq.canal,aq.ini))dvr_guardar_arquivo(aq.canal,aq.nome,aq.titulo,aq.ini,aq.fim);
      gr_salvar(&r,"Vai gravar sempre");}
  }
  return 1;
}
