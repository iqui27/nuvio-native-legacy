// Oito cenas em 1920×1080. A entrada de cada peça é dirigida pelo tempo
// local do capítulo. Ao pausar, nada nesta composição consulta o relógio da
// máquina. As miniaturas e o avanço manual usam a pose de leitura de 6,2 s.
// Os três glifos de cristal e o rolo são sprites sem fundo das artes locais
// film-0 e film-4. Tipografia, dados, véus e composição pertencem ao motor.

static void fundoCinema(int cap, float t) {
  static const struct { unsigned esq, dir; float a, b; } paleta[] = {
    {NV_C_SENSE_CAMPO_3, NV_C_P8_VEIL_PAL_2, .59f, .19f},
    {NV_C_HOME21_C_1D2B43, NV_C_ADDON_TERRACOTA, .56f, .19f},
    {NV_C_AJ_FUNDO_MEIO, NV_C_EO_ACCENT, .62f, .19f},
    {NV_C_P8_VEIL_PAL_0, NV_C_P8_VEIL_PAL_4, .19f, .27f},
    {NV_C_HOME21_C_161C29, NV_C_SENSE_MOTIVO_FOCO, .57f, .40f},
    {NV_C_AJ_FUNDO_MEIO, NV_C_FOCUS_ROW_DETAIL, .56f, .40f}
  };
  float oscilacao = sinf(.69f * t);
  placa(PALCO, 0, NV_C_P8_VEIL_BASE, 1);
  if (gfx_efeitos_minimos()) return;
  luz((GfxRect){-360, -225, 2320, 1430}, paleta[cap].esq, paleta[cap].a);
  luz((GfxRect){620 + oscilacao * 65, -100, 1620, 1300}, paleta[cap].dir, paleta[cap].b);
  luz((GfxRect){-170, 450, 2310, 320}, cap == 3 ? NV_C_P8_CINEMA_KICKER : NV_C_SENSE_GELO, cap ? .20f : .27f);
  GLuint tex = recurso(RECURSO "seda.png", 1440, NULL);
  if (tex) {
    unsigned seda = cap == 3 ? OURO : cap == 2 ? tons[2] : NV_C_HOME21_C_BDD0FF;
    gfx_rect((GfxRect){-180 + 62 * oscilacao, 190 + 26 * cosf(t * .4f), 2240, 623},
             tex, GFX_MARCA, 0, 0, 0, 0, GFX_TOK_RGB(seda), .92f);
  }
  // Sementes estáveis evitam ruído no repouso e na pausa.
  if (cap != 1 && cap != 5) {
    for (int j = 0; j < 43; ++j) {
      float x = (float)((1871 + j * 661) % 1912), y = (float)((31 + j * 367 + j * j * 49) % 1074);
      float d = j % 5 ? 2.2f : 4;
      float k = .32f + .22f * sinf(t * .9f + 2.24f * j);
      placa((GfxRect){x, y - t * (j % 3), d, d}, d / 2, cap ? tons[cap] : BRANCO, k);
    }
  }
}
static void marca(float y, float k) {
  float tamanho = 78 * k, centro = 960 - 132 * k;
  figura("marcas/login-logo.png", (GfxRect){centro, y, tamanho, tamanho}, 1);
  linhaBruta("Nuvio", centro + 85 * k, y - 6 * k, 199 * k, (int)(72 * k), 700, BRANCO, 0);
}

static void extremos(float t, int fim) {
  fundoCinema(0, t);
  Grupo g = subir(fase(t, 0, .7f), 32);
  marca(fim ? 296 : 139, fim ? 1.2f : 1);
  restaurar(g);
  if (!fim) {
    const GfxRect algarismos[] = {{586,286,359,496}, {971,649,132,140}, {1115,298,238,487}};
    // Primeira luz nos algarismos, seguida do ponto e da chamada.
    int prontos = 1;
    for (int i=0;i<3;i++)
      if (!recurso(versao[i],algarismos[i].w,NULL)) prontos = 0;
    for (int i = 0; prontos && i < 3; ++i) {
      float k = fase(t, i == 0 ? .13f : i == 1 ? .74f : .30f, 1.12f);
      GfxRect r = algarismos[i];
      float s = .88f + .12f * k;
      r.x += (r.w - s * r.w) * .5f + (i - 1) * 80 * (1 - k);
      r.y += (1 - k) * 94 + (i == 1 ? 3 : 5) * sinf(t + i * .73f);
      r.w *= s; r.h *= s;
      figura(versao[i], r, k);
    }
    if (!prontos && t > 1) meio("2.1", 640, 404, 640, 220, 700, BRANCO);
    g = subir(fase(t, 1.15f, .72f), 23);
    meio(N21_NOVO, 177, 864, 1566, 56, 600, BRANCO);
  } else {
    g = subir(fase(t, .25f, .72f), 42);
    meio(N21_SAUDACAO, 200, 443, 1520, 120, 700, BRANCO);
    restaurar(g);
    g = subir(fase(t, .72f, .7f), 22);
    meio(N21_REVER_TEXTO, 170, 675, 1580, 32, 500, SUAVE);
  }
  restaurar(g);
}

static void seloCena(int cap, int n, float x, float y) {
  char numero[8];
  snprintf(numero, sizeof numero, "%02d", n);
  texto(numero, x, y, 40, 27, 700, tons[cap]);
  placa((GfxRect){x + 46, y + 5, 1.5f, 22}, 0, BRANCO, .38f);
  texto(temas[capitulos[cap].tema].nome, x + 64, y, 575, 27, 600, BRANCO);
}
static void marcaOk(float x, float y, float d, unsigned cor) {
  placa((GfxRect){x,y,d,d}, d / 2, cor, 1);
  icone("aj_check", x + d * .16f, y + d * .16f, d * .68f, TINTA);
}

static void sala(float x, float y, int faseSala, float t) {
  int entrou = faseSala >= 2, prontos = faseSala >= 3;
  Grupo g = grupo(x,y,1,1);
  painelEscuro((GfxRect){0,0,588,360}, 44);
  texto("Sala privada", 48, 42, 329, 32, 600, BRANCO);
  if (entrou) direita(N21_DUAS, 380, 48, 158, 24, 600, SUAVE);
  placa((GfxRect){46,106,493,1}, 0, BRANCO, .19f);
  placa((GfxRect){195,182,196,2}, 1, MENTA, entrou ? .82f : .25f);
  float d = prontos ? 62 + 2 * sinf(t * 3) : 56;
  luz((GfxRect){222,111,144,144}, OURO, prontos ? .55f : .16f);
  placa((GfxRect){294 - d / 2,183 - d / 2,d,d}, d / 2, BRANCO, prontos ? 1 : .28f);
  gfx_rect((GfxRect){280,168,33,31}, 0, GFX_PLAY, 0,0,0,0, GFX_TOK_RGBA(TINTA));
  for (int j = 0; j < 2; ++j) {
    int pronto = j ? entrou : prontos;
    float cx = j ? 440 : 147;
    if (!j || entrou) pessoa(j, cx - 54, 130, 108);
    else {
      placa((GfxRect){cx-54,130,108,108}, 54, NV_C_GLASS_CHIP, 1);
      icone("aj_plus", cx - 19, 165, 38, BRANCO);
    }
    if (pronto) marcaOk(cx + 21, 206, 30, MENTA);
    meio(j ? "Ana" : "Você", cx - 117, 251, 234, 24, 600, BRANCO);
    meio(j ? (entrou ? N21_PRONTA : "Convidar") : (prontos ? "Pronto" : N21_ANFITRIAO),
         cx - 117, 292, 234, 22, 500, pronto ? MENTA : MUTED);
  }
  restaurar(g);
}

static void cenaSala(float t, int n) {
  int estagio = t < 2.38f ? 1 : t < 4.65f ? 2 : 3;
  float z = .012f * t;
  // O enquadramento termina acima do painel da sala. O véu fecha na
  // mesma tinta da base antes de chegar ao limite inferior da fotografia.
  placa(PALCO,0,NV_C_BG_NEUTRAL,1);
  foto(FOTO_SALA, (GfxRect){-975*z,-197-643*z,1920*(1+z),1080*(1+z)}, 0, 1);
  const float p[] = {0,.32f,.64f,.798f};
  const unsigned c[] = {
    fluxo00_alfa(NV_C_BG_NEUTRAL,.584f), fluxo00_alfa(NV_C_BG_NEUTRAL,.118f),
    fluxo00_alfa(NV_C_BG_NEUTRAL,.663f), NV_C_BG_NEUTRAL
  };
  gfx_degrade(PALCO,0,0,4,p,c);
  figura(LOGO_SALA, (GfxRect){110,78,237,117}, 1);
  Grupo g = subir(fase(t,.13f,.6f), 33);
  seloCena(0, n, 114, 623);
  manchete(capitulos[0].chamada, 3, 108, 672, 1000, 86, 92);
  bloco(capitulos[0].legenda, 113, 885, 790, 32, 500, BRANCO, 3, 43);
  restaurar(g);
  g = subir(fase(t,.63f,.72f), 63);
  sala(1208,632,estagio,t);
  restaurar(g);
  g = subir(fase(t,1.25f,.51f), -32);
  painelEscuro((GfxRect){1414,96,385,83},42);
  pessoa(1, 1425,105,64);
  if (estagio == 3) marcaOk(1469,148,18,MENTA);
  texto(estagio == 3 ? N21_PRONTOS : estagio == 2 ? N21_ANA : "Convite enviado",
        1504, 123, 269, 22,600, BRANCO);
  restaurar(g);
}

static void aoVivo(float x, float y, int ligado) {
  placa((GfxRect){x,y,ligado ? 132 : 110,45}, 23, NV_C_GLASS_BG,.88f);
  if (ligado) placa((GfxRect){x+17,y+16,13,13},7,NV_C_AC_CARMESIM,1);
  meio(ligado ? "Ao vivo" : "Prévia",x+(ligado ? 36 : 8),y+9,ligado ? 84 : 94,21,600,BRANCO);
}
static void canal(int i, GfxRect r, int ligado, float t, int pequeno) {
  Grupo g = grupo(r.x,r.y,r.w / 690,1);
  GfxRect quadro = {0,0,690,388};
  if (ligado) fluxo00_elevar(quadro,30,1);
  foto(canais[i],quadro,30,1);
  placa(quadro,30,TINTA,ligado ? .08f : .32f);
  sombraLeitura(quadro,30,.48f,.7f);
  aoVivo(26,23,ligado);
  texto(esportes[i],30,327,436,pequeno ? 34 : 28,600,BRANCO);
  if (ligado && !pequeno) {
    for (int j = 0; j < 5; ++j) {
      float h = 6 + 21 * (.5f + .5f * sinf(t * 13 + j * 5));
      placa((GfxRect){539 + j * 6,343 - h * .5f,3,h},1.5f,BRANCO,.87f);
    }
    direita("12:42",586,326,75,25,600,BRANCO);
  }
  borda(quadro,30,ligado ? 4 : 1.2f, ligado ? .97f : .16f);
  restaurar(g);
}
static void cenaCanais(float t, int n) {
  fundoCinema(1,t);
  Grupo g = subir(fase(t,.05f,.47f),27);
  seloCena(1,n,261,49);
  texto(capitulos[1].chamada,257,92,737,66,700,BRANCO);
  bloco(capitulos[1].legenda,1020,68,622,28,500,BRANCO,3,38);
  restaurar(g);
  int ligado = t > 3.55f;
  for (int i = 0; i < 4; ++i) {
    float k = fase(t,.45f + .16f * i,.75f);
    float foco = fase(t,3.55f,.44f);
    float cresce = i == 1 ? foco : i ? 0 : 1 - foco;
    g = subir(k,50);
    canal(i, (GfxRect){260 + 710 * (i % 2) - 6 * cresce,
                        201 + 409 * (i / 2) - 3 * cresce,690 + 12 * cresce,388},
          i == ligado,t,0);
    restaurar(g);
  }
}

static void tempoFilme(char *dst, size_t tam, int minutos) {
  snprintf(dst, tam, i18n("%d h %d min"), minutos / 60, minutos % 60);
}
static void dataFilme(char *dst, size_t tam, int i) {
  const int dias[] = {5,12,18};
  int idioma = ajustes_idioma();
  idioma_data_curta(idioma,dias[i],idioma_mes_curto(idioma,11),0,dst,tam);
}
static const int minutos[] = {166,169,106};

static void cenaDiario(float t, int n) {
  char total[64];
  fundoCinema(2,t);
  Grupo g = subir(fase(t,.1f,.50f), 30);
  seloCena(2,n,114,134);
  manchete(capitulos[2].chamada,2,108,189,632,96,104);
  bloco(capitulos[2].legenda,113,459,542,32,500,SUAVE,4,43);
  pessoa(0,113,708,77);
  texto("Dezembro",207,714,430,26,600,BRANCO);
  texto("Meu perfil",207,751,430,22,500,SUAVE);
  restaurar(g);
  const float p[] = {0,.16f,.84f,1};
  const unsigned c[] = {
    fluxo00_alfa(NV_C_AV_STUDIO_BTN_FG,0), fluxo00_alfa(NV_C_AV_STUDIO_BTN_FG,.486f),
    NV_C_AV_STUDIO_BTN_FG,fluxo00_alfa(NV_C_AV_STUDIO_BTN_FG,0)
  };
  gfx_degrade((GfxRect){716,766,1159,2.5f},1,1,4,p,c);
  int soma = 0;
  for (int i = 0; i < 3; ++i) {
    char data[32], tempo[64];
    dataFilme(data,sizeof data,i);
    tempoFilme(tempo,sizeof tempo,minutos[i]);
    float k = fase(t,.51f + i * 1.4f,.72f), x = 805 + 323 * i;
    if (k > .44f) soma += minutos[i];
    g = subir(k,55);
    GfxRect poster = {x,234,283,430};
    fluxo00_sombra(poster,24,9,25,NV_C_FLOW00_SHADOW,.8f);
    foto(post[i],poster,24,1);
    borda(poster,24,1.5f,.20f);
    restaurar(g);
    g = grupo(0,0,1,k);
    luz((GfxRect){x + 84,709,116,116},tons[2],.52f);
    placa((GfxRect){x + 130,755,23,23},12,tons[2],1);
    meio(data,x,807,283,28,600,BRANCO);
    // A duração fica fora do cartaz, onde não cobre o nome do filme.
    meio(tempo,x,849,283,23,500,SUAVE);
    restaurar(g);
  }
  tempoFilme(total,sizeof total,soma);
  g = subir(fase(t,.62f,.48f),15);
  texto(total,108,809,565,94,700,BRANCO);
  restaurar(g);
}

// Uma instalação anterior à estreia ainda consegue mostrar a ordem da
// trilogia enquanto o pacote não trouxer os cartazes correspondentes.
static void cartazSaga(int indice, GfxRect r, float raio, float a) {
  if (foto(post[indice],r,raio,a) || indice < 9) return;
  const char *const numeros[] = {"I","II","III"};
  placa(r,raio,NV_C_AJ_PECA_FUNDO_1,a);
  borda(r,raio,2,.2f*a);
  meio(numeros[indice-9],r.x,r.y+r.h*.5f-32,r.w,52,700,OURO);
}

static void cenaConquistas(float t, int n) {
  fundoCinema(3,t);
  Grupo g = subir(fase(t,.1f,.6f),27);
  seloCena(3,n,114,119);
  manchete(capitulos[3].chamada,3,108,192,825,88,94);
  bloco(capitulos[3].legenda,113,438,841,32,500,SUAVE,3,44);
  restaurar(g);
  for (int i = 0; i < 3; ++i) {
    g = subir(fase(t,.7f + .32f * i,.56f),38);
    GfxRect r = {114+i*152,598,137,204};
    cartazSaga(9+i,r,15,1);
    if (i == 2) {
      placa(r,15,TINTA,.46f);
      borda((GfxRect){r.x-6,r.y-6,r.w+12,r.h+12},20,3.5f,fase(t,3.35f,.45f));
    } else marcaOk(r.x+92,608,36,NV_C_P8_DUST);
    restaurar(g);
  }
  g = subir(fase(t,1.68f,.55f),22);
  texto(N21_DEMO,575,626,465,30,600,BRANCO);
  texto(N21_FILMES,575,678,396,25,500,SUAVE);
  for (int i = 0; i < 3; ++i)
    barra((GfxRect){575+100*i,734,92,7}, OURO, i == 2 ? 0 : fase(t,1.97f+.68f*i,.84f));
  restaurar(g);
  g = subir(fase(t,3.36f,.59f),19);
  float w = texto("A seguir",114,860,226,25,500,SUAVE);
  texto(N21_ULTIMO,144+w,860,605,25,600,BRANCO);
  restaurar(g);
  float k = fase(t,.33f,1.06f), dy = 9 * sinf(t * 1.4f);
  luz((GfxRect){1136,786,528,76},NV_C_SENSE_ATENCAO,.27f + .004f * dy);
  g = grupo(1398 * .18f * (1-k), 573 * .18f * (1-k)+dy, .82f+.18f*k,k);
  figura(RECURSO "saga.png",(GfxRect){1098,223,598,565},1);
  float brilhou = fmaxf(0,cosf(t * 1.5f));
  luz((GfxRect){1124+t*45,271,181,148},NV_C_P8_DUST,.26f*brilhou);
  restaurar(g);
  g = subir(fase(t,1.4f,.61f),21);
  meio(N21_MEDALHA,1020,857,760,32,700,NV_C_P8_DUST);
  meio(N21_OURO,1020,907,760,25,500,NV_C_P8_CINEMA_KICKER);
  restaurar(g);
}

static void cenaAcervo(float t, int n) {
  const int capas[] = {
    2,5,3,10,11, 0,1,8,9,7, 4,6,2,11,1,
    5,0,7,3,8, 2,10,4,6,9, 1,3,11,5,0
  };
  placa(PALCO,0,NV_C_GLASS_BG,1);
  GfxRect centro = lugar((GfxRect){1380,540,1,1});
  gfx_girar(-.098f,centro.x,centro.y);
  for (int col = 0; col < 6; ++col) {
    float y = -426 + (col % 2 ? 20 * t : 145 - 20 * t);
    for (int lin = 0; lin < 5; ++lin) {
      GfxRect r = {720 + col * 249,y + lin * 365,226,343};
      cartazSaga(capas[col*5+lin],r,20,.72f);
    }
  }
  gfx_sem_girar();
  const float px[] = {.32f,.42f,.62f,1}, py[] = {0,.43f,.66f,1};
  const unsigned cx[] = {
    NV_C_GLASS_BG, fluxo00_alfa(NV_C_GLASS_BG,.91f),
    fluxo00_alfa(NV_C_GLASS_BG,.149f), fluxo00_alfa(NV_C_GLASS_BG,.067f)
  };
  const unsigned cy[] = {
    fluxo00_alfa(NV_C_GLASS_BG,.541f), fluxo00_alfa(NV_C_GLASS_BG,.031f),
    fluxo00_alfa(NV_C_GLASS_BG,.031f), fluxo00_alfa(NV_C_GLASS_BG,.855f)
  };
  gfx_degrade_par(PALCO,0,4,px,cx,4,py,cy);
  Grupo g = subir(fase(t,.08f,.60f),32);
  seloCena(4,n,114,195);
  manchete(capitulos[4].chamada,2,108,278,608,94,100);
  bloco(capitulos[4].legenda,114,541,592,30,500,BRANCO,3,43);
  restaurar(g);
  g = subir(fase(t,2.2f,.67f),19);
  placa((GfxRect){114,750,616,1},0,BRANCO,.28f);
  texto("Coleções",114,787,599,25,600,BRANCO);
  bloco(N21_CATALOGO,114,833,594,26,500,SUAVE,3,36);
  restaurar(g);
  g = subir(fase(t,1.1f,.74f),75);
  painelEscuro((GfxRect){1040,588,699,191},39);
  foto(post[3],(GfxRect){1069,612,96,142},11,1);
  texto("A Chegada",1190,619,373,32,600,BRANCO);
  texto("Jellyfin",1190,671,353,24,600,BRANCO);
  icone("aj_captions",1190,716,33,BRANCO);
  texto("Português",1240,715,298,24,600,BRANCO);
  if (t >= 2.06f) marcaOk(1634,653,63,BRANCO);
  restaurar(g);
}

static void colunaCinema(float x, float w, const char *titulo, const char *const *rotulos,
                         int n, int sel, float k, int aceso) {
  Grupo g = grupo(x + (1-k)*84,341,1,k);
  GfxRect p = {0,0,w,590};
  placa(p,42,NV_C_GLASS_SOLID,.79f);
  placa(p,42,BRANCO,.057f);
  borda(p,42,1.5f,.17f);
  texto(titulo,45,39,w-95,34,700,BRANCO);
  for (int i = 0; i < n; ++i) {
    float y = 125 + i * 85;
    if (i == sel) {
      placa((GfxRect){24,y,w-48,72},36,BRANCO,aceso ? 1 : .16f);
      icone("aj_chevron-right",w-74,y+24,24,aceso ? TINTA : BRANCO);
    }
    texto(rotulos[i],50,y+20,w-135,24,600,i == sel && aceso ? TINTA : BRANCO);
  }
  restaurar(g);
}
static const char *const reproducao[] = {"Pular abertura", "Próximo episódio", "Qualidade", "Áudio"};
static void cenaAjustes(float t, int n) {
  fundoCinema(5,t);
  Grupo g = subir(fase(t,.02f,.55f),22);
  seloCena(5,n,114,95);
  texto(capitulos[5].chamada,109,151,884,82,700,BRANCO);
  bloco(guia.infantil ? temas[AJUSTES].resumo : capitulos[5].legenda,1064,132,723,32,500,BRANCO,3,44);
  restaurar(g);
  float a = fase(t,.4f,.6f), b = fase(t,1.87f,.63f), c = fase(t,3.63f,.66f);
  if (guia.infantil) {
    colunaCinema(296,642,"Ajustes",linhasAjustes,2,0,a,b < .5f);
    colunaCinema(972,642,"Reprodução",reproducao,4,0,b,1);
    return;
  }
  colunaCinema(116,516,"Ajustes",linhasAjustes,5,2,a,b < .5f);
  colunaCinema(648,490,"Fontes e addons",linhasFontes,
               sizeof linhasFontes/sizeof *linhasFontes,0,b,c < .5f);
  g = grupo(1154 + 85 * (1-c),341,1,c);
  GfxRect p = {0,0,650,590};
  placa(p,42,fluxo00_alfa(NV_C_HOME21_C_1C222E,0.953f),1);
  borda(p,42,1.5f,.18f);
  figura("aiostreams/logo.png",(GfxRect){62,42,46,46},1);
  texto("AIOStreams",134,44,440,34,700,BRANCO);
  texto("Visão geral",47,136,554,26,600,BRANCO);
  for (int i = 0; i < 3; ++i) {
    int y = 183 + i*56;
    placa((GfxRect){46,y,558,1},0,BRANCO,.13f);
    texto(linhasAio[i],46,y+12,381,23,500,SUAVE);
    if (!i) direita("Ativo",431,y+12,166,23,600,MENTA);
    else icone("aj_chevron-right",567,y+15,23,BRANCO);
  }
  placa((GfxRect){40,412,572,91},46,BRANCO,t >= 4.39f ? 1 : .17f);
  etiqueta((GfxRect){40,412,572,91},"Conectar pelo celular","aj_smartphone",26,t >= 4.39f ? TINTA : BRANCO);
  meio("Configuração no celular",46,525,558,22,500,SUAVE);
  restaurar(g);
}

static void cena(int numero, float tempo) {
  if (numero == 0 || numero == cenaFinal()) { extremos(tempo, numero != 0); return; }
  switch (guia.caps[numero - 1]) {
    case 0: cenaSala(tempo,numero); break;
    case 1: cenaCanais(tempo,numero); break;
    case 2: cenaDiario(tempo,numero); break;
    case 3: cenaConquistas(tempo,numero); break;
    case 4: cenaAcervo(tempo,numero); break;
    case 5: cenaAjustes(tempo,numero); break;
  }
}

// A prévia no índice e o filme em pausa usam literalmente os mesmos nós do
// palco, inclusive quando o perfil tem uma sequência mais curta.
static void trecho(GfxRect r, int numero, float tempo) {
  Grupo g = grupo(r.x,r.y,r.w / 1920,1);
  GfxRecorteAnt antigo = gfx_recorte_dentro(0,0,1920,1080);
  cena(numero,tempo);
  gfx_recorte_voltar(antigo);
  restaurar(g);
}
