#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <SDL.h>
#include <string.h>
// Os tons do aviso: o trecho extraido usa os de player.h, que nao cabe aqui.
enum { PLR_TOM_INFO = 0, PLR_TOM_LIMITE, PLR_TOM_NOVO, PLR_TOM_FALHA, PLR_TOM_FEITO };

#include "farolconserto.h"
#include "farolacao_fonte.h"
#include "farolanel.h"
#include "farolregra.h"
#include "farol.h"
#include "resolverregra.h"
#include "faroltexto.h"
#include "fontefalha.h"
#include "player_recuperacao.h"
#include "playmotivo.h"
static PlayMotivo ultimoMotivoPlay;
static int folhasPlay;
static void player_inicio_motivo(PlayMotivo m) { ultimoMotivoPlay = m; }
static void player_inicio_folha(void) { folhasPlay++; }
static int stream_n(void) { return 4; }
void stream_filtro_atualizar(void) {}

void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; }
void farol_registrar_consertou(int acao) { farol_ev(FM_FAROL, FE_FAROL_CONSERTOU, 0, acao, 1, NULL); }
int fontefiltro_config_validar(const FonteFiltroConfig *c) { (void)c; return 1; }
void fontefalha_filtro(FonteFiltroConfig *c) { memset(c, 0, sizeof *c); }
int fontefalha_filtro_definir(const FonteFiltroConfig *c) { (void)c; return 1; }
static unsigned geracaoFonte;
static int fonteTrocada;
int stream_farol_fontes(FarolFonteLinha *d, int m, unsigned *g) {
  if (!geracaoFonte) return 0;
  assert(m >= 2);
  *g = geracaoFonte;
  d[0] = (FarolFonteLinha){ .indice = 1, .atual = 1 };
  d[1] = (FarolFonteLinha){ .indice = 0, .ok = 1 };
  return 2;
}
static int semContinuidade;
int stream_farol_fontes_auto(FarolFonteLinha *d, int m, unsigned *g, int nivel) {
  (void)nivel;
  return semContinuidade ? 0 : stream_farol_fontes(d, m, g);
}
int stream_farol_trocar(int i, unsigned g) {
  assert(i == 0 && g == geracaoFonte);
  fonteTrocada = 1;
  return 1;
}
const char *i18n(const char *s) { return s; }
void ilhaacao_feita(const void *a) { (void)a; }

static uint32_t gAgora = 1000;
static Uint32 fonteVODDesde;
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
  assert(farol_conserto_acao_automatica(FAROL_A_DESLIGAR_HDR) == 0);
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
  int passo = farol_conserto_passo(&c, gAgora, -1.0);
  assert(passo == FCP_EXECUTAR_ALT);
  assert(farol_conserto_acao(&c) == FAROL_A_BUFFER_MAIOR);

  // Alternativa abre e anda por > 5 s -> FCP_CONSERTOU.
  gAgora += 400;
  farol_ev(FM_PLAYER, FE_PRONTO, 0, 0, 0, "ok");
  assert(farol_conserto_passo(&c, gAgora, 42.25) == FCP_NADA);
  gAgora += FAROL_CONSERTO_ANDANDO_MS + 100;
  passo = farol_conserto_passo(&c, gAgora, 47.25);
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
  passo = farol_conserto_passo(&c, gAgora, -1.0);
  assert(passo == FCP_ESCALAR);
}

// Dispatch real de app.c, com o pipeline e os executores como fronteiras.
static int videoAtivo, nParadas, trocas, acaoPrincipal, acaoAlternativa;
static PlrRecuperacao esperaTV;
static int avisos;
static PlrRecuperacao player_recuperacao_automatica(void) {
  plr_recuperacao_esperar(&esperaTV, gAgora, 0);
  return esperaTV;
}
static void player_recuperacao_restaurar(PlrRecuperacao estado) { esperaTV = estado; }
static double fonteFalhaPos, videoAmostra = 42.0, posAberta;
static int fonteVODAutomatica, folhaParaTocar, aguardandoFonte;
static int playerAberto = 1, playerMini, falhaVODOrientada;
static FarolRegra regra;
static FarolVeredito veredito = { .regra = &regra };

Uint32 SDL_GetTicks(void) { return gAgora; }
static int stream_atual(void) { return 0; }
typedef struct { int foraCache, cacheNativo; } Stream;
static Stream fonteAtual;
static const Stream *stream_item(int i) { return i == 0 ? &fonteAtual : NULL; }
static int video_pronto(void) { return videoAtivo; }
static int decoderFalhou, playerFalhou;
static int video_falhou(void) { return decoderFalhou; }
static int player_fonte_falhou(void) { return playerFalhou; }
static int fonteVODRetentou, reconectando, folhaAberta, guiaAberto, nGuias;
static int fonteVODTentativas, fonteFalhaAutoHealMotivo, fonteEscolhida, listaParcial, bloqueada;
static int fonteEsgotadaMotivo, semInternet, errosGenericos;
static const char *erroTitulo = "";
static int rede_saude_offline(void) { return semInternet; }
static unsigned stream_lista_geracao(void) { return geracaoFonte; }
static int addons_busca_parcial(void) { return listaParcial; }
static int stream_regra_bloqueou(void) { return bloqueada; }
static double pontoAntesDeParar;
static double pendente = -1.0;
static double player_retomada_fonte_pendente(void) { return pendente; }
static struct { int fase; } tbRec;
static enum { PREPARO_LIVRE, PREPARO_ESPERANDO } vodPreparo;
static int video_reconectando(void) { return reconectando; }
static int stream_folha_aberta(void) { return folhaAberta; }
static int addonguia_aberto(void) { return guiaAberto; }
static void addonguia_falha(void) { nGuias++; }
static void player_definir_retomada_fonte(double pos) {
  assert(videoAtivo);
  pontoAntesDeParar = pos;
}
static void player_definir_fonte(const char *url) {
  assert(!videoAtivo && !strcmp(url, "fixture://fonte-a"));
  videoAtivo = 1;
}
static double video_pos(void) { return videoAtivo ? videoAmostra : -1.0; }
static double video_pos_amostra(Uint64 *ms) { (void)ms; return videoAmostra; }
static int video_tocando(void) { return videoAtivo; }
static double player_posicao_seg(void) { return 17.0; }
static int player_aberto(void) { return playerAberto; }
static int player_mini_ativo(void) { return playerMini; }
static int player_retido(void) { return 0; }
static const char *player_id_canal(void) { return ""; }
static int player_indice(void) { return 7; }
static int player_quer_sair(void) { return 0; }
static void player_registrar_erro_farol_silencioso(void) {}
static void player_limpar_erro_fonte(void) {}
static void player_voltar_a_esperar(void) { nParadas++; videoAtivo = 0; }
static void tocarFonteInterno(int i, int manual, int reabrir, double pos) {
  assert(i == 0 && (manual == 2 || (manual == 0 && reabrir)));
  esperaTV = (PlrRecuperacao){0}; // player_abrir zera o estado da sessao
  posAberta = pos;
  videoAtivo = 1;
}
static void __attribute__((unused)) tocarFonteEscolhida(int i, int manual) {
  tocarFonteInterno(i, manual, 0, -1.0);
}
static int vigias, reaberturaPendente;
static int temLinkNovo, recuperacoes, provouTocar;
static const char *video_erro_texto(void) { return ""; }
static int fonteProvouTocar(void) { return provouTocar; }
static int tbRecuperarComecar(int manual, const char *porque) {
  assert(manual == 1 && porque && !tbRec.fase);
  if (!temLinkNovo) return 0;
  recuperacoes++; temLinkNovo = 0;   // o mesmo arquivo so e refeito uma vez
  return tbRec.fase = 1;
}
static int stream_farol_troca_pendente(void) { return fonteTrocada; }
static int farolacao_rede_reabertura_pendente(void) { return reaberturaPendente; }
static void vigiarTravadaGuardada(void) { vigias++; }
static void tentarProximaFonteVOD(void) { vigias++; }
static int stream_farol_troca_escolheu(int *i) {
  *i = 0;
  return fonteTrocada;
}
void farol_fatos_ler(FarolFatos *f) { memset(f, 0, sizeof *f); }
static int farolacao_audio_executar(int a, const FarolFatos *f) {
  (void)f;
  if (a != FAROL_A_TROCAR_FAIXA) return 0;
  assert(videoAtivo);
  trocas++;
  return 1;
}
static int farolacao_rede_acao_valida(int a) { return a == FAROL_A_LIMPAR_CACHE; }
static int farolacao_rede_executar(int a, int persistir) { (void)a; (void)persistir; return 1; }
static int farolacao_rede_buffer_maior_ativo(void) { return 0; }
enum { FAAD_OK = 1 };
static int isolavel, buscas;
static int farolacao_addon_isolar_lento(void) { return isolavel; }
static void buscarParaPlayerModo(int m) { (void)m; buscas++; }
static const char *erroDica;
static void player_erro_fonte_motivo(const char *a, const char *b) { erroTitulo = a; erroDica = b; }
static int foraDoCache;
static int debrid_fora_de_cache(void) { return foraDoCache; }
static void player_erro_fonte(void) { errosGenericos++; }
static void nomeParaFolha(void) {}
static void stream_folha_abrir(void) {}
static void stream_folha_contexto(const char *t) { (void)t; }
static void player_toast_ex(const char *a, Uint32 ms, const char *b, int c) {
  (void)a; (void)ms; (void)b; (void)c; avisos++;
}
static int farolilha_conserto(int a, int b) { (void)a; (void)b; return 1; }
int farol_julgar(int s) { (void)s; regra.acao = acaoPrincipal; regra.acaoAlt = acaoAlternativa; return 1; }
const FarolVeredito *farol_veredito(void) { return &veredito; }

// So resta outro corte: a decisao real esta em fontefalha_playback.
enum { OUTRO_CORTE_PERGUNTAR = 0, OUTRO_CORTE_AUTOMATICO, OUTRO_CORTE_MANUAL };
static int outroCorteResolvido, cabeCorte, corteAjuste, corteAvisos, perguntas;
static int resolverOutroCorte(int motivo) {
  assert(motivo);
  if (!cabeCorte) return 0;
  perguntas++;
  return outroCorteResolvido = 1;
}
static int ajustes_outro_corte(void) { return corteAjuste; }
static int stream_troca_de_corte(int origem, int destino) { (void)origem; (void)destino; return cabeCorte; }
static void avisarOutroCorte(void) { corteAvisos++; }

#include "autoheal_app.inc"

static void testa_continuidade_vod(void) {
  videoAtivo = 1;
  fonteFalhaPos = 1122.5;
  videoAmostra = 0.0;
  gAgora = 1000;
  retentarFonteTocada("fixture://fonte-a");
  assert(fonteVODRetentou && pontoAntesDeParar == 1122.5 && fonteVODDesde == gAgora);
  // Nenhum quadro valido entre a reabertura e a troca pelo Sense.
  playerFalhou = fonteTrocada = 1;
  despacharTrocaFonte();
  assert(posAberta == 1122.5);
  videoAmostra = 1123.25;
  retentarFonteTocada("fixture://fonte-a");
  assert(pontoAntesDeParar == 1123.25 && fonteFalhaPos == 1123.25);
  aguardandoFonte = 2; orientarFalhaVOD(); aguardandoFonte = 0;
  reconectando = 1; orientarFalhaVOD(); reconectando = 0;
  tbRec.fase = 1; orientarFalhaVOD(); tbRec.fase = 0;
  vodPreparo = PREPARO_ESPERANDO; orientarFalhaVOD(); vodPreparo = PREPARO_LIVRE;
  assert(farol_conserto_iniciar(&senseConserto, FAROL_A_TROCAR_FAIXA, FAROL_A_NENHUMA, gAgora, farolanel_seq()));
  orientarFalhaVOD(); senseCancelarConserto();
  assert(!nGuias);
  // Nem empilhar o guia sobre Fontes, nem faze-lo aparecer ao fechar a folha.
  folhaAberta = 1; orientarFalhaVOD(); folhaAberta = 0; orientarFalhaVOD();
  assert(!nGuias);
  playerFalhou = 0; orientarFalhaVOD();
  playerFalhou = 1; orientarFalhaVOD(); orientarFalhaVOD();
  assert(nGuias == 1);
  // Voltar do PiP com o mesmo erro nao abre o guia uma segunda vez.
  playerAberto = 0; playerMini = 1; orientarFalhaVOD();
  playerAberto = 1; playerMini = 0; orientarFalhaVOD();
  assert(nGuias == 1);
  playerFalhou = 0; orientarFalhaVOD();
  fonteFalhaPos = -1.0; fonteVODRetentou = 0;
}

static void testa_despacho_app(void) {
  farolanel_zerar();
  gAgora += 1000;
  esperaTV = (PlrRecuperacao){ .tocou = 1 };
  Uint32 iniciou = gAgora;
  avisos = 0;
  videoAtivo = 1;
  acaoPrincipal = FAROL_A_LIMPAR_CACHE;
  acaoAlternativa = FAROL_A_TROCAR_FAIXA;
  assert(senseTentarAutoHeal(1));
  assert(nParadas == 1 && videoAtivo);
  assert(!avisos && esperaTV.ativa && esperaTV.desde == iniciou);

  farol_ev(FM_PLAYER, FE_ERRO_FONTE, 2, 0, 0, "codec");
  senseAvancarConserto(++gAgora);
  assert(trocas == 1 && nParadas == 1 && videoAtivo);
  assert(!avisos && esperaTV.desde == iniciou);
  uint64_t seq = farolanel_seq();
  videoAmostra += 0.25;
  senseAvancarConserto(++gAgora);
  assert(farolanel_seq() == seq);  // O pipeline não abriu uma nova fonte.
  for (int i = 0; i < 4; i++) {
    videoAmostra += 1.0;
    senseAvancarConserto(gAgora += 1000);
  }
  assert(farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO);
  videoAmostra += 1.0;
  senseAvancarConserto(gAgora += 1000);
  assert(farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
  assert(!avisos && !senseEspera.ativa);

  esperaTV = (PlrRecuperacao){0};
  acaoPrincipal = FAROL_A_TROCAR_FAIXA;
  acaoAlternativa = FAROL_A_LIMPAR_CACHE;
  assert(senseTentarAutoHeal(1));
  assert(avisos == 1);
  assert(trocas == 2 && nParadas == 1 && videoAtivo);
  farol_ev(FM_PLAYER, FE_ERRO_FONTE, 2, 0, 0, "codec");
  senseAvancarConserto(++gAgora);
  assert(nParadas == 2 && videoAtivo);
  assert(avisos == 2);
  senseCancelarConserto();
}

static void testa_troca_fonte_retoma_posicao(void) {
  videoAmostra = 42.25;
  videoAtivo = fonteTrocada = 1;
  despacharTrocaFonte();
  assert(posAberta == 42.25);
  // The decoder can still report ready while resetting its clock on error.
  fonteFalhaPos = 1122.5;
  decoderFalhou = 1;
  const double reset[] = {0.0, 0.2, -1.0, NAN, INFINITY};
  for (unsigned i = 0; i < sizeof reset / sizeof reset[0]; i++) {
    videoAmostra = reset[i];
    videoAtivo = fonteTrocada = 1;
    despacharTrocaFonte();
    assert(posAberta == 1122.5);
  }
  decoderFalhou = 0; playerFalhou = 1;
  videoAmostra = 0.0;
  assert(farolPosicaoRetomada() == 1122.5);
  playerFalhou = 0;  // A healthy seek to the start must win over the old frame.
  assert(farolPosicaoRetomada() == 0.0);
  pendente = 1122.5; videoAmostra = 0.2;
  assert(farolPosicaoRetomada() == 1122.5);
  pendente = -1.0;
  assert(farolPosicaoRetomada() == 0.2);
  fonteFalhaPos = videoAmostra = 0.0;
  videoAtivo = fonteTrocada = 1;
  despacharTrocaFonte();
  assert(posAberta == 0.0);
  fonteFalhaPos = -1.0;
  fonteTrocada = 0;
}

static void testa_faixa_parada_vence(void) {
  videoAmostra = 42.0;
  videoAtivo = 1;
  acaoPrincipal = FAROL_A_TROCAR_FAIXA;
  acaoAlternativa = FAROL_A_NENHUMA;
  assert(senseTentarAutoHeal(1));
  farol_ev(FM_PLAYER, FE_PRONTO, 0, 0, 0, "ok");
  videoAmostra = 42.25;
  senseAvancarConserto(++gAgora);
  for (int i = 0; i < 6; i++) senseAvancarConserto(gAgora += 1000);
  assert(farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO);
  senseAvancarConserto(gAgora += FAROL_CONSERTO_PRAZO_MS);
  assert(folhaParaTocar == 1 && farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
}

static void testa_troca_fonte_observa_posicao(void) {
  for (int avanca = 0; avanca <= 1; avanca++) {
    farolanel_zerar();
    folhaParaTocar = 0;
    videoAmostra = 42.25;
    videoAtivo = 1;
    geracaoFonte = 8 + (unsigned)avanca;
    acaoPrincipal = FAROL_A_PROXIMA_FONTE;
    acaoAlternativa = FAROL_A_NENHUMA;
    assert(senseTentarAutoHeal(1));
    despacharTrocaFonte();
    fonteTrocada = 0;
    assert(posAberta == 42.25);
    farol_ev(FM_PLAYER, FE_PRONTO, 0, 0, 0, NULL);
    senseAvancarConserto(gAgora);
    uint64_t seq = farolanel_seq();
    for (int i = 0; i < 5; i++) {
      if (avanca) videoAmostra += 1.0;
      senseAvancarConserto(gAgora += 1000);
    }
    if (avanca) {
      assert(farolanel_seq() == seq + 1);
      assert(farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
      assert(!folhaParaTocar);
    } else {
      assert(farolanel_seq() == seq);
      assert(farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO);
      gAgora += 3000;
      farol_ev(FM_PLAYER, FE_PARADO, 1, 8000, 0, NULL);
      senseAvancarConserto(gAgora);
      assert(folhaParaTocar && farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
    }
  }
}

static void testa_autoheal_apos_exaurir_fontes(void) {
  farolanel_zerar();
  videoAmostra = 42.0;
  videoAtivo = 1;
  aguardandoFonte = 2;
  fonteVODDesde = 1;
  gAgora = 50000;
  geracaoFonte = 10;
  esperaTV = (PlrRecuperacao){ .tocou = 1, .ativa = 1, .desde = gAgora - 899u };
  avisos = 0;
  fonteTrocada = 0;
  acaoPrincipal = FAROL_A_PROXIMA_FONTE;
  acaoAlternativa = FAROL_A_NENHUMA;
  int paradasAntes = nParadas;

  assert(!senseTentarAutoHealEsgotamento(FONTEFALHA_ESPERAR, 1));
  assert(aguardandoFonte == 2 && !fonteTrocada && nParadas == paradasAntes && fonteVODDesde == 1);
  playerAberto = 0;
  assert(!senseTentarAutoHealEsgotamento(FONTEFALHA_FIM, 1));
  assert(aguardandoFonte == 2 && !fonteTrocada && nParadas == paradasAntes && fonteVODDesde == 1);
  playerAberto = 1;
  assert(senseTentarAutoHealEsgotamento(FONTEFALHA_FIM, 1));
  assert(aguardandoFonte == 0 && fonteTrocada && fonteVODDesde == gAgora);
  // O vigia roda entre o reparo e a troca, no mesmo quadro. Uma conferencia
  // nova aqui prendia a troca e abria a folha sobre o filme.
  vigias = 0;
  vigiarQuadro(0);
  assert(!vigias);
  despacharTrocaFonte();
  fonteTrocada = 0;
  vigiarQuadro(1);
  assert(!vigias);
  reaberturaPendente = 1; vigiarQuadro(0);
  assert(!vigias);
  reaberturaPendente = 0; vigiarQuadro(0);
  assert(vigias == 2);
  assert(nParadas == paradasAntes + 1 && videoAtivo && posAberta == 42.0);
  assert(!avisos && !plr_recuperacao_mostrar(esperaTV, gAgora));
  assert(plr_recuperacao_mostrar(esperaTV, gAgora + 1u));
  esperaTV = (PlrRecuperacao){0};

  senseCancelarConserto();
  aguardandoFonte = 0;
  geracaoFonte = 0;
  fonteTrocada = 0;
}

static void testa_esgotamento_da_verificacao_vod(void) {
  farolanel_zerar();
  geracaoFonte = 17;
  aguardandoFonte = 2;
  fonteVODTentativas = 1;
  acaoPrincipal = FAROL_A_PROXIMA_FONTE;
  acaoAlternativa = FAROL_A_NENHUMA;
  fonteFalhaAutoHealMotivo = 1;
  concluirProximaVOD(-1, 3, geracaoFonte - 1);
  assert(!fonteTrocada && fonteVODTentativas == 1 && fonteEscolhida == -1);
  assert(!fonteFalhaAutoHealMotivo);
  fonteFalhaAutoHealMotivo = 1;
  concluirProximaVOD(1, 2, geracaoFonte);
  assert(!fonteTrocada && fonteEscolhida == 1 && fonteVODTentativas == 2);
  concluirProximaVOD(-1, 1, geracaoFonte); // Pedido explicito, sem falha.
  assert(!fonteTrocada && aguardandoFonte == 2);
  int *impede[] = { &listaParcial, &bloqueada, &folhaAberta };
  for (unsigned i = 0; i < sizeof impede / sizeof impede[0]; i++) {
    *impede[i] = fonteFalhaAutoHealMotivo = 1;
    concluirProximaVOD(-1, 1, geracaoFonte);
    assert(!fonteTrocada && aguardandoFonte == 2 && !fonteFalhaAutoHealMotivo);
    *impede[i] = 0;
  }
  // Parou antes da conferencia. O ultimo quadro da fonte A continua valido.
  videoAtivo = 0; fonteFalhaPos = 1122.5; gAgora = 0;
  fonteFalhaAutoHealMotivo = 1;
  concluirProximaVOD(-1, 1, geracaoFonte);
  assert(fonteTrocada && !aguardandoFonte && !fonteFalhaAutoHealMotivo);
  assert(fonteVODDesde && gAgora - fonteVODDesde == 1);
  despacharTrocaFonte();
  assert(videoAtivo && posAberta == 1122.5);
  senseCancelarConserto();
}

static void testa_causa_da_fila_esgotada(void) {
  farolanel_zerar();
  geracaoFonte = 23;
  // O Sense nao assumiu (player fechado): a causa fica para o cartao.
  playerAberto = 0; aguardandoFonte = 2;
  fonteEsgotadaMotivo = 0; fonteFalhaAutoHealMotivo = 2;
  concluirProximaVOD(-1, 1, geracaoFonte);
  assert(fonteEsgotadaMotivo == 2 && aguardandoFonte == 2);
  // Lista trocada, parcial, regra, folha aberta, pedido manual ou candidata
  // encontrada nao herdam motivo.
  fonteEsgotadaMotivo = 0; fonteFalhaAutoHealMotivo = 2;
  concluirProximaVOD(-1, 1, geracaoFonte - 1);
  assert(!fonteEsgotadaMotivo);
  int *impede[] = { &listaParcial, &bloqueada, &folhaAberta };
  for (unsigned i = 0; i < sizeof impede / sizeof impede[0]; i++) {
    *impede[i] = 1; fonteFalhaAutoHealMotivo = 2;
    concluirProximaVOD(-1, 1, geracaoFonte);
    assert(!fonteEsgotadaMotivo);
    *impede[i] = 0;
  }
  concluirProximaVOD(-1, 1, geracaoFonte);
  assert(!fonteEsgotadaMotivo);
  fonteFalhaAutoHealMotivo = 2;
  concluirProximaVOD(1, 1, geracaoFonte);
  assert(!fonteEsgotadaMotivo);
  // O Sense assumiu: nada de cartao por cima do conserto.
  playerAberto = 1; videoAtivo = 1; aguardandoFonte = 2;
  acaoPrincipal = FAROL_A_PROXIMA_FONTE; acaoAlternativa = FAROL_A_NENHUMA;
  fonteFalhaAutoHealMotivo = 2;
  concluirProximaVOD(-1, 1, geracaoFonte);
  assert(!fonteEsgotadaMotivo && !aguardandoFonte);
  senseCancelarConserto();
  fonteTrocada = 0;
  geracaoFonte = 0;
}

// Sem internet, prazo e pouco dado nao sao culpa da fonte.
static void testa_escalada_sem_internet(void) {
  semInternet = 1;
  for (int m = 2; m <= 3; m++) {
    erroTitulo = "";
    senseEscalarErroVOD(m);
    assert(!strcmp(erroTitulo, "A TV está sem internet."));
  }
  int antes = errosGenericos; erroTitulo = "";
  senseEscalarErroVOD(1);
  assert(errosGenericos == antes + 1 && !*erroTitulo);
  semInternet = 0;
  senseEscalarErroVOD(2);
  assert(!strcmp(erroTitulo, "A fonte não respondeu a tempo."));
  assert(strstr(erroDica, "Teste de velocidade"));
  foraDoCache = 1;   // ha torrent fora do cache, mas a que caiu e direta: vale o conselho
  senseEscalarErroVOD(3);
  assert(strstr(erroDica, "Teste de velocidade"));
  fonteAtual.foraCache = 1;   // caiu o proprio torrent fora do cache
  senseEscalarErroVOD(3);
  assert(!strcmp(erroTitulo, "A fonte respondeu, mas não entregou dados suficientes."));
  assert(!strcmp(erroDica, "As fontes torrent desta lista não estão no cache do debrid"));
  fonteAtual.cacheNativo = 1;   // o add-on ja a serve do cache dele: nao e a causa
  senseEscalarErroVOD(3);
  assert(strstr(erroDica, "Teste de velocidade"));
  foraDoCache = fonteAtual.foraCache = fonteAtual.cacheNativo = 0;
}

// A fonte do reparo deu erro, mas o debrid ainda pode refazer o link dela: a
// folha so abre se isso tambem falhar. Antes ela ficava sobre o filme.
static void testa_folha_espera_link_novo(void) {
  for (int caso = 0; caso < 5; caso++) {   // 0 toca, 1 desiste, 2 link novo falha, 3 cancelado, 4 pessoa abriu Fontes
    farolanel_zerar();
    nGuias = folhaParaTocar = recuperacoes = provouTocar = playerFalhou = 0;
    temLinkNovo = 1; fonteVODAutomatica = 1; videoAmostra = 42.0; videoAtivo = 1;
    acaoPrincipal = FAROL_A_TROCAR_FAIXA; acaoAlternativa = FAROL_A_NENHUMA;
    assert(senseTentarAutoHeal(4));
    playerFalhou = 1;
    senseAvancarConserto(gAgora += FAROL_CONSERTO_PRAZO_MS);
    assert(recuperacoes == 1 && !folhaParaTocar && !fonteVODAutomatica);
    senseAvancarConserto(++gAgora); orientarFalhaVOD();
    assert(!folhaParaTocar && !nGuias);
    tbRec.fase = 0;                          // respondeu
    if (caso != 1) playerFalhou = 0;         // reabriu no link novo
    if (caso != 1) { senseAvancarConserto(++gAgora); assert(!folhaParaTocar); }
    if (!caso) provouTocar = 1;
    if (caso == 2) playerFalhou = 1;
    if (caso == 3) senseCancelarConserto();
    if (caso == 4) folhaAberta = 1;
    orientarFalhaVOD();
    senseAvancarConserto(++gAgora);
    assert(folhaParaTocar == (caso == 1 || caso == 2) && !nGuias);
    folhaParaTocar = provouTocar = folhaAberta = 0; playerFalhou = 1;
    senseAvancarConserto(++gAgora);          // uma vez so
    assert(!folhaParaTocar && recuperacoes == 1);
    playerFalhou = 0;
  }
  assert(farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
}

// O Sense nao resolveu e so resta outro corte: pergunta, sem cartao nem folha.
static void testa_escalada_vira_pergunta(void) {
  for (int fila = 0; fila < 2; fila++) {
    farolanel_zerar();
    folhaParaTocar = errosGenericos = perguntas = outroCorteResolvido = 0; erroTitulo = "";
    cabeCorte = 1; videoAmostra = 42.0; videoAtivo = 1;
    acaoPrincipal = FAROL_A_TROCAR_FAIXA; acaoAlternativa = FAROL_A_NENHUMA;
    assert(senseTentarAutoHeal(1));
    gAgora += FAROL_CONSERTO_PRAZO_MS;
    if (fila) {
      aguardandoFonte = 2;
      assert(senseTentarAutoHealEsgotamento(FONTEFALHA_FIM, 1));
      assert(!aguardandoFonte);
    } else senseAvancarConserto(gAgora);
    assert(perguntas == 1 && farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
    assert(!folhaParaTocar && !errosGenericos && !*erroTitulo);
  }
  // Troca pelo Sense para outro corte: dita so no Automatico.
  for (int a = OUTRO_CORTE_PERGUNTAR; a <= OUTRO_CORTE_AUTOMATICO; a++) {
    corteAjuste = a; corteAvisos = 0; geracaoFonte = 41 + (unsigned)a; videoAtivo = 1;
    acaoPrincipal = FAROL_A_PROXIMA_FONTE;
    assert(senseTentarAutoHeal(1));
    despacharTrocaFonte();
    assert(corteAvisos == (a == OUTRO_CORTE_AUTOMATICO));
    senseCancelarConserto(); fonteTrocada = 0;
  }
  cabeCorte = corteAjuste = 0; geracaoFonte = 0;
}

static void testa_troca_incompativel(void) {
  geracaoFonte = 31;
  semContinuidade = isolavel = 1;
  fonteTrocada = buscas = 0;
  assert(!senseExecutarConserto(FAROL_A_PROXIMA_FONTE));
  assert(!senseExecutarConserto(FAROL_A_ISOLAR_ADDON));
  assert(!buscas && !fonteTrocada);
  assert(farolExecutarAcaoApp(FAROL_A_PROXIMA_FONTE, 0) && fonteTrocada);
}

int main(void) {
  testa_acao_automatica_e_frases();
  testa_bypass_outro_formato();
  testa_loop_conserto();
  testa_continuidade_vod();
  testa_troca_fonte_retoma_posicao();
  nParadas = 0;
  videoAmostra = 42.0;
  testa_despacho_app();
  testa_faixa_parada_vence();
  testa_troca_fonte_observa_posicao();
  testa_autoheal_apos_exaurir_fontes();
  testa_esgotamento_da_verificacao_vod();
  testa_causa_da_fila_esgotada();
  testa_escalada_sem_internet();
  testa_folha_espera_link_novo();
  testa_escalada_vira_pergunta();
  testa_troca_incompativel();
  printf("farol_autoheal: ok\n");
  return 0;
}
