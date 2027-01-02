// Search result rows drag-scroll only in Mobile mode; TV keeps drag-as-arrows.
// Samsung: IME=0, voice=1, phone=0 must still have a D-pad route to the mic.
#include <assert.h>
#define st_ime_disponivel teste_ime
#define st_voz_disponivel teste_voz
#define st_voz_iniciar teste_iniciar_voz
#define st_teclado_modo teste_modo_teclado
#define st_abre_sozinho teste_abre_sozinho
#define st_ime_abrir teste_abrir_ime
#define celb_disponivel teste_cel
#define celb_abrir teste_abrir_cel
#define companion_disponivel teste_sem_companion
#define companion_conectado_n teste_sem_companion
#define companion_dispositivos teste_sem_dispositivos
#define celb_digitar_disponivel teste_cel /* 85ac74587: busca asks this; == celb_disponivel off desktop */
#define desc_buscar limite_buscar
#define desc_busca_n_alvos limite_alvos
#define desc_busca_alvo_n limite_n
#define desc_busca_alvo_item limite_item
#define desc_busca_alvo_titulo limite_titulo
#define desc_busca_alvo_addon limite_addon
#define desc_busca_alvo_nuvio limite_nuvio
#define desc_busca_n_fontes limite_fontes
#define desc_busca_chegou limite_chegou
#define spotpessoa_pedir limite_pessoa_pedir
#define spotpessoa_geracao limite_pessoa_geracao
#define spotpessoa_n limite_pessoa_n
#define st_estado teste_estado
#define celb_aberto teste_celb_aberto
#define spot_aberto teste_spot_aberto
#include "../src/busca.c"
#undef st_ime_disponivel
#undef st_voz_disponivel
#undef st_voz_iniciar
#undef st_teclado_modo
#undef st_abre_sozinho
#undef st_ime_abrir
#undef celb_disponivel
#undef celb_abrir
#undef companion_disponivel
#undef companion_conectado_n
#undef companion_dispositivos
#undef celb_digitar_disponivel
#undef desc_buscar
#undef desc_busca_n_alvos
#undef desc_busca_alvo_n
#undef desc_busca_alvo_item
#undef desc_busca_alvo_titulo
#undef desc_busca_alvo_addon
#undef desc_busca_alvo_nuvio
#undef desc_busca_n_fontes
#undef desc_busca_chegou
#undef spotpessoa_pedir
#undef spotpessoa_geracao
#undef spotpessoa_n
#undef st_estado
#undef celb_aberto
#undef spot_aberto

static int estadoEntrada, celAberto, spotAberto;
int teste_estado(void) { return estadoEntrada; }
int teste_celb_aberto(void) { return celAberto; }
int teste_spot_aberto(void) { return spotAberto; }

static int limiteAtivo;
static CatItem limiteRemotos[DESC_BUSCA_POR_ALVO];
void limite_buscar(const char *t) { (void)t; }
int limite_alvos(void) { return limiteAtivo; }
int limite_n(int a, const char *t) { return limiteAtivo && a == 0 && !strcmp(t, "bigg") ? DESC_BUSCA_POR_ALVO : 0; }
int limite_item(int a, int i, CatItem *d) {
  if (a || i < 0 || i >= DESC_BUSCA_POR_ALVO) return 0;
  *d = limiteRemotos[i]; return 1;
}
const char *limite_titulo(int a) { (void)a; return "Series"; }
const char *limite_addon(int a) { (void)a; return "Fixture"; }
int limite_nuvio(int a) { (void)a; return 0; }
int limite_fontes(void) { return 1; }
int limite_chegou(const char *t) { return limiteAtivo && !strcmp(t, "bigg"); }
void limite_pessoa_pedir(const char *t, unsigned a) { (void)t; (void)a; }
unsigned limite_pessoa_geracao(void) { return 0; }
int limite_pessoa_n(const char *t) { (void)t; return 0; }

static void resultadosAte24(void) {
  memset(limiteRemotos, 0, sizeof limiteRemotos);
  for (int i = 0; i < DESC_BUSCA_POR_ALVO; i++) {
    snprintf(limiteRemotos[i].imdb, sizeof limiteRemotos[i].imdb, "tmdb:%d", 7000+i);
    snprintf(limiteRemotos[i].titulo, sizeof limiteRemotos[i].titulo, "Bigg %d", i);
    strcpy(limiteRemotos[i].tipo, "series");
  }
  strcpy(limiteRemotos[13].imdb, "tmdb:11436");
  strcpy(limiteRemotos[13].titulo, "Bigg Boss");
  strcpy(limiteRemotos[13].meta, "2006");
  limiteAtivo = 1;
  for (int mobile = 0; mobile <= 1; mobile++) {
    // Search appends into an initialized catalogue, as the browsing screen
    // does. Its existing append contract rejects an entirely empty catalogue.
    CatItem base = {0};
    strcpy(base.imdb, "tt0000555"); strcpy(base.titulo, "Unrelated");
    strcpy(base.tipo, "movie");
    cat_definir_tudo(&base, 1, NULL, 0); cat_quadro();
    layout_modo_definir(mobile);
    strcpy(consulta, "bigg"); consultaFiltrada[0] = 0;
    painel = 0; nVelho = 0;
    refiltrar();
    // The first item becomes its own Best result; all other 23 stay navigable.
    assert(nFil == 2 && fil[0].melhor && fil[0].n == 1 && fil[1].n == 23);
    assert(focoRes.nColunas[1] == 23);
    assert(!strcmp(cat_item(fil[1].itens[12])->imdb, "tmdb:11436"));
    painel = 1; focoRes.fileira = 1; focoRes.coluna = 0;
    SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RIGHT;
    for (int i = 0; i < 30; i++) busca_evento(&e);
    assert(focoRes.coluna == 22);
    assert(!strcmp(cat_item(fil[1].itens[22])->imdb, "tmdb:7023"));
    e.key.keysym.sym = SDLK_RETURN; busca_evento(&e);
    e.type = SDL_KEYUP; busca_evento(&e); e.type = SDL_KEYDOWN;
    assert(pedido == fil[1].itens[22]);
    assert(!strcmp(cat_item(pedido)->imdb, "tmdb:7023"));
    pedido = -1;
    focoRes.coluna = 12;
    e.key.keysym.sym = SDLK_RETURN; busca_evento(&e);
    e.type = SDL_KEYUP; busca_evento(&e); e.type = SDL_KEYDOWN;
    assert(pedido == fil[1].itens[12]);
    assert(!strcmp(cat_item(pedido)->imdb, "tmdb:11436"));
    pedido = -1;
    // Rebuild the same term while focused: selection follows its catalogue identity.
    refiltrar();
    assert(focoRes.fileira == 1 && focoRes.coluna == 12);
  }
  limiteAtivo = 0;
  puts("PASS: Busca retains and opens 14th/24th results in TV and Mobile");
}

static int temIme, temVoz, temCel, vozIniciada;
static int modoTeclado, abreSozinho, imeIniciado;
int teste_modo_teclado(void) { return modoTeclado; }
int teste_abre_sozinho(void) { return abreSozinho; }
int teste_abrir_ime(int dono, const char *texto, int max) {
  assert(texto && max == BU_MAX_CONSULTA - 1);
  imeIniciado = dono; return 1;
}
int teste_ime(void) { return temIme; }
int teste_voz(void) { return temVoz; }
int teste_cel(void) { return temCel; }
int teste_iniciar_voz(int dono) { vozIniciada = dono; return 1; }
int teste_sem_companion(void) { return 0; }
int teste_sem_dispositivos(CompDispositivo *out, int max) {
  (void)out;
  (void)max;
  return 0;
}
static int celIniciado;
int teste_abrir_cel(int dono, const char *titulo) {
  assert(titulo && *titulo);
  celIniciado = dono;
  return 1;
}

// SDL focus and actions that the Android TV accessibility nodes must mirror.
enum { CAMPO = 1, FALAR, CELULAR };

static void teclaBarra(SDL_Keycode tecla, int esperado) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = tecla;
  busca_evento(&e);
  e.type = SDL_KEYUP;
  busca_evento(&e);
  assert(busca_foco_campo() == esperado);
}

static void ativarBarra(int alvo) {
  imeIniciado = vozIniciada = celIniciado = 0;
  teclaBarra(SDLK_RETURN, alvo);
  assert(imeIniciado == (alvo == CAMPO ? ST_BUSCA : 0));
  assert(vozIniciada == (alvo == FALAR ? ST_BUSCA : 0));
  assert(celIniciado == (alvo == CELULAR ? CELB_BUSCA : 0));
}

static void barraAcessivelTV(void) {
  layout_modo_definir(0);
  temIme = abreSozinho = 1;
  modoTeclado = 2;
  for (temVoz = 0; temVoz <= 1; temVoz++) {
    for (temCel = 0; temCel <= 1; temCel++) {
      busca_iniciar();
      assert(busca_foco_campo() == CAMPO);
      ativarBarra(CAMPO);
      if (temVoz) {
        teclaBarra(SDLK_RIGHT, FALAR);
        ativarBarra(FALAR);
      }
      if (temCel) {
        teclaBarra(SDLK_RIGHT, CELULAR);
        ativarBarra(CELULAR);
      }
      teclaBarra(SDLK_RIGHT, temCel ? CELULAR : temVoz ? FALAR : CAMPO);
      if (temCel) teclaBarra(SDLK_LEFT, temVoz ? FALAR : CAMPO);
      if (temVoz) teclaBarra(SDLK_LEFT, CAMPO);
      busca_encerrar();
    }
  }
  temIme = abreSozinho = modoTeclado = temVoz = temCel = 0;
  puts("PASS: TV Search focus and OK with and without voice and phone");
}

static void acoesAcessiveisTV(void) {
  layout_modo_definir(0);
  temIme = abreSozinho = temVoz = temCel = 1;
  modoTeclado = 2;
  busca_iniciar();
  for (int alvo = CAMPO; alvo <= CELULAR; alvo++) {
    imeIniciado = vozIniciada = celIniciado = 0;
    assert(busca_acao_acessivel(alvo, 0));
    assert(busca_foco_campo() == alvo);
    assert(!imeIniciado && !vozIniciada && !celIniciado);
    campoFoco = alvo == CAMPO ? CELULAR : CAMPO;
    assert(busca_acao_acessivel(alvo, 1));
    assert(busca_foco_campo() == alvo);
    assert(imeIniciado == (alvo == CAMPO ? ST_BUSCA : 0));
    assert(vozIniciada == (alvo == FALAR ? ST_BUSCA : 0));
    assert(celIniciado == (alvo == CELULAR ? CELB_BUSCA : 0));
  }
  teclaBarra(SDLK_LEFT, FALAR);
  teclaBarra(SDLK_LEFT, CAMPO);
  imeIniciado = vozIniciada = celIniciado = 0;
  temVoz = 0;
  assert(!busca_acao_acessivel(BUSCA_FALAR, 1));
  assert(!busca_acao_acessivel(99, 1));
  assert(busca_foco_campo() == CAMPO);
  assert(busca_acao_acessivel(BUSCA_CELULAR, 0));
  temCel = 0;
  assert(!busca_acao_acessivel(BUSCA_CELULAR, 1));
  painel = 1;
  assert(!busca_acao_acessivel(BUSCA_CAMPO, 1));
  assert(painel == 1);
  painel = 0;
  layout_modo_definir(1);
  assert(!busca_acao_acessivel(BUSCA_CAMPO, 1));
  layout_modo_definir(0);
  modoTeclado = 1;
  assert(!busca_acao_acessivel(BUSCA_CAMPO, 1));
  assert(!imeIniciado && !vozIniciada && !celIniciado);
  busca_encerrar();
  temIme = abreSozinho = modoTeclado = 0;
  puts("PASS: accessible Search focus, activation and stale targets");
}

static void botoesAcessiveisTV(void) {
  BuscaBotao botoes[3];
  const char *rtl = "بحث 2026";
  const float escalas[] = { 0.8f, 1.0f, 1.5f };
  layout_modo_definir(0);
  temIme = abreSozinho = 1;
  modoTeclado = 2;
  busca_iniciar();
  campoDefinir(rtl, 0);
  for (int e = 0; e < 3; e++) {
    float s = escalas[e];
    gfx_escala_txt_definir(s);
    for (temVoz = 0; temVoz <= 1; temVoz++) {
      for (temCel = 0; temCel <= 1; temCel++) {
        campoFoco = temCel ? CELULAR : temVoz ? FALAR : CAMPO;
        int n = busca_botoes_acessiveis(botoes);
        assert(gfx_escala() == 1.0f);
        assert(n == 1 + temVoz + temCel);
        assert(botoes[0].alvo == BUSCA_CAMPO);
        assert(!strcmp(botoes[0].valor, rtl));
        assert(!strcmp(botoes[0].rotulo, i18n("Buscar")));
        if (temVoz) {
          assert(botoes[1].alvo == BUSCA_FALAR);
          assert(!strcmp(botoes[1].rotulo, i18n("Falar")));
        }
        if (temCel) {
          assert(botoes[n - 1].alvo == BUSCA_CELULAR);
          assert(!strcmp(botoes[n - 1].rotulo, i18n("Digitar pelo celular")));
        }
        // Discos de 80 com vao de 12, ancorados a direita mesmo em RTL.
        GfxRect campo = botoes[0].limites;
        assert(campo.w > 0 && campo.x >= 0 && campo.y >= 0);
        assert(fabsf(campo.h - 104 * s) < 0.01f);
        assert(fabsf(campo.x + campo.w - (1920 - 96 - ((n - 1) * 92 + (n > 1 ? 10 : 0)) * s)) < 0.01f);
        for (int i = 0; i < n; i++) {
          assert(botoes[i].focado == (i == n - 1));
          if (!i) continue;
          GfxRect r = botoes[i].limites;
          assert(!botoes[i].valor);
          assert(fabsf(r.x - (1920 - 96 - (n - i) * 92 * s)) < 0.01f);
          assert(fabsf(r.y - campo.y - 12 * s) < 0.01f);
          assert(r.w == r.h && fabsf(r.w - 80 * s) < 0.01f);
        }
      }
    }
  }
  gfx_escala_txt_definir(1.0f);
  temVoz = temCel = 0;
  painel = 1;
  assert(!busca_botoes_acessiveis(botoes));
  painel = 0;
  layout_modo_definir(1);
  assert(!busca_botoes_acessiveis(botoes));
  layout_modo_definir(0);
  modoTeclado = 1;
  assert(!busca_botoes_acessiveis(botoes));
  busca_encerrar();
  temIme = abreSozinho = modoTeclado = 0;
  puts("PASS: TV Search button semantics and RTL bounds at three text scales");
}

// O leitor de tela nao pode anunciar nem acionar a barra coberta por outra
// camada: teclado ou voz do sistema, folha do celular, Spotlight, saindo.
static void bloqueiosAcessiveisTV(void) {
  BuscaBotao botoes[3];
  int *camadas[] = { &estadoEntrada, &celAberto, &spotAberto, &sair };
  layout_modo_definir(0);
  temIme = abreSozinho = temVoz = temCel = 1;
  modoTeclado = 2;
  busca_iniciar();
  for (int i = 0; i < 4; i++) {
    assert(busca_botoes_acessiveis(botoes) == 3);
    *camadas[i] = 1;
    imeIniciado = vozIniciada = celIniciado = 0;
    assert(!busca_botoes_acessiveis(botoes));
    assert(!busca_acao_acessivel(BUSCA_CAMPO, 1));
    assert(!imeIniciado && !vozIniciada && !celIniciado);
    *camadas[i] = 0;
  }
  busca_encerrar();
  temIme = abreSozinho = modoTeclado = temVoz = temCel = 0;
  puts("PASS: accessible Search bar is hidden while another layer owns input");
}

static void arrasto(int mobile) {
  PonteiroRolagem e = { PONT_ROL_INICIO, 0, 0.0f, 0.0f, 0.0f, 0.0f };
  layout_modo_definir(mobile);
  nFil = 1; fil[0].n = 20; fil[0].pessoas = 0; fil[0].melhor = 0;
  scrollX[0] = 0.0f; toqueLivreX[0] = 0; toqueFileira = -1;
  e.x = BU_RES_X + 10.0f; e.y = BU_RES_Y + 10.0f;
  int captura = toqueBuscaRolar(&e);
  e.fase = PONT_ROL_MOVER; e.delta = -200.0f;
  toqueBuscaRolar(&e);
  if (mobile) assert(captura == 1 && scrollX[0] == 200.0f && toqueLivreX[0]);
  else assert(captura == 0 && scrollX[0] == 0.0f && !toqueLivreX[0]);
}

static void portraitGrid(void) {
  layout_tela_definir(466 * 3, 678 * 3);
  layout_modo_definir(1);
  buInterfaceAtualizar();
  consulta[0] = 0; nConsulta = 0; redePend = 0;
  nFil = 2; sugestao = 0; painel = 1; retFiltro = retTec = 0;
  for (int r = 0; r < 2; r++) {
    fil[r].n = r ? 8 : 4; fil[r].melhor = fil[r].pessoas = 0;
    for (int c = 0; c < fil[r].n; c++) fil[r].itens[c] = 0;
  }
  int cols[] = {4, 8}; focus_iniciar(&focoRes, 2, cols);
  scrollY = scrollAlvo = velY = 0; toqueBuscaLimpar();
  SDL_Event e = {0}; e.type = SDL_KEYDOWN;
  e.key.keysym.sym = SDLK_DOWN; busca_evento(&e);
  assert(focoRes.fileira == 0 && focoRes.coluna == 3);
  e.key.keysym.sym = SDLK_RIGHT; busca_evento(&e);
  assert(focoRes.fileira == 1 && focoRes.coluna == 0); // crosses provider boundary
  e.key.keysym.sym = SDLK_DOWN; busca_evento(&e);
  assert(focoRes.fileira == 1 && focoRes.coluna == 3);
  busca_evento(&e);
  assert(focoRes.fileira == 1 && focoRes.coluna == 6);
  for (int i = 0; i < 120; i++) busca_atualizar(.016f, SDL_GetTicks());
  float y = retAreaTopo() + retPt(35) + 3 * retPasso() - scrollY;
  assert(scrollY > 0 && y >= retAreaTopo() - 1 && y + retPasso() <= retAreaBase() + 1);
  e.key.keysym.sym = SDLK_RETURN; busca_evento(&e);
  e.type = SDL_KEYUP; busca_evento(&e);
  assert(pedido == fil[1].itens[6]); pedido = -1;
  fil[1].pessoas = 1; // filter must remove focused person before opening
  focoRes.fileira = 1; focoRes.coluna = 5;
  retChip(1, 0);
  assert(focoRes.fileira == 0 && focoRes.coluna == 0);
  puts("PASS: portrait Search grid navigation, focus scrolling and filters");
}

int main(void) {
  layout_tela_definir(1920, 1080);
  arrasto(0);
  arrasto(1);
  layout_modo_definir(0);
  toqueBuscaLimpar();
  barraAcessivelTV();
  botoesAcessiveisTV();
  bloqueiosAcessiveisTV();
  acoesAcessiveisTV();
  SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN;
  for (int modo = 0; modo < 4; modo++) {
    temIme = modo == 1; temVoz = modo == 0; temCel = modo == 2;
    painel = campoFoco = 0;
    focus_iniciar(&focoKb, 1, KB_COLUNAS);
    e.key.keysym.sym = SDLK_UP; busca_evento(&e);
    assert(campoFoco == (temIme ? 1 : temVoz ? 2 : temCel ? 3 : 0));
    if (temVoz) {
      e.key.keysym.sym = SDLK_RETURN; busca_evento(&e);
      assert(vozIniciada == ST_BUSCA);
    }
  }
  // TV/web: only "Do sistema" opens automatically; Android/Mobile keep
  // automatic IME entry, except Android's explicit "Do app" mode.
  for (int mobile = 0; mobile <= 1; mobile++) {
    layout_modo_definir(mobile);
    for (abreSozinho = 0; abreSozinho <= 1; abreSozinho++) {
      for (temIme = 0; temIme <= 1; temIme++) {
        for (modoTeclado = 0; modoTeclado <= 2; modoTeclado++) {
          imeIniciado = 0;
          busca_iniciar();
          int abre = temIme && modoTeclado != 1 &&
                     (abreSozinho || mobile || modoTeclado == 2);
          assert(imeIniciado == (abre ? ST_BUSCA : 0));
          assert(busca_foco_campo() == ((abre || (mobile && temIme && modoTeclado != 1)) ? 1 : 0));
          busca_encerrar();
        }
      }
    }
  }
  puts("PASS: Busca drag, mic navigation and automatic system keyboard modes");
  resultadosAte24();
  portraitGrid();
  return 0;
}
