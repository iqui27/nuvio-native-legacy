// Medidas em pontos do estudo (1920 × 1080). Os mesmos grupos de transformação
// servem para desenhar, recortar e registrar os alvos no espaço da janela.
static float rtLim(float x) { return fminf(1,fmaxf(0,x)); }
static float rtEase(float x) { float v=1-rtLim(x); return 1-v*v*v; }
static float rtRampa(float t,float a,float b) {
  float x=b==a?(float)(t>=a):rtLim((t-a)/(b-a));
  return x*x*(3-2*x);
}
static unsigned rtAlfa(unsigned c,float a) {
  return (c&~255u)|(unsigned)((c&255u)*rtLim(a)+.5f);
}
static unsigned rtMistura(unsigned a,unsigned b,float k) {
  unsigned c=0;
  k=rtLim(k);
  for (int i=0;i<=24;i+=8) {
    float v=(float)((a>>i)&255u),u=(float)((b>>i)&255u);
    c|=((unsigned)(v+(u-v)*k+.5f))<<i;
  }
  return c;
}

static Grupo rtGrupos[24];
static GfxRecorteAnt rtClipes[12];
static int rtNGrupo,rtNClipe,rtBloqueado;
static GfxRect rtRegua;
static void rtGrupo(float x,float y,float escala,float alfa) {
  if (rtNGrupo<(int)SDL_arraysize(rtGrupos))
    rtGrupos[rtNGrupo]=grupo(x,y,fmaxf(.0001f,escala),rtLim(alfa));
  ++rtNGrupo;
}
static void rtFimGrupo(void) {
  if (rtNGrupo>0 && --rtNGrupo<(int)SDL_arraysize(rtGrupos)) restaurar(rtGrupos[rtNGrupo]);
}
static void rtClipe(float x,float y,float w,float h) {
  if (rtNClipe<(int)SDL_arraysize(rtClipes))
    rtClipes[rtNClipe]=gfx_recorte_dentro(x,y,w,h);
  ++rtNClipe;
}
static void rtFimClipe(void) {
  if (rtNClipe>0 && --rtNClipe<(int)SDL_arraysize(rtClipes)) gfx_recorte_voltar(rtClipes[rtNClipe]);
}
static void rtCaixa(float x,float y,float w,float h,float raio,unsigned c) {
  if (w>0 && h>0 && (c&255u)) placa((GfxRect){x,y,w,h},raio,c,1);
}
static void rtContorno(float x,float y,float w,float h,float raio,float esp,unsigned c) {
  if (w>0 && h>0 && esp>0 && (c&255u))
    gfx_anel((GfxRect){x,y,w,h},fminf(.5f,raio/h),esp,GFX_TOK_RGBA(c));
}
static void rtLuz(float cx,float cy,float w,float h,unsigned cor) {
  if (!(cor&255u) || w<=0 || h<=0 || gfx_efeitos_minimos()) return;
  const unsigned c[]={cor,rtAlfa(cor,.51f),rtAlfa(cor,0)};
  const float p[]={0,.5f,1};
  gfx_degrade_radial((GfxRect){cx-w*.5f,cy-h*.5f,w,h},.5f,.5f,.5f,.5f,3,p,c);
}
static void rtSombra(float x,float y,float w,float h,float raio,float intensidade) {
  if (w>0 && h>0 && intensidade>0 && !gfx_efeitos_minimos())
    fluxo00_sombra((GfxRect){x,y,w,h},raio,fminf(h*.15f,22),fminf(h*.52f,44),RT_PRETO,intensidade);
}
static void rtDegrade(float x,float y,float w,float h,float raio,int horiz,unsigned a,unsigned b) {
  if (w<=0 || h<=0 || !((a|b)&255u)) return;
  const float p[]={0,1};
  const unsigned c[]={a,b};
  gfx_degrade((GfxRect){x,y,w,h},raio,horiz,2,p,c);
}
static GLuint rtRecurso(const char *nome,float largura,float *asp) {
  // As cenas usam o caminho relativo do pacote. Assim a mesma textura
  // do catálogo e do guia compartilha uma entrada no cache de arte.
  if (!nome || !*nome) return 0;
  char caminho[700];
  int n=snprintf(caminho,sizeof caminho,"%s/%s",dirArte,nome);
  if (n<0 || (size_t)n>=sizeof caminho) return 0;
  GLuint t=tex_obter_passageira(caminho,largura);
  if (t) *asp=tex_aspecto(caminho);
  return t;
}
static void rtFoto(const char *nome,float x,float y,float w,float h,float raio,float a) {
  if (a<=0 || w<=0 || h<=0) return;
  float asp=0;
  GLuint t=rtRecurso(nome,w,&asp);
  if (!t || asp<=0) return;
  // A fita e a fibra são transparências esticadas sobre a luz do Sense.
  // O recorte de cartaz é opaco e revelaria as cores fora do alfa.
  if (!strcmp(nome,"ritmo21/fita.png") || !strcmp(nome,"ritmo21/fibra.png"))
    gfx_rect((GfxRect){x,y,w,h},t,GFX_ARTE,0,0,0,0,1,1,1,rtLim(a));
  else gfx_arte_cover((GfxRect){x,y,w,h},t,asp,raio,0,rtLim(a));
}
static void rtConter(const char *nome,float x,float y,float w,float h,float a) {
  if (a<=0 || w<=0 || h<=0) return;
  float asp=0;
  GLuint t=rtRecurso(nome,w,&asp);
  if (!t || asp<=0) return;
  float l=fminf(w,h*asp),alt=l/asp;
  gfx_rect((GfxRect){x+(w-l)*.5f,y+(h-alt)*.5f,l,alt},t,GFX_ARTE,0,0,0,0,1,1,1,rtLim(a));
}
static void rtIcone(const char *id,float x,float y,float lado,unsigned cor) {
  if (!id || !*id || lado<=0 || !(cor&255u)) return;
  if (!strcmp(id,"sense")) { rtConter("ritmo21/fluxo-5.png",x,y,lado,lado,GFX_TOK_A(cor)); return; }
  int menu=!strcmp(id,"guia") || !strcmp(id,"biblioteca") || !strcmp(id,"ajustes") ||
           !strcmp(id,"perfil") || !strcmp(id,"explorar");
  char nome[90]; snprintf(nome,sizeof nome,"%s_%s",menu?"mt":"aj",id);
  icone(nome,x,y,lado,cor);
}
static void rtMarca(float x,float y,float lado,float a) { rtConter("ritmo21/marca.png",x,y,lado,lado,a); }
static void rtMini(int cap,float x,float y,float w,float h,float raio,float a) {
  char nome[40]; snprintf(nome,sizeof nome,"ritmo21/vinheta-%d.jpg",cap);
  rtFoto(nome,x,y,w,h,raio,a);
}

// Conserva o cache de linhas da Inter. O movimento e a redução para idiomas
// mais longos alteram só o retângulo final, sem criar fontes a cada quadro.
static TxtEstilo rtEstilo(float z,int peso,float *esc) {
  int px=(int)(z+.5f),corpo=0;
  // A prancha usa o corte Display da Inter. A família preferida do perfil segue ativa.
  TxtEstilo estilo;
  if (peso>=700) estilo=px>73?TXT_CB_96B:px>52?TXT_CB_64B:px>34?TXT_CB_48B:
                          px>=27?TXT_G30B:TXT_ILHA_NOME;
  else if (peso>=600) estilo=px>25?TXT_VOD_32S:TXT_VOD_24S;
  else if (peso>=500) estilo=px>25?TXT_G30M:TXT_G22M;
  else estilo=px>23?TXT_G28R:TXT_AJ_TEXTO;
  txt_estilo_medidas(estilo,&corpo,NULL);
  *esc=z*escalaTexto(px)/fmaxf(1,(float)corpo);
  return estilo;
}
static float rtLargura(const char *texto,float z,int peso) {
  if (!texto || !*texto || z<=0) return 0;
  float s=1;
  TxtEstilo e=rtEstilo(z,peso,&s);
  return s*txt_largura_visual_bruta(e,texto);
}
static void rtLinha(float x,float y,float w,float z,int peso,unsigned c,const char *texto,int centro) {
  if (!texto || !*texto || w<=0 || z<=0 || !(c&255u) || gfx_opacidade_grupo<=.001f) return;
  float s=1;
  TxtEstilo e=rtEstilo(z,peso,&s);
  TxtLinha l=txt_linha_bruta(e,texto,255,255,255,255);
  if (l.w<=0 || l.h<=0) return;
  // A entreletra negativa do título no estudo já está incluída na Inter Display.
  s=fminf(s,w/l.w);
  float largura=l.w*s,altura=l.h*s;
  GfxRect r={x+(centro?(w-largura)*.5f:0),y+(z*(z>=55?1.055f:1.205f)-altura)*.5f,largura,altura};
  txt_desenhar_rect(l,r,GFX_TOK_RGBA(c));
}
static void rtTexto(float x,float y,float w,float z,int peso,unsigned c,const char *texto) {
  rtLinha(x,y,w,z,peso,c,texto,0);
}
static void rtCentro(float x,float y,float w,float z,int peso,unsigned c,const char *texto) {
  rtLinha(x,y,w,z,peso,c,texto,1);
}
// Uma quebra explícita faz parte do título. O parágrafo quebra por palavra,
// ou por ponto de código quando a língua não separa palavras com espaços.
static int rtQuebrar(char *dest,size_t cap,const char *texto,float w,float z,int peso,int max) {
  size_t n=strlen(texto);
  if (n+max+1>=cap) return 0;
  memcpy(dest,texto,n+1);
  char *linha=dest,*p=dest,*espaco=NULL;
  int num=1;
  while (*p) {
    if (*p=='\n') {
      *p++=0; linha=p; espaco=NULL; ++num;
      if (num>max) return 0;
      continue;
    }
    if (*p==' ') espaco=p;
    unsigned char c=(unsigned char)*p;
    char *prox=p+1;
    while (((unsigned char)*prox&192)==128) ++prox;
    if (!*prox || *prox==' ' || *prox=='\n' || c>=224) {
      char salvo=*prox;
      *prox=0;
      float largura=rtLargura(linha,z,peso);
      *prox=salvo;
      if (largura>w && p>linha) {
        if (++num>max) return 0;
        if (espaco && espaco>linha) { *espaco=0; linha=espaco+1; }
        else {
          memmove(p+1,p,strlen(p)+1);
          *p=0; linha=p+1;
        }
        p=linha; espaco=NULL;
        continue;
      }
    }
    p=prox;
  }
  return num;
}
static void rtParagrafo(float x,float y,float w,float z,int peso,unsigned c,const char *texto,int max,int centro) {
  if (!texto || !*texto || max<1 || w<1 || z<=0 || !(c&255u) || gfx_opacidade_grupo<=.001f) return;
  char buf[1536];
  float tam=z;
  int num=0;
  if (strchr(texto,'\n') && z>=52) {
    // No título desenhe as linhas autorais com a mesma escala, sem quebrar uma delas novamente.
    snprintf(buf,sizeof buf,"%s",texto);
    for (char *p=buf;p && num<max;++num) {
      char *nx=strchr(p,'\n');
      if (nx) *nx++=0;
      float l=rtLargura(p,z,peso);
      if (l>w) tam=fminf(tam,z*w/l);
      p=nx;
    }
  } else {
    for (int i=0;i<14;i++) {
      num=rtQuebrar(buf,sizeof buf,texto,w,tam,peso,max);
      if (num) break;
      tam*=.95f;
    }
  }
  if (!num) { rtLinha(x,y,w,z,peso,c,texto,centro); return; }
  float passo=tam*(z>=52?1.05f:1.315f);
  const char *l=buf;
  for (int i=0;i<num;i++,l+=strlen(l)+1) rtLinha(x,y+i*passo,w,tam,peso,c,l,centro);
}

static void rtApontar(int id,int g) {
  if (g!=geracao || !rtNaTela() || rtReproduz() || id==RT_BARRA || id==RT_PASSO) return;
  // Um passo só é selecionado ao clicar. Passar o cursor não altera o relógio.
  if (rt.q.ilha==2) return;
  rtFocar(id);
}
static void rtClicar(int id,int g) {
  if (g!=geracao || !rtNaTela()) return;
  rtAssumirMural();
  if (id==RT_BARRA && rtDoFilme() && !rt.q.ilha && rtRegua.w>0) {
    rtParar();
    rtPosicionar(rtLim((ponteiro_x()-rtRegua.x)/rtRegua.w)*rt.q.duracao);
    rtFocar(RT_PAUSA);
    rt.direto=rt.q.cap;
    invalidarAlvos(); return;
  }
  if (!rtReproduz() && rt.q.ilha!=2 && id!=RT_SOM && id!=RT_PASSO && id!=RT_RELOGIO)
    rtFocar(id);
  rtConfirmar(id);
}
static void rtAlvo(int id,float x,float y,float w,float h) {
  if (!ponteiro_ativo() || rtBloqueado || w<1 || h<1) return;
  GfxRect r=lugar((GfxRect){x,y,w,h});
  if (id==RT_BARRA) rtRegua=r;
  ponteiro_alvo(r.x,r.y,r.w,r.h,rtApontar,rtClicar,id,geracao);
}
static float rtFoco(const R21Quadro *q,int id) {
  if (q->reduzido || q->tempoFoco>.23f) return q->foco==id;
  if (q->foco==id) return rtEase(q->tempoFoco/.18f);
  if (q->anterior==id) return 1-rtEase(q->tempoFoco/.16f);
  return 0;
}
static const char *rtNome(int cap) {
  switch (cap) {
    case 0: return i18n("Nuvio Sense");
    case 1: return i18n("Guia de TV e Esportes");
    case 2: return i18n("Biblioteca");
    case 3: return i18n("Perfil");
    case 4: return i18n("Ajustes");
    case 5: return i18n("Novo design");
    case 6: return i18n("Assistir Juntos");
    default: return i18n("Companion App");
  }
}
static const char *rtCurto(int cap) { return cap==1?i18n("TV e Esportes"):rtNome(cap); }
static const char *rtIconeCap(int cap) {
  static const char *const nomes[]={"sense","guia","biblioteca","perfil","ajustes","palette","users-round","smartphone"};
  return nomes[cap];
}
static unsigned rtCor(int cap) {
  static const unsigned cores[]={
    RT_RGB(194,178,255),RT_RGB(135,226,179),RT_RGB(155,201,250),RT_RGB(246,200,130),
    RT_RGB(173,200,255),RT_RGB(245,177,207),RT_RGB(255,185,145),RT_RGB(146,217,255)
  };
  return cores[cap];
}
static void rtBotao(const R21Quadro *q,int id,float x,float y,float w,float h,
                    const char *ic,const char *s,unsigned cor) {
  float f=rtFoco(q,id);
  int foco=q->foco==id,red=q->reduzido;
  float k=red?0:f,toque=rt.click==id && !red && rt.tempoClick<.18f?sinf(rt.tempoClick*17.453293f):0;
  float dx=(w<=h?2.75f:5)*k-2*toque,dy=2.5f*k-1.6f*toque;
  float l=w+2*dx,a=h+2*dy;
  rtAlvo(id,x,y,w,h);
  rtGrupo(x-dx,y-dy-2.5f*k,1,1);
  unsigned base=q->contraste?RT_PRETO:q->opaco?RT_RGB(39,40,47):rtAlfa(RT_RGB(34,34,40),.89f);
  unsigned tom=cor?cor:RT_BRANCO;
  int claro=ajustes_foco_branco() || q->contraste;
  int rosa=tom==RT_ROSA_CARTAZ && !q->contraste;
  if (foco) rtSombra(0,0,l,a,a*.5f,.39f);
  rtCaixa(0,0,l,a,a*.5f,base);
  if (foco && claro) {
    if (q->contraste) fluxo00_papel((GfxRect){0,0,l,a},a*.5f,1);
    else {
      unsigned topo=rtMistura(tom,RT_BRANCO,rosa?.10f:.37f);
      unsigned baixo=rtMistura(tom,RT_RGB(103,140,188),.12f);
      rtDegrade(0,0,l,a,a*.5f,0,topo,baixo);
    }
  } else if (foco) {
    rtCaixa(0,0,l,a,a*.5f,rtAlfa(RT_BRANCO,.17f));
    rtContorno(0,0,l,a,a*.5f,2,rtAlfa(rosa?RT_RGB(255,192,210):tom,.87f));
  }
  rtContorno(0,0,l,a,a*.5f,1,rtAlfa(RT_BRANCO,foco?.35f:q->contraste?.58f:.10f));
  if (foco && !red && q->tempoFoco<.56f && w>h && !q->contraste) {
    float p=rtRampa(q->tempoFoco,.04f,.53f),b=(l-29)*p+14;
    float m=fminf(42,fminf(b-10,l-b-10));
    unsigned v=rtAlfa(RT_BRANCO,.22f*sinf(p*3.14159f));
    rtDegrade(b-m,7,m,a-14,0,1,rtAlfa(v,0),v);
    rtDegrade(b,7,m,a-14,0,1,v,rtAlfa(v,0));
  }
  unsigned tinta=foco && claro?(rosa?RT_BRANCO:RT_TINTA):RT_TEXTO;
  float sz=ic&&*ic?(w<=h?26+2*k:23):0,gap=sz && s && *s?10:0;
  float tx=s?fminf(rtLargura(s,22,600)+1,fmaxf(0,l-sz-gap-32)):0;
  float ix=(l-sz-tx-gap)*.5f;
  if (sz>0) rtIcone(ic,ix,(a-sz)*.5f,sz,tinta);
  if (tx>0) rtCentro(ix+sz+gap,(a-27)*.5f,tx,22,600,tinta,s);
  rtFimGrupo();
}
