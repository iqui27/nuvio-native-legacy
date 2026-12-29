// Abertura do estudo 2.1. Capa Luz para a atualização, Plateia
// para primeira instalação. O nome e a foto de perfil são lidos no quadro.
typedef struct { const char *nome,*ic,*desc; } RtPasso;
static RtPasso rtLerPasso(int cap,int passo) {
  switch (cap*3+passo) {
    case 0: return (RtPasso){i18n("Peça ao Sense"), "message-circle", i18n("Digite o que quer ver ou escolha uma sugestão.")};
    case 1: return (RtPasso){i18n("Uma fileira na Home"), "gallery-horizontal", i18n("O Sense reúne títulos do seu catálogo. Você pode desfazer na hora.")};
    case 2: return (RtPasso){i18n("Novas escolhas todo dia"), "refresh-cw", i18n("Renove a fileira quando quiser ou deixe o Sense atualizar todo dia.")};
    case 3: return (RtPasso){i18n("Siga seu time"), "bell-ring", i18n("Escolha o time ou a partida para receber um lembrete.")};
    case 4: return (RtPasso){i18n("Onde assistir"), "radio", i18n("Quando o guia encontra a transmissão nos seus canais, você pode abrir o jogo.")};
    case 5: return (RtPasso){i18n("Multiview"), "grid-2x2", i18n("Nas TVs compatíveis, o quadro principal toca ao vivo com som. O outro mostra uma prévia.")};
    case 6: return (RtPasso){i18n("Uma capa, duas origens"), "layers", i18n("Salvou o mesmo filme no Trakt e no Simkl? Em Todas, ele aparece uma vez.")};
    case 7: return (RtPasso){i18n("Cada título no seu lugar"), "list-checks", i18n("Separe o que quer ver, o que está em andamento e o que já assistiu.")};
    case 8: return (RtPasso){i18n("Coleções e listas"), "library-big", i18n("Reúna filmes em coleções. Abra uma lista para ver o que falta.")};
    case 9: return (RtPasso){i18n("Diário"), "book-open", i18n("Passe pelas capas do mês para lembrar o que viu e quando.")};
    case 10: return (RtPasso){i18n("Jornadas"), "clapperboard", i18n("Escolha um diretor. Veja os filmes que já assistiu e descubra o próximo.")};
    case 11: return (RtPasso){i18n("Conquistas"), "gem", i18n("Cada um dos 18 cristais tem uma história. Veja como chegar ao próximo.")};
    case 12: return (RtPasso){i18n("Menus reorganizados"), "columns-3", i18n("A categoria, as opções e a prévia ficam lado a lado.")};
    case 13: return (RtPasso){i18n("Pergunte ao Sense"), "sense", i18n("Descreva o que incomoda. O Sense mostra os controles relacionados.")};
    case 14: return (RtPasso){i18n("Veja o resultado"), "captions", i18n("Compare o tamanho da legenda na cena antes de escolher.")};
    case 15: return (RtPasso){i18n("Cor de destaque"), "pipette", i18n("Escolha sua cor ou deixe a arte de cada título dar o tom.")};
    case 16: return (RtPasso){i18n("Estilo do foco"), "focus", i18n("Compare o foco Claro e o Discreto. A marca de seleção mostra o que está ativo.")};
    case 17: return (RtPasso){i18n("Calibrar a interface"), "sun-medium", i18n("Ajuste o brilho do texto e, quando disponível, a luz do fundo. Compare antes de aplicar.")};
    case 18: return (RtPasso){i18n("Escolher em grupo"), "vote", i18n("Cada pessoa vota pelo celular. A TV revela o filme vencedor.")};
    case 19: return (RtPasso){i18n("Convide para a sala"), "user-plus", i18n("Abra uma sala com o filme escolhido. Cada pessoa usa uma fonte compatível.")};
    case 20: return (RtPasso){i18n("Em sincronia"), "pause", i18n("Mesmo em casas diferentes, a pausa e a retomada acompanham a turma.")};
    case 21: return (RtPasso){i18n("Conecte o celular"), "qr-code", i18n("Use o QR ou o código da TV. Confirme a conexão no seu perfil adulto.")};
    case 22: return (RtPasso){i18n("Digite pelo celular"), "keyboard", i18n("Abra a busca e escreva no celular. O texto aparece na TV.")};
    case 23: return (RtPasso){i18n("Controle a sessão"), "sliders-horizontal", i18n("Pause, volte dez segundos ou escolha o áudio e as legendas pelo celular.")};
  }
  return (RtPasso){"","",""};
}
typedef struct { int id; const char *nome,*icone; } RtAcao;
static void rtAcoesLinha(const R21Quadro *q,const RtAcao *v,int n,float x,float y,
                         float largura,int centro,unsigned cor) {
  if (n<1 || n>8) return;
  float larg[8],total=0,gap=18;
  for (int i=0;i<n;++i) {
    larg[i]=v[i].nome && *v[i].nome?ceilf(rtLargura(v[i].nome,22,600))+82:56;
    total+=larg[i];
  }
  float f=fminf(1,(largura-gap*(n-1))/fmaxf(total,1));
  if (centro) x-=(total*f+gap*(n-1))*.5f;
  for (int i=0;i<n;i++) {
    float w=larg[i]*f;
    rtBotao(q,v[i].id,x,y,w,56,v[i].icone,v[i].nome,cor);
    x+=w+gap;
  }
}
static void rtRetrato(float x,float y,float lado) {
  if (guia.antes) return;
  if (!perfis_identidade_atual(rt.identidade) || rt.perfil!=perfis_ativo()) return;
  GLuint t=avatar_store_textura(rt.perfil);
  if (t) gfx_rect((GfxRect){x,y,lado,lado},t,GFX_AVATAR,0,0,0,.5f,1,1,1,1);
  else pessoa(-1,x,y,lado);
}
static void rtHora(float x,float y,unsigned tinta) {
  char hora[36];
  hora_tela_t(hora,sizeof hora,time(NULL));
  rtCentro(x+15,y+18,70,22,600,tinta,hora);
  rtRetrato(x+91,y+6,52);
}
static void rtCabecalho(const R21Quadro *q) {
  int filme=q->tela==RT_FILME;
  if (!filme && !(q->tela==RT_CAPA && q->capa==RT_SIMBOLO)) rtMarca(64,51,64,1);
  if (q->ilha) return;
  float f=filme?0:rtFoco(q,RT_RELOGIO);
  int foco=q->foco==RT_RELOGIO;
  // Antes da escolha de perfil não há avatar ao lado da hora.
  const float relogio=guia.antes?100:155;
  float w=relogio+211*f,x=1872-w;
  unsigned base=q->opaco?RT_RGB(21,22,26):rtAlfa(RT_RGB(15,16,20),.64f);
  rtCaixa(x,31,w,64,32,foco?RT_BRANCO:base);
  if (!filme) {
    rtAlvo(RT_RELOGIO,x,31,w,64);
    if (f>.35f) {
      rtClipe(x,31,w-relogio,64);
      rtGrupo(x,31,1,rtRampa(f,.35f,1));
      rtIcone("contrast",22,18,27,RT_TINTA);
      rtTexto(61,18,149,22,600,RT_TINTA,i18n("Acessibilidade"));
      rtFimGrupo(); rtFimClipe();
    }
  }
  rtHora(guia.antes?1772:1717,31,foco?RT_TINTA:RT_TEXTO);
  float sx=filme?1504:x-78;
  int som=q->foco==RT_SOM;
  rtCaixa(sx,31,64,64,32,som?RT_BRANCO:base);
  rtContorno(sx,31,64,64,32,1,rtAlfa(RT_BRANCO,.12f));
  rtIcone(q->semSom?"volume-x":"volume-2",sx+18,49,28,som?RT_TINTA:RT_TEXTO);
  rtAlvo(RT_SOM,sx,31,64,64);
}
#include "ritmo21_aurora.inc"

static void rtDuracao(const R21Quadro *q,float x,float y,int centro) {
  char texto[160];
  if (q->manual) snprintf(texto,sizeof texto,i18n("%d capítulos   ·   No seu ritmo"),q->n);
  else {
    char capitulos[80],tempo[60];
    snprintf(capitulos,sizeof capitulos,i18n("%d capítulos"),q->n);
    snprintf(tempo,sizeof tempo,i18n("%d s"),rtDuracaoRapida(q));
    snprintf(texto,sizeof texto,"%s   ·   %s",capitulos,tempo);
  }
  rtLinha(centro?x-480:x,y,960,23,500,q->contraste?RT_TEXTO:RT_META,texto,centro);
}
static void rtConvite(const R21Quadro *q,float x,float y,int centro) {
  const RtAcao v[]={
    {RT_PLAY,q->manual?i18n("Ver passo a passo"):i18n("Ver novidades"),q->manual?"arrow-right":"play"},
    {RT_CAPITULOS,i18n("Capítulos"),"list-video"},
    {RT_SAIR,i18n("Agora não"),"skip-forward"}
  };
  rtAcoesLinha(q,v,3,x,y,centro?1330:825,centro,q->cor);
}
static const char *rtApresentacao(const R21Quadro *q) {
  return q->temTv?i18n("Peça um filme ao Sense, encontre o jogo do seu time e assista com os amigos."):
                   i18n("Peça um filme ao Sense, organize sua lista e convide os amigos para assistir.");
}
static void rtCapaLuz(const R21Quadro *q,float t) {
  float p=rtEase(t/1.65f);
  if (q->reduzido || q->contraste || q->capa==RT_SIMBOLO)
    rtFoto("ritmo21/veil-manage.png",-27*(1-p),-15*(1-p),1920+54*(1-p),1080+30*(1-p),0,
           q->contraste?.33f:.84f+.16f*p);
  else auCapa(t,0);
  rtaVeu(1,(const float[]){.98f,.85f,.36f,.05f,0},5);
  rtaVeu(0,(const float[]){.45f,0,0,.27f},4);
  int simbolo=q->capa==RT_SIMBOLO;
  float r=rtEase((t-.04f)/.84f);
  if (simbolo) rtMarca(1200,345+8*(1-r),352,.62f+.38f*r);
  else {
    float a=rtRampa(t,.52f,2.36f);
    rtGrupo(835,111+(1-r)*16,1,q->ilha?.11f:.91f+.09f*r);
    rtConter("ritmo21/edicao-0.png",0,0,986,791,1);
    if (!q->contraste) rtConter("ritmo21/edicao-1.png",0,0,986,791,1-a);
    rtFimGrupo();
  }
  char ola[388];
  if (*q->nome) snprintf(ola,sizeof ola,q->novo?i18n("Boas-vindas, %s."):i18n("Oi, %s."),q->nome);
  else snprintf(ola,sizeof ola,"%s",i18n("Boas-vindas ao Nuvio."));
  const char *titulo=simbolo?(q->novo?i18n("Conheça o\nNuvio 2.1"):i18n("O Nuvio 2.1\nchegou.")):
                              (q->novo?i18n("Conheça\no Nuvio."):i18n("Novidades\ndo Nuvio."));
  float k=rtEase((t-.02f)/.62f);
  rtGrupo(150,233+15*(1-k),1,rtRampa(t,.015f,.41f));
  rtRetrato(-4,-5,56);
  rtTexto(guia.antes?0:66,8,647,25,500,RT_SUAVE,ola);
  rtParagrafo(-4,72,728,96,700,RT_TEXTO,titulo,2,0);
  rtFimGrupo();
  float b=rtEase((t-.12f)/.54f);
  rtGrupo(150,534+(1-b)*15,1,b);
  rtParagrafo(0,0,588,31,400,q->contraste?RT_TEXTO:RT_SUAVE,
      q->novo?i18n("Da escolha do filme ao primeiro play, veja como deixar tudo do seu jeito."):rtApresentacao(q),3,0);
  rtFimGrupo();
  rtConvite(q,150,693,0); rtDuracao(q,150,781,0);
}
static void rtPlateia(const R21Quadro *q,float t) {
  static const char *const filmes[]={
    "ritmo21/nope-poster.jpg","ritmo21/knives-out-poster.jpg","ritmo21/grand-budapest-hotel-poster.jpg",
    "guia20/oppenheimer-poster.jpg","guia20/past-lives-poster.jpg","guia20/interstellar-poster.jpg","guia20/dune-part-two-poster.jpg",
    "ritmo21/everything-everywhere-all-at-once-poster.jpg","guia20/arrival-poster.jpg",
    "guia20/blade-runner-2049-poster.jpg","guia20/severance-poster.jpg"
  };
  if (!q->reduzido && !q->contraste) auCapa(t,1);
  if (!q->contraste) rtLuz(960,238,1950,980,rtAlfa(RT_RGB(105,96,137),.29f));
  for (int j=-5;j<=5;j++) {
    float i=fabsf((float)j);
    float p=rtEase((t-.048f*i)/(.84f+.015f*i));
    float deriva=q->reduzido?0:sinf(t*.38f);
    float l=(229+i*i*2.37f)*(.88f+.12f*p),h=l*1.49f;
    float cx=960+j*(246+i*i*.9f)+(1-p)*j*27,cy=272-7.2f*j*j-117*(1-p)+7*deriva*cosf(j*.68f);
    cx+=22*deriva;
    float x=cx-l*.5f,y=cy-h*.5f;
    if (x>=1920 || x+l<=0 || p<=.001f) continue;
    rtGrupo(0,0,1,(1-i*.07f)*p);
    gfx_girar(-j*.0619592f,cx,cy);
    if (!q->reduzido) gfx_virar(-j*(.057f+.08f*(1-p)),cx,cy,1150);
    rtSombra(x,y,l,h,20,.47f);
    rtFoto(filmes[j+5],x,y,l,h,20,1);
    rtDegrade(x,y,l,h,20,0,rtAlfa(RT_TINTA,0),rtAlfa(RT_FUNDO,.45f));
    gfx_sem_virar(); gfx_sem_girar();
    rtFimGrupo();
  }
  rtaVeu(0,(const float[]){.08f,0,.04f,.16f,.45f,.91f,1,1,1,1,1},11);
  rtaVeu(1,(const float[]){.84f,.2f,0,0,0,.2f,.84f},7);
  char titulo[432];
  if (q->novo && *q->nome) snprintf(titulo,sizeof titulo,i18n("Por onde começamos, %s?"),q->nome);
  else if (q->novo) snprintf(titulo,sizeof titulo,"%s",i18n("Boas-vindas ao Nuvio"));
  else snprintf(titulo,sizeof titulo,"%s",i18n("O Nuvio 2.1 chegou."));
  float k=rtEase((t-.19f)/.84f);
  rtGrupo(0,442+21*(1-k),1,k);
  rtCentro(0,11,1920,28,600,RT_SUAVE,i18n("Nuvio 2.1"));
  rtCentro(160,83,1600,82,700,RT_TEXTO,titulo);
  rtParagrafo(560,195,800,30,400,q->contraste?RT_TEXTO:RT_SUAVE,
              q->novo?i18n("Escolha o que ver, monte sua lista e marque uma sessão com os amigos."):rtApresentacao(q),2,1);
  rtConvite(q,960,338,1); rtDuracao(q,960,427,1);
  rtFimGrupo();
}
static void rtCartaz(const R21Quadro *q,float t) {
  rtFoto("guia20/interstellar-hero.jpg",8,-73,2090,1176,0,1);
  rtaVeu(1,(const float[]){1,.98f,.76f,.24f,.03f,.02f},6);
  rtaVeu(0,(const float[]){.44f,0,0,.22f,.88f,1},6);
  float k=rtEase((t-.04f)/.68f);
  rtGrupo(112,335+18*(1-k),1,k);
  rtDuracao(q,0,0,0);
  rtTexto(-3,49,915,76,700,RT_TEXTO,q->novo?i18n("Seu primeiro play no Nuvio."):i18n("Novidades do Nuvio 2.1"));
  rtParagrafo(0,155,588,30,400,RT_SUAVE,q->novo?i18n("Encontre um filme, monte sua lista e convide os amigos."):
    i18n("Do pedido ao Sense à sessão com os amigos, descubra o que mudou na sua TV."),3,0);
  rtConvite(q,0,299,0);
  rtFimGrupo();
  int primeiro=rtEhCapa(q->foco)?limite(q->pos-2,0,q->n-4):0;
  for (int j=0;j<4;++j) {
    int cap=q->ordem[primeiro+j],id=RT_CENA+cap;
    float v=rtEase((t-.19f-.05f*j)/.63f);
    rtGrupo(112+432*j,790+24*(1-v),1,v);
    rtMini(cap,0,0,405,191,19,1);
    rtDegrade(0,0,405,191,19,0,rtAlfa(RT_FUNDO,0),rtAlfa(RT_FUNDO,.96f));
    rtTexto(24,138,355,25,700,RT_TEXTO,rtCurto(cap));
    if (id==q->foco) rtContorno(-5,-5,415,201,24,4,RT_BRANCO);
    rtAlvo(id,0,0,405,191);
    rtFimGrupo();
  }
}
static void rtCapa(const R21Quadro *q) {
  float t=q->reduzido?10:q->tempoTela;
  if (q->capa==RT_PLATEIA) rtPlateia(q,t);
  else if (q->capa==RT_CARTAZ) rtCartaz(q,t);
  else rtCapaLuz(q,t);
  rtCabecalho(q);
}

static void rtCena(const R21Quadro *q) {
  static void (*const cenas[8])(const R21Quadro *)={
    rtCena0,rtCena1,rtCena2,rtCena3,rtCena4,rtCena5,rtCena6,rtCena7
  };
  cenas[q->cap](q);
}
static void rtTituloCap(const R21Quadro *q) {
  float lado=q->cap==0?41:33;
  rtIcone(rtIconeCap(q->cap),111,68+(46-lado)*.5f,lado,rtCor(q->cap));
  rtTexto(166,72,906,31,700,RT_TEXTO,rtNome(q->cap));
}
static void rtDireita(float x,float y,float w,float z,unsigned cor,const char *s) {
  float l=fminf(w,rtLargura(s,z,500)+1);
  rtTexto(x+w-l,y,l,z,500,cor,s);
}
static void rtTransportar(const R21Quadro *q) {
  char pos[90];
  if (rtIntroducao(q)) snprintf(pos,sizeof pos,"%s",i18n("Abertura"));
  else snprintf(pos,sizeof pos,i18n("%d de %d"),q->pos+1,q->n);
  if (q->pausado || !q->rapido) rtDireita(1572,48,108,25,RT_SUAVE,pos);
  int itens=q->n+q->rapido;
  float passo=1706.f/itens,w=passo-10;
  for (int i=0;i<itens;i++) {
    float x=112+i*passo;
    float f=rtLim(q->tempo*itens/q->duracao-i);
    rtCaixa(x,929,w,6,3,rtAlfa(RT_BRANCO,.22f));
    if (f>0) rtCaixa(x,929,f*w,6,3,RT_TEXTO);
  }
  rtAlvo(RT_BARRA,112,906,1696,43);
  if (!q->pausado) {
    rtContorno(112,963,54,36,11,1.6f,rtAlfa(RT_BRANCO,.6f));
    rtCentro(112,968,54,20,700,RT_BRANCO,i18n("OK"));
    rtTexto(182,966,255,24,500,RT_SUAVE,i18n("Pausar"));
    rtAlvo(RT_PAUSA,97,949,343,65);
    const char *rotulo=i18n("Pular");
    float l=fminf(rtLargura(rotulo,24,500)+2,272);
    rtIcone("corner-up-left",1805-l-44,967,29,RT_SUAVE);
    rtTexto(1805-l,966,l,24,500,RT_SUAVE,rotulo);
    rtAlvo(RT_SAIR,1805-l-62,949,l+79,66);
  } else {
    int fim=q->passo==2 && (q->avulso || q->pos+1==q->n);
    const char *nome=!q->manual?i18n("Continuar"):!fim?i18n("Avançar"):
                     q->avulso?i18n("Voltar aos capítulos"):i18n("Ver destaques");
    const RtAcao v[]={
      {RT_ANT,NULL,"chevron-left"},{RT_PAUSA,nome,q->manual?"arrow-right":"play"},
      {RT_PROX,NULL,"chevron-right"},{RT_TESTAR,i18n("Experimentar"),"wand-sparkles"},
      {RT_CAPITULOS,i18n("Capítulos"),"list-video"},{RT_SAIR,i18n("Pular"),"skip-forward"}
    };
    rtAcoesLinha(q,v,6,111,956,1368,0,rtCor(q->cap));
    if (q->rapido) snprintf(pos,sizeof pos,"%s",i18n("Escolher passo"));
    else snprintf(pos,sizeof pos,i18n("Passo %d de 3"),q->passo+1);
    float l=fminf(256,rtLargura(pos,24,500)+2);
    rtIcone("arrow-up-down",1805-l-46,968,29,RT_SUAVE);
    rtTexto(1805-l,967,l,24,500,RT_SUAVE,pos);
    rtAlvo(RT_PASSO,1493,949,327,74);
  }
}
static void rtOrientar(const R21Quadro *q) {
  char capitulo[128];
  snprintf(capitulo,sizeof capitulo,i18n("Capítulo %d de %d"),q->pos+1,q->n);
  rtiFundo(q->cap,q->contraste);
  rtMarca(64,51,64,1);
  rtTexto(129,313,995,26,500,RT_TEXTO,capitulo);
  rtTexto(125,366,1015,77,700,RT_BRANCO,rtNome(q->cap));
  rtIcone("move-vertical",128,548,29,RT_TEXTO);
  rtTexto(178,545,899,26,500,RT_TEXTO,i18n("Escolher passo"));
  rtIcone("move-horizontal",128,604,29,RT_TEXTO);
  rtTexto(178,601,899,26,500,RT_TEXTO,i18n("Trocar de capítulo"));
}
static void rtFilme(const R21Quadro *q) {
  if (q->ilha==2) { rtOrientar(q); return; }
  // Congelar preserva a imagem da montagem. Os capítulos avulsos
  // continuam com a encenação detalhada de cada passo.
  if (q->rapido) { auFilme(q); return; }
  // A cabeça e a régua ficam imóveis, mesmo durante a fusão de duas cenas.
  if (q->pos>0 && rt.direto!=q->cap && !q->pausado && !q->reduzido && q->tempoCap<.36f) {
    R21Quadro antes=*q;
    antes.cap=antes.ordem[--antes.pos]; antes.passo=2;
    antes.tempoCap=11.999f; antes.tempoPasso=3.999f;
    rtCena(&antes);
    rtGrupo(0,0,1,rtRampa(q->tempoCap,0,.36f));
    rtCena(q);
    rtFimGrupo();
  } else {
    R21Quadro quadro=*q;
    // Na pausa perto do corte, a cópia estável mantém o texto legível.
    // O tempo de retomada permanece exatamente onde a pessoa parou.
    if (q->pausado && q->tempoPasso<.55f) {
      quadro.tempoPasso=2.72f;
      quadro.tempoCap=q->passo*4+quadro.tempoPasso;
    }
    rtCena(&quadro);
  }
  rtDegrade(0,0,1920,162,0,0,rtAlfa(RT_PRETO,.54f),rtAlfa(RT_PRETO,0));
  rtDegrade(0,840,1920,120,0,0,rtAlfa(RT_PRETO,0),rtAlfa(RT_PRETO,.72f));
  rtDegrade(0,960,1920,120,0,0,rtAlfa(RT_PRETO,.72f),rtAlfa(RT_PRETO,.94f));
  rtTituloCap(q); rtTransportar(q); rtCabecalho(q);
}
static void rtDemo(const R21Quadro *q) {
  rtCena(q);
  rtDegrade(0,0,1920,170,0,0,rtAlfa(RT_PRETO,.68f),rtAlfa(RT_PRETO,0));
  rtDegrade(0,885,1920,195,0,0,rtAlfa(RT_PRETO,0),rtAlfa(RT_PRETO,.97f));
  rtTituloCap(q);
  rtDireita(1091,73,715,24,RT_SUAVE,i18n("Demonstração   ·   Nada será salvo"));
  RtAcao v[5];
  int n=0;
  switch (q->cap) {
    case 0: v[n++]=(RtAcao){RT_ACAO,q->valor?i18n("Desfazer"):i18n("Criar fileira"),q->valor?"undo-2":"sparkles"}; break;
    case 1: v[n++]=(RtAcao){RT_ACAO,q->valor?i18n("Ouvir o futebol"):i18n("Ouvir a corrida"),"volume-2"}; break;
    case 2: v[n++]=(RtAcao){RT_ACAO,q->valor==0?i18n("Filtrar por Trakt"):q->valor==1?
                      i18n("Filtrar por Simkl"):i18n("Mostrar todas"),"layers"}; break;
    case 3: v[n++]=(RtAcao){RT_ACAO,i18n("Ver outro cristal"),"gem"}; break;
    case 4: v[n++]=(RtAcao){RT_ACAO,q->valor==4?i18n("Voltar a 100%"):i18n("Aumentar legenda"),
                      q->valor==4?"rotate-ccw":"type"}; break;
    case 6: case 7:
      v[n++]=(RtAcao){RT_ACAO,q->tocando?i18n("Pausar"):i18n("Retomar"),q->tocando?"pause":"play"};
      if (q->cap==7)
        v[n++]=(RtAcao){RT_ACAO+1,q->voltou?i18n("Avançar 10 s"):i18n("Voltar 10 s"),q->voltou?"rotate-cw":"rotate-ccw"};
      break;
  }
  v[n++]=(RtAcao){RT_VOLTAR,rtDoIndice()?i18n("Voltar aos capítulos"):i18n("Voltar ao capítulo"),"corner-up-left"};
  if (!rtDoIndice()) v[n++]=(RtAcao){RT_CAPITULOS,i18n("Capítulos"),"list"};
  rtAcoesLinha(q,v,n,112,956,1100,0,rtCor(q->cap));
  if (q->cap!=5) rtDireita(1245,973,557,24,RT_SUAVE,i18n("Use as setas e OK para testar."));
}

static void rtFolha(const R21Quadro *q) {
  int acesso=q->ilha==1;
  float t=q->reduzido?1:q->tempoIlha;
  float w=155+485*rtEase(t/.32f),h=64+((acesso?654:557)-64)*rtEase(t/.42f);
  float x=1872-w,y=31;
  unsigned fundo=q->opaco || q->contraste?RT_RGB(18,19,24):rtAlfa(RT_RGB(23,24,31),.978f);
  rtCaixa(0,0,1920,1080,0,rtAlfa(RT_PRETO,(acesso?(q->contraste?.56f:.36f):(q->contraste?.05f:.28f))*rtRampa(t,0,.34f)));
  if (ponteiro_ativo()) {
    // Tocar fora fecha a folha. Passar o cursor no véu preserva a seleção.
    GfxRect tela=lugar((GfxRect){0,0,1920,1080});
    ponteiro_alvo(tela.x,tela.y,tela.w,tela.h,NULL,rtClicar,RT_VOLTAR,geracao);
  }
  rtSombra(x,y,w,h,36,.64f);
  rtCaixa(x,y,w,h,36,fundo);
  rtContorno(x,y,w,h,36,1.4f,rtAlfa(RT_BRANCO,.17f));
  if (ponteiro_ativo()) {
    GfxRect a=lugar((GfxRect){x,y,w,h});
    ponteiro_alvo(a.x,a.y,a.w,a.h,NULL,NULL,0,0);
  }
  rtClipe(x,y,w,h);
  rtGrupo(1232,31,1,rtRampa(t,.075f,.29f));
  rtTexto(36,15,403,30,700,RT_TEXTO,acesso?i18n("Acessibilidade"):i18n("Neste capítulo"));
  rtTexto(36,91,557,23,500,RT_SUAVE,acesso?i18n("Leitura e movimento"):rtNome(q->cap));
  const char *dica=i18n("Essas escolhas valem para esta apresentação.");
  for (int i=0;i<(acesso?4:3);i++) {
    int id=(acesso?RT_OPCAO:RT_PASSO)+i,on=q->foco==id;
    float ry=144+74*i;
    unsigned tinta=on?RT_TINTA:RT_TEXTO;
    if (on) fluxo00_papel((GfxRect){16,ry,608,66},33,1);
    if (acesso) {
      const char *tit[]={i18n("Movimento reduzido"),i18n("Avanço manual"),i18n("Alto contraste"),i18n("Música do guia")};
      int valores[]={q->reduzido,q->manual,q->contraste,!q->semSom};
      int sim=valores[i];
      const char *explica[]={
        rt.reducaoSistema?i18n("Ativado nas preferências do aparelho."):i18n("As cenas ficam paradas. Use OK para avançar."),
        q->reduzido?i18n("O avanço é manual enquanto o movimento estiver reduzido."):i18n("Cada toque em OK mostra o próximo passo."),
        i18n("Escurece o fundo e destaca o texto e o foco."),
        rt.perdeuSom?i18n("O som não está disponível. Use OK para tentar de novo."):
          i18n("A música acompanha a apresentação e para quando você pausa.")
      };
      if (on) dica=explica[i];
      rtTexto(41,ry+17,317,25,600,tinta,tit[i]);
      rtDireita(368,ry+19,141,22,tinta,sim?i18n("Ligado"):i18n("Desligado"));
      rtCaixa(530,ry+14,70,38,19,sim?(on?RT_TINTA:rtCor(q->cap)):rtAlfa(tinta,.26f));
      rtCaixa(534+(sim?32:0),ry+18,30,30,15,sim==on?RT_BRANCO:RT_TINTA);
    } else {
      RtPasso p=rtLerPasso(q->cap,i);
      if (on) dica=p.desc;
      rtIcone(p.ic,39,ry+17,30,tinta);
      rtTexto(91,ry+17,489,25,600,tinta,p.nome);
    }
    if (t>=.23f) rtAlvo(id,16,ry,608,66);
  }
  rtParagrafo(36,acesso?460:386,557,23,500,RT_SUAVE,dica,3,0);
  if (acesso) rtBotao(q,RT_VOLTAR,25,572,fminf(390,86+rtLargura(i18n("Concluir"),22,600)),56,
                      "check",i18n("Concluir"),RT_BRANCO);
  else {
    rtIcone("corner-up-left",36,496,25,RT_TEXTO);
    rtTexto(73,495,153,22,600,RT_TEXTO,i18n("Voltar"));
    rtDireita(230,495,363,22,RT_TEXTO,q->manual?i18n("OK para escolher"):i18n("OK para continuar daqui"));
    if (t>=.23f) rtAlvo(RT_VOLTAR,18,476,211,64);
  }
  rtFimGrupo();
  rtFimClipe();
  rtHora(guia.antes?1772:1717,31,RT_TEXTO);
}
static void rtDesenhar(void) {
  if (!guia.antes && (!perfis_identidade_atual(rt.identidade) || rt.perfil!=perfis_ativo())) return;
  R21Quadro q=rt.q;
  // O sync pode substituir a lista de perfis. Copia sob a trava, sem
  // bloquear o desenho nem manter ponteiros para os dados do sync.
  char nome[sizeof(((ContaPerfil *)0)->nome)]={0};
  if (!guia.antes && (q.tela==RT_CAPA || rtIntroducao(&q)) && perfis_sessao_tentar(perfis_sessao_geracao())==1) {
    const ContaPerfil *perfil=perfis_item_ativo();
    if (perfil && perfil->indice==rt.perfil && perfis_identidade_atual(rt.identidade))
      memcpy(nome,perfil->nome,sizeof nome-1);
    perfis_sessao_destravar();
  }
  q.nome=nome;
  q.cor=q.tela==RT_CAPA?(q.novo?RT_RGB(244,171,186):RT_RGB(157,222,255)):rtCor(q.cap);
  if (q.tela==RT_CAPA && q.capa==RT_CARTAZ) q.cor=RT_ROSA_CARTAZ;
  rtBloqueado=!!q.ilha;
  rtClipe(0,0,1920,1080);
  rtCaixa(0,0,1920,1080,0,q.contraste?RT_PRETO:RT_RGB(8,9,11));
  switch (q.tela) {
    case RT_CAPA: rtCapa(&q); break;
    case RT_INDICE: rtIndice(&q); rtCabecalho(&q); break;
    case RT_FILME: rtFilme(&q); break;
    case RT_DEMO: rtDemo(&q); break;
    case RT_MURAL: rtMural(&q); break;
    case RT_DETALHE: rtDetalhe(&q); break;
  }
  rtBloqueado=0;
  if (q.ilha) rtFolha(&q);
  rtFimClipe();
}
