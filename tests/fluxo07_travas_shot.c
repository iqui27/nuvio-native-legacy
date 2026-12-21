// Fluxo 07 · Travas S-01..05, S-32/33, movimento T-04.
// O Diário, o perfil de Bruno e a Jornada são telas da aplicação. A única
// resposta substituída aqui é a impossibilidade de conferir o PIN sem rede.
#include "fluxo07_visual.h"
#include <time.h>
#define main f07_l1_main
#define time f07_l1_time
#include "fluxo07_lote1_shot.c"
#undef time
#undef main
#define F07_HUBDIARIO_FIXTURE
#include "fluxo07_hubdiario_shot.c"
#undef F07_HUBDIARIO_FIXTURE
#include "conquistas.h"
#include "f07_social.h"
#include "vistoep.h"

static int pinSemRede(int indice, const char *digitos) {
  assert(indice == 2 && strlen(digitos) == 4);
  return -1;
}
#define perfis_verificar_pin pinSemRede
#include "../src/travaui.c"
#undef perfis_verificar_pin

void f07v_amigo_preparar(void);
void f07v_amigo_verificar_trava(void);
void f07v_amigo_retomar(void);
void f07v_amigo_desenhar(Uint32 agora);
void j_preparar_cacas(int cena);

typedef enum { LISTA, BRUNO, DIARIO, JORNADA, SEM_HOST } Fundo;
static struct {
  Fluxo00Shot s;
  const char *out;
  int vidro, capturasBlur;
  unsigned char posterJornada[4];
  Fundo fundo;
  Uint32 agora;
  CatItem itens[3];
} prova;

static void avancar(float ms) {
  do {
    float passo = ms > 50.f ? 50.f : ms;
    prova.agora += (Uint32)(passo + .5f);
    travaui_atualizar(passo / 1000.f, prova.agora);
    if (prova.fundo == LISTA) travaui_perfil_atualizar(passo / 1000.f);
    if (prova.fundo == DIARIO) diarioui_atualizar(passo / 1000.f, prova.agora);
    if (prova.fundo == JORNADA) conquistas_atualizar(passo / 1000.f, prova.agora);
    ms -= passo;
  } while (ms > .0001f);
}

static void desenhar(void) {
  f07v_begin(prova.s, prova.agora);
  switch (prova.fundo) {
    case LISTA:
      f07_social_fundo(1.f);
      travaui_perfil_desenhar(96, 60, 1728, 972, 1.f);
      break;
    case DIARIO: diarioui_desenhar(prova.agora); break;
    case JORNADA: conquistas_desenhar(prova.agora); break;
    case BRUNO: f07v_amigo_desenhar(prova.agora); break;
    case SEM_HOST:
      glClearColor(0.f, 0.f, 0.f, 0.f);
      glClear(GL_COLOR_BUFFER_BIT);
      break;
  }
  int capturas = gfx_modal_blur_capturas, passadas = gfx_modal_blur_passadas;
  travaui_desenhar(prova.agora);
  if (esp.vivo) {
    int feitas = gfx_modal_blur_capturas - capturas;
    prova.capturasBlur += feitas;
    assert(prova.capturasBlur <= (prova.vidro ? 1 : 0));
    assert(gfx_modal_blur_passadas - passadas == 2 * feitas);
    if (feitas) assert(gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
  }
  ilha_relogio_visivel(1);
  ilha_posicionar(ILHA_POS_PERFIL);
  ilha_coberta(travaui_cobre_ilha());
  if (!travaui_cobre_ilha() && prova.fundo != SEM_HOST) ilha_desenhar(prova.agora);
}

static void estabilizar(const char *nome) {
  int completos = 0;
  for (int i = 0; i < 120 && completos < 2; i++) {
    desenhar();
    completos = f07v_ready(nome) ? completos + 1 : 0;
  }
  assert(completos == 2);
}

static void pixelTrava(int x, int y, unsigned char px[4]) {
  glBindFramebuffer(GL_FRAMEBUFFER, prova.s.fbo);
  glReadPixels(x, SHOT_H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
  assert(glGetError() == GL_NO_ERROR);
}

// Medir os dois alvos no quadro composto. Ações fica acima do véu antes de
// M e no retorno. Em J-05, compare o cartaz de foco com a própria origem.
static void conferirFocoTrava(void) {
  if (!esp.vivo || pinEstado || confirmarSair || prova.fundo == SEM_HOST) return;
  int origem = travaui_foco_origem();
  unsigned char px[4];
  assert(origem != travaui_foco_espera());
  if (prova.fundo == DIARIO) {
    pixelTrava(300, 852, px);
    for (int c = 0; c < 3; c++) assert(origem ? px[c] >= 230 : px[c] < 130);
  } else if (prova.fundo == JORNADA && origem) {
    pixelTrava(404, 520, px);
    for (int c = 0; c < 3; c++) assert(abs((int)px[c] - prova.posterJornada[c]) <= 2);
  }
  // O interior da cápsula de foco é opaco a partir de M. Em repouso,
  // a ação é apenas texto, sem fundo, inclusive no quadro da devolução.
  // Na fresta entre cartões do J-05, longe do branco da arte no t=0.
  pixelTrava(676, 558 + coluna * 64, px);
  for (int c = 0; c < 3; c++) assert(origem ? px[c] < 210 : px[c] >= 230);
  if (esp.fantasma && !origem && licPedidaEsp) {
    pixelTrava(858, 578, px);
    for (int c = 0; c < 3; c++) assert(px[c] >= 230);
  }
}

static void foto(const char *nome, const char *foco, float ms) {
  estabilizar(nome);
  conferirFocoTrava();
  if (prova.fundo == SEM_HOST) {
    unsigned char px[4];
    glBindFramebuffer(GL_FRAMEBUFFER, prova.s.fbo);
    glReadPixels(4, 4, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    assert(!px[0] && !px[1] && !px[2] && abs((int)px[3] - (prova.vidro ? 115 : 107)) <= 1);
    f07v_save_layer(prova.s, prova.out, prova.vidro, nome, foco, (int)(ms + .5f));
  } else f07v_save(prova.s, prova.out, prova.vidro, nome, foco, (int)(ms + .5f));
}

static void botao(SDL_Keycode k) {
  SDL_Event e = {.type = SDL_KEYDOWN};
  e.key.keysym.sym = k;
  if (tela || travaui_transicao_ativa()) travaui_evento(&e);
  else if (prova.fundo == DIARIO) teclaDiario(k);
  else if (prova.fundo == JORNADA) {
    conquistas_evento(&e);
    e.type = SDL_KEYUP;
    conquistas_evento(&e);
  } else {
    assert(prova.fundo == LISTA);
    assert(travaui_perfil_evento(&e));
  }
}

static void conta(Fundo fundo, int n) {
  static int seq;
  TravaPerfil pessoas[] = {
    {.indice=1, .primario=1, .nome="Ana", .cor="#7C5CFF"},
    {.indice=2, .temPin=1, .nome="Bruno", .cor="#DF575D"},
    {.indice=3, .temPin=1, .nome="Clara", .cor="#00A48E"}
  };
  char sub[40];
  assert(!tela && !esp.vivo);
  prova.fundo = fundo;
  socialvis_demo(0);
  snprintf(sub, sizeof sub, "f07-travas-%d", ++seq);
  trava_definir_conta(sub);
  if (fundo == BRUNO) {
    snprintf(pessoas[1].nome, sizeof pessoas[1].nome, "José");
    snprintf(pessoas[1].cor, sizeof pessoas[1].cor, "#F0A030");
  }
  trava_definir_perfis(pessoas, n, 1);
  assert(!trava_n());
  avancar(0);
}

static const Trava *travar(int i, int modo, int comPin, int par, int quantidade) {
  int membros[] = {par, 3};
  const CatItem *item = &prova.itens[i];
  int j = trava_criar(item->imdb, item->titulo, item->poster, modo, comPin, membros, quantidade);
  assert(j >= 0);
  return trava_i(j);
}

static void lista(void) {
  conta(LISTA, 3);
  travar(0, TRAVA_SEPARADOS, 0, 2, 1);
  trava_passo(prova.itens[0].imdb, 1, 2, 6, 0);
  trava_passo(prova.itens[0].imdb, 2, 2, 7, 0);
  travar(1, TRAVA_JUNTOS, 0, 3, 1);
  trava_passo(prova.itens[1].imdb, 1, 3, 2, 0);
  const Trava *pausada = travar(2, TRAVA_SEPARADOS, 0, 2, 2);
  trava_definir_pausada(pausada->id, 1);
  assert(trava_n() == 3 && pausada->pausada);
  travaui_perfil_entrar();
  avancar(1300);
  assert(!pFoco && pFocoAnim[0] > .999f && !pScroll);
  foto("after-s-01-jnakU.png", "trava:severance", 1300);

  botao(SDLK_RETURN);
  assert(tela == TU_GERENCIAR && !strcmp(serie, prova.itens[0].imdb));
  for (int j = 0; j < 10 && linha != R_ACOES; ++j) botao(SDLK_DOWN);
  assert(linha == R_ACOES && coluna == 0);
  botao(SDLK_RIGHT);
  botao(SDLK_RIGHT);
  botao(SDLK_RETURN);
  avancar(1300);
  assert(confirmarApagar && coluna == 0 && !pinEstado && trava_n() == 3);
  foto("after-s-32-r8gTj.png", "trava:desfazer/manter", 1300);
  botao(SDLK_RETURN);
  assert(!confirmarApagar && coluna == 2 && trava_n() == 3);
  botao(SDLK_ESCAPE);
  avancar(1300);

  for (int par = 1; par >= 0; --par) {
    conta(LISTA, 1);
    socialvis_demo(par);
    travaui_perfil_entrar();
    avancar(1300);
    assert(pFoco == -1 && pNovaFocoAnim > .999f && !!travaui_disponivel() == par);
    foto(par ? "after-s-02-k28AA.png" : "after-s-03-ivIck.png",
         par ? "trava:nova" : "trava:adicionar-pessoas", 1300);
    botao(SDLK_RETURN);
    assert(travaui_pediu_nova_trava() == par && travaui_pediu_pessoas() == !par);
    assert(!travaui_pediu_nova_trava() && !travaui_pediu_pessoas());
  }
}

static void criacao(void) {
  conta(BRUNO, 3);
  f07v_amigo_preparar();
  static SvEvento feed[SV_EVENTOS_MAX];
  int nf = socialvis_n_brutos();
  assert(nf > 0 && nf <= SV_EVENTOS_MAX);
  for (int i = 0; i < nf; ++i) feed[i] = *socialvis_bruto(i);
  SvEvento amigos[] = {
    {.pessoaId="nuvio:bruno", .pessoaNome="Bruno", .fonte=SV_FONTE_NUVIO,
     .acao=SV_FIM, .quando=RELOGIO_FIXO-3600, .titulo="The Bear", .tipo="series",
     .imdb="tt14452776", .temporada=3, .episodio=1},
    {.pessoaId="nuvio:duda", .pessoaNome="Duda", .fonte=SV_FONTE_NUVIO,
     .acao=SV_FIM, .quando=RELOGIO_FIXO-7200, .titulo="Andor", .tipo="series",
     .imdb="tt9253284", .temporada=1, .episodio=9}
  };
  socialvis_definir_feed(amigos, 2);
  const CatItem *bear = &prova.itens[1];
  vistoep_definir(bear->imdb, 3, 2, 1);
  TravaPerfil pessoas[3];
  for (int i = 0; i < 3; i++) pessoas[i] = *trava_perfil(i);
  trava_definir_perfis(pessoas, 3, 2);
  travar(1, TRAVA_SEPARADOS, 0, 3, 1);
  trava_passo(bear->imdb, 3, 2, 8, 0);
  trava_definir_perfis(pessoas, 3, 1);
  avancar(0);
  int j = cat_indice_por_imdb(bear->imdb);
  if (j < 0) j = cat_acrescentar(bear);
  assert(j >= 0 && travaui_abrir(bear, j) && tela == TU_CRIAR);
  socialvis_definir_feed(feed, nf);
  f07v_amigo_verificar_trava();
  assert(folhaCriacao.v == 0.f && focoAnim[R_PESSOAS][0] == 1.f);
  desenhar();
  assert(!gfx_transformado());
  avancar(40);
  desenhar();
  assert(folhaCriacao.v > .5f && folhaCriacao.v < 1.f && !gfx_transformado());
  botao(SDLK_DOWN);
  assert(linha == R_AMIGOS && nModalAmigos == 2 && !strcmp(modalAmigos[0].id, amigos[0].pessoaId));
  botao(SDLK_RETURN);
  botao(SDLK_DOWN);
  assert(linha == R_MODO && selAmigos[0] && escModo == TRAVA_SEPARADOS && !escPin);
  botao(SDLK_DOWN);
  avancar(1300);
  assert(linha == R_ACOES && !coluna && focoAnim[linha][coluna] > .999f && totalMembrosSel() == 2);
  foto("after-s-04-FwrbR.png", "trava:modal/travar", 1300);
  f07v_amigo_verificar_trava();
  botao(SDLK_ESCAPE);
  f07v_amigo_retomar();
  assert(!travaui_aberta() && folhaCriacao.v == 1.f && !focoAnim[R_ACOES][0]);
  desenhar();
  avancar(90);
  desenhar();
  assert(folhaCriacao.v > .5f && folhaCriacao.v < 1.f && !gfx_transformado());
  avancar(90);
  assert(!folhaCriacao.v);
  avancar(1120);
  cat_definir_tudo(prova.itens, 3, NULL, 0);
}

static void prepararBloqueio(Fundo fundo) {
  conta(fundo, 3);
  char id[TRAVA_ID_MAX];
  const Trava *tv = travar(0, TRAVA_SEPARADOS, 1, 2, 1);
  snprintf(id, sizeof id, "%s", tv->id);
  trava_confirmar(id, "trava-severance");
  trava_passo(prova.itens[0].imdb, 1, 2, 7, 0);
  trava_passo(prova.itens[0].imdb, 2, 2, 6, 0);
  trava_fila_feita(trava_fila_n());
  assert(!tv->local && tv->pin);
  if (fundo == DIARIO) {
    diarioui_teste_sync_sim_ex(1, 1, 1, "Connected", 1, 0, 0, "Offline", 0, 0, 0, 0, 0, 0);
    diarioui_abrir_mes(2026, 11);
    avancar(1300);
    assert(!strcmp(diarioui_foco_chave(), "diario:severance:2:8"));
    teclaDiario(SDLK_RETURN);
    teclaDiario(SDLK_RIGHT);
    avancar(1300);
    assert(!strcmp(diarioui_foco_chave(), "diario:acao:acoes"));
  } else {
    j_preparar_cacas(5);
    if (cat_indice_por_imdb(prova.itens[0].imdb) < 0) assert(cat_acrescentar(&prova.itens[0]) >= 0);
    conquistas_abrir_jornadas(0);
    avancar(1300);
    assert(conquistas_vista() == CONQUISTAS_VISTA_JORNADA_DETALHE);
  }
  estabilizar(fundo == DIARIO ? "Diário" : "J-05");
  if (fundo == JORNADA) pixelTrava(404, 520, prova.posterJornada);
}

static void abrirEspera(void) {
  prova.capturasBlur = 0;
  int i = cat_indice_por_imdb(prova.itens[0].imdb);
  assert(i >= 0 && travaui_abrir_espera_ep(i, 2, 8));
  assert(espComPin && espPedeLicenca && !espTemAmigo && !espModoF10 && !esp.mFeito);
  assert(travaui_cobre_ilha() && !travaui_foco_espera() && espN == 1 && espQuem[0] == 2);
}

static void fecharEspera(void) {
  if (!esp.fechando) botao(SDLK_ESCAPE);
  assert(esp.fechando);
  avancar(300);
  assert(!esp.vivo && !tela && !travaui_cobre_ilha() && !travaui_foco_espera());
  assert(travaui_segura(prova.itens[0].imdb, idx, 2, 8, NULL, NULL));
}

static void erroPin(void) {
  abrirEspera();
  avancar(320);
  botao(SDLK_DOWN);
  botao(SDLK_RETURN);
  assert(pinEstado == PIN_DIGITANDO && pinTecla == 4 && !travaui_cobre_ilha());
  for (int i = 0; i < 4; ++i) botao(SDLK_RETURN);
  for (int i = 0; i < 2000 && pinEstado == PIN_CONFERINDO; ++i) {
    SDL_Delay(1);
    avancar(0);
  }
  assert(pinEstado == PIN_SEM_REDE && pinTecla == 4 && pinPos == 4);
  assert(!travaui_pediu_reproduzir_fora(NULL, NULL, NULL));
  foto("after-s-33-Odpyd.png", "trava:pin:tecla-5", 320);
  botao(SDLK_ESCAPE);
  assert(!pinEstado && coluna == 1);
  fecharEspera();
}

typedef struct { float ms; const char *id; } Pose;

static const char *focoAtual(void) {
  if (prova.fundo == DIARIO) assert(!strcmp(diarioui_foco_chave(), "diario:acao:acoes"));
  if (prova.fundo == JORNADA) assert(!strcmp(conquistas_foco_chave(), "jornada:saga:119/filme:121"));
  if (travaui_foco_espera()) {
    assert(linha == R_ACOES && coluna >= 0 && coluna < (esp.fantasma ? 3 : nAcoes()) && !pinEstado);
    return coluna == 0 ? "trava:espera/licenca" :
           coluna == 1 ? "trava:espera/assistir" : "trava:espera/sair";
  }
  return prova.fundo == JORNADA ? conquistas_foco_chave() : diarioui_foco_chave();
}

// Os décimos de ms do Pencil são amostras exatas, inclusive em reversão.
static void poses(const Pose *v, int n) {
  for (int i = 0; i < n; i++) {
    char nome[64];
    float instante = v[i].ms;
    avancar(instante - (esp.fechando ? esp.tf : esp.t));
    assert(esp.vivo && travaui_cobre_ilha());
    assert(fabsf(instante - (esp.fechando ? esp.tf : esp.t)) < .01f);
    assert(!!travaui_foco_espera() == (esp.t >= espMarco(&esp) && (!esp.fechando || esp.tf < esp.durF / 2)));
    snprintf(nome, sizeof nome, "motion-%s.png", v[i].id);
    printf("T04\t%s\t%s\t%.2f\t%.2f\n", nome, esp.fechando ? "back" : "abrir", esp.t, esp.tf);
    foto(nome, focoAtual(), instante);
  }
}

#define POSES(...) do { const Pose p[] = {__VA_ARGS__}; poses(p, sizeof p / sizeof *p); } while (0)
// Cada clipe cobre as mesmas teclas do controle nas duas origens. O passo
// é 60 Hz. Os marcos de entrada e saída incluem os tempos fracionários
// de JQG5w, com o carimbo do evento expresso em relação à sua fase.
static int quadroVideo;
static char clipeTrava[96];

static void videoQuadro(const char *entrada) {
  desenhar();
  conferirFocoTrava();
  int ms = (quadroVideo++ * 1000 + 30) / 60;
  f07v_video(prova.s, prova.out, clipeTrava, ms, entrada, focoAtual());
}

static void videoAte(float alvo) {
  const float passo = 1000.f / 60;
  float agora = esp.fechando ? esp.tf : esp.t;
  // A amostra final coincide com o marco do controle. No primeiro avanço
  // da cena alinhar a fase de 60 Hz para cair exatamente em M.
  int n = (int)roundf((alvo - agora) / passo);
  for (int i = n - 1; i > 0; i--) {
    float t = alvo - i * passo;
    avancar(t - agora);
    videoQuadro("");
    agora = t;
  }
  avancar(alvo - agora);
}

// D30 descarta inclusive no quadro que termina o fecho. Só o próximo
// evento pode voltar à origem ou abrir outra tentativa de reprodução.
static void videoFecho(void) {
  float fim = esp.durF;
  int foco = coluna, pedidos = trava_fila_n(), meio = esp.mFeito;
  assert(esp.fechando && fim > 0.f);
  videoAte(fim * .5f);
  botao(SDLK_RETURN);
  assert(!travaui_foco_espera() && coluna == foco && pedidos == trava_fila_n());
  videoQuadro(meio ? "OK no marco do fecho (descartado)" : "OK no fecho pré-M (descartado)");
  float passo = 1000.f / 60;
  while (fim - esp.tf > passo + .1f) {
    avancar(passo);
    videoQuadro("");
  }
  botao(SDLK_RETURN);
  avancar(fim - esp.tf + .001f);
  assert(!esp.vivo && !travaui_transicao_ativa() && !tela && pedidos == trava_fila_n());
  videoQuadro("OK no quadro final (descartado)");
  assert(travaui_segura(prova.itens[0].imdb, idx, 2, 8, NULL, NULL));
}

static void videoAbrir(void) {
  assert(!travaui_aberta() && !travaui_transicao_ativa());
  (void)focoAtual();
  abrirEspera();
  // O app chama a entrada explícita por episódio depois de detectar a
  // trava. Os dois hospedeiros preservam a seleção enquanto ela abre.
  videoQuadro("Tentativa de tocar T2E8 na origem");
}

static void videoBack(float ms) {
  char evento[64];
  videoAte(ms);
  EspVis antes = espVisual(&esp);
  botao(SDLK_ESCAPE);
  assert(!esp.temFila && esp.fechando && esp.tf == 0.f);
  EspVis depois = espVisual(&esp);
  assert(fabsf(antes.p - depois.p) < .001f && fabsf(antes.cont - depois.cont) < .001f);
  snprintf(evento, sizeof evento, "Back +%.1f ms", ms);
  videoQuadro(evento);
  videoFecho();
}

static void videoT04(int reduzido) {
  if (!getenv("NV_F07_VIDEO") || !*getenv("NV_F07_VIDEO")) return;
  float m = reduzido ? 60.f : 160.f;
  float dur = reduzido ? 120.f : 320.f;
  float pre = m - 16.7f;
  f07v_mode(prova.vidro, "pt", reduzido);
  snprintf(clipeTrava, sizeof clipeTrava, "t04-%s-%s-%s",
           prova.fundo == JORNADA ? "j05" : "diario", prova.vidro ? "vidro" : "solido",
           reduzido ? "reduzido" : "normal");
  quadroVideo = 0;
  assert(!trava_fila_n());
  estabilizar(clipeTrava);

  // 1. Back antes de M. O foco da origem nunca se apaga.
  videoAbrir();
  videoBack(reduzido ? 30.f : 120.f);
  assert(!esp.mFeito);
  // Uma nova abertura com OK pré-M e Back ainda antes do marco
  // cancela a fila e não envia nenhum pedido.
  videoAbrir();
  videoAte(pre);
  botao(SDLK_RETURN);
  videoQuadro(reduzido ? "OK +43.3 ms" : "OK +143.3 ms");
  videoBack(reduzido ? 50.f : 150.f);
  assert(!trava_fila_n() && !licPedidaEsp);

  // 2. Back em M+1 e, na próxima abertura, no fim da animação.
  videoAbrir();
  videoAte(m);
  videoQuadro("");
  videoBack(m + 16.7f);
  videoAbrir();
  videoBack(dur);
  // 3. A última direção pré-M substitui o OK. Assistir mesmo assim
  // ganha o foco em M+1 e a abertura conclui sem disparar ação.
  videoAbrir();
  videoAte(pre);
  botao(SDLK_RETURN);
  botao(SDLK_RIGHT);
  assert(!esp.mFeito && esp.temFila && esp.fila == SDLK_RIGHT);
  videoQuadro(reduzido ? "OK, Direita +43.3 ms" : "OK, Direita +143.3 ms");
  avancar(m - esp.t + .0001f);
  assert(esp.mFeito && coluna == 0);
  videoQuadro("");
  avancar(16.7f);
  assert(!esp.temFila && coluna == 1 && !trava_fila_n());
  videoQuadro("Direita executada em M+1");
  videoBack(dur);

  // 4. OK pré-M. O segundo OK, recebido em M, aguarda o primeiro.
  // O primeiro inicia o fechamento em M+1 e descarta os demais.
  videoAbrir();
  videoAte(pre);
  botao(SDLK_RETURN);
  assert(!esp.mFeito && esp.temFila && !trava_fila_n());
  videoQuadro(reduzido ? "OK +43.3 ms" : "OK +143.3 ms");
  avancar(m - esp.t + .0001f);
  botao(SDLK_RETURN);
  assert(esp.mFeito && esp.nAposMarco == 1 && !trava_fila_n());
  char rotuloAntes[192];
  snprintf(rotuloAntes, sizeof rotuloAntes, "%s", rotuloAcao(0));
  videoQuadro("OK em M");
  avancar(16.7f);
  assert(esp.fechando && !esp.nAposMarco && !esp.temFila && trava_fila_n() == 1);
  assert(fabsf(esp.t - m - 16.7f) < .1f);
  TravaOp op;
  assert(trava_fila_ver(0, &op) && !strcmp(op.op, "licenca") && op.a == 2 && op.b == 8);
  assert(ilha_tem("trava:licenca"));
  assert(esp.fantasma && esp.tf == 0.f && !strcmp(rotuloAntes, rotuloAcao(0)));
  videoQuadro("Pedido de licença em M+1");
  videoFecho();
  // O quadro que acabou de fechar a pergunta ainda descartou OK. Agora,
  // já no próximo quadro, a origem aceita a primeira tecla e muda de foco.
  int jornada = prova.fundo == JORNADA;
  const char *destino = jornada ? "jornada:saga:119/filme:122" : "acao:data";
  const char *tecla = jornada ? "Direita aceita na Jornada" : "OK aceito no Diário";
  botao(jornada ? SDLK_RIGHT : SDLK_RETURN);
  for (int i = 0; i < 28; ++i) {
    avancar(1000.f / 60);
    desenhar();
    const char *foco = jornada ? conquistas_foco_chave() : diarioui_foco_chave();
    assert(!strcmp(foco, destino) && !travaui_aberta() && !esp.vivo);
    int ms = (quadroVideo++ * 1000 + 30) / 60;
    f07v_video(prova.s, prova.out, clipeTrava, ms, i == 0 ? tecla : "", foco);
  }
  assert(trava_fila_n() == 1 && ilha_mostrou("trava:licenca"));
  f07v_video_end();
  // Isolar a próxima prova sem transmitir nenhuma operação.
  botao(jornada ? SDLK_LEFT : SDLK_ESCAPE);
  ilha_retirar("trava:licenca");
  assert(trava_licenca_responder(op.id, op.pessoa, "T2E8", 0));
  trava_fila_feita(trava_fila_n());
  for (int i = 0; i < 24; ++i) { avancar(50); desenhar(); }
  (void)focoAtual();
}

static void pergunta(void) {
  int vidro = prova.vidro;
  f07v_mode(vidro, "pt", 0);
  f07v_time(21, 33);
  char hora[8];
  relogioTexto(hora, sizeof hora);
  assert(!strcmp(hora, "21:33"));
  CatItem ruptura = prova.itens[0];
  snprintf(ruptura.titulo, sizeof ruptura.titulo, "Ruptura");
  cat_atualizar_item(0, &ruptura);
  abrirEspera();
  if (vidro)
    POSES({0,"nTRn8"}, {60,"IxRKP"}, {120,"gmJsm"}, {143.3f,"Y0SMD"}, {160,"J2VtsF"},
          {176.7f,"Y4gDm"}, {240,"KXWsJ"});
  else POSES({0,"x6bK8"}, {160,"Shybb"});
  avancar(320 - esp.t);
  assert(travaui_foco_espera() && !coluna && !strcmp(titulo, ruptura.titulo));
  foto("after-s-05-l7VkMa.png", focoAtual(), 320);
  botao(SDLK_ESCAPE);
  if (vidro)
    POSES({45,"xjJue"}, {73.3f,"hYc3k"}, {90,"J66U1"}, {106.7f,"dUe0j"}, {135,"aXHJx"});
  else POSES({90,"JrQzC"});
  fecharEspera();
  if (vidro) {
    abrirEspera();
    avancar(120);
    botao(SDLK_ESCAPE);
    assert(fabsf(esp.durF - 67.5f) < .01f && !esp.mFeito);
    POSES({16.7f,"QkCgp"}, {33.75f,"vyXTE"}, {50.6f,"JJXOK"});
    fecharEspera();
    abrirEspera();
    avancar(176.7f);
    botao(SDLK_ESCAPE);
    assert(fabsf(esp.durF - 99.39f) < .02f && esp.mFeito);
    POSES({16.7f,"oZsAY"}, {49.7f,"e6erK"}, {66.4f,"PsUX7"});
    fecharEspera();
  }

  prova.fundo = SEM_HOST;
  gfx_modal_blur_invalidar();
  abrirEspera();
  avancar(320);
  foto(vidro ? "motion-YziKg.png" : "motion-NqvXE.png", focoAtual(), 320);
  fecharEspera();
  gfx_modal_blur_invalidar();
  prova.fundo = DIARIO;
  f07v_mode(vidro, "pt", 1);
  abrirEspera();
  if (vidro)
    POSES({30,"rG1VM"}, {43.3f,"xC9kM"}, {60,"bjujf"}, {76.7f,"slN9J"}, {90,"DkTAI"});
  else POSES({30,"kqyW5"}, {60,"tgvn5"}, {90,"V3NFk"});
  avancar(120 - esp.t);
  botao(SDLK_ESCAPE);
  assert(esp.reduzido && esp.durF == 120.f);
  if (vidro)
    POSES({30,"lDd3D"}, {43.3f,"l4fyJy"}, {60,"WUK6k"}, {76.7f,"u9UC1r"}, {90,"XuzL2"});
  else POSES({30,"uM1y5"}, {60,"cGXax"}, {90,"pSqhX"});
  fecharEspera();
  videoT04(0);
  videoT04(1);
  // OK no Diário deve abrir a folha de ações, sem repetir o pedido.
  assert(!travaui_aberta() && !travaui_transicao_ativa());
  botao(SDLK_RETURN);
  assert(!strcmp(diarioui_foco_chave(), "acao:data") && !trava_fila_n());
  diarioui_fechar();
  cat_atualizar_item(0, &prova.itens[0]);
}
#undef POSES

int main(int argc, char **argv) {
  assert(argc == 2);
  prova.s = f07v_start("Fluxo 07 - Travas");
  prova.out = argv[1];
  prova.agora = 10000;
  hd_semear_diario();
  for (int i = 0; i < 3; ++i) prova.itens[i] = *cat_item(i);
  for (int vidro = 1; vidro >= 0; --vidro) {
    prova.vidro = vidro;
    f07v_mode(vidro, "en", 0);
    f07v_time(20, 14);
    lista();
    criacao();
    prepararBloqueio(DIARIO);
    erroPin();
    pergunta();
  }
  snprintf(prova.itens[0].titulo, sizeof prova.itens[0].titulo, "Ruptura");
  for (int vidro = 1; vidro >= 0; --vidro) {
    prova.vidro = vidro;
    f07v_mode(vidro, "pt", 0);
    prepararBloqueio(JORNADA);
    abrirEspera();
    avancar(143.3f);
    estabilizar("J-05 antes de M");
    conferirFocoTrava();
    avancar(320 - esp.t);
    assert(travaui_foco_espera() && coluna == 0);
    foto(vidro ? "motion-TwHv8.png" : "motion-qsWpu.png", focoAtual(), 320);
    fecharEspera();
    videoT04(0);
    videoT04(1);
    // Na Jornada, a fileira volta a aceitar navegação sobre o mesmo filme.
    assert(!travaui_aberta() && !travaui_transicao_ativa());
    botao(SDLK_RIGHT);
    assert(!strcmp(conquistas_foco_chave(), "jornada:saga:119/filme:122") && !trava_fila_n());
    conquistas_ocultar();
  }
  f07v_end(prova.s);
  return 0;
}
