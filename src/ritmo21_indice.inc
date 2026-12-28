// Índice do guia 2.1. A prévia segue a capa escolhida mesmo quando o foco
// desce a Experimentar. Só o controlador altera o capítulo e marca a sessão.
static const char *rtiResumo(int cap) {
  switch (cap) {
    case 0: return i18n("Peça uma fileira de suspense. O Sense usa seu catálogo e você pode desfazer o pedido.");
    case 1: return i18n("Siga seu time e receba um lembrete. O Guia mostra onde assistir entre os seus canais.");
    case 2: return i18n("Salvou o mesmo filme no Trakt e no Simkl? Uma só capa reúne as duas origens.");
    case 3: return i18n("Reviva suas sessões no Diário. Siga uma Jornada e descubra como ganhar o próximo cristal.");
    case 4: return i18n("Legenda pequena? Peça ajuda ao Sense e veja a diferença na cena antes de escolher.");
    case 5: return i18n("Escolha uma cor de destaque. Compare o estilo de foco e o brilho do texto na própria cena.");
    case 6: return i18n("Escolham o filme pelo celular. Quando alguém pausa, a cena para nas duas casas.");
    default: return i18n("Digite no celular e veja os resultados na TV. Durante o filme, pause ou volte dez segundos.");
  }
}

static const char *rtiAcao(int cap) {
  switch (cap) {
    case 0: return i18n("Criar uma fileira");
    case 1: return i18n("Trocar o quadro principal");
    case 2: return i18n("Filtrar por origem");
    case 3: return i18n("Explorar os cristais");
    case 4: return i18n("Aumentar a legenda");
    case 5: return i18n("Calibrar as cores");
    case 6: return i18n("Pausar a sala");
    default: return i18n("Controlar a TV");
  }
}

static void rtiArgumento(const R21Quadro *q, float t) {
  int i = q->cap;
  char capitulo[128], meta[320];
  int visto = q->visto & (1<<i);
  const char *duracao = q->manual ? i18n("3 passos") : i18n("12 s");
  unsigned cor = q->contraste ? RT_BRANCO : rtCor(i);
  snprintf(capitulo,sizeof capitulo,i18n("Capítulo %d de %d"),q->pos+1,q->n);
  snprintf(meta,sizeof meta,"%s    ·    %s%s%s",capitulo,duracao,
           visto ? "    ·    " : "",visto ? i18n("Visto") : "");
  rtGrupo(118,192+6*(1-rtEase(t/.33f)),1,1);
  if (!i) rtConter("ritmo21/fluxo-5.png",0,2,34,34,1);
  else rtIcone(rtIconeCap(i),0,2,34,cor);
  rtTexto(50,4,690,26,600,cor,meta);
  rtTexto(-4,65,830,i==1 ? 75 : i==7 ? 85 : 91,700,RT_TEXTO,rtNome(i));
  rtParagrafo(0,195,671,33,400,q->contraste ? RT_BRANCO : RT_RGB(226,225,231),rtiResumo(i),5,0);
  rtFimGrupo();
}

// A retirada do Guia de TV mantém os IDs e o tamanho das demais capas.
static void rtiCartao(const R21Quadro *q, int pos) {
  int i = q->ordem[pos], id = RT_CENA+i, ativo = i==q->cap, foco = q->foco==id;
  float x = 115+107*(8-q->n)+214*pos;
  float p = q->reduzido ? 1 : rtEase((q->tempoTela-.025f*pos)/.425f);
  float g = q->reduzido ? 0 : rtFoco(q,id);
  rtGrupo(x,678+12*(1-p)-2*g,1,.78f+.22f*p);
  float y = -4*(q->reduzido ? foco : g);
  if (ativo) rtSombra(0,y,192,128,17,.61f);
  rtMini(i,0,y,192,128,17,1);
  if (!ativo) rtCaixa(0,y,192,128,17,rtAlfa(RT_FUNDO,q->contraste ? .38f : .21f));
  if (ativo) rtContorno(-6,y-6,204,140,23,foco ? 4 : 2,foco ? RT_BRANCO : rtCor(i));
  if (q->visto & (1<<i)) {
    rtCaixa(10,y+10,35,35,18,rtAlfa(RT_RGB(9,10,15),.85f));
    rtIcone("check",17,y+17,21,RT_BRANCO);
  }
  if (foco) {
    rtSombra(140,y+77,40,40,20,.57f);
    rtCaixa(140,y+77,40,40,20,RT_RGB(251,251,254));
    rtIcone("play",151,y+87,20,RT_TINTA);
  }
  rtCentro(-4,151,200,25,ativo ? 700 : 500,ativo || q->contraste ? RT_BRANCO : RT_SUAVE,rtCurto(i));
  rtFimGrupo();
  rtAlvo(id,x-8,666,208,204);
}

static void rtiDica(const R21Quadro *q, float inicio) {
  if (q->foco!=RT_TESTAR && q->foco!=RT_CENA+q->cap) return;
  const char *dica = q->foco==RT_TESTAR ? rtiAcao(q->cap) :
                     (q->visto & (1<<q->cap)) ? i18n("Rever capítulo") : i18n("Ver capítulo");
  float largura = fminf(1805-inicio-77,ceilf(rtLargura(dica,25,500))+5);
  if (largura<=0) return;
  float x = 1805-largura-77;
  rtContorno(x,934,57,37,10,1.5f,rtAlfa(RT_BRANCO,.66f));
  rtCentro(x+2,940,53,20,700,RT_TEXTO,i18n("OK"));
  rtTexto(x+77,937,largura,25,500,RT_TEXTO,dica);
}

// Peças em comum com o filme. As prévias são ilustrativas, sem alvos internos.
static void rtaVeu(int, const float *, int);
static void rtaCartaz(const char *, float, float, float, float, float, int, float);
static void rt0Campo(const R21Quadro *, const char *, float, float, float, float);
static void rt1Escudo(int, float, float, float);
static void rt3Cristal(int, int, float, float, float, float);
static void rt4Legenda(float, float, float, float, float, int);
static void rt5Paleta(float, float, int, float, float);
static void rt7BuscaTV(float, float, float, float);
static void rt7CelularBusca(float, float, float, float);
static void rtbBarra(float, float, float, float, float, unsigned, int);
static float rtaTecla(float, float, int, int, float, const char *, const char *,
                      unsigned, unsigned, unsigned);

// O véu horizontal protege a leitura. No capítulo Juntos, a foto começa mais
// à direita para deixar as duas salas visíveis no mesmo enquadramento.
static void rtiFundo(int cap, int contraste) {
  static const struct { const char *arte; float opacidade; unsigned cor; float luz; } fundo[] = {
    {NULL,                0,     RT_RGB(120,86,239),.27f},
    {"esportes/soccer-high.jpg",   .79f,  RT_RGB(54,124,85), .08f},
    {"guia20/past-lives-hero.jpg",.23f, RT_RGB(158,100,85),.18f},
    {NULL,                0,     RT_RGB(174,101,28),.28f},
    {"ritmo21/veil-manage.png",   .67f,  RT_RGB(78,135,205),.12f},
    {"estreia21/telas/martian-hero.jpg",  .59f,  RT_RGB(210,114,144),.095f},
    {"ajustes/tour/juntos.jpg",        .92f,  RT_RGB(219,131,80),.04f},
    {"guia20/arrival-hero.jpg",  .34f,  RT_RGB(66,110,186),.18f}
  };
  unsigned preto = RT_RGB(7,8,10);
  rtCaixa(0,0,1920,1080,0,preto);
  if (fundo[cap].arte) {
    int juntos = cap==6;
    rtFoto(fundo[cap].arte,juntos ? 739 : 260,juntos ? -67 : -190,
           juntos ? 1320 : 1760,juntos ? 742.5f : 990,0,fundo[cap].opacidade);
    static const float normal[] = {1,1,.82f,.06f,.06f};
    static const float salas[] = {1,1,1,1,1,.7f,.16f,.07f,.06f,.06f,.03f};
    static const float vertical[] = {.33f,0,.04f,.74f,1,1,1};
    rtaVeu(1,juntos ? salas : normal,juntos ? 11 : 5);
    rtaVeu(0,vertical,7);
  }
  rtLuz(1397,321,1961,1263,rtAlfa(fundo[cap].cor,fundo[cap].luz));
  if (contraste) rtCaixa(0,0,1920,1080,0,rtAlfa(preto,.72f));
}

static void rtiSense(const R21Quadro *q, float t) {
  float h = rtEase((t-.08f)/1.05f), k = rtRampa(t,.15f,1.47f);
  float onda = .94f+.06f*h, lado = 189*(.92f+.08f*h);
  rtLuz(1381,278,833,672,rtAlfa(RT_RGB(94,86,229),.15f));
  rtLuz(1619,294,598,495,rtAlfa(RT_RGB(230,84,172),.1f));
  rtConter("ritmo21/fibra.png",1399-661*onda,274.5f-219.5f*onda,1322*onda,439*onda,.92f);
  rtConter("ritmo21/fluxo-5.png",1379.5f-lado*.5f,276.5f-lado*.5f+9*(1-h),lado,lado,1);
  rt0Campo(q,i18n("Crie uma fileira de suspense na Home."),1028,414,714,k);
}

static void rtiPartida(float t) {
  float k = rtRampa(t,.86f,1.31f), escala = 1+.18f*k*(1-k);
  const char *texto = k<.52f ? i18n("Seguir partida") : i18n("Lembrete ativado");
  rtGrupo(956,147+14*(1-rtEase(t/.8f)),1,1);
  rtCentro(0,3,831,27,600,RT_TEXTO,i18n("Sábado   ·   20h"));
  rt1Escudo(0,119,66,146);
  rt1Escudo(1,566,66,146);
  rtCentro(313,104,205,57,500,RT_TEXTO,"×");
  rtCentro(25,237,334,36,700,RT_TEXTO,i18n("Aurora"));
  rtCentro(471,237,334,36,700,RT_TEXTO,i18n("Maré"));
  rtGrupo(412,355,escala,1);
  rtaTecla(0,0,1,0,490,k<.52f ? "bell-plus" : "bell-ring",texto,
           RT_RGB(247,246,243),RT_RGB(234,233,229),RT_TINTA);
  rtFimGrupo();
  rtFimGrupo();
}

static void rtiBiblioteca(float t) {
  float k = rtEase((t-.2f)/1.28f), d = 1-k;
  rtLuz(1380,326,929,699,rtAlfa(RT_RGB(185,91,49),.11f));
  for (int j=0;j<2;j++) {
    if (!j && d<=0) continue;
    float x = 1243.5f+(j ? 193 : -193)*d, y = 120+31*d;
    if (d>0) gfx_girar((j ? 1 : -1)*.15707963f*d,x+136.5f,y+205);
    rtaCartaz("guia20/past-lives-poster.jpg",x,y,273,1,j ? 1 : d,0,0);
    if (d>0) gfx_sem_girar();
  }
  for (int j=0;j<2;j++) {
    float w = j ? 177 : 173;
    rtGrupo(j ? 1610+16*d : 966-16*d,298,1,.4f+.6f*k);
    rtSombra(0,0,w,62,31,.4f);
    rtCaixa(0,0,w,62,31,RT_RGB(23,24,30));
    rtContorno(0,0,w,62,31,1,rtAlfa(RT_BRANCO,.15f));
    if (j) rtCaixa(17,13,36,36,10,RT_TEXTO);
    rtConter(j ? "ajustes/marcas/simkl.png" : "marcas/trakt.png",16,12,38,38,1);
    rtCentro(56,16,w-68,25,700,RT_TEXTO,j ? i18n("Simkl") : i18n("Trakt"));
    rtFimGrupo();
  }
  rtCentro(1175,550,410,29,600,rtAlfa(RT_TEXTO,k),i18n("Vidas Passadas"));
}

static void rtiPerfil(float t) {
  static const struct { int id,x,y,lado; } cristais[] = {
    {0,1046,171,143},{2,1226,68,96},{5,1502,98,156},{4,1562,313,218},{3,1000,329,188}
  };
  float k = rtEase(t/1.37f), margem = 526*.065f*(1-k);
  rtLuz(1380,288,951,622,rtAlfa(RT_RGB(229,140,53),.19f));
  for (int j=0;j<5;j++) {
    float a = .55f*rtEase((t-.05f-j*.056f)/(.77f+j*.029f));
    rt3Cristal(cristais[j].id,3,cristais[j].x,cristais[j].y+19*(1-k),cristais[j].lado,a);
  }
  if (k<1) rt3Cristal(1,3,1118,48,526,1-k);
  rt3Cristal(1,4,1118+margem,48+margem,526-2*margem,k);
  rtCentro(1076,509,610,34,700,RT_TEXTO,i18n("De ponta a ponta"));
  rtCentro(1025,558,710,25,500,RT_RGB(245,220,199),i18n("Veja todos os longas de um diretor."));
}

static void rtiAjustes(float t) {
  float k = rtEase((t-.65f)/1.18f);
  char percentual[16];
  snprintf(percentual,sizeof percentual,"%d%%",100+10*(int)roundf(k*4));
  rt4Legenda(1007,115,737,393,k,0);
  rtTexto(1007,539,608,26,600,RT_TEXTO,i18n("Tamanho da legenda"));
  float w = fminf(108,ceilf(rtLargura(percentual,27,600))+1);
  rtTexto(1743-w,538,w,27,600,RT_TEXTO,percentual);
  rtbBarra(1016,595,719,10,.17f+.61f*k,RT_RGB(189,218,255),1);
}

static void rtiDesign(float t) {
  int lavanda = rtRampa(t,.6f,1.04f)>=.5f;
  rtGrupo(1023,151+13*(1-rtEase((t-.04f)/.96f)),1,1);
  rtSombra(0,0,710,396,24,.45f);
  rtFoto("estreia21/telas/martian-hero.jpg",0,0,710,396,24,1);
  rtDegrade(0,0,710,198,24,0,rtAlfa(RT_PRETO,.08f),rtAlfa(RT_PRETO,0));
  rtDegrade(0,198,710,198,24,0,rtAlfa(RT_FUNDO,0),rtAlfa(RT_FUNDO,.8f));
  rtContorno(0,0,710,396,24,1,rtAlfa(RT_BRANCO,.1f));
  rtConter("ritmo21/martian-logo.png",100,102,510,80,1);
  rtaTecla(352,259,1,1,452,"play",i18n("Assistir"),
           lavanda ? RT_RGB(199,187,240) : RT_RGB(172,66,119),
           lavanda ? RT_RGB(185,174,223) : RT_RGB(158,53,108),
           lavanda ? RT_TINTA : RT_BRANCO);
  rtFimGrupo();
  rtSombra(1128,499,500,110,55,.45f);
  rtCaixa(1128,499,500,110,55,RT_RGB(16,17,22));
  rtContorno(1128,499,500,110,55,1,rtAlfa(RT_BRANCO,.16f));
  rt5Paleta(1166,525,lavanda ? 2 : 0,57,34);
}

static void rtiJuntos(const R21Quadro *q, float t) {
  int entrando = rtRampa(t,.91f,1.45f)<.51f;
  rtGrupo(1022,389+24*(1-rtEase((t-.08f)/.81f)),1,1);
  rtSombra(0,0,718,166,33,.57f);
  rtCaixa(0,0,718,166,33,rtAlfa(RT_RGB(11,12,18),q->opaco || q->contraste ? 1 : .92f));
  rtContorno(0,0,718,166,33,1,rtAlfa(RT_BRANCO,.16f));
  for (int j=0;j<2;j++) {
    int pendente = j && entrando;
    float x = 344*j;
    rtConter(j ? "ritmo21/studio-3.png" : "ritmo21/studio-5.png",42+x,28,107,107,1);
    rtTexto(166+x,41,177,31,700,RT_TEXTO,j ? "Bia" : "Lia");
    rtTexto(166+x,88,177,24,500,pendente ? RT_SUAVE : RT_RGB(156,239,194),
            pendente ? i18n("Entrando…") : i18n("Na sala"));
  }
  rtCaixa(358,31,1,104,0,rtAlfa(RT_BRANCO,.14f));
  rtFimGrupo();
}

static void rtiCompanion(float t) {
  // Os dois campos recebem a mesma fração, inclusive nas traduções.
  float k = rtRampa(t,.31f,1.56f), digitado = rtRampa(5.03f+k*1.72f,5.02f,6.73f);
  float revelado = rtRampa(t,1.2f,1.63f);
  rtLuz(1357,364,1052,568,rtAlfa(RT_RGB(86,138,186),.13f));
  rt7BuscaTV(944,245,570,digitado);
  if (revelado>0) {
    rtGrupo(944,351+12*(1-k),1,revelado);
    rtSombra(0,0,274,154,19,.45f);
    rtFoto("guia20/arrival-hero.jpg",0,0,274,154,19,1);
    rtContorno(0,0,274,154,19,1,rtAlfa(RT_BRANCO,.1f));
    rtTexto(306,37,265,35,700,RT_TEXTO,i18n("A Chegada"));
    rtTexto(307,95,263,25,500,RT_SUAVE,i18n("Filme   ·   2016"));
    rtFimGrupo();
  }
  rt7CelularBusca(1548,121,.714f,digitado);
}

static void rtiPrevia(const R21Quadro *q, int cap, float t, float dx, float alfa) {
  if (alfa<=0) return;
  rtGrupo(dx,12*(1-rtEase(t/.76f)),1,alfa);
  switch (cap) {
    case 0: rtiSense(q,t); break;
    case 1: rtiPartida(t); break;
    case 2: rtiBiblioteca(t); break;
    case 3: rtiPerfil(t); break;
    case 4: rtiAjustes(t); break;
    case 5: rtiDesign(t); break;
    case 6: rtiJuntos(q,t); break;
    case 7: rtiCompanion(t); break;
  }
  rtFimGrupo();
}

static void rtiRodape(const R21Quadro *q) {
  char mais[128];
  snprintf(mais,sizeof mais,i18n("Mais %d destaques"),q->numDestaques);
  const struct { int id; const char *icone, *nome; } acoes[] = {
    {RT_TESTAR,"sparkles",i18n("Experimentar")},
    {RT_EXPLORAR,"grid-2x2",mais},
    {RT_VOLTAR,"corner-up-left",i18n("Voltar")},
    {RT_SAIR,"check",i18n("Concluir")}
  };
  float x = 112;
  for (int j=0;j<4;j++) {
    float w = fminf(288,ceilf(rtLargura(acoes[j].nome,22,600))+80);
    rtBotao(q,acoes[j].id,x,925,w,56,acoes[j].icone,acoes[j].nome,rtCor(q->cap));
    x += w+12;
  }
  rtiDica(q,x+24);
}

static void rtIndice(const R21Quadro *q) {
  float t = q->reduzido ? 12 : q->tempoCap;
  int anterior = q->anterior-RT_CENA;
  int troca = q->foco==RT_CENA+q->cap && anterior>=0 && anterior<8 &&
              anterior!=q->cap && t<.33f && q->tempoFoco<.33f;
  if (troca && anterior==1 && !q->temTv) troca = 0;
  float p = troca ? rtEase(t/.33f) : 1;
  float sentido = ((q->cap-anterior+8)%8)<5 ? 1 : -1;
  if (troca) rtiFundo(anterior,q->contraste);
  rtGrupo(0,0,1,p);
  rtiFundo(q->cap,q->contraste);
  rtFimGrupo();
  if (troca) rtiPrevia(q,anterior,12,-21*sentido*p,1-p);
  rtiPrevia(q,q->cap,t,21*sentido*(1-p),p);
  rtiArgumento(q,t);
  for (int pos=0;pos<q->n;pos++) rtiCartao(q,pos);
  rtiRodape(q);
}
