// Qualidade adaptavel no app.c real: a troca reabre a fonte no meio do filme e
// precisa de prazo novo. Sem ele, o relogio do comeco do filme venceria na hora.
#define NV_ANDROID 1
#define FONTEFALHA_TESTA_PROXIMA 1
#define main playback_tests_main
#include "fontefalha_playback.c"
#undef main
#include <stdlib.h>
void player_precarregar_cancelar(unsigned token) { (void)token; abort(); }
int player_precarregar_estado(unsigned token) { (void)token; abort(); }
void player_precarregar_adotar(unsigned token) { (void)token; abort(); }
int video_n_audio(void) { return 0; }
int video_n_legenda(void) { return 0; }
static int lenta, esperaLenta, falhasReais, largadas, esperas;
int video_rede_lenta(void) { return lenta; }
int video_quadro_visto(void) { return tocou; }
void player_fonte_largada(void) { largadas++; }
int video_erro_decoder_codigo(void) { return 0; }
void stream_automatico_erro_decoder(int i, int c, int v) { (void)i; (void)c; (void)v; }
void video_estatisticas(VideoStats *s) { video_stats_vazio(s); }
void stream_contexto_guardado(const Stream *fonte) { assert(!fonte); }
int stream_proxima_mesma(int i) { (void)i; return lenta; }
int stream_falha_proxima_mesma(const FonteFalhaSessao *s, unsigned g) { (void)s; (void)g; return lenta; }

static unsigned trocas;
static int menor, originalVivo, erros;
unsigned qa_trocas(void) { return trocas; }
int qa_ativa(void) { return menor; }
int qa_falha_real(int ms, int mesma) { (void)ms; (void)mesma; falhasReais++; return 0; }
static int querLeve, temLeve, surroundOrig = 1, leves;
int qa_quer_fonte_leve(void) { int q = querLeve; querLeve = 0; return q; }
int qa_fonte_leve(int falha, int *teto, int *surround) { (void)falha; *teto = 9000; *surround = surroundOrig; return temLeve; }
int stream_tem_leve(const FonteFalhaSessao *s, unsigned g, int origem, int teto, int surround) {
  (void)s; (void)g; (void)origem; assert(teto == 9000 && surround == surroundOrig); leves++; return temLeve;
}
static int leveServe;
int stream_troca_leve(unsigned g, int origem, int destino) { (void)g; (void)origem; (void)destino; return leveServe; }
static int marcaLeve;
void video_rede_fraca(const char *url) { marcaLeve = url != NULL; }
int qa_rede_lenta(void) { esperas++; return esperaLenta; }
int qa_erro_menor(int semInternet) {
  assert(menor && !semInternet); erros++; menor = 0;
  if (originalVivo) trocas++;   // reabriu o original
  return originalVivo;
}
static Uint32 comecar(int trocar) {
  resetar(); menor = erros = 0; tentarProximaFonteVOD();
  agora = 1000; fonteVODDesde = agora;
  agora += 600000;             // dez minutos de filme
  tocou = pronto = 0; carregando = 1;   // abrirSessao zera o quadro e volta a carregar
  if (trocar) { trocas++; menor = 1; }
  return agora;
}
int main(int argc, char **argv) {
  Uint32 t;
  assert(argc == 2); fontefalha_dir(argv[1]);
  // Controle: sem avisar a troca, o prazo antigo derruba a fonte boa.
  comecar(0); tentarProximaFonteVOD(); assert(worker && paradas == 1);
  concluirWorker(); processarFonteJob();
  // Com a troca, a mesma fonte ganha prazo inteiro.
  t = comecar(1); tentarProximaFonteVOD();
  assert(!worker && !paradas && fonteVODDesde == t);
  agora = t + 14000; tentarProximaFonteVOD(); assert(!worker && !paradas && !erros);
  // A menor nunca abriu e o original estava vivo: volta a ele, com prazo novo.
  originalVivo = 1;
  agora = t + 120000; tentarProximaFonteVOD();
  assert(erros == 1 && !worker && !paradas && !menor);
  tentarProximaFonteVOD(); assert(!worker && !paradas && fonteVODDesde == agora);
  // Se nem o original abrir, segue a troca de fonte de sempre.
  agora += 120000; tentarProximaFonteVOD(); assert(worker && paradas == 1 && erros == 1);
  concluirWorker(); processarFonteJob();
  // O original ja tinha falhado: a menor que nao abre passa direto a outra fonte.
  originalVivo = 0; t = comecar(1); tentarProximaFonteVOD();
  agora = t + 120000; tentarProximaFonteVOD(); assert(erros == 1 && worker && paradas == 1);
  concluirWorker(); processarFonteJob();
  // Rede lenta com o filme andando nao passa pela regra da falha real (que
  // abre mao do 5.1): espera a preventiva e, sem ela, troca de fonte.
  comecar(1); menor = 0; tentarProximaFonteVOD();
  tocou = pronto = 1; carregando = 0; falhasReais = largadas = 0; lenta = esperaLenta = 1;
  tentarProximaFonteVOD(); assert(esperas == 1 && !worker && !paradas && !largadas);
  esperaLenta = 0; tentarProximaFonteVOD(); assert(esperas == 2 && worker && !falhasReais);
  lenta = 0; concluirWorker(); processarFonteJob();
  // Rede fraca sem versao menor que sirva: outra fonte, com um intervalo.
  comecar(1); menor = 0; tentarProximaFonteVOD();
  tocou = pronto = 1; carregando = 0; falhasReais = largadas = esperas = leves = 0;
  tentarProximaFonteVOD(); assert(!worker && !leves);              // ninguem pediu
  querLeve = 1; tentarProximaFonteVOD(); assert(!worker && !paradas);   // pediu, mas nenhuma cabe
  // O filme segue tocando durante a conferencia. Se a fonte conferida nao serve,
  // nada muda; se serve, so ai ele para.
  for (leveServe = 0; leveServe < 2; leveServe++) {
    int antes = paradas;
    Uint32 desdeAntes = fonteVODDesde;
    leveTrocou = 0; querLeve = temLeve = 1; tentarProximaFonteVOD();
    assert(worker && fonteJob.leve && fonteJob.origemCurta == stream_atual() && !falhasReais && !esperas);
    assert(paradas == antes && fonteCurtaMantida && aguardandoFonte == 2);
    observarOrigemCurta(); assert(trocaCurtaPendente() && !atomic_load(&fonteJob.cancelarReserva));
    fonteVODDesde += 5;                       // o prazo anda sem cancelar a troca
    posicao = 700.0 + leveServe; guardarPosicaoFonteFalha(); posicao += 4.0;   // o filme andou enquanto conferia
    concluirWorker(); processarFonteJob(); validarEntregaVOD();
    assert(fonteFalhaPos == (leveServe ? 705.0 : 700.0));   // abre onde o filme esta
    assert(fonteLeve == leveServe);                         // recusada: a que toca nao virou leve
    assert(!fonteCurtaMantida && paradas == antes + leveServe);
    assert(aguardandoFonte == (leveServe ? 2 : 0) && (fonteEscolhida >= 0) == leveServe);
    fonteVODDesde = desdeAntes;
  }
  comecar(1); menor = 0; agora = leveTrocou + 19000; fonteVODDesde = agora; tentarProximaFonteVOD();
  tocou = pronto = 1; carregando = 0;
  querLeve = 1; tentarProximaFonteVOD(); assert(!worker);
  agora += 2000; querLeve = 1; tentarProximaFonteVOD(); assert(worker && fonteJob.leve);
  concluirWorker(); processarFonteJob(); limparTrocaCurta();
  // Ja na fonte leve e a rede segue curta: so outra mais leve serve. A proxima
  // da ordem de sempre seria mais pesada.
  comecar(1); menor = 0; tentarProximaFonteVOD();
  tocou = pronto = 1; carregando = esperaLenta = 0; fonteLeve = lenta = 1; temLeve = 0; leveTrocou = 0;
  { int antes = paradas; tentarProximaFonteVOD(); assert(!worker && paradas == antes); }
  temLeve = 1; tentarProximaFonteVOD(); assert(worker && fonteJob.leve);
  lenta = 0; concluirWorker(); processarFonteJob(); limparTrocaCurta();
  // Recusada com a leve tocando: ela continua sendo a leve.
  comecar(1); menor = 0; tentarProximaFonteVOD();
  tocou = pronto = 1; carregando = 0; fonteLeve = lenta = temLeve = 1; leveServe = 0; leveTrocou = 0;
  tentarProximaFonteVOD(); assert(worker && fonteJob.leve);
  lenta = 0; concluirWorker(); processarFonteJob(); validarEntregaVOD();
  assert(fonteLeve && !fonteCurtaMantida && aguardandoFonte == 0);
  // A marca de uma conexao nao passa para a proxima fonte.
  recuperarInicial = marcaLeve = 1; definirFonteVOD("http://fonte.invalid/a.mkv"); assert(marcaLeve);
  recuperarInicial = 1; fonteLeve = 0; definirFonteVOD("http://fonte.invalid/b.mkv"); assert(!marcaLeve);
  recuperarInicial = 0; leveServe = 1;
  // Outro filme nao herda nada disso.
  fonteLeve = 1; limparFonteVOD(); assert(!fonteLeve);
  // Depois de uma falha real: outra com 5.1 antes da convertida em estereo. Se
  // o original ja e estereo, a mesma fonte convertida continua primeiro.
  for (surroundOrig = 1; surroundOrig >= 0; surroundOrig--) {
    comecar(1); menor = 0; fonteVODRetentou = 1; tentarProximaFonteVOD();
    tocou = 1; falhasReais = 0; falhou = 1;
    tentarProximaFonteVOD(); assert(worker && falhasReais == !surroundOrig);
    assert(!fonteJob.leve && fonteJob.origemCurta == (surroundOrig ? -3 : -1));
    falhou = 0; concluirWorker(); processarFonteJob();
  }
  // O pedido seguinte nao herda a preferencia.
  temLeve = 0; comecar(0); tentarProximaFonteVOD(); assert(worker && !fonteJob.leve && fonteJob.origemCurta != -3);
  concluirWorker(); processarFonteJob();
  limparFonteVOD(); puts("qualprazo: ok");
  return 0;
}
