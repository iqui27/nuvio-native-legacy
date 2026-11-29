#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "farolconserto.h"
#include "farolacao_fonte.h"
#include "farolanel.h"
#include "farolregra.h"
#include "faroltexto.h"

void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; }
void farol_registrar_consertou(int acao, int acoes) { (void)acao; (void)acoes; }
int fontefiltro_config_validar(const FonteFiltroConfig *c) { (void)c; return 1; }
void fontefalha_filtro(FonteFiltroConfig *c) { memset(c, 0, sizeof *c); }
int fontefalha_filtro_definir(const FonteFiltroConfig *c) { (void)c; return 1; }
int stream_farol_fontes(FarolFonteLinha *d, int m, unsigned *g) {
  (void)d; (void)m; if (g) *g = 0; return 0;
}
int stream_farol_trocar(int i, unsigned g) { (void)i; (void)g; return 0; }
const char *i18n(const char *s) { return s; }
void ilhaacao_feita(const void *a) { (void)a; }

static uint32_t gAgora = 1000;
static uint32_t relogioTeste(void) { return gAgora; }

static void testa_acao_automatica_e_frases(void) {
  assert(farol_conserto_acao_automatica(FAROL_A_PROXIMA_FONTE) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_FONTE_SEM_DV) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_FONTE_SEM_DTS) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_FONTE_MENOR) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_FONTE_OUTRO_FORMATO) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_CONVERTER_AUDIO) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_TROCAR_FAIXA) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_ALIVIAR_REABRIR) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_RECONECTAR_REDE) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_LIMPAR_CACHE) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_BUFFER_MAIOR) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_DESLIGAR_HDR) == 1);
  assert(farol_conserto_acao_automatica(FAROL_A_ISOLAR_ADDON) == 1);

  assert(farol_conserto_acao_automatica(FAROL_A_NENHUMA) == 0);
  assert(farol_conserto_acao_automatica(FAROL_A_ABRIR_DEBRID) == 0);
  assert(farol_conserto_acao_automatica(FAROL_A_RECONECTAR_DEBRID) == 0);
  assert(farol_conserto_acao_automatica(FAROL_A_PLAYER_EXTERNO) == 0);
  assert(farol_conserto_acao_automatica(FAROL_A_ABRIR_FONTES) == 0);
  assert(farol_conserto_acao_automatica(FAROL_A_ENVIAR_REGISTRO) == 0);
  assert(farol_conserto_acao_automatica(FAROL_A_TENTAR_DE_NOVO) == 0);

  assert(strcmp(farol_conserto_frase_acao(FAROL_A_FONTE_OUTRO_FORMATO),
                FT_SENSE_AUTO_OUTRO_FORMATO) == 0);
  assert(strcmp(farol_conserto_frase_acao(FAROL_A_BUFFER_MAIOR),
                FT_SENSE_AUTO_BUFFER) == 0);
  assert(strcmp(farol_conserto_frase_acao(FAROL_A_DESLIGAR_HDR),
                FT_SENSE_AUTO_HDR) == 0);
  assert(strcmp(farol_conserto_frase_acao(FAROL_A_CONVERTER_AUDIO),
                FT_SENSE_AUTO_AUDIO) == 0);
  assert(strcmp(farol_conserto_frase_acao(FAROL_A_ISOLAR_ADDON),
                FT_SENSE_AUTO_ADDON) == 0);
}

static void testa_bypass_outro_formato(void) {
  assert(farolacao_fonte_acao_valida(FAROL_A_FONTE_OUTRO_FORMATO) == 1);

  FarolFonteLinha linhas[4];
  memset(linhas, 0, sizeof linhas);

  // Atual: 4K DV HEVC MKV
  linhas[0].indice = 0;
  linhas[0].altura = 2160;
  linhas[0].atual = 1;
  linhas[0].ok = 0;
  linhas[0].dv = 1;
  linhas[0].hevc = 1;
  linhas[0].mkv = 1;

  // Candidata 1: mesmo formato pesado (DV HEVC MKV)
  linhas[1].indice = 1;
  linhas[1].altura = 2160;
  linhas[1].ok = 1;
  linhas[1].dv = 1;
  linhas[1].hevc = 1;
  linhas[1].mkv = 1;

  // Candidata 2: HEVC MP4 sem DV (melhorou DV e MKV, mas ainda HEVC)
  linhas[2].indice = 2;
  linhas[2].altura = 1080;
  linhas[2].ok = 1;
  linhas[2].hevc = 1;

  // Candidata 3: H264 MP4 SDR (evita todos os flags pesados)
  linhas[3].indice = 3;
  linhas[3].altura = 1080;
  linhas[3].ok = 1;

  unsigned gen = 7u;
  int pick1 = farolacao_fonte_escolher(FAROL_A_FONTE_OUTRO_FORMATO, linhas, 4, gen);
  assert(pick1 == 3);

  farolacao_fonte_tentada_marcar(gen, 3);
  int pick2 = farolacao_fonte_escolher(FAROL_A_FONTE_OUTRO_FORMATO, linhas, 4, gen);
  assert(pick2 == 2);

  farolacao_fonte_tentada_marcar(gen, 2);
  // Mesmo sem formato distinto, cai para candidata 1 nao tentada em vez de travar.
  int pick3 = farolacao_fonte_escolher(FAROL_A_FONTE_OUTRO_FORMATO, linhas, 4, gen);
  assert(pick3 == 1);

  farolacao_fonte_tentada_marcar(gen, 1);
  assert(farolacao_fonte_escolher(FAROL_A_FONTE_OUTRO_FORMATO, linhas, 4, gen) == -1);
}

static void testa_loop_conserto(void) {
  farolanel_relogio(relogioTeste);
  farolanel_zerar();
  gAgora = 10000;

  FarolConserto c;
  memset(&c, 0, sizeof c);
  assert(farol_conserto_iniciar(&c, FAROL_A_FONTE_OUTRO_FORMATO,
                                FAROL_A_BUFFER_MAIOR, gAgora,
                                farolanel_seq()) == 1);
  assert(farol_conserto_estado(&c) == FCS_OBSERVANDO);

  // Acao 1 falha -> dispara alternativa (A_BUFFER_MAIOR).
  gAgora += 500;
  farol_ev(FM_PLAYER, FE_ERRO_FONTE, 2, 0, 0, "codec");
  int passo = farol_conserto_passo(&c, gAgora);
  assert(passo == FCP_EXECUTAR_ALT);
  assert(farol_conserto_acao(&c) == FAROL_A_BUFFER_MAIOR);

  // Alternativa abre e anda por > 5 s -> FCP_CONSERTOU.
  gAgora += 400;
  farol_ev(FM_PLAYER, FE_PRONTO, 0, 0, 0, "ok");
  gAgora += FAROL_CONSERTO_ANDANDO_MS + 100;
  passo = farol_conserto_passo(&c, gAgora);
  assert(passo == FCP_CONSERTOU);
  assert(strcmp(farol_conserto_frase_acao(farol_conserto_acao(&c)),
                FT_SENSE_AUTO_BUFFER) == 0);

  // Nova falha sem alternativa que tambem falha -> FCP_ESCALAR.
  memset(&c, 0, sizeof c);
  gAgora += 1000;
  assert(farol_conserto_iniciar(&c, FAROL_A_DESLIGAR_HDR, FAROL_A_NENHUMA,
                                gAgora, farolanel_seq()) == 1);
  gAgora += 500;
  farol_ev(FM_PLAYER, FE_ERRO_FONTE, 2, 0, 0, "hdr");
  passo = farol_conserto_passo(&c, gAgora);
  assert(passo == FCP_ESCALAR);
}

int main(void) {
  testa_acao_automatica_e_frases();
  testa_bypass_outro_formato();
  testa_loop_conserto();
  printf("farol_autoheal: ok\n");
  return 0;
}
