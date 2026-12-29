// Palco columns contract (Fluxo 08, round 2): four fixed columns, depth read
// from state, Back restores the opener row, values change only on OK. Measured
// in physical pixels across factory default, 3x6 scale matrix, and fixed
// external rail. Isolated storage, no window, no network.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
}
static void settle(void) { for (int i = 0; i < 240; i++) ajustes_atualizar(1.0f / 60.0f, 0); }
static int near(float a, float b) { return fabsf(a - b) < 1.5f; }
static int block(int sec, const char *title) {
  for (int i = secIni[sec] + 1; i < secFim(sec); i++)
    if (triTopico(i) && !strcmp(TELA[i].titulo, title)) return i;
  return -1;
}
// Columns touch neither each other nor the margins, and the inspector keeps
// room for the preview. With room to spare the widths are the spec's.
static void columns(int nivel, float expectX0) {
  static const float W[2][3] = { { 400, 0, 640 }, { 88, 372, 604 } };
  float s = ajustes_tamanho_ajustes(), g = ajEscalaBase(), vao = 24.0f, x = expectX0;
  GfxRect c[4];
  int justo;
  r2Colunas(nivel, c);
  justo = c[3].w * s > 480.0f + 1.5f;   // the middle columns only yield to keep 480
  assert(c[3].w * s > 480.0f - 1.5f);
  for (int i = 0; i < 4; i++) {
    if (!nivel && i == 1) continue;
    assert(near(c[i].x * s, x));
    if (i < 3 && justo) assert(near(c[i].w * s, W[!!nivel][i] * g));
    assert(near(c[i].y * s, c[0].y * s) && near(c[i].h * s, c[0].h * s));
    x += c[i].w * s + vao;
  }
  assert(near((c[3].x + c[3].w) * s, NV_LAYOUT_REAL_W - 48.0f));
  assert((c[0].y + c[0].h) * s < 1080.0f);
}
static void verifyDepths(float expectX0) {
  assert(triBladeLayout() && near(triX0() * ajustes_tamanho_ajustes(), expectX0));
  triIrSecoes(); settle();
  assert(triProfundidade() == 0 && r2Nivel() == 0); columns(0, expectX0);
  triEntrar(AJS_REPRODUCAO); settle();
  assert(r2Nivel() == 1); columns(1, expectX0);
  int fonte = block(AJS_REPRODUCAO, "Escolha da fonte"), regras = block(AJS_REPRODUCAO, "Regras principais");
  assert(fonte >= 0 && regras > fonte && TELA[fonte].tipo == IT_SUB);
  focar(fonte); key(SDLK_RIGHT); settle();
  assert(triPai == fonte && r2Nivel() == 2 && focoItem == regras); columns(2, expectX0);
  key(SDLK_RIGHT); settle();
  assert(triSubmenu == regras && r2Nivel() == 3); columns(3, expectX0);
  key(SDLK_ESCAPE); assert(r2Nivel() == 2 && focoItem == regras);
  key(SDLK_ESCAPE); assert(r2Nivel() == 1 && focoItem == fonte);
  triIrSecoes(); settle();
}
// The focus (docs/motion): the item itself rises where it is, a little past its size, and the
// old one settles without bounce; it arrives 9 px from the side the arrow came from. The same
// at 30, 60 and 120 Hz; reduced motion goes straight there.
static void placa(void) {
  int anim = valor[AJ_ANIM];
  float em200[3];
  int q = 0;
  valor[AJ_ANIM] = 0;
  for (int hz = 30; hz <= 120; hz *= 2, q++) {
    float dt = 1.0f / hz, pico = 0;
    R2Foco *f;
    memset(r2Focos, 0, sizeof r2Focos); r2FDx = 0; r2FDy = 1; r2FocoAgora = 0;
    f = r2FocoDe(7, 1);
    assert(f && f->vy.x == -7.0f && f->m.x < 0.01f);
    for (int i = 0; i < hz; i++) {
      r2FocosPasso(dt, 0); r2FocoDe(7, 1);
      if (f->m.x > pico) pico = f->m.x;
      if (i + 1 == hz / 5) em200[q] = f->m.x;
    }
    assert(pico > 1.02f && pico < 1.08f && fabsf(f->m.x - 1) < 0.005f && f->vy.x == 0);
    r2FocoDe(7, 0);
    for (int i = 0; i < hz; i++) { float a = f->m.x; r2FocosPasso(dt, 0); assert(f->m.x <= a && f->m.x >= 0); }
    assert(f->m.x == 0 && !r2FocoDe(7, 0));
  }
  assert(fabsf(em200[0] - em200[1]) < 0.002f && fabsf(em200[1] - em200[2]) < 0.002f);
  valor[AJ_ANIM] = 1; memset(r2Focos, 0, sizeof r2Focos);
  assert(r2FocoDe(9, 1)->m.x == 1 && r2FocoDe(9, 1)->vy.x == 0);
  r2Bater(1); assert(r2Borda.x == 0 && r2Borda.v == 0);
  valor[AJ_ANIM] = anim; memset(r2Focos, 0, sizeof r2Focos);
}

// Pages that replaced the sheets: they take the panel, the keys walk them and Back returns.
static void paginas(void) {
  FonteFiltroConfig antes, g;
  int m = -1, i;
  valor[AJ_AVANCADAS] = 1;
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == AJ_FILTROS_FONTES) m = i;
  assert(m >= 0);
  fontefalha_filtro(&antes); g = antes; memset(&g, 0, sizeof g); fontefalha_filtro_definir(&g);
  triIrSecoes(); focarOpcao(AJ_FILTROS_FONTES); triIlha = TRI_LISTA; triSubmenu = triDono(m); settle();
  assert(r2Nivel() == 3);
  ffAbrir(); settle();
  assert(psCenaTipo() == PC_FIL && psHosp == 1 && !tfVisivel(&ajFolha));
  key(SDLK_DOWN); key(SDLK_DOWN); assert(ffFoco == 2 && !fiDir);
  key(SDLK_RIGHT); assert(fiDir && ffValorFoco == 0);
  key(SDLK_RIGHT); key(SDLK_DOWN); assert(ffValorFoco == 4);
  key(SDLK_RETURN); fontefalha_filtro(&g); assert(g.excluir[FONTEFILTRO_QUALIDADE] == fontefiltro_bit(FONTEFILTRO_QUALIDADE, 4));
  key(SDLK_RETURN); fontefalha_filtro(&g); assert(!g.excluir[FONTEFILTRO_QUALIDADE]);
  key(SDLK_LEFT); key(SDLK_LEFT); assert(!fiDir);
  key(SDLK_DOWN); key(SDLK_RETURN); key(SDLK_RIGHT); key(SDLK_RETURN); fontefalha_filtro(&g); assert(g.maxGB == 5);
  key(SDLK_ESCAPE); assert(!fiDir && frAberta == 6); key(SDLK_ESCAPE); settle();
  assert(!frAberta && psHosp == 0 && psL == 0);
  for (i = 0; i < FF_LINHAS; i++) { ffFoco = i; for (int k = 0; k < fiN(); k++) { char b[200]; fiValorTexto(k, b, sizeof b); assert(b[0] && fiValorDiz(k)[0]); } }
  ffFoco = 0; fontefalha_filtro_definir(&antes);
  // The Debrid page: connect without a key, manage with one.
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == AJ_DEBRID_RD) m = i;
  focarOpcao(AJ_DEBRID_RD); triIlha = TRI_LISTA; triSubmenu = triDono(m); settle();
  pgDebAbrir(AJ_DEBRID_RD); settle();
  assert(psCenaTipo() == PC_DEB && psAtiva() && psHosp == 1);
  key(SDLK_ESCAPE); settle(); assert(!debFolhaOp && psHosp == 0);
  triIrSecoes(); settle();
}

// The trip between levels: one spring, no overshoot, reversible from where it is,
// and the new column always fills exactly the gap (columns never overlap).
static void viagem(void) {
  int anim = valor[AJ_ANIM];
  valor[AJ_ANIM] = 0;
  for (int hz = 30; hz <= 120; hz *= 2) {
    float dt = 1.0f / hz, ant;
    focarSecao(0); triIrSecoes(); settle();
    assert(!r2GeoViva() && r2Nivel() == 0);
    key(SDLK_RIGHT); ajustes_atualizar(dt, 0);
    assert(r2Nivel() == 1 && r2GeoViva() && r2GeoRaiz && r2Geo < 0.3f);
    ant = r2Geo;
    for (int i = 0; i < hz / 12; i++) { ajustes_atualizar(dt, 0); assert(r2Geo >= ant && r2Geo <= 1); ant = r2Geo; }
    assert(ant > 0.05f && ant < 0.95f);
    key(SDLK_ESCAPE); ajustes_atualizar(dt, 0);   // back halfway: no jump
    assert(r2Nivel() == 0 && r2GeoAlvo == 0 && fabsf(r2Geo - ant) < 12.0f * dt);
    for (int i = 0; i < hz && r2GeoViva(); i++) { float p = r2Geo; ajustes_atualizar(dt, 0); assert(r2Geo <= p && r2Geo >= 0); }
    assert(!r2GeoViva() && r2Geo == 0);
    // Up and down: the neighbour column restarts its cascade; the geometry stays.
    // The column waits 140 ms after the last arrow (docs/motion/ajustes-movimento.html).
    { int era = r2VSec, passos = 0;
      key(SDLK_DOWN); ajustes_atualizar(dt, 0);
      assert(r2Casc == 1 && r2Esp > 0 && r2VSec == era && triSecFoco == era + 1);
      for (int i = 0; i < hz / 10; i++) ajustes_atualizar(dt, 0);
      key(SDLK_DOWN);                                          // held: the wait starts over, nothing in between is built
      for (int i = 0; i < hz / 10; i++) { ajustes_atualizar(dt, 0); assert(r2VSec == era); }
      while (r2VSec == era && passos < hz) { ajustes_atualizar(dt, 0); passos++; }
      assert(r2VSec == era + 2 && r2SSec == era && r2Casc < 0.5f && r2SaiMs < 40 && !r2GeoViva() && r2CascDir == 1);
      assert((float)passos * dt < 0.08f); }
    settle(); assert(r2Casc == 1 && r2Esp <= 0);
    // Entering flushes the wait.
    key(SDLK_UP); ajustes_atualizar(dt, 0); assert(r2Esp > 0);
    key(SDLK_RIGHT); ajustes_atualizar(dt, 0); assert(r2Esp <= 0 && r2VSec == triSecFoco && r2VIt == focoItem);
    key(SDLK_ESCAPE); settle();
  }
  valor[AJ_ANIM] = 1;
  triIrSecoes(); settle(); key(SDLK_RIGHT); ajustes_atualizar(1.0f / 60, 0);
  assert(r2Nivel() == 1 && !r2GeoViva() && r2Casc == 1);    // reduced: first frame
  valor[AJ_ANIM] = anim; triIrSecoes(); settle();
}

// The page skeleton of the "Lista" layout (ajustes_tri_pagina.inc); placa() covers the columns.
static void movimento(void) {
  int anim = valor[AJ_ANIM], atmos = valor[AJ_ATMOS], layout = valor[AJ_LAYOUT_AJUSTES];
  valor[AJ_LAYOUT_AJUSTES] = 1; assert(triBladeLayout() && !r2Ativo());
  valor[AJ_ANIM] = 0;
  for (int hz = 30; hz <= 120; hz *= 2) {
    float dt = 1.0f / hz, antes, t;
    int juntos = 0, vazio = 0;
    // Entrar numa seção: um movimento só, em mola, igual em qualquer taxa.
    triIniciar(); triIrSecoes(); pgAtualizar(0);
    assert(pgDest == 0 && pgP == 0);
    triEntrar(AJS_APARENCIA); pgAtualizar(0);
    assert(pgDest == 1 && pgP == 0);   // sem salto no quadro da tecla
    for (int i = 0; i < hz/10; ++i) pgAtualizar(dt);
    antes = pgP; t = PG_W * (hz/10) * dt;
    assert(fabsf(antes - (1.0f - (1.0f + t) * expf(-t))) < .001f);
    pgAtualizar(0);
    assert(pgP == antes);
    // Voltar no meio parte de onde está, com a velocidade que tinha: nada salta.
    triIrSecoes(); pgAtualizar(0);
    assert(pgP == antes);
    for (int i = 0; i < 2 * hz; ++i) {
      float p = pgP;
      pgAtualizar(dt);
      assert(fabsf(pgP - p) < 9.0f * dt && pgP >= 0 && pgP <= 1);
      if (pgP > 0 && pgP < 1 && pgListaA > 0 && pgListaA < 1) juntos++;
    }
    assert(pgP == 0 && pgListaA == 0 && juntos > 0);
    // Seção nova: a lista aparece ENQUANTO o trilho recolhe, e nunca há um quadro vazio.
    juntos = 0;
    triEntrar(AJS_APARENCIA);
    for (int i = 0; i < 2 * hz; ++i) {
      pgAtualizar(dt);
      if (pgP > 0 && pgP < 1 && pgListaA > 0) juntos++;
      if (fmaxf(pgListaA, 1 - pgSuave((pgP - 0.2f) / 0.5f)) < 0.35f) vazio++;
    }
    assert(juntos > 1 && !vazio);
    assert(pgP == 1 && pgListaA == 1 && pgTroca == 1);
    focar(block(AJS_APARENCIA, "Cores e vidro")); triSubEntrar(focoItem); pgSujo = 1; pgAtualizar(dt);
    assert(pgTroca > 0 && pgTroca < 0.5f && pgP == 1);   // só o conteúdo muda
    // A tecla que troca de página monta a lista nova antes do quadro: a que sai
    // continua a ser a de antes.
    assert(pgAnt.sub < 0 && pgAnt.n > 0 && pgV.sub >= 0);
    for (int i = 0; i < 2 * hz; ++i) pgAtualizar(dt);
    // A lista é uma coluna que rola: o foco nunca sai da janela, nem com a tecla presa.
    { float rol = pgRol;
      int andou = 0;
      for (int k = 0; k < pgV.n + 4; ++k) {
        key(SDLK_DOWN);
        for (int i = 0; i < 3; ++i) {
          pgAtualizar(dt);
          assert(pgY[pgV.foco] - pgRol > 56.0f && pgY[pgV.foco] + 64.0f - pgRol < 880.0f);
          if (pgRol != rol) andou++;
          rol = pgRol;
        }
      }
      for (int i = 0; i < 3 * hz; ++i) pgAtualizar(dt);
      assert(pgRol == pgRolAlvo());
      if (pgV.n > 14) assert(andou > 6); }
    // Movimento reduzido: o trilho chega no mesmo quadro.
    valor[AJ_ANIM] = 1; triIrSecoes(); pgAtualizar(dt); assert(pgP == 0);
    for (int i = 0; i < hz; ++i) pgAtualizar(dt);
    assert(pgListaA == 0);
    // o conteúdo funde em 120 ms, sem corte seco.
    triEntrar(AJS_APARENCIA); pgAtualizar(0.02f); assert(pgP == 1 && pgListaA > 0 && pgListaA < 0.5f);
    for (int i = 0; i < hz; ++i) pgAtualizar(dt);
    assert(pgListaA == 1);
    valor[AJ_ANIM] = 0;
    // Uma chave que esconde as linhas de baixo: elas apagam onde estavam, o texto
    // do inspetor funde e a página não troca.
    { int bloco = block(AJS_FONTES, "Servidores pessoais"), antesN;
      triIrSecoes(); triEntrar(AJS_FONTES); focar(bloco); triSubEntrar(bloco); pgSujo = 1;
      for (int i = 0; i < 2 * hz; ++i) pgAtualizar(dt);
      antesN = pgV.n;
      key(SDLK_RETURN); pgSujo = 1; pgAtualizar(dt);
      assert(pgV.n != antesN && (pgLista() || pgInT < 1) && pgTroca == 1);
      if (pgV.n > antesN) { for (int i = 0; i < hz; ++i) pgAtualizar(dt); antesN = pgV.n; key(SDLK_RETURN); pgSujo = 1; pgAtualizar(dt); }
      assert(pgV.n < antesN && pgSaem.n == antesN - pgV.n && pgSaemT < 1);
      for (int i = 0; i < hz; ++i) pgAtualizar(dt);
      assert(pgSaemT == 1); }

    ajMovReiniciar();
    valor[AJ_ATMOS] = 1;
    assert(aj2PilulaOn(AJ_ATMOS, 0) == 0);
    valor[AJ_ATMOS] = 0;
    for (int i = 0; i < hz/10; ++i) ajMovAtualizar(dt);
    antes = aj2PilulaOn(AJ_ATMOS, 1);
    assert(fabsf(antes - (1 - expf(-2.5f))) < .00001f);
    valor[AJ_ATMOS] = 1;
    ajMovAtualizar(dt);
    assert(aj2PilulaOn(AJ_ATMOS, 0) < antes && aj2PilulaOn(AJ_ATMOS, 0) > 0);
    valor[AJ_ANIM] = 1;
    assert(aj2PilulaOn(AJ_ATMOS, 0) == 0);
    valor[AJ_ANIM] = 0;
  }
  triBuscaAuthOp = AJ_ATMOS;   // a folha de autorização: na TV, as ações dos serviços ficam no inspetor
  triModalAvancar(1, .16f, 0);
  assert(triModalTempo == .5f);
  // Nas ilhas da TV a pagina segue inteira atras da folha: quem escurece e o veu (Lv4UN, FA15K).
  assert(triBladeLayout() && ajModalFundoOpacidade(1) == 1.0f);
  valor[AJ_ANIM] = 1;
  assert(ajModalFundoOpacidade(1) == 1.0f);
  valor[AJ_ANIM] = 0;
  triBuscaAuthOp = -1;
  triModalAvancar(0, .045f, 0);
  assert(triModalTempo == .25f);
  triModalAvancar(1, 0, 1);
  assert(triModalTempo == 1);
  ajModalSnap.tipo = AJ_MSNAP_CONF;
  triModalAvancar(0, .09f, 0);
  assert(fabsf(triModalTempo - .5f) < .0001f && ajModalSnap.tipo == AJ_MSNAP_CONF);
  // Durante a saida de 180 ms (modal == 0), a pagina continua inteira: nada pisca no fim.
  assert(ajModalFundoOpacidade(0) == 1.0f);
  valor[AJ_ANIM] = 1;
  assert(ajModalFundoOpacidade(0) == 1.0f);
  valor[AJ_ANIM] = 0;
  triModalAvancar(0, .09f, 0);
  assert(triModalTempo == 0 && ajModalSnap.tipo == AJ_MSNAP_NADA && ajModalFundoOpacidade(0) == 1.0f);
  triModalAvancar(1, 0, 1);
  ajModalSnap.tipo = AJ_MSNAP_SHEET;
  triModalAvancar(0, 0, 1);
  assert(triModalTempo == 0 && ajModalSnap.tipo == AJ_MSNAP_NADA);

  // Interruptor do Palco: acento do tema em on=1 e contraste WCAG >= 3:1 em todos os 12 temas
  // (incluindo Grafite #a6abb2 e Branco #F4F2EE) + acentos medios dinamicos.
  { int temaSalvo = valor[AJ_TEMA];
    float tr[3], kn[3], ic[3], ar, ag, ab;
    static const int temas[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 16, 17, 18, 19, 20, 21 };
    for (size_t i = 0; i < sizeof temas / sizeof temas[0]; i++) {
      valor[AJ_TEMA] = temas[i];
      ajustes_acento(&ar, &ag, &ab);
      float lumRel = triLumRel(ar, ag, ab);
      // on = 0: trilho neutro, botao claro, icone escuro, contraste WCAG >= 3:1.
      triInterruptorCores(0.0f, ar, ag, ab, tr, kn, ic);
      float trL0 = 0.299f * tr[0] + 0.587f * tr[1] + 0.114f * tr[2];
      float knL0 = 0.299f * kn[0] + 0.587f * kn[1] + 0.114f * kn[2];
      float icL0 = 0.299f * ic[0] + 0.587f * ic[1] + 0.114f * ic[2];
      assert(fabsf(tr[0] - 0.27f) < 1e-4f && knL0 > 0.90f && icL0 < 0.35f && knL0 - trL0 > 0.55f);
      assert(corviva_contraste(tr, kn) >= 3.0f && corviva_contraste(kn, ic) >= 3.0f);
      // on = 1: trilho exatamente no acento do tema + contraste WCAG >= 3:1.
      triInterruptorCores(1.0f, ar, ag, ab, tr, kn, ic);
      float knL1 = 0.299f * kn[0] + 0.587f * kn[1] + 0.114f * kn[2];
      float icL1 = 0.299f * ic[0] + 0.587f * ic[1] + 0.114f * ic[2];
      assert(fabsf(tr[0] - ar) < 1e-4f && fabsf(tr[1] - ag) < 1e-4f && fabsf(tr[2] - ab) < 1e-4f);
      assert(corviva_contraste(tr, kn) >= 3.0f && corviva_contraste(kn, ic) >= 3.0f);
      if (lumRel > 0.30f) {
        assert(knL1 < 0.20f && icL1 > 0.80f);
      } else {
        assert(knL1 > 0.95f && icL1 < 0.35f && knL1 - icL1 > 0.60f);
      }
      if (temas[i] == 11 || temas[i] == 0) assert(knL1 < 0.20f && corviva_contraste(tr, kn) >= 3.0f);
    }
    // Fronteira dinamica "Da arte" em torno de L = 0.30 (cinzas medios 0.55..0.72).
    static const float medios[] = { 0.55f, 0.58f, 0.60f, 0.66f, 0.72f };
    for (size_t i = 0; i < sizeof medios / sizeof medios[0]; i++) {
      float m = medios[i];
      triInterruptorCores(1.0f, m, m, m, tr, kn, ic);
      assert(corviva_contraste(tr, kn) >= 3.0f && corviva_contraste(kn, ic) >= 3.0f);
    }
    valor[AJ_TEMA] = temaSalvo;
  }
  valor[AJ_ANIM] = anim; valor[AJ_ATMOS] = atmos; valor[AJ_LAYOUT_AJUSTES] = layout;
  triIniciar();
}

// Diagnóstico: o inspetor acompanha a linha em foco sem tomar o ponteiro da lista,
// e nem um clique fora dos alvos vira OK no botão do painel.
static void diagnosticoPonteiro(void) {
  const PonteiroAlvo *v;
  int n, linha = -1, botoes = 0, i;
  ponteiro_teste_toque(1);
  pgDiagAbrir(); settle();
  key(SDLK_UP); assert(triLinha == PG_D_OBJ); settle();
  assert(pgPnOn && pgPn.tipo == PN_HIST && pgPn.nb == 2 && pgHistFoco < 0);
  ponteiro_quadro(1000);
  ponteiro_alvo(200, 300, 700, 64, pgPontPar, NULL, -60 - PG_D_INI, 0);   // Iniciar diagnóstico, na lista
  pgPnDesenhar(pgInspIlha(), 1, 1);
  ponteiro_desenhar();
  n = ponteiro_teste_lista(&v);
  linha = ponteiro_teste_hit(400, 330);
  assert(linha >= 0 && v[linha].focar == pgPontPar && v[linha].a == -60 - PG_D_INI);
  for (i = 0; i < n; i++) if (v[i].focar == pgPnFocar) botoes++;
  assert(botoes == 2 && n == 3);
  // Do botão do painel o ponteiro volta para a lista.
  pgPnFocar(1, 0); assert(pgHistFoco == 1);
  v[linha].focar(v[linha].a, v[linha].b);
  assert(triLinha == PG_D_INI && pgHistFoco < 0);
  pgDiagFechar(); settle();
  ponteiro_teste_toque(0);
}

// Em árabe os botões do inspetor ficam na mesma ordem: as setas seguem a tela.
static void diagnosticoArabe(void) {
  int idioma = valor[AJ_IDIOMA];
  valor[AJ_IDIOMA] = 1 + IDIOMA_AR;
  assert(triRTL());
  pgDiagAbrir(); settle();
  key(SDLK_UP); key(SDLK_RETURN);
  assert(triLinha == PG_D_OBJ && pgHistFoco == 0);
  key(SDLK_RIGHT); assert(pgHistFoco == 1);
  key(SDLK_RIGHT); assert(pgHistFoco == 1);
  key(SDLK_LEFT); assert(pgHistFoco == 0);
  key(SDLK_LEFT); assert(pgHistFoco < 0 && triUtil == TRI_U_DIAG);   // o painel está à direita da lista
  pgDiagFechar();
  valor[AJ_IDIOMA] = idioma;
}

// Quem recebe o ponteiro em (x, y) da folha: o último alvo da cena que contém o ponto.
static const TfCmd *folhaAlvo(float x, float y) {
  const TfCena *c = tfCena(&ajFolha);
  const TfCmd *m = NULL;
  for (int i = 0; i < c->n; i++) {
    const TfCmd *k = &c->c[i];
    if (k->t == TFC_ALVO && x >= k->r.x && x < k->r.x + k->r.w && y >= k->r.y && y < k->r.y + k->r.h) m = k;
  }
  return m;
}
// As listas da folha: o botão dentro da linha ganha o ponteiro, e o resto é da linha.
static void folhaBotoesDaLinha(void) {
  int setas = 0, linhas = 0;
  frAberta = 7; frFoco = 2; frCol = 1; frMontar();   // Ordem das notas: subir (0) e descer (1)
  ajFolha.id = AF_ORDEM; afMontarOrdem();
  for (int i = 0; i < tfCena(&ajFolha)->n; i++) {
    const TfCmd *k = &tfCena(&ajFolha)->c[i], *m;
    if (k->t != TFC_ALVO) continue;
    if (k->q < 0) { m = folhaAlvo(k->r.x + 80, k->r.y + 36); linhas++; }
    else { m = folhaAlvo(k->r.x + k->r.w * 0.5f, k->r.y + k->r.h * 0.5f); setas++; }
    assert(m == k);
    m->f1(m->p, m->q);
    assert(frFoco == k->p && (k->q < 0 || frCol == k->q));
  }
  assert(linhas > 1 && setas == 2 * (linhas - 1));   // a primeira linha e "Padrão", sem setas
  frAberta = 0; frFoco = frCol = 0;
  // Fileiras fora da Home: "Adicionar à Home" na linha em foco.
  fil_registrar("org.teste_movie_top", "Populares", "Teste", "movie", 10);
  fil_registrar("org.teste_series_new", "Novidades", "Teste", "series", 10);
  for (int i = 0; i < fil_n(); i++) if (fil_estado(i) != FIL_FORA) fil_remover(i);
  filAba = 1; filNaBarra = filPegou = filFoco = 0; filCampo = 1; filMontarLista();
  assert(filListaN == 2);
  afMontarFileiras(); setas = 0;
  for (int i = 0; i < tfCena(&ajFolha)->n; i++) {
    const TfCmd *k = &tfCena(&ajFolha)->c[i];
    if (k->t != TFC_ALVO || k->p < 0 || k->q != 1) continue;
    assert(folhaAlvo(k->r.x + k->r.w * 0.5f, k->r.y + k->r.h * 0.5f) == k);
    k->f1(k->p, k->q); setas++;
    assert(filFoco == k->p && filCampo == 1);
  }
  assert(setas == 1);
  filAba = filFoco = filCampo = 0; filMontarLista();
  afSujo = 1;
}

// Popup (rodada 2): every choice opens from its row, whole on the screen, in the
// default language, German and Russian. Moving only previews; Back keeps the value.
static void popup(void) {
  static const int idiomas[] = { 0, 1 + IDIOMA_DE, 1 + IDIOMA_RU };
  int salvoAv = valor[AJ_AVANCADAS], salvoId = valor[AJ_IDIOMA];
  valor[AJ_AVANCADAS] = 0;
  for (int l = 0; l < 3; l++) {
    int abertas = 0;
    valor[AJ_IDIOMA] = idiomas[l];
    for (int i = 0; i < AJ_N_TELA; i++) {
      int op = TELA[i].op, antes;
      RpForma f;
      GfxRect col[4];
      if (TELA[i].tipo != IT_OPC || !visivel(i) || !ajOpcaoDisponivel(op) || inativa(op) || soLeitura(op)) continue;
      focarOpcao(op);
      if (focoOp != op || !r2PopupServe(op)) continue;
      settle();
      antes = valor[op];
      uxAbrirEditor(op);
      if (!r2PopupAberto()) fprintf(stderr, "nao abriu: %s ed %d\n", rotuloOpcao(op), uxEditor);
      assert(r2PopupAberto()); settle();
      assert(rpOp == op && rpM == 1.0f);
      rpForma(op, &f);
      // The row grows in place: the open block always fits the column, and the
      // list moves up just enough to show it whole.
      r2Colunas(3, col);
      { float vista = col[2].h - R2_LN_INI - 12.0f, y = yDoItem(focoItem) - scrollY - r2EscolhaSobe(vista);
        if (y < -0.5f || y + R2_LN_H + r2EscolhaAltura() > vista + 0.5f) fprintf(stderr, "nao cabe: %s n %d y %.0f h %.0f\n", rotuloOpcao(op), f.n, y, f.h);
        assert(y >= -0.5f && y + R2_LN_H + r2EscolhaAltura() <= vista + 0.5f); }
      assert(f.vis <= f.tot && f.cw > 60.0f);
      // A choice is visual: a drawing for each value, or the live instrument of a measure.
      if (f.tipo == RP_LISTA && !rpEhFonte(op) && op != AJ_ICONE_APP && op != AJ_LOGO_APP && l == 0)
        for (int k = 0; k < f.n; k++) { char b[160]; const char *cru = rpCru(op, rpValor(op, k), b, sizeof b);
          if (!rpEmblema(op, k) && op != AJ_SELOS_PACOTE && op != AJ_IPTV_CONTA) { fprintf(stderr, "sem desenho: %s: %s\n", rotuloOpcao(op), cru); assert(0); } }
      if (f.ins) assert(insOp == op && fabsf(insK.x - insAlvo(op, uxPendente)) < 0.01f);
      if (f.tipo == RP_PASSO) {   // a number: left and right step it, down reaches the default, Back drops it
        const Opcao *o = &OPCOES[op];
        int v0 = uxPendente, lado = v0 + o->passo <= o->max ? 1 : -1;
        float k0 = insK.alvo;
        key(lado > 0 ? SDLK_RIGHT : SDLK_LEFT); assert(uxPendente == limita(op, v0 + lado * o->passo) && valor[op] == antes);
        for (int t = 0; t < 90; t++) r2PopupAtualizar(1.0f / 60, 0);
        if (insTipo(op) != INS_ICONE) assert((insK.alvo - k0) * (float)lado > 0);
        if (uxTemPadrao(op)) { key(SDLK_DOWN); assert(uxRodape == 1); key(SDLK_RETURN); assert(!uxRodape && uxPendente == uxValorPadrao(op) && valor[op] == antes); }
        key(SDLK_ESCAPE); assert(!uxEditor && valor[op] == antes && focoOp == op); settle(); assert(rpOp < 0); abertas++;
        continue;
      }
      for (int k = 0; k < f.n + 2; k++) {
        GfxRect cel;
        key(SDLK_DOWN); assert(r2PopupAberto() && valor[op] == antes);
        for (int t = 0; t < 60; t++) r2PopupAtualizar(1.0f / 60, 0);
        cel = rpCelula(&f, rpIndice(op, uxPendente));   // the focused choice is always inside the window
        assert(cel.y - rpRol > -0.5f && cel.y + cel.h - rpRol < f.vis + 0.5f);
      }
      for (int k = 0; k < f.col; k++) if (f.col > 1) { key(SDLK_RIGHT); assert(r2PopupAberto() && valor[op] == antes); }
      key(SDLK_ESCAPE);
      assert(!uxEditor && valor[op] == antes && focoOp == op); settle();
      assert(rpOp < 0);
      abertas++;
    }
    printf("popup: %d escolhas, idioma %d\n", abertas, idiomas[l]);
    assert(abertas > 60);
  }
  valor[AJ_AVANCADAS] = salvoAv; valor[AJ_IDIOMA] = salvoId;
  // OK applies and closes; Left in a single column closes without changing.
  focarOpcao(AJ_QUALIDADE); settle();
  { int v = valor[AJ_QUALIDADE];
    key(SDLK_RETURN); assert(r2PopupAberto());
    key(v == 0 ? SDLK_DOWN : SDLK_UP); key(SDLK_LEFT); assert(!uxEditor && valor[AJ_QUALIDADE] == v);
    key(SDLK_RETURN); key(v == 0 ? SDLK_DOWN : SDLK_UP); key(SDLK_RETURN);
    assert(!uxEditor && valor[AJ_QUALIDADE] != v);
    valor[AJ_QUALIDADE] = v; }
  // Closing halfway starts from where it is, and never overshoots.
  key(SDLK_RETURN);
  { float ant = 0, m;
    for (int i = 0; i < 5; i++) { r2PopupAtualizar(1.0f / 60, 0); assert(rpM >= ant && rpM <= 1.0f); ant = rpM; }
    key(SDLK_ESCAPE); m = rpM; r2PopupAtualizar(0, 0); assert(fabsf(rpM - m) < 0.001f);
    for (int i = 0; i < 30; i++) { r2PopupAtualizar(1.0f / 60, 0); assert(rpM <= m + 0.001f); }
    assert(rpOp < 0); }
  triIniciar();
}

// Service pages: every option of the menu is on the page, nothing overlaps or leaves
// it, every item is reachable with the arrows, and Left/Back go back to the menus.
static void servicos(void) {
  static const int idiomas[] = { 0, 1 + IDIOMA_DE, 1 + IDIOMA_RU };
  int salvoAv = valor[AJ_AVANCADAS], salvoId = valor[AJ_IDIOMA], salvoJf = valor[AJ_JF_LIGADO], vistas = 0;
  int contas = 0;
  for (int rodada = 0; rodada < 6; rodada++) {
    if (rodada == 2) assert(iptv_conta_adicionar(IPTV_XTREAM) >= 0 && iptv_contas(NULL, 0) == 1);   // the live TV accounts page only exists with an account
    valor[AJ_IDIOMA] = idiomas[rodada / 2]; valor[AJ_AVANCADAS] = rodada & 1 ? 0 : 1; valor[AJ_JF_LIGADO] = rodada & 1;
    for (int m = 0; m < AJ_N_TELA; m++) {
      PsAl al[PS_AL_N];
      unsigned char visto[PS_AL_N] = { 0 };
      float alt, W;
      int n, total = 0, achou = 0;
      if (TELA[m].tipo != IT_ROT || !visivel(m) || !psDoMenu(m)) continue;
      focarSecao(secDoItem[m]); triIlha = TRI_LISTA; triUtil = 0; triSubmenu = -1; triPai = paiDoItem[m]; focar(m); settle();
      assert(psQuer() && !psAtiva());
      key(SDLK_RIGHT); settle();
      if (!psAtiva()) fprintf(stderr, "nao entrou: %s\n", TELA[m].titulo);
      assert(psAtiva() && psL == 1);
      W = psLarg(); n = psMontar(psQuer(), W, al, &alt);
      assert(n > 0 && n < PS_AL_N && psFoco(al, n) >= 0);
      for (int i = 0; i < n; i++) {
        if (al[i].x < 39 || al[i].x + al[i].w > W - 39) fprintf(stderr, "fora: %s item %d\n", TELA[m].titulo, i);
        assert(al[i].x >= 39 && al[i].x + al[i].w <= W - 39 && al[i].w > 60);
        for (int j = 0; j < i; j++)
          if (al[i].x < al[j].x + al[j].w && al[j].x < al[i].x + al[i].w && al[i].y < al[j].y + al[j].h && al[j].y < al[i].y + al[i].h) {
            fprintf(stderr, "sobrepostos: %s %d %d\n", TELA[m].titulo, i, j); assert(0); }
        total += psFocavel(&al[i]);
      }
      for (int i = m + 1; i < AJ_N_TELA && TELA[i].tipo == IT_OPC; i++) {
        int tem = 0;
        if (!visivelSemMais(i)) continue;
        for (int j = 0; j < n; j++) tem |= al[j].op == TELA[i].op;
        if (!tem) fprintf(stderr, "sumiu: %s em %s\n", rotuloOpcao(TELA[i].op), TELA[m].titulo);
        assert(tem);
      }
      { int fila[PS_AL_N], a = 0, b = 0;   // walk the whole graph
        fila[b++] = psFoco(al, n); visto[fila[0]] = 1; achou = 1;
        while (a < b) {
          static const SDL_Keycode S[] = { SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT };
          int de = fila[a++];
          for (int k = 0; k < 4; k++) {
            int f;
            psFocar(&al[de]); triSincronizar(); assert(psFoco(al, n) == de);
            if (triSubmenu != m) fprintf(stderr, "saiu da pagina: %s, item %d\n", TELA[m].titulo, de);
            assert(triSubmenu == m);   // focusing never opens another menu
            if (!psEvento(S[k])) { assert(S[k] == SDLK_LEFT); continue; }
            f = psFoco(al, n); assert(f >= 0);
            if (!visto[f]) { visto[f] = 1; achou++; fila[b++] = f; }
          }
        } }
      if (achou != total) fprintf(stderr, "sem alcance: %s %d de %d\n", TELA[m].titulo, achou, total);
      assert(achou == total);
      for (int i = 0; i < n; i++) if (al[i].op < -1 && al[i].op > CL_LINHA) {   // the answers open, move and close
        psFocar(&al[i]);
        if (al[i].op == PS_PADRAO) {
          char antes[400], depois[400];
          nv_rec_url_copiar(antes, sizeof antes);
          assert(nvbackend_definir_url("https://exemplo.invalid"));
          key(SDLK_RETURN);
          nv_rec_url_copiar(depois, sizeof depois);
          assert(!strcmp(antes, depois) && !psAjuda && psAtiva());
          assert(!strcmp(textoLeitura(AJ_NUVIO_BACKEND_URL), i18n("Padrão do aplicativo")));
          continue;
        }
        key(SDLK_RETURN); assert(psAjuda == al[i].op);
        if (psAjuda == PS_AJ_TRAKT) {
          int ops[3], nops = psCompararAcoes(ops);
          assert(nops == 3 && ops[0] == AJ_TRAKT && ops[1] == AJ_SIMKL && ops[2] == -1);
          // O OK é repassado ao fluxo de autorização do serviço escolhido.
          assert(!psEvento(SDLK_RETURN) && focoOp == AJ_TRAKT && !psLink && !psAjuda);
          psFocar(&al[i]); key(SDLK_RETURN);
          key(SDLK_RIGHT); assert(psCompararFoco == 1);
          assert(!psEvento(SDLK_RETURN) && focoOp == AJ_SIMKL && !psLink && !psAjuda);
          psFocar(&al[i]); key(SDLK_RETURN); key(SDLK_RIGHT);
          key(SDLK_RIGHT); key(SDLK_RETURN);
          assert(!psAjuda && psLink == PS_AJ_TRAKT && psAtiva());
          continue;
        }
        for (int k = 0; k < 8; k++) key(SDLK_DOWN);
        assert(PS_DUVIDAS[psDuv].de == psAjuda);
        if (psAjuda == PS_AJ_SRV) {
          assert(!strcmp(PS_DUVIDAS[psDuv].q, "O que o Nuvio guarda?"));
          key(SDLK_UP); assert(!strcmp(PS_DUVIDAS[psDuv].q, "Aparece como desligado"));
        }
        settle();
        key(SDLK_ESCAPE); assert(!psAjuda && psAtiva());
      }
      if (!strcmp(TELA[m].peca, "perfil")) {
        assert(al[0].op == AJ_PERFIL_ATIVO && al[1].op == AJ_SYNC && al[2].op == AJ_SAIR);
        assert(al[2].y < 200 && al[3].y > 220);
        psFocar(&al[1]); key(SDLK_RIGHT); assert(focoOp == AJ_SAIR);
        key(SDLK_RETURN); assert(perguntaSair() && !sairConfirmar);
        key(SDLK_RETURN); assert(!perguntaSair() && !sair && focoOp == AJ_SAIR);
        key(SDLK_RETURN); key(SDLK_LEFT); assert(perguntaSair() && sairConfirmar);
        key(SDLK_ESCAPE); assert(!perguntaSair() && !sair && focoOp == AJ_SAIR);
      }
      if (!strcmp(TELA[m].peca, "posteres")) {   // Configure on a provider that is not in use switches to it
        static const int P[][2] = { { AJ_POSTER_CHAVE, PP_RPDB }, { AJ_POSTER_MODELO, PP_MODELO }, { AJ_POSTER_INST, PP_SPATIAL } };
        int salvoP = valor[AJ_POSTER_PROV];
        for (int q = 0; q < 3; q++) {
          valor[AJ_POSTER_PROV] = q == 2 ? PP_RPDB : PP_SPATIAL;
          n = psMontar(psQuer(), W, al, &alt);
          for (int i = 0; i < n; i++) if (al[i].op == P[q][0]) { psFocar(&al[i]); break; }
          assert(!psEvento(SDLK_RETURN) && valor[AJ_POSTER_PROV] == P[q][1] && focoOp == P[q][0] && !psLink);
        }
        valor[AJ_POSTER_PROV] = salvoP; focar(psItemDe(AJ_POSTER_PROV)); settle();
      }
      key(SDLK_ESCAPE); settle(); assert(!psAtiva() && focoItem == m);
      contas += !strcmp(TELA[m].peca, "contatv"); vistas++;
    }
  }
  while (iptv_contas(NULL, 0) > 0) { iptv_conta_selecionar(0); assert(iptv_conta_remover(NULL)); }
  assert(contas == 4);
  valor[AJ_AVANCADAS] = salvoAv; valor[AJ_IDIOMA] = salvoId; valor[AJ_JF_LIGADO] = salvoJf;
  printf("servicos: %d paginas\n", vistas); assert(vistas >= 60);
  triIniciar();
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-blades-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(SDL_Init(SDL_INIT_TIMER) == 0);
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  if (getenv("NUVIO_TESTE_SERVICOS")) { servicos(); return 0; }
  movimento();
  placa(); viagem();
  popup();
  servicos();
  paginas();
  gfx_escala_txt_definir(ajustes_escala_texto());
  diagnosticoPonteiro();
  diagnosticoArabe();
  folhaBotoesDaLinha();
  assert(triBladeLayout());
  float s = ajustes_tamanho_ajustes();
  float x0 = triX0() * s, xf = triXFim() * s;
  assert(near(x0, 48.0f) && near(xf, NV_LAYOUT_REAL_W - 48.0f));

  // Factory default: AJ_TAMANHO_AJUSTES=2 (100%) x AJ_ESCALA_TEXTO=2 (100%) -> s = 1.0, G = 1.0
  assert(valor[AJ_TAMANHO_AJUSTES] == 2 && valor[AJ_ESCALA_TEXTO] == 2);
  assert(fabsf(s - 1.0f) < 1e-4f && fabsf(ajEscalaBase() - 1.0f) < 1e-4f);
  verifyDepths(48.0f);

  // Full 3x6 scale matrix (AJ_TAMANHO_AJUSTES 0..2 x AJ_ESCALA_TEXTO 0..5), incl. 100%x100%.
  {
    int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO];
    for (int t = 0; t < 3; t++) {
      for (int e = 0; e < 6; e++) {
        valor[AJ_TAMANHO_AJUSTES] = t; valor[AJ_ESCALA_TEXTO] = e;
        gfx_escala_txt_definir(ajustes_escala_texto());
        verifyDepths(48.0f);
      }
    }
    // Fixed external rail geometry across Padrão & Moderna homes (100%x100%).
    int antesHome = valor[AJ_HOME_LAYOUT], antesRail = valor[AJ_RAIL], antesMod = valor[AJ_RAIL_MODERNA], antesTopo = valor[AJ_MENU_TOPO];
    valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2;
    gfx_escala_txt_definir(ajustes_escala_texto());
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_PADRAO; valor[AJ_MENU_TOPO] = 0; valor[AJ_RAIL] = 1; valor[AJ_RAIL_MODERNA] = 1;
    assert(ajustes_rail_largura_fixa() > 0.0f);
    verifyDepths(fmaxf(48.0f, ajustes_conteudo_x()));
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_MODERNA; valor[AJ_MENU_TOPO] = 0; valor[AJ_RAIL_MODERNA] = 0;
    assert(ajustes_rail_largura_fixa() > 0.0f);
    verifyDepths(fmaxf(48.0f, ajustes_conteudo_x()));
    valor[AJ_HOME_LAYOUT] = antesHome; valor[AJ_RAIL] = antesRail; valor[AJ_RAIL_MODERNA] = antesMod; valor[AJ_MENU_TOPO] = antesTopo;
    valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE;
    gfx_escala_txt_definir(ajustes_escala_texto());
  }

  // Section (depth 1): every block is a drill row, even the two-option ones.
  triEntrar(AJS_APARENCIA); settle();
  assert(triProfundidade() == 1 && triIlha == TRI_LISTA);
  int cores = block(AJS_APARENCIA, "Cores e vidro"), fileiras = block(AJS_HOME, "Fileiras");
  assert(cores >= 0 && fileiras >= 0 && triTopico(cores) && triTopico(fileiras));

  // Open: Right on the block opens its functions (depth 2).
  focar(cores); key(SDLK_RIGHT); settle();
  assert(triSubmenu == cores && triProfundidade() == 2);

  // Depth 3: OK on the accent opens the palette blade. Moving inside it only
  // previews; Back cancels and lands on the opener row.
  focarOpcao(AJ_TEMA);
  int tema = valor[AJ_TEMA];
  key(SDLK_RETURN); settle();
  assert(uxEditor == 1 && uxOp == AJ_TEMA && triProfundidade() == 3);
  key(SDLK_RIGHT); settle();
  assert(valor[AJ_TEMA] == tema && uxPendente != tema);
  key(SDLK_ESCAPE); settle();
  assert(!uxEditor && triProfundidade() == 2 && focoOp == AJ_TEMA && valor[AJ_TEMA] == tema);

  // Back closes the topic: depth 1, focus on the block row that opened it.
  key(SDLK_ESCAPE); settle();
  assert(triSubmenu < 0 && focoItem == cores && triProfundidade() == 1);
  // Back again: the index, on the same section.
  key(SDLK_ESCAPE); settle();
  assert(triProfundidade() == 0 && triIlha == TRI_SECOES && triSecFoco == AJS_APARENCIA);

  // Measuring this two-value choice while editor state is active must not
  // recurse through list geometry, whether this host fits it inline or not.
  focarOpcao(AJ_TELA_ABERTURA);
  assert(nValores(AJ_TELA_ABERTURA) == 2);
  {
    int depth = triProfundidade() + !ajEmLinha(AJ_TELA_ABERTURA);
    uxAbrirEditor(AJ_TELA_ABERTURA);
    assert(uxEditor == 1 && uxOp == AJ_TELA_ABERTURA);
    assert(triProfundidade() == depth);
  }
  uxCancelar();
  triIrSecoes(); settle();

  // Values change only on OK: Right on a switch does nothing, OK flips it.
  triEntrar(AJS_REPRODUCAO);
  int durante = block(AJS_REPRODUCAO, "Painel e informações");
  assert(durante >= 0);
  focar(durante); key(SDLK_RIGHT); assert(triSubmenu == durante);
  int sw = -1;
  for (int i = durante + 1; i < secFim(secAtual) && TELA[i].tipo == IT_OPC; i++)
    if (focavel(i) && ajTipo(TELA[i].op) == AJL_TOG && !inativa(TELA[i].op) && !soLeitura(TELA[i].op)) { sw = i; break; }
  assert(sw >= 0);
  focar(sw);
  int op = focoOp, v = valor[op];
  key(SDLK_RIGHT); assert(valor[op] == v && !uxEditor);
  key(SDLK_RETURN); assert(valor[op] != v);
  key(SDLK_RETURN); assert(valor[op] == v);

  // On TV a utility route (Presets) is a sheet over the root: the stack stays at depth 0.
  triUtilAbrir(TRI_U_PRESETS); settle();
  assert(triProfundidade() == 0);
  printf("PASS: Palco blades: depth, drill rows, Back restores focus, OK-only values, physical scale matrix + rail geometry\n");
  return 0;
}
