// Cinema 2.1 · Galeria de encerramento. Índices de app/conteudo.js.
// A grade lê só o rótulo de cada peça. O texto completo só é traduzido
// no centro do mural ou no detalhe, já no idioma atual do perfil.
typedef struct {
  const char *icone, *titulo, *descricao, *nota;
} rtmPeca;

// Notas do antigo índice 2.1 acompanham apenas os aparelhos pertinentes.
static const char *rtmNotaDescanso(int aberto) {
#if defined(NV_WEBOS)
  if (aberto) return i18n("Em TVs LG com webOS, o protetor de tela continua em espera enquanto o filme está passando.");
#else
  (void)aberto;
#endif
  return NULL;
}

static const char *rtmNotaTrailer(int aberto) {
#if defined(NV_TPK) && !defined(NV_TPK40)
  if (aberto) return i18n("Nesta TV Samsung, os trailers do YouTube abrem no aplicativo do YouTube com o idioma do Nuvio.");
#else
  (void)aberto;
#endif
  return NULL;
}

static const char *rtmTextoNoite(int aberto) {
  if (!aberto) return NULL;
#if defined(NV_ANDROID)
  return i18n("Quando o Nuvio processa o áudio, o Modo noite reduz a diferença de volume entre vozes e sons altos.");
#else
  return i18n("Se houver uma faixa estéreo no idioma escolhido, o Modo noite dá preferência a ela para destacar as vozes.");
#endif
}

static rtmPeca rtmLer(int id, int aberto, int temTv) {
  switch (id) {
    case 0: return (rtmPeca){"messages-square", i18n("3 perguntas"),
      aberto ? i18n("Responda a três perguntas no Explorar para chegar a uma sugestão sem precisar digitar.") : NULL,
      aberto ? i18n("No modo sofá, o Sense pode considerar os perfis participantes para sugerir algo em comum naquela sessão.") : NULL};
    case 1: return (rtmPeca){"shuffle", i18n("Mix"),
      aberto ? i18n("Explore seleções de comédias, séries ou filmes dos anos 90. As opções variam com seu catálogo.") : NULL,
      aberto ? i18n("Com pouco tempo, procure Curto para hoje. Ainda não vi e Me surpreenda são outros atalhos do Explorar.") : NULL};
    case 2: return (rtmPeca){"waypoints", i18n("Conexões"),
      aberto ? i18n("Escolha um clima e siga os pontos em comum entre os títulos.") : NULL,
      aberto ? i18n("O descanso também pode mostrar o motivo de uma sugestão quando a fonte escolhida é o Sense.") : NULL};
    case 3: return (rtmPeca){"copy-check", i18n("Este ou aquele?"),
      aberto ? i18n("Escolha uma das duas capas em cada rodada. Em até quatro rodadas, fica uma sugestão.") : NULL, NULL};
    case 4: return (rtmPeca){"sparkles", i18n("Por que este?"),
      aberto ? i18n("Abra o cartão do Sense. Quando há dados suficientes, ele explica o que liga a sugestão ao seu histórico.") : NULL,
      aberto ? i18n("O Sense guarda até três pedidos recentes no aparelho. Recusar uma indicação não marca o filme como visto.") : NULL};
    case 5: return (rtmPeca){"rows-3", i18n("Fileiras"),
      aberto ? i18n("Mude a ordem das fileiras na tela inicial e deixe por perto as que você mais usa.") : NULL,
      aberto ? i18n("Depois de pelo menos 14 noites, o Sense pode propor uma organização. Revise cada mudança antes de aplicar.") : NULL};
    case 6: return (rtmPeca){"layout-dashboard", i18n("Kits de Home"),
      aberto ? i18n("Importe um kit por link para acrescentar fileiras de coleções à tela inicial. O kit não instala complementos.") : NULL, NULL};
    case 7: return (rtmPeca){"bell-plus", i18n("Lembretes"),
      aberto ? i18n("Peça ao Sense para criar um lembrete ou uma lista. Confira o resultado antes de seguir.") : NULL,
      aberto ? i18n("Para manter uma preferência, edite a regra do seu perfil. Um pedido isolado não precisa virar uma regra.") : NULL};
    case 8: return (rtmPeca){"tv-minimal-play", i18n("Minha noite"),
      aberto ? i18n("Sua lista e os títulos em andamento viram uma grade pessoal. Pressione OK para ver do início ou continuar de onde parou.") : NULL, NULL};
    case 9: return (rtmPeca){"calendar-days", i18n("Sua semana"),
      aberto ? i18n("Veja suas noites no Diário e encontre o que ainda ficou em aberto.") : NULL,
      aberto ? i18n("Em algumas sextas e sábados, Sua noite no Sense combina opções pelo tempo disponível e mostra a hora de terminar.") : NULL};
    case 10: return (rtmPeca){"bookmark-plus", i18n("Marcar cena"),
      aberto ? i18n("Guarde um instante durante a reprodução. Escolha a marca para voltar àquela cena.") : NULL,
      aberto && temTv ? i18n("No novo player de filmes e séries, procure as ações da barra. Os canais ao vivo têm controles próprios.") : NULL};
    case 11: return (rtmPeca){"send", i18n("Enviar cena"),
      aberto ? i18n("Escolha uma marca e um amigo para compartilhar o instante. O envio não inclui o arquivo do filme.") : NULL, NULL};
    case 12: return (rtmPeca){"moon", i18n("Pegou no sono?"),
      aberto ? i18n("Ao voltar, o Nuvio pode sugerir de onde retomar. Você decide se quer usar a sugestão.") : NULL,
      rtmNotaDescanso(aberto)};
    case 13: return (rtmPeca){"repeat-1", i18n("Reassistir"),
      aberto ? i18n("Acompanhe uma nova passagem pela série sem apagar o histórico anterior.") : NULL, NULL};
    case 14: return (rtmPeca){"volume-x", i18n("Legenda no mudo"),
      aberto ? i18n("Com a opção ligada e uma faixa disponível, as legendas aparecem ao silenciar o som ou voltar alguns segundos.") : NULL, NULL};
    case 15: return (rtmPeca){"scroll-text", i18n("O que eu perdi?"),
      aberto ? i18n("Com sua chave do Gemini e uma legenda de texto, peça ao Sense um resumo das falas até o ponto em que parou.") : NULL,
      aberto ? i18n("O pedido envia ao Google o trecho da legenda até esse momento. Confira o que será enviado antes de escolher.") : NULL};
    case 16: return (rtmPeca){"gallery-horizontal-end", i18n("Miniaturas"),
      aberto ? i18n("Em vídeos compatíveis, percorra uma tira de imagens para encontrar o ponto que procura.") : NULL, NULL};
    case 17: return (rtmPeca){"message-square-text", i18n("Comentários"),
      aberto ? i18n("Pause a reprodução para ler comentários públicos do Trakt, quando disponíveis.") : NULL, NULL};
    case 18: return (rtmPeca){"heart-pulse", i18n("Ajuda na pausa"),
      aberto ? i18n("Em caso de interrupção, o Sense pode usar sinais da rede e da reprodução para explicar o que houve.") : NULL, NULL};
    case 19: return (rtmPeca){"smile", i18n("Como foi?"),
      aberto ? i18n("Depois de assistir, use o controle da TV para dizer o que achou do filme ou episódio.") : NULL, NULL};
    case 20: return (rtmPeca){"drama", i18n("Convidados"),
      aberto ? i18n("Abra Neste episódio para reconhecer um convidado e descobrir em quais outras produções ele atuou.") : NULL, NULL};
    case 21: return (rtmPeca){"clapperboard", i18n("Equipe"),
      aberto ? i18n("Explore direção, roteiro, produção e parcerias recorrentes nas fichas que trazem esses dados.") : NULL, NULL};
    case 22: return (rtmPeca){"disc-3", i18n("Trilha sonora"),
      aberto ? i18n("Na seção Música, ouça um trecho disponível, guarde o álbum ou continue no celular.") : NULL,
      aberto ? i18n("Na página do título em estilo Vitrine, desça pelas seções para chegar a Música, elenco ou avaliações.") : NULL};
    case 23: return (rtmPeca){"star", i18n("Por temporada"),
      aberto ? i18n("Compare as médias das temporadas e consulte as notas de cada episódio quando houver avaliações.") : NULL,
      aberto ? i18n("Quando há dados de episódios, os cartões do Sense também podem destacar uma temporada nova ou uma série quase concluída.") : NULL};
    case 24: return (rtmPeca){"calendar-clock", i18n("Estreias"),
      aberto ? i18n("Percorra a agenda de estreias com o controle e escolha o que acompanhar.") : NULL,
      rtmNotaTrailer(aberto)};
    case 25: return (rtmPeca){"user-search", i18n("Busca por pessoa"),
      aberto ? i18n("Procure alguém pela Busca ou pelo Spotlight e abra sua filmografia.") : NULL, NULL};
    case 26: return (rtmPeca){"route", i18n("Trilhas"),
      aberto ? i18n("Siga uma trilha de cinema ou uma saga e acompanhe os filmes que já viu.") : NULL, NULL};
    case 27: return (rtmPeca){"notebook-pen", i18n("Curadoria"),
      aberto ? i18n("Em algumas jornadas, abra a nota sobre um filme para saber o que observar naquela obra.") : NULL, NULL};
    case 28: return (rtmPeca){"cloud-check", i18n("Cópia do Diário"),
      aberto ? i18n("Se quiser, autorize uma cópia privada do Diário do seu perfil.") : NULL,
      aberto ? i18n("Se conectar o Trakt ou o Simkl, parte do seu histórico pode preencher o Diário. As datas disponíveis variam por serviço.") : NULL};
    case 29: return (rtmPeca){"sofa", i18n("No mesmo sofá"),
      aberto ? i18n("Abra uma sessão local e mostre o QR a quem está na mesma rede. Vocês podem escolher por consenso ou por maioria.") : NULL, NULL};
    case 30: return (rtmPeca){"handshake", i18n("Mesmo ritmo"),
      aberto ? i18n("Acompanhe uma série em grupo. No modo Separados, um aviso ajuda quem avançou a esperar os demais.") : NULL, NULL};
    case 31: return (rtmPeca){"map", i18n("Sobre você"),
      aberto ? i18n("Consulte o mapa do perfil para explorar o que as suas escolhas revelam sobre o seu percurso.") : NULL, NULL};
    case 32: return (rtmPeca){"server", i18n("Seus servidores"),
      aberto ? i18n("Conecte Plex, Jellyfin ou Emby para consultar também os títulos dos seus servidores na Biblioteca.") : NULL,
      aberto ? i18n("Use o assistente de servidores nos Ajustes. Selecione a origem que já usa e siga as etapas de conexão.") : NULL};
    case 33: return (rtmPeca){"list-plus", i18n("Listas Trakt"),
      aberto ? i18n("Com sua conta conectada, adicione ou remova títulos das listas do Trakt que você pode editar.") : NULL, NULL};
    case 34: return (rtmPeca){"list-video", i18n("Listas públicas"),
      aberto ? i18n("Procure listas públicas e consulte suas listas do Simkl e do MDBList conforme as contas conectadas.") : NULL,
      aberto ? i18n("Para quem acompanha anime, há correções na escolha do próximo episódio e na numeração dos vistos no Simkl.") : NULL};
    case 35: return (rtmPeca){"box", i18n("TorBox"),
      aberto ? i18n("Se sua conta oferece esse conteúdo, acesse a biblioteca TorBox na área de listas.") : NULL, NULL};
    case 36: return (rtmPeca){"panel-right", i18n("Salvos"),
      aberto ? i18n("Consulte os títulos salvos pelo painel lateral.") : NULL, NULL};
    case 37: return (rtmPeca){"captions", i18n("Legendas"),
      aberto ? i18n("Escolha a faixa e personalize a fonte. Os ajustes de sincronização variam conforme o aparelho.") : NULL,
      aberto ? i18n("A busca de legendas de episódios também recebeu correções para arquivos repetidos e complementos que ficavam de fora.") : NULL};
    case 38: return (rtmPeca){"audio-lines", i18n("Outra faixa"),
      aberto ? i18n("Em fontes compatíveis, escolha o áudio de outra versão do título. Confira a sincronização ao reproduzir.") : NULL, NULL};
    case 39: return (rtmPeca){"skip-forward", i18n("Pular abertura"),
      aberto ? i18n("Quando o episódio tem marcações, pule a abertura, o resumo ou os créditos.") : NULL, NULL};
    case rtmModoNoite: return (rtmPeca){"audio-waveform", i18n("Modo noite"),
      rtmTextoNoite(aberto), NULL};
    case 41: return (rtmPeca){"layers", i18n("Trocar fonte"),
      aberto ? i18n("Confira informações de áudio e resolução e escolha outra fonte disponível no player.") : NULL, NULL};
    case 42: return (rtmPeca){"puzzle", i18n("Importar"),
      aberto ? i18n("Traga seus catálogos e complementos pela conta Stremio ou por um link do AIOManager. Revise o que vai entrar.") : NULL,
      aberto ? i18n("No primeiro acesso, você pode escolher um perfil, importar seu catálogo e conectar Trakt ou Simkl. As etapas são opcionais.") : NULL};
    case 43: return (rtmPeca){"lock-keyhole", i18n("PIN por perfil"),
      aberto ? i18n("Identifique cada pessoa da casa e proteja o acesso ao perfil com um PIN.") : NULL,
      aberto ? i18n("A versão também corrige um problema de preservação do PIN depois de excluir um perfil.") : NULL};
    case 44: return (rtmPeca){"baby", i18n("Perfil infantil"),
      !aberto ? NULL : temTv ? i18n("Ajuste a classificação dos títulos que a criança pode ver nesta TV. A restrição também vale para o guia ao vivo.") :
      i18n("Ajuste a classificação dos títulos que a criança pode ver nesta TV."), NULL};
    case 45: return (rtmPeca){"sliders-horizontal", i18n("Preferências"),
      aberto ? i18n("Parta de um conjunto pronto ou de um conjunto salvo no perfil. Revise antes de aplicar.") : NULL,
      aberto ? i18n("Ao concluir a configuração do perfil pela TV, você pode escolher um avatar para usar no aparelho.") : NULL};
    case rtmGravacoes: return (rtmPeca){"circle-dot", i18n("Gravações"),
      aberto ? i18n("Nos canais e aparelhos compatíveis, agende um programa e acompanhe a gravação. Requer armazenamento disponível.") : NULL, NULL};
    case rtmAoVivo: return (rtmPeca){"radio", i18n("Voltar ao vivo"),
      aberto ? i18n("Se o canal permitir pausar a transmissão, use Voltar ao vivo para acompanhar o que está passando agora.") : NULL, NULL};
    case rtmGuia: return (rtmPeca){"monitor-smartphone", i18n("Guia no celular"),
      aberto ? i18n("Use o código temporário da TV para editar o guia pelo celular. Confira as mudanças na TV antes de aplicar.") : NULL, NULL};
    case 49: return (rtmPeca){"plug-zap", i18n("AIOStreams"),
      aberto ? i18n("No painel do AIOStreams, confira serviços e catálogos. Revise as diferenças de um modelo antes de aplicar.") : NULL, NULL};
    case 50: return (rtmPeca){"stethoscope", i18n("Diagnóstico"),
      aberto ? i18n("Descreva o problema, acompanhe os testes e veja se outra fonte permite retomar a reprodução.") : NULL, NULL};
    case 51: return (rtmPeca){"activity", i18n("Seus serviços"),
      aberto ? i18n("Veja quais serviços e complementos estão respondendo e quais recursos estão disponíveis nesta TV.") : NULL, NULL};
    default: return (rtmPeca){0};
  }
}

// O matiz percorre a grade em diagonal. A mesma posição escolhe a lente
// correspondente no detalhe, sem depender da quantidade de itens filtrados.
static int rtmLente(int celula) {
  return (1 + (20 * (celula / 10) + 27 * (celula % 10)) / 40) % 8;
}

static unsigned rtmCor(int celula) {
  static const unsigned cores[] = {
    RT_RGB(138,223,255), RT_RGB(149,166,255), RT_RGB(206,155,255), RT_RGB(246,154,198),
    RT_RGB(255,177,124), RT_RGB(255,206,128), RT_RGB(140,234,185), RT_RGB(116,230,224)
  };
  return cores[rtmLente(celula)];
}

#ifndef NV_N21_SO_CONTROLE
typedef struct { int id; const char *icone, *rotulo; } rtmAcao;
static void rtmLinha(const R21Quadro *q, const rtmAcao *acoes, int n, int detalhe) {
  float larguras[4], total = 12 * (n - 1);
  for (int i = 0; i < n; ++i) {
    larguras[i] = fminf(detalhe ? 304 : 406, ceilf(rtLargura(acoes[i].rotulo, 22, 600)) + 82);
    total += larguras[i];
  }
  float x = detalhe ? 827 : 960 - total * .5f;
  for (int i = 0; i < n; ++i) {
    rtBotao(q, acoes[i].id, x, detalhe ? 837 : 930, larguras[i], 56,
            acoes[i].icone, acoes[i].rotulo, q->cor);
    x += larguras[i] + 12;
  }
}

static void rtmDireita(float y, float largura, unsigned cor, const char *texto) {
  float w = fminf(largura, ceilf(rtLargura(texto, 25, 500)) + 2);
  rtTexto(1807 - w, y, w, 25, 500, cor, texto);
}

static void rtmRodape(const R21Quadro *q, int pos) {
  rtCaixa(112, 879, 1696, 1, 0, rtAlfa(RT_BRANCO, q->contraste ? .45f : .14f));
  if (pos >= 0) {
    char numero[128];
    snprintf(numero, sizeof numero, i18n("%d de %d"), pos + 1, q->numDestaques);
    rtIcone("move-horizontal", 116, 947, 32, RT_SUAVE);
    rtTexto(166, 949, 655, 25, 500, RT_TEXTO, i18n("Escolha uma novidade"));
    rtCentro(830, 944, 260, 26, 500, q->contraste ? RT_BRANCO : RT_SUAVE, numero);
    rtmDireita(949, 650, RT_TEXTO, i18n("OK abre os detalhes"));
  } else {
    const rtmAcao acoes[] = {
      {RT_EXPLORAR, "grid-2x2", i18n("Explorar destaques")},
      {RT_CAPITULOS, "list", i18n("Capítulos")},
      {RT_EXTRAS, "layers", i18n("Mais exemplos")},
      {RT_SAIR, "check", i18n("Concluir")}
    };
    rtmLinha(q, acoes, 4, 0);
  }
}

static void rtmCentro(const R21Quadro *q, int pos, float t) {
  if (pos >= 0) {
    rtmPeca p = rtmLer(q->mural[pos], 1, q->temTv);
    float largura = rtLargura(p.descricao, 26, 400);
    float y = largura > 2 * 628 ? 333 : 346;
    float tamanho = largura > 4 * 628 ? 23 : 26;
    rtCentro(635, y, 650, 43, 700, RT_TEXTO, p.titulo);
    rtParagrafo(646, y + 71, 628, tamanho, 400, q->contraste ? RT_BRANCO : RT_SUAVE, p.descricao, 5, 1);
    return;
  }
  float v = rtEase((t - .09f) / 1.09f);
  float escala = 1 + .08f * (1 - v);
  float alfa = rtEase(t / .29f);
  if (!q->contraste && !q->opaco)
    rtLuz(972, 445, 958, 480, rtAlfa(RT_RGB(57,73,155), .23f * alfa));
  rtGrupo(960 - 228 * escala, 445 - 54 * escala, escala, alfa * (.32f + .68f * v));
  rtMarca(0, 0, 108, 1);
  rtTexto(112, 10, 344, 72, 700, RT_BRANCO, i18n("Nuvio 2.1"));
  rtFimGrupo();
}

static void rtmBloco(const R21Quadro *q, int pos, int selecionado, float t) {
  const int indice = q->mural[pos], id = RT_DESTAQUE + indice;
  const int celula = rtmCelula(q, pos), foco = pos == selecionado;
  float coluna = celula % 10 - 4.5f, linha = celula / 10 - 2.5f;
  float dx = 175 * coluna, dy = 134 * linha;
  float entrada = 1, alfa = 1, brilho = 0, legenda = 1;
  // Fases radiais do estudo. Assim que a pessoa entra na grade, todos os
  // alvos ficam em suas posições finais, mesmo durante a revelação.
  if (t < 2.3f) {
    float inicio = (sqrtf(coluna * coluna + linha * linha) - 1.39f) * .335f +
                   .012f * ((indice * 7) % 9) + .24f;
    // As peças logo abaixo da marca aguardam o fim do giro. O nome
    // aparece depois do ícone, quando a célula já está perto do destino.
    if (q->rapido) {
      if (linha==1.5f && fabsf(coluna)<2) inicio+=.84f;
      if (fabsf(linha)<1 && fabsf(coluna)==2.5f) inicio+=.31f;
    }
    if (t <= inicio) return;
    entrada = rtEase((t - inicio) / .64f);
    alfa = rtRampa(t, inicio, inicio + .275f);
    if (q->rapido) {
      brilho=rtRampa(t,inicio,inicio+.18f)*(1-rtRampa(t,inicio+.18f,inicio+.67f));
      legenda=rtRampa(t,inicio+.19f,inicio+.56f);
    }
  }
  float f = q->reduzido ? 0 : rtFoco(q, id);
  float escala = (.52f + .48f * entrada) * (1 + .06f * f);
  float x = 960 + dx * (1 - .21f * (1 - entrada)) - 82.5f * escala;
  float y = 445 + dy * (1 - .22f * (1 - entrada)) - 59 * escala - 2.5f * f;
  if (selecionado >= 0 && !foco && !q->contraste && !q->opaco) alfa *= .79f;
  rtmPeca p = rtmLer(indice, 0, q->temTv);
  rtGrupo(x, y, escala, alfa);
  if (brilho>0 && !q->contraste && !q->opaco)
    rtLuz(82.5f,40,158,118,rtAlfa(rtmCor(celula),.28f*brilho));
  if (foco) {
    rtSombra(0, 0, 165, 118, 24, .4f);
    rtCaixa(0, 0, 165, 118, 24, q->contraste ? RT_BRANCO : RT_RGB(243,242,239));
  }
  rtIcone(p.icone, 58, 15, 49, foco ? RT_TINTA : rtmCor(celula));
  unsigned tinta=foco ? RT_TINTA : q->contraste ? RT_BRANCO : RT_RGB(226,227,234);
  rtCentro(4, 77+7*(1-legenda), 157, 22, 500, rtAlfa(tinta,legenda), p.titulo);
  rtFimGrupo();
  if (alfa > .4f) {
    // Enquanto uma linha se abre, ícones vizinhos avançam em momentos
    // diferentes. Um toque só vale na parte visível dentro da própria célula.
    float esq = fmaxf(x, 960 + dx - 87.5f);
    float topo = fmaxf(y, 445 + dy - 67);
    float dir = fminf(x + 165 * escala, 960 + dx + 87.5f);
    float base = fminf(y + 118 * escala, 445 + dy + 67);
    if (dir > esq && base > topo) rtAlvo(id, esq, topo, dir - esq, base - topo);
  }
}

static void rtMural(const R21Quadro *q) {
  int pos = rtmPosicao(q, q->foco - RT_DESTAQUE);
  int saiuDaGrade = q->anterior >= RT_DESTAQUE && q->anterior < RT_DESTAQUE + rtmTotal;
  float t = q->reduzido || pos >= 0 || saiuDaGrade ? 3 : q->tempoTela;
  rtCaixa(0, 0, 1920, 1080, 0, RT_RGB(6,7,9));
  if (!q->contraste && !q->opaco) {
    unsigned cor = pos >= 0 ? rtmCor(rtmCelula(q, pos)) : RT_RGB(66,59,135);
    rtLuz(975, 445, 2010, 1580, rtAlfa(cor, pos >= 0 ? .093f : .102f));
  }
  rtmCentro(q, pos, t);
  for (int i = 0; i < q->numDestaques; ++i)
    if (i != pos) rtmBloco(q, i, pos, t);
  if (pos >= 0) rtmBloco(q, pos, pos, t);
  rtmRodape(q, pos);
}

static void rtDetalhe(const R21Quadro *q) {
  int pos = rtmPosicao(q, q->destaque);
  if (pos < 0) { rtMural(q); return; }
  int celula = rtmCelula(q, pos);
  unsigned cor = rtmCor(celula), texto = q->contraste ? RT_BRANCO : RT_SUAVE;
  rtmPeca p = rtmLer(q->destaque, 1, q->temTv);
  char numero[128], lente[32];
  snprintf(numero, sizeof numero, i18n("Destaque %d de %d"), pos + 1, q->numDestaques);
  snprintf(lente, sizeof lente, "ritmo21/lente-%d.png", rtmLente(celula));

  rtCaixa(0, 0, 1920, 1080, 0, RT_RGB(6,7,9));
  if (!q->contraste && !q->opaco) rtLuz(547, 492, 1734, 1488, rtAlfa(cor, .098f));
  rtMarca(64, 51, 64, 1);
  rtmDireita(63, 600, texto, numero);

  float t = q->reduzido ? 1 : q->tempoTela;
  float escala = .95f + .05f * rtEase(t / .52f);
  rtGrupo(445 - 323 * escala, 515 - 323 * escala, escala, .6f + .4f * rtEase(t / .49f));
  if (!q->contraste && !q->opaco) rtLuz(297, 284, 1085, 1085, rtAlfa(cor, .14f));
  rtConter(lente, 0, 0, 646, 646, 1);
  rtIcone(p.icone, 207, 213, 232, rtAlfa(RT_RGB(7,8,10), .46f));
  rtIcone(p.icone, 207, 207, 232, cor);
  rtFimGrupo();

  float y = p.nota ? 229 : 280;
  rtTexto(824, y, 937, 74, 700, RT_TEXTO, p.titulo);
  rtParagrafo(827, y + 119, 895, 35, 400, texto, p.descricao, p.nota ? 4 : 7, 0);
  if (p.nota) {
    rtCaixa(827, y + 314, 890, 1, 0, rtAlfa(RT_BRANCO, q->contraste ? .45f : .17f));
    rtParagrafo(827, y + 358, 864, 28, 400, texto, p.nota, 6, 0);
  }
  const rtmAcao acoes[] = {
    {RT_VOLTAR, "grid-2x2", i18n("Voltar")},
    {RT_ANT, "chevron-left", i18n("Anterior")},
    {RT_PROX, "chevron-right", i18n("Próximo")}
  };
  rtmLinha(q, acoes, 3, 1);
}
#endif
