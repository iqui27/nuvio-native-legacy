static void iosAjustarRolagem(void) {
  static float largura, altura, destaque, passos[MAX_FIL], alturas[MAX_FIL];
  static int quantidade;
  if (!layout_modo_mobile() || !nFileiras) {
    quantidade = 0;
    return;
  }
  int mudou = largura != NV_TELA_W || altura != NV_TELA_H;
  if (!mudou && quantidade == nFileiras) return;
  float repouso = fmaxf(0, empurraHero());
  int adaptar = mudou && quantidade == nFileiras;
  float anterior = 0, atual = 0, novaPosicao = scrollY;
  if (adaptar && scrollY < 0)
    novaPosicao = -ios_reposicionar(-scrollY, destaque, repouso, repouso);
  for (int linha = 0; linha < nFileiras; linha++) {
    float passo = passoFil(linha);
    float alturaLinha = HOME_CAB_H + alturaTotalFil(linha) + fileiraGap();
    if (adaptar && toqueLivreX[linha]) {
      scrollX[linha] = ios_reposicionar(scrollX[linha], passos[linha], passo, toqueHomeMaxX(linha));
      velX[linha] = 0;
    }
    if (adaptar && scrollY >= anterior && scrollY < anterior + alturas[linha])
      novaPosicao = atual + ios_reposicionar(scrollY - anterior, alturas[linha], alturaLinha, alturaLinha);
    anterior += alturas[linha];
    atual += alturaLinha;
    alturas[linha] = alturaLinha;
    passos[linha] = passo;
  }
  if (adaptar && (toqueLivreY || toqueHeroYPreso)) {
    scrollY = anim_clamp(novaPosicao, -repouso, toqueHomeMaxY());
    velY = 0;
  }
  quantidade = nFileiras;
  largura = NV_TELA_W;
  altura = NV_TELA_H;
  destaque = repouso;
}
