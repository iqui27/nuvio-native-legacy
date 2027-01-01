/* Fluxo 05 · folhas da Ilha (pranchas de 22/12 a 29/12): linha de 64 com placa
 * no icone, passo de 72, grupos em 16/600, e a VITRINE a esquerda, que mostra o
 * efeito da linha em foco. Incluido por guiav5_doca.inc. */
#define GF_X (GD_FOLHA_X+GD_PAD)
#define GF_W (GD_FOLHA_W-2*GD_PAD)
enum{GF_NADA,GF_SETA,GF_MARCA,GF_LIGA,GF_DESLIGA};
#define GF_ZERO -7        /* id 0 em gf_linha e «sem acao»; esta e a linha cujo id e mesmo 0 */

/* Interruptor 60 x 34: claro quando ligado; sobre o foco claro, inverte. */
static void gf_interruptor(int id,int on,float x,float y,float f){
  static char dono;
  float p=gv_ff_de(&dono,id,on);
  pn_chave(x-4,y-1,p,f,1.0f);
}
static void gf_linha(int id,const char *icone,const char *rot,const char *apoio,const char *valor,int fim,float x,float y,float w){
  const float h=64;
  int viva=id!=0;if(id==GF_ZERO)id=0;
  float f=viva?gv_ff(id):0,v=gv_ff_tinta(f),ax=x,ay=y;
  GfxRect r=gv_ff_ceder((GfxRect){x,y,w,h},f);x=r.x;y=r.y;
  gd_papel_foco(r,16,f);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,NV_C_HOME21_C_0B0D10,v),sub=gd_mistura(NV_C_GLASS_FG_66,NV_C_HOME21_C_393D47,v);
  if(icone){
    GfxRect p={x+12,y+10,44,44};
    gd_cor(p,13,ajustes_vidro()?NV_C_GLASS_SEG:NV_C_SOLID_SEG,1-v);
    gd_cor(p,13,NV_C_HOME21_C_0B0D10,v);
    gd_icone(icone,p.x+10.5f,p.y+10.5f,23,NV_C_GLASS_FG);
  }
  float dir=x+w-20;
  if(fim==GF_SETA){gd_icone("aj_chevron-right",x+w-40,y+22,20,sub);dir=x+w-56;}
  else if(fim==GF_MARCA){gd_icone("aj_check",x+w-42,y+21,22,ink);dir=x+w-58;}
  else if(fim==GF_LIGA||fim==GF_DESLIGA){gf_interruptor(id,fim==GF_LIGA,x+w-80,y+15,v);dir=x+w-96;}
  if(valor&&valor[0]){
    TxtEstilo e=GD_PAPEL(18,500);float vw=fminf(gd_larg(e,valor),w*.4f);
    gd_tx(e,valor,gd_mistura(NV_C_GLASS_FG_88,NV_C_HOME21_C_0B0D10,v),dir-vw,y+21,vw+4);dir-=vw+16;
  }
  float tx=x+(icone?72:20),tw=dir-tx;
  TxtEstilo er=GD_PAPEL(22,v>.5f?600:500);
  if(apoio&&apoio[0]){gd_tx(er,rot,ink,tx,y+8,tw);gd_tx(GD_PAPEL(16,500),apoio,sub,tx,y+37,tw);}
  else gd_tx(er,rot,ink,tx,y+18.5f,tw);
  if(viva)gd_alvo(id,ax,ay,w,h);
}
/* --- fluxo da folha: quem chama so conta grupos e linhas --------------------- */
static float gf_y;
static float gf_alto(int grupos,int linhas,float mais){return 120+27*grupos+72*linhas-8+mais+28-GD_ILHA_Y;}
static void gf_abrir(int grupos,int linhas,float mais,const char *tit){
  gd_texto_inter=1;gf_y=120;
  gd_folha_corpo_w(640,(int)(gf_alto(grupos,linhas,mais)+.5f),tit);
}
static void gf_fechar(void){gd_folha_fim();gd_texto_inter=0;}
static void gf_grupo(const char *t){gd_tx(GD_PAPEL(16,600),t,NV_C_GLASS_FG_66,GF_X,gf_y,GF_W);gf_y+=27;}
static void gf(int id,const char *ic,const char *rot,const char *apoio,const char *valor,int fim){
  gf_linha(id,ic,rot,apoio,valor,fim,GF_X,gf_y,GF_W);gf_y+=72;
}
static void gf_nota(const char *t){
  txt_bloco(GD_PAPEL(20,400),t,GFX_TOK_BYTES(NV_C_GLASS_FG_66),GF_X,gf_y+4,GF_W,26,GFX_TOK_A(NV_C_GLASS_FG_66),3);
}
static float gf_nota_h(const char *t){return 12+26*(gd_larg(GD_PAPEL(20,400),t)>GF_W?2:1);}
static float gf_pilula(int id,const char *ic,const char *t,float x,float y){
  float p=gd_pad_pilula;gd_pad_pilula=16;float w=gd_pilula(id,ic,t,x,y,56,0);gd_pad_pilula=p;return w+12;
}

/* --- J-21 a J-23 · Opcoes do Guia -------------------------------------------- *
 * So o que muda o que se ve agora. Cada escolha abre na propria folha e o foco
 * volta para a linha; o resto mora em «Todos os ajustes da TV ao vivo». */
static int gf_fontes_ligadas(void){GuiaFonteSaude f;int n=0;for(int i=0;guia_fonte_saude(i,&f);i++)n+=guia_fonte_ligada(i)!=0;return n;}
static int gd_op_ordem(void){return ajustes_guia_ordem()!=0;}
/* O que o Guia mostra agora: id do filtro, ou da fonte. */
static int gd_op_mostra(void){
  int sport=gd_filtro_cat("sport"),film=gd_filtro_cat("film");GuiaFonteSaude f;
  if(gv_past())return 5102;
  if(gv_fonte[0])for(int i=0;guia_fonte_saude(i,&f);i++)if(f.chave&&!strcmp(gv_fonte,f.chave))return GD_OP_FONTE_ID+i;
  if(!gv_grupo[0])return 5100;
  if(!strcmp(gv_grupo,GV_FAV))return 5101;
  if(!strcmp(gv_grupo,GV_RECENT))return 5103;
  if(sport>=0&&!strcmp(gv_grupo,gv_cat[sport]))return 5104;
  if(film>=0&&!strcmp(gv_grupo,gv_cat[film]))return 5105;
  return 0;
}
static int gd_op_escolhido(int sub){
  if(sub==5120){int m=gd_op_mostra();return m?m:5100;}
  if(sub==5121)return !guia_preview_ligado()?5127:ajustes_guia_previa_destacar()?5125:5126;
  if(sub==5110)return gd_doca_alta?5129:5128;
  return gd_op_ordem()?5131:5130;
}
static const struct{int id;const char *t,*i;}GD_OP_FILTRO[]={
  {5100,"Ao vivo","aj_radio"},{5101,"Favoritos","aj_star"},{5103,"Recentes","aj_clock-3"},
  {5104,"Esportes","aj_trophy"},{5105,"Filmes","aj_film"},{5102,"Rever (guia)","aj_history"}};
static void gd_op_escolha(void){
  int s=gd_op_sub,sel=gd_op_escolhido(s);char a[160];GuiaFonteSaude f;
#define M(i) ((i)==sel?GF_MARCA:GF_NADA)
  if(s==5120){
    int nf=gf_fontes_ligadas(),mostra=nf>1?(nf>4?4:nf):0;
    gf_abrir(mostra?1:0,6+mostra,0,i18n("Mostrar"));
    for(int i=0;i<6;i++)gf(GD_OP_FILTRO[i].id,GD_OP_FILTRO[i].i,gd_ctx(GD_OP_FILTRO[i].t),NULL,NULL,M(GD_OP_FILTRO[i].id));
    if(mostra){   /* tres a vista: a janela anda com o foco e deixa a proxima aparecendo */
      static int topo;int foco=-1;
      gf_grupo(i18n("Ver só uma fonte"));
      for(int i=0,n=0;guia_fonte_saude(i,&f);i++)if(guia_fonte_ligada(i)){if(focus==GD_OP_FONTE_ID+i)foco=n;n++;}
      topo=foco>=0?gd_topo(topo,foco,mostra,nf,1):0;
      if(topo>nf-mostra)topo=nf-mostra;
      for(int i=0,n=-topo;n<mostra&&guia_fonte_saude(i,&f);i++){
        if(!guia_fonte_ligada(i))continue;
        if(n<0){n++;continue;}
        snprintf(a,sizeof a,i18n(f.canais==1?"%s canal":"%s canais"),gd_int(f.canais));
        gf(GD_OP_FONTE_ID+i,"aj_radio-tower",f.nome,a,NULL,M(GD_OP_FONTE_ID+i));n++;
      }
    }
  }else if(s==5121){
    gf_abrir(0,3,0,i18n("Prévia"));
    gf(5125,"aj_scan",i18n("Ao destacar"),i18n("Começa assim que o foco para no canal"),NULL,M(5125));
    gf(5126,"aj_mouse-pointer-click",i18n("Ao selecionar"),i18n("Começa quando você aperta OK"),NULL,M(5126));
    gf(5127,"aj_video-off",i18n("Desligada"),i18n("Mostra só a imagem do programa"),NULL,M(5127));
  }else if(s==5110){
    gf_abrir(0,2,0,i18n("Altura do guia"));
    gf(5128,"aj_panel-bottom",i18n("Baixa"),i18n("Deixa o programa em destaque"),NULL,M(5128));
    gf(5129,"aj_layers",i18n("Alta"),i18n("Mostra mais canais de uma vez"),NULL,M(5129));
  }else{
    gf_abrir(0,2,0,i18n("Ordem dos canais"));
    gf(5130,"aj_layout-list",i18n("Por categoria"),i18n("Junta as categorias iguais de todas as fontes"),NULL,M(5130));
    gf(5131,"aj_server",i18n("Por fonte"),i18n("Uma lista de cada vez, na ordem do provedor"),NULL,M(5131));
  }
#undef M
  gf_fechar();
}
static void gd_op_ultima(char *d,size_t n){
  long min=-1;GuiaFonteSaude f;
  for(int i=0;guia_fonte_saude(i,&f);i++)if(guia_fonte_ligada(i)&&f.atualizada){long m=(long)((time(NULL)-(time_t)f.atualizada)/60);if(min<0||m<min)min=m;}
  if(gd_op_atualiza&&SDL_GetTicks()-gd_op_atualiza<6000)snprintf(d,n,"%s",i18n("Atualizando os canais"));
  else if(min<0)d[0]=0;
  else if(min<1)snprintf(d,n,"%s",i18n("Atualizado agora"));
  else snprintf(d,n,i18n(min<60?"Última vez há %ld min":"Última vez há %ld h"),min<60?min:min/60);
}
static void gd_opcoes_folha(void){
  char sub[160],val[80]="";GuiaFonteSaude f;int m=gd_op_mostra();
  if(gd_op_sub){gd_op_escolha();return;}
  if(m>=GD_OP_FONTE_ID&&guia_fonte_saude(m-GD_OP_FONTE_ID,&f))snprintf(val,sizeof val,"%s",f.nome);
  else if(!m)snprintf(val,sizeof val,"%s",gv_grupo);
  else for(int i=0;i<6;i++)if(GD_OP_FILTRO[i].id==m)snprintf(val,sizeof val,"%s",gd_ctx(GD_OP_FILTRO[i].t));
  gf_abrir(3,10,0,i18n("Opções do Guia"));
  gf_grupo(i18n("No Guia"));
  gf(5120,"aj_list-filter",i18n("Mostrar"),NULL,val,GF_SETA);
  gf(5121,"aj_tv",i18n("Prévia"),NULL,i18n(!guia_preview_ligado()?"Desligada":ajustes_guia_previa_destacar()?"Ao destacar":"Ao selecionar"),GF_SETA);
  gf(5122,"aj_volume-x",i18n("Prévia sem som"),NULL,NULL,ajustes_guia_previa_sem_som()?GF_LIGA:GF_DESLIGA);
  gf(5110,"aj_layers",i18n("Altura do guia"),NULL,i18n(gd_doca_alta?"Alta":"Baixa"),GF_SETA);
  gf(5123,"aj_arrow-up-down",i18n("Ordem dos canais"),NULL,i18n(gd_op_ordem()?"Por fonte":"Por categoria"),GF_SETA);
  gf_grupo(i18n("Canais"));
  gf(5135,"aj_folder",i18n("Suas pastas"),NULL,NULL,GF_SETA);
  snprintf(sub,sizeof sub,i18n("%d agendadas · %d salvas"),dvr_listar_agendados(NULL,0),dvr_listar_gravacoes(NULL,0));
  gf(5132,"aj_circle-dot",i18n("Gravações"),sub,NULL,GF_SETA);
  gf(5133,"aj_smartphone",i18n("Editar no celular"),NULL,NULL,GF_SETA);
  gd_op_ultima(sub,sizeof sub);
  gf(5124,"aj_rotate-cw",i18n("Atualizar agora"),sub,NULL,GF_NADA);
  gf_grupo(i18n("Configurar"));
  gf(5134,"aj_settings-2",i18n("Todos os ajustes da TV ao vivo"),i18n("Fontes, proteção, esportes e diagnóstico"),NULL,GF_SETA);
  gf_fechar();
}

/* --- G-14 e G-24 · Opcoes do canal ------------------------------------------- */
static const char *gf_tier_nome(int t){return t==EPG_TIER_PROVEDOR?"Provedor":t==EPG_TIER_PUBLICO?"EPG público":t==EPG_TIER_MANUAL?"Manual":"Sem grade";}
/* J-25: o mesmo canal, vindo de outra fonte ou em outra versao. */
#define GD_CF_ID 5170
#define GD_CF_MAX 8
static GuiaOutra gd_cf[GD_CF_MAX];static int gd_ncf;
static void gd_canal_fontes(const GVCh *c,const char *nd){
  char t[220],a[260];int fontes=0;
  gd_ncf=guia_canal_outras(c->id,gd_cf,GD_CF_MAX);
  for(int i=1;i<gd_ncf;i++)fontes|=gd_cf[i].f!=gd_cf[0].f;
  gf_abrir(1,gd_ncf?gd_ncf:1,0,i18n("Trocar a fonte"));
  snprintf(t,sizeof t,i18n(fontes?"%s em outras fontes":"%s nesta fonte"),nd);gf_grupo(t);
  for(int i=0;i<gd_ncf;i++){
    const GuiaOutra *o=&gd_cf[i];const char *q=o->altura>=2160?"4K":o->altura>=1080?"Full HD":o->altura>=720?"HD":o->altura>0?"SD":"";
    /* Com mais de uma fonte, a fonte e o nome da linha; numa so, a versao. */
    snprintf(a,sizeof a,"%s%s%s",fontes?o->nome:o->fonte,q[0]?" · ":"",q);
    gf(GD_CF_ID+i,i&&o->f!=gd_cf[0].f?"aj_link":"aj_server",fontes?o->fonte:o->nome,a,NULL,o->uso?GF_MARCA:GF_NADA);
  }
  gf_fechar();
}
/* Sem PIN no perfil, bloquear um canal o deixaria sem saida. */
static int gd_perfil_pin(void){return perfis_acao(perfis_indice_sugerido())==PERFIL_ACAO_PIN;}
static void gd_canal_folha(void){
  GVCh *c=gv_canal_focado_ou_primeiro();
  char disp[160],sub[200],rot[220],fn[80],hi[16];
  const char *nd=c?gv_nome_disp(c,disp,sizeof disp):"";
  if(gd_canal_sub&&c){gd_canal_fontes(c,nd);return;}
  gf_abrir(2,9,0,nd);
  if(!c){gf_fechar();return;}
  int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  snprintf(sub,sizeof sub,i18n("Canal %d"),c->num);gf_grupo(sub);
  gf(1920,"aj_star",i18n(c->fav?"Remover dos favoritos":"Adicionar aos favoritos"),NULL,NULL,GF_NADA);
  gf(1927,"aj_shuffle",i18n("Trocar a fonte"),NULL,guia_canal_fonte_em_uso(c->id),GF_SETA);
  gf(1928,"aj_lock",i18n("Pedir PIN neste canal"),pr_tem(1,c->id)?i18n("Pede o PIN para desligar"):gd_perfil_pin()?NULL:i18n("Crie um PIN para este perfil primeiro"),NULL,pr_tem(1,c->id)?GF_LIGA:GF_DESLIGA);
  gf(1925,"aj_folders",i18n("Adicionar a uma pasta"),NULL,NULL,GF_SETA);
  gf(1921,"aj_pencil",i18n("Mudar nome"),NULL,NULL,GF_SETA);
  gf(1924,"aj_image",i18n("Buscar logo"),NULL,NULL,GF_SETA);
  snprintf(sub,sizeof sub,i18n("Em uso: %s"),i18n(gf_tier_nome(tier)));
  gf(1923,"aj_calendar",i18n("Vincular à programação"),sub,NULL,GF_SETA);
  gf_grupo(i18n("Programa"));
  time_t now=time(NULL);EpgProg *g=gv_prog(c),*p=g,nx;
  if(!p||p->ini<=now)p=guia_programa_proximo(c->id,now,0,&nx)&&nx.ini>now?&nx:NULL;
  if(p){gd_hora(p->ini,hi,sizeof hi);snprintf(rot,sizeof rot,i18n("Lembrar de %s"),p->titulo);snprintf(sub,sizeof sub,i18n("Às %s"),hi);}
  else{snprintf(rot,sizeof rot,"%s",i18n("Lembrar"));snprintf(sub,sizeof sub,"%s",i18n("Sem programação para lembrar"));}
  gf(1926,"aj_bell",rot,sub,NULL,p&&guia_lembrete_achar(c->id,p->ini,p->titulo)>=0?GF_MARCA:GF_NADA);
  int ok=dvr_suportado(NULL,0),grav=ok&&g&&dvr_agendado(c->id,g->ini);
  if(g){gd_hora(g->fim,hi,sizeof hi);snprintf(rot,sizeof rot,i18n(grav?"Cancelar a gravação de %s":"Gravar %s"),g->titulo);snprintf(sub,sizeof sub,i18n("Até %s"),hi);}
  else{gd_hora(now+3600,hi,sizeof hi);snprintf(rot,sizeof rot,"%s",i18n("Gravar por 1 hora"));snprintf(sub,sizeof sub,i18n("Agora, até %s"),hi);}
  if(!ok)snprintf(sub,sizeof sub,"%s",i18n("Indisponível nesta TV"));
  gf(1916,"aj_circle-dot",rot,sub,NULL,grav?GF_MARCA:GF_NADA);
  gf_fechar();
}

/* --- G-05 e G-23 · Vincular ao EPG ------------------------------------------- */
static int gd_epg_pct[3];
static void gd_vincular_folha(void){
  GVCh *c=gv_canal_focado_ou_primeiro();
  char disp[160],limpo[160],fn[80],buf[260],hi[16];
  if(c){guia_nome_limpo(c->nome,limpo,sizeof limpo);
    gv_epg_nsug=epg_sugerir_pct(limpo[0]?limpo:c->nome,gv_epg_sug,gd_epg_pct,3);
    if(!gv_epg_nsug)gv_epg_nsug=epg_sugerir_pct(c->nome,gv_epg_sug,gd_epg_pct,3);}
  gf_abrir(3,3+(gv_epg_nsug?gv_epg_nsug:1),0,i18n("Vincular à programação"));
  if(!c){gf_fechar();return;}
  const char *nd=gv_nome_disp(c,disp,sizeof disp);
  int tier=guia_canal_epg_tier(c->id,fn,sizeof fn);
  gf_grupo(i18n("Em uso"));
  {EpgProg pa;const char *t=i18n(gf_tier_nome(tier));
   if(guia_programa_agora(c->id,time(NULL),&pa)&&pa.titulo){gd_hora(pa.ini,hi,sizeof hi);snprintf(buf,sizeof buf,"%s · %s %s",fn[0]?fn:t,hi,pa.titulo);}
   else snprintf(buf,sizeof buf,"%s",i18n("Nenhuma grade tem este canal"));
   int sem=tier!=EPG_TIER_PROVEDOR&&tier!=EPG_TIER_PUBLICO&&tier!=EPG_TIER_MANUAL;
   gf(0,sem?"aj_calendar-x":"aj_radio-tower",sem?i18n("Sem programação"):t,buf,NULL,GF_MARCA);}
  snprintf(buf,sizeof buf,i18n("Sugestões para %s"),nd);gf_grupo(buf);
  for(int i=0;i<gv_epg_nsug&&i<3;i++){
    int ep=gv_epg_sug[i];const char *ef=epg_canal_fonte(ep);int prov=ef&&ef[0];
    char rot[200];snprintf(rot,sizeof rot,"%s (%s)",epg_canal_nome(ep)[0]?epg_canal_nome(ep):epg_canal_id(ep),prov?i18n("Provedor"):gd_ctx("Público (guia)"));
    snprintf(buf,sizeof buf,i18n("%s · %d%% de semelhança"),prov?ef:i18n("Open EPG"),gd_epg_pct[i]);
    gf(5141+i,prov?"aj_radio-tower":"aj_globe",rot,buf,NULL,GF_NADA);
  }
  if(!gv_epg_nsug)gf(5140,"aj_search",i18n("Buscar na programação"),i18n("Nenhum nome parecido encontrado"),NULL,GF_SETA);
  gf_grupo(i18n("Outras opções"));
  gf(5144,"aj_rotate-ccw",i18n("Voltar ao automático"),i18n("Usa a grade do provedor"),NULL,GF_NADA);
  gf(5145,"aj_eye-off",i18n("Deixar sem programação"),i18n("O canal continua na grade, sem horários"),NULL,GF_NADA);
  gf_fechar();
}

/* --- G-15 · Saude do EPG ----------------------------------------------------- */
static void gd_saude_folha(void){
  gd_saude_montar();
  int ini=gd_saude_pag*GD_SAUDE_PAG,vis=gd_saude_total-ini;if(vis>GD_SAUDE_PAG)vis=GD_SAUDE_PAG;if(vis<1)vis=1;
  int pag=gd_saude_total>GD_SAUDE_PAG;
  const char *nota=i18n("Se a atualização falhar, os horários atuais continuam.");
  gf_abrir(2,vis+1,gf_nota_h(nota)+(pag?72:0),i18n("Saúde do EPG"));
  gf_grupo(i18n("OK atualiza a fonte"));
  for(int k=0;k<vis&&ini+k<gd_saude_total;k++){
    const GdSaudeItem *it=&gd_saude_itens[ini+k];
    gf(1970+k,it->tipo==0?"aj_radio-tower":it->tipo==1?"aj_globe":"aj_link",it->tit,it->sub,i18n("Atualizar"),GF_SETA);
  }
  if(pag){float x=GF_X;
    if(gd_saude_pag>0)x+=gf_pilula(1976,"aj_arrow-left",i18n("Anterior"),x,gf_y+4);
    if(ini+vis<gd_saude_total)gf_pilula(1977,"aj_chevron-right",i18n("Próximo"),x,gf_y+4);
    gf_y+=72;}
  gf_grupo(i18n("Completar"));
  gf(1975,"aj_plus",i18n("Adicionar guia XMLTV"),NULL,NULL,GF_SETA);
  gf_nota(nota);
  gf_fechar();
}

/* --- G-08 · Buscar ----------------------------------------------------------- */
static void gd_busca_folha(void){
  gd_buscar();
  int n=gd_nachados,sem=!n&&query[0],sem_res=sem&&gd_busca_completa,grupos=(gd_nach_canais>0)+(n>gd_nach_canais);
  gd_texto_inter=1;
  gd_folha_corpo_w(640,(int)(gf_alto(grupos,1+n,72+(sem?72:0))+.5f),i18n("Buscar"));
  float x=GF_X,w=GF_W;
  GfxRect campo={x,120,w,64};
  float f=gv_ff(5150),v=gv_ff_tinta(f);
  if(f<1)gd_cor(campo,16,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
  gd_papel_foco(campo,16,f);
  gd_cor((GfxRect){x+12,130,44,44},13,ajustes_vidro()?NV_C_GLASS_SEG:NV_C_SOLID_SEG,1-v);
  gd_cor((GfxRect){x+12,130,44,44},13,NV_C_HOME21_C_0B0D10,v);
  gd_icone("aj_search",x+22.5f,140.5f,23,NV_C_GLASS_FG);
  unsigned ink=gd_mistura(NV_C_GLASS_FG,NV_C_HOME21_C_0B0D10,v),ph=gd_mistura(NV_C_GLASS_FG_66,NV_C_HOME21_C_393D47,v);
  float tw=gd_tx(GD_PAPEL(22,600),query[0]?query:gd_ctx("Canais e programas (guia)"),query[0]?ink:ph,x+72,138.5f,w-100);
  if(f>.5f&&query[0]){float pisca=gv_reduzir_movimento()?1:.55f+.45f*sinf(SDL_GetTicks()/180.0f);gd_cor((GfxRect){x+72+tw+3,138,2,28},0,ink,pisca);}
  gd_alvo(5150,campo.x,campo.y,campo.w,campo.h);
  gf_y=192;
  if(gd_nach_canais)gf_grupo(i18n("Canais"));
  for(int i=0;i<n;i++){
    GdAchado *a=&gd_achados[i];
    if(i==gd_nach_canais)gf_grupo(i18n("Programas"));
    gf(5151+i,a->tipo==SPOT_TV_CANAL?"aj_tv":a->ini<=time(NULL)?"aj_radio":"aj_calendar",a->nome,a->sub,NULL,GF_NADA);
  }
  if(sem){
    gd_tx(GD_PAPEL(22,500),i18n(sem_res?"Nada encontrado":"Carregando…"),NV_C_GLASS_FG_66,x,gf_y+14,w-200);
    if(sem_res){float lw=gd_pilula_w("aj_x",i18n("Limpar busca"),56);gf_pilula(5158,"aj_x",i18n("Limpar busca"),x+w-lw+16,gf_y);}
    gf_y+=72;
  }
  x+=gf_pilula(5156,"aj_mic",i18n("Falar"),x,gf_y+8);
  gf_pilula(5157,"aj_smartphone",i18n("Usar o celular"),x,gf_y+8);
  gf_fechar();
}

/* --- P-01 e P-02 · PIN do perfil --------------------------------------------- */
static void gf_horas(char *d,size_t n){if(lease_seconds==3600)snprintf(d,n,"%s",i18n("1 hora"));else snprintf(d,n,i18n("%d horas"),lease_seconds/3600);}
static void gd_pin_folha(void){
  gd_texto_inter=1;
  gd_folha_corpo_w(640,716,i18n("PIN do perfil"));
  float x=GF_X,w=GF_W;
  int reg_ant=gv_reg;gv_reg=!sem_foco;
  gd_tx(GD_PAPEL(28,700),i18n("Digite o PIN do perfil"),NV_C_TEXT_PRIMARY,x,120,w);
  if(message[0])gd_tx(GD_PAPEL(21,400),message,NV_C_PRESSURE_CRIT,x,160,w);
  else gd_tx(GD_PAPEL(21,400),i18n("É o mesmo PIN que abre o perfil."),NV_C_GLASS_FG_88,x,160,w);
  size_t plen=strlen(pin_value);
  for(int i=0;i<4;i++){
    GfxRect s={x+108+96.0f*i,205,80,72};
    gd_cor(s,16,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
    if((size_t)i==plen&&!sem_foco)gfx_anel(s,16/s.h,2,1,1,1,1);
    if((size_t)i<plen)gd_cor((GfxRect){s.x+33,s.y+29,14,14},7,NV_C_TEXT_PRIMARY,1);
  }
  static const char *const keys[]={"1","2","3","4","5","6","7","8","9","Limpar","0","Apagar"};
  for(int i=0;i<12;i++){
    GfxRect r={x+198.0f*(i%3),297+68.0f*(i/3),188,58};
    float f=gv_ff(20+i),v=gv_ff_tinta(f);
    TxtEstilo e=i==9||i==11?GD_PAPEL(20,v>.5f?700:500):GD_PAPEL(26,v>.5f?700:500);
    const char *t=i18n(keys[i]);
    gd_cor(r,12,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1-f);
    gd_papel_foco(r,12,f);
    gd_tx(e,t,gd_mistura(NV_C_GLASS_FG,NV_C_HOME21_C_0B0D10,v),r.x+(r.w-gd_larg(e,t))*.5f,r.y+(r.h-gd_caixa(e))*.5f,r.w);
    gd_alvo(20+i,r.x,r.y,r.w,r.h);
  }
  char d[80];gf_horas(d,sizeof d);
  gf_linha(3,"aj_clock-3",i18n("Manter liberado"),NULL,d,GF_SETA,x,579,w);
  x+=gf_pilula(0,"aj_check",i18n("Confirmar"),x,663);
  gf_pilula(1,"aj_x",i18n("Cancelar"),x,663);
  gv_reg=reg_ant;
  gf_fechar();
}

/* --- A-01 a A-05 e O-24 · Ajustes do Guia ------------------------------------ */
static void gd_ajustes_folha(void){
  int sub=gv_aj_sub,sel=sub?gv_aj_selected(sub):0;char a[160];
#define M(i) ((i)==sel?GF_MARCA:GF_NADA)
  if(sub==1962){
    gf_abrir(0,3,0,i18n("Setas no canal"));
    gf(1963,"aj_layout-grid",i18n("Guia e controles"),i18n("Para baixo abre o guia, para cima mostra os controles"),NULL,M(1963));
    gf(1964,"aj_chevrons-up-down",i18n("Mudar de canal"),i18n("Para baixo vai ao próximo, para cima ao anterior"),NULL,M(1964));
    gf(1965,"aj_gamepad-2",i18n("Ver os atalhos"),i18n("Mostra o que cada tecla faz no canal"),NULL,GF_NADA);
    gf_fechar();return;
  }
  if(sub==1944){
    const char *n=i18n("Ao selecionar gasta menos internet.");
    gf_abrir(0,2,gf_nota_h(n),i18n("Quando iniciar"));
    gf(1943,"aj_scan",i18n("Ao destacar"),i18n("Começa assim que o foco para no canal"),NULL,M(1943));
    gf(1944,"aj_mouse-pointer-click",i18n("Ao selecionar"),i18n("Começa quando você aperta OK"),NULL,M(1944));
    gf_nota(n);gf_fechar();return;
  }
  if(sub==1947){
    const char *n=i18n("No modo automático, TVs com pouca memória mostram só as próximas 24 horas.");
    gf_abrir(0,3,gf_nota_h(n),i18n("Período"));
    gf(1946,"aj_calendar",i18n("1 dia"),i18n("Mais leve para TVs com pouca memória"),NULL,M(1946));
    gf(1947,"aj_calendar-days",i18n("3 dias"),NULL,NULL,M(1947));
    gf(1958,"aj_calendar-range",i18n("7 dias"),i18n("Pode demorar mais para carregar"),NULL,M(1958));
    gf_nota(n);gf_fechar();return;
  }
#undef M
  int com=0,tot=0,nf=0;long min=-1;GuiaFonteSaude f;
  for(int i=0;guia_fonte_saude(i,&f);i++){nf++;com+=f.comGuia;tot+=f.canais;
    if(f.atualizada){long m=(long)((time(NULL)-(time_t)f.atualizada)/60);if(min<0||m<min)min=m;}}
  /* A previa fica em Opcoes, a um OK do Guia; aqui, o que se escolhe uma vez. */
  gf_abrir(4,8,0,i18n("TV ao vivo"));
  gf_grupo(i18n("Grade e canal"));
  gf(1947,"aj_calendar-days",i18n("Período"),i18n("Menos dias usam menos memória"),i18n(ajustes_guia_dias()==7?"7 dias":ajustes_guia_dias()==3?"3 dias":"1 dia"),GF_SETA);
  gf(1948,"aj_palette",i18n("Interface de vidro"),NULL,NULL,ajustes_vidro()?GF_LIGA:GF_DESLIGA);
  gf(1962,"aj_chevrons-up-down",i18n("Setas no canal"),i18n("Para cima e para baixo enquanto você assiste"),i18n(canallista_setas_canal()?"Mudar de canal":"Guia e controles"),GF_SETA);
  gf_grupo(i18n("Fontes"));
  snprintf(a,sizeof a,i18n(nf==1?"%d fonte · %s canais":"%d fontes · %s canais"),nf,gd_int(tot));
  gf(1937,"aj_settings-2",i18n("Gerenciar fontes"),a,NULL,GF_SETA);
  if(min>=0)snprintf(a,sizeof a,i18n(min<60?"Horários atualizados há %ld min":"Horários atualizados há %ld h"),min<60?min:min/60);else a[0]=0;
  gf(1949,"aj_activity",i18n("Saúde do EPG"),a,i18n(tot&&com*2>=tot?"Saudável":"Parcial"),GF_SETA);
  gf_grupo(i18n("Proteção e suporte"));
  gf(1938,"aj_shield-check",i18n("Controle parental"),i18n("Pede o PIN do perfil"),NULL,GF_SETA);
  gf(1959,"aj_stethoscope",i18n("Diagnóstico da TV ao vivo"),NULL,NULL,GF_SETA);
  gf_grupo(i18n("Nos Ajustes do Nuvio"));
  gf(1966,"aj_settings-2",i18n("Contas, esportes e mais opções"),i18n("Abre a página da TV ao vivo. Voltar traz o Guia"),NULL,GF_SETA);
  gf_fechar();
}

/* --- S-20 · Recuperacao do guia ---------------------------------------------- */
static void gd_erros_folha(void){
  gf_abrir(2,5,0,i18n("Recuperação do guia"));
  gf_grupo(i18n("Fontes"));
  gf(1980,"aj_wifi-off",i18n("A lista não respondeu"),i18n("Os últimos canais ficam até ela voltar"),i18n("Tentar"),GF_SETA);
  gf(1981,"aj_list-video",i18n("Lista sem canais"),i18n("Confira o link com o provedor"),i18n("Editar"),GF_SETA);
  gf(1982,"aj_key-round",i18n("Acesso recusado"),i18n("A conta venceu ou mudou de senha"),i18n("Atualizar"),GF_SETA);
  gf_grupo(i18n("Canal em foco"));
  gf(1983,"aj_video-off",i18n("Vídeo não compatível"),i18n("Tente outra versão do canal"),i18n("Escolher"),GF_SETA);
  gf(1984,"aj_timer",i18n("Transmissão atrasada"),i18n("Volte para o que passa agora"),i18n("Ir ao vivo"),GF_SETA);
  gf_fechar();
}

/* --- VITRINE ----------------------------------------------------------------- *
 * Quadro de 1040 x 585 a esquerda da folha, com titulo e explicacao embaixo. Onde
 * o assunto e o canal, o video ao vivo encolhe para dentro do quadro. */
/* A vitrine fica presa a margem esquerda e ao topo reais; zero em 100%. */
#define GV_VX (ANC(96.0f)-96.0f)
#define GV_VY (ANC(150.0f)-150.0f)
#define GV_VIT ((GfxRect){96+GV_VX,150+GV_VY,1040,585})
static float gd_vit_k,gd_vit_v;
static int gd_vit_tem(const char *s){
  static const char *const t[]={"opcoes","ajustes","canal-opcoes","vincular-epg","epg-saude","busca-tv","erros","parental-pin","dvr-lista","dvr-gravar","dvr-regras","arquivo"};
  if(!layout_tv_ativo()||!gv_total_n)return 0;
  /* Gravacoes vazias ou sem suporte ficam sobre o Guia (D-02 e D-03). */
  if(!strcmp(s,"dvr-lista")&&(!dvr_suportado(NULL,0)||(!dvr_listar_agendados(NULL,0)&&!dvr_listar_gravacoes(NULL,0))))return 0;
  for(unsigned i=0;i<sizeof t/sizeof *t;i++)if(!strcmp(s,t[i]))return 1;
  return 0;
}
static int gd_vit_video(const char *s){
  if(!strcmp(s,"ajustes"))return gv_aj_sub!=1947;
  return !strcmp(s,"opcoes")||!strcmp(s,"canal-opcoes")||!strcmp(s,"busca-tv")||!strcmp(s,"erros");
}
/* O quadro do video entre a tela cheia (0) e a vitrine (1). */
static GfxRect gd_vit_quadro(void){
  float k=anim_suave(gd_vit_v);GfxRect q=GV_VIT;
#ifndef NV_DESKTOP_MPV
  k=gd_vit_v>=.5f;   /* plano de hardware: um passo so, sem redimensionar a cada quadro */
#endif
  return (GfxRect){q.x*k,q.y*k,anim_mistura(NV_TELA_W,q.w,k),anim_mistura(NV_TELA_H,q.h,k)};
}
static void gv_cartao(GfxRect q){
  gd_sombra(q,28,1);
  gd_cor(q,28,NV_C_HOME21_C_131417,1);
}
static void gv_anel(float x,float y,float d,float frac,const char *meio,const char *rot){
  GfxRect r={x,y,d,d};
  gfx_arco(r,d*.05f,0,1,1,1,1,.10f);
  if(frac>0)gfx_arco(r,d*.05f,0,fminf(frac,1),GFX_TOK_RGB(GD_PAPEL_COR),1);
  gd_tx(GD_HERO,meio,NV_C_TEXT_PRIMARY,x+(d-gd_larg(GD_HERO,meio))*.5f,y+d*.5f-48,d);
  gd_tx(GD_PAPEL(18,500),rot,NV_C_GLASS_FG_88,x+(d-gd_larg(GD_PAPEL(18,500),rot))*.5f,y+d*.5f+29,d);
}
static void gv_marca(const char *logo,const char *nome,float x,float y,float lado){
  guia_logo_placa(logo,nome,(GfxRect){x,y,lado,lado},lado*.5f,.66f,0,1);
}
static void gv_barra(float x,float y,float w,const char *nome,int v,int tot,int forte){
  TxtEstilo e=GD_PAPEL(18,forte?700:500);const char *t=gd_int(v);
  gd_tx(e,nome,NV_C_GLASS_FG,x,y,w-80);gd_tx(e,t,NV_C_GLASS_FG,x+w-gd_larg(e,t),y,80);
  gd_cor((GfxRect){x,y+30,w,8},4,NV_C_GLASS_SEG,1);
  if(v>0&&tot>0)gd_cor((GfxRect){x,y+30,fmaxf(8,w*fminf((float)v/tot,1)),8},4,GD_PAPEL_COR,1);
}
/* O canal de quem a vitrine fala: o resultado em foco na busca, ou o do Guia. */
typedef struct{const char *id,*nome,*logo;int num;}GvCanal;
static int gv_vit_canal(const char *s,GvCanal *o){
  static char nb[160];
  if(!strcmp(s,"busca-tv")&&gd_nachados){
    int i=focus>=5151&&focus<5151+gd_nachados?focus-5151:0;const char *id,*nome,*logo;
    for(int k=0;guia_canal_regra_campos(k,&id,NULL,NULL,NULL,NULL);k++)
      if(!strcmp(id,gd_achados[i].id)&&guia_canal_campos(k,&id,&nome,&logo,NULL,NULL)){
        *o=(GvCanal){id,guia_nome_tela(nome,nb,sizeof nb),logo,gv_num_de(k)};return 1;}
  }
  GVCh *c=gv_canal_focado_ou_primeiro();
  if(!c)return 0;
  *o=(GvCanal){c->id,gv_nome_disp(c,nb,sizeof nb),c->logo,c->num};
  return 1;
}
static void gv_sombra_base(GfxRect q){
  float p[2]={0,1};unsigned c[2]={0x00000000u,0x000000D9u};
  gfx_degrade((GfxRect){q.x,q.y+q.h*.38f,q.w,q.h*.62f},28,0,2,p,c);
}
/* Quadro do canal: capsula, programa no ar, andamento e o proximo. */
static void gv_vit_do_canal(const char *s){
  GfxRect q=GV_VIT;GvCanal c;EpgProg p,n;char h1[16],h2[16],t[220];
  int viva=guia_preview_no_ar()||gd_video_fixture;
  if(!gv_vit_canal(s,&c))return;
  if(!viva){gv_cartao(q);guia_logo_placa(c.logo,c.nome,q,28,.44f,2,1);}
  gv_sombra_base(q);
  {float nw=gd_larg(GD_PAPEL(22,600),c.nome),lw=c.logo&&c.logo[0]?68:0;
   gd_cor((GfxRect){128+GV_VX,182+GV_VY,nw+lw+32,64},32,NV_C_HOME21_C_0B0D10,.92f);
   if(lw>0)guia_logo_placa(c.logo,c.nome,(GfxRect){134+GV_VX,188+GV_VY,72,52},26,.72f,0,1);
   gd_tx(GD_PAPEL(22,600),c.nome,NV_C_TEXT_PRIMARY,144+GV_VX+lw,201+GV_VY,nw+8);}
  time_t now=time(NULL);
  int tem=guia_programa_agora(c.id,now,&p)&&p.titulo;
  gd_tx(GD_PAPEL(40,700),tem?p.titulo:i18n("Sem programação"),NV_C_TEXT_PRIMARY,128+GV_VX,542+GV_VY,940);
  if(!tem)return;
  gd_hora(p.ini,h1,sizeof h1);gd_hora(p.fim,h2,sizeof h2);
  float x=128+GV_VX+gd_tx(GD_PAPEL(18,600),h1,NV_C_TEXT_PRIMARY,128+GV_VX,604+GV_VY,120)+12;
  gd_cor((GfxRect){x,613+GV_VY,420,5},2.5f,NV_C_GLASS_SEG_ON,1);
  if(p.fim>p.ini)gd_cor((GfxRect){x,613+GV_VY,420*anim_clamp((float)(now-p.ini)/(float)(p.fim-p.ini),0,1),5},2.5f,NV_C_TEXT_PRIMARY,1);
  gd_tx(GD_PAPEL(18,600),h2,NV_C_TEXT_PRIMARY,x+432,604+GV_VY,120);
  if(guia_programa_proximo(c.id,now,0,&n)&&n.titulo){gd_hora(n.ini,h1,sizeof h1);
    snprintf(t,sizeof t,i18n("A seguir às %s · %s"),h1,n.titulo);gd_tx(GD_PAPEL(20,500),t,NV_C_GLASS_FG_88,128+GV_VX,640+GV_VY,940);}
}
/* Mini Guia: a grade de verdade, em quatro canais, sobre o video. */
/* Texto de uma celula da miniatura (54 px de altura): em duas linhas quando nao
 * cabe numa, em vez de «Flamengo ×…». */
static void gv_mini_tx(TxtEstilo e,const char *s,unsigned cor,float x,float y,float w){
  size_t q=gd_quebra(e,s,w);
  if(!q){gd_tx(e,s,cor,x,y+16,w);return;}
  char l[256];snprintf(l,sizeof l,"%.*s",(int)q,s);gd_tx(e,l,cor,x,y+6,w);
  s+=q;while(*s==' ')s++;gd_tx(e,s,cor,x,y+28,w);
}
static void gv_vit_mini(void){
  GfxRect q=GV_VIT;GVCh *c=gd_canal_heroi();EpgProg p;time_t now=time(NULL);
  int viva=guia_preview_no_ar()||gd_video_fixture;
  if(!viva)gv_cartao(q);
  gv_sombra_base(q);
  /* Sem video, o alto do cartao diz de que canal e o programa. */
  if(c&&!viva){char nb[160];
    /* Sem logo, o disco das iniciais precisa ser mais claro que o cartao. */
    guia_logo_base=NV_C_HOME21_C_292B33;gv_marca(c->logo,c->nome,128+GV_VX,222+GV_VY,64);guia_logo_base=0;
    gd_tx(GD_PAPEL(22,600),gv_nome_disp(c,nb,sizeof nb),NV_C_GLASS_FG_88,208+GV_VX,240+GV_VY,880);}
  if(c&&guia_programa_agora(c->id,now,&p)&&p.titulo){
    gd_tx(GD_PAPEL(34,700),p.titulo,NV_C_TEXT_PRIMARY,128+GV_VX,326+GV_VY,900);
    gd_cor((GfxRect){128+GV_VX,380+GV_VY,180,4},2,NV_C_GLASS_SEG_ON,1);
    if(p.fim>p.ini)gd_cor((GfxRect){128+GV_VX,380+GV_VY,180*anim_clamp((float)(now-p.ini)/(float)(p.fim-p.ini),0,1),4},2,NV_C_TEXT_PRIMARY,1);
  }
  {float gp[2]={0,1};unsigned gc[2]={ajustes_vidro()?NV_C_DOCK_CAMPO_2:NV_C_SOLID_SEG,ajustes_vidro()?NV_C_DOCK_NOTA:NV_C_SOLID_SEG};
   gfx_degrade((GfxRect){122+GV_VX,428+GV_VY,988,280},22,0,2,gp,gc);}
  if(!strcmp(screen,"opcoes")&&gd_op_sub==5121&&focus>=5125&&focus<=5127){   /* J-22 */
    const char *t=i18n(focus==5125?"Troca com o foco":focus==5126?"Troca com OK":"Só a imagem");
    float w=gd_larg(GD_PAPEL(18,600),t);
    gd_cor((GfxRect){1112+GV_VX-w-36,174+GV_VY,w+36,44},22,NV_C_HOME21_C_0B0D10,.92f);
    gd_tx(GD_PAPEL(18,600),t,NV_C_TEXT_PRIMARY,1112+GV_VX-w-18,186+GV_VY,w+8);
  }
  int i0=gv_lin-gv_off;if(i0>gv_n-4)i0=gv_n-4;if(i0<0)i0=0;
  static const float cx[3]={298,604,852},cw[3]={298,240,240};
  for(int r=0;r<4&&i0+r<gv_n;r++){
    GVCh *g=&gv_ch[i0+r];char nb[160];EpgProg ps[3];float y=448+GV_VY+62.0f*r;
    int n=guia_programas(g->id,now,ps,3),foco=i0+r==gv_lin-gv_off;
    gv_mini_tx(GD_PAPEL(17,600),gv_nome_disp(g,nb,sizeof nb),NV_C_GLASS_FG,154+GV_VX,y,136);
    for(int k=0;k<3;k++){
      int f=foco&&!k;GfxRect b={cx[k]+GV_VX,y,cw[k],54};
      gd_cor(b,10,f?GD_PAPEL_COR:NV_C_GLASS_SEG,1);
      if(k<n||!k)gv_mini_tx(GD_PAPEL(17,f?600:500),k<n&&ps[k].titulo?ps[k].titulo:i18n("Sem programação"),f?NV_C_HOME21_C_0B0D10:NV_C_GLASS_FG,b.x+14,y,b.w-26);
    }
  }
}
/* Cobertura do guia (G-15): de onde vem os horarios e a parte com horarios. */
static void gv_vit_cobertura(char *tit,size_t nt,char *exp,size_t ne){
  int com=0,tot=0,pv=0,pu=0,ma=0;gd_epg_resumo(&com,&tot,&pv,&pu,&ma);
  int tem=pv+pu+ma,sem=tot>tem?tot-tem:0,pct=tot?(int)((long)tem*100/tot):0;char s[16];
  gv_cartao(GV_VIT);
  int n=gv_n<6?gv_n:6;
  for(int i=0;i<n;i++){char nb[160];gv_marca(gv_ch[i].logo,gv_nome_disp(&gv_ch[i],nb,sizeof nb),136+GV_VX+66.0f*i,190+GV_VY,76);}
  if(tot>n){char m[24];snprintf(m,sizeof m,"+%s",gd_int(tot-n));float x=136+GV_VX+66.0f*n;
    gd_cor((GfxRect){x,190+GV_VY,76,76},38,NV_C_HOME21_C_292B33,1);
    gd_tx(GD_PAPEL(17,600),m,NV_C_TEXT_PRIMARY,x+(76-gd_larg(GD_PAPEL(17,600),m))*.5f,218+GV_VY,76);}
  gv_barra(136+GV_VX,322+GV_VY,520,i18n("Provedor"),pv,tot,1);
  gv_barra(136+GV_VX,396+GV_VY,520,gd_ctx("Público (guia)"),pu,tot,0);
  gv_barra(136+GV_VX,470+GV_VY,520,i18n("Vinculados por você"),ma,tot,0);
  gv_barra(136+GV_VX,544+GV_VY,520,i18n("Sem horários"),sem,tot,0);
  snprintf(s,sizeof s,"%d%%",pct);
  gv_anel(752+GV_VX,322+GV_VY,320,pct/100.0f,s,i18n("com horários"));
  snprintf(tit,nt,i18n("%d%% dos canais têm horários"),pct);
  if(sem)snprintf(exp,ne,i18n("%s canais seguem sem programação. Uma fonte XMLTV pode completar."),gd_int(sem));
  else snprintf(exp,ne,"%s",i18n("Todos os canais têm programação."));
}
/* O que a sugestao em foco traria para o canal (G-05), ou horarios vazios (G-23). */
static void gv_vit_vinculo(char *tit,size_t nt,char *exp,size_t ne){
  GvCanal c;gv_cartao(GV_VIT);
  if(!gv_vit_canal("",&c))return;
  int i=focus>=5141&&focus<5141+gv_epg_nsug?focus-5141:-1,ep=i>=0?gv_epg_sug[i]:-1;
  EpgProg ps[3];int n=0;time_t now=time(NULL);
  if(ep>=0){const EpgProg *l;int m=epg_faixa(ep,now,now+24*3600,ps,3);(void)l;n=m;}
  else if(focus!=5145)n=guia_programas(c.id,now,ps,3);
  gv_marca(c.logo,c.nome,136+GV_VX,190+GV_VY,76);
  const char *f=ep>=0?(epg_canal_fonte(ep)&&epg_canal_fonte(ep)[0]?epg_canal_fonte(ep):i18n("Open EPG")):c.nome;
  gd_tx(GD_PAPEL(24,600),f,NV_C_TEXT_PRIMARY,232+GV_VX,214+GV_VY,700);
  float w=ep>=0?540:960;
  for(int k=0;k<3;k++){
    GfxRect r={136+GV_VX,322+GV_VY+104.0f*k,w,92};int foco=k==0&&n>0;char h[16]="--:--";
    if(k<n)gd_hora(ps[k].ini,h,sizeof h);
    gd_cor(r,16,foco?GD_PAPEL_COR:NV_C_GLASS_KEY,1);
    float hw=gd_tx(GD_PAPEL(22,600),h,foco?NV_C_HOME21_C_393D47:NV_C_GLASS_FG_66,160+GV_VX,r.y+33,90);
    gd_tx(GD_PAPEL(24,600),k<n&&ps[k].titulo?ps[k].titulo:i18n("Sem horário"),foco?NV_C_HOME21_C_0B0D10:k<n?NV_C_GLASS_FG:NV_C_GLASS_FG_66,160+GV_VX+hw+24,r.y+32,w-hw-64);
  }
  if(ep>=0){char s[16];snprintf(s,sizeof s,"%d%%",gd_epg_pct[i]);gv_anel(752+GV_VX,322+GV_VY,320,gd_epg_pct[i]/100.0f,s,i18n("de semelhança"));
    snprintf(tit,nt,"%s",epg_canal_nome(ep)[0]?epg_canal_nome(ep):epg_canal_id(ep));
    snprintf(exp,ne,"%s",i18n(gd_epg_pct[i]>=90?"Tudo indica que é o mesmo canal.":"Pode ser o mesmo canal. Confira se os programas batem."));
  }else{snprintf(tit,nt,"%s",c.nome);
    snprintf(exp,ne,"%s",i18n(!gv_epg_nsug?"Nenhuma grade tem um nome parecido. Busque pelo nome que aparece na programação.":
      focus==5145?"O canal continua na lista, sem programas.":"A programação volta a ser escolhida pelo Guia."));}
}
/* Periodo (A-03): os dias carregados ficam cheios, os outros apagados. */
static void gv_vit_periodo(char *tit,size_t nt,char *exp,size_t ne){
  static const char *const sem[]={"Dom","Seg","Ter","Qua","Qui","Sex","Sáb"};
  static const unsigned char alt[7][5]={{40,62,50,76,44},{70,44,58,40,60},{50,80,42,56,44},{64,40,72,48,48},{44,56,44,84,44},{76,48,56,40,52},{48,66,44,60,54}};
  int dias=focus==1946?1:focus==1958?7:focus==1947?3:ajustes_guia_dias();
  gv_cartao(GV_VIT);
  for(int d=0;d<7;d++){
    float x=128+GV_VX+141.0f*d,y=253+GV_VY;int on=d<dias;time_t t=time(NULL)+d*86400;struct tm m;char dt[12];localtime_r(&t,&m);
    strftime(dt,sizeof dt,"%d/%m",&m);
    if(on)gd_cor((GfxRect){x,184+GV_VY,130,420},16,NV_C_GLASS_KEY,1);
    gd_tx(GD_PAPEL(20,700),i18n(d?sem[m.tm_wday]:"Hoje"),on?NV_C_TEXT_PRIMARY:NV_C_GLASS_FG_45,x+10,198+GV_VY,112);
    gd_tx(GD_PAPEL(16,500),dt,on?NV_C_GLASS_FG_88:NV_C_GLASS_FG_45,x+10,228+GV_VY,112);
    for(int k=0;k<5;k++){gd_cor((GfxRect){x+10,y,110,alt[d][k]},7,NV_C_GLASS_FG,on?.22f:.07f);y+=alt[d][k]+6;}
  }
  gd_tx(GD_PAPEL(18,500),i18n("Memória usada pelo guia"),NV_C_GLASS_FG_88,128+GV_VX,638+GV_VY,230);
  gd_cor((GfxRect){363+GV_VX,645+GV_VY,668,8},4,NV_C_GLASS_SEG,1);
  gd_cor((GfxRect){363+GV_VX,645+GV_VY,668*(dias==1?.2f:dias==3?.45f:.9f),8},4,NV_C_TEXT_PRIMARY,1);
  gd_tx(GD_PAPEL(18,700),i18n(dias==1?"Baixa":dias==3?"Média":"Alta"),NV_C_TEXT_PRIMARY,1049+GV_VX,638+GV_VY,70);
  if(dias>1)snprintf(tit,nt,i18n("Hoje e mais %d dias"),dias-1);else snprintf(tit,nt,"%s",i18n("Só hoje"));
  snprintf(exp,ne,"%s",i18n(dias==1?"O mais leve. Boa escolha para TVs com pouca memória.":dias==3?"Planeje os próximos dias sem pesar na TV.":"A semana inteira. O guia demora mais para carregar."));
}
static void gv_vit_pin(char *tit,size_t nt,char *exp,size_t ne){
  gv_cartao(GV_VIT);
  gd_cor((GfxRect){528+GV_VX,354+GV_VY,176,176},88,NV_C_GLASS_SEG,1);
  gd_icone("aj_lock",580+GV_VX,406+GV_VY,72,NV_C_TEXT_PRIMARY);
  snprintf(tit,nt,"%s",i18n("Conteúdo protegido"));
  snprintf(exp,ne,"%s",i18n("Imagem, som e detalhes ficam ocultos até você liberar."));
}
/* Titulo e explicacao de cada linha das folhas com o mini Guia. */
static void gv_vit_texto(const char *s,char *tit,size_t nt,char *exp,size_t ne){
  static const struct{int id;const char *t,*e;}T[]={
    {5100,"Ao vivo","O Guia mostra só o que está passando agora."},
    {5101,"Favoritos","Só os canais que você marcou."},
    {5102,"Rever (guia)","Programas que já passaram e ainda dá para assistir."},
    {5103,"Recentes","Os últimos canais que você abriu."},
    {5104,"Esportes","Só os canais de esporte da sua lista."},
    {5105,"Filmes","Só os canais de filme da sua lista."},
    {5110,"Altura do guia","Baixa mostra o programa em destaque. Alta mostra mais canais."},
    {5120,"Mostrar","Ao vivo, uma categoria, uma fonte ou programas para rever."},
    {5122,"Prévia sem som","O canal só faz som depois que você abre."},
    {5123,"Ordem dos canais","Por categoria ou uma fonte de cada vez."},
    {5124,"Atualizar agora","Busca de novo os canais e os horários de todas as fontes."},
    {5125,"Ao destacar","O vídeo troca assim que o foco para no canal."},
    {5126,"Ao selecionar","O vídeo só troca com OK. Gasta menos internet."},
    {5127,"Desligada","O Guia mostra a imagem do programa, sem vídeo."},
    {5128,"Baixa","O programa em destaque aparece grande, com o vídeo atrás."},
    {5129,"Alta","Mais canais de uma vez, para procurar rápido."},
    {5130,"Por categoria","Notícias com notícias, filmes com filmes, de todas as fontes."},
    {5131,"Por fonte","Primeiro todos os canais de uma fonte, depois os da próxima."},
    {1966,"Contas, esportes e mais opções","Tudo o que se escolhe uma vez, na página de Ajustes."},
    {5132,"Gravações","O que está agendado e o que já foi salvo."},
    {5133,"Editar no celular","Aponte a câmera e organize a lista por lá."},
    {5134,"Todos os ajustes da TV ao vivo","Fontes, proteção, esportes e diagnóstico em um lugar só."},
    {5135,"Suas pastas","Junte categorias de várias fontes. Os canais ficam nas originais."},
    {1940,"Prévia ao vivo","O canal em foco aparece atrás do Guia enquanto você escolhe."},
    {1943,"Ao destacar","O vídeo troca assim que o foco para no canal."},
    {1945,"Prévia sem som","O canal só faz som depois que você abre."},
    {1937,"Gerenciar fontes","Ligue, atualize ou remova as listas desta TV."},
    {1949,"Saúde do EPG","Veja de onde vêm os horários e o que falta."},
    {1938,"Controle parental","Escolha o que pede o PIN neste perfil."},
    {1959,"Diagnóstico da TV ao vivo","Testa a conexão e os canais da sua lista."},
    {1963,"Guia e controles","Para baixo abre o guia rápido. Segurar troca de canal."},
    {1964,"Mudar de canal","As setas trocam de canal na hora. O Guia fica em Voltar."},
    {1965,"Ver os atalhos","O desenho do controle, com a função de cada tecla."}};
  int id=focus;const char *t=NULL,*e=NULL;
  if(id==5121){t="Prévia";e=!guia_preview_ligado()?"O Guia mostra a imagem do programa, sem vídeo.":ajustes_guia_previa_destacar()?"O vídeo começa assim que o foco para no canal.":"O vídeo começa quando você aperta OK.";}
  else if(!strcmp(s,"erros")){t="Sua grade continua aqui";e="Os canais e horários salvos seguem na tela enquanto você resolve.";}
  else if(id==1944&&!gv_aj_sub){t="Quando iniciar";e=ajustes_guia_previa_destacar()?"O vídeo troca assim que o foco para no canal.":"O vídeo só começa quando você aperta OK.";}
  else if(id==1944){t="Ao selecionar";e="O vídeo só começa quando você aperta OK.";}
  else if(id==1947){t="Período";e="Quantos dias de programação o Guia guarda.";}
  else if(id==1948){t="Interface de vidro";e=ajustes_vidro()?"Painéis translúcidos, com a imagem por trás.":"Fundo sólido, com mais contraste e menos esforço da TV.";}
  else if(id==1962){t="Setas no canal";e=canallista_setas_canal()?"Para cima e para baixo trocam de canal.":"Para cima mostra os controles e para baixo, o guia.";}
  else if(id>=GD_OP_FONTE_ID&&id<GD_OP_FONTE_ID+GD_OP_FONTE_MAX){GuiaFonteSaude f;
    if(guia_fonte_saude(id-GD_OP_FONTE_ID,&f))snprintf(tit,nt,"%s",f.nome);
    snprintf(exp,ne,"%s",i18n("Mostra só os canais desta fonte."));return;}
  else for(unsigned i=0;i<sizeof T/sizeof *T;i++)if(T[i].id==id){t=T[i].t;e=T[i].e;}
  if(t){snprintf(tit,nt,"%s",gd_ctx(t));snprintf(exp,ne,"%s",i18n(e));}
}
static void gv_vit_texto_canal(const char *s,char *tit,size_t nt,char *exp,size_t ne){
  GvCanal c;char q[24]="";
  if(!gv_vit_canal(s,&c))return;
  if(focus>=GD_CF_ID&&focus<GD_CF_ID+gd_ncf&&gd_canal_sub){
    const GuiaOutra *o=&gd_cf[focus-GD_CF_ID];
    snprintf(tit,nt,"%s",o->f!=gd_cf[0].f?o->fonte:o->nome);
    snprintf(exp,ne,"%s",i18n(gd_ncf<2?"Este canal só aparece uma vez nas suas fontes.":o->uso?"É de onde o vídeo vem agora.":"O canal é o mesmo. Muda só de onde o vídeo vem."));return;}
  if(focus==1928&&pr_tem(1,c.id)){
    snprintf(tit,nt,i18n("%s está protegido"),c.nome);
    snprintf(exp,ne,"%s",i18n("O Guia pede o PIN do perfil antes de abrir. Os outros canais não mudam."));return;}
  snprintf(tit,nt,"%s",c.nome);
  if(!strcmp(s,"busca-tv")){
    GVCh *g=gv_canal_focado_ou_primeiro();(void)g;(void)q;
    if(query[0]&&gd_nachados)snprintf(exp,ne,i18n("Canal %d. OK abre."),c.num);
    else snprintf(exp,ne,"%s",i18n("Digite o nome de um canal ou programa."));
    return;
  }
  const char *e=focus==1927?"Travou ou não abre? O mesmo canal pode vir de outra fonte.":focus==1928?"O Guia passa a pedir o PIN do perfil antes de abrir este canal.":focus==1920?"Os favoritos ficam na faixa do Guia e no filtro Favoritos.":focus==1921?"O nome muda só nesta TV.":
    focus==1924?"Use a imagem de um link como marca do canal.":focus==1923?"Horários errados ou em branco? Vincule outra fonte de programação.":
    focus==1925?"O canal continua também na categoria original.":focus==1926?"A TV avisa quando o programa começar.":
    gv_prog(gv_canal_focado_ou_primeiro())?"A gravação fica em Gravações.":"Sem horário de fim, a gravação dura 1 hora. Dá para parar antes em Gravações.";
  snprintf(exp,ne,"%s",i18n(e));
}
static void gv_vit_dvr(char *tit,size_t nt,char *exp,size_t ne);
static void gv_vit_arquivo(char *tit,size_t nt,char *exp,size_t ne);
static void gv_vit_gravar(char *tit,size_t nt,char *exp,size_t ne),gv_vit_regras(char *tit,size_t nt,char *exp,size_t ne);
static void gd_vitrine(const char *s,float k,int sai){
  static char ult[2][2][260];static int q;static GDTroca troca;static unsigned visto;
  char tit[260]="",exp[260]="";
  /* Saindo, o cartao apaga nos primeiros 70 ms, antes de a grade acender por
   * baixo: dois textos nao ficam a meio tom (MOVIMENTO 5). */
  float a=sai?anim_clamp((k-.6f)/.4f,0,1):anim_clamp((k-.35f)/.65f,0,1),og=gfx_opacidade_grupo;
  if(a<=.004f)return;
  int reg=gv_reg;gv_reg=0;gfx_opacidade_grupo=og*anim_suave(a);
  if(!strcmp(s,"epg-saude"))gv_vit_cobertura(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"vincular-epg"))gv_vit_vinculo(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"parental-pin"))gv_vit_pin(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"dvr-lista"))gv_vit_dvr(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"dvr-gravar"))gv_vit_gravar(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"arquivo"))gv_vit_arquivo(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"dvr-regras"))gv_vit_regras(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"ajustes")&&gv_aj_sub==1947)gv_vit_periodo(tit,sizeof tit,exp,sizeof exp);
  else if(!strcmp(s,"canal-opcoes")||!strcmp(s,"busca-tv")){gv_vit_do_canal(s);gv_vit_texto_canal(s,tit,sizeof tit,exp,sizeof exp);}
  else{gv_vit_mini();gv_vit_texto(s,tit,sizeof tit,exp,sizeof exp);}
  /* O texto acompanha o foco: o antigo sai em 80 ms, o novo entra atras. */
  if(g5_quadro_seq-visto>2){snprintf(ult[q][0],260,"%s",tit);snprintf(ult[q][1],260,"%s",exp);troca=(GDTroca){0};}
  else if(strcmp(ult[q][0],tit)||strcmp(ult[q][1],exp)){q=!q;snprintf(ult[q][0],260,"%s",tit);snprintf(ult[q][1],260,"%s",exp);gd_troca_bater(&troca);}
  visto=g5_quadro_seq;troca.ms+=gv_dt*1000;
  float base=gfx_opacidade_grupo,av[2]={gd_troca_entra(&troca),gd_troca_sai(&troca)};
  for(int i=0;i<2;i++){
    if(av[i]<=.004f)continue;
    gfx_opacidade_grupo=base*av[i];
    gd_tx(GD_PAPEL(40,700),ult[q^i][0],NV_C_TEXT_PRIMARY,96+GV_VX,773+GV_VY,1040);
    gd_tx(GD_PAPEL(24,400),ult[q^i][1],NV_C_GLASS_FG_88,96+GV_VX,829+GV_VY,1080);
  }
  gfx_opacidade_grupo=og;gv_reg=reg;
}
static void gd_vitrine_sai(void){gd_vitrine(screen,gd_vit_k,1);}
