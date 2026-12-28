// Janela estreita ou telefone em pé. Reorganiza os elementos do guia numa
// coluna. A cena mantém seu enquadramento 16:9 e ganha texto legível fora
// dele. Não se depende da tecla Voltar nem de interação por aproximação.
static void topoVertical(const char *titulo) {
  texto(titulo,50,32,870,40,700,BRANCO);
  pessoa(-1,972,24,58);
}
static void capaVertical(float h) {
  float d = (h-1780)*.5f;
  topoVertical(guia.nova ? N21_ESTREIA : N21_TITULO);
  Grupo g = subir(entrada(.04f),24);
  manchete(guia.nova ? N21_PRIMEIRA : N21_CHAMADA,guia.nova ? 3 : 4,48,135+d*.45f,978,72,77);
  bloco(guia.manual ? N21_MANUAL : N21_CORPO,51,324+d*.45f,969,32,500,SUAVE,3,40);
  restaurar(g);
  g = grupo(50-120*1.3f,475+d-548*1.3f,1.3f,1);
  destaque(0,JUNTOS,temas[JUNTOS].nome,N21_AMIGOS);
  destaque(1,guia.vivo ? MULTIVIEW : BIBLIOTECA,temas[guia.vivo ? MULTIVIEW : BIBLIOTECA].nome,
           guia.vivo ? N21_RODADA : temas[BIBLIOTECA].resumo);
  destaque(2,DIARIO,N21_DIARIO,N21_SAGA);
  restaurar(g);
  float y = 798+d*1.65f;
  cartaoCapa(0,(GfxRect){50,y,980,535});
  cartaoCapa(1,(GfxRect){50,y+554,480,225});
  cartaoCapa(2,(GfxRect){550,y+554,480,225});
  botao(VER,(GfxRect){50,h-149,404,98},guia.manual ? N21_SEM : N21_VER,guia.manual ? "aj_images" : "aj_play");
  botao(ESCOLHER,(GfxRect){470,h-149,289,98},N21_ESCOLHER,NULL);
  botao(DEPOIS,(GfxRect){775,h-149,255,98},"Ver depois",NULL);
}
static void listaVertical(float h, int tudo) {
  int i = guia.local.indice;
  int tema = tudo ? guia.itens[i] : capitulos[guia.caps[i]].tema;
  int categoria = secao(tema), ini = tudo ? primeiro(categoria) : 0;
  int fim = tudo ? primeiro(categoria+1) : guia.nCaps;
  float d = (h-1780)*.5f;
  topoVertical(N21_TITULO);
  texto(tudo ? N21_TEMAS : N21_CAPS,50,121+d*.3f,976,56,700,BRANCO);
  if (tudo) {
    for (int j=0;j<3;j++) {
      botao(ABA+j,(GfxRect){50+j*332,217+d*.5f,316,82},secoes[j],NULL);
      if (j==categoria) placa((GfxRect){112+j*332,285+d*.5f,192,3},1,
                              guia.local.foco == j ? foco_tinta() : BRANCO,1);
    }
    float escala = .928f;
    Grupo g = grupo(540-410*escala,1074+1.45f*d,escala,1);
    amostra(0,0,tema,0,IND_ABRIR);
    restaurar(g);
  } else {
    GfxRect r = {50,213+d*.6f,980,551.25f};
    trecho(r,i+1,6.2f);
    alvo(r,CAP_VER);
  }
  Grupo g = grupo(50,(tudo ? 329 : 789)+d,1.28f,1);
  for (int j=ini;j<fim;j++) {
    int qual = tudo ? guia.itens[j] : capitulos[guia.caps[j]].tema;
    const char *nome = tudo ? temas[qual].nome : tituloCap(guia.caps[j]);
    const char *descricao = tudo ? temas[qual].resumo : resumoCap(guia.caps[j]);
    linhaTema(tudo ? ITEM+j-ini : j,(GfxRect){0,(j-ini)*94,765,89},
              nome,descricao,qual,i==j,tudo ? -1 : inicioCena(j+1));
  }
  restaurar(g);
  float y = h-(tudo ? 145 : 245);
  if (tudo) {
    botao(IND_ABRIR,(GfxRect){50,y,360,94},N21_EXEMPLO,"aj_gamepad-2");
    botao(IND_CAPS,(GfxRect){426,y,315,94},"Capítulos","aj_images");
    botao(IND_VOLTAR,(GfxRect){757,y,273,94},"Voltar","aj_arrow-left");
  } else {
    botao(CAP_VER,(GfxRect){50,y,284,86},N21_ABRIR,"aj_play");
    botao(CAP_TESTAR,(GfxRect){350,y,307,86},N21_EXEMPLO,"aj_gamepad-2");
    botao(CAP_TUDO,(GfxRect){673,y,357,86},N21_TODOS,"aj_list");
    botao(CAP_VOLTAR,(GfxRect){50,y+104,482,86},"Voltar","aj_arrow-left");
    botao(CAP_SAIR,(GfxRect){548,y+104,482,86},"Sair","aj_x");
  }
}

static void exemploVertical(float h) {
  int i = guia.local.indice, p = guia.local.passo, tema = guia.itens[i];
  int n = nPassos(tema);
  const Tema *item = &temas[tema];
  float d = (h-1780)*.5f;
  topoVertical(N21_EXEMPLO);
  texto(item->nome,48,157+d*.4f,974,66,700,BRANCO);
  bloco(item->resumo,50,270+d*.4f,976,32,500,SUAVE,4,41);
  icone("aj_chevron-right",48,464+d*.5f,32,MUTED);
  texto(item->onde,94,461+d*.5f,923,30,500,MUTED);
  Grupo g = grupo(68,576+d,1.15f,1);
  amostra(0,0,tema,p,PASSO);
  restaurar(g);
  float w = (980-12*(n-1))/n;
  for (int j=0;j<n;j++) barra((GfxRect){50+j*(w+12),1245+d,w,7},BRANCO,j<=p);
  const char *legenda = resultado(tema,p);
  if (strcmp(legenda,item->resumo)) bloco(legenda,50,1294+d,978,32,500,BRANCO,3,41);
  const char *seguir = deOnde()==FILME ? N21_RETORNO : i+1==guia.nItens ? "Concluir" : "Próximo";
  botao(PASSO,(GfxRect){50,h-320,482,96},item->passos[p],NULL);
  botao(SEGUINTE,(GfxRect){548,h-320,482,96},seguir,"aj_arrow-right");
  botao(TUDO,(GfxRect){50,h-207,482,96},N21_TODOS,"aj_list");
  botao(SAIR,(GfxRect){548,h-207,482,96},"Voltar","aj_arrow-left");
  meio(N21_NOTA,50,h-76,976,25,500,MUTED);
}
static void filmeVertical(float h) {
  int cap = cenaCap();
  float d = (h-1780)*.5f;
  topoVertical(N21_TITULO);
  texto(nomeCena(),48,162+d*.4f,974,60,700,BRANCO);
  const char *corpo = cap<0 ? (guia.cena ? N21_REVER_TEXTO : N21_NOVO) :
    cap==5 && guia.infantil ? temas[AJUSTES].resumo : capitulos[cap].legenda;
  bloco(corpo,50,270+d*.4f,976,32,500,SUAVE,4,42);
  GfxRect r = {0,495+d,1080,607.5f};
  alvo(r,-1);
  trecho(r,guia.cena,guia.manual ? 6.2f : (float)guia.segundos);
  trilha(50,1165+d,980);
  int j = 0;
  for (int f=PAUSA;f<=VOLTAR;f++) if (controle(f)) {
    botao(f,(GfxRect){50+(j%2)*498,h-385+114*(j/2),482,96},rotuloControle(f),iconeControle(f));
    j++;
  }
}
static void fimVertical(float h) {
  topoVertical(N21_FIM);
  texto(N21_SAUDACAO,48,212,976,88,700,BRANCO);
  bloco(N21_REVER_TEXTO,50,394,970,32,500,SUAVE,4,42);
  float y = h*.5f-239;
  GfxRect r = {50,y,980,585};
  foto(guia.nova ? FOTO_ESPACO : FOTO_SALA,r,31,1);
  sombraLeitura(r,31,.48f,.96f);
  if (guia.nova) texto("Interestelar",92,y+449,730,52,700,BRANCO);
  else figura(LOGO_SALA,(GfxRect){90,y+400,282,130},1);
  botao(FIM_VOLTAR,(GfxRect){50,h-344,482,96},"Voltar","aj_arrow-left");
  botao(FIM_CAPS,(GfxRect){548,h-344,482,96},"Capítulos","aj_images");
  botao(FIM_TUDO,(GfxRect){50,h-230,482,96},N21_TODOS,"aj_list");
  botao(REVER,(GfxRect){548,h-230,482,96},N21_REVER,"aj_rotate-ccw");
}
static void vertical(GfxRect area) {
  float escala = fminf(area.w/1080,area.h/1780);
  float h = fminf(area.h/escala,2200);
  Grupo g = grupo(area.x+(area.w-1080*escala)*.5f,area.y+(area.h-h*escala)*.5f,escala,1);
  luz((GfxRect){0,h*.21f,1160,1150},tons[2],.08f);
  switch (guia.local.tela) {
    case CAPA: capaVertical(h); break;
    case CAPITULOS: case INDICE: listaVertical(h,guia.local.tela==INDICE); break;
    case FILME: filmeVertical(h); break;
    case EXEMPLO: exemploVertical(h); break;
    case FIM: fimVertical(h); break;
  }
  restaurar(g);
}
