// Fluxo 00 · Ritmo 21. Capítulos 1 a 4 do Estudo 2.1, pp. 6–9.
// Os desenhos também alimentam as demonstrações. Não alteram o perfil da TV.
static const unsigned rtaPapel = RT_RGB(243,242,239);
static const unsigned rtaNoite = RT_RGB(7,8,10);

static float rtaTempo(const R21Quadro *q, int passoDemo) {
    if (q->tela == RT_DEMO) return 4.f * passoDemo + 3.2f;
    if (q->reduzido || q->manual) return 4.f * q->passo + 3.2f;
    return q->tempoCap;
}

static float rtaEntrada(float t, float inicio, float duracao) {
    return rtEase((t - inicio) / duracao);
}

static float rtaTeste(const R21Quadro *q) {
    return q->reduzido ? 1.f : rtaEntrada(q->tempoDemo, 0, .53f);
}

// O texto sai antes da troca de arte. Cada ato aberto aqui fecha com rtFimGrupo.
static int rtaAto(float a, float b, int passo, float escala) {
    const float peso[] = {1-a, a*(1-b), b};
    const float dy[] = {-a, 1-a-b, 1-b};
    float alfa = rtRampa(peso[passo], .28f, .96f);
    if (alfa <= 0) return 0;
    rtGrupo(960*(1-escala), 540*(1-escala) + 14*dy[passo], escala, alfa);
    return 1;
}

// Paradas equidistantes do véu horizontal/vertical do estudo.
static void rtaVeu(int horizontal, const float *paradas, int n) {
    float passo = (horizontal ? 1920.f : 1080.f) / (n-1);
    for (int i=1; i<n; ++i) {
        if (paradas[i-1] <= 0 && paradas[i] <= 0) continue;
        float x = horizontal ? (i-1)*passo : 0;
        float y = horizontal ? 0 : (i-1)*passo;
        rtDegrade(x, y, horizontal ? passo : 1920, horizontal ? 1080 : passo, 0,
                  horizontal, rtAlfa(rtaNoite, paradas[i-1]), rtAlfa(rtaNoite, paradas[i]));
    }
}

static void rtaFundo(const R21Quadro *q, const char *foto,
                     float x, float y, float w, float h, float alfa,
                     const float *horizontal, int nh, const float *vertical, int nv) {
    rtFoto(foto, x, y, w, h, 0, alfa);
    rtaVeu(1, horizontal, nh);
    rtaVeu(0, vertical, nv);
    if (q->contraste) rtCaixa(0,0,1920,1080,0,rtAlfa(RT_PRETO,.52f));
}

static void rtaNarrativa(float x, float y, float w, float z, const char *titulo,
                         float largura, const char *texto, int maxLinhas) {
    int linhas = strchr(titulo,'\n') ? 2 : 1;
    if (linhas == 1) rtTexto(x-3,y,w,z,700,RT_TEXTO,titulo);
    else rtParagrafo(x-3,y,w,z,700,RT_TEXTO,titulo,2,0);
    rtParagrafo(x,y+linhas*z*1.05f+26,largura,30,400,RT_SUAVE,texto,maxLinhas,0);
}

static void rtaHistoria(float x, float y, float w, float z, const char *titulo,
                        float largura, const char *texto) {
    rtaNarrativa(x,y,w,z,titulo,largura,texto,3);
}

static void rtaDireita(float x, float y, float w, float z, int peso,
                       unsigned cor, const char *texto) {
    float largura = fminf(w,ceilf(rtLargura(texto,z,peso))+1);
    rtTexto(x+w-largura,y,largura,z,peso,cor,texto);
}

// Réplicas sem alvo de toque dos botões que aparecem dentro da ilustração.
// As ações reais ficam no transporte do filme ou do teste.
static float rtaTecla(float x, float cy, int centro, int fina, float limite,
                      const char *icone, const char *nome, unsigned topo,
                      unsigned base, unsigned texto) {
    int ativa = topo != 0;
    float h = (fina ? 44 : 56) + (ativa ? 4 : 0);
    float z = fina ? 20 : 22, lado = fina ? 19 : 22, gap = fina ? 8 : 10;
    float margem = (fina ? 16 : 22) + (ativa ? (fina ? 3 : 4) : 0);
    float corpo = 2*margem + (fina ? 2 : 4) + gap + lado;
    float w = fminf(limite,ceilf(corpo+rtLargura(nome,z,600)));
    if (centro) x -= w*.5f;
    float y = cy-h*.5f-(ativa ? 2.5f : 0);
    if (ativa) {
        rtSombra(x,y,w,h,h*.5f,.55f);
        rtDegrade(x,y,w,h,h*.5f,0,topo,base);
    } else {
        rtCaixa(x,y,w,h,h*.5f,base ? base : rtAlfa(RT_RGB(5,6,8),.3f));
        rtCaixa(x,y,w,h,h*.5f,rtAlfa(RT_BRANCO,.1f));
    }
    rtContorno(x,y,w,h,h*.5f,1,rtAlfa(RT_BRANCO,ativa ? .20f : .13f));
    rtIcone(icone,x+margem,y+(h-lado)*.5f,lado,texto);
    rtTexto(x+margem+lado+gap,y+(h-z*1.22f)*.5f,w-corpo+2,z,600,texto,nome);
    return w;
}

enum { RTA_VIDRO, RTA_BRANCO, RTA_JADE, RTA_FINO };
static float rtaChave(const R21Quadro *q, float x, float cy, const char *icone,
                      const char *texto, int material, int central, float escala) {
    unsigned topo = 0, base = q->opaco || q->contraste ? RT_RGB(39,40,47) : 0;
    if (material == RTA_JADE) {
        topo = RT_RGB(160,233,201);
        base = RT_RGB(147,220,188);
    } else if (material == RTA_BRANCO) {
        topo = RT_RGB(247,246,243);
        base = RT_RGB(234,233,229);
    }
    rtGrupo(x,cy,escala,1);
    float w = rtaTecla(topo ? -4 : 0,0,central,material == RTA_FINO,
                       central ? 470 : 332,icone,texto,topo,base,topo ? RT_RGB(21,22,26) : rtaPapel);
    rtFimGrupo();
    return w;
}

static void rtaVisto(float w) {
    rtCaixa(w-46,10,36,36,18,rtAlfa(RT_RGB(11,12,14),.72f));
    rtIcone("check",w-38,18,20,rtaPapel);
}

static void rtaCartaz(const char *arte, float x, float y, float w, float escala,
                      float alfa, int visto, float andamento) {
    if (alfa <= 0) return;
    float h = roundf(w*1.5f);
    rtGrupo(x+(1-escala)*w*.5f,y+(1-escala)*h*.5f,escala,alfa);
    rtSombra(0,0,w,h,16,.47f);
    rtFoto(arte,0,0,w,h,16,1);
    if (visto) rtaVisto(w);
    if (andamento > 0) {
        rtCaixa(12,h-17,w-24,5,2.5f,rtAlfa(RT_BRANCO,.28f));
        rtCaixa(12,h-17,(w-24)*andamento,5,2.5f,rtaPapel);
    }
    rtFimGrupo();
}

// 01 · Sense. O recorte avança por caracteres completos, inclusive nas traduções.
static void rtaDigitar(char *destino, size_t capacidade, const char *frase, float parte) {
    if (!capacidade) return;
    size_t total = 0, bytes = 0;
    for (const unsigned char *p=(const unsigned char *)frase; *p; ++p)
        if ((*p & 192) != 128) ++total;
    size_t letras = (size_t)(rtLim(parte)*total);
    while (frase[bytes] && letras) {
        size_t fim = bytes+1;
        while (((unsigned char)frase[fim] & 192) == 128) ++fim;
        if (fim >= capacidade) break;
        bytes = fim;
        --letras;
    }
    memcpy(destino,frase,bytes);
    destino[bytes] = 0;
}

static void rt0Campo(const R21Quadro *q, const char *pedido, float x, float y,
                     float w, float f) {
    int pronto = f >= .962f;
    char trecho[512];
    if (!pronto) {
        rtaDigitar(trecho,sizeof trecho,pedido,f*1.04f);
        pedido = trecho;
    }
    rtGrupo(x,y,1,1);
    rtSombra(0,0,w,56,28,.36f);
    rtCaixa(0,0,w,56,28,rtAlfa(RT_RGB(11,12,14),q->opaco || q->contraste ? 1 : .6f));
    rtContorno(0,0,w,56,28,2,RT_BRANCO);
    unsigned ciano = RT_RGB(18,242,255);
    rtLuz(33,28,92,92,rtAlfa(ciano,.45f));
    rtClipe(46,8,14,40);
    rtContorno(8.5f,3.5f,49,49,24.5f,3,rtAlfa(ciano,.6f));
    rtContorno(14,9,38,38,19,3,rtAlfa(ciano,.95f));
    rtFimClipe();
    rtDegrade(23,18,20,20,10,1,RT_RGB(34,156,255),RT_RGB(182,57,255));
    if (*pedido) rtTexto(62,14.58f,w-127,22,500,rtaPapel,pedido);
    if (!pronto) {
        float cursor = *pedido ? fminf(w-129,rtLargura(pedido,22,500)) : 0;
        rtCaixa(64+cursor,15,2.5f,27,1.25f,RT_RGB(232,155,215));
    }
    rtCaixa(w-48,10,36,36,18,pronto ? RT_RGB(217,63,181) : rtAlfa(RT_BRANCO,.08f));
    rtIcone("arrow-up",w-39,19,18,pronto ? RT_BRANCO : rtAlfa(rtaPapel,.66f));
    rtFimGrupo();
}

static void rt0Fileira(const R21Quadro *q, float t) {
    static const char *const capas[] = {
        "guia20/severance-poster.jpg", "ritmo21/knives-out-poster.jpg", "ritmo21/nope-poster.jpg",
        "guia20/arrival-poster.jpg", "guia20/blade-runner-2049-poster.jpg", "guia20/dune-part-two-poster.jpg",
        "guia20/interstellar-poster.jpg"
    };
    static const char *const trocas[] = {
        NULL, "guia20/oppenheimer-poster.jpg", NULL, "ritmo21/knives-out-poster.jpg",
        NULL, "guia20/arrival-poster.jpg", NULL
    };
    float dy = q->tela == RT_DEMO ? 29*(1-rtaTeste(q)) : 0;
    for (int i=0; i<7; ++i) {
        float x = 130+i*244, k = rtaEntrada(t,4.08f+.045f*i,.6f);
        float n = rtaEntrada(t,8.8f+.045f*i,.65f), troca = trocas[i] ? n : 0;
        float escala = i ? 1 : 1.045f;
        rtaCartaz(capas[i],x-8*n,571+dy+18*(1-k)-26*troca,216,escala,k*(1-troca),0,0);
        if (troca > 0) rtaCartaz(trocas[i],x-8,571+30*(1-n),216,escala,n,0,0);
    }
}

static void rtCena0(const R21Quadro *q) {
    int demo = q->tela == RT_DEMO;
    float t = rtaTempo(q,q->valor ? 1 : 0);
    float a = rtRampa(t,3.94f,4.45f), b = rtRampa(t,7.94f,8.45f);
    rtCaixa(0,0,1920,1080,0,RT_RGB(8,8,16));
    rtLuz(960,448,2370,1560,rtAlfa(RT_RGB(62,42,120),.41f));
    if (a > 0) {
        rtFoto("guia20/blade-runner-2049-hero.jpg",355,-96,1960,1102,0,a*.88f);
        unsigned c = rtAlfa(RT_RGB(11,11,18),a), d = rtAlfa(RT_RGB(15,13,27),.816f*a);
        rtCaixa(0,0,480,1080,0,c);
        rtDegrade(480,0,480,1080,0,1,c,d);
        rtDegrade(960,0,480,1080,0,1,d,rtAlfa(RT_RGB(12,10,21),0));
    }
    rtaVeu(0,(float[]){.37f,0,.08f,.53f,.96f,1},6);
    if (q->contraste) rtCaixa(0,0,1920,1080,0,rtAlfa(RT_PRETO,.52f));
    if (rtaAto(a,b,0,1-a*.035f)) {
        float s = rtaEntrada(t,.02f,.91f), lado = 188*(.78f+.22f*s);
        // Uma textura por camada no cache da TV. A câmera move as duas em
        // sentidos opostos, preservando a pose de leitura no fim do pedido.
        float onda = (q->reduzido || q->manual || demo) ? 0 : sinf(t*1.9634954f);
        rtFoto("ritmo21/fita.png",-244+21*onda,-155+13*(1-s),2389,1117,0,.41f);
        rtFoto("ritmo21/fibra.png",-9*fabsf(onda),29-6*onda,1920+18*fabsf(onda),542,0,.87f*s);
        rtLuz(976,351,1081,715,rtAlfa(RT_RGB(65,63,219),.35f));
        rtLuz(1071,398,702,387,rtAlfa(RT_RGB(238,119,167),.16f));
        if (s < 1) gfx_girar(-.226893f*(1-s),960,304);
        rtConter("ritmo21/fluxo-5.png",960-lado*.5f,304-lado*.5f,lado,lado,s);
        if (s < 1) gfx_sem_girar();
        rtCentro(90,447,1740,75,700,RT_TEXTO,i18n("O que você quer ver?"));
        rtCentro(285,544.5f,1350,29,400,RT_SUAVE,i18n("Escreva do seu jeito ou escolha uma sugestão."));
        rt0Campo(q,i18n("Crie uma fileira de suspense na Home."),531,692,858,
                 rtaEntrada(t,.7f,1.85f));
        rtFimGrupo();
    }
    if (a <= 0) return;
    rtGrupo(0,0,1,a);
    if (rtaAto(a,b,1,1)) {
        rtaNarrativa(127,193,770,74,i18n("Uma fileira só\nde suspense."),597,
                     demo ? i18n("Agora você pode desfazer.") :
                     i18n("O Sense usa seu catálogo. Você pode desfazer na hora."),2);
        float w = rtaChave(q,129,504,"check",i18n("Criada na Home"),RTA_JADE,0,1);
        if (!demo) rtaChave(q,fmaxf(385,129+w+8),504,"undo-2",i18n("Desfazer"),RTA_VIDRO,0,1);
        rtFimGrupo();
    }
    if (rtaAto(a,b,2,1)) {
        float v = rtaEntrada(t,8.68f,.74f);
        rtaNarrativa(127,193,835,74,i18n("Outras escolhas\na cada dia."),650,
                     i18n("Renove a fileira quando quiser ou deixe o Sense atualizar por você."),2);
        gfx_girar(v*2.478368f,143.5f,495.5f);
        rtIcone("refresh-cw",128,480,31,RT_RGB(200,188,249));
        gfx_sem_girar();
        rtTexto(176,479,234,26,700,rtaPapel,i18n("Atualizar todo dia"));
        rtCaixa(420,472,86,47,23.5f,rtMistura(RT_RGB(70,71,77),RT_RGB(195,182,255),v));
        rtCaixa(426+39*v,478,35,35,17.5f,RT_TINTA);
        rtFimGrupo();
    }
    rt0Fileira(q,t);
    rtFimGrupo();
}

// 02 · O lembrete, o canal e a troca da transmissão principal no Multiview.
static void rt1Escudo(int mare, float x, float y, float lado) {
    unsigned cor = mare ? RT_RGB(245,180,109) : RT_RGB(139,191,255);
    rtGrupo(x,y,1,1);
    rtSombra(0,0,lado,lado,lado*.5f,.28f);
    rtCaixa(0,0,lado,lado,lado*.5f,rtAlfa(rtaNoite,.59f));
    rtContorno(0,0,lado,lado,lado*.5f,2,rtAlfa(cor,.57f));
    rtDegrade(7,7,lado-14,lado-14,(lado-14)*.5f,0,rtAlfa(cor,.33f),rtAlfa(rtaNoite,.87f));
    rtIcone("shield",lado*.18f,lado*.15f,lado*.64f,cor);
    rtIcone(mare ? "audio-lines" : "star",lado*.368f,lado*.312f,lado*.264f,RT_TEXTO);
    rtFimGrupo();
}

static void rt1Partida(const R21Quadro *q, float t) {
    float k = rtaEntrada(t,1.01f,.63f);
    rtaHistoria(125,322,742,77,i18n("Não perca o jogo\ndo seu time."),593,
                i18n("Siga o time ou marque uma partida para receber um aviso."));
    rtGrupo(908,301+35*(1-rtaEntrada(t,0,.6f)),1,1);
    rtCentro(0,0,821,30,500,rtaPapel,i18n("Sábado   ·   20h"));
    rt1Escudo(0,132,78,156);
    rt1Escudo(1,534,78,156);
    rtCentro(316,121,190,57,500,rtaPapel,"×");
    rtCentro(44,266,334,37,700,rtaPapel,i18n("Aurora"));
    rtCentro(444,266,334,37,700,rtaPapel,i18n("Maré"));
    rtaChave(q,410,394,k < .62f ? "bell-plus" : "bell-ring",
             k < .62f ? i18n("Seguir partida") : i18n("Lembrete ativado"),
             RTA_BRANCO,1,1+.046f*sinf(k*3.14159265f));
    rtFimGrupo();
}

static void rt1Canal(const R21Quadro *q, float t) {
    rtaHistoria(125,322,768,75,i18n("Tem jogo agora.\nOnde assistir?"),644,
                i18n("Se a partida estiver nos seus canais, abra a transmissão pelo Guia de TV."));
    rtGrupo(977,340+13*(1-rtaEntrada(t,4.29f,.5f)),1,1);
    rtSombra(0,0,770,363,33,.48f);
    rtDegrade(0,0,770,363,33,0,rtAlfa(RT_RGB(28,43,48),q->opaco ? 1 : .965f),
              rtAlfa(RT_RGB(16,23,30),q->opaco ? 1 : .96f));
    rtContorno(0,0,770,363,33,1.3f,rtAlfa(RT_BRANCO,.11f));
    rtCaixa(47,55,12,12,6,RT_RGB(255,93,108));
    rtTexto(77,46,300,24,700,RT_RGB(255,224,225),i18n("Ao vivo"));
    rtaDireita(408,46,315,24,700,RT_SUAVE,i18n("Arena 1 HD"));
    rtTexto(44,112,480,53,700,rtaPapel,i18n("Aurora × Maré"));
    rtTexto(46,193,475,27,500,RT_SUAVE,i18n("Futebol   ·   20h – 22h"));
    float w = rtaChave(q,47,290,"play",i18n("Assistir"),RTA_BRANCO,0,1);
    rtaChave(q,fmaxf(218,47+w+8),290,"guia",i18n("Ver no guia"),RTA_VIDRO,0,1);
    rt1Escudo(0,534,114,86);
    rt1Escudo(1,632,114,86);
    rtFimGrupo();
}

static void rt1Transmissao(int corrida, float proporcao, int principal) {
    float x = 122+corrida*872, escala = .965f+.067f*proporcao;
    const char *selo = principal ? i18n("Ao vivo") : i18n("Prévia");
    float largura = ceilf(rtLargura(selo,21,500)+36.12f);
    rtGrupo(x+400*(1-escala),367+227*(1-escala),escala,1);
    rtSombra(0,0,800,454,21,.45f);
    rtFoto(corrida ? "esportes/racing-high.jpg" : "esportes/soccer-high.jpg",0,0,800,454,21,1);
    rtDegrade(0,0,800,454,21,0,rtAlfa(RT_BRANCO,.047f),rtAlfa(RT_PRETO,.043f));
    rtDegrade(0,151,800,303,21,0,rtAlfa(RT_PRETO,0),rtAlfa(RT_RGB(7,7,10),.94f));
    rtContorno(0,0,800,454,21,1,rtAlfa(RT_BRANCO,.094f));
    rtTexto(27,356,750,34,700,rtaPapel,corrida ? i18n("Automobilismo") : i18n("Aurora × Maré"));
    rtTexto(28,404,744,23,500,RT_SUAVE,corrida ? i18n("Velocidade 2") : i18n("Arena 1 HD"));
    rtCaixa(26,25,largura,46,23,principal ? rtAlfa(RT_RGB(147,30,49),.95f) :
                                               rtAlfa(RT_RGB(7,8,11),.85f));
    rtCentro(35,35,largura-18,21,500,rtaPapel,selo);
    rtCaixa(707,25,65,65,32.5f,principal ? rtaPapel : rtAlfa(RT_RGB(7,9,10),.72f));
    rtIcone(principal ? "volume-2" : "volume-x",723,41,33,principal ? RT_TINTA : rtaPapel);
    if (!principal) rtCaixa(0,0,800,454,22,rtAlfa(rtaNoite,.23f));
    rtFimGrupo();
    if (proporcao > 0) {
        rtGrupo(x+231,874,1,proporcao);
        rtIcone("volume-2",46,5,31,RT_RGB(162,239,200));
        rtTexto(94,5,300,26,700,RT_RGB(193,245,217),i18n("Áudio principal"));
        rtFimGrupo();
    }
}

static void rtCena1(const R21Quadro *q) {
    float t = rtaTempo(q,2);
    float a = rtRampa(t,3.94f,4.45f), b = rtRampa(t,7.94f,8.45f);
    rtCaixa(0,0,1920,1080,0,RT_RGB(6,9,12));
    rtaFundo(q,"esportes/soccer-high.jpg",0,-24,1964,1105,1-.89f*b,
             (float[]){.94f,.83f,.42f,.09f,.18f},5,(float[]){.58f,.16f,.24f,.28f,.87f,1},6);
    if (rtaAto(a,b,0,1)) {
        rt1Partida(q,t);
        rtFimGrupo();
    }
    if (rtaAto(a,b,1,1)) {
        rt1Canal(q,t);
        rtFimGrupo();
    }
    if (rtaAto(a,b,2,1)) {
        float som = rtRampa(t,9.61f,10.27f);
        rtCentro(90,164,1740,65,700,RT_TEXTO,i18n("Escolha o canal ao vivo."));
        if (q->tela == RT_DEMO) {
            float st = rtaTeste(q);
            som = q->valor ? st : 1-st;
            rtParagrafo(240,251,1440,29,400,RT_SUAVE,
                        i18n("Troque o quadro ao vivo. O ícone indica o som na TV. Esta demonstração é silenciosa."),2,1);
        } else {
            rtParagrafo(285,251,1350,29,400,RT_SUAVE,
                        i18n("No Multiview, o som acompanha o quadro principal. O outro mostra uma prévia."),2,1);
        }
        rt1Transmissao(0,1-som,som < .5f);
        rt1Transmissao(1,som,som >= .5f);
        rtFimGrupo();
    }
}

// 03 · A fusão das capas é visual. Nenhuma das duas origens perde o título.
static void rt2Origem(int simkl, float x, float y) {
    rtCaixa(x,y,272,152,24,rtAlfa(RT_BRANCO,.078f));
    if (simkl) rtCaixa(x+94,y+34,84,84,18,rtaPapel);
    rtConter(simkl ? "ajustes/marcas/simkl.png" : "marcas/trakt.png",x+97,y+37,78,78,1);
}

static void rt2Servico(int simkl, float x) {
    rtGrupo(x,634,1,1);
    rtSombra(0,0,184,67,33.5f,.4f);
    rtCaixa(0,0,184,67,33.5f,rtAlfa(RT_RGB(23,24,30),.98f));
    rtContorno(0,0,184,67,33.5f,1,rtAlfa(RT_BRANCO,.15f));
    if (simkl) rtCaixa(17,13,41,41,10,rtaPapel);
    rtConter(simkl ? "ajustes/marcas/simkl.png" : "marcas/trakt.png",16,12,43,43,1);
    rtCentro(61,18,111,25,700,rtaPapel,simkl ? i18n("Simkl") : i18n("Trakt"));
    rtFimGrupo();
}

static void rt2Teste(const R21Quadro *q) {
    rtaFundo(q,"guia20/past-lives-hero.jpg",248,-128,1968,1107,1,
             (float[]){1,1,.79f,.12f,.04f},5,(float[]){.45f,.03f,.18f,.66f,1},5);
    rtaHistoria(124,268,731,74,i18n("Um filme,\nduas listas."),619,
                q->valor ? i18n("Vidas Passadas também está na outra lista. O filtro só muda o que você vê.") :
                           i18n("Salvo nos dois serviços. Em Todas, aparece uma vez."));
    if (q->valor == 0) {
        rtIcone("layers",123,652,33,rtaPapel);
        rtTexto(174,654,119,26,700,rtaPapel,i18n("Todas"));
    }
    if (q->valor != 2) rt2Servico(0,q->valor ? 123 : 300);
    if (q->valor != 1) rt2Servico(1,q->valor ? 123 : 506);
    rtaCartaz("guia20/past-lives-poster.jpg",1124,181+10*(1-rtaTeste(q)),429,1,1,0,0);
}

static void rt2Unir(const R21Quadro *q, float t) {
    float m = rtaEntrada(t,1.02f,1.23f), chegada = rtaEntrada(t,0,.6f);
    rtaNarrativa(127,307,753,79,i18n("Um filme.\nUma só capa."),630,
                 i18n("Salvou no Trakt e no Simkl? Em Todas, o título aparece uma vez."),2);
    rt2Origem(0,127,620);
    rt2Origem(1,417,620);
    for (int j=0; j<2; ++j) {
        float alfa = chegada*(j ? 1-rtRampa(m,.88f,.998f) : 1);
        if (alfa <= 0) continue;
        float x = 890+(j ? 492-231*m : 28+233*m), y = 218+32*(1-chegada);
        if (m < 1) gfx_girar((j ? 1 : -1)*.1308997f*(1-m),x+190.5f,y+286);
        rtaCartaz("guia20/past-lives-poster.jpg",x,y,381,.94f+.06f*m,alfa,0,0);
        if (m < 1) gfx_sem_girar();
    }
    if (m > 0) {
        rtGrupo(0,12*(1-m),1,m);
        rtaChave(q,1340,862.5f,"layers",i18n("Todas as origens"),RTA_VIDRO,1,1);
        rtFimGrupo();
    }
}

static void rt2Filtros(const R21Quadro *q, int sel) {
    const char *abas[] = {i18n("Para ver"),i18n("Em andamento"),i18n("Assistidos")};
    float x = 125;
    for (int i=0; i<3; ++i) {
        int ativo = i == sel;
        float w = ceilf(fminf(rtLargura(abas[i],20,600),420))+(ativo ? 67 : 36);
        if (ativo) {
            rtSombra(x,460,w,48,24,.55f);
            rtDegrade(x,460,w,48,24,0,RT_RGB(239,213,141),RT_RGB(226,200,128));
            rtContorno(x,460,w,48,24,1,rtAlfa(RT_BRANCO,.18f));
            rtIcone("check",x+19,474.5f,19,RT_RGB(21,22,26));
        }
        rtTexto(x+(ativo ? 46 : 18),471.8f,w-(ativo ? 63 : 32),20,600,
                ativo ? RT_RGB(21,22,26) : rtAlfa(rtaPapel,q->contraste ? 1 : .7f),abas[i]);
        x += w+6;
    }
}

static void rt2Etapas(const R21Quadro *q, float t) {
    static const char *const capas[3][7] = {
        {"guia20/past-lives-poster.jpg","guia20/dune-part-two-poster.jpg","ritmo21/knives-out-poster.jpg",
         "guia20/arrival-poster.jpg","guia20/oppenheimer-poster.jpg","ritmo21/everything-everywhere-all-at-once-poster.jpg",
         "ritmo21/nope-poster.jpg"},
        {"guia20/interstellar-poster.jpg","guia20/blade-runner-2049-poster.jpg","guia20/severance-poster.jpg",
         "guia20/oppenheimer-poster.jpg","ritmo21/grand-budapest-hotel-poster.jpg","guia20/past-lives-poster.jpg",
         "guia20/dune-part-two-poster.jpg"},
        {"ritmo21/grand-budapest-hotel-poster.jpg","guia20/oppenheimer-poster.jpg","ritmo21/nope-poster.jpg",
         "ritmo21/barbie-poster.jpg","guia20/dune-part-two-poster.jpg","guia20/arrival-poster.jpg","guia20/interstellar-poster.jpg"}
    };
    float um = rtaEntrada(t,5.05f,.55f), dois = rtaEntrada(t,6.29f,.55f);
    const float alfa[] = {1-um,um*(1-dois),dois};
    const float dy[] = {-20*um,20*(1-um-dois),20*(1-dois)};
    rtaHistoria(127,227,1214,68,i18n("Cada filme no seu tempo."),927,
                i18n("Filtre pelo que quer ver, já começou ou terminou."));
    rt2Filtros(q,um < .5f ? 0 : dois < .5f ? 1 : 2);
    for (int j=0; j<3; ++j) {
        if (alfa[j] <= 0) continue;
        for (int i=0; i<7; ++i) {
            float v = rtaEntrada(t,4+.053f*i,.58f);
            float progresso = j == 1 ? .21f+((i*7)%13)/21.f : 0;
            rtaCartaz(capas[j][i],129+i*245,570+dy[j]+32*(1-v),221,
                      .96f+.04f*v,alfa[j]*v,j == 2,progresso);
        }
    }
}

static void rt2Colecao(float t) {
    static const char *const capas[] = {
        "guia20/arrival-poster.jpg","guia20/interstellar-poster.jpg","guia20/dune-part-two-poster.jpg"
    };
    rtaHistoria(128,290,700,77,i18n("Tudo em uma\ncoleção."),584,
                i18n("Reúna seus títulos em coleções. Abra uma lista para ver o que falta."));
    rtIcone("list-checks",129,621,31,rtaPapel);
    rtTexto(177,621,280,27,700,rtaPapel,i18n("Ficção científica"));
    rtaDireita(465,621,176,25,500,RT_SUAVE,i18n("2 de 3"));
    rtCaixa(129,680,512,7,3.5f,rtAlfa(RT_BRANCO,.208f));
    rtCaixa(129,680,512*.668f,7,3.5f,rtaPapel);
    for (int i=0; i<3; ++i) {
        float v = rtaEntrada(t,8+.06f*i,.8f);
        if (v <= 0) continue;
        float x = 953+199*i+61*(1-v), y = 270-28*i+32*(1-v);
        gfx_girar((-8+6*i)*.01745329252f,x+186,y+279);
        rtaCartaz(capas[i],x,y,372,.96f+.04f*v,v,i<2,0);
        gfx_sem_girar();
    }
}

static void rtCena2(const R21Quadro *q) {
    rtCaixa(0,0,1920,1080,0,RT_FUNDO);
    if (q->tela == RT_DEMO) {
        rt2Teste(q);
        return;
    }
    float t = rtaTempo(q,0);
    float a = rtRampa(t,3.94f,4.45f), b = rtRampa(t,7.94f,8.45f);
    if (b < 1) {
        rtGrupo(0,0,1,1-b);
        rtaFundo(q,"guia20/past-lives-hero.jpg",285,-125,1825,1087,1,
                 (float[]){1,1,.88f,.48f,.31f,.24f},6,(float[]){.38f,.09f,.31f,.64f,1},5);
        rtFimGrupo();
    }
    if (b > 0) {
        rtGrupo(0,0,1,b);
        rtaFundo(q,"guia20/dune-part-two-hero.jpg",260,-73,1920,1080,1,
                 (float[]){1,1,.8f,.19f,.12f},5,(float[]){.36f,.02f,.11f,.33f,.9f,1},6);
        rtFimGrupo();
    }
    if (rtaAto(a,b,0,1)) {
        rt2Unir(q,t);
        rtFimGrupo();
    }
    if (rtaAto(a,b,1,1)) {
        rt2Etapas(q,t);
        rtFimGrupo();
    }
    if (rtaAto(a,b,2,1)) {
        rt2Colecao(t);
        rtFimGrupo();
    }
}

// 04 · A sessão do dia 21 introduz a jornada de direção e sua recompensa.
static void rt3Diario(float t) {
    static const char *const filmes[] = {
        "ritmo21/grand-budapest-hotel-poster.jpg","ritmo21/knives-out-poster.jpg","guia20/past-lives-poster.jpg",
        "guia20/dune-part-two-poster.jpg","guia20/arrival-poster.jpg","guia20/interstellar-poster.jpg",
        "guia20/oppenheimer-poster.jpg"
    };
    const char *dias[] = {
        i18n("2 dez"),i18n("5 dez"),i18n("8 dez"),i18n("12 dez"),
        i18n("17 dez"),i18n("21 dez"),i18n("26 dez")
    };
    rtaNarrativa(127,210,854,73,i18n("Dezembro no Diário."),580,
                 i18n("Passe pelas capas e relembre o que viu em cada noite."),2);
    rtDegrade(0,392,1920,100,0,0,rtAlfa(rtaNoite,0),rtAlfa(rtaNoite,.73f));
    rtDegrade(0,492,1920,100,0,0,rtAlfa(rtaNoite,.73f),rtAlfa(rtaNoite,.45f));
    rtDegrade(0,592,1920,100,0,0,rtAlfa(rtaNoite,.45f),rtAlfa(rtaNoite,0));
    rtCaixa(128,458,1664,2,0,rtAlfa(RT_BRANCO,.4f));
    for (int i=0; i<7; ++i) {
        float v = rtaEntrada(t,.06f*i,.76f);
        if (v <= 0) continue;
        int hoje = i == 5;
        rtGrupo(128+i*240,448+17*(1-v),1,v);
        rtCaixa(2,3,15,15,7.5f,hoje ? RT_RGB(255,201,141) : rtaPapel);
        rtTexto(0,38,210,25,700,hoje ? RT_RGB(255,211,167) : rtaPapel,dias[i]);
        rtaCartaz(filmes[i],0,98+32*(1-v),203,hoje ? 1.055f : 1,v,0,0);
        rtFimGrupo();
    }
}

static void rt3Jornada(const R21Quadro *q, float t) {
    static const char *const fotos[] = {
        "guia20/interstellar-hero.jpg","ritmo21/oppenheimer-hero.jpg","ritmo21/prestige-hero.jpg"
    };
    const char *filmes[] = {i18n("Interestelar"),i18n("Oppenheimer"),i18n("O Grande Truque")};
    rtaNarrativa(127,201,803,73,i18n("Seu próximo Nolan."),654,
                 i18n("Nas Jornadas, descubra quais filmes de um diretor ainda faltam."),2);
    rtaChave(q,129,459.5f,"clapperboard",i18n("Jornada de direção"),RTA_FINO,0,1);
    unsigned sutil = rtAlfa(rtaPapel,q->contraste ? 1 : .66f);
    for (int i=0; i<3; ++i) {
        float v = rtaEntrada(t,4+.075f*i,.7f);
        if (v <= 0) continue;
        int visto = i < 2;
        float w = visto ? 489 : 513, h = roundf(w*.5625f);
        rtGrupo(128+557*i-(visto ? 0 : 12),516-(visto ? 0 : 7)+23*(1-v),1,v);
        rtFoto(fotos[i],0,0,w,h,16,1);
        if (visto) {
            rtCaixa(0,0,w,h,16,rtAlfa(RT_PRETO,.3f));
            rtaVisto(w);
        }
        rtTexto(0,h+12,w,22,visto ? 600 : 700,visto ? sutil : RT_BRANCO,filmes[i]);
        rtTexto(0,h+51,w,18,500,sutil,
                visto ? i18n("Já assistido") : i18n("Para continuar a jornada"));
        rtFimGrupo();
    }
}

static void rt3Cristal(int id, int nivel, float x, float y, float lado, float alfa) {
    static const char *const arte[] = {
        "ritmo21/cristal-0-3.png","ritmo21/cristal-1-3.png","ritmo21/cristal-2-3.png",
        "ritmo21/cristal-3-3.png","ritmo21/cristal-4-3.png","ritmo21/cristal-5-3.png"
    };
    static const char *const icones[] = {"film","clapperboard","compass","ribbon","users","moon"};
    if (alfa <= 0 || id < 0 || id >= 6) return;
    float s = lado*.215f, meio = (lado-s)*.5f;
    rtGrupo(x,y,1,alfa);
    rtConter(id == 1 && nivel == 4 ? "ritmo21/cristal-1-4.png" : arte[id],0,0,lado,lado,1);
    rtIcone(icones[id],meio,meio-lado*.04f,s,rtaPapel);
    rtFimGrupo();
}

static void rt3Conquistas(const R21Quadro *q, float t) {
    static const struct { int id; float x,y,lado; } satelites[] = {
        {0,969,215,159},{2,1060,108,119},{5,1527,179,162},
        {3,1557,505,250},{4,940,551,224}
    };
    static const int ids[] = {1,0,3};
    const char *nomes[] = {i18n("De ponta a ponta"),i18n("Trilha completa"),i18n("Top 250")};
    const char *metas[] = {
        i18n("Veja todos os longas de um diretor."),
        i18n("Veja todos os filmes de uma trilha."),
        i18n("Veja 25, 50, 100 ou 250 filmes do ranking do TMDB.")
    };
    int demo = q->tela == RT_DEMO;
    int opcao = demo && q->valor >= 0 && q->valor < 3 ? q->valor : 0;
    int id = ids[opcao];
    float k = demo ? rtaTeste(q) : rtaEntrada(t,8.24f,1.18f);
    rtaHistoria(128,328,772,78,i18n("Cada conquista,\num cristal."),535,
                i18n("No Perfil, veja como desbloquear cada um dos 18 cristais."));
    rtLuz(1341,468,1254,894,rtAlfa(RT_RGB(231,126,36),.23f+.09f*k));
    for (int i=0; i<5; ++i) {
        if (satelites[i].id == id) continue;
        float v = rtaEntrada(t,8.12f+i*.065f,.92f);
        float lado = satelites[i].lado, margem = lado*.075f*(1-v);
        rt3Cristal(satelites[i].id,3,satelites[i].x+margem,
                   satelites[i].y+margem+(1-v)*29,lado-2*margem,.58f*v);
    }
    float margem = 637*.065f*(1-k);
    if (!demo && k < 1) rt3Cristal(id,3,1020,143,637,1-k);
    rt3Cristal(id,id == 1 ? 4 : 3,1020+margem,143+margem,637-2*margem,demo ? 1 : k);
    rtCentro(954,749,763,38,700,rtaPapel,nomes[opcao]);
    rtCentro(929,819,813,28,400,RT_RGB(243,219,188),metas[opcao]);
}

static void rtCena3(const R21Quadro *q) {
    float t = rtaTempo(q,2);
    float a = rtRampa(t,3.94f,4.45f), b = rtRampa(t,7.94f,8.45f);
    rtCaixa(0,0,1920,1080,0,RT_FUNDO);
    rtaFundo(q,"ritmo21/oppenheimer-hero.jpg",242,-124,2056,1157,1-b*.92f,
             (float[]){1,1,.73f,.08f,.15f},5,(float[]){.52f,.01f,.03f,.12f,.86f,1},6);
    if (rtaAto(a,b,0,1)) {
        rt3Diario(t);
        rtFimGrupo();
    }
    if (rtaAto(a,b,1,1)) {
        rt3Jornada(q,t);
        rtFimGrupo();
    }
    if (rtaAto(a,b,2,1)) {
        rt3Conquistas(q,t);
        rtFimGrupo();
    }
}
