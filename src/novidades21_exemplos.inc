// As mesmas peças montam a prévia do índice e o exemplo acionado por OK.
// Palco interno de 820 × 552. Os controles dentro dele são ilustrações.
// Cada interação altera só o passo em Guia, nem sequer abre o player.
static void linhaTema(int f, GfxRect r, const char *nome, const char *resumo, int tema,
                      int selecionado, int segundo);

static float passoEm(float atraso) {
  return guia.manual ? 1 : fase(guia.tempoPasso, atraso, .32f);
}

static void amostraSala(int passo) {
  GfxRect r = {6,32,813,467};
  foto(FOTO_SALA,r,24,1);
  sombraLeitura(r,24,.41f,.95f);
  figura(LOGO_SALA,(GfxRect){42,287,192,103},1);
  char tempo[80];
  tempoFilme(tempo,sizeof tempo,minutos[2]);
  texto(tempo,45,406,229,21,500,SUAVE);
  if (!passo) {
    controleFalso((GfxRect){539,410,243,55},temas[JUNTOS].nome,"aj_users",1);
    painelEscuro((GfxRect){619,52,178,56},28);
    icone("aj_users",637,67,25,BRANCO);
    texto("21:33",675,68,59,20,600,BRANCO);
    pessoa(0,746,59,42);
    return;
  }
  Grupo g = grupo(366,137+22*(1-passoEm(0)),.77f,.65f+passoEm(0)*.35f);
  sala(0,0,passo,0);
  restaurar(g);
  controleFalso((GfxRect){373,433,431,59},passo==3 ? "Reproduzir" : temas[JUNTOS].passos[passo],
                passo==3 ? "aj_play" : passo==2 ? "aj_check" : "aj_users",1);
  if (passo == 2 || passo == 3) {
    g = subir(passoEm(.05f),-21);
    painelEscuro((GfxRect){403,53,411,67},34);
    pessoa(1,417,59,54);
    texto(passo == 2 ? N21_ANA : N21_PRONTOS,488,72,302,22,600,BRANCO);
    restaurar(g);
  }
}
static void amostraCanais(int passo) {
  texto(temas[MULTIVIEW].nome,0,0,486,32,600,BRANCO);
  controleFalso((GfxRect){621,0,87,47},"1 × 2",NULL,!passo);
  controleFalso((GfxRect){720,0,100,47},"2 × 2",NULL,!!passo);
  for (int i=0;i<(passo ? 4 : 2);i++) {
    Grupo g = subir(passoEm(.044f*i),18);
    canal(i,(GfxRect){(i%2)*419,(passo?74:170)+(i/2)*241,401,225},i==(passo==2),0,1);
    restaurar(g);
  }
}
// Para obras de exemplo sem título no catálogo de traduções, usar o nome
// original do cartaz nos idiomas em que o título local é desconhecido.
static int titulosEmPortugues(void) {
  int idioma = ajustes_idioma();
  return idioma == IDIOMA_PT || idioma == IDIOMA_PTPT;
}
static const char *tituloSala(void) { return titulosEmPortugues() ? "Vidas Passadas" : "Past Lives"; }

static void amostraDiario(int passo) {
  const char *const nomes[] = {"Duna: Parte 2","Interestelar",tituloSala()};
  const char *const fotos[] = {"guia20/dune-part-two-hero.jpg",FOTO_ESPACO,FOTO_SALA};
  char sessoes[64], tempo[72], data[32], total[156];
  GfxRect r = {0,13,820,528};
  foto(FOTO_SALA,r,24,1);
  const float p[] = {0,.61f,1};
  const unsigned c[] = {fluxo00_alfa(NV_C_P8_CINEMA_SCRIM_L,0.839f),NV_C_PANEL,NV_C_AJ_PECA_FUNDO_2};
  gfx_degrade(r,24,0,3,p,c);
  texto("Dezembro",32,41,355,36,700,BRANCO);
  snprintf(sessoes,sizeof sessoes,i18n("%d sessões"),3);
  tempoFilme(tempo,sizeof tempo,441);
  snprintf(total,sizeof total,"%s   ·   %s",sessoes,tempo);
  direita(total,410,53,375,22,500,SUAVE);
  for (int dia=1;dia<=31;dia++) {
    float h = passo ? 30 : 30*passoEm(.009f*dia);
    if (h>1) placa((GfxRect){33+(dia-1)*24.45f,140-h,18.2f,h},5,
                   dia==5 || dia==12 || dia==18 ? OURO : NV_C_GLASS_CHIP,1);
  }
  for (int i=0;i<3;i++) {
    float x = 32+i*254;
    foto(fotos[i],(GfxRect){x,179,231,205},15,1);
    dataFilme(data,sizeof data,i);
    tempoFilme(tempo,sizeof tempo,minutos[i]);
    texto(data,x,406,109,19,500,MUTED);
    direita(tempo,x+111,406,120,19,500,MUTED);
    texto(nomes[i],x,441,232,24,600,BRANCO);
  }
  if (!passo) return;
  Grupo g = subir(passoEm(0),27);
  painelEscuro((GfxRect){309,58,511,467},26);
  texto(data,337,82,439,22,500,MUTED);
  texto(nomes[2],337,121,447,34,700,BRANCO);
  foto(FOTO_SALA,(GfxRect){337,185,455,175},14,1);
  tempoFilme(tempo,sizeof tempo,minutos[2]);
  texto(passo == 1 ? tempo : "Histórico",337,393,450,24,600,BRANCO);
  if (passo == 1) {
    texto("2023",337,437,67,21,500,SUAVE);
    texto("Drama",415,437,365,21,500,SUAVE);
  }
  else bloco(temas[DIARIO].resumo,337,436,450,21,500,SUAVE,2,27);
  restaurar(g);
}
static void amostraConquistas(int passo) {
  if (!passo) {
    const char *const imagens[] = {"conquistas/director-n-gold.png","conquistas/saga-gold.png","conquistas/award-gold.png"};
    const char *const nomes[] = {"Diretor","Sagas","Prêmios"};
    luz((GfxRect){0,0,820,552},OURO,.24f);
    for (int i=0;i<3;i++) {
      float d = i==1 ? 358 : 202, x = i==0 ? 0 : i==1 ? 231 : 618, y = i==1 ? 50 : 150;
      Grupo g = subir(passoEm(i==1 ? 0 : .11f),37);
      figura(imagens[i],(GfxRect){x,y,d,d},1);
      meio(nomes[i],x,y+d+5,d,i==1 ? 30 : 23,600,BRANCO);
      restaurar(g);
    }
    return;
  }
  const char *const nomes[] = {"A Sociedade do Anel", "As Duas Torres", N21_ULTIMO};
  painelEscuro((GfxRect){0,0,820,551},26);
  luz((GfxRect){0,0,820,406},OURO,.17f);
  texto(N21_DEMO,30,29,510,32,700,BRANCO);
  direita(N21_FILMES,570,33,214,23,500,SUAVE);
  barra((GfxRect){32,94,756,6},OURO,2.0f/3);
  for (int i=0;i<3;i++) {
    Grupo g = subir(passoEm(i*.04f),22);
    int x = 35+254*i;
    cartazSaga(9+i,(GfxRect){x+10,130,216,314},14,1);
    meio(nomes[i],x,468,237,21,600,BRANCO);
    if (i<2) marcaOk(x+176,144,36,MENTA);
    else if (passo==2) controleFalso((GfxRect){x+26,375,187,51},"A seguir","aj_play",1);
    restaurar(g);
  }
}
static void amostraAcervo(int colecao, int passo) {
  const char *const nomes[] = {"Interestelar",tituloSala(),"A Chegada","Batman"};
  const char *const generos[] = {"Ficção científica","Drama","Ficção científica","Ação"};
  const char *const anos[] = {"2014","2023","2016","2022"};
  const char *const estados[] = {"Assistindo","Visto","Para ver","Para ver"};
  const char *modo = colecao ? (passo ? "Ficção científica" : "Gêneros") : passo ? "Lista compacta" : "Cartazes";
  painelEscuro((GfxRect){0,0,820,551},24);
  luz((GfxRect){0,0,820,480},NV_C_P8_VEIL_PAL_3,.16f);
  texto(colecao ? "Favoritos" : "Biblioteca",31,32,415,34,700,BRANCO);
  controleFalso((GfxRect){538,30,247,49},modo,colecao ? "aj_layers" : passo ? "aj_list" : "aj_layout-grid",0);
  for (int i=0;i<4;i++) {
    if (colecao && passo && (i&1)) continue;
    Grupo g = subir(passoEm(.04f*i),16);
    if (!colecao && passo) {
      int y = 111+i*102;
      placa((GfxRect){24,y,772,96},16,BRANCO,i%2 ? .03f : .06f);
      foto(post[i+1],(GfxRect){36,y+8,52,79},6,1);
      texto(nomes[i],110,y+18,412,22,600,BRANCO);
      texto(anos[i],110,y+51,57,19,500,MUTED);
      texto(generos[i],182,y+51,343,19,500,MUTED);
      direita(estados[i],552,y+31,219,21,500,i==1 ? MENTA : SUAVE);
    } else {
      int x = 30+(passo ? i/2 : i)*192;
      foto(post[i+1],(GfxRect){x,130,177,266},15,1);
      texto(nomes[i],x,416,181,21,600,BRANCO);
      texto(anos[i],x,453,175,19,500,MUTED);
    }
    restaurar(g);
  }
  if (colecao && passo) {
    char n[72];
    snprintf(n,sizeof n,i18n("%d títulos"),2);
    meio(n,450,239,318,27,600,BRANCO);
  }
}
static void amostraPerfil(int passo) {
  painelEscuro((GfxRect){98,24,629,506},36);
  pessoa(passo ? 2 : 0,311,44,208);
  meio(passo ? "José" : "Henrique",117,260,591,36,700,BRANCO);
  placa((GfxRect){132,333,561,1},0,BRANCO,.16f);
  Grupo g = subir(passoEm(.04f),16);
  if (passo) {
    icone("aj_lock-keyhole",395,357,36,BRANCO);
    meio("Protegido por PIN",116,420,593,24,600,BRANCO);
  } else {
    char tempo[80];
    tempoFilme(tempo,sizeof tempo,441);
    const char *const valores[] = {"3",tempo,"1"};
    const char *const rotulos[] = {"Assistidos","Diário","Jornada"};
    for (int i=0;i<3;i++) {
      meio(valores[i],107+i*204,377,204,27,600,BRANCO);
      meio(rotulos[i],107+i*204,424,204,20,500,MUTED);
    }
  }
  restaurar(g);
}
static void amostraAjustes(int passo) {
  static const char *const opcoes[] = {"Aparência","Reprodução","Áudio","Legendas"};
  painelEscuro((GfxRect){0,24,820,493},32);
  for (int j=0;j<2;j++) {
    int sel = j ? (passo ? 0 : -1) : 1;
    Grupo g = grupo(j ? 428+(1-passoEm(.06f))*28 : 24,62,1,j ? passoEm(.06f) : 1);
    texto(j ? "Reprodução" : "Ajustes",14,0,345,29,700,BRANCO);
    for (int i=0;i<4;i++) {
      int ativo = i==sel && j==passo;
      int y = 70+i*78;
      if (i==sel) placa((GfxRect){0,y,364,68},15,BRANCO,ativo ? 1 : .14f);
      texto(j ? reproducao[i] : opcoes[i],18,y+20,295,22,600,ativo ? TINTA : BRANCO);
      icone("aj_chevron-right",321,y+22,22,ativo ? TINTA : MUTED);
    }
    restaurar(g);
  }
}
static void amostraAio(int passo) {
  const char *const opcoes[] = {"Configuração","Serviços","Catálogos","Em alta","Filmes","Séries"};
  const char *const icones[] = {"aj_badge-check","aj_server","aj_library","aj_sparkles","aj_film","aj_tv"};
  char n[72];
  snprintf(n,sizeof n,i18n("%d de %d"),2,3);
  const char *const rotulos[] = {"Conectado","Ativo",n,"Visível","Visível","Oculto"};
  GfxRect r = {0,18,820,516};
  foto("aiostreams/backdrop.jpg",r,24,1);
  placa(r,24,NV_C_GLASS_BG,.49f);
  figura("aiostreams/logo.png",(GfxRect){33,56,60,60},1);
  texto("AIOStreams",108,66,477,32,700,BRANCO);
  texto(passo ? "Catálogos" : "Visão geral",36,157,683,26,600,SUAVE);
  for (int i=0;i<3;i++) {
    Grupo g = subir(passoEm(i*.05f),15);
    int j = i+passo*3, y = 210+i*98;
    placa((GfxRect){30,y,760,84},17,BRANCO,.07f);
    icone(icones[j],53,y+29,26,BRANCO);
    texto(opcoes[j],99,y+27,380,23,600,BRANCO);
    direita(rotulos[j],524,y+27,235,23,600,j==5 ? MUTED : MENTA);
    restaurar(g);
  }
}
static void faixaExemplo(int servidor, int passo) {
  const char *const idiomas[] = {"Português (Brasil)","Português (Brasil)","Português (Portugal)"};
  const char *const doServidor[] = {"Português","Inglês","Desativado"};
  Grupo g = grupo(356,servidor ? 136 : 58,1,passoEm(0));
  painelEscuro((GfxRect){0,0,435,299},24);
  icone("aj_captions",23,22,28,BRANCO);
  texto("Legendas",67,22,338,23,600,BRANCO);
  for (int j=0;j<3;j++) {
    int y = 74+69*j, on = j==(passo && !servidor ? 2 : 0);
    placa((GfxRect){17,y,401,62},18,BRANCO,on ? 1 : .04f);
    texto(servidor ? doServidor[j] : idiomas[j],37,y+17,servidor ? 150 : 312,21,500,on ? TINTA : BRANCO);
    if (servidor && j<2) direita("Servidor",192,y+18,144,20,500,on ? TINTA : MUTED);
    if (on) icone("aj_check",367,y+17,26,TINTA);
  }
  restaurar(g);
}
static void amostraReproducao(int tema, int passo) {
  const char *const fotos[] = {FOTO_CHEGADA,RECURSO "nope-hero.jpg",FOTO_SALA,"guia20/andor-hero.jpg","guia20/the-batman-hero.jpg"};
  GfxRect r = {0,25,820,493};
  foto(fotos[tema-SERVIDOR],r,24,1);
  const float p[] = {0,.45f,1};
  const unsigned c[] = {
    fluxo00_alfa(NV_C_P8_VEIL_BASE,.639f), fluxo00_alfa(NV_C_P8_VEIL_BASE,0),
    fluxo00_alfa(NV_C_P8_VEIL_BASE,.949f)
  };
  gfx_degrade(r,24,0,3,p,c);
  switch (tema) {
    case SERVIDOR:
      texto("Jellyfin",30,53,156,22,600,BRANCO);
      icone("aj_chevron-right",125,55,22,MUTED);
      texto("Filmes",166,53,368,22,600,BRANCO);
      texto("A Chegada",30,363,288,40,700,BRANCO);
      texto("2016",30,432,66,22,500,SUAVE);
      texto("Ficção científica",109,432,356,22,500,SUAVE);
      if (passo) faixaExemplo(1,0);
      break;
    case EPISODIO: {
      char temporada[96], episodio[96];
      snprintf(temporada,sizeof temporada,i18n("Temporada %d"),1);
      snprintf(episodio,sizeof episodio,i18n("Episódio %d"),6+passo);
      texto("Anime",33,65,480,26,600,BRANCO);
      texto(temporada,33,299,390,23,500,SUAVE);
      texto(episodio,31,340,430,52,700,BRANCO);
      barra((GfxRect){35,444,750,6},BRANCO,passo ? .02f : .978f);
      controleFalso((GfxRect){495,350,283,55},passo ? temporada : "Próximo episódio",
                    passo ? "aj_check" : "aj_skip-forward",1);
      break;
    }
    case LEGENDAS:
      faixaExemplo(0,passo);
      figura(LOGO_SALA,(GfxRect){35,308,205,100},1);
      texto(passo ? "Português (Portugal)" : "Português (Brasil)",35,440,714,23,600,BRANCO);
      break;
    case TRAILER:
      figura("guia20/andor-logo.png",(GfxRect){25,315,249,102},1);
      controleFalso((GfxRect){30,435,196,56},"Ver trailer","aj_play",1);
      if (passo) {
        painelEscuro((GfxRect){360,236,433,228},27);
        icone("aj_languages",389,262,34,BRANCO);
        texto("YouTube",389,323,373,28,600,BRANCO);
        texto("Idioma do áudio do trailer",389,387,373,21,500,SUAVE);
      }
      break;
    case PROTETOR:
      icone("aj_play",32,421,28,BRANCO);
      barra((GfxRect){75,433,580,5},BRANCO,passo ? .73f : .64f);
      texto(passo ? "1:57:10" : "1:48:00",682,421,111,21,600,BRANCO);
      painelEscuro((GfxRect){27,56,408,72},24);
      icone(passo ? "aj_circle-check" : "aj_tv",49,78,28,passo ? MENTA : BRANCO);
      texto(N21_TOCANDO,93,77,320,23,600,BRANCO);
      break;
  }
}

static void amostra(float x, float y, int tema, int passo, int f) {
  Grupo g = grupo(x,y+17*(1-passoEm(0)),1,.62f+.38f*passoEm(0));
  alvo((GfxRect){0,0,820,552},f);
  switch (tema) {
    case JUNTOS: amostraSala(passo); break;
    case MULTIVIEW: amostraCanais(passo); break;
    case DIARIO: amostraDiario(passo); break;
    case CONQUISTAS: amostraConquistas(passo); break;
    case BIBLIOTECA: case COLECOES: amostraAcervo(tema==COLECOES,passo); break;
    case PERFIS: amostraPerfil(passo); break;
    case AJUSTES: amostraAjustes(passo); break;
    case AIO: amostraAio(passo); break;
    default: amostraReproducao(tema,passo); break;
  }
  restaurar(g);
}

static void indice(void) {
  int i = guia.local.indice, tema = guia.itens[i], categoria = secao(tema);
  int ini = primeiro(categoria), fim = primeiro(categoria+1);
  const Tema *item = &temas[tema];
  // No passeio, as bordas acompanham o índice e o detalhe dos destaques.
  int rt = noPasseio();
  if (rt) palcoPasseio(N21_TODOS,tons[tema%6]);
  else {
    luz((GfxRect){721,92,1140,946},tons[tema%6],.12f);
    topo(N21_TITULO,N21_TODOS);
  }
  texto(N21_TEMAS,rt ? 114 : 104,rt ? 135 : 122,793,52,700,BRANCO);
  float x = rt ? 112 : 105;
  const int largura[] = {184,220,178};
  for (int j=0;j<3;j++) {
    botao(ABA+j,(GfxRect){x,225,largura[j],52},secoes[j],NULL);
    if (j==categoria) placa((GfxRect){x+32,269,largura[j]-64,2},1,
                            guia.local.foco != j ? BRANCO : rt ? tintaPasseio() : foco_tinta(),1);
    x += largura[j]+11;
  }
  for (int j=ini;j<fim;j++) {
    int id = guia.itens[j];
    linhaTema(ITEM+j-ini,(GfxRect){rt ? 112 : 101,321+(j-ini)*94,rt ? 718 : 729,89},
              temas[id].nome,temas[id].resumo,id,j==i,-1);
  }
  bloco(N21_REVER_TEXTO,rt ? 118 : 113,960,770,21,500,MUTED,2,28);
  icone(item->icone,966,152,30,BRANCO);
  texto(item->nome,1016,150,777,27,600,BRANCO);
  amostra(966,219,tema,0,IND_ABRIR);
  bloco(item->resumo,969,796,826,26,500,BRANCO,3,32);
  icone("aj_chevron-right",969,893,22,MUTED);
  texto(item->onde,1005,890,767,21,500,SUAVE);
  botao(IND_ABRIR,(GfxRect){963,940,241,56},N21_EXEMPLO,"aj_gamepad-2");
  botao(IND_CAPS,(GfxRect){1216,940,224,56},"Capítulos","aj_images");
  botao(IND_VOLTAR,(GfxRect){1452,940,172,56},"Voltar","aj_arrow-left");
}

static const char *resultado(int tema, int p) {
  if (!p) return temas[tema].resumo;
  switch (tema) {
    case JUNTOS: return p==1 ? "Sala privada" : p==2 ? N21_ANA : N21_PRONTOS;
    case MULTIVIEW: return p==1 ? N21_PREVIAS : esportes[1];
    case DIARIO: return p==1 ? tituloSala() : "Histórico";
    case CONQUISTAS: return p==1 ? N21_FILMES : N21_ULTIMO;
    case AIO: return "Catálogos";
    case PERFIS: return "Protegido por PIN";
    case EPISODIO: return temas[EPISODIO].resumo;
    case LEGENDAS: return "Português (Portugal)";
    case TRAILER: return "Idioma do áudio do trailer";
    case PROTETOR: return N21_TOCANDO;
    default: return temas[tema].passos[p-1];
  }
}

static const char *tituloExemplo(int tema) {
  switch (tema) {
    case COLECOES: return "A cara da sua coleção";
    case PERFIS: return "Cada perfil tem sua própria lista e seu progresso.";
    case AIO: return "Configurar AIOStreams";
    case SERVIDOR: return capitulos[4].chamada;
    case EPISODIO: return "Episódio certo";
    case LEGENDAS: return "Última faixa";
    case TRAILER: return "Idioma do áudio do trailer";
    case PROTETOR: return N21_TOCANDO;
    default: return capitulos[guia.caps[capDoTema(tema)]].chamada;
  }
}

static void demonstracao(void) {
  int i = guia.local.indice, tema = guia.itens[i], p = guia.local.passo;
  int proximo = i+1 < guia.nItens, retorno = deOnde() == FILME;
  const Tema *item = &temas[tema];
  const Capitulo *cap = &capitulos[guia.caps[capDoTema(tema)]];
  int destaque = cap->tema == tema;
  char n[64], info[224];
  snprintf(n,sizeof n,i18n("%d de %d"),i+1,guia.nItens);
  snprintf(info,sizeof info,"%s   ·   %s",i18n(N21_EXEMPLO),n);
  if (noPasseio()) palcoPasseio(info,tons[tema%6]);
  else {
    luz((GfxRect){672,52,1314,975},tons[tema%6],.13f);
    topo(N21_TITULO,info);
  }
  Grupo g = subir(entrada(.028f),21);
  icone(item->icone,121,230,30,BRANCO);
  texto(item->nome,170,227,687,27,600,BRANCO);
  restaurar(g);
  g = subir(entrada(.058f),19);
  bloco(tituloExemplo(tema),116,313,795,60,700,BRANCO,2,67);
  restaurar(g);
  g = subir(entrada(.087f),18);
  const char *resumo = destaque && tema<=CONQUISTAS ? cap->legenda : item->resumo;
  bloco(resumo,119,488,787,26,500,SUAVE,4,35);
  restaurar(g);
  g = subir(entrada(.104f),17);
  icone("aj_chevron-right",120,648,24,MUTED);
  texto(item->onde,156,646,704,22,500,MUTED);
  restaurar(g);
  g = subir(entrada(.132f),18);
  botao(PASSO,(GfxRect){113,777,280,59},item->passos[p],NULL);
  float w = retorno ? 220 : 165;
  botao(SEGUINTE,(GfxRect){403,777,w,59},retorno ? N21_RETORNO : proximo ? "Próximo" : "Concluir","aj_arrow-right");
  // O botão do passeio reserva mais margem. Idiomas longos pedem a sobra.
  float tudo = noPasseio() ? 206 : 168;
  botao(TUDO,(GfxRect){413+w,777,tudo,59},"Ver tudo","aj_list");
  botao(SAIR,(GfxRect){423+w+tudo,777,129,59},"Voltar",NULL);
  restaurar(g);
  amostra(988,226,tema,p,PASSO);
  int quantos = nPassos(tema);
  float tamanho = (818-11*(quantos-1))/quantos;
  for (int j=0;j<quantos;j++) {
    float fracao = j<p ? 1 : j==p ? passoEm(0) : 0;
    barra((GfxRect){988+j*(tamanho+11),812,tamanho,5},BRANCO,fracao);
  }
  // A legenda da prévia só entra quando acrescenta algo ao resumo ao lado.
  const char *legenda = resultado(tema,p);
  if (strcmp(legenda,resumo)) bloco(legenda,988,847,824,23,500,BRANCO,3,31);
  texto(N21_NOTA,119,963,806,20,500,MUTED);
  if (retorno) direita(N21_RETORNO,969,963,837,20,500,MUTED);
  else if (proximo) {
    snprintf(info,sizeof info,"%s   ·   %s",i18n("A seguir"),i18n(temas[guia.itens[i+1]].nome));
    direita(info,969,963,837,20,500,MUTED);
  }
}
