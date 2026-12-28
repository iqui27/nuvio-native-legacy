/* Presentation-only groups retain every provider ID and playback record. */
typedef struct { int root, tail; } GVarKey;   // indices + 1; the root channel holds the key
static int variantesAtivas;
static int *canalIndice;
static unsigned canalIndiceCap;
static int varianteResAlvo;
void guia_definir_res_preferida(int opcao) { varianteResAlvo = nv_res_opcao_altura(opcao); }
static int varianteAlturaScore(int h) {
  if (varianteResAlvo > 0 && h == varianteResAlvo) return 10;
  return h==1080?4:h==720?3:h==2160?2:h>0?1:0;
}
static int varianteScore(const GCanal *c) { return varianteAlturaScore(nv_res_do_texto(c->nome)); }
static void variantesMontar(void) {
  variantesAtivas=0;
  for(int i=0;i<nCanais;i++){
    canais[i].varianteGrupo=canais[i].varianteProxima=0;canais[i].nomeGrupo=NULL;
  }
  /* Rebuild once per publication/repack; snapshots only read these caches. */
  free(canalIndice);canalIndice=NULL;canalIndiceCap=0;
  unsigned cap=1;while(cap<(unsigned)nCanais*2+1)cap*=2;
  canalIndice=calloc(cap,sizeof *canalIndice);
  if(canalIndice){
    canalIndiceCap=cap;
    for(int i=0;i<nCanais;i++){
      unsigned slot=ltv_hash(canais[i].id)&(cap-1);
      while(canalIndice[slot])slot=(slot+1)&(cap-1);
      canalIndice[slot]=i+1;
    }
  }
  if(!ajustes_livetv_agrupar())return;
  GVarKey *keys=calloc(cap,sizeof *keys);if(!keys)return;
  for(int i=0;i<nCanais;i++){
    /* Names come folded from canaisDerivar (load thread); only grouping stays here. */
    const GCanal *c=&canais[i];
    canais[i].nomeGrupo=c->nomeLimpo;
    /* Distinct explicit EPG identities never collapse on a generic name. */
    if(!c->nomeBase[0])continue;
    /* Each provider category needs its own visible representative. */
    unsigned slot=((unsigned)c->logoNome*31U+(unsigned)ltv_hash(c->epgBase)*7U+(unsigned)c->fonte+(unsigned)c->cat*17U)&(cap-1);
    for(const GCanal *r;keys[slot].root;slot=(slot+1)&(cap-1)){
      r=&canais[keys[slot].root-1];
      if(r->fonte==c->fonte&&r->cat==c->cat&&r->logoNome==c->logoNome&&
         !strcmp(r->nomeBase,c->nomeBase)&&!strcmp(r->epgBase,c->epgBase))break;
    }
    GVarKey *key=&keys[slot];
    if(!key->root){
      key->root=key->tail=i+1;
    }else{
      int root=key->root-1;
      if(!canais[root].varianteGrupo)variantesAtivas++;
      canais[root].varianteGrupo=canais[i].varianteGrupo=root+1;
      canais[key->tail-1].varianteProxima=i+1;key->tail=i+1;
    }
  }
  free(keys);
}
/* TROCAR A FONTE (J-25): a linha do canal continua a mesma e o video passa a
 * vir de outro canal da lista, com o mesmo nome. Por perfil, uma troca por
 * linha: "id da linha<TAB>id de onde o video vem". */
#define GTROCA_MAX 64
static struct { char de[80], para[80]; } gTroca[GTROCA_MAX];
static int nTroca;
static char trocaArq[48];
static GCanal *canalPorId(const char *id);
static int fonteAtiva(int fonte);
static void trocaLer(void) {
  char file[48];arquivoPerfil("fonte-do-canal",file,sizeof file);
  if(!strcmp(file,trocaArq))return;
  snprintf(trocaArq,sizeof trocaArq,"%s",file);nTroca=0;
  char *b=dados_ler(file);
  for(char *p=b;p&&*p&&nTroca<GTROCA_MAX;){
    size_t n=strcspn(p,"\r\n");char *t=memchr(p,'\t',n);
    if(t&&t-p<80&&n-(size_t)(t-p)-1<80){
      snprintf(gTroca[nTroca].de,80,"%.*s",(int)(t-p),p);
      snprintf(gTroca[nTroca].para,80,"%.*s",(int)(n-(size_t)(t-p)-1),t+1);
      if(gTroca[nTroca].de[0]&&gTroca[nTroca].para[0])nTroca++;
    }
    p+=n;while(*p=='\r'||*p=='\n')p++;
  }
  free(b);
}
static int trocaDe(const char *de) {
  trocaLer();
  for(int i=0;i<nTroca;i++)if(!strcmp(gTroca[i].de,de))return i;
  return -1;
}
static GCanal *trocaAlvo(int root) {
  int t=trocaDe(canais[root].id);GCanal *v=t>=0?canalPorId(gTroca[t].para):NULL;
  return v&&fonteAtiva(v->fonte)&&gLiberado(v)?v:NULL;
}
static GCanal *varianteMelhor(const GCanal *c) {
  int root=varianteRaiz((int)(c-canais));
  /* Canal com PIN nao abre pela versao que ficou sem PIN. */
  if(!gLiberado(&canais[root]))return &canais[root];
  {GCanal *v=trocaAlvo(root);if(v)return v;}
  if(!canais[root].varianteGrupo)return (GCanal *)c;
  GCanal *best=NULL;
  char file[48];arquivoPerfil("variantes",file,sizeof file);char *saved=dados_ler(file);
  for(int i=root;i>=0;i=canais[i].varianteProxima-1){
    GCanal *v=&canais[i];if(!gLiberado(v)||!fonteAtiva(v->fonte))continue;
    if(!best||varianteScore(v)>varianteScore(best))best=v;
    if(saved){
      size_t len=strlen(v->id);const char *p=saved;
      while(*p){size_t n=strcspn(p,"\n");if(n==len&&!memcmp(p,v->id,n)){best=v;goto done;}p+=n;if(*p)p++;}
    }
  }
done:
  free(saved);return best?best:(GCanal *)c;
}
int guia_lembrete_achar(const char *id,time_t ini,const char *titulo) {
  const char *group=guia_canal_grupo_id(id);
  for(int i=0;i<lembrete_n();i++){
    const Lembrete *r=lembrete_item(i);
    if(!strcmp(group,guia_canal_grupo_id(r->canal))){
      int found=lembrete_achar(r->canal,ini,titulo);if(found>=0)return found;
    }
  }
  return -1;
}
int guia_lembrete_alternar(const char *id,const char *nome,const char *titulo,const char *base,time_t ini,time_t fim) {
  int i=guia_lembrete_achar(id,ini,titulo);
  return lembrete_alternar(i>=0?lembrete_item(i)->canal:guia_canal_grupo_id(id),nome,titulo,base,ini,fim);
}
/* Called only after a source produces video; failed opens never become preferred. */
void guia_variante_tocou(const char *id) {
  GCanal *c=NULL;
  for(int i=0;id&&i<nCanais;i++)if(!strcmp(canais[i].id,id)){c=&canais[i];break;}
  if(!c)return;
  char file[48];arquivoPerfil("variantes",file,sizeof file);
  char *old=dados_ler(file),buf[400*81];size_t used=(size_t)snprintf(buf,sizeof buf,"%s\n",id);
  const char *p=old;int root=varianteRaiz((int)(c-canais));
  while(p&&*p&&used+81<sizeof buf){
    size_t n=strcspn(p,"\n");int same=0;
    for(int i=root;i>=0;i=canais[i].varianteProxima-1)
      if(strlen(canais[i].id)==n&&!memcmp(canais[i].id,p,n)){same=1;break;}
    if(!same&&n<80){memcpy(buf+used,p,n);used+=n;buf[used++]='\n';}
    p+=n;if(*p)p++;
  }
  buf[used]=0;if(!old||strcmp(old,buf))dados_gravar(file,buf);free(old);
}
int guia_tem_variantes(const char *id) {
  for(int i=0;id&&i<nCanais;i++)if(!strcmp(canais[i].id,id))return canais[i].varianteGrupo!=0;
  return 0;
}
const char *guia_canal_grupo_id(const char *id) {
  /* O video de outra fonte continua sendo o canal da linha que a pessoa escolheu. */
  trocaLer();
  for(int i=0;id&&i<nTroca;i++)if(!strcmp(gTroca[i].para,id)){
    const GCanal *c=canalPorId(gTroca[i].de);if(c)return canais[varianteRaiz((int)(c-canais))].id;}
  for(int i=0;id&&i<nCanais;i++)if(!strcmp(canais[i].id,id))return canais[varianteRaiz(i)].id;
  return id?id:"";
}
static const char *fonteNome(int f) {
  if(f<0||f>=nLtvF)return "";
  const LtvPref *p=ltv_pref(ltvF[f].chave,0);
  return p&&p->nome[0]?p->nome:ltvF[f].nome[0]?ltvF[f].nome:ltv_tipo_nome(ltvF[f].tipo);
}
/* De onde este canal pode vir: a versao em uso primeiro, depois uma de cada
 * fonte e, por fim, as outras versoes, da melhor imagem para a pior. */
int guia_canal_outras(const char *id,GuiaOutra *o,int max) {
  const GCanal *c=canalPorId(id),*uso;int n=0;
  if(!c||max<1||!gLiberado(c))return 0;
  uso=varianteMelhor(c);
  for(int passo=0;passo<3&&n<max;passo++){
    if(!passo){
      snprintf(o[0].id,sizeof o[0].id,"%s",uso->id);snprintf(o[0].nome,sizeof o[0].nome,"%s",uso->nome);
      snprintf(o[0].fonte,sizeof o[0].fonte,"%s",fonteNome(uso->fonte));
      o[0].altura=nv_res_do_texto(uso->nome);o[0].f=uso->fonte;o[0].uso=1;n=1;continue;
    }
    if(!c->nomeBase||!c->nomeBase[0])break;
    for(;n<max;){
      const GCanal *b=NULL;
      for(int i=0;i<nCanais;i++){
        const GCanal *v=&canais[i];int ja=0;
        if(v->logoNome!=c->logoNome||!v->nomeBase||strcmp(v->nomeBase,c->nomeBase)||!fonteAtiva(v->fonte)||!gLiberado(v))continue;
        for(int k=0;k<n;k++)if(!strcmp(o[k].id,v->id)||(passo==1&&o[k].f==v->fonte)||(o[k].f==v->fonte&&!strcmp(o[k].nome,v->nome)))ja=1;
        if(!ja&&(!b||varianteScore(v)>varianteScore(b)))b=v;
      }
      if(!b)break;
      snprintf(o[n].id,sizeof o[n].id,"%s",b->id);snprintf(o[n].nome,sizeof o[n].nome,"%s",b->nome);
      snprintf(o[n].fonte,sizeof o[n].fonte,"%s",fonteNome(b->fonte));
      o[n].altura=nv_res_do_texto(b->nome);o[n].f=b->fonte;o[n].uso=0;n++;
    }
  }
  return n;
}
const char *guia_canal_fonte_em_uso(const char *id) {
  const GCanal *c=canalPorId(id);return c?fonteNome(varianteMelhor(c)->fonte):"";
}
