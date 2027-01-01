// Navegacao real da folha (faixas_evento, hub e corpos da ilha), com a
// fronteira do player de faixas_audioext_tv.c. Nenhuma rede ou perfil real.
#define NV_TESTE_TRADUCAO_UI 1
#define main teste_audioext
#include "faixas_audioext_tv.c"
#undef main
#include <assert.h>

static int disponibilidade, geral, falas, falharGravacao, traducoes, paradas, lista, intervalo;
static uint64_t sessao = 1, identidade = 1;
static unsigned long long conta = 7;
static unsigned origem = 1;
unsigned legenda_geracao(void) { return origem; }
static const char *(*resumir)(void);
static void (*abrirTrad)(void);

void legendasui_abrir_segunda(void) { lista = 2; }
void legendasui_abrir_todas(void) { lista = 1; }
void legendasui_abrir_todas_base(void) { lista = 1; }
static void (*agendarTrad)(void);
static void (*cancelarTrad)(void);
void legendasui_definir_traducao(const char *(*s)(void), void (*a)(void), void (*g)(void), void (*x)(void)) { resumir = s; abrirTrad = a; agendarTrad = g; cancelarTrad = x; }
// As bases da traducao so existem na bancada quando o teste as liga.
static int basesOferecidas;
int legendasui_base_traducao_oferecida(void) { return basesOferecidas; }
uint64_t legenda2_sessao(void) { return sessao; }
uint64_t perfis_identidade_geracao(void) { return identidade; }
static IaLegTradStats progresso;
void ialegtrad_stats(IaLegTradStats *s) {
  assert(disponibilidade == IALEGTRAD_ATIVA);
  *s = progresso;
}
int ialegtrad_disponibilidade(void) { return disponibilidade; }
int ialegenda_consentimento(void) { return falas; }
int ialegenda_traducao_espera_s(void) { return intervalo; }
int farolconsent_llm_ativo(void) { return geral; }
unsigned long long farolconsent_identidade(int *via, unsigned long long *g) { (void)via; (void)g; return conta; }
int ialegtrad_permitir(int permitir) {
  if (!permitir) {
    falas = 0; paradas++;
    if (disponibilidade == IALEGTRAD_ATIVA || disponibilidade == IALEGTRAD_FALHA || disponibilidade == IALEGTRAD_COTA)
      disponibilidade = IALEGTRAD_DISPONIVEL;
    return 1;
  }
  assert(geral && !intervalo && (disponibilidade == IALEGTRAD_DISPONIVEL ||
         disponibilidade == IALEGTRAD_FALHA || disponibilidade == IALEGTRAD_COTA));
  falas = 1; traducoes++; disponibilidade = IALEGTRAD_ATIVA;
  return 1;
}
int farolconsent_definir(int estado) {
  if (falharGravacao) return 0;
  geral = estado == FAROL_CONSENT_SIM;
  if (!geral) ialegtrad_permitir(0);
  return 1;
}

static void entrar(void) {
  faixas_abrir_em(1);
  assert(abrirTrad && resumir && resumir());
#ifdef NV_TOUCH_UI
  assert(!hub.pag);
  abrirTrad();  // callback da linha exercitada por tests/legendasui.c
#else
  assert(hub.pag == HB_LEGENDAS && hub.foco == HI_LEG);
  for (int n = 0; n < HB_MAX && hub.foco != HI_TRAD; n++) tecla(SDLK_DOWN);
  assert(hub.foco == HI_TRAD);
  tecla(SDLK_RETURN);
#endif
  assert(trPagina && !tr.foco);
}
static void botao(int i) {
  quadro();
  assert(pedido.cabFontes && pedido.h <= NV_TELA_H - 120 && nAlvos == trTela().n);
  assert(i >= 0 && i < nAlvos && alvos[i].h >= 64);
  assert(alvos[i].y + alvos[i].h <= CORPO_Y + pedido.h);
  pressionar(alvos[i].y + alvos[i].h * .5f);
}
static void acao(void) { tecla(SDLK_DOWN); tecla(SDLK_RETURN); }

#ifndef NV_TOUCH_UI
static void conferirHub(void) {
  quadro();
  assert(pedido.h + 2.0f * MODAL21_FOLHA_TOPO + 64.0f <= NV_TELA_H + .01f);
  int visto = 0;
  for (int i = 0; i < nAlvos; i++) {
    assert(alvos[i].y >= CORPO_Y && alvos[i].y + alvos[i].h <= CORPO_Y + pedido.h + .01f);
    if (alvos[i].a == hub.foco) {
      assert(alvos[i].h >= 63.99f);
      visto++;
    }
  }
  assert(visto == 1);
}
static void conferirAmpliacao(void) {
  disponibilidade = IALEGTRAD_DISPONIVEL;
  for (int i = 0; i < 4; i++) {
    // Ao abrir ja ampliado o player usa a lista compacta. A folha
    // existente, porem, continua aberta ao trocar a escala.
    escala = 1;
    faixas_abrir_em(1);
    assert(hub.pag == HB_LEGENDAS);
    escala = (float[]){1, 1.25f, 1.5f, 2}[i];
    anim_politica_reduzida = 1;
    conferirHub();
    int traducao = 0;
    for (int passo = 0; passo < HB_MAX && hub.foco != HI_IRAUDIO; passo++) {
      tecla(SDLK_DOWN); conferirHub();
      if (hub.foco == HI_TRAD) traducao++;
    }
    assert(hub.foco == HI_IRAUDIO && traducao == 1);
    if (escala == 2) assert(hub.rol > 0);
    for (int passo = 0; passo < HB_MAX && hub.foco != HI_LEG; passo++) {
      tecla(SDLK_UP); conferirHub();
    }
    assert(hub.foco == HI_LEG && !hub.rol);
    anim_politica_reduzida = 0;
  }
  escala = 1;
}
#endif

int main(void) {
  osdNovoTeste = 1;
#ifndef NV_TOUCH_UI
  conferirAmpliacao();
#else
  mockMobile = 1;
#endif
  disponibilidade = IALEGTRAD_BLOQUEADA;
  faixas_abrir_em(1);
  assert(!resumir());
  abrirTrad(); assert(!trPagina && !geral && !falas);
  if (hub.pag) {
    HubCel c[HB_MAX]; float h, y; int n = hubMontar(c, &h, &y);
    for (int i = 0; i < n; i++) assert(c[i].id != HI_TRAD);
  }
  disponibilidade = IALEGTRAD_SEM_FAIXA;
  tr.seq = INT_MAX;
  entrar(); assert(trPagina == TR_ORIGINAL && tr.seq == 1);
  // O toque da folha anterior pode chegar depois da troca de geração.
  trAtivarPt(0, INT_MAX);
  assert(trPagina == TR_ORIGINAL && !lista && !traducoes);
  acao(); assert(!trPagina && lista == 1 && !traducoes);
  disponibilidade = IALEGTRAD_OCUPADA;
  entrar(); assert(trPagina == TR_OCUPADA);
  botao(1); assert(!trPagina && lista == 2 && !traducoes && !paradas);

  // Escolha da faixa-base (#1538): agendada na lista, a traducao espera as
  // falas existirem — nada de pagina "escolha em ingles" nem de geracao
  // fechando a folha antes da hora.
  assert(agendarTrad && cancelarTrad);
  geral = 1; falas = 1; intervalo = 0;
  disponibilidade = IALEGTRAD_SEM_FAIXA;
  agendarTrad();
  { int antes = traducoes;
    trBasePendenteQuadro();                 // embutida em extracao / addon baixando
    assert(traducoes == antes && !trPagina);
    trBasePendenteQuadro();
    assert(traducoes == antes && !trPagina);
    disponibilidade = IALEGTRAD_DISPONIVEL; // as falas chegaram
    trBasePendenteQuadro();
    // Consentimento nunca nasce fora da tela: o fluxo e o da folha — sessao
    // ja autorizada traduz de verdade, senao abriria a pagina de permissao.
    assert(disponibilidade == IALEGTRAD_ATIVA && traducoes == antes + 1);
    assert(!trBasePendenteVivo()); }
  // Falas chegam sem consentimento de falas: a folha abre na permissao
  // (TR_FALAS) e nada traduz — o P1 antigo concederia por fora.
  disponibilidade = IALEGTRAD_SEM_FAIXA;
  falas = 0; trPagina = 0;
  agendarTrad();
  { int antes = traducoes;
    disponibilidade = IALEGTRAD_DISPONIVEL;
    trBasePendenteQuadro();
    assert(traducoes == antes && trPagina == TR_FALAS && !trBasePendenteVivo());
    trPagina = 0; falas = 1; disponibilidade = IALEGTRAD_SEM_FAIXA; }
  // Uma falha da base consome o pedido sem traduzir: abre a pagina de falha.
  agendarTrad();
  { int antes = traducoes;
    trPagina = 0;
    disponibilidade = IALEGTRAD_FALHA;
    trBasePendenteQuadro();
    assert(traducoes == antes && !trBasePendenteVivo() && trPagina == TR_FALHA);
    trPagina = 0; }
  // Com a folha de traducao ja aberta o pedido nao se consome.
  agendarTrad();
  { int antes = traducoes;
    trPagina = TR_ORIGINAL;
    disponibilidade = IALEGTRAD_DISPONIVEL;
    trBasePendenteQuadro();
    assert(traducoes == antes && trBasePendenteVivo());
    trPagina = 0;
    cancelarTrad(); assert(!trBasePendenteVivo());
    disponibilidade = IALEGTRAD_SEM_FAIXA; }
  // Fechar a folha (ou sair da coluna) cancela: nada dispara minutos depois.
  disponibilidade = IALEGTRAD_SEM_FAIXA;
  agendarTrad();
  { int abertaAntes = aberta, modoAntes = modo;
    aberta = 0;
    trBasePendenteQuadro();
    assert(!trBasePendenteVivo());
    aberta = abertaAntes; modo = modoAntes; }
  // Estouro da espera tambem cancela.
  agendarTrad();
  { Uint32 agora = fakeTicks;
    fakeTicks = agora + TR_BASE_ESPERA_MS + 1;
    trBasePendenteQuadro();
    assert(!trBasePendenteVivo());
    fakeTicks = agora; }
  // O OK do hub sem base leva a lista de escolha, nao a pagina vazia.
  // (O hub e o caminho da TV; na de toque a linha chama o callback direto.)
#ifndef NV_TOUCH_UI
  {
    lista = 0;
    basesOferecidas = 1;
    disponibilidade = IALEGTRAD_SEM_FAIXA;
    trPagina = 0;
    hubAbrir(1);
    for (int n = 0; n < HB_MAX && hub.foco != HI_TRAD; n++) tecla(SDLK_DOWN);
    assert(hub.foco == HI_TRAD);
    tecla(SDLK_RETURN);
    assert(!trPagina && lista == 1);
    basesOferecidas = 0;
    faixas_abrir_em(1); }
#endif
  // Repor o cenario da suite: o pedido da base ja foi consumido nos testes.
  traducoes = 0; paradas = 0; falas = 0; geral = 0;
  disponibilidade = IALEGTRAD_OCUPADA;
  assert(disponibilidade == IALEGTRAD_OCUPADA);

  disponibilidade = IALEGTRAD_INDISPONIVEL;
  entrar(); assert(trPagina == TR_SERVICO && trTela().n == 1);
  tecla(SDLK_AC_BACK); assert(!trPagina);
  disponibilidade = IALEGTRAD_DISPONIVEL;
  entrar(); assert(trPagina == TR_PERFIL);
  tecla(SDLK_RETURN); assert(!trPagina && !geral && !falas);
  entrar(); falharGravacao = 1; acao();
  assert(trPagina == TR_ERRO_SALVAR && !geral && !falas);
  falharGravacao = 0; acao(); assert(trPagina == TR_PERFIL && !tr.foco);
  quadro(); PonteiroAlvo anterior = alvos[1];
  acao(); assert(geral && !falas && !traducoes && trPagina == TR_FALAS && !tr.foco);
  anterior.ativar(anterior.a, anterior.b);
  escala = 2.0f; quadro();
  assert(trBaixa() && pedido.w <= NV_TELA_W - 96 && pedido.h < NV_TELA_H - 96);
  assert(nAlvos == 3 && alvos[2].h >= 48);
#ifdef NV_TOUCH_UI
  nv_layout_w = 1080; nv_layout_h = 1920; quadro();
  assert(!trBaixa() && pedido.w <= NV_TELA_W - 96 && pedido.h < NV_TELA_H - 96);
  nv_layout_w = 1920; nv_layout_h = 1080;
#endif
  escala = 1.0f;
  tecla(SDLK_DOWN); evento(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(!falas && trPagina == TR_FALAS);
  tecla(SDLK_ESCAPE); assert(!trPagina && geral && !falas);
  entrar(); assert(trPagina == TR_FALAS); botao(0); assert(!trPagina && !falas);

  entrar(); botao(1);
  assert(trPagina == TR_ATIVA && geral && falas && traducoes == 1);
  assert(!strcmp(resumir(), "Traduzindo…"));
  progresso.cuesTotal = 3;
  assert(!strcmp(resumir(), "0%"));
  progresso.cuesTraduzidos = 2;
  quadro();
  assert(!strcmp(resumir(), "66%") && strstr(trTela().titulo, "66%"));
  progresso.cuesTraduzidos = 3;
  assert(!strcmp(resumir(), "100%"));
  progresso.cuesTotal = 6;
  assert(!strcmp(resumir(), "50%"));
  progresso = (IaLegTradStats){0};
  disponibilidade = IALEGTRAD_FALHA;
  quadro(); assert(trPagina == TR_FALHA && !tr.foco && nAlvos == 4);
  assert(!strcmp(resumir(), "Falhou"));
  acao(); assert(trPagina == TR_ATIVA && traducoes == 2);
  botao(1); assert(!trPagina && geral && !falas && paradas == 1);
  entrar(); assert(trPagina == TR_FALAS);
  acao(); botao(2); assert(trPagina == TR_REVOGAR && !tr.foco);
  tecla(SDLK_RETURN); assert(trPagina == TR_ATIVA && geral && falas);
  botao(2); botao(1); assert(!trPagina && !geral && !falas && paradas == 2);

  // Uma troca entre o desenho e o toque nunca confirma a permissao nova.
  entrar(); quadro(); anterior = alvos[1]; identidade++;
  anterior.ativar(anterior.a, anterior.b);
  assert(!trPagina && !geral && !falas);
  entrar(); quadro(); anterior = alvos[1]; conta++;
  anterior.ativar(anterior.a, anterior.b);
  assert(!trPagina && !geral && !falas);
  entrar(); acao(); assert(trPagina == TR_FALAS); tecla(SDLK_DOWN);
  conta++; tecla(SDLK_RETURN); assert(!trPagina && !falas && traducoes == 3);
  entrar(); assert(trPagina == TR_FALAS); tecla(SDLK_DOWN);
  disponibilidade = IALEGTRAD_OCUPADA;
  tecla(SDLK_RETURN); assert(trPagina == TR_OCUPADA && !tr.foco && !falas);
  disponibilidade = IALEGTRAD_DISPONIVEL;
  entrar(); tecla(SDLK_DOWN); sessao++;
  tecla(SDLK_RETURN); assert(!trPagina && !falas);
  entrar(); tecla(SDLK_DOWN); origem++;
  tecla(SDLK_RETURN); assert(!trPagina && !falas);
  entrar(); tecla(SDLK_DOWN); snprintf(legExternaId, sizeof legExternaId, "outra");
  tecla(SDLK_RETURN); assert(!trPagina && !falas);
  entrar(); tecla(SDLK_DOWN); disponibilidade = IALEGTRAD_BLOQUEADA;
  tecla(SDLK_RETURN); assert(!trPagina && !falas && traducoes == 3);
  disponibilidade = IALEGTRAD_DISPONIVEL; falas = 1;
  entrar(); assert(trPagina == TR_ATIVA && traducoes == 4);
  tecla(SDLK_ESCAPE); assert(!trPagina && falas);
  disponibilidade = IALEGTRAD_OCUPADA;
  entrar(); assert(trPagina == TR_OCUPADA && trTela().n == 4);
  botao(2); assert(!trPagina && !falas && geral && paradas == 3);
  assert(disponibilidade == IALEGTRAD_OCUPADA);   // faixa manual preservada

  // HTTP 429 nao causa nova chamada nem retira o acesso a revogacao.
  falas = 1; intervalo = 1; disponibilidade = IALEGTRAD_COTA;
  entrar(); quadro();
  assert(trPagina == TR_COTA && nAlvos == 3 && trTela().b[1].id == TR_PARAR);
  anterior = alvos[1]; intervalo = 3661;
  tecla(SDLK_DOWN); quadro(); assert(tr.foco == 1 && tr.intervalo == 3661 && tr.seq == anterior.b);
  intervalo = 23; quadro(); assert(tr.foco == 1 && tr.intervalo == 23 && tr.seq == anterior.b);
  intervalo = 0;
  anterior.ativar(anterior.a, anterior.b);   // a linha agora seria Tentar novamente
  quadro(); assert(nAlvos == 4 && !tr.foco && traducoes == 4);
  acao(); assert(trPagina == TR_ATIVA && traducoes == 5);
  disponibilidade = IALEGTRAD_COTA; intervalo = 1;
  quadro(); botao(1);
  assert(!trPagina && !falas && paradas == 4 && traducoes == 5);

  // Servico desligado explicitamente no Worker. Nem abrir a folha nem
  // voltar a ela deve repetir a chamada ou tirar o direito de revogar.
  disponibilidade = IALEGTRAD_DESLIGADA; intervalo = 0; falas = 1;
  entrar(); quadro();
  assert(!strcmp(resumir(), "Indisponível") && trPagina == TR_SERVICO);
  assert(nAlvos == 3 && trTela().b[1].id == TR_PARAR && trTela().b[2].id == TR_CONFIRMAR);
  tecla(SDLK_ESCAPE); entrar(); quadro(); assert(!tr.foco && traducoes == 5);
  botao(1); assert(!trPagina && !falas && geral && paradas == 5 && traducoes == 5);
#ifdef NV_ANDROID
  const char *alvo = "android-toque";
#else
  const char *alvo = VARIANTE;
#endif
  printf("PASS [%s] entrada, foco, consentimentos, falha, repeticao, revogacao e trocas\n", alvo);
  return 0;
}
