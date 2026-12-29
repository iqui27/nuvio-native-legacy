// Aurora · edição curta para o primeiro play. Os capítulos individuais
// continuam no palco detalhado do estudo, assim como a pausa e a leitura manual.
#include "gfx_aurora.h"

static void rtTituloCap(const R21Quadro *q);
static void rtTransportar(const R21Quadro *q);
static const GfxRect auQuadro={0,0,1920,1080};
static float auPulso(float t,float centro,float raio) {
  float x=(t-centro)/raio;
  return expf(-x*x);
}
static float auEntre(float t,float a,float b,float c,float d) {
  return rtRampa(t,a,b)*(1-rtRampa(t,c,d));
}
// Velocidade é a derivada do deslocamento. A câmera segue o mesmo
// percurso em 15 e em 60 fps, inclusive ao buscar com o controle.
static void auImpulso(GfxAurora *p,float t,float inicio,float fim,float distancia) {
  float k=rtLim((t-inicio)/(fim-inicio));
  p->viagem+=distancia*k*k*(3-2*k);
  p->velocidade+=distancia*6*k*(1-k)/(fim-inicio);
}
static void auCortina(GfxAurora p,float a) {
  if (a<.002f) return;
  if (!gfx_aurora(auQuadro,&p,a)) {
    rtFoto("ritmo21/veil-manage.png",0,0,1920,1080,0,a);
    rtLuz(1920*p.x,1080*p.y,1630,1140,rtAlfa(RT_RGB(65,97,229),a*.53f));
  }
  gfx_aurora_estrelas(auQuadro,&p,a);
}
static void auCapa(float t,int nova) {
  // Na sala de espera a seda avança mais devagar que o filme.
  // O foco dos botões e o controle continuam na cadência da tela.
  float fps=gfx_efeitos_minimos()?12:(t<6?30:20);
  t=floorf(t*fps)/fps;
  float p=rtEase(t/1.33f);
  GfxAurora c={.t=.32f*t,.viagem=.12f*t+.65f*p,.velocidade=.12f+1.14f*(1-p),
    .giro=-.04f+.043f*sinf(.21f*t),.x=nova?.48f:.692f,.y=nova?.26f:.474f,
    .intensidade=.86f,.luz=.24f,.acento=nova?.9f:-.38f,.estrelas=.76f};
  auCortina(c,nova?.81f:.90f);
}
static void auVidro(float x,float y,float lado,float giro,float rolar,float reflexo,float a) {
  if (a<=.001f || lado<1) return;
  rtLuz(x,y,lado*1.38f,lado*1.30f,rtAlfa(RT_RGB(31,85,255),a*.34f));
  if (!gfx_aurora_marca((GfxRect){x-lado*.5f,y-lado*.5f,lado,lado},giro,rolar,reflexo,a))
    rtMarca(x-lado*.5f,y-lado*.5f,lado,a);
}
// No primeiro acorde, as palavras do catálogo passam perto da lente.
// Elas ficam nas bordas para reservar o eixo central para o nome do perfil.
static void auPalavras(float t) {
  if (t>=3.8f) return;
  const char *rotulos[]={i18n("Filmes"),i18n("Séries"),i18n("Aventura"),i18n("Drama"),
    i18n("Suspense"),i18n("Cinema"),i18n("Comédia"),i18n("Ação"),
    i18n("Mistério"),i18n("Fantasia"),i18n("Animação"),i18n("Ficção científica")};
  static const struct {float x,y,saida,z;} pista[]={
    {-527,-310,.63f,90},{535,249,.97f,107},{-596,257,1.26f,78},{477,-300,1.50f,96},
    {-630,-222,1.78f,72},{642,285,2.12f,90},{-560,268,2.38f,79},{373,-279,2.57f,97},
    {-520,-295,2.90f,84},{631,188,3.19f,77},{-510,236,3.48f,81},{477,-252,3.66f,61}
  };
  for (int j=(int)SDL_arraysize(pista)-1;j>=0;j--) {
    float u=pista[j].saida-t;
    if (u>1.45f || u<-.45f) continue;
    float a=auEntre(u,-.32f,.11f,.48f,1.45f)*(.63f-.18f*rtRampa(t,.62f,1));
    float k=1.f/fmaxf(.17f,.52f+1.76f*u);
    float x=960+pista[j].x*k,y=540+pista[j].y*k;
    if (y< -140 || y>1220 || x< -383 || x>2303) continue;
    float z=pista[j].z;
    a*=1-.85f*auEntre(y,299,393,675,812);
    // A projeção amplia a linha pronta sem criar fontes a cada quadro.
    gfx_virar(.29f*(pista[j].x>0?1:-1),x,y,1720);
    rtGrupo(x-275*k,y-.545f*z*k,k,a);
    rtCentro(0,0,550,z,600,j%3==0?RT_RGB(191,194,255):RT_RGB(218,237,255),rotulos[j]);
    rtFimGrupo();
    gfx_sem_virar();
  }
}
static void auAbertura(const R21Quadro *q) {
  float t=q->tempo;
  GfxAurora ceu={.t=t,.viagem=t*.68f,.velocidade=.68f,.giro=-.24f+.31f*rtEase(t/2.5f)-.17f*rtRampa(t,2.55f,4.45f),
    .x=.5f+.13f*(1-rtEase(t/2)),.y=.5f-.10f*(1-rtEase(t/2)),
    .intensidade=1.06f,.luz=.18f+1.38f*auPulso(t,3.12f,.24f)+.56f*auPulso(t,5.78f,.21f),
    .acento=(q->novo?.63f:-.36f)*cosf(t*.72f),.estrelas=1};
  auImpulso(&ceu,t,-.34f,.86f,3.84f);
  auImpulso(&ceu,t,2.48f,3.68f,8.74f);
  auImpulso(&ceu,t,5.29f,6.07f,4.12f);
  auCortina(ceu,1);
  auPalavras(t);
  if (t<3.16f) {
    char ola[414];
    if (*q->nome) snprintf(ola,sizeof ola,q->novo?i18n("Boas-vindas, %s."):i18n("Oi, %s."),q->nome);
    else snprintf(ola,sizeof ola,"%s",i18n("Boas-vindas ao Nuvio."));
    float entrada=rtEase((t-.10f)/1.11f);
    float saida=rtRampa(t,2.38f,3.16f);
    float a=auEntre(t,.12f,.66f,2.56f,3.04f);
    float s=(.15f+.80f*entrada+.046f*t)/(1-.94f*saida);
    float z=q->novo?139:182;
    rtLuz(960,546,1400,524,rtAlfa(RT_RGB(12,6,47),.75f*a));
    gfx_virar(-.79f*(1-entrada)+.24f*saida,960,540,1730);
    rtGrupo(960-s*723,540-s*z*.525f,s,a);
    rtCentro(0,5,1446,z,700,rtAlfa(RT_RGB(15,9,43),.32f),ola);
    rtCentro(0,0,1446,z,700,RT_BRANCO,ola);
    rtFimGrupo();
    gfx_sem_virar();
  }
  if (t>=2.93f) {
    float entra=rtEase((t-2.98f)/1.06f),abrir=rtRampa(t,3.48f,4.27f);
    float pressa=rtRampa(t,5.26f,5.99f);
    float d=.045f+.98f*entra+.023f*(t-4.35f);
    float a=auEntre(t,2.94f,3.34f,5.66f,5.97f);
    float lado=(588-229*abrir)*d/(1-.91f*pressa);
    float giro=-1.40f*(1-entra)+.35f*auPulso(t,3.84f,.29f)-.09f+.43f*pressa;
    float x=960-384*abrir*(1-pressa);
    auVidro(x,540,lado,giro,-.48f*(1-entra)+.14f*pressa,(t-4.13f)*1.39f,a);
    float l=a*rtRampa(t,3.65f,4.22f)*(1-rtRampa(t,5.33f,5.64f));
    if (l>.002f) {
      float s=(.58f+.42f*abrir)*d+.28f*pressa;
      rtGrupo(1110-395*s+322*(1-abrir)+455*pressa,540-80*s,s,l);
      rtCentro(0,4,790,151,700,rtAlfa(RT_RGB(13,5,45),.34f),i18n("Nuvio 2.1"));
      rtCentro(0,0,790,151,700,RT_BRANCO,i18n("Nuvio 2.1"));
      rtFimGrupo();
    }
  }
}

// Linguagem da montagem. Cada capítulo recebe uma pequena aceleração
// e tempo para ler antes do próximo corte. A régua permanece independente.
static float auPouso(float x) {
  float u=rtLim(x)-1;
  return 1+u*u*(1.66f*u+.66f);
}
static float auMix(float a,float b,float k) { return a+(b-a)*k; }
static void auFoto(const char *foto,float foco,float y,float s,float a) {
  rtFoto(foto,(1-s)*foco,(1-s)*y,1920*s,1080*s,0,a);
}
static void auVinheta(float lado) {
  rtaVeu(0,(float[]){.63f,.08f,.018f,.06f,.21f,.92f},6);
  if (lado>0) rtaVeu(1,(float[]){lado,lado*.86f,lado*.36f,.07f,.14f},5);
}
static void auTipo(const char *linha,float x,float y,float w,float z,float t,float a) {
  if (a<=.003f || t<0) return;
  const char *quebra=strchr(linha,'\n');
  if (quebra && quebra-linha<512) {
    char primeira[512];
    size_t bytes=(size_t)(quebra-linha);
    memcpy(primeira,linha,bytes); primeira[bytes]=0;
    const char *linhas[2]={primeira,quebra+1};
    float l=fmaxf(rtLargura(primeira,z,700),rtLargura(quebra+1,z,700));
    float tam=l>w?z*w/l:z;
    for (int i=0;i<2;i++) {
      float f=t-.093f*i,k=rtEase(f/.58f);
      if (f<=0) continue;
      float escala=1-.056f*(1-k);
      rtGrupo(x-(90+22*i)*(1-k),y+1.05f*i*tam+32*(1-k),escala,a*rtRampa(f,0,.29f));
      rtTexto(0,3,w,tam,700,rtAlfa(RT_PRETO,.32f),linhas[i]);
      rtTexto(0,0,w,tam,700,RT_TEXTO,linhas[i]);
      rtFimGrupo();
    }
  } else {
    float k=rtEase(t/.62f);
    rtGrupo(x-74*(1-k),y+36*(1-k),.96f+.04f*k,rtRampa(t,0,.34f)*a);
    rtParagrafo(0,2,w,z,700,rtAlfa(RT_PRETO,.30f),linha,2,0);
    rtParagrafo(0,0,w,z,700,RT_TEXTO,linha,2,0);
    rtFimGrupo();
  }
}
static void auCentro(const char *linha,float y,float z,float t,float a) {
  if (a<.003f || t<0) return;
  float k=rtEase(t/.53f);
  rtGrupo(960*(1-k)*.16f,y+44*(1-k),.84f+.16f*k,rtRampa(t,0,.28f)*a);
  rtParagrafo(89,3,1742,z,700,rtAlfa(RT_PRETO,.30f),linha,2,1);
  rtParagrafo(89,0,1742,z,700,RT_TEXTO,linha,2,1);
  rtFimGrupo();
}
static void auCartaz(const char *img,float x,float y,float w,float yaw,float giro,float a) {
  if (a<.005f || w<3 || x+w<0 || x-w>1920) return;
  float h=w*1.49f;
  float l=x-.5f*w,b=y-.5f*h,raio=fminf(28,w*.065f);
  gfx_virar(yaw,x,y,1440);
  gfx_girar(giro,x,y);
  rtSombra(l,b+6,w,h,raio,.65f*a);
  rtFoto(img,l,b,w,h,raio,a);
  rtDegrade(l,b,w,h,raio,1,rtAlfa(RT_BRANCO,(.042f+.16f*fmaxf(yaw,0))*a),
            rtAlfa(RT_PRETO,.21f*fabsf(yaw)*a));
  rtContorno(l,b,w,h,raio,1.7f,rtAlfa(RT_BRANCO,.24f*a));
  gfx_sem_girar(); gfx_sem_virar();
}
static void auFlare(float x,float y,float k,unsigned c) {
  if (k<.004f) return;
  rtLuz(x,y,685,512,rtAlfa(c,.41f*k));
  rtLuz(x,y,1530,48,rtAlfa(c,.31f*k));
  rtLuz(x,y,280,147,rtAlfa(RT_BRANCO,.47f*k));
  rtLuz(x,y,600,6,rtAlfa(RT_BRANCO,.78f*k));
}
// A mesma luz atravessa as oito cenas. A direção muda conforme o
// ponto de fuga da cena seguinte, sem um quadro branco de transição.
static void auTravessia(const R21Quadro *q,float t) {
  float distancia=t<3?t:t-6;
  if (fabsf(distancia)>.41f) return;
  if (t>3 && q->pos+1==q->n) return;
  int corte=q->pos+(t>3);
  if (corte==0) return;
  float k=auPulso(distancia,0,.179f);
  float a=rtRampa(distancia,-.41f,.41f);
  int direita=corte%2;
  float pos=direita?.28f:.72f;
  float x=pos+(direita?1:-1)*.73f*(a-.5f);
  // A seda encobre a troca do fundo no centro da passagem. O tempo
  // relativo e a cor do destino são os mesmos nos dois lados do corte.
  int proximo=q->ordem[corte];
  GfxAurora p={.t=corte*3+distancia,.viagem=(float)corte,.velocidade=.53f,
    .giro=(direita?1:-1)*(.29f-.52f*a),.x=pos,.y=.48f,.estrelas=.92f,
    .luz=.18f+.37f*k,.intensidade=.98f,.acento=.52f*sinf(corte*1.94f)};
  auImpulso(&p,distancia,-.39f,.39f,6.63f);
  float seda=auPulso(distancia,0,.185f)*(1-rtRampa(fabsf(distancia),.3f,.41f));
  auCortina(p,seda);
  auFlare(x*1920,537+100*(a-.5f),k*.48f,rtCor(proximo));
}
static void auIdentidade(const R21Quadro *q,float t) {
  float k=rtEase((t-.04f)/.5f),a=auEntre(t,.04f,.34f,5.6f,5.91f);
  if (q->cap==7) a*=1-rtRampa(t,3.58f,4.07f);
  if (a<.001f) return;
  rtDegrade(0,0,1920,158,0,0,rtAlfa(RT_PRETO,.33f*a),rtAlfa(RT_PRETO,0));
  rtGrupo(115,69-20*(1-k),1,a);
  unsigned cor=rtCor(q->cap);
  rtIcone(rtIconeCap(q->cap),0,0,37,cor);
  rtTexto(54,-1,860,32,700,RT_BRANCO,rtNome(q->cap));
  rtFimGrupo();
  // Marque a passagem de tempo sem colocar uma barra sobre o conteúdo.
  int tot=q->n;
  for (int i=0;i<tot;i++) {
    float x=1808-47*(tot-i);
    float v=i<q->pos?1:i==q->pos?rtLim(t/6):0;
    rtCaixa(x,86,36,5,2.5f,rtAlfa(RT_BRANCO,.25f*a));
    if (v>.02f) rtCaixa(x,86,36*v,5,2.5f,rtAlfa(i==q->pos?cor:RT_BRANCO,.91f*a));
  }
}
static const char *const auFileira[]={
  "guia20/severance-poster.jpg","ritmo21/knives-out-poster.jpg","ritmo21/nope-poster.jpg",
  "guia20/arrival-poster.jpg","guia20/blade-runner-2049-poster.jpg","guia20/dune-part-two-poster.jpg",
  "guia20/interstellar-poster.jpg","guia20/oppenheimer-poster.jpg","ritmo21/grand-budapest-hotel-poster.jpg"
};
static const char *const auColecao[]={
  "guia20/interstellar-poster.jpg","guia20/arrival-poster.jpg","guia20/dune-part-two-poster.jpg"
};
static const char *const auDiario[]={
  "ritmo21/grand-budapest-hotel-poster.jpg","ritmo21/knives-out-poster.jpg","guia20/past-lives-poster.jpg",
  "guia20/dune-part-two-poster.jpg","guia20/arrival-poster.jpg","guia20/interstellar-poster.jpg",
  "guia20/oppenheimer-poster.jpg"
};
static const char *const auVotacao[]={"ritmo21/knives-out-poster.jpg","guia20/interstellar-poster.jpg",
                                   "ritmo21/grand-budapest-hotel-poster.jpg"};
// As medidas variam com a câmera. Peça o maior tamanho útil uma vez
// para não promover a textura durante o zoom. O cache continua passageiro.
// Antecipe só o trecho seguinte, com prioridade normal, sem esperar o disco.
static void auAquecer(const char *imagem,float largura) {
  float asp=0;
  (void)rtRecurso(imagem,largura,&asp);
}
static void auEntrada(int cap) {
  static const char *const fundo[]={
    "ritmo21/fibra.png","esportes/soccer-high.jpg","guia20/past-lives-hero.jpg",
    "ritmo21/oppenheimer-hero.jpg","guia20/arrival-hero.jpg","estreia21/telas/martian-hero.jpg",
    "guia20/interstellar-hero.jpg","guia20/arrival-hero.jpg"
  };
  auAquecer(fundo[cap],1920);
  switch (cap) {
  case 0: auAquecer("ritmo21/fluxo-5.png",256); break;
  case 2:
    auAquecer("guia20/past-lives-poster.jpg",416);
    auAquecer("marcas/trakt.png",46); auAquecer("ajustes/marcas/simkl.png",46);
    break;
  case 3:
    for (int j=0;j<7;j++) auAquecer(auDiario[j],256);
    break;
  case 5: auAquecer("ritmo21/martian-logo.png",763); break;
  case 6:
    for (int j=0;j<3;j++) { auAquecer(auVotacao[j],416); auAquecer(rt6Rostos[j],128); }
    break;
  }
}
// Uma peça do mural: os ícones dos destaques e, depois deles, a marca e os comandos.
static void auAquecerMural(const R21Quadro *q,int j) {
  static const char *const comandos[]={"grid-2x2","list","layers","check"};
  char caminho[700];
  if (j<q->numDestaques) {
    rtmPeca p=rtmLer(q->mural[j],0,q->temTv);
    int n=snprintf(caminho,sizeof caminho,"%s/icones/aj_%s.png",dirArte,p.icone);
    if (n>0 && n<(int)sizeof caminho) (void)tex_obter_larg(caminho,49);
  } else if (j==q->numDestaques) auAquecer("ritmo21/marca.png",108);
  else {
    snprintf(caminho,sizeof caminho,"icones/aj_%s.png",comandos[(j-q->numDestaques-1)%4]);
    auAquecer(caminho,23);
  }
}
static void auPreparar(const R21Quadro *q,float t) {
  if (rtIntroducao(q)) {
    if (q->tempo>4.87f) auEntrada(q->ordem[0]);
    return;
  }
  if (t>4.93f && q->pos+1<q->n) auEntrada(q->ordem[q->pos+1]);
  if (t<.09f) auEntrada(q->cap); // salto pelo controle
  // O mural entra junto com o último golpe da música. Leia as peças dele desde
  // Ajustes, uma a cada 100 ms: um disco lento atrasa aqui, não no fim.
  if (q->cap>=4 && q->cap<=6 && q->numDestaques>0)
    auAquecerMural(q,(int)(q->tempo*5)%(q->numDestaques+5));
  // Os textos do mural também: um por vez, fora da tela, com o telefone em cena.
  if (q->cap==7 && t>.90f && t<2) {
    int j=(int)((t-.90f)*5);
    const char *texto=j==0?i18n("Nuvio 2.1"):j==1?i18n("Explorar destaques"):
      j==2?i18n("Capítulos"):j==3?i18n("Mais exemplos"):i18n("Concluir");
    rtTexto(-4000,0,406,j?22:72,j?600:700,RT_BRANCO,texto);
  }
  if (q->cap==0 && t>.52f && t<2.06f) {
    auAquecer("guia20/blade-runner-2049-hero.jpg",1920);
    for (int j=0;j<9;j++) if (t>.71f+.075f*j) auAquecer(auFileira[j],292);
  } else if (q->cap==1 && t>1.59f && t<2.63f) {
    auAquecer("esportes/racing-high.jpg",864);
  } else if (q->cap==2 && t>1.69f && t<2.86f) {
    auAquecer("guia20/dune-part-two-hero.jpg",1920);
    for (int j=0;j<3;j++) auAquecer(auColecao[j],416);
  } else if (q->cap==3 && t>1.41f && t<2.74f) {
    static const char *const cristais[]={
      "ritmo21/cristal-1-3.png","ritmo21/cristal-1-4.png","ritmo21/cristal-0-3.png",
      "ritmo21/cristal-2-3.png","ritmo21/cristal-3-3.png","ritmo21/cristal-4-3.png",
      "ritmo21/cristal-5-3.png"
    };
    for (int j=0;j<7;j++) if (t>1.42f+.11f*j) auAquecer(cristais[j],j<=1?624:272);
  } else if (q->cap==7 && t>.45f && t<4.16f) {
    // Distribua os pedidos durante o Companion. O primeiro quadro da onda
    // não deve competir com a leitura de dezenas de pequenos ícones.
    enum { porGrupo=4, grupos=(rtmTotal+porGrupo-1)/porGrupo };
    if (q->numDestaques<=0) return;
    int grupo=(int)((t-.45f)*5);
    int inicio=porGrupo*grupo;
    int qtd=SDL_max(0,SDL_min(porGrupo,q->numDestaques-inicio));
    // A fila pode descartar uma leitura antiga sob pressão. Na passagem para
    // o mural, revisite as 52 peças em até sete quadros, sem pedir todas de vez.
    if (grupo>=grupos) {
      inicio=rt.proximoIcone;
      qtd=SDL_min(8,q->numDestaques);
      rt.proximoIcone=(inicio+qtd)%q->numDestaques;
    }
    for (int i=0;i<qtd;i++) auAquecerMural(q,(inicio+i)%q->numDestaques);
    if (grupo==grupos || grupo==grupos+1)
      for (int j=0;j<5;j++) auAquecerMural(q,q->numDestaques+j);
  }
}
// 1 · O pedido vira uma fileira. Os cartazes partem da estrela do Sense
// e ganham profundidade até encontrar a posição de leitura.
static void auSense(const R21Quadro *q,float t) {
  float r=rtRampa(t,1.82f,2.39f),s=rtRampa(t,3.81f,4.87f);
  // A câmera termina o último impulso da abertura já dentro do Sense.
  float entrada=rtRampa(t,0,.44f);
  GfxAurora p={.t=t+6,.viagem=16.66f+.68f*t,.velocidade=.68f,
    .giro=-.1f+.15f*r,.x=.5f,.y=.50f-.21f*rtEase(t/.86f),.intensidade=1.06f,
    .luz=.18f+.06f*entrada+.56f*auPulso(t,-.22f,.21f)+.58f*auPulso(t,1.98f,.185f),
    .acento=auMix((q->novo?.63f:-.36f)*cosf((6+t)*.72f),-.25f,entrada),
    .estrelas=1-.22f*entrada};
  auImpulso(&p,t,-.71f,.07f,4.12f);
  auCortina(p,1);
  rtFoto("ritmo21/fibra.png",-52+46*sinf(t*1.3f),8-90*r,2030,597,0,.56f*(1-r)*entrada);
  if (r>0) {
    rtFoto("guia20/blade-runner-2049-hero.jpg",358-36*t,-4,2033,1145,0,r*.92f);
    rtaVeu(1,(float[]){.94f*r,.81f*r,.27f*r,.04f*r,.12f*r},5);
  }
  rtaVeu(0,(float[]){.48f*entrada,0,.25f*entrada,.55f*entrada,.91f*entrada},5);
  if (r<1) {
    float k=auPouso(t/.83f),lado=200*(.4f+.60f*k)*(1+.17f*auPulso(t,1.96f,.2f));
    float y=auMix(494,320,k);
    rtLuz(960,y,912,615,rtAlfa(RT_RGB(71,88,245),.58f*(1-r)*entrada));
    gfx_girar((1-k)*1.65f+1.5f*r,960,y);
    rtConter("ritmo21/fluxo-5.png",960-lado*.5f,y-lado*.5f,lado,lado,(1-r)*rtRampa(t,0,.23f));
    gfx_sem_girar();
    auCentro(i18n("O que você quer ver?"),461-55*r,88,t-.065f,1-r);
    float esc=1.21f-.38f*r;
    rtGrupo(960-416*esc,665-188*r+29*(1-rtEase(t/.54f)),esc,
            (1-r)*rtRampa(t,.095f,.41f));
    rt0Campo(q,i18n("Crie uma fileira de suspense na Home."),0,0,832,rtLim((t-.34f)/1.07f));
    rtFimGrupo();
  }
  if (t<1.72f) return;
  float sair=rtRampa(t,5.51f,6.05f);
  auTipo(i18n("Uma fileira só\nde suspense."),120,181-15*s,790,88,t-2.48f,1-sair);
  if (t>2.39f) {
    float a=rtEase((t-2.64f)/.46f);
    rtGrupo(124,398,1,a*(1-sair));
    rtaChave(q,0,32,s>.5f?"refresh-cw":"check",s>.5f?i18n("Atualizar todo dia"):i18n("Criada na Home"),RTA_JADE,0,1);
    rtFimGrupo();
  }
  for (int j=8;j>=0;j--) {
    float m=t-2.04f-.082f*j;
    if (m<=0) continue;
    float k=rtEase(m/.89f), i=j-3-2*s;
    float x=960+(i*267+5*i*i*i)*k-118*sair;
    float y=467+k*(268-4.7f*i*i)-93*sinf(3.141593f*k)+278*sair;
    float w=auMix(94,238+27*auPulso(i,0,.9f),auPouso(k))*(1-.32f*sair);
    auCartaz(auFileira[j],x,y,w,.09f*i+1.12f*(1-k),-.033f*i+.23f*(1-k),
             (1-sair)*rtRampa(m,.01f,.34f));
  }
  auFlare(960,355,auPulso(t,2.02f,.16f),RT_RGB(165,118,255));
}
// 2 · A imagem do estádio encolhe e abre espaço para o segundo esporte.
static void auEsporte(const R21Quadro *q,float t) {
  float dupla=rtRampa(t,2.57f,3.53f),aviso=rtRampa(t,1.08f,1.48f);
  float som=rtRampa(t,4.2f,4.64f),fim=rtRampa(t,5.54f,6.05f);
  rtCaixa(0,0,1920,1080,0,RT_RGB(6,10,15));
  auFoto("esportes/soccer-high.jpg",1021,418,1.025f+.035f*t+.12f*(1-rtEase(t/.68f)),1-.79f*dupla);
  auVinheta(.76f*(1-dupla));
  if (dupla<1) {
    auTipo(i18n("Não perca o jogo\ndo seu time."),119,335,873,91,t,.99f-dupla);
    rtGrupo(126,610,1.1f,rtRampa(t,.38f,.77f)*(1-dupla));
    rtaChave(q,0,0,aviso>.5f?"bell-ring":"bell-plus",
             aviso>.5f?i18n("Lembrete ativado"):i18n("Seguir partida"),RTA_BRANCO,0,1+.11f*sinf(aviso*3.141593f));
    rtFimGrupo();
    for (int i=0;i<2;i++) {
      float m=auPouso((t-i*.10f)/.83f),h=i?1:-1;
      float x=1374+h*(189+393*(1-m)+535*dupla),y=488+13*sinf(1.44f*t+i*.6f);
      float l=203*(.5f+.50f*m)*(1+.056f*auPulso(t,1.34f,.21f));
      rtGrupo(0,0,1,(1-dupla)*rtLim(m*1.5f));
      gfx_virar(-h*.77f*(1-m),x,y,1570);
      rt1Escudo(i,x-l*.5f,y-l*.5f,l);
      gfx_sem_virar();
      rtCentro(x-169,642,338,39,700,RT_BRANCO,i?i18n("Maré"):i18n("Aurora"));
      rtFimGrupo();
    }
    rtCentro(1324,452,100,58,500,rtAlfa(RT_TEXTO,auEntre(t,.4f,.72f,2.5f,2.94f)),"×");
    rtCentro(918,271,912,29,600,rtAlfa(RT_SUAVE,auEntre(t,.39f,.89f,2.5f,2.89f)),i18n("Sábado   ·   20h"));
  }
  if (dupla>0) {
    auCentro(i18n("Escolha o canal ao vivo."),179,82,t-2.86f,1-fim);
    for (int j=0;j<2;j++) {
      float f=auPouso((t-2.63f-.13f*j)/.9f);
      float x=522+872*j;
      float s=j?.59f+.41f*f:1.88f-.88f*f;
      rtGrupo(x*(1-s)+(j?1:-1)*(1-f)*380,595*(1-s)+354*fim,s,rtLim(f*1.5f)*(1-fim));
      rt1Transmissao(j,j?som:1-som,j?som>=.5f:som<.5f);
      rtFimGrupo();
    }
    float a=auEntre(t,3.43f,3.77f,5.48f,5.78f);
    float cx=477+fminf(300,rtLargura(i18n("Áudio principal"),26,700))+872*som;
    for (int i=0;i<9 && a>.004f;i++) {
      float h=(13+10*sinf(15*t+1.59f*i)+6*cosf(9.1f*t+i))*a;
      h+=10*(1-abs(i-4)*.23f);
      rtCaixa(cx+7*i,895-h*.5f,4,h,2,rtAlfa(RT_RGB(159,243,205),a));
    }
  }
}
// 3 · Os dois registros de um filme coincidem no mesmo cartaz. O
// conjunto se abre em leque ao entrar na coleção seguinte.
static void auBiblioteca(float t) {
  float merge=rtRampa(t,1.52f,2.26f),v=rtRampa(t,2.78f,3.55f),fim=rtRampa(t,5.54f,6);
  auFoto("guia20/past-lives-hero.jpg",1345,512,1.24f-.037f*t,1);
  if (v>0) auFoto("guia20/dune-part-two-hero.jpg",1317,595,1.16f-.023f*t,v);
  auVinheta(.95f);
  if (v<1) {
    auTipo(i18n("Um filme.\nUma só capa."),124,322,745,100,t,1-v);
    float z=rtRampa(t,.15f,.59f);
    rtGrupo(0,-16+24*(1-z),1.08f,z*(1-v));
    rt2Servico(0,117); rt2Servico(1,307);
    rtFimGrupo();
    for (int j=1;j>=0;j--) {
      float h=j?1:-1,p=auPouso((t-.1f*j)/.86f);
      float w=(357+43*merge)*(.59f+.41f*p);
      float x=1320+h*(203+398*(1-p))*(1-merge);
      float y=539+28*h*(1-merge)+12*sinf(t*2)-478*v;
      auCartaz("guia20/past-lives-poster.jpg",x,y,w,-h*(.5f*(1-merge)+.37f*(1-p)),
               .11f*h*(1-merge),rtLim(p*1.5f)*(1-v)*(j?1-rtRampa(merge,.81f,1):1));
    }
    auFlare(1320,534,auPulso(t,2.18f,.21f),rtCor(2));
  }
  if (t>2.68f) {
    auTipo(i18n("Tudo em uma\ncoleção."),124,313,759,96,t-3.21f,1-fim);
    float k=auEntre(t,3.3f,3.7f,5.5f,5.84f);
    rtGrupo(123,612+12*(1-k),1,k);
    rtIcone("list-checks",0,0,34,RT_TEXTO);
    rtTexto(53,0,425,30,600,RT_TEXTO,i18n("Ficção científica"));
    rtaDireita(450,0,106,29,500,RT_SUAVE,i18n("2 de 3"));
    rtCaixa(1,67,555,6,3,rtAlfa(RT_BRANCO,.23f));
    rtCaixa(1,67,370*rtEase((t-3.45f)/1.02f),6,3,RT_TEXTO);
    rtFimGrupo();
    // Perspectiva e oclusão. O título central sempre é o último a ser desenhado.
    for (int j=0;j<3;j++) {
      float h=j==0?-1:j==1?1:0;
      float s=auPouso((t-2.82f-.085f*j)/.87f),abre=auPouso((t-3.38f)/1.13f);
      float x=1328+h*(264+44*rtRampa(t,4.06f,5.78f))*abre-210*fim;
      float y=522+69*fabsf(h)+386*(1-s)+9*sinf(t*1.6f+h*.84f)+303*fim;
      auCartaz(auColecao[j],x,y,(406-50*fabsf(h))*(.83f+.17f*s),-.18f*h*abre,
               h*(.19f*abre+.05f*fim),rtLim(s*1.7f)*(1-fim));
    }
  }
}
// 4 · O percurso pelo Diário termina num cristal. As órbitas compartilham
// o centro e a perspectiva, em duas passagens para respeitar a profundidade.
static void auPerfil(float t) {
  const char *datas[]={i18n("2 dez"),i18n("5 dez"),i18n("8 dez"),i18n("12 dez"),
     i18n("17 dez"),i18n("21 dez"),i18n("26 dez")};
  float r=rtRampa(t,2.51f,3.13f),fim=rtRampa(t,5.53f,6.02f);
  auFoto("ritmo21/oppenheimer-hero.jpg",1512,422,1.028f+.051f*t,1-.95f*r);
  auVinheta(.71f);
  if (r<1) {
    auTipo(i18n("Dezembro no Diário."),114,201-112*r,1240,85,t,1-r);
    rtaVeu(0,(float[]){0,0,.51f,.87f,.74f},5);
    float inicio=116,h=1688,passo=h/6.7f,progresso=rtRampa(t,.22f,2.72f);
    rtCaixa(inicio,442,h,2,1,rtAlfa(RT_TEXTO,.23f*(1-r)));
    rtCaixa(inicio,442,h*progresso,4,2,rtAlfa(rtCor(3),1-r));
    float cursor=inicio+h*progresso;
    rtLuz(cursor,443,215,110,rtAlfa(rtCor(3),.61f*(1-r)));
    rtCaixa(cursor-6,437,12,12,6,rtAlfa(RT_TEXTO,1-r));
    for (int j=0;j<7;j++) {
      float k=auPouso((t-.25f-.121f*j)/.74f);
      float v=rtRampa(t,2.15f+.079f*j,2.91f+.071f*j);
      float x=inicio+j*passo,centro=x+95;
      float ativo=auPulso(progresso,(centro-inicio)/h,.082f);
      float a=rtLim(k*1.7f)*(1-v);
      rtCaixa(x-4,438,11,11,5.5f,rtAlfa(rtCor(3),a));
      rtTexto(x,472,168,26,600,rtAlfa(RT_TEXTO,a),datas[j]);
      auCartaz(auDiario[j],auMix(centro+242*(1-k),1350,v),713-24*ativo+96*(1-k)-213*v,
        (199+29*ativo)*(.71f+.29f*k)*(1-.76f*v),.61f*(1-k)+v*.8f,-.055f*ativo,a);
    }
  }
  if (t<2.42f) return;
  GfxAurora p={.t=t,.viagem=2*t,.velocidade=1.16f,.giro=.17f*sinf(t),
    .x=.704f,.y=.50f,.estrelas=.89f};
  gfx_aurora_estrelas(auQuadro,&p,r);
  float energia=auPulso(t,3.38f,.23f)+.54f*auPulso(t,4.84f,.25f);
  rtLuz(1348,520,1541,1280,rtAlfa(RT_RGB(235,119,32),r*(.44f+.17f*energia)));
  auTipo(i18n("Cada conquista,\num cristal."),124,366,770,88,t-3.11f,1-fim);
  float abre=auPouso((t-2.63f)/1.27f),centro=auPouso((t-2.63f)/.69f);
  for (int faixa=0;faixa<2;faixa++) {
    for (int j=0;j<5;j++) {
      float ang=j*1.2566371f+(t-3.41f)*.50f+.41f*(1-abre),longe=sinf(ang);
      if ((longe>0)!=faixa) continue;
      float z=1/(1.1f-.16f*longe);
      float x=1340+z*443*cosf(ang)*abre,y=537+z*349*sinf(ang+.28f)*abre;
      float l=(206+40*longe)*z*abre*(1-fim);
      rt3Cristal(j==1?5:j,3,x-l*.5f,y-l*.5f,l,rtLim(abre)*(.68f+.21f*longe)*(1-fim));
    }
    if (!faixa) {
      float l=536*centro*(1+.11f*energia+.96f*fim);
      float x=1340,y=531+12*cosf(t*2.48f);
      gfx_virar(-1.08f*(1-centro)+.18f*sinf(t*3),x,y,1335);
      gfx_girar(-.23f*(1-centro)+.06f*sinf(1.5f*t),x,y);
      rt3Cristal(1,t>=3.33f?4:3,x-.5f*l,y-.5f*l,l,rtLim(centro)*(1-fim));
      gfx_sem_girar(); gfx_sem_virar();
    }
  }
  auFlare(1356,491,energia*.76f,rtCor(3));
}
// 5 · A prévia emerge do fundo. O texto e a régua seguem a mesma curva.
// O pedido some antes de a legenda entrar no quadro.
static void auAjustes(const R21Quadro *q,float t) {
  float p=rtRampa(t,1.89f,2.81f),u=rtRampa(t,3.11f,4.52f),fim=rtRampa(t,5.46f,6);
  float k=rtEase(t/1.05f);
  auFoto("guia20/arrival-hero.jpg",1121,477,1.02f+.032f*t+.22f*(1-k),1-.68f*p);
  auVinheta(.47f+.38f*p);
  float pedido=1-rtRampa(t,1.84f,2.19f);
  if (pedido>0) {
    rtLuz(871,494,1970,871,rtAlfa(RT_RGB(11,16,35),.62f*pedido));
    auCentro(i18n("Descreva o que\nestá difícil."),305-122*p,83,t,pedido);
    float s=(.83f+.69f*k)*(1-.61f*p);
    rtGrupo(960-335*s+358*p,592-81*p+76*(1-k),s,pedido*rtRampa(t,.11f,.53f));
    rt0Campo(q,i18n("A legenda está muito pequena."),0,0,670,rtLim((t-.31f)/1.04f));
    rtFimGrupo();
  }
  if (t>1.84f) {
    float w=auPouso((t-1.87f)/.88f),a=rtRampa(t,2.1f,2.53f)*(1-fim);
    float x=1299-318*(1-w)+158*fim,y=537+35*(1-w);
    float s=(.23f+.80f*w+.09f*u)*(1+.95f*fim);
    gfx_virar(-1.1f*(1-w)+.5f*fim,x,y,1640);
    rtGrupo(x-482*s,y-287*s,s,a);
    rt4Legenda(0,0,964,574,u,0);
    rtContorno(0,0,964,574,25,1.6f,rtAlfa(RT_TEXTO,.24f));
    rtFimGrupo();
    gfx_sem_virar();
    auTipo(i18n("Veja antes\nde escolher."),122,299,636,87,t-2.14f,1-fim);
    float v=auEntre(t,2.55f,2.92f,5.53f,5.95f);
    char tam[16];
    snprintf(tam,sizeof tam,"%d%%",100+(int)roundf(u*4)*10);
    rtGrupo(128,603+38*(1-v),1,v);
    rtTexto(0,0,360,33,600,RT_TEXTO,i18n("Tamanho"));
    rtaDireita(383,0,154,34,700,RT_TEXTO,tam);
    float n=.23f+.58f*u;
    rtbBarra(0,92,534,10,n,RT_RGB(186,213,253),1);
    rtLuz(n*534,97,175,148,rtAlfa(RT_RGB(102,187,255),.42f*auPulso(t,3.83f,.59f)));
    rtFimGrupo();
  }
  auFlare(1377,565,auPulso(t,2.11f,.18f)*.68f,rtCor(4));
}
// 6 · A luz acompanha a cor em foco. A varredura revela a diferença de
// brilho nos dois lados do comparador do guia.
static void auDesign(float t) {
  float a=rtRampa(t,.9f,1.29f),b=rtRampa(t,1.69f,2.16f),c=rtRampa(t,2.85f,3.61f);
  float u=rtRampa(t,3.79f,4.88f),fim=rtRampa(t,5.48f,6);
  float ac=rtEase(t/.93f);
  int cor=a<.5f?0:b<.5f?1:2;
  unsigned luz=rtMistura(rtMistura(rt5Cores[0],rt5Cores[1],a),rt5Cores[2],b);
  auFoto("estreia21/telas/martian-hero.jpg",1427,379,1.04f+.028f*t+.25f*(1-ac),1-.84f*c);
  auVinheta(.91f);
  rtLuz(386+171*(a+b),598,1460,1200,rtAlfa(luz,.17f*(1-c)+.14f*c));
  if (c<1) {
    auTipo(i18n("O Nuvio nas\nsuas cores."),123,260-86*c,778,96,t,1-rtRampa(t,2.85f,3.35f));
    rtGrupo(134,587+62*(1-ac)+262*c,1.08f,rtRampa(t,.2f,.58f)*(1-c));
    rt5Paleta(0,0,cor,63,34);
    rtaTecla(0,186,0,0,528,"pipette",rt5Nome(cor),rt5Cores[cor],rt5Bases[cor],cor?RT_TINTA:RT_BRANCO);
    rtFimGrupo();
    float s=.57f+.43f*ac+.021f*t;
    float y=679-407*c;
    rtGrupo(1389-341*s,y+96*(1-ac),s,(1-c)*rtRampa(t,.11f,.52f));
    rtConter("ritmo21/martian-logo.png",0,-105,682,129,1);
    rtaTecla(341,126,1,0,500,"play",i18n("Assistir"),rt5Cores[cor],rt5Bases[cor],cor?RT_TINTA:RT_BRANCO);
    rtFimGrupo();
    auFlare(294+1089*a,645,auPulso(t,1.10f,.19f)*.46f,luz);
    auFlare(395+988*b,645,auPulso(t,1.92f,.22f)*.46f,luz);
  }
  if (t>2.81f) {
    float k=auPouso((t-2.81f)/.95f);
    float s=.49f+.51f*k+.036f*u;
    float x=1288+632*(1-k)-72*fim,y=538+171*fim;
    gfx_virar(.97f*(1-k)-.54f*fim,x,y,1510);
    rtGrupo(x-1288*s,y-529*s,s,c*(1-fim));
    rt5Comparar(u);
    rtFimGrupo();
    gfx_sem_virar();
    auTipo(i18n("Conforto para\nos seus olhos."),122,311,642,86,t-3.37f,1-fim);
    float v=auEntre(t,3.36f,3.67f,5.54f,5.92f);
    rtGrupo(127,617+27*(1-v),1,v);
    rtTexto(0,0,310,30,600,RT_TEXTO,i18n("Brilho do texto"));
    rtaDireita(330,0,238,29,500,RT_TEXTO,u>.50f?i18n("Mais claro"):i18n("Normal"));
    rtbBarra(0,83,569,10,.36f+.42f*u,rt5Cores[2],1);
    rtFimGrupo();
    auFlare(1287+479*u,553,.22f*auPulso(t,4.31f,.29f),luz);
  }
}
// 7 · Os votos saem da fileira de perfis e se acomodam no cartaz.
// O vencedor se abre em duas TVs com um único relógio.
static void auJuntos(const R21Quadro *q,float t) {
  float k=rtRampa(t,1.54f,2.19f),v=rtRampa(t,2.75f,3.31f),fim=rtRampa(t,5.55f,6);
  auFoto("guia20/interstellar-hero.jpg",1358,553,1.22f-.18f*rtEase(t/3.1f)+.016f*t,1-.82f*v);
  auVinheta(.92f-.70f*v);
  if (v<1) {
    float a=1-v;
    auTipo(i18n("Hoje quem escolhe\né a turma."),121,332-150*v,739,86,t,a);
    for (int i=0;i<3;i++) {
      int j=i==0?0:i==1?2:1;
      float h=j-1,ab=auPouso((t-.068f*i)/.89f);
      float x=1340+h*(296+118*k+479*(1-ab))-352*v;
      float y=481+61*h*h-33*k+83*v;
      float w=(286+(j==1?85:-32)*k)*(.59f+.41f*ab);
      auCartaz(auVotacao[j],x,y,w,.61f*h-.59f*(1-ab),.097f*h,
               rtLim(ab*2)*a*(j==1?1:1-.67f*k));
    }
    for (int j=0;j<3;j++) {
      float s=auPouso((t-.03f-.084f*j)/.57f);
      float p=rtRampa(t,.62f+.26f*j,1.4f+.26f*j);
      float x=auMix(203+127*j,1340+92*(j-1),p)-352*v;
      float y=auMix(684+184*(1-s),644,p)-123*sinf(p*3.141593f)+47*k;
      float l=(114-14*p)*s*(1+.11f*auPulso(t,1.39f+.26f*j,.17f));
      if (l<.1f) continue;
      if (p>0 && p<1 && !gfx_efeitos_minimos()) {
        for (int n=1;n<10;n++) {
          float f=rtLim(p-n*.022f),rastro=1-n*.09f;
          float cx=auMix(203+127*j,1340+92*(j-1),f);
          float cy=auMix(684,644,f)-123*sinf(f*3.141593f)+47*k;
          float d=9*rastro;
          rtCaixa(cx-d*.5f,cy-d*.5f,d,d,d*.5f,rtAlfa(rt5Cores[j+1],a*rastro*sinf(p*3.141593f)));
        }
      }
      rtCaixa(x-l*.51f,y-l*.51f,l*1.02f,l*1.02f,l*.51f,rtAlfa(RT_RGB(14,13,22),a*.90f));
      rtContorno(x-l*.51f,y-l*.51f,l*1.02f,l*1.02f,l*.51f,2,rtAlfa(RT_TEXTO,p*a*.54f));
      rtConter(rt6Rostos[j],x-l*.46f,y-l*.46f,l*.92f,l*.92f,a*rtLim(s*2));
    }
    rtGrupo(1340,847+44*(1-k),1,auEntre(t,.27f,.58f,2.79f,3.13f));
    rtaTecla(0,0,1,0,663,k<.64f?"vote":"trophy",
             k<.64f?i18n("Votação aberta"):i18n("Interestelar venceu"),
             k<.64f?0:rt5Cores[4],k<.64f?(q->opaco?RT_FUNDO:0):rt5Bases[4],k<.64f?RT_TEXTO:RT_TINTA);
    rtFimGrupo();
  }
  if (t<2.76f) return;
  int tocar=t<4.16f || t>=5.43f;
  float batida=auPulso(t,4.18f,.19f)+auPulso(t,5.46f,.17f);
  char codigo[16];
  int seg=rtbPosicao(q,3858+(t>=4.08f),codigo);
  auCentro(i18n("Uma pausa para todos."),171,80,t-3.06f,1-fim);
  for (int j=0;j<2;j++) {
    float h=j?1:-1,ab=auPouso((t-2.77f)/.85f);
    float x=960+428*h*ab,y=576+384*fim;
    float s=(.27f+.73f*ab)*(1+.031f*batida)*(1-.32f*fim);
    gfx_virar(h*1.35f*(1-ab),x,y,1548);
    rtGrupo(x-(531+856*j)*s,y-568*s,s,v*(1-fim));
    rt6Televisao(j,tocar,codigo,seg/6960.f);
    rtFimGrupo();
    gfx_sem_virar();
    float r=48+75*rtRampa(t,4.14f,4.66f);
    rtContorno(x-r,y-r,2*r,2*r,r,3,rtAlfa(RT_TEXTO,auEntre(t,4.15f,4.27f,4.31f,4.61f)*.71f));
  }
}
// O símbolo sai da cena do telefone e pousa no centro do mural. A partir
// daqui as mesmas peças do mural fazem tanto a animação quanto a leitura.
static void auFinal(const R21Quadro *q,float cena) {
  R21Quadro mural=*q;
  mural.tela=RT_MURAL; mural.foco=RT_EXPLORAR; mural.anterior=-1;
  mural.tempoFoco=1; mural.tempoTela=3;
  if (cena>=5.36f) {
    int antes=rtBloqueado;
    rtBloqueado=antes || !rtMuralPronto(q);
    rtMural(&mural);
    rtBloqueado=antes;
    return;
  }
  float t=cena;
  if (cena>4.2f) {
    float u=rtLim((cena-4.2f)/1.08f);
    t=4.2f+1.8f*u*(.6f+u*(1.8f-1.4f*u));
  }
  float e=rtRampa(t,3.64f,4.22f),s=rtEase((t-3.74f)/.96f);
  float abre=rtRampa(t,4.22f,4.94f);
  float luz=auPulso(t,4.00f,.22f),noite=rtRampa(cena,4.56f,5.06f);
  GfxAurora p={.t=t+3.2f,.viagem=3+.27f*t,.velocidade=.27f,.x=.50f+.214f*(1-s),
    .y=.5f-.054f*abre,.giro=-.16f+.21f*e,.intensidade=.88f,.luz=.12f+.76f*luz,
    .acento=-.35f,.estrelas=.83f};
  auImpulso(&p,t,3.39f,4.52f,5.41f);
  auCortina(p,e);
  if (noite>0) rtCaixa(0,0,1920,1080,0,rtAlfa(RT_RGB(6,7,9),.97f*noite));
  float lado=(67+474*s-276*abre)*(1-(1-108.f/265)*noite);
  float x=960+409*(1-s)-((1-noite)*255+174*noite)*abre;
  float y=540-95*abre*noite;
  float alfa=rtRampa(t,3.73f,3.98f);
  float pouso=rtRampa(cena,5.04f,5.32f);
  auVidro(x,y,lado,-1.25f*(1-s)+.19f*sinf(3.141593f*abre),.37f*(1-s),(t-4.28f)*1.79f,alfa);
  auFlare(x,y,.47f*luz,RT_RGB(95,145,255));
#if defined(NV_SHOT_HOOKS)
  // A exportação web usa só a câmera e desenha os rótulos da própria grade.
  if (rtSemComandos && SDL_getenv("NV_AURORA_FUNDO")) return;
#endif
  if (pouso>0) {
    rtGrupo(0,0,1,pouso);
    rtCaixa(0,0,1920,1080,0,RT_RGB(6,7,9));
    if (!q->contraste && !q->opaco)
      rtLuz(975,445,2010,1580,rtAlfa(RT_RGB(66,59,135),.102f));
    if (!q->contraste && !q->opaco)
      rtLuz(972,445,958,480,rtAlfa(RT_RGB(57,73,155),.23f));
    rtMarca(732,391,108,1);
    rtFimGrupo();
  }
  if (abre>0) {
    // Um único título, na mesma fonte e âncora da tela que recebe o foco.
    float z=(.61f+.37f*abre-.38f*noite)/.6f;
    rtGrupo(x+lado*.5f+6-2*noite,y-44*z,z,rtRampa(abre,.18f,1));
    rtTexto(0,0,344,72,700,RT_BRANCO,i18n("Nuvio 2.1"));
    rtFimGrupo();
  }
  if (cena<4.3f) return;
  int antes=rtBloqueado;
  rtBloqueado=1;
  float onda=(cena-4.32f)*2.28f;
  for (int i=0;i<mural.numDestaques;i++) rtmBloco(&mural,i,-1,onda);
  float comandos=rtRampa(cena,4.96f,5.35f);
  if (comandos>0) {
    rtGrupo(0,24*(1-comandos),1,comandos);
    rtmRodape(&mural,-1);
    rtFimGrupo();
  }
  rtBloqueado=antes;
}
// 8 · O mesmo telefone passa do pareamento ao controle. O acorde final
// devolve o símbolo ao centro onde o mural abre, sem obrigar outra ação.
static void auCompanion(const R21Quadro *q,float t) {
  float k=auPouso(t/.82f),ok=rtRampa(t,.76f,1.21f);
  float v=rtRampa(t,1.69f,2.15f),fim=rtRampa(t,3.57f,4.22f);
  float pausa=auPulso(t,2.83f,.22f);
  if (fim<1) {
    auFoto("guia20/arrival-hero.jpg",1402,505,1.23f-.042f*t,.25f+.64f*v);
    auVinheta(.96f);
    rtLuz(1367,541,1400,1267,rtAlfa(RT_RGB(64,135,241),.48f-.23f*v));
    if (v<1) {
      auTipo(i18n("Seu celular e a TV,\nconectados."),122,315-109*v,921,97,t,1-rtRampa(t,1.67f,1.99f));
      rtGrupo(130,647+41*(1-ok),1.13f,auEntre(t,.19f,.44f,1.71f,2.05f));
      if (ok<.56f) {
        rtTexto(0,-27,530,31,500,RT_SUAVE,i18n("Código da TV"));
        rt7Codigo(0,14,201,54,10);
      } else rtaTecla(0,22,0,0,625,"circle-check",i18n("Celular conectado"),
                     rt5Cores[3],rt5Bases[3],RT_TINTA);
      rtFimGrupo();
    }
    if (v>0) {
      auTipo(i18n("O controle já\nestá na sua mão."),122,326,922,97,t-2.04f,1-fim);
      rtGrupo(127,630,1.23f,v*(1-fim));
      rtaTecla(0,33,0,0,674,t<2.85f?"pause":"play",t<2.85f?i18n("Reproduzindo"):i18n("Em pausa"),
               RT_TEXTO,RT_TEXTO,RT_TINTA);
      rtFimGrupo();
    }
    char codigo[16];
    int seg=rtbPosicao(q,3858+(t>=2.69f),codigo);
    float x=1374+627*(1-k)-61*v,y=538+17*sinf(2.4f*t);
    float s=(.47f+.63f*k+.10f*v)*(1-.65f*fim);
    gfx_virar(-1.36f*(1-k)+.16f*sinf(2.61f*t)-1.32f*fim,x,y,1750);
    gfx_girar(.22f*(1-k)-.044f*sinf(1.83f*t),x,y);
    rtGrupo(x-178*s,y-359*s,s,rtLim(k*1.5f)*(1-fim));
    rt7Aparelho(ok>.5f);
    if (v<1) {
      rtGrupo(0,-47*v,1,1-v);
      rt7Pareamento(ok);
      rtFimGrupo();
    }
    if (v>0) {
      rtGrupo(0,87*(1-v),1,v);
      rt7Controle(t>=2.85f,0,pausa,codigo,seg/6960.f);
      rtFimGrupo();
    }
    rtFimGrupo();
    gfx_sem_girar(); gfx_sem_virar();
    auFlare(x,y+174*s,pausa*.32f,rtCor(7));
  }
  if (t>3.56f) auFinal(q,t);
}
static void auFilme(const R21Quadro *q) {
  int cursor=q->pausado || (ponteiro_ativo() && (ponteiro_y()<122 || ponteiro_y()>897));
  auPreparar(q,q->tempoCap*.5f);
  if (rtIntroducao(q)) auAbertura(q);
  else {
    float t=q->tempoCap*.5f;
    switch (q->cap) {
    case 0: auSense(q,t); break;
    case 1: auEsporte(q,t); break;
    case 2: auBiblioteca(t); break;
    case 3: auPerfil(t); break;
    case 4: auAjustes(q,t); break;
    case 5: auDesign(t); break;
    case 6: auJuntos(q,t); break;
    case 7: auCompanion(q,t); break;
    }
    if (q->cap==7 && t>=3.58f && !q->pausado && !q->ilha) {
      auIdentidade(q,t);
      if (!rtMuralPronto(q)) rtAlvo(RT_PAUSA,0,127,1920,761);
      return;
    }
    auTravessia(q,t);
    if (!cursor && q->foco!=RT_SOM) auIdentidade(q,t);
  }
#if defined(NV_SHOT_HOOKS)
  if (rtSemComandos) return;
#endif
  if (q->ilha) return;
  int aviso=q->tempo<2.18f;
  if (cursor || aviso || q->foco==RT_SOM) {
    float a=cursor || q->foco==RT_SOM?1:1-rtRampa(q->tempo,1.72f,2.18f);
    rtGrupo(0,0,1,a);
    rtDegrade(0,834,1920,246,0,0,rtAlfa(RT_PRETO,0),rtAlfa(RT_PRETO,q->pausado?.94f:.64f));
    if (q->pausado && !rtIntroducao(q)) rtTituloCap(q);
    rtTransportar(q);
    if (cursor || q->foco==RT_SOM) rtCabecalho(q);
    rtFimGrupo();
  }
  rtAlvo(RT_PAUSA,0,127,1920,761);
}
