// Testes unitarios, de regressao e ASan/UBSan para Onda 1 · Trilha 1A do Fluxo 06:
// B7 Salvos Dock D1 (geometria, alturas dinamicas ate y=1032, sem rodape legado,
// materiais Vidro/Solido), Menu "Mais" interno (solido nos 2 modos, ancoragem
// dinamica abaixo e inversao acima, foco exclusivo em Categoria, acoes reais,
// ordem de Back sem vazar 2 camadas, ponteiro limpo) e Movimento B0-M1.3
// (280/200 ms, reversao por Back, trava de input + guarda de OK retido, reduzido 120 ms).
#include "../src/salvospainel.c"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 gTick = 1000u;

static void sendKey(Uint32 type, SDL_Keycode sym, Uint8 repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = type;
  e.key.keysym.sym = sym;
  e.key.repeat = repeat;
  e.key.state = (type == SDL_KEYDOWN) ? SDL_PRESSED : SDL_RELEASED;
  spainel_evento(&e);
}

static void pressKey(SDL_Keycode sym) {
  sendKey(SDL_KEYDOWN, sym, 0);
  sendKey(SDL_KEYUP, sym, 0);
}

static void stepMs(uint32_t totalMs, uint32_t step) {
  uint32_t elapsed = 0u;
  while (elapsed < totalMs) {
    uint32_t d = (totalMs - elapsed < step) ? (totalMs - elapsed) : step;
    gTick += d;
    spainel_atualizar((float)d / 1000.0f, gTick);
    elapsed += d;
  }
}

static void setAnimReduzidas(int red) {
  char cfg[128];
  snprintf(cfg, sizeof cfg, "performanceAutoVersaoLocal 1\nidioma 0\nanimacoes %d\n", red ? 1 : 0);
  assert(dados_gravar("ajustes.txt", cfg));
  ajustes_dir(dados_dir());
  assert(ajustes_animacoes_reduzidas() == (red ? 1 : 0));
}

static void seedCatalogAndSaved(int totalSaved, int withProgress) {
  static CatItem itens[40];
  static CatFileira fils[2];
  int i, cwCount = 0;

  assert(totalSaved >= 0 && totalSaved <= 32);
  assert(withProgress >= 0 && withProgress <= totalSaved);
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);

  // Limpa salvos locais de execucoes anteriores do teste
  salvos_esquecer();
  salvos_iniciar();

  for (i = 0; i < totalSaved; i++) {
    CatItem *c = &itens[i];
    snprintf(c->imdb, sizeof c->imdb, "tt900%04d", i + 1);
    snprintf(c->tipo, sizeof c->tipo, "%s", (i % 2 == 0) ? "series" : "movie");
    snprintf(c->titulo, sizeof c->titulo, "Titulo B7 %02d", i + 1);
    snprintf(c->meta, sizeof c->meta, "%d", 2022 + (i % 4));
    c->nota = 82;
    c->naLista = 1;
    if (i < withProgress) {
      c->progresso = 45;
      c->temporada = 2;
      c->episodio = 4;
      c->restanteMin = 28;
    }
    salvos_definir(c, 1);
  }

  snprintf(fils[0].chave, sizeof fils[0].chave, "teste_salvos");
  snprintf(fils[0].titulo, sizeof fils[0].titulo, "Salvos");
  snprintf(fils[0].tipo, sizeof fils[0].tipo, "series");
  fils[0].ini = 0;
  fils[0].n = totalSaved;

  if (withProgress > 0) {
    for (i = 0; i < withProgress; i++) {
      itens[totalSaved + cwCount] = itens[i];
      cwCount++;
    }
    snprintf(fils[1].chave, sizeof fils[1].chave, "continue_watching");
    snprintf(fils[1].titulo, sizeof fils[1].titulo, "Continuar assistindo");
    snprintf(fils[1].tipo, sizeof fils[1].tipo, "series");
    fils[1].ini = totalSaved;
    fils[1].n = cwCount;
    cat_definir_tudo(itens, totalSaved + cwCount, fils, 2);
  } else {
    cat_definir_tudo(itens, totalSaved, fils, 1);
  }
  salvos_reconciliar();
}

static void assertFileExists(const char *path) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  fclose(f);
}

static void testGeometryAndDynamicHeights(void) {
  float hAvisosVazio, hSalvos2, hSalvos20, hAtivVazia, hAmigos, hAgendaVazia;
  int i;

  // Geometria exata do Dock D1: (1120, 40), 760, conteudo 696, recuo 32, teto 1032
  assert(fabsf(SP_X - 1120.0f) < 0.01f);
  assert(fabsf(SP_Y - 40.0f) < 0.01f);
  assert(fabsf(SP_W - 760.0f) < 0.01f);
  assert(fabsf(SP_RECUO - 32.0f) < 0.01f);
  assert(fabsf(SP_PAD - 32.0f) < 0.01f);
  assert(fabsf(SP_LINHA_X - 32.0f) < 0.01f);
  assert(fabsf(SP_INTERNO - 696.0f) < 0.01f);
  assert(fabsf(SP_LINHA_W - 696.0f) < 0.01f);
  assert(fabsf(SP_TETO_BASE - 1032.0f) < 0.01f);
  assert(fabsf(SP_H_MAX - 992.0f) < 0.01f);
  // Rodape legado removido
  assert(temRodape() == 0);

  // Icones usados pelo menu Mais devem existir em disco
  assertFileExists("deploy/app/art/icones/aj_folder.png");
  assertFileExists("deploy/app/art/icones/aj_bookmark.png");
  assertFileExists("deploy/app/art/icones/aj_x.png");

  // 1) Salvos com 2 itens (cabe sem estourar 992 e sem rolar)
  setAnimReduzidas(0);
  seedCatalogAndSaved(2, 1);
  spainel_abrir();
  stepMs(300u, 10u);
  assert(aba == SP_ABA_SALVOS);
  assert(foco == 0);
  assert(abaLigada(SP_ABA_SENSE) == 0);
  assert(abaNaFaixa(SP_ABA_SALVOS) == 1);
  assert(abaNaFaixa(SP_ABA_AVISOS) == 1);
  assert(abaNaFaixa(SP_ABA_AGENDA) == 1);

  hSalvos2 = painelAltura();
  assert(hSalvos2 >= SP_H_MIN && hSalvos2 < SP_H_MAX);
  assert(SP_Y + hSalvos2 < SP_TETO_BASE);
  // Navegar nos 2 itens nao deve exigir rolagem
  pressKey(SDLK_DOWN);
  stepMs(100u, 10u);
  assert(foco == 1);
  assert(scrollY < 0.5f);

  // 2) Avisos vazio: altura compacta proxima da referencia (~378-385 px)
  spainel_ir_aba(SP_ABA_AVISOS);
  stepMs(100u, 10u);
  hAvisosVazio = painelAltura();
  assert(hAvisosVazio >= SP_H_MIN && hAvisosVazio < 450.0f);
  assert(hAvisosVazio < hSalvos2);

  // 3) Atividade vazia e com itens sinteticos
  spainel_ir_aba(SP_ABA_ATIVIDADE);
  stepMs(100u, 10u);
  hAtivVazia = painelAltura();
  assert(hAtivVazia >= SP_H_MIN && hAtivVazia < 500.0f);

  // 4) Amigos (Social)
  spainel_ir_aba(SP_ABA_SOCIAL);
  stepMs(100u, 10u);
  hAmigos = painelAltura();
  assert(hAmigos >= SP_H_MIN && hAmigos <= SP_H_MAX);

  // 5) Agenda vazia
  spainel_ir_aba(SP_ABA_AGENDA);
  stepMs(100u, 10u);
  hAgendaVazia = painelAltura();
  assert(hAgendaVazia >= SP_H_MIN && hAgendaVazia <= SP_H_MAX);

  // 6) Salvos com 20 itens: altura trava em SP_H_MAX (y=1032) e rola so o excesso
  spainel_fechar();
  stepMs(250u, 10u);
  assert(!spainel_visivel());

  seedCatalogAndSaved(20, 2);
  // D1-01 reabre a Agenda usada acima. Aqui medimos a lista de Salvos.
  spainel_ir_aba(SP_ABA_SALVOS);
  stepMs(300u, 10u);
  assert(aba == SP_ABA_SALVOS && nLinhas == 20);
  hSalvos20 = painelAltura();
  assert(fabsf(hSalvos20 - SP_H_MAX) < 0.01f);
  assert(fabsf(SP_Y + hSalvos20 - SP_TETO_BASE) < 0.01f);
  assert(fabsf(listaBase() - (SP_TETO_BASE - SP_PAD_BASE)) < 0.01f);
  assert(scrollY < 0.5f);
  for (i = 0; i < 10; i++) pressKey(SDLK_DOWN);
  stepMs(400u, 16u);
  assert(foco == 10);
  assert(scrollY > 100.0f);

  // Materiais em runtime: Vidro (42%) vs Solido (85%)
  ajustes_definir_vidro(1);
  assert(fabsf(SP_VEU - 0.42f) < 0.001f);
  ajustes_definir_vidro(0);
  assert(fabsf(SP_VEU - 0.85f) < 0.001f);

  spainel_fechar();
  stepMs(250u, 10u);
  assert(!spainel_visivel());
  printf("  [PASS] Geometria Dock D1, alturas dinamicas (5 abas ate y=1032), sem rodape e materiais\n");
}

static void testMotionB0M13(void) {
  float eMid, dxMid, vMid;

  seedCatalogAndSaved(4, 2);

  // 1) Modo normal: abertura 280 ms (ENTRA06), veu 200 ms linear, trava 280 ms
  setAnimReduzidas(0);
  spainel_abrir();
  assert(aberto == 1);
  assert(movAtivo == 1);
  assert(movTravaMs == 280u);
  assert(spEntradaTravada() == 1);
  assert(fabsf(entrada - 0.0f) < 0.001f);
  assert(fabsf(spPainelDx() - 64.0f) < 0.01f);

  // Metade da abertura (140 ms): ainda travado, deslocamento e veu intermediarios
  stepMs(140u, 10u);
  assert(spEntradaTravada() == 1);
  assert(entrada > 0.1f && entrada < 0.99f);
  assert(spPainelDx() > 0.5f && spPainelDx() < 63.5f);
  assert(spVeuFator() > 0.65f && spVeuFator() < 0.75f);

  // Durante trava: setas e MENU nao atuam; OK retido arma okBloqAteSoltar
  pressKey(SDLK_DOWN);
  assert(foco == 0);
  pressKey(SDLK_MENU);
  assert(maisAberto == 0);
  sendKey(SDL_KEYDOWN, SDLK_RETURN, 0);
  assert(okBloqAteSoltar == 1);
  assert(okDesde == 0);

  // Aos 200 ms: veu ja em 1.0, caixa ainda entrando e input travado
  stepMs(60u, 10u);
  assert(fabsf(spVeuFator() - 1.0f) < 0.001f);
  assert(entrada < 1.0f);
  assert(spEntradaTravada() == 1);

  // Aos 280 ms: entrada concluida e input liberado, MAS OK retido continua bloqueado
  stepMs(80u, 10u);
  assert(fabsf(entrada - 1.0f) < 0.001f);
  assert(fabsf(spPainelDx()) < 0.001f);
  assert(spEntradaTravada() == 0);
  assert(okBloqAteSoltar == 1);

  // Repeat e KEYUP do OK retido NAO podem abrir o titulo
  sendKey(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(okDesde == 0);
  assert(spainel_pediu_abrir() == NULL);
  sendKey(SDL_KEYUP, SDLK_RETURN, 0);
  assert(okBloqAteSoltar == 0);
  assert(aberto == 1);
  assert(spainel_pediu_abrir() == NULL);

  // Novo toque limpo de OK apos soltura funciona normalmente
  pressKey(SDLK_DOWN);
  assert(foco == 1);
  pressKey(SDLK_RETURN);
  assert(spainel_pediu_abrir() != NULL);
  assert(aberto == 0);
  stepMs(220u, 10u);
  assert(!spainel_visivel());

  // 2) Reversao limpa no meio da abertura ao pressionar Back (sem salto)
  spainel_abrir();
  stepMs(140u, 10u);
  eMid = entrada;
  dxMid = spPainelDx();
  vMid = spVeuFator();
  assert(eMid > 0.1f && eMid < 0.99f);
  pressKey(SDLK_ESCAPE);
  assert(aberto == 0);
  assert(fabsf(movPainel.de - eMid) < 0.001f);
  assert(fabsf(movPainel.ate - 0.0f) < 0.001f);
  assert(movPainel.ms == 200u);
  assert(movPainel.curva == SAI06);
  stepMs(20u, 10u);
  assert(entrada < eMid && entrada > 0.0f);
  assert(spPainelDx() > dxMid);
  assert(spVeuFator() < vMid && spVeuFator() > 0.0f);
  stepMs(180u, 10u);
  assert(fabsf(entrada) < 0.001f);
  assert(fabsf(spVeuFator()) < 0.001f);
  assert(!spainel_visivel());

  // 3) Movimento reduzido: caixa na posicao final (dx=0) e veu imediatos, fade 120 ms
  setAnimReduzidas(1);
  spainel_abrir();
  assert(movTravaMs == 120u);
  assert(spEntradaTravada() == 1);
  assert(fabsf(spPainelDx()) < 0.001f);
  assert(fabsf(spVeuFator() - 1.0f) < 0.001f);
  stepMs(60u, 10u);
  assert(fabsf(entrada - 0.5f) < 0.02f);
  assert(fabsf(spPainelDx()) < 0.001f);
  assert(spEntradaTravada() == 1);
  stepMs(60u, 10u);
  assert(fabsf(entrada - 1.0f) < 0.001f);
  assert(spEntradaTravada() == 0);

  // Fechamento em reduzido: 120 ms linear com dx=0
  pressKey(SDLK_ESCAPE);
  assert(aberto == 0);
  assert(movPainel.ms == 120u);
  assert(movPainel.curva == LINEAR06);
  stepMs(60u, 10u);
  assert(fabsf(entrada - 0.5f) < 0.02f);
  assert(fabsf(spPainelDx()) < 0.001f);
  stepMs(60u, 10u);
  assert(!spainel_visivel());

  setAnimReduzidas(0);
  printf("  [PASS] Movimento B0-M1.3 (280/200 ms, reversao por Back, trava + OK retido, reduzido 120 ms)\n");
}

static void testInternalMaisMenuAndBackLayering(void) {
  GfxRect rTop, rNoProg, rBottom;
  int invTop = -1, invNoProg = -1, invBottom = -1;
  char idItem0[24], idItem2[24], idItem3[24];
  int i;

  seedCatalogAndSaved(12, 2); // 0..1 com progresso (Continuar), 2..11 sem progresso (Salvos)
  setAnimReduzidas(0);
  spainel_abrir();
  stepMs(300u, 10u);
  assert(nLinhas == 12);
  assert(nCont == 2);
  snprintf(idItem0, sizeof idItem0, "%s", linhas[0].id);
  snprintf(idItem2, sizeof idItem2, "%s", linhas[2].id);
  snprintf(idItem3, sizeof idItem3, "%s", linhas[3].id);

  // 1) Abrir Mais via tecla MENU no item 0 (com progresso): 3 itens, 704x216, x=1148, foco exclusivo em Categoria
  pressKey(SDLK_MENU);
  assert(maisAberto == 1);
  assert(!ctx_aberto()); // ZERO acoplamento com ctxmenu.c
  assert(maisFoco == 0);
  assert(maisAcoes[0] == SP_MAIS_CATEGORIA);
  assert(maisAcoes[1] == SP_MAIS_REMOVER);
  assert(maisAcoes[2] == SP_MAIS_TIRAR_CONT);
  assert(maisN == 3);
  assert(spPontVale() == 0); // ponteiro atras bloqueado

  rTop = maisCalcularRect(0.0f, &invTop);
  assert(fabsf(rTop.x - 1148.0f) < 0.01f);
  assert(fabsf(rTop.w - 704.0f) < 0.01f);
  assert(fabsf(rTop.h - 216.0f) < 0.01f);
  assert(invTop == 0); // ancorado abaixo do item 0
  assert(rTop.y + rTop.h <= SP_TETO_BASE + 0.01f);

  // Avancar atualizacao: foco de fundo zera (zero 2o foco ativo atras)
  stepMs(250u, 10u);
  assert(animFoco[0] < 0.01f);
  assert(maisAnim[0] > 0.99f);

  // Ponteiro em linha de fundo nao altera foco enquanto Mais esta aberto
  ponteiroTitulo(2, 0);
  assert(foco == 0);

  // 2) Back fecha APENAS Mais (nao atravessa 2 camadas) e restaura foco no item 0
  pressKey(SDLK_ESCAPE);
  assert(maisAberto == 0);
  assert(aberto == 1);
  assert(foco == 0);
  stepMs(200u, 10u);
  assert(animFoco[0] > 0.9f);

  // 3) Abertura por OK longo (hold) bloqueia OK retido dentro de Mais
  abrirMenuModo(1);
  assert(maisAberto == 1);
  assert(okBloqAteSoltar == 1);
  sendKey(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(maisAberto == 1 && pop == POP_NADA);
  sendKey(SDL_KEYUP, SDLK_RETURN, 0);
  assert(okBloqAteSoltar == 0 && maisAberto == 1 && pop == POP_NADA);

  // OK limpo em Categoria (maisFoco == 0) fecha Mais e abre POP_MOVER
  pressKey(SDLK_RETURN);
  assert(maisAberto == 0);
  assert(pop == POP_MOVER);
  assert(strcmp(popItem, idItem0) == 0);
  // Back fecha POP_MOVER sem fechar o Dock
  pressKey(SDLK_ESCAPE);
  assert(pop == POP_NADA);
  assert(aberto == 1);
  assert(foco == 0);

  // 4) Ancoragem em item proximo do rodape (y=1032) inverte ACIMA do item
  for (i = 0; i < 6; i++) pressKey(SDLK_DOWN);
  stepMs(400u, 16u);
  assert(foco == 6);
  pressKey(SDLK_MENU);
  assert(maisAberto == 1);
  assert(maisN == 2); // item sem progresso: Categoria + Remover dos Salvos
  rBottom = maisCalcularRect(0.0f, &invBottom);
  assert(fabsf(rBottom.w - 704.0f) < 0.01f);
  assert(fabsf(rBottom.h - 152.0f) < 0.01f);
  assert(invBottom == 1); // inverteu acima para nao vazar de y=1032
  assert(rBottom.y >= SP_Y + 8.0f - 0.01f);
  assert(rBottom.y + rBottom.h <= SP_TETO_BASE + 0.01f);
  {
    float itemTop = listaTopo() + SP_FOCO_AR - scrollY + linhas[6].ly;
    assert(rBottom.y + rBottom.h <= itemTop + 0.01f);
  }
  pressKey(SDLK_ESCAPE);
  assert(maisAberto == 0 && aberto == 1 && foco == 6);

  // 5) "Tirar de Continuar" no item 0 zera progresso mas MANTEM nos Salvos
  for (i = 0; i < 6; i++) pressKey(SDLK_UP);
  stepMs(300u, 16u);
  assert(foco == 0);
  pressKey(SDLK_MENU);
  assert(maisAberto == 1 && maisN == 3);
  pressKey(SDLK_DOWN); // Remover dos Salvos
  pressKey(SDLK_DOWN); // Tirar de Continuar
  assert(maisFoco == 2 && maisAcoes[maisFoco] == SP_MAIS_TIRAR_CONT);
  pressKey(SDLK_RETURN);
  assert(maisAberto == 0);
  assert(aberto == 1);
  assert(salvos_tem(idItem0) == 1); // continua salvo!
  assert(nCont == 1);               // saiu de Continuar!

  // 6) "Remover dos Salvos" em item sem progresso remove dos Salvos e move foco para o vizinho
  // Ir para o item `idItem2`
  {
    int idx2 = -1;
    for (i = 0; i < nLinhas; i++) if (salvos_mesmo_titulo(linhas[i].id, idItem2)) { idx2 = i; break; }
    assert(idx2 >= 0);
    foco = idx2;
  }
  pressKey(SDLK_MENU);
  assert(maisAberto == 1 && maisN == 2);
  rNoProg = maisCalcularRect(0.0f, &invNoProg);
  assert(fabsf(rNoProg.h - 152.0f) < 0.01f);
  pressKey(SDLK_DOWN); // Remover dos Salvos
  assert(maisFoco == 1 && maisAcoes[maisFoco] == SP_MAIS_REMOVER);
  pressKey(SDLK_RETURN);
  assert(maisAberto == 0);
  assert(aberto == 1);
  assert(salvos_tem(idItem2) == 0);
  assert(nLinhas == 11);
  assert(foco >= 0 && foco < nLinhas);
  assert(salvos_mesmo_titulo(linhas[foco].id, idItem3));

  // 7) Ordem estrita de Back: faixa expandida recolhe ANTES de fechar o Dock
  foco = 0;
  stepMs(100u, 10u);
  pressKey(SDLK_UP); // vai para barra de filtros
  assert(foco == SP_FOCO_BARRA && faixaExpandida == 0);
  pressKey(SDLK_UP); // sobe para faixa de abas (expande faixa)
  assert(foco == SP_FOCO_ABAS && faixaExpandida == 1);

  // 1o Back: recolhe faixa expandida e devolve foco a lista, Dock CONTINUA aberto
  pressKey(SDLK_ESCAPE);
  assert(aberto == 1);
  assert(faixaExpandida == 0);
  assert(foco == 0);

  // 2o Back: agora fecha o Dock
  pressKey(SDLK_ESCAPE);
  assert(aberto == 0);
  stepMs(250u, 10u);
  assert(!spainel_visivel());

  printf("  [PASS] Menu Mais interno (ancoragem/inversao, foco exclusivo, acoes, Back em camadas, ponteiro)\n");
}

static void testConfirmacaoCategoriaG04(void) {
  const char *id = "tt9000001";
  seedCatalogAndSaved(2, 0);
  setAnimReduzidas(0);
  spainel_ir_aba(SP_ABA_SALVOS);
  stepMs(300u, 10u);
  int cat = sorg_criar_categoria("Terror");
  assert(cat > 0 && salvos_tem(id));
  sorg_mover(id, cat);
  gerCats = 1;
  popCat = cat;
  popAbrir(POP_EXCLUIR);
  assert(perguntaCategoriaTV() && popFoco == 0 && popN == 2);
  pressKey(SDLK_RETURN);
  assert(pop == POP_NADA && sorg_categoria_de(id) == cat);

  popAbrir(POP_EXCLUIR);
  sendKey(SDL_KEYDOWN, SDLK_RIGHT, 1);
  assert(popFoco == 0);
  pressKey(SDLK_RIGHT);
  assert(popFoco == 1);
  sendKey(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(pop == POP_EXCLUIR && sorg_categoria_de(id) == cat);
  pressKey(SDLK_LEFT);
  assert(pop == POP_EXCLUIR && popFoco == 0);
  pressKey(SDLK_ESCAPE);
  okExcluirCat(1, cat);
  assert(pop == POP_NADA && sorg_categoria_de(id) == cat);

  popAbrir(POP_EXCLUIR);
  okExcluirCat(1, cat + 1);
  assert(popFoco == 0 && sorg_categoria_de(id) == cat);
  focoExcluirCat(1, cat);
  assert(popFoco == 1 && sorg_categoria_de(id) == cat);
  okExcluirCat(0, cat);
  assert(pop == POP_NADA && sorg_categoria_de(id) == cat);
  popAbrir(POP_EXCLUIR);
  pressKey(SDLK_RIGHT);
  pressKey(SDLK_RETURN);
  assert(pop == POP_NADA && sorg_categoria_indice(cat) < 0);
  assert(sorg_categoria_de(id) == 0 && salvos_tem(id));
  gerCats = 0;
  spainel_fechar();
  stepMs(250u, 10u);
  puts("  [PASS] G04 cancelamento, Voltar, repetição, ponteiro e títulos preservados");
}

static int dummyBgCalled;
static void dummyBgCb(int a, int b) { (void)a; (void)b; dummyBgCalled++; }

static void testPointerAndMaterialContracts(void) {
  GfxRect rVidro, rSolido;
  int invV = -1, invS = -1;

  seedCatalogAndSaved(3, 1);
  setAnimReduzidas(0);
  spainel_abrir();
  stepMs(300u, 10u);

  // Ponteiro: registrar alvo de fundo e abrir Mais; ponteiro_camada limpa fundo
  ponteiro_iniciar();
  ponteiro_teste_janela(1920, 1080);
  ponteiro_quadro(gTick);
  dummyBgCalled = 0;
  ponteiro_alvo(0.0f, 0.0f, 1920.0f, 1080.0f, dummyBgCb, dummyBgCb, 0, 0);
  pressKey(SDLK_MENU);
  assert(maisAberto == 1);
  assert(!ctx_aberto());
  assert(spPontVale() == 0);
  // Mesmo com Vidro ou Solido, geometria do Mais e identica e superficie e sempre solida (NV_C_GLASS_SOLID)
  ajustes_definir_vidro(1);
  rVidro = maisCalcularRect(0.0f, &invV);
  ajustes_definir_vidro(0);
  rSolido = maisCalcularRect(0.0f, &invS);
  assert(fabsf(rVidro.w - 704.0f) < 0.01f && fabsf(rVidro.h - 216.0f) < 0.01f);
  assert(fabsf(rSolido.w - 704.0f) < 0.01f && fabsf(rSolido.h - 216.0f) < 0.01f);
  assert(invV == invS);
  // Callback de ponteiro do Mais muda maisFoco sem alterar foco de fundo
  ponteiroMaisFoco(1, 0);
  assert(maisFoco == 1 && foco == 0);
  // Limpeza de camada como desenhaMais faz: fundo nao recebe eventos fora do Mais
  ponteiro_camada();
  ponteiro_alvo(rSolido.x + SP_MAIS_PAD_X, rSolido.y + SP_MAIS_PAD_Y,
                rSolido.w - SP_MAIS_PAD_X * 2.0f, SP_MAIS_ROW_H,
                ponteiroMaisFoco, ponteiroMaisOk, 0, 0);
  ponteiro_desenhar();
  {
    SDL_Event mv;
    memset(&mv, 0, sizeof mv);
    mv.type = SDL_MOUSEMOTION;
    mv.motion.x = 100;
    mv.motion.y = 100;
    ponteiro_evento(&mv, spainel_evento);
  }
  assert(dummyBgCalled == 0);
  pressKey(SDLK_ESCAPE);
  assert(maisAberto == 0 && aberto == 1);

  // Sense continua acessivel via spainel_abrir_sense() mesmo fora das 5 abas padrao
  spainel_abrir_sense();
  assert(aba == SP_ABA_SENSE);
  assert(abaNaFaixa(SP_ABA_SENSE) == 1);

  spainel_fechar();
  stepMs(250u, 10u);
  assert(!spainel_visivel());
  printf("  [PASS] Contratos de ponteiro limpo, solido nos 2 materiais e acesso a Sense\n");
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && dir[0]);
  dados_iniciar(dir);
  setAnimReduzidas(0);

  printf("Testando F06 B7 Salvos Dock D1 + Menu Mais + B0-M1.3...\n");
  testGeometryAndDynamicHeights();
  testMotionB0M13();
  testInternalMaisMenuAndBackLayering();
  testPointerAndMaterialContracts();
  testConfirmacaoCategoriaG04();
  printf("PASSOU: todos os cenarios de F06 B7 Salvos Dock D1 + B0-M1.3.\n");
  return 0;
}
