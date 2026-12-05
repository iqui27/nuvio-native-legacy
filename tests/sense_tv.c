// Testes unitarios da matriz passiva da TV e integracao com senseacao (Lote E).
#include "sensetv.h"
#include "senseacao.h"
#include "farolsonda.h"
#include "faroltexto.h"
#include "lembrete.h"
#include "rede.h"
#include "redesaude.h"
#include "sensesaude.h"
#include "video.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int stHdr = -1, stDv = -1, stHevc = -1, stAv1 = -1;
static int stTruehd = -1, stDts = -1, stDtshd = -1, stEac3 = -1, stAc3 = -1;
static int stVazao = 0;

static VideoDvFase stDvFase;
static const char *stDtsSaida = "";
static const char *stHdrWebos;
static int stAtmos = 0;
static int stDvStream = 0;
static int stVelBloq = 0;

static long stRamMb = 0;
static int stGpuNivel = -1;

static int stOffline = 0;
static RedeHost stHosts[4];
static int stNHosts = 0;
static FarolSonda stSonda;
static int stSondaPronta = 0;
static int stSondaIniciada = 0;
static int stSondaCancelada = 0;
static int stPlayerAberto = 0;
static int stPlayerMini = 0;

static SenseSaudeLinha stSaude[8];
static int stNSaude = 0;

static int stCurHdr = 0;
static int stCurPrio = 0;
static uint64_t stGeracao = 7;

static int stAplicarRet = 1;
static int stDesfazerRet = 1;
static int stAplicarChamadas = 0;
static int stDesfazerChamadas = 0;
static AjSensePacote stUltimoPacote;

static int stPerfil = 1;
static uint64_t stSessao = 1;

void stream_capacidades(int *hdr, int *dv, int *hevc, int *av1) {
  if (hdr) *hdr = stHdr;
  if (dv) *dv = stDv;
  if (hevc) *hevc = stHevc;
  if (av1) *av1 = stAv1;
}

void stream_audio_capacidades(int *truehd, int *dts, int *dtshd, int *eac3, int *ac3) {
  if (truehd) *truehd = stTruehd;
  if (dts) *dts = stDts;
  if (dtshd) *dtshd = stDtshd;
  if (eac3) *eac3 = stEac3;
  if (ac3) *ac3 = stAc3;
}

void stream_farol_fatos(int *a, int *b, int *c, int *d, int *e, int *f,
                        int *g, int *h, int *i, int *j, int *k, int *vazaoMbps) {
  if (a) *a = 0;
  if (b) *b = 0;
  if (c) *c = 0;
  if (d) *d = 0;
  if (e) *e = 0;
  if (f) *f = 0;
  if (g) *g = 0;
  if (h) *h = 0;
  if (i) *i = 0;
  if (j) *j = 0;
  if (k) *k = 0;
  if (vazaoMbps) *vazaoMbps = stVazao;
}

void video_dv_fase(VideoDvFase *f) { if (f) *f = stDvFase; }
const char *video_dts_saida(void) { return stDtsSaida; }
const char *video_webos_hdr_observado(void) { return stHdrWebos; }
int video_tem_atmos(void) { return stAtmos; }
int video_tem_dolby_vision(void) { return stDvStream; }
int video_velocidade_bloqueada(void) { return stVelBloq; }

void tex_orcamento_info(int *mb, long *memTotal, int *fixo, int *slots) {
  if (mb) *mb = 0;
  if (memTotal) *memTotal = stRamMb;
  if (fixo) *fixo = 0;
  if (slots) *slots = 0;
}

int gpun_nivel(void) { return stGpuNivel; }
int rede_saude_offline(void) { return stOffline; }

int rede_hosts_ler(RedeHost *dst, int max) {
  int n = stNHosts < max ? stNHosts : max;
  if (dst && n > 0) memcpy(dst, stHosts, sizeof stHosts[0] * (size_t)n);
  return n;
}

int farolsonda_iniciar(const char *u, const char *const *c) {
  (void)u;
  (void)c;
  stSondaIniciada++;
  return 1;
}

int farolsonda_estado(FarolSonda *out) {
  if (out) *out = stSonda;
  return stSondaPronta;
}

void farolsonda_cancelar(void) { stSondaCancelada++; }
int player_aberto(void) { return stPlayerAberto; }
int player_mini_ativo(void) { return stPlayerMini; }

int sensesaude_listar(SenseSaudeLinha *out, int max, unsigned *revisao) {
  int n = stNSaude < max ? stNSaude : max;
  if (out && n > 0) memcpy(out, stSaude, sizeof stSaude[0] * (size_t)n);
  if (revisao) *revisao = 1u;
  return n;
}

int ajustes_fonte_hdr(void) { return stCurHdr; }
int ajustes_fonte_prioridade(void) { return stCurPrio; }
uint64_t ajustes_sense_geracao(void) { return stGeracao; }

const char *ajustes_sense_op_rotulo(AjSenseOp op) {
  if (op == AJ_SENSE_OP_FONTE_HDR) return "HDR e Dolby Vision";
  if (op == AJ_SENSE_OP_FONTE_PRIORIDADE) return "A escolha automática prioriza";
  return "";
}

const char *ajustes_sense_op_valor_nome(AjSenseOp op, int idx) {
  if (op == AJ_SENSE_OP_FONTE_HDR) {
    static const char *const N[3] = { "Preferir", "Indiferente", "Evitar" };
    return (idx >= 0 && idx < 3) ? N[idx] : "";
  }
  if (op == AJ_SENSE_OP_FONTE_PRIORIDADE) {
    static const char *const P[4] = { "Equilíbrio", "Qualidade máxima", "Começar rápido", "Do addon" };
    return (idx >= 0 && idx < 4) ? P[idx] : "";
  }
  return "";
}

int ajustes_sense_aplicar(const AjSensePacote *p) {
  stAplicarChamadas++;
  if (p) stUltimoPacote = *p;
  if (stAplicarRet == 1) stGeracao++;
  return stAplicarRet;
}

int ajustes_sense_desfazer(const AjSensePacote *p) {
  stDesfazerChamadas++;
  if (p) stUltimoPacote = *p;
  if (stDesfazerRet == 1) stGeracao++;
  return stDesfazerRet;
}

int perfis_ativo(void) { return stPerfil; }
uint64_t nv_perfil_sessao_ler(void) { return stSessao; }

RedePararEstado rede_parar_trocar(int (*parar)(void *), void *u) {
  (void)parar;
  (void)u;
  return (RedePararEstado){ NULL, NULL, 0 };
}

int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido;
  if (resposta) memset(resposta, 0, sizeof *resposta);
  return 0;
}

void rede_resposta_limpar(RedeResposta *resposta) {
  if (!resposta) return;
  free(resposta->corpo);
  memset(resposta, 0, sizeof *resposta);
}

int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal;
  (void)ini;
  (void)titulo;
  return -1;
}

int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal;
  (void)nome;
  (void)titulo;
  (void)base;
  (void)ini;
  (void)fim;
  return 0;
}

static void resetarAmbiente(void) {
  stHdr = stDv = stHevc = stAv1 = -1;
  stTruehd = stDts = stDtshd = stEac3 = stAc3 = -1;
  stVazao = 0;
  memset(&stDvFase, 0, sizeof stDvFase);
  stDtsSaida = "";
  stHdrWebos = NULL;
  stAtmos = 0;
  stDvStream = 0;
  stVelBloq = 0;
  stRamMb = 0;
  stGpuNivel = -1;
  stOffline = 0;
  memset(stHosts, 0, sizeof stHosts);
  stNHosts = 0;
  memset(&stSonda, 0, sizeof stSonda);
  stSondaPronta = 0;
  stSondaIniciada = 0;
  stSondaCancelada = 0;
  stPlayerAberto = 0;
  stPlayerMini = 0;
  memset(stSaude, 0, sizeof stSaude);
  stNSaude = 0;
  stCurHdr = 0;
  stCurPrio = 0;
  stGeracao = 7;
  stAplicarRet = 1;
  stDesfazerRet = 1;
  stAplicarChamadas = 0;
  stDesfazerChamadas = 0;
  memset(&stUltimoPacote, 0, sizeof stUltimoPacote);
  stPerfil = 1;
  stSessao = 1;
}

static const SenseTvLinha *acharLinha(const SenseTvMatriz *m, SenseTvCategoria cat) {
  for (int i = 0; i < m->nLinhas; i++)
    if (m->linhas[i].cat == cat) return &m->linhas[i];
  return NULL;
}

static void testarRegrasMatriz(void) {
  SenseTvMatriz m;
  const SenseTvLinha *ln;

  // 1. Fonte anuncia DV (perfil 7) e stream tem Atmos isolado sem passthrough, mas painel diz HDR=0/DV=0.
  resetarAmbiente();
  stHdr = 0; stDv = 0; stHevc = 1; stAv1 = 0;
  stEac3 = 1; stAc3 = 1; stTruehd = 0; stDts = 0; stDtshd = 0;
  stDvFase.perfil = 7;
  stDvStream = 1;
  stAtmos = 1;
  stVelBloq = 0; // faixa do arquivo, sem evidencia de passthrough
  stRamMb = 2048;
  stGpuNivel = 0; // nivel 0 e um valor medido valido
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);

  ln = acharLinha(&m, SENSE_TV_CAT_HDR_DV);
  assert(ln && ln->estado == SENSE_TV_INDISPONIVEL);
  assert(ln->evidencia == SENSE_TV_EVID_BACKEND);

  ln = acharLinha(&m, SENSE_TV_CAT_DTS_ATMOS);
#ifdef NV_WEBOS
  assert(ln && ln->estado == SENSE_TV_NAO_MEDIDO);
#else
  assert(ln && ln->estado == SENSE_TV_INDISPONIVEL);
#endif
  assert(strstr(ln->valor, "Atmos") == NULL);

  ln = acharLinha(&m, SENSE_TV_CAT_RAM_GPU);
  assert(ln && ln->estado == SENSE_TV_CONFIRMADO);
  assert(strstr(ln->valor, "2048") && strstr(ln->valor, "0"));

  assert(m.pacote.n == 1);
  assert(m.pacote.itens[0].op == AJ_SENSE_OP_FONTE_HDR);
  assert(m.pacote.itens[0].antes == 0 && m.pacote.itens[0].depois == 2);

  // 2. HDR=-1/DV=-1 nao confirma nem propoe Evitar HDR mesmo se fonte tiver DV.
  stHdr = -1; stDv = -1;
  stTruehd = -1; stDts = -1; stDtshd = -1;
  stAtmos = 1; stVelBloq = 0;
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  ln = acharLinha(&m, SENSE_TV_CAT_HDR_DV);
  assert(ln && ln->estado == SENSE_TV_NAO_MEDIDO);
  ln = acharLinha(&m, SENSE_TV_CAT_DTS_ATMOS);
  assert(ln && ln->estado == SENSE_TV_NAO_MEDIDO);
  assert(m.pacote.n == 0);

  // 3. O webOS nao informa a saida interna; os sinais legados nao a provam.
  stVelBloq = 1;
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  ln = acharLinha(&m, SENSE_TV_CAT_DTS_ATMOS);
#ifdef NV_WEBOS
  assert(ln && ln->estado == SENSE_TV_NAO_MEDIDO);
  stDtsSaida = "DTS: preparing audio";
  stHdrWebos = "HDR10";
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  ln = acharLinha(&m, SENSE_TV_CAT_HDR_DV);
  assert(ln && ln->estado == SENSE_TV_CONFIRMADO && ln->evidencia == SENSE_TV_EVID_REPRODUCAO);
  assert(!strcmp(ln->valor, "HDR10") && !strcmp(ln->resultado, "Formato no player"));
  assert(m.pacote.n == 0);
  ln = acharLinha(&m, SENSE_TV_CAT_DTS_ATMOS);
  assert(ln && ln->estado == SENSE_TV_NAO_MEDIDO && !ln->valor[0]);
  ln = acharLinha(&m, SENSE_TV_CAT_AUDIO);
  assert(ln && ln->estado == SENSE_TV_NAO_MEDIDO);
#else
  assert(ln && ln->estado == SENSE_TV_CONFIRMADO && ln->evidencia == SENSE_TV_EVID_REPRODUCAO);

  stVelBloq = 0; stAtmos = 0; stDtsSaida = "AC3 5.1";
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  ln = acharLinha(&m, SENSE_TV_CAT_DTS_ATMOS);
  assert(ln && ln->estado == SENSE_TV_CONFIRMADO && ln->evidencia == SENSE_TV_EVID_CONVERSAO);
  assert(strcmp(ln->valor, "AC3 5.1") == 0);
#endif

  // 4. Guarda passiva de sonda/rede: sem vazamento de hostnames, ignora quando player aberto.
  resetarAmbiente();
  snprintf(stHosts[0].host, sizeof stHosts[0].host, "secret-debrid.example");
  stHosts[0].tipicoMs = 84;
  stNHosts = 1;
  stSondaPronta = 1;
  stSonda.ttfb_ms = 55;
  stSonda.cancelada = 0;
  stVazao = 62;
  stPlayerAberto = 1; // bloqueia sonda e vazao, mas latencia local medida passa sem expor host
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  ln = acharLinha(&m, SENSE_TV_CAT_REDE);
  assert(ln && ln->estado == SENSE_TV_CONFIRMADO);
  assert(strstr(ln->valor, "84 ms") != NULL);
  assert(strstr(ln->valor, "62 Mbps") == NULL);
  assert(strstr(ln->valor, "secret-debrid") == NULL);
  assert(strstr(ln->justificativa, "secret-debrid") == NULL);
  assert(stSondaIniciada == 0 && stSondaCancelada == 0);

  // 5. Limiar de add-ons lentos: >=2 medidos E >=50% lentos, apenas online e apenas quando != 2.
  resetarAmbiente();
  stSaude[0] = (SenseSaudeLinha){ .origem = SENSE_SAUDE_ADDON, .respostas = 4, .medianaMs = 2200, .estado = SENSE_SAUDE_LENTO };
  stNSaude = 1;
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  assert(m.pacote.n == 0); // apenas 1 medido -> nao propoe

  stSaude[1] = (SenseSaudeLinha){ .origem = SENSE_SAUDE_ADDON, .respostas = 5, .medianaMs = 150, .estado = SENSE_SAUDE_OK };
  stSaude[2] = (SenseSaudeLinha){ .origem = SENSE_SAUDE_ADDON, .respostas = 3, .medianaMs = 180, .estado = SENSE_SAUDE_OK };
  stNSaude = 3;
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  assert(m.addonsMedidos == 3 && m.addonsLentos == 1 && m.pacote.n == 0); // 1/3 < 50%

  stSaude[1].estado = SENSE_SAUDE_FORA; // agora 2/3 lentos >= 50%
  stOffline = 1; // offline bloqueia sugestao de prioridade
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  assert(m.offline == 1 && m.pacote.n == 0);

  stOffline = 0;
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  assert(m.pacote.n == 1 && m.pacote.itens[0].op == AJ_SENSE_OP_FONTE_PRIORIDADE);
  assert(m.pacote.itens[0].antes == 0 && m.pacote.itens[0].depois == 2);

  // Ja configurado no alvo -> 0 mudancas propostas
  stCurPrio = 2;
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  assert(m.pacote.n == 0);
}

static void testarFluxoSenseAcao(void) {
  SenseResposta r1, r2;
  char nome[64], res[64], val[128], just[160], prop[160];
  int est = 0;

  resetarAmbiente();
  senseacao_iniciar();
  stHdr = 0; stDv = 0; stHevc = 1; stAv1 = 1;
  stTruehd = 1; stDts = 0; stDtshd = 0; stEac3 = 1; stAc3 = 1;
  stRamMb = 2048; stGpuNivel = 1;
  stSaude[0] = (SenseSaudeLinha){ .origem = SENSE_SAUDE_ADDON, .respostas = 4, .medianaMs = 2400, .estado = SENSE_SAUDE_LENTO };
  stSaude[1] = (SenseSaudeLinha){ .origem = SENSE_SAUDE_ADDON, .respostas = 2, .medianaMs = 2100, .estado = SENSE_SAUDE_LENTO };
  stNSaude = 2;

  // Mesma matriz pelas tres entradas: "avaliar minha TV", "testar formatos" e pedido local da Ilha.
  assert(senseacao_pedir("avaliar minha TV") > 0);
  assert(senseacao_estado(&r1) == SENSE_EST_PRONTO);
  assert(r1.nBlocos == 1 && r1.blocos[0].tipo == SENSE_B_TV);
  assert(senseacao_tv_ativo() == 1);
  assert(senseacao_tv_aplicado() == 0);
  assert(stAplicarChamadas == 0);
  assert(senseacao_pagina_total() == 2 && senseacao_pagina_atual() == 0);
  assert(senseacao_tv_linha_n() == 4);
  assert(senseacao_tv_proposta_n() == 2);
  assert(senseacao_tv_proposta_linha(0, prop, sizeof prop) && strstr(prop, "Evitar") != NULL);

  assert(senseacao_pedir("testar formatos") > 0);
  assert(senseacao_estado(&r2) == SENSE_EST_PRONTO);
  assert(r2.nBlocos == 1 && r2.blocos[0].tipo == SENSE_B_TV);
  assert(strcmp(r1.blocos[0].fatos[0][1], r2.blocos[0].fatos[0][1]) == 0);
  assert(stAplicarChamadas == 0);

  assert(senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_AVALIAR_TV }) > 0);
  assert(senseacao_estado(&r2) == SENSE_EST_PRONTO);
  assert(stAplicarChamadas == 0);

  // Paginar nunca aplica nem muta estado
  assert(senseacao_pagina_mover(1) == 1);
  assert(senseacao_pagina_atual() == 1);
  assert(senseacao_tv_linha_n() == 3);
  assert(senseacao_tv_linha(2, nome, sizeof nome, res, sizeof res, val, sizeof val, just, sizeof just, &est) == 1);
  assert(strstr(val, "2/2") != NULL);
  assert(stAplicarChamadas == 0 && senseacao_tv_aplicado() == 0);

  // Aplicar explicito -> sucesso -> Desfazer falha I/O preserva undo -> retry OK
  assert(senseacao_tv_aplicar() == 1);
  assert(stAplicarChamadas == 1 && senseacao_tv_aplicado() == 1);
  assert(senseacao_estado(&r2) == SENSE_EST_PRONTO);
  assert(r2.blocos[0].acaoExecutada == 1);

  stDesfazerRet = 0; // falha de gravacao
  assert(senseacao_tv_desfazer_tudo() == 0);
  assert(senseacao_tv_aplicado() == 1); // preservado para tentar de novo
  assert(senseacao_estado(&r2) == SENSE_EST_PRONTO);
  assert(strcmp(r2.blocos[0].corpo, FT_SENSE_FALHA_GRAVAR) == 0);

  stDesfazerRet = 1;
  assert(senseacao_tv_desfazer_tudo() == 1);
  assert(senseacao_tv_aplicado() == 0);
  assert(stDesfazerChamadas == 2);

  // Conflito no undo (-1) exibe FT_SENSE_TV_CONFLITO
  assert(senseacao_tv_aplicar() == 1);
  assert(senseacao_tv_aplicado() == 1);
  stDesfazerRet = -1;
  assert(senseacao_tv_desfazer_tudo() == -1);
  assert(senseacao_estado(&r2) == SENSE_EST_PRONTO);
  assert(strcmp(r2.blocos[0].corpo, FT_SENSE_TV_CONFLITO) == 0);

  // Mudanca de perfil descarta fluxo TV ativo
  stPerfil = 2;
  assert(senseacao_tv_ativo() == 0);
  assert(senseacao_tv_proposta_n() == 0);
  senseacao_encerrar();
}

int main(void) {
  testarRegrasMatriz();
  testarFluxoSenseAcao();
  printf("sense_tv (matriz+acao): tudo ok\n");
  return 0;
}
