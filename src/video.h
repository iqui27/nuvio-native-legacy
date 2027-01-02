// Reproducao de video de verdade nesta TV (webOS 4.10), por LS2 direto.
//
// O modulo NAO desenha nada. O video vive num PLANO DE HARDWARE separado, atras
// da superficie GL do app; o que o app faz e abrir um buraco transparente por
// onde esse plano aparece (ver gfx_furo). Consequencia que economiza horas:
// glReadPixels e o servico de captura da TV NUNCA vao fotografar o video. Isso
// e o modelo, nao defeito — verificar reproducao se faz pelo estado, ou pelo
// access log de quem serve o arquivo.
//
// Por que LS2 direto e nao StarfishMediaAPIs, tudo medido no aparelho:
// o construtor da StarfishMediaAPIs chama exit(0) quando o processo nao casa com
// o "exeName" do papel LS2 (nao e crash: atexit dispara e o journal fica mudo),
// e mesmo com o papel certo ele nunca chega a falar com com.webos.media aqui —
// responde erro 202 "Media Not Found", que e string interna da propria lib.
// A sequencia abaixo, ao contrario, saiu de captura ls-monitor do navegador da
// TV tocando o mesmo arquivo: e o que comprovadamente funciona.
#ifndef NV_VIDEO_H
#include <stddef.h>
#define NV_VIDEO_H
#include "legopacidade.h"
#include <SDL2/SDL_stdinc.h>

// Registra no barramento e sobe o laco de eventos. 1 se deu certo.
// Falhar aqui nao e fatal: o app segue sem video.
int  video_iniciar(void);
#ifdef NV_DESKTOP_MPV
// Current SDL GL 2.1 compatibility context, RGBA drawable, render thread only.
// After gpun_quadro_fim(), before captures/swap: fills transparent UI areas.
int video_desktop_render(int drawableW, int drawableH);
// Immediately after SDL_GL_SwapWindow(). Destroy video BEFORE deleting GL context.
void video_desktop_swap(void);
void video_desktop_opaca(void);   // alfa 1 na janela inteira, depois do video
#endif
// O MESMO, para quem se oferece sozinho (o trailer do detalhe): segue o recuo
// de lsregistro.h e desiste depois de poucas recusas, em vez de chamar
// LSRegister a cada 15 s pela sessao inteira (registros 1720-1774). Onde nao
// ha hub LS2 e so o video_iniciar.
int  video_iniciar_auto(void);
// 1 quando o hub LS2 negou o registro por PERMISSAO (LS_ERROR_CODE_PERMISSION)
// nesta sessao: nenhum video abre, e o player diz isso em vez de "nao foi
// possivel abrir a fonte" — a fonte nao tem culpa.
int  video_registro_negado(void);

// Comeca a tocar. `url` e http(s):// ou file://. NAO mandar mediaTransportType:
// o transporte sai do prefixo da URL, e mandar o campo faz o load aceitar,
// devolver mediaId e nunca buscar o arquivo — falha silenciosa.
int  video_tocar(const char *url);
#ifdef NV_ANDROID
// Posicao absoluta em segundos, zero = inicio/default. O Kotlin configura o
// MediaItem antes de prepare; o ack e da geracao desta abertura. Estado:
// 0 aguardando, 1 aceito, -1 abertura normal (seek tardio como fallback).
int  video_tocar_posicao(const char *url, double segundos);
// Como a de cima, mais o percentual (0..100) para quando nao ha segundos
// exatos (retomada da conta: Trakt/Simkl so dao percentual). O Kotlin aplica
// sobre a duracao do container ANTES do primeiro quadro; mesmo ack/estado.
int  video_tocar_retomada(const char *url, double segundos, double pct);
int  video_retomada_inicial_estado(void);
#endif
#ifdef NV_TPK
// .tpk (owner 18/11): the point goes with the open; the host seeks in Ready,
// before Start. Same estado (0 waiting, 1 applied, -1 the seek after ready).
int  video_tocar_retomada(const char *url, double segundos, double pct);
int  video_retomada_inicial_estado(void);
// O alvo da abertura ainda pode estar em Ready. Start não confirma imagem.
int  video_tpk_retomada_aguarda_start(void);
#endif
#if defined(NV_WEBOS) || defined(NV_DESKTOP_MPV)
// mpv uses a per-file start time and shares this position check.
// webOS: exact seconds are sent in the load as transmission.playTime.start
// (milliseconds). Percent-only account resume cannot become an absolute time
// before the duration is known and keeps the settled-pipeline seek fallback.
int  video_tocar_retomada(const char *url, double segundos, double pct);
#endif
#ifdef NV_ANDROID
// Estado da rota padrão, publicado pelo observador Android. Não consulta
// preferências e não entra na JVM. Zero também durante a troca de rede.
int  video_android_preparo_permitido(void);
// Destino que a verificacao das fontes seguiu, para a proxima abertura da mesma
// URL (destinoconferido.h). Assinatura de stream_cdn_lembrar.
void video_android_destino_lembrar(const char *orig, const char *fim, const char *cabecalhos, uint64_t sessao);
// A fonte aberta falhou ou foi largada: a proxima abertura dela pede o caminho
// de novo ao addon, em vez de repetir o mesmo no do CDN.
void video_android_destino_esquecer(void);
// Fonte preparada na pagina do titulo: player pausado, sem imagem, audio ou
// eventos da sessao de reproducao. Token identifica o dono; zero cancela todos.
int  video_precarregar(const char *url, const char *cabecalhos, double segundos,
                      double pct, int buffer, int cacheMb, unsigned token, const char *idiomaAudio, int kbps);
int  video_precarregar_proximo(const char *url, const char *cabecalhos, double segundos,
                              double pct, int buffer, int cacheMb, unsigned token, const char *idiomaAudio, int kbps);
// 0 ausente, 1 preparando, 2 pronto, -1 falhou. Nao muda video_pronto().
int  video_precarregar_estado(unsigned token);
void video_precarregar_cancelar(unsigned token);
void video_precarregar_adotar(unsigned token);
#endif

// Chamar UMA VEZ POR QUADRO. Hoje serve ao prazo do recuo de Dolby Vision
// (ver o comentario em video.c): sem esta batida, um arquivo que a TV recusa
// com DolbyHdrInfo ficaria sem imagem ate o usuario desistir e sair.
void video_bombear(void);
void video_parar(void);
void video_pausar(int pausado);
// Volume do pipeline, 0..100 (uMS setVolume). Existe para o trailer mudo no
// fundo da pagina de titulo (trailer.h); a reproducao normal nao mexe nisto.
void video_volume(int pct);
#ifdef NV_ANDROID
// Mudo do APARELHO (nao o video_volume acima): 1 mudo, 0 com som, -1 nao se
// sabe. So o Android responde hoje; alimenta a legenda temporaria (legtemp.h).
int video_mudo(void);
#endif
void video_buscar(double segundos);

// Retangulo do plano de video, em coordenadas de tela 1920x1080. Fica preso a
// tela: pedir origem negativa ou tamanho maior que o painel APAGA o plano — um
// plano de hardware nao recorta o excedente. Para ampliar, use a funcao abaixo.
void video_janela(int x, int y, int w, int h);

// Zoom de verdade: recorta a FONTE (coordenadas do quadro decodificado, ver
// video_largura/video_altura) e desenha no destino (coordenadas de tela). Pedir
// um pedaco menor da fonte para o mesmo destino e o que amplia a imagem, e o
// que tira da vista a barra preta embutida no quadro.
void video_janela_fonte(int sx, int sy, int sw, int sh,
                        int dx, int dy, int dw, int dh);

#ifdef NV_ANDROID
// O mesmo recorte pedido ANTES do videoInfo, para um quadro esperado de
// qw x qh: a superficie nasce no tamanho final (video_android.c).
void video_janela_prevista(int qw, int qh, int sx, int sy, int sw, int sh,
                           int dx, int dy, int dw, int dh);
#endif

// 1 quando o alvo CONSEGUE recortar a fonte; 0 quando so sabe encaixar e
// esticar. Quem oferece os modos de aspecto pergunta antes, para nao anunciar
// um zoom que nao vai acontecer.
//
// MEDIDO na QN85Q70AAGXZD (Tizen 6.0), testando a API na propria TV:
//   * setVideoRoi EXISTE mas so vale para video 360. Valores fora de 0..1 dao
//     InvalidValuesError e valores DENTRO de 0..1 dao NotSupportedErr — a troca
//     de erro e a prova: 0..1 passa na validacao e a implementacao recusa.
//   * setDisplayRect aceita retangulo MAIOR que a tela, mas exige x e y >= 0.
//     "-521,-79 2966x1242" -> InvalidValuesError; "0,0,2966x1242" -> OK. Sem
//     origem negativa nao ha como centralizar o recorte.
//   * setDisplayMethod so tem LETTER_BOX, FULL_SCREEN e AUTO_ASPECT_RATIO.
//     CROPPED_FULL, ORIGIN_SIZE, DST_ROI e ORIGIN_OR_LETTER: InvalidValuesError.
//
// Com essas tres, encaixar e esticar saem; recortar e ampliar nao saem.
int  video_recorte_fonte(void);
// Manda de novo ao plano o ultimo par fonte/destino, sem o dedup. Existe para
// o trailer (trailer.c): o pipeline prende o plano em mais de um ponto depois
// do load e pode engolir um recorte pedido cedo.
void video_recorte_reaplicar(void);
// Tamanho da superficie (drawable) em que o destino do plano de video e lido; o
// layout e 1920x1080 e o retangulo e escalado por isso (issue #176). Chamar uma
// vez, depois de criar a janela. Ver video_escala.h.
void video_escala_definir(int sw, int sh);

// URL da reproducao corrente ("" quando nao ha). Existe para a folha de
// faixas mandar o mkvass.c ler a legenda ASS de dentro do MESMO arquivo que
// esta tocando — e a unica coisa que identifica o arquivo, nos dois alvos.
const char *video_url_atual(void);
double video_pos(void);      // segundos decorridos
// Raw backend sample; timestamp uses nv_ticks64(), never wall time.
// Repeated reads keep the timestamp until a new native sample arrives.
double video_pos_amostra(Uint64 *ticksDaAmostra);
// Sinal da carga atual. Relógio em avanço é estimativa, separado do envio
// de um quadro ao compositor. Nenhum deles comprova a saída no painel.
#ifdef NV_TPK
int video_tpk_avancou(void);
#endif
#ifdef NV_WEBOS
int video_webos_avancou(void);
#endif
#ifdef NV_DESKTOP_MPV
int video_mpv_quadro_pronto(void);
#endif
#ifdef NV_VIDAA
int video_html5_sinal_quadro(void); // 0 ausente, 1 estimado, 2 compositor.
#endif
double video_duracao(void);  // 0 enquanto desconhecida

// Segundo em que comecam os CREDITOS, ou 0 quando o arquivo nao diz. Sai do
// capitulo final do Matroska, lido no mesmo trecho de cabecalho que ja e
// baixado para descobrir o idioma das faixas — ver mkv.h. Vale so para MKV com
// capitulos; quem chama precisa de um plano B.
double video_creditos(void);
// As duas metades de video_creditos, para quem ordena fontes (player/posplay):
// o capitulo que SE CHAMA creditos (conclusivo, acima dos provedores) e o
// "ultimo capitulo depois de 75% com folga" (palpite, abaixo deles). Cada
// backend responde pelo proprio estado — .wgt/HTML5 pelos valores locais,
// .tpk/Android pelo capmkv — para um titulo nao herdar marcador do anterior.
// A implementacao fraca em capmkv.c cobre alvos sem versao propria.
double video_creditos_nomeado(void);
double video_creditos_ultimo(double dur);
double video_buffer_fim(void); // ate onde o buffer cobre (s); 0 se desconhecido
// "Dados do buffer" row (Ajustes): measured fill/capacity, byte range, time
// ahead and session HTTP limit, already translated; unknown parts say so.
void video_buffer_test_text(char *out, size_t n);
// Ha quanto tempo (ms) o pipeline esta parado esperando dados, do par de
// eventos bufferingStart/bufferingEnd do uMS; 0 quando NAO esta bufferizando.
//
// Existe porque encher e esvaziar o buffer nao passa por `paused` nem por
// erro: uma fonte que morre no meio da reproducao deixa o app com imagem
// congelada e video_falhou() em 0 para sempre. Quem vigia fonte de canal
// (app.c) precisa deste numero para saber que a fonte morreu sem dizer.
unsigned video_bufferando_ms(void);
#ifdef NV_ANDROID
// Atomic live-window sample for the watchdog; signed position, same-origin buffer edge.
// Returns zero without modifying outputs when this open has no live sample.
int video_live_progresso(double *pos, double *fim);
// Same-player live-window repair, scoped to this open and bounded to 60 seconds.
int video_recuperando_live(void);
// HLS target duration for this live session; zero for VOD/unknown.
unsigned video_live_segmento_ms(void);
// Elapsed since the current Android live HTTP request; zero during decoder release.
unsigned video_live_pedido_ms(void);
#endif
// Afirmacao de Dolby Vision da FONTE escolhida (o addon descreve o arquivo).
// Chamar ANTES de video_tocar/definir_fonte: e o que decide o hdrType que o
// ACB descreve ao tv.display.
void video_definir_dv(int dv);
// Explicit Settings off-to-on retry of the shared Dolby Vision/DTS crash guard.
void video_dv_guard_reiniciar(void);

// CABECALHOS QUE O ADDON EXIGE (behaviorHints.proxyHeaders), uma linha
// "Nome: valor" por cabecalho. Chamar ANTES de video_tocar, junto com
// video_definir_dv. String vazia limpa.
//
// MEDIDO NA C9 em 18/09, com o addon de um relato: o CDN responde 403 sem
// Referer e 200 com ele — e cobra em CADA SEGMENTO, nao so na playlist, entao
// nao adianta so buscar a lista com cabecalho e entregar o resto ao pipeline.
// Provado que a TV sabe faze-lo:
//   gst-launch-1.0 souphttpsrc location=<url> ! fakesink            -> Forbidden
//   ... extra-headers="headers,Referer=(string)\"<ref>\"" ! fakesink -> baixa
void video_definir_cabecalhos(const char *cabs);
// Os cabecalhos em uso (mesmas linhas). "" quando nenhum ou sem suporte.
const char *video_cabecalhos(void);

// A fonte e MP4? Chamar ANTES de video_tocar, junto com video_definir_dv.
//
// Serve para NAO sondar o cabecalho Matroska num arquivo que nunca vai ter um.
// Essa sonda baixa o inicio do arquivo pela MESMA conexao que esta
// transmitindo, e num MP4 ela e trabalho garantidamente perdido — o proprio
// log dizia "nenhuma faixa lida" toda vez.
void video_definir_mp4(int ehMp4);
// A Trailerio source (trailerio.c): no headers, no DV, MP4 or HLS by `hls`.
// webOS (video.c), Android (video_android.c) and the native .tpk
// (video_tpk.c, MP4 only: 0 for HLS, so the caller tries the next source).
int video_tocar_trailerio(const char *url, int hls);
// RECONEXAO quando a rede cai no meio da reproducao (video_reconexao.h). Chamar
// ANTES de video_tocar, como video_definir_dv; vale so para a proxima fonte
// (video_tocar consome). Quem nao pede — trailer, canal ao vivo, que tem o
// watchdog proprio em app.c — segue caindo em video_falhou na hora.
void video_definir_reconexao(int sim);
// Reabre somente a fonte VOD corrente, sem resolver outra URL nem reiniciar
// o limite de reconexao. Preserva o ponto informado pelo backend, faixas,
// velocidade e pausa. 1 = pedido aceito; 0 = indisponivel neste estado/alvo.
int  video_recarregar(void);
// MODO DO LOAD para o PROXIMO video_tocar (#158, LG C4: dado chega, VDEC
// concedido, decoder nunca anuncia). 0/1 = default-track startup (the legacy
// mode 1 is retained for saved settings); 2 = the lean live payload
// (mediaTransportType HLS/URI, sem useSeekableRanges/bufferControl). Vale UMA
// vez (video_modo_live_consumir zera); so a webOS le. Ver video_modo.c.
void video_definir_modo_live(int modo);
int  video_modo_live_consumir(void);
// Numero da tentativa (1..3) enquanto uma queda esta em curso, esperando ou
// recarregando; 0 fora disso. Enquanto nao e 0, video_falhou fica em 0.
int    video_reconectando(void);
#ifdef NV_WEBOS_HLS_TEST
// Changes when the same open starts again in another way (webOS HLS: the
// other segment format): the app's opening deadlines count again from it.
unsigned video_abertura_geracao(void);
#endif
#ifdef NV_TPK
// Seek sent and not yet confirmed by the TV (video_tpk.c), and a counter of
// seeks the TV refused (EV_BUSCA_FALHOU). Used by player.c to hold the bar on
// the target instead of the stale position.
int      video_busca_em_voo(void);
int      video_tpk_busca_tv(void);   // the TV's own seek still pending (no converter wait)
unsigned video_busca_falhas(void);
// 1 from a seek until the first real reading of where the TV landed (the TV
// seeks to a keyframe, seconds before the target). Subtitles hide meanwhile.
// The player is being reopened on the same source (the local fix for hidden
// subtitle tracks, a CDN link renewal, a reconnection) and its track list is
// not back yet. faixas.c waits for it before deciding an early subtitle pick.
int      video_tpk_reabrindo(void);
int      video_pos_incerta(void);
// Frame rate and HDR of the playing file (MKV header); 0 = unknown.
int      video_tpk_quadro(double *fps, int *hdr);
// Colour of the playing MKV's video (Colour element): MatrixCoefficients and
// Range as in the file (0 = not stated), and HDR. 0 = no MKV video track.
int      video_tpk_cor(int *matriz, int *faixa, int *hdr);
#endif
// Measurements for the libass log (assrender.c, "[ass] 10s tv"): position
// readings since the last call. n = arrived, fora = dropped (query older than
// the last seek), somaMs / maxMs = time the query took. Resets the counters.
// Every platform that builds the new engine (ASS_NOVO) has one: video_tpk.c
// (the host's 40 ms clock), video.c on webOS (its own 40 ms clock thread).
void     video_ass_leituras(int *n, int *fora, long *somaMs, int *maxMs);
// SUBTITLE CLOCK (owner 25/10). The host reads the TV's position with a query
// that takes 50-600 ms and stamps the MIDDLE of it (CLOCK_MONOTONIC, s); half
// the duration is the uncertainty. 1 = there is a reading; *seq changes with
// every new one. Same transform as video_pos (converted stream offset).
// webOS (video.c): the arrival of each currentTime event, uncertainty 0; 0
// while a seek is in flight. player.c feeds it to relogio_amostra there.
int      video_relogio_amostra(double *pos, double *carimbo, double *incerteza, unsigned *seq);
int    video_tocando(void);
// Pausa comprovada pelo backend da sessao atual, nao a intencao local de
// video_pausar. Alvos sem confirmacao confiavel devolvem 0.
int    video_pausa_confirmada(void);
int    video_pronto(void);   // 1 depois do loadCompleted
#ifdef NV_ANDROID
int    video_janela_pronta(void);   // latest native window request completed layout
int    video_superficie_estavel(void);   // 1 depois da ultima recriacao da Surface (HDR/DV)
int    video_quadro_visto(void);   // 1 depois do primeiro quadro desenhado (antes do "pronto")
void   video_rede_fraca(const char *url);   // Android: this address opens with one continuous connection (weak network)
int    video_rede_lenta(void);   // !=0: download below the declared bitrate or repeated rebuffers (redefit.h)
// Subtitle clock (video_relogio_amostra, declared above for every platform):
// each Media3 position stamped when it reaches C; 40 ms apart while libass draws.
#endif
int    video_ativo(void);    // 1 assim que ha mediaId — e o que abre o furo
int    video_falhou(void);   // 1 depois de um errorText real na fonte atual
// O ULTIMO ERRO REAL do pipeline na fonte atual, como o pipeline o disse
// ("40403 server error:40403", "100 Playing error"); "" sem erro. Existe para
// o cartao de erro do canal dizer o que o servidor respondeu em vez do
// generico (#158). Vale ate o proximo video_tocar/video_parar.
const char *video_erro_texto(void);
// MODELO DA TV onde o sistema o diz: na webOS sai do getConfigs
// "tv.model.modelname" (mesmo pedido do EDID, video.c). "?" ate a resposta
// chegar, ou onde a plataforma nao informa. O Farol usa no perfil do aparelho;
// o texto ja vem filtrado ([A-Za-z0-9._ -], <= 32).
const char *video_tv_modelo(void);
#ifdef NV_ANDROID
// Codigo do erro atual apenas se o renderer e de VIDEO; 0 para audio/desconhecido.
int video_erro_decoder_codigo(void);
// 1 quando a falha atual foi identificada por geracao da abertura (nativeErro
// ou erro interno sincrono da sessao); 0 para evento legado sem geracao.
int video_erro_identificado(void);
#endif
// 1 depois que o decoder se anunciou (videoInfo do uMS) na fonte atual. Existe
// para o watchdog de canal separar "abre devagar" de "chega dado e o decoder
// nunca comeca" — o sintoma do #158, com bufferRange subindo e nenhum
// videoInfo. Onde a plataforma nao da o sinal (Tizen), 1: nao afirma nada.
int video_decoder_anunciou(void);
int video_dts_legenda_desenhar(double seconds, int delay_ms, float x, float y, float w, float h, float alpha);
// Dolby Vision in MKV (webOS, Settings > Playback): 1 while our demux feeds
// the TV with the file's Dolby Vision; video_dv_recuo_consumir says once why
// it handed playback back to the TV player (1 slow source, 2 did not start).
int video_dv_ativo(void);
int video_dv_recuo_consumir(void);

// --- A TELA DO DOLBY VISION EM MKV (dvtela.h) --------------------------------
// O que o caminho do DV esta fazendo AGORA, para a tela que cobre a troca do
// player da TV (HDR10) pelo nosso demux. Tudo e estado real do backend; nada
// aqui e relogio. Fora da webOS (e no Mac sem simulacao) volta zerado.
enum {
  VIDEO_DV_NAO_NADA = 0,
  VIDEO_DV_NAO_SEM_DV,    // o cabecalho do arquivo nao tem Dolby Vision
  VIDEO_DV_NAO_PERFIL,    // unsupported profile/layout or missing converter
  VIDEO_DV_NAO_AUDIO,     // nenhuma faixa de audio que o caminho alimenta
  VIDEO_DV_NAO_SONDA,     // o cabecalho nao veio (a sonda desistiu)
  VIDEO_DV_NAO_LENTO,     // o caminho abriu e a fonte nao acompanhou
  VIDEO_DV_NAO_FALHOU,    // o caminho nao abriu
  VIDEO_DV_NAO_PESSOA,    // a pessoa escolheu HDR10
  VIDEO_DV_NAO_CONTENTOR, // o arquivo nao e Matroska (MP4/TS sem extensao na URL)
  VIDEO_DV_NAO_NATIVE,    // selected profile stays on the native player
  VIDEO_DV_NAO_RPU        // P8.1 whose DV frames the probe did not reach: the TV player plays it its own way
};
typedef struct {
  int sessao;          // muda a cada video_tocar (fonte nova)
  int sondado;         // o cabecalho do MKV ja foi lido
  int perfil, el;      // do dvcC do arquivo (0 = sem Dolby Vision)
  int audioTrocado;    // a faixa da TV nao passa no caminho e outra entrou
  char audioDe[16], audioPara[16];   // CodecID do Matroska ("A_TRUEHD", "A_EAC3")
  int caminho;         // nosso demux foi pedido (iniciarDts em modo DV)
  int fonteAberta;     // o demux abriu o arquivo (stage source-opened)
  int carregado;       // a TV aceitou o fluxo (loadCompleted no caminho)
  int dvConfirmado;    // o pipeline disse hdrType DolbyVision
  int tocando;         // `playing` no caminho
  int recusa;          // VIDEO_DV_NAO_*: o DV desta fonte nao vai acontecer
  int falhou;          // a fonte falhou de vez (video_falhou)
} VideoDvFase;
void video_dv_fase(VideoDvFase *f);
// 1 quando a PROXIMA abertura de `url` vai tentar Dolby Vision em MKV: a fonte
// afirmou DV (video_definir_dv), nao e MP4 (video_definir_mp4 e a extensao) e
// a opcao esta ligada e liberada nesta TV. Chamar DEPOIS de video_definir_dv e
// video_definir_mp4, como video_tocar.
int  video_dv_candidato(const char *url);
// A tela esta cobrindo a abertura: o player da TV que toca o HDR10 enquanto o
// cabecalho e lido fica MUDO (uMS setVolume 0). 0 devolve o volume se a fonte
// ficar no player da TV.
void video_dv_tela(int cobrindo);
// A pessoa preferiu HDR10 agora: esta fonte nao tenta mais Dolby Vision. Se o
// caminho ja abriu, volta ao player da TV na mesma posicao.
void video_dv_recusar(void);
// O PLAYER AINDA NAO TERMINOU DE RETOMAR: segura a troca para o caminho do DV
// ate o seek do ponto salvo ter sido pedido ao player da TV (o caminho nasce na
// posicao dele). Chamado por quadro pelo player.
void video_dv_segurar(int segurar);
// O caminho proprio (DV/DTS) carregou e ainda nao tocou o primeiro quadro, sem
// pausa nossa: e o preroll do nosso demux, NAO uma pausa. O painel de pausa e a
// retomada "de quem abre pausado" perguntam isto.
int  video_iniciando(void);
// 1 once the current source has played on webOS (kept across reloads of it).
int video_fonte_tocou(void);
#ifdef NV_DV_TRUEHD_TEST
int video_truehd_convertido(void); // Selected TrueHD audio has a prepared AAC/AC3 output.
#endif
const char *video_dts_saida(void);  // actual local conversion output, empty for native playback
int video_tv_dts(void);             // the TV declares DTS (webOS tv.model.edidType); 0 elsewhere/unknown
int    video_audio_nao_suportado(void);  // uMS errorCode 200: video segue sem som
int    video_seek_desistiu(void);  // webOS: seek recusado 3x; segue tocando de onde esta
int    video_terminou(void); // 1 depois do fim de fluxo (endOfStream) da fonte atual
// 1 depois que OUTRO app tomou o video da TV nesta sessao (so o .tpk sabe:
// "interrompido: ResourceConflict" do host). Pegajoso ate o fim da sessao.
int    video_conflito_recurso(void);
#ifdef NV_TPK
void   video_tpk_log_host(const char *linha);   // tpk.c repassa cada linha do host
// A reconexao em curso e do arquivo sendo preparado pelo mkvfix (seek durante
// a sonda, reabertura pelo servidor local), nao queda de rede: outro aviso.
int    video_tpk_reconexao_preparo(void);
// Ha quanto tempo (ms) um seek espera a sonda do mkvfix; 0 = nenhum segurado.
unsigned video_tpk_seek_segurado_ms(void);
int    video_tpk_codec_recusado(const char *codecId);  // #313: DTS/TrueHD/MLP, que a Samsung nao toca
// Zoom/recorte do plano de video (ROI), experimental (#241): liga/desliga em
// execucao; o padrao e NV_TPK_ZOOM_ROI (0). Loga "[trailer] tpk zoom ROI: ...".
void   video_tpk_zoom_roi_definir(int ligado);
int    video_tpk_zoom_roi(void);
// trailer.c marca que o que toca agora e um trailer (so ele pode ter ROI fora da tela).
void   video_tpk_trailer_marcar(int sim);
void   video_tpk_cartao_marcar(int sim);   // o destino e o furo do cartao da home
int    video_tpk_cartao_cover(void);       // 1 = o cartao recebe cover (recorte de fonte), 0 = encaixe
void   video_tpk_cartao_destino(float x, float y, float w, float h, float *ox, float *oy, float *ow, float *oh);
void   video_tpk_cartao_furo(float x, float y, float w, float h, float *ox, float *oy, float *ow, float *oh);
void   video_tpk_tizen_definir(const char *versao);   // gpunivel.c: platform.version
int    video_tpk_tizen_maior(void);                   // versao maior da Tizen em execucao (0 = desconhecida)
int    video_tpk_tizen_menor(void);                   // versao menor ("6.5" -> 5; atoi puro perderia)
int    video_recorte_fonte_trailer(void);   // so o trailer: o ajuste em execucao
#else
static inline int video_recorte_fonte_trailer(void) { return video_recorte_fonte(); }
#endif

// --- ESTATISTICAS AO VIVO (estatvivo.h) ---------------------------------------
// O que a PLATAFORMA mede da reproducao atual, sem estimativa nenhuma: cada
// alvo preenche so o que o pipeline dele de fato informa e deixa o resto em -1
// (ou host vazio). A estimativa, quando ha, e de estatvivo.c, nunca daqui.
//   webOS    bufferSeg (bufferRange do uMS menos a posicao); nada de bytes,
//            conexoes nem quadros: o uMS nao conta.
//   Android  bytes (lidos do socket em ParaleloDataSource.kt), bufferSeg
//            (bufferedPosition do ExoPlayer), conexoes abertas e o host final,
//            tempo do 1o byte e quadros perdidos (AnalyticsListener).
//   Samsung  bufferPct (onbufferingprogress do AVPlay / evento 7 do host .tpk):
//            so porcentagem, nunca segundos; nada de bytes nem quadros.
typedef struct {
  long long bytes;          // corpo lido desde a abertura; -1 = nao conta
  double bufferSeg;         // segundos de video baixados a frente; < 0 = nao sabe
  double bufferAlvoSeg;     // o que o player tenta manter; 0 = nao diz
  int bufferPct;            // 0..100; -1 = nao informa
  int conexoes;             // downloads ativos agora; -1 = nao sabe
  int poolConexoes;         // pool desta abertura: paralelo ou unica; -1 = nao sabe
  int primeiroByteMs;       // do pedido ao 1o byte do ultimo trecho; -1
  long long quadrosPerdidos, quadros;   // -1 = o decodificador nao conta
  char host[96];            // host publico (sem caminho) do link FINAL; "" = nao sabe
} VideoStats;
static inline void video_stats_vazio(VideoStats *s) {
  s->bytes = -1; s->bufferSeg = -1.0; s->bufferAlvoSeg = 0.0; s->bufferPct = -1;
  s->conexoes = s->poolConexoes = -1; s->primeiroByteMs = -1; s->quadrosPerdidos = s->quadros = -1;
  s->host[0] = 0;
}
void video_estatisticas(VideoStats *s);
// Current output format, only fields confirmed by the native pipeline.
// Zero/empty means unavailable. kbps is video bitrate, never socket throughput.
typedef struct {
  char codec[48], container[24];
  double fps;
  int kbps;
} VideoInfo;
void video_informacoes(VideoInfo *s);
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
void video_simular_estatisticas(const VideoStats *s);   // capturas; NULL zera
#endif

// --- faixas -----------------------------------------------------------------
// Tudo isto sai do evento sourceInfo da assinatura do uMS: o addon nao informa
// nada disso, e so o pipeline sabe o que ha DENTRO do arquivo.

// 64 (era 12, depois 32; #92): um "Multi-Subs" de anime passa de doze legendas,
// e um BD/remux multi-idioma passa de trinta. A lista da TV cortada abaixo do
// total do arquivo nunca casa pelo ordinal (mkv_casar_legendas exige contagem
// igual) — nenhuma faixa ASS ia ao overlay do app, todas ficavam com a TV. O
// lado do arquivo (MKV_MAX_FAIXAS) ja era 64.
// 192 (17/11): remux com 145 faixas, 137 legendas (ver mkv.h).
#define NV_FAIXA_MAX 192

typedef struct {
  char rotulo[112];  // "Ingles · Atmos 5.1" ou "Legenda 3"; 112: full file track title (menu cuts by width)
  char idioma[8];    // "en"; vazio quando o arquivo nao etiqueta
  int  numero;       // indice que o selectTrack espera
  int  ordinalMkv;   // ordinal da legenda (AVPlay; no .tpk, o do arquivo, faixasmkv.c); -1 se nao informado
  int  ordinalMkvConfirmado; // em audio, ordinalMkv veio da ordem do arquivo, nao da posicao na lista da TV
  // CodecID do Matroska ("S_TEXT/ASS", "S_TEXT/UTF8", "S_HDMV/PGS"), lido do
  // cabecalho do MKV; vazio fora de MKV. A folha de faixas marca a legenda
  // ASS com isto (#92): e a faixa que o pipeline da TV desenha mal.
  char codec[24];
  // Faixa so de LETREIROS ("Signs", "Songs", "Signs & Songs", FlagForced): nao
  // traduz o dialogo. A folha rotula como tal e lista por ultimo.
  int  letreiro;
  // LING_LEG_* (#287): forcada, letreiros, SDH, completa ou comum. A lista
  // mostra ao lado de "Embutida"; a escolha automatica pesa. 0 = comum/nao se sabe.
  int  tipoLeg;
  int canais;        // original audio channels, 0 unknown
  int stream_index;  // source demux index for DTS sessions, -1 in native webOS
  int stream_id;     // original container track ID, -1 when unknown
  // Nome ORIGINAL da legenda, quando o container/player informa. Separado do
  // rotulo para a folha mostra-lo abaixo do idioma sem mudar a memoria da faixa.
  char nome[128];
} VideoFaixa;

// Identity used by candidates and manual audio memory, separate from selectTrack.
static inline int video_audio_numero_memoria(const VideoFaixa *f) {
#ifdef NV_TPK
  // MKV TrackNumber occupies a separate namespace from native player indices.
  if (f->numero < 0 && f->stream_id > 0) return 0x40000000 | f->stream_id;
#endif
  // webOS recovered rows use the ordinal in the file's audio list.
  if (f->numero < 0 && f->stream_index < 0 && f->ordinalMkv >= 0)
    return 0x20000000 | f->ordinalMkv;
  return f->numero;
}

int  video_n_audio(void);
int  video_n_legenda(void);
const VideoFaixa *video_audio(int i);
const VideoFaixa *video_legenda(int i);
int  video_legenda_ordinal_mkv(int i); // ordinal Tizen para casar com TrackEntry
// Sonda do cabecalho do MKV (idioma, codec e ordinal das legendas): 0 = ainda
// nao voltou (pendente ou rodando), 1 = voltou (com ou sem par), 2 = nao ha
// sonda (fonte MP4, sem URL). A folha de legendas espera o 1 antes de decidir
// se a faixa ASS vai ao overlay do app ou fica com a TV (#92).
int  video_mkv_sondado(void);
// Dispara a sonda ja, sem esperar o gatilho de buffer. Inocuo se ja rodou.
void video_sondar_mkv_agora(void);
int  video_audio_atual(void);
// A faixa e DTS? 0 nao, 1 DTS, 2 DTS-HD (MA/HRA/Express), 3 DTS:X. Le o codec
// e o rotulo (o uMS e o MKV escrevem "DTS", "A_DTS/LOSSLESS", "DTS-HD MA";
// a sessao convertida, o nome do FFmpeg "dts"). Codigo puro, todos os alvos.
int  video_faixa_dts(const VideoFaixa *f);
// O que aconteceu com o audio DTS da faixa atual (marca DTS no player e o
// aviso da ilha). A marca aparece em TODOS os estados diferentes de NENHUM:
// o DTS e da fonte, e o estado so diz como ele chega (pedido do dono, 06/10).
enum {
  VIDEO_DTS_NENHUM = 0,     // faixa atual nao e DTS (ou nada tocando)
  VIDEO_DTS_NATIVO,         // a TV decodifica o DTS sozinha
  VIDEO_DTS_PREPARANDO,     // a conversao local (PR #259) esta abrindo
  VIDEO_DTS_CONVERTIDO,     // DTS -> AAC estereo convertido no app
  VIDEO_DTS_FALHOU,         // a conversao falhou; voltou ao nativo sem som
  VIDEO_DTS_SEM_SOM         // a TV recusa DTS e a conversao esta desligada aqui
};
int  video_dts_estado(void);
int  video_legenda_atual(void);   // -1 = desligada

void video_escolher_audio(int i);
void video_escolher_legenda(int i);   // -1 desliga
// Texto da legenda EMBUTIDA em vigor quando o player nativo nao a desenha
// (Samsung: o AVPlay so entrega o texto no onsubtitlechange, issue #122).
// Devolve 1 e preenche `dst` quando ha fala na tela agora; 0 no webOS (o uMS
// desenha) e no Mac.
int  video_legenda_nativa(char *dst, int tam);

// Legenda de arquivo externo (OpenSubtitles). O uMS baixa e sincroniza
// sozinho; o app so passa a URL.
void video_legenda_externa(const char *url);
// O uMS identifica o formato pela extensao da URI. Addons costumam entregar
// /file/123 sem .srt; esta funcao torna a URI reconhecivel sem mudar o arquivo.
void video_normalizar_url_legenda(const char *url, char *dst, unsigned tam);

// --- ESTILO DA LEGENDA -------------------------------------------------------
//
// PROVADO NO APARELHO (LG C9, webOS 4.10, 2026-09-02) com um filme tocando: os
// cinco metodos abaixo mudam a legenda na tela de verdade. O teste foi visual e
// nao pelo retorno, porque o uMS responde `returnValue:true` PARA QUALQUER
// COISA — ele aceitou ate valores que eu inventei para `charEdgeType`. Nesta
// API o codigo de retorno nao e evidencia de nada.
//
// A legenda e desenhada pelo PIPELINE, abaixo da superficie GL: ela nao aparece
// em glReadPixels, igual ao video. Verificar mudanca aqui exige olhar a tela.
//
// Os valores sao os indices das opcoes oferecidas na folha, nao os do uMS: a
// traducao para o vocabulario do aparelho mora em video.c, que e quem conhece o
// pipeline.
typedef struct {
  int tamanho;    // 50..200%, passo 10 (120 = padrao)
  int cor;        // indice em VIDEO_LEG_CORES
  int fundo;      // 0 nenhum; 1..4 = escuro 25/50/75/100%
  int posicao;    // 0..7  -> position -3..4 no uMS
  int borda;      // 0 nenhuma, 1 contorno, 2 sombra
  int atrasoMs;   // negativo adianta
  int opacidade;  // text opacity %, 10..100 in steps of 10 (owner 14/11/2026; was 0..3 = 100/75/50/25)
  int familia;    // TxtFamilia; aplicada ao overlay externo (OpenSubtitles)
  int negrito;    // 1 = peso negrito no overlay (so o que o app desenha)
  int corBorda;   // -1 unset (legacy outline); 0 Black, 1 White, 2 Yellow, 3 Green, 4 Blue, 5 Red
  // DISTANCIA ENTRE LINHAS da legenda que o app desenha, em pixels de 1080p.
  // 5 era o valor fixo de antes (as caixas de fundo se sobrepunham por causa
  // dele); agora a pessoa ajusta na folha de estilo (0..40, passo 1).
  int espacamento;
  // OPACIDADE DO FUNDO, 0..100%, separada da opacidade do TEXTO (opacidade).
  // 75 e o padrao pedido pelo dono: fundo preto a 75%, texto a 100%.
  int fundoOpacidade;
} VideoLegendaEstilo;

#define VIDEO_LEG_ESPACO_MIN     0
#define VIDEO_LEG_ESPACO_MAX     40
#define VIDEO_LEG_ESPACO_PADRAO  5
#define VIDEO_LEG_FUNDO_OPAC_PADRAO 75

// Valor efetivo do espacamento: arquivos antigos (sem a chave) e estilos
// montados por outros alvos ficam no padrao de sempre.
static inline int video_leg_espaco(const VideoLegendaEstilo *e) {
  int v = e ? e->espacamento : VIDEO_LEG_ESPACO_PADRAO;
  if (v < VIDEO_LEG_ESPACO_MIN) v = VIDEO_LEG_ESPACO_MIN;
  if (v > VIDEO_LEG_ESPACO_MAX) v = VIDEO_LEG_ESPACO_MAX;
  return v;
}
static inline int video_leg_fundo_opacidade(const VideoLegendaEstilo *e) {
  int v = e ? e->fundoOpacidade : VIDEO_LEG_FUNDO_OPAC_PADRAO;
  if (v < 0) v = 0;
  if (v > 100) v = 100;
  return v;
}

#define VIDEO_LEG_NCORES 6
// A borda tem preto puro como padrao; as demais amostras usam a paleta do texto.
static inline unsigned video_legenda_borda_rgb(int indice) {
  static const unsigned cores[VIDEO_LEG_NCORES] = {
    0x000000u, 0xffffffu, 0xffde30u, 0x40e070u, 0x4e9cffu, 0xff5050u
  };
  if (indice >= 0x1000000) return (unsigned)indice & 0xFFFFFFu;   // VIDEO_LEG_COR_LIVRE
  return cores[indice >= 0 && indice < VIDEO_LEG_NCORES ? indice : 0];
}
// COR LIVRE (grade de 72 tons, 25/12/2026): `cor` e `corBorda` guardam o indice de
// sempre (0..5) ou VIDEO_LEG_COR_LIVRE | 0xRRGGBB. Quem ja tinha cor continua com ela.
#define VIDEO_LEG_COR_LIVRE (1 << 24)
static inline int video_leg_cor_ok(int c) {
  return (c >= 0 && c < VIDEO_LEG_NCORES) || (c >= VIDEO_LEG_COR_LIVRE && c <= (VIDEO_LEG_COR_LIVRE | 0xFFFFFF));
}
static inline unsigned video_leg_cor_rgb(int c) {
  static const unsigned char cores[VIDEO_LEG_NCORES][3] = {
    {255,255,255},{255,222,48},{64,224,112},{78,156,255},{255,80,80},{18,18,18}};
  if (c >= VIDEO_LEG_COR_LIVRE) return (unsigned)c & 0xFFFFFFu;
  if (c < 0 || c >= VIDEO_LEG_NCORES) c = 0;
  return (unsigned)cores[c][0] << 16 | (unsigned)cores[c][1] << 8 | cores[c][2];
}
static inline int video_leg_cor_dist(unsigned a, unsigned b) {
  int r = (int)((a >> 16) & 255) - (int)((b >> 16) & 255), g = (int)((a >> 8) & 255) - (int)((b >> 8) & 255), z = (int)(a & 255) - (int)(b & 255);
  return 2 * r * r + 4 * g * g + 3 * z * z;
}
// O indice pronto mais proximo: o player nativo e a lista dos Ajustes so conhecem as 6.
static inline int video_leg_cor_indice(int c, int borda) {
  int i, m = 0, d = 1 << 30;
  if (c < VIDEO_LEG_COR_LIVRE) return c >= 0 && c < VIDEO_LEG_NCORES ? c : 0;
  for (i = 0; i < VIDEO_LEG_NCORES; i++) {
    int k = video_leg_cor_dist(borda ? video_legenda_borda_rgb(i) : video_leg_cor_rgb(i), (unsigned)c & 0xFFFFFFu);
    if (k < d) { d = k; m = i; }
  }
  return m;
}
// Nomes que o uMS aceita em charColor. Expostos porque a folha desenha os
// rotulos e precisa da mesma ordem.
extern const char *const VIDEO_LEG_CORES[VIDEO_LEG_NCORES];
extern const char *const VIDEO_LEG_CORES_PT[VIDEO_LEG_NCORES];

// Aplica agora, se houver sessao. O estilo fica GUARDADO e e reaplicado a cada
// load: o pipeline nasce de novo a cada video e nao carrega o ajuste anterior.
void video_legenda_estilo(const VideoLegendaEstilo *e);

// Verdade sobre o fluxo, para os selos da tela nao mentirem.
int  video_tem_atmos(void);
// 1 so quando o hdrType do PIPELINE diz DolbyVision. A afirmacao da fonte
// (video_definir_dv) nao entra aqui de proposito: ver o comentario em video.c.
int  video_tem_dolby_vision(void);
const char *video_hdr(void);   // hdrType cru: "none", "HDR10", "DolbyVision"...
// Formato que o uMS reportou para o fluxo atual, nao um teste do painel. NULL se desconhecido.
const char *video_webos_hdr_observado(void);
// Dimensoes do QUADRO decodificado, do videoInfo. Sao elas que dao a proporcao
// usada pelos modos de zoom do player.
int  video_largura(void);
int  video_altura(void);
#ifdef NV_WEBOS
// Decoder+largura+altura de um unico videoInfo. Os eventos da webOS chegam
// fora do fio de desenho; o player usa este instantaneo no calculo de recorte.
int  video_decoder_dimensoes(int *w, int *h);
#endif

// --- TELA PRETA COM AUDIO TOCANDO -------------------------------------------
//
// NAO DA PARA DETECTAR, e isso foi MEDIDO neste aparelho, nao suposto: o uMS
// reporta videoInfo, sourceInfo e loadCompleted normalmente nos arquivos que
// ficam sem imagem (caso registrado: videoInfo 3840x1606 hdrType=DolbyVision,
// loadCompleted em 3212 ms, tela preta com o audio correndo). Nao existe no uMS
// sinal de QUADRO EXIBIDO — o currentTime avanca puxado pelo audio. A tentativa
// de recuo automatico por prazo esta registrada como removida em video.c.
//
// Os dois recuos automaticos que EXISTEM cobrem o caso em que o pipeline
// desmente a fonte (pedimos DolbyVision e o hdrType volta HDR10 ou none). O
// caso que sobra e o pior: o pipeline CONFIRMA DolbyVision, o ACB aceita, e nao
// ha quadro. Recuar automaticamente ali quebraria o DV que funciona de verdade
// nos MP4 perfil 5 e 8 — e por isso a saida e a pessoa dizer que a tela esta
// preta, em vez de o app adivinhar.
//
// video_forcar_sdr recarrega a MESMA fonte, na posicao atual, sem afirmar HDR
// nenhum. A escolha vale pela sessao: uma recuperacao posterior do pipeline nao
// traz o Dolby Vision de volta pelas costas.
//
// video_pode_forcar_sdr diz se o alvo tem o que renegociar — so o webOS tem.
// No Tizen o HDR e decidido pelo AVPlay do firmware e nao ha equivalente; a
// interface usa isto para nao oferecer um botao que nao faz nada.
int  video_pode_forcar_sdr(void);
#ifdef NV_SHOT_HOOKS
void video_shot_pode_forcar_sdr(int sim);   // so o coto do Mac (capturas)
#endif
void video_forcar_sdr(void);

// VELOCIDADE DE REPRODUCAO (#202), em centesimos (150 = 1,5x; velocidade.h).
// video_velocidade guarda o pedido e o backend o aplica quando o pipeline
// aceita (pronto; na LG tambem tocando) e de novo a cada pipeline novo da
// MESMA reproducao (reconexao, troca de fonte): o pipeline novo nasce em 1x.
// Quem volta a 1x e o player (titulo novo, fechar).
//   suportada: 0 = esconder a linha. O .wgt (AVPlay setSpeed e trick play
//              inteiro, sem audio) nunca tem; LG e .tpk passam a 0 quando a
//              plataforma RECUSA o pedido (resposta do uMS / excecao do host),
//              e ai a velocidade valendo volta a 100.
//   atual:     o pedido valendo (100 depois de uma recusa).
int  video_velocidade_suportada(void);
void video_velocidade(int centesimos);
int  video_velocidade_atual(void);
// Room correction in thousandths (950..1050); 1000 clears it. Personal speed
// remains separate. Effective rate is in hundredths for existing native APIs.
void video_taxa_sync(int milesimos);
int  video_taxa_efetiva(void);
// O PLAYER mediu que o pipeline nao acelerou (velocidade.h, VelMedidor) apesar
// do "ok" da plataforma: o backend passa a se comportar como depois de uma
// recusa (suportada = 0, atual = 100) e devolve o pipeline a 1x.
void video_velocidade_recusada(void);
// 1 = a velocidade nao e possivel AGORA, com motivo conhecido: o audio sai em
// passthrough para o receptor (Android: o ExoPlayer nao muda o tempo de um
// fluxo EAC3/AC3 que ele nao decodifica). A linha fica esmaecida com o motivo.
int  video_velocidade_bloqueada(void);

// Atraso do audio principal (F11-12, +-5000 ms, passo 50 ms).
// Alvos sem suporte no pipeline devolvem 0 em suportado e ignoram definir.
// O valor e do titulo aberto: sobrevive a reconexao e a reabertura, e quem o
// zera e o titulo novo (faixas_reiniciar), as vezes antes de haver sessao.
#define VIDEO_AUDIO_ATRASO_MAX_MS   5000
#define VIDEO_AUDIO_ATRASO_PASSO_MS 50
int  video_audio_atraso_suportado(void);
int  video_audio_atraso_obter(void);
void video_audio_atraso_definir(int ms);

void video_encerrar(void);

// SO NO MAC (capturas tests/*_shot.c): o coto do pipeline passa a responder o
// que estiver aqui — faixas, tamanho, HDR, Atmos, buffer — para as telas do
// player serem desenhadas com dados de um video "de verdade". Zerado (o padrao)
// e o mesmo coto mudo de sempre. Nos alvos de TV a funcao nao existe.
#if defined(__APPLE__) || defined(_WIN32) || defined(NV_LINUX_DESKTOP)
typedef struct {
  int nAudio, nLeg, audioAtual, legAtual;
  VideoFaixa audio[8], leg[8];
  int largura, altura, atmos, dv;
  VideoInfo info;
  char hdr[16];
  int pronto, reconectando;
  unsigned bufferandoMs;
  double pos, duracao, bufferFim;
  int dts;           // VIDEO_DTS_* que video_dts_estado devolve
  int aceita;               // video_tocar devolve isto (1 = o player tem video)
  int tocando, iniciando;   // video_tocando / video_iniciando
  int dvCandidato;          // video_dv_candidato
  VideoDvFase dvFase;       // video_dv_fase
  int buscaMove;            // 1: video_buscar move `pos` (0 = o coto mudo de sempre)
  int ativaAoTocar;         // simula aquisição/liberação do plano por tocar/parar
  int falhou;               // video_falhou
} VideoSimulacao;
// Capturas/testes: o que video_dv_tela e video_dv_recusar receberam (contagem
// de chamadas e ultimo valor), para provar o mudo e a escolha do HDR10.
int video_simulado_dv_tela(void);
int video_simulado_dv_recusas(void);
void video_simular(const VideoSimulacao *s);
#endif

// One-reply webOS LS2 request; callback runs on the GLib thread.
#if !defined(NV_TPK) && !defined(NV_ANDROID)
int video_luna(const char *uri, const char *payload, void (*callback)(const char *, void *), void *context);
// Mesma chamada pelo handle do APP (libhelpers, pub=1): o de video_luna e o do
// player (com.webos.media.client.*), que so fala com o uMS. 0 = nao saiu.
int video_luna_app(const char *uri, const char *payload, void (*callback)(const char *, void *), void *context);
#endif

// MULTIVIEW — decodificadores EXTRA (alem da sessao principal). Slots sem
// audio, janela exata em pixels de layout 1920x1080, so URLs diretas (HLS/TS).
// video_mv_max(): quantos decodificadores extras o aparelho sustenta (0 em
// plataformas de um pipeline so). Estado por slot: 0 parado, 1 preparando,
// 2 tocando, -1 erro. Sem URL, usuario ou senha em nenhum log.
int  video_mv_max(void);
// cab: "Nome: valor\n" (User-Agent/Referer do canal M3U), "" sem cabecalho.
int  video_mv_abrir(int slot, const char *url, const char *cab);   // 0 pedido aceito, -1 indisponivel
void video_mv_janela(int slot, int x, int y, int w, int h);
void video_mv_parar(int slot);
void video_mv_parar_todos(void);
int  video_mv_estado(int slot);
#ifdef NV_DESKTOP_MPV
// O ultimo quadro do canal enquanto o seguinte abre (O-19).
int  video_quadro_guardado(void);
void video_quadro_congelar(void);
#endif
#endif
