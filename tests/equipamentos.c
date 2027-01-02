#include "equipamentos.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static EquipSonda sondaGoogleEarc(void) {
  EquipSonda s;
  memset(&s, 0, sizeof s);
  s.plataforma = EQUIP_PLAT_ANDROID_TV;
  snprintf(s.platRotulo, sizeof s.platRotulo, "Google TV");
  s.telaW = 3840; s.telaH = 2160; s.telaHz = 60; s.uiW = 1920; s.uiH = 1080;
  s.hdr10 = 1; s.dolbyVision = 1; s.hevc = 1; s.vp9 = 1; s.av1 = -1;
  s.capTruehd = 1; s.capDts = 1; s.capDtshd = 1; s.capEac3 = 1; s.capAc3 = 1;
  s.passthrough = 1; s.bitTruehd = 1; s.bitDtshd = 1; s.bitEac3 = 1;
  s.tocando = 1;
  snprintf(s.faixaCodec, sizeof s.faixaCodec, "Dolby TrueHD");
  s.faixaCanais = 8; s.faixaHz = 48000;
  s.saidasN = 2;
  snprintf(s.saidas[0].id, sizeof s.saidas[0].id, "hdmi-earc-sala");
  snprintf(s.saidas[0].nome, sizeof s.saidas[0].nome, "Soundbar da sala");
  s.saidas[0].conexao = EQUIP_CON_HDMI_EARC;
  s.saidas[0].origem = EQUIP_ORIG_SISTEMA;
  s.saidas[0].ativa = 1;
  snprintf(s.saidas[1].id, sizeof s.saidas[1].id, "tv-interna");
  snprintf(s.saidas[1].nome, sizeof s.saidas[1].nome, "Alto-falantes da TV");
  s.saidas[1].conexao = EQUIP_CON_INTERNA;
  s.saidas[1].origem = EQUIP_ORIG_SISTEMA;
  s.saidas[1].ativa = 0;
  return s;
}

static void testarMatrizFormatos(void) {
  EquipEstado e;
  EquipSonda s = sondaGoogleEarc();
  equip_iniciar(&e);
  equip_aplicar_sonda(&e, &s, "Hoje às 21:14");

  assert(equip_saida_ativa(&e) == &e.sonda.saidas[0]);
  assert(equip_formatos_informados(&e) == 7);
  assert(e.formatos[EQUIP_FMT_TRUEHD].nuvio == EQUIP_APP_DIRETO);
  assert(e.formatos[EQUIP_FMT_TRUEHD].saidaTv == EQUIP_SUP_SIM);
  assert(e.formatos[EQUIP_FMT_TRUEHD].envioDiretoAtual == 1);
  assert(e.formatos[EQUIP_FMT_PCM51].saidaTv == EQUIP_SUP_SIM);

  // Modo Compativel forca decodificacao local (sem passthrough).
  e.prefs.modoAudio = EQUIP_MODO_COMPAT;
  equip_aplicar_sonda(&e, &s, NULL);
  assert(e.formatos[EQUIP_FMT_TRUEHD].nuvio == EQUIP_APP_DECODIFICA);
  assert(e.formatos[EQUIP_FMT_TRUEHD].envioDiretoAtual == 0);
  assert(e.formatos[EQUIP_FMT_TRUEHD].envioPcmAtual == 1);

  // EQ L1: queda de HDMI eARC para HDMI ARC bloqueia TrueHD e DTS-HD direto.
  e.prefs.modoAudio = EQUIP_MODO_AUTO;
  s.saidas[0].conexao = EQUIP_CON_HDMI_ARC;
  equip_aplicar_sonda(&e, &s, NULL);
  assert(e.formatos[EQUIP_FMT_TRUEHD].saidaTv == EQUIP_SUP_NAO);
  assert(e.formatos[EQUIP_FMT_TRUEHD].nuvio == EQUIP_APP_DECODIFICA);
  assert(e.formatos[EQUIP_FMT_DTSHD].saidaTv == EQUIP_SUP_NAO);
  assert(e.formatos[EQUIP_FMT_EAC3].nuvio == EQUIP_APP_DIRETO);

  // EQ C3: LG C9 com estimativa pelo modelo e DTS->AC3.
  s.saidas[0].origem = EQUIP_ORIG_MODELO;
  s.saidas[0].conexao = EQUIP_CON_DESCONHECIDA;
  s.passthrough = 0; s.dtsAc3 = 1; s.dtsOriginal = 0;
  equip_aplicar_sonda(&e, &s, NULL);
  assert(e.formatos[EQUIP_FMT_DTS].saidaTv == EQUIP_SUP_ESTIMADO);
  assert(e.formatos[EQUIP_FMT_DTS].nuvio == EQUIP_APP_CONVERTE_AC3);
}

static void testarDeteccao4Etapas(void) {
  EquipEstado e;
  EquipSonda s = sondaGoogleEarc();
  equip_iniciar(&e);
  equip_aplicar_sonda(&e, &s, "Hoje às 21:00");
  assert(e.temAnterior == 1);

  equip_detectar_iniciar(&e);
  assert(e.detectando == 1 && e.etapa == 0);
  assert(equip_detectar_passo(&e, 0.25f, NULL, NULL) == 0);
  assert(e.etapa == 1 && e.temAnterior == 1);
  assert(equip_detectar_passo(&e, 0.50f, NULL, NULL) == 0);
  assert(e.etapa == 3);
  assert(equip_detectar_passo(&e, 0.30f, &s, "Hoje às 21:20") == 1);
  assert(e.detectando == 0 && e.etapa == 4);
  assert(!strcmp(e.ultimaLeitura, "Hoje às 21:20"));
}

static void testarAudio51EPersistencia(void) {
  EquipEstado e, e2;
  EquipSonda s = sondaGoogleEarc();
  char path[128];
  int i;

  equip_iniciar(&e);
  equip_aplicar_sonda(&e, &s, "Hoje às 21:14");
  assert(equip_resultado_atual(&e) == NULL);

  // Preparar teste 5.1 com player tocando (nao pausado).
  equip_teste_preparar(&e, EQUIP_TESTE_51, 1, 0);
  assert(e.teste.estado == EQUIP_TS_PREPARAR);
  assert(e.teste.canaisTotal == 6);
  assert(e.teste.pausouPlayer == 1);

  assert(equip_teste_comecar(&e) == 1);
  assert(e.teste.estado == EQUIP_TS_TOCANDO && e.teste.canalIdx == 0);

  // Avanca 5 s e repete sinal -> volta para 12 s.
  assert(equip_teste_passo(&e, 5.0f, "hdmi-earc-sala") == 0);
  assert(e.teste.tempoRestante < 8.0f);
  equip_teste_repetir(&e);
  assert(e.teste.tempoRestante > 11.5f);

  // Confirma todos os 6 canais.
  for (i = 0; i < 6; i++) equip_teste_responder(&e, 1, "Hoje às 21:20");
  assert(e.teste.estado == EQUIP_TS_RESULTADO);
  assert(e.teste.totalOuvidos == 6 && e.teste.totalNaoOuvidos == 0);

  // Resultado salvo e refletido na matriz (PCM 5.1 confirmado pelo usuario).
  const EquipResultadoSaida *r = equip_resultado_atual(&e);
  assert(r != NULL && r->c51Ouvidos == 6 && r->c51Total == 6);
  assert(e.formatos[EQUIP_FMT_PCM51].receptor == EQUIP_SUP_CONFIRMADO);

  // Muda preferencias, salva e recarrega em nova instancia.
  e.prefs.modoAudio = EQUIP_MODO_DIRETO;
  e.prefs.aoFalhar = EQUIP_FALHA_AVISAR;
  e.prefs.avisosConexao = EQUIP_AVISO_PROBLEMAS;
  e.prefs.aoPerderFones = EQUIP_FONES_CONTINUAR;
  snprintf(path, sizeof path, "/tmp/nuvio-equip-test-%d.txt", (int)getpid());
  assert(equip_salvar_arquivo(&e, path) == 1);

  equip_iniciar(&e2);
  assert(equip_carregar_arquivo(&e2, path) == 1);
  unlink(path);
  equip_aplicar_sonda(&e2, &s, "Hoje às 21:25");
  assert(e2.prefs.modoAudio == EQUIP_MODO_DIRETO);
  assert(e2.prefs.aoFalhar == EQUIP_FALHA_AVISAR);
  assert(e2.prefs.avisosConexao == EQUIP_AVISO_PROBLEMAS);
  assert(e2.prefs.aoPerderFones == EQUIP_FONES_CONTINUAR);
  r = equip_resultado_atual(&e2);
  assert(r != NULL && r->c51Ouvidos == 6 && r->c51Total == 6);

  // EQ J5: Restaurar padroes reseta preferencias, mas MANTEM resultados de teste!
  equip_restaurar_padroes(&e2);
  assert(e2.prefs.modoAudio == EQUIP_MODO_AUTO);
  assert(e2.prefs.avisosConexao == EQUIP_AVISO_ILHA);
  assert(e2.prefs.aoPerderFones == EQUIP_FONES_PAUSAR);
  r = equip_resultado_atual(&e2);
  assert(r != NULL && r->c51Ouvidos == 6 && r->c51Total == 6);
}

static void testarInterrupcoes(void) {
  EquipEstado e;
  EquipSonda s = sondaGoogleEarc();
  equip_iniciar(&e);
  equip_aplicar_sonda(&e, &s, "Hoje às 21:14");

  // EQ G3: Tempo esgotado apos 12 s.
  equip_teste_preparar(&e, EQUIP_TESTE_ESTEREO, 0, 0);
  equip_teste_comecar(&e);
  assert(equip_teste_passo(&e, 12.5f, "hdmi-earc-sala") == 1);
  assert(e.teste.estado == EQUIP_TS_INTERROMPIDO && e.teste.motivo == EQUIP_INT_TEMPO_ESGOTADO);

  // EQ G5: Saida trocada durante o teste.
  equip_teste_preparar(&e, EQUIP_TESTE_71, 0, 0);
  equip_teste_comecar(&e);
  assert(equip_teste_passo(&e, 1.0f, "bluetooth-fones") == 1);
  assert(e.teste.estado == EQUIP_TS_INTERROMPIDO && e.teste.motivo == EQUIP_INT_SAIDA_MUDOU);

  // EQ G4: Cancelamento manual.
  equip_teste_preparar(&e, EQUIP_TESTE_FORMATO, 0, 0);
  equip_teste_comecar(&e);
  equip_teste_cancelar(&e);
  assert(e.teste.estado == EQUIP_TS_INTERROMPIDO && e.teste.motivo == EQUIP_INT_CANCELADO);
  equip_teste_fechar(&e);
  assert(e.teste.estado == EQUIP_TS_INATIVO);
}

static void testarSintesePcmEAvisos(void) {
  float buf[1024 * 8];
  int q, i, c;
  EquipPrefs p;

  // 5.1 canal 3 (Subwoofer) isolado.
  q = equip_gerar_tom_pcm(buf, 1024, 6, 3, 48000);
  assert(q == 1024);
  float picoAlvo = 0.0f, picoOutros = 0.0f;
  for (i = 0; i < 1024; i++) {
    for (c = 0; c < 6; c++) {
      float v = fabsf(buf[i * 6 + c]);
      if (c == 3) { if (v > picoAlvo) picoAlvo = v; }
      else { if (v > picoOutros) picoOutros = v; }
    }
  }
  assert(picoAlvo > 0.05f && picoAlvo <= 0.20f);
  assert(picoOutros == 0.0f);

  // 7.1 canal 7 (Traseira direita) isolado.
  q = equip_gerar_tom_pcm(buf, 512, 8, 7, 48000);
  assert(q == 512);
  picoAlvo = picoOutros = 0.0f;
  for (i = 0; i < 512; i++) {
    for (c = 0; c < 8; c++) {
      float v = fabsf(buf[i * 8 + c]);
      if (c == 7) { if (v > picoAlvo) picoAlvo = v; }
      else { if (v > picoOutros) picoOutros = v; }
    }
  }
  assert(picoAlvo > 0.05f && picoAlvo <= 0.20f);
  assert(picoOutros == 0.0f);

  // Politica de avisos (EQ J4).
  equip_prefs_padrao(&p);
  assert(equip_deve_avisar(&p, 0) == 1 && equip_deve_avisar(&p, 1) == 1);
  p.avisosConexao = EQUIP_AVISO_PROBLEMAS;
  assert(equip_deve_avisar(&p, 0) == 0 && equip_deve_avisar(&p, 1) == 1);
  p.avisosConexao = EQUIP_AVISO_DESLIGADO;
  assert(equip_deve_avisar(&p, 0) == 0 && equip_deve_avisar(&p, 1) == 0);
}

// Resultados gravados com a chave antiga ("dev-N") seguem valendo, pelo nome.
static void testarChaveAntiga(void) {
  const char *arq = "equip_chave_antiga.tmp";
  EquipEstado e;
  EquipSonda s;
  const EquipResultadoSaida *r;
  FILE *f = fopen(arq, "w");
  assert(f);
  fputs("v=1\nres=dev-0|Fone|ontem|1|2|0|0|0|0||-1\nres=dev-2|Soundbar|ontem|2|2|0|0|0|0||-1\n", f);
  fclose(f);
  equip_iniciar(&e);
  assert(equip_carregar_arquivo(&e, arq));
  memset(&s, 0, sizeof s);
  s.saidasN = 1;
  strcpy(s.saidas[0].id, "s2-3-abc");
  strcpy(s.saidas[0].nome, "Soundbar");
  s.saidas[0].ativa = 1;
  equip_aplicar_sonda(&e, &s, "agora");
  r = equip_resultado_atual(&e);
  assert(r && r->estereoOuvidos == 2);

  // Novo teste na mesma saída: a entrada antiga ganha a chave nova, sem duplicar.
  equip_teste_preparar(&e, EQUIP_TESTE_51, 0, 0);
  assert(equip_teste_comecar(&e));
  while (e.teste.estado == EQUIP_TS_TOCANDO) equip_teste_responder(&e, 1, "agora");
  assert(e.resN == 2);
  r = equip_resultado_atual(&e);
  assert(r && !strcmp(r->saidaChave, "s2-3-abc") && r->estereoOuvidos == 2 && r->c51Ouvidos == 6);
  assert(!strcmp(e.res[0].saidaChave, "dev-0") && e.res[0].estereoOuvidos == 1);

  // Nome sem resultado não herda o de outra saída.
  strcpy(s.saidas[0].id, "s6-2-def");
  strcpy(s.saidas[0].nome, "Buds");
  equip_aplicar_sonda(&e, &s, "agora");
  assert(!equip_resultado_atual(&e));
  remove(arq);
}

// Sem rota, o resultado e a conexão da primeira da lista não valem.
static void testarSemRota(void) {
  EquipEstado e;
  EquipSonda s;
  equip_iniciar(&e);
  memset(&s, 0, sizeof s);
  s.saidasN = 1;
  strcpy(s.saidas[0].id, "s2-1-abc");
  strcpy(s.saidas[0].nome, "Soundbar");
  s.saidas[0].conexao = EQUIP_CON_HDMI_EARC;
  s.saidas[0].ativa = 1;
  equip_aplicar_sonda(&e, &s, "agora");
  equip_teste_preparar(&e, EQUIP_TESTE_51, 0, 0);
  assert(equip_teste_comecar(&e));
  while (e.teste.estado == EQUIP_TS_TOCANDO) equip_teste_responder(&e, 1, "agora");
  assert(e.formatos[EQUIP_FMT_PCM51].saidaTv == EQUIP_SUP_SIM);
  assert(e.formatos[EQUIP_FMT_PCM51].receptor == EQUIP_SUP_CONFIRMADO);

  s.saidas[0].ativa = 0;
  equip_aplicar_sonda(&e, &s, "agora");
  assert(!equip_resultado_atual(&e));
  assert(e.formatos[EQUIP_FMT_PCM51].saidaTv == EQUIP_SUP_SEM_DADOS);
  assert(e.formatos[EQUIP_FMT_PCM51].receptor == EQUIP_SUP_SEM_DADOS);

  // Teste feito sem rota: entrada própria, sem tocar na do aparelho.
  equip_teste_preparar(&e, EQUIP_TESTE_51, 0, 0);
  assert(!e.teste.saidaIniChave[0]);
  assert(equip_teste_comecar(&e));
  while (e.teste.estado == EQUIP_TS_TOCANDO) equip_teste_responder(&e, 0, "depois");
  assert(e.resN == 2 && !strcmp(e.res[1].saidaChave, "padrao") && e.res[1].c51Ouvidos == 0);
  assert(!strcmp(e.res[0].saidaChave, "s2-1-abc") && e.res[0].c51Ouvidos == 6);
  // Resultados mostra o teste sem rota; Formatos segue sem dados.
  assert(equip_resultado_atual(&e) == &e.res[1]);
  equip_aplicar_sonda(&e, &s, "agora");
  assert(e.formatos[EQUIP_FMT_PCM51].receptor == EQUIP_SUP_SEM_DADOS);

  s.saidas[0].ativa = 1;
  equip_aplicar_sonda(&e, &s, "agora");
  assert(equip_resultado_atual(&e) && equip_resultado_atual(&e)->c51Ouvidos == 6);
}

int main(void) {
  testarSemRota();
  testarChaveAntiga();
  testarMatrizFormatos();
  testarDeteccao4Etapas();
  testarAudio51EPersistencia();
  testarInterrupcoes();
  testarSintesePcmEAvisos();
  printf("equipamentos: PASS (matriz, deteccao, teste 5.1/7.1/estereo, persistencia, PCM e avisos)\n");
  return 0;
}
