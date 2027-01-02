// O recuo continuo por quadro cancela Next e espera progresso no destino.
// A memoria do unico pulo automatico continua pertencendo a intro.c.
#include "../src/ialegtrad.h"
static int saltosTraducao;
static void invalidarTraducaoTeste(void) {
  saltosTraducao++;
  ialegtrad_invalidar();
}
#define ialegtrad_invalidar invalidarTraducaoTeste
#define video_pos posicaoTeste
#define video_buscar buscarTeste
#define video_url_atual urlTeste
#define faixas_legenda_temporaria legendaTemporariaTeste
#include "../src/player.c"
#include <assert.h>

static double posicaoReal;
static int legendasLigadas, legendasDesligadas;

double posicaoTeste(void) { return posicaoReal; }
void buscarTeste(double alvo) { posicaoReal = alvo; }
const char *urlTeste(void) { return "http://127.0.0.1/video"; }
int legendaTemporariaTeste(int ligar, const char *idioma) {
  (void)idioma;
  if (ligar) legendasLigadas++;
  else legendasDesligadas++;
  return 1;
}

static void testarLegendaNoCommit(void) {
  Uint32 tk = SDL_GetTicks() + 1000u;
  comVideo = 1;
  tocando = retomandoSalto = scrubbing = 0;
  posicaoReal = posSeg = 100;
  saltosTraducao = 0;
  player_buscar_para(-1);  // destino recusado
  assert(!saltosTraducao);
  saltar(1, 0, tk += 200u);
  assert(player_buscando() && posSeg > 100 && !saltosTraducao);
  cancelarSalto();
  assert(!player_buscando() && posSeg == 100 && !saltosTraducao);

  saltar(-1, 0, tk += 200u);
  assert(posSeg == 90);
  legTempQuadro(tk);
  assert(!legendasLigadas && !legTemp.motivos);
  saltar(1, 0, tk += 200u);
  terminarSalto();
  legTempQuadro(tk);
  assert(posicaoReal == 100 && !legendasLigadas && !saltosTraducao);

  saltar(-1, 0, tk += 200u);
  posSeg = 50;
  terminarSalto();
  legTempQuadro(tk);
  assert(posicaoReal == 50 && !legendasLigadas && saltosTraducao == 1);

  saltar(-1, 0, tk += 200u);
  terminarSalto();
  legTempQuadro(tk);
  assert(posicaoReal == 40 && legendasLigadas == 1 && legTemp.motivos == LEGTEMP_VOLTA);
  assert(saltosTraducao == 2);
  saltar(1, 0, tk += 200u);
  terminarSalto();
  assert(posicaoReal == 50 && legendasDesligadas == 1 && !legTemp.motivos);
  assert(saltosTraducao == 3);

  saltar(-1, 0, tk += 200u);
  terminarSalto();
  assert(legTempPendente);
  saltar(1, 0, tk += 200u);
  legTempQuadro(tk);
  assert(legTempPendente && legendasLigadas == 1);
  legTempMudoEm = SDL_GetTicks() + 500;
  player_voltar_a_esperar();
  assert(!legTempPendente && !legTemp.motivos && !legTemp.voltaFim && !legTempMudoEm);
  assert(legendasDesligadas == 2);
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  Uint32 agora = SDL_GetTicks() + 3000;
  aberto = 1; entrada = 1; comVideo = tocando = 0;
  duracaoSeg = 1500; posSeg = 1450;
  scrubbing = 1; scrubDir = -1; scrubTocava = 0;
  gesto = (SeekGesto){ .ativo = 1, .dir = -1, .segurando = 1, .contadas = 3, .passo = 16.0f,
                       .ultTecla = agora, .ultContada = agora };
  scrubUltimo = agora;
  creditosauto_zerar(&creditosAuto);
  intro_auto_marcar(INTRO_CREDITOS, 1460);
  player_atualizar(.05f, agora);
  assert(posSeg < 1450);
  assert(creditosAuto.buscaPendente && creditosAuto.buscaRecuo);
  assert(creditosAuto.inicioBusca == 1450 && creditosAuto.fimBusca == posSeg);
  assert(intro_auto_ja(INTRO_CREDITOS, 1460));
  // Continuar avancando nao altera o destino do recuo.
  double ate = creditosAuto.fimBusca;
  scrubDir = 1; gesto.dir = 1; gesto.ultTecla = agora + 16; gesto.ultContada = agora + 16; scrubUltimo = agora + 16;
  player_atualizar(.05f, agora + 16);
  assert(creditosAuto.fimBusca == ate);
  // F11-27 (M9): zero encolhimento/recuo do plano HW de video mesmo em posplay.
  comVideo = 1;
  encolhe = 1.0f; encolheAlvo = 1.0f; encolheT = 1.0f;
  player_atualizar(.05f, agora + 32);
  assert(encolheAlvo == 0.0f && encolhe == 1.0f && encolheT == 0.0f);
  testarLegendaNoCommit();
  SDL_Quit();
  puts("player_recuo: recuo continuo confirmado; M9 zero encolhimento de video; memoria unica de intro_auto preservada");
  return 0;
}
