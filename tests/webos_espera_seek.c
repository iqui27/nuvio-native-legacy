/* Fluxo do HLS experimental. O relogio, os segmentos e a interface LS2 sao
 * sinteticos. A funcao de buffer e as decisoes consumidoras sao de producao. */
#include "suporte.inc"
#include "playinicio.h"
#include "inicio.h"
#define SDL_GetTicks ticksTeste
static double servido;
double dts_hls_webos_served_until(void) { return servido; }
void dts_hls_webos_position(double s) { (void)s; }
void dts_tpk_fechar(void) {}
int dts_hls_webos_open(const char *url, const char *headers, int audio,
                       const DtsWebosHls *op, char *out, size_t n) {
  (void)url; (void)headers; (void)audio; (void)op; (void)out; (void)n; abort();
}
int dts_hls_webos_draining(void) { abort(); }
void dts_hls_webos_video_end(const char *url,const char *headers,DtsHlsVideoEnd *out) {
  (void)url; (void)headers; (void)out; abort();
}
int dts_hls_webos_audio_tracks(DtsHlsAudioTrack *a, int max, int *sel) {
  (void)a; (void)max; (void)sel; return 0;
}

/* Isolar o motivo 3 do vigia de VOD. Nenhum outro erro ou prazo esta ativo.
 * A proxima fonte existe e o teste para no pedido, antes de qualquer URL. */
static int fonteVODAutomatica=1, aguardandoFonte, parteFase, fonteFalha;
static int fonteVODTentativas=1, fonteVODRetentou, tbRecForcarMotivo;
static int fonteCurtaOrigem=-1, fonteCurtaLista, fonteCurtaPerfil, fonteCurtaMantida, folhaParaTocar;
static double fonteFalhaPos=-1;
static Uint32 fonteVODDesde=1;
static struct { int fase; } tbRec;
static int motivoVisto, pedidos;
typedef struct { const char *url; int debridServico; } Stream;
enum { PF_NADA, VOD_FONTE_MAX_TENTATIVAS=3 };
#define player_id_canal() ""
#define player_aberto() 1
#define player_quer_sair() 0
#define player_pausa_pessoa() 0
#define rede_saude_offline() 0
#define player_carregando() 0
#define fonteFalhaLista 0u
#define player_fonte_fora_cache() 0
#define player_fonte_falhou() 0
#define stream_atual() 2
#define stream_item(i) NULL
#define stream_automatico_excluir_aviso(i) abort()
#define fontefalha_lista_parcial(f) 0
#define fontefalha_provedor_recusado(...) abort()
#define stream_falha_tem_proxima(...) 1
#define stream_falha_tem_saida(...) 1
#define REDESONDA_ESPERA_MS 5000
#define perguntarInternet(agora) ((void)(agora))
#define stream_proxima_vod(i) 3
#define player_voltar_a_esperar() abort()
#define player_toast_ex(...) abort()
#define aguardarPreparoVOD() 0
#define xtream_url_limitada(u) 0
#define player_erro_fonte() abort()
#define fontesonda_recusa(...) abort()
#define sondarAposRecusa() abort()
#define aberturaVencida(dt) 0
#define recuperacaoVencida() 0
#define encerrarPedidoVencido() abort()
#define encerrarRecuperacaoVencida() abort()
#define limparTrocaCurta() ((void)0)
#define stream_lista_geracao() 1
#define nv_perfil_sessao_ler() 1
#define tbRecuperarComecar(...) 0
#define registrarFalhaVOD(m) (motivoVisto=(m))
#define memoriaParaReabrir() 1
#define iniciarPreparoVOD(...) 0
#define guardarPosicaoFonteFalha() ((void)0)
#define player_definir_retomada_fonte(...) abort()
#define esperarRecuperacaoVOD() 1
#define player_definir_tentativa(...) ((void)0)
#define retentarFonteTocada(u) abort()
#define stream_automatico_excluir(i) ((void)0)
#define marcarFonteMorta(i) abort()
#define stream_automatico_excluir_irmas(i) 0
#define recusarTrocaCurta() abort()
#define senseTentarAutoHeal(m) 0
#define avisarTrocaVOD(s) ((void)(s))
#define restaOutroCorte() 0
#define esperarOutroCorte() 0
#define resolverOutroCorte(m) 0
static int outroCorteResolvido;
/* A troca adaptavel so existe no Android. */
static int fonteLeveAgora;
#define renovarPrazoAdaptavel() ((void)0)
#define menorNaoAbriu() 0
#define player_erro_fonte_motivo(...) abort()
#define nomeParaFolha() abort()
#define stream_folha_abrir() abort()
#define stream_folha_contexto(...) abort()
static int pedirProximaFonteVOD(int indice,int motivo) {
  assert(indice==2 && motivo==3 && motivoVisto==3);
  ++pedidos;
  return 1;
}

static int pausaPessoa, scrubbing, retomarDialogo, durDivDialogo, retomadaAplicada=1, comVideo=1;
static PlayInicio inicioPlay;
static int duracaoReal=1;
static double duracaoSeg=1800;
static int buscaEmVoo(void) { return 0; }
#define player_inicio_motivo(m) ((void)0)
#define player_inicio_folha() ((void)0)
#include "consumidores.inc"

static void preparar(Uint32 t) {
  relogioTeste=t;
  fonteVODDesde=t-1000u;
  bufferandoFim();
  nv_recon_zerar(&recon);
  atomic_store(&hlsActive,1);
  atomic_store(&hlsSegura,0);
  atomic_store(&hlsSeguraPedido,0);
  seekFimEm=0;
  servido=0;
  seekEnvEm=(t-20)|1u;
  seekEnvAlvo=5;
  pausaPedida=0;
  ligado=pronto=tocando=fonteTocou=1;
  snprintf(midia,sizeof midia,"temporizador");
  bus=(LSHandle *)(uintptr_t)1;
  lsCall=fake_native_audio;
}
static void concluir(Uint32 t) {
  preparar(t);
  eventoPayload("{\"seekDone\":{}}",sessao);
}
static int pedir(int politica) {
  pedidos=motivoVisto=0;
  fonteFalha=politica;
  tentarProximaFonteVOD();
  assert(!motivoVisto || motivoVisto==3);
  return pedidos;
}
static int registrar(int aplicada) {
  inicioPlay=(PlayInicio){.ativo=1,.quadro=1,.primeiro=1,.inicio=relogioTeste};
  retomadaAplicada=aplicada;
  marcarEspera();
  return inicioPlay.interrompido;
}
static void soltar(void) {
  hlsSeguraPasso();
  assert(atomic_load(&hlsSegura));
  servido=20;
  hlsSeguraPasso();
  assert(!atomic_load(&hlsSegura));
}
static int falhas,controles;
#define CHECAR(x) do { controles++; if (!(x)) { ++falhas; fprintf(stderr,"ERRO t=%u linha=%d %s\n",t,__LINE__,#x); } } while(0)
static void testar(Uint32 t) {
  concluir(t);
  unsigned dur=video_bufferando_ms();
  int pedido=pedir(0), atual=pedir(1), parada=registrar(1);
  CHECAR(dur==1u);
  CHECAR(!pedido && !atual);
  CHECAR(!parada);
  CHECAR(!registrar(0));
  soltar();
  bombearFolga();
  int folga=bufferandoFimPend!=0;
  CHECAR(folga);
  relogioTeste=t+1499u;
  bombearFolga();
  CHECAR(bufferandoFimPend!=0);
  relogioTeste=t+1500u;
  bombearFolga();
  CHECAR(!bufferandoFimPend && !video_bufferando_ms());

  concluir(t);
  soltar();
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  int janela=bufferandoFimPend!=0;
  CHECAR(janela);
  bombearFolga();
  CHECAR(bufferandoFimPend!=0);
  relogioTeste=t+7999u;
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  CHECAR(bufferandoFimPend!=0);
  relogioTeste=t+8000u;
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  CHECAR(!bufferandoFimPend && !video_bufferando_ms());

  concluir(t);
  relogioTeste=t+249u;
  CHECAR(!registrar(1));
  relogioTeste=t+250u;
  CHECAR(registrar(1));
  relogioTeste=t+30000u;
  CHECAR(!pedir(0));
  relogioTeste=t+30001u;
  CHECAR(video_bufferando_ms()==30001u && pedir(0)==1);
  CHECAR(pedir(1)==1);   // o failover tambem troca na travada longa
  recon.tentativa=1;
  CHECAR(!video_bufferando_ms() && !pedir(0));

  /* Nao perder um bit do relogio em sessoes longas. */
  concluir(t);
  soltar();
  relogioTeste=t+0x80000010u;
  CHECAR(video_bufferando_ms()==0x80000010u);
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  CHECAR(!bufferandoFimPend && !video_bufferando_ms());
  preparar(t);
  atomic_store(&hlsActive,0);
  eventoPayload("{\"seekDone\":{}}",sessao);
  CHECAR(!video_bufferando_ms());
  eventoPayload("{\"bufferingStart\":{}}",sessao);
  CHECAR(video_bufferando_ms()==1u);
  relogioTeste=t+350u;
  eventoPayload("{\"bufferingStart\":{}}",sessao);
  CHECAR(video_bufferando_ms()==350u);
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  CHECAR(!video_bufferando_ms());
  preparar(t);
  eventoPayload("{\"seekDone\":{}}",sessao-1);
  CHECAR(!video_bufferando_ms());
  pausaPedida=1;
  eventoPayload("{\"seekDone\":{}}",sessao);
  CHECAR(!video_bufferando_ms());
  printf("ESPERA t=%u ms=%u pedido=%d politica=%d parada=%d folga=%d janela=%d\n",
      t,dur,pedido,atual,parada,folga,janela);
}
/* O novo pipeline pode nascer antes de vencer a janela do anterior.
 * Exercitar tanto a troca direta quanto a abertura depois de Parar. */
static void testarTroca(Uint32 t, int parar) {
  concluir(t);
  soltar();
  unsigned anterior=sessao;
  relogioTeste=t+500u;
  if (parar) pararSessao();
  lsCall=fake_captura_load;
  snprintf(hls.url,sizeof hls.url,"http://fixture.invalid/novo.m3u8");
  int cargas=cargas_load;
  assert(tocarInternoRota("http://fixture.invalid/novo.mkv",0,1));
  assert(hlsAtivo() && sessao!=anterior && cargas_load==cargas+1);
  snprintf(midia,sizeof midia,"segunda-carga");
  lsCall=fake_native_audio;
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  eventoPayload("{\"bufferingStart\":{}}",sessao);
  assert(video_bufferando_ms()==1);
  eventoPayload("{\"seekDone\":{}}",anterior);
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  int herdou=bufferandoFimPend!=0;
  CHECAR(!herdou && !video_bufferando_ms());

  /* Um seek do NOVO video ainda pode pedir sua propria folga. */
  servido=0;
  video_buscar(5.0);
  relogioTeste=seekEm;
  enviarSeekPendente(seekEm);
  assert(seekEnvEm);
  eventoPayload("{\"seekDone\":{}}",sessao);
  soltar();
  relogioTeste+=2u;
  eventoPayload("{\"bufferingEnd\":{}}",sessao);
  CHECAR(bufferandoFimPend && video_bufferando_ms()>0);
  printf("TROCA t=%u parar=%d herdou=%d propria=%d\n",
         t,parar,herdou,bufferandoFimPend!=0);
}
int main(void) {
  testar(1200u);
  testar(1201u);
  testar(0);
  testar(0x7ffffffeu);
  testar(0x7fffffffu);
  testar(0x80000000u);
  testar(0x80000001u);
  testar(UINT32_MAX-1);
  testar(UINT32_MAX);
  for (int parar=0;parar<=1;parar++) {
    testarTroca(1201u,parar);
    testarTroca(0u,parar);
    testarTroca(UINT32_MAX,parar);
  }
  printf("ESPERA controles=%d falhas=%d\n",controles,falhas);
  return falhas ? 1 : 0;
}
