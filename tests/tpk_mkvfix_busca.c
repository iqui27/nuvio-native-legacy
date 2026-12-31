// Reabertura por legenda oculta após seek já enviado. Mesmo host das provas
// do primeiro quadro. Só o relógio SDL e a resposta do mkvfix são controlados.
#define main tpk_gate_main
#include "tpk_60_65_gate.c"
#undef main
#include <stdint.h>
#include <stdatomic.h>
#include "mkvfix.h"

void mkvfix_mp4_stub_ocultar(int n);
void mkvfix_adiantar(double alvo, double dur) { (void)alvo; (void)dur; }
void mkvfix_adiantar_pressa(void) {}
void mkvfix_adiantar_soltar(const char *motivo) { (void)motivo; }
double video_tpk_mf_alvo(int, double, int, unsigned, double, double, const char **);

static _Atomic Uint32 tick;
Uint32 SDLCALL relogioMkvfix(void) { return atomic_load(&tick); }
static int locais;

static void abrir(const char *u, const char *c) {
  hAbrir(u, c);
  if (mkvfix_e_url(u)) locais++;
}

static void fonte(int nova) {
  video_definir_reconexao(1);
  video_definir_mp4(0);
  video_tocar(nova ? "http://h/outra.mkv" : "http://h/legenda.mkv");
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixa(0, 0, "pt");
  nv_tpk_video_faixas_fim(0, -1);
  fakePosMs = 0;
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  ok(mkvfix_estado() == MKVFIX_SONDANDO, "sonda original em curso");
}

enum Modo { DIRETA, SEM_BUSCA, SUBSTITUIR, INICIO, TROCAR, PARAR, PRIMEIRO_QUADRO };

static void testar(const char *nome, Uint32 inicio, Uint32 idade, int pos, enum Modo modo,
                   int esperado, int gate) {
  int antes = falhas;
  tick = inicio;
  resetHost();
  locais = 0;
  fonte(0);
  if (modo != PRIMEIRO_QUADRO) {
    fakePosMs = pos;
    video_bombear(); // avanço suficiente para a primeira sessão no TPK40
  }
  // A sonda publica as legendas antes do pedido direto. A próxima passagem
  // por mfBombear ainda não ocorreu. Se continuasse em SONDANDO, o ramo
  // de busca retida (mf.pend) seria outro e mascararia o erro de idade.
  mkvfix_mp4_stub_ocultar(2);
  ok(mkvfix_estado() == MKVFIX_NORMAL && mkvfix_ocultas() == 2, "legendas já publicadas");
  if (modo != SEM_BUSCA) {
    int duas = modo == SUBSTITUIR || modo == INICIO;
    int alvo = modo == INICIO ? 0 : 459000;
    if (duas) video_buscar(360.0);
    video_buscar(alvo / 1000.0);
    if (modo == PRIMEIRO_QUADRO)
      ok(nBuscas == 0, "aguardou o primeiro quadro");
    else
      ok(nBuscas == 1 + duas && ultBuscaMs == alvo,
         "o pedido original chegou ao host, sem ficar na sonda");
  }
  if (modo == TROCAR || modo == PARAR) {
    if (modo == PARAR) video_parar();
    fonte(1);
    fakePosMs = pos;
    video_bombear();
    mkvfix_mp4_stub_ocultar(2);
  }

  // A chamada original não prova que a sessão local preservou o alvo.
  int aberturas = nAbrir;
  nBuscas = 0;
  ultBuscaMs = -1;
  tick = inicio + idade;
  video_bombear();
  int mantida = (int)(video_pos() * 1000.0 + 0.5);
  ok(video_tpk_reabrindo() && mantida == esperado, "a reabertura reteve a posição certa");
  ok(nAbrir == aberturas + 1 && locais == 1 && nBuscas == 0,
     "reabriu pelo servidor local e ainda não chamou seek");
  fakePosMs = 0;
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixa(0, 0, "pt");
  nv_tpk_video_faixas_fim(0, -1);
  video_bombear();
  ok(nBuscas == 0, "aguardou Start da sessão local");
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  if (gate) ok(nBuscas == 0, "não passou pelo gate sem avanço");
  fakePosMs = 200;
  video_bombear();
  video_bombear();
  int foi = esperado > 1000 ? nBuscas == 1 && ultBuscaMs == esperado : nBuscas == 0;
  ok(nAbrir == aberturas + 1 && locais == 1 && foi, nome);
  printf("mf,%s,%u,%u,%d,%d,%d,%d,%s\n", nome, (unsigned)inicio, (unsigned)idade,
         esperado, mantida, ultBuscaMs, nBuscas, falhas == antes ? "ok" : "FAIL");
  video_parar();
}

static void casos(int gate) {
  testar("zero", 0, 0, 200, DIRETA, 459000, gate);
  if (!gate) testar("relogio_zero", 42, 0, 0, DIRETA, 459000, gate);
  testar("par", 42, 0, 200, DIRETA, 459000, gate);
  testar("impar", 43, 0, 200, DIRETA, 459000, gate);
  testar("par_seguinte", 42, 1, 2200, DIRETA, 459000, gate);
  testar("par_9999", 42, 9999, 2200, DIRETA, 459000, gate);
  testar("par_10000", 42, 10000, 2200, DIRETA, 2200, gate);
  testar("par_10001", 42, 10001, 2200, DIRETA, 2200, gate);
  testar("impar_9999", 43, 9999, 2200, DIRETA, 459000, gate);
  testar("impar_10000", 43, 10000, 2200, DIRETA, 2200, gate);
  testar("virada_zero", UINT32_MAX, 1, 2200, DIRETA, 459000, gate);
  testar("virada_9999", UINT32_MAX - 1u, 9999, 2200, DIRETA, 459000, gate);
  testar("virada_10000", UINT32_MAX - 1u, 10000, 2200, DIRETA, 2200, gate);
  testar("novo_alvo", 42, 0, 2200, SUBSTITUIR, 459000, gate);
  testar("buscar_inicio", 42, 0, 2200, INICIO, 0, gate);
  testar("sem_busca", 0, 0, 2200, SEM_BUSCA, 2200, gate);
  testar("troca_direta", 43, 1, 2200, TROCAR, 2200, gate);
  testar("apos_parar", 43, 1, 2200, PARAR, 2200, gate);
  if (gate) testar("primeiro_quadro", 42, 10000, 0, PRIMEIRO_QUADRO, 459000, gate);
}

int main(void) {
  SDL_Init(0);
  nv_tpk_video_registrar(abrir, hSem, hPausar, hBuscar, hInt, hJanela, hPos);
  nv_tpk_video_registrar_busca_geracao(hBuscarGer);
  nv_tpk_video_registrar_faixas(hEscolher);
  // Mesmo com busca recente, reabertura e busca pendente têm precedência.
  ok(video_tpk_mf_alvo(1, 21.0, 32000, 0, 459.0, 2.2, NULL) == 21.0, "prioridade da reabertura");
  ok(video_tpk_mf_alvo(0, 21.0, 32000, 0, 459.0, 2.2, NULL) == 32.0, "prioridade da busca pendente");
#ifdef NV_TPK40
  puts("modo,NV_TPK40");
  video_tpk_tizen_definir("4.0");
  casos(1);
#else
  puts("modo,NV_TPK");
  video_tpk_tizen_definir("10.0");
  casos(0);
  puts("modo,NV_TPK_65");
  video_tpk_tizen_definir("6.5");
  casos(1);
#endif
  printf("tpk_mkvfix_busca: %s\n", falhas ? "FAIL" : "ok");
  return falhas != 0;
}
