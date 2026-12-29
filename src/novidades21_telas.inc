// Capa, lista de capítulos, controles e retorno. As demonstrações ficam com
// as suas próprias peças em novidades21_exemplos.inc.
static const char *tituloCap(int cap) {
  return guia.infantil && cap == 5 ? temas[AJUSTES].nome : capitulos[cap].titulo;
}
static const char *resumoCap(int cap) {
  if (cap == 4) return capitulos[4].legenda;
  if (cap == 5 && !guia.infantil) return temas[AIO].resumo;
  return temas[capitulos[cap].tema].resumo;
}
static void destaque(int j, int tema, const char *nome, const char *frase) {
  Grupo g = subir(entrada(.145f + .052f * j), 16);
  int y = 548 + 78 * j;
  placa((GfxRect){120,y+3,46,46},23,NV_C_EO_GLASS,1);
  borda((GfxRect){120,y+3,46,46},23,1,.09f);
  icone(temas[tema].icone,132,y+15,22,BRANCO);
  texto(nome,184,y,626,21,600,BRANCO);
  texto(frase,184,y+30,629,18,500,MUTED);
  restaurar(g);
}
static void cartaoCapa(int j, GfxRect r) {
  int f = CARTAO_SALA + j;
  float k = entrada(.075f + .09f*j), sel = realce(f);
  float sc = 1 + sel * .020f - .028f*(1-k);
  float rad = j ? 22 : 30;
  Grupo g = grupo(r.x+(1-sc)*r.w/2,r.y+(1-sc)*r.h/2+22*(1-k),sc,k);
  GfxRect q = {0,0,r.w,r.h};
  alvo(q,f);
  fluxo00_sombra(q,rad,16,32,NV_C_FLOW00_SHADOW,.85f);
  if (sel > 0) fluxo00_elevar(q,rad,sel);
  if (j == 0) {
    foto(FOTO_SALA,q,rad,1);
    const float px[] = {0,.32f,.69f}, py[] = {0,.32f,.6f,.97f};
    const unsigned cx[] = {NV_C_FLOW00_HERO_SCRIM_70,NV_C_FLOW00_HERO_SCRIM_35,NV_C_FLOW00_HERO_SCRIM_OPEN};
    const unsigned cy[] = {
      fluxo00_alfa(NV_C_BG_NEUTRAL,.322f), fluxo00_alfa(NV_C_BG_NEUTRAL,.020f),
      fluxo00_alfa(NV_C_BG_NEUTRAL,.067f), NV_C_FLOW00_HERO_SCRIM_90
    };
    gfx_degrade_par(q,rad,3,px,cx,4,py,cy);
    figura(LOGO_SALA,(GfxRect){38,38,175,87},1);
    float chegou = guia.manual ? 1 : fase(guia.tempoTela,.67f,.46f);
    painelEscuro((GfxRect){555,34,385,85},43);
    pessoa(0,568,46,60);
    Grupo convidada = grupo((1-chegou)*19,0,1,.43f+.57f*chegou);
    pessoa(1,613,46,60);
    restaurar(convidada);
    texto(chegou > .5f ? N21_ANA : "Convite enviado",690,49,232,21,600,BRANCO);
    texto(chegou > .5f ? N21_DUAS : "Sala privada",690,81,232,18,500,SUAVE);
    texto("01",33,426,43,27,600,BRANCO);
    texto(temas[JUNTOS].nome,94,426,586,27,600,BRANCO);
    texto(N21_SALA,34,470,833,20,500,SUAVE);
  } else {
    if (j == 1 && guia.vivo) {
      // A tesoura cai nos dois intervalos da grade, preservando os quatro
      // cantos externos arredondados e os encontros internos retos.
      GfxRecorteAnt rec = gfx_recorte_dentro(0,0,286,225);
      foto(canais[0],(GfxRect){0,0,310,225},rad,1);
      gfx_recorte_voltar(rec);
      rec = gfx_recorte_dentro(288,0,192,112);
      foto(canais[1],(GfxRect){266,0,214,134},rad,1);
      gfx_recorte_voltar(rec);
      rec = gfx_recorte_dentro(288,114,192,111);
      foto(canais[2],(GfxRect){266,92,214,133},rad,1);
      gfx_recorte_voltar(rec);
      Grupo selo = grupo(20,16,.78f,1);
      aoVivo(0,0,1);
      restaurar(selo);
    } else {
      foto(FOTO_ESPACO,q,rad,1);
      if (j == 1) {
        int capas[] = {1,3,0,2};
        for (int i=0;i<4;i++) foto(post[capas[i]],(GfxRect){42+i*102,13,92,142},9,1);
      } else {
        const float p[] = {0,.68f,1};
        const unsigned c[] = {
          fluxo00_alfa(NV_C_AV_STUDIO_BACK_FOCUS,.639f), fluxo00_alfa(NV_C_EO_CARD,.875f),
          NV_C_FLOW00_HERO_SCRIM_95
        };
        gfx_degrade(q,rad,0,3,p,c);
        int capas[] = {3,0,2,1};
        for (int i=0;i<4;i++) {
          Grupo poster = subir(entrada(.28f+.06f*i),13);
          foto(post[capas[i]],(GfxRect){27+i*70,25,61,92},7,1);
          restaurar(poster);
        }
        luz((GfxRect){275,3,195,146},OURO,.45f);
        figura(RECURSO "saga.png",(GfxRect){318,15,128,113},1);
      }
    }
    if (j == 1) sombraLeitura(q,rad,.26f,.96f);
    texto(j == 1 ? "02" : "03",25,142,38,23,600,BRANCO);
    texto(j == 1 ? temas[guia.vivo ? MULTIVIEW : BIBLIOTECA].nome : N21_DIARIO,
          76,142,375,23,600,BRANCO);
    texto(j == 1 ? (guia.vivo ? N21_PREVIAS : N21_CAPAS) : N21_MES,25,181,433,18,500,SUAVE);
  }
  borda(q,rad,1+3*sel,.12f+(ajustes_foco_branco() ? .88f : .42f)*sel);
  restaurar(g);
}

static void capa(void) {
  luz((GfxRect){595,26,1300,882},NV_C_P8_VEIL_PAL_4,.105f);
  luz((GfxRect){927,490,931,596},NV_C_P8_VEIL_PAL_2,.12f);
  topoGuia();
  Grupo g = subir(entrada(.03f),20);
  manchete(guia.nova ? N21_PRIMEIRA : N21_CHAMADA,guia.nova ? 3 : 4,117,278,722,56,59);
  restaurar(g);
  g = subir(entrada(.07f),19);
  bloco(guia.manual ? N21_MANUAL : N21_CORPO,120,436,696,24,500,SUAVE,3,33);
  restaurar(g);
  destaque(0,JUNTOS,temas[JUNTOS].nome,N21_AMIGOS);
  destaque(1,guia.vivo ? MULTIVIEW : BIBLIOTECA,temas[guia.vivo ? MULTIVIEW : BIBLIOTECA].nome,
           guia.vivo ? N21_RODADA : temas[BIBLIOTECA].resumo);
  destaque(2,DIARIO,N21_DIARIO,N21_SAGA);
  g = subir(entrada(.26f),16);
  float w = guia.manual ? 292 : 270;
  botao(VER,(GfxRect){120,813,w,56},guia.manual ? N21_SEM : N21_VER,guia.manual ? "aj_images" : "aj_play");
  botao(ESCOLHER,(GfxRect){127+w,813,196,56},N21_ESCOLHER,NULL);
  botao(DEPOIS,(GfxRect){330+w,813,165,56},"Ver depois",NULL);
  restaurar(g);
  cartaoCapa(0,(GfxRect){870,187,980,535});
  cartaoCapa(1,(GfxRect){870,741,480,225});
  cartaoCapa(2,(GfxRect){1370,741,480,225});
}

static void linhaTema(int f, GfxRect r, const char *nome, const char *resumo, int tema,
                      int selecionado, int segundo) {
  float k = realce(f);
  int claro = k > .51f && ajustes_foco_branco();
  unsigned tinta = claro ? TINTA : BRANCO;
  alvo(r,f);
  if (selecionado && k < 1) placa(r,18,NV_C_GLASS_CHIP,1-k);
  if (k > .001f) { fluxo00_elevar(r,18,k); foco_papel(r,18,k); }
  icone(temas[tema].icone,r.x+21,r.y+31,26,tinta);
  texto(nome,r.x+68,r.y+14,r.w-185,22,600,tinta);
  if (segundo >= 0) {
    char tempo[20];
    snprintf(tempo,sizeof tempo,"0:%02d",segundo);
    direita(tempo,r.x+r.w-103,r.y+17,78,20,600,claro ? TINTA : MUTED);
  } else icone((guia.vistos & (1u<<tema)) ? "aj_circle-check" : "aj_chevron-right",
                r.x+r.w-47,r.y+32,24,tinta);
  float espaco = r.w - (segundo < 0 ? 129 : 88);
  if (txt_largura(fluxo00_txt(18,500),resumo) * escalaTexto(18) > espaco * 1.04f)
    bloco(resumo,r.x+68,r.y+43,espaco,17,500,claro ? TINTA : SUAVE,2,20);
  else texto(resumo,r.x+68,r.y+48,espaco,18,500,claro ? TINTA : SUAVE);
}

static void listaCapitulos(void) {
  int i = guia.local.indice, cap = guia.caps[i];
  luz((GfxRect){591,43,1378,968},tons[cap],.12f);
  topoGuia();
  texto(N21_CAPS,116,151,615,44,700,BRANCO);
  for (int j = 0; j < guia.nCaps; ++j) {
    int qual = guia.caps[j];
    linhaTema(j,(GfxRect){109,256+99*j,594,90},tituloCap(qual),resumoCap(qual),
              capitulos[qual].tema,j==i,inicioCena(j+1));
  }
  GfxRect mini = {760,189,1088,612};
  alvo(mini,CAP_VER);
  float k = guia.manual ? 1 : fase(guia.tempoPasso,0,.27f);
  Grupo g = grupo(0,11*(1-k),1,.60f+.4f*k);
  fluxo00_sombra(mini,22,16,32,NV_C_FLOW00_SHADOW,.92f);
  trecho(mini,i+1,6.2f);
  borda(mini,1,1.5f,.14f);
  texto(capitulos[cap].chamada,764,831,939,27,600,BRANCO);
  char s[32];
  snprintf(s,sizeof s,i18n("%d s"),8);
  direita(s,1720,835,124,23,500,MUTED);
  restaurar(g);
  botao(CAP_VOLTAR,(GfxRect){108,921,151,56},"Voltar","aj_arrow-left");
  botao(CAP_SAIR,(GfxRect){266,921,149,56},"Sair","aj_x");
  botao(CAP_VER,(GfxRect){760,921,221,56},N21_ABRIR,"aj_play");
  botao(CAP_TESTAR,(GfxRect){988,921,212,56},N21_EXEMPLO,"aj_gamepad-2");
  botao(CAP_TUDO,(GfxRect){1207,921,276,56},N21_TODOS,"aj_list");
}

static const char *nomeCena(void) {
  int cap = cenaCap();
  return cap >= 0 ? temas[capitulos[cap].tema].nome : guia.cena ? N21_SAUDACAO : "Abertura";
}

static const char *rotuloControle(int f) {
  switch (f) {
    case PAUSA:
      if (!guia.manual) return guia.pausado ? "Continuar" : "Pausar";
      if (guia.cena != guia.fim) return "Próximo";
      return unico() ? "Voltar" : "Concluir";
    case ANTERIOR: return "Anterior";
    case PROXIMO: return "Próximo";
    case TESTAR: return N21_EXEMPLO;
    case MENU: return "Capítulos";
    default: return "Sair";
  }
}
static const char *iconeControle(int f) {
  const char *const icones[] = {"aj_play","aj_skip-back","aj_skip-forward","aj_gamepad-2","aj_list","aj_x"};
  if (f == PAUSA) return guia.manual ? (guia.cena == guia.fim ? "aj_check" : "aj_arrow-right")
                                   : guia.pausado ? "aj_play" : "aj_pause";
  return icones[f];
}

static void trilha(float x, float y, float w) {
  char tempo[96], descricao[224];
  int n = guia.fim - guia.inicio + 1;
  int soma = inicioCena(guia.fim) + duracao(guia.fim) - inicioCena(guia.inicio);
  int pos = inicioCena(guia.cena) - inicioCena(guia.inicio) + (int)guia.segundos;
  if (guia.manual) {
    snprintf(tempo,sizeof tempo,i18n("%d de %d"),guia.cena - guia.inicio + 1,n);
    snprintf(descricao,sizeof descricao,"%s   ·   %s",i18n(nomeCena()),i18n(N21_SEM_MOVIMENTO));
  } else {
    snprintf(tempo,sizeof tempo,"%d:%02d / %d:%02d",pos/60,pos%60,soma/60,soma%60);
    snprintf(descricao,sizeof descricao,"%s",i18n(nomeCena()));
  }
  linhaBruta(descricao,x,y,w-225,28,600,BRANCO,0);
  direita(tempo,x+w-213,y+3,213,22,500,SUAVE);
  float trechoW = (w-11*(n-1))/n;
  for (int j=0;j<n;j++) {
    int c = guia.inicio+j;
    float fracao = guia.cena > c ? 1 : guia.cena < c ? 0 : guia.manual ? 1 : (float)guia.segundos / duracao(c);
    barra((GfxRect){x+j*(trechoW+11),y+55,trechoW,5},BRANCO,fracao);
  }
}

static void telaFilme(void) {
  float k = guia.aberturaPainel;
  if (k < .002f) k = 0;
  if (k > .998f) k = 1;
  float t = guia.manual ? 6.2f : (float)guia.segundos;
  GfxRect r = {225*k,34*k,1920-450*k,1080-253.125f*k};
  alvo(PALCO,-1);
  trecho(r,guia.cena,t);
  if (k > 0) {
    const int larguras[] = {201,182,184,241,191,137};
    float x = 96;
    Grupo g = grupo(0,125*(1-k),1,k);
    trilha(97,891,1726);
    for (int f = PAUSA; f <= VOLTAR; ++f) {
      if (!controle(f)) continue;
      if (f == VOLTAR) x = 1823-larguras[f];
      botao(f,(GfxRect){x,973,larguras[f],60},rotuloControle(f),iconeControle(f));
      x += larguras[f]+13;
    }
    restaurar(g);
  } else if (guia.aviso > 0 && !guia.manual) {
    float a = fase(guia.aviso,0,.42f);
    Grupo g = grupo(0,0,1,a);
    painelEscuro((GfxRect){408,976,1104,61},31);
    meio(N21_DICA,438,992,1044,22,500,BRANCO);
    restaurar(g);
  }
}

static void fim(void) {
  const ContaPerfil *perfil = guia.antes ? NULL : perfis_item_ativo();
  const char *nome = perfil && perfil->nome[0] ? perfil->nome : NULL;
  luz((GfxRect){715,88,1238,952},guia.nova ? NV_C_P8_VEIL_SKY : NV_C_ADDON_OCHRE,.19f);
  topo(N21_TITULO,N21_FIM);
  Grupo g = subir(entrada(.05f),26);
  if (nome && txt_largura_visual_bruta(TXT_VOD_52B,nome) < 627) {
    char saudacao[84];
    snprintf(saudacao,sizeof saudacao,"%s.",nome);
    texto(N21_NOME,115,223,712,76,700,BRANCO);
    linhaBruta(saudacao,115,304,702,76,700,BRANCO,0);
  } else texto(N21_SAUDACAO,115,263,714,76,700,BRANCO);
  restaurar(g);
  g = subir(entrada(.12f),24);
  bloco(N21_REVER_TEXTO,120,461,666,27,500,SUAVE,4,39);
  restaurar(g);
  g = subir(entrada(.18f),20);
  botao(FIM_VOLTAR,(GfxRect){118,677,193,56},"Voltar","aj_arrow-left");
  botao(FIM_CAPS,(GfxRect){318,677,226,56},"Capítulos","aj_images");
  botao(FIM_TUDO,(GfxRect){118,767,282,56},N21_TODOS,"aj_list");
  botao(REVER,(GfxRect){407,767,163,56},N21_REVER,"aj_rotate-ccw");
  restaurar(g);
  g = subir(entrada(.08f),27);
  GfxRect r = {863,227,984,585};
  fluxo00_sombra(r,31,18,34,NV_C_FLOW00_SHADOW,1);
  foto(guia.nova ? FOTO_ESPACO : FOTO_SALA,r,31,1);
  sombraLeitura(r,31,.48f,.95f);
  borda(r,31,1,.13f);
  if (guia.nova) texto("Interestelar",901,689,725,52,700,BRANCO);
  else figura(LOGO_SALA,(GfxRect){901,629,277,128},1);
  painelEscuro((GfxRect){1566,261,241,76},38);
  pessoa(-1,1576,270,56);
  texto("Seu perfil",1646,272,144,19,500,MUTED);
  linhaBruta(guia.infantil ? i18n("Infantil") : nome ? nome : i18n("Você"),
             1646,298,141,21,600,BRANCO,0);
  restaurar(g);
  g = subir(entrada(.24f),14);
  icone("aj_rotate-ccw",869,851,25,MUTED);
  float x = 910;
  const char *partes[] = {"Ajustes","Sobre e ajuda",N21_NOVIDADES};
  for (int i = 0; i < 3; ++i) {
    x += texto(partes[i],x,849,278,22,600,SUAVE) + 17;
    if (i < 2) icone("aj_chevron-right",x,851,24,MUTED);
    x += 44;
  }
  restaurar(g);
}

#ifdef NV_TOUCH_UI
#include "novidades21_vertical.inc"
#endif

void novidades21_desenhar(Uint32 agora) {
  (void)agora;
  if (!novidades21_aberto()) return;
  ESCALA_REAL_INI();
  ponteiro_camada();
  GfxRect tela = {0,0,NV_TELA_W,NV_TELA_H};
  placa(tela,0,NV_C_GLASS_BG,1);
  ponteiro_alvo(0,0,tela.w,tela.h,NULL,NULL,0,0);
  GfxRect area = {nv_inset_e,nv_inset_t,tela.w-nv_inset_e-nv_inset_d,tela.h-nv_inset_t-nv_inset_b};
  if (area.w < 1 || area.h < 1) { ESCALA_REAL_FIM(); return; }
#ifdef NV_TOUCH_UI
  if (estreita()) {
    vertical(area);
    ESCALA_REAL_FIM();
    return;
  }
#endif
  float s = fminf(area.w/1920,area.h/1080);
  Grupo g = grupo(area.x+(area.w-1920*s)*.5f,area.y+(area.h-1080*s)*.5f,s,1);
  switch (guia.local.tela) {
    case RITMO: rtDesenhar(); break;
    case CAPA: capa(); break;
    case CAPITULOS: listaCapitulos(); break;
    case FILME: telaFilme(); break;
    case INDICE: indice(); break;
    case EXEMPLO: demonstracao(); break;
    case FIM: fim(); break;
  }
  restaurar(g);
  ESCALA_REAL_FIM();
}
